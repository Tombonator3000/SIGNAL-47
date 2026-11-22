"""GEAR-MODELS-20261115: builds, bakes and exports the four gear props (Blender 5.2, background only).

    python3 ~/.claude/skills/signal47-nattskift/scripts/q.py /home/tom/.local/bin/blender -b -P build.py -- all
    /home/tom/.local/bin/blender -b -P build.py -- cup --no-bake      (geometry, UVs, export: no Cycles, outside the queue)

Arguments: lantern cup cigarette flood (or all); --no-bake; --size N (default 2048); --cpu (bake on the CPU).
Baking uses Cycles, so a baking run goes through the engine queue (q.py).
Output, outside Git, in ~/Assets/gear-20261122/<Prop>/: SM_*.fbx (with UCX_ hulls), <Prop>.blend (the bake materials kept
with a fake user), Textures/T_<Prop>_{BaseColor,Normal,ORM[,Emissive]}.png and build.json.
"""
import importlib
import json
import os
import sys
import time

import bpy

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gearlib as L  # noqa: E402

PROPS = ('lantern', 'cup', 'cigarette', 'flood')


def log(*a):
    print('GEAR', *a, flush=True)


def run(key, bake=True, size=2048, gpu=True):
    t0 = time.time()
    mod = importlib.import_module(key)
    L.reset()
    out_dir = os.path.join(L.ASSETS, mod.NAME)
    tex_dir = os.path.join(out_dir, 'Textures')
    os.makedirs(out_dir, exist_ok=True)
    mats = {k: L.BakeMat('bake_%s_%s' % (mod.NAME, k), fn) for k, fn in mod.materials(L).items()}
    sp = mod.spec(L, mats)
    objs = sp['objects']
    uv_used = L.uv_layout(objs)
    log(mod.NAME, 'uv atlas used %.3f' % uv_used)
    rep = {'prop': mod.NAME, 'blender': bpy.app.version_string, 'pivot': sp['pivot'], 'targets': sp['target_size_m'],
           'uv_used': round(uv_used, 4), 'texture_size': size, 'exports': []}
    files = None
    if bake:
        passes, dev = L.bake(objs, list(mats.values()), size, sp['ao_dist'], log=log, gpu=gpu)
        files, stats = L.compose(passes, tex_dir, mod.NAME, ao_in_color=sp['ao_in_color'], emissive=sp['emissive'])
        rep['bake'] = {'device': dev, 'ao_distance_m': sp['ao_dist'], 'ao_in_basecolor': sp['ao_in_color'], 'stats': stats}
    else:
        names = ('BaseColor', 'Normal', 'ORM', 'Emissive')
        have = {n: os.path.join(tex_dir, 'T_%s_%s.png' % (mod.NAME, n)) for n in names}
        files = {n: p for n, p in have.items() if os.path.isfile(p)} or None
    rep['textures'] = {k: os.path.relpath(v, L.ASSETS) for k, v in (files or {}).items()}
    for m in mats.values():
        m.mat.use_fake_user = True
    slot_mats = {}
    for e in sp['exports']:
        for s in e['slot_order']:
            if s not in slot_mats:
                slot_mats[s] = L.slot_material(s, files, s)[0] if files and 'BaseColor' in files else bpy.data.materials.new(s)
    for e in sp['exports']:
        slot_of = {mats[k].mat.name: v for k, v in e['slots'].items()}
        ob = L.join_for_export(e['parts'], e['mesh'], slot_of, e['slot_order'], slot_mats)
        ucx = [L.hull('UCX_%s_%02d' % (e['mesh'], k + 1), pts) for k, pts in enumerate(e['ucx'])]
        m = L.measure(ob)
        assert m['tris'] <= e['budget'], (e['mesh'], m['tris'], e['budget'])
        path = os.path.join(out_dir, e['mesh'] + '.fbx')
        L.export_fbx(path, [ob] + ucx)
        row = {'mesh': e['mesh'], 'fbx': os.path.relpath(path, L.ASSETS), 'tris': m['tris'], 'budget': e['budget'],
               'size_m': m['size_m'], 'min_m': m['min'], 'max_m': m['max'], 'slots': e['slot_order'],
               'ucx': [{'name': u.name, 'tris': L.measure(u)['tris']} for u in ucx], 'uv_sets': [u.name for u in ob.data.uv_layers]}
        rep['exports'].append(row)
        log(e['mesh'], 'tris', m['tris'], 'size m', m['size_m'], 'slots', e['slot_order'], 'ucx', len(ucx))
    bpy.context.preferences.filepaths.save_version = 0   # no .blend1 copies
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out_dir, mod.NAME + '.blend'), compress=True)
    rep['seconds'] = round(time.time() - t0, 1)
    with open(os.path.join(out_dir, 'build.json'), 'w') as f:
        json.dump(rep, f, indent=1)
    return rep


def main():
    args = L.script_args()
    keys = [a for a in args if not a.startswith('--') and not a.isdigit()]
    if not keys or 'all' in keys:
        keys = list(PROPS)
    size = int(args[args.index('--size') + 1]) if '--size' in args else 2048
    bake = '--no-bake' not in args
    gpu = '--cpu' not in args
    out = [run(k, bake=bake, size=size, gpu=gpu) for k in keys]
    log('DONE', json.dumps([(r['prop'], [(e['mesh'], e['tris'], e['size_m']) for e in r['exports']]) for r in out]))


if __name__ == '__main__':
    try:
        main()
    except Exception:
        import traceback
        traceback.print_exc()
        sys.stdout.flush()
        sys.exit(1)
