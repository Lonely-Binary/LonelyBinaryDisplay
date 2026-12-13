"""
Lesson 08 - a menu you can move through

YOU WILL LEARN
  - drawing a list, with the chosen line highlighted
  - reading the BOOT button on your board
  - redrawing only the two lines that changed

TRY THIS
  - add a fifth item to the menu

Works on every display in the TFT Kit and the Narrow TFT Kit: change the one
screen line below.
Install the library first (see README.md in this folder), then:
    mpremote run lesson08_menu.py
"""

import time
from machine import Pin
from lb_display import LBDisplay, BLACK, WHITE, BLUE, CYAN
from lb_panels import TFT_24 as SCREEN      # <- YOUR SCREEN. The only line to change.
# TFT Kit:        TFT_096  TFT_18  TFT_20  TFT_24  TFT_28  TFT_35
# Narrow TFT Kit: NARROW_114  NARROW_168  NARROW_19  NARROW_225  NARROW_279

d = LBDisplay(SCREEN)       # the pins of the Lonely Binary breakout
d.begin()
tft = d.gfx()               # everything is drawn on this
w, h = d.width(), d.height()


def fit_scale(text, w, h, max_scale):
    """The biggest scale at which `text` fits in w x h. A letter is 8 x 8 pixels."""
    return max(1, min(max_scale, w // (len(text) * 8), h // 8))


def draw_in_box(text, x, y, w, h, max_scale, color, bg=BLACK):
    """Text in the middle of a box, as big as fits."""
    scale = fit_scale(text, w, h, max_scale)
    tft.text(text, x + (w - len(text) * 8 * scale) // 2,
             y + (h - 8 * scale) // 2, color, bg=bg, scale=scale)


button = Pin(0, Pin.IN, Pin.PULL_UP)        # the BOOT button. Pressed = 0

items = ["Settings", "Data", "About", "Exit"]
selected = 0
row_h = h // (len(items) + 1)
scale = fit_scale("Settings", w - 8, row_h, 4)      # the longest item


def draw_item(i):
    chosen = i == selected
    bg = CYAN if chosen else BLACK
    y = (i + 1) * row_h                     # row 0 is the title
    tft.fill_rect(0, y, w, row_h, bg)
    draw_in_box(items[i], 4, y, w - 8, row_h, scale, BLACK if chosen else WHITE, bg)


tft.fill(BLACK)
tft.fill_rect(0, 0, w, row_h, BLUE)
draw_in_box("MENU", 4, 0, w - 8, row_h, scale, WHITE, BLUE)
for i in range(len(items)):
    draw_item(i)
print("Press BOOT to move down the menu.")

while True:
    if button.value() == 0:
        old = selected
        selected = (selected + 1) % len(items)      # after the last, the first
        draw_item(old)
        draw_item(selected)
        print(items[selected])
        while button.value() == 0:                  # wait until it is let go
            time.sleep(0.01)
        time.sleep(0.03)                            # and until it stops bouncing
    time.sleep(0.01)
