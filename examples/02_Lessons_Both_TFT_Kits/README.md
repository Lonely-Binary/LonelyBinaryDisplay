[← Back to the start page](../../README.md)

# 11 lessons for the TFT Kit and the Narrow TFT Kit (Arduino)

Start at lesson 1 and go down. Each lesson is one short sketch that adds one idea.

Every lesson runs on every display in both kits: 0.96, 1.8, 2.0, 2.4, 2.8 and 3.5 inch (TFT
Kit), and 1.14, 1.68, 1.9, 2.25 and 2.79 inch (Narrow TFT Kit). Prefer Python? Here are the
[same lessons in MicroPython](../../micropython/lessons/README.md).

## Before lesson 1

1. [Wire your display](../../docs/wiring.md). Use **3.3 V, never 5 V**.
2. In the Arduino IDE, install **Lonely Binary Display** from the Library Manager and pick
   your board in **Tools ▸ Board**.
3. Run [SelfTest](../01_Start_Here/SelfTest/SelfTest.ino). If you see colours, you are ready.
   If not, find the fix for your kit: [TFT Kit](https://learn.lonelybinary.com/manuals/lcd/when-nothing-appears) · [Narrow TFT Kit](https://learn.lonelybinary.com/manuals/narrow-lcd/when-it-does-not-work).

## In every lesson

Change one line to match your display, then upload:

```cpp
LB_Display display(LB_TFT_24);   // the sizes are listed under this line
```

| | Lesson | What you build | What you learn |
| --- | --- | --- | --- |
| 1 | [HelloWorld](Lesson01_HelloWorld/Lesson01_HelloWorld.ino) | Your first words on the screen | Coordinates, text, text size |
| 2 | [Colors](Lesson02_Colors/Lesson02_Colors.ino) | Every colour, and your own mix | Filling the screen, mixing colours |
| 3 | [TextSize](Lesson03_TextSize/Lesson03_TextSize.ino) | Big text, small text, centred text | Measuring text before you draw it |
| 4 | [TextStyle](Lesson04_TextStyle/Lesson04_TextStyle.ino) | Status labels and a counter | Text backgrounds, replacing old text |
| 5 | [Graphics](Lesson05_Graphics/Lesson05_Graphics.ino) | Shapes, icons, a progress bar, a bouncing ball | Outlines, solid shapes, animation without flicker |
| 6 | [Rotation](Lesson06_Rotation/Lesson06_Rotation.ino) | The picture, turned four ways | `setRotation()` and what it does to width and height |
| 7 | [SystemInfo](Lesson07_SystemInfo/Lesson07_SystemInfo.ino) | A screen of facts about your board | Laying out rows, updating one value |
| 8 | [Menu](Lesson08_Menu/Lesson08_Menu.ino) | A menu you move through with the BOOT button | Highlighting, reading a button |
| 9 | [DataMonitoring](Lesson09_DataMonitoring/Lesson09_DataMonitoring.ino) | Two live gauges | Writing a function once, using it twice |
| 10 | [Notification](Lesson10_Notification/Lesson10_Notification.ino) | A message that pops up | Building a card, blinking |
| 11 | [Clock](Lesson11_Clock/Lesson11_Clock.ino) | A clock with moving hands | `sin()` and `cos()`, keeping time |

Library version 0.2.0 does not have the lessons in its Examples menu. Until the next version,
open a lesson above, copy the code into a new sketch, and upload it.

## After lesson 11

- Buttons, gauges and charts: [Lonely Binary LVGL](https://github.com/Lonely-Binary/LonelyBinaryLVGL)
- Every drawing function: [Arduino guide and API](../../docs/arduino.md)
