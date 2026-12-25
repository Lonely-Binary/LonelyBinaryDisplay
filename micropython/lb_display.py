"""
lb_display.py - one-line setup for every Lonely Binary SPI display.

Every panel in the range plugs into the same 15-pin FPC breakout, so swapping a
screen is a hardware no-op. This makes it a software no-op too:

    from lb_display import LBDisplay, RED, WHITE
    from lb_panels import TFT_24            # <- the ONLY line that changes

    d = LBDisplay(TFT_24)
    d.begin()
    d.backlight(255)

    tft = d.gfx()
    tft.fill(RED)
    tft.text("Hello", 10, 10, WHITE, scale=2)

The panel constant carries the driver class, resolution, rotation, x/y offset,
colour order, inversion, SPI clock and backlight polarity. The GPIOs come from
the same table and follow the chip this runs on - classic ESP32 or ESP32-S3,
detected at runtime.

Mirrors the Arduino API of the same library: LB_Display / begin() / gfx() /
backlight() / set_rotation() / self_test() / print_info().

Files to copy to the board:
    lb_display.py  lb_panels.py  st77xx.py   (+ nv3007.py for 1.68 / 2.79 inch)

Or install with mip:
    mpremote mip install github:Lonely-Binary/LonelyBinaryDisplay/micropython

MIT License - Lonely Binary
"""

import os
import time
from machine import Pin, SPI, PWM

import st77xx
import lb_panels

# Colour names, re-exported so a sketch needs one import.
BLACK = st77xx.BLACK
WHITE = st77xx.WHITE
RED = st77xx.RED
GREEN = st77xx.GREEN
BLUE = st77xx.BLUE
YELLOW = st77xx.YELLOW
MAGENTA = st77xx.MAGENTA
CYAN = st77xx.CYAN


def detect_board():
    """'esp32s3' or 'esp32', from the chip this is running on."""
    return "esp32s3" if "ESP32S3" in os.uname().machine else "esp32"


class LBDisplay:
    def __init__(self, panel, wiring=None, board=None):
        """
        panel  - a constant from lb_panels (TFT_24, NARROW_19, ...)
        wiring - your own pins, when the display is not on the Lonely Binary
                 breakout. Start from the default and change what differs:

                     import lb_panels
                     pins = dict(lb_panels.WIRING["esp32"])
                     pins["cs"] = 5
                     pins["backlight"] = -1      # no backlight pin
                     d = LBDisplay(TFT_24, wiring=pins)

                 Copying the default rather than writing a dict from scratch
                 keeps the right spi_id for your chip - the SPI bus numbering
                 is not the same on an ESP32-S3 as on a classic ESP32.
        board  - force "esp32s3" or "esp32" instead of detecting the chip.
        """
        self.panel = panel
        self.board = board or detect_board()
        self.wiring = wiring or lb_panels.WIRING[self.board]
        self.custom_wiring = wiring is not None
        self.tft = None
        self.spi = None
        self._pwm = None
        self._bl = None

    # -- bring-up ------------------------------------------------------------

    def begin(self):
        p, w = self.panel, self.wiring

        self.spi = SPI(w["spi_id"], baudrate=p["baudrate"],
                       polarity=0, phase=0,
                       sck=Pin(w["sclk"]), mosi=Pin(w["mosi"]), miso=None)

        kw = dict(dc=Pin(w["dc"]), cs=Pin(w["cs"]), rst=Pin(w["rst"]),
                  width=p["width"], height=p["height"],
                  rotation=p["rotation"],
                  offsets=self._offsets(),
                  bgr=p["bgr"], invert=p["invert"],
                  flip_x=p["flip_x"], flip_y=p["flip_y"])

        cls = p["cls"]
        if cls.startswith("NV3007"):
            # Only imported when a NV3007 panel is actually selected, so the
            # other nine panels never need nv3007.py on the board.
            import nv3007
            self.tft = getattr(nv3007, cls)(self.spi, **kw)
        else:
            self.tft = getattr(st77xx, cls)(self.spi, **kw)

        # VCOM from the panel table, after the init sequence. None keeps the
        # controller's own (see set_vcom()).
        if p.get("vcom") is not None:
            self.tft.set_vcom(p["vcom"])

        self._backlight_begin()
        self.backlight(255)
        return self.tft

    def _offsets(self):
        """The panel's (col1, row1, col2, row2). An xstart or ystart changed
        on a copy of the panel dict wins, in all four rotations."""
        p = self.panel
        xs, ys = p["xstart"], p["ystart"]
        col1, row1, col2, row2 = p.get("offsets") or (xs, ys, xs, ys)
        # The table's own xstart / ystart are always col2 / row1 (see
        # tools/gen_panels.py), so anything else was set by the sketch.
        if xs != col2:
            col1 = col2 = xs
        if ys != row1:
            row1 = row2 = ys
        return col1, row1, col2, row2

    def gfx(self):
        """The drawing surface. Same name as the Arduino API."""
        return self.tft

    # -- backlight -----------------------------------------------------------

    def _backlight_begin(self):
        # Every panel in the range dims, so the backlight is always PWM.
        # backlight(255) is simply full brightness.
        pin = self.wiring["backlight"]
        if pin is not None and pin >= 0:
            self._pwm = PWM(Pin(pin), freq=5000)

    def backlight(self, level):
        """0 = off, 255 = full. Whether the panel is wired active-low is
        decided by the panel table, never by the caller - which is the whole
        point. Getting it backwards is the classic 'why is my screen dark at
        255'."""
        if self._pwm is None:
            return
        level = max(0, min(255, int(level)))
        duty = 255 - level if self.panel["bl_active_low"] else level
        self._pwm.duty_u16(duty * 257)

    # -- VCOM ----------------------------------------------------------------

    def set_vcom(self, value):
        """The LCD's common-electrode voltage, 0x00-0x3F. A value that does
        not suit the glass makes mid tones of a still picture shimmer as if the
        backlight were unsteady. ST7796: 0.5 V + 0.025 V x value, ST7789:
        0.1 V + 0.025 V x value. False on any other controller. After begin();
        or put it on a copy of the panel dict as "vcom" before."""
        return bool(self.tft and hasattr(self.tft, "set_vcom")
                    and self.tft.set_vcom(value))

    def vcom(self):
        """The VCOM value in use, or None where it is not adjustable."""
        return self.tft.vcom() if self.tft and hasattr(self.tft, "vcom") else None

    def vcom_volts(self):
        v = self.vcom()
        return None if v is None else self.tft._VCOM_BASE + 0.025 * v

    # -- geometry ------------------------------------------------------------

    def set_rotation(self, r):
        self.tft.set_rotation(r & 3)

    def width(self):
        return self.tft.width if self.tft else self.panel["width"]

    def height(self):
        return self.tft.height if self.tft else self.panel["height"]

    # -- diagnostics ---------------------------------------------------------

    def print_info(self):
        p, w = self.panel, self.wiring
        print("---- Lonely Binary Display ----")
        print("Panel      : {} ({})".format(p["name"], p["id"]))
        print("Driver     : {}".format(p["cls"]))
        print("Resolution : {}x{}  (native {}x{}, rotation {})".format(
            self.width(), self.height(), p["width"], p["height"], p["rotation"]))
        print("SPI clock  : {} Hz  (SPI{})".format(p["baudrate"], w["spi_id"]))
        print("Backlight  : PWM, active {}".format(
            "LOW" if p["bl_active_low"] else "HIGH"))
        if self.vcom() is not None:
            print("VCOM       : 0x{:02X} ({:.3f} V)".format(self.vcom(), self.vcom_volts()))
        print("Board      : {}{}".format(
            self.board, "  (custom wiring)" if self.custom_wiring else ""))
        print("Pins       : CS={} RST={} DC={} MOSI={} SCLK={} BL={}".format(
            w["cs"], w["rst"], w["dc"], w["mosi"], w["sclk"], w["backlight"]))
        # A customer whose screen misbehaves pastes this whole block into an AI
        # assistant. Carrying the URL means the assistant is handed the real API
        # along with the symptom, instead of guessing from some other library.
        print("AI reference: https://raw.githubusercontent.com/"
              "Lonely-Binary/LonelyBinaryDisplay/main/llms.txt")
        print("-------------------------------")

    def self_test(self):
        """Solid colours, a backlight sweep (dimmable panels) and a colour-bar
        page - the 'does my wiring work' check."""
        t = self.tft
        w, h = self.width(), self.height()

        for color, name in ((RED, "RED"), (GREEN, "GREEN"), (BLUE, "BLUE")):
            t.fill(color)
            t.text(name, 4, h // 2 - 8, WHITE, bg=color, scale=2)
            time.sleep_ms(700)

        if self._pwm is not None:
            t.fill(WHITE)
            t.text("Backlight sweep", 4, 4, BLACK, bg=WHITE)
            for v in range(255, 29, -5):
                self.backlight(v)
                time.sleep_ms(8)
            for v in range(30, 256, 5):
                self.backlight(v)
                time.sleep_ms(8)

        t.fill(BLACK)
        bars = (RED, GREEN, BLUE, YELLOW, MAGENTA, CYAN, WHITE, 0x8410)

        # The text goes in rows from the top, and the bars start below it.
        # Where three rows would take over half the height (the 76 px tall 2.25
        # inch), the name and the size share one.
        def bottom(rows):
            return 4 + sum(8 * scale + 2 for _, scale in rows)

        name, size = self.panel["name"], "{}x{}".format(w, h)
        title = ("LonelyBinary", 2 if w >= 200 else 1)
        rows = [title, (name, 1), (size, 1)]
        if bottom(rows) > h // 2:
            rows = [title, (name + "  " + size, 1)]

        top = max(h // 3, bottom(rows))
        bar_h = (h - top) // 8
        for i, c in enumerate(bars):
            t.fill_rect(0, top + i * bar_h, w, bar_h, c)

        y = 4
        for text, scale in rows:
            t.text(text, 4, y, WHITE, scale=scale)
            y += 8 * scale + 2
