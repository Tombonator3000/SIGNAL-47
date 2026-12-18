"""Caliche model lift J: the canopy's geometry as plain lists (no bpy), so it can be counted and checked before Blender.

build(lod) returns {mesh name: Mesh}; a Mesh holds faces as (points, uvs, slot). Units metres, Z up; see canopy_spec.py
for the frames. Every face is given its UV as it is made: a region of the painted atlas and metres inside it.
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import canopy_spec as SP

DECK, COL, FIX = SP.deck_atlas(), SP.column_atlas(), SP.fixture_atlas()


def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def add(a, b):
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def mul(a, k):
    return (a[0] * k, a[1] * k, a[2] * k)


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def unit(a):
    n = math.sqrt(dot(a, a)) or 1.0
    return (a[0] / n, a[1] / n, a[2] / n)


def newell(pts):
    n = [0.0, 0.0, 0.0]
    for i in range(len(pts)):
        a, b = pts[i], pts[(i + 1) % len(pts)]
        n[0] += (a[1] - b[1]) * (a[2] + b[2])
        n[1] += (a[2] - b[2]) * (a[0] + b[0])
        n[2] += (a[0] - b[0]) * (a[1] + b[1])
    return tuple(n)


def centroid(pts):
    return tuple(sum(p[k] for p in pts) / len(pts) for k in range(3))


class Mesh:
    def __init__(self, name, slots):
        self.name, self.slots, self.faces = name, list(slots), []

    def face(self, pts, uvs, slot, out=None, away=None):
        """A polygon wound so that it faces `out` (a direction) or away from the point `away`."""
        pts, uvs = [tuple(p) for p in pts], [tuple(u) for u in uvs]
        n = newell(pts)
        if dot(n, n) < 1e-18:
            return
        want = out if out is not None else sub(centroid(pts), away)
        if dot(n, want) < 0:
            pts, uvs = pts[::-1], uvs[::-1]
        self.faces.append((pts, uvs, self.slots.index(slot)))

    def tris(self):
        return sum(len(f[0]) - 2 for f in self.faces)

    def bounds(self):
        ps = [p for f in self.faces for p in f[0]]
        return [min(p[k] for p in ps) for k in range(3)], [max(p[k] for p in ps) for k in range(3)]


def tube(M, A, key, centres, r, n, slot, s0=0.0, t_scale=1.0, ref=(1.0, 0.0, 0.0), cap_end=None, s_len=None):
    """A round tube along centres; s runs along it from s0, t round it. Returns the last ring."""
    rings, s_at = [], [s0]
    for i, c in enumerate(centres):
        a, b = centres[max(0, i - 1)], centres[min(len(centres) - 1, i + 1)]
        tan = unit(sub(b, a))
        u = unit(cross(tan, ref)) if abs(dot(tan, ref)) < 0.99 else unit(cross(tan, (0.0, 1.0, 0.0)))
        v = cross(tan, u)
        rr = r[i] if isinstance(r, (list, tuple)) else r
        rings.append([add(c, add(mul(u, rr * math.cos(2 * math.pi * k / n)), mul(v, rr * math.sin(2 * math.pi * k / n)))) for k in range(n)])
        if i:
            d = sub(c, centres[i - 1])
            s_at.append(s_at[-1] + math.sqrt(dot(d, d)))
    if s_len:                                    # fit the whole length into s_len (a tile)
        k = s_len / (s_at[-1] - s0)
        s_at = [s0 + (s - s0) * k for s in s_at]
    rr0 = r[0] if isinstance(r, (list, tuple)) else r
    circ = 2 * math.pi * rr0 * t_scale
    for i in range(len(centres) - 1):
        for k in range(n):
            k2 = (k + 1) % n
            pts = [rings[i][k], rings[i + 1][k], rings[i + 1][k2], rings[i][k2]]
            t0, t1 = circ * k / n, circ * (k + 1) / n
            uvs = [A.uv(key, s_at[i], t0), A.uv(key, s_at[i + 1], t0), A.uv(key, s_at[i + 1], t1), A.uv(key, s_at[i], t1)]
            M.face(pts, uvs, slot, away=mul(add(centres[i], centres[i + 1]), 0.5))
    if cap_end is not None:
        M.face(rings[-1], [A.uv(*cap_end)] * n, slot, out=unit(sub(centres[-1], centres[-2])))
    return rings[-1]


def box(M, A, key, lo, hi, slot, skip=(), s0=0.0, t0=0.0):
    """An axis box mapped flat per face into a region from (s0, t0); skip: faces left out ('+z', '-x' ...)."""
    x0, y0, z0 = lo
    x1, y1, z1 = hi
    faces = {
        '+x': ([(x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (x1, y0, z1)], (1, 0, 0), lambda p: (p[1] - y0, p[2] - z0)),
        '-x': ([(x0, y0, z0), (x0, y1, z0), (x0, y1, z1), (x0, y0, z1)], (-1, 0, 0), lambda p: (y1 - p[1], p[2] - z0)),
        '+y': ([(x0, y1, z0), (x1, y1, z0), (x1, y1, z1), (x0, y1, z1)], (0, 1, 0), lambda p: (x1 - p[0], p[2] - z0)),
        '-y': ([(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)], (0, -1, 0), lambda p: (p[0] - x0, p[2] - z0)),
        '+z': ([(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)], (0, 0, 1), lambda p: (p[0] - x0, p[1] - y0)),
        '-z': ([(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0)], (0, 0, -1), lambda p: (p[0] - x0, y1 - p[1])),
    }
    for name, (pts, out, f) in faces.items():
        if name in skip:
            continue
        M.face(pts, [A.uv(key, s0 + f(p)[0], t0 + f(p)[1]) for p in pts], slot, out=out)


# ------------------------------------------------------------------ the deck
def pan_section(lod):
    P = SP.PAN_W
    pts = [(0.0, SP.JOINT_D), (SP.JOINT_W / 2, 0.0)]
    for c in SP.RIB_AT:
        a, b = SP.RIB_W / 2, SP.RIB_FLAT / 2
        if lod:                                       # LOD1: each rib a plain V
            pts += [(c - a, 0.0), (c, SP.RIB_D), (c + a, 0.0)]
            continue
        pts += [(c - a, 0.0), (c - (a + b) / 2 - 0.0005, SP.RIB_D * 0.62), (c - b, SP.RIB_D), (c + b, SP.RIB_D), (c + (a + b) / 2 + 0.0005, SP.RIB_D * 0.62), (c + a, 0.0)]
    return pts + [(P - SP.JOINT_W / 2, 0.0), (P, SP.JOINT_D)]


def soffit(M, lod):
    plan = SP.pan_plan()
    for j in range(1, len(plan)):                     # two neighbours never show the same pan the same way round
        if plan[j] == plan[j - 1]:
            plan[j] = (plan[j][0], not plan[j][1])
    sec = pan_section(lod)
    x0, x1 = -SP.SOF_HX, SP.SOF_HX
    for j, (v, flip) in enumerate(plan):
        y0 = -SP.SOF_HY + j * SP.PAN_W
        key = 'soffit_' + v
        sa, sb = (SP.PAN_L, 0.0) if flip else (0.0, SP.PAN_L)
        for (t0, z0), (t1, z1) in zip(sec, sec[1:]):
            pts = [(x0, y0 + t0, z0), (x1, y0 + t0, z0), (x1, y0 + t1, z1), (x0, y0 + t1, z1)]
            uvs = [DECK.uv(key, sa, t0), DECK.uv(key, sb, t0), DECK.uv(key, sb, t1), DECK.uv(key, sa, t1)]
            M.face(pts, uvs, SP.M_DECK, out=(0, 0, -1))
    return plan


SIDE_FRAMES = {     # corner the side starts from, its running direction (to the right, seen from outside), its outward normal
    'E': ((SP.HX, -SP.HY), (0, 1), (1, 0)),
    'N': ((SP.HX, SP.HY), (-1, 0), (0, 1)),
    'W': ((-SP.HX, SP.HY), (0, -1), (-1, 0)),
    'S': ((-SP.HX, -SP.HY), (1, 0), (0, -1)),
}


def side_point(side, a, d, z, L):
    """A point a metres along a side, d outside its plane, at height z; the ends are mitred into the corners."""
    (cx, cy), (rx, ry), (nx, ny) = SIDE_FRAMES[side]
    am = a - d if a <= 1e-9 else (a + d if a >= L - 1e-9 else a)
    return (cx + rx * am + nx * d, cy + ry * am + ny * d, z), am


def fascia(M, lod):
    Zb, Zt, Zc = SP.Z_FB, SP.Z_FT, SP.Z_COP
    info = {'spans': 0, 'battens': 0, 'signs': []}
    for side, (L, spans, sign_c) in SP.SIDES.items():
        cuts = []
        for (a0, a1, strip, s0) in spans:
            edges = [a0, a1]
            if sign_c is not None:
                edges += [e for e in (sign_c - SP.SIGN_W / 2, sign_c + SP.SIGN_W / 2) if a0 < e < a1]
            edges.sort()
            for e0, e1 in zip(edges, edges[1:]):
                signed = sign_c is not None and sign_c - SP.SIGN_W / 2 - 1e-6 <= e0 and e1 <= sign_c + SP.SIGN_W / 2 + 1e-6
                cuts.append((e0, e1, strip, s0 + (e0 - a0), signed))
        for (e0, e1, strip, s0, signed) in cuts:
            info['spans'] += 1

            def quad(key, prof_a, prof_b, slot=SP.M_DECK):
                """Between two profile points (d, z, t), from e0 to e1."""
                (d0, z0, t0), (d1, z1, t1) = prof_a, prof_b
                pts, uvs = [], []
                for (a, d, z, t) in ((e0, d0, z0, t0), (e1, d0, z0, t0), (e1, d1, z1, t1), (e0, d1, z1, t1)):
                    p, am = side_point(side, a, d, z, L)
                    pts.append(p)
                    uvs.append(DECK.uv(key, s0 + (am - e0) + 0.02, t))
                (cx, cy), (rx, ry), (nx, ny) = SIDE_FRAMES[side]
                tang = sub((nx * d1, ny * d1, z1), (nx * d0, ny * d0, z0))
                M.face(pts, uvs, slot, out=cross(tang, (rx, ry, 0)))
            # The profile is walked from the parapet's inside, over the cap, down the face, under and up the lip:
            # with the side running to the right, (step along the profile) x (running) points outwards.
            T = lambda z: z - Zb
            cap = [(-0.115, Zc - 0.025, 0.19), (-0.115, Zc, 0.165), (SP.COPING_OUT, Zc, 0.035), (SP.COPING_OUT, Zt, 0.0)]
            for p, q in zip(cap, cap[1:]):
                quad('coping', p, q)
            quad('coping', (SP.COPING_OUT, Zt, 0.0), (0.0, Zt, 0.014))
            if signed:
                z1s = SP.SIGN_Z0 + SP.SIGN_H
                face = [[(0.0, Zt, T(Zt)), (0.0, z1s, T(z1s))], [(0.0, SP.SIGN_Z0, T(SP.SIGN_Z0)), (0.0, Zb + 0.010, 0.010)]]
            else:
                bo, bv = SP.BAND_OUT, SP.BAND_BEVEL
                face = [[(0.0, Zt, T(Zt)), (0.0, SP.BAND_Z1 + bv, T(SP.BAND_Z1 + bv)), (bo, SP.BAND_Z1, T(SP.BAND_Z1)), (bo, SP.BAND_Z0, T(SP.BAND_Z0)),
                         (0.0, SP.BAND_Z0 - bv, T(SP.BAND_Z0 - bv)), (0.0, Zb + 0.010, 0.010)]]
            for run in face:
                for p, q in zip(run, run[1:]):
                    quad('fascia_' + strip, p, q)
            quad('fascia_' + strip, (0.0, Zb + 0.010, 0.010), (-0.004, Zb, 0.0))                    # the hem
            quad('bottom', (-0.004, Zb, 0.012), (-SP.FT_W, Zb, 0.012 + SP.FT_W - 0.004))            # under the fascia
            quad('lip', (-SP.FT_W, Zb, 0.0), (-SP.FT_W, 0.0, -Zb))                                  # up to the soffit
            quad('lip', (-SP.FT_W, SP.Z_ROOF, 0.06), (-SP.FT_W, Zc - 0.025, 0.16))                  # the parapet's inside
            # the seams' cover strips
            if not lod and not signed:
                k = 0
                while True:
                    seam = SP.SEAM_FIRST + SP.SEAM_PITCH * k
                    k += 1
                    if seam > s0 + (e1 - e0):
                        break
                    a = e0 + (seam - s0)
                    if seam < s0 or a < e0 + 0.08 or a > e1 - 0.08 or a < 0.15 or a > L - 0.15:
                        continue
                    info['battens'] += 1
                    h, o = SP.BATTEN_W / 2, SP.BATTEN_OUT
                    (cx, cy), (rx, ry), (nx, ny) = SIDE_FRAMES[side]
                    P3 = lambda aa, d, z: (cx + rx * aa + nx * d, cy + ry * aa + ny * d, z)
                    U = lambda aa, z: DECK.uv('fascia_' + strip, seam + (aa - a) + 0.02, T(z))
                    zb, zt = Zb + 0.012, Zt
                    M.face([P3(a - h, o, zb), P3(a + h, o, zb), P3(a + h, o, zt), P3(a - h, o, zt)],
                           [U(a - h, zb), U(a + h, zb), U(a + h, zt), U(a - h, zt)], SP.M_DECK, out=(nx, ny, 0))
                    for sg in (-1, 1):
                        M.face([P3(a + sg * h, 0, zb), P3(a + sg * h, o, zb), P3(a + sg * h, o, zt), P3(a + sg * h, 0, zt)],
                               [U(a + sg * h, zb), U(a + sg * (h - 0.004), zb), U(a + sg * (h - 0.004), zt), U(a + sg * h, zt)], SP.M_DECK, out=(rx * sg, ry * sg, 0))
                    M.face([P3(a - h, 0, zb), P3(a + h, 0, zb), P3(a + h, o, zb), P3(a - h, o, zb)],
                           [U(a - h, zb), U(a + h, zb), U(a + h, zb + 0.004), U(a - h, zb + 0.004)], SP.M_DECK, out=(0, 0, -1))
        if sign_c is not None:
            sign_box(M, side, sign_c, lod)
            info['signs'].append(side)
    return info


def sign_box(M, side, c, lod):
    (cx, cy), (rx, ry), (nx, ny) = SIDE_FRAMES[side]
    a0, z0, W, H, fr = c - SP.SIGN_W / 2, SP.SIGN_Z0, SP.SIGN_W, SP.SIGN_H, SP.SIGN_FRAME
    P3 = lambda s, t, d: (cx + rx * (a0 + s) + nx * d, cy + ry * (a0 + s) + ny * d, z0 + t)
    U = lambda s, t: DECK.uv('sign', s, t)
    n = (nx, ny, 0)
    o, fo = SP.SIGN_OUT, SP.SIGN_FACE_OUT
    outer = [(0, 0), (W, 0), (W, H), (0, H)]
    inner = [(fr, fr), (W - fr, fr), (W - fr, H - fr), (fr, H - fr)]
    M.face([P3(s, t, fo) for s, t in inner], [U(s, t) for s, t in inner], SP.M_SIGN, out=n)
    for i in range(4):
        j = (i + 1) % 4
        (s0, t0), (s1, t1), (u0, v0), (u1, v1) = outer[i], outer[j], inner[i], inner[j]
        M.face([P3(s0, t0, o), P3(s1, t1, o), P3(u1, v1, o), P3(u0, v0, o)], [U(s0, t0), U(s1, t1), U(u1, v1), U(u0, v0)], SP.M_DECK, out=n)
        mid = P3(W / 2, H / 2, o / 2)
        # the box's own sides, from the fascia's sheet out to the frame's front
        e = 0.006
        ins = lambda s, t: (s + (e if s == 0 else -e), t + (e if t == 0 else -e))
        M.face([P3(s0, t0, 0), P3(s1, t1, 0), P3(s1, t1, o), P3(s0, t0, o)], [U(s0, t0), U(s1, t1), U(*ins(s1, t1)), U(*ins(s0, t0))], SP.M_DECK, away=mid)
        if not lod:                                  # the frame's return in to the face
            M.face([P3(u0, v0, o), P3(u1, v1, o), P3(u1, v1, fo), P3(u0, v0, fo)],
                   [U(u0, v0), U(u1, v1), U(u1 + (0.004 if u1 < W / 2 else -0.004), v1), U(u0 + (0.004 if u0 < W / 2 else -0.004), v0)], SP.M_DECK,
                   out=sub(P3(W / 2, H / 2, o), mul(add(P3(u0, v0, o), P3(u1, v1, o)), 0.5)))


def roof(M):
    X, Y, k = SP.SOF_HX, SP.SOF_HY, SP.ROOF_SCALE
    U = lambda x, y: DECK.uv('roof', (y + Y) * k, (x + X) * k)
    prof = [(-X, SP.Z_ROOF), (-SP.VALLEY_HALF, SP.ROOF_IN_Z), (-SP.VALLEY_HALF, SP.VALLEY_Z), (SP.VALLEY_HALF, SP.VALLEY_Z), (SP.VALLEY_HALF, SP.ROOF_IN_Z), (X, SP.Z_ROOF)]
    for (xa, za), (xb, zb) in zip(prof, prof[1:]):
        xb_uv = xb + (0.02 if xa == xb else 0.0)
        M.face([(xa, -Y, za), (xb, -Y, zb), (xb, Y, zb), (xa, Y, za)], [U(xa, -Y), U(xb_uv, -Y), U(xb_uv, Y), U(xa, Y)], SP.M_DECK,
               out=(0, 0, 1) if xa != xb else ((1, 0, 0) if xa < 0 else (-1, 0, 0)))


def conduits(M, lod):
    n = 5 if lod else 8
    tile = DECK.regions['conduit']['w']
    count = {'straps': 0, 'boxes': 0}
    for rx in SP.ROWS:
        xc = rx - SP.IX + SP.CONDUIT_DX
        zc = -SP.CONDUIT_DROP
        y = -SP.HY + 0.3
        end = SP.HY - 0.3
        while y < end - 1e-6:
            y2 = min(end, y + tile)
            tube(M, DECK, 'conduit', [(xc, y, zc), (xc, y2, zc)], SP.CONDUIT_R, n, SP.M_DECK, ref=(1, 0, 0))
            if not lod and y2 < end - 1e-6:           # a coupling where two lengths meet
                tube(M, DECK, 'conduit', [(xc, y2 - 0.03, zc), (xc, y2 + 0.03, zc)], SP.CONDUIT_R + 0.004, n, SP.M_DECK, ref=(1, 0, 0), s0=0.0, s_len=0.035, t_scale=SP.CONDUIT_R / (SP.CONDUIT_R + 0.004))
            y = y2
        if not lod:
            ys = -SP.HY + 0.75
            while ys < SP.HY - 0.5:                   # one-hole straps to the pans
                if all(abs(ys - (-(fz - SP.DECK_PIVOT_TOWN[2]))) > 0.12 for fz in SP.FZS):
                    r2, w = SP.CONDUIT_R + 0.002, 0.011
                    arc = [(xc + r2 * math.cos(math.radians(a)), zc + r2 * math.sin(math.radians(a))) for a in (0, -45, -90, -135, -180)]
                    arc = [(xc + r2, 0.0)] + arc + [(xc - r2, 0.0), (xc - r2 - 0.022, 0.0)]
                    arc[-1] = (xc - r2 - 0.022, -0.0015)
                    arc[-2] = (xc - r2, -0.0015)
                    s = 0.0
                    for (xa, za), (xb, zb) in zip(arc, arc[1:]):
                        ln = math.hypot(xb - xa, zb - za)
                        M.face([(xa, ys - w, za), (xb, ys - w, zb), (xb, ys + w, zb), (xa, ys + w, za)],
                               [DECK.uv('galv', 0.02 + s, 0.02), DECK.uv('galv', 0.02 + s + ln, 0.02), DECK.uv('galv', 0.02 + s + ln, 0.02 + 2 * w), DECK.uv('galv', 0.02 + s, 0.02 + 2 * w)],
                               SP.M_DECK, away=(xc, ys, zc + 0.004))
                        s += ln
                    count['straps'] += 1
                ys += 1.3
        for fz in SP.FZS:                             # a junction box beside every fixture, the conduit through it
            yb = -(fz - SP.DECK_PIVOT_TOWN[2])
            lo, hi = (xc - 0.05, yb - 0.05, -0.046), (xc + 0.05, yb + 0.05, 0.0)
            box(M, DECK, 'galv', lo, hi, SP.M_DECK, skip=('+z', '-z'), s0=0.15, t0=0.1)
            box(M, DECK, 'jbox', (lo[0], lo[1], lo[2]), (hi[0], hi[1], lo[2]), SP.M_DECK, skip=('+x', '-x', '+y', '-y', '+z'), s0=0.01, t0=0.01)
            count['boxes'] += 1
    return count


def collars(M):
    a, b, z = SP.POST_HALF - 0.004, SP.COLLAR_HALF, -SP.COLLAR_T
    U = lambda x, y: DECK.uv('collar', x + 0.26, y + 0.26)
    for py in SP.POST_Y:
        inner = [(-a, -a), (a, -a), (a, a), (-a, a)]
        outer = [(-b, -b), (b, -b), (b, b), (-b, b)]
        for i in range(4):
            j = (i + 1) % 4
            M.face([(outer[i][0], py + outer[i][1], z), (outer[j][0], py + outer[j][1], z), (inner[j][0], py + inner[j][1], z), (inner[i][0], py + inner[i][1], z)],
                   [U(*outer[i]), U(*outer[j]), U(*inner[j]), U(*inner[i])], SP.M_DECK, out=(0, 0, -1))
            M.face([(outer[i][0], py + outer[i][1], 0.0), (outer[j][0], py + outer[j][1], 0.0), (outer[j][0], py + outer[j][1], z), (outer[i][0], py + outer[i][1], z)],
                   [U(*outer[i]), U(*outer[j]), U(outer[j][0] * 0.98, outer[j][1] * 0.98), U(outer[i][0] * 0.98, outer[i][1] * 0.98)], SP.M_DECK, away=(0, py, z))


def downpipe(M, lod):
    """From the valley gutter's outlet down the south post's shop-side face (-Y), kicking out over the island."""
    n = 7 if lod else 12
    x, y, r = SP.PIPE_X, SP.PIPE_Y, SP.PIPE_R
    face = SP.POST_Y[1] - SP.POST_HALF                 # the post's -Y face
    # the outlet box under the soffit, against the post
    box(M, DECK, 'galv', (x - 0.07, y - 0.065, -0.10), (x + 0.07, face, 0.0), SP.M_DECK, skip=('+z',), s0=0.02, t0=0.14)
    ze = SP.PIPE_Z_END
    cs = [(x, y, -0.10), (x, y, -1.46), (x, y, -2.82), (x, y, ze + 0.13), (x, y - 0.012, ze + 0.075), (x, y - 0.045, ze + 0.03), (x, y - 0.085, ze)]
    P = 2 * math.pi * r
    tube(M, DECK, 'pipe', cs, r, n, SP.M_DECK, s0=0.0, ref=(1, 0, 0), cap_end=('pipe', 3.86, P * 0.55))
    if not lod:
        for zb in SP.PIPE_BRACKETS:                  # straps to the post
            tube(M, DECK, 'galv', [(x, y, zb + 0.015), (x, y, zb - 0.015)], r + 0.004, n, SP.M_DECK, s0=0.03, ref=(1, 0, 0), s_len=0.03, t_scale=0.4)
            box(M, DECK, 'galv', (x - 0.02, y + r * 0.6, zb - 0.015), (x + 0.02, face, zb + 0.015), SP.M_DECK, skip=('+y', '-y'), s0=0.3, t0=0.05)


def nests(M):
    """Two swallows' nests where the end pans meet the fascia's lip (the N0 pans carry their stains)."""
    for (sx, yc) in ((-1, SP.pan_centre(0)), (1, SP.pan_centre(SP.N_PAN - 1))):
        wall = sx * SP.SOF_HX
        rx_, ry_, rz_ = 0.075, 0.095, 0.085
        rows = []
        for i in range(4):                             # from the soffit down
            ph = math.radians(8 + i * 27)
            row = []
            for k in range(7):                         # from one side round the front to the other
                th = math.radians(k * 30)
                bump = 1.0 + 0.09 * math.sin(k * 2.3 + i * 1.7)
                row.append((wall - sx * rx_ * math.sin(th) * math.cos(ph) * bump, yc - ry_ * math.cos(th) * math.cos(ph) * bump, -rz_ * math.sin(ph) * bump - 0.004 * (i == 0)))
            rows.append(row)
        rows[0] = [(p[0], p[1], 0.0) for p in rows[0]]
        U = lambda p: DECK.uv('mud', 0.15 + (p[1] - yc) * 1.2, 0.02 + min(0.27, -p[2] * 2.6 + abs(p[0] - wall) * 0.6))
        cen = (wall, yc, -0.02)
        for i in range(3):
            for k in range(6):
                q = [rows[i][k], rows[i][k + 1], rows[i + 1][k + 1], rows[i + 1][k]]
                M.face(q, [U(p) for p in q], SP.M_DECK, away=cen)
        M.face(rows[3], [U(p) for p in rows[3]], SP.M_DECK, out=(0, 0, -1))      # the cup's rim, seen from below


def deck(lod):
    M = Mesh('SM_CalicheLift_CanopyDeck' + ('_LOD1' if lod else ''), [SP.M_DECK, SP.M_SIGN])
    M.info = {'pans': soffit(M, lod)}
    M.info.update(fascia(M, lod))
    roof(M)
    M.info.update(conduits(M, lod))
    collars(M)
    downpipe(M, lod)
    if not lod:
        nests(M)
    return M


# ------------------------------------------------------------------ the column
def col_ring(half, rad, nseg):
    """A rounded square, counter-clockwise from the +X face's start; [(x, y, s)] with s the way round at the tube's own size."""
    out, s = [], 0.0
    fw = 2 * SP.POST_HALF - 2 * SP.COL_R
    arc = math.pi * SP.COL_R / 2
    for i in range(4):
        th = math.radians(90 * i)
        nx, ny, tx, ty = math.cos(th), math.sin(th), -math.sin(th), math.cos(th)
        h = half - rad
        out.append((nx * half - tx * h, ny * half - ty * h, s))
        s += fw
        for k in range(nseg):
            a = th + math.radians(90.0 * k / nseg)
            cxx, cyy = nx * h + tx * h, ny * h + ty * h
            out.append((cxx + rad * math.cos(a), cyy + rad * math.sin(a), s + arc * k / nseg))
        s += arc
    return out


def column(lod):
    M = Mesh('SM_CalicheLift_CanopyColumn' + ('_LOD1' if lod else ''), [SP.M_COL])
    nseg = 1 if lod else 3
    ring = col_ring(SP.POST_HALF, SP.COL_R, nseg)
    n = len(ring)
    P = SP.COL_PERIM
    for key, za, zb, base in (('shaft_low', SP.PLATE_TOP, SP.COL_SPLIT, SP.PLATE_TOP), ('shaft_high', SP.COL_SPLIT, SP.COL_H, SP.COL_SPLIT)):
        for i in range(n):
            (xa, ya, sa), (xb, yb, sb) = ring[i], ring[(i + 1) % n]
            if i == n - 1:
                sb = P
            M.face([(xa, ya, za), (xb, yb, za), (xb, yb, zb), (xa, ya, zb)],
                   [COL.uv(key, sa, za - base), COL.uv(key, sb, za - base), COL.uv(key, sb, zb - base), COL.uv(key, sa, zb - base)], SP.M_COL, away=(0, 0, (za + zb) / 2))
    if not lod:                                        # the weld's fillet round the foot
        wide = col_ring(SP.POST_HALF + 0.012, SP.COL_R + 0.012, nseg)
        E = lambda s: (s * 1.2 / P) % 0.6
        for i in range(n):
            (xa, ya, sa), (xb, yb, sb) = ring[i], ring[(i + 1) % n]
            (wa, va, _), (wb, vb, _) = wide[i], wide[(i + 1) % n]
            if i == n - 1:
                sb = P
            ea, eb = E(sa), E(sb)
            if eb < ea:
                eb += 0.6
            eb = min(eb, 0.6)
            M.face([(wa, va, SP.PLATE_TOP), (wb, vb, SP.PLATE_TOP), (xb, yb, SP.PLATE_TOP + 0.013), (xa, ya, SP.PLATE_TOP + 0.013)],
                   [COL.uv('edge', ea, 0.027), COL.uv('edge', eb, 0.027), COL.uv('edge', eb, 0.048), COL.uv('edge', ea, 0.048)], SP.M_COL, away=(0, 0, SP.PLATE_TOP - 0.05))
    # the base plate on its grout
    b, a, g = SP.PLATE_HALF, SP.POST_HALF - 0.012, SP.GROUT_HALF
    sq = lambda h: [(-h, -h), (h, -h), (h, h), (-h, h)]
    UP = lambda x, y: COL.uv('plate', x + 0.26, y + 0.26)
    for i in range(4):
        j = (i + 1) % 4
        o0, o1, i0, i1, g0, g1 = sq(b)[i], sq(b)[j], sq(a)[i], sq(a)[j], sq(g)[i], sq(g)[j]
        M.face([(o0[0], o0[1], SP.PLATE_TOP), (o1[0], o1[1], SP.PLATE_TOP), (i1[0], i1[1], SP.PLATE_TOP), (i0[0], i0[1], SP.PLATE_TOP)],
               [UP(*o0), UP(*o1), UP(*i1), UP(*i0)], SP.M_COL, out=(0, 0, 1))
        M.face([(o0[0], o0[1], SP.GROUT_TOP), (o1[0], o1[1], SP.GROUT_TOP), (o1[0], o1[1], SP.PLATE_TOP), (o0[0], o0[1], SP.PLATE_TOP)],
               [COL.uv('edge', 0.04, 0.0), COL.uv('edge', 0.56, 0.0), COL.uv('edge', 0.56, 0.025), COL.uv('edge', 0.04, 0.025)], SP.M_COL, away=(0, 0, 0.05))
        sl = math.hypot(g - b, SP.GROUT_TOP)
        M.face([(g0[0], g0[1], 0.0), (g1[0], g1[1], 0.0), (o1[0], o1[1], SP.GROUT_TOP), (o0[0], o0[1], SP.GROUT_TOP)],
               [COL.uv('grout', 0.0, 0.05), COL.uv('grout', 0.6, 0.05), COL.uv('grout', 0.56, 0.05 + sl), COL.uv('grout', 0.04, 0.05 + sl)], SP.M_COL, away=(0, 0, -0.2))
    # four anchor bolts: washer, nut, the stud's end
    zt = SP.PLATE_TOP
    for bx in (-0.215, 0.215):
        for by in (-0.215, 0.215):
            turn = 0.3 * bx + 0.7 * by
            for (r, z0, z1, m) in ((0.024, zt, zt + 0.004, 8), (0.0175, zt + 0.004, zt + 0.020, 6), (0.0095, zt + 0.020, zt + 0.034, 6)) if not lod else ((0.019, zt, zt + 0.024, 4),):
                pts = [(bx + r * math.cos(turn + 2 * math.pi * k / m), by + r * math.sin(turn + 2 * math.pi * k / m)) for k in range(m)]
                for k in range(m):
                    k2 = (k + 1) % m
                    M.face([(pts[k][0], pts[k][1], z0), (pts[k2][0], pts[k2][1], z0), (pts[k2][0], pts[k2][1], z1), (pts[k][0], pts[k][1], z1)],
                           [COL.uv('bolt', 0.01 + 0.1 * k / m, 0.01 + z0 - zt), COL.uv('bolt', 0.01 + 0.1 * (k + 1) / m, 0.01 + z0 - zt),
                            COL.uv('bolt', 0.01 + 0.1 * (k + 1) / m, 0.01 + z1 - zt), COL.uv('bolt', 0.01 + 0.1 * k / m, 0.01 + z1 - zt)], SP.M_COL, away=(bx, by, (z0 + z1) / 2))
                M.face([(p[0], p[1], z1) for p in pts], [COL.uv('bolt', 0.06 + (p[0] - bx), 0.08 + (p[1] - by) * 0.8) for p in pts], SP.M_COL, out=(0, 0, 1))
    # an enamel plate on each lane face
    w, h, zc, th = SP.SIGNPLATE_W, SP.SIGNPLATE_H, SP.SIGNPLATE_Z, 0.0025
    for sg in (1, -1):
        x0 = sg * SP.POST_HALF
        P3 = lambda s, t, d: (x0 + sg * d, sg * (s - w / 2), zc - h / 2 + t)       # s runs to the viewer's right
        U = lambda s, t: COL.uv('signplate', s, t)
        M.face([P3(0, 0, th), P3(w, 0, th), P3(w, h, th), P3(0, h, th)], [U(0, 0), U(w, 0), U(w, h), U(0, h)], SP.M_COL, out=(sg, 0, 0))
        if not lod:
            mid = P3(w / 2, h / 2, 0)
            for (a0, a1) in (((0, 0), (w, 0)), ((w, 0), (w, h)), ((w, h), (0, h)), ((0, h), (0, 0))):
                e = lambda p: (min(max(p[0], 0.003), w - 0.003), min(max(p[1], 0.003), h - 0.003))
                M.face([P3(a0[0], a0[1], 0), P3(a1[0], a1[1], 0), P3(a1[0], a1[1], th), P3(a0[0], a0[1], th)],
                       [U(*a0), U(*a1), U(*e(a1)), U(*e(a0))], SP.M_COL, away=mid)
    return M


def column_ucx():
    return [('UCX_SM_CalicheLift_CanopyColumn_01', (-SP.POST_HALF, -SP.POST_HALF, SP.PLATE_TOP), (SP.POST_HALF, SP.POST_HALF, SP.COL_H)),
            ('UCX_SM_CalicheLift_CanopyColumn_02', (-SP.GROUT_HALF, -SP.GROUT_HALF, 0.0), (SP.GROUT_HALF, SP.GROUT_HALF, SP.PLATE_TOP))]


# ------------------------------------------------------------------ the fixture
LENS_X = [-SP.LENS_HW, -0.125, -(SP.HOT_AT + SP.HOT_HALF), -SP.HOT_AT, -(SP.HOT_AT - SP.HOT_HALF), 0.0,
          SP.HOT_AT - SP.HOT_HALF, SP.HOT_AT, SP.HOT_AT + SP.HOT_HALF, 0.125, SP.LENS_HW]


def lens_z(x):
    u = min(1.0, abs(x) / SP.LENS_HW)
    return SP.FRAME_Z1 + (SP.LENS_Z - SP.FRAME_Z1) * (1 - u ** 2.4) ** 0.75


def fixture(lod):
    M = Mesh('SM_CalicheLift_CanopyFixture' + ('_LOD1' if lod else ''), [SP.M_FIX])
    hw, hl = SP.FIX_HALF_W, SP.FIX_HALF_L
    rim = SP.FIX_RIM
    zf0, zf1 = SP.FRAME_Z0, SP.FRAME_Z1
    # the section from the soffit down and in to the lens: (inset from the housing's face, z)
    sec = [(0.0, 0.0), (0.0, zf0 + rim * 0.6), (rim * 0.3, zf0 + rim * 0.12), (rim * 0.5, zf0), (rim * 0.5, zf1), (hw - SP.LENS_HW, zf1)]
    end_in = hl - SP.LENS_HL

    def corner(sx, sy, k):
        d, z = sec[k]
        dy = d if k < len(sec) - 1 else end_in
        return (sx * (hw - d), sy * (hl - dy), z)
    last = len(sec) - 1
    for k in range(last):
        d0, z0 = sec[k]
        d1, z1 = sec[k + 1]
        frame = k >= last - 2                 # the door frame's edge and underside
        # the two long sides (s along y)
        for which, sx in ((0, 1), (1, -1)):
            pts = [corner(sx, -1, k), corner(sx, 1, k), corner(sx, 1, k + 1), corner(sx, -1, k + 1)]
            if frame:
                key = 'frame_a' if which == 0 else 'frame_b'
                t = lambda kk: (0.031 if kk == last - 2 else (0.021 if kk == last - 1 else 0.0))
                uvs = [FIX.uv(key, p[1] + hl, t(kk)) for p, kk in zip(pts, (k, k, k + 1, k + 1))]
            else:
                key = 'side_a' if which == 0 else 'side_b'
                uvs = [FIX.uv(key, p[1] + hl, p[2] + 0.10) for p in pts]
            M.face(pts, uvs, SP.M_FIX, away=(0, 0, -0.04))
        # the two ends (s along x)
        for which, sy in ((0, 1), (1, -1)):
            pts = [corner(-1, sy, k), corner(1, sy, k), corner(1, sy, k + 1), corner(-1, sy, k + 1)]
            if frame:
                t = lambda kk: (0.031 if kk == last - 2 else (0.021 if kk == last - 1 else 0.0))
                uvs = [FIX.uv('frame_end', p[0] + hw, t(kk)) for p, kk in zip(pts, (k, k, k + 1, k + 1))]
            else:
                uvs = [FIX.uv('end_a' if which == 0 else 'end_b', p[0] + hw, p[2] + 0.155) for p in pts]
            M.face(pts, uvs, SP.M_FIX, away=(0, 0, -0.04))
    if lod:
        return M
    # a pressed panel in each end cap
    for sy in (-1, 1):
        y0, y1 = sy * hl, sy * (hl + 0.0018)
        key = 'end_a' if sy == 1 else 'end_b'
        U = lambda x, z, k=key: FIX.uv(k, x + hw, z + 0.155)
        o = [(-0.12, -0.08), (0.12, -0.08), (0.12, -0.02), (-0.12, -0.02)]
        i_ = [(-0.114, -0.074), (0.114, -0.074), (0.114, -0.026), (-0.114, -0.026)]
        M.face([(x, y1, z) for x, z in i_], [U(x, z) for x, z in i_], SP.M_FIX, out=(0, sy, 0))
        for a in range(4):
            b = (a + 1) % 4
            M.face([(o[a][0], y0, o[a][1]), (o[b][0], y0, o[b][1]), (i_[b][0], y1, i_[b][1]), (i_[a][0], y1, i_[a][1])],
                   [U(*o[a]), U(*o[b]), U(*i_[b]), U(*i_[a])], SP.M_FIX, out=(0, sy, 0))
    # the door's hinge along +x: three barrels; three spring latches along -x
    for yh in (-0.85, 0.0, 0.85):
        tube(M, FIX, 'latch', [(hw + 0.002, yh - 0.045, zf0 - 0.004), (hw + 0.002, yh + 0.045, zf0 - 0.004)], 0.0055, 6, SP.M_FIX, s0=0.005, ref=(1, 0, 0), s_len=0.09)
        x0 = -hw - 0.0035
        box(M, FIX, 'latch', (x0, yh - 0.016, zf1 - 0.004), (-hw + 0.001, yh + 0.016, zf0 + 0.034), SP.M_FIX, skip=('+x',), s0=0.01, t0=0.01)
        box(M, FIX, 'latch', (x0, yh - 0.011, zf1 - 0.004), (-hw + 0.02, yh + 0.011, zf1 - 0.0005), SP.M_FIX, skip=('+z',), s0=0.05, t0=0.03)
    # what lies dead in the lens: thickest along the belly's lowest line and towards the ends
    import random
    rnd = random.Random(SP.SEED)
    for i in range(32):
        y = rnd.choice((-1, 1)) * (abs(rnd.gauss(0.0, 0.62)) % 1.12) if i % 3 else rnd.choice((-1, 1)) * rnd.uniform(0.85, 1.14)
        x = rnd.gauss(0.0, 0.028)
        size = rnd.uniform(0.004, 0.011) * (1.6 if i % 7 == 0 else 1.0)
        m = rnd.choice((4, 5, 5, 6))
        a0 = rnd.uniform(0, 6.28)
        pts = []
        for k in range(m):
            a = a0 + 2 * math.pi * k / m
            rr = size * rnd.uniform(0.55, 1.0)
            px_, py_ = x + rr * math.cos(a) * 0.8, y + rr * math.sin(a) * 1.25
            pts.append((px_, py_, lens_z(px_) - 0.0016))
        b = rnd.randrange(3)
        M.face(pts, [FIX.uv('bug', 0.008 + b * 0.052 + (p[0] - x + size) * 1.4, 0.01 + (p[1] - y + size * 1.25) * 1.6) for p in pts], SP.M_FIX, out=(0, 0, -1))
    return M


def lamp(name, lod):
    slots = SP.LAMP_SLOTS[name]
    M = Mesh(name + ('_LOD1' if lod else ''), slots)
    hot_a, body_a = slots[0], slots[1]
    hot_b, body_b = (slots[2], slots[3]) if len(slots) == 4 else (hot_a, body_a)
    xs = LENS_X if not lod else [LENS_X[k] for k in (0, 2, 4, 5, 6, 8, 10)]
    hl = SP.LENS_HL
    uv = lambda p: (0.5 + p[0] / 0.4, 0.5 + p[1] / 2.6)
    for xa, xb in zip(xs, xs[1:]):
        mid = (xa + xb) / 2
        hot = abs(abs(mid) - SP.HOT_AT) < SP.HOT_HALF
        slot = (hot_a if hot else body_a) if mid < 0 else (hot_b if hot else body_b)
        pts = [(xa, -hl, lens_z(xa)), (xb, -hl, lens_z(xb)), (xb, hl, lens_z(xb)), (xa, hl, lens_z(xa))]
        M.face(pts, [uv(p) for p in pts], slot, out=(0, 0, -1))
    for sy in (-1, 1):
        pts = [(x, sy * hl, lens_z(x)) for x in xs]
        M.face(pts, [uv(p) for p in pts], body_a, out=(0, sy, 0))
    return M


def build(lod):
    out = {}
    for M in [deck(lod), column(lod), fixture(lod)] + [lamp(n, lod) for n in SP.LAMP_SLOTS]:
        out[M.name] = M
    return out


if __name__ == '__main__':
    for lod in (0, 1):
        for name, M in build(lod).items():
            lo, hi = M.bounds()
            uvs = [u for f in M.faces for u in f[1]]
            print('%-42s %5d tris  %s .. %s  uv %.3f..%.3f / %.3f..%.3f' % (name, M.tris(), [round(v, 4) for v in lo], [round(v, 4) for v in hi],
                  min(u[0] for u in uvs), max(u[0] for u in uvs), min(u[1] for u in uvs), max(u[1] for u in uvs)))
            if hasattr(M, 'info'):
                print('    ', {k: v for k, v in M.info.items() if k != 'pans'})
