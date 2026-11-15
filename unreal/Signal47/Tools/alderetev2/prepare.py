"""Alderete Farm V2: Toms Tripo-skall (15. november) tilpasset planen, med egne etasjedekker, vegger, trapper, karmer og dørblad.

Kjøres uten rendering:  blender -b -t 4 --python prepare.py
Miljø: S47_ALDERETE_SOURCE (mappa med S47_Alderete_Farm.fbx og .fbm), S47_ALDERETE_OUT (privat utmappe).
Skriver <ut>/Alderete_V2.blend (redigerbar), <ut>/Export/SM_Alderete_*.fbx (med UCX_), <ut>/textures/ og
<ut>/alderete-contract.json (mål lest tilbake fra den eksporterte FBX-en). Ingenting herfra skal i Git.

Ramme: plan (x, y, h) i meter (plan.py) blir mesh (x - 6, y - 4.5, h), så pivot er midt i huset på ferdig gulv i plan 01.
FBX-oppskriften er gårdsbyggenes (axis_forward -Y, up Z), og Unreal-importen gir UE (100x, -100y, 100z).
"""
import json
import math
import os
import re
import shutil
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import plan as P  # noqa: E402

SOURCE = Path(os.environ.get('S47_ALDERETE_SOURCE', str(Path.home() / 'Desktop/SIGNAL 47/3D MODELLER/Tripo-eksport-2026-11-15/Bygg/S47_Alderete_Farm')))
OUT = Path(os.environ.get('S47_ALDERETE_OUT', str(Path.home() / 'Assets/tripo-20261115-unreal/alderete')))
FBX = SOURCE / 'S47_Alderete_Farm.fbx'
BC = SOURCE / 'S47_Alderete_Farm.fbm' / 'S47_Alderete_Farm_basecolor.jpg'
EXPORT = OUT / 'Export'
TEX = OUT / 'textures'

# Tripo-skallets egne mål (normalisert modell, z opp etter import), målt 15. november og kontrollert på nytt ved hver kjøring.
TRIPO = dict(west=-.415, east=.368, front=-.28, back=.47, deck=.04, eave=.52, ridge=.656, veranda=-.479)
TOL = .02

MATS = {  # navn: (lineær farge, ruhet, metallisk)
    'M_Alderete_Plaster': ((.60, .56, .48), .9, 0), 'M_Alderete_Stucco': ((.55, .47, .37), .92, 0),
    'M_Alderete_Plank': ((.26, .17, .10), .8, 0), 'M_Alderete_Wood': ((.30, .21, .13), .85, 0),
    'M_Alderete_Paint': ((.20, .36, .33), .75, 0), 'M_Alderete_DoorPaint': ((.24, .40, .37), .72, 0),
    'M_Alderete_DoorPanel': ((.18, .30, .28), .8, 0), 'M_Alderete_Steel': ((.10, .10, .10), .45, .8),
    'M_Alderete_Concrete': ((.42, .40, .37), .9, 0), 'M_Alderete_Gravel': ((.34, .28, .22), .97, 0),
}


def m(px, py, h):
    return Vector((px - 6.0, py - 4.5, h))


# ---------- et lite geometrisett: bokser og prismer med verdensskala-UV per materiale ----------
class Kit:
    def __init__(self):
        self.parts = []  # (materiale, [hjørner i mesh-ramme], [flater])
        self.ucx = []    # [hjørner] konvekse skrog

    def poly(self, mat, verts, faces):
        self.parts.append((mat, verts, faces))

    def box(self, mat, x0, x1, y0, y1, h0, h1, ucx=False):
        if x1 - x0 < 1e-4 or y1 - y0 < 1e-4 or h1 - h0 < 1e-4:
            return
        v = [m(x, y, h) for h in (h0, h1) for y in (y0, y1) for x in (x0, x1)]
        f = [(0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4), (2, 6, 7, 3), (0, 4, 6, 2), (1, 3, 7, 5)]
        self.poly(mat, v, f)
        if ucx:
            self.ucx.append(v)

    def prism_x(self, mat, x0, x1, yh, ucx=False):
        """Et prisme fra et konvekst polygon i (y, h)-planet (mot klokka sett fra +x), trukket ut fra x0 til x1.
        mat None: bare kollisjon (UCX), ingen synlig flate."""
        n = len(yh)
        v = [m(x0, y, h) for y, h in yh] + [m(x1, y, h) for y, h in yh]
        f = [tuple(reversed(range(n))), tuple(range(n, 2 * n))] + [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)]
        if mat:
            self.poly(mat, v, f)
        if ucx or not mat:
            self.ucx.append(v)

    def build(self, name, collection, uvscale=1.0):
        me = bpy.data.meshes.new(name)
        bm = bmesh.new()
        uv = bm.loops.layers.uv.new('UVMap')
        order = []
        for mat, verts, faces in self.parts:
            if mat not in order:
                order.append(mat)
            vs = [bm.verts.new(p) for p in verts]
            for f in faces:
                try:
                    face = bm.faces.new([vs[i] for i in f])
                except ValueError:
                    continue
                face.material_index = order.index(mat)
        bm.normal_update()
        for face in bm.faces:
            n = face.normal
            a = max(range(3), key=lambda k: abs(n[k]))
            u, w = [k for k in range(3) if k != a]
            for loop in face.loops:
                co = loop.vert.co
                loop[uv].uv = (co[u] * uvscale, co[w] * uvscale)
        bm.to_mesh(me)
        bm.free()
        for mat in order:
            me.materials.append(material(mat))
        ob = bpy.data.objects.new(name, me)
        collection.objects.link(ob)
        ucx = []
        for i, verts in enumerate(self.ucx):
            cm = bpy.data.meshes.new(f'UCX_{name}_{i + 1:02d}')
            cb = bmesh.new()
            for p in verts:
                cb.verts.new(p)
            bmesh.ops.convex_hull(cb, input=list(cb.verts))
            cb.to_mesh(cm)
            cb.free()
            co = bpy.data.objects.new(f'UCX_{name}_{i + 1:02d}', cm)
            collection.objects.link(co)
            co.display_type = 'WIRE'
            co.hide_render = True
            ucx.append(co)
        return ob, ucx


def material(name):
    if name in bpy.data.materials:
        return bpy.data.materials[name]
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get('Principled BSDF')
    if name == 'M_Alderete_Tripo':
        img = bpy.data.images.load(str(TEX / 'T_Alderete_Tripo_BC.jpg'), check_existing=True)
        node = mat.node_tree.nodes.new('ShaderNodeTexImage')
        node.image = img
        mat.node_tree.links.new(node.outputs['Color'], bsdf.inputs['Base Color'])
        bsdf.inputs['Roughness'].default_value = .88
    else:
        col, rough, metal = MATS[name]
        bsdf.inputs['Base Color'].default_value = (*col, 1)
        bsdf.inputs['Roughness'].default_value = rough
        bsdf.inputs['Metallic'].default_value = metal
    return mat


# ---------- Tripo-skallet ----------
def measure_tripo(ob):
    """Les skallets vegger, gesims og møne på nytt og sammenlign med TRIPO."""
    import collections
    R = ob.matrix_world.to_3x3()
    faces = [(ob.matrix_world @ p.center, (R @ p.normal).normalized(), p.area) for p in ob.data.polygons]

    def plane(axis, side, zlo=.05, zhi=.45):
        h = collections.Counter()
        for c, n, a in faces:
            if zlo < c.z < zhi and abs(n[axis]) > .8 and (c[axis] > 0) == (side > 0):
                h[round(c[axis] / .005) * .005] += a
        return max(h.items(), key=lambda kv: kv[1])[0]

    down = collections.Counter()
    for c, n, a in faces:
        if n.z < -.8 and c.z > .4:
            down[round(c.z / .005) * .005] += a
    deck = [c for c, n, a in faces if n.z > .8 and c.z < .06]
    got = dict(west=plane(0, -1), east=plane(0, 1), front=plane(1, -1), back=plane(1, 1),
               deck=round(sum(c.z for c in deck) / len(deck) / .005) * .005, eave=max(down.items(), key=lambda kv: kv[1])[0],
               ridge=max(c.z for c, n, a in faces), veranda=min(c.y for c in deck))
    bad = {k: (round(got[k], 3), TRIPO[k]) for k in TRIPO if abs(got[k] - TRIPO[k]) > TOL}
    assert not bad, ('Tripo-skallet har andre mål enn sist', bad)
    return {k: round(v, 4) for k, v in got.items()}


def tripo_to_plan(t):
    sx = P.W / (TRIPO['east'] - TRIPO['west'])
    px = (t.x - TRIPO['west']) * sx
    if t.y >= TRIPO['front']:
        py = (t.y - TRIPO['front']) * P.D / (TRIPO['back'] - TRIPO['front'])
    else:
        py = (t.y - TRIPO['front']) * (-P.VERANDA[2]) / (TRIPO['front'] - TRIPO['veranda'])
    body = P.EAVE / (TRIPO['eave'] - TRIPO['deck'])
    if t.z >= TRIPO['eave']:
        h = P.EAVE + (t.z - TRIPO['eave']) * (P.RIDGE - P.EAVE) / (TRIPO['ridge'] - TRIPO['eave'])
    else:
        h = (t.z - TRIPO['deck']) * body
    return px, py, h


def openings_on_shell():
    """Hullene som skal gjennom skallet: (akse for veggnormalen, plan, fra, til, h0, h1)."""
    out = []
    for d in P.DOORS:
        if not d['outer']:
            continue
        h0 = 0.0 if d['storey'] == 1 else P.FLOOR2
        if d['along'] == 'x':
            out.append(('y', 0.0 if d['at'] < 4.5 else P.D, d['a'], d['b'], h0, h0 + P.DOOR_H))
        else:
            out.append(('x', 0.0 if d['at'] < 6 else P.W, d['a'], d['b'], h0, h0 + P.DOOR_H))
    return out


def shell(collection):
    bpy.ops.import_scene.fbx(filepath=str(FBX))
    ob = [o for o in bpy.context.selected_objects if o.type == 'MESH'][0]
    measured = measure_tripo(ob)
    me = ob.data
    me.transform(ob.matrix_world)
    ob.matrix_world.identity()
    for v in me.vertices:
        px, py, h = tripo_to_plan(v.co)
        # Veggene rettes ut mot planens yttervegger (5 mm utenpå), så skallet ligger tett på egne vegger og åpningene.
        if -.6 < h < 5.40:
            if py > -.30:
                if abs(px) < .35:
                    px = -.005
                elif abs(px - P.W) < .35:
                    px = P.W + .005
            if -.4 < px < P.W + .4:
                if abs(py) < .35:
                    py = -.005
                elif abs(py - P.D) < .35:
                    py = P.D + .005
        # Ingenting av skallet inne i huset: det som ligger innenfor ytterveggene under himlingen, skyves ut til nærmeste vegg.
        if -.6 < h < P.CEIL2 + .15 and -.005 < px < P.W + .005 and -.005 < py < P.D + .005:
            side = min((px + .005, 'w'), (P.W + .005 - px, 'e'), (py + .005, 's'), (P.D + .005 - py, 'n'))[1]
            px = -.005 if side == 'w' else P.W + .005 if side == 'e' else px
            py = -.005 if side == 's' else P.D + .005 if side == 'n' else py
        v.co = m(px, py, h)
    bm = bmesh.new()
    bm.from_mesh(me)
    # Skallets egen trapp og alt annet utenfor østveggen under takfoten: erstattes av T2.
    # (Verandaen slutter ved x 12,07; Tripo-trappas vange ligger fra 12,01 og opp, så grensen går like utenfor veggen.)
    gone = [f for f in bm.faces if f.calc_center_median().x + 6 > P.W + .05 and f.calc_center_median().z < 5.0]
    bmesh.ops.delete(bm, geom=gone, context='FACES')
    # Dørhullene: skjær veggflaten langs åpningens kanter, og fjern flatene inni.
    for axis, at, a, b, h0, h1 in openings_on_shell():
        k = 0 if axis == 'x' else 1
        u = 1 - k
        mid = at - (6.0 if k == 0 else 4.5)
        off = 6.0 if u == 0 else 4.5
        cuts = []
        for along in (a, b):
            c = Vector((0, 0, 0)); c[u] = along - off
            n = Vector((0, 0, 0)); n[u] = 1
            cuts.append((c, n))
        for hh in (h0, h1):
            cuts.append((Vector((0, 0, hh)), Vector((0, 0, 1))))
        for c, n in cuts:
            near = [f for f in bm.faces if abs(f.calc_center_median()[k] - mid) < .06]
            geom = list({e for f in near for e in f.edges}) + near + list({v for f in near for v in f.verts})
            bmesh.ops.bisect_plane(bm, geom=geom, plane_co=c, plane_no=n)
        hole = []
        for f in bm.faces:
            c = f.calc_center_median()
            if abs(c[k] - mid) < .06 and a - off < c[u] < b - off and h0 < c.z < h1:
                hole.append(f)
        bmesh.ops.delete(bm, geom=hole, context='FACES')
    # Tette og falske dører og vinduskarmer i skallet som står i eller tett inntil en planåpning: egne småøyer på veggflaten.
    bm.faces.ensure_lookup_table()
    seen, drop = set(), []
    for f in bm.faces:
        if f.index in seen:
            continue
        stack, comp = [f], []
        seen.add(f.index)
        while stack:
            g = stack.pop()
            comp.append(g)
            for e in g.edges:
                for h in e.link_faces:
                    if h.index not in seen:
                        seen.add(h.index)
                        stack.append(h)
        if len(comp) > 150:
            continue
        vs = [v.co for g in comp for v in g.verts]
        lo = Vector([min(v[i] for v in vs) for i in range(3)])
        hi = Vector([max(v[i] for v in vs) for i in range(3)])
        for axis, at, a, b, h0, h1 in openings_on_shell():
            k = 0 if axis == 'x' else 1
            u = 1 - k
            mid = at - (6.0 if k == 0 else 4.5)
            off = 6.0 if u == 0 else 4.5
            if hi[k] - lo[k] < .1 and abs((lo[k] + hi[k]) / 2 - mid) < .1 and lo[u] < b - off + .35 and hi[u] > a - off - .35 and lo.z < h1 + .1 and hi.z > h0 - .1:
                drop += comp
                break
    bmesh.ops.delete(bm, geom=drop, context='FACES')
    # Utrettingen over legger hjørner fra flater på tvers av veggen i samme plan og samme punkt: ~1050 trekanter uten areal, som
    # Unreal fjerner ved bygging (6402 av 7454) og som ga «nearly zero normals». Løs dem opp her, så eksporten er det Unreal beholder.
    bmesh.ops.dissolve_degenerate(bm, dist=1e-4, edges=list(bm.edges))
    bm.to_mesh(me)
    bm.free()
    me.materials.clear()
    me.materials.append(material('M_Alderete_Tripo'))
    ob.name = me.name = 'SM_Alderete_Shell'
    for c in ob.users_collection:
        c.objects.unlink(ob)
    collection.objects.link(ob)
    return ob, measured


# ---------- egne deler ----------
def structure():
    k = Kit()
    for w in P.walls():
        s = w['storey']
        outer = w['thick'] >= P.OUTER - 1e-6
        h0 = 0.0 if s == 1 else P.FLOOR2
        h1 = (P.FLOOR2 if outer else P.FLOOR2 - P.SLAB2) if s == 1 else (P.CEIL2 + .15 if outer else P.CEIL2)
        mat = 'M_Alderete_Plaster'
        t = w['thick'] / 2
        along = w['along']

        def put(a, b, lo, hi):
            if along == 'x':
                k.box(mat, a, b, w['at'] - t, w['at'] + t, lo, hi, ucx=True)
            else:
                k.box(mat, w['at'] - t, w['at'] + t, a, b, lo, hi, ucx=True)
        at = w['lo']
        for a, b, top in sorted(w['openings']):
            put(at, a, h0, h1)
            put(a, b, h0 + top, h1)  # overliggeren: fri høyde DOOR_H over gulvet i etasjen
            at = b
        put(at, w['hi'], h0, h1)
    # Dekker. Plan 01 på grunnen, plan 02 med utsparingen for T1, himlingen under taket.
    k.box('M_Alderete_Plank', 0, P.W, 0, P.D, -.30, 0, ucx=True)
    v = P.T1_VOID
    for x0, x1, y0, y1 in ((P.OUTER, v[1], P.OUTER, v[2]), (P.OUTER, v[1], v[3], P.D - P.OUTER), (v[1], P.W - P.OUTER, P.OUTER, P.D - P.OUTER)):
        k.box('M_Alderete_Plank', x0, x1, y0, y1, P.FLOOR2 - P.SLAB2, P.FLOOR2, ucx=True)
    k.box('M_Alderete_Plaster', P.OUTER, P.W - P.OUTER, P.OUTER, P.D - P.OUTER, P.CEIL2, P.CEIL2 + .15)
    # Veranda: dekket under Tripo-dekket (gangflate h 0) og et trinn ned mot tunet.
    x0, x1, y0, y1 = P.VERANDA
    k.box('M_Alderete_Concrete', x0, x1, y0, y1, -.45, -.01, ucx=True)
    k.box('M_Alderete_Concrete', 4.6, 7.4, y0 - .32, y0, -.45, -.18, ucx=True)
    return k


def stairs():
    k = Kit()
    wood, conc = 'M_Alderete_Wood', 'M_Alderete_Concrete'
    # T1: massiv innvendig trapp mellom yttervegg og trappevegg. Inntrinn som blokker, gangflaten som rampe i UCX.
    x0, x1, y0, y1 = P.T1['run']
    for a, b, h in P.treads(P.T1):
        k.box(wood, x0, x1, a, b + .025, h - .04, h)                 # inntrinn med nese
        k.box('M_Alderete_Plaster', x0, x1, a - .002, a + .02, h - P.RISER, h - .04)  # opptrinn
        k.box('M_Alderete_Plaster', x0, x1, a + .02, b, max(0, h - P.RISER - .25), h - .04)
    k.prism_x(None, x0, x1, [(y0, 0), (y1, 0), (y1, P.FLOOR2), (y0, 0.0001)])  # gangflaten som rampe, bare UCX
    # Rekkverket langs utsparingen oppe, 1,05 m over gulvet.
    top = P.FLOOR2 + 1.05
    k.box(wood, 1.95, 2.05, 5.80, 6.90, top - .06, top)
    for y in (5.86, 6.38, 6.85):
        k.box(wood, 1.96, 2.04, y - .04, y + .04, P.FLOOR2, top)
    k.box(wood, 1.97, 2.03, 5.80, 6.90, P.FLOOR2 + .45, P.FLOOR2 + .5)
    # T2: utvendig tretrapp med to vanger, åpne inntrinn, nytt øvre repos og nedre repos i betong.
    x0, x1, y0, y1 = P.T2['run']
    slope = P.RISERS * P.RISER / (y1 - y0)
    for a, b, h in P.treads(P.T2):
        k.box(wood, x0 + .06, x1 - .06, a, b + .025, h - .045, h)
    for sx0, sx1 in ((x0, x0 + .06), (x1 - .06, x1)):
        k.prism_x(wood, sx0, sx1, [(y0 - .05, -.05), (y1, P.FLOOR2 - .30), (y1, P.FLOOR2 - .02), (y0, P.RISER - .02), (y0 - .05, .12)])
    k.prism_x(None, x0, x1, [(y0, 0), (y1, 0), (y1, P.FLOOR2), (y0, 0.0001)])  # gangflaten som rampe, bare UCX
    ux0, ux1, uy0, uy1 = P.T2['upper']
    k.box(wood, ux0, ux1, uy0, uy1, P.FLOOR2 - .06, P.FLOOR2, ucx=True)          # gulvbord
    for yy in (uy0 + .05, (uy0 + uy1) / 2, uy1 - .05):
        k.box(wood, ux0, ux1, yy - .05, yy + .05, P.FLOOR2 - .26, P.FLOOR2 - .06)  # bjelker, underkant 2,54
    for px, py in ((13.595, 6.345), (13.595, 8.005), (12.06, 8.005)):
        k.box(wood, px - .045, px + .045, py - .045, py + .045, -.40, P.FLOOR2 + 1.05, ucx=px > 13)
    lx0, lx1, ly0, ly1 = P.T2['lower']
    k.box(conc, lx0, lx1, ly0, ly1, -.60, 0, ucx=True)
    # Rekkverk 1,05 m: langs løpet (skrått håndløp og stolper) og rundt reposet.
    for yy in (y0 + .05, (y0 + y1) / 2, y1 - .04):
        hh = P.run_h(P.T2, yy)
        k.box(wood, 13.555, 13.635, yy - .04, yy + .04, hh - .1, hh + 1.05)
    k.prism_x(wood, 13.56, 13.63, [(y0, 1.05 - .05), (y1, P.FLOOR2 + 1.0), (y1, P.FLOOR2 + 1.05), (y0, 1.05)])
    k.prism_x(wood, 13.575, 13.615, [(y0, .5), (y1, P.FLOOR2 + .45), (y1, P.FLOOR2 + .5), (y0, .55)])
    k.prism_x(wood, x0 - .002, x0 + .03, [(y0, .85), (y1, P.FLOOR2 + .8), (y1, P.FLOOR2 + .85), (y0, .9)])  # håndløper mot veggen
    k.box(wood, 13.56, 13.63, uy0, uy1, P.FLOOR2 + 1.0, P.FLOOR2 + 1.05)
    k.box(wood, ux0, ux1, 7.97, 8.04, P.FLOOR2 + 1.0, P.FLOOR2 + 1.05)
    k.box(wood, 13.575, 13.615, uy0, uy1, P.FLOOR2 + .45, P.FLOOR2 + .5)
    k.box(wood, ux0, ux1, 7.985, 8.025, P.FLOOR2 + .45, P.FLOOR2 + .5)
    return k


def walk():
    k = Kit()
    x0, x1, y0, y1 = P.EAST_WALK
    k.box('M_Alderete_Gravel', x0, x1, y0, y1, -.60, -.02)
    return k


def frames():
    k = Kit()
    for d in P.DOORS:
        h0 = 0.0 if d['storey'] == 1 else P.FLOOR2
        w = P.OUTER if d['outer'] else P.INNER
        t, proud = w / 2 + .035, .09
        for a, b in ((d['a'] - proud, d['a']), (d['b'], d['b'] + proud)):
            if d['along'] == 'x':
                k.box('M_Alderete_Paint', a, b, d['at'] - t, d['at'] + t, h0, h0 + P.DOOR_H + .02)
            else:
                k.box('M_Alderete_Paint', d['at'] - t, d['at'] + t, a, b, h0, h0 + P.DOOR_H + .02)
        a, b = d['a'] - .14, d['b'] + .14
        if d['along'] == 'x':
            k.box('M_Alderete_Paint', a, b, d['at'] - t - .035, d['at'] + t + .035, h0 + P.DOOR_H, h0 + P.DOOR_H + .13)
        else:
            k.box('M_Alderete_Paint', d['at'] - t - .035, d['at'] + t + .035, a, b, h0 + P.DOOR_H, h0 + P.DOOR_H + .13)
    return k


def leaf(collection):
    """Enhetskube (X på tvers, Z opp, Y gjennom, alt innenfor +-0,5) som FS47FarmHouseDoors skalerer til hver dør."""
    me = bpy.data.meshes.new('SM_Alderete_DoorLeaf')
    bm = bmesh.new()
    uv = bm.loops.layers.uv.new('UVMap')
    mats = ['M_Alderete_DoorPaint', 'M_Alderete_DoorPanel', 'M_Alderete_Steel']

    def bx(mi, x0, x1, y0, y1, z0, z1):
        res = bmesh.ops.create_cube(bm, size=1)
        for v in res['verts']:
            v.co = Vector(((x0 + x1) / 2 + v.co.x * (x1 - x0), (y0 + y1) / 2 + v.co.y * (y1 - y0), (z0 + z1) / 2 + v.co.z * (z1 - z0)))
        for f in {f for v in res['verts'] for f in v.link_faces}:
            f.material_index = mi
    bx(0, -.5, .5, -.5, .5, -.5, .5)
    for sy in (-1, 1):
        for x0, x1 in ((-.34, -.04), (.04, .34)):
            for z0, z1 in ((-.42, -.08), (.02, .42)):
                bx(1, x0, x1, sy * .5 - .02, sy * .5 + .02, z0, z1)
        bx(2, .36, .44, sy * .5 - .01, sy * .5 + sy * .45, -.04, .02)
    bm.normal_update()
    for f in bm.faces:
        a = max(range(3), key=lambda i: abs(f.normal[i]))
        u, w = [i for i in range(3) if i != a]
        for loop in f.loops:
            loop[uv].uv = (loop.vert.co[u] + .5, loop.vert.co[w] + .5)
    bm.to_mesh(me)
    bm.free()
    for n in mats:
        me.materials.append(material(n))
    ob = bpy.data.objects.new('SM_Alderete_DoorLeaf', me)
    collection.objects.link(ob)
    return ob


# ---------- eksport og kontroll ----------
def export(ob, ucx):
    bpy.ops.object.select_all(action='DESELECT')
    for o in [ob] + ucx:
        o.hide_set(False)
        o.select_set(True)
    bpy.context.view_layer.objects.active = ob
    path = EXPORT / (ob.name + '.fbx')
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z', bake_anim=False,
                             add_leaf_bones=False, mesh_smooth_type='FACE', use_mesh_modifiers=True, path_mode='STRIP')
    return path


def readback(paths):
    """Les FBX-ene inn i en tom scene og mål det spillet trenger, med stråler mot den eksporterte geometrien."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    meshes, solid = {}, []
    for n, path in enumerate(paths):
        # Delene deler materialene ved navn (material() over), og hver FBX bærer dem med det navnet. Leses flere FBX inn i samme
        # scene, gir Blender den andre M_Alderete_Concrete navnet M_Alderete_Concrete.001, og kontrakten fikk det i stedet for
        # FBX-ens eget (import_assets.py: «SM_Alderete_Stairs all materials»). De forrige delenes materialer får derfor et
        # internt navn før neste import, så navnene som leses tilbake er nøyaktig de i FBX-en.
        for mat in list(bpy.data.materials):
            if not mat.name.startswith('__lest_'):
                mat.name = '__lest_%d_%s' % (n, mat.name)
        before = set(bpy.data.objects)
        bpy.ops.import_scene.fbx(filepath=str(path))
        new = [o for o in bpy.data.objects if o not in before]
        render = [o for o in new if not o.name.startswith('UCX_')]
        ucx = [o for o in new if o.name.startswith('UCX_')]
        pts = [o.matrix_world @ v.co for o in render for v in o.data.vertices]
        # Trekanter slik Unreal bygger dem: uten areal (hjørner i samme punkt eller på én linje) fjernes der, så de telles for seg.
        tris = flat = 0
        for o in render:
            o.data.calc_loop_triangles()
            for t in o.data.loop_triangles:
                a, b, c = (o.matrix_world @ o.data.vertices[i].co for i in t.vertices)
                if (b - a).cross(c - a).length < 2e-8:
                    flat += 1
                else:
                    tris += 1
        names = [s.material.name for o in render for s in o.material_slots if s.material]
        bad = [x for x in names if not x.startswith('M_Alderete_') or re.search(r'\.\d{3}$', x)]
        if bad:
            raise RuntimeError('%s: materialnavn som ikke er delenes egne: %s' % (path.name, bad))
        meshes[path.stem] = {'triangles': tris, 'triangles_degenerate': flat, 'ucx': len(ucx), 'materials': names,
                             'bounds_local_m': [[round(min(p[i] for p in pts), 4) for i in range(3)], [round(max(p[i] for p in pts), 4) for i in range(3)]]}
        if path.stem in ('SM_Alderete_Structure', 'SM_Alderete_Stairs'):
            solid += render
    verts, polys = [], []
    for o in solid:
        base = len(verts)
        verts += [o.matrix_world @ v.co for v in o.data.vertices]
        polys += [[base + i for i in p.vertices] for p in o.data.polygons]
    tree = BVHTree.FromPolygons(verts, polys)

    def hit(px, py, h, d):
        r = tree.ray_cast(m(px, py, h), Vector(d))
        return None if r[0] is None else r[0]

    def up(px, py, h):
        r = hit(px, py, h, (0, 0, 1))
        return r.z - h if r else None

    def down(px, py, h):
        r = hit(px, py, h, (0, 0, -1))
        return r.z if r else None
    out = {}
    d7 = next(d for d in P.DOORS if d['name'] == 'D07')
    mid = (d7['a'] + d7['b']) / 2
    out['D07_clear_height_m'] = round(up(11.85, mid, P.FLOOR2 + .01) + .01, 3)
    out['D07_floor_h'] = round(down(11.85, mid, P.FLOOR2 + 1.0), 3)
    y_lo = hit(11.85, mid, P.FLOOR2 + 1.0, (0, -1, 0)).y + 4.5
    y_hi = hit(11.85, mid, P.FLOOR2 + 1.0, (0, 1, 0)).y + 4.5
    out['D07_clear_width_m'] = round(y_hi - y_lo, 3)
    out['D07_landing_floor_h'] = round(down(12.8, mid, P.FLOOR2 + 1.0), 3)
    d3 = next(d for d in P.DOORS if d['name'] == 'D03')
    out['D03_clear_height_m'] = round(up(11.85, (d3['a'] + d3['b']) / 2, .01) + .01, 3)
    out['under_T2_landing_clear_m'] = round(up(12.8, 7.6, .01) + .01, 3)
    for name, st in (('T1', P.T1), ('T2', P.T2)):
        x0, x1, y0, y1 = st['run']
        xm = (x0 + x1) / 2
        hs = [round(down(xm, (a + b) / 2, P.FLOOR2 + 1.5), 4) for a, b, h in P.treads(st)]
        land = round(down(xm, st['upper'][2] + .3, P.FLOOR2 + 1.5), 4)
        start = 0.0
        risers = [round(b - a, 4) for a, b in zip([start] + hs, hs + [land])]
        out[name + '_risers_m'] = risers
        out[name + '_tread_heights_m'] = hs
        ux0, ux1, uy0, uy1 = st['upper']
        ys = [uy0 - .5 + i * .01 for i in range(int((uy1 - uy0 + 1) / .01))]
        on = [y for y in ys if (lambda z: z is not None and abs(z - P.FLOOR2) < .005)(down((ux0 + ux1) / 2 if name == 'T2' else xm, y, P.FLOOR2 + .5))]
        if name == 'T2':
            out['T2_upper_landing_depth_m'] = round(max(on) - min(on) + .01, 3)
            out['T2_upper_landing_width_m'] = round(ux1 - ux0, 3)
            lx0, lx1, ly0, ly1 = st['lower']
            ys = [ly0 - .3 + i * .01 for i in range(int((ly1 - ly0 + .6) / .01))]
            low = [y for y in ys if (lambda z: z is not None and abs(z) < .005)(down((lx0 + lx1) / 2, y, .5))]
            out['T2_lower_landing_depth_m'] = round(max(low) - min(low) + .01, 3)
        else:
            on = [y for y in on if y >= uy0 - .005]
            out['T1_upper_landing_depth_m'] = round(min(max(on), uy1) - uy0 + .0, 3)
    out['floor2_over_stue_h'] = round(down(3.0, 2.0, P.FLOOR2 + 1.5), 3)
    out['floor1_clear_under_slab_m'] = round(up(3.0, 2.0, .01) + .01, 3)
    out['floor2_clear_under_ceiling_m'] = round(up(3.0, 2.0, P.FLOOR2 + .01) + .01, 3)
    return meshes, out


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    EXPORT.mkdir(parents=True, exist_ok=True)
    TEX.mkdir(parents=True, exist_ok=True)
    shutil.copy2(BC, TEX / 'T_Alderete_Tripo_BC.jpg')
    scene = bpy.context.scene
    scene.unit_settings.system = 'METRIC'
    col = bpy.data.collections.new('EDITABLE_ALDERETE_V2')
    scene.collection.children.link(col)
    sh, measured = shell(col)
    parts = [(sh, [])]
    for name, kit in (('SM_Alderete_Structure', structure()), ('SM_Alderete_Stairs', stairs()), ('SM_Alderete_Walk', walk()), ('SM_Alderete_DoorFrames', frames())):
        parts.append(kit.build(name, col))
    parts.append((leaf(col), []))
    blend = OUT / 'Alderete_V2.blend'
    bpy.ops.wm.save_as_mainfile(filepath=str(blend))
    paths = [export(ob, ucx) for ob, ucx in parts]
    meshes, got = readback(paths)
    contract = {'source': str(FBX), 'tripo_measured': measured, 'export_dir': 'Export', 'meshes': meshes, 'measured_from_export': got,
                'frame': 'mesh (x,y,z) = plan (x-6, y-4.5, h); UE cm = (100x, -100y, 100z); road = (104-x, PadY+h, 216+y)'}
    (OUT / 'alderete-contract.json').write_text(json.dumps(contract, indent=1) + '\n')
    rows = [{'name': 'M_Alderete_Tripo', 'textures': {'base_color': 'textures/T_Alderete_Tripo_BC.jpg'}, 'texture_tint_linear': [1, 1, 1],
             'roughness': .88, 'metallic': 0, 'specular': .3, 'base_color_linear': [1, 1, 1, 1]}]
    rows += [{'name': n, 'base_color_linear': list(c) + [1], 'roughness': r, 'metallic': mt, 'specular': .35} for n, (c, r, mt) in MATS.items()]
    (OUT / 'alderete-materials.json').write_text(json.dumps(rows, indent=1) + '\n')
    print('ALDERETE CONTRACT', json.dumps(got), flush=True)
    print('ALDERETE MESHES', json.dumps({k: (v['triangles'], v['ucx']) for k, v in meshes.items()}), flush=True)


main()
