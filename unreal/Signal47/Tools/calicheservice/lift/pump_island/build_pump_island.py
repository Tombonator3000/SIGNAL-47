# Bygger pumpeoya (MODEL-PLAN punkt 9): oy, pumpe, pistol, slange og oyas utstyr som egne nett.
#   blender -b --factory-startup -P build_pump_island.py -- UTMAPPE [--noao]
# Gir FBX (LOD0 med UCX der det er bedt om, LOD1 i egne filer), ao_<sett>.npy, pump_island.blend, build_report.json og verify_report.json.
# Geometri og UV kommer fra pump_geo.py. Teksturene males utenfor Blender av pump_paint.py (for og etter AO); se run_all.sh.
import bpy, bmesh, json, math, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import numpy as np
import pump_geo as G

argv = sys.argv[sys.argv.index('--') + 1:]
OUT, FLAGS = os.path.abspath(argv[0]), argv[1:]
os.makedirs(OUT, exist_ok=True)
T0 = time.time()
def log(*a): print('[pump %5.1fs]' % (time.time() - T0), *a, flush=True)

for o in list(bpy.data.objects):
    bpy.data.objects.remove(o)
S = G.all_geo()
sc = bpy.context.scene
MATS = {}
for k, s in S.items():
    for n in s['mats']:
        m = bpy.data.materials.new(n)
        m.use_nodes = True
        MATS[n] = (m, k)


def make(g, s):
    verts, faces, uvs, mats = G.mesh_data(g, *s['size'])
    me = bpy.data.meshes.new(g.name)
    me.from_pydata(verts, [], faces)
    for n in s['mats']:
        me.materials.append(MATS[n][0])
    uvl = me.uv_layers.new(name='UVMap')
    uvl.data.foreach_set('uv', [c for f in uvs for uv in f for c in uv])
    me.polygons.foreach_set('material_index', mats)
    me.polygons.foreach_set('use_smooth', [True] * len(me.polygons))
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4], quad_method='BEAUTY', ngon_method='BEAUTY')
    bmesh.ops.triangulate(bm, faces=bm.faces[:], quad_method='FIXED', ngon_method='BEAUTY')
    for e in bm.edges:
        e.smooth = len(e.link_faces) == 2 and e.calc_face_angle(0.0) < math.radians(40)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(g.name, me)
    sc.collection.objects.link(ob)
    mod = ob.modifiers.new('wn', 'WEIGHTED_NORMAL')
    mod.keep_sharp, mod.weight = True, 50
    with bpy.context.temp_override(object=ob, active_object=ob, selected_objects=[ob]):
        bpy.ops.object.modifier_apply(modifier='wn')
    log(g.name, 'tris', len(me.polygons), 'verts', len(me.vertices))
    return ob


OBS, SETOF, park = {}, {}, 0
for k, s in S.items():
    for g in s['geos'] + s['lods']:
        ob = OBS[g.name] = make(g, s)
        SETOF[g.name] = k
        ob['park'] = (park % 6) * 4.0 + 30.0, (park // 6) * 22.0          # hver for seg under baking og i .blend; nullstilles for eksport
        ob.location = (ob['park'][0], ob['park'][1], 0)
        ob.hide_render = g.lod == 1
        park += 1


def hull(name, pts):
    bm = bmesh.new()
    for p in pts:
        bm.verts.new(p)
    bmesh.ops.convex_hull(bm, input=bm.verts[:])
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me); bm.free()
    ob = bpy.data.objects.new(name, me)
    sc.collection.objects.link(ob)
    ob.display_type, ob.hide_render = 'WIRE', True
    return ob


def box_pts(lo, hi):
    return [(x, y, z) for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])]


UCX = {'SM_CalicheLift_Dispenser': [hull('UCX_SM_CalicheLift_Dispenser_01', box_pts(*S['disp']['geos'][0].info['ucx'][0]))],
       'SM_CalicheLift_PumpIsland': [hull('UCX_SM_CalicheLift_PumpIsland_%02d' % (i + 1), h) for i, h in enumerate(S['island']['geos'][0].info['ucx_hulls'])]}

# ---------------------------------------------------------------- AO (halv opplosning, Cycles paa CPU)
if '--noao' not in FLAGS:
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = 24
    sc.cycles.use_denoising = False
    if not sc.world:
        sc.world = bpy.data.worlds.new('w')
    sc.world.light_settings.distance = 0.35
    imgs = {}
    for k, s in S.items():
        W, H = s['size']
        imgs[k] = bpy.data.images.new('ao_' + k, W // 2, H // 2, alpha=False, float_buffer=False)
        imgs[k].colorspace_settings.name = 'Non-Color'
    for n, (m, k) in MATS.items():
        nd = m.node_tree.nodes.new('ShaderNodeTexImage')
        nd.image = imgs[k]
        m.node_tree.nodes.active = nd
    helpers = []
    for name, ob in OBS.items():
        if ob.hide_render or name.startswith(('SM_CalicheLift_PumpNozzle', 'SM_CalicheLift_PumpHose', 'SM_CalicheLift_PumpIsland', 'SM_CalicheLift_TowelBox', 'SM_CalicheLift_SqueegeeBucket')):
            continue
        x, y = ob['park']
        h = hull('tmp_floor_' + name, box_pts((x - 1.5, y - 1.5, -0.2), (x + 1.5, y + 1.5, 0.0)))    # det de staar paa
        h.hide_render = False
        helpers.append(h)
    first = set()
    for name, ob in OBS.items():
        if ob.hide_render:
            continue
        k = SETOF[name]
        t = time.time()
        for o in bpy.data.objects:
            o.select_set(o is ob)
        bpy.context.view_layer.objects.active = ob
        bpy.ops.object.bake(type='AO', margin=6, use_clear=k not in first)
        first.add(k)
        log('AO bakt', name, '%.1f s' % (time.time() - t))
    for k, im in imgs.items():
        a = np.empty(im.size[0] * im.size[1] * 4, np.float32)
        im.pixels.foreach_get(a)
        a = a.reshape(im.size[1], im.size[0], 4)[..., 0].copy()
        if k == 'island':
            a = np.maximum(a, 0.55)        # oya bakes alene: ingen falsk skygge der pumper og stolper ikke staar
        np.save(os.path.join(OUT, 'ao_%s.npy' % k), a)
    for h in helpers:
        bpy.data.objects.remove(h)
    for n, (m, k) in MATS.items():
        for nd in [x for x in m.node_tree.nodes if x.type == 'TEX_IMAGE']:
            m.node_tree.nodes.remove(nd)

# ---------------------------------------------------------------- materialer (teksturene lastes hvis de finnes)
for n, (m, k) in MATS.items():
    nt = m.node_tree
    bsdf = next(x for x in nt.nodes if x.type == 'BSDF_PRINCIPLED')
    base = os.path.join(OUT, S[k]['tex'])
    if not os.path.exists(base + '_BC.png'):
        continue
    def tex(suffix, srgb):
        nd = nt.nodes.new('ShaderNodeTexImage')
        nd.image = bpy.data.images.load(base + suffix, check_existing=True)
        nd.image.colorspace_settings.name = 'sRGB' if srgb else 'Non-Color'
        return nd
    bc = tex('_BC.png', True)
    nt.links.new(bc.outputs[0], bsdf.inputs['Base Color'])
    nt.links.new(tex('_R.png', False).outputs[0], bsdf.inputs['Roughness'])
    nt.links.new(tex('_M.png', False).outputs[0], bsdf.inputs['Metallic'])
    nm = nt.nodes.new('ShaderNodeNormalMap')
    nt.links.new(tex('_N.png', False).outputs[0], nm.inputs['Color'])
    nt.links.new(nm.outputs[0], bsdf.inputs['Normal'])
    if n == 'M_CalicheLift_PumpLit':
        nt.links.new(bc.outputs[0], bsdf.inputs['Emission Color'])
        bsdf.inputs['Emission Strength'].default_value = 1.6

# ---------------------------------------------------------------- eksport (samme kontrakt som prepare_backyard.py)
def export(name, obs):
    for o in bpy.data.objects:
        o.select_set(o in obs)
    bpy.context.view_layer.objects.active = obs[0]
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + '.fbx'), use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE',
                             use_tspace=True, path_mode='AUTO', bake_anim=False)


def uv_overlap(me, R=2048):
    me.calc_loop_triangles()
    uv = np.empty(len(me.loops) * 2, np.float32)
    me.uv_layers[0].data.foreach_get('uv', uv)
    uv = uv.reshape(-1, 2)
    cnt = np.zeros((R, R), np.uint8)
    for t in me.loop_triangles:
        a, b, c = (uv[i] * R for i in t.loops)
        x0, x1 = int(max(min(a[0], b[0], c[0]), 0)), int(min(max(a[0], b[0], c[0]) + 1, R))
        y0, y1 = int(max(min(a[1], b[1], c[1]), 0)), int(min(max(a[1], b[1], c[1]) + 1, R))
        d = (b[1] - c[1]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[1] - c[1])
        if x1 <= x0 or y1 <= y0 or abs(d) < 1e-9:
            continue
        yy, xx = np.mgrid[y0:y1, x0:x1] + 0.5
        w0 = ((b[1] - c[1]) * (xx - c[0]) + (c[0] - b[0]) * (yy - c[1])) / d
        w1 = ((c[1] - a[1]) * (xx - c[0]) + (a[0] - c[0]) * (yy - c[1])) / d
        cnt[y0:y1, x0:x1] += ((w0 > 1e-3) & (w1 > 1e-3) & (1 - w0 - w1 > 1e-3))
    return cnt, [float(uv.min()), float(uv.max())]


report = {'fbx': {}, 'sets': {k: {'texture': s['tex'], 'size': list(s['size']), 'px_per_m': round(s['base'] * s['f'], 1), 'charts': len(s['charts'])} for k, s in S.items()}}
covers = {}
for name, ob in OBS.items():
    ob.location = (0, 0, 0)
    bpy.context.view_layer.update()
    export(name, [ob] + UCX.get(name, []))
    pts = np.array([v.co[:] for v in ob.data.vertices])
    r = {'tris': len(ob.data.polygons), 'verts': len(ob.data.vertices), 'min_m': pts.min(0).round(4).tolist(), 'max_m': pts.max(0).round(4).tolist(),
         'materials': [m.name for m in ob.data.materials], 'ucx': [u.name for u in UCX.get(name, [])]}
    if not name.endswith('_LOD1'):
        cnt, rng = uv_overlap(ob.data)
        r['uv_range'] = rng
        r['uv_self_overlap_px_at_2048'] = int((cnt > 1).sum())
        k = SETOF[name]
        covers[k] = covers.get(k, 0) + (cnt > 0).astype(np.uint8)
    report['fbx'][name] = r
    ob.location = (ob['park'][0], ob['park'][1], 0)
for k, c in covers.items():
    report['sets'][k]['uv_overlap_between_meshes_px_at_2048'] = int((c > 1).sum())
    report['sets'][k]['uv_covered_share'] = round(float((c > 0).mean()), 3)
json.dump(report, open(os.path.join(OUT, 'build_report.json'), 'w'), indent=1)

# les en FBX tilbake: enhet og akser
before = set(bpy.data.objects)
bpy.ops.import_scene.fbx(filepath=os.path.join(OUT, 'SM_CalicheLift_Dispenser.fbx'))
bpy.context.view_layer.update()
back = {}
for o in set(bpy.data.objects) - before:
    if o.type == 'MESH':
        me = o.data
        me.calc_loop_triangles()
        P = np.array([(o.matrix_world @ v.co)[:] for v in me.vertices])
        back[o.name] = {'tris': len(me.loop_triangles), 'min_m': P.min(0).round(4).tolist(), 'max_m': P.max(0).round(4).tolist()}
    bpy.data.objects.remove(o)
json.dump(back, open(os.path.join(OUT, 'verify_report.json'), 'w'), indent=1)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'pump_island.blend'))
log('@@BUILD@@', json.dumps(report))
log('@@BACK@@', json.dumps(back))
