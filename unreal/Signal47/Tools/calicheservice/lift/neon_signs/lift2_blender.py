"""Blender-delen for storefront og neon_signs: mesh fra meshes.json, FBX (LOD0 + UCX, LOD1), kontroll av FBX lest tilbake,
og forhaandsvisninger i Toms stasjon (med strip-boksene brukt, saa de proeves samtidig).

  blender -b --factory-startup -P lift2_blender.py -- STAGES UT_STOREFRONT UT_NEON [VISNINGER]
  STAGES: build,check,preview (kommaliste)

Bare gjennom Blender-koeen (q.py) og bare naar BLENDER_OK finnes. Kartene og meshes.json lages foerst av paint_*.py (venv).
Forhaandsvisning: Eevee, 960 x 540. Samme fil ligger i lift/storefront/ og lift/neon_signs/.
"""
import bpy
import bmesh
import json
import math
import os
import sys
import time
import traceback
import numpy as np
from mathutils import Vector

ARGS = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
STAGES = ARGS[0].split(',')
OUTS = [os.path.abspath(a) for a in ARGS[1:3]]
ONLY = ARGS[3].split(',') if len(ARGS) > 3 else None
STATION = os.path.expanduser('~/Assets/signal47-free/own/gas_station/s47_gas_station.blend')
PLACEMENT = json.load(open(os.path.expanduser('~/Assets/signal47-free/own/gas_station/placement.json')))
TX, TY, TZ = PLACEMENT['town']
NEONC = {'M_NeonRed': (1.0, 0.07, 0.03), 'M_NeonBlue': (0.10, 0.28, 1.0), 'M_NeonGreen': (0.08, 1.0, 0.22), 'M_NeonAmber': (1.0, 0.50, 0.04), 'M_NeonWhite': (0.82, 0.90, 1.0), 'M_NeonPink': (1.0, 0.12, 0.45)}


def bl(x, h, z):
    """By-koordinat -> stasjonsfilas Blender-rom."""
    return Vector((x - TX, -(z - TZ), h - TY))


def img(path, data=False):
    im = bpy.data.images.load(path, check_existing=True)
    if data:
        im.colorspace_settings.name = 'Non-Color'
    return im


def atlas_material(name, out, tset, lit=False, glass=False):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    b = nt.nodes['Principled BSDF']

    def tex(suf, data):
        p = os.path.join(out, tset + suf + '.png')
        if not os.path.exists(p):
            return None
        n = nt.nodes.new('ShaderNodeTexImage')
        n.image = img(p, data)
        return n
    bc = tex('_BC', False)
    nt.links.new(bc.outputs['Color'], b.inputs['Base Color'])
    r = tex('_R', True)
    if r:
        nt.links.new(r.outputs['Color'], b.inputs['Roughness'])
    mm = tex('_M', True)
    if mm:
        nt.links.new(mm.outputs['Color'], b.inputs['Metallic'])
    nn = tex('_N', True)
    if nn:
        nm = nt.nodes.new('ShaderNodeNormalMap')
        nt.links.new(nn.outputs['Color'], nm.inputs['Color'])
        nt.links.new(nm.outputs['Normal'], b.inputs['Normal'])
    if lit:
        nt.links.new(bc.outputs['Color'], b.inputs['Emission Color'])
        b.inputs['Emission Strength'].default_value = 1.0
    if not glass:
        m.use_backface_culling = True      # som i Unreal (two_sided false): baksider som klistremerkenes ryggpapir kjemper ikke med forsiden
    if glass:
        nt.links.new(bc.outputs['Alpha'], b.inputs['Alpha'])
        m.use_backface_culling = False
        try:
            m.surface_render_method = 'BLENDED'
        except Exception:
            m.blend_method = 'BLEND'
    return m


def neon_material(name):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes['Principled BSDF']
    c = NEONC[name]
    b.inputs['Base Color'].default_value = (0.75 + 0.2 * c[0], 0.75 + 0.2 * c[1], 0.75 + 0.2 * c[2], 1)
    b.inputs['Roughness'].default_value = 0.08
    b.inputs['Emission Color'].default_value = (*c, 1)
    b.inputs['Emission Strength'].default_value = 0.0
    return m


def materials(sets):
    mats = {}
    for (out, data) in sets:
        for an in data['atlases']:
            pass
        for part in data['lod0']:
            for s in part['slots']:
                if s in mats:
                    continue
                if s in NEONC:
                    mats[s] = neon_material(s)
                elif s == 'M_StoreGlass':
                    mats[s] = atlas_material(s, out, 'T_CalicheLift_StoreGlass', glass=True)
                elif s == 'M_SignLit':
                    mats[s] = atlas_material(s, out, 'T_CalicheLift_NeonSigns', lit=True)
                elif s == 'M_CalicheLift_StoreFront':
                    mats[s] = atlas_material(s, out, 'T_CalicheLift_StoreFront')
                elif s == 'M_CalicheLift_NeonSigns':
                    mats[s] = atlas_material(s, out, 'T_CalicheLift_NeonSigns')
    return mats


def make_object(part, mats, suffix=''):
    me = bpy.data.meshes.new(part['name'] + suffix)
    me.from_pydata(part['verts'], [], part['faces'])
    me.update()
    uv = me.uv_layers.new(name='UVMap')
    uv.data.foreach_set('uv', np.array(part['uvs'], np.float32).ravel())
    for s in part['slots']:
        me.materials.append(mats[s])
    me.polygons.foreach_set('material_index', np.array(part['face_slot'], np.int32))
    me.polygons.foreach_set('use_smooth', np.array(part['face_smooth'], bool))
    me.update()
    # mangekanter (profilender) deles i trekanter saa tangentrommet kan regnes ut ved eksport
    bm = bmesh.new()
    bm.from_mesh(me)
    ng = [f for f in bm.faces if len(f.verts) > 4]
    if ng:
        bmesh.ops.triangulate(bm, faces=ng)
    bm.to_mesh(me)
    bm.free()
    me.update()
    ob = bpy.data.objects.new(part['name'] + suffix, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def only(*obs):
    bpy.ops.object.select_all(action='DESELECT')
    for o in obs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = obs[0]


def export_fbx(path, obs):
    only(*obs)
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={'MESH'}, apply_unit_scale=True, apply_scale_options='FBX_SCALE_UNITS',
                             axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE', use_tspace=True, add_leaf_bones=False, path_mode='AUTO')


def ucx_box(name, lo, hi):
    lo, hi = np.minimum(lo, hi), np.maximum(lo, hi)
    c = [(x, y, z) for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])]
    f = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
    me = bpy.data.meshes.new(name)
    me.from_pydata(c, [], f)
    me.update()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def tri_count(me):
    me.calc_loop_triangles()
    return len(me.loop_triangles)


def uv_overlap(me, res=1024):
    """Piksler i et res x res-raster dekket av mer enn en trekant (senterproeve)."""
    me.calc_loop_triangles()
    uv = np.zeros(len(me.loops) * 2, np.float32)
    me.uv_layers[0].data.foreach_get('uv', uv)
    uv = uv.reshape(-1, 2)
    cover = np.zeros((res, res), np.int32)
    for t in me.loop_triangles:
        p = uv[list(t.loops)] * res
        x0, x1 = int(math.floor(p[:, 0].min())), int(math.ceil(p[:, 0].max()))
        y0, y1 = int(math.floor(p[:, 1].min())), int(math.ceil(p[:, 1].max()))
        x0, y0, x1, y1 = max(x0, 0), max(y0, 0), min(x1, res), min(y1, res)
        if x1 <= x0 or y1 <= y0:
            continue
        d = (p[1, 1] - p[2, 1]) * (p[0, 0] - p[2, 0]) + (p[2, 0] - p[1, 0]) * (p[0, 1] - p[2, 1])
        if abs(d) < 1e-9:
            continue
        xs, ys = np.meshgrid(np.arange(x0, x1) + 0.5, np.arange(y0, y1) + 0.5)
        a = ((p[1, 1] - p[2, 1]) * (xs - p[2, 0]) + (p[2, 0] - p[1, 0]) * (ys - p[2, 1])) / d
        b = ((p[2, 1] - p[0, 1]) * (xs - p[2, 0]) + (p[0, 0] - p[2, 0]) * (ys - p[2, 1])) / d
        cover[y0:y1, x0:x1] += ((a > 1e-4) & (b > 1e-4) & (1 - a - b > 1e-4))
    return int((cover > 1).sum()), float((cover > 0).mean())


def build_and_check():
    for out in OUTS:
        data = json.load(open(os.path.join(out, 'meshes.json')))
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.context.scene.unit_settings.system = 'METRIC'
        mats = materials([(out, data)])
        rep = dict(name=data['name'], meshes={})
        for p0, p1 in zip(data['lod0'], data['lod1']):
            nm = p0['name']
            o0 = make_object(p0, mats)
            o1 = make_object(p1, mats, '_LOD1')
            ux = [ucx_box('UCX_%s_%02d' % (nm, i + 1), lo, hi) for i, (lo, hi) in enumerate(p0.get('ucx', []))]
            if 'build' in STAGES:
                export_fbx(os.path.join(out, nm + '.fbx'), [o0] + ux)
                export_fbx(os.path.join(out, nm + '_LOD1.fbx'), [o1])
            ov = uv_overlap(o0.data) if 'check' in STAGES else None
            rep['meshes'][nm] = dict(tris=[tri_count(o0.data), tri_count(o1.data)], verts=[len(o0.data.vertices), len(o1.data.vertices)], bounds_local_m=p0['bounds_local_m'],
                                     slots=p0['slots'], ucx=p0.get('ucx', []), uv_overlap_px_1024=ov)
            for u in ux + [o1]:
                u.hide_render = True
        rep['total'] = [sum(m['tris'][0] for m in rep['meshes'].values()), sum(m['tris'][1] for m in rep['meshes'].values())]
        json.dump(rep, open(os.path.join(out, 'build_report.json'), 'w'), indent=1)
        print('@@BUILD@@ %s total %s' % (data['name'], rep['total']))
        bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, data['name'] + '.blend'))
        if 'check' in STAGES:
            chk = {}
            for p0 in data['lod0']:
                for suf in ('', '_LOD1'):
                    path = os.path.join(out, p0['name'] + suf + '.fbx')
                    before = set(bpy.data.objects)
                    try:
                        bpy.ops.wm.fbx_import(filepath=path)
                    except Exception:
                        bpy.ops.import_scene.fbx(filepath=path)
                    bpy.context.view_layer.update()
                    for o in set(bpy.data.objects) - before:
                        co = np.array([o.matrix_world @ v.co for v in o.data.vertices])
                        chk.setdefault(os.path.basename(path), {})[o.name] = dict(tris=tri_count(o.data), min_m=co.min(0).round(4).tolist(), max_m=co.max(0).round(4).tolist(),
                                                                                  slots=[s.name for s in o.material_slots], bytes=os.path.getsize(path))
                    for o in set(bpy.data.objects) - before:
                        bpy.data.objects.remove(o, do_unlink=True)
            json.dump(chk, open(os.path.join(out, 'check_report.json'), 'w'), indent=1)
            print('@@CHECK@@ %s %d filer' % (data['name'], len(chk)))


# ------------------------------------------------------------------ forhaandsvisning i stasjonen
STRIP = json.loads(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'strip.json')).read()) if os.path.exists(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'strip.json')) else []

VIEWS = [
    # navn, oeye (by x, hoeyde, z), ser mot, synsfelt (grader), natt
    ('ute_dag_4m', (-12.975, 6.53, 2073.0), (-16.975, 6.95, 2073.0), 75, 0),
    ('ute_natt_4m', (-12.975, 6.53, 2073.0), (-16.975, 6.95, 2073.0), 75, 1),
    ('ute_dag_1m5_luke', (-15.475, 6.50, 2073.35), (-16.975, 6.70, 2072.95), 72, 0),
    ('ute_natt_1m5_soer', (-15.475, 6.50, 2071.75), (-16.975, 7.15, 2071.6), 72, 1),
    ('ute_natt_1m5_nord', (-15.475, 6.50, 2074.35), (-16.975, 7.15, 2074.4), 72, 1),
    ('ute_natt_bred', (-9.6, 6.25, 2066.4), (-17.0, 6.95, 2071.3), 68, 1),
    ('ute_dag_bred', (-9.6, 6.25, 2066.4), (-17.0, 6.95, 2071.3), 68, 0),
    ('ute_dag_dor', (-14.1, 6.75, 2066.7), (-16.975, 6.85, 2067.25), 62, 0),
    ('ute_dag_gitter', (-15.6, 6.50, 2069.85), (-16.975, 6.95, 2070.7), 52, 0),
    ('inne_natt_bak_disken', (-19.3, 7.0455, 2073.3), (-16.975, 6.95, 2072.8), 82, 1),
    ('inne_dag_bak_disken', (-19.3, 7.0455, 2073.3), (-16.975, 6.95, 2072.8), 82, 0),
    ('inne_natt_kunde_4m', (-21.1, 7.0455, 2072.4), (-17.1, 7.45, 2073.1), 68, 1),
    ('inne_natt_kjol', (-22.6, 7.0455, 2069.75), (-26.15, 8.02, 2069.75), 58, 1),
    ('inne_natt_prisliste', (-18.7, 7.0455, 2075.9), (-18.7, 8.05, 2077.78), 55, 1),
    ('inne_natt_dor', (-18.7, 7.0455, 2067.9), (-16.95, 6.45, 2067.2), 62, 1),
    ('inne_natt_klokke', (-19.6, 7.0455, 2072.9), (-17.2, 8.15, 2073.05), 72, 1),
]


def strip_station(st):
    """Fjerner flatene strip-boksene peker paa (alle hjoerner i boksen og materialet i lista)."""
    me = st.data
    names = [m.name if m else '' for m in me.materials]
    co = np.zeros(len(me.vertices) * 3)
    me.vertices.foreach_get('co', co)
    co = co.reshape(-1, 3)
    bm = bmesh.new()
    bm.from_mesh(me)
    bm.faces.ensure_lookup_table()
    kill, per = [], []
    for row in STRIP:
        b = row['box_three_world_m']
        lo = np.array([b['x'][0] - 8000 - TX, -(b['z'][1] - TZ), b['y'][0] - TY])
        hi = np.array([b['x'][1] - 8000 - TX, -(b['z'][0] - TZ), b['y'][1] - TY])
        inside = np.all((co >= lo - 1e-4) & (co <= hi + 1e-4), axis=1)
        n = 0
        for f in bm.faces:
            if names[f.material_index] in row['materials'] and all(inside[v.index] for v in f.verts):
                kill.append(f)
                n += 1
        per.append((row['what'], n))
    bmesh.ops.delete(bm, geom=list(set(kill)), context='FACES')
    bm.to_mesh(me)
    bm.free()
    me.update()
    print('@@STRIP@@ ' + json.dumps(per))
    return per


def area(name, loc, size, power, col, rot=(0, 0, 0)):
    L = bpy.data.lights.new(name, 'AREA')
    L.shape = 'RECTANGLE'
    L.size, L.size_y = size
    L.energy = power
    L.color = col
    o = bpy.data.objects.new(name, L)
    bpy.context.scene.collection.objects.link(o)
    o.location = loc
    o.rotation_euler = rot
    return o


def preview():
    bpy.ops.wm.open_mainfile(filepath=STATION)
    sc = bpy.context.scene
    for o in list(bpy.data.objects):
        if o.type in ('LIGHT', 'CAMERA'):
            bpy.data.objects.remove(o, do_unlink=True)
    st = bpy.data.objects.get('Station')
    strip_report = strip_station(st) if st and STRIP else []
    sets = [(out, json.load(open(os.path.join(out, 'meshes.json')))) for out in OUTS]
    mats = materials(sets)
    objs = {}
    neon_lights = []
    for (out, data) in sets:
        place = data.get('place', {})
        for part in data['lod0']:
            ob = make_object(part, mats)
            nm = part['name']
            if nm in place:
                x, h, z = place[nm]['pivot_three_m']
                ob.location = bl(x - 8000, h, z)
                ob.rotation_euler = (math.radians(place[nm].get('roll_deg', 0)), 0, math.radians(place[nm]['yaw_blender_deg']))
            else:
                o = part['origin']
                ob.location = Vector((o[0] - TX, o[1] + TZ, o[2] - TY))
            objs[nm] = ob
            # ett farget punktlys per neonfarge i skiltet (Eevee lyser ikke fra emissive flater)
            bpy.context.view_layer.update()
            me = ob.data
            for si, s in enumerate(part['slots']):
                if s in NEONC:
                    cs = [ob.matrix_world @ p.center for p in me.polygons if p.material_index == si]
                    if not cs:
                        continue
                    c = sum(cs, Vector()) / len(cs)
                    fwd = ob.matrix_world.to_3x3() @ Vector((1, 0, 0))
                    L = bpy.data.lights.new('neon', 'POINT')
                    L.color = NEONC.get(s, (1.0, 0.85, 0.6))
                    L.shadow_soft_size = 0.12
                    o2 = bpy.data.objects.new('neon_' + nm + s, L)
                    sc.collection.objects.link(o2)
                    o2.location = c + fwd * (0.30 if 'Clock' in nm else 0.07)   # klokka: ringenes lys midt foran skiva blaaste ut urskiva
                    neon_lights.append((o2, 3.0 if s in NEONC else 5.0))
    # lys
    sun = bpy.data.objects.new('Sun', bpy.data.lights.new('Sun', 'SUN'))
    sc.collection.objects.link(sun)
    sun.rotation_euler = (math.radians(58), 0, math.radians(-62))      # formiddagssol fra oest-soeroest inn paa fronten
    sun.data.angle = math.radians(1.5)
    night_lamps = []
    for (x, z) in ((-19.0, 2068.5), (-19.0, 2072.0), (-19.0, 2075.5), (-22.5, 2068.5), (-22.5, 2072.0), (-22.5, 2075.5), (-25.3, 2069.7), (-25.3, 2074.0)):
        night_lamps.append((area('shop', bl(x, 8.50, z), (0.2, 1.2), 1.0, (1.0, 0.93, 0.80)), 75.0, 28.0))
    for z in (2068.9, 2073.6):
        night_lamps.append((area('front', bl(-16.62, 8.72, z), (0.15, 1.2), 1.0, (1.0, 0.90, 0.72)), 38.0, 0.0))
    for z in (2052.0, 2057.0, 2062.0):
        night_lamps.append((area('canopy', bl(-10.2, 8.70, z), (0.3, 2.4), 1.0, (1.0, 0.95, 0.85)), 320.0, 0.0))
    w = bpy.data.worlds.new('W')
    w.use_nodes = True
    sc.world = w
    bg = w.node_tree.nodes['Background']
    for eng in ('BLENDER_EEVEE', 'BLENDER_EEVEE_NEXT'):
        try:
            sc.render.engine = eng
            break
        except Exception:
            continue
    try:
        sc.eevee.taa_render_samples = 24
    except Exception:
        pass
    sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = 960, 540, 100
    sc.render.film_transparent = False
    sc.view_settings.view_transform = 'Standard'
    sc.view_settings.look = 'None'
    cam = bpy.data.objects.new('Cam', bpy.data.cameras.new('Cam'))
    sc.collection.objects.link(cam)
    sc.camera = cam
    cam.data.clip_start, cam.data.clip_end = 0.05, 400
    raw = os.path.join(OUTS[0], 'preview_raw')
    os.makedirs(raw, exist_ok=True)
    lit_mats = [m for n, m in mats.items() if n in NEONC or n == 'M_SignLit']
    station_emit = []
    for m in bpy.data.materials:
        if m.use_nodes and m.name not in mats:
            b = m.node_tree.nodes.get('Principled BSDF')
            if b and b.inputs['Emission Strength'].default_value > 0:
                station_emit.append((b, b.inputs['Emission Strength'].default_value))
    for (name, eye, look, fov, night) in VIEWS:
        if ONLY and name not in ONLY:
            continue
        bg.inputs['Color'].default_value = (0.010, 0.014, 0.035, 1) if night else (0.45, 0.60, 0.90, 1)
        bg.inputs['Strength'].default_value = 0.6 if night else 1.1
        sun.data.energy = 0.0 if night else 4.2
        sun.hide_render = bool(night)
        for (o, pn, pd) in night_lamps:
            o.data.energy = pn if night else pd
            o.hide_render = o.data.energy <= 0
        for (o, p) in neon_lights:
            o.data.energy = p if night else p * 0.5
        for n_, m in mats.items():
            b = m.node_tree.nodes['Principled BSDF']
            if n_ in NEONC:
                b.inputs['Emission Strength'].default_value = 2.6 if night else 2.0
            elif n_ == 'M_SignLit':
                b.inputs['Emission Strength'].default_value = 0.55 if night else 0.4
        for (b, s0) in station_emit:
            b.inputs['Emission Strength'].default_value = s0 if night else s0 * 0.3
        sc.view_settings.exposure = 0.0 if night else -0.6
        cam.location = bl(*eye)
        dv = bl(*look) - bl(*eye)
        cam.rotation_euler = dv.to_track_quat('-Z', 'Y').to_euler()
        cam.data.sensor_width = 36
        cam.data.lens = 18.0 / math.tan(math.radians(fov) / 2)
        sc.render.filepath = os.path.join(raw, name + '.png')
        t = time.time()
        bpy.ops.render.render(write_still=True)
        print('@@RENDER@@ %s %.1fs' % (name, time.time() - t))
    json.dump(dict(strip=strip_report), open(os.path.join(OUTS[0], 'strip_test.json'), 'w'), indent=1)


try:
    if 'build' in STAGES or 'check' in STAGES:
        build_and_check()
except Exception:
    print('@@FAIL@@ build')
    traceback.print_exc()
try:
    if 'preview' in STAGES:
        preview()
except Exception:
    print('@@FAIL@@ preview')
    traceback.print_exc()
