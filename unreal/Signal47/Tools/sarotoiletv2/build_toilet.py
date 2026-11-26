"""SARO restroom V2 (SARO-TOILET-V2-20261125): original procedural fixtures, finishes and grime for S47SaroToilet.

blender -b --factory-startup -t 4 --python-exit-code 1 --python build_toilet.py -- <out dir> [all|layout|render|bake] [--quick]

Process after AnyScene (github.com/apekshik/anyscene, MIT, Copyright (c) Apekshik Panigrahi): scene spec + manifest
(scene_spec.json) -> clay layout -> materials and grime (shade.py) -> motivated light + local haze -> validation (adapted from
scenes/*/scripts/validate.py: rays for floating props, bounds against the room, BVH overlap between props) -> same-camera clay/PBR
renders, then the bake to BC/R/M/N and the FBX export. No external model, texture or service is used.

Frame: Blender = three (x, -z, y); every object's origin is the SARO origin, so Object coordinates are room coordinates and every
mesh is placed in Unreal with an identity transform (S47SaroToilet's MeshPart). Exported with the project's FBX recipe
(axis_forward -Y, up Z, FBX_SCALE_UNITS); the importer's yaw 90 gives UE (100x, -100y, 100z) = S47Three::ToUE(three).
"""
import json
import math
import random
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.dont_write_bytecode = True
import shade  # noqa: E402

argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
OUT = Path(argv[0] if argv else '/tmp/sarotoiletv2').expanduser()
MODE = argv[1] if len(argv) > 1 and not argv[1].startswith('--') else 'all'
QUICK = '--quick' in argv
for d in ('renders', 'textures', 'fbx', 'blend'):
    (OUT / d).mkdir(parents=True, exist_ok=True)
SPEC = json.loads((HERE / 'scene_spec.json').read_text())


def B(x, y, z):
    """three (x, y up, z) -> Blender."""
    return Vector((x, -z, y))


# ---------------------------------------------------------------- the room (three constants of S47SaroToilet.h/.cpp) ----------------------------------------------------------------
X_W, X_E = 2.32, 4.30          # tiled faces west (by the door) and east
Y_N, Y_S = -4.83, -6.85        # Blender y of the north wall (three z 4.83) and the south wall (6.85)
CEIL = 2.55
DOOR_Y0, DOOR_Y1, DOOR_TOP = -6.18, -5.22, 2.10
TZ, BASIN_X = 5.35, 2.98       # ToiletZ, BasinX
R = {
    'x_w': X_W, 'x_e': X_E, 'y_n': Y_N, 'y_s': Y_S, 'ceil': CEIL,
    'wc_x': 3.90, 'wc_y': -TZ, 'basin_x': BASIN_X, 'basin_bowl_y': -5.045,
    'mirror_x0': 2.75, 'mirror_x1': 3.21, 'mirror_z0': 1.275, 'mirror_z1': 1.885,
    'fan_y': -6.40, 'fan_z': 2.20, 'drain_x': 3.30, 'drain_y': -6.02, 'floor': 0.004,
}
# walk colliders (S47SaroToilet AddWalk, three x0 x1 z0 z1) and the V2 bucket's
COLLIDERS = {
    'SM_SaroToiletV2_WC': (3.66, 4.30, TZ - .23, TZ + .23),
    'SM_SaroToiletV2_Basin': (BASIN_X - .26, BASIN_X + .26, 4.83, 5.23),
    'SM_SaroToiletV2_Bucket': tuple(SPEC['manifest'][6]['collider_three']),
}


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.unit_settings.system = 'METRIC'
    sc.unit_settings.scale_length = 1.0
    sc.render.engine = 'CYCLES'
    try:
        prefs = bpy.context.preferences.addons['cycles'].preferences
        for kind in ('OPTIX', 'CUDA'):
            try:
                prefs.compute_device_type = kind
                prefs.get_devices()
                devs = [d for d in prefs.devices if d.type == kind]
                if devs:
                    for d in prefs.devices:
                        d.use = d.type == kind
                    sc.cycles.device = 'GPU'
                    print('SAROTOILET gpu', kind, [d.name for d in devs])
                    break
            except Exception as e:  # noqa: BLE001
                print('SAROTOILET no', kind, e)
    except Exception as e:  # noqa: BLE001
        print('SAROTOILET cpu only', e)
    sc.view_settings.view_transform = 'AgX'
    return sc


# ---------------------------------------------------------------- mesh building ----------------------------------------------------------------
class MB:
    def __init__(self, name, mats):
        self.name, self.mats, self.bm = name, list(mats), bmesh.new()

    def mi(self, mat):
        return self.mats.index(mat)

    def _paint(self, verts, mat):
        faces = {f for v in verts for f in v.link_faces}
        for f in faces:
            f.material_index = self.mi(mat)
        return faces

    def box(self, mn, mx, mat, bevel=0.0, seg=2):
        mn, mx = Vector(mn), Vector(mx)
        c, s = (mn + mx) / 2, mx - mn
        res = bmesh.ops.create_cube(self.bm, size=1.0, matrix=Matrix.Translation(c) @ Matrix.Diagonal((s.x, s.y, s.z, 1)))
        verts = res['verts']
        for f in self._paint(verts, mat):
            f.smooth = True
        if bevel > 0:
            edges = list({e for v in verts for e in v.link_edges})
            bmesh.ops.bevel(self.bm, geom=list(verts) + edges, offset=min(bevel, min(s) * .45), segments=seg, affect='EDGES', profile=0.5, clamp_overlap=True)
        return verts

    def cyl(self, p0, p1, r, mat, seg=16, r2=None, caps=True):
        p0, p1 = Vector(p0), Vector(p1)
        d = p1 - p0
        rot = Vector((0, 0, 1)).rotation_difference(d.normalized()).to_matrix().to_4x4()
        res = bmesh.ops.create_cone(self.bm, cap_ends=caps, cap_tris=False, segments=seg, radius1=r, radius2=r if r2 is None else r2,
                                    depth=d.length, matrix=Matrix.Translation((p0 + p1) / 2) @ rot)
        for f in self._paint(res['verts'], mat):
            f.smooth = True
        return res['verts']

    def sphere(self, c, radii, mat, seg=16, rings=10):
        res = bmesh.ops.create_uvsphere(self.bm, u_segments=seg, v_segments=rings, radius=1.0,
                                        matrix=Matrix.Translation(Vector(c)) @ Matrix.Diagonal((*radii, 1)))
        for f in self._paint(res['verts'], mat):
            f.smooth = True
        return res['verts']

    def lathe(self, profile, c, mat, seg=48, sx=1.0, sy=1.0):
        """profile [(r, z)] in order; outward normals for a profile that climbs the outside (see the winding note in the report)."""
        rings = []
        for r, z in profile:
            if r < 1e-6:
                rings.append([self.bm.verts.new((c[0], c[1], z))])
            else:
                rings.append([self.bm.verts.new((c[0] + math.cos(2 * math.pi * j / seg) * r * sx, c[1] + math.sin(2 * math.pi * j / seg) * r * sy, z)) for j in range(seg)])
        k = self.mi(mat)
        for a, b in zip(rings, rings[1:]):
            for j in range(seg):
                j1 = (j + 1) % seg
                if len(a) == 1:
                    f = self.bm.faces.new((a[0], b[j1], b[j]))
                elif len(b) == 1:
                    f = self.bm.faces.new((a[j], a[j1], b[0]))
                else:
                    f = self.bm.faces.new((a[j], a[j1], b[j1], b[j]))
                f.material_index = k
                f.smooth = True
        return rings

    def tube(self, pts, r, mat, seg=12, closed=False, caps=True, ru=None, up=None):
        """A tube along a polyline; ru: a second radius (an elliptical section, r across, ru along `up`'s side)."""
        pts = [Vector(p) for p in pts]
        n = len(pts)
        tans = []
        for i in range(n):
            if closed:
                t = pts[(i + 1) % n] - pts[i - 1]
            else:
                t = pts[min(i + 1, n - 1)] - pts[max(i - 1, 0)]
            tans.append(t.normalized())
        rings = []
        side = None
        for i, (p, t) in enumerate(zip(pts, tans)):
            if up is not None:
                side = t.cross(Vector(up)).normalized()
            elif side is None:
                ref = Vector((0, 0, 1)) if abs(t.z) < .9 else Vector((1, 0, 0))
                side = ref.cross(t).normalized()
            else:
                side = (side - t * side.dot(t)).normalized()
            upv = t.cross(side)
            ring = []
            for j in range(seg):
                a = 2 * math.pi * j / seg
                ring.append(self.bm.verts.new(p + side * math.cos(a) * r + upv * math.sin(a) * (ru if ru else r)))
            rings.append(ring)
        k = self.mi(mat)
        pairs = list(zip(rings, rings[1:])) + ([(rings[-1], rings[0])] if closed else [])
        for a, b in pairs:
            for j in range(seg):
                j1 = (j + 1) % seg
                f = self.bm.faces.new((a[j], a[j1], b[j1], b[j]))
                f.material_index = k
                f.smooth = True
        if caps and not closed:
            f = self.bm.faces.new(list(reversed(rings[0])))
            f.material_index = k
            f = self.bm.faces.new(rings[-1])
            f.material_index = k
        return rings

    def add_mesh(self, me, mapping):
        """Append a mesh datablock; mapping: its material names -> ours."""
        start = len(self.bm.faces)
        self.bm.from_mesh(me)
        self.bm.faces.ensure_lookup_table()
        names = [m.name if m else '' for m in me.materials]
        for f in self.bm.faces[start:]:
            nm = names[f.material_index] if f.material_index < len(names) else ''
            f.material_index = self.mi(mapping.get(nm.split('.')[0], self.mats[0]))

    def obj(self, mats, sharp_deg=35.0, coll=None):
        bm = self.bm
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
        bm.normal_update()
        for e in bm.edges:
            if len(e.link_faces) == 2:
                a = e.link_faces[0].normal.angle(e.link_faces[1].normal, 0.0)
                e.smooth = a < math.radians(sharp_deg)
        me = bpy.data.meshes.new(self.name)
        bm.to_mesh(me)
        bm.free()
        for m in self.mats:
            me.materials.append(mats[m])
        ob = bpy.data.objects.new(self.name, me)
        (coll or bpy.context.scene.collection).objects.link(ob)
        return ob


def boolean_cut(target_mb, cutter_mb, mats):
    """EXACT difference of two closed meshes (each a fresh object), the result appended into target_mb's material order."""
    a = cutter_mb.obj(mats)
    t = target_mb.obj(mats)
    mod = t.modifiers.new('cut', 'BOOLEAN')
    mod.operation, mod.solver, mod.object = 'DIFFERENCE', 'EXACT', a
    mod.use_self = True      # the body is two overlapping boxes
    mod.use_hole_tolerant = True
    bpy.context.view_layer.update()
    dg = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(t.evaluated_get(dg))
    assert len(me.polygons) > 50, ('boolean gave', len(me.polygons))
    bpy.data.objects.remove(a, do_unlink=True)
    bpy.data.objects.remove(t, do_unlink=True)
    return me


# ---------------------------------------------------------------- the shell ----------------------------------------------------------------
SEG = [0.0, 1.98, 4.00, 5.98, 8.00]
H_LOW, H_UP0, H_UP = 1.52, 1.48, 1.07
GAP = (5.98 + (DOOR_Y0 - Y_S), 5.98 + (DOOR_Y1 - Y_S))   # the doorway along the perimeter (west wall)


def P(s, h, off=0.0):
    """A point on the room's perimeter: s metres from the north-west corner clockwise seen from above (N, E, S, W)."""
    if s <= SEG[1] + 1e-9:
        return Vector((X_W + s, Y_N - off, h))
    if s <= SEG[2] + 1e-9:
        return Vector((X_E - off, Y_N - (s - SEG[1]), h))
    if s <= SEG[3] + 1e-9:
        return Vector((X_E - (s - SEG[2]), Y_S + off, h))
    return Vector((X_W + off, Y_S + (s - SEG[3]), h))


def build_shell(mats):
    mb = MB('SM_SaroToiletV2_Shell', ['shell_floor', 'shell_tile', 'shell_paint'])
    bm = mb.bm
    uva = bm.loops.layers.uv.new('Atlas')
    uvm = bm.loops.layers.uv.new('Meters')

    def face(pts, atlas, meters, mat):
        f = bm.faces.new([bm.verts.new(p) for p in pts])
        f.material_index = mb.mi(mat)
        for lp, a, m in zip(f.loops, atlas, meters):
            lp[uva].uv, lp[uvm].uv = a, m
        return f

    def at_low(k, s, h):
        row = k // 2
        return ((s - 4.0 * row) / 4.0 * 0.996 + 0.002, row * 0.5 + 0.004 + h / H_LOW * 0.492)

    def at_up(k, s, h):
        row = k // 2
        return ((s - 4.0 * row) / 4.0 * 0.996 + 0.002, row * 0.5 + 0.004 + (h - H_UP0) / H_UP * 0.492)

    def wall(k, s0, s1, h0, h1, mat, atl, off=0.0, uvh=None):
        hh = uvh or (h0, h1)
        sm, sp = s0 + 1e-7, s1 - 1e-7
        pts = [P(sm, h0, off), P(sp, h0, off), P(sp, h1, off), P(sm, h1, off)]
        face(pts, [atl(k, s0, hh[0]), atl(k, s1, hh[0]), atl(k, s1, hh[1]), atl(k, s0, hh[1])],
             [(s0, h0), (s1, h0), (s1, h1), (s0, h1)], mat)

    def runs(k, h_top):
        s0, s1 = SEG[k], SEG[k + 1]
        if k == 3 and h_top <= DOOR_TOP + 1e-6:
            return [(s0, GAP[0]), (GAP[1], s1)]
        return [(s0, s1)]

    for k in range(4):
        for s0, s1 in runs(k, 1.48):
            wall(k, s0, s1, 0.0, 1.40, 'shell_tile', at_low)
            # the bullnose cap course 1.40..1.48, 10 mm proud, its top and its underside
            wall(k, s0, s1, 1.40, 1.48, 'shell_tile', at_low, off=0.010)
            a, b = P(s0 + 1e-7, 1.48, 0.010), P(s1 - 1e-7, 1.48, 0.010)
            c, d = P(s1 - 1e-7, 1.48, 0.0), P(s0 + 1e-7, 1.48, 0.0)
            face([a, b, c, d], [at_low(k, s0, 1.49), at_low(k, s1, 1.49), at_low(k, s1, 1.51), at_low(k, s0, 1.51)],
                 [(s0, 1.48), (s1, 1.48), (s1, 1.49), (s0, 1.49)], 'shell_tile')
            a, b = P(s0 + 1e-7, 1.40, 0.0), P(s1 - 1e-7, 1.40, 0.0)
            c, d = P(s1 - 1e-7, 1.40, 0.010), P(s0 + 1e-7, 1.40, 0.010)
            face([a, b, c, d], [at_low(k, s0, 1.512), at_low(k, s1, 1.512), at_low(k, s1, 1.519), at_low(k, s0, 1.519)],
                 [(s0, 1.40), (s1, 1.40), (s1, 1.39), (s0, 1.39)], 'shell_tile')
        if k == 3:
            for s0, s1 in runs(k, 1.48):
                wall(k, s0, s1, 1.48, CEIL, 'shell_paint', at_up)
            wall(k, GAP[0], GAP[1], DOOR_TOP, CEIL, 'shell_paint', at_up)
        else:
            wall(k, SEG[k], SEG[k + 1], 1.48, CEIL, 'shell_paint', at_up)
    # the floor, as S47SaroToilet's (x 2.0..4.30 into the doorway), 4 mm up
    x0, x1, y0, y1, z = 2.0, X_E, Y_S, Y_N, 0.004
    q = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
    face([Vector((x, y, z)) for x, y in q], [((x - x0) / 2.30 * 0.996 + .002, (y - y0) / 2.30 * 0.996 + .002) for x, y in q], q, 'shell_floor')
    ob = mb.obj(mats, sharp_deg=10.0)
    return ob


def build_context(mats):
    """Bake/render context, not exported: the ceiling, the shut leaf, the casing, the fan grille and the switch (as S47SaroToilet)."""
    coll = bpy.data.collections.new('context')
    bpy.context.scene.collection.children.link(coll)
    mb = MB('ctx', ['ctx_ceiling', 'slot_dark', 'enamel_tube'])
    mb.box((X_W - .4, Y_S - .1, CEIL), (X_E + .1, Y_N + .1, CEIL + .05), 'ctx_ceiling')
    mb.box((2.075, DOOR_Y0 + .015, .012), (2.12, DOOR_Y1 - .015, 2.08), 'slot_dark')
    for y0, y1 in ((DOOR_Y1, DOOR_Y1 + .07), (DOOR_Y0 - .07, DOOR_Y0)):
        mb.box((X_W, y0, 0.0), (X_W + .025, y1, DOOR_TOP + .07), 'enamel_tube')
    mb.box((X_W, DOOR_Y0 - .07, DOOR_TOP), (X_W + .025, DOOR_Y1 + .07, DOOR_TOP + .07), 'enamel_tube')
    mb.box((X_E - .016, R['fan_y'] - .15, R['fan_z'] - .15), (X_E, R['fan_y'] + .15, R['fan_z'] + .15), 'slot_dark')
    mb.box((X_W, -5.02 - .057, 1.30 - .035), (X_W + .012, -5.02 + .057, 1.30 + .035), 'enamel_tube')
    # outside walls, so the AO and the light stop at the room's shell
    # 3 mm behind the shell's faces: coplanar faces make the AO and the render streak in triangles (the first trial's)
    for mn, mx in (((X_E + .003, Y_S - .15, -.1), (X_E + .15, Y_N + .15, CEIL + .1)), ((X_W - .15, Y_S - .15, -.1), (X_E + .15, Y_S - .003, CEIL + .1)),
                   ((X_W - .15, Y_N + .003, -.1), (X_E + .15, Y_N + .15, CEIL + .1)), ((X_W - .3, Y_S, -.1), (X_W - .02, DOOR_Y0, CEIL + .1)),
                   ((X_W - .3, DOOR_Y1, -.1), (X_W - .02, Y_N, CEIL + .1)), ((X_W - .3, DOOR_Y0, DOOR_TOP), (X_W - .02, DOOR_Y1, CEIL + .1))):
        mb.box(mn, mx, 'ctx_ceiling')
    return mb.obj(mats, coll=coll)


# ---------------------------------------------------------------- the fixtures ----------------------------------------------------------------
def build_wc(mats):
    mb = MB('SM_SaroToiletV2_WC', ['wc_porcelain', 'wc_seat', 'chrome', 'wc_water', 'wc_boltcap'])
    cx, cy = R['wc_x'], R['wc_y']
    # the bowl: a lathe stretched front to back (front toward the door, -x)
    prof = [(0.110, 0.17), (0.150, 0.22), (0.180, 0.29), (0.195, 0.355), (0.197, 0.385), (0.190, 0.398), (0.175, 0.400), (0.160, 0.394),
            (0.152, 0.38), (0.135, 0.33), (0.108, 0.28), (0.080, 0.235), (0.050, 0.205), (0.0, 0.200)]
    mb.lathe(prof, (cx, cy), 'wc_porcelain', seg=56, sx=1.22)
    # the foot and the trapway, its back under the tank
    foot = [(0.150, 0.004), (0.140, 0.014), (0.118, 0.05), (0.102, 0.12), (0.112, 0.175), (0.0, 0.18)]
    mb.lathe(foot, (cx + .07, cy), 'wc_porcelain', seg=40, sx=1.55)
    mb.box((4.08, cy - .10, .17), (4.20, cy + .10, .31), 'wc_porcelain', bevel=.03, seg=3)      # hidden in the bowl's wall
    mb.box((4.15, cy - .10, .29), (4.21, cy + .10, .445), 'wc_porcelain', bevel=.02, seg=3)     # behind the seat, up to the tank
    # the closet-bolt caps either side of the foot. Round 2 (0.9.213: the 44 x 36 mm porcelain spheres read as two white balls on the
    # floor): low snap-on plastic domes, 31 x 27 mm and 11 mm high on the tiles, off-white with dirt in the seam (shade.py wc_boltcap)
    cap = [(0.0155, R['floor']), (0.0151, R['floor'] + .0025), (0.0132, R['floor'] + .0065), (0.0098, R['floor'] + .0094),
           (0.0052, R['floor'] + .0108), (0.0, R['floor'] + .0112)]
    for s in (-1, 1):
        mb.lathe(cap, (cx - .085, cy + s * .118), 'wc_boltcap', seg=20, sx=1.0, sy=0.87)
    # the tank and its lid against the east wall
    mb.box((4.105, cy - .23, .44), (4.288, cy + .23, .84), 'wc_porcelain', bevel=.018, seg=3)
    mb.box((4.095, cy - .24, .84), (4.292, cy + .24, .872), 'wc_porcelain', bevel=.01, seg=2)
    # the lever, on the tank's front left (north, +y)
    lx = 4.105
    mb.cyl((lx - .012, cy + .165, .79), (lx, cy + .165, .79), .02, 'chrome', seg=16)
    mb.box((lx - .022, cy + .07, .782), (lx - .010, cy + .168, .796), 'chrome', bevel=.004)
    # the open-front commercial seat and its hinge posts
    pts = []
    for i in range(41):
        th = -math.pi + 0.42 + (2 * math.pi - 0.84) * i / 40
        pts.append((cx + math.cos(th) * .182 * 1.10, cy + math.sin(th) * .158, .412))
    mb.tube(pts, .036, 'wc_seat', seg=14, ru=.012, up=(0, 0, 1))
    for s in (-1, 1):
        mb.cyl((cx + .195, cy + s * .075, .398), (cx + .195, cy + s * .075, .424), .016, 'wc_seat', seg=12)
    # the water, its level in the bowl
    mb.lathe([(0.098, 0.274), (0.0, 0.274)], (cx, cy), 'wc_water', seg=40, sx=1.22)
    # the supply: an angle stop from the wall, the riser to the tank
    sy = cy + .16
    mb.cyl((X_E, sy, .19), (4.245, sy, .19), .026, 'chrome', seg=16)          # escutcheon depth
    mb.cyl((4.255, sy, .19), (4.215, sy, .19), .012, 'chrome', seg=12)
    mb.box((4.20, sy - .015, .175), (4.23, sy + .015, .21), 'chrome', bevel=.005)
    mb.box((4.19, sy - .024, .20), (4.20, sy + .024, .212), 'chrome', bevel=.003)
    mb.tube([(4.215, sy, .21), (4.215, sy, .30), (4.215, sy - .01, .40), (4.215, sy - .02, .44)], .005, 'chrome', seg=8)
    return mb.obj(mats)


def build_basin(mats):
    mb = MB('SM_SaroToiletV2_Basin', ['basin_porcelain', 'chrome', 'tap_index_hot', 'tap_index_cold'])
    x = BASIN_X
    body = MB('basin_body', ['basin_porcelain'])
    body.box((x - .255, Y_N - .395, .665), (x + .255, Y_N - .004, .84), 'basin_porcelain', bevel=.035, seg=4)
    body.box((x - .255, Y_N - .085, .80), (x + .255, Y_N - .004, .925), 'basin_porcelain', bevel=.02, seg=3)
    cut = MB('basin_cut', ['basin_porcelain'])
    cut.sphere((x, R['basin_bowl_y'], .845), (.195, .135, .13), 'basin_porcelain', seg=48, rings=24)
    me = boolean_cut(body, cut, mats)
    mb.add_mesh(me, {'basin_porcelain': 'basin_porcelain'})
    bpy.data.meshes.remove(me)
    # the drain
    mb.cyl((x, R['basin_bowl_y'], .712), (x, R['basin_bowl_y'], .722), .02, 'chrome', seg=20)
    # the spout and two cross taps on the deck
    dy = Y_N - .045
    mb.cyl((x, dy, .925), (x, dy, .955), .018, 'chrome', seg=16)
    mb.tube([(x, dy, .945), (x, dy - .03, .965), (x, dy - .075, .962), (x, dy - .10, .945)], .009, 'chrome', seg=10)
    for s, idx in ((-1, 'tap_index_hot'), (1, 'tap_index_cold')):
        tx = x + s * .10
        mb.cyl((tx, dy, .925), (tx, dy, .96), .021, 'chrome', seg=16, r2=.015)
        for a in range(4):
            ang = math.pi / 4 + a * math.pi / 2
            mb.tube([(tx, dy, .962), (tx + math.cos(ang) * .035, dy + math.sin(ang) * .035, .966)], .006, 'chrome', seg=8)
        mb.cyl((tx, dy, .96), (tx, dy, .972), .011, idx, seg=12)
    # under it: the P-trap into the wall, the two supplies with their stops
    tp = [(x, R['basin_bowl_y'], .70), (x, R['basin_bowl_y'], .56), (x, R['basin_bowl_y'] + .005, .50), (x, R['basin_bowl_y'] + .04, .465),
          (x, R['basin_bowl_y'] + .09, .47), (x, R['basin_bowl_y'] + .12, .50), (x, R['basin_bowl_y'] + .14, .505), (x, Y_N + .02, .505)]
    mb.tube(tp, .017, 'chrome', seg=14)
    mb.cyl((x, Y_N - .012, .505), (x, Y_N - .002, .505), .04, 'chrome', seg=20)
    for s in (-1, 1):
        sx = x + s * .10
        mb.tube([(sx, dy, .67), (sx, dy, .56), (sx, Y_N - .02, .53)], .005, 'chrome', seg=8, caps=False)
        mb.box((sx - .015, Y_N - .05, .515), (sx + .015, Y_N - .015, .545), 'chrome', bevel=.004)
        mb.cyl((sx, Y_N - .015, .53), (sx, Y_N - .002, .53), .022, 'chrome', seg=16)
    return mb.obj(mats)


def build_mirror(mats):
    mb = MB('SM_SaroToiletV2_Mirror', ['mirror_glass', 'stainless'])
    x0, x1, z0, z1 = R['mirror_x0'], R['mirror_x1'], R['mirror_z0'], R['mirror_z1']
    yb = Y_N - .0115   # 1.5 mm clear of the bullnose (10 mm proud): the clips stand it off the tiles
    mb.box((x0, yb - .008, z0), (x1, yb - .002, z1), 'mirror_glass')
    f = .011
    for mn, mx in (((x0 - f, yb - .013, z0 - f), (x1 + f, yb, z0 + .004)), ((x0 - f, yb - .013, z1 - .004), (x1 + f, yb, z1 + f)),
                   ((x0 - f, yb - .013, z0), (x0 + .004, yb, z1)), ((x1 - .004, yb - .013, z0), (x1 + f, yb, z1))):
        mb.box(mn, mx, 'stainless', bevel=.002, seg=1)
    for zz in (z0 + .04, z1 - .04):
        for xx in (x0 - .006, x1 + .006):
            mb.box((xx - .008, Y_N - .0115, zz - .012), (xx + .008, Y_N - .0005, zz + .012), 'stainless')
    return mb.obj(mats, sharp_deg=30)


def build_towels(mats):
    mb = MB('SM_SaroToiletV2_Towels', ['enamel_towels', 'slot_dark', 'paper_towel', 'stainless'])
    x, z0, z1 = 3.45, 1.02, 1.38
    yb = Y_N - .002
    mb.box((x - .135, yb - .10, z0), (x + .135, yb, z1), 'enamel_towels', bevel=.012, seg=3)
    mb.box((x - .03, yb - .1015, z0 + .16), (x + .03, yb - .099, z0 + .29), 'slot_dark')       # the window, the stack behind it
    mb.box((x - .028, yb - .1012, z0 + .17), (x + .028, yb - .0995, z0 + .23), 'paper_towel')
    mb.box((x - .10, yb - .075, z0 - .004), (x + .10, yb - .025, z0 + .002), 'slot_dark')      # the slot underneath
    mb.box((x - .085, yb - .068, z0 - .03), (x + .085, yb - .062, z0 + .001), 'paper_towel')   # one towel out of it
    mb.cyl((x + .09, yb - .1, z1 - .04), (x + .09, yb - .104, z1 - .04), .008, 'stainless', seg=12)   # the lock
    return mb.obj(mats, sharp_deg=30)


def build_paper(mats):
    mb = MB('SM_SaroToiletV2_Paper', ['chrome', 'paper_roll'])
    x, z = 3.92, .72
    for s in (-1, 1):
        mb.box((x + s * .072 - .012, Y_N - .012, z - .035), (x + s * .072 + .012, Y_N - .001, z + .035), 'chrome', bevel=.003)
        mb.tube([(x + s * .072, Y_N - .010, z), (x + s * .072, Y_N - .055, z - .005), (x + s * .068, Y_N - .068, z - .01)], .006, 'chrome', seg=8)
    mb.cyl((x - .066, Y_N - .068, z - .01), (x + .066, Y_N - .068, z - .01), .009, 'chrome', seg=10)
    mb.cyl((x - .056, Y_N - .068, z - .01), (x + .056, Y_N - .068, z - .01), .050, 'paper_roll', seg=28)
    return mb.obj(mats)


def build_bucket(mats):
    mb = MB('SM_SaroToiletV2_Bucket', ['galvanised', 'mop_water', 'mop_wood', 'mop_strands'])
    c = (4.075, -6.615)
    prof = [(0.0, 0.006), (0.118, 0.006), (0.124, 0.02), (0.150, 0.285), (0.158, 0.292), (0.154, 0.30), (0.145, 0.296), (0.142, 0.285),
            (0.117, 0.03), (0.0, 0.026)]
    mb.lathe(prof, c, 'galvanised', seg=48)
    for zz in (.09, .19):    # the rolled beads
        r = .124 + (.150 - .124) * (zz - .02) / .265
        mb.tube([(c[0] + math.cos(2 * math.pi * i / 48) * (r + .001), c[1] + math.sin(2 * math.pi * i / 48) * (r + .001), zz) for i in range(48)], .003, 'galvanised', seg=6, closed=True)
    mb.lathe([(0.139, 0.17), (0.0, 0.17)], c, 'mop_water', seg=40)
    # the bail and its ears
    ear = []
    for s in (-1, 1):
        mb.box((c[0] - .012, c[1] + s * .152 - .004, .25), (c[0] + .012, c[1] + s * .152 + .004, .28), 'galvanised', bevel=.002)
    for i in range(25):
        a = math.pi * i / 24
        ear.append((c[0] - math.sin(a) * .05, c[1] + math.cos(a) * .156, .265 + math.sin(a) * .16))
    mb.tube(ear, .0035, 'galvanised', seg=6)
    # the mop: a collar below the rim, strands down into the water, the handle up into the corner
    col = Vector((c[0] - .005, c[1] + .005, .215))
    tip = Vector((X_E - .022, Y_S + .022, 1.30))
    mb.cyl(col, col + (tip - col).normalized() * .07, .022, 'mop_wood', seg=12)
    mb.cyl(col + (tip - col).normalized() * .05, tip, .0135, 'mop_wood', seg=12)
    rnd = random.Random(47)
    for i in range(26):
        a = 2 * math.pi * i / 26 + rnd.uniform(-.1, .1)
        rr = rnd.uniform(.045, .095)
        mid = col + Vector((math.cos(a) * rr * .6, math.sin(a) * rr * .6, -.03))
        end = Vector((c[0] + math.cos(a) * rr, c[1] + math.sin(a) * rr, .12))
        mb.tube([col + Vector((math.cos(a) * .012, math.sin(a) * .012, 0)), mid, end], .008, 'mop_strands', seg=6)
    # a few strands over the rim, toward the room (off: they read as a rake in the first trial)
    for i in range(0):
        a = math.radians(150 + i * 12)
        r0, r1 = .11, .162
        p0 = col + Vector((math.cos(a) * .015, math.sin(a) * .015, .0))
        p1 = Vector((c[0] + math.cos(a) * r0, c[1] + math.sin(a) * r0, .30))
        p2 = Vector((c[0] + math.cos(a) * r1, c[1] + math.sin(a) * r1, .305))
        p3 = Vector((c[0] + math.cos(a) * (r1 + .012), c[1] + math.sin(a) * (r1 + .012), .22 - i * .02))
        mb.tube([p0, (p0 + p1) / 2 + Vector((0, 0, .03)), p1, p2, p3], .007, 'mop_strands', seg=6)
    return mb.obj(mats)


def build_tube(mats):
    mb = MB('SM_SaroToiletV2_Tube', ['enamel_tube', 'tube_lens'])
    cx, cy = 3.30, -5.84
    L, W = 1.24, .30
    mb.box((cx - L / 2, cy - W / 2, CEIL - .018), (cx + L / 2, cy + W / 2, CEIL - .0005), 'enamel_tube', bevel=.004, seg=1)
    for s in (-1, 1):
        x0 = cx + s * (L / 2 - .011)
        mb.box((x0 - .011, cy - .142, CEIL - .078), (x0 + .011, cy + .142, CEIL - .015), 'enamel_tube', bevel=.006, seg=2)
    # the wraparound lens, a section swept along x (open at the top, against the channel)
    sec = []
    for i in range(17):
        t = i / 16
        a = math.pi * t
        yy = -math.cos(a) * .138
        zz = CEIL - .018 - math.sin(a) ** .6 * .056
        sec.append((yy, zz))
    nx = 24
    xs = [cx - L / 2 + .022 + (L - .044) * i / nx for i in range(nx + 1)]
    grid = [[mb.bm.verts.new((x, cy + yy, zz)) for yy, zz in sec] for x in xs]
    k = mb.mi('tube_lens')
    for a, b in zip(grid, grid[1:]):
        for j in range(len(sec) - 1):
            f = mb.bm.faces.new((a[j], b[j], b[j + 1], a[j + 1]))
            f.material_index = k
            f.smooth = True
    for row, flip in ((grid[0], False), (grid[-1], True)):
        f = mb.bm.faces.new(list(reversed(row)) if flip else row)
        f.material_index = k
    ob = mb.obj(mats, sharp_deg=50)
    # the lens's outside faces down: make sure (its normals point away from the channel's middle line)
    me = ob.data
    for p in me.polygons:
        if p.material_index != k:
            continue
        if abs(p.normal.x) < .5:
            mid = Vector((p.center.x, cy, CEIL - .018))
            if p.normal.dot(p.center - mid) < 0:
                p.flip()
        elif p.normal.x * (p.center.x - cx) < 0:
            p.flip()
    me.update()
    return ob


def build_all():
    mats = shade.build_materials(R)
    shell = build_shell(mats)
    ctx = build_context(mats)
    props = {'wc': build_wc(mats), 'basin': build_basin(mats), 'mirror': build_mirror(mats), 'towels': build_towels(mats),
             'paper': build_paper(mats), 'bucket': build_bucket(mats), 'tube': build_tube(mats)}
    return mats, shell, ctx, props


# ---------------------------------------------------------------- validation (after AnyScene validate.py) ----------------------------------------------------------------
REST = {'SM_SaroToiletV2_WC': 'floor', 'SM_SaroToiletV2_Bucket': 'floor', 'SM_SaroToiletV2_Basin': 'wall', 'SM_SaroToiletV2_Mirror': 'wall',
        'SM_SaroToiletV2_Towels': 'wall', 'SM_SaroToiletV2_Paper': 'wall', 'SM_SaroToiletV2_Tube': 'ceiling'}
INTO_WALL_OK = {'SM_SaroToiletV2_Basin': .025, 'SM_SaroToiletV2_WC': .0}   # the trap's and the supply's escutcheons sit on the tiles


def bounds(o):
    pts = [o.matrix_world @ Vector(c) for c in o.bound_box]
    return Vector([min(p[i] for p in pts) for i in range(3)]), Vector([max(p[i] for p in pts) for i in range(3)])


def wverts(o):
    return [o.matrix_world @ v.co for v in o.data.vertices]


def bvh(o, dg):
    return BVHTree.FromPolygons(wverts(o), [tuple(p.vertices) for p in o.data.polygons])


def validate(props, shell, ctx):
    bpy.context.view_layer.update()
    dg = bpy.context.evaluated_depsgraph_get()
    sc = bpy.context.scene
    issues, notes = [], []
    objs = list(props.values())
    for o in objs:
        lo, hi = bounds(o)
        mode = REST[o.name]
        others = [x for x in objs if x is not o]
        hide = o.hide_get()
        o.hide_set(True)
        dg.update()
        if mode == 'floor':
            gaps = []
            for fx, fy in ((.5, .5), (.3, .3), (.7, .7), (.3, .7), (.7, .3)):
                p = Vector((lo.x + (hi.x - lo.x) * fx, lo.y + (hi.y - lo.y) * fy, lo.z + .003))
                ok, loc, *_ = sc.ray_cast(dg, p, Vector((0, 0, -1)))
                gaps.append(p.z - loc.z if ok else 9.0)
            notes.append(f'{o.name}: lowest point {lo.z * 1000:.1f} mm, floor gap {min(gaps) * 100:.2f} cm')
            if abs(lo.z - .004) > .006:
                issues.append(f'FLOATING_OR_SUNK {o.name}: its foot at {lo.z * 1000:.1f} mm, the floor at 4 mm')
        elif mode == 'wall':
            back = max(wv.y for wv in wverts(o) if wv.y <= Y_N + 1e-6)
            p = Vector(((lo.x + hi.x) / 2, back - .004, (lo.z + hi.z) / 2))
            ok, loc, *_ = sc.ray_cast(dg, p, Vector((0, 1, 0)))
            gap = (loc.y - back) if ok else 9.0
            notes.append(f'{o.name}: back {back:.4f}, wall hit {loc.y if ok else None}, gap {gap * 1000:.1f} mm')
            if gap > .015:
                issues.append(f'FLOATING {o.name}: {gap * 100:.1f} cm off the wall behind it')
        elif mode == 'ceiling':
            if abs(hi.z - CEIL) > .003:
                issues.append(f'FLOATING {o.name}: top {hi.z:.4f} vs ceiling {CEIL}')
        o.hide_set(hide)
        # into the walls: the room's inner box, with what is allowed through (the trap and supply escutcheons)
        tol = INTO_WALL_OK.get(o.name, 0.0) + .0015
        if lo.x < X_W - tol or hi.x > X_E + tol or lo.y < Y_S - tol or hi.y > Y_N + tol or hi.z > CEIL + .001 or lo.z < -.001:
            issues.append(f'INTO_WALL {o.name}: x {lo.x:.3f}..{hi.x:.3f} y {lo.y:.3f}..{hi.y:.3f} z {lo.z:.3f}..{hi.z:.3f}')
        # the walk colliders: what stands on the floor must be inside its rectangle (three x, z)
        if o.name in COLLIDERS:
            x0, x1, z0, z1 = COLLIDERS[o.name]
            top = .45 if o.name.endswith('_WC') else 2.0
            low = [wv for wv in wverts(o) if wv.z < top and wv.y < Y_N - 1e-6]
            if low:
                ax0, ax1 = min(p.x for p in low), max(p.x for p in low)
                az0, az1 = min(-p.y for p in low), max(-p.y for p in low)
                notes.append(f'{o.name}: footprint three x {ax0:.3f}..{ax1:.3f} z {az0:.3f}..{az1:.3f} vs collider {x0}..{x1} {z0:.3f}..{z1:.3f}')
                if ax0 < x0 - .006 or ax1 > x1 + .006 or az0 < z0 - .006 or az1 > z1 + .006:
                    issues.append(f'OUTSIDE_COLLIDER {o.name}')
    # the door's sweep (hinge three (2.075, 6.165), leaf .93, into the room): nothing below 2.1 m inside it
    for o in objs:
        lo, hi = bounds(o)
        if lo.z < 2.1:
            nx = min(max(2.075, lo.x), hi.x)
            nz = min(max(6.165, -hi.y), -lo.y)
            d = math.hypot(nx - 2.075, nz - 6.165)
            notes.append(f'{o.name}: {d:.2f} m from the hinge')
            if d < .96 and nx >= 2.07 and nz <= 6.17:
                issues.append(f'IN_DOOR_SWEEP {o.name}')
    bpy.context.view_layer.update()
    dg = bpy.context.evaluated_depsgraph_get()
    # overlaps between fixtures
    trees = {}
    for i, a in enumerate(objs):
        for b in objs[i + 1:]:
            la, ha = bounds(a)
            lb, hb = bounds(b)
            if any(ha[k] < lb[k] or hb[k] < la[k] for k in range(3)):
                continue
            ta = trees.setdefault(a.name, bvh(a, dg))
            tb = trees.setdefault(b.name, bvh(b, dg))
            n = len(ta.overlap(tb))
            notes.append(f'{a.name} x {b.name}: {n} face pairs')
            if n > 10:
                issues.append(f'INTERSECT {a.name} x {b.name}: {n} face pairs')
    tris = {o.name: sum(len(p.vertices) - 2 for p in o.data.polygons) for o in objs + [shell]}
    rep = {'status': 'PASS' if not issues else 'ISSUES', 'issues': issues, 'notes': notes, 'triangles': tris}
    (OUT / 'validate.json').write_text(json.dumps(rep, indent=2) + '\n')
    print('SAROTOILET VALIDATE', rep['status'], len(issues), 'issues')
    for s in issues:
        print('  ', s)
    return rep


# ---------------------------------------------------------------- light, haze, cameras, renders ----------------------------------------------------------------
def rig(mats):
    sc = bpy.context.scene
    coll = bpy.data.collections.new('night_rig')
    sc.collection.children.link(coll)
    w = bpy.data.worlds.new('dark')
    try:
        w.use_nodes = True
    except Exception:
        pass
    try:
        w.node_tree.nodes['Background'].inputs['Color'].default_value = (0.002, 0.0025, 0.004, 1)
    except Exception:
        w.color = (0.002, 0.0025, 0.004)
    sc.world = w
    # the tube: an area light just under the lens, cool white with a green cast
    ld = bpy.data.lights.new('tube', 'AREA')
    ld.shape, ld.size, ld.size_y = 'RECTANGLE', 1.16, .24
    ld.energy, ld.color = 70.0, (0.90, 1.0, 0.88)
    lo = bpy.data.objects.new('tube', ld)
    lo.location = (3.30, -5.84, CEIL - .08)
    coll.objects.link(lo)
    # the corridor's light under the door
    ls = bpy.data.lights.new('door_gap', 'AREA')
    ls.shape, ls.size, ls.size_y = 'RECTANGLE', .02, .9
    ls.energy, ls.color = 3.0, (1.0, 0.82, 0.6)
    so = bpy.data.objects.new('door_gap', ls)
    so.location = (2.10, -5.70, .012)
    so.rotation_euler = (0, math.radians(-90), 0)   # facing +x, into the room
    coll.objects.link(so)
    mats['tube_lens'].node_tree.nodes['Principled BSDF'].inputs['Emission Strength'].default_value = 3.0
    # haze: a Principled Volume box inside the room (AnyScene lights.py's bounded volume)
    hm = bpy.data.materials.new('haze')
    try:
        hm.use_nodes = True
    except Exception:
        pass
    nt = hm.node_tree
    nt.nodes.clear()
    v = nt.nodes.new('ShaderNodeVolumePrincipled')
    v.inputs['Density'].default_value = 0.015
    v.inputs['Anisotropy'].default_value = 0.35
    v.inputs['Color'].default_value = (0.85, 0.82, 0.75, 1)
    o = nt.nodes.new('ShaderNodeOutputMaterial')
    nt.links.new(v.outputs[0], o.inputs['Volume'])
    me = bpy.data.meshes.new('haze')
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(((X_W + X_E) / 2, (Y_N + Y_S) / 2, CEIL / 2)) @ Matrix.Diagonal((X_E - X_W - .01, Y_N - Y_S - .01, CEIL - .01, 1)))
    bm.to_mesh(me)
    bm.free()
    me.materials.append(hm)
    haze = bpy.data.objects.new('haze', me)
    coll.objects.link(haze)
    cams = {}
    for name, c in SPEC['scene']['cameras_three'].items():
        cd = bpy.data.cameras.new(name)
        cd.lens, cd.sensor_width, cd.clip_start = c['lens_mm'], 36.0, .02
        co = bpy.data.objects.new('cam_' + name, cd)
        co.location = B(*c['at'])
        d = B(*c['look']) - co.location
        co.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
        coll.objects.link(co)
        cams[name] = co
    return cams, haze


def render(cams, haze, mats, tag, clay=False, names=None):
    sc = bpy.context.scene
    sc.render.resolution_x, sc.render.resolution_y = (640, 400) if QUICK else (1152, 720)
    sc.cycles.samples = 24 if QUICK else 128
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 6
    sc.view_settings.exposure = 0.0
    vl = sc.view_layers[0]
    vl.material_override = mats['clay'] if clay else None
    haze.hide_render = clay
    out = []
    for name, cam in cams.items():
        if names and name not in names:
            continue
        sc.camera = cam
        sc.render.filepath = str(OUT / 'renders' / f'{tag}_{name}.png')
        bpy.ops.render.render(write_still=True)
        out.append(sc.render.filepath)
        print('SAROTOILET render', sc.render.filepath)
    vl.material_override = None
    haze.hide_render = False
    return out


# ---------------------------------------------------------------- bake and export ----------------------------------------------------------------
SIZES = {'SM_SaroToiletV2_WC': (2048, 2048), 'SM_SaroToiletV2_Basin': (1024, 1024), 'SM_SaroToiletV2_Mirror': (1024, 1024),
         'SM_SaroToiletV2_Towels': (1024, 1024), 'SM_SaroToiletV2_Paper': (512, 512), 'SM_SaroToiletV2_Bucket': (1024, 1024),
         'SM_SaroToiletV2_Tube': (1024, 1024)}
SHELL_SIZES = {'shell_floor': (2048, 2048), 'shell_tile': (4096, 2048), 'shell_paint': (2048, 1024)}
CHANNELS = (('BC', 'Base Color', 'sRGB'), ('R', 'Roughness', 'Non-Color'), ('M', 'Metallic', 'Non-Color'))


def unwrap(o):
    bpy.ops.object.select_all(action='DESELECT')
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    me = o.data
    if 'Atlas' not in me.uv_layers:
        me.uv_layers.new(name='Atlas')
    me.uv_layers.active = me.uv_layers['Atlas']
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=0.004, area_weight=0.0, scale_to_bounds=False)
    try:
        bpy.ops.uv.pack_islands(margin=0.006, rotate=True)
    except Exception as e:  # noqa: BLE001
        print('SAROTOILET pack', e)
    bpy.ops.object.mode_set(mode='OBJECT')


def bake_set(o, groups):
    """groups: [(set name, [materials], (w, h))]. Each set bakes into its own images; returns {set: {channel: path}}."""
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.samples = 4 if QUICK else 16
    sc.cycles.use_denoising = False
    sc.render.bake.margin = 8
    sc.render.bake.use_clear = True
    sc.render.bake.target = 'IMAGE_TEXTURES'
    bpy.ops.object.select_all(action='DESELECT')
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    o.data.uv_layers.active = o.data.uv_layers['Atlas']
    o.data.uv_layers['Atlas'].active_render = True
    paths = {}
    imgs = {}
    for set_name, mlist, (w, h) in groups:
        imgs[set_name] = {}
        for ch, _, cs in CHANNELS + (('N', None, 'Non-Color'),):
            img = bpy.data.images.new(f'T_{set_name}_{ch}', w, h, alpha=False)
            img.colorspace_settings.name = cs
            imgs[set_name][ch] = img
    def point(ch):
        for set_name, mlist, _ in groups:
            for m in mlist:
                nt = m.node_tree
                n = nt.nodes.get('BAKE_TARGET') or nt.nodes.new('ShaderNodeTexImage')
                n.name = 'BAKE_TARGET'
                n.image = imgs[set_name][ch]
                uvn = nt.nodes.get('BAKE_UV') or nt.nodes.new('ShaderNodeUVMap')
                uvn.name, uvn.uv_map = 'BAKE_UV', 'Atlas'
                nt.links.new(uvn.outputs[0], n.inputs['Vector'])
                nt.nodes.active = n
                n.select = True
    all_mats = [m for _, ml, _ in groups for m in ml]
    for ch, inp, _ in CHANNELS:
        saved = []
        for m in all_mats:
            nt = m.node_tree
            b = nt.nodes['Principled BSDF']
            out = [n for n in nt.nodes if n.type == 'OUTPUT_MATERIAL'][0]
            em = nt.nodes.new('ShaderNodeEmission')
            em.name = 'BAKE_EMIT'
            sock = b.inputs[inp]
            if sock.is_linked:
                nt.links.new(sock.links[0].from_socket, em.inputs['Color'])
            else:
                dv = sock.default_value
                em.inputs['Color'].default_value = tuple(dv) if hasattr(dv, '__len__') else (dv, dv, dv, 1)
            nt.links.new(em.outputs[0], out.inputs['Surface'])
            saved.append((m, b, out, em))
        point(ch)
        bpy.ops.object.bake(type='EMIT')
        for m, b, out, em in saved:
            m.node_tree.links.new(b.outputs[0], out.inputs['Surface'])
            m.node_tree.nodes.remove(em)
    point('N')
    bpy.ops.object.bake(type='NORMAL', normal_space='TANGENT')
    for set_name, ims in imgs.items():
        paths[set_name] = {}
        for ch, img in ims.items():
            p = OUT / 'textures' / f'T_{set_name}_{ch}.png'
            img.filepath_raw = str(p)
            img.file_format = 'PNG'
            img.save()
            paths[set_name][ch] = str(p)
    return paths, imgs


def baked_material(name, ims):
    m = bpy.data.materials.new(name)
    try:
        m.use_nodes = True
    except Exception:
        pass
    nt = m.node_tree
    nt.nodes.clear()
    b = nt.nodes.new('ShaderNodeBsdfPrincipled')
    o = nt.nodes.new('ShaderNodeOutputMaterial')
    nt.links.new(b.outputs[0], o.inputs['Surface'])
    for ch, inp in (('BC', 'Base Color'), ('R', 'Roughness'), ('M', 'Metallic')):
        t = nt.nodes.new('ShaderNodeTexImage')
        t.image = ims[ch]
        nt.links.new(t.outputs['Color'], b.inputs[inp])
    t = nt.nodes.new('ShaderNodeTexImage')
    t.image = ims['N']
    nm = nt.nodes.new('ShaderNodeNormalMap')
    nt.links.new(t.outputs['Color'], nm.inputs['Color'])
    nt.links.new(nm.outputs['Normal'], b.inputs['Normal'])
    return m


def set_mats(o, new, idx):
    """Replace the material slots; Mesh.materials.clear() resets every face's index, so they are put back after."""
    o.data.materials.clear()
    for m in new:
        o.data.materials.append(m)
    o.data.polygons.foreach_set('material_index', idx)
    o.data.update()


def bake_and_swap(props, shell, mats):
    manifest = {}
    for o in props.values():
        unwrap(o)
    for o in list(props.values()) + [shell]:
        if o is shell:
            groups = [(f'SaroToiletV2_{k.split("_")[1].title()}', [mats[k]], SHELL_SIZES[k]) for k in ('shell_floor', 'shell_tile', 'shell_paint')]
        else:
            base = o.name.replace('SM_', '')
            groups = [(base, [m for m in o.data.materials], SIZES[o.name])]
        paths, imgs = bake_set(o, groups)
        # the baked look on the object (renders 'baked_*' and the FBX slot names)
        if o is shell:
            new = [baked_material('M_' + g[0], imgs[g[0]]) for g in groups]
            set_mats(o, new, [p.material_index for p in o.data.polygons])
            slots = [{'slot': m.name, 'textures': paths[g[0]]} for m, g in zip(new, groups)]
        elif o.name == 'SM_SaroToiletV2_Tube':
            lens_idx = [i for i, m in enumerate(o.data.materials) if m.name.startswith('tube_lens')][0]
            body = baked_material('M_SaroToiletV2_Tube', imgs[groups[0][0]])
            lens = baked_material('M_SaroToiletV2_TubeLens', imgs[groups[0][0]])
            set_mats(o, [body, lens], [1 if p.material_index == lens_idx else 0 for p in o.data.polygons])
            slots = [{'slot': body.name, 'textures': paths[groups[0][0]]}, {'slot': lens.name, 'textures': paths[groups[0][0]], 'emissive': True}]
        else:
            m = baked_material('M_' + groups[0][0], imgs[groups[0][0]])
            set_mats(o, [m], [0] * len(o.data.polygons))
            slots = [{'slot': m.name, 'textures': paths[groups[0][0]]}]
        manifest[o.name] = slots
        print('SAROTOILET baked', o.name)
    return manifest


def export(objs, manifest):
    rows = {}
    for o in objs:
        me = o.data
        for uv in [u for u in me.uv_layers if u.name != 'Atlas']:
            me.uv_layers.remove(uv)
        bm = bmesh.new()
        bm.from_mesh(me)
        bmesh.ops.triangulate(bm, faces=bm.faces[:])
        bm.to_mesh(me)
        bm.free()
        bpy.ops.object.select_all(action='DESELECT')
        o.select_set(True)
        bpy.context.view_layer.objects.active = o
        path = OUT / 'fbx' / f'{o.name}.fbx'
        bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={'MESH'}, apply_unit_scale=True, apply_scale_options='FBX_SCALE_UNITS',
                                 axis_forward='-Y', axis_up='Z', bake_anim=False, add_leaf_bones=False, mesh_smooth_type='FACE', use_tspace=True)
        lo, hi = bounds(o)
        rows[o.name] = {'fbx': str(path), 'slots': manifest.get(o.name, []), 'triangles': len(me.polygons),
                        'bounds_three_m': [[lo.x, lo.z, -hi.y], [hi.x, hi.z, -lo.y]], 'placement': 'identity (pivot = SARO origin)'}
    # an asymmetric probe (substation's): expected UE centre (200, -400, 600) cm after the importer's yaw 90
    bpy.ops.object.select_all(action='DESELECT')
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation((2, 4, 6)) @ Matrix.Diagonal((.2, .4, .6, 1)))
    me = bpy.data.meshes.new('axis_probe')
    bm.to_mesh(me)
    bm.free()
    probe = bpy.data.objects.new('axis_probe', me)
    bpy.context.scene.collection.objects.link(probe)
    probe.select_set(True)
    bpy.context.view_layer.objects.active = probe
    bpy.ops.export_scene.fbx(filepath=str(OUT / 'fbx' / 'axis_probe.fbx'), use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z', bake_anim=False, add_leaf_bones=False)
    bpy.data.objects.remove(probe, do_unlink=True)
    contract = {'id': SPEC['id'], 'status': 'SOURCE_GENERATED_NATIVE_UNVERIFIED', 'frame': SPEC['scene']['frame'], 'parts': rows,
                'axis_probe_expected_UE_center_cm': [200, -400, 600]}
    (OUT / 'model_contract.json').write_text(json.dumps(contract, indent=2) + '\n')
    return contract


def main():
    reset()
    mats, shell, ctx, props = build_all()
    rep = validate(props, shell, ctx)
    cams, haze = rig(mats)
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT / 'blend' / 'saro_toilet_v2.blend'), compress=True)
    if MODE in ('all', 'layout', 'render'):
        render(cams, haze, mats, 'clay', clay=True)
        if MODE != 'layout':
            render(cams, haze, mats, 'pbr')
    if MODE in ('all', 'bake'):
        haze.hide_render = True
        manifest = bake_and_swap(props, shell, mats)
        haze.hide_render = False
        render(cams, haze, mats, 'baked')
        contract = export(list(props.values()) + [shell], manifest)
        bpy.ops.wm.save_as_mainfile(filepath=str(OUT / 'blend' / 'saro_toilet_v2_baked.blend'), compress=True)
        print('SAROTOILET EXPORT', len(contract['parts']), 'parts')
    print('SAROTOILET DONE', MODE, rep['status'])


main()
