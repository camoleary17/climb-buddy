#!/usr/bin/env python3
"""Design previews for climb grades and session history.

Not the feature. Draws the proposed screens at 320x240 with the same rock
strips, RGB565 colors, Press Start 2P bitmap, and centering rules the sketch
uses, over a simulator shot from sprites/previews. The log sheet and each
grade list are shown at the top, middle, and end of their scroll. Run from the repo root:

  python3 tools/sim/proposal_screens.py
"""

import re
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
PREVIEWS = ROOT / "sprites" / "previews"
UI = ROOT / "art" / "ui"
FONT = ROOT / "climb-buddy" / "generated" / "press_start_2p.h"

SCREEN_W, SCREEN_H = 320, 240
PANEL = (16, 20, 288, 180)
PANEL_T = 10
BTN_T = 7
GLYPH = 8
CAP = 7
ASCENT = 8
SHADOW_PX = 1
SHADOW = (12, 8, 6)
INK = (24, 28, 38)
PAPER = (236, 236, 226)
NAME = (255, 214, 120)
PAD = 3


def rgb565(r, g, b):
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def expand(color):
    r = (color >> 11) & 31
    g = (color >> 5) & 63
    b = color & 31
    return (r * 255 // 31, g * 255 // 63, b * 255 // 31)


def bitrep(color):
    r = (color >> 11) & 31
    g = (color >> 5) & 63
    b = color & 31
    return ((r << 3) + (r >> 2), (g << 2) + (g >> 4), (b << 3) + (b >> 2))


def pack(rgb):
    return rgb565(*rgb)


def scale565(color, numer, denom):
    r = ((color >> 11) & 31) * numer // denom
    g = ((color >> 5) & 63) * numer // denom
    b = (color & 31) * numer // denom
    return (min(r, 31) << 11) | (min(g, 63) << 5) | min(b, 31)


FILLS = {
    "dusty": rgb565(78, 38, 26),
    "kip": rgb565(42, 48, 56),
    "craggy": rgb565(38, 50, 44),
    "momo": rgb565(70, 54, 42),
}


def load_font():
    text = FONT.read_text()
    blob = text.split("PressStart2PBitmaps[] = {", 1)[1].split("};", 1)[0]
    bitmap = bytes(int(part, 16) for part in re.findall(r"0x([0-9A-Fa-f]{2})", blob))
    glyphs = []
    for match in re.finditer(r"\{\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(-?\d+),\s*(-?\d+)\s*\}", text):
        glyphs.append(tuple(int(part) for part in match.groups()))
    return bitmap, glyphs


BITMAP, GLYPHS = load_font()


def glyph_pixels(ch, scale):
    index = ord(ch) - 0x20
    offset, width, height, _advance, xo, yo = GLYPHS[index]
    bits = []
    bit = 0
    value = 0
    for _row in range(height):
        row = []
        for _col in range(width):
            if bit & 7 == 0:
                value = BITMAP[offset]
                offset += 1
            row.append(bool(value & 0x80))
            value = (value << 1) & 0xFF
            bit += 1
        bits.append(row)
    return xo * scale, (ASCENT + yo) * scale, width * scale, height * scale, bits


class Screen:
    def __init__(self, base):
        image = base.convert("RGB")
        self.px = []
        for y in range(image.height):
            row = []
            for x in range(image.width):
                r, g, b = image.getpixel((x, y))
                row.append(rgb565(r, g, b))
            self.px.append(row)
        self.texts = []
        self.buttons = []
        self.clip = None

    def get(self, x, y):
        return self.px[y][x]

    def put(self, x, y, color):
        if self.clip is not None:
            x0, y0, x1, y1 = self.clip
            if not (x0 <= x < x1 and y0 <= y < y1):
                return
        if 0 <= x < SCREEN_W and 0 <= y < SCREEN_H:
            self.px[y][x] = color

    def fill(self, x, y, w, h, color):
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                self.put(xx, yy, color)

    def hline(self, x, y, w, color):
        for xx in range(x, x + w):
            self.put(xx, y, color)

    def vline(self, x, y, h, color):
        for yy in range(y, y + h):
            self.put(x, yy, color)

    def blend(self, x, y, w, h, src, alpha):
        src565 = pack(src)
        sr, sg, sb = bitrep(src565)
        inv = 256 - alpha
        mul = 1 + alpha
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                dr, dg, db = bitrep(self.get(xx, yy))
                color = pack(((sr * mul + dr * inv) >> 8, (sg * mul + dg * inv) >> 8, (sb * mul + db * inv) >> 8))
                self.put(xx, yy, color)

    def save(self, path):
        image = Image.new("RGB", (SCREEN_W, SCREEN_H))
        image.putdata([expand(self.px[y][x]) for y in range(SCREEN_H) for x in range(SCREEN_W)])
        image.save(path)


def quant_image(path):
    image = Image.open(path).convert("RGB")
    return image, [[pack(image.getpixel((x, y))) for x in range(image.width)] for y in range(image.height)]


class Strips:
    def __init__(self, theme, kind, thick):
        self.thick = thick
        self.top = quant_image(UI / ("%s_%s_top.png" % (theme, kind)))[1]
        self.bottom = quant_image(UI / ("%s_%s_bottom.png" % (theme, kind)))[1]
        self.left = quant_image(UI / ("%s_%s_left.png" % (theme, kind)))[1]
        self.right = quant_image(UI / ("%s_%s_right.png" % (theme, kind)))[1]
        corners = quant_image(UI / ("%s_%s_corners.png" % (theme, kind)))[1]
        self.corners = []
        for index in range(4):
            block = []
            for y in range(thick):
                block.append(corners[y][index * thick:(index + 1) * thick])
            self.corners.append(block)
        self.hlen = len(self.top[0])
        self.vlen = len(self.left)


STRIPS = {}


def strips_for(theme, panel):
    key = (theme, panel)
    if key not in STRIPS:
        STRIPS[key] = Strips(theme, "panel" if panel else "btn", PANEL_T if panel else BTN_T)
    return STRIPS[key]


def strip_start(at, edge, length):
    return max(0, min(at, length - edge))


def blit(screen, block, dx, dy, sx, sy, sw, sh):
    for row in range(sh):
        src = block[sy + row]
        for col in range(sw):
            screen.put(dx + col, dy + row, src[sx + col])


def draw_frame(screen, theme, panel, x, y, w, h):
    frame = strips_for(theme, panel)
    t = frame.thick
    hw = w - 2 * t
    vh = h - 2 * t
    for which in range(4):
        dx = x + w - t if which in (1, 3) else x
        dy = y + h - t if which >= 2 else y
        blit(screen, frame.corners[which], dx, dy, 0, 0, t, t)
    done = 0
    start = strip_start(x, hw, frame.hlen)
    while done < hw:
        run = min(hw - done, frame.hlen - start)
        blit(screen, frame.top, x + t + done, y, start, 0, run, t)
        blit(screen, frame.bottom, x + t + done, y + h - t, start, 0, run, t)
        done += run
        start = 0
    done = 0
    start = strip_start(y, vh, frame.vlen)
    while done < vh:
        run = min(vh - done, frame.vlen - start)
        blit(screen, frame.left, x, y + t + done, 0, start, t, run)
        blit(screen, frame.right, x + w - t, y + t + done, 0, start, t, run)
        done += run
        start = 0


def draw_fill(screen, theme, x, y, w, h, frame, pressed=False):
    fill = FILLS[theme]
    if pressed:
        fill = scale565(fill, 3, 4)
    screen.fill(x, y, w, h, fill)
    shadow = scale565(fill, 2, 3)
    screen.hline(x + frame, y + frame, w - frame * 2, shadow)
    screen.vline(x + frame, y + frame, h - frame * 2, shadow)


def draw_px(screen, x, top, text, scale, color):
    cursor = x
    shadow = pack(SHADOW)
    ink = pack(color)
    drawn = []
    for ch in text:
        xo, yo, width, height, bits = glyph_pixels(ch, scale)
        for row in range(len(bits)):
            for col in range(len(bits[0])):
                if not bits[row][col]:
                    continue
                for sy in range(scale):
                    for sx in range(scale):
                        px = cursor + xo + col * scale + sx
                        py = top + yo + row * scale + sy
                        screen.put(px + SHADOW_PX, py + SHADOW_PX, shadow)
        for row in range(len(bits)):
            for col in range(len(bits[0])):
                if not bits[row][col]:
                    continue
                for sy in range(scale):
                    for sx in range(scale):
                        px = cursor + xo + col * scale + sx
                        py = top + yo + row * scale + sy
                        screen.put(px, py, ink)
                        drawn.append((px, py))
        cursor += GLYPH * scale
    screen.texts.append({"text": text, "x": x, "y": top, "scale": scale, "ink": drawn})


def ink_top(box_y, box_h, scale):
    return box_y + (box_h - CAP * scale) // 2


def draw_centered(screen, x, y, w, h, text, scale, color):
    width = len(text) * GLYPH * scale
    draw_px(screen, x + (w - width) // 2, ink_top(y, h, scale), text, scale, color)


def draw_left(screen, x, y, h, text, scale, color):
    draw_px(screen, x, ink_top(y, h, scale), text, scale, color)


def draw_right(screen, right, y, h, text, scale, color):
    draw_px(screen, right - len(text) * GLYPH * scale, ink_top(y, h, scale), text, scale, color)


def rock_button(screen, theme, x, y, w, h, label, color=PAPER, fill=None):
    if fill is None:
        draw_fill(screen, theme, x, y, w, h, BTN_T)
    else:
        screen.fill(x, y, w, h, fill)
        shadow = scale565(fill, 2, 3)
        screen.hline(x + BTN_T, y + BTN_T, w - BTN_T * 2, shadow)
        screen.vline(x + BTN_T, y + BTN_T, h - BTN_T * 2, shadow)
    draw_frame(screen, theme, False, x, y, w, h)
    face = (x + BTN_T, y + BTN_T, w - 2 * BTN_T, h - 2 * BTN_T)
    # A tile scrolled fully out of the window has no label to center.
    if screen.clip is not None:
        x0, y0, x1, y1 = screen.clip
        if x + w <= x0 or y + h <= y0 or x >= x1 or y >= y1:
            return
    screen.buttons.append((face, label))
    if label:
        draw_centered(screen, *face, label, 1, color)


def draw_panel(screen, theme, x, y, w, h):
    draw_fill(screen, theme, x, y, w, h, PANEL_T)
    draw_frame(screen, theme, True, x, y, w, h)


def sheet_title(screen, theme, title, panel):
    x, y, w, h = panel
    draw_panel(screen, theme, x, y, w, h)
    draw_px(screen, x + PANEL_T + 8, ink_top(y + PANEL_T, 28, 2), title, 2, NAME)


def back_chip(screen, theme, panel):
    _x, y, w, _h = panel
    width = len("BACK") * GLYPH + 2 * (BTN_T + PAD)
    rect = (panel[0] + w - PANEL_T - 4 - width, y + PANEL_T, width, 28)
    rock_button(screen, theme, *rect, "BACK")
    return rect


def dim_buttons(screen, labels, gold=None):
    """The bezel bar. gold names a label drawn in the name color before the dim."""
    screen.fill(0, 200, SCREEN_W, 40, pack(INK))
    for slot, label in enumerate(labels):
        x = 4 + slot * 106
        w = 100 if slot < 2 else SCREEN_W - x - 4
        color = NAME if label == gold else PAPER
        rock_button(screen, "dusty", x, 204, w, 32, label, color)
        if label != gold:
            screen.blend(x, 204, w, 32, INK, 150)


# Four columns of the same 62x38 tiles as before. A row pitch of 42px puts
# three whole rows in the window and parks the next row exactly on the clip.
GRADE_COLS = 4
GRADE_W, GRADE_H = 62, 38
GRADE_PITCH = 42
GRADE_VIEW_H = GRADE_PITCH * 3
GRADE_WINDOW = (26, 62, 294, 62 + GRADE_VIEW_H)


def grade_list(kind):
    if kind == "boulder":
        return ["VB"] + ["V%d" % n for n in range(18)]
    names = ["5.%d" % n for n in range(10)]
    for number in range(10, 16):
        names.extend("5.%d%s" % (number, letter) for letter in "abcd")
    return names


BOULDER = grade_list("boulder")
ROPE = grade_list("rope")
assert BOULDER == ["VB"] + ["V%d" % n for n in range(18)] and len(BOULDER) == 19
assert ROPE[0] == "5.0" and ROPE[9] == "5.9" and ROPE[10] == "5.10a" and ROPE[-1] == "5.15d" and len(ROPE) == 34


def grade_content_h(count):
    return ((count + GRADE_COLS - 1) // GRADE_COLS) * GRADE_PITCH


def grade_scroll_max(count):
    return grade_content_h(count) - GRADE_VIEW_H


def scroll_to_grade(count, index):
    """Put the grade's row in the middle of the window, clamped to the ends."""
    row = index // GRADE_COLS
    return max(0, min(grade_scroll_max(count), row * GRADE_PITCH - GRADE_PITCH))


def toggles():
    """Right-aligned BOULDER / ROPE on the title line. Returns (boulder, rope)."""
    rope_w = len("ROPE") * GLYPH + 2 * (BTN_T + PAD)
    boulder_w = 80
    right = PANEL[0] + PANEL[2] - PANEL_T - 4
    rope = (right - rope_w, PANEL[1] + PANEL_T, rope_w, 28)
    boulder = (rope[0] - 4 - boulder_w, rope[1], boulder_w, 28)
    return boulder, rope


def draw_grade_bar(screen, scroll, scroll_max, content_h):
    """The same 3px bar as the log sheet, in the gutter beside the grades."""
    track_x, track_y, track_w = 291, 66, 3
    track_h = GRADE_VIEW_H - 8
    thumb_h = track_h * GRADE_VIEW_H // content_h
    travel = track_h - thumb_h
    thumb_y = track_y if scroll_max == 0 else track_y + travel * scroll // scroll_max
    screen.fill(track_x, track_y, track_w, track_h, scale565(FILLS["dusty"], 1, 2))
    screen.fill(track_x, thumb_y, track_w, thumb_h, pack(NAME))


def draw_picker(screen, title, grades, boulder_on, scroll, selected):
    sheet_title(screen, "dusty", title, PANEL)
    boulder, rope = toggles()
    half = scale565(FILLS["dusty"], 1, 2)
    rock_button(screen, "dusty", *boulder, "BOULDER", NAME if boulder_on else PAPER, None if boulder_on else half)
    rock_button(screen, "dusty", *rope, "ROPE", NAME if not boulder_on else PAPER, None if not boulder_on else half)
    screen.clip = GRADE_WINDOW
    origin = GRADE_WINDOW[1] - scroll
    for index, label in enumerate(grades):
        col, row = index % GRADE_COLS, index // GRADE_COLS
        x = 30 + col * (GRADE_W + 4)
        y = origin + row * GRADE_PITCH
        rock_button(screen, "dusty", x, y, GRADE_W, GRADE_H, label, NAME if index == selected else PAPER)
    draw_grade_bar(screen, scroll, grade_scroll_max(len(grades)), grade_content_h(len(grades)))
    screen.clip = None
    dim_buttons(screen, ["ATTEMPT", "SKIP", "SEND"], gold="SKIP")


def draw_history(screen):
    sheet_title(screen, "dusty", "HISTORY", PANEL)
    chip = back_chip(screen, "dusty", PANEL)
    # Same slot as TODAY on the log sheet: scale-1, centered on the title, 8px before the chip.
    draw_right(screen, chip[0] - 8, PANEL[1] + PANEL_T, 28, "4 OF 8", 1, PAPER)
    rows = [
        ("NOW", "4 ATT", "2 SND", "V8", True),
        ("DEC 6", "8 ATT", "3 SND", "V12", False),
        ("DEC 4+", "5 ATT", "1 SND", "5.12d", False),
        ("DEC 2", "11 ATT", "4 SND", "V17", False),
    ]
    for index, (date, att, snd, best, current) in enumerate(rows):
        y = 62 + index * 32
        rock_button(screen, "dusty", 30, y, 260, 28, "")
        face_y = y + BTN_T
        face_h = 28 - 2 * BTN_T
        date_color = NAME if current else PAPER
        draw_left(screen, 40, face_y, face_h, date, 1, date_color)
        draw_right(screen, 156, face_y, face_h, att, 1, PAPER)
        draw_right(screen, 220, face_y, face_h, snd, 1, PAPER)
        draw_right(screen, 280, face_y, face_h, best, 1, NAME)
    dim_buttons(screen, ["ATTEMPT", "LOG", "SEND"])


def draw_detail(screen):
    sheet_title(screen, "dusty", "DEC 4", PANEL)
    back_chip(screen, "dusty", PANEL)
    # A session that crossed midnight. The span follows the title on the same line.
    draw_px(screen, 34 + len("DEC 4") * GLYPH * 2 + 8, ink_top(PANEL[1] + PANEL_T, 28, 1), "TO DEC 5", 1, PAPER)
    lines = [
        ("ROPE", None, True, 34),
        ("SENDS", None, True, 34),
        ("5.12d", "x1", False, 50),
        ("ATTEMPTS", None, True, 34),
        ("5.13a", "x1", False, 50),
        ("5.12d", "x2", False, 50),
        ("5.11a", "x1", False, 50),
        ("NO GRADE", "1", True, 34),
    ]
    top = 66
    pitch = 15
    rule = scale565(FILLS["dusty"], 2, 3)
    screen.hline(34, top - 4, 252, rule)
    for index, (label, value, gold, x) in enumerate(lines):
        y = top + index * pitch
        draw_left(screen, x, y, pitch, label, 1, NAME if gold else PAPER)
        if value:
            draw_right(screen, 286, y, pitch, value, 1, NAME)
    dim_buttons(screen, ["ATTEMPT", "LOG", "SEND"])


def labelled_width(label):
    return len(label) * GLYPH + 2 * (BTN_T + PAD)


def tool_row(labels, y):
    count = len(labels)
    widths = [labelled_width(label) for label in labels]
    slack = 288 - 2 * PANEL_T - (count + 1) * 4 - sum(widths)
    rects = []
    before = 0
    for slot, (label, width) in enumerate(zip(labels, widths)):
        x = 16 + PANEL_T + 4 + slot * 4 + before + slack * slot // count
        w = width + slack * (slot + 1) // count - slack * slot // count
        rects.append((x, y, w, 36, label))
        before += width
    return rects


# The log grid scrolls under a fixed header. Content y is 0 at the first
# workout row. The window is the 128px under the title, inside the frame.
LOG_WINDOW = (26, 62, 294, 190)
LOG_SCROLL_MAX = 40


def draw_work_tile(screen, x, y, label, points):
    draw_fill(screen, "dusty", x, y, 128, 40, BTN_T)
    draw_frame(screen, "dusty", False, x, y, 128, 40)
    inner_x = x + BTN_T
    inner_w = 128 - 2 * BTN_T
    top = y + (40 - (CAP * 2 + 5)) // 2
    draw_centered(screen, inner_x, top, inner_w, CAP, label, 1, PAPER)
    draw_centered(screen, inner_x, top + CAP + 5, inner_w, CAP, points, 1, NAME)


def draw_log_bar(screen, scroll):
    """A 3px bar in the gutter between the tiles and the rock."""
    track_x, track_y, track_w, track_h = 291, 66, 3, 120
    content_h = 168  # rows through HISTORY, plus the 4px gap under the last row
    thumb_h = track_h * (LOG_WINDOW[3] - LOG_WINDOW[1]) // content_h
    travel = track_h - thumb_h
    thumb_y = track_y + (0 if LOG_SCROLL_MAX == 0 else travel * scroll // LOG_SCROLL_MAX)
    track = scale565(FILLS["dusty"], 1, 2)
    screen.fill(track_x, track_y, track_w, track_h, track)
    screen.fill(track_x, thumb_y, track_w, thumb_h, pack(NAME))


def draw_log(screen, scroll):
    """Today's panel. The header stays. The tiles scroll to reveal HISTORY."""
    sheet_title(screen, "dusty", "LOG", PANEL)
    chip_w = labelled_width("SESSION")
    chip = (PANEL[0] + PANEL[2] - PANEL_T - 4 - chip_w, PANEL[1] + PANEL_T, chip_w, 28)
    rock_button(screen, "dusty", *chip, "SESSION")
    draw_right(screen, chip[0] - 8, PANEL[1] + PANEL_T, 28, "TODAY +12/40", 1, PAPER)
    screen.clip = LOG_WINDOW
    origin = LOG_WINDOW[1] - scroll
    draw_work_tile(screen, 30, origin + 0, "WARM-UP", "+3")
    draw_work_tile(screen, 162, origin + 0, "TRAINING", "+5")
    draw_work_tile(screen, 30, origin + 44, "ENDURANCE", "+5")
    draw_work_tile(screen, 162, origin + 44, "REST", "+4")
    for rect in tool_row(["CLIMBER", "CLOCK", "STATS", "PLAY"], origin + 88):
        rock_button(screen, "dusty", *rect)
    rock_button(screen, "dusty", 30, origin + 128, 260, 36, "HISTORY")
    draw_log_bar(screen, scroll)
    screen.clip = None


def check(screen, where):
    """Button labels use the same center and 3px pad as tools/check_text_layout.py."""
    problems = []
    for face, label in screen.buttons:
        if not label:
            continue
        fx, fy, fw, fh = face
        matches = [item for item in screen.texts if item["text"] == label
                   and fx <= item["x"] < fx + fw and fy <= item["y"] < fy + fh]
        if len(matches) != 1:
            problems.append("%s button %r matched %d labels" % (where, label, len(matches)))
            continue
        item = matches[0]
        width = len(label) * GLYPH
        cap_left, cap_right = item["x"], item["x"] + width
        cap_top, cap_bottom = item["y"], item["y"] + CAP
        if abs((cap_left + cap_right) - (2 * fx + fw)) > 2:
            problems.append("%s %r horizontal center off" % (where, label))
        if abs((cap_top + cap_bottom) - (2 * fy + fh)) > 1:
            problems.append("%s %r vertical center off" % (where, label))
        xs = [pt[0] for pt in item["ink"]]
        ys = [pt[1] for pt in item["ink"]]
        if min(xs) < fx + PAD or min(ys) < fy + PAD or max(xs) + 1 > fx + fw - PAD or max(ys) + 1 > fy + fh - PAD:
            problems.append("%s %r ink outside the %dpx pad" % (where, label, PAD))
    if problems:
        raise SystemExit(where + "\n" + "\n".join(problems))


def diff_box(screen, image, box):
    x, y, w, h = box
    bad = 0
    for yy in range(y, y + h):
        for xx in range(x, x + w):
            if expand(screen.get(xx, yy)) != image.getpixel((xx, yy)):
                bad += 1
    return bad


def validate():
    okay = Image.open(PREVIEWS / "dusty-okay.png").convert("RGB")
    screen = Screen(okay)
    # Redraw the three play buttons and compare to the simulator shot.
    screen.fill(0, 200, SCREEN_W, 40, pack(INK))
    for slot, label in enumerate(("ATTEMPT", "LOG", "SEND")):
        x = 4 + slot * 106
        w = 100 if slot < 2 else SCREEN_W - x - 4
        rock_button(screen, "dusty", x, 204, w, 32, label)
    buttons = diff_box(screen, okay, (0, 200, 320, 40))
    panel = Screen(okay)
    draw_panel(panel, "dusty", *PANEL)
    # The log shot's panel frame is the same Dusty rock. Compare its border
    # to a panel drawn on the okay shot, which shares that frame art.
    log = Image.open(PREVIEWS / "dusty-log.png").convert("RGB")
    border = 0
    border_bad = 0
    for y in range(20, 200):
        for x in range(16, 304):
            on_frame = x < 26 or x >= 294 or y < 30 or y >= 190
            if not on_frame:
                continue
            border += 1
            if expand(panel.get(x, y)) != log.getpixel((x, y)):
                border_bad += 1
    print("button redraw differs by %d px" % buttons)
    print("panel frame differs by %d of %d px" % (border_bad, border))
    if buttons or border_bad:
        raise SystemExit("preview renderer does not match the simulator shots")


def main():
    validate()
    base = Image.open(PREVIEWS / "dusty-okay.png")
    logged = Image.open(PREVIEWS / "dusty-log.png")
    screens = {
        "grade-boulder-top.png": (base, lambda s: draw_picker(s, "ATTEMPT", BOULDER, True, 0, BOULDER.index("V2"))),
        "grade-boulder-mid.png": (base, lambda s: draw_picker(s, "ATTEMPT", BOULDER, True, scroll_to_grade(len(BOULDER), BOULDER.index("V8")), BOULDER.index("V8"))),
        "grade-boulder-end.png": (base, lambda s: draw_picker(s, "ATTEMPT", BOULDER, True, grade_scroll_max(len(BOULDER)), BOULDER.index("V17"))),
        "grade-rope-top.png": (base, lambda s: draw_picker(s, "SEND", ROPE, False, 0, ROPE.index("5.4"))),
        "grade-rope-mid.png": (base, lambda s: draw_picker(s, "SEND", ROPE, False, scroll_to_grade(len(ROPE), ROPE.index("5.11d")), ROPE.index("5.11d"))),
        "grade-rope-end.png": (base, lambda s: draw_picker(s, "SEND", ROPE, False, grade_scroll_max(len(ROPE)), ROPE.index("5.15d"))),
        "history.png": (base, draw_history),
        "session-detail.png": (base, draw_detail),
        "log-top.png": (logged, lambda s: draw_log(s, 0)),
        "log-bottom.png": (logged, lambda s: draw_log(s, LOG_SCROLL_MAX)),
    }
    for name, (shot, draw) in screens.items():
        screen = Screen(shot)
        screen.texts.clear()
        draw(screen)
        check(screen, name)
        path = PREVIEWS / name
        screen.save(path)
        print("wrote %s" % path.relative_to(ROOT))


if __name__ == "__main__":
    main()
