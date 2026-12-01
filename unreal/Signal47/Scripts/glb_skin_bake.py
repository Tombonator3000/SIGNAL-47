#!/usr/bin/env python3
"""PLAY-1127-D: bake a skinned glTF's armature and mesh-node transforms into its data, so every importer reads one frame.

The farm dog and the coyote (Tools/animals/src, Quaternius' husky and wolf, exported by FBX2glTF) never show in the game: S47Animals
refuses both rigs ("the mesh and its skeleton are in different frames (paws 38 % and head 39 % up the mesh; 38936 units along up)").
Cause: in both files the armature node and the skinned mesh node carry the same transform (rotation -90 deg about x, scale 100). glTF
says a skinned mesh node's own transform is ignored (the joints place the skin); Unreal's Interchange import applies it to the
vertices all the same (InterchangeSkeletalMeshFactory: the mesh node's SceneGlobalTransform is fetched with the payload), while the
skeleton's bind pose comes from the inverse bind matrices, in the mesh's own frame. The mesh is then turned a quarter and a hundred
times larger than its bones. simulate_import() below reproduces the game's numbers from the file alone (the dog: paws 39 % and head
40 % up its length; the coyote: 54 % and 54 %).

bake() writes a copy where nothing depends on how a node transform over a skin is read: the armature's transform (A = T R s, uniform
scale) goes into the joints (every translation under it times s; its direct children also turned by R and moved by T, in their rest
pose and in every animation key), the inverse bind matrices become S IBM A^-1, the vertices A v and the normals R n, and the armature
and every skinned mesh node get the identity. What glTF draws is unchanged (skinned_positions() before and after, in the rest pose
and in an animation's first frame), and the joints stand in the vertices' frame with no scale.

Pure Python, no engine: python3 glb_skin_bake.py IN.glb OUT.glb (prints what it did), or import bake / skinned_positions /
simulate_import. Used by Tools/animals/import_animals.py (S47_ANIMALS_BAKE_NODES, 1 by default; 0 imports the files as they are).
"""
import json
import math
import struct
import sys

COMPONENTS = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}
FORMATS = {5120: 'b', 5121: 'B', 5122: 'h', 5123: 'H', 5125: 'I', 5126: 'f'}
NORMS = {5120: 127., 5121: 255., 5122: 32767., 5123: 65535.}


class BakeError(Exception):
    pass


# ---------- the file ----------

def read_glb(path):
    data = open(path, 'rb').read()
    magic, version, _ = struct.unpack_from('<III', data, 0)
    if magic != 0x46546C67 or version != 2:
        raise BakeError('%s is not a glTF 2 binary' % path)
    off, gltf, binary = 12, None, b''
    while off < len(data):
        n, kind = struct.unpack_from('<II', data, off)
        chunk = data[off + 8:off + 8 + n]
        if kind == 0x4E4F534A:
            gltf = json.loads(chunk.decode('utf-8'))
        elif kind == 0x004E4942:
            binary = bytes(chunk)
        off += 8 + n
    if gltf is None:
        raise BakeError('%s has no JSON chunk' % path)
    return gltf, bytearray(binary)


def write_glb(path, gltf, binary):
    js = json.dumps(gltf, separators=(',', ':')).encode('utf-8')
    js += b' ' * (-len(js) % 4)
    binary = bytes(binary) + b'\0' * (-len(binary) % 4)
    total = 12 + 8 + len(js) + (8 + len(binary) if binary else 0)
    with open(path, 'wb') as f:
        f.write(struct.pack('<III', 0x46546C67, 2, total))
        f.write(struct.pack('<II', len(js), 0x4E4F534A) + js)
        if binary:
            f.write(struct.pack('<II', len(binary), 0x004E4942) + binary)


def read_accessor(gltf, binary, index):
    a = gltf['accessors'][index]
    if 'sparse' in a:
        raise BakeError('accessor %d is sparse' % index)
    n = COMPONENTS[a['type']]
    if 'bufferView' not in a:
        return [tuple([0.] * n) for _ in range(a['count'])]
    bv = gltf['bufferViews'][a['bufferView']]
    if bv.get('buffer', 0) != 0:
        raise BakeError('accessor %d is not in the binary chunk' % index)
    fmt = FORMATS[a['componentType']]
    size = struct.calcsize('<' + fmt)
    stride = bv.get('byteStride') or size * n
    base = bv.get('byteOffset', 0) + a.get('byteOffset', 0)
    out = []
    for k in range(a['count']):
        v = struct.unpack_from('<%d%s' % (n, fmt), binary, base + k * stride)
        if a.get('normalized') and a['componentType'] in NORMS:
            v = tuple(max(x / NORMS[a['componentType']], -1.) for x in v)
        out.append(v)
    return out


def append_floats(gltf, binary, like, rows, minmax=None):
    """A new float accessor shaped as accessor `like`, with rows; returns its index."""
    old = gltf['accessors'][like]
    n = COMPONENTS[old['type']]
    binary.extend(b'\0' * (-len(binary) % 4))
    start = len(binary)
    stored = []
    for r in rows:
        if len(r) != n:
            raise BakeError('row of %d for a %s' % (len(r), old['type']))
        packed = struct.pack('<%df' % n, *r)
        binary.extend(packed)
        stored.append(struct.unpack('<%df' % n, packed))
    rows = stored  # (min and max as stored, in 32 bits)
    gltf['bufferViews'].append({'buffer': 0, 'byteOffset': start, 'byteLength': len(binary) - start})
    acc = {k: v for k, v in old.items() if k not in ('bufferView', 'byteOffset', 'sparse', 'min', 'max', 'normalized')}
    acc.update(bufferView=len(gltf['bufferViews']) - 1, componentType=5126, count=len(rows))
    if minmax or 'min' in old or 'max' in old:
        acc['min'] = [min(r[i] for r in rows) for i in range(n)] if rows else [0.] * n
        acc['max'] = [max(r[i] for r in rows) for i in range(n)] if rows else [0.] * n
    gltf['accessors'].append(acc)
    gltf['buffers'][0]['byteLength'] = len(binary)
    return len(gltf['accessors']) - 1


# ---------- the maths (4x4 row-major lists, quaternions x y z w) ----------

def qmul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz)


def qnorm(q):
    m = math.sqrt(sum(x * x for x in q)) or 1.
    return tuple(x / m for x in q)


def qrot(q, v):
    x, y, z, w = q
    tx, ty, tz = 2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0])
    return (v[0] + w * tx + y * tz - z * ty, v[1] + w * ty + z * tx - x * tz, v[2] + w * tz + x * ty - y * tx)


def mat_trs(t=(0, 0, 0), r=(0, 0, 0, 1), s=(1, 1, 1)):
    x, y, z, w = r
    R = [[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
         [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
         [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]
    return [[R[i][0] * s[0], R[i][1] * s[1], R[i][2] * s[2], t[i]] for i in range(3)] + [[0., 0., 0., 1.]]


def mat_mul(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)] for i in range(4)]


def mat_inv(m):
    a = [list(r) + [1. if i == j else 0. for j in range(4)] for i, r in enumerate(m)]
    for c in range(4):
        p = max(range(c, 4), key=lambda r: abs(a[r][c]))
        if abs(a[p][c]) < 1e-30:
            raise BakeError('a matrix that cannot be inverted')
        a[c], a[p] = a[p], a[c]
        d = a[c][c]
        a[c] = [x / d for x in a[c]]
        for r in range(4):
            if r != c and a[r][c]:
                f = a[r][c]
                a[r] = [x - f * y for x, y in zip(a[r], a[c])]
    return [r[4:] for r in a]


def mat_point(m, v):
    return tuple(m[i][0] * v[0] + m[i][1] * v[1] + m[i][2] * v[2] + m[i][3] for i in range(3))


def mat_from_cols(v):
    return [[v[c * 4 + r] for c in range(4)] for r in range(4)]


def mat_to_cols(m):
    return tuple(m[r][c] for c in range(4) for r in range(4))


def mat_quat(R):
    tr = R[0][0] + R[1][1] + R[2][2]
    if tr > 0:
        s = math.sqrt(tr + 1.) * 2
        q = ((R[2][1] - R[1][2]) / s, (R[0][2] - R[2][0]) / s, (R[1][0] - R[0][1]) / s, .25 * s)
    elif R[0][0] > R[1][1] and R[0][0] > R[2][2]:
        s = math.sqrt(1. + R[0][0] - R[1][1] - R[2][2]) * 2
        q = (.25 * s, (R[0][1] + R[1][0]) / s, (R[0][2] + R[2][0]) / s, (R[2][1] - R[1][2]) / s)
    elif R[1][1] > R[2][2]:
        s = math.sqrt(1. + R[1][1] - R[0][0] - R[2][2]) * 2
        q = ((R[0][1] + R[1][0]) / s, .25 * s, (R[1][2] + R[2][1]) / s, (R[0][2] - R[2][0]) / s)
    else:
        s = math.sqrt(1. + R[2][2] - R[0][0] - R[1][1]) * 2
        q = ((R[0][2] + R[2][0]) / s, (R[1][2] + R[2][1]) / s, .25 * s, (R[1][0] - R[0][1]) / s)
    return qnorm(q)


def node_matrix(node):
    if 'matrix' in node:
        return mat_from_cols(node['matrix'])
    return mat_trs(node.get('translation', (0, 0, 0)), node.get('rotation', (0, 0, 0, 1)), node.get('scale', (1, 1, 1)))


def is_identity(m, eps=1e-9):
    return all(abs(m[i][j] - (1. if i == j else 0.)) <= eps for i in range(4) for j in range(4))


def parents_of(gltf):
    par = {}
    for i, n in enumerate(gltf.get('nodes', [])):
        for c in n.get('children', []):
            par[c] = i
    return par


def global_matrix(gltf, index, par, local=None):
    m = (local or {}).get(index) or node_matrix(gltf['nodes'][index])
    while index in par:
        index = par[index]
        m = mat_mul((local or {}).get(index) or node_matrix(gltf['nodes'][index]), m)
    return m


# ---------- the bake ----------

def bake(gltf, binary):
    """Bakes in place (the binary grows; old accessors stay, unused). Returns a list of lines saying what was done."""
    said = []
    nodes = gltf.get('nodes', [])
    par = parents_of(gltf)
    skins = gltf.get('skins', [])
    if not skins:
        return ['no skin: nothing to bake']
    for i, n in enumerate(nodes):
        if 'matrix' in n:
            raise BakeError('node %d (%s) has a matrix, not TRS' % (i, n.get('name')))
    skinned = [i for i, n in enumerate(nodes) if 'skin' in n]
    for i, n in enumerate(nodes):
        if 'mesh' in n and 'skin' not in n and any(nodes[k]['mesh'] == n['mesh'] for k in skinned):
            raise BakeError('mesh %d is drawn both skinned and not' % n['mesh'])
    # one armature: the parent of every skin's top joints
    tops, arm = set(), set()
    for s in skins:
        joints = set(s['joints'])
        for j in joints:
            if par.get(j) not in joints:
                tops.add(j)
                arm.add(par.get(j))
    if len(arm) != 1:
        raise BakeError('the skins hang from %d parents, not one armature' % len(arm))
    P = arm.pop()
    if P is None:
        A = mat_trs()
    else:
        if P in par and not is_identity(global_matrix(gltf, par[P], par)):
            raise BakeError('the armature (%s) hangs under a moved node' % nodes[P].get('name'))
        A = node_matrix(nodes[P])
    cols = [math.sqrt(sum(A[r][c] ** 2 for r in range(3))) for c in range(3)]
    s = cols[0]
    if s <= 0 or max(abs(c - s) for c in cols) > 1e-5 * s:
        raise BakeError('the armature scale is not uniform (%s)' % cols)
    R = [[A[r][c] / s for c in range(3)] for r in range(3)]
    det = (R[0][0] * (R[1][1] * R[2][2] - R[1][2] * R[2][1]) - R[0][1] * (R[1][0] * R[2][2] - R[1][2] * R[2][0])
           + R[0][2] * (R[1][0] * R[2][1] - R[1][1] * R[2][0]))
    if det < .999:
        raise BakeError('the armature mirrors (det %.4f)' % det)
    qA, T = mat_quat(R), (A[0][3], A[1][3], A[2][3])
    said.append('armature %s: scale %g, rotation %s, move %s' % (nodes[P].get('name') if P is not None else '(scene)', s,
                                                                   tuple(round(x, 6) for x in qA), tuple(round(x, 6) for x in T)))
    if P is not None:
        under, todo = set(), list(nodes[P].get('children', []))
    else:
        under, todo = set(), sorted(tops)
    while todo:
        k = todo.pop()
        if k not in under:
            under.add(k)
            todo.extend(nodes[k].get('children', []))
    top = set(nodes[P].get('children', [])) if P is not None else set(tops)
    if set(skinned) & under:
        raise BakeError('a skinned mesh hangs under the armature')

    def tmove(v, is_top, tangent=False):
        v = tuple(x * s for x in v)
        if not is_top:
            return v
        v = qrot(qA, v)
        return v if tangent else tuple(a + b for a, b in zip(v, T))

    # the rest pose
    for k in under:
        n = nodes[k]
        if k in top:
            n['translation'] = list(tmove(n.get('translation', (0, 0, 0)), True))
            n['rotation'] = list(qnorm(qmul(qA, n.get('rotation', (0, 0, 0, 1)))))
        elif 'translation' in n:
            n['translation'] = list(tmove(n['translation'], False))
    # the animations
    done = {}
    moved = 0
    for an in gltf.get('animations', []):
        for ch in an.get('channels', []):
            k, path = ch['target'].get('node'), ch['target']['path']
            if k is None:
                continue
            # (any channel on the armature or a skinned mesh node, scale too: its transform is what is baked away)
            if (k == P and P is not None) or (k in skinned and path != 'weights'):
                raise BakeError('an animation moves %s (%s)' % (nodes[k].get('name'), path))
            if path in ('scale', 'weights') or k not in under:
                continue
            smp = an['samplers'][ch['sampler']]
            cubic = smp.get('interpolation') == 'CUBICSPLINE'
            key = (smp['output'], path, k in top, cubic)
            if key not in done:
                rows = read_accessor(gltf, binary, smp['output'])
                out = []
                for i, v in enumerate(rows):
                    tangent = cubic and i % 3 != 1
                    if path == 'translation':
                        out.append(tmove(v, k in top, tangent))
                    else:
                        out.append(qmul(qA, v) if k in top else v)
                        if k in top and not tangent:
                            out[-1] = qnorm(out[-1])
                done[key] = append_floats(gltf, binary, smp['output'], out)
                moved += 1
            if smp['output'] != done[key]:
                # (a sampler shared by channels that need different outputs gets its own copy)
                new = dict(smp, output=done[key])
                an['samplers'].append(new)
                ch['sampler'] = len(an['samplers']) - 1
    said.append('%d animation outputs moved into the joints\' frame' % moved)
    # the inverse bind matrices: S IBM A^-1
    S = mat_trs(s=(s, s, s))
    Ainv = mat_inv(A)
    for sk in skins:
        if 'inverseBindMatrices' not in sk:
            raise BakeError('a skin without inverse bind matrices')
        rows = [mat_to_cols(mat_mul(mat_mul(S, mat_from_cols(v)), Ainv)) for v in read_accessor(gltf, binary, sk['inverseBindMatrices'])]
        sk['inverseBindMatrices'] = append_floats(gltf, binary, sk['inverseBindMatrices'], rows)
    # the skinned vertices: A v, R n, R t
    meshes_done = set()
    for k in skinned:
        mi = nodes[k]['mesh']
        if mi not in meshes_done:
            meshes_done.add(mi)
            acc_done = {}
            for prim in gltf['meshes'][mi]['primitives']:
                if prim.get('targets'):
                    raise BakeError('mesh %d has morph targets' % mi)
                attrs = prim['attributes']
                for name in ('POSITION', 'NORMAL', 'TANGENT'):
                    if name not in attrs:
                        continue
                    a = attrs[name]
                    if (a, name) not in acc_done:
                        rows = read_accessor(gltf, binary, a)
                        if name == 'POSITION':
                            rows = [mat_point(A, v) for v in rows]
                        elif name == 'NORMAL':
                            rows = [qnorm(qrot(qA, v) + (0.,))[:3] for v in rows]
                        else:
                            rows = [qrot(qA, v[:3]) + (v[3],) for v in rows]
                        acc_done[(a, name)] = append_floats(gltf, binary, a, rows, minmax=name == 'POSITION')
                    attrs[name] = acc_done[(a, name)]
        n = nodes[k]
        for f in ('translation', 'rotation', 'scale'):
            n.pop(f, None)
        said.append('skinned mesh node %s: identity (its transform was %s)' % (n.get('name'), 'ignored by glTF, applied by Interchange'))
    if P is not None:
        for f in ('translation', 'rotation', 'scale'):
            nodes[P].pop(f, None)
    gltf.setdefault('asset', {})['extras'] = dict(gltf['asset'].get('extras', {}), s47_baked='PLAY-1127-D glb_skin_bake')
    return said


def bake_file(src, dst):
    gltf, binary = read_glb(src)
    said = bake(gltf, binary)
    write_glb(dst, gltf, binary)
    return said


# ---------- reading it back (for the tests) ----------

def pose_locals(gltf, binary, animation=None):
    """Each node's local matrix in the rest pose, or in an animation's first key (by its name)."""
    trs = {i: [n.get('translation', (0, 0, 0)), n.get('rotation', (0, 0, 0, 1)), n.get('scale', (1, 1, 1))] for i, n in enumerate(gltf['nodes'])}
    if animation is not None:
        an = next(a for a in gltf['animations'] if a.get('name') == animation)
        for ch in an['channels']:
            k, path = ch['target'].get('node'), ch['target']['path']
            if k is None or path == 'weights':
                continue
            smp = an['samplers'][ch['sampler']]
            rows = read_accessor(gltf, binary, smp['output'])
            v = rows[1] if smp.get('interpolation') == 'CUBICSPLINE' else rows[0]
            trs[k][{'translation': 0, 'rotation': 1, 'scale': 2}[path]] = v
    return {i: mat_trs(*t) for i, t in trs.items()}


def skinned_positions(gltf, binary, animation=None, sample=400):
    """Where glTF draws a sample of the skinned vertices (world frame, the skinned mesh node's own transform ignored, as the spec says)."""
    par = parents_of(gltf)
    local = pose_locals(gltf, binary, animation)
    out = []
    for k, n in enumerate(gltf['nodes']):
        if 'skin' not in n:
            continue
        sk = gltf['skins'][n['skin']]
        ibm = [mat_from_cols(v) for v in read_accessor(gltf, binary, sk['inverseBindMatrices'])]
        joint = [mat_mul(global_matrix(gltf, j, par, local), ibm[i]) for i, j in enumerate(sk['joints'])]
        for prim in gltf['meshes'][n['mesh']]['primitives']:
            pos = read_accessor(gltf, binary, prim['attributes']['POSITION'])
            js = read_accessor(gltf, binary, prim['attributes']['JOINTS_0'])
            ws = read_accessor(gltf, binary, prim['attributes']['WEIGHTS_0'])
            step = max(1, len(pos) // sample)
            for i in range(0, len(pos), step):
                p = [0., 0., 0.]
                for j, w in zip(js[i], ws[i]):
                    if w:
                        q = mat_point(joint[int(j)], pos[i])
                        p = [a + w * b for a, b in zip(p, q)]
                out.append(tuple(p))
    return out


def simulate_import(gltf, binary, apply_mesh_node=True):
    """The frame check S47Animals makes (RigFramesAgree), on the model Interchange builds: the skeleton at the inverse bind matrices
    (the mesh's frame), the vertices times the skinned mesh node's transform when apply_mesh_node. Returns (tall, paws share, head share)."""
    par = parents_of(gltf)
    n = next(x for x in gltf['nodes'] if 'skin' in x)
    sk = gltf['skins'][n['skin']]
    names = [gltf['nodes'][j].get('name') for j in sk['joints']]
    ibm = read_accessor(gltf, binary, sk['inverseBindMatrices'])

    def at(bone):
        for spelt in (bone, bone.replace('.', '_')):
            if spelt in names:
                m = mat_inv(mat_from_cols(ibm[names.index(spelt)]))
                return (m[0][3], m[1][3], m[2][3])
        raise BakeError('no bone %s' % bone)
    paws = [at(b) for b in ('FF.L', 'FF.R', 'FFB.L', 'FFB.R')]
    head = at('Head')
    M = global_matrix(gltf, gltf['nodes'].index(n), par) if apply_mesh_node else mat_trs()
    verts = []
    for prim in gltf['meshes'][n['mesh']]['primitives']:
        verts += [mat_point(M, v) for v in read_accessor(gltf, binary, prim['attributes']['POSITION'])]
    sub = lambda a, b: tuple(x - y for x, y in zip(a, b))
    add = lambda a, b: tuple(x + y for x, y in zip(a, b))
    dot = lambda a, b: sum(x * y for x, y in zip(a, b))
    unit = lambda a: tuple(x / (math.sqrt(dot(a, a)) or 1.) for x in a)
    cross = lambda a, b: (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
    mid = tuple(sum(p[i] for p in paws) / 4 for i in range(3))
    ahead = unit(sub(add(paws[0], paws[1]), add(paws[2], paws[3])))
    across = unit(sub(add(paws[0], paws[2]), add(paws[1], paws[3])))
    up = unit(cross(ahead, across))
    if dot(up, sub(head, mid)) < 0:
        up = tuple(-x for x in up)
    lo = [min(v[i] for v in verts) for i in range(3)]
    hi = [max(v[i] for v in verts) for i in range(3)]
    origin = [(a + b) / 2 for a, b in zip(lo, hi)]
    ext = [(b - a) / 2 for a, b in zip(lo, hi)]
    tall = 2 * sum(abs(u) * e for u, e in zip(up, ext))
    sole = dot(origin, up) - tall / 2
    return tall, (dot(mid, up) - sole) / tall, (dot(head, up) - sole) / tall


def frames_agree(paws, head):
    """S47Animals::RigFramesAgree's rule."""
    return -.05 < paws < .2 and .35 < head < 1.05


if __name__ == '__main__':
    if len(sys.argv) != 3:
        print(__doc__)
        sys.exit(2)
    for line in bake_file(sys.argv[1], sys.argv[2]):
        print('S47 glb bake:', line)
