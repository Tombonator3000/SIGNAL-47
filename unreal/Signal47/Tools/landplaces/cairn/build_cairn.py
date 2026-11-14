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
POST_FOOT, POST_TOP, POST_W, POST_LEAN = (0.0, 0.29, 0.80), 2.00, 0.095, 6.0
TAG_Z, TAG_W, TAG_H = 1.62, 0.12, 0.08         # round 2: a tin tag 0.12 x 0.08, stamped SURVEY STA. / DO NOT DISTURB / 1961
LOOSE_R = (0.70, 0.84)                      # the loose stones' middles from the axis
TAG_NAIL = (0.034, 0.028)                     # the nails from the tag's middle (inside the post's face; make_labels.py punches the holes)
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


def cuts_for(seed, k=(3, 6), deep=(0.62, 0.88)):
    """Round 2 (the critique: like, rounded, pale cushions): the planes a stone was split and knocked along. Each a way out of the
    stone (its own frame) and how far in (a share of its reach that way): what lies past it is laid flat on it."""
    r = random.Random(seed * 7919 + 13)
    out = []
    for _ in range(r.randint(*k)):
        a, b = r.uniform(0, TAU), r.uniform(-0.75, 0.75)
        out.append(((math.cos(a) * math.cos(b), math.sin(a) * math.cos(b), math.sin(b)), r.uniform(*deep)))
    return out


def rock(key, c, ax, half, n, rho, amp, seed, mat, tone=0.0, zflat=0.4, topk=0.3, dens=1.0, sharp=55.0, taper=(0.0, 0.0), cuts=()):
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
        for nv, deep in cuts:                                              # split faces: flat, with hard edges where they meet
            lim = deep * (abs(nv[0]) * half[0] + abs(nv[1]) * half[1] + abs(nv[2]) * half[2])
            sd = l[0] * nv[0] + l[1] * nv[1] + l[2] * nv[2]
            if sd > lim:
                l = sub(l, mul(nv, sd - lim))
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
GAPS = ((1, 3), (3, 1), (4, 5))     # round 2: three open joints into the hearting (the wind whistles in them): (course, stone)
WINDOW = 0.42                       # round 2: the top course's stone in front of the can is left out this far each way (radians):
                                    # the can shows in its niche under the capstone (the critique: only its lid was seen)


def layout():
    rnd = random.Random(1986)
    stones, chinks = [], []
    z = Z0
    nc = len(COURSES)
    for c, h in enumerate(COURSES):
        zc = z + h / 2
        Rc = R(zc)
        per = TAU * Rc
        target = 0.36 + (0.22 - 0.36) * c / (nc - 1)
        L = []
        while sum(L) < per - target * 0.5:
            L.append(min(0.42, target * rnd.choice((rnd.uniform(0.55, 0.85), rnd.uniform(0.85, 1.15), rnd.uniform(1.15, 1.45)))))
        L = [l * per / sum(L) for l in L]
        th0 = rnd.random() * TAU
        acc = 0.0
        top = c == nc - 1
        for i, l in enumerate(L):
            gap = rnd.uniform(0.018, 0.05)
            th = th0 + (acc + l / 2) / Rc
            acc += l
            out = Rc + (0.0 if top else rnd.uniform(-0.035, 0.04))
            d = rnd.uniform(0.15, 0.30)
            if z + h > FLOOR - 0.02:                   # the top courses stand round the recess: kept off its axis
                while d > 0.06:
                    ri = out - d
                    if math.hypot(ri * math.cos(th) - RECESS[0], ri * math.sin(th) - RECESS[1]) >= RECESS_R + 0.03:
                        break
                    d -= 0.005
            d = min(d, out - 0.04)
            hg = h * (rnd.uniform(0.95, 0.99) if top else rnd.uniform(0.62, 1.15))   # (some stand into the course over them: the courses do not read as rows)
            basalt = rnd.random() < 0.42
            zz = (TOP - hg / 2) if top else (z + h - hg / 2 - rnd.uniform(0.0, abs(h - hg) * 0.4) + rnd.uniform(-0.02, 0.02))   # (hung from its bed's top: the joint under it shows dark)
            a = max(0.05, (l - gap) / 2)
            seed = rnd.randrange(1, 9000)
            if (c, i) in GAPS:                         # an open joint: the stone half as long, set back, the hearting dark behind it
                a2 = a * 0.5
                th += (a - a2) / Rc
                a, out = a2, out - 0.035
            if top and abs(math.atan2(math.sin(th + math.pi / 2), math.cos(th + math.pi / 2))) < WINDOW:
                continue                               # the niche's mouth, in front of the can
            stones.append({'key': 's%d_%d' % (c, i), 'c': (math.cos(th) * (out - d / 2), math.sin(th) * (out - d / 2), zz), 'th': th,
                           'half': (a, d / 2, hg / 2), 'rho': rnd.uniform(0.05, 0.22) if basalt else rnd.uniform(0.10, 0.32),
                           'amp': (0.22 if basalt else 0.26) * min(a, d / 2, hg / 2) * 2, 'taper': (rnd.uniform(-0.32, 0.18), rnd.uniform(-0.35, 0.35)), 'seed': seed,
                           'mat': 'basalt' if basalt else 'lime', 'tone': rnd.random(),
                           'rot': (rnd.uniform(-7, 7), rnd.uniform(-1, 1) if top else rnd.uniform(-8, 8), rnd.uniform(-1, 1) if top else rnd.uniform(-7, 7)),
                           'cuts': cuts_for(seed, (2, 4) if top else (3, 6)), 'sharp': 38.0, 'course': c})
            # a small stone driven into some of the joints (the chinking), never in the top two courses
            if c < nc - 2 and rnd.random() < 0.38:
                tg = th0 + acc / Rc
                s = rnd.uniform(0.035, 0.055)
                ks = rnd.randrange(1, 9000)
                chinks.append({'key': 'k%d_%d' % (c, i), 'c': (math.cos(tg) * (Rc - 0.035), math.sin(tg) * (Rc - 0.035), z + h * rnd.uniform(0.3, 0.7)), 'th': tg,
                               'half': (s * 0.7, 0.05, s * rnd.uniform(0.5, 0.8)), 'rho': 0.2, 'amp': s * 0.25, 'seed': ks,
                               'mat': 'basalt' if rnd.random() < 0.5 else 'lime', 'tone': rnd.random(), 'rot': (rnd.uniform(-20, 20), rnd.uniform(-15, 15), 0),
                               'cuts': cuts_for(ks, (2, 3)), 'sharp': 38.0})
        z += h
    loose = []
    k = 0
    aside = math.atan2(ASIDE_AT[1], ASIDE_AT[0])
    th = 0.35
    shapes = ((1.0, 0.78, 0.40), (0.9, 0.62, 0.62), (1.0, 0.55, 0.30), (0.8, 0.70, 0.55), (1.0, 0.85, 0.45), (0.95, 0.5, 0.42), (1.0, 0.66, 0.36), (0.85, 0.8, 0.5))
    while k < 8:
        th += rnd.uniform(0.62, 0.86)
        if abs(math.atan2(math.sin(th - aside), math.cos(th - aside))) < 0.52:
            continue                                   # room where the cap is set down
        sz = 0.20 + 0.07 * rnd.random()
        r = rnd.uniform(*LOOSE_R)
        f = shapes[k]
        hz = sz * f[2] * 0.5
        loose.append({'key': 'l%d' % k, 'c': (math.cos(th) * r, math.sin(th) * r, hz * 0.62), 'th': th, 'half': (sz * 0.5, sz * 0.5 * f[1], hz),
                      'rho': rnd.uniform(0.05, 0.2), 'amp': sz * 0.07, 'seed': 700 + k, 'mat': 'basalt' if k in (1, 4, 6) else 'lime', 'tone': rnd.random(),
                      'rot': (rnd.uniform(-40, 40), rnd.uniform(-9, 9), rnd.uniform(-12, 12)), 'taper': (rnd.uniform(-0.35, 0.2), rnd.uniform(-0.3, 0.3)),
                      'cuts': cuts_for(700 + k, (4, 6), (0.5, 0.8)), 'sharp': 38.0})
        k += 1
    pebbles = []
    for i in range(70):                                # round 2: grit and small stones, 2-6 cm, grey and dark, thickest near the foot
        th = rnd.random() * TAU
        r = 0.62 + 1.25 * rnd.random() ** 1.6
        s = rnd.uniform(0.01, 0.03)
        pebbles.append({'key': 'p%d' % i, 'c': (math.cos(th) * r, math.sin(th) * r, max(footing_z(r, th), -0.004) + s * 0.15), 'th': th,
                        'half': (s, s * rnd.uniform(0.6, 0.9), s * rnd.uniform(0.4, 0.65)),
                        'rho': 0.15, 'amp': s * 0.12, 'seed': 900 + i, 'mat': 'basalt' if rnd.random() < 0.45 else 'pebble', 'tone': rnd.random(),
                        'rot': (rnd.uniform(0, 360), rnd.uniform(-10, 10), 0), 'cuts': cuts_for(900 + i, (2, 4)), 'sharp': 38.0})
    return stones, chinks, loose, pebbles


FOOT_PROF = [(FOOT_R, -0.20), (1.55, -0.05), (1.22, -0.004), (0.95, 0.022), (0.7, 0.045), (0.5, 0.055), (0.0, 0.055)]


def foot_reach(th):
    """Round 2 (the critique: a sharp pale disc): the gravel's reach wanders round the cairn (0.62..1 of the profile), so where it
    goes into the land is a ragged line, not a circle."""
    return 0.80 + 0.20 * (0.6 * fbm(math.cos(th) * 1.3 + 4.0, math.sin(th) * 1.3, 31) + 0.4 * fbm(math.cos(th) * 3.1, math.sin(th) * 3.1 - 2.0, 37, 3)) * 1.6


def footing_z(r, th):
    """The trampled gravel round the base: its height at (r, th) (the revolve's profile, its reach by the way round, its noise)."""
    k = min(1.0, max(0.62, foot_reach(th)))
    re = 0.5 + (r - 0.5) / k if r > 0.5 else r
    z = FOOT_PROF[0][1]
    if re >= FOOT_PROF[0][0]:
        z = FOOT_PROF[0][1]
    for a, b in zip(FOOT_PROF, FOOT_PROF[1:]):
        if b[0] <= re <= a[0]:
            z = a[1] + (b[1] - a[1]) * (re - a[0]) / (b[0] - a[0])
            break
    if re < FOOT_PROF[-1][0]:
        z = FOOT_PROF[-1][1]
    z = max(z, -0.20)
    x, y = r * math.cos(th), r * math.sin(th)
    return z + 0.016 * fbm(x * 1.6, y * 1.6, 5) * smooth(0.4, 0.9, r) * (1 - smooth(1.5, FOOT_R, r)) + 0.006 * fbm(x * 7, y * 7, 6) * smooth(0.5, 0.8, r)


STONES, CHINKS, LOOSE, PEBBLES = layout()


def stone(st, n):
    rock(st['key'], st['c'], frame_of(st['th'], *st['rot']), st['half'], n, st['rho'], st['amp'], st['seed'], st['mat'], tone=st['tone'], taper=st.get('taper', (0.0, 0.0)),
         cuts=st.get('cuts', ()), sharp=st.get('sharp', 55.0))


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


CANLABEL_RECT, TAG_RECT = (0.0, 0.70, 1.0, 1.0), (0.0, 0.36, 0.36, 0.60)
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
    prof = sorted(FOOT_PROF + [(1.4, 0.0), (1.1, 0.0), (0.82, 0.0)], key=lambda q: -q[0])    # (more rings: the ragged edge; M sets z)
    K.revolve('footing', prof, M, N(64, 32, 16), 'soil', charts=2, sharp=70.0, dens=0.35)
    if K.LOD == 0:
        for st in PEBBLES:
            stone(st, 2)


def post_dir():
    """From the capstone's middle toward the post where it passes the capstone (the post leans east)."""
    p = post_at(TOP + CAP_T / 2)
    return math.atan2(p[1] - CAP_AT[1], p[0] - CAP_AT[0]), math.hypot(p[1] - CAP_AT[1], p[0] - CAP_AT[0])


def cap_reach(th):
    """Round 2 (the critique: a smooth white ellipse): a rough flat stone, its edge ragged, two lobes reaching past the post on either
    side and a notch the post stands in (the stone was laid round the post, and lifts straight up off it)."""
    base = 0.272 + 0.03 * fbm(math.cos(th) * 1.4 + 2.0, math.sin(th) * 1.4, 61) + 0.011 * fbm(math.cos(th) * 6.0, math.sin(th) * 6.0, 62, 3)
    base *= 1.0 - 0.06 * math.cos(2 * th)                   # a little longer east-west than north-south
    pd, pr = post_dir()
    dd = abs(math.atan2(math.sin(th - pd), math.cos(th - pd)))
    notch = pr - POST_W / 2 - 0.02
    if dd < 0.20:
        return notch
    if dd < 0.55:
        return max(base, pr + 0.015 - 0.05 * smooth(0.40, 0.55, dd) - 0.012 * (1 - smooth(0.20, 0.27, dd)))
    return base


def build_cap():
    K.target(P['Cap'])
    # the profile in (share of the reach, height as a share of CAP_T): out under the bed, up the ragged edge, in over its top
    prof = [(0.0, 0.0), (0.55, 0.0), (0.93, 0.0), (0.985, 0.30), (1.0, 0.55), (0.96, 0.86), (0.82, 1.0), (0.55, 1.0), (0.28, 1.0), (0.0, 1.0)]
    if K.LOD >= 2:
        prof = [(0.0, 0.0), (0.93, 0.0), (1.0, 0.55), (0.82, 1.0), (0.0, 1.0)]

    def M(p):
        r = math.hypot(p[0], p[1])
        th = math.atan2(p[1], p[0]) if r > 1e-9 else 0.0
        k = r                                                 # (the profile's r is the share of the reach)
        x, y = math.cos(th) * k * cap_reach(th), math.sin(th) * k * cap_reach(th)
        h = p[2]
        if h > 0.5:                                           # its top: thicker in the middle, uneven, a step where a layer spalled off
            t = CAP_T * (0.78 + 0.22 * (1 - k * k)) + 0.010 * fbm(x * 7 + 1, y * 7, 63) + 0.004 * fbm(x * 23, y * 23, 64)
            t -= 0.012 * smooth(0.02, 0.06, fbm(x * 2.5 + 7, y * 2.5, 65)) * smooth(0.4, 0.7, k)
            z = t * min(1.0, h)
        else:
            z = CAP_T * h * (0.8 + 0.2 * fbm(x * 5, y * 5, 66) * 0.5) if h > 0 else 0.0
        return (CAP_AT[0] + x, CAP_AT[1] + y, CAP_AT[2] + z)
    K.revolve('cap', prof, M, N(72, 36, 18), 'capst', charts=4, sharp=40.0, dens=1.3, tone=0.35)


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
    # round 2 (the critique: dark grey-black with a grid, like a striped plate): weathered grey-brown wood, its grain along the post
    # (lpkit's `grain`: metres along it first), long checks down its faces (in the surface), its corners worn round, the top split
    sec = K.sec_rect(POST_W, POST_W * 0.92, 0.014)
    if K.LOD < 2:                                            # a hewn post: its faces not quite flat (a point mid-face pushed in)
        sec = [q for i, q in enumerate(sec) for q in ([q] + ([((q[0] + sec[(i + 1) % len(sec)][0]) * 0.47, (q[1] + sec[(i + 1) % len(sec)][1]) * 0.47)] if i % 2 == 0 else []))]
    K.bar('post', a, b, sec, 'post', ref=(0, -1, 0), cham=0.010, dens=1.4, tone=0.6)
    if K.LOD == 0:
        t = post_at(TAG_Z)
        for sx in (-1, 1):
            for sz in (-1, 1):
                K.bolt('nail', (t[0] + sx * TAG_NAIL[0], t[1] - POST_W / 2 - 0.0035, t[2] + sz * TAG_NAIL[1]), (0, -1, 0), 0.005, 0.004, 'cast', segs=5, tone=1.0)


def build_tag():
    K.target(P['Tag'])
    t = post_at(TAG_Z)
    y = t[1] - POST_W / 2 - 0.0012
    K.sheet('tag', lambda u, w: (t[0] - TAG_W / 2 + TAG_W * u, y, t[2] - TAG_H / 2 + TAG_H * w), 1, 1, 0.0, 'label', (TAG_W, TAG_H), back=False)


CAN_PROF = [(0.0, 0.0), (0.072, 0.0), (0.078, 0.003), (0.080, 0.009), (0.080, 0.058), (0.0812, 0.061), (0.080, 0.064), (0.080, 0.136), (0.0812, 0.139),
            (0.080, 0.142), (0.080, 0.191), (0.0826, 0.195), (0.0826, 0.200), (0.0775, 0.200), (0.0770, 0.193), (0.0, 0.193)]


def build_can():
    K.target(P['Can'])
    K.revolve('can', [(r, z + CAN_AT[2]) for r, z in CAN_PROF], lambda p: (p[0] + CAN_AT[0], p[1] + CAN_AT[1], p[2]), N(32, 16), 'can', charts=2, sharp=40.0, tone=0.8, dens=1.2)


def build_label():
    K.target(P['CanLabel'])
    K.revolve('canlabel', [(0.0821, CAN_AT[2] + 0.014), (0.0821, CAN_AT[2] + 0.186)], lambda p: (p[0] + CAN_AT[0], p[1] + CAN_AT[1], p[2]), 28, 'label', sharp=10.0, a0=math.pi / 2, a1=math.pi / 2 + TAU)


def build_lid():
    K.target(P['Lid'])
    z0 = LID_AT[2]
    # round 2: a slip-on lid with a skirt (the falset) over the can's rim, a plug inside it, a bead round its top
    prof = [(0.0, z0 - 0.008), (0.0765, z0 - 0.008), (0.0765, z0 + 0.004), (0.0832, z0 + 0.004), (0.0832, z0 - 0.012), (0.0852, z0 - 0.012),
            (0.0855, z0 + 0.012), (0.081, z0 + 0.015), (0.074, z0 + 0.013), (0.0, z0 + 0.013)]
    K.revolve('lid', prof, lambda p: (p[0] + LID_AT[0], p[1] + LID_AT[1], p[2]), N(32, 16), 'can', sharp=40.0, tone=0.5, dens=1.2)
    # the tape: grey cloth tape in a cross over the lid and down four sides of the can, its ends lifting
    cx, cy = LID_AT[0], LID_AT[1]
    for k, (r, lift) in enumerate(((0.0866, 0.0), (0.0876, 0.0011))):
        top, low = z0 + 0.0163 + lift, z0 - 0.052 + 0.006 * k
        path = [(-r - 0.002, low), (-r, z0 + 0.008), (-r + 0.007, top), (r - 0.007, top), (r, z0 + 0.008), (r + 0.004, low + 0.004)]
        seg = [math.hypot(b[0] - a[0], b[1] - a[1]) for a, b in zip(path, path[1:])]
        tot = sum(seg)

        def along(u, path=path, seg=seg, tot=tot):
            s = u * tot
            for (a, b), l in zip(zip(path, path[1:]), seg):
                if s <= l or l == seg[-1] and s <= l + 1e-9:
                    t = s / l if l else 0.0
                    return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)
                s -= l
            return path[-1]
        tw = 0.034
        if k == 0:
            K.sheet('tape', lambda u, w: (cx + along(u)[0], cy - tw / 2 + tw * w, along(u)[1]), N(10, 5), 1, 0.0008, 'tape', (tot, tw), sharp=60.0, dens=1.6)
        else:
            K.sheet('tape2', lambda u, w: (cx + tw / 2 - tw * w, cy + along(u)[0], along(u)[1]), N(10, 5), 1, 0.0008, 'tape', (tot, tw), sharp=60.0, dens=1.6)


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
              'gravel': TEXR / 'substation' / 'gravel.png', 'rock': PH / 'rough_concrete_diff_2k.jpg', 'rock2': PH / 'dirty_concrete_diff_2k.jpg',
              'barn': TEXR / 'farm' / 'barn_wood.png'})
ATLAS_OF = {'CairnStone': ['Stack', 'Footing', 'Cap', 'Loose'], 'CairnProps': ['Post', 'Can', 'Lid']}
KINDS = ('lime', 'basalt', 'capst', 'pebble', 'soil', 'post', 'can', 'cast', 'tape')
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


def stone_surface(name, kind):
    """Round 2 (the critique: pale cushions): kind lime: warm beige limestone (#a89678-ish in the game's sun), sugary and pitted,
    rust-orange and grey lichen on what faces up; basalt: near-black vesicular basalt (#3a3836) with its pits, a thin rust rind and
    orange lichen; cap: the capstone, a flat grey-buff slab (#b8a888) crazed with cracks, lichen in rosettes; pebble: grey grit.
    Dust settles on the beds and low down; the joints are dark."""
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
    basalt = kind == 'basalt'
    pits = B.ramp(nt, B.noise(nt, co, 38.0, 2.0, 0.5), 0.60 if basalt else 0.66, 0.70 if basalt else 0.74)
    patch = B.noise(nt, co, 5.0, 4.0, 0.6)
    upward = B.ramp(nt, nz.outputs[2], 0.1, 0.8)
    orange = B.mixc(nt, B.ramp(nt, fine, 0.4, 0.6), (0.56, 0.21, 0.045), (0.44, 0.15, 0.03))       # rust-orange crustose lichen
    crack = None
    if basalt:
        base = B.mixc(nt, 1.0, B.mixc(nt, 0.7, rk, lum), (0.105, 0.10, 0.094), 'MULTIPLY')
        rind = B.fmath(nt, 'MULTIPLY', B.ramp(nt, patch, 0.55, 0.78), 0.35)
        base = B.mixc(nt, rind, base, B.mixc(nt, 1.0, rk2, (0.20, 0.13, 0.085), 'MULTIPLY'))
        col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', pits, 0.85), base, (0.018, 0.017, 0.016))
        lichen = B.fmath(nt, 'MULTIPLY', B.ramp(nt, B.noise(nt, co, 9.0, 3.0, 0.7), 0.62, 0.69), B.fmath(nt, 'ADD', B.fmath(nt, 'MULTIPLY', upward, 0.8), 0.2), True)
        col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', lichen, 0.85), col, orange)
        r = B.fmath(nt, 'SUBTRACT', 0.86, B.fmath(nt, 'MULTIPLY', lum, 0.1))
        height = B.fmath(nt, 'SUBTRACT', B.fmath(nt, 'ADD', B.fmath(nt, 'MULTIPLY', lum, 0.7), B.fmath(nt, 'MULTIPLY', fine, 0.4)), B.fmath(nt, 'MULTIPLY', pits, 1.3))
    elif kind == 'pebble':
        col = B.mixc(nt, 1.0, B.mixc(nt, 0.6, rk, lum), B.mixc(nt, tone, (0.42, 0.40, 0.37), (0.62, 0.55, 0.45)), 'MULTIPLY')
        r = B.fmath(nt, 'SUBTRACT', 0.9, B.fmath(nt, 'MULTIPLY', lum, 0.1))
        height = B.fmath(nt, 'ADD', B.fmath(nt, 'MULTIPLY', lum, 0.8), B.fmath(nt, 'MULTIPLY', fine, 0.4))
    else:
        cap = kind == 'cap'
        base = B.mixc(nt, 1.0, B.mixc(nt, 0.35, rk, lum), (0.96, 0.80, 0.54) if cap else (0.80, 0.62, 0.40), 'MULTIPLY')
        base = B.mixc(nt, B.fmath(nt, 'MULTIPLY', B.ramp(nt, lum2, 0.6, 0.25), 0.35), base, (0.40, 0.34, 0.25) if cap else (0.36, 0.29, 0.20))
        col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', pits, 0.45), base, (0.22, 0.19, 0.15))
        bands = B.ramp(nt, B.noise(nt, co, 1.0, 3.0, 0.5, (3.0, 3.0, 26.0)), 0.42, 0.62)            # the bedding: darker and paler layers
        col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', bands, 0.28), col, (0.22, 0.18, 0.13))
        if cap:                                                                                     # crazed: dark hairline cracks
            vor = nt.nodes.new('ShaderNodeTexVoronoi')
            vor.feature = 'DISTANCE_TO_EDGE'
            vor.inputs['Scale'].default_value = 7.0
            nt.links.new(co, vor.inputs['Vector'])
            crack = B.fmath(nt, 'MULTIPLY', B.ramp(nt, vor.outputs['Distance'], 0.022, 0.006), B.ramp(nt, B.noise(nt, co, 2.2, 3.0, 0.6), 0.40, 0.55), True)
            col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', crack, 0.9), col, (0.05, 0.045, 0.04))
        lichen = B.fmath(nt, 'MULTIPLY', B.ramp(nt, B.noise(nt, co, 7.5, 4.0, 0.7), 0.56, 0.62), B.fmath(nt, 'ADD', B.fmath(nt, 'MULTIPLY', upward, 0.8), 0.25), True)
        col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', lichen, 0.9), col, orange)
        grey = B.fmath(nt, 'MULTIPLY', B.ramp(nt, B.noise(nt, co, 16.0, 3.0, 0.6), 0.68, 0.73), 0.55)
        col = B.mixc(nt, grey, col, (0.24, 0.25, 0.23))
        r = B.fmath(nt, 'SUBTRACT', 0.93, B.fmath(nt, 'MULTIPLY', lum, 0.08))
        height = B.fmath(nt, 'SUBTRACT', B.fmath(nt, 'ADD', B.fmath(nt, 'MULTIPLY', lum, 1.1), B.fmath(nt, 'MULTIPLY', fine, 0.5)), B.fmath(nt, 'MULTIPLY', pits, 0.6))
        if crack is not None:
            height = B.fmath(nt, 'SUBTRACT', height, B.fmath(nt, 'MULTIPLY', crack, 1.5))
    col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', crev, 0.8), col, (0.04, 0.035, 0.03))
    dust = B.fmath(nt, 'MAXIMUM', B.fmath(nt, 'MULTIPLY', B.ramp(nt, nz.outputs[2], 0.6, 0.95), 0.35), B.ramp(nt, pz.outputs[2], 0.18, 0.0))
    dust = B.fmath(nt, 'MULTIPLY', dust, B.fmath(nt, 'ADD', B.fmath(nt, 'MULTIPLY', patch, 0.6), 0.4), True)
    col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', dust, 0.45), col, (0.40, 0.32, 0.23))
    tv = B.fmath(nt, 'ADD', B.fmath(nt, 'MULTIPLY', B.noise(nt, co, 1.4, 3.0, 0.5), 0.2), B.fmath(nt, 'SUBTRACT', 1.0, B.fmath(nt, 'MULTIPLY', tone, 0.3)))
    col = B.mixc(nt, 1.0, col, tv, 'MULTIPLY')
    return finish(nt, mat, col, r, B.fmath(nt, 'MULTIPLY', 0.0, 1.0), height, 0.0035)


def flat_image(nt, vec, path, color=True):
    t = nt.nodes.new('ShaderNodeTexImage')
    t.image = bpy.data.images.load(str(path), check_existing=True)
    t.image.colorspace_settings.name = 'sRGB' if color else 'Non-Color'
    t.extension = 'REPEAT'
    nt.links.new(vec, t.inputs['Vector'])
    return t.outputs['Color']


def post_surface(name):
    """Round 2 (the critique: dark grey-black with a grid, like a striped metal plate): weathered wood, grey-brown (#9a8468), its grain
    and long checks running ALONG the post (lpkit's `grain`: metres along it, then across), as the mine's timbers do. Tom's barn-wood
    photo (its grain runs up the picture) gives the grain only; the colour is set here."""
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    nt.nodes.clear()
    co = B.attr(nt, 'rest', 'Vector')
    gr = nt.nodes.new('ShaderNodeSeparateXYZ')
    nt.links.new(B.attr(nt, 'grain', 'Vector'), gr.inputs[0])
    pz = nt.nodes.new('ShaderNodeSeparateXYZ')
    nt.links.new(co, pz.inputs[0])
    size = 1.7
    across = B.fmath(nt, 'ADD', gr.outputs[1], gr.outputs[2])
    vec = nt.nodes.new('ShaderNodeCombineXYZ')
    nt.links.new(B.fmath(nt, 'ADD', B.fmath(nt, 'MULTIPLY', across, 1.0 / size), 0.37), vec.inputs[0])
    nt.links.new(B.fmath(nt, 'MULTIPLY', gr.outputs[0], 1.0 / size), vec.inputs[1])
    w = flat_image(nt, vec.outputs[0], B.TEX['barn'])
    lum = B.bw(nt, w)
    lv = B.fmath(nt, 'ADD', 0.45, B.fmath(nt, 'MULTIPLY', lum, 1.1))                # the photo's grain about 1, its colour not used
    col = B.mixc(nt, 1.0, (0.33, 0.24, 0.145), lv, 'MULTIPLY')
    col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', B.ramp(nt, B.noise(nt, co, 3.0, 3.0, 0.6), 0.45, 0.7), 0.5), col, (0.36, 0.34, 0.30))   # silvered where the sun has it
    gvec = nt.nodes.new('ShaderNodeCombineXYZ')                                     # checks: long thin splits along the grain
    nt.links.new(gr.outputs[0], gvec.inputs[0])
    nt.links.new(across, gvec.inputs[1])
    checks = B.ramp(nt, B.noise(nt, gvec.outputs[0], 1.0, 4.0, 0.6, (1.5, 70.0, 1.0)), 0.30, 0.17)
    col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', checks, 0.85), col, (0.045, 0.035, 0.028))
    crev = B.ramp(nt, B.occl(nt, 0.03), 0.90, 0.38)
    col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', crev, 0.7), col, (0.05, 0.04, 0.03))
    col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', B.ramp(nt, pz.outputs[2], 1.0, 0.8), 0.5), col, (0.16, 0.12, 0.08))   # damp and dirt down among the stones
    r = B.fmath(nt, 'SUBTRACT', 0.95, B.fmath(nt, 'MULTIPLY', lum, 0.12))
    height = B.fmath(nt, 'ADD', B.fmath(nt, 'MULTIPLY', lum, 1.2), B.fmath(nt, 'MULTIPLY', checks, -1.2))
    return finish(nt, mat, col, r, B.fmath(nt, 'MULTIPLY', 0.0, 1.0), height, 0.003, 0.8)


def can_surface(name):
    """Round 2 (the critique: the can was not seen): a coffee can painted cream (#d8c9a8) under its paper label, red-brown bands at the
    rims, rust come up from its foot and in the seams, the lid the same tin."""
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    nt.nodes.clear()
    co = B.attr(nt, 'rest', 'Vector')
    pz = nt.nodes.new('ShaderNodeSeparateXYZ')
    nt.links.new(co, pz.inputs[0])
    h = B.fmath(nt, 'SUBTRACT', pz.outputs[2], CAN_AT[2])                            # metres up the can
    rl = B.bw(nt, B.image(nt, co, B.TEX['rust2'], 0.25))
    col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', B.ramp(nt, B.noise(nt, co, 30.0, 3.0, 0.6), 0.5, 0.7), 0.3), (0.69, 0.58, 0.40), (0.55, 0.45, 0.31))
    band = B.fmath(nt, 'MAXIMUM', B.fmath(nt, 'MULTIPLY', B.ramp(nt, h, 0.004, 0.006), B.ramp(nt, h, 0.016, 0.014)), B.fmath(nt, 'MULTIPLY', B.ramp(nt, h, 0.184, 0.186), B.ramp(nt, h, 0.199, 0.197)))
    col = B.mixc(nt, band, col, (0.25, 0.06, 0.035))
    rust = B.fmath(nt, 'MULTIPLY', B.ramp(nt, h, 0.05, 0.0), B.ramp(nt, rl, 0.25, 0.6), True)
    rust = B.fmath(nt, 'MAXIMUM', rust, B.fmath(nt, 'MULTIPLY', B.ramp(nt, B.noise(nt, co, 14.0, 4.0, 0.7), 0.64, 0.72), 0.8))
    col = B.mixc(nt, rust, col, B.mixc(nt, B.ramp(nt, rl, 0.3, 0.6), (0.16, 0.05, 0.02), (0.33, 0.12, 0.04)))
    crev = B.ramp(nt, B.occl(nt, 0.008), 0.92, 0.5)
    col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', crev, 0.6), col, (0.08, 0.05, 0.03))
    r = B.mixf(nt, rust, 0.5, 0.9)
    m = B.mixf(nt, rust, 0.0, 0.1)
    return finish(nt, mat, col, r, m, B.fmath(nt, 'MULTIPLY', rust, 1.0), 0.0006, 0.5)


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
    col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', stain, 0.5), (0.30, 0.30, 0.29), (0.20, 0.19, 0.17))     # round 2: grey duct tape
    col = B.mixc(nt, B.fmath(nt, 'MULTIPLY', B.ramp(nt, B.occl(nt, 0.01), 0.95, 0.5), 0.5), col, (0.25, 0.2, 0.15))
    return finish(nt, mat, col, B.fmath(nt, 'MULTIPLY', 0.95, 1.0), B.fmath(nt, 'MULTIPLY', 0.0, 1.0), weave, 0.0004, 0.5)


def surfaces():
    return {'lime': stone_surface('lime', 'lime'), 'basalt': stone_surface('basalt', 'basalt'), 'capst': stone_surface('capst', 'cap'),
            'pebble': stone_surface('pebble', 'pebble'), 'soil': soil_surface('soil'), 'post': post_surface('post'), 'can': can_surface('can'),
            'cast': B.surface('cast', 'cast', rust=1.4), 'tape': tape_surface('tape')}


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
