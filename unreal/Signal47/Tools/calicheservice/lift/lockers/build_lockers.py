"""Bygger garderobeskapene og benken i Blender fra lockers_spec.py: mesh, FBX, .blend, forhåndsvisning og kontroll.

  Q=~/.claude/skills/signal47-nattskift/scripts/q.py
  python3 $Q blender -b --factory-startup -P build_lockers.py -- UTMAPPE build,preview,check [BILDEMAPPE] [bilde1,bilde2]

Bare gjennom køen, og bare når /home/tom/scratch-bm/night-20261207/BLENDER_OK finnes (skriptet stopper selv uten den).
Kartene males først med paint_lockers.py (vanlig Python). Blender 5.2.2.
Flatene er flate (hver fas er en egen fasett); bare sylindre og bøylen er glattet.
"""
import json
import math
import sys
import time
from pathlib import Path

import bmesh
import bpy
import numpy as np
from mathutils import Vector

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import lockers_spec as S

GATE = Path('/home/tom/scratch-bm/night-20261207/BLENDER_OK')
assert GATE.exists(), 'BLENDER_OK finnes ikke: Blender skal ikke kjøre nå'
ARGS = sys.argv[sys.argv.index('--') + 1:]
OUT = Path(ARGS[0]).resolve()
STEPS = ARGS[1].split(',') if len(ARGS) > 1 else ['build', 'preview', 'check']
PREV = Path(ARGS[2]).resolve() if len(ARGS) > 2 else HERE / 'preview'
ONLY = ARGS[3].split(',') if len(ARGS) > 3 else None
OUT.mkdir(parents=True, exist_ok=True)
PREV.mkdir(parents=True, exist_ok=True)
T0 = time.time()


def log(*a):
    print('[lockers %5.1fs]' % (time.time() - T0), *a, flush=True)


def image(name, colour):
    p = OUT / name
    if not p.is_file():
        return None
    img = bpy.data.images.load(str(p), check_existing=True)
    img.colorspace_settings.name = 'sRGB' if colour else 'Non-Color'
    return img


def tex_material(name, variant):
    mat = bpy.data.materials.get(name)
    if mat:
        return mat
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    b = nt.nodes['Principled BSDF']
    for role, sock, colour in (('BC', 'Base Color', True), ('R', 'Roughness', False), ('M', 'Metallic', False)):
        img = image('T_CalicheLift_Lockers%s_%s.png' % (variant, role), colour)
        if img:
            n = nt.nodes.new('ShaderNodeTexImage')
            n.image = img
            nt.links.new(n.outputs['Color'], b.inputs[sock])
    img = image('T_CalicheLift_Lockers%s_N.png' % variant, False)
    if img:
        n = nt.nodes.new('ShaderNodeTexImage')
        n.image = img
        nm = nt.nodes.new('ShaderNodeNormalMap')
        nt.links.new(n.outputs['Color'], nm.inputs['Color'])
        nt.links.new(nm.outputs['Normal'], b.inputs['Normal'])
    return mat


def make_object(m, name):
    V, F, UV, SM, mirrored = m.data()
    me = bpy.data.meshes.new(name)
    me.from_pydata(V, [], F)
    me.materials.append(tex_material(S.SLOT, 'Blue'))
    me.polygons.foreach_set('use_smooth', SM)
    uv = me.uv_layers.new(name='UVMap')
    uv.data.foreach_set('uv', [c for p in UV for c in p])
    me.update()
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    bm.to_mesh(me)
    bm.free()
    me.update()
    assert len(me.polygons) == m.tris(), (name, len(me.polygons), m.tris())
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob, mirrored


def make_ucx(name, i, pts):
    me = bpy.data.meshes.new('UCX_%s_%02d' % (name, i))
    bm = bmesh.new()
    for p in pts:
        bm.verts.new(p)
    bmesh.ops.convex_hull(bm, input=bm.verts[:])
    bm.to_mesh(me)
    bm.free()
    me.update()
    ob = bpy.data.objects.new(me.name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def export(objs, path):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE', use_tspace=True)


def step_build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    meshes = S.build_all()
    report = {'atlas': {'size': S.SIZE, 'scale': S.ATLAS.scale, 'fill': round(S.ATLAS.fill(), 3), 'islands': len(S.ATLAS.isl)}, 'meshes': {}}
    for name, (m0, m1) in meshes.items():
        o0, mir0 = make_object(m0, name)
        o1, mir1 = make_object(m1, name + '_LOD1')
        ucx = [make_ucx(name, i + 1, pts) for i, pts in enumerate(m0.ucx)]
        export([o0] + ucx, OUT / (name + '.fbx'))
        o1.name, o0.name = name, name + '_LOD0'
        export([o1], OUT / (name + '_LOD1.fbx'))
        o1.name, o0.name = name + '_LOD1', name
        lo, hi = m0.bounds()
        report['meshes'][name] = {'triangles': [m0.tris(), m1.tris()], 'bounds_blender_m': [[round(x, 4) for x in lo], [round(x, 4) for x in hi]], 'slots': [S.SLOT],
                                  'ucx': len(ucx), 'uv_mirrored_faces': [mir0, mir1]}
        for u in ucx:
            u.hide_render = u.hide_viewport = True
        o1.hide_render = True
        o0.hide_render = True          # forhåndsvisningen bruker kopier
        log('bygget', name, m0.tris(), m1.tris(), 'ucx', len(ucx))
    (OUT / 'build_report.json').write_text(json.dumps(report, indent=1) + '\n')
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT / 'lockers.blend'))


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


def light(name, loc, energy, size=1.0, kelvin=4000):
    ld = bpy.data.lights.new(name, 'AREA')
    ld.energy, ld.size = energy, size
    try:
        ld.use_temperature, ld.temperature = True, kelvin
    except Exception:
        pass
    ob = bpy.data.objects.new(name, ld)
    ob.location = loc
    bpy.context.scene.collection.objects.link(ob)
    return ob


def inst(src, variant, parent, loc, rot_z=0.0):
    me = bpy.data.objects[src].data.copy()
    me.materials.clear()
    me.materials.append(tex_material('PV_' + variant, variant))
    ob = bpy.data.objects.new('PV_%s_%s' % (src, variant), me)
    ob.parent = parent
    ob.location, ob.rotation_euler = loc, (0, 0, rot_z)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def shoot(name, eye, target, lens=35, clip=0.05):
    if ONLY and name not in ONLY:
        return
    sc = bpy.context.scene
    cam = bpy.data.objects.get('PV_Cam')
    if cam is None:
        cam = bpy.data.objects.new('PV_Cam', bpy.data.cameras.new('PV_Cam'))
        sc.collection.objects.link(cam)
        sc.camera = cam
    cam.data.lens, cam.data.clip_start = lens, clip
    cam.location = eye
    cam.rotation_euler = (Vector(target) - Vector(eye)).to_track_quat('-Z', 'Y').to_euler()
    sc.render.filepath = str(PREV / (name + '.png'))
    t = time.time()
    bpy.ops.render.render(write_still=True)
    log('bilde', name, '%.1f s' % (time.time() - t))


def step_preview():
    if not bpy.data.objects.get('SM_CalicheLift_Locker3A'):
        bpy.ops.wm.open_mainfile(filepath=str(OUT / 'lockers.blend'))
    for img in bpy.data.images:
        if img.filepath:
            img.reload()
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = 26
    sc.cycles.time_limit = 19
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 5
    sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = 960, 540, 100
    try:
        sc.view_settings.view_transform = 'AgX'
    except Exception:
        pass
    world = bpy.data.worlds.new('PV_World')
    world.use_nodes = True
    world.node_tree.nodes['Background'].inputs['Color'].default_value = (0.5, 0.5, 0.52, 1)
    world.node_tree.nodes['Background'].inputs['Strength'].default_value = 0.12
    sc.world = world
    block, conc = flat('PV_Block', (0.50, 0.47, 0.40), 0.9), flat('PV_Conc', (0.30, 0.29, 0.28), 0.75)
    slab('PV_Floor', (-7, -8, -0.2), (7, 4, 0.0), conc)
    slab('PV_WallN', (-7, 2.225, 0), (7, 2.4, 3.2), block)
    slab('PV_WallW', (-4.2, -8, 0), (-4.0, 2.4, 3.2), block)
    light('PV_L1', (0.0, 0.6, 3.0), 210, 1.4, 4100)
    light('PV_L2', (-0.6, -1.9, 3.0), 190, 1.4, 4100)
    light('PV_L3', (0.0, -5.0, 3.0), 150, 1.4, 4100)
    W = S.W
    # blå rekke mot veggen (verkstedet): ni skap med skråtopp, hengelåser på noen, og benken foran
    blue = empty('PV_Blue', (0.0, 2.0, 0.0))
    for i, src in enumerate(('SM_CalicheLift_Locker3A', 'SM_CalicheLift_Locker3B', 'SM_CalicheLift_Locker3A')):
        inst(src, 'Blue', blue, ((i - 1) * 3 * W, 0, 0))
        inst('SM_CalicheLift_LockerSlopeTop3', 'Blue', blue, ((i - 1) * 3 * W, 0, S.TOP))
    for u in (0, 2, 3, 5, 7):
        inst('SM_CalicheLift_LockerPadlock', 'Blue', blue, ((u - 4) * W + S.PADLOCK_AT[0], S.PADLOCK_AT[1], S.PADLOCK_AT[2]), rot_z=math.radians(8 * (u % 3 - 1)))
    inst('SM_CalicheLift_LockerBench', 'Blue', None, (0.2, 0.95, 0.0))
    # grågrønn rekke som romdeler (personalrommet): ti skap, heroskapet ytterst
    green = empty('PV_Green', (0.0, -3.2, 0.0), math.pi)
    for i, src in enumerate(('SM_CalicheLift_Locker3A', 'SM_CalicheLift_Locker3B', 'SM_CalicheLift_Locker3A')):
        inst(src, 'Green', green, (-1.26 + i * 3 * W, 0, 0))
    hx = 1.62
    inst('SM_CalicheLift_LockerHeroBody', 'Green', green, (hx, 0, 0))
    door = inst('SM_CalicheLift_LockerHeroDoor', 'Green', green, (hx + S.HINGE_X, S.HINGE_Y, 0))
    for u in (1, 4, 6):
        inst('SM_CalicheLift_LockerPadlock', 'Green', green, (-1.62 + u * W + S.PADLOCK_AT[0], S.PADLOCK_AT[1], S.PADLOCK_AT[2]))
    inst('SM_CalicheLift_LockerBench', 'Green', None, (0.3, -2.25, 0.0))

    def swing(deg):
        door.rotation_euler = (0, 0, -math.radians(deg))

    def gw(p):          # rekkelokalt -> verden for den grønne rekka
        return (-p[0], -p[1] - 3.2, p[2])

    swing(0)
    shoot('01_front_blaa_4m', (0.35, 2.0 + S.YF - 4.0, 1.6), (0.0, 1.9, 0.95), 35)
    shoot('02_front_blaa_1m5', (-0.25, 2.0 + S.YF - 1.5, 1.6), (0.05, 1.9, 1.15), 28)
    shoot('03_naer_grep', (0.02, 2.0 + S.YF - 0.55, 1.22), (0.11, 1.8, 1.02), 40)
    swing(72)
    shoot('04_trekvart_groenn', (1.1, -1.0, 1.6), (-0.75, -3.1, 0.95), 30)
    swing(105)
    shoot('05_hero_aapent', gw((hx - 0.55, S.YF - 1.35, 1.6)), gw((hx + 0.02, 0.0, 1.15)), 30)
    swing(0)
    shoot('06_rygg_groenn', (1.7, -3.2 - S.YB - 3.2, 1.6), (0.0, -3.4, 0.95), 30)
    cam = gw((hx + S.HIDE_CAMERA[0], S.HIDE_CAMERA[1], S.HIDE_CAMERA[2]))
    shoot('07_skjul_innenfra', cam, (cam[0] + 0.25, cam[1] + 3.0, cam[2] - 0.12), 14, clip=0.004)
    shoot('08_benk', (1.25, -0.15, 1.6), (0.15, 0.95, 0.35), 40)
    swing(105)
    shoot('09_doer_innside', gw((hx + 0.95, S.YF - 0.75, 1.5)), gw((hx - 0.05, S.YF - 0.22, 1.15)), 32)
    swing(0)
    # LOD1 på avstand: samme blå rekke med de flate frontene
    for o in list(bpy.data.objects):
        if o.name.startswith('PV_SM_CalicheLift_Locker3') and o.name.endswith('Blue'):
            src = o.name[3:-5] + '_LOD1'
            me = bpy.data.objects[src].data.copy()
            me.materials.clear()
            me.materials.append(tex_material('PV_Blue', 'Blue'))
            o.data = me
    shoot('10_lod1_blaa_4m', (0.35, 2.0 + S.YF - 4.0, 1.6), (0.0, 1.9, 0.95), 35)


# ---------- kontroll: FBX lest tilbake i tom scene ----------
def uv_overlap(tris, res=2048):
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
                uv = [tuple(uvl[l].uv) for l in t.loops]
                outside += any(u < -1e-4 or u > 1 + 1e-4 or v < -1e-4 or v > 1 + 1e-4 for u, v in uv)
                tris.append(uv)
            over, used = uv_overlap(tris)
            r = {'triangles': len(me.loop_triangles), 'bounds_m': [[round(x, 4) for x in lo], [round(x, 4) for x in hi]], 'slots': mats, 'uv_overlap_px_2048': over,
                 'uv_used_px_2048': used, 'uv_outside_tris': outside, 'ucx': sorted(o.name for o in ucx),
                 'ucx_bounds_m': [[[round(min((o.matrix_world @ v.co)[i] for v in o.data.vertices), 4) for i in range(3)], [round(max((o.matrix_world @ v.co)[i] for v in o.data.vertices), 4) for i in range(3)]] for o in sorted(ucx, key=lambda o: o.name)]}
            row['lod%d' % lod] = r
            if r['triangles'] != want['triangles'][lod]:
                bad.append((name, lod, 'trekanter', r['triangles'], want['triangles'][lod]))
            if lod == 0:
                for a, b in zip(r['bounds_m'][0] + r['bounds_m'][1], want['bounds_blender_m'][0] + want['bounds_blender_m'][1]):
                    if abs(a - b) > 0.0006:
                        bad.append((name, 'mål', r['bounds_m'], want['bounds_blender_m']))
                        break
                if mats != want['slots']:
                    bad.append((name, 'spor', mats, want['slots']))
                if len(ucx) != want['ucx']:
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
    step_preview()
if 'check' in STEPS:
    step_check()
log('ferdig', STEPS)
