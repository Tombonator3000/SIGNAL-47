# Forhandsvisning av kassedisken: Cycles pa CPU, 960x540, faste kameraer. Bare forfatterbilder; fasit er i spillet.
#   blender -b --factory-startup UTMAPPE/counter.blend -P preview_counter.py -- BILDEMAPPE [navn ...]
import bpy, math, os, sys, time
from mathutils import Vector
argv = sys.argv[sys.argv.index('--') + 1:]
DST, WANT = os.path.abspath(argv[0]), argv[1:]
os.makedirs(DST, exist_ok=True)
sc = bpy.context.scene
D = bpy.data


def mat(name, rgb, rough=0.6):
    m = D.materials.new(name)
    m.use_nodes = True
    b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    b.inputs['Base Color'].default_value = (*rgb, 1)
    b.inputs['Roughness'].default_value = rough
    return m


def box(name, lo, hi, m):
    me = D.meshes.new(name)
    v = [(x, y, z) for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])]
    me.from_pydata(v, [], [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)])
    me.materials.append(m)
    o = D.objects.new(name, me)
    sc.collection.objects.link(o)
    return o

# gulv i ruter (vinylfliser 30 cm), ostveggen i morkt panel
fl = mat('pv_floor', (0.5, 0.4, 0.28), 0.45)
nt = fl.node_tree
ck = nt.nodes.new('ShaderNodeTexChecker')
ck.inputs['Scale'].default_value = 1 / 0.6
ck.inputs['Color1'].default_value = (0.55, 0.47, 0.33, 1)
ck.inputs['Color2'].default_value = (0.33, 0.15, 0.07, 1)
tc = nt.nodes.new('ShaderNodeTexCoord')
nt.links.new(tc.outputs['Object'], ck.inputs['Vector'])
nt.links.new(ck.outputs['Color'], next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED').inputs['Base Color'])
box('pv_floor', (-8, -8, -0.1), (6, 8, 0), fl)
wm = mat('pv_wall', (0.16, 0.085, 0.04), 0.5)
box('pv_wall_e', (1.76, -8, 0), (1.9, 8, 3.1), wm)
box('pv_wall_n', (-8, 5.6, 0), (1.9, 5.7, 3.1), wm)
box('pv_ceil', (-8, -8, 3.1), (6, 8, 3.2), mat('pv_ceil', (0.6, 0.55, 0.42), 0.8))

# tre godterireoler slik spillet skal sette dem
rack = D.objects['SM_CalicheLift_CandyRack']
rack.location = (-1.885, 1.44, 0)
rack.rotation_euler = (0, 0, -math.pi / 2)
rack.scale = (2.0 / 1.9, 1, 1)
for k, (loc, rz) in enumerate((((-1.885, -2.11, 0), -math.pi / 2), ((-0.64, 3.385, 0), math.pi))):
    o = D.objects.new('pv_rack%d' % k, rack.data)
    o.location, o.rotation_euler = loc, (0, 0, rz)
    sc.collection.objects.link(o)

for k, (x, y) in enumerate(((-3.2, 2.2), (-3.2, -1.6), (-0.2, 0.3), (0.3, 4.4))):     # lysror i taket
    ld = D.lights.new('LGT_Tube_%d' % k, 'AREA')
    ld.shape, ld.size, ld.size_y, ld.energy = "RECTANGLE", 1.2, 0.13, 120
    ld.use_temperature, ld.temperature = True, 3900
    o = D.objects.new(ld.name, ld)
    o.location = (x, y, 3.05)
    sc.collection.objects.link(o)
w = D.worlds.new('pv') if not sc.world else sc.world
sc.world = w
w.use_nodes = True
w.node_tree.nodes['Background'].inputs[0].default_value = (0.05, 0.04, 0.03, 1)

CAMS = {
    'kassa': ((-0.30, -0.30, 1.62), (-1.95, -0.22, 0.86), 24),        # betjentens plass (som kassa-spiller)
    'front34': ((-3.9, 5.1, 1.6), (-1.1, 1.6, 0.55), 26),            # fra inngangen, 1.6 m oyehoyde
    'hjorne': ((-2.30, 3.85, 1.12), (-1.74, 3.24, 0.82), 40),        # naerbilde: hjornebeslag, kantlist, laminat
    'topp': ((-1.05, -0.05, 1.50), (-1.52, -0.40, 0.95), 35),        # naerbilde: slitasjen foran kassa
    'betjentside': ((0.95, 0.75, 1.45), (-1.06, -1.2, 0.45), 22),    # skuffer, nattsafe, apne rom
    'reol': ((-2.75, 0.55, 1.05), (-1.95, 1.35, 0.50), 35),          # godterireolen tett pa
    'ende': ((-2.9, -4.6, 1.5), (-1.4, -3.0, 0.6), 30),              # den frie enden mot trappa
}
sc.render.engine = 'CYCLES'
sc.cycles.device = 'CPU'
sc.cycles.samples = 96
sc.cycles.use_denoising = True
sc.cycles.max_bounces = 5
sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = 960, 540, 100
sc.view_settings.view_transform = 'AgX'
sc.view_settings.exposure = 0.0
cd = D.cameras.new('pv_cam')
cam = D.objects.new('pv_cam', cd)
sc.collection.objects.link(cam)
sc.camera = cam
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
