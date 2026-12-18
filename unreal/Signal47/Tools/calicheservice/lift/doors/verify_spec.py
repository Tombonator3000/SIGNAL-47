"""Kontroll uten Blender: UV-overlapp, UV innenfor 0..1, normaler mot vinding, trekanttall og mål rett fra doors_spec.

  <venv>/bin/python verify_spec.py [UTMAPPE]     (skriver spec_report.json dit)
"""
import json
import sys
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import doors_spec as S


def uv_overlap(tris, res=2048):
    cover = np.zeros((res, res), np.uint8)
    for a, b, c in tris:
        P = np.array([a, b, c], np.float64) * res
        cen = P.mean(0)
        d = P - cen
        ln = np.linalg.norm(d, axis=1, keepdims=True)
        P = cen + d * np.clip(1 - 0.7 / np.maximum(ln, 1e-9), 0, 1)
        x0, y0 = np.floor(P.min(0)).astype(int)
        x1, y1 = np.ceil(P.max(0)).astype(int)
        x0, y0, x1, y1 = max(x0, 0), max(y0, 0), min(x1, res - 1), min(y1, res - 1)
        if x1 < x0 or y1 < y0:
            continue
        xs, ys = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
        (ax, ay), (bx, by), (cx, cy) = P
        den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy)
        if abs(den) < 1e-12:
            continue
        l1 = ((by - cy) * (xs - cx) + (cx - bx) * (ys - cy)) / den
        l2 = ((cy - ay) * (xs - cx) + (ax - cx) * (ys - cy)) / den
        cover[y0:y1 + 1, x0:x1 + 1] += ((l1 > 0) & (l2 > 0) & (l1 + l2 < 1)).astype(np.uint8)
    return int((cover > 1).sum()), int((cover > 0).sum())


atlases, meshes = S.build_all()
rep, bad = {}, []
for name, pair in meshes.items():
    rep[name] = {}
    for m in pair:
        V, F, N, UV, slots = m.data()
        tris, k, outside, flipped = [], 0, 0, 0
        for f, slot in zip(F, slots):
            uv, nn, pp = UV[k:k + len(f)], N[k:k + len(f)], [V[i] for i in f]
            k += len(f)
            g = np.cross(np.subtract(pp[1], pp[0]), np.subtract(pp[2], pp[0]))
            flipped += any(np.dot(g, n) < -0.5 * np.linalg.norm(g) for n in nn)       # et hjørnes normal peker bak flata
            if slot in (S.SLOT_GLASS_FRONT, S.SLOT_GLASS_WIRE):
                continue
            outside += any(u < 0 or u > 1 or v < 0 or v > 1 for u, v in uv)
            for i in range(1, len(f) - 1):
                tris.append((uv[0], uv[i], uv[i + 1]))
        over, used = uv_overlap(tris)
        lo, hi = m.bounds()
        rep[name]['lod%d' % m.lod] = {'triangles': m.tris(), 'uv_overlap_px_2048': over, 'uv_used_px_2048': used, 'uv_outside': outside, 'corner_normals_behind_face': flipped,
                                      'bounds_blender_m': [[round(x, 4) for x in lo], [round(x, 4) for x in hi]]}
        if over > 40 or outside or flipped:
            bad.append((name, m.lod, over, outside, flipped))
    print(name, rep[name]['lod0']['triangles'], rep[name]['lod1']['triangles'], 'overlapp', rep[name]['lod0']['uv_overlap_px_2048'], rep[name]['lod1']['uv_overlap_px_2048'],
          'bak', rep[name]['lod0']['corner_normals_behind_face'])
print('STATUS', 'PASS' if not bad else 'FAIL', bad)
if len(sys.argv) > 1:
    (Path(sys.argv[1]) / 'spec_report.json').write_text(json.dumps({'status': 'PASS' if not bad else 'FAIL', 'meshes': rep}, indent=1) + '\n')
