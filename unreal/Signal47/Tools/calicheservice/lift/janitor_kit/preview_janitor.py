"""Forhåndsvisninger av janitor_kit (Eevee, 960x540), kjøres etter build_janitor.py i samme Blender-kall.
To oppstillinger: butikken ved trappa (x rundt 0) og vaskerommet (x rundt 8). Veggen står i y = 0, gulvet i z = 0,
kameraet har øyehøyde 1,6 m på 1,5 og 4 m, pluss nærbilder. Bilder velges med navn etter utmappa (ingen = alle)."""
import bpy, math, os, sys
from mathutils import Vector, Matrix
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import jk_spec as G

args = sys.argv[sys.argv.index('--') + 1:]
OUT = args[0]
WANT = [a for a in args[1:] if not a.startswith('--')]
PREV = os.path.join(HERE, 'preview')
os.makedirs(PREV, exist_ok=True)
scene = bpy.context.scene
P = G.PRE
view = bpy.data.collections.new('Preview')
scene.collection.children.link(view)


def inst(name, loc, rot_z=0.0, M=None):
    src = bpy.data.objects[P + name]
    o = bpy.data.objects.new('pv_' + name, src.data)
    view.objects.link(o)
    o.matrix_world = M if M is not None else Matrix.Translation(loc) @ Matrix.Rotation(math.radians(rot_z), 4, 'Z')
    return o


def flat(name, col, rough=0.7, kind=None):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    b = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')
    b.inputs['Base Color'].default_value = (*col, 1)
    b.inputs['Roughness'].default_value = rough
    if kind == 'checker':
        c = nt.nodes.new('ShaderNodeTexChecker')
        c.inputs['Color1'].default_value = (0.42, 0.13, 0.05, 1)
        c.inputs['Color2'].default_value = (0.66, 0.56, 0.34, 1)
        c.inputs['Scale'].default_value = 1.0
        tc = nt.nodes.new('ShaderNodeTexCoord')
        mp = nt.nodes.new('ShaderNodeMapping')
        mp.inputs['Scale'].default_value = (1 / 0.3048, 1 / 0.3048, 1)
        mp.inputs['Rotation'].default_value = (0, 0, math.radians(45))
        nt.links.new(tc.outputs['Object'], mp.inputs['Vector'])
        nt.links.new(mp.outputs['Vector'], c.inputs['Vector'])
        nt.links.new(c.outputs['Color'], b.inputs['Base Color'])
    if kind == 'panel':
        w = nt.nodes.new('ShaderNodeTexWave')
        w.inputs['Scale'].default_value = 4.2
        w.inputs['Distortion'].default_value = 0.0
        w.wave_profile = 'SAW'
        r = nt.nodes.new('ShaderNodeValToRGB')
        r.color_ramp.elements[0].color = (0.16, 0.06, 0.025, 1)
        r.color_ramp.elements[0].position = 0.0
        r.color_ramp.elements[1].color = (0.33, 0.13, 0.05, 1)
        r.color_ramp.elements[1].position = 0.06
        tc = nt.nodes.new('ShaderNodeTexCoord')
        nt.links.new(tc.outputs['Object'], w.inputs['Vector'])
        nt.links.new(w.outputs['Fac'], r.inputs['Fac'])
        nt.links.new(r.outputs['Color'], b.inputs['Base Color'])
    return m


def plane(name, x0, x1, y0, y1, z0, z1, mat):
    if z0 == z1:
        v = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0)]
    else:
        v = [(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)]
    me = bpy.data.meshes.new(name)
    me.from_pydata(v, [], [(0, 1, 2, 3)])
    me.materials.append(mat)
    o = bpy.data.objects.new(name, me)
    view.objects.link(o)
    return o


# ---------- butikken ----------
plane('floor_shop', -5, 3.5, -6, 0, 0, 0, flat('pv_checker', (0.5, 0.3, 0.2), 0.45, 'checker'))
plane('wall_shop', -5, 3.5, 0, 0, 0, 2.7, flat('pv_panel', (0.3, 0.12, 0.05), 0.5, 'panel'))
EX = -2.05
inst('Extinguisher', (EX, 0, 0.62)); inst('ExtBracket', (EX, 0, 0.62)); inst('FireSign', (EX, 0, 1.47))
BK = Vector((0, -0.38, 0))
for n in ('MopBucket', 'MopWringer', 'MopWater'):
    inst(n, BK)
inst('WringerLever', BK + Vector(G.LEVER_PIVOT))
mk = G.MARKS['bucket']['mop_in_bucket']
d = Vector(mk['handle_dir_local']).normalized()
inst('Mop', None, M=Matrix.Translation(BK + Vector(mk['pivot_local'])) @ Vector((0, 0, 1)).rotation_difference(d).to_matrix().to_4x4())
inst('WetFloorSign', (-0.95, -1.0, 0), 22)
inst('PushBroom', (1.15, -0.93, 0))
inst('Mop', (1.9, -0.30, 0), M=Matrix.Translation((1.9, -0.36, 0)) @ Vector((0, 0, 1)).rotation_difference(Vector((0, 0.24, 1)).normalized()).to_matrix().to_4x4())
# ---------- vaskerommet ----------
X0 = 8.0
plane('floor_jan', X0 - 2.5, X0 + 3.5, -6, 0, 0, 0, flat('pv_concrete', (0.42, 0.40, 0.36), 0.8))
plane('wall_jan', X0 - 2.5, X0 + 3.5, 0, 0, 0, 2.7, flat('pv_plaster', (0.70, 0.56, 0.38), 0.85))
inst('MopSink', (X0, 0, 0))
SH = Vector((X0 - 0.69, 0, 1.459))
inst('SupplyShelf', SH)
for name, tier, x, y, rz in G.SUPPLIES:
    inst(name, SH + Vector((x, y, G.SHELF_Z[tier])), rz)
RK = Vector((X0 + 1.55, 0, 1.18))
inst('ToolRack', RK)
inst('Mop', (RK.x, -0.046, 0))
inst('PushBroomStored', (RK.x + 0.18, 0, 0))
inst('WetFloorSign', (X0 + 0.95, -0.75, 0), -15)
for n in ('MopBucket', 'MopWringer'):
    inst(n, (X0 + 0.15, -1.05, 0), 200)

# ---------- LOD1 på rekke ----------
X1 = 16.0
plane('floor_lod', X1 - 2.5, X1 + 3.0, -6, 0, 0, 0, flat('pv_concrete2', (0.42, 0.40, 0.36), 0.8))
plane('wall_lod', X1 - 2.5, X1 + 3.0, 0, 0, 0, 2.7, flat('pv_plaster2', (0.70, 0.56, 0.38), 0.85))
def inst1(name, loc, rot_z=0.0):
    src = bpy.data.objects.get(P + name + '_LOD1') or bpy.data.objects[P + name]
    o = bpy.data.objects.new('pv1_' + name, src.data)
    view.objects.link(o)
    o.matrix_world = Matrix.Translation(loc) @ Matrix.Rotation(math.radians(rot_z), 4, 'Z')
inst1('Extinguisher', (X1 - 1.6, 0, 0.62)); inst1('ExtBracket', (X1 - 1.6, 0, 0.62)); inst1('FireSign', (X1 - 1.6, 0, 1.47))
for n in ('MopBucket', 'MopWringer', 'MopWater'):
    inst1(n, (X1 - 0.9, -0.5, 0))
inst1('WringerLever', Vector((X1 - 0.9, -0.5, 0)) + Vector(G.LEVER_PIVOT))
inst1('Mop', (X1 - 0.3, -0.05, 0)); inst1('PushBroomStored', (X1 + 0.0, 0, 0)); inst1('WetFloorSign', (X1 - 0.2, -1.0, 0), 15)
inst1('MopSink', (X1 + 0.9, 0, 0)); inst1('SupplyShelf', (X1 + 2.0, 0, 1.2))
for name, tier, x, y, rz in G.SUPPLIES:
    inst1(name, Vector((X1 + 2.0, 0, 1.2)) + Vector((x, y, G.SHELF_Z[tier])), rz)

# ---------- lys ----------
def light(kind, loc, energy, size=1.0, col=(1.0, 0.86, 0.68)):
    l = bpy.data.lights.new('pv_l', kind)
    l.energy = energy
    l.color = col
    if kind == 'AREA':
        l.size = size
    o = bpy.data.objects.new('pv_l', l)
    o.location = loc
    view.objects.link(o)
    return o


for cx in (-1.0, X0 + 0.4, X1 + 0.3):
    light('AREA', (cx, -1.6, 2.6), 170, 1.6)
    light('POINT', (cx + 1.5, -3.6, 1.9), 40, col=(0.8, 0.86, 1.0))
    light('POINT', (cx - 1.8, -2.2, 1.2), 18, col=(1.0, 0.8, 0.6))
world = bpy.data.worlds.new('pv_world')
world.use_nodes = True
world.node_tree.nodes['Background'].inputs['Color'].default_value = (0.16, 0.15, 0.14, 1)
world.node_tree.nodes['Background'].inputs['Strength'].default_value = 1.0
scene.world = world
for eng in ('BLENDER_EEVEE', 'BLENDER_EEVEE_NEXT'):
    try:
        scene.render.engine = eng
        break
    except TypeError:
        pass
try:
    scene.eevee.taa_render_samples = 24
    scene.eevee.use_shadows = True
    scene.eevee.use_raytracing = True
except Exception as e:
    print('eevee option', e)
scene.render.resolution_x, scene.render.resolution_y = 960, 540
scene.render.image_settings.file_format = 'PNG'
scene.view_settings.view_transform = 'Standard'
cam = bpy.data.objects.new('pv_cam', bpy.data.cameras.new('pv_cam'))
view.objects.link(cam)
scene.camera = cam
VIEWS = {
    'shop_4m': ((-0.9, -4.0, 1.6), (-0.9, 0, 0.75), 24),
    'shop_ext_1p5': ((-1.55, -1.5, 1.6), (EX, -0.09, 1.0), 28),
    'shop_bucket_1p5': ((0.55, -1.85, 1.6), (0.0, -0.36, 0.42), 28),
    'close_ext': ((-1.72, -0.62, 1.22), (EX, -0.09, 0.86), 35),
    'close_ext_top': ((-2.28, -0.42, 1.25), (EX, -0.09, 1.07), 50),
    'close_bucket': ((0.42, -1.05, 0.95), (-0.05, -0.38, 0.36), 35),
    'close_wetsign': ((-0.55, -2.1, 1.6), (-0.95, -1.0, 0.33), 40),
    'close_broom': ((1.75, -1.75, 1.0), (1.15, -0.8, 0.25), 35),
    'jan_4m': ((X0 + 0.4, -4.0, 1.6), (X0 + 0.4, 0, 0.85), 24),
    'jan_sink_1p5': ((X0 + 0.45, -1.8, 1.6), (X0 + 0.02, -0.25, 0.62), 28),
    'jan_shelf_1p5': ((X0 - 0.45, -1.5, 1.6), (SH.x, -0.12, 1.66), 35),
    'close_shelf': ((SH.x + 0.1, -0.85, 1.72), (SH.x, -0.13, 1.63), 35),
    'close_faucet': ((X0 + 0.42, -0.95, 1.3), (X0 + 0.08, -0.14, 0.86), 40),
    'jan_rack_1p5': ((RK.x - 0.45, -1.9, 1.6), (RK.x + 0.06, 0, 0.8), 24),
    'lod1_3m': ((X1 + 0.3, -3.0, 1.6), (X1 + 0.3, 0, 0.8), 24),
    'close_mop': ((RK.x - 0.3, -0.75, 0.55), (RK.x, -0.05, 0.13), 35),
}
for name, (eye, tgt, lens) in VIEWS.items():
    if WANT and name not in WANT:
        continue
    cam.data.lens = lens
    cam.data.clip_start = 0.02
    cam.location = eye
    cam.rotation_euler = (Vector(tgt) - Vector(eye)).to_track_quat('-Z', 'Y').to_euler()
    scene.render.filepath = os.path.join(PREV, name + '.png')
    bpy.ops.render.render(write_still=True)
    print('@@PREVIEW', name)
