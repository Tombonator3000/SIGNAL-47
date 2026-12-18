"""One additive Mesa Diner pass. Separate dry-run, append and verify PythonScript processes.
Use --folder for an isolated copy or --production for the unchanged pre-Mesa map.
The extra absent check requires a test copy with a process-local empty pack mount.
"""
import argparse
import json
import math
import os
from pathlib import Path
import re
import sys
from types import SimpleNamespace

import unreal as ue

PROJECT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_content_dir())).resolve().parent
sys.path.insert(0, str(PROJECT / 'Tools/world_overhaul'))
import append_town_convent as church
from append_town_convent import town, require, digest, baker

ORIGINAL = 'cb426456fc82c7ab95f4e0b41665cd5df397d6f794a76867211bf646f61aa013'
REPORT = 'fc6865fbd2ca8b53da1e42d2dec8b60942573e65bf6110cc18bb0436e29974e4'
PREFIX = 'S47TownPart.diner.SM_MesaV2_'
ROOT = '/Game/Licensed/Tripo20261115/Diner/'
PARTS = ('Shell', 'Walls', 'Floor', 'Counter', 'Booths', 'Kitchen', 'Glass')
XYZ = [797995., 199995., 430.9006389843889]  # S47MesaDinerV2::RootOrigin
CLEAN = {'Shell': (0, 'M_MesaV2_Tripo', 'M_MesaV2_ShellClean'),
         'Walls': (2, 'M_Mesa_WallCream', 'M_MesaV2_LeafClean')}
FOLDER = 'Baked/Town/diner'


def sources(snapshot):
    inventory = church.pinned(snapshot, town.INVENTORY)['StaticMeshes']
    rows = {}
    for part in PARTS:
        model = 'SM_MesaV2_' + part
        key = PREFIX + part
        r, = [x for x in inventory if x['ComponentName'] == 'MesaDinerV2_' + model[3:]]
        solid = part != 'Glass'
        slots = r['MaterialOverrides']
        require(r['SourceOwner'] == 'S47Web_0:S47MesaDiner' and r['Category'] == 'MesaDiner' and r['Area'] == 'Town'
                and r['StaticMesh'] == ROOT + model + '.' + model and not r['bTransientMesh'] and not r['IsHISM']
                and r['bVisible'] and r['CastShadow'] == solid and r['ReceivesDecals']
                and r['CollisionProfile'] == 'Custom' and r['VisibilityResponse'] == 'Block'
                and r['CollisionEnabled'] == ('QueryOnly' if solid else 'NoCollision')
                and math.dist(XYZ, [r['Location'][i] for i in 'xyz']) < .0001
                and set(r['Scale3D'].values()) == {1} and not any(r['Rotation'].values())
                and slots and [s['SlotIndex'] for s in slots] == list(range(len(slots))), key)
        materials = [m['MaterialPath'] for m in slots]
        overrides = []
        if part in CLEAN:
            i, _, name = CLEAN[part]
            require(materials[i] == f'/Game/MesaDiner/Materials/{name}.{name}', key)
            overrides = [None] * i + [materials[i]]
        rows[key] = dict(part=part, mesh=r['StaticMesh'], label='Mesa Diner - ' + part,
                         solid=solid, materials=materials, overrides=overrides)
    return rows


def assets(rows):
    result = {}
    for key, r in rows.items():
        mesh = ue.load_asset(r['mesh'])
        require(isinstance(mesh, ue.StaticMesh) and mesh.get_path_name() == r['mesh']
                and len(mesh.get_editor_property('static_materials')) == len(r['materials']), key)
        for i, path in enumerate(r['materials']):
            default = mesh.get_material(i)
            override = CLEAN.get(r['part'])
            if override and i == override[0]:
                require(default and default.get_name() == override[1], 'unexpected native finish ' + key)
            else:
                require(default and default.get_path_name() == path, 'native material ' + key)
        overrides = [ue.load_asset(p) if p else None for p in r['overrides']]
        require([m.get_path_name() if m else None for m in overrides] == r['overrides'], 'missing finish ' + key)
        result[key] = (mesh, overrides)
    return result


def prior(args):
    old = church.pinned(args.previous_report, REPORT)
    require(old['mode'] == 'append' and old['snapshot'] == town.INVENTORY and old['saved'] == ORIGINAL
            and len(old['actors']) == 1028 and old['previous'] == church.REPORT, 'wrong convent pass')
    base = church.prior(argparse.Namespace(snapshot=args.snapshot, previous_report=args.previous_report.parents[3]/'fence-append.json'))
    convent = church.sources(args)
    return old['actors'], lambda e: church.inspect(e, base, convent)


def add(editor, key, row, assets):
    mesh, overrides = assets
    a = editor.spawn_actor_from_class(ue.S47OptionalMeshPart, ue.Vector(*XYZ), ue.Rotator())
    a.set_actor_hidden_in_game(True)
    a.set_actor_enable_collision(False)
    baker._add_actor_tags(a, [key])
    a.set_editor_property('cast_shadow', row['solid'])
    a.set_editor_property('block_visibility', row['solid'])
    a.set_editor_property('mesh', mesh)
    if overrides:
        a.set_editor_property('materials', overrides)
    a.refresh_part()
    a.set_actor_label(row['label'])
    a.set_folder_path(FOLDER)


def check(a, key, r, absent):
    require(isinstance(a, ue.S47OptionalMeshPart) and a.get_placement_mesh_path() == r['mesh']
            and a.get_actor_label() == r['label'] and str(a.get_folder_path()) == FOLDER
            and a.get_editor_property('hidden') and not a.get_actor_enable_collision()
            and a.get_editor_property('cast_shadow') == a.get_editor_property('block_visibility') == r['solid']
            and a.root_component.get_editor_property('mobility') == ue.ComponentMobility.MOVABLE
            and a.get_attach_parent_actor() is None and town.pose(a) == [round(v, 5) for v in XYZ]+[0.]*3+[1.]*3,
            'Mesa placement ' + key)
    c = a.static_mesh_component
    if absent:
        # The serialized soft path above must still be non-empty and correct.
        require(not c and not a.get_components_by_class(ue.StaticMeshComponent)
                and len(a.get_editor_property('materials')) == len(r['overrides']), 'unexpected absent model ' + key)
        return
    require(c and c.get_owner() == a and c.get_attach_parent() == a.root_component
            and len(a.get_components_by_class(ue.StaticMeshComponent)) == 1
            and c.static_mesh and c.static_mesh.get_path_name() == r['mesh']
            and c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game')
            and c.get_editor_property('mobility') == ue.ComponentMobility.MOVABLE
            and c.get_editor_property('cast_shadow') == r['solid'] and c.get_editor_property('receives_decals')
            and [m.get_path_name() for m in c.get_materials()] == r['materials']
            and [m.get_path_name() if m else None for m in c.get_editor_property('override_materials')] == r['overrides']
            and len(a.get_editor_property('materials')) == len(r['overrides']), 'Mesa component ' + key)
    t = c.get_world_transform()
    require(math.dist([getattr(t.translation, f) for f in 'xyz'], XYZ) < .001
            and abs(abs(t.rotation.w) - 1) < 1.e-10 and all(getattr(t.scale3d, f) == 1 for f in 'xyz'), key)
    # The hidden owner's collision mask does not change the stored body mode.
    mode = ue.CollisionEnabled.QUERY_ONLY if r['solid'] else ue.CollisionEnabled.NO_COLLISION
    channels = [getattr(ue.CollisionChannel, n) for n in dir(ue.CollisionChannel) if n.isupper()]
    channels = [ch for ch in channels if 0 <= getattr(ch, 'value', -1) < 32]
    require(c.get_editor_property('body_instance').get_editor_property('collision_enabled') == mode
            and c.get_collision_object_type() == ue.CollisionChannel.ECC_WORLD_DYNAMIC
            and ue.CollisionChannel.ECC_VISIBILITY in channels and baker._use_channel() in channels
            and all(c.get_collision_response_to_channel(ch) == (ue.CollisionResponseType.ECR_BLOCK
                    if r['solid'] and ch == ue.CollisionChannel.ECC_VISIBILITY else ue.CollisionResponseType.ECR_IGNORE)
                    for ch in channels), 'Mesa response ' + key)


def inspect(editor, prior_pass, rows, absent=False):
    old, inspect_old = prior_pass
    previous, new = [], {}
    for a in editor.get_all_level_actors():
        tags = list(map(str, a.tags))
        if not any(t.casefold().startswith(PREFIX.casefold()) for t in tags):
            require(not isinstance(a, ue.S47OptionalMeshPart), 'unkeyed optional Town part')
            previous.append(a)
            continue
        key, = tags
        require(key in rows and key not in new and a.get_level().get_outer().get_path_name() ==
                town.MAP+'.Caliche_Town', 'duplicate or foreign ' + key)
        check(a, key, rows[key], absent)
        new[key] = dict(guid=a.get_editor_property('actor_guid').to_string(), pose=town.pose(a), **rows[key])
    require(inspect_old(SimpleNamespace(get_all_level_actors=lambda: previous)) == old and new.keys() == rows.keys(),
            'changed existing actors or missing placements')
    states = {**old, **new}
    require(len({v['guid'] for v in states.values()}) == len(states), 'duplicate GUID')
    return states


def dependencies(rows):
    registry = ue.AssetRegistryHelpers.get_asset_registry()
    registry.scan_paths_synchronous([town.MAP.rsplit('/', 1)[0]], True, True)
    def packages(hard):
        opts = ue.AssetRegistryDependencyOptions()
        opts.set_editor_property('include_soft_package_references', not hard)
        opts.set_editor_property('include_hard_package_references', hard)
        return set(map(str, registry.get_dependencies(town.MAP, opts) or []))
    # Six standard materials already occur in the pre-Mesa map. Test only the seven private
    # meshes and the two new finishes. There must be no hard import of the Diner pack.
    expected = {v.split('.')[0] for r in rows.values() for v in [r['mesh'], *r['overrides']] if v}
    hard, soft = packages(True), packages(False)
    require(len(expected) == 9 and hard and expected <= soft and not expected & hard
            and not any(p.startswith(ROOT) for p in hard), 'unexpected Mesa dependencies')


def main(args):
    require(args.mode in ('dry-run', 'append', 'verify', 'absent')
            and re.search(r'(?i)(?:^|\s)-run=pythonscript(?:\s|$)', ue.SystemLibrary.get_command_line()),
            'isolated Mesa PythonScript process required')
    content = PROJECT/'Content'
    if args.production:
        require(not args.folder and args.mode != 'absent' and town.MAP == '/Game/Signal47/Maps/Caliche_Town'
                and church.TARGET == content/'Signal47/Maps/Caliche_Town.umap', 'unexpected production target')
        target = church.TARGET
    else:
        require(args.folder and re.fullmatch(r'S47Mesa_[0-9a-f]{16}', args.folder), 'invalid trial folder')
        town.MAP = '/Game/Developers/' + args.folder + '/Caliche_Town'
        target = content / (town.MAP.removeprefix('/Game/') + '.umap')
    directory = content / ROOT.removeprefix('/Game/')
    verify = args.mode in ('verify', 'absent')
    absent = args.mode == 'absent'
    report = args.report
    require(report.suffix == '.json' and report.parent.is_dir() and report.resolve() == report
            and not report.is_relative_to(content) and (report.is_file() if verify else not os.path.lexists(report)),
            'unsafe report')
    expected = ORIGINAL
    rows = sources(args.snapshot)
    meta = dict(previous=REPORT, backup=ORIGINAL, snapshot=town.INVENTORY, level=town.MAP, manifest=rows)
    if verify:
        saved = json.loads(report.read_bytes())
        require(saved['mode'] == 'append' and saved['saved'] != ORIGINAL
                and all(saved[k] == v for k, v in meta.items()), 'wrong Mesa report')
        expected = saved['saved']

    def guard():
        require(target.resolve() == target and args.backup.resolve() == args.backup
                and not args.backup.is_relative_to(content) and target.stat().st_nlink == args.backup.stat().st_nlink == 1
                and not args.backup.samefile(church.TARGET) and not args.backup.samefile(target)
                and (args.production or (not target.samefile(church.TARGET) and digest(church.TARGET) == ORIGINAL))
                and digest(args.backup) == ORIGINAL and digest(target) == expected
                and digest(args.previous_report) == REPORT and digest(args.snapshot) == town.INVENTORY
                and digest(church.CONFIG) == church.PLAN, 'changed map or input')
        if absent:
            require(directory.is_dir() and not any(directory.iterdir()), 'absent requires empty private pack mount')

    guard()
    previous = prior(args)
    if not absent:
        loaded_assets = assets(rows)
    files = ue.EditorLoadingAndSavingUtils
    levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
    editor = ue.get_editor_subsystem(ue.EditorActorSubsystem)
    guard()
    require(not files.get_dirty_map_packages() and not files.get_dirty_content_packages()
            and levels.load_level('/Engine/Maps/Entry') and levels.load_level(town.MAP)
            and not files.get_dirty_map_packages(), 'dirty maps or load failed')
    def loaded():
        world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
        require(world and world.get_outer().get_name() == town.MAP, 'wrong world')
    loaded()
    if not verify:
        inspect(editor, previous, {})
        for key, row in rows.items():
            add(editor, key, row, loaded_assets[key])
    states = inspect(editor, previous, rows, absent)
    guard()
    if verify:
        require(states == saved['actors'] and not files.get_dirty_map_packages(), 'changed after reload')
        dependencies(rows)
    else:
        with report.open('x', encoding='utf-8') as out:
            if args.mode == 'append':
                loaded()
                guard()
                require([p.get_name() for p in files.get_dirty_map_packages()] == [town.MAP]
                        and levels.save_current_level() and not files.get_dirty_map_packages(), 'save failed')
                expected = digest(target)
                require(expected != ORIGINAL, 'unchanged map')
                guard()
            json.dump(dict(meta, mode=args.mode, saved=expected, actors=states), out, allow_nan=False)
    ue.log(f'S47 Mesa Diner {args.mode} PASS {len(states)} actors, 1028 preserved, 7 placements, {0 if absent else 7} models')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mode', required=True, choices=('dry-run', 'append', 'verify', 'absent'))
    dest = parser.add_mutually_exclusive_group(required=True)
    dest.add_argument('--folder')
    dest.add_argument('--production', action='store_true')
    for arg in ('snapshot', 'backup', 'previous-report', 'report'):
        parser.add_argument('--'+arg, required=True, type=Path)
    main(parser.parse_args())
