[← Back to the start page](../README.md)

# Arduino guide and API

New here? Start with the [11 lessons](../examples/02_Lessons_Both_TFT_Kits/README.md).

Using your own GPIOs? See [Wiring](wiring.md). Wrong colours or a shimmer? See [Troubleshooting](troubleshooting.md).

Install **Lonely Binary Display** from Library Manager (it pulls in
*Lonely Binary GFX*, the drawing API), then
**File ▸ Examples ▸ Lonely Binary Display**.

```cpp
#include <LonelyBinaryDisplay.h>

LB_Display display(LB_TFT_24);

void setup() {
  display.begin();                    // backlight comes on at full

  display.fillScreen(LB_BLACK);
  display.setTextColor(LB_WHITE);
  display.setTextSize(2);
  display.drawString("Hello", 10, 10);
  display.flush();                    // no-op without a framebuffer; always call it
}

void loop() {}
```

`LB_Display` *is* the drawing surface — the same `LB_Canvas` API that
Lonely Binary VGA and e-paper use, so a function written against
`LB_Canvas &` runs on all of them. The panel driver is the library's own;
nothing else is needed.

## API

| | |
|---|---|
| `begin(bool useCanvas = false)` | Bring up SPI, panel and backlight. `true` asks for a framebuffer (flicker-free redraws, and what LVGL wants); if there is no room it says so and draws direct instead, so it is safe to ask for. `hasCanvas()` reports what you got. |
| Drawing | `fillScreen`, `fillRect`, `drawLine`, `drawCircle`, `drawString`, `drawJpg`, … — the Lonely Binary GFX API, colours as `LB_RED` etc. |
| `pushImage(x, y, w, h, px)` | A block of raw RGB565 pixels. Into the framebuffer if there is one, else straight to the panel. |
| `framebuffer()` | The RGB565 framebuffer after `begin(true)`, or `nullptr`. |
| `flush()` | Push the framebuffer. No-op without a canvas, so always safe to call. |
| `backlight(0..255)` | PWM on every panel. Active-high vs active-low is decided by the panel table, not by you. |
| `setWiring(pins)` | Your own GPIOs. Before `begin()`. |
| `setSpiHz(hz)` | Override the panel's SPI clock. Before `begin()`; `0` restores the default. |
| `setResolution(w, h)` | VGA and HDMI boards: the screen size, from the ones the board takes. Before `begin()`. See [Resolutions](hdmi.md#resolutions). |
| `setRgbScan({pclkHz, vsBack, dmaCopies, bounceLines})` | RGB panels on a board that uses PSRAM and Wi-Fi heavily: a slower clock, and a refill by DMA instead of the CPU, when the picture jumps or shows stripes. 0 = unchanged. Before `begin()`. Example: `{20000000, 40, 2, 20}`. |
| `hdmiConnected()` | `LB_HDMI_RGB`: a monitor is plugged in and on. |
| `setColorOrder(order)` | `COLOR_AUTO` / `COLOR_RGB` / `COLOR_BGR`. Any time. |
| `setInverted(bool)` | Set the panel's inversion. Any time. |
| `setBacklightActiveLow(bool)` | Flip the backlight polarity. Any time. |
| `setVcom(0x00..0x3F)` | The LCD's VCOM, for a picture that shimmers on mid tones. ST7796 and ST7789 only (`false` elsewhere). Any time. `vcom()` reads it back (`-1` = not adjustable), `vcomVolts()` in volts. See `VcomTune`. |
| `setRotation(0..3)` | Applies the correct offset pair for portrait vs landscape. With a framebuffer, only 0 ↔ 2 or 1 ↔ 3 (the buffer keeps its shape). |
| `width()` / `height()` | Current size, rotation included. |
| `selfTest()` | Colour bars, backlight sweep, panel identity. |
| `printInfo()` | The same details on Serial. |

Drawing calls take `LB_BLACK`, `LB_RED`, … (`lb_color_t`, from
Lonely Binary GFX). The bare names `BLACK`, `RED`, … are raw RGB565 values, for
`pushImage()` and `framebuffer()` only — never pass one to a drawing call, or
the other way round. Define `LB_NO_LEGACY_COLORS` to suppress the bare names.

## Writing your code with an AI?

> Give it this first:
> `https://raw.githubusercontent.com/Lonely-Binary/LonelyBinaryDisplay/main/llms.txt`
>
> That is [`llms.txt`](../llms.txt) — the whole API in one page, written for an
> assistant rather than for you. Without it the model falls back on the
> `TFT_eSPI` and `Adafruit_ST7789` code it was trained on, which is confidently
> wrong for these panels and reads like a dead screen.
