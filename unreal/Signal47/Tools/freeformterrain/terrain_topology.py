"""Read-only topology checks for build_mesh road GLBs, in local XZ metres.

topology(path, sites, False) returns per-site diagnostics. Require every
row's 'ok' flag for each of the visual and collision meshes independently.
Use base=True only when inspecting uncut input. Invalid input raises.
"""
import json
import math
import struct
from pathlib import Path

import numpy as n


def require(ok, message):
    if not ok:
        raise ValueError(str(message))


def _uint(value):
    require(type(value) is int and value >= 0, 'Invalid GLB index, offset or count')
    return value


def _item(items, index):
    require(_uint(index) < len(items), 'GLB reference outside array')
    return items[index]


def load(path):
    """Read the single, packed triangle primitive emitted by build_mesh."""
    path = Path(path)
    with path.open('rb') as stream:
        magic, version, length, size, tag = struct.unpack('<4sIII4s', stream.read(20))
        require(magic == b'glTF' and version == 2 and length == path.stat().st_size
                and tag == b'JSON' and 0 < size <= length - 28, path)
        doc = json.loads(stream.read(size))
        size, kind = struct.unpack('<I4s', stream.read(8))
        offset = stream.tell()
        buffer, = doc['buffers']
        limit = _uint(buffer['byteLength'])
        require(kind == b'BIN\0' and offset + size == length and 'uri' not in buffer
                and 0 <= size - limit <= 3, 'Unexpected GLB buffer')
        mesh, = doc['meshes']
        primitive, = mesh['primitives']
        require(primitive.get('mode', 4) == 4, 'Expected triangle list')

        def vectors(index, position):
            acc = _item(doc['accessors'], index)
            view = _item(doc['bufferViews'], acc['bufferView'])
            require(view['buffer'] == 0 and 'byteStride' not in view and 'sparse' not in acc
                    and not acc.get('normalized', False), 'Expected tightly packed accessor')
            kind = acc['componentType']
            require(acc['type'] == ('VEC3' if position else 'SCALAR')
                    and (kind == 5126 if position else kind in (5123, 5125)), 'Unexpected accessor type')
            dtype = n.dtype({5126: '<f4', 5125: '<u4', 5123: '<u2'}[kind])
            start = _uint(view.get('byteOffset', 0))
            length = _uint(view['byteLength'])
            local = _uint(acc.get('byteOffset', 0))
            count = _uint(acc['count']) * (3 if position else 1)
            require(count > 0 and count % 3 == 0 and start + length <= limit
                    and local + count * dtype.itemsize <= length
                    and (start + local) % dtype.itemsize == 0, 'Invalid GLB triangle or byte range')
            return n.memmap(stream, mode='r', dtype=dtype, offset=offset + start + local,
                            shape=(count // 3, 3))

        points = vectors(primitive['attributes']['POSITION'], True)
        triangles = vectors(primitive['indices'], False)
        for i in range(0, len(points), 65536):
            require(n.isfinite(points[i:i+65536]).all(), 'Non-finite GLB position')
        require(triangles.max() < len(points), 'Triangle index outside POSITION array')
        return points, triangles


def box(p, g=0):
    require(p.get('yaw', 0) == 0, 'Only axis-aligned sites')
    require(all(math.isfinite(v) for v in (p['x'], p['z'], p['hx'], p['hz'], p.get('y', 0), g))
            and p['hx'] > 0 and p['hz'] > 0 and g >= 0, 'Invalid pad or cut')
    return n.array([p['x']-p['hx']-g, p['z']-p['hz']-g, p['x']+p['hx']+g, p['z']+p['hz']+g])


def intersects(E, r):
    lo = n.zeros(len(E))
    hi = lo + 1
    for i in (0, 1):
        a = E[:, 0, 2 * i]
        d = E[:, 1, 2 * i] - a
        mask = d == 0
        hi[mask & ((a < r[i]) | (a > r[i + 2]))] = -1
        u = (r[i] - a) / n.where(mask, 1, d)
        v = (r[i + 2] - a) / n.where(mask, 1, d)
        lo = n.where(mask, lo, n.maximum(lo, n.minimum(u, v)))
        hi = n.where(mask, hi, n.minimum(hi, n.maximum(u, v)))
    return hi >= lo

# Split projected T-junctions for diagnostics only. Never weld unequal XYZ.
def examine(B, g, cuts):
    B = B.copy()
    overhang = 0
    worst = 0.0
    sample = None
    pending = {}
    raw_t = 0
    for a, b in B:
        if (a[0], a[2]) > (b[0], b[2]):
            a, b = (b, a)
        v = (b - a)[[0, 2]]
        if v @ v == 0:
            overhang += 1
            continue
        U = B.reshape(-1, 3)
        w = U[:, [0, 2]] - a[[0, 2]]
        t = w @ v / (v @ v)
        valid = (t > 0) & (t < 1) & (n.linalg.norm(w - t[:, None] * v, axis=1) < 1e-08)
        if valid.any() and intersects(n.stack([a, b])[None], g)[0]:
            raw_t += 1
        c = n.unique(n.r_[0, t[valid], 1])
        pts = a + c[:, None] * (b - a)
        for i, j in zip(pts[:-1], pts[1:]):
            edge = n.stack((i, j))
            loc = tuple(n.round(edge[:, [0, 2]].ravel(), 7))
            pending.setdefault(loc, []).append(edge)
    boundaries = []
    pairs = 0
    cut_length = 0
    bad = []
    verges = 0
    for loc, edges in pending.items():
        e = edges[0]
        if not intersects(e[None, :, :], g)[0]:
            continue
        # The two highway verges each have a separate height sheet.
        if len(edges) > 2 and 6 <= abs(loc[0]) <= 18 and (6 <= abs(loc[2]) <= 18):
            edges = edges.copy()
            while len(edges) > 2:
                i, j = min(((i, j) for i in range(len(edges)) for j in range(i + 1, len(edges))),
                           key=lambda ij: abs(edges[ij[0]][:, 1] - edges[ij[1]][:, 1]).max())
                if abs(edges[i][:, 1] - edges[j][:, 1]).max() > 1e-05:
                    break
                del edges[j], edges[i]
                pairs += 1
            e = edges[0]
        if len(edges) == 2:
            pairs += 1
            diff = abs(e[:, 1] - edges[1][:, 1])
            if diff.max() > worst:
                worst = float(diff.max())
                sample = e[diff.argmax()].tolist()
            if diff.max() > 1e-05:
                bad.append(['height', *map(n.ndarray.tolist, edges)])
            continue
        if len(edges) > 2:
            bad.append(['multiple', *map(n.ndarray.tolist, edges)])
            continue
        if loc[0] == loc[2] and abs(loc[0]) in (6, 18):
            verges += 1
            continue
        cut = False
        for h in cuts:
            if any(((abs(e[:, 2 * j] - lim) < 0.0003).all()
                    and e[:, 2 - 2 * j].min() >= h[1 - j] - 0.0003
                    and (e[:, 2 - 2 * j].max() <= h[3 - j] + 0.0003)
                    for j in (0, 1) for lim in (h[j], h[j + 2]))):
                cut = True
                break
        if cut:
            boundaries.append(loc)
            cut_length += float(n.linalg.norm((e[1] - e[0])[[0, 2]]))
        else:
            bad.append(['unpaired', e.tolist()])
    return dict(t_edges=raw_t, paired=pairs, vertical_m=worst, at=sample, cut_m=cut_length,
                cut_edges=len(boundaries), verges=verges, vertical_edges=overhang, errors=bad)


def topology(mesh_path, sites, base=False):
    require(type(base) is bool and sites and all((row['pads'] for row in sites.values())), 'Empty site or pad list')
    require(all((math.isfinite(p['bank']) and p['bank'] >= 0 for row in sites.values() for p in row['pads'])), 'Invalid pad bank')
    P, T = load(mesh_path)
    boxes = [box(p, p['bank'] + 21.5) for s in sites.values() for p in s['pads']]
    r = n.r_[n.min(boxes, axis=0)[:2], n.max(boxes, axis=0)[2:]]
    # Closed bounds retain adjacent triangles even at a shared vertex.
    pieces = []
    for i in range(0, len(T), 65536):
        t = T[i:i + 65536]
        x = P[t, 0]
        z = P[t, 2]
        m = (x.min(1) <= r[2]) & (x.max(1) >= r[0]) & (z.min(1) <= r[3]) & (z.max(1) >= r[1])
        if m.any():
            pieces.append(t[m])
    require(pieces, 'No triangles at these sites')
    V, t = n.unique(P[n.concatenate(pieces).ravel()], axis=0, return_inverse=True)
    V = V.astype(float)
    t = t.reshape(-1, 3)
    E = n.concatenate([t[:, [0, 1]], t[:, [1, 2]], t[:, [2, 0]]])
    edges, counts = n.unique(n.sort(E, axis=1), axis=0, return_counts=True)
    X = V[edges]
    tri = V[t]
    result = {}
    for site, row in sites.items():
        inside = n.logical_or.reduce([intersects(X, box(p, p['bank'] + 1.5)) for p in row['pads']])
        B = X[counts == 1]
        raws = B[n.logical_or.reduce([intersects(B, box(p, p['bank'] + 1.5)) for p in row['pads']])]
        cuts = [box(c) for c in row.get('cuts', [])] if not base else []
        cut_expected = sum((2 * sum(c[2:] - c[:2]) for c in cuts))
        grids = [box(p, p['bank'] + 1.5) for p in row['pads']]
        g = n.r_[n.min(grids, axis=0)[:2], n.max(grids, axis=0)[2:]]
        subset = B[intersects(B, g + [-16, -16, 16, 16])]
        stats = examine(subset, g, cuts)
        area_error = []
        reversed_count = 0
        for q in grids:
            actual, rev = coverage(tri, q)
            reversed_count += rev
            # Account for the extra coverage of the two highway verge sheets.
            verge = sum((max(min(q[2], x + 12) - max(q[0], x), 0) * (q[3] - q[1]) for x in (-18, 6)))
            expect = n.prod(q[2:] - q[:2]) + verge - sum(
                (n.maximum(n.minimum(q[2:], c[2:]) - n.maximum(q[:2], c[:2]), 0).prod() for c in cuts))
            area_error.append(float(actual - expect))
        bad = int((inside & (counts > 2)).sum())
        ok = bool(inside.any() and (not stats['errors']) and (not stats['vertical_edges'])
                  and (not bad) and (not reversed_count) and (abs(stats['cut_m'] - cut_expected) < 0.003)
                  and (max(map(abs, area_error)) < 0.01))
        result[site] = dict(ok=ok, edges=int(inside.sum()), unshared=len(raws),
                            cut_expected=float(cut_expected), over_two=bad, flipped=reversed_count,
                            delta_area_m2=area_error, unshared_xyz=raws.tolist(), **stats)
    return result

# Clip triangles to the site rectangle before testing area and winding.
def coverage(tri, g):
    p = tri[:, :, [0, 2]]
    p = p[((p.min(1) < g[2:]) & (p.max(1) > g[:2])).all(1)]
    full = ((p >= g[:2]) & (p <= g[2:])).all((1, 2))

    def double(x, y):
        return x[..., 0] * y[..., 1] - x[..., 1] * y[..., 0]
    q = p[full]
    a = double(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0])
    area = abs(a).sum()
    pos = int((a > 1e-10).sum())
    for poly in p[~full]:
        for axis, limit, sign in [(0, g[0], 1), (1, g[1], 1), (0, g[2], -1), (1, g[3], -1)]:
            if not len(poly):
                break
            out = []
            a = poly[-1]
            for b in poly:
                i = sign * (a[axis] - limit) >= 0
                j = sign * (b[axis] - limit) >= 0
                if i != j:
                    out.append(a + (b - a) * ((limit - a[axis]) / (b[axis] - a[axis])))
                if j:
                    out.append(b)
                a = b
            poly = out
        if len(poly) >= 3:
            sa = sum((double(poly[k] - poly[0], poly[k + 1] - poly[0]) for k in range(1, len(poly) - 1)))
            area += abs(sa)
            pos += int(sa > 1e-10)
    # build_mesh GLBs use +Y up. Positive signed XZ area faces down.
    # A fully inverted surface has no mixed winding but is still invalid.
    return (area * 0.5, pos)
