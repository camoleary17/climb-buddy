#!/usr/bin/env python3
"""Check that every on-screen string sits inside its panel and is centered.

Press Start 2P caps are 7px tall in an 8px cell. The sketch centers that
cap (play.h inkTopIn / drawCenteredText), not the full 8px line box.
Run from the repo root:

  python3 tools/check_text_layout.py
"""

import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import render_preview as rp  # noqa: E402

FONT_PATH = ROOT / "fonts" / "PressStart2P-Regular.ttf"
CAP = 7
CELL = 8
ADV = 8
BTN = 7
PANEL = 10
LIME = 5
PAD = 3

NAMES = ("Dusty", "Kip", "Craggy", "Momo")
PLATES = ("DUSTY", "KIP", "CRAGGY", "MOMO")
KINDS = ("THE GECKO", "THE GOAT", "THE BOULDER", "THE MONKEY")
THEMES = ("dusty", "kip", "craggy", "momo")
ANIMALS = ("gecko", "goat", "boulder", "monkey")

failures = []


def fail(msg):
    failures.append(msg)


def advance(text, scale=1):
    return len(text) * ADV * scale


def ink_top(box_y, box_h, scale=1):
    return box_y + (box_h - CAP * scale) // 2


def glyph_box(text, scale=1):
    """Ink rectangle relative to the cap-top-left the sketch draws at."""
    font = ImageFont.truetype(str(FONT_PATH), CELL * scale)
    image = Image.new("L", (max(8, advance(text, scale) + 16), 48), 0)
    draw = ImageDraw.Draw(image)
    draw.text((4, 8), text, font=font, fill=255, anchor="lt")
    box = image.getbbox()
    if box is None:
        return (0, 0, 0, 0)
    return (box[0] - 4, box[1] - 8, box[2] - 4, box[3] - 8)


def inside(ink, box, pad, where):
    x, y, w, h = box
    ix0, iy0, ix1, iy1 = ink
    if ix0 < x + pad or iy0 < y + pad or ix1 > x + w - pad or iy1 > y + h - pad:
        fail("%s ink %s outside %s pad %d" % (where, ink, box, pad))


def centers(ink, box, where):
    x, y, w, h = box
    ix0, iy0, ix1, iy1 = ink
    if abs((ix0 + ix1) - (2 * x + w)) > 2:
        fail("%s horizontal center off: ink %s box %s" % (where, ink, box))
    if abs((iy0 + iy1) - (2 * y + h)) > 2:
        fail("%s vertical center off: ink %s box %s" % (where, ink, box))


def check_centered(where, box, text, scale=1, pad=PAD):
    tw = advance(text, scale)
    cap_h = CAP * scale
    x, y, w, h = box
    top = ink_top(y, h, scale)
    left = x + (w - tw) // 2
    # Advance box is what textWidth centers. Ink is measured too.
    inside((left, top, left + tw, top + cap_h), box, pad, where + " advance")
    centers((left, top, left + tw, top + cap_h), box, where)
    gx0, gy0, gx1, gy1 = glyph_box(text, scale)
    inside((left + gx0, top + gy0, left + gx1, top + gy1), box, pad, where + " glyphs")


def check_left(where, x, row_y, row_h, text, right, scale=1, pad=PAD):
    top = ink_top(row_y, row_h, scale)
    tw = advance(text, scale)
    cap_h = CAP * scale
    if x < pad:
        fail("%s left pad %s" % (where, x))
    if x + tw > right - pad:
        fail("%s overflows right (%d > %d): %r" % (where, x + tw, right - pad, text))
    if top < row_y or top + cap_h > row_y + row_h:
        fail("%s cap misses its row" % where)
    gx0, gy0, gx1, gy1 = glyph_box(text, scale)
    if top + gy1 > row_y + row_h:
        fail("%s measured glyphs leave the row: %r" % (where, text))


def status_for(name):
    # Longest clock the status bar can show: 2-digit day, 2-digit hour.
    when = "SEP 30 12:59 PM"
    bar_x, bar_w = 48, 46
    num_x = bar_x + bar_w + 4
    number = "100"
    name_x = 320 - 4 - advance(name)
    when_x = name_x - 6 - advance(when)
    text_y = ink_top(0, 20, 1)
    return text_y, num_x, number, when_x, when, name_x


def check_character(name):
    text_y, num_x, number, when_x, when, name_x = status_for(name)
    check_left("status HAPPY", 4, 0, 20, "HAPPY", 48)
    check_left("status number", num_x, 0, 20, number, when_x - 2, pad=0)
    check_left("status clock", when_x, 0, 20, when, name_x - 2, pad=0)
    check_left("status name", name_x, 0, 20, name, 320)
    if text_y != 6:
        fail("status cap top moved: %s" % text_y)
    if when_x <= num_x + advance(number):
        fail("%s status clock overlaps the happiness number" % name)

    # Play buttons. Inner area is inside the 7px border.
    labels = ("ATTEMPT", "LOG", "SEND")
    for i, label in enumerate(labels):
        x = 4 + i * 106
        w = 100
        box = (x + BTN, 204 + BTN, w - 2 * BTN, 32 - 2 * BTN)
        check_centered("%s %s" % (name, label), box, label)

    # Log list. Left aligned, cap centered in each 24px row.
    inner_right = 16 + 288 - PANEL
    items = ("Warm-up +3", "Training +5", "Endurance +5", "Rest +4", "End session", "Done")
    # The screen draws the words without the point suffix. The longer form
    # still has to fit, which is the case Cameron called out.
    shown = ("Warm-up", "Training", "Endurance", "Rest", "End session", "Done")
    for i, (item, longer) in enumerate(zip(shown, items)):
        check_left("log %s" % item, 34, 46 + i * 24, 24, longer, inner_right)
    if 33 < 30 + PAD or 33 + 14 > 54:
        fail("log title collides with the border or the first row")
    if 34 + advance("Log", 2) > inner_right - PAD:
        fail("log title is too wide")

    # Summary, including a wide date and a 3-digit count.
    rows = (
        "Attempts  999",
        "Sends  999",
        "Warm-ups  999",
        "Training  999",
        "Endurance  999",
        "Rest  999",
    )
    for i, line in enumerate(rows):
        check_left("summary %s" % line, 34, 50 + i * 16, 16, line, inner_right)
    check_left("summary today", 34, 146, 16, "Today +40", inner_right)
    check_left("summary date", 34, 166, 8, "SEP 30 2099  12:59 PM", inner_right, pad=0)
    check_left("summary close", 34, 178, 8, "Tap to close", inner_right, pad=0)
    if 178 + CELL > 190:
        fail("summary footer descender hits the border")

    # Clock. Date on the left, time on the right. Worst values.
    fields = (
        ("HOUR", "12"),
        ("MIN", "59"),
        ("AM/PM", "PM"),
        ("MONTH", "SEP"),
        ("DAY", "30"),
        ("YEAR", "2099"),
    )
    for i, (label, value) in enumerate(fields):
        col = 1 if i < 3 else 0
        row = i % 3
        cx = 16 + 10 + col * (130 + 8)
        cy = 20 + 10 + row * 40
        zone = (cx + 40, cy + 11, 50, CAP)
        check_centered("clock %s" % label, zone, label, pad=0)
        if (50 - advance(label)) // 2 < PAD:
            fail("clock %s is tight between the buttons" % label)
        value_box = (cx + 40, cy + 22, 50, CAP)
        check_centered("clock %s" % value, value_box, value, pad=0)
        if cy + 11 < cy + PAD or cy + 29 > cy + 40 - PAD:
            fail("clock stack is tight in the row")
        for side, mark in ((cx, "-"), (cx + 90, "+")):
            box = (side + BTN, cy + BTN, 40 - 2 * BTN, 40 - 2 * BTN)
            check_centered("clock %s" % mark, box, mark)
    save = (26 + BTN, 150 + BTN, 268 - 2 * BTN, 40 - 2 * BTN)
    check_centered("clock SAVE", save, "SAVE")


def check_select():
    title = (70 + LIME, 6 + LIME, 180 - 2 * LIME, 23 - 2 * LIME)
    check_centered("select title", title, "CHOOSE CLIMBER")
    for plate, center in zip(PLATES, (40, 120, 200, 280)):
        x = center - 35
        box = (x + LIME, 192 + LIME, 70 - 2 * LIME, 23 - 2 * LIME)
        check_centered("plate %s" % plate, box, plate)
    inner_x, inner_w = 35, 249
    panel = (35, 33, 249, 175)
    for name, kind in zip(PLATES, KINDS):
        # Names sit in the open panel, centered on its inner width.
        check_centered(name, (inner_x, 126, inner_w, CAP), name, pad=0)
        check_centered(kind, (inner_x, 138, inner_w, CAP), kind, pad=0)
        for text, top in ((name, 126), (kind, 138)):
            left = inner_x + (inner_w - advance(text)) // 2
            inside((left, top, left + advance(text), top + CAP), panel, PAD, text)
    blurbs = {
        "dusty": ("Jams fists in desert", "cracks, naps on sandstone."),
        "kip": ("Granite nerves, cloven", "hooves. Tops Half Dome."),
        "craggy": ("A rock who climbs rocks.", "Falls a lot, bounces back."),
        "momo": ("Swings tufa to tufa,", "hangs upside down to show off."),
    }
    limit = inner_w - 6
    for key, lines in blurbs.items():
        y = 154
        for line in lines:
            if advance(line) > limit:
                fail("%s blurb overflows: %r" % (key, line))
            left = (30 + 259 // 2) - advance(line) // 2
            check_left("blurb %s" % key, left, y, CELL, line, inner_x + inner_w, pad=3)
            y += 11
    for label, x in (("BACK", 44), ("CONFIRM", 172)):
        box = (x + LIME, 181 + LIME, 104 - 2 * LIME, 24 - 2 * LIME)
        check_centered(label, box, label)


def refresh_previews():
    out = ROOT / "sprites" / "previews"
    images = []
    select = rp.paint_select()
    select.save(out / "select.png")
    for theme, name, animal in zip(THEMES, NAMES, ANIMALS):
        base = Image.open(out / ("%s-happy.png" % theme)).convert("RGB")
        rp.paint_log(base, theme).save(out / ("%s-log.png" % theme))
        rp.paint_summary(base, theme).save(out / ("%s-summary.png" % theme))
        rp.paint_clock(base, theme, name).save(out / ("%s-clock.png" % theme))
        info = rp.paint_select(animal)
        info.save(out / ("select-info-%s.png" % theme))
        images.append((name, base, theme))
    # Contact sheet: the shared select screen, then each climber's screens.
    tile_w, tile_h = 160, 120
    pad = 8
    gutter = 56
    cols = ("Play", "Log", "Summary", "Clock", "Note")
    width = pad + gutter + 5 * (tile_w + pad)
    height = 36 + tile_h + 28 + 4 * (tile_h + pad)
    sheet = Image.new("RGB", (width, height), (255, 252, 248))
    pen = ImageDraw.Draw(sheet)
    pen.text((pad, 6), "Text audit", font=rp.FONT_BTN, fill=(40, 32, 28))
    sheet.paste(select.resize((tile_w, tile_h), Image.NEAREST), (pad + gutter, 32))
    pen.text((pad, 32 + tile_h // 2), "Select", font=rp.FONT, fill=(40, 32, 28))
    header_y = 32 + tile_h + 10
    for col, label in enumerate(cols):
        pen.text((pad + gutter + col * (tile_w + pad), header_y), label, font=rp.FONT, fill=(40, 32, 28))
    origin_y = header_y + 16
    for row, (name, base, theme) in enumerate(images):
        tiles = (
            base,
            rp.paint_log(base, theme),
            rp.paint_summary(base, theme),
            rp.paint_clock(base, theme, name),
            rp.paint_select(ANIMALS[row]),
        )
        y = origin_y + row * (tile_h + pad)
        pen.text((pad, y + 8), name, font=rp.FONT, fill=(40, 32, 28))
        for col, image in enumerate(tiles):
            sheet.paste(image.resize((tile_w, tile_h), Image.NEAREST), (pad + gutter + col * (tile_w + pad), y))
    path = out / "text-audit.png"
    sheet.save(path)
    print("wrote", path)


def main():
    for name in NAMES:
        check_character(name)
    check_select()
    if failures:
        print("text layout: %d problem(s)" % len(failures))
        for item in failures:
            print(" -", item)
        return 1
    print("text layout ok (%d climbers, caps centered, %dpx padding)" % (len(NAMES), PAD))
    refresh_previews()
    return 0


if __name__ == "__main__":
    sys.exit(main())
