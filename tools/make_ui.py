#!/usr/bin/env python3
"""Paint 9-slice rock frames for the buttons and panels.

  python3 tools/make_ui.py

Each theme gets two sheets:

  art/ui/<theme>_btn.png     60x60, 6px corners, 48px edge
  art/ui/<theme>_panel.png   80x80, 8px corners, 64px edge

The center of a sheet is unused. The sketch fills the button with a flat
dark color and stamps only the border. Stones are chunky blocks with a lit
top-left edge and a shadowed bottom-right edge.
"""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT_PNG = ROOT / "art" / "ui"
OUT_H = ROOT / "climb-buddy" / "generated" / "ui_art.h"

THEMES = ("dusty", "kip", "craggy", "momo")

# Dark fills for the inside of a button or panel. The rock stays on the frame.
FILLS = {
    "dusty": (78, 38, 26),
    "kip": (42, 48, 56),
    "craggy": (38, 50, 44),
    "momo": (70, 54, 42),
}


def rgb565(r, g, b):
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def clamp(v):
    return 0 if v < 0 else 255 if v > 255 else int(v)


def shade(color, delta):
    return tuple(clamp(c + delta) for c in color)


# A few stone colors per theme. Neighbors use different ones so the blocks separate.
STONES = {
    "dusty": [(206, 112, 52), (168, 78, 36), (224, 142, 74), (140, 60, 30)],
    "kip": [(186, 184, 178), (132, 132, 128), (96, 98, 102), (72, 74, 78)],
    "craggy": [(158, 160, 154), (112, 116, 110), (78, 84, 80), (64, 70, 66)],
    "momo": [(224, 206, 168), (186, 164, 126), (154, 132, 98), (124, 104, 76)],
}
MORTAR = {
    "dusty": (54, 24, 14),
    "kip": (28, 30, 34),
    "craggy": (26, 34, 28),
    "momo": (78, 60, 42),
}
MOSS = ((36, 86, 32), (64, 132, 48), (104, 168, 64))
DRIP = (98, 76, 52)


def sheet_size(corner, edge):
    return corner + edge + corner


def in_frame(x, y, size, thick):
    return x < thick or y < thick or x >= size - thick or y >= size - thick


def paint(theme, corner, edge):
    """A carved stone frame. Cracks are few and uneven. The bevel is the
    outside of the whole frame, not a highlight on every little block."""
    size = sheet_size(corner, edge)
    thick = corner
    mortar = MORTAR[theme]
    stones = STONES[theme]
    pix = [[(0, 0, 0) for _ in range(size)] for _ in range(size)]

    def put(x, y, color):
        if 0 <= x < size and 0 <= y < size and in_frame(x, y, size, thick):
            pix[y][x] = color

    def fill(x0, y0, w, h, color):
        for y in range(y0, y0 + h):
            for x in range(x0, x0 + w):
                put(x, y, color)

    for y in range(size):
        for x in range(size):
            if in_frame(x, y, size, thick):
                pix[y][x] = stones[1]

    if theme == "dusty":
        # Bedding planes. Two-pixel bands, broken by a couple of cracks.
        band = [stones[2], stones[2], stones[0], stones[0], stones[3], stones[3], stones[1], stones[1]]
        for y in range(size):
            for x in range(size):
                if in_frame(x, y, size, thick):
                    pix[y][x] = band[y % len(band)]
        for x in (22, 47, 71):
            for y in range(size):
                if in_frame(x, y, size, thick) and thick <= x < size - thick:
                    # Crack skips the outer pixel so the rim stays intact.
                    if y not in (0, size - 1):
                        pix[y][x] = mortar
        for y in (size // 2,):
            for x in range(thick, size - thick):
                if in_frame(x, y, size, thick) and x % 17 > 9:
                    pix[y][x] = mortar

    elif theme == "kip":
        # Big grey chunks with a few grains. Cracks do not line up.
        chunks = [
            (0, 0, 18, thick, 0),
            (20, 0, 14, thick - 1, 2),
            (36, 1, 22, thick - 1, 3),
            (0, size - thick, 16, thick, 2),
            (18, size - thick + 1, 20, thick - 1, 0),
            (40, size - thick, 24, thick, 3),
            (0, thick, thick, 20, 0),
            (1, thick + 24, thick - 1, 16, 2),
            (size - thick, thick + 4, thick, 18, 3),
            (size - thick, thick + 28, thick, 22, 0),
        ]
        for x, y, w, h, which in chunks:
            fill(x, y, w, h, stones[which])
        for gx, gy, delta in ((6, 2, 55), (28, 3, -50), (44, 1, 40),
                              (10, size - 4, -44), (36, size - 3, 48),
                              (3, 16, 36), (size - 4, 22, -40)):
            for dy in range(2):
                for dx in range(2):
                    x, y = gx + dx, gy + dy
                    if in_frame(x, y, size, thick) and pix[y][x] != mortar:
                        put(x, y, shade(pix[y][x], delta))
        for x in (18, 41, 63):
            y0 = 1 if x < size // 2 else 2
            for y in range(y0, thick - 1):
                put(x, y, mortar)
            for y in range(size - thick + 1, size - 1):
                if (x + y) % 5 != 0:
                    put(x, y, mortar)

    elif theme == "craggy":
        chunks = [
            (0, 0, 16, thick, 0),
            (18, 0, 20, thick, 2),
            (40, 1, 12, thick - 1, 3),
            (54, 0, 18, thick, 1),
            (0, size - thick, 22, thick, 3),
            (24, size - thick, 14, thick, 0),
            (40, size - thick + 1, 24, thick - 1, 2),
            (0, thick, thick, 18, 2),
            (0, thick + 22, thick, 24, 0),
            (size - thick, thick, thick, 14, 3),
            (size - thick, thick + 18, thick, 26, 1),
        ]
        for x, y, w, h, which in chunks:
            fill(x, y, w, h, stones[which])
        for x in (17, 39, 58):
            for y in range(1, thick):
                put(x, y, mortar)
        # Moss tufts along the top edge. Bright enough to read at 1x.
        tufts = (4, 14, 27, 44, 60, 72)
        blob = ((0, 0), (1, 0), (2, 0), (0, 1), (1, 1), (2, 1), (1, 2), (-1, 1))
        for n, tx in enumerate(tufts):
            for i, (dx, dy) in enumerate(blob):
                if (n + i) % 5 == 0:
                    continue
                x, y = tx + dx, dy
                if in_frame(x, y, size, thick):
                    put(x, y, MOSS[(n + i) % 3])

    else:
        # Limestone: broad tan blocks, drips only on the bottom.
        chunks = [
            (0, 0, 24, thick, 0),
            (26, 0, 18, thick, 2),
            (46, 1, 22, thick - 1, 1),
            (0, size - thick, 20, thick, 2),
            (22, size - thick, 28, thick, 0),
            (52, size - thick, 20, thick, 3),
            (0, thick, thick, 22, 1),
            (0, thick + 26, thick, 20, 0),
            (size - thick, thick + 2, thick, 16, 2),
            (size - thick, thick + 22, thick, 24, 3),
        ]
        for x, y, w, h, which in chunks:
            fill(x, y, w, h, stones[which])
        for x, span in ((9, 2), (28, 1), (47, 2), (66, 1)):
            for dx in range(span):
                for dy in range(thick):
                    y = size - 1 - dy
                    put(x + dx, y, DRIP if dy < thick - 2 else shade(DRIP, 16))

    # Bevel the outside of the frame only.
    for i in range(size):
        if in_frame(i, 0, size, thick) and pix[0][i] != mortar:
            pix[0][i] = shade(pix[0][i], 48)
        if in_frame(0, i, size, thick) and pix[i][0] != mortar:
            pix[i][0] = shade(pix[i][0], 28)
        if in_frame(i, size - 1, size, thick):
            pix[size - 1][i] = shade(pix[size - 1][i], -36)
        if in_frame(size - 1, i, size, thick):
            pix[i][size - 1] = shade(pix[i][size - 1], -24)
        # A second pixel of shadow on the bottom-right so the edge is chunky.
        if thick > 6 and in_frame(i, size - 2, size, thick) and pix[size - 2][i] != mortar:
            pix[size - 2][i] = shade(pix[size - 2][i], -16)
    return pix


def write_png(path, pix):
    from PIL import Image
    h = len(pix)
    w = len(pix[0])
    image = Image.new("RGB", (w, h))
    image.putdata([pix[y][x] for y in range(h) for x in range(w)])
    image.save(path)


def main():
    from PIL import Image
    OUT_PNG.mkdir(parents=True, exist_ok=True)
    lines = [
        "#pragma once",
        "",
        "// Generated by tools/make_ui.py. Edit that script, not this file.",
        "// 9-slice sheets. The center is unused; the sketch fills it with a flat color.",
        "// Button sheet: 6px corners and a 48px edge. Panel sheet: 8px corners and a 64px edge.",
        "",
        "const int kBtnSlice = 6;",
        "const int kBtnEdge = 48;",
        "const int kBtnSheet = 60;",
        "const int kPanelSlice = 8;",
        "const int kPanelEdge = 64;",
        "const int kPanelSheet = 80;",
        "",
    ]
    for theme in THEMES:
        r, g, b = FILLS[theme]
        lines.append("const uint16_t %s_fill = 0x%04X;" % (theme, rgb565(r, g, b)))
    lines.append("")

    for theme in THEMES:
        for kind, corner, edge in (("btn", 6, 48), ("panel", 8, 64)):
            pix = paint(theme, corner, edge)
            write_png(OUT_PNG / ("%s_%s.png" % (theme, kind)), pix)
            flat = [rgb565(*pix[y][x]) for y in range(len(pix)) for x in range(len(pix[0]))]
            name = "%s_%s" % (theme, kind)
            lines.append("const uint16_t %s[%d] = {" % (name, len(flat)))
            for i in range(0, len(flat), 12):
                chunk = flat[i:i + 12]
                lines.append("  " + ",".join("0x%04X" % w for w in chunk) + ",")
            lines.append("};")
            lines.append("")
    OUT_H.write_text("\n".join(lines) + "\n")
    print("wrote", OUT_H.relative_to(ROOT))

    # Remove the old full-bleed tiles if they are still around.
    for theme in THEMES:
        old = OUT_PNG / ("%s_rock.png" % theme)
        if old.exists():
            old.unlink()


if __name__ == "__main__":
    main()
