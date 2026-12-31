#include <string.h>
#include "LonelyBinaryDisplay.h"

// ─── Backlight PWM ───────────────────────────────────────────────────────────
// ESP32 core 3.x replaced ledcSetup()/ledcAttachPin() with a single
// ledcAttach(), and moved ledcWrite() from a channel to a pin. Both spellings
// live here so sketches compile on either core — written once, not once per
// example.
#define LB_BL_PWM_FREQ 5000
#define LB_BL_PWM_BITS 8
#define LB_BL_PWM_CHANNEL 0

LB_Display::~LB_Display() {
  delete _touch;
  delete _tft;
  delete _bus;
  if (_fbOwned) free(_fb);
}

bool LB_Display::colorOrderIsBGR() const {
  if (_colorOrder == COLOR_RGB) return false;
  if (_colorOrder == COLOR_BGR) return true;
  return _panel->bgr;  // COLOR_AUTO: whatever the panel table says
}

bool LB_Display::setColorOrder(ColorOrder order) {
  _colorOrder = order;
  if (_tft) _tft->setColorOrder(colorOrderIsBGR());
  return true;
}

void LB_Display::setInverted(bool inverted) {
  _inverted = inverted;
  if (_tft) _tft->setInverted(inverted);
}

void LB_Display::setWiring(const LB_Wiring &wiring) {
  if (_tft) return;  // too late; begin() has already built the bus
  if (memcmp(&_wiring, &wiring, sizeof wiring)) _customWiring = true;   // same as the default is not custom
  _wiring = wiring;
}

void LB_Display::setWiring(const LB_WiringPar8 &wiring) {
  if (_tft) return;
  if (memcmp(&_wiringPar8, &wiring, sizeof wiring)) _customWiring = true;
  _wiringPar8 = wiring;
}

void LB_Display::setWiring(const LB_WiringRgb &w) {
  if (_tft) return;
  const LB_WiringRgb before = wiringRgb();
  if (memcmp(&before, &w, sizeof w)) _customWiring = true;
  _rgbBoard.hsync = w.hsync; _rgbBoard.vsync = w.vsync; _rgbBoard.de = w.de;
  _rgbBoard.pclk = w.pclk; _rgbBoard.backlight = w.backlight;
  for (int i = 0; i < 16; i++) _rgbBoard.data[i] = w.data[i];
  _rgbBoard.touchSda = w.touchSda; _rgbBoard.touchScl = w.touchScl;
  _rgbBoard.touchInt = w.touchInt; _rgbBoard.touchRst = w.touchRst;
  _rgbBoard.touchSck = w.touchSck; _rgbBoard.touchMiso = w.touchMiso;
  _rgbBoard.touchMosi = w.touchMosi; _rgbBoard.touchCs = w.touchCs;
  _rgbBoard.i2sBclk = w.i2sBclk; _rgbBoard.i2sWs = w.i2sWs; _rgbBoard.i2sDout = w.i2sDout;
  _rgbBoard.i2cSda = w.i2cSda; _rgbBoard.i2cScl = w.i2cScl;
}

// ─── Resolution ──────────────────────────────────────────────────────────────

uint8_t LB_Display::resolutionCount() const {
  if (!rgb()) return 1;
  return _panel->rgb->modes ? _panel->rgb->modeCount : 1;
}

static float modeHz(uint16_t w, uint16_t h, uint32_t pclk, uint16_t hp, uint16_t hb, uint16_t hf, uint16_t vp, uint16_t vb,
                    uint16_t vf) {
  return (float)pclk / ((float)(w + hp + hb + hf) * (float)(h + vp + vb + vf));
}

bool LB_Display::resolution(uint8_t i, uint16_t *w, uint16_t *h, float *hz) const {
  if (i >= resolutionCount()) return false;
  if (!rgb() || !_panel->rgb->modes) {
    if (w) *w = _panel->width;
    if (h) *h = _panel->height;
    if (hz) {
      const LB_RgbBoard *b = _panel->rgb;
      *hz = b ? modeHz(_panel->width, _panel->height, b->pclkHz, b->hsPulse, b->hsBack, b->hsFront, b->vsPulse, b->vsBack,
                       b->vsFront) : 0;
    }
    return true;
  }
  const LB_RgbMode &m = _panel->rgb->modes[i];
  if (w) *w = m.width;
  if (h) *h = m.height;
  if (hz) *hz = modeHz(m.width, m.height, m.pclkHz, m.hsPulse, m.hsBack, m.hsFront, m.vsPulse, m.vsBack, m.vsFront);
  return true;
}

void LB_Display::printResolutions(Print &out) const {
  out.printf("%s takes:\n", _panel->name);
  for (uint8_t i = 0; i < resolutionCount(); i++) {
    uint16_t w, h;
    float hz;
    resolution(i, &w, &h, &hz);
    // A size listed twice needs the rate as well; the first of the two is what (w, h) alone picks.
    bool twin = false;
    for (uint8_t j = 0; j < resolutionCount(); j++) {
      uint16_t w2, h2;
      if (j != i && resolution(j, &w2, &h2) && w2 == w && h2 == h) twin = true;
    }
    char call[40];
    if (twin) snprintf(call, sizeof call, "setResolution(%u, %u, %u)", w, h, (unsigned)(hz + 0.5f));
    else snprintf(call, sizeof call, "setResolution(%u, %u)", w, h);
    out.printf("  %-28s %.1f Hz%s\n", call, hz, i == 0 ? "   (default)" : "");
  }
}

float LB_Display::refreshHz() const {
  if (!rgb()) return 0;
  const LB_RgbBoard &b = _rgbBoard;
  return modeHz(_resW, _resH, b.pclkHz, b.hsPulse, b.hsBack, b.hsFront, b.vsPulse, b.vsBack, b.vsFront);
}

bool LB_Display::setResolution(uint16_t w, uint16_t h, uint8_t hz) {
  if (_tft) {
    Serial.println(F("[LB_Display] setResolution() must come before begin()."));
    return false;
  }
  for (uint8_t i = 0; i < resolutionCount(); i++) {
    uint16_t mw, mh;
    float mhz;
    resolution(i, &mw, &mh, &mhz);
    if (mw != w || mh != h || (hz && (uint8_t)(mhz + 0.5f) != hz)) continue;
    if (rgb() && _panel->rgb->modes) {
      const LB_RgbMode &m = _panel->rgb->modes[i];
      LB_RgbBoard &b = _rgbBoard;
      b.pclkHz = m.pclkHz;
      b.hsPulse = m.hsPulse; b.hsBack = m.hsBack; b.hsFront = m.hsFront;
      b.vsPulse = m.vsPulse; b.vsBack = m.vsBack; b.vsFront = m.vsFront;
      b.syncIdleHigh = m.syncIdleHigh;
      b.clkSrc = m.clkSrc;
    }
    _resW = w;
    _resH = h;
    return true;
  }
  Serial.printf("[LB_Display] %u x %u%s is not a resolution this board has been measured at. ", w, h, hz ? " at that rate" : "");
  printResolutions(Serial);
  return false;
}

bool LB_Display::setRgbScan(const LB_RgbScan &s) {
  if (_tft || !rgb()) return false;
  if (s.pclkHz) _rgbBoard.pclkHz = s.pclkHz;
  if (s.vsBack) _rgbBoard.vsBack = s.vsBack;
  if (s.dmaCopies) _rgbBoard.dmaCopies = s.dmaCopies;
  if (s.bounceLines) _rgbBoard.bounceLines = s.bounceLines;
  if (s.palette) {
    _rgbBoard.palette = 1;
    if (!_rgbBoard.dmaCopies) _rgbBoard.dmaCopies = 1;   // 256 colours are always fetched by DMA
  }
  return true;
}

LB_WiringRgb LB_Display::wiringRgb() const {
  const LB_RgbBoard &b = _rgbBoard;
  LB_WiringRgb w = {b.hsync, b.vsync, b.de, b.pclk, b.backlight, {},
                    b.touchSda, b.touchScl, b.touchInt, b.touchRst,
                    b.touchSck, b.touchMiso, b.touchMosi, b.touchCs,
                    b.i2sBclk, b.i2sWs, b.i2sDout, b.i2cSda, b.i2cScl};
  for (int i = 0; i < 16; i++) w.data[i] = b.data[i];
  return w;
}

static bool hasVcom(const LB_PanelDef *p) {
  return p->bus != LB_BUS_RGB && (p->driver == LB_DRV_ST7796 || p->driver == LB_DRV_ST7789);
}

bool LB_Display::setVcom(uint8_t value) {
  if (!hasVcom(_panel) || value > 0x3F) return false;
  if (_tft && !_tft->setVcom(value)) return false;
  _vcomOverride = value;   // before begin(), begin() sends it
  return true;
}

int16_t LB_Display::vcom() const {
  if (_tft) return _tft->vcom();
  if (!hasVcom(_panel)) return -1;
  if (_vcomOverride >= 0) return _vcomOverride;
  return _panel->vcomSet ? _panel->vcom : -1;
}

float LB_Display::vcomVolts() const {
  const int16_t v = vcom();
  if (v < 0) return 0;
  return (_panel->driver == LB_DRV_ST7796 ? 0.5f : 0.1f) + 0.025f * v;
}

bool LB_Display::begin(bool useCanvas) {
  if (_tft) return true;  // already up

  // Boards that switch the panel's supply (setPowerPin) need it on before the
  // first command, and the panel needs a moment to come out of power-on reset.
  if (_powerPin >= 0) {
    pinMode(_powerPin, OUTPUT);
    digitalWrite(_powerPin, _powerActiveLow ? LOW : HIGH);
    delay(_powerSettleMs);
  }

  const int32_t spiHz = _spiHzOverride ? _spiHzOverride : _panel->spiHz;

  if (rgb()) {
    // No bus and no controller: the S3 scans the panel out of a framebuffer
    // that the driver allocates in PSRAM.
    _tft = new LB_RgbScreen(_panel, _rgbBoard, _resW, _resH);
  } else if (par8()) {
    _bus = new LB_TFTPar8Bus(_wiringPar8.data, _wiringPar8.wr, _wiringPar8.dc,
                             _wiringPar8.cs, _wiringPar8.rd);
    _tft = new LB_TFT(_bus, _panel, _wiringPar8.rst);
  } else {
    _bus = new LB_TFTSpiBus(_wiring.dc, _wiring.cs, _wiring.sclk, _wiring.mosi,
                            _wiring.spiHost, _wiring.miso);
    // ILI9486 and ILI9488 take 18-bit colour only over SPI.
    if (_panel->driver == LB_DRV_ILI9486) static_cast<LB_TFTSpiBus *>(_bus)->setPixel18(true);
    // Arduino_GFX opens the ST7789 in SPI mode 3 on ESP32. Some modules tie CS
    // low, and there the idle-high clock of mode 3 is what the chip needs to
    // stay in step; mode 0 left two such panels blank.
    if (_panel->driver == LB_DRV_ST7789) static_cast<LB_TFTSpiBus *>(_bus)->setMode(SPI_MODE3);
    // ST7305 is 1 bit per pixel in a layout of its own, so it has its own driver.
    if (_panel->driver == LB_DRV_ST7305)
      _tft = new LB_ST7305(_bus, _panel, _wiring.rst);
    else
      _tft = new LB_TFT(_bus, _panel, _wiring.rst);
  }
  // Colour order and inversion go in here, so anything set before begin()
  // is what the panel comes up with. _inverted starts as the panel table's
  // value (see the constructor) - if it started as false, every panel whose
  // table says invert: true would come up as a photo negative.
  if (!_tft->begin(spiHz, colorOrderIsBGR(), _inverted)) {
    Serial.println(F("[LB_Display] panel begin failed — check the wiring, "
                     "DC in particular."));
    delete _tft;
    _tft = nullptr;
    delete _bus;
    _bus = nullptr;
    return false;
  }

  // After the panel's own VCOM (applied in LB_TFT::begin), so a sketch's wins.
  if (_vcomOverride >= 0) _tft->setVcom((uint8_t)_vcomOverride);

  if (_tft->framebuffer()) {
    // An RGB panel cannot exist without a framebuffer, so there is always a
    // canvas, whatever was asked for - and it is the one being scanned out.
    _fb = _tft->framebuffer();
    _fbInPsram = true;
    _fbOwned = false;
  } else if (useCanvas || (rgb() && _rgbBoard.palette)) {
    // (256 colours: the driver has no RGB565 buffer to draw into, so there is always a canvas, and flush() reduces it.)
    // The panel is already at its rotation, so this is the shape the canvas
    // draws in. PSRAM first; the smaller panels also fit in internal RAM.
    const size_t bytes = (size_t)_tft->width() * _tft->height() * 2;
    _fb = (uint16_t *)heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    _fbInPsram = _fb != nullptr;
    if (!_fb) _fb = (uint16_t *)heap_caps_malloc(bytes, MALLOC_CAP_8BIT);
    if (_fb) {
      memset(_fb, 0, bytes);
    } else {
      // begin(true) is a preference, not a requirement: draw straight at the
      // panel rather than failing, and hasCanvas() reports which one you got.
      Serial.printf("[LB_Display] no room for a %d x %d framebuffer "
                    "(%lu bytes) — drawing direct instead. Enable "
                    "Tools > PSRAM if your board has it.\n",
                    _tft->width(), _tft->height(), (unsigned long)bytes);
    }
  }

  // Attach the backlight PWM and turn it on, exactly as the MicroPython begin()
  // does. Without this, _blReady stays false and backlight() returns at its
  // first line — so display.backlight(255) did nothing, and selfTest()'s
  // backlight sweep was silently skipped.
  backlightBegin();
  backlight(255);

  // Hand the driver and the framebuffer (if any) to the LB_Panel adapter, so
  // LB_Canvas draws through it.
  attach(_tft, _fb);
  touchBegin();
  return true;
}

void LB_Display::touchBegin() {
  if (_panel->touch == LB_TOUCH_NONE) return;
  // A board carries its own touch pins; the square series has them in its
  // parallel wiring set.
  LB_TouchPins pins = {};
  if (rgb()) {
    const LB_RgbBoard *b = &_rgbBoard;
    pins = {b->touchSda, b->touchScl, b->touchInt, b->touchRst,
            b->touchSck, b->touchMiso, b->touchMosi, b->touchCs};
  } else if (_panel->bus == LB_BUS_SPI && !_panel->spi) {
    // A capacitive SPI panel on the standard breakout: its I2C pins are part of
    // the MCU's wiring set, like the display's.
    pins = {_wiring.touchSda, _wiring.touchScl, _wiring.touchInt, _wiring.touchRst,
            -1, -1, -1, -1};
  } else if (_panel->spi) {
    // Resistive touch on the display's own SPI bus: same SCLK/MISO/MOSI, its
    // own CS and IRQ, and the display's SPIClass rather than a second claim on
    // the pins.
    const LB_SpiBoard &b = *_panel->spi;
    pins = {-1, -1, b.touchIrq, -1, _wiring.sclk, _wiring.miso, _wiring.mosi, b.touchCs};
    pins.spi = static_cast<LB_TFTSpiBus *>(_bus)->spi();
  } else {
    pins = {_wiringPar8.touchSda, _wiringPar8.touchScl, _wiringPar8.touchInt, _wiringPar8.touchRst,
            -1, -1, -1, -1};
  }
  _touch = LB_Touch::create(_panel->touch, pins);
  if (!_touch) {
    static const char *kHeader[] = {"", "LB_TouchGT911.h", "LB_TouchXPT2046.h", "LB_TouchIT7259.h", "LB_TouchCST816.h", "LB_TouchNS2009.h"};
    Serial.printf("[LB_Display] this panel has touch - #include <%s> to use it. "
                  "The display works without.\n", kHeader[_panel->touch]);
    return;
  }
  _touch->setOrientation(_panel->touchSwapXY, _panel->touchFlipX, _panel->touchFlipY);
  _touch->setRawRange(_panel->touchRaw);
  // A resistive panel has no resolution of its own: it reports in screen pixels.
  _touch->setScreenSize(_panel->width, _panel->height);
  _touch->setRotation(_tft->rotation());
  if (!_touch->begin()) {
    Serial.println(F("[LB_Display] touch controller did not answer - check SDA/SCL. "
                     "The display works without."));
    delete _touch;
    _touch = nullptr;
  }
}

void LB_Display::pushImage(int16_t x, int16_t y, int16_t w, int16_t h,
                           const uint16_t *px) {
  if (!_tft || !px) return;
  if (!_fb) {
    _tft->pushImage(x, y, w, h, px);
    return;
  }
  // Into the framebuffer, clipped; it reaches the panel on flush().
  const int16_t fw = _tft->width(), fh = _tft->height();
  for (int16_t r = 0; r < h; r++) {
    const int16_t yy = y + r;
    if (yy < 0 || yy >= fh) continue;
    int16_t x0 = x < 0 ? 0 : x;
    int16_t x1 = x + w > fw ? fw : x + w;
    if (x1 <= x0) return;
    memcpy(_fb + (size_t)yy * fw + x0, px + (size_t)r * w + (x0 - x),
           (size_t)(x1 - x0) * 2);
  }
}

void LB_Display::setRotation(uint8_t r) {
  if (!_tft) return;
  r &= 3;
  if (_fb && ((r ^ _tft->rotation()) & 1)) {
    // Portrait <-> landscape would need a framebuffer of the other shape, and
    // the one we allocated is the wrong way round. Refuse rather than render
    // into a mis-shaped buffer.
    Serial.println(F("[LB_Display] cannot switch between portrait and "
                     "landscape while a canvas is allocated — use begin() "
                     "without a canvas to rotate that far."));
    return;
  }
  _tft->setRotation(r);
  LB_Canvas::setRotation(r);  /* keep the canvas's idea of rotation in step */
  if (_touch) _touch->setRotation(r);
}

// ─── Backlight ───────────────────────────────────────────────────────────────

void LB_Display::backlightBegin() {
  if (!_blPolarityForced) _blActiveLow = _panel->blActiveLow;
  // Every panel in the range dims, so the backlight is always driven by LEDC
  // rather than digitalWrite. backlight(255) is simply full brightness, which
  // makes the on/off case a special case of the same call.
  if (blPin() < 0) return;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(blPin(), LB_BL_PWM_FREQ, LB_BL_PWM_BITS);
#else
  ledcSetup(LB_BL_PWM_CHANNEL, LB_BL_PWM_FREQ, LB_BL_PWM_BITS);
  ledcAttachPin(blPin(), LB_BL_PWM_CHANNEL);
#endif
  _blReady = true;
}

void LB_Display::setBacklightActiveLow(bool activeLow) {
  _blActiveLow = activeLow;
  _blPolarityForced = true;
  backlight(_blLevel);   // re-apply at the new polarity straight away
}

void LB_Display::backlight(uint8_t level) {
  if (!_blReady || blPin() < 0) return;

  // Active-low panels want a LOW duty cycle to be bright. Getting this
  // backwards is the classic "why is my screen dark at 255" bug — it is
  // decided by the panel table, not by the sketch.
  _blLevel = level;
  uint8_t duty = _blActiveLow ? (uint8_t)(255 - level) : level;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(blPin(), duty);
#else
  ledcWrite(LB_BL_PWM_CHANNEL, duty);
#endif
}

// ─── Diagnostics ─────────────────────────────────────────────────────────────

void LB_Display::printInfo(Print &out) const {
  static const char *kDrivers[] = {"ST7735", "ST7789", "ST7796", "NV3007",
                                   "ILI9341", "ILI9488", "RGB (no controller)", "ILI9327", "ILI9486", "ST7305", "ILI9342", "GC9A01", "GC9306", "GC9307", "NV3041A"};
  out.println(F("---- Lonely Binary Display ----"));
  out.printf("Panel      : %s (%s)\n", _panel->name, _panel->id);
  out.printf("Driver IC  : %s\n", kDrivers[_panel->driver]);
  out.printf("Resolution : %dx%d  (native %dx%d, rotation %d)\n",
             width(), height(), _panel->width, _panel->height, _panel->rotation);
  if (rgb())
    out.printf("Bus        : 16-bit RGB, pixel clock %lu Hz, %ux%u @ %.1f Hz%s\n", (unsigned long)_rgbBoard.pclkHz, _resW, _resH,
               refreshHz(), _rgbBoard.hdmiTx == LB_HDMI_TX_SII9022 ? (hdmiConnected() ? ", HDMI connected" : ", HDMI not connected") : "");
  else if (par8())
    out.println(F("Bus        : 8-bit parallel"));
  else
    out.printf("SPI clock  : %ld Hz%s\n",
               (long)(_spiHzOverride ? _spiHzOverride : _panel->spiHz),
               _spiHzOverride ? "  (overridden)" : "");
  out.printf("Backlight  : PWM, active %s%s%s\n",
             _blActiveLow ? "LOW" : "HIGH",
             _blPolarityForced ? " (forced)" : "",
             blPin() < 0 ? "  (no pin — not driven)" : "");
  out.printf("Board      : %s%s\n", LB_WIRING_NAME,
             _customWiring ? "  (custom wiring)" : "");
  if (rgb()) {
    const LB_RgbBoard *b = &_rgbBoard;
    out.printf("Pins       : fixed by the board. DE=%d VSYNC=%d HSYNC=%d PCLK=%d BL=%d\n",
               b->de, b->vsync, b->hsync, b->pclk, b->backlight);
  } else if (par8()) {
    const LB_WiringPar8 &w = _wiringPar8;
    out.printf("Pins       : D0-D7=%d,%d,%d,%d,%d,%d,%d,%d WR=%d DC=%d RD=%d CS=%d RST=%d BL=%d\n",
               w.data[0], w.data[1], w.data[2], w.data[3], w.data[4], w.data[5],
               w.data[6], w.data[7], w.wr, w.dc, w.rd, w.cs, w.rst, w.backlight);
  } else {
    out.printf("Pins       : CS=%d RST=%d DC=%d MOSI=%d SCLK=%d BL=%d\n",
               _wiring.cs, _wiring.rst, _wiring.dc,
               _wiring.mosi, _wiring.sclk, _wiring.backlight);
  }
  if (_powerPin >= 0)
    out.printf("Power pin  : GPIO%d, on = %s\n", _powerPin, _powerActiveLow ? "LOW" : "HIGH");
  if (_panel->touch != LB_TOUCH_NONE) {
    static const char *kTouch[] = {"none", "GT911 (capacitive)", "XPT2046 (resistive)", "IT7259 (capacitive)", "CST816 (capacitive)", "NS2009 (resistive)"};
    out.printf("Touch      : %s %s\n", kTouch[_panel->touch], _touch ? "(running)" : "(not started)");
  }
  out.printf("Colour     : %s%s, %sinverted%s\n",
             colorOrderIsBGR() ? "BGR" : "RGB",
             _colorOrder == COLOR_AUTO ? "" : " (forced)",
             _inverted ? "" : "not ",
             _inverted == _panel->invert ? "" : " (forced)");
  if (vcom() >= 0)
    out.printf("VCOM       : 0x%02X (%.3f V)%s\n", vcom(), vcomVolts(),
               _vcomOverride >= 0 ? "  (set by sketch)" : _panel->vcomSet ? "  (panel table)" : "");
  out.printf("Framebuffer: %s%s\n", !_fb ? "no (direct)"
                                   : _fbInPsram ? "yes (PSRAM)" : "yes (internal RAM)",
             framebuffer2() ? ", double buffered" : "");
  // A customer whose screen misbehaves pastes this whole block into an AI
  // assistant. Carrying the URL means the assistant is handed the library's
  // real API along with the symptom, instead of guessing from TFT_eSPI.
  out.println(F("AI reference: https://raw.githubusercontent.com/"
                "Lonely-Binary/LonelyBinaryDisplay/main/llms.txt"));
  out.println(F("-------------------------------"));
}

void LB_Display::selfTest() {
  if (!_tft) return;
  const int16_t w = width(), h = height();

  // Everything below draws through LB_Canvas rather than through gfx(), which
  // is the point of the migration: this same body would run on VGA or on
  // e-paper. It is also the self-test, so if the canvas path is wrong on a
  // real panel, this is where it shows.
  //
  // Colours are lb_color_t, NOT the RGB565 names. Handing an lb_color_t to a
  // gfx() call truncates it silently - see LB_Colors.h.

  // 1. Solid colours - confirms the panel, the wiring and the colour order.
  const lb_color_t solids[] = {LB_RED, LB_GREEN, LB_BLUE};
  const char *names[] = {"RED", "GREEN", "BLUE"};
  for (int i = 0; i < 3; i++) {
    fillScreen(solids[i]);
    setTextColor(LB_WHITE);
    setTextSize(2);
    drawString(names[i], 4, h / 2 - 8);
    flush();
    delay(700);
  }

  // 2. Backlight sweep. Every panel in the range dims, so this runs on all of
  //    them - and it is the quickest way to spot a polarity mistake, because a
  //    panel wired the other way round sweeps backwards.
  if (blPin() >= 0) {
    fillScreen(LB_WHITE);
    setTextColor(LB_BLACK);
    setTextSize(1);
    drawString("Backlight sweep", 4, 4);
    flush();
    for (int v = 255; v >= 30; v -= 5) { backlight(v); delay(8); }
    for (int v = 30; v <= 255; v += 5) { backlight(v); delay(8); }
  }

  // 3. Colour bars + panel identity.
  fillScreen(LB_BLACK);
  const lb_color_t bars[] = {LB_RED, LB_GREEN, LB_BLUE, LB_YELLOW,
                             LB_MAGENTA, LB_CYAN, LB_WHITE, LB_GRAY};

  // The text goes in rows from the top, each as tall as its font, and the bars
  // start below it. A row too wide for the screen drops to the 5x8 font. Where
  // the rows would take over half the height (the landscape strips are 76 to
  // 170 px tall), the name and the size share one, then the title shrinks.
  char wh[24], nameAndWh[80];
  snprintf(wh, sizeof(wh), "%dx%d", w, h);
  snprintf(nameAndWh, sizeof(nameAndWh), "%s  %s", _panel->name, wh);
  struct Row { const char *text; uint8_t size; };
  Row rows[] = {{"LonelyBinary", (uint8_t)(w >= 200 ? 2 : 1)}, {_panel->name, 1}, {wh, 1}};
  int rowCount = 3;
  const LB_Font *sketchFont = font();
  auto useStyle = [&](const Row &r) {
    setFont(sketchFont);
    setTextSize(r.size);
    if (textWidth(r.text) > w - 4) setFont(&LB_Font5x8);
  };
  auto textBottom = [&]() {
    int16_t y = 4;
    for (int i = 0; i < rowCount; i++) { useStyle(rows[i]); y += fontHeight() + 2; }
    return y;
  };
  if (textBottom() > h / 2) {
    const Row joined = {nameAndWh, 1};
    useStyle(joined);
    if (textWidth(nameAndWh) <= w - 4) { rows[1] = joined; rowCount = 2; }
  }
  if (textBottom() > h / 2) rows[0].size = 1;

  const int16_t textEnd = textBottom();
  const int16_t barTop = textEnd > h / 3 ? textEnd : h / 3;
  const int16_t barH = (h - barTop) / 8;
  for (int i = 0; i < 8; i++) {
    fillRect(0, barTop + i * barH, w, barH, bars[i]);
  }

  setTextColor(LB_WHITE);
  int16_t y = 4;
  for (int i = 0; i < rowCount; i++) {
    useStyle(rows[i]);
    drawString(rows[i].text, 4, y);
    y += fontHeight() + 2;
  }
  setFont(sketchFont);
  setTextSize(1);
  flush();
}
