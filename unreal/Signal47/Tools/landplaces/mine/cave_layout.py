#!/usr/bin/env python3
"""LAND-PLACES-MINE runde 4 (Tom 14 Nov: «Gruven må jo faktisk gå inn i et fjell, og være gruve der inne»): the mountain over the
Esperanza mine and the mine inside it, as a table of placed meshes, written out for the game and for the preview.

  python3 cave_layout.py            writes Source/Signal47/Private/S47LandMineCave.inl (the game's table) and
                                    ~/scratch-bm/land-places-20261114/mine/cave/cave_layout.json (cave_preview.py, Blender)
Frame: the mine's model metres (build_mine.py): x east, y NORTH = into the mountain, z up from the portal's sill; the portal faces
south (-y); the game turns the whole model to face east. A model point (x, y) stands at place (x = -y, z = -x).

What stands where (Cosmos meshes: Tom's licence, git-ignored under /Game/Rocket/MineCave, Tools/landplaces/mine/cosmos_cave.py):
  the mountain: Abandoned Village's big cliff (SM_Cliff_03) behind the round-3 hill, two shoulders (SM_Cliff_02), Merlin's Cave's basalt
    cliff (SM_BasaltCliff01) on the ridge behind and at the west end, low ledges (SM_Cliff_01) and fallen blocks and stones at the foot;
    all in one desert rock material of ours (Merlin's layered cliff texture, recoloured ochre-grey). Each block sits on the lowest ground
    under its footprint and goes Sink metres further down.
  the drift: from the portal 14 m in, timbered every 1.6 m (round posts and caps, Spanish Cottage beams), lagged with old planks
    (Abandoned Village), its last 3 m bare rock; ties and two rusted rails on the dirt floor (Merlin's Cave dirt).
  the room (stope) at its end, 6.4 x 7 m and 3 m high, walls of broken rock, two stulls, the winze (moved here from the drift) with its
    collar, a windlass frame and the plank across, an ore car on its side (ours), a stack of old boards (ours), a shovel and a dead
    lantern; a caved side drift on the west wall, choked with rubble.
  behind all of it, inside the rock: a black, light-tight shell (unlit), so no daylight comes in except at the mouth.
The drift's floor rises RampRise metres (the game's Lift: only if the land under the room stands higher than under the portal) over
y RampY0..RampY1; everything past it is lifted with it.
"""
import json, math, os, random
from pathlib import Path

HERE = Path(__file__).resolve().parent
SRC = HERE.parent.parent.parent / 'Source' / 'Signal47' / 'Private' / 'S47LandMineCave.inl'
WORK = Path(os.path.expanduser(os.environ.get('S47_CAVE_WORK', '~/scratch-bm/land-places-20261114/mine/cave')))
SURVEY = WORK / 'cave-survey.json'

P0 = 0.80
# ---------------------------------------------------------------- the drift and the room (model metres, z over the sill)
DRIFT_Y0, DRIFT_Y1 = P0 + 0.25, 15.0          # the drift behind the portal's lagging, to the room
POST_X, POST_TOP, CAP_Z = 0.92, 1.95, 2.03      # sets: round posts, their caps
LAG_X, LAG_T, ROOF_Z = 1.02, 0.076, 2.16        # lagging: the planks' middle, thickness; the roof planks' middle
SHELL_X, SHELL_T, SHELL_TOP = 1.08, 0.08, 2.22  # the black shell's inner face, thickness, the roof's underside
TIMBER_END = 12.0                               # past it the drift is bare rock
ROOM_X0, ROOM_X1, ROOM_Y0, ROOM_Y1, ROOM_H = -3.0, 3.4, 15.0, 22.0, 3.0
WINZE = (0.9, 2.3, 18.4, 19.8)                  # x0, x1, y0, y1: the hole
WINZE_TOP = -0.25                               # the black under the floor (unlit: no bottom to see)
PLANK_Y = WINZE[2] - 0.22                       # the plank nailed across in front of it
GALLERY = (17.2, 18.9)                          # the caved side drift's mouth on the west wall (y0, y1)
RAMP_Y0, RAMP_Y1 = 6.0, 9.0
ZONE_DRIFT = (-0.83, 0.83, 1.0, 15.8)           # walk zones (x0, x1, y0, y1): the walker's middle keeps 0.27 inside
ZONE_ROOM = (ROOM_X0, ROOM_X1, ROOM_Y0, ROOM_Y1)
SINK = 1.6                                      # the mountain's blocks go this far under the lowest ground under them
TAG, F10 = (4.5, 3.5), (-5.0, 0.0)              # Reyes's tag and F10's stand, model metres: kept clear

CUBE = 'Cube'
MESHES = {
 CUBE: '/Engine/BasicShapes/Cube',
 'Cliff03': '/Game/Rocket/MineCave/AbandonedVillage/SM_Cliff_03', 'Cliff02': '/Game/Rocket/MineCave/AbandonedVillage/SM_Cliff_02',
 'Cliff01': '/Game/Rocket/MineCave/AbandonedVillage/SM_Cliff_01', 'Rock': '/Game/Rocket/MineCave/AbandonedVillage/SM_Rock',
 'Basalt': '/Game/Rocket/MineCave/MerlinsCave/SM_BasaltCliff01', 'Slab': '/Game/Rocket/MineCave/MerlinsCave/SM_BasaltRock01',
 'Pebbles': '/Game/Rocket/MineCave/MerlinsCave/SM_BasaltPebbles01',
 'Planks': '/Game/Rocket/MineCave/AbandonedVillage/SM_Wood_Planks_01_SetA', 'Shovel': '/Game/Rocket/MineCave/AbandonedVillage/SM_Shovel',
 'Lantern': '/Game/Rocket/MineCave/AbandonedVillage/SM_Lantern',
 'Post': '/Game/Rocket/MineCave/SpanishCottage/SM_Beam_Round_A', 'Log': '/Game/Rocket/MineCave/SpanishCottage/SM_Beam_Round_B',
 'Beam': '/Game/Rocket/MineCave/SpanishCottage/SM_Beam_A', 'Bar': '/Game/Rocket/MineCave/SpanishCottage/SM_Beam_H',
 'Tie': '/Game/Rocket/MineCave/SpanishCottage/SM_Beam_C', 'Board': '/Game/Rocket/MineCave/SpanishCottage/SM_Beam_D',
 'Car': '/Game/LandPlaces/Mine/SM_LP_Mine_Car', 'Stack': '/Game/LandPlaces/Mine/SM_LP_Mine_Stack',
}
SURVEY_NAME = {'Cliff03': 'SM_Cliff_03', 'Cliff02': 'SM_Cliff_02', 'Cliff01': 'SM_Cliff_01', 'Rock': 'SM_Rock', 'Basalt': 'SM_BasaltCliff01',
               'Slab': 'SM_BasaltRock01', 'Pebbles': 'SM_BasaltPebbles01', 'Planks': 'SM_Wood_Planks_01_SetA', 'Shovel': 'SM_Shovel',
               'Lantern': 'SM_Lantern', 'Post': 'SM_Beam_Round_A', 'Log': 'SM_Beam_Round_B', 'Beam': 'SM_Beam_A', 'Bar': 'SM_Beam_H', 'Tie': 'SM_Beam_C', 'Board': 'SM_Beam_D'}
MATS = {'': '', 'floor': '/Game/Rocket/MineCave/S47/M_MineCave_Floor', 'black': '/Game/Rocket/MineCave/S47/M_MineCave_Black',
        'rust': '/Game/Rocket/MineCave/S47/M_MineCave_Rust', 'rockin': '/Game/Rocket/MineCave/S47/M_MineCave_RockIn'}
GROUPS = {'ext': 0, 'in': 1, 'ramp': 2}   # ext: on its own lowest ground, Sink down; in: on the sill (+ Lift past the ramp); ramp: tilted with it
# Flags
SOLID, SHADOW, USE, FLOOR = 1, 2, 4, 8


def bounds(key):
    """Mesh bounds in model metres (x, y north, z), unscaled, from the survey (UE cm, y flipped) or by kind."""
    if key == CUBE:
        return (-0.5, -0.5, -0.5), (0.5, 0.5, 0.5)
    if key == 'Car':
        return (-0.73, -0.55, 0.0), (0.73, 0.55, 0.84)
    if key == 'Stack':
        return (-0.34, -1.1, 0.0), (0.34, 1.1, 0.54)
    s = json.loads(SURVEY.read_text())['meshes'][SURVEY_NAME[key]]
    lo, hi = s['min_cm'], s['max_cm']
    return (lo[0] / 100, -hi[1] / 100, lo[2] / 100), (hi[0] / 100, -lo[1] / 100, hi[2] / 100)


# ---------------------------------------------------------------- rotation: model Euler (right-handed, R = Rz(yaw) Ry(pitch) Rx(roll)) to UE's FRotator
def mat_model(yaw, pitch, roll):
    a, b, c = (math.radians(v) for v in (yaw, pitch, roll))
    rz = [[math.cos(a), -math.sin(a), 0], [math.sin(a), math.cos(a), 0], [0, 0, 1]]
    ry = [[math.cos(b), 0, math.sin(b)], [0, 1, 0], [-math.sin(b), 0, math.cos(b)]]
    rx = [[1, 0, 0], [0, math.cos(c), -math.sin(c)], [0, math.sin(c), math.cos(c)]]
    mm = lambda p, q: [[sum(p[i][k] * q[k][j] for k in range(3)) for j in range(3)] for i in range(3)]
    return mm(mm(rz, ry), rx)


def ue_rows(p, y, r):
    """UE FRotationMatrix rows (images of local X, Y, Z), degrees."""
    sp, cp = math.sin(math.radians(p)), math.cos(math.radians(p))
    sy, cy = math.sin(math.radians(y)), math.cos(math.radians(y))
    sr, cr = math.sin(math.radians(r)), math.cos(math.radians(r))
    return [[cp * cy, cp * sy, sp], [sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp], [-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp]]


def to_ue(yaw, pitch, roll, R=None):
    R = R or mat_model(yaw, pitch, roll)
    F = (1, -1, 1)
    Rue = [[F[i] * R[i][j] * F[j] for j in range(3)] for i in range(3)]
    ax = [[Rue[i][k] for i in range(3)] for k in range(3)]          # images of local X, Y, Z (columns)
    X, Y, Z = ax
    uy = math.degrees(math.atan2(X[1], X[0]))
    up = math.degrees(math.atan2(X[2], math.hypot(X[0], X[1])))
    y0 = ue_rows(up, uy, 0)[1]
    ur = math.degrees(math.atan2(sum(Z[i] * y0[i] for i in range(3)), sum(Y[i] * y0[i] for i in range(3))))
    rows = ue_rows(up, uy, ur)
    err = max(abs(rows[k][i] - ax[k][i]) for k in range(3) for i in range(3))
    assert err < 1e-6, (yaw, pitch, roll, err)
    return round(up, 4), round(uy, 4), round(ur, 4)


pieces = []


def put(key, x, y, z, yaw=0, pitch=0, roll=0, s=(1, 1, 1), mat='', group='in', flags=SOLID | SHADOW, note='', axes=None):
    """axes: the images of the mesh's own x, y and z in the model (a right-handed turn), in place of yaw, pitch and roll."""
    if not isinstance(s, (tuple, list)):
        s = (s, s, s)
    lo, hi = bounds(key)
    R = [[axes[j][i] for j in range(3)] for i in range(3)] if axes else mat_model(yaw, pitch, roll)
    xs, ys = [], []
    for cx in (lo[0], hi[0]):
        for cy in (lo[1], hi[1]):
            for cz in (lo[2], hi[2]):
                v = (cx * s[0], cy * s[1], cz * s[2])
                w = [sum(R[i][k] * v[k] for k in range(3)) for i in range(3)]
                xs.append(x + w[0]); ys.append(y + w[1])
    pieces.append({'key': key, 'x': x, 'y': y, 'z': z, 'yaw': yaw, 'pitch': pitch, 'roll': roll, 's': list(s), 'mat': mat, 'group': group,
                   'flags': flags, 'note': note, 'box': [min(xs), max(xs), min(ys), max(ys)], 'ue': to_ue(yaw, pitch, roll, R), 'R': R})


def cube(x0, x1, y0, y1, z0, z1, mat, group='in', flags=SOLID | SHADOW, note=''):
    put(CUBE, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, s=(x1 - x0, y1 - y0, z1 - z0), mat=mat, group=group, flags=flags, note=note)


def segs(y0, y1):
    """[y0, y1] cut at the ramp so each part is flat, tilted or lifted."""
    out, cuts = [], [y0] + [c for c in (RAMP_Y0, RAMP_Y1) if y0 < c < y1] + [y1]
    for a, b in zip(cuts, cuts[1:]):
        out.append((a, b, 'ramp' if RAMP_Y0 <= a and b <= RAMP_Y1 else 'in'))
    return out


# ---------------------------------------------------------------- the mountain (outside)
rnd = random.Random(1986)
# Round 5 (hovedøkten: «fra 120 m en lys kloss på 24 m»): a mesa's edge some 110 m wide and 30-35 m high, in depth: the main face over
# the portal, a second, higher basalt rim behind it (the top uneven), two lower faces beside the main one, shoulders falling away to
# both sides, ledges and fallen blocks at the foot and a talus apron. ext pieces: z is over the lowest ground under them minus SINK.
EXT = SOLID | SHADOW | USE
lb = bounds('Basalt')
def basalt(x, y, sc, yaw, note, under=1.0):
    """The basalt cliff stands on its own z = 0 with 8.3 m (unscaled) of foot below: its foot goes `under` metres under the sink."""
    put('Basalt', x, y, -lb[0][2] * sc - under, yaw=yaw, s=sc, group='ext', flags=EXT, note=note)
put('Cliff03', 0.5, 16.5, 0.0, yaw=0, s=0.88, group='ext', flags=EXT, note='the mountain: the main face behind the hill')
put('Cliff03', -23.0, 24.0, 0.0, yaw=18, s=0.70, group='ext', flags=EXT, note='the west face, set back')
put('Cliff03', 25.0, 25.0, 0.0, yaw=-24, s=0.62, group='ext', flags=EXT, note='the east face, set back')
basalt(-12.0, 44.0, 1.15, 180, 'the rim behind, west')
basalt(24.0, 40.0, 1.0, 160, 'the rim behind, east')
basalt(-44.0, 30.0, 0.8, 70, 'the west end')
basalt(46.0, 32.0, 0.7, -110, 'the east end')
put('Cliff02', -36.0, 13.0, 0.0, yaw=30, s=1.2, group='ext', flags=EXT, note='the west shoulder')
put('Cliff02', 38.0, 14.0, 0.0, yaw=-150, s=1.1, group='ext', flags=EXT, note='the east shoulder')
put('Cliff02', -52.0, 11.0, 0.0, yaw=50, s=0.75, group='ext', flags=EXT, note='the west shoulder, falling away')
put('Cliff02', 54.0, 12.0, 0.0, yaw=-130, s=0.7, group='ext', flags=EXT, note='the east shoulder, falling away')
for x, y, sc, yw, side in ((-13.0, 8.5, 1.0, 8, 'west'), (13.5, 9.0, 0.95, -6, 'east'), (-28.0, 7.5, 1.15, 15, 'west'), (30.0, 8.0, 1.1, -12, 'east'),
                           (-45.0, 7.0, 0.9, 30, 'west'), (46.0, 8.0, 0.85, -30, 'east')):
    put('Cliff01', x, y, 0.0, yaw=yw, s=sc, group='ext', flags=EXT, note='a ledge at the foot, %s %d' % (side, abs(x)))
for x, y, sc, yw in ((-6.4, 5.2, 0.24, 30), (8.2, 6.2, 0.2, -50), (-19.5, 5.8, 0.22, 110), (21.0, 6.5, 0.2, 10),
                     (-33.0, 5.5, 0.26, 70), (35.0, 6.0, 0.24, -20), (-48.0, 6.0, 0.2, 140), (50.0, 6.8, 0.22, 35)):
    put('Slab', x, y, 0.0, yaw=yw, roll=rnd.uniform(-8, 8), s=sc, group='ext', flags=EXT, note='a fallen block')
n_talus = 0
while n_talus < 44:
    x = rnd.choice((-1, 1)) * rnd.uniform(5.5, 56.0)
    y = 4.4 + rnd.uniform(0.0, 4.0) + max(0.0, abs(x) - 12.0) * 0.06
    if math.hypot(x - TAG[0], y - TAG[1]) < 3.0 or math.hypot(x - F10[0], y - F10[1]) < 3.0:
        continue
    put('Rock', x, y, 0.0, yaw=rnd.uniform(0, 360), pitch=rnd.uniform(-12, 12), s=rnd.uniform(0.4, 1.3), group='ext', flags=SOLID | SHADOW, note='talus')
    n_talus += 1

# ---------------------------------------------------------------- the drift
for a, b, g in segs(DRIFT_Y0 - 0.3, DRIFT_Y1 + 0.3):
    cube(-SHELL_X, SHELL_X, a, b, -0.30, 0.0, 'floor', g, SOLID | SHADOW | FLOOR, 'the drift floor')
    # round 5: the drift's shell is bare rock where the lagging gapes (still opaque and light-tight; only the room's stays black)
    cube(-SHELL_X - SHELL_T, -SHELL_X, a, b, -0.35, SHELL_TOP + 0.02, 'rockin', g, SHADOW, 'shell west, rock')
    cube(SHELL_X, SHELL_X + SHELL_T, a, b, -0.35, SHELL_TOP + 0.02, 'rockin', g, SHADOW, 'shell east, rock')
    cube(-SHELL_X - SHELL_T, SHELL_X + SHELL_T, a, b, SHELL_TOP, SHELL_TOP + SHELL_T, 'rockin', g, SHADOW, 'shell roof, rock')
# Round 5: the lagging as single rough boards (Spanish Cottage SM_Beam_D, our dark timber) with gaps between them, some gone, two
# stretches where the lower boards fell out and the rock shows (round 4: one plank panel a wall and one laid flat as the roof).
bd = bounds('Board')
BOARD_L, BOARD_W, BOARD_T = bd[1][1] - bd[0][1], bd[1][0] - bd[0][0], bd[1][2] - bd[0][2]
WALL_IN, ROOF_IN = 1.0, CAP_Z + 0.09              # the boards' inner face on the walls (x), their underside on the caps (z)
BARE = {(-1, 1): (0.0, 1.15), (1, 3): (0.55, 1.5)}  # (side, stretch): the lower boards gone between these heights, rock behind
stretches = [(DRIFT_Y0, 3.5), (3.5, RAMP_Y0), (RAMP_Y0, RAMP_Y1), (RAMP_Y1, TIMBER_END)]
for k, (a_, b_) in enumerate(stretches):
    g = 'ramp' if (a_, b_) == (RAMP_Y0, RAMP_Y1) else 'in'
    ln = (b_ - a_) * 0.985
    ym = (a_ + b_) / 2
    for side in (-1, 1):
        z = 0.03
        bare = BARE.get((side, k))
        while z < POST_TOP - 0.05:
            w = rnd.uniform(0.17, 0.24)
            if not (bare and bare[0] - 0.05 < z + w / 2 < bare[1]) and rnd.random() > 0.08:
                # on edge: its length along the drift, its width up, its thickness out into the wall
                ax = ((0, 0, 1), (0, 1, 0), (-1, 0, 0)) if side < 0 else ((0, 0, 1), (0, -1, 0), (1, 0, 0))   # (own z, the thickness, into the rock)
                put('Board', side * (WALL_IN + rnd.uniform(-0.015, 0.02)), ym + rnd.uniform(-0.04, 0.04), z + w / 2, axes=ax,
                    s=(w / BOARD_W, ln / BOARD_L * rnd.uniform(0.96, 1.0), 0.065 / BOARD_T), group=g, note='lagging %s' % ('west' if side < 0 else 'east'))
            z += w + rnd.uniform(0.015, 0.065)
        if bare:   # the rock that came through, and a board or two fallen to the floor below it
            put('Rock', side * (SHELL_X + 0.12), ym, -0.2 + bare[0], yaw=rnd.choice((0, 180)) + rnd.uniform(-12, 12), s=(0.42, 0.5, 0.42), note='rock through the lagging')
            for f in range(2):
                put('Board', side * rnd.uniform(0.7, 0.85), ym + rnd.uniform(-0.6, 0.6), 0.01 + 0.07 * f, yaw=rnd.uniform(-8, 8), roll=side * rnd.uniform(4, 12),
                    s=(0.2 / BOARD_W, ln * rnd.uniform(0.5, 0.8) / BOARD_L, 0.065 / BOARD_T), group=g, flags=SHADOW, note='a lagging board fallen')
    # the roof: boards along the drift over the caps, side by side with gaps, a few gone (the rock roof shows)
    x = -SHELL_X + 0.03
    while x < SHELL_X - 0.12:
        w = rnd.uniform(0.13, 0.2)
        if rnd.random() > 0.1:
            put('Board', x + w / 2, ym + rnd.uniform(-0.05, 0.05), ROOF_IN + rnd.uniform(0.0, 0.012), pitch=rnd.uniform(-2.5, 2.5), roll=rnd.uniform(-0.5, 0.5),
                s=(w / BOARD_W, ln / BOARD_L * rnd.uniform(0.95, 1.0), 0.06 / BOARD_T), group=g, note='roof lagging')
        x += w + rnd.uniform(0.02, 0.07)
po, lo_ = bounds('Post'), bounds('Log')
post_h = po[1][2] - po[0][2]
log_l = lo_[1][2] - lo_[0][2]
sets = [DRIFT_Y0 + 0.35 + 1.6 * i for i in range(8)]
for i, y in enumerate(sets):
    lean = rnd.uniform(-2.5, 2.5)
    for s in (-1, 1):
        put('Post', s * POST_X, y, -0.05, pitch=lean * 0.4, roll=s * 2.0, s=(1.05, 1.05, (POST_TOP + 0.05) / post_h), note='set %d post' % i)
    # the cap: the log laid across (its length is its z): pitched a quarter so it runs along x
    put('Log', -1.0, y, CAP_Z, pitch=90, s=(1.4, 1.4, 2.0 / log_l), note='set %d cap' % i)
# a set that gave way: its cap down at one end, propped
put('Log', -0.95, TIMBER_END + 0.6, 1.2, pitch=58, roll=12, s=(1.4, 1.4, 2.1 / log_l), note='a cap fallen at the end of the timbering')
# the bare rock of the drift's last part and the room's walls: broken rock in front of the shell
rb = bounds('Rock')


def rock_wall(x, y, face, sc, yaw):
    """A rock whose inward face is at the wall line: x, y the wall point, face the inward normal (model)."""
    half = 0.5 * min(rb[1][0] - rb[0][0], rb[1][1] - rb[0][1]) * sc
    put('Rock', x - face[0] * half * 0.85, y - face[1] * half * 0.85, -0.15, yaw=yaw, s=(sc, sc, sc * rnd.uniform(0.9, 1.15)), note='rock wall')


for y in (12.4, 13.6, 14.6):
    rock_wall(-0.95, y, (1, 0), rnd.uniform(0.75, 0.9), rnd.uniform(0, 360))
    rock_wall(0.95, y, (-1, 0), rnd.uniform(0.75, 0.9), rnd.uniform(0, 360))
# ties and the rails (the rails pulled for scrap past the timbering: the ties stay)
ti = bounds('Tie')
tie_l = ti[1][1] - ti[0][1]
y = DRIFT_Y0 + 0.2
while y < ROOM_Y0 + 3.6:
    put('Tie', 0.0 + rnd.uniform(-0.04, 0.04), y, 0.0, yaw=90 + rnd.uniform(-5, 5), s=(1.2, 0.95 / tie_l, 0.5), note='tie', flags=SHADOW)
    y += rnd.uniform(0.55, 0.68)
ba = bounds('Bar')
bar_l = ba[1][0] - ba[0][0]
for a, b in ((DRIFT_Y0 + 0.1, RAMP_Y0), (RAMP_Y0, RAMP_Y1), (RAMP_Y1, TIMBER_END - 0.4)):
    for s in (-1, 1):
        put('Bar', s * 0.25, a, 0.07, yaw=90, s=((b - a) / bar_l, 0.4, 0.55), mat='rust', group='ramp' if a == RAMP_Y0 else 'in', note='rail', flags=SHADOW)
put('Bar', 0.38, 18.0 - 3.0, 0.06, yaw=97, s=(2.6 / bar_l, 0.4, 0.55), mat='rust', note='a loose rail in the room', flags=SHADOW)

# ---------------------------------------------------------------- the room
X0, X1, Y0, Y1 = ROOM_X0, ROOM_X1, ROOM_Y0, ROOM_Y1
GW = X0 - 1.9   # the gallery's back
F = 0.35        # the shell stands this far out of the room's wall line (the rocks fill between)
fx0, fx1, fy0, fy1 = X0 - F, X1 + F, Y0, Y1 + F
wx0, wx1, wy0, wy1 = WINZE
for a, b, c, d in ((fx0, fx1, fy0 - 0.3, wy0), (fx0, fx1, wy1, fy1), (fx0, wx0, wy0, wy1), (wx1, fx1, wy0, wy1)):
    cube(a, b, c, d, -0.30, 0.0, 'floor', 'in', SOLID | SHADOW | FLOOR, 'the room floor')
cube(GW, fx0, GALLERY[0] - 0.4, GALLERY[1] + 0.4, -0.30, 0.0, 'floor', 'in', SOLID | SHADOW | FLOOR, 'the caved drift floor')
H = ROOM_H + 0.3
cube(fx0 - 0.1, fx0, fy0, GALLERY[0] - 0.4, -0.35, H, 'black', 'in', SHADOW, 'room shell west')
cube(fx0 - 0.1, fx0, GALLERY[1] + 0.4, fy1, -0.35, H, 'black', 'in', SHADOW, 'room shell west')
cube(GW - 0.1, GW, GALLERY[0] - 0.4, GALLERY[1] + 0.4, -0.35, H, 'black', 'in', SHADOW, 'gallery shell end')
cube(GW, fx0, GALLERY[0] - 0.5, GALLERY[0] - 0.4, -0.35, H, 'black', 'in', SHADOW, 'gallery shell')
cube(GW, fx0, GALLERY[1] + 0.4, GALLERY[1] + 0.5, -0.35, H, 'black', 'in', SHADOW, 'gallery shell')
cube(fx1, fx1 + 0.1, fy0, fy1, -0.35, H, 'black', 'in', SHADOW, 'room shell east')
cube(fx0 - 0.1, fx1 + 0.1, fy1, fy1 + 0.1, -0.35, H, 'black', 'in', SHADOW, 'room shell back')
cube(fx0 - 0.1, -SHELL_X - SHELL_T, fy0 - 0.1, fy0, -0.35, H, 'black', 'in', SHADOW, 'room shell front')
cube(SHELL_X + SHELL_T, fx1 + 0.1, fy0 - 0.1, fy0, -0.35, H, 'black', 'in', SHADOW, 'room shell front')
cube(-SHELL_X - SHELL_T, SHELL_X + SHELL_T, fy0 - 0.1, fy0, SHELL_TOP, H, 'black', 'in', SHADOW, 'room shell over the drift')
cube(GW - 0.1, fx1 + 0.1, fy0 - 0.1, fy1 + 0.1, H, H + 0.1, 'black', 'in', SHADOW, 'room shell roof')
# the winze: black under the floor and down its sides
cube(wx0, wx1, wy0, wy1, WINZE_TOP - 0.1, WINZE_TOP, 'black', 'in', 0, 'the winze: its black')
for a, b, c, d in ((wx0, wx1, wy0, wy0 + 0.04), (wx0, wx1, wy1 - 0.04, wy1), (wx0, wx0 + 0.04, wy0, wy1), (wx1 - 0.04, wx1, wy0, wy1)):
    cube(a, b, c, d, WINZE_TOP, -0.01, 'black', 'in', 0, 'the winze: its sides')
# rock walls round the room (not across the drift's mouth, nor the gallery's)
for y in (15.9, 19.9, 21.4):
    rock_wall(X0, y, (1, 0), rnd.uniform(1.0, 1.25), rnd.uniform(0, 360))
for y in (15.9, 17.5, 19.2, 20.8):
    rock_wall(X1, y, (-1, 0), rnd.uniform(1.0, 1.25), rnd.uniform(0, 360))
for x in (-2.2, -0.6, 1.0, 2.6):
    rock_wall(x, Y1, (0, -1), rnd.uniform(1.0, 1.25), rnd.uniform(0, 360))
for x in (-2.3, 2.6):
    rock_wall(x, Y0, (0, 1), rnd.uniform(0.95, 1.15), rnd.uniform(0, 360))
# overhead: slabs hanging under the black roof
for x, y, sc in ((-1.6, 17.2, 0.16), (1.6, 20.6, 0.15), (0.2, 21.4, 0.13)):
    put('Slab', x, y, ROOM_H + 0.05, yaw=rnd.uniform(0, 180), roll=180, s=sc, note='rock overhead')
# stulls: two sets across the room
for y, xa, xb in ((16.8, -1.6, 1.8), (20.9, -2.4, 2.9)):
    for x in (xa, xb):
        put('Post', x, y, -0.05, roll=rnd.uniform(-2, 2), s=(1.25, 1.25, (ROOM_H - 0.12) / post_h), note='stull post')
    put('Log', xa - 0.35, y, ROOM_H - 0.05, pitch=90, s=(1.6, 1.6, (xb - xa + 0.7) / log_l), note='stull cap')
# the winze's collar, its windlass frame and the plank across
for a, b, yy, along in ((wx0 - 0.1, wx1 + 0.1, wy0 - 0.06, 'x'), (wx0 - 0.1, wx1 + 0.1, wy1 + 0.06, 'x')):
    put('Log', a, yy, 0.05, pitch=90, s=(1.3, 1.3, (b - a) / log_l), note='winze collar')
for xx in (wx0 - 0.06, wx1 + 0.06):   # the collar's sides: laid along y (a quarter about y, then a quarter about z)
    put('Log', xx, wy0 - 0.1, 0.05, yaw=90, pitch=90, s=(1.3, 1.3, (wy1 - wy0 + 0.2) / log_l), note='winze collar side')
for xx in (wx0 - 0.12, wx1 + 0.12):
    put('Post', xx, (wy0 + wy1) / 2, -0.05, s=(1.15, 1.15, 1.7 / post_h), note='windlass post')
put('Log', wx0 - 0.3, (wy0 + wy1) / 2, 1.62, pitch=90, s=(1.2, 1.2, (wx1 - wx0 + 0.6) / log_l), note='windlass bar')
be = bounds('Beam')
beam_l = be[1][0] - be[0][0]
put('Beam', (wx0 + wx1) / 2, PLANK_Y, 0.92, roll=2, s=(1.85 / beam_l, 0.2, 0.9), note='the plank nailed across')
for xx in (wx0 - 0.02, wx1 + 0.02):
    put('Post', xx, PLANK_Y + 0.06, -0.05, s=(0.8, 0.8, 1.05 / post_h), note='the plank\'s stake')
# the caved side drift: a broken set in its mouth, rubble up to it and spilling in
put('Post', X0 - 0.15, GALLERY[0], -0.05, roll=4, s=(1.1, 1.1, 2.0 / post_h), note='gallery post')
put('Post', X0 - 0.2, GALLERY[1], -0.05, pitch=-14, roll=-9, s=(1.1, 1.1, 1.8 / post_h), note='gallery post, leaning')
put('Log', X0 - 0.2, GALLERY[0] - 0.2, 0.55, yaw=90, pitch=72, roll=0, s=(1.3, 1.3, 2.0 / log_l), note='gallery cap, down')
for i in range(9):
    sc = rnd.uniform(0.32, 0.6)
    put('Rock', X0 - rnd.uniform(-0.2, 1.4), rnd.uniform(GALLERY[0], GALLERY[1]), -0.25 + 0.4 * (i % 3), yaw=rnd.uniform(0, 360), pitch=rnd.uniform(-30, 30), s=sc, note='rubble')
for i in range(5):
    put('Pebbles', X0 + rnd.uniform(0.0, 1.0), rnd.uniform(GALLERY[0] - 0.4, GALLERY[1] + 0.5), 0.0, yaw=rnd.uniform(0, 360), s=rnd.uniform(0.9, 1.3), flags=0, note='spilt gravel')
for i in range(7):
    put('Pebbles', rnd.uniform(X0 + 0.5, X1 - 0.5), rnd.uniform(Y0 + 0.4, Y1 - 0.5), 0.0, yaw=rnd.uniform(0, 360), s=rnd.uniform(0.8, 1.2), flags=0, note='gravel')
# what was left: the ore car on its side, the boards, a shovel, a dead lantern on a nail
CAR = (-1.55, 20.2)
put('Car', CAR[0], CAR[1], 0.0, yaw=-78, note='the ore car on its side')
STACK = (2.55, 21.0)
put('Stack', STACK[0], STACK[1], 0.0, yaw=90, note='old boards')
put('Shovel', 2.1, 16.0, 0.02, yaw=-35, note='a shovel')
put('Shovel', -2.5, 18.7, 0.25, yaw=95, pitch=-62, roll=0, note='a shovel against the wall')
put('Lantern', -1.6 + 0.13, 16.8, 1.72, note='a dead lantern on a nail', flags=SHADOW)

# ---------------------------------------------------------------- walk boxes and the truck's (model metres; x0, x1, y0, y1, height, walk, truck)
car_box = next(p['box'] for p in pieces if p['note'] == 'the ore car on its side')
stack_box = next(p['box'] for p in pieces if p['note'] == 'old boards')
BLOCKS = [
 ('the winze, its collar and the plank', wx0 - 0.2, wx1 + 0.2, PLANK_Y - 0.05, wy1 + 0.18, 1.7, True, False),
 ('the caved drift\'s rubble', X0 - 0.4, X0 + 0.55, GALLERY[0] - 0.25, GALLERY[1] + 0.25, 1.2, True, False),
 ('the ore car in the room', car_box[0], car_box[1], car_box[2], car_box[3], 0.8, True, False),
 ('the old boards in the room', stack_box[0], stack_box[1], stack_box[2], stack_box[3], 0.55, True, False),
 ('the stull posts, south', -1.75, -1.45, 16.65, 16.95, ROOM_H, True, False),
 ('the stull posts, south east', 1.65, 1.95, 16.65, 16.95, ROOM_H, True, False),
]
# the truck: the mountain's blocks, each no bigger than its drawn footprint at the ground (cave_preview.py measures them)
FOOT = json.loads((WORK / 'footprints.json').read_text()) if (WORK / 'footprints.json').exists() else {}
for p in pieces:
    if p['group'] == 'ext' and p['key'] in ('Cliff03', 'Cliff02', 'Basalt', 'Cliff01', 'Slab'):
        b = FOOT.get(p['note'] + '@%.1f,%.1f' % (p['x'], p['y']), p['box'])
        BLOCKS.append(('the mountain: ' + p['note'].replace('the mountain: ', ''), b[0], b[1], b[2], b[3], 4.0, False, True))
# and its core over the mine, where the main face's foot is narrower than the rock over it (no way in under the overhang to the shell)
BLOCKS.append(('the mountain: its core over the mine', -6.0, 6.0, 6.5, 24.0, 4.0, False, True))


# the mountain's rock is cut away inside these (its material clips where it stands in the mine's hollow; the shell is just outside):
# x0, x1, y0, y1, z0, z1, lifted (past the ramp)
CLIPS = [(-SHELL_X + 0.01, SHELL_X - 0.01, DRIFT_Y0 - 0.25, ROOM_Y0 - 0.05, -0.5, SHELL_TOP - 0.01, 0),
         (fx0 + 0.01, fx1 - 0.01, fy0 - 0.05, fy1 - 0.01, -0.5, H - 0.01, 1),
         (GW + 0.01, fx0 + 0.05, GALLERY[0] - 0.39, GALLERY[1] + 0.39, -0.5, H - 0.01, 1)]


def emit():
    keys = list(MESHES)
    mats = list(MATS)
    L = ['// GENERATED by Tools/landplaces/mine/cave_layout.py (LAND-PLACES-MINE runde 4): do not edit by hand, run it again.',
         '// Model metres (x east, y into the mountain, z over the sill); rotations already in UE\'s FRotator (pitch, yaw, roll) under the',
         '// model\'s root; Group 0: on its own lowest ground (minus Sink), 1: on the sill (+ the ramp\'s lift past it), 2: tilted with the ramp.',
         'constexpr double CaveDriftY0=%r,CaveDriftY1=%r,CaveRoomX0=%r,CaveRoomX1=%r,CaveRoomY0=%r,CaveRoomY1=%r,CaveRoomH=%r;' % (DRIFT_Y0, DRIFT_Y1, ROOM_X0, ROOM_X1, ROOM_Y0, ROOM_Y1, ROOM_H),
         'constexpr double CaveWinzeX0=%r,CaveWinzeX1=%r,CaveWinzeY0=%r,CaveWinzeY1=%r,CaveWinzeTop=%r,CavePlankY=%r;' % (WINZE + (WINZE_TOP, PLANK_Y)),
         'constexpr double CaveRampY0=%r,CaveRampY1=%r,CaveSink=%r,CaveShellX=%r,CaveShellTop=%r;' % (RAMP_Y0, RAMP_Y1, SINK, SHELL_X, SHELL_TOP),
         'constexpr double CaveZoneDrift[4]={%r,%r,%r,%r},CaveZoneRoom[4]={%r,%r,%r,%r};' % (ZONE_DRIFT + ZONE_ROOM),
         'const TCHAR* const CaveMeshes[]={%s};' % ','.join('TEXT("%s")' % MESHES[k] for k in keys),
         'const TCHAR* const CaveMats[]={%s};' % ','.join('TEXT("%s")' % MATS[k] for k in mats),
         'const double CaveClips[][7]={%s};' % ','.join('{%s}' % ','.join('%r' % round(v, 4) for v in c) for c in CLIPS),
         'const FCavePiece CavePieces[]={']
    for p in pieces:
        pt, yw, rl = p['ue']
        L.append(' {%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.5f,%.5f,%.5f,%.3f,%.3f,%.3f,%.3f},   // %s' % (
            keys.index(p['key']), mats.index(p['mat']), GROUPS[p['group']], p['flags'], p['x'], p['y'], p['z'], pt, yw, rl, p['s'][0], p['s'][1], p['s'][2],
            p['box'][0], p['box'][1], p['box'][2], p['box'][3], p['note']))
    L.append('};')
    L.append('const FBlock CaveBlocks[]={')
    for b in BLOCKS:
        L.append(' {TEXT("%s"),%.3f,%.3f,%.3f,%.3f,%.2f,%s,%s,false},' % (b[0].replace('"', ''), b[1], b[2], b[3], b[4], b[5], 'true' if b[6] else 'false', 'true' if b[7] else 'false'))
    L.append('};')
    SRC.write_text('\n'.join(L) + '\n')
    WORK.mkdir(parents=True, exist_ok=True)
    (WORK / 'cave_layout.json').write_text(json.dumps({'meshes': MESHES, 'survey': SURVEY_NAME, 'pieces': pieces, 'blocks': BLOCKS,
                                                      'zones': [ZONE_DRIFT, ZONE_ROOM], 'clips': CLIPS, 'tag': TAG, 'f10': F10}, indent=1))
    print('pieces', len(pieces), 'blocks', len(BLOCKS), '->', SRC)


if __name__ == '__main__':
    emit()
