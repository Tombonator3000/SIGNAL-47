"""sfkit: felles geometri-, UV- og pakkekode for storefront og neon_signs (8. des 2026). Eget arbeid.

Ren Python + numpy (ingen bpy). Spesifikasjonen bygger deler (Part) av profiler, roer og plan, og
hver flate peker paa en oey (Island) i et atlas. Atlaset pakkes til slutt, og alt skrives som JSON
som Blender-delen (lift2_blender.py) leser. Samme fil ligger i lift/storefront/ og lift/neon_signs/.

Arbeidsrom W (meter): x = byens x (ut paa forplassen), y = minus byens z, z = hoeyde (byens y).
Det er Blender-aksene til de andre settene: import_recipe gir UE-lokal (x, -y, z) * 100.
"""
import json
import math
import numpy as np

BANNED = ('dale', 'grey', 'jeep', 'ford', 'colour', 'silhouette', 'alien', 'ufo', 'saucer', 'abduct', 'cable', 'thermos')
SAID = []


def say(t):
    """Hver tekst som males meldes her; kontrollen stopper paa forbudte ord og sifrene 47."""
    low = t.lower()
    bad = [w for w in BANNED if w in low]
    if '47' in ''.join(ch for ch in t if ch.isdigit() or ch.isalpha()):
        bad.append('47')
    if bad:
        raise ValueError('forbudt tekst %r: %s' % (t, bad))
    SAID.append(t)
    return t


def v3(*a):
    return np.array(a, float)


def unit(a):
    a = np.asarray(a, float)
    n = np.linalg.norm(a)
    return a / n if n > 1e-12 else a


def tw(x, h, z):
    """By-koordinat (x, hoeyde, z) -> arbeidsrom W."""
    return np.array([x, -z, h], float)


def three(w):
    """Arbeidsrom W -> tre-verden (X = 8000 + x, Y = hoeyde, Z)."""
    return [round(8000.0 + float(w[0]), 4), round(float(w[2]), 4), round(-float(w[1]), 4)]


class Island:
    def __init__(s, name, wm, hm, kind, dens, meta):
        s.name, s.wm, s.hm, s.kind, s.meta = name, wm, hm, kind, meta
        s.w, s.h = max(4, int(round(wm * dens))), max(4, int(round(hm * dens)))
        s.x = s.y = None
        s.bands = None
        s.axis = None


class Atlas:
    def __init__(s, name, W, H, dens, pad=4):
        s.name, s.W, s.H, s.dens, s.pad = name, W, H, dens, pad
        s.isl = {}
        s.fixed = []

    def get(s, name, wm=None, hm=None, kind='plain', dens=None, **meta):
        if name in s.isl:
            return s.isl[name]
        i = Island(name, wm, hm, kind, dens or s.dens, meta)
        s.isl[name] = i
        return i

    def place(s, name, x, y, w, h, wm, hm, kind='plain', **meta):
        i = Island(name, wm, hm, kind, 1.0, meta)
        i.x, i.y, i.w, i.h = x, y, w, h
        s.isl[name] = i
        s.fixed.append(i)
        return i

    def pack(s):
        free = [i for i in s.isl.values() if i not in s.fixed]
        free.sort(key=lambda i: (-i.h, -i.w))
        y0 = max([i.y + i.h for i in s.fixed], default=0)
        y0 += s.pad if y0 else 0
        x, y, rowh = s.pad, y0 + s.pad, 0
        for i in free:
            if i.w + 2 * s.pad > s.W:
                raise ValueError('oey %s er bredere enn atlaset (%d px)' % (i.name, i.w))
            if x + i.w + s.pad > s.W:
                x, y, rowh = s.pad, y + rowh + s.pad, 0
            i.x, i.y = x, y
            x += i.w + s.pad
            rowh = max(rowh, i.h)
        used = y + rowh + s.pad
        if used > s.H:
            raise ValueError('atlas %s fullt: trenger %d av %d rader' % (s.name, used, s.H))
        s.fill = sum(i.w * i.h for i in s.isl.values()) / float(s.W * s.H)
        return used

    def uv(s, isl, a, b):
        return ((isl.x + a * isl.w) / s.W, 1.0 - (isl.y + (1.0 - b) * isl.h) / s.H)

    def layout(s):
        return {n: dict(x=i.x, y=i.y, w=i.w, h=i.h, wm=i.wm, hm=i.hm, kind=i.kind) for n, i in s.isl.items()}


class Part:
    """Ett mesh. origin er pivot i W; alle punkter gis i W og lagres relativt til origin."""

    def __init__(s, name, origin, slots, atlases):
        s.name, s.origin, s.slots, s.at = name, np.asarray(origin, float), list(slots), atlases
        s.v, s.f, s.fs, s.fsm, s.uv = [], [], [], [], []
        s.ucx = []
        s.notes = {}

    def poly(s, pts, uvs, slot, smooth=False):
        b = len(s.v)
        for p in pts:
            s.v.append(np.asarray(p, float) - s.origin)
        s.f.append(list(range(b, b + len(pts))))
        s.fs.append(s.slots.index(slot))
        s.fsm.append(bool(smooth))
        s.uv.append(list(uvs))

    def shared(s, verts, faces, uvs, slot, smooth=True):
        b = len(s.v)
        for p in verts:
            s.v.append(np.asarray(p, float) - s.origin)
        for f, u in zip(faces, uvs):
            s.f.append([b + i for i in f])
            s.fs.append(s.slots.index(slot))
            s.fsm.append(bool(smooth))
            s.uv.append(list(u))

    def tris(s):
        return sum(len(f) - 2 for f in s.f)

    def bounds(s):
        a = np.array(s.v)
        return a.min(0), a.max(0)

    def dump(s, atlas_of_slot):
        uvs = []
        for f, sl, us in zip(s.f, s.fs, s.uv):
            A = atlas_of_slot.get(s.slots[sl])
            for u in us:
                if u is None or A is None:
                    uvs.append([0.5, 0.5])
                else:
                    uvs.append(list(A.uv(u[0], u[1], u[2])))
        lo, hi = s.bounds()
        return dict(name=s.name, origin=s.origin.tolist(), slots=s.slots, verts=np.round(np.array(s.v), 5).tolist(), faces=s.f, face_slot=s.fs, face_smooth=s.fsm,
                    uvs=np.round(np.array(uvs), 6).tolist(), tris=s.tris(), bounds_local_m=[np.round(lo, 4).tolist(), np.round(hi, 4).tolist()], ucx=s.ucx, notes=s.notes)


# ------------------------------------------------------------------ primitiver
def extrude(P, prof, o, U, A, B, L, isl, slot, caps=(True, True), closed=True, tags=None, u0=0.0, u1=1.0, v0=0.0, v1=1.0, smooth=False):
    """Profil (a, b) i planet (A, B), trukket L langs U fra o. A x B = U og profilen mot klokka gir normaler ut.
    UV: u langs lengden, v rundt omkretsen. Oeya faar baand (v0, v1, normal, merke) fra foerste bruk."""
    o, U, A, B = (np.asarray(k, float) for k in (o, U, A, B))
    n = len(prof)
    pts = [o + A * a + B * b for a, b in prof]
    seg = list(range(n if closed else n - 1))
    ln = [math.hypot(prof[(i + 1) % n][0] - prof[i][0], prof[(i + 1) % n][1] - prof[i][1]) for i in seg]
    tot = sum(ln)
    acc = 0.0
    bands = []
    for k, i in enumerate(seg):
        j = (i + 1) % n
        va, vb = v0 + (v1 - v0) * acc / tot, v0 + (v1 - v0) * (acc + ln[k]) / tot
        acc += ln[k]
        e = np.array([prof[j][0] - prof[i][0], prof[j][1] - prof[i][1]])
        nrm = unit(A * e[1] - B * e[0])
        bands.append((va, vb, nrm.tolist(), (tags[k] if tags else '')))
        P.poly([pts[i], pts[j], pts[j] + U * L, pts[i] + U * L], [(isl, u0, va), (isl, u0, vb), (isl, u1, vb), (isl, u1, va)], slot, smooth)
    if isl is not None and isl.bands is None:
        isl.bands, isl.axis = bands, U.tolist()
    if closed:
        vs = []
        acc = 0.0
        for k in range(n):
            vs.append(v0 + (v1 - v0) * acc / tot)
            acc += ln[k]
        if caps[0]:
            P.poly([pts[i] for i in reversed(range(n))], [(isl, u0 + 0.004, vs[i]) for i in reversed(range(n))], slot)
        if caps[1]:
            P.poly([pts[i] + U * L for i in range(n)], [(isl, u1 - 0.004, vs[i]) for i in range(n)], slot)


def rect(a0, a1, b0, b1, c=0.0):
    """Rektangelprofil mot klokka, med avfasing c."""
    if c <= 0:
        return [(a0, b0), (a1, b0), (a1, b1), (a0, b1)]
    return [(a0 + c, b0), (a1 - c, b0), (a1, b0 + c), (a1, b1 - c), (a1 - c, b1), (a0 + c, b1), (a0, b1 - c), (a0, b0 + c)]


AX = {'x': (v3(1, 0, 0), v3(0, 1, 0), v3(0, 0, 1)), 'y': (v3(0, 1, 0), v3(0, 0, 1), v3(1, 0, 0)), 'z': (v3(0, 0, 1), v3(1, 0, 0), v3(0, 1, 0))}


def box(P, lo, hi, isl, slot, axis=None, c=0.0, caps=(True, True), **kw):
    """Akseparallell boks som profil langs en akse (lengste om ikke oppgitt)."""
    lo, hi = np.minimum(lo, hi), np.maximum(lo, hi)
    d = hi - lo
    if axis is None:
        axis = 'xyz'[int(np.argmax(d))]
    U, A, B = AX[axis]
    L = float(d @ U)
    a, b = float(d @ A), float(d @ B)
    extrude(P, rect(0, a, 0, b, min(c, a / 3, b / 3)), lo, U, A, B, L, isl, slot, caps=caps, **kw)


def quad(P, c, R, Up, w, h, isl, slot, back=None, backslot=None, flip_u=False):
    """Plan flate med senter c, R mot betrakterens hoeyre, Up opp; normal = R x Up. back: oey for baksiden."""
    c, R, Up = np.asarray(c, float), unit(R), unit(Up)
    p = [c - R * w / 2 - Up * h / 2, c + R * w / 2 - Up * h / 2, c + R * w / 2 + Up * h / 2, c - R * w / 2 + Up * h / 2]
    us = [(isl, 0, 0), (isl, 1, 0), (isl, 1, 1), (isl, 0, 1)]
    if flip_u:
        us = [(isl, 1, 0), (isl, 0, 0), (isl, 0, 1), (isl, 1, 1)]
    P.poly(p, us, slot)
    if back is not None:
        o = np.cross(R, Up) * 0.0005        # baksiden ligger en halv millimeter bak, saa de to flatene ikke kjemper
        P.poly([p[1] - o, p[0] - o, p[3] - o, p[2] - o], [(back, 0, 0), (back, 1, 0), (back, 1, 1), (back, 0, 1)], backslot or slot)


def fillet(pts, r, step=30.0, closed=False):
    """Runder hjoernene i en polylinje med radius r (begrenset av halve nabosegmentet)."""
    pts = [np.asarray(p, float) for p in pts]
    n = len(pts)
    out = []
    rng = range(n) if closed else range(1, n - 1)
    if not closed:
        out.append(pts[0])
    for i in rng:
        p0, p1, p2 = pts[(i - 1) % n], pts[i], pts[(i + 1) % n]
        a, b = p0 - p1, p2 - p1
        la, lb = np.linalg.norm(a), np.linalg.norm(b)
        if la < 1e-9 or lb < 1e-9:
            out.append(p1)
            continue
        a, b = a / la, b / lb
        cosang = float(np.clip(a @ b, -1, 1))
        ang = math.acos(cosang)
        turn = math.pi - ang
        if turn < math.radians(8) or r <= 0:
            out.append(p1)
            continue
        t = r / math.tan(ang / 2)
        t = min(t, la * 0.5, lb * 0.5)
        rr = t * math.tan(ang / 2)
        bis = unit(a + b)
        cen = p1 + bis * (rr / math.sin(ang / 2))
        s0, s1 = p1 + a * t, p1 + b * t
        k = max(1, int(math.ceil(math.degrees(turn) / step)))
        e0, e1 = s0 - cen, s1 - cen
        ax = unit(np.cross(e0, e1))
        for j in range(k + 1):
            th = turn * j / k
            e = e0 * math.cos(th) + np.cross(ax, e0) * math.sin(th)
            out.append(cen + e)
    if not closed:
        out.append(pts[-1])
    # fjern sammenfallende punkter
    res = [out[0]]
    for p in out[1:]:
        if np.linalg.norm(p - res[-1]) > 1e-5:
            res.append(p)
    if closed and np.linalg.norm(res[0] - res[-1]) < 1e-5:
        res.pop()
    return res


def tube(P, pts, r, sides, slot, isl=None, closed=False, caps=(True, True), smooth=True, r1=None, phase=0.0):
    """Roer langs en polylinje (parallelltransportert ramme). isl None: UV i ett punkt (ensfarget materiale)."""
    pts = [np.asarray(p, float) for p in pts]
    n = len(pts)
    if n < 2:
        return
    tans = []
    for i in range(n):
        if closed:
            t = unit(pts[(i + 1) % n] - pts[i]) + unit(pts[i] - pts[(i - 1) % n])
        elif i == 0:
            t = pts[1] - pts[0]
        elif i == n - 1:
            t = pts[-1] - pts[-2]
        else:
            t = unit(pts[i + 1] - pts[i]) + unit(pts[i] - pts[i - 1])
        tans.append(unit(t))
    ref = v3(1, 0, 0) if abs(tans[0][0]) < 0.9 else v3(0, 0, 1)
    nrm = unit(np.cross(tans[0], ref))
    verts, rings = [], []
    ln = [0.0]
    for i in range(1, n):
        ln.append(ln[-1] + float(np.linalg.norm(pts[i] - pts[i - 1])))
    tot = ln[-1] + (float(np.linalg.norm(pts[0] - pts[-1])) if closed else 0.0)
    for i in range(n):
        if i:
            ax = np.cross(tans[i - 1], tans[i])
            s = np.linalg.norm(ax)
            if s > 1e-9:
                ax = ax / s
                th = math.atan2(s, float(tans[i - 1] @ tans[i]))
                nrm = nrm * math.cos(th) + np.cross(ax, nrm) * math.sin(th) + ax * (ax @ nrm) * (1 - math.cos(th))
            nrm = unit(nrm - tans[i] * (nrm @ tans[i]))
        bn = np.cross(tans[i], nrm)
        rad = r if r1 is None else r + (r1 - r) * (ln[i] / max(ln[-1], 1e-9))
        # miter: skaler ringen i knekk saa roeret holder tykkelsen
        rings.append(len(verts))
        for k in range(sides):
            a = phase + 2 * math.pi * k / sides
            verts.append(pts[i] + (nrm * math.cos(a) + bn * math.sin(a)) * rad)
    faces, uvs = [], []
    m = n if closed else n - 1
    for i in range(m):
        j = (i + 1) % n
        ua, ub = ln[i] / max(tot, 1e-9), (ln[j] if j else tot) / max(tot, 1e-9)
        for k in range(sides):
            k2 = (k + 1) % sides
            faces.append([rings[i] + k, rings[i] + k2, rings[j] + k2, rings[j] + k])
            if isl is None:
                uvs.append([None] * 4)
            else:
                va, vb = k / sides, (k + 1) / sides
                uvs.append([(isl, ua, va), (isl, ua, vb), (isl, ub, vb), (isl, ub, va)])
    P.shared(verts, faces, uvs, slot, smooth)
    if not closed:
        if caps[0]:
            P.poly([verts[rings[0] + k] for k in reversed(range(sides))], [None if isl is None else (isl, 0.01, 0.5)] * sides, slot)
        if caps[1]:
            P.poly([verts[rings[-1] + k] for k in range(sides)], [None if isl is None else (isl, 0.99, 0.5)] * sides, slot)


def lathe(P, prof, cen, axis, sides, isl, slot, smooth=True, cap0=False, cap1=False, arc=(0.0, 1.0)):
    """Dreid form: prof = [(radius, hoeyde langs axis)]. UV: u rundt, v langs profilen."""
    cen, axis = np.asarray(cen, float), unit(axis)
    ref = v3(0, 0, 1) if abs(axis[2]) < 0.9 else v3(0, 1, 0)
    A = unit(np.cross(ref, axis))
    B = np.cross(axis, A)
    full = arc == (0.0, 1.0)
    cols = sides if full else sides + 1
    verts, faces, uvs = [], [], []
    ln = [0.0]
    for i in range(1, len(prof)):
        ln.append(ln[-1] + math.hypot(prof[i][0] - prof[i - 1][0], prof[i][1] - prof[i - 1][1]))
    for (rad, h) in prof:
        for k in range(cols):
            a = 2 * math.pi * (arc[0] + (arc[1] - arc[0]) * k / sides)
            verts.append(cen + axis * h + (A * math.cos(a) + B * math.sin(a)) * rad)
    for i in range(len(prof) - 1):
        va, vb = ln[i] / ln[-1], ln[i + 1] / ln[-1]
        for k in range(sides):
            k2 = (k + 1) % cols
            f = [i * cols + k, i * cols + k2, (i + 1) * cols + k2, (i + 1) * cols + k]
            faces.append(f)
            uvs.append([(isl, k / sides, va), (isl, (k + 1) / sides, va), (isl, (k + 1) / sides, vb), (isl, k / sides, vb)] if isl is not None else [None] * 4)
    P.shared(verts, faces, uvs, slot, smooth)
    if cap0:
        P.poly([verts[k] for k in reversed(range(cols))], [None if isl is None else (isl, 0.5, 0.02)] * cols, slot)
    if cap1:
        b = (len(prof) - 1) * cols
        P.poly([verts[b + k] for k in range(cols)], [None if isl is None else (isl, 0.5, 0.98)] * cols, slot)


def disc(P, cen, R, Up, rad, sides, isl, slot, back=None):
    """Rund, plan skive med plan UV over hele oeya. Normal = R x Up."""
    cen, R, Up = np.asarray(cen, float), unit(R), unit(Up)
    pts, us, ub = [], [], []
    for k in range(sides):
        a = 2 * math.pi * k / sides
        pts.append(cen + (R * math.cos(a) + Up * math.sin(a)) * rad)
        us.append((isl, 0.5 + 0.5 * math.cos(a), 0.5 + 0.5 * math.sin(a)))
        if back is not None:
            ub.append((back, 0.5 - 0.5 * math.cos(a), 0.5 + 0.5 * math.sin(a)))
    P.poly(pts, us, slot)
    if back is not None:
        P.poly(list(reversed(pts)), list(reversed(ub)), slot)


def write(path, name, parts0, parts1, atlases, atlas_of_slot, extra=None):
    out = dict(name=name, lod0=[p.dump(atlas_of_slot) for p in parts0], lod1=[p.dump(atlas_of_slot) for p in parts1],
               atlases={a.name: dict(W=a.W, H=a.H, fill=round(a.fill, 3), dens=a.dens, islands=a.layout()) for a in atlases}, said=SAID)
    out.update(extra or {})
    import os
    with open(path + '.tmp', 'w') as fh:
        json.dump(out, fh)
    os.replace(path + '.tmp', path)      # hel fil eller ingen: Blender-delen kan starte naar som helst
    return out
