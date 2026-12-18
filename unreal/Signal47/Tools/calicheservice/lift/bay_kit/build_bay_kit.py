"""bay_kit: bygg, UV, baking, LOD, eksport, kontroll og forhaandsvisning i ett Blender-kall.

    python3 ~/.claude/skills/signal47-nattskift/scripts/q.py blender -b --factory-startup -P build_bay_kit.py -- UTMAPPE [geo]

`geo` hopper over bakingen og viser prosedyrematerialene direkte (rask formkontroll).
Trykkarkene (UTMAPPE/labels) lages foerst av bay_labels.py med Pillow.
"""
import json
import math
import os
import sys
import time
from math import pi, radians, sqrt

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import bay_geo as G_  # noqa: E402
from bay_geo import T, RX, RY, RZ  # noqa: E402

argv = sys.argv[sys.argv.index('--') + 1:]
OUT = os.path.abspath(argv[0])
GEO_ONLY = 'geo' in argv[1:]
NO_PREVIEW = 'nopreview' in argv[1:]
PRE = os.path.join(OUT, 'preview')
os.makedirs(PRE, exist_ok=True)
ATLAS, PAD_PX = 2048, 6
PREFIX = 'SM_CalicheLift_Bay'
SETS = {'oil': dict(mat='M_CalicheLift_BayOil', tex='T_CalicheLift_BayOil', sheet='L_BayOil.png', td_max=1024),
        'tyre': dict(mat='M_CalicheLift_BayTyre', tex='T_CalicheLift_BayTyre', sheet='L_BayTyre.png', td_max=1024),
        'wall': dict(mat='M_CalicheLift_BayWall', tex='T_CalicheLift_BayWall', sheet='L_BayWall.png', td_max=2048)}
PROBLEMS = []
T0 = time.time()


def log(*a):
    print('[bay_kit %6.1fs]' % (time.time() - T0), *a, flush=True)


D = dict
MAT_DEFS = {
    'drumA': D(kind='paint', col=(.012, .035, .16), chips=.9, dent=.0022, grime=.7),
    'drumA_plain': D(kind='paint', col=(.012, .035, .16), chips=1.0, grime=.7),
    'drumB': D(kind='paint', col=(.61, .31, .012), chips=.8, dent=.0022, grime=.8),
    'drumB_plain': D(kind='paint', col=(.02, .02, .022), chips=1.0, grime=.7),
    'paint_red': D(kind='paint', col=(.36, .028, .02), chips=.9, grime=.8),
    'paint_green': D(kind='paint', col=(.03, .10, .06), chips=.9, grime=.9),
    'paint_black': D(kind='paint', col=(.02, .02, .02), chips=.5, grime=.3),
    'paint_blue': D(kind='paint', col=(.03, .08, .21), chips=1.0, grime=.7),
    'sign': D(kind='paint', col=(.78, .76, .66), chips=.35, grime=.5, rough=.5),
    'outline': D(kind='flat', col=(.50, .045, .03), rough=.75, worn=.5, plain=1),
    'zinc': D(kind='metal', col=(.55, .55, .52), rough=.45, rust=.3),
    'steel': D(kind='metal', col=(.27, .26, .25), rough=.5, rust=.55),
    'tool_steel': D(kind='metal', col=(.36, .36, .36), rough=.36, rust=.25),
    'chrome': D(kind='metal', col=(.76, .76, .77), rough=.18, rust=.15),
    'galv': D(kind='metal', col=(.56, .58, .58), rough=.5, rust=.3),
    'brass': D(kind='metal', col=(.65, .45, .15), rough=.35, rust=.05),
    'lead': D(kind='metal', col=(.25, .26, .28), rough=.6, rust=.0),
    'copper': D(kind='metal', col=(.70, .33, .18), rough=.35, rust=.0),
    'rubber': D(kind='flat', col=(.03, .03, .03), rough=.85, worn=.3),
    'belt': D(kind='flat', col=(.022, .022, .022), rough=.7, worn=.2),
    'vinyl': D(kind='flat', col=(.22, .02, .018), rough=.5, worn=.6),
    'vinyl_red': D(kind='flat', col=(.48, .03, .02), rough=.42, worn=.4),
    'vinyl_blue': D(kind='flat', col=(.03, .08, .33), rough=.42, worn=.4),
    'acetate': D(kind='flat', col=(.70, .50, .05), rough=.3, worn=.2),
    'gasket': D(kind='flat', col=(.15, .16, .17), rough=.8, worn=.3),
    'cork': D(kind='flat', col=(.48, .32, .17), rough=.9, worn=.4),
    'card': D(kind='flat', col=(.60, .48, .29), rough=.8, worn=.5),
    'rag': D(kind='flat', col=(.42, .04, .03), rough=.92, worn=.9, weave=1),
    'rag_dirty': D(kind='flat', col=(.30, .27, .23), rough=.92, worn=1.0, weave=1),
    'wood': D(kind='wood', col=(.36, .20, .09), grain=(18, 18, 1.2)),
    'wood_x': D(kind='wood', col=(.27, .15, .07), grain=(1.2, 18, 18)),
    'wood_slat': D(kind='wood', col=(.30, .19, .09), grain=(1.2, 18, 18)),
    'oil': D(kind='oil'),
    'tyre': D(kind='tyre'),
}


# ============================================================================ noder
class G:
    def __init__(self, mat):
        self.t = mat.node_tree
        self.l = self.t.links

    def node(self, typ, **kw):
        n = self.t.nodes.new(typ)
        for k, v in kw.items():
            setattr(n, k, v)
        return n

    def put(self, inp, v):
        if isinstance(v, bpy.types.NodeSocket):
            self.l.new(v, inp)
        elif isinstance(v, (tuple, list)):
            try:
                want = len(inp.default_value)
            except TypeError:
                want = len(v)
            inp.default_value = (tuple(v) + (1,)) if (len(v) == 3 and want == 4) else tuple(v)
        else:
            inp.default_value = v

    def math(self, op, a, b=None, clamp=False):
        n = self.node('ShaderNodeMath', operation=op)
        n.use_clamp = clamp
        self.put(n.inputs[0], a)
        if b is not None:
            self.put(n.inputs[1], b)
        return n.outputs[0]

    def add(self, a, b):
        return a + b if isinstance(a, (int, float)) and isinstance(b, (int, float)) else self.math('ADD', a, b)

    def sub(self, a, b):
        return a - b if isinstance(a, (int, float)) and isinstance(b, (int, float)) else self.math('SUBTRACT', a, b)

    def mul(self, a, b):
        return a * b if isinstance(a, (int, float)) and isinstance(b, (int, float)) else self.math('MULTIPLY', a, b)

    def sat(self, a):
        return self.math('ADD', a, 0.0, clamp=True)

    def ramp(self, v, lo, hi):
        n = self.node('ShaderNodeMapRange')
        n.clamp = True
        self.put(n.inputs[0], v)
        n.inputs[1].default_value, n.inputs[2].default_value = lo, hi
        n.inputs[3].default_value, n.inputs[4].default_value = 0.0, 1.0
        return n.outputs[0]

    def noise(self, P, scale, detail=3.0, stretch=None):
        vec = P
        if stretch:
            m = self.node('ShaderNodeVectorMath', operation='MULTIPLY')
            self.l.new(P, m.inputs[0])
            m.inputs[1].default_value = stretch
            vec = m.outputs[0]
        n = self.node('ShaderNodeTexNoise')
        self.l.new(vec, n.inputs['Vector'])
        n.inputs['Scale'].default_value = scale
        n.inputs['Detail'].default_value = detail
        return n.outputs[0]

    def mixf(self, f, a, b):
        n = self.node('ShaderNodeMix', data_type='FLOAT')
        self.put(n.inputs[0], f); self.put(n.inputs[2], a); self.put(n.inputs[3], b)
        return n.outputs[0]

    def mixc(self, f, a, b):
        n = self.node('ShaderNodeMix', data_type='RGBA')
        self.put(n.inputs[0], f); self.put(n.inputs[6], a); self.put(n.inputs[7], b)
        return n.outputs[2]

    def scale(self, col, f):
        n = self.node('ShaderNodeVectorMath', operation='SCALE')
        self.put(n.inputs[0], col); self.put(n.inputs[3], f)
        return n.outputs[0]


MATS = {}       # (sett, navn) -> dict


def bake_mat(mset, name, sheet):
    key = (mset, name)
    if key in MATS:
        return MATS[key]['mat']
    o = MAT_DEFS[name]
    kind, col, rough = o['kind'], o.get('col', (.5, .5, .5)), o.get('rough', .5)
    m = bpy.data.materials.new('BK_%s_%s' % (mset, name))
    m.use_nodes = True
    m.node_tree.nodes.clear()
    g = G(m)
    P = g.node('ShaderNodeTexCoord').outputs['Object']
    sep = g.node('ShaderNodeSeparateXYZ')
    g.l.new(P, sep.inputs[0])
    X, Y, Z = sep.outputs[0], sep.outputs[1], sep.outputs[2]
    big, mid, fine = g.noise(P, 7, 3), g.noise(P, 55, 3), g.noise(P, 420, 2)
    geo = g.node('ShaderNodeNewGeometry')
    bev = g.node('ShaderNodeBevel', samples=6)
    bev.inputs['Radius'].default_value = o.get('bev', .002 if mset == 'wall' else .003)
    dot = g.node('ShaderNodeVectorMath', operation='DOT_PRODUCT')
    g.l.new(bev.outputs[0], dot.inputs[0]); g.l.new(geo.outputs['Normal'], dot.inputs[1])
    bev2 = g.node('ShaderNodeBevel', samples=6)      # bredere avrunding bare til slitasjemasken
    bev2.inputs['Radius'].default_value = .004 if mset == 'wall' else .009
    dot2 = g.node('ShaderNodeVectorMath', operation='DOT_PRODUCT')
    g.l.new(bev2.outputs[0], dot2.inputs[0]); g.l.new(geo.outputs['Normal'], dot2.inputs[1])
    edge = g.ramp(dot2.outputs['Value'], .995, .88)
    sepn = g.node('ShaderNodeSeparateXYZ')
    g.l.new(geo.outputs['Normal'], sepn.inputs[0])
    topm = g.mul(g.ramp(sepn.outputs[2], .55, .9), g.ramp(g.noise(P, 9, 3), .38, .66))     # stoev og oljesoel paa flater som vender opp
    ao = g.node('ShaderNodeAmbientOcclusion', samples=6)
    ao.inputs['Distance'].default_value = .012 if mset == 'wall' else .04
    cav = g.ramp(ao.outputs['AO'], .85, .35)
    if o.get('plain'):      # malte omriss ligger oppaa hverandre i samme plan: ingen kant- eller hulromseffekt
        edge, cav = 0.0, 0.0
    uv = g.node('ShaderNodeUVMap', uv_map='lab')
    lt = g.node('ShaderNodeTexImage', image=sheet, extension='CLIP')
    g.l.new(uv.outputs[0], lt.inputs[0])
    la, lc = lt.outputs['Alpha'], lt.outputs['Color']
    if mset == 'wall':
        dust = 0.0
    else:       # stoev og oljesoel nederst mot gulvet
        dust = g.sat(g.add(g.mul(g.ramp(Z, .16, 0.0), g.add(.35, g.mul(big, 1.0))), g.mul(topm, .55)))
    metal, h = 0.0, g.mul(g.sub(fine, .5), 2e-5)
    if kind == 'paint':
        base = g.scale(col, g.add(.84, g.mul(big, .32)))
        base = g.mixc(la, base, lc)
        chips = g.mul(g.ramp(g.noise(P, 32, 4), .60, .67), o.get('chips', .5))
        chips = g.mul(chips, g.add(.12, g.mul(g.ramp(Z, .32, .02), .88)))     # avskalling der foetter og jekker treffer, ikke jevnt over alt
        wear = g.add(g.mul(edge, g.add(.25, g.mul(mid, 1.3))), g.mul(chips, g.ramp(big, .40, .58)))
        chip = g.ramp(wear, .45, .6)
        halo = g.sat(g.sub(g.ramp(wear, .28, .45), chip))
        bc = g.mixc(g.mul(halo, .6), base, (.15, .065, .03))
        bc = g.mixc(chip, bc, g.scale((.24, .13, .075), g.add(.6, g.mul(mid, .8))))
        streak = g.mul(g.ramp(g.noise(P, 9, 3, stretch=(6, 6, .35)), .50, .70), o.get('grime', .5))
        grime = g.sat(g.add(g.add(g.mul(cav, .8), g.mul(dust, .75)), g.mul(streak, .65)))
        bc = g.mixc(grime, bc, (.045, .036, .028))
        r = g.sat(g.add(g.mixf(chip, g.add(rough - .12, g.mul(mid, .22)), .72), g.mul(grime, .22)))
        metal = g.mul(chip, .25)
        h = g.add(h, g.mul(chip, -7e-5))
        if o.get('dent'):
            h = g.add(h, g.mul(g.ramp(g.noise(P, 4.5, 2), .60, .78), -o['dent']))
    elif kind == 'metal':
        rustm = g.sat(g.mul(g.add(g.ramp(g.noise(P, 16, 4), .60, .72), g.mul(cav, .8)), o.get('rust', .3) * 1.6))
        bc = g.scale(col, g.add(.78, g.mul(mid, .44)))
        bc = g.mixc(g.mul(edge, .35), bc, (.72, .71, .69))
        bc = g.mixc(la, bc, lc)
        bc = g.mixc(rustm, bc, g.scale((.17, .075, .035), g.add(.6, g.mul(mid, .8))))
        bc = g.mixc(g.sat(g.add(g.mul(cav, .5), g.mul(dust, .5))), bc, (.04, .033, .026))
        r = g.sat(g.add(g.mixf(rustm, g.add(rough - .1, g.mul(mid, .25)), .82), g.mul(dust, .2)))
        r = g.mixf(la, r, .5)
        metal = g.mixf(la, g.sub(1.0, g.mul(rustm, .85)), 0.0)
        h = g.add(h, g.mul(rustm, 4e-5))
    elif kind == 'flat':
        w = o.get('worn', .3)
        bc = g.scale(col, g.add(1.0 - .25 * w, g.mul(mid, .5 * w)))
        bc = g.mixc(la, bc, lc)
        bc = g.mixc(g.mul(g.ramp(big, .45, .75), .45 * w), bc, (.06, .05, .04))
        bc = g.mixc(g.sat(g.add(g.mul(cav, .6), g.mul(dust, .6))), bc, (.05, .042, .034))
        bc = g.mixc(g.mul(edge, .3 * w), bc, g.scale(col, 1.6))
        r = g.sat(g.add(rough - .05, g.mul(mid, .12)))
        if o.get('weave'):
            wv = g.mul(g.sub(g.noise(P, 1400, 1), .5), 9e-5)
            h = g.add(h, wv)
    elif kind == 'wood':
        gr = g.noise(P, 10, 4, stretch=o['grain'])
        gr2 = g.noise(P, 60, 2, stretch=o['grain'])
        bc = g.mixc(g.ramp(gr, .35, .7), g.scale(col, .62), g.scale(col, 1.2))
        bc = g.mixc(g.mul(g.ramp(gr2, .5, .8), .35), bc, g.scale(col, .45))
        grease = g.sat(g.add(g.mul(g.ramp(big, .36, .66), .7), g.add(g.mul(cav, .6), g.mul(dust, .6))))
        bc = g.mixc(grease, bc, (.035, .028, .02))
        r = g.sat(g.sub(g.add(.62, g.mul(mid, .15)), g.mul(grease, .22)))
        h = g.add(h, g.mul(g.sub(gr2, .5), 1.2e-4))
    elif kind == 'oil':
        bc, r = (.012, .010, .007), .05
        h = 0.0
    elif kind == 'tyre':
        rad = g.math('SQRT', g.add(g.mul(Y, Y), g.mul(Z, Z)))
        tread = g.ramp(rad, .3165, .3235)
        ax = g.math('ABSOLUTE', X)
        gro = g.sub(1.0, g.ramp(ax, .003, .0055))
        for c in (.026, .055):
            gro = g.add(gro, g.sub(1.0, g.ramp(g.math('ABSOLUTE', g.sub(ax, c)), .0035, .006)))
        ang = g.math('ARCTAN2', Z, Y)
        sipe = g.mul(g.ramp(g.math('SINE', g.add(g.mul(ang, 150.0), g.mul(ax, 60.0))), .45, .8), g.ramp(ax, .062, .068))
        zig = g.mul(g.ramp(g.math('SINE', g.add(g.mul(ang, 260.0), g.mul(ax, 500.0))), .8, .97), g.sub(1.0, g.ramp(ax, .058, .064)))
        cut = g.sat(g.add(g.add(gro, sipe), g.mul(zig, .5)))
        cut = g.mul(cut, tread)
        h = g.add(h, g.add(g.mul(cut, -.0055), g.mul(la, .0008)))
        bc = g.scale((.034, .034, .036), g.add(.75, g.mul(mid, .5)))
        bc = g.mixc(g.mul(tread, g.sub(1.0, cut)), bc, (.055, .054, .054))
        bc = g.mixc(g.mul(la, .35), bc, (.10, .10, .10))
        bc = g.mixc(g.sat(g.add(g.mul(cut, .55), g.mul(g.ramp(big, .5, .8), .3))), bc, (.085, .07, .052))
        r = g.sat(g.add(.78, g.mul(mid, .14)))
    bump = g.node('ShaderNodeBump')
    bump.inputs['Distance'].default_value = 1.0
    bump.inputs['Strength'].default_value = 1.0
    g.put(bump.inputs['Height'], h)
    if not o.get('plain'):
        g.l.new(bev.outputs[0], bump.inputs['Normal'])
    pb = g.node('ShaderNodeBsdfPrincipled')
    g.put(pb.inputs['Base Color'], bc); g.put(pb.inputs['Roughness'], r); g.put(pb.inputs['Metallic'], metal)
    g.l.new(bump.outputs[0], pb.inputs['Normal'])
    em = g.node('ShaderNodeEmission')
    out = g.node('ShaderNodeOutputMaterial')
    g.l.new(pb.outputs[0], out.inputs[0])
    tgt = g.node('ShaderNodeTexImage')
    tgt.name = 'BAKE'
    MATS[key] = dict(mat=m, g=g, bc=bc, r=r, metal=metal, pb=pb, em=em, out=out, tgt=tgt)
    return m


def set_pass(mset, key, image):
    for (ms, _), d in MATS.items():
        if ms != mset:
            continue
        g = d['g']
        for l in list(d['out'].inputs[0].links):
            g.l.remove(l)
        for l in list(d['em'].inputs[0].links):
            g.l.remove(l)
        if key in ('bc', 'r', 'metal'):
            v = d[key]
            if isinstance(v, (int, float)):
                v = (v, v, v, 1)
            elif isinstance(v, tuple) and len(v) == 3:
                v = v + (1,)
            g.put(d['em'].inputs[0], v)
            g.l.new(d['em'].outputs[0], d['out'].inputs[0])
        else:
            g.l.new(d['pb'].outputs[0], d['out'].inputs[0])
        d['tgt'].image = image
        g.t.nodes.active = d['tgt']


# ============================================================================ objekter og UV
def select_only(obs, active=None):
    bpy.ops.object.select_all(action='DESELECT')
    for o in obs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = active or obs[0]


def to_object(b, sheets):
    bmesh.ops.triangulate(b.bm, faces=b.bm.faces[:], quad_method='BEAUTY', ngon_method='BEAUTY')
    me = bpy.data.meshes.new(PREFIX + b.name)
    b.bm.to_mesh(me)
    b.bm.free()
    for mname in b.mats:
        me.materials.append(bake_mat(b.mset, mname, sheets[b.mset]))
    try:
        me.set_sharp_from_angle(angle=radians(38))
    except Exception as e:  # noqa: BLE001
        log('set_sharp_from_angle failed', e)
    ob = bpy.data.objects.new(PREFIX + b.name, me)
    bpy.context.scene.collection.objects.link(ob)
    uvm = me.uv_layers.new(name='UVMap')
    me.uv_layers.active = uvm
    uvm.active_render = True
    ob['mset'], ob['td'] = b.mset, b.td
    return ob


def unwrap(ob):
    ob.data.uv_layers.active = ob.data.uv_layers['UVMap']
    select_only([ob])
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=radians(60), island_margin=0.0, area_weight=0.0, correct_aspect=True,
                             scale_to_bounds=False)
    bpy.ops.object.mode_set(mode='OBJECT')


def islands_of(ob):
    """Oeyer i meter (UV skalert til flatens areal), rotert liggende."""
    me = ob.data
    bm = bmesh.new()
    bm.from_mesh(me)
    bm.faces.ensure_lookup_table()
    bm.faces.index_update()
    bm.verts.index_update()
    uv = bm.loops.layers.uv['UVMap']
    par = list(range(len(bm.faces)))

    def find(i):
        while par[i] != i:
            par[i] = par[par[i]]
            i = par[i]
        return i
    for e in bm.edges:
        if len(e.link_loops) == 2:
            l1, l2 = e.link_loops
            u1 = {l1.vert.index: l1[uv].uv, l1.link_loop_next.vert.index: l1.link_loop_next[uv].uv}
            u2 = {l2.vert.index: l2[uv].uv, l2.link_loop_next.vert.index: l2.link_loop_next[uv].uv}
            if all((u1[k] - u2[k]).length < 1e-5 for k in u1):
                par[find(l1.face.index)] = find(l2.face.index)
    groups = {}
    for f in bm.faces:
        groups.setdefault(find(f.index), []).append(f)
    out = []
    for faces in groups.values():
        a3 = sum(f.calc_area() for f in faces)
        auv, pts = 0., {}
        for f in faces:
            p = [l[uv].uv.copy() for l in f.loops]
            auv += .5 * abs(sum(p[i].x * p[(i + 1) % len(p)].y - p[(i + 1) % len(p)].x * p[i].y for i in range(len(p))))
            for l, li in zip(f.loops, me.polygons[f.index].loop_indices):
                pts[li] = l[uv].uv.copy()
        s = sqrt(a3 / auv) * ob['td'] if auv > 1e-14 and a3 > 1e-12 else 0.
        xs = [p.x * s for p in pts.values()]
        ys = [p.y * s for p in pts.values()]
        x0, y0, w, hh = min(xs), min(ys), max(xs) - min(xs), max(ys) - min(ys)
        rot = hh > w
        px = {k: ((p.y * s - y0, (x0 + w) - p.x * s) if rot else (p.x * s - x0, p.y * s - y0)) for k, p in pts.items()}
        out.append(dict(ob=ob, px=px, w=hh if rot else w, h=w if rot else hh, area=a3))
    bm.free()
    return out


def shelf(isl, td):
    x = y = PAD_PX
    row = 0
    pos = []
    for i in isl:
        w, h = math.ceil(i['w'] * td) + PAD_PX, math.ceil(i['h'] * td) + PAD_PX
        if w + PAD_PX > ATLAS:
            return None
        if x + w > ATLAS:
            x = PAD_PX
            y += row
            row = 0
        if y + h > ATLAS:
            return None
        pos.append((x, y))
        x += w
        row = max(row, h)
    return pos


def pack(objs, td_max):
    isl = [i for ob in objs for i in islands_of(ob)]
    isl.sort(key=lambda i: -i['h'])
    lo, hi = 20.0, float(td_max)
    if shelf(isl, hi) is not None:
        lo = hi
    else:
        for _ in range(18):
            mid = (lo + hi) / 2
            if shelf(isl, mid) is not None:
                lo = mid
            else:
                hi = mid
    td = lo
    pos = shelf(isl, td)
    assert pos is not None, 'atlas full'
    for i, (x, y) in zip(isl, pos):
        uv = i['ob'].data.uv_layers['UVMap'].data
        for li, (u, v) in i['px'].items():
            uv[li].uv = ((x + u * td) / ATLAS, (y + v * td) / ATLAS)
    return len(isl), td


def uv_stats(ob):
    me = ob.data
    uv = me.uv_layers['UVMap'].data
    a3 = auv = 0.
    for p in me.polygons:
        a3 += p.area
        q = [uv[i].uv for i in p.loop_indices]
        auv += .5 * abs(sum(q[i].x * q[(i + 1) % len(q)].y - q[(i + 1) % len(q)].x * q[i].y for i in range(len(q))))
    return a3, auv * ATLAS * ATLAS


def overlap_fraction(objs, n=1024):
    cnt = np.zeros((n, n), np.uint8)
    for ob in objs:
        me = ob.data
        uv = np.empty(len(me.loops) * 2, np.float32)
        me.uv_layers['UVMap'].data.foreach_get('uv', uv)
        uv = uv.reshape(-1, 2) * n
        for p in me.polygons:
            t = uv[p.loop_start:p.loop_start + 3]
            x0, y0 = np.floor(t.min(0)).astype(int)
            x1, y1 = np.ceil(t.max(0)).astype(int)
            x0, y0, x1, y1 = max(x0, 0), max(y0, 0), min(x1, n - 1), min(y1, n - 1)
            if x1 < x0 or y1 < y0:
                continue
            d = (t[1, 1] - t[2, 1]) * (t[0, 0] - t[2, 0]) + (t[2, 0] - t[1, 0]) * (t[0, 1] - t[2, 1])
            if abs(d) < 1e-9:
                continue
            xs, ys = np.meshgrid(np.arange(x0, x1 + 1) + .5, np.arange(y0, y1 + 1) + .5)
            a = ((t[1, 1] - t[2, 1]) * (xs - t[2, 0]) + (t[2, 0] - t[1, 0]) * (ys - t[2, 1])) / d
            b = ((t[2, 1] - t[0, 1]) * (xs - t[2, 0]) + (t[0, 0] - t[2, 0]) * (ys - t[2, 1])) / d
            inside = (a > 1e-4) & (b > 1e-4) & (1 - a - b > 1e-4)
            cnt[y0:y1 + 1, x0:x1 + 1] += inside.astype(np.uint8)
    return float((cnt > 1).sum()) / max(1, int((cnt > 0).sum())), float((cnt > 0).sum()) / (n * n)


# ============================================================================ baking
def new_img(name, data):
    img = bpy.data.images.new(name, ATLAS, ATLAS, alpha=False, is_data=data)
    if data:
        img.colorspace_settings.name = 'Non-Color'
    return img


def get_px(img):
    a = np.empty(ATLAS * ATLAS * 4, np.float32)
    img.pixels.foreach_get(a)
    return a.reshape(ATLAS, ATLAS, 4)


def save_px(img, a, name):
    img.pixels.foreach_set(np.clip(a, 0, 1).astype(np.float32).ravel())
    img.update()
    img.filepath_raw = os.path.join(OUT, name + '.png')
    img.file_format = 'PNG'
    img.save()


def bake_set(mset, objs):
    sc = bpy.context.scene
    tex = SETS[mset]['tex']
    imgs = {}
    for key, typ, data, spp in (('bc', 'EMIT', False, 8), ('r', 'EMIT', True, 6), ('metal', 'EMIT', True, 4),
                                ('n', 'NORMAL', True, 8), ('ao', 'AO', True, 32)):
        img = imgs[key] = new_img('bake_%s_%s' % (mset, key), data)
        img.generated_color = {'n': (.5, .5, 1, 1), 'ao': (1, 1, 1, 1), 'r': (.6, .6, .6, 1), 'bc': (.1, .1, .1, 1),
                               'metal': (0, 0, 0, 1)}[key]
        set_pass(mset, key, img)
        sc.cycles.samples = spp
        t = time.time()
        for ob in objs:
            if typ == 'AO' and ob.name.endswith('PegOutline'):
                continue
            ob.data.uv_layers.active = ob.data.uv_layers['UVMap']
            ob.data.uv_layers['UVMap'].active_render = True
            select_only([ob])
            if typ == 'NORMAL':
                bpy.ops.object.bake(type='NORMAL', normal_space='TANGENT', use_clear=False, margin=4, margin_type='EXTEND')
            else:
                bpy.ops.object.bake(type=typ, use_clear=False, margin=4, margin_type='EXTEND')
        log('baked', mset, key, '%.1fs' % (time.time() - t))
    bc, r, me, n, ao = (get_px(imgs[k]) for k in ('bc', 'r', 'metal', 'n', 'ao'))
    occ = 1 - ao[..., :1]
    bc[..., :3] *= (1 - .5 * occ)
    r[..., :3] = np.clip(r[..., :3] + .08 * occ, 0, 1)
    save_px(imgs['bc'], bc, tex + '_BC')
    save_px(imgs['r'], r, tex + '_R')
    save_px(imgs['metal'], me, tex + '_M')
    save_px(imgs['n'], n, tex + '_N')
    dx = n.copy()
    dx[..., 1] = 1 - dx[..., 1]
    save_px(new_img('bake_%s_ndx' % mset, True), dx, tex + '_N_DX')
    save_px(imgs['ao'], ao, tex + '_AO')
    stats = dict(bc_mean=[round(float(x), 4) for x in bc[..., :3].reshape(-1, 3).mean(0)],
                 r_mean=round(float(r[..., 0].mean()), 4), metal_mean=round(float(me[..., 0].mean()), 4),
                 n_dev=round(float(np.abs(n[..., :2] - .5).mean()), 5))
    return imgs, stats


def final_material(mset, imgs):
    m = bpy.data.materials.new(SETS[mset]['mat'])
    m.use_nodes = True
    if imgs is None:
        return m
    nt = m.node_tree
    pb = nt.nodes['Principled BSDF']

    def tex(img):
        n = nt.nodes.new('ShaderNodeTexImage')
        n.image = img
        return n
    nt.links.new(tex(imgs['bc']).outputs[0], pb.inputs['Base Color'])
    nt.links.new(tex(imgs['r']).outputs[0], pb.inputs['Roughness'])
    nt.links.new(tex(imgs['metal']).outputs[0], pb.inputs['Metallic'])
    nm = nt.nodes.new('ShaderNodeNormalMap')
    nt.links.new(tex(imgs['n']).outputs[0], nm.inputs['Color'])
    nt.links.new(nm.outputs[0], pb.inputs['Normal'])
    return m


# ============================================================================ eksport og kontroll
def tri_count(ob):
    return sum(len(p.vertices) - 2 for p in ob.data.polygons)


def bounds(ob):
    co = np.array([v.co[:] for v in ob.data.vertices])
    return [[round(float(x), 4) for x in co.min(0)], [round(float(x), 4) for x in co.max(0)]]


def export(ob, name=None):
    keep = ob.matrix_world.copy()
    ob.matrix_world = Matrix.Identity(4)
    bpy.context.view_layer.update()
    select_only([ob])
    path = os.path.join(OUT, (name or ob.name) + '.fbx')
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z',
                             mesh_smooth_type='FACE', use_tspace=True, add_leaf_bones=False, path_mode='AUTO')
    ob.matrix_world = keep
    return path


def readback(path):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=path)
    new = [o for o in bpy.data.objects if o not in before]
    assert len(new) == 1, new
    ob = new[0]
    bpy.context.view_layer.update()
    pts = np.array([(ob.matrix_world @ v.co)[:] for v in ob.data.vertices])
    res = dict(min_m=[round(float(x), 4) for x in pts.min(0)], max_m=[round(float(x), 4) for x in pts.max(0)],
               tris=sum(len(p.vertices) - 2 for p in ob.data.polygons), slots=[s.name for s in ob.material_slots],
               uv_layers=[u.name for u in ob.data.uv_layers])
    me = ob.data
    bpy.data.objects.remove(ob)
    bpy.data.meshes.remove(me)
    return res


def merged(name, parts, mset):
    """Ett mesh av flere ferdige (bakte) mesh med hver sin matrise. UV-ene deles med kildene med vilje."""
    bm = bmesh.new()
    for src, M in parts:
        tmp = src.data.copy()
        tmp.transform(M)
        bm.from_mesh(tmp)
        bpy.data.meshes.remove(tmp)
    me = bpy.data.meshes.new(PREFIX + name)
    bm.to_mesh(me)
    bm.free()
    for mat in parts[0][0].data.materials:
        me.materials.append(mat)
    try:
        me.set_sharp_from_angle(angle=radians(38))
    except Exception:  # noqa: BLE001
        pass
    ob = bpy.data.objects.new(PREFIX + name, me)
    bpy.context.scene.collection.objects.link(ob)
    ob['mset'], ob['td'] = mset, 1.0
    return ob


def make_lod(ob, ratio=.35):
    me = ob.data.copy()
    l1 = bpy.data.objects.new(ob.name + '_LOD1', me)
    me.name = ob.name + '_LOD1'
    bpy.context.scene.collection.objects.link(l1)
    select_only([l1])
    m = l1.modifiers.new('DEC', 'DECIMATE')
    m.decimate_type = 'COLLAPSE'
    m.ratio = ratio
    m.use_collapse_triangulate = True
    bpy.ops.object.modifier_apply(modifier=m.name)
    return l1


# ============================================================================ plassering (stasjonens koordinater)
FLB = 6.158
BAY_X0, BAY_Z0 = 7973.2, 2078.22
WALL_X = 7973.212          # plateflata paa vestveggen (som Toms hullplate i dag)
PEG_Y = 1.05               # platas underkant over verkstedgulvet
# mesh, (X, hoeyde over verkstedgulvet, Z), yaw_ue. Barn: (mesh, lokal forskyvning i Blender-meter, lokal rotasjon).
PLACE = [
    D(mesh='PegBelts', at=(WALL_X, PEG_Y, 2079.48), yaw=-90, note='soerligste hullplate (naermest trappa)'),
    D(mesh='PegDress', at=(WALL_X, PEG_Y, 2080.70), yaw=-90, note='midtre hullplate',
      kids=[D(mesh='PegToolsSet', off=(0, 0, 0))]),
    D(mesh='RagsBin', at=(7973.45, 0, 2082.75), yaw=-90, note='mellom benken og verktoeykista',
      kids=[D(mesh='RagsBinLid', off=G_.BIN_HINGE, rot_x=0, preview_rot_x=-55)]),
    D(mesh='JackStand', at=(7973.45, 0, 2085.62), yaw=-90, kids=[D(mesh='JackStandPost', off=(0, 0, G_.STAND_SLEEVE_TOP))]),
    D(mesh='JackStand', at=(7973.47, 0, 2085.93), yaw=-70,
      kids=[D(mesh='JackStandPost', off=(0, 0, G_.STAND_SLEEVE_TOP), preview_lift=.072)]),
    D(mesh='TyreRack', at=(7974.75, 0, 2087.44), yaw=180, note='erstatter de tre dekkstablene',
      kids=[D(mesh='TyreRackLoad', off=(0, 0, 0))]),
    D(mesh='Balancer', at=(7976.00, 0, 2087.38), yaw=180),
    D(mesh='OilCaddy', at=(7980.50, 0, 2087.36), yaw=180,
      kids=[D(mesh='OilCaddyFunnel', off=(0, 0, G_.CADDY_TOP))]),
    D(mesh='DrumA', at=(7981.15, 0, 2087.42), yaw=180,
      kids=[D(mesh='DrumPump', off=(G_.BUNG[0], G_.BUNG[1], .860),
              kids=[D(mesh='DrumPumpCrank', off=(.04, 0, .262), preview_rot_x=35)])]),
    D(mesh='DrumB', at=(7981.80, 0, 2087.42), yaw=205, kids=[D(mesh='ShopRag', off=(.03, -.02, .861), rot_z=20)]),
    D(mesh='DrainPan', at=(7981.15, 0, 2086.86), yaw=180, note='under tuten paa fatpumpa'),
    D(mesh='Creeper', at=(7979.30, 0, 2083.10), yaw=90, note='samme sted som dagens liggebrett'),
]


def bay_matrix(at, yaw):
    """Stasjonens (X, hoeyde, Z) og yaw_ue -> Blender-matrise i et speilet rom som ser ut som i Unreal."""
    X, Yh, Z = at
    return Matrix.Translation((X - BAY_X0, -(Z - BAY_Z0), Yh)) @ Matrix.Rotation(radians(-yaw), 4, 'Z')


def kid_matrix(k, preview=True):
    M = Matrix.Translation(k.get('off', (0, 0, 0)))
    rx = k.get('preview_rot_x', k.get('rot_x', 0)) if preview else k.get('rot_x', 0)
    lift = k.get('preview_lift', 0) if preview else 0
    return M @ Matrix.Translation((0, 0, lift)) @ Matrix.Rotation(radians(k.get('rot_z', 0)), 4, 'Z') @ Matrix.Rotation(radians(rx), 4, 'X')


# ============================================================================ forhaandsvisning
def flat_mat(name, col, rough=.8):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    pb = m.node_tree.nodes['Principled BSDF']
    pb.inputs['Base Color'].default_value = col + (1,)
    pb.inputs['Roughness'].default_value = rough
    return m


def plane(name, corners, mat):
    me = bpy.data.meshes.new(name)
    me.from_pydata([Vector(c) for c in corners], [], [(0, 1, 2, 3)])
    me.materials.append(mat)
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def preview(objs):
    sc = bpy.context.scene
    for o in objs.values():
        o.hide_render = True
    W, L, H = 9.2, 9.56, 4.14
    wall = flat_mat('PV_wall', (.36, .35, .31), .85)
    floor = flat_mat('PV_floor', (.20, .195, .185), .7)
    plane('PV_floor', [(0, 0, 0), (W, 0, 0), (W, -L, 0), (0, -L, 0)], floor)
    plane('PV_west', [(0, 0, 0), (0, -L, 0), (0, -L, H), (0, 0, H)], wall)
    plane('PV_north', [(0, -L, 0), (W, -L, 0), (W, -L, H), (0, -L, H)], wall)
    plane('PV_east', [(W, -L, 0), (W, 0, 0), (W, 0, H), (W, -L, H)], wall)
    plane('PV_south', [(W, 0, 0), (0, 0, 0), (0, 0, H), (W, 0, H)], wall)
    plane('PV_ceil', [(0, 0, H), (0, -L, H), (W, -L, H), (W, 0, H)], wall)
    board = flat_mat('PV_board', (.20, .11, .05), .8)
    for zc in (2079.48, 2080.70, 2081.92):      # stedfortredere for SM_EW_Pegboard (ikke en del av leveransen)
        y = -(zc - BAY_Z0)
        plane('PV_board', [(.012, y + .607, PEG_Y), (.012, y - .607, PEG_Y), (.012, y - .607, PEG_Y + 1.22), (.012, y + .607, PEG_Y + 1.22)], board)

    def inst(mesh, M):
        src = objs[mesh]
        o = bpy.data.objects.new('PV_' + mesh, src.data)
        o.matrix_world = M
        bpy.context.scene.collection.objects.link(o)

    def walk(p, M):
        inst(p['mesh'], M)
        for k in p.get('kids', ()):
            walk(k, M @ kid_matrix(k))
    for p in PLACE:
        walk(p, bay_matrix(p['at'], p['yaw']))
    # et dekk og et verktoey for seg selv (naerbilde)
    for (x, z) in ((4.2, 1.68), (6.4, 7.38)):
        ld = bpy.data.lights.new('PV_tube', 'AREA')
        ld.shape = 'RECTANGLE'
        ld.size, ld.size_y = 1.2, .25
        ld.energy = 300
        ld.color = (1.0, .93, .80)
        lo = bpy.data.objects.new('PV_tube', ld)
        lo.location = (x, -z, 3.3)
        bpy.context.scene.collection.objects.link(lo)
    fill = bpy.data.lights.new('PV_fill', 'POINT')
    fill.energy = 60
    fill.shadow_soft_size = .4
    fo = bpy.data.objects.new('PV_fill', fill)
    fo.location = (2.2, -4.5, 2.2)
    bpy.context.scene.collection.objects.link(fo)
    if sc.world is None:
        sc.world = bpy.data.worlds.new('World')
    sc.world.use_nodes = True
    bg = sc.world.node_tree.nodes.get('Background')
    if bg:
        bg.inputs[0].default_value = (.03, .03, .035, 1)
        bg.inputs[1].default_value = 1.0
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = 40
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 4
    sc.render.resolution_x, sc.render.resolution_y = 960, 540
    sc.render.image_settings.file_format = 'PNG'
    try:
        sc.view_settings.view_transform = 'Filmic'
    except Exception:  # noqa: BLE001
        pass
    sc.view_settings.exposure = 0.0
    cd = bpy.data.cameras.new('PV_cam')
    cam = bpy.data.objects.new('PV_cam', cd)
    bpy.context.scene.collection.objects.link(cam)
    sc.camera = cam

    def bz(Z):
        return -(Z - BAY_Z0)
    views = [   # navn, kamera, maal, brennvidde
        ('01_vegg_4m', (4.0, bz(2080.2), 1.6), (0, bz(2080.2), 1.65), 24),
        ('02_vegg_1m5', (1.5, bz(2080.2), 1.6), (0, bz(2080.2), 1.70), 22),
        ('03_verktoey_naer', (.75, bz(2080.70), 1.65), (0, bz(2080.70), 1.75), 26),
        ('04_remmer_naer', (.75, bz(2079.48), 1.65), (0, bz(2079.48), 1.75), 26),
        ('05_oljehjoerne_4m', (6.3, bz(2083.9), 1.6), (8.0, bz(2087.3), .55), 28),
        ('06_oljehjoerne_1m5', (7.6, bz(2085.6), 1.6), (8.0, bz(2087.2), .50), 24),
        ('07_dekkstativ_4m', (2.3, bz(2083.5), 1.6), (2.0, bz(2087.4), .85), 26),
        ('08_dekkstativ_1m5', (2.0, bz(2085.9), 1.6), (2.0, bz(2087.4), .85), 20),
        ('09_filleboks_naer', (1.35, bz(2083.3), 1.6), (.25, bz(2082.75), .30), 30),
        ('10_bukker_naer', (1.6, bz(2085.2), 1.6), (.26, bz(2085.78), .15), 36),
        ('11_liggebrett_naer', (5.2, bz(2082.2), 1.6), (6.1, bz(2083.1), .05), 30),
        ('12_fatpumpe_naer', (7.55, bz(2086.4), 1.6), (7.95, bz(2087.25), 1.0), 34),
        ('13_balanserer_naer', (3.3, bz(2086.2), 1.6), (2.8, bz(2087.38), .55), 30),
    ]
    for name, loc, tgt, lens in views:
        cam.location = loc
        d = Vector(tgt) - Vector(loc)
        cam.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
        cd.lens = lens
        cd.clip_start = .05
        sc.render.filepath = os.path.join(PRE, name + '.png')
        t = time.time()
        bpy.ops.render.render(write_still=True)
        log('render', name, '%.1fs' % (time.time() - t))


# ============================================================================ hoveddel
def main():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.use_denoising = False
    sc.render.bake.use_selected_to_active = False
    lab = json.load(open(os.path.join(OUT, 'labels', 'label_regions.json')))
    G_.REG.update(lab['regions'])
    sheets = {}
    for ms, s in SETS.items():
        img = bpy.data.images.load(os.path.join(OUT, 'labels', s['sheet']))
        img.alpha_mode = 'STRAIGHT'
        sheets[ms] = img

    builders = [G_.build_drum('DrumA', 'drumA'), G_.build_drum('DrumB', 'drumB'), G_.build_pump(), G_.build_crank(),
                G_.build_pan(), G_.build_caddy(), G_.build_caddy_funnel(), G_.build_bin(), G_.build_bin_lid(), G_.build_rag(),
                G_.build_rack(), G_.build_tyre(), G_.build_balancer(), G_.build_creeper(), G_.build_stand(), G_.build_stand_post(),
                *G_.build_peg_dress(), G_.build_peg_belts()]
    builders += [G_.build_tool(name, fn, kw) for name, fn, kw, _, _ in G_.TOOLS]
    objs = {}
    for b in builders:
        ob = to_object(b, sheets)
        objs[ob.name[len(PREFIX):]] = ob
    log('built', len(objs), 'objects')
    report = D(atlas=ATLAS, sets={}, meshes={})
    for i, ob in enumerate(objs.values()):      # fra hverandre under baking (AO og kantmaske)
        ob.location = (i * 2.5, 30, 0)
    bpy.context.view_layer.update()
    for ob in objs.values():
        unwrap(ob)
    log('unwrapped')
    for ms, s in SETS.items():
        mine = [o for o in objs.values() if o['mset'] == ms]
        n_isl, td = pack(mine, s['td_max'])
        ov, cover = overlap_fraction(mine)
        area = sum(uv_stats(o)[0] for o in mine)
        report['sets'][ms] = D(material=s['mat'], textures=s['tex'], islands=n_isl, px_per_m=round(td, 1),
                               uv_overlap_fraction=round(ov, 5), atlas_coverage=round(cover, 3), surface_m2=round(area, 3),
                               meshes=[o.name for o in mine])
        log('set', ms, report['sets'][ms])
        if ov >= .003:
            PROBLEMS.append('UV-overlapp %s %.4f' % (ms, ov))
    finals = {}
    for ms in SETS:
        mine = [o for o in objs.values() if o['mset'] == ms]
        if GEO_ONLY:
            finals[ms] = None
            continue
        imgs, stats = bake_set(ms, mine)
        report['sets'][ms]['bake'] = stats
        finals[ms] = final_material(ms, imgs)
    if not GEO_ONLY:
        for ob in objs.values():
            ob.data.materials.clear()
            ob.data.materials.append(finals[ob['mset']])
            ob.data.uv_layers.remove(ob.data.uv_layers['lab'])
            for p in ob.data.polygons:
                p.material_index = 0
    # sammensatte mesh (deler UV med kildene)
    I4 = Matrix.Identity(4)
    objs['PegDress'] = merged('PegDress', [(objs['PegHooks'], I4), (objs['PegOutline'], I4)], 'wall')
    for nm in ('PegHooks', 'PegOutline'):
        objs[nm].hide_render = True
        del objs[nm]
    load = []
    for tier, x, roll, tilt in G_.RACK_LOAD:
        z = G_.RACK_TIERS[tier] + G_.RACK_REST
        load.append((objs['Tyre'], T(x, 0, z) @ RY(tilt) @ RX(roll)))
    objs['TyreRackLoad'] = merged('TyreRackLoad', load, 'tyre')
    objs['PegToolsSet'] = merged('PegToolsSet', [(objs[name], T(x, 0, z)) for name, _, _, (x, z), _ in G_.TOOLS], 'wall')
    for k_, name in enumerate(('TyreRackLoad', 'PegToolsSet', 'PegDress')):
        objs[name].location = (k_ * 2.5, 38, 0)
    bpy.context.view_layer.update()
    # LOD, eksport, tilbakelesing
    for name, ob in objs.items():
        tris = tri_count(ob)
        bb = bounds(ob)
        rec = D(mesh=ob.name, set=ob['mset'], material=SETS[ob['mset']]['mat'], tris=tris, bounds_local_m=bb,
                size_m=[round(bb[1][k] - bb[0][k], 4) for k in range(3)])
        if ob['mset'] in report['sets'] and name not in ('TyreRackLoad', 'PegToolsSet', 'PegDress'):
            a3, apx = uv_stats(ob)
            rec['px_per_m'] = round(sqrt(apx / a3), 1) if a3 > 0 else 0
        if tris > 12000:
            PROBLEMS.append('%s har %d trekanter (over 12 000)' % (name, tris))
        path = export(ob)
        rb = readback(path)
        rec['file'] = os.path.basename(path)
        ok = rb['tris'] == tris and all(abs(rb['min_m'][k] - bb[0][k]) < .002 and abs(rb['max_m'][k] - bb[1][k]) < .002 for k in range(3))
        ok = ok and len(rb['slots']) == (1 if not GEO_ONLY else len(rb['slots'])) and b'.001' not in open(path, 'rb').read()
        rec['readback_ok'] = bool(ok)
        if not ok:
            PROBLEMS.append('tilbakelesing %s: %s' % (name, rb))
        if tris >= 1500:
            l1 = make_lod(ob)
            l1.location = ob.location
            lp = export(l1, ob.name + '_LOD1')
            rec['lod1_file'] = os.path.basename(lp)
            rec['lod_triangles'] = [tris, tri_count(l1)]
            l1.hide_render = True
        else:
            rec['lod_triangles'] = [tris]
        report['meshes'][name] = rec
        log(name, 'tris', rec['lod_triangles'], 'size', rec['size_m'])
    report['tris_total_lod0'] = sum(m['tris'] for m in report['meshes'].values())
    report['problems'] = PROBLEMS
    report['geo_only'] = GEO_ONLY
    json.dump(report, open(os.path.join(OUT, 'bay_kit_report.json'), 'w'), indent=1)
    if GEO_ONLY:        # vis prosedyrematerialene direkte
        for ms in SETS:
            set_pass(ms, 'n', None)
    if not NO_PREVIEW:
        try:
            preview(objs)
        except Exception as e:  # noqa: BLE001
            import traceback
            traceback.print_exc()
            PROBLEMS.append('forhaandsvisning: %r' % e)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'bay_kit.blend'))
    log('DONE tris', report['tris_total_lod0'], 'PROBLEMS', PROBLEMS)


try:
    main()
except Exception:  # noqa: BLE001
    import traceback
    traceback.print_exc()
    print('@@FAILED@@', flush=True)
    sys.exit(1)
