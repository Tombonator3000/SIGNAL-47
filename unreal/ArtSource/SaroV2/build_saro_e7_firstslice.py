"""Build & export Etappe 7 First Slice (SARO Operator Room Desk, CRT contacts, Cable D06, Task Lamp, Shift Log).

Coordinate convention: Three.js metres (x_east, y_up, z_south) -> Blender (x, -z, y) -> UE (100x, 100z, 100y).
Strict mechanical zero-floating / zero-interpenetration / clean manifold normals & zero z-fighting.

Usage:
  blender -b --factory-startup -P build_saro_e7_firstslice.py
"""
from pathlib import Path
import math
import os
import sys
import bpy
import bmesh
from mathutils import Vector

ROOT = Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
import saro_v2_geo as G

EXPORT_DIR = ROOT / 'Export'
TEX_DIR = ROOT / 'textures_e7'
QA_OUT = Path('/home/tom/SIGNAL-47/unreal/Signal47/Saved/UE59/Etappe7')

MAT_DEFS = {
    'M_SaroE7_ConsoleWalnut': {
        'color': (0.18, 0.11, 0.065),
        'roughness': 0.56,
        'base_color_tex': str(TEX_DIR / 'T_SaroE7_ConsoleWalnut_BC.png'),
    },
    'M_SaroE7_BeigeChassis': {
        'color': (0.58, 0.55, 0.46),
        'roughness': 0.50,
        'base_color_tex': str(TEX_DIR / 'T_SaroE7_BeigeChassis_BC.png'),
    },
    'M_SaroE7_ShiftLog': {
        'color': (0.85, 0.83, 0.78),
        'roughness': 0.85,
        'base_color_tex': str(TEX_DIR / 'T_SaroE7_ShiftLog_BC.png'),
    },
    'M_SaroE7_Cable': {
        'color': (0.045, 0.045, 0.048),
        'roughness': 0.62,
        'metallic': 0.05,
        'base_color_tex': str(TEX_DIR / 'T_SaroE7_Cable_BC.png'),
    },
    'M_SaroV2_RubberBase': {'color': (0.032, 0.034, 0.036), 'roughness': 0.78},
    'M_SaroV2_DarkSteel': {'color': (0.052, 0.062, 0.066), 'roughness': 0.42, 'metallic': 0.72},
    'M_SaroV2_BrushedSteel': {'color': (0.48, 0.50, 0.52), 'roughness': 0.30, 'metallic': 0.88},
    'M_SaroV2_TankerGreen': {'color': (0.09, 0.18, 0.14), 'roughness': 0.38, 'metallic': 0.35},
    'M_SaroV2_BeigeEnamel': {'color': (0.50, 0.47, 0.39), 'roughness': 0.46, 'metallic': 0.10},
    'M_SaroV2_CabinetGrey': {'color': (0.17, 0.20, 0.20), 'roughness': 0.48, 'metallic': 0.28},
    'M_SaroV2_Walnut': {'color': (0.16, 0.095, 0.055), 'roughness': 0.48},
    'M_SaroE7_BrassTag': {'color': (0.74, 0.55, 0.20), 'roughness': 0.26, 'metallic': 0.88},
    'M_SaroE7_BulbGlow': {'color': (1.0, 0.86, 0.64), 'roughness': 0.20},
}


def catmull_rom(pts, steps_per_seg: int = 5):
    P = [Vector(p) for p in pts]
    if len(P) < 2:
        return [tuple(p) for p in P]
    ext = [P[0] * 2 - P[1]] + P + [P[-1] * 2 - P[-2]]
    out = []
    for i in range(1, len(ext) - 2):
        p0, p1, p2, p3 = ext[i - 1], ext[i], ext[i + 1], ext[i + 2]
        for s in range(steps_per_seg):
            t = s / steps_per_seg
            t2, t3 = t * t, t * t * t
            v = 0.5 * (
                (2.0 * p1)
                + (-p0 + p2) * t
                + (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * t2
                + (-p0 + 3.0 * p1 - 3.0 * p2 + p3) * t3
            )
            out.append((v.x, v.y, v.z))
    out.append(tuple(P[-1]))
    return out


def add_smooth_tube(g: G.Geo, mat: str, pts, radius: float, sides: int = 16):
    rings = []
    n = len(pts)
    prev_u = None
    for idx, p in enumerate(pts):
        p = Vector(p)
        if idx == 0:
            t = (Vector(pts[1]) - p).normalized()
        elif idx == n - 1:
            t = (p - Vector(pts[-2])).normalized()
        else:
            t = (Vector(pts[idx + 1]) - Vector(pts[idx - 1])).normalized()
        if prev_u is None:
            ref = Vector((0, 1, 0)) if abs(t.y) < 0.90 else Vector((1, 0, 0))
            u = t.cross(ref).normalized()
        else:
            u = (prev_u - t * prev_u.dot(t))
            if u.length < 1e-4:
                u = t.cross(Vector((0, 1, 0)))
            u.normalize()
        prev_u = u
        v = t.cross(u).normalized()
        ring = []
        for k in range(sides):
            a = 2.0 * math.pi * k / sides
            off = u * (math.cos(a) * radius) + v * (math.sin(a) * radius)
            ring.append(g.vert((p.x + off.x, p.y + off.y, p.z + off.z)))
        rings.append((ring, idx / max(1, n - 1)))
    for i in range(n - 1):
        r0, v0 = rings[i]
        r1, v1 = rings[i + 1]
        for k in range(sides):
            kn = (k + 1) % sides
            g.face(
                [r0[k], r0[kn], r1[kn], r1[k]],
                mat,
                smooth=True,
                uv=((k / sides, v0), ((k + 1) / sides, v0), ((k + 1) / sides, v1), (k / sides, v1)),
            )
    c0 = g.vert(pts[0])
    for k in range(sides):
        kn = (k + 1) % sides
        g.face([c0, rings[0][0][kn], rings[0][0][k]], mat, smooth=False)
    c1 = g.vert(pts[-1])
    for k in range(sides):
        kn = (k + 1) % sides
        g.face([c1, rings[-1][0][k], rings[-1][0][kn]], mat, smooth=False)


def clean_mesh_normals(ob, upward_mat: str | None = None):
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    if upward_mat:
        mat_idx = next((i for i, m in enumerate(ob.data.materials) if m and m.name == upward_mat), None)
        if mat_idx is not None:
            checked = 0
            for f in bm.faces:
                if f.material_index == mat_idx:
                    checked += 1
                    f.normal_update()
                    if f.normal.z < 0.0:
                        f.normal_flip()
                        f.normal_update()
                    assert f.normal.z > 0.5, f'{upward_mat} face normal not upward: {f.normal}'
            print(f'{ob.name}: verified {checked} {upward_mat} faces have upward +Z normals')
    bm.to_mesh(ob.data)
    bm.free()
    ob.data.update()


def cyl_center(g: G.Geo, mat: str, center, r: float, h: float, axis: str = 'y', sides: int = 12, cap: bool = True):
    """Wrap G.cyl (which extrudes 0..+h along axis from 'at') so 'center' is the geometric midpoint."""
    cx, cy, cz = center
    if axis == 'y':
        at = (cx, cy - 0.5 * h, cz)
    elif axis == 'x':
        at = (cx - 0.5 * h, cy, cz)
    else:
        at = (cx, cy, cz - 0.5 * h)
    g.cyl(mat, at, r, h, axis=axis, sides=sides, cap=cap)


def build_hero_consoles():
    """Upgrade SM_SaroV2_HeroConsoles cleanly while preserving live CRT screen paths & colliders."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    g = G.Geo()

    # 1. Rear walnut backsplash lip (Y = 0.780..0.850, Z = -4.43) & under-desk knee panel + perforated steel cable tray
    g.box('M_SaroE7_ConsoleWalnut', (0.0, 0.815, -4.430), (6.88, 0.070, 0.032), bevel=0.004)
    g.box('M_SaroV2_DarkSteel', (0.0, 0.560, -4.340), (6.72, 0.400, 0.020), bevel=0.002)
    g.box('M_SaroV2_DarkSteel', (0.0, 0.565, -4.265), (6.60, 0.012, 0.110), bevel=0.002)
    g.box('M_SaroV2_DarkSteel', (0.0, 0.592, -4.212), (6.60, 0.056, 0.010), bevel=0.001)
    g.box('M_SaroV2_DarkSteel', (0.0, 0.592, -4.318), (6.60, 0.056, 0.010), bevel=0.001)
    for bx in (-3.0, -1.5, 0.0, 1.5, 3.0):
        g.box('M_SaroV2_BrushedSteel', (bx, 0.670, -4.290), (0.036, 0.220, 0.018), bevel=0.002)

    # 2. Front edge walnut apron trim + brushed-steel brackets + beveled operator turrets at -1.12 and +1.12
    g.box('M_SaroE7_ConsoleWalnut', (-0.52, 0.7810, -3.505), (1.40, 0.0020, 0.100), bevel=0.0006)
    g.box('M_SaroV2_RubberBase', (0.0, 0.7812, -3.990), (0.50, 0.0024, 0.48), bevel=0.0006)
    for fx in (-0.215, 0.215):
        for fz in (-4.185, -3.775):
            cyl_center(g, 'M_SaroV2_RubberBase', (fx, 0.7832, fz), 0.024, 0.0024, axis='y', sides=14)
    for sx in (-3.25, -1.72, -0.52, 0.52, 1.72, 3.25):
        g.box('M_SaroV2_BrushedSteel', (sx, 0.764, -3.442), (0.075, 0.032, 0.014), bevel=0.002)
        cyl_center(g, 'M_SaroV2_DarkSteel', (sx - 0.022, 0.764, -3.434), 0.004, 0.006, axis='z', sides=8)
        cyl_center(g, 'M_SaroV2_DarkSteel', (sx + 0.022, 0.764, -3.434), 0.004, 0.006, axis='z', sides=8)

    for gx in (-1.12, 1.12):
        g.box('M_SaroV2_RubberBase', (gx, 0.783, -4.18), (0.63, 0.006, 0.24), bevel=0.001)
        g.box('M_SaroV2_DarkSteel', (gx, 0.851, -4.19), (0.62, 0.130, 0.22), bevel=0.005)
        g.box('M_SaroV2_BeigeEnamel', (gx, 0.855, -4.075), (0.58, 0.105, 0.016), bevel=0.002)
        for k in range(5):
            kx = gx - 0.20 + k * 0.10
            cyl_center(g, 'M_SaroV2_BrushedSteel', (kx, 0.852, -4.060), 0.015, 0.016, axis='z', sides=12)
            cyl_center(g, 'M_SaroV2_RubberBase', (kx, 0.852, -4.045), 0.010, 0.008, axis='z', sides=12)

    # 3. East low cabinet credenza around node 301
    cx, cz = 5.69, 0.65
    g.box('M_SaroV2_DarkSteel', (cx, 0.04, cz), (0.50, 0.08, 0.76), bevel=0.003)
    g.box('M_SaroV2_CabinetGrey', (cx, 0.51, cz), (0.54, 0.87, 0.78), bevel=0.004)
    g.box('M_SaroE7_ConsoleWalnut', (cx, 0.962, cz), (0.58, 0.034, 0.82), bevel=0.005)
    for sz in (-0.19, 0.19):
        g.box('M_SaroV2_CabinetGrey', (5.412, 0.51, cz + sz), (0.016, 0.82, 0.365), bevel=0.003)
        g.box('M_SaroV2_BrushedSteel', (5.398, 0.62, cz + sz - (0.12 if sz > 0 else -0.12)), (0.016, 0.11, 0.014), bevel=0.002)

    ob, tris = G.build(g, 'SM_SaroV2_HeroConsoles', MAT_DEFS, {
        'M_SaroE7_ConsoleWalnut': 1.0,
        'M_SaroV2_Walnut': 1.0,
        'M_SaroV2_DarkSteel': 1.0,
        'M_SaroV2_BrushedSteel': 1.0,
        'M_SaroV2_BeigeEnamel': 1.0,
        'M_SaroV2_RubberBase': 1.0,
        'M_SaroV2_CabinetGrey': 1.0,
    })
    clean_mesh_normals(ob)
    exported_tris = G.export_fbx(ob, EXPORT_DIR / 'SM_SaroV2_HeroConsoles.fbx')
    print(f'SM_SaroV2_HeroConsoles exported: {exported_tris} tris')


def add_crt_cable_harness(g: G.Geo, base_x: float, surf_y: float, include_brass_tag: bool = False, side_sign: float = 1.0):
    """Build reusable rear-flank CRT I/O breakout hood, dual cables, P-clip, desk grommet & under-desk tray clamp."""
    def sx(dx: float) -> float:
        return base_x + side_sign * dx

    g.box('M_SaroE7_BeigeChassis', (sx(0.320), 0.838, -4.115), (0.070, 0.096, 0.114), bevel=0.004)
    g.box('M_SaroV2_DarkSteel', (sx(0.358), 0.838, -4.115), (0.010, 0.068, 0.086), bevel=0.002)
    g.box('M_SaroV2_RubberBase', (sx(0.373), 0.832, -4.132), (0.022, 0.028, 0.034), bevel=0.002)
    for k in range(5):
        rx = sx(0.388 + k * 0.0060)
        rr = 0.0126 - k * 0.0008
        cyl_center(g, 'M_SaroV2_RubberBase', (rx, 0.832, -4.132), rr, 0.0042, axis='x', sides=12)

    # Physical desk cable grommet seated flush on blotter/desk top (surf_y) with under-desk sleeve
    cyl_center(g, 'M_SaroV2_BrushedSteel', (sx(0.515), surf_y + 0.0025, -4.085), 0.030, 0.005, axis='y', sides=20)
    cyl_center(g, 'M_SaroV2_RubberBase', (sx(0.515), surf_y + 0.0038, -4.085), 0.021, 0.006, axis='y', sides=18)
    cyl_center(g, 'M_SaroV2_DarkSteel', (sx(0.515), 0.758, -4.085), 0.020, 0.048, axis='y', sides=16)

    # Cable termination clamp inside under-desk steel cable tray (joins power, coax, and lamp cord cleanly)
    g.box('M_SaroV2_DarkSteel', (sx(0.395), 0.582, -4.272), (0.110, 0.026, 0.038), bevel=0.002)

    power_ctrl = [
        (sx(0.373), 0.832, -4.132),
        (sx(0.404), 0.818, -4.134),
        (sx(0.422), 0.800, -4.136),  # brass tag collar
        (sx(0.456), 0.794, -4.134),  # P-clip saddle on surface
        (sx(0.492), 0.796, -4.116),
        (sx(0.515), 0.784, -4.096),  # enters rear half of lit desk grommet
        (sx(0.515), 0.736, -4.096),
        (sx(0.475), 0.652, -4.175),
        (sx(0.412), 0.592, -4.252),
        (sx(0.355), 0.582, -4.272),
    ]
    add_smooth_tube(g, 'M_SaroE7_Cable', catmull_rom(power_ctrl, 4), radius=0.0076, sides=16)

    cyl_center(g, 'M_SaroV2_BrushedSteel', (sx(0.372), 0.852, -4.088), 0.0094, 0.022, axis='x', sides=12)
    cyl_center(g, 'M_SaroV2_RubberBase', (sx(0.389), 0.852, -4.088), 0.0078, 0.016, axis='x', sides=10)
    coax_ctrl = [
        (sx(0.372), 0.852, -4.088),
        (sx(0.408), 0.832, -4.094),
        (sx(0.448), 0.802, -4.100),  # >= 34 mm clear in +Z from P-clip saddle
        (sx(0.492), 0.795, -4.076),
        (sx(0.515), 0.784, -4.074),  # enters front half of lit desk grommet
        (sx(0.515), 0.736, -4.074),
        (sx(0.495), 0.652, -4.155),
        (sx(0.435), 0.594, -4.236),
        (sx(0.404), 0.576, -4.256),
    ]
    add_smooth_tube(g, 'M_SaroV2_RubberBase', catmull_rom(coax_ctrl, 4), radius=0.0054, sides=12)

    if include_brass_tag:
        cyl_center(g, 'M_SaroV2_RubberBase', (sx(0.422), 0.800, -4.136), 0.0108, 0.012, axis='x', sides=12)
        g.box('M_SaroV2_RubberBase', (sx(0.422), 0.787, -4.105), (0.008, 0.006, 0.064), bevel=0.0005)
        g.box('M_SaroE7_BrassTag', (sx(0.422), surf_y + 0.0022, -4.064), (0.044, 0.0044, 0.022), yaw=0.18 * side_sign, bevel=0.0006)
        cyl_center(g, 'M_SaroV2_BrushedSteel', (sx(0.422), surf_y + 0.0048, -4.072), 0.0048, 0.0032, axis='y', sides=12)
        cyl_center(g, 'M_SaroV2_DarkSteel', (sx(0.422), surf_y + 0.0056, -4.072), 0.0024, 0.0024, axis='y', sides=10)

    # P-clip saddle + brushed-steel mounting bracket + screw head seated cleanly onto surf_y
    cyl_center(g, 'M_SaroV2_BrushedSteel', (sx(0.456), 0.794, -4.134), 0.0135, 0.018, axis='x', sides=12)
    g.box('M_SaroV2_BrushedSteel', (sx(0.456), surf_y + 0.0036, -4.150), (0.042, 0.0072, 0.026), bevel=0.001)
    cyl_center(g, 'M_SaroV2_DarkSteel', (sx(0.456), surf_y + 0.0091, -4.156), 0.0045, 0.004, axis='y', sides=10)


def add_d08_tape_transport(g: G.Geo):
    """Build 1986 instrumentation tape transport deck, 3-head block, guide/pinch rollers, 1/2-inch tape & 5 transport keys."""
    # Flush steel transport chassis below reels (X = -5.386..-5.363, clear of patch panel Y <= 1.14 & reels Y >= 1.365)
    g.box('M_SaroV2_DarkSteel', (-5.3835, 1.245, -4.050), (0.005, 0.118, 0.620), bevel=0.002)

    # 2 outer brushed-steel guide rollers with rear flange washers & dark steel center bolts
    for gz in (-4.315, -3.785):
        cyl_center(g, 'M_SaroV2_BrushedSteel', (-5.381, 1.300, gz), 0.019, 0.003, axis='x', sides=18)
        cyl_center(g, 'M_SaroV2_BrushedSteel', (-5.374, 1.300, gz), 0.015, 0.020, axis='x', sides=18)
        cyl_center(g, 'M_SaroV2_DarkSteel', (-5.374, 1.300, gz), 0.006, 0.023, axis='x', sides=12)

    # Left tension roller & right capstan/rubber pinch roller
    cyl_center(g, 'M_SaroV2_BrushedSteel', (-5.374, 1.258, -4.165), 0.013, 0.020, axis='x', sides=18)
    cyl_center(g, 'M_SaroV2_DarkSteel', (-5.374, 1.258, -4.165), 0.005, 0.023, axis='x', sides=12)

    cyl_center(g, 'M_SaroV2_RubberBase', (-5.374, 1.258, -3.935), 0.0145, 0.020, axis='x', sides=18)
    cyl_center(g, 'M_SaroV2_BrushedSteel', (-5.374, 1.258, -3.935), 0.0065, 0.023, axis='x', sides=12)

    # Central 3-head magnetic read/write headblock + brass calibration plate
    g.box('M_SaroV2_DarkSteel', (-5.374, 1.272, -4.050), (0.020, 0.044, 0.096), bevel=0.003)
    for hz in (-4.082, -4.050, -4.018):
        g.box('M_SaroV2_BrushedSteel', (-5.374, 1.250, hz), (0.016, 0.014, 0.016), bevel=0.0015)
    g.box('M_SaroE7_BrassTag', (-5.3635, 1.278, -4.050), (0.0025, 0.012, 0.048), bevel=0.0005)

    # Physical 1/2" instrumentation tape threading reels -> outer guides -> tension/capstan rollers -> headblock
    tape_ctrl = [
        (-5.374, 1.430, -4.316),
        (-5.374, 1.345, -4.326),
        (-5.374, 1.292, -4.327),
        (-5.374, 1.268, -4.255),
        (-5.374, 1.243, -4.165),
        (-5.374, 1.244, -4.050),
        (-5.374, 1.243, -3.935),
        (-5.374, 1.268, -3.845),
        (-5.374, 1.292, -3.773),
        (-5.374, 1.345, -3.774),
        (-5.374, 1.430, -3.784),
    ]
    add_smooth_tube(g, 'M_SaroE7_Cable', catmull_rom(tape_ctrl, 4), radius=0.0036, sides=8)

    # 5 physical transport keys along lower edge (center STOP key in dark rubber; +0.5 mm plate overlap)
    for idx, kz in enumerate((-4.17, -4.11, -4.05, -3.99, -3.93)):
        g.box('M_SaroV2_DarkSteel', (-5.3785, 1.202, kz), (0.007, 0.022, 0.036), bevel=0.001)
        key_mat = 'M_SaroV2_RubberBase' if idx == 2 else 'M_SaroV2_BrushedSteel'
        g.box(key_mat, (-5.372, 1.202, kz), (0.014, 0.016, 0.028), bevel=0.0015)


def add_d12_printer_station(g: G.Geo):
    """Build D12 east-wall power/data junction box, EMT conduit to overhead tray, P-clipped printer cables & output tray."""
    # 1. East-wall power/data junction box above dado chair rail (Y=0.951..0.999) and clear of RX rack/shelf
    g.box('M_SaroV2_DarkSteel', (5.970, 1.065, -1.04), (0.044, 0.120, 0.088), bevel=0.003)
    g.box('M_SaroV2_BrushedSteel', (5.946, 1.065, -1.04), (0.005, 0.100, 0.072), bevel=0.001)
    g.box('M_SaroE7_BrassTag', (5.943, 1.103, -1.04), (0.0025, 0.012, 0.042), bevel=0.0005)
    cyl_center(g, 'M_SaroV2_RubberBase', (5.938, 1.043, -1.062), 0.011, 0.016, axis='x', sides=12)
    cyl_center(g, 'M_SaroV2_BrushedSteel', (5.938, 1.043, -1.018), 0.009, 0.016, axis='x', sides=12)

    # 2. Vertical EMT steel conduit up into east-wall cable ladder tray (X=5.78, Y=2.60) + 2 wall clamps
    conduit_pts = [
        (5.972, 1.120, -1.04),
        (5.972, 1.80, -1.04),
        (5.972, 2.50, -1.04),
        (5.940, 2.58, -1.04),
        (5.820, 2.60, -1.04),
    ]
    add_smooth_tube(g, 'M_SaroV2_BrushedSteel', catmull_rom(conduit_pts, 4), radius=0.0095, sides=10)
    for cy in (1.50, 2.08):
        g.box('M_SaroV2_DarkSteel', (5.976, cy, -1.04), (0.028, 0.020, 0.042), bevel=0.001)

    # 3. Parallel non-crossing power & serial data cables to rear of dot-matrix printer (5.62, 0.74, -0.40) + dual desk P-clip
    pwr_pts = [
        (5.938, 1.043, -1.062),
        (5.912, 0.900, -1.052),
        (5.892, 0.750, -0.955),
        (5.886, 0.749, -0.840),
        (5.862, 0.752, -0.680),
        (5.812, 0.780, -0.575),
    ]
    add_smooth_tube(g, 'M_SaroE7_Cable', catmull_rom(pwr_pts, 4), radius=0.0068, sides=12)
    data_pts = [
        (5.938, 1.043, -1.018),
        (5.882, 0.900, -1.002),
        (5.860, 0.748, -0.920),
        (5.856, 0.748, -0.840),
        (5.834, 0.752, -0.675),
        (5.786, 0.782, -0.560),
    ]
    add_smooth_tube(g, 'M_SaroV2_RubberBase', catmull_rom(data_pts, 4), radius=0.0052, sides=10)
    cyl_center(g, 'M_SaroV2_BrushedSteel', (5.886, 0.749, -0.840), 0.0095, 0.016, axis='z', sides=12)
    cyl_center(g, 'M_SaroV2_BrushedSteel', (5.856, 0.748, -0.840), 0.0080, 0.016, axis='z', sides=12)
    g.box('M_SaroV2_BrushedSteel', (5.876, 0.7435, -0.840), (0.056, 0.007, 0.020), bevel=0.001)
    cyl_center(g, 'M_SaroV2_DarkSteel', (5.900, 0.7480, -0.840), 0.0030, 0.003, axis='y', sides=8)

    # 4. 1986 steel printout tray + green-bar sheet (upward +Y/+Z normal) & pencil on north half of printer table (Y=0.7400)
    g.box('M_SaroV2_DarkSteel', (5.560, 0.7430, -0.880), (0.260, 0.006, 0.220), bevel=0.001)
    g.box('M_SaroV2_DarkSteel', (5.687, 0.7570, -0.880), (0.006, 0.028, 0.220), bevel=0.001)
    g.box('M_SaroV2_DarkSteel', (5.560, 0.7570, -0.987), (0.260, 0.028, 0.006), bevel=0.001)
    g.box('M_SaroV2_DarkSteel', (5.560, 0.7570, -0.773), (0.260, 0.028, 0.006), bevel=0.001)
    # Upward-facing printout sheet inside tray (single quad matches clean_mesh_normals upward_mat check)
    sx0, sx1, sy_top, sz0, sz1 = 5.450, 5.660, 0.748, -0.965, -0.795
    g.quad(
        [(sx0, sy_top, sz0), (sx0, sy_top, sz1), (sx1, sy_top, sz1), (sx1, sy_top, sz0)],
        'M_SaroE7_ShiftLog',
        uv=((0.515, 0.805), (0.515, 0.195), (0.970, 0.195), (0.970, 0.805)),
        smooth=True,
    )
    # Pencil resting flush on printout sheet inside tray (bottom 0.7520-0.0040=0.7480, Z=-0.940..-0.818)
    cyl_center(g, 'M_SaroE7_BrassTag', (5.520, 0.7520, -0.885), 0.0040, 0.110, axis='z', sides=6)
    cyl_center(g, 'M_SaroV2_DarkSteel', (5.520, 0.7520, -0.824), 0.0022, 0.012, axis='z', sides=6)


def add_a04_radio_bench_conduit(g: G.Geo):
    """Build A04 south-wall RF/power junction box above dado rail, EMT conduit to south tray & clipped radio bench harness."""
    # 1. South-wall RF/power junction box (Z=4.485 wall, X=-1.55 clears south door frame -1.865 and wall notes >= -0.68)
    g.box('M_SaroV2_DarkSteel', (-1.550, 1.065, 4.462), (0.092, 0.120, 0.044), bevel=0.003)
    g.box('M_SaroV2_BrushedSteel', (-1.550, 1.065, 4.438), (0.074, 0.100, 0.005), bevel=0.001)
    g.box('M_SaroE7_BrassTag', (-1.550, 1.103, 4.435), (0.042, 0.012, 0.0025), bevel=0.0005)
    cyl_center(g, 'M_SaroV2_RubberBase', (-1.572, 1.043, 4.430), 0.011, 0.016, axis='z', sides=12)
    cyl_center(g, 'M_SaroV2_BrushedSteel', (-1.528, 1.043, 4.430), 0.009, 0.016, axis='z', sides=12)

    # 2. Vertical EMT conduit straight up into south-wall cable ladder tray (Y=2.60, Z=4.30) + 2 wall clamps
    conduit_pts = [
        (-1.550, 1.120, 4.464),
        (-1.550, 1.850, 4.464),
        (-1.550, 2.500, 4.464),
        (-1.550, 2.580, 4.430),
        (-1.550, 2.600, 4.320),
    ]
    add_smooth_tube(g, 'M_SaroV2_BrushedSteel', catmull_rom(conduit_pts, 4), radius=0.0095, sides=10)
    for cy in (1.65, 2.25):
        g.box('M_SaroV2_DarkSteel', (-1.550, cy, 4.468), (0.042, 0.020, 0.028), bevel=0.001)

    # 3. Parallel non-crossing RF coax & AC trunk clearing dado rail (Z>=4.460) down into wall dual P-clip (Y=0.84, Z=4.468)
    coax_cb_pts = [
        (-1.572, 1.043, 4.430),
        (-1.572, 0.960, 4.428),
        (-1.572, 0.830, 4.468),
        (-1.460, 0.808, 4.375),
        (-1.290, 0.785, 4.240),
    ]
    add_smooth_tube(g, 'M_SaroV2_RubberBase', catmull_rom(coax_cb_pts, 4), radius=0.0052, sides=10)

    trunk_pts = [
        (-1.528, 1.043, 4.430),
        (-1.528, 0.960, 4.428),
        (-1.528, 0.856, 4.468),
        (-1.260, 0.856, 4.468),
        (-0.950, 0.856, 4.468),
        (-0.250, 0.856, 4.468),
        (+0.180, 0.856, 4.468),
        (+0.350, 0.856, 4.468),
        (+0.380, 0.840, 4.400),
        (+0.420, 0.785, 4.240),  # reel_tc510 rear
    ]
    add_smooth_tube(g, 'M_SaroE7_Cable', catmull_rom(trunk_pts, 4), radius=0.0064, sides=12)

    # Clipped spurs to cbBase right input (-1.24, 0.785, 4.24) & terminal_3278 (-0.05, 0.790, 4.27)
    cb_spur_pts = [
        (-1.260, 0.856, 4.468),
        (-1.250, 0.828, 4.365),
        (-1.240, 0.785, 4.240),
    ]
    add_smooth_tube(g, 'M_SaroE7_Cable', catmull_rom(cb_spur_pts, 4), radius=0.0054, sides=10)
    term_spur_pts = [
        (-0.250, 0.856, 4.468),
        (-0.150, 0.835, 4.395),
        (-0.050, 0.790, 4.270),
    ]
    add_smooth_tube(g, 'M_SaroV2_RubberBase', catmull_rom(term_spur_pts, 4), radius=0.0052, sides=10)

    # Dual P-clip saddle under junction box + 4 horizontal wall P-clips holding trunk & spur T-split cleanly to south wall (Z=4.484)
    cyl_center(g, 'M_SaroV2_BrushedSteel', (-1.572, 0.830, 4.468), 0.0080, 0.016, axis='x', sides=12)
    cyl_center(g, 'M_SaroV2_BrushedSteel', (-1.528, 0.856, 4.468), 0.0092, 0.016, axis='x', sides=12)
    g.box('M_SaroV2_BrushedSteel', (-1.550, 0.843, 4.477), (0.064, 0.044, 0.008), bevel=0.001)
    cyl_center(g, 'M_SaroV2_DarkSteel', (-1.550, 0.843, 4.471), 0.0030, 0.004, axis='z', sides=8)
    for px in (-1.260, -0.950, -0.250, +0.350):
        cyl_center(g, 'M_SaroV2_BrushedSteel', (px, 0.856, 4.468), 0.0092, 0.016, axis='x', sides=12)
        g.box('M_SaroV2_BrushedSteel', (px, 0.856, 4.477), (0.022, 0.028, 0.008), bevel=0.001)


def add_d11_underdesk_power(g: G.Geo):
    """Build 1986 under-desk isolation line conditioner, floor AC wall junction box & dual trunks to tray."""
    cx, cz = -0.36, -4.02
    # 4 rubber vibration feet seated flush on VCT floor Y = 0.000..0.012
    for fx in (-0.49, -0.23):
        for fz in (-4.10, -3.94):
            cyl_center(g, 'M_SaroV2_RubberBase', (fx, 0.006, fz), 0.016, 0.012, axis='y', sides=14)

    # Heavy beveled 1986 enclosure (Y = 0.012..0.147, Z = -4.13..-3.91)
    g.box('M_SaroV2_DarkSteel', (cx, 0.021, cz), (0.344, 0.018, 0.224), bevel=0.003)
    g.box('M_SaroE7_BeigeChassis', (cx, 0.0885, cz), (0.340, 0.117, 0.220), bevel=0.006)

    # Top brushed-steel recessed carry bar
    for hx in (cx - 0.085, cx + 0.085):
        cyl_center(g, 'M_SaroV2_DarkSteel', (hx, 0.151, cz), 0.009, 0.010, axis='y', sides=12)
    g.box('M_SaroV2_BrushedSteel', (cx, 0.159, cz), (0.190, 0.010, 0.020), bevel=0.003)

    # Front brushed-steel faceplate (Z = -3.908 facing +Z toward D11 camera)
    g.box('M_SaroV2_BrushedSteel', (cx, 0.086, -3.908), (0.300, 0.090, 0.008), bevel=0.002)
    # Recessed dark-steel breaker bezel + rocker toggle
    g.box('M_SaroV2_DarkSteel', (-0.465, 0.090, -3.903), (0.026, 0.036, 0.008), bevel=0.001)
    g.box('M_SaroV2_RubberBase', (-0.465, 0.092, -3.897), (0.014, 0.022, 0.010), pitch=0.22, bevel=0.001)
    # Cylindrical brass fuse cap & patinated brass asset plate
    cyl_center(g, 'M_SaroE7_BrassTag', (-0.422, 0.090, -3.901), 0.009, 0.012, axis='z', sides=14)
    g.box('M_SaroE7_BrassTag', (-0.355, 0.104, -3.902), (0.070, 0.022, 0.004), bevel=0.0006)
    # 3 horizontal recessed dark-steel ventilation louvers
    for ly in (0.106, 0.088, 0.070):
        g.box('M_SaroV2_DarkSteel', (-0.255, ly, -3.903), (0.072, 0.009, 0.006), bevel=0.001)

    # Floor-level north-wall AC junction box flush to North_below_sill (-4.493) + brass conduit collar
    g.box('M_SaroV2_BrushedSteel', (-0.58, 0.125, -4.465), (0.110, 0.110, 0.058), bevel=0.003)
    g.box('M_SaroV2_DarkSteel', (-0.58, 0.125, -4.435), (0.088, 0.088, 0.006), bevel=0.001)
    cyl_center(g, 'M_SaroE7_BrassTag', (-0.58, 0.125, -4.428), 0.014, 0.012, axis='z', sides=14)
    # Rear inlet collars on conditioner (wall feed at X=-0.44, dual trunks at X=-0.31 & -0.24)
    cyl_center(g, 'M_SaroV2_RubberBase', (-0.44, 0.075, -4.132), 0.014, 0.014, axis='z', sides=12)
    cyl_center(g, 'M_SaroV2_RubberBase', (-0.31, 0.082, -4.132), 0.013, 0.014, axis='z', sides=12)
    cyl_center(g, 'M_SaroV2_RubberBase', (-0.24, 0.082, -4.132), 0.011, 0.014, axis='z', sides=12)

    # Heavy AC wall feed from wall collar to conditioner rear inlet (Y >= 0.020, Z <= -4.130)
    wall_feed_pts = [
        (-0.58, 0.125, -4.426),
        (-0.555, 0.064, -4.370),
        (-0.505, 0.028, -4.285),
        (-0.460, 0.038, -4.205),
        (-0.440, 0.075, -4.130),
    ]
    add_smooth_tube(g, 'M_SaroE7_Cable', catmull_rom(wall_feed_pts, 4), radius=0.0095, sides=14)

    # Dual parallel non-crossing supply trunks (70 mm apart in X) rising to under-desk cable tray (Y=0.578, Z=-4.272)
    trunk_a_pts = [
        (-0.310, 0.082, -4.130),
        (-0.310, 0.095, -4.215),
        (-0.310, 0.195, -4.285),
        (-0.310, 0.390, -4.298),
        (-0.310, 0.495, -4.298),
        (-0.310, 0.578, -4.272),
    ]
    add_smooth_tube(g, 'M_SaroE7_Cable', catmull_rom(trunk_a_pts, 4), radius=0.0080, sides=12)

    trunk_b_pts = [
        (-0.240, 0.082, -4.130),
        (-0.240, 0.095, -4.215),
        (-0.240, 0.195, -4.285),
        (-0.240, 0.390, -4.298),
        (-0.240, 0.495, -4.298),
        (-0.240, 0.578, -4.272),
    ]
    add_smooth_tube(g, 'M_SaroV2_RubberBase', catmull_rom(trunk_b_pts, 4), radius=0.0064, sides=12)

    # Dual brushed-steel P-clips seated inside knee panel height (Y=0.360..0.760) bridging Z=-4.330..-4.298 + tray strain clamp
    for py in (0.390, 0.495):
        cyl_center(g, 'M_SaroV2_BrushedSteel', (-0.310, py, -4.298), 0.0110, 0.016, axis='y', sides=12)
        cyl_center(g, 'M_SaroV2_BrushedSteel', (-0.240, py, -4.298), 0.0094, 0.016, axis='y', sides=12)
        g.box('M_SaroV2_BrushedSteel', (-0.275, py, -4.319), (0.115, 0.022, 0.026), bevel=0.001)
        cyl_center(g, 'M_SaroV2_DarkSteel', (-0.275, py, -4.304), 0.0035, 0.004, axis='z', sides=8)
    g.box('M_SaroV2_BrushedSteel', (-0.275, 0.578, -4.272), (0.110, 0.026, 0.028), bevel=0.002)


def build_operator_desk_kit():
    """Hero First Slice Kit (Etappe 7 D05/D06/D08/D09/D10/D12) for SARO Operator Desk + Tape + Printer Station."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    g = G.Geo()

    # A. Slate Writing Blotter Pad (X = +0.28..+0.86, Z = -4.22..-3.60 — clears SM_Lived_ControlDressing mug at (.92, -3.62) & tape at (.62, -3.50))
    g.box('M_SaroV2_DarkSteel', (0.57, 0.7799, -3.910), (0.58, 0.0050, 0.620), bevel=0.0008)
    by = 0.7824  # Exact top of blotter pad

    # B. D06 — Rear-Flank I/O Breakout Hood + Cables across crtCenter (with unique BrassTag), crtLeft (+X) & crtRight (-X inward visible)
    add_crt_cable_harness(g, 0.0, by, include_brass_tag=True, side_sign=1.0)
    add_crt_cable_harness(g, -2.15, 0.7800, include_brass_tag=False, side_sign=1.0)
    add_crt_cable_harness(g, +2.15, 0.7800, include_brass_tag=False, side_sign=-1.0)
    add_d08_tape_transport(g)
    add_d12_printer_station(g)
    add_a04_radio_bench_conduit(g)
    add_d11_underdesk_power(g)

    # C. D10 — Articulated 1986 Architect Desk Lamp (stands cleanly ON blotter at X = +0.76, Z = -4.08)
    lx, lz = 0.76, -4.08
    cyl_center(g, 'M_SaroV2_DarkSteel', (lx, by + 0.0058, lz), 0.092, 0.016, axis='y', sides=24)
    cyl_center(g, 'M_SaroV2_BrushedSteel', (lx, by + 0.0165, lz), 0.070, 0.008, axis='y', sides=20)
    cyl_center(g, 'M_SaroV2_DarkSteel', (lx, by + 0.040, lz), 0.018, 0.048, axis='y', sides=14)
    g.box('M_SaroV2_DarkSteel', (lx - 0.045, by + 0.022, lz + 0.032), (0.022, 0.008, 0.014), bevel=0.001)
    elbow = (lx + 0.02, 1.12, lz - 0.09)
    head = (0.55, 1.15, -3.82)
    for d_off in (-0.011, 0.011):
        add_smooth_tube(g, 'M_SaroV2_BrushedSteel', [(lx + d_off, by + 0.057, lz), (elbow[0] + d_off, elbow[1], elbow[2])], 0.0045, 8)
    cyl_center(g, 'M_SaroV2_DarkSteel', elbow, 0.014, 0.036, axis='x', sides=12)
    add_smooth_tube(g, 'M_SaroV2_BrushedSteel', [elbow, head], 0.0065, 10)
    lamp_cord_ctrl = [
        (lx, by + 0.008, lz - 0.086),
        (lx + 0.02, by + 0.006, lz - 0.16),
        (lx + 0.025, by + 0.005, -4.34),
        (lx + 0.025, 0.774, -4.375),
        (lx + 0.015, 0.660, -4.315),
        (0.435, 0.582, -4.272),
    ]
    add_smooth_tube(g, 'M_SaroE7_Cable', catmull_rom(lamp_cord_ctrl, 4), radius=0.0042, sides=10)

    # Solid single-shell water-tight drafting shade + connected brass bulb socket + frosted bulb
    hx, hy, hz = head
    cyl_center(g, 'M_SaroV2_TankerGreen', (hx, hy + 0.034, hz), 0.026, 0.056, axis='y', sides=16)
    g.lathe('M_SaroV2_TankerGreen', (hx - 0.02, hy - 0.052, hz + 0.02), [
        (0.001, 0.086),
        (0.030, 0.084),
        (0.054, 0.068),
        (0.098, 0.032),
        (0.114, 0.002),
        (0.112, 0.000),
        (0.106, 0.002),
        (0.088, 0.028),
        (0.044, 0.062),
        (0.001, 0.072),
    ], sides=24, axis='y', cap=False)
    cyl_center(g, 'M_SaroE7_BrassTag', (hx - 0.02, hy + 0.002, hz + 0.02), 0.015, 0.042, axis='y', sides=12)
    g.lathe('M_SaroE7_BulbGlow', (hx - 0.02, hy - 0.024, hz + 0.02), [
        (0.001, 0.000),
        (0.021, 0.012),
        (0.023, 0.026),
        (0.012, 0.036),
        (0.001, 0.038),
    ], sides=14, axis='y', cap=False)

    # D. D09 — Open Hardbound SARO SHIFT LOG + Curled Dot-Matrix Printout + Pencil (seated comfortably on blotter, clear of mug & tape)
    lx0, lz0 = 0.44, -3.84
    yaw_book = -0.09
    cy_, sy_ = math.cos(yaw_book), math.sin(yaw_book)

    def B(dx, dy, dz):
        return (lx0 + dx * cy_ + dz * sy_, by + dy, lz0 - dx * sy_ + dz * cy_)

    hw, hd = 0.140, 0.098
    g.box('M_SaroV2_DarkSteel', B(0.0, 0.0001, 0.0), (hw * 2.06, 0.0046, hd * 2.06), yaw=yaw_book, bevel=0.0006)
    p_l0 = B(-hw, 0.0080, -hd)
    p_l1 = B(-0.003, 0.0046, -hd)
    p_l2 = B(-0.003, 0.0046, hd)
    p_l3 = B(-hw, 0.0080, hd)
    g.quad([p_l0, p_l3, p_l2, p_l1], 'M_SaroE7_ShiftLog', uv=((0.035, 0.805), (0.035, 0.195), (0.255, 0.195), (0.255, 0.805)), smooth=True)
    p_r0 = B(0.003, 0.0046, -hd)
    p_r1 = B(hw, 0.0085, -hd)
    p_r2 = B(hw, 0.0085, hd)
    p_r3 = B(0.003, 0.0046, hd)
    g.quad([p_r0, p_r3, p_r2, p_r1], 'M_SaroE7_ShiftLog', uv=((0.260, 0.805), (0.260, 0.195), (0.485, 0.195), (0.485, 0.805)), smooth=True)
    g.quad([B(-hw, 0.0008, -hd), B(-hw, 0.0008, hd), p_l3, p_l0], 'M_SaroE7_BeigeChassis')
    g.quad([B(hw, 0.0008, hd), B(hw, 0.0008, -hd), p_r1, p_r2], 'M_SaroE7_BeigeChassis')
    g.quad([B(-hw, 0.0008, hd), B(-0.003, 0.0008, hd), p_l2, p_l3], 'M_SaroE7_BeigeChassis')
    g.quad([B(0.003, 0.0008, hd), B(hw, 0.0008, hd), p_r2, p_r3], 'M_SaroE7_BeigeChassis')
    g.quad([B(-0.003, 0.0008, -hd), B(-hw, 0.0008, -hd), p_l0, p_l1], 'M_SaroE7_BeigeChassis')
    g.quad([B(hw, 0.0008, -hd), B(0.003, 0.0008, -hd), p_r0, p_r1], 'M_SaroE7_BeigeChassis')

    # Fan-fold green-bar tractor-fed dot-matrix printout (shifted back-left to clear mug & tape roll completely)
    px0, pz0 = 0.72, -3.79
    yaw_sh = 0.14
    cs, ss = math.cos(yaw_sh), math.sin(yaw_sh)

    def P(dx, dy, dz):
        return (px0 + dx * cs + dz * ss, by + dy, pz0 - dx * ss + dz * cs)

    pw, pd = 0.105, 0.118
    grid_n = 4
    verts_grid, uvs_grid = [], []
    for iy in range(grid_n + 1):
        row_v, row_uv = [], []
        tz = iy / grid_n
        dz = -pd + 2.0 * pd * tz
        for ix in range(grid_n + 1):
            tx = ix / grid_n
            dx = -pw + 2.0 * pw * tx
            curl = max(0.0, tx - 0.35) * max(0.0, tz - 0.45)
            lift = (-0.0020 if ix == 0 and iy == 0 else 0.0016) + (curl ** 1.4) * 0.032
            row_v.append(g.vert(P(dx, lift, dz)))
            row_uv.append((0.515 + 0.455 * tx, 0.195 + 0.610 * (1.0 - tz)))
        verts_grid.append(row_v)
        uvs_grid.append(row_uv)
    for iy in range(grid_n):
        for ix in range(grid_n):
            g.face(
                [verts_grid[iy][ix], verts_grid[iy + 1][ix], verts_grid[iy + 1][ix + 1], verts_grid[iy][ix + 1]],
                'M_SaroE7_ShiftLog',
                smooth=True,
                uv=(uvs_grid[iy][ix], uvs_grid[iy + 1][ix], uvs_grid[iy + 1][ix + 1], uvs_grid[iy][ix + 1]),
            )

    cyl_center(g, 'M_SaroE7_BrassTag', (0.600, by + 0.0024, -3.79), 0.0044, 0.160, axis='z', sides=6)

    ob, tris = G.build(g, 'SM_SaroE7_OperatorDeskKit', MAT_DEFS, {
        'M_SaroE7_ConsoleWalnut': 1.0,
        'M_SaroE7_BeigeChassis': 1.0,
        'M_SaroE7_ShiftLog': 1.0,
        'M_SaroE7_Cable': 1.0,
        'M_SaroV2_RubberBase': 1.0,
        'M_SaroV2_DarkSteel': 1.0,
        'M_SaroV2_BrushedSteel': 1.0,
        'M_SaroV2_TankerGreen': 1.0,
        'M_SaroE7_BrassTag': 1.0,
        'M_SaroE7_BulbGlow': 1.0,
    })
    clean_mesh_normals(ob, upward_mat='M_SaroE7_ShiftLog')
    exported_tris = G.export_fbx(ob, EXPORT_DIR / 'SM_SaroE7_OperatorDeskKit.fbx')
    print(f'SM_SaroE7_OperatorDeskKit exported: {exported_tris} tris')

    blend_path = QA_OUT / 'SaroE7_FirstSlice_QA.blend'
    blend_path.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(blend_path))

    G.QA_DIR = QA_OUT
    G.render_qa('blender_e7', [
        ('D06_cable_rear', (0.60, 0.95, -3.72), (0.43, 0.81, -4.10)),
        ('A03_crtLeft_cable', (-1.55, 0.96, -3.68), (-1.73, 0.81, -4.10)),
        ('A04_crtRight_cable', (1.55, 0.96, -3.68), (1.73, 0.81, -4.10)),
        ('D08_tape_transport', (-4.82, 1.38, -3.55), (-5.38, 1.32, -4.05)),
        ('D12_printer_station', (4.85, 1.18, -0.25), (5.75, 0.86, -0.88)),
        ('D09_log_lamp', (0.35, 1.15, -3.38), (0.62, 0.80, -3.85)),
        ('A04_radio_bench', (-0.58, 1.50, 1.05), (-0.58, 1.40, 4.38)),
        ('D11_underdesk_power', (-1.25, 0.46, -2.35), (-0.32, 0.14, -4.00)),
    ], lens=38.0)

    # Brightly lit AHa-3D orthographic side X-ray cross-section (plug, strain relief, cable arch, P-clip, trough + CRT pad)
    sc = bpy.context.scene
    w_bg = bpy.data.worlds.new('XRay_W')
    sc.world = w_bg
    w_bg.use_nodes = True
    w_bg.node_tree.nodes['Background'].inputs[0].default_value = (0.72, 0.74, 0.78, 1.0)
    w_bg.node_tree.nodes['Background'].inputs[1].default_value = 1.4
    cam_data = bpy.data.cameras.new('AHa3D_Xray')
    cam_data.type = 'ORTHO'
    cam_data.ortho_scale = 0.55
    cam_data.clip_start = 0.01
    cam_obj = bpy.data.objects.new('AHa3D_Xray', cam_data)
    sc.collection.objects.link(cam_obj)
    sc.camera = cam_obj
    cam_obj.location = Vector((0.72, 4.30, 0.76))
    cam_obj.rotation_euler = (Vector((0.28, 4.30, 0.76)) - cam_obj.location).to_track_quat('-Z', 'Y').to_euler()
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = 16
    sc.render.resolution_x, sc.render.resolution_y = 1024, 768
    key_l = bpy.data.objects.new('XRay_Key', bpy.data.lights.new('XRay_Key', 'AREA'))
    sc.collection.objects.link(key_l)
    key_l.data.energy = 80.0
    key_l.data.size = 1.5
    key_l.location = Vector((0.85, 3.85, 1.05))
    sc.render.filepath = str(QA_OUT / 'AHa3D_xray_cable_contact.png')
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    if os.environ.get('S47_E7_ONLY_DESK_KIT') != '1':
        build_hero_consoles()
    build_operator_desk_kit()
