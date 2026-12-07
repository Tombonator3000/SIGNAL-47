"""Forhåndsvisninger av kjøleveggen (Cycles på CPU, 960x540, høyst ca. 30 s per bilde).

  blender -b --factory-startup UTMAPPE/cooler_wall.blend -P preview_cooler.py -- BILDEMAPPE [front trekvart naer aapen ende full]

Rommet (gulv, vegg, lys) og boksene som viser en full hylle finnes bare her og eksporteres aldri.
"""
import math, sys, random
from pathlib import Path

import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import cooler_geom as cg

args = sys.argv[sys.argv.index('--') + 1:]
DEST = Path(args[0]).resolve()
DEST.mkdir(parents=True, exist_ok=True)
SHOTS = args[1:] or ['front', 'trekvart', 'naer']
scene = bpy.context.scene
for img in bpy.data.images:
    if img.filepath:
        img.reload()


def flat(name, rgb, rough=0.6, metal=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*rgb, 1)
    b.inputs['Roughness'].default_value = rough
    b.inputs['Metallic'].default_value = metal
    return m


def plane(name, pts, mat):
    me = bpy.data.meshes.new(name)
    me.from_pydata(pts, [], [(0, 1, 2, 3)])
    me.materials.append(mat)
    ob = bpy.data.objects.new(name, me)
    scene.collection.objects.link(ob)
    return ob


# rommet: rutete gulv, brunt panel bak, lyst tak langt oppe
floor = bpy.data.materials.new('P_Floor')
floor.use_nodes = True
nt = floor.node_tree
ch = nt.nodes.new('ShaderNodeTexChecker')
ch.inputs['Scale'].default_value = 40.0
ch.inputs['Color1'].default_value = (0.42, 0.2, 0.12, 1)
ch.inputs['Color2'].default_value = (0.75, 0.62, 0.42, 1)
nt.links.new(ch.outputs['Color'], nt.nodes['Principled BSDF'].inputs['Base Color'])
nt.nodes['Principled BSDF'].inputs['Roughness'].default_value = 0.35
plane('P_Floor', [(-6, -6, 0), (6, -6, 0), (6, 0.4, 0), (-6, 0.4, 0)], floor)
plane('P_Wall', [(-6, 0.4, 0), (6, 0.4, 0), (6, 0.4, 3.1), (-6, 0.4, 3.1)], flat('P_Wall', (0.22, 0.15, 0.1), 0.5))
plane('P_Ceil', [(-6, -6, 3.1), (-6, 0.4, 3.1), (6, 0.4, 3.1), (6, -6, 3.1)], flat('P_Ceil', (0.7, 0.66, 0.55), 0.9))
for i, x in enumerate((-1.6, 1.6)):
    ld = bpy.data.lights.new('LGT_Key_Tak_%d' % i, 'AREA')
    ld.shape = 'RECTANGLE'
    ld.size, ld.size_y = 1.2, 0.2
    ld.energy = 170
    ld.use_temperature = True
    ld.temperature = 4600
    lo = bpy.data.objects.new(ld.name, ld)
    lo.location = (x, -2.2, 3.05)
    scene.collection.objects.link(lo)
world = scene.world or bpy.data.worlds.new('w')
scene.world = world
world.use_nodes = True
world.node_tree.nodes['Background'].inputs['Color'].default_value = (0.02, 0.018, 0.015, 1)

doors = {int(o.name.rsplit('_', 1)[1]): o for o in bpy.data.objects if o.name.startswith('Vis_Door_')}
stock = []


def fill(bays):
    """Bokser på varerutenettet, så bildet viser hvordan en full hylle ser ut. Bare til forhåndsvisning."""
    rnd = random.Random(86)
    cols = [flat('P_Can_%d' % i, c, 0.3, 0.6) for i, c in enumerate(((0.7, 0.05, 0.04), (0.1, 0.45, 0.15), (0.9, 0.6, 0.05), (0.15, 0.2, 0.6), (0.85, 0.85, 0.8)))]
    bpy.ops.mesh.primitive_cylinder_add(vertices=12, radius=0.033, depth=0.122)
    src = bpy.context.active_object
    src.hide_render = True
    for d in bays:
        for k, z in enumerate(cg.SHELF_Z):
            mat = cols[(d * 2 + k) % len(cols)]
            for c in range(cg.FACING_COLS):
                depth = cg.FACING_ROWS if rnd.random() > 0.25 else rnd.randint(0, 4)
                for r in range(depth):
                    o = bpy.data.objects.new('P_Unit', src.data.copy() if (c == 0 and r == 0) else stock[-1].data if stock else src.data)
                    if c == 0 and r == 0:
                        o.data.materials.clear()
                        o.data.materials.append(mat)
                    o.location = (cg.bay_x(d) + cg.FACING_X0 + c * cg.FACING_W, cg.FACING_Y0 + r * cg.FACING_D, z + 0.061)
                    scene.collection.objects.link(o)
                    stock.append(o)


VIEWS = {   # kamera, mål, brennvidde, åpne dører {dør: grader}, fylte felt
    'front': ((0.0, -4.3, 1.6), (0.0, 0.0, 1.12), 26, {}, ()),
    'trekvart': ((2.7, -2.9, 1.6), (0.1, -0.2, 1.05), 28, {1: 78}, ()),
    'naer': ((0.48, -1.25, 1.32), (0.86, -0.36, 1.08), 32, {}, ()),
    'aapen': ((2.0, -1.55, 1.55), (1.2, 0.05, 0.85), 26, {0: 92}, ()),
    'ende': ((-2.9, -1.7, 1.1), (-1.6, -0.25, 0.75), 30, {}, ()),
    'full': ((-1.9, -3.0, 1.6), (-0.5, 0.0, 1.05), 28, {3: 70}, (2, 3)),
    'sokkel': ((0.9, -1.0, 0.75), (1.3, -0.38, 0.12), 35, {0: 60}, ()),
}
cam = bpy.data.objects.new('Kamera', bpy.data.cameras.new('Kamera'))
scene.collection.objects.link(cam)
scene.camera = cam
scene.render.engine = 'CYCLES'
scene.cycles.device = 'CPU'
scene.cycles.samples = 48
scene.cycles.time_limit = 26
scene.cycles.use_denoising = True
scene.render.resolution_x, scene.render.resolution_y = 960, 540
scene.render.resolution_percentage = 100
scene.view_settings.view_transform = 'AgX'
scene.view_settings.exposure = 0.6
scene.render.image_settings.file_format = 'PNG'

for shot in SHOTS:
    eye, tgt, lens, opened, bays = VIEWS[shot]
    for d, o in doors.items():
        o.rotation_euler = (0, 0, math.radians(opened.get(d, 0)))
    if bays and not stock:
        fill(bays)
    for o in stock:
        o.hide_render = not bays
    cam.location = eye
    cam.data.lens = lens
    cam.rotation_euler = (Vector(tgt) - Vector(eye)).to_track_quat('-Z', 'Y').to_euler()
    scene.render.filepath = str(DEST / ('cooler_wall_%s.png' % shot))
    bpy.ops.render.render(write_still=True)
    print('skrev', scene.render.filepath, flush=True)
