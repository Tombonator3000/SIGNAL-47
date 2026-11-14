"""LAND-PLACES-LINESHACK-20261114: the line shack out on the land (road 440, 930), an original model after Tom's reference pack
(~/scratch-bm/refs/land-places-20261113/line_shack: hero, four views, details; the stated measures win over the pictures). Geometry:
Tools/landplaces/lpkit.py (plain Python); surfaces, bake and export: lpbake.py (Blender 5.2). The windmill's way throughout.

  python3 build_line_shack.py --dry                      measures and triangles, no Blender
  blender -b --python build_line_shack.py -- <work> [clay] [bake] [export] [look]     (through the queue: run.py blender line_shack ...)

Writes <work>/Export/SM_LP_Shack_*.fbx (+ _LOD1.._LOD3), <work>/textures/T_LP_Shack*_{BC,N,ORM}.png, <work>/Preview/*.png and
<work>/contract.json (triangles, bounds, pivots: import_assets.py and S47LandLineShack.cpp go by the same numbers).

The model's frame: metres, x east, y north, z up, the middle of the shack on the place's ground at the origin. The FRONT (the plank
door and the one four-pane window) faces WEST (-x), toward the highway and SARO, where the night's lamp is seen from: the model is
built as it stands at yaw 0 (the place's basic shapes have their window on the west wall too). Measures (GAMEPLAY.md section 4 and the
reference sheet): 4.8 m east-west x 3.6 m north-south over the boards, shed roof of corrugated sheet falling east, eaves 2.6 m (front,
west) and 2.2 m (back, east), floor top 0.22 m over the ground on flat stones; front door 0.80 x 1.95 m clear, window 0.75 m square,
sill 1.0 m over the ground. A second way out (the building rule: two exits for a one-room building, no climbing): a low back door in
the south wall, 0.75 x 1.80 m clear, that hangs open.
Parts (each a mesh, its origin where the game turns or moves it):
  Walls, Floor, Roof, Stones (static; the shack stands level on its highest corner), Step (the door stone, its top: seated alone),
  Door (hinge, north jamb, opens outward), BackDoor (hinge, east side, opens outward), Sash, Glass (emissive), Stove (with its pipe out
  through the south wall), Cot, Table, Shelf, Can (the coffee can, its base), Barrel, Rail, Lamp (its base on the table), LampGlass
  (the chimney, emissive), Calendar (its top nail; it can tilt off the wall), Page (Reyes's page behind it), Tally (the pencil count on
  the door frame's inner edge, a label of its own).
"""
import json, math, os, random, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import lpkit as K
from lpkit import N, add, sub, mul, unit, place, ring, cross, rot_about, TAU

DRY = '--dry' in sys.argv
argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
WORK = Path(argv[0] if argv else os.path.expanduser('~/scratch-bm/land-places-20261114/line_shack/work')).resolve()
WANT = argv[1:] or ['clay']
SRC = Path(os.path.expanduser(os.environ.get('S47_LP_SRC', '~/scratch-bm/land-places-20261114/line_shack'))).resolve()

# ---------------------------------------------------------------- measures (metres)
HX, HY = 2.40, 1.80                 # half the footprint over the boards (x east-west, y north-south)
BOARD_T, BATTEN_T, STUD = 0.022, 0.018, 0.09
WALL_IN = BOARD_T + STUD            # the inside face of the studs from the wall line
FLOOR = 0.22                        # floor top over the place's ground
SILL0 = 0.10                        # the sill beam's foot = the stones' tops
EAVE_W, EAVE_E = 2.50, 2.10         # wall tops (the top plates' tops) west and east; the roof sheet lies about 0.12 over them
ROOF_OVER = (0.32, 0.26, 0.25)      # overhang west, east, north/south
DOOR = (0.45, 1.25, FLOOR, FLOOR + 1.95)          # west wall: clear opening y0, y1, z0, z1
WINDOW = (-1.125, -0.375, 1.00, 1.75)             # west wall: clear y0, y1, z0, z1
BACK = (0.75, 1.50, FLOOR, FLOOR + 1.80)          # south wall: clear x0, x1, z0, z1
LINING = 0.03
DOOR_HINGE = (-HX - 0.06, DOOR[1] + 0.05, FLOOR - 0.02)     # outside the north jamb's casing; the leaf hangs south of it
BACK_HINGE = (BACK[1] + 0.05, -HY - 0.06, FLOOR - 0.02)     # outside the back door's east casing; the leaf hangs west of it
STOVE = (-1.02, -1.42)              # its middle on the floor
TABLE = (-2.25, -1.70, -1.30, -0.20)                        # x0, x1, y0, y1
TABLE_TOP = FLOOR + 0.74
LAMP_AT = (-2.00, -0.75, TABLE_TOP)
COT = (0.25, 2.15, 0.98, 1.66)
SHELF_X, SHELF_Y, SHELF_Z = HX - WALL_IN, (-0.85, 0.35), (FLOOR + 1.13, FLOOR + 1.48)
CAN_AT = (SHELF_X - 0.12, -0.45, SHELF_Z[0] + 0.022)
CAL_NAIL = (-1.40, HY - WALL_IN - 0.002, FLOOR + 1.58)        # the calendar's nail on the north wall, inside; it hangs 0.30 x 0.48
CAL_W, CAL_H = 0.30, 0.48
PAGE_AT = (-1.49, HY - WALL_IN - 0.001, FLOOR + 1.16)          # Reyes's page, folded small, its corner out under the calendar
TALLY = (FLOOR + 1.10, FLOOR + 1.70)                           # the pencil count up the south jamb's inner edge (the reveal)
BARREL = (-2.80, -1.45, 0.29, 0.88)                           # x, y, radius, height
RAIL = (-3.85, -1.75, -0.15, 1.00)                            # x, y0, y1, rail height
STEP = (-2.78, (DOOR[0] + DOOR[1]) / 2)                       # the door stone's middle
STEP_TOP = 0.11                                               # its top over the ground at the door when the shack sits on that ground
UP = (0, 0, 1)


def top_at(x):
    """The top of the wall plates at x (the shed roof falls east)."""
    return EAVE_W + (EAVE_E - EAVE_W) * (x + HX) / (2 * HX)


def roof_at(x):
    """The underside of the corrugated sheet at x: on the purlins, on the rafters, on the plates."""
    return top_at(x) + 0.10 + 0.05


SHELL_A, PROPS_A = K.Atlas('ShackShell', 4096), K.Atlas('ShackProps', 2048)


class Direct(K.Atlas):
    """Charts given their own place in the picture (labels)."""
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


PLAIN_A = Direct('plain', {})
CAL_A = Direct('calendar', {'cal/f': (0, 0, 1, 1), 'cal/b': (0, 0, 0.02, 0.02)})
PAGE_A = Direct('page', {'page/f': (0, 0, 1, 1), 'page/b': (0, 0, 1, 1)})
TALLY_A = Direct('tally', {'tally/f': (0, 0, 1, 1)})

P = {}
for _name, _atlas, _pivot, _group in (
        ('Walls', SHELL_A, (0, 0, 0), 0), ('Floor', SHELL_A, (0, 0, 0), 0), ('Roof', SHELL_A, (0, 0, 0), 0), ('Stones', SHELL_A, (0, 0, 0), 0),
        ('Step', SHELL_A, (STEP[0], STEP[1], STEP_TOP), 3), ('Door', SHELL_A, DOOR_HINGE, 1), ('BackDoor', SHELL_A, BACK_HINGE, 2),
        ('Sash', SHELL_A, (0, 0, 0), 0),
        ('Stove', PROPS_A, (0, 0, 0), 0), ('Cot', PROPS_A, (0, 0, 0), 0), ('Table', PROPS_A, (0, 0, 0), 0), ('Shelf', PROPS_A, (0, 0, 0), 0),
        ('Can', PROPS_A, CAN_AT, 0), ('Barrel', PROPS_A, (0, 0, 0), 0), ('Rail', PROPS_A, (0, 0, 0), 0), ('Lamp', PROPS_A, LAMP_AT, 0),
        ('Glass', PLAIN_A, (0, 0, 0), 0), ('LampGlass', PLAIN_A, LAMP_AT, 0), ('Calendar', CAL_A, CAL_NAIL, 0), ('Page', PAGE_A, PAGE_AT, 0),
        ('Tally', TALLY_A, (0, 0, 0), 0)):
    P[_name] = K.Part(_name, _atlas, _pivot, _group)
LODS = {'Walls': 4, 'Floor': 3, 'Roof': 4, 'Stones': 3, 'Step': 2, 'Door': 3, 'BackDoor': 3, 'Sash': 3, 'Stove': 3, 'Cot': 3, 'Table': 3,
        'Shelf': 2, 'Can': 2, 'Barrel': 4, 'Rail': 3, 'Lamp': 2, 'Glass': 2, 'LampGlass': 1, 'Calendar': 1, 'Page': 1, 'Tally': 1}


# ---------------------------------------------------------------- helpers
def blk(key, lo, hi, mat, cham=0.004, caps=True, **kw):
    """An axis-aligned beam or board from corner lo to corner hi, swept along its longest side."""
    d = [hi[k] - lo[k] for k in range(3)]
    ax = max(range(3), key=lambda k: abs(d[k]))
    c = [(lo[k] + hi[k]) / 2 for k in range(3)]
    a, b = list(c), list(c)
    a[ax], b[ax] = lo[ax], hi[ax]
    if ax == 2:      # up: section x by y
        sec, ref = K.sec_rect(abs(d[0]), abs(d[1]), cham), (0, 1, 0)
    elif ax == 0:    # east: section y by z
        sec, ref = K.sec_rect(abs(d[1]), abs(d[2]), cham), UP
    else:            # north: section x by z
        sec, ref = K.sec_rect(abs(d[0]), abs(d[2]), cham), UP
    on = caps and K.LOD < 3
    K.bar(key, tuple(a), tuple(b), sec, mat, ref=ref, cap0=on, cap1=on, **kw)


def rock_outline(rnd, rx, ry):
    """An angular outline of five to seven corners (LOD0's), counter-clockwise, its corners at uneven distances."""
    m = rnd.choice((5, 6, 6, 7))
    out = []
    for i in range(m):
        a = TAU * (i + rnd.uniform(-0.28, 0.28)) / m
        k = rnd.uniform(0.86, 1.08)
        out.append((rx * k * math.cos(a), ry * k * math.sin(a)))
    return out


def stone(key, cx, cy, sec, top, tilt=(0.0, 0.0), mat='stone', deep=0.42, dens=1.0, tone=0.5):
    """A broken block of limestone: flat-faced, its top a tilted plane with a narrow bevel, going deep into the ground (the seat may
    lift the shack). sec: its outline (LOD0's corners; a coarser level keeps a subset of them, so it never stands outside)."""
    if K.LOD >= 2 and len(sec) >= 6:
        sec = sec[::2]
    ax = (math.cos(tilt[0]), math.sin(tilt[0]), 0.0)
    x, y = rot_about((1, 0, 0), ax, tilt[1]), rot_about((0, 1, 0), ax, tilt[1])
    z = cross(x, y)
    c = (cx, cy, top)
    rings = [ring((cx, cy, top - deep), (1, 0, 0), (0, 1, 0), 1.04), ring(sub(c, mul(z, 0.07)), x, y, 1.0)]
    if K.LOD < 1:
        rings.append(ring(sub(c, mul(z, 0.018)), x, y, 0.95))
    rings.append(ring(c, x, y, 0.84))
    K.sweep(key, sec, rings, mat, cap0=False, dens=dens, sharp=28, tone=tone)


def corrugated(key, o, eu, ew, en, lu, lw, mat, pitch=0.076, amp=0.010, dens=1.0, tone=0.0, thick=0.0018, sag=None):
    """A corrugated sheet from o: lu along eu, lw along ew, its face toward en; the waves run across w. sag(u, w): a dent."""
    nwav = lw / pitch
    cuts = max(1, int(round(nwav * N(4, 3, 0.01, 0.01))))
    a = amp if K.LOD < 2 else 0.0
    nu = N(2, 1, 1, 1)

    def pt(u, w):
        d = a * math.sin(TAU * w * nwav) + (sag(u, w) if sag and K.LOD < 2 else 0.0)
        return add(add(add(o, mul(eu, lu * u)), mul(ew, lw * w)), mul(en, d))
    K.sheet(key, pt, nu, cuts, thick if K.LOD < 2 else 0.0, mat, (lu, lw), dens=dens, tone=tone)


def spans(a, b, holes, width, rnd):
    """Boards across [a, b] with their edges on the holes' edges: [(lo, hi, hole or None)]."""
    cuts = [a]
    for h in holes:
        cuts += [h[0], h[1]]
    cuts.append(b)
    out = []
    for i in range(len(cuts) - 1):
        lo, hi = cuts[i], cuts[i + 1]
        hole = holes[(i - 1) // 2] if i % 2 == 1 else None
        n = max(1, int(round((hi - lo) / width)))
        edges = [lo + (hi - lo) * k / n for k in range(n + 1)]
        for k in range(1, n):
            edges[k] += rnd.uniform(-0.02, 0.02)
        out += [(edges[k], edges[k + 1], hole) for k in range(n)]
    return out


# ---------------------------------------------------------------- the walls
def wall(side, rnd):
    """One wall's boards, battens, studs and plates. side: W, E, N, S. Its axis s runs along the wall (y for W/E, x for N/S)."""
    if side in 'WE':
        sx = -1 if side == 'W' else 1
        a, b = -HY, HY
        holes = [(DOOR[0] - LINING, DOOR[1] + LINING, DOOR[2], DOOR[3] + LINING), (WINDOW[0] - LINING, WINDOW[1] + LINING, WINDOW[2] - LINING, WINDOW[3] + LINING)] if side == 'W' else []
        holes.sort()
        top = (lambda s: EAVE_W) if side == 'W' else (lambda s: EAVE_E)

        def P3(s, d, z):          # s along the wall, d inward from the wall line (positive in), z up
            return (sx * (HX - d), s, z)
    else:
        sy = 1 if side == 'N' else -1
        a, b = -HX + BOARD_T, HX - BOARD_T
        holes = [(BACK[0] - LINING, BACK[1] + LINING, BACK[2], BACK[3] + LINING)] if side == 'S' else []
        top = top_at

        def P3(s, d, z):
            return (s, sy * (HY - d), z)
    pre = 'wall%s' % side
    if K.LOD >= 3:
        # far off: one slab per wall, the openings dark holes left out
        lo, hi = P3(a, 0, SILL0), P3(b, WALL_IN, max(top(a), top(b)) if side in 'NS' else roof_at(sx * HX) - 0.009)
        blk('%s_b0' % pre, tuple(min(lo[i], hi[i]) for i in range(3)), tuple(max(lo[i], hi[i]) for i in range(3)), 'board', 0.0, dens=0.5)   # (on a board's own texels)
        return
    boards = spans(a, b, holes, 0.23, rnd)

    def board(key, s0, s1, z0, z1, d0, d1, mat='board', cham=0.003, tone=None, dens=1.0):
        p0, p1 = P3(s0, d0, z0), P3(s1, d1, z1)
        lo = tuple(min(p0[i], p1[i]) for i in range(3))
        hi = tuple(max(p0[i], p1[i]) for i in range(3))
        blk(key, lo, hi, mat, cham if K.LOD == 0 else 0.0, dens=dens, tone=rnd.random() if tone is None else tone, vmax=1.2)
    for i, (s0, s1, hole) in enumerate(boards):
        gap = 0.004 if K.LOD == 0 else 0.0
        zt = top((s0 + s1) / 2) - 0.004 * rnd.random()
        zb = SILL0 - 0.03 + 0.02 * rnd.random()
        if hole:
            if hole[2] > zb + 0.05:
                board('%s_b%dlo' % (pre, i), s0 + gap, s1 - gap, zb, hole[2] - 0.035, 0, BOARD_T)
            board('%s_b%dhi' % (pre, i), s0 + gap, s1 - gap, hole[3] + 0.06, zt, 0, BOARD_T)
        else:
            board('%s_b%d' % (pre, i), s0 + gap, s1 - gap, zb, zt, 0, BOARD_T)
    # battens over the joints (not across an opening)
    if K.LOD < 2:
        for i in range(len(boards) - 1):
            s = boards[i][1]
            h = boards[i][2] or boards[i + 1][2]
            zt = top(s) - 0.02
            if h and h[0] - 0.01 <= s <= h[1] + 0.01:
                continue
            board('%s_t%d' % (pre, i), s - 0.032, s + 0.032, SILL0 - 0.02, zt, -BATTEN_T, 0, cham=0.0, dens=0.9)
    # inside: corner and opening studs, a girt at mid height, the top plate, the sill beam
    studs = [a + 0.045 + (BOARD_T if side in 'NS' else 0), b - 0.045 - (BOARD_T if side in 'NS' else 0)]
    if side in 'WE':
        studs = [a + 0.045 + STUD, b - 0.045 - STUD]
    for h in holes:
        studs += [h[0] - 0.025, h[1] + 0.025]
    if not holes:
        studs.append((a + b) / 2)
    for j, s in enumerate(sorted(studs)):
        board('%s_s%d' % (pre, j), s - 0.025, s + 0.025, FLOOR, top(s) - 0.10, BOARD_T, WALL_IN, mat='wood', dens=0.6, tone=0.5)
    zt0, zt1 = top(a) - 0.10, top(b) - 0.10
    if K.LOD < 2:
        # the girt: along the wall, cut at the openings
        cuts = [a + 0.09] + [v for h in holes for v in (h[0] - 0.05, h[1] + 0.05)] + [b - 0.09]
        for j in range(0, len(cuts) - 1, 2):
            board('%s_g%d' % (pre, j), cuts[j], cuts[j + 1], FLOOR + 0.98, FLOOR + 1.07, BOARD_T, BOARD_T + 0.05, mat='wood', dens=0.6, tone=0.6)
    # the top plate (follows the slope on the side walls)
    pa, pb = P3(a + 0.02, BOARD_T + STUD / 2, zt0 + 0.05), P3(b - 0.02, BOARD_T + STUD / 2, zt1 + 0.05)
    if side in 'NS':
        K.bar('%s_plate' % pre, pa, pb, K.sec_rect(STUD, 0.10, 0.004 if K.LOD == 0 else 0.0), 'wood', ref=UP, dens=0.6, tone=0.4, cap0=K.LOD < 2, cap1=K.LOD < 2)
    else:
        board('%s_plate' % pre, a + 0.02, b - 0.02, zt0, zt0 + 0.10, BOARD_T, WALL_IN, mat='wood', dens=0.6, tone=0.4)
    # blocking between the rafters over the top plate (west and east): the roof sheet closed down onto the wall, no light through
    if side in 'WE':
        ys = [-HY + 0.04 + (2 * HY - 0.08) * i / 6 for i in range(7)]
        zt = roof_at(sx * HX) - 0.009                       # just under the sheet's troughs
        for j in range(6):
            board('%s_blk%d' % (pre, j), ys[j] + 0.025, ys[j + 1] - 0.025, top(0) - 0.012, zt, -BATTEN_T, BOARD_T + 0.02, dens=0.8)
        for j, (s0, s1) in enumerate(((-HY - BATTEN_T, ys[0] - 0.025), (ys[6] + 0.025, HY + BATTEN_T))):
            board('%s_blke%d' % (pre, j), s0, s1, top(0) - 0.012, zt, -BATTEN_T, BOARD_T + 0.02, dens=0.8)
    # the sill beam on the stones
    board('%s_sill' % pre, a + 0.01, b - 0.01, SILL0, FLOOR - 0.025, BOARD_T, BOARD_T + 0.12, mat='wood', dens=0.7, tone=0.9)


def openings(rnd):
    """Linings, casings, sills and heads of the three openings (in the Walls part)."""
    d1 = WALL_IN + 0.004
    # the front door, west wall: the linings are the inner edge the pencil count is on
    y0, y1, z0, z1 = DOOR
    x_out, x_in = -HX - BATTEN_T - 0.005, -HX + d1
    blk('dlinS', (x_out, y0 - LINING, z0), (x_in, y0, z1 + LINING), 'board', 0.003, dens=1.4, tone=0.2)        # the tally's jamb
    blk('dlinN', (x_out, y1, z0), (x_in, y1 + LINING, z1 + LINING), 'board', 0.003, dens=1.2, tone=0.3)
    blk('dlinH', (x_out, y0 - LINING, z1), (x_in, y1 + LINING, z1 + LINING), 'board', 0.003, dens=1.0, tone=0.3)
    blk('dthresh', (x_out - 0.03, y0, FLOOR - 0.03), (x_in, y1, FLOOR + 0.004), 'wood', 0.004, dens=1.0, tone=0.9)
    c0 = x_out - 0.022
    blk('dcasS', (c0, y0 - LINING - 0.10, z0 - 0.02), (x_out, y0 - LINING + 0.005, z1 + 0.10), 'board', 0.004, dens=1.0)
    blk('dcasN', (c0, y1 + LINING - 0.005, z0 - 0.02), (x_out, y1 + LINING + 0.10, z1 + 0.10), 'board', 0.004, dens=1.0)
    blk('dcasH', (c0 - 0.004, y0 - LINING - 0.16, z1 + LINING), (x_out, y1 + LINING + 0.16, z1 + LINING + 0.14), 'board', 0.004, dens=1.0, tone=0.7)
    # the window, west wall
    y0, y1, z0, z1 = WINDOW
    blk('wlinS', (x_out, y0 - LINING, z0 - LINING), (x_in, y0, z1 + LINING), 'board', 0.003, dens=1.0)
    blk('wlinN', (x_out, y1, z0 - LINING), (x_in, y1 + LINING, z1 + LINING), 'board', 0.003, dens=1.0)
    blk('wlinH', (x_out, y0, z1), (x_in, y1, z1 + LINING), 'board', 0.003, dens=1.0)
    blk('wlinB', (x_out, y0, z0 - LINING), (x_in, y1, z0), 'board', 0.003, dens=1.0)
    blk('wsill', (c0 - 0.05, y0 - 0.14, z0 - LINING - 0.035), (x_out, y1 + 0.14, z0 - LINING), 'board', 0.004, dens=1.0, tone=0.8)
    blk('wcasS', (c0, y0 - LINING - 0.09, z0 - LINING), (x_out, y0 - LINING + 0.005, z1 + LINING), 'board', 0.004, dens=1.0)
    blk('wcasN', (c0, y1 + LINING - 0.005, z0 - LINING), (x_out, y1 + LINING + 0.09, z1 + LINING), 'board', 0.004, dens=1.0)
    blk('wcasH', (c0 - 0.004, y0 - 0.15, z1 + LINING), (x_out, y1 + 0.15, z1 + LINING + 0.12), 'board', 0.004, dens=1.0, tone=0.7)
    # the back door, south wall
    x0, x1, z0, z1 = BACK
    yo, yi = -HY - BATTEN_T - 0.005, -HY + WALL_IN + 0.004
    blk('blinW', (x0 - LINING, yo, z0), (x0, yi, z1 + LINING), 'board', 0.003, dens=1.0)
    blk('blinE', (x1, yo, z0), (x1 + LINING, yi, z1 + LINING), 'board', 0.003, dens=1.0)
    blk('blinH', (x0 - LINING, yo, z1), (x1 + LINING, yi, z1 + LINING), 'board', 0.003, dens=1.0)
    blk('bthresh', (x0, yo - 0.03, FLOOR - 0.03), (x1, yi, FLOOR + 0.004), 'wood', 0.004, dens=1.0, tone=0.9)
    c1 = yo - 0.022
    blk('bcasW', (x0 - LINING - 0.09, c1, z0 - 0.02), (x0 - LINING + 0.005, yo, z1 + 0.08), 'board', 0.004, dens=1.0)
    blk('bcasE', (x1 + LINING - 0.005, c1, z0 - 0.02), (x1 + LINING + 0.09, yo, z1 + 0.08), 'board', 0.004, dens=1.0)
    # the four outside corner boards
    for i, (sx, sy) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1))):
        cx, cy = sx * (HX + BATTEN_T), sy * (HY + BATTEN_T)
        zt = top_at(sx * HX) - 0.03
        blk('corner%d' % i, (min(cx, cx - sx * 0.11), min(cy, cy - sy * 0.022), SILL0 - 0.03), (max(cx, cx - sx * 0.11), max(cy, cy - sy * 0.022), zt), 'board', 0.003, dens=0.8, tone=rnd.random())
    # the calendar's nail
    if K.LOD == 0:
        K.tube('calnail', [(CAL_NAIL[0], HY - WALL_IN + 0.005, CAL_NAIL[2] + 0.012), (CAL_NAIL[0], HY - WALL_IN - 0.02, CAL_NAIL[2] + 0.010)], 0.0025, 5, 'cast', ref=UP, cap0=False, dens=1.0, tone=1.0)


def build_walls():
    K.target(P['Walls'])
    rnd = random.Random(31)
    for side in 'WENS':
        wall(side, rnd)
    if K.LOD < 3:
        openings(rnd)


def build_floor():
    K.target(P['Floor'])
    rnd = random.Random(7)
    x0, x1 = -HX + WALL_IN - 0.005, HX - WALL_IN + 0.005
    y0, y1 = -HY + WALL_IN - 0.005, HY - WALL_IN + 0.005
    if K.LOD >= 2:
        blk('fb0', (x0, y0, FLOOR - 0.028), (x1, y1, FLOOR), 'wood', 0.0, dens=0.5)
        return
    # (the joists under the boards are never seen: the sill beams hide them; not drawn)
    # boards east-west, a little uneven in width and height; one short board by the stove is newer
    y = y0
    i = 0
    while y < y1 - 0.02:
        w = min(rnd.uniform(0.135, 0.175), y1 - y)
        dz = rnd.uniform(-0.003, 0.002) if K.LOD == 0 else 0.0
        if i == 3:
            blk('fb%da' % i, (x0, y + 0.002, FLOOR - 0.025 + dz), (-0.4, y + w - 0.002, FLOOR + dz), 'wood', 0.003, dens=1.0, tone=rnd.random())
            blk('fb%db' % i, (-0.4 + 0.004, y + 0.002, FLOOR - 0.025), (x1, y + w - 0.002, FLOOR - 0.001), 'wood', 0.003, dens=1.0, tone=0.0)
        else:
            blk('fb3a' if i == 3 else 'fb%d' % i, (x0, y + 0.002, FLOOR - 0.025 + dz), (x1, y + w - 0.002, FLOOR + dz), 'wood', 0.003 if K.LOD == 0 else 0.0, dens=1.0, tone=rnd.random())
        y += w
        i += 1


def build_roof():
    K.target(P['Roof'])
    rnd = random.Random(3)
    xa, xb = -HX - ROOF_OVER[0], HX + ROOF_OVER[1]
    ya, yb = -HY - ROOF_OVER[2], HY + ROOF_OVER[2]
    slope = (EAVE_E - EAVE_W) / (2 * HX)
    eu = unit((1, 0, slope))
    L = (xb - xa) * math.sqrt(1 + slope * slope)
    en = unit((-slope, 0, 1))
    if K.LOD >= 3:
        o = (xa, ya, roof_at(xa))
        K.sheet('sheet1', lambda u, w: add(add(o, mul(eu, L * u)), (0, (yb - ya) * w, 0)), 1, 1, 0.03, 'tin', (L, yb - ya), dens=0.5)
        return
    # rafters, west to east, their square ends out under both eaves (the front's row of rafter tails)
    nr = 7
    for i in range(nr):
        y = -HY + 0.04 + (2 * HY - 0.08) * i / (nr - 1)
        a, b = (xa + 0.04, y, top_at(xa + 0.04) + 0.05), (xb - 0.04, y, top_at(xb - 0.04) + 0.05)
        K.bar('rafter%d' % i, a, b, K.sec_rect(0.05, 0.10, 0.004 if K.LOD == 0 else 0.0), 'wood', ref=UP, dens=0.6, tone=rnd.random(), cap0=K.LOD < 2, cap1=K.LOD < 2, vmax=1.4)
    # purlins across the rafters
    if K.LOD < 2:
        for j, x in enumerate((xa + 0.10, -1.1, 0.4, 1.7, xb - 0.10)):
            blk('purlin%d' % j, (x - 0.03, ya + 0.03, top_at(x) + 0.10), (x + 0.03, yb - 0.03, top_at(x) + 0.15), 'wood', 0.003, dens=0.5, tone=0.6)
    # verge boards along the slope, north and south, over the gap between the wall tops and the sheet
    for s in (-1, 1):
        y = s * (HY + BATTEN_T + 0.012)
        a, b = (xa + 0.02, y, top_at(xa) + 0.07), (xb - 0.02, y, top_at(xb) + 0.07)
        K.bar('verge%d' % s, a, b, K.sec_rect(0.024, 0.16, 0.004 if K.LOD == 0 else 0.0), 'board', ref=UP, dens=0.8, tone=0.5, cap0=K.LOD < 2, cap1=K.LOD < 2, vmax=1.4)
    # three corrugated sheets, lapped; one of them lifted a little at its eave, one dented where something fell on it
    w = (yb - ya) / 3 + 0.05
    for i in range(3):
        y0 = ya + i * (w - 0.075)
        o = (xa, y0, roof_at(xa) + 0.003 * i)
        sag = (lambda u, ww: 0.035 * max(0.0, u - 0.85) / 0.15 * (0.5 - 0.5 * math.cos(TAU * ww))) if i == 2 else \
              (lambda u, ww: -0.018 * math.exp(-((u - 0.42) ** 2 + (ww - 0.6) ** 2) / 0.01)) if i == 1 else None
        corrugated('sheet%d' % i, o, eu, (0, 1, 0), en, L, w, 'tin', dens=0.9, tone=0.3 + 0.3 * i, sag=sag)
    if K.LOD == 0:
        # nail heads in rows on the purlins
        for x in (xa + 0.10, xb - 0.10):
            for k in range(12):
                y = ya + 0.08 + (yb - ya - 0.16) * k / 11
                z = roof_at(x) + 0.012
                K.bolt('nail', (x, y, z), en, 0.008, 0.004, 'cast', segs=4, tone=1.0)


STONE_RND = random.Random(17)


def _stone_course():
    """The foundation course, laid once (every level builds the same stones): broken limestone 15 to 35 cm across, of uneven
    sizes, a few tilted; the ones the sill rests on reach up to it, smaller ones between them sit lower, a few loose ones lie about."""
    rnd = STONE_RND
    out = []
    sides = (((-HX + 0.06, -HY + 0.06), (HX - 0.06, -HY + 0.06)), ((HX - 0.06, -HY + 0.06), (HX - 0.06, HY - 0.06)),
             ((HX - 0.06, HY - 0.06), (-HX + 0.06, HY - 0.06)), ((-HX + 0.06, HY - 0.06), (-HX + 0.06, -HY + 0.06)))
    for (x0, y0), (x1, y1) in sides:
        L = math.hypot(x1 - x0, y1 - y0)
        along = abs(x1 - x0) > abs(y1 - y0)
        ux, uy = (x1 - x0) / L, (y1 - y0) / L
        t = 0.0
        first = True
        while t < L - 0.12:
            size = rnd.uniform(0.30, 0.36) if first else rnd.choice((rnd.uniform(0.15, 0.22), rnd.uniform(0.22, 0.30), rnd.uniform(0.26, 0.35)))
            across = min(0.30, size * rnd.uniform(0.70, 1.0)) if size > 0.2 else size * rnd.uniform(0.8, 1.1)
            c = t + size / 2 if not first else 0.0
            x, y = x0 + ux * c, y0 + uy * c
            off = rnd.uniform(-0.01, 0.07)                                  # in and out of the wall line (+ out)
            x, y = x + uy * off, y - ux * off
            bear = size >= 0.22 or first
            top = SILL0 + 0.004 - (rnd.uniform(0.0, 0.015) if bear else rnd.uniform(0.03, 0.06))
            tilt = (rnd.uniform(0, TAU), math.radians(rnd.uniform(0, 4) if bear else rnd.uniform(6, 17)))
            rx, ry = (size / 2, across / 2) if along else (across / 2, size / 2)
            out.append((x, y, rock_outline(rnd, rx, ry), top, tilt, 0.42, rnd.random()))
            t = c + size / 2 + rnd.uniform(-0.03, 0.03) if not first else size / 2 + rnd.uniform(0.0, 0.03)
            first = False
    # a few broken off and lying about, half sunk
    for x, y, size in ((-2.95, -0.55, 0.22), (2.85, 1.25, 0.26), (1.9, -2.30, 0.18), (-1.6, 2.32, 0.20), (2.75, -0.9, 0.15)):
        out.append((x, y, rock_outline(rnd, size / 2, size * rnd.uniform(0.32, 0.45)), rnd.uniform(0.03, 0.07),
                    (rnd.uniform(0, TAU), math.radians(rnd.uniform(5, 20))), 0.14, rnd.random()))
    return out


STONE_COURSE = _stone_course()
BARREL_STONE = rock_outline(random.Random(19), 0.36, 0.33)
STEP_STONE = rock_outline(random.Random(23), 0.30, 0.46)


def build_stones():
    K.target(P['Stones'])
    for i, (x, y, sec, top, tilt, deep, tone) in enumerate(STONE_COURSE):
        stone('st%d' % i, x, y, sec, top, tilt, deep=deep, dens=0.9, tone=tone)
    # the flat stone the barrel stands on
    stone('stb', BARREL[0], BARREL[1], BARREL_STONE, 0.045, (0.6, math.radians(2.5)), deep=0.30, dens=0.8, tone=0.3)


def build_step():
    K.target(P['Step'])
    stone('step', STEP[0], STEP[1], STEP_STONE, STEP_TOP, (0.0, 0.0), deep=0.50, dens=1.2, tone=0.6)


def leaf(key0, hinge, along, width, z0, height, out, rnd, ledges=2):
    """A plank door: planks side by side away from the hinge, a Z of ledges on the inside, two strap hinges and a latch outside."""
    out_ = mul(out, 1.0)
    hinge = (hinge[0], hinge[1], 0.0)
    n = 5
    for i in range(n):
        s0, s1 = width * i / n + 0.002, width * (i + 1) / n - 0.002
        a = add(add(hinge, mul(along, s0)), (0, 0, z0 + rnd.uniform(0, 0.012)))
        b = add(add(hinge, mul(along, s1)), (0, 0, z0 + height - rnd.uniform(0, 0.015)))
        p0 = add(a, mul(out_, -0.004))
        p1 = add(b, mul(out_, -0.029))
        blk('%s_p%d' % (key0, i), tuple(min(p0[k], p1[k]) for k in range(3)), tuple(max(p0[k], p1[k]) for k in range(3)), 'board', 0.003 if K.LOD == 0 else 0.0, dens=1.2, tone=rnd.random())
    if K.LOD >= 2:
        return
    zs = [z0 + 0.25, z0 + height - 0.25] if ledges == 2 else [z0 + 0.3]
    for j, z in enumerate(zs):
        a = add(add(hinge, mul(along, 0.04)), (0, 0, z - 0.06))
        b = add(add(hinge, mul(along, width - 0.04)), (0, 0, z + 0.06))
        p0, p1 = add(a, mul(out_, -0.029)), add(b, mul(out_, -0.054))
        blk('%s_l%d' % (key0, j), tuple(min(p0[k], p1[k]) for k in range(3)), tuple(max(p0[k], p1[k]) for k in range(3)), 'board', 0.004 if K.LOD == 0 else 0.0, dens=1.0, tone=0.4)
    # the brace between the ledges, falling toward the hinge
    a = add(add(add(hinge, mul(along, width - 0.10)), (0, 0, zs[0] + 0.07)), mul(out_, -0.041))
    b = add(add(add(hinge, mul(along, 0.10)), (0, 0, zs[-1] - 0.07)), mul(out_, -0.041))
    K.bar('%s_brace' % key0, a, b, K.sec_rect(0.09, 0.024, 0.003 if K.LOD == 0 else 0.0), 'board', ref=out_, dens=1.0, tone=0.5)
    # strap hinges and a rim latch with its bolt on the outside face
    for j, z in enumerate(zs):
        p0 = add(add(hinge, mul(along, -0.01)), (0, 0, z))
        p1 = add(add(hinge, mul(along, 0.42)), (0, 0, z))
        K.bar('%s_h%d' % (key0, j), add(p0, mul(out_, 0.002)), add(p1, mul(out_, 0.002)), K.sec_rect(0.035, 0.004), 'cast', ref=out_, dens=1.2, tone=1.0, cap0=True, cap1=True)
        if K.LOD == 0:
            for q in range(3):
                K.bolt('%s_hb' % key0, add(add(p0, mul(along, 0.08 + 0.13 * q)), mul(out_, 0.004)), out_, 0.008, 0.004, 'cast', segs=5, tone=1.0)
    lz = z0 + 1.0
    lp = add(add(hinge, mul(along, width - 0.13)), (0, 0, lz))
    la, lb = add(lp, add(mul(along, -0.05), (0, 0, -0.045))), add(add(lp, add(mul(along, 0.05), (0, 0, 0.045))), mul(out_, 0.02))
    blk('%s_latch' % key0, tuple(min(a_, b_) for a_, b_ in zip(la, lb)), tuple(max(a_, b_) for a_, b_ in zip(la, lb)), 'cast', 0.002, dens=1.3, tone=1.0)
    K.tube('%s_bolt' % key0, [add(add(lp, mul(out_, 0.028)), mul(along, -0.12)), add(add(lp, mul(out_, 0.028)), mul(along, 0.07))], 0.008, N(8, 6), 'cast', ref=UP, dens=1.2, tone=1.0)
    K.tube('%s_knob' % key0, [add(add(lp, mul(out_, 0.028)), mul(along, -0.10)), add(add(lp, mul(out_, 0.065)), mul(along, -0.10))], 0.007, N(6, 5), 'cast', ref=UP, dens=1.2, tone=1.0)


def build_door():
    K.target(P['Door'])
    rnd = random.Random(41)
    # closed: from the hinge south over the opening, its outside face toward the west
    width = DOOR_HINGE[1] - (DOOR[0] - 0.05)
    leaf('door', DOOR_HINGE, (0, -1, 0), width, DOOR_HINGE[2] + 0.01, DOOR[3] + 0.06 - DOOR_HINGE[2], (-1, 0, 0), rnd)


def build_back():
    K.target(P['BackDoor'])
    rnd = random.Random(43)
    width = BACK_HINGE[0] - (BACK[0] - 0.05)
    leaf('back', BACK_HINGE, (-1, 0, 0), width, BACK_HINGE[2] + 0.01, BACK[3] + 0.05 - BACK_HINGE[2], (0, -1, 0), rnd, ledges=2)


def build_sash():
    K.target(P['Sash'])
    y0, y1, z0, z1 = WINDOW
    x = -HX + 0.05
    t = 0.045
    c = 0.004 if K.LOD == 0 else 0.0
    blk('sashS', (x - 0.025, y0, z0), (x + 0.025, y0 + t, z1), 'board', c, dens=1.6, tone=0.5)
    blk('sashN', (x - 0.025, y1 - t, z0), (x + 0.025, y1, z1), 'board', c, dens=1.6, tone=0.5)
    blk('sashT', (x - 0.025, y0 + t, z1 - t), (x + 0.025, y1 - t, z1), 'board', c, dens=1.6, tone=0.5)
    blk('sashB', (x - 0.025, y0 + t, z0), (x + 0.025, y1 - t, z0 + t + 0.01), 'board', c, dens=1.6, tone=0.7)
    if K.LOD < 2:
        ym, zm = (y0 + y1) / 2, (z0 + z1) / 2
        blk('munV', (x - 0.012, ym - 0.012, z0 + t), (x + 0.012, ym + 0.012, z1 - t), 'board', 0.002, dens=1.6, tone=0.6)
        blk('munH', (x - 0.012, y0 + t, zm - 0.012), (x + 0.012, y1 - t, zm + 0.012), 'board', 0.002, dens=1.6, tone=0.6)


def build_glass():
    K.target(P['Glass'])
    y0, y1, z0, z1 = WINDOW
    x = -HX + 0.05
    t = 0.045
    ym, zm = (y0 + y1) / 2, (z0 + z1) / 2
    for i, (a, b) in enumerate(((y0 + t, ym), (ym, y1 - t))):
        for j, (c, d) in enumerate(((z0 + t + 0.01, zm), (zm, z1 - t))):
            K.sheet('pane%d%d' % (i, j), lambda u, w, a=a, b=b, c=c, d=d: (x, b - (b - a) * u, c + (d - c) * w), 1, 1, 0.0, 'glass', (b - a, d - c), back=False)


def build_stove():
    K.target(P['Stove'])
    rnd = random.Random(5)
    cx, cy = STOVE
    w, d, h = 0.50, 0.42, 0.50
    leg = 0.16
    zb = FLOOR + leg
    # the sheet it stands on
    blk('hearth', (cx - 0.42, cy - 0.30, FLOOR), (cx + 0.42, cy + 0.42, FLOOR + 0.006), 'galv', 0.002, dens=0.6, tone=0.8)
    for sx in (-1, 1):
        for sy in (-1, 1):
            p = (cx + sx * (w / 2 - 0.05), cy + sy * (d / 2 - 0.05))
            K.revolve('leg', [(0.035, FLOOR + 0.006), (0.022, FLOOR + 0.05), (0.018, zb - 0.02), (0.028, zb)], place((p[0], p[1], 0), (1, 0, 0), (0, 1, 0), UP), N(8, 6, 4), 'cast', dens=1.2, tone=1.0)
    blk('body', (cx - w / 2, cy - d / 2, zb), (cx + w / 2, cy + d / 2, zb + h), 'cast', 0.012 if K.LOD == 0 else 0.0, dens=1.2, tone=0.6)
    blk('top', (cx - w / 2 - 0.03, cy - d / 2 - 0.03, zb + h), (cx + w / 2 + 0.03, cy + d / 2 + 0.03, zb + h + 0.025), 'cast', 0.006 if K.LOD == 0 else 0.0, dens=1.2, tone=0.9)
    if K.LOD < 2:
        # the fire door on the front (north), its draught, a lid on top
        blk('door', (cx - 0.16, cy + d / 2, zb + 0.10), (cx + 0.16, cy + d / 2 + 0.018, zb + 0.38), 'cast', 0.004, dens=1.4, tone=1.0)
        K.revolve('draught', [(0.0, 0.0), (0.045, 0.0), (0.045, 0.01), (0.0, 0.012)], place((cx, cy + d / 2 + 0.018, zb + 0.24), (1, 0, 0), UP, (0, 1, 0)), N(12, 8), 'cast', dens=1.4, tone=1.0)
        K.tube('handle', [(cx + 0.11, cy + d / 2 + 0.02, zb + 0.24), (cx + 0.11, cy + d / 2 + 0.06, zb + 0.24), (cx + 0.18, cy + d / 2 + 0.06, zb + 0.24)], 0.007, 6, 'cast', ref=UP, dens=1.2, tone=1.0)
        K.revolve('lid', [(0.0, zb + h + 0.025), (0.09, zb + h + 0.025), (0.09, zb + h + 0.035), (0.0, zb + h + 0.04)], place((cx - 0.10, cy, 0), (1, 0, 0), (0, 1, 0), UP), N(14, 8), 'cast', dens=1.2, tone=1.0)
    # the pipe: up from the stove, through the south wall in a collar, an elbow, up past the eave to a cap
    r = 0.078
    yw = -HY
    zt = FLOOR + 1.66
    pts = [(cx + 0.10, cy, zb + h + 0.02), (cx + 0.10, cy, zt), (cx + 0.10, yw - 0.30, zt), (cx + 0.10, yw - 0.30, roof_at(cx) + 1.05)]
    K.tube('pipe', pts, r, N(14, 10, 6), 'cast', ref=(1, 0, 0), fillet=0.12, arc=N(5, 3, 1), dens=0.9, cap0=False, cap1=False, vmax=1.0, tone=0.8)
    top = roof_at(cx) + 1.05
    K.revolve('cap', [(0.0, top + 0.15), (0.17, top + 0.08), (0.16, top + 0.065), (0.08, top + 0.09), (0.08, top + 0.07)], place((cx + 0.10, yw - 0.30, 0), (1, 0, 0), (0, 1, 0), UP), N(16, 10, 6), 'cast', dens=1.0, tone=1.0)
    if K.LOD < 2:
        for k in range(3):
            K.tube('capleg%d' % k, [(cx + 0.10 + 0.08 * math.cos(TAU * k / 3), yw - 0.30 + 0.08 * math.sin(TAU * k / 3), top - 0.01),
                                    (cx + 0.10 + 0.08 * math.cos(TAU * k / 3), yw - 0.30 + 0.08 * math.sin(TAU * k / 3), top + 0.08)], 0.005, 4, 'cast', dens=1.0, cap0=False, cap1=False)
        # the collar plate on the wall, outside and in, with its bolts; a seam band on the pipe
        for side, y in (('o', yw - BATTEN_T - 0.006), ('i', yw + WALL_IN + 0.003)):
            blk('collar' + side, (cx + 0.10 - 0.17, y - 0.004, zt - 0.17), (cx + 0.10 + 0.17, y + 0.004, zt + 0.17), 'cast', 0.002, dens=1.2, tone=1.0)
        K.revolve('ring', [(r, -0.02), (r + 0.03, -0.012), (r + 0.03, 0.0), (r, 0.004)], place((cx + 0.10, yw - BATTEN_T - 0.01, zt), (1, 0, 0), UP, (0, -1, 0)), N(16, 10), 'cast', dens=1.2, tone=1.0)
        if K.LOD == 0:
            for qx in (-1, 1):
                for qz in (-1, 1):
                    K.bolt('cbolt', (cx + 0.10 + qx * 0.14, yw - BATTEN_T - 0.01, zt + qz * 0.14), (0, -1, 0), 0.011, 0.008, 'cast', tone=1.0)
            for z in (FLOOR + 1.15, top - 0.40):
                K.revolve('band', [(r, z - 0.012), (r + 0.004, z - 0.01), (r + 0.004, z + 0.01), (r, z + 0.012)], place((cx + 0.10, cy if z < zt else yw - 0.30, 0), (1, 0, 0), (0, 1, 0), UP), 14, 'cast', dens=1.0, tone=1.0)


def build_cot():
    K.target(P['Cot'])
    x0, x1, y0, y1 = COT
    zr = FLOOR + 0.42
    r = 0.014 * N(1, 1, 1.5)
    n = N(8, 6, 4)
    # the head and the foot: a loop of pipe each, legs down to the floor, two uprights
    for i, x in enumerate((x0, x1)):
        hh = 0.86 if i == 0 else 0.68
        K.tube('end%d' % i, [(x, y0, FLOOR + 0.005), (x, y0, FLOOR + hh), (x, y1, FLOOR + hh), (x, y1, FLOOR + 0.005)], r * 1.2, n, 'cast', ref=(1, 0, 0), fillet=0.07, arc=N(4, 2, 1), dens=1.0, cap0=False, cap1=False, tone=0.6)
        if K.LOD < 2:
            for k in range(1, 4):
                y = y0 + (y1 - y0) * k / 4
                K.tube('rod%d_%d' % (i, k), [(x, y, zr), (x, y, FLOOR + hh - 0.02)], r * 0.6, N(6, 4), 'cast', dens=1.0, cap0=False, cap1=False, tone=0.7)
    for j, y in enumerate((y0, y1)):
        K.tube('side%d' % j, [(x0, y, zr), (x1, y, zr)], r, n, 'cast', ref=UP, dens=1.0, cap0=False, cap1=False, tone=0.5)
    # the spring: flat straps across, a few broken and hanging
    if K.LOD < 2:
        rnd = random.Random(9)
        for k in range(9):
            x = x0 + 0.12 + (x1 - x0 - 0.24) * k / 8
            sagz = 0.05 + rnd.uniform(0, 0.03)
            if k == 6:
                K.bar('strapb', (x, y0 + 0.01, zr - 0.005), (x + 0.03, y0 + 0.30, zr - 0.20), K.sec_rect(0.03, 0.003), 'cast', ref=UP, dens=1.0, tone=1.0)
                continue
            pts = [(x, y0 + 0.01, zr - 0.005), (x, (y0 + y1) / 2, zr - sagz), (x, y1 - 0.01, zr - 0.005)]
            K.sweep('strap%d' % k, K.sec_rect(0.03, 0.003), K.rings_path(pts, UP), 'cast', cap0=False, cap1=False, dens=1.0, tone=0.8)


def build_table():
    K.target(P['Table'])
    rnd = random.Random(13)
    x0, x1, y0, y1 = TABLE
    c = 0.004 if K.LOD == 0 else 0.0
    n = N(4, 4, 1)
    for i in range(n):
        a, b = x0 + (x1 - x0) * i / n + 0.002, x0 + (x1 - x0) * (i + 1) / n - 0.002
        blk('top%d' % i, (a, y0, TABLE_TOP - 0.032), (b, y1, TABLE_TOP), 'wood', c, dens=1.2, tone=rnd.random())
    for sx in (x0 + 0.05, x1 - 0.05):
        for sy in (y0 + 0.05, y1 - 0.05):
            blk('leg', (sx - 0.025, sy - 0.025, FLOOR), (sx + 0.025, sy + 0.025, TABLE_TOP - 0.032), 'wood', c, dens=1.0, tone=0.6)
    if K.LOD < 2:
        for sy in (y0 + 0.05, y1 - 0.05):
            blk('apr', (x0 + 0.075, sy - 0.012, TABLE_TOP - 0.13), (x1 - 0.075, sy + 0.012, TABLE_TOP - 0.032), 'wood', c, dens=1.0, tone=0.6)
        for sx in (x0 + 0.05, x1 - 0.05):
            blk('apr', (sx - 0.012, y0 + 0.075, TABLE_TOP - 0.13), (sx + 0.012, y1 - 0.075, TABLE_TOP - 0.032), 'wood', c, dens=1.0, tone=0.6)
        # a crate for a seat, pushed under
        cx, cy = (x0 + x1) / 2 + 0.25, y1 + 0.05
        blk('crate', (cx - 0.20, cy - 0.15, FLOOR), (cx + 0.20, cy + 0.15, FLOOR + 0.36), 'wood', c, dens=0.8, tone=0.9)


def build_shelf():
    K.target(P['Shelf'])
    x = SHELF_X
    y0, y1 = SHELF_Y
    c = 0.003 if K.LOD == 0 else 0.0
    for i, z in enumerate(SHELF_Z):
        blk('board%d' % i, (x - 0.22, y0, z - 0.022), (x, y1, z), 'wood', c, dens=1.0, tone=0.5 + 0.3 * i)
        for y in (y0 + 0.12, y1 - 0.12):
            blk('bracket%d' % i, (x - 0.16, y - 0.012, z - 0.17), (x, y + 0.012, z - 0.022), 'wood', c, dens=1.0, tone=0.6)
    # on the top shelf: an enamel pot with its lid, two jars
    zt = SHELF_Z[1]
    K.revolve('pot', [(0.0, zt), (0.085, zt), (0.095, zt + 0.02), (0.095, zt + 0.11), (0.10, zt + 0.115), (0.0, zt + 0.12)], place((x - 0.11, 0.05, 0), (1, 0, 0), (0, 1, 0), UP), N(16, 10), 'galv', dens=1.2, tone=0.2)
    for k, y in enumerate((-0.35, -0.22)):
        K.revolve('jar%d' % k, [(0.0, zt), (0.04, zt), (0.042, zt + 0.10), (0.03, zt + 0.12), (0.032, zt + 0.135), (0.0, zt + 0.135)], place((x - 0.09, y, 0), (1, 0, 0), (0, 1, 0), UP), N(12, 8), 'cast', dens=1.2, tone=0.3)


def build_can():
    K.target(P['Can'])
    cx, cy, z = CAN_AT
    # the coffee can: plain, a rolled rim, the lid pressed down on what has gone solid in it
    prof = [(0.0, z), (0.062, z), (0.065, z + 0.006), (0.065, z + 0.03), (0.063, z + 0.034), (0.065, z + 0.038), (0.065, z + 0.125), (0.063, z + 0.129),
            (0.065, z + 0.133), (0.065, z + 0.155), (0.068, z + 0.158), (0.066, z + 0.163), (0.0, z + 0.16)]
    if K.LOD >= 1:
        prof = [(0.0, z), (0.065, z), (0.065, z + 0.155), (0.068, z + 0.16), (0.0, z + 0.16)]
    K.revolve('can', prof, place((cx, cy, 0), (1, 0, 0), (0, 1, 0), UP), N(14, 10), 'galv', dens=2.0, tone=0.7)


def _dented(bx, by, dents):
    """The point mapper of a revolve about (bx, by): the wall pushed in at each dent (angle, height, depth, size)."""
    def M(p):
        r = math.hypot(p[0], p[1])
        if r > 1e-6:
            th = math.atan2(p[1], p[0])
            k = 0.0
            for a0, z0, d, w in dents:
                da = math.atan2(math.sin(th - a0), math.cos(th - a0)) * r
                k += d * math.exp(-(da * da + (p[2] - z0) ** 2) / (w * w))
            s = max(0.0, r - k) / r
            return (bx + p[0] * s, by + p[1] * s, p[2])
        return (bx + p[0], by + p[1], p[2])
    return M


BARREL_DENTS = ((math.radians(160), 0.62, 0.022, 0.09), (math.radians(215), 0.25, 0.014, 0.07), (math.radians(95), 0.80, 0.010, 0.06))


def build_barrel():
    K.target(P['Barrel'])
    bx, by, r, h = BARREL
    z0 = 0.045
    if K.LOD >= 3:
        K.revolve('drum', [(0.0, z0), (r, z0), (r, z0 + h), (0.0, z0 + h)], place((bx, by, 0), (1, 0, 0), (0, 1, 0), UP), 8, 'galv', dens=0.5)
        return
    # a closed galvanized drum: the two rolling hoops, the chimes, the head with its two bungs, dents, rust low down and at the
    # chimes (the rust from its tone and the bake's crevices; no lime: it is not a trough), a tap low on the side
    M = _dented(bx, by, BARREL_DENTS if K.LOD < 2 else ())
    prof = [(0.0, z0 + 0.012), (r - 0.010, z0 + 0.012), (r - 0.004, z0 + 0.004), (r + 0.006, z0), (r + 0.008, z0 + 0.015), (r, z0 + 0.03)]
    for zz in (h * 0.33, h * 0.67):
        prof += [(r, z0 + zz - 0.02), (r + 0.012, z0 + zz - 0.008), (r + 0.012, z0 + zz + 0.008), (r, z0 + zz + 0.02)]
    prof += [(r, z0 + h - 0.03), (r + 0.008, z0 + h - 0.012), (r + 0.006, z0 + h), (r - 0.010, z0 + h), (r - 0.012, z0 + h - 0.014), (0.0, z0 + h - 0.014)]
    if K.LOD >= 2:
        prof = [(0.0, z0), (r, z0), (r, z0 + h), (r - 0.012, z0 + h), (0.0, z0 + h - 0.014)]
    K.revolve('drum', prof, M, N(28, 20, 12), 'galv', charts=4, dens=1.0, tone=0.75)
    if K.LOD < 2:
        # the bungs in the head
        for k, (a, rb) in enumerate(((0.5, 0.030), (0.5 + math.pi, 0.017))):
            q = (bx + (r - 0.11) * math.cos(a), by + (r - 0.11) * math.sin(a))
            K.revolve('bung%d' % k, [(rb, z0 + h - 0.014), (rb, z0 + h - 0.002), (rb * 0.8, z0 + h + 0.002), (0.0, z0 + h + 0.002)],
                      place((q[0], q[1], 0), (1, 0, 0), (0, 1, 0), UP), N(10, 6), 'cast', dens=1.2, tone=1.0)
        a = math.radians(-35)
        p = (bx + (r - 0.002) * math.cos(a), by + (r - 0.002) * math.sin(a), z0 + 0.12)
        e = (math.cos(a), math.sin(a), 0)
        K.revolve('tapnut', [(0.024, -0.003), (0.024, 0.016), (0.016, 0.022), (0.0, 0.022)], place(p, (0, 0, 1), cross(e, (0, 0, 1)), e), 6, 'cast', dens=1.2, tone=1.0)
        K.tube('tap', [add(p, mul(e, 0.02)), add(p, mul(e, 0.07)), add(add(p, mul(e, 0.07)), (0, 0, -0.045))], 0.010, 8, 'cast', fillet=0.015, arc=2, dens=1.2, cap0=False, tone=1.0)
        K.tube('tapkey', [add(add(p, mul(e, 0.05)), (0, 0, 0.0)), add(add(p, mul(e, 0.05)), (0, 0, 0.04))], 0.005, 5, 'cast', dens=1.2, tone=1.0)
        K.bar('tapbar', add(add(p, mul(e, 0.05)), add((0, 0, 0.045), mul(cross(e, (0, 0, 1)), -0.03))), add(add(p, mul(e, 0.05)), add((0, 0, 0.045), mul(cross(e, (0, 0, 1)), 0.03))),
              K.sec_rect(0.012, 0.006), 'cast', ref=UP, dens=1.2, tone=1.0)


def build_rail():
    K.target(P['Rail'])
    rnd = random.Random(29)
    x, y0, y1, zr = RAIL
    n = N(12, 8, 6)
    # two round posts, out of true, and a round pole (12 cm, knotty and not straight) lashed across their tops, its south end low
    lean = ((0.05, -0.03), (-0.035, 0.05))
    tops = []
    for i, y in enumerate((y0, y1)):
        sec = [(0.065 * (1 + rnd.uniform(-0.08, 0.08)) * math.cos(TAU * k / n), 0.065 * (1 + rnd.uniform(-0.08, 0.08)) * math.sin(TAU * k / n)) for k in range(n)]
        t = (x + lean[i][0], y + lean[i][1], zr + 0.14 - 0.03 * i)
        tops.append(t)
        K.sweep('post%d' % i, sec, [ring((x, y, -0.50), (1, 0, 0), (0, 1, 0)), ring(lerp3((x, y, -0.50), t, 0.55), (1, 0, 0), (0, 1, 0), 0.97), ring(t, (1, 0, 0), (0, 1, 0), 0.9)],
                 'wood', cap0=False, dens=0.9, tone=0.8, vmax=1.0, sharp=50)
    m = N(14, 10, 6)
    sec = [(0.060 * (1 + rnd.uniform(-0.05, 0.05)) * math.cos(TAU * k / m), 0.060 * (1 + rnd.uniform(-0.05, 0.05)) * math.sin(TAU * k / m)) for k in range(m)]
    za, zb = tops[0][2] - 0.19, tops[1][2] - 0.17
    xa, xb = tops[0][0] + 0.07, tops[1][0] + 0.07
    pts = [(xa - 0.01, y0 - 0.16, za - 0.012), (xa, y0, za), (0.5 * (xa + xb) + 0.035, 0.5 * (y0 + y1), 0.5 * (za + zb) - 0.03), (xb, y1, zb), (xb + 0.012, y1 + 0.14, zb + 0.01)]
    if K.LOD >= 2:
        pts = [pts[0], pts[2], pts[4]]
    rs = K.rings_path(pts, UP)
    rs = [(o, xx, yy, (sc[0] * (1.06 - 0.12 * k / (len(rs) - 1)), sc[1] * (1.06 - 0.12 * k / (len(rs) - 1)))) for k, (o, xx, yy, sc) in enumerate(rs)]
    K.sweep('pole', sec, rs, 'wood', dens=0.9, tone=0.4, vmax=1.0, sharp=50)
    if K.LOD < 2:
        # the tie ring on its staple, on the pole's west side
        c = (pts[2][0] - 0.07, (y0 + y1) / 2 - 0.25, 0.5 * (za + zb) - 0.10)
        mm = N(16, 10)
        K.tube('ring', [(c[0], c[1] + 0.065 * math.sin(TAU * k / mm), c[2] - 0.065 * math.cos(TAU * k / mm)) for k in range(mm + 1)], 0.007, 6, 'cast', ref=(1, 0, 0), cap0=False, cap1=False, dens=1.0, tone=1.0)
        K.tube('staple', [(c[0] + 0.005, c[1] - 0.03, c[2] + 0.07), (c[0] - 0.01, c[1], c[2] + 0.06), (c[0] + 0.005, c[1] + 0.03, c[2] + 0.07)], 0.006, 5, 'cast', ref=(1, 0, 0), dens=1.0, tone=1.0)


def lerp3(a, b, t):
    return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t)


def build_lamp():
    K.target(P['Lamp'])
    x, y, z = LAMP_AT
    zax = place((x, y, 0), (1, 0, 0), (0, 1, 0), UP)
    # a cold-blast lantern: the fuel font, the burner, the guard round the chimney, the top and the bail
    K.revolve('font', [(0.0, z), (0.075, z), (0.082, z + 0.012), (0.082, z + 0.05), (0.06, z + 0.07), (0.035, z + 0.075)], zax, N(18, 10), 'galv', dens=1.6, tone=0.6)
    K.revolve('burner', [(0.035, z + 0.075), (0.04, z + 0.09), (0.042, z + 0.10), (0.0, z + 0.102)], zax, N(14, 8), 'cast', dens=1.6, tone=0.9)
    K.revolve('topp', [(0.06, z + 0.30), (0.065, z + 0.31), (0.045, z + 0.34), (0.022, z + 0.355), (0.0, z + 0.36)], zax, N(16, 8), 'galv', dens=1.6, tone=0.7)
    if K.LOD < 1:
        for k in range(4):
            a = TAU * k / 4 + 0.4
            K.tube('guard%d' % k, [(x + 0.07 * math.cos(a), y + 0.07 * math.sin(a), z + 0.07), (x + 0.075 * math.cos(a), y + 0.075 * math.sin(a), z + 0.20), (x + 0.062 * math.cos(a), y + 0.062 * math.sin(a), z + 0.30)], 0.0025, 4, 'cast', dens=1.4, cap0=False, cap1=False, tone=0.8)
        K.tube('bail', [(x - 0.08, y, z + 0.06)] + [(x - 0.08 * math.cos(math.pi * k / 8), y, z + 0.38 + 0.06 * math.sin(math.pi * k / 8)) for k in range(9)] + [(x + 0.08, y, z + 0.06)], 0.0025, 4, 'cast', ref=(0, 1, 0), dens=1.4, cap0=False, cap1=False, tone=0.8)
        K.tube('wick', [(x + 0.03, y, z + 0.06), (x + 0.05, y, z + 0.085)], 0.006, 6, 'cast', dens=1.4, tone=1.0)


def build_lampglass():
    K.target(P['LampGlass'])
    x, y, z = LAMP_AT
    K.revolve('chimney', [(0.030, z + 0.10), (0.050, z + 0.15), (0.056, z + 0.20), (0.048, z + 0.25), (0.034, z + 0.29), (0.032, z + 0.31), (0.0, z + 0.31)], place((x, y, 0), (1, 0, 0), (0, 1, 0), UP), 16, 'lampglass')


def build_calendar():
    K.target(P['Calendar'])
    x, y, z = CAL_NAIL
    # hung on its nail by the hole in its top, a little away from the wall at the foot (it curls); front to the south
    def pt(u, w):
        return (x - CAL_W / 2 + CAL_W * u, y - 0.004 - 0.010 * (1 - w) - 0.004 * math.sin(math.pi * u), z - 0.02 - CAL_H * (1 - w))
    K.sheet('cal', pt, 2, 3, 0.0015, 'calendar', (CAL_W, CAL_H))


def build_page():
    K.target(P['Page'])
    x, y, z = PAGE_AT
    # between the calendar and the wall, folded small, a corner of it down under the calendar's foot
    def pt(u, w):
        return (x - 0.06 + 0.12 * u, y - 0.001 - 0.002 * w, z - 0.045 + 0.09 * w)
    K.sheet('page', pt, 1, 1, 0.0, 'page', (0.12, 0.09))


def build_tally():
    K.target(P['Tally'])
    # pencil on the south jamb's inner edge, facing north into the doorway: u from the inside face out to the casing
    y = DOOR[0] + 0.0012
    xi, xo = -HX + WALL_IN + 0.002, -HX - BATTEN_T + 0.004
    z0, z1 = TALLY
    K.sheet('tally', lambda u, w: (xi + (xo - xi) * u, y, z0 + (z1 - z0) * w), 1, 1, 0.0, 'tally', (xi - xo, z1 - z0), back=False)


BUILDERS = {'Walls': build_walls, 'Floor': build_floor, 'Roof': build_roof, 'Stones': build_stones, 'Step': build_step, 'Door': build_door, 'BackDoor': build_back,
            'Sash': build_sash, 'Glass': build_glass, 'Stove': build_stove, 'Cot': build_cot, 'Table': build_table, 'Shelf': build_shelf, 'Can': build_can,
            'Barrel': build_barrel, 'Rail': build_rail, 'Lamp': build_lamp, 'LampGlass': build_lampglass, 'Calendar': build_calendar, 'Page': build_page, 'Tally': build_tally}


def build_all():
    for lod in range(4):
        K.LOD = lod
        for name, fn in BUILDERS.items():
            if lod < LODS[name]:
                fn()
        if lod == 0:
            for a in (SHELL_A, PROPS_A):
                a.pack()
    K.LOD = 0


def report():
    rows = K.measure(P.values(), (0, 1, 2, 3))
    total = [sum(r['triangles'][min(l, len(r['triangles']) - 1)] for r in rows.values()) for l in range(4)]
    w = P['Walls'].bounds()
    rf = P['Roof'].bounds()
    facts = {'front': 'west (-x): door and window in the west wall; yaw 0 in the place frame',
             'footprint_over_boards_m': [2 * HX, 2 * HY], 'walls_bounds_m': [[round(v, 3) for v in w[0]], [round(v, 3) for v in w[1]]],
             'roof_bounds_m': [[round(v, 3) for v in rf[0]], [round(v, 3) for v in rf[1]]],
             'eave_m': {'west_sheet': round(roof_at(-HX) + 0.01, 3), 'east_sheet': round(roof_at(HX) + 0.01, 3), 'west_plate': EAVE_W, 'east_plate': EAVE_E},
             'floor_top_m': FLOOR, 'door_clear_m': [round(DOOR[1] - DOOR[0], 3), round(DOOR[3] - DOOR[2], 3)], 'back_door_clear_m': [round(BACK[1] - BACK[0], 3), round(BACK[3] - BACK[2], 3)],
             'window_clear_m': [round(WINDOW[1] - WINDOW[0], 3), round(WINDOW[3] - WINDOW[2], 3)], 'window_sill_m': WINDOW[2],
             'calendar_m': {'width': CAL_W, 'height': CAL_H, 'bottom_over_floor': round(CAL_NAIL[2] - 0.02 - CAL_H - FLOOR, 3), 'top_over_floor': round(CAL_NAIL[2] - FLOOR, 3)},
             'tally_over_floor_m': [round(TALLY[0] - FLOOR, 2), round(TALLY[1] - FLOOR, 2)],
             'triangles_per_lod_whole': total,
             'atlas': {a.name: {'size': a.size, 'texels_per_m': round(a.scale, 1), 'fill': round(a.fill(), 3), 'charts': len(a.charts), 'missed': len(a.missed)} for a in (SHELL_A, PROPS_A)}}
    return rows, facts


build_all()
ROWS, FACTS = report()
if DRY:
    print('missed charts', SHELL_A.missed, PROPS_A.missed)
    for n, r in ROWS.items():
        print('%-10s tris %-26s min %s max %s' % (n, r['triangles'], r['min_m'], r['max_m']))
    print(json.dumps(FACTS, indent=1))
    sys.exit(0)

# ================================================================ Blender
import bpy
import lpbake as B

for sub_ in ('Export', 'textures', 'Preview'):
    (WORK / sub_).mkdir(parents=True, exist_ok=True)
PH = SRC / 'dl' / 'polyhaven'
REFTEX = Path(os.path.expanduser('~/scratch-bm/refs/textures-20261112'))
B.TEX.update({'galv': REFTEX / 'saro' / 'galvanized.png', 'rust': PH / 'rusty_metal_02_diff_2k.jpg', 'rust2': PH / 'rusty_metal_05_diff_2k.jpg',
              'tin': PH / 'rusty_metal_sheet_diff_2k.jpg', 'board': REFTEX / 'farm' / 'barn_wood.png', 'wood': PH / 'wood_planks_grey_diff_2k.jpg',
              'conc': PH / 'rough_concrete_diff_2k.jpg', 'conc2': PH / 'dirty_concrete_diff_2k.jpg'})
ATLAS_OF = {'ShackShell': ['Walls', 'Floor', 'Roof', 'Stones', 'Step', 'Door', 'BackDoor', 'Sash'],
            'ShackProps': ['Stove', 'Cot', 'Table', 'Shelf', 'Can', 'Barrel', 'Rail', 'Lamp']}
KINDS = ('board', 'wood', 'tin', 'stone', 'cast', 'galv')
B.reset()


def surfaces():
    return {'board': B.surface('board', 'board', ground=0.6, dust=0.5, splash=0.30), 'wood': B.surface('wood', 'wood', tint=(0.92, 0.86, 0.78), dust=0.3),
            'tin': B.surface('tin', 'tin', rust=0.70, dust=0.12),
            'stone': B.surface('stone', 'rock', ground=0.05, dust=0.5, splash=0.07), 'cast': B.surface('cast', 'cast', rust=1.0, ground=0.3),
            'galv': B.surface('galv', 'galv', rust=0.85, ground=0.3, splash=0.12)}


def plains():
    lab = SRC / 'tex'

    def pic(name, file, rough, alpha=False, fallback=(0.7, 0.68, 0.6)):
        return B.pictured(name, lab / file, rough, alpha) if (lab / file).is_file() else B.plain(name, fallback, rough)
    return {'glass': B.plain('M_LP_ShackGlass', (0.035, 0.04, 0.04), 0.12, 0.0), 'lampglass': B.plain('M_LP_ShackLampGlass', (0.55, 0.52, 0.42), 0.15, 0.0),
            'calendar': pic('M_LP_ShackCalendar', 'T_LP_ShackCalendar.png', 0.8), 'page': pic('M_LP_ShackPage', 'T_LP_ShackPage.png', 0.7),
            'tally': pic('M_LP_ShackTally', 'T_LP_ShackTally.png', 0.9, True, (0.2, 0.2, 0.2))}


def assembled(mats, final=None, lod=0, door_deg=-100.0, back_deg=75.0):
    """Every part where it stands; the front door open (Blender degrees about its hinge: negative opens it outward), the back door
    hanging open."""
    obs = []
    for name, part in P.items():
        geo = part.lods[min(lod, LODS[name] - 1)]
        use = dict(mats)
        if final:
            for k in KINDS:
                use[k] = final.get(part.atlas.name) or mats.get(k)
        ob = B.mesh_object(name, [(geo, part.atlas, part.pivot, 0)], use)
        ob.location = part.pivot
        if name == 'Door':
            ob.rotation_euler = (0, 0, math.radians(door_deg))
        if name == 'BackDoor':
            ob.rotation_euler = (0, 0, math.radians(back_deg))
        obs.append(ob)
    return obs


def ground():
    me = bpy.data.meshes.new('ground')
    me.from_pydata([(-60, -60, 0), (60, -60, 0), (60, 60, 0), (-60, 60, 0)], [], [(0, 1, 2, 3)])
    ob = bpy.data.objects.new('ground', me)
    B.scn.collection.objects.link(ob)
    me.materials.append(B.plain('dirt', (0.30, 0.24, 0.17), 0.95))
    return ob


VIEWS4 = (('front', (-60, 0, 1.6)), ('left', (0, -60, 1.6)), ('back', (60, 0, 1.6)), ('right', (0, 60, 1.6)))   # the reference sheet's: front = west


def four_views(tag, clay=None):
    cam = B.camera(6.6)
    B.daylight(48, 230, 3.0)
    for name, eye in VIEWS4:
        B.look(cam, eye, (0 if abs(eye[0]) > 30 else eye[0], 0 if abs(eye[1]) > 30 else eye[1], 1.6))
        B.render(WORK / 'Preview' / ('%s_%s.png' % (tag, name)), (1100, 1000), 24, clay)
    bpy.data.objects.remove(cam)
    cam = B.camera()
    for name, eye, at, lens in (('hero', (-6.4, 5.0, 2.0), (-0.9, -0.3, 1.35), 30), ('rear', (5.6, -6.0, 2.2), (0.2, -0.3, 1.4), 30),
                                ('inside', (-3.4, 0.85, 1.62), (1.2, -0.4, 1.0), 20), ('door', (-3.0, 0.2, 1.62), (-2.36, 0.6, 1.45), 24)):
        B.look(cam, eye, at, lens)
        B.render(WORK / 'Preview' / ('%s_%s.png' % (tag, name)), (1400, 1000), 32, clay)


if 'clay' in WANT:
    mats = surfaces()
    mats.update(plains())
    assembled(mats)
    ground()
    four_views('clay', B.plain('clay', (0.55, 0.55, 0.55), 0.8))
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    print('S47 LP: clay pictures in', WORK / 'Preview', flush=True)

if 'bake' in WANT:
    B.reset()
    mats = surfaces()
    mats.update(plains())
    occl_mat = B.plain('occluder', (0.5, 0.5, 0.5), 0.8)
    only_ = [a for a in WANT if a in ATLAS_OF] or list(ATLAS_OF)
    for a in (SHELL_A, PROPS_A):
        if a.name not in only_:
            continue
        rows = [(P[n].lods[0], a, (0, 0, 0), P[n].group) for n in ATLAS_OF[a.name]]
        ob = B.mesh_object('bake_' + a.name, rows, mats, lambda g: (g * 40.0, 0, 0))
        extra = []
        # what stands about it in the shack shades it too: the other atlas's still parts, and the ground
        other = [n for an, names in ATLAS_OF.items() if an != a.name for n in names if P[n].group == 0]
        if other:
            orows = [(P[n].lods[0], P[n].atlas, (0, 0, 0), 0) for n in other]
            oo = B.mesh_object('occl_' + a.name, orows, {k: occl_mat for k in KINDS + ('glass', 'lampglass', 'calendar', 'page', 'tally')})
            extra.append(oo)
        me = bpy.data.meshes.new('floor')
        me.from_pydata([(-12, -12, 0), (12, -12, 0), (12, 12, 0), (-12, 12, 0)], [], [(0, 1, 2, 3)])
        fo = bpy.data.objects.new('floor', me)
        B.scn.collection.objects.link(fo)
        extra.append(fo)
        B.bake(ob, a.name, a.size, WORK / 'textures', 'M_LP_' + a.name)
        for o in [ob] + extra:
            bpy.data.objects.remove(o)
    print('S47 LP: baked', only_, flush=True)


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
    if 'export' in WANT:
        for name, part in P.items():
            use = dict(mats)
            for k in KINDS:
                use[k] = (FINAL or {}).get(part.atlas.name) or bpy.data.materials.get('M_LP_' + part.atlas.name) or bpy.data.materials.new('M_LP_' + part.atlas.name)
            for lod in range(LODS[name]):
                ob = B.mesh_object('SM_LP_Shack_' + name, [(part.lods[lod], part.atlas, part.pivot, 0)], use)
                B.export(ob, WORK / 'Export' / ('SM_LP_Shack_%s%s.fbx' % (name, '' if lod == 0 else '_LOD%d' % lod)))
                bpy.data.objects.remove(ob)
            print('S47 LP: exported', name, ROWS[name]['triangles'], flush=True)
    if 'look' in WANT and FINAL:
        assembled(plains(), FINAL, 0)
        ground()
        four_views('look')

contract = {'facts': FACTS, 'parts': ROWS, 'lods': LODS,
            'placing_m': {'half_x': HX, 'half_y': HY, 'wall_in': WALL_IN, 'floor': FLOOR, 'sill0': SILL0, 'eave_w': EAVE_W, 'eave_e': EAVE_E, 'door': DOOR, 'window': WINDOW,
                          'back': BACK, 'door_hinge': DOOR_HINGE, 'back_hinge': BACK_HINGE, 'step': STEP, 'step_top': STEP_TOP, 'stove': STOVE, 'table': TABLE, 'table_top': TABLE_TOP,
                          'lamp': LAMP_AT, 'cot': COT, 'shelf_x': SHELF_X, 'shelf_y': SHELF_Y, 'can': CAN_AT, 'calendar_nail': CAL_NAIL, 'page': PAGE_AT, 'tally': TALLY,
                          'barrel': BARREL, 'rail': RAIL},
            'turns': {'Door': 'about z at its hinge; Blender negative (Unreal yaw positive) opens it outward, to the west',
                      'BackDoor': 'about z at its hinge; Blender positive (Unreal yaw negative) opens it outward, to the south',
                      'Calendar': 'about x at its nail: tilts off the wall'},
            'slots': {'ShackShell': 'M_LP_ShackShell', 'ShackProps': 'M_LP_ShackProps', 'Glass': 'M_LP_ShackGlass', 'LampGlass': 'M_LP_ShackLampGlass',
                      'Calendar': 'M_LP_ShackCalendar', 'Page': 'M_LP_ShackPage', 'Tally': 'M_LP_ShackTally'}}
(WORK / 'contract.json').write_text(json.dumps(contract, indent=1, sort_keys=True))
print('DONE', WANT, flush=True)
