"""Turntable previews of the prepared Tripo5 figures: front, right, back, left (and a wire of the front), Cycles CPU, small.

blender -b -t 8 --python-exit-code 1 --python preview.py -- [--only kelly] [--out DIR]

Reads <S47_TRIPO5_OUT>/prepared/<id>/<name>.blend; writes <out>/<id>-<view>.png (default <S47_TRIPO5_OUT>/previews). The figure's
own four baked maps, the normal map turned back from DirectX for Blender. A 1.8 m pole at its side for scale.
"""
from pathlib import Path
import argparse
import math
import sys

import bpy
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
import tripo5_models as T  # noqa: E402


def material_with_normal(obj, folder):
    mat = obj.material_slots[0].material
    nt = mat.node_tree
    bsdf = nt.nodes.get('Principled BSDF')
    img = nt.nodes.new('ShaderNodeTexImage')
    img.image = bpy.data.images.load(str(folder / 'normal.png'))
    img.image.colorspace_settings.name = 'Non-Color'
    sep = nt.nodes.new('ShaderNodeSeparateColor')
    inv = nt.nodes.new('ShaderNodeMath')
    inv.operation = 'SUBTRACT'
    inv.inputs[0].default_value = 1
    comb = nt.nodes.new('ShaderNodeCombineColor')
    nm = nt.nodes.new('ShaderNodeNormalMap')
    nt.links.new(img.outputs['Color'], sep.inputs['Color'])
    nt.links.new(sep.outputs['Red'], comb.inputs['Red'])
    nt.links.new(sep.outputs['Green'], inv.inputs[1])
    nt.links.new(inv.outputs[0], comb.inputs['Green'])
    nt.links.new(sep.outputs['Blue'], comb.inputs['Blue'])
    nt.links.new(comb.outputs['Color'], nm.inputs['Color'])
    nt.links.new(nm.outputs['Normal'], bsdf.inputs['Normal'])


def render(row, out):
    folder = T.OUT / 'prepared' / row['id']
    bpy.ops.wm.open_mainfile(filepath=str(folder / (row['name'] + '.blend')))
    scene = bpy.context.scene
    obj = bpy.data.objects[row['name']]
    material_with_normal(obj, folder)
    scene.render.engine = 'CYCLES'
    scene.cycles.device = 'CPU'
    scene.cycles.samples = 24
    scene.cycles.use_denoising = True
    scene.view_settings.view_transform = 'AgX'
    scene.render.resolution_x, scene.render.resolution_y = 480, 640
    world = bpy.data.worlds.new('W')
    world.use_nodes = True
    world.node_tree.nodes['Background'].inputs['Color'].default_value = (.32, .31, .3, 1)
    world.node_tree.nodes['Background'].inputs['Strength'].default_value = .6
    scene.world = world
    sun = bpy.data.objects.new('Key', bpy.data.lights.new('Key', 'SUN'))
    sun.data.energy = 3.5
    sun.rotation_euler = (math.radians(50), 0, math.radians(-35))
    scene.collection.objects.link(sun)
    floor = bpy.data.meshes.new('Floor')
    floor.from_pydata([(-20, -20, 0), (20, -20, 0), (20, 20, 0), (-20, 20, 0)], [], [(0, 1, 2, 3)])
    fo = bpy.data.objects.new('Floor', floor)
    fm = bpy.data.materials.new('FloorM')
    fm.use_nodes = True
    fm.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.45, .4, .34, 1)
    floor.materials.append(fm)
    scene.collection.objects.link(fo)
    h = row['height_m'] + (.15 if row.get('hover') else 0)
    pole = bpy.data.meshes.new('Pole')
    bpy.ops.mesh.primitive_cylinder_add(radius=.015, depth=1.8, location=(0, 0, .9))
    po = bpy.context.active_object
    po.location = (-(obj.dimensions.x / 2 + .25), .0, .9)
    cam = bpy.data.objects.new('Cam', bpy.data.cameras.new('Cam'))
    scene.collection.objects.link(cam)
    scene.camera = cam
    cam.data.type = 'ORTHO'
    span = max(h, 1.8) * 1.12
    cam.data.ortho_scale = span
    c = Vector((0, 0, span / 2 - .04))
    for view, ang in (('front', 0), ('right', 90), ('back', 180), ('left', 270)):
        a = math.radians(ang)
        d = Vector((math.sin(a), -math.cos(a), 0))  # front: from -Y (the figure faces -Y)
        cam.location = c + d * 10
        cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
        po.location = (-(max(obj.dimensions.x, obj.dimensions.y) / 2 + .2) * math.cos(a), -(max(obj.dimensions.x, obj.dimensions.y) / 2 + .2) * math.sin(a), .9)
        scene.render.filepath = str(out / ('%s-%s.png' % (row['id'], view)))
        bpy.ops.render.render(write_still=True)
    # The wire, front, on the clay.
    scene.render.engine = 'BLENDER_WORKBENCH'
    scene.display.shading.light = 'STUDIO'
    scene.display.shading.color_type = 'SINGLE'
    scene.display.shading.show_object_outline = False
    scene.display.shading.show_xray = False
    scene.render.use_freestyle = False
    wire = obj.modifiers.new('W', 'WIREFRAME')
    wire.thickness = .0015 * h
    wire.use_replace = False
    d = Vector((0, -1, 0))
    cam.location = c + d * 10
    cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
    scene.render.filepath = str(out / ('%s-wire.png' % row['id']))
    bpy.ops.render.render(write_still=True)


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--only')
    p.add_argument('--out')
    args = p.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else [])
    out = Path(args.out) if args.out else T.OUT / 'previews'
    out.mkdir(parents=True, exist_ok=True)
    for row in T.MODELS:
        if args.only and row['id'] not in args.only.split(','):
            continue
        render(row, out)
        print('TRIPO5 PREVIEW ' + row['id'], flush=True)


if __name__ == '__main__':
    main()
