"""LAND-PLACES-CAIRN-20261114: the cairn on the rise, an original model after Tom's reference pack
(~/scratch-bm/refs/land-places-20261113/cairn: hero, four views, details; shape and colour only, the stated measures win over the
pictures). Geometry: Tools/landplaces/lpkit.py (plain Python); surfaces, bake and export: lpbake.py (Blender 5.2) and the stone
surfaces below.

  python3 build_cairn.py --dry                          measures and triangles, no Blender
  blender -b --python build_cairn.py -- <work> [clay] [bake] [export] [look]      (through the queue: run.py blender cairn ...)

Writes <work>/Export/SM_LP_Cairn_*.fbx (+ _LOD1.._LOD3), <work>/textures/T_LP_Cairn*_{BC,N,ORM}.png, <work>/Preview/*.png and
<work>/contract.json (triangles, bounds, pivots; Tools/landplaces/import_assets.py and S47LandCairn.cpp use the same numbers).

The model's frame: metres, x east, y north, z up; the cairn's middle on the ground is the origin. Its FRONT (the post's tag, the
side the capstone is lifted toward) faces SOUTH (-y) here; the game turns it to face the SARO array (the finding: "rebuilt it
recently, carefully, facing the array"): Unreal yaw = bearing - 180, bearing 26 from the cairn.
What the game hangs on it (~/scratch-bm/land-places-20261114/cairn/GAMEPLAY.md):
  a dry-stacked cairn of pale limestone and dark basalt, 1.30 m to the capstone's top, 1.12 m across the base, its courses with
  real gaps (the wind whistles in the stacked stones after the printed minute);
  "a post in the top" (the finding, the ledger's sketch): a weathered stake wedged into the top courses behind the capstone, 2.0 m
  at its top, leaning 6 degrees, a rusted tin tag nailed on it whose stamping has rusted past reading (no number: no 47);
  the top stone: a flat slab 0.55 x 0.07 m, a mesh of its own (Cap, pivot at its bottom middle): the code lifts it off and sets it
  down beside the cairn; under it a recess 0.21 m across and 0.23 m deep in the top two courses (Reyes's coffee can, 0.16 x 0.20 m,
  "with its lid taped down": Can, CanLabel and Lid, the lid's tape its own strip; shown only once the page is due);
  eight loose stones of the ring's size (0.20-0.27 m) at its foot (Loose): the ones the night lays out at 2.6 m (cairn_stones),
  hidden while the ring is out; nothing else stands within 2.6 m (the Footing, a low trampled rise of gravel round the base, is
  gone into the land by 1.95 m).
Parts (each a mesh of its own, its origin where the game seats or moves it): Stack, Footing, Loose, Post, Tag (the tag's face: its own
texture) on the cairn's seat; Cap (its bottom middle), Can and CanLabel (the can's base), Lid (the lid's underside).
"""
import json, math, os, random, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import lpkit as K
from lpkit import N, add, sub, mul, unit, cross, basis, place, rot_about, TAU

DRY = '--dry' in sys.argv
argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
WORK = Path(argv[0] if argv else os.path.expanduser('~/scratch-bm/land-places-20261114/cairn/work')).resolve()
WANT = argv[1:] or ['clay']
SRC = Path(os.path.expanduser(os.environ.get('S47_LP_SRC', '~/scratch-bm/land-places-20261114/cairn'))).resolve()
UP = (0, 0, 1)

# ---------------------------------------------------------------- measures (metres, the model's frame)
Z0, TOP = -0.15, 1.23                       # the base course's foot (in the ground) and the top course's top (the cap rests on it)
COURSES = (.27, .24, .21, .19, .17, .15, .15)
R_BASE, R_TOP = 0.56, 0.28                  # the cairn's outer face at the foot and at the top
CAP_AT, CAP_HALF, CAP_T = (0.0, -0.05, TOP), (0.278, 0.266), 0.07
RECESS, RECESS_R, FLOOR = (0.0, -0.05), 0.12, 1.00    # the recess under the cap: its axis, the stones kept this far off it, its floor
CAN_R, CAN_H = 0.08, 0.20
POST_FOOT, POST_TOP, POST_W, POST_LEAN = (0.0, 0.29, 0.80), 2.00, 0.085, 6.0
TAG_Z, TAG_W, TAG_H = 1.62, 0.10, 0.07
LOOSE_R = (0.70, 0.84)                      # the loose stones' middles from the axis
ASIDE_AT, ASIDE_YAW, ASIDE_TILT = (0.80, -0.40, 0.035), 35.0, 14.0   # where the code sets the lifted cap down (Blender: about z, then x)
FOOT_R = 1.95
RING_R = 2.6
TAG = (4.0, -3.0)                           # Reyes's tag: place (4, 3) east, south  (before the turn: shown only for the clear test)
F10 = (0.0, -5.0)
WALK_HALF, TRUCK_R = 0.30, 0.45
GROWTH_ROOM = 0.0                           # (no "two stones higher" variant yet)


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


def R(z):
    """The cairn's outer face at height z: a slight beehive batter."""
    t = min(1.0, max(0.0, z / TOP))
    return R_TOP + (R_BASE - R_TOP) * (1 - t) ** 0.85


# ---------------------------------------------------------------- a stone
NF = 12        # the finest lattice: every level's points (n = 1, 2, 3, 4, 6) are among its points, so a coarse level stays inside


def rock(key, c, ax, half, n, rho, amp, seed, mat, tone=0.0, zflat=0.4, topk=0.3, dens=1.0, sharp=55.0, taper=(0.0, 0.0)):
    """A dressed field stone: a box rounded toward a ball (rho), its beds flatter than its faces (zflat), its faces worked by noise
    (amp metres along the outward way; on the beds topk of it). c: middle; ax: its own x, y, z; half: half its length, depth, height.
    n: the grid on each face (12 must divide by it). Charts: key/f<axis><sign>."""
    X, Y, Z = ax
    step = NF // n
    idx, verts = {}, []

    def vid(ijk):
        v = idx.get(ijk)
        if v is not None:
            return v
        p = [ijk[k] * 2.0 / NF - 1 for k in range(3)]
        x, y, z = p
        sx = x * math.sqrt(max(0.0, 1 - y * y / 2 - z * z / 2 + y * y * z * z / 3))
        sy = y * math.sqrt(max(0.0, 1 - z * z / 2 - x * x / 2 + z * z * x * x / 3))
        sz = z * math.sqrt(max(0.0, 1 - x * x / 2 - y * y / 2 + x * x * y * y / 3))
        q = (x * (1 - rho) + sx * rho, y * (1 - rho) + sy * rho, z * (1 - rho * zflat) + sz * rho * zflat)
        l = (q[0] * half[0] * (1 + taper[0] * q[2]), q[1] * half[1] * (1 + taper[1] * q[0]), q[2] * half[2])   # (a wedge: narrower at one bed, thinner at one end)
        d = unit((q[0] / half[0], q[1] / half[1], q[2] / half[2]))       # (the way out of an ellipsoid through it)
        k = 1 - (1 - topk) * abs(z) ** 4
        f = amp * k * (0.75 * fbm(x * 1.1 + y * 0.7 + seed * 0.37, y * 1.1 - z * 0.9 + seed * 0.11, seed) + 0.35 * fbm(x * 3.3 + z, y * 3.1 - x, seed + 9))
        l = add(l, mul(d, f))
        w = (c[0] + X[0] * l[0] + Y[0] * l[1] + Z[0] * l[2], c[1] + X[1] * l[0] + Y[1] * l[1] + Z[1] * l[2], c[2] + X[2] * l[0] + Y[2] * l[1] + Z[2] * l[2])
        idx[ijk] = len(verts)
        verts.append(w)
        return idx[ijk]
    faces, uvs = [], []
    for k in range(3):
        u, v = (k + 1) % 3, (k + 2) % 3
        for s in (1, -1):
            ch = K.ATL.chart('%s/f%d%s' % (key, k, '+' if s > 0 else '-'), 2 * half[u], 2 * half[v], dens)
            for i in range(n):
                for j in range(n):
                    corner = []
                    for di, dj in ((0, 0), (1, 0), (1, 1), (0, 1)):
                        ijk = [0, 0, 0]
                        ijk[k] = NF if s > 0 else 0
                        ijk[u], ijk[v] = (i + di) * step, (j + dj) * step
                        corner.append((vid(tuple(ijk)), (ch, (i + di) / n, (j + dj) / n)))
                    if s < 0:
                        corner.reverse()
                    faces.append(tuple(a for a, _ in corner))
                    uvs.append(tuple(b for _, b in corner))
    K.emit(verts, faces, uvs, mat, sharp, tone)


def frame_of(theta, yaw=0.0, pitch=0.0, roll=0.0):
    """x along the course (tangent), y out from the axis, z up, turned a little."""
    t, r, z = (math.sin(theta), -math.cos(theta), 0.0), (math.cos(theta), math.sin(theta), 0.0), (0.0, 0.0, 1.0)   # (right-handed: t x r = up, faces outward)
    for axis, ang in ((z, yaw), (t, pitch), (r, roll)):
        a = math.radians(ang)
        if a:
            t, r, z = rot_about(t, axis, a), rot_about(r, axis, a), rot_about(z, axis, a)
    return t, r, z


# ---------------------------------------------------------------- the layout (once: every level builds the same stones)
def layout():
    rnd = random.Random(1986)
    stones, chinks = [], []
    z = Z0
    nc = len(COURSES)
    for c, h in enumerate(COURSES):
        zc = z + h / 2
        Rc = R(zc)
        per = TAU * Rc
        target = 0.46 + (0.30 - 0.46) * c / (nc - 1)
        L = []
        while sum(L) < per - target * 0.5:
            L.append(target * rnd.uniform(0.72, 1.28))
        L = [l * per / sum(L) for l in L]
        th0 = rnd.random() * TAU
        acc = 0.0
        top = c == nc - 1
        for i, l in enumerate(L):
            gap = rnd.uniform(0.014, 0.036)
            th = th0 + (acc + l / 2) / Rc
            acc += l
            out = Rc + (0.0 if top else rnd.uniform(-0.03, 0.035))
            d = rnd.uniform(0.18, 0.30)
            if z + h > FLOOR - 0.02:                   # the top courses stand round the recess: kept off its axis
                while d > 0.06:
                    ri = out - d
                    if math.hypot(ri * math.cos(th) - RECESS[0], ri * math.sin(th) - RECESS[1]) >= RECESS_R + 0.012:
                        break
                    d -= 0.005
            d = min(d, out - 0.04)
            hg = h * (rnd.uniform(0.95, 0.99) if top else rnd.uniform(0.70, 1.12))   # (some stand into the course over them: the courses do not read as rows)
            basalt = rnd.random() < 0.38
            zz = (TOP - hg / 2) if top else (z + h - hg / 2 - rnd.uniform(0.0, abs(h - hg) * 0.4) + rnd.uniform(-0.015, 0.015))   # (hung from its bed's top: the joint under it shows dark)
            a = max(0.05, (l - gap) / 2)
            stones.append({'key': 's%d_%d' % (c, i), 'c': (math.cos(th) * (out - d / 2), math.sin(th) * (out - d / 2), zz), 'th': th,
                           'half': (a, d / 2, hg / 2), 'rho': rnd.uniform(0.30, 0.55) if basalt else rnd.uniform(0.42, 0.75),
                           'amp': (0.26 if basalt else 0.32) * min(a, d / 2, hg / 2) * 2, 'taper': (rnd.uniform(-0.28, 0.12), rnd.uniform(-0.3, 0.3)), 'seed': rnd.randrange(1, 9000),
                           'mat': 'basalt' if basalt else 'lime', 'tone': rnd.random(),
                           'rot': (rnd.uniform(-5, 5), rnd.uniform(-1, 1) if top else rnd.uniform(-6, 6), rnd.uniform(-1, 1) if top else rnd.uniform(-5, 5)),
                           'course': c})
            # a small stone driven into some of the joints (the chinking), never in the top two courses
            if c < nc - 2 and rnd.random() < 0.38:
                tg = th0 + acc / Rc
                s = rnd.uniform(0.035, 0.055)
                chinks.append({'key': 'k%d_%d' % (c, i), 'c': (math.cos(tg) * (Rc - 0.035), math.sin(tg) * (Rc - 0.035), z + h * rnd.uniform(0.3, 0.7)), 'th': tg,
                               'half': (s * 0.7, 0.05, s * rnd.uniform(0.5, 0.8)), 'rho': 0.5, 'amp': s * 0.25, 'seed': rnd.randrange(1, 9000),
                               'mat': 'basalt' if rnd.random() < 0.5 else 'lime', 'tone': rnd.random(), 'rot': (rnd.uniform(-20, 20), rnd.uniform(-15, 15), 0)})
        z += h
    loose = []
    k = 0
    aside = math.atan2(ASIDE_AT[1], ASIDE_AT[0])
    th = 0.35
    while k < 8:
        th += rnd.uniform(0.62, 0.86)
        if abs(math.atan2(math.sin(th - aside), math.cos(th - aside))) < 0.52:
            continue                                   # room where the cap is set down
        sz = 0.20 + 0.07 * rnd.random()
        r = rnd.uniform(*LOOSE_R)
        loose.append({'key': 'l%d' % k, 'c': (math.cos(th) * r, math.sin(th) * r, sz * 0.24), 'th': th, 'half': (sz * 0.5, sz * 0.42, sz * 0.33),
                      'rho': 0.55, 'amp': sz * 0.06, 'seed': 700 + k, 'mat': 'basalt' if k % 3 == 1 else 'lime', 'tone': rnd.random(),
                      'rot': (rnd.uniform(-40, 40), rnd.uniform(-8, 8), rnd.uniform(-10, 10))})
        k += 1
    pebbles = []
    for i in range(24):
        th = rnd.random() * TAU
        r = rnd.uniform(0.66, 1.75)
        s = rnd.uniform(0.018, 0.05)
        pebbles.append({'key': 'p%d' % i, 'c': (math.cos(th) * r, math.sin(th) * r, footing_z(r, th) + s * 0.1), 'th': th, 'half': (s, s * 0.8, s * 0.55),
                        'rho': 0.6, 'amp': s * 0.12, 'seed': 900 + i, 'mat': 'basalt' if rnd.random() < 0.4 else 'lime', 'tone': rnd.random(),
                        'rot': (rnd.uniform(0, 360), rnd.uniform(-10, 10), 0)})
    return stones, chinks, loose, pebbles


FOOT_PROF = [(FOOT_R, -0.14), (1.62, -0.012), (1.25, 0.03), (0.85, 0.055), (0.5, 0.07), (0.0, 0.07)]


def footing_z(r, th):
    """The trampled gravel round the base: its height at (r, th) (the revolve's profile and its noise)."""
    z = FOOT_PROF[0][1]
    for a, b in zip(FOOT_PROF, FOOT_PROF[1:]):
        if b[0] <= r <= a[0]:
            z = a[1] + (b[1] - a[1]) * (r - a[0]) / (b[0] - a[0])
            break
    if r < FOOT_PROF[-1][0]:
        z = FOOT_PROF[-1][1]
    x, y = r * math.cos(th), r * math.sin(th)
    return z + 0.018 * fbm(x * 1.6, y * 1.6, 5) * smooth(0.4, 0.9, r) * (1 - smooth(1.5, FOOT_R, r))


STONES, CHINKS, LOOSE, PEBBLES = layout()


def stone(st, n):
    rock(st['key'], st['c'], frame_of(st['th'], *st['rot']), st['half'], n, st['rho'], st['amp'], st['seed'], st['mat'], tone=st['tone'], taper=st.get('taper', (0.0, 0.0)))


def big(st):
    return max(st['half']) * 2 > 0.24


# ---------------------------------------------------------------- atlases and parts
STONE_A, PROPS_A = K.Atlas('CairnStone', 4096), K.Atlas('CairnProps', 2048)


class Direct(K.Atlas):
    """Charts given their own place in the picture (the labels)."""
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


CANLABEL_RECT, TAG_RECT = (0.0, 0.70, 1.0, 1.0), (0.0, 0.45, 0.25, 0.62)
LABEL_A = Direct('label', {'canlabel': CANLABEL_RECT, 'tag/f': TAG_RECT})
CAN_AT = (RECESS[0], RECESS[1], FLOOR)
LID_AT = (RECESS[0], RECESS[1], FLOOR + 0.196)

P = {}
for _name, _atlas, _pivot, _group in (
        ('Stack', STONE_A, (0, 0, 0), 0), ('Footing', STONE_A, (0, 0, 0), 0), ('Cap', STONE_A, CAP_AT, 1), ('Loose', STONE_A, (0, 0, 0), 2),
        ('Post', PROPS_A, (0, 0, 0), 3), ('Can', PROPS_A, CAN_AT, 4), ('Lid', PROPS_A, LID_AT, 5),
        ('Tag', LABEL_A, (0, 0, 0), 6), ('CanLabel', LABEL_A, CAN_AT, 7)):
    P[_name] = K.Part(_name, _atlas, _pivot, _group)
LODS = {'Stack': 4, 'Footing': 3, 'Cap': 3, 'Loose': 3, 'Post': 3, 'Can': 2, 'Lid': 2, 'Tag': 1, 'CanLabel': 1}


# ---------------------------------------------------------------- the parts
def core_prof():
    pts = [(0.0, Z0 + 0.03)]
    for z in (Z0 + 0.03, 0.2, 0.5, 0.8, FLOOR):
        pts.append((R(z) - 0.125, z))
    pts.append((0.0, FLOOR))
    return pts


def build_stack():
    K.target(P['Stack'])
    if K.LOD == 3:
        # far off: one rough cone on a stone's own texels (well inside LOD0's frame)
        prof = [(0.0, Z0 + 0.05), (R_BASE - 0.05, Z0 + 0.05), (R(0.3) - 0.04, 0.3), (R(0.9) - 0.04, 0.9), (R_TOP - 0.03, TOP - 0.02), (0.0, TOP - 0.02)]
        K.revolve(STONES[len(STONES) // 3]['key'] + '/f1+', prof, lambda p: p, 8, 'lime', sharp=60.0)
        return
    # the hearting the stones are laid round: what a gap shows (dark, far in) and the recess's floor
    K.revolve('core', core_prof(), lambda p: p, N(16, 10, 8), 'basalt', sharp=60.0, tone=1.0)
    for st in STONES:
        stone(st, N(4, 2, 1) if big(st) else N(2, 1, 1))
    if K.LOD == 0:
        for st in CHINKS:
            stone(st, 2)


def build_footing():
    K.target(P['Footing'])
    M = lambda p: (p[0], p[1], footing_z(math.hypot(p[0], p[1]), math.atan2(p[1], p[0])) if math.hypot(p[0], p[1]) > 1e-6 else p[2])
    K.revolve('footing', FOOT_PROF, M, N(40, 20, 10), 'soil', charts=2, sharp=70.0, dens=0.35)
    if K.LOD == 0:
        for st in PEBBLES:
            stone(st, 2)


def build_cap():
    K.target(P['Cap'])
    c = (CAP_AT[0], CAP_AT[1], CAP_AT[2] + CAP_T / 2)
    rock('cap', c, frame_of(math.pi / 2, 8.0), (CAP_HALF[0], CAP_HALF[1], CAP_T / 2), N(6, 3, 1), 0.92, 0.014, 4242, 'lime', tone=0.35, zflat=0.25, topk=0.25, dens=1.3)


def build_loose():
    K.target(P['Loose'])
    for st in LOOSE:
        stone(st, N(4, 2, 1))


def post_at(z):
    """The post's axis at height z (it leans east)."""
    k = math.tan(math.radians(POST_LEAN))
    return (POST_FOOT[0] + (z - POST_FOOT[2]) * k, POST_FOOT[1], z)


def build_post():
    K.target(P['Post'])
    a, b = POST_FOOT, post_at(POST_TOP)
    K.bar('post', a, b, K.sec_rect(POST_W, POST_W, 0.009), 'wood', ref=(0, -1, 0), cham=0.012, dens=1.4, tone=0.6)
    if K.LOD < 2:
        # the checks of forty summers down its faces: two shallow splits, a strip of bark-grey slab on the back
        for dx, key in ((-0.012, 'split0'), (0.016, 'split1')):
            p0, p1 = post_at(1.05), post_at(1.92)
            K.bar(key, (p0[0] + dx, p0[1] - POST_W / 2 - 0.001, p0[2]), (p1[0] + dx, p1[1] - POST_W / 2 - 0.001, p1[2]), K.sec_rect(0.004, 0.003), 'wood', ref=(0, -1, 0), dens=1.4, tone=1.0, cap0=False, cap1=False)
    if K.LOD == 0:
        t = post_at(TAG_Z)
        for sx in (-1, 1):
            for sz in (-1, 1):
                K.bolt('nail', (t[0] + sx * (TAG_W / 2 - 0.012), t[1] - POST_W / 2 - 0.0035, t[2] + sz * (TAG_H / 2 - 0.011)), (0, -1, 0), 0.005, 0.004, 'cast', segs=5, tone=1.0)


def build_tag():
    K.target(P['Tag'])
    t = post_at(TAG_Z)
    y = t[1] - POST_W / 2 - 0.0012
    K.sheet('tag', lambda u, w: (t[0] - TAG_W / 2 + TAG_W * u, y, t[2] - TAG_H / 2 + TAG_H * w), 1, 1, 0.0, 'label', (TAG_W, TAG_H), back=False)


CAN_PROF = [(0.0, 0.0), (0.072, 0.0), (0.078, 0.003), (0.080, 0.009), (0.080, 0.058), (0.0812, 0.061), (0.080, 0.064), (0.080, 0.136), (0.0812, 0.139),
            (0.080, 0.142), (0.080, 0.191), (0.0826, 0.195), (0.0826, 0.200), (0.0775, 0.200), (0.0770, 0.193), (0.0, 0.193)]


def build_can():
    K.target(P['Can'])
    K.revolve('can', [(r, z + CAN_AT[2]) for r, z in CAN_PROF], lambda p: (p[0] + CAN_AT[0], p[1] + CAN_AT[1], p[2]), N(28, 14), 'cast', charts=2, sharp=40.0, tone=0.8, dens=1.2)


def build_label():
    K.target(P['CanLabel'])
    K.revolve('canlabel', [(0.0821, CAN_AT[2] + 0.014), (0.0821, CAN_AT[2] + 0.186)], lambda p: (p[0] + CAN_AT[0], p[1] + CAN_AT[1], p[2]), 28, 'label', sharp=10.0, a0=math.pi / 2, a1=math.pi / 2 + TAU)


def build_lid():
    K.target(P['Lid'])
    z0 = LID_AT[2]
    prof = [(0.0, z0), (0.0845, z0), (0.0845, z0 + 0.011), (0.075, z0 + 0.013), (0.0, z0 + 0.014)]
    K.revolve('lid', prof, lambda p: (p[0] + LID_AT[0], p[1] + LID_AT[1], p[2]), N(28, 14), 'cast', sharp=40.0, tone=0.5, dens=1.2)
    # the tape: a strip of cloth tape over the lid and down two sides of the can, its ends lifting
    cx, cy = LID_AT[0], LID_AT[1]
    r, top, low = 0.0855, z0 + 0.0146, z0 - 0.055
    path = [(-r - 0.002, low), (-r, z0 + 0.008), (-r + 0.008, top), (r - 0.008, top), (r, z0 + 0.008), (r + 0.004, low + 0.004)]
    seg = [math.hypot(b[0] - a[0], b[1] - a[1]) for a, b in zip(path, path[1:])]
    tot = sum(seg)

    def along(u):
        s = u * tot
        for (a, b), l in zip(zip(path, path[1:]), seg):
            if s <= l or l == seg[-1] and s <= l + 1e-9:
                t = s / l if l else 0.0
                return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)
            s -= l
        return path[-1]
    tw = 0.036
    K.sheet('tape', lambda u, w: (cx + along(u)[0], cy - tw / 2 + tw * w, along(u)[1]), N(10, 5), 1, 0.0008, 'tape', (tot, tw), sharp=60.0, dens=1.6)


BUILDERS = {'Stack': build_stack, 'Footing': build_footing, 'Cap': build_cap, 'Loose': build_loose, 'Post': build_post, 'Tag': build_tag,
            'Can': build_can, 'CanLabel': build_label, 'Lid': build_lid}


def build_all():
    for lod in range(4):
        K.LOD = lod
        for name, fn in BUILDERS.items():
            if lod < LODS[name]:
                fn()
        if lod == 0:
            for a in (STONE_A, PROPS_A):
                a.pack()
    K.LOD = 0


# ---------------------------------------------------------------- what the code needs (S47LandCairn.cpp holds the same numbers)
def report():
    rows = K.measure(P.values(), (0, 1, 2, 3))
    total = [sum(r['triangles'][min(l, len(r['triangles']) - 1)] for n, r in rows.items()) for l in range(4)]
    V = P['Stack'].lods[0].V
    base = [v for v in V if v[2] < 0.25]
    top_ring = [v for v in V if FLOOR + 0.005 < v[2] < TOP - 0.005]
    recess_clear = min(math.hypot(v[0] - RECESS[0], v[1] - RECESS[1]) for v in top_ring)
    cap = P['Cap'].bounds()
    post = P['Post'].bounds()
    loose_r = [math.hypot(*st['c'][:2]) for st in LOOSE]
    ring_clear = RING_R - max(max(math.hypot(v[0], v[1]) for v in P['Footing'].lods[0].V if v[2] > -0.02), max(r + st['half'][0] for r, st in zip(loose_r, LOOSE)))
    stack_r = max(math.hypot(v[0], v[1]) for v in V)
    stack_r_mid = min(max(math.hypot(v[0], v[1]) for v in V if abs(v[2] - z) < 0.05) for z in (0.1, 0.5, 0.9))
    facts = {'cap_top_m': round(cap[1][2], 3), 'cap_size_m': [round(cap[1][0] - cap[0][0], 3), round(cap[1][1] - cap[0][1], 3), round(cap[1][2] - cap[0][2], 3)],
             'base_across_m': round(max(v[0] for v in base) - min(v[0] for v in base), 3), 'stack_widest_r_m': round(stack_r, 3), 'stack_least_outer_r_mid_m': round(stack_r_mid, 3),
             'post_top_m': round(post[1][2], 3), 'recess_clear_r_m': round(recess_clear, 3), 'recess_depth_m': round(TOP - FLOOR, 3), 'can_m': [CAN_R * 2, CAN_H],
             'can_fits': recess_clear > CAN_R + 0.01 and TOP - FLOOR >= CAN_H + 0.015,
             'courses': len(COURSES), 'stones': len(STONES), 'chinks': len(CHINKS), 'stones_basalt': sum(1 for s in STONES if s['mat'] == 'basalt'),
             'loose_sizes_m': [round(2 * s['half'][0], 3) for s in LOOSE], 'loose_r_m': [round(r, 2) for r in loose_r], 'ring_clear_m': round(ring_clear, 2),
             'walk_box_half_m': WALK_HALF, 'truck_r_m': TRUCK_R, 'walk_inside_stack': WALK_HALF * math.sqrt(2) <= stack_r_mid + 0.01, 'truck_inside_stack': TRUCK_R <= stack_r_mid + 0.04,
             'triangles_per_lod_shown': total,
             'atlas': {a.name: {'size': a.size, 'texels_per_m': round(a.scale, 1), 'fill': round(a.fill(), 3), 'charts': len(a.charts), 'missed': len(a.missed)} for a in (STONE_A, PROPS_A)}}
    # every coarser level inside LOD0's frame (the import's check: <= 3 cm outside, <= 60 cm left out)
    frame = {}
    for p in P.values():
        b0 = p.bounds(0)
        for l in range(1, LODS[p.name]):
            b = p.bounds(l)
            out = max(max(b0[0][k] - b[0][k], b[1][k] - b0[1][k]) for k in range(3))
            gone = max(max(b[0][k] - b0[0][k], b0[1][k] - b[1][k]) for k in range(3))
            frame['%s LOD%d' % (p.name, l)] = [round(out * 100, 2), round(gone * 100, 1)]
    facts['lod_frame_out_gone_cm'] = frame
    facts['lod_frame_ok'] = all(o <= 3.0 and g <= 60.0 for o, g in frame.values())
    return rows, facts


build_all()
ROWS, FACTS = report()
if DRY:
    for n, r in ROWS.items():
        print('%-9s tris %-26s min %s max %s' % (n, r['triangles'], r['min_m'], r['max_m']))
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
              'gravel': TEXR / 'substation' / 'gravel.png', 'rock': PH / 'rough_concrete_diff_2k.jpg', 'rock2': PH / 'dirty_concrete_diff_2k.jpg'})
ATLAS_OF = {'CairnStone': ['Stack', 'Footing', 'Cap', 'Loose'], 'CairnProps': ['Post', 'Can', 'Lid']}
KINDS = ('lime', 'basalt', 'soil', 'wood', 'cast', 'tape')
B.reset()


def finish(nt, mat, col, r, m, height, bump_d, strength=0.7):
    ao = B.ramp(nt, B.occl(nt, 0.35, 16), 0.0, 1.0)
    bump = nt.nodes.new('ShaderNodeBump')
    bump.inputs['Strength'].default_value = strength
    bump.inputs['Distance'].default_value = bump_d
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


def stone_surface(name, basalt):
    """Pale limestone, sugary and pitted, with orange and grey lichen on what faces up; or dark vesicular basalt with its pits and a
    rust-brown weathering rind. Dust settles on the beds and low down; the joints are dark."""
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    nt.nodes.clear()
    co = B.attr(nt, 'rest', 'Vector')
    tone = B.attr(nt, 'tone')
    geo = nt.nodes.new('ShaderNodeNewGeometry')
    nz = nt.nodes.new('ShaderNodeSeparateXYZ')
    nt.links.new(geo.outputs['Normal'], nz.inputs[0])
    pz = nt.nodes.new('ShaderNodeSeparateXYZ')
    nt.links.new(co, pz.inputs[0])
    rk = B.image(nt, co, B.TEX['rock'], 0.55)
    rk2 = B.image(nt, co, B.TEX['rock2'], 0.8)
    lum, lum2 = B.bw(nt, rk), B.bw(nt, rk2)
    crev = B.ramp(nt, B.occl(nt, 0.045), 0.93, 0.35)
    fine = B.noise(nt, co, 70.0, 3.0, 0.6)
    pits = B.ramp(nt, B.noise(nt, co, 38.0, 2.0, 0.5), 0.60 if basalt else 0.66, 0.70 if basalt else 0.74)
    patch = B.noise(nt, co, 5.0, 4.0, 0.6)
    upward = B.ramp(nt, nz.outputs[2], 0.1, 0.8)
    if basalt:
        base = B.mixc(nt, 1.0, B.mixc(nt, 0.7, rk, lum), (0.30, 0.285, 0.27), 'MULTIPLY')
        rind = B.fmath(nt, 'MULTIPLY', B.ramp(nt, patch, 0.5, 0.75), 0.55)
        base = B.mixc(nt, rind, base, B.mixc(nt, 1.0, rk2, (0.42, 0.30, 0.21), 'MULTIPLY'))
        col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', pits, 0.85), base, (0.035, 0.032, 0.03))
        lichen = B.fmath(nt, 'MULTIPLY', B.ramp(nt, B.noise(nt, co, 11.0, 3.0, 0.7), 0.66, 0.72), upward)
        col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', lichen, 0.6), col, (0.55, 0.36, 0.14))
        r = B.fmath(nt, 'SUBTRACT', 0.88, B.fmath(nt, 'MULTIPLY', lum, 0.1))
        height = B.fmath(nt, 'SUBTRACT', B.fmath(nt, 'ADD', B.fmath(nt, 'MULTIPLY', lum, 0.7), B.fmath(nt, 'MULTIPLY', fine, 0.4)), B.fmath(nt, 'MULTIPLY', pits, 1.3))
    else:
        base = B.mixc(nt, 1.0, B.mixc(nt, 0.35, rk, lum), (1.0, 0.84, 0.62), 'MULTIPLY')
        base = B.mixc(nt, B.fmath(nt, 'MULTIPLY', B.ramp(nt, lum2, 0.6, 0.25), 0.35), base, (0.62, 0.55, 0.45))
        col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', pits, 0.45), base, (0.42, 0.37, 0.30))
        lichen = B.fmath(nt, 'MULTIPLY', B.ramp(nt, B.noise(nt, co, 7.5, 4.0, 0.7), 0.55, 0.63), B.fmath(nt, 'ADD', B.fmath(nt, 'MULTIPLY', upward, 0.8), 0.25), True)
        col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', lichen, 0.85), col, B.mixc(nt, B.ramp(nt, fine, 0.4, 0.6), (0.80, 0.50, 0.17), (0.66, 0.40, 0.12)))
        grey = B.fmath(nt, 'MULTIPLY', B.ramp(nt, B.noise(nt, co, 16.0, 3.0, 0.6), 0.68, 0.73), 0.5)
        col = B.mixc(nt, grey, col, (0.30, 0.31, 0.29))
        r = B.fmath(nt, 'SUBTRACT', 0.93, B.fmath(nt, 'MULTIPLY', lum, 0.08))
        height = B.fmath(nt, 'SUBTRACT', B.fmath(nt, 'ADD', B.fmath(nt, 'MULTIPLY', lum, 1.1), B.fmath(nt, 'MULTIPLY', fine, 0.5)), B.fmath(nt, 'MULTIPLY', pits, 0.6))
    col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', crev, 0.8), col, (0.06, 0.05, 0.045))
    dust = B.fmath(nt, 'MAXIMUM', B.fmath(nt, 'MULTIPLY', B.ramp(nt, nz.outputs[2], 0.6, 0.95), 0.45), B.ramp(nt, pz.outputs[2], 0.18, 0.0))
    dust = B.fmath(nt, 'MULTIPLY', dust, B.fmath(nt, 'ADD', B.fmath(nt, 'MULTIPLY', patch, 0.6), 0.4), True)
    col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', dust, 0.55), col, (0.50, 0.41, 0.31))
    tv = B.fmath(nt, 'ADD', B.fmath(nt, 'MULTIPLY', B.noise(nt, co, 1.4, 3.0, 0.5), 0.16), B.fmath(nt, 'SUBTRACT', 0.97, B.fmath(nt, 'MULTIPLY', tone, 0.16)))
    col = B.mixc(nt, 1.0, col, tv, 'MULTIPLY')
    return finish(nt, mat, col, r, B.fmath(nt, 'MULTIPLY', 0.0, 1.0), height, 0.0035)


def soil_surface(name):
    """The trampled gravel and dirt round the base (the substation gravel picture, tinted to the land)."""
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    nt.nodes.clear()
    co = B.attr(nt, 'rest', 'Vector')
    g = B.image(nt, co, B.TEX['gravel'], 1.2)
    glum = B.bw(nt, g)
    col = B.mixc(nt, 1.0, B.mixc(nt, 0.4, g, glum), (0.70, 0.56, 0.40), 'MULTIPLY')
    col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', B.ramp(nt, B.noise(nt, co, 1.8, 4.0, 0.6), 0.45, 0.65), 0.4), col, (0.44, 0.35, 0.26))
    col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', B.ramp(nt, B.occl(nt, 0.12), 0.95, 0.4), 0.6), col, (0.15, 0.12, 0.09))
    r = B.fmath(nt, 'SUBTRACT', 0.97, B.fmath(nt, 'MULTIPLY', glum, 0.08))
    return finish(nt, mat, col, r, B.fmath(nt, 'MULTIPLY', 0.0, 1.0), B.fmath(nt, 'MULTIPLY', glum, 1.0), 0.006, 0.8)


def tape_surface(name):
    """Old cloth tape: off-white gone the colour of the dirt, darker at its edges and where it was handled."""
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    nt.nodes.clear()
    co = B.attr(nt, 'rest', 'Vector')
    weave = B.noise(nt, co, 260.0, 2.0, 0.5)
    stain = B.ramp(nt, B.noise(nt, co, 30.0, 4.0, 0.6), 0.45, 0.7)
    col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', stain, 0.6), (0.74, 0.69, 0.58), (0.46, 0.38, 0.28))
    col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', B.ramp(nt, B.occl(nt, 0.01), 0.95, 0.5), 0.5), col, (0.25, 0.2, 0.15))
    return finish(nt, mat, col, B.fmath(nt, 'MULTIPLY', 0.95, 1.0), B.fmath(nt, 'MULTIPLY', 0.0, 1.0), weave, 0.0004, 0.5)


def surfaces():
    return {'lime': stone_surface('lime', False), 'basalt': stone_surface('basalt', True), 'soil': soil_surface('soil'),
            'wood': B.surface('wood', 'wood', tint=(1.55, 1.42, 1.25), dust=0.6), 'cast': B.surface('cast', 'cast', rust=1.4), 'tape': tape_surface('tape')}


def plains():
    lab = SRC / 'tex' / 'T_LP_CairnLabel.png'
    return {'label': B.pictured('M_LP_CairnLabel', lab, 0.85, True) if lab.is_file() else B.plain('M_LP_CairnLabel', (0.45, 0.28, 0.18), 0.85)}


def cap_aside(v):
    """The cap lifted off and set down beside the cairn (S47LandCairn's AsideAt / AsideYaw / AsideTilt, the same turn)."""
    p = sub(v, CAP_AT)
    p = rot_about(p, (1, 0, 0), math.radians(ASIDE_TILT))
    p = rot_about(p, (0, 0, 1), math.radians(ASIDE_YAW))
    return add(p, ASIDE_AT)


class Moved:
    def __init__(self, geo, fn):
        self.V = [fn(v) for v in geo.V]
        self.T, self.UV, self.M, self.A, self.sharp = geo.T, geo.UV, geo.M, geo.A, geo.sharp


def assembled(mats, final=None, lod=0, opened=False):
    obs = []
    for name, part in P.items():
        if name in ('Can', 'Lid', 'CanLabel') and not opened:
            continue
        geo = part.lods[min(lod, LODS[name] - 1)]
        if name == 'Cap' and opened:
            geo = Moved(geo, cap_aside)
        use = dict(mats)
        if final:
            for k in KINDS:
                use[k] = final.get(part.atlas.name) or mats.get(k)
        obs.append(B.mesh_object(name, [(geo, part.atlas, (0, 0, 0), 0)], use))
    return obs


def ground(z=-0.02):
    me = bpy.data.meshes.new('ground')
    me.from_pydata([(-60, -60, z), (60, -60, z), (60, 60, z), (-60, 60, z)], [], [(0, 1, 2, 3)])
    ob = bpy.data.objects.new('ground', me)
    B.scn.collection.objects.link(ob)
    me.materials.append(B.plain('dirt', (0.36, 0.29, 0.21), 0.95))
    return ob


VIEWS = (('front', (0.0, -60, 0.95), (0.0, 0, 0.95)), ('left', (-60, 0.0, 0.95), (0, 0.0, 0.95)), ('back', (0.0, 60, 0.95), (0.0, 0, 0.95)), ('right', (60, 0.0, 0.95), (0, 0.0, 0.95)))
OBLIQUE = (('hero', (2.7, -3.6, 1.75), (0.0, 0.0, 0.78), 40), ('high', (-2.6, -2.2, 3.4), (0.0, 0.0, 0.55), 34))


def four_views(tag, clay=None):
    cam = B.camera(2.7)
    B.daylight(48, 200, 3.0)
    for name, eye, at in VIEWS:
        B.look(cam, eye, at)
        B.render(WORK / 'Preview' / ('%s_%s.png' % (tag, name)), (1000, 1000), 24, clay)
    bpy.data.objects.remove(cam)
    cam = B.camera()
    for name, eye, at, lens in OBLIQUE:
        B.look(cam, eye, at, lens)
        B.render(WORK / 'Preview' / ('%s_%s.png' % (tag, name)), (1400, 1000), 32, clay)


def open_view(mats, final, tag, clay=None):
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    assembled(mats, final, 0, True)
    ground()
    B.daylight(48, 200, 3.0)
    cam = B.camera()
    B.look(cam, (0.55, -1.25, 2.05), (0.0, -0.05, 1.1), 35)
    B.render(WORK / 'Preview' / ('%s_open.png' % tag), (1400, 1000), 32, clay)


if 'clay' in WANT:
    mats = surfaces()
    mats.update(plains())
    for lod in ((0, 1, 2, 3) if 'lods' in WANT else (0,)):
        assembled(mats, None, lod)
        ground()
        four_views('clay' if lod == 0 else 'clay_lod%d' % lod, B.plain('clay', (0.55, 0.55, 0.55), 0.8))
        for o in list(bpy.data.objects):
            bpy.data.objects.remove(o)
    open_view(mats, None, 'clay', B.plain('clay', (0.55, 0.55, 0.55), 0.8))
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    print('S47 LP: clay pictures in', WORK / 'Preview', flush=True)

FINAL = {}
if 'bake' in WANT:
    B.reset()
    mats = surfaces()
    mats.update(plains())
    only = [a for a in WANT if a in ATLAS_OF] or list(ATLAS_OF)
    for a in (STONE_A, PROPS_A):
        if a.name not in only:
            continue
        rows = [(P[n].lods[0], a, (0, 0, 0), P[n].group) for n in ATLAS_OF[a.name]]
        ob = B.mesh_object('bake_' + a.name, rows, mats, lambda g: (g * 10.0, 0, 0))
        floors = []
        for n in ATLAS_OF[a.name]:
            if n in ('Loose', 'Can', 'Stack'):                     # the ground they stand on, for their occlusion
                me = bpy.data.meshes.new('floor')
                x = P[n].group * 10.0
                z = -0.02 if n != 'Can' else CAN_AT[2]
                me.from_pydata([(x - 4, -4, z), (x + 4, -4, z), (x + 4, 4, z), (x - 4, 4, z)], [], [(0, 1, 2, 3)])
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
                ob = B.mesh_object('SM_LP_Cairn_' + name, [(part.lods[lod], part.atlas, part.pivot, 0)], use)
                B.export(ob, WORK / 'Export' / ('SM_LP_Cairn_%s%s.fbx' % (name, '' if lod == 0 else '_LOD%d' % lod)))
                bpy.data.objects.remove(ob)
            print('S47 LP: exported', name, ROWS[name]['triangles'], flush=True)
    if 'look' in WANT and FINAL:
        assembled(plains(), FINAL, 0)
        ground()
        four_views('look')
        open_view(plains(), FINAL, 'look')

contract = {'facts': FACTS, 'parts': ROWS, 'lods': LODS, 'faces': 'south (-y); the game turns it to face the SARO array: Unreal yaw = bearing - 180 (bearing 26: -154)',
            'seated_on_the_cairn': list(P), 'moved_by_code': {'Cap': 'lifted off and set down at aside_at, turned aside_yaw about z then aside_tilt about x (Blender)',
                                                               'Lid': 'set back askew once the page is read', 'Can': 'shown with CanLabel and Lid once the page is due',
                                                               'Loose': 'hidden while the ring (cairn_stones) is out'},
            'placing_m': {'top': TOP, 'z0': Z0, 'r_base': R_BASE, 'r_top': R_TOP, 'cap_at': CAP_AT, 'cap_t': CAP_T, 'recess': RECESS, 'recess_r': RECESS_R, 'floor': FLOOR,
                          'can_at': CAN_AT, 'lid_at': LID_AT, 'post_foot': POST_FOOT, 'post_top': POST_TOP, 'post_lean_deg': POST_LEAN, 'tag_z': TAG_Z,
                          'aside_at': ASIDE_AT, 'aside_yaw_deg': ASIDE_YAW, 'aside_tilt_deg': ASIDE_TILT, 'footing_r': FOOT_R, 'ring_r': RING_R,
                          'walk_half': WALK_HALF, 'truck_r': TRUCK_R},
            'slots': {'CairnStone': 'M_LP_CairnStone', 'CairnProps': 'M_LP_CairnProps', 'label': 'M_LP_CairnLabel'}}
(WORK / 'contract.json').write_text(json.dumps(contract, indent=1, sort_keys=True))
print('DONE', WANT, flush=True)
