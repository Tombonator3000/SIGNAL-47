"""GEAR-MODELS-20261115: one 3/4 preview per prop, Eevee, 1024 px, neutral studio light, made from the exported FBX and
the baked maps (what Unreal gets, not the procedural source). Also a small view per emissive prop with its emissive
slots on in dim light (for the contact sheet). Rendering: always through the engine queue.

    python3 ~/.claude/skills/signal47-nattskift/scripts/q.py /home/tom/.local/bin/blender -b -P preview.py -- all

Writes previews/<prop>_34.png here and ~/Assets/gear-20261122/previews/<prop>_lit.png, previews.json.
"""
import json
import math
import os
import sys

import bpy
from mathutils import Euler, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gearlib as L  # noqa: E402

OUT = os.path.join(HERE, 'previews')
LIT = os.path.join(L.ASSETS, 'previews')
VIEWS = {
    'lantern': {'dir': 'Lantern', 'fbx': ['SM_Lantern'], 'az': -112, 'el': 16, 'on': {}, 'lit': {'Bulb': 12.0, 'Globe': 3.0}},
    'cup': {'dir': 'Cup', 'fbx': ['SM_Cup'], 'az': -118, 'el': 38, 'on': {}, 'lit': None},
    'cigarette': {'dir': 'Cigarette', 'fbx': ['SM_Cigarette_Pack', 'SM_Cigarette_Lighter', 'SM_Cigarette'], 'az': -100, 'el': 30,
                  'place': {'SM_Cigarette_Pack': ((0.0, 0.0, 0.0), -16), 'SM_Cigarette_Lighter': ((0.052, 0.016, 0.0), -10),
                            'SM_Cigarette': ((-0.040, -0.036, 0.0040), -8)},
                  'on': {'Ember': 6.0}, 'lit': {'Ember': 14.0}},
    'flood': {'dir': 'Floodlight', 'fbx': ['SM_Floodlight'], 'az': 64, 'el': 16, 'wall': True, 'on': {},
              'lit': {'LampFace_01': 10.0, 'LampFace_02': 10.0}},
}


def tex_files(d, name):
    t = os.path.join(L.ASSETS, d, 'Textures')
    out = {}
    for m in ('BaseColor', 'Normal', 'ORM', 'Emissive'):
        p = os.path.join(t, 'T_%s_%s.png' % (name, m))
        if os.path.isfile(p):
            out[m] = p
    return out


def flat(name, rgb, rough=0.8):
    m = bpy.data.materials.new(name)
    g = L.G(m)
    o = g.node('ShaderNodeOutputMaterial')
    b = g.node('ShaderNodeBsdfPrincipled')
    g.set(b.inputs['Base Color'], rgb)
    g.set(b.inputs['Roughness'], rough)
    g.nt.links.new(b.outputs['BSDF'], o.inputs['Surface'])
    return m


def set_of(d):
    """mesh -> its texture set, from the prop's build.json (one set per prop in the first rounds: the prop's own name)."""
    try:
        with open(os.path.join(L.ASSETS, d, 'build.json')) as f:
            return {e['mesh']: e.get('set', d) for e in json.load(f)['exports']}
    except (OSError, ValueError, KeyError):
        return {}


def scene_for(key, v, lit):
    L.reset()
    sc = bpy.context.scene
    emis = (v['lit'] or {}) if lit else v['on']
    sets = set_of(v['dir'])
    mats = {}

    def mat(tset, slot):
        if (tset, slot) not in mats:
            m, bsdf = L.slot_material('pv_%s_%s' % (tset, slot), tex_files(v['dir'], tset), slot, emissive_strength=emis.get(slot, 0.0))
            if slot == 'Globe':
                bsdf.inputs['Alpha'].default_value = 0.15
                m.surface_render_method = 'BLENDED'
            mats[(tset, slot)] = m
        return mats[(tset, slot)]
    objs = []
    for name in v['fbx']:
        tset = sets.get(name, v['dir'])
        bpy.ops.import_scene.fbx(filepath=os.path.join(L.ASSETS, v['dir'], name + '.fbx'))
        for ob in list(bpy.context.selected_objects):
            if ob.name.startswith('UCX_'):
                bpy.data.objects.remove(ob)
                continue
            for s in ob.material_slots:
                base = s.material.name.split('.')[0] if s.material else 'Body'
                s.material = mat(tset, base)
            if 'place' in v and name in v['place']:
                loc, yaw = v['place'][name]
                ob.location = loc
                ob.rotation_euler = Euler((0, 0, math.radians(yaw)))
            objs.append(ob)
    bpy.context.view_layer.update()
    pts = [ob.matrix_world @ Vector(c) for ob in objs for c in ob.bound_box]
    lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    c, R = (lo + hi) / 2, (hi - lo).length / 2
    # backdrop: a floor under the prop, or the wall the flood hangs on
    grey = L.lin((0.47, 0.47, 0.47))
    bpy.ops.mesh.primitive_plane_add(size=1)
    bd = bpy.context.active_object
    # the wall behind the flood a warmer, lighter plaster so the grey wall plate and arm read against it
    bd.data.materials.append(flat('backdrop', L.lin((0.60, 0.57, 0.52)) if v.get('wall') else grey))
    if v.get('wall'):
        bd.rotation_euler = Euler((0, math.radians(90), 0))
        bd.location = (lo.x - 0.0005, c.y, c.z)
        bd.scale = (R * 30, R * 30, 1)
    else:
        bd.location = (c.x, c.y, lo.z)
        bd.scale = (R * 40, R * 40, 1)
    w = bpy.data.worlds.new('studio')
    sc.world = w
    if w.node_tree is None:
        w.use_nodes = True
    bg = w.node_tree.nodes['Background']
    bg.inputs['Color'].default_value = grey if not lit else L.lin((0.05, 0.055, 0.07))
    bg.inputs['Strength'].default_value = 1.0 if not lit else 0.6
    # camera on the 3/4 line, framed on the bounding sphere
    az, el = math.radians(v['az']), math.radians(v['el'])
    d = Vector((math.cos(az) * math.cos(el), math.sin(az) * math.cos(el), math.sin(el)))
    cam_data = bpy.data.cameras.new('cam')
    cam_data.lens = 70
    cam = bpy.data.objects.new('cam', cam_data)
    sc.collection.objects.link(cam)
    fov = 2 * math.atan(18 / cam_data.lens)
    dist = R / math.sin(fov / 2) * 1.04
    cam.location = c + d * dist
    cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
    cam_data.clip_start, cam_data.clip_end = dist * 0.02, dist * 20
    sc.camera = cam
    # three area lights, power by distance so every prop gets the same exposure
    D = max(dist, 0.3)
    for name, daz, delv, k, size in (('key', -48, 42, 1.0, 0.45), ('fill', 70, 12, 0.32, 0.9), ('rim', 175, 48, 0.7, 0.4)):
        a2, e2 = math.radians(v['az'] + daz), math.radians(delv)
        dd = Vector((math.cos(a2) * math.cos(e2), math.sin(a2) * math.cos(e2), math.sin(e2)))
        ld = bpy.data.lights.new(name, 'AREA')
        ld.energy = 6.5 * k * D * D * (0.22 if lit else 1.0)
        ld.size = size * D
        ld.use_temperature = True
        ld.temperature = 6500
        lo_ = bpy.data.objects.new(name, ld)
        sc.collection.objects.link(lo_)
        lo_.location = c + dd * D
        lo_.rotation_euler = (-dd).to_track_quat('-Z', 'Y').to_euler()
    r = sc.render
    r.resolution_x = r.resolution_y = 1024 if not lit else 512
    r.resolution_percentage = 100
    r.image_settings.file_format = 'PNG'
    r.image_settings.color_mode = 'RGB'
    r.film_transparent = False
    sc.view_settings.view_transform = 'Standard'
    sc.view_settings.look = 'None'
    return sc


def render(sc, path):
    sc.render.filepath = path
    try:
        sc.render.engine = 'BLENDER_EEVEE'
        sc.eevee.taa_render_samples = 64
        try:
            sc.eevee.use_raytracing = True
        except AttributeError:
            pass
        bpy.ops.render.render(write_still=True)
        if os.path.isfile(path):
            return 'BLENDER_EEVEE'
    except Exception as e:  # noqa: BLE001 (no GPU context: Cycles instead, said in the report)
        print('GEAR eevee failed:', e, flush=True)
    sc.render.engine = 'CYCLES'
    L.use_gpu(sc)
    sc.cycles.samples = 128
    bpy.ops.render.render(write_still=True)
    return 'CYCLES'


def main():
    keys = [a for a in L.script_args() if not a.startswith('--')]
    if not keys or 'all' in keys:
        keys = list(VIEWS)
    os.makedirs(OUT, exist_ok=True)
    os.makedirs(LIT, exist_ok=True)
    rp = os.path.join(LIT, 'previews.json')
    try:
        rep = json.load(open(rp))
    except (OSError, ValueError):
        rep = {}
    for k in keys:
        v = VIEWS[k]
        sc = scene_for(k, v, False)
        p = os.path.join(OUT, '%s_34.png' % k)
        rep[k] = {'preview': os.path.relpath(p, HERE), 'engine': render(sc, p)}
        if v['lit']:
            sc = scene_for(k, v, True)
            q = os.path.join(LIT, '%s_lit.png' % k)
            rep[k]['lit'] = q
            rep[k]['lit_engine'] = render(sc, q)
        print('GEAR preview', k, rep[k], flush=True)
    with open(rp, 'w') as f:
        json.dump(rep, f, indent=1)


if __name__ == '__main__':
    try:
        main()
    except Exception:
        import traceback
        traceback.print_exc()
        sys.stdout.flush()
        sys.exit(1)
