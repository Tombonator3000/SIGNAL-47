# Maler teksturene til pumpeoya (BC, N, N_DX, R, M) rett i UV-kartene fra pump_geo.py. Kjores utenfor Blender (numpy + Pillow):
#   <venv>/bin/python pump_paint.py UTMAPPE [sett ...]        sett: island disp hose kit (alle hvis ingen er nevnt)
# Slitasjen legges der aarsaken er, i nettets egne meter (P) og flatenormal (N): solkritting paa vest- og sorflater, bensinsol under
# pistolhylsa, dekkgni paa oyas kant, olje der bilene staar. Ligger ao_<sett>.npy i UTMAPPE (bakt i Blender), ganges den inn i BC.
import math, os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import pump_geo as G

FONT = '/usr/share/fonts/opentype/urw-base35/NimbusSans-Bold.otf'
NARROW = '/usr/share/fonts/opentype/urw-base35/NimbusSansNarrow-Bold.otf'
PAD = G.PAD
f32 = np.float32


def lin(c):
    c = np.asarray(c, f32) / 255.0
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4).astype(f32)


def srgb8(a):
    a = np.clip(a, 0, 1)
    return (np.where(a <= 0.0031308, a * 12.92, 1.055 * a ** (1 / 2.4) - 0.055) * 255 + 0.5).astype(np.uint8)


def hsh(ix, iy, iz, seed):
    h = (ix.astype(np.int64) * 374761393 + iy.astype(np.int64) * 668265263 + iz.astype(np.int64) * 2147483647 + seed * 2654435761) & 0xFFFFFFFF
    h = ((h ^ (h >> 13)) * 1274126177) & 0xFFFFFFFF
    h ^= h >> 16
    return (h & 0xFFFFFF).astype(f32) / f32(0xFFFFFF)


def vnoise(x, y, z, seed):
    ix, iy, iz = np.floor(x), np.floor(y), np.floor(z)
    fx, fy, fz = (x - ix).astype(f32), (y - iy).astype(f32), (z - iz).astype(f32)
    fx, fy, fz = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy), fz * fz * (3 - 2 * fz)
    out = 0
    for dz, wz in ((0, 1 - fz), (1, fz)):
        a = hsh(ix, iy, iz + dz, seed) * (1 - fx) + hsh(ix + 1, iy, iz + dz, seed) * fx
        b = hsh(ix, iy + 1, iz + dz, seed) * (1 - fx) + hsh(ix + 1, iy + 1, iz + dz, seed) * fx
        out = out + (a * (1 - fy) + b * fy) * wz
    return out


def fbm(P, f, seed, octv=4):
    x, y, z = P
    out, amp, tot = 0, 1.0, 0.0
    for o in range(octv):
        out = out + vnoise(x * f, y * f, z * f, seed + o * 31) * amp
        tot += amp; amp *= 0.5; f *= 2.03
    return out / tot


def sstep(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    t = t[..., None] if (np.ndim(t) == 2 and np.ndim(a) != 2) else t
    return a + (np.asarray(b, f32) - a) * t


class Ctx:
    pass


def make_ctx(c):
    x0, y0, s = c.rect
    w, h = max(2, math.ceil((c.b[1] - c.b[0]) * s)), max(2, math.ceil((c.b[3] - c.b[2]) * s))
    k = Ctx()
    k.c, k.s, k.w, k.h, k.m = c, s, w, h, c.meta
    px, py = np.meshgrid(np.arange(-PAD, w + PAD, dtype=f32), np.arange(-PAD, h + PAD, dtype=f32))
    k.u, k.v = c.b[0] + (px + 0.5) / s, c.b[2] + (py + 0.5) / s
    k.shape = k.u.shape
    k.P = k.N = None
    m = c.meta
    if c.typ == 'planar':
        O, ud, vd = m['O'], m['ud'], m['vd']
        k.P = tuple(O[i] + ud[i] * k.u + vd[i] * k.v for i in range(3))
        n = G.cross(ud, vd)
        k.N = tuple(np.full(k.shape, n[i], f32) for i in range(3))
    elif c.typ == 'wrap':
        o, L = m['outline'], m['L']
        us = np.array([q[0] for q in o] + [L]); xs = np.array([q[1] for q in o] + [o[0][1]]); ys = np.array([q[2] for q in o] + [o[0][2]])
        um = np.mod(k.u, L)
        ax, ay = np.interp(um, us, xs).astype(f32), np.interp(um, us, ys).astype(f32)
        e = 0.004
        bx_, by_ = np.interp(np.mod(k.u + e, L), us, xs), np.interp(np.mod(k.u + e, L), us, ys)
        cx_, cy_ = np.interp(np.mod(k.u - e, L), us, xs), np.interp(np.mod(k.u - e, L), us, ys)
        tx, ty = bx_ - cx_, by_ - cy_
        tl = np.maximum(np.hypot(tx, ty), 1e-9)
        if 'vs' in m:                                 # oyas kant: z er dybden under toppen
            z = np.interp(k.v, m['vs'], [r[1] for r in m['rows']]).astype(f32)
        else:
            z = np.interp(k.v, [r[1] for r in m['rows']], [r[0] for r in m['rows']]).astype(f32)
        O, ex, ey, ez = m.get('fr', G.ID)
        k.P = tuple((O[i] + ex[i] * ax + ey[i] * ay + ez[i] * z).astype(f32) for i in range(3))
        nx, ny = (ty / tl).astype(f32), (-tx / tl).astype(f32)
        k.N = tuple((ex[i] * nx + ey[i] * ny).astype(f32) for i in range(3))
    elif c.typ == 'rev':
        prof, R = m['prof'], m['R']
        vs = G.arclen(prof)
        r = np.interp(k.v, vs, [p[0] for p in prof]).astype(f32)
        hh = np.interp(k.v, vs, [p[1] for p in prof]).astype(f32)
        th = k.u / R
        O, ax, ref = m['O'], m['ax'], m['ref']
        third = G.cross(ax, ref)
        ct, st = np.cos(th), np.sin(th)
        k.P = tuple((O[i] + ax[i] * hh + ref[i] * r * ct + third[i] * r * st).astype(f32) for i in range(3))
        k.N = tuple((ref[i] * ct + third[i] * st).astype(f32) for i in range(3))
        k.th = th
    if k.P is None:
        k.Q = (k.u, k.v, np.zeros(k.shape, f32) + (hash(c.key) % 97) * 0.37)       # stoykoordinater for ror og lister
    else:
        k.Q = k.P
    return k


def out(k, col, rough, metal=0.0, hgt=None):
    col = np.broadcast_to(np.asarray(col, f32), k.shape + (3,)).copy() if np.ndim(col) < 3 else col
    return col, np.broadcast_to(np.asarray(rough, f32), k.shape).copy(), np.broadcast_to(np.asarray(metal, f32), k.shape).copy(), \
        (np.zeros(k.shape, f32) if hgt is None else hgt.astype(f32))


def font(path, px):
    return ImageFont.truetype(path, max(4, int(round(px))))


def canvas(k, rgb):
    return Image.new('RGB', (k.w, k.h), tuple(int(v) for v in rgb))


def to_arr(k, img):
    """PIL-bilde (ovenfra og ned) -> linear flyt, nedenfra og opp, med polstring."""
    a = lin(np.asarray(img.convert('RGB'))[::-1])
    return np.pad(a, ((PAD, PAD), (PAD, PAD), (0, 0)), mode='edge')


def mask_arr(k, img):
    a = np.asarray(img.convert('L'), f32)[::-1] / 255.0
    return np.pad(a, ((PAD, PAD), (PAD, PAD)), mode='edge')


def ctext(d, xy, txt, fnt, fill, anchor='mm', spacing=0):
    if not spacing:
        d.text(xy, txt, font=fnt, fill=fill, anchor=anchor); return
    wd = sum(d.textlength(ch, font=fnt) for ch in txt) + spacing * (len(txt) - 1)
    x = xy[0] - wd / 2
    for ch in txt:
        d.text((x, xy[1]), ch, font=fnt, fill=fill, anchor='lm'); x += d.textlength(ch, font=fnt) + spacing


# ================================================================ felles slitasje paa lakkert staal (pumpa)
CREAM, PRIMER, RUST, BARE = lin((226, 214, 184)), lin((122, 62, 44)), lin((92, 50, 28)), lin((120, 118, 112))


def chips(k, weight, seed, f=160.0):
    """Lakkavskalling: finkornet stoy over en terskel som weight (0..1) senker."""
    n = fbm(k.Q, f, seed, 3) * 0.6 + fbm(k.Q, f * 0.23, seed + 5, 3) * 0.4
    return sstep(0.0, 0.03, n - (0.86 - 0.30 * np.clip(weight, 0, 1)))


def disp_paint(k, base, grade_col, gloss=0.42):
    """Lakk paa pumpa: farge etter hoyde (sparkesonen i sortens farge), og slitasje med aarsak i pumpas egne meter."""
    x, y, z = k.P
    nx, ny, nz = k.N
    col = np.broadcast_to(np.asarray(base, f32), k.shape + (3,)).copy()
    hgt = np.zeros(k.shape, f32)
    onx = np.abs(nx) > 0.75
    s = np.sign(x)
    if grade_col is not None and k.c.kind in ('body', 'louvre'):
        kick = (z < 0.445) & (z > 0.10)
        col[kick] = grade_col
        pin = ((z > 0.462) & (z < 0.474)) | ((z > 1.278) & (z < 1.292)) | ((z > 1.868) & (z < 1.880) & ~onx)
        col[pin] = grade_col * 0.8
        # dorfuge og laaseside paa skapets langsider, lufteslisser paa hodets ender
        seam = onx & (z > 0.155) & (z < 1.165) & (np.abs(y) < 0.404) & ((np.abs(np.abs(y) - 0.40) < 0.0022) | (np.abs(z - 0.16) < 0.0022) | (np.abs(z - 1.16) < 0.0022))
        hgt[seam] -= 0.0016
        col[seam] *= 0.35
        vent = (np.abs(ny) > 0.75) & (z > 1.62) & (z < 1.80) & (np.abs(x) < 0.20) & (np.mod(z - 1.62, 0.018) < 0.007)
        hgt[vent] -= 0.002
        col[vent] *= 0.12
    lum = fbm(k.Q, 3.0, 11, 3)
    col *= (0.93 + 0.14 * lum)[..., None]
    rough = np.full(k.shape, gloss, f32) + 0.08 * (fbm(k.Q, 40.0, 12, 2) - 0.5)
    # solkritting: lav ettermiddagssol fra vest og vintersol fra sor kommer inn under taket
    chalk = (np.clip(-nx, 0, 1) * 1.0 + np.clip(-ny, 0, 1) * 0.7) * (0.55 + 0.45 * fbm(k.Q, 6.0, 13, 3)) * sstep(0.05, 0.5, z)
    grey = col.mean(-1, keepdims=True)
    col = mix(col, grey * 0.55 + 0.42, chalk * 0.55)
    rough += chalk * 0.38
    # stov paa flater som vender opp, veistov og sprut nederst
    dust = np.clip(nz, 0, 1) * 0.6 + np.exp(-np.maximum(z - 0.10, 0) / 0.16) * 0.38 * (0.5 + fbm(k.Q, 9.0, 14, 3))
    if k.c.kind == 'steel_dark':
        dust = dust * 0.45
    col = mix(col, lin((150, 128, 98)), np.clip(dust, 0, 0.75))
    rough += dust * 0.3
    # bensinsol: renner fra pistolhylsa og ned til sokkelen paa begge langsider
    dy = y - s * G.D_BOOT_Y
    wd = 0.075 + 0.10 * np.clip(0.90 - z, 0, 1)
    run = onx & (z < 0.90)
    streak = np.clip(1 - np.abs(dy) / wd, 0, 1) * (0.35 + 0.65 * fbm((y * 70.0, z * 2.5, x), 1.0, 15, 3)) * sstep(0.02, 0.30, z + 0.12) * run
    streak = streak * (0.55 + 0.45 * sstep(0.2, 0.9, z))
    col = mix(col, lin((84, 62, 30)) * (0.6 + 0.4 * lum[..., None]), np.clip(streak * 2.4, 0, 0.88))
    rough = rough * (1 - 0.6 * np.clip(streak * 2.4, 0, 1)) + 0.2 * np.clip(streak * 2.4, 0, 1)
    # haandskitt rundt spaken og hylsa, slangegni mot skapet under uttaket
    hand = onx * (np.exp(-((y - s * 0.19) ** 2 + (z - 0.99) ** 2) / 0.006) * 0.55 + np.exp(-((y - s * 0.32) ** 2 / 0.012 + (z - 1.12) ** 2 / 0.004)) * 0.5)
    rubm = onx * np.exp(-((y - s * G.D_OUT_Y) ** 2) / 0.0009) * sstep(0.55, 0.8, z) * (1 - sstep(1.20, 1.5, z)) * (0.4 + 0.6 * fbm((y * 30, z * 90.0, x), 1.0, 16, 2))
    col = mix(col, lin((38, 34, 30)), np.clip(hand * (0.5 + 0.7 * lum) + rubm * 0.7, 0, 0.8))
    # avskalling: de avrundede hjornene, sparkesonen, rundt hylsa og laasen
    corner = np.clip((np.minimum(np.abs(nx), np.abs(ny)) - 0.25) * 3.0, 0, 1) * (1 - sstep(1.0, 1.9, z))
    low = np.exp(-np.maximum(z - 0.10, 0) / 0.07) * (0.42 if k.c.kind == 'steel_dark' else 0.7)
    near = onx * (np.exp(-((y - s * 0.32) ** 2 / 0.006 + (z - 0.86) ** 2 / 0.002)) * 0.6 + np.exp(-((y - s * 0.355) ** 2 + (z - 0.62) ** 2) / 0.0012) * 0.6)
    ch = chips(k, np.clip(corner * 0.75 + low + near, 0, 1), 21)
    core = chips(k, np.clip(corner * 0.75 + low + near, 0, 1) - 0.22, 21)
    col = mix(col, PRIMER, ch)
    col = mix(col, RUST * (0.7 + 0.6 * fbm(k.Q, 300.0, 22, 2)[..., None]), core)
    hgt -= ch * 0.00025 + core * 0.0002
    rough = rough * (1 - ch) + 0.72 * ch
    return col, rough, hgt


def metal_surf(k, col, rough, seed, rust=0.0, dirt=0.25, brush=None):
    lum = fbm(k.Q, 25.0, seed, 3)
    c = np.broadcast_to(np.asarray(col, f32), k.shape + (3,)) * (0.82 + 0.36 * lum)[..., None]
    r = np.full(k.shape, rough, f32) + 0.18 * (fbm(k.Q, 90.0, seed + 1, 2) - 0.5)
    m = np.ones(k.shape, f32)
    hgt = np.zeros(k.shape, f32)
    if brush is not None:
        b = fbm((k.u * (4.0 if brush == 'u' else 900.0), k.v * (900.0 if brush == 'u' else 4.0), k.Q[2]), 1.0, seed + 2, 2)
        c = c * (0.9 + 0.2 * b)[..., None]
        r += 0.1 * (b - 0.5)
    d = sstep(0.45, 0.8, fbm(k.Q, 12.0, seed + 3, 4) + dirt - 0.25)
    c = mix(c, lin((70, 58, 44)), d * 0.6)
    r = r + d * 0.3
    m = m * (1 - d * 0.6)
    if rust:
        ru = sstep(0.62 - rust * 0.3, 0.75, fbm(k.Q, 55.0, seed + 4, 4))
        c = mix(c, RUST * (0.6 + 0.8 * fbm(k.Q, 240.0, seed + 5, 2)[..., None]), ru)
        r = r * (1 - ru) + 0.85 * ru
        m = m * (1 - ru)
        hgt += ru * 0.0002 * fbm(k.Q, 400.0, seed + 6, 2)
    return c.astype(f32), np.clip(r, 0.05, 1), m, hgt


# ================================================================ pumpas tekstflater (Pillow)
def face_img(k, grade):
    """Det glasserte ansiktet: svart panel bak glass, tre rader mekaniske tallhjul (salg, gallon, pris per gallon)."""
    name, price, gcol = G.GRADES[grade]
    s = k.s
    def X(m): return (m + 0.27) * s                 # m: meter fra midten (seerens hoyre positiv)
    def Yp(zm): return (G.D_WIN[2] - zm) * s        # zm: hoyde over oytoppen
    img = canvas(k, (22, 23, 24))
    d = ImageDraw.Draw(img)
    d.rectangle([X(-0.262), Yp(1.832), X(0.262), Yp(1.338)], outline=(96, 94, 86), width=max(1, int(0.002 * s)))
    lab, small, dig = font(NARROW, 0.021 * s), font(NARROW, 0.013 * s), font(FONT, 0.060 * s)
    rows = [(1.72, '0000', 2, 'TOTAL SALE', '$', 0.062, False), (1.57, '000', 1, 'GALLONS', '', 0.062, False), (1.42, price, 1, 'PRICE PER GALLON', 'CENTS', 0.050, True)]
    for zc, digs, dot, label, unit, dw, is_price in rows:
        n = len(digs)
        hh = 0.041 if not is_price else 0.034
        x0, x1 = -n * dw / 2, n * dw / 2
        d.rectangle([X(x0 - 0.008), Yp(zc + hh + 0.006), X(x1 + 0.008), Yp(zc - hh - 0.006)], fill=(8, 8, 9), outline=(120, 118, 108), width=max(1, int(0.0018 * s)))
        for i, ch in enumerate(digs):
            cx = x0 + (i + 0.5) * dw
            cents = (not is_price and i >= n - dot)
            wheel = (226, 220, 200) if not cents else (196, 44, 34)
            ink = (18, 18, 18) if not cents else (240, 232, 214)
            off = 0.011 if (label == 'GALLONS' and i == n - 1) else 0.0       # siste hjul staar mellom to tall
            d.rectangle([X(cx - dw * 0.46), Yp(zc + hh), X(cx + dw * 0.46), Yp(zc - hh)], fill=wheel)
            f = dig if not is_price else font(FONT, 0.050 * s)
            d.text((X(cx), Yp(zc + off)), ch, font=f, fill=ink, anchor='mm')
            if off:
                d.text((X(cx), Yp(zc + off - 0.072)), '1', font=f, fill=ink, anchor='mm')
                d.rectangle([X(cx - dw * 0.46), Yp(zc - hh), X(cx + dw * 0.46), Yp(zc - hh - 0.05)], fill=(22, 23, 24))
                d.rectangle([X(x0 - 0.008), Yp(zc - hh), X(x1 + 0.008), Yp(zc - hh - 0.006)], fill=(8, 8, 9))
            # skygge oppe og nede: hjulet er rundt
            for q in range(6):
                a = int(150 * (1 - q / 6) ** 2)
                for zz in (zc + hh - q * 0.004, zc - hh + (q + 1) * 0.004):
                    ov = Image.new('RGB', (max(1, int(dw * 0.92 * s)), max(1, int(0.004 * s) + 1)), (0, 0, 0))
                    img.paste(ov, (int(X(cx - dw * 0.46)), int(Yp(zz))), Image.new('L', ov.size, a))
        if is_price:
            d.rectangle([X(x1 + 0.014), Yp(zc + 0.03), X(x1 + 0.052), Yp(zc - 0.03)], fill=(226, 220, 200))
            d.text((X(x1 + 0.033), Yp(zc + 0.013)), '9', font=font(FONT, 0.026 * s), fill=(18, 18, 18), anchor='mm')
            d.line([X(x1 + 0.020), Yp(zc), X(x1 + 0.046), Yp(zc)], fill=(18, 18, 18), width=max(1, int(0.002 * s)))
            d.text((X(x1 + 0.033), Yp(zc - 0.015)), '10', font=font(FONT, 0.022 * s), fill=(18, 18, 18), anchor='mm')
        d.text((X(0), Yp(zc + hh + 0.022)), label, font=lab, fill=(222, 216, 196), anchor='mm')
        if unit:
            d.text((X(x0 - 0.014), Yp(zc)), unit, font=lab if unit == '$' else small, fill=(222, 216, 196), anchor='rm')
    d.text((X(0), Yp(1.352)), 'VANTREL  COMPUTER  SERIES 60', font=small, fill=(150, 146, 132), anchor='mm')
    d.text((X(-0.20), Yp(1.795)), name, font=font(FONT, 0.026 * s), fill=tuple(int(v) for v in srgb8(np.asarray(gcol) * 1.6 + 0.08)), anchor='lm')
    d.text((X(0.25), Yp(1.795)), 'THIS SALE', font=small, fill=(150, 146, 132), anchor='rm')
    return img


def sign_img(k, grade):
    name, price, gcol = G.GRADES[grade]
    s = k.s
    img = canvas(k, (244, 236, 212))
    d = ImageDraw.Draw(img)
    g8 = tuple(int(v) for v in srgb8(np.asarray(gcol)))
    for yy, th in ((0.012, 0.007), (0.128, 0.007)):
        d.rectangle([0, (0.14 - yy - th / 2) * s, k.w, (0.14 - yy + th / 2) * s], fill=g8)
    ctext(d, (0.44 * s, 0.071 * s), name, font(FONT, 0.098 * s), g8, spacing=0.012 * s)
    return img


def plate_img(k, kind, grade):
    name, price, gcol = G.GRADES[grade]
    s, w, h = k.s, k.w, k.h
    g8 = tuple(int(v) for v in srgb8(np.asarray(gcol)))
    if kind == 'plate_grade':
        img = canvas(k, (236, 230, 212)); d = ImageDraw.Draw(img)
        d.rectangle([2, 2, w - 3, h - 3], outline=g8, width=max(1, int(0.004 * s)))
        ctext(d, (w / 2, h * 0.40), name, font(FONT, 0.046 * s), g8, spacing=0.004 * s)
        sub = {'Regular': 'LEADED GASOLINE', 'Unleaded': 'UNLEADED GASOLINE ONLY', 'Diesel': 'NO. 2 DIESEL FUEL'}[grade]
        d.text((w / 2, h * 0.80), sub, font=font(NARROW, 0.015 * s), fill=(30, 30, 30), anchor='mm')
    elif kind == 'plate_pay':
        img = canvas(k, (238, 234, 220)); d = ImageDraw.Draw(img)
        d.rectangle([2, 2, w - 3, h - 3], outline=(170, 30, 26), width=max(1, int(0.003 * s)))
        d.text((w / 2, h * 0.24), 'PAY INSIDE', font=font(FONT, 0.036 * s), fill=(170, 30, 26), anchor='mm')
        d.text((w / 2, h * 0.52), 'BEFORE PUMPING', font=font(NARROW, 0.022 * s), fill=(24, 24, 24), anchor='mm')
        d.text((w / 2, h * 0.80), 'NO SMOKING  -  STOP ENGINE', font=font(NARROW, 0.016 * s), fill=(24, 24, 24), anchor='mm')
    else:
        img = canvas(k, (150, 150, 146)); d = ImageDraw.Draw(img)
        d.rectangle([1, 1, w - 2, h - 2], outline=(40, 40, 40), width=1)
        d.text((w / 2, h * 0.27), 'VANTREL', font=font(FONT, 0.022 * s), fill=(20, 20, 20), anchor='mm')
        d.text((w / 2, h * 0.58), 'PUMP & METER CO.  TULSA, OKLA.', font=font(NARROW, 0.0095 * s), fill=(20, 20, 20), anchor='mm')
        d.text((w / 2, h * 0.82), 'MODEL 60-M   SER. 28163', font=font(NARROW, 0.0095 * s), fill=(20, 20, 20), anchor='mm')
    return img


def paint_disp(k, grade):
    kind, gcol = k.c.kind, np.asarray(G.GRADES[grade][2], f32)
    if kind in ('body', 'louvre'):
        col, rough, hgt = disp_paint(k, CREAM, gcol)
        if kind == 'louvre':
            col *= 0.9
        return out(k, col, rough, 0.0, hgt)
    if kind == 'trim':
        col, rough, hgt = disp_paint(k, gcol, None, 0.38)
        z = k.P[2]
        pin = (np.abs(z - 1.912) < 0.004) | (np.abs(z - 2.058) < 0.004)
        col[pin] = CREAM * 0.9
        return out(k, col, rough, 0.0, hgt)
    if kind == 'steel_dark':
        col, rough, hgt = disp_paint(k, lin((38, 38, 40)), None, 0.5)
        if k.P is not None:                           # skospark paa sokkelens langsider: blankt staal paa kanten
            z, nx = k.P[2], k.N[0]
            sc = sstep(0.55, 0.8, fbm((k.P[0], k.P[1] * 25.0, z * 60.0), 1.0, 31, 3)) * (np.abs(nx) > 0.7) * sstep(0.02, 0.10, z)
            col = mix(col, BARE, sc * 0.7)
            return out(k, col, rough * (1 - sc * 0.4), sc * 0.8, hgt)
        return out(k, col, rough, 0.0, hgt)
    if kind == 'face':
        col = to_arr(k, face_img(k, grade))
        rough = np.full(k.shape, 0.10, f32)
        x, y, z = k.P
        yy, zz = np.abs(y) / 0.27, np.abs(z - 1.585) / 0.255
        edge = np.clip(np.maximum(yy, zz) - 0.86, 0, 1) * 2.4 * (0.4 + fbm(k.Q, 30.0, 41, 3))      # stov i glassets hjorner
        lowd = sstep(1.42, 1.33, z) * 0.5
        d = np.clip(edge + lowd * fbm(k.Q, 50.0, 42, 3), 0, 0.8)
        haze = 0.03 + 0.07 * sstep(0.3, 0.8, fbm((y * 3.0, z * 14.0, x), 1.0, 43, 3)) + (0.10 if k.N[0][0, 0] < 0 else 0.0)   # torkestriper; vestglasset er mattere
        col = mix(col, lin((170, 160, 140)), np.clip(d + haze, 0, 0.85))
        rough = rough + d * 0.5 + haze * 0.6
        return out(k, col, rough, 0.0, None)
    if kind == 'sign':
        col = to_arr(k, sign_img(k, grade))
        u, v = k.u, k.v
        glow = 0.80 + 0.20 * np.cos((u - 0.44) / 0.44 * 1.2) * (0.85 + 0.15 * np.cos((v - 0.07) / 0.07 * 1.3))    # rorene bak: lysest midt paa
        bugs = sstep(0.70, 0.78, fbm(k.Q, 260.0, 44, 2)) * sstep(0.035, 0.0, v) * 0.8                            # dode fluer nederst i kassa
        yel = 0.9 + 0.1 * fbm(k.Q, 8.0, 45, 2)
        col = col * (glow * yel)[..., None] * np.array([1.0, 0.985, 0.93], f32)
        col = mix(col, lin((40, 30, 18)), bugs)
        return out(k, col, 0.28 + 0.2 * fbm(k.Q, 20.0, 46, 2), 0.0, None)
    if kind.startswith('plate_'):
        col = to_arr(k, plate_img(k, kind, grade))
        lum = fbm(k.Q, 40.0, 47, 3)
        if kind == 'plate_maker':
            col *= (0.8 + 0.4 * lum)[..., None]
            return out(k, col, 0.42, 0.9, None)
        fade = 0.25 if k.N[0][0, 0] < 0 else 0.08       # vestsiden er solbleket
        col = mix(col, col.mean(-1, keepdims=True) * 0.6 + 0.35, np.full(k.shape, fade, f32))
        ch = chips(k, sstep(0.0, 1.0, 1 - np.minimum(np.minimum(k.u, k.c.b[1] - k.u), np.minimum(k.v, k.c.b[3] - k.v)) / 0.006) * 0.45, 48)
        col = mix(col, RUST, ch)
        return out(k, col * (0.9 + 0.2 * lum)[..., None], 0.35 + 0.4 * ch, 0.0, -ch * 0.0002)
    if kind == 'pocket':
        return out(k, lin((10, 10, 10)), 0.8)
    if kind == 'boot':
        c, r, m, h = metal_surf(k, lin((58, 60, 62)), 0.5, 51, rust=0.25, dirt=0.4)
        hammer = fbm(k.Q, 420.0, 52, 2)
        z = k.P[2]
        wear = sstep(0.62, 0.8, fbm(k.Q, 70.0, 53, 3)) * sstep(1.0, 0.9, z)             # pistolen slaar mot hettas nedre kant
        c = mix(c, BARE * 1.3, wear * 0.8)
        fuel = sstep(0.96, 0.88, z) * 0.5
        c = mix(c, lin((60, 44, 22)), fuel)
        return out(k, c, r * (1 - fuel * 0.5), np.clip(m * 0.55 + wear * 0.45, 0, 1), (hammer - 0.5) * 0.0003)
    if kind == 'stainless':
        c, r, m, h = metal_surf(k, lin((168, 168, 164)), 0.30, 61, rust=0.0, dirt=0.12, brush='u')
        return out(k, c, r, m, h)
    if kind == 'capmetal':
        c, r, m, h = metal_surf(k, lin((150, 150, 146)), 0.42, 62, rust=0.0, dirt=0.2, brush='u')
        if k.P is not None:
            dust = np.clip(k.N[2], 0, 1) * (0.55 + 0.4 * fbm(k.Q, 5.0, 63, 3))
            c = mix(c, lin((150, 128, 98)), dust)
            r, m = r + dust * 0.4, m * (1 - dust)
        return out(k, c, r, m, h)
    if kind == 'chrome':
        c, r, m, h = metal_surf(k, lin((190, 190, 186)), 0.16, 64, rust=0.3, dirt=0.15)
        return out(k, c, r, m, h)
    if kind == 'knob':
        w = sstep(0.5, 0.75, fbm(k.Q, 90.0, 65, 3))
        return out(k, mix(np.broadcast_to(lin((16, 16, 17)), k.shape + (3,)).copy(), lin((70, 66, 60)), w * 0.6), 0.32 + 0.3 * w)
    if kind == 'brass':
        c, r, m, h = metal_surf(k, lin((150, 112, 52)), 0.36, 66, dirt=0.35)
        verd = sstep(0.60, 0.74, fbm(k.Q, 60.0, 67, 4))
        c = mix(c, lin((70, 110, 92)), verd * 0.55)
        return out(k, c, r + verd * 0.4, m * (1 - verd * 0.7), h)
    c, r, m, h = metal_surf(k, lin((142, 144, 142)), 0.45, 68, rust=0.35, dirt=0.3)      # zinc: skruer, hengsler, flenser
    return out(k, c, r, m, h)


# ================================================================ slange og pistol
def paint_hose(k, _):
    kind = k.c.kind
    if kind == 'rubber':
        u, v = k.u, k.v
        L = k.m['ss'][-1]
        t = u / L
        rib = np.sin((u * 1.0 + v * 0.35) * 2 * np.pi / 0.006)                 # avtrykket etter vevet i gummien
        col = np.broadcast_to(lin((24, 24, 25)), k.shape + (3,)).copy() * (0.8 + 0.4 * fbm(k.Q, 30.0, 71, 3))[..., None]
        scuff = np.exp(-((t - 0.63) / 0.16) ** 2) * (0.35 + 0.65 * fbm((u * 6.0, v * 80.0, 0 * u), 1.0, 72, 3))      # slyngens laveste bue sleper i stov
        dustv = 0.5 + 0.5 * np.cos(v / (2 * np.pi * 0.0145) * 2 * np.pi)
        col = mix(col, lin((120, 108, 90)), np.clip(scuff * (0.35 + 0.5 * dustv), 0, 0.75))
        crack = sstep(0.66, 0.70, fbm((u * 500.0, v * 60.0, 0 * u), 1.0, 73, 2)) * (sstep(0.12, 0.0, t) + sstep(0.88, 1.0, t))   # sprekker ved hylsene
        col *= (1 - 0.6 * crack)[..., None]
        img = Image.new('L', (k.w, k.h), 0)
        d = ImageDraw.Draw(img)
        fnt = font(NARROW, 0.016 * k.s)
        x = 0.25
        while x < k.c.b[1]:
            if x > k.c.b[0] - 0.4:
                d.text(((x - k.c.b[0]) * k.s, k.h * 0.5), 'VANTREL  3/4 IN  GASOLINE HOSE  250 PSI', font=fnt, fill=255, anchor='lm')
            x += 0.62
        ink = mask_arr(k, img) * (0.25 + 0.5 * fbm(k.Q, 15.0, 74, 3)) * (1 - np.clip(scuff, 0, 1))
        col = mix(col, lin((190, 186, 170)), ink)
        return out(k, col, 0.62 + 0.25 * np.clip(scuff, 0, 1) - 0.1 * rib * 0.3, 0.0, rib * 0.00018 - crack * 0.0004)
    if kind == 'ferrule':
        c, r, m, h = metal_surf(k, lin((150, 116, 60)), 0.34, 75, dirt=0.3)
        ring = np.sin(k.u * 2 * np.pi / 0.011)
        return out(k, c * (0.85 + 0.15 * ring)[..., None], r, m, ring * 0.0004)
    if kind == 'vinyl':
        u, v = k.u, k.v
        rib = sstep(0.2, 0.8, np.sin(u * 2 * np.pi / 0.009))
        col = np.broadcast_to(lin((20, 20, 21)), k.shape + (3,)).copy()
        wear = sstep(0.45, 0.75, fbm(k.Q, 45.0, 76, 4))
        col = mix(col, lin((96, 92, 86)), wear * 0.55)
        return out(k, col, 0.48 + 0.3 * wear, 0.0, rib * 0.0005)
    if kind == 'spout':
        c, r, m, h = metal_surf(k, lin((176, 176, 172)), 0.28, 77, dirt=0.15)
        tip = sstep(0.05, 0.0, k.u)
        c = mix(c, lin((70, 54, 30)), tip * 0.6)
        return out(k, c, r, m, h)
    if kind == 'pocket':
        return out(k, lin((8, 8, 8)), 0.8)
    if kind == 'lever_steel':
        c, r, m, h = metal_surf(k, lin((160, 160, 156)), 0.3, 78, rust=0.25, dirt=0.2)
        return out(k, c, r, m, h)
    c, r, m, h = metal_surf(k, lin((150, 150, 148)), 0.5, 79, dirt=0.45)                 # stopt aluminium
    pit = fbm(k.Q, 500.0, 80, 2)
    return out(k, c * (0.85 + 0.3 * pit)[..., None], r, m, (pit - 0.5) * 0.0003)


# ================================================================ oya
PUMPS_Y = [G.ISL_ZC - z for z in G.PUMP_Z]          # +2.6 (REGULAR) og -2.6
POSTS_Y = [6.0, -6.0]                                # taksoylene (blir staaende fra den gamle modellen)
YELLOW, CONC, TYRE, OIL = lin((204, 150, 30)), lin((150, 143, 128)), lin((22, 22, 22)), lin((34, 28, 20))


def isl_din(x, y):
    yn = (G.ISL_Z1 - G.ISL_Z0) / 2 - G.ISL_HW
    return G.ISL_HW - np.where(np.abs(y) < yn, np.abs(x), np.hypot(x, np.abs(y) - yn))


def concrete(k, seed):
    x, y, z = k.P
    big = fbm((x, y, 0 * x), 0.9, seed, 4)
    fine = fbm((x, y, z), 60.0, seed + 1, 3)
    agg = fbm((x, y, z), 240.0, seed + 2, 2)
    col = np.broadcast_to(CONC, k.shape + (3,)) * (0.78 + 0.34 * big + 0.16 * (fine - 0.5))[..., None]
    col = col * np.array([1.0, 0.985, 0.95], f32) ** (big[..., None] * 1.5)
    pores = sstep(0.80, 0.86, agg) * sstep(0.45, 0.6, fine)
    col = col * (1 - 0.45 * pores)[..., None]
    hgt = (fine - 0.5) * 0.0008 + (agg - 0.5) * 0.0005 - pores * 0.0012
    return col.astype(f32), np.full(k.shape, 0.86, f32) - 0.06 * fine, hgt


def paint_island(k, _):
    x, y, z = k.P
    col, rough, hgt = concrete(k, 101)
    metal = np.zeros(k.shape, f32)
    din = isl_din(x, y)
    yn = 7.6
    nose_n, nose_s = sstep(yn - 0.1, yn + 0.1, y), sstep(-yn + 0.1, -yn - 0.1, y)
    nose = np.maximum(nose_n, nose_s)
    lumL = fbm((x * 2.0, y * 2.0, 0 * x), 1.0, 102, 4)
    if k.c.kind == 'isl_top':
        broom = fbm((x * 5.0, y * 420.0, 0 * x), 1.0, 103, 2)                       # kostet paa tvers av oya
        hgt += (broom - 0.5) * 0.0009
        col *= (0.95 + 0.1 * broom)[..., None]
        for yj in (-7.0, -4.2, -1.4, 1.4, 4.2, 7.0):                                # sagde fuger
            j = np.exp(-((y - yj) / 0.004) ** 2)
            col *= (1 - 0.75 * j)[..., None]; hgt -= j * 0.004
            col = mix(col, lin((60, 52, 42)), np.exp(-((y - yj) / 0.03) ** 2) * 0.25)
        crk = np.abs(x - 0.25 * np.sin(y * 1.3 + 2.0) - 0.4 * (fbm((y * 3.0, 0 * y, 0 * y), 1.0, 104, 3) - 0.5) + 0.1)
        cm = np.exp(-(crk / 0.003) ** 2) * ((y > -6.3) & (y < -4.4))                # en sprekk fra soylefoten mot fugen
        col *= (1 - 0.7 * cm)[..., None]; hgt -= cm * 0.003
        st = np.zeros(k.shape, f32)
        gl = np.zeros(k.shape, f32)
        for yp in PUMPS_Y:
            foot = np.maximum(np.abs(x) - 0.33, np.abs(y - yp) - 0.50)               # rundt pumpas sokkel: gammel sol og skitt
            st += np.exp(-np.maximum(foot, 0) / 0.045) * 0.55
            for s in (1, -1):
                dd = np.hypot(x - s * 0.40, y - (yp + s * G.D_BOOT_Y))               # drypp under pistolen
                drip = np.exp(-(dd / 0.085) ** 2) * (0.6 + 0.6 * fbm((x * 40, y * 40, 0 * x), 1.0, 105, 3))
                run = np.exp(-((y - (yp + s * G.D_BOOT_Y)) / 0.05) ** 2) * (s * x > 0.40) * (0.4 + 0.6 * fbm((x * 6, y * 90, 0 * x), 1.0, 106, 3))  # renner mot kanten
                st += drip * 0.9 + run * 0.45
                gl += drip * 0.6
                step = np.exp(-(((np.abs(x) - 0.57) / 0.16) ** 2 + ((y - yp) / 0.55) ** 2)) * (s * x > 0)     # der betjenten staar: slitt lyst
                col = mix(col, CONC * 1.12, step * 0.35); rough -= step * 0.12; hgt *= (1 - step * 0.5)
        rack = sstep(0.62, 0.7, fbm((x * 22, y * 22, 0 * x), 1.0, 107, 3)) * (np.abs(x) < 0.26) * (np.abs(y) < 0.56)      # oljedrypp under boksstativet
        st += rack * 0.9; gl += rack * 0.7
        for yq in POSTS_Y:                                                           # rust fra soyleforens plate, renner nedover hellingen (mot nord)
            pl = np.maximum(np.abs(x), np.abs(y - yq)) - 0.26
            ring = np.exp(-(pl / 0.03) ** 2) * (pl > -0.02)
            tail = np.exp(-(np.maximum(np.abs(x) - 0.2, 0) / 0.06) ** 2) * sstep(0.26, 0.32, y - yq) * np.exp(-(y - yq - 0.26) / 0.35) * (0.4 + 0.6 * fbm((x * 50, y * 4, 0 * x), 1.0, 108, 3))
            col = mix(col, lin((120, 62, 30)), np.clip(ring * 0.7 + tail * 0.6, 0, 0.8))
        st = np.clip(st * (0.55 + 0.6 * lumL), 0, 1)
        col = mix(col, OIL, st * 0.85)
        rough = rough * (1 - np.clip(gl, 0, 1) * 0.55 * st) - st * 0.12
        grime = sstep(0.11, 0.064, din) * 0.6                                        # skitt i vinkelen mot staalkanten
        col = mix(col, lin((52, 46, 38)), grime)
        yel = nose * sstep(0.20, 0.10, din) * sstep(0.35, 0.6, fbm((x * 30, y * 30, 0 * x), 1.0, 109, 3) + 0.25)             # gul maling paa nesenes kant, slitt
        col = mix(col, YELLOW, yel * 0.8)
        return out(k, col, np.clip(rough, 0.2, 1), 0.0, hgt)
    # ---- kanten: v gir sonen (betongflate, staalvinkelens leppe, staalets forside, fas, staalets overside)
    vs = k.m['vs']
    v = k.v
    steel = v > vs[1]
    dz = z                                             # dybde under toppen (negativ)
    north = y > 0
    # betongflaten
    yel = nose * sstep(0.5, 0.62, fbm((k.u * 14, dz * 30, 0 * x), 1.0, 110, 3) + 0.42 - 0.3 * sstep(-0.12, -0.26, dz))
    col = mix(col, YELLOW * (0.75 + 0.4 * lumL[..., None]), yel * 0.92)
    splash = sstep(-0.16, -0.29, dz) * (0.5 + 0.5 * fbm((k.u * 8, dz * 10, 0 * x), 1.0, 111, 3))
    col = mix(col, lin((128, 106, 80)), splash * 0.6)
    # dekkgni: bilene kommer inn forbi nordnesa og kjorer langs begge sider; mest paa nesa og ved pumpene
    lane = np.maximum.reduce([np.exp(-((y - yp - 1.2) / 2.2) ** 2) for yp in PUMPS_Y])
    amt = np.clip(nose_n * 1.0 * sstep(8.4, 8.0, y) + (1 - nose) * (0.05 + 0.30 * lane) + nose_s * 0.2, 0, 1)
    sm = fbm((k.u * 0.9, dz * 70.0, 0 * x), 1.0, 112, 4)
    sm2 = fbm((k.u * 9.0, dz * 120.0, 0 * x), 1.0, 113, 3)
    rub = sstep(0.66 - 0.24 * amt, 0.76 - 0.18 * amt, sm * 0.7 + sm2 * 0.3) * sstep(-0.27, -0.20, dz) * amt
    col = mix(col, TYRE, np.clip(rub * 1.15, 0, 0.9))
    rough = rough * (1 - rub * 0.3)
    for yp in PUMPS_Y:                                 # solet renner over kanten under pistolene
        for s in (1, -1):
            run = np.exp(-((y - (yp + s * G.D_BOOT_Y)) / 0.06) ** 2) * (s * x > 0.5) * (0.4 + 0.6 * fbm((k.u * 90, dz * 5, 0 * x), 1.0, 114, 3))
            col = mix(col, OIL, np.clip(run * 0.7, 0, 0.8)); rough = rough * (1 - run * 0.35)
    for yj in (-7.0, -4.2, -1.4, 1.4, 4.2, 7.0):
        j = np.exp(-((y - yj) / 0.004) ** 2) * (~steel) * (np.abs(x) > 0.7)
        col *= (1 - 0.7 * j)[..., None]; hgt -= j * 0.003
    # staalvinkelen: rustbrun, blankslitt paa kanten der dekk og sko treffer, gul paa nesene
    sc, sr, smt, sh = metal_surf(k, lin((96, 88, 80)), 0.5, 115, rust=0.75, dirt=0.3)
    edge = np.exp(-((v - (vs[3] + vs[4]) / 2) / 0.014) ** 2)
    pol = np.clip(edge * (0.35 + 0.9 * amt + 0.5 * np.maximum.reduce([np.exp(-((y - yp) / 0.7) ** 2) for yp in PUMPS_Y])) * (0.5 + 0.8 * sm2), 0, 1)
    sc = mix(sc, lin((178, 176, 170)), pol)
    sr = sr * (1 - pol) + 0.28 * pol
    smt = np.clip(smt + pol, 0, 1)
    ysteel = nose * sstep(0.52, 0.64, fbm((k.u * 20, v * 200, 0 * x), 1.0, 116, 3) + 0.2) * (1 - pol)
    sc = mix(sc, YELLOW, ysteel * 0.9)
    smt = smt * (1 - ysteel)
    srub = sstep(0.60, 0.74, sm * 0.6 + sm2 * 0.4) * amt * (v < vs[3])
    sc = mix(sc, TYRE, np.clip(srub, 0, 0.85))
    smt = smt * (1 - srub)
    weld = np.exp(-((np.mod(k.u, 0.61) - 0.3) / 0.012) ** 2) * np.exp(-((v - (vs[4] + vs[5]) / 2) / 0.012) ** 2)        # proppsveiser i overflensen
    sh = sh + weld * 0.0012
    lip = np.exp(-((v - (vs[1] + vs[2]) / 2) / 0.004) ** 2)
    S3 = steel[..., None]
    col = np.where(S3, sc, col)
    col = col * (1 - 0.5 * lip)[..., None]
    rough = np.where(steel, sr, rough)
    metal = np.where(steel, smt, 0.0)
    hgt = np.where(steel, sh, hgt)
    return out(k, col, np.clip(rough, 0.15, 1), metal, hgt)


# ================================================================ oyas utstyr
def stencil(k, text, u_c, v_c, hgt_m, fnt=FONT, spacing=0.0):
    img = Image.new('L', (k.w, k.h), 0)
    d = ImageDraw.Draw(img)
    ctext(d, ((u_c - k.c.b[0]) * k.s, k.h - (v_c - k.c.b[2]) * k.s), text, font(fnt, hgt_m * k.s), 255, spacing=spacing * k.s)
    return mask_arr(k, img)


def paint_kit(k, _):
    kind = k.c.kind
    Q = k.Q
    if kind == 'bollard':
        x, y, z = k.P
        col = np.broadcast_to(YELLOW, k.shape + (3,)) * (0.85 + 0.3 * fbm(Q, 6.0, 201, 3))[..., None]
        rough = np.full(k.shape, 0.5, f32)
        band = np.exp(-((z - 0.50) / 0.13) ** 2) * np.abs(k.N[0])                     # stotfangerhoyde, mot kjorefeltene (ost og vest)
        scr = fbm((k.u * 4.0, z * 260.0, 0 * z), 1.0, 202, 3)
        sc = sstep(0.62 - 0.25 * band, 0.70 - 0.2 * band, scr) * (0.25 + band)
        tone = fbm((k.u * 9.0, z * 40.0, 0 * z), 1.0, 203, 2)
        col = mix(col, np.where((tone > 0.55)[..., None], lin((150, 30, 26)), TYRE), np.clip(sc, 0, 0.9))
        low = np.exp(-np.maximum(z - 0.012, 0) / 0.07)
        ch = chips(k, np.clip(low + band * 0.8 + sstep(0.86, 0.93, z) * 0.7, 0, 1), 204, 120.0)
        col = mix(col, RUST * (0.6 + 0.8 * fbm(Q, 200.0, 205, 2)[..., None]), ch)
        dust = np.clip(k.v - G.arclen(k.m['prof'])[3], 0, 1) * 8.0
        col = mix(col, lin((150, 128, 98)), np.clip(dust, 0, 0.5))
        return out(k, col, rough + 0.35 * ch + 0.2 * np.clip(dust, 0, 1), 0.0, -ch * 0.0003)
    if kind == 'bollard_plate':
        c, r, m, h = metal_surf(k, lin((110, 100, 90)), 0.55, 206, rust=0.8, dirt=0.4)
        return out(k, c, r, m * 0.5, h)
    if kind in ('drum', ):
        x, y, z = k.P
        inside = k.v > k.m['v_out']
        blue = lin((30, 62, 118))
        col = np.broadcast_to(blue, k.shape + (3,)) * (0.8 + 0.4 * fbm(Q, 5.0, 211, 3))[..., None]
        chalk = (np.clip(-k.N[0], 0, 1) + np.clip(-k.N[1], 0, 1) * 0.7) * (0.6 + 0.4 * fbm(Q, 7.0, 212, 3))    # dunken staar ute i sola sor for taket
        col = mix(col, col.mean(-1, keepdims=True) * 0.6 + 0.3, chalk * 0.6)
        R = k.m['R']
        st = np.maximum(stencil(k, 'TRASH', R * math.pi, 0.47, 0.11, FONT, 0.012), np.maximum(stencil(k, 'TRASH', 0.0, 0.47, 0.11, FONT, 0.012), stencil(k, 'TRASH', 2 * np.pi * R, 0.47, 0.11, FONT, 0.012)))
        st = st * (fbm(Q, 90.0, 213, 3) > 0.32)
        col = mix(col, lin((226, 222, 206)), st * 0.9)
        hoop = np.maximum(np.exp(-((z - 0.30) / 0.03) ** 2), np.exp(-((z - 0.60) / 0.03) ** 2))
        low = np.exp(-np.maximum(z, 0) / 0.06)
        rim = sstep(0.86, 0.90, z)
        drip = sstep(0.55, 0.75, fbm((k.u * 30.0, z * 2.0, 0 * z), 1.0, 214, 3)) * np.maximum(sstep(0.30, 0.10, np.abs(z - 0.18)), sstep(0.30, 0.1, np.abs(z - 0.47))) * 0.6
        ch = chips(k, np.clip(low * 1.1 + hoop * 0.75 + rim * 0.9 + drip, 0, 1), 215, 110.0)
        col = mix(col, RUST * (0.55 + 0.9 * fbm(Q, 180.0, 216, 2)[..., None]), ch)
        dent = fbm(Q, 9.0, 217, 2)
        hgt = (dent - 0.5) * 0.004 * (1 - hoop) - ch * 0.0003
        rough = 0.5 + 0.3 * chalk + 0.35 * ch
        col = np.where(inside[..., None], lin((30, 26, 22)) * (0.6 + 0.8 * fbm(Q, 30.0, 218, 3))[..., None], col)
        return out(k, col, np.where(inside, 0.8, rough), 0.0, np.where(inside, 0, hgt))
    if kind == 'bag':
        w = fbm(Q, 28.0, 221, 4)
        ridge = np.abs(w - 0.5) * 2
        col = np.broadcast_to(lin((14, 14, 15)), k.shape + (3,)) * (0.7 + 0.9 * (1 - ridge))[..., None]
        return out(k, col, 0.30 + 0.25 * ridge, 0.0, (w - 0.5) * 0.006)
    if kind == 'pail':
        inside = k.v > k.m['v_out']
        z = k.P[2]
        c, r, m, h = metal_surf(k, lin((150, 154, 156)), 0.42, 231, rust=0.3, dirt=0.25)
        sp = fbm(Q, 70.0, 232, 2)                                                      # sinkblomster
        c = c * (0.85 + 0.3 * (sp > 0.5))[..., None]
        low = np.exp(-z / 0.03)
        c = mix(c, RUST, np.clip(low * (0.4 + fbm(Q, 60.0, 233, 3)), 0, 0.85)); m = m * (1 - low * 0.8)
        scum = inside * sstep(0.15, 0.17, z) * (0.5 + 0.5 * fbm(Q, 40.0, 234, 3))
        c = mix(c, lin((120, 116, 104)), scum * 0.8); r = r + scum * 0.3; m = m * (1 - scum * 0.8)
        return out(k, c, r, m, h)
    if kind == 'water':
        x, y, z = k.P
        suds = sstep(0.55, 0.7, fbm(Q, 60.0, 235, 3)) * sstep(0.06, 0.10, np.hypot(x, y))
        col = mix(np.broadcast_to(lin((46, 44, 38)), k.shape + (3,)).copy(), lin((170, 170, 160)), suds * 0.7)
        return out(k, col, 0.06 + 0.4 * suds, 0.0, suds * 0.0006)
    if kind == 'wire':
        c, r, m, h = metal_surf(k, lin((120, 120, 118)), 0.4, 236, rust=0.4)
        return out(k, c, r, m, h)
    if kind == 'wood':
        g = fbm((k.u * 4.0, k.v * 220.0, 0 * k.u), 1.0, 237, 3)
        col = np.broadcast_to(lin((150, 108, 62)), k.shape + (3,)) * (0.7 + 0.5 * g)[..., None]
        grip = sstep(0.25, 0.45, k.u)                                                  # morkt av hender oppe paa skaftet
        col = mix(col, lin((70, 50, 32)), grip * 0.5)
        return out(k, col, 0.6 - 0.15 * grip, 0.0, (g - 0.5) * 0.0004)
    if kind == 'sponge':
        p = fbm(Q, 300.0, 238, 2)
        col = np.broadcast_to(lin((176, 150, 60)), k.shape + (3,)) * (0.6 + 0.6 * p)[..., None]
        col = mix(col, lin((60, 52, 40)), sstep(0.4, 0.8, fbm(Q, 40.0, 239, 3)) * 0.6)
        return out(k, col, 0.9, 0.0, (p - 0.5) * 0.002)
    if kind == 'stand':
        red = lin((126, 30, 24))
        col = np.broadcast_to(red, k.shape + (3,)) * (0.8 + 0.4 * fbm(Q, 8.0, 241, 3))[..., None]
        w = 0.25
        if k.P is not None:
            z = k.P[2]
            w = np.exp(-z / 0.08) * 0.9 + np.exp(-((z - 0.60) / 0.05) ** 2) * 0.5 + 0.15      # foten, og der boetta skraper
        ch = chips(k, np.clip(w, 0, 1), 242, 130.0)
        col = mix(col, RUST * (0.6 + 0.8 * fbm(Q, 200.0, 243, 2)[..., None]), ch)
        return out(k, col, 0.45 + 0.4 * ch, 0.0, -ch * 0.0003)
    if kind == 'stand_sign':
        col = np.broadcast_to(lin((232, 228, 212)), k.shape + (3,)).copy()
        f = k.m.get('faces')
        if k.c.typ == 'wrap' and f:
            zc = 1.13 - 1.06                                # v = 0 ved z = 1.06 (bunnfasen er 2 mm)
            for nm in ('+x', '-x'):
                a = stencil(k, 'WINDSHIELD', f[nm], zc + 0.028, 0.040, NARROW, 0.002)
                b = stencil(k, 'SERVICE', f[nm], zc - 0.026, 0.046, FONT, 0.004)
                col = mix(col, lin((150, 30, 26)), a); col = mix(col, lin((26, 44, 96)), b)
            ch = chips(k, 0.3 + 0.6 * sstep(0.02, 0.0, np.minimum(k.v, k.c.b[3] - k.v)), 244, 140.0)
            col = mix(col, RUST, ch)
            return out(k, col * (0.9 + 0.2 * fbm(Q, 20.0, 245, 3))[..., None], 0.35 + 0.4 * ch, 0.0, -ch * 0.0002)
        return out(k, col, 0.4)
    if kind == 'towel_box':
        col = np.broadcast_to(lin((222, 218, 200)), k.shape + (3,)) * (0.88 + 0.2 * fbm(Q, 8.0, 251, 3))[..., None]
        w = 0.2
        f = k.m.get('faces')
        if k.P is not None:
            x, y, z = k.P
            w = np.exp(-np.maximum(z, 0) / 0.03) * 0.9 + np.exp(-((z - 0.27) / 0.012) ** 2) * 0.7 + 0.12       # bunnfalsen og lokkets fuge
            if k.c.typ == 'wrap' and f and k.c.key.endswith('box'):
                a = stencil(k, 'WINDSHIELD', f['+x'], 0.215, 0.030, NARROW, 0.002)
                b = stencil(k, 'TOWELS', f['+x'], 0.165, 0.046, FONT, 0.004)
                c2 = stencil(k, 'PULL DOWN', f['+x'], 0.095, 0.018, NARROW, 0.001)
                col = mix(col, lin((26, 44, 96)), np.maximum(a, b)); col = mix(col, lin((150, 30, 26)), c2)
            run = sstep(0.6, 0.8, fbm((y * 60.0 + x * 60.0, z * 3.0, 0 * z), 1.0, 252, 3)) * sstep(0.27, 0.10, z) * 0.35      # rustrenning under lokket
            col = mix(col, lin((140, 84, 44)), run)
        ch = chips(k, np.clip(w, 0, 1), 253, 150.0)
        col = mix(col, RUST * (0.6 + 0.8 * fbm(Q, 200.0, 254, 2)[..., None]), ch)
        return out(k, col, 0.38 + 0.45 * ch, 0.0, -ch * 0.0003)
    if kind == 'paper':
        fold = np.abs(np.sin(k.u * 2 * np.pi / 0.07))
        col = np.broadcast_to(lin((120, 160, 190)), k.shape + (3,)) * (0.85 + 0.15 * fold)[..., None]
        return out(k, col, 0.92, 0.0, fold * 0.0006)
    if kind == 'pocket':
        return out(k, lin((9, 9, 9)), 0.85)
    c, r, m, h = metal_surf(k, lin((142, 144, 142)), 0.45, 261, rust=0.5, dirt=0.3)       # zinc
    return out(k, c, r, m, h)


PAINTERS = {'island': paint_island, 'disp': paint_disp, 'hose': paint_hose, 'kit': paint_kit}
VARIANT_KINDS = ('body', 'louvre', 'trim', 'face', 'sign', 'plate_grade', 'plate_pay')


def paint_set(name, OUT, log=print):
    S = G.all_geo()[name]
    W, H = S['size']
    BC = np.zeros((H, W, 3), f32); RO = np.full((H, W), 0.6, f32); ME = np.zeros((H, W), f32); NO = np.zeros((H, W, 3), f32); NO[..., 2] = 1
    BC[:] = lin((90, 86, 80))
    variants = {g: {} for g in ('Unleaded', 'Diesel')} if name == 'disp' else {}
    fn = PAINTERS[name]
    def region(k):
        x0, y0, s = k.c.rect
        xa, ya = x0 - PAD, y0 - PAD
        xs, ys = max(0, -xa), max(0, -ya)
        xe, ye = min(k.shape[1], W - xa), min(k.shape[0], H - ya)
        return (slice(ya + ys, ya + ye), slice(xa + xs, xa + xe)), (slice(ys, ye), slice(xs, xe))
    for key, c in sorted(S['charts'].items()):
        k = make_ctx(c)
        col, rough, metal, hgt = fn(k, 'Regular')
        dst, src = region(k)
        gu, gv = np.gradient(hgt, axis=1) * k.s, np.gradient(hgt, axis=0) * k.s
        n = np.stack([-gu, -gv, np.ones_like(gu)], -1)
        n /= np.linalg.norm(n, axis=-1, keepdims=True)
        BC[dst], RO[dst], ME[dst], NO[dst] = col[src], rough[src], metal[src], n[src]
        if variants and c.kind in VARIANT_KINDS:
            for gname in variants:
                variants[gname][key] = (dst, fn(make_ctx(c), gname)[0][src])
    ao_path = os.path.join(OUT, 'ao_%s.npy' % name)
    ao = None
    if os.path.exists(ao_path):
        a = np.load(ao_path)
        if a.shape != (H, W):
            a = np.asarray(Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).resize((W, H), Image.BILINEAR), f32) / 255.0
        ao = np.clip(a, 0, 1) ** 1.0
        ao = 0.22 + 0.78 * ao
        log('  AO ganget inn (%s)' % os.path.basename(ao_path))
    tex = S['tex']
    def save_bc(arr, suffix):
        a = arr * ao[..., None] if ao is not None else arr
        Image.fromarray(srgb8(a)[::-1]).save(os.path.join(OUT, tex + suffix + '_BC.png'))
    save_bc(BC, '')
    for gname, parts in variants.items():
        V = BC.copy()
        for dst, col in parts.values():
            V[dst] = col
        save_bc(V, '_' + gname)
    n8 = (np.clip(NO * 0.5 + 0.5, 0, 1) * 255 + 0.5).astype(np.uint8)[::-1]
    Image.fromarray(n8).save(os.path.join(OUT, tex + '_N.png'))
    dx = n8.copy(); dx[..., 1] = 255 - dx[..., 1]
    Image.fromarray(dx).save(os.path.join(OUT, tex + '_N_DX.png'))
    Image.fromarray((np.clip(RO, 0, 1) * 255 + 0.5).astype(np.uint8)[::-1]).save(os.path.join(OUT, tex + '_R.png'))
    Image.fromarray((np.clip(ME, 0, 1) * 255 + 0.5).astype(np.uint8)[::-1]).save(os.path.join(OUT, tex + '_M.png'))
    log('  %s: %dx%d, %d kart, %.0f px/m' % (tex, W, H, len(S['charts']), S['base'] * S['f']))


if __name__ == '__main__':
    OUT = os.path.abspath(sys.argv[1])
    os.makedirs(OUT, exist_ok=True)
    import time
    for name in (sys.argv[2:] or list(G.SETS)):
        t = time.time()
        paint_set(name, OUT)
        print('  malt %s paa %.1f s' % (name, time.time() - t), flush=True)
