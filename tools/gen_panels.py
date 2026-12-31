#!/usr/bin/env python3
"""
Generate the C++ and MicroPython panel tables from panels.yaml.

    python3 tools/gen_panels.py           # write the generated files
    python3 tools/gen_panels.py --check   # fail if they are stale (CI)

panels.yaml is the single source of truth. The two generated files must never
be hand-edited — this script overwrites them.

llms.txt (the file customers paste into an AI assistant) is a third consumer.
Only its panel table is generated, spliced between two markers; the prose
around them is hand-written. It is generated for the same reason the bindings
are: llms.txt is the only document most customers will ever put in front of an
AI, so a panel table that quietly goes stale there is worse than one that goes
stale in a header — the compiler never sees it.
"""
import argparse
import pathlib
import re
import sys

try:
    import yaml
except ImportError:
    sys.exit("PyYAML is required:  pip install pyyaml")

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "panels.yaml"
OUT_H = ROOT / "src" / "LB_Panels.h"
OUT_WIRING = ROOT / "src" / "LB_Wiring.h"
OUT_PY = ROOT / "micropython" / "lb_panels.py"
OUT_LLMS = ROOT / "llms.txt"

# The MicroPython driver modules, scanned for the classes they actually define
# so llms.txt can never claim MicroPython support that does not exist.
MP_MODULES = [ROOT / "micropython" / "st77xx.py", ROOT / "micropython" / "nv3007.py"]

BANNER = "GENERATED FROM panels.yaml BY tools/gen_panels.py — DO NOT EDIT"

LLMS_BEGIN = "<!-- BEGIN GENERATED PANEL TABLE — panels.yaml via tools/gen_panels.py -->"
LLMS_END = "<!-- END GENERATED PANEL TABLE -->"

DRIVERS = ["ST7735", "ST7789", "ST7796", "NV3007", "ILI9341", "ILI9488", "RGB", "ILI9327", "ILI9486", "ST7305", "ILI9342", "GC9A01", "GC9306", "GC9307", "NV3041A"]  # append only: values are baked into sketches
INIT_OPS = {None: "LB_INIT_NONE", "nv3007_279": "LB_INIT_NV3007_279", "st7305_213": "LB_INIT_ST7305_213",
            "st7305_290": "LB_INIT_ST7305_290", "st7305_420": "LB_INIT_ST7305_420"}  # append only
BUSES = {"spi": "LB_BUS_SPI", "par8": "LB_BUS_PAR8", "rgb": "LB_BUS_RGB"}
TOUCH = ["NONE", "GT911", "XPT2046", "IT7259", "CST816", "NS2009"]  # append only, like DRIVERS
TOUCH_KIND = {"GT911": "capacitive", "XPT2046": "resistive", "IT7259": "capacitive", "CST816": "capacitive", "NS2009": "resistive"}


def bus_of(panel) -> str:
    return panel.get("bus", "spi")


def touch_of(panel) -> dict:
    return panel.get("touch") or {}


VCOM_DRIVERS = ("ST7789", "ST7796")   # the controllers LB_TFT::setVcom() knows


def vcom_of(panel):
    """The panel's `vcom:` (0x00-0x3F), or None to keep the init table's."""
    v = panel.get("vcom")
    if v is None:
        return None
    if panel["driver"] not in VCOM_DRIVERS:
        sys.exit(f"{panel['id']}: vcom is only supported on {', '.join(VCOM_DRIVERS)}")
    if not 0 <= v <= 0x3F:
        sys.exit(f"{panel['id']}: vcom 0x{v:02X} is outside 0x00-0x3F")
    return v


def const_name(panel) -> str:
    """tft_24 -> LB_TFT_24. An explicit `const:` wins, so an id can stay precise
    for device_info while the name a sketch uses stays short."""
    return panel.get("const") or ("LB_" + panel["id"].upper())


def mp_name(panel) -> str:
    """LB_TFT_24 -> TFT_24. MicroPython drops the prefix; C has no namespaces
    and Python does."""
    return const_name(panel)[3:]


def mp_cls(panel) -> str:
    """The MicroPython driver class a panel asks for. The two NV3007 panels are
    the same silicon with different init tables, so they are separate classes
    there rather than a runtime flag."""
    if panel["driver"] == "NV3007":
        return "NV3007_279" if panel.get("init_ops") == "nv3007_279" else "NV3007_168"
    return panel["driver"]


def mp_classes() -> set:
    """The classes the MicroPython drivers really define. Read from the source
    rather than listed here, so a panel whose driver was only ever written for
    Arduino is reported as unsupported instead of silently promised."""
    found = set()
    for path in MP_MODULES:
        found |= set(re.findall(r"^class (\w+)", path.read_text(), re.M))
    return found


def cbool(v) -> str:
    return "true" if v else "false"


# ── C++ ──────────────────────────────────────────────────────────────────────

def gen_header(doc) -> str:
    panels = doc["panels"]
    L = [
        f"// {BANNER}",
        "#pragma once",
        "",
        "#include <stdint.h>",
        "",
        "enum LB_Driver : uint8_t {",
    ]
    L += [f"  LB_DRV_{d}," for d in DRIVERS]
    L += [
        "};",
        "",
        "// Panels whose controller needs a vendor init table that differs from the",
        "// driver's built-in default (same silicon, different voltage/gamma).",
        "enum LB_InitOps : uint8_t { LB_INIT_NONE, LB_INIT_NV3007_279, LB_INIT_ST7305_213, LB_INIT_ST7305_290, LB_INIT_ST7305_420 };",
        "",
        "// Which wiring set the panel uses: LB_WIRING (SPI) or LB_WIRING_PAR8.",
        "enum LB_Bus : uint8_t { LB_BUS_SPI, LB_BUS_PAR8, LB_BUS_RGB };",
        "",
        "// One resolution of an RGB board: the size and the timing that produces it.",
        "// clkSrc: 0 = the LCD peripheral's default clock, 1 = PLL160M, 2 = PLL240M",
        "// (an integer divide of one of these has no cycle-to-cycle jitter).",
        "struct LB_RgbMode {",
        "  uint16_t width, height;",
        "  uint32_t pclkHz;",
        "  uint16_t hsPulse, hsBack, hsFront, vsPulse, vsBack, vsFront;",
        "  bool     syncIdleHigh;   // negative sync pulses",
        "  uint8_t  clkSrc;",
        "};",
        "",
        "// Transmitter chips an RGB board may carry, set up over I2C by begin().",
        "enum LB_HdmiTx : uint8_t { LB_HDMI_TX_NONE, LB_HDMI_TX_SII9022 };",
        "",
        "// A board whose display is 16-bit parallel RGB: timings and every pin,",
        "// fixed by the PCB. Data pins in LCD_CAM order: B0-B4, G0-G5, R0-R4.",
        "struct LB_RgbBoard {",
        "  uint32_t pclkHz;",
        "  uint16_t hsPulse, hsBack, hsFront, vsPulse, vsBack, vsFront;",
        "  bool     pclkActiveNeg;",
        "  int8_t   de, vsync, hsync, pclk, backlight;",
        "  int8_t   data[16];",
        "  int8_t   touchSda, touchScl, touchInt, touchRst;      // I2C touch",
        "  int8_t   touchSck, touchMiso, touchMosi, touchCs;     // SPI touch",
        "  // Appended, so older initialisers still compile (as false, false).",
        "  bool     syncIdleHigh;   // sync pulses are active LOW (idle high); false = idle low, as a DE-mode panel is run",
        "  bool     directScan;     // scanned straight out of ONE PSRAM frame buffer: no bounce buffers, no second buffer",
        "  // Appended in 0.2.0 (older initialisers get the defaults: one resolution, no transmitter).",
        "  uint8_t  clkSrc;                  // as LB_RgbMode::clkSrc, for the default timing above",
        "  const LB_RgbMode *modes;          // every resolution setResolution() accepts, the default first; nullptr = only the default",
        "  uint8_t  modeCount;",
        "  LB_HdmiTx hdmiTx;                 // a transmitter to set up over I2C, or LB_HDMI_TX_NONE",
        "  int8_t   i2cSda, i2cScl;          // its I2C pins",
        "  uint8_t  i2cAddr;                 // its 7-bit address",
        "  int8_t   i2sBclk, i2sWs, i2sDout; // the board's I2S audio input (HDMI sound), -1 = none",
        "  // How the scan-out is refilled, see LB_RgbScan. Not in the table: 0 = the CPU does it, and the driver picks the lines.",
        "  uint8_t  dmaCopies, bounceLines;",
        "  // Appended in 0.4.0: 1 = the picture is kept as 8-bit colour numbers and a 256-colour palette, see LB_RgbScan::palette.",
        "  uint8_t  palette;",
        "};",
        "",
        "// A loose 8-bit parallel module: its own pins, -1 = tied off on the module.",
        "struct LB_Par8Board {",
        "  int8_t data[8];   // D0..D7",
        "  int8_t wr, dc, rd, cs, rst, backlight;",
        "  int8_t touchSda, touchScl, touchInt, touchRst;   // I2C touch on the module; -1 = not wired",
        "};",
        "",
        "// A loose SPI module: its own pins. The SPI host is not here, it follows the MCU.",
        "struct LB_SpiBoard {",
        "  int8_t cs, rst, dc, mosi, miso, sclk, backlight;",
        "  int8_t touchCs, touchIrq;   // resistive touch sharing the bus; -1 = none",
        "};",
        "",
        "enum LB_TouchCtl : uint8_t {",
    ] + [f"  LB_TOUCH_{t}," for t in TOUCH] + [
        "};",
        "",
        "struct LB_PanelDef {",
        "  const char      *id;",
        "  const char      *name;",
        "  LB_Driver        driver;",
        "  uint16_t         width;       // native size at `rotation`",
        "  uint16_t         height;",
        "  uint8_t          rotation;    // the orientation the panel ships in",
        "  bool             bgr;",
        "  bool             invert;",
        "  bool             flipX;",
        "  bool             flipY;",
        "  int16_t          colOff1;     // applied at rotation 0 / 2",
        "  int16_t          rowOff1;",
        "  int16_t          colOff2;     // applied at rotation 1 / 3",
        "  int16_t          rowOff2;",
        "  int32_t          spiHz;",
        "  bool             blActiveLow; // LOW turns the backlight ON",
        "  LB_InitOps       initOps;",
        "  // Appended, so older aggregate initialisers still compile (as SPI, no touch).",
        "  LB_Bus           bus;",
        "  LB_TouchCtl      touch;",
        "  bool             touchSwapXY; // touch axes relative to display rotation 0",
        "  bool             touchFlipX;",
        "  bool             touchFlipY;",
        "  const LB_RgbBoard *rgb;       // LB_BUS_RGB only, else nullptr",
        "  int16_t          touchRaw[4]; // resistive: raw x at left, right; y at top, bottom",
        "  const LB_Par8Board *par8;     // LB_BUS_PAR8 with its own pins, else nullptr",
        "  const LB_SpiBoard  *spi;      // LB_BUS_SPI with its own pins, else nullptr",
        "  // VCOM, written after the init table (ST7796 VCMPCTL / ST7789 VCOMS).",
        "  // vcomSet false = keep the init table's value; an older initialiser gets that.",
        "  bool             vcomSet;",
        "  uint8_t          vcom;",
        "};",
        "",
    ]
    CLK = {None: 0, "default": 0, "pll160": 1, "pll240": 2}
    for p in panels:
        if bus_of(p) != "rgb":
            continue
        r = p["rgb"]
        modes = [dict(width=p["width"], height=p["height"], pclk_hz=r["pclk_hz"], hsync=r["hsync"], vsync=r["vsync"],
                      sync_idle_high=r.get("sync_idle_high"), clk_src=r.get("clk_src"))] + list(r.get("modes", []))
        if len(modes) < 2:
            continue
        L.append(f"static const LB_RgbMode LB_MODES_{p['id'].upper()}[] = {{")
        for m in modes:
            total_h = m["width"] + m["hsync"]["pulse"] + m["hsync"]["back"] + m["hsync"]["front"]
            total_v = m["height"] + m["vsync"]["pulse"] + m["vsync"]["back"] + m["vsync"]["front"]
            L.append(
                f"  {{ {m['width']}, {m['height']}, {m['pclk_hz']}, "
                f"{m['hsync']['pulse']}, {m['hsync']['back']}, {m['hsync']['front']}, "
                f"{m['vsync']['pulse']}, {m['vsync']['back']}, {m['vsync']['front']}, "
                f"{cbool(m.get('sync_idle_high'))}, {CLK[m.get('clk_src')]} }},"
                f"   // {m['width']}x{m['height']} @ {m['pclk_hz'] / total_h / total_v:.1f} Hz"
            )
        L.append("};")
    for p in panels:
        if bus_of(p) != "rgb":
            continue
        r, pins, t = p["rgb"], p["rgb"]["pins"], touch_of(p).get("pins", {})
        data = pins["b"] + pins["g"] + pins["r"]
        tp = lambda k: t.get(k, -1)
        nmodes = 1 + len(r.get("modes", []))
        i2c, i2s = r.get("i2c", {}), r.get("i2s", {})
        L.append(
            f"static const LB_RgbBoard LB_RGB_{p['id'].upper()} = {{ {r['pclk_hz']}, "
            f"{r['hsync']['pulse']}, {r['hsync']['back']}, {r['hsync']['front']}, "
            f"{r['vsync']['pulse']}, {r['vsync']['back']}, {r['vsync']['front']}, "
            f"{cbool(r.get('pclk_active_neg'))}, {pins['de']}, {pins['vsync']}, {pins['hsync']}, "
            f"{pins['pclk']}, {pins['backlight']}, {{{', '.join(map(str, data))}}}, "
            f"{tp('sda')}, {tp('scl')}, {tp('int')}, {tp('rst')}, "
            f"{tp('sck')}, {tp('miso')}, {tp('mosi')}, {tp('cs')}, "
            f"{cbool(r.get('sync_idle_high'))}, {cbool(r.get('direct_scan'))}, "
            f"{CLK[r.get('clk_src')]}, {f'LB_MODES_{p[chr(105)+chr(100)].upper()}' if nmodes > 1 else 'nullptr'}, {nmodes}, "
            f"{ {None: 'LB_HDMI_TX_NONE', 'sii9022': 'LB_HDMI_TX_SII9022'}[r.get('hdmi_tx')] }, "
            f"{i2c.get('sda', -1)}, {i2c.get('scl', -1)}, 0x{i2c.get('addr', 0):02X}, "
            f"{i2s.get('bclk', -1)}, {i2s.get('ws', -1)}, {i2s.get('dout', -1)} }};"
        )
    for p in panels:
        if "spi" not in p:
            continue
        b = p["spi"]
        L.append(
            f"static const LB_SpiBoard LB_SPI_{p['id'].upper()} = {{ {b['cs']}, {b['rst']}, "
            f"{b['dc']}, {b['mosi']}, {b['miso']}, {b['sclk']}, {b['backlight']}, "
            f"{b.get('touch_cs', -1)}, {b.get('touch_irq', -1)} }};"
        )
    for p in panels:
        if "par8" not in p:
            continue
        b = p["par8"]
        L.append(
            f"static const LB_Par8Board LB_PAR8_{p['id'].upper()} = {{ "
            f"{{{', '.join(map(str, b['data']))}}}, {b['wr']}, {b['dc']}, "
            f"{b.get('rd', -1)}, {b.get('cs', -1)}, {b['rst']}, {b['backlight']}, "
            f"{b.get('touch_sda', -1)}, {b.get('touch_scl', -1)}, {b.get('touch_int', -1)}, {b.get('touch_rst', -1)} }};"
        )
    L += [
        "",
        f"static const LB_PanelDef LB_PANELS[] = {{",
    ]
    for p in panels:
        off = p["offsets"]
        L.append(
            "  {{ \"{id}\", \"{name}\", LB_DRV_{drv}, {w}, {h}, {rot}, "
            "{bgr}, {inv}, {fx}, {fy}, "
            "{o0}, {o1}, {o2}, {o3}, {hz}, "
            "{bla}, {ops}, {bus}, LB_TOUCH_{tc}, {tsw}, {tfx}, {tfy}, {rgb}, {{{raw}}}, {par8}, {spi}, "
            "{vset}, {vcom} }},".format(
                id=p["id"], name=p["name"], drv=p["driver"],
                w=p["width"], h=p["height"], rot=p["rotation"],
                bgr=cbool(p.get("bgr")),
                inv=cbool(p.get("invert")), fx=cbool(p.get("flip_x")),
                fy=cbool(p.get("flip_y")),
                o0=off[0], o1=off[1], o2=off[2], o3=off[3],
                hz=p.get("spi_hz", 0),
                bla=cbool(p["backlight_active_low"]),
                ops=INIT_OPS[p.get("init_ops")],
                bus=BUSES[bus_of(p)],
                tc=touch_of(p).get("controller", "NONE"),
                tsw=cbool(touch_of(p).get("swap_xy")),
                tfx=cbool(touch_of(p).get("flip_x")),
                tfy=cbool(touch_of(p).get("flip_y")),
                rgb=f"&LB_RGB_{p['id'].upper()}" if bus_of(p) == "rgb" else "nullptr",
                raw=", ".join(map(str, touch_of(p).get("raw", [0, 0, 0, 0]))),
                par8=f"&LB_PAR8_{p['id'].upper()}" if "par8" in p else "nullptr",
                spi=f"&LB_SPI_{p['id'].upper()}" if "spi" in p else "nullptr",
                vset=cbool(vcom_of(p) is not None),
                vcom=f"0x{vcom_of(p) or 0:02X}",
            )
        )
    L += ["};", "", f"#define LB_PANEL_COUNT {len(panels)}", ""]
    width = max(len(const_name(p)) for p in panels)

    L.append("// Pass one of these to LB_Display. Changing this constant is the only")
    L.append("// edit needed to swap panels — everything else is inherited.")
    L.append("")
    L.append("// ── Lonely Binary panels ─────────────────────────────────────")
    for i, p in enumerate(panels):
        if not p.get("product", True):
            continue
        L.append(
            f"#define {const_name(p):<{width}} (&LB_PANELS[{i}])"
            f"   // {p['name']} {p['width']}x{p['height']} {p['driver']}"
        )

    others = [(i, p) for i, p in enumerate(panels) if not p.get("product", True)]
    if others:
        L.append("")
        L.append("// ── Panels we do not sell, but can drive ─────────────────────")
        L.append("// Named by controller, not by size, so they cannot be confused with")
        L.append("// the products above. If you bought a display from us it is up there.")
        for i, p in others:
            L.append(
                f"#define {const_name(p):<{width}} (&LB_PANELS[{i}])"
                f"   // {p['driver']} {p['width']}x{p['height']}"
            )
    L.append("")
    return "\n".join(L)


def gen_wiring(doc) -> str:
    w = doc["wiring"]
    s3, c = w["esp32s3"], w["esp32"]
    L = [
        f"// {BANNER}",
        "#pragma once",
        "",
        "#include <stdint.h>",
        "",
        "// Every panel in the range shares one 15-pin FPC and one breakout, so the",
        "// pins depend on the MCU only — never on the panel. Written once here",
        "// instead of once per example sketch.",
        "",
        "struct LB_Wiring {",
        "  int8_t  cs, rst, dc, mosi, sclk, backlight, miso;",
        "  uint8_t spiHost;",
        "  bool    psram;",
        "  int8_t  touchSda, touchScl, touchInt, touchRst;   // I2C touch on an SPI panel; -1 = not wired",
        "};",
        "",
        "#if defined(CONFIG_IDF_TARGET_ESP32S3)",
        f"  #define LB_WIRING_NAME \"ESP32-S3\"",
        "  static const LB_Wiring LB_WIRING = {"
        f" {s3['cs']}, {s3['rst']}, {s3['dc']}, {s3['mosi']}, {s3['sclk']},"
        f" {s3['backlight']}, {s3['miso']}, {s3['spi_host']}, {cbool(s3['psram'])},"
        f" {s3['touch_sda']}, {s3['touch_scl']}, {s3['touch_int']}, {s3['touch_rst']} }};",
        "#else",
        f"  #define LB_WIRING_NAME \"ESP32\"",
        "  // GPIO 41/42 do not exist on a classic ESP32 and 6-11 are the flash bus,",
        "  // so the S3 pins above cannot be reused. These are the standard VSPI pins.",
        "  static const LB_Wiring LB_WIRING = {"
        f" {c['cs']}, {c['rst']}, {c['dc']}, {c['mosi']}, {c['sclk']},"
        f" {c['backlight']}, {c['miso']}, {c['spi_host']}, {cbool(c['psram'])},"
        f" {c['touch_sda']}, {c['touch_scl']}, {c['touch_int']}, {c['touch_rst']} }};",
        "#endif",
        "",
    ]
    L += par8_wiring(doc)
    return "\n".join(L)


def par8_wiring(doc):
    w = doc["wiring_par8"]

    def init(d):
        return ("{ {" + ", ".join(str(x) for x in d["data"]) + "}, "
                f"{d['wr']}, {d['dc']}, {d['rst']}, {d['backlight']}, "
                f"{d['touch_sda']}, {d['touch_scl']}, {d['touch_int']}, {d['touch_rst']}, "
                f"{d.get('cs', -1)}, {d.get('rd', -1)} }}")

    return [
        "// The square series is 8-bit parallel with I2C touch, on a breakout of its",
        "// own. Picked by the panel's `bus`, so a sketch never chooses between these.",
        "// CS is tied low and RD high on that board.",
        "struct LB_WiringPar8 {",
        "  int8_t data[8];   // D0..D7",
        "  int8_t wr, dc, rst, backlight;",
        "  int8_t touchSda, touchScl, touchInt, touchRst;",
        "  int8_t cs, rd;    // -1 = tied off on the board",
        "};",
        "",
        "#if defined(CONFIG_IDF_TARGET_ESP32S3)",
        f"  static const LB_WiringPar8 LB_WIRING_PAR8 = {init(w['esp32s3'])};",
        "#else",
        f"  static const LB_WiringPar8 LB_WIRING_PAR8 = {init(w['esp32'])};",
        "#endif",
        "",
    ]


# ── MicroPython ──────────────────────────────────────────────────────────────

def gen_python(doc) -> str:
    panels, w = doc["panels"], doc["wiring"]
    L = [
        f'"""{BANNER}"""',
        "",
        "# Wiring is per-MCU, not per-panel — the whole range shares one breakout.",
        "WIRING = {",
    ]
    for key in ("esp32s3", "esp32"):
        d = w[key]
        L.append(
            f'    "{key}": {{"cs": {d["cs"]}, "rst": {d["rst"]}, "dc": {d["dc"]}, '
            f'"mosi": {d["mosi"]}, "sclk": {d["sclk"]}, '
            f'"backlight": {d["backlight"]}, "spi_id": {d["mp_spi_id"]}, '
            f'"psram": {bool(d["psram"])}}},'
        )
    L += ["}", "", "# offsets is (col1, row1, col2, row2); the driver picks per rotation. xstart /",
          "# ystart repeat col2 / row1. Changed on a copy, they replace the offsets in",
          "# every rotation.", ""]

    # Parallel panels have no MicroPython driver yet, so they are left out
    # rather than listed and then failing inside lb_display.
    panels = [p for p in panels if bus_of(p) == "spi" and "spi" not in p]
    names = []
    for p in panels:
        off = p["offsets"]
        name = mp_name(p)
        names.append(name)
        cls = mp_cls(p)
        # The Arduino driver scans a ST7735 from the far corner at rotation 0
        # (MADCTL MX | MY); st77xx.py does so only with both flips set. Without
        # them its picture is turned 180 degrees, so the pairs trade places.
        if cls == "ST7735" and not (p.get("flip_x") and p.get("flip_y")):
            off = off[2:] + off[:2]
        L += [
            f"{name} = {{",
            f'    "id": "{p["id"]}",',
            f'    "name": "{p["name"]}",',
            f'    "cls": "{cls}",',
            f'    "width": {p["width"]},',
            f'    "height": {p["height"]},',
            f'    "rotation": {p["rotation"]},',
            f'    "offsets": ({", ".join(map(str, off))}),',
            f'    "xstart": {off[2]},',
            f'    "ystart": {off[1]},',
            f'    "bgr": {bool(p.get("bgr"))},',
            f'    "invert": {bool(p.get("invert"))},',
            f'    "flip_x": {bool(p.get("flip_x"))},',
            f'    "flip_y": {bool(p.get("flip_y"))},',
            f'    "baudrate": {p["spi_hz"]},',
            f'    "bl_active_low": {bool(p["backlight_active_low"])},',
            f'    "vcom": {"None" if vcom_of(p) is None else f"0x{vcom_of(p):02X}"},',
            "}",
            "",
        ]
    L.append("# Panels Lonely Binary sells.")
    L.append("PRODUCTS = {")
    L += [f'    "{p["id"]}": {n},' for p, n in zip(panels, names)
          if p.get("product", True)]
    L += ["}", "", "# Everything the library can drive, products included.", "PANELS = {"]
    L += [f'    "{p["id"]}": {n},' for p, n in zip(panels, names)]
    L += ["}", ""]
    return "\n".join(L)


# ── llms.txt (the AI-facing panel table) ─────────────────────────────────────

def mhz(hz: int) -> str:
    return f"{hz / 1_000_000:g} MHz"


def screen_size(panel) -> str:
    """What the sketch actually gets. A panel that ships at rotation 1 reports
    its axes swapped, so quoting the native size here would have an AI laying
    out a 170-pixel-wide UI on a 320-pixel-wide screen."""
    w, h = panel["width"], panel["height"]
    return f"{h} x {w}" if panel["rotation"] % 2 else f"{w} x {h}"


def gen_llms_panels(doc) -> str:
    panels = doc["panels"]
    have = mp_classes()

    def row(p, label):
        cls = mp_cls(p)
        mp = f"`{mp_name(p)}`" if cls in have and bus_of(p) == "spi" else "not supported"
        bus = {"spi": f"SPI {mhz(p.get('spi_hz', 0))}", "par8": "8-bit parallel",
               "rgb": "16-bit RGB (S3 only)"}[bus_of(p)]
        t = touch_of(p).get("controller")
        touch = f"{t} ({TOUCH_KIND[t]})" if t else "—"
        return (
            f"| {label} | `{const_name(p)}` | {mp} | {screen_size(p)} | "
            f"{p['driver']} | {bus} | {touch} | "
            f"{'active low' if p['backlight_active_low'] else 'active high'} |"
        )

    head = [
        "| Panel | Arduino constant | MicroPython name | Screen size | Driver IC | Bus | Touch | Backlight |",
        "|---|---|---|---|---|---|---|---|",
    ]

    products = [p for p in panels if p.get("product", True)]
    others = [p for p in panels if not p.get("product", True)]

    L = [
        "### Panels Lonely Binary sells",
        "",
        "Pick by the size printed on the display. That is the whole decision, and",
        "there is never more than one entry for a size. Everything else in this",
        "table follows from the constant — do not pass any of it to the library by",
        "hand.",
        "",
    ] + head + [row(p, p["name"]) for p in products]

    rotated = [p for p in panels if p["rotation"] % 2]
    if rotated:
        L += [
            "",
            "**Screen size is the size after the panel's default rotation**, which is",
            "what `width()` / `height()` return and what you should lay a UI out",
            "against. These ship rotated (landscape), so their size here is the",
            "transpose of the raw glass:",
            "",
        ]
        L += [
            f"- `{const_name(p)}` — glass is {p['width']} x {p['height']}, "
            f"ships at rotation {p['rotation']}, so you get {screen_size(p)}"
            for p in rotated
        ]

    if others:
        L += [
            "",
            "### Panels the library can drive but Lonely Binary does not sell",
            "",
            "**If the customer bought a display from Lonely Binary, it is in the table",
            "above and this one is irrelevant.** These are named by controller and",
            "resolution rather than by size, precisely so they cannot be mistaken for a",
            "product. Values are measured on one sample; another sample of the same",
            "controller may well need `setColorOrder()` / `setInverted()` /",
            "`setBacklightActiveLow()`.",
            "",
        ] + head + [row(p, p["driver"]) for p in others]

    return "\n".join(L)


def gen_llms(doc, current: str) -> str:
    """Splice the panel table into the hand-written llms.txt."""
    start, end = current.find(LLMS_BEGIN), current.find(LLMS_END)
    if start < 0 or end < 0:
        sys.exit(f"{OUT_LLMS.name} is missing the generated-panel-table markers")
    return (current[:start + len(LLMS_BEGIN)]
            + "\n\n" + gen_llms_panels(doc) + "\n\n"
            + current[end:])


# ── Driver ───────────────────────────────────────────────────────────────────

def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true",
                    help="exit 1 if any generated file is out of date")
    args = ap.parse_args()

    doc = yaml.safe_load(SRC.read_text())
    if not OUT_LLMS.exists():
        sys.exit(f"{OUT_LLMS.name} is missing — it is hand-written, not generated")
    outputs = {
        OUT_H: gen_header(doc),
        OUT_WIRING: gen_wiring(doc),
        OUT_PY: gen_python(doc),
        OUT_LLMS: gen_llms(doc, OUT_LLMS.read_text()),
    }

    stale = []
    for path, text in outputs.items():
        current = path.read_text() if path.exists() else None
        if current == text:
            continue
        if args.check:
            stale.append(path.relative_to(ROOT))
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text)
            print(f"wrote {path.relative_to(ROOT)}")

    if stale:
        print("Generated files are stale — run: python3 tools/gen_panels.py")
        for p in stale:
            print(f"  {p}")
        return 1
    if args.check:
        print(f"panel tables up to date ({len(doc['panels'])} panels)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
