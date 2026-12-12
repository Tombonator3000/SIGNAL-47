"""Add the 96 non-interactive RecordsRoom storage models after the verified SARO wear pass."""
import argparse
from collections import Counter
import hashlib
import json
import math
import os
from pathlib import Path
import re
import sys

import unreal

TOOLS = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS))
import append_saro_decals as wear
import bake_sublevel as baker

ORIGINAL = 'e22f8b6ae9964f4c6724db3a3b7898efdabe78e527e08def9e030ae61c8c3a3f'
WEAR_REPORT = 'a944485e3ebdfee645051630ba93c2392d32f8fa961e6e8b098b74cd1b781cd7'
PREFIX = 'S47SaroPart.records.'
GROUPS = {'shelf': 60, 'cabinet': 6, 'bay2': 17, 'bookcase': 13}


def require(ok, detail):
    if not ok:
        raise RuntimeError('SARO records: ' + detail)


def sources(snapshot):
    # Sequence numbers vary with retries. Only the suffix maps to Place()'s Name.
    raw = snapshot.read_bytes()
    require(hashlib.sha256(raw).hexdigest() == wear.INVENTORY, 'wrong SARO export')
    chosen = {}
    for row in json.loads(raw)['StaticMeshes']:
        m = re.fullmatch(r'S47Records_[0-9]+_((shelf|cabinet|bay2|bookcase)[a-zA-Z0-9_]*)', row['ComponentName'])
        if not m or row['StaticMesh'] == '/Engine/BasicShapes/Plane.Plane':
            continue  # Label() needs a runtime atlas cell. No labels, lamps, desk, threshold or sight boxes.
        name, group = m.groups()
        key = PREFIX + name
        slot, = row['MaterialOverrides']
        require(row['Area'] == 'SARO' and row['Category'] == 'Annex' and row['SourceOwner'] == 'S47Web_0:SARO'
                and row['StaticMesh'].startswith('/Game/RecordsRoom/SM_Rec_')
                and slot['SlotIndex'] == 0 and slot['MaterialPath'].startswith('/Game/RecordsRoom/Materials/M_Rec_')
                and row['CollisionEnabled'] == 'NoCollision' and row['VisibilityResponse'] == 'Ignore'
                and row['bVisible'] and row['CastShadow'] and not row['bTransientMesh'] and not row['IsHISM']
                and all(x == 1 for x in row['Scale3D'].values()) and key not in chosen, key)
        chosen[key] = dict(row, group=group, label='Records_' + name, material=slot['MaterialPath'], materials=[slot['MaterialPath']],
                           folder='Baked/SARO/Records/' + group.capitalize())
    require(Counter(e['group'] for e in chosen.values()) == GROUPS and len({k.casefold() for k in chosen}) == 96
            and len({e['StaticMesh'] for e in chosen.values()}) == 19
            and len({e['material'] for e in chosen.values()}) == 6, 'unexpected selection')
    return chosen


def meshes(rows):
    result = {}
    for row in rows.values():
        path = row['StaticMesh']
        if path not in result:
            result[path] = unreal.load_asset(path)
        obj = result[path]
        # Place() uses the mesh defaults. Never force a stale slot override onto a revised mesh.
        require(isinstance(obj, unreal.StaticMesh) and obj.get_path_name() == path
                and len(obj.get_editor_property('static_materials')) == 1 and obj.get_material(0)
                and obj.get_material(0).get_path_name() == row['material'], 'default material mismatch ' + path)
    return result


def add(editor, key, row, mesh):
    a = editor.spawn_actor_from_class(unreal.StaticMeshActor, wear.vec(row['Location']), unreal.Rotator(**row['Rotation']))
    a.set_actor_hidden_in_game(True)
    c = a.static_mesh_component
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_editor_property('can_ever_affect_navigation', False)
    c.set_editor_property('generate_overlap_events', False)
    c.set_static_mesh(mesh)
    c.set_cast_shadow(True)
    # Older snapshot predates ReceivesDecals. Place() inherits UPrimitiveComponent's true default.
    c.set_receives_decals(True)
    baker._apply_walker_collision(c, row)
    a.set_editor_property('tags', [unreal.Name(key)])
    a.set_actor_label(row['label'])
    a.set_folder_path(row['folder'])


class ExistingActors:
    """Pass only the original actors to the wear verifier, without changing its fixed 316-actor contract."""
    def __init__(self):
        self.original = []

    def get_all_level_actors(self):
        return self.original


def inspect_parts(editor, previous, rows, prefix, inspect_previous):
    existing, new = ExistingActors(), {}
    channels = [unreal.CollisionChannel.ECC_VISIBILITY, baker._use_channel(), unreal.CollisionChannel.ECC_PAWN,
                unreal.CollisionChannel.ECC_CAMERA, unreal.CollisionChannel.ECC_WORLD_STATIC,
                unreal.CollisionChannel.ECC_WORLD_DYNAMIC]
    for a in editor.get_all_level_actors():
        tags = list(map(str, a.tags))
        if not any(t.startswith(prefix) for t in tags):
            existing.original.append(a)
            continue
        key, = tags
        require(key in rows and key not in new and isinstance(a, unreal.StaticMeshActor)
                and a.get_level().get_outer().get_path_name() == wear.MAP + '.SARO_Observatory', key)
        row, c, pose = rows[key], a.static_mesh_component, wear.pose(a)
        require(a.get_actor_label() == row['label'] and str(a.get_folder_path()) == row['folder']
                and a.get_editor_property('hidden') and c.get_editor_property('visible')
                and not c.get_editor_property('hidden_in_game') and c.get_editor_property('cast_shadow')
                and c.get_editor_property('receives_decals') and not c.get_editor_property('generate_overlap_events')
                and not c.get_editor_property('can_ever_affect_navigation')
                and c.get_editor_property('mobility') == unreal.ComponentMobility.MOVABLE
                and c.get_collision_enabled() == unreal.CollisionEnabled.NO_COLLISION
                and all(c.get_collision_response_to_channel(ch) == unreal.CollisionResponseType.ECR_IGNORE for ch in channels)
                and c.static_mesh.get_path_name() == row['StaticMesh'] and not c.get_editor_property('override_materials')
                and [m.get_path_name() for m in c.get_materials()] == row['materials'], 'flags or materials ' + key)
        require(math.dist(pose[:3], [row['Location'][f] for f in 'xyz']) < .001 and pose[6:] == [1., 1., 1.]
                and all(abs(math.remainder(x - row['Rotation'][f], 360.)) < .001
                        for x, f in zip(pose[3:6], ('pitch', 'yaw', 'roll'))), 'transform ' + key)
        new[key] = dict(guid=a.get_editor_property('actor_guid').to_string(), pose=pose,
                        mesh=row['StaticMesh'], label=row['label'], folder=row['folder'])
        if 'material' in row:
            new[key]['material'] = row['material']
        else:
            new[key]['materials'] = row['materials']
    require(inspect_previous(existing) == previous and new.keys() == rows.keys(), 'changed original or missing new actor')
    actors = {**previous, **new}
    require(len({v['guid'] for v in actors.values()}) == len(actors), 'duplicate GUID')
    return actors


def inspect(editor, decals, previous, rows):
    return inspect_parts(editor, previous, rows, PREFIX, lambda old: wear.inspect(old, decals))


def main(args):
    run_pass(args, ORIGINAL, WEAR_REPORT, 316, 'records', sources, meshes,
             lambda snapshot, old: lambda actors: wear.inspect(actors, wear.sources(snapshot)), PREFIX)


def run_pass(args, original, prior_hash, prior_count, name, select, load, prior, prefix):
    require(re.search(r'(?i)(?:^|\s)-run=pythonscript(?:\s|$)', unreal.SystemLibrary.get_command_line()),
            'isolated PythonScript commandlet required')
    target = wear.TARGET
    require(args.mode in ('dry-run', 'append', 'verify')
            and Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir())).resolve() == wear.CONTENT
            and not target.is_symlink() and not args.backup.is_symlink() and not args.backup.samefile(target)
            and wear.digest(args.backup) == original, 'project or independent backup mismatch')
    raw = args.previous_report.read_bytes()
    require(hashlib.sha256(raw).hexdigest() == prior_hash, 'wrong previous report')
    old = json.loads(raw)
    require(old['mode'] == 'append' and old['saved'] == original and old['snapshot'] == wear.INVENTORY
            and len(old['actors']) == prior_count, 'unverified previous pass')
    verify = args.mode == 'verify'
    if verify:
        report = json.loads(args.report.read_bytes())
        require(report['mode'] == 'append' and report['backup'] == original and report['previous'] == prior_hash
                and report['snapshot'] == wear.INVENTORY and report['saved'] == wear.digest(target), 'wrong append report')
    else:
        require(args.report.suffix == '.json' and not os.path.lexists(args.report)
                and args.report.parent.is_dir() and wear.digest(target) == original, 'report exists or map changed')
    rows = select(args.snapshot)
    assets = load(rows)
    previous = prior(args.snapshot, old['actors'])
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    require(not unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages()
            and levels.load_level('/Engine/Maps/Entry') and levels.load_level(wear.MAP), 'dirty maps or failed load')
    if not verify:
        inspect_parts(editor, old['actors'], {}, prefix, previous)
        for key, row in rows.items():
            add(editor, key, row, assets[row['StaticMesh']])
    actors = inspect_parts(editor, old['actors'], rows, prefix, previous)
    if verify:
        require(actors == report['actors'], 'changed after reopening')
    else:
        with args.report.open('x', encoding='utf-8') as output:
            require(wear.digest(target) == wear.digest(args.backup) == original, 'concurrent edit')
            if args.mode == 'append':
                require(levels.save_current_level(), 'save failed')
            json.dump(dict(mode=args.mode, actors=actors, backup=original, previous=prior_hash,
                           snapshot=wear.INVENTORY, saved=wear.digest(target)), output, allow_nan=False)
    kind = "storage models" if name == "records" else "models"
    unreal.log(f'S47 SARO {name} {args.mode} PASS {len(actors)} actors, {prior_count} preserved, {len(rows)} {kind}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mode', required=True, choices=('dry-run', 'append', 'verify'))
    for arg in ('snapshot', 'backup', 'previous-report', 'report'):
        parser.add_argument('--' + arg, required=True, type=Path)
    main(parser.parse_args())
