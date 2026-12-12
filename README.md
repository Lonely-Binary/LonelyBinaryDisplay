# Lonely Binary Display

One library for every Lonely Binary display. Change one line, and the same sketch runs on
another screen. For **ESP32-S3** and **classic ESP32**, in **Arduino** and **MicroPython**.

```cpp
LB_Display display(LB_TFT_24);   // ← the only line that changes
```

## Which display do you have?

| Your display | Start here | Examples |
| --- | --- | --- |
| **TFT**: 0.96, 1.8, 2.0, 2.4, 2.8, 3.5 inch | **[Step-by-step manual](https://learn.lonelybinary.com/manuals/lcd)** | [SelfTest](examples/01_Start_Here/SelfTest), then [11 lessons](examples/02_TFT_Narrow_Lessons/README.md) |
| **Narrow**: 1.14, 1.68, 1.9, 2.25, 2.79 inch | **[Narrow LCD guide](https://github.com/Lonely-Binary/TFT-LCD/blob/main/narrow-lcd/README.md)** | [SelfTest](examples/01_Start_Here/SelfTest), then [11 lessons](examples/02_TFT_Narrow_Lessons/README.md) |
| <a id="vga-16-bit-esp32-s3"></a>**VGA** board | [VGA guide](docs/vga.md) | [12 examples](examples/README.md#vga) |
| <a id="hdmi-esp32-s3"></a>**HDMI** board | [HDMI guide](docs/hdmi.md) | [10 examples](examples/README.md#hdmi) |
| **Touch** displays | [Touch guide](docs/touch.md) | [Touch examples](examples/README.md#touch) |
| **Square**, **reflective** and **RGB** displays | [All panels](docs/panels.md) | [All examples](examples/README.md) |

## Test a TFT or narrow display

1. Plug the ribbon cable into your Lonely Binary breakout, or [connect the 8 wires](docs/wiring.md).
   Use **3.3 V, never 5 V**.
2. In the Arduino IDE, install **Lonely Binary Display** from the Library Manager and pick
   your board in **Tools ▸ Board**.
3. Open **File ▸ Examples ▸ Lonely Binary Display ▸ 01_Start_Here ▸ SelfTest** (in library
   version 0.2.0, `SelfTest` is directly in the list) and change `LB_TFT_24` to your display:

   | TFT | Constant | Narrow | Constant |
   | --- | --- | --- | --- |
   | 0.96 inch | `LB_TFT_096` | 1.14 inch | `LB_NARROW_114` |
   | 1.8 inch | `LB_TFT_18` | 1.68 inch | `LB_NARROW_168` |
   | 2.0 inch | `LB_TFT_20` | 1.9 inch | `LB_NARROW_19` |
   | 2.4 inch | `LB_TFT_24` | 2.25 inch | `LB_NARROW_225` |
   | 2.8 inch | `LB_TFT_28` | 2.79 inch | `LB_NARROW_279` |
   | 3.5 inch | `LB_TFT_35` | | |

4. Upload. You see solid colours, then colour bars with the display's name.

Blank screen? Go to [When nothing appears](https://learn.lonelybinary.com/manuals/lcd/when-nothing-appears).

## Learn to draw on it

**11 lessons, from Hello World to a clock with moving hands:**
[Arduino](examples/02_TFT_Narrow_Lessons/README.md) ·
[MicroPython](micropython/lessons/README.md)

Every lesson runs on every TFT and narrow display. You change one line.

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
