"""Alderete Farm V2: plangrunnlaget i tall (Docs/Design/World/AldereteFarmV2/UNREAL_BYGGEPLAN.md og Plantegning.png).

Ren Python uten bpy, så prepare.py, check_plan.py og C++-en (S47FarmHouseV2.cpp) kan holdes like.
Planakse i meter: x mot øst (0 til 12), y fra fronten (0) mot baksiden (9), h opp fra ferdig gulv i plan 01.
Road = (104 - x, PadY() + h, 216 + y), som S47FarmHouse. Meshens egen ramme (Blender): (x - 6, y - 4.5, h),
plassert som gårdsbygg med yaw pi i road (98, PadY, 220.5), samme pivot som SM_Lived_FarmHouse.
"""

W, D = 12.0, 9.0
OUTER, INNER = .30, .15
FLOOR2 = 2.80            # ferdig gulv plan 02
SLAB2 = .25              # dekke: underkant 2,55 gir 2,55 m fri høyde nede
CEIL2 = 5.25             # himling plan 02: 5,25 - 2,80 = 2,45 m fri høyde oppe
EAVE, RIDGE = 5.50, 6.55
DOOR_H = 2.10            # fri høyde i alle døråpninger
VERANDA = (0.0, 12.0, -2.0, 0.0)
RISER, TREAD, RISERS = .175, .28, 16

# Trapper: løp (x0, x1, y0, y1) stiger mot høyere y fra h0 til h0 + 16 * 0,175.
T1 = dict(run=(.32, 1.80, 2.70, 6.90), h0=0.0, upper=(.30, 2.00, 6.90, 8.35))
T2 = dict(run=(12.13, 13.55, 2.10, 6.30), h0=0.0, upper=(12.00, 13.64, 6.30, 8.05), lower=(12.00, 13.64, .70, 2.10))
T1_VOID = (.30, 2.00, 2.70, 6.90)  # utsparingen i dekket over T1
EAST_WALK = (12.0, 15.0, -2.0, 9.6)  # utvendig gangstripe langs østveggen, 1,35 m fri utenfor trappa (13,64 til 15)

# Dører: navn, plan, vegg ('x' = veggen går langs x ved fast y, 'y' = langs y ved fast x), fast koordinat (veggsenter),
# fra og til langs veggen, og hengsel ('a' = ved fra, 'b' = ved til). D01 og D02 beholder v1-navnene og hengselsiden.
# id er dør-ID-en i spillet (FS47FarmHouseDoors, "ff:olddoor:<id>").
DOORS = [
    dict(name='D01', id='south0', storey=1, along='x', at=.15, a=5.50, b=6.50, hinge='a', outer=True),
    dict(name='D02', id='north0', storey=1, along='x', at=8.85, a=5.50, b=6.50, hinge='a', outer=True),
    dict(name='D03', id='d03', storey=1, along='y', at=11.85, a=7.25, b=8.35, hinge='b', outer=True),
    dict(name='D04', id='d04', storey=1, along='x', at=4.20, a=3.25, b=4.35, hinge='b', outer=False),
    dict(name='D05', id='d05', storey=1, along='x', at=4.20, a=8.40, b=9.55, hinge='b', outer=False),
    dict(name='D06', id='d06', storey=1, along='y', at=2.20, a=7.35, b=8.25, hinge='b', outer=False),
    dict(name='D07', id='d07', storey=2, along='y', at=11.85, a=6.65, b=7.75, hinge='b', outer=True),
    dict(name='D08', id='d08', storey=2, along='x', at=5.80, a=2.80, b=3.85, hinge='a', outer=False),
    dict(name='D09', id='d09', storey=2, along='x', at=5.80, a=8.25, b=9.40, hinge='a', outer=False),
]
# Frie åpninger (ingen dør) i gangveggene nede.
FREE = [(1.80, 3.00), (5.85, 6.85)]

# Vinduer (FARM-V2-WINDOWS-20261116): der Tripo-skallet har malte vinduer. Skallets vindusøyer fjernes, og hullet etter dem dekkes av
# egen karm. wall: 'south' (fronten mot tunet, y 0), 'north' (y 9), 'west' (x 0), 'east' (x 12). a/b langs veggen (x for sør/nord,
# y for vest/øst), sill/head er brystning og overkant i h (over gulvet i plan 01). real False: blindvindu med lukket persienne foran
# hel vegg (V04 har T1 bak seg, V08 ville stått midt på skilleveggen mellom soverommene). spot: navnet andre scener bruker
# (S47FarmHouseV2::WindowSpot). dress: 'curtain' gardin, 'blind' persienne halvt nede, 'closed' lukket persienne, None ingenting.
# Malte vinduer målt i skallet 16. november (ytre karm, plan-m): fronten nede x 1,64-3,06 og 8,61-10,37; oppe 1,64-3,37, 5,38-6,69,
# 8,82-10,43; baksiden nede ,60-1,91 og 9,13-10,46 (4,94-6,37 er D02); oppe ,62-1,91, 5,08-6,33, 9,20-10,40; vest nede y 1,43-2,53
# og 5,28-6,38, oppe 1,53-2,62 og 5,15-6,22; øst oppe y 2,00-3,03 (6,35-7,42 er D07).
WINDOWS = [
    dict(name='V01', spot='WindowLiving', storey=1, wall='south', a=1.90, b=2.80, sill=.75, head=1.95, real=True, dress='curtain'),
    dict(name='V02', spot='WindowDining', storey=1, wall='south', a=9.04, b=9.94, sill=.80, head=2.00, real=True, dress='blind'),
    dict(name='V03', spot='WindowLivingWest', storey=1, wall='west', a=1.53, b=2.43, sill=.75, head=1.95, real=True, dress='curtain'),
    dict(name='V04', spot='WindowStairLow', storey=1, wall='west', a=5.38, b=6.28, sill=.85, head=2.00, real=False, dress='closed'),
    dict(name='V05', spot='WindowBath', storey=1, wall='north', a=.80, b=1.70, sill=1.10, head=1.80, real=True, dress='curtain'),
    dict(name='V06', spot='WindowKitchen', storey=1, wall='north', a=9.35, b=10.25, sill=1.05, head=1.85, real=True, dress=None),
    dict(name='V07', spot='WindowUpBarn', storey=2, wall='south', a=2.15, b=3.05, sill=3.65, head=4.85, real=True, dress='curtain'),
    dict(name='V08', spot='WindowUpMid', storey=2, wall='south', a=5.58, b=6.48, sill=3.65, head=4.85, real=False, dress='closed'),
    dict(name='V09', spot='WindowUpYard', storey=2, wall='south', a=9.18, b=10.08, sill=3.65, head=4.85, real=True, dress='blind'),
    dict(name='V10', spot='WindowUpEast', storey=2, wall='east', a=2.06, b=2.96, sill=3.62, head=4.72, real=True, dress=None),
    dict(name='V11', spot='WindowUpWest', storey=2, wall='west', a=1.62, b=2.52, sill=3.65, head=4.85, real=True, dress=None),
    dict(name='V12', spot='WindowStair', storey=2, wall='west', a=5.23, b=6.13, sill=3.45, head=4.55, real=True, dress=None),
    dict(name='V13', spot='WindowLanding', storey=2, wall='north', a=.82, b=1.72, sill=3.30, head=4.30, real=True, dress=None),
    dict(name='V14', spot='WindowUpBack', storey=2, wall='north', a=5.25, b=6.15, sill=3.40, head=4.45, real=True, dress=None),
    dict(name='V15', spot='WindowUpHall', storey=2, wall='north', a=9.35, b=10.25, sill=3.40, head=4.45, real=True, dress=None),
]
# Veggens plassering: (along, veggsenter, ytterflate, retning inn i huset langs normalen).
WALL_SIDE = {'south': ('x', OUTER / 2, 0.0, 1), 'north': ('x', D - OUTER / 2, D, -1), 'west': ('y', OUTER / 2, 0.0, 1),
             'east': ('y', W - OUTER / 2, W, -1)}
# Låvedøra (S47FarmBuildings: låven i road (136, 170), yaw ,12; døra midt på sørgavlen, lokalt (1,8, -5,5)) i planaksen.
_BC, _BS = 0.9928086358538663, 0.11971220728891936  # cos/sin ,12
BARN_DOOR = (104 - (136 + 1.8 * _BC + 5.5 * _BS), (170 - 1.8 * _BS + 5.5 * _BC) - 216)


def window_eye(win, target=None, back=.60, eye=1.60):
    """Øyepunktet innenfor vinduet: midt i åpningen, back m innenfor innerflaten, eye m over gulvet i etasjen. Med target (x, y, h):
    langs linja fra target gjennom midten av åpningen, så blikket går ut gjennom vinduet mot det."""
    along, at, face, inward = WALL_SIDE[win['wall']]
    u = (win['a'] + win['b']) / 2
    h = (win['sill'] + win['head']) / 2
    c = (u, at) if along == 'x' else (at, u)
    floor = 0.0 if win['storey'] == 1 else FLOOR2
    n = at - inward * OUTER / 2 + inward * (OUTER + back)  # normalkoordinaten for øyet
    if target is None:
        return (u, n, floor + eye) if along == 'x' else (n, u, floor + eye)
    k = 1 if along == 'x' else 0  # normalaksen
    cx, cy = c
    d = (cx - target[0], cy - target[1], h - target[2])
    t = (n - c[k]) / d[k]
    return (cx + d[0] * t, cy + d[1] * t, h + d[2] * t)


def _wall(name, storey, along, at, lo, hi, thick, openings=()):
    return dict(name=name, storey=storey, along=along, at=at, lo=lo, hi=hi, thick=thick, openings=list(openings), windows=[])


def walls():
    """Vegger per etasje. at = veggsenter, lo/hi langs veggen, openings = [(fra, til, toppen av åpningen)]."""
    o, i = OUTER, INNER
    d = {d['name']: (d['a'], d['b'], DOOR_H) for d in DOORS}
    out = []
    for s in (1, 2):
        out += [_wall(f'S{s}_south', s, 'x', o / 2, 0, W, o, [d['D01']] if s == 1 else []),
                _wall(f'S{s}_north', s, 'x', D - o / 2, 0, W, o, [d['D02']] if s == 1 else []),
                _wall(f'S{s}_west', s, 'y', o / 2, o, D - o, o),
                _wall(f'S{s}_east', s, 'y', W - o / 2, o, D - o, o, [d['D03']] if s == 1 else [d['D07']])]
    free = [(a, b, DOOR_H) for a, b in FREE]
    out += [_wall('S1_hallW', 1, 'y', 5.20, o, D - o, i, free),
            _wall('S1_hallE', 1, 'y', 6.80, o, D - o, i, free),
            _wall('S1_stueBryggers', 1, 'x', 4.20, 2.00, 5.20 - i / 2, i, [d['D04']]),
            _wall('S1_spiseKjokken', 1, 'x', 4.20, 6.80 + i / 2, W - o, i, [d['D05']]),
            _wall('S1_stair', 1, 'y', 2.00, 2.70, 6.90, i),
            _wall('S1_bathN', 1, 'x', 6.90, o, 2.20 + i / 2, i),
            _wall('S1_bathE', 1, 'y', 2.20, 6.90, D - o, i, [d['D06']]),
            _wall('S2_gang', 2, 'x', 5.80, 2.00 - i / 2, W - o, i, [d['D08'], d['D09']]),
            _wall('S2_soveromSkille', 2, 'y', 6.10, o, 5.80 - i / 2, i),
            _wall('S2_soverom1Vest', 2, 'y', 2.00, o, 5.80 - i / 2, i)]
    # Ekte vinduer er hull i veggen fra brystning til overkant; de er ikke åpninger for gangeren (boxes() under ser dem ikke).
    for win in WINDOWS:
        if win['real']:
            wall = next(w for w in out if w['name'] == 'S%d_%s' % (win['storey'], win['wall']))
            wall['windows'].append((win['a'], win['b'], win['sill'], win['head']))
    return out


def boxes(wall):
    """Veggen som rektangler i plan (x0, x1, y0, y1) for hvert stykke mellom åpningene (for gangkollisjon)."""
    t = wall['thick'] / 2
    at, pos = wall['lo'], []
    for a, b, _top in sorted(wall['openings']):
        if a > at:
            pos.append((at, a))
        at = b
    if wall['hi'] > at:
        pos.append((at, wall['hi']))
    if wall['along'] == 'x':
        return [(a, b, wall['at'] - t, wall['at'] + t) for a, b in pos]
    return [(wall['at'] - t, wall['at'] + t, a, b) for a, b in pos]


def storey_range(storey):
    """Høydene (h) der føttene holdes av en vegg i denne etasjen."""
    return (-1.0, 1.40) if storey == 1 else (1.40, 9.0)


def rails():
    """Rekkverk og stolper som gangkollisjon: (navn, x0, x1, y0, y1, hmin, hmax). 1,05 m høye i modellen."""
    r1, u2 = T2['run'], T2['upper']
    return [
        ('T1_void', 1.925, 2.075, 5.80, 6.90, 1.40, 9.0),          # plan 02: gangen langs utsparingen
        ('T2_run_out', 13.55, 13.64, r1[2], r1[3], -9.0, 9.0),     # ytre rekkverk langs løpet, alle høyder
        ('T2_upper_out', 13.55, 13.64, u2[2], u2[3], 1.40, 9.0),   # reposet, bare oppe: under er det åpent mot D03
        ('T2_upper_back', u2[0], u2[1], 7.97, 8.05, 1.40, 9.0),
        ('T2_post_s', 13.55, 13.64, 6.30, 6.39, -9.0, 9.0),        # stolpene under reposet
        ('T2_post_n', 13.55, 13.64, 7.96, 8.05, -9.0, 9.0),
        ('T2_under', r1[0], r1[1], 3.50, r1[3], -9.0, .60),        # ikke inn under løpet der det blir lavt
    ]


def run_h(stair, y):
    x0, x1, y0, y1 = stair['run']
    k = min(1.0, max(0.0, (y - y0) / (y1 - y0)))
    return stair['h0'] + RISERS * RISER * k


def _in(r, x, y):
    return r[0] <= x <= r[1] and r[2] <= y <= r[3]


def floors(x, y):
    """Alle gulvflater over (x, y), som h, høyeste først. Velg den høyeste som ikke ligger mer enn 1,0 m over føttene."""
    out = []
    inside = 0 <= x <= W and 0 <= y <= D
    if inside and not _in(T1_VOID, x, y):
        out.append(FLOOR2)
    if _in(T2['upper'], x, y):
        out.append(FLOOR2)
    if _in(T1['run'], x, y):
        out.append(run_h(T1, y))
    if _in(T2['run'], x, y):
        out.append(run_h(T2, y))
    # Bakkeplanet: gulvet nede, verandaen, nedre repos og gangstripa langs østveggen (C++: gangstripa er max(PadY, terrenget)).
    if inside or _in(VERANDA, x, y) or _in(T2['lower'], x, y) or _in(EAST_WALK, x, y):
        out.append(0.0)
    return sorted(set(out), reverse=True)


def floor_at(x, y, ref=None, reach=1.0):
    f = floors(x, y)
    if not f:
        return None
    if ref is None:
        return f[-1]
    for h in f:
        if h <= ref + reach:
            return h
    return f[0]


def treads(stair):
    """(y fra, y til, h) for hvert inntrinn, og reposet øverst."""
    x0, x1, y0, y1 = stair['run']
    return [(y0 + k * TREAD, y0 + (k + 1) * TREAD, stair['h0'] + (k + 1) * RISER) for k in range(RISERS - 1)]
