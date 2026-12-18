"""Trykkark for boelge 5-objektene (Pillow, kjoeres i venv uten Blender). Samme fil i exit_light og time_clock.

Et ark er 4096 x 4096 med 5 px per mm. Hver trykkflate er et panel med maal i mm, origo nederst til venstre.
Farge (RGBA, alfa = dekning over grunnmalingen) og hoyde (graa, 128 = noytral) males hver for seg.
Skrift: Liberation Sans, Sans Narrow, Mono og Serif (SIL OFL 1.1), bare som rasterisert tekst.
"""
import json, os, random, math
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops

FD = '/usr/share/fonts/truetype/liberation/'
FONTS = dict(sans='LiberationSans-Regular.ttf', sansb='LiberationSans-Bold.ttf', narrow='LiberationSansNarrow-Regular.ttf',
             narrowb='LiberationSansNarrow-Bold.ttf', gothic='LiberationSans-Bold.ttf', gothicb='LiberationSans-Regular.ttf',
             mono='LiberationMono-Bold.ttf', monor='LiberationMono-Regular.ttf', serifb='LiberationSerif-Bold.ttf',
             serifi='LiberationSerif-Italic.ttf')
BANNED = ('47', 'dale', 'grey', 'jeep', 'ford', 'colour', 'silhouette', 'alien', 'ufo', 'saucer', 'abduct', 'cable', 'thermos')
TEXTS = []


def font(name, px):
    return ImageFont.truetype(FD + FONTS[name], max(4, int(round(px))))


class Panel:
    def __init__(self, name, w, h, ppm):
        self.name, self.w, self.h, self.ppm = name, w, h, ppm
        self.W, self.H = int(round(w * ppm)), int(round(h * ppm))
        self.col = Image.new('RGBA', (self.W, self.H), (0, 0, 0, 0))
        self.hgt = Image.new('L', (self.W, self.H), 128)
        self.d = ImageDraw.Draw(self.col); self.dh = ImageDraw.Draw(self.hgt)

    def xy(self, x, y):
        return (x * self.ppm, self.H - y * self.ppm)

    def box(self, x0, y0, x1, y1):
        x0, x1 = min(x0, x1), max(x0, x1); y0, y1 = min(y0, y1), max(y0, y1)
        return [x0 * self.ppm, self.H - y1 * self.ppm, x1 * self.ppm, self.H - y0 * self.ppm]

    def fill(self, c):
        self.d.rectangle([0, 0, self.W, self.H], fill=c)

    def rect(self, x0, y0, x1, y1, fill=None, outline=None, width=.3, h=None, r=0):
        w = max(1, int(round(width * self.ppm)))
        if fill or outline:
            self.d.rounded_rectangle(self.box(x0, y0, x1, y1), radius=r * self.ppm, fill=fill, outline=outline, width=w)
        if h is not None:
            if fill or not outline:
                self.dh.rounded_rectangle(self.box(x0, y0, x1, y1), radius=r * self.ppm, fill=h)
            else:
                self.dh.rounded_rectangle(self.box(x0, y0, x1, y1), radius=r * self.ppm, outline=h, width=w)

    def circle(self, cx, cy, r, fill=None, outline=None, width=.3, h=None):
        b = self.box(cx - r, cy - r, cx + r, cy + r)
        w = max(1, int(round(width * self.ppm)))
        if fill or outline:
            self.d.ellipse(b, fill=fill, outline=outline, width=w)
        if h is not None:
            if fill or not outline:
                self.dh.ellipse(b, fill=h)
            else:
                self.dh.ellipse(b, outline=h, width=w)

    def line(self, pts, fill=None, width=.3, h=None):
        p = [self.xy(*q) for q in pts]
        w = max(1, int(round(width * self.ppm)))
        if fill:
            self.d.line(p, fill=fill, width=w, joint='curve')
        if h is not None:
            self.dh.line(p, fill=h, width=w, joint='curve')

    def poly(self, pts, fill=None, h=None):
        p = [self.xy(*q) for q in pts]
        if fill:
            self.d.polygon(p, fill=fill)
        if h is not None:
            self.dh.polygon(p, fill=h)

    def text(self, s, x, y, size, f='sansb', fill=(0, 0, 0, 255), anchor='mm', rot=0, h=None, track=0, squeeze=1.):
        """size = versalhoyde i mm (omtrent). track = ekstra sperring i mm."""
        low = s.lower()
        for b in BANNED:
            assert b not in low, 'forbudt tekst: %r' % s
        TEXTS.append(s)
        fnt = font(f, size * self.ppm / .72)
        if track:
            widths = [fnt.getlength(ch) for ch in s]
            tw = sum(widths) + track * self.ppm * (len(s) - 1)
        else:
            tw = fnt.getlength(s)
        asc, desc = fnt.getmetrics()
        pad = 8
        im = Image.new('L', (int(tw) + 2 * pad, asc + desc + 2 * pad), 0)
        dr = ImageDraw.Draw(im)
        if track:
            cx = pad
            for ch, wd in zip(s, widths):
                dr.text((cx, pad), ch, font=fnt, fill=255); cx += wd + track * self.ppm
        else:
            dr.text((pad, pad), s, font=fnt, fill=255)
        bb = im.getbbox()
        if not bb:
            return
        im = im.crop(bb)
        if squeeze != 1.:
            im = im.resize((max(1, int(im.width * squeeze)), im.height), Image.LANCZOS)
        if rot:
            im = im.rotate(rot, expand=True, resample=Image.BICUBIC)
        px, py = self.xy(x, y)
        ax = {'l': 0, 'm': im.width / 2, 'r': im.width}[anchor[0]]
        ay = {'t': 0, 'm': im.height / 2, 'b': im.height}[anchor[1]]
        pos = (int(round(px - ax)), int(round(py - ay)))
        if fill:
            lay = Image.new('RGBA', im.size, fill[:3] + (0,))
            lay.putalpha(im.point(lambda v: v * fill[3] // 255))
            self._paste(lay, pos)
        if h is not None:
            self.hgt.paste(h, pos, im)

    def _paste(self, lay, pos):
        tmp = Image.new('RGBA', self.col.size, (0, 0, 0, 0)); tmp.paste(lay, pos)
        self.col.alpha_composite(tmp)

    def layer(self):
        im = Image.new('RGBA', (self.W, self.H), (0, 0, 0, 0))
        return im, ImageDraw.Draw(im)

    def comp(self, lay, blur=0., opacity=1.):
        if blur:
            lay = lay.filter(ImageFilter.GaussianBlur(blur * self.ppm))
        if opacity != 1.:
            lay.putalpha(lay.getchannel('A').point(lambda v: int(v * opacity)))
        self.col.alpha_composite(lay)
        self.d = ImageDraw.Draw(self.col)

    def blob(self, cx, cy, rx, ry, c, blur=3., opacity=1.):
        """Myk flekk (skitt fra fingre, renning)."""
        lay, d = self.layer()
        d.ellipse(self.box(cx - rx, cy - ry, cx + rx, cy + ry), fill=c)
        self.comp(lay, blur, opacity)

    def scratches(self, n, x0, y0, x1, y1, c, seed, lmin=2, lmax=9, ang=None, spread=25, width=.12, h=None):
        rng = random.Random(seed)
        lay, d = self.layer()
        for _ in range(n):
            x, y = rng.uniform(x0, x1), rng.uniform(y0, y1)
            a = math.radians((ang if ang is not None else rng.uniform(0, 180)) + rng.gauss(0, spread))
            L = rng.uniform(lmin, lmax)
            p = [self.xy(x, y), self.xy(x + L * math.cos(a), y + L * math.sin(a))]
            d.line(p, fill=c[:3] + (int(c[3] * rng.uniform(.4, 1)),), width=max(1, int(width * self.ppm)))
            if h is not None:
                self.dh.line(p, fill=h, width=1)
        self.comp(lay, .06)

    def screw(self, cx, cy, r, c=(150, 150, 146, 255), slot_ang=30, rust=None):
        if rust:
            self.blob(cx, cy - r * 1.6, r * .9, r * 2.2, rust, blur=r * .5, opacity=.55)
        self.circle(cx, cy, r, fill=c, h=170)
        self.circle(cx, cy, r, outline=(40, 38, 36, 200), width=.12)
        a = math.radians(slot_ang)
        self.line([(cx - r * .8 * math.cos(a), cy - r * .8 * math.sin(a)), (cx + r * .8 * math.cos(a), cy + r * .8 * math.sin(a))],
                  fill=(30, 28, 26, 255), width=max(.2, r * .28), h=90)


class Sheet:
    def __init__(self, size=4096, ppm=5):
        self.size, self.ppm, self.panels, self.alias = size, ppm, [], {}

    def panel(self, name, w, h):
        p = Panel(name, w, h, self.ppm); self.panels.append(p)
        return p

    def save(self, work):
        os.makedirs(work, exist_ok=True)
        col = Image.new('RGBA', (self.size, self.size), (0, 0, 0, 0)); hgt = Image.new('L', (self.size, self.size), 128)
        x = y = 4; rowh = 0; rects = {}
        for p in sorted(self.panels, key=lambda q: -q.H):
            if x + p.W + 4 > self.size:
                x = 4; y += rowh + 8; rowh = 0
            assert y + p.H + 4 <= self.size, 'arket er fullt: ' + p.name
            # fyll RGB under gjennomsiktige piksler, saa filtrering ikke gir moerke kanter
            a = p.col.getchannel('A')
            if a.getextrema()[0] < 255:
                pre = Image.composite(p.col, Image.new('RGBA', p.col.size, (0, 0, 0, 0)), a).convert('RGB')
                blur = pre.filter(ImageFilter.GaussianBlur(6)); ab = a.filter(ImageFilter.GaussianBlur(6))
                import numpy as np
                rgb = np.asarray(blur, np.float32) / np.maximum(np.asarray(ab, np.float32)[..., None], 1.) * 255.
                src = np.asarray(p.col, np.float32)
                aa = src[..., 3:4] / 255.
                out = np.concatenate([np.clip(src[..., :3] * aa + rgb * (1 - aa), 0, 255), src[..., 3:4]], 2).astype('uint8')
                p.col = Image.fromarray(out, 'RGBA')
            col.paste(p.col, (x, y)); hgt.paste(p.hgt.filter(ImageFilter.GaussianBlur(.9)), (x, y))
            rects[p.name] = [x, y, p.W, p.H]
            x += p.W + 8; rowh = max(rowh, p.H)
        for k, v in self.alias.items():
            rects[k] = rects[v]
        col.save(os.path.join(work, 'labels_col.png')); hgt.save(os.path.join(work, 'labels_h.png'))
        json.dump(dict(size=self.size, px_per_mm=self.ppm, rects=rects, texts=sorted(set(TEXTS))),
                  open(os.path.join(work, 'labels.json'), 'w'), indent=1)
        return rects
