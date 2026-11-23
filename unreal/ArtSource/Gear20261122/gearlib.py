"""GEAR-MODELS-20261115 (22 Nov 2026): shared helpers for the four gear props.

Blender 5.2, background only. All geometry and shading here is our own procedural work, after Codex' own reference
sheets (~/scratch-bm/codex-art-20261122b/out/ref_*.png): no downloaded meshes, images or materials, no brands or text.

The pieces:
  MB        builds a mesh from lathes, lofts, tube sweeps and bmesh boxes, with per-corner UVs (metres) and a bake
            material per face; 'lp' (part-local position) is stored for the shaders that need a part's own frame.
  G         a small node-graph helper for the procedural channel graphs (colour, roughness, metal, height, emission).
  BakeMat   one procedural material per surface kind; its channels are baked one at a time through an Emission node.
  uv_layout, bake, compose, export_fbx, hull: the steps every prop shares.
Units: 1 Blender unit = 1 m, Z up. Export follows the project's measured FBX path (blender-skills, SC02).
"""
import math
import os
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
ASSETS = os.environ.get('S47_GEAR_OUT') or os.path.expanduser('~/Assets/gear-20261122')
I4 = Matrix.Identity(4)


def script_args():
    a = sys.argv
    return a[a.index('--') + 1:] if '--' in a else []


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.unit_settings.system = 'METRIC'
    sc.unit_settings.scale_length = 1.0
    sc.unit_settings.length_unit = 'METERS'
    return sc


def lin(c):
    """An sRGB triple (0..1) to linear RGBA."""
    f = lambda x: x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4
    return (f(c[0]), f(c[1]), f(c[2]), 1.0)


def frame(origin, x, y, z):
    """A placement matrix from an origin and three axis vectors (columns)."""
    m = Matrix.Identity(4)
    for k, v in enumerate((x, y, z)):
        v = Vector(v)
        m[0][k], m[1][k], m[2][k] = v.x, v.y, v.z
    m[0][3], m[1][3], m[2][3] = origin
    return m


def fillet(points, radius, nseg):
    """Rounds the inner corners of a polyline (3D points); radius per corner (number or list)."""
    P = [Vector(p) for p in points]
    out = [P[0]]
    for i in range(1, len(P) - 1):
        R = radius[i - 1] if isinstance(radius, (list, tuple)) else radius
        a, p, b = P[i - 1], P[i], P[i + 1]
        d1, d2 = (a - p).normalized(), (b - p).normalized()
        th = math.acos(max(-1.0, min(1.0, d1.dot(d2))))
        if R <= 0 or th > math.pi - 1e-3:
            out.append(p)
            continue
        t = R / math.tan(th / 2)
        s, e = p + d1 * t, p + d2 * t
        c = p + (d1 + d2).normalized() * (R / math.sin(th / 2))
        u0, u1 = (s - c), (e - c)
        ang = u0.angle(u1)
        ax = u0.cross(u1).normalized()
        for k in range(nseg + 1):
            out.append(c + Matrix.Rotation(ang * k / nseg, 3, ax) @ u0)
    out.append(P[-1])
    return out


def _hash(ix, iy, iz, seed):
    h = (ix * 374761393 + iy * 668265263 + iz * 1274126177 + seed * 1442695041) & 0xFFFFFFFF
    h = ((h ^ (h >> 13)) * 1274126177) & 0xFFFFFFFF
    return ((h ^ (h >> 16)) & 0xFFFF) / 65535.0


def vnoise(p, scale, seed=0):
    """Smooth value noise in -1..1 (deterministic; used to displace vertices)."""
    x, y, z = p[0] * scale, p[1] * scale, p[2] * scale
    ix, iy, iz = math.floor(x), math.floor(y), math.floor(z)
    fx, fy, fz = x - ix, y - iy, z - iz
    sx, sy, sz = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy), fz * fz * (3 - 2 * fz)
    acc = 0.0
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1):
                w = (sx if dx else 1 - sx) * (sy if dy else 1 - sy) * (sz if dz else 1 - sz)
                acc += w * _hash(ix + dx, iy + dy, iz + dz, seed)
    return acc * 2 - 1


# ---------------------------------------------------------------------------------------------------------------- mesh

class MB:
    """Vertices, faces with per-corner UVs (metres, one island per part section) and a bake material name per face."""

    def __init__(self, name):
        self.name = name
        self.v, self.lp = [], []
        self.f, self.uv, self.mat, self.prio = [], [], [], []
        self.isl = 0

    def vert(self, co, xf, local=None):
        co = Vector(co)
        self.v.append(xf @ co)
        self.lp.append(co.copy() if local is None else Vector(local))
        return len(self.v) - 1

    def island(self):
        # a distinct offset per island, so no two islands ever share a UV at a shared vertex (packing moves them all)
        self.isl += 1
        return Vector((self.isl * 0.0173, self.isl * 0.0071))

    def face(self, idx, uvs, mat, prio=1.0):
        assert len(idx) == len(uvs) >= 3, (self.name, len(idx), len(uvs))
        self.f.append(list(idx))
        self.uv.append([(float(u[0]), float(u[1])) for u in uvs])
        self.mat.append(mat)
        self.prio.append(prio)

    def loft(self, rings, mat, xf=I4, closed=True, mats=None, split=(), cap0=None, cap1=None, prio=1.0, cap_prio=None,
             loop=False, end_caps=None, lrings=None):
        """Quads between consecutive rings (lists of local points, equal counts). A ring is a closed loop unless closed=False.
        Rows run from ring i to i+1; with points ordered counter-clockwise about +z, rows whose rings rise face outward.
        cap0/cap1 close the first ring (facing back along the rows) and the last ring (facing forward) with an n-gon.
        loop joins the last ring back to the first. end_caps (open rings with loop=True): n-gons over the profile at the two ends.
        lrings: the same rings before a deformation, stored as 'lp' (so a shader can draw on the undeformed shape)."""
        nr, nv = len(rings), len(rings[0])
        idx = [[self.vert(p, xf, local=(lrings[i][j] if lrings else None)) for j, p in enumerate(ring)] for i, ring in enumerate(rings)]
        loc = [[Vector(p) for p in ring] for ring in rings]
        nseg = nv if closed else nv - 1
        rows = [(i, i + 1) for i in range(nr - 1)] + ([(nr - 1, 0)] if loop else [])
        off, v = self.island(), 0.0
        for k, (i0, i1) in enumerate(rows):
            if k and i0 in split:
                off, v = self.island(), 0.0
            ra, rb = loc[i0], loc[i1]
            # u: perimeter distance, centred, measured on each ring; v: mean distance between the rings
            def ucoords(ring):
                acc = [0.0]
                for j in range(nseg):
                    acc.append(acc[-1] + (ring[(j + 1) % nv] - ring[j]).length)
                h = acc[-1] / 2
                return [a - h for a in acc]
            ua, ub = ucoords(ra), ucoords(rb)
            dv = sum((rb[j] - ra[j]).length for j in range(nv)) / nv
            m = mats[k] if mats else mat
            for j in range(nseg):
                j1 = (j + 1) % nv
                uvs = [(off.x + ua[j], off.y + v), (off.x + ua[j + 1], off.y + v), (off.x + ub[j + 1], off.y + v + dv),
                       (off.x + ub[j], off.y + v + dv)]
                self.face([idx[i0][j], idx[i0][j1], idx[i1][j1], idx[i1][j]], uvs, m, prio)
            v += dv
        for cap, i, flip in ((cap0, 0, True), (cap1, nr - 1, False)):
            if cap is None:
                continue
            o = self.island()
            uvs = [(o.x + p.x, o.y + p.y) for p in loc[i]]
            ids = list(idx[i])
            if flip:
                ids, uvs = ids[::-1], uvs[::-1]
            self.face(ids, uvs, cap, cap_prio if cap_prio is not None else prio * 0.7)
        if end_caps:
            # the profile polygons at the two open ends of a partial revolution
            for j, flip in ((0, False), (nv - 1, True)):
                o = self.island()
                ids = [idx[i][j] for i in range(nr)]
                pts = [loc[i][j] for i in range(nr)]
                rad = Vector((pts[0].x, pts[0].y, 0)).normalized()
                uvs = [(o.x + p.dot(rad), o.y + p.z) for p in pts]
                if flip:
                    ids, uvs = ids[::-1], uvs[::-1]
                self.face(ids, uvs, end_caps, prio * 0.6)
        return idx

    def lathe(self, prof, seg, mat, xf=I4, arc=None, deform=None, **kw):
        """Revolves prof [(r, h), ...] about the local z axis (partial when arc=(a0, a1)). deform(co, i, a) -> co (local)."""
        full = arc is None
        a0, a1 = (0.0, 2 * math.pi) if full else arc
        nv = seg if full else seg + 1
        rings = []
        for i, (r, h) in enumerate(prof):
            ring = []
            for j in range(nv):
                a = a0 + (a1 - a0) * j / seg
                co = Vector((r * math.cos(a), r * math.sin(a), h))
                if deform:
                    co = deform(co, i, a)
                ring.append(co)
            rings.append(ring)
        return self.loft(rings, mat, xf=xf, closed=full, **kw)

    def sweep(self, path, sides, rx, mat, ry=None, xf=I4, prio=1.0, up=(0, 0, 1), cap0=None, cap1=None, section=None):
        """A tube along path (local points). section(k) -> (a, b) on the unit square/circle; rx along the frame normal
        (from up x tangent), ry along the binormal."""
        ry = rx if ry is None else ry
        P = [Vector(p) for p in path]
        n = len(P)
        T = [(P[min(i + 1, n - 1)] - P[max(i - 1, 0)]).normalized() for i in range(n)]
        N0 = Vector(up).cross(T[0])
        if N0.length < 1e-6:
            N0 = Vector((1, 0, 0)).cross(T[0])
        N = [N0.normalized()]
        for i in range(1, n):
            q = N[-1] - T[i] * N[-1].dot(T[i])
            N.append(q.normalized())
        sec = section or (lambda k: (math.cos(2 * math.pi * k / sides), math.sin(2 * math.pi * k / sides)))
        pts = [sec(k) for k in range(sides)]
        rings = []
        for i in range(n):
            B = T[i].cross(N[i])
            rings.append([P[i] + N[i] * (a * rx) + B * (b * ry) for a, b in pts])
        # (the loft's rows go along the path; caps use the first/last ring)
        idx = self.loft(rings, mat, xf=xf, prio=prio)
        for cap, i, flip in ((cap0, 0, True), (cap1, n - 1, False)):
            if cap is None:
                continue
            o = self.island()
            ids = list(idx[i])
            uvs = [(o.x + a * rx, o.y + b * ry) for a, b in pts]
            if flip:
                ids, uvs = ids[::-1], uvs[::-1]
            self.face(ids, uvs, cap, prio * 0.7)
        return idx

    def add_bm(self, bm, mat, xf=I4, prio=1.0, matfn=None):
        """Copies a bmesh (in its local frame) with box-projected UVs, one island per dominant axis direction."""
        bm.verts.index_update()
        bm.normal_update()
        ids = [self.vert(v.co, xf) for v in bm.verts]
        offs = {}
        for f in bm.faces:
            n = f.normal
            ax = max(range(3), key=lambda k: abs(n[k]))
            key = (ax, n[ax] > 0)
            if key not in offs:
                offs[key] = self.island()
            o = offs[key]
            a, b = {0: (1, 2), 1: (0, 2), 2: (0, 1)}[ax]
            uvs = [(o.x + l.vert.co[a], o.y + l.vert.co[b]) for l in f.loops]
            self.face([ids[l.vert.index] for l in f.loops], uvs, matfn(f) if matfn else mat, prio)

    def build(self, mats, sharp_deg=40.0, collection=None, post=None):
        """post(bm): runs on the quads before the smoothing flags and the triangulation (local refinement, deformation)."""
        me = bpy.data.meshes.new(self.name)
        me.from_pydata([tuple(v) for v in self.v], [], self.f)
        uvl = me.uv_layers.new(name='UVMap')
        uvl.uv.foreach_set('vector', [c for fu in self.uv for uv in fu for c in uv])
        names = []
        for m in self.mat:
            if m not in names:
                names.append(m)
        for n in names:
            me.materials.append(mats[n].mat)
        me.polygons.foreach_set('material_index', [names.index(m) for m in self.mat])
        a = me.attributes.new('prio', 'FLOAT', 'FACE')
        a.data.foreach_set('value', self.prio)
        a = me.attributes.new('lp', 'FLOAT_VECTOR', 'POINT')
        a.data.foreach_set('vector', [c for v in self.lp for c in v])
        ob = bpy.data.objects.new(self.name, me)
        (collection or bpy.context.scene.collection).objects.link(ob)
        bm = bmesh.new()
        bm.from_mesh(me)
        if post:
            post(bm)
        lim = math.radians(sharp_deg)
        for f in bm.faces:
            f.smooth = True
        for e in bm.edges:
            e.smooth = len(e.link_faces) == 2 and e.calc_face_angle(math.pi) < lim
        bmesh.ops.triangulate(bm, faces=bm.faces[:], quad_method='BEAUTY', ngon_method='BEAUTY')
        bm.to_mesh(me)
        bm.free()
        me.update()
        return ob


def bm_box(x0, x1, y0, y1, z0, z1, bevel=0.0, segs=1):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co = Vector((x0 + (v.co.x + .5) * (x1 - x0), y0 + (v.co.y + .5) * (y1 - y0), z0 + (v.co.z + .5) * (z1 - z0)))
    if bevel > 0:
        bmesh.ops.bevel(bm, geom=bm.edges[:], offset=bevel, offset_type='OFFSET', segments=segs, profile=0.5, affect='EDGES',
                        clamp_overlap=True)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    return bm


def rrect(hw, hd, rc, nw, nd, nc):
    """A rounded rectangle (half width hw along x, half depth hd along y, corner radius rc), counter-clockwise from +x.
    nw/nd segments along the straight x/y sides, nc per corner."""
    sx, sy = hw - rc, hd - rc
    corners = [((sx, sy), 0), ((-sx, sy), 90), ((-sx, -sy), 180), ((sx, -sy), 270)]
    seq = []
    # straight runs between corners, then the corner arcs
    runs = [((hw, -sy), (hw, sy), nd), ((sx, hd), (-sx, hd), nw), ((-hw, sy), (-hw, -sy), nd), ((-sx, -hd), (sx, -hd), nw)]
    for (a, b, n), ((cx, cy), a0) in zip(runs, corners):
        for k in range(n):
            t = k / n
            seq.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t))
        for k in range(nc):
            ang = math.radians(a0 + 90 * k / nc)
            seq.append((cx + rc * math.cos(ang), cy + rc * math.sin(ang)))
    # rotate the list so it starts at the middle of the +x side (the seam)
    half = nd // 2
    pts = seq[half:] + seq[:half]
    return pts


def hull(name, pts, collection=None):
    """A convex collision hull (UCX_) from points."""
    bm = bmesh.new()
    vs = [bm.verts.new(Vector(p)) for p in pts]
    res = bmesh.ops.convex_hull(bm, input=vs)
    junk = list({g for g in res['geom_interior'] + res['geom_unused'] if isinstance(g, bmesh.types.BMVert)})
    if junk:
        bmesh.ops.delete(bm, geom=junk, context='VERTS')
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-6)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    (collection or bpy.context.scene.collection).objects.link(ob)
    return ob


def box_pts(x0, x1, y0, y1, z0, z1, xf=I4):
    return [xf @ Vector((x, y, z)) for x in (x0, x1) for y in (y0, y1) for z in (z0, z1)]


def cyl_pts(r, z0, z1, n, xf=I4):
    return [xf @ Vector((r * math.cos(2 * math.pi * k / n), r * math.sin(2 * math.pi * k / n), z)) for k in range(n) for z in (z0, z1)]


# ---------------------------------------------------------------------------------------------------------- node graphs

class G:
    """Node helpers over one material's tree. Inputs take a socket or a constant."""

    def __init__(self, mat):
        self.nt = mat.node_tree
        self.nt.nodes.clear()
        self._tc = self._geo = self._lp = None

    def node(self, t, **kw):
        n = self.nt.nodes.new(t)
        for k, v in kw.items():
            setattr(n, k, v)
        return n

    def set(self, sock, x):
        if isinstance(x, bpy.types.NodeSocket):
            self.nt.links.new(x, sock)
            return
        dv = sock.default_value
        try:
            n = len(dv)
        except TypeError:
            n = 0
        if n:
            x = tuple(x) if isinstance(x, (tuple, list, Vector)) else (float(x),) * min(n, 3)
            if len(x) < n:
                x = tuple(x) + (1.0,) * (n - len(x))
            sock.default_value = x[:n]
        else:
            sock.default_value = float(x)

    @property
    def P(self):
        if self._tc is None:
            self._tc = self.node('ShaderNodeTexCoord')
        return self._tc.outputs['Object']

    @property
    def geo(self):
        if self._geo is None:
            self._geo = self.node('ShaderNodeNewGeometry')
        return self._geo

    @property
    def N(self):
        return self.geo.outputs['Normal']

    @property
    def LP(self):
        if self._lp is None:
            self._lp = self.node('ShaderNodeAttribute', attribute_type='GEOMETRY', attribute_name='lp')
        return self._lp.outputs['Vector']

    def m(self, op, a, b=0.0, c=0.0, clamp=False):
        n = self.node('ShaderNodeMath', operation=op, use_clamp=clamp)
        self.set(n.inputs[0], a)
        self.set(n.inputs[1], b)
        self.set(n.inputs[2], c)
        return n.outputs[0]

    def add(self, a, b): return self.m('ADD', a, b)
    def sub(self, a, b): return self.m('SUBTRACT', a, b)
    def mul(self, a, b): return self.m('MULTIPLY', a, b)
    def mx(self, a, b): return self.m('MAXIMUM', a, b)
    def mn(self, a, b): return self.m('MINIMUM', a, b)
    def inv(self, a): return self.m('SUBTRACT', 1.0, a)
    def clamp(self, a): return self.m('ADD', a, 0.0, clamp=True)

    def mr(self, x, a, b, lo=0.0, hi=1.0, smooth=False, clamp=True):
        n = self.node('ShaderNodeMapRange', data_type='FLOAT', interpolation_type='SMOOTHSTEP' if smooth else 'LINEAR', clamp=clamp)
        for k, v in enumerate((x, a, b, lo, hi)):
            self.set(n.inputs[k], v)
        return n.outputs[0]

    def band(self, x, a, b, soft):
        """1 between a and b, with soft edges."""
        return self.mul(self.mr(x, a - soft, a + soft, smooth=True), self.mr(x, b + soft, b - soft, smooth=True))

    def _mix(self, kind, a, b, f):
        n = self.node('ShaderNodeMix', data_type=kind, clamp_factor=True)
        s = {x.identifier: x for x in n.inputs}
        sfx = {'RGBA': 'Color', 'FLOAT': 'Float', 'VECTOR': 'Vector'}[kind]
        self.set(s['Factor_Float'], f)
        self.set(s['A_' + sfx], a)
        self.set(s['B_' + sfx], b)
        return {x.identifier: x for x in n.outputs}['Result_' + sfx]

    def mix(self, a, b, f): return self._mix('RGBA', a, b, f)
    def mixf(self, a, b, f): return self._mix('FLOAT', a, b, f)

    def noise(self, v, scale, detail=2.0, rough=0.5, distort=0.0, col=False):
        n = self.node('ShaderNodeTexNoise')
        self.set(n.inputs['Vector'], v)
        self.set(n.inputs['Scale'], scale)
        self.set(n.inputs['Detail'], detail)
        self.set(n.inputs['Roughness'], rough)
        self.set(n.inputs['Distortion'], distort)
        return n.outputs['Color' if col else 'Fac']

    def vor(self, v, scale, feature='F1', rand=1.0, out='Distance', dims='3D'):
        n = self.node('ShaderNodeTexVoronoi', feature=feature, voronoi_dimensions=dims)
        self.set(n.inputs['Vector'], v)
        self.set(n.inputs['Scale'], scale)
        self.set(n.inputs['Randomness'], rand)
        return n.outputs[out]

    def mapping(self, v, loc=(0, 0, 0), rot=(0, 0, 0), scale=(1, 1, 1)):
        n = self.node('ShaderNodeMapping', vector_type='POINT')
        self.set(n.inputs['Vector'], v)
        self.set(n.inputs['Location'], loc)
        self.set(n.inputs['Rotation'], rot)
        self.set(n.inputs['Scale'], scale)
        return n.outputs[0]

    def xyz(self, v):
        n = self.node('ShaderNodeSeparateXYZ')
        self.set(n.inputs[0], v)
        return n.outputs[0], n.outputs[1], n.outputs[2]

    def comb(self, x, y, z):
        n = self.node('ShaderNodeCombineXYZ')
        for k, c in enumerate((x, y, z)):
            self.set(n.inputs[k], c)
        return n.outputs[0]

    def vec(self, op, a, b=None, sc=None):
        n = self.node('ShaderNodeVectorMath', operation=op)
        self.set(n.inputs[0], a)
        if b is not None:
            self.set(n.inputs[1], b)
        if sc is not None:
            self.set(n.inputs['Scale'], sc)
        return n.outputs[1] if op in ('DOT_PRODUCT', 'LENGTH', 'DISTANCE') else n.outputs[0]

    def up(self):
        return self.vec('DOT_PRODUCT', self.N, (0, 0, 1))

    def edges(self, radius, samples=8, lo=0.995, hi=0.90):
        """1 at hard edges (the bevel normal leaves the shading normal)."""
        b = self.node('ShaderNodeBevel', samples=samples)
        self.set(b.inputs['Radius'], radius)
        d = self.vec('DOT_PRODUCT', b.outputs['Normal'], self.N)
        return self.mr(d, lo, hi)

    def triplanar(self, p, fn, sharp=4.0):
        """fn(uv, k) evaluated in the three axis planes (k = 0 yz, 1 xz, 2 xy), blended by the normal: a 2D pattern never
        smears where a surface runs nearly parallel to a 3D pattern's cell walls."""
        x, y, z = self.xyz(p)
        nx, ny, nz = self.xyz(self.vec('ABSOLUTE', self.N))
        w = [self.m('POWER', c, sharp) for c in (nx, ny, nz)]
        tot = self.add(self.add(w[0], w[1]), self.add(w[2], 1e-6))
        acc = 0.0
        for k, (u, v) in enumerate(((y, z), (x, z), (x, y))):
            acc = self.add(acc, self.mul(fn(self.comb(u, v, 0.0), k), w[k]))
        return self.m('DIVIDE', acc, tot)

    def scratch(self, p, scale, stretch, width, amount, seed, rot=(0, 0, 0)):
        """Thin random scratch lines: edges of stretched 2D Voronoi cells (triplanar), kept where a coarse noise says so."""
        def one(q, k):
            qq = self.mapping(q, loc=(seed * 1.37 + k * 0.31, seed * 2.11 - k * 0.17, 0.0), rot=(0.0, 0.0, rot[k] + seed * 0.7),
                              scale=(scale, scale * stretch, 1.0))
            d = self.vor(qq, 1.0, 'DISTANCE_TO_EDGE', dims='2D')
            return self.mr(d, width, 0.0, smooth=True)
        line = self.triplanar(p, one)
        sparse = self.mr(self.noise(self.mapping(p, loc=(seed * 3.1, seed, -seed)), scale * 0.12, 2.0), 1.0 - amount, 1.08 - amount)
        return self.mul(line, sparse)

    def cracks(self, p, scale, width):
        """A network of fine cracks (triplanar 2D Voronoi edges)."""
        return self.triplanar(p, lambda q, k: self.mr(self.vor(self.mapping(q, loc=(k * 0.37, k * 0.21, 0.0)), scale,
                                                               'DISTANCE_TO_EDGE', dims='2D'), width, 0.0, smooth=True))

    def azimuth(self, p):
        x, y, _ = self.xyz(p)
        return self.m('ARCTAN2', y, x)

    def fract_turns(self, a, n):
        """fract(n * a / 2pi), a in -pi..pi."""
        return self.m('FRACT', self.mul(self.add(a, math.pi), n / (2 * math.pi)))


class BakeMat:
    """A procedural surface. fn(g) returns its channels: color (linear), rough, metal, height (metres), emis (linear colour)."""

    def __init__(self, name, fn):
        self.name = name
        self.mat = bpy.data.materials.new(name)
        g = self.g = G(self.mat)
        ch = self.ch = fn(g)
        self.out = g.node('ShaderNodeOutputMaterial')
        self.bsdf = g.node('ShaderNodeBsdfPrincipled')
        g.set(self.bsdf.inputs['Base Color'], ch['color'])
        g.set(self.bsdf.inputs['Roughness'], ch.get('rough', 0.5))
        g.set(self.bsdf.inputs['Metallic'], ch.get('metal', 0.0))
        bump = g.node('ShaderNodeBump')
        g.set(bump.inputs['Distance'], 1.0)
        g.set(bump.inputs['Strength'], 1.0)
        g.set(bump.inputs['Height'], ch.get('height', 0.0))
        g.nt.links.new(bump.outputs['Normal'], self.bsdf.inputs['Normal'])
        self.emit = g.node('ShaderNodeEmission')
        g.set(self.emit.inputs['Strength'], 1.0)
        self.img = g.node('ShaderNodeTexImage')
        g.nt.nodes.active = self.img
        self.mode('normal')

    def mode(self, what):
        nt = self.g.nt
        for l in list(nt.links):
            if l.to_socket in (self.out.inputs['Surface'], self.emit.inputs['Color']):
                nt.links.remove(l)
        if what in ('normal', 'preview'):
            nt.links.new(self.bsdf.outputs['BSDF'], self.out.inputs['Surface'])
            return
        src = {'mask': 1.0}.get(what, self.ch.get(what, {'metal': 0.0, 'emis': 0.0, 'rough': 0.5}.get(what, 0.0)))
        self.g.set(self.emit.inputs['Color'], src)
        nt.links.new(self.emit.outputs['Emission'], self.out.inputs['Surface'])


# ---------------------------------------------------------------------------------------------------------------- steps

def select(objs, active=None):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = active or objs[0]


def uv_layout(objs, margin=0.004):
    """Uniform texel density (by 3D area), then the parts' priorities, then one packed 0..1 atlas for all objs."""
    select(objs)
    bpy.context.scene.tool_settings.use_uv_select_sync = True
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.average_islands_scale()
    bpy.ops.object.mode_set(mode='OBJECT')
    for o in objs:
        me = o.data
        uv = me.uv_layers['UVMap'].uv
        prio = me.attributes['prio'].data
        for p in me.polygons:
            k = prio[p.index].value
            if abs(k - 1.0) > 1e-6:
                for li in p.loop_indices:
                    uv[li].vector = uv[li].vector * k
    select(objs)
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.pack_islands(udim_source='CLOSEST_UDIM', rotate=True, rotate_method='ANY', scale=True, merge_overlap=False,
                            margin_method='FRACTION', margin=margin, shape_method='CONCAVE')
    bpy.ops.object.mode_set(mode='OBJECT')
    # into the 0..1 tile
    lo = [min(min(d.vector.x for d in o.data.uv_layers['UVMap'].uv) for o in objs),
          min(min(d.vector.y for d in o.data.uv_layers['UVMap'].uv) for o in objs)]
    sh = Vector((math.floor(lo[0] + 1e-4), math.floor(lo[1] + 1e-4)))
    used = 0.0
    for o in objs:
        uv = o.data.uv_layers['UVMap'].uv
        for d in uv:
            d.vector = d.vector - sh
        for p in o.data.polygons:
            c = [uv[li].vector for li in p.loop_indices]
            used += abs(sum(c[i].x * c[(i + 1) % len(c)].y - c[(i + 1) % len(c)].x * c[i].y for i in range(len(c)))) / 2
    for o in objs:
        for d in o.data.uv_layers['UVMap'].uv:
            assert -1e-4 <= d.vector.x <= 1 + 1e-4 and -1e-4 <= d.vector.y <= 1 + 1e-4, (o.name, tuple(d.vector))
    return used


def use_gpu(scene):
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
                    scene.cycles.device = 'GPU'
                    return kind
            except Exception:  # noqa: BLE001 (try the next kind)
                pass
    except Exception:  # noqa: BLE001
        pass
    scene.cycles.device = 'CPU'
    return 'CPU'


PASSES = ('mask', 'color', 'rough', 'metal', 'emis', 'normal', 'ao')


def bake(objs, mats, size, ao_dist, log=print, samples=16, ao_samples=96, gpu=True):
    """All passes of one atlas (the objs share it), as float arrays (size, size, 4), bottom row first."""
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    dev = use_gpu(sc) if gpu else 'CPU'
    if not gpu:
        sc.cycles.device = 'CPU'
    sc.cycles.use_denoising = False
    if sc.world is None:
        sc.world = bpy.data.worlds.new('BakeWorld')
    sc.world.light_settings.distance = ao_dist
    bk = sc.render.bake
    bk.margin = 8
    bk.use_clear = True
    bk.target = 'IMAGE_TEXTURES'
    select(objs)
    out = {}
    for p in PASSES:
        im = bpy.data.images.new('bake_' + p, size, size, alpha=True, float_buffer=True)
        im.colorspace_settings.name = 'Non-Color'
        for m in mats:
            m.img.image = im
            m.g.nt.nodes.active = m.img
            m.mode(p)
        kind = {'normal': 'NORMAL', 'ao': 'AO'}.get(p, 'EMIT')
        sc.cycles.samples = {'ao': ao_samples, 'normal': 8, 'mask': 1}.get(p, samples)
        import time
        t0 = time.time()
        bpy.ops.object.bake(type=kind, normal_space='TANGENT', normal_r='POS_X', normal_g='POS_Y', normal_b='POS_Z',
                            margin=8, use_clear=True, target='IMAGE_TEXTURES')
        a = np.empty(size * size * 4, np.float32)
        im.pixels.foreach_get(a)
        out[p] = a.reshape(size, size, 4)
        log('  bake %-6s %s %.1fs' % (p, dev, time.time() - t0))
        bpy.data.images.remove(im)
    for m in mats:
        m.mode('normal')
    return out, dev


def to_srgb(x):
    x = np.clip(x, 0.0, 1.0)
    return np.where(x <= 0.0031308, x * 12.92, 1.055 * np.power(x, 1 / 2.4) - 0.055)


def save_png(path, rgb, dither=True):
    """rgb (h, w, 3), already encoded 0..1, bottom row first (Blender's pixel order); written 8-bit, no colour transform.
    dither: triangular (TPDF) noise of one 8-bit step before the rounding, so smooth gradients do not band (fixed seed)."""
    h, w = rgb.shape[:2]
    im = bpy.data.images.new(os.path.basename(path), w, h, alpha=False)
    im.colorspace_settings.name = 'Non-Color'
    rgba = np.ones((h, w, 4), np.float32)
    if dither:
        rng = np.random.default_rng(47)
        rgb = rgb + (rng.random(rgb.shape, np.float32) - rng.random(rgb.shape, np.float32)) / 255.0
    rgba[..., :3] = np.clip(rgb, 0, 1)
    im.pixels.foreach_set(rgba.ravel())
    im.filepath_raw = path
    im.file_format = 'PNG'
    im.save()
    bpy.data.images.remove(im)


def compose(passes, tex_dir, prefix, ao_in_color=0.45, emissive=False):
    """BaseColor (sRGB, cavity dirt from the AO), Normal (DirectX: green flipped for Unreal), ORM (R AO, G roughness,
    B metal, linear) and, when the set has emissive slots, Emissive (sRGB). Gutters get the covered mean."""
    os.makedirs(tex_dir, exist_ok=True)
    cov = passes['mask'][..., 0] > 0.5
    def fill(a, neutral=None):
        a = a[..., :3].copy()
        mean = a[cov].mean(axis=0) if neutral is None else np.array(neutral, np.float32)
        a[~cov] = mean
        return a
    ao = np.clip(fill(passes['ao'], (1, 1, 1))[..., 0], 0, 1)
    color = fill(passes['color'])
    color = color * (1 - ao_in_color + ao_in_color * ao)[..., None]
    rough = np.clip(fill(passes['rough'])[..., 0], 0.02, 1)
    metal = np.clip(fill(passes['metal'], (0, 0, 0))[..., 0], 0, 1)
    nrm = fill(passes['normal'], (0.5, 0.5, 1.0))
    nrm[..., 1] = 1.0 - nrm[..., 1]
    files = {}
    files['BaseColor'] = os.path.join(tex_dir, 'T_%s_BaseColor.png' % prefix)
    save_png(files['BaseColor'], to_srgb(color))
    files['Normal'] = os.path.join(tex_dir, 'T_%s_Normal.png' % prefix)
    save_png(files['Normal'], nrm)
    files['ORM'] = os.path.join(tex_dir, 'T_%s_ORM.png' % prefix)
    save_png(files['ORM'], np.stack([ao, rough, metal], axis=-1))
    if emissive:
        files['Emissive'] = os.path.join(tex_dir, 'T_%s_Emissive.png' % prefix)
        save_png(files['Emissive'], to_srgb(fill(passes['emis'], (0, 0, 0))))
    stats = {'coverage': float(cov.mean()), 'ao_mean': float(ao[cov].mean()), 'rough_mean': float(rough[cov].mean()),
             'metal_max': float(metal[cov].max()), 'color_mean_srgb': [round(float(c), 3) for c in to_srgb(color[cov].mean(axis=0))]}
    return files, stats


def slot_material(name, files, slot, emissive_strength=0.0):
    """The export slot's material, wired to the baked maps (for the .blend; Unreal gets its own instances)."""
    mat = bpy.data.materials.new(name)
    g = G(mat)
    out = g.node('ShaderNodeOutputMaterial')
    bsdf = g.node('ShaderNodeBsdfPrincipled')
    g.nt.links.new(bsdf.outputs['BSDF'], out.inputs['Surface'])
    def tex(path, colour):
        t = g.node('ShaderNodeTexImage')
        t.image = bpy.data.images.load(path, check_existing=True)
        t.image.colorspace_settings.name = 'sRGB' if colour else 'Non-Color'
        return t
    bc = tex(files['BaseColor'], True)
    g.nt.links.new(bc.outputs['Color'], bsdf.inputs['Base Color'])
    orm = tex(files['ORM'], False)
    r, gr, b = g.xyz(orm.outputs['Color'])
    g.nt.links.new(gr, bsdf.inputs['Roughness'])
    g.nt.links.new(b, bsdf.inputs['Metallic'])
    nt = tex(files['Normal'], False)
    x, y, z = g.xyz(nt.outputs['Color'])
    nm = g.node('ShaderNodeNormalMap')
    g.nt.links.new(g.comb(x, g.inv(y), z), nm.inputs['Color'])   # back to OpenGL for Blender
    g.nt.links.new(nm.outputs['Normal'], bsdf.inputs['Normal'])
    if 'Emissive' in files and emissive_strength > 0:
        e = tex(files['Emissive'], True)
        g.nt.links.new(e.outputs['Color'], bsdf.inputs['Emission Color'])
        g.set(bsdf.inputs['Emission Strength'], emissive_strength)
    return mat, bsdf


def join_for_export(parts, name, slot_of, slot_order, slot_mats):
    """Joins the bake parts into one export mesh at the pivot, with the export material slots in slot_order."""
    for p in parts:
        p.location = (0, 0, 0)
    select(parts, parts[0])
    if len(parts) > 1:
        bpy.ops.object.join()
    ob = bpy.context.view_layer.objects.active
    ob.name = name
    ob.data.name = name
    me = ob.data
    old = [m.name if m else None for m in me.materials]
    idx = [0] * len(me.polygons)
    me.polygons.foreach_get('material_index', idx)
    new_idx = [slot_order.index(slot_of[old[i]]) for i in idx]
    me.materials.clear()
    for s in slot_order:
        me.materials.append(slot_mats[s])
    me.polygons.foreach_set('material_index', new_idx)
    for a in ('prio', 'lp'):
        if a in me.attributes:
            me.attributes.remove(me.attributes[a])
    me.update()
    used = sorted(set(new_idx))
    assert used == list(range(len(slot_order))), (name, used, slot_order)
    return ob


class slot_names:
    """For one export: ob's slot materials carry their slot's name (the FBX writes a material's name as the slot name, which
    Unreal's import rows map), whatever other set's material holds that name now; every name is put back afterwards."""

    def __init__(self, ob):
        self.ob, self.undo = ob, []

    def __enter__(self):
        mine = [m for m in self.ob.data.materials if m]
        want = {m: m.name.split('__', 1)[1] if '__' in m.name else m.name for m in mine}
        for m, slot in want.items():
            other = bpy.data.materials.get(slot)
            if other is not None and other is not m:
                self.undo.append((other, other.name))
                other.name = '__aside__' + slot
        for m, slot in want.items():
            if m.name != slot:
                self.undo.append((m, m.name))
                m.name = slot
            assert m.name == slot, (m.name, slot)
        return self.ob

    def __exit__(self, *exc):
        for m, _ in self.undo:
            m.name = '__tmp__' + m.name
        for m, name in reversed(self.undo):
            m.name = name
        return False


def export_fbx(path, objs):
    """The project's measured FBX path (blender-skills: SC02): Blender metric Z-up, -Y forward, unit scale applied."""
    select(objs)
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_NONE', axis_forward='-Y', axis_up='Z', bake_space_transform=False,
                             use_mesh_modifiers=True, add_leaf_bones=False, path_mode='AUTO', colors_type='SRGB')


def measure(ob):
    vs = [ob.matrix_world @ v.co for v in ob.data.vertices]
    lo = Vector((min(v.x for v in vs), min(v.y for v in vs), min(v.z for v in vs)))
    hi = Vector((max(v.x for v in vs), max(v.y for v in vs), max(v.z for v in vs)))
    tris = sum(len(p.vertices) - 2 for p in ob.data.polygons)
    return {'min': [round(c, 5) for c in lo], 'max': [round(c, 5) for c in hi], 'size_m': [round(c, 5) for c in (hi - lo)], 'tris': tris}
