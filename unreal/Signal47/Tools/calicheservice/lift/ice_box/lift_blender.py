"""Blender-delen for soda_machine og ice_box: mesh fra spesifikasjonen, FBX (LOD0, LOD1, UCX), forhaandsvisning og kontroll.

  blender -b --factory-startup -P lift_blender.py -- SPEC.py UTMAPPE [SPEC2.py UTMAPPE2 ...] [--stages build,preview,check]

Kartene males foerst med paint_<navn>.py (venv, utenfor Blender). Flere objekter kan kjedes i ett kall (ett koeslipp).
Bare gjennom Blender-koeen (q.py) og bare naar BLENDER_OK finnes. Forhaandsvisning: Cycles paa CPU, 960 x 540.
Samme fil ligger i lift/soda_machine/ og lift/ice_box/.
"""
import bpy
import importlib
import json
import math
import os
import sys
import time
import numpy as np
from mathutils import Vector

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import liftkit as K


def img(path, data=False):
    im = bpy.data.images.load(path, check_existing=True)
    if data:
        im.colorspace_settings.name = 'Non-Color'
    return im


def material(name, S, OUT, emis):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    b = nt.nodes['Principled BSDF']

    def tex(suffix, data):
        n = nt.nodes.new('ShaderNodeTexImage')
        n.image = img(os.path.join(OUT, S.TSET + suffix + '.png'), data)
        return n
    bc = tex('_BC', False)
    nt.links.new(bc.outputs['Color'], b.inputs['Base Color'])
    nt.links.new(tex('_R', True).outputs['Color'], b.inputs['Roughness'])
    nt.links.new(tex('_M', True).outputs['Color'], b.inputs['Metallic'])
    nm = nt.nodes.new('ShaderNodeNormalMap')
    nt.links.new(tex('_N', True).outputs['Color'], nm.inputs['Color'])
    nt.links.new(nm.outputs['Normal'], b.inputs['Normal'])
    if emis:
        nt.links.new(bc.outputs['Color'], b.inputs['Emission Color'])
        b.inputs['Emission Strength'].default_value = 1.0
    return m


def make_object(name, V, N, UV, F, SL, mats):
    me = bpy.data.meshes.new(name)
    me.from_pydata(V.tolist(), [], F.tolist())
    me.update()
    li = np.zeros(len(me.loops), np.int32)
    me.loops.foreach_get('vertex_index', li)
    uv = me.uv_layers.new(name='UVMap')
    uv.data.foreach_set('uv', UV[li].astype(np.float32).ravel())
    for m in mats:
        me.materials.append(m)
    me.polygons.foreach_set('material_index', SL.astype(np.int32))
    me.polygons.foreach_set('use_smooth', np.ones(len(me.polygons), bool))
    me.normals_split_custom_set_from_vertices(N.tolist())
    me.update()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def only(*obs):
    bpy.ops.object.select_all(action='DESELECT')
    for o in obs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = obs[0]


def export_fbx(path, obs):
    keep = [tuple(o.location) for o in obs]
    piv = keep[0]
    for o in obs:
        o.location = Vector(o.location) - Vector(piv)
    only(*obs)
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={'MESH'}, apply_unit_scale=True, apply_scale_options='FBX_SCALE_UNITS',
                             axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE', use_tspace=True, add_leaf_bones=False, path_mode='AUTO')
    for o, l in zip(obs, keep):
        o.location = l


def ucx_box(name, lo, hi, origin):
    lo, hi = np.array(lo, float), np.array(hi, float)
    c = [(x, y, z) for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])]
    f = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(np.array(p) - np.array(origin)) for p in c], [], f)
    me.update()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    ob.location = origin
    return ob


def job(spec_path, OUT, stages):
    d = os.path.dirname(os.path.abspath(spec_path))
    if d not in sys.path:
        sys.path.insert(0, d)
    S = importlib.import_module(os.path.splitext(os.path.basename(spec_path))[0])
    os.makedirs(OUT, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.unit_settings.system = 'METRIC'
    k0, k1 = S.kits(os.path.join(OUT, 'layout.json'))
    slots = sorted({s for M in S.MESHES for s in M['slots']}, key=lambda s: s != S.MAT)
    mats = {s: material(s, S, OUT, s != S.MAT and 'Panel' in s) for s in slots}
    rep = dict(name=S.NAME, px_per_m=round(k0.D, 1), atlas_fill=round(k0.fill, 3), meshes={})
    lod0, lod1, ucxs = {}, {}, {}
    for M in S.MESHES:
        nm = M['mesh']
        V, N, UV, F, SL = k0.data(nm, M['slots'])
        lod0[nm] = make_object(nm, V, N, UV, F, SL, [mats[s] for s in M['slots']])
        lod0[nm].location = M['origin']
        V1, N1, UV1, F1, SL1 = k1.data(nm, M['slots'])
        lod1[nm] = make_object(nm + '_LOD1', V1, N1, UV1, F1, SL1, [mats[s] for s in M['slots']])
        lod1[nm].location = M['origin']
        ucxs[nm] = [ucx_box('UCX_%s_%02d' % (nm, i + 1), lo, hi, M['origin']) for i, (lo, hi) in enumerate(M.get('ucx', []))]
        rep['meshes'][nm] = dict(tris=[len(F), len(F1)], verts=[len(V), len(V1)], bounds_local_m=[V.min(0).round(4).tolist(), V.max(0).round(4).tolist()],
                                 origin=list(M['origin']), slots=M['slots'], ucx=[[list(lo), list(hi)] for lo, hi in M.get('ucx', [])])
    if 'build' in stages:
        for M in S.MESHES:
            nm = M['mesh']
            export_fbx(os.path.join(OUT, nm + '.fbx'), [lod0[nm]] + ucxs[nm])
            export_fbx(os.path.join(OUT, nm + '_LOD1.fbx'), [lod1[nm]])
        json.dump(rep, open(os.path.join(OUT, 'build_report.json'), 'w'), indent=1)
        print('@@BUILD@@' + json.dumps(rep))
    for o in list(lod1.values()) + [u for us in ucxs.values() for u in us]:
        o.hide_render = True
        o.hide_set(True)
    if 'preview' in stages:
        preview(S, OUT, lod0, mats)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, S.NAME + '.blend'))
    if 'check' in stages:
        check(S, OUT, rep)


def preview(S, OUT, objs, mats):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = 96
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 4
    sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = 960, 540, 100
    sc.view_settings.view_transform = 'Standard'
    w = bpy.data.worlds.new('W')
    w.use_nodes = True
    sc.world = w
    bgn = w.node_tree.nodes['Background']

    def flat(name, pts, colr, rough=0.9):
        me = bpy.data.meshes.new(name)
        me.from_pydata(pts, [], [(0, 1, 2, 3)])
        m = bpy.data.materials.new(name)
        m.use_nodes = True
        m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (*colr, 1)
        m.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value = rough
        me.materials.append(m)
        ob = bpy.data.objects.new(name, me)
        sc.collection.objects.link(ob)
        return ob
    env = [flat('env%d' % i, [tuple(p) for p in q], c) for i, (q, c) in enumerate(S.SOFT_ENV)]
    sun = bpy.data.objects.new('Sun', bpy.data.lights.new('Sun', 'SUN'))
    sc.collection.objects.link(sun)
    sun.rotation_euler = (math.radians(52), 0, math.radians(125))
    sun.data.angle = math.radians(2)
    lamp = bpy.data.objects.new('Tube', bpy.data.lights.new('Tube', 'AREA'))
    sc.collection.objects.link(lamp)
    lamp.data.shape = 'RECTANGLE'
    lamp.data.size, lamp.data.size_y = 0.2, 1.2
    lamp.location = getattr(S, 'NIGHT_LAMP', (0.5, 2.5, 3.4))
    lamp.data.color = (1.0, 0.86, 0.62)
    cam = bpy.data.objects.new('Cam', bpy.data.cameras.new('Cam'))
    sc.collection.objects.link(cam)
    sc.camera = cam
    dest = os.path.join(HERE if os.path.isdir(os.path.join(os.path.dirname(S.__file__), 'preview')) else OUT, 'preview')
    dest = os.path.join(os.path.dirname(os.path.abspath(S.__file__)), 'preview')
    os.makedirs(dest, exist_ok=True)
    for (name, eye, look, fov, pose) in S.VIEWS:
        night = name.startswith('natt')
        bgn.inputs['Color'].default_value = (0.004, 0.005, 0.012, 1) if night else (0.50, 0.62, 0.85, 1)
        bgn.inputs['Strength'].default_value = 1.0 if night else 0.9
        sun.data.energy = 0.0 if night else 3.2
        sun.hide_render = night
        lamp.data.energy = 260.0 if night else 0.0
        lamp.hide_render = not night
        for s, m in mats.items():
            if s != S.MAT:
                m.node_tree.nodes['Principled BSDF'].inputs['Emission Strength'].default_value = 3.0 if night else 1.2
        for e in env:
            e.hide_render = name in getattr(S, 'NO_ENV', ('bak',))
        for nm, ob in objs.items():
            ob.rotation_mode = 'AXIS_ANGLE'
            p = pose.get(nm)
            ob.hide_render = p == 'hide'
            if p and p != 'hide':
                ax = K.unit(p[0])
                ob.rotation_axis_angle = (math.radians(p[1]), ax[0], ax[1], ax[2])
            else:
                ob.rotation_axis_angle = (0, 0, 0, 1)
        cam.location = eye
        dv = Vector(look) - Vector(eye)
        cam.rotation_euler = dv.to_track_quat('-Z', 'Y').to_euler()
        cam.data.sensor_width = 36
        cam.data.lens = 18.0 / math.tan(math.radians(fov) / 2)
        sc.render.filepath = os.path.join(dest, name + '.png')
        t = time.time()
        bpy.ops.render.render(write_still=True)
        print('@@RENDER@@ %s %.1fs' % (name, time.time() - t))
    for ob in objs.values():
        ob.rotation_axis_angle = (0, 0, 0, 1)


def check(S, OUT, rep):
    out = dict(px_per_m=rep['px_per_m'], atlas_fill=rep['atlas_fill'], files={})
    for M in S.MESHES:
        for suffix in ('', '_LOD1'):
            path = os.path.join(OUT, M['mesh'] + suffix + '.fbx')
            before = set(bpy.data.objects)
            try:
                bpy.ops.wm.fbx_import(filepath=path)
            except Exception:
                bpy.ops.import_scene.fbx(filepath=path)
            bpy.context.view_layer.update()
            for o in set(bpy.data.objects) - before:
                me = o.data
                me.calc_loop_triangles()
                co = np.array([o.matrix_world @ v.co for v in me.vertices])
                r = dict(tris=len(me.loop_triangles), size_m=(co.max(0) - co.min(0)).round(4).tolist(), min_m=co.min(0).round(4).tolist(), max_m=co.max(0).round(4).tolist(),
                         material_slots=[s.name for s in o.material_slots], bytes=os.path.getsize(path))
                if me.uv_layers and not o.name.startswith('UCX'):
                    uv = np.zeros(len(me.loops) * 2, np.float32)
                    me.uv_layers[0].data.foreach_get('uv', uv)
                    uv = uv.reshape(-1, 2)
                    F = np.array([t.loops[:] for t in me.loop_triangles])
                    ov, cov = K.uv_overlap(uv, F, 1024)
                    r.update(shared_uv_intentional=bool(M.get('shared_uv')), uv_overlap_px=ov, uv_min=uv.min(0).round(4).tolist(), uv_max=uv.max(0).round(4).tolist())
                    try:
                        sys.path.insert(0, os.path.expanduser('~/.claude/skills/blender-skills/scripts'))
                        import qa_check
                        q = qa_check.run(objects=[o.name], profile='game')
                        r['qa'] = {k: q.get(k) for k in ('pass', 'errors', 'warnings')}
                    except Exception as e:
                        r['qa'] = {'error': repr(e)}
                out['files'].setdefault(os.path.basename(path), {})[o.name] = r
            for o in set(bpy.data.objects) - before:
                bpy.data.objects.remove(o, do_unlink=True)
    json.dump(out, open(os.path.join(OUT, 'check_report.json'), 'w'), indent=1)
    print('@@CHECK@@' + json.dumps(out))


def main():
    a = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    stages = 'build,preview,check'
    if '--stages' in a:
        i = a.index('--stages')
        stages = a[i + 1]
        a = a[:i] + a[i + 2:]
    for i in range(0, len(a) - 1, 2):
        try:
            job(a[i], os.path.abspath(a[i + 1]), stages.split(','))
        except Exception:
            import traceback
            print('@@FAIL@@ ' + a[i])
            traceback.print_exc()


if __name__ == '__main__':
    main()
