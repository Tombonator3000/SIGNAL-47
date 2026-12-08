"""sfpaint: malerverktoey for storefront og neon_signs (numpy + Pillow, kjoeres i venv, ikke i Blender). Eget arbeid.

Et lerret per atlas: BC (sRGB), A (alfa, valgfri), HT (hoeyde -> normalkart), R (ruhet), M (metall). Oeyene males hver
for seg etter slag; slitasje legges der aarsaken er (kanter, grep, renning), store flater holdes rolige.
Samme fil ligger i lift/storefront/ og lift/neon_signs/.
"""
import math
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
import sfkit as K

FD = '/usr/share/fonts/opentype/urw-base35/'
FONTS = dict(sans=FD + 'NimbusSans-Bold.otf', sansr=FD + 'NimbusSans-Regular.otf', narrow=FD + 'NimbusSansNarrow-Bold.otf', serif=FD + 'NimbusRoman-Bold.otf',
             script=FD + 'Z003-MediumItalic.otf', bookman=FD + 'URWBookman-DemiItalic.otf', bookd=FD + 'URWBookman-Demi.otf', gothic=FD + 'URWGothic-Demi.otf',
             mono=FD + 'NimbusMonoPS-Bold.otf', century=FD + 'C059-BdIta.otf', centb=FD + 'C059-Bold.otf')


def hexc(h):
    return np.array([(h >> 16) & 255, (h >> 8) & 255, h & 255], float) / 255.0


def noise(h, w, cell, rng, octaves=3):
    """Verdistoey 0..1, cell = stoerste kornstoerrelse i piksler."""
    out = np.zeros((h, w))
    amp, tot = 1.0, 0.0
    for o in range(octaves):
        c = max(1.0, cell / (2 ** o))
        gh, gw = int(h / c) + 3, int(w / c) + 3
        g = rng.random((gh, gw))
        im = Image.fromarray((g * 255).astype(np.uint8)).resize((int(gw * c), int(gh * c)), Image.BICUBIC)
        a = np.asarray(im, float)[:h, :w] / 255.0
        if a.shape != (h, w):
            a = np.pad(a, ((0, h - a.shape[0]), (0, w - a.shape[1])), mode='edge')
        out += a * amp
        tot += amp
        amp *= 0.5
    return out / tot


class Canvas:
    def __init__(s, atlas, base=(0.5, 0.5, 0.5), rough=0.6, metal=0.0, alpha=False, seed=1986):
        s.at = atlas
        H, W = atlas.H, atlas.W
        s.bc = np.ones((H, W, 3)) * np.array(base)
        s.r = np.ones((H, W)) * rough
        s.m = np.ones((H, W)) * metal
        s.ht = np.zeros((H, W))
        s.a = np.zeros((H, W)) if alpha else None
        s.rng = np.random.default_rng(seed)

    def sl(s, isl):
        return (slice(isl.y, isl.y + isl.h), slice(isl.x, isl.x + isl.w))

    def fill(s, isl, col, rough=None, metal=None, bleed=3):
        y0, y1, x0, x1 = max(0, isl.y - bleed), min(s.at.H, isl.y + isl.h + bleed), max(0, isl.x - bleed), min(s.at.W, isl.x + isl.w + bleed)
        s.bc[y0:y1, x0:x1] = col
        if rough is not None:
            s.r[y0:y1, x0:x1] = rough
        if metal is not None:
            s.m[y0:y1, x0:x1] = metal

    def mix(s, isl, mask, col=None, rough=None, metal=None, height=None, alpha=None):
        """mask: (h, w) 0..1 i oeyas piksler (rad 0 = oeyas topp)."""
        sl = s.sl(isl)
        mask = np.clip(mask, 0, 1)
        if col is not None:
            s.bc[sl] = s.bc[sl] * (1 - mask[..., None]) + np.asarray(col) * mask[..., None]
        if rough is not None:
            s.r[sl] = s.r[sl] * (1 - mask) + rough * mask
        if metal is not None:
            s.m[sl] = s.m[sl] * (1 - mask) + metal * mask
        if height is not None:
            s.ht[sl] += mask * height
        if alpha is not None and s.a is not None:
            s.a[sl] = s.a[sl] * (1 - mask) + alpha * mask

    def tone(s, isl, amount, cell=24, octaves=3):
        """Rolig lys/moerk-variasjon."""
        sl = s.sl(isl)
        n = noise(isl.h, isl.w, cell, s.rng, octaves) - 0.5
        s.bc[sl] = np.clip(s.bc[sl] * (1 + n[..., None] * amount), 0, 1)
        return n

    def mask_text(s, isl, text, font, size_px, pos=(0.5, 0.5), anchor='mm', angle=0.0, spacing=0, stroke=0):
        K.say(text)
        im = Image.new('L', (isl.w, isl.h), 0)
        d = ImageDraw.Draw(im)
        f = ImageFont.truetype(FONTS.get(font, font), max(4, int(round(size_px))))
        xy = (pos[0] * isl.w, (1 - pos[1]) * isl.h)
        # krymp teksten saa den faar plass i oeya (sentrert: to ganger avstanden til naermeste kant)
        room = (2 * min(pos[0], 1 - pos[0]) if anchor[0] == 'm' else (1 - pos[0])) * isl.w * 0.93
        need = d.textlength(text, font=f) + spacing * max(0, len(text) - 1)
        if not angle and need > room > 8:
            f = ImageFont.truetype(FONTS.get(font, font), max(4, int(size_px * room / need)))
        if angle:
            big = Image.new('L', (isl.w * 2, isl.h * 2), 0)
            d2 = ImageDraw.Draw(big)
            d2.text((isl.w, isl.h), text, fill=255, font=f, anchor=anchor, stroke_width=stroke)
            big = big.rotate(angle, resample=Image.BICUBIC, center=(isl.w, isl.h))
            im.paste(big.crop((int(isl.w - xy[0]), int(isl.h - xy[1]), int(isl.w - xy[0]) + isl.w, int(isl.h - xy[1]) + isl.h)))
        elif spacing:
            # sperret tekst: bokstav for bokstav
            wd = [d.textlength(ch, font=f) for ch in text]
            tot = sum(wd) + spacing * (len(text) - 1)
            x = xy[0] - tot / 2 if anchor[0] == 'm' else xy[0]
            for ch, w_ in zip(text, wd):
                d.text((x, xy[1]), ch, fill=255, font=f, anchor='l' + anchor[1], stroke_width=stroke)
                x += w_ + spacing
        else:
            d.text(xy, text, fill=255, font=f, anchor=anchor, stroke_width=stroke)
        return np.asarray(im, float) / 255.0

    def text(s, isl, text, font, size_px, col, pos=(0.5, 0.5), anchor='mm', angle=0.0, spacing=0, stroke=0, opacity=1.0, height=None, shadow=None, **kw):
        m = s.mask_text(isl, text, font, size_px, pos, anchor, angle, spacing, stroke)
        if shadow is not None:
            sc, dx, dy = shadow
            sh = np.roll(np.roll(m, int(dy), 0), int(dx), 1)
            s.mix(isl, sh * opacity, sc, **kw)
        s.mix(isl, m * opacity, col, height=height, **kw)
        return m

    def shape(s, isl, draw_fn, blur=0.0):
        """draw_fn(ImageDraw, w, h) tegner hvitt paa svart; gir maske."""
        im = Image.new('L', (isl.w, isl.h), 0)
        draw_fn(ImageDraw.Draw(im), isl.w, isl.h)
        if blur:
            im = im.filter(ImageFilter.GaussianBlur(blur))
        return np.asarray(im, float) / 255.0

    def edge_mask(s, isl, px, noise_cell=6):
        """Maske langs oeyas rand (slitte kanter)."""
        yy, xx = np.mgrid[0:isl.h, 0:isl.w]
        d = np.minimum(np.minimum(xx, isl.w - 1 - xx), np.minimum(yy, isl.h - 1 - yy))
        n = noise(isl.h, isl.w, noise_cell, s.rng, 2)
        return np.clip(1 - d / (px * (0.4 + 1.2 * n)), 0, 1)

    def save(s, out, tset, normal_scale=2.0, alpha_into_bc=False):
        os.makedirs(out, exist_ok=True)
        bc = (np.clip(s.bc, 0, 1) * 255 + 0.5).astype(np.uint8)
        if alpha_into_bc and s.a is not None:
            a = (np.clip(s.a, 0, 1) * 255 + 0.5).astype(np.uint8)
            Image.fromarray(np.dstack([bc, a]), 'RGBA').save(os.path.join(out, tset + '_BC.png'))
        else:
            Image.fromarray(bc, 'RGB').save(os.path.join(out, tset + '_BC.png'))
        Image.fromarray((np.clip(s.r, 0, 1) * 255 + 0.5).astype(np.uint8), 'L').save(os.path.join(out, tset + '_R.png'))
        Image.fromarray((np.clip(s.m, 0, 1) * 255 + 0.5).astype(np.uint8), 'L').save(os.path.join(out, tset + '_M.png'))
        h = s.ht
        dx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * 0.5 * normal_scale
        dy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * 0.5 * normal_scale     # bildets y gaar ned
        nz = 1.0 / np.sqrt(dx * dx + dy * dy + 1.0)
        nx, ny_gl = -dx * nz, dy * nz          # OpenGL: +Y opp i UV = minus bildets y
        for suf, g in (('_N', ny_gl), ('_N_DX', -ny_gl)):
            n = np.dstack([nx * 0.5 + 0.5, g * 0.5 + 0.5, nz * 0.5 + 0.5])
            Image.fromarray((np.clip(n, 0, 1) * 255 + 0.5).astype(np.uint8), 'RGB').save(os.path.join(out, tset + suf + '.png'))


# ------------------------------------------------------------------ ferdige overflater
def metal_island(C, isl, base, rough=0.42, metal=1.0, streak=0.10, grime=0.25, chalk=0.15, down=None):
    """Anodisert/galvanisert profil: rolig flate, vertikale renner, skitt nederst, kalking; baandkanter slitt blanke.
    down: (du, dv) retning tyngdekraften har i oeyas piksler (x hoeyre, y ned). Regnes ut fra baandene om ikke gitt."""
    rng = C.rng
    C.fill(isl, base, rough, metal)
    n = C.tone(isl, 0.10, cell=40)
    h, w = isl.h, isl.w
    ax = np.asarray(isl.axis if isl.axis is not None else (0, 0, 1), float)
    vertical = abs(ax[2]) > 0.7
    # renner: langs u for staaende profiler, langs v for liggende
    if vertical:
        col = noise(h, max(2, w // 60), 2, rng, 1)
        col = np.asarray(Image.fromarray((col * 255).astype(np.uint8)).resize((w, h), Image.BILINEAR), float) / 255.0
        line = noise(h, 1, 1.5, rng, 1)
        line = np.repeat(line, w, 1)
        s_ = (line - 0.5) * 2 * (0.5 + col)
    else:
        col = noise(max(2, h // 40), w, 2, rng, 1)
        col = np.asarray(Image.fromarray((col * 255).astype(np.uint8)).resize((w, h), Image.BILINEAR), float) / 255.0
        line = noise(1, w, 1.5, rng, 1)
        line = np.repeat(line, h, 0)
        s_ = (line - 0.5) * 2 * (0.5 + col)
    sl = C.sl(isl)
    C.bc[sl] = np.clip(C.bc[sl] * (1 + s_[..., None] * streak), 0, 1)
    C.r[sl] = np.clip(C.r[sl] + s_ * 0.08 + n * 0.15, 0.05, 1)
    # kalking (hvit oksid) i flekker, mest paa flater som vender ut/opp
    ch = np.clip((noise(h, w, 18, rng, 3) - 0.58) * 6, 0, 1) * chalk
    C.mix(isl, ch, np.array([0.78, 0.79, 0.78]), rough=0.75, metal=0.3)
    # baand: kantlinjer og skitt
    if isl.bands:
        for (va, vb, nrm, tag) in isl.bands:
            y0, y1 = int(round((1 - vb) * h)), int(round((1 - va) * h))
            y0, y1 = max(0, min(h, y0)), max(0, min(h, y1))
            if y1 <= y0:
                continue
            m = np.zeros((h, w))
            if tag == 'gasket':
                m[y0:y1] = 1
                C.mix(isl, m, np.array([0.035, 0.035, 0.038]), rough=0.85, metal=0.0, height=-0.6)
                continue
            if tag == 'hidden':
                m[y0:y1] = 1
                C.mix(isl, m, np.asarray(base) * 0.55, rough=0.7)
                continue
            # blank kantlinje der to flater moetes
            for yy in (y0, y1 - 1):
                e = np.zeros((h, w))
                e[max(0, yy - 1):yy + 1] = 0.35 * (0.4 + noise(1, w, 9, rng, 2))
                C.mix(isl, e, np.clip(np.asarray(base) * 1.35, 0, 1), rough=0.28)
            nz = nrm[2]
            if nz > 0.5:      # vender opp: stoev
                m[y0:y1] = 0.55 * (0.5 + noise(y1 - y0, w, 14, rng, 2))
                C.mix(isl, m * grime * 2.2, np.array([0.47, 0.40, 0.31]), rough=0.9, metal=0.2)
            elif nz < -0.5:   # vender ned: moerkere
                m[y0:y1] = 0.35
                C.mix(isl, m, np.asarray(base) * 0.5, rough=0.6)
    return n


def grime_gradient(C, isl, side, depth_px, strength, col=(0.30, 0.26, 0.20), rough=0.9, metal=None):
    """Skitt som samler seg mot en kant: side = 'bottom', 'top', 'left', 'right'."""
    h, w = isl.h, isl.w
    yy, xx = np.mgrid[0:h, 0:w]
    d = dict(bottom=h - 1 - yy, top=yy, left=xx, right=w - 1 - xx)[side]
    n = noise(h, w, 10, C.rng, 3)
    m = np.clip(1 - d / (depth_px * (0.5 + n)), 0, 1) ** 1.5 * strength
    C.mix(isl, m, np.asarray(col), rough=rough, metal=metal)
    return m


def scratches(C, isl, count, length_px, col, strength=0.5, rough=0.3, horizontal=True, region=None, height=-0.3):
    im = Image.new('L', (isl.w, isl.h), 0)
    d = ImageDraw.Draw(im)
    x0, y0, x1, y1 = region or (0, 0, 1, 1)
    for _ in range(count):
        x = (x0 + (x1 - x0) * C.rng.random()) * isl.w
        y = (y0 + (y1 - y0) * C.rng.random()) * isl.h
        L = length_px * (0.3 + C.rng.random())
        a = C.rng.normal(0 if horizontal else math.pi / 2, 0.35)
        d.line([(x, y), (x + math.cos(a) * L, y + math.sin(a) * L)], fill=int(255 * (0.3 + 0.7 * C.rng.random())), width=1)
    m = np.asarray(im, float) / 255.0 * strength
    C.mix(isl, m, np.asarray(col), rough=rough, height=height)


def screw(C, isl, fx, fy, r_px, col=(0.62, 0.62, 0.60), slot=True, rust=0.0):
    """Skruehode malt i oeya (fx, fy: 0..1, fy opp)."""
    cx, cy = fx * isl.w, (1 - fy) * isl.h
    yy, xx = np.mgrid[0:isl.h, 0:isl.w]
    d = np.hypot(xx - cx, yy - cy)
    head = np.clip(r_px + 0.5 - d, 0, 1)
    C.mix(isl, head, np.asarray(col), rough=0.35, metal=1.0)
    dome = np.clip(1 - (d / max(r_px, 1)) ** 2, 0, 1) * (d < r_px + 1)
    C.ht[C.sl(isl)] += dome * 1.5
    ring = np.clip(1 - np.abs(d - r_px - 1) / 1.2, 0, 1) * 0.6
    C.mix(isl, ring, np.array([0.05, 0.05, 0.05]), rough=0.8)
    if slot:
        a = C.rng.random() * math.pi
        t = np.abs((xx - cx) * math.sin(a) - (yy - cy) * math.cos(a))
        sm = np.clip(1.2 - t, 0, 1) * (d < r_px - 0.5)
        C.mix(isl, sm, np.array([0.08, 0.08, 0.08]), rough=0.7, height=-1.0)
    if rust > 0:
        run = np.clip(1 - np.abs(xx - cx) / (r_px * 0.9), 0, 1) * np.clip((yy - cy) / (r_px * 9), 0, 1) * np.clip(1 - (yy - cy) / (r_px * 9), 0, 1) * 4
        C.mix(isl, np.clip(run, 0, 1) * rust, np.array([0.42, 0.22, 0.10]), rough=0.85, metal=0.2)
