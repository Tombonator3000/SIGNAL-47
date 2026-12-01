"""Previews of the slope plants (called by build_plants.py --preview <dir>). Cycles, CPU, a few threads.

- plants_lineup.png   every plant at LOD0 in a row in low sun, with a 1.8 m grey post for scale
- plants_lods.png     every plant at LOD0, LOD1 and LOD2 side by side (rows)
- plants_hill_350m.png / plants_hill_1500m.png  a 20-degree hillside with a gully, junipers dotted on it as the bake would put them
                      (denser in the gully and on the bench), creosote and mormon tea low; the game's field of view (90 degrees
                      across 1600 px), so a plant covers the pixels it would in the game. No haze: the game adds the range's.
"""
import math
import random
from pathlib import Path

import bpy
from mathutils import Vector

GROUND = (.30, .205, .145, 1)      # sun-lit bare soil, about sRGB 150,125,105 under the game's sun


def scene_setup(res=(1600, 900), samples=40):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.render.threads_mode = 'FIXED'
    sc.render.threads = 4
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.render.resolution_percentage = 100
    sc.view_settings.view_transform = 'AgX' if 'AgX' in [i.identifier for i in sc.view_settings.bl_rna.properties['view_transform'].enum_items] else 'Filmic'
    world = bpy.data.worlds.new('sky')
    world.use_nodes = True
    bg = world.node_tree.nodes['Background']
    bg.inputs['Color'].default_value = (.35, .5, .75, 1)
    bg.inputs['Strength'].default_value = .9
    sc.world = world
    sun = bpy.data.lights.new('sun', 'SUN')
    sun.energy = 4.0
    sun.angle = math.radians(1.0)
    so = bpy.data.objects.new('sun', sun)
    so.rotation_euler = (math.radians(55), 0, math.radians(35))
    sc.collection.objects.link(so)
    return sc


def ground_mat():
    m = bpy.data.materials.new('ground')
    m.use_nodes = True
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = GROUND
    b.inputs['Roughness'].default_value = .95
    return m


def plane(name, size, mat, rot=(0, 0, 0), loc=(0, 0, 0)):
    bpy.ops.mesh.primitive_plane_add(size=1, location=loc, rotation=rot)
    ob = bpy.context.active_object
    ob.name = name
    ob.scale = (size[0], size[1], 1)
    ob.data.materials.append(mat)
    return ob


def camera(loc, look, lens=18.0):
    cam = bpy.data.cameras.new('cam')
    cam.lens = lens
    cam.sensor_width = 36
    cam.clip_end = 20000
    ob = bpy.data.objects.new('cam', cam)
    bpy.context.scene.collection.objects.link(ob)
    ob.location = loc
    d = Vector(look) - Vector(loc)
    ob.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
    bpy.context.scene.camera = ob
    return ob


def place(src, loc, yaw=0.0, scale=1.0, coll=None):
    ob = bpy.data.objects.new(src.name + '_i', src.data)
    (coll or bpy.context.scene.collection).objects.link(ob)
    ob.location = loc
    ob.rotation_euler = (0, 0, yaw)
    ob.scale = (scale, scale, scale)
    return ob


def clear_scene():
    for ob in list(bpy.context.scene.collection.objects):
        bpy.context.scene.collection.objects.unlink(ob)
    for c in list(bpy.context.scene.collection.children):
        bpy.context.scene.collection.children.unlink(c)


def shot(path):
    bpy.context.scene.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)
    print('wrote', path, flush=True)


def render(objects, out, mats):
    out.mkdir(parents=True, exist_ok=True)
    names = []
    for (name, lod) in objects:
        if name not in names:
            names.append(name)
    gm = ground_mat()
    post_m = bpy.data.materials.new('post')
    post_m.use_nodes = True
    post_m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.35, .35, .35, 1)

    # 1. lineup
    clear_scene()
    scene_setup((1800, 760), 48)
    plane('g', (60, 30), gm)
    x = -15.0
    widths = {'Juniper': 4.0, 'Creosote': 2.0, 'MormonTea': 1.4, 'Yucca': 1.4, 'Grama': 1.6}
    for name in names:
        fam = name.split('_')[2]
        w = widths.get(fam, 2)
        place(objects[(name, 0)], (x + w / 2, 0, 0), yaw=.6)
        x += w + .5
    bpy.ops.mesh.primitive_cylinder_add(radius=.08, depth=1.8, location=(x + .5, 0, .9))
    bpy.context.active_object.data.materials.append(post_m)
    camera((x / 2 - 15 / 2 + 0.5, -17, 2.2), (x / 2 - 15 / 2 + 0.5, 0, 1.2), lens=28)
    shot(out / 'plants_lineup.png')

    # 2. LODs: rows of plants, columns LOD0, LOD1, LOD2
    clear_scene()
    scene_setup((1500, 1900), 32)
    plane('g', (60, 80), gm)
    for r, name in enumerate(names):
        fam = name.split('_')[2]
        w = max(widths.get(fam, 2), 1.6) * 1.15
        for lod in range(3):
            place(objects[(name, lod)], ((lod - 1) * 5.0, r * -5.0 + 17, 0), yaw=.6, scale=min(1.0, 3.6 / w))
    camera((0, 30, 60), (0, -1, 0), lens=40)
    shot(out / 'plants_lods.png')

    # 3. a hillside at the game's field of view
    rng = random.Random(7)
    clear_scene()
    scene_setup((1600, 900), 32)
    slope = math.radians(20)
    W, L = 1400.0, 900.0
    plane('hill', (W, L), gm, rot=(slope, 0, 0), loc=(0, 0, 0))
    plane('plain', (6000, 4000), gm, loc=(0, -L / 2 * math.cos(slope) - 2000, -L / 2 * math.sin(slope) - 1))

    def on_hill(u, v):
        # u across (x), v up the hill (-L/2 .. L/2)
        return Vector((u, v * math.cos(slope), v * math.sin(slope)))

    jun = [objects[('SM_SP_Juniper_A', 1)], objects[('SM_SP_Juniper_B', 1)]]
    jun_far = [objects[('SM_SP_Juniper_A', 2)], objects[('SM_SP_Juniper_B', 2)]]
    cre = objects[('SM_SP_Creosote_A', 2)]
    pts = []
    for _ in range(9000):
        u, v = rng.uniform(-W / 2, W / 2), rng.uniform(-L / 2, L / 2)
        gully = math.exp(-((u - 120 - .25 * v) / 45) ** 2)
        bench = math.exp(-((v - 150) / 40) ** 2)
        p = 0.18 + 1.4 * gully + .8 * bench
        if rng.random() < p * .35:
            pts.append((u, v, 'j'))
        elif v < -250 and rng.random() < .25:
            pts.append((u, v, 'c'))
    for far, dist in ((False, 350.0), (True, 1500.0)):
        coll = bpy.data.collections.new('plants%d' % int(dist))
        bpy.context.scene.collection.children.link(coll)
        for u, v, k in pts:
            loc = on_hill(u, v) + Vector((0, 0, -.1))
            if k == 'j':
                src = (jun_far if far else jun)[rng.random() < .45]
                place(src, loc, yaw=rng.uniform(0, 6.3), scale=rng.uniform(.75, 1.3) ** 1.4, coll=coll)
            else:
                place(cre, loc, yaw=rng.uniform(0, 6.3), scale=rng.uniform(.7, 1.25), coll=coll)
        cam = camera((0, -dist - L / 2 * math.cos(slope), 3.0), (0, 0, 60), lens=18)
        shot(out / ('plants_hill_%dm.png' % int(dist)))
        bpy.context.scene.collection.children.unlink(coll)
        bpy.context.scene.collection.objects.unlink(cam)
