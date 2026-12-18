"""Add 33 fixed mission church boxes. Separate dry-run, append and verify processes.
Use --folder for a trial, --production for the exact pre-church map. The absent
test needs an isolated trial and -S47NoConvent. No new material assets.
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
import append_town_mesa as mesa
from append_town_mesa import town, church, baker, require, digest

ORIGINAL = 'f1927d623f64f04bbd32541759dd8d0c876deab8bfcc2f675f3b647ccf9b2e53'
REPORT = 'ff2eaedd8c695f5ed4942ceaf1c5cbbe162c02aa4a4eb7bb4cf14d7f128a6f7e'
PREFIX = church.PREFIX + 'box.'
CUBE = '/Engine/BasicShapes/Cube.Cube'
FOLDER = 'Baked/Town/convent/Fixed'


def linear(tint):
    # S47Three::Hex constructs FLinearColor from an 8-bit sRGB FColor.
    def channel(v):
        x = v / 255.
        return x/12.92 if x <= .04045 else ((x+.055)/1.055)**2.4
    require(re.fullmatch('[0-9a-f]{6}', tint), 'invalid church tint')
    return [channel(v) for v in bytes.fromhex(tint)] + [1.]


def sources(snapshot):
    plan = church.pinned(church.CONFIG, church.PLAN)
    inventory = church.pinned(snapshot, town.INVENTORY)['StaticMeshes']
    boxes = {x['ComponentName']: x for x in inventory if x['ComponentName'].startswith('S47ConventBox_')}
    require(len(boxes) == len(plan['boxes']) == 36, 'unexpected church boxes')
    rows = {}
    for part in plan['boxes']:
        name = part['id']
        row = boxes.pop('S47ConventBox_' + name + '_0')
        if part.get('land'):
            continue
        x, y, z = part['at']
        w, h, d = part['size']
        xyz = [802100 + x*100, 209550 + z*100, 631.5627861022949 + y*100]
        scale = [w, d, h]
        require(row['StaticMesh'] == CUBE and row['SourceOwner'] == 'S47Web_0:S47CalicheHomes'
                and row['Category'] == 'TownBuildings' and row['Area'] == 'Town' and row['bVisible']
                and not row['IsHISM'] and not row['bTransientMesh'] and row['ReceivesDecals']
                and row['CastShadow'] == part.get('shadow', False)
                and row['CollisionProfile'] == 'Custom' and row['CollisionEnabled'] == 'QueryOnly'
                and row['VisibilityResponse'] == 'Block' and not any(row['Rotation'].values())
                and row['MaterialOverrides'] == [dict(SlotIndex=0, MaterialPath=town.WEB_LIT)]
                and math.dist(xyz, [row['Location'][f] for f in 'xyz']) < .001
                and math.dist(scale, [row['Scale3D'][f] for f in 'xyz']) < .0001 and min(scale) > 0, name)
        rows[PREFIX+name] = dict(label='San Isidro - box - '+name, pose=[round(v, 5) for v in xyz]+[0.]*3+scale,
                                 tint=part['colour'], shadow=row['CastShadow'])
    require(not boxes and len({k.casefold() for k in rows}) == 33 and len({r['tint'] for r in rows.values()}) == 5,
            'unexpected fixed church set')
    return rows


def prior(args, absent):
    report = church.pinned(args.previous_report, REPORT)
    diner = mesa.sources(args.snapshot)
    require(report['mode'] == 'append' and report['saved'] == ORIGINAL and report['manifest'] == diner
            and report['previous'] == mesa.REPORT and len(report['actors']) == 1035, 'wrong Mesa pass')
    base = mesa.prior(SimpleNamespace(previous_report=args.previous_report.parents[2]/'convent/production.json',
                                      snapshot=args.snapshot))
    old = report['actors']
    if not absent:
        return lambda editor: mesa.inspect(editor, base, diner) == old

    # The existing convent verifier requires live meshes. In the white-church trial
    # check the 105 empty slots separately and run the original checks on the rest.
    earlier = church.prior(SimpleNamespace(previous_report=args.previous_report.parents[4]/'fence-append.json',
                                           snapshot=args.snapshot))
    before = (earlier[0], lambda e: church.inspect(e, earlier, {}))
    def without_pack(editor):
        rest, empty = [], set()
        for a in editor.get_all_level_actors():
            if not isinstance(a, ue.S47ConventPart):
                rest.append(a)
                continue
            key, = map(str, a.tags)
            require(key.startswith(church.PREFIX) and key in old and key not in empty and not a.uses_mission_church()
                    and not a.static_mesh_component and not a.get_components_by_class(ue.StaticMeshComponent)
                    and a.get_editor_property('actor_guid').to_string() == old[key]['guid']
                    and town.pose(a) == old[key]['pose'] and a.get_actor_label() == old[key]['label']
                    and str(a.get_folder_path()) == old[key]['folder'], 'old empty church slot ' + key)
            empty.add(key)
        return len(empty) == 105 and mesa.inspect(SimpleNamespace(get_all_level_actors=lambda: rest), before, diner) == {
            k:v for k,v in old.items() if k not in empty}
    return without_pack


def add(editor, key, row):
    pose = row['pose']
    a = editor.spawn_actor_from_class(ue.S47ConventPart, ue.Vector(*pose[:3]), ue.Rotator())
    a.set_actor_scale3d(ue.Vector(*pose[6:]))
    a.set_actor_hidden_in_game(True)
    a.set_actor_enable_collision(False)
    baker._add_actor_tags(a, [key])
    a.set_editor_property('cast_shadow', row['shadow'])
    a.set_editor_property('box_color', ue.LinearColor(*linear(row['tint'])))
    a.refresh_part()
    a.set_actor_label(row['label'])
    a.set_folder_path(FOLDER)


def rgba(color):
    return [color.r, color.g, color.b, color.a]


def check_box(a, key, absent):
    # Also used by county verification. Allow authored colors, shadow changes
    # and resolved overrides, but keep the placement aligned with the walk plan.
    require(isinstance(a, ue.S47ConventPart) and list(map(str, a.tags)) == [key]
            and not a.get_editor_property('is_editor_only_actor') and not a.get_attach_parent_actor()
            and a.root_component.get_editor_property('mobility') == ue.ComponentMobility.MOVABLE
            and a.get_editor_property('hidden') and not a.get_actor_enable_collision()
            and all(map(math.isfinite, rgba(a.get_editor_property('box_color'))))
            and a.uses_mission_church() == (not absent), 'invalid church box ' + key)
    c = a.static_mesh_component
    pieces = a.get_components_by_class(ue.StaticMeshComponent)
    if absent:
        require(not c and not pieces, 'church box present with white church ' + key)
        return
    require(c and len(pieces) == 1 and c == pieces[0] and c.get_owner() == a and c.get_attach_parent() == a.root_component
            and c.static_mesh.get_path_name() == CUBE and not c.get_editor_property('is_editor_only')
            and c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game')
            and c.get_editor_property('receives_decals') and c.get_editor_property('mobility') == ue.ComponentMobility.MOVABLE
            and c.get_editor_property('cast_shadow') == a.get_editor_property('cast_shadow')
            and c.get_collision_object_type() == ue.CollisionChannel.ECC_WORLD_DYNAMIC
            and c.get_editor_property('body_instance').get_editor_property('collision_enabled') == ue.CollisionEnabled.QUERY_ONLY,
            'invalid church component ' + key)
    t = c.get_relative_transform()
    require(all(abs(getattr(t.translation, f)) <= .0001 and abs(getattr(t.rotation, f)) <= .0001
                and abs(getattr(t.scale3d, f)-1.) <= .0001 for f in 'xyz') and abs(abs(t.rotation.w)-1.) <= .0001, key)
    channels = [getattr(ue.CollisionChannel, n) for n in dir(ue.CollisionChannel) if n.isupper()]
    channels = [ch for ch in channels if 0 <= getattr(ch, 'value', -1) < 32]
    require(ue.CollisionChannel.ECC_VISIBILITY in channels and baker._use_channel() in channels
            and all(c.get_collision_response_to_channel(ch) == (ue.CollisionResponseType.ECR_BLOCK
                    if ch == ue.CollisionChannel.ECC_VISIBILITY else ue.CollisionResponseType.ECR_IGNORE)
                    for ch in channels), 'church response ' + key)
    mat, = c.get_materials()
    override = a.get_placement_material_path(0)
    require(mat and not any(a.get_placement_material_path(i) for i in range(1, len(a.get_editor_property('materials')))),
            'invalid material slots ' + key)
    if override:
        require(mat.get_path_name() == override, 'unresolved finish ' + key)
    else:
        require(isinstance(mat, ue.MaterialInstanceDynamic) and mat.get_outer() == c
                and mat.get_editor_property('parent').get_path_name() == town.WEB_LIT
                and math.dist(rgba(mat.get_vector_parameter_value('Color')), rgba(a.get_editor_property('box_color'))) < 2.e-6
                and abs(mat.get_scalar_parameter_value('Roughness') - .95) < 2.e-6, 'church MID ' + key)


def inspect(editor, prior_ok, old, rows, absent):
    rest, new = [], {}
    for a in editor.get_all_level_actors():
        if not any(str(t).casefold().startswith(PREFIX.casefold()) for t in a.tags):
            rest.append(a)
            continue
        key, = map(str, a.tags)
        require(key in rows and key not in new and a.get_level().get_outer().get_path_name() == town.MAP+'.Caliche_Town',
                'duplicate or foreign church box ' + key)
        row = rows[key]
        check_box(a, key, absent)
        require(a.get_actor_label() == row['label'] and str(a.get_folder_path()) == FOLDER
                and math.dist(town.pose(a), row['pose']) < .0001 and not a.get_editor_property('materials')
                and a.get_editor_property('cast_shadow') == row['shadow']
                and math.dist(rgba(a.get_editor_property('box_color')), linear(row['tint'])) < 2.e-6, key)
        new[key] = dict(guid=a.get_editor_property('actor_guid').to_string(), **row)
    require(new.keys() == rows.keys() and prior_ok(SimpleNamespace(get_all_level_actors=lambda:rest)),
            'changed prior actors or missing boxes')
    states = {**old, **new}
    require(len({s['guid'] for s in states.values()}) == 1035+len(rows), 'wrong count or duplicate GUID')
    return states


def main(args):
    cmd = ue.SystemLibrary.get_command_line()
    absent = args.mode == 'absent'
    verify = args.mode in ('verify','absent')
    require((verify or args.mode in ('dry-run','append'))
            and re.search(r'(?i)(?:^|\s)-run=pythonscript(?:\s|$)', cmd)
            and bool(re.search(r'(?i)(?:^|\s)-S47NoConvent(?:\s|$)', cmd)) == absent, 'wrong commandlet or variant')
    content = PROJECT/'Content'
    if getattr(args, 'production', False):
        require(not args.folder and not absent and town.MAP == '/Game/Signal47/Maps/Caliche_Town'
                and church.TARGET == content/'Signal47/Maps/Caliche_Town.umap', 'unexpected production target')
        target = church.TARGET
    else:
        require(args.folder and re.fullmatch(r'S47Church_[0-9a-f]{16}', args.folder), 'invalid trial folder')
        town.MAP = '/Game/Developers/' + args.folder + '/Caliche_Town'
        target = content / (town.MAP.removeprefix('/Game/') + '.umap')
    report = args.report
    require(report.suffix == '.json' and report.parent.is_dir() and report.resolve() == report
            and not report.is_relative_to(content) and (report.is_file() if verify else not os.path.lexists(report)),
            'unsafe report')
    expected = ORIGINAL
    rows = sources(args.snapshot)
    meta = dict(previous=REPORT, backup=ORIGINAL, snapshot=town.INVENTORY, level=town.MAP, manifest=rows, plan=church.PLAN)
    if verify:
        saved = json.loads(report.read_bytes())
        require(saved['mode'] == 'append' and saved['saved'] != ORIGINAL
                and all(saved[k] == v for k,v in meta.items()), 'wrong church report')
        expected = saved['saved']

    def guard():
        require(target.resolve() == target and args.backup.resolve() == args.backup
                and not args.backup.is_relative_to(content) and target.stat().st_nlink == args.backup.stat().st_nlink == 1
                and not args.backup.samefile(church.TARGET) and not args.backup.samefile(target)
                and (target == church.TARGET or (not target.samefile(church.TARGET) and digest(church.TARGET) == ORIGINAL))
                and digest(args.backup) == ORIGINAL and digest(target) == expected
                and digest(args.previous_report) == REPORT and digest(args.snapshot) == town.INVENTORY
                and digest(church.CONFIG) == church.PLAN, 'changed map or input')

    guard()
    prior_ok = prior(args, absent)
    old = church.pinned(args.previous_report, REPORT)['actors']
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
        inspect(editor, prior_ok, old, {}, False)
        for key, row in rows.items():
            add(editor, key, row)
    states = inspect(editor, prior_ok, old, rows, absent)
    guard()
    if verify:
        require(states == saved['actors'] and not files.get_dirty_map_packages(), 'changed after reload')
    else:
        with report.open('x', encoding='utf-8') as out:
            if args.mode == 'append':
                loaded()
                guard()
                require([p.get_name() for p in files.get_dirty_map_packages()] == [town.MAP]
                        and not files.get_dirty_content_packages() and levels.save_current_level()
                        and not files.get_dirty_map_packages(), 'save failed')
                expected = digest(target)
                require(expected != ORIGINAL and b'/Game/Licensed/CosmosConvent' not in target.read_bytes(),
                        'unchanged map or unexpected private reference')
                guard()
            json.dump(dict(meta, mode=args.mode, saved=expected, actors=states), out, allow_nan=False)
    ue.log(f'S47 Church {args.mode} PASS {len(states)} actors, 1035 preserved, 33 fixed boxes, {0 if absent else 33} models')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mode', required=True, choices=('dry-run', 'append', 'verify', 'absent'))
    dest = parser.add_mutually_exclusive_group(required=True)
    dest.add_argument('--folder')
    dest.add_argument('--production', action='store_true')
    for arg in ('snapshot', 'backup', 'previous-report', 'report'):
        parser.add_argument('--'+arg, required=True, type=Path)
    main(parser.parse_args())
