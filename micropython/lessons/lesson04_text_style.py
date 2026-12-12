"""
Lesson 04 - labels, highlights and text backgrounds

YOU WILL LEARN
  - bg= sets the colour behind the letters
  - a label is a filled rectangle with text on top
  - writing over old text: the background wipes out what was there

TRY THIS
  - add a fifth label

Works on every display in the TFT Kit and the Narrow TFT Kit: change the one
screen line below.
Install the library first (see README.md in this folder), then:
    mpremote run lesson04_text_style.py
"""

import time
from lb_display import LBDisplay, BLACK, WHITE, RED, GREEN, BLUE, YELLOW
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


labels = [
    ("SUCCESS", GREEN, BLACK),      # words, background, text colour
    ("WARNING", YELLOW, BLACK),
    ("ERROR", RED, WHITE),
    ("INFO", BLUE, WHITE),
]

tft.fill(BLACK)
row_h = h // 5                      # four labels, and a counter at the bottom

for i, (text, bg, color) in enumerate(labels):
    y = i * row_h
    tft.fill_rect(2, y + 1, w - 4, row_h - 2, bg)
    draw_in_box(text, 4, y + 1, w - 8, row_h - 2, 4, color, bg)

seconds = 0
while True:
    tft.text("%d s" % seconds, 4, 4 * row_h + 2, WHITE, bg=BLACK)
    seconds += 1
    time.sleep(1)
