"""NATURE-20261201 round 8: the creosote's atlas as dusty olive-grey (T_Nature_CreosoteDusty.png), PIL only.

    python3 make_creosote_dusty.py <T_DP_Creosote_BC.png> <out folder>

The source is Tools/desertplants/textures.py's own procedural atlas (no photo). The leaves keep their pattern and their light, but lose
most of their chroma and take a thin pale dust (the waxy, dusty leaf of Larrea in the references, refs/real), so the instance's colour
(S47Flora: palette times S47Nature's BushTint) can make them olive-grey without turning the twigs blue. The twigs keep a little more of their
brown. Alpha as it is. S47Flora puts this on the creosote's MID in place of Map only while s47.look.Nature is 1.
"""
import sys
from pathlib import Path

from PIL import Image

LEAF_CHROMA, TWIG_CHROMA = .5, .7   # what is left of each pixel's chroma
DUST, DUST_K = (150, 146, 132), .12  # the pale dust over the leaves (sRGB) and how much of it


def main():
    src, out = Path(sys.argv[1]), Path(sys.argv[2])
    im = Image.open(src).convert('RGBA')
    px = im.load()
    w, h = im.size
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            lum = .3 * r + .59 * g + .11 * b
            leaf = g > r and g > b
            k = LEAF_CHROMA if leaf else TWIG_CHROMA
            c = [lum + (v - lum) * k for v in (r, g, b)]
            if leaf:
                c = [v * (1 - DUST_K) + d * DUST_K for v, d in zip(c, DUST)]
            px[x, y] = (max(0, min(255, round(c[0]))), max(0, min(255, round(c[1]))), max(0, min(255, round(c[2]))), a)
    out.mkdir(parents=True, exist_ok=True)
    im.save(out / 'T_Nature_CreosoteDusty.png')
    print('wrote', out / 'T_Nature_CreosoteDusty.png', im.size)


if __name__ == '__main__':
    main()
