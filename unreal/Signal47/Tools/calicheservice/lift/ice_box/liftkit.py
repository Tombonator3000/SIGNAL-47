"""liftkit: felles geometri-, UV- og kontrollkode for soda_machine og ice_box (boelge 5, 8. des 2026).

Ren Python + numpy (ingen bpy, ingen Pillow), saa samme modul kjoerer i Blender, i malerskriptet og i
forhaandsvisningen uten Blender. Eget arbeid. Samme fil ligger i lift/soda_machine/ og lift/ice_box/.

Akser (objektrom, meter): x = tre-verdenens X (front mot +x), y = minus tre-verdenens Z, z = opp.
import_recipe.import_mesh gir UE (x,-y,z) cm, altsaa UE-lokal (X,Y,Z) = tre (X,Z,Y) uten rotasjon.

Hver plan flate er en "oey" (Island): et rektangel i flatens plan med U mot betrakterens hoeyre og V opp,
slik at tekst aldri speilvendes. Avfasingene projiseres inn i randen av naboflatens oey (ingen overlapp).
"""
import math
import numpy as np


def v3(*a):
    return np.array(a, float)


def unit(a):
    a = np.asarray(a, float)
    n = np.linalg.norm(a)
    return a / n if n > 1e-12 else a


def rot_y(deg):
    """Rotasjon om y. Positiv vinkel vipper lokal +z mot +x."""
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])


def rot_z(deg):
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])


def rot_x(deg):
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    return np.array([[1, 0, 0], [0, c, -s], [0, s, c]])


def rot_axis(axis, deg):
    a = unit(axis)
    t = math.radians(deg)
    K = np.array([[0, -a[2], a[1]], [a[2], 0, -a[0]], [-a[1], a[0], 0]])
    return np.eye(3) + math.sin(t) * K + (1 - math.cos(t)) * (K @ K)


class Island:
    def __init__(s, key, O, U, V, N, w, h, kind, dens, slot, mesh, cyl=None):
        s.key, s.O, s.U, s.V, s.N = key, O, U, V, N
        s.w, s.h, s.kind, s.dens, s.slot, s.mesh, s.cyl = w, h, kind, dens, slot, mesh, cyl
        s.px = s.py = s.pw = s.ph = 0
        s.ppm = 0.0

    def uv(s, p):
        d = np.asarray(p, float) - s.O
        return (min(max(float(d @ s.U), 0.0), s.w), min(max(float(d @ s.V), 0.0), s.h))


class Kit:
    def __init__(s, lod=0, main_slot='main'):
        s.lod = lod
        s.meshes = {}        # navn -> dict(tris=[...], origin)
        s.isl = {}
        s.cur = None
        s.main_slot = main_slot
        s.R = np.eye(3)
        s.t = np.zeros(3)

    # ---- tilstand
    def mesh(s, name, origin=(0, 0, 0)):
        s.cur = name
        s.meshes.setdefault(name, dict(tris=[], origin=np.array(origin, float)))

    def frame(s, R=None, t=None):
        s.R = np.eye(3) if R is None else np.array(R, float)
        s.t = np.zeros(3) if t is None else np.array(t, float)

    def L(s, p):
        return s.R @ np.asarray(p, float) + s.t

    def Ln(s, n):
        return s.R @ np.asarray(n, float)

    # ---- oeyer
    def island(s, key, pts, n, kind, dens=1.0, slot=None):
        if key in s.isl:
            raise KeyError('island twice: ' + key)
        n = unit(n)
        if abs(n[2]) > 0.985:
            V = v3(-1, 0, 0) if n[2] > 0 else v3(1, 0, 0)
        else:
            V = v3(0, 0, 1) - n * n[2]
        V = unit(V - n * (V @ n))
        U = np.cross(V, n)
        pts = np.array(pts, float)
        us, vs = pts @ U, pts @ V
        O = n * float(np.mean(pts @ n)) + U * us.min() + V * vs.min()
        isl = Island(key, O, U, V, n, float(us.max() - us.min()), float(vs.max() - vs.min()), kind, dens, slot or s.main_slot, s.cur)
        s.isl[key] = isl
        return isl

    def tri(s, P, N, isl, UV=None):
        P = [np.asarray(p, float) for p in P]
        N = [unit(n) for n in N]
        g = np.cross(P[1] - P[0], P[2] - P[0])
        if np.linalg.norm(g) < 1e-12:
            return
        if g @ (N[0] + N[1] + N[2]) < 0:
            P, N = [P[0], P[2], P[1]], [N[0], N[2], N[1]]
            if UV is not None:
                UV = [UV[0], UV[2], UV[1]]
        if UV is None:
            UV = [isl.uv(p) for p in P]
        s.meshes[s.cur]['tris'].append((P, N, isl, UV))

    def quad(s, P, N, isl, UV=None):
        s.tri([P[0], P[1], P[2]], [N[0], N[1], N[2]], isl, None if UV is None else [UV[0], UV[1], UV[2]])
        s.tri([P[0], P[2], P[3]], [N[0], N[2], N[3]], isl, None if UV is None else [UV[0], UV[2], UV[3]])

    # ---- avfaset prisme: profil i lokal (x,z), mot klokka sett fra -y, ekstrudert langs lokal y
    def cprism(s, key, prof, y0, y1, b=0.002, kind='paint', dens=1.0, skip=(), kinds=None, denss=None, slots=None, names=None, inside=False):
        n = len(prof)
        P2 = [np.array(p, float) for p in prof]
        names = names or ['s%d' % i for i in range(n)]
        kinds, denss, slots = kinds or {}, denss or {}, slots or {}
        if s.lod > 0 or inside:
            b = 0.0
        fl = -1.0 if inside else 1.0          # inside: et rom sett innenfra (normalene peker inn)
        dirs = [unit(P2[(i + 1) % n] - P2[i]) for i in range(n)]
        n2 = [np.array([d[1], -d[0]]) for d in dirs]
        nrm = [s.Ln((a[0] * fl, 0, a[1] * fl)) for a in n2]
        ends = ((y0, -fl, y0 + b, '-y'), (y1, fl, y1 - b, '+y'))

        def p3(q, y):
            return s.L((q[0], y, q[1]))
        isl = {}
        for i in range(n):
            if names[i] in skip:
                continue
            j = (i + 1) % n
            isl[names[i]] = s.island(key + '.' + names[i], [p3(P2[i], y0), p3(P2[j], y0), p3(P2[j], y1), p3(P2[i], y1)], nrm[i],
                                     kinds.get(names[i], kind), denss.get(names[i], dens), slots.get(names[i]))
        for (y, sg, yin, nm) in ends:
            if nm in skip:
                continue
            isl[nm] = s.island(key + '.' + nm, [p3(q, y) for q in P2], s.Ln((0, sg, 0)), kinds.get(nm, kind), denss.get(nm, dens), slots.get(nm))
        # hjoerner
        cap, va, vb = {}, {}, {}
        for i in range(n):
            a, bb = n2[i - 1], n2[i]
            den = 1.0 + float(a @ bb)
            c2 = P2[i] - b * (a + bb) / den if den > 1e-6 else P2[i]
            a2 = P2[i] - b * dirs[i - 1]
            b2 = P2[i] + b * dirs[i]
            for e, (y, sg, yin, nm) in enumerate(ends):
                cap[i, e], va[i, e], vb[i, e] = p3(c2, y), p3(a2, yin), p3(b2, yin)
        for i in range(n):
            j = (i + 1) % n
            me = isl.get(names[i])
            if me is not None:
                s.quad([vb[i, 0], va[j, 0], va[j, 1], vb[i, 1]], [nrm[i]] * 4, me)
            if b <= 0:
                continue
            host = me or isl.get(names[i - 1])
            if host is not None:      # avfasing langs y i hjoerne i
                s.quad([va[i, 0], vb[i, 0], vb[i, 1], va[i, 1]], [nrm[i - 1], nrm[i], nrm[i], nrm[i - 1]], host)
            for e, (y, sg, yin, nm) in enumerate(ends):
                cn = s.Ln((0, sg, 0))
                h2 = me or isl.get(nm)
                if h2 is not None:
                    s.quad([cap[i, e], cap[j, e], va[j, e], vb[i, e]], [cn, cn, nrm[i], nrm[i]], h2)
                h3 = host or isl.get(nm)
                if h3 is not None:
                    s.tri([cap[i, e], va[i, e], vb[i, e]], [cn, nrm[i - 1], nrm[i]], h3)
        for e, (y, sg, yin, nm) in enumerate(ends):
            me = isl.get(nm)
            if me is None:
                continue
            cn = s.Ln((0, sg, 0))
            for i in range(1, n - 1):
                s.tri([cap[0, e], cap[i, e], cap[i + 1, e]], [cn] * 3, me)
        return isl

    def cbox(s, key, lo, hi, b=0.002, **kw):
        """Avfaset boks. Flatenavn: +x -x +y -y +z -z (i gjeldende ramme)."""
        prof = [(lo[0], lo[2]), (hi[0], lo[2]), (hi[0], hi[2]), (lo[0], hi[2])]
        return s.cprism(key, prof, lo[1], hi[1], b, names=['-z', '+x', '+z', '-x'], **kw)

    # ---- sylinder / kjegle mellom to punkter (i gjeldende ramme)
    def cyl(s, key, c0, c1, r, seg=12, kind='paint', dens=1.0, caps=(True, True), r1=None, slot=None):
        c0, c1 = s.L(c0), s.L(c1)
        r1 = r if r1 is None else r1
        if s.lod > 0:
            seg = max(6, seg // 2)
        a = unit(c1 - c0)
        e1 = unit(np.cross(a, v3(0, 0, 1) if abs(a[2]) < 0.9 else v3(1, 0, 0)))
        e2 = np.cross(a, e1)
        ln = float(np.linalg.norm(c1 - c0))
        w = 2 * math.pi * max(r, r1)
        isl = Island(key + '.side', c0, e1, a, e2, w, ln, kind, dens, slot or s.main_slot, s.cur, cyl=(c0, a))
        if key + '.side' in s.isl:
            raise KeyError('island twice: ' + key)
        s.isl[key + '.side'] = isl
        ring = []
        for k in range(seg + 1):
            t = 2 * math.pi * k / seg
            d = math.cos(t) * e1 + math.sin(t) * e2
            ring.append((c0 + d * r, c1 + d * r1, d, w * k / seg))
        for k in range(seg):
            p0, q0, d0, u0 = ring[k]
            p1, q1, d1, u1 = ring[k + 1]
            s.quad([p0, p1, q1, q0], [d0, d1, d1, d0], isl, UV=[(u0, 0), (u1, 0), (u1, ln), (u0, ln)])
        for (on, c, rr, nn, nm) in ((caps[0], c0, r, -a, '.c0'), (caps[1], c1, r1, a, '.c1')):
            if not on or rr <= 0:
                continue
            pts = [c + (math.cos(2 * math.pi * k / seg) * e1 + math.sin(2 * math.pi * k / seg) * e2) * rr for k in range(seg)]
            ci = s.island(key + nm, pts, nn, kind, dens, slot)
            for k in range(1, seg - 1):
                s.tri([pts[0], pts[k], pts[k + 1]], [nn] * 3, ci)
        return isl

    # ---- flat firkant med egen oey (hjoerner i gjeldende ramme, normal oppgis)
    def plane(s, key, pts, n, kind, dens=1.0, slot=None):
        pts = [s.L(p) for p in pts]
        n = s.Ln(n)
        isl = s.island(key, pts, n, kind, dens, slot)
        s.quad(pts, [n] * 4, isl)
        return isl

    # ---- pute (ispose): to buede flater over et rektangel i gjeldende ramme, lokal z opp.
    # share: oeyene fra en tidligere pose (samme trykk paa alle posene; UV-ene ligger da med vilje oppaa hverandre)
    def pillow(s, key, size, kind='bag', dens=1.0, seed=1, nx=10, ny=8, sag=0.6, share=None):
        if s.lod > 0:
            nx, ny = max(3, nx // 2), max(3, ny // 2)
        lx, ly, lz = size
        rng = np.random.RandomState(seed)
        lump = rng.rand(ny + 1, nx + 1) * 0.45 + 0.70
        out, grids = {}, {}
        rim = 0.004                                  # sveisekanten har tykkelse: flatene ligger aldri oppaa hverandre
        for sign, nm in ((1, 'top'), (-1, 'bot')):
            g = np.zeros((ny + 1, nx + 1, 3))
            uvm = np.zeros((ny + 1, nx + 1, 2))
            for j in range(ny + 1):
                for i in range(nx + 1):
                    a, b = -1 + 2 * i / nx, -1 + 2 * j / ny
                    hz = (1 - abs(a) ** 3) ** 0.55 * (1 - abs(b) ** 3) ** 0.55
                    z = sign * (rim + lz / 2 * hz * lump[j, i] * (1.0 if sign > 0 else sag))
                    g[j, i] = s.L((a * lx / 2, b * ly / 2, z))
                    uvm[j, i] = ((a * sign * 0.96 + 1) * lx / 2, (b * 0.96 + 1) * ly / 2)      # ytterste 2 % av oeya er kantstripa
            nn = np.zeros_like(g)
            for j in range(ny + 1):
                for i in range(nx + 1):
                    du = g[j, min(i + 1, nx)] - g[j, max(i - 1, 0)]
                    dv = g[min(j + 1, ny), i] - g[max(j - 1, 0), i]
                    c = np.cross(du, dv) * sign
                    nn[j, i] = unit(c) if np.linalg.norm(c) > 1e-12 else s.Ln((0, 0, sign))
            if share is not None:
                isl = share[nm]
            else:
                flat = [s.L((-lx / 2, -ly / 2, 0)), s.L((lx / 2, -ly / 2, 0)), s.L((lx / 2, ly / 2, 0)), s.L((-lx / 2, ly / 2, 0))]
                isl = s.island(key + '.' + nm, flat, s.Ln((0, 0, sign)), kind, dens)
                isl.w, isl.h = lx, ly
            out[nm] = isl
            grids[nm] = (g, uvm)
            for j in range(ny):
                for i in range(nx):
                    s.quad([g[j, i], g[j, i + 1], g[j + 1, i + 1], g[j + 1, i]], [nn[j, i], nn[j, i + 1], nn[j + 1, i + 1], nn[j + 1, i]], isl,
                           UV=[tuple(uvm[j, i]), tuple(uvm[j, i + 1]), tuple(uvm[j + 1, i + 1]), tuple(uvm[j + 1, i])])
        # kanten rundt: lukker glipen mellom over- og underflaten
        (gt, ut), (gb, _) = grids['top'], grids['bot']
        ring = [(0, i) for i in range(nx + 1)] + [(j, nx) for j in range(1, ny + 1)] + [(ny, i) for i in range(nx - 1, -1, -1)] + [(j, 0) for j in range(ny - 1, 0, -1)]
        c0 = s.L((0, 0, 0))
        for q in range(len(ring)):
            a, b = ring[q], ring[(q + 1) % len(ring)]
            na, nb = unit(gt[a] - c0), unit(gt[b] - c0)
            oa = ((ut[a][0] - lx / 2) / 0.96 + lx / 2, (ut[a][1] - ly / 2) / 0.96 + ly / 2)
            ob = ((ut[b][0] - lx / 2) / 0.96 + lx / 2, (ut[b][1] - ly / 2) / 0.96 + ly / 2)
            s.quad([gt[a], gt[b], gb[b], gb[a]], [na, nb, nb, na], out['top'], UV=[tuple(ut[a]), tuple(ut[b]), ob, oa])
        return out

    # ---- pakking
    def pack(s, tex=2048, target=512.0, pad=4):
        isls = sorted(s.isl.values(), key=lambda i: (-i.h * i.dens, i.key))

        def attempt(D):
            # himmellinje i kolonner paa 4 px: hver oey legges der den kommer lavest
            q = 4
            sky = np.zeros(tex // q, np.int64)
            out = []
            for i in isls:
                pw, ph = max(2, int(math.ceil(i.w * D * i.dens))), max(2, int(math.ceil(i.h * D * i.dens)))
                wc = int(math.ceil((pw + 2 * pad) / q))
                if wc > len(sky):
                    return None
                m = np.lib.stride_tricks.sliding_window_view(sky, wc).max(1)
                j = int(np.argmin(m))
                y = int(m[j])
                if y + ph + 2 * pad > tex:
                    return None
                sky[j:j + wc] = y + ph + 2 * pad
                out.append((i, j * q + pad, y + pad, pw, ph))
            return out
        lo, hi, best = 16.0, float(target), None
        got = attempt(hi)
        if got is None:
            for _ in range(24):
                mid = (lo + hi) / 2
                g = attempt(mid)
                if g is None:
                    hi = mid
                else:
                    lo, best = mid, g
            got, D = best, lo
        else:
            D = hi
        used = 0
        for (i, x, y, pw, ph) in got:
            i.px, i.py, i.pw, i.ph, i.ppm = x, y, pw, ph, D * i.dens
            used += pw * ph
        s.tex, s.D, s.fill = tex, D, used / float(tex * tex)
        return D

    def save_layout(s, path):
        import json
        json.dump(dict(tex=s.tex, D=s.D, fill=s.fill, isl={k: [i.px, i.py, i.pw, i.ph, i.ppm] for k, i in s.isl.items()}), open(path, 'w'))

    def load_layout(s, path):
        """Oeyrektanglene slik malerskriptet la dem. Pakkingen gjoeres ETT sted: avrunding i ulike numpy-utgaver
        (venv og Blender) ga ellers to ulike pakkinger og kart som ikke passet til UV-ene."""
        import json
        d = json.load(open(path))
        if set(d['isl']) != set(s.isl):
            raise RuntimeError('layout.json passer ikke til spesifikasjonen: mal kartene paa nytt (paint_*.py)')
        for k, i in s.isl.items():
            i.px, i.py, i.pw, i.ph, i.ppm = d['isl'][k]
        s.tex, s.D, s.fill = d['tex'], d['D'], d['fill']

    def adopt(s, other):
        """LOD1 tar oeyrektanglene fra LOD0 (samme noekler, samme kart)."""
        for k, i in s.isl.items():
            o = other.isl[k]
            i.px, i.py, i.pw, i.ph, i.ppm = o.px, o.py, o.pw, o.ph, o.ppm
        s.tex, s.D = other.tex, other.D

    # ---- ferdige data
    def data(s, name, slots):
        """-> V (n,3) lokalt til pivot, N (n,3), UV (n,2) atlas, F (m,3), slot-indeks per trekant. Hjoerner deles naar pos, normal og uv er like."""
        m = s.meshes[name]
        idx, V, N, UV, F, S = {}, [], [], [], [], []
        T = float(s.tex)
        for (P, Nn, isl, uvm) in m['tris']:
            f = []
            for p, n, (u, w) in zip(P, Nn, uvm):
                a = (isl.px + u * isl.ppm) / T
                b = 1.0 - (isl.py + isl.ph - w * isl.ppm) / T
                q = p - m['origin']
                k = (round(q[0], 5), round(q[1], 5), round(q[2], 5), round(n[0], 3), round(n[1], 3), round(n[2], 3), round(a, 5), round(b, 5))
                if k not in idx:
                    idx[k] = len(V)
                    V.append(q); N.append(n); UV.append((a, b))
                f.append(idx[k])
            if len(set(f)) == 3:
                F.append(f)
                S.append(slots.index(isl.slot))
        return np.array(V), np.array(N), np.array(UV), np.array(F, int), np.array(S, int)


# ====================================================================== kontroll
def uv_overlap(UV, F, res=1024):
    """Antall piksler i et res x res-raster som dekkes av mer enn en trekant (kant mot kant teller ikke: sentrumsproeve)."""
    cover = np.zeros((res, res), np.int32)
    for f in F:
        t = UV[f] * res
        x0, x1 = int(math.floor(t[:, 0].min())), int(math.ceil(t[:, 0].max()))
        y0, y1 = int(math.floor(t[:, 1].min())), int(math.ceil(t[:, 1].max()))
        x0, y0, x1, y1 = max(x0, 0), max(y0, 0), min(x1, res), min(y1, res)
        if x1 <= x0 or y1 <= y0:
            continue
        xs, ys = np.meshgrid(np.arange(x0, x1) + 0.5, np.arange(y0, y1) + 0.5)
        d = (t[1, 1] - t[2, 1]) * (t[0, 0] - t[2, 0]) + (t[2, 0] - t[1, 0]) * (t[0, 1] - t[2, 1])
        if abs(d) < 1e-9:
            continue
        a = ((t[1, 1] - t[2, 1]) * (xs - t[2, 0]) + (t[2, 0] - t[1, 0]) * (ys - t[2, 1])) / d
        b = ((t[2, 1] - t[0, 1]) * (xs - t[2, 0]) + (t[0, 0] - t[2, 0]) * (ys - t[2, 1])) / d
        e = 1e-4
        cover[y0:y1, x0:x1] += ((a > e) & (b > e) & (1 - a - b > e))
    return int((cover > 1).sum()), float((cover > 0).mean())


BANNED = ('dale', 'grey', 'jeep', 'ford', 'colour', 'silhouette', 'alien', 'ufo', 'saucer', 'abduct', 'cable', 'thermos')


def text_ok(t):
    low = t.lower()
    bad = [w for w in BANNED if w in low]
    if '47' in ''.join(ch for ch in t if not ch.isspace()):
        bad.append('47')
    return bad


def coplanar_pairs(kit, name):
    """Trekantpar i samme plan med samme normal som ligger oppaa hverandre (z-kamp). -> liste av (oey, oey)."""
    groups = {}
    for (P, N, isl, uvm) in kit.meshes[name]['tris']:
        P = np.array(P)
        g = np.cross(P[1] - P[0], P[2] - P[0])
        a = np.linalg.norm(g)
        if a < 1e-10:
            continue
        g = g / a
        groups.setdefault((round(g[0], 2), round(g[1], 2), round(g[2], 2), round(float(g @ P[0]), 3)), []).append((P, g, isl.key))
    out = set()

    def inside(p, T, g):
        s = [np.cross(T[(i + 1) % 3] - T[i], p - T[i]) @ g for i in range(3)]
        return min(s) > 1e-9
    for lst in groups.values():
        if len(lst) < 2:
            continue
        for i in range(len(lst)):
            for j in range(i + 1, len(lst)):
                A, g, ka = lst[i]
                B, _, kb = lst[j]
                if ka == kb:
                    continue
                if (A.max(0) < B.min(0) - 1e-6).any() or (B.max(0) < A.min(0) - 1e-6).any():
                    continue
                if inside(A.mean(0), B, g) or inside(B.mean(0), A, g):
                    out.add(tuple(sorted((ka, kb))))
    return sorted(out)
