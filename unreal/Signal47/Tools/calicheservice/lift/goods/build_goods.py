"""Bygger vareenhetene og kartongene fra goods_spec: mesh, LOD1, UCX (kartongene), FBX, goods.blend og metrics.json.

Bruk (alltid gjennom køen, og bare når BLENDER_OK finnes):
  python3 ~/.claude/skills/signal47-nattskift/scripts/q.py blender -b --factory-startup -P build_goods.py [-P preview_goods.py] -- UTMAPPE [bilder ...]
Kartene males uten Blender først:  <venv>/bin/python paint_goods.py UTMAPPE
"""
import bpy, bmesh, json, math, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import goods_spec as G
import numpy as np

OUT = sys.argv[sys.argv.index('--') + 1]
os.makedirs(OUT, exist_ok=True)
t_start = time.time()
MESHES = G.build_all()
L, used = G.pack()
assert L, 'atlaset er fullt'

for o in list(bpy.data.objects):
    bpy.data.objects.remove(o)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = 1.0

mat = bpy.data.materials.new(G.MAT)
mat.use_nodes = True
mat.use_backface_culling = True
nt = mat.node_tree
bsdf = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')


def tex(suffix, colorspace):
    path = os.path.join(OUT, '%s_%s.png' % (G.TSET, suffix))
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


def make(name, faces, coll, sharp_deg=60.0):
    """faces: (punkter, lapp, uv i meter). Deler punkter på posisjon, UV per hjørne, glatt med skarpe kanter og vektede normaler."""
    vid, verts, polys, uvs = {}, [], [], []
    for pts, key, uv in faces:
        idx = []
        for p in pts:
            k = (round(p[0], 6), round(p[1], 6), round(p[2], 6))
            if k not in vid:
                vid[k] = len(verts); verts.append(k)
            idx.append(vid[k])
        keep = [i for i in range(len(idx)) if idx[i] != idx[i - 1]]
        if len(set(idx)) < 3:
            continue
        polys.append([idx[i] for i in keep])
        uvs.append([G.uv01(L, key, *uv[i]) for i in keep])
    me = bpy.data.meshes.new(name)
    me.from_pydata(verts, [], polys)
    layer = me.uv_layers.new(name='UVMap')
    i = 0
    for f in uvs:
        for c in f:
            layer.data[i].uv = c
            i += 1
    me.materials.append(mat)
    bm = bmesh.new(); bm.from_mesh(me)
    lim = math.radians(sharp_deg)
    for f in bm.faces:
        f.smooth = True
    for e in bm.edges:
        e.smooth = len(e.link_faces) == 2 and e.calc_face_angle(3.14) < lim
    bm.to_mesh(me); bm.free()
    assert len(me.polygons) == len(polys), (name, len(me.polygons), len(polys))
    ob = bpy.data.objects.new(name, me)
    coll.objects.link(ob)
    mod = ob.modifiers.new('WN', 'WEIGHTED_NORMAL')
    mod.keep_sharp = True
    mod.weight = 60
    with bpy.context.temp_override(object=ob, active_object=ob, selected_objects=[ob]):
        bpy.ops.object.modifier_apply(modifier='WN')
    return ob


def coll(name, hide=False):
    c = bpy.data.collections.new(name)
    scene.collection.children.link(c)
    c.hide_render = hide
    return c


C0, C1, CU = coll('Enheter', True), coll('Enheter_LOD1', True), coll('UCX', True)
objs, ucx = {}, {}
for name, m in MESHES.items():
    objs[name] = make(name, m['lod0'], C0)
    if m['lod1']:
        objs[name + '_LOD1'] = make(name + '_LOD1', m['lod1'], C1)
    if 'Carton' in name:
        w, d, h = G.CARTON
        me = bpy.data.meshes.new('UCX_%s_01' % name)
        v = [(sx * w / 2, sy * d / 2, z) for z in (0.0, h) for sy in (-1, 1) for sx in (-1, 1)]
        me.from_pydata(v, [], [(0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4), (2, 6, 7, 3), (0, 4, 6, 2), (1, 3, 7, 5)])
        u = bpy.data.objects.new('UCX_%s_01' % name, me)
        CU.objects.link(u)
        ucx[name] = u


# ---------- kontroll: mål, trekanter, UV-overlapp, tetthet, snudde UV-flater ----------
def overlap_px(ob, N=4096):
    """Antall atlaspiksler som dekkes av mer enn én trekant, og antall trekanter som er speilet i UV."""
    me = ob.data
    me.calc_loop_triangles()
    uv = me.uv_layers.active.data
    cnt = np.zeros((N, N), np.uint8)
    flipped = 0
    for t in me.loop_triangles:
        p = np.array([uv[l].uv[:] for l in t.loops], np.float64) * N
        d = (p[1, 1] - p[2, 1]) * (p[0, 0] - p[2, 0]) + (p[2, 0] - p[1, 0]) * (p[0, 1] - p[2, 1])
        if abs(d) < 1e-9:
            continue
        if d < 0:
            flipped += 1
        x0, x1 = int(max(0, math.floor(p[:, 0].min()))), int(min(N - 1, math.ceil(p[:, 0].max())))
        y0, y1 = int(max(0, math.floor(p[:, 1].min()))), int(min(N - 1, math.ceil(p[:, 1].max())))
        xs, ys = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
        a = ((p[1, 1] - p[2, 1]) * (xs - p[2, 0]) + (p[2, 0] - p[1, 0]) * (ys - p[2, 1])) / d
        b = ((p[2, 1] - p[0, 1]) * (xs - p[2, 0]) + (p[0, 0] - p[2, 0]) * (ys - p[2, 1])) / d
        ins = (a > 0.03) & (b > 0.03) & (1 - a - b > 0.03)
        cnt[y0:y1 + 1, x0:x1 + 1] += ins.astype(np.uint8)
    return int((cnt > 1).sum()), flipped


def density(ob):
    bm = bmesh.new(); bm.from_mesh(ob.data)
    uv = bm.loops.layers.uv.active
    ua = wa = 0.0
    for f in bm.faces:
        pts = [l[uv].uv for l in f.loops]
        ua += 0.5 * abs(sum(pts[i].x * pts[(i + 1) % len(pts)].y - pts[(i + 1) % len(pts)].x * pts[i].y for i in range(len(pts))))
        wa += f.calc_area()
    bm.free()
    return G.TEX * math.sqrt(ua / wa) if wa else 0


metrics = dict(texture=G.TEX, unit_px_per_m=G.UNIT_PPM, carton_px_per_m=G.CARTON_PPM, patches=len(L), atlas_rows_used=used, meshes={})
for name, ob in sorted(objs.items()):
    me = ob.data
    tris = sum(len(p.vertices) - 2 for p in me.polygons)
    co = [v.co for v in me.vertices]
    lo = [min(c[i] for c in co) for i in range(3)]
    hi = [max(c[i] for c in co) for i in range(3)]
    ov, fl = overlap_px(ob)
    metrics['meshes'][name] = dict(tris=tris, verts=len(me.vertices), min=[round(v, 4) for v in lo], max=[round(v, 4) for v in hi],
                                   size=[round(hi[i] - lo[i], 4) for i in range(3)], px_per_m=round(density(ob), 1), uv_overlap_px_4096=ov, uv_flipped_tris=fl)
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
        export([name] + ([ucx[name].name] if name in ucx else []), os.path.join(OUT, name + '.fbx'))
        if name + '_LOD1' in objs:
            export([name + '_LOD1'], os.path.join(OUT, name + '_LOD1.fbx'))

bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'goods.blend'))
print('@@GOODS@@ ferdig på %.1f s' % (time.time() - t_start))
for name, d in sorted(metrics['meshes'].items()):
    print('@@', name, d['tris'], d['size'], d['px_per_m'], d['uv_overlap_px_4096'], d['uv_flipped_tris'])
