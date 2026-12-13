# Lonely Binary Display

One library for every Lonely Binary display. Change one line, and the same sketch runs on
another screen. For **ESP32-S3** and **classic ESP32**, in **Arduino** and **MicroPython**.

```cpp
LB_Display display(LB_TFT_24);   // ← the only line that changes
```

## Which kit do you have?

| TFT Kit | Narrow TFT Kit |
| :---: | :---: |
| <img src="docs/images/tft-kit.jpg" width="400" alt="TFT Kit: six displays, 0.96, 1.8, 2.0, 2.4, 2.8 and 3.5 inch, with ribbon cables and pin headers"> | <img src="docs/images/narrow-tft-kit.jpg" width="400" alt="Narrow TFT Kit: five long, narrow displays, 1.14, 1.68, 1.9, 2.25 and 2.79 inch, with ribbon cables"> |
| 0.96 · 1.8 · 2.0 · 2.4 · 2.8 · 3.5 inch | 1.14 · 1.68 · 1.9 · 2.25 · 2.79 inch |
| **[Open the TFT Kit manual](https://learn.lonelybinary.com/manuals/lcd)** | **[Open the Narrow TFT Kit manual](https://learn.lonelybinary.com/manuals/narrow-lcd)** |
| Pinout, 3D model, drawing and a page to print: [choose your size](https://learn.lonelybinary.com/p/tftkit) | Pinout, 3D model, drawing and a page to print: [1.14](https://learn.lonelybinary.com/p/lcd114) · [1.68](https://learn.lonelybinary.com/p/lcd168) · [1.9](https://learn.lonelybinary.com/p/lcd190) · [2.25](https://learn.lonelybinary.com/p/lcd225) · [2.79](https://learn.lonelybinary.com/p/lcd279) inch |
| 1. [SelfTest](examples/01_Start_Here/SelfTest): check the screen works<br>2. [11 lessons](examples/02_Lessons_Both_TFT_Kits/README.md) ([MicroPython](micropython/lessons/README.md)) | 1. [SelfTest](examples/01_Start_Here/SelfTest): check the screen works<br>2. [11 lessons](examples/02_Lessons_Both_TFT_Kits/README.md) ([MicroPython](micropython/lessons/README.md)) |

The lessons are the same for both kits. You change one line to match your display.

**Something else?**

| Your display | Guide | Examples |
| --- | --- | --- |
| <a id="vga-16-bit-esp32-s3"></a>**VGA** board | [VGA guide](docs/vga.md) | [12 examples](examples/README.md#vga) |
| <a id="hdmi-esp32-s3"></a>**HDMI** board | [HDMI guide](docs/hdmi.md) | [10 examples](examples/README.md#hdmi) |
| **Touch** displays | [Touch guide](docs/touch.md) | [Touch examples](examples/README.md#touch) |
| **Square**, **reflective** and **RGB** displays | [All panels](docs/panels.md) | [All examples](examples/README.md) |

## Test your display (both kits)

1. [Connect the wires](docs/wiring.md) to your ESP32. Use **3.3 V, never 5 V**. Go by the
   name printed beside each hole: the order is not the same on every display. If your ESP32
   board has a matching 15-pin display socket, use the ribbon cable instead.
2. In the Arduino IDE, install **Lonely Binary Display** from the Library Manager and pick
   your board in **Tools ▸ Board**.
3. Open **File ▸ Examples ▸ Lonely Binary Display ▸ 01_Start_Here ▸ SelfTest** (in library
   version 0.2.0, `SelfTest` is directly in the list) and change `LB_TFT_24` to your display:

   | TFT Kit | Constant | Narrow TFT Kit | Constant |
   | --- | --- | --- | --- |
   | 0.96 inch | `LB_TFT_096` | 1.14 inch | `LB_NARROW_114` |
   | 1.8 inch | `LB_TFT_18` | 1.68 inch | `LB_NARROW_168` |
   | 2.0 inch | `LB_TFT_20` | 1.9 inch | `LB_NARROW_19` |
   | 2.4 inch | `LB_TFT_24` | 2.25 inch | `LB_NARROW_225` |
   | 2.8 inch | `LB_TFT_28` | 2.79 inch | `LB_NARROW_279` |
   | 3.5 inch | `LB_TFT_35` | | |

4. Upload. You see solid colours, then colour bars with the display's name.

Blank screen? Find the fix for your kit: [TFT Kit](https://learn.lonelybinary.com/manuals/lcd/when-nothing-appears) · [Narrow TFT Kit](https://learn.lonelybinary.com/manuals/narrow-lcd/when-it-does-not-work).

## Learn to draw on it (both kits)

**11 lessons, from Hello World to a clock with moving hands:**
[Arduino](examples/02_Lessons_Both_TFT_Kits/README.md) ·
[MicroPython](micropython/lessons/README.md)

Every lesson runs on every display in both kits. You change one line.

For buttons, gauges and charts, use
[Lonely Binary LVGL](https://github.com/Lonely-Binary/LonelyBinaryLVGL).

## Reference

| Page | What is in it |
| --- | --- |
| [Arduino guide and API](docs/arduino.md) | A first sketch and every function |
| [MicroPython](docs/micropython.md) | Install, first script, custom pins |
| [Wiring](docs/wiring.md) | The pin table, and how to use your own pins |
| [Troubleshooting](docs/troubleshooting.md) | Blank screen, wrong colours, shimmer |
| [All supported panels](docs/panels.md) | Constant, resolution, driver chip and touch for each |
| [Adding a panel](docs/adding-a-panel.md) | For contributors |
| [`llms.txt`](llms.txt) | The whole API on one page, to give to an AI assistant |

## License

MIT. Brought to you by Lonely Binary — this library exists because of the
wonderful customers who buy our products and keep supporting our open-source
work. Thank you!
