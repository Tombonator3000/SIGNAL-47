"""Append only the ten fixed, unpowered PhotoLab detail meshes. Standalone PythonScript passes."""
import argparse
import json
from pathlib import Path
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
import append_saro_props as props
from append_saro_props import records, wear, require

ORIGINAL = 'fb29cea01f13514d47e16a3750aa72dfaeb554ff7ddff4468417b011200afa65'
REPORT = '20aa3c13d6da6073f05ca6e55d15e449c12215c0326a6f9eaaa76fdcc5ea1cb0'
PREFIX = 'S47SaroPart.photolab.'
ROOT = '/Game/Signal47/Art/PhotoLab/'
# Fixed model coordinates and source LOD0/slot counts in S47PhotoLabDetail.cpp.
PARTS = {
    'WetCabinetDetail': ('Wet bench cabinets', 11112, 5),
    'RinseSink': ('Rinse sink', 4400, 5),
    'EnlargerDetail': ('Enlarger fittings', 5192, 5),
    'ProcessDetails': ('Processing tools', 3224, 6),
    'StorageDetail': ('Stock shelves', 6276, 7),
    'ArchiveDetail': ('Archive bench', 3640, 5),
    'RecordsDetail': ('Records storage', 2708, 6),
    'SafelightHousing': ('Safelight housings', 2200, 5),
    'Ventilation': ('Exhaust fan', 2236, 4),
    'UtilityDetail': ('Utility fittings', 3660, 5),
}


def sources(snapshot):
    require(wear.digest(snapshot) == wear.INVENTORY, 'unreviewed snapshot')
    rows = {}
    for row in json.loads(snapshot.read_bytes())['StaticMeshes']:
        component = row['ComponentName']
        if not component.startswith('S47PhotoLabDetail_'):
            continue
        mesh = component.removeprefix('S47PhotoLabDetail_')
        key = PREFIX + mesh
        suffix = mesh.removeprefix('SM_PhotoLab_')
        label, triangles, count = PARTS[suffix]
        slots = row['MaterialOverrides']
        require(key not in rows and mesh == 'SM_PhotoLab_' + suffix
                and row['StaticMesh'] == ROOT + mesh + '.' + mesh
                and row['SourceOwner'] == 'S47Web_0:SARO' and row['Area'] == 'SARO'
                and row['bVisible'] and row['CastShadow'] and not row['bTransientMesh'] and not row['IsHISM']
                and row['CollisionEnabled'] == 'NoCollision' and row['VisibilityResponse'] == 'Ignore'
                and row['CollisionProfile'] == 'Custom' and not any(row['Location'].values())
                and not any(row['Rotation'].values()) and set(row['Scale3D'].values()) == {1}
                and [s['SlotIndex'] for s in slots] == list(range(count))
                and all(s['MaterialPath'].startswith(ROOT + 'Materials/M_PhotoLab_') for s in slots), key)
        rows[key] = dict(row, label='Photo lab - ' + label, folder='Baked/SARO/PhotoLab/Fixed',
                         materials=[s['MaterialPath'] for s in slots], triangles=triangles)
    require(len(rows) == len(PARTS) == 10, 'incomplete photolab')
    return rows


def meshes(rows):
    assets = {}
    for row in rows.values():
        path = row['StaticMesh']
        mesh = unreal.load_asset(path)
        require(isinstance(mesh, unreal.StaticMesh) and mesh.get_path_name() == path
                and mesh.get_num_lods() == 3 and mesh.get_num_triangles(0) == row['triangles']
                and row['triangles'] > mesh.get_num_triangles(1) > mesh.get_num_triangles(2) > 0
                and len(mesh.get_editor_property('static_materials')) == len(row['materials'])
                and [mesh.get_material(i).get_path_name() for i in range(len(row['materials']))] == row['materials'], path)
        assets[path] = mesh
    return assets


def prior(snapshot, previous):
    base = {k: v for k, v in previous.items() if k not in props.KEYS}
    require(len(base) == 445, 'wrong pre-props inventory')
    rows = props.sources(snapshot)
    props.meshes(rows)
    inspect_base = props.prior(snapshot, base)
    return lambda old: records.inspect_parts(old, base, rows, tuple(props.KEYS), inspect_base)


def main(args):
    require(wear.TARGET.resolve() == wear.TARGET and wear.TARGET.stat().st_nlink == args.backup.stat().st_nlink == 1
            and not args.report.resolve().is_relative_to(wear.CONTENT), 'unsafe map, backup or report')
    records.run_pass(args, ORIGINAL, REPORT, 471, 'photolab', sources, meshes, prior, PREFIX)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mode', required=True, choices=('dry-run', 'append', 'verify'))
    for arg in ('snapshot', 'backup', 'previous-report', 'report'):
        parser.add_argument('--' + arg, required=True, type=Path)
    main(parser.parse_args())
