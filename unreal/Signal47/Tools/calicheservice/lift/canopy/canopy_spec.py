"""Caliche model lift J: the forecourt canopy (1986). Measures, atlas layout and placements, shared by the painter
(canopy_paint.py, plain Python with numpy and Pillow), the geometry (canopy_geo.py, plain Python) and the Blender
build (build_canopy.py). Nothing here imports bpy.

Every number that says where the canopy is comes from Tom's own source, ~/Assets/signal47-free/own/gas_station/src/
gas_station.py (lines 367-427, "the canopy") and gs_ground.py (the apron's heights), and from Config/Props/town.json
(gasStation, gasCanopyTubes).

Frames
  town         x, y (up), z in metres, as gas_station.py writes them
  three world  x = town x + 8000, y, z (placement.json three_world; S47Three::ToUE)
  Blender      X = town x - pivot x, Y = -(town z - pivot z), Z = y - pivot y     (the same rule as the wave 1 objects:
               yaw 0, after import_recipe.import_mesh Unreal X = x, Y = z, Z = up)
"""
import math

SEED = 1986

# ---------------------------------------------------------------- today's canopy (gas_station.py)
STATION_PIVOT_TOWN = (-16.6559, 3.94, 2064.9075)       # town.json gasStation "at" minus 8000 in x
CX0, CX1, CZ0, CZ1 = -14.25, -6.25, 2045.55, 2064.45   # the fascia's outer faces: 8.0 x 18.9 m
CY = 8.7858
SOF = CY - 0.03                                        # 8.7558: the soffit plane (the underside)
FB, FT, TOP = 8.70, 9.45, 9.30                         # fascia bottom and top, the old deck's top
FT_W = 0.10                                            # the fascia box's thickness
COPING_H, COPING_OUT = 0.035, 0.015                    # the galvanised cap: to 9.485, 15 mm outside the fascia
IX = -10.25                                            # the island's and the posts' x
POST_Z = (2049.0, 2061.0)
POST_HALF = 0.18                                       # 0.36 m square
PLATE_HALF = 0.26                                      # the old base plate, 0.52 m square
POST_Y0 = (4.497, 4.689)                               # isl(pz) - 0.02 from gs_ground.py: where each post starts
ISLAND_TOP = (4.517, 4.709)
ROWS = (-12.35, -8.15)                                 # the tube rows' x
FZS = (2048.1, 2052.35, 2057.65, 2061.9)               # the fixtures' middles
FIX_HALF_W, FIX_HALF_L, FIX_DEPTH = 0.17, 1.22, 0.10   # the old white housing box
LENS_HALF_W, LENS_HALF_L, LENS_DROP = 0.15, 1.18, 0.15 # the old lens profile: to 0.15 m under the soffit
CONDUIT_DX, CONDUIT_DROP, CONDUIT_R = 0.22, 0.025, 0.014
DOWNSPOUT_DX, DOWNSPOUT_R = 0.24, 0.045                # down the z 2061 post, on its +x side

# ---------------------------------------------------------------- the deck's own frame
DECK_PIVOT_TOWN = ((CX0 + CX1) / 2, SOF, (CZ0 + CZ1) / 2)       # (-10.25, 8.7558, 2055.0): centre, in the soffit plane
HX, HY = (CX1 - CX0) / 2, (CZ1 - CZ0) / 2                       # 4.0, 9.45
Z_FB, Z_FT, Z_COP = FB - SOF, FT - SOF, FT + COPING_H - SOF     # -0.0558, 0.6942, 0.7292
Z_ROOF = TOP - SOF                                              # 0.5442


def to_blender(town, pivot):
    return (town[0] - pivot[0], -(town[2] - pivot[2]), town[1] - pivot[1])


def three_world(town):
    return [round(town[0] + 8000.0, 4), round(town[1], 4), round(town[2], 4)]


def station_local(town):
    return [round(town[k] - STATION_PIVOT_TOWN[k], 4) for k in range(3)]


# ---------------------------------------------------------------- the soffit: ribbed pans across the canopy
SOF_HX, SOF_HY = HX - FT_W, HY - FT_W          # 3.9, 9.35: inside the fascia
N_PAN = 46
PAN_W = 2 * SOF_HY / N_PAN                     # 0.40652 m (a 16 in pan)
PAN_L = 2 * SOF_HX                             # 7.8 m
JOINT_W, JOINT_D = 0.016, 0.010                # the V between two pans (the lap), recessed up into the deck
RIB_W, RIB_FLAT, RIB_D = 0.022, 0.008, 0.006   # two pencil ribs in each pan, flat-bottomed
RIB_AT = (PAN_W / 3, 2 * PAN_W / 3)
PURLINS = (0.65, 1.95, 3.25, 4.55, 5.85, 7.15) # where the pans are screwed (s along a pan, from the -X end)
# which of the eight painted pans lies where, and why (index along Y from the -Y end; Y = -(z - 2055))
VARIANTS = ('C0', 'C1', 'C2', 'L0', 'L1', 'S0', 'S1', 'N0')


def pan_centre(j):
    return -SOF_HY + (j + 0.5) * PAN_W


def pan_plan():
    """[(variant, flipped)] for the 46 pans. Leaks under the valley gutter's two outlets (the posts, Y = +-6);
    soot over the two lanes beside the pumps where engines idle (Y about +-2.6 +- 2); a swallow's mud at the
    ends; the rest calm. Fixed, no dice: the same canopy every build."""
    out = []
    calm = ('C0', 'C1', 'C2', 'C1', 'C0', 'C2')
    for j in range(N_PAN):
        y = pan_centre(j)
        flip = (j * 7 + 3) % 5 in (1, 3)
        if j in (0, N_PAN - 1):
            v, flip = 'N0', j != 0
        elif abs(abs(y) - 6.0) < 0.21:
            v = 'L0' if y > 0 else 'L1'
        elif abs(abs(y) - 6.0) < 0.62:
            v = 'L1' if (y > 0) == (abs(y) > 6.0) else 'L0'
        elif 0.7 < abs(y) < 4.7 and j % 3 != 1:
            v = 'S0' if j % 2 else 'S1'
        elif abs(y - 8.2) < 0.21 or abs(y + 1.0e-9) < 0.21:
            v = 'L0'                                    # two seam leaks away from the outlets
        else:
            v = calm[j % len(calm)]
        out.append((v, flip))
    return out


# ---------------------------------------------------------------- the fascia
BAND_Z0, BAND_Z1, BAND_OUT, BAND_BEVEL = Z_FB + 0.33, Z_FB + 0.57, 0.008, 0.005    # the red band, proud of the sheet
PIN_Z0, PIN_Z1 = Z_FB + 0.25, Z_FB + 0.285                                         # the mustard pin stripe (paint)
SEAM_PITCH, SEAM_FIRST = 2.4, 0.7              # sheet seams along a strip (as gs_tex.fascia had them)
BATTEN_W, BATTEN_OUT = 0.04, 0.011             # the seam's cover strip
SIGN_W, SIGN_H, SIGN_FRAME, SIGN_OUT, SIGN_FACE_OUT = 3.6, 0.52, 0.028, 0.015, 0.009
SIGN_Z0 = (BAND_Z0 + BAND_Z1) / 2 - SIGN_H / 2          # centred on the band
STRIP_L = 8.0                                  # one painted strip covers 8 m of fascia
# each side as spans (from, to, strip, strip s at "from", has sign); "a" runs along the side as seen from outside,
# left to right. East (+X, the road): -Y is to the left?  No: seen from outside, east runs from +Y (left) to -Y.
# The geometry works in a side's own running coordinate a in [0, L], and maps it to the world there.
SIDES = {
    #        L     spans: (a0, a1, strip, s0)                                         sign centre (a) or None
    'E': (18.9, ((0.0, 5.45, 'A', 2.55), (5.45, 13.45, 'B', 0.0), (13.45, 18.9, 'C', 0.0)), 9.45),
    'N': (8.0, ((0.0, 8.0, 'D', 0.0),), 4.0),
    'W': (18.9, ((0.0, 5.45, 'C', 2.55), (5.45, 13.45, 'A', 0.0), (13.45, 18.9, 'A', 2.2)), None),
    'S': (8.0, ((0.0, 8.0, 'C', 0.0),), None),
}
SIGN_STRIPS = ('B', 'D')                       # painted with the sign's dirt in the middle (s = 4 +- 1.8)

# ---------------------------------------------------------------- the roof, the valley gutter, the downpipe
VALLEY_HALF, VALLEY_Z, ROOF_IN_Z = 0.15, 0.36, 0.44     # a trough over the posts' line; the sheets fall to it
ROOF_SCALE = 0.08                                        # the roof is mapped at 8 % of the density (seen from afar)
PIPE_R = 0.045
PIPE_X, PIPE_Y = 0.0, -(POST_Z[1] - DECK_PIVOT_TOWN[2]) - DOWNSPOUT_DX   # 0, -6.24: on the south post's shop-side face (the old one
#                                                                      stood on its +x face, where the lane's plate and scrapes now are)
PIPE_Z_END = ISLAND_TOP[1] + 0.10 - SOF                              # -3.9468: a hand above the island
PIPE_BRACKETS = (-0.62, -2.05, -3.42)
POST_Y = tuple(-(z - DECK_PIVOT_TOWN[2]) for z in POST_Z)            # +6.0 (z 2049), -6.0 (z 2061)
COLLAR_HALF, COLLAR_T = 0.235, 0.006

# ---------------------------------------------------------------- the column (one mesh, two instances)
COL_H = 4.30                 # from its pivot; the top ends inside the deck at both posts (4.259 and 4.067 to the soffit)
COL_R = 0.025                # corner radius of the square tube
COL_RED = 0.90               # the red foot's height over the pivot (as today)
GROUT_TOP, PLATE_TOP = 0.045, 0.070       # a grout pad, then a 25 mm plate (the old plate's top was at 0.035)
GROUT_HALF = 0.30
COL_SPLIT = 1.30             # below: 1024 px/m (eye and bumper height); above: 512
SIGNPLATE_W, SIGNPLATE_H, SIGNPLATE_Z = 0.30, 0.40, 1.52      # the enamel plate's size and centre height
COLUMNS = [
    {'id': 'north (z 2049)', 'town': (IX, POST_Y0[0], POST_Z[0]), 'yaw_blender_deg': 180, 'to_soffit': round(SOF - POST_Y0[0], 4)},
    {'id': 'south (z 2061, the downpipe)', 'town': (IX, POST_Y0[1], POST_Z[1]), 'yaw_blender_deg': 0, 'to_soffit': round(SOF - POST_Y0[1], 4)},
]

# ---------------------------------------------------------------- the fixture (one housing, three lens variants)
FIX_L, FIX_W = 2 * FIX_HALF_L, 2 * FIX_HALF_W          # 2.44 x 0.34
FIX_RIM = 0.012                                        # the housing's lower corner is broken by this
FRAME_W, FRAME_Z0, FRAME_Z1 = 0.022, -0.095, -0.106    # the hinged door frame round the lens
LENS_HW, LENS_HL, LENS_Z = 0.146, 1.176, -0.150        # the lens: inside the frame, bellied to the old depth
HOT_AT, HOT_HALF = 0.062, 0.027                        # each tube's streak in the lens
FIXTURES = []
for _r, _rx in enumerate(ROWS):
    for _k, _fz in enumerate(FZS):
        if _r == 1 and _k == 3:
            _lamp, _why = 'SM_CalicheLift_CanopyLampFlicker', 'both tubes flicker (M_TubeFlicker, as today)'
        elif _r == 0 and _k == 0:
            _lamp, _why = 'SM_CalicheLift_CanopyLampHalfDead', 'the +x tube is out (M_TubeDead, as today)'
        else:
            _lamp, _why = 'SM_CalicheLift_CanopyLamp', 'both tubes lit'
        FIXTURES.append({'id': 'row%d-%d' % (_r, _k), 'town': (_rx, SOF, _fz), 'lamp': _lamp, 'why': _why})
LAMP_SLOTS = {
    'SM_CalicheLift_CanopyLamp': ['M_TubeLens', 'M_TubeBody'],
    'SM_CalicheLift_CanopyLampHalfDead': ['M_TubeLens', 'M_TubeBody', 'M_TubeDead', 'M_TubeDeadBody'],
    'SM_CalicheLift_CanopyLampFlicker': ['M_TubeFlicker', 'M_TubeFlickerBody'],
}

# ---------------------------------------------------------------- materials and texture sets
M_DECK, M_SIGN, M_COL, M_FIX = 'M_CalicheLift_Canopy', 'M_CalicheLift_CanopySignLit', 'M_CalicheLift_CanopyColumn', 'M_CalicheLift_CanopyFixture'
PAD = 6          # pixels of painted margin round every region


class Atlas:
    """Regions in metres laid on shelves, top-left free; density in px per metre of atlas (a region may be painted
    at a scale of it). Nothing is rotated: a region's s runs along +u, its t along +v, so the painter's height
    gradients are the normal map's red and green without turning."""

    def __init__(self, name, width_px, height_px, density):
        self.name, self.W, self.H, self.density = name, width_px, height_px, density
        self.regions = {}
        self._x = self._y = self._row = 0

    def add(self, key, w_m, h_m, scale=1.0, kind=None, **info):
        w = int(math.ceil(w_m * self.density * scale)) + 2 * PAD
        h = int(math.ceil(h_m * self.density * scale)) + 2 * PAD
        if self._x + w > self.W:
            self._x, self._y, self._row = 0, self._y + self._row, 0
        assert self._x + w <= self.W and self._y + h <= self.H, ('atlas full', self.name, key, self._x, self._y, w, h)
        r = dict(key=key, x=self._x + PAD, y=self._y + PAD, w_px=w - 2 * PAD, h_px=h - 2 * PAD, w=w_m, h=h_m,
                 ppm=self.density * scale, kind=kind or key, **info)
        self.regions[key] = r
        self._x += w
        self._row = max(self._row, h)
        return r

    def uv(self, key, s, t):
        """Atlas uv (v up) of a point s, t metres into a region (t = 0 at the region's lower edge)."""
        r = self.regions[key]
        return ((r['x'] + s * r['ppm']) / self.W, 1.0 - (r['y'] + r['h_px'] - t * r['ppm']) / self.H)

    def used_rows(self):
        return self._y + self._row


def deck_atlas():
    A = Atlas('Canopy', 4096, 4096, 4096 / 8.08)          # 506.9 px/m
    for k, v in enumerate(VARIANTS):
        A.add('soffit_' + v, PAN_L, PAN_W, kind='soffit', variant=v)
    for k in 'ABCD':
        A.add('fascia_' + k, STRIP_L + 0.04, Z_FT - Z_FB, kind='fascia', strip=k)       # s = a + 0.02 (room for the mitres)
    A.add('roof', 2 * SOF_HY * ROOF_SCALE, 2 * SOF_HX * ROOF_SCALE, kind='roof')        # s = (Y + 9.35) * scale, t = (X + 3.9) * scale
    A.add('sign', SIGN_W, SIGN_H, kind='sign')
    A.add('collar', 0.52, 0.52, kind='collar')
    A.add('mud', 0.30, 0.30, kind='mud')
    A.add('galv', 0.50, 0.30, kind='galv')
    A.add('jbox', 0.12, 0.12, kind='jbox')
    A.add('pipe', 4.06, 2 * math.pi * PIPE_R + 0.004, kind='pipe')                      # s from the soffit down, t round
    A.add('conduit', 3.90, 2 * math.pi * CONDUIT_R + 0.004, kind='conduit')             # tiles along s
    A.add('coping', STRIP_L + 0.04, 0.19, kind='coping')                                # t: front lip, top, inner lip
    A.add('bottom', STRIP_L + 0.04, FT_W + 0.012, kind='bottom')                        # hem and the return under the fascia
    A.add('lip', STRIP_L + 0.04, 0.16, kind='lip')                                      # the fascia's inside (soffit lip, parapet)
    return A


COL_PERIM = 4 * (2 * POST_HALF - 2 * COL_R) + 2 * math.pi * COL_R        # 1.397 m round the tube


def column_atlas():
    A = Atlas('CanopyColumn', 2048, 2048, 960.0)
    A.add('shaft_low', COL_PERIM, COL_SPLIT - PLATE_TOP, kind='shaft_low')              # t from the plate's top
    A.add('shaft_high', COL_PERIM, COL_H - COL_SPLIT, scale=0.5, kind='shaft_high')     # t from the split
    A.add('plate', 2 * PLATE_HALF, 2 * PLATE_HALF, kind='plate')                        # the plate from above
    A.add('signplate', SIGNPLATE_W, SIGNPLATE_H, kind='signplate')
    A.add('grout', 0.60, 0.16, kind='grout')                                            # the pad's slopes, tiled round
    A.add('bolt', 0.12, 0.12, kind='bolt')
    A.add('edge', 0.60, 0.05, kind='edge')                                              # plate edge and weld, tiled round
    return A


def fixture_atlas():
    A = Atlas('CanopyFixture', 2048, 512, 640.0)
    A.add('side_a', FIX_L, FIX_DEPTH + 0.004, kind='side', which=0)      # s along the housing, t up from its lower edge
    A.add('side_b', FIX_L, FIX_DEPTH + 0.004, kind='side', which=1)
    A.add('frame_a', FIX_L, 0.04, kind='frame', which=0)                 # the door frame's long members (under and edge)
    A.add('frame_b', FIX_L, 0.04, kind='frame', which=1)
    A.add('end_a', FIX_W, 0.16, kind='end', which=0)                     # the end caps, housing and lens end together
    A.add('end_b', FIX_W, 0.16, kind='end', which=1)
    A.add('frame_end', FIX_W, 0.04, kind='frame', which=2)
    A.add('latch', 0.10, 0.08, kind='latch')
    A.add('bug', 0.16, 0.08, kind='bug')                                 # what lies dead in the lens (dark)
    return A


if __name__ == '__main__':
    for A in (deck_atlas(), column_atlas(), fixture_atlas()):
        print(A.name, '%dx%d' % (A.W, A.H), 'rows used', A.used_rows(), 'density %.1f' % A.density)
        for r in A.regions.values():
            print('   %-12s %5d,%5d  %5dx%-5d  %.3fx%.3f m  %.0f px/m' % (r['key'], r['x'], r['y'], r['w_px'], r['h_px'], r['w'], r['h'], r['ppm']))
    plan = pan_plan()
    print(' '.join(v + ('~' if f else '') for v, f in plan))
