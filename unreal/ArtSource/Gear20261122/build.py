"""GEAR-MODELS-20261115: builds, bakes and exports the four gear props (Blender 5.2, background only).

    python3 ~/.claude/skills/signal47-nattskift/scripts/q.py /home/tom/.local/bin/blender -b -P build.py -- all
    /home/tom/.local/bin/blender -b -P build.py -- cup --no-bake      (geometry, UVs, export: no Cycles, outside the queue)

Arguments: lantern cup cigarette flood (or all); --no-bake; --size N (every set at N, for a quick try; default each set's own
size, 2048 unless the prop gives one); --cpu (bake on the CPU).
Baking uses Cycles, so a baking run goes through the engine queue (q.py).
Output, outside Git, in ~/Assets/gear-20261122/<Prop>/: SM_*.fbx (with UCX_ hulls), <Prop>.blend (the bake materials kept
with a fake user), Textures/T_<Set>_{BaseColor,Normal,ORM[,Emissive]}.png and build.json.
A prop is one texture set (T_<Prop>_*) unless its spec gives 'sets': the cigarette set has one per mesh (T_Cigarette_* 512,
T_Cigarette_Pack_* 1024, T_Cigarette_Lighter_* 512; QA 22 Nov: 2048 was far too much for an 8 mm cigarette). Each set has
its own 0..1 atlas and bake; an export names its set ('set', default the prop's).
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


def set_files(tex_dir, name):
    have = {n: os.path.join(tex_dir, 'T_%s_%s.png' % (name, n)) for n in ('BaseColor', 'Normal', 'ORM', 'Emissive')}
    return {n: p for n, p in have.items() if os.path.isfile(p)} or None


def run(key, bake=True, size=None, gpu=True):
    t0 = time.time()
    mod = importlib.import_module(key)
    L.reset()
    out_dir = os.path.join(L.ASSETS, mod.NAME)
    tex_dir = os.path.join(out_dir, 'Textures')
    os.makedirs(out_dir, exist_ok=True)
    mats = {k: L.BakeMat('bake_%s_%s' % (mod.NAME, k), fn) for k, fn in mod.materials(L).items()}
    sp = mod.spec(L, mats)
    sets = sp.get('sets') or [{'name': mod.NAME, 'objects': sp['objects'], 'emissive': sp['emissive']}]
    rep = {'prop': mod.NAME, 'blender': bpy.app.version_string, 'pivot': sp['pivot'], 'targets': sp['target_size_m'],
           'sets': [], 'exports': []}
    files_of = {}
    for st in sets:
        n = size or st.get('size', 2048)
        # the islands' gap: 8 texels at this size (0.004 of 2048), so a small map keeps its mips apart too
        used = L.uv_layout(st['objects'], margin=max(0.004, 8.0 / n))
        log(st['name'], 'uv atlas used %.3f at %d' % (used, n))
        row = {'set': st['name'], 'texture_size': n, 'uv_used': round(used, 4), 'objects': [o.name for o in st['objects']]}
        if bake:
            passes, dev = L.bake(st['objects'], list(mats.values()), n, sp['ao_dist'], log=log, gpu=gpu)
            files, stats = L.compose(passes, tex_dir, st['name'], ao_in_color=sp['ao_in_color'], emissive=st['emissive'])
            row['bake'] = {'device': dev, 'ao_distance_m': sp['ao_dist'], 'ao_in_basecolor': sp['ao_in_color'], 'stats': stats}
        else:
            files = set_files(tex_dir, st['name'])
        row['textures'] = {k: os.path.relpath(v, L.ASSETS) for k, v in (files or {}).items()}
        files_of[st['name']] = files
        rep['sets'].append(row)
    # (one set: the old top-level keys as well, for readers of the first rounds' build.json)
    if len(sets) == 1:
        rep.update({'uv_used': rep['sets'][0]['uv_used'], 'texture_size': rep['sets'][0]['texture_size'],
                    'textures': rep['sets'][0]['textures']})
        if 'bake' in rep['sets'][0]:
            rep['bake'] = rep['sets'][0]['bake']
    for m in mats.values():
        m.mat.use_fake_user = True
    # the export slots' materials, wired to their set's maps. The FBX carries a material's name as the slot name (Body, Ember,
    # ...), and two sets each have a Body: in the .blend they are <Set>__<Slot>, named as the slot only for their mesh's export.
    multi = len(sets) > 1
    slot_mats = {}
    for e in sp['exports']:
        sname = e.get('set', mod.NAME)
        files = files_of[sname]
        for s in e['slot_order']:
            if (sname, s) not in slot_mats:
                mname = '%s__%s' % (sname, s) if multi else s
                slot_mats[(sname, s)] = L.slot_material(mname, files, s)[0] if files and 'BaseColor' in files else bpy.data.materials.new(mname)
    for e in sp['exports']:
        sname = e.get('set', mod.NAME)
        slot_of = {mats[k].mat.name: v for k, v in e['slots'].items()}
        ob = L.join_for_export(e['parts'], e['mesh'], slot_of, e['slot_order'], {s: slot_mats[(sname, s)] for s in e['slot_order']})
        ucx = [L.hull('UCX_%s_%02d' % (e['mesh'], k + 1), pts) for k, pts in enumerate(e['ucx'])]
        m = L.measure(ob)
        assert m['tris'] <= e['budget'], (e['mesh'], m['tris'], e['budget'])
        path = os.path.join(out_dir, e['mesh'] + '.fbx')
        with L.slot_names(ob):
            L.export_fbx(path, [ob] + ucx)
        row = {'mesh': e['mesh'], 'set': sname, 'fbx': os.path.relpath(path, L.ASSETS), 'tris': m['tris'], 'budget': e['budget'],
               'size_m': m['size_m'], 'min_m': m['min'], 'max_m': m['max'], 'slots': e['slot_order'],
               'ucx': [{'name': u.name, 'tris': L.measure(u)['tris']} for u in ucx], 'uv_sets': [u.name for u in ob.data.uv_layers]}
        rep['exports'].append(row)
        log(e['mesh'], 'tris', m['tris'], 'size m', m['size_m'], 'slots', e['slot_order'], 'ucx', len(ucx), 'set', sname)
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
    size = int(args[args.index('--size') + 1]) if '--size' in args else None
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
