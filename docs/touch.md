[← Back to the start page](../README.md)

# Touch

A touch panel — the constants ending `_CTP` (capacitive) or `_RTP` (resistive)
— brings up its touch controller in `begin()`, and `setRotation()` keeps the
touch coordinates turned with the picture. Include the driver header to enable
it:

```cpp
#include <LonelyBinaryDisplay.h>
#include <LB_TouchGT911.h>              // the controller on LB_SQUARE_392_CTP

LB_Display display(LB_SQUARE_392_CTP);

void loop() {
  int16_t x, y;
  if (display.touch() && display.touch()->getTouch(&x, &y))
    display.fillCircle(x, y, 3, LB_RED);
}
```

`touch()` is `nullptr` on a panel without touch, or if the controller did not
answer (`begin()` says which on Serial). The Lonely Binary LVGL library
includes the driver header itself and wires touch into LVGL, so an LVGL sketch
needs neither line.

Why the include: the GT911 is on I2C through `Wire`, and Arduino links every
library that any file of this one includes. Keeping the driver header-only and
opt-in means a sketch without touch does not carry `Wire` (about 22 KB).

The driver also works on its own, for touch on your own wiring:

```cpp
LB_TouchGT911 touch(21 /* SDA */, 22 /* SCL */, 18 /* INT */, 19 /* RST */);
touch.begin();          // false = the chip did not answer
touch.setRotation(0);   // same value as display.setRotation()
```

| | |
|---|---|
| `begin()` | Reset the chip (when RST is wired) and find it at 0x5D or 0x14. The resolution comes from the chip's own configuration, so there is nothing to calibrate. |
| `getTouch(&x, &y)` | The first finger. `false` when nothing is touching. |
| `read(points, max)` | Every finger (GT911: up to 5), as `LB_TouchPoint { x, y, size, id }`. Returns how many. |
| `setRotation(0..3)` | Keep it in step with the display, and the points follow the picture. |
| `setOrientation(swapXY, flipX, flipY)` | How the touch layer sits relative to display rotation 0. The panel table carries this; only for a panel it does not know. |

The 1.28" round Tap panel (`LB_TAP_128_CTP`) uses the IT7259 instead:
`#include <LB_TouchIT7259.h>`, one finger, 0-239 in both axes, plus the chip's own
gestures through `takeGesture()` (tap, double tap, flick). Its I2C pins are part
of the wiring set (classic ESP32: SDA 27, SCL 21; ESP32-S3: SDA 4, SCL 6, INT 5, RST 7); see `examples/Touch/TapOrb`.

The 1.5" Tap panel (`LB_TAP_150_CTP`, 240 x 320) uses the CST816D:
`#include <LB_TouchCST816.h>`, one finger, mapped to pixels with the raw edge
values in the panel table. The driver never writes to the chip (the vendor found
that stops it scanning). Try it with `examples/Touch/TapCheck`.

The 1.96" Tap panel (`LB_TAP_196_CTP`, 240 x 296, GC9307, 8-bit parallel) also uses the
CST816D. It is wired on its own pins, not the breakout: D0-D7 on GPIO 5, 6, 4, 7,
15, 1, 10, 11 (the FPC numbers them D7..D0), WR 2, DC 42, CS 41, touch SDA 13 /
SCL 12, and no reset, backlight or interrupt pins. Not yet run through this
library; `examples/Touch/TapCheck` is the first thing to try.

The resistive RTP series (`LB_RTP_180`, `LB_RTP_240`, `LB_RTP_280`, `LB_RTP_430`: 1.8, 2.4,
2.8 and 4.3 inch) reads an NS2009 over I2C: `#include <LB_TouchNS2009.h>`. A resistive layer
needs a firm press (a stylus or a fingernail) and reports raw numbers, not pixels, so every layer is
calibrated: `LB_TouchCalibration.h` shows four crosses, fits the layer from four presses, applies
the result and can keep it in the chip's flash. `examples/Touch/RtpCheck` is the first power-on test
(calibration, backlight, colours, edges, a backlight page) and `examples/Touch/RtpShowcase` a touch
show-reel (paint, whack-a-mole, a colour mixer). The 4.3 inch panel's backlight is held to 50 %
in the examples: at full brightness it makes the dev board's LDO too hot.

Measured on the 3.92" square (`LB_SQUARE_392_CTP`), classic ESP32, SDA 21
SCL 22 INT 18 RST 19: the GT911 reports 320 x 320 in the same orientation as
display rotation 0. All four rotations were checked on hardware, 5/5 targets
hit in each.
