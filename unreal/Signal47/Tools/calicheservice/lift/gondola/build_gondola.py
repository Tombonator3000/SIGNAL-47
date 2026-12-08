"""Bygger gondolmodulene og de tre ferdige løpene fra gondola_spec, med LOD1, UCX og FBX.

Bruk (alltid gjennom køen, aldri under en levering):
  python3 ~/.claude/skills/signal47-nattskift/scripts/q.py blender -b --factory-startup -P build_gondola.py -- UTMAPPE
Kartene males uten Blender:  uv run --with numpy --with pillow python paint_gondola.py UTMAPPE
"""
import bpy, bmesh, json, math, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gondola_spec as G

OUT = sys.argv[sys.argv.index('--') + 1]
os.makedirs(OUT, exist_ok=True)
t_start = time.time()
m0, m1, atlas, PL, PXM = G.layout()

for o in list(bpy.data.objects):
    bpy.data.objects.remove(o)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = 1.0

# ---------- materialet ----------
mat = bpy.data.materials.new('M_CalicheLift_Gondola')
mat.use_nodes = True
mat.use_backface_culling = True
nt = mat.node_tree
bsdf = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')
def tex(suffix, colorspace):
    path = os.path.join(OUT, 'T_CalicheLift_Gondola_%s.png' % suffix)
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


def make(name, faces, coll, sharp_deg=38.0):
    """faces: (punkter, lapp, uv i meter). Deler punkter på posisjon, UV per hjørne, glatt med skarpe kanter og vektede normaler."""
    vid, verts, polys, uvs = {}, [], [], []
    for pts, key, uv in faces:
        idx = []
        for p in pts:
            k = (round(p[0], 6), round(p[1], 6), round(p[2], 6))
            if k not in vid:
                vid[k] = len(verts); verts.append(k)
            idx.append(vid[k])
        if len(set(idx)) < 3:
            continue
        polys.append(idx)
        uvs.append([G.uv01(PL, key, u, v) for (u, v) in uv])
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


C_MOD, C_MOD1, C_RUN, C_RUN1, C_UCX, C_PRE = coll('Moduler', True), coll('Moduler_LOD1', True), coll('Lop', True), coll('Lop_LOD1', True), coll('UCX', True), coll('Forhandsvisning')


def run_faces(R, mods):
    out = []
    for name, pos, yaw in G.run_instances(R):
        for pts, key, uv in mods[name].faces:
            out.append((tuple((lambda q: (q[0] + pos[0], q[1] + pos[1], q[2] + pos[2]))(G.rot(p, yaw)) for p in pts), key, uv))
    return out


objs = {}
for name in sorted(m0):
    objs[name] = make(name, m0[name].faces, C_MOD)
    objs[name + '_LOD1'] = make(name + '_LOD1', m1[name].faces, C_MOD1)
ucx = {}
for R in 'ABC':
    name = 'SM_CalicheLift_GondolaRun_' + R
    objs[name] = make(name, run_faces(R, m0), C_RUN)
    objs[name + '_LOD1'] = make(name + '_LOD1', run_faces(R, m1), C_RUN1)
    # én kollisjonsboks per løp, innenfor gangrektangelet (fotavtrykk + 3 cm)
    hx, hy, hz = (G.GXE - G.GXW) / 2, 0.478, G.TOPS[R] + 0.03
    me = bpy.data.meshes.new('UCX_%s_01' % name)
    v = [(sx * hx, sy * hy, z) for z in (0.0, hz) for sy in (-1, 1) for sx in (-1, 1)]
    me.from_pydata(v, [], [(0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4), (2, 6, 7, 3), (0, 4, 6, 2), (1, 3, 7, 5)])
    u = bpy.data.objects.new('UCX_%s_01' % name, me)
    C_UCX.objects.link(u)
    ucx[name] = u

# ---------- kontroll: mål, trekanter, UV-overlapp ----------
import numpy as np


def overlap_px(ob, N=1024):
    """Antall piksler (N x N) som dekkes av mer enn én trekant i UV-rommet."""
    me = ob.data
    me.calc_loop_triangles()
    uv = me.uv_layers.active.data
    cnt = np.zeros((N, N), np.uint8)
    for t in me.loop_triangles:
        p = np.array([uv[l].uv[:] for l in t.loops], np.float64) * N
        x0, x1 = int(max(0, math.floor(p[:, 0].min()))), int(min(N - 1, math.ceil(p[:, 0].max())))
        y0, y1 = int(max(0, math.floor(p[:, 1].min()))), int(min(N - 1, math.ceil(p[:, 1].max())))
        if x1 < x0 or y1 < y0:
            continue
        xs, ys = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
        d = (p[1, 1] - p[2, 1]) * (p[0, 0] - p[2, 0]) + (p[2, 0] - p[1, 0]) * (p[0, 1] - p[2, 1])
        if abs(d) < 1e-9:
            continue
        a = ((p[1, 1] - p[2, 1]) * (xs - p[2, 0]) + (p[2, 0] - p[1, 0]) * (ys - p[2, 1])) / d
        b = ((p[2, 1] - p[0, 1]) * (xs - p[2, 0]) + (p[0, 0] - p[2, 0]) * (ys - p[2, 1])) / d
        ins = (a > 0.02) & (b > 0.02) & (1 - a - b > 0.02)
        cnt[y0:y1 + 1, x0:x1 + 1] += ins.astype(np.uint8)
    return int((cnt > 1).sum())


def density(ob):
    me = ob.data
    bm = bmesh.new(); bm.from_mesh(me)
    uv = bm.loops.layers.uv.active
    ua = wa = 0.0
    for f in bm.faces:
        pts = [l[uv].uv for l in f.loops]
        ua += 0.5 * abs(sum(pts[i].x * pts[(i + 1) % len(pts)].y - pts[(i + 1) % len(pts)].x * pts[i].y for i in range(len(pts))))
        wa += f.calc_area()
    bm.free()
    return G.TEX * math.sqrt(ua / wa) if wa else 0


metrics = dict(px_per_m_target=PXM, texture=G.TEX, patches=len(PL), meshes={})
for name, ob in sorted(objs.items()):
    me = ob.data
    tris = sum(len(p.vertices) - 2 for p in me.polygons)
    co = [v.co for v in me.vertices]
    lo = [min(c[i] for c in co) for i in range(3)]
    hi = [max(c[i] for c in co) for i in range(3)]
    d = dict(tris=tris, verts=len(me.vertices), min=[round(v, 4) for v in lo], max=[round(v, 4) for v in hi],
             size=[round(hi[i] - lo[i], 4) for i in range(3)], px_per_m=round(density(ob), 1))
    if 'Run' not in name:
        d['uv_overlap_px_1024'] = overlap_px(ob)
    metrics['meshes'][name] = d
json.dump(metrics, open(os.path.join(OUT, 'metrics.json'), 'w'), indent=1)

# ---------- FBX ----------
def export(names, path):
    for o in bpy.data.objects:
        o.select_set(False)
    for c in (C_MOD, C_MOD1, C_RUN, C_RUN1, C_UCX):
        c.hide_viewport = False
    sel = [bpy.data.objects[n] for n in names]
    with bpy.context.temp_override(selected_objects=sel, active_object=sel[0], object=sel[0]):
        bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                                 apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z',
                                 mesh_smooth_type='FACE', use_tspace=True, add_leaf_bones=False, path_mode='AUTO')


if '--no-fbx' not in sys.argv:
    for name in sorted(n for n in objs if not n.endswith('_LOD1')):
        export([name] + ([ucx[name].name] if name in ucx else []), os.path.join(OUT, name + '.fbx'))
        export([name + '_LOD1'], os.path.join(OUT, name + '_LOD1.fbx'))

# ---------- forhåndsvisning: de tre løpene der de står, pluss et gulv ----------
ox, _, oz = G.run_origin('B')
for R in 'ABC':
    x, _, z = G.run_origin(R)
    o = bpy.data.objects.new('Vis_Lop_' + R, objs['SM_CalicheLift_GondolaRun_' + R].data)
    o.location = (x - ox, -(z - oz), 0)
    C_PRE.objects.link(o)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'gondola.blend'))
print('@@GONDOLA@@ ferdig på %.1f s' % (time.time() - t_start))
for name, d in sorted(metrics['meshes'].items()):
    print('@@', name, d['tris'], d['size'], d['px_per_m'], d.get('uv_overlap_px_1024', '-'))
