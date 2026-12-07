"""Forhaandsvisning av checkout_kit i spillets oppstilling paa disken (Cycles CPU, 960 x 540).

blender -b --factory-startup UT/checkout_kit.blend -P preview.py -- BILDEMAPPE [bilde ...]
Tekstene paa leseren og displayet er bare stedfortredere for spillets TextRender.
"""
import bpy, sys, os, math
from mathutils import Vector

ARGV = sys.argv[sys.argv.index('--') + 1:]
DEST = os.path.abspath(ARGV[0]); os.makedirs(DEST, exist_ok=True)
ONLY = ARGV[1:]
SLOPE = math.atan2(4.0 - 2.3, 3.3 + 7.7)
# Blender-meter i forhold til matta: x = tre-x, y = -(tre-z).
PLACE = {'SM_CalicheLift_CheckoutPad': (0, 0, 0), 'SM_CalicheLift_ScannerBeam': (.325, .105, .0015),
         'SM_CalicheLift_CardReader': (1.05, -.12, 0), 'SM_CalicheLift_CashierDisplay': (1.42, -.06, 0),
         'SM_CalicheLift_SidearmTray': (-.655, -.08, 0)}
sc = bpy.context.scene
for name, loc in PLACE.items():
    bpy.data.objects[name].location = loc


def mat(name, col, rough, emit=0):
    m = bpy.data.materials.new(name); m.use_nodes = True
    pb = m.node_tree.nodes['Principled BSDF']
    pb.inputs['Base Color'].default_value = (*col, 1); pb.inputs['Roughness'].default_value = rough
    if emit:
        pb.inputs['Emission Color'].default_value = (*col, 1); pb.inputs['Emission Strength'].default_value = emit
    return m


def plane(name, size, loc, m, rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_plane_add(size=1, location=loc, rotation=rot)
    ob = bpy.context.object; ob.name = name; ob.scale = (size[0], size[1], 1); ob.data.materials.append(m)
    return ob


wood = mat('PV_Counter', (.20, .10, .04), .42)
plane('PV_Counter', (3.4, .75), (.4, -.03, -.0005), wood)
plane('PV_Wall', (5, 2.5), (.4, 2.2, .3), mat('PV_Wall', (.16, .085, .04), .6), rot=(math.radians(90), 0, 0))
plane('PV_Floor', (6, 5), (.4, 1.0, -.95), mat('PV_Floor', (.2, .16, .12), .6))


def text(name, body, size, loc, rot, col):
    cu = bpy.data.curves.new(name, 'FONT'); cu.body = body; cu.size = size; cu.align_x, cu.align_y = 'CENTER', 'CENTER'
    ob = bpy.data.objects.new(name, cu); ob.location = loc; ob.rotation_euler = rot
    cu.materials.append(mat(name, col, .5, 2.0)); sc.collection.objects.link(ob)


rx, ry = PLACE['SM_CalicheLift_CardReader'][:2]
ymid = -.045                                           # etikettens midte i leserens lokale y
text('PV_SlideId', 'SLIDE  ID  >', .019, (rx, ry + ymid, .023 + (ymid + .077) * math.tan(SLOPE) + .0006), (SLOPE, 0, 0),
     (.80, .81, .62))
dx, dy = PLACE['SM_CalicheLift_CashierDisplay'][:2]
text('PV_Amount', '$0.00   0/2', .021, (dx, dy - .0165, .105 + .033), (math.radians(90), 0, 0), (.45, .93, .33))

for o in [o for o in bpy.data.objects if o.type == 'LIGHT']:
    bpy.data.objects.remove(o)


def light(name, loc, size, power, kelvin):
    d = bpy.data.lights.new(name, 'AREA'); d.shape = 'RECTANGLE'; d.size, d.size_y = size
    d.energy = power; d.use_temperature = True; d.temperature = kelvin
    ob = bpy.data.objects.new(name, d); ob.location = loc; sc.collection.objects.link(ob)


light('LGT_Key_TubeOverTill', (.5, -.1, 1.6), (1.22, .13), 60, 4100)
light('LGT_Fill_TubeAisle', (-.9, 1.6, 1.6), (1.22, .13), 30, 4100)
sc.world = bpy.data.worlds.new('PV_World'); sc.world.use_nodes = True
sc.world.node_tree.nodes['Background'].inputs[0].default_value = (.035, .028, .02, 1)

sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = 48; sc.cycles.use_denoising = True
sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = 960, 540, 100
sc.view_settings.view_transform = 'AgX'; sc.render.image_settings.file_format = 'PNG'
cam = bpy.data.objects.new('PV_Cam', bpy.data.cameras.new('PV_Cam')); sc.collection.objects.link(cam); sc.camera = cam
cam.data.clip_start = .02
SHOTS = {   # navn: (kamera, maal, brennvidde)
    'front': ((.33, -1.08, .65), (.33, -.02, .0), 20),          # betjentens oeyehoyde 1,6 m (disken 0,95)
    'trekvart': ((1.95, -.72, .42), (1.22, -.08, .05), 35),
    'naer_leser': ((.92, -.47, .23), (1.14, -.10, .035), 50),
    'naer_matte': ((.60, -.24, .17), (.31, .09, 0), 50),
    'naer_brett': ((-.36, -.50, .30), (-.65, -.08, .01), 45),
    'display_kundeside': ((1.62, .36, .27), (1.40, -.06, .10), 50),
    'matte_ovenfra': ((0, -.02, 1.0), (0, 0, 0), 50),
}
for name, (loc, tgt, lens) in SHOTS.items():
    if ONLY and name not in ONLY:
        continue
    cam.location = loc; cam.data.lens = lens
    cam.rotation_euler = (Vector(tgt) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
    sc.render.filepath = os.path.join(DEST, name + '.png')
    bpy.ops.render.render(write_still=True)
    print('PREVIEW', name, flush=True)
