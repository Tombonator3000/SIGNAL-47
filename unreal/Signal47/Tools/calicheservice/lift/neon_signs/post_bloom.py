"""Legger gloed rundt de lyseste pikslene i nattbildene (neon), og kopierer alle forhaandsvisninger til preview/.
  VENV/bin/python post_bloom.py RAAMAPPE MAAL1 [MAAL2]"""
import os
import sys
import numpy as np
from PIL import Image, ImageFilter

raw = sys.argv[1]
dests = sys.argv[2:]
for f in sorted(os.listdir(raw)):
    if not f.endswith('.png'):
        continue
    im = Image.open(os.path.join(raw, f)).convert('RGB')
    if '_natt_' in f:
        a = np.asarray(im, float) / 255.0
        hot = np.clip((a.max(2, keepdims=True) - 0.9) / 0.1, 0, 1) * a
        h = Image.fromarray((hot * 255).astype(np.uint8))
        glow = sum(np.asarray(h.filter(ImageFilter.GaussianBlur(r)), float) / 255.0 * k for r, k in ((3, 0.35), (9, 0.3), (24, 0.22)))
        im = Image.fromarray((np.clip(a + glow, 0, 1) * 255).astype(np.uint8))
    for d in dests:
        os.makedirs(d, exist_ok=True)
        im.save(os.path.join(d, f))
print('post', len(os.listdir(raw)))
