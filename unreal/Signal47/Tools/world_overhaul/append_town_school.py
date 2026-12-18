"""Append the 30 fixed schoolyard pieces. Use separate PythonScript processes.
First run -S47SchoolFixedAudit on the pre-school Town and keep the complete log.
A trial needs its own exact copy at /Game/Developers/S47School_<16 hex>/Caliche_Town.
"""
import argparse
import hashlib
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
import append_town_church as mission
from append_town_church import church, town, require, digest

ORIGINAL = 'd668aea0074d5a57e396717bc4dcf5234d6261a144df713784155cdb28cff55d'
REPORT = '93373c6af3d4fa41cb699c02de32180a12c9de1b7f7a0e46c7d22365775683da'
PREFIX = town.SCHOOL
# S47TownSites::SchoolYardGroup. No optional FDress replacement groups.
GROUPS = {2:'flagpole', 3:'path', **dict.fromkeys(range(4, 13), 'swings'),
          **dict.fromkeys(range(32, 44), 'fence'), **dict.fromkeys(range(50, 57), 'rack')}
KEYS = {f'{PREFIX}{name}_{i:03d}': i for i, name in GROUPS.items()}
# Walk plan in road UE cm (x,y), horizontal scale, primitive. Height is authored or seated.
PLAN = {
    2: (802300, 224500, 0.14, 0.14, 'Cylinder'),
    3: (801400, 224500, 16, 1.5, 'Cube'),
    4: (802800, 226400, 0.09, 0.09, 'Cylinder'),
    5: (802800, 227000, 0.09, 0.09, 'Cylinder'),
    6: (802800, 226700, 0.09, 6.2, 'Cube'),
    7: (802800, 226580.00000000003, 0.5, 0.22, 'Cube'),
    8: (802800, 226560, 0.03, 0.03, 'Cube'),
    9: (802800, 226600, 0.03, 0.03, 'Cube'),
    10: (802800, 226819.99999999997, 0.5, 0.22, 'Cube'),
    11: (802800, 226800, 0.03, 0.03, 'Cube'),
    12: (802800, 226840, 0.03, 0.03, 'Cube'),
    32: (802100, 227400, 0.06, 0.06, 'Cylinder'),
    33: (802400, 227400, 0.06, 0.06, 'Cylinder'),
    34: (802700, 227400, 0.06, 0.06, 'Cylinder'),
    35: (803000, 227400, 0.06, 0.06, 'Cylinder'),
    36: (803900, 227400, 0.06, 0.06, 'Cylinder'),
    37: (802650, 227400, 11, 0.04, 'Cube'),
    38: (803950, 227400, 5, 0.04, 'Cube'),
    39: (804200, 226200, 0.06, 0.06, 'Cylinder'),
    40: (804200, 227100, 0.06, 0.06, 'Cylinder'),
    41: (804200, 227400, 0.06, 0.06, 'Cylinder'),
    42: (804200, 226350, 0.04, 3, 'Cube'),
    43: (804200, 227150, 0.04, 5, 'Cube'),
    50: (802450, 224050, 0.04, 0.04, 'Cylinder'),
    51: (802450, 224100, 0.04, 0.04, 'Cylinder'),
    52: (802450, 224150, 0.04, 0.04, 'Cylinder'),
    53: (802450, 224200, 0.04, 0.04, 'Cylinder'),
    54: (802450, 224250, 0.04, 0.04, 'Cylinder'),
    55: (802450, 224300, 0.04, 0.04, 'Cylinder'),
    56: (802450, 224175, 0.04, 2.6, 'Cube'),
}


def check_plan(actor, key, offset_y=0.):
    require(0. <= offset_y <= 10., 'school shift outside 0..10 cm')
    x, y, w, d, primitive = PLAN[KEYS[key]]
    require(isinstance(actor, ue.StaticMeshActor) and not actor.get_attach_parent_actor()
            and not actor.get_editor_property('is_editor_only_actor') and not actor.get_editor_property('hidden')
            and actor.get_actor_enable_collision(), 'school actor ' + key)
    c = actor.static_mesh_component
    require(c and c == actor.root_component and c.static_mesh
            and c.static_mesh.get_path_name() == f'/Engine/BasicShapes/{primitive}.{primitive}'
            and c.get_editor_property('mobility') == ue.ComponentMobility.MOVABLE
            and c.get_collision_enabled() == ue.CollisionEnabled.QUERY_ONLY and c.get_material(0)
            and c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game'),
            'school component ' + key)
    px, py, z, pitch, yaw, roll, sx, sy, sz = town.pose(actor)
    require(math.hypot(px-x, py-(y+offset_y)) <= 1. and math.hypot(sx-w, sy-d) <= .001 and math.isfinite(z)
            and math.isfinite(sz) and sz > 0 and max(abs(pitch), abs(yaw), abs(roll)) <= .001,
            'outside school plan ' + key)
    for channel in (ue.CollisionChannel.ECC_VISIBILITY, town.baker._use_channel()):
        require(c.get_collision_response_to_channel(channel) == ue.CollisionResponseType.ECR_BLOCK,
                'school collision ' + key)


def sources(snapshot, log, directory):
    inventory = church.pinned(snapshot, town.INVENTORY)['StaticMeshes']
    data = log.read_bytes()
    lines = data.decode('utf-8').splitlines()
    # UE 5.8.4 -game on this machine logs the same missing Python toolsets at startup.
    # Accept only that exact set (also seen on the pre-migration school route), or a clean start.
    startup = [l.partition('LogPython: Error:')[2] for l in lines if 'LogPython: Error:' in l]
    if startup:
        require(hashlib.sha256('\n'.join(sorted(startup)).encode()).hexdigest()
                == 'f7bcfd8ac295ef52d700eb263e2a7dbc8a2b955375515cbc8565a7d251280ac9',
                'unexpected UE Python error in school audit')
        ue.log('S47 School: audited UE 5.8.4 startup toolset errors match the previous 58 lines')
    require(lines and 'Log file closed' in lines[-1] and sum('Log file closed' in s for s in lines) == 1
            and sum('S47 school: 0/30 fixed yard parts bound' in s for s in lines) == 1
            and any('S47: school MPC_Web NativeLighting=1' in s for s in lines)
            and sum('Bringing World /Game/Signal47/Maps/CalicheCounty_Main.CalicheCounty_Main up for play' in s
                    for s in lines) == 1
            and sum('S47: school walk test: PASS, 65 of 65 steps' in s for s in lines) == 1
            and not any(('Error:' in s and 'LogPython: Error:' not in s)
                        or 'Fatal error' in s or 'school walk test: FAIL' in s for s in lines), 'invalid unbound audit')
    rows = {}
    for line in lines:
        if 'S47_SCHOOL_FIXED' not in line:
            continue
        match = re.fullmatch(r' key=(\S+) hex=([a-f0-9]{6}) rgb=([0-9.,]+) bound=0',
                             line.partition('S47_SCHOOL_FIXED')[2].rstrip())
        require(match, 'invalid school row ' + line)
        key, tint, channels = match.groups()
        require(key in KEYS and key not in rows, key)
        i = KEYS[key]
        name = f'S47TempSite_school_{i}'
        row, = [r for r in inventory if r['ComponentName'] == name]
        rgb = list(map(float, channels.split(',')))
        expected = {2:'8b8e8a', 3:'a9a498', 7:'2a2a2a', 10:'2a2a2a'}.get(i, '9a9d99')
        require(tint == expected and math.dist(rgb, mission.linear(tint)[:3]) < 2.e-6, 'school colour ' + key)
        frame = tuple(row[k][a] for k in ('Location','Scale3D') for a in 'xy')
        shape = PLAN[i][-1]
        require(frame == PLAN[i][:4] and not any(row['Rotation'].values()) and row['Scale3D']['z'] > 0
                and row['SourceOwner'] == 'S47Web_0:S47TownSites' and row['Category'] == 'TownSites'
                and row['StaticMesh'] == f'/Engine/BasicShapes/{shape}.{shape}' and row['Area'] == 'Town'
                and row['bVisible'] and row['CastShadow'] and row['ReceivesDecals']
                and not row['IsHISM'] and not row['bTransientMesh'] and row['CollisionProfile'] == 'Custom'
                and row['CollisionEnabled'] == 'QueryOnly' and row['VisibilityResponse'] == 'Block'
                and row['MaterialOverrides'] == [dict(SlotIndex=0, MaterialPath=town.WEB_LIT)], key)
        mi = 'MI_SchoolYard_' + tint
        rows[key] = dict(row, DynamicRoleTag=key, ComponentName=f'School - {GROUPS[i]} {i:03d}', rgb=rgb,
                         MaterialOverrides=[dict(SlotIndex=0, MaterialPath=f'{directory}/{mi}.{mi}')])
    require(len(rows) == len(PLAN) == 30 and rows.keys() == KEYS.keys(), 'incomplete school audit')
    return rows


def prior(args):
    saved = church.pinned(args.previous_report, REPORT)
    boxes = mission.sources(args.snapshot)
    require(saved['saved'] == ORIGINAL and saved['manifest'] == boxes and len(saved['actors']) == 1068,
            'wrong church report')
    mesa_report = args.previous_report.parents[2]/'mesa/production/actual1.json'
    before = mission.prior(SimpleNamespace(snapshot=args.snapshot, previous_report=mesa_report), False)
    mesa = church.pinned(mesa_report, mission.REPORT)['actors']
    def inspect(editor, rows):
        previous, school = [], []
        for a in editor.get_all_level_actors():
            tags = list(map(str, a.tags))
            keys = [k for k in tags if k.casefold().startswith(PREFIX.casefold())]
            if not keys:
                previous.append(a)
                if town.SENTINEL in tags:
                    school.append(a)
                continue
            key, = keys
            require(key in rows and a.get_level().get_outer().get_path_name() == town.MAP+'.Caliche_Town'
                    and a.get_actor_label() == rows[key]['ComponentName'], 'unexpected school actor ' + key)
            check_plan(a, key)
            school.append(a)
        old = mission.inspect(SimpleNamespace(get_all_level_actors=lambda: previous), before, mesa, boxes, False)
        require(old == saved['actors'], 'Town differs from verified church pass')
        new = town.inspect_level(SimpleNamespace(get_all_level_actors=lambda: school), rows, {}, rows)
        require(new.pop(town.SENTINEL) == old[town.SENTINEL], 'sentinel changed')
        states = {**old, **new}
        require(len({s['guid'] for s in states.values()}) == 1068+len(rows), 'duplicate GUID or missing actor')
        return states
    return inspect


def main(args):
    cmd = ue.SystemLibrary.get_command_line()
    require(args.mode in ('dry-run', 'append', 'verify')
            and re.search(r'(?i)(?:^|\s)-run=pythonscript(?:\s|$)', cmd), 'PythonScript commandlet required')
    content = PROJECT/'Content'
    if args.production:
        require(not args.folder and town.MAP == '/Game/Signal47/Maps/Caliche_Town'
                and church.TARGET == content/'Signal47/Maps/Caliche_Town.umap', 'wrong target')
        directory = '/Game/Signal47/Baked/Town/SchoolYard'
    else:
        require(args.folder and re.fullmatch('S47School_[0-9a-f]{16}', args.folder), 'invalid trial folder')
        town.MAP = '/Game/Developers/' + args.folder + '/Caliche_Town'
        directory = '/Game/Developers/' + args.folder + '/SchoolYard'
    target = content / (town.MAP.removeprefix('/Game/') + '.umap')
    folder = content / directory.removeprefix('/Game/')
    verify = args.mode == 'verify'
    report = args.report
    require(report.suffix == '.json' and report.parent.is_dir() and report.resolve() == report
            and not report.is_relative_to(content) and (report.is_file() if verify else not os.path.lexists(report)),
            'unsafe report')
    expected = ORIGINAL
    audit = digest(args.audit)
    rows = sources(args.snapshot, args.audit, directory)
    meta = dict(previous=REPORT, backup=ORIGINAL, snapshot=town.INVENTORY, level=town.MAP, audit=audit)
    if verify:
        saved = json.loads(report.read_bytes())
        require(saved['mode'] == 'append' and saved['saved'] != ORIGINAL
                and all(saved[k] == v for k,v in meta.items()), 'wrong school report')
        expected = saved['saved']

    def guard():
        require(target.resolve() == target and folder.resolve() == folder and args.backup.resolve() == args.backup
                and not args.backup.is_relative_to(content) and target.stat().st_nlink == args.backup.stat().st_nlink == 1
                and not args.backup.samefile(church.TARGET) and not args.backup.samefile(target)
                and (target == church.TARGET or (not target.samefile(church.TARGET) and digest(church.TARGET) == ORIGINAL))
                and digest(args.backup) == ORIGINAL and digest(target) == expected and digest(args.audit) == audit
                and digest(args.previous_report) == REPORT and digest(args.snapshot) == town.INVENTORY,
                'changed map or input')

    guard()
    inspect = prior(args)
    files = ue.EditorLoadingAndSavingUtils
    levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
    editor = ue.get_editor_subsystem(ue.EditorActorSubsystem)
    require(not files.get_dirty_map_packages() and not files.get_dirty_content_packages()
            and levels.load_level('/Engine/Maps/Entry') and levels.load_level(town.MAP)
            and not files.get_dirty_map_packages(), 'dirty maps or load failed')

    def loaded():
        world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
        require(world and world.get_outer().get_name() == town.MAP, 'wrong world')

    loaded()
    town.check_native_lighting()
    if verify:
        require(inspect(editor, rows) == saved['actors'] and not files.get_dirty_map_packages(), 'reload changed')
        guard()
    else:
        states = inspect(editor, {})
        for mesh in {r['StaticMesh'] for r in rows.values()}:
            asset = ue.load_asset(mesh)
            require(isinstance(asset, ue.StaticMesh) and asset.get_path_name() == mesh, mesh)
        guard()
        pending = town.cemetery_instances(content, rows, args.mode == 'append', directory)
        if args.mode == 'append':
            palette = {mi.get_path_name(): mi for mi in pending}
            require(len(palette) == 4, 'unexpected school palette')
            for key, entry in rows.items():
                town.append_site(editor, key, entry, palette)
            states = inspect(editor, rows)
        guard()
        with report.open('x', encoding='utf-8') as out:
            if args.mode == 'append':
                loaded()
                require([p.get_name() for p in files.get_dirty_map_packages()] == [town.MAP], 'unexpected map changes')
                for mi in pending:
                    dest = folder / (mi.get_name() + '.uasset')
                    guard()
                    require(not os.path.lexists(dest)
                            and ue.EditorAssetLibrary.save_loaded_asset(mi, only_if_is_dirty=False), f'cannot save {dest}')
                loaded()
                guard()
                require(not files.get_dirty_content_packages() and levels.save_current_level()
                        and not files.get_dirty_map_packages(), 'save failed')
                expected = digest(target)
                require(expected != ORIGINAL and b'/Game/Licensed/CosmosPlayground' not in target.read_bytes(),
                        'unchanged map or private dependency')
                guard()
            json.dump(dict(meta, mode=args.mode, saved=expected, actors=states), out, allow_nan=False)
    ue.log(f'S47 School {args.mode} PASS {1068 if args.mode == "dry-run" else 1098} actors, 1068 preserved, 30 planned')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mode', required=True, choices=('dry-run', 'append', 'verify'))
    dest = parser.add_mutually_exclusive_group(required=True)
    dest.add_argument('--folder')
    dest.add_argument('--production', action='store_true')
    for arg in ('snapshot', 'backup', 'previous-report', 'report', 'audit'):
        parser.add_argument('--'+arg, required=True, type=Path)
    main(parser.parse_args())
