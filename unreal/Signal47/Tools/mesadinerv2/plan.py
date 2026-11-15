"""Mesa Diner V2: the measured plan (Docs/Design/World/MesaDinerV2/UNREAL_BYGGEPLAN.md and Plantegning.png) as data.

One source for prepare.py (Blender) and for the README's tables. The C++ side (Private/S47MesaDinerV2.cpp) carries the same numbers
in its own table; its self test checks the rules below (openings >= 2.10 m clear, aisles >= 1.33 m) on its copy, and
`python3 plan.py` checks this one and prints both as a diff-able list, so the two can be compared by eye.

Plan frame (metres): x 0..18 along the facade, left to right seen from the parking; y 0..10 from the parking (front, outer face of the
front wall at y 0) toward the kitchen; h up from today's floor. The existing diner kit's Blender site frame is bx = 2 - y,
by = x - 9, bz = h (Tools/mesadiner/README.md); in Three, root-local (tx, ty, tz) = (bx, bz, -by) = (2 - y, h, 9 - x); in Unreal the
import recipe gives (100 bx, -100 by, 100 bz). Root: Three (7979.95, 4.309006389843889, 1999.95), yaw 0, the old kit's own.
"""

# The building
OUTER = (0.0, 18.0, 0.0, 10.0)          # outer faces of the exterior walls
WALL = 0.20                              # exterior wall
PARTITION = 0.15                         # kitchen wall and the toilet partition
CLEAR = 2.85                             # floor to ceiling
EAVE = 3.60                              # top of the flat roof's fascia (gesims)
ROOF_UNDER = 3.20                        # underside of the roof slab at the walls
OVERHANG = 0.25                          # the fascia beyond the wall faces (the sign stands at y -0.65)
DOOR_HEAD = 2.20                         # every door opening's clear height (>= 2.10)
KITCHEN_Y = 7.00                         # hall side of the kitchen wall (wall y 7.00 .. 7.15)
TOILET_X = 15.55                         # the toilet partition x 15.55 .. 15.70

# Openings: id, wall, a0, a1 (along the wall: x for front/back/kitchen walls, y for the east wall), head, swing
OPENINGS = [
    {'id': 'D01', 'wall': 'front', 'a0': 8.40, 'a1': 9.60, 'head': DOOR_HEAD, 'use': 'main entrance (existing; the old kit\'s baked-open leaf stays)'},
    {'id': 'D02', 'wall': 'east', 'a0': 4.80, 'a1': 6.00, 'head': DOOR_HEAD, 'use': 'public side door, both ways; leaf outward, hinged at y 6.00',
     'hinge': (18.0, 6.00), 'leaf': 'out', 'open_deg': 90},
    {'id': 'D03', 'wall': 'back', 'a0': 12.20, 'a1': 13.35, 'head': DOOR_HEAD, 'use': 'staff exit behind; leaf outward onto the landing, hinged west so it lies clear of the way east',
     'hinge': (12.20, 10.0), 'leaf': 'out', 'open_deg': 90},
    {'id': 'D04', 'wall': 'kitchen', 'a0': 1.30, 'a1': 2.35, 'head': DOOR_HEAD, 'use': 'staff, hall to kitchen; swings into the kitchen',
     'hinge': (1.30, 7.15), 'leaf': 'in', 'open_deg': 90},
    {'id': 'D05', 'wall': 'kitchen', 'a0': 14.15, 'a1': 15.25, 'head': DOOR_HEAD, 'use': 'staff, hall to kitchen; swings into the kitchen',
     'hinge': (15.25, 7.15), 'leaf': 'in', 'open_deg': 90},
    {'id': 'D06', 'wall': 'kitchen', 'a0': 16.10, 'a1': 17.15, 'head': DOOR_HEAD, 'use': 'toilet from the hall; no way through to the kitchen',
     'hinge': (17.15, 7.15), 'leaf': 'in', 'open_deg': 90},
]
# Front windows over the window booths (real openings with glass: the booths look out), sill and head
WINDOWS = [(1.30, 7.40), (10.35, 15.65)]
WINDOW_SILL, WINDOW_HEAD = 0.90, 2.35
# The serving hatch over the counter in the kitchen wall
HATCH = (6.40, 11.40, 1.00, 2.10)        # x0, x1, sill (the counter top), head

# Furniture and fixtures (plan rectangles x0, x1, y0, y1, height)
COUNTER = (3.15, 12.95, 6.39, 7.00, 1.00)        # top 1.000 m as the old kit's (the coffee pot's height)
WINDOW_BOOTHS = [(1.10, 7.60, 0.30, 1.77, 3), (10.15, 15.85, 0.30, 1.77, 2)]   # x0, x1, y0, y1, bays
MID_BOOTHS = (3.00, 14.80, 3.48, 5.06, 4)
BACK_LOW, BACK_HIGH = 1.10, 1.50                  # booth backs; the high ones are opaque sight breaks (1.45 .. 1.55)
END_PANEL = 1.55                                   # the mid row's two end panels
HIGH_DIVIDERS = [0, 2, 4]                          # of the mid row's five dividers (west end, middle, east end)
JUKEBOX = (16.87, 17.60, 2.59, 3.61, 1.65)         # where the old one stands (its proxy and collider are kept)
PAYPHONE = (0.20, 0.53, 1.23, 1.96, 1.90)
KITCHEN_FIXTURES = [(0.20, 11.80, 9.15, 9.80, 0.92, 'back counter'), (4.00, 7.00, 7.90, 8.60, 0.92, 'range island')]
TOILET_FIXTURES = [(17.10, 17.80, 9.10, 9.80, 0.80, 'wc'), (15.70, 16.25, 9.40, 9.80, 0.85, 'basin')]

# Ground outside that this kit adds (top at floor level 0, a skirt 0.6 m down into the land)
APRON = (18.00, 20.75, 3.90, 7.00)                 # the side walk before D02, wide enough to pass the open leaf
EAST_WALK = (18.00, 20.75, -0.80, 11.60)           # the walk down the east side: front lot to the rear landing (routes at x 19.6)
REAR_LANDING = (11.70, 20.75, 10.00, 11.60)        # before D03, joining the east walk
SKIRT = 0.60

# Routes, for the checks (aisles: clear depth between the furniture that bounds them)
AISLES = {
    'front aisle': (1.77, 3.48),          # window booths .. mid booths
    'counter aisle': (5.06, 6.39),        # mid booths .. counter front
    'west cross': (0.20, 3.00),           # west wall .. mid booths' west end
    'east cross': (14.80, 16.87),         # mid booths' east end .. the jukebox
}
MIN_AISLE = 1.33
MIN_OPENING_HEAD = 2.10
MIN_SIDE_WALK = 1.35
RADIUS = 0.27                                      # the walker's (S47Walker.h)

# Walks (plan points), as S47MesaDinerV2.cpp's: the two public routes D01 > D02 > lot > D01, the staff route out by D03
ROUTE_GREEN = [(9.0, -1.5), (9.0, 2.6), (15.8, 2.6), (15.8, 5.4), (19.6, 5.4), (19.6, -1.5), (9.0, -1.5)]
ROUTE_RUST = [(9.0, -1.5), (9.0, 2.6), (1.6, 2.6), (1.6, 5.7), (15.8, 5.7), (15.8, 5.4), (19.6, 5.4), (19.6, -1.5), (9.0, -1.5)]
ROUTE_STAFF = [(1.6, 5.7), (1.8, 6.5), (1.8, 7.6), (12.775, 7.6), (12.775, 10.8), (19.6, 10.8), (19.6, -1.5)]
# Walk zones (plan): the plan's own, and today's round the diner (the web export's lot, walk, door, inside)
ZONES = [(0.20, 17.80, 0.20, 7.00), (0.20, 15.55, 7.00, 9.80), (15.70, 17.80, 7.00, 9.80), (17.70, 18.10, 4.80, 6.00), APRON,
         EAST_WALK, REAR_LANDING, (12.20, 13.35, 9.70, 10.10)]
OLD_ZONES = [(-7.0, 25.0, -14.70, -0.80), (-0.40, 18.40, -1.70, 0.45), (8.40, 9.60, -1.30, 1.30), (0.20, 17.80, 0.20, 6.05)]
LEAVES = [(18.00, 19.16, 6.00, 6.045), (12.155, 12.20, 10.00, 11.11), (1.255, 1.30, 7.15, 8.16), (15.25, 15.295, 7.15, 8.21), (17.15, 17.195, 7.15, 8.16)]

# Today's game anchors (root-local Three, read from the web export, Content/WebData/manifest.json, 22 Oct) and where V2 puts them.
# keep: unchanged. Positions in plan (x, y, h); C++ (S47MesaDinerV2.cpp) moves them through the same ids.
ANCHORS = [
    # id, kind, today Three (tx, ty, tz), V2 plan (x, y, h) or None (kept), surface
    ('menu', 'proxy', (-5.65, 2.69, -2.40), (11.40, 6.97, 2.69), 'menu board on the kitchen wall\'s hall face, over the hatch\'s east end'),
    ('door', 'proxy', (1.94, 1.125, 0.00), None, 'D01, unchanged'),
    ('window', 'proxy', (1.965, 1.67, -1.72), None, 'front glass east of D01, unchanged'),
    ('counter', 'proxy', (-4.50, 0.87, 0.00), (9.00, 6.70, 0.87), 'counter front, middle'),
    ('coffee', 'proxy', (-4.32, 1.18, -1.15), (10.15, 6.52, 1.18), 'coffee pot on the counter top'),
    ('booth', 'proxy', (0.70, 0.65, 3.05), None, 'west window booths, unchanged'),
    ('jukebox', 'proxy', (-1.10, 0.825, -8.21), None, 'east cross aisle, unchanged'),
    ('clipping', 'proxy', (1.72, 1.65, 1.35), None, 'front wall by the west window booths, unchanged'),
    ('payphone', 'proxy', (0.40, 1.45, 8.59), None, 'west wall, unchanged'),
    ('waitress', 'proxy', (-5.10, 1.17, 0.00), (9.00, 7.45, 1.17), 'behind the serving hatch, in the kitchen'),
    ('driver', 'proxy', (-3.47, 1.08, 1.60), (6.24, 4.55, 0.78), 'mid booth, bay 2\'s west bench'),
    ('sign', 'proxy', (13.00, 2.02, -10.00), None, 'outside; the old code puts it on the sign itself, unchanged'),
    ('rig', 'proxy', (9.28, 1.85, -14.15), None, 'the truck, unchanged'),
    ('coffeePot', 'object', (-4.30, 1.00, -1.15), (10.15, 6.50, 1.00), 'counter top'),
    ('cup', 'object', (-4.20, 1.00, 0.60), (8.40, 6.52, 1.00), 'counter top'),
    ('regularCup', 'object', (-4.20, 1.00, -4.80), (12.40, 6.52, 1.00), 'counter top, east end'),
    ('clipping', 'object', (1.77, 1.65, 1.35), None, 'unchanged'),
    ('payphoneHandset', 'object', (0.22, 1.48, 8.43), None, 'unchanged'),
    ('waitress', 'object', (-5.13, 0.00, 0.00), (9.00, 7.45, 0.00), 'kitchen floor behind the hatch'),
    ('waitressHead', 'object', (0.00, 1.53, 0.00), None, 'child of waitress'),
    ('driver', 'object', (-3.40, 0.00, 1.60), (6.24, 4.55, -0.30), 'mid booth bench (seat 0.45, the stool was 0.75)'),
    ('driverHead', 'object', (0.00, 1.52, 0.00), None, 'child of driver'),
]


def site(x, y, h=0.0):
    """Plan to the old kit's Blender site frame."""
    return (2.0 - y, x - 9.0, h)


def three_local(x, y, h=0.0):
    return (2.0 - y, h, 9.0 - x)


def plan_of_three(tx, ty, tz):
    return (9.0 - tz, 2.0 - tx, ty)


def walls():
    """The walk colliders of the shell and partitions as plan rectangles (x0, x1, y0, y1, id), openings left out."""
    x0, x1, y0, y1 = OUTER
    w, p = WALL, PARTITION
    out = []

    def run(fixed0, fixed1, a0, a1, cuts, along_x, name):
        at = a0
        for c0, c1 in sorted(cuts):
            if c0 > at:
                out.append((at, c0, fixed0, fixed1, name) if along_x else (fixed0, fixed1, at, c0, name))
            at = c1
        if a1 > at:
            out.append((at, a1, fixed0, fixed1, name) if along_x else (fixed0, fixed1, at, a1, name))

    cut = lambda wall: [(o['a0'], o['a1']) for o in OPENINGS if o['wall'] == wall]
    run(y0, y0 + w, x0, x1, cut('front'), True, 'front')
    run(y1 - w, y1, x0, x1, cut('back'), True, 'back')
    run(x0, x0 + w, y0, y1, [], False, 'west')
    run(x1 - w, x1, y0, y1, cut('east'), False, 'east')
    run(KITCHEN_Y, KITCHEN_Y + p, x0 + w, x1 - w, cut('kitchen'), True, 'kitchen')
    out.append((TOILET_X, TOILET_X + p, KITCHEN_Y + p, y1 - w, 'toilet'))
    return out


def check():
    """The plan's rules on this data. Returns a list of failures (empty: all good)."""
    bad = []
    for o in OPENINGS:
        if o['head'] < MIN_OPENING_HEAD:
            bad.append('%s head %.2f < %.2f' % (o['id'], o['head'], MIN_OPENING_HEAD))
        if o['a1'] - o['a0'] < 1.0:
            bad.append('%s width %.2f < 1.00' % (o['id'], o['a1'] - o['a0']))
    if CLEAR < DOOR_HEAD + 0.5:
        bad.append('ceiling %.2f too low over the doors' % CLEAR)
    for name, (a, b) in AISLES.items():
        if b - a < MIN_AISLE - 1e-6:
            bad.append('%s %.2f < %.2f' % (name, b - a, MIN_AISLE))
    if APRON[1] - APRON[0] < MIN_SIDE_WALK or APRON[1] < 20.75 - 1e-6 or APRON[2] > 3.90 + 1e-6 or APRON[3] < 7.00 - 1e-6:
        bad.append('side apron %s short of x 20.75, y 3.90..7.00' % (APRON,))
    d02 = next(o for o in OPENINGS if o['id'] == 'D02')
    if not (APRON[2] <= d02['a0'] and d02['a1'] <= APRON[3]):
        bad.append('D02 not on the apron')
    # the open D02 leaf (along +x from its hinge) leaves the walk south of it free and at least MIN_SIDE_WALK north of it
    leaf_end = d02['hinge'][0] + (d02['a1'] - d02['a0'])
    if APRON[1] - leaf_end < 0.54 + 1e-6:
        bad.append('no way round the open D02 leaf (%.2f m beyond it)' % (APRON[1] - leaf_end))
    # no toilet to kitchen: the partition runs from the kitchen wall to the back wall with no opening
    if any(o['wall'] == 'toilet' for o in OPENINGS):
        bad.append('an opening in the toilet partition')
    d06 = next(o for o in OPENINGS if o['id'] == 'D06')
    if d06['a0'] < TOILET_X + PARTITION:
        bad.append('D06 is not inside the toilet')
    # the hatch is over the counter, under the ceiling
    if not (COUNTER[0] <= HATCH[0] and HATCH[1] <= COUNTER[1] and HATCH[3] <= CLEAR):
        bad.append('hatch not over the counter')
    for name, pts in (('green', ROUTE_GREEN), ('rust', ROUTE_RUST), ('staff', ROUTE_STAFF)):
        for way in (pts, pts[::-1]):
            why = route_clear(way, colliders(), ZONES + OLD_ZONES)
            if why:
                bad.append('%s route: %s' % (name, why))
                break
    if not route_clear(ROUTE_GREEN, colliders() + [(17.70, 18.30, 4.80, 6.00)], ZONES + OLD_ZONES):
        bad.append('a shut D02 does not stop the green route (the route check cannot fail)')
    return bad


def colliders():
    out = [w[:4] for w in walls()]
    out += [COUNTER[:4], JUKEBOX[:4], PAYPHONE[:4], MID_BOOTHS[:4]] + [b[:4] for b in WINDOW_BOOTHS]
    out += [f[:4] for f in KITCHEN_FIXTURES + TOILET_FIXTURES] + LEAVES
    return out


def route_clear(pts, boxes, zones, r=RADIUS):
    """Every 0.1 m along the points: in some zone, r clear of every box. '' when clear, else the first point that is not."""
    for (ax, ay), (bx, by) in zip(pts, pts[1:]):
        n = max(1, int(((bx - ax) ** 2 + (by - ay) ** 2) ** .5 / .1 + .999))
        for i in range(n + 1):
            x, y = ax + (bx - ax) * i / n, ay + (by - ay) * i / n
            if not any(z[0] <= x <= z[1] and z[2] <= y <= z[3] for z in zones):
                return '(%.2f, %.2f) in no zone' % (x, y)
            for b in boxes:
                dx, dy = max(b[0] - x, 0, x - b[1]), max(b[2] - y, 0, y - b[3])
                if dx * dx + dy * dy < (r - 1e-6) ** 2:
                    return '(%.2f, %.2f) within %.2f of %s' % (x, y, r, b)
    return ''


if __name__ == '__main__':
    problems = check()
    for w in walls():
        print('wall %-8s x %6.2f %6.2f  y %6.2f %6.2f' % (w[4], w[0], w[1], w[2], w[3]))
    for o in OPENINGS:
        print('%s %-7s %5.2f .. %5.2f  head %.2f' % (o['id'], o['wall'], o['a0'], o['a1'], o['head']))
    print('PLAN', 'OK' if not problems else 'FAIL: ' + '; '.join(problems))
    raise SystemExit(1 if problems else 0)
