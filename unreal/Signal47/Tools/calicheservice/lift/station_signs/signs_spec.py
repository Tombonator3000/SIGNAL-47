"""Station signs (Caliche model lift, 8 Dec 2026): every number the painter, the geometry, the build and the config share.

Frames. Town-local: x east (road at x 0, the shop's front looks +x), y up, z south. three-world = town x + 8000.
Blender: X = town x, Y = -town z, Z = up. Every sign is modelled in its own frame (width +X, front -Y, Z up) and
placed with a yaw about Z (Blender, counter-clockwise from above); after FBX import Unreal yaw = -yaw_blender.
With yaw 0 a sign's front (A) looks south (+z, at northbound traffic) and its back (B) north; yaw 90 looks east.
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from signs_lib import Atlas

SEED = 1986
STATION_AT = (7983.3441, 3.94, 2064.9075)          # town.json gasStation "at" (three-world)

# ------------------------------------------------------------------ slots
M_POLE = 'M_CalicheLift_StationSignPole'
M_FACE = 'M_SignFaceLit'            # the brand oval's two faces (the brief's name)
M_PRICE = 'M_SignPriceLit'          # the price cabinet's two faces
M_READ = 'M_SignReaderLit'          # the reader board's two faces
M_BULB_A, M_BULB_B = 'M_SignBulbA', 'M_SignBulbB'   # the arrow's bulbs, every other one: swap the two to chase
M_DIGIT = 'M_SignDigitLit'          # the price numerals (their own small atlas)
M_LETTER = 'M_SignLetterLit'        # the reader board's letters (their own small atlas)
M_FASCIA = 'M_CalicheLift_StationSignFascia'
M_GOOSE = 'M_GooseLens'             # the gooseneck lamp's bulb (the brief's name)
M_SMALL = 'M_CalicheLift_StationSignSmall'

# ------------------------------------------------------------------ the pole sign (metres over its pivot: the ground at the pole's middle)
PIER_R, PIER_Z0, PIER_Z1 = 0.28, -0.30, 0.42        # the old concrete foot was r 0.28 too: the walk block and the traffic box stay
GROUT_R, GROUT_Z1 = 0.262, 0.436
FLANGE_R, FLANGE_Z1 = 0.25, 0.462
BOLT_RING, BOLTS = 0.205, 6
POLE_R, POLE_SEG = 0.15, 20
POLE_LOW_Z1 = 2.60                                   # below this the shaft is painted at full density
POLE_TOP = 8.70
ARROW_Z, ARROW_HALF, ARROW_TAIL, ARROW_HEAD, ARROW_NECK, ARROW_D = 3.25, 0.85, 0.14, 0.27, -0.25, 0.17
ARROW_W, ARROW_H = 1.80, 0.60                        # its painted region (the arrow sits in the middle of it)
READ_Z0, READ_Z1, READ_W, READ_D = 3.70, 4.80, 2.60, 0.16      # D: half depth
PRICE_Z0, PRICE_Z1, PRICE_W, PRICE_D = 4.95, 6.45, 2.60, 0.17
OVAL_Z, OVAL_A, OVAL_B, OVAL_D = 7.80, 1.70, 1.10, 0.20
OVAL_SEG = 56
RETAIN = 0.065                                       # the oval's retainer ring
FRAME = 0.05                                         # the two cabinets' retainer frames
FACE_IN = 0.012                                      # a face sits this far behind its retainer's front


def oval_perimeter():
    a, b = OVAL_A, OVAL_B
    return math.pi * (3 * (a + b) - math.sqrt((3 * a + b) * (a + 3 * b)))


# the price board: three grades, three numerals each and a fixed 9/10. s = the viewer's right from the face's left edge, t = up.
GRADES = (('REGULAR', (0.60, 0.11, 0.09)), ('UNLEADED', (0.11, 0.21, 0.47)), ('DIESEL', (0.13, 0.36, 0.20)))   # the pumps' three liveries
PRICE_ROW_T = (1.20, 0.75, 0.30)
DIGIT_W, DIGIT_H = 0.24, 0.36
DIGIT_S = (1.66, 1.92, 2.18)
FRACTION_S = (2.325, 2.505)
GRADE_S = (0.075, 1.475)
PRICES = ((' ', '8', '9'), (' ', '9', '4'), (' ', '9', '2'))      # 89.9, 94.9, 92.9: the pump island's three prices
DIGIT_CELLS = ('012345', '6789 -')                                # the digit atlas: 6 x 2, row 0 on top
DIGIT_ATLAS = (1024, 512)

# the reader board: three lines of fifteen removable letters
READ_ROWS, READ_COLS = 3, 15
LETTER_W, LETTER_H, LETTER_PITCH = 0.15, 0.225, 0.16
READ_ROW_T = (0.86, 0.55, 0.24)
MESSAGE = ('HOT COFFEE 35¢', 'ICE  COLD  POP', 'CLEAN RESTROOMS')
LETTER_CELLS = ('ABCDEFGHIJKL', 'MNOPQRSTUVWX', 'YZ0123456789', " .,!?&-'/$¢:")      # the letter atlas: 12 x 4, row 0 on top
LETTER_ATLAS = (2048, 1024)
TILE_OUT = 0.006                                     # a numeral or letter stands this far in front of its face


def letter_s(col):
    return READ_W / 2 + (col - (READ_COLS - 1) / 2.0) * LETTER_PITCH


def cell_uv(cells, ch):
    """(u0, v0, u1, v1) of a character's cell, v up."""
    for row, line in enumerate(cells):
        if ch in line:
            c = line.index(ch)
            return (c / len(line), 1.0 - (row + 1) / len(cells), (c + 1) / len(line), 1.0 - row / len(cells))
    raise KeyError(ch)


def glyph_name(ch):
    names = {' ': 'Blank', '.': 'Period', ',': 'Comma', '!': 'Bang', '?': 'Query', '&': 'And', '-': 'Dash', "'": 'Apos', '/': 'Slash',
             '$': 'Dollar', '¢': 'Cent', ':': 'Colon'}
    return names.get(ch, ch)


# the card shingle on the pole (its bracket's pivot: the pole's axis at the arm's height)
BRACKET_Z, BRACKET_ARM = 2.78, 0.80
SHINGLE_W, SHINGLE_H, SHINGLE_X, SHINGLE_DROP = 0.56, 0.70, -0.50, 0.075   # the panel's pivot is its hook line; the line is this far under the arm's middle
CARDS = (('MESA CHARGE', (0.60, 0.11, 0.09), (0.93, 0.90, 0.80)), ('TRAVEL CHEX', (0.11, 0.21, 0.47), (0.93, 0.90, 0.80)),
         ('DRYWASH CARD', (0.80, 0.56, 0.12), (0.12, 0.10, 0.08)), ('ROADRUNNER CLUB', (0.14, 0.34, 0.22), (0.93, 0.90, 0.80)))

# ------------------------------------------------------------------ the fascia sign (pivot: on the awning's roof, under the board's front, mid width)
BOARD_W, BOARD_H, BOARD_Z0, BOARD_T = 7.20, 0.90, 0.12, 0.05
BOARD_PANELS = 3
BOARD_NAME = 'CALICHE MOTOR SERVICE'
GOOSE_X = (-2.70, -0.90, 0.90, 2.70)
GOOSE_REACH, GOOSE_RISE, GOOSE_SHADE_R = 0.62, 0.34, 0.165
BAY_W, BAY_H = 1.90, 1.50
BAY_LINES = ('LUBRICATION', 'TIRES', 'BATTERIES')
BAY_SMALL = 'BRAKES  -  TUNE-UPS  -  MINOR REPAIRS'

# ------------------------------------------------------------------ the small signs
TOPPER_W, TOPPER_H, TOPPER_DROP = 0.95, 0.32, 0.75        # hung from the canopy's soffit on two rods
NOSMOKE_W = 1.25
AIR_W, AIR_H, AIR_POST = 0.60, 0.45, 2.45
REST_W, REST_H = 0.62, 0.22
HOURS_W, HOURS_H = 0.30, 0.40
AFRAME_W, AFRAME_H, AFRAME_SPREAD, AFRAME_LEG = 0.60, 0.95, 0.56, 0.06

# every word painted anywhere in this set, for the lint below
WORDS = [BOARD_NAME, BAY_SMALL, 'MESA', 'GASOLINE', 'SELF SERVE', 'FULL SERVE', 'NO SMOKING', 'STOP MOTOR', 'FREE AIR', 'WATER', 'RESTROOMS', 'INSIDE',
         'HOURS', 'OPEN 6 AM - 10 PM', '7 DAYS A WEEK', 'NIGHT WINDOW AFTER 10', 'RING BELL', 'TIRE SALE', 'NEW & USED', 'ALL SIZES', 'FLATS FIXED',
         'WHILE YOU WAIT', 'ASK INSIDE', 'WE HONOR', 'SIGN LIGHTS', 'SINCE 1958', 'GROCERY - ICE - GAS - OIL', 'PAY INSIDE', 'WE PUMP IT FOR YOU',
         'MINIMUM SERVICE', 'FOR TIRES ONLY', 'RADIATORS', 'PER GAL'] + list(BAY_LINES) + list(MESSAGE) + [g[0] for g in GRADES] + [c[0] for c in CARDS]
BANNED = ('dale', 'grey', 'jeep', 'ford', 'colour', 'silhouette', 'alien', 'ufo', 'saucer', 'abduct', 'cable', 'thermos')


def lint(texts=None):
    bad = []
    for t in (texts if texts is not None else WORDS + [''.join(r) for r in PRICES]):
        low = t.lower().replace(' ', '')
        if '47' in low or any(b in low for b in BANNED):
            bad.append(t)
    return bad


assert not lint(), lint()


# ------------------------------------------------------------------ atlases
def pole_atlas():
    A = Atlas('StationSignPole', 4096, 4096, 512.0)
    for side in 'AB':
        A.add('oval' + side, 2 * OVAL_A, 2 * OVAL_B, kind='oval', side=side)
    for side in 'AB':
        A.add('price' + side, PRICE_W, PRICE_Z1 - PRICE_Z0, kind='price', side=side)
    for side in 'AB':
        A.add('read' + side, READ_W, READ_Z1 - READ_Z0, kind='reader', side=side)
    girth = 2 * math.pi * POLE_R
    A.add('pole_low', girth, POLE_LOW_Z1 - FLANGE_Z1, kind='pole_low')
    A.add('pole_high', girth, 1.80, kind='pole_high')      # t 0..1.10: z 2.60..3.70; t 1.20..1.35: the gap at 4.80; t 1.45..1.70: the gap at 6.45
    A.add('pier_side', 2 * math.pi * PIER_R, PIER_Z1 - PIER_Z0 + 0.03, kind='pier_side')
    for side in 'AB':
        A.add('arrow' + side, ARROW_W, ARROW_H, kind='arrow', side=side)
    A.add('band_oval', oval_perimeter(), 2 * OVAL_D, scale=0.85, kind='band_oval')
    A.add('price_edge', 2 * (PRICE_W + PRICE_Z1 - PRICE_Z0), 2 * PRICE_D, scale=0.85, kind='cab_edge', w_face=PRICE_W, h_face=PRICE_Z1 - PRICE_Z0)
    A.add('read_edge', 2 * (READ_W + READ_Z1 - READ_Z0), 2 * READ_D, scale=0.85, kind='cab_edge', w_face=READ_W, h_face=READ_Z1 - READ_Z0)
    A.add('pier_top', 2 * PIER_R + 0.04, 2 * PIER_R + 0.04, kind='pier_top')
    A.add('flange', 2 * FLANGE_R + 0.02, 2 * FLANGE_R + 0.02, kind='flange')
    A.add('swbox', 0.30, 0.36, kind='swbox')
    A.add('steel', 0.40, 0.40, kind='steel')                 # trim: painted, rusted steel (bolts, gussets, saddles, straps)
    A.add('galv', 0.30, 0.50, kind='galv')                   # trim: galvanised (conduit, boxes)
    A.add('yellow', 0.40, 0.36, kind='yellow')               # trim: the arrow's returns
    A.add('nest', 0.36, 0.30, kind='nest')
    A.add('bulb', 0.12, 0.12, kind='bulb')
    return A


def fascia_atlas():
    A = Atlas('StationSignFascia', 2048, 2048, 512.0)
    for k in range(BOARD_PANELS):
        A.add('board%d' % k, BOARD_W / BOARD_PANELS, BOARD_H, kind='board', panel=k)
    A.add('bay', BAY_W, BAY_H, scale=0.75, kind='bay')
    A.add('board_back', 1.20, 0.90, scale=0.5, kind='board_back')        # trim: the back of the sheets, tiled per panel
    A.add('shade', 2 * math.pi * GOOSE_SHADE_R, 0.26, kind='shade')
    A.add('shade_in', 0.36, 0.36, kind='shade_in')
    A.add('steel', 0.40, 0.40, kind='steel_dark')                        # trim: the frame's angle iron, posts, struts
    A.add('arm', 0.30, 0.12, kind='arm')                                 # trim: the gooseneck's tube
    A.add('roofpad', 0.30, 0.30, kind='roofpad')
    A.add('lens', 0.10, 0.10, kind='lens')
    return A


def small_atlas():
    A = Atlas('StationSignSmall', 2048, 2048, 1024.0)
    A.add('aframeA', AFRAME_W, AFRAME_H, scale=0.75, kind='aframe', side='A')
    A.add('aframeB', AFRAME_W, AFRAME_H, scale=0.75, kind='aframe', side='B')
    A.add('shingle', SHINGLE_W, SHINGLE_H, kind='shingle')
    A.add('nosmoke', NOSMOKE_W, TOPPER_H, kind='nosmoke')
    A.add('topper_self', TOPPER_W, TOPPER_H, kind='topper', word='SELF SERVE')
    A.add('topper_full', TOPPER_W, TOPPER_H, kind='topper', word='FULL SERVE')
    A.add('airwater', AIR_W, AIR_H, kind='airwater')
    A.add('hours', HOURS_W, HOURS_H, kind='hours')
    A.add('restrooms', REST_W, REST_H, kind='restrooms')
    A.add('wood', 0.60, 0.50, scale=0.5, kind='wood')                    # trim: the A-frame's legs, rails and backs
    A.add('steel', 0.30, 0.30, scale=0.5, kind='steel_small')            # trim: rods, straps, hooks, the bracket
    A.add('galv', 0.30, 0.30, scale=0.5, kind='galv')                    # trim: the U-channel post, screws
    return A


ATLASES = {'pole': pole_atlas, 'fascia': fascia_atlas, 'small': small_atlas}


# ------------------------------------------------------------------ placements (three-world metres; yaw in Blender degrees)
def place(local, at, yaw):
    """A point given in a sign's own frame -> three-world, for a sign standing at `at` with `yaw`."""
    c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    bx, by = local[0] * c - local[1] * s, local[0] * s + local[1] * c
    return (round(at[0] + bx, 4), round(at[1] + local[2], 4), round(at[2] - by, 4))


POLE_AT = (7993.15, 4.25, 2042.0)
FASCIA_AT = (7983.67, 9.15, 2071.55)
PLACEMENTS = [
    dict(id='pole', mesh='SM_CalicheLift_SignPole', at=POLE_AT, yaw=0, collide=True,
         why='where the old GAS/DIESEL sign stands in the game (the source put it at x 7984.80; prepare_backyard.move_roadside_sign and town.json gasSignFaces moved it 8.35 m to the road). The walk block (station-local 9.526..10.086, -23.187..-22.627) and the traffic code\'s box (7992.87..7993.43, 2041.72..2042.28) already stand for a foot of this size, and route In1 swings in east of it (its middle passes x 7996.9 at z 2042, a truck\'s side at 7995.6; the boards reach x 7994.45 and hang 3.7 m up). Faces look north and south: southbound traffic meets face B first, northbound sees face A past the canopy\'s east edge.'),
    dict(id='card bracket', mesh='SM_CalicheLift_SignCardBracket', at=(POLE_AT[0], POLE_AT[1] + BRACKET_Z, POLE_AT[2]), yaw=0,
         why='clamped on the pole, the arm to the west (away from the road and from route In1); the nearest lane (In2 to the shop-side lane) passes 2.6 m further west'),
    dict(id='card shingle', mesh='SM_CalicheLift_SignCardShingle', at=(POLE_AT[0] + SHINGLE_X, POLE_AT[1] + BRACKET_Z - SHINGLE_DROP, POLE_AT[2]), yaw=0, sway=True,
         why='hangs from the bracket\'s two hooks; pivot on the hook line, so the code may swing it about its own X (a few degrees in wind). Bottom edge 2.0 m over the ground.'),
    dict(id='fascia', mesh='SM_CalicheLift_SignFascia', at=FASCIA_AT, yaw=90,
         why='stands on the flat awning over the shop front (awning x 7983.025..7983.75, top y 9.15, z 2066.1..2077.0), 8 cm behind its front edge, centred on the awning. Read from the pumps under the canopy\'s soffit (y 8.756) and from the road under the canopy. Nothing on the ground.'),
    dict(id='bay wall', mesh='SM_CalicheLift_SignBayWall', at=(7982.625, 7.95, 2086.45), yaw=90,
         why='on the service bay\'s front wall (x 7982.625), on the pier south of the roll-up door (door z 2081.2..2084.8, its trim to 2084.94), 1.05 m over the bay floor so the dock and the drums do not hide it'),
    dict(id='hours', mesh='SM_CalicheLift_SignHours', at=(7983.025, 6.90, 2068.02), yaw=90,
         why='on the shop front beside the door\'s latch side (door z 2066.65..2067.75), at eye height from the stoop (stoop top y 5.4455, z to 2068.1). The door leaf already has an OPEN 6 AM - 10 PM slip inside its glass (lift/doors): the two agree.'),
    dict(id='restrooms', mesh='SM_CalicheLift_SignRestrooms', at=(7983.025, 7.47, 2068.21), yaw=90,
         why='over the hours plate; the arrow points to the viewer\'s right, at the door (the restrooms are inside). Clear of the NIGHT WINDOW plate at z 2070.25.'),
    dict(id='topper self', mesh='SM_CalicheLift_SignTopperSelf', at=(7989.75, 8.7558, 2052.4), yaw=0,
         why='hung from the canopy\'s soffit over the pump at z 2052.4; faces look along the lanes (north and south). Bottom edge 3.1 m over the island.'),
    dict(id='topper full', mesh='SM_CalicheLift_SignTopperFull', at=(7989.75, 8.7558, 2057.6), yaw=0,
         why='the same over the pump at z 2057.6'),
    dict(id='no smoking', mesh='SM_CalicheLift_SignNoSmoking', at=(7989.75, 8.7558, 2055.0), yaw=0,
         why='hung from the soffit over the island\'s middle, between the two pumps; the canopy column\'s own small enamel plate says the same at eye height'),
    dict(id='air water', mesh='SM_CalicheLift_SignAirWater', at=(7989.75, 4.7275, 2061.7), yaw=90,
         why='a post on the island between the south column (z 2061) and the old air post (z 2062.45), its panel 2.0 m up over the air post\'s head; faces look east (the road) and west (the shop). On the island: no lane, no walk route.'),
    dict(id='tire a-frame', mesh='SM_CalicheLift_SignTireFrame', at=(7984.6, 5.296, 2079.8), yaw=20, ground=True,
         why='on the apron by the corner between the shop and the bay, 1.4 m north of the roll-up door\'s opening and 1.8 m east of the dock; west of every route (the shop-side lane is x 7986.05 and ends at z 2066.6, the window bay is at 7989.75). A metre is left between it and the wall line for walking. Seat it on the ground (the apron rises 6 cm per metre southward here).'),
]
for x in GOOSE_X:
    PLACEMENTS.append(dict(id='gooseneck x %+.1f' % x, mesh='SM_CalicheLift_SignGooseLamp', at=place((x, BOARD_T / 2, BOARD_Z0 + BOARD_H + 0.04), FASCIA_AT, 90), yaw=90,
                           why='on the board\'s top rail; the shade hangs 0.62 m in front of the board and lights it'))

# the old sign in the station mesh. In Tom's source it stands at x 7984.80; SM_CalicheBackyard* has it moved +8.35 m.
STRIP = [
    dict(id='old roadside sign (as moved in SM_CalicheBackyard)', what='foot, pole, collar, the two cabinets with their frames, the price board\'s rails and letters',
         materials=['M_ConcreteClean', 'M_Galv', 'M_PaintWhite', 'M_PaintRed', 'M_SteelDark', 'M_LetterBlack', 'M_LetterRed'],
         min_three_world=[7991.30, 4.10, 2041.69], max_three_world=[7995.00, 11.80, 2042.31]),
]
STRIP_SOURCE = dict(id='old roadside sign (Tom\'s source, unmoved)', min_three_world=[7982.95, 4.10, 2041.69], max_three_world=[7986.65, 11.80, 2042.31])
STRIP_OPTIONAL = [
    dict(id='optional: the wall\'s painted CALICHE SERVICE line', what='only the upper line of letters under the awning (GROCERY stays); take it if the two names read as one too many',
         materials=['M_LetterBlack'], min_three_world=[7983.02, 8.15, 2067.6], max_three_world=[7983.06, 8.68, 2073.6]),
]
