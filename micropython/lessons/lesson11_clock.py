"""
Lesson 11 - a clock with moving hands

YOU WILL LEARN
  - sin() and cos() place a point on a circle
  - erasing a hand by drawing it again in black
  - keeping time with time.ticks_ms()

TRY THIS
  - set START_HOUR and START_MINUTE to the time now

Works on every display in the TFT Kit and the Narrow TFT Kit: change the one
screen line below.
Install the library first (see README.md in this folder), then:
    mpremote run lesson11_clock.py
"""

import math
import time
from lb_display import LBDisplay, BLACK, WHITE, RED, GREEN, YELLOW
from lb_panels import TFT_24 as SCREEN      # <- YOUR SCREEN. The only line to change.
# TFT Kit:        TFT_096  TFT_18  TFT_20  TFT_24  TFT_28  TFT_35
# Narrow TFT Kit: NARROW_114  NARROW_168  NARROW_19  NARROW_225  NARROW_279

d = LBDisplay(SCREEN)       # the pins of the Lonely Binary breakout
d.begin()
tft = d.gfx()               # everything is drawn on this
w, h = d.width(), d.height()

START_HOUR, START_MINUTE = 10, 8

cx, cy = w // 2, h // 2
radius = min(cx, cy) - 2


def draw_ray(turn, start, end, color):
    """A line at `turn` (0.0 to 1.0, 0 = 12 o'clock), from `start` to `end`
    pixels away from the middle."""
    a = turn * 2 * math.pi
    tft.line(cx + int(start * math.sin(a)), cy - int(start * math.cos(a)),
             cx + int(end * math.sin(a)), cy - int(end * math.cos(a)), color)


def draw_hands(t, hour_color, minute_color, second_color):
    draw_ray(t % 43200 / 43200, 0, radius * 5 // 10, hour_color)      # 12 hours
    draw_ray(t % 3600 / 3600, 0, radius * 7 // 10, minute_color)      # 1 hour
    draw_ray(t % 60 / 60, 0, radius * 8 // 10, second_color)          # 1 minute


tft.fill(BLACK)
tft.circle(cx, cy, radius, WHITE)
for i in range(12):
    draw_ray(i / 12, radius * 9 // 10, radius - 1, WHITE)

now = START_HOUR * 3600 + START_MINUTE * 60
draw_hands(now, RED, GREEN, YELLOW)
last = time.ticks_ms()

while True:
    if time.ticks_diff(time.ticks_ms(), last) >= 1000:
        last = time.ticks_add(last, 1000)
        draw_hands(now, BLACK, BLACK, BLACK)        # erase the old hands
        now += 1
        draw_hands(now, RED, GREEN, YELLOW)
        tft.fill_circle(cx, cy, 2, WHITE)
    time.sleep(0.02)
