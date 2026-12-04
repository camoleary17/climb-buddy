#!/usr/bin/env python3
"""Render sprites/previews from the same layout and timing as play.h.

Colors are passed through RGB565, which is what the Core2 stores.
"""

import math
import re
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, str(Path(__file__).resolve().parent))
from convert_art import CLEAR, PREFIX, rgb565

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / "art"
OUT = ROOT / "sprites" / "previews"
FONT = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 8)
FONT_BTN = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 16)

W, H = 320, 240
TOP = 20
TICK = 125
SPRITE = 80

# Positions come from climb-buddy/layout.h so a foothold edit stays in one file.
# Flags here match characters.h: pace in place, can flip, hang on climb, okay style.
FLAGS = {
    "gecko": ("Dusty", False, True, False, 0),
    "goat": ("Kip", False, True, False, 1),
    "boulder": ("Craggy", True, False, False, 2),
    "monkey": ("Momo", True, False, True, 3),
}
SPOT = {
    "gecko": "kDustySpot",
    "goat": "kKipSpot",
    "boulder": "kCraggySpot",
    "monkey": "kMomoSpot",
}
CLIMB = {
    "gecko": "kDustyClimb",
    "goat": "kKipClimb",
    "boulder": "kCraggyClimb",
    "monkey": "kMomoClimb",
}


def load_cast():
    text = (ROOT / "climb-buddy" / "layout.h").read_text()
    cast = []
    for animal in ("gecko", "goat", "boulder", "monkey"):
        spot = re.search(r"const Spot %s = \{([^}]+)\}" % SPOT[animal], text).group(1)
        nums = [int(n) for n in re.findall(r"-?\d+", spot)]
        path = re.search(r"const int16_t %s\[\] = \{([^}]+)\}" % CLIMB[animal], text).group(1)
        pts = [int(n) for n in re.findall(r"-?\d+", path)]
        climb = list(zip(pts[0::2], pts[1::2]))
        name, in_place, can_flip, hang, okay_style = FLAGS[animal]
        home = (nums[0], nums[1])
        pace = (nums[2], nums[3])
        top = (nums[4], nums[5])
        cast.append((animal, name, home, pace, in_place, can_flip, hang, climb, top, okay_style))
    return cast


CAST = load_cast()


def from565(color):
    r = ((color >> 11) & 31) * 255 // 31
    g = ((color >> 5) & 63) * 255 // 63
    b = (color & 31) * 255 // 31
    return (r, g, b)


def load_sprite(animal, pose):
    image = Image.open(ART / "sprites" / ("%s_%s.png" % (animal, pose))).convert("RGBA")
    pixels = []
    top = 80
    for i, (r, g, b, a) in enumerate(image.getdata()):
        if a < 16:
            pixels.append(CLEAR)
            continue
        color = rgb565(r, g, b)
        if color == CLEAR:
            color = 0xF83F
        pixels.append(color)
        if i // 80 < top:
            top = i // 80
    return pixels, 0 if top == 80 else top


def load_bg(animal, mood):
    image = Image.open(ART / "backgrounds" / ("%s_%s.png" % (animal, mood))).convert("RGB")
    return [rgb565(r, g, b) for r, g, b in image.getdata()]


SPR = {}
BG = {}
TOPS = {}


def cache():
    for animal, *_ in CAST:
        for pose in ("happy", "happy_hop", "okay", "okay_alt", "sad", "sad_alt", "send_climb", "send_cheer"):
            pixels, top = load_sprite(animal, pose)
            SPR[(animal, pose)] = pixels
            TOPS[(animal, pose)] = top
        for mood in ("sad", "okay", "happy"):
            BG[(animal, mood)] = load_bg(animal, mood)


def blit(img, animal, pose, center_x, anchor_y, flip, hang):
    pixels = SPR[(animal, pose)]
    top = TOPS[(animal, pose)]
    origin_y = anchor_y - top if hang else anchor_y - SPRITE
    screen_y = TOP + origin_y
    screen_x = int(center_x - SPRITE / 2)
    px = img.load()
    for row in range(SPRITE):
        dy = screen_y + row
        if dy < 0 or dy >= H:
            continue
        for col in range(SPRITE):
            color = pixels[row * SPRITE + col]
            if color == CLEAR:
                continue
            dx = screen_x + (SPRITE - 1 - col if flip else col)
            if 0 <= dx < W:
                px[dx, dy] = from565(color)


def paint_bg(img, animal, mood):
    words = BG[(animal, mood)]
    px = img.load()
    for i, color in enumerate(words):
        x = i % 320
        y = TOP + i // 320
        px[x, y] = from565(color)


def idle(who, mood, now):
    animal, name, home, pace, in_place, can_flip, hang, climb, top, okay_style = who
    tick = (now // TICK) % 32
    x, feet, flip, pose = home[0], home[1], False, "happy"
    if mood == "sad":
        pose = "sad" if tick < 20 else "sad_alt"
        feet += 1 if (tick // 6) % 2 else 0
        return x, feet, flip, pose, False
    if mood == "okay":
        if okay_style == 1:
            phase = (now % 5000) / 5000.0
            wave = 0.5 - 0.5 * math.cos(phase * math.tau)
            span = (pace[1] - pace[0]) - 40
            x = pace[0] + 20 + int(span * wave)
            flip = math.sin(phase * math.tau) <= 0
            pose = "okay_alt" if (tick // 2) % 2 else "okay"
            return x, feet, flip, pose, False
        if okay_style == 3:
            alt = tick >= 16
        elif okay_style == 2:
            alt = 18 <= tick <= 27
        else:
            alt = (tick % 16) >= 12
        return x, feet, False, "okay_alt" if alt else "okay", False
    phase = (now % 4000) / 4000.0
    wave = 0.5 - 0.5 * math.cos(phase * math.tau)
    moving_right = math.sin(phase * math.tau) > 0
    if in_place:
        x = home[0] + int(10 * math.sin(phase * math.tau))
    else:
        x = pace[0] + int((pace[1] - pace[0]) * wave)
        flip = not moving_right
    hop_phase = tick % 4
    hop = abs(math.sin(math.pi * hop_phase / 4)) * 7
    feet = home[1] - int(hop)
    pose = "happy_hop" if hop_phase in (1, 2) else "happy"
    heart = 8 <= (tick % 16) <= 13
    return x, feet, flip, pose, heart


def climb_at(who, frame):
    climb = who[7]
    frame = min(frame, 13)
    u = (frame / 13.0) * (len(climb) - 1)
    index = min(int(u), len(climb) - 2)
    blend = u - index
    x0, y0 = climb[index]
    x1, y1 = climb[index + 1]
    x = x0 + (x1 - x0) * blend + 2 * math.sin(frame * 1.7)
    y = y0 + (y1 - y0) * blend
    flip = who[5] and climb[-1][0] < climb[0][0]
    return int(x), int(y), flip


def rain(draw, now):
    tick = now // TICK
    for i in range(36):
        x = (i * 37 + 11) % 340 - 10
        y = ((i * 53 + tick * (9 + (i % 4))) % 190) - 6
        sy = TOP + y
        draw.line([(x, sy), (x - 2, sy + 6)], fill=(70, 80, 96))
        draw.line([(x + 1, sy), (x - 1, sy + 6)], fill=(214, 226, 242))


def heart(draw, x, y):
    rows = [".##.##.", "#######", ".#####.", "..###..", "...#..."]
    for row, text in enumerate(rows):
        for col, ch in enumerate(text):
            if ch == "#":
                draw.point((x + col, y + row), fill=(240, 80, 110))


def confetti(draw, cx, feet, tick):
    rng = 3
    cols = [(255, 214, 90), (255, 120, 140), (120, 210, 255), (150, 235, 130), (255, 255, 255)]
    for i in range(22):
        rng = (rng * 1664525 + 1013904223) & 0xFFFFFFFF
        ang = (rng % 140) - 160
        rng = (rng * 1664525 + 1013904223) & 0xFFFFFFFF
        speed = 3 + (rng % 3)
        x = cx + (ang * speed * tick) // 80
        y = (feet - 30) + (abs(ang) * speed * tick) // 220 + (tick * tick) // 5
        draw.rectangle([x, TOP + y, x + 1, TOP + y + 1], fill=cols[i % 5])


def chrome(draw, name, happiness, picking=False):
    draw.rectangle([0, 0, W, TOP - 1], fill=(24, 28, 38))
    draw.text((4, 6), "HAPPY", font=FONT, fill=(236, 236, 226))
    draw.rectangle([40, 6, 121, 13], fill=(60, 64, 78))
    if happiness >= 60:
        fill = (232, 72, 96)
    elif happiness >= 35:
        fill = (240, 180, 60)
    else:
        fill = (110, 140, 200)
    width = (79 * happiness) // 100
    if width:
        draw.rectangle([41, 7, 41 + width - 1, 12], fill=fill)
    draw.text((126, 6), str(happiness), font=FONT, fill=(236, 236, 226))
    draw.text((W - 6 - len(name) * 6, 6), name, font=FONT, fill=(255, 214, 120))
    draw.rectangle([0, 200, W, H], fill=(24, 28, 38))
    if picking:
        return
    for i, (label, outline) in enumerate((("ATTEMPT", (90, 150, 230)), ("SEND", (90, 200, 120)))):
        x = 14 + i * 160
        draw.rounded_rectangle([x, 208, x + 131, 231], radius=5, fill=(44, 50, 66), outline=outline)
        draw.text((x + 18, 210), label, font=FONT_BTN, fill=(240, 240, 232))


def render(who, mood, now, act="idle", act_start=0):
    animal, name, home, *_ = who
    image = Image.new("RGB", (W, H), (24, 28, 38))
    draw = ImageDraw.Draw(image)
    sending = act in ("climb", "cheer")
    bg_mood = "happy" if sending else mood
    paint_bg(image, animal, bg_mood)
    hang = False
    if act == "idle":
        x, feet, flip, pose, show_heart = idle(who, mood, now)
    elif act == "climb":
        frame = min(13, (now - act_start) // TICK)
        x, feet, flip = climb_at(who, frame)
        pose = "send_climb"
        hang = who[6]
        show_heart = False
    else:
        cheer_tick = (now - act_start) // TICK
        hop = abs(math.sin(math.pi * cheer_tick / 6)) * 6
        x, feet = who[8]
        feet = int(feet - hop)
        flip = False
        pose = "send_cheer"
        hang = False
        show_heart = False
    blit(image, animal, pose, x, feet, flip, hang)
    if act == "idle" and mood == "sad":
        rain(draw, now)
    if act == "idle" and show_heart:
        rise = ((now // TICK) % 16) - 8
        heart(draw, int(x) + 12, TOP + home[1] - 68 - rise * 2)
    if act == "cheer":
        confetti(draw, int(x), feet, (now - act_start) // TICK)
    happiness = {"sad": 20, "okay": 50, "happy": 80}[mood]
    if sending:
        happiness = 90
    chrome(draw, name, happiness)
    return image


def main():
    cache()
    OUT.mkdir(parents=True, exist_ok=True)
    stills = []
    for who in CAST:
        row = []
        for label, mood, now, act, start in (
            ("sad", "sad", 400, "idle", 0),
            ("okay", "okay", 800, "idle", 0),
            ("happy", "happy", 125, "idle", 0),
            ("send", "happy", 14 * TICK + 3 * TICK, "cheer", 14 * TICK),
        ):
            image = render(who, mood, now, act, start)
            path = OUT / ("%s-%s.png" % (PREFIX[who[0]], label))
            image.save(path)
            row.append(image)
            print("wrote", path)
        # Motion loops.
        loops = {
            "sad": [render(who, "sad", i * 250, "idle") for i in range(8)],
            "okay": [render(who, "okay", i * 250, "idle") for i in range(8)],
            "happy": [render(who, "happy", i * 125, "idle") for i in range(16)],
            "send": [render(who, "happy", i * TICK, "climb" if i < 14 else "cheer", 0 if i < 14 else 14 * TICK) for i in range(14)]
            + [render(who, "happy", 14 * TICK + i * TICK, "cheer", 14 * TICK) for i in range(8)],
        }
        for label, frames in loops.items():
            path = OUT / ("%s-%s.gif" % (PREFIX[who[0]], label))
            frames[0].save(path, save_all=True, append_images=frames[1:], duration=125, loop=0, optimize=True)
            print("wrote", path)
        stills.append(row)

    tw, th = 160, 120
    pad = 8
    labels = ["sad", "okay", "happy", "send"]
    sheet = Image.new("RGB", (pad + 4 * (tw + pad), 22 + pad + 4 * (th + 22)), (255, 252, 248))
    pen = ImageDraw.Draw(sheet)
    for col, label in enumerate(labels):
        pen.text((pad + col * (tw + pad), 2), label, font=FONT_BTN, fill=(40, 32, 28))
    for row, images in enumerate(stills):
        y = 22 + row * (th + 22)
        pen.text((pad, y), CAST[row][1], font=FONT, fill=(40, 32, 28))
        for col, image in enumerate(images):
            sheet.paste(image.resize((tw, th), Image.NEAREST), (pad + col * (tw + pad), y + 14))
    path = OUT / "scenes.png"
    sheet.save(path)
    print("wrote", path)


if __name__ == "__main__":
    main()
