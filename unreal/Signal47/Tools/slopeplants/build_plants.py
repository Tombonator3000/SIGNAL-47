"""Blender (bpy, run headless): the slope plants' models, three authored LODs each, as FBX, and previews.

    python3 ~/.claude/skills/signal47-nattskift/scripts/q.py blender -b --factory-startup -P build_plants.py -- --out <dir> [--preview <dir>] [--no-export]

Original procedural models made here; no scan, download, bought or extracted asset. Made for the range's hills and the mesas, seen
from 280 m to 10 km (the near hills' foot is the nearest the player gets): opaque, untextured, the colour in the vertices, a few
hundred triangles at LOD0 and tens at LOD2, so a hillside of them is a pattern of dark dots, as Tom's Desert Cliffs pictures.

- SM_SP_Juniper_A/B  one-seed juniper (Juniperus monosperma): a multi-stemmed shrubby tree, dense dark grey-green crown of lumps,
                     A rounded 3.2 m, B taller with a bare trunk and a two-lobed crown, 4.2 m.
- SM_SP_Creosote_A/B creosote (Larrea tridentata): an open vase of grey stems, sparse olive leaf clumps on the upper half, 1.2-1.6 m.
- SM_SP_MormonTea_A  mormon tea (Ephedra): a 0.8 m broom of upright yellow-green jointed stems over a dense base.
- SM_SP_Yucca_A/B    banana yucca (Yucca baccata): a rosette of stiff blue-green blades, B with last year's dry flower stalk.
- SM_SP_Grama_A      blue grama (Bouteloua gracilis): a 1.4 m patch of bunchgrass tufts, some with the eyelash seed heads.

Vertex colour: sqrt of the linear albedo (8-bit vertex colour keeps the darks), so the material squares it (VertexColorPower 2).
Pivot at the ground, Z up, metres; roots go 0.3 m under so a plant set into a slope has no gap. FBX -Y forward, Z up, as
Tools/calichenature (import_slopeplants.py turns it as the project's other FBX imports). Material slot: M_S47_SlopePlant, or
M_S47_SlopePlant2S for the thin blades (yucca, grama), which need both sides.
Writes <out>/<name>[_LODn].fbx and <out>/plants.json (triangles, bounds, LOD distances, material per mesh).
"""
import json
import math
import random
import sys
from pathlib import Path

import bpy
import bmesh
from mathutils import Matrix, Vector, noise

ARGS = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []


def arg(name, default=None):
    return ARGS[ARGS.index(name) + 1] if name in ARGS else default


OUT = Path(arg('--out', '/tmp/slopeplants'))
PREVIEW = arg('--preview')
EXPORT = '--no-export' not in ARGS

# LOD distances (m from the camera) that the import turns into screen sizes from each mesh's bounds
LOD_M = {'Juniper': (120.0, 520.0), 'Creosote': (60.0, 260.0), 'MormonTea': (45.0, 200.0), 'Yucca': (40.0, 180.0), 'Grama': (30.0, 120.0)}
TWO_SIDED = {'Yucca', 'Grama'}


def lin(c):
    """Linear albedo to what the vertex stores (its square root, see above)."""
    return tuple(math.sqrt(max(0.0, min(1.0, v))) for v in c) + (1.0,)


class Builder:
    """Triangles with a colour and a normal per corner."""
    def __init__(self):
        self.v, self.f, self.c, self.n = [], [], [], []

    def add(self, verts, faces, colors, normals):
        base = len(self.v)
        self.v += [Vector(p) for p in verts]
        for k, face in enumerate(faces):
            self.f.append(tuple(base + i for i in face))
            self.c.append([colors[i] for i in face])
            self.n.append([normals[i] for i in face])

    def tris(self):
        return sum(len(f) - 2 for f in self.f)

    def mesh(self, name):
        me = bpy.data.meshes.new(name)
        me.from_pydata([tuple(v) for v in self.v], [], self.f)
        me.update()
        col = me.color_attributes.new('Col', 'FLOAT_COLOR', 'CORNER')
        normals = []
        for poly in me.polygons:
            k = poly.index
            for j, li in enumerate(poly.loop_indices):
                col.data[li].color = self.c[k][j]
                normals.append(self.n[k][j])
        me.normals_split_custom_set(normals)
        for p in me.polygons:
            p.use_smooth = True
        return me


def ico(subdiv):
    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=subdiv + 1, radius=1.0)   # (1 is the bare icosahedron: 20 faces)
    verts = [v.co.copy() for v in bm.verts]
    faces = [[v.index for v in f.verts] for f in bm.faces]
    bm.free()
    return verts, faces


def lump(B, rng, centre, radii, subdiv, col_fn, crown_c, soft=.65, jag=.22, seed=0):
    """A foliage lump: a noisy ellipsoid, normals bent toward the crown's centre's outward direction (soft shading)."""
    verts, faces = ico(subdiv)
    out_v, out_n, out_c = [], [], []
    off = Vector((rng.uniform(0, 50), rng.uniform(0, 50), rng.uniform(0, 50) + seed))
    for v in verts:
        d = v.normalized()
        bump = 1 + jag * noise.noise(d * 2.3 + off) + jag * .5 * noise.noise(d * 5.1 + off)
        p = Vector((centre[0] + d.x * radii[0] * bump, centre[1] + d.y * radii[1] * bump, centre[2] + d.z * radii[2] * bump))
        out_v.append(p)
        radial = (p - Vector(crown_c))
        radial = radial.normalized() if radial.length > 1e-4 else d
        out_n.append((d * (1 - soft) + radial * soft).normalized())
        out_c.append(col_fn(p, d))
    B.add(out_v, faces, out_c, out_n)


def tube(B, pts, radii, sides, col_fn):
    """A tapered prism along pts (open ends), radius per point."""
    rings = []
    for i, p in enumerate(pts):
        p = Vector(p)
        t = (Vector(pts[min(i + 1, len(pts) - 1)]) - Vector(pts[max(i - 1, 0)])).normalized()
        a = t.orthogonal().normalized()
        b = t.cross(a)
        rings.append([p + (a * math.cos(2 * math.pi * k / sides) + b * math.sin(2 * math.pi * k / sides)) * radii[i] for k in range(sides)])
    verts, normals, colors, faces = [], [], [], []
    for i, ring in enumerate(rings):
        c = Vector(pts[i])
        for q in ring:
            verts.append(q)
            normals.append((q - c).normalized())
            colors.append(col_fn(q, i / max(len(rings) - 1, 1)))
    for i in range(len(rings) - 1):
        for k in range(sides):
            a, b = i * sides + k, i * sides + (k + 1) % sides
            faces.append((a, b, b + sides))
            faces.append((a, b + sides, a + sides))
    B.add(verts, faces, colors, normals)


def blade(B, base, direction, length, width, bend, col_fn, fold=True, segs=2):
    """A stiff tapering blade with a V fold (3 across) or flat (2 across) and a point; normals up and out."""
    d = Vector(direction).normalized()
    side = d.cross(Vector((0, 0, 1)))
    side = side.normalized() if side.length > 1e-4 else Vector((1, 0, 0))
    up = side.cross(d).normalized()
    verts, normals, colors = [], [], []
    across = (-1, 0, 1) if fold else (-1, 1)
    for s in range(segs):
        t = s / segs
        c = Vector(base) + d * length * t + Vector((0, 0, -bend * length * t * t))
        w = width * (1 - t * .85)
        for a in across:
            q = c + side * a * w * .5 + up * (-abs(a) * w * .25 if fold else 0)
            verts.append(q)
            normals.append((up + side * a * .35 + d * .1).normalized())
            colors.append(col_fn(t, a))
    tip = Vector(base) + d * length + Vector((0, 0, -bend * length))
    verts.append(tip)
    normals.append((up + d * .3).normalized())
    colors.append(col_fn(1.0, 0))
    n = len(across)
    faces = []
    for s in range(segs - 1):
        for a in range(n - 1):
            i0, i1 = s * n + a, s * n + a + 1
            faces.append((i0, i1, i1 + n))
            faces.append((i0, i1 + n, i0 + n))
    last = (segs - 1) * n
    tip_i = len(verts) - 1
    for a in range(n - 1):
        faces.append((last + a, last + a + 1, tip_i))
    B.add(verts, faces, colors, normals)


def mix(a, b, t):
    return tuple(a[i] + (b[i] - a[i]) * t for i in range(3))


# ---- the plants -------------------------------------------------------------------------------------------------------------

BARK = (.085, .072, .060)
BARK_DARK = (.045, .038, .032)


def juniper(variant, lod):
    rng = random.Random(1000 + ord(variant) * 7 + lod)
    B = Builder()
    # one-seed juniper is a shrubby tree: several stems, the crown down to a hand above the ground, ragged, often lopsided
    if variant == 'A':
        H, W, low, lobes = 3.0, 3.4, .15, [((0, 0), 1.0)]
    else:
        H, W, low, lobes = 4.0, 3.6, .55, [((-.4, .12), .85), ((.5, -.18), .72)]
    # grey-olive, a little blue, never juicy green (refs/TARGETS.md: GPT 60,58,49 at distance, real08 73,72,51)
    top = (.084, .086, .062)
    mid = (.049, .053, .040)
    bot = (.024, .025, .020)

    def fol(p, d):
        t = max(0.0, min(1.0, (p.z - low) / (H - low)))
        base = mix(bot, mid, min(1, t * 1.6)) if t < .62 else mix(mid, top, (t - .62) / .38)
        lit = .85 + .3 * max(0.0, d.z) * (.5 + .5 * t)
        return lin(tuple(c * lit for c in base))
    # trunks: 2-3 stems from the base, out and up into the crown
    stems = 3 if variant == 'B' else 2
    sides = 5 if lod == 0 else 3
    if lod < 2:
        for s in range(stems if lod == 0 else 1):
            a = rng.uniform(0, 2 * math.pi) + s * 2.1
            lean = .35 if variant == 'A' else .25
            pts = [(0, 0, -.3), (math.cos(a) * .12, math.sin(a) * .12, .25)]
            reach = low + (H - low) * .45
            pts += [(math.cos(a) * lean * reach * .5, math.sin(a) * lean * reach * .5, reach * .55), (math.cos(a) * lean * reach, math.sin(a) * lean * reach, reach)]
            pts = pts if lod == 0 else [pts[0], pts[-1]]
            r = [.16, .13, .09, .05] if lod == 0 else [.15, .06]
            tube(B, pts, r, sides, lambda q, t: lin(mix(BARK_DARK, BARK, min(1, t * 2))))
    # the crown: lumps on an irregular dome per lobe
    for (ox, oy), k in lobes:
        cw = W * .5 * k
        ch = (H - low) * (k if variant == 'B' else 1)
        cz = low + ch * .5 if variant == 'A' else H - ch * .5
        cx, cy = ox * W * .5, oy * W * .5
        n = {0: 12 if variant == 'A' else 8, 1: 6 if variant == 'A' else 4, 2: 1}[lod]
        sub = {0: 1, 1: 0, 2: 0}[lod]
        if lod == 2:
            lump(B, rng, (cx, cy, cz), (cw * 1.0, cw * .95, ch * .52), 0, fol, (cx, cy, cz), soft=.3, jag=.18)
            continue
        # a dense core, then smaller ragged sprays all over the crown's shell, more to one side
        lean = rng.uniform(0, 2 * math.pi)
        for i in range(n):
            if i == 0:
                c = (cx, cy, cz)
                rr = (cw * .62, cw * .6, ch * .4)
            else:
                a = 2 * math.pi * i / (n - 1) + rng.uniform(-.5, .5)
                up = rng.uniform(-.7, .8)
                rad = math.sqrt(max(0, 1 - up * up)) * (1 + .18 * math.cos(a - lean))
                c = (cx + math.cos(a) * rad * cw * .62, cy + math.sin(a) * rad * cw * .62, cz + up * ch * .42)
                sz = rng.uniform(.26, .40) * (1.4 if lod == 1 else 1)
                rr = (cw * sz, cw * sz * rng.uniform(.8, 1.15), ch * sz * rng.uniform(.65, .9))
            lump(B, rng, c, rr, sub, fol, (cx, cy, cz), soft=.45, jag=.34, seed=i)
    return B


def creosote(variant, lod):
    rng = random.Random(2000 + ord(variant) * 7 + lod)
    B = Builder()
    H, W = (1.55, 1.5) if variant == 'A' else (1.2, 1.7)
    # dark yellow-olive (real09: 100,101,45); B drier, browner, as many are in a dry year
    leaf_lo, leaf_hi = ((.068, .072, .022), (.120, .125, .032)) if variant == 'A' else ((.075, .068, .030), (.135, .118, .050))
    stem_col = lambda q, t: lin(mix((.07, .062, .052), (.12, .11, .095), t))
    nst = {0: 9, 1: 6, 2: 0}[lod]
    tips = []
    for s in range(nst):
        a = 2 * math.pi * s / max(nst, 1) + rng.uniform(-.3, .3)
        spread = rng.uniform(.55, 1.0) * W * .5
        h = rng.uniform(.75, 1.0) * H
        pts = [(0, 0, -.25), (math.cos(a) * .05, math.sin(a) * .05, .05), (math.cos(a) * spread * .45, math.sin(a) * spread * .45, h * .5), (math.cos(a) * spread, math.sin(a) * spread, h)]
        if lod == 0:
            tube(B, pts, [.035, .03, .02, .008], 4, stem_col)
        else:
            tube(B, [pts[0], pts[-1]], [.035, .01], 3, stem_col)
        tips.append((a, spread, h))
    # leaf clumps on the upper half of the stems
    per = {0: 3, 1: 1}.get(lod, 0)
    centre = (0, 0, H * .6)
    fol = lambda p, d: lin(mix(leaf_lo, leaf_hi, max(0.0, min(1.0, p.z / H)) * (.6 + .4 * max(0.0, d.z))))
    for (a, spread, h) in tips:
        for j in range(per):
            t = .5 + .5 * (j + 1) / per + rng.uniform(-.08, .02)
            c = (math.cos(a) * spread * t + rng.uniform(-.06, .06), math.sin(a) * spread * t + rng.uniform(-.06, .06), h * t)
            r = rng.uniform(.11, .18) * (1.9 if lod == 1 else 1)
            lump(B, rng, c, (r, r, r * .7), 0, fol, centre, soft=.5, jag=.35)
    if lod == 2:
        for k in range(2):
            a = k * math.pi + rng.uniform(-.4, .4)
            c = (math.cos(a) * W * .2, math.sin(a) * W * .2, H * .62)
            lump(B, rng, c, (W * .32, W * .28, H * .36), 0, fol, centre, soft=.4, jag=.3)
    return B


def mormontea(variant, lod):
    rng = random.Random(3000 + lod)
    B = Builder()
    H, W = .85, 1.0
    base_col = lambda p, d: lin(mix((.035, .040, .022), (.075, .085, .035), max(0.0, min(1.0, p.z / (H * .5)))))
    stem_col = lambda q, t: lin(mix((.055, .060, .028), (.125, .125, .050), t))
    # the dense base
    sub = 1 if lod < 2 else 0
    lump(B, rng, (0, 0, H * .22), (W * .42, W * .42, H * .3), sub, base_col, (0, 0, 0), soft=.4, jag=.25)
    if lod == 2:
        lump(B, rng, (0, 0, H * .5), (W * .36, W * .36, H * .32), 0, lambda p, d: lin((.10, .11, .045)), (0, 0, 0), soft=.4, jag=.4)
        return B
    n = 46 if lod == 0 else 12
    for s in range(n):
        a = rng.uniform(0, 2 * math.pi)
        r0 = rng.uniform(0, W * .32)
        lean = rng.uniform(.05, .45)
        h = rng.uniform(.6, 1.0) * H
        p0 = (math.cos(a) * r0, math.sin(a) * r0, H * .15)
        p2 = (p0[0] + math.cos(a) * lean * h, p0[1] + math.sin(a) * lean * h, h)
        p1 = ((p0[0] + p2[0]) / 2 + math.cos(a) * .03, (p0[1] + p2[1]) / 2 + math.sin(a) * .03, (p0[2] + p2[2]) / 2)
        tube(B, [p0, p1, p2] if lod == 0 else [p0, p2], [.012, .009, .004] if lod == 0 else [.02, .006], 3, stem_col)
    return B


def yucca(variant, lod):
    rng = random.Random(4000 + ord(variant) * 7 + lod)
    B = Builder()
    blue, base_y, dead = (.050, .078, .058), (.11, .11, .055), (.13, .10, .065)
    n = {0: 34, 1: 14, 2: 6}[lod]
    golden = math.pi * (3 - math.sqrt(5))
    for i in range(n):
        a = i * golden * (1 if lod == 0 else 1.0) + rng.uniform(-.1, .1)
        k = i / n
        up = .35 + .6 * (1 - k)                               # the inner blades stand up, the outer spread
        ln = rng.uniform(.6, .85) * (1.05 - .25 * k)
        is_dead = lod == 0 and k > .82 and rng.random() < .6
        d = (math.cos(a) * (1 - up), math.sin(a) * (1 - up), up if not is_dead else -.1)
        col = (lambda t, s, dd=is_dead: lin(mix(base_y, dead if dd else blue, min(1, t * 3)) if not dd else dead))
        blade(B, (math.cos(a) * .04, math.sin(a) * .04, .02), d, ln, .05 if lod < 2 else .09, .05 if not is_dead else .1, col,
              fold=lod == 0, segs=2 if lod == 0 else 1)
    # a short dark trunk base under the rosette
    if lod < 2:
        tube(B, [(0, 0, -.3), (0, 0, .08)], [.07, .08], 4 if lod == 0 else 3, lambda q, t: lin((.05, .045, .035)))
    if variant == 'B':
        stalk = lambda q, t: lin(mix((.12, .10, .07), (.17, .14, .10), t))
        if lod < 2:
            tube(B, [(0, 0, .2), (.03, .02, .9), (.06, .03, 1.55)], [.025, .02, .012], 4 if lod == 0 else 3, stalk)
        else:
            blade(B, (0, 0, .2), (.04, .02, 1), 1.35, .06, 0, lambda t, s: lin((.15, .12, .085)), fold=False, segs=1)
        if lod == 0:
            for j in range(5):
                z = 1.1 + j * .09
                lump(B, rng, (.04 + rng.uniform(-.06, .06), .02 + rng.uniform(-.06, .06), z), (.04, .04, .06), 0, lambda p, d: lin((.14, .11, .07)), (0, 0, z), soft=.2, jag=.1)
    return B


def grama(variant, lod):
    rng = random.Random(5000 + lod)
    B = Builder()
    straw, green, head = (.20, .175, .12), (.085, .095, .055), (.15, .12, .085)
    ntuft = {0: 9, 1: 9, 2: 3}[lod]
    per = {0: 13, 1: 5, 2: 3}[lod]
    for t in range(ntuft):
        a = rng.uniform(0, 2 * math.pi)
        r = math.sqrt(rng.random()) * .62
        cx, cy = math.cos(a) * r, math.sin(a) * r
        s = rng.uniform(.6, 1.0)
        for b in range(per):
            ang = rng.uniform(0, 2 * math.pi)
            up = rng.uniform(.55, .9)
            d = (math.cos(ang) * (1 - up), math.sin(ang) * (1 - up), up)
            ln = rng.uniform(.18, .32) * s * (1.4 if lod == 2 else 1)
            col = lambda tt, ss: lin(mix(green, straw, min(1, tt * 1.4)))
            blade(B, (cx, cy, -.02), d, ln, .012 if lod == 0 else .03 if lod == 1 else .07, .25, col, fold=False, segs=1)
            if lod == 0 and b % 4 == 0:
                # the eyelash seed head: a small flag at the top of a tall stem
                tip = Vector((cx, cy, 0)) + Vector(d) * ln * 1.35
                blade(B, tuple(tip - Vector((0, 0, .04))), (math.cos(ang + 1.6), math.sin(ang + 1.6), .2), .045, .02, 0,
                      lambda tt, ss: lin(head), fold=False, segs=1)
    return B


PLANTS = [('SM_SP_Juniper_A', 'Juniper', juniper, 'A'), ('SM_SP_Juniper_B', 'Juniper', juniper, 'B'),
          ('SM_SP_Creosote_A', 'Creosote', creosote, 'A'), ('SM_SP_Creosote_B', 'Creosote', creosote, 'B'),
          ('SM_SP_MormonTea_A', 'MormonTea', mormontea, 'A'),
          ('SM_SP_Yucca_A', 'Yucca', yucca, 'A'), ('SM_SP_Yucca_B', 'Yucca', yucca, 'B'),
          ('SM_SP_Grama_A', 'Grama', grama, 'A')]


def make_object(name, B, mat):
    me = B.mesh(name)
    me.materials.append(mat)
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def material(name):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    bsdf = nt.nodes.new('ShaderNodeBsdfPrincipled')
    attr = nt.nodes.new('ShaderNodeVertexColor')
    attr.layer_name = 'Col'
    sq = nt.nodes.new('ShaderNodeMix')
    sq.data_type = 'RGBA'
    sq.blend_type = 'MULTIPLY'
    sq.inputs['Factor'].default_value = 1.0
    nt.links.new(attr.outputs['Color'], sq.inputs[6])
    nt.links.new(attr.outputs['Color'], sq.inputs[7])
    nt.links.new(sq.outputs[2], bsdf.inputs['Base Color'])
    bsdf.inputs['Roughness'].default_value = .85
    if 'Specular IOR Level' in bsdf.inputs:
        bsdf.inputs['Specular IOR Level'].default_value = .25
    nt.links.new(bsdf.outputs['BSDF'], out.inputs['Surface'])
    m.use_backface_culling = name.endswith('2S') is False
    return m


def export(ob, path):
    bpy.ops.object.select_all(action='DESELECT')
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z', bake_anim=False,
                             add_leaf_bones=False, mesh_smooth_type='OFF', colors_type='LINEAR', use_custom_props=False)


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    OUT.mkdir(parents=True, exist_ok=True)
    mats = {False: material('M_S47_SlopePlant'), True: material('M_S47_SlopePlant2S')}
    contract = {'units': 'metres, Z up, pivot at the ground', 'fbx_axes': {'forward': '-Y', 'up': 'Z'}, 'vertex_colour': 'sqrt(linear albedo); material squares it',
                'meshes': {}}
    objects = {}
    for name, family, fn, var in PLANTS:
        mat = mats[family in TWO_SIDED]
        row = {'family': family, 'material': mat.name, 'lod_m': LOD_M[family], 'lods': []}
        for lod in range(3):
            B = fn(var, lod)
            lname = name if lod == 0 else '%s_LOD%d' % (name, lod)
            ob = make_object(lname, B, mat)
            objects[(name, lod)] = ob
            xs, ys, zs = [v.x for v in B.v], [v.y for v in B.v], [v.z for v in B.v]
            row['lods'].append({'name': lname, 'triangles': B.tris(), 'fbx': lname + '.fbx',
                                'bounds_m': [[min(xs), min(ys), min(zs)], [max(xs), max(ys), max(zs)]]})
            if EXPORT:
                export(ob, OUT / (lname + '.fbx'))
        contract['meshes'][name] = row
        print(name, [l['triangles'] for l in row['lods']], flush=True)
    (OUT / 'plants.json').write_text(json.dumps(contract, indent=1) + '\n')
    if PREVIEW:
        import preview_plants
        preview_plants.render(objects, Path(PREVIEW), mats)


if __name__ == '__main__':
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    main()
