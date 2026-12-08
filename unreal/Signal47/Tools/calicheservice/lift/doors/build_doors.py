"""Bygger dørfamilien i Blender fra doors_spec.py: mesh, FBX, .blend, forhåndsvisning og kontroll.

  Q=~/.claude/skills/signal47-nattskift/scripts/q.py
  python3 $Q blender -b --factory-startup -P build_doors.py -- UTMAPPE build,preview,check [BILDEMAPPE]

Bare gjennom køen, og bare når /home/tom/scratch-bm/night-20261207/BLENDER_OK finnes (skriptet stopper selv uten den).
Kartene males først med paint_doors.py (vanlig Python). Stegene kan kjøres hver for seg.
Blender 5.2.2. Ingen glatting brukes: hvert hjørne har sin egen normal fra doors_spec.
"""
import json
import math
import sys
import time
from pathlib import Path

import bpy
import numpy as np
from mathutils import Vector

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import doors_spec as S

GATE = Path('/home/tom/scratch-bm/night-20261207/BLENDER_OK')
assert GATE.exists() or '--no-gate' in sys.argv, 'BLENDER_OK finnes ikke: Blender skal ikke kjøre nå'
ARGS = sys.argv[sys.argv.index('--') + 1:]
OUT = Path(ARGS[0]).resolve()
STEPS = ARGS[1].split(',') if len(ARGS) > 1 else ['build', 'preview', 'check']
PREV = Path(ARGS[2]).resolve() if len(ARGS) > 2 else HERE / 'preview'
OUT.mkdir(parents=True, exist_ok=True)
PREV.mkdir(parents=True, exist_ok=True)
T0 = time.time()


def log(*a):
    print('[doors %5.1fs]' % (time.time() - T0), *a, flush=True)


# ---------- materialer til forhåndsvisningen (spillet får sine fra materials.json) ----------
def image(name, colour):
    p = OUT / name
    if not p.is_file():
        return None
    img = bpy.data.images.load(str(p), check_existing=True)
    img.colorspace_settings.name = 'sRGB' if colour else 'Non-Color'
    return img


def tex_material(name, tset):
    mat = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    b = nt.nodes['Principled BSDF']
    for role, sock, colour in (('BC', 'Base Color', True), ('R', 'Roughness', False), ('M', 'Metallic', False)):
        img = image('T_CalicheLift_Door%s_%s.png' % (tset, role), colour)
        if img:
            n = nt.nodes.new('ShaderNodeTexImage')
            n.image = img
            nt.links.new(n.outputs['Color'], b.inputs[sock])
    img = image('T_CalicheLift_Door%s_N.png' % tset, False)
    if img:
        n = nt.nodes.new('ShaderNodeTexImage')
        n.image = img
        nm = nt.nodes.new('ShaderNodeNormalMap')
        nt.links.new(n.outputs['Color'], nm.inputs['Color'])
        nt.links.new(nm.outputs['Normal'], b.inputs['Normal'])
    return mat


def glass_material(name):
    mat = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    b = nt.nodes['Principled BSDF']
    if name == S.SLOT_GLASS_WIRE:
        img = image('T_CalicheLift_DoorWireGlass_BC.png', True)
        if img:
            n = nt.nodes.new('ShaderNodeTexImage')
            n.image = img
            nt.links.new(n.outputs['Color'], b.inputs['Base Color'])
            nt.links.new(n.outputs['Alpha'], b.inputs['Alpha'])
        b.inputs['Roughness'].default_value = 0.12
    else:
        b.inputs['Base Color'].default_value = (0.047, 0.063, 0.078, 1)
        b.inputs['Roughness'].default_value = 0.02
        b.inputs['Alpha'].default_value = 0.22
    return mat


def material(name):
    if name in (S.SLOT_GLASS_FRONT, S.SLOT_GLASS_WIRE):
        return glass_material(name)
    return tex_material(name, name.replace('M_CalicheLift_Door', ''))


# ---------- mesh ----------
def make_object(m, name=None):
    V, F, N, UV, slots = m.data()
    me = bpy.data.meshes.new(name or m.name)
    me.from_pydata(V, [], F)
    order = []
    for s in slots:
        if s not in order:
            order.append(s)
    order.sort(key=lambda s: (s != m.slot, s))
    for s in order:
        me.materials.append(material(s))
    me.polygons.foreach_set('material_index', [order.index(s) for s in slots])
    me.polygons.foreach_set('use_smooth', [True] * len(F))
    uv = me.uv_layers.new(name='UVMap')
    uv.data.foreach_set('uv', [c for p in UV for c in p])
    assert len(me.loops) == len(N), (m.name, len(me.loops), len(N))
    me.update()
    me.normals_split_custom_set([tuple(n) for n in N])
    me.update()
    ob = bpy.data.objects.new(name or m.name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob, order


def make_ucx(m, i, lo, hi):
    P = [m.to_blender((x, y, z)) for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])]
    lo_b = [min(p[k] for p in P) for k in range(3)]
    hi_b = [max(p[k] for p in P) for k in range(3)]
    v = [(x, y, z) for x in (lo_b[0], hi_b[0]) for y in (lo_b[1], hi_b[1]) for z in (lo_b[2], hi_b[2])]
    f = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
    me = bpy.data.meshes.new('UCX_%s_%02d' % (m.name, i))
    me.from_pydata(v, [], f)
    me.update()
    ob = bpy.data.objects.new(me.name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob, (lo_b, hi_b)


def export(objs, path):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE', use_tspace=True)


def step_build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    atlases, meshes = S.build_all()
    report = {'atlases': {n: {'size': list(a.size), 'rects': len(a.rects), 'fill': round(a.used, 3)} for n, a in atlases.items()}, 'meshes': {}}
    for name, (m0, m1) in meshes.items():
        o0, slots = make_object(m0)
        o1, slots1 = make_object(m1, name + '_LOD1')
        assert slots == slots1, (name, slots, slots1)
        ucx = [make_ucx(m0, i + 1, lo, hi) for i, (lo, hi) in enumerate(m0.ucx)]
        export([o0] + [u[0] for u in ucx], OUT / (name + '.fbx'))
        o1.name = name          # LOD1-fila bærer samme objektnavn som LOD0
        o0.name = name + '_LOD0'
        export([o1], OUT / (name + '_LOD1.fbx'))
        o1.name, o0.name = name + '_LOD1', name
        lo, hi = m0.bounds()
        report['meshes'][name] = {'triangles': [m0.tris(), m1.tris()], 'bounds_blender_m': [[round(x, 4) for x in lo], [round(x, 4) for x in hi]], 'slots': slots,
                                  'ucx': [[[round(x, 4) for x in b[0]], [round(x, 4) for x in b[1]]] for _, b in ucx]}
        for u, _ in ucx:
            u.hide_render = u.hide_viewport = True
        o1.hide_render = True
        log('bygget', name, m0.tris(), m1.tris(), slots)
    (OUT / 'build_report.json').write_text(json.dumps(report, indent=1) + '\n')
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT / 'doors.blend'))
    return meshes


# ---------- forhåndsvisning ----------
def flat(name, rgb, rough=0.7):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*rgb, 1)
    b.inputs['Roughness'].default_value = rough
    return m


def slab(name, lo, hi, mat):
    v = [(x, y, z) for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])]
    f = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
    me = bpy.data.meshes.new(name)
    me.from_pydata(v, [], f)
    me.materials.append(mat)
    me.update()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def empty(name, loc, rot_z=0.0):
    e = bpy.data.objects.new(name, None)
    e.location, e.rotation_euler = loc, (0, 0, rot_z)
    bpy.context.scene.collection.objects.link(e)
    return e


def light(name, kind, loc, energy, size=1.0, kelvin=4000, rot=(0, 0, 0)):
    ld = bpy.data.lights.new(name, kind)
    ld.energy = energy
    if kind == 'AREA':
        ld.size = size
    try:
        ld.use_temperature, ld.temperature = True, kelvin
    except Exception:
        pass
    ob = bpy.data.objects.new(name, ld)
    ob.location, ob.rotation_euler = loc, rot
    bpy.context.scene.collection.objects.link(ob)
    return ob


def shoot(name, eye, target, lens=35):
    sc = bpy.context.scene
    cam = bpy.data.objects.get('PV_Cam')
    if cam is None:
        cam = bpy.data.objects.new('PV_Cam', bpy.data.cameras.new('PV_Cam'))
        sc.collection.objects.link(cam)
        sc.camera = cam
    cam.data.lens = lens
    cam.location = eye
    cam.rotation_euler = (Vector(target) - Vector(eye)).to_track_quat('-Z', 'Y').to_euler()
    sc.render.filepath = str(PREV / (name + '.png'))
    t = time.time()
    bpy.ops.render.render(write_still=True)
    log('bilde', name, '%.1f s' % (time.time() - t))


def step_preview(only=None):
    if not bpy.data.objects.get('SM_CalicheLift_DoorFrontLeaf'):
        bpy.ops.wm.open_mainfile(filepath=str(OUT / 'doors.blend'))
    for img in bpy.data.images:
        if img.filepath:
            img.reload()
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = 28
    sc.cycles.time_limit = 22
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 5
    sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = 960, 540, 100
    try:
        sc.view_settings.view_transform = 'AgX'
    except Exception:
        pass
    world = bpy.data.worlds.new('PV_World')
    world.use_nodes = True
    world.node_tree.nodes['Background'].inputs['Color'].default_value = (0.42, 0.50, 0.62, 1)
    world.node_tree.nodes['Background'].inputs['Strength'].default_value = 0.35
    sc.world = world
    stucco, wall, floor_m, conc = flat('PV_Stucco', (0.62, 0.52, 0.38), 0.9), flat('PV_Wall', (0.50, 0.44, 0.36), 0.8), flat('PV_Floor', (0.42, 0.30, 0.22), 0.4), flat('PV_Conc', (0.45, 0.44, 0.42), 0.8)
    get = bpy.data.objects.get
    # --- inngangsdøra i sin vegg: Blender x = ute, y = -A, veggen ligger innenfor karmen
    W, top = S.F_OPEN_W, S.F_OPEN_TOP
    wx0, wx1 = -0.2775, -0.0525
    slab('PV_FW_a', (wx0, 0.0, -0.3), (wx1, 2.2, 3.4), stucco)
    slab('PV_FW_b', (wx0, -4.0, -0.3), (wx1, -W, 3.4), stucco)
    slab('PV_FW_c', (wx0, -W, top), (wx1, 0.0, 3.4), stucco)
    slab('PV_FFloor', (-5.0, -4.0, -0.3), (0.95, 2.2, 0.0), conc)
    slab('PV_FGround', (0.95, -6.0, -1.8), (9.0, 4.0, -1.5), conc)
    slab('PV_FBack', (-5.2, -4.0, 0.0), (-5.0, 2.2, 3.4), wall)
    slab('PV_FCeil', (-5.0, -4.0, 3.1), (wx0, 2.2, 3.3), wall)
    light('LGT_Sol_Ute', 'SUN', (4, 2, 6), 3.2, kelvin=5600, rot=(math.radians(52), 0, math.radians(118)))
    light('LGT_Lysror_Butikk', 'AREA', (-2.2, -0.6, 3.0), 260, 1.4, 4100)
    light('LGT_Markise_Ute', 'AREA', (0.5, -0.55, 3.2), 60, 1.2, 3400)
    # --- innerdørene på rekke langt unna, alle med trekksiden mot -y
    Y0, x = 30.0, 0.0
    placed = {}
    edge = 0.0 - 0.6
    for kind, k in S.KINDS.items():
        Wd, hand, deep = k['W'], k['hand'], k['deep']
        e = empty('PV_' + kind, (x if hand > 0 else x + Wd, Y0, 0.0), 0.0 if hand > 0 else math.pi)
        for part in ('Leaf', 'Frame'):
            ob = get('SM_CalicheLift_Door%s%s' % (kind, part))
            ob.parent = e
        y0, y1 = (-0.035, 0.194) if deep else (-0.065, 0.065)
        slab('PV_W_' + kind, (edge, Y0 + y0, 0.0), (x, Y0 + y1, 2.75), wall)
        slab('PV_H_' + kind, (x, Y0 - 0.085, 2.12), (x + Wd, Y0 + 0.085, 2.75), wall)
        if deep:
            slab('PV_H2_' + kind, (x, Y0 + y0, 2.18), (x + Wd, Y0 + y1, 2.75), wall)
        placed[kind] = (x, Wd, e, hand)
        edge = x + Wd
        x += Wd + 0.55
    slab('PV_W_end', (edge, Y0 - 0.065, 0.0), (edge + 0.6, Y0 + 0.065, 2.75), wall)
    slab('PV_IFloor', (-3.0, Y0 - 6.0, -0.2), (x + 3.0, Y0 + 6.0, 0.0), floor_m)
    slab('PV_ICeil', (-3.0, Y0 - 6.0, 2.75), (x + 3.0, Y0 + 6.0, 2.9), wall)
    for i, lx in enumerate((1.5, 4.6, 7.6)):
        for j, ly in enumerate((-1.9, 1.9)):
            light('LGT_Lysror_Rekke_%d%d' % (i, j), 'AREA', (lx, Y0 + ly, 2.7), 170, 1.2, 4100)
    shots = {}
    shots['inngang_front'] = lambda: shoot('inngang_front', (3.3, -0.55, 1.6), (0.0, -0.55, 1.12), 40)
    shots['inngang_trekvart'] = lambda: shoot('inngang_trekvart', (2.3, 1.15, 1.6), (0.0, -0.55, 1.08), 40)
    shots['inngang_inne'] = lambda: shoot('inngang_inne', (-2.9, -1.45, 1.6), (0.0, -0.55, 1.15), 40)
    shots['inngang_naer'] = lambda: shoot('inngang_naer', (0.85, -1.38, 1.38), (0.0, -0.93, 1.02), 50)
    shots['inngang_fot'] = lambda: shoot('inngang_fot', (1.25, -0.2, 0.95), (0.0, -0.6, 0.12), 45)

    def front_open():
        leaf = get('SM_CalicheLift_DoorFrontLeaf')
        leaf.rotation_euler = (0, 0, -math.radians(95))      # UE gir +95 = Blender -95 om z
        shoot('inngang_aapen', (2.6, 0.5, 1.6), (-0.4, -0.5, 1.2), 32)
        leaf.rotation_euler = (0, 0, 0)
    shots['inngang_aapen'] = front_open
    wood_c = (placed['Wood086'][0] + placed['Wood135'][0] + placed['Wood135'][1]) / 2
    steel_c = (placed['Steel125'][0] + placed['Steel150'][0] + placed['Steel150'][1]) / 2
    shots['inner_tre_trekk'] = lambda: shoot('inner_tre_trekk', (wood_c, Y0 - 4.6, 1.6), (wood_c, Y0, 1.08), 26)
    shots['inner_tre_skyv'] = lambda: shoot('inner_tre_skyv', (wood_c, Y0 + 4.6, 1.6), (wood_c, Y0, 1.08), 26)
    shots['inner_staal_trekk'] = lambda: shoot('inner_staal_trekk', (steel_c, Y0 - 3.4, 1.6), (steel_c, Y0, 1.08), 28)
    shots['inner_staal_skyv'] = lambda: shoot('inner_staal_skyv', (steel_c, Y0 + 3.4, 1.6), (steel_c, Y0, 1.08), 28)

    def knob_close():
        x0, Wd, e, hand = placed['Wood086']
        leaf = get('SM_CalicheLift_DoorWood086Leaf')
        leaf.rotation_euler = (0, 0, -math.radians(32 * hand))
        shoot('inner_naer_knott', (x0 + Wd + 0.25, Y0 - 1.05, 1.32), (x0 + Wd - 0.22, Y0 - 0.2, 1.02), 50)
        shoot('inner_aapen', (x0 + Wd / 2 + 0.3, Y0 - 3.2, 1.6), (x0 + Wd / 2, Y0, 1.0), 35)
        leaf.rotation_euler = (0, 0, 0)
    shots['inner_naer_knott'] = knob_close
    shots['inner_naer_staal'] = lambda: shoot('inner_naer_staal', (placed['Steel125'][0] + 0.75, Y0 + 1.0, 1.42), (placed['Steel125'][0] + 1.12, Y0, 1.15), 45)
    shots['inner_naer_rist'] = lambda: shoot('inner_naer_rist', (placed['Wood086'][0] + 0.95, Y0 - 1.1, 1.25), (placed['Wood086'][0] + 0.43, Y0, 0.36), 45)

    def winding():
        """Feilsøking: rødt der en flate ses fra baksiden (feil normal eller vinding)."""
        dbg = bpy.data.materials.new('PV_Winding')
        dbg.use_nodes = True
        nt = dbg.node_tree
        nt.nodes.clear()
        geo, mix, e0, e1, out = (nt.nodes.new(t) for t in ('ShaderNodeNewGeometry', 'ShaderNodeMixShader', 'ShaderNodeEmission', 'ShaderNodeEmission', 'ShaderNodeOutputMaterial'))
        e0.inputs['Color'].default_value, e1.inputs['Color'].default_value = (0.25, 0.6, 0.3, 1), (1, 0, 0, 1)
        nt.links.new(geo.outputs['Backfacing'], mix.inputs[0])
        nt.links.new(e0.outputs[0], mix.inputs[1])
        nt.links.new(e1.outputs[0], mix.inputs[2])
        nt.links.new(mix.outputs[0], out.inputs['Surface'])
        keep = {}
        for ob in bpy.data.objects:
            if ob.type == 'MESH' and ob.name.startswith('SM_CalicheLift'):
                keep[ob.name] = [s.material for s in ob.material_slots]
                for s in ob.material_slots:
                    s.material = dbg
        sc.cycles.samples = 4
        shoot('feilsok_vinding_inngang', (2.3, 1.15, 1.6), (0.0, -0.55, 1.08), 40)
        shoot('feilsok_vinding_inngang_inne', (-2.9, -1.45, 1.6), (0.0, -0.55, 1.15), 40)
        shoot('feilsok_vinding_tre', (wood_c + 1.5, Y0 - 4.2, 1.6), (wood_c, Y0, 1.08), 26)
        shoot('feilsok_vinding_staal', (steel_c - 1.2, Y0 + 3.2, 1.6), (steel_c, Y0, 1.08), 28)
        sc.cycles.samples = 28
        for name, mats in keep.items():
            for s, mt in zip(bpy.data.objects[name].material_slots, mats):
                s.material = mt
    shots['feilsok_vinding'] = winding
    for name, fn in shots.items():
        if only and name not in only:
            continue
        fn()


# ---------- kontroll: FBX lest tilbake i tom scene ----------
def uv_overlap(tris, res=2048):
    """Antall piksler dekket av mer enn én UV-trekant (pikselsentre, trekantene krympet 0,35 px)."""
    cover = np.zeros((res, res), np.uint8)
    for a, b, c in tris:
        P = np.array([a, b, c], np.float64) * res
        cen = P.mean(0)
        d = P - cen
        ln = np.linalg.norm(d, axis=1, keepdims=True)
        P = cen + d * np.clip(1 - 0.7 / np.maximum(ln, 1e-9), 0, 1)
        x0, y0 = np.floor(P.min(0)).astype(int)
        x1, y1 = np.ceil(P.max(0)).astype(int)
        x0, y0, x1, y1 = max(x0, 0), max(y0, 0), min(x1, res - 1), min(y1, res - 1)
        if x1 < x0 or y1 < y0:
            continue
        xs, ys = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
        (ax, ay), (bx, by), (cx, cy) = P
        den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy)
        if abs(den) < 1e-12:
            continue
        l1 = ((by - cy) * (xs - cx) + (cx - bx) * (ys - cy)) / den
        l2 = ((cy - ay) * (xs - cx) + (ax - cx) * (ys - cy)) / den
        inside = (l1 > 0) & (l2 > 0) & (l1 + l2 < 1)
        cover[y0:y1 + 1, x0:x1 + 1] += inside.astype(np.uint8)
    return int((cover > 1).sum()), int((cover > 0).sum())


def step_check():
    expect = json.loads((OUT / 'build_report.json').read_text())['meshes']
    out, bad = {}, []
    for name, want in expect.items():
        row = {}
        for lod, suffix in enumerate(('', '_LOD1')):
            bpy.ops.wm.read_factory_settings(use_empty=True)
            bpy.ops.import_scene.fbx(filepath=str(OUT / (name + suffix + '.fbx')))
            objs = [o for o in bpy.context.scene.objects if o.type == 'MESH']
            vis = [o for o in objs if not o.name.startswith('UCX')]
            ucx = [o for o in objs if o.name.startswith('UCX')]
            assert len(vis) == 1, (name, [o.name for o in objs])
            ob = vis[0]
            me = ob.data
            me.calc_loop_triangles()
            P = [ob.matrix_world @ v.co for v in me.vertices]
            lo, hi = [min(p[i] for p in P) for i in range(3)], [max(p[i] for p in P) for i in range(3)]
            uvl = me.uv_layers.active.data
            mats = [s.material.name.split('.')[0] if s.material else '' for s in ob.material_slots]
            tris, outside = [], 0
            for t in me.loop_triangles:
                if mats[t.material_index] in (S.SLOT_GLASS_FRONT, S.SLOT_GLASS_WIRE):
                    continue
                uv = [tuple(uvl[l].uv) for l in t.loops]
                outside += any(u < -1e-4 or u > 1 + 1e-4 or v < -1e-4 or v > 1 + 1e-4 for u, v in uv)
                tris.append(uv)
            over, used = uv_overlap(tris)
            r = {'triangles': len(me.loop_triangles), 'bounds_m': [[round(x, 4) for x in lo], [round(x, 4) for x in hi]], 'slots': mats, 'uv_overlap_px_2048': over,
                 'uv_used_px_2048': used, 'uv_outside_tris': outside, 'ucx': [o.name for o in ucx],
                 'ucx_bounds_m': [[[round(min((o.matrix_world @ v.co)[i] for v in o.data.vertices), 4) for i in range(3)], [round(max((o.matrix_world @ v.co)[i] for v in o.data.vertices), 4) for i in range(3)]] for o in ucx]}
            row['lod%d' % lod] = r
            if r['triangles'] != want['triangles'][lod]:
                bad.append((name, lod, 'trekanter', r['triangles'], want['triangles'][lod]))
            if lod == 0:
                for a, b in zip(r['bounds_m'][0] + r['bounds_m'][1], want['bounds_blender_m'][0] + want['bounds_blender_m'][1]):
                    if abs(a - b) > 0.0006:
                        bad.append((name, 'mål', r['bounds_m'], want['bounds_blender_m']))
                        break
                if sorted(mats) != sorted(want['slots']):
                    bad.append((name, 'spor', mats, want['slots']))
                if len(ucx) != len(want['ucx']):
                    bad.append((name, 'ucx', len(ucx)))
            if over > 40 or outside:
                bad.append((name, lod, 'uv', over, outside))
        out[name] = row
        log('kontroll', name, row['lod0']['triangles'], row['lod1']['triangles'], 'overlapp', row['lod0']['uv_overlap_px_2048'], row['lod1']['uv_overlap_px_2048'])
    (OUT / 'check_report.json').write_text(json.dumps({'status': 'PASS' if not bad else 'FAIL', 'failures': [list(map(str, b)) for b in bad], 'meshes': out}, indent=1) + '\n')
    log('KONTROLL', 'PASS' if not bad else 'FAIL', bad)


if 'build' in STEPS:
    step_build()
if 'preview' in STEPS:
    step_preview(ARGS[3].split(',') if len(ARGS) > 3 else None)
if 'check' in STEPS:
    step_check()
log('ferdig', STEPS)
