/*
  LonelyBinaryDisplay — one-line setup for every Lonely Binary display.

  Every panel in the range plugs into the same 15-pin FPC breakout, so swapping
  a screen is a hardware no-op. This library makes it a software no-op:

      #include <LonelyBinaryDisplay.h>

      LB_Display display(LB_TFT_24);      // <- the ONLY line that changes

      void setup() {
        display.begin();
        display.fillScreen(LB_BLACK);
        display.setTextColor(LB_WHITE);
        display.drawString("Hello", 10, 10);
        display.flush();
      }

  The panel constant resolves the driver IC, resolution, inversion, column/row
  offsets, SPI clock and backlight polarity from the table in LB_Panels.h; the
  GPIOs come from LB_Wiring.h and follow the board you picked in Tools > Board.
  Both files are generated from panels.yaml — see tools/gen_panels.py.

  The panel driver is this library's own (LB_TFT.h); nothing from Arduino_GFX
  is used any more.

  MIT License · Lonely Binary
*/
#ifndef LONELY_BINARY_DISPLAY_H
#define LONELY_BINARY_DISPLAY_H

#include <Arduino.h>
#include "LB_TFTPanel.h"
#include "LB_TFTPar8Bus.h"
#include "LB_RgbScreen.h"
#include "LB_ST7305.h"
#include "LB_Touch.h"
#include "LB_Colors.h"
#include "LB_Panels.h"
#include "LB_Wiring.h"
#include "LB_HdmiSii9022.h"

// Renamed in 0.2.0: the VGA board is not tied to 800x600, so its constant names the board (16-bit, 5-6-5 ladder) and the
// resolution is chosen with setResolution(). The old name still works, with the old default (800x600), and warns.
[[deprecated("LB_VGA_800X600 is now LB_VGA_16BIT (same board, same 800x600 default; other sizes via setResolution())")]]
static inline const LB_PanelDef *LB_VGA_800X600_renamed() { return LB_VGA_16BIT; }
#define LB_VGA_800X600 (LB_VGA_800X600_renamed())

// The pins of a 16-bit RGB board (the VGA board, the Sunton boards). The timings
// belong to the screen and stay in the panel table; only the GPIOs are here.
// Data pins in LCD_CAM order: B0-B4, G0-G5, R0-R4. -1 = not wired.
struct LB_WiringRgb {
  int8_t hsync, vsync, de, pclk, backlight;
  int8_t data[16];
  int8_t touchSda, touchScl, touchInt, touchRst;   // I2C touch
  int8_t touchSck, touchMiso, touchMosi, touchCs;  // SPI touch
  int8_t i2sBclk, i2sWs, i2sDout;                  // the board's I2S audio input (LB_HDMI_RGB: HDMI sound), -1 = none
  int8_t i2cSda, i2cScl;                           // the HDMI transmitter's I2C (LB_HDMI_RGB), -1 = none
};

// How an RGB panel is scanned out of PSRAM, for a board that shares the PSRAM with a lot else, Wi-Fi for example. 0 = as it is.
struct LB_RgbScan {
  uint32_t pclkHz;       // pixel clock
  uint16_t vsBack;       // lines between the vertical sync and the picture
  uint8_t  dmaCopies;    // DMA channels that refill the scan-out in place of the CPU, 1 to 4
  uint8_t  bounceLines;  // lines in each of the two buffers in internal RAM; height / lines must be even
  uint8_t  palette;      // 1 = 256 colours: half the PSRAM traffic, the mode that stays clean with Wi-Fi on (docs/hdmi.md)
};

class LB_Display : private LB_TFTPanel, public LB_Canvas {
 public:
  /*
   * LB_Display IS a drawing surface, the same way LB_VGA is. That is what lets
   * one function serve every product:
   *
   *     void drawGauge(LB_Canvas &c, float value);   // TFT, VGA and e-paper
   *
   * Before this the library handed back an Arduino_GFX and e-paper would have
   * handed back a GxEPD2_GFX, which share no base class - hence the old rule
   * about always writing `auto *gfx`. Both the rule and gfx() are gone: the
   * driver is our own now, and there is no Arduino_GFX object to hand back.
   *
   * Base order and private inheritance: LB_TFTPanel must be constructed before
   * LB_Canvas is handed a reference to it, and both declare flush(), so the
   * using-declarations below pick the canvas side explicitly. Private
   * inheritance alone would not do it - C++ looks names up before it checks
   * access, so the call would stay ambiguous.
   */
  explicit LB_Display(const LB_PanelDef *panel)
      : LB_TFTPanel(), LB_Canvas(*static_cast<LB_TFTPanel *>(this)), _panel(panel),
        _inverted(panel->invert) {
    // A loose parallel module carries its own pins; the square series uses
    // LB_WIRING_PAR8. setWiring() still overrides either.
    if (panel->spi) {
      const LB_SpiBoard &b = *panel->spi;
      _wiring.cs = b.cs; _wiring.rst = b.rst; _wiring.dc = b.dc;
      _wiring.mosi = b.mosi; _wiring.miso = b.miso; _wiring.sclk = b.sclk;
      _wiring.backlight = b.backlight;   // spiHost stays the MCU's
    }
    if (panel->rgb) _rgbBoard = *panel->rgb;
    _resW = panel->width;
    _resH = panel->height;
    if (panel->par8) {
      const LB_Par8Board &b = *panel->par8;
      for (int i = 0; i < 8; i++) _wiringPar8.data[i] = b.data[i];
      _wiringPar8.wr = b.wr; _wiringPar8.dc = b.dc; _wiringPar8.rst = b.rst;
      _wiringPar8.backlight = b.backlight;
      _wiringPar8.cs = b.cs; _wiringPar8.rd = b.rd;
      _wiringPar8.touchSda = b.touchSda; _wiringPar8.touchScl = b.touchScl;
      _wiringPar8.touchInt = b.touchInt; _wiringPar8.touchRst = b.touchRst;
    }
  }

  using LB_Canvas::flush;
  using LB_Canvas::sleep;
  using LB_Canvas::supportsPartial;
  using LB_Canvas::paletteSize;
  using LB_Canvas::setPaletteColor;
  using LB_Canvas::width;
  using LB_Canvas::height;
  ~LB_Display();

  // ── Using your own wiring ────────────────────────────────────────────────
  //
  // By default the GPIOs come from LB_Wiring.h, which is the Lonely Binary
  // breakout on the board you selected in Tools > Board. On your own PCB, or
  // on a dev board where those pins are taken, start from that default and
  // change only what differs — you inherit the SPI host that is correct for
  // your MCU, which is worth having because the bus constants are not the same
  // on an ESP32-S3 as on a classic ESP32 (VSPI does not even exist on the S3).
  //
  //     LB_Wiring pins = LB_WIRING;   // the kit wiring for this board
  //     pins.cs = 5;                  // ...change what is different
  //     pins.backlight = -1;          // -1 = this board has no backlight pin
  //     display.setWiring(pins);
  //     display.begin();
  //
  // Must be called before begin(); afterwards it does nothing.
  void setWiring(const LB_Wiring &wiring);

  // The same for the square series, which is 8-bit parallel with I2C touch:
  //
  //     LB_WiringPar8 pins = LB_WIRING_PAR8;
  //     pins.data[5] = 12;            // this board has D5 on GPIO12
  //     pins.rst = -1;                // panel reset not wired
  //     display.setWiring(pins);
  //
  // Which of the two applies is decided by the panel constant, not by you.
  void setWiring(const LB_WiringPar8 &wiring);

  // The same for a 16-bit RGB board (the VGA board): the GPIOs only, the
  // timings stay with the panel.
  //
  //     LB_WiringRgb pins = display.wiringRgb();   // this board's default
  //     pins.hsync = 2;
  //     pins.data[0] = 11;                         // B0
  //     display.setWiring(pins);
  void setWiring(const LB_WiringRgb &wiring);
  LB_WiringRgb wiringRgb() const;

  // ── Resolution (the RGB boards: VGA and HDMI) ─────────────────────────────
  //
  // A VGA or HDMI board is not a screen of one size: the S3 sends whatever
  // timing it is told to. The board constant starts at its default resolution
  // (LB_VGA_16BIT 800x600, LB_HDMI_RGB 640x480, LB_HDMI_VGA 720x576);
  // setResolution() picks another from the ones measured on that board.
  //
  //     LB_Display display(LB_HDMI_RGB);
  //     display.setResolution(800, 600);   // before begin()
  //     display.begin();
  //
  // hz picks between two timings of the same size; 0 = the first one listed.
  // Returns false - and lists what the board does take on Serial - for a size
  // the board has not been measured at, after begin(), or on a panel with a
  // size of its own (a TFT is always its native size). width() and height()
  // follow the resolution chosen.
  bool setResolution(uint16_t width, uint16_t height, uint8_t hz = 0);
  // The resolutions this board takes, for a menu or a demo that steps through
  // them: index 0 is the default. hz is the refresh rate the timing produces.
  uint8_t resolutionCount() const;
  bool resolution(uint8_t index, uint16_t *width, uint16_t *height, float *hz = nullptr) const;
  void printResolutions(Print &out = Serial) const;
  // The refresh rate of the resolution in use (0 on a panel with a controller).
  float refreshHz() const;
  // An RGB picture that jumps sideways or shows stripes while Wi-Fi or another
  // task is busy is not refilled from PSRAM in time. Before begin():
  //     display.setRgbScan({20000000, 40, 2, 20});   // pixel clock, back porch, DMA copies, lines
  // Two DMA copies take the work off the CPU; a slower clock needs less of the
  // PSRAM. 20 lines of 1024 pixels take 80 KB of internal RAM. false on a panel
  // that is not RGB, or after begin(). After setResolution(), if you use both.
  //
  // 256 colours, for a picture that must stay clean while Wi-Fi is working
  // (the HDMI board at 800 x 600, see docs/hdmi.md). The picture is kept in
  // PSRAM as one byte a pixel, so the scan-out reads half as much:
  //     display.setRgbScan({0, 0, 1, 20, 1});          // the last 1 = 256 colours
  //     display.begin(true);                           // true = draw into a canvas
  // Then draw as always and flush(): the colours are reduced to 256 fixed
  // ones (3 bits red, 3 green, 2 blue). Or bring whole pages with their own
  // 256 colours, see paletteBuffer(). Needs Arduino core 4.x on an ESP32-S3.
  bool setRgbScan(const LB_RgbScan &scan);
  // 256-colour mode only. paletteBuffer() is the page that is NOT on screen:
  // width() x height() bytes, one colour number a pixel; nullptr in any other
  // mode. Fill it, then paletteShow(colors) with that page's 256 RGB565
  // colours: the whole page and its colours change together at the next
  // frame. false when it did not within 200 ms. Drawing calls and flush()
  // write to the page on screen with the fixed colours, so use one way or the
  // other, not both.
  uint8_t *paletteBuffer() { return _tft ? _tft->paletteBuffer() : nullptr; }
  bool paletteShow(const uint16_t *colors) { return _tft && _tft->paletteShow(colors); }
  // The pixel clock of the resolution in use, in Hz (0 on a panel with a controller).
  uint32_t pixelClockHz() const { return rgb() ? _rgbBoard.pclkHz : 0; }

  // ── HDMI (LB_HDMI_RGB) ───────────────────────────────────────────────────
  //
  // begin() sets the board's SiI9022A transmitter up; unplugging and
  // re-plugging the cable is handled in the background. hdmiConnected() is
  // true while a monitor is plugged in and powered; hdmiRestarts() counts how
  // often the transmitter was set up again since begin(). Both are false / 0
  // on any other board.
  bool hdmiConnected() const { return rgb() && _rgbBoard.hdmiTx == LB_HDMI_TX_SII9022 && LB_HdmiSii9022::connected(); }
  uint32_t hdmiRestarts() const { return rgb() && _rgbBoard.hdmiTx == LB_HDMI_TX_SII9022 ? LB_HdmiSii9022::restarts() : 0; }

  // Override the panel table's SPI clock. Useful when your own wiring has
  // longer traces or a ribbon extension and the default rate is marginal —
  // symptoms are a scrambled or half-drawn image. Must be called before
  // begin(); pass 0 to go back to the panel default.
  void setSpiHz(int32_t hz) { _spiHzOverride = hz; }

  // A GPIO that switches the panel's supply on, for boards that power the
  // display through a load switch (SpinDeck: IO48, LOW = on). begin() drives
  // it to the "on" level and waits for the panel to wake before talking to it.
  // Before begin(); -1 (the default) = the panel is always powered.
  //     display.setPowerPin(48, true);   // pin, activeLow
  void setPowerPin(int8_t pin, bool activeLow = false, uint16_t settleMs = 120) {
    _powerPin = pin; _powerActiveLow = activeLow; _powerSettleMs = settleMs;
  }

  const LB_Wiring &wiring() const { return _wiring; }
  const LB_WiringPar8 &wiringPar8() const { return _wiringPar8; }

  // ── Colour order and inversion ───────────────────────────────────────────
  //
  // Two panels with the same controller can be wired to their glass with the
  // red and blue channels swapped, and can sit at rest inverted or not. The
  // panel table carries the right answer for every screen we sell, so you
  // normally touch neither of these. They are here for a panel we have not
  // characterised yet, and for bench work.
  //
  // Read the symptom off the screen — send pure red, green and blue and see
  // what comes back:
  //
  //     red -> blue,   blue -> red        colour order is wrong
  //     black -> white                    inversion is wrong
  //     red -> yellow, green -> magenta,
  //     blue -> cyan                      BOTH are wrong
  //
  // Both work at any time, before or after begin(), on every controller: the
  // colour order is one bit in MADCTL and inversion is one command. (Under
  // Arduino_GFX, ST7735 took the order as a constructor argument, so there it
  // had to precede begin(). That restriction went with it.) setColorOrder()
  // still returns bool so existing sketches compile; it is always true.
  enum ColorOrder { COLOR_AUTO, COLOR_RGB, COLOR_BGR };
  bool setColorOrder(ColorOrder order);
  void setInverted(bool inverted);

  bool colorOrderIsBGR() const;
  bool inverted() const { return _inverted; }

  // Backlight polarity. Like the two above, the panel table already knows this
  // for every screen we sell; this is for a bare panel, or for settling an
  // argument on the bench. Symptom of getting it wrong: backlight(255) is dark
  // and backlight(0) is bright — the whole scale runs backwards.
  //
  // Runtime, because duty is computed on every call.
  void setBacklightActiveLow(bool activeLow);
  bool backlightActiveLow() const { return _blActiveLow; }

  // ── VCOM ─────────────────────────────────────────────────────────────────
  //
  // The common-electrode voltage of the LCD. When it does not suit the glass,
  // a still picture shimmers on its mid tones - greys, skin, sky - as if the
  // backlight were unsteady, while black, white and saturated colours look
  // fine. The panel table carries a value where one has been measured (0x05
  // on the 3.5 inch); everywhere else the controller's init table stands.
  //
  //     display.begin();
  //     display.setVcom(0x05);     // 0x00-0x3F; examples/01_Start_Here/VcomTune finds yours
  //
  // ST7796: 0.5 V + 0.025 V x value (init table 0x18 = 1.1 V).
  // ST7789: 0.1 V + 0.025 V x value (init table 0x19 = 0.725 V).
  // Returns false on any other controller, or for a value above 0x3F. Works
  // before begin() too (it is applied there) and at any time after.
  bool setVcom(uint8_t value);
  // The value in use, or -1 where the controller has none (and before begin()
  // when neither the panel table nor setVcom() gave one).
  int16_t vcom() const;
  // vcom() in volts, or 0 where there is none.
  float vcomVolts() const;

  // Bring up SPI, the panel and the backlight, and turn the backlight on.
  // Returns false if the panel driver refuses to start (almost always a wiring
  // fault — check DC first).
  //
  // useCanvas allocates a full RGB565 framebuffer and draws into that, pushing
  // to the panel on flush(). It removes the flicker you get when redrawing
  // large text in place, and it is what LVGL wants. It needs
  // width * height * 2 bytes: PSRAM is used when the board has it, and the
  // smaller panels (up to about 128 x 160) also fit in internal RAM. A canvas is
  // a preference, not a requirement: if the allocation fails, begin() says so
  // on Serial and draws straight at the panel instead of failing. So it is
  // always safe to ask for one; hasCanvas() reports which you got.
  bool begin(bool useCanvas = false);

  // True once begin() has brought the panel up.
  bool begun() const { return _tft != nullptr; }

  // Reflective LCD (RLCD) only: true drops the panel to its low-power refresh,
  // false returns to the fast one. Frames can be sent in either; in the low one
  // they show up at the panel's next refresh. A no-op on every other panel.
  //
  // hz is the low-power refresh rate: 0.25, 0.5, 1, 2, 4 or 8 (the nearest is
  // used). The slower, the less current: on the 2.13 inch board in deep sleep,
  // 1 Hz measured 39 uA in all and 8 Hz 81 uA. 1 Hz suits a picture that holds
  // still; a clock that shows seconds wants 2, so no second is skipped. Calling
  // it again while low just changes the rate.
  //
  //     display.lowPower(true);        // 1 Hz
  //     display.lowPower(true, 2);     // 2 Hz, for a seconds display
  //     display.lowPower(false);       // back to the fast refresh
  void lowPower(bool low, float hz = 1.0f) { if (_tft) _tft->setLowPower(low, hz); }

  // Push a w x h block of RGB565 pixels (as the CPU holds them, row-major).
  // Clipped to the screen. With a framebuffer this copies into it and shows on
  // the next flush(), like everything else drawn through the canvas; without
  // one it goes straight to the panel. This is what the LVGL library uses for
  // its partial-render mode.
  void pushImage(int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t *px);

  /* Renamed from panel(): LB_Canvas::panel() returns the LB_Panel this canvas
   * draws through, which is a different thing with the same old name. */
  const LB_PanelDef *panelDef() const { return _panel; }
  bool hasCanvas() const { return _fb != nullptr; }

  // The RGB565 framebuffer when begin(true) was used, else nullptr. LVGL
  // renders straight into this instead of into a buffer of its own, which
  // makes the flush callback a no-op — see the Lonely Binary LVGL library.
  uint16_t *framebuffer() const { return _fb; }

  // Double buffering, on a panel scanned out of memory (the RGB boards): the
  // second buffer, or nullptr; and present(buf), which puts `buf` on screen at
  // the next vertical blank and returns once it is. The LVGL library uses these
  // to draw without tearing. Plain drawing ignores them and uses framebuffer().
  uint16_t *framebuffer2() const { return _tft ? _tft->framebuffer2() : nullptr; }
  void present(const uint16_t *buf) { if (_tft) _tft->present(buf); }
  // RGB panels: frames scanned out, frames whose length was off by more than 2 % (a late refill), the longest in microseconds.
  bool scanStats(uint32_t *frames, uint32_t *off, uint32_t *maxUs) { return _tft && _tft->scanStats(frames, off, maxUs); }
  // The same, counted per refill, with DMA copies or 256 colours: `late` came
  // a little late, `skipped` did not come, and a band of lines showed its old
  // contents for one frame. A picture that stays clean has skipped at 0 after
  // the first second. false when the panel does not count them.
  bool scanMissed(uint32_t *late, uint32_t *skipped) { return _tft && _tft->scanMissed(late, skipped); }


  // Backlight, 0 = off, 255 = full. Panels wired active-low and panels with
  // PWM dimming are handled here; the caller never needs to know which is
  // which. On an on/off panel any non-zero level means on.
  void backlight(uint8_t level);

  // ── Touch ──────────────────────────────────────────────────────────────
  //
  // For a panel with touch (the _ctp / _rtp constants), begin() also brings up
  // the touch controller, and setRotation() keeps its coordinates in step with
  // the picture. Include the driver header to enable it:
  //
  //     #include <LonelyBinaryDisplay.h>
  //     #include <LB_TouchGT911.h>       // LB_SQUARE_392_CTP
  //
  // (The LVGL library includes it for you.) Without that include the display
  // still works; touch() returns nullptr and begin() says why on Serial.
  //
  //     int16_t x, y;
  //     if (display.touch() && display.touch()->getTouch(&x, &y)) { ... }
  //
  // nullptr for a panel without touch, or if the controller did not answer.
  LB_Touch *touch() const { return _touch; }

  // Rotation 0-3. The panel's column/row offsets differ between portrait and
  // landscape, and the driver applies the right pair — which is exactly the
  // bug you get when the offsets are hard-coded in a sketch.
  void setRotation(uint8_t r);
  uint8_t rotation() const { return _tft ? _tft->rotation() : _panel->rotation; }


  // Colour bars, a backlight sweep (PWM panels) and a panel info page — the
  // "does my wiring work" check. This is what the per-panel test sketches did.
  void selfTest();

  // Human-readable panel + wiring summary, for Serial.
  void printInfo(Print &out = Serial) const;

 private:
  const LB_PanelDef *_panel;
  LB_Wiring          _wiring = LB_WIRING;  // kit default until setWiring()
  bool               _customWiring = false;
  int32_t            _spiHzOverride = 0;
  int8_t             _powerPin = -1;
  bool               _powerActiveLow = false;
  uint16_t           _powerSettleMs = 120;
  int16_t            _vcomOverride = -1;  // setVcom() before begin(), -1 = none
  LB_WiringPar8      _wiringPar8 = LB_WIRING_PAR8;
  LB_RgbBoard        _rgbBoard = {};      // the RGB board's pins; a copy so setWiring() can change them
  uint16_t           _resW = 0, _resH = 0;  // RGB boards: the resolution begin() will run at
  LB_TFTBus         *_bus    = nullptr;
  LB_Touch          *_touch  = nullptr;
  LB_Screen         *_tft    = nullptr;  // the panel itself: LB_TFT or LB_RgbScreen
  uint16_t          *_fb     = nullptr;  // framebuffer, when requested
  bool               _fbInPsram = false;
  bool               _fbOwned = true;    // false: the RGB driver's, not ours to free
  bool               _blReady = false;
  ColorOrder         _colorOrder = COLOR_AUTO;
  bool               _blActiveLow = false;   // set from the panel in begin()
  bool               _blPolarityForced = false;
  uint8_t            _blLevel = 255;
  bool               _inverted;         // starts as the panel's, see ctor

  void backlightBegin();
  void touchBegin();
  bool par8() const { return _panel->bus == LB_BUS_PAR8; }
  bool rgb() const { return _panel->bus == LB_BUS_RGB; }
  int8_t blPin() const {
    if (_panel->driver == LB_DRV_ST7305) return -1;   // reflective: no backlight
    return rgb() ? _rgbBoard.backlight : par8() ? _wiringPar8.backlight : _wiring.backlight;
  }
};

#endif  // LONELY_BINARY_DISPLAY_H
