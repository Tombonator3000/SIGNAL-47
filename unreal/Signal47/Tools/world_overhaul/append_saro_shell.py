"""Five fixed EastWing meshes. Run dry-run, materials, append, verify in fresh PythonScript processes."""
import argparse
import json
import os
from pathlib import Path
import re
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
import append_saro_eastwing as wing
from append_saro_records import require, wear, baker, ExistingActors, inspect_parts

ORIGINAL = 'e54eb6cc7b6a77ca7d5d85944201e81155e700bd85367093b57fc180694e0505'
REPORT = '28428cdb68f61df224cd6f9fddcafde268f6a407e65f79e92855d35e42e167c2'
PREFIX = wing.PREFIX + 'EastWingNative_SM_EW_'
FOLDER = 'Baked/SARO/EastWing/Shell'
PALETTE = '/Game/Signal47/Baked/SARO_Observatory/EastWingShell'
DIRECTORY = wear.CONTENT / PALETTE.removeprefix('/Game/')
SLOTS = dict(Shell=5, Ceiling=2, Trim=9, WindowGlass=1, SignBoard=3)
PAINT = {('Shell', 1): ('Masonry', 'TextureTint', (.95, .97, 1.03)),
         ('Ceiling', 0): ('Ceiling', 'Color', (.64, .62, .56)),
         ('Ceiling', 1): ('CeilingSteel', 'Color', (.50, .49, .45))}
SIGN = '/Game/SaroSite/Materials/M_SaroSite_Sign.M_SaroSite_Sign'
LIB = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary


def sources(snapshot):
    require(wear.digest(snapshot) == wear.INVENTORY, 'wrong snapshot')
    rows = {}
    for row in json.loads(snapshot.read_bytes())['StaticMeshes']:
        component = row['ComponentName']
        kind = component.removeprefix('EastWingNative_SM_EW_')
        if kind == component or kind not in SLOTS:
            continue
        key = PREFIX + kind
        slots = row['MaterialOverrides']
        collision = 'QueryOnly' if kind in ('Shell', 'Ceiling') else 'NoCollision'
        require(key not in rows and row['Area'] == 'SARO' and row['Category'] == 'EastWing'
                and row['SourceOwner'] == 'S47Web_0:S47EastWing' and row['bVisible']
                and not row['bTransientMesh'] and not row['IsHISM'] and row['CastShadow'] == (kind != 'WindowGlass')
                and row['CollisionProfile'] == 'Custom' and row['CollisionEnabled'] == collision
                and row['VisibilityResponse'] == 'Block' and not any(row['Location'].values())
                and not any(row['Rotation'].values()) and set(row['Scale3D'].values()) == {1}
                and row['StaticMesh'] == f'/Game/EastWing/Shell/SM_EW_{kind}.SM_EW_{kind}'
                and [s['SlotIndex'] for s in slots] == list(range(SLOTS[kind])), key)
        rows[key] = dict(row, kind=kind, materials=[m['MaterialPath'] for m in slots])
    require(len(rows) == 5, 'incomplete shell')
    return rows


def meshes(rows):
    assets = {}
    for key, row in rows.items():
        path = row['StaticMesh']
        mesh = unreal.load_asset(path)
        require(isinstance(mesh, unreal.StaticMesh) and mesh.get_path_name() == path and mesh.get_num_lods() == 3
                and mesh.get_num_triangles(0) > 0 and len(mesh.get_editor_property('static_materials')) == len(row['materials']), key)
        for i, expected in enumerate(row['materials']):
            slot = str(mesh.get_editor_property('static_materials')[i].get_editor_property('material_slot_name'))
            if row['kind'] == 'SignBoard' and i == 2:
                sign = unreal.load_asset(SIGN)
                require(slot == 'EW_Shell_SignFace' and expected == SIGN and sign and sign.get_path_name() == SIGN, key)
                continue
            mat = mesh.get_material(i)
            require(mat and mat.get_path_name() == expected, 'material changed ' + expected)
            if (row['kind'], i) in PAINT:
                suffix, param, _ = PAINT[row['kind'], i]
                require(slot == 'EW_Shell_' + suffix and param in map(str, LIB.get_vector_parameter_names(mat)),
                        'missing paint parameter ' + expected)
        assets[key] = mesh
    return assets


def palette_files():
    return {suffix: DIRECTORY / f'MI_EW_{suffix}.uasset' for suffix, _, _ in PAINT.values()}


def check_files(saved):
    require(DIRECTORY.resolve() == DIRECTORY and (not DIRECTORY.exists() or DIRECTORY.is_dir()), 'unsafe palette folder')
    actual = set(DIRECTORY.iterdir()) if DIRECTORY.exists() else set()
    require(actual == (set(palette_files().values()) if saved else set()), 'unexpected palette contents')
    require(all(not f.is_symlink() and f.is_file() and f.stat().st_nlink == 1 for f in actual), 'unsafe palette files')
    return {f.name: wear.digest(f) for f in actual}


def palette(rows, assets, create):
    pending = {}
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    for (kind, index), (suffix, param, rgb) in PAINT.items():
        key = PREFIX + kind
        parent = assets[key].get_material(index)
        name = 'MI_EW_' + suffix
        package = PALETTE + '/' + name
        path = package + '.' + name
        if create:
            require(not ASSETS.does_asset_exist(package), 'existing asset ' + package)
            mi = tools.create_asset(name, PALETTE, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
            require(mi and mi.get_path_name() == path, 'cannot create ' + path)
            LIB.set_material_instance_parent(mi, parent)
            LIB.set_material_instance_vector_parameter_value(mi, param, unreal.LinearColor(*rgb, 1.))
            LIB.update_material_instance(mi)
        else:
            mi = unreal.load_asset(path)
        require(isinstance(mi, unreal.MaterialInstanceConstant) and mi.get_path_name() == path
                and mi.get_editor_property('parent') == parent, path)
        colour = LIB.get_material_instance_vector_parameter_value(mi, param)
        require(all(abs(a - b) < 2e-6 for a, b in zip((colour.r, colour.g, colour.b, colour.a), (*rgb, 1.))), path)
        rows[key]['materials'][index] = path
        pending[suffix] = mi
    return pending


def collision(row):
    return unreal.CollisionEnabled.QUERY_ONLY if row['CollisionEnabled'] == 'QueryOnly' else unreal.CollisionEnabled.NO_COLLISION


def add(editor, key, row, mesh, palette_assets):
    actor = editor.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(), unreal.Rotator())
    actor.set_actor_hidden_in_game(True)
    c = actor.static_mesh_component
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_static_mesh(mesh)
    c.set_cast_shadow(row['CastShadow'])
    c.set_receives_decals(True)
    c.set_editor_property('generate_overlap_events', True)
    c.set_editor_property('can_ever_affect_navigation', True)
    # Match the bare UStaticMeshComponent in BuildDetailed, not StaticMeshActor's BlockAll.
    c.set_collision_profile_name('BlockAllDynamic')
    c.set_collision_object_type(unreal.CollisionChannel.ECC_WORLD_DYNAMIC)
    c.set_collision_enabled(collision(row))
    c.set_collision_response_to_all_channels(unreal.CollisionResponseType.ECR_BLOCK)
    require(c.get_collision_enabled() == collision(row), 'pre-mask collision ' + key)
    for i, path in enumerate(row['materials']):
        if (row['kind'], i) in PAINT:
            c.set_material(i, palette_assets[PAINT[row['kind'], i][0]])
        elif path == SIGN:
            c.set_material(i, unreal.load_asset(SIGN))
    actor.set_actor_enable_collision(False)
    actor.set_editor_property('tags', [unreal.Name(key)])
    actor.set_actor_label(row['ComponentName'])
    actor.set_folder_path(FOLDER)


def prior(snapshot, previous):
    base = {k: v for k, v in previous.items() if not k.startswith(wing.PREFIX)}
    require(len(base) == 412, 'unexpected pre-wing parent')
    props = wing.sources(snapshot)
    wing.meshes(props)
    inspect_base = wing.prior(snapshot, base)
    return lambda old: inspect_parts(old, base, props, wing.PREFIX, inspect_base)


def inspect(editor, previous, rows, inspect_previous):
    old, added = ExistingActors(), {}
    channels = [getattr(unreal.CollisionChannel, n) for n in dir(unreal.CollisionChannel) if n.startswith('ECC_')]
    channels = [ch for ch in channels if 0 <= ch.value < 32]
    require(baker._use_channel() in channels and unreal.CollisionChannel.ECC_VISIBILITY in channels, 'trace channels')
    for actor in editor.get_all_level_actors():
        tags = list(map(str, actor.tags))
        if not any(t.startswith(PREFIX) for t in tags):
            old.original.append(actor)
            continue
        key, = tags
        require(key in rows and key not in added and isinstance(actor, unreal.StaticMeshActor)
                and actor.get_level().get_outer().get_path_name() == wear.MAP + '.SARO_Observatory', key)
        row, c = rows[key], actor.static_mesh_component
        lighting = c.get_editor_property('lighting_channels')
        require(actor.get_actor_label() == row['ComponentName'] and str(actor.get_folder_path()) == FOLDER
                and actor.get_editor_property('hidden') and not actor.get_actor_enable_collision()
                and c == actor.root_component and not c.get_attach_parent() and not c.get_children_components(False)
                and wear.pose(actor) == [0.] * 6 + [1.] * 3 and c.static_mesh.get_path_name() == row['StaticMesh']
                and c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game')
                and c.get_editor_property('mobility') == unreal.ComponentMobility.MOVABLE
                and c.get_editor_property('cast_shadow') == row['CastShadow'] and c.get_editor_property('receives_decals')
                and [lighting.get_editor_property('channel' + str(i)) for i in range(3)] == [True, False, False]
                and not actor.get_components_by_class(unreal.LightComponent)
                and [m.get_path_name() for m in c.get_materials()] == row['materials'], 'appearance ' + key)
        # GetCollisionEnabled() considers the actor mask. Inspect the saved body without toggling it.
        body = c.get_editor_property('body_instance')
        require(c.get_editor_property('generate_overlap_events') and c.get_editor_property('can_ever_affect_navigation')
                and not c.get_editor_property('use_default_collision')
                and body.get_editor_property('collision_enabled') == collision(row)
                and c.get_collision_object_type() == unreal.CollisionChannel.ECC_WORLD_DYNAMIC
                and all(c.get_collision_response_to_channel(ch) == unreal.CollisionResponseType.ECR_BLOCK
                        for ch in channels), 'collision ' + key)
        added[key] = dict(guid=actor.get_editor_property('actor_guid').to_string(), pose=wear.pose(actor),
                          mesh=row['StaticMesh'], materials=row['materials'], label=row['ComponentName'],
                          folder=FOLDER, shadow=row['CastShadow'], collision=row['CollisionEnabled'])
    require(inspect_previous(old) == previous and added.keys() == rows.keys(), 'changed parent or missing part')
    actors = {**previous, **added}
    require(len({a['guid'] for a in actors.values()}) == len(actors), 'duplicate GUID')
    return actors


def main(args):
    require(re.search(r'(?i)(?:^|\s)-run=pythonscript(?:\s|$)', unreal.SystemLibrary.get_command_line())
            and Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir())).resolve() == wear.CONTENT,
            'isolated PythonScript commandlet required in Signal47')
    verify = args.mode == 'verify'
    create = args.mode in ('dry-run', 'materials')
    target = wear.TARGET
    require(target.resolve() == target and target.stat().st_nlink == 1 and not args.backup.is_symlink()
            and not args.backup.samefile(target) and args.backup.stat().st_nlink == 1
            and wear.digest(args.backup) == ORIGINAL and wear.digest(args.previous_report) == REPORT, 'backup or report')
    old = json.loads(args.previous_report.read_bytes())
    require(old['mode'] == 'append' and old['saved'] == ORIGINAL and old['snapshot'] == wear.INVENTORY
            and len(old['actors']) == 440, 'wrong previous pass')
    if verify:
        report = json.loads(args.report.read_bytes())
        require(report['mode'] == 'append' and report['previous'] == REPORT and report['snapshot'] == wear.INVENTORY
                and report['backup'] == ORIGINAL and report['saved'] == wear.digest(target), 'wrong shell report')
    else:
        require(wear.digest(target) == ORIGINAL and args.report.suffix == '.json' and args.report.parent.is_dir()
                and not args.report.resolve().is_relative_to(wear.CONTENT) and not os.path.lexists(args.report),
                'target changed or invalid report')
    hashes = check_files(not create)
    if not create:
        require(args.materials_report is not None, '--materials-report required')
        palette_report = json.loads(args.materials_report.read_bytes())
        require(palette_report['mode'] == 'materials' and palette_report['saved'] == ORIGINAL
                and palette_report['previous'] == REPORT and palette_report['materials'] == hashes
                and (not verify or report['materials'] == hashes), 'palette changed')
    rows = sources(args.snapshot)
    assets = meshes(rows)
    inspect_previous = prior(args.snapshot, old['actors'])
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    require(not unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages()
            and levels.load_level('/Engine/Maps/Entry') and levels.load_level(wear.MAP), 'dirty or failed load')
    if not verify:
        inspect(editor, old['actors'], {}, inspect_previous)
    materials = palette(rows, assets, create)
    if not verify:
        for key, row in rows.items():
            add(editor, key, row, assets[key], materials)
    actors = inspect(editor, old['actors'], rows, inspect_previous)
    require(len(actors) == 445 and check_files(not create) == hashes, 'unexpected actors or palette')
    if verify:
        require(actors == report['actors'], 'actors changed on reopen')
    else:
        with args.report.open('x', encoding='utf-8') as output:
            require(wear.digest(target) == wear.digest(args.backup) == ORIGINAL
                    and wear.digest(args.previous_report) == REPORT, 'concurrent edit')
            if args.mode == 'materials':
                for suffix, f in palette_files().items():
                    require(DIRECTORY.resolve() == DIRECTORY and not os.path.lexists(f)
                            and ASSETS.save_loaded_asset(materials[suffix], only_if_is_dirty=False), 'palette save ' + suffix)
                hashes = check_files(True)
            if args.mode == 'append':
                require(levels.save_current_level() and wear.digest(target) != ORIGINAL, 'map save failed')
            else:
                require(wear.digest(target) == ORIGINAL, 'map changed outside append')
            json.dump(dict(mode=args.mode, actors=actors, backup=ORIGINAL, previous=REPORT,
                           snapshot=wear.INVENTORY, saved=wear.digest(target), materials=hashes), output, allow_nan=False)
    unreal.log(f'S47 SARO shell {args.mode} PASS 440 preserved, 5 fixed, 3 paints, 2 query, 3 decorative')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mode', required=True, choices=('dry-run', 'materials', 'append', 'verify'))
    for arg in ('snapshot', 'backup', 'previous-report', 'report'):
        parser.add_argument('--' + arg, required=True, type=Path)
    parser.add_argument('--materials-report', type=Path)
    main(parser.parse_args())
