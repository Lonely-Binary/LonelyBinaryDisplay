"""
Lesson 06 - turning the picture

YOU WILL LEARN
  - set_rotation(0 to 3) turns the picture in steps of 90 degrees
  - the width and height swap when you turn the screen on its side
  - (0, 0) is always the top left corner of the turned picture

TRY THIS
  - find the number that suits your project and use it in the other lessons

Works on every display in the TFT Kit and the Narrow TFT Kit: change the one
screen line below.
Install the library first (see README.md in this folder), then:
    mpremote run lesson06_rotation.py
"""

import time
from lb_display import LBDisplay, BLACK, WHITE, BLUE, YELLOW, CYAN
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


while True:
    for rotation in range(4):
        d.set_rotation(rotation)
        w, h = d.width(), d.height()        # ask again after every turn

        tft.fill(BLACK)
        tft.rect(0, 0, w, h, BLUE)
        tft.fill_rect(0, 0, 8, 8, YELLOW)   # marks (0, 0)
        draw_in_box("Rot %d" % rotation, 4, 8, w - 8, h // 2 - 8, 4, WHITE)
        draw_in_box("%dx%d" % (w, h), 4, h // 2, w - 8, h // 2 - 2, 3, CYAN)
        time.sleep(3)
