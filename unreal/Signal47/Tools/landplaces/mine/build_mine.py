"""LAND-PLACES-MINE-20261114: the Esperanza mine on the west side, an original model after Tom's reference pack
(~/scratch-bm/refs/land-places-20261113/mine: hero, four views, details; shape and colour only, the stated measures win over the
pictures). Geometry: Tools/landplaces/lpkit.py (plain Python); surfaces, bake and export: lpbake.py (Blender 5.2) and the soil
surfaces below.

  python3 build_mine.py --dry                           measures and triangles, no Blender
  blender -b --python build_mine.py -- <work> [clay] [bake] [export] [look]      (through the queue: run.py blender mine ...)

Writes <work>/Export/SM_LP_Mine_*.fbx (+ _LOD1.._LOD3), <work>/textures/T_LP_Mine*_{BC,N,ORM}.png, <work>/Preview/*.png and
<work>/contract.json (triangles, bounds, pivots; Tools/landplaces/import_assets.py and S47LandMine.cpp use the same numbers).

The model's frame: metres, x east, y north, z up; the PLACE'S MIDDLE is the origin, on the ground of the cut in front of the portal.
The portal faces SOUTH (-y) here; the game turns the whole model a quarter (Unreal yaw -90) so it faces EAST, toward the highway and
SARO: a model point (x, y) is at place (x = -y, z = -x) (place metres: x east, z south). The adit runs north (+y) into its own hill.
What the game hangs on it (~/scratch-bm/land-places-20261114/mine/GAMEPLAY.md):
  the boards were pulled off and STACKED NEAT beside the portal (the finding, Reyes's tag, the CB, the ledger: four places say so);
  the boards across the portal are a mesh of their own (Boards) the game keeps hidden, if the owner ever wants the brief's gap back;
  "knocking down that shaft": 1.9 m in, the drift floor ends at a timbered winze (a shaft going down, black); a plank is nailed across
  in front of it. The player can walk in under the portal to the plank and look down; never further (the building rule: no dead end
  to hide in). The sound comes from 2 m under the place's middle, 0.8 m in front of the portal.
  the old basic shapes' first part (the west post, at place (-1, 1.2, 0)) is where lights and marks are put: in the mouth.
Measures: portal clear 1.80 x 2.00 m, posts and cap 0.25-0.28 m square; hill 7.2 m wide, 9.8 m deep, 4.2 m tall over the portal's
sill, its foot buried; the sill stands ROOT_LIFT over the highest ground under the adit (the land is not cut: the drift floor and
the winze must stay over it); spoil heaps 1.65 and 1.20 m; rail gauge 0.50 m, 3.9 m of it out of the mouth, sinking into the dirt;
ore car 1.2 x 0.8 x 0.8 m on its side; the shed's one standing wall 2.6 x 2.2 m; the board stack 2.2 x 0.67 x 0.48 m.
Parts (each a mesh of its own, its origin where the game seats it):
  Hill (the hill, the cut and the apron), Portal (posts, cap, lagging, headboard, the sign's board), Adit (sets, lagging, floor, the
  winze's collar, the plank across), Void (the black at the winze's bottom and the drift's end), Rail (rails and ties), SignLabel
  (ESPERANZA / KEEP OUT and the two survey tags: their own texture), Boards (hidden), all on the portal's seat; and HeapN, HeapS,
  Car, Stack, Shed, each seated on the ground under itself.
"""
import json, math, os, random, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import lpkit as K
from lpkit import N, add, sub, mul, unit, cross, basis, place, ring, TAU

DRY = '--dry' in sys.argv
argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
WORK = Path(argv[0] if argv else os.path.expanduser('~/scratch-bm/land-places-20261114/mine/work')).resolve()
WANT = argv[1:] or ['clay']
SRC = Path(os.path.expanduser(os.environ.get('S47_LP_SRC', '~/scratch-bm/land-places-20261114/mine'))).resolve()
UP = (0, 0, 1)

# ---------------------------------------------------------------- measures (metres, the model's frame)
P0 = 0.80                                  # the portal posts' front face; the place's middle is 0.8 m in front of it
OPEN_W, OPEN_H, POST, CAP_H, CAP_D = 1.80, 2.00, 0.25, 0.28, 0.28
POST_X = OPEN_W / 2 + POST / 2             # 1.025
LAG_Y = P0 + 0.14                          # the lagging and the headboard: their front face
ROOF, HOLE_X = 2.55, 1.75                  # the cut's top over the portal; the lagged face is that wide each side
HOLE_Y0, HOLE_Y1 = P0 + 0.16, P0 + 0.24    # the hill has no surface between these over |x| < HOLE_X: the lagging closes it
HT = 4.1
AP, AP_DROP = 0.28, 0.03                   # the apron falls 0.28 m a metre from the sill, 3 cm under the drift floor
ROOT_LIFT = 0.30                           # the sill over the highest ground under the adit (S47LandMine seats it so)
LIP, WINZE_END, ADIT_END = P0 + 1.9, P0 + 3.0, P0 + 5.0
ADIT_IN, SET_X, SET_POST, SET_TOP = 0.97, 0.85, 0.20, 1.95
WINZE_X, WINZE_FLOOR = 0.90, -0.20
PLANK_Y, PLANK_Z = LIP - 0.13, 0.95
GAUGE, RAIL_IN, RAIL_OUT = 0.50, P0 + 1.6, P0 - 3.9
HEAPS = {'HeapN': (3.0, -0.5, 2.0, 1.65, 3, (1.3, 0.9)), 'HeapS': (-3.5, -2.7, 1.4, 1.20, 7, (1.0, 1.12))}   # x, y, radius, top, seed, stretch
CAR, CAR_YAW = (1.30, -3.30), 12.0
STACK, STACK_W, STACK_L = (-1.85, -0.70), 0.67, 2.20
SHED, SHED_LEN, SHED_H = (4.40, -3.80), 2.60, 2.20
TAG = (4.5, 3.5)                           # Reyes's tag: place (-3.5, -4.5)
F10 = (-5.0, 0.0)                          # F10's stand: place (0, 5)


def to_place(x, y):
    return (-y, -x)


# ---------------------------------------------------------------- noise (plain, reproducible)
def _hash(i, j, s):
    n = (i * 374761393 + j * 668265263 + s * 982451653) & 0xffffffff
    n = ((n ^ (n >> 13)) * 1274126177) & 0xffffffff
    return ((n ^ (n >> 16)) & 0xffff) / 65535.0


def vnoise(x, y, s):
    i, j = math.floor(x), math.floor(y)
    fx, fy = x - i, y - j
    fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
    a, b, c, d = _hash(i, j, s), _hash(i + 1, j, s), _hash(i, j + 1, s), _hash(i + 1, j + 1, s)
    return (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fy


def fbm(x, y, s, octaves=4):
    v, amp, tot = 0.0, 1.0, 0.0
    for o in range(octaves):
        v += amp * (vnoise(x, y, s + o * 17) * 2 - 1)
        tot += amp
        x, y, amp = x * 2.03 + 3.1, y * 2.03 - 1.7, amp * 0.5
    return v / tot


def smooth(a, b, v):
    t = min(1.0, max(0.0, (v - a) / (b - a)))
    return t * t * (3 - 2 * t)


# ---------------------------------------------------------------- the hill
def dome(x, y):
    """The hillside the adit goes into: rising from the front, a broad top over the drift, falling away behind and to the sides
    (wider and a little higher to the west)."""
    ridge = HT * smooth(-2.5, 3.0, y) * (1 - smooth(5.6, 9.0, y)) * (1 - 0.03 * x)
    side = 1 - (smooth(1.5, 4.9, -x) if x < 0 else smooth(1.4, 3.9, x))
    return ridge * side


def yface(x):
    k = smooth(1.5, 2.5, abs(x))
    return P0 + 0.2 - 0.8 * max(0.0, abs(x) - 1.3) + k * 0.35 * fbm(x * 0.7, 3.0, 9)


def face(x, y):
    return max(0.0, y - yface(x)) * 2.2


def roof(x):
    return ROOF if abs(x) <= HOLE_X else max(0.0, ROOF - (abs(x) - HOLE_X) * 3.2)


def apron(x, y):
    """The cut's floor and the dump in front: from just under the drift floor at the sill, down and out."""
    return -AP * math.hypot(0.9 * x, min(0.0, y - P0), 1.5 * max(0.0, y - ADIT_END - 0.5)) - AP_DROP


def near_portal(x, y):
    return max(0.0, abs(x) - 2.0, (P0 - 0.6) - y, y - (P0 + 1.6))


def hill(x, y):
    behind = y >= HOLE_Y1 - 1e-9
    hh = min(dome(x, y), max(face(x, y), roof(x) if behind else 0.0))
    k = smooth(0.0, 1.2, near_portal(x, y)) * smooth(0.2, 1.2, hh)
    lumps = max(0.0, fbm(x * 0.9, y * 0.9, 4) - 0.1) * 0.55             # limestone breaking out in knobs
    return hh + k * (0.38 * fbm(x * 0.38, y * 0.38, 1) + 0.12 * fbm(x * 1.7, y * 1.7, 2) + lumps)


def H(x, y):
    hh = hill(x, y)
    return max(hh + apron(x, y) * (1 - smooth(0.0, 0.4, hh)), -1.1)


def axis(lo, hi, step, must):
    v = [lo + i * step for i in range(int(round((hi - lo) / step)) + 1)]
    v = [a for a in v if all(abs(a - m) > step * 0.3 for m in must)] + list(must)
    return sorted(set(round(a, 6) for a in v if lo - 1e-9 <= a <= hi + 1e-9))


def grid(key, xs, ys, zfn, mat, skip=None, dens=1.0, tone=0.0, sharp=80.0, attr=None):
    """A height field over the lines xs, ys: one chart, laid flat (the same texels at every level)."""
    x0, x1, y0, y1 = xs[0], xs[-1], ys[0], ys[-1]
    ch = K.ATL.chart(key, x1 - x0, y1 - y0, dens)
    nx = len(xs)
    Z = [[zfn(x, y) for x in xs] for y in ys]
    verts = [(x, y, Z[j][i]) for j, y in enumerate(ys) for i, x in enumerate(xs)]
    faces, uvs = [], []
    for j in range(len(ys) - 1):
        for i in range(nx - 1):
            if skip and skip(xs[i], xs[i + 1], ys[j], ys[j + 1], (Z[j][i], Z[j][i + 1], Z[j + 1][i + 1], Z[j + 1][i])):
                continue
            q = (j * nx + i, j * nx + i + 1, (j + 1) * nx + i + 1, (j + 1) * nx + i)
            faces.append(q)
            uvs.append(tuple((ch, (verts[k][0] - x0) / (x1 - x0), (verts[k][1] - y0) / (y1 - y0)) for k in q))
    # only the points a face uses (the skipped rim's would stand in the contract's bounds but not in the engine's)
    used = sorted({k for q in faces for k in q})
    at = {k: n for n, k in enumerate(used)}
    K.emit([verts[k] for k in used], [tuple(at[k] for k in q) for q in faces], uvs, mat, sharp, tone, attr)


def quad(key, a, b, c, d, mat, size, tone=0.0):
    """One flat quad a-b-c-d (counter-clockwise seen from its front)."""
    ch = K.ATL.chart(key, size[0], size[1])
    K.emit([a, b, c, d], [(0, 1, 2, 3)], [((ch, 0, 0), (ch, 1, 0), (ch, 1, 1), (ch, 0, 1))], mat, tone=tone)


# ---------------------------------------------------------------- atlases and parts
HILL_A, TIMBER_A, IRON_A = K.Atlas('MineHill', 4096), K.Atlas('MineTimber', 4096), K.Atlas('MineIron', 2048)


class Direct(K.Atlas):
    """Charts given their own place in the picture (labels, the black)."""
    def __init__(self, name, rects):
        K.Atlas.__init__(self, name, 1024)
        self.rects, self.locked = rects, True

    def chart(self, key, w, h, dens=1.0):
        c = self.charts.get(key)
        if not c:
            c = K.Chart(key, w, h, dens)
            u0, v0, u1, v1 = self.rects.get(key, (0, 0, 1, 1))
            c.x, c.y, c.pw, c.ph = u0 * self.size, v0 * self.size, (u1 - u0) * self.size, (v1 - v0) * self.size
            self.charts[key] = c
        return c


SIGN_RECT, TAGW_RECT, TAGE_RECT = (0.0, 0.66, 1.0, 1.0), (0.0, 0.40, 0.18, 0.55), (0.20, 0.40, 0.38, 0.55)
PLAIN_A = Direct('plain', {})
LABEL_A = Direct('label', {'sign/f': SIGN_RECT, 'tagW/f': TAGW_RECT, 'tagE/f': TAGE_RECT})
PORTAL_AT = (0.0, P0, 0.0)

P = {}
for _name, _atlas, _pivot, _group in (
        ('Hill', HILL_A, (0, 0, 0), 0), ('HeapN', HILL_A, (HEAPS['HeapN'][0], HEAPS['HeapN'][1], 0), 1), ('HeapS', HILL_A, (HEAPS['HeapS'][0], HEAPS['HeapS'][1], 0), 2),
        ('Portal', TIMBER_A, PORTAL_AT, 3), ('Adit', TIMBER_A, PORTAL_AT, 4), ('Stack', TIMBER_A, (STACK[0], STACK[1], 0), 5), ('Shed', TIMBER_A, (SHED[0], SHED[1], 0), 6),
        ('Boards', TIMBER_A, PORTAL_AT, 7), ('Rail', IRON_A, PORTAL_AT, 8), ('Car', IRON_A, (CAR[0], CAR[1], 0), 9),
        ('Void', PLAIN_A, PORTAL_AT, 10), ('SignLabel', LABEL_A, PORTAL_AT, 11)):
    P[_name] = K.Part(_name, _atlas, _pivot, _group)
LODS = {'Hill': 4, 'HeapN': 4, 'HeapS': 4, 'Portal': 4, 'Adit': 3, 'Stack': 3, 'Shed': 3, 'Boards': 2, 'Rail': 3, 'Car': 4, 'Void': 1, 'SignLabel': 1}


def timber(key, a, b, w, h, ref=UP, cham=0.012, dens=1.0, tone=0.0, caps=True, mat='wood'):
    """A sawn timber or board from a to b: w across, h along ref."""
    K.bar(key, a, b, K.sec_rect(w, h, cham), mat, ref=ref, dens=dens, tone=tone, cap0=caps and K.LOD < 3, cap1=caps and K.LOD < 3)


def nail(p, n, r=0.009):
    if K.LOD == 0:
        K.bolt('nail', p, n, r, 0.006, 'cast', segs=5, tone=1.0)


def xf(part, fn):
    g = part.lods[K.LOD]
    g.V[:] = [fn(v) for v in g.V]


# ---------------------------------------------------------------- the parts
def build_hill():
    K.target(P['Hill'])
    step = N(0.2, 0.4, 0.8, 1.6)
    xs = axis(-4.4, 4.4, step, [-HOLE_X, HOLE_X, -1.3, 1.3] if K.LOD < 3 else [-HOLE_X, HOLE_X])
    ys = axis(-3.0, 9.4, step, [P0, HOLE_Y0, HOLE_Y1])

    def skip(xa, xb, ya, yb, zs):
        if xa >= -HOLE_X - 1e-6 and xb <= HOLE_X + 1e-6 and ya >= HOLE_Y0 - 1e-6 and yb <= HOLE_Y1 + 1e-6:
            return True                                           # the lagged face of the cut, where the portal stands
        return max(zs) <= -0.75                                   # wholly under the land
    if K.LOD > 0:
        # the coarse levels reach no further than LOD0's kept cells (the import check: a level stays inside LOD0's frame); what is cut
        # off at the rim lies under the land
        x0s, y0s = axis(-4.4, 4.4, 0.2, [-HOLE_X, HOLE_X, -1.3, 1.3]), axis(-3.0, 9.4, 0.2, [P0, HOLE_Y0, HOLE_Y1])
        kept = [(xa, xb, ya, yb) for j in range(len(y0s) - 1) for i in range(len(x0s) - 1)
                for xa, xb, ya, yb in [(x0s[i], x0s[i + 1], y0s[j], y0s[j + 1])]
                if not skip(xa, xb, ya, yb, [H(xa, ya), H(xb, ya), H(xa, yb), H(xb, yb)])]
        lo_x, hi_x, lo_y, hi_y = min(k[0] for k in kept), max(k[1] for k in kept), min(k[2] for k in kept), max(k[3] for k in kept)
        xs = sorted(set(min(max(x, lo_x), hi_x) for x in xs))
        ys = sorted(set(min(max(y, lo_y), hi_y) for y in ys))
    grid('hill', xs, ys, H, 'soil', skip, dens=1.0, sharp=70.0)


def heap_profile(r, h):
    if K.LOD >= 2:
        return [(r * 1.3, -1.05), (r, 0.0), (r * 0.5, h * 0.72), (0.0, h)]
    return [(r * 1.3, -1.05), (r * 1.12, -0.3), (r, 0.0), (r * 0.74, h * 0.42), (r * 0.48, h * 0.84), (r * 0.33, h * 0.97), (r * 0.14, h), (0.0, h * 0.98)]


def build_heap(name):
    K.target(P[name])
    hx, hy, r, h, seed, st = HEAPS[name]

    def M(p):
        th = math.atan2(p[1], p[0])
        rr = math.hypot(p[0], p[1])
        f = 1 + 0.17 * fbm(math.cos(th) * 1.9 + seed, math.sin(th) * 1.9 + p[2] * 0.9, seed)
        z = p[2] + (0.13 * h * fbm(p[0] * 1.3, p[1] * 1.3, seed + 5) * smooth(0, 0.3, p[2]) * smooth(0.0, r * 0.15, rr) if p[2] > 0 else 0.0)
        return (hx + p[0] * f * st[0], hy + p[1] * f * st[1], z)
    K.revolve(name.lower(), heap_profile(r, h), M, N(40, 24, 14, 8), 'spoil', charts=2, sharp=70.0)
    if K.LOD < 2:                                                 # a few waste blocks lying on it
        rnd = random.Random(seed)
        prof = heap_profile(r, h)
        for i in range(N(16, 8)):
            q, th = 0.25 + 0.7 * rnd.random(), rnd.random() * TAU
            rr = r * q
            z = next((a[1] + (b[1] - a[1]) * (rr - a[0]) / (b[0] - a[0]) for a, b in zip(prof, prof[1:]) if b[0] <= rr <= a[0]), 0.0)
            c = M((rr * math.cos(th), rr * math.sin(th), z))
            s = 0.10 + 0.16 * rnd.random()
            x, y, zz = basis((rnd.random() - .5, rnd.random() - .5, 1.0), (1, 0, 0))
            K.revolve('blk%d' % i, [(s * math.sin(math.pi * k / 4) * (1.0 + 0.25 * (k % 2)), -s * 0.8 * math.cos(math.pi * k / 4)) for k in range(5)],
                      place(add(c, (0, 0, s * 0.35)), x, y, zz), 6, 'spoil', sharp=30.0, tone=rnd.random())


def build_portal():
    K.target(P['Portal'])
    rnd = random.Random(21)
    yc = P0 + POST / 2
    for s in (-1, 1):                                             # the posts, a hand into the ground, leaning in a little
        timber('post%d' % s, (s * POST_X, yc, -0.35), (s * (POST_X - 0.025), yc, OPEN_H), POST, POST, ref=(0, 1, 0), cham=0.02, tone=rnd.random())
    timber('cap', (-1.34, P0 + CAP_D / 2, OPEN_H + CAP_H / 2), (1.36, P0 + CAP_D / 2, OPEN_H + CAP_H / 2 + 0.01), CAP_D, CAP_H, cham=0.022, tone=.6)
    # the lagging each side of the posts, and over the cap up to the cut's top
    lz = LAG_Y + 0.025
    if K.LOD < 2:
        for s in (-1, 1):
            x = POST_X + POST / 2 + 0.005
            i = 0
            while x < HOLE_X + 0.05:
                w = 0.16 + 0.07 * rnd.random()
                xb = min(x + w, HOLE_X + 0.08)
                top = max(hill(xx, HOLE_Y1 + 0.01) for xx in (x, xb)) + 0.06
                timber('wing%d_%d' % (s, i), (s * (x + xb) / 2, lz, -0.25), (s * (x + xb) / 2, lz, min(top, ROOF + 0.06)), xb - x - 0.008, 0.05, ref=(0, 1, 0), cham=0.006, dens=0.9, tone=rnd.random())
                if K.LOD == 0:
                    for zz in (0.5, 1.6):
                        nail((s * (x + xb) / 2, LAG_Y - 0.001, zz), (0, -1, 0))
                x, i = xb, i + 1
        z, i = OPEN_H + CAP_H + 0.004, 0
        while z < ROOF:
            hgt = min(0.20 + 0.05 * rnd.random(), ROOF + 0.06 - z)
            timber('head%d' % i, (-HOLE_X - 0.05 + 0.04 * rnd.random(), lz, z + hgt / 2), (HOLE_X + 0.05 - 0.04 * rnd.random(), lz, z + hgt / 2), hgt - 0.008, 0.05, ref=(0, 1, 0), cham=0.006, dens=0.9, tone=rnd.random())  # (h along ref: the board's thickness)
            z, i = z + hgt, i + 1
    else:
        for s in (-1, 1):
            timber('wing%d_0' % s, (s * (POST_X + POST / 2 + HOLE_X + 0.08) / 2, lz, -0.25), (s * (POST_X + POST / 2 + HOLE_X + 0.08) / 2, lz, ROOF), HOLE_X + 0.08 - POST_X - POST / 2, 0.05, ref=(0, 1, 0))
        timber('head0', (-HOLE_X - 0.05, lz, (OPEN_H + CAP_H + ROOF + 0.06) / 2), (HOLE_X + 0.05, lz, (OPEN_H + CAP_H + ROOF + 0.06) / 2), ROOF + 0.06 - OPEN_H - CAP_H, 0.05, ref=(0, 1, 0))
    # the sign's board, nailed over the cap; its words are SignLabel
    timber('sign', (-0.66, LAG_Y - 0.018, 2.47), (0.66, LAG_Y - 0.018, 2.475), 0.035, 0.38, cham=0.008, tone=.3)
    if K.LOD == 0:
        for sx in (-0.6, 0.6):
            for sz in (2.33, 2.61):
                nail((sx, LAG_Y - 0.036, sz), (0, -1, 0), 0.008)
        for s in (-1, 1):                                         # spikes through the cap into the posts
            nail((s * POST_X, P0 - 0.001, OPEN_H + CAP_H / 2), (0, -1, 0), 0.013)
        nail((-POST_X, P0 - 0.002, 1.445), (0, -1, 0), 0.006)    # the survey tags' nails
        nail((POST_X, P0 - 0.002, 1.175), (0, -1, 0), 0.006)


def build_adit():
    K.target(P['Adit'])
    rnd = random.Random(33)
    # the floor: to the winze's lip, and on from its far side into the dark
    for key, ya, yb in (('floor0', P0 - 0.02, LIP), ('floor1', WINZE_END, ADIT_END)):
        xs = axis(-ADIT_IN, ADIT_IN, N(0.25, 0.5, 2.0), [])
        ys = axis(ya, yb, N(0.25, 0.5, 4.0), [ya, yb])
        grid(key, xs, ys, lambda x, y: 0.004 * math.sin(x * 9 + y * 5), 'soil', dens=0.8, sharp=80.0)
    sets = [P0 + 0.9, LIP + 0.1, WINZE_END - 0.1, P0 + 4.0, ADIT_END - 0.12]
    for i, y in enumerate(sets if K.LOD < 2 else sets[:3]):
        for s in (-1, 1):
            foot = WINZE_FLOOR - 0.1 if 1 <= i <= 2 else -0.1
            timber('sp%d_%d' % (i, s), (s * SET_X, y, foot), (s * (SET_X - 0.02), y, SET_TOP), SET_POST, SET_POST, ref=(0, 1, 0), cham=0.015, dens=0.8, tone=rnd.random())
        timber('sc%d' % i, (-1.02, y, SET_TOP + 0.11), (1.02, y, SET_TOP + 0.11), SET_POST, 0.22, cham=0.015, dens=0.8, tone=rnd.random())
    # lagging behind the posts and over the caps: boards along the drift with dark gaps between them
    n = N(8, 4, 1)
    for s in (-1, 1):
        for k in range(n):
            z0, z1 = SET_TOP * k / n, SET_TOP * (k + 1) / n
            timber('lagw%d_%d' % (s, k), (s * (ADIT_IN + 0.02), P0 + 0.22, (z0 + z1) / 2), (s * (ADIT_IN + 0.02), ADIT_END + 0.05, (z0 + z1) / 2), 0.04, (z1 - z0) - (0.018 if n > 1 else 0), ref=UP,
                   cham=0.005, dens=0.7, tone=rnd.random())
    m = N(8, 4, 1)
    for k in range(m):
        x0, x1 = -1.02 + 2.04 * k / m, -1.02 + 2.04 * (k + 1) / m
        timber('lagr%d' % k, ((x0 + x1) / 2, P0 + 0.22, SET_TOP + 0.24), ((x0 + x1) / 2, ADIT_END + 0.05, SET_TOP + 0.24), 0.04, (x1 - x0) - (0.015 if m > 1 else 0), ref=(1, 0, 0),   # (flat over the caps: h runs along ref; were on edge)
               cham=0.005, dens=0.7, tone=rnd.random())
    # the winze: a collar of timbers round a hole going down into the black, cribbed with boards
    timber('wcollar0', (-1.0, LIP + 0.06, 0.03), (1.0, LIP + 0.06, 0.03), 0.12, 0.14, cham=0.012, dens=0.8, tone=.8)
    timber('wcollar1', (-1.0, WINZE_END - 0.06, 0.03), (1.0, WINZE_END - 0.06, 0.03), 0.12, 0.14, cham=0.012, dens=0.8, tone=.7)
    for s in (-1, 1):
        timber('wside%d' % s, (s * (WINZE_X + 0.03), LIP + 0.12, -0.02), (s * (WINZE_X + 0.03), WINZE_END - 0.12, -0.02), 0.08, 0.12, cham=0.01, dens=0.8, tone=.5)
    for key, a, b in (('crib0', (-WINZE_X, LIP + 0.13, -0.11), (WINZE_X, LIP + 0.13, -0.11)), ('crib1', (-WINZE_X, WINZE_END - 0.13, -0.11), (WINZE_X, WINZE_END - 0.13, -0.11))):
        timber(key, a, b, 0.03, 0.22, cham=0.0, dens=0.6, tone=.9)
    for s in (-1, 1):
        timber('crib%d' % (s + 3), (s * (WINZE_X - 0.015), LIP + 0.12, -0.11), (s * (WINZE_X - 0.015), WINZE_END - 0.12, -0.11), 0.03, 0.22, cham=0.0, dens=0.6, tone=.9)
    # the plank nailed across in front of it, sagging a little
    timber('plank', (-1.0, PLANK_Y, PLANK_Z + 0.03), (1.0, PLANK_Y, PLANK_Z - 0.04), 0.035, 0.19, cham=0.006, dens=1.2, tone=.2)
    if K.LOD == 0:
        for s in (-1, 1):
            nail((s * SET_X, PLANK_Y - 0.018, PLANK_Z - s * 0.035), (0, -1, 0), 0.008)


def build_void():
    K.target(P['Void'])
    quad('winze', (-WINZE_X, LIP + 0.12, WINZE_FLOOR), (WINZE_X, LIP + 0.12, WINZE_FLOOR), (WINZE_X, WINZE_END - 0.12, WINZE_FLOOR), (-WINZE_X, WINZE_END - 0.12, WINZE_FLOOR), 'void', (1.8, 0.9))
    quad('end', (ADIT_IN + 0.05, ADIT_END, -0.02), (-ADIT_IN - 0.05, ADIT_END, -0.02), (-ADIT_IN - 0.05, ADIT_END, SET_TOP + 0.3), (ADIT_IN + 0.05, ADIT_END, SET_TOP + 0.3), 'void', (2, 2.3))


def rail_ground(y):
    return 0.0 if y >= P0 else apron(0.0, y)


def build_rail():
    K.target(P['Rail'])
    rnd = random.Random(44)
    y = RAIL_IN - 0.1
    i = 0
    while y > RAIL_OUT + 0.1:
        g = rail_ground(y)
        a = math.radians(rnd.uniform(-4, 4))
        dx, dy = 0.47 * math.cos(a), 0.47 * math.sin(a)
        timber('tie%d' % i, (-dx, y - dy, g - 0.005), (dx, y + dy, g - 0.005), 0.12, 0.08, cham=0.01, dens=1.0, tone=rnd.random())
        if K.LOD == 0:
            for s in (-1, 1):
                for e in (-1, 1):
                    K.bolt('spike', (s * GAUGE / 2 + e * 0.032, y, g + 0.035), UP, 0.008, 0.008, 'cast', segs=4, tone=1.0)
        y -= 0.52 + 0.08 * rnd.random()
        i += 1
    if K.LOD == 0:
        sec = [(-0.025, 0), (0.025, 0), (0.025, 0.008), (0.006, 0.012), (0.006, 0.045), (0.014, 0.05), (0.014, 0.065), (-0.014, 0.065), (-0.014, 0.05), (-0.006, 0.045), (-0.006, 0.012), (-0.025, 0.008)]
    elif K.LOD == 1:
        sec = [(-0.025, 0), (0.025, 0), (0.012, 0.065), (-0.012, 0.065)]
    else:
        sec = K.sec_rect(0.04, 0.07)
        sec = [(a, b + 0.035) for a, b in sec]
    ys = [RAIL_IN - k * (RAIL_IN - RAIL_OUT) / 12 for k in range(13)]
    for s in (-1, 1):
        pts = [(s * GAUGE / 2 + (0.03 * (1 - (y - RAIL_OUT) / 2.0) if (s > 0 and y < RAIL_OUT + 2.0) else 0.0), y, rail_ground(y) + 0.035 + (0.02 if (s > 0 and y < RAIL_OUT + 0.8) else 0.0)) for y in ys]
        K.sweep('rail%d' % s, sec, K.rings_path(pts, UP), 'cast', dens=1.0, vmax=1.4, tone=.6)


def build_car():
    """The ore car built upright (x along it, the tub open upward), then laid on its side, its wheels toward the cut's mouth side."""
    K.target(P['Car'])
    rnd = random.Random(55)
    b = [(-0.50, -0.31, 0.32), (0.50, -0.31, 0.32), (0.50, 0.31, 0.32), (-0.50, 0.31, 0.32)]
    t = [(-0.60, -0.40, 0.80), (0.60, -0.40, 0.80), (0.60, 0.40, 0.80), (-0.60, 0.40, 0.80)]

    def panel(key, b0, b1, t0, t1, size, nu=1, nw=1):
        def pt(u, w):
            lo, hi = K.lerp(b0, b1, u), K.lerp(t0, t1, u)
            dent = 0.018 * math.sin(math.pi * u) * math.sin(math.pi * w) if (K.LOD == 0 and key in ('tubS', 'tubE')) else 0.0
            p = K.lerp(lo, hi, w)
            return (p[0], p[1] + (dent if key == 'tubS' else 0.0), p[2])
        K.sheet(key, pt, nu, nw, 0.006 if K.LOD < 2 else 0.0, 'cast', size, dens=1.2, tone=rnd.random())
    k = N(3, 2, 1, 1)
    panel('tubS', b[0], b[1], t[0], t[1], (1.1, 0.5), k, k)
    panel('tubN', b[2], b[3], t[2], t[3], (1.1, 0.5), k, k)
    panel('tubW', b[3], b[0], t[3], t[0], (0.7, 0.5))
    panel('tubE', b[1], b[2], t[1], t[2], (0.7, 0.5), k, k)
    K.sheet('tubB', lambda u, w: (-0.5 + w, -0.31 + 0.62 * u, 0.32), 1, 1, 0.006 if K.LOD < 2 else 0.0, 'cast', (0.62, 1.0), dens=1.2, tone=.4)
    if K.LOD < 2:
        K.tube('rim', [t[0], t[1], t[2], t[3], t[0]], 0.014, N(6, 4), 'cast', ref=UP, cap0=False, cap1=False, dens=1.0, tone=.8)
        for s in (-1, 1):
            for xx in (-0.3, 0.3):
                K.bar('strap', (xx * 0.92, s * 0.322, 0.33), (xx * 1.1, s * 0.412, 0.79), K.sec_rect(0.045, 0.008), 'cast', ref=(0, s, 0), dens=1.0, cap0=False, cap1=False, tone=.9)
    for s in (-1, 1):
        K.bar('chan%d' % s, (-0.56, s * 0.22, 0.27), (0.56, s * 0.22, 0.27), K.sec_rect(0.05, 0.08, 0.006), 'cast', ref=UP, dens=1.0, tone=.7)
    for xx in (-0.32, 0.32):
        K.tube('axle', [(xx, -0.34, 0.15), (xx, 0.34, 0.15)], 0.025, N(8, 6, 4, 4), 'cast', dens=1.0, tone=.8)
        for s in (-1, 1):
            e1, e2 = ((1, 0, 0), (0, 0, 1)) if s < 0 else ((0, 0, 1), (1, 0, 0))
            K.revolve('wheel', [(0.0, -0.035), (0.17, -0.035), (0.17, -0.022), (0.15, -0.015), (0.15, 0.035), (0.05, 0.035), (0.04, 0.05), (0.0, 0.05)],
                      place((xx, s * 0.25, 0.15), e1, e2, (0, s, 0)), N(18, 12, 8, 6), 'cast', dens=1.0, tone=.6)
    if K.LOD < 2:
        K.bar('coupler', (0.56, 0, 0.27), (0.70, 0, 0.27), K.sec_rect(0.06, 0.04, 0.006), 'cast', ref=UP, dens=1.0, tone=.9)
        K.tube('ring', [(0.70 + 0.04 * math.cos(a * TAU / 8), 0.04 * math.sin(a * TAU / 8), 0.27) for a in range(9)], 0.01, 5, 'cast', ref=UP, cap0=False, cap1=False, tone=1.0)
    if K.LOD == 0:
        for s in (-1, 1):
            for xx in (-0.45, -0.15, 0.15, 0.45):
                K.bolt('rivet', (xx, s * 0.312, 0.36), (0, s, 0), 0.008, 0.005, 'cast', segs=5, tone=1.0)
    cy, sy = math.cos(math.radians(CAR_YAW)), math.sin(math.radians(CAR_YAW))
    roll = math.radians(8)

    def onside(p):
        x, y, z = p
        y, z = z, -y                                              # a quarter about x: the tub's mouth toward +y
        y, z = y * math.cos(roll) - z * math.sin(roll), y * math.sin(roll) + z * math.cos(roll)
        y, z = y - 0.40, z + 0.40 - 0.03
        return (CAR[0] + x * cy - y * sy, CAR[1] + x * sy + y * cy, z)
    xf(P['Car'], onside)
    low = min(v[2] for v in P['Car'].lods[K.LOD].V)
    xf(P['Car'], lambda v: (v[0], v[1], v[2] - low - 0.03))      # its low side 3 cm into the dirt


def build_stack():
    """The boards pulled off the portal, laid in a neat stack on stickers (the finding, the tag, the CB and the ledger)."""
    K.target(P['Stack'])
    rnd = random.Random(66)
    sx, sy = STACK
    layers = N(6, 6, 1)
    if layers == 1:
        timber('board0_0', (sx, sy - STACK_L / 2, 0.24), (sx, sy + STACK_L / 2, 0.24), STACK_W, 0.48, ref=UP)
        return
    z = 0.0
    for L in range(layers):
        if L:
            for k, yy in enumerate((-0.85, 0.0, 0.85)):
                timber('stick%d_%d' % (L, k), (sx - STACK_W / 2 + 0.02, sy + yy, z + 0.017), (sx + STACK_W / 2 - 0.02, sy + yy, z + 0.017), 0.04, 0.035, cham=0.004, dens=0.9, tone=.5)
            z += 0.035
        for j in range(3):
            xx = sx + (j - 1) * 0.225 + rnd.uniform(-0.01, 0.01)
            dy, dx = rnd.uniform(-0.05, 0.05), rnd.uniform(-0.012, 0.012)
            ln = STACK_L - rnd.uniform(0, 0.15)
            timber('board%d_%d' % (L, j), (xx - dx, sy - ln / 2 + dy, z + 0.025), (xx + dx, sy + ln / 2 + dy, z + 0.025), 0.21, 0.05, cham=0.006, dens=1.0, tone=rnd.random())
            if K.LOD == 0 and L == layers - 1:
                for e in (-1, 1):
                    p = (xx, sy + e * (ln / 2 - 0.12) + dy, z + 0.05)
                    K.tube('bent', [p, add(p, (0.0, 0.0, 0.045)), add(p, (0.02, e * 0.025, 0.06))], 0.003, 4, 'cast', ref=(1, 0, 0), cap0=False, tone=1.0)
        z += 0.05


def build_shed():
    """What is left of the tool shed: one wall still standing, leaning; its rafters and boards down behind it."""
    K.target(P['Shed'])
    rnd = random.Random(77)
    sx, sy = SHED
    hl = SHED_LEN / 2
    lean = math.radians(5)

    def L(p):
        x, y, z = p
        return (sx + x, sy + y + z * math.sin(lean), z * math.cos(lean))
    pieces = []
    for s in (-1, 1):
        pieces.append(('spost%d' % s, (s * (hl - 0.06), 0.05, -0.3), (s * (hl - 0.06), 0.05, SHED_H), 0.10, 0.10, (0, 1, 0)))
    pieces.append(('splate', (-hl, 0.05, SHED_H + 0.03), (hl, 0.05, SHED_H + 0.03), 0.10, 0.06, UP))
    pieces.append(('ssill', (-hl, 0.05, 0.02), (hl, 0.05, 0.02), 0.10, 0.08, UP))
    for key, a, b, w, h, ref in pieces:
        timber(key, L(a), L(b), w, h, ref=unit(sub(L(add(a, ref)), L(a))) if ref != UP else unit(sub(L(add(a, UP)), L(a))), cham=0.01, tone=rnd.random())
    if K.LOD < 2:
        x, i = -hl, 0
        while x < hl - 0.05:
            w = 0.17 + 0.06 * rnd.random()
            xb = min(x + w, hl)
            if i != 7:                                            # one board gone
                top = SHED_H + 0.04 - (0.35 * rnd.random() if rnd.random() < 0.3 else 0.0)
                m = (x + xb) / 2
                timber('sb%d' % i, L((m, -0.015, -0.05)), L((m, -0.015, top)), xb - x - 0.01, 0.025, ref=unit(sub(L((m, -1.015, 0)), L((m, -0.015, 0)))), cham=0.004, dens=0.9, tone=rnd.random())
                if K.LOD == 0:
                    for zz in (0.25, SHED_H - 0.1):
                        nail(L((m, -0.03, zz)), (0, -1, 0), 0.007)
            x, i = xb, i + 1
    else:
        timber('sb0', L((0, -0.015, -0.05)), L((0, -0.015, SHED_H)), SHED_LEN, 0.025, ref=(0, -1, 0))
    # down behind it: a rafter from the plate to the ground, a few boards
    timber('raft0', L((hl - 0.1, 0.1, SHED_H)), (sx + hl + 0.9, sy + 1.9, 0.05), 0.07, 0.14, ref=UP, cham=0.008, tone=.4)
    if K.LOD < 2:
        timber('raft1', L((-hl + 0.3, 0.1, SHED_H)), (sx - hl + 0.6, sy + 2.0, 0.06), 0.07, 0.14, ref=UP, cham=0.008, tone=.6)
        for j in range(N(6, 3)):
            a = rnd.uniform(-0.5, 0.5)
            cx, cy = sx + rnd.uniform(-1.0, 1.2), sy + 0.6 + rnd.uniform(0, 1.3)
            ln = rnd.uniform(1.2, 2.1)
            z = 0.015 + 0.03 * j
            timber('down%d' % j, (cx - math.cos(a) * ln / 2, cy - math.sin(a) * ln / 2, z), (cx + math.cos(a) * ln / 2, cy + math.sin(a) * ln / 2, z + rnd.uniform(0, 0.12)), 0.2, 0.025, ref=UP, cham=0.004, dens=0.9, tone=rnd.random())


def build_boards():
    """The brief's boarding across the portal with a squeeze gap (0.45 m, right of the middle): kept hidden by the game; the text
    says the boards are off and stacked."""
    K.target(P['Boards'])
    rnd = random.Random(88)
    z, i = 0.12, 0
    while z < OPEN_H - 0.1:
        hgt = 0.21 + 0.03 * rnd.random()
        right = 0.43 if z < 1.55 else 1.12
        timber('bx%d' % i, (-1.12, P0 - 0.03, z + hgt / 2), (right, P0 - 0.03, z + hgt / 2 + rnd.uniform(-0.03, 0.03)), 0.04, hgt - 0.02, ref=UP, cham=0.006, dens=1.0, tone=rnd.random())
        z, i = z + hgt, i + 1


def build_label():
    K.target(P['SignLabel'])
    y = LAG_Y - 0.0365
    K.sheet('sign', lambda u, w: (-0.64 + 1.28 * u, y, 2.29 + 0.37 * w), 1, 1, 0, 'label', (1.28, 0.37), back=False)
    K.sheet('tagW', lambda u, w: (-POST_X - 0.035 + 0.07 * u, P0 - 0.0015, 1.42 + 0.05 * w), 1, 1, 0, 'label', (0.07, 0.05), back=False)
    K.sheet('tagE', lambda u, w: (POST_X - 0.025 + 0.065 * u, P0 - 0.0015, 1.15 + 0.05 * w), 1, 1, 0, 'label', (0.065, 0.05), back=False)


BUILDERS = {'Hill': build_hill, 'HeapN': lambda: build_heap('HeapN'), 'HeapS': lambda: build_heap('HeapS'), 'Portal': build_portal, 'Adit': build_adit, 'Stack': build_stack,
            'Shed': build_shed, 'Boards': build_boards, 'Rail': build_rail, 'Car': build_car, 'Void': build_void, 'SignLabel': build_label}


def build_all():
    for lod in range(4):
        K.LOD = lod
        for name, fn in BUILDERS.items():
            if lod < LODS[name]:
                fn()
        if lod == 0:
            for a in (HILL_A, TIMBER_A, IRON_A):
                a.pack()
    K.LOD = 0


# ---------------------------------------------------------------- what the code needs (S47LandMine.cpp holds the same numbers)
def boxes():
    """Walk boxes (model x0, x1, y0, y1): what holds a walker; truck boxes and circles: what holds the truck (> 0.45 m high)."""
    walk = [('post W + lagging', -HOLE_X - 0.08, -(OPEN_W / 2) + 0.02, P0 - 0.02, P0 + 0.30), ('post E + lagging', OPEN_W / 2 - 0.02, HOLE_X + 0.08, P0 - 0.02, P0 + 0.30),
            ('adit wall W', -1.45, -(SET_X - SET_POST / 2), P0 + 0.30, ADIT_END + 0.1), ('adit wall E', SET_X - SET_POST / 2, 1.45, P0 + 0.30, ADIT_END + 0.1),
            ('winze and on', -(SET_X - SET_POST / 2), SET_X - SET_POST / 2, PLANK_Y - 0.02, ADIT_END + 0.1),
            ('stack', STACK[0] - STACK_W / 2, STACK[0] + STACK_W / 2, STACK[1] - STACK_L / 2, STACK[1] + STACK_L / 2),
            ('shed wall', SHED[0] - SHED_LEN / 2, SHED[0] + SHED_LEN / 2, SHED[1] - 0.03, SHED[1] + 0.25)]
    cb = P['Car'].bounds()
    walk.append(('car', cb[0][0] + 0.05, cb[1][0] - 0.05, cb[0][1] + 0.05, cb[1][1] - 0.05))
    return walk


def heap_core(name):
    hx, hy, r, h, seed, st = HEAPS[name]
    prof = heap_profile(r, h)
    for a, b in zip(prof, prof[1:]):
        if a[1] <= 0.45 <= b[1]:
            return a[0] + (b[0] - a[0]) * (0.45 - a[1]) / (b[1] - a[1])
    return 0.0


def report():
    rows = K.measure(P.values(), (0, 1, 2, 3))
    total = [sum(r['triangles'][min(l, len(r['triangles']) - 1)] for n, r in rows.items() if n != 'Boards') for l in range(4)]
    hb = P['Hill'].bounds()
    mound_box = (-2.3, 2.3, P0 + 0.6, P0 + 5.6)
    least = min(H(mound_box[0] + (mound_box[1] - mound_box[0]) * i / 20, mound_box[2] + (mound_box[3] - mound_box[2]) * j / 20) for i in range(21) for j in range(21))
    over = min(hill(x * 0.05, y * 0.05) - (SET_TOP + 0.28) for x in range(-22, 23) for y in range(int((P0 + 0.3) * 20), int(ADIT_END * 20) + 1))
    walk = boxes()
    def clear(pt):
        return min(math.hypot(max(b[1] - pt[0], 0, pt[0] - b[2]), max(b[3] - pt[1], 0, pt[1] - b[4])) for b in walk)
    facts = {'portal_clear_m': [OPEN_W, OPEN_H], 'hill_bounds_m': [[round(v, 2) for v in hb[0]], [round(v, 2) for v in hb[1]]], 'hill_top_m': round(max(v[2] for v in P['Hill'].lods[0].V), 2),
             'hill_over_adit_least_m': round(over, 2), 'mound_truck_box_m': mound_box, 'mound_truck_box_least_height_m': round(least, 2),
             'heap_core_r_at_045_m': {n: round(heap_core(n), 2) for n in HEAPS}, 'car_bounds_m': [[round(v, 2) for v in P['Car'].bounds()[0]], [round(v, 2) for v in P['Car'].bounds()[1]]],
             'stack_top_m': round(P['Stack'].bounds()[1][2], 3), 'shed_bounds_m': [[round(v, 2) for v in P['Shed'].bounds()[0]], [round(v, 2) for v in P['Shed'].bounds()[1]]],
             'walk_boxes_model_m': [[b[0]] + [round(v, 3) for v in b[1:]] for b in walk],
             'tag_clear_m': round(clear(TAG), 2), 'f10_clear_m': round(clear(F10), 2),
             'tag_hill_height_m': round(H(*TAG), 2), 'f10_hill_height_m': round(H(*F10), 2),
             'triangles_per_lod_shown': total,
             'atlas': {a.name: {'size': a.size, 'texels_per_m': round(a.scale, 1), 'fill': round(a.fill(), 3), 'charts': len(a.charts), 'missed': len(a.missed)} for a in (HILL_A, TIMBER_A, IRON_A)}}
    return rows, facts


build_all()
ROWS, FACTS = report()
if DRY:
    for n, r in ROWS.items():
        print('%-10s tris %-26s min %s max %s' % (n, r['triangles'], r['min_m'], r['max_m']))
    print(json.dumps(FACTS, indent=1))
    sys.exit(0)

# ================================================================ Blender
import bpy
import lpbake as B

for sub_ in ('Export', 'textures', 'Preview'):
    (WORK / sub_).mkdir(parents=True, exist_ok=True)
PH = SRC.parent / 'windmill' / 'dl' / 'polyhaven'          # the windmill's Poly Haven downloads (CC0), shared
TEXR = Path(os.path.expanduser('~/scratch-bm/refs/textures-20261112'))
B.TEX.update({'galv': TEXR / 'saro' / 'galvanized.png', 'rust': PH / 'rusty_metal_02_diff_2k.jpg', 'rust2': PH / 'rusty_metal_05_diff_2k.jpg',
              'wood': PH / 'wood_planks_grey_diff_2k.jpg', 'conc': PH / 'rough_concrete_diff_2k.jpg', 'conc2': PH / 'dirty_concrete_diff_2k.jpg',
              'gravel': TEXR / 'substation' / 'gravel.png', 'rock': PH / 'rough_concrete_diff_2k.jpg'})
ATLAS_OF = {'MineHill': ['Hill', 'HeapN', 'HeapS'], 'MineTimber': ['Portal', 'Adit', 'Stack', 'Shed', 'Boards'], 'MineIron': ['Rail', 'Car']}
KINDS = ('wood', 'cast', 'soil', 'spoil')
B.reset()


def soil(name, pale):
    """Desert soil with limestone breaking through where it is steep (the hill), or pale waste rock (the heaps), on the same
    footing as lpbake's surfaces (registered for the bake)."""
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    nt.nodes.clear()
    co = B.attr(nt, 'rest', 'Vector')
    tone = B.attr(nt, 'tone')
    geo = nt.nodes.new('ShaderNodeNewGeometry')
    nz = nt.nodes.new('ShaderNodeSeparateXYZ')
    nt.links.new(geo.outputs['Normal'], nz.inputs[0])
    g = B.image(nt, co, B.TEX['gravel'], 1.1 if pale else 1.6)
    rk = B.image(nt, co, B.TEX['rock'], 2.4)
    glum, rlum = B.bw(nt, g), B.bw(nt, rk)
    steep = B.ramp(nt, nz.outputs[2], 0.86, 0.5)
    patch = B.noise(nt, co, 0.55, 4.0, 0.6)
    rockm = B.fmath(nt, 'ADD', B.fmath(nt, 'MULTIPLY', steep, 0.35 if pale else 1.1), B.fmath(nt, 'MULTIPLY', B.ramp(nt, patch, 0.56, 0.72), 0.25 if pale else 0.7), True)
    tint = (0.86, 0.78, 0.64) if pale else (0.66, 0.50, 0.34)
    base = B.mixc(nt, 1.0, B.mixc(nt, 0.45 if pale else 0.3, g, glum), tint, 'MULTIPLY')
    rock = B.mixc(nt, 1.0, B.mixc(nt, 0.6, rk, rlum), (0.92, 0.84, 0.70) if pale else (0.80, 0.68, 0.52), 'MULTIPLY')
    col = B.mixc(nt, rockm, base, rock)
    crev = B.ramp(nt, B.occl(nt, 0.06), 0.92, 0.35)
    col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', crev, 0.55), col, (0.16, 0.13, 0.10))
    tv = B.fmath(nt, 'ADD', B.fmath(nt, 'MULTIPLY', B.noise(nt, co, 0.9, 3.0, 0.5), 0.18), B.fmath(nt, 'SUBTRACT', 0.95, B.fmath(nt, 'MULTIPLY', tone, 0.12)))
    col = B.mixc(nt, 1.0, col, tv, 'MULTIPLY')
    r = B.fmath(nt, 'SUBTRACT', 0.97, B.fmath(nt, 'MULTIPLY', glum, 0.1))
    m = B.fmath(nt, 'MULTIPLY', 0.0, 1.0)                     # (a socket: the bake reads it into a colour)
    height = B.fmath(nt, 'ADD', B.fmath(nt, 'MULTIPLY', glum, 0.8), B.fmath(nt, 'MULTIPLY', B.fmath(nt, 'MULTIPLY', rlum, rockm), 1.4))
    ao = B.ramp(nt, B.occl(nt, 0.45, 16), 0.0, 1.0)
    bump = nt.nodes.new('ShaderNodeBump')
    bump.inputs['Strength'].default_value = 0.8
    bump.inputs['Distance'].default_value = 0.012
    nt.links.new(height, bump.inputs['Height'])
    bsdf = nt.nodes.new('ShaderNodeBsdfPrincipled')
    nt.links.new(col, bsdf.inputs['Base Color'])
    B.put(nt, r, bsdf.inputs['Roughness'])
    B.put(nt, m, bsdf.inputs['Metallic'])
    nt.links.new(bump.outputs['Normal'], bsdf.inputs['Normal'])
    emit = nt.nodes.new('ShaderNodeEmission')
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    nt.links.new(bsdf.outputs[0], out.inputs['Surface'])
    img = nt.nodes.new('ShaderNodeTexImage')
    B.SOCK[mat] = {'basecolor': col, 'roughness': r, 'metallic': m, 'ao': ao, 'emit': emit, 'bsdf': bsdf, 'out': out, 'img': img, 'nt': nt}
    return mat


def surfaces():
    return {'wood': B.surface('wood', 'wood', tint=(1.55, 1.42, 1.22)), 'cast': B.surface('cast', 'cast', rust=1.2, ground=0.25), 'soil': soil('soil', False), 'spoil': soil('spoil', True)}


def plains():
    lab = SRC / 'tex' / 'T_LP_MineSign.png'
    return {'void': B.plain('M_LP_MineVoid', (0.003, 0.003, 0.003), 1.0),
            'label': B.pictured('M_LP_MineSign', lab, 0.8, True) if lab.is_file() else B.plain('M_LP_MineSign', (0.3, 0.1, 0.08), 0.8)}


SEATED = ('Hill', 'Portal', 'Adit', 'Void', 'Rail', 'SignLabel')


def assembled(mats, final=None, lod=0):
    obs = []
    for name, part in P.items():
        if name == 'Boards':
            continue
        geo = part.lods[min(lod, LODS[name] - 1)]
        use = dict(mats)
        if final:
            for k in KINDS:
                use[k] = final.get(part.atlas.name) or mats.get(k)
        obs.append(B.mesh_object(name, [(geo, part.atlas, (0, 0, 0), 0)], use))
    return obs


def ground(z=-0.25):
    me = bpy.data.meshes.new('ground')
    me.from_pydata([(-60, -60, z), (60, -60, z), (60, 60, z), (-60, 60, z)], [], [(0, 1, 2, 3)])
    ob = bpy.data.objects.new('ground', me)
    B.scn.collection.objects.link(ob)
    me.materials.append(B.plain('dirt', (0.36, 0.29, 0.21), 0.95))
    return ob


VIEWS = (('front', (0.4, -60, 2.0), (0.4, 0, 2.0)), ('left', (-60, 2.6, 2.0), (0, 2.6, 2.0)), ('back', (0.4, 60, 2.0), (0.4, 0, 2.0)), ('right', (60, 2.6, 2.0), (0, 2.6, 2.0)))
OBLIQUE = (('hero', (6.8, -9.6, 4.2), (0.2, 0.6, 1.3), 30), ('mouth', (0.9, -2.2, 1.62), (-0.1, 3.4, 0.25), 28), ('high', (-8.5, -6.5, 9.0), (0.0, 2.0, 1.0), 32))


def four_views(tag, clay=None):
    cam = B.camera(13.5)
    B.daylight(48, 200, 3.0)
    for name, eye, at in VIEWS:
        B.look(cam, eye, at)
        B.render(WORK / 'Preview' / ('%s_%s.png' % (tag, name)), (1000, 1000), 24, clay)
    bpy.data.objects.remove(cam)
    cam = B.camera()
    for name, eye, at, lens in OBLIQUE:
        B.look(cam, eye, at, lens)
        B.render(WORK / 'Preview' / ('%s_%s.png' % (tag, name)), (1400, 1000), 32, clay)


if 'clay' in WANT:
    mats = surfaces()
    mats.update(plains())
    for lod in ((0, 2, 3) if 'lods' in WANT else (0,)):
        assembled(mats, None, lod)
        ground()
        four_views('clay' if lod == 0 else 'clay_lod%d' % lod, B.plain('clay', (0.55, 0.55, 0.55), 0.8))
        for o in list(bpy.data.objects):
            bpy.data.objects.remove(o)
    print('S47 LP: clay pictures in', WORK / 'Preview', flush=True)

FINAL = {}
if 'bake' in WANT:
    B.reset()
    mats = surfaces()
    mats.update(plains())
    only = [a for a in WANT if a in ATLAS_OF] or list(ATLAS_OF)
    for a in (HILL_A, TIMBER_A, IRON_A):
        if a.name not in only:
            continue
        rows = [(P[n].lods[0], a, (0, 0, 0), P[n].group) for n in ATLAS_OF[a.name]]
        ob = B.mesh_object('bake_' + a.name, rows, mats, lambda g: (g * 40.0, 0, 0))
        floors = []
        for n in ATLAS_OF[a.name]:
            if n in ('Car', 'Stack', 'Shed'):                     # the ground they lie on, for their occlusion
                me = bpy.data.meshes.new('floor')
                x = P[n].group * 40.0
                me.from_pydata([(x - 12, -12, 0), (x + 12, -12, 0), (x + 12, 12, 0), (x - 12, 12, 0)], [], [(0, 1, 2, 3)])
                fo = bpy.data.objects.new('floor', me)
                B.scn.collection.objects.link(fo)
                floors.append(fo)
        B.bake(ob, a.name, a.size, WORK / 'textures', 'M_LP_' + a.name)
        for o in [ob] + floors:
            bpy.data.objects.remove(o)
    print('S47 LP: baked', only, flush=True)


def finals():
    out = {}
    for a in ATLAS_OF:
        files = {}
        for suffix, space in (('BC', 'sRGB'), ('N', 'Non-Color'), ('ORM', 'Non-Color')):
            p = WORK / 'textures' / ('T_LP_%s_%s.png' % (a, suffix))
            if not p.is_file():
                return None
            files[suffix] = bpy.data.images.load(str(p), check_existing=True)
            files[suffix].colorspace_settings.name = space
        out[a] = B.baked_material('M_LP_' + a, files)
    return out


if 'export' in WANT or 'look' in WANT:
    B.reset()
    FINAL = finals()
    mats = plains()
    for k in KINDS:
        mats[k] = None
    if 'export' in WANT:
        for name, part in P.items():
            use = dict(mats)
            for k in KINDS:
                use[k] = (FINAL or {}).get(part.atlas.name) or bpy.data.materials.get('M_LP_' + part.atlas.name) or bpy.data.materials.new('M_LP_' + part.atlas.name)
            for lod in range(LODS[name]):
                ob = B.mesh_object('SM_LP_Mine_' + name, [(part.lods[lod], part.atlas, part.pivot, 0)], use)
                B.export(ob, WORK / 'Export' / ('SM_LP_Mine_%s%s.fbx' % (name, '' if lod == 0 else '_LOD%d' % lod)))
                bpy.data.objects.remove(ob)
            print('S47 LP: exported', name, ROWS[name]['triangles'], flush=True)
    if 'look' in WANT and FINAL:
        assembled(plains(), FINAL, 0)
        ground()
        four_views('look')

contract = {'facts': FACTS, 'parts': ROWS, 'lods': LODS, 'faces': 'south (-y); the game turns it to face east (Unreal yaw -90): place (x, z) = (-y, -x)',
            'seated_on_the_portal': list(SEATED) + ['Boards'], 'seated_on_own_ground': ['HeapN', 'HeapS', 'Car', 'Stack', 'Shed'],
            'placing_m': {'p0': P0, 'open': [OPEN_W, OPEN_H], 'post_x': POST_X, 'lag_y': LAG_Y, 'roof': ROOF, 'root_lift': ROOT_LIFT, 'apron_per_m': AP, 'apron_drop': AP_DROP,
                          'lip': LIP, 'winze_end': WINZE_END, 'adit_end': ADIT_END, 'winze_floor': WINZE_FLOOR, 'plank_y': PLANK_Y, 'heaps': HEAPS, 'car': CAR, 'car_yaw': CAR_YAW,
                          'stack': STACK, 'shed': SHED, 'hill_top': HT, 'sound_origin_place': [0, -2, 0], 'lights_point_place': [-1, 1.2, 0]},
            'slots': {'MineHill': 'M_LP_MineHill', 'MineTimber': 'M_LP_MineTimber', 'MineIron': 'M_LP_MineIron', 'plain': 'M_LP_MineVoid', 'label': 'M_LP_MineSign'}}
(WORK / 'contract.json').write_text(json.dumps(contract, indent=1, sort_keys=True))
print('DONE', WANT, flush=True)
