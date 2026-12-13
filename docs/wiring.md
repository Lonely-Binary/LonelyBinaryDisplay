[← Back to the start page](../README.md)

# Wiring

## Default wiring

For the TFT Kit (0.96 to 3.5 inch) and the Narrow TFT Kit (1.14 to 2.79 inch).

**Go by the name printed beside each hole. Do not count holes:** the order is not the same on
every display. The 1.9 inch has no BL hole: connect the other 7 and skip BL.
With jumper wires its backlight is always on. The 15-pin ribbon cable
does carry BL, so use the cable if you want to dim this size.

| Name on the display | ESP32-S3 | Classic ESP32 |
| --- | --- | --- |
| 3V3 / 3V / VDD | 3.3 V (**never 5 V**) | 3.3 V (**never 5 V**) |
| GND | GND | GND |
| CS | GPIO 10 | GPIO 15 |
| RST / RESET | GPIO 42 | GPIO 4 |
| DC | GPIO 2 | GPIO 2 |
| MOSI / SDA | GPIO 11 | GPIO 23 |
| SCL / SCK / SCLK | GPIO 12 | GPIO 18 |
| BL / LEDA | GPIO 41 | GPIO 32 |

The library picks the right column from the board you select in **Tools ▸ Board**.
With pictures: [TFT Kit](https://learn.lonelybinary.com/manuals/lcd/wiring-for-your-board) · [Narrow TFT Kit](https://learn.lonelybinary.com/manuals/narrow-lcd/wiring-for-your-board).

Other displays have their own pins: [VGA](vga.md#pins), [HDMI](hdmi.md#pins),
[touch](touch.md), [3.92 inch parallel](square-parallel.md), [RGB](rgb.md).

## Using your own wiring

The default GPIOs are the Lonely Binary breakout for the board you picked in
**Tools ▸ Board**. On your own PCB, or on a dev board where those pins are
taken, override them — **starting from the default**:

```cpp
LB_Display display(LB_TFT_24);

void setup() {
  LB_Wiring pins = LB_WIRING;   // the kit wiring for this board
  pins.cs   = 5;                // ...change only what differs
  pins.dc   = 16;
  pins.rst  = 17;
  pins.backlight = 4;           // or -1 if your board has no backlight pin

  display.setWiring(pins);      // must be before begin()
  display.begin();
}
```

Copy `LB_WIRING` rather than filling an `LB_Wiring` from scratch: the `spiHost`
field is a bus number whose meaning differs per chip — `VSPI` does not even
exist as a name on the ESP32-S3 — so starting from the default gives you a bus
that is already right for the MCU you are compiling for.

The **panel constant does not change.** Driver IC, resolution, offsets, colour
order and backlight polarity belong to the screen; only the GPIOs belong to
your board.

Long ribbon extensions or jumper wires sometimes will not take the panel's
rated clock — a scrambled or half-drawn image is the symptom:

```cpp
display.setSpiHz(20000000);     // before begin(); 0 restores the default
```

`printInfo()` prints the pins actually in use and marks them as custom, which
makes a wiring mistake obvious in the serial log.

Every example already does this: its top lists each GPIO it uses as a
`#define PIN_...` line, and `setup()` passes them to `setWiring()` before
`begin()`. To match your board, change those numbers - nothing else.
See also **File ▸ Examples ▸ Lonely Binary Display ▸ 01_Start_Here ▸ CustomPins**.
