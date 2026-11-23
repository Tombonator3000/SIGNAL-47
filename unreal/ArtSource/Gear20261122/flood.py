"""Floodlight (ref_floodlight.png): a twin-PAR outdoor security flood with a motion-sensor dome, on a wall bracket.
Grey painted cast metal over a reddish-brown primer: the paint is lost at the edges, corners and round the screws (primer
first, then rusty steel), with rust runs from the top edges and the screws. Two round lamp cans with a domed back, a rib
and a 6 mm bezel lip round a gasket and a hazy prismatic lens, both aimed out along +X (4 deg apart, 8 deg down), each in
a U yoke strap with hex-nut pivots on a post and boss on the box. A 4 cm fresnel sensor under a hood on the box front.
A wall plate with two bolts and a thick square arm to the box.
About 20 cm out from the wall, 32 cm wide (the heads), 29 cm tall. Pivot at the wall mount: the back face of the wall
plate is x = 0 (the wall), the flood points out along +X, Z up, the plate centred on the origin.
Export slots: Body, LampFace_01 (the lens on +Y in Blender, -Y in Unreal), LampFace_02 (the other lens); each lens
its own emissive slot."""
import math

from mathutils import Matrix, Vector

NAME = 'Floodlight'
HEAD_P = (0.135, 0.092, 0.142)     # the yoke pivot of the +Y head (the -Y head mirrors it)
YAW, PITCH = 4.0, 8.0               # each head turned out from the middle and down: both aim along +X
BOX = (0.088, 0.178, -0.120, 0.120, -0.052, 0.050)
PLATE = (0.0, 0.008, -0.028, 0.028, -0.085, 0.085)
ARM = (0.006, 0.090, -0.018, 0.018, -0.018, 0.018)
SCREWS = [(0.107, 0.037), (-0.107, 0.037), (0.107, -0.039), (-0.107, -0.039)]   # (y, z) on the box's front face
YOKE_R, YOKE_SIDE = 0.0640, 0.0592  # yoke: its bottom below the pivot, its legs out from the axis
YOKE_END = 0.0075                   # each leg's closed end above its pivot (half the strap's width)
TRUNNION = (0.0500, 0.0585, 0.0072) # the boss at each pivot: from (inside the can) to (inside the strap), out from the axis; radius
HEAD_PROF = [(0.0080, -0.0725), (0.0300, -0.0680), (0.0420, -0.0590), (0.0480, -0.0470), (0.0492, -0.0300),
             (0.0506, -0.0270), (0.0506, -0.0230), (0.0496, -0.0205), (0.0600, 0.0320),
             (0.0655, 0.0345), (0.0662, 0.0420), (0.0648, 0.0462), (0.0622, 0.0474),
             (0.0595, 0.0466), (0.0585, 0.0458), (0.0360, 0.0484), (0.0080, 0.0494)]
HEAD_ROWS = ['paint'] * 12 + ['gasket', 'gasket'] + ['LENS'] * 2


def head_frame(side):
    yaw, pitch = math.radians(YAW) * side, math.radians(PITCH)
    d = Vector((math.cos(pitch) * math.cos(yaw), math.cos(pitch) * math.sin(yaw), -math.sin(pitch)))
    s = Vector((0, 0, 1)).cross(d).normalized()
    u = d.cross(s)
    P = Vector((HEAD_P[0], HEAD_P[1] * side, HEAD_P[2]))
    return P, s, u, d


def pivots():
    """Points where paint wears round fixings: the box screws, the plate bolts, the head pivots and the posts."""
    pts = [(BOX[1], y, z) for y, z in SCREWS] + [(PLATE[1], 0.0, 0.068), (PLATE[1], 0.0, -0.068)]
    for side in (1, -1):
        P, s, u, d = head_frame(side)
        pts += [tuple(P + s * YOKE_SIDE), tuple(P - s * YOKE_SIDE), (P.x, P.y, BOX[5] + 0.005)]
    return pts


def materials(L):
    lin = L.lin

    def paint(g):
        P = g.P
        x, y, z = g.xyz(P)
        # paint: mid grey with broad tone changes, dirtier low down and on what faces down
        col = g.mix(lin((0.50, 0.51, 0.50)), lin((0.40, 0.41, 0.40)), g.mr(g.noise(P, 6, 3), 0.30, 0.72))
        col = g.mix(col, lin((0.36, 0.36, 0.34)), g.mul(g.mr(g.noise(P, 40, 3), 0.40, 0.75), 0.45))
        # where the paint goes: edges and corners, round the fixings, a few broken patches; the edge of a peel is uneven
        edge = g.edges(0.0040)
        for bx in (BOX, ARM, PLATE):   # the boxes' rounded edges, measured (the bevel node misses smooth-shaded bevels)
            d = [g.mn(g.sub(c, bx[2 * k]), g.sub(bx[2 * k + 1], c)) for k, c in enumerate((x, y, z))]
            lo, hi = g.mn(g.mn(d[0], d[1]), d[2]), g.mx(g.mx(d[0], d[1]), d[2])
            second = g.sub(g.add(g.add(d[0], d[1]), d[2]), g.add(lo, hi))
            near = g.mr(lo, -0.0015, -0.0005)
            edge = g.mx(edge, g.mul(g.mr(second, 0.0110, 0.0030, smooth=True), near))
        fix = 1.0
        for p in pivots():
            fix = g.mn(fix, g.vec('LENGTH', g.vec('SUBTRACT', P, p)))
        halo = g.mr(fix, 0.012, 0.004)
        LP = g.LP
        xl, yl, zl = g.xyz(LP)
        rl = g.vec('LENGTH', g.comb(xl, yl, 0.0))
        bezel = g.mul(g.mr(rl, 0.0590, 0.0612), g.mr(zl, 0.030, 0.034))   # the lamp heads' bezel rings (head-local coords)
        edge = g.mx(edge, g.mul(bezel, 0.9))
        edge = g.mul(edge, g.add(0.35, g.mul(g.mr(g.noise(P, 45, 3), 0.35, 0.65), 0.9)))
        patches = g.mr(g.noise(P, 14, 4, 0.6), 0.58, 0.72)
        brk = g.sub(g.noise(P, 140, 4, 0.65), 0.5)
        pf = g.add(g.add(g.mul(edge, 0.62), g.mul(halo, 0.55)), g.add(g.mul(patches, 0.55), g.mul(brk, 0.60)))
        primer = g.mr(pf, 0.47, 0.49)
        bare = g.mr(pf, 0.70, 0.73)
        lip = g.sub(g.mr(pf, 0.45, 0.50), primer)
        rust_c = g.mix(lin((0.50, 0.26, 0.09)), lin((0.30, 0.14, 0.06)), g.noise(P, 260, 3))
        col = g.mix(col, lin((0.30, 0.29, 0.27)), g.mul(lip, 0.45))
        col = g.mix(col, g.mix(lin((0.36, 0.24, 0.20)), lin((0.29, 0.19, 0.16)), g.noise(P, 300, 2)), primer)
        col = g.mix(col, rust_c, bare)
        # rust runs: from the box's top edge, from the screws and the pivots, down the faces
        streak_n = g.noise(g.mapping(P, scale=(1.0, 1.0, 0.06)), 120, 3, 0.6)
        runs = g.mul(g.mr(streak_n, 0.55, 0.66), g.mr(g.noise(P, 9, 2), 0.40, 0.58))
        top_src = g.mul(g.mr(z, BOX[5] - 0.060, BOX[5] - 0.002), g.mr(z, BOX[5] + 0.002, BOX[5]))
        below_fix = 0.0
        for p in pivots():
            dy = g.vec('LENGTH', g.comb(g.sub(x, p[0]), g.sub(y, p[1]), 0.0))
            run = g.mul(g.mr(dy, 0.0045, 0.0015), g.mul(g.mr(z, p[2] - 0.003, p[2] - 0.006), g.mr(z, p[2] - 0.055, p[2] - 0.015)))
            below_fix = g.mx(below_fix, run)
        runs = g.clamp(g.add(g.mul(runs, top_src), g.mul(below_fix, g.mr(streak_n, 0.35, 0.55))))
        col = g.mix(col, rust_c, g.mul(runs, 0.7))
        # screws on the box front: dome heads with a slot
        front = g.mr(x, BOX[1] - 0.0012, BOX[1] - 0.0002)
        sd, slot = 1.0, 0.0
        for sy, sz in SCREWS:
            dd = g.vec('LENGTH', g.comb(g.sub(y, sy), g.sub(z, sz), 0.0))
            sd = g.mn(sd, dd)
            slot = g.mx(slot, g.mul(g.mr(dd, 0.0040, 0.0034), g.mr(g.m('ABSOLUTE', g.sub(z, sz)), 0.0007, 0.0004)))
        head = g.mul(g.mr(sd, 0.0046, 0.0040), front)
        col = g.mix(col, g.mix(lin((0.40, 0.37, 0.33)), rust_c, g.noise(P, 500, 2)), head)
        col = g.mix(col, lin((0.06, 0.05, 0.05)), g.mul(slot, front))
        # the lid seam round the box near its top
        inbox = g.mul(g.band(x, BOX[0] - 0.001, BOX[1] + 0.001, 0.001), g.band(y, BOX[2] - 0.001, BOX[3] + 0.001, 0.001))
        seam = g.mul(g.mr(g.m('ABSOLUTE', g.sub(z, 0.038)), 0.0009, 0.0003), inbox)
        col = g.mix(col, lin((0.16, 0.15, 0.14)), g.mul(seam, 0.75))
        grime = g.clamp(g.add(g.mul(g.mr(g.up(), -0.2, -0.8), 0.45), g.mul(g.mr(z, -0.020, -0.052), 0.25)))
        col = g.mix(col, lin((0.24, 0.23, 0.21)), grime)
        rusty = g.clamp(g.add(bare, g.mul(runs, 0.8)))
        rough = g.add(0.58, g.mul(g.noise(P, 150, 2), 0.10))
        rough = g.mixf(rough, 0.74, primer)
        rough = g.mixf(rough, 0.86, rusty)
        h = g.add(g.mul(g.inv(primer), 0.00016), g.mul(g.mul(bare, g.noise(P, 900, 3)), 0.00012))
        h = g.add(h, g.mul(head, g.mul(g.mr(sd, 0.0046, 0.0), 0.0012)))
        h = g.sub(h, g.add(g.mul(g.mul(slot, front), 0.0006), g.mul(seam, 0.0005)))
        metal = g.mul(g.mul(bare, g.mr(g.noise(P, 400, 3), 0.55, 0.40)), 0.6)
        return {'color': col, 'rough': rough, 'metal': metal, 'height': h}

    def bolt(g):
        P = g.P
        n = g.noise(P, 600, 3)
        rust = g.mr(g.noise(P, 250, 3), 0.38, 0.62)
        col = g.mix(lin((0.40, 0.39, 0.37)), lin((0.38, 0.19, 0.08)), rust)
        edge = g.edges(0.0008)
        col = g.mix(col, lin((0.55, 0.53, 0.50)), g.mul(g.mul(edge, g.inv(rust)), 0.6))
        return {'color': col, 'rough': g.add(0.50, g.mul(rust, 0.35)), 'metal': g.mul(g.inv(rust), 0.75), 'height': g.mul(n, 0.00008)}

    def gasket(g):
        P = g.P
        n = g.noise(P, 300, 3)
        return {'color': g.mix(lin((0.05, 0.05, 0.045)), lin((0.10, 0.095, 0.085)), n), 'rough': 0.8, 'metal': 0.0}

    def sensor(g):
        LP = g.LP
        x, y, z = g.xyz(LP)
        az = g.m('ARCTAN2', y, x)
        el = g.m('ARCTAN2', z, g.vec('LENGTH', g.comb(x, y, 0.0)))
        fa = g.m('ABSOLUTE', g.sub(g.fract_turns(az, 12), 0.5))
        fe = g.m('ABSOLUTE', g.sub(g.m('FRACT', g.mul(el, 4 / (math.pi / 2))), 0.5))
        cell = g.mx(fa, fe)
        col = g.mix(lin((0.84, 0.84, 0.81)), lin((0.66, 0.66, 0.62)), g.mr(cell, 0.40, 0.5))
        col = g.mix(col, lin((0.52, 0.48, 0.40)), g.mul(g.mr(g.noise(g.P, 50, 3), 0.50, 0.75), 0.5))
        return {'color': col, 'rough': g.add(0.18, g.mul(cell, 0.2)), 'metal': 0.0, 'height': g.mul(g.sub(0.5, cell), 0.0010)}

    def lens(g):
        LP = g.LP
        x, y, z = g.xyz(LP)
        fx = g.m('ABSOLUTE', g.sub(g.m('FRACT', g.mul(x, 1 / 0.0040)), 0.5))
        fy = g.m('ABSOLUTE', g.sub(g.m('FRACT', g.mul(y, 1 / 0.0040)), 0.5))
        cell = g.mx(fx, fy)
        r = g.vec('LENGTH', g.comb(x, y, 0.0))
        col = g.mix(lin((0.64, 0.62, 0.55)), lin((0.46, 0.44, 0.38)), g.mr(cell, 0.38, 0.5))
        col = g.mix(col, lin((0.80, 0.79, 0.74)), g.mul(g.mr(cell, 0.15, 0.0), 0.35))
        # the reflector and the lamp behind the glass: brighter in the middle, a darker ring round it
        col = g.mix(col, lin((0.90, 0.88, 0.82)), g.mul(g.mr(r, 0.020, 0.008, smooth=True), 0.35))
        col = g.mix(col, lin((0.42, 0.40, 0.35)), g.mul(g.band(r, 0.024, 0.032, 0.003), 0.25))
        # hazy, dusty, yellowed, darker toward the gasket
        dirt = g.mr(g.noise(g.P, 35, 4, 0.6), 0.48, 0.72)
        col = g.mix(col, lin((0.50, 0.45, 0.34)), g.mul(dirt, 0.45))
        col = g.mix(col, lin((0.30, 0.28, 0.23)), g.mul(g.mr(r, 0.046, 0.058), 0.55))
        hot = g.mr(r, 0.058, 0.0, 0.50, 1.0, smooth=True)
        emis = g.mix((0, 0, 0, 1), lin((1.0, 0.92, 0.78)), g.mul(hot, g.add(0.70, g.mul(g.mr(cell, 0.45, 0.1), 0.3))))
        return {'color': col, 'rough': g.add(0.14, g.mul(dirt, 0.35)), 'metal': 0.0, 'height': g.mul(g.sub(0.5, cell), 0.0006),
                'emis': emis}

    return {'paint': paint, 'bolt': bolt, 'gasket': gasket, 'sensor': sensor, 'lens1': lens, 'lens2': lens}


SLOTS = {'paint': 'Body', 'bolt': 'Body', 'gasket': 'Body', 'sensor': 'Body', 'lens1': 'LampFace_01', 'lens2': 'LampFace_02'}
SLOT_ORDER = ['Body', 'LampFace_01', 'LampFace_02']


def hexnut(mb, origin, axis, size=0.0055, height=0.0040, washer=True, prio=0.5, wt=0.0010):
    """A hex nut (a six-sided lathe) on an optional washer (wt thick over the origin), its axis out of the surface."""
    zz = Vector(axis).normalized()
    xx = Vector((0, 0, 1)).cross(zz)
    if xx.length < 1e-4:
        xx = Vector((1, 0, 0))
    xx.normalize()
    yy = zz.cross(xx)
    xf = L_frame(Vector(origin), xx, yy, zz)
    if washer:
        mb.lathe([(size * 1.35, -0.0004), (size * 1.35, wt)], 10, 'bolt', xf=xf, cap1='bolt', prio=prio)
    b = wt - 0.0002 if washer else 0.0008
    mb.lathe([(size, b), (size, b + height), (size * 0.75, b + 0.0004 + height), (size * 0.35, b + 0.0008 + height)], 6, 'bolt',
             xf=xf, cap1='bolt', prio=prio)


def L_frame(o, x, y, z):
    m = Matrix.Identity(4)
    for k, v in enumerate((x, y, z)):
        m[0][k], m[1][k], m[2][k] = v.x, v.y, v.z
    m[0][3], m[1][3], m[2][3] = o
    return m


def geometry(L, mats):
    mb = L.MB('Flood_body')
    x0, x1, y0, y1, z0, z1 = BOX
    mb.add_bm(L.bm_box(*PLATE, bevel=0.0025, segs=2), 'paint', prio=0.8)       # wall plate
    mb.add_bm(L.bm_box(*ARM, bevel=0.0030, segs=2), 'paint', prio=0.8)         # the arm
    mb.add_bm(L.bm_box(x0, x1, y0, y1, z0, z1, bevel=0.0060, segs=2), 'paint')  # junction box
    for zc in (0.068, -0.068):                                                  # plate bolts
        # (the washers 1.6 mm, as at the pivots: at 1.0 mm their face stood on the QA's 1 mm z-fight line, under it after the FBX)
        hexnut(mb, (PLATE[1], 0, zc), (1, 0, 0), size=0.0050, wt=0.0016)
    heads = []
    for side, lens in ((1, 'lens1'), (-1, 'lens2')):
        P, s, u, d = head_frame(side)
        xf = L.frame(P, s, u, d)
        rows = [lens if m == 'LENS' else m for m in HEAD_ROWS]
        mb.lathe(HEAD_PROF, 20, 'paint', xf=xf, mats=rows, split=(4, 8, 12, 14), cap0='paint', cap1=lens, prio=1.0, cap_prio=1.4)
        # the U yoke: a flat strap 15 mm wide, 3 mm thick, from one side pivot down under the can and up to the other; each leg
        # runs on half a strap's width past its pivot and is closed there (the ends were open at the pivots in round 2)
        up = Vector((0, 0, 1))
        pts = [P + s * YOKE_SIDE + up * YOKE_END, P + s * YOKE_SIDE - up * YOKE_R, P - s * YOKE_SIDE - up * YOKE_R,
               P - s * YOKE_SIDE + up * YOKE_END]
        path = L.fillet(pts, [0.014, 0.014], 6)
        sq = lambda k: ((1, 1), (-1, 1), (-1, -1), (1, -1))[k]
        mb.sweep(path, 4, 0.0015, 'paint', ry=0.0075, up=d, section=sq, prio=0.7, cap0='paint', cap1='paint')
        for sgn in (1, -1):   # the pivot bolts with hex nuts, through the yoke into the can
            # (QA 22 Nov: the washer's face stood 0.7 mm off the strap's, inside the 1 mm z-fight distance: now on the strap, 1.6 mm thick)
            hexnut(mb, P + s * (sgn * (YOKE_SIDE + 0.0015)), s * sgn, size=0.0048, height=0.0032, wt=0.0016)
            # QA 22 Nov: the cans hung 4 mm clear of their yokes (can 53.7 mm from its axis at the pivot, the strap's inner face
            # 57.7). A trunnion boss cast on the can at each pivot carries it: 14 mm across, from inside the can's wall into the
            # strap (both ends buried, so no caps)
            ax = s * sgn
            xx = u.copy()
            hexframe = L_frame(P + ax * TRUNNION[0], xx, ax.cross(xx), ax)
            mb.lathe([(TRUNNION[2], 0.0), (TRUNNION[2], TRUNNION[1] - TRUNNION[0])], 10, 'paint', xf=hexframe, prio=0.6)
        # the post and boss on the box top, a nut under the yoke
        yb = P - up * (YOKE_R + 0.0015)
        boss = Vector((P.x, P.y, z1))
        mb.lathe([(0.0145, -0.0010), (0.0145, 0.0060), (0.0120, 0.0090), (0.0070, 0.0100)], 12, 'paint', xf=Matrix.Translation(boss),
                 cap1='paint', prio=0.7)
        mb.sweep([boss + Vector((0, 0, 0.009)), Vector((yb.x, yb.y, yb.z + 0.001))], 8, 0.0058, 'paint', prio=0.6)
        hexnut(mb, Vector((yb.x, yb.y, yb.z - 0.0058)), (0, 0, 1), size=0.0070, height=0.0035, washer=False)
        heads.append((P, s, u, d))
    # the motion sensor: a 4 cm faceted dome on the box front, low and in the middle, aimed out and down, under a hood
    a = Vector((1.0, 0.0, -0.5)).normalized()
    sx = Vector((0, 1, 0))
    sy = a.cross(sx)
    C = Vector((x1 - 0.002, 0.0, -0.022))
    xf = L.frame(C, sx, sy, a)
    mb.lathe([(0.0200, -0.0040), (0.0201, 0.0004), (0.0190, 0.0065), (0.0160, 0.0120), (0.0112, 0.0165), (0.0055, 0.0188)], 16,
             'sensor', xf=xf, cap1='sensor', prio=1.1)
    hood = [(0.0238, -0.0060), (0.0238, 0.0070), (0.0208, 0.0145), (0.0160, 0.0200), (0.0148, 0.0186), (0.0192, 0.0136),
            (0.0218, 0.0066), (0.0218, -0.0060)]
    mb.lathe(hood, 10, 'paint', xf=xf, arc=(math.radians(-8), math.radians(188)), loop=True, end_caps='paint', prio=0.6)
    ob = mb.build(mats, sharp_deg=42.0)
    return [ob], heads


def spec(L, mats):
    objs, heads = geometry(L, mats)
    x0, x1, y0, y1, z0, z1 = BOX
    ucx = [L.box_pts(*PLATE), L.box_pts(*ARM), L.box_pts(x0, x1, y0, y1, z0, z1)]
    for P, s, u, d in heads:
        xf = L.frame(P, s, u, d)
        ucx.append(L.cyl_pts(0.0662, -0.035, 0.0494, 10, xf) + L.cyl_pts(0.030, -0.0725, -0.065, 6, xf))
    return {
        'name': NAME, 'objects': objs, 'ao_dist': 0.04, 'ao_in_color': 0.4, 'emissive': True,
        # (3100: the trunnion bosses and the yokes' closed ends of the QA fix, 22 Nov, add 88 to round 2's 2946)
        'exports': [{'mesh': 'SM_Floodlight', 'parts': objs, 'slots': SLOTS, 'slot_order': SLOT_ORDER, 'ucx': ucx, 'budget': 3100}],
        'pivot': 'the wall mount: back face of the wall plate at x 0, plate centred on the origin; the flood points +X, Z up',
        'target_size_m': {'width': 0.32},
    }
