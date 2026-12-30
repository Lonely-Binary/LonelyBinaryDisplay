[← Back to the start page](../README.md)

# Examples, by product

Find your display, then open the example in the Arduino IDE under
**File ▸ Examples ▸ Lonely Binary Display**. The menu has the same folders as this page
from library version 0.3.0 on. If you see one long list, update the library.

[TFT Kit and Narrow TFT Kit](#tft-kit-and-narrow-tft-kit) · [VGA](#vga) · [HDMI](#hdmi) · [Touch](#touch) ·
[Square](#square) · [Reflective](#reflective) · [RGB](#rgb)

## TFT Kit and Narrow TFT Kit

The same examples run on both kits: 0.96, 1.8, 2.0, 2.4, 2.8, 3.5 inch, and 1.14, 1.68, 1.9,
2.25, 2.79 inch.

| Example | What it does |
| --- | --- |
| [`SelfTest`](01_Start_Here/SelfTest) | **Run this first.** Colours, backlight and the name of your display |
| [`CustomPins`](01_Start_Here/CustomPins) | Use your own GPIOs |
| [`VcomTune`](01_Start_Here/VcomTune) | Stop a still picture from shimmering (ST7789 and ST7796 only) |

Then learn to draw with the **[11 lessons](02_Lessons_Both_TFT_Kits/README.md)**, from Hello
World to a clock.

## VGA

Set **Tools ▸ PSRAM ▸ OPI PSRAM** first. Guide: [docs/vga.md](../docs/vga.md).

|---|---|---|
| [`Vga01_Hello`](VGA/Vga01_Hello) | Text in the middle of the screen | The four lines every sketch starts with; `flush()` |
| [`Vga02_ColorBars`](VGA/Vga02_ColorBars) | Colour bars, ramps and 16 wiring patches | Self-test: find a bad data line in a minute. **Run this first.** |
| [`Vga03_Shapes`](VGA/Vga03_Shapes) | Every shape on a 100 px grid | The coordinate system; `draw*` vs `fill*` |
| [`Vga04_Text`](VGA/Vga04_Text) | Two fonts, sizes 1-8, colours, alignment | `setTextSize`, `textWidth`, text on a background |
| [`Vga05_Bounce`](VGA/Vga05_Bounce) | Eight bouncing balls | The animation loop: erase, move, draw; frame timing |
| [`Vga06_Photo`](VGA/Vga06_Photo) | A photo slideshow | `drawJpg`, scaling, and `make_photos.py` for your own pictures |
| [`Vga07_Clock`](VGA/Vga07_Clock) | Analog and digital clock | `sin`/`cos`, thick lines, repainting one area a second |
| [`Vga08_Chart`](VGA/Vga08_Chart) | A live scrolling chart and bars | Mapping values to pixels; plotting a sensor |
| [`Vga09_SerialScreen`](VGA/Vga09_SerialScreen) | `Serial` on the monitor, 100 x 37 characters | Your own print target; a scrolling text buffer |
| [`Vga10_Hop`](VGA/Vga10_Hop) | A one-button jumping game (BOOT) | A game loop; gravity; collisions; high score |
| [`Vga11_Dashboard`](VGA/Vga11_Dashboard) | A status board for the ESP32-S3 | Tiles, big numbers, bars, sparklines |
| [`Vga12_LVGL`](VGA/Vga12_LVGL) | A full widget dashboard, two pages | LVGL: layouts, gauges, charts (needs *Lonely Binary LVGL*) |

## HDMI

Set **Tools ▸ PSRAM ▸ OPI PSRAM** first. Guide: [docs/hdmi.md](../docs/hdmi.md).

| Example | You build | You learn |
|---|---|---|
| [`Hdmi01_Hello`](HDMI/Hdmi01_Hello) | Text in the middle of the screen | The lines every sketch starts with; `flush()`; `hdmiConnected()` |
| [`Hdmi02_ColorBars`](HDMI/Hdmi02_ColorBars) | Colour bars, ramps and 16 wiring patches | Self-test: find a bad data line. **Run this first.** |
| [`Hdmi03_Resolutions`](HDMI/Hdmi03_Resolutions) | A test card at every size, BOOT for the next | `setResolution()`, the resolution list, overscan |
| [`Hdmi04_Text`](HDMI/Hdmi04_Text) | Two fonts, sizes, colours, alignment | Text that lays itself out at any resolution |
| [`Hdmi05_Shapes`](HDMI/Hdmi05_Shapes) | Every shape on a grid | The coordinate system; `draw*` vs `fill*` |
| [`Hdmi06_Bounce`](HDMI/Hdmi06_Bounce) | Bouncing balls | The animation loop; frame timing |
| [`Hdmi07_Sound`](HDMI/Hdmi07_Sound) | A tune from the TV's speakers, notes on screen | I2S sound over HDMI, with no extra library |
| [`Hdmi08_Photo`](HDMI/Hdmi08_Photo) | A slideshow of portraits | `drawJpg`; `make_photos.py` for your own pictures |
| [`Hdmi09_Dashboard`](HDMI/Hdmi09_Dashboard) | A status board for the ESP32-S3 | Tiles, big numbers, bars, sparklines |
| [`Hdmi10_LVGL`](HDMI/Hdmi10_LVGL) | A full widget dashboard | LVGL (needs *Lonely Binary LVGL*) |
| [`Hdmi11_WiFi`](HDMI/Hdmi11_WiFi) | A clock from the internet | Wi-Fi with a clean picture: 256 colours, `scanMissed()` |

## Touch

Guide: [docs/touch.md](../docs/touch.md).

| Example | What it does |
| --- | --- |
| [`TapCheck`](Touch/TapCheck) | Run this first on a Tap panel (1.28, 1.5, 1.96 inch) |
| [`TapOrb`](Touch/TapOrb) | A touch toy for the Tap panels |
| [`TapWatchLVGL`](Touch/TapWatchLVGL) | A smart-watch face for the Tap panels (needs *Lonely Binary LVGL*) |
| [`RtpCheck`](Touch/RtpCheck) | Run this first on a resistive panel (RTP); calibrates the touch |
| [`RtpShowcase`](Touch/RtpShowcase) | Paint, a game and a colour mixer for the RTP panels |
| [`TouchGT911`](Touch/TouchGT911) | Test a GT911 touch controller on its own |

## Square

| Example | What it does |
| --- | --- |
| [`SquareCheck`](Square/SquareCheck) | Run this first on a square SPI panel |

## Reflective

2.13, 2.9 and 4.2 inch.

| Example | What it does |
| --- | --- |
| [`RLCD_Check`](Reflective/RLCD_Check) | Run this first |
| [`RLCD_ST7305`](Reflective/RLCD_ST7305) | A first sketch for the reflective displays |
| [`RLCD_Showcase`](Reflective/RLCD_Showcase) | A show-reel of what they are good at |

## RGB

Set **Tools ▸ PSRAM ▸ OPI PSRAM** first. Guide: [docs/rgb.md](../docs/rgb.md).

| Example | What it does |
| --- | --- |
| [`RgbBacklight`](RGB/RgbBacklight) | Sweeps the backlight from 0 to 100 % |
