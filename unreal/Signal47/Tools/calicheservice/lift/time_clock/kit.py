"""Felles bygge-, UV-, bake- og eksportkode for de smaa boelge 5-objektene (exit_light og time_clock).

Samme fil ligger i begge mappene (kopi, ikke lenke). Brukes bare fra Blender 5.2 (bpy). Alt i meter.
Akser i Blender: x = hoeyre sett forfra, veggen er planet y = 0, fronten vender mot -y, z = opp.
Unreal faar (x, -y, z) gjennom import_recipe.import_mesh, saa fronten vender mot +Y der.
"""
import bpy, bmesh, os, json, time
import numpy as np
from math import pi, sin, cos, radians, sqrt
from mathutils import Vector

T0 = time.time()
CFG = dict(atlas=2048, tex='T_X', main='M_X', out='.', tag='lift', pad_px=6)
MATDEF = {}      # bakenavn -> dict(col, rough, metal, wear, wearcol, wearrough, wearmetal, hammer, dust, var, slot, k)
PANELS = {}      # objektnavn -> [dict(name, o, u, v, w, h)]
PROBLEMS = []
SHEET = {}
MATS = {}


def log(*a):
    print('[%s %6.1fs]' % (CFG['tag'], time.time() - T0), *a, flush=True)


# ----------------------------------------------------------------------------- geometri
class B:
    def __init__(self):
        self.v, self.f, self.m, self.fills = [], [], [], []

    def vert(self, p):
        self.v.append((float(p[0]), float(p[1]), float(p[2])))
        return len(self.v) - 1

    def face(self, ids, mat):
        self.f.append(tuple(ids)); self.m.append(mat)

    def _n(self, ids):
        n = Vector((0, 0, 0))
        pts = [Vector(self.v[i]) for i in ids]
        for i, p in enumerate(pts):
            q = pts[(i + 1) % len(pts)]
            n += Vector(((p.y - q.y) * (p.z + q.z), (p.z - q.z) * (p.x + q.x), (p.x - q.x) * (p.y + q.y)))
        return n

    def fo(self, ids, mat, want):
        self.face(ids if self._n(ids).dot(Vector(want)) >= 0 else list(reversed(ids)), mat)

    def box(self, x0, x1, y0, y1, z0, z1, mat, skip='', mats=None):
        c = [self.vert((x, y, z)) for z in (z0, z1) for y in (y0, y1) for x in (x0, x1)]
        sides = {'-z': ((0, 1, 3, 2), (0, 0, -1)), '+z': ((4, 5, 7, 6), (0, 0, 1)),
                 '-y': ((0, 1, 5, 4), (0, -1, 0)), '+y': ((2, 3, 7, 6), (0, 1, 0)),
                 '-x': ((0, 2, 6, 4), (-1, 0, 0)), '+x': ((1, 3, 7, 5), (1, 0, 0))}
        for key, (ids, want) in sides.items():
            if key not in skip.split():
                self.fo([c[i] for i in ids], (mats or {}).get(key, mat), want)

    def extrude(self, pts, vec, mat, cap0=True, cap1=True, mat_cap=None, inward=False):
        """Lukket polygon (3D-punkter) trukket langs vec. inward: veggene vender inn (hull)."""
        vec = Vector(vec)
        a = [self.vert(p) for p in pts]
        b = [self.vert(Vector(p) + vec) for p in pts]
        ccw = self._n(a).dot(vec) > 0
        n = len(a)
        for i in range(n):
            k = (i + 1) % n
            q = (a[i], a[k], b[k], b[i])
            if ccw == inward:
                q = tuple(reversed(q))
            self.face(q, mat)
        mc = mat_cap or mat
        if cap1:
            self.face(b if ccw else list(reversed(b)), mc)
        if cap0:
            self.face(list(reversed(a)) if ccw else a, mc)
        return a, b

    def lathe(self, o, axis, prof, seg, mat, cap0=False, cap1=False, mats=None, arc=None):
        """Profil [(radius, hoeyde)] rundt aksen. Flatenormalen ligger til hoeyre for profilretningen."""
        o, t = Vector(o), Vector(axis).normalized()
        n1 = t.orthogonal().normalized(); n2 = t.cross(n1)
        rings = [[self.vert(o + t * h + r * (cos(2 * pi * j / seg) * n1 + sin(2 * pi * j / seg) * n2)) for j in range(seg)]
                 for r, h in prof]
        for i in range(len(rings) - 1):
            mm = mats[i] if mats else mat
            for j in range(seg):
                k = (j + 1) % seg
                self.face((rings[i][j], rings[i][k], rings[i + 1][k], rings[i + 1][j]), mm)
        if cap0:
            self.face(list(reversed(rings[0])), mats[0] if mats else mat)
        if cap1:
            self.face(rings[-1], cap1 if isinstance(cap1, str) else (mats[-1] if mats else mat))
        return rings

    def cyl(self, p0, p1, r, seg, mat, cap0=True, cap1=True, r1=None):
        p0, p1 = Vector(p0), Vector(p1)
        return self.lathe(p0, p1 - p0, [(r, 0), (r if r1 is None else r1, (p1 - p0).length)], seg, mat, cap0, cap1)

    def tube(self, pts, r, seg, mat, caps=True):
        pts = [Vector(p) for p in pts]
        rings, n1 = [], None
        for i, p in enumerate(pts):
            t = (pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)]).normalized()
            if n1 is None:
                n1 = t.orthogonal().normalized()
            n1 = (n1 - t * n1.dot(t)).normalized()
            n2 = t.cross(n1)
            rings.append([self.vert(p + r * (cos(2 * pi * j / seg) * n1 + sin(2 * pi * j / seg) * n2)) for j in range(seg)])
        for i in range(len(rings) - 1):
            for j in range(seg):
                k = (j + 1) % seg
                self.face((rings[i][j], rings[i][k], rings[i + 1][k], rings[i + 1][j]), mat)
        if caps:
            self.face(rings[-1], mat)
            self.face(list(reversed(rings[0])), mat)

    def loft(self, rings, mat, cap0=False, cap1=False, mats=None, want=None):
        """Ringer med like mange 3D-punkter; veggene vender bort fra ringens midtpunkt. cap0/cap1 lukker endene."""
        ids = [[self.vert(p) for p in ring] for ring in rings]
        n = len(ids[0])
        for i in range(len(ids) - 1):
            cen = sum((Vector(p) for p in rings[i]), Vector()) / n
            cen2 = sum((Vector(p) for p in rings[i + 1]), Vector()) / n
            for j in range(n):
                k = (j + 1) % n
                mid = (Vector(rings[i][j]) + Vector(rings[i][k]) + Vector(rings[i + 1][j]) + Vector(rings[i + 1][k])) / 4
                w = mid - (cen + cen2) / 2
                if want == 'in':
                    w = -w
                elif want is not None:
                    w = Vector(want)
                self.fo((ids[i][j], ids[i][k], ids[i + 1][k], ids[i + 1][j]), mats[i] if mats else mat, w)
        for flag, a, b in ((cap0, 0, 1), (cap1, -1, -2)):
            if flag:
                ca = sum((Vector(p) for p in rings[a]), Vector()) / n
                cb = sum((Vector(p) for p in rings[b]), Vector()) / n
                self.fo(ids[a], flag if isinstance(flag, str) else mat, ca - cb)
        return ids

    def plate(self, outer, holes, y, face_dir, thick, depth, mat, mat_wall):
        """Plate i planet y med hull. outer/holes: polygoner i (x, z). face_dir: -1 = fronten vender mot -y.
        Ytterkanten gaar `thick` inn i huset, hullveggene `depth`."""
        back = -face_dir
        loops = []
        for k, poly in enumerate([outer] + list(holes)):
            ids = [self.vert((x, y, z)) for x, z in poly]
            loops.append(ids)
            d = thick if k == 0 else depth
            if d <= 0:
                continue
            rear = [self.vert((x, y + back * d, z)) for x, z in poly]
            area = sum(poly[i][0] * poly[(i + 1) % len(poly)][1] - poly[(i + 1) % len(poly)][0] * poly[i][1]
                       for i in range(len(poly)))
            cx = sum(p[0] for p in poly) / len(poly); cz = sum(p[1] for p in poly) / len(poly)
            n = len(ids)
            for i in range(n):
                j = (i + 1) % n
                ex, ez = poly[j][0] - poly[i][0], poly[j][1] - poly[i][1]
                out = Vector((ez, 0, -ex)) * (1 if area > 0 else -1)     # utover fra polygonet
                self.fo((ids[i], ids[j], rear[j], rear[i]), mat_wall, out if k == 0 else -out)
        self.fills.append((loops, mat, (0, face_dir, 0)))

    def build(self, name, bevel=None, angle=28):
        me = bpy.data.meshes.new(name)
        me.from_pydata(self.v, [], self.f)
        names = list(dict.fromkeys(self.m + [f[1] for f in self.fills]))
        for n in names:
            me.materials.append(bake_mat(n))
        for poly, m in zip(me.polygons, self.m):
            poly.material_index = names.index(m)
        me.update()
        ob = bpy.data.objects.new(name, me)
        bpy.context.scene.collection.objects.link(ob)
        if self.fills:
            bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table()
            for loops, mat, want in self.fills:
                edges = []
                for ring in loops:
                    for j in range(len(ring)):
                        pair = (bm.verts[ring[j]], bm.verts[ring[(j + 1) % len(ring)]])
                        e = bm.edges.get(pair) or bm.edges.new(pair)
                        edges.append(e)
                got = bmesh.ops.triangle_fill(bm, use_beauty=True, use_dissolve=False, edges=edges, normal=want)
                faces = [g for g in got['geom'] if isinstance(g, bmesh.types.BMFace)]
                assert faces, 'fill gave nothing'
                for f in faces:
                    f.material_index = names.index(mat)
                    f.normal_update()
                    if f.normal.dot(Vector(want)) < 0:
                        f.normal_flip()
            bm.to_mesh(me); bm.free()
        bm = bmesh.new(); bm.from_mesh(me)
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=2e-6)
        bm.to_mesh(me); bm.free()
        if bevel:
            mod = ob.modifiers.new('bevel', 'BEVEL')
            mod.width, mod.segments = bevel[0], bevel[1]
            mod.limit_method, mod.angle_limit = 'ANGLE', radians(angle)
            mod.miter_outer = 'MITER_ARC'
            apply_mod(ob, 'bevel')
        return ob


def rrect(cx, cz, w, h, r, seg=3, inset=0.):
    """Avrundet rektangel i (x, z), mot klokka."""
    rr = max(r - inset, 1e-4); hw, hh = w / 2 - inset, h / 2 - inset
    out = []
    for k, (sx, sz) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1))):
        for i in range(seg + 1):
            a = k * pi / 2 + (pi / 2) * i / seg
            out.append((cx + sx * (hw - rr) + rr * cos(a), cz + sz * (hh - rr) + rr * sin(a)))
    return out


def round_y(prof_fn, y_face, y_dir, r, n):
    """Ringer fra sideveggen rundt en avrundet kant til flaten i y_face. prof_fn(innrykk) gir (x, z)-profilen.
    y_dir er retningen fra flaten og inn i kroppen (+1 eller -1)."""
    return [ring_y(prof_fn(r * (1 - cos(pi / 2 * i / n))), y_face + y_dir * r * (1 - sin(pi / 2 * i / n))) for i in range(n + 1)]


def ring_y(prof, y):
    return [(x, y, z) for x, z in prof]


def ring_z(prof, z):
    return [(x, y, z) for x, y in prof]


def select_only(obs, active=None):
    bpy.context.view_layer.update()
    for o in bpy.context.view_layer.objects:
        if o is not None:
            o.select_set(False)
    for o in obs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = active or obs[0]


def apply_mod(ob, name):
    select_only([ob])
    bpy.ops.object.modifier_apply(modifier=name)


def chaikin(pts, times=2):
    pts = [Vector(p) for p in pts]
    for _ in range(times):
        out = [pts[0]]
        for a, b in zip(pts, pts[1:]):
            out += [a.lerp(b, .25), a.lerp(b, .75)]
        out.append(pts[-1]); pts = out
    return pts


def join(name, parts, sharp=50, origin=None):
    """Slaar sammen deler, triangulerer, setter glatt/skarp og vektede normaler. origin: flytt pivot hit."""
    select_only(parts, parts[0])
    if len(parts) > 1:
        bpy.ops.object.join()
    ob = bpy.context.view_layer.objects.active
    ob.name = name; ob.data.name = name
    me = ob.data
    bm = bmesh.new(); bm.from_mesh(me)
    if origin is not None:
        bmesh.ops.translate(bm, verts=bm.verts, vec=-Vector(origin))
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=2e-6)
    bmesh.ops.dissolve_degenerate(bm, edges=bm.edges, dist=1e-6)
    bmesh.ops.triangulate(bm, faces=bm.faces, quad_method='BEAUTY', ngon_method='BEAUTY')
    for f in bm.faces:
        f.smooth = True
    for e in bm.edges:
        e.smooth = not (len(e.link_faces) == 2 and e.calc_face_angle(0) > radians(sharp))
    bm.to_mesh(me); bm.free()
    mod = ob.modifiers.new('wn', 'WEIGHTED_NORMAL')
    mod.keep_sharp, mod.weight, mod.mode = True, 60, 'FACE_AREA'
    apply_mod(ob, 'wn')
    return ob


def panel(obname, name, o, u, v, w, h):
    """Trykkflate: origo nederst til venstre, u og v enhetsvektorer, maal i meter. Normalen er u x v."""
    PANELS.setdefault(obname, []).append(dict(name=name, o=Vector(o), u=Vector(u).normalized(), v=Vector(v).normalized(),
                                               w=w, h=h))


# ----------------------------------------------------------------------------- bakematerialer
class G:
    def __init__(self, mat):
        self.t = mat.node_tree; self.n = self.t.nodes; self.l = self.t.links

    def node(self, typ, **kw):
        n = self.n.new(typ)
        for k, val in kw.items():
            setattr(n, k, val)
        return n

    def put(self, inp, val):
        if isinstance(val, bpy.types.NodeSocket):
            self.l.new(val, inp)
        elif isinstance(val, (int, float)):
            try:
                inp.default_value = float(val)
            except TypeError:
                inp.default_value = (val, val, val, 1)[:len(inp.default_value)]
        else:
            val = tuple(val)
            n = len(inp.default_value)
            inp.default_value = (val + (1,))[:n] if len(val) < n else val[:n]

    def math(self, op, a, b=None, c=None, clamp=False):
        n = self.node('ShaderNodeMath', operation=op); n.use_clamp = clamp
        self.put(n.inputs[0], a)
        if b is not None:
            self.put(n.inputs[1], b)
        if c is not None:
            self.put(n.inputs[2], c)
        return n.outputs[0]

    def lerp(self, a, b, f):
        if not isinstance(a, bpy.types.NodeSocket) and not isinstance(b, bpy.types.NodeSocket):
            return self.math('MULTIPLY_ADD', f, b - a, a)
        return self.math('ADD', a, self.math('MULTIPLY', self.math('SUBTRACT', b, a), f))

    def mix(self, a, b, f):
        n = self.node('ShaderNodeMix'); n.data_type = 'RGBA'; n.clamp_factor = True
        self.put(n.inputs[0], f); self.put(n.inputs[6], a); self.put(n.inputs[7], b)
        return n.outputs[2]

    def maprange(self, val, a, b, c=0., d=1.):
        n = self.node('ShaderNodeMapRange'); n.clamp = True
        self.put(n.inputs[0], val)
        for i, x in enumerate((a, b, c, d)):
            n.inputs[i + 1].default_value = x
        return n.outputs[0]


def load_sheets(work):
    meta = json.load(open(os.path.join(work, 'labels.json')))
    col = bpy.data.images.load(os.path.join(work, 'labels_col.png')); col.alpha_mode = 'STRAIGHT'
    hgt = bpy.data.images.load(os.path.join(work, 'labels_h.png')); hgt.colorspace_settings.name = 'Non-Color'
    S = meta['size']
    SHEET.update(col=col, h=hgt, rects={k: (r[0] / S, 1 - (r[1] + r[3]) / S, (r[0] + r[2]) / S, 1 - r[1] / S)
                                        for k, r in meta['rects'].items()}, meta=meta)


def bake_mat(name):
    key = 'BK_' + name
    if key in bpy.data.materials:
        return bpy.data.materials[key]
    d = dict(col=(.5, .5, .5), rough=.5, metal=0., wear=0., wearcol=(.42, .40, .38), wearrough=.38, wearmetal=1., hammer=0.,
             dust=.5, var=.05, bumpdist=.0006, bevel=.0022, ink_rough=.55, ink_metal=0., grain=0.)
    d.update(MATDEF[name])
    m = bpy.data.materials.new(key); m.use_nodes = True
    g = G(m)
    for n in list(g.n):
        g.n.remove(n)
    out = g.node('ShaderNodeOutputMaterial'); pb = g.node('ShaderNodeBsdfPrincipled'); em = g.node('ShaderNodeEmission')
    tgt = g.node('ShaderNodeTexImage')
    uvl = g.node('ShaderNodeUVMap', uv_map='lab')
    tc = g.node('ShaderNodeTexImage', image=SHEET['col'], extension='CLIP'); g.l.new(uvl.outputs[0], tc.inputs[0])
    th = g.node('ShaderNodeTexImage', image=SHEET['h'], extension='CLIP'); g.l.new(uvl.outputs[0], th.inputs[0])
    a = tc.outputs[1]
    co = g.node('ShaderNodeTexCoord').outputs['Object']
    n1 = g.node('ShaderNodeTexNoise'); n1.inputs['Scale'].default_value = 55; n1.inputs['Detail'].default_value = 6
    g.l.new(co, n1.inputs['Vector'])
    n2 = g.node('ShaderNodeTexNoise'); n2.inputs['Scale'].default_value = 7; n2.inputs['Detail'].default_value = 3
    g.l.new(co, n2.inputs['Vector'])
    n1f, n2f = n1.outputs[0], n2.outputs[0]
    geo = g.node('ShaderNodeNewGeometry')
    bev = g.node('ShaderNodeBevel', samples=6); bev.inputs['Radius'].default_value = d['bevel']
    dot = g.node('ShaderNodeVectorMath', operation='DOT_PRODUCT')
    g.l.new(bev.outputs[0], dot.inputs[0]); g.l.new(geo.outputs['True Normal'], dot.inputs[1])
    edge = g.maprange(dot.outputs['Value'], .997, .93)
    if d['wear'] > 0:
        w0 = g.math('ADD', g.math('MULTIPLY', edge, 1.5), g.math('MULTIPLY', g.math('SUBTRACT', n1f, .5), 1.1))
        wear = g.math('MULTIPLY', g.math('SUBTRACT', w0, 1.25 - .75 * d['wear']), 7, clamp=True)
    else:
        wear = 0.
    # stoev der det legger seg: flater som vender opp
    nz = g.node('ShaderNodeSeparateXYZ'); g.l.new(geo.outputs['Normal'], nz.inputs[0])
    up = g.node('ShaderNodeMapRange', interpolation_type='SMOOTHSTEP'); g.l.new(nz.outputs[2], up.inputs[0])
    up.inputs[1].default_value = .55; up.inputs[2].default_value = .98
    dust = g.math('MULTIPLY', g.math('MULTIPLY', up.outputs[0], d['dust']), g.lerp(.55, 1., n1f))
    # farge
    var = g.lerp(1 - d['var'], 1 + d['var'], n2f)
    vm = g.node('ShaderNodeVectorMath', operation='SCALE'); vm.inputs[0].default_value = d['col'][:3]
    g.l.new(var, vm.inputs['Scale'])
    c = g.mix(vm.outputs[0], tc.outputs[0], a)
    if d['wear'] > 0:
        c = g.mix(c, d['wearcol'], wear)
    c = g.mix(c, (.36, .31, .25), g.math('MULTIPLY', dust, .75))
    over = 0.
    if d.get('overpaint'):
        # veggmaling som er dratt inn paa huset der det moeter veggen (y = 0) eller himlingen (z = 0)
        ax, wd, oc = d['overpaint']
        pos = g.node('ShaderNodeSeparateXYZ'); g.l.new(co, pos.inputs[0])
        dist = g.math('ADD', pos.outputs['yz'.index(ax) + 1], g.math('MULTIPLY', g.math('SUBTRACT', n2f, .5), wd * 1.6))
        over = g.maprange(dist, -wd, -wd * .55)
        c = g.mix(c, oc, over)
    # ruhet og metall
    r = g.lerp(g.math('ADD', d['rough'], g.math('MULTIPLY', g.math('SUBTRACT', n2f, .5), .10)), d['ink_rough'], a)
    mt = g.lerp(d['metal'], d['ink_metal'], a)
    if d['wear'] > 0:
        r = g.lerp(r, d['wearrough'], wear); mt = g.lerp(mt, d['wearmetal'], wear)
    if d.get('overpaint'):
        r = g.lerp(r, .72, over); mt = g.math('MULTIPLY', mt, g.math('SUBTRACT', 1., over))
    r = g.lerp(r, .92, dust); mt = g.math('MULTIPLY', mt, g.math('SUBTRACT', 1., g.math('MULTIPLY', dust, .8)))
    # hoyde
    hh = g.math('SUBTRACT', th.outputs[0], .5)
    if d['hammer'] > 0:
        vo = g.node('ShaderNodeTexVoronoi'); vo.inputs['Scale'].default_value = 520; g.l.new(co, vo.inputs['Vector'])
        hh = g.math('ADD', hh, g.math('MULTIPLY', vo.outputs[0], d['hammer']))
    if d['grain'] > 0:
        hh = g.math('ADD', hh, g.math('MULTIPLY', n1f, d['grain']))
    bump = g.node('ShaderNodeBump'); bump.inputs['Strength'].default_value = 1.; bump.inputs['Distance'].default_value = d['bumpdist']
    g.l.new(hh, bump.inputs['Height']); g.l.new(bev.outputs[0], bump.inputs['Normal'])
    g.l.new(bump.outputs[0], pb.inputs['Normal'])
    pb.inputs['Roughness'].default_value = .6
    MATS[name] = dict(g=g, out=out, pb=pb, em=em, tgt=tgt, bc=c, r=r, metal=mt)
    g.l.new(pb.outputs[0], out.inputs[0])
    return m


def set_pass(key, image):
    for d in MATS.values():
        g = d['g']
        for l in list(d['out'].inputs[0].links):
            g.l.remove(l)
        for l in list(d['em'].inputs[0].links):
            g.l.remove(l)
        if key in ('bc', 'r', 'metal'):
            g.put(d['em'].inputs[0], d[key])
            g.l.new(d['em'].outputs[0], d['out'].inputs[0])
        else:
            g.l.new(d['pb'].outputs[0], d['out'].inputs[0])
        d['tgt'].image = image
        g.n.active = d['tgt']


# ----------------------------------------------------------------------------- UV
def face_groups(ob):
    """Per trekant: (panelindeks eller -1, tetthetsfaktor). Setter ogsaa lab-UV."""
    me = ob.data
    lab = me.uv_layers.get('lab') or me.uv_layers.new(name='lab')
    pans = PANELS.get(ob.name, [])
    names = [s.name[3:] for s in me.materials]
    grp, fac = [], []
    hit = [0] * len(pans)
    for p in me.polygons:
        gi, k = -1, MATDEF[names[p.material_index]].get('k', 1.)
        for i, pn in enumerate(pans):
            n = pn['u'].cross(pn['v'])
            dv = p.center - pn['o']
            if p.normal.dot(n) > .97 and abs(dv.dot(n)) < 6e-4 and -1e-4 < dv.dot(pn['u']) < pn['w'] + 1e-4 \
                    and -1e-4 < dv.dot(pn['v']) < pn['h'] + 1e-4:
                gi = i; hit[i] += 1
                break
        for li in p.loop_indices:
            if gi < 0:
                lab.data[li].uv = (-.5, -.5)
            else:
                pn = pans[gi]; u0, v0, u1, v1 = SHEET['rects'][pn['name']]
                dv = me.vertices[me.loops[li].vertex_index].co - pn['o']
                lab.data[li].uv = (u0 + (u1 - u0) * dv.dot(pn['u']) / pn['w'], v0 + (v1 - v0) * dv.dot(pn['v']) / pn['h'])
        grp.append(gi); fac.append(k * (CFG.get('panel_ks', {}).get(pans[gi]['name'], CFG.get('panel_k', 1.5)) if gi >= 0 else 1.))
    for i, pn in enumerate(pans):
        if not hit[i]:
            PROBLEMS.append('%s: trykkflate %s traff ingen flater' % (ob.name, pn['name']))
    return grp, fac


def unwrap(ob, angle=50):
    me = ob.data
    if 'UVMap' not in me.uv_layers:
        me.uv_layers.new(name='UVMap')
    me.uv_layers.active = me.uv_layers['UVMap']
    select_only([ob])
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=radians(angle), island_margin=0.0, area_weight=0.0, correct_aspect=True,
                             scale_to_bounds=False)
    bpy.ops.object.mode_set(mode='OBJECT')


def islands(ob, grp):
    me = ob.data
    uv = me.uv_layers['UVMap'].data
    par = list(range(len(me.polygons)))

    def find(i):
        while par[i] != i:
            par[i] = par[par[i]]; i = par[i]
        return i
    edge = {}
    for p in me.polygons:
        li = list(p.loop_indices)
        for a in range(len(li)):
            b = (a + 1) % len(li)
            va, vb = me.loops[li[a]].vertex_index, me.loops[li[b]].vertex_index
            ua, ub = uv[li[a]].uv, uv[li[b]].uv
            k = (min(va, vb), max(va, vb))
            rec = (p.index, (round(ua.x, 5), round(ua.y, 5)), (round(ub.x, 5), round(ub.y, 5)), va < vb)
            if k in edge:
                q, qa, qb, fwd = edge[k]
                A, Bq = (rec[1], rec[2]) if rec[3] else (rec[2], rec[1])
                C, Dq = (qa, qb) if fwd else (qb, qa)
                if A == C and Bq == Dq and grp[q] == grp[p.index] and me.polygons[q].normal.dot(p.normal) > CFG.get('split_dot', .80):
                    par[find(q)] = find(p.index)
            else:
                edge[k] = rec
    out = {}
    for p in me.polygons:
        out.setdefault(find(p.index), []).append(p.index)
    return list(out.values())


def tri_area3(me, p):
    v = [me.vertices[i].co for i in p.vertices]
    return (v[1] - v[0]).cross(v[2] - v[0]).length / 2


def pack(objs):
    """Lik teksttetthet (ganger faktor) per oey, saa hyllepakking i 0..1."""
    items = []
    for ob in objs:
        grp, fac = face_groups(ob)
        me = ob.data; uv = me.uv_layers['UVMap'].data
        for isl in islands(ob, grp):
            a3 = sum(tri_area3(me, me.polygons[i]) for i in isl)
            lis = [li for i in isl for li in me.polygons[i].loop_indices]
            pts = np.array([uv[li].uv[:] for li in lis])
            a2 = 0.
            for i in isl:
                q = [uv[li].uv for li in me.polygons[i].loop_indices]
                a2 += abs((q[1] - q[0]).cross(q[2] - q[0])) / 2
            if a3 < 1e-12 or a2 < 1e-14:
                pts = np.zeros_like(pts); s = 0.
            else:
                s = sqrt(a3 / a2) * fac[isl[0]]
            best = None
            for deg in range(0, 90, 5):            # minste omsluttende rektangel
                ca, sa = cos(radians(deg)), sin(radians(deg))
                q = np.stack([pts[:, 0] * ca - pts[:, 1] * sa, pts[:, 0] * sa + pts[:, 1] * ca], 1)
                q = q - q.min(0)
                ar = q[:, 0].max() * q[:, 1].max()
                if best is None or ar < best[0] * .98:
                    best = (ar, q)
            pts = best[1] * s
            if pts[:, 1].max() > pts[:, 0].max():
                pts = np.stack([pts[:, 1], pts[:, 0].max() - pts[:, 0]], 1)
            items.append([ob, lis, pts, float(pts[:, 0].max()), float(pts[:, 1].max())])
    items.sort(key=lambda t: -t[4])
    pad = CFG['pad_px'] / CFG['atlas']

    def shelf(s):
        """Skyline-pakking: hver oey legges der horisonten er lavest."""
        sky = [(0., 0., 1.)]
        pos = []
        for it in items:
            w, h = it[3] * s + pad, it[4] * s + pad
            if w > 1:
                return None
            best = None
            for i, (x, y, ww) in enumerate(sky):
                if x + w > 1 + 1e-9:
                    break
                yy, j = 0., i
                while j < len(sky) and sky[j][0] < x + w - 1e-12:
                    yy = max(yy, sky[j][1]); j += 1
                if best is None or yy < best[0] - 1e-9:
                    best = (yy, x)
            if best is None or best[0] + h > 1:
                return None
            yy, x = best
            pos.append((x + pad / 2, yy + pad / 2))
            new = []
            for (sx, sy, sw) in sky:
                if sx + sw <= x + 1e-12 or sx >= x + w - 1e-12:
                    new.append((sx, sy, sw))
                else:
                    if sx < x:
                        new.append((sx, sy, x - sx))
                    if sx + sw > x + w:
                        new.append((x + w, sy, sx + sw - x - w))
            new.append((x, yy + h, w))
            sky = sorted(new)
        return pos
    lo, hi = 0., 50.
    for _ in range(40):
        mid = (lo + hi) / 2
        if shelf(mid):
            lo = mid
        else:
            hi = mid
    pos = shelf(lo)
    for it, (x, y) in zip(items, pos):
        uv = it[0].data.uv_layers['UVMap'].data
        for li, p in zip(it[1], it[2]):
            uv[li].uv = (x + p[0] * lo, y + p[1] * lo)
    return len(items), lo * CFG['atlas']


def overlap_fraction(objs, n=1024):
    cnt = np.zeros((n, n), np.int16)
    for ob in objs:
        me = ob.data; uv = me.uv_layers['UVMap'].data
        for p in me.polygons:
            t = np.array([uv[li].uv[:] for li in p.loop_indices]) * n
            x0, y0 = np.floor(t.min(0)).astype(int); x1, y1 = np.ceil(t.max(0)).astype(int)
            x0, y0 = max(x0, 0), max(y0, 0); x1, y1 = min(x1, n), min(y1, n)
            if x1 <= x0 or y1 <= y0:
                continue
            xs, ys = np.meshgrid(np.arange(x0, x1) + .5, np.arange(y0, y1) + .5)
            d = (t[1, 1] - t[2, 1]) * (t[0, 0] - t[2, 0]) + (t[2, 0] - t[1, 0]) * (t[0, 1] - t[2, 1])
            if abs(d) < 1e-9:
                continue
            l1 = ((t[1, 1] - t[2, 1]) * (xs - t[2, 0]) + (t[2, 0] - t[1, 0]) * (ys - t[2, 1])) / d
            l2 = ((t[2, 1] - t[0, 1]) * (xs - t[2, 0]) + (t[0, 0] - t[2, 0]) * (ys - t[2, 1])) / d
            inside = (l1 > .02) & (l2 > .02) & (1 - l1 - l2 > .02)
            cnt[y0:y1, x0:x1] += inside
    used = (cnt > 0).sum()
    return float((cnt > 1).sum()) / max(used, 1), float(used) / (n * n)


# ----------------------------------------------------------------------------- baking
def new_img(name, data):
    A = CFG['atlas']
    img = bpy.data.images.new(name, A, A, alpha=False, is_data=data)
    if data:
        img.colorspace_settings.name = 'Non-Color'
    return img


def get_px(img):
    A = CFG['atlas']
    a = np.empty(A * A * 4, np.float32); img.pixels.foreach_get(a)
    return a.reshape(A, A, 4)


def save_px(img, a, name):
    img.pixels.foreach_set(np.clip(a, 0, 1).astype(np.float32).ravel()); img.update()
    img.filepath_raw = os.path.join(CFG['out'], name + '.png'); img.file_format = 'PNG'; img.save()


def bake_all(objs):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.use_denoising = False
    sc.render.bake.margin = 6; sc.render.bake.margin_type = 'EXTEND'
    sc.render.bake.use_selected_to_active = False
    if sc.world is None:
        sc.world = bpy.data.worlds.new('World')
    sc.world.light_settings.distance = .035
    imgs = {}
    TEX = CFG['tex']
    for key, typ, data, spp in (('bc', 'EMIT', False, 10), ('r', 'EMIT', True, 10), ('metal', 'EMIT', True, 10),
                                ('n', 'NORMAL', True, 8), ('ao', 'AO', True, 40)):
        img = imgs[key] = new_img('bake_' + key, data)
        img.generated_color = {'n': (.5, .5, 1, 1), 'ao': (1, 1, 1, 1), 'r': (.6, .6, .6, 1), 'bc': (.1, .1, .1, 1),
                               'metal': (0, 0, 0, 1)}[key]
        set_pass(key, img)
        sc.cycles.samples = spp
        t = time.time()
        for ob in objs:
            ob.data.uv_layers.active = ob.data.uv_layers['UVMap']
            ob.data.uv_layers['UVMap'].active_render = True
            select_only([ob])
            if typ == 'NORMAL':
                bpy.ops.object.bake(type='NORMAL', normal_space='TANGENT', use_clear=False, margin=6, margin_type='EXTEND')
            else:
                bpy.ops.object.bake(type=typ, use_clear=False, margin=6, margin_type='EXTEND')
        log('baked', key, '%.1fs' % (time.time() - t))
    bc, r, me, n, ao = (get_px(imgs[k]) for k in ('bc', 'r', 'metal', 'n', 'ao'))
    occ = 1 - ao[..., :1]
    bc[..., :3] *= (1 - CFG.get('ao_dark', .5) * occ)
    r[..., :3] = np.clip(r[..., :3] + .10 * occ, 0, 1)
    save_px(imgs['bc'], bc, TEX + '_BC')
    save_px(imgs['r'], r, TEX + '_R')
    save_px(imgs['metal'], me, TEX + '_M')
    save_px(imgs['n'], n, TEX + '_N')
    dx = n.copy(); dx[..., 1] = 1 - dx[..., 1]
    save_px(new_img('bake_ndx', True), dx, TEX + '_N_DX')
    return imgs


def final_materials(objs, imgs, emit):
    """Bytter bakematerialene til de endelige sporene. emit: spor -> styrke i forhaandsvisningen."""
    made = {}

    def get(slot):
        if slot in made:
            return made[slot]
        m = bpy.data.materials.new(slot); m.use_nodes = True
        made[slot] = m
        if imgs is None:
            return m
        nt = m.node_tree; pb = nt.nodes['Principled BSDF']

        def tex(img):
            n = nt.nodes.new('ShaderNodeTexImage'); n.image = img
            return n
        tb = tex(imgs['bc'])
        nt.links.new(tb.outputs[0], pb.inputs['Base Color'])
        nt.links.new(tex(imgs['r']).outputs[0], pb.inputs['Roughness'])
        nt.links.new(tex(imgs['metal']).outputs[0], pb.inputs['Metallic'])
        nm = nt.nodes.new('ShaderNodeNormalMap')
        nt.links.new(tex(imgs['n']).outputs[0], nm.inputs['Color']); nt.links.new(nm.outputs[0], pb.inputs['Normal'])
        if slot in emit:
            nt.links.new(tb.outputs[0], pb.inputs['Emission Color'])
            pb.inputs['Emission Strength'].default_value = emit[slot]
        return m
    for ob in objs:
        me = ob.data
        names = [s.name[3:] for s in me.materials]
        slots = [MATDEF[n].get('slot', CFG['main']) for n in names]
        order = list(dict.fromkeys(slots))
        idx = [order.index(slots[p.material_index]) for p in me.polygons]
        me.materials.clear()
        for s in order:
            me.materials.append(get(s))
        for p, i in zip(me.polygons, idx):
            p.material_index = i
        if 'lab' in me.uv_layers:
            me.uv_layers.remove(me.uv_layers['lab'])
    return made


def make_lod(ob, ratio):
    lod = ob.copy(); lod.data = ob.data.copy(); lod.name = ob.name + '_LOD1'; lod.data.name = lod.name
    bpy.context.scene.collection.objects.link(lod)
    mod = lod.modifiers.new('dec', 'DECIMATE'); mod.ratio = ratio; mod.use_collapse_triangulate = True
    apply_mod(lod, 'dec')
    return lod


def export(ob):
    keep = ob.location.copy(); ob.location = (0, 0, 0)
    select_only([ob])
    path = os.path.join(CFG['out'], ob.name + '.fbx')
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z',
                             mesh_smooth_type='FACE', use_tspace=True)
    ob.location = keep
    return path


def readback(path):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=path)
    new = [o for o in bpy.data.objects if o not in before]
    assert len(new) == 1, new
    ob = new[0]; bpy.context.view_layer.update()
    pts = np.array([(ob.matrix_world @ v.co)[:] for v in ob.data.vertices])
    res = dict(min_m=[round(float(x), 4) for x in pts.min(0)], max_m=[round(float(x), 4) for x in pts.max(0)],
               tris=sum(len(p.vertices) - 2 for p in ob.data.polygons), slots=[s.name for s in ob.material_slots],
               uv_layers=[u.name for u in ob.data.uv_layers])
    me = ob.data
    bpy.data.objects.remove(ob); bpy.data.meshes.remove(me)
    return res


def bounds(ob):
    co = np.array([v.co[:] for v in ob.data.vertices])
    return [round(float(x), 4) for x in co.min(0)], [round(float(x), 4) for x in co.max(0)]


def pipeline(objs, extra, lod_min_tris, lod_ratio, emit, geo_only=False):
    """objs: bakes i atlaset. extra: egne materialer (glass), eksporteres uten baking. Returnerer rapport og bilder."""
    rep = dict(atlas=CFG['atlas'], meshes={})
    for ob in objs:
        unwrap(ob)
    n_isl, pxm = pack(objs)
    ov, cover = overlap_fraction(objs)
    rep.update(uv_islands=n_isl, px_per_m=round(pxm, 1), px_per_m_panels=round(pxm * CFG.get('panel_k', 1.5), 1),
               uv_overlap_fraction=round(ov, 5), atlas_coverage=round(cover, 3))
    log('uv islands', n_isl, 'px/m', round(pxm), 'overlap', ov, 'coverage', cover)
    if ov > .003:
        PROBLEMS.append('UV-overlapp %.4f' % ov)
    for i, ob in enumerate(objs + extra):
        ob.location = (i * 1.5, 0, 0)
    bpy.context.view_layer.update()
    imgs = None if geo_only else bake_all(objs)
    made = final_materials(objs, imgs, emit)
    for ob in objs + extra:
        lo, hi = bounds(ob)
        tris = len(ob.data.polygons)
        rep['meshes'][ob.name] = dict(tris=tris, min_m=lo, max_m=hi, slots=[s.name for s in ob.material_slots])
    lods = []
    for ob in objs:
        if len(ob.data.polygons) >= lod_min_tris:
            lod = make_lod(ob, lod_ratio); lods.append(lod)
            rep['meshes'][ob.name]['lod1_tris'] = len(lod.data.polygons)
    rep['tris_total_lod0'] = sum(m['tris'] for m in rep['meshes'].values())
    rep['tris_total_lod1'] = sum(m.get('lod1_tris', m['tris']) for m in rep['meshes'].values())
    rep['fbx'] = {}
    for ob in objs + extra + lods:
        path = export(ob)
        rb = readback(path)
        raw = open(path, 'rb').read()
        if b'.001' in raw:
            PROBLEMS.append('FBX-navn med .001 i %s' % path)
        base = rep['meshes'].get(ob.name)
        if base and (rb['tris'] != base['tris'] or any(abs(a - b) > 2e-4 for a, b in zip(rb['min_m'] + rb['max_m'],
                                                                                         base['min_m'] + base['max_m']))):
            PROBLEMS.append('readback %s %s' % (ob.name, rb))
        rep['fbx'][os.path.basename(path)] = rb
    for lod in lods:
        lod.hide_render = True; lod.hide_viewport = True
    rep['problems'] = PROBLEMS
    return rep, imgs, made, lods
