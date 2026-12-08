"""Caliche model lift J: the forecourt canopy. Blender part: meshes from canopy_geo.py, materials from the painted maps
(canopy_paint.py must have run into OUTDIR first), FBX out (LOD0 with UCX for the column, LOD1 in its own file), every
file read back and measured, the .blend with the canopy assembled, and the previews.

  blender -b --factory-startup -P build_canopy.py -- OUTDIR [--preview DIR] [--views a,b,...]

Never outside the queue (q.py) and never without BLENDER_OK during a delivery: see README.md.
"""
import bpy, bmesh, sys, os, json, math, time
import numpy as np
from mathutils import Vector, Matrix

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import canopy_spec as SP
import canopy_geo as G

T0 = time.time()
ARGV = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
OUT = os.path.abspath(ARGV[0]) if ARGV else '/tmp/canopy'
PREVIEW = os.path.abspath(ARGV[ARGV.index('--preview') + 1]) if '--preview' in ARGV else None
VIEWS = ARGV[ARGV.index('--views') + 1].split(',') if '--views' in ARGV else None
SETS = {SP.M_DECK: 'Canopy', SP.M_SIGN: 'Canopy', SP.M_COL: 'CanopyColumn', SP.M_FIX: 'CanopyFixture'}
BUDGET = {'SM_CalicheLift_CanopyDeck': (3000, 6000), 'SM_CalicheLift_CanopyColumn': (300, 600)}


def log(*a):
    print('CANOPY %6.1f s ' % (time.time() - T0), *a, flush=True)


# ------------------------------------------------------------------ materials
def image(set_name, key):
    path = os.path.join(OUT, 'T_CalicheLift_%s_%s.png' % (set_name, key))
    assert os.path.exists(path), 'run canopy_paint.py first: ' + path
    im = bpy.data.images.load(path, check_existing=True)
    im.colorspace_settings.name = 'sRGB' if key == 'BC' else 'Non-Color'
    return im


def pbr(name, glow=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    b = nt.nodes['Principled BSDF']

    def tex(key):
        n = nt.nodes.new('ShaderNodeTexImage')
        n.image = image(SETS[name], key)
        return n
    bc = tex('BC')
    nt.links.new(bc.outputs['Color'], b.inputs['Base Color'])
    nt.links.new(tex('R').outputs['Color'], b.inputs['Roughness'])
    nt.links.new(tex('M').outputs['Color'], b.inputs['Metallic'])
    nm = nt.nodes.new('ShaderNodeNormalMap')
    nt.links.new(tex('N').outputs['Color'], nm.inputs['Color'])
    nt.links.new(nm.outputs['Normal'], b.inputs['Normal'])
    if glow:
        nt.links.new(bc.outputs['Color'], b.inputs['Emission Color'])
        b.inputs['Emission Strength'].default_value = glow
    return m


def tube_material(name, colour, emit, strength):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*colour, 1)
    b.inputs['Roughness'].default_value = 0.3
    b.inputs['Emission Color'].default_value = (*emit, 1)
    b.inputs['Emission Strength'].default_value = strength
    return m


def materials():
    warm = (1.0, 0.84, 0.60)            # town.json gasCanopyTubes emissive_tint over the source's cold white
    mats = {SP.M_DECK: pbr(SP.M_DECK), SP.M_SIGN: pbr(SP.M_SIGN, 3.0), SP.M_COL: pbr(SP.M_COL), SP.M_FIX: pbr(SP.M_FIX)}
    # the game's own glow materials (gas_station.py): only stand-ins here, the FBX carries their names as slots
    for name, col, k in (('M_TubeLens', (0.93, 0.95, 1.0), 14.0), ('M_TubeFlicker', (0.93, 0.95, 1.0), 9.0), ('M_TubeDead', (0.72, 0.74, 0.77), 0.25),
                         ('M_TubeBody', (0.91, 0.89, 0.8), 2.6), ('M_TubeFlickerBody', (0.91, 0.89, 0.8), 1.7), ('M_TubeDeadBody', (0.69, 0.67, 0.6), 0.5)):
        mats[name] = tube_material(name, col, warm, k)
    return mats


# ------------------------------------------------------------------ meshes
def to_object(M, mats):
    bm = bmesh.new()
    uvl = bm.loops.layers.uv.new('UVMap')
    verts, lost = {}, 0
    for pts, uvs, slot in M.faces:
        vs = []
        for p in pts:
            key = (round(p[0], 5), round(p[1], 5), round(p[2], 5))
            if key not in verts:
                verts[key] = bm.verts.new(p)
            vs.append(verts[key])
        if len(set(vs)) < 3:
            lost += 1
            continue
        if len(set(vs)) != len(vs):                       # a corner pinched shut: drop the repeat
            keep = [(v, u) for i, (v, u) in enumerate(zip(vs, uvs)) if v is not vs[i - 1]]
            vs, uvs = [k[0] for k in keep], [k[1] for k in keep]
        try:
            f = bm.faces.new(vs)
        except ValueError:
            lost += 1
            continue
        for loop, uv in zip(f.loops, uvs):
            loop[uvl].uv = uv
        f.material_index = slot
        f.smooth = True
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    bm.normal_update()
    for e in bm.edges:
        e.smooth = not (len(e.link_faces) == 2 and e.calc_face_angle(0.0) > math.radians(42))
    me = bpy.data.meshes.new(M.name)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(M.name, me)
    bpy.context.scene.collection.objects.link(ob)
    for s in M.slots:
        me.materials.append(mats[s])
    only(ob)
    mod = ob.modifiers.new('wn', 'WEIGHTED_NORMAL')
    mod.keep_sharp = True
    mod.weight = 50
    bpy.ops.object.modifier_apply(modifier=mod.name)
    return ob, lost


def only(*obs):
    for o in bpy.context.scene.objects:
        o.select_set(o in obs)
    bpy.context.view_layer.objects.active = obs[0]


def ucx(name, lo, hi):
    me = bpy.data.meshes.new(name)
    v = [(x, y, z) for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])]
    me.from_pydata(v, [], [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)])
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    ob.display_type, ob.hide_render = 'WIRE', True
    return ob


def export(name, obs):
    only(*obs)
    path = os.path.join(OUT, name + '.fbx')
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE',
                             use_tspace=True, path_mode='AUTO')
    return path


def measure(ob):
    me = ob.data
    cos = [ob.matrix_world @ v.co for v in me.vertices]
    lo = [min(c[k] for c in cos) for k in range(3)]
    hi = [max(c[k] for c in cos) for k in range(3)]
    uv = me.uv_layers.active.data
    us = np.array([d.uv[:] for d in uv]) if len(uv) else np.zeros((1, 2))
    per = {}
    for p in me.polygons:
        per[p.material_index] = per.get(p.material_index, 0) + len(p.vertices) - 2
    names = [s.material.name.split('.')[0] if s.material else None for s in ob.material_slots]
    return {'tris': sum(len(p.vertices) - 2 for p in me.polygons), 'verts': len(me.vertices),
            'min_m': [round(v, 4) for v in lo], 'max_m': [round(v, 4) for v in hi], 'size_m': [round(hi[k] - lo[k], 4) for k in range(3)],
            'slots': names, 'tris_per_slot': {names[k]: v for k, v in sorted(per.items())},
            'uv_min': [round(float(v), 4) for v in us.min(0)], 'uv_max': [round(float(v), 4) for v in us.max(0)]}


def density(ob, slot, size_px, pick):
    """Mean px per metre over the faces of `slot` that pick(polygon) takes."""
    me = ob.data
    uv = me.uv_layers.active.data
    ua = wa = 0.0
    for p in me.polygons:
        if p.material_index != slot or not pick(p):
            continue
        t = [uv[l].uv for l in p.loop_indices]
        ua += 0.5 * abs(sum(t[k].x * t[(k + 1) % len(t)].y - t[(k + 1) % len(t)].x * t[k].y for k in range(len(t)))) * size_px[0] * size_px[1]
        wa += p.area
    return round(math.sqrt(ua / wa), 1) if wa > 0 and ua > 0 else None


def uv_overlap(ob, size, pick):
    """Texels covered by more than one of the picked triangles (the unique parts of an atlas must not overlap)."""
    me = ob.data
    uv = me.uv_layers.active.data
    W, H = size
    cnt = np.zeros((H, W), np.uint16)
    for p in me.polygons:
        if not pick(p):
            continue
        t = np.array([uv[l].uv[:] for l in p.loop_indices], np.float64) * (W, H)
        a, b, c = t[0], t[1], t[2]
        x0, x1 = int(max(0, math.floor(t[:, 0].min()))), int(min(W - 1, math.ceil(t[:, 0].max())))
        y0, y1 = int(max(0, math.floor(t[:, 1].min()))), int(min(H - 1, math.ceil(t[:, 1].max())))
        d = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1])
        if x1 < x0 or y1 < y0 or abs(d) < 1e-9:
            continue
        X, Y = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
        w1 = ((X - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (Y - a[1])) / d
        w2 = ((b[0] - a[0]) * (Y - a[1]) - (X - a[0]) * (b[1] - a[1])) / d
        cnt[y0:y1 + 1, x0:x1 + 1] += ((w1 > 0.02) & (w2 > 0.02) & (w1 + w2 < 0.98)).astype(np.uint16)
    return {'overlap_texels': int((cnt > 1).sum()), 'covered_texels': int((cnt > 0).sum())}


# ------------------------------------------------------------------ build
def main():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    sc = bpy.context.scene
    sc.unit_settings.system = 'METRIC'
    sc.unit_settings.scale_length = 1.0
    mats = materials()
    obs, report = {}, {'seed': SP.SEED, 'meshes': {}, 'lod1': {}, 'dropped_faces': {}}
    for lod in (0, 1):
        for name, M in G.build(lod).items():
            ob, lost = to_object(M, mats)
            obs[name] = ob
            if lost:
                report['dropped_faces'][name] = lost
    boxes = [ucx(*b) for b in G.column_ucx()]
    log('meshes', len(obs))

    atl = {'Canopy': (4096, 4096), 'CanopyColumn': (2048, 2048), 'CanopyFixture': (2048, 512)}
    for name, ob in obs.items():
        m = measure(ob)
        base = name.replace('_LOD1', '')
        extra = boxes if name == 'SM_CalicheLift_CanopyColumn' else []
        m['fbx'] = os.path.basename(export(name, [ob] + extra))
        if extra:
            m['ucx'] = [b.name for b in boxes]
        (report['lod1'] if name.endswith('_LOD1') else report['meshes'])[name] = m
        log(name, m['tris'], 'tris', m['slots'])
    for name, (lo, hi) in BUDGET.items():
        t = report['meshes'][name]['tris']
        report['meshes'][name]['budget'] = [lo, hi]
        report['meshes'][name]['in_budget'] = lo <= t <= hi
    fx = report['meshes']['SM_CalicheLift_CanopyFixture']['tris'] + report['meshes']['SM_CalicheLift_CanopyLamp']['tris']
    report['fixture_with_lens_tris'] = fx
    report['fixture_in_budget'] = 300 <= fx <= 800

    # densities, measured on the meshes
    d = obs['SM_CalicheLift_CanopyDeck']
    c = obs['SM_CalicheLift_CanopyColumn']
    f = obs['SM_CalicheLift_CanopyFixture']
    report['density_px_per_m'] = {
        'soffit (faces looking down in the soffit plane)': density(d, 0, atl['Canopy'], lambda p: p.normal.z < -0.9 and abs(p.center.z) < 0.02 and abs(p.center.x) < 3.85 and abs(p.center.y) < 9.3),
        'fascia (outer faces)': density(d, 0, atl['Canopy'], lambda p: abs(p.normal.z) < 0.2 and (abs(p.center.x) > 3.99 or abs(p.center.y) > 9.44) and p.center.z < 0.69),
        'roof': density(d, 0, atl['Canopy'], lambda p: p.normal.z > 0.9 and p.center.z > 0.3 and p.center.z < 0.6),
        'column below 1.3 m': density(c, 0, atl['CanopyColumn'], lambda p: abs(p.normal.z) < 0.2 and 0.1 < p.center.z < 1.3),
        'column above 1.3 m': density(c, 0, atl['CanopyColumn'], lambda p: abs(p.normal.z) < 0.2 and p.center.z > 1.3),
        'fixture sides': density(f, 0, atl['CanopyFixture'], lambda p: abs(p.normal.x) > 0.9 and p.center.z > -0.08),
    }
    # overlap where the atlas is meant to be unique: the column, the fixture's housing, the fascia's own faces per span
    report['uv_overlap'] = {
        'column shaft': uv_overlap(c, atl['CanopyColumn'], lambda p: abs(p.normal.z) < 0.2 and p.center.z > 0.1 and max(abs(p.center.x), abs(p.center.y)) < 0.181),
        'fixture housing (without the dead flies and the latches)': uv_overlap(f, atl['CanopyFixture'], lambda p: p.center.z > -0.107 and max(abs(p.center.x) - 0.165, abs(p.center.y) - 1.21) < 0.012 and p.area > 0.0008),
        'note': 'the deck is a trim sheet by plan: 46 pans share 8 painted pans, the fascia tiles 4 strips, conduit and straps tile',
    }
    log('measured', json.dumps(report['density_px_per_m']))

    # read every exported file back
    back = {}
    for name, ob in obs.items():
        before = set(bpy.data.objects)
        bpy.ops.import_scene.fbx(filepath=os.path.join(OUT, name + '.fbx'))
        new = [o for o in bpy.data.objects if o not in before]
        bpy.context.view_layer.update()
        meshes = [o for o in new if not o.name.startswith('UCX')]
        assert len(meshes) == 1, [o.name for o in new]
        m = measure(meshes[0])
        m['ucx'] = sorted(o.name.split('.')[0] for o in new if o.name.startswith('UCX'))
        want = report['lod1' if name.endswith('_LOD1') else 'meshes'][name]
        m['same_as_built'] = m['tris'] == want['tris'] and all(abs(a - b) < 2e-4 for a, b in zip(m['min_m'] + m['max_m'], want['min_m'] + want['max_m'])) and m['slots'] == want['slots']
        back[name] = m
        for o in new:
            bpy.data.objects.remove(o)
    report['fbx_read_back'] = back
    report['fbx_read_back_all_same'] = all(m['same_as_built'] for m in back.values())
    log('read back', report['fbx_read_back_all_same'])

    # the canopy assembled in the deck's frame, for the .blend and the previews
    asm = bpy.data.collections.new('assembly')
    sc.collection.children.link(asm)
    parts = bpy.data.collections.new('parts')
    sc.collection.children.link(parts)
    for ob in list(obs.values()) + boxes:
        sc.collection.objects.unlink(ob)
        parts.objects.link(ob)
    parts.hide_render = True

    def inst(mesh_name, at, yaw=0.0, name=None):
        o = bpy.data.objects.new(name or mesh_name + '_i', obs[mesh_name].data)
        o.location = at
        o.rotation_euler = (0, 0, math.radians(yaw))
        asm.objects.link(o)
        return o
    inst('SM_CalicheLift_CanopyDeck', (0, 0, 0))
    for col in SP.COLUMNS:
        inst('SM_CalicheLift_CanopyColumn', SP.to_blender(col['town'], SP.DECK_PIVOT_TOWN), col['yaw_blender_deg'])
    for fx_ in SP.FIXTURES:
        at = SP.to_blender(fx_['town'], SP.DECK_PIVOT_TOWN)
        inst('SM_CalicheLift_CanopyFixture', at)
        inst(fx_['lamp'], at)
    report['seconds_build'] = round(time.time() - T0, 1)
    with open(os.path.join(OUT, 'build_report.json'), 'w') as fh:
        json.dump(report, fh, indent=1)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'canopy.blend'))
    log('saved', json.dumps({k: v['tris'] for k, v in report['meshes'].items()}), json.dumps({k: v['tris'] for k, v in report['lod1'].items()}))
    if PREVIEW:
        import preview_canopy
        preview_canopy.render_all(PREVIEW, VIEWS, log)
    log('DONE')


main()
