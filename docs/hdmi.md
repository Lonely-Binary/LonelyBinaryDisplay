[← Back to the start page](../README.md)

# HDMI (ESP32-S3)

Two boards, both sold with an ESP32-S3 (N16R8), both drawn on exactly like
every other display here. **Tools ▸ PSRAM ▸ OPI PSRAM is required** (the
picture is scanned out of a frame buffer in PSRAM, as on the VGA board).

| Board | Constant | How the picture gets to HDMI | Sound | Default |
|---|---|---|---|---|
| RGB to HDMI | `LB_HDMI_RGB` | RGB565 + pixel clock into a **SiI9022A** transmitter, set up by `begin()` over I2C | **yes**, I2S into the SiI9022A | 800 x 600 |
| VGA to HDMI | `LB_HDMI_VGA` | an R-2R ladder (VGA) into an **MS9288C** converter, no setup needed | not yet | 720 x 576 |

```cpp
#include <LonelyBinaryDisplay.h>

LB_Display display(LB_HDMI_RGB);

void setup() {
  display.setResolution(640, 480);   // optional, before begin(); default 800 x 600 (table below)
  display.begin();                   // starts the picture and sets the SiI9022A up
  display.fillScreen(LB_BLACK);
  display.setTextColor(LB_WHITE);
  display.setTextSize(6);
  display.drawString("Hello, HDMI!", 40, 40);
  display.flush();
}

void loop() {}
```

## Resolutions

A VGA or HDMI board is not a screen of one size, so the constant names the
board and `setResolution()` picks the size - on the VGA board too. **Call it
before `begin()`.** A size the board has not been measured at is refused (it
returns `false` and lists the ones it takes on Serial); `width()` and
`height()` follow the size you picked.

| | |
|---|---|
| `setResolution(w, h)` | Pick a size, before `begin()`. `setResolution(w, h, hz)` picks between two timings of the same size. |
| `resolutionCount()`, `resolution(i, &w, &h, &hz)` | What the board takes; index 0 is the default. |
| `printResolutions()` | The same list on Serial. |
| `refreshHz()`, `pixelClockHz()` | The timing in use. |

`LB_HDMI_RGB`, all measured on the board on 2026-11-04 (two RGB565 frame
buffers, a box being redrawn while it scans out; 0 late frames in each):

| `setResolution(...)` | Refresh | Pixel clock | Monitors |
|---|---|---|---|
| `800, 600` (default) | 49.9 Hz | 32 MHz | most - every example starts here |
| `640, 480` | 64.7 Hz | 27.18 MHz | nearly all - **the safe one**: use it if the default shows no picture or streaks at the left |
| `720, 480` | 59.9 Hz | 27 MHz | nearly all (CEA 480p) |
| `720, 576` | 49.9 Hz | 27 MHz | nearly all (CEA 576p) |
| `800, 600, 56` | 56.2 Hz | 36 MHz | most (VESA) |
| `1024, 768` | 34.6 Hz | 32 MHz | **some refuse it** |
| `1280, 720` | 30.0 Hz | 32 MHz | **some refuse it** (TVs usually take 720p30) |
| `1366, 768` | 27.1 Hz | 32 MHz | **many refuse it** (experimental) |
| `1280, 800` | 27.1 Hz | 32 MHz | **many refuse it** (experimental) |

**Why the big sizes have low refresh rates.** The S3 sends every pixel itself,
and past a pixel clock of about 32-36 MHz it cannot read the frame buffer out
of PSRAM fast enough (1024 x 768 @ 60 needs 65 MHz). So the big sizes keep the
clock and give up refresh rate. Every one of them runs on the board; whether
it shows is up to the monitor, and one that will not take 27-35 Hz says
"no signal" or "out of range". Every line also keeps at least 128 pixels of
blanking, because HDMI sound travels in that gap.

`LB_HDMI_VGA` takes `720, 576` (default, 49.4 Hz), `720, 480` and `640, 480`.
Its MS9288C rebuilds its sampling clock from HSYNC, so every pixel clock there
is an integer divide (a fractional one shows as ragged vertical edges), and
40 MHz and up does not work. **Not yet run through this library** - the
timings are the ones its own test firmware measured.

`LB_VGA_16BIT` takes `800, 600` (default, 50 Hz) and `640, 480` (60 Hz).

## Sound (`LB_HDMI_RGB`)

`begin()` sets the SiI9022A up for **I2S, 16-bit, 44.1 kHz, stereo**; send
that on the board's I2S pins and it comes out of the TV. The pins come with the
board: `display.wiringRgb().i2sBclk / i2sWs / i2sDout` (42, 41, 40). Use
standard (Philips) I2S with 32-bit slots and the sample in the top 16 bits.
`Hdmi07_Sound` plays a tune with nothing but the ESP32's own I2S driver; for
MP3s the ESP32-audioI2S library plays to the same three pins.

## Wi-Fi and the picture (`LB_HDMI_RGB`)

**With Wi-Fi on, use 256 colours.** In full colour the picture shows bands of
lines that flicker whenever Wi-Fi is busy; in 256 colours it stays clean.

```cpp
display.setResolution(800, 600, 50);
display.setRgbScan({0, 0, 1, 20, 1});   // DMA refill, 20 lines, and the last 1 = 256 colours
display.begin(true);                    // draw as always, then flush()
```

Why: there is no screen memory in an HDMI monitor, so the board sends every
pixel of every frame out of its PSRAM, 50 times a second. At 800 x 600 in full
colour that is 48 MB every second, of about 70 MB the PSRAM can deliver. Wi-Fi
uses the same PSRAM. When both want it, a part of a frame is not ready in time
and the screen shows that band as it was a frame ago. In 256 colours the
picture is kept as one byte a pixel, half as much to read, and the board turns
each byte into a colour on its way out.

Measured on the board, Wi-Fi connected and downloading the whole time:

| Mode | Missed parts of a frame | On the screen |
|---|---|---|
| 800 x 600, full colour, CPU refill (the default) | about a third of all frames late | jumps and stripes |
| 800 x 600, full colour, DMA refill | about 5500 a minute | bands flicker |
| 800 x 600, full colour, Wi-Fi nearly idle | about 30 a minute | a flicker every 2 seconds |
| **800 x 600 @ 50, 256 colours** | **0 in 44 minutes** (5 in the first second) | **clean** |
| **720 x 576 @ 50, 256 colours** | **0** | **clean** |

What you give up:

- **Colours.** Drawing calls and `flush()` use 256 fixed colours: 8 levels of
  red, 8 of green, 4 of blue. Text, shapes and charts in plain colours look as
  before; photos and gradients show steps. For pictures, make each page with
  its own best 256 colours on a computer and show it with `paletteBuffer()`
  and `paletteShow()` (below): with dithering a photo looks close to full
  colour.
- **One core is busy.** Turning bytes into colours takes about 80 % of one
  core at 800 x 600. Your sketch runs on the other one, and drawing is slower.
- **Arduino core 4.x** is needed; on 3.x `begin()` returns false and says so.
- No LVGL in this mode yet, and no `framebuffer2()` / `present()`.

Whole pages with their own colours, for a picture made elsewhere:

```cpp
uint8_t *page = display.paletteBuffer();   // the page that is NOT on screen: width x height bytes
// ... fill page[] with colour numbers 0..255, and colors[256] with their RGB565 values ...
display.paletteShow(colors);               // page and colours change together, between two frames
```

Check a screen you cannot see with `scanMissed()`: `skipped` counts the parts
of a frame that were not ready. Expect a few in the first second after
start-up and then very few: a screen in daily use (a page from a server every
10 seconds, sound now and then) counted 17 in over two hours.

```cpp
uint32_t late, skipped;
display.scanMissed(&late, &skipped);
```

Also worth knowing:

- A weak Wi-Fi signal makes it worse (more retries): the same board went from
  1 missed part every 40 s at -62 dBm to none at -30 dBm. `WiFi.setSleep(false)`
  helps too.
- Writing to flash (OTA, Preferences, LittleFS) stops the PSRAM for a moment:
  the picture may flicker once while it happens.
- 640 x 480 with a 25.175 MHz clock was not accepted by the two monitors
  tried; 800 x 600 and 720 x 576 were. Example: `Hdmi11_WiFi`.

## Plugging and unplugging

The SiI9022A's reset is tied to the board's RST button, not to a GPIO, and its
interrupt line is not wired. So `begin()` always sets the chip up from scratch,
and a small background task looks at the hot-plug line every 200 ms: when a
monitor is plugged in or switched on, or the chip has lost its setup, it sets
it up again (`hdmiRestarts()` counts that). `hdmiConnected()` is true while a
monitor is plugged in and on. A TV can still take a few seconds to lock on.

## Board settings (Tools menu)

| Setting | `LB_HDMI_RGB` | If you get it wrong |
|---|---|---|
| Board | **ESP32S3 Dev Module** | |
| PSRAM | **OPI PSRAM** (**required**) | `begin()` returns false and the monitor says "no signal" |
| USB CDC On Boot | **Enabled** | `Serial` shows nothing: this board's serial port is the native USB |
| Partition Scheme | **Huge APP** | Only the photo and LVGL examples need it |

## Examples (`LB_HDMI_RGB`)

Start at the top and go down: each one adds one idea to the ones before.

| Example | You build | You learn |
|---|---|---|
| `Hdmi01_Hello` | Text in the middle of the screen | The lines every sketch starts with; `flush()`; `hdmiConnected()` |
| `Hdmi02_ColorBars` | Colour bars, ramps and 16 wiring patches | Self-test: find a bad data line. **Run this first.** |
| `Hdmi03_Resolutions` | A test card at every size, BOOT for the next | `setResolution()`, the resolution list, overscan |
| `Hdmi04_Text` | Two fonts, sizes, colours, alignment | Text that lays itself out at any resolution |
| `Hdmi05_Shapes` | Every shape on a grid | The coordinate system; `draw*` vs `fill*` |
| `Hdmi06_Bounce` | Bouncing balls | The animation loop; frame timing |
| `Hdmi07_Sound` | A tune from the TV's speakers, notes on screen | I2S sound over HDMI, with no extra library |
| `Hdmi08_Photo` | A slideshow of portraits | `drawJpg`; `make_photos.py` for your own pictures |
| `Hdmi09_Dashboard` | A status board for the ESP32-S3 | Tiles, big numbers, bars, sparklines |
| `Hdmi10_LVGL` | A full widget dashboard | LVGL (needs *Lonely Binary LVGL*) |
| `Hdmi11_WiFi` | A clock from the internet | Wi-Fi with a clean picture: 256 colours, `scanMissed()` |

The `Vga*` examples run on the HDMI boards too: change the constant and the
pin block at the top.

## Pins

Fixed by the board, in `panels.yaml`. `LB_HDMI_RGB`: DE 45, PCLK 12, HSYNC 38,
VSYNC 39; R0..R4 = 18, 17, 16, 15, 6; G0..G5 = 11, 10, 9, 46, 3, 8;
B0..B4 = 48, 47, 21, 14, 13; I2C to the SiI9022A SDA 5 / SCL 4 (address 0x3B -
**the library's: a sketch that also uses Wire must use these two pins**); I2S
BCLK 42, WS 41, DOUT 40. `LB_HDMI_VGA`: HSYNC 4, VSYNC 5; R0..R4 = 38, 39, 40,
41, 42; G0..G5 = 10, 9, 46, 3, 8, 18; B0..B4 = 17, 16, 15, 7, 6. The engineering
notes are in [`docs/HDMI_RGB.md`](HDMI_RGB.md).
