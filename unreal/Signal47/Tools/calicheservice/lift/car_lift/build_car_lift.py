# Bygger bilheisen i verkstedet (Caliche Night Shift): nett, AO, maling, FBX, kontroll og forhandsvisning i ETT Blender-kall.
#   blender -b --factory-startup -P build_car_lift.py -- UTMAPPE [--noao] [--nopreview] [--views a,b] [--nopaint]
# Geometri og UV: lift_geo.py / lift_spec.py. Maling: lift_paint.py (kjores herfra med venv-python, utenfor Blender-prosessens Python).
import bpy, bmesh, json, math, os, subprocess, sys, time
from mathutils import Matrix, Vector
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import numpy as np
import lift_geo as G
import lift_spec as S

argv = sys.argv[sys.argv.index('--') + 1:]
OUT, FLAGS = os.path.abspath(argv[0]), argv[1:]
PREV = os.path.join(HERE, 'preview')
PY = os.path.expanduser('~/scratch-bm/night-20261207/lift/cooler_wall/venv/bin/python')
os.makedirs(OUT, exist_ok=True); os.makedirs(PREV, exist_ok=True)
T0 = time.time()
def log(*a): print('[lift %5.1fs]' % (time.time() - T0), *a, flush=True)

for o in list(bpy.data.objects):
    bpy.data.objects.remove(o)
A = S.all_geo()
sc = bpy.context.scene
MAT = bpy.data.materials.new('M_CalicheLift_CarLift')
MAT.use_nodes = True
TEXBASE = os.path.join(OUT, 'T_CalicheLift_CarLift')


def make(g):
    verts, faces, uvs = G.mesh_data(g)
    me = bpy.data.meshes.new(g.name)
    me.from_pydata(verts, [], faces)
    me.materials.append(MAT)
    uvl = me.uv_layers.new(name='UVMap')
    uvl.data.foreach_set('uv', [c for f in uvs for uv in f for c in uv])
    me.polygons.foreach_set('use_smooth', [True] * len(me.polygons))
    bm = bmesh.new(); bm.from_mesh(me)
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4], quad_method='BEAUTY', ngon_method='BEAUTY')
    bmesh.ops.triangulate(bm, faces=bm.faces[:], quad_method='FIXED', ngon_method='BEAUTY')
    for e in bm.edges:
        e.smooth = len(e.link_faces) == 2 and e.calc_face_angle(0.0) < math.radians(50)
    bm.to_mesh(me); bm.free()
    ob = bpy.data.objects.new(g.name, me)
    sc.collection.objects.link(ob)
    mod = ob.modifiers.new('wn', 'WEIGHTED_NORMAL')
    mod.keep_sharp, mod.weight = True, 50
    with bpy.context.temp_override(object=ob, active_object=ob, selected_objects=[ob]):
        bpy.ops.object.modifier_apply(modifier='wn')
    return ob


OBS = {n: make(g) for n, g in A['geos'].items()}
for n, ob in OBS.items():
    ob.hide_render = True
    log(n, 'tris', len(ob.data.polygons), 'verts', len(ob.data.vertices))
N = S.NAME


def hull(name, lo, hi):
    bm = bmesh.new()
    for p in [(x, y, z) for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])]:
        bm.verts.new(p)
    bmesh.ops.convex_hull(bm, input=bm.verts[:])
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    ob = bpy.data.objects.new(name, me); sc.collection.objects.link(ob)
    ob.display_type, ob.hide_render = 'WIRE', True
    return ob


UCX = {n: [hull('UCX_%s_%02d' % (n, i + 1), lo, hi) for i, (lo, hi) in enumerate(g.ucx)] for n, g in A['geos'].items() if g.ucx}

# ---------------------------------------------------------------- sammenstilling (forekomster med felles nett)
INST = {}


def inst(key, mesh):
    o = bpy.data.objects.new('pv_' + key, OBS[N + mesh].data)
    sc.collection.objects.link(o)
    INST[key] = o
    return o


for col in 'AB':
    for m in ('Column', 'Carriage', 'Ram'):
        inst(m + col, m)
for k in S.pins():
    inst('Arm' + k, 'Arm'); inst('ArmExt' + k, 'ArmExt')
inst('Overhead', 'Overhead'); inst('PowerUnit', 'PowerUnit'); inst('Lever', 'Lever')


def set_state(h=0.0, pose=None, lever=0.0):
    pose = pose or S.pose('home')
    for col, sy, yaw in (('A', 1, 0.0), ('B', -1, math.pi)):
        INST['Column' + col].location = (0, sy * S.COL_Y, 0); INST['Column' + col].rotation_euler = (0, 0, yaw)
        INST['Carriage' + col].location = (0, sy * S.COL_Y, h); INST['Carriage' + col].rotation_euler = (0, 0, yaw)
        INST['Ram' + col].location = (0, sy * S.COL_Y, h * S.RAM_RATIO); INST['Ram' + col].rotation_euler = (0, 0, yaw)
    for k, (px, py) in S.pins().items():
        yaw, ext, pad = pose[k]
        INST['Arm' + k].location = (px, py, h); INST['Arm' + k].rotation_euler = (0, 0, yaw)
        INST['ArmExt' + k].location = (px + ext * math.cos(yaw), py + ext * math.sin(yaw), h); INST['ArmExt' + k].rotation_euler = (0, 0, yaw)
    INST['Lever'].location = S.LEVER_PIVOT; INST['Lever'].rotation_euler = (0, lever, 0)
    bpy.context.view_layer.update()


set_state()
fm = bpy.data.materials.new('pv_floor'); fm.use_nodes = True
fb = next(n for n in fm.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
fb.inputs['Base Color'].default_value = (0.36, 0.35, 0.33, 1); fb.inputs['Roughness'].default_value = 0.8


def plane(name, pts, mat):
    me = bpy.data.meshes.new(name); me.from_pydata(pts, [], [(0, 1, 2, 3)]); me.materials.append(mat)
    o = bpy.data.objects.new(name, me); sc.collection.objects.link(o)
    return o


FLOOR = plane('pv_floor', [(-4.2, -4.78, 0), (5.0, -4.78, 0), (5.0, 4.78, 0), (-4.2, 4.78, 0)], fm)

# ---------------------------------------------------------------- AO (halv opplosning, Cycles paa CPU), hvert nett i sin sammenheng
AOF = os.path.join(OUT, 'ao.npy')
if '--noao' not in FLAGS or not os.path.exists(AOF):
    sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = 16; sc.cycles.use_denoising = False
    if not sc.world:
        sc.world = bpy.data.worlds.new('w')
    sc.world.light_settings.distance = 0.30
    img = bpy.data.images.new('ao', G.TEX // 2, G.TEX // 2, alpha=False)
    img.generated_color = (1, 1, 1, 1)
    img.colorspace_settings.name = 'Non-Color'
    px = np.ones(img.size[0] * img.size[1] * 4, np.float32); img.pixels.foreach_set(px)
    nd = MAT.node_tree.nodes.new('ShaderNodeTexImage'); nd.image = img; MAT.node_tree.nodes.active = nd
    CONTEXT = {'ColumnA': ['pv_floor'], 'CarriageA': ['ColumnA', 'ArmAE', 'ArmAW'], 'RamA': ['ColumnA'], 'ArmAE': ['CarriageA'], 'ArmExtAE': [],
               'Overhead': ['ColumnA', 'ColumnB'], 'PowerUnit': ['ColumnA', 'Lever'], 'Lever': ['PowerUnit']}
    everything = list(INST.values()) + [FLOOR]
    for key, ctx in CONTEXT.items():
        t = time.time()
        tgt = INST[key]
        for o in everything:
            o.hide_render = not (o is tgt or o.name in ['pv_' + c for c in ctx] or o.name in ctx)
            o.select_set(o is tgt)
        bpy.context.view_layer.objects.active = tgt
        bpy.ops.object.bake(type='AO', margin=3, use_clear=False)
        log('AO', key, '%.1f s' % (time.time() - t))
    a = np.empty(img.size[0] * img.size[1] * 4, np.float32); img.pixels.foreach_get(a)
    np.save(AOF, a.reshape(img.size[1], img.size[0], 4)[..., 0].copy())
    MAT.node_tree.nodes.remove(nd)
    for o in everything:
        o.hide_render = False

# ---------------------------------------------------------------- maling (utenfor Blender)
if '--nopaint' not in FLAGS:
    r = subprocess.run([PY, os.path.join(HERE, 'lift_paint.py'), OUT], capture_output=True, text=True)
    log('paint:', (r.stdout + r.stderr).strip()[-400:])

nt = MAT.node_tree
bsdf = next(x for x in nt.nodes if x.type == 'BSDF_PRINCIPLED')
def tex(suffix, srgb):
    nd = nt.nodes.new('ShaderNodeTexImage')
    nd.image = bpy.data.images.load(TEXBASE + suffix, check_existing=True)
    nd.image.colorspace_settings.name = 'sRGB' if srgb else 'Non-Color'
    return nd
if os.path.exists(TEXBASE + '_BC.png'):
    nt.links.new(tex('_BC.png', True).outputs[0], bsdf.inputs['Base Color'])
    nt.links.new(tex('_R.png', False).outputs[0], bsdf.inputs['Roughness'])
    nt.links.new(tex('_M.png', False).outputs[0], bsdf.inputs['Metallic'])
    nm = nt.nodes.new('ShaderNodeNormalMap')
    nt.links.new(tex('_N.png', False).outputs[0], nm.inputs['Color'])
    nt.links.new(nm.outputs[0], bsdf.inputs['Normal'])

# ---------------------------------------------------------------- eksport (samme kontrakt som pumpeoya og prepare_backyard.py)
def export(name, obs):
    for o in bpy.data.objects:
        o.select_set(o in obs)
    bpy.context.view_layer.objects.active = obs[0]
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + '.fbx'), use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE',
                             use_tspace=True, path_mode='AUTO', bake_anim=False)


def uv_cover(me, R=2048):
    me.calc_loop_triangles()
    uv = np.empty(len(me.loops) * 2, np.float32); me.uv_layers[0].data.foreach_get('uv', uv); uv = uv.reshape(-1, 2)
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
        cnt[y0:y1, x0:x1] += ((w0 > 2e-2) & (w1 > 2e-2) & (1 - w0 - w1 > 2e-2))
    return cnt, [float(uv.min()), float(uv.max())]


for o in list(INST.values()) + [FLOOR]:
    o.hide_render = True
report = {'px_per_m': round(A['px_per_m'], 1), 'charts': len(A['charts']), 'fbx': {}}
cover = np.zeros((2048, 2048), np.uint8)
for name, ob in OBS.items():
    export(name, [ob] + UCX.get(name, []))
    pts = np.array([v.co[:] for v in ob.data.vertices])
    r = {'tris': len(ob.data.polygons), 'verts': len(ob.data.vertices), 'min_m': pts.min(0).round(4).tolist(), 'max_m': pts.max(0).round(4).tolist(),
         'materials': [m.name for m in ob.data.materials], 'ucx': [u.name for u in UCX.get(name, [])]}
    cnt, rng = uv_cover(ob.data)
    r['uv_range'] = rng; r['uv_self_overlap_px_at_2048'] = int((cnt > 1).sum())
    if not name.endswith('_LOD1'):
        cover += (cnt > 0).astype(np.uint8)
    report['fbx'][name] = r
report['uv_overlap_between_meshes_px_at_2048'] = int((cover > 1).sum())
report['uv_covered_share'] = round(float((cover > 0).mean()), 3)
json.dump(report, open(os.path.join(OUT, 'build_report.json'), 'w'), indent=1)
log('@@BUILD@@', json.dumps({k: (v['tris'], v['uv_self_overlap_px_at_2048']) for k, v in report['fbx'].items()}), 'mellom nett', report['uv_overlap_between_meshes_px_at_2048'], 'dekning', report['uv_covered_share'])

back = {}
for name in (N + 'Column', N + 'Arm', N + 'PowerUnit_LOD1'):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=os.path.join(OUT, name + '.fbx'))
    bpy.context.view_layer.update()
    for o in set(bpy.data.objects) - before:
        if o.type == 'MESH':
            me = o.data; me.calc_loop_triangles()
            P = np.array([(o.matrix_world @ v.co)[:] for v in me.vertices])
            back[name + ':' + o.name] = {'tris': len(me.loop_triangles), 'min_m': P.min(0).round(4).tolist(), 'max_m': P.max(0).round(4).tolist()}
        bpy.data.objects.remove(o)
json.dump(back, open(os.path.join(OUT, 'verify_report.json'), 'w'), indent=1)
log('@@BACK@@', json.dumps(back))

# ---------------------------------------------------------------- forhandsvisning (Cycles CPU, 960x540, tidsgrense per bilde)
if '--nopreview' not in FLAGS:
    for o in list(INST.values()) + [FLOOR]:
        o.hide_render = False
    wm = bpy.data.materials.new('pv_wall'); wm.use_nodes = True
    wb = next(n for n in wm.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    wb.inputs['Base Color'].default_value = (0.55, 0.52, 0.45, 1); wb.inputs['Roughness'].default_value = 0.9
    cm = bpy.data.materials.new('pv_car'); cm.use_nodes = True
    cb = next(n for n in cm.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    cb.inputs['Base Color'].default_value = (0.25, 0.05, 0.04, 1); cb.inputs['Roughness'].default_value = 0.35
    H = S.CEILING
    plane('pv_wall_w', [(-4.2, -4.78, 0), (-4.2, 4.78, 0), (-4.2, 4.78, H), (-4.2, -4.78, H)], wm)
    plane('pv_wall_n', [(-4.2, 4.78, 0), (5.0, 4.78, 0), (5.0, 4.78, H), (-4.2, 4.78, H)], wm)
    plane('pv_wall_s', [(-4.2, -4.78, 0), (5.0, -4.78, 0), (5.0, -4.78, H), (-4.2, -4.78, H)], wm)
    plane('pv_ceiling', [(-4.2, -4.78, H), (5.0, -4.78, H), (5.0, 4.78, H), (-4.2, 4.78, H)], wm)
    for i, (x, y, w) in enumerate(((0.0, 3.1, 220), (2.2, -2.6, 220), (3.5, 0.5, 120))):
        L = bpy.data.lights.new('pv_l%d' % i, 'AREA'); L.shape = 'RECTANGLE'; L.size, L.size_y = 0.16, 1.2; L.energy = w; L.color = (1.0, 0.93, 0.80)
        o = bpy.data.objects.new('pv_l%d' % i, L); o.location = (x, y, 3.3); sc.collection.objects.link(o)
    sc.world.use_nodes = True
    bg = next(n for n in sc.world.node_tree.nodes if n.type == 'BACKGROUND')
    bg.inputs[0].default_value = (0.5, 0.55, 0.7, 1); bg.inputs[1].default_value = 0.03
    # bilen som staar paa heisen: bare en kloss med maalene til el_alamo_78 (512,6 x 190,9 x 138,2 cm)
    car = []
    for nm, lo, hi in (('pv_car_body', (-2.563, -0.9545, 0.17), (2.563, 0.9545, 0.80)), ('pv_car_cab', (-0.9, -0.85, 0.80), (0.75, 0.85, 1.382))):
        me = bpy.data.meshes.new(nm)
        me.from_pydata([(x, y, z) for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])], [], [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)])
        me.materials.append(cm)
        o = bpy.data.objects.new(nm, me); sc.collection.objects.link(o); car.append(o)
    cam = bpy.data.objects.new('pv_cam', bpy.data.cameras.new('pv_cam')); sc.collection.objects.link(cam); sc.camera = cam
    cam.data.lens = 24; cam.data.clip_start = 0.05
    sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = 48; sc.cycles.use_denoising = True; sc.cycles.time_limit = 24
    sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = 960, 540, 100
    try:
        sc.view_settings.view_transform = 'AgX'; sc.view_settings.look = 'AgX - Medium High Contrast'
    except Exception:
        pass
    sc.view_settings.exposure = 0.6
    CAR = (1.10, 0.68)
    VIEWS = {   # navn: (oye, sikte, loft, bil, brennvidde)
        'front': ((7.2, 0.5, 1.6), (0, 0, 1.75), 0.0, False, 24),
        'trekvart': ((3.4, -0.6, 1.6), (0, 1.0, 1.25), 0.0, False, 24),
        'kraftenhet': ((1.45, 1.05, 1.6), (0.22, 2.02, 1.32), 0.0, False, 28),
        'armer': ((1.7, 0.55, 1.6), (0.55, 1.62, 0.12), 0.0, False, 28),
        'pute': ((1.55, 0.95, 0.55), (1.02, 1.42, 0.12), 0.0, False, 35),
        'loftet': ((4.6, -3.5, 1.6), (0, 0, 1.7), 1.6, True, 24),
        'under': ((1.3, 0.3, 1.6), (0.0, -1.9, 1.85), 1.6, True, 24),
        'fot': ((1.2, -1.2, 1.6), (0.05, -1.95, 0.2), 0.0, False, 28),
    }
    want = None
    for f in FLAGS:
        if f.startswith('--views='):
            want = f.split('=')[1].split(',')
    for name, (eye, aim, h, with_car, lens) in VIEWS.items():
        if want and name not in want:
            continue
        set_state(h, S.pose('car', CAR) if with_car else S.pose('home'))
        for o in car:
            o.hide_render = not with_car
            o.location = (0, 0, S.PAD_TOP + h - 0.17)
        cam.location = eye; cam.data.lens = lens
        cam.rotation_euler = (Vector(aim) - Vector(eye)).to_track_quat('-Z', 'Y').to_euler()
        sc.render.filepath = os.path.join(PREV, name + '.png')
        t = time.time()
        bpy.ops.render.render(write_still=True)
        log('preview', name, '%.1f s' % (time.time() - t))
    set_state()

bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'car_lift.blend'))
log('ferdig')
