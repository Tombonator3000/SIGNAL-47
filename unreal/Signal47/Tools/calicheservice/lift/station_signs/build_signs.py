"""Station signs (Caliche model lift): the Blender part. Meshes from signs_geo.py, materials from the painted maps
(signs_paint.py must have run into OUTDIR first), FBX out (LOD0 with UCX where a sign collides, LOD1 and the pole's LOD2
in files of their own, one small FBX per numeral and letter tile), every main file read back and measured, the .blend
with the signs standing at their places, and the previews.

  blender -b --factory-startup -P build_signs.py -- OUTDIR [--preview DIR] [--views a,b,...] [--no-export]

Never outside the queue (q.py) and never without BLENDER_OK: see README.md.
"""
import bpy, bmesh, sys, os, json, math, time
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import signs_spec as SP
import signs_geo as G

T0 = time.time()
ARGV = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
OUT = os.path.abspath(ARGV[0]) if ARGV else '/tmp/station_signs'
PREVIEW = os.path.abspath(ARGV[ARGV.index('--preview') + 1]) if '--preview' in ARGV else None
VIEWS = ARGV[ARGV.index('--views') + 1].split(',') if '--views' in ARGV else None
EXPORT = '--no-export' not in ARGV
SETS = {SP.M_POLE: 'StationSignPole', SP.M_FACE: 'StationSignPole', SP.M_PRICE: 'StationSignPole', SP.M_READ: 'StationSignPole',
        SP.M_BULB_A: 'StationSignPole', SP.M_BULB_B: 'StationSignPole', SP.M_DIGIT: 'SignDigits', SP.M_LETTER: 'SignLetters',
        SP.M_FASCIA: 'StationSignFascia', SP.M_GOOSE: 'StationSignFascia', SP.M_SMALL: 'StationSignSmall'}
GLOW = {SP.M_FACE: 2.2, SP.M_PRICE: 1.9, SP.M_READ: 1.9, SP.M_DIGIT: 1.9, SP.M_LETTER: 1.9, SP.M_BULB_A: 9.0, SP.M_BULB_B: 1.2, SP.M_GOOSE: 14.0}
SIZES = {'StationSignPole': (4096, 4096), 'StationSignFascia': (2048, 2048), 'StationSignSmall': (2048, 2048)}
BUDGET = {'pole': 15000, 'rest': 12000}


def log(*a):
    print('SIGNS %6.1f s ' % (time.time() - T0), *a, flush=True)


def image(set_name, key):
    path = os.path.join(OUT, 'T_CalicheLift_%s_%s.png' % (set_name, key))
    assert os.path.exists(path), 'run signs_paint.py first: ' + path
    im = bpy.data.images.load(path, check_existing=True)
    im.colorspace_settings.name = 'sRGB' if key == 'BC' else 'Non-Color'
    return im


def pbr(name):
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
    if name in GLOW:
        nt.links.new(bc.outputs['Color'], b.inputs['Emission Color'])
        b.inputs['Emission Strength'].default_value = GLOW[name]
        m['glow'] = GLOW[name]
    return m


def only(*obs):
    for o in bpy.context.scene.objects:
        o.select_set(o in obs)
    bpy.context.view_layer.objects.active = obs[0]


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
        if len(set(vs)) != len(vs):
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
        e.smooth = not (len(e.link_faces) == 2 and e.calc_face_angle(0.0) > math.radians(40))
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


def uv_overlap(ob, size, pick):
    """Texels covered by more than one of the picked triangles."""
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


def in_region(A, keys):
    """A picker: polygons whose UVs all lie inside one of the named regions of atlas A."""
    boxes = []
    for k in keys:
        r = A.regions[k]
        boxes.append((r['x'] / A.W, 1 - (r['y'] + r['h_px']) / A.H, (r['x'] + r['w_px']) / A.W, 1 - r['y'] / A.H))

    def pick_for(ob):
        uv = ob.data.uv_layers.active.data

        def pick(p):
            us = [uv[l].uv for l in p.loop_indices]
            return any(all(b[0] - 1e-4 <= u.x <= b[2] + 1e-4 and b[1] - 1e-4 <= u.y <= b[3] + 1e-4 for u in us) for b in boxes)
        return pick
    return pick_for


def station_frame(tw):
    """three-world -> the .blend's frame (the gas station's pivot, Blender axes)."""
    return (tw[0] - SP.STATION_AT[0], SP.STATION_AT[2] - tw[2], tw[1] - SP.STATION_AT[1])


def main():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    sc = bpy.context.scene
    sc.unit_settings.system = 'METRIC'
    sc.unit_settings.scale_length = 1.0
    mats = {name: pbr(name) for name in SETS}
    obs, report = {}, {'seed': SP.SEED, 'meshes': {}, 'lod1': {}, 'lod2': {}, 'dropped_faces': {}}
    for lod in (0, 1, 2):
        for name, M in G.build(lod).items():
            ob, lost = to_object(M, mats)
            obs[name] = ob
            if lost:
                report['dropped_faces'][name] = lost
    tiles = {}
    for name, M in G.glyph_tiles().items():
        tiles[name], _ = to_object(M, mats)
    boxes = {mesh: [ucx(*b) for b in rows] for mesh, rows in G.ucx().items()}
    log('meshes', len(obs), 'tiles', len(tiles))

    for name, ob in obs.items():
        m = measure(ob)
        extra = boxes.get(name, [])
        if EXPORT:
            m['fbx'] = os.path.basename(export(name, [ob] + extra))
        if extra:
            m['ucx'] = [b.name for b in extra]
        key = 'lod2' if name.endswith('_LOD2') else 'lod1' if name.endswith('_LOD1') else 'meshes'
        report[key][name] = m
        log(name, m['tris'], 'tris', m['slots'])
    report['tiles'] = {}
    for name, ob in tiles.items():
        m = measure(ob)
        if EXPORT:
            m['fbx'] = os.path.basename(export(name, [ob]))
        report['tiles'][name] = {'tris': m['tris'], 'size_m': m['size_m'], 'slots': m['slots'], 'uv_min': m['uv_min'], 'uv_max': m['uv_max']}
    pole = report['meshes']['SM_CalicheLift_SignPole']['tris']
    rest = sum(v['tris'] for k, v in report['meshes'].items() if k != 'SM_CalicheLift_SignPole')
    report['budget'] = {'pole_lod0': pole, 'pole_max': BUDGET['pole'], 'rest_lod0_unique_meshes': rest, 'rest_max': BUDGET['rest'],
                        'one_tile': 10, 'in_budget': pole <= BUDGET['pole'] and rest <= BUDGET['rest']}

    # UV overlap where the atlas is meant to be unique (the trims are shared by plan)
    P = obs['SM_CalicheLift_SignPole']
    unique_pole = ['ovalA', 'ovalB', 'priceA', 'priceB', 'readA', 'readB', 'arrowA', 'arrowB', 'pole_low', 'pole_high', 'pier_side', 'band_oval', 'price_edge', 'read_edge', 'flange']
    report['uv_overlap'] = {'pole sign, unique regions': uv_overlap(P, SIZES['StationSignPole'], in_region(G.POLE, unique_pole)(P)),
                            'fascia board fronts': uv_overlap(obs['SM_CalicheLift_SignFascia'], SIZES['StationSignFascia'], in_region(G.FASCIA, ['board0', 'board1', 'board2'])(obs['SM_CalicheLift_SignFascia'])),
                            'note': 'double-faced small signs show one painted region on both faces; bolts, straps, frames, posts and conduit use shared trim regions'}
    log('overlap', json.dumps(report['uv_overlap']['pole sign, unique regions']))

    if EXPORT:
        back = {}
        for name, ob in obs.items():
            before = set(bpy.data.objects)
            bpy.ops.import_scene.fbx(filepath=os.path.join(OUT, name + '.fbx'))
            new = [o for o in bpy.data.objects if o not in before]
            bpy.context.view_layer.update()
            meshes = [o for o in new if not o.name.startswith('UCX')]
            assert len(meshes) == 1, [o.name for o in new]
            m = measure(meshes[0])
            want = report['lod2' if name.endswith('_LOD2') else 'lod1' if name.endswith('_LOD1') else 'meshes'][name]
            same = m['tris'] == want['tris'] and all(abs(a - b) < 2e-4 for a, b in zip(m['min_m'] + m['max_m'], want['min_m'] + want['max_m'])) and m['slots'] == want['slots']
            back[name] = {'tris': m['tris'], 'ucx': sorted(o.name.split('.')[0] for o in new if o.name.startswith('UCX')), 'same_as_built': same}
            for o in new:
                bpy.data.objects.remove(o)
        report['fbx_read_back'] = back
        report['fbx_read_back_all_same'] = all(m['same_as_built'] for m in back.values())
        log('read back', report['fbx_read_back_all_same'])

    # the signs at their places, in the gas station's own frame (so Tom's station can be put beside them)
    asm = bpy.data.collections.new('assembly')
    sc.collection.children.link(asm)
    parts = bpy.data.collections.new('parts')
    sc.collection.children.link(parts)
    for ob in list(obs.values()) + list(tiles.values()) + [b for rows in boxes.values() for b in rows]:
        sc.collection.objects.unlink(ob)
        parts.objects.link(ob)
    parts.hide_render = True
    parts.hide_viewport = True

    def inst(mesh_ob, at_tw, yaw, name):
        o = bpy.data.objects.new(name, mesh_ob.data)
        o.location = station_frame(at_tw)
        o.rotation_euler = (0, 0, math.radians(yaw))
        asm.objects.link(o)
        return o
    for pl in SP.PLACEMENTS:
        inst(obs[pl['mesh']], pl['at'], pl['yaw'], 'at_' + pl['id'].replace(' ', '_'))
    for kind, side, row, col, local, yaw, ch in G.tile_places():
        mesh = tiles['SM_CalicheLift_Sign%s_%s' % ('Digit' if kind == 'digit' else 'Letter', SP.glyph_name(ch))]
        if ch == ' ' and kind == 'letter':
            continue
        inst(mesh, SP.place(local, SP.POLE_AT, 0), yaw, 'tile_%s_%s_%d_%d' % (kind, side, row, col))
    report['seconds_build'] = round(time.time() - T0, 1)
    with open(os.path.join(OUT, 'build_report.json'), 'w') as fh:
        json.dump(report, fh, indent=1)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'station_signs.blend'))
    log('saved', json.dumps(report['budget']))
    if PREVIEW:
        import preview_signs
        preview_signs.render_all(PREVIEW, VIEWS, log, OUT)
    log('DONE')


main()
