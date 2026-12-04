#!/usr/bin/env python3
"""Turn a PNG sprite sheet into the C file Piskel would export.

The sketch reads Piskel's C format (see climb-buddy/dusty.h). The easiest
way to change a climber is still Piskel's own Export > Others > C file.
Use this script if you already have a PNG strip instead.

Example:
  python3 tools/png_to_sprite.py sprites/dusty.png Dusty climb-buddy/dusty.h

The sheet must be 8 frames of 32x32, left to right, top to bottom.
Fully transparent pixels stay transparent. Use hard edges and at most
a handful of colors; the script does not smooth anything.
"""

import sys
from pathlib import Path

try:
    from PIL import Image
except ImportError:
    sys.exit("This script needs Pillow. Install it with: pip install pillow")

FRAME = 32
FRAME_COUNT = 8


def fail(message):
    sys.exit(message)


def load_frames(path):
    image = Image.open(path).convert("RGBA")
    if image.width % FRAME or image.height % FRAME:
        fail("Width and height need to be multiples of 32. Eight frames in one row is 256 by 32.")
    cols = image.width // FRAME
    rows = image.height // FRAME
    if cols * rows != FRAME_COUNT:
        fail("Need exactly 8 frames of 32x32. This image has %d." % (cols * rows))

    frames = []
    pixels = list(image.getdata())
    for frame_index in range(FRAME_COUNT):
        col = frame_index % cols
        row = frame_index // cols
        frame = []
        for y in range(FRAME):
            for x in range(FRAME):
                src_x = col * FRAME + x
                src_y = row * FRAME + y
                red, green, blue, alpha = pixels[src_y * image.width + src_x]
                if alpha < 16:
                    frame.append((0, 0, 0, 0))
                else:
                    frame.append((red, green, blue, 255))
        frames.append(frame)
    return frames


def hex_pixel(pixel):
    red, green, blue, alpha = pixel
    # Piskel writes 0xAABBGGRR.
    return "0x%02x%02x%02x%02x" % (alpha, blue, green, red)


def write_piskel(path, name, frames):
    if not name.isascii() or not name.isalnum() or not name[0].isalpha():
        fail("Use a sprite name of letters and numbers, starting with a letter. Example: Dusty")
    upper = name.upper()
    lower = name.lower()
    lines = [
        "#include <stdint.h>",
        "",
        "#define %s_FRAME_COUNT %d" % (upper, FRAME_COUNT),
        "#define %s_FRAME_WIDTH %d" % (upper, FRAME),
        "#define %s_FRAME_HEIGHT %d" % (upper, FRAME),
        "",
        '/* Piskel data for "%s" */' % lower,
        "",
        "static const uint32_t %s_data[%d][%d] = {" % (lower, FRAME_COUNT, FRAME * FRAME),
    ]
    for frame_index, pixels in enumerate(frames):
        lines.append("{")
        for y in range(FRAME):
            row = pixels[y * FRAME:(y + 1) * FRAME]
            chunk = ", ".join(hex_pixel(pixel) for pixel in row)
            if y != FRAME - 1:
                chunk += ","
            lines.append(chunk)
        lines.append("}," if frame_index != FRAME_COUNT - 1 else "}")
    lines.append("};")
    lines.append("")
    Path(path).write_text("\n".join(lines))


def main():
    if len(sys.argv) != 4:
        fail(
            "Usage: python3 tools/png_to_sprite.py sprites/dusty.png Dusty climb-buddy/dusty.h\n"
            "Frame order: sad, sad blink, okay, okay blink, happy, happy blink, "
            "celebrate, celebrate again."
        )
    png_path, name, out_path = sys.argv[1:]
    if not Path(png_path).is_file():
        fail("Could not find %s" % png_path)
    write_piskel(out_path, name, load_frames(png_path))
    print("Wrote %s" % out_path)
    print("If this climber is new, add one line to kCharacters in climb-buddy/characters.h.")


if __name__ == "__main__":
    main()
