"""Eevee-forhåndsvisning av Alderete V2 fra Alderete_V2.blend. Renderer: kjør gjennom q.py.

python3 ~/.claude/skills/signal47-nattskift/scripts/q.py blender -b <ut>/Alderete_V2.blend -t 4 --python preview.py
Bilder: <ut>/previews/alderete_v2_{tun,t2_d07,t1}.png. Planakse som plan.py (x øst, y bakover, h opp), øyehøyde 1,65 m.
"""
import math
import os
from pathlib import Path

import bpy
from mathutils import Vector

OUT = Path(os.environ.get('S47_ALDERETE_OUT', str(Path.home() / 'Assets/tripo-20261115-unreal/alderete')))
SHOTS = OUT / 'previews'
SHOTS.mkdir(parents=True, exist_ok=True)


def m(px, py, h):
    return Vector((px - 6.0, py - 4.5, h))


sc = bpy.context.scene
for o in bpy.data.objects:
    if o.name.startswith('UCX_') or o.name == 'SM_Alderete_DoorLeaf':
        o.hide_render = True
sc.render.engine = 'BLENDER_EEVEE' if 'BLENDER_EEVEE' in [e.identifier for e in bpy.types.RenderSettings.bl_rna.properties['engine'].enum_items] else 'BLENDER_EEVEE_NEXT'
sc.render.resolution_x, sc.render.resolution_y = 1280, 720
try:
    sc.eevee.taa_render_samples = 24
except AttributeError:
    pass
sc.view_settings.view_transform = 'AgX' if 'AgX' in [i.identifier for i in sc.view_settings.bl_rna.properties['view_transform'].enum_items] else 'Filmic'

# Bakken: flat jord rundt tunet, litt under ferdig gulv (PadY ligger 0,18 over høyeste terreng).
gm = bpy.data.meshes.new('Ground')
gm.from_pydata([m(-40, -40, -.18), m(50, -40, -.18), m(50, 50, -.18), m(-40, 50, -.18)], [], [(0, 1, 2, 3)])
g = bpy.data.objects.new('Ground', gm)
sc.collection.objects.link(g)
gmat = bpy.data.materials.new('Dirt')
gmat.use_nodes = True
gmat.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.30, .22, .15, 1)
gmat.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value = 1
gm.materials.append(gmat)

world = bpy.data.worlds.new('Sky')
sc.world = world
world.use_nodes = True
bg = world.node_tree.nodes['Background']


def light(kind, name, at, energy, color, size=.2, rot=None):
    ld = bpy.data.lights.new(name, kind)
    ld.energy = energy
    ld.color = color
    if kind == 'SUN':
        ld.angle = math.radians(1.5)
    else:
        ld.shadow_soft_size = size
    ob = bpy.data.objects.new(name, ld)
    ob.location = at
    if rot:
        ob.rotation_euler = rot
    sc.collection.objects.link(ob)
    return ob


cam_data = bpy.data.cameras.new('Eye')
cam = bpy.data.objects.new('Eye', cam_data)
sc.collection.objects.link(cam)
sc.camera = cam


def look(at, target, lens=24):
    cam.location = at
    cam.rotation_euler = (target - at).to_track_quat('-Z', 'Y').to_euler()
    cam_data.lens = lens


def shot(name):
    sc.render.filepath = str(SHOTS / f'alderete_v2_{name}.png')
    bpy.ops.render.render(write_still=True)
    print('SHOT', sc.render.filepath, flush=True)


# 1: tunet i skumring, fra spillerhøyde sørøst for verandaen, med T2 og reposet i bildet.
sun = light('SUN', 'Sun', m(0, 0, 20), 2.2, (1.0, .72, .5), rot=(math.radians(78), 0, math.radians(-120)))
bg.inputs['Color'].default_value = (.20, .22, .30, 1)
bg.inputs['Strength'].default_value = .9
look(m(19.5, -11.0, 1.65), m(8.0, 4.0, 2.6), 24)
shot('tun')

# 2: natt mot D07: månelys, én varm lampe over døra på reposet.
sun.data.energy = .25
sun.data.color = (.55, .65, 1.0)
bg.inputs['Color'].default_value = (.02, .025, .05, 1)
bg.inputs['Strength'].default_value = 1
light('POINT', 'Lamp', m(12.35, 7.2, 5.05), 60, (1.0, .62, .32), .05)
light('POINT', 'Inside', m(9.0, 7.2, 4.4), 40, (1.0, .7, .4), .2)
look(m(16.6, 2.2, 1.65), m(12.4, 7.2, 3.6), 22)
shot('t2_d07')

# 3: T1 fra stua, med lyset inne.
light('POINT', 'Stue', m(3.6, 2.0, 2.3), 120, (1.0, .78, .55), .3)
light('POINT', 'Repos', m(1.2, 7.6, 4.8), 60, (1.0, .78, .55), .3)
look(m(4.6, .9, 1.65), m(1.1, 5.2, 1.9), 18)
shot('t1')
