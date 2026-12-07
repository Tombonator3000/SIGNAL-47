"""Bygger kjøleveggen (kasse, dørblad, trådhylle) fra cooler_geom.py og eksporterer FBX for Unreal.

  blender -b --factory-startup -P build_cooler_wall.py -- UTMAPPE [--ao]

Skriver SM_CalicheLift_Cooler{Case,Door,Shelf}.fbx (med UCX-bokser) og *_LOD1.fbx, cooler_wall.blend (med en
sammensatt visning i samlingen «Montert») og build_stats.json. Med --ao bakes også T_CalicheLift_Cooler_AO.png
(Cycles på CPU), som paint_cooler.py ganger inn i BC.
"""
import json, math, sys, time
from pathlib import Path

import bpy
import bmesh

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import cooler_geom as cg

args = sys.argv[sys.argv.index('--') + 1:]
OUT = Path(args[0]).resolve()
OUT.mkdir(parents=True, exist_ok=True)
BAKE_AO = '--ao' in args
T0 = time.time()

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = 1.0

TEX = {k: OUT / ('T_CalicheLift_Cooler_%s.png' % k) for k in ('BC', 'N', 'R', 'M')}


def image(key, colorspace):
    if not TEX[key].is_file():
        return None
    img = bpy.data.images.load(str(TEX[key]), check_existing=True)
    img.colorspace_settings.name = colorspace
    return img


def make_material(name):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    nt.nodes.clear()
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    if name == cg.SLOT_GLASS:           # bare for forhåndsvisning: speiling over gjennomsikt
        fres = nt.nodes.new('ShaderNodeFresnel')
        fres.inputs['IOR'].default_value = 1.5
        tr = nt.nodes.new('ShaderNodeBsdfTransparent')
        tr.inputs['Color'].default_value = (0.86, 0.92, 0.9, 1)
        gl = nt.nodes.new('ShaderNodeBsdfGlossy')
        gl.inputs['Roughness'].default_value = 0.03
        mix = nt.nodes.new('ShaderNodeMixShader')
        nt.links.new(fres.outputs[0], mix.inputs[0])
        nt.links.new(tr.outputs[0], mix.inputs[1])
        nt.links.new(gl.outputs[0], mix.inputs[2])
        nt.links.new(mix.outputs[0], out.inputs['Surface'])
        mat.diffuse_color = (0.6, 0.75, 0.75, 0.25)
        return mat
    bsdf = nt.nodes.new('ShaderNodeBsdfPrincipled')
    nt.links.new(bsdf.outputs[0], out.inputs['Surface'])
    bc = image('BC', 'sRGB')
    if bc:
        t = nt.nodes.new('ShaderNodeTexImage')
        t.image = bc
        nt.links.new(t.outputs['Color'], bsdf.inputs['Base Color'])
        if name == cg.SLOT_LIT:
            nt.links.new(t.outputs['Color'], bsdf.inputs['Emission Color'])
            bsdf.inputs['Emission Strength'].default_value = 3.2
        for key, sock in (('R', 'Roughness'), ('M', 'Metallic')):
            im = image(key, 'Non-Color')
            if im:
                tn = nt.nodes.new('ShaderNodeTexImage')
                tn.image = im
                nt.links.new(tn.outputs['Color'], bsdf.inputs[sock])
        nm = image('N', 'Non-Color')
        if nm:
            tn = nt.nodes.new('ShaderNodeTexImage')
            tn.image = nm
            nn = nt.nodes.new('ShaderNodeNormalMap')
            nt.links.new(tn.outputs['Color'], nn.inputs['Color'])
            nt.links.new(nn.outputs['Normal'], bsdf.inputs['Normal'])
    else:
        bsdf.inputs['Base Color'].default_value = (0.9, 0.95, 1, 1) if name == cg.SLOT_LIT else (0.7, 0.68, 0.6, 1)
    return mat


MATS = {n: make_material(n) for n in (cg.SLOT_FRAME, cg.SLOT_LIT, cg.SLOT_GLASS)}
parts, atlas, spec = cg.build()
SHARP = math.radians(62)


def make_object(m):
    verts, faces, uvs, slots, soft = cg.resolve(m)
    me = bpy.data.meshes.new(m.name)
    me.from_pydata(verts, [], faces)
    for s in m.slots:
        me.materials.append(MATS[s])
    uv = me.uv_layers.new(name='UVMap')
    att = me.attributes.new(name='soft', type='INT', domain='FACE')
    for p, fu, sl, so in zip(me.polygons, uvs, slots, soft):
        p.material_index = sl
        att.data[p.index].value = 1 if so else 0
        for li, t in zip(p.loop_indices, fu):
            uv.data[li].uv = t
    bm = bmesh.new()
    bm.from_mesh(me)
    lay = bm.faces.layers.int.get('soft')
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    for f in bm.faces:
        f.smooth = True
    for e in bm.edges:
        if len(e.link_faces) == 2:
            a, b = e.link_faces
            e.smooth = (a[lay] and b[lay]) or e.calc_face_angle(0.0) < SHARP
    bm.to_mesh(me)
    bm.free()
    me.attributes.remove(me.attributes['soft'])
    ob = bpy.data.objects.new(m.name, me)
    scene.collection.objects.link(ob)
    bpy.context.view_layer.objects.active = ob
    mod = ob.modifiers.new('wn', 'WEIGHTED_NORMAL')
    mod.keep_sharp = True
    mod.weight = 50
    bpy.ops.object.modifier_apply(modifier=mod.name)
    return ob


def make_ucx(name, k, lo, hi):
    me = bpy.data.meshes.new('UCX_%s_%02d' % (name, k))
    v = [(x, y, z) for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])]
    me.from_pydata(v, [], [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)])
    ob = bpy.data.objects.new(me.name, me)
    scene.collection.objects.link(ob)
    ob.display_type = 'WIRE'
    ob.hide_render = True
    return ob


def export(objs, path):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE', use_tspace=True)


stats = {'meshes': {}, 'atlas': {'size': cg.S, 'px_per_m': cg.PPM, 'rects': len(atlas.rects), 'rows_used': spec['atlas_rows_used']}}
OBJ = {}
for key, part in parts.items():
    lod0, lod1 = make_object(part.m[0]), make_object(part.m[1])
    ucx = [make_ucx(part.name, i + 1, lo, hi) for i, (lo, hi) in enumerate(part.ucx)]
    export([lod0] + ucx, OUT / (part.name + '.fbx'))
    export([lod1], OUT / (part.name + '_LOD1.fbx'))
    OBJ[key] = lod0
    for ob in (lod0, lod1):
        me = ob.data
        me.calc_loop_triangles()
        co = [v.co for v in me.vertices]
        uvs = [d.uv for d in me.uv_layers[0].data]
        stats['meshes'][ob.name] = {
            'tris': len(me.loop_triangles), 'verts': len(me.vertices),
            'min_m': [round(min(c[i] for c in co), 4) for i in range(3)], 'max_m': [round(max(c[i] for c in co), 4) for i in range(3)],
            'uv_min': [round(min(u[i] for u in uvs), 4) for i in range(2)], 'uv_max': [round(max(u[i] for u in uvs), 4) for i in range(2)],
            'slots': [s.name for s in ob.material_slots], 'ucx': len(ucx) if ob is lod0 else 0}
    lod1.hide_render = True
    lod1.hide_viewport = True
    for u in ucx:
        u.hide_viewport = True

# sammensatt visning (ikke eksportert): fire dører og tjue hyller som lenkede kopier
col = bpy.data.collections.new('Montert')
scene.collection.children.link(col)
for d in spec['doors']:
    o = bpy.data.objects.new('Vis_Door_%d' % d['door'], OBJ['door'].data)
    o.location = d['hinge_m']
    col.objects.link(o)
for s in spec['shelves']:
    o = bpy.data.objects.new('Vis_Shelf_%d_%d' % (s['door'], s['level']), OBJ['shelf'].data)
    o.location = s['at_m']
    col.objects.link(o)

n = {k: stats['meshes'][parts[k].name]['tris'] for k in parts}
n1 = {k: stats['meshes'][parts[k].name + '_LOD1']['tris'] for k in parts}
stats['assembled_tris'] = {'LOD0': n['case'] + 4 * n['door'] + 20 * n['shelf'], 'LOD1': n1['case'] + 4 * n1['door'] + 20 * n1['shelf']}

if BAKE_AO:
    scene.render.engine = 'CYCLES'
    scene.cycles.device = 'CPU'
    scene.cycles.samples = 24
    scene.render.bake.margin = 6
    scene.render.bake.use_clear = False
    world = bpy.data.worlds.new('w')
    scene.world = world
    try:
        world.light_settings.distance = 0.20
    except Exception as e:
        print('AO-avstand ikke satt:', e)
    ao = bpy.data.images.new('T_CalicheLift_Cooler_AO', 2048, 2048, alpha=False)
    ao.generated_color = (1, 1, 1, 1)
    for mat in MATS.values():
        tn = mat.node_tree.nodes.new('ShaderNodeTexImage')
        tn.image = ao
        mat.node_tree.nodes.active = tn
    vis = [o for o in col.objects]
    for key, ob in OBJ.items():
        t = time.time()
        for o in list(OBJ.values()) + vis:
            o.hide_render = o is not ob
        bpy.ops.object.select_all(action='DESELECT')
        ob.select_set(True)
        bpy.context.view_layer.objects.active = ob
        bpy.ops.object.bake(type='AO')
        print('AO', key, round(time.time() - t, 1), 's', flush=True)
    for o in list(OBJ.values()) + vis:
        o.hide_render = False
    OBJ['door'].hide_render = OBJ['shelf'].hide_render = True       # originalene står i origo; visningen bruker kopiene
    ao.filepath_raw = str(OUT / 'T_CalicheLift_Cooler_AO.png')
    ao.file_format = 'PNG'
    ao.save()
    for mat in MATS.values():
        for nd in [nd for nd in mat.node_tree.nodes if nd.type == 'TEX_IMAGE' and nd.image == ao]:
            mat.node_tree.nodes.remove(nd)
else:
    OBJ['door'].hide_render = OBJ['shelf'].hide_render = True

stats['seconds'] = round(time.time() - T0, 1)
(OUT / 'build_stats.json').write_text(json.dumps(stats, indent=1))
bpy.ops.wm.save_as_mainfile(filepath=str(OUT / 'cooler_wall.blend'))
print(json.dumps(stats['assembled_tris']), {k: v['tris'] for k, v in stats['meshes'].items()}, 'tid', stats['seconds'], flush=True)
