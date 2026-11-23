"""GEAR-MODELS-20261115: the contact sheet (Codex' reference beside our render) and the size limit on committed previews.
No Blender, no rendering. Needs Pillow:

    /home/tom/stable-diffusion-webui-forge/venv/bin/python3 sheet.py

previews/contact_sheet.png (committed, under 600 KB): one row per prop, the reference sheet, our 3/4 render and, for the
emissive props, a small inset with the emissive slots on. A full-size copy goes to ~/Assets/gear-20261122/previews/.
Any previews/*.png over 600 KB is kept full in ~/Assets/gear-20261122/previews/ and re-saved here with a 256-colour palette.
"""
import json
import os
import shutil

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, 'previews')
ASSETS = os.environ.get('S47_GEAR_OUT') or os.path.expanduser('~/Assets/gear-20261122')
FULL = os.path.join(ASSETS, 'previews')
REFS = os.path.expanduser('~/scratch-bm/codex-art-20261122b/out')
LIMIT = 600 * 1024
ROWS = [('lantern', 'ref_lantern.png', 'Lantern', ['SM_Lantern']), ('cup', 'ref_cup.png', 'Cup', ['SM_Cup']),
        ('cigarette', 'ref_cigarette.png', 'Cigarette', ['SM_Cigarette', 'SM_Cigarette_Pack', 'SM_Cigarette_Lighter']),
        ('flood', 'ref_floodlight.png', 'Floodlight', ['SM_Floodlight'])]


def font(size):
    for p in ('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', '/usr/share/fonts/TTF/DejaVuSans.ttf',
              '/usr/share/fonts/dejavu/DejaVuSans.ttf'):
        if os.path.isfile(p):
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()


def fit(im, w, h):
    k = min(w / im.width, h / im.height)
    return im.resize((max(1, int(im.width * k)), max(1, int(im.height * k))), Image.LANCZOS)


def small_png(src, dst):
    """Writes dst under LIMIT: as it is if small enough, else a 256-colour palette (dithered)."""
    im = Image.open(src).convert('RGB')
    im.save(dst, optimize=True)
    if os.path.getsize(dst) > LIMIT:
        im.quantize(colors=256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG).save(dst, optimize=True)
    return os.path.getsize(dst)


def build(row_h, scale_txt):
    pad, label_h, stat_h = 12, int(24 * scale_txt), int(18 * scale_txt)
    ref_w = int(row_h * 1.5)
    W = pad + ref_w + pad + row_h + pad
    H = pad + len(ROWS) * (row_h + label_h + stat_h + pad)
    sheet = Image.new('RGB', (W, H), (34, 34, 34))
    dr = ImageDraw.Draw(sheet)
    f = font(int(15 * scale_txt))
    y = pad
    for key, ref, prop, meshes in ROWS:
        build_json = os.path.join(ASSETS, prop, 'build.json')
        info = json.load(open(build_json)) if os.path.isfile(build_json) else {'exports': []}
        txt = '  '.join('%s %d tris %s cm' % (e['mesh'], e['tris'], ' x '.join('%.1f' % (s * 100) for s in e['size_m']))
                        for e in info['exports'])
        dr.text((pad, y), 'Codex reference: %s' % ref, fill=(200, 200, 200), font=f)
        dr.text((pad + ref_w + pad, y), 'Eevee: FBX + baked maps', fill=(200, 200, 200), font=f)
        y += label_h
        r = fit(Image.open(os.path.join(REFS, ref)).convert('RGB'), ref_w, row_h)
        sheet.paste(r, (pad + (ref_w - r.width) // 2, y + (row_h - r.height) // 2))
        pv = os.path.join(FULL, '%s_34.png' % key)
        if not os.path.isfile(pv):
            pv = os.path.join(OUT, '%s_34.png' % key)
        x0 = pad + ref_w + pad
        if os.path.isfile(pv):
            sheet.paste(fit(Image.open(pv).convert('RGB'), row_h, row_h), (x0, y))
        lit = os.path.join(FULL, '%s_lit.png' % key)
        if os.path.isfile(lit):
            k = row_h // 3
            li = fit(Image.open(lit).convert('RGB'), k, k)
            sheet.paste(li, (x0 + row_h - li.width - 4, y + row_h - li.height - 4))
            dr.rectangle([x0 + row_h - li.width - 5, y + row_h - li.height - 5, x0 + row_h - 4, y + row_h - 4], outline=(230, 190, 120))
        dr.text((pad, y + row_h + 2), txt, fill=(150, 150, 150), font=font(int(12 * scale_txt)))
        y += row_h + stat_h + pad
    return sheet


def main():
    os.makedirs(FULL, exist_ok=True)
    sizes = {}
    for name in sorted(os.listdir(OUT)):
        p = os.path.join(OUT, name)
        if name.endswith('_34.png'):
            full = os.path.join(FULL, name)
            if Image.open(p).mode != 'P' or not os.path.isfile(full):   # a fresh render (not our palette copy): keep it whole
                shutil.copy2(p, full)
            sizes[name] = small_png(full, p)
    big = build(512, 1.6)
    big.save(os.path.join(FULL, 'contact_sheet_full.png'), optimize=True)
    for h in (300, 270, 240):
        sheet = build(h, 1.0)
        tmp = os.path.join(FULL, 'contact_sheet_small.png')
        sheet.save(tmp, optimize=True)
        sizes['contact_sheet.png'] = small_png(tmp, os.path.join(OUT, 'contact_sheet.png'))
        if sizes['contact_sheet.png'] <= LIMIT:
            break
    for k, v in sizes.items():
        print('GEAR sheet %-22s %4d KB' % (k, v // 1024))
    assert all(v <= LIMIT for v in sizes.values()), sizes


if __name__ == '__main__':
    main()
