#include "LB_RgbScreen.h"
#include "LB_HdmiSii9022.h"

#include <soc/soc_caps.h>
#if SOC_LCD_RGB_SUPPORTED
#include <esp_async_memcpy.h>
#include <esp_cache.h>
#include <esp_heap_caps.h>
#include <esp_idf_version.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_rgb.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

// Frame timing, kept by the vertical-blank interrupt: a frame that is not as long as the timing says was refilled late or restarted.
static volatile uint32_t s_frames = 0, s_off = 0, s_maxUs = 0, s_expectUs = 0;
static volatile int64_t s_lastUs = 0;
static bool IRAM_ATTR lb_rgb_on_vsync(esp_lcd_panel_handle_t, const esp_lcd_rgb_panel_event_data_t *,
                                      void *ctx) {
  const int64_t now = esp_timer_get_time();
  if (s_lastUs && s_expectUs) {
    const uint32_t dt = (uint32_t)(now - s_lastUs);
    s_frames = s_frames + 1;
    const uint32_t tol = s_expectUs / 50;
    if (dt + tol < s_expectUs || dt > s_expectUs + tol) s_off = s_off + 1;
    if (dt > s_maxUs) s_maxUs = dt;
  }
  s_lastUs = now;
  BaseType_t woken = pdFALSE;
  xSemaphoreGiveFromISR((SemaphoreHandle_t)ctx, &woken);
  return woken == pdTRUE;
}

// Refill by DMA (LB_RgbScan::dmaCopies). The CPU refill of esp_lcd copies a whole bounce buffer inside an interrupt. At 1024x600 and
// 30 MHz that is most of one core, so a program that reads a lot of PSRAM on the other core can stop the board altogether, and the
// vertical-blank interrupt, which restarts the scan-out every frame in the Arduino core, comes late: with Wi-Fi on the whole picture
// jumps sideways. Here the interrupt only starts the copies, and the DMA does them. Our own frame buffers then: esp_lcd has none.
static constexpr int MAX_COPIES = 4;
static async_memcpy_handle_t s_copy[MAX_COPIES] = {};
static int s_copies = 0;                                             // 0 = the CPU refills
static uint16_t *volatile s_show = nullptr, *volatile s_next = nullptr;   // being scanned out; from the next frame on
static SemaphoreHandle_t s_swapped = nullptr;                        // given when s_next is taken over
static volatile int32_t s_open = 0;                                  // copies that are not finished
static volatile uint32_t s_late = 0, s_skipped = 0;                  // refills that came late; refills left out (scanMissed)

static bool IRAM_ATTR lb_rgb_copied(async_memcpy_handle_t, async_memcpy_event_t *, void *) {
  __atomic_fetch_sub(&s_open, 1, __ATOMIC_RELAXED);
  return false;
}


// ---- 256 colours (LB_RgbScan::palette) ----
// At 800 x 600 the scan-out reads 48 MB/s of RGB565 from the PSRAM, of about 70 MB/s it has when nothing else uses it. With Wi-Fi
// working that is not enough: refills come late, and a band of lines shows last frame's contents (measured on the HDMI board, 2026-12:
// about 5500 missed refills a minute during a download; none in 44 minutes with the scheme below). So the picture is kept in the PSRAM
// as one byte a pixel, which halves what is read. Two DMA channels fetch it into two small buffers in internal RAM, one refill ahead,
// and the refill interrupt expands that through a 256-entry table into the bounce buffer. The cost is CPU on the core that runs the
// interrupt: about 80 % of it at 800 x 600 and 50 Hz.
// The GDMA calls used here are those of ESP-IDF 6 (Arduino core 4.x).
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 0, 0)
#define LB_RGB_PALETTE 1
#include <esp_cpu.h>
#include <esp_private/gdma.h>
#include <hal/dma_types.h>

static constexpr int PAL_NODES = 40, PAL_CHUNK = 4032;   // one DMA descriptor carries at most 4095 bytes; 4032 = 63 x 64
struct PalFetch { gdma_channel_handle_t tx, rx; dma_descriptor_t *td, *rd; volatile bool busy; };
static PalFetch s_fetch[2] = {};
struct PalStage { uint8_t *mem; volatile int pos; };             // internal RAM: the pixels of one refill, and where in the frame
static PalStage s_stage[2] = {};
static struct { uint8_t *buf; int pos; } s_bounce[2] = {};       // what each bounce buffer holds now
static uint8_t *s_page[2] = {};                                  // the two pages in PSRAM
static uint8_t *volatile s_pal = nullptr;                        // the page being scanned out; nullptr = not in this mode
static uint8_t *volatile s_palNext = nullptr;                    // taken over at the end of the frame
static uint16_t DRAM_ATTR s_lutA[256], s_lutB[256];
static const uint16_t *volatile s_lut = s_lutA;                  // the colours in use
static const uint16_t *volatile s_lutNext = nullptr;             // taken over at the first refill of a frame
static volatile uint32_t s_palBytes = 0;
static int s_palBlock = 0;                                       // pixels in one bounce buffer

static bool IRAM_ATTR lb_pal_fetched(gdma_channel_handle_t, gdma_event_data_t *, void *ctx) {
  ((PalFetch *)ctx)->busy = false;
  return false;
}

static void lb_pal_end() {
  for (PalFetch &f : s_fetch) {
    if (f.tx) { gdma_disconnect(f.tx); gdma_del_channel(f.tx); }
    if (f.rx) { gdma_disconnect(f.rx); gdma_del_channel(f.rx); }
    heap_caps_free(f.td);
    heap_caps_free(f.rd);
    f = {};
  }
  for (PalStage &g : s_stage) { heap_caps_free(g.mem); g = {}; }
  for (uint8_t *&p : s_page) { heap_caps_free(p); p = nullptr; }
  s_bounce[0] = {};
  s_bounce[1] = {};
  s_pal = nullptr;
  s_palNext = nullptr;
  s_lutNext = nullptr;
}

static bool lb_pal_begin(int w, int h, int blockPx) {
  const size_t n = (size_t)w * h;
  for (PalFetch &f : s_fetch) {
    gdma_channel_alloc_config_t a = {};
    if (gdma_new_ahb_channel(&a, &f.tx, &f.rx) != ESP_OK) return false;
    gdma_trigger_t t = GDMA_MAKE_TRIGGER(GDMA_TRIG_PERIPH_M2M, 0);
    uint32_t mask = 0;
    gdma_get_free_m2m_trig_id_mask(f.tx, &mask);
    if (!mask) return false;
    t.instance_id = __builtin_ctz(mask);
    if (gdma_connect(f.rx, t) != ESP_OK || gdma_connect(f.tx, t) != ESP_OK) return false;
    gdma_strategy_config_t st = {};
    st.eof_till_data_popped = true;
    gdma_apply_strategy(f.tx, &st);
    gdma_apply_strategy(f.rx, &st);
    gdma_transfer_config_t c = {};
    c.max_data_burst_size = 64;
    c.access_ext_mem = true;
    if (gdma_config_transfer(f.tx, &c) != ESP_OK || gdma_config_transfer(f.rx, &c) != ESP_OK) return false;
    gdma_rx_event_callbacks_t cb = {};
    cb.on_recv_eof = lb_pal_fetched;
    if (gdma_register_rx_event_callbacks(f.rx, &cb, &f) != ESP_OK) return false;
    f.td = (dma_descriptor_t *)heap_caps_calloc(PAL_NODES, sizeof(dma_descriptor_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    f.rd = (dma_descriptor_t *)heap_caps_calloc(PAL_NODES, sizeof(dma_descriptor_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (!f.td || !f.rd) return false;
  }
  if (blockPx > PAL_NODES * PAL_CHUNK) return false;
  for (PalStage &g : s_stage) {
    g.mem = (uint8_t *)heap_caps_aligned_alloc(64, blockPx, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    g.pos = -1;
    if (!g.mem) return false;
  }
  for (int i = 0; i < 256; i++) {                               // the fixed colours of flush(): 3 bits red, 3 green, 2 blue
    const int R = i >> 5, G = i >> 2 & 7, B = i & 3;
    s_lutA[i] = (R * 31 / 7) << 11 | (G * 63 / 7) << 5 | B * 31 / 3;
  }
  s_lut = s_lutA;
  for (uint8_t *&p : s_page) {
    p = (uint8_t *)heap_caps_aligned_calloc(64, 1, n, MALLOC_CAP_SPIRAM);
    if (!p) return false;
    esp_cache_msync(p, n, ESP_CACHE_MSYNC_FLAG_DIR_C2M);
  }
  s_palBytes = n;
  s_palBlock = blockPx;
  s_pal = s_page[0];
  return true;
}

static void IRAM_ATTR lb_pal_list(dma_descriptor_t *d, uint8_t *p, int len) {
  for (;; d++) {
    const int n = len < PAL_CHUNK ? len : PAL_CHUNK;
    len -= n;
    d->dw0.size = n;
    d->dw0.length = n;
    d->dw0.err_eof = 0;
    d->dw0.suc_eof = len == 0;
    d->dw0.owner = DMA_DESCRIPTOR_BUFFER_OWNER_DMA;
    d->buffer = p;
    d->next = len ? d + 1 : nullptr;
    p += n;
    if (!len) return;
  }
}

static void IRAM_ATTR lb_pal_fetch(int j, int pos, int n) {      // PSRAM -> internal RAM; does not wait for it
  PalFetch &f = s_fetch[j];
  if (f.busy) return;
  s_stage[j].pos = pos;
  lb_pal_list(f.td, s_pal + pos, n);
  lb_pal_list(f.rd, s_stage[j].mem, n);
  f.busy = true;
  gdma_start(f.rx, (intptr_t)f.rd);
  gdma_start(f.tx, (intptr_t)f.td);
}

static void IRAM_ATTR __attribute__((optimize("O3"))) lb_pal_expand(uint16_t *to, const uint8_t *from, int n) {
  const uint16_t *lut = s_lut;
  const uint32_t *f = (const uint32_t *)from;
  uint32_t *t = (uint32_t *)to;
  for (n >>= 2; n; n--) {
    const uint32_t v = *f++;
    const uint32_t a = lut[v & 255], b = lut[v >> 8 & 255], c = lut[v >> 16 & 255], d = lut[v >> 24];
    t[0] = a | b << 16;
    t[1] = c | d << 16;
    t += 2;
  }
}

static constexpr uint32_t PAL_WAIT = 240 * 250;                  // CPU cycles: 250 us at 240 MHz

static void IRAM_ATTR lb_pal_refill(uint8_t *to, int pos, int len) {
  const int n = len / 2, j = (pos / n) & 1;                      // pos in pixels, len in bytes of RGB565
  const uint32_t t0 = esp_cpu_get_cycle_count();
  const int b = s_bounce[0].buf == to || !s_bounce[0].buf ? 0 : 1;
  // At every vertical blank the driver asks for the first two refills once more: they are in the buffers already.
  if (s_bounce[b].buf == to && s_bounce[b].pos == pos && pos < 2 * n) return;
  PalStage &g = s_stage[j];
  if (g.pos != pos) {
    while (s_fetch[j].busy && esp_cpu_get_cycle_count() - t0 < PAL_WAIT) {}
    lb_pal_fetch(j, pos, n);
  }
  if (s_fetch[j].busy) {
    s_late = s_late + 1;                                         // not there yet: wait a little
    while (s_fetch[j].busy && esp_cpu_get_cycle_count() - t0 < PAL_WAIT) {}
  }
  const bool ok = !s_fetch[j].busy && g.pos == pos;
  if (!ok) { s_skipped = s_skipped + 1; s_bounce[b].pos = -1; }  // too late: this band keeps its old contents
  const int next = pos + n >= (int)s_palBytes ? 0 : pos + n;
  if (next == 0 && s_palNext) { s_pal = s_palNext; s_palNext = nullptr; }                      // a new page: the next frame reads it
  else if (pos == 0 && s_lutNext && !s_palNext) { s_lut = s_lutNext; s_lutNext = nullptr; }    // and its colours, from its first refill
  lb_pal_fetch(1 - j, next, n);                                  // the next refill is fetched while this one is expanded
  if (ok) {
    lb_pal_expand((uint16_t *)to, g.mem, n);
    s_bounce[b].buf = to;
    s_bounce[b].pos = pos;
  }
}
#endif   // ESP-IDF 6

static bool IRAM_ATTR lb_rgb_refill(esp_lcd_panel_handle_t, void *buf, int pos, int len, void *) {
  BaseType_t woken = pdFALSE;
  uint8_t *to = (uint8_t *)buf;
#ifdef LB_RGB_PALETTE
  if (s_pal) { lb_pal_refill(to, pos, len); return false; }
#endif
  if (s_open > 0) s_late = s_late + 1;
  if (pos == 0) {
    s_show = s_next;
    xSemaphoreGiveFromISR(s_swapped, &woken);
    memcpy(to, s_show, 2048);   // the scan-out takes these at once, before a copy has begun
  }
  // Far behind (PSRAM is very busy): leave out this one, so that the next ones are in time again.
  if (s_open > 6 * s_copies) { s_skipped = s_skipped + 1; return woken == pdTRUE; }
  const uint8_t *from = (const uint8_t *)(s_show + pos);
  const int part = (len / s_copies + 63) & ~63;
  for (int i = 0; i < s_copies && len > 0; i++) {
    const int n = len < part ? len : part;
    __atomic_fetch_add(&s_open, 1, __ATOMIC_RELAXED);
    if (esp_async_memcpy(s_copy[i], to, (void *)from, n, lb_rgb_copied, nullptr) != ESP_OK)
      __atomic_fetch_sub(&s_open, 1, __ATOMIC_RELAXED);
    to += n; from += n; len -= n;
  }
  return woken == pdTRUE;
}

static void lb_rgb_copies_end() {
  for (int i = 0; i < MAX_COPIES; i++) {
    if (s_copy[i]) esp_async_memcpy_uninstall(s_copy[i]);
    s_copy[i] = nullptr;
  }
  if (s_swapped) vSemaphoreDelete(s_swapped);
  s_swapped = nullptr;
  s_copies = 0;
  s_open = 0;
}

static bool lb_rgb_copies_begin(int n) {
  async_memcpy_config_t c = ASYNC_MEMCPY_DEFAULT_CONFIG();
  c.backlog = 16;
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 0, 0)
  c.dma_burst_size = 64;
#endif
  s_swapped = xSemaphoreCreateBinary();
  for (int i = 0; i < n && i < MAX_COPIES && s_swapped; i++) {
    if (esp_async_memcpy_install(&c, &s_copy[i]) != ESP_OK) break;   // fewer also work
    s_copies = i + 1;
  }
  if (s_copies) return true;
  lb_rgb_copies_end();
  return false;
}
#endif

LB_RgbScreen::~LB_RgbScreen() {
#if SOC_LCD_RGB_SUPPORTED
  if (_handle) esp_lcd_panel_del((esp_lcd_panel_handle_t)_handle);
  if (_ownFb) {
    for (int i = 0; i < 100 && s_open > 0; i++) vTaskDelay(1);   // the copies that are still on their way
    lb_rgb_copies_end();
#ifdef LB_RGB_PALETTE
    if (_pal) lb_pal_end();
#endif
    heap_caps_free(_fb);
    heap_caps_free(_fb2);
  }
  if (_vsync) vSemaphoreDelete((SemaphoreHandle_t)_vsync);
#endif
}

bool LB_RgbScreen::begin(int32_t, bool, bool) {
#if SOC_LCD_RGB_SUPPORTED
  const LB_RgbBoard *b = &_board;

  esp_lcd_rgb_panel_config_t cfg = {};
  // An integer divide of PLL160 / PLL240 has no cycle-to-cycle jitter; a board that samples the picture with its own clock
  // (the MS9288C VGA-to-HDMI converter) needs that, see panels.yaml.
  cfg.clk_src = b->clkSrc == 1 ? LCD_CLK_SRC_PLL160M : b->clkSrc == 2 ? LCD_CLK_SRC_PLL240M : LCD_CLK_SRC_DEFAULT;
  cfg.timings.pclk_hz = b->pclkHz;
#ifdef LB_RGB_PCLK_HZ
  cfg.timings.pclk_hz = LB_RGB_PCLK_HZ;   // a build may force the clock to compare
#endif
  cfg.timings.h_res = _w;
  cfg.timings.v_res = _h;
  cfg.timings.hsync_pulse_width = b->hsPulse;
  cfg.timings.hsync_back_porch = b->hsBack;
  cfg.timings.hsync_front_porch = b->hsFront;
  cfg.timings.vsync_pulse_width = b->vsPulse;
  cfg.timings.vsync_back_porch = b->vsBack;
  cfg.timings.vsync_front_porch = b->vsFront;
  // Which way the sync pulses go (`syncIdleHigh`, panels.yaml). The 7-inch panel runs in DE mode and ignores them; the 4.3-inch one
  // takes its frame start from the vertical sync, and with the pulse the wrong way round it locked on to a different line on about
  // four boots in ten and stayed there until the next boot.
  cfg.timings.flags.hsync_idle_low = b->syncIdleHigh ? 0 : 1;
  cfg.timings.flags.vsync_idle_low = b->syncIdleHigh ? 0 : 1;
  cfg.timings.flags.pclk_active_neg = b->pclkActiveNeg;
  cfg.data_width = 16;
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 0, 0)   // Arduino core 4.x
  cfg.in_color_format = LCD_COLOR_FMT_RGB565;
  cfg.out_color_format = LCD_COLOR_FMT_RGB565;
#else
  cfg.bits_per_pixel = 16;
#endif
  // `directScan` (panels.yaml): scanned straight out of PSRAM with ONE frame buffer: with two and no bounce buffers the picture
  // alternated between them and showed two pages on top of each other after a page change. LVGL then draws into the buffer on show
  // (small areas, so a little tearing at worst, as in the Arduino_GFX Sunton configurations).
  const bool direct = b->directScan;
  cfg.num_fbs = direct ? 1 : 2;
#ifdef LB_RGB_NUM_FBS
  cfg.num_fbs = LB_RGB_NUM_FBS;        // a build may force it (1 or 2) to compare
#endif
  // Bounce buffers: the scan-out DMA reads two small buffers in internal SRAM,
  // refilled from the PSRAM framebuffer by an interrupt. Without them the DMA
  // reads PSRAM directly, and when the CPU is busy in PSRAM too - LVGL blending
  // a translucent overlay over the whole 7" screen - it starves and the picture
  // tears. Ten lines each; the size must divide the frame evenly.
  // ESP-IDF wants the frame to be a whole number of bounce buffers, and the two buffers are used in turn, so the number of buffers
  // per frame must be EVEN (an odd count swaps their roles every frame and the picture jumps up and down: 272 / 16 = 17 did exactly
  // that). Each refill is also a deadline: the buffer is read out in (lines x line time) and the interrupt must have copied the next
  // one from PSRAM by then. A smaller panel has a shorter line (480 px at 8 MHz is 67 us against the 7-inch's 86 us), so eight lines
  // is little room there: the picture shows stale lines when Wi-Fi and the renderer fight over PSRAM. Take the smallest line count
  // of at least ten that divides the height into an even number of buffers (480 -> 10, as before; 272 -> 17, 1.1 ms); a height with
  // none up to 40 takes the largest below ten that does, and one with none at all goes without bounce buffers.
  uint16_t bounceLines = 0;
  for (uint16_t n = 10; n <= 40 && !bounceLines; n++) if (_h % n == 0 && (_h / n) % 2 == 0) bounceLines = n;
  for (uint16_t n = 9; n >= 2 && !bounceLines; n--) if (_h % n == 0 && (_h / n) % 2 == 0) bounceLines = n;
  // A directScan panel has no bounce buffers, as the widely used Sunton configurations: its 10 MHz clock needs 20 MB/s, which the PSRAM
  // has plenty of. The bounce-buffer scheme counts refills in software, and one missed refill at start-up left the picture shifted
  // until the next boot (about four boots in ten, measured on the board).
  if (b->bounceLines && _h % b->bounceLines == 0 && (_h / b->bounceLines) % 2 == 0) bounceLines = b->bounceLines;
#ifdef LB_RGB_BOUNCE_LINES
  bounceLines = LB_RGB_BOUNCE_LINES;   // a build may force it (0 = none) to compare
#endif
  cfg.bounce_buffer_size_px = direct ? 0 : (size_t)_w * bounceLines;
  cfg.dma_burst_size = 64;
  cfg.hsync_gpio_num = (gpio_num_t)b->hsync;
  cfg.vsync_gpio_num = (gpio_num_t)b->vsync;
  cfg.de_gpio_num = (gpio_num_t)b->de;
  cfg.pclk_gpio_num = (gpio_num_t)b->pclk;
  cfg.disp_gpio_num = GPIO_NUM_NC;
  for (int i = 0; i < 16; i++) cfg.data_gpio_nums[i] = (gpio_num_t)b->data[i];

  const size_t frameBytes = (size_t)_w * _h * 2;
  void *fb = nullptr, *fb2 = nullptr;
  if (b->palette) {
#ifdef LB_RGB_PALETTE
    // No 16-bit frame buffer at all: two pages of one byte a pixel, and the refill expands them (lb_pal_refill).
    if (cfg.bounce_buffer_size_px && lb_pal_begin(_w, _h, (int)cfg.bounce_buffer_size_px)) {
      _ownFb = true;
      _pal = true;
      cfg.flags.no_fb = 1;
      cfg.num_fbs = 0;
    } else {
      lb_pal_end();
      Serial.println(F("[LB_RgbScreen] 256 colours: no DMA channel or no memory (Tools > PSRAM > OPI PSRAM), or a directScan panel."));
      return false;
    }
#else
    Serial.println(F("[LB_RgbScreen] 256 colours need Arduino core 4.x (ESP-IDF 6)."));
    return false;
#endif
  } else if (b->dmaCopies && cfg.bounce_buffer_size_px) {
    fb = heap_caps_aligned_calloc(64, 1, frameBytes, MALLOC_CAP_SPIRAM);
    if (fb && lb_rgb_copies_begin(b->dmaCopies)) {
      fb2 = heap_caps_aligned_calloc(64, 1, frameBytes, MALLOC_CAP_SPIRAM);   // without it the picture may tear, no more
      _ownFb = true;
      cfg.flags.no_fb = 1;
      cfg.num_fbs = 0;
      s_next = (uint16_t *)fb;
      s_show = s_next;
    } else {
      heap_caps_free(fb);
      fb = nullptr;
      Serial.println(F("[LB_RgbScreen] No DMA channel or no memory for the refill: the CPU does it."));
    }
  }
  cfg.flags.fb_in_psram = !_ownFb;

  esp_lcd_panel_handle_t h = nullptr;
  esp_err_t err = esp_lcd_new_rgb_panel(&cfg, &h);
  if (err == ESP_ERR_NO_MEM && _ownFb && !_pal && bounceLines > 10 && _h % 20 == 0) {
    cfg.bounce_buffer_size_px = (size_t)_w * 10;   // little internal memory left
    err = esp_lcd_new_rgb_panel(&cfg, &h);
  }
  if (err == ESP_ERR_NO_MEM && !_ownFb) {
    // Two buffers did not fit: one still works, it just may tear.
    cfg.num_fbs = 1;
    err = esp_lcd_new_rgb_panel(&cfg, &h);
  }
  if (err != ESP_OK) {
    Serial.printf("[LB_RgbScreen] esp_lcd_new_rgb_panel failed: %s%s\n", esp_err_to_name(err),
                  err == ESP_ERR_NO_MEM ? " - the framebuffer needs PSRAM: Tools > PSRAM > OPI PSRAM" : "");
    if (_ownFb) {
      lb_rgb_copies_end();
#ifdef LB_RGB_PALETTE
      if (_pal) lb_pal_end();
#endif
      heap_caps_free(fb);
      heap_caps_free(fb2);
      _ownFb = false;
      _pal = false;
    }
    return false;
  }
  esp_lcd_panel_reset(h);
  // The buffers are cleared BEFORE the scan-out starts: clearing 500 KB of PSRAM while the first frames are being read out made the
  // start race with it.
  if (_ownFb) {
    esp_lcd_rgb_panel_event_callbacks_t first = {};
    first.on_bounce_empty = lb_rgb_refill;      // before the start: it fills the first buffers
    esp_lcd_rgb_panel_register_event_callbacks(h, &first, nullptr);
  } else if (cfg.num_fbs == 2) esp_lcd_rgb_panel_get_frame_buffer(h, 2, &fb, &fb2);
  else esp_lcd_rgb_panel_get_frame_buffer(h, 1, &fb);
  {
    if (fb) memset(fb, 0, frameBytes);
    if (fb2) memset(fb2, 0, frameBytes);
    if (_ownFb && fb) esp_cache_msync(fb, frameBytes, ESP_CACHE_MSYNC_FLAG_DIR_C2M);
  }
  esp_lcd_panel_init(h);
  _handle = h;
  s_expectUs = (uint32_t)(1000000.0 * (b->hsPulse + b->hsBack + _w + b->hsFront) * (b->vsPulse + b->vsBack + _h + b->vsFront) / cfg.timings.pclk_hz);
  _fb = (uint16_t *)fb;
  _fb2 = (uint16_t *)fb2;
  sync(0, 0, _w, _h);

  _vsync = xSemaphoreCreateBinary();
  esp_lcd_rgb_panel_event_callbacks_t cbs = {};
  cbs.on_vsync = lb_rgb_on_vsync;
  if (_ownFb) cbs.on_bounce_empty = lb_rgb_refill;
  esp_lcd_rgb_panel_register_event_callbacks(h, &cbs, _vsync);

  // A board with an HDMI transmitter: now that the pixels are flowing, tell it what it is being sent. A transmitter that does
  // not answer is reported but does not fail begin(): the scan-out itself is running.
  if (b->hdmiTx == LB_HDMI_TX_SII9022) LB_HdmiSii9022::start(*b, _w, _h);
  return true;
#else
  Serial.println(F("[LB_RgbScreen] RGB panels need an ESP32-S3 (LCD_CAM). This chip has none."));
  return false;
#endif
}

void LB_RgbScreen::setRotation(uint8_t r) {
  if (r & 3) Serial.println(F("[LB_RgbScreen] RGB panels support rotation 0 only, for now."));
}

// Write the cache lines covering this rectangle back to PSRAM, where the scan-
// out reads them. Only the whole screen goes through draw_bitmap, with the
// buffer's own start, which esp_lcd documents as "already in the frame buffer".
// What it does with a pointer part-way into the buffer is not documented (it may
// treat it as a separate w x h image and copy it), so a rectangle is written back
// with esp_cache_msync, from its first pixel to its last - nothing else happens.
void LB_RgbScreen::sync(int16_t x, int16_t y, int16_t w, int16_t h) {
#if SOC_LCD_RGB_SUPPORTED
  if (!_handle || w <= 0 || h <= 0) return;
  const int16_t W = _w;
  if (!_fb) return;   // 256 colours: there is no 16-bit buffer, see flushFramebuffer()
  if (x == 0 && y == 0 && w == W && h == _h) {
    if (_ownFb) esp_cache_msync(_fb, (size_t)W * h * 2, ESP_CACHE_MSYNC_FLAG_DIR_C2M);
    else esp_lcd_panel_draw_bitmap((esp_lcd_panel_handle_t)_handle, 0, 0, W, h, _fb);
    return;
  }
  esp_cache_msync(_fb + (size_t)y * W + x, ((size_t)(h - 1) * W + w) * 2,
                  ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
#endif
}

void LB_RgbScreen::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
  if (!_fb) return;
  const int16_t W = _w, H = _h;
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x + w > W) w = W - x;
  if (y + h > H) h = H - y;
  if (w <= 0 || h <= 0) return;
  for (int16_t r = 0; r < h; r++) {
    uint16_t *p = _fb + (size_t)(y + r) * W + x;
    for (int16_t c = 0; c < w; c++) p[c] = color;
  }
  sync(x, y, w, h);
}

void LB_RgbScreen::pushImage(int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t *px) {
  if (!_fb || !px) return;
  const int16_t W = _w, H = _h;
  int16_t sx = 0, sy = 0, cw = w, ch = h;
  if (x < 0) { sx = -x; cw += x; x = 0; }
  if (y < 0) { sy = -y; ch += y; y = 0; }
  if (x + cw > W) cw = W - x;
  if (y + ch > H) ch = H - y;
  if (cw <= 0 || ch <= 0) return;
  for (int16_t r = 0; r < ch; r++)
    memcpy(_fb + (size_t)(y + r) * W + x, px + (size_t)(sy + r) * w + sx, (size_t)cw * 2);
  sync(x, y, cw, ch);
}

// Hand the whole buffer to esp_lcd: it writes the cache back and scans that
// buffer out from the next frame. Wait for the vertical blank that starts it,
// so the caller may draw into the other buffer straight away.
void LB_RgbScreen::present(const uint16_t *fb) {
#if SOC_LCD_RGB_SUPPORTED
  if (!_handle || !fb) return;
  if (_pal) { flushFramebuffer(fb); return; }
  if (_ownFb) {
    esp_cache_msync((void *)fb, (size_t)_w * _h * 2, ESP_CACHE_MSYNC_FLAG_DIR_C2M);
    s_next = (uint16_t *)fb;
    xSemaphoreTake(s_swapped, 0);                               // forget an old one
    xSemaphoreTake(s_swapped, pdMS_TO_TICKS(100));
    return;
  }
  xSemaphoreTake((SemaphoreHandle_t)_vsync, 0);                 // forget an old blank
  esp_lcd_panel_draw_bitmap((esp_lcd_panel_handle_t)_handle, 0, 0, _w, _h, fb);
  xSemaphoreTake((SemaphoreHandle_t)_vsync, pdMS_TO_TICKS(100));
#endif
}

void LB_RgbScreen::flushFramebuffer(const uint16_t *fb) {
  // The canvas and LVGL draw straight into our framebuffer, so there is
  // nothing to copy - only the cache to write back.
#ifdef LB_RGB_PALETTE
  if (_pal) {
    // The canvas is RGB565 in the caller's memory: reduce it to the 256 fixed colours, into the page on screen, a line at a time.
    if (!fb || !s_pal) return;
    for (int y = 0; y < _h; y++) {
      const uint16_t *f = fb + (size_t)y * _w;
      uint8_t *t = s_pal + (size_t)y * _w;
      for (int x = 0; x < _w; x++) { const uint16_t c = f[x]; t[x] = (c >> 8 & 0xE0) | (c >> 6 & 0x1C) | (c >> 3 & 3); }
      esp_cache_msync(t, _w, ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
    }
    return;
  }
#endif
  if (fb == _fb) sync(0, 0, _w, _h);
  else pushImage(0, 0, _w, _h, fb);
}

bool LB_RgbScreen::scanMissed(uint32_t *late, uint32_t *skipped) {
#if SOC_LCD_RGB_SUPPORTED
  if (late) *late = s_late;
  if (skipped) *skipped = s_skipped;
  return _ownFb;
#else
  (void)late; (void)skipped; return false;
#endif
}

uint8_t *LB_RgbScreen::paletteBuffer() {
#ifdef LB_RGB_PALETTE
  if (_pal) return s_pal == s_page[0] ? s_page[1] : s_page[0];
#endif
  return nullptr;
}

// Write the page back to the PSRAM, then let the refill interrupt take it over at the end of the frame it is in: the page first, its
// colours at the first refill of the next frame, so no line is ever shown with the other page's colours.
bool LB_RgbScreen::paletteShow(const uint16_t *colors) {
#ifdef LB_RGB_PALETTE
  if (!_pal || !colors) return false;
  uint8_t *back = paletteBuffer();
  for (size_t at = 0; at < s_palBytes; at += 4096)   // in small pieces: one long write-back keeps interrupts off too long
    esp_cache_msync(back + at, s_palBytes - at < 4096 ? s_palBytes - at : 4096, ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
  uint16_t *to = s_lut == s_lutA ? s_lutB : s_lutA;
  memcpy(to, colors, sizeof s_lutA);
  s_lutNext = to;
  s_palNext = back;
  for (int i = 0; i < 200 && (s_palNext || s_lutNext); i++) vTaskDelay(1);
  return !s_palNext && !s_lutNext;
#else
  (void)colors;
  return false;
#endif
}

bool LB_RgbScreen::scanStats(uint32_t *frames, uint32_t *off, uint32_t *maxUs) {
#if SOC_LCD_RGB_SUPPORTED
  if (frames) *frames = s_frames;
  if (off) *off = s_off;
  if (maxUs) *maxUs = s_maxUs;
  return s_expectUs != 0;
#else
  (void)frames; (void)off; (void)maxUs; return false;
#endif
}
