#!/usr/bin/env python3
"""Tom's owned FAB building surfaces (downloaded, not imported until 26 Nov 2026): stucco, old stucco, blocks, concrete, corrugated
metal, painted planks, plaster. Prepares 2K maps for import_assets.py (same recipe as fab20261123/prepare.py; its helpers are
fab20261116/prepare.py's own). Without Unreal.

    uv run --no-project --with numpy --with pillow --with scipy python -I prepare.py

Sources: zips in S47_FAB_SRC (default ~/Desktop/SIGNAL 47/FAB), only read. Out: S47_FAB_OUT (default ~/Assets/fab-20261126), outside Git
(Fab licence): raw/<zip>/, prepared/surfaces/T_Fab1126_<Role>_{BaseColor,Normal,ORH}.png, manifest.json.
"""
import importlib.util
import json
import os
import re
import sys
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent


def _load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def tool(name):
    for root in (os.environ.get('S47_TOOLS'), HERE.parent, Path.home() / 'SIGNAL-47/unreal/Signal47/Tools'):
        if root and any((Path(root) / name).glob('*.py')):
            return Path(root) / name
    raise FileNotFoundError(name)


P = _load('fab1116_prepare', tool('fab20261116') / 'prepare.py')
F23 = _load('fab1123_prepare', tool('fab20261123') / 'prepare.py')   # zip_for-like helpers, orh(), unpack(), metres(), meta_of()
SRC = Path(os.environ.get('S47_FAB_SRC', str(Path.home() / 'Desktop/SIGNAL 47/FAB')))
OUT = Path(os.environ.get('S47_FAB_OUT', str(Path.home() / 'Assets/fab-20261126')))
F23.SRC, F23.OUT = SRC, OUT

# zip key -> role. Stucco and old stucco are the family; the rest is for the next steps of the SARO replacement (ART_BIBLE section 3).
USE = {
    'stucco': 'Stucco', 'old_stucco': 'OldStucco', 'old_plaster_wall': 'OldPlaster', 'cracked_wall_plaster': 'CrackedPlaster',
    'cinder_blocks_wall': 'CinderBlocks', 'concrete_wall': 'ConcreteWall', 'concrete_slab': 'ConcreteSlab',
    'rusty_corrugated_metal': 'CorrugatedMetal', 'painted_wooden_planks': 'PaintedPlanks',
    'flaky_painted_wooden_planks': 'FlakyPlanks',
}


def main():
    manifest = {'source': str(SRC), 'out': str(OUT), 'dest': '/Game/Licensed/Fab20261126', 'owner': 'S47Fab1126_v1', 'surfaces': {}, 'missing': []}
    prepared = OUT / 'prepared/surfaces'
    prepared.mkdir(parents=True, exist_ok=True)
    for key, role in USE.items():
        zpath = F23.zip_for(key)
        if not zpath:
            print('MANGLER', key)
            manifest['missing'].append(key)
            continue
        raw = F23.unpack(zpath)
        z = zipfile.ZipFile(zpath)
        meta = F23.meta_of(P.info(z))
        convention, measured = P.green_convention(z)
        span = F23.metres(meta.get('scanArea')) or 2.0
        bc = P.load(z, P.member(z, 'BaseColor'))
        mean = [round(float(P.linear(bc[..., i]).mean()), 4) for i in range(3)]   # linear mean colour: the family's tints divide by it
        files = {'BaseColor': P.save(prepared / ('T_Fab1126_%s_BaseColor.png' % role), bc),
                 'Normal': P.save(prepared / ('T_Fab1126_%s_Normal.png' % role), P.normal_dx(z, convention)),
                 'ORH': P.save(prepared / ('T_Fab1126_%s_ORH.png' % role), F23.orh(z))}
        manifest['surfaces'][role] = {'key': key, 'zip': zpath.name, 'raw': str(raw), 'role': role, 'green': convention,
                                      'green_measured': measured, 'span_m': span, 'height_m': F23.metres(meta.get('height')),
                                      'px': 2048, 'mean_linear': mean, 'files': files}
        print(role, key, convention, 'span', span)
    (OUT / 'manifest.json').write_text(json.dumps(manifest, indent=1, ensure_ascii=False) + '\n')
    print('missing', manifest['missing'])


if __name__ == '__main__':
    main()
