"""Tegnemotoren for vareetikettene: trykkplater i millimeter, feilregistrert trykk, høyde, ruhet og metall per lapp.

Hver etikett bygges av to eller tre trykkplater (én per trykkfarge). Platene legges på papiret med et lite sideveis
avvik hver, slik et raskt offsettrykk fra 1986 ser ut. All tekst går gjennom ok(), som stopper forbudte ord.
Koordinater: millimeter, origo øverst til venstre i lappen, y nedover.
"""
import math
import random
import zlib

import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFont

import goods_spec as G

FDIR = '/usr/share/fonts/opentype/urw-base35/'
FONTS = dict(sans='NimbusSans-Bold', sansr='NimbusSans-Regular', sansi='NimbusSans-BoldItalic', narrow='NimbusSansNarrow-Bold', narrowr='NimbusSansNarrow-Regular',
             gothic='URWGothic-Demi', gothicr='URWGothic-Book', book='URWBookman-Demi', booki='URWBookman-DemiItalic', cent='C059-Bold', centi='C059-BdIta',
             script='Z003-MediumItalic', pal='P052-BoldItalic', mono='NimbusMonoPS-Bold', roman='NimbusRoman-Bold')
BANNED = ('47', 'dale', 'grey', 'jeep', 'ford', 'colour', 'silhouette', 'alien', 'ufo', 'saucer', 'abduct', 'cable', 'thermos')
TEXTS = {}
_fc = {}


def ok(s, where=''):
    low = s.lower()
    for b in BANNED:
        assert b not in low, 'forbudt ord %r i %r' % (b, s)
    TEXTS.setdefault(where, []).append(s)
    return s


def code(rng, fmt, *ranges):
    """Tilfeldig partinummer uten forbudte sifre: trekkes på nytt til teksten er lov."""
    while True:
        t = fmt % tuple(rng.randint(a, b) for a, b in ranges)
        if not any(b in t.lower() for b in BANNED):
            return t


def font(name, px):
    k = (name, int(px))
    if k not in _fc:
        _fc[k] = ImageFont.truetype(FDIR + FONTS[name] + '.otf', max(4, int(px)))
    return _fc[k]


def vnoise(h, w, cell, rng, octaves=3):
    """Glatt støy 0..1 (h x w), cell = største celle i piksler."""
    out = np.zeros((h, w), np.float32)
    amp, tot = 1.0, 0.0
    for o in range(octaves):
        c = max(2.0, cell / (2 ** o))
        gh, gw = int(h / c) + 2, int(w / c) + 2
        g = rng.random((gh, gw)).astype(np.float32)
        im = Image.fromarray(g, 'F').resize((w, h), Image.BICUBIC)
        out += np.asarray(im, np.float32) * amp
        tot += amp
        amp *= 0.5
    return np.clip(out / tot, 0, 1)


class Mask:
    """Én trykkplate eller maske (L-bilde). 255 = farge."""

    def __init__(s, art, where=''):
        s.a = art
        s.k = art.k
        s.im = Image.new('L', (art.W, art.H), 0)
        s.d = ImageDraw.Draw(s.im)
        s.where = where or art.key

    def P(s, x, y):
        return (x * s.k, y * s.k)

    def fill(s, v=255):
        s.d.rectangle((0, 0, s.a.W, s.a.H), fill=v)
        return s

    def rect(s, x, y, w, h, fill=255, r=0.0, outline=None, width=0.0):
        box = (x * s.k, y * s.k, (x + w) * s.k, (y + h) * s.k)
        kw = dict(fill=fill) if outline is None else dict(outline=outline, width=max(1, int(width * s.k)))
        if r > 0:
            s.d.rounded_rectangle(box, radius=r * s.k, **kw)
        else:
            s.d.rectangle(box, **kw)
        return s

    def ellipse(s, cx, cy, rx, ry=None, fill=255, outline=None, width=0.0):
        ry = rx if ry is None else ry
        box = ((cx - rx) * s.k, (cy - ry) * s.k, (cx + rx) * s.k, (cy + ry) * s.k)
        if outline is None:
            s.d.ellipse(box, fill=fill)
        else:
            s.d.ellipse(box, outline=outline, width=max(1, int(width * s.k)))
        return s

    def poly(s, pts, fill=255):
        s.d.polygon([s.P(*p) for p in pts], fill=fill)
        return s

    def line(s, pts, width=0.3, fill=255):
        s.d.line([s.P(*p) for p in pts], fill=fill, width=max(1, int(round(width * s.k))), joint='curve')
        return s

    def burst(s, cx, cy, r0, r1, n, fill=255, rot=0.0):
        pts = []
        for i in range(2 * n):
            a = rot + math.pi * i / n
            r = r1 if i % 2 == 0 else r0
            pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
        return s.poly(pts, fill)

    def rays(s, cx, cy, r, n, fill=255, rot=0.0, duty=0.5):
        for i in range(n):
            a0 = rot + 2 * math.pi * i / n
            a1 = a0 + 2 * math.pi / n * duty
            s.poly([(cx, cy), (cx + r * math.cos(a0), cy + r * math.sin(a0)), (cx + r * math.cos(a1), cy + r * math.sin(a1))], fill)
        return s

    def text(s, x, y, txt, fnt='sans', size=4.0, anchor='mm', fill=255, maxw=None, angle=0.0, track=0.0):
        """size = skriftstørrelse i mm (em). maxw krymper skriften til bredden. angle i grader mot klokka. track = ekstra mm mellom tegn."""
        txt = ok(txt, s.where)
        px = size * s.k
        f = font(fnt, px)

        def width(f_):
            return sum(f_.getlength(c) for c in txt) + track * s.k * (len(txt) - 1) if track else f_.getlength(txt)

        if maxw:
            wd = width(f)
            if wd > maxw * s.k:
                px *= maxw * s.k / wd
                f = font(fnt, px)
        if not angle and not track:
            s.d.text(s.P(x, y), txt, font=f, fill=fill, anchor=anchor)
            return s
        wd = int(width(f)) + 8
        asc, desc = f.getmetrics()
        tmp = Image.new('L', (wd, asc + desc + 8), 0)
        td = ImageDraw.Draw(tmp)
        if track:
            cx_ = 4.0
            for c in txt:
                td.text((cx_, 4), c, font=f, fill=255)
                cx_ += f.getlength(c) + track * s.k
        else:
            td.text((4, 4), txt, font=f, fill=255)
        bb = tmp.getbbox()
        if not bb:
            return s
        tmp = tmp.crop(bb)
        if angle:
            tmp = tmp.rotate(angle, expand=True, resample=Image.BICUBIC)
        X, Y = s.P(x, y)
        ax = dict(l=0.0, m=0.5, r=1.0)[anchor[0]]
        ay = dict(t=0.0, m=0.5, b=1.0, s=1.0, a=0.0)[anchor[1]]
        s.stamp(tmp, int(X - tmp.width * ax), int(Y - tmp.height * ay), fill)
        return s

    def stamp(s, tmp, px, py, fill=255):
        if fill:
            lay = Image.new('L', s.im.size, 0)
            lay.paste(tmp.point(lambda v: v * fill // 255), (px, py))
            s.im = ImageChops.lighter(s.im, lay)
        else:
            lay = Image.new('L', s.im.size, 0)
            lay.paste(tmp, (px, py))
            s.im = ImageChops.subtract(s.im, lay)
        s.d = ImageDraw.Draw(s.im)

    def arc_text(s, cx, cy, r, txt, fnt='sans', size=3.0, mid=90.0, fill=255, track=0.0, inside=False):
        """Tekst langs en bue. mid = vinkelen (grader, 90 = øverst) der tekstens midte står. inside: lest nedenfra (bunnen av en ring)."""
        txt = ok(txt, s.where)
        f = font(fnt, size * s.k)
        ws = [f.getlength(c) / s.k + track for c in txt]
        tot = sum(ws)
        asc, desc = f.getmetrics()
        a = math.radians(mid) + (tot / 2 / r) * (-1 if inside else 1)
        for c, wc in zip(txt, ws):
            da = wc / r
            am = a - da / 2 if not inside else a + da / 2
            if c != ' ':
                tmp = Image.new('L', (int(f.getlength(c)) + 6, asc + desc + 6), 0)
                ImageDraw.Draw(tmp).text((3, 3), c, font=f, fill=255)
                rot = math.degrees(am) - 90 if not inside else math.degrees(am) + 90
                tmp = tmp.rotate(rot, expand=True, resample=Image.BICUBIC)
                rr = r + (asc * 0.36 / s.k) * (1 if not inside else -1)
                X, Y = (cx + rr * math.cos(am)) * s.k, (cy - rr * math.sin(am)) * s.k
                s.stamp(tmp, int(X - tmp.width / 2), int(Y - tmp.height / 2), fill)
            a = a - da if not inside else a + da
        return s

    def greek(s, x, y, w, lines, lead=1.5, th=0.45, rng=None, fill=255):
        """Brødtekst som bare leses som linjer (ingredienser, bruksanvisning)."""
        rng = rng or s.a.rng
        for i in range(lines):
            L = w * (rng.uniform(0.55, 0.8) if i == lines - 1 else rng.uniform(0.9, 1.0))
            xx = x
            while xx < x + L:
                wl = rng.uniform(1.2, 4.5)
                s.rect(xx, y + i * lead, min(wl, x + L - xx), th, fill)
                xx += wl + 0.7
        return s

    def barcode(s, x, y, w, h, fill=255):
        rng = s.a.rng
        xx = x
        while xx < x + w:
            bw = rng.choice((0.33, 0.33, 0.66, 0.99))
            if rng.random() < 0.55:
                s.rect(xx, y, bw, h * (1.0 if 0.12 * w < xx - x < 0.88 * w and abs(xx - x - w / 2) > 0.04 * w else 1.12), fill)
            xx += bw
        dig = ''
        while len(dig) < 10:
            c = str(rng.randint(0, 9))
            if (dig[-1:] + c) != '47':
                dig += c
        s.text(x + w / 2, y + h * 1.13 + 0.2, ok(dig[:5] + ' ' + dig[5:], s.where), 'sansr', min(2.6, h * 0.22), 'ma', fill)
        return s

    def np(s, off=(0.0, 0.0), blur=0.0):
        im = s.im
        if off[0] or off[1]:
            im = ImageChops.offset(im, int(round(off[0] * s.k)), int(round(off[1] * s.k)))
        if blur:
            from PIL import ImageFilter
            im = im.filter(ImageFilter.GaussianBlur(blur * s.k))
        return np.asarray(im, np.float32) / 255.0


class Art:
    def __init__(s, key, paper=(0.93, 0.90, 0.82), rough=0.75, metal=0.0, ss=3):
        p = G.PATCH[key]
        s.key = key
        s.wmm, s.hmm = p['w'] * 1000.0, p['h'] * 1000.0
        s.w, s.h = int(math.ceil(p['w'] * p['ppm'])), int(math.ceil(p['h'] * p['ppm']))
        s.ss = ss
        s.k = p['ppm'] / 1000.0 * ss
        s.W, s.H = s.w * ss, s.h * ss
        s.rgb = np.empty((s.H, s.W, 3), np.float32)
        s.rgb[:] = paper
        s.hgt = np.zeros((s.H, s.W), np.float32)            # millimeter
        s.r = np.full((s.H, s.W), rough, np.float32)
        s.m = np.full((s.H, s.W), metal, np.float32)
        seed = zlib.crc32(key.encode()) ^ G.SEED
        s.rng = random.Random(seed)
        s.nrng = np.random.default_rng(seed)
        s.nplates = 0

    def mask(s, where=''):
        return Mask(s, where)

    def grid(s):
        """x og y i millimeter for hvert arbeidspiksel."""
        y, x = np.mgrid[0:s.H, 0:s.W].astype(np.float32)
        return (x + 0.5) / s.k, (y + 0.5) / s.k

    def ink(s, mask, color, off=None, mul=True, alpha=1.0, rough=None, metal=None, h=None, blur=0.0):
        """Legg en plate på arket. mul: gjennomskinnelig trykkfarge (multipliseres); ellers dekkende. off None: tilfeldig feilregistrering."""
        if off is None:
            off = (0.0, 0.0) if s.nplates == 0 else (s.rng.uniform(-0.42, 0.42), s.rng.uniform(-0.36, 0.36))
        s.nplates += 1
        m = (mask.np(off, blur) if isinstance(mask, Mask) else mask) * alpha
        c = np.asarray(color, np.float32)
        if mul:
            s.rgb *= 1.0 - m[..., None] * (1.0 - c)
        else:
            s.rgb += m[..., None] * (c - s.rgb)
        if rough is not None:
            s.r += m * (rough - s.r)
        if metal is not None:
            s.m += m * (metal - s.m)
        if h is not None:
            s.hgt += m * h
        return m

    def set(s, m, color=None, rough=None, metal=None, h=None):
        if color is not None:
            s.rgb += m[..., None] * (np.asarray(color, np.float32) - s.rgb)
        if rough is not None:
            s.r += m * (rough - s.r)
        if metal is not None:
            s.m += m * (metal - s.m)
        if h is not None:
            s.hgt += m * h

    def fibre(s, amp=0.02, cell=1.2):
        """Papir- eller pappstruktur: svak lyshetsstøy."""
        n = vnoise(s.H, s.W, cell * s.k, s.nrng, 2) - 0.5
        s.rgb *= 1.0 + n[..., None] * amp * 2
        return s

    def sticker(s, x, y, cents, angle=None, color=(0.97, 0.93, 0.62), w=13.0, h=8.5):
        """Prislapp fra prispistol: liten lapp med pris, litt skjev. Høyde 0,08 mm."""
        if cents is None:
            return s
        angle = s.rng.uniform(-7, 7) if angle is None else angle
        tmpa = Art.__new__(Art)
        tmpa.k, tmpa.W, tmpa.H, tmpa.key, tmpa.rng = s.k, int(w * s.k) + 4, int(h * s.k) + 4, s.key, s.rng
        body, txt = Mask(tmpa, 'sticker'), Mask(tmpa, 'sticker')
        body.rect(0.3, 0.3, w - 0.6, h - 0.6, r=1.3)
        price = ('.%02d' % cents) if cents < 100 else ('%d.%02d' % (cents // 100, cents % 100))
        txt.text(w - 1.3, h * 0.60, price, 'mono', h * 0.70, 'rm', maxw=w - 5.2)
        txt.text(1.3, h * 0.62, '$', 'mono', h * 0.42, 'lm')
        txt.rect(1.2, 1.1, w - 2.4, 0.35)
        lay_b, lay_t = Image.new('L', (s.W, s.H), 0), Image.new('L', (s.W, s.H), 0)
        rb = body.im.rotate(angle, expand=True, resample=Image.BICUBIC)
        rt = txt.im.rotate(angle, expand=True, resample=Image.BICUBIC)
        px, py = int(x * s.k - rb.width / 2), int(y * s.k - rb.height / 2)
        lay_b.paste(rb, (px, py))
        lay_t.paste(rt, (px, py))
        mb, mt = np.asarray(lay_b, np.float32) / 255, np.asarray(lay_t, np.float32) / 255
        s.set(mb, color, rough=0.62, metal=0.0, h=0.08)
        s.set(mt * 0.85, (0.30, 0.12, 0.42))
        return s

    def edge_scuff(s, amt=0.5, width=1.6, color=(0.86, 0.84, 0.78), sides='tblr', seedcell=3.0):
        """Slitasje der pakka gnis mot naboer og hyllekant: ujevn lys kant, ruere."""
        X, Y = s.grid()
        d = np.full((s.H, s.W), 1e3, np.float32)
        if 'l' in sides: d = np.minimum(d, X)
        if 'r' in sides: d = np.minimum(d, s.wmm - X)
        if 't' in sides: d = np.minimum(d, Y)
        if 'b' in sides: d = np.minimum(d, s.hmm - Y)
        n = vnoise(s.H, s.W, seedcell * s.k, s.nrng, 3)
        m = np.clip((width * (0.35 + 1.3 * n) - d) / (width * 0.6), 0, 1) * amt
        s.set(m, color, rough=0.85)
        return s

    def dust(s, amt=0.25, color=(0.62, 0.58, 0.50)):
        """Støv på en flate som vender opp: jevnt lag med svake flekker, mest i hjørnene."""
        X, Y = s.grid()
        n = vnoise(s.H, s.W, 9 * s.k, s.nrng, 3)
        e = np.minimum(np.minimum(X, s.wmm - X), np.minimum(Y, s.hmm - Y))
        m = amt * (0.45 + 0.55 * n) * (0.7 + 0.5 * np.exp(-e / 6.0))
        s.set(np.clip(m, 0, 1), color, rough=0.9)
        return s

    def done(s):
        ss = s.ss

        def down(a):
            if a.ndim == 3:
                return a.reshape(s.h, ss, s.w, ss, 3).mean((1, 3))
            return a.reshape(s.h, ss, s.w, ss).mean((1, 3))

        return dict(rgb=np.clip(down(s.rgb), 0, 1), hgt=down(s.hgt), r=np.clip(down(s.r), 0.02, 1), m=np.clip(down(s.m), 0, 1))
