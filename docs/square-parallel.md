[← Back to the start page](../README.md)

# The square series (8-bit parallel)

For the 3.92 inch square with capacitive touch, `LB_SQUARE_392_CTP`. The other square
displays use SPI and the [default wiring](wiring.md).

The square panels are driven over an 8-bit parallel bus rather than SPI, on a
breakout of their own, so their pins are a separate set — `LB_WIRING_PAR8`,
picked automatically by the panel constant. Override it the same way as the
SPI wiring:

```cpp
LB_WiringPar8 pins = LB_WIRING_PAR8;
pins.rst = -1;                // panel reset not wired on this board
display.setWiring(pins);
```

Default pins (proposed — the breakout is not final yet):

| | D0–D7 | WR | DC | RST | Backlight | Touch SDA / SCL / INT / RST |
|---|---|---|---|---|---|---|
| ESP32-S3 | 4, 5, 6, 7, 15, 16, 17, 18 | 8 | 9 | 42 | 41 | 1 / 2 / 40 / 39 |
| classic ESP32 | 5, 17, 16, 15, 13, 26, 14, 27 | 4 | 23 | 33 | 32 | 21 / 22 / 18 / 19 |

CS is tied low and RD high on the board. The data lines, WR and DC are all below
GPIO 32 on purpose: the bus sets a whole byte with one register write, and pins
above 31 would need a second.
