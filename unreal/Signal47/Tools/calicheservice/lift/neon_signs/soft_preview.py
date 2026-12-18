"""Forhaandsvisning uten Blender: ortografisk z-buffer med teksturoppslag og bakflatefjerning (vendte flater vises som hull).
  VENV/bin/python soft_preview.py UTMAPPE UTBILDE.png [px_per_m] [fra: front|back] [del1,del2,...]
Brukes til aa se etter geometrifeil mens Blender-koeen er opptatt. Samme fil ligger i lift/storefront/ og lift/neon_signs/."""
import json
import math
import os
import sys
import numpy as np
from PIL import Image

OUT = sys.argv[1]
DST = sys.argv[2]
PPM = float(sys.argv[3]) if len(sys.argv) > 3 else 400.0
SIDE = sys.argv[4] if len(sys.argv) > 4 else 'front'
ONLY = sys.argv[5].split(',') if len(sys.argv) > 5 else None
data = json.load(open(os.path.join(OUT, 'meshes.json')))
NEONC = {'M_NeonRed': (1.0, 0.15, 0.1), 'M_NeonBlue': (0.2, 0.4, 1.0), 'M_NeonGreen': (0.2, 1.0, 0.3), 'M_NeonAmber': (1.0, 0.6, 0.1), 'M_NeonWhite': (0.9, 0.95, 1.0), 'M_NeonPink': (1.0, 0.3, 0.6)}
TEX = {}


def tex(slot):
    name = {'M_CalicheLift_StoreFront': 'T_CalicheLift_StoreFront', 'M_StoreGlass': 'T_CalicheLift_StoreGlass', 'M_CalicheLift_NeonSigns': 'T_CalicheLift_NeonSigns', 'M_SignLit': 'T_CalicheLift_NeonSigns'}.get(slot)
    if name is None:
        return None
    if name not in TEX:
        TEX[name] = np.asarray(Image.open(os.path.join(OUT, name + '_BC.png')).convert('RGBA'), float) / 255.0
    return TEX[name]


def render(part, lod_tag=''):
    V = np.array(part['verts'])
    sgn = 1.0 if SIDE == 'front' else -1.0
    # front: ser mot -x, hoeyre = +y. back: ser mot +x, hoeyre = -y
    X = V[:, 1] * sgn
    Y = V[:, 2]
    Z = V[:, 0] * sgn
    x0, x1, y0, y1 = X.min() - 0.02, X.max() + 0.02, Y.min() - 0.02, Y.max() + 0.02
    W, H = int((x1 - x0) * PPM) + 1, int((y1 - y0) * PPM) + 1
    img = np.ones((H, W, 3)) * np.array([0.16, 0.18, 0.22])
    zb = np.full((H, W), -1e9)
    uvs = np.array(part['uvs'])
    li = 0
    L = np.array([0.35, 0.3, 0.88])
    for f, sl in zip(part['faces'], part['face_slot']):
        n = len(f)
        fu = uvs[li:li + n]
        li += n
        slot = part['slots'][sl]
        T = tex(slot)
        for k in range(1, n - 1):
            idx = [f[0], f[k], f[k + 1]]
            px = (X[idx] - x0) * PPM
            py = (y1 - Y[idx]) * PPM
            pz = Z[idx]
            d = (py[1] - py[2]) * (px[0] - px[2]) + (px[2] - px[1]) * (py[0] - py[2])
            # bakflate: i skjermrommet (y ned) er forsiden med klokka sett fra kamera -> d > 0
            nrm = np.cross(V[idx[1]] - V[idx[0]], V[idx[2]] - V[idx[0]])
            if nrm[0] * sgn <= 1e-12 and slot != 'M_StoreGlass':
                continue
            if abs(d) < 1e-9:
                continue
            ax0, ax1 = max(int(px.min()), 0), min(int(px.max()) + 1, W)
            ay0, ay1 = max(int(py.min()), 0), min(int(py.max()) + 1, H)
            if ax1 <= ax0 or ay1 <= ay0:
                continue
            xs, ys = np.meshgrid(np.arange(ax0, ax1) + 0.5, np.arange(ay0, ay1) + 0.5)
            a = ((py[1] - py[2]) * (xs - px[2]) + (px[2] - px[1]) * (ys - py[2])) / d
            b = ((py[2] - py[0]) * (xs - px[2]) + (px[0] - px[2]) * (ys - py[2])) / d
            c = 1 - a - b
            inside = (a >= -1e-4) & (b >= -1e-4) & (c >= -1e-4)
            z = a * pz[0] + b * pz[1] + c * pz[2]
            sub = zb[ay0:ay1, ax0:ax1]
            m = inside & (z > sub)
            if not m.any():
                continue
            nn = nrm / (np.linalg.norm(nrm) + 1e-12)
            shade = 0.45 + 0.55 * abs(nn[0] * L[2] * sgn + nn[1] * L[0] + nn[2] * L[1])
            if T is None:
                col = np.array(NEONC.get(slot, (1, 0, 1)))[None, None, :] * np.ones(m.shape + (3,))
                alpha = np.ones(m.shape)
            else:
                tu = [fu[0], fu[k], fu[k + 1]]
                u = a * tu[0][0] + b * tu[1][0] + c * tu[2][0]
                v = a * tu[0][1] + b * tu[1][1] + c * tu[2][1]
                tx = np.clip((u * T.shape[1]).astype(int), 0, T.shape[1] - 1)
                ty = np.clip(((1 - v) * T.shape[0]).astype(int), 0, T.shape[0] - 1)
                s = T[ty, tx]
                col = s[..., :3] * shade
                alpha = s[..., 3] if slot == 'M_StoreGlass' else np.ones(m.shape)
            tile = img[ay0:ay1, ax0:ax1]
            if slot == 'M_StoreGlass':
                tile[m] = tile[m] * (1 - alpha[m][:, None]) + col[m] * alpha[m][:, None]
            else:
                tile[m] = col[m]
                sub[m] = z[m]
    return Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8))


ims = [render(p) for p in data['lod0'] if not ONLY or p['name'] in ONLY]
gap = 12
rows, row, wsum = [], [], 0
for im in ims:
    if wsum + im.width > 2400 and row:
        rows.append(row)
        row, wsum = [], 0
    row.append(im)
    wsum += im.width + gap
rows.append(row)
Wt = max(sum(i.width + gap for i in r) for r in rows)
Ht = sum(max(i.height for i in r) + gap for r in rows)
sheet = Image.new('RGB', (Wt, Ht), (40, 40, 44))
y = 0
for r in rows:
    x = 0
    for i in r:
        sheet.paste(i, (x, y))
        x += i.width + gap
    y += max(i.height for i in r) + gap
sheet.save(DST)
print('skrev', DST, sheet.size)
