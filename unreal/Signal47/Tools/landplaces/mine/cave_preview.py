"""LAND-PLACES-MINE runde 4: the mountain and the mine inside it, put together in Blender from cave_layout.json for our own look at the
layout (shapes only, flat colours: no Cosmos texture is used, nothing goes to an AI tool). The black shell is drawn RED: any red seen
from outside is a place where the mine would show through the rock. Also measures each mountain block's footprint at the ground
(footprints.json, for the truck's boxes in cave_layout.py).

  blender -b -P cave_preview.py -- <cave work dir> <round-3 export dir> [lift]
Writes <cave work>/preview/*.png and <cave work>/footprints.json; prints red pixel counts per outside view.
"""
import bpy, sys, json, math
from mathutils import Vector, Matrix
a = sys.argv[sys.argv.index('--') + 1:]
WORK, R3 = a[0], a[1]
LIFT = float(a[2]) if len(a) > 2 else 0.0
D = json.load(open(WORK + '/cave_layout.json'))
GROUND = -0.30
SINK = 1.6
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene


def mat(name, rgb):
    m = bpy.data.materials.new(name)
    m.diffuse_color = (*rgb, 1)
    return m


M = {'rock': mat('rock', (0.55, 0.45, 0.35)), 'red': mat('red', (1, 0, 0)), 'floor': mat('floor', (0.35, 0.28, 0.2)), 'wood': mat('wood', (0.4, 0.3, 0.2)),
     'own': mat('own', (0.6, 0.6, 0.55)), 'rust': mat('rust', (0.4, 0.2, 0.1)), 'ground': mat('ground', (0.7, 0.62, 0.5))}
cache = {}


def mesh_of(key):
    if key in cache:
        return cache[key]
    if key == 'Cube':
        bpy.ops.mesh.primitive_cube_add(size=1.0)
    else:
        name = D['survey'].get(key)
        path = (WORK + '/export/%s.fbx' % name) if name else (R3 + '/SM_LP_Mine_%s.fbx' % key)
        bpy.ops.import_scene.fbx(filepath=path)
    objs = list(bpy.context.selected_objects)
    meshes = [o for o in objs if o.type == 'MESH']
    me = bpy.data.meshes.new(key)
    import bmesh
    bm = bmesh.new()
    for o in meshes:
        d = o.data.copy()
        d.transform(o.matrix_world)   # the importer's own axis turn and unit scale, baked in
        bm.from_mesh(d)
        bpy.data.meshes.remove(d)
    bm.to_mesh(me)
    bm.free()
    for o in objs:
        bpy.data.objects.remove(o)
    cache[key] = me
    return me


def rot(yaw, pitch, roll):
    return (Matrix.Rotation(math.radians(yaw), 4, 'Z') @ Matrix.Rotation(math.radians(pitch), 4, 'Y') @ Matrix.Rotation(math.radians(roll), 4, 'X'))


def lift_at(y):
    return LIFT * min(1.0, max(0.0, (y - 6.0) / 3.0))


foot = {}
clips = []
for c in D['clips']:
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=((c[0] + c[1]) / 2, (c[2] + c[3]) / 2, (c[4] + c[5]) / 2 + (LIFT if c[6] else 0)))
    b = bpy.context.active_object
    b.scale = (c[1] - c[0], c[3] - c[2], c[5] - c[4])
    b.hide_render = True
    b.hide_viewport = True
    clips.append(b)
for i, p in enumerate(D['pieces']):
    me = mesh_of(p['key'])
    o = bpy.data.objects.new('p%03d_%s' % (i, p['key']), me)
    sc.collection.objects.link(o)
    z = p['z'] + (GROUND - SINK if p['group'] == 0 or p['group'] == 'ext' else lift_at(p['y']))
    S = Matrix.Diagonal((*p['s'], 1))
    o.matrix_world = Matrix.Translation((p['x'], p['y'], z)) @ Matrix(p['R']).to_4x4() @ S
    key = p['key']
    m = M['red'] if p['mat'] == 'black' else M['floor'] if p['mat'] == 'floor' else M['rust'] if p['mat'] == 'rust' else \
        M['rock'] if key in ('Cliff03', 'Cliff02', 'Cliff01', 'Basalt', 'Slab', 'Rock', 'Pebbles') else M['own'] if key in ('Car', 'Stack') else M['wood']
    o.material_slots and None
    o.data = me.copy() if p['mat'] or key == 'Cube' else me
    o.data.materials.clear()
    o.data.materials.append(m)
    if key in ('Cliff03', 'Cliff02', 'Basalt', 'Cliff01'):
        for b in clips:   # the material's clip boxes, as a cut here
            mo = o.modifiers.new('clip', 'BOOLEAN')
            mo.operation = 'DIFFERENCE'
            mo.object = b
            mo.solver = 'FLOAT'
    if p['group'] in ('ext', 0) and key in ('Cliff03', 'Cliff02', 'Basalt', 'Cliff01', 'Slab'):
        W = o.matrix_world
        pts = [W @ v.co for v in me.vertices]
        low = [q for q in pts if q.z < GROUND + 0.8]
        if low:
            foot[p['note'] + '@%.1f,%.1f' % (p['x'], p['y'])] = [round(min(q.x for q in low), 2), round(max(q.x for q in low), 2), round(min(q.y for q in low), 2), round(max(q.y for q in low), 2)]
# the round-3 pieces on their seats (as S47LandMine places them: Hill on the place's middle, the portal's on y 0.8; own ground ~ the sill - 0.3)
for name, x, y, z in (('Hill', 0, 0, 0), ('Portal', 0, 0.8, 0), ('Rail', 0, 0.8, 0), ('SignLabel', 0, 0.8, 0), ('HeapN', 3.0, -0.5, GROUND), ('HeapS', -3.5, -2.7, GROUND),
                      ('Car', 1.3, -3.3, GROUND), ('Stack', -1.85, -0.7, GROUND), ('Shed', 4.4, -3.8, GROUND)):
    me = mesh_of(name)
    o = bpy.data.objects.new('r3_' + name, me)
    sc.collection.objects.link(o)
    o.location = (x, y, z)
    if name == 'Hill':   # the game clips its back slope out of the drift (M_MineCave_HillClip)
        for b in clips:
            mo = o.modifiers.new('clip', 'BOOLEAN')
            mo.operation = 'DIFFERENCE'
            mo.object = b
            mo.solver = 'FLOAT'
    if name in ('Adit', 'Void'):
        o.hide_render = True
    if not me.materials:
        me.materials.append(M['own'])
    else:
        me.materials.clear(); me.materials.append(M['own'])
bpy.ops.mesh.primitive_plane_add(size=600, location=(0, 0, GROUND))
g = bpy.context.active_object
g.data.materials.append(M['ground'])
json.dump(foot, open(WORK + '/footprints.json', 'w'), indent=1)

sc.render.engine = 'BLENDER_WORKBENCH'
sc.display.shading.light = 'STUDIO'
sc.display.shading.color_type = 'MATERIAL'
sc.display.shading.show_shadows = True
sc.display.shading.show_cavity = True
sc.render.resolution_x, sc.render.resolution_y = 960, 600
cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam'))
sc.collection.objects.link(cam)
sc.camera = cam
import os
os.makedirs(WORK + '/preview', exist_ok=True)


def shot(name, eye, at, lens=28, red=True):
    dg = bpy.context.evaluated_depsgraph_get()
    hit = sc.ray_cast(dg, Vector(eye), (Vector(at) - Vector(eye)).normalized())
    print('RAY', name, hit[0], hit[4].name if hit[0] else '', [round(v, 2) for v in hit[1]] if hit[0] else '')
    cam.location = Vector(eye)
    cam.rotation_euler = (Vector(at) - cam.location).to_track_quat('-Z', 'Y').to_euler()
    cam.data.lens = lens
    cam.data.clip_end = 3000
    sc.render.filepath = WORK + '/preview/' + name + '.png'
    bpy.ops.render.render(write_still=True)
    if red:
        img = bpy.data.images.load(sc.render.filepath)
        px = list(img.pixels)
        n = sum(1 for i in range(0, len(px), 4) if px[i] > 0.6 and px[i + 1] < 0.15 and px[i + 2] < 0.15)
        print('RED', name, n)


E = GROUND + 1.62
# outside: the player's line from the east-north-east is model -y (the front); also round
shot('front-40', (0, -40, E), (0, 8, 6), 24)
shot('front-12', (2, -12, E), (0, 6, 3), 24)
shot('front-300', (0, -300, E + 2), (0, 10, 8), 50)
shot('west-40', (-40, 6, E), (0, 10, 5), 24)
shot('east-40', (40, 6, E), (0, 10, 5), 24)
shot('back-60', (0, 70, E), (0, 15, 5), 24)
shot('top', (0, 12, 120), (0, 12.01, 0), 30)
shot('high-ne', (35, -35, 30), (0, 12, 2), 28)
# inside (shapes only: the red is the shell)
shot('in-mouth', (0, -1.0, 1.62), (0, 10, 1.2), 18, False)
shot('in-drift', (0, 6.0, 1.62), (0, 15, 1.0), 16, False)
shot('in-room-sw', (-0.3, 15.6, 1.62), (1.5, 21, 0.6), 14, False)
shot('in-room-winze', (0.2, 17.6, 1.62), (1.6, 19.1, 0), 18, False)
shot('in-room-gallery', (1.5, 19.5, 1.62), (-3.5, 18, 0.8), 16, False)
for o in list(sc.objects):
    if o.type == 'MESH' and ((o.data.materials and o.data.materials[0].name == 'red') or any(k in o.name for k in ('Cliff', 'Basalt', 'Hill', 'Planks'))):
        o.hide_render = True
shot('xray-top', (0, 12, 60), (0, 12.01, 0), 30, False)
print('DONE preview')
