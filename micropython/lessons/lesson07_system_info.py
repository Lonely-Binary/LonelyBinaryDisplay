"""
Lesson 07 - a screen of facts about your board

YOU WILL LEARN
  - laying a screen out in rows: a name on the left, a value on the right
  - reading real values from the ESP32
  - changing only the text that changed

TRY THIS
  - add a fourth row of your own

Works on every display in the TFT Kit and the Narrow TFT Kit: change the one
screen line below.
Install the library first (see README.md in this folder), then:
    mpremote run lesson07_system_info.py
"""

import gc
import machine
import time
from lb_display import LBDisplay, BLACK, WHITE, GREEN, YELLOW, CYAN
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


ROWS = 3
title_h = h // 4
row_h = (h - title_h) // ROWS
scale = fit_scale("CPU 240MHz", w, row_h, 3)      # the longest row


def draw_row(row, name, value, color):
    y = title_h + row * row_h
    tft.fill_rect(0, y, w, 8 * scale, BLACK)        # wipe the old row
    tft.text(name, 0, y, WHITE, scale=scale)
    tft.text(value, w - len(value) * 8 * scale, y, color, scale=scale)


tft.fill(BLACK)
draw_in_box("SYSTEM", 4, 0, w - 8, title_h - 4, 4, YELLOW)
tft.hline(0, title_h - 3, w, CYAN)
draw_row(0, "CPU", "%dMHz" % (machine.freq() // 1000000), WHITE)

while True:
    draw_row(1, "Free", "%dK" % (gc.mem_free() // 1024), GREEN)
    draw_row(2, "Up", "%ds" % (time.ticks_ms() // 1000), CYAN)
    time.sleep(1)
