"""
Lesson 10 - a message that pops up

YOU WILL LEARN
  - building a card from a box, a circle and text
  - placing things from the edges of the card, not of the screen
  - blinking without redrawing everything

TRY THIS
  - change the message, or the colour of the icon

Works on every display in the TFT Kit and the Narrow TFT Kit: change the one
screen line below.
Install the library first (see README.md in this folder), then:
    mpremote run lesson10_notification.py
"""

import time
from lb_display import LBDisplay, BLACK, WHITE, RED, BLUE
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


# The card, with the same margin on every side.
margin = 4
cw, ch = w - 2 * margin, h - 2 * margin
tft.fill(BLUE)
tft.fill_rect(margin, margin, cw, ch, WHITE)

if w > h:                               # wide screen: icon left, text right
    icon_r = min(ch // 3, cw // 8)
    icon_x = margin + icon_r + 8
    icon_y = margin + ch // 2
    text_x = icon_x + icon_r + 6
    text_y = margin + 4
    text_w = margin + cw - text_x - 4
    text_h = (ch - 8) // 2
else:                                   # tall screen: icon above the text
    icon_r = min(cw // 4, ch // 8)
    icon_x = margin + cw // 2
    icon_y = margin + ch // 4
    text_x = margin + 2
    text_y = margin + ch // 2
    text_w = cw - 4
    text_h = ch // 5


def draw_icon(color):
    tft.fill_circle(icon_x, icon_y, icon_r, color)
    # The "!" is a box and a dot, so it has no background of its own.
    t = max(2, icon_r // 5)
    tft.fill_rect(icon_x - t // 2, icon_y - icon_r // 2, t, icon_r * 6 // 10, WHITE)
    tft.fill_rect(icon_x - t // 2, icon_y + icon_r // 2 - t, t, t, WHITE)


draw_in_box("New mail", text_x, text_y, text_w, text_h, 3, BLACK, WHITE)
draw_in_box("3 unread", text_x, text_y + text_h, text_w, text_h, 2, BLUE, WHITE)

while True:
    draw_icon(BLUE)
    time.sleep(0.7)
    draw_icon(RED)
    time.sleep(0.7)
