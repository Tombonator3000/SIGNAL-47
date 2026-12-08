#!/usr/bin/env python3
"""Gather the model agents' sources (wave 1: six, wave 2: goods, doors, canopy, pump_island) into this tree and write MANIFEST.json (MODEL-LIFT-20261207).

  python3 make_manifest.py [--copy] [--from WT_LIFT] [--out OUT_ROOT]

WT_LIFT (default ~/scratch-bm/wt-lift) is the agents' work tree: their text sources under
unreal/Signal47/Tools/calicheservice/lift/<name>/ and Config/Props/caliche_lift/<name>.json.
With --copy the text files (py, json, md, txt, sh) are copied to the same paths here; PNG, FBX, .blend and
.npy are never copied (the repository is public for now: binary sources stay outside Git until they are
imported as uassets). OUT_ROOT (default ~/scratch-bm/night-20261207/lift) holds each object's out/ folder
with the FBX and texture files; their paths, sizes, times and sha256 go into the manifest, so an import can
be checked against what was integrated. Plain Python, no Blender, no engine.
"""
import argparse
import hashlib
import json
import shutil
import time
from pathlib import Path

NAMES = ('checkout_kit', 'counter', 'gondola', 'cooler_wall', 'tube_fixture', 'yard_bin', 'goods', 'doors', 'canopy', 'pump_island')
TEXT = {'.py', '.json', '.md', '.txt', '.sh'}
BINARY = {'.fbx', '.png', '.jpg', '.blend', '.npy'}
HERE = Path(__file__).resolve().parent
GAME = HERE.parents[2]  # unreal/Signal47


def digest(path):
    h = hashlib.sha256()
    with path.open('rb') as f:
        for block in iter(lambda: f.read(1 << 20), b''):
            h.update(block)
    return h.hexdigest()


def entry(path, base):
    st = path.stat()
    return {'path': str(path.relative_to(base)) if base else str(path), 'bytes': st.st_size,
            'mtime': time.strftime('%Y-%m-%dT%H:%M:%S', time.localtime(st.st_mtime)), 'sha256': digest(path)}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--copy', action='store_true')
    ap.add_argument('--from', dest='src', default=str(Path.home() / 'scratch-bm/wt-lift'))
    ap.add_argument('--out', default=str(Path.home() / 'scratch-bm/night-20261207/lift'))
    a = ap.parse_args()
    src_game = Path(a.src).expanduser() / 'unreal/Signal47'
    out_root = Path(a.out).expanduser()
    manifest = {'written': time.strftime('%Y-%m-%dT%H:%M:%S'), 'from': str(src_game), 'out_root': str(out_root),
                'rule': 'text sources in Git; FBX, PNG, .blend and .npy stay outside Git until imported as uassets', 'objects': {}}
    for name in NAMES:
        tools = src_game / 'Tools/calicheservice/lift' / name
        config = src_game / 'Config/Props/caliche_lift' / (name + '.json')
        obj = {'tools': [], 'config': None, 'kept_outside_git': [], 'out': []}
        for f in sorted(p for p in tools.rglob('*') if p.is_file() and '__pycache__' not in p.parts):
            if f.suffix.lower() in TEXT:
                obj['tools'].append(entry(f, src_game))
                if a.copy:
                    dest = GAME / f.relative_to(src_game)
                    dest.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copy2(f, dest)
            elif f.suffix.lower() in BINARY:
                obj['kept_outside_git'].append(entry(f, None))
        if config.is_file():
            obj['config'] = entry(config, src_game)
            if a.copy:
                dest = GAME / config.relative_to(src_game)
                dest.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(config, dest)
        out = out_root / name / 'out'
        for f in sorted(p for p in out.rglob('*') if p.is_file()):
            if f.suffix.lower() in {'.fbx', '.png', '.blend'}:
                obj['out'].append(entry(f, None))
        manifest['objects'][name] = obj
    target = HERE / 'MANIFEST.json'
    target.write_text(json.dumps(manifest, indent=1, ensure_ascii=False) + '\n')
    n = sum(len(o['out']) for o in manifest['objects'].values())
    print(f'MANIFEST.json: {len(NAMES)} objects, {n} out files hashed' + (' (sources copied)' if a.copy else ''))


if __name__ == '__main__':
    main()
