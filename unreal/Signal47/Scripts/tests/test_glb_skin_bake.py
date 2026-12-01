#!/usr/bin/env python3
"""PLAY-1127-D: glb_skin_bake (the farm dog's and the coyote's node transforms baked in before the import). No engine.

A small skinned model made here (an armature turned -90 deg about x and scaled 100, the mesh node the same, as Quaternius' files):
the bake leaves the armature and the mesh node with no transform and the joints with no scale, and glTF draws the same in the rest
pose and in an animation's first key. Then the real husky and wolf (Tools/animals/src; S47_ANIMALS_SRC for another folder; skipped
when they are only Git LFS pointers): the import model S47Animals' frame check reads gives the game's log numbers before (the dog's
paws 38 % and head 39 % up the mesh, the coyote's 54 % and 54 %) and one frame after.
"""
import math
import os
import struct
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import glb_skin_bake as G  # noqa: E402

passed = []


def model():
    """Two joints (Body, Head) under an armature, four vertices, one animation; binary chunk of floats and bytes."""
    q = (-math.sqrt(.5), 0., 0., math.sqrt(.5))
    nodes = [
        {'name': 'RootNode', 'children': [1, 4]},
        {'name': 'AnimalArmature', 'rotation': list(q), 'scale': [100., 100., 100.], 'children': [2]},
        {'name': 'Body', 'translation': [0., .001, .004], 'rotation': [math.sqrt(.5), 0., 0., math.sqrt(.5)], 'children': [3]},
        {'name': 'Head', 'translation': [0., .01, 0.], 'rotation': [.1, 0., 0., math.sqrt(1 - .01)]},
        {'name': 'Cube', 'rotation': list(q), 'scale': [100., 100., 100.], 'mesh': 0, 'skin': 0},
    ]
    blob = bytearray()
    views, accs = [], []

    def add(rows, kind, ctype=5126, extra=None):
        fmt = G.FORMATS[ctype]
        blob.extend(b'\0' * (-len(blob) % 4))
        start = len(blob)
        for r in rows:
            blob.extend(struct.pack('<%d%s' % (len(r), fmt), *r))
        views.append({'buffer': 0, 'byteOffset': start, 'byteLength': len(blob) - start})
        a = {'bufferView': len(views) - 1, 'componentType': ctype, 'count': len(rows), 'type': kind}
        a.update(extra or {})
        accs.append(a)
        return len(accs) - 1
    # the bind pose: the joints' world matrices under the armature, the inverse bind matrices relative to the armature (Blender's way)
    gltf = {'nodes': nodes}
    par = G.parents_of(gltf)
    arm_inv = G.mat_inv(G.node_matrix(nodes[1]))
    ibm = [G.mat_to_cols(G.mat_mul(G.mat_inv(G.global_matrix(gltf, j, par)), G.mat_inv(arm_inv))) for j in (2, 3)]
    pos = [(-.003, -.01, 0.), (.003, -.01, 0.), (0., .012, .02), (0., .02, .03)]
    p = add(pos, 'VEC3', extra={'min': [-.003, -.01, 0.], 'max': [.003, .02, .03]})
    n = add([(0., 0., 1.)] * 4, 'VEC3')
    j = add([(0, 0, 0, 0), (0, 0, 0, 0), (0, 1, 0, 0), (1, 0, 0, 0)], 'VEC4', 5121)
    w = add([(1., 0., 0., 0.), (1., 0., 0., 0.), (.5, .5, 0., 0.), (1., 0., 0., 0.)], 'VEC4')
    m = add(ibm, 'MAT4')
    t = add([(0.,), (1.,)], 'SCALAR', extra={'min': [0.], 'max': [1.]})
    tr = add([(0., .002, .004), (0., .003, .005)], 'VEC3')
    rot = add([(.6, 0., 0., .8), (.7071, 0., 0., .7071)], 'VEC4')
    hr = add([(.2, 0., 0., math.sqrt(1 - .04)), (0., 0., 0., 1.)], 'VEC4')
    gltf.update({
        'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': [0]}],
        'meshes': [{'name': 'Cube', 'primitives': [{'attributes': {'POSITION': p, 'NORMAL': n, 'JOINTS_0': j, 'WEIGHTS_0': w}}]}],
        'skins': [{'joints': [2, 3], 'inverseBindMatrices': m, 'skeleton': 2}],
        'animations': [{'name': 'Walk', 'samplers': [{'input': t, 'output': tr}, {'input': t, 'output': rot}, {'input': t, 'output': hr}],
                        'channels': [{'sampler': 0, 'target': {'node': 2, 'path': 'translation'}},
                                     {'sampler': 1, 'target': {'node': 2, 'path': 'rotation'}},
                                     {'sampler': 2, 'target': {'node': 3, 'path': 'rotation'}}]}],
        'accessors': accs, 'bufferViews': views, 'buffers': [{'byteLength': len(blob)}],
    })
    return gltf, blob


def same(a, b, tol):
    return len(a) == len(b) and max(math.dist(x, y) for x, y in zip(a, b)) <= tol


with tempfile.TemporaryDirectory(prefix='s47-glb-bake-') as tmp:
    src, dst = os.path.join(tmp, 'm.glb'), os.path.join(tmp, 'm.baked.glb')
    G.write_glb(src, *model())
    said = G.bake_file(src, dst)
    g0, b0 = G.read_glb(src)
    g1, b1 = G.read_glb(dst)
    for anim in (None, 'Walk'):
        assert same(G.skinned_positions(g0, b0, anim), G.skinned_positions(g1, b1, anim), 1e-6), anim
    passed.append('glTF draws the same, rest pose and first key')
    assert all(f not in g1['nodes'][k] for k in (1, 4) for f in ('translation', 'rotation', 'scale')), g1['nodes']
    passed.append('the armature and the skinned mesh node have no transform')
    par = G.parents_of(g1)
    for k in (2, 3):
        m = G.global_matrix(g1, k, par)
        assert all(abs(math.sqrt(sum(m[r][c] ** 2 for r in range(3))) - 1) < 1e-6 for c in range(3)), (k, m)
    passed.append('the joints carry no scale')
    ibm = [G.mat_inv(G.mat_from_cols(v)) for v in G.read_accessor(g1, b1, g1['skins'][0]['inverseBindMatrices'])]
    rest = [G.global_matrix(g1, k, par) for k in (2, 3)]
    assert all(abs(a[r][c] - b[r][c]) < 1e-6 for a, b in zip(ibm, rest) for r in range(4) for c in range(4))
    passed.append('the bind pose is the rest pose, in the vertices\' frame')
    assert any('identity' in s for s in said) and G.read_accessor(g1, b1, g1['meshes'][0]['primitives'][0]['attributes']['POSITION'])
    pos = g1['accessors'][g1['meshes'][0]['primitives'][0]['attributes']['POSITION']]
    rows = G.read_accessor(g1, b1, g1['meshes'][0]['primitives'][0]['attributes']['POSITION'])
    assert all(abs(pos['min'][i] - min(r[i] for r in rows)) < 1e-9 and abs(pos['max'][i] - max(r[i] for r in rows)) < 1e-9 for i in range(3))
    passed.append('POSITION min and max say the baked vertices')
    try:
        g, b = model()
        g['nodes'][1]['scale'] = [100., 50., 100.]
        G.bake(g, b)
        raise AssertionError('a scale that is not uniform was baked')
    except G.BakeError:
        passed.append('a non-uniform armature scale is refused')
    g, b = model()
    g['animations'][0]['channels'].append({'sampler': 0, 'target': {'node': 1, 'path': 'scale'}})
    try:
        G.bake(g, b)
        raise AssertionError('a scale channel on the armature was skipped')
    except G.BakeError:
        passed.append('an animated armature (a scale channel too) is refused')

    # the real files
    folder = Path(os.environ.get('S47_ANIMALS_SRC') or HERE.parents[1] / 'Tools/animals/src')
    if not folder.is_dir():
        folder = Path('/home/tom/SIGNAL-47/unreal/Signal47/Tools/animals/src')
    want = {'quaternius_husky.glb': ((.37, .40), (.37, .40)), 'quaternius_wolf.glb': ((.53, .55), (.53, .55))}
    for name, (paws_was, head_was) in want.items():
        f = folder / name
        if not f.is_file() or f.read_bytes()[:4] != b'glTF':
            print('skip %s (not here, or a Git LFS pointer)' % f)
            continue
        out = os.path.join(tmp, name)
        G.bake_file(str(f), out)
        g0, b0 = G.read_glb(str(f))
        g1, b1 = G.read_glb(out)
        _, paws, head = G.simulate_import(g0, b0)
        assert paws_was[0] < paws < paws_was[1] and head_was[0] < head < head_was[1] and not G.frames_agree(paws, head), (name, paws, head)
        _, paws1, head1 = G.simulate_import(g1, b1)
        assert G.frames_agree(paws1, head1), (name, paws1, head1)
        for anim in (None, 'Walk', 'Gallop', 'Idle'):
            a, b = G.skinned_positions(g0, b0, anim, 200), G.skinned_positions(g1, b1, anim, 200)
            size = max(max(v[i] for v in a) - min(v[i] for v in a) for i in range(3))
            assert same(a, b, size * 1e-5), (name, anim)
        passed.append('%s: the log\'s frames before (paws %.0f %%, head %.0f %%), one frame after (%.0f %%, %.0f %%), drawn the same'
                      % (name, paws * 100, head * 100, paws1 * 100, head1 * 100))

print('glb_skin_bake: %d passed' % len(passed))
for p in passed:
    print('  ok', p)
