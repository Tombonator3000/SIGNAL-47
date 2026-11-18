"""Forhåndsvisning av postjeepen fra game.blend: forfra på skrå og fra siden, ørkenlys midt på dagen.

RENDER (bruker GPU): vent til motorvakten er tom før kjøring, se unreal/AGENTS.md.
  blender -b --factory-startup ~/scratch-bm/mailjeep-20261117/game.blend -P render_still.py -- --out ~/scratch-bm/mailjeep-20261117
Skriver front.png og side.png; sett dem sammen med  python3 -I render_still.py --join <mappe>  (PIL, utenfor Blender).
"""
import math
import sys
from pathlib import Path


def join(folder):
    from PIL import Image, ImageDraw
    folder = Path(folder).expanduser()
    a, b = Image.open(folder / 'front.png'), Image.open(folder / 'side.png')
    out = Image.new('RGB', (a.width + b.width, max(a.height, b.height) + 28), (20, 20, 20))
    out.paste(a, (0, 28)); out.paste(b, (a.width, 28))
    ImageDraw.Draw(out).text((8, 8), 'SIGNAL / 47 mail jeep (Libau Media, CC BY 4.0, modified): front 3/4 and right side (carrier side)',
                             fill=(230, 230, 230))
    out.save(folder / 'still.png')
    print('MAILJEEP still', folder / 'still.png', out.size)


def render(out):
    import bpy
    from mathutils import Vector
    scene = bpy.context.scene
    scene.render.engine = 'BLENDER_EEVEE'
    scene.render.resolution_x, scene.render.resolution_y = 1100, 720
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    beacon = bpy.data.objects['SM_MailJeep_Beacon'].material_slots[0].material
    beacon.node_tree.nodes['Principled BSDF'].inputs['Emission Strength'].default_value = 4.0
    # Bakke: lys, støvet asfalt-/caliche-tone; himmel: blek ørkenhimmel.
    bpy.ops.mesh.primitive_plane_add(size=60, location=(0, 0, 0))
    ground = bpy.context.active_object
    mat = bpy.data.materials.new('Ground'); mat.use_nodes = True
    p = mat.node_tree.nodes['Principled BSDF']
    p.inputs['Base Color'].default_value = (0.36, 0.30, 0.22, 1); p.inputs['Roughness'].default_value = .95
    ground.data.materials.append(mat)
    world = scene.world or bpy.data.worlds.new('World'); scene.world = world
    world.use_nodes = True
    world.node_tree.nodes['Background'].inputs['Color'].default_value = (0.42, 0.55, 0.75, 1)
    world.node_tree.nodes['Background'].inputs['Strength'].default_value = 0.9
    bpy.ops.object.light_add(type='SUN', rotation=(math.radians(38), 0, math.radians(-35)))
    sun = bpy.context.active_object; sun.data.energy = 4.5; sun.data.angle = math.radians(1.5)
    bpy.ops.object.camera_add()
    cam = bpy.context.active_object; scene.camera = cam
    cam.data.lens = 50
    target = Vector((0, 0, 0.9))
    for name, at in (('front', Vector((5.2, 6.4, 1.55))), ('side', Vector((8.6, 0.0, 1.2)))):
        cam.location = at
        cam.rotation_euler = (target - at).to_track_quat('-Z', 'Y').to_euler()
        scene.render.filepath = str(Path(out) / (name + '.png'))
        bpy.ops.render.render(write_still=True)
    print('MAILJEEP rendered', out)


if __name__ == '__main__':
    args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    if args and args[0] == '--join':
        join(args[1])
    else:
        render(Path(args[args.index('--out') + 1] if '--out' in args else '~/scratch-bm/mailjeep-20261117').expanduser())
