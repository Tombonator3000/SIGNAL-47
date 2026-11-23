"""A small reader for binary FBX (7.x): the geometry's corners, faces and UVs, the scene's axes and units, the models' own
transforms. Enough to measure a Megascans mesh (its bounds with Z up, the way its faces look) without Blender or Unreal; nothing is
written. Python standard library only.

    python3 -I fbxread.py <file.fbx>      # prints the bounds (metres, Z up) and the area facing each axis
"""
import json
import math
import struct
import sys
import zlib

_ARR = {'f': ('f', 4), 'd': ('d', 8), 'l': ('q', 8), 'i': ('i', 4), 'b': ('?', 1)}


class Node:
    __slots__ = ('name', 'props', 'children')

    def __init__(self, name, props, children):
        self.name, self.props, self.children = name, props, children

    def find(self, name):
        for c in self.children:
            if c.name == name:
                return c
        return None

    def all(self, name):
        return [c for c in self.children if c.name == name]


def _prop(data, pos):
    t = chr(data[pos]); pos += 1
    if t in 'YCILFD':
        fmt = {'Y': '<h', 'C': '<?', 'I': '<i', 'L': '<q', 'F': '<f', 'D': '<d'}[t]
        v = struct.unpack_from(fmt, data, pos)[0]
        return v, pos + struct.calcsize(fmt)
    if t in 'fdlib':
        n, enc, clen = struct.unpack_from('<III', data, pos); pos += 12
        raw = data[pos:pos + clen]; pos += clen
        if enc == 1:
            raw = zlib.decompress(raw)
        c, size = _ARR[t]
        return list(struct.unpack('<%d%s' % (n, c), raw[:n * size])), pos
    if t in 'SR':
        n = struct.unpack_from('<I', data, pos)[0]; pos += 4
        raw = data[pos:pos + n]; pos += n
        return (raw.decode('utf-8', 'replace') if t == 'S' else raw), pos
    raise ValueError('FBX property type %r' % t)


def _node(data, pos, wide):
    if wide:
        end, nprops, plen = struct.unpack_from('<QQQ', data, pos); pos += 24
    else:
        end, nprops, plen = struct.unpack_from('<III', data, pos); pos += 12
    nlen = data[pos]; pos += 1
    if end == 0:
        return None, pos
    name = data[pos:pos + nlen].decode('ascii', 'replace'); pos += nlen
    props = []
    for _ in range(nprops):
        v, pos = _prop(data, pos)
        props.append(v)
    children = []
    sentinel = 25 if wide else 13
    while pos < end:
        if end - pos == sentinel and data[pos:end] == b'\0' * sentinel:
            pos = end
            break
        child, pos = _node(data, pos, wide)
        if child is None:
            break
        children.append(child)
    return Node(name, props, children), end


def read(path):
    data = open(path, 'rb').read()
    if not data.startswith(b'Kaydara FBX Binary  \x00'):
        raise ValueError('not a binary FBX: ' + str(path))
    version = struct.unpack_from('<I', data, 23)[0]
    wide = version >= 7500
    pos, top = 27, []
    while pos < len(data):
        n, pos = _node(data, pos, wide)
        if n is None:
            break
        top.append(n)
    return Node('', [], top), version


def _p70(node):
    out = {}
    p = node.find('Properties70') if node else None
    for c in (p.children if p else []):
        if c.name == 'P' and c.props:
            out[c.props[0]] = c.props[4:]
    return out


def _rot(rx, ry, rz):
    """FBX's Euler XYZ (degrees): R = Rz * Ry * Rx, applied to column vectors."""
    a, b, c = (math.radians(v) for v in (rx, ry, rz))
    ca, sa, cb, sb, cc, sc = math.cos(a), math.sin(a), math.cos(b), math.sin(b), math.cos(c), math.sin(c)
    Rx = [[1, 0, 0], [0, ca, -sa], [0, sa, ca]]
    Ry = [[cb, 0, sb], [0, 1, 0], [-sb, 0, cb]]
    Rz = [[cc, -sc, 0], [sc, cc, 0], [0, 0, 1]]
    mul = lambda A, B: [[sum(A[i][k] * B[k][j] for k in range(3)) for j in range(3)] for i in range(3)]
    return mul(Rz, mul(Ry, Rx))


def measure(path):
    """Bounds in metres with Z up (the scene's own axes and unit honoured, each model's rotation, scale and translation applied), the
    triangles' area facing each axis, and per face its normal, area and UV centre and its UV polygon (for measuring which side of a
    sign is printed)."""
    root, version = read(path)
    gs = _p70(root.find('GlobalSettings'))
    up, ups = int(gs.get('UpAxis', [1])[0]), int(gs.get('UpAxisSign', [1])[0])
    front, fronts = int(gs.get('FrontAxis', [2])[0]), int(gs.get('FrontAxisSign', [1])[0])
    coord, coords = int(gs.get('CoordAxis', [0])[0]), int(gs.get('CoordAxisSign', [1])[0])
    unit = float(gs.get('UnitScaleFactor', [1.0])[0])   # centimetres per file unit
    objects = root.find('Objects')
    conns = root.find('Connections')
    links = {}
    for c in (conns.children if conns else []):
        if c.name == 'C' and len(c.props) >= 3 and c.props[0] == 'OO':
            links.setdefault(c.props[1], []).append(c.props[2])   # child -> parents
    models = {m.props[0]: m for m in objects.all('Model')}
    lo, hi = [1e18] * 3, [-1e18] * 3
    faces, area, uvp = [], {}, []
    # the scene's axes to a right-handed frame with Z up: X = coord axis, Z = up axis, Y = Z x X
    def to_zup(v):
        x = v[coord] * coords
        z = v[up] * ups
        # y completes a right-handed frame: Z x X
        ax = [0, 0, 0]; ax[coord] = coords
        az = [0, 0, 0]; az[up] = ups
        ay = [az[1] * ax[2] - az[2] * ax[1], az[2] * ax[0] - az[0] * ax[2], az[0] * ax[1] - az[1] * ax[0]]
        y = v[0] * ay[0] + v[1] * ay[1] + v[2] * ay[2]
        return (x, y, z)
    for g in objects.all('Geometry'):
        vtx = g.find('Vertices'); idx = g.find('PolygonVertexIndex')
        if vtx is None or idx is None:
            continue
        V = vtx.props[0]; I = idx.props[0]
        # the model this geometry hangs under: its scale, rotation (pre and local) and translation
        M = [[1, 0, 0], [0, 1, 0], [0, 0, 1]]; S = (1, 1, 1); Tr = (0, 0, 0)
        for parent in links.get(g.props[0], []):
            if parent in models:
                p = _p70(models[parent])
                pre = p.get('PreRotation', [0, 0, 0]); lr = p.get('Lcl Rotation', [0, 0, 0])
                S = tuple(p.get('Lcl Scaling', [1, 1, 1])); Tr = tuple(p.get('Lcl Translation', [0, 0, 0]))
                A, B = _rot(*pre), _rot(*lr)
                M = [[sum(A[i][k] * B[k][j] for k in range(3)) for j in range(3)] for i in range(3)]
                break
        def place(k):
            v = (V[3 * k] * S[0], V[3 * k + 1] * S[1], V[3 * k + 2] * S[2])
            v = tuple(sum(M[i][j] * v[j] for j in range(3)) + Tr[i] for i in range(3))
            return tuple(c * unit / 100. for c in to_zup(v))
        P = [place(k) for k in range(len(V) // 3)]
        for p in P:
            for k in range(3):
                lo[k] = min(lo[k], p[k]); hi[k] = max(hi[k], p[k])
        # UVs by polygon vertex (ByPolygonVertex, IndexToDirect) where the file has them
        uvn = g.find('LayerElementUV')
        UV = UVI = None
        if uvn is not None and uvn.find('UV') is not None:
            UV = uvn.find('UV').props[0]
            mapping = uvn.find('MappingInformationType').props[0] if uvn.find('MappingInformationType') else ''
            if uvn.find('UVIndex') is not None:
                UVI = uvn.find('UVIndex').props[0]
            if mapping not in ('ByPolygonVertex',):
                UV = None
        poly, start = [], 0
        for n, raw in enumerate(I):
            k = raw if raw >= 0 else ~raw
            poly.append((k, n))
            if raw < 0:
                pts = [P[a] for a, _ in poly]
                nx = ny = nz = 0.
                for t in range(1, len(pts) - 1):
                    a, b, c = pts[0], pts[t], pts[t + 1]
                    u = [b[i] - a[i] for i in range(3)]; w = [c[i] - a[i] for i in range(3)]
                    nx += u[1] * w[2] - u[2] * w[1]; ny += u[2] * w[0] - u[0] * w[2]; nz += u[0] * w[1] - u[1] * w[0]
                a2 = math.sqrt(nx * nx + ny * ny + nz * nz)
                if a2 > 0:
                    nrm = (nx / a2, ny / a2, nz / a2)
                    cu = cv = -1.
                    us = []
                    if UV is not None:
                        for _, pv in poly:
                            j = UVI[pv] if UVI is not None else pv
                            us.append((UV[2 * j], UV[2 * j + 1]))
                        cu = sum(x for x, _ in us) / len(us); cv = sum(y for _, y in us) / len(us)
                    faces.append((nrm, a2 / 2, cu, cv))
                    uvp.append(us)
                    for name, val in (('+X', nrm[0]), ('-X', -nrm[0]), ('+Y', nrm[1]), ('-Y', -nrm[1]), ('+Z', nrm[2]), ('-Z', -nrm[2])):
                        if val > .9:
                            area[name] = area.get(name, 0.) + a2 / 2
                poly = []
    size = [hi[k] - lo[k] for k in range(3)]
    return {'version': version, 'axes': {'up': up, 'up_sign': ups, 'front': front, 'front_sign': fronts, 'coord': coord, 'coord_sign': coords},
            'unit_cm': unit, 'min_m': lo, 'max_m': hi, 'size_m': size, 'area_by_facing_m2': area, 'faces': faces, 'uv_polys': uvp}


if __name__ == '__main__':
    m = measure(sys.argv[1])
    m.pop('faces')
    m.pop('uv_polys')
    print(json.dumps(m, indent=1))
