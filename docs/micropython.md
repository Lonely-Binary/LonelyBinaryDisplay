[← Back to the start page](../README.md)

# MicroPython

New here? Start with the [11 lessons](../micropython/lessons/README.md).

Runs on **stock MicroPython** from micropython.org — no custom firmware build.

```bash
mpremote mip install github:Lonely-Binary/LonelyBinaryDisplay/micropython
```

```python
from lb_display import LBDisplay, BLACK, WHITE
from lb_panels import TFT_24          # ← the only line that changes

d = LBDisplay(TFT_24)
d.begin()
d.backlight(255)

tft = d.gfx()
tft.fill(BLACK)
tft.text("Hello", 10, 10, WHITE, scale=2)
```

Colour order and inversion live on the panel, so override them by copying it:

```python
panel = dict(TFT_24)
panel["bgr"] = True             # red and blue swapped
panel["invert"] = False         # black coming out white
d = LBDisplay(panel)
```

So do the offsets of the glass in the controller's memory. `set_rotation()`
picks the right ones for each rotation, and an `xstart` or `ystart` you set on
the copy is used in all four instead.

Your own wiring, same rule — copy the default, change what differs:

```python
import lb_panels
from lb_display import LBDisplay, detect_board
from lb_panels import TFT_24

pins = dict(lb_panels.WIRING[detect_board()])
pins["cs"] = 5
pins["backlight"] = -1          # no backlight pin on this board

d = LBDisplay(TFT_24, wiring=pins)
d.begin()
```

The setup calls mirror the Arduino ones: `begin()`, `backlight()`,
`set_vcom()` / `vcom()` (after `begin()`; or `panel["vcom"]` on a copy of the
panel dict), `set_rotation()`, `width()`, `height()`, `self_test()`, `print_info()`. Drawing
is different for now: on MicroPython it is on the object `gfx()` returns, not
on the display itself.

`nv3007.py` is only imported when a NV3007 panel is selected, so the other nine
panels don't need it on the board.
