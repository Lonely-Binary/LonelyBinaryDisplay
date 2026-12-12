[← Back to the start page](../README.md)

# Troubleshooting

**Blank screen?** Run the `SelfTest` example and read the Serial Monitor at 115200. Then
follow the steps for your kit ([TFT Kit](https://learn.lonelybinary.com/manuals/lcd/when-nothing-appears) · [Narrow TFT Kit](https://learn.lonelybinary.com/manuals/narrow-lcd/when-it-does-not-work)). On VGA, HDMI and RGB boards, check
first that **Tools ▸ PSRAM ▸ OPI PSRAM** is set.

## When the colours come out wrong

The panel table already carries the right colour order and inversion for every
screen we sell, so you should never need this. You will need it for a bare
panel bought elsewhere, or if a new batch of glass is wired differently from
the one we characterised.

**Diagnose it first.** Fill the screen with pure red, then green, then blue,
and leave a black bar somewhere. Then read the symptom off this table:

| What you see | What is wrong | Fix |
|---|---|---|
| Red shows **blue**, blue shows **red**, black is still black | Colour order | `setColorOrder()` |
| Everything looks like a photo negative — black comes out white | Inversion | `setInverted()` |
| Red → **yellow**, green → **magenta**, blue → **cyan** | **Both** | both calls |

That third row is the confusing one, so it is worth knowing on sight: it is not
some exotic third failure, it is simply inversion *and* a channel swap stacked
on top of each other. Invert red and you get cyan; swap cyan's channels and you
get yellow.

```cpp
LB_Display display(LB_TFT_18);

void setup() {
  display.begin();

  display.setColorOrder(LB_Display::COLOR_BGR);
  display.setInverted(true);
}
```

Both are single register writes, so they work at any time — before `begin()`
(the panel then comes up that way) or after it, on every controller — and a
test sketch can sweep them live.

A third knob belongs with these two, for the same reason: the backlight can be
wired either way round, and getting it wrong is easy to misread because the
whole brightness scale simply runs backwards — dark at 255, bright at 0.

```cpp
display.setBacklightActiveLow(false);
```

`printInfo()` reports both, and marks either as `(forced)` when you have
overridden the table:

```
Colour     : BGR (forced), inverted (forced)
```

Some boards power the panel through a load switch on a GPIO. Name it before
`begin()`, which turns it on and gives the panel time to wake:

```cpp
display.setPowerPin(48, true);   // GPIO48, LOW = on
```

If you find a wrong value for a panel **we sell**, please tell us rather than
working around it in your sketch — it belongs in `panels.yaml`, where both the
Arduino and MicroPython sides pick it up.

## When a still picture shimmers (VCOM)

If grey, skin-tone or mid-blue areas of a still picture seem to flicker, as if
the backlight were unsteady, while black, white and saturated colours look
fine, the panel's VCOM (common-electrode voltage) does not suit that glass.
It is one register on the ST7796 (3.5 inch) and ST7789 panels:

```cpp
display.begin();
display.setVcom(0x05);   // 0x00-0x3F
```

| Controller | Volts | Init table |
|---|---|---|
| ST7796 | 0.5 V + 0.025 V x value | 0x18 = 1.1 V |
| ST7789 | 0.1 V + 0.025 V x value | 0x19 = 0.725 V |

`LB_TFT_35` already ships with 0x05 (0.625 V), from `vcom:` in its
`panels.yaml` entry; every other panel keeps its controller's init value.
**File ▸ Examples ▸ Lonely Binary Display ▸ 01_Start_Here ▸ VcomTune** shows the patterns where
the shimmer is easiest to see (mid tones solid, in 1-pixel checks and stripes,
a grey ramp) and lets you step VCOM from the Serial Monitor (`+` / `-`, a
number to jump, `s` for the line to paste) or the BOOT button. Put the value it
finds in `setVcom()` after `begin()`, or in the panel's `vcom:` in
`panels.yaml`. `vcom()` / `vcomVolts()` read it back, and `printInfo()`
reports it.
