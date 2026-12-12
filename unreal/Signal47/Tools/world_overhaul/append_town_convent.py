"""One additive Caliche_Town pass. Use independent PythonScript commandlets.
--previous-report is quick_1212/fence-append.json beside the original Town audits.
Preview creates actors only in memory. Verify reads the append report after reopening.
"""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import re
import sys

import unreal

PROJECT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir())).resolve().parent
sys.path.insert(0, str(PROJECT / 'Tools/world_overhaul'))
import append_town_sites as town
from append_town_sites import require, digest, baker

TARGET = PROJECT / 'Content/Signal47/Maps/Caliche_Town.umap'
CONFIG = PROJECT / 'Config/Props/church_convent.json'
ORIGINAL = 'ae1a4c51bfb2140aa20cd90b1e25e721634f343ca3e555f83e31162af9e0e401'
REPORT = 'e94a26ab304a5ddf82feb6857f4f3fc7ea4b21a7311d7a204e5c398bd8770981'
PLAN = 'ce9e1531edcc273a436ae86898263059c36b463cbded87a7f79cc98e3e35d8b6'
PREFIX = 'S47TownPart.convent.'


def pinned(path, expected):
    raw = path.read_bytes()
    require(hashlib.sha256(raw).hexdigest() == expected, f'Changed input {path}')
    return json.loads(raw)


def sources(args):
    plan = pinned(CONFIG, PLAN)
    inventory = pinned(args.snapshot, town.INVENTORY)['StaticMeshes']
    entries = [e for e in inventory if e['ComponentName'].startswith('S47Convent_')]
    by_name = {e['ComponentName']: e for e in entries}
    pieces = plan['pieces']
    require(len(pieces) == len(entries) == len(by_name) == 125, 'Changed convent inventory')
    models = {}
    for part in pieces:
        row = by_name['S47Convent_' + part['id'] + '_0']
        if part.get('land'):
            continue  # LandY is recalculated while playing.
        key = PREFIX + part['id']
        mesh = part['mesh']
        x, up, z = part['at']
        xyz = [802100 + x * 100, 209550 + z * 100, 631.5627861022949 + up * 100]
        rot = row['Rotation']
        slots = row['MaterialOverrides']
        require(row['StaticMesh'] == f"{plan['meshes']}/{mesh}.{mesh}"
                and row['SourceOwner'] == 'S47Web_0:S47CalicheHomes' and row['Area'] == 'Town'
                and row['bVisible'] and row['ReceivesDecals'] and row['CastShadow'] == part.get('shadow', True)
                and not row['IsHISM'] and not row['bTransientMesh']
                and row['CollisionEnabled'] == 'QueryOnly' and row['VisibilityResponse'] == 'Block'
                and row['CollisionProfile'] == 'Custom' and key not in baker.TOWN_USE_MODELS
                and math.dist(xyz, [row['Location'][c] for c in 'xyz']) < .001
                and not rot['pitch'] and not rot['roll'] and abs(math.remainder(rot['yaw'] - part['yaw'], 360)) < .001
                and [row['Scale3D'][c] for c in 'xyz'] == part['scale']
                and slots and [s['SlotIndex'] for s in slots] == list(range(len(slots))), key)
        models[key] = dict(row, DynamicRoleTag=key, ComponentName='San Isidro - ' + part['id'])
    require(len({key.casefold() for key in models}) == 105, 'Expected 105 unique fixed meshes')
    return models


def prior(args):
    old = pinned(args.previous_report, REPORT)
    d = args.previous_report.parent
    street = d / 'fix2/store-basket.log'
    parts, anchors, fence = town.sources(argparse.Namespace(
        inventory=args.snapshot, baseline=d.parent / 'town_shells_1212/snapshot/Caliche_Town.json',
        diner_log=d / 'grange.log', homes_assembly=PROJECT / 'Content/CalicheHomes/assembly.json',
        store_config=PROJECT / 'Config/Props/town.json', access_assembly=PROJECT / 'Content/CalicheAccess/assembly.json',
        frontkit_log=street, decal_log=street, light_log=d / 'routes-prelights/remodel.log',
        cemetery_log=d / 'sites-next/baseline/cemetery.log', previous_report=args.previous_report))
    require(old['mode'] == 'append' and len(old['actors']) == 923 and len(parts) == 705
            and len(anchors) == 12 and len(fence) == 205
            and old['cemetery_audit'] == next(iter(fence.values()))['audit'], 'Wrong prior pass')
    return old['actors'], {**parts, **fence}, anchors, fence


def assets(rows):
    result = {}
    for row in rows.values():
        path = row['StaticMesh']
        mesh = unreal.load_asset(path)
        slots = row['MaterialOverrides']
        require(isinstance(mesh, unreal.StaticMesh) and mesh.get_path_name() == path
                and len(mesh.get_editor_property('static_materials')) == len(slots)
                and all(mesh.get_material(i) and mesh.get_material(i).get_path_name() == s['MaterialPath']
                        for i, s in enumerate(slots)), f'Mesh or native material mismatch {path}')
        result[path] = mesh
    return result


def add(editor, key, row, mesh):
    actor = editor.spawn_actor_from_class(unreal.S47ConventPart, baker._ue_vec(row['Location']),
                                          baker._ue_rot(row['Rotation']))
    actor.set_actor_scale3d(baker._ue_vec(row['Scale3D']))
    baker._add_actor_tags(actor, [key])
    actor.set_editor_property('cast_shadow', row['CastShadow'])
    actor.refresh_part()
    require(actor.static_mesh_component and actor.static_mesh_component.static_mesh == mesh, key)
    actor.set_actor_label(row['ComponentName'])
    actor.set_folder_path('Baked/Town/convent')


def inspect(editor, previous, rows):
    old, parts, anchors, fence = previous
    states = town.inspect_level(editor, {**parts, **rows}, anchors, {**fence, **rows})
    require(len(states) == len(old) + len(rows) and all(states[k] == v for k, v in old.items()),
            'Existing Town actors changed')
    for actor in editor.get_all_level_actors():
        for key in map(str, actor.tags):
            if key not in rows:
                continue
            c = actor.static_mesh_component
            require(states[key]['tags'] == [key] and states[key]['label'] == rows[key]['ComponentName']
                    and not actor.get_editor_property('hidden') and isinstance(actor, unreal.S47ConventPart)
                    and c.get_attach_parent() == actor.root_component
                    and c.get_owner() == actor and len(actor.get_components_by_class(unreal.StaticMeshComponent)) == 1
                    and c.get_editor_property('mobility') == unreal.ComponentMobility.MOVABLE
                    and not c.get_editor_property('override_materials')
                    and len(states[key]['materials']) == len(rows[key]['MaterialOverrides']), key)
    return states


def main(args):
    require(args.mode in ('preview', 'dry-run', 'append', 'verify')
            and re.search(r'(?i)(?:^|\s)-run=pythonscript(?:\s|$)', unreal.SystemLibrary.get_command_line()),
            'Isolated PythonScript commandlet required')
    verify = args.mode == 'verify'
    report = args.report
    require(report.suffix == '.json' and report.parent.is_dir() and not report.is_symlink()
            and not report.resolve().is_relative_to(PROJECT / 'Content')
            and (report.is_file() if verify else not os.path.lexists(report)), 'Unsafe or incorrect report path')

    def guard(expected):
        require(TARGET.resolve() == TARGET and args.backup.resolve() == args.backup.absolute()
                and not args.backup.resolve().is_relative_to(PROJECT / 'Content')
                and TARGET.stat().st_nlink == args.backup.stat().st_nlink == 1 and not TARGET.samefile(args.backup)
                and digest(args.backup) == ORIGINAL and digest(TARGET) == expected
                and digest(CONFIG) == PLAN and digest(args.snapshot) == town.INVENTORY
                and digest(args.previous_report) == REPORT, 'Map, backup or sources changed')

    meta = dict(backup=ORIGINAL, previous=REPORT, snapshot=town.INVENTORY, plan=PLAN)
    expected = ORIGINAL
    if verify:
        saved = json.loads(report.read_bytes())
        require(saved['mode'] == 'append' and all(saved[k] == v for k, v in meta.items())
                and saved['saved'] != ORIGINAL, 'Wrong append report')
        expected = saved['saved']
    guard(expected)
    previous = prior(args)
    rows = sources(args)
    meshes = assets(rows)
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    files = unreal.EditorLoadingAndSavingUtils
    guard(expected)
    require(not files.get_dirty_map_packages() and not files.get_dirty_content_packages()
            and levels.load_level('/Engine/Maps/Entry') and levels.load_level(town.MAP), 'Dirty editor or load failed')
    def loaded():
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        require(world.get_outer().get_name() == town.MAP
                and TARGET == PROJECT / 'Content' / (town.MAP.removeprefix('/Game/') + '.umap'),
                'Unexpected map selected')
    loaded()
    if not verify:
        inspect(editor, previous, {})
        for key, row in rows.items():
            add(editor, key, row, meshes[row['StaticMesh']])
    states = inspect(editor, previous, rows)
    guard(expected)
    if verify:
        require(states == saved['actors'], 'Actor state changed on reopening')
    else:
        with report.open('x', encoding='utf-8') as out:
            if args.mode == 'append':
                loaded()
                guard(ORIGINAL)
                require(levels.save_current_level(), 'Cannot save Town')
                expected = digest(TARGET)
                require(expected != ORIGINAL, 'Map not saved')
                guard(expected)
                require(b'/Game/Licensed/CosmosConvent' not in TARGET.read_bytes(), 'Unexpected reference to private pack')
            json.dump(dict(meta, mode=args.mode, saved=expected, actors=states), out, allow_nan=False)
    unreal.log(f'S47 Town convent {args.mode} PASS {len(states)} actors, 923 preserved, 105 fixed meshes')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mode', required=True, choices=('preview', 'dry-run', 'append', 'verify'))
    for arg in ('snapshot', 'backup', 'previous-report', 'report'):
        parser.add_argument('--' + arg, required=True, type=Path)
    main(parser.parse_args())
