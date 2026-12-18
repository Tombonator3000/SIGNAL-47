"""Read-only UE commandlet check of freshly baked map collision against one or more snapshots.

Run via q.py with an isolated UserDir and -run=pythonscript
-script="/absolute/path/verify_baked_collision.py <snapshot.json> [<snapshot.json> ...]".
Use --building cinema (or another plan id) with one Caliche_Town snapshot.
This is a focused check of the generated baseline, not a route or a manual-edit test.
"""
import argparse
import json
from pathlib import Path
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bake_sublevel as baker


def verify(path, building):
    data = json.loads(path.read_text(encoding='utf-8'))
    level = data['Sublevel']
    if level not in baker.CANONICAL_SUBLEVELS or (building and level != 'Caliche_Town'):
        raise ValueError(f'Invalid map or building filter for {level}')
    town = level == 'Caliche_Town'
    expected = {}
    used = set()
    for entry in data['StaticMeshes']:
        if town:
            key = entry.get('DynamicRoleTag', '')
            if not key.startswith('S47TownPart.'):
                raise ValueError('Use the bound Town snapshot, not the unfiltered inventory')
            if building and not key.startswith(f'S47TownPart.{building}.'):
                continue
        else:
            key = baker._unique_label(entry.get('ComponentName') or entry.get('ActorLabel') or 'BakedMesh', used)
        if key in expected:
            raise ValueError(f'Duplicate snapshot identity {key}')
        expected[key] = entry
    if not expected:
        raise ValueError(f'Empty selection for {level} {building}')
    editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if not editor.load_level('/Game/Signal47/Maps/' + level):
        raise RuntimeError(f'Cannot load {level}')
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    # UE exports project trace channels under their configured names (S47Use).
    channels = [getattr(unreal.CollisionChannel, 'ECC_' + name) for name in
                ('VISIBILITY', 'PAWN', 'CAMERA', 'WORLD_STATIC', 'WORLD_DYNAMIC')]
    use = baker._use_channel()
    channels.append(use)
    seen = set()
    errors = []
    sentinel = 0
    for actor in actors:
        tags = list(map(str, actor.tags))
        sentinel += int('S47Baked.' + level in tags)
        if not str(actor.get_folder_path()).startswith('Baked/'):
            continue
        for comp in actor.get_components_by_class(unreal.StaticMeshComponent):
            keys = [tag for tag in tags if tag.startswith('S47TownPart.')] if town else [actor.get_actor_label()]
            if len(keys) != 1:
                errors.append(f'Invalid identity on {actor.get_actor_label()}')
                continue
            key = keys[0]
            if building and not key.startswith(f'S47TownPart.{building}.'):
                continue
            if key in seen or key not in expected:
                errors.append(f'Unexpected or duplicate component {key}')
                continue
            seen.add(key)
            entry = expected[key]
            if not comp.static_mesh or comp.static_mesh.get_path_name() != entry['StaticMesh']:
                errors.append(f'{key} mesh')
            instanced = isinstance(comp, unreal.HierarchicalInstancedStaticMeshComponent)
            if instanced != entry['IsHISM'] or (instanced and comp.get_instance_count() != len(entry['Instances'])):
                errors.append(f'{key} instancing')
            block = (entry['Category'] not in baker.FOLIAGE_CATEGORIES and
                     entry['CollisionEnabled'] != 'NoCollision' and entry['VisibilityResponse'] == 'Block')
            mode = unreal.CollisionEnabled.QUERY_ONLY if block else unreal.CollisionEnabled.NO_COLLISION
            if comp.get_collision_enabled() != mode:
                errors.append(f'{key} expected {mode}, got {comp.get_collision_enabled()}')
            for channel in channels:
                response = unreal.CollisionResponseType
                stops_use = key in baker.TOWN_USE_MODELS and channel == use
                want = response.ECR_BLOCK if block and (channel == unreal.CollisionChannel.ECC_VISIBILITY or stops_use) else response.ECR_IGNORE
                if comp.get_collision_response_to_channel(channel) != want:
                    errors.append(f'{key} {channel}')
    errors.extend('Missing ' + k for k in sorted(expected.keys() - seen))
    if sentinel != 1:
        errors.append(f'Expected one sentinel, found {sentinel}')
    if errors:
        raise RuntimeError(f'{level} {len(errors)} errors, first 10: {errors[:10]}')
    unreal.log(f'S47 collision quick PASS {level} {building or "all"} {len(seen)} components')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('snapshots', nargs='+', type=Path)
    parser.add_argument('--building')
    args = parser.parse_args()
    if args.building is not None and (not args.building.strip() or len(args.snapshots) != 1):
        parser.error('--building needs a plan id and one Town snapshot')
    for snapshot in args.snapshots:
        verify(snapshot, args.building)
