#!/usr/bin/env python3
"""Draw PNG and GIF previews of each climber's scene.

This mirrors the numbers in the *_scene.h files so the pictures match the
sketch. It is only for previews. The board runs the C++ tabs, not this file.
"""

import re
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
SKETCH = ROOT / "climb-buddy"
OUT = ROOT / "sprites" / "previews"
FONT = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 16)
FONT_SM = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 12)

SCALE = 3
SPRITE = 96
SCENE_H = 192
W, H = 320, 240
LOW = 180
HIGH = 108
BUTTON_Y = 192
SAD, OKAY, HAPPY = 0, 1, 2
FRAME_SAD, FRAME_OKAY, FRAME_HAPPY, FRAME_CELEBRATE = 0, 2, 4, 6


def load_frames(path):
    text = path.read_text()
    frames = []
    for block in re.findall(r"\{([^{}]+)\}", text):
        vals = [int(v, 16) for v in re.findall(r"0x[0-9a-fA-F]+", block)]
        if len(vals) == 1024:
            frames.append(vals)
    if len(frames) != 8:
        raise SystemExit("%s has %d frames, expected 8" % (path, len(frames)))
    return frames


def mood_color(mood, happy, okay, sad):
    # Mood numbers match the sketch: SAD = 0, OKAY = 1, HAPPY = 2.
    # Do not index a (happy, okay, sad) tuple with that number.
    if mood == HAPPY:
        return happy
    if mood == OKAY:
        return okay
    return sad


def walk_x(now, step, span):
    trip = span * 2
    t = (now // step) % trip
    if t <= span:
        return t, False
    return trip - t, True


def mood_bob(mood, now):
    if mood == SAD:
        return 8
    if mood == HAPPY:
        return -6 if ((now // 110) & 1) else 0
    return -2 if ((now // 280) & 1) else 0


def hop_up(start, now, height, duration):
    t = now - start
    if t >= duration or t < 0:
        return 0, False
    half = max(1, duration // 2)
    if t < half:
        return t * height // half, True
    return (duration - t) * height // half, True


def climb_feet(from_feet, to_feet, start, now, duration):
    t = now - start
    if t >= duration:
        return from_feet, True
    move = max(1, duration * 7 // 10)
    if t >= move:
        return to_feet, False
    return from_feet + (to_feet - from_feet) * t // move, False


def idle_frame(mood, now):
    base, every = FRAME_SAD, 2400
    if mood == HAPPY:
        base, every = FRAME_HAPPY, 700
    elif mood == OKAY:
        base, every = FRAME_OKAY, 1400
    blink = (now % every) > every - 140
    return base + (1 if blink else 0)


def celebrate_frame(now):
    return FRAME_CELEBRATE + ((now // 110) & 1)


def new_image():
    return Image.new("RGB", (W, H), (28, 34, 44))


def rect(draw, x, y, w, h, color):
    if w <= 0 or h <= 0:
        return
    draw.rectangle([x, y, x + w - 1, y + h - 1], fill=color)


def ellipse(draw, x, y, rx, ry, color):
    draw.ellipse([x - rx, y - ry, x + rx, y + ry], fill=color)


def tri(draw, pts, color):
    draw.polygon(pts, fill=color)


def rounded(draw, x, y, w, h, r, color):
    draw.rounded_rectangle([x, y, x + w - 1, y + h - 1], radius=r, fill=color)


def line(draw, x0, y0, x1, y1, color):
    draw.line([x0, y0, x1, y1], fill=color)


def sun(draw, x, y, r):
    ellipse(draw, x, y, r, r, (255, 210, 64))


def cloud(draw, x, y):
    ellipse(draw, x, y, 18, 8, (244, 248, 252))
    ellipse(draw, x + 16, y + 2, 12, 7, (244, 248, 252))


def rain(draw, now):
    for i in range(28):
        x = (i * 37 + 9) % 320
        y = ((i * 48 + now // 4) % (SCENE_H + 20)) - 16
        line(draw, x, y, x - 4, y + 16, (62, 70, 82))
        line(draw, x + 1, y, x - 3, y + 16, (236, 242, 248))


def ledge(draw, x, y, w, top, face):
    rect(draw, x, y, w, 14, face)
    rect(draw, x, y, w, 4, top)
    rect(draw, x + 18, y - 3, 14, 3, top)
    if w > 80:
        rect(draw, x + w - 46, y - 3, 16, 3, top)


def blit(img, frame, x, y, flip):
    px = img.load()
    for py in range(32):
        for sx in range(32):
            src = (31 - sx) if flip else sx
            pix = frame[py * 32 + src]
            if ((pix >> 24) & 255) < 128:
                continue
            red, green, blue = pix & 255, (pix >> 8) & 255, (pix >> 16) & 255
            for dy in range(SCALE):
                for dx in range(SCALE):
                    xx = x + sx * SCALE + dx
                    yy = y + py * SCALE + dy
                    if 0 <= xx < W and 0 <= yy < H:
                        px[xx, yy] = (red, green, blue)


def hud(draw, mood, name, picking=False):
    rect(draw, 0, BUTTON_Y, W, H - BUTTON_Y, (28, 34, 44))
    ink = (244, 241, 234)
    if picking:
        return
    happiness = {SAD: 20, OKAY: 50, HAPPY: 80}[mood]
    label = "Happiness: %d" % happiness
    draw.rounded_rectangle([6, 4, 18 + len(label) * 12, 25], radius=4, fill=(28, 34, 44))
    draw.text((12, 6), label, font=FONT, fill=ink)
    draw.rounded_rectangle([W - 18 - len(name) * 12, 4, W - 6, 25], radius=4, fill=(28, 34, 44))
    draw.text((W - 12 - len(name) * 12, 6), name, font=FONT, fill=ink)
    draw.text((28, 208), "ATTEMPT", font=FONT, fill=ink)
    draw.text((210, 208), "SEND", font=FONT, fill=ink)


def paint(scene, mood, now, climbing=False, name=""):
    image = new_image()
    draw = ImageDraw.Draw(image)
    frame, fx, fy, flip = scene(draw, mood, now, climbing)
    if mood == SAD and not climbing:
        rain(draw, now)
    hud(draw, mood, name)
    return image, frame, fx, fy, flip


def finish(base, frames, mood, now, climbing, actor):
    image, frame_i, x, feet, flip = base
    blit(image, frames[frame_i], x, feet - SPRITE, flip)
    return image


# --- scenes: return frame index, x, feet, flip. Drawing happens on `draw`. ---

def dusty_scene(draw, mood, now, climbing):
    sky = mood_color(mood, (255, 196, 110), (214, 176, 130), (128, 128, 132))
    rect(draw, 0, 0, 320, 36, sky)
    if mood == HAPPY:
        sun(draw, 208, 18, 10)
    band_a = mood_color(mood, (214, 156, 90), (186, 142, 96), (140, 124, 104))
    band_b = mood_color(mood, (196, 132, 72), (168, 120, 78), (122, 108, 92))
    crack = mood_color(mood, (92, 58, 40), (84, 60, 48), (70, 64, 60))
    for i in range(7):
        rect(draw, 0, 36 + i * 23, 320, 23, band_a if (i & 1) else band_b)
    rect(draw, 0, HIGH - 6, 320, 6, crack)
    rect(draw, 0, LOW - 6, 320, 6, crack)
    rect(draw, 40, 40, 10, 6, crack)
    rect(draw, 220, 70, 16, 5, crack)
    rect(draw, 120, 130, 12, 5, crack)
    face_left = False
    x, feet = 80, LOW
    frame = idle_frame(mood, now)
    if climbing:
        duration = 480 if mood == HAPPY else 1000 if mood == SAD else 700
        feet, done = climb_feet(LOW, HIGH, 0, now, duration)
        x = 40 + (now // 30) % 10
        frame = celebrate_frame(now)
        if done:
            frame = idle_frame(mood, now)
    elif mood == SAD:
        x = 90
        feet = LOW + mood_bob(mood, now)
    else:
        step = 6 if mood == HAPPY else 16
        along, face_left = walk_x(now, step, 190)
        x = 8 + along
        feet = LOW + mood_bob(mood, now)
    return frame, x, feet, face_left


def kip_scene(draw, mood, now, climbing):
    sky = mood_color(mood, (126, 196, 234), (156, 182, 196), (116, 124, 132))
    rect(draw, 0, 0, 320, SCENE_H, sky)
    if mood == HAPPY:
        sun(draw, 274, 36, 16)
        cloud(draw, 40, 40)
        cloud(draw, 180, 28)
    elif mood == OKAY:
        cloud(draw, 60, 36)
    far = mood_color(mood, (150, 158, 168), (132, 138, 146), (104, 110, 116))
    near = mood_color(mood, (104, 112, 122), (92, 98, 108), (78, 82, 90))
    tri(draw, [(-20, 200), (110, 46), (230, 200)], far)
    tri(draw, [(70, 200), (200, 26), (360, 200)], near)
    if mood == HAPPY:
        tri(draw, [(176, 64), (200, 26), (226, 64)], (244, 248, 252))
    top = mood_color(mood, (168, 132, 84), (140, 116, 84), (110, 100, 84))
    face = mood_color(mood, (110, 84, 56), (96, 78, 56), (78, 68, 56))
    ledge(draw, 24, HIGH, 250, top, face)
    ledge(draw, 0, LOW, 320, top, face)
    face_left = False
    x, feet = 100, LOW
    frame = idle_frame(mood, now)
    if climbing:
        duration = 620 if mood == HAPPY else 1200 if mood == SAD else 860
        feet, done = climb_feet(LOW, HIGH, 0, now, duration)
        x = 70 + (HIGH - feet) // 2
        frame = celebrate_frame(now)
        if done:
            frame = idle_frame(mood, now)
    elif mood == SAD:
        x = 108
        feet = LOW + mood_bob(mood, now)
    else:
        step = 8 if mood == HAPPY else 20
        along, face_left = walk_x(now, step, 170)
        x = 16 + along
        feet = LOW + mood_bob(mood, now)
    return frame, x, feet, face_left


def crag_scene(draw, mood, now, climbing):
    sky = mood_color(mood, (150, 198, 214), (140, 170, 176), (120, 128, 124))
    rect(draw, 0, 0, 320, SCENE_H, sky)
    canopy = mood_color(mood, (46, 120, 58), (48, 100, 60), (48, 72, 56))
    ellipse(draw, 40, 36, 50, 28, canopy)
    ellipse(draw, 160, 24, 70, 26, canopy)
    ellipse(draw, 280, 40, 56, 30, canopy)
    rect(draw, 28, 40, 16, 150, (92, 64, 40))
    rect(draw, 250, 48, 18, 144, (92, 64, 40))
    rock = mood_color(mood, (120, 124, 118), (110, 112, 108), (96, 98, 96))
    moss = mood_color(mood, (70, 140, 64), (60, 110, 58), (54, 84, 56))
    ellipse(draw, 196, 128, 78, 52, rock)
    ellipse(draw, 180, 108, 36, 16, moss)
    ellipse(draw, 220, 116, 18, 10, moss)
    pad = mood_color(mood, (36, 104, 186), (40, 90, 150), (48, 70, 100))
    pad_top = mood_color(mood, (90, 160, 220), (80, 130, 180), (70, 100, 130))
    rect(draw, 16, LOW - 8, 288, 28, pad)
    rect(draw, 28, LOW - 2, 264, 10, pad_top)
    face_left = False
    x, feet = 70, LOW
    frame = idle_frame(mood, now)
    if climbing:
        duration = 700 if mood == HAPPY else 1300 if mood == SAD else 960
        feet, done = climb_feet(LOW, 118, 0, now, duration)
        x = 150
        frame = celebrate_frame(now)
        if done:
            frame = idle_frame(mood, now)
    elif mood == SAD:
        x = 78
        feet = LOW + mood_bob(mood, now)
    else:
        step = 14 if mood == HAPPY else 28
        along, face_left = walk_x(now, step, 120)
        roll = mood_bob(mood, now)
        if mood == HAPPY and ((now // 110) & 1):
            roll += 3
        x = 24 + along
        feet = LOW + roll
    return frame, x, feet, face_left


def vine(draw, x, y0, y1, mood, now):
    color = mood_color(mood, (36, 120, 48), (40, 96, 52), (40, 70, 48))
    amount = 6 if mood == HAPPY else 1 if mood == SAD else 3
    y = y0
    while y < y1:
        sway = 0
        if mood != SAD:
            sway = ((y // 6 + now // 80) % (amount * 2 + 1)) - amount
        rect(draw, x + sway, y, 4, 6, color)
        y += 6


def momo_scene(draw, mood, now, climbing):
    sky = mood_color(mood, (110, 200, 196), (120, 170, 168), (116, 128, 128))
    rect(draw, 0, 0, 320, SCENE_H, sky)
    leaf = mood_color(mood, (28, 110, 52), (32, 90, 52), (36, 70, 48))
    ellipse(draw, 30, 18, 40, 16, leaf)
    ellipse(draw, 120, 12, 50, 16, leaf)
    ellipse(draw, 230, 20, 46, 18, leaf)
    ellipse(draw, 300, 14, 36, 14, leaf)
    tower = mood_color(mood, (186, 184, 150), (160, 158, 136), (130, 130, 120))
    pocket = mood_color(mood, (120, 124, 100), (110, 112, 96), (90, 92, 84))
    rounded(draw, 188, 24, 92, 168, 10, tower)
    ellipse(draw, 214, 60, 8, 6, pocket)
    ellipse(draw, 246, 96, 10, 7, pocket)
    ellipse(draw, 220, 140, 8, 6, pocket)
    rect(draw, 0, HIGH - 8, 210, 8, (96, 62, 36))
    rect(draw, 20, LOW - 8, 250, 8, (96, 62, 36))
    vine(draw, 36, 8, LOW, mood, now)
    vine(draw, 250, 8, LOW, mood, now)
    face_left = False
    x, feet = 40, LOW
    frame = idle_frame(mood, now)
    if climbing:
        duration = 640 if mood == HAPPY else 1200 if mood == SAD else 900
        feet, done = climb_feet(LOW, HIGH, 0, now, duration)
        x = 150
        frame = celebrate_frame(now)
        if done:
            frame = idle_frame(mood, now)
    elif mood == SAD:
        x = 28
        feet = LOW + 6
    else:
        step = 7 if mood == HAPPY else 18
        span = 130
        along, face_left = walk_x(now, step, span)
        x = 16 + along
        mid = span // 2
        dist = abs(along - mid)
        lift = dist // (3 if mood == HAPPY else 5)
        feet = LOW - lift + (6 if mood == SAD else mood_bob(mood, now))
    return frame, x, feet, face_left


CAST = [
    ("dusty", "Dusty", dusty_scene, "dusty.h"),
    ("kip", "Kip", kip_scene, "kip.h"),
    ("crag", "Crag", crag_scene, "crag.h"),
    ("momo", "Momo", momo_scene, "momo.h"),
]


def render_one(scene, frames, mood, now, climbing, name):
    image = new_image()
    draw = ImageDraw.Draw(image)
    frame, x, feet, flip = scene(draw, mood, now, climbing)
    blit(image, frames[frame], x, feet - SPRITE, flip)
    if mood == SAD:
        rain(draw, now)
    hud(draw, mood, name)
    return image


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    thumbs = []
    for code, name, scene, header in CAST:
        frames = load_frames(SKETCH / header)
        stills = []
        # Sad open, sad blink, okay walk, happy walk, send on the way up and on top.
        shots = [
            ("sad", SAD, 200, False),
            ("okay", OKAY, 900, False),
            ("happy", HAPPY, 400, False),
            ("send", HAPPY, 500, True),
        ]
        for label, mood, now, climbing in shots:
            image = render_one(scene, frames, mood, now, climbing, name)
            path = OUT / ("%s-%s.png" % (code, label))
            image.save(path)
            stills.append(image)
            print("wrote", path)

        def gif_times(mood, climbing, count, step):
            images = []
            for i in range(count):
                now = 80 + i * step
                images.append(render_one(scene, frames, mood, now, climbing, name))
            gif_path = OUT / ("%s-%s.gif" % (code, "send" if climbing else ("happy" if mood == HAPPY else "okay" if mood == OKAY else "sad")))
            images[0].save(gif_path, save_all=True, append_images=images[1:], duration=140, loop=0, optimize=True)
            print("wrote", gif_path)

        gif_times(SAD, False, 8, 320)
        gif_times(OKAY, False, 8, 180)
        gif_times(HAPPY, False, 10, 120)
        gif_times(HAPPY, True, 8, 90)
        thumbs.append(stills)

    # Contact sheet: 4 climbers x sad, okay, happy, send.
    tw, th = 160, 120
    pad = 8
    label_h = 18
    sheet = Image.new("RGB", (pad + 4 * (tw + pad), label_h + pad + 4 * (th + label_h + 4)), (255, 252, 248))
    sheet_draw = ImageDraw.Draw(sheet)
    labels = ["sad", "okay", "happy", "send"]
    for col, label in enumerate(labels):
        sheet_draw.text((pad + col * (tw + pad), 2), label, font=FONT_SM, fill=(40, 32, 28))
    for row, stills in enumerate(thumbs):
        y = label_h + row * (th + label_h + 4)
        sheet_draw.text((pad, y), CAST[row][1], font=FONT_SM, fill=(40, 32, 28))
        for col, image in enumerate(stills):
            thumb = image.resize((tw, th), Image.NEAREST)
            x = pad + col * (tw + pad)
            sheet.paste(thumb, (x, y + label_h))
    sheet_path = OUT / "scenes.png"
    sheet.save(sheet_path)
    print("wrote", sheet_path)


if __name__ == "__main__":
    main()
