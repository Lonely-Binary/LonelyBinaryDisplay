[← Back to the start page](../../README.md)

# 11 lessons for the TFT Kit and the Narrow TFT Kit (MicroPython)

Start at lesson 1 and go down. Each lesson is one short script that adds one idea.

Every lesson runs on every display in both kits: 0.96, 1.8, 2.0, 2.4, 2.8 and 3.5 inch (TFT
Kit), and 1.14, 1.68, 1.9, 2.25 and 2.79 inch (Narrow TFT Kit). Prefer Arduino? Here are the
[same lessons in Arduino](../../examples/02_Lessons_Both_TFT_Kits/README.md).

## Before lesson 1

1. [Wire your display](../../docs/wiring.md). Use **3.3 V, never 5 V**.
2. Put [MicroPython](https://micropython.org/download/?port=esp32) on your ESP32 or ESP32-S3.
   The standard version is fine.
3. On your computer, install `mpremote`, then use it to put the library on the board:

   ```bash
   pip install mpremote
   ```

   ```bash
   mpremote mip install github:Lonely-Binary/LonelyBinaryDisplay/micropython
   ```

## In every lesson

Change one line to match your display:

```python
from lb_panels import TFT_24 as SCREEN      # the sizes are listed under this line
```

Then download the lesson and run it from its folder:

```bash
mpremote run lesson01_hello_world.py
```

Lessons that keep running stop with **Ctrl+C**.

| | Lesson | What you build | What you learn |
| --- | --- | --- | --- |
| 1 | [hello_world](lesson01_hello_world.py) | Your first words on the screen | Coordinates, text, text size |
| 2 | [colors](lesson02_colors.py) | Every colour, and your own mix | Filling the screen, mixing colours |
| 3 | [text_size](lesson03_text_size.py) | Big text, small text, centred text | Measuring text before you draw it |
| 4 | [text_style](lesson04_text_style.py) | Status labels and a counter | Text backgrounds, replacing old text |
| 5 | [graphics](lesson05_graphics.py) | Shapes, icons, a progress bar, a bouncing ball | Outlines, solid shapes, animation without flicker |
| 6 | [rotation](lesson06_rotation.py) | The picture, turned four ways | `set_rotation()` and what it does to width and height |
| 7 | [system_info](lesson07_system_info.py) | A screen of facts about your board | Laying out rows, updating one value |
| 8 | [menu](lesson08_menu.py) | A menu you move through with the BOOT button | Highlighting, reading a button |
| 9 | [data_monitoring](lesson09_data_monitoring.py) | Two live gauges | Writing a function once, using it twice |
| 10 | [notification](lesson10_notification.py) | A message that pops up | Building a card, blinking |
| 11 | [clock](lesson11_clock.py) | A clock with moving hands | `sin()` and `cos()`, keeping time |

Every function: [MicroPython guide](../../docs/micropython.md).
