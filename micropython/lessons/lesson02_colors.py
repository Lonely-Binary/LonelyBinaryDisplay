"""
Lesson 02 - the colours, and how to mix your own

YOU WILL LEARN
  - fill() paints everything in one colour
  - the ready-made colours: RED, GREEN, BLUE and so on
  - color565(red, green, blue) mixes any colour, 0 to 255 each

TRY THIS
  - mix your own colour in the last line of the list

Works on every display in the TFT Kit and the Narrow TFT Kit: change the one
screen line below.
Install the library first (see README.md in this folder), then:
    mpremote run lesson02_colors.py
"""

import time
from lb_display import LBDisplay, BLACK, RED, GREEN, BLUE, YELLOW, MAGENTA, CYAN
from lb_panels import TFT_24 as SCREEN      # <- YOUR SCREEN. The only line to change.
# TFT Kit:        TFT_096  TFT_18  TFT_20  TFT_24  TFT_28  TFT_35
# Narrow TFT Kit: NARROW_114  NARROW_168  NARROW_19  NARROW_225  NARROW_279
from st77xx import color565

d = LBDisplay(SCREEN)       # the pins of the Lonely Binary breakout
d.begin()
tft = d.gfx()               # everything is drawn on this
w, h = d.width(), d.height()

colors = [
    ("RED", RED),
    ("GREEN", GREEN),
    ("BLUE", BLUE),
    ("YELLOW", YELLOW),
    ("MAGENTA", MAGENTA),
    ("CYAN", CYAN),
    ("MY MIX", color565(255, 120, 60)),     # red, green, blue
]

# One full screen of each colour.
for name, color in colors:
    tft.fill(color)
    time.sleep(1)

# The names, one per row, each in its own colour.
tft.fill(BLACK)
row_h = h // len(colors)
scale = 2 if row_h >= 18 and w >= 160 else 1

for i, (name, color) in enumerate(colors):
    y = i * row_h
    tft.fill_rect(0, y, 14, row_h - 1, color)
    tft.text(name, 20, y, color, scale=scale)
