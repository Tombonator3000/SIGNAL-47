"""One additive pass for 26 unpowered, non-interactive East Wing props after the fixed shell."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
import append_saro_shell as shell
from append_saro_shell import require, wear, wing
import append_saro_records as records

ORIGINAL = 'e52fb64cd41921662f556835368ffc29544cfb4caad67feb1b11535db99aab5b'
REPORT = '914c8bc276ac8d172134221df3293fa432ab4a3b680806c33fccacb15de84f3c'
EXPECTED = {
    2: 'Microscope', 3: 'Centrifuge', 4: 'LabScale', 5: 'SampleJar', 6: 'ErlenmeyerFlask',
    7: 'LabStool', 8: 'LabStool', 10: 'Multimeter', 11: 'SolderingIron', 13: 'Pegboard', 14: 'WallTools',
    17: 'CrateFuses', 18: 'CrateRelays', 23: 'FireExtinguisher', 24: 'DrainGrate', 56: 'ReagentShelf',
    57: 'LabStool', 58: 'LabStool', 59: 'PosterGlasses', 60: 'WallClock', 61: 'NoticeBoard', 62: 'PosterRF',
    66: 'FirstAidBox', 70: 'FloorJack', 79: 'SwampCooler', 80: 'HoseReel'
}


def group(i):
    if i in (2, 3, 4, 5, 6, 10, 11):
        return 'Lab'
    return 'Workshop' if 13 <= i <= 24 else 'Extras'


# inspect_parts accepts a tuple of prefixes. Use full keys so the 28 earlier props and five native parts
# stay with the previous verifier. It also requires exact equality with the selected rows.
KEYS = {wing.PREFIX + f'EastWingProp_{i:02d}_SM_EW_{asset}': i for i, asset in EXPECTED.items()}


def sources(snapshot):
    raw = snapshot.read_bytes()
    require(hashlib.sha256(raw).hexdigest() == wear.INVENTORY, 'unexpected snapshot')
    rows = {}
    for row in json.loads(raw)['StaticMeshes']:
        key = wing.PREFIX + row['ComponentName']
        if key not in KEYS:
            continue
        i = KEYS[key]
        name = 'SM_EW_' + EXPECTED[i]
        slots = row['MaterialOverrides']
        require(key not in rows and row['SourceOwner'] == 'S47Web_0:S47EastWing'
                and row['Area'] == 'SARO' and row['Category'] == 'EastWing'
                and row['StaticMesh'] == f'/Game/EastWing/Props/{group(i)}/{name}.{name}'
                and row['CollisionEnabled'] == 'NoCollision' and row['VisibilityResponse'] == 'Block'
                and row['CastShadow'] and row['bVisible'] and not row['bTransientMesh'] and not row['IsHISM']
                and set(row['Scale3D'].values()) == {1} and slots
                and all(m['SlotIndex'] == j for j, m in enumerate(slots)), key)
        room = ('Lab' if i <= 6 or 56 <= i <= 61 else 'Calibration' if i <= 14 or i == 62
                else 'Storage' if i in (17, 18) else 'Exterior' if i >= 79 else 'Garage')
        rows[key] = dict(row, label=f'EastWing_{EXPECTED[i]}_{i}', folder='Baked/SARO/EastWing/Props/' + room,
                         materials=[m['MaterialPath'] for m in slots])
    mats = [m for row in rows.values() for m in row['materials']]
    require(rows.keys() == KEYS.keys() and len(rows) == 26 and len(mats) == 113 and len(set(mats)) == 43,
            'selection or materials')
    return rows


def meshes(rows):
    assets = {}  # No slot overrides. Check all slots, including props with several materials.
    lib = unreal.MaterialEditingLibrary
    for row in rows.values():
        path = row['StaticMesh']
        if path not in assets:
            assets[path] = unreal.load_asset(path)
        mesh = assets[path]
        require(isinstance(mesh, unreal.StaticMesh) and mesh.get_path_name() == path
                and mesh.get_num_triangles(0) > 0 and len(mesh.get_editor_property('static_materials')) == len(row['materials']), path)
        for i, expected in enumerate(row['materials']):
            mat = mesh.get_material(i)
            require(mat and mat.get_path_name() == expected, 'changed material ' + expected)
            if 'emissivefactor' in {str(p).casefold() for p in lib.get_vector_parameter_names(mat)}:
                if isinstance(mat, unreal.MaterialInstanceConstant):
                    glow = lib.get_material_instance_vector_parameter_value(mat, 'EmissiveFactor')
                else:
                    require(isinstance(mat, unreal.Material), expected)
                    glow = lib.get_material_default_vector_parameter_value(mat, 'EmissiveFactor')
                require(glow.r + glow.g + glow.b < .001, 'powered material ' + expected)
    require(len(assets) == 23, 'mesh count')
    return assets


def prior(snapshot, previous):
    base = {k: v for k, v in previous.items() if not k.startswith(shell.PREFIX)}
    require(len(base) == 440, 'unexpected pre-shell actors')
    rows = shell.sources(snapshot)
    shell.palette(rows, shell.meshes(rows), False)
    inspect_base = shell.prior(snapshot, base)
    return lambda old: shell.inspect(old, base, rows, inspect_base)


def main(args):
    require(all(re.fullmatch('[0-9a-f]{64}', v) for v in (ORIGINAL, REPORT)), 'pin verified shell hashes first')
    require(wear.TARGET.resolve() == wear.TARGET and wear.TARGET.stat().st_nlink == args.backup.stat().st_nlink == 1
            and not args.report.resolve().is_relative_to(wear.CONTENT), 'unsafe map, backup or report')
    raw = args.previous_report.read_bytes()
    require(hashlib.sha256(raw).hexdigest() == REPORT, 'wrong shell report')
    old = json.loads(raw)
    require(old['previous'] == shell.REPORT and old['backup'] == shell.ORIGINAL
            and old['materials'] == shell.check_files(True), 'changed shell materials or parent')
    records.run_pass(args, ORIGINAL, REPORT, 445, 'props', sources, meshes, prior, tuple(KEYS))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mode', required=True, choices=('dry-run', 'append', 'verify'))
    for arg in ('snapshot', 'backup', 'previous-report', 'report'):
        parser.add_argument('--' + arg, required=True, type=Path)
    main(parser.parse_args())
