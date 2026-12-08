# Soppelbingen paa gaarden i Caliche Night Shift (brief F, MODEL-PLAN 7.-8. des 2026).
# Eget prosedyrearbeid: all geometri og alle kart bygges fra tallene under. Fast seed.
#
#   blender -b --factory-startup -P build_yard_bin.py -- UTMAPPE [build|bake|preview|check]
#
# build   : geometri, UV, yard_bin.blend, FBX (LOD0, LOD1, UCX), build_report.json
# bake    : BaseColor, Normal, Roughness, Metallic (AO lagt inn i BC), 2048 px
# preview : Cycles CPU 960x540 med de bakte kartene
# check   : leser FBX-ene inn igjen og maaler (maal, trekanter, UV-overlapp, tetthet)
#
# Akser i Blender: x = bingens X (front mot +x, hengsel paa -x), y = -bingens Z (langs), z = opp.
# Importoppskriften (fieldintegration/import_recipe.py) gir UE (x,-y,z) cm, altsaa UE-lokal (X,Y,Z) = AtBin (X,Z,Y).
import bpy, bmesh, sys, os, json, math, random, zlib, struct
from mathutils import Vector
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ARGS = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
OUT = os.path.abspath(ARGS[0]) if ARGS else os.path.join(HERE, 'out')
STAGE = ARGS[1] if len(ARGS) > 1 else 'build'
EXTRA = ARGS[2:]
os.makedirs(OUT, exist_ok=True)
BLEND = os.path.join(OUT, 'yard_bin.blend')

SEED = 47
TEX = 2048
BODY = 'SM_CalicheLift_YardBinBody'
LID = 'SM_CalicheLift_YardBinLid'
MAT = 'M_CalicheLift_YardBin'
TSET = 'T_CalicheLift_YardBin'
BUDGET = {BODY: (3000, 6000), LID: (1000, 2000)}

# ---- maal fra S47MidnightStation.cpp InstallYardBin / PoseYardLid (meter) ----
W, L = 0.47, 0.79                # halv bredde (X) og halv lengde: 0,94 x 1,58
Z_SKID, Z_POCKET0, Z_POCKET1 = 0.0, 0.015, 0.115
Z_BASE0, Z_BASE1 = 0.10, 0.17
Z_WALL1 = 0.93                   # veggtopp = 0,16 + 0,77
RIM = 0.04                       # toppramme 40 x 40
POST = 0.05
SHEET_OUT = 0.008                # plata ligger 8 mm innenfor ytre maal
SHEET_T = 0.006
HINGE_X, HINGE_Z = -0.49, 0.954  # PoseYardLid: AtBin(-.49, .954, 0)
LID_W, LID_L, LID_H = 0.98, 1.63, 0.048
HINGE_Y = (-0.45, 0.45)
TAB = dict(x=(0.205, 0.462), y=(-0.46, -0.28), z=(0.902, 0.925))   # laaseflik ved AtBin(.34,.902,.37)
PLATE = dict(y=(-0.40, 0.40), z=(0.49, 0.73), x=(0.4615, 0.4665))  # skilt, TextRender staar paa x=.48


# ====================================================================== geometri
class Acc:
    """Samler trekanter med flateattributter: steel, plate, pri (UV-skala), wear og low
    (retninger som 'z-x+' der flaten er skjult og faar 0,3 x tetthet)."""
    def __init__(s):
        s.v, s.f, s.a, s.d = [], [], [], []      # d: per hjoerne-vertex (bulk 0..1, er hoeydefelt)

    def add_bm(s, bm, steel=0.0, plate=0.0, pri=1.0, wear=0.0, low=''):
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
        bmesh.ops.triangulate(bm, faces=bm.faces[:])
        bm.verts.index_update()
        off = len(s.v)
        s.v += [tuple(v.co) for v in bm.verts]
        s.d += [(0.0, 0.0, 0.0)] * len(bm.verts)
        for f in bm.faces:
            s.f.append(tuple(off + v.index for v in f.verts))
            s.a.append((steel, plate, pri, wear, low))
        bm.free()

    def add_tris(s, verts, tris, vd=None, steel=0.0, plate=0.0, pri=1.0, wear=0.0, low=''):
        off = len(s.v)
        s.v += [tuple(v) for v in verts]
        s.d += vd or [(0.0, 1.0, 0.0)] * len(verts)
        for t in tris:
            s.f.append(tuple(off + i for i in t))
            s.a.append((steel, plate, pri, wear, low))


def box(acc, lo, hi, bev=0.002, seg=1, **attr):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co = Vector([lo[i] + (v.co[i] + 0.5) * (hi[i] - lo[i]) for i in range(3)])
    if bev > 0:
        bmesh.ops.bevel(bm, geom=bm.edges[:], offset=bev, offset_type='OFFSET', segments=seg, profile=0.5, affect='EDGES')
    acc.add_bm(bm, **attr)


def cyl(acc, a, b, r, n=10, **attr):
    """Lukket sylinder fra a til b (akse langs en av hovedaksene)."""
    a, b = Vector(a), Vector(b)
    axis = (b - a).normalized()
    t = Vector((0, 0, 1)) if abs(axis.z) < 0.9 else Vector((1, 0, 0))
    u = axis.cross(t).normalized(); w = axis.cross(u)
    bm = bmesh.new()
    ra = [bm.verts.new(a + r * (math.cos(i * 2 * math.pi / n) * u + math.sin(i * 2 * math.pi / n) * w)) for i in range(n)]
    rb = [bm.verts.new(v.co + (b - a)) for v in ra]
    for i in range(n):
        j = (i + 1) % n
        bm.faces.new((ra[i], ra[j], rb[j], rb[i]))
    bm.faces.new(ra[::-1]); bm.faces.new(rb)
    acc.add_bm(bm, **attr)


def wedge(acc, p0, p1, p2, thick_axis, t0, t1, **attr):
    """Trekantet knekt: 2D-trekant p0,p1,p2 i planet uten thick_axis, ekstrudert t0..t1."""
    def full(p, t):
        c = list(p); c.insert(thick_axis, t); return Vector(c)
    bm = bmesh.new()
    a = [bm.verts.new(full(p, t0)) for p in (p0, p1, p2)]
    b = [bm.verts.new(full(p, t1)) for p in (p0, p1, p2)]
    bm.faces.new(a); bm.faces.new(b[::-1])
    for i in range(3):
        j = (i + 1) % 3
        bm.faces.new((a[i], b[i], b[j], a[j]))
    acc.add_bm(bm, **attr)


def grid(acc, pos, us, vs, flip=False, dfn=None, inner=0.0, **attr):
    """Hoeydefelt: pos(u,v) -> punkt. Normalen er du x dv, snudd med flip."""
    nu, nv = len(us), len(vs)
    verts = [pos(u, v) for u in us for v in vs]
    tris = []
    for i in range(nu - 1):
        for j in range(nv - 1):
            a, b, c, d = i * nv + j, (i + 1) * nv + j, (i + 1) * nv + j + 1, i * nv + j + 1
            q = ((a, b, c), (a, c, d)) if (i + j) % 2 == 0 else ((a, b, d), (b, c, d))
            for t in q:
                tris.append(t[::-1] if flip else t)
    vd = [(min(1.0, abs(dfn(u, v)) / 0.016) if dfn else 0.0, 1.0, inner) for u in us for v in vs]
    acc.add_tris(verts, tris, vd, **attr)


def lin(a, b, n):
    return [a + (b - a) * i / n for i in range(n + 1)]


def smooth01(x):
    x = max(0.0, min(1.0, x)); return x * x * (3 - 2 * x)


def dent_field(dents, u0, u1, v0, v1, wav=0.0012, phase=0.0, fall=0.07):
    """Innoverbuler (positiv dybde) og utoverbuler (negativ). Null i kanten."""
    def d(u, v):
        s = sum(dp * math.exp(-((u - cu) ** 2 + (v - cv) ** 2) / (r * r)) for cu, cv, r, dp in dents)
        s += wav * (math.sin(u * 7.3 + phase) * math.cos(v * 9.1 + 1.7 * phase) + 0.5 * math.sin(u * 17.0 + v * 13.0 + phase))
        edge = min(u - u0, u1 - u, v - v0, v1 - v)
        return s * smooth01(edge / fall)
    return d


def build_body():
    acc = Acc()
    xs = W - SHEET_OUT            # 0,462 ytterflate plate front/bak
    ys = L - SHEET_OUT            # 0,782 ytterflate plate ender
    zr0 = Z_WALL1 - RIM           # 0,89 underkant toppramme
    # --- meier og gaffellommer (0,85 x 0,15 x 0,10 fra 0,015), aapne roer ---
    for cy in (-0.54, 0.54):
        box(acc, (-0.425, cy - 0.055, Z_SKID), (0.425, cy + 0.055, Z_POCKET0), 0.002, steel=1.0, pri=0.6, low='z-z+')
        t = 0.007
        box(acc, (-0.425, cy - 0.075, Z_POCKET0), (0.425, cy + 0.075, Z_POCKET0 + t), 0.0015, pri=0.65, wear=1.0, low='z-')
        box(acc, (-0.425, cy - 0.075, Z_POCKET1 - t), (0.425, cy + 0.075, Z_POCKET1), 0.0015, pri=0.65, low='z+')
        for s in (-1, 1):
            y0 = cy + s * 0.075
            box(acc, (-0.425, min(y0, y0 - s * t), Z_POCKET0 + t), (0.425, max(y0, y0 - s * t), Z_POCKET1 - t), 0.0015, pri=0.65, low='z-z+')
    # --- bunnramme 0,94 x 1,58 x 0,07 paa 0,10 ---
    box(acc, (-W, -L, Z_BASE0), (W, L, Z_BASE1), 0.003, pri=0.8, low='z-z+')
    # --- hjoernestolper og toppramme (helteflater: to segmenter i fasen) ---
    for sx in (-1, 1):
        for sy in (-1, 1):
            x0, x1 = sorted((sx * W, sx * (W - POST))); y0, y1 = sorted((sy * L, sy * (L - POST)))
            box(acc, (x0, y0, Z_BASE1), (x1, y1, zr0), 0.004, 2, low='z-z+')
    for sx in (-1, 1):
        x0, x1 = sorted((sx * W, sx * (W - RIM)))
        box(acc, (x0, -L, zr0), (x1, L, Z_WALL1), 0.004, 2, wear=1.0 if sx > 0 else 0.3, low='z-')
    for sy in (-1, 1):
        y0, y1 = sorted((sy * L, sy * (L - RIM)))
        box(acc, (-(W - RIM), y0, zr0), (W - RIM, y1, Z_WALL1), 0.004, 2, wear=0.4, low='z-x-x+')
    # --- falset bunnkant mellom stolpene ---
    for sx in (-1, 1):
        x0, x1 = sorted((sx * W, sx * (xs - 0.001)))
        box(acc, (x0, -(L - POST), Z_BASE1), (x1, L - POST, Z_BASE1 + 0.04), 0.002, low='z-y-y+' + ('x-' if sx > 0 else 'x+'))
    for sy in (-1, 1):
        y0, y1 = sorted((sy * L, sy * (ys - 0.001)))
        box(acc, (-(W - POST), y0, Z_BASE1), (W - POST, y1, Z_BASE1 + 0.04), 0.002, low='z-x-x+' + ('y-' if sy > 0 else 'y+'))
    # --- bulkete veggplater: ytterside og innerside foelger samme felt ---
    yu = lin(-(L - POST), L - POST, 22); xu = lin(-(W - POST), W - POST, 12); zv = lin(Z_BASE1, zr0, 10)
    front = dent_field([(-0.30, 0.32, 0.12, 0.024), (0.25, 0.30, 0.10, 0.016), (0.53, 0.62, 0.07, 0.011), (-0.52, 0.66, 0.045, 0.012),
                        (-0.20, 0.79, 0.07, -0.0040), (0.50, 0.81, 0.06, -0.0035)], yu[0], yu[-1], zv[0], zv[-1], phase=0.3)
    back = dent_field([(0.0, 0.50, 0.13, 0.022), (-0.62, 0.35, 0.09, 0.014), (0.60, 0.70, 0.08, 0.012)],
                      yu[0], yu[-1], zv[0], zv[-1], phase=1.9)
    end_a = dent_field([(0.10, 0.45, 0.15, 0.028), (-0.18, 0.30, 0.06, 0.014), (-0.22, 0.72, 0.07, -0.003)], xu[0], xu[-1], zv[0], zv[-1], phase=2.7)
    end_b = dent_field([(-0.15, 0.55, 0.13, 0.022), (0.20, 0.30, 0.10, 0.015)], xu[0], xu[-1], zv[0], zv[-1], phase=4.1)
    grid(acc, lambda u, v: (xs - front(u, v), u, v), yu, zv, dfn=front)
    grid(acc, lambda u, v: (xs - SHEET_T - front(u, v), u, v), yu, zv, dfn=front, flip=True, inner=1.0, pri=0.65)
    grid(acc, lambda u, v: (-xs + back(u, v), u, v), yu, zv, dfn=back, flip=True)
    grid(acc, lambda u, v: (-xs + SHEET_T + back(u, v), u, v), yu, zv, dfn=back, inner=1.0, pri=0.65)
    grid(acc, lambda u, v: (u, ys - end_a(u, v), v), xu, zv, dfn=end_a, flip=True)
    grid(acc, lambda u, v: (u, ys - SHEET_T - end_a(u, v), v), xu, zv, dfn=end_a, inner=1.0, pri=0.65)
    grid(acc, lambda u, v: (u, -ys + end_b(u, v), v), xu, zv, dfn=end_b)
    grid(acc, lambda u, v: (u, -ys + SHEET_T + end_b(u, v), v), xu, zv, dfn=end_b, flip=True, inner=1.0, pri=0.65)
    # --- innvendig gulv, litt nedtraakket ---
    fx = lin(-(xs - SHEET_T) - 0.004, xs - SHEET_T + 0.004, 8); fy = lin(-(ys - SHEET_T) - 0.004, ys - SHEET_T + 0.004, 12)
    floor = dent_field([(0.05, 0.1, 0.30, 0.006), (-0.2, -0.45, 0.12, 0.005)], fx[0], fx[-1], fy[0], fy[-1], wav=0.0008)
    grid(acc, lambda u, v: (u, v, Z_BASE1 + 0.012 - floor(u, v)), fx, fy, dfn=floor, inner=1.0, pri=0.55)
    # --- stivere: to bak, to foran (som de gamle 2,5 x 4,5 x 78 ved Z = +-0,66) ---
    for cy in (-0.37, 0.37):
        box(acc, (-W, cy - 0.035, Z_BASE1 + 0.04), (-xs + 0.003, cy + 0.035, zr0), 0.002, low='x+z-z+')
    for cy in (-0.66, 0.66):
        box(acc, (xs - 0.003, cy - 0.0225, Z_BASE1 - 0.004), (0.4945, cy + 0.0225, 0.925), 0.003, steel=0.12, wear=0.6, low='x-z-')
    # --- skiltplate (teksten ligger i BC; TextRender paa x = 0,48 kan staa foran) ---
    box(acc, (PLATE['x'][0], PLATE['y'][0], PLATE['z'][0]), (PLATE['x'][1], PLATE['y'][1], PLATE['z'][1]), 0.0012, plate=1.0, pri=2.0, low='x-')
    # --- sveiset laaseflik med knekt, sjetongen ligger oppaa (AtBin(.34,.925,.37)) ---
    box(acc, (TAB['x'][0], TAB['y'][0], TAB['z'][0]), (TAB['x'][1], TAB['y'][1], TAB['z'][1]), 0.0025, steel=0.7, wear=1.0, pri=1.3)
    wedge(acc, (0.30, 0.902), (xs - SHEET_T + 0.002, 0.902), (xs - SHEET_T + 0.002, 0.79), 1, -0.374, -0.366, steel=0.7)
    # --- krampe for hengelaas paa fronten ved fliken ---
    box(acc, (W - 0.0005, -0.40, 0.894), (W + 0.004, -0.34, 0.926), 0.001, steel=1.0, wear=1.0)
    for dy in (-0.012, 0.012):
        box(acc, (W + 0.003, -0.37 + dy - 0.004, 0.906), (W + 0.022, -0.37 + dy + 0.004, 0.914), 0.001, steel=1.0, wear=1.0)
    box(acc, (W + 0.016, -0.386, 0.9045), (W + 0.0235, -0.354, 0.9155), 0.001, steel=1.0, wear=1.0)   # litt tykkere enn tindene: ingen sammenfallende flater
    # --- hengselklakker sveiset til bakre toppramme; boltene sitter paa lokket ---
    for hy in HINGE_Y:
        for s in (-1, 1):
            c = hy + s * 0.070
            box(acc, (-0.508, c - 0.004, 0.868), (-0.468, c + 0.004, 0.962), 0.0015, steel=0.8)
    return acc


def build_lid():
    """Lokalt: origo paa hengselaksen, x 0..0,98 fram, y +-0,815, z -0,024..+0,024."""
    acc = Acc()
    top = 0.014; T = 0.004
    ribs = (-0.56, -0.28, 0.0, 0.28, 0.56)
    FL = 0.006                                  # kantens godstykkelse; plata slutter mot innsiden av kanten
    ys = {-(LID_L / 2 - FL), LID_L / 2 - FL, -0.78, 0.78}
    for c in ribs:
        ys |= {c - 0.042, c - 0.030, c + 0.030, c + 0.042, c + 0.14, c - 0.14}
    ys = sorted(ys)
    xs = [0.0, 0.03, 0.055, 0.07, 0.19, 0.33, 0.47, 0.61, 0.75, 0.905, 0.92, 0.95, LID_W - FL]
    dents = dent_field([(0.55, 0.12, 0.30, 0.0055), (0.80, -0.45, 0.10, 0.008), (0.30, -0.14, 0.08, 0.004),
                        (0.45, 0.42, 0.06, -0.0045), (0.62, 0.14, 0.05, -0.0035)], 0, LID_W - FL, -(LID_L / 2 - FL), LID_L / 2 - FL, wav=0.0007, fall=0.05)

    def h(x, y):
        r = 0.0
        for c in ribs:
            d = abs(y - c)
            r = max(r, 1.0 if d <= 0.030 else max(0.0, 1.0 - (d - 0.030) / 0.012))
        r *= max(0.0, min(1.0, (x - 0.055) / 0.015, (0.92 - x) / 0.015))
        return min(top + 0.0098 * r - dents(x, y), 0.0238)
    grid(acc, lambda u, v: (u, v, h(u, v)), xs, ys, dfn=dents)
    grid(acc, lambda u, v: (u, v, h(u, v) - T), xs, ys, flip=True, dfn=dents, pri=0.85)
    # nedbrettet kant foran og paa endene (ingen bak: der sitter hengslene)
    box(acc, (LID_W - FL, -LID_L / 2, -LID_H / 2), (LID_W, LID_L / 2, top), 0.0015, wear=1.0)
    for s in (-1, 1):
        y0, y1 = sorted((s * LID_L / 2, s * (LID_L / 2 - 0.006)))
        box(acc, (0.0, y0, -LID_H / 2), (LID_W - FL, y1, top), 0.0015)
    box(acc, (-0.004, -(LID_L / 2 - FL), top - T), (0.0, LID_L / 2 - FL, top), 0.0008)
    # hengsler: roer med bolt, baand oppaa lokket med tre skruer
    for hy in HINGE_Y:
        cyl(acc, (0, hy - 0.062, 0), (0, hy + 0.062, 0), 0.011, 10, steel=1.0)
        cyl(acc, (0, hy - 0.078, 0), (0, hy + 0.078, 0), 0.0055, 6, steel=1.0)
        box(acc, (-0.008, hy - 0.027, 0.004), (0.012, hy + 0.027, 0.0198), 0.0015, steel=0.6)
        box(acc, (0.004, hy - 0.030, top - 0.002), (0.21, hy + 0.030, 0.0212), 0.0015, steel=0.6, wear=0.4)
        for bx in (0.04, 0.11, 0.18):
            cyl(acc, (bx, hy, 0.0205), (bx, hy, 0.0238), 0.009, 6, steel=1.0)
    return acc


# ====================================================================== UV
def cube_uvs(acc):
    """Kubeprojeksjon per trekant, speilvendt for negative flater. Skala = pri. En oey per del og retning."""
    uvs = []
    for (a, b, c), at in zip(acc.f, acc.a):
        pa, pb, pc = (Vector(acc.v[i]) for i in (a, b, c))
        n = (pb - pa).cross(pc - pa)
        k = max(range(3), key=lambda i: abs(n[i]))
        i, j = [(1, 2), (0, 2), (0, 1)][k]
        s = 1.0 if n[k] >= 0 else -1.0
        if k == 1: s = -s
        pri = at[2] * (0.3 if 'xyz'[k] + ('+' if n[k] >= 0 else '-') in at[4] else 1.0)
        uvs.append([(s * p[i] * pri, p[j] * pri) for p in (pa, pb, pc)])
    return uvs


def make_mesh(name, acc, uvs):
    me = bpy.data.meshes.new(name)
    me.from_pydata(acc.v, [], acc.f)
    me.update()
    uv = me.uv_layers.new(name='UVMap')
    col = me.color_attributes.new('m1', 'FLOAT_COLOR', 'CORNER')
    col2 = me.color_attributes.new('m2', 'FLOAT_COLOR', 'CORNER')
    for p in me.polygons:
        p.use_smooth = True
        at = acc.a[p.index]
        for k, li in enumerate(p.loop_indices):
            uv.data[li].uv = uvs[p.index][k]
            col.data[li].color = (at[1], at[3], at[0], 1.0)   # R plate, G wear, B steel
            d = acc.d[p.vertices[k]]
            col2.data[li].color = (d[0], d[1], d[2], 1.0)   # R bulk, G hoeydefelt, B innside
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def only(*obs):
    bpy.ops.object.select_all(action='DESELECT')
    for o in obs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = obs[0]


def pack(ob):
    only(ob)
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.context.scene.tool_settings.use_uv_select_sync = True
    bpy.ops.mesh.select_all(action='SELECT')
    try: bpy.ops.uv.select_all(action='SELECT')
    except Exception as e: print('uv.select_all', e)
    tries = (dict(rotate=True, rotate_method='CARDINAL', scale=True, margin_method='FRACTION', margin=0.0016, shape_method='CONCAVE'),
             dict(rotate=True, scale=True, margin=0.0035), dict(margin=0.0035))
    for kw in tries:
        try:
            bpy.ops.uv.pack_islands(**kw); print('pack_islands', kw); break
        except TypeError as e:
            print('pack_islands variant failed', e)
    bpy.ops.object.mode_set(mode='OBJECT')


def weighted_normals(ob):
    only(ob)
    m = ob.modifiers.new('WN', 'WEIGHTED_NORMAL')
    m.mode = 'FACE_AREA'; m.weight = 60; m.keep_sharp = False
    bpy.ops.object.modifier_apply(modifier=m.name)


def tri_count(ob):
    return sum(len(p.vertices) - 2 for p in ob.data.polygons)


def uv_stats(ob, res=TEX, grid_n=1024):
    """Overlapp (andel UV-piksler dekket av mer enn en trekant) og tetthet px/m."""
    me = ob.data; uv = me.uv_layers.active.data
    cnt = np.zeros((grid_n, grid_n), np.uint16)
    dens, areas, oob = [], [], 0
    for p in me.polygons:
        li = list(p.loop_indices)
        t = np.array([uv[i].uv[:] for i in li[:3]], np.float64)
        if t.min() < -1e-5 or t.max() > 1 + 1e-5: oob += 1
        ua = abs((t[1, 0] - t[0, 0]) * (t[2, 1] - t[0, 1]) - (t[2, 0] - t[0, 0]) * (t[1, 1] - t[0, 1])) / 2
        if p.area > 1e-9 and ua > 0:
            dens.append(math.sqrt(ua / p.area) * res); areas.append(p.area)
        q = t * grid_n
        x0, x1 = int(max(0, math.floor(q[:, 0].min()))), int(min(grid_n - 1, math.ceil(q[:, 0].max())))
        y0, y1 = int(max(0, math.floor(q[:, 1].min()))), int(min(grid_n - 1, math.ceil(q[:, 1].max())))
        if x1 < x0 or y1 < y0: continue
        gx, gy = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
        d = (q[1, 1] - q[2, 1]) * (q[0, 0] - q[2, 0]) + (q[2, 0] - q[1, 0]) * (q[0, 1] - q[2, 1])
        if abs(d) < 1e-12: continue
        w0 = ((q[1, 1] - q[2, 1]) * (gx - q[2, 0]) + (q[2, 0] - q[1, 0]) * (gy - q[2, 1])) / d
        w1 = ((q[2, 1] - q[0, 1]) * (gx - q[2, 0]) + (q[0, 0] - q[2, 0]) * (gy - q[2, 1])) / d
        inside = (w0 > 0.02) & (w1 > 0.02) & (1 - w0 - w1 > 0.02)
        cnt[y0:y1 + 1, x0:x1 + 1] += inside.astype(np.uint16)
    used = int((cnt > 0).sum()); over = int((cnt > 1).sum())
    dens = np.array(dens); areas = np.array(areas)
    order = np.argsort(dens); cw = np.cumsum(areas[order]) / areas.sum()
    return dict(uv_used_fraction=round(used / grid_n ** 2, 4), uv_overlap_pixels=over,
                uv_overlap_fraction=round(over / max(1, used), 5), uv_out_of_bounds_tris=oob,
                texel_px_per_m_median=round(float(dens[order][np.searchsorted(cw, 0.5)]), 1),
                texel_px_per_m_p10=round(float(dens[order][np.searchsorted(cw, 0.1)]), 1),
                texel_px_per_m_max=round(float(dens.max()), 1), area_m2=round(float(areas.sum()), 3))


def bounds(ob):
    cs = [ob.matrix_world @ v.co for v in ob.data.vertices]
    lo = [min(c[i] for c in cs) for i in range(3)]; hi = [max(c[i] for c in cs) for i in range(3)]
    return dict(min=[round(v, 4) for v in lo], max=[round(v, 4) for v in hi], size=[round(h - l, 4) for l, h in zip(lo, hi)])


# ====================================================================== materiale (prosedyre, bakes)
class X:
    """Liten uttrykksbygger over shadernoder."""
    nt = None

    def __init__(s, v): s.v = v

    @staticmethod
    def math(op, a, b=None, c=None):
        n = X.nt.nodes.new('ShaderNodeMath'); n.operation = op
        for i, v in enumerate((a, b, c)):
            if v is None: continue
            v = v.v if isinstance(v, X) else v
            if isinstance(v, (int, float)): n.inputs[i].default_value = v
            else: X.nt.links.new(v, n.inputs[i])
        return X(n.outputs[0])
    def __add__(s, o): return X.math('ADD', s, o)
    def __radd__(s, o): return X.math('ADD', o, s)
    def __sub__(s, o): return X.math('SUBTRACT', s, o)
    def __rsub__(s, o): return X.math('SUBTRACT', o, s)
    def __mul__(s, o): return X.math('MULTIPLY', s, o)
    def __rmul__(s, o): return X.math('MULTIPLY', o, s)
    def lt(s, o): return X.math('LESS_THAN', s, o)
    def gt(s, o): return X.math('GREATER_THAN', s, o)
    def abs(s): return X.math('ABSOLUTE', s)
    def max(s, o): return X.math('MAXIMUM', s, o)
    def min(s, o): return X.math('MINIMUM', s, o)
    def sat(s):
        r = X.math('ADD', s, 0.0); r.v.node.use_clamp = True; return r
    def step(s, lo, hi):
        n = X.nt.nodes.new('ShaderNodeMapRange'); n.interpolation_type = 'SMOOTHSTEP'
        X.nt.links.new(s.v, n.inputs['Value']); n.inputs['From Min'].default_value = lo; n.inputs['From Max'].default_value = hi
        return X(n.outputs[0])


def _sock(n, ident, out=False):
    for s in (n.outputs if out else n.inputs):
        if s.identifier == ident: return s
    raise KeyError(ident)


def mixc(fac, a, b):
    n = X.nt.nodes.new('ShaderNodeMix'); n.data_type = 'RGBA'; n.clamp_factor = True
    for ident, v in (('Factor_Float', fac), ('A_Color', a), ('B_Color', b)):
        s = _sock(n, ident); v = v.v if isinstance(v, X) else v
        if isinstance(v, (int, float)): s.default_value = v
        elif isinstance(v, tuple): s.default_value = (*v, 1.0)
        else: X.nt.links.new(v, s)
    return X(_sock(n, 'Result_Color', True))


def build_material(name, is_body, image):
    mat = bpy.data.materials.new(name); mat.use_nodes = True
    nt = mat.node_tree; nt.nodes.clear(); X.nt = nt
    N = nt.nodes.new
    tc = N('ShaderNodeTexCoord'); geo = N('ShaderNodeNewGeometry'); att = N('ShaderNodeAttribute'); att.attribute_name = 'm1'
    sp = N('ShaderNodeSeparateXYZ'); nt.links.new(tc.outputs['Object'], sp.inputs[0])
    sn = N('ShaderNodeSeparateXYZ'); nt.links.new(geo.outputs['Normal'], sn.inputs[0])
    sa = N('ShaderNodeSeparateColor'); nt.links.new(att.outputs['Color'], sa.inputs[0])
    px, py, pz = (X(sp.outputs[i]) for i in range(3))
    nz = X(sn.outputs[2]); nx = X(sn.outputs[0])
    plate, wearm, steel = (X(sa.outputs[i]) for i in range(3))
    att2 = N('ShaderNodeAttribute'); att2.attribute_name = 'm2'
    sa2 = N('ShaderNodeSeparateColor'); nt.links.new(att2.outputs['Color'], sa2.inputs[0])
    dentv, isgrid, innerf = (X(sa2.outputs[i]) for i in range(3))
    point = X(geo.outputs['Pointiness'])
    off = 0.0 if is_body else 11.3

    def noise(scale, detail=6.0, rough=0.55, aniso=None, seed=0.0):
        n = N('ShaderNodeTexNoise'); n.noise_dimensions = '3D'
        m = N('ShaderNodeMapping'); nt.links.new(tc.outputs['Object'], m.inputs['Vector'])
        m.inputs['Location'].default_value = (seed + off, seed * 0.7 - off, seed * 1.3)
        if aniso: m.inputs['Scale'].default_value = aniso
        nt.links.new(m.outputs[0], n.inputs['Vector'])
        n.inputs['Scale'].default_value = scale; n.inputs['Detail'].default_value = detail; n.inputs['Roughness'].default_value = rough
        return X(n.outputs[0])

    nA = noise(3.0, 5.0, 0.6, seed=1.0)        # store flak
    nB = noise(13.0, 8.0, 0.62, seed=4.0)      # rustmoenster
    nC = noise(90.0, 4.0, 0.6, seed=7.0)       # fint korn
    nD = noise(240.0, 2.0, 0.5, seed=9.0)      # groper
    streak = noise(1.0, 5.0, 0.6, aniso=(38.0, 38.0, 2.2), seed=12.0)
    up = nz.step(0.35, 0.9)
    edge = point.step(0.515, 0.60) * (1.0 - isgrid)     # bare paa fasede deler; paa hoeydefeltene gir den kantete flekker
    if is_body:
        # innsiden: platene er merket selv (en bulket ytterplate kommer ellers innenfor maalet); stolper o.l. etter posisjon
        inbox = px.abs().lt(0.443) * py.abs().lt(0.763) * pz.gt(0.171)
        inside = (innerf + inbox * (1.0 - isgrid) * pz.lt(0.90)).sat()
        low = 1.0 - pz.step(0.10, 0.50)
        splash = 1.0 - pz.step(0.02, 0.32)
        handw = (1.0 - (px - 0.45).abs().step(0.0, 0.07)) * pz.step(0.86, 0.90) * (1.0 - py.abs().step(0.15, 0.55))
        pool = up * 0.0
        outer_wall = (1.0 - inside) * (1.0 - inbox)
        ribfoot = px * 0.0
    else:
        inside = nz.lt(-0.5) * 1.0
        low = px * 0.0
        splash = low
        handw = px.step(0.86, 0.97) * (1.0 - py.abs().step(0.10, 0.50))
        pool = up * (1.0 - nA.step(0.40, 0.58))     # der vannet blir staaende mellom ribbene
        outer_wall = 1.0 - inside
        # skitt samler seg langs foten av de pressede ribbene (hver 0,28 m)
        rd = (X.math('FRACT', (py + 0.14) * (1.0 / 0.28)) - 0.5).abs() * 0.28
        ribfoot = (1.0 - (rd - 0.043).abs().step(0.0, 0.016)) * up * px.step(0.04, 0.08) * (1.0 - px.step(0.90, 0.94)) * (0.45 + nB * 0.9) * (1.0 - py.abs().step(0.64, 0.68))
    wear = (wearm * 0.6 + handw).sat()
    # rust: terskel paa stoey, mer nederst, inne, i kanter, i groper og der vann staar
    amount = (0.36 + low * 0.34 + inside * 0.26 + edge * 0.22 + dentv * 0.20 + pool * 0.40 + steel * 0.45 + wear * 0.10 + (1.0 - streak.step(0.35, 0.62)) * 0.12 - plate * 0.14 + ribfoot * 0.22)
    field = nB * 0.62 + nA * 0.38
    thr = 0.80 - amount * 0.42
    rust = (field - thr).step(-0.012, 0.03)
    rust_core = (field - thr).step(0.03, 0.14)
    halo = (field - thr).step(-0.09, 0.0) * (1.0 - rust)             # brunt slor rundt flakene
    chip = (wear * (nC.step(0.60, 0.72)) * nB.step(0.42, 0.58) * (1.0 - rust_core) * 0.9 + edge * wear * 0.22).sat()   # blankslitt staal
    # farger (lineaert)
    blue = mixc(nA.step(0.30, 0.75), (0.016, 0.060, 0.165), (0.035, 0.105, 0.245))
    blue = mixc(up * 0.22 + nC * 0.08, blue, (0.080, 0.135, 0.230))                 # solbleket, krittet overside
    blue = mixc(plate, blue, (0.010, 0.022, 0.050))                                # skiltplata er moerkere
    blue = mixc((1.0 - streak.step(0.30, 0.55)) * 0.55 * (1.0 - up), blue, (0.012, 0.020, 0.030))   # renner
    steelc = mixc(nB, (0.030, 0.027, 0.024), (0.070, 0.064, 0.058))
    base = mixc(steel, blue, steelc)
    if is_body:
        img = N('ShaderNodeTexImage'); img.image = bpy.data.images.load(os.path.join(HERE, 'sign_mask.png'), check_existing=True)
        img.image.colorspace_settings.name = 'Non-Color'; img.extension = 'CLIP'; img.interpolation = 'Cubic'
        cv = N('ShaderNodeCombineXYZ')
        u = (py - PLATE['y'][0]) * (1.0 / (PLATE['y'][1] - PLATE['y'][0])); v = (pz - PLATE['z'][0]) * (1.0 / (PLATE['z'][1] - PLATE['z'][0]))
        nt.links.new(u.v, cv.inputs[0]); nt.links.new(v.v, cv.inputs[1]); nt.links.new(cv.outputs[0], img.inputs['Vector'])
        si = N('ShaderNodeSeparateColor'); nt.links.new(img.outputs['Color'], si.inputs[0])
        onface = plate * nx.gt(0.7)
        ton = N('ShaderNodeValue'); ton.name = 'TEXT_ON'; ton.outputs[0].default_value = 1.0
        text = X(si.outputs[0]) * onface * (0.55 + nB.step(0.30, 0.55) * 0.45) * X(ton.outputs[0])
        rivet = X(si.outputs[1]) * onface
        base = mixc(text, base, (0.80, 0.69, 0.42))
        base = mixc(rivet * 0.5, base, steelc)
    else:
        rivet = px * 0.0
        text = rivet
    rustc = mixc(nB.step(0.35, 0.80), (0.030, 0.012, 0.006), (0.150, 0.054, 0.017))
    rustc = mixc(nD.step(0.45, 0.75) * 0.5, rustc, (0.020, 0.010, 0.006))
    col = mixc(halo * 0.55, base, (0.110, 0.050, 0.022))
    col = mixc(rust, col, rustc)
    col = mixc(text * 0.7, col, (0.62, 0.52, 0.31))      # sjablongen skinner gjennom rusten, saa teksten kan leses
    if is_body:
        scr = noise(1.0, 2.0, 0.5, aniso=(70.0, 2.5, 150.0), seed=21.0).step(0.63, 0.68) * pz.step(0.20, 0.30) * (1.0 - pz.step(0.50, 0.62)) * outer_wall * (1.0 - plate) * nx.abs().step(0.5, 0.8)
        col = mixc(scr * (1.0 - rust) * 0.8, col, (0.150, 0.120, 0.095))
    col = mixc(chip, col, (0.36, 0.35, 0.33))
    dustc = (0.300, 0.225, 0.140)                                                    # caliche-stoev
    dust = ((up * (0.03 + nA * 0.26) + splash * (0.25 + nB * 0.5)) * outer_wall * (1.0 - chip)).sat()
    col = mixc(dust * 0.75, col, dustc)
    grime = inside * (0.62 + (1.0 - pz.step(0.17, 0.60)) * 0.28) if is_body else inside * 0.45
    col = mixc(grime, col, (0.012, 0.010, 0.008))
    col = mixc((ribfoot * 0.5).sat(), col, (0.020, 0.016, 0.012))                                  # sot og sol inne
    rough = (0.46 + nC * 0.16 + up * 0.10)
    rough = rough + (0.90 - rough) * rust
    rough = rough + (0.34 - rough) * chip
    rough = rough + (0.93 - rough) * (dust * 0.8)
    rough = rough + (0.80 - rough) * (grime * 0.6)
    metal = (chip + steel * (1.0 - rust) * 0.55 * (1.0 - dust)).sat()
    # hoeyde i meter: lakktykkelse, appelsinhud, rustgroper, nagler, sjablong
    height = ((1.0 - rust) * 0.00035 + nC * 0.00006 + rust * nD * (-0.00030) + rust_core * (-0.00015)
              + nB * 0.00025 + rivet * 0.0016 + text * 0.00008 - chip * 0.0002)
    bump = N('ShaderNodeBump'); bump.inputs['Strength'].default_value = 1.0; bump.inputs['Distance'].default_value = 1.5
    nt.links.new(height.v, bump.inputs['Height'])
    bsdf = N('ShaderNodeBsdfPrincipled')
    nt.links.new(col.v, bsdf.inputs['Base Color']); nt.links.new(rough.sat().v, bsdf.inputs['Roughness'])
    nt.links.new(metal.v, bsdf.inputs['Metallic']); nt.links.new(bump.outputs[0], bsdf.inputs['Normal'])
    out = N('ShaderNodeOutputMaterial'); out.name = 'OUT'
    nt.links.new(bsdf.outputs[0], out.inputs['Surface'])
    for key, sock in (('BC', col), ('R', rough.sat()), ('M', metal)):
        e = N('ShaderNodeEmission'); e.name = 'EMIT_' + key; nt.links.new(sock.v, e.inputs['Color'])
    bsdf.name = 'BSDF'
    t = N('ShaderNodeTexImage'); t.name = 'BAKE'; t.image = image; nt.nodes.active = t
    return mat


# ====================================================================== steg: build
def export_fbx(path, obs):
    only(*obs)
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z',
                             mesh_smooth_type='FACE', use_tspace=True, add_leaf_bones=False, path_mode='AUTO')


def stage_build():
    random.seed(SEED)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    body_acc, lid_acc = build_body(), build_lid()
    # felles UV-pakking: ett midlertidig mesh med begge delene, slik at kartsettet deles
    both = Acc(); both.v = body_acc.v + lid_acc.v; both.d = body_acc.d + lid_acc.d
    nb = len(body_acc.v)
    both.f = body_acc.f + [tuple(i + nb for i in f) for f in lid_acc.f]; both.a = body_acc.a + lid_acc.a
    tmp = make_mesh('tmp_pack', both, cube_uvs(both))
    pack(tmp)
    uvd = tmp.data.uv_layers.active.data
    packed = [[tuple(uvd[li].uv) for li in p.loop_indices] for p in tmp.data.polygons]
    bpy.data.objects.remove(tmp)
    nfb = len(body_acc.f)
    body = make_mesh(BODY, body_acc, packed[:nfb])
    lid = make_mesh(LID, lid_acc, packed[nfb:])
    lid.location = (HINGE_X, 0.0, HINGE_Z)
    bpy.context.view_layer.update()
    img = bpy.data.images.new(TSET + '_bake', TEX, TEX, alpha=False, float_buffer=True)
    img.colorspace_settings.name = 'Non-Color'
    body.data.materials.append(build_material('BAKE_Body', True, img))
    lid.data.materials.append(build_material('BAKE_Lid', False, img))
    raw = {o.name: o.data.copy() for o in (body, lid)}        # foer egne normaler, til LOD1
    for o in (body, lid):
        weighted_normals(o)
    rep = {'seed': SEED, 'stage': 'build', 'objects': {}}
    for o in (body, lid):
        t = tri_count(o); lo, hi = BUDGET[o.name]
        rep['objects'][o.name] = dict(tris=t, budget=[lo, hi], in_budget=lo <= t <= hi, verts=len(o.data.vertices),
                                      bounds_world=bounds(o), pivot_world=[round(v, 4) for v in o.location], **uv_stats(o))
    for d in raw.values(): d.use_fake_user = True
    bpy.ops.wm.save_as_mainfile(filepath=BLEND)
    # ---- eksport: LOD0 med UCX, LOD1 for seg ----
    final = bpy.data.materials.new(MAT)
    exports = {}
    for o in (body, lid):
        o.data.materials.clear(); o.data.materials.append(final)
    ucx = None
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co = Vector((v.co.x * 2 * W, v.co.y * 2 * L, (v.co.z + 0.5) * Z_WALL1))
    me = bpy.data.meshes.new('UCX_' + BODY + '_01'); bm.to_mesh(me); bm.free()
    ucx = bpy.data.objects.new('UCX_' + BODY + '_01', me); bpy.context.scene.collection.objects.link(ucx)
    keep = lid.location.copy(); lid.location = (0, 0, 0); bpy.context.view_layer.update()
    export_fbx(os.path.join(OUT, BODY + '.fbx'), [body, ucx]); exports[BODY] = BODY + '.fbx'
    export_fbx(os.path.join(OUT, LID + '.fbx'), [lid]); exports[LID] = LID + '.fbx'
    for o in (body, lid):
        name = o.name
        o.name = name + '_src'; o.data.name = name + '_srcmesh'
        me = raw[name]; me.materials.clear(); me.materials.append(final)
        l1 = bpy.data.objects.new(name + '_LOD1', me); me.name = name + '_LOD1'
        bpy.context.scene.collection.objects.link(l1)
        only(l1)
        m = l1.modifiers.new('DEC', 'DECIMATE'); m.decimate_type = 'COLLAPSE'; m.ratio = 0.5; m.use_collapse_triangulate = True
        bpy.ops.object.modifier_apply(modifier=m.name)
        weighted_normals(l1)
        export_fbx(os.path.join(OUT, name + '_LOD1.fbx'), [l1]); exports[name + '_LOD1'] = name + '_LOD1.fbx'
        rep['objects'][name + '_LOD1'] = dict(tris=tri_count(l1), bounds_local=bounds(l1))
    lid.location = keep
    rep['exports'] = exports
    rep['collision'] = dict(name=ucx.name, size=[2 * W, 2 * L, Z_WALL1])
    json.dump(rep, open(os.path.join(OUT, 'build_report.json'), 'w'), indent=1)
    print('@@BUILD@@' + json.dumps(rep))
    for name, (lo, hi) in BUDGET.items():
        t = rep['objects'][name]['tris']
        assert lo <= t <= hi, (name, t, 'utenfor budsjett', lo, hi)


# ====================================================================== steg: bake
def write_png(path, arr):
    """arr: uint8 H x W x 3, rad 0 oeverst."""
    h, w, _ = arr.shape
    raw = b''.join(b'\x00' + arr[y].tobytes() for y in range(h))
    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xffffffff)
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(raw, 6)) + chunk(b'IEND', b''))


def coverage(ob, n=TEX):
    """Hvilke piksler (rad 0 oeverst) som har pikselsenter inne i en UV-trekant."""
    uv = ob.data.uv_layers.active.data
    m = np.zeros((n, n), bool)
    for p in ob.data.polygons:
        q = np.array([uv[i].uv[:] for i in list(p.loop_indices)[:3]], np.float64) * n
        x0, x1 = int(max(0, math.floor(q[:, 0].min()))), int(min(n - 1, math.ceil(q[:, 0].max())))
        y0, y1 = int(max(0, math.floor(q[:, 1].min()))), int(min(n - 1, math.ceil(q[:, 1].max())))
        d = (q[1, 1] - q[2, 1]) * (q[0, 0] - q[2, 0]) + (q[2, 0] - q[1, 0]) * (q[0, 1] - q[2, 1])
        if x1 < x0 or y1 < y0 or abs(d) < 1e-12: continue
        gx, gy = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
        w0 = ((q[1, 1] - q[2, 1]) * (gx - q[2, 0]) + (q[2, 0] - q[1, 0]) * (gy - q[2, 1])) / d
        w1 = ((q[2, 1] - q[0, 1]) * (gx - q[2, 0]) + (q[0, 0] - q[2, 0]) * (gy - q[2, 1])) / d
        m[y0:y1 + 1, x0:x1 + 1] |= (w0 >= 0) & (w1 >= 0) & (1 - w0 - w1 >= 0)
    return m[::-1].copy()


def dilate(img, mask, rounds=6):
    """Egen kantmargin: fyller utover fra dekte piksler, slik at to objekter i samme kart ikke maler over hverandre."""
    img = img.copy(); m = mask.copy()
    for _ in range(rounds):
        acc = np.zeros_like(img); cnt = np.zeros(m.shape, np.float32)
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                if not (dx or dy): continue
                sm = np.roll(np.roll(m, dy, 0), dx, 1); si = np.roll(np.roll(img, dy, 0), dx, 1)
                acc += si * sm[..., None]; cnt += sm
        new = (~m) & (cnt > 0)
        img[new] = acc[new] / cnt[new][:, None]
        m |= new
    return img


def srgb(x):
    x = np.clip(x, 0, 1)
    return np.where(x <= 0.0031308, x * 12.92, 1.055 * np.power(x, 1 / 2.4) - 0.055)


def stage_bake():
    bpy.ops.wm.open_mainfile(filepath=BLEND)
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.use_denoising = False
    body, lid = bpy.data.objects[BODY], bpy.data.objects[LID]
    img = bpy.data.images[TSET + '_bake']
    # materialet bygges paa nytt fra koden, slik at bare look-endringer ikke krever ny geometri eller ny UV
    body.data.materials[0] = build_material('BAKE_Body_r', True, img)
    lid.data.materials[0] = build_material('BAKE_Lid_r', False, img)
    which = [k for k in EXTRA if k in ('BC', 'BCN', 'R', 'M', 'N', 'AO')] or ['BC', 'BCN', 'R', 'M', 'N', 'AO']
    if sc.world is None: sc.world = bpy.data.worlds.new('W')
    cover = coverage(body) | coverage(lid)
    cache = os.path.join(OUT, 'bake_cache'); os.makedirs(cache, exist_ok=True)

    def grab():
        return np.array(img.pixels[:], np.float32).reshape(TEX, TEX, 4)[::-1, :, :3].copy()

    def clear(v):
        img.pixels.foreach_set(np.tile(np.array(v, np.float32), TEX * TEX))

    def wire(key):
        for o in (body, lid):
            nt = o.data.materials[0].node_tree
            if 'TEXT_ON' in nt.nodes: nt.nodes['TEXT_ON'].outputs[0].default_value = 0.0 if key == 'BCN' else 1.0
            src = nt.nodes['BSDF'] if key in ('N', 'AO') else nt.nodes['EMIT_' + ('BC' if key == 'BCN' else key)]
            nt.links.new(src.outputs[0], nt.nodes['OUT'].inputs['Surface'])
            nt.nodes.active = nt.nodes['BAKE']

    def bake(kind, obs, samples, **kw):
        sc.cycles.samples = samples
        only(*obs)
        bpy.ops.object.bake(type=kind, margin=0, use_clear=False, target='IMAGE_TEXTURES', **kw)

    for key in which:
        wire(key)
        if key in ('BC', 'BCN', 'R', 'M'):
            clear((0.03, 0.03, 0.03, 1) if key in ('BC', 'BCN') else (0.7, 0.7, 0.7, 1) if key == 'R' else (0, 0, 0, 1))
            bake('EMIT', [body, lid], 4)
        elif key == 'N':
            clear((0.5, 0.5, 1.0, 1))
            bake('NORMAL', [body, lid], 4, normal_space='TANGENT')
        elif key == 'AO':
            clear((1, 1, 1, 1))
            me = bpy.data.meshes.new('ground'); bm = bmesh.new(); bmesh.ops.create_grid(bm, size=4.0); bm.to_mesh(me); bm.free()
            ground = bpy.data.objects.new('ground', me); sc.collection.objects.link(ground)
            lid.hide_render = True; bake('AO', [body], 16); lid.hide_render = False
            body.hide_render = True; ground.hide_render = True; bake('AO', [lid], 16); body.hide_render = False
            bpy.data.objects.remove(ground)
        np.save(os.path.join(cache, key + '.npy'), dilate(grab(), cover))
        print('baked', key)
    # ---- sett sammen og skriv PNG ----
    have = {k: np.load(os.path.join(cache, k + '.npy')) for k in ('BC', 'BCN', 'R', 'M', 'N', 'AO') if os.path.exists(os.path.join(cache, k + '.npy'))}
    if 'AO' in have:
        ao = have['AO'][..., :1]
        write_png(os.path.join(OUT, TSET + '_AO.png'), (np.clip(np.repeat(ao, 3, 2), 0, 1) * 255 + 0.5).astype(np.uint8))
    for k, suffix in (('BC', '_BC'), ('BCN', '_BC_NoText')):
        if k in have:
            bc = have[k]
            if 'AO' in have:
                bc = bc * (0.30 + 0.70 * np.power(np.clip(ao, 0, 1), 1.25))
            write_png(os.path.join(OUT, TSET + suffix + '.png'), (srgb(bc) * 255 + 0.5).astype(np.uint8))
    for k in ('R', 'M'):
        if k in have:
            g = np.repeat(have[k].mean(axis=2, keepdims=True), 3, 2)
            write_png(os.path.join(OUT, TSET + '_' + k + '.png'), (np.clip(g, 0, 1) * 255 + 0.5).astype(np.uint8))
    if 'N' in have:
        n = np.clip(have['N'], 0, 1)
        write_png(os.path.join(OUT, TSET + '_N.png'), (n * 255 + 0.5).astype(np.uint8))          # OpenGL +Y (planen)
        dx = n.copy(); dx[..., 1] = 1 - dx[..., 1]
        write_png(os.path.join(OUT, TSET + '_N_DX.png'), (dx * 255 + 0.5).astype(np.uint8))      # DirectX -Y (import_recipe uten flip)
    stats = {k: [round(float(v[..., i].mean()), 4) for i in range(3)] for k, v in have.items()}
    json.dump(stats, open(os.path.join(OUT, 'bake_report.json'), 'w'), indent=1)
    print('@@BAKE@@' + json.dumps(stats))


# ====================================================================== steg: preview
def stage_preview():
    bpy.ops.wm.open_mainfile(filepath=BLEND)
    sc = bpy.context.scene
    body, lid = bpy.data.objects[BODY], bpy.data.objects[LID]
    pv = os.path.join(HERE, 'preview'); os.makedirs(pv, exist_ok=True)
    mat = bpy.data.materials.new('PV'); mat.use_nodes = True
    nt = mat.node_tree; b = nt.nodes['Principled BSDF']

    def tex(suffix, cs):
        t = nt.nodes.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(os.path.join(OUT, TSET + suffix + '.png'))
        t.image.colorspace_settings.name = cs; return t
    nt.links.new(tex('_BC', 'sRGB').outputs[0], b.inputs['Base Color'])
    nt.links.new(tex('_R', 'Non-Color').outputs[0], b.inputs['Roughness'])
    nt.links.new(tex('_M', 'Non-Color').outputs[0], b.inputs['Metallic'])
    nm = nt.nodes.new('ShaderNodeNormalMap'); nt.links.new(tex('_N', 'Non-Color').outputs[0], nm.inputs['Color'])
    nt.links.new(nm.outputs[0], b.inputs['Normal'])
    for o in (body, lid):
        o.data.materials.clear(); o.data.materials.append(mat)
    # bakke og vegg (bare kulisse for bildet)
    gm = bpy.data.materials.new('G'); gm.use_nodes = True
    gb = gm.node_tree.nodes['Principled BSDF']; gb.inputs['Base Color'].default_value = (0.22, 0.16, 0.10, 1); gb.inputs['Roughness'].default_value = 0.95
    me = bpy.data.meshes.new('ground'); bm = bmesh.new(); bmesh.ops.create_grid(bm, size=12.0); bm.to_mesh(me); bm.free()
    g = bpy.data.objects.new('ground', me); sc.collection.objects.link(g); me.materials.append(gm)
    wm = bpy.data.materials.new('Wm'); wm.use_nodes = True
    wm.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (0.45, 0.30, 0.17, 1)
    me = bpy.data.meshes.new('wall'); bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts: v.co = Vector((v.co.x * 0.2 - 0.82, v.co.y * 9, (v.co.z + 0.5) * 3.2))
    bm.to_mesh(me); bm.free(); w = bpy.data.objects.new('wall', me); sc.collection.objects.link(w); me.materials.append(wm)

    def light(name, kind, loc, energy, color=None, kelvin=None, size=0.6, aim=(0, 0, 0.6)):
        d = bpy.data.lights.new(name, kind); d.energy = energy
        if kind == 'AREA': d.size = size
        if kind == 'SUN': d.angle = math.radians(3)
        if color: d.color = color
        if kelvin:
            try: d.use_temperature = True; d.temperature = kelvin
            except Exception: pass
        o = bpy.data.objects.new(name, d); sc.collection.objects.link(o); o.location = loc
        o.rotation_euler = (Vector(aim) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
        return o
    night = [light('LGT_Key_Sodium', 'AREA', (2.6, -3.4, 3.0), 900, color=(1.0, 0.62, 0.28), size=0.5),
             light('LGT_Fill_Moon', 'SUN', (-3, 4, 6), 0.06, color=(0.55, 0.68, 1.0))]
    day = [light('LGT_Day_Sun', 'SUN', (3.0, -2.5, 5.0), 3.2, kelvin=5600),
           light('LGT_Day_Fill', 'AREA', (3.5, 3.0, 2.5), 500, size=4.0)]
    world = bpy.data.worlds.new('W'); world.use_nodes = True; sc.world = world
    bg = world.node_tree.nodes['Background']
    cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); sc.camera = cam
    sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = 40; sc.cycles.use_denoising = True
    sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = 960, 540, 100
    try: sc.view_settings.view_transform = 'AgX'
    except Exception: pass

    def shot(name, loc, aim, lens, angle, mode, exposure=0.0):
        cam.location = loc; cam.data.lens = lens
        cam.rotation_euler = (Vector(aim) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
        lid.rotation_euler = (0, -math.radians(angle), 0)       # aapner oppover om hengselaksen (lokal y)
        for o in night: o.hide_render = mode != 'night'
        for o in day: o.hide_render = mode != 'day'
        bg.inputs[0].default_value = (0.004, 0.006, 0.012, 1) if mode == 'night' else (0.45, 0.55, 0.75, 1)
        bg.inputs[1].default_value = 1.0 if mode == 'night' else 0.6
        sc.view_settings.exposure = exposure
        sc.render.filepath = os.path.join(pv, name + '.png')
        bpy.ops.render.render(write_still=True)
    shots = dict(
        front=lambda: shot('front', (3.0, 0.0, 1.0), (0, 0, 0.52), 40, 0, 'day'),
        trekvart=lambda: shot('trekvart', (2.3, -2.1, 1.6), (0, 0.05, 0.50), 38, 0, 'day'),
        naer=lambda: shot('naer', (1.05, -0.95, 1.32), (0.36, -0.37, 0.88), 42, 100, 'day'),
        aapen=lambda: shot('aapen', (1.87, -0.04, 1.6), (0.0, 0.0, 0.62), 28, 100, 'day'),
        natt=lambda: shot('natt', (2.3, -2.1, 1.6), (0, 0.05, 0.55), 38, 100, 'night', 0.5),
        bak=lambda: shot('bak', (-2.2, 2.2, 1.6), (0, 0, 0.55), 38, 0, 'day'),
        lokk=lambda: shot('lokk', (0.9, -0.2, 2.6), (0.0, 0.0, 0.93), 30, 0, 'day'),
    )
    for k in ([k for k in EXTRA if k in shots] or ['front', 'trekvart', 'naer', 'aapen', 'natt', 'lokk']):
        w.hide_render = k in ('bak',)
        shots[k]()


# ====================================================================== steg: check (les FBX tilbake)
def stage_check():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rep = {}
    for name in (BODY, LID, BODY + '_LOD1', LID + '_LOD1'):
        before = set(bpy.data.objects)
        bpy.ops.import_scene.fbx(filepath=os.path.join(OUT, name + '.fbx'))
        for o in set(bpy.data.objects) - before:
            if o.type != 'MESH': continue
            bpy.context.view_layer.update()
            r = dict(file=name + '.fbx', tris=tri_count(o), bounds=bounds(o), origin=[round(v, 4) for v in o.matrix_world.translation],
                     materials=[m.name for m in o.data.materials], uv_layers=[u.name for u in o.data.uv_layers])
            if not o.name.startswith('UCX_') and o.data.uv_layers:
                r.update(uv_stats(o))
            if name in (BODY, LID) and not o.name.startswith('UCX_'):
                try:        # mekanisk QA fra blender-skills paa det som faktisk ble eksportert
                    sys.path.insert(0, os.path.expanduser('~/.claude/skills/blender-skills/scripts'))
                    import qa_check
                    q = qa_check.run(objects=[o.name], profile='game')
                    r['qa'] = {k: q.get(k) for k in ('pass', 'errors', 'warnings')}
                except Exception as e:
                    r['qa'] = {'error': repr(e)}
            rep[o.name] = r
        for o in set(bpy.data.objects) - before:
            o.hide_set(True)
    json.dump(rep, open(os.path.join(OUT, 'check_report.json'), 'w'), indent=1)
    print('@@CHECK@@' + json.dumps(rep, indent=1))


for _stage in STAGE.split(','):      # f.eks. build,bake i ett kall (ett koe-slipp)
    {'build': stage_build, 'bake': stage_bake, 'preview': stage_preview, 'check': stage_check}[_stage]()
