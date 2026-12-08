#!/usr/bin/env python3
"""Gondolreolene i Caliche-butikken: all geometri, UV og plassering som rene tall.

Ren Python uten numpy og uten bpy, slik at samme fil brukes av
  build_gondola.py  (Blender: mesh, LOD, UCX, FBX)
  paint_gondola.py  (numpy: BaseColor, Normal, Roughness, Metallic)
  python3 gondola_spec.py UTMAPPE  (skriver layout.json og tall, ingen Blender)

Modulrom (som Blender): X langs hylla, Y ut mot gangen, Z opp, meter.
Tre-verden: x = Blender X, z = -Blender Y, y = Blender Z.
"""
import json
import math
import sys

PXM = 1024.0          # px per meter (inne i butikken)
TEX = 4096
MARGIN = 4            # px luft rundt hver lapp (8 px mellom lapper)

# ---------- mål fra Toms kilde (gs_shop.py:388-444), meter ----------
FLO = 5.4455                    # butikkgulvet (spillet bruker 5.446)
GXW, GXE = -24.75, -22.26       # løpenes ender i bylokal x
CAP = 0.33                      # gavlens dybde (0.03 plate + 0.27 hylle + 0.03 sokkelnese)
SEC = 0.915                     # seksjon, 36 tommer (2 per løp: 0.33 + 2 x 0.915 + 0.33 = 2.49)
SPINE = 0.04                    # hylleenhetens startplan fra løpets midtlinje
D_SIDE = 0.41                   # hylledybde på langsidene
D_CAP = 0.27                    # hylledybde på gavlene
BASE_TOP = 0.12                 # bunndekkets overkant
PITCH = 0.025                   # hullrad i stolper og hullplate
FACING_W = 0.11                 # én facing (varebredde i rutenettet)
FACINGS = 8                     # per dekk

RUNS = {
    # navn: z0, z1, topp, sør-nivåer, nord-nivåer, vestgavl, østgavl (høyde over gulv, første = bunndekk)
    'A': dict(z0=2068.3, z1=2069.2, top=1.45, south=[0.12, 0.42, 0.74, 1.06], north=[0.12, 0.42, 0.74, 1.06],
              west=[0.12, 0.5, 0.88], east=[0.12, 0.5, 0.88], tint=[1.0, 1.0, 1.0]),
    'B': dict(z0=2070.4, z1=2071.3, top=1.60, south=[0.12, 0.38, 0.66, 0.94, 1.22], north=[0.12, 0.42, 0.74, 1.04, 1.3],
              west=[0.12, 0.45, 0.8, 1.15], east=[0.12, 0.42, 0.72, 1.02], tint=[0.955, 0.93, 0.87]),
    'C': dict(z0=2072.5, z1=2073.4, top=1.35, south=[0.12, 0.44, 0.76, 1.06], north=[0.12, 0.44, 0.76, 1.06],
              west=[0.12, 0.5, 0.88], east=[0.12, 0.44, 0.76], tint=[0.985, 0.965, 0.92]),
}
TOPS = {k: v['top'] for k, v in RUNS.items()}

# stolpe
UPR_HX, UPR_HY, UPR_C = 0.015, 0.046, 0.0015
UPR_Z0 = 0.10
SLOT_Z0 = 0.125                 # første hullrute starter her
SLOT_COLS = (-0.007, 0.007)
SLOT_HW, SLOT_LO, SLOT_HI = 0.002, 0.0055, 0.0195   # 4 x 14 mm
PEG_HY = 0.038


# ---------- små vektorhjelpere ----------
def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def newell(pts):
    n = [0.0, 0.0, 0.0]
    for i in range(len(pts)):
        a, b = pts[i], pts[(i + 1) % len(pts)]
        n[0] += (a[1] - b[1]) * (a[2] + b[2])
        n[1] += (a[2] - b[2]) * (a[0] + b[0])
        n[2] += (a[0] - b[0]) * (a[1] + b[1])
    return tuple(n)


class Atlas:
    def __init__(self):
        self.p = {}

    def reg(self, key, w, h, kind, scale=1.0, **meta):
        p = self.p.get(key)
        if p is None:
            self.p[key] = dict(w=w, h=h, kind=kind, scale=scale, meta=meta)
        else:
            assert p['kind'] == kind, key
            if w > p['w'] + 1e-9 or h > p['h'] + 1e-9:
                p['w'], p['h'] = max(p['w'], w), max(p['h'], h)
                p['meta'].update(meta)


class Mesh:
    def __init__(self, name):
        self.name = name
        self.faces = []          # (punkter, lappnøkkel, uv i meter innenfor lappen)

    def face(self, pts, key, uvs, hint=None):
        pts, uvs = list(pts), list(uvs)
        if hint is not None and dot(newell(pts), hint) < 0:
            pts.reverse(); uvs.reverse()
        self.faces.append((tuple(pts), key, tuple(uvs)))

    def tris(self):
        return sum(len(f[0]) - 2 for f in self.faces)

    def bounds(self):
        lo = [min(p[i] for f in self.faces for p in f[0]) for i in range(3)]
        hi = [max(p[i] for f in self.faces for p in f[0]) for i in range(3)]
        return lo, hi


FX = lambda t, a, b: (t, a, b)          # ekstruder langs X, profil i (Y, Z)
FZ = lambda t, a, b: (a, b, t)          # ekstruder langs Z, profil i (X, Y)


def shifted(frame, dx=0.0, dy=0.0, dz=0.0):
    return lambda t, a, b: (lambda p: (p[0] + dx, p[1] + dy, p[2] + dz))(frame(t, a, b))


def earclip(poly):
    """Trekanter (indekser) for et enkelt polygon gitt mot klokka."""
    idx = list(range(len(poly)))
    out = []

    def area(a, b, c):
        return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])

    def inside(p, a, b, c):
        return area(a, b, p) > 1e-14 and area(b, c, p) > 1e-14 and area(c, a, p) > 1e-14
    guard = 0
    while len(idx) > 3 and guard < 10000:
        guard += 1
        n = len(idx)
        done = False
        for k in range(n):
            i, j, l = idx[(k - 1) % n], idx[k], idx[(k + 1) % n]
            a, b, c = poly[i], poly[j], poly[l]
            if area(a, b, c) <= 1e-14:
                continue
            if any(inside(poly[m], a, b, c) for m in idx if m not in (i, j, l)):
                continue
            out.append((i, j, l))
            idx.pop(k)
            done = True
            break
        if not done:          # degenerert rest: ta første
            i, j, l = idx[0], idx[1], idx[2]
            out.append((i, j, l)); idx.pop(1)
    out.append(tuple(idx))
    return out


def ext(mesh, atlas, prof, t0, t1, frame, gdefs, lod=0):
    """Ekstruder en lukket profil (mot klokka i (a, b)) fra t0 til t1.
    prof: (a, b, gruppe, merke[, 'd']); gruppen gjelder segmentet som starter i punktet.
    'd' = punktet faller bort i LOD1. gdefs: gruppe -> dict(key, kind, scale, meta) eller None (ingen flate)."""
    n = len(prof)
    pts = [(p[0], p[1]) for p in prof]
    grp = [p[2] for p in prof]
    tag = [p[3] for p in prof]
    det = [len(p) > 4 and p[4] == 'd' for p in prof]
    L = t1 - t0
    i = 0
    while i < n:
        j = i
        while j + 1 < n and grp[j + 1] == grp[i]:
            j += 1
        g = gdefs.get(grp[i]) if grp[i] else None
        if g:
            idx = [k % n for k in range(i, j + 2)]
            cum = [0.0]
            for k in range(len(idx) - 1):
                a, b = pts[idx[k]], pts[idx[k + 1]]
                cum.append(cum[-1] + math.hypot(b[0] - a[0], b[1] - a[1]))
            bands = []
            for k in range(len(idx) - 1):
                tg = tag[idx[k]]
                if bands and bands[-1][2] == tg:
                    bands[-1][1] = cum[k + 1]
                else:
                    bands.append([cum[k], cum[k + 1], tg])
            meta = dict(g.get('meta', {}))
            meta['bands'] = bands
            atlas.reg(g['key'], L, cum[-1], g['kind'], g.get('scale', 1.0), **meta)
            keep = [k for k in range(len(idx)) if k in (0, len(idx) - 1) or not (lod >= 1 and det[idx[k]])]
            for q in range(len(keep) - 1):
                ka, kb = keep[q], keep[q + 1]
                pa, pb, va, vb = pts[idx[ka]], pts[idx[kb]], cum[ka], cum[kb]
                A, B, C, Dd = frame(t0, *pa), frame(t1, *pa), frame(t1, *pb), frame(t0, *pb)
                mesh.face([A, Dd, C, B], g['key'], [(0, va), (0, vb), (L, vb), (L, va)])
        i = j + 1
    return [pts[k] for k in range(n) if not (lod >= 1 and det[k])]


def cap(mesh, atlas, poly, t, frame, key, kind, positive, scale=1.0, **meta):
    amin, bmin = min(p[0] for p in poly), min(p[1] for p in poly)
    w, h = max(p[0] for p in poly) - amin, max(p[1] for p in poly) - bmin
    atlas.reg(key, w, h, kind, scale, **meta)
    for tri in earclip(poly):
        P = [frame(t, *poly[k]) for k in tri]
        uv = [(poly[k][0] - amin, poly[k][1] - bmin) for k in tri]
        if not positive:
            P.reverse(); uv.reverse()
        mesh.face(P, key, uv)


def screw(mesh, atlas, c, axis, sign, key, r=0.0048, h=0.0022, lod=0):
    """Panhodet skrue: åttekant, hodet står h ut langs sign*axis. Egen liten lapp."""
    if lod:
        return
    S = 0.014
    atlas.reg(key, S, S, 'screw')
    n = 8
    def P(ang, rr, d):
        ca, sa = math.cos(ang) * rr, math.sin(ang) * rr
        if axis == 'y':
            return (c[0] + ca, c[1] + sign * d, c[2] + sa)
        if axis == 'x':
            return (c[0] + sign * d, c[1] + ca, c[2] + sa)
        return (c[0] + ca, c[1] + sa, c[2] + sign * d)
    def U(ang, f):
        return (S / 2 + math.cos(ang) * S / 2 * f, S / 2 + math.sin(ang) * S / 2 * f)
    hint = {'x': (sign, 0, 0), 'y': (0, sign, 0), 'z': (0, 0, sign)}[axis]
    ring = [2 * math.pi * k / n for k in range(n)]
    top = [P(a, r * 0.8, h) for a in ring]
    for k in range(1, n - 1):
        mesh.face([top[0], top[k], top[k + 1]], key, [U(ring[0], 0.62), U(ring[k], 0.62), U(ring[k + 1], 0.62)], hint)
    for k in range(n):
        a0, a1 = ring[k], ring[(k + 1) % n]
        am = (a0 + (a1 if a1 > a0 else a1 + 2 * math.pi)) / 2
        out = sub(P(am, r, 0), c)
        mesh.face([P(a0, r, 0), P(a1, r, 0), P(a1, r * 0.8, h), P(a0, r * 0.8, h)], key,
                  [U(a0, 0.98), U(a1, 0.98), U(a1, 0.62), U(a0, 0.62)], (out[0] + hint[0] * 0.004, out[1] + hint[1] * 0.004, out[2] + hint[2] * 0.004))


def slotface(mesh, atlas, to3d, hint, z0, z1, key, darkkey, lod=0, cols=SLOT_COLS):
    """Stolpens hullside: 27 mm bred flate fra z0 til z1 med to hullrader (LOD0 skåret ut,
    LOD1 flat med de samme hullene malt i kartet). to3d(s, z, dybde)."""
    w = UPR_HX - UPR_C
    H = z1 - z0
    atlas.reg(key, 2 * w, H, 'slot', 1.0, z0=z0)
    uv = lambda s, z: (s + w, z - z0)
    def quad(s0, s1, za, zb):
        mesh.face([to3d(s0, za, 0), to3d(s1, za, 0), to3d(s1, zb, 0), to3d(s0, zb, 0)], key,
                  [uv(s0, za), uv(s1, za), uv(s1, zb), uv(s0, zb)], hint)
    n = int((z1 - 0.004 - SLOT_Z0) / PITCH)
    if lod:
        quad(-w, w, z0, z1)
        return n
    quad(-w, w, z0, SLOT_Z0)
    quad(-w, w, SLOT_Z0 + n * PITCH, z1)
    for k in range(n):
        zb = SLOT_Z0 + k * PITCH
        A = [(-w, zb), (w, zb), (w, zb + PITCH), (-w, zb + PITCH)]
        hs = [[(c - SLOT_HW, zb + SLOT_LO), (c + SLOT_HW, zb + SLOT_LO), (c + SLOT_HW, zb + SLOT_HI), (c - SLOT_HW, zb + SLOT_HI)] for c in cols]
        if len(hs) == 2:
            l, r = hs
            tris = [(A[0], A[1], r[1]), (A[0], r[1], r[0]), (A[0], r[0], l[1]), (A[0], l[1], l[0]),
                    (A[0], l[0], l[3]), (A[0], l[3], A[3]),
                    (A[3], l[3], l[2]), (A[3], l[2], r[3]), (A[3], r[3], r[2]), (A[3], r[2], A[2]),
                    (A[2], r[2], r[1]), (A[2], r[1], A[1]),
                    (l[1], r[0], r[3]), (l[1], r[3], l[2])]
        else:
            l = hs[0]
            tris = [(A[0], A[1], l[1]), (A[0], l[1], l[0]), (A[0], l[0], l[3]), (A[0], l[3], A[3]),
                    (A[3], l[3], l[2]), (A[3], l[2], A[2]), (A[2], l[2], l[1]), (A[2], l[1], A[1])]
        for t in tris:
            mesh.face([to3d(p[0], p[1], 0) for p in t], key, [uv(*p) for p in t], hint)
    # mørk bunn bak hullene, én flate
    dw = 0.0115
    za, zb = SLOT_Z0, SLOT_Z0 + n * PITCH
    atlas.reg(darkkey, 2 * dw, H, 'dark', 0.5)
    mesh.face([to3d(-dw, za, 0.003), to3d(dw, za, 0.003), to3d(dw, zb, 0.003), to3d(-dw, zb, 0.003)], darkkey,
              [(0, za - z0), (2 * dw, za - z0), (2 * dw, zb - z0), (0, zb - z0)], hint)
    return n


# ---------- modulene ----------
def strip_pts(o, zb, grp, sgn=1.0):
    """Prisskinna (32 mm C-profil med papirinnlegg) fra undersiden og opp til dekket; o = ytterste y."""
    P = [(o, zb, 'lip'), (o, zb + 0.0035, 'lip'), (o - 0.002, zb + 0.0045, 'paper'), (o - 0.002, zb + 0.0255, 'lip'),
         (o, zb + 0.0265, 'lip'), (o, zb + 0.0303, 'fence'), (o - 0.0005, zb + 0.0313, 'fence', 'd'),
         (o - 0.0015, zb + 0.0318, 'fence'), (o - 0.0050, zb + 0.0318, 'fence')]
    return [(sgn * p[0], p[1], grp, p[2]) + tuple(p[3:]) for p in P]


def build_shelf(atlas, name, pre, hl, D, lod=0):
    """Hylle. Pivot: bakkantens midtpunkt i enhetens startplan, Z = 0 er dekkets overside.
    +Y ut mot gangen. Panne 2*hl lang, to braketter på 3 mm utenfor panna."""
    m = Mesh(name)
    b, f = 0.008, D
    zb = -0.030
    prof = [(b, 0.0, 'under', 'flange'), (b, -0.020, 'under', 'under'), (f - 0.002, -0.020, 'under', 'under'),
            (f - 0.002, zb, 'strip', 'lipb')]
    prof += strip_pts(f + 0.0085, zb, 'strip')
    prof += [(f + 0.0015, 0.0, 'deck', 'deck')]
    tick0 = hl - FACING_W * FACINGS / 2
    g = {'under': dict(key=pre + '.under', kind='under', scale=0.5),
         'strip': dict(key=pre + '.strip', kind='strip', meta=dict(tick0=tick0)),
         'deck': dict(key=pre + '.deck', kind='deck', meta=dict(front='v0', dust=0.35, tick0=tick0))}
    poly = ext(m, atlas, prof, -hl, hl, FX, g, lod)
    cap(m, atlas, poly, hl, FX, pre + '.end1', 'enamel', True)
    cap(m, atlas, poly, -hl, FX, pre + '.end0', 'enamel', False)
    # braketter
    brk = [(0.006, -0.085, 'e', 'edge'), (0.040, -0.085, 'e', 'edge'), (0.165, -0.034, 'e', 'edge', 'd'), (0.18, -0.030, 'e', 'edge'),
           (D - 0.006, -0.030, 'e', 'edge', 'd'), (D - 0.003, -0.027, 'e', 'edge'), (D - 0.003, -0.001, 'e', 'edge'), (0.006, -0.001, 'e', 'edge')]
    for side, (x0, x1) in enumerate(((-hl - 0.003, -hl), (hl, hl + 0.003))):
        k = '%s.brk%d' % (pre, side)
        poly = ext(m, atlas, brk, x0, x1, FX, {'e': dict(key=k + '.edge', kind='edge')}, lod)
        cap(m, atlas, poly, x1, FX, k + '.b', 'bracket', True)
        cap(m, atlas, poly, x0, FX, k + '.a', 'bracket', False)
    if not lod and D > 0.3:
        # avstivning under panna (hattprofil), bare synlig nedenfra
        y = D / 2
        st = [(y - 0.03, -0.020, 's', 'under'), (y - 0.02, -0.029, 's', 'under'), (y + 0.02, -0.029, 's', 'under'), (y + 0.03, -0.020, None, '')]
        ext(m, atlas, st, -hl + 0.02, hl - 0.02, FX, {'s': dict(key=pre + '.stiff', kind='under', scale=0.5)}, lod)
    return m


def build_base(atlas, lod=0):
    """Sokkelseksjon, begge sider. Pivot: midt på gulvet under ryggen."""
    m = Mesh('SM_CalicheLift_GondolaBase')
    K, O, h = 0.452, 0.48, SEC / 2
    ZB = 0.092                      # skinnas underkant; kanten øverst ender 1.8 mm over dekket
    prof = [(K, 0.0, 'kickR', 'kick'), (K, ZB, 'stripR', 'lipb')]
    prof += strip_pts(O, ZB, 'stripR')
    prof += [(O - 0.0075, BASE_TOP, 'deck', 'deck')]
    left = strip_pts(O, ZB, 'stripL', -1.0)[::-1]
    # speilvendt: segmentmerket hører til punktet segmentet starter i
    seq = [(-(O - 0.0075), BASE_TOP)] + [(p[0], p[1]) for p in left] + [(-K, ZB), (-K, 0.0)]
    tags = ['fence', 'fence', 'fence', 'fence', 'lip', 'lip', 'paper', 'lip', 'lip', 'lipb', 'kick', '']
    grps = ['stripL'] * 10 + ['kickL', None]
    dets = [False, False, False, True] + [False] * 8
    for (p, t, gname, dd) in zip(seq, tags, grps, dets):
        prof.append((p[0], p[1], gname, t) + (('d',) if dd else ()))
    tick0 = h - FACING_W * FACINGS / 2
    g = {'kickR': dict(key='base.kickR', kind='kick'), 'kickL': dict(key='base.kickL', kind='kick', meta=dict(floor='v1')),
         'stripR': dict(key='base.stripR', kind='strip', meta=dict(tick0=tick0)),
         'stripL': dict(key='base.stripL', kind='strip', meta=dict(tick0=tick0)),
         'deck': dict(key='base.deck', kind='deck', meta=dict(front='both', dust=0.7, tick0=tick0, hidden=(O - 0.0075 - 0.046, O - 0.0075 + 0.046)))}
    poly = ext(m, atlas, prof, -h, h, FX, g, lod)
    cap(m, atlas, poly, h, FX, 'base.end1', 'side', True)
    cap(m, atlas, poly, -h, FX, 'base.end0', 'side', False)
    for sgn, nm in ((1, 'R'), (-1, 'L')):
        for i, x in enumerate((-0.33, 0.33)):
            screw(m, atlas, (x, sgn * K, 0.05), 'y', sgn, 'base.screw%s%d' % (nm, i), lod=lod)
        # endeplate i sparkeplatas innrykk, ellers ser en inn i en mørk sprekk ved gavlen
        for i, xs in enumerate((-1, 1)):
            key = 'base.rc%s%d' % (nm, i)
            dw = O - 0.002 - K
            y0, y1 = sgn * K, sgn * (O - 0.002)
            xo, xi = xs * (h - 0.0005), xs * (h - 0.002)
            uvq = [(0, 0), (dw, 0), (dw, ZB), (0, ZB)]
            atlas.reg(key, dw, ZB, 'kick')
            m.face([(xo, y0, 0.0), (xo, y1, 0.0), (xo, y1, ZB), (xo, y0, ZB)], key, uvq, (xs, 0, 0))
            # innsiden og kanten, som sees når en ser langs innrykket fra gangen
            atlas.reg(key + 'i', dw, ZB, 'kick')
            m.face([(xi, y0, 0.0), (xi, y1, 0.0), (xi, y1, ZB), (xi, y0, ZB)], key + 'i', uvq, (-xs, 0, 0))
            atlas.reg(key + 'e', 0.0015, ZB, 'kick')
            m.face([(xi, y1, 0.0), (xo, y1, 0.0), (xo, y1, ZB), (xi, y1, ZB)], key + 'e',
                   [(0, 0), (0.0015, 0), (0.0015, ZB), (0, ZB)], (0, sgn, 0))
    return m


def build_upright(atlas, T, lod=0):
    """Ryggstolpe 30 x 92 mm med to hullrader på hver synlige side. Pivot: midt på gulvet."""
    top = TOPS[T]
    m = Mesh('SM_CalicheLift_GondolaUpright_' + T)
    hx, hy, c = UPR_HX, UPR_HY, UPR_C
    for sgn, nm in ((1, 'p'), (-1, 'n')):
        prof = [(sgn * (hx - c), -sgn * hy, 's', 'enamel'), (sgn * hx, -sgn * (hy - c), 's', 'enamel'),
                (sgn * hx, sgn * (hy - c), 's', 'enamel'), (sgn * (hx - c), sgn * hy, None, '')]
        ext(m, atlas, prof, UPR_Z0, top, FZ, {'s': dict(key='upr.side' + nm, kind='enamel')}, lod)
        slotface(m, atlas, (lambda s, z, d, sgn=sgn: (s, sgn * (hy - d), z)), (0, sgn, 0), UPR_Z0, top, 'upr.slot' + nm, 'upr.dark' + nm, lod)
    return m


def top_pts(w0, w1, grp_under, grp_top):
    return [(w0, 0.0, grp_under, 'under'), (w1, 0.0, grp_top, 'edge'), (w1, 0.0265, grp_top, 'edge'),
            (w1 - 0.001, 0.029, grp_top, 'top', 'd'), (w1 - 0.0035, 0.03, grp_top, 'top'),
            (w0 + 0.0035, 0.03, grp_top, 'edge'), (w0 + 0.001, 0.029, grp_top, 'edge', 'd'), (w0, 0.0265, grp_top, 'edge')]


def build_back(atlas, T, lod=0):
    """Hullplate mellom to stolper (begge sider) og toppdekket over seksjonen. Pivot: midt på gulvet."""
    top = TOPS[T]
    m = Mesh('SM_CalicheLift_GondolaBack_' + T)
    hw = SEC / 2 - UPR_HX
    H = top - BASE_TOP
    for sgn, nm in ((1, '0'), (-1, '1')):
        key = 'back.f' + nm
        atlas.reg(key, 2 * hw, H, 'peg', 1.0)
        y = sgn * PEG_HY
        m.face([(-hw, y, BASE_TOP), (hw, y, BASE_TOP), (hw, y, top), (-hw, y, top)], key,
               [(0, 0), (2 * hw, 0), (2 * hw, H), (0, H)], (0, sgn, 0))
    W = 0.11
    g = {'u': dict(key='back.topunder', kind='under', scale=0.5), 't': dict(key='back.top', kind='top')}
    poly = ext(m, atlas, top_pts(-W, W, 'u', 't'), -SEC / 2, SEC / 2, shifted(FX, dz=top), g, lod)
    cap(m, atlas, poly, SEC / 2, shifted(FX, dz=top), 'back.topend1', 'enamel', True)
    cap(m, atlas, poly, -SEC / 2, shifted(FX, dz=top), 'back.topend0', 'enamel', False)
    return m


def build_endcap(atlas, T, lod=0):
    """Gavl, 0.90 bred. Pivot: midt på gulvet i løpets endeplan. +Y peker ut fra løpet.
    Rygg 0..0.03, hylleenhet fra 0.03, sokkel til 0.33, topp-plate med kortholder."""
    top = TOPS[T]
    m = Mesh('SM_CalicheLift_GondolaEndCap_' + T)
    hx, c = UPR_HX, UPR_C
    # to stolper 30 x 36
    for i, xc in enumerate((-0.435, 0.435)):
        y0, y1 = 0.0, 0.036
        # rundt de tre glatte sidene, mot klokka i (x, y): start foran høyre, bak om, til foran venstre
        prof = [(xc - hx + c, y1, 's', 'enamel'), (xc - hx, y1 - c, 's', 'enamel'), (xc - hx, y0 + c, 's', 'enamel'),
                (xc - hx + c, y0, 's', 'enamel'), (xc + hx - c, y0, 's', 'enamel'), (xc + hx, y0 + c, 's', 'enamel'),
                (xc + hx, y1 - c, 's', 'enamel'), (xc + hx - c, y1, None, '')]
        ext(m, atlas, prof, BASE_TOP, top, FZ, {'s': dict(key='cap.u%d.wrap' % i, kind='enamel')}, lod)
        slotface(m, atlas, (lambda s, z, d, xc=xc: (xc + s, y1 - d, z)), (0, 1, 0), BASE_TOP, top, 'cap.u%d.slot' % i, 'cap.u%d.dark' % i, lod)
    # hullplata, to synlige sider
    hw, H = 0.42, top - BASE_TOP
    for (y, sgn, nm) in ((0.029, 1, '0'), (0.002, -1, '1')):
        key = 'cap.p' + nm
        atlas.reg(key, 2 * hw, H, 'peg', 1.0, capface=(nm == '0'))
        m.face([(-hw, y, BASE_TOP), (hw, y, BASE_TOP), (hw, y, top), (-hw, y, top)], key,
               [(0, 0), (2 * hw, 0), (2 * hw, H), (0, H)], (0, sgn, 0))
    # topp-plate
    g = {'u': dict(key='cap.topunder', kind='under', scale=0.5), 't': dict(key='cap.top', kind='top')}
    fr = shifted(FX, dz=top)
    poly = ext(m, atlas, top_pts(0.0, CAP, 'u', 't'), -0.45, 0.45, fr, g, lod)
    cap(m, atlas, poly, 0.45, fr, 'cap.topend1', 'enamel', True)
    cap(m, atlas, poly, -0.45, fr, 'cap.topend0', 'enamel', False)
    # kortholder: U-skinne som plakaten (x = ytterkant - 0.02) står i
    clip = [(0.3045, 0.03, None, ''), (0.316, 0.03, 'c', 'enamel'), (0.316, 0.040, 'c', 'enamel'), (0.313, 0.040, 'c', 'enamel'),
            (0.313, 0.033, 'c', 'enamel'), (0.3075, 0.033, 'c', 'enamel'), (0.3075, 0.075, 'c', 'enamel'), (0.3045, 0.075, 'c', 'enamel')]
    poly = ext(m, atlas, clip, -0.16, 0.16, fr, {'c': dict(key='cap.clip', kind='enamel')}, lod)
    cap(m, atlas, poly, 0.16, fr, 'cap.clipend1', 'enamel', True)
    cap(m, atlas, poly, -0.16, fr, 'cap.clipend0', 'enamel', False)
    # sokkel
    K, O = 0.305, CAP
    prof = [(K, 0.0, 'kick', 'kick'), (K, 0.092, 'strip', 'lipb')]
    prof += strip_pts(O, 0.092, 'strip')
    prof += [(O - 0.0075, BASE_TOP, 'deck', 'deck'), (0.0, BASE_TOP, None, ''), (0.0, 0.0, None, '')]
    tick0 = 0.45 - FACING_W * FACINGS / 2
    g = {'kick': dict(key='cap.kick', kind='kick'), 'strip': dict(key='cap.strip', kind='strip', meta=dict(tick0=tick0)),
         'deck': dict(key='cap.deck', kind='deck', meta=dict(front='v0', dust=0.7, tick0=tick0))}
    poly = ext(m, atlas, prof, -0.45, 0.45, FX, g, lod)
    cap(m, atlas, poly, 0.45, FX, 'cap.end1', 'side', True)
    cap(m, atlas, poly, -0.45, FX, 'cap.end0', 'side', False)
    for i, x in enumerate((-0.32, 0.32)):
        screw(m, atlas, (x, K, 0.05), 'y', 1, 'cap.screw%d' % i, lod=lod)
    return m


HL_SIDE = SEC / 2 - 0.0085        # pannas halve lengde på langsidene (braketten i hullraden)
HL_CAP = 0.4425                   # på gavlene


def build_modules(lod=0, atlas=None):
    atlas = atlas or Atlas()
    mods = {}
    for T in ('B', 'A', 'C'):          # høyeste først: lappene får full høyde
        for fn in (build_upright, build_back, build_endcap):
            mm = fn(atlas, T, lod)
            mods[mm.name] = mm
    mm = build_base(atlas, lod); mods[mm.name] = mm
    for (name, pre, hl, D) in (('SM_CalicheLift_GondolaShelf', 'shA', HL_SIDE, D_SIDE), ('SM_CalicheLift_GondolaShelfB', 'shB', HL_SIDE, D_SIDE),
                               ('SM_CalicheLift_GondolaShelfCap', 'shC', HL_CAP, D_CAP)):
        mods[name] = build_shelf(atlas, name, pre, hl, D, lod)
    return mods, atlas


# ---------- løpene: forekomster og dekk ----------
def run_instances(R):
    """(modul, (x, y, z) i løpsrom, yaw i grader mot klokka sett ovenfra) for løp R.
    Løpsrom: origo midt i løpet på gulvet, X = bylokal +x, Y = bylokal -z."""
    r = RUNS[R]
    out = []
    for s, xc in enumerate((-SEC / 2, SEC / 2)):
        out.append(('SM_CalicheLift_GondolaBase', (xc, 0, 0), 180 * s))
        out.append(('SM_CalicheLift_GondolaBack_' + R, (xc, 0, 0), 180 * s))
        for side, sgn, lv in (('south', 1, r['south']), ('north', -1, r['north'])):
            for k, y in enumerate(lv[1:]):
                var = 'SM_CalicheLift_GondolaShelf' + ('B' if (s + k + (sgn < 0)) % 2 else '')
                out.append((var, (xc, sgn * SPINE, y), 0 if sgn > 0 else 180))
    for xc in (-SEC, 0.0, SEC):
        out.append(('SM_CalicheLift_GondolaUpright_' + R, (xc, 0, 0), 0))
    for (xc, yaw, lv) in ((-SEC, 90, r['west']), (SEC, -90, r['east'])):
        out.append(('SM_CalicheLift_GondolaEndCap_' + R, (xc, 0, 0), yaw))
        sg = -1 if yaw > 0 else 1
        for y in lv[1:]:
            out.append(('SM_CalicheLift_GondolaShelfCap', (xc + sg * 0.03, 0, y), yaw))
    return out


def run_origin(R):
    r = RUNS[R]
    return ((GXW + GXE) / 2, FLO, (r['z0'] + r['z1']) / 2)       # bylokal x, y, z


def to_town(R, p):
    o = run_origin(R)
    return (o[0] + p[0], o[1] + p[2], o[2] - p[1])


def rot(p, yaw):
    a = math.radians(yaw)
    c, s = math.cos(a), math.sin(a)
    return (p[0] * c - p[1] * s, p[0] * s + p[1] * c, p[2])


def decks(R):
    """Alle hylledekk i løp R med facing-rutenettet, i bylokale meter (x, y opp, z)."""
    r = RUNS[R]
    out = []
    def add(did, origin, yaw, level, depth, kind):
        # modulrom: første facing starter ved x = -0.44, forkant ved y = depth_front
        along = rot((1, 0, 0), yaw); outv = rot((0, 1, 0), yaw)
        back = 0.015
        front = back + depth
        s = rot((-FACING_W * FACINGS / 2, front, 0), yaw)
        p = to_town(R, (origin[0] + s[0], origin[1] + s[1], level))
        out.append(dict(id=did, kind=kind, top_y=round(FLO + level, 4), height_over_floor=level,
                        first_facing_front_left_town=[round(v, 4) for v in p], first_facing_front_left_three_world=[round(p[0] + 8000, 4), round(p[1], 4), round(p[2], 4)],
                        along=[round(along[0], 4), 0.0, round(-along[1], 4) + 0.0], out=[round(outv[0], 4), 0.0, round(-outv[1], 4) + 0.0],
                        facing_width=FACING_W, facing_depth=depth, facings=FACINGS))
    for s, xc in enumerate((-SEC / 2, SEC / 2)):
        for side, sgn, lv in (('S', 1, r['south']), ('N', -1, r['north'])):
            for k, y in enumerate(lv):
                add('%s-%s%d-L%d' % (R, side, s + 1, k), (xc, sgn * SPINE, 0), 0 if sgn > 0 else 180, y, 0.41 if k == 0 else 0.39, 'base' if k == 0 else 'shelf')
    for (nm, xc, yaw, lv) in (('W', -SEC, 90, r['west']), ('E', SEC, -90, r['east'])):
        sg = -1 if yaw > 0 else 1
        for k, y in enumerate(lv):
            add('%s-%s-L%d' % (R, nm, k), (xc + sg * 0.03, 0, 0), yaw, y, 0.27 if k == 0 else 0.25, 'base' if k == 0 else 'shelf')
    return out


# ---------- pakking av lappene ----------
def pack(atlas, pxm=PXM):
    items = []
    for key, p in atlas.p.items():
        s = pxm * p['scale']
        pw, ph = p['w'] * s, p['h'] * s
        items.append((key, int(math.ceil(pw)) + 2 * MARGIN, int(math.ceil(ph)) + 2 * MARGIN, s))
    items.sort(key=lambda it: (-max(it[1], it[2]), -it[1] * it[2], it[0]))
    free = [(0, 0, TEX, TEX)]
    placed = {}
    for key, w, h, s in items:
        best = None
        for (fx, fy, fw, fh) in free:
            for rotd in (0, 1):
                ww, hh = (h, w) if rotd else (w, h)
                if ww <= fw and hh <= fh:
                    score = (min(fw - ww, fh - hh), fy, fx)
                    if best is None or score < best[0]:
                        best = (score, fx, fy, ww, hh, rotd)
        if best is None:
            return None
        _, x, y, ww, hh, rotd = best
        placed[key] = dict(x=x + MARGIN, y=y + MARGIN, pw=ww - 2 * MARGIN, ph=hh - 2 * MARGIN, rot=rotd, s=s)
        nf = []
        for (fx, fy, fw, fh) in free:
            if x >= fx + fw or x + ww <= fx or y >= fy + fh or y + hh <= fy:
                nf.append((fx, fy, fw, fh)); continue
            if x > fx: nf.append((fx, fy, x - fx, fh))
            if x + ww < fx + fw: nf.append((x + ww, fy, fx + fw - (x + ww), fh))
            if y > fy: nf.append((fx, fy, fw, y - fy))
            if y + hh < fy + fh: nf.append((fx, y + hh, fw, fy + fh - (y + hh)))
        free = [a for a in nf if not any(a is not b2 and a != b2 and a[0] >= b2[0] and a[1] >= b2[1] and a[0] + a[2] <= b2[0] + b2[2] and a[1] + a[3] <= b2[1] + b2[3] for b2 in nf)]
        free = list(dict.fromkeys(free))
    return placed


def layout():
    """Bygg LOD0 og LOD1 mot samme atlas og pakk. Returnerer (mods0, mods1, atlas, plassering, px/m)."""
    atlas = Atlas()
    m0, _ = build_modules(0, atlas)
    m1, _ = build_modules(1, atlas)
    pxm = PXM
    while True:
        pl = pack(atlas, pxm)
        if pl:
            break
        pxm *= 0.98
    return m0, m1, atlas, pl, pxm


def uv01(pl, key, u, v):
    """Meter i lappen -> UV 0..1 (v opp)."""
    p = pl[key]
    if p['rot']:
        px, py = p['x'] + v * p['s'], p['y'] + u * p['s']
    else:
        px, py = p['x'] + u * p['s'], p['y'] + v * p['s']
    return (px / TEX, py / TEX)


def selfcheck(mods):
    """Lukkede deler skal ha normalene ut: sjekk at summen av flatevektorer er ~0 per modul der det gir mening,
    og at ingen flate er degenerert."""
    bad = 0
    for m in mods.values():
        for pts, key, uvs in m.faces:
            n = newell(pts)
            if math.sqrt(dot(n, n)) < 1e-10:
                bad += 1
    return bad


if __name__ == '__main__':
    m0, m1, atlas, pl, pxm = layout()
    out = sys.argv[1] if len(sys.argv) > 1 else None
    area = sum(p['pw'] * p['ph'] for p in pl.values())
    print('px/m %.1f, lapper %d, fyllgrad %.1f %%, degenererte %d' % (pxm, len(pl), 100 * area / TEX / TEX, selfcheck(m0)))
    for nm in sorted(m0):
        lo, hi = m0[nm].bounds()
        print('%-34s LOD0 %5d  LOD1 %5d  mål %s' % (nm, m0[nm].tris(), m1[nm].tris(), [round(hi[i] - lo[i], 4) for i in range(3)]))
    for R in 'ABC':
        t0 = sum(m0[n].tris() for n, _, _ in run_instances(R))
        t1 = sum(m1[n].tris() for n, _, _ in run_instances(R))
        print('løp %s: %d forekomster, LOD0 %d, LOD1 %d trekanter, %d dekk' % (R, len(run_instances(R)), t0, t1, len(decks(R))))
    if out:
        json.dump(dict(pxm=pxm, tex=TEX, patches={k: dict(pl[k], **{'w': atlas.p[k]['w'], 'h': atlas.p[k]['h'], 'kind': atlas.p[k]['kind'], 'meta': atlas.p[k]['meta']}) for k in pl}),
                  open(out + '/layout.json', 'w'), indent=1)
