"""
Lesson 03 - big text, small text, and text in the middle

YOU WILL LEARN
  - a letter is 8 x 8 pixels, times the scale
  - so a word is len(word) * 8 * scale pixels wide
  - how to put text exactly in the middle of any screen

TRY THIS
  - change "SIZE" to a longer word and watch the sizes change

Works on every display in the TFT Kit and the Narrow TFT Kit: change the one
screen line below.
Install the library first (see README.md in this folder), then:
    mpremote run lesson03_text_size.py
"""

import time
from lb_display import LBDisplay, BLACK, WHITE, YELLOW, CYAN
from lb_panels import TFT_24 as SCREEN      # <- YOUR SCREEN. The only line to change.
# TFT Kit:        TFT_096  TFT_18  TFT_20  TFT_24  TFT_28  TFT_35
# Narrow TFT Kit: NARROW_114  NARROW_168  NARROW_19  NARROW_225  NARROW_279

d = LBDisplay(SCREEN)       # the pins of the Lonely Binary breakout
d.begin()
tft = d.gfx()               # everything is drawn on this
w, h = d.width(), d.height()

def draw_centered(text, scale):
    x = (w - len(text) * 8 * scale) // 2
    y = (h - 8 * scale) // 2
    tft.text(text, x, y, WHITE, scale=scale)


# Part 1: the same word, one size bigger each time, until it is too big.
for scale in range(1, 9):
    if len("SIZE") * 8 * scale > w or 8 * scale > h:
        break
    tft.fill(BLACK)
    draw_centered("SIZE", scale)
    time.sleep(1)

# Part 2: a title, a subtitle and some small text.
tft.fill(BLACK)
scale = min(4, w // (len("TITLE") * 8))     # the biggest title that fits, up to 4
y = 2
tft.text("TITLE", 4 if scale > 1 else 0, y, YELLOW, scale=scale)
y += 8 * scale + 6
tft.text("Subtitle", 4, y, CYAN)
y += 14
tft.text("Text", 4, y, WHITE)
