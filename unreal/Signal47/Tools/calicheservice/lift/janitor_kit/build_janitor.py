"""Bygger janitor_kit fra jk_spec: mesh, LOD1, UCX, FBX, janitor_kit.blend og metrics.json.

Bruk (alltid gjennom køen, og bare når BLENDER_OK finnes):
  python3 ~/.claude/skills/signal47-nattskift/scripts/q.py blender -b --factory-startup -P build_janitor.py [-P preview_janitor.py] -- UTMAPPE [bilder ...]
Kartene males uten Blender først:  <venv>/bin/python paint_janitor.py UTMAPPE
"""
import bpy, bmesh, json, math, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import numpy as np
import jk_core as C
import jk_spec as G

OUT = sys.argv[sys.argv.index('--') + 1]
os.makedirs(OUT, exist_ok=True)
t_start = time.time()
M0, M1 = G.build_all()
LAY = {s: C.pack(s)[0] for s in ('A', 'B')}
LAY['W'] = {}

for o in list(bpy.data.objects):
    bpy.data.objects.remove(o)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = 1.0


def material(name, tset):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    mat.use_backface_culling = True
    nt = mat.node_tree
    bsdf = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')

    def tex(suffix, colorspace):
        path = os.path.join(OUT, 'T_CalicheLift_Janitor%s_%s.png' % (tset, suffix))
        if not os.path.isfile(path):
            return None
        n = nt.nodes.new('ShaderNodeTexImage')
        n.image = bpy.data.images.load(path)
        n.image.colorspace_settings.name = colorspace
        return n
    n = tex('BC', 'sRGB')
    if n: nt.links.new(n.outputs['Color'], bsdf.inputs['Base Color'])
    n = tex('R', 'Non-Color')
    if n: nt.links.new(n.outputs['Color'], bsdf.inputs['Roughness'])
    n = tex('M', 'Non-Color')
    if n: nt.links.new(n.outputs['Color'], bsdf.inputs['Metallic'])
    n = tex('N', 'Non-Color')
    if n:
        nm = nt.nodes.new('ShaderNodeNormalMap')
        nt.links.new(n.outputs['Color'], nm.inputs['Color'])
        nt.links.new(nm.outputs['Normal'], bsdf.inputs['Normal'])
    return mat


MATS = {'A': material('M_CalicheLift_JanitorA', 'A'), 'B': material('M_CalicheLift_JanitorB', 'B')}
w = bpy.data.materials.new('M_MopWater')
w.use_nodes = True
b = next(n for n in w.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
b.inputs['Base Color'].default_value = (0.045, 0.050, 0.040, 1)
b.inputs['Roughness'].default_value = 0.06
MATS['W'] = w


def make(name, m, coll, sharp_deg=50.0):
    """Deler punkter på posisjon, UV per hjørne, glatt med skarpe kanter og vektede normaler."""
    vid, verts, polys, uvs = {}, [], [], []
    lay = LAY[m.set]
    for pts, key, uv in m.faces:
        idx = []
        for p in pts:
            k = (round(float(p[0]), 5), round(float(p[1]), 5), round(float(p[2]), 5))
            if k not in vid:
                vid[k] = len(verts); verts.append(k)
            idx.append(vid[k])
        keep = [i for i in range(len(idx)) if idx[i] != idx[i - 1]]
        if len(set(idx)) < 3:
            continue
        polys.append([idx[i] for i in keep])
        uvs.append([C.uv01(lay, key, *uv[i]) for i in keep])
    me = bpy.data.meshes.new(name)
    me.from_pydata(verts, [], polys)
    layer = me.uv_layers.new(name='UVMap')
    i = 0
    for f in uvs:
        for c in f:
            layer.data[i].uv = c
            i += 1
    me.materials.append(MATS[m.set])
    bm = bmesh.new(); bm.from_mesh(me)
    lim = math.radians(sharp_deg)
    for f in bm.faces:
        f.smooth = True
    for e in bm.edges:
        e.smooth = len(e.link_faces) == 2 and e.calc_face_angle(3.14) < lim
    bm.to_mesh(me); bm.free()
    bad = len(polys) - len(me.polygons)
    ob = bpy.data.objects.new(name, me)
    coll.objects.link(ob)
    mod = ob.modifiers.new('WN', 'WEIGHTED_NORMAL')
    mod.keep_sharp = True
    mod.weight = 60
    with bpy.context.temp_override(object=ob, active_object=ob, selected_objects=[ob]):
        bpy.ops.object.modifier_apply(modifier='WN')
    return ob, bad


def coll(name):
    c = bpy.data.collections.new(name)
    scene.collection.children.link(c)
    c.hide_render = True
    return c


C0, C1, CU = coll('LOD0'), coll('LOD1'), coll('UCX')
objs, ucx, dropped = {}, {}, {}
for name, m in M0.items():
    objs[name], dropped[name] = make(name, m, C0)
    if name not in G.NO_LOD1:
        objs[name + '_LOD1'], _ = make(name + '_LOD1', M1[name], C1)
    for i, (lo, hi) in enumerate(m.ucx):
        un = 'UCX_%s_%02d' % (name, i + 1)
        me = bpy.data.meshes.new(un)
        v = [(x, y, z) for z in (lo[2], hi[2]) for y in (lo[1], hi[1]) for x in (lo[0], hi[0])]
        me.from_pydata(v, [], [(0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4), (2, 6, 7, 3), (0, 4, 6, 2), (1, 3, 7, 5)])
        u = bpy.data.objects.new(un, me)
        CU.objects.link(u)
        ucx.setdefault(name, []).append(u)


# ---------- kontroll: mål, trekanter, UV-overlapp (uten lapper som deles med vilje), tetthet, speilede UV-flater ----------
def uv_check(m, N=2048):
    if m.set == 'W':
        return 0, 0, 0
    lay = LAY[m.set]
    cnt = np.zeros((N, N), np.uint8)
    flipped = shared = 0
    for pts, key, uv in m.faces:
        if C.PATCH[key]['share']:
            shared += 1
            continue
        q = np.array([C.uv01(lay, key, *c) for c in uv], np.float64) * N
        for t in range(1, len(q) - 1):
            p = q[[0, t, t + 1]]
            d = (p[1, 1] - p[2, 1]) * (p[0, 0] - p[2, 0]) + (p[2, 0] - p[1, 0]) * (p[0, 1] - p[2, 1])
            if abs(d) < 1e-9:
                continue
            if d < 0:
                flipped += 1
            x0, x1 = int(max(0, math.floor(p[:, 0].min()))), int(min(N - 1, math.ceil(p[:, 0].max())))
            y0, y1 = int(max(0, math.floor(p[:, 1].min()))), int(min(N - 1, math.ceil(p[:, 1].max())))
            xs, ys = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
            a = ((p[1, 1] - p[2, 1]) * (xs - p[2, 0]) + (p[2, 0] - p[1, 0]) * (ys - p[2, 1])) / d
            bb = ((p[2, 1] - p[0, 1]) * (xs - p[2, 0]) + (p[0, 0] - p[2, 0]) * (ys - p[2, 1])) / d
            ins = (a > 0.04) & (bb > 0.04) & (1 - a - bb > 0.04)
            cnt[y0:y1 + 1, x0:x1 + 1] += ins.astype(np.uint8)
    return int((cnt > 1).sum()), flipped, shared


def density(ob):
    bm = bmesh.new(); bm.from_mesh(ob.data)
    uv = bm.loops.layers.uv.active
    ua = wa = 0.0
    for f in bm.faces:
        pts = [l[uv].uv for l in f.loops]
        ua += 0.5 * abs(sum(pts[i].x * pts[(i + 1) % len(pts)].y - pts[(i + 1) % len(pts)].x * pts[i].y for i in range(len(pts))))
        wa += f.calc_area()
    bm.free()
    return C.TEX * math.sqrt(ua / wa) if wa else 0


metrics = dict(texture=C.TEX, meshes={}, marks=G.MARKS, total_tris_lod0=0, total_tris_lod1=0)
for name, ob in sorted(objs.items()):
    me = ob.data
    tris = sum(len(p.vertices) - 2 for p in me.polygons)
    co = [v.co for v in me.vertices]
    lo = [min(c[i] for c in co) for i in range(3)]
    hi = [max(c[i] for c in co) for i in range(3)]
    base = name[:-5] if name.endswith('_LOD1') else name
    src = (M1 if name.endswith('_LOD1') else M0)[base]
    ov, fl, sh = uv_check(src)
    metrics['meshes'][name] = dict(tris=tris, verts=len(me.vertices), min=[round(v, 4) for v in lo], max=[round(v, 4) for v in hi], size=[round(hi[i] - lo[i], 4) for i in range(3)],
                                   px_per_m=round(density(ob), 1), uv_overlap_px=ov, uv_flipped_tris=fl, shared_patch_faces=sh, set=src.set, slot=src.slot or ('M_CalicheLift_Janitor' + src.set),
                                   ucx=[[list(a), list(b_)] for a, b_ in src.ucx], dropped_faces=dropped.get(name, 0))
    if name.endswith('_LOD1'):
        metrics['total_tris_lod1'] += tris
    else:
        metrics['total_tris_lod0'] += tris
json.dump(metrics, open(os.path.join(OUT, 'metrics.json'), 'w'), indent=1)


def export(names, path):
    for o in bpy.data.objects:
        o.select_set(False)
    sel = [bpy.data.objects[n] for n in names]
    with bpy.context.temp_override(selected_objects=sel, active_object=sel[0], object=sel[0]):
        bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                                 apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z',
                                 mesh_smooth_type='FACE', use_tspace=True, add_leaf_bones=False, path_mode='AUTO')


if '--no-fbx' not in sys.argv:
    for name in sorted(n for n in objs if not n.endswith('_LOD1')):
        export([name] + [u.name for u in ucx.get(name, [])], os.path.join(OUT, name + '.fbx'))
        if name + '_LOD1' in objs:
            export([name + '_LOD1'], os.path.join(OUT, name + '_LOD1.fbx'))

bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'janitor_kit.blend'))
print('@@JK@@ ferdig på %.1f s; LOD0 %d trekanter, LOD1 %d' % (time.time() - t_start, metrics['total_tris_lod0'], metrics['total_tris_lod1']))
for name, d in sorted(metrics['meshes'].items()):
    print('@@', name, d['tris'], d['size'], d['px_per_m'], 'ovl', d['uv_overlap_px'], 'flip', d['uv_flipped_tris'], 'drop', d['dropped_faces'])
