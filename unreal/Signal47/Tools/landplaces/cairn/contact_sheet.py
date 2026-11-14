"""LAND-PLACES-CAIRN-20261114: the reference pack beside the model's pictures at the same angles, one PNG (Pillow only).
  python3 contact_sheet.py <work> <tag>      tag: clay or look; writes <work>/Preview/contact_<tag>.png
Rows: front, left, back, right (four_view.png cut in four), the hero (hero.png) and the lifted cap (details.png) against <tag>_front ... <tag>_hero.
"""
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

WORK, TAG = Path(sys.argv[1]).resolve(), (sys.argv[2] if len(sys.argv) > 2 else 'clay')
REF = Path.home() / 'scratch-bm/refs/land-places-20261113/cairn'
CELL = 520
four = Image.open(REF / 'four_view.png').convert('RGB')
W, H = four.size
cuts = {'front': (0.03, 0.26), 'left': (0.255, 0.49), 'back': (0.50, 0.75), 'right': (0.755, 0.985)}
refs = {k: four.crop((int(a * W), int(0.12 * H), int(b * W), int(0.76 * H))) for k, (a, b) in cuts.items()}
refs['hero'] = Image.open(REF / 'hero.png').convert('RGB')
d0 = Image.open(REF / 'details.png').convert('RGB')
refs['open'] = d0.crop((int(0.69 * d0.size[0]), 0, d0.size[0], int(0.27 * d0.size[1])))   # the lifted cap over the recess


def fit(im):
    im = im.copy()
    im.thumbnail((CELL, CELL))
    out = Image.new('RGB', (CELL, CELL), (128, 128, 128))
    out.paste(im, ((CELL - im.size[0]) // 2, (CELL - im.size[1]) // 2))
    return out


rows = ['front', 'left', 'back', 'right', 'hero', 'open']
sheet = Image.new('RGB', (2 * CELL + 30, len(rows) * (CELL + 28) + 10), (40, 40, 40))
d = ImageDraw.Draw(sheet)
for i, k in enumerate(rows):
    y = 10 + i * (CELL + 28)
    sheet.paste(fit(refs[k]), (10, y + 18))
    p = WORK / 'Preview' / ('%s_%s.png' % (TAG, k))
    if p.is_file():
        sheet.paste(fit(Image.open(p).convert('RGB')), (CELL + 20, y + 18))
    d.text((12, y), 'reference: %s' % k, fill=(230, 230, 230))
    d.text((CELL + 22, y), '%s: %s' % (TAG, k), fill=(230, 230, 230))
out = WORK / 'Preview' / ('contact_%s.png' % TAG)
sheet.save(out)
print(out)
