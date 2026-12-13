"""
Lesson 05 - lines, boxes, circles and a smooth animation

YOU WILL LEARN
  - rect() and circle() are outlines, fill_rect() and fill_circle() are solid
  - working out positions from w and h, so it fits every screen
  - animation without flicker: erase only the old shape, not the whole screen

TRY THIS
  - make the ball bigger, or faster

Works on every display in the TFT Kit and the Narrow TFT Kit: change the one
screen line below.
Install the library first (see README.md in this folder), then:
    mpremote run lesson05_graphics.py
"""

import time
from lb_display import LBDisplay, BLACK, WHITE, RED, GREEN, BLUE, YELLOW, CYAN
from lb_panels import TFT_24 as SCREEN      # <- YOUR SCREEN. The only line to change.
# TFT Kit:        TFT_096  TFT_18  TFT_20  TFT_24  TFT_28  TFT_35
# Narrow TFT Kit: NARROW_114  NARROW_168  NARROW_19  NARROW_225  NARROW_279

d = LBDisplay(SCREEN)       # the pins of the Lonely Binary breakout
d.begin()
tft = d.gfx()               # everything is drawn on this
w, h = d.width(), d.height()

s = min(w, h) // 4                  # a handy unit: a quarter of the shorter side


def next_page():
    time.sleep(2)
    tft.fill(BLACK)


tft.fill(BLACK)

# Lines: from x, y to x, y. The last pixel is w - 1, not w.
tft.line(0, 0, w - 1, h - 1, GREEN)
tft.line(w - 1, 0, 0, h - 1, BLUE)
tft.rect(0, 0, w, h, WHITE)
next_page()

# Outlines on the left, solid shapes on the right.
tft.rect(w // 4 - s // 2, h // 4 - s // 2, s, s, RED)
tft.fill_rect(w * 3 // 4 - s // 2, h // 4 - s // 2, s, s, RED)
tft.circle(w // 4, h * 3 // 4, s // 2, CYAN)
tft.fill_circle(w * 3 // 4, h * 3 // 4, s // 2, CYAN)
next_page()

# Three icons: play, stop, record.
y, r = h // 2, min(w // 8, s)
tft.fill_triangle(w // 6 - r, y - r, w // 6 - r, y + r, w // 6 + r, y, GREEN)
tft.fill_rect(w // 2 - r, y - r, 2 * r, 2 * r, WHITE)
tft.fill_circle(w * 5 // 6, y, r, RED)
next_page()

# A progress bar: an outline, then a solid bar that only grows.
bar_w = w - 20
tft.rect(10, h // 2 - 8, bar_w, 16, WHITE)
for percent in range(0, 101, 4):
    tft.fill_rect(12, h // 2 - 6, (bar_w - 4) * percent // 100, 12, GREEN)
    time.sleep(0.05)
next_page()

# A bouncing ball.
r = s // 2
x, step = r + 1, 4
while True:
    tft.fill_circle(x, h // 2, r, BLACK)        # erase the old ball
    if not r <= x + step <= w - 1 - r:          # turn round at the edge
        step = -step
    x += step
    tft.fill_circle(x, h // 2, r, YELLOW)       # draw the new one
    time.sleep(0.02)
