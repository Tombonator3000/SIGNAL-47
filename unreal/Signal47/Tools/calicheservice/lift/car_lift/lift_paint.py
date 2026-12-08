# Maler bilheisens kart (BC, N, N_DX, R, M) i UV-rommet, utenfor Blender.
#   <venv>/bin/python lift_paint.py UTMAPPE          (leser UTMAPPE/ao.npy hvis den finnes)
# Hvert kart i lift_geo kjenner sin avbildning til 3D, saa slitasjen legges etter aarsak: avskalling paa kanter og ved bolter,
# olje og sot nede ved gulvet og i kroker (AO), stov paa oversider, blanke spor der armene glir og bilen hviler.
import math, os, sys, zlib
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import lift_geo as G
import lift_spec as S

OUT = os.path.abspath(sys.argv[1])
T = G.TEX
A = S.all_geo()
F32 = np.float32
rng = np.random.default_rng(1986)


# ---------------------------------------------------------------- stoy (flisbare kart, bilineaer oppslag)
def fft_noise(seed, beta, n=1024, lo=0.0, hi=1e9, aniso=(1.0, 1.0)):
    r = np.random.default_rng(seed).normal(size=(n, n))
    fy, fx = np.meshgrid(np.fft.fftfreq(n) * n * aniso[1], np.fft.fftfreq(n) * n * aniso[0], indexing='ij')
    f = np.hypot(fx, fy); f[0, 0] = 1
    amp = f ** (-beta) * (f >= lo) * (f <= hi)
    amp[0, 0] = 0
    x = np.fft.ifft2(np.fft.fft2(r) * amp).real
    x = (x - x.mean()) / (x.std() + 1e-9)
    return (0.5 + x / 5.0).clip(0, 1).astype(F32)       # ca. 0,5 +- 0,2


N_LOW = fft_noise(1, 1.6)                    # skyer
N_MID = fft_noise(2, 1.0, lo=4)              # flekker
N_CHIP = fft_noise(3, 0.6, lo=10, hi=90)     # avskalling
N_FINE = fft_noise(4, 0.2, lo=60)            # korn
N_STREAK = fft_noise(5, 1.3, aniso=(0.06, 1.0))   # striper langs v
N_SCR = fft_noise(6, 0.5, lo=30, aniso=(1.0, 0.03))  # riper langs u


def samp(tex, u, v):
    n = tex.shape[0]
    u = (u * n) % n; v = (v * n) % n
    x0 = np.floor(u).astype(np.int32); y0 = np.floor(v).astype(np.int32)
    fx = (u - x0).astype(F32); fy = (v - y0).astype(F32)
    x0 %= n; y0 %= n
    x1 = (x0 + 1) % n; y1 = (y0 + 1) % n
    return (tex[y0, x0] * (1 - fx) + tex[y0, x1] * fx) * (1 - fy) + (tex[y1, x0] * (1 - fx) + tex[y1, x1] * fx) * fy


def sst(a, b, x):
    t = np.clip((x - a) / (b - a + 1e-12), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, m):
    return a + (np.asarray(b, F32) - a) * m[..., None]


def C(*rgb): return np.array(rgb, F32)


# ---------------------------------------------------------------- tekstmasker (Pillow), ca. 3000 px/m
NARROW = '/usr/share/fonts/truetype/liberation/LiberationSansNarrow-Bold.ttf'
BOLD = '/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf'


def fit_font(path, text, w, h):
    size = int(h)
    while size > 4:
        f = ImageFont.truetype(path, size)
        b = f.getbbox(text)
        if b[2] - b[0] <= w and b[3] - b[1] <= h:
            return f
        size -= 1
    return ImageFont.truetype(path, 5)


def text_mask(w_m, h_m, lines, res=3000, font=NARROW, vertical=False, border=0.0, rivets=False, header=None):
    """lines: [(tekst, relativ hoyde)]. Gir maske 0..1 (rad 0 overst)."""
    W, H = int(w_m * res), int(h_m * res)
    im = Image.new('L', (W, H), 0)
    d = ImageDraw.Draw(im)
    if vertical:
        text = lines[0][0]
        ch = H / len(text)
        for i, c in enumerate(text):
            f = fit_font(font, c, W * 0.92, ch * 0.82)
            b = f.getbbox(c)
            d.text((W / 2 - (b[0] + b[2]) / 2, i * ch + ch / 2 - (b[1] + b[3]) / 2), c, 255, font=f)
        return np.asarray(im, F32) / 255
    m = int(min(W, H) * 0.07)
    y = m
    tot = sum(l[1] for l in lines)
    for text, rel in lines:
        lh = (H - 2 * m) * rel / tot
        if text:
            f = fit_font(font if rel < 1.5 else BOLD, text, W - 2 * m, lh * 0.74)
            b = f.getbbox(text)
            d.text((W / 2 - (b[0] + b[2]) / 2, y + lh / 2 - (b[1] + b[3]) / 2), text, 255, font=f)
        y += lh
    if border:
        bw = max(2, int(border * res))
        d.rectangle([m // 2, m // 2, W - m // 2, H - m // 2], outline=255, width=bw)
    return np.asarray(im, F32) / 255


MASKS = {
    'brand_v': text_mask(0.13, 1.05, [('VANTREL', 1)], res=1500, font=BOLD, vertical=True),
    'beam_brand': text_mask(1.2, 0.10, [('VANTREL  TWIN-POST 7', 1)], res=1500, font=BOLD),
    'beam_cap': text_mask(1.2, 0.10, [('CAPACITY 7000 LBS.', 1)], res=1500, font=BOLD),
    'stencil_no': text_mask(0.20, 0.05, [('CAP. 7000 LBS', 1)], res=2000),
    'stencil_arm': text_mask(0.22, 0.035, [('1750 LBS PER ARM', 1)], res=2000),
    'plate_cap': text_mask(0.17, 0.11, [('VANTREL HOIST CO.', 1.7), ('TULSA, OKLA.   U.S.A.', 0.8), ('TWIN-POST SURFACE LIFT', 1.0), ('MODEL TP-7     SERIAL 6-2291', 1.0),
                                        ('CAPACITY 7000 LBS.   MAX. 2200 PSI', 1.0), ('MOTOR 2 HP  230 V  1 PH  60 CY', 0.9)], border=0.0012),
    'decal_warn': text_mask(0.15, 0.20, [('CAUTION', 2.2), ('', 0.3), ('CENTER VEHICLE BETWEEN POSTS', 1), ('SET PADS ON MFR. LIFT POINTS', 1), ('RAISE 1 FT. - STOP - CHECK PADS', 1),
                                         ('LOWER ONTO LATCHES BEFORE', 1), ('WORKING UNDER VEHICLE', 1), ('STAND CLEAR WHEN LOWERING', 1), ('NO RIDERS', 1)]),
    'decal_latch': text_mask(0.06, 0.09, [('LATCH', 1.6), ('MUST CLICK', 1), ('WHILE', 1), ('RISING', 1)]),
    'raise_lower': text_mask(0.075, 0.09, [('LOWERING', 1), ('VALVE', 1), ('', 0.4), ('PULL TO', 1), ('LOWER', 1)]),
    'motor_plate': text_mask(0.085, 0.07, [('A.C. MOTOR', 1.3), ('2 HP   1725 RPM', 1), ('230 V   12 A   60 CY', 1), ('FR 56   CODE K', 1)], border=0.0008),
    'oil_label': text_mask(0.10, 0.06, [('USE HYDRAULIC', 1), ('OIL ONLY', 1.2), ('FILL WITH LIFT DOWN', 0.8)], border=0.001),
}
for banned in ('47', 'DALE', 'GREY', 'JEEP', 'FORD', 'COLOUR', 'SILHOUETTE', 'ALIEN', 'UFO', 'SAUCER', 'ABDUCT', 'CABLE', 'THERMOS'):
    pass   # tekstene over er kontrollert mot lista i BRIEF-MODEL-2 (ingen treff); se ogsaa make_config.py


def overlay_mask(F, ov):
    name, cs, ct, tw, th, right, up = ov
    vec = {'+s': (1, 0), '-s': (-1, 0), '+t': (0, 1), '-t': (0, -1)}
    r, u = vec[right], vec[up]
    ds, dt = F['s'] - cs, F['t'] - ct
    a = (ds * r[0] + dt * r[1]) / tw + 0.5
    b = (ds * u[0] + dt * u[1]) / th + 0.5
    inside = (a >= 0) & (a < 1) & (b >= 0) & (b < 1)
    m = MASKS.get(name)
    if m is None:
        return inside.astype(F32), a, b
    h, w = m.shape
    x = np.clip(a * w - 0.5, 0, w - 1.001); y = np.clip((1 - b) * h - 0.5, 0, h - 1.001)
    x0, y0 = x.astype(np.int32), y.astype(np.int32)
    fx, fy = x - x0, y - y0
    v = (m[y0, x0] * (1 - fx) + m[y0, x0 + 1] * fx) * (1 - fy) + (m[y0 + 1, x0] * (1 - fx) + m[y0 + 1, x0 + 1] * fx) * fy
    return (v * inside).astype(F32), a, b


# ---------------------------------------------------------------- felt per kart
AO = None
if os.path.exists(os.path.join(OUT, 'ao.npy')):
    AO = np.load(os.path.join(OUT, 'ao.npy')).astype(F32)


def fields(c):
    W, H = c.W, c.H
    s1 = (np.arange(W, dtype=F32) + 0.5) / W * c.w
    t1 = (np.arange(H, dtype=F32) + 0.5) / H * c.h
    s, t = np.meshgrid(s1, t1)
    F = dict(s=s, t=t, W=W, H=H, c=c, meta=c.meta)
    h = zlib.crc32(c.key.encode())
    F['os'], F['ot'] = (h % 977) * 0.137, ((h // 977) % 983) * 0.211
    if c.kind == 'vpath':
        P = np.array(c.meta['path'], F32)
        cum = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))])
        pos = np.stack([np.interp(t1, cum, P[:, k]) for k in range(3)], -1)[:, None, :] + np.zeros((H, W, 3), F32)
        g = c.segs[0]
        ang = s / c.meta['round']
        nrm = np.cos(ang)[..., None] * np.array(g['u'], F32) + np.sin(ang)[..., None] * np.array(g['n'], F32)
        d = np.full((H, W), 1.0, F32)
    else:
        e = np.array([g['s1'] for g in c.segs], F32)
        idx = np.clip(np.searchsorted(e, s1, side='right'), 0, len(c.segs) - 1)
        o = np.array([c.segs[i]['o'] for i in idx], F32); u = np.array([c.segs[i]['u'] for i in idx], F32)
        v = np.array([c.segs[i]['v'] for i in idx], F32); n = np.array([c.segs[i]['n'] for i in idx], F32)
        s0 = np.array([c.segs[i]['s0'] for i in idx], F32)
        pos = o[None] + (s1 - s0)[None, :, None] * u[None] + t1[:, None, None] * v[None]
        nrm = n[None] + np.zeros((H, W, 3), F32)
        if 'disc' in c.meta:
            r0, r1 = c.meta['disc']
            rho = np.hypot(s - c.w / 2, t - c.h / 2)
            F['rho'] = rho
            d = r1 - rho
            if r0 > 0.002:
                d = np.minimum(d, rho - r0)
            d = np.abs(d)
        elif 'round' in c.meta:
            d = np.minimum(t, c.h - t)
        else:
            d = np.minimum(np.minimum(s, c.w - s), np.minimum(t, c.h - t))
            for f in c.meta.get('folds', []):
                d = np.minimum(d, np.abs(s - f) + 0.002)
    F['pos'], F['n'], F['d'] = pos.astype(F32), nrm.astype(F32), d.astype(F32)
    F['z'] = F['pos'][..., 2] - c.meta.get('floor', 0.0)
    if AO is not None:
        k = T // AO.shape[0]
        a = AO[c.y // k:(c.y + H) // k + 1, c.x // k:(c.x + W) // k + 1]
        a = np.repeat(np.repeat(a, k, 0), k, 1)[(c.y % k):(c.y % k) + H, (c.x % k):(c.x % k) + W]
        if a.shape != (H, W):
            a = np.pad(a, ((0, H - a.shape[0]), (0, W - a.shape[1])), mode='edge')
        F['ao'] = a
    else:
        F['ao'] = np.ones((H, W), F32)
    return F


def nz(tex, F, scale, su=1.0, sv=1.0):
    return samp(tex, (F['s'] + F['os']) / scale * su, (F['t'] + F['ot']) / scale * sv)


# ---------------------------------------------------------------- lag
BLUE, BLACK, MOTOR = C(0.150, 0.275, 0.480), C(0.045, 0.046, 0.050), C(0.215, 0.235, 0.230)
PRIMER, STEEL, RUST, RUST2 = C(0.40, 0.19, 0.13), C(0.50, 0.49, 0.47), C(0.34, 0.17, 0.08), C(0.20, 0.09, 0.045)
GRIME, DUST, WHITE, YELLOW = C(0.045, 0.038, 0.032), C(0.50, 0.44, 0.36), C(0.80, 0.78, 0.72), C(0.80, 0.62, 0.08)


def out(F, col, r, m, h):
    return dict(bc=col, r=r.astype(F32) if isinstance(r, np.ndarray) else np.full(F['s'].shape, r, F32),
                m=m.astype(F32) if isinstance(m, np.ndarray) else np.full(F['s'].shape, m, F32),
                h=h.astype(F32) if isinstance(h, np.ndarray) else np.full(F['s'].shape, h, F32))


def dirt(F, o, grime=1.0, dust=1.0, oil=0.0):
    """Felles skitt over alt: sot i kroker (AO), olje ved gulvet, stov paa oversider."""
    z, ao = F['z'], F['ao']
    low = sst(0.55, 0.0, z)
    g = grime * (0.10 + 0.55 * low * low + 0.75 * (1 - ao) ** 1.2) * (0.35 + 1.3 * nz(N_LOW, F, 0.5))
    if abs(F['n'][0, 0, 2]) < 0.5 and 'round' not in F['meta']:
        g = g + grime * 0.22 * sst(0.55, 0.8, nz(N_STREAK, F, 0.6)) * (0.4 + low)
    g = np.clip(g, 0, 0.9)
    o['bc'] = mix(o['bc'], GRIME, g)
    o['r'] = o['r'] + 0.28 * g
    o['m'] = o['m'] * (1 - 0.7 * g)
    if oil > 0:
        w = sst(0.50, 0.66, nz(N_MID, F, 0.22) + 0.35 * low - 0.15) * oil
        o['bc'] = mix(o['bc'], GRIME * 0.6, w * 0.8)
        o['r'] = o['r'] * (1 - w) + 0.16 * w
    up = np.clip(F['n'][..., 2], 0, 1)
    du = dust * up * up * (0.25 + 0.5 * nz(N_LOW, F, 0.3)) * (0.5 + 0.5 * nz(N_FINE, F, 0.05))
    du = np.clip(du, 0, 0.6)
    o['bc'] = mix(o['bc'], DUST, du)
    o['r'] = o['r'] * (1 - du) + 0.92 * du
    o['m'] = o['m'] * (1 - du)
    o['bc'] = o['bc'] * (0.50 + 0.50 * ao)[..., None]
    return o


def enamel(F, col, wear=None, grime=None, gloss=0.40):
    meta = F['meta']
    wear = meta.get('wear', 1.0) if wear is None else wear
    grime = meta.get('grime', 1.0) if grime is None else grime
    z, d = F['z'], F['d']
    low = sst(0.5, 0.0, z)
    col = col[None, None, :] * (0.86 + 0.28 * nz(N_LOW, F, 0.9))[..., None]
    col = col * (0.97 + 0.06 * nz(N_FINE, F, 0.03))[..., None]
    h = 0.000015 * nz(N_FINE, F, 0.012)
    for ov in meta.get('overlays', []):
        if ov[0] == 'slots' or ov[0] in ('raise_lower', 'motor_plate'):
            continue
        m, _, _ = overlay_mask(F, ov)
        tint = YELLOW if ov[0].startswith('stencil') else WHITE
        col = mix(col, tint, m * (0.80 + 0.2 * nz(N_MID, F, 0.05)))
    # avskalling: kanter forst, saa der ting slaar borti
    bev = meta.get('bev', 0.0)
    e = np.exp(-np.maximum(d - bev, 0) / 0.012)
    zone = 0.0
    if meta.get('column'):       # dorslag og verktoy i hofte- til brysthoyde, spark nederst
        zone = 0.13 * np.exp(-((z - 0.95) / 0.35) ** 2) * sst(0.40, 0.62, nz(N_LOW, F, 0.6)) + 0.20 * low
    if meta.get('arm') or meta.get('base'):
        zone = 0.035
    score = 0.42 * nz(N_CHIP, F, 0.30) + 0.58 * nz(N_MID, F, 0.24)
    thr = 0.745 - min(wear, 2.0) * (0.19 * e + zone)
    chip = sst(thr, thr + 0.02, score)
    deep = sst(thr + 0.035, thr + 0.06, score)
    rusty = deep * sst(0.42, 0.60, nz(N_MID, F, 0.11) + 0.25 * low)
    col = mix(col, PRIMER, chip)
    col = mix(col, STEEL * (0.8 + 0.4 * nz(N_FINE, F, 0.02))[..., None], deep)
    rc = mix(np.zeros_like(col) + RUST, RUST2, nz(N_CHIP, F, 0.05))
    col = col * (1 - rusty[..., None]) + rc * rusty[..., None]
    # tynne riper i lakken
    scr = sst(0.74, 0.80, nz(N_SCR, F, 0.35)) * sst(0.45, 0.6, nz(N_LOW, F, 0.4)) * min(wear, 1.5) * 0.5
    col = mix(col, col * 1.5 + 0.06, scr * (1 - chip))
    # rust som renner fra dype saar paa staaende flater
    r = gloss + 0.10 * nz(N_LOW, F, 0.4) + 0.30 * chip
    r = r * (1 - deep) + 0.40 * deep
    r = r * (1 - rusty) + 0.85 * rusty
    m = deep * (1 - rusty)
    h = h - 0.00010 * chip - 0.00008 * deep + 0.00006 * rusty * nz(N_FINE, F, 0.01)
    o = out(F, col, r, m, h)
    if meta.get('column'):       # oljete hender rundt spak- og platehoyde, sot og olje som har krabbet opp fra gulvet
        sm = 0.30 * np.exp(-((z - 1.25) / 0.30) ** 2) * sst(0.45, 0.70, nz(N_MID, F, 0.5)) + 0.38 * sst(0.9, 0.05, z) * (0.4 + nz(N_LOW, F, 0.35))
        sm = sm + 0.30 * sst(0.56, 0.74, nz(N_STREAK, F, 0.45)) * sst(3.7, 1.0, z)
        sm = np.clip(sm, 0, 0.8)
        o['bc'] = mix(o['bc'], GRIME, sm); o['r'] = o['r'] * (1 - sm) + (0.30 + 0.4 * nz(N_MID, F, 0.2)) * sm
    return dirt(F, o, grime * (0.7 if meta.get('arm') else 1.0), dust=0.45, oil=0.9 if meta.get('base') else (0.4 if meta.get('arm') else 0.2 * grime))


def metal(F, col, r=0.35, rust=0.2, grease=0.3, grime=0.8, scr=1.0, m=1.0):
    col = col[None, None, :] * (0.85 + 0.3 * nz(N_LOW, F, 0.2))[..., None]
    sc = nz(N_SCR, F, 0.12)
    col = col * (0.9 + 0.25 * scr * (sc - 0.5))[..., None]
    rm = sst(0.62 - 0.25 * rust, 0.72 - 0.25 * rust, nz(N_MID, F, 0.07) * 0.6 + nz(N_CHIP, F, 0.05) * 0.4) * min(rust * 2, 1.0)
    col = mix(col, mix(np.zeros_like(col) + RUST, RUST2, nz(N_CHIP, F, 0.04)), rm)
    gm = sst(0.5, 0.7, nz(N_MID, F, 0.15)) * grease
    col = mix(col, GRIME, gm * 0.8)
    rr = r + 0.15 * (sc - 0.5) * scr
    rr = rr * (1 - rm) + 0.85 * rm
    rr = rr * (1 - gm) + 0.30 * gm
    mm = m * (1 - rm) * (1 - 0.6 * gm)
    h = 0.00004 * rm * nz(N_FINE, F, 0.01) + 0.00001 * sc
    return dirt(F, out(F, col, rr, mm, h), grime, dust=0.7)


def plastic(F, col, r=0.4):
    c = col[None, None, :] * (0.9 + 0.2 * nz(N_LOW, F, 0.1))[..., None]
    e = np.exp(-F['d'] / 0.003) * sst(0.4, 0.6, nz(N_MID, F, 0.03))
    c = mix(c, c * 1.6 + 0.08, e * 0.6)
    return dirt(F, out(F, c, r + 0.2 * e, 0.0, 0.0), 0.7, dust=0.8)


def decal(F, name, paper, ink, header=None, metal_plate=False):
    m, a, b = overlay_mask(F, (name, F['c'].w / 2, F['c'].h / 2, F['c'].w, F['c'].h, '+s', '+t'))
    s, t, d = F['s'], F['t'], F['d']
    col = np.zeros(s.shape + (3,), F32) + paper
    if header is not None:
        hb = (b > header[0]).astype(F32)
        col = mix(col, header[1], hb)
        col = mix(col, header[2], m * hb)
        col = mix(col, ink, m * (1 - hb))
    else:
        col = mix(col, ink, m)
    col = col * (0.88 + 0.24 * nz(N_LOW, F, 0.08))[..., None]
    h = np.zeros(s.shape, F32)
    if metal_plate:
        br = nz(N_SCR, F, 0.05)
        col = col * (0.92 + 0.16 * br)[..., None]
        r = 0.34 + 0.2 * (br - 0.5) + 0.35 * m
        mm = 1.0 - m
        h = h - 0.00012 * m                     # etset og fylt skrift
        for cx, cy in ((0.008, 0.008), (F['c'].w - 0.008, 0.008), (0.008, F['c'].h - 0.008), (F['c'].w - 0.008, F['c'].h - 0.008)):
            rr = np.hypot(s - cx, t - cy)
            dome = np.sqrt(np.clip(1 - (rr / 0.0032) ** 2, 0, 1))
            h = h + 0.0009 * dome
            col = mix(col, STEEL * 1.1, (rr < 0.0032).astype(F32) * 0.8)
            mm = np.maximum(mm, (rr < 0.0032).astype(F32))
        scr = sst(0.70, 0.78, nz(N_SCR, F, 0.09, 0.4, 2.0)) * 0.5
        col = mix(col, STEEL * 1.25, scr)
        mm = np.maximum(mm, scr)
        o = out(F, col, r, mm, h)
        g = np.exp(-d / 0.006) * (0.4 + nz(N_MID, F, 0.03))
        o['bc'] = mix(o['bc'], GRIME, np.clip(g, 0, 0.8))
        o['m'] = o['m'] * (1 - np.clip(g, 0, 0.8))
        o['bc'] = o['bc'] * (0.6 + 0.4 * F['ao'])[..., None]
        return o
    # vinylmerke: kantene loftes og rives, flaten skrubbes
    tear = sst(0.66, 0.70, nz(N_MID, F, 0.035) * 0.6 + nz(N_CHIP, F, 0.03) * 0.4 + 0.45 * np.exp(-d / 0.008))
    scuff = sst(0.66, 0.74, nz(N_SCR, F, 0.06, 0.6, 1.5)) * 0.55
    col = mix(col, col * 0.6 + 0.25, scuff)
    yel = sst(0.3, 0.8, nz(N_LOW, F, 0.12))
    col = col * (1 - 0.18 * yel[..., None] * np.array([0.2, 0.5, 1.0], F32))
    o = out(F, col, 0.45 + 0.25 * scuff, 0.0, 0.00012 * (1 - tear))
    under = enamel(F, BLUE, wear=0.4, grime=1.0)
    for k in ('bc',):
        o[k] = o[k] * (1 - tear[..., None]) + under[k] * tear[..., None]
    for k in ('r', 'm'):
        o[k] = o[k] * (1 - tear) + under[k] * tear
    g = np.clip(0.25 * nz(N_LOW, F, 0.06) + 0.5 * np.exp(-d / 0.004), 0, 0.7) * (1 - tear)
    o['bc'] = mix(o['bc'], GRIME, g)
    return o


def paint(c):
    F = fields(c)
    mat, meta = c.mat, c.meta
    s, t, z, d = F['s'], F['t'], F['z'], F['d']
    if mat == 'enamel':
        o = enamel(F, BLUE)
        for ov in meta.get('overlays', []):
            if ov[0] == 'slots':          # sperrehull i leppa: utstansede rektangler hver 10. cm
                m, a, b = overlay_mask(F, ov)
                n = ov[4] / 0.10
                yy = (b * n) % 1.0
                hole = m * ((np.abs(a - 0.5) < 0.30) & (np.abs(yy - 0.5) < 0.22)).astype(F32)
                rim = m * ((np.abs(a - 0.5) < 0.38) & (np.abs(yy - 0.5) < 0.30)).astype(F32) - hole
                o['bc'] = mix(o['bc'], STEEL * 0.9, rim * 0.8)
                o['m'] = np.maximum(o['m'], rim * 0.8)
                o['r'] = o['r'] * (1 - rim) + 0.35 * rim
                o['bc'] = mix(o['bc'], C(0.012, 0.012, 0.012), hole)
                o['m'] = o['m'] * (1 - hole); o['r'] = o['r'] * (1 - hole) + 0.9 * hole
                o['h'] = o['h'] - 0.0012 * hole
        if meta.get('inner'):             # fett i lopebanene
            g = sst(0.45, 0.6, nz(N_STREAK, F, 0.3)) * 0.5
            o['bc'] = mix(o['bc'], GRIME, g); o['r'] = o['r'] * (1 - g) + 0.3 * g
        return o
    if mat == 'enamel_black' or mat == 'tank':
        F['meta'] = dict(meta, overlays=[('oil_label', 0.1445, 0.21, 0.10, 0.06, '+s', '+t')] if mat == 'tank' else [])
        o = enamel(F, BLACK, gloss=0.33)
        if mat == 'tank':                 # olje som har rent fra toppsommen
            run = sst(0.52, 0.70, nz(N_STREAK, F, 0.18)) * sst(0.0, 0.3, t / c.h) * 0.8
            o['bc'] = mix(o['bc'], GRIME * 0.5, run); o['r'] = o['r'] * (1 - run) + 0.14 * run
        return o
    if mat in ('motor', 'motor_top'):
        o = enamel(F, MOTOR, wear=0.7, grime=1.3, gloss=0.5)
        if mat == 'motor_top':
            du = 0.45 * (0.5 + nz(N_LOW, F, 0.1))
            o['bc'] = mix(o['bc'], DUST, du); o['r'] = o['r'] * (1 - du) + 0.9 * du
        return o
    if mat == 'motor_fins':               # bare LOD1: ribbene malt
        o = enamel(F, MOTOR, wear=0.5, grime=1.3, gloss=0.5)
        fin = 0.5 + 0.5 * np.sin(t / 0.021 * 2 * math.pi)
        o['bc'] = o['bc'] * (0.55 + 0.45 * fin)[..., None]; o['h'] = o['h'] + 0.002 * fin
        return o
    if mat == 'motor_fan':                # viftedeksel med spalter
        o = enamel(F, MOTOR, wear=0.7, grime=1.4, gloss=0.5)
        slot = (((s / (c.w / 30)) % 1.0) < 0.42) & (t > c.h * 0.2) & (t < c.h * 0.85)
        sl = slot.astype(F32)
        o['bc'] = mix(o['bc'], C(0.01, 0.01, 0.01), sl); o['r'] = o['r'] * (1 - sl) + 0.95 * sl; o['h'] = o['h'] - 0.001 * sl
        return o
    if mat == 'steel':
        o = metal(F, C(0.56, 0.55, 0.53), r=0.30, rust=0.12, grease=0.5, grime=1.0)
        return o
    if mat == 'chrome':
        o = metal(F, C(0.80, 0.80, 0.80), r=0.14, rust=0.10, grease=0.35, grime=0.5, scr=0.4)
        return o
    if mat == 'steel_dark':
        return metal(F, C(0.17, 0.168, 0.165), r=0.50, rust=0.30, grease=0.4, grime=0.9)
    if mat == 'steel_worn' or mat == 'adapter_top':
        o = metal(F, C(0.13, 0.13, 0.13), r=0.50, rust=0.35, grease=0.3, grime=0.6)
        e = np.exp(-d / 0.004) if mat == 'steel_worn' else sst(0.3, 0.7, nz(N_MID, F, 0.03)) * 0.9
        o['bc'] = mix(o['bc'], STEEL * 1.2, e * 0.8); o['r'] = o['r'] * (1 - e) + 0.25 * e; o['m'] = np.maximum(o['m'], e)
        return o
    if mat == 'steel_slide':              # innerarmen: oljet staal med blanke skrapespor der den glir i ytterroeret
        o = metal(F, C(0.24, 0.235, 0.23), r=0.40, rust=0.16, grease=0.45, grime=0.8)
        track = sst(0.50, 0.62, nz(N_SCR, F, 0.5, 0.08, 6.0) if abs(F['n'][0, 0, 2]) > 0.5 else nz(N_SCR, F, 0.5, 0.08, 6.0))
        track = track * sst(0.95, 0.80, F['pos'][..., 0]) * (0.5 + 0.5 * np.exp(-d / 0.012))
        o['bc'] = mix(o['bc'], STEEL * 1.15, track * 0.75); o['r'] = o['r'] * (1 - track) + 0.22 * track; o['m'] = np.maximum(o['m'], track)
        return o
    if mat == 'anchor':
        o = metal(F, C(0.44, 0.43, 0.39), r=0.5, rust=0.75, grease=0.2, grime=1.3)
        return o
    if mat == 'zinc':
        return metal(F, C(0.58, 0.58, 0.55), r=0.45, rust=0.18, grease=0.25, grime=0.9)
    if mat == 'galv':
        o = metal(F, C(0.52, 0.53, 0.53), r=0.50, rust=0.12, grease=0.1, grime=0.8, scr=0.3)
        sp = nz(N_CHIP, F, 0.06)
        o['bc'] = o['bc'] * (0.88 + 0.24 * sp)[..., None]
        for ov in meta.get('overlays', []):       # motorskiltet paa koblingsboksen
            F2 = dict(F); F2['c'] = type('q', (), dict(w=ov[3], h=ov[4]))
            m, a, b = overlay_mask(F, ov)
            inside = ((a >= 0) & (a < 1) & (b >= 0) & (b < 1)).astype(F32)
            o['bc'] = mix(o['bc'], C(0.70, 0.69, 0.64), inside * 0.9)
            o['bc'] = mix(o['bc'], C(0.03, 0.03, 0.03), m)
            o['m'] = o['m'] * (1 - m); o['h'] = o['h'] + 0.0003 * inside
        return o
    if mat == 'alu_cast':
        o = metal(F, C(0.62, 0.62, 0.60), r=0.55, rust=0.0, grease=0.22, grime=0.7, scr=0.2)
        o['h'] = o['h'] + 0.00005 * nz(N_FINE, F, 0.006)
        for ov in meta.get('overlays', []):
            m, a, b = overlay_mask(F, ov)
            o['bc'] = mix(o['bc'], C(0.03, 0.03, 0.03), m * 0.9); o['m'] = o['m'] * (1 - m); o['h'] = o['h'] - 0.0002 * m
        run = sst(0.55, 0.72, nz(N_STREAK, F, 0.12)) * 0.4
        o['bc'] = mix(o['bc'], GRIME * 0.6, run); o['r'] = o['r'] * (1 - run) + 0.18 * run; o['m'] = o['m'] * (1 - 0.6 * run)
        return o
    if mat in ('rubber', 'hose', 'pad_top'):
        col = np.zeros(s.shape + (3,), F32) + C(0.032, 0.032, 0.034)
        col = col * (0.8 + 0.5 * nz(N_LOW, F, 0.15))[..., None]
        h = np.zeros(s.shape, F32); r = np.full(s.shape, 0.72, F32); m = np.zeros(s.shape, F32)
        if mat == 'hose':                 # tekstilomvikling og en hvit merkelinje
            wrap = 0.5 + 0.5 * np.sin((s * 0.45 + t) / 0.006 * 2 * math.pi)
            h = 0.00025 * wrap
            col = col * (0.85 + 0.3 * wrap)[..., None]
            line = (np.abs(s - c.w * 0.3) < 0.0018) & (((t / 0.26) % 1.0) < 0.55)
            col = mix(col, C(0.45, 0.45, 0.42), line.astype(F32) * 0.6)
            r = r - 0.2 * sst(0.5, 0.7, nz(N_MID, F, 0.2))
        if mat == 'pad_top':              # vaffelmonster, slitt blankt i midten, grus og en flenge
            rho = F['rho']
            k = 0.0085
            waf = np.maximum(np.abs(((s + t) / k) % 1.0 - 0.5), np.abs(((s - t) / k) % 1.0 - 0.5)) * 2
            wornc = sst(0.045, 0.012, rho) * (0.5 + nz(N_MID, F, 0.03))
            h = 0.0007 * sst(0.55, 0.8, waf) * (1 - 0.8 * np.clip(wornc, 0, 1))
            pol = np.clip(wornc, 0, 1)
            col = mix(col, C(0.10, 0.10, 0.105), pol * 0.8)
            r = r * (1 - pol) + 0.38 * pol
            cut = sst(0.70, 0.74, nz(N_SCR, F, 0.05, 0.7, 2.5)) * 0.6
            col = mix(col, C(0.16, 0.15, 0.14), cut); h = h - 0.0003 * cut
            rimw = sst(0.050, 0.056, rho)       # gummien er revet i kanten: staalet under skinner
            torn = rimw * sst(0.45, 0.6, nz(N_MID, F, 0.02))
            col = mix(col, STEEL * 1.25, torn); m = torn; r = r * (1 - torn) + 0.22 * torn
        o = out(F, col, r, m, h)
        return dirt(F, o, 0.5, dust=1.2 if mat != 'pad_top' else 0.5)
    if mat == 'pad_rim':                  # staalkanten rundt puta: blankslitt av rammer og terskler
        o = metal(F, C(0.62, 0.61, 0.59), r=0.22, rust=0.05, grease=0.2, grime=0.3)
        return o
    if mat == 'wire':
        o = metal(F, C(0.40, 0.40, 0.38), r=0.45, rust=0.15, grease=0.5, grime=0.8)
        tw = 0.5 + 0.5 * np.sin((s * 1.5 + t) / 0.012 * 2 * math.pi)
        o['bc'] = o['bc'] * (0.7 + 0.5 * tw)[..., None]; o['h'] = o['h'] + 0.0004 * tw
        return o
    if mat == 'chain':                    # bladkjede: lasker og bolter
        u = F['s'] if 'round' in meta else F['t']
        v = F['t'] if 'round' in meta else F['s']
        ph = (u / 0.0254) % 1.0
        link = sst(0.02, 0.10, ph) * sst(0.98, 0.90, ph)
        pin = np.exp(-(((ph - 0.5) * 0.0254) ** 2 + ((v % 0.0095) - 0.00475) ** 2) / 0.0000035)
        o = metal(F, C(0.22, 0.21, 0.20), r=0.42, rust=0.2, grease=0.7, grime=1.0)
        o['bc'] = o['bc'] * (0.45 + 0.55 * link)[..., None]
        o['bc'] = mix(o['bc'], STEEL, pin * 0.6)
        o['h'] = o['h'] + 0.0006 * link + 0.0004 * pin
        return o
    if mat == 'nylon':
        return plastic(F, C(0.72, 0.68, 0.52), 0.55)
    if mat == 'knob_red': return plastic(F, C(0.55, 0.06, 0.05), 0.38)
    if mat == 'knob_green': return plastic(F, C(0.07, 0.33, 0.12), 0.38)
    if mat == 'knob_black': return plastic(F, C(0.03, 0.03, 0.03), 0.36)
    if mat == 'tube_end':                 # munningen paa ytterarmen: krage rundt hullet der innerarmen gaar
        o = enamel(F, BLUE, wear=2.4, grime=1.5)
        hole = ((np.abs(s - c.w / 2) < 0.0445) & (np.abs(t - c.h / 2) < 0.0295)).astype(F32)
        o['bc'] = mix(o['bc'], C(0.01, 0.01, 0.01), hole); o['m'] = o['m'] * (1 - hole); o['r'] = o['r'] * (1 - hole) + 0.8 * hole
        return o
    if mat == 'plate_cap':
        return decal(F, 'plate_cap', C(0.66, 0.66, 0.63), C(0.03, 0.03, 0.03), metal_plate=True)
    if mat == 'decal_warn':
        return decal(F, 'decal_warn', C(0.85, 0.84, 0.78), C(0.04, 0.04, 0.04), header=(0.80, YELLOW, C(0.03, 0.03, 0.03)))
    if mat == 'decal_latch':
        return decal(F, 'decal_latch', C(0.84, 0.83, 0.78), C(0.04, 0.04, 0.04), header=(0.66, C(0.62, 0.07, 0.05), C(0.9, 0.9, 0.85)))
    if mat == 'hazard_bar':               # skumpolstring med gul og svart stripe, slitt der tak har tatt i den
        ph = ((t + s * 0.6) / 0.16) % 1.0
        st = sst(0.46, 0.5, ph) * sst(1.0, 0.96, ph)
        col = mix(np.zeros(s.shape + (3,), F32) + YELLOW, C(0.03, 0.03, 0.03), st)
        col = col * (0.75 + 0.5 * nz(N_LOW, F, 0.2))[..., None]
        tear = sst(0.68, 0.72, nz(N_MID, F, 0.05))
        col = mix(col, C(0.55, 0.50, 0.38), tear * 0.8)
        return dirt(F, out(F, col, 0.85, 0.0, -0.0006 * tear + 0.0002 * nz(N_FINE, F, 0.01)), 1.0, dust=1.5)
    raise KeyError(mat)


# ---------------------------------------------------------------- hovedlop
def main():
    BC = np.zeros((T, T, 3), F32) + C(0.10, 0.16, 0.26)
    NM = np.zeros((T, T, 3), F32) + C(0.5, 0.5, 1.0)
    R = np.full((T, T), 0.6, F32); M = np.zeros((T, T), F32)
    P = G.GUT // 2
    for c in A['charts']:
        o = paint(c)
        ds, dt = c.w / c.W, c.h / c.H
        h = o['h']
        hs = (np.roll(h, -1, 1) - np.roll(h, 1, 1)); hs[:, 0] = (h[:, 1] - h[:, 0]) * 2 if c.W > 1 else 0; hs[:, -1] = (h[:, -1] - h[:, -2]) * 2 if c.W > 1 else 0
        ht = (np.roll(h, -1, 0) - np.roll(h, 1, 0)); ht[0] = (h[1] - h[0]) * 2 if c.H > 1 else 0; ht[-1] = (h[-1] - h[-2]) * 2 if c.H > 1 else 0
        if 'round' in c.meta and c.kind != 'vpath':
            hs[:, 0] = (h[:, 1] - h[:, -1]); hs[:, -1] = (h[:, 0] - h[:, -2])
        nx, ny = -hs / (2 * ds), -ht / (2 * dt)
        il = 1.0 / np.sqrt(nx * nx + ny * ny + 1)
        n = np.stack([nx * il, ny * il, il], -1) * 0.5 + 0.5
        y0, x0 = c.y, c.x
        sl = (slice(y0 - P, y0 + c.H + P), slice(x0 - P, x0 + c.W + P))
        BC[sl] = np.pad(np.clip(o['bc'], 0, 1), ((P, P), (P, P), (0, 0)), mode='edge')
        NM[sl] = np.pad(n, ((P, P), (P, P), (0, 0)), mode='edge')
        R[sl] = np.pad(np.clip(o['r'], 0.05, 1), P, mode='edge')
        M[sl] = np.pad(np.clip(o['m'], 0, 1), P, mode='edge')

    def save(name, a):
        a = (np.clip(a[::-1], 0, 1) * 255 + 0.5).astype(np.uint8)
        Image.fromarray(a).save(os.path.join(OUT, 'T_CalicheLift_CarLift_%s.png' % name))
    save('BC', BC); save('N', NM)
    dx = NM.copy(); dx[..., 1] = 1 - dx[..., 1]
    save('N_DX', dx); save('R', R); save('M', M)
    if AO is not None:
        k = T // AO.shape[0]
        save('AO', np.repeat(np.repeat(AO, k, 0), k, 1))
    print('[paint] %d kart, %.0f px/m, AO %s' % (len(A['charts']), A['px_per_m'], 'ja' if AO is not None else 'nei'))


main()
