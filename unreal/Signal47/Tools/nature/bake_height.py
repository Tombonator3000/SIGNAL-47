#!/usr/bin/env python3
"""T_Nature_Height: the height of the range and the mesas over the range's map, for their shadows on themselves (NATURE-20261201).

NumPy, SciPy, Pillow; starts neither Blender nor Unreal. The range's surface (cache/range_R.npy of build_range.py, road-local metres, 4097
cells over 24 km) and the mesas' vertices (SM_S47_Mesas.glb of build_mesas.py, in the range's own frame) are put on one grid of
SIZE x SIZE texels at the range's own UV0, and written as a 16-bit grey PNG: h = v * SPAN - LOW metres.

    python3 bake_height.py --terrain <terreng-2026-11-07/freeformterrain> --mesas <build_mesas --out> --out <dir>

The material (import_nature.py) marches from each pixel toward the sun through this map: so a hill and a mesa shade themselves and the
range's own plain beyond the game's ground, and never the ground the player walks on (that is no part of the range).
"""
import argparse
import json
import struct
from pathlib import Path

import numpy as np
from PIL import Image
from scipy import ndimage as ndi

SIZE = 2048
LOW, SPAN = 50.0, 1500.0
N = 4097
EXTENT = 24000.0
CELL = EXTENT / 4096
X0, Z0 = -1100.0 - EXTENT / 2, -200.0 - EXTENT / 2
MESA_Z = 2060.0


def read_glb(path):
    b = path.read_bytes()
    jl = struct.unpack_from('<I', b, 12)[0]
    js = json.loads(b[20:20 + jl])
    bin0 = 20 + jl + 8
    prim = js['meshes'][0]['primitives'][0]

    def acc(i, comps):
        a = js['accessors'][i]
        v = js['bufferViews'][a['bufferView']]
        return np.frombuffer(b, '<f4', a['count'] * comps, bin0 + v['byteOffset'] + a.get('byteOffset', 0)).reshape(-1, comps)
    a = js['accessors'][prim['indices']]
    v = js['bufferViews'][a['bufferView']]
    tris = np.frombuffer(b, '<u4', a['count'], bin0 + v['byteOffset'] + a.get('byteOffset', 0)).reshape(-1, 3)
    return acc(prim['attributes']['POSITION'], 3), acc(prim['attributes']['TEXCOORD_0'], 2), tris


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--terrain', type=Path, required=True)
    ap.add_argument('--mesas', type=Path)
    ap.add_argument('--out', type=Path, required=True)
    ap.add_argument('--range-npy', type=Path, default=None, help='the range surface to use (sharpen_range.py range_R_nature.npy); else cache/range_R.npy')
    a = ap.parse_args()
    R = np.load(a.range_npy or a.terrain / 'cache' / 'range_R.npy')
    # texel i's middle is at u = (i + .5) / SIZE; the range's cell c at u = (c + .5) / N
    c = (np.arange(SIZE) + .5) / SIZE * N - .5
    rr, cc = np.meshgrid(c, c, indexing='ij')
    H = ndi.map_coordinates(R, [rr, cc], order=1, mode='nearest').astype(np.float32)
    # (no max filter: a texel above the land drawn under it shades its own sunlit slope; the march starts 25 m out instead)
    report = {'size': SIZE, 'low': LOW, 'span': SPAN, 'range_min': float(H.min()), 'range_max': float(H.max())}
    if a.mesas and (a.mesas / 'SM_S47_Mesas.glb').exists():
        P, UV, T = read_glb(a.mesas / 'SM_S47_Mesas.glb')
        # by UV0 (the range's map, build_mesas.py), and checked against the position: road x, height, z - 2060
        u_pos = ((P[:, 0] - X0) / CELL + .5) / N
        v_pos = ((P[:, 2] + MESA_Z - Z0) / CELL + .5) / N
        report['mesa_uv_vs_position_max'] = float(max(np.abs(u_pos - UV[:, 0]).max(), np.abs(v_pos - UV[:, 1]).max()))
        # every triangle sampled on a barycentric grid finer than a texel (the cliffs' triangles run to about 40 m)
        M = np.full((SIZE, SIZE), -1e9, np.float32)
        Q = np.stack([u_pos * SIZE, v_pos * SIZE, P[:, 1]], 1)
        k = 8
        for i in range(k + 1):
            for j in range(k + 1 - i):
                w0, w1 = i / k, j / k
                w2 = 1 - w0 - w1
                q = Q[T[:, 0]] * w0 + Q[T[:, 1]] * w1 + Q[T[:, 2]] * w2
                ix = np.clip(q[:, 0].astype(int), 0, SIZE - 1)
                iy = np.clip(q[:, 1].astype(int), 0, SIZE - 1)
                np.maximum.at(M, (iy, ix), q[:, 2].astype(np.float32))
        got = M > -1e8
        report['mesa_texels'] = int(got.sum())
        report['mesa_max'] = float(M[got].max()) if got.any() else None
        H = np.where(got, np.maximum(H, M), H)
    H = ndi.gaussian_filter(H, .6)
    v = np.clip((H + LOW) / SPAN, 0, 1)
    a.out.mkdir(parents=True, exist_ok=True)
    Image.fromarray((v * 65535 + .5).astype(np.uint16)).save(a.out / 'T_Nature_Height.png')
    report['quantum_m'] = SPAN / 65535
    (a.out / 'bake_height.json').write_text(json.dumps(report, indent=1) + '\n')
    print(json.dumps(report))


if __name__ == '__main__':
    main()
