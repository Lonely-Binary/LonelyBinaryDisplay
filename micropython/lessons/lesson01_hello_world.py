"""
Lesson 01 - your first words on the screen

YOU WILL LEARN
  - what every script starts with: begin(), then draw
  - x grows to the right, y grows DOWN, and (0, 0) is the top left corner
  - text(words, x, y, color, scale)

TRY THIS
  - change "World" to your own name
  - change scale from 2 to 1 or 3

Works on every display in the TFT Kit and the Narrow TFT Kit: change the one
screen line below.
Install the library first (see README.md in this folder), then:
    mpremote run lesson01_hello_world.py
"""

from lb_display import LBDisplay, BLACK, WHITE
from lb_panels import TFT_24 as SCREEN      # <- YOUR SCREEN. The only line to change.
# TFT Kit:        TFT_096  TFT_18  TFT_20  TFT_24  TFT_28  TFT_35
# Narrow TFT Kit: NARROW_114  NARROW_168  NARROW_19  NARROW_225  NARROW_279

d = LBDisplay(SCREEN)       # the pins of the Lonely Binary breakout
d.begin()
tft = d.gfx()               # everything is drawn on this
w, h = d.width(), d.height()

tft.fill(BLACK)                             # paint the whole screen black
tft.text("Hello", 0, 4, WHITE, scale=2)     # words, x, y, colour, size
tft.text("World", 0, 30, WHITE, scale=2)
