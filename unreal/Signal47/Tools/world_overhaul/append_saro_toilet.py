"""Append six fixed restroom meshes. Run dry-run, append and verify in separate PythonScript processes."""
import argparse
import json
import os
from pathlib import Path
import re
import sys

import unreal

sys.path.insert(0, str(Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()))
                       .resolve().parent / 'Tools/world_overhaul'))
import append_saro_photolab as lab
from append_saro_photolab import records, wear, require

ORIGINAL = '8427e320e0ede3e628d10d48a1e6ea965ac6425158a9a91a7d59becd73db89f2'
REPORT = 'fd53d54294c9aaf7ae129559b031073fbce6e8d075c9e1be1b2548fd580446e3'
PREFIX = 'S47SaroPart.toilet.'
ROOT = '/Game/SaroToiletV2/'
# The December SARO snapshot has no restroom. Use the r2 import contract and the native
# S47SaroToilet::Part identity transform. Look() enables use on four fixtures at runtime.
PARTS = {
    'Shell': ('Interior finishes', 54), 'WC': ('Toilet', 4612), 'Basin': ('Washbasin', 3028),
    'Paper': ('Paper holder', 448), 'Towels': ('Towel dispenser', 280), 'Bucket': ('Mop bucket', 3392),
}


def manifest():
    rows = {}
    for name, (label, triangles) in PARTS.items():
        mesh = 'SM_SaroToiletV2_' + name
        slots = ('Floor', 'Tile', 'Paint') if name == 'Shell' else (name,)
        materials = [ROOT + f'Materials/M_SaroToiletV2_{s}.M_SaroToiletV2_{s}' for s in slots]
        rows[PREFIX + mesh] = dict(StaticMesh=ROOT + f'Meshes/{mesh}.{mesh}', materials=materials,
                                   label='Restroom - ' + label, folder='Baked/SARO/Restroom/Fixed',
                                   Location=dict(x=0., y=0., z=0.), Rotation=dict(pitch=0., yaw=0., roll=0.),
                                   triangles=triangles, CollisionEnabled='NoCollision', VisibilityResponse='Ignore')
    return rows


def meshes(rows):
    assets = {}
    for row in rows.values():
        path = row['StaticMesh']
        mesh = unreal.load_asset(path)
        require(isinstance(mesh, unreal.StaticMesh) and mesh.get_path_name() == path
                and mesh.get_num_triangles(0) == row['triangles']
                and len(mesh.get_editor_property('static_materials')) == len(row['materials'])
                and [mesh.get_material(i).get_path_name() for i in range(len(row['materials']))] == row['materials'],
                'restroom import mismatch ' + path)
        assets[path] = mesh
    return assets


def prior(snapshot, previous):
    parts = lab.sources(snapshot)
    lab.meshes(parts)
    base = {key: v for key, v in previous.items() if key not in parts}
    require(len(base) == 471 and len(parts) == 10, 'wrong pre-lab inventory')
    inspect_base = lab.prior(snapshot, base)
    return lambda old: records.inspect_parts(old, base, parts, lab.PREFIX, inspect_base)


def mount_ok(key, pose, edited, x):
    base = [0.] * 6 + [1.] * 3
    if not edited or key not in (PREFIX + 'SM_SaroToiletV2_Towels', PREFIX + 'SM_SaroToiletV2_Paper'):
        return pose == base
    lo, hi = (0., 25.) if key.endswith('_Towels') else (-10., 10.)
    return lo <= x <= hi and pose[1:] == base[1:]


def check(actor, key, rows, edited=False):
    require(key in rows and isinstance(actor, unreal.StaticMeshActor), 'unexpected restroom part ' + key)
    c = actor.static_mesh_component
    require(c == actor.root_component and actor.get_actor_enable_collision() and actor.get_editor_property('hidden')
            and c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game')
            and c.get_editor_property('mobility') == unreal.ComponentMobility.MOVABLE
            and c.get_editor_property('cast_shadow') and c.get_editor_property('receives_decals')
            and not c.get_editor_property('use_default_collision')
            and c.get_collision_enabled() == unreal.CollisionEnabled.NO_COLLISION
            and c.get_collision_response_to_channel(records.baker._use_channel()) == unreal.CollisionResponseType.ECR_IGNORE
            and c.get_collision_response_to_channel(unreal.CollisionChannel.ECC_VISIBILITY) == unreal.CollisionResponseType.ECR_IGNORE
            and c.static_mesh.get_path_name() == rows[key]['StaticMesh']
            and (not edited or (not actor.get_attach_parent_actor() and not actor.get_editor_property('is_editor_only_actor')))
            and mount_ok(key, wear.pose(actor), edited, actor.get_actor_location().x), 'restroom actor contract ' + key)


def inspect(editor, previous, rows, inspect_base):
    states = records.inspect_parts(editor, previous, rows, PREFIX, inspect_base)
    for actor in editor.get_all_level_actors():
        for tag in map(str, actor.tags):
            if tag.startswith(PREFIX):
                check(actor, tag, rows)
    return states


def main(args):
    require(args.mode in ('dry-run', 'append', 'verify')
            and re.search(r'(?i)(?:^|\s)-run=pythonscript(?:\s|$)', unreal.SystemLibrary.get_command_line()),
            'isolated PythonScript commandlet required')
    target = wear.TARGET
    verify = args.mode == 'verify'
    report = args.report
    require(report.suffix == '.json' and report.parent.is_dir() and not report.is_symlink()
            and not report.resolve().is_relative_to(wear.CONTENT)
            and (report.is_file() if verify else not os.path.lexists(report)), 'unsafe report')
    rows = manifest()
    meta = dict(previous=REPORT, snapshot=wear.INVENTORY, backup=ORIGINAL, manifest=rows)
    expected = ORIGINAL
    if verify:
        saved = json.loads(report.read_bytes())
        require(saved['mode'] == 'append' and saved['saved'] != ORIGINAL
                and all(saved[k] == v for k, v in meta.items()), 'wrong append report')
        expected = saved['saved']

    def guard():
        require(Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir())).resolve() == wear.CONTENT
                and target.resolve() == target and not args.backup.is_symlink()
                and not args.backup.resolve().is_relative_to(wear.CONTENT) and not args.backup.samefile(target)
                and target.stat().st_nlink == args.backup.stat().st_nlink == 1
                and wear.digest(args.backup) == ORIGINAL and wear.digest(target) == expected
                and wear.digest(args.previous_report) == REPORT and wear.digest(args.snapshot) == wear.INVENTORY,
                'map, backup or manifest inputs changed')

    guard()
    old = json.loads(args.previous_report.read_bytes())
    require(old['mode'] == 'append' and old['saved'] == ORIGINAL and old['snapshot'] == wear.INVENTORY
            and len(old['actors']) == 481, 'wrong lab pass')
    previous = old['actors']
    inspect_base = prior(args.snapshot, previous)
    assets = meshes(rows)
    editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    guard()
    require(not unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages()
            and levels.load_level('/Engine/Maps/Entry') and levels.load_level(wear.MAP), 'dirty map or load failed')
    if not verify:
        inspect(editor, previous, {}, inspect_base)
        for key, row in rows.items():
            records.add(editor, key, row, assets[row['StaticMesh']])
    actors = inspect(editor, previous, rows, inspect_base)
    guard()
    if verify:
        require(actors == saved['actors'], 'changed after reopening')
    else:
        with report.open('x', encoding='utf-8') as out:
            if args.mode == 'append':
                guard()
                require(levels.save_current_level(), 'restroom save failed')
                expected = wear.digest(target)
                require(expected != ORIGINAL, 'map unchanged after save')
                guard()
            json.dump(dict(meta, mode=args.mode, saved=expected, actors=actors), out, allow_nan=False)
    unreal.log(f'S47 SARO toilet {args.mode} PASS {len(actors)} actors, 481 preserved, 6 models')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mode', required=True, choices=('dry-run', 'append', 'verify'))
    for arg in ('snapshot', 'backup', 'previous-report', 'report'):
        parser.add_argument('--' + arg, required=True, type=Path)
    main(parser.parse_args())
