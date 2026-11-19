"""Alderete Farm V2: the house furnished (ALDERETE-V2-20261119 runde 2). Own models, in Git; the old one-storey house's pieces again.

The furniture of the one-storey house (unreal/ArtSource/Lived/house/build_house.py: iron bed, nightstand, wardrobe, dresser with its
mirror, kitchen counter with the sink, stove, fridge, table and chairs, sofa, chest with the TV, the wood stove, the rocking chair, the
steel shelves with their boxes, the basin and the toilet) built again piece by piece, in its materials (/Game/Lived/Farm/Materials
M_House_*, /Game/FarmBuildings/Materials M_Farm_*), and stood in V2's rooms (plan.py: x 0..12 east, y 0 front to 9 back, h over the
floor of plan 01, upstairs on 2.80). Every piece stands with its back to a wall (or free, a table), on its storey's floor, out of the
walls, the door swings (1.15 m either side of every door), the free openings, the stairs and the walker's lines of every route of the
plan (radius .27), and clear of what the house's dressing set (SM_Yard_HouseDressingV2) already has on the walls.

  python3 furniture.py --check            the layout and its rules, without Blender
  python3 furniture.py --cpp > ../../Source/Signal47/Private/S47AldereteFurnitureRows.inl   the walker's boxes for S47FarmHouseV2
  blender -b -t 4 --python-exit-code 1 --python furniture.py           SM_Alderete_Furnishings and SM_Alderete_LitPanes, FBX + contract

Out: S47_ALDERETE_FURNITURE_OUT (default ~/Assets/alderete-furniture-unreal), with Export/*.fbx, furniture-contract.json and
furniture-materials.json; import with furniture_import.py into /Game/AldereteV2/Furniture.

The mesh frame is V2's (prepare.py): mesh (x, y, z) = plan (x - 6, y - 4.5, h), placed by S47FarmBuildings on the shell's own pivot.
SM_Alderete_LitPanes is the lit glass of five windows downstairs (M_Farm_WindowLit, one-sided, facing out), shown after dusk only.
"""
import json
import math
import os
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import plan as P  # noqa: E402

OUT = Path(os.environ.get('S47_ALDERETE_FURNITURE_OUT', str(Path.home() / 'Assets/alderete-furniture-unreal')))
WOOD, STEEL, LIT = 'M_Farm_Wood', 'M_Farm_Steel', 'M_Farm_WindowLit'
CAB, CHINA, IRON, MATTRESS, CURTAIN, SOFA, RUG, TV, KNOB, BEAM, CARD = ('M_House_CabPaint', 'M_House_China', 'M_House_Iron',
    'M_House_Mattress', 'M_House_Curtain', 'M_House_Sofa', 'M_House_Rug', 'M_House_TV', 'M_House_Knob', 'M_House_Beam', 'M_Lived_Card')
UVSCALE = {WOOD: 3., STEEL: 3., CAB: 1.5, SOFA: 1., RUG: 1., BEAM: 2., CARD: 1.}
RADIUS = .27
F2 = P.FLOOR2


# ---------------------------------------------------------------- pieces: local frame u along the wall, v out of it, h up
class Piece:
    def __init__(self, name, storey, x, y, face, room):
        self.name, self.storey, self.x, self.y, self.face, self.room = name, storey, x, y, face, room
        self.ops = []          # (kind, args) in the local frame
        self.foot = None       # (u0, u1, v0, v1): what holds one on foot
        self.tall = 2.0        # its height over the floor

    def plan(self, u, v):
        fx, fy = self.face
        rx, ry = fy, -fx
        return self.x + u * rx + v * fx, self.y + u * ry + v * fy

    def rect(self, u0, u1, v0, v1):
        a, b = self.plan(u0, v0), self.plan(u1, v1)
        return min(a[0], b[0]), max(a[0], b[0]), min(a[1], b[1]), max(a[1], b[1])

    def h0(self):
        return 0.0 if self.storey == 1 else F2

    def box(self, mat, u0, u1, h0, h1, v0, v1, bevel=0.):
        self.ops.append(('box', (mat, u0, u1, h0, h1, v0, v1, bevel)))

    def lathe(self, mat, u, v, h, prof, sides=12):
        self.ops.append(('lathe', (mat, u, v, h, prof, sides)))

    def cyl(self, mat, u, v, h, r, length, sides=10):
        self.ops.append(('cyl', (mat, u, v, h, r, length, sides)))

    def tube(self, mat, pts, r, sides=5):
        self.ops.append(('tube', (mat, pts, r, sides)))

    def floor_quad(self, mat, u0, u1, v0, v1, h=.005):
        self.ops.append(('quad', (mat, [(u0, h, v0), (u1, h, v0), (u1, h, v1), (u0, h, v1)], (0, 1, 0))))


def legs_table(p, u0, u1, v0, v1, h, top=.04):
    p.box(WOOD, u0, u1, h - top, h, v0, v1, .006)
    for u in (u0 + .04, u1 - .04):
        for v in (v0 + .04, v1 - .04):
            p.box(WOOD, u - .022, u + .022, 0, h - top, v - .022, v + .022)


def chair_at(p, u, v, back):
    """A kitchen chair, seat .40 at .45, its back on the side `back` (+1: +v, -1: -v): build_house.py chair()."""
    p.box(WOOD, u - .2, u + .2, .435, .465, v - .2, v + .2, .004)
    for a in (-.17, .17):
        for b in (-.17, .17):
            p.box(WOOD, u + a - .016, u + a + .016, 0, .44, v + b - .016, v + b + .016)
    for a in (-.17, .17):
        p.box(WOOD, u + a - .016, u + a + .016, .45, .9, v + back * .18 - .016, v + back * .18 + .016)
    for k in range(4):
        p.box(WOOD, u - .17, u + .17, .54 + k * .1, .58 + k * .1, v + back * .18 - .006, v + back * .18 + .006)


def chair(name, storey, x, y, face, room, rocker=False):
    """Free-standing: the sitter looks along face; its back toward -face."""
    p = Piece(name, storey, x, y, face, room)
    chair_at(p, 0, 0, -1)
    if rocker:
        for a in (-.2, .2):
            p.box(WOOD, a - .015, a + .015, 0, .025, -.3, .3, .006)
    p.foot = (-.22, .22, -.3 if rocker else -.22, .3 if rocker else .22)
    p.tall = .9
    return p


def table(name, storey, x, y, face, room, w, d, h=.76):
    p = Piece(name, storey, x, y, face, room)
    legs_table(p, -w / 2, w / 2, -d / 2, d / 2, h)
    p.foot = (-w / 2, w / 2, -d / 2, d / 2)
    p.tall = h
    return p


def bed(name, storey, x, y, face, room):
    """build_house.py's iron bed: the headboard on the wall (v 0), 2.0 long, 1.45 wide; a blanket thrown back."""
    p = Piece(name, storey, x, y, face, room)
    W, L = .725, 2.0
    v0, v1 = .02, L
    for u in (-W, W):
        for v, h in ((v0, 1.15), (v1, .82)):
            p.cyl(IRON, u, v, 0, .016, h, 8)
    for v, h in ((v0, 1.13), (v1, .8)):
        p.box(IRON, -W, W, h - .018, h, v - .012, v + .012)
        p.box(IRON, -W, W, h - .3, h - .285, v - .008, v + .008)
        for k in range(9):
            p.cyl(IRON, -W + (k + .5) * 2 * W / 9, v, h - .3, .006, .29, 5)
    for u in (-W, W):
        p.box(IRON, u - .012, u + .012, .3, .33, v0, v1)
    p.box(MATTRESS, -W + .03, W - .03, .33, .5, v0 + .04, v1 - .04, .04)
    for j in range(14):
        v = v0 + 1.0 + j * .07 - 1.0 + .95
        h = .515 + .012 * math.sin(j * 1.3)
        p.box(CURTAIN, -W, W, h, h + .016, v, v + .075, .004)
    p.box(MATTRESS, -W + .12, W - .12, .5, .6, v0 + .08, v0 + .5, .05)
    p.foot = (-W - .02, W + .02, 0, L + .03)
    p.tall = 1.15
    return p


def nightstand(name, storey, x, y, face, room):
    p = Piece(name, storey, x, y, face, room)
    legs_table(p, -.225, .225, 0, .42, .58)
    p.box(WOOD, -.195, .195, .36, .5, .42, .6, .004)
    p.lathe(CHINA, 0, .2, .58, [(0, 0), (.038, 0), (.042, .09), (.038, .09), (0, .08)], 10)
    p.foot = (-.225, .225, 0, .6)
    p.tall = .68
    return p


def wardrobe(name, storey, x, y, face, room):
    p = Piece(name, storey, x, y, face, room)
    p.box(WOOD, -.59, .59, 0, 2.02, 0, .6, .008)
    p.box(WOOD, -.56, .56, .05, 1.98, .6, .605)
    p.box(WOOD, -.56, .01, .05, 1.98, .605, .63)
    p.box(WOOD, .17, .2, .05, 1.98, .61, 1.1, .004)          # the other door ajar
    p.foot = (-.59, .59, 0, 1.1)
    p.tall = 2.02
    return p


def dresser(name, storey, x, y, face, room, length=1.25, mirror=True):
    p = Piece(name, storey, x, y, face, room)
    a = length / 2
    p.box(WOOD, -a, a, 0, .86, 0, .52, .01)
    for k in range(3):
        p.box(WOOD, -a + .04, a - .04, .08 + k * .26, .31 + k * .26, .52, .54, .004)
        p.box(STEEL, -.13, .13, .2 + k * .26, .215 + k * .26, .54, .555)
    if mirror:
        p.box(WOOD, -.4, .4, 1.05, 1.82, 0, .025, .006)
        p.box('M_Farm_Glass', -.355, .355, 1.1, 1.77, .025, .028)
    p.lathe(CHINA, a - .3, .26, .86, [(0, 0), (.05, 0), (.05, .02), (.13, .09), (.14, .1), (0, .03)], 12)
    p.foot = (-a, a, 0, .56)
    p.tall = 1.82 if mirror else .86
    return p


def counter(name, storey, x, y, face, room, length, sink_u=0.):
    """build_house.py's kitchen counter with the sink: enamel cupboards, a wooden top at .90, drawers and steel pulls."""
    p = Piece(name, storey, x, y, face, room)
    a = length / 2
    p.box(CAB, -a, a, 0, .86, 0, .63, .008)
    p.box(WOOD, -a - .02, a + .02, .86, .9, -.0, .66, .004)
    n = max(1, int(length / .56))
    for i in range(n):
        u = -a + .04 + i * (length - .08) / n
        w = (length - .08) / n - .06
        p.box(WOOD, u, u + w, .1, .8, .63, .637, .003)
        p.box(STEEL, u + w - .1, u + w - .08, .62, .72, .637, .645)
    p.box(STEEL, sink_u - .37, sink_u + .37, .885, .905, .1, .54, .002)
    p.box(IRON, sink_u - .32, sink_u + .32, .902, .906, .15, .49)
    p.tube(STEEL, [(sink_u, .9, .05), (sink_u, .98, .05), (sink_u, 1.0, .16), (sink_u, .96, .24)], .012, 6)
    p.foot = (-a - .02, a + .02, 0, .66)
    p.tall = 1.0
    return p


def stove(name, storey, x, y, face, room):
    p = Piece(name, storey, x, y, face, room)
    p.box(CHINA, -.32, .32, 0, .92, 0, .65, .012)
    p.box(IRON, -.3, .3, .92, .93, .02, .63)
    for u, v in ((-.15, .17), (.15, .17), (-.15, .47), (.15, .47)):
        p.lathe(IRON, u, v, .93, [(.09, 0), (.09, .012), (.03, .016), (0, .016)], 12)
    p.box(CHINA, -.32, .32, .92, 1.14, 0, .04)
    p.box(IRON, -.25, .25, .2, .68, .65, .655, .002)
    p.box(STEEL, -.22, .22, .72, .74, .655, .675)
    p.foot = (-.32, .32, 0, .68)
    p.tall = 1.14
    return p


def fridge(name, storey, x, y, face, room):
    p = Piece(name, storey, x, y, face, room)
    p.box(CHINA, -.365, .365, 0, 1.55, 0, .67, .06)
    p.box(CHINA, -.335, .335, 1.55, 1.62, .02, .64, .03)
    p.box(STEEL, .17, .25, .98, 1.28, .67, .705, .01)
    p.box(WOOD, -.355, .355, .28, .285, .67, .675)
    p.foot = (-.365, .365, 0, .71)
    p.tall = 1.62
    return p


def sofa(name, storey, x, y, face, room, length=1.8):
    p = Piece(name, storey, x, y, face, room)
    a = length / 2
    p.box(SOFA, -a, a, .08, .44, .02, .86, .05)
    p.box(SOFA, -a, a, .44, .9, .02, .24, .05)
    for u in (-a, a - .18):
        p.box(SOFA, u, u + .18, .3, .68, .02, .86, .06)
    k = (length - .36) / 3
    for i in range(3):
        p.box(SOFA, -a + .18 + i * k, -a + .18 + (i + 1) * k - .01, .44, .54, .26, .84, .05)
    for u in (-a + .03, a - .09):
        for v in (.06, .78):
            p.box(WOOD, u, u + .06, 0, .08, v, v + .06)
    p.foot = (-a, a, 0, .86)
    p.tall = .9
    return p


def chest_tv(name, storey, x, y, face, room):
    p = Piece(name, storey, x, y, face, room)
    p.box(WOOD, -.34, .34, 0, .72, 0, .55, .012)
    p.box(WOOD, -.31, .31, .08, .66, .55, .57, .004)
    p.box(TV, -.3, .3, .72, 1.18, .05, .5, .012)
    p.box(IRON, -.25, .12, .78, 1.12, .5, .515, .012)
    for h in (1.05, .95):
        p.cyl(KNOB, .2, .515, h, .016, .015, 10)
    p.tube(STEEL, [(0, 1.18, .25), (-.2, 1.5, .25)], .003, 4)
    p.tube(STEEL, [(.05, 1.18, .25), (.28, 1.48, .25)], .003, 4)
    p.foot = (-.34, .34, 0, .57)
    p.tall = 1.5
    return p


def wood_stove(name, storey, x, y, face, room, ceiling):
    p = Piece(name, storey, x, y, face, room)
    p.lathe(IRON, 0, 0, .16, [(0, 0), (.26, 0), (.3, .05), (.3, .55), (.26, .6), (.2, .66), (.09, .7)], 16)
    for ang in (0, 2.09, 4.19):
        u, v = .2 * math.cos(ang), .2 * math.sin(ang)
        p.box(IRON, u - .02, u + .02, 0, .17, v - .02, v + .02)
    p.box(IRON, -.12, .12, .3, .56, .27, .31, .008)
    p.cyl(IRON, 0, 0, .85, .066, ceiling - .85, 12)
    for i in range(5):
        p.box(WOOD, -.55 + .0, -.55 + .32, .02 + .05 * (i % 2), .07 + .05 * (i % 2), -.25 + i * .1, -.21 + i * .1, .01)
    p.foot = (-.6, .32, -.32, .32)
    p.tall = ceiling
    return p


def steel_shelves(name, storey, x, y, face, room, length):
    import random
    rnd = random.Random(1986)
    p = Piece(name, storey, x, y, face, room)
    a = length / 2
    for h in (.1, .55, 1.0, 1.45, 1.9):
        p.box(STEEL, -a, a, h, h + .02, .02, .45)
    for u in (-a, 0, a - .02):
        for v in (.02, .43):
            p.box(STEEL, u, u + .02, 0, 1.95, v, v + .02)
    for h in (.12, .57, 1.02, 1.47):
        u = -a + .04
        while u < a - .3:
            d = rnd.uniform(.3, .55)
            if rnd.random() < .75 and u + d - .03 < a - .02:
                p.box(rnd.choice([CARD, CARD, CAB]), u, u + d - .03, h, h + rnd.uniform(.18, .36), .05, .42, .005)
            u += d
    p.foot = (-a, a, 0, .47)
    p.tall = 1.95
    return p


def boxes(name, storey, x, y, face, room):
    p = Piece(name, storey, x, y, face, room)
    p.box(CARD, -.25, .25, 0, .34, -.3, .3, .01)
    p.box(CARD, -.2, .2, .34, .56, -.22, .22, .01)
    p.foot = (-.25, .25, -.3, .3)
    p.tall = .56
    return p


def basin(name, storey, x, y, face, room):
    p = Piece(name, storey, x, y, face, room)
    p.box(CHINA, -.25, .25, .78, .92, 0, .33, .03)
    p.cyl(CHINA, 0, .15, 0, .05, .78, 10)
    p.box('M_Farm_Glass', -.25, .25, 1.25, 1.75, 0, .015)
    p.box(WOOD, -.28, .28, 1.22, 1.78, -.0, .01, .004)
    p.foot = (-.25, .25, 0, .33)
    p.tall = 1.78
    return p


def toilet(name, storey, x, y, face, room):
    p = Piece(name, storey, x, y, face, room)
    p.lathe(CHINA, 0, .4, 0, [(.14, 0), (.18, .26), (.16, .3), (.13, .3), (0, .12)], 12)
    p.box(CHINA, -.15, .15, .3, .72, 0, .18, .012)
    p.foot = (-.2, .2, 0, .6)
    p.tall = .72
    return p


# ---------------------------------------------------------------- the rooms of V2 (plan.py), and what stands in them
S, N, E_, W_ = (0, 1), (0, -1), (-1, 0), (1, 0)   # the way a piece faces: into the room from the south (front) wall is +y, ...
FRONT_IN, BACK_IN, WEST_IN, EAST_IN = P.OUTER, P.D - P.OUTER, P.OUTER, P.W - P.OUTER
HALL_W, HALL_E = 5.2 - P.INNER / 2, 6.8 + P.INNER / 2          # the hall walls' faces toward the rooms
MID_S, MID_N = 4.2 - P.INNER / 2, 4.2 + P.INNER / 2             # the wall between front and back rooms downstairs
UP_S = 5.8 - P.INNER / 2                                         # the upstairs hall wall's face toward the bedrooms
CEIL1 = F2 - .25                                                 # under the deck of plan 02


def layout():
    L = []
    # --- living room (x .30..5.125, y .30..4.125): the corridor from the hall to T1's foot (y 1.6..2.75) and the lane to D04 stay open
    L.append(sofa('living_sofa', 1, 3.9, FRONT_IN, S, 'stue', 1.8))
    L.append(chair('living_rocker', 1, 2.62, 3.62, N, 'stue', rocker=True))
    L.append(chest_tv('living_tv', 1, 4.76, MID_S, N, 'stue'))
    # --- dining room (x 6.875..11.70, y .30..4.125): the table to the east, a low chest on the hall wall, the wood stove
    L.append(table('dining_table', 1, 10.2, 1.5, S, 'spise', 1.2, 1.0))
    L.append(chair('dining_chair_s', 1, 10.2, .8, S, 'spise'))
    L.append(chair('dining_chair_n', 1, 10.2, 2.25, N, 'spise'))
    L.append(chair('dining_chair_e', 1, 11.05, 1.5, E_, 'spise'))
    L.append(dresser('dining_chest', 1, HALL_E, 1.0, W_, 'spise', 1.1, mirror=False))
    L.append(wood_stove('dining_stove', 1, 10.85, 3.55, S, 'spise', CEIL1))
    # --- kitchen (x 6.875..11.70, y 4.275..8.70): the counter with the sink under V06 (the time note on it), the stove, the fridge,
    #     the table with the tally book (S47Places' kitchen in V2) and two chairs
    L.append(counter('kitchen_counter', 1, 9.65, BACK_IN, N, 'kjokken', 1.9, sink_u=-.55))
    L.append(stove('kitchen_stove', 1, 7.675, BACK_IN, N, 'kjokken'))
    L.append(fridge('kitchen_fridge', 1, HALL_E, 4.66, W_, 'kjokken'))
    L.append(table('kitchen_table', 1, 10.7, 5.0, S, 'kjokken', 1.0, .8))
    L.append(chair('kitchen_chair_n', 1, 10.7, 5.68, N, 'kjokken'))
    L.append(chair('kitchen_chair_w', 1, 9.97, 5.0, W_, 'kjokken'))
    # --- bath (x .30..2.125, y 6.975..8.70)
    L.append(basin('bath_basin', 1, WEST_IN, 7.3, W_, 'bad'))
    L.append(toilet('bath_toilet', 1, WEST_IN, 8.3, W_, 'bad'))
    # --- wash room (x 2.075..5.125, y 4.275..8.70): steel shelves on the stair's wall, boxes by the wall to the hall
    L.append(steel_shelves('wash_shelves', 1, 2.075, 5.5, W_, 'bryggers', 1.8))
    L.append(boxes('wash_boxes', 1, 4.75, 4.75, S, 'bryggers'))
    # --- upstairs: bedroom 1 (x 2.075..6.025, y .30..5.725), the lane to D08 (x 3.03..3.57) open
    L.append(bed('bed1_bed', 2, 4.325, FRONT_IN, S, 'soverom1'))
    L.append(nightstand('bed1_night', 2, 5.4, FRONT_IN, S, 'soverom1'))
    L.append(wardrobe('bed1_wardrobe', 2, 6.025, 3.0, E_, 'soverom1'))
    L.append(dresser('bed1_dresser', 2, 4.95, UP_S, N, 'soverom1'))
    # --- bedroom 2 (x 6.175..11.70, y .30..5.725), the lane to D09 (x 8.53..9.07) open
    L.append(bed('bed2_bed', 2, 6.1 + P.INNER / 2, 1.7, W_, 'soverom2'))
    L.append(nightstand('bed2_night', 2, 6.1 + P.INNER / 2, 2.75, W_, 'soverom2'))
    L.append(wardrobe('bed2_wardrobe', 2, EAST_IN, 3.9, E_, 'soverom2'))
    L.append(dresser('bed2_chest', 2, 10.9, FRONT_IN, S, 'soverom2', 1.2, mirror=False))
    # --- upstairs hall (y 5.875..8.70): a chest of drawers on the back wall between V13 and V14
    L.append(dresser('uphall_chest', 2, 3.2, BACK_IN, N, 'ovre_gang', 1.2, mirror=False))
    return L


# ---------------------------------------------------------------- the rules
DOOR_CLEAR = 1.15
# The walker's lines of every route of the plan and of -S47FarmV2RouteTest, storey 1 and 2, and the places it stands.
LINES = {1: [[(6, -1), (6, 9.6)], [(6, 2.4), (4.2, 2.4), (3, 2), (1.06, 2), (1.06, 2.75)], [(3, 1.9), (1.06, 1.9)],
             [(3.8, 2.4), (3.8, 5.6), (3.8, 6.35), (6, 6.35)], [(6, 2.4), (8.97, 2.4), (8.97, 5.6), (10.8, 7.6), (12.6, 7.6)],
             [(6, 6.35), (8.97, 6.35), (10.8, 7.6)], [(9.2, 6.6), (9.2, 6.6)], [(1.06, 2.0), (4.6, 2.4)], [(10.8, 7.6), (9, 5), (8.97, 3.8)], [(4.2, 2.4), (1.06, 1.9)], [(4.2, 2.4), (3.8, 2.4)]],
         2: [[(1.06, 7.6), (3.3, 7.6), (3.3, 7.2), (11.1, 7.2), (12.84, 7.2)], [(3.3, 7.6), (3.3, 3.2)], [(8.8, 7.2), (8.8, 3.2)],
             [(3, 7.6), (1, 7.6)], [(12.84, 7.2), (10, 7.2), (3, 7.6), (1.06, 7.6)], [(3.3, 3), (3.3, 7)], [(8.8, 3), (8.8, 7)]]}
# The dressing set's pieces that stand off the wall (yard_props.py house_dressing_v2), plan rects per storey.
DRESSING = {1: [(4.865, 5.125, .5, 1.6), (.3, .58, .5, 1.3), (11.42, 11.7, .6, 2.3), (6.875, 7.135, 7.1, 8.5), (6.9, 7.11, 8.02, 8.42),
                (5.275, 5.45, 3.4, 4.3), (6.445, 6.725, 3.3, 4.5), (4.5, 4.95, 8.3, 8.7)],
            2: [(2.075, 2.38, 3.6, 4.7), (5.785, 6.025, 1.0, 1.9), (9.8, 11.2, 5.485, 5.725)]}
ROOMS = {'stue': (1, .30, 5.125, .30, 4.125), 'spise': (1, 6.875, 11.70, .30, 4.125), 'kjokken': (1, 6.875, 11.70, 4.275, 8.70),
         'bad': (1, .30, 2.125, 6.975, 8.70), 'bryggers': (1, 2.075, 5.125, 4.275, 8.70), 'soverom1': (2, 2.075, 6.025, .30, 5.725),
         'soverom2': (2, 6.175, 11.70, .30, 5.725), 'ovre_gang': (2, 2.0, 11.70, 5.875, 8.70)}


def footprint(p):
    return p.rect(*p.foot)


def seg_dist(px, py, a, b):
    ax, ay = a
    bx, by = b
    dx, dy = bx - ax, by - ay
    L2 = dx * dx + dy * dy
    t = 0 if L2 == 0 else max(0, min(1, ((px - ax) * dx + (py - ay) * dy) / L2))
    qx, qy = ax + t * dx, ay + t * dy
    return math.hypot(px - qx, py - qy)


def rect_seg(r, a, b):
    """The least distance from a rectangle to a segment (sampled)."""
    x0, x1, y0, y1 = r
    best = 9e9
    n = max(2, int(math.hypot(b[0] - a[0], b[1] - a[1]) / .02))
    for i in range(n + 1):
        t = i / n
        px, py = a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t
        dx = max(x0 - px, 0, px - x1)
        dy = max(y0 - py, 0, py - y1)
        best = min(best, math.hypot(dx, dy))
    return best


def overlap(a, b, m=0.):
    return a[0] < b[1] + m and a[1] > b[0] - m and a[2] < b[3] + m and a[3] > b[2] - m


def problems(L):
    bad = []
    feet = []
    for p in L:
        r = footprint(p)
        st, rx0, rx1, ry0, ry1 = ROOMS[p.room]
        if st != p.storey or r[0] < rx0 - 1e-6 or r[1] > rx1 + 1e-6 or r[2] < ry0 - 1e-6 or r[3] > ry1 + 1e-6:
            bad.append('%s is not inside its room %s (%.2f..%.2f, %.2f..%.2f)' % (p.name, p.room, *r))
        cx, cy = (r[0] + r[1]) / 2, (r[2] + r[3]) / 2
        fl = P.floor_at(cx, cy, p.h0())
        if fl is None or abs(fl - p.h0()) > 1e-6:
            bad.append('%s has no floor of its storey under it (%s)' % (p.name, fl))
        for d in P.DOORS:
            if d['storey'] != p.storey:
                continue
            if d['along'] == 'x':
                zone = (d['a'] - .05, d['b'] + .05, d['at'] - DOOR_CLEAR, d['at'] + DOOR_CLEAR)
            else:
                zone = (d['at'] - DOOR_CLEAR, d['at'] + DOOR_CLEAR, d['a'] - .05, d['b'] + .05)
            if overlap(r, zone):
                bad.append('%s is in the swing of %s' % (p.name, d['name']))
        for line in LINES[p.storey]:
            for a, b in zip(line, line[1:]):
                if rect_seg(r, a, b) < RADIUS + .02:
                    bad.append('%s is on a walker line %s-%s (%.2f m)' % (p.name, a, b, rect_seg(r, a, b)))
        for st2, d in DRESSING.items():
            if st2 == p.storey:
                for q in d:
                    if overlap(r, q, -.005):
                        bad.append('%s stands in the dressing set at %s' % (p.name, q))
        for o, ro in feet:
            tucked = {'chair', 'table'} == {o.name.split('_')[1].rstrip('snwe') if False else ('chair' if 'chair' in o.name else 'table' if 'table' in o.name else o.name), ('chair' if 'chair' in p.name else 'table' if 'table' in p.name else p.name)}
            if o.storey == p.storey and overlap(r, ro, -.005) and not tucked:
                bad.append('%s overlaps %s' % (p.name, o.name))
        # the windows from their sills up: nothing taller than the sill in front of real glass
        for w in P.WINDOWS:
            if w['storey'] != p.storey:
                continue
            along, at, face, inward = P.WALL_SIDE[w['wall']]
            if along == 'x':
                zone = (w['a'], w['b'], min(face, face + inward * .9), max(face, face + inward * .9))
            else:
                zone = (min(face, face + inward * .9), max(face, face + inward * .9), w['a'], w['b'])
            if overlap(r, zone, -.005) and p.h0() + p.tall > w['sill'] + .02 and p.name not in ('living_sofa',):
                bad.append('%s stands in front of %s over its sill' % (p.name, w['name']))
        feet.append((p, r))
    return bad


def cpp(L):
    out = ['// Generated by python3 unreal/Signal47/Tools/alderetev2/furniture.py --cpp (ALDERETE-V2-20261119). Edit the layout there.',
           '// The furniture of Alderete V2 (SM_Alderete_Furnishings): name, storey, plan x0, x1, y0, y1, height over its floor.',
           'const FFurnRow FurnRows[]={']
    for p in L:
        r = footprint(p)
        out.append(' {TEXT("%s"),%d,%.3f,%.3f,%.3f,%.3f,%.2f},' % (p.name, p.storey, r[0], r[1], r[2], r[3], p.tall))
    out.append('};')
    return '\n'.join(out)


# ---------------------------------------------------------------- Blender
def build():
    import bpy  # noqa: F401
    # geo.py (unreal/ArtSource/Lived), from this checkout, or the main one where this worktree leaves ArtSource out
    for lived in (HERE.parents[2] / 'ArtSource' / 'Lived', Path(os.environ.get('S47_LIVED_SOURCE', str(Path.home() / 'SIGNAL-47/unreal/ArtSource/Lived')))):
        if (lived / 'geo.py').exists():
            sys.path.insert(0, str(lived))
            break
    import geo as G
    bpy.ops.wm.read_factory_settings(use_empty=True)
    g = G.Geo()

    def q(x, h, y):
        return (x - 6., h, 4.5 - y)

    def emit(p):
        H = p.h0()
        for kind, a in p.ops:
            if kind == 'box':
                mat, u0, u1, h0, h1, v0, v1, bevel = a
                x0, x1, y0, y1 = p.rect(u0, u1, v0, v1)
                g.box(mat, q((x0 + x1) / 2, H + (h0 + h1) / 2, (y0 + y1) / 2), (x1 - x0, h1 - h0, y1 - y0), bevel=bevel)
            elif kind == 'lathe':
                mat, u, v, h, prof, sides = a
                x, y = p.plan(u, v)
                g.lathe(mat, q(x, H + h, y), prof, sides)
            elif kind == 'cyl':
                mat, u, v, h, r, length, sides = a
                x, y = p.plan(u, v)
                g.cyl(mat, q(x, H + h, y), r, length, 'y', sides)
            elif kind == 'tube':
                mat, pts, r, sides = a
                g.tube(mat, [q(*p.plan(u, v)[:1], H + h, p.plan(u, v)[1]) if False else q(p.plan(u, v)[0], H + h, p.plan(u, v)[1]) for u, h, v in pts], r, sides)
            elif kind == 'quad':
                mat, pts, normal = a
                vs = [q(p.plan(u, v)[0], H + h, p.plan(u, v)[1]) for u, h, v in pts]
                g.quad(oriented(vs, (0, 1, 0)), mat, [(0, 0), (1, 0), (1, 1), (0, 1)])

    L = layout()
    for p in L:
        emit(p)
    furn, ft = G.build(g, 'SM_Alderete_Furnishings', uvscale=UVSCALE)

    # the lit glass, one-sided toward the outside, in the reveal between the glass (.108 in) and the room
    lp = G.Geo()
    lit_names = ('V01', 'V02', 'V03', 'V05', 'V06')
    for w in P.WINDOWS:
        if w['name'] not in lit_names:
            continue
        along, at, face, inward = P.WALL_SIDE[w['wall']]
        d = face + inward * .2
        s, t = w['sill'] + .02, w['head'] - .02
        if along == 'x':
            vs = [q(w['a'] + .02, s, d), q(w['b'] - .02, s, d), q(w['b'] - .02, t, d), q(w['a'] + .02, t, d)]
            out = (0, 0, inward)          # geo z = 4.5 - y: out of the house is -y in plan, +inward*... (see oriented)
            vs = oriented(vs, (0, 0, inward))
        else:
            vs = [q(d, s, w['a'] + .02), q(d, s, w['b'] - .02), q(d, t, w['b'] - .02), q(d, t, w['a'] + .02)]
            vs = oriented(vs, (-inward, 0, 0))
        lp.quad(vs, LIT, [(0, 0), (1, 0), (1, 1), (0, 1)])
    pane, pt = G.build(lp, 'SM_Alderete_LitPanes', uvscale={LIT: 1.})

    (OUT / 'Export').mkdir(parents=True, exist_ok=True)
    meshes = {}
    for ob, tris in ((furn, ft), (pane, pt)):
        mats = [m.name for m in ob.data.materials]
        vs = [v.co for v in ob.data.vertices]
        bounds = [[min(v[k] for v in vs) for k in range(3)], [max(v[k] for v in vs) for k in range(3)]]
        tri = G.export_fbx(ob, OUT / 'Export' / (ob.name + '.fbx'))
        meshes[ob.name] = {'triangles': tri, 'materials': mats, 'bounds_local_m': bounds,
                           'collision': 'complex' if ob.name == 'SM_Alderete_Furnishings' else 'none'}
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT / 'Alderete_Furniture.blend'))
    (OUT / 'furniture-contract.json').write_text(json.dumps({'export_dir': 'Export', 'meshes': meshes,
        'pieces': [{'name': p.name, 'storey': p.storey, 'room': p.room, 'foot': footprint(p), 'tall': p.tall} for p in L],
        'frame': 'mesh (x,y,z) = plan (x-6, y-4.5, h), V2 shell pivot'}, indent=1) + '\n')
    used = set(m for c in meshes.values() for m in c['materials'])
    rows = [{'name': n, 'reuse': ('/Game/FarmBuildings/Materials/' if n.startswith('M_Farm_') else '/Game/Lived/Farm/Materials/') + n} for n in sorted(used)]
    (OUT / 'furniture-materials.json').write_text(json.dumps(rows, indent=1) + '\n')
    print('ALDERETE FURNITURE', json.dumps({k: v['triangles'] for k, v in meshes.items()}), sorted(used), flush=True)


def oriented(vs, want):
    """vs (geo) wound so the right-hand normal of (v1-v0) x (v2-v0) points along want (geo); G.build keeps it as the front face."""
    a, b, c = vs[0], vs[1], vs[2]
    u = [b[i] - a[i] for i in range(3)]
    v = [c[i] - a[i] for i in range(3)]
    n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
    return vs if sum(n[i] * want[i] for i in range(3)) > 0 else vs[::-1]


if __name__ == '__main__':
    args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    if '--check' in args or '--cpp' in args:
        L = layout()
        if '--cpp' in args:
            print(cpp(L))
        else:
            bad = problems(L)
            inl = HERE.parents[1] / 'Source/Signal47/Private/S47AldereteFurnitureRows.inl'
            if not inl.exists() or inl.read_text().strip() != cpp(L).strip():
                bad.append('S47AldereteFurnitureRows.inl is not this layout: run furniture.py --cpp')
            for b in bad:
                print('FAIL', b)
            print('%s furniture: %d pieces, %d problems' % ('PASS' if not bad else 'FAIL', len(L), len(bad)))
            sys.exit(1 if bad else 0)
    else:
        bad = problems(layout())
        if bad:
            raise SystemExit('furniture layout: ' + '; '.join(bad))
        build()
