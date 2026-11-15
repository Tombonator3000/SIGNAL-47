"""One small Eevee preview per prepared model (three-quarter view and a side view on a ground plane). Renders: run through q.py.

python3 ~/.claude/skills/signal47-nattskift/scripts/q.py blender -b -t 4 --python-exit-code 1 --python preview.py

Reads S47_TRIPO_1115_OUT/manifest.json (prepare.py) and writes <out>/previews/<role>_three.png and _side.png. The trailer is shown
at 18.3 m only (the four lengths differ only in the bare siding behind the second door).
"""
from pathlib import Path
import json
import math
import os

import bpy
from mathutils import Vector

OUT = Path(os.environ.get('S47_TRIPO_1115_OUT', str(Path.home() / 'Assets/tripo-20261115-unreal')))
ROLES = os.environ.get('S47_TRIPO_1115_PREVIEW', 'hereford,angus,charolais,singlewide_183').split(',')


def engine(scene):
    for name in ('BLENDER_EEVEE', 'BLENDER_EEVEE_NEXT'):
        try:
            scene.render.engine = name
            return name
        except TypeError:
            continue
    raise RuntimeError('no Eevee')


def shoot(row, folder):
    bpy.ops.wm.open_mainfile(filepath=str(OUT / row['blend']))
    scene = bpy.context.scene
    engine(scene)
    scene.render.resolution_x, scene.render.resolution_y = 640, 400
    scene.render.film_transparent = False
    world = bpy.data.worlds.new('PreviewSky')
    world.use_nodes = True
    world.node_tree.nodes['Background'].inputs['Color'].default_value = (.32, .36, .42, 1)
    world.node_tree.nodes['Background'].inputs['Strength'].default_value = .7
    scene.world = world
    lo, hi = Vector(row['bounds_blender_m'][0]), Vector(row['bounds_blender_m'][1])
    mid, size = (lo + hi) / 2, (hi - lo).length
    bpy.ops.mesh.primitive_plane_add(size=size * 6, location=(mid.x, mid.y, 0))
    ground = bpy.context.active_object
    mat = bpy.data.materials.new('PreviewGround')
    mat.use_nodes = True
    mat.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.36, .3, .24, 1)
    ground.data.materials.append(mat)
    sun = bpy.data.objects.new('Sun', bpy.data.lights.new('Sun', 'SUN'))
    sun.data.energy = 3.5
    sun.rotation_euler = (math.radians(50), 0, math.radians(35))
    scene.collection.objects.link(sun)
    cam = bpy.data.objects.new('Cam', bpy.data.cameras.new('Cam'))
    cam.data.lens = 40
    scene.collection.objects.link(cam)
    scene.camera = cam
    # Three-quarter from the front right (a cow's head and a trailer's door side), and straight from the side at eye height.
    for tag, d, up in (('three', Vector((1.0, 1.1, .55)), 0.), ('side', Vector((1.0, 0, .02)), .2)):
        d.normalize()
        cam.location = mid + d * size * 1.25 + Vector((0, 0, up))
        cam.rotation_euler = (mid - cam.location).to_track_quat('-Z', 'Y').to_euler()
        scene.render.filepath = str(folder / ('%s_%s.png' % (row['role'], tag)))
        bpy.ops.render.render(write_still=True)
    print('TRIPO1115 PREVIEW ' + row['role'], flush=True)


def main():
    manifest = json.loads((OUT / 'manifest.json').read_text())
    folder = OUT / 'previews'
    folder.mkdir(parents=True, exist_ok=True)
    for row in manifest['assets']:
        if row['role'] in ROLES:
            shoot(row, folder)


if __name__ == '__main__':
    main()
