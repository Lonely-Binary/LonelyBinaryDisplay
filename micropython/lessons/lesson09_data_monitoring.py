"""
Lesson 09 - two live gauges

YOU WILL LEARN
  - a card: a frame, a name, a number and a bar
  - writing it once as a function and using it twice
  - choosing the colour from the value

TRY THIS
  - replace the made-up numbers with a reading from your own sensor

Works on every display in the TFT Kit and the Narrow TFT Kit: change the one
screen line below.
Install the library first (see README.md in this folder), then:
    mpremote run lesson09_data_monitoring.py
"""

import random
import time
from lb_display import LBDisplay, BLACK, WHITE, RED, GREEN, YELLOW, CYAN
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


def draw_card(name, x, y, cw, ch):
    """The parts that never change."""
    tft.rect(x, y, cw, ch, WHITE)
    draw_in_box(name, x + 2, y + 2, cw - 4, ch // 4, 2, CYAN)
    tft.rect(x + 4, y + ch * 3 // 4, cw - 8, ch // 4 - 4, WHITE)


def draw_value(percent, x, y, cw, ch):
    """The number and the bar. percent is 0 to 100."""
    color = GREEN if percent < 60 else YELLOW if percent < 85 else RED
    # Always four characters wide, so the new number covers the old one.
    draw_in_box("%3d%%" % percent, x + 2, y + ch // 4, cw - 4, ch // 2 - 2, 4, WHITE)

    bar_x, bar_y, bar_w, bar_h = x + 5, y + ch * 3 // 4 + 1, cw - 10, ch // 4 - 6
    full = bar_w * percent // 100
    tft.fill_rect(bar_x, bar_y, full, bar_h, color)
    tft.fill_rect(bar_x + full, bar_y, bar_w - full, bar_h, BLACK)


if w > h:                               # wide screen: side by side
    cards = [(0, 0, w // 2 - 1, h), (w // 2, 0, w // 2, h)]
else:                                   # tall screen: one above the other
    cards = [(0, 0, w, h // 2 - 1), (0, h // 2, w, h // 2)]

tft.fill(BLACK)
draw_card("CPU", *cards[0])
draw_card("MEM", *cards[1])
values = [45, 62]

while True:
    for i in range(2):
        draw_value(values[i], *cards[i])
        # Made-up numbers. Put your own sensor here.
        values[i] = max(0, min(100, values[i] + random.randint(-8, 8)))
    time.sleep(1)
