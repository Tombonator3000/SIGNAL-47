"""Add fixed, unpowered East Wing architecture to the verified SARO records map."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
import append_saro_records as records
from append_saro_records import require, wear

ORIGINAL = '699ef300f8b2a2519f7b842bb1a87c12f67e8f68e26421d5880522c23e757860'
REPORT = '70e7f2fff81d016104e5ccc1775c3188efa3a2a64fc204e7de40e114ce50f74b'
PREFIX = 'S47SaroPart.eastwing.'
EXPECTED = dict(zip([*range(32, 52), *range(71, 79)],
                    ['VinylFloor'] + ['SteelJoist'] * 13 + ['CeilingConduit'] * 6 + ['GarageSlab', 'PlaqueLab']
                    + ['PlaqueCalibration'] * 2 + ['PlaqueStorage'] * 2 + ['PlaqueGarage'] * 2, strict=True))


def sources(snapshot):
    raw = snapshot.read_bytes()
    require(hashlib.sha256(raw).hexdigest() == wear.INVENTORY, 'wrong SARO export')
    rows = {}
    for row in json.loads(raw)['StaticMeshes']:
        match = re.fullmatch(r'EastWingProp_(\d+)_SM_EW_(\w+)', row['ComponentName'])
        if not match or int(match[1]) not in EXPECTED:
            continue
        i, asset = int(match[1]), match[2]
        key = PREFIX + row['ComponentName']
        slots = row['MaterialOverrides']
        require(EXPECTED[i] == asset and key not in rows and row['SourceOwner'] == 'S47Web_0:S47EastWing'
                and row['StaticMesh'] == f'/Game/EastWing/Props/Extras/SM_EW_{asset}.SM_EW_{asset}'
                and row['Area'] == 'SARO' and row['Category'] == 'EastWing'
                and row['CollisionEnabled'] == 'NoCollision' and row['VisibilityResponse'] == 'Block'
                and row['CastShadow'] and row['bVisible'] and not row['bTransientMesh'] and not row['IsHISM']
                and all(x == 1 for x in row['Scale3D'].values()) and len(slots) == (3 if i >= 72 else 1)
                and all(m['SlotIndex'] == j for j, m in enumerate(slots)), key)
        group = 'Signs' if i >= 72 else 'Floors' if i in (32, 71) else 'Ceiling'
        rows[key] = dict(row, label=f'EastWing_{asset}_{i}', folder='Baked/SARO/EastWing/' + group,
                         materials=[m['MaterialPath'] for m in slots])
    require(len(rows) == 28 and len({m for r in rows.values() for m in r['materials']}) == 10, 'selection')
    return rows


def meshes(rows):
    loaded = {}
    lib = unreal.MaterialEditingLibrary
    for row in rows.values():
        path = row['StaticMesh']
        if path not in loaded:
            loaded[path] = unreal.load_asset(path)
        obj = loaded[path]
        require(isinstance(obj, unreal.StaticMesh) and obj.get_path_name() == path
                and len(obj.get_editor_property('static_materials')) == len(row['materials']), path)
        for i, material in enumerate(row['materials']):
            mat = obj.get_material(i)
            require(mat and mat.get_path_name() == material, 'material mismatch ' + path)
            if 'EmissiveFactor' in map(str, lib.get_vector_parameter_names(mat)):
                if isinstance(mat, unreal.MaterialInstanceConstant):
                    glow = lib.get_material_instance_vector_parameter_value(mat, 'EmissiveFactor')
                else:
                    require(isinstance(mat, unreal.Material), 'inspect glow on ' + material)
                    glow = lib.get_material_default_vector_parameter_value(mat, 'EmissiveFactor')
                require(glow.r + glow.g + glow.b < .001, 'powered lamp ' + material)
    require(len(loaded) == 8, 'mesh count')
    return loaded


def prior(snapshot, previous):
    decals = wear.sources(snapshot)
    storage = records.sources(snapshot)
    original = {k: v for k, v in previous.items() if not k.startswith(records.PREFIX)}
    require(len(original) == 316, 'unexpected records parent')
    return lambda editor: records.inspect(editor, decals, original, storage)


def main(args):
    records.run_pass(args, ORIGINAL, REPORT, 412, 'eastwing', sources, meshes, prior, PREFIX)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mode', required=True, choices=('dry-run', 'append', 'verify'))
    for arg in ('snapshot', 'backup', 'previous-report', 'report'):
        parser.add_argument('--' + arg, required=True, type=Path)
    main(parser.parse_args())
