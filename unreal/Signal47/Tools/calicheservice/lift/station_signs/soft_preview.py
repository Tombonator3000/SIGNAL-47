"""A rough look at the meshes without Blender: a small z-buffer rasteriser (numpy, Pillow). Back faces are culled, so a
face wound the wrong way shows as a hole. Not a beauty render: it is the check made before spending queue time.

  ~/scratch-bm/night-20261207/lift/cooler_wall/venv/bin/python soft_preview.py OUTDIR SHEETDIR
"""
import math
import os
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import signs_spec as SP
import signs_geo as G

OUT, DST = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
TEX = {}
SETS = {SP.M_POLE: 'StationSignPole', SP.M_FACE: 'StationSignPole', SP.M_PRICE: 'StationSignPole', SP.M_READ: 'StationSignPole', SP.M_BULB_A: 'StationSignPole',
        SP.M_BULB_B: 'StationSignPole', SP.M_DIGIT: 'SignDigits', SP.M_LETTER: 'SignLetters', SP.M_FASCIA: 'StationSignFascia', SP.M_GOOSE: 'StationSignFascia', SP.M_SMALL: 'StationSignSmall'}


def tex(slot):
    name = SETS[slot]
    if name not in TEX:
        TEX[name] = np.asarray(Image.open(os.path.join(OUT, 'T_CalicheLift_%s_BC.png' % name)).convert('RGB'), np.float32) / 255.0
    return TEX[name]


def render(items, eye, to, fov=40.0, size=(800, 600)):
    """items: [(Mesh, offset, yaw)]"""
    W, H = size
    eye, to = np.array(eye, float), np.array(to, float)
    f = to - eye
    f /= np.linalg.norm(f)
    r = np.cross(f, (0, 0, 1.0))
    r /= np.linalg.norm(r)
    u = np.cross(r, f)
    k = (W / 2) / math.tan(math.radians(fov) / 2)
    img = np.full((H, W, 3), 0.55, np.float32)
    zb = np.full((H, W), 1e9)
    sun = np.array((0.4, -0.6, 0.7))
    sun /= np.linalg.norm(sun)
    for M, off, yaw in items:
        c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        for pts, uvs, slot in M.faces:
            T = tex(M.slots[slot])
            p = np.array(pts, float)
            p = np.stack([p[:, 0] * c - p[:, 1] * s + off[0], p[:, 0] * s + p[:, 1] * c + off[1], p[:, 2] + off[2]], 1)
            n = np.cross(p[1] - p[0], p[2] - p[0])
            if len(p) > 3 and np.linalg.norm(n) < 1e-12:
                n = np.cross(p[2] - p[0], p[3] - p[0])
            nn = np.linalg.norm(n)
            if nn < 1e-14:
                continue
            n /= nn
            if np.dot(n, p.mean(0) - eye) >= 0:
                continue
            shade = 0.45 + 0.55 * max(0.0, float(np.dot(n, sun)))
            d = p - eye
            z = d @ f
            if (z < 0.05).any():
                continue
            sx, sy = W / 2 + k * (d @ r) / z, H / 2 - k * (d @ u) / z
            uv = np.array(uvs, float)
            for i in range(1, len(p) - 1):
                idx = (0, i, i + 1)
                x, y, zz, t = sx[list(idx)], sy[list(idx)], z[list(idx)], uv[list(idx)]
                x0, x1 = int(max(0, math.floor(x.min()))), int(min(W - 1, math.ceil(x.max())))
                y0, y1 = int(max(0, math.floor(y.min()))), int(min(H - 1, math.ceil(y.max())))
                den = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0])
                if x1 < x0 or y1 < y0 or abs(den) < 1e-9:
                    continue
                X, Y = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
                w1 = ((X - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (Y - y[0])) / den
                w2 = ((x[1] - x[0]) * (Y - y[0]) - (X - x[0]) * (y[1] - y[0])) / den
                w0 = 1 - w1 - w2
                inside = (w0 >= -1e-4) & (w1 >= -1e-4) & (w2 >= -1e-4)
                iz = w0 / zz[0] + w1 / zz[1] + w2 / zz[2]
                depth = 1 / np.maximum(iz, 1e-9)
                sub = zb[y0:y1 + 1, x0:x1 + 1]
                hit = inside & (depth < sub)
                if not hit.any():
                    continue
                tu = (w0 * t[0, 0] / zz[0] + w1 * t[1, 0] / zz[1] + w2 * t[2, 0] / zz[2]) * depth
                tv = (w0 * t[0, 1] / zz[0] + w1 * t[1, 1] / zz[1] + w2 * t[2, 1] / zz[2]) * depth
                px = np.clip((tu * T.shape[1]).astype(int), 0, T.shape[1] - 1)
                py = np.clip(((1 - tv) * T.shape[0]).astype(int), 0, T.shape[0] - 1)
                colr = T[py, px] * shade
                sub[hit] = depth[hit]
                img[y0:y1 + 1, x0:x1 + 1][hit] = colr[hit]
    return Image.fromarray(np.clip(img * 255, 0, 255).astype(np.uint8))


def main():
    os.makedirs(DST, exist_ok=True)
    B = G.build(0)
    tiles = G.glyph_tiles()
    pole = [(B['SM_CalicheLift_SignPole'], (0, 0, 0), 0), (B['SM_CalicheLift_SignCardBracket'], (0, 0, SP.BRACKET_Z), 0),
            (B['SM_CalicheLift_SignCardShingle'], (SP.SHINGLE_X, 0, SP.BRACKET_Z - SP.SHINGLE_DROP), 0)]
    for kind, side, row, col, local, yaw, ch in G.tile_places():
        if ch == ' ' and kind == 'letter':
            continue
        pole.append((tiles['SM_CalicheLift_Sign%s_%s' % ('Digit' if kind == 'digit' else 'Letter', SP.glyph_name(ch))], local, yaw))
    sheets = {
        'pole_A': render(pole, (2.5, -13.0, 1.6), (0, 0, 5.2), 44, (700, 900)),
        'pole_B': render(pole, (-2.0, 13.0, 1.6), (0, 0, 5.2), 44, (700, 900)),
        'pole_boards_A': render(pole, (0.3, -7.0, 4.6), (0, 0, 5.0), 34, (900, 700)),
        'pole_oval_B': render(pole, (0.0, 6.0, 7.6), (0, 0, 7.8), 40, (900, 600)),
        'pole_base': render(pole, (-1.7, -1.9, 1.6), (-0.1, 0, 1.0), 50, (800, 700)),
        'pole_mid_west': render(pole, (-2.4, -2.6, 1.7), (-0.2, 0, 2.9), 50, (800, 700)),
    }
    fas = [(B['SM_CalicheLift_SignFascia'], (0, 0, 0), 0)] + [(B['SM_CalicheLift_SignGooseLamp'], (x, SP.BOARD_T / 2, SP.BOARD_Z0 + SP.BOARD_H + 0.04), 0) for x in SP.GOOSE_X]
    sheets['fascia'] = render(fas, (1.5, -9.0, -2.5), (0, 0, 0.6), 46, (1200, 420))
    sheets['fascia_end'] = render(fas, (-4.6, -1.6, 0.9), (-2.6, 0.0, 0.7), 50, (800, 600))
    sheets['fascia_back'] = render(fas, (-4.2, 2.6, 1.6), (-2.2, 0.2, 0.5), 50, (800, 600))
    small = [(B['SM_CalicheLift_SignTopperSelf'], (-1.3, 0, 2.6), 0), (B['SM_CalicheLift_SignTopperFull'], (0.0, 0, 2.6), 180), (B['SM_CalicheLift_SignNoSmoking'], (1.5, 0, 2.6), 0),
             (B['SM_CalicheLift_SignAirWater'], (-1.5, 0, 0), 0), (B['SM_CalicheLift_SignTireFrame'], (-0.5, 0, 0), 25), (B['SM_CalicheLift_SignTireFrame'], (0.5, 0, 0), 205),
             (B['SM_CalicheLift_SignHours'], (1.3, 0, 1.0), 0), (B['SM_CalicheLift_SignRestrooms'], (1.5, 0, 1.4), 0), (B['SM_CalicheLift_SignBayWall'], (3.2, 0, 1.2), 0),
             (B['SM_CalicheLift_SignAirWater'], (2.0, 0, -0.6), 180)]
    sheets['small'] = render(small, (1.0, -7.0, 1.6), (1.0, 0, 1.3), 48, (1300, 650))
    sheets['aframe_side'] = render([(B['SM_CalicheLift_SignTireFrame'], (0, 0, 0), 70)], (0.4, -2.2, 1.2), (0, 0, 0.5), 40, (600, 600))
    for name, im in sheets.items():
        im.save(os.path.join(DST, name + '.png'))
    print('soft previews:', ', '.join(sheets))


main()
