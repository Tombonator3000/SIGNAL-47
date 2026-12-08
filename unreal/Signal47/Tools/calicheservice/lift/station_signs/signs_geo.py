"""Station signs: the geometry as plain lists (no bpy), so it can be counted and checked before Blender.

build(lod) -> {mesh name: Mesh}; glyph_tiles() -> the numeral and letter tiles; ucx() -> collision boxes.
Every sign in its own frame: width +X, front (face A) looking down -Y, Z up. See signs_spec.py for pivots.
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import signs_spec as SP
from signs_lib import Mesh, box, tube, lathe, plane, hexnut, rot_x, rot_y, rot_z, add, mul

POLE, FASCIA, SMALL = SP.pole_atlas(), SP.fascia_atlas(), SP.small_atlas()
TRIM = dict(wrap=(0.36, 0.34))


def annulus(M, A, key, c_uv, r0, r1, z, n, slot, up=True, at=(0.0, 0.0)):
    """A flat ring at height z, mapped from above into a square region whose middle is c_uv."""
    for k in range(n):
        a0, a1 = 2 * math.pi * k / n, 2 * math.pi * (k + 1) / n
        pts, uvs = [], []
        for rr, a in ((r0, a0), (r1, a0), (r1, a1), (r0, a1)):
            x, y = rr * math.cos(a), rr * math.sin(a)
            pts.append((at[0] + x, at[1] + y, z))
            uvs.append(A.uv(key, c_uv + x, c_uv + y))
        if r0 <= 1e-9:
            pts, uvs = pts[1:], uvs[1:]
        M.face(pts, uvs, slot, out=(0, 0, 1 if up else -1))


def side_s(side, x, W):
    """A face's s (the viewer's right) for a point at x on face A (looks -y) or B (looks +y)."""
    return x + W / 2 if side == 'A' else W / 2 - x


def cabinet(M, key, edge_key, z0, z1, W, D, lit, lod):
    """A lit box cabinet: two faces in their retainer frames, and its returns as one strip."""
    H, fr = z1 - z0, SP.FRAME
    for side, sy in (('A', -1.0), ('B', 1.0)):
        k = key + side
        out = (0, sy, 0)
        yf = sy * D
        yi = sy * (D - (SP.FACE_IN if lod == 0 else 0.0))

        def uv(x, z):
            return POLE.uv(k, side_s(side, x, W), z - z0)
        xo, xi = (-W / 2, W / 2), (-W / 2 + fr, W / 2 - fr)
        zo, zi = (z0, z1), (z0 + fr, z1 - fr)
        O = [(xo[0], zo[0]), (xo[1], zo[0]), (xo[1], zo[1]), (xo[0], zo[1])]
        I = [(xi[0], zi[0]), (xi[1], zi[0]), (xi[1], zi[1]), (xi[0], zi[1])]
        for i in range(4):
            j = (i + 1) % 4
            M.face([(O[i][0], yf, O[i][1]), (O[j][0], yf, O[j][1]), (I[j][0], yf, I[j][1]), (I[i][0], yf, I[i][1])],
                   [uv(*O[i]), uv(*O[j]), uv(*I[j]), uv(*I[i])], SP.M_POLE, out=out)
            if lod == 0:
                mid = ((I[i][0] + I[j][0]) / 2, yi, (I[i][1] + I[j][1]) / 2)
                cen = (0.0, yi, (z0 + z1) / 2)
                M.face([(I[i][0], yf, I[i][1]), (I[j][0], yf, I[j][1]), (I[j][0], yi, I[j][1]), (I[i][0], yi, I[i][1])],
                       [uv(*I[i]), uv(*I[j]), uv(*I[j]), uv(*I[i])], SP.M_POLE, out=(cen[0] - mid[0], sy * 0.5, cen[2] - mid[2]))
        M.face([(p[0], yi, p[1]) for p in I], [uv(*p) for p in I], lit, out=out)
    # the returns: bottom, east end, top, west end; t from face A to face B
    runs = [((-W / 2, z0), (W / 2, z0), (0, 0, -1)), ((W / 2, z0), (W / 2, z1), (1, 0, 0)), ((W / 2, z1), (-W / 2, z1), (0, 0, 1)), ((-W / 2, z1), (-W / 2, z0), (-1, 0, 0))]
    s = 0.0
    for a, b, out in runs:
        ln = math.hypot(b[0] - a[0], b[1] - a[1])
        M.face([(a[0], -D, a[1]), (b[0], -D, b[1]), (b[0], D, b[1]), (a[0], D, a[1])],
               [POLE.uv(edge_key, s, 0), POLE.uv(edge_key, s + ln, 0), POLE.uv(edge_key, s + ln, 2 * D), POLE.uv(edge_key, s, 2 * D)], SP.M_POLE, out=out)
        s += ln


def rails(M, rows_t, z0, W, D, s0, s1, half, lod):
    """The tracks the tiles slide in: a thin bar over and under each row, on both faces."""
    if lod:
        return
    for sy in (-1.0, 1.0):
        for tc in rows_t:
            for tt in (tc + half + 0.012, tc - half - 0.012):
                for side in ('A',) if sy < 0 else ('B',):
                    xa, xb = (s0 - W / 2, s1 - W / 2) if side == 'A' else (W / 2 - s1, W / 2 - s0)
                    ya, yb = sy * (D - SP.FACE_IN), sy * (D - SP.FACE_IN + 0.009)
                    box(M, POLE, 'galv', (xa, min(ya, yb), z0 + tt - 0.006), (xb, max(ya, yb), z0 + tt + 0.006), SP.M_POLE, skip=('+y',) if sy < 0 else ('-y',), wrap=(0.28, 0.02))


def collar(M, z, down, n):
    """The saddle where the pole goes into a cabinet."""
    r = SP.POLE_R + 0.035
    za, zb = (z - 0.05, z) if down else (z, z + 0.05)
    lathe(M, POLE, 'steel', [(r, za), (r, zb)], n, SP.M_POLE, s_span=0.38, t0=0.02)
    annulus(M, POLE, 'steel', 0.2, SP.POLE_R, r, za if down else zb, n, SP.M_POLE, up=not down)


def bulb(M, bx, bz, sy, group, lod):
    slot = SP.M_BULB_A if group == 0 else SP.M_BULB_B
    D = SP.ARROW_D

    def xf(p):
        return (bx + p[0], sy * (D + p[2]), bz + p[1])
    if lod == 2:
        r = 0.035
        M.face([(bx - r, sy * (D + 0.004), bz - r), (bx + r, sy * (D + 0.004), bz - r), (bx + r, sy * (D + 0.004), bz + r), (bx - r, sy * (D + 0.004), bz + r)],
               [POLE.uv('bulb', 0.02, 0.02), POLE.uv('bulb', 0.10, 0.02), POLE.uv('bulb', 0.10, 0.10), POLE.uv('bulb', 0.02, 0.10)], slot, out=(0, sy, 0))
        return
    n = 10 if lod == 0 else 6
    if lod == 0:
        lathe(M, POLE, 'steel', [(0.030, 0.0), (0.030, 0.012), (0.022, 0.014)], n, SP.M_POLE, s_span=0.2, t0=0.3, xform=xf)
    prof = [(0.022, 0.012), (0.031, 0.026), (0.027, 0.044), (0.015, 0.056), (0.0, 0.060)] if lod == 0 else [(0.03, 0.0), (0.03, 0.03), (0.0, 0.058)]
    lathe(M, POLE, 'bulb', prof, n, slot, s_span=0.10, t0=0.01, xform=xf)


def pole_sign(lod):
    M = Mesh('SM_CalicheLift_SignPole' + ('' if lod == 0 else '_LOD%d' % lod), [SP.M_POLE, SP.M_FACE, SP.M_PRICE, SP.M_READ, SP.M_BULB_A, SP.M_BULB_B])
    R = SP.POLE_R
    n_pole = (24, 16, 8)[lod]
    n_pier = (32, 16, 8)[lod]
    girth = 2 * math.pi * R
    # the concrete foot
    lathe(M, POLE, 'pier_side', [(SP.PIER_R, SP.PIER_Z0), (SP.PIER_R, SP.PIER_Z1 - 0.03), (SP.PIER_R - 0.03, SP.PIER_Z1)], n_pier, SP.M_POLE, s_span=2 * math.pi * SP.PIER_R)
    c = SP.PIER_R + 0.02
    annulus(M, POLE, 'pier_top', c, SP.FLANGE_R - 0.01 if lod < 2 else 0.0, SP.PIER_R - 0.03, SP.PIER_Z1, n_pier, SP.M_POLE)
    if lod < 2:
        # grout pad, flange, weld, anchor bolts, gussets
        lathe(M, POLE, 'pier_top', [(SP.GROUT_R, SP.PIER_Z1), (SP.FLANGE_R, SP.GROUT_Z1)], n_pier, SP.M_POLE, s_span=0.3, t0=0.02)
        lathe(M, POLE, 'steel', [(SP.FLANGE_R, SP.GROUT_Z1), (SP.FLANGE_R, SP.FLANGE_Z1)], n_pier, SP.M_POLE, s_span=0.38, t0=0.3)
        annulus(M, POLE, 'flange', SP.FLANGE_R + 0.01, R, SP.FLANGE_R, SP.FLANGE_Z1, n_pier, SP.M_POLE)
        lathe(M, POLE, 'steel', [(R + 0.014, SP.FLANGE_Z1), (R + 0.009, SP.FLANGE_Z1 + 0.010), (R, SP.FLANGE_Z1 + 0.016)], n_pole, SP.M_POLE, s_span=0.38, t0=0.2)
        for k in range(SP.BOLTS):
            a = 2 * math.pi * (k + 0.5) / SP.BOLTS
            bx, by = SP.BOLT_RING * math.cos(a), SP.BOLT_RING * math.sin(a)
            if lod == 0:
                hexnut(M, POLE, 'steel', (bx, by, SP.FLANGE_Z1), 0.034, 0.005, SP.M_POLE, n=10)
                hexnut(M, POLE, 'steel', (bx, by, SP.FLANGE_Z1 + 0.005), 0.026, 0.022, SP.M_POLE)
                hexnut(M, POLE, 'steel', (bx, by, SP.FLANGE_Z1 + 0.027), 0.013, 0.045 + 0.02 * (k % 3), SP.M_POLE, n=8)
            else:
                hexnut(M, POLE, 'steel', (bx, by, SP.FLANGE_Z1), 0.026, 0.05, SP.M_POLE, n=4)
            # a gusset between each pair of bolts
            g = 2 * math.pi * k / SP.BOLTS
            ux, uy = math.cos(g), math.sin(g)
            px, py = -uy * 0.006, ux * 0.006
            p0, p1, p2 = (R * ux, R * uy, SP.FLANGE_Z1), ((SP.FLANGE_R - 0.03) * ux, (SP.FLANGE_R - 0.03) * uy, SP.FLANGE_Z1), (R * ux, R * uy, SP.FLANGE_Z1 + 0.17)
            uv3 = [POLE.uv('steel', 0.05, 0.05), POLE.uv('steel', 0.13, 0.05), POLE.uv('steel', 0.05, 0.22)]
            for sgn in (-1, 1):
                M.face([(p[0] + sgn * px, p[1] + sgn * py, p[2]) for p in (p0, p1, p2)], uv3, SP.M_POLE, out=(sgn * px, sgn * py, 0))
            M.face([(p1[0] - px, p1[1] - py, p1[2]), (p1[0] + px, p1[1] + py, p1[2]), (p2[0] + px, p2[1] + py, p2[2]), (p2[0] - px, p2[1] - py, p2[2])],
                   [POLE.uv('steel', 0.30, 0.05), POLE.uv('steel', 0.31, 0.05), POLE.uv('steel', 0.31, 0.22), POLE.uv('steel', 0.30, 0.22)], SP.M_POLE, out=(ux, uy, 0.6))
    # the shaft, where it shows
    z_low0 = SP.FLANGE_Z1 if lod < 2 else SP.PIER_Z1
    lathe(M, POLE, 'pole_low', [(R, z_low0), (R, 1.5), (R, SP.POLE_LOW_Z1)] if lod == 0 else [(R, z_low0), (R, SP.POLE_LOW_Z1)], n_pole, SP.M_POLE, s_span=girth, t0=z_low0 - SP.FLANGE_Z1)
    for za, zb, t0 in ((SP.POLE_LOW_Z1, SP.ARROW_Z - SP.ARROW_TAIL, 0.0), (SP.ARROW_Z + SP.ARROW_TAIL, SP.READ_Z0, SP.ARROW_Z + SP.ARROW_TAIL - SP.POLE_LOW_Z1),
                       (SP.READ_Z1, SP.PRICE_Z0, 1.20), (SP.PRICE_Z1, SP.OVAL_Z - SP.OVAL_B + 0.02, 1.45)):
        lathe(M, POLE, 'pole_high', [(R, za), (R, zb)], n_pole, SP.M_POLE, s_span=girth, t0=t0)
    if lod == 0:
        # the disconnect on the forecourt side, its two straps, the conduit up from the ground
        bx0, bx1 = -(R + 0.105), -(R + 0.005)
        box(M, POLE, 'galv', (bx0, -0.10, 1.22), (bx1, 0.10, 1.52), SP.M_POLE, skip=('-x', '+x'), wrap=(0.28, 0.3))
        M.face([(bx0, -0.10, 1.22), (bx0, 0.10, 1.22), (bx0, 0.10, 1.52), (bx0, -0.10, 1.52)],
               [POLE.uv('swbox', 0.20, 0.0), POLE.uv('swbox', 0.0, 0.0), POLE.uv('swbox', 0.0, 0.30), POLE.uv('swbox', 0.20, 0.30)], SP.M_POLE, out=(-1, 0, 0))
        box(M, POLE, 'steel', (bx0 - 0.004, -0.125, 1.33), (bx0 + 0.03, -0.10, 1.45), SP.M_POLE, skip=('+y',), wrap=(0.3, 0.3))      # the handle
        for zz in (1.27, 1.47):
            lathe(M, POLE, 'steel', [(R + 0.001, zz - 0.014), (R + 0.005, zz - 0.012), (R + 0.005, zz + 0.012), (R + 0.001, zz + 0.014)], n_pole, SP.M_POLE, s_span=0.38, t0=0.1)
        tube(M, POLE, 'galv', [(-0.315, 0.05, -0.05), (-0.315, 0.05, 0.86), (-0.305, 0.05, 0.97), (-0.275, 0.05, 1.07), (-0.235, 0.05, 1.15), (-0.215, 0.05, 1.22)], 0.0125, 8, SP.M_POLE, s_fit=0.48, t_fit=0.08)
        for zz in (0.2, 0.7):
            box(M, POLE, 'steel', (-0.335, 0.03, zz - 0.012), (-0.28, 0.07, zz + 0.012), SP.M_POLE, wrap=(0.3, 0.3))
        # the feed goes on up the shaft's north-west side into the arrow and the reader board, strapped twice
        cx_, cy_ = -(R + 0.016) * 0.906, (R + 0.016) * 0.423
        tube(M, POLE, 'galv', [(-(R + 0.05), 0.07, 1.52), (-(R + 0.05), 0.07, 1.60), (-(R + 0.03), 0.07, 1.69), (cx_, cy_, 1.80), (cx_, cy_, SP.ARROW_Z - SP.ARROW_TAIL)], 0.0125, 8, SP.M_POLE, s_fit=0.48, t_fit=0.08)
        tube(M, POLE, 'galv', [(cx_, cy_, SP.ARROW_Z + SP.ARROW_TAIL), (cx_, cy_, SP.READ_Z0)], 0.0125, 8, SP.M_POLE, s_fit=0.3, t_fit=0.08)
        for zz in (2.15, 2.52):
            box(M, POLE, 'steel', (cx_ - 0.022, cy_ - 0.022, zz - 0.012), (cx_ + 0.022, cy_ + 0.022, zz + 0.012), SP.M_POLE, wrap=(0.3, 0.3))
        # the hand hole's cover (painted at 107 degrees round from the east): a plate stood off the shaft
        a = (girth * 0.5 - 0.19) / R
        cx, cy = math.cos(a), math.sin(a)
        tx, ty = -cy, cx
        pts = []
        for (w, h) in ((-0.05, -0.09), (0.05, -0.09), (0.05, 0.09), (-0.05, 0.09)):
            pts.append(((R + 0.006) * cx + w * tx, (R + 0.006) * cy + w * ty, 0.95 + h))
        s_c = girth * 0.5 - 0.19
        M.face(pts, [POLE.uv('pole_low', s_c + w, 0.95 + h - SP.FLANGE_Z1) for (w, h) in ((-0.05, -0.09), (0.05, -0.09), (0.05, 0.09), (-0.05, 0.09))], SP.M_POLE, out=(cx, cy, 0))
    # the arrow: a yellow box cabinet pointing at the forecourt (west), bulbs on both faces
    D = SP.ARROW_D
    zc = SP.ARROW_Z
    out_line = [(SP.ARROW_HALF, -SP.ARROW_TAIL), (SP.ARROW_HALF, SP.ARROW_TAIL), (SP.ARROW_NECK, SP.ARROW_TAIL), (SP.ARROW_NECK, SP.ARROW_HEAD),
                (-SP.ARROW_HALF, 0.0), (SP.ARROW_NECK, -SP.ARROW_HEAD), (SP.ARROW_NECK, -SP.ARROW_TAIL)]
    for side, sy in (('A', -1.0), ('B', 1.0)):
        def uv(x, z):
            return POLE.uv('arrow' + side, side_s(side, x, SP.ARROW_W), z + SP.ARROW_H / 2)
        for poly in ([out_line[0], out_line[1], out_line[2], out_line[6]], [out_line[3], out_line[4], out_line[5]]):
            M.face([(x, sy * D, zc + z) for x, z in poly], [uv(x, z) for x, z in poly], SP.M_POLE, out=(0, sy, 0))
        for (bx, bz, grp) in __import__('signs_bulbs').PLACES:
            bulb(M, bx, zc + bz, sy, grp, lod)
    s = 0.0
    for i in range(len(out_line)):
        a, b = out_line[i], out_line[(i + 1) % len(out_line)]
        ln = math.hypot(b[0] - a[0], b[1] - a[1])
        k = min(1.0, 0.38 / ln)
        nx, nz = (b[1] - a[1]), -(b[0] - a[0])
        mid = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
        if nx * (mid[0] + 0.1) + nz * mid[1] < 0:
            nx, nz = -nx, -nz
        M.face([(a[0], -D, zc + a[1]), (b[0], -D, zc + b[1]), (b[0], D, zc + b[1]), (a[0], D, zc + a[1])],
               [POLE.uv('yellow', 0.01, 0.01), POLE.uv('yellow', 0.01 + ln * k, 0.01), POLE.uv('yellow', 0.01 + ln * k, 0.01 + 2 * D), POLE.uv('yellow', 0.01, 0.01 + 2 * D)], SP.M_POLE, out=(nx, 0, nz))
    # the reader board and the price cabinet
    cabinet(M, 'read', 'read_edge', SP.READ_Z0, SP.READ_Z1, SP.READ_W, SP.READ_D, SP.M_READ, lod)
    rails(M, SP.READ_ROW_T, SP.READ_Z0, SP.READ_W, SP.READ_D, SP.FRAME + 0.01, SP.READ_W - SP.FRAME - 0.01, SP.LETTER_H / 2, lod)
    cabinet(M, 'price', 'price_edge', SP.PRICE_Z0, SP.PRICE_Z1, SP.PRICE_W, SP.PRICE_D, SP.M_PRICE, lod)
    rails(M, SP.PRICE_ROW_T, SP.PRICE_Z0, SP.PRICE_W, SP.PRICE_D, SP.DIGIT_S[0] - SP.DIGIT_W / 2 - 0.025, SP.DIGIT_S[2] + SP.DIGIT_W / 2 + 0.025, SP.DIGIT_H / 2, lod)
    if lod < 2:
        for z, down in ((SP.READ_Z0, True), (SP.READ_Z1, False), (SP.PRICE_Z0, True), (SP.PRICE_Z1, False), (SP.OVAL_Z - SP.OVAL_B + 0.02, True)):
            collar(M, z, down, n_pole)
    if lod == 0:
        # what a driver sees from below: two channel irons under each cabinet, U-bolted round the pole; a hasp and two hinges on each cabinet's east end
        for z0, half, d in ((SP.READ_Z0, 1.12, SP.READ_D), (SP.PRICE_Z0, 1.12, SP.PRICE_D), (SP.OVAL_Z - SP.OVAL_B + 0.02, 0.62, SP.OVAL_D)):
            for sy in (-1, 1):
                ya, yb = sorted((sy * (R + 0.012), sy * (R + 0.062)))
                box(M, POLE, 'steel', (-half, ya, z0 - 0.075), (half, yb, z0 - 0.005), SP.M_POLE, wrap=(0.38, 0.38))
                box(M, POLE, 'steel', (-half, ya, z0 - 0.075), (half, yb + 0.0, z0 - 0.068), SP.M_POLE, skip=('+z',), wrap=(0.38, 0.38))
            for sx in (-1, 1):
                tube(M, POLE, 'steel', [(sx * (R + 0.03), -(R + 0.075), z0 - 0.04), (sx * (R + 0.03), R + 0.075, z0 - 0.04)], 0.009, 6, SP.M_POLE, s_fit=0.3, t_fit=0.05, cap_start=True, cap_end=True)
                for sy in (-1, 1):
                    hexnut(M, POLE, 'steel', (sx * (R + 0.03), sy * (R + 0.064), z0 - 0.04), 0.016, 0.012 * sy, SP.M_POLE, axis='y')
        for z0, z1, d in ((SP.READ_Z0, SP.READ_Z1, SP.READ_D), (SP.PRICE_Z0, SP.PRICE_Z1, SP.PRICE_D)):
            xw = SP.READ_W / 2
            box(M, POLE, 'steel', (xw, -0.03, (z0 + z1) / 2 - 0.05), (xw + 0.014, 0.03, (z0 + z1) / 2 + 0.05), SP.M_POLE, skip=('-x',), wrap=(0.38, 0.38))
            for zh in (z0 + 0.18, z1 - 0.18):
                tube(M, POLE, 'steel', [(xw + 0.008, d - 0.012, zh - 0.06), (xw + 0.008, d - 0.012, zh + 0.06)], 0.008, 6, SP.M_POLE, s_fit=0.2, t_fit=0.05, cap_start=True, cap_end=True)
        # the bent corner: face A's retainer torn loose at the low east corner where the rock hit, and curled out
        W, z0 = SP.READ_W, SP.READ_Z0
        tri = [((W / 2, z0 + 0.26), (W, 0.26), 0.0), ((W / 2 - 0.30, z0), (W - 0.30, 0.0), 0.0), ((W / 2 + 0.015, z0 - 0.02), (W, 0.0), 0.085), ((W / 2 - 0.10, z0 + 0.10), (W - 0.10, 0.10), 0.03)]
        P = [(p[0][0], -SP.READ_D - p[2], p[0][1]) for p in tri]
        U = [POLE.uv('readA', *p[1]) for p in tri]
        for idx in ((0, 3, 2), (3, 1, 2)):
            for flip in (1, -1):
                M.face([P[i] for i in idx], [U[i] for i in idx], SP.M_POLE, out=(0.2 * flip, -flip, 0.2 * flip))
        # face B's bottom retainer strip hanging by its east screws
        M.xf = lambda p: rot_y(p, 5.5, about=(SP.READ_W / 2 - 0.15, 0.0, SP.READ_Z0 + 0.03))
        box(M, POLE, 'steel', (-SP.READ_W / 2 + 0.9, SP.READ_D + 0.002, SP.READ_Z0 - 0.01), (SP.READ_W / 2 - 0.15, SP.READ_D + 0.012, SP.READ_Z0 + 0.045), SP.M_POLE, wrap=(0.38, 0.05))
        M.xf = None
        # an old nest on the price cabinet, in the lee of the pole
        lathe(M, POLE, 'nest', [(0.17, 0.0), (0.18, 0.05), (0.14, 0.10), (0.085, 0.105), (0.06, 0.06), (0.0, 0.05)], 10, SP.M_POLE, axis_at=(0.42, 0.02, SP.PRICE_Z1), s_span=0.34, t0=0.01)
    # the brand oval
    n = (72, 40, 16)[lod]
    A_, B_, Dv, zc = SP.OVAL_A, SP.OVAL_B, SP.OVAL_D, SP.OVAL_Z
    ai, bi = A_ - SP.RETAIN, B_ - SP.RETAIN
    per = SP.oval_perimeter()
    ang = [-math.pi / 2 + 2 * math.pi * k / n for k in range(n + 1)]
    for side, sy in (('A', -1.0), ('B', 1.0)):
        def uv(x, z):
            return POLE.uv('oval' + side, side_s(side, x, 2 * A_), z + B_)
        yf = sy * Dv
        rec = SP.FACE_IN if lod == 0 else 0.0
        dome = 0.07 if lod < 2 else 0.0
        rings = (1.0, 0.72, 0.38) if lod == 0 else ((1.0, 0.5) if lod == 1 else (1.0,))

        def fy(rho):
            return sy * (Dv - rec + dome * (1 - rho * rho) + (rec if rho < 1 else 0) * 0)
        for k in range(n):
            a0, a1 = ang[k], ang[k + 1]
            o0, o1 = (A_ * math.cos(a0), B_ * math.sin(a0)), (A_ * math.cos(a1), B_ * math.sin(a1))
            i0, i1 = (ai * math.cos(a0), bi * math.sin(a0)), (ai * math.cos(a1), bi * math.sin(a1))
            M.face([(o0[0], yf, zc + o0[1]), (o1[0], yf, zc + o1[1]), (i1[0], yf, zc + i1[1]), (i0[0], yf, zc + i0[1])], [uv(*o0), uv(*o1), uv(*i1), uv(*i0)], SP.M_POLE, out=(0, sy, 0))
            if lod == 0:
                M.face([(i0[0], yf, zc + i0[1]), (i1[0], yf, zc + i1[1]), (i1[0], fy(1.0), zc + i1[1]), (i0[0], fy(1.0), zc + i0[1])], [uv(*i0), uv(*i1), uv(*i1), uv(*i0)], SP.M_POLE,
                       out=(-math.cos((a0 + a1) / 2), sy * 0.5, -math.sin((a0 + a1) / 2)))
            for ra, rb in zip(rings, rings[1:] + (0.0,)):
                p = [(i0[0] * ra, i0[1] * ra, ra), (i1[0] * ra, i1[1] * ra, ra), (i1[0] * rb, i1[1] * rb, rb), (i0[0] * rb, i0[1] * rb, rb)]
                if rb == 0.0:
                    p = p[:3]
                M.face([(q[0], fy(q[2]), zc + q[1]) for q in p], [uv(q[0], q[1]) for q in p], SP.M_FACE, out=(0, sy, 0))
    for k in range(n):
        a0, a1 = ang[k], ang[k + 1]
        o0, o1 = (A_ * math.cos(a0), B_ * math.sin(a0)), (A_ * math.cos(a1), B_ * math.sin(a1))
        s0, s1 = per * k / n, per * (k + 1) / n
        M.face([(o0[0], -Dv, zc + o0[1]), (o1[0], -Dv, zc + o1[1]), (o1[0], Dv, zc + o1[1]), (o0[0], Dv, zc + o0[1])],
               [POLE.uv('band_oval', s0, 0), POLE.uv('band_oval', s1, 0), POLE.uv('band_oval', s1, 2 * Dv), POLE.uv('band_oval', s0, 2 * Dv)], SP.M_POLE,
               out=(math.cos((a0 + a1) / 2), 0, math.sin((a0 + a1) / 2)))
    return M


# ------------------------------------------------------------------ the card shingle and its bracket
def card_bracket(lod):
    M = Mesh('SM_CalicheLift_SignCardBracket' + ('_LOD1' if lod else ''), [SP.M_SMALL])
    R, n = SP.POLE_R, (16 if lod == 0 else 8)
    for zz in (0.0, 0.30):
        lathe(M, SMALL, 'steel', [(R + 0.001, zz - 0.02), (R + 0.007, zz - 0.017), (R + 0.007, zz + 0.017), (R + 0.001, zz + 0.02)], n, SP.M_SMALL, s_span=0.28, t0=0.05)
        box(M, SMALL, 'steel', (-R - 0.05, -0.012, zz - 0.02), (-R - 0.004, 0.012, zz + 0.02), SP.M_SMALL, wrap=(0.28, 0.28))        # the clamp's ears
    box(M, SMALL, 'steel', (-SP.BRACKET_ARM, -0.015, -0.015), (-R - 0.004, 0.015, 0.015), SP.M_SMALL, skip=('+x',), wrap=(0.28, 0.03))    # the arm
    hexnut(M, SMALL, 'steel', (-SP.BRACKET_ARM - 0.03, 0.0, 0.0), 0.024, 0.03, SP.M_SMALL, axis='x', n=8)                              # its ball end
    pts = [(-R - 0.03, 0.0, 0.30), (-R - 0.12, 0.0, 0.285), (-R - 0.25, 0.0, 0.225), (-R - 0.38, 0.0, 0.13), (-R - 0.47, 0.0, 0.05), (-R - 0.52, 0.0, 0.012)]
    tube(M, SMALL, 'steel', pts if lod == 0 else pts[::2] + [pts[-1]], 0.009, 6 if lod == 0 else 4, SP.M_SMALL, s_fit=0.28, t_fit=0.05)
    for hx in (SP.SHINGLE_X - SP.SHINGLE_W / 2 + 0.07, SP.SHINGLE_X + SP.SHINGLE_W / 2 - 0.07):
        tube(M, SMALL, 'steel', [(hx, 0.0, -0.012), (hx, 0.0, -0.05), (hx + 0.012, 0.0, -0.068), (hx, 0.0, -0.082)], 0.004, 4, SP.M_SMALL, s_fit=0.1, t_fit=0.03)
    return M


def hung_panel(M, key, W, H, z_top, t_edge=0.012):
    """A double-faced plate hanging with its top edge at z_top; both faces show the same painted region."""
    for sy in (-1.0, 1.0):
        y = sy * t_edge / 2
        pts = [(-W / 2, y, z_top - H), (W / 2, y, z_top - H), (W / 2, y, z_top), (-W / 2, y, z_top)]
        M.face(pts, [SMALL.uv(key, (p[0] + W / 2) if sy < 0 else (W / 2 - p[0]), p[2] - (z_top - H)) for p in pts], SP.M_SMALL, out=(0, sy, 0))
    box(M, SMALL, 'steel', (-W / 2, -t_edge / 2, z_top - H), (W / 2, t_edge / 2, z_top), SP.M_SMALL, skip=('-y', '+y'), wrap=(0.28, 0.02))


def card_shingle(lod):
    M = Mesh('SM_CalicheLift_SignCardShingle' + ('_LOD1' if lod else ''), [SP.M_SMALL])
    W, H = SP.SHINGLE_W, SP.SHINGLE_H
    hung_panel(M, 'shingle', W, H, -0.03)
    if lod == 0:
        for hx in (-W / 2 + 0.07, W / 2 - 0.07):
            tube(M, SMALL, 'steel', [(hx, 0.0, 0.0), (hx - 0.01, 0.0, -0.014), (hx, 0.0, -0.03), (hx, 0.0, -0.045)], 0.004, 4, SP.M_SMALL, s_fit=0.1, t_fit=0.03)
        # a rolled rim round the plate
        for (lo, hi) in (((-W / 2 - 0.006, -0.011, -0.03 - H - 0.006), (W / 2 + 0.006, 0.011, -0.03 - H + 0.008)), ((-W / 2 - 0.006, -0.011, -0.038), (W / 2 + 0.006, 0.011, -0.024)),
                         ((-W / 2 - 0.006, -0.011, -0.03 - H), (-W / 2 + 0.008, 0.011, -0.03)), ((W / 2 - 0.008, -0.011, -0.03 - H), (W / 2 + 0.006, 0.011, -0.03))):
            box(M, SMALL, 'steel', lo, hi, SP.M_SMALL, wrap=(0.28, 0.02))
    return M


# ------------------------------------------------------------------ the fascia board, the gooseneck, the bay's wall sign
def fascia(lod):
    M = Mesh('SM_CalicheLift_SignFascia' + ('_LOD1' if lod else ''), [SP.M_FASCIA])
    W, H, z0, T = SP.BOARD_W, SP.BOARD_H, SP.BOARD_Z0, SP.BOARD_T
    PW = W / SP.BOARD_PANELS
    nx, nz = (8, 3) if lod == 0 else (1, 1)
    for k in range(SP.BOARD_PANELS):
        x0 = -W / 2 + k * PW

        def bow(u, v):                       # sheet steel never lies flat: each sheet bellies a few millimetres
            return -0.007 * math.sin(math.pi * u) * math.sin(math.pi * v) * (1.0 if k != 1 else -0.6) if lod == 0 else 0.0
        for i in range(nx):
            for j in range(nz):
                c = [(i / nx, j / nz), ((i + 1) / nx, j / nz), ((i + 1) / nx, (j + 1) / nz), (i / nx, (j + 1) / nz)]
                M.face([(x0 + u * PW, bow(u, v), z0 + v * H) for u, v in c], [FASCIA.uv('board%d' % k, u * PW, v * H) for u, v in c], SP.M_FASCIA, out=(0, -1, 0))
        for h in range(2):
            xa = x0 + h * PW / 2
            M.face([(xa, T, z0), (xa + PW / 2, T, z0), (xa + PW / 2, T, z0 + H), (xa, T, z0 + H)],
                   [FASCIA.uv('board_back', PW / 2, 0), FASCIA.uv('board_back', 0, 0), FASCIA.uv('board_back', 0, H), FASCIA.uv('board_back', PW / 2, H)], SP.M_FASCIA, out=(0, 1, 0))
    # the angle-iron frame round the sheets (its lip 18 mm over their edges), posts and raking struts behind
    lip, pr = 0.018, 0.010
    for lo, hi in (((-W / 2 - 0.006, -pr, z0 - 0.006), (W / 2 + 0.006, T + 0.004, z0 + lip)), ((-W / 2 - 0.006, -pr, z0 + H - lip), (W / 2 + 0.006, T + 0.004, z0 + H + 0.006)),
                   ((-W / 2 - 0.006, -pr, z0 + lip), (-W / 2 + lip, T + 0.004, z0 + H - lip)), ((W / 2 - lip, -pr, z0 + lip), (W / 2 + 0.006, T + 0.004, z0 + H - lip))):
        box(M, FASCIA, 'steel', lo, hi, SP.M_FASCIA, wrap=(0.38, 0.38))
    if lod == 0:
        for k in (1, 2):                      # a cover strip over each joint
            xj = -W / 2 + k * PW
            box(M, FASCIA, 'steel', (xj - 0.014, -0.006, z0 + lip), (xj + 0.014, 0.0, z0 + H - lip), SP.M_FASCIA, skip=('+y',), wrap=(0.38, 0.38))
    for px in (-3.3, -1.2, 1.2, 3.3):
        box(M, FASCIA, 'steel', (px - 0.025, T + 0.004, 0.0), (px + 0.025, T + 0.054, z0 + H), SP.M_FASCIA, skip=('-z',), wrap=(0.38, 0.38))
        box(M, FASCIA, 'steel', (px - 0.07, T - 0.04, 0.0), (px + 0.07, T + 0.10, 0.008), SP.M_FASCIA, skip=('-z',), wrap=(0.38, 0.38))
        tube(M, FASCIA, 'steel', [(px, T + 0.054, z0 + 0.72), (px, 0.52, 0.012)], 0.022, 4, SP.M_FASCIA, s_fit=0.38, t_fit=0.1, phase=0.5)
        box(M, FASCIA, 'steel', (px - 0.06, 0.46, 0.0), (px + 0.06, 0.58, 0.008), SP.M_FASCIA, skip=('-z',), wrap=(0.38, 0.38))
        if lod == 0:
            for (py, sz) in ((T + 0.03, 0.15), (0.52, 0.12)):                      # tar patches where the feet go through the roofing
                M.face([(px - sz, py - sz, 0.002), (px + sz, py - sz, 0.002), (px + sz, py + sz, 0.002), (px - sz, py + sz, 0.002)],
                       [FASCIA.uv('roofpad', 0, 0), FASCIA.uv('roofpad', 0.3, 0), FASCIA.uv('roofpad', 0.3, 0.3), FASCIA.uv('roofpad', 0, 0.3)], SP.M_FASCIA, out=(0, 0, 1))
            for nz_ in (0.3, 0.75):
                hexnut(M, FASCIA, 'steel', (px, T + 0.054, z0 + nz_), 0.011, 0.008, SP.M_FASCIA, axis='y')
    if lod == 0:
        # the lamps' conduit along the back, a junction box in the middle
        tube(M, FASCIA, 'steel', [(SP.GOOSE_X[0], T + 0.075, z0 + H - 0.05), (SP.GOOSE_X[-1], T + 0.075, z0 + H - 0.05)], 0.011, 6, SP.M_FASCIA, s_fit=0.38, t_fit=0.07)
        box(M, FASCIA, 'steel', (-0.06, T + 0.055, z0 + H - 0.11), (0.06, T + 0.11, z0 + H + 0.0), SP.M_FASCIA, wrap=(0.38, 0.38))
        for gx in SP.GOOSE_X:
            tube(M, FASCIA, 'steel', [(gx, T + 0.075, z0 + H - 0.05), (gx, T / 2 + 0.02, z0 + H + 0.012)], 0.011, 6, SP.M_FASCIA, s_fit=0.3, t_fit=0.07)
    return M


def goose_lamp(lod):
    """The gooseneck: pivot at its flange on the board's top rail; the shade hangs in front of the board (-y) and looks back at it."""
    M = Mesh('SM_CalicheLift_SignGooseLamp' + ('_LOD1' if lod else ''), [SP.M_FASCIA, SP.M_GOOSE])
    n_arm, n_sh = (10, 22) if lod == 0 else (5, 10)
    rise, reach = SP.GOOSE_RISE, SP.GOOSE_REACH
    steps = 12 if lod == 0 else 5
    rad = reach / 2
    path = [(0, 0, 0.0), (0, 0, 0.14)] + [(0.0, -rad + rad * math.cos(math.pi * i / steps), 0.14 + (rise - 0.14) * math.sin(math.pi * i / steps) * 1.0) for i in range(1, steps)]
    end = (0.0, -reach, 0.12)
    path += [(0.0, -reach + 0.012, 0.19), end]
    tube(M, FASCIA, 'arm', path, 0.0135, n_arm, SP.M_FASCIA, s_fit=0.29, t_fit=0.10)
    lathe(M, FASCIA, 'steel', [(0.042, 0.0), (0.042, 0.007), (0.022, 0.012), (0.016, 0.03)], n_arm, SP.M_FASCIA, s_span=0.3, t0=0.02)        # the flange
    tilt = 24.0                                           # the mouth turned towards the board

    def xf(p):
        return add(rot_x(p, tilt), end)
    R = SP.GOOSE_SHADE_R
    outer = [(R, -0.150), (R - 0.006, -0.138), (0.115, -0.092), (0.055, -0.058), (0.032, -0.030), (0.024, 0.004)]
    if lod:
        outer = [outer[0], outer[2], outer[3], outer[5]]
    lathe(M, FASCIA, 'shade', outer, n_sh, SP.M_FASCIA, s_span=2 * math.pi * R, t0=0.0, xform=xf)
    inner = [(0.03, -0.045), (0.11, -0.096), (R - 0.004, -0.150)]
    for (ra, za), (rb, zb) in zip(inner[:-1], inner[1:]):
        for k in range(n_sh):
            a0, a1 = 2 * math.pi * k / n_sh, 2 * math.pi * (k + 1) / n_sh
            q = [(ra, a0, za), (rb, a0, zb), (rb, a1, zb), (ra, a1, za)]
            M.face([xf((r * math.cos(a), r * math.sin(a), z)) for r, a, z in q], [FASCIA.uv('shade_in', 0.18 + r * math.cos(a), 0.18 + r * math.sin(a)) for r, a, z in q],
                   SP.M_FASCIA, out=sub3(xf((0, 0, -1.0)), xf((0, 0, 0))))
    M.face([xf((0.03 * math.cos(2 * math.pi * k / n_sh), 0.03 * math.sin(2 * math.pi * k / n_sh), -0.045)) for k in range(n_sh)],
           [FASCIA.uv('shade_in', 0.18, 0.18)] * n_sh, SP.M_FASCIA, out=sub3(xf((0, 0, -1.0)), xf((0, 0, 0))))
    # the bulb (the lens slot): walked from its tip up to the socket, so it faces outwards
    prof = [(0.0, -0.150), (0.020, -0.143), (0.031, -0.122), (0.029, -0.098), (0.015, -0.070), (0.013, -0.045)] if lod == 0 else [(0.0, -0.150), (0.031, -0.12), (0.013, -0.045)]
    lathe(M, FASCIA, 'lens', prof, 8 if lod == 0 else 5, SP.M_GOOSE, s_span=0.09, t0=0.005, xform=xf)
    return M


def sub3(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def goose_aim():
    """Where the lamp's mouth is and which way it looks, in the lamp's frame (for the game's spot light)."""
    end = (0.0, -SP.GOOSE_REACH, 0.12)
    mouth = add(rot_x((0, 0, -0.12), 24.0), end)
    d = rot_x((0, 0, -1.0), 24.0)
    return mouth, d


def bay_wall(lod):
    """The bay's wall sign: a pan of sheet steel 20 mm off the wall. Pivot: the wall's face behind its middle."""
    M = Mesh('SM_CalicheLift_SignBayWall' + ('_LOD1' if lod else ''), [SP.M_FASCIA])
    W, H, d = SP.BAY_W, SP.BAY_H, 0.02
    nx, nz = (8, 6) if lod == 0 else (1, 1)

    def y(u, v):
        if lod:
            return -d
        s, t = u * W, v * H
        dent = 0.010 * math.exp(-((s - 1.45) ** 2 + (t - 0.55) ** 2) / 0.07 ** 2 / 2)
        return -d - 0.004 * math.sin(math.pi * u) * math.sin(math.pi * v) + dent
    for i in range(nx):
        for j in range(nz):
            c = [(i / nx, j / nz), ((i + 1) / nx, j / nz), ((i + 1) / nx, (j + 1) / nz), (i / nx, (j + 1) / nz)]
            M.face([(-W / 2 + u * W, y(u, v), -H / 2 + v * H) for u, v in c], [FASCIA.uv('bay', u * W, v * H) for u, v in c], SP.M_FASCIA, out=(0, -1, 0))
    e = 0.004
    for (a, b, out, uva, uvb) in (((-W / 2, -H / 2), (W / 2, -H / 2), (0, 0, -1), (0, e), (W, e)), ((W / 2, -H / 2), (W / 2, H / 2), (1, 0, 0), (W - e, 0), (W - e, H)),
                                  ((W / 2, H / 2), (-W / 2, H / 2), (0, 0, 1), (W, H - e), (0, H - e)), ((-W / 2, H / 2), (-W / 2, -H / 2), (-1, 0, 0), (e, H), (e, 0))):
        M.face([(a[0], -d, a[1]), (b[0], -d, b[1]), (b[0], 0, b[1]), (a[0], 0, a[1])], [FASCIA.uv('bay', *uva), FASCIA.uv('bay', *uvb), FASCIA.uv('bay', *uvb), FASCIA.uv('bay', *uva)], SP.M_FASCIA, out=out)
    if lod == 0:
        for (sx, sz) in [(x, z) for x in (0.05, W / 2, W - 0.05) for z in (0.05, H - 0.05)] + [(0.05, H / 2), (W - 0.05, H / 2)]:
            hexnut(M, FASCIA, 'steel', (-W / 2 + sx, -d - 0.004, -H / 2 + sz), 0.009, 0.004, SP.M_FASCIA, axis='y', n=6)
    return M


# ------------------------------------------------------------------ the small signs
def soffit_sign(name, key, W, lod):
    """A sign hung from the canopy's soffit on two rods. Pivot: on the soffit, over its middle."""
    M = Mesh(name + ('_LOD1' if lod else ''), [SP.M_SMALL])
    H, drop = SP.TOPPER_H, SP.TOPPER_DROP
    hung_panel(M, key, W, H, -drop, t_edge=0.03)
    for rx in (-W / 2 + 0.06, W / 2 - 0.06):
        tube(M, SMALL, 'steel', [(rx, 0, 0.0), (rx, 0, -drop + 0.004)], 0.006, 6 if lod == 0 else 3, SP.M_SMALL, s_fit=0.28, t_fit=0.04)
        box(M, SMALL, 'steel', (rx - 0.04, -0.04, -0.006), (rx + 0.04, 0.04, 0.0), SP.M_SMALL, skip=('+z',), wrap=(0.28, 0.28))
        if lod == 0:
            box(M, SMALL, 'steel', (rx - 0.018, -0.019, -drop - 0.03), (rx + 0.018, 0.019, -drop + 0.012), SP.M_SMALL, wrap=(0.28, 0.28))      # the clip over the panel's top
            hexnut(M, SMALL, 'steel', (rx, 0, -0.022), 0.012, 0.016, SP.M_SMALL)
    if lod == 0:
        # a folded frame round the plate
        f = 0.012
        for sy in (-1, 1):
            ya, yb = (sy * 0.015, sy * 0.019)
            for lo, hi in (((-W / 2, min(ya, yb), -drop - H), (W / 2, max(ya, yb), -drop - H + f)), ((-W / 2, min(ya, yb), -drop - f), (W / 2, max(ya, yb), -drop)),
                           ((-W / 2, min(ya, yb), -drop - H + f), (-W / 2 + f, max(ya, yb), -drop - f)), ((W / 2 - f, min(ya, yb), -drop - H + f), (W / 2, max(ya, yb), -drop - f))):
                box(M, SMALL, 'steel', lo, hi, SP.M_SMALL, skip=('+y',) if sy < 0 else ('-y',), wrap=(0.28, 0.02))
    return M


def air_water(lod):
    """A U-channel post with a plate on each side of its top. Pivot: the post's foot."""
    M = Mesh('SM_CalicheLift_SignAirWater' + ('_LOD1' if lod else ''), [SP.M_SMALL])
    W, H, P = SP.AIR_W, SP.AIR_H, SP.AIR_POST
    box(M, SMALL, 'galv', (-0.03, -0.014, 0.0), (0.03, 0.014, P), SP.M_SMALL, skip=('-z',), wrap=(0.28, 0.28))
    if lod == 0:
        for sx in (-1, 1):                                                   # the channel's two flanges
            box(M, SMALL, 'galv', (sx * 0.03 - 0.003, -0.014, 0.0), (sx * 0.03 + 0.003, 0.03, P), SP.M_SMALL, skip=('-z',), wrap=(0.28, 0.28))
        box(M, SMALL, 'steel', (-0.07, -0.07, 0.0), (0.07, 0.07, 0.008), SP.M_SMALL, skip=('-z',), wrap=(0.28, 0.28))
        for (bx, by) in ((-0.05, -0.05), (0.05, 0.05), (-0.05, 0.05), (0.05, -0.05)):
            hexnut(M, SMALL, 'steel', (bx, by, 0.008), 0.011, 0.012, SP.M_SMALL)
    for sy in (-1.0, 1.0):
        y = sy * 0.017 if sy < 0 else 0.033
        pts = [(-W / 2, y, P - H), (W / 2, y, P - H), (W / 2, y, P), (-W / 2, y, P)]
        M.face(pts, [SMALL.uv('airwater', (p[0] + W / 2) if sy < 0 else (W / 2 - p[0]), p[2] - (P - H)) for p in pts], SP.M_SMALL, out=(0, sy, 0))
        M.face(pts, [SMALL.uv('galv', 0.02 + (p[0] + W / 2) * 0.4, 0.02 + (p[2] - (P - H)) * 0.5) for p in pts], SP.M_SMALL, out=(0, -sy, 0))    # the plate's bare back
        if lod == 0:
            for hz in (P - 0.05, P - H + 0.05):
                hexnut(M, SMALL, 'steel', (0.0, y, hz) if sy > 0 else (0.0, y - 0.005, hz), 0.008, 0.005, SP.M_SMALL, axis='y')
    return M


def wall_plate(name, key, W, H, lod, screws):
    """A flat plate on a wall. Pivot: the wall's face behind its middle."""
    M = Mesh(name + ('_LOD1' if lod else ''), [SP.M_SMALL])
    d, c = 0.004, 0.012
    # corners clipped, as a sheared plate has them
    o = [(-W / 2 + c, -H / 2), (W / 2 - c, -H / 2), (W / 2, -H / 2 + c), (W / 2, H / 2 - c), (W / 2 - c, H / 2), (-W / 2 + c, H / 2), (-W / 2, H / 2 - c), (-W / 2, -H / 2 + c)]
    if lod:
        o = [(-W / 2, -H / 2), (W / 2, -H / 2), (W / 2, H / 2), (-W / 2, H / 2)]

    def uv(p):
        return SMALL.uv(key, p[0] + W / 2, p[1] + H / 2)
    M.face([(p[0], -d, p[1]) for p in o], [uv(p) for p in o], SP.M_SMALL, out=(0, -1, 0))
    for i in range(len(o)):
        a, b = o[i], o[(i + 1) % len(o)]
        ka = (a[0] * 0.99, a[1] * 0.99)
        kb = (b[0] * 0.99, b[1] * 0.99)
        M.face([(a[0], -d, a[1]), (b[0], -d, b[1]), (b[0], 0, b[1]), (a[0], 0, a[1])], [uv(ka), uv(kb), uv(kb), uv(ka)], SP.M_SMALL, out=((a[0] + b[0]), 0, (a[1] + b[1])))
    if lod == 0:
        for (sx, sz) in screws:
            hexnut(M, SMALL, 'steel', (-W / 2 + sx, -d - 0.0025, -H / 2 + sz), 0.0055, 0.0025, SP.M_SMALL, axis='y', n=8)
    return M


def tire_frame(lod):
    """The sandwich board. Pivot: the ground under its middle. Board A looks -y, board B +y."""
    M = Mesh('SM_CalicheLift_SignTireFrame' + ('_LOD1' if lod else ''), [SP.M_SMALL])
    W, H, leg, half = SP.AFRAME_W, SP.AFRAME_H, SP.AFRAME_LEG, SP.AFRAME_SPREAD / 2
    L = H + leg
    tilt = math.degrees(math.asin(half / L))
    top = math.sqrt(L * L - half * half)
    for side, turn in (('A', 0.0), ('B', 180.0)):
        # built upright, hanging down from the hinge line at the origin with its face at y -0.004, then leant out and lifted
        M.xf = lambda p, turn=turn: add(rot_z(rot_x(p, -tilt), turn), (0.0, 0.0, top))
        t = 0.018
        pts = [(-W / 2, -t, -H), (W / 2, -t, -H), (W / 2, -t, 0.0), (-W / 2, -t, 0.0)]
        M.face(pts, [SMALL.uv('aframe' + side, p[0] + W / 2, p[2] + H) for p in pts], SP.M_SMALL, out=(0, -1, 0))
        box(M, SMALL, 'wood', (-W / 2, -t, -H), (W / 2, 0.0, 0.0), SP.M_SMALL, skip=('-y',), wrap=(0.58, 0.48))
        for sx in (-1, 1):
            x0, x1 = (sx * W / 2 - 0.045, sx * W / 2) if sx > 0 else (sx * W / 2, sx * W / 2 + 0.045)
            box(M, SMALL, 'wood', (x0, 0.0, -L), (x1, 0.02, 0.0), SP.M_SMALL, wrap=(0.58, 0.48))            # the stile, running down into the leg
            if lod == 0:
                box(M, SMALL, 'steel', (x0 + 0.008, -t - 0.003, -0.07), (x1 - 0.008, -t, 0.012), SP.M_SMALL, skip=('+y',), wrap=(0.28, 0.28))   # the hinge's strap
        if lod == 0:
            for (za, zb) in ((-H, -H + 0.045), (-0.045, 0.0), (-H / 2 - 0.02, -H / 2 + 0.02)):
                box(M, SMALL, 'wood', (-W / 2 + 0.045, 0.0, za), (W / 2 - 0.045, 0.02, zb), SP.M_SMALL, skip=('-x', '+x', '-y'), wrap=(0.58, 0.48))
        M.xf = None
    if lod == 0:
        for sx in (-1, 1):
            hexnut(M, SMALL, 'steel', (sx * (W / 2 - 0.022) - 0.02, 0.0, top), 0.009, 0.04, SP.M_SMALL, axis='x', n=6)     # the hinge pins
            zc = top - 0.62 * top
            ya = half * 0.62 - 0.02
            pts = [(sx * (W / 2 - 0.022), -ya + 2 * ya * i / 6, zc - 0.05 * math.sin(math.pi * i / 6)) for i in range(7)]
            tube(M, SMALL, 'steel', pts, 0.004, 4, SP.M_SMALL, s_fit=0.28, t_fit=0.03)                                     # the stay chain, slack
    return M


# ------------------------------------------------------------------ numeral and letter tiles
def tile(name, cells, ch, W, H, slot):
    M = Mesh(name, [slot])
    u0, v0, u1, v1 = SP.cell_uv(cells, ch)
    d = 0.003
    q = [(-W / 2, -d, -H / 2), (W / 2, -d, -H / 2), (W / 2, -d, H / 2), (-W / 2, -d, H / 2)]
    uv = [(u0, v0), (u1, v0), (u1, v1), (u0, v1)]
    M.face(q, uv, slot, out=(0, -1, 0))
    eu, ev = (u1 - u0) * 0.02, (v1 - v0) * 0.02
    inner = [(u0 + eu, v0 + ev), (u1 - eu, v0 + ev), (u1 - eu, v1 - ev), (u0 + eu, v1 - ev)]
    for i in range(4):
        j = (i + 1) % 4
        a, b = q[i], q[j]
        M.face([a, b, (b[0], 0.0, b[2]), (a[0], 0.0, a[2])], [inner[i], inner[j], inner[j], inner[i]], slot, out=(a[0] + b[0], 0, a[2] + b[2]))
    return M


def glyph_tiles():
    out = {}
    for line in SP.DIGIT_CELLS:
        for ch in line:
            n = 'SM_CalicheLift_SignDigit_' + SP.glyph_name(ch)
            out[n] = tile(n, SP.DIGIT_CELLS, ch, SP.DIGIT_W, SP.DIGIT_H, SP.M_DIGIT)
    for line in SP.LETTER_CELLS:
        for ch in line:
            n = 'SM_CalicheLift_SignLetter_' + SP.glyph_name(ch)
            out[n] = tile(n, SP.LETTER_CELLS, ch, SP.LETTER_W, SP.LETTER_H, SP.M_LETTER)
    return out


def tile_places():
    """Every tile position on the pole sign, in the sign's frame: (kind, face, row, col, (x, y, z), yaw, default character)."""
    out = []
    for side, sy, yaw in (('A', -1.0, 0.0), ('B', 1.0, 180.0)):
        for row, tc in enumerate(SP.PRICE_ROW_T):
            for col, s in enumerate(SP.DIGIT_S):
                x = s - SP.PRICE_W / 2 if side == 'A' else SP.PRICE_W / 2 - s
                out.append(('digit', side, row, col, (round(x, 4), round(sy * (SP.PRICE_D - SP.FACE_IN + SP.TILE_OUT), 4), round(SP.PRICE_Z0 + tc, 4)), yaw, SP.PRICES[row][col]))
        for row, tc in enumerate(SP.READ_ROW_T):
            line = SP.MESSAGE[row].center(SP.READ_COLS)
            for col in range(SP.READ_COLS):
                s = SP.letter_s(col)
                x = s - SP.READ_W / 2 if side == 'A' else SP.READ_W / 2 - s
                out.append(('letter', side, row, col, (round(x, 4), round(sy * (SP.READ_D - SP.FACE_IN + SP.TILE_OUT), 4), round(SP.READ_Z0 + tc, 4)), yaw, line[col]))
    return out


def ucx():
    """Collision boxes per mesh: (name, lo, hi)."""
    r = SP.PIER_R
    return {'SM_CalicheLift_SignPole': [('UCX_SM_CalicheLift_SignPole_01', (-r, -r, SP.PIER_Z0), (r, r, SP.FLANGE_Z1)),
                                        ('UCX_SM_CalicheLift_SignPole_02', (-SP.POLE_R, -SP.POLE_R, SP.FLANGE_Z1), (SP.POLE_R, SP.POLE_R, SP.READ_Z0))],
            'SM_CalicheLift_SignTireFrame': [('UCX_SM_CalicheLift_SignTireFrame_01', (-SP.AFRAME_W / 2, -SP.AFRAME_SPREAD / 2, 0.0), (SP.AFRAME_W / 2, SP.AFRAME_SPREAD / 2, 0.98))],
            'SM_CalicheLift_SignAirWater': [('UCX_SM_CalicheLift_SignAirWater_01', (-0.035, -0.035, 0.0), (0.035, 0.035, SP.AIR_POST))]}


def build(lod):
    out = {}
    if lod == 2:
        m = pole_sign(2)
        return {m.name: m}
    hs = [(0.02, 0.02), (SP.HOURS_W - 0.02, 0.02), (0.02, SP.HOURS_H - 0.02), (SP.HOURS_W - 0.02, SP.HOURS_H - 0.02)]
    rs = [(0.022, 0.022), (SP.REST_W - 0.022, 0.022), (0.022, SP.REST_H - 0.022), (SP.REST_W - 0.022, SP.REST_H - 0.022)]
    for m in (pole_sign(lod), card_bracket(lod), card_shingle(lod), fascia(lod), goose_lamp(lod), bay_wall(lod),
              soffit_sign('SM_CalicheLift_SignTopperSelf', 'topper_self', SP.TOPPER_W, lod), soffit_sign('SM_CalicheLift_SignTopperFull', 'topper_full', SP.TOPPER_W, lod),
              soffit_sign('SM_CalicheLift_SignNoSmoking', 'nosmoke', SP.NOSMOKE_W, lod), air_water(lod),
              wall_plate('SM_CalicheLift_SignHours', 'hours', SP.HOURS_W, SP.HOURS_H, lod, hs), wall_plate('SM_CalicheLift_SignRestrooms', 'restrooms', SP.REST_W, SP.REST_H, lod, rs),
              tire_frame(lod)):
        out[m.name] = m
    return out


if __name__ == '__main__':
    tot = 0
    for lod in (0, 1, 2):
        for name, m in build(lod).items():
            lo, hi = m.bounds()
            print('%-40s %6d tris  %s  %s' % (name, m.tris(), [round(v, 3) for v in lo], [round(v, 3) for v in hi]))
            if lod == 0 and 'SignPole' not in name:
                tot += m.tris()
    print('rest LOD0 total (unique meshes):', tot, ' tiles:', len(glyph_tiles()), 'x', next(iter(glyph_tiles().values())).tris())
    print('tile places:', len(tile_places()))
