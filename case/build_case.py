# Climb-buddy case, Blender prototype.
#
# Round chalk-bag body (photo 4) with a low black pleated cap (photo 3),
# slightly larger rear loops, the full Core2 screen, and the real ports.
# The Core2 drops in through the top, then the lid seats on the rim.
#
#   blender --background --python case/build_case.py
#
# Units are millimeters. Origin is the Core2 center.
# Facing the screen, the right side is -X (speaker) and the left side is +X
# (USB-C and power). +Y is out of the screen. +Z is up toward the lid.

import math
import os

import bpy
import bmesh
from mathutils import Vector

ROOT = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(ROOT, "preview")

# The ball stays round. The front pole sits far enough ahead of the glass
# that the 54 mm board, plus a 3.2 mm wall, is inside the shell.
BALL_R = 76.0
FACE_Y = 13.0
CENTER = Vector((0.0, FACE_Y - BALL_R, -3.0))
WALL = 3.2
# Outer face of the flat base. High enough to sit, low enough that the ball stays round.
BASE_Z = -63.0

BOARD = (54.0, 16.5, 54.0)  # x, depth (y), z
WINDOW = (44.2, 33.4)  # full lit area, plus a little for a 0.4 mm nozzle
MOUTH_R = 38.0

BODY_COLOR = (0.83, 0.74, 0.66, 1)
LID_COLOR = (0.015, 0.015, 0.016, 1)
SCREEN_COLOR = (0.35, 0.82, 0.92, 1)


def reset_scene():
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete()
    for block in (bpy.data.meshes, bpy.data.materials, bpy.data.lights, bpy.data.cameras):
        for item in list(block):
            if item.users == 0:
                block.remove(item)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 0.001
    scene.unit_settings.length_unit = "MILLIMETERS"
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.look = "AgX - Medium High Contrast"
    scene.render.resolution_x = 1400
    scene.render.resolution_y = 1000
    scene.render.film_transparent = False
    scene.render.engine = "BLENDER_EEVEE"
    scene.eevee.taa_render_samples = 48
    scene.eevee.use_soft_shadows = True
    world = scene.world or bpy.data.worlds.new("World")
    scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes["Background"]
    bg.inputs[0].default_value = (0.90, 0.88, 0.85, 1)
    bg.inputs[1].default_value = 0.9


def material(name, color, rough=0.5, emission=0.0):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = color
    bsdf.inputs["Roughness"].default_value = rough
    if emission and "Emission Color" in bsdf.inputs:
        bsdf.inputs["Emission Color"].default_value = color
        bsdf.inputs["Emission Strength"].default_value = emission
    elif emission and "Emission" in bsdf.inputs:
        bsdf.inputs["Emission"].default_value = color
        bsdf.inputs["Emission Strength"].default_value = emission
    return mat


def assign(obj, mat):
    obj.data.materials.clear()
    obj.data.materials.append(mat)
    return obj


def shade(obj):
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.shade_smooth()
    obj.select_set(False)
    mesh = obj.data
    if hasattr(mesh, "use_auto_smooth"):
        mesh.use_auto_smooth = True
        mesh.auto_smooth_angle = math.radians(55)


def apply_mod(obj, name):
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.modifier_apply(modifier=name)


def rounded_box(name, sx, sy, sz, radius, loc):
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc)
    obj = bpy.context.active_object
    obj.name = name
    obj.scale = (sx, sy, sz)
    bpy.ops.object.transform_apply(scale=True)
    bevel = obj.modifiers.new("bevel", "BEVEL")
    bevel.width = radius
    bevel.segments = 5
    bevel.limit_method = "ANGLE"
    bevel.angle_limit = math.radians(40)
    apply_mod(obj, "bevel")
    return obj


def difference(target, cutter):
    mod = target.modifiers.new("cut", "BOOLEAN")
    mod.operation = "DIFFERENCE"
    mod.object = cutter
    mod.solver = "EXACT"
    apply_mod(target, "cut")
    bpy.data.objects.remove(cutter, do_unlink=True)


def union(target, piece):
    mod = target.modifiers.new("add", "BOOLEAN")
    mod.operation = "UNION"
    mod.object = piece
    mod.solver = "EXACT"
    apply_mod(target, "add")
    bpy.data.objects.remove(piece, do_unlink=True)


def build_body():
    bpy.ops.mesh.primitive_uv_sphere_add(
        radius=BALL_R,
        location=CENTER,
        segments=96,
        ring_count=64,
    )
    body = bpy.context.active_object
    body.name = "Body"
    shade(body)

    # Flat base, cut before the shell so the floor is solid plastic.
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0.0, CENTER.y, BASE_Z - 100.0))
    base_cut = bpy.context.active_object
    base_cut.scale = (220.0, 220.0, 200.0)
    bpy.ops.object.transform_apply(scale=True)
    difference(body, base_cut)

    shell = body.modifiers.new("shell", "SOLIDIFY")
    shell.thickness = WALL
    shell.offset = -1.0
    shell.use_even_offset = True
    apply_mod(body, "shell")

    # Screen. A shallow outer chamfer, then the real opening.
    chamfer = rounded_box(
        "window_chamfer",
        WINDOW[0] + 5.0,
        8.0,
        WINDOW[1] + 4.2,
        7.0,
        (0, FACE_Y - 1.2, 0.4),
    )
    opening = rounded_box(
        "window",
        WINDOW[0],
        FACE_Y + 16,
        WINDOW[1],
        6.2,
        (0, 4.0, 0.4),
    )
    difference(body, chamfer)
    difference(body, opening)

    # The sphere comes back at the board corners. Trim only the inside there
    # so the 54 mm Core2 sits in open air and the outside stays round.
    # Front face stops before the outer shell, and the bevel is tiny so the
    # cutter still covers the Core2's front corners.
    pocket = rounded_box("board_pocket", 54.8, 18.8, 54.8, 0.4, (0.0, -8.5, 0.0))
    difference(body, pocket)

    # Top mouth, centered on the ball so the rim is round.
    bpy.ops.mesh.primitive_cylinder_add(
        radius=MOUTH_R,
        depth=70,
        location=CENTER + Vector((0, 0, BALL_R * 0.55)),
        vertices=80,
    )
    mouth = bpy.context.active_object
    difference(body, mouth)

    # Real ports. Cutters are long so they reach the shell.
    # Left side of the front view is +X: USB-C slot and the power button.
    usb = rounded_box("usb", 90, 4.8, 11.2, 2.2, (30, -8.22, 0.05))
    difference(body, usb)
    bpy.ops.mesh.primitive_cylinder_add(
        radius=4.6,
        depth=90,
        location=(30, -8.75, -13.07),
        rotation=(0, math.radians(90), 0),
        vertices=40,
    )
    difference(body, bpy.context.active_object)

    # Speaker grille on the right side of the front view.
    for iz in range(5):
        for iy in range(3):
            z = -12.0 + iz * 3.5
            y = -11.2 + iy * 3.3
            bpy.ops.mesh.primitive_cylinder_add(
                radius=1.05,
                depth=80,
                location=(-30, y, z),
                rotation=(0, math.radians(90), 0),
                vertices=16,
            )
            difference(body, bpy.context.active_object)

    # Reset, on the bottom edge of the board, speaker side.
    bpy.ops.mesh.primitive_cylinder_add(
        radius=2.5,
        depth=90,
        location=(-13.95, -8.75, -40),
        vertices=24,
    )
    difference(body, bpy.context.active_object)

    # Two cord loops on the upper sides, just outside the lid, like photo 4.
    # Hole faces out. The inner half of the ring is buried in the shell.
    for sign in (-1.0, 1.0):
        direction = Vector((sign * 0.64, -0.26, 0.72)).normalized()
        surface = CENTER + direction * BALL_R
        outward = Vector((direction.x, direction.y, 0.0)).normalized()
        bpy.ops.mesh.primitive_torus_add(
            major_radius=7.4,
            minor_radius=1.7,
            major_segments=40,
            minor_segments=14,
            location=surface + outward * 3.6 + Vector((0.0, 0.0, -4.2)),
        )
        loop = bpy.context.active_object
        loop.rotation_euler = outward.to_track_quat("Z", "Y").to_euler()
        union(body, loop)

    assign(body, material("Beige", BODY_COLOR, 0.48))
    shade(body)
    return body


def build_lid():
    """Low black cap. Radial pleats fade out at the center and at the lip."""
    rim_z = CENTER.z + math.sqrt(BALL_R * BALL_R - MOUTH_R * MOUTH_R) - 1.5
    pleats = 18
    segs = pleats * 8
    rings = 16
    skirt_drop = 8.0
    dome = 6.5
    lip_r = MOUTH_R + 7.0

    bm = bmesh.new()
    rows = []
    center = bm.verts.new((0.0, CENTER.y, rim_z + dome))
    for i in range(1, rings):
        t = i / (rings - 1)
        row = []
        for j in range(segs):
            ang = j / segs * math.tau
            env = math.sin(t * math.pi) ** 1.15
            wave = math.cos(pleats * ang)
            rad = lip_r * (t ** 0.92)
            rad += 2.2 * wave * env
            z = rim_z + dome * math.cos(t * math.pi / 2.0)
            z -= 1.1 * env * (1.0 - wave) * 0.5
            x = rad * math.cos(ang)
            y = CENTER.y + rad * math.sin(ang)
            row.append(bm.verts.new((x, y, z)))
        rows.append(row)
    for j in range(segs):
        j2 = (j + 1) % segs
        bm.faces.new((center, rows[0][j], rows[0][j2]))
    for i in range(len(rows) - 1):
        for j in range(segs):
            j2 = (j + 1) % segs
            bm.faces.new((rows[i][j], rows[i][j2], rows[i + 1][j2], rows[i + 1][j]))

    # Skirt: outer lip, down the shoulder, then back up inside.
    outer = rows[-1]
    lip = []
    hem = []
    inner = []
    for j, v in enumerate(outer):
        ang = j / segs * math.tau
        direction = Vector((math.cos(ang), math.sin(ang), 0))
        lip.append(bm.verts.new(v.co + direction * 1.6 + Vector((0, 0, -1.2))))
        hem.append(
            bm.verts.new(
                Vector((CENTER.x, CENTER.y, rim_z - skirt_drop))
                + direction * (lip_r + 0.4)
            )
        )
        inner.append(
            bm.verts.new(
                Vector((CENTER.x, CENTER.y, rim_z - 1.0))
                + direction * (MOUTH_R + 0.55)
            )
        )
    for j in range(segs):
        j2 = (j + 1) % segs
        bm.faces.new((outer[j], outer[j2], lip[j2], lip[j]))
        bm.faces.new((lip[j], lip[j2], hem[j2], hem[j]))
        bm.faces.new((hem[j], hem[j2], inner[j2], inner[j]))

    bm.normal_update()
    mesh = bpy.data.meshes.new("Lid")
    bm.to_mesh(mesh)
    bm.free()
    lid = bpy.data.objects.new("Lid", mesh)
    bpy.context.collection.objects.link(lid)
    solid = lid.modifiers.new("thick", "SOLIDIFY")
    solid.thickness = 2.2
    solid.offset = 0.0
    apply_mod(lid, "thick")
    assign(lid, material("Black", LID_COLOR, 0.72))
    shade(lid)
    return lid


def build_screen():
    card = rounded_box("Screen", 40.8, 0.8, 30.6, 0.15, (0.15, 0.35, 0.2))
    assign(card, material("Glow", SCREEN_COLOR, 0.25, emission=2.2))
    shade(card)
    return card


def build_core2():
    board = rounded_box("Core2", BOARD[0], BOARD[1], BOARD[2], 5.0, (0, -BOARD[1] / 2, 0))
    mat = material("Core2", (0.08, 0.08, 0.09, 1), 0.35)
    mat.diffuse_color = (0.08, 0.08, 0.09, 0.25)
    mat.blend_method = "BLEND" if hasattr(mat, "blend_method") else "HASHED"
    assign(board, mat)
    board.hide_render = True
    board.display_type = "WIRE"
    return board


def add_sun(name, energy, rot):
    light = bpy.data.lights.new(name, "SUN")
    light.energy = energy
    light.angle = math.radians(12)
    obj = bpy.data.objects.new(name, light)
    obj.rotation_euler = rot
    bpy.context.collection.objects.link(obj)


def add_camera(name, loc, target, lens=55):
    cam = bpy.data.cameras.new(name)
    cam.lens = lens
    cam.clip_start = 1.0
    cam.clip_end = 8000.0
    obj = bpy.data.objects.new(name, cam)
    obj.location = loc
    direction = (target - loc).normalized()
    # Camera looks along its local -Z. Local +Y is up, which stays stable
    # for both the horizontal shots and the top-down shot.
    obj.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
    bpy.context.collection.objects.link(obj)
    return obj


def report_mesh(obj):
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    bad = sum(1 for edge in bm.edges if not edge.is_manifold)
    print(f"MESH {obj.name}: verts {len(bm.verts)} nonmanifold {bad}")
    bm.free()


def report_fit(body):
    """Print how far the Core2 sits inside the shell. Negative is inside."""
    samples = [
        ("glass center", Vector((0, 0.2, 0))),
        ("window corner", Vector((21, 0.2, 15))),
        ("board corner", Vector((25.5, 0.1, 25.5))),
        ("board corner low", Vector((25.5, 0.1, -25.5))),
        ("board back corner", Vector((25.5, -16.4, 25.5))),
        ("usb", Vector((27, -8.2, 0))),
    ]
    print("FIT (positive is open air, negative is inside the plastic)")
    inv = body.matrix_world.inverted()
    for name, point in samples:
        local = inv @ point
        hit, loc, normal, _idx = body.closest_point_on_mesh(local)
        if not hit:
            print(f"  {name}: no hit")
            continue
        # normal is in object space
        signed = (local - loc).dot(normal)
        print(f"  {name}: {signed:+.2f} mm")


def render_all(target):
    os.makedirs(OUT, exist_ok=True)
    scene = bpy.context.scene
    # Offsets from the ball center. Far enough that a 55 mm lens holds the whole bag.
    shots = {
        "front": Vector((0, 520, 8)),
        "three": Vector((300, 340, 170)),
        "side": Vector((520, 40, 30)),
        "back": Vector((0, -540, 40)),
        "rear": Vector((-260, -400, 180)),
        "top": Vector((0, -40, 540)),
    }
    for name, loc in shots.items():
        cam = add_camera(name, CENTER + loc, target, lens=55)
        scene.camera = cam
        scene.render.filepath = os.path.join(OUT, name + ".png")
        bpy.ops.render.render(write_still=True)
        print("rendered", scene.render.filepath)


def main():
    reset_scene()
    add_sun("Key", 3.2, (math.radians(52), math.radians(-8), math.radians(32)))
    add_sun("Fill", 1.6, (math.radians(72), math.radians(18), math.radians(-150)))
    body = build_body()
    lid = build_lid()
    build_screen()
    build_core2()
    report_mesh(body)
    report_mesh(lid)
    report_fit(body)
    render_all(CENTER)
    blend = os.path.join(ROOT, "climb-buddy-case.blend")
    bpy.ops.wm.save_as_mainfile(filepath=blend)
    print("saved", blend)


if __name__ == "__main__":
    main()
