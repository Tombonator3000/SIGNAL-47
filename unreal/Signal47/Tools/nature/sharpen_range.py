#!/usr/bin/env python3
"""SM_S47_NatureRange: the range's near hills with sharper gullies and spurs and harder beds standing out as ledges (NATURE-20261201).

NumPy, SciPy, Pillow; starts neither Blender nor Unreal. The range (build_range.py) grew its hills from a drainage network, but from
the road at 1-3 km its valleys are shallow and its crests round: bread loaves. This takes the same surface (cache/range_R.npy) and
- deepens what is cut in and lifts what stands out, at 18 and 55 m (an unsharp mask of the drainage the land already has: every
  valley it deepens is one the water made; nothing new is cut where there was no valley),
- steps the slopes of 12-40 degrees in beds of 14-30 m that dip a little and come and go along a hill (soft terraces: ledges and
  benches of the harder beds), most on the mid slopes,
and leaves everything else as it was: nothing within 12 m of the plain (the foot, the fans, all the player and the truck can reach:
S47Relief and range_foot.bin stay valid, the change there is 0), nothing past 9 km (the measured map), and no point of a hill
falls below 60 % of its height over the plain.

The mesh is the range's own (SM_FF_Range.glb, its triangles and UVs) with each vertex moved by the change under it, so UV0, the
material's maps and S47's frame are as before; the normals and T_Nature_Range_N come from the new surface.

    python3 sharpen_range.py --terrain <terreng-2026-11-07/freeformterrain> --out <dir>

Out: <out>/SM_S47_NatureRange.glb, <out>/T_Nature_Range_N.png, <out>/range_R_nature.npy, <out>/sharpen.json
"""
import argparse
import json
import struct
from pathlib import Path

import numpy as np
from PIL import Image
from scipy import ndimage as ndi

N = 4097
EXTENT = 24000.0
CELL = EXTENT / 4096
X0, Z0 = -1100.0 - EXTENT / 2, -200.0 - EXTENT / 2
MESA_Z = 2060.0
KEEP_M = 12.0          # metres over the plain under which nothing changes
SHARP = ((3.0, .55), (9.5, .45))   # gauss sigma in cells, gain
LEDGE = .32            # how far a slope goes toward its terraces
DOWN, UP = -18.0, 10.0
SEED = 4711


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def noise(rng, n, sig):
    a = ndi.gaussian_filter(rng.standard_normal((n // 4 + 1, n // 4 + 1)).astype(np.float32), sig / 4)
    a = (a - a.mean()) / (a.std() + 1e-6)
    return ndi.zoom(a, n / a.shape[0], order=1)[:n, :n]


def read_glb(path):
    b = path.read_bytes()
    jl = struct.unpack_from('<I', b, 12)[0]
    js = json.loads(b[20:20 + jl])
    bin0 = 20 + jl + 8
    prim = js['meshes'][0]['primitives'][0]

    def acc(i):
        a = js['accessors'][i]
        v = js['bufferViews'][a['bufferView']]
        comps = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}[a['type']]
        dt = '<u4' if a['componentType'] == 5125 else '<f4'
        return np.frombuffer(b, dt, a['count'] * comps, bin0 + v['byteOffset'] + a.get('byteOffset', 0)).reshape(-1, comps).copy()
    at = prim['attributes']
    return dict(pos=acc(at['POSITION']), normal=acc(at['NORMAL']), uv0=acc(at['TEXCOORD_0']), uv1=acc(at['TEXCOORD_1']), color=acc(at['COLOR_0']),
                idx=acc(prim['indices']).ravel())


def write_glb(path, name, pos, normal, uv0, uv1, color, indices):
    """As Tools/freeformterrain/build_mesh.py writes it: one mesh, one primitive, one material."""
    arrays = [(pos.astype('<f4'), 5126, 'VEC3', 34962, True), (normal.astype('<f4'), 5126, 'VEC3', 34962, False), (uv0.astype('<f4'), 5126, 'VEC2', 34962, False),
              (uv1.astype('<f4'), 5126, 'VEC2', 34962, False), (color.astype('<f4'), 5126, 'VEC4', 34962, False), (indices.astype('<u4').ravel(), 5125, 'SCALAR', 34963, False)]
    chunks, views, accessors, offset = [], [], [], 0
    for arr, ctype, kind, target, bounds in arrays:
        data = arr.tobytes()
        views.append({'buffer': 0, 'byteOffset': offset, 'byteLength': len(data), 'target': target})
        item = {'bufferView': len(views) - 1, 'componentType': ctype, 'count': int(arr.shape[0] if arr.ndim > 1 else arr.size), 'type': kind}
        if bounds:
            item['min'] = arr.min(axis=0).astype(float).tolist()
            item['max'] = arr.max(axis=0).astype(float).tolist()
        accessors.append(item)
        chunks.append(data)
        offset += len(data)
        pad = (4 - offset % 4) % 4
        if pad:
            chunks.append(b'\0' * pad)
            offset += pad
    gltf = {'asset': {'version': '2.0', 'generator': 'S47 nature sharpen_range'}, 'scene': 0, 'scenes': [{'nodes': [0]}], 'nodes': [{'name': name, 'mesh': 0}],
            'meshes': [{'name': name, 'primitives': [{'attributes': {'POSITION': 0, 'NORMAL': 1, 'TEXCOORD_0': 2, 'TEXCOORD_1': 3, 'COLOR_0': 4}, 'indices': 5, 'material': 0}]}],
            'materials': [{'name': 'M_FF_GroundSlot', 'pbrMetallicRoughness': {'baseColorFactor': [1, 1, 1, 1], 'metallicFactor': 0, 'roughnessFactor': 1}}],
            'accessors': accessors, 'bufferViews': views, 'buffers': [{'byteLength': offset}]}
    js = json.dumps(gltf, separators=(',', ':')).encode()
    js += b' ' * ((4 - len(js) % 4) % 4)
    body = b''.join(chunks)
    with open(path, 'wb') as f:
        f.write(struct.pack('<III', 0x46546C67, 2, 12 + 8 + len(js) + 8 + len(body)))
        f.write(struct.pack('<II', len(js), 0x4E4F534A) + js)
        f.write(struct.pack('<II', len(body), 0x004E4942) + body)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--terrain', type=Path, required=True)
    ap.add_argument('--out', type=Path, required=True)
    a = ap.parse_args()
    cache = a.terrain / 'cache'
    R = np.load(cache / 'range_R.npy').astype(np.float32)
    G = np.load(cache / 'range_G.npy').astype(np.float32)
    D = ndi.zoom(np.load(cache / 'range_D.npy').astype(np.float32), N / 1025, order=1)[:N, :N]
    A = R - G
    rng = np.random.default_rng(SEED)
    # where: the near made hills, from 12 m over the plain, fully from 45 m; out to 9 km
    w = smooth(KEEP_M, 45.0, A) * (1 - smooth(7000.0, 9000.0, D))
    # 1. the drainage it has, sharper: valleys deeper, spurs and crests higher
    delta = np.zeros_like(R)
    for sig, gain in SHARP:
        delta += gain * (R - ndi.gaussian_filter(R, sig))
    # 2. harder beds as ledges: soft terraces on the mid slopes, beds that dip (about 1.5 degrees) and come and go along a hill
    gz, gx = np.gradient(R, CELL)
    deg = np.degrees(np.arctan(np.hypot(gx, gz)))
    yy, xx = np.mgrid[0:N, 0:N].astype(np.float32)
    step = 22.0 + 7.0 * noise(rng, N, 300)
    step = np.clip(step, 14.0, 30.0)
    hb = R + (xx * .022 - yy * .011) * CELL + 6.0 * noise(rng, N, 120)
    t = hb / step
    fr = t - np.floor(t)
    terr = (np.floor(t) + smooth(.62, .92, fr)) * step - (hb - R)
    hard = smooth(-.2, .6, noise(rng, N, 220))
    ledge = (terr - R) * LEDGE * smooth(12.0, 20.0, deg) * (1 - smooth(34.0, 42.0, deg)) * hard
    change = np.clip(delta + ledge, DOWN, UP) * w
    R2 = R + change
    # no point falls below 60 % of its height over the plain, nor under KEEP_M where it was over it
    floor_ = np.where(A >= KEEP_M, np.maximum(A * .6, KEEP_M), A) + G
    R2 = np.maximum(R2, np.minimum(floor_, R))
    change = R2 - R
    report = {'changed_cells': int((np.abs(change) > .05).sum()), 'change_p1_p99': np.percentile(change[w > .5], [1, 50, 99]).tolist() if (w > .5).any() else None,
              'max_down': float(change.min()), 'max_up': float(change.max()), 'under_keep_changed': int((np.abs(change[A < KEEP_M]) > 1e-4).sum())}
    a.out.mkdir(parents=True, exist_ok=True)
    np.save(a.out / 'range_R_nature.npy', R2)
    # the mesh: each vertex moved by the change under it (skirts with their edge), normals from the new surface
    mesh = read_glb(a.terrain / 'mesh' / 'SM_FF_Range.glb')
    P = mesh['pos']
    c = (P[:, 0] - X0) / CELL
    r = (P[:, 2] + MESA_Z - Z0) / CELL
    dv = ndi.map_coordinates(change, [r, c], order=1, mode='nearest')
    P[:, 1] += dv
    g2z, g2x = np.gradient(R2, CELL)
    nx = ndi.map_coordinates(-g2x, [r, c], order=1, mode='nearest')
    nz = ndi.map_coordinates(-g2z, [r, c], order=1, mode='nearest')
    nv = np.stack([nx, np.ones_like(nx), nz], 1)
    nv /= np.linalg.norm(nv, axis=1, keepdims=True)
    write_glb(a.out / 'SM_S47_NatureRange.glb', 'SM_S47_NatureRange', P, nv, mesh['uv0'], mesh['uv1'], mesh['color'], mesh['idx'])
    # the normal map as build_range.py writes T_FF_Range_N: object space (x, z, y), z rebuilt in the material
    L = np.sqrt(g2x * g2x + g2z * g2z + 1)
    rgb = np.dstack([-g2x / L, -g2z / L, 1 / L]) * .5 + .5
    rgb[..., 2] = 1
    Image.fromarray((np.clip(rgb[:-1, :-1], 0, 1) * 255 + .5).astype(np.uint8)).save(a.out / 'T_Nature_Range_N.png', compress_level=4)
    report['vertices'] = int(len(P))
    report['vertex_change_p1_p99'] = np.percentile(dv, [1, 99]).tolist()
    (a.out / 'sharpen.json').write_text(json.dumps(report, indent=1) + '\n')
    print(json.dumps(report))


if __name__ == '__main__':
    main()
