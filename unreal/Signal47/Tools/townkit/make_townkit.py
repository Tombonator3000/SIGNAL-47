"""PCG-CALICHE-20261123: the town kit's modules for S47TownWalls and S47TownFacade, made procedurally in Blender (own work, no
bought or ripped source). Run by Claude through the engine queue, never by a lane agent:

    blender -b -P Tools/townkit/make_townkit.py -- --out <dir> [--only AdobeWall,Viga] [--check]

Writes <dir>/SM_TK_<Module>.fbx, one mesh each, for the import to /Game/Free/TownKit/ (Content/Free is not in Git). The game uses a
module's mesh only where this build has it and otherwise draws the plain box it has always drawn (S47TownKit::Draw), so a missing or
failed module is never an error.

Convention (what S47TownKit::Draw expects): the mesh's bounding box IS the module's box. The game fits the bounds onto the box it
wants (non-uniform scale), so each module is authored at its usual size (NOMINAL below, metres: along, across, up) to keep the
stretch mild. Blender X is along the wall, Y across it (outward is -Y, the face), Z up; the pivot does not matter. One material slot
per mesh, named M_TK_<Module>, plain colour (the import replaces it with the town's lit material if wanted).

--check only builds the meshes and prints their bounds against NOMINAL (no files written)."""

import argparse
import math
import os
import random
import sys

import bpy
import bmesh
import mathutils

# module: (along, across, up) in metres, and its colour (sRGB hex), as the code's defaults
NOMINAL = {
    "AdobeWall": ((2.0, 0.35, 1.75), 0xB08A68),
    "AdobeCap": ((2.0, 0.41, 0.08), 0xC09C7A),
    "StoneWall": ((1.5, 0.45, 1.75), 0x8A8170),
    "StoneCap": ((1.5, 0.51, 0.06), 0x9A907E),
    "Picket": ((0.08, 0.025, 1.0), 0xCFC6B2),
    "PicketRail": ((2.4, 0.04, 0.07), 0xB9B09C),
    "PicketPost": ((0.1, 0.1, 1.35), 0xB9B09C),
    "WirePost": ((0.1, 0.1, 1.5), 0x7A6C58),
    "WireStrand": ((3.0, 0.012, 0.012), 0x6D6D68),
    "GateLeaf": ((1.14, 0.05, 1.45), 0x6B5640),
    "WireGate": ((1.14, 0.05, 1.2), 0x7A6C58),
    "Rubble": ((0.3, 0.3, 0.18), 0xB08A68),
    "AdobeFacadeWall": ((1.6, 0.45, 3.0), 0xB08A68),
    "StuccoFacadeWall": ((1.5, 0.25, 3.2), 0xD4C8B0),
    "AdobeCorner": ((0.6, 0.53, 3.0), 0xB08A68),
    "StuccoCorner": ((0.4, 0.33, 3.2), 0xD4C8B0),
    "Buttress": ((0.6, 0.65, 1.2), 0xB08A68),
    "Glass": ((0.9, 0.03, 1.1), 0x1C2226),
    "Sill": ((1.0, 0.29, 0.06), 0x5A4632),
    "Lintel": ((1.3, 0.23, 0.18), 0x5A4632),
    "Boards": ((0.9, 0.025, 1.1), 0x7A6A55),
    "DoorLeaf": ((1.0, 0.05, 2.13), 0x5D4A37),
    "Step": ((1.44, 0.6, 0.35), 0x8D7357),
    "Plinth": ((10.0, 0.51, 0.45), 0x8D7357),
    "Parapet": ((10.0, 0.45, 0.6), 0xB08A68),
    "Viga": ((0.2, 0.55, 0.2), 0x5A4632),
    "Canale": ((0.26, 0.8, 0.18), 0x5A4632),
    "Plaster": ((1.3, 0.02, 2.3), 0xDAD0B8),
    "Cornice": ((10.0, 0.37, 0.28), 0x6A5D4C),
    "BaseBand": ((10.0, 0.03, 0.55), 0x8F8778),
    "Roof": ((1.0, 1.0, 0.24), 0x7C6A58),
    "Floor": ((1.0, 1.0, 0.1), 0x8D7357),
}


def srgb_to_linear(c):
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def material(name, hexcol):
    m = bpy.data.materials.new("M_TK_" + name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        rgb = [srgb_to_linear(((hexcol >> s) & 0xFF) / 255.0) for s in (16, 8, 0)]
        bsdf.inputs["Base Color"].default_value = (*rgb, 1.0)
        bsdf.inputs["Roughness"].default_value = 0.9
    return m


def box(bm, x0, x1, y0, y1, z0, z1):
    verts = [bm.verts.new((x, y, z)) for z in (z0, z1) for y in (y0, y1) for x in (x0, x1)]
    faces = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
    for f in faces:
        bm.faces.new([verts[i] for i in f])


def lumpy(bm, amount, seed, keep_bottom=True):
    """Hand-laid look: subdivide and push the verts a little along their normals (adobe, stone)."""
    bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=3, use_grid_fill=True)
    rnd = random.Random(seed)
    bm.normal_update()
    zmin = min(v.co.z for v in bm.verts)
    for v in bm.verts:
        if keep_bottom and abs(v.co.z - zmin) < 1e-4:
            continue
        v.co += v.normal * (rnd.uniform(-1, 1) * amount)


def bevel(bm, width, segments=2):
    bmesh.ops.bevel(bm, geom=bm.edges[:] + bm.verts[:], offset=width, segments=segments, affect="EDGES", profile=0.5)


def build(name):
    (L, W, H), col = NOMINAL[name]
    bm = bmesh.new()
    x0, x1, y0, y1 = -L / 2, L / 2, -W / 2, W / 2
    seed = sum(map(ord, name))
    if name in ("AdobeWall", "AdobeFacadeWall", "AdobeCorner", "Buttress", "Parapet"):
        box(bm, x0, x1, y0, y1, 0, H)
        bevel(bm, min(0.06, W * 0.2), 3)
        lumpy(bm, 0.008, seed)
    elif name in ("StoneWall",):
        # courses of rough blocks, each a little in or out of the face
        rnd = random.Random(seed)
        z = 0.0
        while z < H - 1e-6:
            h = min(rnd.uniform(0.22, 0.34), H - z)
            x = x0
            while x < x1 - 1e-6:
                l = min(rnd.uniform(0.3, 0.55), x1 - x)
                d = rnd.uniform(-0.015, 0.015)
                box(bm, x, x + l - 0.01, y0 + d, y1 - d, z, z + h - 0.01)
                x += l
            z += h
    elif name == "Picket":
        # a pointed top: the box's top face taken out, a pyramid in its place
        box(bm, x0, x1, y0, y1, 0, H * 0.92)
        cap = [f for f in bm.faces if all(abs(v.co.z - H * 0.92) < 1e-6 for v in f.verts)]
        bmesh.ops.delete(bm, geom=cap, context="FACES_ONLY")
        top = bm.verts.new((0, 0, H))
        ring = [v for v in bm.verts if abs(v.co.z - H * 0.92) < 1e-6]
        ring.sort(key=lambda v: math.atan2(v.co.y, v.co.x))
        for i in range(len(ring)):
            bm.faces.new([ring[i], ring[(i + 1) % len(ring)], top])
    elif name == "Viga":
        # a peeled log end: a 12-sided cylinder along Y (out of the wall), the cut end a little rough
        bmesh.ops.create_cone(bm, cap_ends=True, segments=12, radius1=L / 2, radius2=L / 2 * 0.95, depth=W)
        bmesh.ops.rotate(bm, verts=bm.verts[:], cent=(0, 0, 0), matrix=mathutils.Matrix.Rotation(math.radians(90), 3, "X"))
        bmesh.ops.translate(bm, verts=bm.verts[:], vec=(0, 0, H / 2))
        lumpy(bm, 0.006, seed, keep_bottom=False)
    elif name == "Canale":
        # a U trough out through the parapet
        t = 0.025
        box(bm, x0, x1, y0, y1, 0, t)
        box(bm, x0, x0 + t, y0, y1, 0, H)
        box(bm, x1 - t, x1, y0, y1, 0, H)
    elif name == "GateLeaf" or name == "DoorLeaf":
        # boards with two battens
        n = max(3, int(L / 0.14))
        for i in range(n):
            a = x0 + L * i / n
            box(bm, a + 0.004, a + L / n - 0.004, y0 + W * 0.3, y1, 0, H)
        for zc in (H * 0.18, H * 0.82):
            box(bm, x0 + 0.03, x1 - 0.03, y0, y0 + W * 0.3, zc - 0.05, zc + 0.05)
    elif name == "WireStrand":
        # a barbed strand: the wire and a barb every 12 cm (still within its box)
        box(bm, x0, x1, -W / 6, W / 6, H / 3, 2 * H / 3)
        x = x0 + 0.06
        while x < x1:
            box(bm, x - 0.004, x + 0.004, y0, y1, 0, H)
            x += 0.12
    elif name in ("Lintel", "Sill", "PicketRail", "PicketPost", "WirePost", "Step", "Boards"):
        box(bm, x0, x1, y0, y1, 0, H)
        bevel(bm, min(0.012, W * 0.2, H * 0.2), 1)
    else:
        box(bm, x0, x1, y0, y1, 0, H)
    me = bpy.data.meshes.new("SM_TK_" + name)
    bm.to_mesh(me)
    bm.free()
    me.materials.append(material(name, col))
    ob = bpy.data.objects.new("SM_TK_" + name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def bounds(ob):
    xs = [v.co.x for v in ob.data.vertices]
    ys = [v.co.y for v in ob.data.vertices]
    zs = [v.co.z for v in ob.data.vertices]
    return (max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs))


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="")
    ap.add_argument("--only", default="")
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args(argv)
    if not a.check and not a.out:
        ap.error("--out <dir> (or --check)")
    names = [n for n in (a.only.split(",") if a.only else NOMINAL.keys()) if n]
    for n in names:
        if n not in NOMINAL:
            print(f"S47 TOWNKIT FAIL: unknown module {n}")
            sys.exit(2)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bad = 0
    for n in names:
        ob = build(n)
        got, want = bounds(ob), NOMINAL[n][0]
        # the lumps may stand a little out of the nominal box: the game fits the bounds anyway; more than 8 % is a modelling error
        off = max(abs(g - w) / w for g, w in zip(got, want))
        ok = off <= 0.08
        bad += not ok
        print(f"S47 TOWNKIT {'PASS' if ok else 'FAIL'}: SM_TK_{n} bounds {got[0]:.3f} x {got[1]:.3f} x {got[2]:.3f} m (nominal {want[0]} x {want[1]} x {want[2]}, {off * 100:.1f} % off)")
        if a.check:
            continue
        os.makedirs(a.out, exist_ok=True)
        bpy.ops.object.select_all(action="DESELECT")
        ob.select_set(True)
        bpy.context.view_layer.objects.active = ob
        path = os.path.join(a.out, f"SM_TK_{n}.fbx")
        bpy.ops.export_scene.fbx(filepath=path, use_selection=True, apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                                 mesh_smooth_type="FACE", add_leaf_bones=False, bake_anim=False)
        print(f"S47 TOWNKIT: wrote {path}")
    print(f"S47 TOWNKIT: {len(names) - bad} of {len(names)} modules within their nominal box")
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
