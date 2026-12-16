# Climb Buddy chalk-bag case
#
# Source of truth for the Core2 case. Run with:
#   blender --background --python case/chalk-bag/build_case.py
#
# Units are millimeters. +Y is the screen side, +Z is up (bag mouth).
# The script writes climb-buddy-chalk-bag.blend, print-ready STLs, and previews.
#
# Shape and features follow Cameron's answers on the case-files chat:
# roundish prAna-style chalk bag, flat bottom, carabiner loop, raised screen lip,
# bezel covered, mesh holes, power and reset reachable closed, USB hinge gate,
# snap-fit two piece, stock battery, no SD door, small pixel-buddy mark,
# separate colorway skin.

import math
import os
import sys

import bmesh
import bpy
from mathutils import Vector


HERE = os.path.dirname(os.path.abspath(__file__))
SEGMENTS = 128

# Core2 v1.3 body is 54 x 54 x 16.5 mm, corners R5.
# 0.5 mm clearance per side. No calipers yet, so this is a starting fit.
CORE = 54.0
CORE_D = 16.5
CLEAR = 0.5
CAVITY_W = CORE + 2 * CLEAR
CAVITY_D = CORE_D + 2 * CLEAR + 0.3

SCREEN_W = 41.2
SCREEN_H = 31.0
SCREEN_R = 3.2
LIP = 1.8
LIP_T = 3.0

# Device sits in the chubby part of the pouch. Window is shifted up so the
# bezel buttons stay covered.
DEVICE_Z = 50.0
SCREEN_Z = DEVICE_Z + 6.5

# Screen patch. Only the glass is pulled flat.
PAD_FRONT_Y = 40.0
WALL = 2.6

CAVITY_FRONT_Y = PAD_FRONT_Y - WALL
CAVITY_BACK_Y = CAVITY_FRONT_Y - CAVITY_D
# Equator split. The cuff and the bottom are shared instead of a tab on the rim.
SEAM_Y = 0.0

# Facing the screen, image left is world +X. An upright Core2 has USB on the
# left and the speaker on the right, so USB is +X and the speaker is -X.
USB_SIGN = 1.0

# Round body, like the prAna bag, with a short gathered collar on top.
# Radii are half width (x) and half depth (y). The belly stays full across
# the whole Core2 so the square does not show through the silhouette.
BELLY_RY = 50.0
# Just past an ellipse, so the body stays round in three-quarter view.
POUCH_N = 2.25
BAG_TOP = 106.0
# (z, radius_x, radius_y). One arc: round bottom, full belly, short collar.
POUCH_KEYS = [
    (0.0, 32.0, 24.0),
    (16.0, 48.0, 42.0),
    (34.0, 56.0, 49.0),
    (56.0, 57.0, 50.0),
    (78.0, 54.0, 47.0),
    (90.0, 42.0, 36.0),
    (98.0, 35.0, 30.0),
    (BAG_TOP, 38.0, 33.0),
]


def smoother(t):
    t = 0.0 if t < 0.0 else 1.0 if t > 1.0 else t
    return t * t * t * (t * (t * 6.0 - 15.0) + 10.0)


def lerp(a, b, t):
    return a + (b - a) * t


def bag_radii(z):
    """Outside of the pouch. One smooth curve, so the shell is not ribbed."""
    keys = POUCH_KEYS
    if z <= keys[0][0]:
        return keys[0][1], keys[0][2]
    if z >= keys[-1][0]:
        return keys[-1][1], keys[-1][2]
    for i in range(len(keys) - 1):
        if keys[i][0] <= z <= keys[i + 1][0]:
            i0 = max(0, i - 1)
            i1 = i
            i2 = i + 1
            i3 = min(len(keys) - 1, i + 2)
            span = keys[i2][0] - keys[i1][0]
            t = 0.0 if span <= 0 else (z - keys[i1][0]) / span

            def component(k):
                a, b, c, d = keys[i0][k], keys[i1][k], keys[i2][k], keys[i3][k]
                return 0.5 * (
                    (2.0 * b)
                    + (-a + c) * t
                    + (2.0 * a - 5.0 * b + 4.0 * c - d) * t * t
                    + (-a + 3.0 * b - 3.0 * c + d) * t * t * t
                )

            return max(component(1), 4.0), max(component(2), 4.0)
    return keys[-1][1], keys[-1][2]


def void_radii(z):
    """Inside of the pouch. Open through the cuff."""
    if z <= 5.0:
        return 14.0, 10.0
    rx, ry = bag_radii(z)
    mouth = BAG_TOP - 8.0
    gather = BAG_TOP - 18.0
    if z >= mouth:
        return 22.0, 19.0
    if z >= gather:
        t = smoother((z - gather) / (mouth - gather))
        return (
            lerp(max(rx - 5.2, 16.0), 22.0, t),
            lerp(max(ry - 5.2, 14.0), 19.0, t),
        )
    return max(rx - 5.2, 14.0), max(ry - 5.2, 12.0)


def pouch_xy(rx, ry, angle):
    """Soft superellipse. n=2 is a plain ellipse; a bit higher is a sewn panel."""
    c = math.cos(angle)
    s = math.sin(angle)
    power = 2.0 / POUCH_N
    return (
        rx * math.copysign(abs(c) ** power, c),
        ry * math.copysign(abs(s) ** power, s),
    )


def sample_profile(fn, z0, z1, step):
    samples = []
    z = z0
    while z < z1 - 1e-6:
        rx, ry = fn(z)
        samples.append((z, rx, ry))
        z += step
    rx, ry = fn(z1)
    samples.append((z1, rx, ry))
    return samples


def report_fit():
    """Shell in front of the board's front corners. Negative means it pokes out."""
    half = CAVITY_W / 2.0
    for z in (DEVICE_Z - CORE / 2.0, DEVICE_Z, DEVICE_Z + CORE / 2.0):
        rx, ry = bag_radii(z)
        ax = abs(half) / rx
        if ax >= 1.0:
            print(f"fit z={z:.1f} OUTSIDE width")
            continue
        y = ry * (1.0 - ax ** POUCH_N) ** (1.0 / POUCH_N)
        print(
            f"fit z={z:.1f} surface_y={y:.1f} "
            f"past_cavity={y - CAVITY_FRONT_Y:.1f} side_margin={rx - half:.1f}"
        )


def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 0.001
    scene.unit_settings.length_unit = "MILLIMETERS"


def mesh_object(name, bm):
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    bpy.context.collection.objects.link(ob)
    return ob


def orient_outward(bm):
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    face = max(bm.faces, key=lambda f: f.calc_center_median().y)
    if face.normal.y < 0:
        bmesh.ops.reverse_faces(bm, faces=list(bm.faces))
    bm.normal_update()


def ellipse_solid(name, samples, cap_bottom=True, cap_top=True):
    bm = bmesh.new()
    rings = []
    for z, rx, ry in samples:
        ring = []
        for i in range(SEGMENTS):
            a = 2.0 * math.pi * i / SEGMENTS
            x, y = pouch_xy(rx, ry, a)
            ring.append(bm.verts.new((x, y, z)))
        rings.append(ring)
    for i in range(len(rings) - 1):
        for j in range(SEGMENTS):
            j2 = (j + 1) % SEGMENTS
            bm.faces.new((rings[i][j], rings[i][j2], rings[i + 1][j2], rings[i + 1][j]))
    if cap_bottom:
        c = bm.verts.new((0.0, 0.0, samples[0][0]))
        for j in range(SEGMENTS):
            j2 = (j + 1) % SEGMENTS
            bm.faces.new((c, rings[0][j], rings[0][j2]))
    if cap_top:
        c = bm.verts.new((0.0, 0.0, samples[-1][0]))
        for j in range(SEGMENTS):
            j2 = (j + 1) % SEGMENTS
            bm.faces.new((c, rings[-1][j2], rings[-1][j]))
    orient_outward(bm)
    return mesh_object(name, bm)


def cleanup(obj, dist=0.02):
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    bmesh.ops.remove_doubles(bm, verts=list(bm.verts), dist=dist)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    loose = [v for v in bm.verts if not v.link_faces]
    if loose:
        bmesh.ops.delete(bm, geom=loose, context="VERTS")
    bm.to_mesh(obj.data)
    bm.free()
    obj.data.update()


def report(obj, label):
    me = obj.data
    bm = bmesh.new()
    bm.from_mesh(me)
    boundary = sum(1 for e in bm.edges if e.is_boundary)
    non = sum(1 for e in bm.edges if not e.is_manifold)
    xs = [v.co.x for v in bm.verts]
    ys = [v.co.y for v in bm.verts]
    zs = [v.co.z for v in bm.verts]
    bm.free()
    print(
        f"{label}: verts={len(me.vertices)} faces={len(me.polygons)} "
        f"boundary_edges={boundary} nonmanifold_edges={non} "
        f"size=({max(xs)-min(xs):.1f} x {max(ys)-min(ys):.1f} x {max(zs)-min(zs):.1f}) "
        f"z=[{min(zs):.1f},{max(zs):.1f}]"
    )


def bool_apply(target, tool, operation):
    mod = target.modifiers.new(name="Bool", type="BOOLEAN")
    mod.operation = operation
    mod.solver = "EXACT"
    mod.object = tool
    bpy.context.view_layer.update()
    deps = bpy.context.evaluated_depsgraph_get()
    ev = target.evaluated_get(deps)
    new_mesh = bpy.data.meshes.new_from_object(ev, preserve_all_data_layers=False, depsgraph=deps)
    target.modifiers.clear()
    old = target.data
    target.data = new_mesh
    if old.users == 0:
        bpy.data.meshes.remove(old)
    if tool.name in bpy.data.objects:
        mesh = tool.data
        bpy.data.objects.remove(tool, do_unlink=True)
        if mesh.users == 0:
            bpy.data.meshes.remove(mesh)
    cleanup(target)
    return target


def cube(name, size, loc, radius=0.0):
    """Box centered on loc. size is full (x, y, z). radius rounds the XZ corners."""
    sx, sy, sz = size
    radius = min(radius, sx / 2 - 0.05, sz / 2 - 0.05)
    bm = bmesh.new()
    if radius <= 0.05:
        ring = [(-sx / 2, -sz / 2), (sx / 2, -sz / 2), (sx / 2, sz / 2), (-sx / 2, sz / 2)]
    else:
        hw, hh = sx / 2 - radius, sz / 2 - radius
        corners = [(-hw, -hh), (hw, -hh), (hw, hh), (-hw, hh)]
        starts = (math.pi, 1.5 * math.pi, 0.0, 0.5 * math.pi)
        ring = []
        steps = 6
        for (cx, cz), a0 in zip(corners, starts):
            for i in range(steps):
                a = a0 + (math.pi / 2) * (i / steps)
                ring.append((cx + radius * math.cos(a), cz + radius * math.sin(a)))
    y0, y1 = -sy / 2, sy / 2
    v0, v1 = [], []
    for x, z in ring:
        v0.append(bm.verts.new((x, y0, z)))
        v1.append(bm.verts.new((x, y1, z)))
    n = len(ring)
    for i in range(n):
        j = (i + 1) % n
        bm.faces.new((v0[i], v0[j], v1[j], v1[i]))
    bm.faces.new(list(reversed(v0)))
    bm.faces.new(list(v1))
    for v in bm.verts:
        v.co.x += loc[0]
        v.co.y += loc[1]
        v.co.z += loc[2]
    orient_outward(bm)
    return mesh_object(name, bm)


def cylinder(name, radius, depth, loc, axis="X"):
    rot = {
        "X": (0.0, math.pi / 2, 0.0),
        "Y": (math.pi / 2, 0.0, 0.0),
        "Z": (0.0, 0.0, 0.0),
    }[axis]
    bpy.ops.mesh.primitive_cylinder_add(
        radius=radius, depth=depth, location=loc, rotation=rot, vertices=24
    )
    ob = bpy.context.active_object
    ob.name = name
    return ob


def duplicate(obj, name):
    copy = obj.copy()
    copy.data = obj.data.copy()
    copy.name = name
    bpy.context.collection.objects.link(copy)
    return copy


def bisect_keep(obj, y, keep):
    """keep='front' retains y > plane. keep='back' retains y < plane."""
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    geom = list(bm.verts) + list(bm.edges) + list(bm.faces)
    bmesh.ops.bisect_plane(
        bm,
        geom=geom,
        plane_co=Vector((0.0, y, 0.0)),
        plane_no=Vector((0.0, 1.0, 0.0)),
        clear_inner=keep == "front",
        clear_outer=keep == "back",
    )
    bm.to_mesh(obj.data)
    bm.free()
    cleanup(obj)


def _seam_edges(bm, y):
    return [
        e
        for e in bm.edges
        if e.is_boundary and all(abs(v.co.y - y) < 0.35 for v in e.verts)
    ]


def _edge_faces_out(edge, cx, cz):
    """Outside wall faces away from the pouch axis. Inside wall faces toward it."""
    if not edge.link_faces:
        return True
    face = edge.link_faces[0]
    center = face.calc_center_median()
    radial = Vector((center.x - cx, 0.0, center.z - cz))
    if radial.length_squared < 1e-8:
        return True
    return face.normal.dot(radial) > 0.0


def partition_seam(edges):
    """Split the cut into the outside wall and the inside wall.

    The open mouth joins those walls into one loop, and the cuff is narrower
    than the belly, so radius alone mislabels the collar. Face direction does not.
    """
    verts = {v for e in edges for v in e.verts}
    cx = sum(v.co.x for v in verts) / len(verts)
    cz = sum(v.co.z for v in verts) / len(verts)
    outer, inner = [], []
    for edge in edges:
        if _edge_faces_out(edge, cx, cz):
            outer.append(edge)
        else:
            inner.append(edge)
    print(f"seam facing outer={len(outer)} inner={len(inner)}")
    return outer, inner, cx, cz


def _bridge(bm, edges, label):
    if len(edges) < 4:
        print(f"{label} bridge skipped, {len(edges)} edges")
        return
    try:
        bmesh.ops.bridge_loops(bm, edges=edges)
        print(f"{label} bridge ok, {len(edges)} edges")
    except Exception as exc:
        print(f"{label} bridge failed:", exc)


def cap_rim(obj, y):
    """Close the cut wall so the shell is solid, and leave the pouch opening open."""
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    edges = _seam_edges(bm, y)
    print(f"cap {obj.name}: {len(edges)} rim edges")
    if edges:
        outer, inner, _cx, _cz = partition_seam(edges)
        _bridge(bm, outer + inner, "rim")
    bm.to_mesh(obj.data)
    bm.free()
    cleanup(obj)


def extrude_skirt(obj, seam_y, depth):
    """Tongue on the inside of the cut. The outside edge stays on the seam.

    Which loop is the outside is decided per loop, not by a single radius cutoff.
    A tapered bag's outer seam is closer to the center at the foot and the cuff
    than the inner seam is at the belly, so a median split pulls the rim apart.
    """
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    edges = [
        e
        for e in bm.edges
        if e.is_boundary and all(abs(v.co.y - seam_y) < 0.25 for v in e.verts)
    ]
    if not edges:
        bm.free()
        raise RuntimeError("no seam loop to extrude")
    outer_edges, inner_edges, cx, cz = partition_seam(edges)
    if not inner_edges:
        bm.to_mesh(obj.data)
        bm.free()
        cap_rim(obj, seam_y)
        return

    geom = bmesh.ops.extrude_edge_only(bm, edges=inner_edges)["geom"]
    new_verts = [g for g in geom if isinstance(g, bmesh.types.BMVert)]
    for vert in new_verts:
        dx, dz = vert.co.x - cx, vert.co.z - cz
        radius = math.hypot(dx, dz)
        if radius > 1e-4:
            scale = max(radius - 0.55, 0.4) / radius
            vert.co.x = cx + dx * scale
            vert.co.z = cz + dz * scale
        vert.co.y = seam_y - depth
        ang = math.atan2(dz, dx)
        for target in (0.0, math.pi / 2, math.pi, -math.pi / 2):
            delta = abs((ang - target + math.pi) % (2 * math.pi) - math.pi)
            if delta < 0.16:
                vert.co.x += math.cos(ang) * 0.8
                vert.co.z += math.sin(ang) * 0.8
    new_set = set(new_verts)
    end_edges = [
        e
        for e in bm.edges
        if e.is_boundary
        and (
            all(v in new_set for v in e.verts)
            or all(abs(v.co.y - seam_y) < 0.3 and v not in new_set for v in e.verts)
        )
    ]
    _bridge(bm, end_edges, "skirt")
    bm.to_mesh(obj.data)
    bm.free()
    cleanup(obj)


def assign(obj, mat):
    if obj.data.materials:
        obj.data.materials[0] = mat
    else:
        obj.data.materials.append(mat)


def make_material(name, color, rough=0.52, emit=0.0):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = (*color, 1.0)
    bsdf.inputs["Roughness"].default_value = rough
    if emit and "Emission Color" in bsdf.inputs:
        bsdf.inputs["Emission Color"].default_value = (*color, 1.0)
        bsdf.inputs["Emission Strength"].default_value = emit
    elif emit and "Emission" in bsdf.inputs:
        bsdf.inputs["Emission"].default_value = (*color, 1.0)
        bsdf.inputs["Emission Strength"].default_value = emit
    return mat


def pixel_mark():
    """Tiny face peeking from the cinch. Option 2, pixel buddy in a bag."""
    # 7 wide, origin top-left. 1 = raised pixel.
    rows = [
        "0100010",
        "0100010",
        "0000000",
        "1000001",
        "0111110",
    ]
    pix = 2.05
    bm = bmesh.new()
    z0 = 88.0
    x0 = -3.5 * pix
    for r, row in enumerate(rows):
        for c, ch in enumerate(row):
            if ch != "1":
                continue
            x = x0 + c * pix
            z = z0 - r * pix
            _rx, ry = bag_radii(z)
            geom = bmesh.ops.create_cube(bm, size=1.0)
            for v in geom["verts"]:
                v.co.x = x + v.co.x * (pix * 0.86)
                v.co.y = ry + 0.35 + (v.co.y + 0.5) * 1.7
                v.co.z = z + v.co.z * (pix * 0.86)
    return mesh_object("Logo", bm)


def speaker_cutter():
    """Mesh on the Core2's right side. Facing the screen, that is world -X."""
    parts = []
    for row in range(4):
        for col in range(6):
            parts.append(
                cylinder(
                    f"Spk_{row}_{col}",
                    radius=0.85,
                    depth=80.0,
                    loc=(
                        -USB_SIGN * 28.0,
                        CAVITY_FRONT_Y - 6.0 + (row - 1.5) * 3.0,
                        DEVICE_Z + 4.0 + (col - 2.5) * 3.0,
                    ),
                    axis="X",
                )
            )
    return join(parts, "SpeakerHoles")


def join(objects, name):
    bpy.ops.object.select_all(action="DESELECT")
    for ob in objects:
        ob.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    bpy.ops.object.join()
    objects[0].name = name
    return objects[0]


def _feather(e):
    if e > 1.5:
        return None
    if e <= 0.7:
        return 1.0
    u = (e - 0.7) / 0.8
    t = 1.0 - u
    return t * t * (3.0 - 2.0 * t)


def flatten_patch(obj):
    """Flatten just the glass so the window is not a deep well in the ball."""
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    # Large enough that the whole screen, corners included, lands on the plane.
    rx, rz = 32.0, 24.0
    for v in bm.verts:
        if v.co.y < PAD_FRONT_Y - 2.0:
            continue
        t = _feather(math.hypot(v.co.x / rx, (v.co.z - SCREEN_Z) / rz))
        if t is None:
            continue
        v.co.y = v.co.y * (1.0 - t) + PAD_FRONT_Y * t
    bm.to_mesh(obj.data)
    bm.free()
    cleanup(obj, dist=0.01)


def flatten_back(obj):
    """Shave a few millimetres off the mid-back. Deeper than that opens a hole."""
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    plane = -(BELLY_RY - 2.6)
    rx, rz = 22.0, 24.0
    for v in bm.verts:
        if v.co.z < 28.0 or v.co.z > 82.0 or v.co.y > plane:
            continue
        t = _feather(math.hypot(v.co.x / rx, (v.co.z - DEVICE_Z) / rz))
        if t is None:
            continue
        v.co.y = v.co.y * (1.0 - t) + plane * t
    bm.to_mesh(obj.data)
    bm.free()
    cleanup(obj, dist=0.01)


def build_shell():
    report_fit()
    bag = ellipse_solid("Bag", sample_profile(bag_radii, 0.0, BAG_TOP, 1.3))
    report(bag, "outer")
    flatten_patch(bag)
    flatten_back(bag)
    report(bag, "flat patch")

    # Loop sits on the back of the cuff, clear of the front/back seam.
    _cuff_rx, cuff_ry = bag_radii(BAG_TOP - 4.0)
    loop = bpy.ops.mesh.primitive_torus_add(
        major_radius=6.0,
        minor_radius=2.0,
        major_segments=48,
        minor_segments=16,
        location=(0.0, -(cuff_ry + 1.6), BAG_TOP - 4.0),
        rotation=(0.0, math.pi / 2, 0.0),
    )
    loop = bpy.context.active_object
    loop.name = "Loop"
    bag = bool_apply(bag, loop, "UNION")

    logo = pixel_mark()
    bag = bool_apply(bag, logo, "UNION")
    report(bag, "with details")

    void = ellipse_solid("Void", sample_profile(void_radii, 5.0, 160.0, 1.8))
    # Keep the screen wall, but let the hollow meet the board pocket.
    clip = cube("VoidClip", (240, 100, 320), (0.0, CAVITY_FRONT_Y + 49.2, 70.0))
    void = bool_apply(void, clip, "DIFFERENCE")
    bag = bool_apply(bag, void, "DIFFERENCE")
    report(bag, "hollow")

    lip_outer = cube(
        "LipOuter",
        (SCREEN_W + 2 * LIP_T, LIP + 8.0, SCREEN_H + 2 * LIP_T),
        (0.0, PAD_FRONT_Y + LIP / 2 - 2.5, SCREEN_Z),
        radius=SCREEN_R + 1.4,
    )
    lip_inner = cube(
        "LipInner",
        (SCREEN_W + 0.6, LIP + 14.0, SCREEN_H + 0.6),
        (0.0, PAD_FRONT_Y + LIP / 2 - 2.5, SCREEN_Z),
        radius=SCREEN_R,
    )
    bag = bool_apply(bag, lip_outer, "UNION")
    bag = bool_apply(bag, lip_inner, "DIFFERENCE")

    window = cube(
        "Window",
        (SCREEN_W, 40.0, SCREEN_H),
        (0.0, PAD_FRONT_Y - 4.0, SCREEN_Z),
        radius=SCREEN_R,
    )
    bag = bool_apply(bag, window, "DIFFERENCE")

    cavity = cube(
        "Cavity",
        (CAVITY_W, CAVITY_D + 1.2, CAVITY_W),
        (
            0.0,
            (CAVITY_FRONT_Y + CAVITY_BACK_Y) / 2 - 0.4,
            DEVICE_Z,
        ),
        radius=5.5,
    )
    bag = bool_apply(bag, cavity, "DIFFERENCE")
    report(bag, "cavity")

    # USB side is world +X: the left side when you face the screen.
    port_y = CAVITY_FRONT_Y - 8.0
    power = cylinder(
        "Power",
        radius=4.0,
        depth=90.0,
        loc=(USB_SIGN * 30.0, port_y, DEVICE_Z + 14.0),
        axis="X",
    )
    usb = cube(
        "UsbSlot",
        (90.0, 8.0, 12.0),
        (USB_SIGN * 30.0, port_y, DEVICE_Z - 6.0),
        radius=1.6,
    )
    # Bottom edge: reset.
    reset = cylinder(
        "Reset",
        radius=3.4,
        depth=70.0,
        loc=(6.0, CAVITY_FRONT_Y - 8.0, DEVICE_Z - 34.0),
        axis="Z",
    )
    bag = bool_apply(bag, power, "DIFFERENCE")
    bag = bool_apply(bag, usb, "DIFFERENCE")
    bag = bool_apply(bag, reset, "DIFFERENCE")

    holes = speaker_cutter()
    bag = bool_apply(bag, holes, "DIFFERENCE")
    report(bag, "ports")
    return bag


def surface_x(obj, y, z):
    origin = Vector((USB_SIGN * 180.0, y, z))
    direction = Vector((-USB_SIGN, 0.0, 0.0))
    hit, loc, _normal, _face = obj.ray_cast(origin, direction)
    if not hit:
        print(f"ray miss y={y:.1f} z={z:.1f}")
        return USB_SIGN * 48.0
    print(f"usb surface x={loc.x:.2f} at y={y:.1f} z={z:.1f}")
    return loc.x


def add_hinge(front):
    """Pin barrels on the outside of the USB wall."""
    y = CAVITY_FRONT_Y - 8.0
    x = surface_x(front, y, DEVICE_Z - 15.0)
    axis_x = x + USB_SIGN * 1.6
    barrels = []
    for i, z in enumerate((DEVICE_Z - 14.0, DEVICE_Z + 2.0)):
        barrels.append(
            cylinder(
                f"Barrel_{i}",
                radius=2.3,
                depth=3.0,
                loc=(axis_x, y, z),
                axis="Z",
            )
        )
    front = bool_apply(front, join(barrels, "Barrels"), "UNION")
    pin = cylinder(
        "PinClear",
        radius=1.05,
        depth=24.0,
        loc=(axis_x, y, DEVICE_Z - 6.0),
        axis="Z",
    )
    front = bool_apply(front, pin, "DIFFERENCE")
    front.name = "Front"
    report(front, "hinge")
    return front, axis_x


def build_door(axis_x):
    y = CAVITY_FRONT_Y - 8.0
    plate = cube(
        "DoorPlate",
        (2.2, 12.5, 12.4),
        (axis_x + USB_SIGN * 3.2, y, DEVICE_Z - 6.0),
        radius=1.2,
    )
    knuckle = cylinder(
        "Knuckle",
        radius=2.6,
        depth=11.0,
        loc=(axis_x, y, DEVICE_Z - 6.0),
        axis="Z",
    )
    door = bool_apply(plate, knuckle, "UNION")
    pin = cylinder(
        "DoorPin",
        radius=1.2,
        depth=16.0,
        loc=(axis_x, y, DEVICE_Z - 6.0),
        axis="Z",
    )
    door = bool_apply(door, pin, "DIFFERENCE")
    door.name = "USBDoor"
    return door


def build_skin():
    outer = cube(
        "SkinOuter",
        (SCREEN_W + 2 * LIP_T + 8.0, 1.8, SCREEN_H + 2 * LIP_T + 8.0),
        (0.0, PAD_FRONT_Y + LIP + 0.9, SCREEN_Z),
        radius=SCREEN_R + 3.0,
    )
    inner = cube(
        "SkinInner",
        (SCREEN_W + 1.4, 6.0, SCREEN_H + 1.4),
        (0.0, PAD_FRONT_Y + LIP + 0.9, SCREEN_Z),
        radius=SCREEN_R + 0.4,
    )
    skin = bool_apply(outer, inner, "DIFFERENCE")
    skin.name = "Skin"
    return skin


def build_screen():
    screen = cube(
        "ScreenPreview",
        (SCREEN_W - 1.2, 0.6, SCREEN_H - 1.2),
        (0.0, PAD_FRONT_Y - 0.4, SCREEN_Z),
        radius=max(1.0, SCREEN_R - 1.0),
    )
    return screen


def export_stl(obj, path, rotate_x=0.0):
    copy = duplicate(obj, obj.name + "_Print")
    copy.rotation_euler = (rotate_x, 0.0, 0.0)
    bpy.context.view_layer.update()
    bpy.ops.object.select_all(action="DESELECT")
    copy.select_set(True)
    bpy.context.view_layer.objects.active = copy
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    # Drop it onto the bed.
    zs = [v.co.z for v in copy.data.vertices]
    copy.location.z -= min(zs)
    bpy.ops.object.transform_apply(location=True, rotation=False, scale=True)
    bpy.ops.export_mesh.stl(filepath=path, use_selection=True, ascii=False)
    bpy.data.objects.remove(copy, do_unlink=True)
    print("wrote", path)


def look_at(cam, loc, target):
    cam.location = loc
    direction = Vector(target) - Vector(loc)
    cam.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()


def render_views(objects):
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 32
    scene.cycles.use_denoising = False
    scene.render.resolution_x = 1200
    scene.render.resolution_y = 900
    scene.render.film_transparent = False
    scene.view_settings.view_transform = "Standard"

    world = bpy.data.worlds.new("World")
    scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes["Background"]
    bg.inputs[0].default_value = (0.965, 0.949, 0.890, 1.0)
    bg.inputs[1].default_value = 0.85

    sun_data = bpy.data.lights.new("Sun", "SUN")
    sun_data.energy = 3.2
    sun_data.angle = 0.4
    sun = bpy.data.objects.new("Sun", sun_data)
    bpy.context.collection.objects.link(sun)
    sun.rotation_euler = (math.radians(42), math.radians(18), math.radians(-30))

    fill_data = bpy.data.lights.new("Fill", "AREA")
    fill_data.energy = 250
    fill_data.size = 80
    fill = bpy.data.objects.new("Fill", fill_data)
    bpy.context.collection.objects.link(fill)
    fill.location = (-40, -80, 40)

    ground = cube("Ground", (600, 600, 1), (0, 0, -0.5))
    gmat = make_material("Ground", (0.94, 0.92, 0.86), rough=0.9)
    assign(ground, gmat)

    cam_data = bpy.data.cameras.new("Cam")
    cam_data.type = "ORTHO"
    cam_data.ortho_scale = 220
    cam_data.clip_start = 0.1
    cam_data.clip_end = 10000
    cam = bpy.data.objects.new("Cam", cam_data)
    bpy.context.collection.objects.link(cam)
    scene.camera = cam

    target = (0.0, 0.0, 52.0)
    views = {
        "front": ((0.0, 400.0, 52.0), target, 155),
        "side": ((400.0, 10.0, 54.0), target, 170),
        "back": ((0.0, -400.0, 56.0), target, 160),
        "three-quarter": ((210.0, 230.0, 125.0), (0.0, 0.0, 52.0), 185),
        "window": ((0.0, 180.0, SCREEN_Z), (0.0, PAD_FRONT_Y, SCREEN_Z), 70),
    }

    out_dir = os.path.join(HERE, "previews")
    os.makedirs(out_dir, exist_ok=True)
    for name, (loc, aim, scale) in views.items():
        cam_data.ortho_scale = scale
        look_at(cam, loc, aim)
        scene.render.filepath = os.path.join(out_dir, f"{name}.png")
        bpy.ops.render.render(write_still=True)
        print("rendered", scene.render.filepath)


def main():
    reset_scene()
    shell = build_shell()
    front = duplicate(shell, "Front")
    back = duplicate(shell, "Back")
    bpy.data.objects.remove(shell, do_unlink=True)

    bisect_keep(front, SEAM_Y, "front")
    bisect_keep(back, SEAM_Y, "back")
    extrude_skirt(front, SEAM_Y, depth=2.6)
    # Same close as the front, but only a short step, so it does not hit the tongue.
    extrude_skirt(back, SEAM_Y, depth=0.5)
    front, axis_x = add_hinge(front)
    report(front, "front")
    report(back, "back")

    door = build_door(axis_x)
    skin = build_skin()
    screen = build_screen()
    report(door, "door")
    report(skin, "skin")

    # Pastel reading of the reference photos. The print itself is whatever filament is around.
    sand = make_material("Sand", (0.84, 0.67, 0.64))
    sand_dark = make_material("SandDark", (0.74, 0.58, 0.42))
    blush = make_material("Blush", (0.93, 0.78, 0.76))
    glow = make_material("Screen", (0.20, 0.78, 0.82), rough=0.25, emit=1.4)
    assign(front, sand)
    assign(back, sand_dark)
    assign(door, sand_dark)
    assign(skin, blush)
    assign(screen, glow)

    for ob in (front, back, door, skin, screen):
        ob.data.polygons.foreach_set("use_smooth", [True] * len(ob.data.polygons))

    export_dir = os.path.join(HERE, "exports")
    os.makedirs(export_dir, exist_ok=True)
    # Front: screen up, seam on the bed. Rx(90) maps +Y to +Z.
    export_stl(front, os.path.join(export_dir, "front.stl"), rotate_x=math.pi / 2)
    export_stl(back, os.path.join(export_dir, "back.stl"), rotate_x=0.0)
    export_stl(door, os.path.join(export_dir, "usb-door.stl"), rotate_x=0.0)
    export_stl(skin, os.path.join(export_dir, "colorway-skin.stl"), rotate_x=math.pi / 2)

    render_views((front, back, door, skin, screen))

    blend = os.path.join(HERE, "climb-buddy-chalk-bag.blend")
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=blend)
    print("saved", blend)


if __name__ == "__main__":
    main()
