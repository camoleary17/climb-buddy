# Climb Buddy chalk-bag case

3D-printed case for the M5Stack Core2, shaped like a slightly oversized chalk bag.

## Design brief (locked)

| Decision | Choice |
| --- | --- |
| Shape | Roundish chalk bag, flat bottom for desks |
| Size | Cute / conversation-starting; still handheld |
| Carry | Carabiner loop |
| Durability | Gym chalk, sweat, mat drops |
| Screen | Raised protective lip |
| Bezel buttons | Covered (use on-screen UI) |
| Power / RST | Reachable with case closed |
| USB-C | Hinged door / flap |
| Assembly | Snap-fit two-piece; removable but semi-permanent |
| Battery / SD | Stock Core2 battery; no SD access |
| Sound | Mesh holes |
| Finish | Smooth; small brand mark; neutral pastels |
| Skins | Removable colorway faceplate |
| Brand mark | Pixel buddy peeking from a chalk-bag cinch |
| Goal | Gift-ready; share STLs with friends |

Inspiration silhouette: Prana Originals chalk bag (round body, cinch top, loop).

## Parts

| File | What it is |
| --- | --- |
| `exports/front.stl` | Screen half with lip, mesh, logo recess, USB door seat |
| `exports/back.stl` | Back half with carabiner loop and snap sockets |
| `exports/usb-door.stl` | Hinged USB-C gate |
| `exports/colorway-skin.stl` | Snap-on pastel faceplate around the screen |
| `climb-buddy-chalk-bag.scad` | Parametric source — edit clearances here |

## Print settings (starting point)

- **Material:** PETG preferred for gym drops; PLA is fine for a desk gift prototype.
- **Layer height:** 0.2 mm
- **Perimeters:** 3+
- **Infill:** 25–35%
- **Supports:** Usually none if printed as exported; add supports under the carabiner loop if your slicer flags it.
- **Orientation:**
  - Front: screen face up (lip pointing up)
  - Back: outer back down, loop up
  - USB door / skin: flat face down

## Fit notes (no calipers yet)

Core2 body is documented as **54 × 54 × 16.5 mm**. This model uses **0.55 mm** clearance all around (`clearance` in the `.scad`).

Outer shape is a squat chalk-bag pouch (~116 mm wide × ~105 mm tall) with a wide circular mouth, rim, cinch liner, and belt loops — modeled after a classic round chalk bag (see `reference/prana-originals-chalk-bag.jpg`). The Core2 screen faces out through a rounded window on the front panel (same place a chalk-bag logo patch sits).


After the first print:

1. If the board is tight, raise `clearance` by 0.1 and re-export.
2. If it rattles, lower `clearance` by 0.1.
3. If snaps are too stiff/loose, tweak `snap_clearance`.
4. If USB / power / RST miss the openings, nudge `usb_y`, `power_y`, or `rst_x`.

## Assembly

1. Seat the Core2 in the **front** half — screen through the lipped window, USB toward the door.
2. Snap the **back** half on until the seam seats.
3. Drop a short filament stub (~1.75 mm) or a 1.75 mm pin through the USB door knuckles to hinge it.
4. Optional: clip on a **colorway skin** in a second pastel filament.
5. Clip a carabiner through the top loop. Suggested: small aluminum biners in the 3–5 kN accessory range (ornamental load only — this loop is not climbing gear).

## Sharing

Friends only need the files in `exports/`. Send the `.scad` too if they want to tweak fit.

To rebuild STLs after edits:

```bash
openscad -o case/chalk-bag/exports/front.stl -D 'part="front"' case/chalk-bag/climb-buddy-chalk-bag.scad
openscad -o case/chalk-bag/exports/back.stl -D 'part="back"' case/chalk-bag/climb-buddy-chalk-bag.scad
openscad -o case/chalk-bag/exports/usb-door.stl -D 'part="usb_door"' case/chalk-bag/climb-buddy-chalk-bag.scad
openscad -o case/chalk-bag/exports/colorway-skin.stl -D 'part="skin"' case/chalk-bag/climb-buddy-chalk-bag.scad
```
