"""Previews of the tube fixture family from tube_fixture.blend (Cycles on the CPU, 960x540, short renders).

Run:  blender -b OUTDIR/tube_fixture.blend -P preview_tube_fixture.py -- PREVIEWDIR [view ...]
Views: front, threequarter, close, wrap, wrapclose, eye. The .blend is not saved.
"""
import bpy, sys, os, math, time
from mathutils import Vector

args = sys.argv[sys.argv.index('--') + 1:]
OUT = args[0]
WANT = args[1:] or ['front', 'threequarter', 'close', 'wrap', 'wrapclose', 'eye']
os.makedirs(OUT, exist_ok=True)
sc = bpy.context.scene
D = bpy.data.objects
STRIP_AT, WRAP_AT = Vector((0, 0, 0)), Vector((0, 1.3, 0))


def lamp(kind, at, side):
    src = D['SM_CalicheLift_TubeLamp' + kind]
    ob = src.copy()
    sc.collection.objects.link(ob)
    ob.location = at + Vector((0, side * 0.035, -0.075))
    return ob


D['SM_CalicheLift_TubeStrip'].location = STRIP_AT
D['SM_CalicheLift_TubeWrap'].location = WRAP_AT
lamp('', STRIP_AT, 1); lamp('', STRIP_AT, -1)
lamp('', WRAP_AT, 1); lamp('Dead', WRAP_AT, -1)
for k in ('', 'Dead', 'Flicker'):
    D['SM_CalicheLift_TubeLamp' + k].hide_render = True

# an acoustic tile ceiling over it, 2 ft grid
bpy.ops.mesh.primitive_plane_add(size=6, location=(0, 0.6, 0.0))
ceil = bpy.context.active_object
ceil.rotation_euler = (math.pi, 0, 0)
m = bpy.data.materials.new('preview_ceiling')
m.use_nodes = True
nt = m.node_tree
b = nt.nodes['Principled BSDF']
co = nt.nodes.new('ShaderNodeTexCoord')
br = nt.nodes.new('ShaderNodeTexBrick')
br.inputs['Scale'].default_value = 1.0
br.inputs['Mortar Size'].default_value = 0.008
br.inputs['Brick Width'].default_value = 0.61
br.inputs['Row Height'].default_value = 0.61
br.offset = 0.0
br.inputs['Color1'].default_value = (0.55, 0.50, 0.38, 1)
br.inputs['Color2'].default_value = (0.52, 0.47, 0.36, 1)
br.inputs['Mortar'].default_value = (0.25, 0.22, 0.17, 1)
nt.links.new(co.outputs['Object'], br.inputs['Vector'])
nt.links.new(br.outputs['Color'], b.inputs['Base Color'])
b.inputs['Roughness'].default_value = 0.9
ceil.data.materials.append(m)

# the room's light: a weak warm bounce from below so the housings read, the lamps do the rest
bpy.ops.object.light_add(type='AREA', location=(0, 0.6, -2.6))
fill = bpy.context.active_object
fill.name = 'LGT_Fill_FloorBounce'
fill.data.size = 5
fill.data.energy = 60
fill.data.color = (1.0, 0.9, 0.75)
fill.rotation_euler = (math.pi, 0, 0)       # an area light shines along its -Z; turned over it shines up
sc.world.use_nodes = True
sc.world.node_tree.nodes['Background'].inputs['Color'].default_value = (0.01, 0.01, 0.012, 1)

sc.render.engine = 'CYCLES'
sc.cycles.device = 'CPU'
sc.cycles.samples = 48
sc.cycles.use_denoising = True
sc.cycles.time_limit = 40
sc.render.resolution_x, sc.render.resolution_y = 960, 540
sc.render.resolution_percentage = 100
sc.view_settings.view_transform = 'AgX'
sc.view_settings.exposure = -1.0
sc.render.image_settings.file_format = 'PNG'

cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam'))
sc.collection.objects.link(cam)
sc.camera = cam
VIEWS = {  # name: (eye, target, focal mm, exposure)
    'front': ((0.0, -1.75, -0.80), (0.0, 0.0, -0.04), 35, -1.0),
    'threequarter': ((1.55, -1.45, -0.90), (0.0, 0.0, -0.04), 50, -1.0),
    'close': ((0.80, -0.26, -0.20), (0.585, 0.0, -0.055), 50, -1.6),
    'wrap': ((1.55, -0.15, -0.90), (0.0, 1.3, -0.05), 50, -1.0),
    'wrapclose': ((0.86, 1.02, -0.26), (0.56, 1.3, -0.06), 50, -1.3),
    'eye': ((2.3, -1.6, -1.50), (0.0, 0.6, 0.0), 35, -1.0),       # 1.6 m eyes under a 3.1 m ceiling
}
for name in WANT:
    eye, target, focal, ev = VIEWS[name]
    cam.location = eye
    cam.data.lens = focal
    cam.data.clip_start = 0.01
    cam.rotation_euler = (Vector(target) - Vector(eye)).to_track_quat('-Z', 'Z').to_euler()
    sc.view_settings.exposure = ev
    sc.render.filepath = os.path.join(OUT, name + '.png')
    t = time.time()
    bpy.ops.render.render(write_still=True)
    print('RENDERED', name, round(time.time() - t, 1), flush=True)
