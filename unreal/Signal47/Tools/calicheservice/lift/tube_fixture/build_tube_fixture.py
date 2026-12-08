"""Caliche model lift E: the 4 ft two-lamp fluorescent strip in the shop ceiling (1986).

Own procedural work, fixed seed, no outside sources. Builds, unwraps, bakes, paints and exports:

  SM_CalicheLift_TubeStrip        open strip: channel, end caps, ballast cover, four lampholders, two screws, cable stub
  SM_CalicheLift_TubeWrap         the same with a prismatic acrylic wrap (slot M_CalicheLift_Prism)
  SM_CalicheLift_TubeLamp         one T12 lamp: glass in slot M_InTube (emissive, the game's own material), aluminium caps
  SM_CalicheLift_TubeLampDead     the same lamp, glass slot M_InTubeDead
  SM_CalicheLift_TubeLampFlicker  the same lamp, glass slot M_InTubeFlicker
  T_CalicheLift_Tube_BC/_N/_R/_M  one 1K set shared by all five (1024 px/m); _N is OpenGL (+Y), _N_DX the same with green turned

Frame: 1 unit = 1 m, Z up, the fixture runs along X, the pivot is in the ceiling plane at the centre (the body hangs
in -Z). The lamps' pivot is the centre of their own axis; in the fixture they sit at (0, +-0.035, -0.075), which is
where gs_shop.py strip() puts the InsideTubes lenses.

Run:  blender -b --factory-startup -P build_tube_fixture.py -- OUTDIR
"""
import bpy, bmesh, sys, os, json, math, zlib, struct, time
import numpy as np
from mathutils import Vector

T0 = time.time()
OUT = sys.argv[sys.argv.index('--') + 1] if '--' in sys.argv else '/tmp/tube_fixture'
os.makedirs(OUT, exist_ok=True)
SEED = 47
TEX = 1024          # delivered maps
SS = 2              # baked and painted at TEX*SS, then box-filtered down
BAKE = TEX * SS
DENSITY = 1024.0    # px per metre in the delivered maps (the shop's density)
PAD_PX = 6          # gutter between islands in delivered pixels
TRI_MIN, TRI_MAX = 600, 1500

# ---- measures (metres) ----
L = 1.22            # the channel, end cap to end cap
HALF = L / 2
W_TOP = 0.13        # across, at the ceiling (over the end caps)
DEPTH = 0.055       # ceiling to the screw heads on the ballast cover
CAP_T = 0.0012      # the end caps' sheet over the channel
LAMP_Y = 0.035      # each lamp's axis from the centre line
LAMP_Z = -0.075     # the lamps' axis under the ceiling
LAMP_R = 0.019      # T12, 1.5 in
GLASS_HALF = 0.563
LAMP_HALF = 0.572   # glass and aluminium cap
HOLD_IN, HOLD_OUT = 0.5725, 0.5865
HOLD_W = 0.0125
WRAP_W = 0.16
WRAP_Z = -0.104
SCREW_X = 0.40
CONN_Z = -0.026

P_CHANNEL, P_COVER, P_ENDCAP, P_HOLDER, P_SCREW, P_CONN, P_CABLE, P_LENS, P_LENSEND, P_LAMPCAP, P_GLASS = range(1, 12)
V_STRIP, V_WRAP, V_LAMP = 1, 2, 4


# ------------------------------------------------------------------ geometry
def offset2d(prof, d, closed=False):
    """A (y, z) polyline moved d outwards (away from its centroid); open ends keep z (they sit on the ceiling)."""
    n = len(prof)
    cy = sum(p[0] for p in prof) / n
    cz = sum(p[1] for p in prof) / n
    out = []
    for k in range(n):
        ns = []
        for a, b in ((k - 1, k), (k, k + 1)):
            if not closed and (a < 0 or b >= n):
                continue
            pa, pb = prof[a % n], prof[b % n]
            ty, tz = pb[0] - pa[0], pb[1] - pa[1]
            ln = math.hypot(ty, tz)
            ny, nz = tz / ln, -ty / ln
            my, mz = (pa[0] + pb[0]) / 2 - cy, (pa[1] + pb[1]) / 2 - cz
            if ny * my + nz * mz < 0:
                ny, nz = -ny, -nz
            ns.append((ny, nz))
        if len(ns) == 2:
            by, bz = ns[0][0] + ns[1][0], ns[0][1] + ns[1][1]
            ln = math.hypot(by, bz)
            by, bz = by / ln, bz / ln
            k_ = 1.0 / max(0.3, by * ns[0][0] + bz * ns[0][1])
            out.append((prof[k][0] + by * d * k_, prof[k][1] + bz * d * k_))
        else:
            out.append((prof[k][0] + ns[0][0] * d, prof[k][1] + ns[0][1] * d))
    return out


def at_x(x, prof):
    return [Vector((x, y, z)) for (y, z) in prof]


def circle(n, r, c, a, b):
    """n points of radius r around c in the plane of unit vectors a and b."""
    c, a, b = Vector(c), Vector(a), Vector(b)
    return [c + a * (r * math.cos(2 * math.pi * k / n)) + b * (r * math.sin(2 * math.pi * k / n)) for k in range(n)]


class Builder:
    def __init__(self):
        self.bm = bmesh.new()
        self.uv = self.bm.loops.layers.uv.new('UVMap')
        self.part = self.bm.faces.layers.int.new('part')
        self.isl = self.bm.faces.layers.int.new('island')
        self.var = self.bm.faces.layers.int.new('variant')
        self.n = 0
        self.variant = V_STRIP | V_WRAP

    def _island(self, isl):
        if isl is None:
            self.n += 1
            return self.n
        return isl

    def loft(self, rings, part, closed=False, isl=None):
        """Quads between consecutive rings; u runs along the rings, v along the profile, both in metres."""
        rings = [[Vector(p) for p in r] for r in rings]
        n, m = len(rings[0]), len(rings)

        def seg(r):
            pts = r + [r[0]] if closed else r
            return [(pts[k + 1] - pts[k]).length for k in range(len(pts) - 1)]
        best = max(rings, key=lambda r: sum(seg(r)))
        V = [0.0]
        for d in seg(best):
            V.append(V[-1] + d)
        U = [0.0]
        for i in range(m - 1):
            U.append(U[-1] + sum((rings[i + 1][k] - rings[i][k]).length for k in range(n)) / n)
        verts = [[self.bm.verts.new(p) for p in r] for r in rings]
        isl = self._island(isl)
        faces, score = [], 0.0
        for i in range(m - 1):
            cen = sum(rings[i] + rings[i + 1], Vector()) / (2 * n)
            for j in range(n if closed else n - 1):
                j2 = (j + 1) % n
                f = self.bm.faces.new((verts[i][j], verts[i + 1][j], verts[i + 1][j2], verts[i][j2]))
                for loop, uv in zip(f.loops, ((U[i], V[j]), (U[i + 1], V[j]), (U[i + 1], V[j + 1]), (U[i], V[j + 1]))):
                    loop[self.uv].uv = uv
                f[self.part], f[self.isl], f[self.var] = part, isl, self.variant
                f.smooth = True
                f.normal_update()
                score += f.calc_area() * f.normal.dot(f.calc_center_median() - cen)
                faces.append(f)
        if score < 0:
            for f in faces:
                f.normal_flip()
        return isl

    def cap(self, pts, part, out, isl=None):
        """One flat polygon facing `out`, mapped flat in metres."""
        pts = [Vector(p) for p in pts]
        out = Vector(out)
        f = self.bm.faces.new([self.bm.verts.new(p) for p in pts])
        f.normal_update()
        if f.normal.dot(out) < 0:
            f.normal_flip()
        ax = max(range(3), key=lambda k: abs(out[k]))
        ia, ib = [k for k in range(3) if k != ax]
        for loop in f.loops:
            loop[self.uv].uv = (loop.vert.co[ia], loop.vert.co[ib])
        f[self.part], f[self.isl], f[self.var] = part, self._island(isl), self.variant
        f.smooth = True
        return f


# the channel's section, +Y lip round the underside to the -Y lip (open against the ceiling)
CH = [(0.0638, 0.0), (0.0638, -0.0070), (0.0623, -0.0085), (0.0500, -0.0495), (0.0482, -0.0515)]
CH = CH + [(-y, z) for (y, z) in reversed(CH)]
CAP_OUT = offset2d(CH, CAP_T)
COVER_Y, COVER_X, COVER_Z0, COVER_Z1, COVER_B = 0.036, 0.560, -0.0515, -0.0530, 0.0012
# the wrap's section
_c = [(0.059 + 0.020 * math.cos(math.radians(a)), -0.084 + 0.020 * math.sin(math.radians(a))) for a in (0, -22.5, -45, -67.5, -90)]
LP = [(0.0660, -0.0105), (0.0800, -0.0140)] + _c
LP = LP + [(-y, z) for (y, z) in reversed(LP)]


def holder_outline(yc):
    pts = [(yc + HOLD_W, -0.0505)]
    for k in range(11):
        a = -math.pi * k / 10
        pts.append((yc + HOLD_W * math.cos(a), LAMP_Z + HOLD_W * math.sin(a)))
    pts.append((yc - HOLD_W, -0.0505))
    return pts


def build_all():
    B = Builder()
    # --- channel, two halves (no island longer than the 1 m the 1K map holds)
    for a, b in ((-0.598, 0.0), (0.0, 0.598)):
        B.loft([at_x(a, CH), at_x(b, CH)], P_CHANNEL)
    # --- end caps: a pressed cap that laps 14.5 mm over the channel, its lip, its rounded outer corner, its face
    for s in (-1, 1):
        rim = offset2d(CH, 0.0002)
        B.loft([at_x(s * 0.5955, CH), at_x(s * 0.5955, CAP_OUT), at_x(s * 0.6090, CAP_OUT), at_x(s * HALF, rim)], P_ENDCAP)
        B.cap(at_x(s * HALF, rim), P_ENDCAP, (s, 0, 0))
    # --- ballast cover: a plate proud of the channel's underside, its chamfer in four quarters, its face in two halves
    x0, x1, y0, y1 = COVER_X, COVER_X - COVER_B, COVER_Y, COVER_Y - COVER_B
    for sx in (-1, 1):
        for sy in (-1, 1):
            top = [(0.0, sy * y0, COVER_Z0), (sx * x0, sy * y0, COVER_Z0), (sx * x0, 0.0, COVER_Z0)]
            bot = [(0.0, sy * y1, COVER_Z1), (sx * x1, sy * y1, COVER_Z1), (sx * x1, 0.0, COVER_Z1)]
            B.loft([top, bot], P_COVER)
        B.cap([(0.0, -y1, COVER_Z1), (sx * x1, -y1, COVER_Z1), (sx * x1, y1, COVER_Z1), (0.0, y1, COVER_Z1)], P_COVER, (0, 0, -1))
    # --- four lampholders (tombstones) under the channel's ends
    for sx in (-1, 1):
        for sy in (-1, 1):
            o = holder_outline(sy * LAMP_Y)
            i = offset2d(o, -0.0010, closed=True)
            xs = [sx * HOLD_IN, sx * (HOLD_IN + 0.0010), sx * (HOLD_OUT - 0.0010), sx * HOLD_OUT]
            B.loft([at_x(xs[0], i), at_x(xs[1], o), at_x(xs[2], o), at_x(xs[3], i)], P_HOLDER, closed=True)
            B.cap(at_x(xs[0], i), P_HOLDER, (-sx, 0, 0))
            B.cap(at_x(xs[3], i), P_HOLDER, (sx, 0, 0))
    # --- two slotted pan-head screws holding the ballast cover
    for sx in (-1, 1):
        c = (sx * SCREW_X, 0.0)
        rings = [circle(8, r, (c[0], c[1], z), (1, 0, 0), (0, 1, 0)) for (r, z) in ((0.0045, -0.0525), (0.0045, -0.0544), (0.0036, -DEPTH))]
        B.loft(rings, P_SCREW, closed=True)
        B.cap(rings[-1], P_SCREW, (0, 0, -1))
    # --- the feed: a locknut connector on the +X end cap and armoured cable turning up into the ceiling
    hexr = 0.0115
    rings = [circle(6, r, (x, 0.0, CONN_Z), (0, 1, 0), (0, 0, 1)) for (r, x) in ((hexr, HALF - 0.0002), (hexr, HALF + 0.0050), (hexr - 0.0010, HALF + 0.0060), (0.0040, HALF + 0.0060))]
    B.loft(rings, P_CONN, closed=True)
    cr, bend = 0.0055, 0.011
    cx0 = HALF + 0.0065
    rings = [circle(8, cr, (HALF + 0.0055, 0.0, CONN_Z), (0, 1, 0), (0, 0, 1))]
    for k in range(5):
        a = math.radians(22.5 * k)
        c = (cx0 + bend * math.sin(a), 0.0, CONN_Z + bend - bend * math.cos(a))
        rings.append(circle(8, cr, c, (0, 1, 0), (-math.sin(a), 0, math.cos(a))))
    rings.append(circle(8, cr, (cx0 + bend, 0.0, 0.0), (0, 1, 0), (-1, 0, 0)))
    B.loft(rings, P_CABLE, closed=True)

    # --- the wrap (only on SM_CalicheLift_TubeWrap): two halves, a rounded end, an end plate cut round the channel
    B.variant = V_WRAP
    lin = offset2d(LP, -0.0012)
    clear = offset2d(CH, CAP_T + 0.0006)[2:-2]      # the channel under its lips, with the end cap's sheet and a hair of air
    for s in (-1, 1):
        B.loft([at_x(0.0, LP), at_x(s * 0.6043, LP), at_x(s * 0.6055, lin)], P_LENS)
        B.cap(at_x(s * 0.6055, lin) + at_x(s * 0.6055, list(reversed(clear))), P_LENSEND, (s, 0, 0))

    # --- one lamp, in its own frame (axis on X through the origin)
    B.variant = V_LAMP
    rings = [circle(16, r, (x, 0, 0), (0, 1, 0), (0, 0, 1)) for (r, x) in ((0.0185, -GLASS_HALF), (LAMP_R, -0.559), (LAMP_R, 0.559), (0.0185, GLASS_HALF))]
    B.loft(rings, P_GLASS, closed=True, isl=0)
    for s in (-1, 1):
        rings = [circle(16, r, (s * x, 0, 0), (0, 1, 0), (0, 0, 1)) for (r, x) in ((0.0185, GLASS_HALF - 0.0005), (0.0185, 0.5710), (0.0165, LAMP_HALF))]
        B.loft(rings, P_LAMPCAP, closed=True)
        B.cap(rings[-1], P_LAMPCAP, (s, 0, 0))
    bm = B.bm
    for f in bm.faces:      # the glass has its own material and its own 0..1 UV
        if f[B.part] == P_GLASS:
            for loop in f.loops:
                loop[B.uv].uv = (loop[B.uv].uv[0] / 1.2, loop[B.uv].uv[1] / 0.2)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
    bm.normal_update()
    return B


# ------------------------------------------------------------------ UV: a skyline packer, islands keep their metres
def pack(B, density):
    bm, uvl, il = B.bm, B.uv, B.isl
    side = TEX / density
    pad = PAD_PX / density
    box = {}
    for f in bm.faces:
        k = f[il]
        if k == 0:
            continue
        b = box.setdefault(k, [1e9, 1e9, -1e9, -1e9])
        for loop in f.loops:
            u, v = loop[uvl].uv
            b[0], b[1], b[2], b[3] = min(b[0], u), min(b[1], v), max(b[2], u), max(b[3], v)
    keys = sorted(box, key=lambda k: (-max(box[k][2] - box[k][0], box[k][3] - box[k][1]), k))
    sky = [[0.0, side, 0.0]]
    place = {}
    for k in keys:
        b = box[k]
        w0, h0 = b[2] - b[0] + pad, b[3] - b[1] + pad
        best = None
        for rot, (w, h) in ((False, (w0, h0)), (True, (h0, w0))):
            for (sx, sw, sy) in sky:
                if sx + w > side + 1e-9:
                    continue
                y = max(ty for (tx, tw, ty) in sky if tx < sx + w - 1e-9 and tx + tw > sx + 1e-9)
                if y + h > side + 1e-9:
                    continue
                if best is None or (y + h, sx) < best[0]:
                    best = ((y + h, sx), rot, sx, y, w, h)
        if best is None:
            return None
        _, rot, x, y, w, h = best
        place[k] = (rot, x + pad / 2, y + pad / 2, w - pad, h - pad)
        new = []
        for (tx, tw, ty) in sky:
            a, e = tx, tx + tw
            if e <= x + 1e-9 or a >= x + w - 1e-9:
                new.append([tx, tw, ty])
                continue
            if a < x - 1e-9:
                new.append([a, x - a, ty])
            if e > x + w + 1e-9:
                new.append([x + w, e - (x + w), ty])
        new.append([x, w, y + h])
        new.sort()
        sky = new
    for f in bm.faces:
        k = f[il]
        if k == 0:
            continue
        rot, x, y, w, h = place[k]
        b = box[k]
        for loop in f.loops:
            u, v = loop[uvl].uv
            u2, v2 = ((b[3] - v), (u - b[0])) if rot else ((u - b[0]), (v - b[1]))
            loop[uvl].uv = ((x + u2) / side, (y + v2) / side)
    rects = [(x / side, y / side, (x + w) / side, (y + h) / side) for (rot, x, y, w, h) in place.values()]
    return {'islands': len(place), 'fill': sum((r[2] - r[0]) * (r[3] - r[1]) for r in rects), 'rects': rects}


# ------------------------------------------------------------------ Blender helpers
def to_object(name, bm, keep=None, slots=None, slot_of=None):
    bm = bm.copy()
    part, var = bm.faces.layers.int['part'], bm.faces.layers.int['variant']
    if keep is not None:
        bmesh.ops.delete(bm, geom=[f for f in bm.faces if not keep(f[part], f[var])], context='FACES')
    if slot_of:
        for f in bm.faces:
            f.material_index = slot_of(f[part])
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    bm.normal_update()
    for e in bm.edges:
        e.smooth = not (len(e.link_faces) == 2 and e.calc_face_angle(0.0) > math.radians(50))
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    for m in slots or ():
        me.materials.append(m)
    return ob


def only(ob):
    for o in bpy.context.scene.objects:
        o.select_set(False)
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob


def weighted_normals(ob):
    only(ob)
    mod = ob.modifiers.new('wn', 'WEIGHTED_NORMAL')
    mod.keep_sharp = True
    mod.weight = 50
    bpy.ops.object.modifier_apply(modifier=mod.name)


def bake_material(name, kind):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.clear()
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    tex = nt.nodes.new('ShaderNodeTexImage')
    if kind == 'ao':
        sh = nt.nodes.new('ShaderNodeBsdfDiffuse')
        nt.links.new(sh.outputs[0], out.inputs[0])
    else:
        sh = nt.nodes.new('ShaderNodeEmission')
        nt.links.new(sh.outputs[0], out.inputs[0])
        if kind == 'pos':
            geo = nt.nodes.new('ShaderNodeNewGeometry')
            add = nt.nodes.new('ShaderNodeVectorMath'); add.operation = 'ADD'; add.inputs[1].default_value = (1, 1, 1)
            mul = nt.nodes.new('ShaderNodeVectorMath'); mul.operation = 'SCALE'; mul.inputs['Scale'].default_value = 0.4
            nt.links.new(geo.outputs['Position'], add.inputs[0])
            nt.links.new(add.outputs[0], mul.inputs[0])
            nt.links.new(mul.outputs[0], sh.inputs['Color'])
        else:
            comb = nt.nodes.new('ShaderNodeCombineXYZ')
            for key, div, slot in (('part', 32.0, 'X'), ('island', 128.0, 'Y')):
                a = nt.nodes.new('ShaderNodeAttribute'); a.attribute_type = 'GEOMETRY'; a.attribute_name = key
                d = nt.nodes.new('ShaderNodeMath'); d.operation = 'DIVIDE'; d.inputs[1].default_value = div
                nt.links.new(a.outputs['Fac'], d.inputs[0])
                nt.links.new(d.outputs[0], comb.inputs[slot])
            comb.inputs['Z'].default_value = 1.0
            nt.links.new(comb.outputs[0], sh.inputs['Color'])
    return m, tex


def bake(ob, kind, samples):
    img = bpy.data.images.new('bake_' + kind, BAKE, BAKE, alpha=True, float_buffer=True, is_data=True)
    img.pixels.foreach_set(np.zeros(BAKE * BAKE * 4, np.float32))
    m, tex = bake_material('bake_' + kind, kind)
    tex.image = img
    m.node_tree.nodes.active = tex
    ob.data.materials.clear()
    ob.data.materials.append(m)
    for p in ob.data.polygons:
        p.material_index = 0
    only(ob)
    sc = bpy.context.scene
    sc.cycles.samples = samples
    bpy.ops.object.bake(type='AO' if kind == 'ao' else 'EMIT', margin=0, use_clear=True)
    a = np.empty(BAKE * BAKE * 4, np.float32)
    img.pixels.foreach_get(a)
    bpy.data.images.remove(img)
    return a.reshape(BAKE, BAKE, 4)


# ------------------------------------------------------------------ painting (numpy; everything from position, part and AO)
M32 = np.uint64(0xFFFFFFFF)


def _hash(ix, iy, iz, seed):
    h = (ix.astype(np.uint64) * np.uint64(374761393) + iy.astype(np.uint64) * np.uint64(668265263)
         + iz.astype(np.uint64) * np.uint64(2246822519) + np.uint64(seed * 1013904223 + 12345)) & M32
    h = ((h ^ (h >> np.uint64(13))) * np.uint64(1274126177)) & M32
    h = h ^ (h >> np.uint64(16))
    return (h & np.uint64(0xFFFFFF)).astype(np.float32) / np.float32(0xFFFFFF)


def vnoise(P, freq, seed):
    p = P.astype(np.float64) * freq
    i = np.floor(p).astype(np.int64)
    f = (p - i).astype(np.float32)
    f = f * f * (3 - 2 * f)
    out = np.zeros(len(P), np.float32)
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1):
                w = (f[:, 0] if dx else 1 - f[:, 0]) * (f[:, 1] if dy else 1 - f[:, 1]) * (f[:, 2] if dz else 1 - f[:, 2])
                out += w * _hash(i[:, 0] + dx, i[:, 1] + dy, i[:, 2] + dz, seed)
    return out


def fbm(P, freq, octaves, seed):
    out, amp, tot = np.zeros(len(P), np.float32), 1.0, 0.0
    for o in range(octaves):
        out += amp * vnoise(P, freq * 2 ** o, seed + o * 7)
        tot += amp
        amp *= 0.5
    return np.clip((out / tot - 0.5) * 1.9 + 0.5, 0, 1)


def lerp(a, b, t):
    a = np.asarray(a, np.float32)
    b = np.asarray(b, np.float32)
    return a + (b - a) * t[:, None]


def box(a, r):
    for ax in (0, 1):
        pad = [(r + 1, r) if k == ax else (0, 0) for k in range(2)]
        c = np.cumsum(np.pad(a, pad, mode='edge'), axis=ax, dtype=np.float64)
        n = a.shape[ax]
        a = ((np.take(c, range(2 * r + 1, n + 2 * r + 1), axis=ax) - np.take(c, range(0, n), axis=ax)) / (2 * r + 1)).astype(np.float32)
    return a


def dilate(img, cov, rounds):
    img, cov = img.copy(), cov.copy()
    for _ in range(rounds):
        acc = np.zeros_like(img)
        cnt = np.zeros(cov.shape, np.float32)
        for ax, sh in ((0, 1), (0, -1), (1, 1), (1, -1)):
            c = np.roll(cov, sh, ax).astype(np.float32)
            acc += np.roll(img, sh, ax) * (c[..., None] if img.ndim == 3 else c)
            cnt += c
        new = (~cov) & (cnt > 0)
        img[new] = acc[new] / (cnt[new][..., None] if img.ndim == 3 else cnt[new])
        cov |= new
    return img


def down(a):
    s = a.shape
    return a.reshape(s[0] // SS, SS, s[1] // SS, SS, *s[2:]).mean(axis=(1, 3))


def png(path, a):
    """8-bit PNG, grey (H, W) or RGB (H, W, 3); row 0 of `a` is v = 0 (the bottom), as in Blender."""
    a = np.ascontiguousarray(a[::-1])
    h, w = a.shape[:2]
    raw = b''.join(b'\x00' + a[r].tobytes() for r in range(h))

    def chunk(t, d):
        return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    with open(path, 'wb') as fh:
        fh.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 0 if a.ndim == 2 else 2, 0, 0, 0))
                 + chunk(b'IDAT', zlib.compress(raw, 6)) + chunk(b'IEND', b''))


FRESH, AGED = (0.905, 0.895, 0.845), (0.835, 0.765, 0.575)       # baked enamel, new and tobacco-yellow (sRGB)
GRIME, RUST, STAIN, STEEL = (0.30, 0.235, 0.15), (0.27, 0.15, 0.085), (0.55, 0.40, 0.22), (0.20, 0.19, 0.18)
SPECK = (0.15, 0.10, 0.06)


def paint(P, part, isl, ao, cov, density):
    H, W = cov.shape
    idx = np.nonzero(cov)
    Pc, pc, aoc = P[idx], part[idx], ao[idx]
    x, y, z = Pc[:, 0], Pc[:, 1], Pc[:, 2]
    N = len(x)
    ax = np.abs(x)
    rng = np.random.default_rng(SEED)
    n1, n2, n3 = fbm(Pc, 7.0, 4, 11), fbm(Pc, 26.0, 3, 23), fbm(Pc, 110.0, 2, 37)
    fine_img = rng.random((H, W), dtype=np.float32)
    fine = fine_img[idx]
    col = np.full((N, 3), 0.8, np.float32)
    rough = np.full(N, 0.5, np.float32)
    metal = np.zeros(N, np.float32)
    hgt = np.zeros(N, np.float32)
    dirt = np.clip((1 - aoc) * 1.5, 0, 1) ** 1.3 * (0.5 + n2)

    def img_of(v):
        a = np.zeros((H, W), np.float32)
        a[idx] = v
        return a

    # ---- white enamel: channel, ballast cover, end caps
    en = (pc == P_CHANNEL) | (pc == P_COVER) | (pc == P_ENDCAP)
    heat = np.exp(-((ax - 0.58) / 0.08) ** 2) * np.clip((-z - 0.03) / 0.02, 0, 1)     # the lamps' ends cook the paint
    age = np.clip(0.22 + 0.75 * (n1 - 0.35) + 0.40 * heat, 0, 1)
    c = lerp(FRESH, AGED, age) * (0.97 + 0.06 * n2)[:, None]
    side = (np.abs(y) > 0.0495) & (z > -0.0495)
    streak = fbm(np.stack([x * 90, np.zeros(N), np.zeros(N)], 1), 1.0, 3, 5)              # film that ran down the sloped sides
    g = dirt + np.where(side, 0.30 * np.clip((streak - 0.45) / 0.55, 0, 1) ** 2 * np.clip(-z / 0.05, 0, 1) * (0.4 + n2), 0)
    seam = np.where(pc == P_CHANNEL, np.exp(-((0.5955 - ax) / 0.006) ** 2) * n2 * (n3 > 0.45), 0)   # weep at the end caps' lap
    g = np.clip(g + 0.6 * seam, 0, 1)
    c = lerp(c, GRIME, g * 0.75)
    e1 = np.exp(-((np.abs(y) - 0.0491) ** 2 + (z + 0.0505) ** 2) / 0.0012 ** 2)         # the underside's corners
    e2 = np.exp(-((np.abs(y) - 0.0631) ** 2 + (z + 0.0078) ** 2) / 0.0012 ** 2)         # the lips
    e3 = (pc == P_ENDCAP) & (ax > 0.6088) & (ax < 0.6099)                               # the caps' outer corner
    chipn = n3 * 0.6 + fine * 0.15 + n2 * 0.25
    chip = en & ((np.maximum(e1, e2) * chipn > 0.60) | (e3 & (chipn > 0.56)) | ((n3 > 0.955) & (n2 > 0.78)))
    halo = box(box(img_of(chip.astype(np.float32)), 5 * SS), 3 * SS)[idx]
    dscrew = np.minimum(np.hypot(x - SCREW_X, y), np.hypot(x + SCREW_X, y))
    halo = np.clip(halo * 2.4 + np.exp(-(dscrew / 0.009) ** 2) * (0.35 + n3) * (z < -0.05), 0, 1)
    c = lerp(c, STAIN, halo * 0.55)
    r = 0.33 + 0.14 * n2 + 0.40 * g + 0.25 * halo
    h = (n3 - 0.5) * 0.00003                                                            # orange peel
    # the ratings label on the ballast cover: foil, rows of small print, one corner lifted off
    lx, ly = (x + 0.20 + 0.034) / 0.068, (y + 0.016) / 0.032
    lab = (pc == P_COVER) & (z < -0.0529) & (lx > 0) & (lx < 1) & (ly > 0) & (ly < 1) & ~((lx > 0.80) & (ly < 0.28) & (lx - ly > 0.70))
    row = np.floor(ly * 7)
    rf = ly * 7 - row
    cell = _hash(np.floor(lx * 46).astype(np.int64), row.astype(np.int64), np.zeros(N, np.int64), 3)
    ink = (rf > 0.25) & (rf < 0.70) & (lx > 0.06) & (lx < 0.94) & (((row >= 1) & (row <= 5) & (cell > 0.38)) | ((row == 6) & (lx < 0.62)))
    ink |= (lx < 0.025) | (lx > 0.975) | (ly < 0.05) | (ly > 0.95)
    lc = np.where(ink[:, None], np.float32(0.13), np.asarray((0.74, 0.73, 0.68), np.float32)) * (0.86 + 0.2 * n3)[:, None]
    lc = lerp(lc, GRIME, np.clip(dirt + 0.25 * n2, 0, 1) * 0.5)
    c[lab], r[lab], h[lab] = lc[lab], 0.30 + 0.25 * n2[lab], h[lab] + 0.00008
    m = np.where(lab & ~ink, 0.6, 0.0).astype(np.float32)
    # knockouts pressed in the end caps' faces
    face = (pc == P_ENDCAP) & (ax > 0.6099)
    for (ky, kz, kr) in ((0.0, CONN_Z, 0.0125), (0.036, -0.030, 0.0065), (-0.036, -0.030, 0.0065)):
        ring = np.where(face, np.exp(-((np.hypot(y - ky, z - kz) - kr) / 0.0005) ** 2), 0)
        h -= 0.00025 * ring
        c *= (1 - 0.35 * ring)[:, None]
    c[chip] = lerp(STEEL, RUST, np.clip(n3 * 1.3, 0, 1))[chip]
    r[chip], h[chip], m[chip] = 0.82, h[chip] - 0.00012, 0.0
    c *= (0.70 + 0.30 * aoc)[:, None]                                                   # AO goes into base colour
    col[en], rough[en], metal[en], hgt[en] = c[en], r[en], m[en], h[en]

    # ---- lampholders: urea plastic gone amber, the lamp's seat and pin slot on the inner face
    q = pc == P_HOLDER
    c = lerp((0.90, 0.87, 0.78), (0.80, 0.70, 0.50), np.clip(0.20 + 0.7 * n1, 0, 1))
    yc = np.where(y > 0, LAMP_Y, -LAMP_Y)
    rr = np.hypot(y - yc, z - LAMP_Z)
    inner = ax < HOLD_IN + 0.0003
    seat = np.where(inner, np.exp(-((rr - 0.0090) / 0.0007) ** 2), 0)
    slot = inner & (np.abs(y - yc) < 0.0013) & (z < LAMP_Z + 0.006)
    c *= (1 - 0.55 * seat)[:, None]
    c[slot] = (0.07, 0.06, 0.05)
    c = lerp(c, GRIME, np.clip(dirt * 1.0 + 0.1 * n2, 0, 1) * 0.5) * (0.78 + 0.22 * aoc)[:, None]
    col[q], rough[q] = c[q], (0.46 + 0.2 * n2 + 0.2 * dirt)[q]
    hgt[q] = (-0.0003 * seat - 0.0006 * slot)[q]

    # ---- screws: zinc-plated, a slot, rust in the slot and round the rim
    q = pc == P_SCREW
    sx_ = np.where(x > 0, SCREW_X, -SCREW_X)
    ang = np.where(x > 0, math.radians(20), math.radians(75))
    across = -(x - sx_) * np.sin(ang) + y * np.cos(ang)
    slot = (z < -DEPTH + 0.0002) & (np.abs(across) < 0.0007)
    rusty = (n3 > 0.70) | slot
    c = np.asarray((0.62, 0.61, 0.58), np.float32) * (0.82 + 0.3 * n3)[:, None]
    c[rusty] = lerp(RUST, STAIN, n2)[rusty]
    c[slot] *= 0.45
    col[q], rough[q], metal[q], hgt[q] = c[q], np.where(rusty, 0.8, 0.42)[q], np.where(rusty, 0.0, 1.0)[q], (-0.0005 * slot)[q]

    # ---- connector (zinc die cast) and armoured cable (galvanised spiral)
    q = pc == P_CONN
    c = lerp((0.56, 0.56, 0.54), (0.70, 0.71, 0.70), np.clip((n3 - 0.6) * 3, 0, 1)) * (0.85 + 0.25 * n2)[:, None]
    col[q], rough[q], metal[q] = c[q], (0.48 + 0.25 * n3)[q], 1.0
    q = pc == P_CABLE
    cx0, bend = HALF + 0.0065, 0.011
    a = np.arctan2(np.clip(x - cx0, 0, None), np.clip(-(z - (CONN_Z + bend)), 1e-6, None))
    s = np.where(x < cx0, x, np.where(z > CONN_Z + bend, cx0 + bend * math.pi / 2 + (z - CONN_Z - bend), cx0 + bend * a))
    wave = np.sin(2 * math.pi * s / 0.0034)
    c = np.asarray((0.50, 0.51, 0.52), np.float32) * (0.72 + 0.22 * wave + 0.12 * n3)[:, None]
    col[q], rough[q], metal[q], hgt[q] = c[q], (0.45 + 0.2 * n3)[q], 1.0, (0.0004 * wave)[q]

    # ---- lamp caps: aluminium, dulled by heat next to the glass
    q = pc == P_LAMPCAP
    c = np.asarray((0.80, 0.80, 0.79), np.float32) * (0.80 + 0.2 * n2)[:, None] * np.clip((ax - 0.5615) / 0.004 + 0.55, 0.55, 1.0)[:, None]
    col[q], rough[q], metal[q] = c[q], (0.30 + 0.25 * n2)[q], 1.0

    # ---- the wrap: yellowed acrylic, prisms, dust and dead insects lying inside along the bottom
    q = (pc == P_LENS) | (pc == P_LENSEND)
    c = lerp((0.93, 0.92, 0.86), (0.85, 0.74, 0.47), np.clip(0.30 + 0.6 * n1, 0, 1))
    body = (pc == P_LENS) & (z < -0.016)
    pitch = 6 * SS
    pyr = 1 - np.maximum(np.abs((idx[1] % pitch) / pitch - 0.5), np.abs((idx[0] % pitch) / pitch - 0.5)) * 2
    c *= np.where(body, 0.93 + 0.07 * pyr, 1.0)[:, None]
    lie = np.exp(-(y / 0.030) ** 2) * np.clip((fbm(Pc, 9.0, 2, 73) - 0.35) / 0.4, 0, 1)       # they gather along the middle, in drifts
    bugs = (z < -0.1030) & (fbm(Pc, 230.0, 2, 71) * lie > 0.62)
    bugs = np.clip(box(img_of(bugs.astype(np.float32)), SS)[idx] * 1.6, 0, 1)
    film = np.clip((-z - 0.07) / 0.034, 0, 1) * (0.25 + 0.5 * n2)                        # dust settles in the bottom
    c = lerp(lerp(c, (0.50, 0.42, 0.28), film * 0.5), SPECK, bugs * 0.85)
    col[q], rough[q] = c[q], (0.20 + 0.35 * film + 0.3 * bugs)[q]
    hgt[q] = np.where(body, 0.0011 * pyr, 0.0)[q]

    # ---- fly specks on everything that faces the room
    sp = (box((fine_img > 0.99972).astype(np.float32), 1) > 0.05)[idx] & (n2 > 0.50) & (pc != P_LAMPCAP)
    sp |= (box((fine_img < 0.0009).astype(np.float32), 1) > 0.05)[idx] & q & (n2 > 0.30)  # more on the wrap
    col[sp] = lerp(col, SPECK, np.full(N, 0.8, np.float32))[sp]
    rough[sp], metal[sp] = 0.75, 0.0

    # ---- images, normals from height (inside each island), gutters, down to delivery size
    BC = np.full((H, W, 3), 0.75, np.float32); BC[idx] = np.clip(col, 0, 1)
    R = np.full((H, W), 0.5, np.float32); R[idx] = np.clip(rough, 0.04, 1)
    Mt = np.zeros((H, W), np.float32); Mt[idx] = np.clip(metal, 0, 1)
    Hh = np.zeros((H, W), np.float32); Hh[idx] = hgt
    ii = np.where(cov, isl, -1)

    def grad(axis):
        f, b = np.roll(Hh, -1, axis), np.roll(Hh, 1, axis)
        fi, bi = np.roll(ii, -1, axis) == ii, np.roll(ii, 1, axis) == ii
        return np.where(fi & bi, (f - b) / 2, np.where(fi, f - Hh, np.where(bi, Hh - b, 0)))
    px = 1.0 / (density * SS)
    Nn = np.dstack([-grad(1) / px, -grad(0) / px, np.ones((H, W), np.float32)])      # +U red, +V green: OpenGL
    Nn[~cov] = (0, 0, 1)
    rounds = 8 * SS
    BC, R, Mt, Nn = dilate(BC, cov, rounds), dilate(R, cov, rounds), dilate(Mt, cov, rounds), dilate(Nn, cov, rounds)
    BC, R, Mt, Nn = down(BC), down(R), down(Mt), down(Nn)
    Nn /= np.linalg.norm(Nn, axis=2, keepdims=True)
    u8 = lambda a: np.clip(a * 255 + 0.5, 0, 255).astype(np.uint8)
    files = {}
    for key, a in (('BC', u8(BC)), ('N', u8(Nn * 0.5 + 0.5)), ('R', u8(R)), ('M', u8(Mt))):
        files[key] = os.path.join(OUT, 'T_CalicheLift_Tube_%s.png' % key)
        png(files[key], a)
    dx = u8(Nn * 0.5 + 0.5)
    dx[..., 1] = 255 - dx[..., 1]          # the same map with green turned, for import_recipe.material() (it takes DirectX)
    files['N_DX'] = os.path.join(OUT, 'T_CalicheLift_Tube_N_DX.png')
    png(files['N_DX'], dx)
    return files, {'covered': float(cov.mean()), 'chip_share_of_enamel': float(chip[en].mean()), 'speck_share': float(sp.mean())}


# ------------------------------------------------------------------ final materials (the .blend and the previews)
def final_materials(files):
    def tex(nt, key, data):
        n = nt.nodes.new('ShaderNodeTexImage')
        n.image = bpy.data.images.load(files[key], check_existing=True)
        n.image.colorspace_settings.name = 'Non-Color' if data else 'sRGB'
        return n

    def pbr(name, lens=False):
        m = bpy.data.materials.new(name)
        m.use_nodes = True
        nt = m.node_tree
        b = nt.nodes['Principled BSDF']
        nt.links.new(tex(nt, 'BC', False).outputs['Color'], b.inputs['Base Color'])
        nt.links.new(tex(nt, 'R', True).outputs['Color'], b.inputs['Roughness'])
        nt.links.new(tex(nt, 'M', True).outputs['Color'], b.inputs['Metallic'])
        nm = nt.nodes.new('ShaderNodeNormalMap')
        nt.links.new(tex(nt, 'N', True).outputs['Color'], nm.inputs['Color'])
        nt.links.new(nm.outputs['Normal'], b.inputs['Normal'])
        if lens:
            b.inputs['Transmission Weight'].default_value = 0.85
            b.inputs['IOR'].default_value = 1.49
        return m

    def glass(name, colour, strength):
        m = bpy.data.materials.new(name)
        m.use_nodes = True
        b = m.node_tree.nodes['Principled BSDF']
        b.inputs['Base Color'].default_value = (*colour, 1)
        b.inputs['Roughness'].default_value = 0.25
        b.inputs['Emission Color'].default_value = (1.0, 0.97, 0.90, 1)
        b.inputs['Emission Strength'].default_value = strength
        return m
    return {'M_CalicheLift_Tube': pbr('M_CalicheLift_Tube'), 'M_CalicheLift_Prism': pbr('M_CalicheLift_Prism', True),
            'M_InTube': glass('M_InTube', (0.95, 0.95, 0.92), 14.0), 'M_InTubeDead': glass('M_InTubeDead', (0.62, 0.62, 0.58), 0.0),
            'M_InTubeFlicker': glass('M_InTubeFlicker', (0.95, 0.95, 0.92), 5.0)}


def export(ob):
    only(ob)
    path = os.path.join(OUT, ob.name + '.fbx')
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z',
                             mesh_smooth_type='FACE', use_tspace=True)
    return path


def measure(ob):
    me = ob.data
    cos = [ob.matrix_world @ v.co for v in me.vertices]
    lo = [min(c[k] for c in cos) for k in range(3)]
    hi = [max(c[k] for c in cos) for k in range(3)]
    return {'tris': sum(len(p.vertices) - 2 for p in me.polygons), 'verts': len(me.vertices),
            'min_m': [round(v, 4) for v in lo], 'max_m': [round(v, 4) for v in hi], 'size_m': [round(hi[k] - lo[k], 4) for k in range(3)],
            'slots': [s.material.name.split('.')[0] if s.material else None for s in ob.material_slots]}


def uv_overlap(ob, skip_slot=None, res=TEX):
    """Texels whose centre lies inside more than one triangle, and UVs outside 0..1 (the slot `skip_slot` is left out)."""
    me = ob.data
    uv = me.uv_layers.active.data
    cnt = np.zeros((res, res), np.uint16)
    outside = 0
    for p in me.polygons:
        if skip_slot is not None and p.material_index == skip_slot:
            continue
        t = np.array([uv[l].uv[:] for l in p.loop_indices], np.float64)
        if t.min() < -1e-6 or t.max() > 1 + 1e-6:
            outside += 1
        for k in range(1, len(t) - 1):
            a, b, c = t[0] * res, t[k] * res, t[k + 1] * res
            x0, x1 = int(max(0, math.floor(min(a[0], b[0], c[0])))), int(min(res - 1, math.ceil(max(a[0], b[0], c[0]))))
            y0, y1 = int(max(0, math.floor(min(a[1], b[1], c[1])))), int(min(res - 1, math.ceil(max(a[1], b[1], c[1]))))
            if x1 < x0 or y1 < y0:
                continue
            X, Y = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
            d = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1])
            if abs(d) < 1e-12:
                continue
            w1 = ((X - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (Y - a[1])) / d
            w2 = ((b[0] - a[0]) * (Y - a[1]) - (X - a[0]) * (b[1] - a[1])) / d
            inside = (w1 > 1e-4) & (w2 > 1e-4) & (w1 + w2 < 1 - 1e-4)
            cnt[y0:y1 + 1, x0:x1 + 1] += inside.astype(np.uint16)
    return {'overlap_texels': int((cnt > 1).sum()), 'covered_texels': int((cnt > 0).sum()), 'faces_outside_0_1': outside}


def texel_density(ob, slot):
    me = ob.data
    uv = me.uv_layers.active.data
    ua = wa = 0.0
    for p in me.polygons:
        if p.material_index != slot:
            continue
        t = [uv[l].uv for l in p.loop_indices]
        ua += 0.5 * abs(sum(t[k].x * t[(k + 1) % len(t)].y - t[(k + 1) % len(t)].x * t[k].y for k in range(len(t))))
        wa += p.area
    return round(TEX * math.sqrt(ua / wa), 1) if wa > 0 and ua > 0 else None


# ------------------------------------------------------------------ run
def main():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.unit_settings.system = 'METRIC'
    sc.unit_settings.scale_length = 1.0
    B = build_all()
    density, packed = DENSITY, None
    saved = [(l[B.uv].uv.copy()) for f in B.bm.faces for l in f.loops]
    while packed is None:
        packed = pack(B, density)
        if packed is None:
            density *= 0.97
            k = 0
            for f in B.bm.faces:
                for l in f.loops:
                    l[B.uv].uv = saved[k]
                    k += 1
            assert density > 600, 'the islands do not fit'
    print('PACK density %.1f px/m, %d islands, fill %.3f' % (density, packed['islands'], packed['fill']), flush=True)
    rects = packed['rects']
    clash = sum(1 for i in range(len(rects)) for j in range(i) if rects[i][0] < rects[j][2] and rects[j][0] < rects[i][2]
                and rects[i][1] < rects[j][3] and rects[j][1] < rects[i][3])
    assert clash == 0, clash

    # bake passes: position and ids from everything, AO from the open strip alone under a ceiling
    atlas = to_object('atlas', B.bm, keep=lambda p, v: p != P_GLASS)
    pos = bake(atlas, 'pos', 1)
    ids = bake(atlas, 'id', 1)
    bpy.data.objects.remove(atlas)
    occ = to_object('occ', B.bm, keep=lambda p, v: bool(v & V_STRIP))
    bpy.ops.mesh.primitive_plane_add(size=4, location=(0, 0, 0.0004))
    ceiling = bpy.context.active_object
    if sc.world is None:
        sc.world = bpy.data.worlds.new('World')
    sc.world.light_settings.distance = 0.06
    aoimg = bake(occ, 'ao', 48)
    bpy.data.objects.remove(occ)
    bpy.data.objects.remove(ceiling)
    cov = ids[..., 2] > 0.5
    part = np.rint(ids[..., 0] * 32).astype(np.int32)
    isl = np.rint(ids[..., 1] * 128).astype(np.int32)
    P = pos[..., :3] / 0.4 - 1.0
    in_ao = cov & np.isin(part, (P_CHANNEL, P_COVER, P_ENDCAP, P_HOLDER, P_SCREW, P_CONN, P_CABLE))
    ao = np.where(in_ao, aoimg[..., 0], 1.0).astype(np.float32)
    print('BAKED %.1f s, coverage %.3f' % (time.time() - T0, cov.mean()), flush=True)
    files, stats = paint(P, part, isl, ao, cov, density)
    print('PAINTED %.1f s' % (time.time() - T0), flush=True)

    mats = final_materials(files)
    body = (P_CHANNEL, P_COVER, P_ENDCAP, P_HOLDER, P_SCREW, P_CONN, P_CABLE)
    T, Pr = mats['M_CalicheLift_Tube'], mats['M_CalicheLift_Prism']
    objs = [to_object('SM_CalicheLift_TubeStrip', B.bm, keep=lambda p, v: bool(v & V_STRIP), slots=[T], slot_of=lambda p: 0),
            to_object('SM_CalicheLift_TubeWrap', B.bm, keep=lambda p, v: bool(v & V_WRAP), slots=[T, Pr],
                      slot_of=lambda p: 0 if p in body else 1)]
    for suffix, key in (('', 'M_InTube'), ('Dead', 'M_InTubeDead'), ('Flicker', 'M_InTubeFlicker')):
        objs.append(to_object('SM_CalicheLift_TubeLamp' + suffix, B.bm, keep=lambda p, v: bool(v & V_LAMP), slots=[mats[key], T],
                              slot_of=lambda p: 0 if p == P_GLASS else 1))
    report = {'seed': SEED, 'density_px_per_m': round(density, 1), 'texture_px': TEX, 'baked_px': BAKE, 'islands': packed['islands'],
              'island_fill': round(packed['fill'], 3), 'paint': stats, 'textures': {k: os.path.basename(v) for k, v in files.items()}, 'meshes': {}}
    for ob in objs:
        weighted_normals(ob)
        m = measure(ob)
        lamp = 'Lamp' in ob.name
        m['uv'] = uv_overlap(ob, skip_slot=0 if lamp else None)
        m['texel_density_px_per_m'] = texel_density(ob, 1 if lamp else 0)
        m['fbx'] = os.path.basename(export(ob))
        report['meshes'][ob.name] = m
        print('MESH', ob.name, json.dumps(m), flush=True)
    for name in ('SM_CalicheLift_TubeStrip', 'SM_CalicheLift_TubeWrap'):
        t = report['meshes'][name]['tris']
        assert TRI_MIN <= t <= TRI_MAX, (name, t)
    # lay the family out for whoever opens the .blend (export happened at the origin)
    for k, ob in enumerate(objs):
        ob.location = (0, 0.5 * k, 0)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'tube_fixture.blend'))

    # read the exported files back and measure them again
    back = {}
    for ob in objs:
        before = set(bpy.data.objects)
        bpy.ops.import_scene.fbx(filepath=os.path.join(OUT, ob.name + '.fbx'))
        new = [o for o in bpy.data.objects if o not in before]
        bpy.context.view_layer.update()
        assert len(new) == 1, [o.name for o in new]
        m = measure(new[0])
        m['uv'] = uv_overlap(new[0], skip_slot=0 if 'Lamp' in ob.name else None)
        back[ob.name] = m
        for o in new:
            bpy.data.objects.remove(o)
    report['fbx_read_back'] = back
    report['seconds'] = round(time.time() - T0, 1)
    with open(os.path.join(OUT, 'measure.json'), 'w') as fh:
        json.dump(report, fh, indent=1)
    print('DONE', json.dumps(back), flush=True)


main()
