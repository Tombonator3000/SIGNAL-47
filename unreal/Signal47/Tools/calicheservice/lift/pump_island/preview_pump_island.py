# Forhandsvisning av pumpeoya: Cycles paa CPU, 960x540, hvert bilde stoppes etter 28 s. Bare forfatterbilder; fasit er i spillet.
#   blender -b --factory-startup UTMAPPE/pump_island.blend -P preview_pump_island.py -- BILDEMAPPE [navn ...]
import bpy, math, os, sys, time
from mathutils import Vector
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import pump_geo as G
argv = sys.argv[sys.argv.index('--') + 1:]
DST, WANT = os.path.abspath(argv[0]), argv[1:]
os.makedirs(DST, exist_ok=True)
sc, D = bpy.context.scene, bpy.data
for im in D.images:
    if im.filepath:
        im.reload()
for o in D.objects:
    if o.name.startswith(('UCX_', 'SM_')):
        o.hide_render = True


def inst(name, loc, yaw=0.0):
    o = D.objects.new('pv_' + name, D.objects[name].data)
    o.location, o.rotation_euler = loc, (0, 0, yaw)
    sc.collection.objects.link(o)
    return o


def top(z): return G.isl(z) - G.ISL_Y0
inst('SM_CalicheLift_PumpIsland', (0, 0, 0))
for z in G.PUMP_Z:
    y, t = G.ISL_ZC - z, top(z)
    inst('SM_CalicheLift_Dispenser', (0, y, t))
    for yaw in (0.0, math.pi):
        c, s, n = math.cos(yaw), math.sin(yaw), G.NOZ_PIVOT
        inst('SM_CalicheLift_PumpHose', (0, y, t), yaw)
        inst('SM_CalicheLift_PumpNozzle', (c * n[0] - s * n[1], y + s * n[0] + c * n[1], t + n[2]), yaw)
for z in (2047.45, 2050.85, 2059.6, 2063.0):
    inst('SM_CalicheLift_IslandBollard', (0, G.ISL_ZC - z, top(z)))
inst('SM_CalicheLift_TrashDrum', (0, G.ISL_ZC - 2046.0, G.ground(G.IX_TOWN, 2046.0) - G.ISL_Y0), 0.6)
ys, ts = G.ISL_ZC - 2053.55, top(2053.55)
inst('SM_CalicheLift_WasherStand', (-0.55, ys, ts))
inst('SM_CalicheLift_SqueegeeBucket', (-0.55, ys - 0.175, ts + 0.60), 0.4)
inst('SM_CalicheLift_TowelBox', (-0.528, ys, ts + 0.74))

# forplassen (heller som i spillet), et tak over og lav sol fra vest
gm = D.materials.new('pv_apron'); gm.use_nodes = True
b = next(n for n in gm.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
b.inputs['Base Color'].default_value = (0.25, 0.235, 0.21, 1); b.inputs['Roughness'].default_value = 0.85
me = D.meshes.new('pv_apron')
rows = [(-14 + 2 * j) for j in range(15)]
V = [(x, y, G.ground(G.IX_TOWN + x, G.ISL_ZC - y) - G.ISL_Y0) for y in rows for x in (-7.0, 7.0)]
me.from_pydata(V, [], [(2 * j, 2 * j + 1, 2 * j + 3, 2 * j + 2) for j in range(len(rows) - 1)])
me.materials.append(gm)
sc.collection.objects.link(D.objects.new('pv_apron', me))
cm = D.materials.new('pv_canopy'); cm.use_nodes = True
me = D.meshes.new('pv_canopy')
me.from_pydata([(-4, -9.5, 4.6), (4, -9.5, 4.6), (4, 9.5, 4.6), (-4, 9.5, 4.6)], [], [(0, 3, 2, 1)])
me.materials.append(cm)
sc.collection.objects.link(D.objects.new('pv_canopy', me))
sun = D.lights.new('pv_sun', 'SUN'); sun.energy = 2.2; sun.angle = math.radians(2)
so = D.objects.new('pv_sun', sun); so.rotation_euler = (math.radians(62), 0, math.radians(-118)); sc.collection.objects.link(so)
for k, yy in enumerate((-5.5, -1.8, 1.8, 5.5)):
    for xx in (-2.1, 2.1):
        ld = D.lights.new('pv_tube', 'AREA'); ld.shape, ld.size, ld.size_y, ld.energy = 'RECTANGLE', 0.3, 2.4, 70
        o = D.objects.new('pv_tube', ld); o.location = (xx, yy, 4.5); sc.collection.objects.link(o)
w = sc.world or D.worlds.new('pv'); sc.world = w; w.use_nodes = True
w.node_tree.nodes['Background'].inputs[0].default_value = (0.55, 0.68, 0.9, 1)
w.node_tree.nodes['Background'].inputs[1].default_value = 0.30

yp, tp = G.ISL_ZC - G.PUMP_Z[0], top(G.PUMP_Z[0])
ga = G.ground(G.IX_TOWN + 1.8, G.PUMP_Z[0]) - G.ISL_Y0
CAMS = {
    'front': ((1.80, yp, ga + 1.62), (0.30, yp, tp + 1.05), 15),             # PumpService-merket (1,8 m ost for oyas midte), oyehoyde 1,62
    'trekvart': ((3.6, yp + 3.3, ga + 1.62), (0.0, yp - 0.4, tp + 0.85), 30),
    'ansikt': ((1.05, yp + 0.12, tp + 1.62), (0.317, yp, tp + 1.57), 32),    # naerbilde: telleverket
    'hylse': ((0.95, yp + 0.85, tp + 1.15), (0.34, yp + 0.22, tp + 0.80), 38),   # naerbilde: pistol, hylse, spak, slange
    'vest': ((-2.6, yp + 2.2, ga + 1.62), (-0.2, yp + 0.6, tp + 0.75), 30),  # vestsiden: solkrittet lakk, vaskestativet
    'nordnese': ((2.3, 10.9, 1.55), (0.0, 7.4, 0.35), 32),                   # dekkgni paa nesa, pullert, soppeldunk
    'oya': ((7.5, 9.5, 3.2), (0.0, 0.5, 0.6), 24),
}
sc.render.engine = 'CYCLES'
sc.cycles.device = 'CPU'
sc.cycles.samples = 64
sc.cycles.time_limit = 28
sc.cycles.use_denoising = True
sc.cycles.max_bounces = 4
sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = 960, 540, 100
sc.view_settings.view_transform = 'AgX'
sc.view_settings.look = 'AgX - Medium High Contrast'
sc.view_settings.exposure = -0.35
cd = D.cameras.new('pv_cam'); cam = D.objects.new('pv_cam', cd); sc.collection.objects.link(cam); sc.camera = cam
for name, (eye, at, lens) in CAMS.items():
    if WANT and name not in WANT:
        continue
    cam.location = eye
    cam.rotation_euler = (Vector(at) - Vector(eye)).to_track_quat('-Z', 'Y').to_euler()
    cd.lens, cd.clip_start = lens, 0.02
    sc.render.filepath = os.path.join(DST, name + '.png')
    t = time.time()
    bpy.ops.render.render(write_still=True)
    print('[preview] %s %.1f s' % (name, time.time() - t), flush=True)
