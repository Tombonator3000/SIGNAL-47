"""Kontaktark av forhåndsvisningene (for rask gjennomsyn). Bruk: <venv>/bin/python sheet.py ut.jpg navn1 navn2 ... [--cols N]"""
import os, sys
from PIL import Image, ImageDraw
HERE = os.path.dirname(os.path.abspath(__file__))
a = sys.argv[1:]
cols = 2
if '--cols' in a:
    i = a.index('--cols'); cols = int(a[i + 1]); del a[i:i + 2]
out, names = a[0], a[1:]
ims = [Image.open(os.path.join(HERE, 'preview', n + '.png')).convert('RGB') for n in names]
w, h = ims[0].size
rows = (len(ims) + cols - 1) // cols
sh = Image.new('RGB', (w * cols, h * rows), (20, 20, 20))
for i, im in enumerate(ims):
    sh.paste(im, ((i % cols) * w, (i // cols) * h))
    ImageDraw.Draw(sh).text(((i % cols) * w + 8, (i // cols) * h + 6), names[i], fill=(255, 255, 0))
sh.save(out, quality=90)
