# Bygger kassedisken og godterireolen til Caliche-butikken (SM_CalicheLift_Counter, SM_CalicheLift_CandyRack).
#   blender -b --factory-startup -P build_counter.py -- UTMAPPE [--noao] [--nopaint]
# Gir FBX (LOD0 med UCX, LOD1), teksturer (BC, N, R, M), .blend og build_report.json i UTMAPPE.
# Geometri og UV kommer fra counter_geo.py, malingen fra counter_paint.py. AO bakes her (Cycles, CPU).
import bpy, bmesh, json, math, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import numpy as np
import counter_geo as CG
import counter_paint as CP

argv = sys.argv[sys.argv.index('--') + 1:]
OUT, FLAGS = os.path.abspath(argv[0]), argv[1:]
os.makedirs(OUT, exist_ok=True)
T0 = time.time()
def log(*a): print('[counter %5.1fs]' % (time.time() - T0), *a, flush=True)

for o in list(bpy.data.objects):
    bpy.data.objects.remove(o)
G = CG.all_geo()
SLOTS = {'counter': [CG.MW, CG.MT, CG.MK], 'rack': ['M_CalicheLift_CandyRack']}
MAT_ATLAS = {CG.MW: 'body', CG.MT: 'top', CG.MK: 'body', 'M_CalicheLift_CandyRack': 'rack'}


def material(name):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    return m
MATS = {n: material(n) for n in MAT_ATLAS}


def make(key):
    geo = G[key]
    verts, faces, uvs, mats, tris = CG.mesh_data(geo)
    me = bpy.data.meshes.new(geo.name)
    me.from_pydata(verts, [], faces)
    slots = SLOTS[key.split('_')[0]]
    for n in slots:
        me.materials.append(MATS[n])
    uvl = me.uv_layers.new(name='UVMap')
    flat = [c for f in uvs for uv in f for c in uv]
    uvl.data.foreach_set('uv', flat)
    me.polygons.foreach_set('material_index', [slots.index(m) for m in mats])
    me.polygons.foreach_set('use_smooth', [True] * len(me.polygons))
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4], quad_method='BEAUTY', ngon_method='BEAUTY')
    bmesh.ops.triangulate(bm, faces=bm.faces[:], quad_method='FIXED', ngon_method='BEAUTY')
    for e in bm.edges:
        e.smooth = len(e.link_faces) == 2 and e.calc_face_angle(0.0) < math.radians(38)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(geo.name, me)
    bpy.context.scene.collection.objects.link(ob)
    mod = ob.modifiers.new('wn', 'WEIGHTED_NORMAL')
    mod.keep_sharp, mod.weight = True, 50
    with bpy.context.temp_override(object=ob, active_object=ob, selected_objects=[ob]):
        bpy.ops.object.modifier_apply(modifier='wn')
    log(geo.name, 'tris', len(me.polygons), 'verts', len(me.vertices))
    return ob
OBS = {k: make(k) for k in ('counter', 'counter_lod1', 'rack', 'rack_lod1')}
OBS['rack'].location.x = OBS['rack_lod1'].location.x = 6.0        # til side under baking og i .blend; nullstilles for eksport
OBS['counter_lod1'].hide_render = OBS['rack_lod1'].hide_render = True


def ucx(name, x0, x1, y0, y1, z0, z1):
    me = bpy.data.meshes.new(name)
    v = [(x, y, z) for x in (x0, x1) for y in (y0, y1) for z in (z0, z1)]
    me.from_pydata(v, [], [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)])
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    ob.display_type, ob.hide_render = 'WIRE', True
    return ob
UCX = [ucx('UCX_SM_CalicheLift_Counter_01', CG.XW - 0.03, CG.XA + 0.02, CG.YE - 0.03, CG.YN + 0.03, 0, CG.TOP),
       ucx('UCX_SM_CalicheLift_Counter_02', CG.XA + 0.02, CG.XWALL, CG.YA - 0.02, CG.YN + 0.03, 0, CG.TOP)]

# ---------------------------------------------------------------- AO-baking (halv opplosning, CPU)
sc = bpy.context.scene
if '--noao' not in FLAGS:
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = 96
    if not sc.world:
        sc.world = bpy.data.worlds.new('w')
    sc.world.light_settings.distance = 0.30          # bare naer skygge; rommets lys er spillets sak
    sc.cycles.use_denoising = False
    sc.render.threads_mode = 'AUTO'
    helpers = [ucx('tmp_floor', -4, 9, -5, 5, -0.2, 0.0), ucx('tmp_wall', CG.XWALL, CG.XWALL + 0.2, -5, 5, 0, 3)]
    for h in helpers:
        h.hide_render = False
    imgs = {}
    for at, (W, H) in CG.ATLAS.items():
        imgs[at] = bpy.data.images.new('ao_' + at, W // 2, H // 2, alpha=False, float_buffer=False)
        imgs[at].colorspace_settings.name = 'Non-Color'
    for n, m in MATS.items():
        nd = m.node_tree.nodes.new('ShaderNodeTexImage')
        nd.image = imgs[MAT_ATLAS[n]]
        m.node_tree.nodes.active = nd
    for key in ('counter', 'rack'):
        ob = OBS[key]
        t = time.time()
        for o in bpy.data.objects:
            o.select_set(o is ob)
        bpy.context.view_layer.objects.active = ob
        bpy.ops.object.bake(type='AO', margin=6, use_clear=True)
        log('AO bakt', key, '%.1f s' % (time.time() - t))
    for at, im in imgs.items():
        a = np.empty(im.size[0] * im.size[1] * 4, np.float32)
        im.pixels.foreach_get(a)
        np.save(os.path.join(OUT, 'ao_%s.npy' % at), a.reshape(im.size[1], im.size[0], 4)[..., 0].copy())
    for h in helpers:
        bpy.data.objects.remove(h)

# ---------------------------------------------------------------- maling og materialer
if '--nopaint' not in FLAGS:
    CP.paint_all(G, OUT, log=log)
for n, m in MATS.items():
    nt = m.node_tree
    for nd in [x for x in nt.nodes if x.type == 'TEX_IMAGE']:
        nt.nodes.remove(nd)
    bsdf = next(x for x in nt.nodes if x.type == 'BSDF_PRINCIPLED')
    base = os.path.join(OUT, CP.NAMES[MAT_ATLAS[n]])
    def tex(suffix, srgb):
        nd = nt.nodes.new('ShaderNodeTexImage')
        nd.image = bpy.data.images.load(base + suffix, check_existing=True)
        nd.image.colorspace_settings.name = 'sRGB' if srgb else 'Non-Color'
        return nd
    nt.links.new(tex('_BC.png', True).outputs[0], bsdf.inputs['Base Color'])
    nt.links.new(tex('_R.png', False).outputs[0], bsdf.inputs['Roughness'])
    nt.links.new(tex('_M.png', False).outputs[0], bsdf.inputs['Metallic'])
    nm = nt.nodes.new('ShaderNodeNormalMap')
    nt.links.new(tex('_N.png', False).outputs[0], nm.inputs['Color'])
    nt.links.new(nm.outputs[0], bsdf.inputs['Normal'])

# ---------------------------------------------------------------- eksport (samme kontrakt som prepare_backyard.py)
def export(name, obs):
    for o in bpy.data.objects:
        o.select_set(o in obs)
    bpy.context.view_layer.objects.active = obs[0]
    path = os.path.join(OUT, name + '.fbx')
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE',
                             use_tspace=True, path_mode='AUTO')
    return path
OBS['rack'].location.x = OBS['rack_lod1'].location.x = 0.0
bpy.context.view_layer.update()
# LOD1 ligger i egne filer (<navn>_LOD1.fbx) og legges inn med import_recipe.import_lod_same_frame
report = {'fbx': {}, 'density_px_per_m': {'top': 1024 * G['f_top'], 'body_A': 1024 * G['f_body'], 'body_C': 1024 * .85 * G['f_body'],
                                          'body_H': 1024 * .38 * G['f_body'], 'body_B': 1024 * .5 * G['f_body'], 'nosing': 1024.0, 'rack': 1024 * G['f_rack']}}
for key, extra in (('counter', UCX), ('counter_lod1', []), ('rack', []), ('rack_lod1', [])):
    ob = OBS[key]
    export(ob.name, [ob] + extra)
    bb = [ob.matrix_world @ v.co for v in ob.data.vertices]
    report['fbx'][ob.name] = {'tris': len(ob.data.polygons), 'verts': len(ob.data.vertices),
                              'min': [round(min(p[i] for p in bb), 4) for i in range(3)], 'max': [round(max(p[i] for p in bb), 4) for i in range(3)]}
OBS['rack'].location.x = OBS['rack_lod1'].location.x = 6.0
json.dump(report, open(os.path.join(OUT, 'build_report.json'), 'w'), indent=1)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'counter.blend'))
log('ferdig', json.dumps(report['fbx']))
