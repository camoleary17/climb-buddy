# Climb Buddy chalk-bag case

A chalk-bag case for the M5Stack Core2. The model is built in Blender. The `.stl` files in `exports/` open in a slicer (PrusaSlicer, Bambu Studio, OrcaSlicer, Cura, or whatever your printer uses).

The shape reference is the prAna Originals chalk bag. The photos in `reference/` are the silhouette: a round body, a short cuff, and two loops on the upper rim for the belt.

- `reference/prana-striped-side.png`
- `reference/prana-back-loops.png`
- `reference/prana-top.png`
- `reference/prana-worn-striped.png`
- `reference/prana-worn-back.png`
- `reference/prana-front-pink.jpg`
- `reference/prana-side-pink.jpg`
- `reference/prana-front-mustard.jpg`
- `reference/prana-worn.jpg`
- `reference/prana-originals-chalk-bag.jpg` is the product page the earlier link pointed at.

## What was decided

These are the answers from the case design questions. Nothing else is locked.

1. It lives with a chalk bag, a larger chalk bag or bucket, on a harness, or on a desk or workout area at home.
2. It has to survive chalk, sweat, and drops onto mats.
3. Carabiner through a loop.
4. Small enough to hold, big enough that it does not get lost at the gym or at home.
5. A slightly larger cute chalk bag, with a little extra bulk so it starts a conversation.
6. Roundish classic chalk bag, with a slightly flattened bottom so it sits on a desk or table. Shape reference: the prAna Originals chalk bag.
7. The opening can be a real hinge for charging or any other port that needs to be reached.
8. Slightly smooth, with a possible small brand mark. There was no logo yet.
9. Three logo ideas, Tamagotchi-style. The one to start with is **2, pixel buddy in a bag**: a tiny face peeking from a chalk-bag cinch.
10. Neutral pastels. First prints can be whatever filament is around.
11. Protective raised lip over the screen.
12. The three bezel buttons can be covered.
13. No grip preference for handedness.
14. Mesh holes for the speaker.
15. Power and reset have to be reachable with the case closed.
16. USB-C covered by a flap or a hinge gate.
17. Semi-permanent once it is assembled, but easy to take apart.
18. Stock Core2 battery only.
19. No SD slot for now.
20. No printer preference.
21. Snap-fit, two pieces.
22. No calipers yet.
23. Whatever file friends with printers can open most easily. That is the STL.
24. Finish-ready to gift.
25. Colorway skins, yes.
26. Flat bottom, and a flat on the back, so it sits on a desk.
27. Carabiner noted with the parts.
28. The prAna photo and link are the shape reference.

Later passes on the model: the body is a round ball with a short cuff, not a straight-sided pot. The pixel mark is left off. The screen face is a flat plane on the Core2 bezel, with the glass cut out and the buttons covered. The lower front stays on that same plane, flush with the bezel. Two rounded loops sit on the upper rim so a strap can pass through both. A thin domed layer covers the mouth, like a pile of chalk, so the hollow stays hidden.

## Parts

| File | What it is |
| --- | --- |
| `build_case.py` | Rebuilds the model in Blender |
| `climb-buddy-chalk-bag.blend` | The model, open this to keep sculpting |
| `exports/front.stl` | Front half, with the flush screen face, speaker mesh, power hole, reset hole, USB hinge, and half of the chalk cover |
| `exports/back.stl` | Back half, with the flat bottom, two rounded rim loops, and half of the chalk cover |
| `exports/usb-door.stl` | Hinged cover for the USB-C port |
| `exports/colorway-skin.stl` | Thin frame that sits on the flat bezel, for a second filament |

The cinch stays the rim of the bag. A thin pile of chalk covers the mouth. The hinge from the answers is the USB gate, not a lid on the mouth.

The two loops share the weight of the case when it is clipped to a bag. They are not a climbing anchor and they will not hold a fall.

## Rebuild

```bash
blender --background --python case/chalk-bag/build_case.py
```

That rewrites the blend file, the STLs, and the previews.

## Print

No filament was chosen. PLA is fine for a first gift print. PETG takes chalk and mat drops better.

- Layer height 0.2 mm
- 3 perimeters
- 25% infill or more
- Front: seam face down on the bed, screen facing up
- Back: flat bottom down. The two rim loops may want support
- USB door and skin: flat face down
- Hinge pin: a short piece of 1.75 mm filament through the knuckles

The board pocket is the Core2 body, 54 × 54 × 16.5 mm, with 0.5 mm of room on each side. There are no calipers yet, so the first print is the fit check. If the board is tight or loose, say so and the pocket changes in `build_case.py`.

## Assembly

1. Set the Core2 in the front half. The flat face sits on the bezel, the glass shows through the opening, and the buttons stay covered. Facing the screen, the USB door is on the left and the speaker mesh is on the right, same as the board standing upright.
2. Snap the back half on until the seam sits down.
3. Pin the USB door with a filament stub.
4. Lay the colorway skin on the flat bezel if you printed one.
5. Clip a small carabiner through the two loops. A strap can pass through both so they share the weight.
