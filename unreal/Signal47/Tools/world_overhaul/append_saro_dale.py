"""Additive placement of optional SARO parts, in two separately guarded passes.

The default pass adds 72 passive office props. --control needs the verified
office map, a new backup and its append report. It adds the floor, RX3 trim
and console edges. Both passes refuse a map modified after the last save.

Use separate dry-run, append and verify commandlets. --folder names a test
copy in Content/Developers. --production targets only the fingerprinted
pre-migration map. Both modes require an independent, unchanged backup.
"""
import argparse
from collections import Counter
import json
import math
import os
from pathlib import Path
import re
import sys

import unreal as ue

PROJECT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_content_dir())).resolve().parent
sys.path.insert(0, str(PROJECT / 'Tools/world_overhaul'))
import append_saro_toilet as toilet
from append_saro_toilet import records, wear, require

ORIGINAL = 'a7c4f90cd2435c51f51cde7359be9de0616d3a35023dbde4e6717e6493bdfb4a'
REPORT = '1e521ec80acbaf348a1c51ccb404a6f6464a96f06a5eae253aba4d7d33faa944'
CONFIG = PROJECT / 'Config/Props/dale-office.json'
FREE = wear.CONTENT / 'Free/free_models.json'
PLAN = 'adbe683c8138c58ae7b1e96de6445d0e906d12386ec015743bf6ff24687a43e4'
MODELS = '01eec51580c85ae06af225ee2532ff44e5a61e7b5b91d1177c5a88556c6495fd'
PREFIX = 'S47SaroPart.dale.'


def sources(snapshot):
    require(wear.digest(snapshot) == wear.INVENTORY and wear.digest(CONFIG) == PLAN
            and wear.digest(FREE) == MODELS, 'changed Dale source')
    plan = json.loads(CONFIG.read_bytes())
    props = {p['id']: p for p in plan['props']}
    require(len(props) == len(plan['props']) == 72 and plan['area'] == 'saro'
            and plan['parent'] == 'annex.group', 'unexpected Dale plan')
    models = {}
    for m in json.loads(FREE.read_bytes())['models']:
        path = m['asset']
        models[path.rsplit('/', 1)[-1].split('.')[0]] = path
        models.setdefault(m['name'], path)
    rows = {}
    for row in json.loads(snapshot.read_bytes())['StaticMeshes']:
        name = row['ComponentName']
        if not name.startswith('Prop_dale-'):
            continue
        ident = re.fullmatch(r'Prop_(dale-[a-z0-9-]+)_\d+', name)[1]
        p = props.pop(ident)
        mesh = row['StaticMesh']
        slots = row['MaterialOverrides']
        x, up, z = p['at']
        require(models.get(p['model'], p['model']) == mesh and row['SourceOwner'] == 'S47Web_0:SARO'
                and row['Area'] == 'SARO' and row['Category'] == 'Annex'
                and not any(p[k] for k in ('trace', 'ground', 'collide'))
                and not row['IsHISM'] and not row['bTransientMesh'] and row['bVisible'] and row['CastShadow']
                and row['CollisionEnabled'] == 'QueryOnly' and row['CollisionProfile'] == 'Custom'
                and row['VisibilityResponse'] == 'Block' and p['scale'] > 0
                and all(abs(v-p['scale']) < 1.e-6 for v in row['Scale3D'].values())
                and math.dist([row['Location'][f] for f in 'xyz'], [100*x, 100*z, 100*up]) < .001
                and slots and [s['SlotIndex'] for s in slots] == list(range(len(slots))), ident)
        rows[PREFIX+ident] = dict(mesh=mesh, materials=[s['MaterialPath'] for s in slots],
                                  xyz=row['Location'], rotation=row['Rotation'], scale=row['Scale3D'],
                                  label=ident, folder='Baked/SARO/Dale/' + ident.split('-')[1].title())
    require(not props and Counter('/'.join(r['mesh'].split('/')[:4]) for r in rows.values()) ==
            {'/Game/Free/Office': 64, '/Game/Free/Radio': 1, '/Game/Northwood/Meshes': 7}, 'unexpected Dale set')
    return rows


CONTROL = 'S47SaroPart.control.'
OFFICE_MAP = '4cfc25933f177a91c1fd56100a14fb40fa51a7129a3fd3a802cc0fc816d207a6'
OFFICE_REPORT = '6f7813a706f2cf61ca08e638258695253aeef8d175f1d76636a47d0d22a6b50a'
CONTROL_MODELS = {
    'LivedControlFloor': ('/Game/Lived/Control/SM_Lived_ControlFloor', 1, 'Control room floor'),
    'Saro1986_RX3Detail': ('/Game/Signal47/Art/Saro1986/SM_Saro1986_RX3Detail', 8, 'RX3 rack hardware'),
    'Saro1986_ConsoleTrim': ('/Game/Signal47/Art/Saro1986/SM_Saro1986_ConsoleTrim', 3, 'Console trim and drawers'),
}


def control_sources(snapshot):
    require(wear.digest(snapshot) == wear.INVENTORY, 'wrong SARO snapshot')
    rows = {}
    for row in json.loads(snapshot.read_bytes())['StaticMeshes']:
        name = row['ComponentName']
        if name not in CONTROL_MODELS:
            continue
        model, slots, label = CONTROL_MODELS[name]
        key = CONTROL + name
        shadow = name != 'LivedControlFloor'
        require(key not in rows and row['Category'] == 'ControlRoom' and row['SourceOwner'] == 'S47Web_0:SARO'
                and row['Area'] == 'SARO' and row['bVisible'] and row['CastShadow'] == shadow
                and not row['bTransientMesh'] and not row['IsHISM'] and row['VisibilityResponse'] == 'Ignore'
                and row['CollisionEnabled'] == 'NoCollision' and row['CollisionProfile'] == 'Custom'
                and row['StaticMesh'] == model+'.'+model.split('/')[-1]
                and all(v == 0 for t in ('Location','Rotation') for v in row[t].values())
                and all(v == 1 for v in row['Scale3D'].values())
                and [m['SlotIndex'] for m in row['MaterialOverrides']] == list(range(slots)), key)
        rows[key] = dict(mesh=row['StaticMesh'], materials=[m['MaterialPath'] for m in row['MaterialOverrides']],
                         xyz=row['Location'], rotation=row['Rotation'], scale=row['Scale3D'], shadow=shadow,
                         label=label, folder='Baked/SARO/ControlRoom')
    require(len(rows) == 3, 'missing control room placement')
    return rows


def assets(rows, expected=25):
    result = {}
    for row in rows.values():
        path = row['mesh']
        mesh = ue.load_asset(path)
        require(isinstance(mesh, ue.StaticMesh) and mesh.get_path_name() == path
                and len(mesh.get_editor_property('static_materials')) == len(row['materials'])
                and all(mesh.get_material(i) and mesh.get_material(i).get_path_name() == mat
                        for i, mat in enumerate(row['materials'])), 'missing mesh or changed native material ' + path)
        result[path] = mesh
    require(len(result) == expected, 'unexpected mesh count')
    return result


def prior(snapshot, previous):
    parts = toilet.manifest()
    toilet.meshes(parts)
    base = {k: v for k, v in previous.items() if k not in parts}
    require(len(previous) == 487 and len(base) == 481, 'wrong previous pass')
    older = toilet.prior(snapshot, base)
    return lambda editor: toilet.inspect(editor, base, parts, older)


def add(editor, key, row, mesh):
    a = editor.spawn_actor_from_class(ue.S47OptionalMeshPart, wear.vec(row['xyz']), ue.Rotator(**row['rotation']))
    a.set_actor_scale3d(wear.vec(row['scale']))
    a.set_actor_hidden_in_game(True)
    a.set_actor_enable_collision(False)
    a.set_editor_property('tags', [ue.Name(key)])
    a.set_editor_property('cast_shadow', row.get('shadow', True))
    a.set_editor_property('block_visibility', key.startswith(PREFIX))
    a.set_editor_property('mesh', mesh)
    a.refresh_part()
    a.set_actor_label(row['label'])
    a.set_folder_path(row['folder'])


def check_transform(t, row):
    # Three books are pitched +90 degrees. Compare orientations, not equivalent yaw/roll pairs.
    expected = ue.Rotator(**row['rotation']).quaternion()
    dot = sum(getattr(expected, f)*getattr(t.rotation, f) for f in 'xyzw')
    require(abs(1.-abs(dot)) < 1.e-10
            and all(abs(getattr(t.translation, f)-row['xyz'][f]) < .001
                    and abs(getattr(t.scale3d, f)-row['scale'][f]) < 1.e-6 for f in 'xyz'), row['label'])


def check(a, key, rows):
    require(key in rows and isinstance(a, ue.S47OptionalMeshPart) and list(map(str, a.tags)) == [key], key)
    row, c = rows[key], a.static_mesh_component
    trace = key.startswith(PREFIX)
    shadow = row.get('shadow', True)
    require(not a.get_editor_property('is_editor_only_actor') and c
            and not c.get_editor_property('is_editor_only'), 'editor-only part ' + key)
    require(a.get_actor_label() == row['label'] and str(a.get_folder_path()) == row['folder']
            and a.get_editor_property('hidden') and not a.get_actor_enable_collision()
            and a.get_editor_property('cast_shadow') == shadow and a.get_editor_property('block_visibility') == trace
            and not a.get_editor_property('materials') and a.get_attach_parent_actor() is None
            and c and c.get_owner() == a and c.get_attach_parent() == a.root_component
            and len(a.get_components_by_class(ue.StaticMeshComponent)) == 1
            and c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game')
            and c.get_editor_property('cast_shadow') == shadow and c.get_editor_property('receives_decals')
            and c.get_editor_property('mobility') == ue.ComponentMobility.MOVABLE
            and a.get_placement_mesh_path() == row['mesh']
            and c.static_mesh.get_path_name() == row['mesh'] and not c.get_editor_property('override_materials')
            and [m.get_path_name() for m in c.get_materials()] == row['materials'], 'Dale actor ' + key)
    if not trace:
        require(not c.get_editor_property('generate_overlap_events')
                and not c.get_editor_property('can_ever_affect_navigation'), 'unexpected ground interaction ' + key)
    check_transform(a.get_actor_transform(), row)
    check_transform(c.get_world_transform(), row)
    # The actor is disabled until claimed. GetCollisionEnabled() would include the owner mask.
    body = c.get_editor_property('body_instance')
    require(body.get_editor_property('collision_enabled') == (ue.CollisionEnabled.QUERY_ONLY if trace else ue.CollisionEnabled.NO_COLLISION)
            and c.get_collision_object_type() == ue.CollisionChannel.ECC_WORLD_DYNAMIC, 'Dale body ' + key)
    channels = [getattr(ue.CollisionChannel, n) for n in dir(ue.CollisionChannel) if n.isupper()]
    channels = [ch for ch in channels if 0 <= getattr(ch, 'value', -1) < 32]
    require(ue.CollisionChannel.ECC_VISIBILITY in channels and records.baker._use_channel() in channels
            and all(c.get_collision_response_to_channel(ch) == (ue.CollisionResponseType.ECR_BLOCK
                    if trace and ch == ue.CollisionChannel.ECC_VISIBILITY else ue.CollisionResponseType.ECR_IGNORE)
                    for ch in channels), 'Dale response ' + key)


def inspect(editor, previous, rows, inspect_old, prefix=PREFIX):
    existing, new = records.ExistingActors(), {}
    for a in editor.get_all_level_actors():
        if not any(str(t).lower().startswith(prefix.lower()) for t in a.tags):
            require(prefix == CONTROL or not isinstance(a, ue.S47OptionalMeshPart), 'unkeyed optional part')
            existing.original.append(a)
            continue
        key, = map(str, a.tags)
        require(key not in new and a.get_level().get_outer().get_path_name() == wear.MAP+'.SARO_Observatory', key)
        check(a, key, rows)
        new[key] = dict(guid=a.get_editor_property('actor_guid').to_string(), **rows[key])
    require(inspect_old(existing) == previous and new.keys() == rows.keys(), 'changed prior actors or missing props')
    states = {**previous, **new}
    require(len(set(x['guid'] for x in states.values())) == len(states), 'duplicate actor GUID')
    return states


def dependencies():
    registry = ue.AssetRegistryHelpers.get_asset_registry()
    registry.scan_paths_synchronous([wear.MAP.rsplit('/', 1)[0]], True)
    def packages(hard, include_editor=True):
        opts = ue.AssetRegistryDependencyOptions()
        for name, value in dict(include_hard_package_references=hard, include_soft_package_references=not hard,
                                include_game_package_references=True, include_editor_only_package_references=include_editor,
                                include_searchable_names=False, include_soft_management_references=False,
                                include_hard_management_references=False).items():
            opts.set_editor_property(name, value)
        return set(map(str, registry.get_dependencies(wear.MAP, opts) or []))
    return packages(True), packages(False, False)


def check_dependencies(rows, previous_hard=None):
    meshes = {r['mesh'].split('.')[0] for r in rows.values()}
    materials = {p.split('.')[0] for r in rows.values() for p in r['materials']}
    hard, soft = dependencies()
    if previous_hard is not None:
        # The corridor already uses the three console finishes. No new hard
        # dependency is needed for these passive placements.
        require(hard and sorted(hard) == previous_hard and meshes <= soft and not meshes & hard,
                'control room changed the hard dependency set or lost a soft mesh')
        return
    require(hard and meshes <= soft and not (meshes | materials) & hard, 'missing soft or unwanted hard references')


def main(args):
    control = getattr(args, 'control', False)
    original, report_hash = (OFFICE_MAP, OFFICE_REPORT) if control else (ORIGINAL, REPORT)
    prefix = CONTROL if control else PREFIX
    require(args.mode in ('dry-run', 'append', 'verify')
            and re.search(r'(?i)(?:^|\s)-run=pythonscript(?:\s|$)', ue.SystemLibrary.get_command_line())
            and PROJECT/'Content' == wear.CONTENT, 'Dale commandlet required')
    if args.production:
        require(not args.folder and wear.MAP == '/Game/Signal47/Maps/SARO_Observatory', 'unexpected target')
        target = wear.TARGET
    else:
        require(args.folder and re.fullmatch(r'S47Dale_[a-f0-9]{16}', args.folder), 'invalid isolated folder')
        target = wear.CONTENT / 'Developers' / args.folder / 'SARO_Observatory.umap'
        wear.MAP = '/Game/Developers/' + args.folder + '/SARO_Observatory'
    report, verify = args.report, args.mode == 'verify'
    require(report.suffix == '.json' and report.parent.is_dir() and report.resolve() == report
            and not report.is_relative_to(wear.CONTENT)
            and (report.is_file() if verify else not os.path.lexists(report)), 'unsafe report')
    rows = control_sources(args.snapshot) if control else sources(args.snapshot)
    meta = dict(previous=report_hash, snapshot=wear.INVENTORY, backup=original, manifest=rows,
                level=wear.MAP, config=PLAN, models=MODELS)
    expected = original
    if verify:
        saved = json.loads(report.read_bytes())
        require(saved['mode'] == 'append' and saved['saved'] != original
                and all(saved[k] == v for k, v in meta.items()), 'wrong append report')
        expected = saved['saved']

    def guard():
        require(target.resolve() == target and args.backup.resolve() == args.backup
                and not args.backup.is_relative_to(wear.CONTENT)
                and target.stat().st_nlink == args.backup.stat().st_nlink == 1
                and not args.backup.samefile(wear.TARGET) and not args.backup.samefile(target)
                and (args.production or (not target.samefile(wear.TARGET) and wear.digest(wear.TARGET) == original))
                and wear.digest(args.backup) == original
                and wear.digest(target) == expected and wear.digest(args.previous_report) == report_hash
                and wear.digest(args.snapshot) == wear.INVENTORY and wear.digest(CONFIG) == PLAN
                and wear.digest(FREE) == MODELS, 'changed maps or inputs')

    guard()
    old = json.loads(args.previous_report.read_bytes())
    require(old['mode'] == 'append' and old['saved'] == original and old['snapshot'] == wear.INVENTORY,
            'wrong previous report')
    previous = old['actors']
    if control:
        office = sources(args.snapshot)
        require(old['manifest'] == office and len(previous) == 559, 'unexpected office report')
        base = {k:v for k,v in previous.items() if k not in office}
        older = prior(args.snapshot, base)
        assets(office)
        def inspect_old(subset):
            return inspect(subset, base, office, older)
    else:
        inspect_old = prior(args.snapshot, previous)
    meshes = assets(rows, 3 if control else 25)
    editor = ue.get_editor_subsystem(ue.EditorActorSubsystem)
    levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
    guard()
    dirty = ue.EditorLoadingAndSavingUtils.get_dirty_map_packages
    require(not dirty() and levels.load_level('/Engine/Maps/Entry') and not dirty()
            and levels.load_level(wear.MAP) and not dirty(), 'dirty or unloadable level')
    if control and not verify:
        hard, _ = dependencies()
        require(hard and not any(r['mesh'].split('.')[0] in hard for r in rows.values()),
                'missing baseline or control mesh already hard')
        meta['prior_hard'] = sorted(hard)
    if not verify:
        inspect(editor, previous, {}, inspect_old, prefix)
        for key, row in rows.items():
            add(editor, key, row, meshes[row['mesh']])
    actors = inspect(editor, previous, rows, inspect_old, prefix)
    guard()
    if verify:
        require(actors == saved['actors'] and not dirty(), 'Dale level changed after reopening')
        if control:
            require(isinstance(saved.get('prior_hard'), list) and saved['prior_hard'], 'no baseline')
            check_dependencies(rows, saved['prior_hard'])
            check_dependencies(office)
        else:
            check_dependencies(rows)
    else:
        with report.open('x', encoding='utf-8') as out:
            if args.mode == 'append':
                guard()
                require([p.get_name() for p in dirty()] == [wear.MAP]
                        and levels.save_current_level() and not dirty(), 'Dale save failed')
                expected = wear.digest(target)
                require(expected != original, 'unchanged level')
                guard()
            json.dump(dict(meta, mode=args.mode, saved=expected, actors=actors), out, allow_nan=False)
    group = 'Control' if control else 'Dale'
    ue.log(f'S47 SARO {group} {args.mode} PASS {len(actors)} actors, {len(previous)} preserved, {len(rows)} optional props')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mode', required=True, choices=('dry-run','append','verify'))
    parser.add_argument('--control', action='store_true')
    target = parser.add_mutually_exclusive_group(required=True)
    target.add_argument('--folder')
    target.add_argument('--production', action='store_true')
    for arg in ('snapshot','backup','previous-report','report'):
        parser.add_argument('--'+arg, required=True, type=Path)
    main(parser.parse_args())
