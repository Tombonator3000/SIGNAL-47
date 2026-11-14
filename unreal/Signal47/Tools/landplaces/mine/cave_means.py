#!/usr/bin/env python3
"""LAND-PLACES-MINE runde 4: the mean colour (linear) and per-channel means of the Cosmos textures cave_import.py survey exported, as
numbers only (no picture is looked at or sent anywhere: the Cosmos licence). Prints the S47_CAVE_TINTS json for the materials stage.
  python3 -I cave_means.py [export dir]
"""
import json, sys
from pathlib import Path
from PIL import Image

D = Path(sys.argv[1] if len(sys.argv) > 1 else Path.home() / 'scratch-bm/land-places-20261114/mine/cave/export')
SRGB = ('baseColor', '_color', '_BC', 'Albedo')


def lin(c):
    c /= 255.0
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


out, chans = {}, {}
for f in sorted(list(D.glob('*.tga')) + list(D.glob('*.png'))):
    im = Image.open(f).convert('RGBA').resize((256, 256))
    px = list(im.getdata())
    n = len(px)
    srgb = any(k in f.stem for k in SRGB)
    if srgb:
        out[f.stem] = [round(sum(lin(p[k]) for p in px) / n, 4) for k in range(3)]
    chans[f.stem] = [round(sum(p[k] for p in px) / n / 255, 3) for k in range(4)]
print('channel means (0..1, as stored):')
for k, v in chans.items():
    print('  ', k, v)
print(json.dumps(out))
