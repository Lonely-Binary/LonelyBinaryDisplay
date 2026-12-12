[← Back to the start page](../README.md)

# All supported panels

Find the size printed on your display and copy its constant.

| Panel | Arduino constant | MicroPython name | Screen size | Driver IC | Bus | Touch | Backlight |
|---|---|---|---|---|---|---|---|
| 0.96 inch | `LB_TFT_096` | `TFT_096` | 80 x 160 | ST7735 | SPI 20 MHz | — | active low |
| 1.8 inch | `LB_TFT_18` | `TFT_18` | 128 x 160 | ST7735 | SPI 20 MHz | — | active high |
| 2.0 inch | `LB_TFT_20` | `TFT_20` | 240 x 320 | ST7789 | SPI 40 MHz | — | active high |
| 2.4 inch | `LB_TFT_24` | `TFT_24` | 240 x 320 | ST7789 | SPI 40 MHz | — | active high |
| 2.8 inch | `LB_TFT_28` | `TFT_28` | 240 x 320 | ST7789 | SPI 40 MHz | — | active high |
| 3.5 inch | `LB_TFT_35` | `TFT_35` | 320 x 480 | ST7796 | SPI 40 MHz | — | active high |
| 1.14 inch | `LB_NARROW_114` | `NARROW_114` | 240 x 135 | ST7789 | SPI 8 MHz | — | active low |
| 1.68 inch | `LB_NARROW_168` | `NARROW_168` | 428 x 142 | NV3007 | SPI 8 MHz | — | active low |
| 1.9 inch | `LB_NARROW_19` | `NARROW_19` | 320 x 170 | ST7789 | SPI 8 MHz | — | active low |
| 2.25 inch | `LB_NARROW_225` | `NARROW_225` | 284 x 76 | ST7789 | SPI 8 MHz | — | active low |
| 2.79 inch | `LB_NARROW_279` | `NARROW_279` | 428 x 142 | NV3007 | SPI 20 MHz | — | active low |
| 3.92 inch square, capacitive touch | `LB_SQUARE_392_CTP` | not supported | 320 x 320 | ILI9488 | 8-bit parallel | GT911 (capacitive) | active high |
| 1.28 inch round, capacitive touch | `LB_TAP_128_CTP` | not supported | 240 x 240 | GC9A01 | SPI 20 MHz | IT7259 (capacitive) | active high |
| 1.5 inch, capacitive touch | `LB_TAP_150_CTP` | not supported | 240 x 320 | GC9306 | SPI 10 MHz | CST816 (capacitive) | active high |
| 1.96 inch, capacitive touch | `LB_TAP_196_CTP` | not supported | 240 x 296 | GC9307 | 8-bit parallel | CST816 (capacitive) | active high |
| 2.13 inch reflective LCD | `LB_RLCD_213` | not supported | 250 x 122 | ST7305 | SPI 20 MHz | — | active high |
| 2.9 inch reflective LCD | `LB_RLCD_290` | not supported | 384 x 168 | ST7305 | SPI 20 MHz | — | active high |
| 4.2 inch reflective LCD | `LB_RLCD_420` | not supported | 400 x 300 | ST7305 | SPI 20 MHz | — | active high |
| 1.8 inch, resistive touch | `LB_RTP_180` | `RTP_180` | 160 x 128 | ST7735 | SPI 20 MHz | NS2009 (resistive) | active low |
| 2.4 inch, resistive touch | `LB_RTP_240` | `RTP_240` | 320 x 240 | ST7789 | SPI 40 MHz | NS2009 (resistive) | active low |
| 2.8 inch, resistive touch | `LB_RTP_280` | `RTP_280` | 320 x 240 | ST7789 | SPI 40 MHz | NS2009 (resistive) | active low |
| 4.3 inch, resistive touch | `LB_RTP_430` | not supported | 480 x 272 | NV3041A | SPI 20 MHz | NS2009 (resistive) | active low |
| 3.5 inch, resistive touch | `LB_RTP_350` | not supported | 320 x 480 | ST7796 | 8-bit parallel | NS2009 (resistive) | active high |
| 0.85 inch square | `LB_SQUARE_085` | `SQUARE_085` | 128 x 128 | ST7735 | SPI 20 MHz | — | active low |
| 1.33 inch square | `LB_SQUARE_133` | `SQUARE_133` | 240 x 240 | ST7789 | SPI 20 MHz | — | active low |
| 1.54 inch square | `LB_SQUARE_154` | `SQUARE_154` | 240 x 240 | ST7789 | SPI 20 MHz | — | active low |
| 2.0 inch square | `LB_SQUARE_200` | not supported | 320 x 240 | ILI9342 | SPI 40 MHz | — | active low |
| 2.31 inch square | `LB_SQUARE_231` | not supported | 320 x 240 | ILI9342 | SPI 40 MHz | — | active low |
| 3.92 inch square | `LB_SQUARE_392` | `SQUARE_392` | 320 x 320 | ST7796 | SPI 40 MHz | — | active high |
| VGA 16-bit, with ESP32-S3 | `LB_VGA_16BIT` | not supported | 800 x 600 (default) | RGB | 16-bit RGB (S3 only) | — | — |
| RGB to HDMI, with ESP32-S3 | `LB_HDMI_RGB` | not supported | 800 x 600 (default) | SiI9022A | 16-bit RGB (S3 only) | — | — |
| VGA to HDMI, with ESP32-S3 | `LB_HDMI_VGA` | not supported | 720 x 576 (default) | MS9288C | 16-bit RGB (S3 only) | — | — |
| 4.3 inch RGB | `LB_RGB_430_480X272` | not supported | 480 x 272 | RGB | 16-bit RGB (S3 only) | — | active high |
| 7 inch RGB | `LB_RGB_700_1024X600` | not supported | 1024 x 600 | RGB | 16-bit RGB (S3 only) | — | active high |
| 10.1 inch RGB | `LB_RGB_1010_1024X600` | not supported | 1024 x 600 | RGB | 16-bit RGB (S3 only) | — | active high |

## Third-party screens

Not products — screens other people sell, which the library can drive. They are
named by controller and the size the sketch sees, so they cannot be mistaken
for the table above. Each carries its own pins; override them with `setWiring()`.

| Panel | Arduino constant | MicroPython name | Screen size | Driver IC | Bus | Touch | Backlight |
|---|---|---|---|---|---|---|---|
| RGB | `LB_SUNTON_4827S043R` | not supported | 480 x 272 | RGB | 16-bit RGB (S3 only) | XPT2046 (resistive) | active high |
| RGB | `LB_SUNTON_8048S070C` | not supported | 800 x 480 | RGB | 16-bit RGB (S3 only) | GT911 (capacitive) | active high |
| ILI9341 | `LB_ILI9341_240X320` | not supported | 240 x 320 | ILI9341 | SPI 40 MHz | — | active high |
| ILI9327 | `LB_ILI9327_400X240` | not supported | 400 x 240 | ILI9327 | 8-bit parallel | — | active high |
| ILI9486 | `LB_ILI9486_480X320` | not supported | 480 x 320 | ILI9486 | SPI 20 MHz | — | active high |
| ILI9341 | `LB_ILI9341_320X240` | not supported | 320 x 240 | ILI9341 | SPI 40 MHz | — | active high |
| ST7305 | `LB_ST7305_400X300` | not supported | 400 x 300 | ST7305 | SPI 10 MHz | — | active high |

Their pins are in `panels.yaml`. The ILI9486 module's resistive touch is not
supported: its XPT2046 never answered on the pins we were given.

**Every panel dims.** `backlight(0..255)` works the same on all of them — the
library always drives the backlight with PWM, so full-on is just `255`. Whether
the panel is wired active-low is the library's problem, not yours.

MicroPython uses the same names without the `LB_` prefix (`TFT_24`,
`NARROW_19`, …).

Pick by the size printed on your display. That is the whole decision — the
driver IC, resolution, offsets, colour order and backlight polarity all follow
from it, and there is never more than one entry for a size.

## Other panels (not sold by Lonely Binary)

**If you bought a display from us, you do not need this section** — yours is in
the table at the top of this page, and it is the only 2.8 inch, the only 1.9
inch, and so on. Nothing below competes with it.

These are panels we do **not** stock and do **not** support. They are listed
because the library happens to drive them and it costs nothing to say so. They
are named by **controller and resolution** rather than by size, precisely so
they cannot be mistaken for a product:

| Constant | Controller | Resolution | Status |
|---|---|---|---|
| `LB_ILI9341_240X320` | ILI9341 | 240 × 320 | measured on one panel; rotations 1–3 and the 40 MHz clock untried |

Yours will not necessarily match. ILI9341 boards vary in colour order,
inversion and backlight polarity, and the glass in front of the controller is
sometimes smaller than its 240 × 320 of RAM, which needs offsets we cannot
guess. Expect to reach for
[`setColorOrder()` / `setInverted()` / `setBacklightActiveLow()`](troubleshooting.md#when-the-colours-come-out-wrong),
and `setSpiHz()` if the image tears. If you get one working, the numbers are
welcome.
