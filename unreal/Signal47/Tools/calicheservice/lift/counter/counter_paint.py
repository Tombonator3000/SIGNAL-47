# Maler teksturene til kassedisken og godterireolen rett i UV-rommet (numpy), kart for kart.
# Alt er prosedyralt og eget arbeid; ingen fotokilder. Fast seed. Kjores fra build_counter.py i Blender
# eller alene:  python paint_counter.py UTMAPPE   (krever numpy; leser UTMAPPE/ao_*.npy hvis de finnes)
import math, os, struct, sys, zlib
import numpy as np
import counter_geo as CG

F32 = np.float32


def write_png(path, a):
    a = np.ascontiguousarray(a[::-1])                 # rad 0 i fila er toppen; atlaset har v oppover
    h, w = a.shape[:2]
    ch = 1 if a.ndim == 2 else a.shape[2]
    raw = np.concatenate([np.zeros((h, 1), np.uint8), a.reshape(h, w * ch)], axis=1).tobytes()
    def chunk(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, {1: 0, 3: 2}[ch], 0, 0, 0)) + chunk(b'IDAT', zlib.compress(raw, 4)) + chunk(b'IEND', b''))


def hsh(ix, iy, seed):
    h = (ix.astype(np.uint32) * np.uint32(374761393)) ^ (iy.astype(np.uint32) * np.uint32(668265263)) ^ np.uint32((seed * 2246822519) & 0xffffffff)
    h = (h ^ (h >> np.uint32(13))) * np.uint32(1274126177)
    h = h ^ (h >> np.uint32(16))
    return (h & np.uint32(0xffffff)).astype(F32) / F32(0xffffff)


def vnoise(x, y, seed):
    xi, yi = np.floor(x), np.floor(y)
    fx, fy = (x - xi).astype(F32), (y - yi).astype(F32)
    fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
    xi, yi = xi.astype(np.int64), yi.astype(np.int64)
    a, b, c, d = hsh(xi, yi, seed), hsh(xi + 1, yi, seed), hsh(xi, yi + 1, seed), hsh(xi + 1, yi + 1, seed)
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy


def fbm(x, y, seed, octv=4):
    s, amp, tot = 0, 1.0, 0.0
    for o in range(octv):
        s = s + amp * vnoise(x * 2 ** o, y * 2 ** o, seed + 17 * o)
        tot += amp
        amp *= 0.5
    return s / tot


def sstep(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    t = np.asarray(t, F32)
    if np.ndim(a) == 1 or (np.ndim(a) == 3) or np.ndim(b) == 1:
        t = t[..., None]
    return a * (1 - t) + b * t


def col(*c): return np.array(c, F32)


def strokes(shape, rng, n, lmin, lmax, wid, ang, spread, weight=None):
    """Tynne streker (riper, skrubb) som maske. Lengder og bredde i piksler."""
    m = np.zeros(shape, F32)
    H, W = shape
    for _ in range(n):
        cx, cy = rng.uniform(0, W), rng.uniform(0, H)
        if weight is not None and rng.random() > weight[min(int(cy), H - 1), min(int(cx), W - 1)]:
            continue
        L, a = rng.uniform(lmin, lmax), ang + rng.normal(0, spread)
        dx, dy = math.cos(a) * L / 2, math.sin(a) * L / 2
        x0, x1 = int(max(0, cx - abs(dx) - wid - 2)), int(min(W, cx + abs(dx) + wid + 3))
        y0, y1 = int(max(0, cy - abs(dy) - wid - 2)), int(min(H, cy + abs(dy) + wid + 3))
        if x1 <= x0 or y1 <= y0:
            continue
        yy, xx = np.mgrid[y0:y1, x0:x1].astype(F32)
        t = np.clip(((xx - cx) * dx + (yy - cy) * dy) / (dx * dx + dy * dy + 1e-6), -1, 1)
        d = np.hypot(xx - cx - t * dx, yy - cy - t * dy)
        s = np.clip(1 - d / wid, 0, 1) * rng.uniform(0.4, 1.0) * (1 - 0.6 * np.abs(t) ** 3)
        m[y0:y1, x0:x1] = np.maximum(m[y0:y1, x0:x1], s)
    return m


# ------------------------------------------------------------------ materialer
def wood(g, c, seed, lo=(0.235, 0.115, 0.055), hi=(0.47, 0.275, 0.14), ring=260.0, stain=(0.70, 0.66, 0.66)):
    """Morkbeiset finer: are 2 til 4 mm, porer, lange katedralmonstre. g langs veden, c pa tvers (meter)."""
    warp = fbm(g * 0.9, c * 9.0, seed, 3) * 7.0 + fbm(g * 0.25, c * 2.0, seed + 5, 2) * 5.0
    r = c * ring + warp
    grain = 0.5 + 0.5 * np.sin(2 * math.pi * r)
    grain = grain ** 1.6
    streak = vnoise(g * 9.0, c * 1100.0, seed + 9)
    pores = sstep(0.80, 0.93, vnoise(g * 55.0, c * 1900.0, seed + 3))
    blot = fbm(g * 1.3, c * 7.0, seed + 21, 3)
    t = np.clip(0.50 * grain + 0.32 * streak + 0.35 * (blot - 0.5) + 0.12, 0, 1)
    bc = mix(col(*lo), col(*hi), t ** 1.25) * (1 - 0.35 * pores)[..., None] * col(*stain)
    rough = 0.36 + 0.10 * streak + 0.25 * pores
    h = (grain * 0.00003 - pores * 0.00008).astype(F32)
    return bc, rough.astype(F32), h


RAW = col(0.63, 0.47, 0.29)          # ubeiset tre der lakken er slitt bort
DUST = col(0.33, 0.29, 0.24)


def p_panel(ch, U, V, rng):
    g0 = ch.meta['g0']
    pid = np.floor((U - g0) / CG.PITCH)
    off = hsh(pid.astype(np.int64), pid.astype(np.int64) * 0 + 7, 11)
    bc, r, h = wood(V + off * 3.0, U + off * 0.7, 31)
    bc = bc * (0.74 + 0.5 * hsh(pid.astype(np.int64), pid.astype(np.int64) * 0 + 3, 5))[..., None]
    gd = np.abs((U - g0) - np.round((U - g0) / CG.PITCH) * CG.PITCH)
    gm = 1 - sstep(0.0018, 0.0042, gd)
    bc = bc * (1 - 0.72 * gm)[..., None]
    r = r + 0.3 * gm
    # spark og skrubb nederst (sko, handlekurver), stov i fugene, haender oppe ved lista
    low = 1 - sstep(0.12, 0.55, V)
    sc = ch.rect[2]
    scuff = strokes(U.shape, rng, int(260 * U.shape[1] / 3000), 0.03 * sc, 0.16 * sc, 0.0025 * sc, 0.0, 0.25, weight=np.clip(low * 1.2, 0.03, 1))
    wearn = sstep(0.52, 0.75, fbm(U * 2.2, V * 3.0, 44, 4) * (0.55 + 0.75 * low))
    bc = mix(bc, RAW * 0.9, 0.55 * scuff + 0.20 * wearn)
    bc = mix(bc, DUST, 0.45 * (1 - sstep(0.09, 0.22, V)) * (0.5 + 0.5 * gm) + 0.10 * low)
    r = np.clip(r + 0.25 * scuff + 0.18 * wearn + 0.2 * low * fbm(U * 8, V * 8, 3, 2), 0.2, 0.95)
    return bc, r, 0, h - scuff * 0.00006


def p_nosing(ch, U, V, rng):
    bc, r, h = wood(U, V + 0.37, 77, lo=(0.19, 0.095, 0.05), hi=(0.38, 0.215, 0.115))
    vmax = ch.b[3]
    top = sstep(vmax - 0.030, vmax - 0.018, V) * (1 - sstep(vmax - 0.006, vmax - 0.001, V))      # den avrundede overkanten
    key = ch.key
    hot = 0.0
    if key.startswith('nose_F1'):
        hot = np.exp(-((U - 3.57) / 0.9) ** 2)            # foran kassa: der varer og armer sliter
    elif key.startswith('nose_F3'):
        hot = 0.8 * np.exp(-((U - 2.95) / 0.8) ** 2)      # der betjenten star
    elif key.startswith('nose_F5'):
        hot = 0.6 * np.exp(-((U - 2.4) / 0.9) ** 2)
    elif key.startswith('nose_c'):
        hot = 0.9
    n = fbm(U * 5.0, V * 60.0, 91, 4)
    wear = sstep(0.50, 0.72, n * (0.62 + 0.75 * hot) + 0.25 * top) * (0.35 + 0.65 * top)
    bc = mix(bc, RAW, 0.85 * wear)
    r = r + 0.28 * wear - 0.10 * top * (1 - wear)          # blankpolert av hender der lakken sitter
    joint = sstep(vmax - 0.0022, vmax - 0.0004, V)         # skitt i fugen mot laminatet
    bc = mix(bc, col(0.07, 0.055, 0.04), 0.8 * joint)
    dents = sstep(0.83, 0.9, vnoise(U * 140, V * 140, 13)) * top
    return bc, np.clip(r + 0.3 * joint, 0.18, 0.95), 0, h - wear * 0.00008 - dents * 0.0003 - joint * 0.0004


def p_apron(ch, U, V, rng):
    bc, r, h = wood(U, V, 55, lo=(0.20, 0.10, 0.05), hi=(0.40, 0.23, 0.12))
    lowe = 1 - sstep(0.0, 0.012, V)
    bc = mix(bc, RAW, 0.5 * sstep(0.6, 0.8, fbm(U * 6, V * 40, 8, 3)) * lowe)
    return bc, r, 0, h


def p_bead(ch, U, V, rng):
    bc, r, h = wood(V, U, 63, lo=(0.20, 0.10, 0.05), hi=(0.40, 0.23, 0.12))
    w = sstep(0.42, 0.66, fbm(U * 90, V * 5, 4, 3) + 0.25 * (1 - sstep(0.2, 0.6, V)))
    return mix(bc, RAW, 0.8 * w), r + 0.25 * w, 0, h - w * 0.0001


def vinyl(U, V, rng, sc, toe=None):
    n = fbm(U * 30, V * 30, 12, 3)
    bc = np.ones(U.shape + (3,), F32) * col(0.055, 0.055, 0.06) * (0.8 + 0.5 * n)[..., None]
    scuff = strokes(U.shape, rng, int(220 * U.shape[1] / 3000) + 4, 0.02 * sc, 0.12 * sc, 0.002 * sc, 0.0, 0.2)
    bc = mix(bc, col(0.42, 0.40, 0.37), 0.5 * scuff)
    r = 0.50 + 0.2 * n + 0.25 * scuff
    if toe is not None:
        bc = mix(bc, DUST * 1.25, 0.7 * toe * (0.5 + 0.5 * fbm(U * 12, V * 90, 2, 3)))
        r = r + 0.3 * toe
    return bc, np.clip(r, 0.2, 0.95), 0, -scuff * 0.00005


def p_cove(ch, U, V, rng):
    return vinyl(U, V, rng, ch.rect[2], toe=1 - sstep(0.004, 0.022, V))


def p_kick(ch, U, V, rng):
    bc, r, m, h = vinyl(U, V, rng, ch.rect[2])
    return mix(bc, DUST, 0.35 * fbm(U * 3, V * 20, 6, 3)), r, m, h


def p_endcap(ch, U, V, rng):
    if ch.meta.get('base') == 'cove':
        return vinyl(U, V, rng, ch.rect[2])
    bc, r, h = wood(V * 0.2, U, 5)
    return bc * 0.8, r + 0.2, 0, h


def plywood(g, c, seed):
    bc, r, h = wood(g, c, seed, lo=(0.47, 0.35, 0.21), hi=(0.69, 0.56, 0.37), ring=120.0, stain=(0.9, 0.88, 0.86))
    return bc, r * 0 + 0.72, h


def p_ply(ch, U, V, rng):
    bc, r, h = plywood(U, V, 100 + (hash(ch.key) % 50 if False else len(ch.key)))
    side = ch.meta.get('side')
    grime = fbm(U * 5, V * 5, 23 + len(ch.key), 4)
    bc = mix(bc, col(0.25, 0.20, 0.15), 0.45 * sstep(0.35, 0.8, grime))
    if side in ('floor', 'shelf'):
        ring = np.abs(np.hypot(U - 0.5 * (ch.b[0] + ch.b[1]) - 0.11, V - 0.12) - 0.045)
        bc = mix(bc, col(0.22, 0.15, 0.09), 0.45 * (1 - sstep(0.002, 0.006, ring)))
        bc = mix(bc, DUST * 1.3, 0.35 * sstep(0.3, 0.7, fbm(U * 9, V * 9, 71, 3)))
    return bc, r, 0, h


def p_plyedge(ch, U, V, rng):
    z = (V - ch.b[2]) / 0.018
    lam = 0.5 + 0.5 * np.sin(2 * math.pi * (z * 3.5 + 0.2 * vnoise(U * 30, V * 0, 4)))
    bc = mix(col(0.36, 0.25, 0.14), col(0.66, 0.53, 0.34), lam)
    bc = mix(bc, col(0.2, 0.15, 0.1), 0.4 * sstep(0.5, 0.8, fbm(U * 12, V * 100, 6, 3)))
    return bc, 0.75, 0, lam * 0.00008


def p_frame(ch, U, V, rng):
    bc, r, h = wood(U, V + 1.3, 140, lo=(0.21, 0.105, 0.05), hi=(0.42, 0.24, 0.125))
    m = np.zeros(U.shape, F32)
    sc = ch.rect[2]
    doors = 0
    for typ, a0, a1, z0, z1 in ch.meta['regions']:
        ix0, ix1 = np.searchsorted(U[0], a0), np.searchsorted(U[0], a1)
        iy0, iy1 = np.searchsorted(V[:, 0], z0), np.searchsorted(V[:, 0], z1)
        if typ in ('door', 'blind', 'opening'):
            ix0, ix1, iy0, iy1 = max(ix0 - 1, 0), ix1 + 1, max(iy0 - 1, 0), iy1 + 1
        sl = (slice(iy0, iy1), slice(ix0, ix1))
        u, v = U[sl], V[sl]
        if u.size == 0:
            continue
        if typ == 'stile':
            b2, r2, h2 = wood(v, u + a0 * 3.1, 150, lo=(0.21, 0.105, 0.05), hi=(0.42, 0.24, 0.125))
            e = np.minimum(u - a0, a1 - u)
            b2 = mix(b2, RAW, 0.55 * (1 - sstep(0.0, 0.004, e)) * sstep(0.35, 0.6, fbm(u * 0 + a0, v * 9, 7, 3)))
            bc[sl], r[sl], h[sl] = b2, r2, h2
        elif typ == 'rail':
            e = np.minimum(v - z0, z1 - v)
            hands = np.exp(-((v - 0.89) / 0.03) ** 2) if z1 > 0.9 else 0
            bc[sl] = mix(bc[sl], RAW, 0.45 * (1 - sstep(0.0, 0.004, e)) * sstep(0.4, 0.62, fbm(u * 7, v * 0 + z0, 9, 3)) + 0.25 * hands * sstep(0.45, 0.7, fbm(u * 3, v * 30, 19, 3)))
            if z0 < 0.1:
                bc[sl] = mix(bc[sl], DUST, 0.35)
        elif typ == 'blind':
            b2, r2, h2 = wood(v, u, 160, lo=(0.25, 0.13, 0.065), hi=(0.46, 0.27, 0.14), ring=150.0)
            bc[sl], r[sl], h[sl] = b2, r2, h2
        elif typ == 'gap':
            bc[sl], r[sl] = 0.025, 0.9
        elif typ == 'track':
            br = vnoise(u * 400, v * 0 + z0 * 50, 2)
            bc[sl] = mix(col(0.62, 0.62, 0.60) * (0.85 + 0.2 * br)[..., None], col(0.12, 0.10, 0.08), 0.5 * sstep(0.45, 0.8, fbm(u * 20, v * 200, 5, 3)))
            r[sl], m[sl], h[sl] = 0.42, 1.0, 0
        elif typ == 'door':
            mo = fbm(u * 40, v * 40, 33, 4)
            b2 = np.ones(u.shape + (3,), F32) * col(0.34, 0.225, 0.135) * (0.86 + 0.28 * mo)[..., None]
            ca = a0 + 0.07 if doors == 0 else a1 - 0.07
            hand = np.exp(-(((u - ca) / 0.07) ** 2 + ((v - 0.52) / 0.12) ** 2))
            b2 = mix(b2, col(0.16, 0.11, 0.07), 0.45 * hand * (0.5 + 0.5 * mo))
            sm = strokes(u.shape, rng, 26, 0.05 * sc, 0.4 * sc, 0.0015 * sc, 0.0, 0.08)        # skyveriper
            b2 = mix(b2, col(0.55, 0.42, 0.28), 0.45 * sm)
            e = np.minimum(np.minimum(u - a0, a1 - u), np.minimum(v - z0, z1 - v))
            b2 = mix(b2, col(0.50, 0.37, 0.24), 0.6 * (1 - sstep(0.0, 0.006, e)) * sstep(0.3, 0.6, mo))
            bc[sl], r[sl], h[sl] = b2, 0.55 + 0.2 * mo - 0.2 * hand, -sm * 0.00005
            doors ^= 1
        elif typ == 'opening':
            e = np.minimum(np.minimum(u - a0, a1 - u), np.minimum(v - z0, z1 - v))
            ring = (e > -0.0005) & (e < 0.0032)
            w = sstep(0.25, 0.55, fbm(u * 14, v * 14, 61, 3))[ring]
            b2 = bc[sl]
            b2[ring] = mix(b2[ring], col(0.60, 0.46, 0.29), 0.85 * w)
            bc[sl] = b2
    return bc, np.clip(r, 0.2, 0.95), m, h


def p_drawer(ch, U, V, rng):
    a0, a1, z0, z1 = (ch.meta[k] for k in ('a0', 'a1', 'z0', 'z1'))
    bc, r, h = wood(U, V + z0 * 2.7, 170 + int(z0 * 10), lo=(0.22, 0.11, 0.055), hi=(0.44, 0.255, 0.13))
    e = np.minimum(np.minimum(U - a0, a1 - U), np.minimum(V - z0, z1 - V))
    edge = (1 - sstep(0.001, 0.006, np.abs(e - 0.002))) * sstep(0.35, 0.6, fbm(U * 25, V * 25, 4, 3))
    ca, cz = (a0 + a1) / 2, z1 - 0.055
    hand = np.exp(-(((U - ca) / 0.10) ** 2 + ((V - cz) / 0.05) ** 2))
    bc = mix(bc, RAW, 0.8 * edge + 0.35 * hand * sstep(0.4, 0.65, fbm(U * 30, V * 30, 6, 3)))
    bc = mix(bc, col(0.10, 0.07, 0.05), 0.3 * hand * (1 - edge))
    bc = bc * (1 - 0.5 * (e < 0))[..., None]
    return bc, np.clip(r - 0.12 * hand + 0.2 * edge, 0.2, 0.9), 0, h


def metal(U, V, base, rough, seed, dirt=0.3):
    n = fbm(U * 60, V * 60, seed, 4)
    bc = np.ones(U.shape + (3,), F32) * col(*base) * (0.85 + 0.3 * n)[..., None]
    d = sstep(0.55, 0.8, fbm(U * 25, V * 25, seed + 3, 3))
    bc = mix(bc, col(0.16, 0.12, 0.08), dirt * d)
    return bc, np.clip(rough + 0.25 * n + 0.3 * d, 0.12, 0.95), 1 - 0.6 * dirt * d, 0


def p_chrome(ch, U, V, rng): return metal(U, V, (0.78, 0.77, 0.75), 0.20, 3, 0.35)
def p_steel(ch, U, V, rng): return metal(U, V, (0.30, 0.29, 0.28), 0.42, 5, 0.5)


def p_cup(ch, U, V, rng):
    bc, r, m, h = metal(U, V, (0.66, 0.60, 0.46), 0.32, 9, 0.3)
    d = np.hypot(U - ch.meta['ca'], V - ch.meta['cz'])
    inner = 1 - sstep(0.011, 0.016, d)
    return mix(bc, col(0.10, 0.08, 0.06), 0.6 * inner), r + 0.3 * inner, m * (1 - 0.5 * inner), 0


def p_guard(ch, U, V, rng):
    br = vnoise(U * 3000, V * 6, 2)
    bc = np.ones(U.shape + (3,), F32) * col(0.70, 0.70, 0.69) * (0.82 + 0.25 * br)[..., None]
    low = 1 - sstep(0.15, 0.6, V)
    sc = ch.rect[2]
    s = strokes(U.shape, rng, 60, 0.004 * sc, 0.03 * sc, 0.0012 * sc, 0.6, 1.2, weight=np.clip(low + 0.15, 0, 1))
    grime = sstep(0.45, 0.75, fbm(U * 60, V * 12, 8, 3)) * (0.3 + 0.7 * low)
    bc = mix(bc, col(0.17, 0.14, 0.11), 0.6 * grime)
    bc = mix(bc, col(0.85, 0.85, 0.84), 0.5 * s)
    return bc, np.clip(0.36 + 0.2 * br + 0.3 * grime - 0.1 * s, 0.15, 0.9), 1 - 0.5 * grime, -s * 0.0001


def p_screw(ch, U, V, rng):
    bc, r, m, h = metal(U, V, (0.52, 0.51, 0.49), 0.38, 4, 0.4)
    ca, cz = ch.meta['ca'], ch.meta['cz']
    ang = (len(ch.key) * 37 + int(cz * 100)) % 180
    d = np.abs((U - ca) * math.sin(math.radians(ang)) - (V - cz) * math.cos(math.radians(ang)))
    slot = (1 - sstep(0.0004, 0.0008, d)) * (np.hypot(U - ca, V - cz) < 0.0034)
    return mix(bc, col(0.06, 0.05, 0.04), 0.9 * slot), r, m * (1 - slot), -slot * 0.0006


def paint_steel(U, V, a0, a1, z0, z1, base, seed):
    """Hammerlakkert stal: avskallet i kantene, rust i skadene, stov pa toppen."""
    ham = vnoise(U * 420, V * 420, seed)
    bc = np.ones(U.shape + (3,), F32) * col(*base) * (0.85 + 0.3 * ham)[..., None]
    e = np.minimum(np.minimum(U - a0, a1 - U), np.minimum(V - z0, z1 - V))
    chip = (1 - sstep(0.0, 0.007, np.abs(e))) * sstep(0.42, 0.6, fbm(U * 70, V * 70, seed + 2, 3))
    chip = np.maximum(chip, sstep(0.80, 0.86, fbm(U * 35, V * 35, seed + 4, 4)))
    rust = sstep(0.4, 0.7, fbm(U * 110, V * 110, seed + 6, 3))
    bare = mix(col(0.34, 0.32, 0.30), col(0.30, 0.15, 0.07), rust)
    bc = mix(bc, bare, chip)
    top = sstep(z1 + 0.004, z1 + 0.02, V)
    bc = mix(bc, DUST * 1.2, 0.55 * top)
    return bc, np.clip(0.42 + 0.2 * ham + 0.3 * chip * rust + 0.3 * top, 0.2, 0.95), chip * (1 - 0.7 * rust), (ham - 0.5) * 0.00012 - chip * 0.00008


def p_safe(ch, U, V, rng):
    return paint_steel(U, V, *(ch.meta[k] for k in ('a0', 'a1', 'z0', 'z1')), (0.27, 0.33, 0.30), 21)


def p_safedoor(ch, U, V, rng):
    a0, a1, z0, z1 = (ch.meta[k] for k in ('a0', 'a1', 'z0', 'z1'))
    bc, r, m, h = paint_steel(U, V, a0, a1, z0, z1, (0.29, 0.355, 0.32), 27)
    pa, pz = a0 + 0.20, (z0 + z1) / 2 + 0.03                 # typeskilt: lys plate med morke felt (ingen tekst)
    plate = (np.abs(U - pa - 0.045) < 0.045) & (np.abs(V - pz) < 0.022)
    bars = plate & (np.abs(np.sin((V - pz) * 420)) > 0.55) & (np.abs(U - pa - 0.045) < 0.037)
    bc[plate] = col(0.62, 0.58, 0.45)
    bc[bars] = col(0.14, 0.12, 0.10)
    m = np.where(plate, 0.9, m)
    return bc, r, m, h


def p_safeslot(ch, U, V, rng):
    a0, a1, z0, z1 = (ch.meta[k] for k in ('a0', 'a1', 'z0', 'z1'))
    bc, r, m, h = paint_steel(U, V, a0, a1, z0, z1, (0.20, 0.20, 0.20), 29)
    slot = (U > a0 + 0.02) & (U < a1 - 0.02) & (np.abs(V - (z0 + z1) / 2) < 0.005)
    bc[slot] = 0.01
    return bc, np.where(slot, 0.9, r), np.where(slot, 0, m), h - slot * 0.004


def p_kraft(ch, U, V, rng):
    a0, a1, z0, z1 = (ch.meta[k] for k in ('a0', 'a1', 'z0', 'z1'))
    tone = ch.meta.get('tone', 0)
    fib = vnoise(U * 900, V * 160, 6 + tone)
    bc = np.ones(U.shape + (3,), F32) * col(0.60, 0.455, 0.29) * (0.84 + 0.2 * fib + 0.06 * tone)[..., None]
    front = (V <= z1) & (V >= z0) & (U >= a0) & (U <= a1)
    lay = np.abs(np.sin((V - z0) * math.pi / 0.0032)) ** 8          # kantene pa posebunken
    side = (U < a0) | (U > a1)
    bc = bc * (1 - 0.45 * lay * (front | side))[..., None]
    band = (np.abs(U - (a0 + a1) / 2) < 0.02) & (V > z0)             # papirband rundt bunken
    bc[band] = col(0.74, 0.70, 0.60) * (0.9 + 0.1 * fib[band])[..., None]
    return bc, 0.8, 0, lay * (front | side) * -0.0003


def p_carton(ch, U, V, rng):
    a0, a1, z0, z1 = (ch.meta[k] for k in ('a0', 'a1', 'z0', 'z1'))
    tone = ch.meta.get('tone', 0)
    if tone == 3:        # pengeskrin i lakkert blikk
        return paint_steel(U, V, a0, a1, z0, z1, (0.13, 0.19, 0.16), 41)
    base = [(0.56, 0.42, 0.265), (0.50, 0.375, 0.24), (0.62, 0.50, 0.33), None, (0.72, 0.68, 0.58)][tone]
    fl = 0.5 + 0.5 * np.sin(U * 2 * math.pi / 0.0045)                # bolgepappens riller
    n = fbm(U * 20, V * 20, 50 + tone, 4)
    bc = np.ones(U.shape + (3,), F32) * col(*base) * (0.86 + 0.06 * fl + 0.2 * n)[..., None]
    ca = (a0 + a1) / 2
    tape = (np.abs(U - ca) < 0.024) & (V > z1 - 0.06)
    bc[tape] = mix(bc[tape], col(0.66, 0.55, 0.36), 0.75)
    front = (V < z1 - 0.01) & (V > z0 + 0.01) & (U > a0 + 0.01) & (U < a1 - 0.01)
    w, hh = a1 - a0, z1 - z0
    ink = col(0.45, 0.10, 0.08) if tone in (1, 4) else col(0.10, 0.14, 0.30)
    blk = front & (np.abs(U - a0 - 0.30 * w) < 0.17 * w) & (np.abs(V - z0 - 0.5 * hh) < 0.16 * hh)
    bars = front & (U > a0 + 0.58 * w) & (U < a0 + 0.9 * w) & (np.abs(np.sin((V - z0) / hh * 9)) > 0.75) & (np.abs(V - z0 - 0.5 * hh) < 0.25 * hh)
    k = (0.75 + 0.25 * n)[..., None]
    bc = np.where((blk | bars)[..., None], mix(bc, ink, 0.8) * k, bc)
    if tone == 4:
        stripe = front & (np.abs(V - z0 - 0.78 * hh) < 0.05 * hh)
        bc[stripe] = col(0.50, 0.12, 0.10)
    e = np.minimum(np.minimum(U - a0, a1 - U), np.minimum(V - z0, z1 - V))
    bc = mix(bc, col(0.70, 0.60, 0.45), 0.5 * (1 - sstep(0, 0.006, np.abs(e))) * sstep(0.4, 0.6, n))
    return bc, np.where(tape, 0.4, 0.82), 0, (fl - 0.5) * 0.00006


def p_laminate(ch, U, V, rng):
    """Kremhvit laminat. Slitt gjennom til brun kjerne foran kassa, riper pa tvers, ringer, brennmerker."""
    X = ch.O[0] + ch.ud[0] * U + ch.vd[0] * V
    Y = ch.O[1] + ch.ud[1] * U + ch.vd[1] * V
    sc = ch.rect[2]
    sp = vnoise(X * 1400, Y * 1400, 1)
    lin = 0.5 + 0.25 * np.sin(X * 2 * math.pi / 0.0021) + 0.25 * np.sin(Y * 2 * math.pi / 0.0021)       # svak linstruktur
    yel = fbm(X * 1.1, Y * 1.1, 2, 4)
    bc = np.ones(U.shape + (3,), F32) * col(0.80, 0.755, 0.635)
    bc = bc * (0.955 + 0.05 * sp + 0.035 * lin)[..., None]
    bc = mix(bc, col(0.74, 0.665, 0.50), 0.32 * sstep(0.35, 0.8, yel))                 # gulnet av royk og sol
    rough = 0.34 + 0.08 * sp
    h = (lin - 0.5) * 0.000012
    cx, cy = ch.meta['card']
    long_run = X < CG.XA + 0.03
    # svak, lang stripetegning i laminatet (1980-tallets beige «tre»-laminat), langs hvert lop
    st = 0.6 * vnoise(np.where(long_run, Y, X) * 2.5, np.where(long_run, X, Y) * 420, 3) + 0.4 * vnoise(np.where(long_run, Y, X) * 6, np.where(long_run, X, Y) * 1300, 4)
    bc = bc * (0.965 + 0.07 * st)[..., None] * col(1.0, 0.992, 0.975)
    # slitasje: foran kassa (kundesiden av langlopet), der betjenten lener seg, og pa returen ved dora
    ac, al = np.where(long_run, X, Y), np.where(long_run, Y, X)             # pa tvers av og langs disken
    n = fbm(ac * 4, al * 16, 5, 5)                                          # striper pa tvers: varer skyves mot kassa
    w1 = np.exp(-(((X - (cx - 0.13)) / 0.26) ** 2 + ((Y - cy) / 0.62) ** 2))
    w2 = 0.55 * np.exp(-(((X - (CG.XA - 0.04)) / 0.12) ** 2 + ((Y - cy - 0.1) / 0.55) ** 2))
    w3 = 0.7 * np.exp(-(((X + 0.35) / 0.75) ** 2 + ((Y - (CG.YN - 0.06)) / 0.2) ** 2))
    wz = np.maximum(np.maximum(w1, w2), w3)
    wear = wz * (0.5 + 0.85 * n)
    matte = sstep(0.18, 0.46, wear)
    fine = 0.30 * (fbm(ac * 30, al * 150, 6, 3) - 0.5) + 0.22 * (vnoise(ac * 260, al * 1100, 8) - 0.5)
    core = sstep(0.83, 0.92, wear + fine)                                   # slitt gjennom: flekkvis, ikke en klatt
    rim = sstep(0.70, 0.83, wear + fine) * (1 - core)
    bc = mix(bc, col(0.855, 0.83, 0.76), 0.7 * matte)                       # monsterlaget slipt matt og lyst
    bc = mix(bc, col(0.70, 0.63, 0.51), 0.5 * rim)
    kraft = mix(col(0.29, 0.215, 0.15), col(0.42, 0.33, 0.24), vnoise(ac * 70, al * 700, 9))
    bc = mix(bc, kraft, 0.92 * core)
    rough = rough + 0.22 * matte + 0.2 * core
    h = h - core * 0.0003 - matte * 0.00004
    # riper: korte, tynne, de fleste pa tvers av disken, flest der det slites
    ang = math.pi / 2 if abs(ch.ud[1]) > 0.5 else 0.0
    wt = np.clip(0.07 + 1.5 * wz, 0, 1)
    k = U.size / 2.3e6
    s1 = strokes(U.shape, rng, int(1100 * k), 0.015 * sc, 0.11 * sc, max(0.9, 0.0006 * sc), ang, 0.3, weight=wt)
    s2 = strokes(U.shape, rng, int(50 * k), 0.08 * sc, 0.35 * sc, max(0.9, 0.0007 * sc), ang + 0.6, 1.4)
    s = np.maximum(s1, 0.8 * s2) * (1 - core)
    bc = mix(bc, col(0.58, 0.535, 0.44), 0.42 * s)
    rough = rough + 0.25 * s
    h = h - s * 0.00005
    # kaffe- og brusringer, brennmerker etter sigaretter pa kundekanten, gammel teip
    for k in range(9):
        r0 = np.random.default_rng(700 + k)
        px, py = (r0.uniform(-1.74, -1.1), r0.uniform(-3.1, 2.4)) if k < 6 else (r0.uniform(-0.9, 1.6), r0.uniform(2.66, 3.2))
        rad = r0.uniform(0.033, 0.043)
        d = np.hypot(X - px, Y - py)
        ringm = (1 - sstep(0.0012, 0.004, np.abs(d - rad))) * (0.4 + 0.6 * vnoise(X * 90, Y * 90, 40 + k)) + 0.18 * (d < rad)
        bc = mix(bc, col(0.42, 0.29, 0.16), 0.5 * r0.uniform(0.4, 1.0) * ringm)
        rough = rough - 0.08 * ringm
    for k, (px, py, a) in enumerate(((-1.755, 0.52, 0.2), (-1.748, -1.72, -0.3), (-0.42, 3.255, 1.5), (-1.752, 1.9, 0.1))):
        dx, dy = (X - px) * math.cos(a) + (Y - py) * math.sin(a), -(X - px) * math.sin(a) + (Y - py) * math.cos(a)
        d = np.hypot(dx / 0.022, dy / 0.0055)
        burn = 1 - sstep(0.5, 1.0, d)
        halo = (1 - sstep(0.9, 1.9, d)) * (1 - burn)
        bc = mix(bc, col(0.55, 0.38, 0.17), 0.6 * halo)
        bc = mix(bc, col(0.07, 0.05, 0.035), 0.92 * burn)
        rough = rough + 0.4 * burn
        h = h - burn * 0.00025
    tx, ty = -1.42, 1.55                                                               # limrester der en lapp var teipet
    tape = ((np.abs(X - tx) < 0.075) & (np.abs(np.abs(Y - ty) - 0.055) < 0.011)).astype(F32) * (0.5 + 0.5 * vnoise(X * 300, Y * 300, 77))
    bc = mix(bc, col(0.50, 0.42, 0.27), 0.5 * tape)
    rough = rough - 0.12 * tape
    # skitt langs kantlista, veggen og i arkskjotene
    e = np.minimum(np.minimum(X - (CG.XW - 0.012), np.where(long_run, (CG.XA + 0.002) - X, 9)), np.minimum(Y - (CG.YE - 0.012), (CG.YN + 0.012) - Y))
    e = np.minimum(e, np.where(~long_run, Y - (CG.YA - 0.002), 9))
    grime = (1 - sstep(0.0, 0.016, e)) * (0.45 + 0.55 * fbm(X * 30, Y * 30, 12, 3))
    wall = (1 - sstep(0.0, 0.05, CG.XWALL - X)) * (0.5 + 0.5 * fbm(X * 20, Y * 20, 14, 3))
    seam = np.minimum(np.where(long_run, np.abs(Y + 1.012), 9), np.where(X < CG.XA - 0.018 + 0.0, np.abs(Y - (CG.YA - 0.002)), 9))
    sm = 1 - sstep(0.0004, 0.0013, seam)
    sg = (1 - sstep(0.0, 0.012, seam)) * 0.35 * fbm(X * 60, Y * 60, 15, 3)
    bc = mix(bc, col(0.19, 0.15, 0.11), np.clip(0.65 * grime + 0.6 * wall + 0.9 * sm + sg, 0, 1))
    rough = rough + 0.25 * grime + 0.3 * wall + 0.3 * sm
    h = h - sm * 0.0003
    # fettete, blankpolerte felt der hender ligger
    gl = sstep(0.55, 0.8, fbm(X * 3.3, Y * 3.3, 31, 4)) * (1 - core)
    rough = rough - 0.10 * gl
    return bc, np.clip(rough, 0.16, 0.95), 0, h


def p_wire(ch, U, V, rng):
    n = fbm(U * 40, V * 300, 3 + len(ch.key), 3)
    bc = np.ones(U.shape + (3,), F32) * col(0.80, 0.765, 0.655) * (0.9 + 0.15 * n)[..., None]
    L = ch.b[1]
    ends = np.maximum(1 - sstep(0.0, 0.03, U), 1 - sstep(0.0, 0.03, L - U))
    lip = 0.35 if ch.meta.get('lip') else 0.0
    if ch.meta.get('lip') and L < 0.4:
        lip = 0.2 + 0.5 * sstep(0.22, 0.27, U)                 # den oppboyde forkanten, der hender griper
    chip = sstep(0.68 - 0.25 * lip - 0.15 * ends, 0.78 - 0.25 * lip - 0.15 * ends, fbm(U * 55, V * 80, 9 + len(ch.key), 4))
    rust = sstep(0.45, 0.7, fbm(U * 150, V * 300, 4, 3))
    bc = mix(bc, mix(col(0.20, 0.19, 0.18), col(0.33, 0.17, 0.08), rust), chip)
    grime = sstep(0.5, 0.8, fbm(U * 12, V * 100, 6, 3))
    bc = mix(bc, col(0.36, 0.30, 0.22), 0.4 * grime * (1 - chip))
    return bc, np.clip(0.42 + 0.2 * n + 0.3 * chip, 0.2, 0.95), chip * (1 - rust), -chip * 0.00012


def p_rubber(ch, U, V, rng):
    n = fbm(U * 200, V * 200, 5, 3)
    return np.ones(U.shape + (3,), F32) * col(0.05, 0.05, 0.05) * (0.8 + 0.6 * n)[..., None], 0.75, 0, 0


def p_ticket(ch, U, V, rng):
    k = ch.meta['shelf']
    z = V - ch.b[2] - 0.003
    bc = np.ones(U.shape + (3,), F32) * col(0.78, 0.74, 0.62)
    bc = bc * (0.9 + 0.12 * fbm(U * 30, V * 200, 3 + k, 3))[..., None]
    slot = np.floor(U / 0.118)
    lu = U - slot * 0.118
    hs = hsh(slot.astype(np.int64), slot.astype(np.int64) * 0 + k, 99)
    has = hs > 0.22
    tick = has & (lu > 0.012) & (lu < 0.012 + 0.052) & (z > 0.004) & (z < 0.024)
    paper = np.where((hs > 0.8)[..., None], col(0.86, 0.50, 0.16), col(0.90, 0.88, 0.80))
    bc = np.where(tick[..., None], paper * (0.9 + 0.1 * vnoise(U * 800, V * 800, 5))[..., None], bc)
    cell = np.floor((lu - 0.022) / 0.006)                    # tre «sifre» og en strek under, ikke lesbar tekst
    digits = tick & (lu > 0.022) & (cell < 5) & (cell % 2 == 0) & (z > 0.010) & (z < 0.020)
    digits |= tick & (lu > 0.018) & (lu < 0.058) & (z > 0.0058) & (z < 0.0072)
    bc[digits] = col(0.10, 0.09, 0.09)
    edge = (z < 0.0015) | (z > 0.0265)
    bc = mix(bc, col(0.45, 0.40, 0.30), 0.4 * edge)
    return bc, 0.5, 0, tick * 0.0001


PAINT = dict(laminate=p_laminate, nosing=p_nosing, panel=p_panel, apron=p_apron, bead=p_bead, cove=p_cove, kick=p_kick, kickceil=p_kick,
             endcap=p_endcap, ply=p_ply, plyedge=p_plyedge, frame=p_frame, drawer=p_drawer, chrome=p_chrome, steel=p_steel, cup=p_cup,
             guard=p_guard, screw=p_screw, safe=p_safe, safedoor=p_safedoor, safeslot=p_safeslot, kraft=p_kraft, carton=p_carton,
             wire=p_wire, rubber=p_rubber, ticket=p_ticket)
NAMES = {'top': 'T_CalicheLift_CounterTop', 'body': 'T_CalicheLift_Counter', 'rack': 'T_CalicheLift_CandyRack'}
AO_MIX = {'top': 0.35, 'body': 0.62, 'rack': 0.5}


def paint_atlas(at, charts, out, ao=None, log=print):
    W, H = CG.ATLAS[at]
    BC = np.ones((H, W, 3), F32) * (col(0.74, 0.70, 0.60) if at == 'top' else col(0.25, 0.16, 0.10) if at == 'body' else col(0.6, 0.57, 0.5))
    N = np.zeros((H, W, 3), F32)
    N[..., 2] = 1
    R = np.ones((H, W), F32) * 0.6
    M = np.zeros((H, W), F32)
    for i, ch in enumerate(sorted(charts, key=lambda c: c.key)):
        x0, y0, sc = ch.rect
        pad = ch.pad
        w, h = math.ceil((ch.b[1] - ch.b[0]) * sc), math.ceil((ch.b[3] - ch.b[2]) * sc)
        X0, X1, Y0, Y1 = max(x0 - pad, 0), min(x0 + w + pad, W), max(y0 - pad, 0), min(y0 + h + pad, H)
        us = ch.b[0] + (np.arange(X0, X1, dtype=np.float64) + 0.5 - x0) / sc
        vs = ch.b[2] + (np.arange(Y0, Y1, dtype=np.float64) + 0.5 - y0) / sc
        U, V = np.meshgrid(us, vs)
        rng = np.random.default_rng(1986 + sum(map(ord, ch.key)))
        bc, r, m, hgt = PAINT[ch.kind](ch, U, V, rng)
        sl = (slice(Y0, Y1), slice(X0, X1))
        BC[sl] = bc
        R[sl] = r
        M[sl] = m
        if not np.isscalar(hgt) and np.ndim(hgt) == 2 and min(hgt.shape) > 2:
            gu, gv = np.gradient(hgt.astype(F32), axis=1) * sc, np.gradient(hgt.astype(F32), axis=0) * sc
            n = np.stack([-gu, -gv, np.ones_like(gu)], -1)
            N[sl] = n / np.linalg.norm(n, axis=-1, keepdims=True)
    if ao is not None:
        k = H // ao.shape[0]
        p = np.pad(ao, 1, mode='edge')                         # 3x3 glatting mot bakestoy
        ao = sum(p[i:i + ao.shape[0], j:j + ao.shape[1]] for i in range(3) for j in range(3)) / 9
        a = np.repeat(np.repeat(ao, k, 0), k, 1) if k > 1 else ao
        a = np.clip(a, 0, 1)
        BC *= (1 - AO_MIX[at] * (1 - a))[..., None]
        if at != 'top':
            BC = mix(BC, np.ones_like(BC) * DUST * 0.6, 0.25 * sstep(0.25, 0.75, 1 - a))        # stov og skitt samler seg i krokene
            R = np.clip(R + 0.15 * (1 - a), 0, 1)
    to8 = lambda a: (np.clip(a, 0, 1) * 255 + 0.5).astype(np.uint8)
    name = os.path.join(out, NAMES[at])
    write_png(name + '_BC.png', to8(BC))
    write_png(name + '_N.png', to8(N * 0.5 + 0.5))          # OpenGL (+Y): v oker oppover i atlaset
    N[..., 1] *= -1
    write_png(name + '_N_DX.png', to8(N * 0.5 + 0.5))       # DirectX (-Y): det import_recipe.material() venter
    write_png(name + '_R.png', to8(R))
    write_png(name + '_M.png', to8(M))
    write_png(name + '_BC_small.png', to8(BC[::4, ::4]))
    log('malt %s: %d kart, %dx%d' % (NAMES[at], len(charts), W, H))


def paint_all(G, out, only=None, log=print):
    os.makedirs(out, exist_ok=True)
    for at in CG.ATLAS:
        if only and at not in only:
            continue
        charts = [c for k in ('counter', 'rack') for c in G[k].charts.values() if c.rect and CG.atlas_of(c) == at]
        p = os.path.join(out, 'ao_%s.npy' % at)
        paint_atlas(at, charts, out, np.load(p) if os.path.exists(p) else None, log)


if __name__ == '__main__':
    paint_all(CG.all_geo(), sys.argv[1], sys.argv[2:] or None)
