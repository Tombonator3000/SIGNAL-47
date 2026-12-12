"""One additive Caliche_Town migration. Use separate dry-run and append reports.
Run verify in a fresh UE Python commandlet with the append report and original backup.
"""
import argparse
import hashlib
import json
import math
import re
from pathlib import Path
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bake_sublevel as baker

MAP = '/Game/Signal47/Maps/Caliche_Town'
SENTINEL = 'S47Baked.Caliche_Town'
# Bound to the reviewed 12 December exports, never another inventory or plan.
BASE = '19c23b1fa4d6649905237fded5e70fc6b6106cdf7423acf3abecd42e9c42fd48'
INVENTORY = 'a887c8701058876a0864f1756569450d0bc8bf85f0328f8047469a00eef948e5'


def require(ok, message):
    if not ok:
        raise RuntimeError(message)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def sources(args):
    require(digest(args.baseline) == BASE and digest(args.inventory) == INVENTORY, 'Wrong source exports')
    base = json.loads(args.baseline.read_bytes())
    parts = {m['DynamicRoleTag']: m for m in base['StaticMeshes']}
    anchors = {a['Tags'][0]: sorted(a['Tags']) for a in base['Anchors']}
    require(len(parts) == 71 and len(anchors) == 12, 'Invalid baseline')
    inventory = json.loads(args.inventory.read_bytes())['StaticMeshes']
    sites = {}
    for site in ('school', 'grange'):
        entry, = [m for m in inventory if m['ComponentName'] == f'S47Site_{site}_Model']
        key = f'S47TownPart.{site}.Model'
        sites[key] = dict(entry, DynamicRoleTag=key)
    if args.diner_log:
        sites.update(diner_parts(args.diner_log, inventory))
    return parts, anchors, sites


# SHA-256 of the reviewed index-to-plan-id pairs in the diagnostic run.
DINER_KEYS = 'f44bc440fd753527b2ea2710816e79714c91c5464b6e99bfe84e7d13b9677df5'


def diner_parts(log, inventory):
    # Pair by the builder's index only after checking shape, placement, size and material.
    meshes = [m for m in inventory if m['ComponentName'].startswith('MesaDinerV2_Dress')]
    lookup = {m['ComponentName']: m for m in meshes}
    require(len(lookup) == len(meshes) == 366, 'Wrong diner inventory')
    result = {}
    pairs = []
    seen = set()
    for line in log.read_text(errors='replace').splitlines():
        if 'LogS47MesaDinerV2: Display: S47_DINER_DRESS ' not in line:
            continue
        fields = dict(x.split('=', 1) for x in line.split('S47_DINER_DRESS ', 1)[1].split())
        key = fields['key']
        require(re.fullmatch(r'S47TownPart[.]diner[.][a-zA-Z0-9_:.+-]+', key) and key.casefold() not in seen,
                f'Invalid or duplicate key {key}')
        seen.add(key.casefold())
        pairs.append((int(fields['index']), key))
        name = f"MesaDinerV2_Dress{int(fields['index']):03d}_0"
        m = lookup.pop(name)
        require(fields['claimed'] == '0' and m['StaticMesh'] == fields['mesh']
                and m['MaterialOverrides'] == [{'SlotIndex': 0, 'MaterialPath': fields['material']}]
                and m['CollisionEnabled'] == 'NoCollision' and m['bVisible'] and not m['IsHISM']
                and not m['bTransientMesh'] and 'Glow' not in fields['material'], f'Not passive {name}')
        for field, vector in [('xyz', 'Location'), ('scale', 'Scale3D')]:
            require(math.dist([m[vector][axis] for axis in 'xyz'], list(map(float, fields[field].split(',')))) < .00001,
                    f'{key} {vector} changed')
        require(all(abs(v) < .001 for v in m['Rotation'].values()), f'Unexpected rotation {key}')
        result[key] = dict(m, DynamicRoleTag=key, ComponentName='Diner_' + key.split('.', 2)[2].replace(':', '_'))
    require(len(result) == 207, f'Expected 207 fixed diner parts, found {len(result)}')
    actual = hashlib.sha256(json.dumps(sorted(pairs)).encode()).hexdigest()
    require(actual == DINER_KEYS, f'Unreviewed diner keys {actual}')
    return result


def pose(actor):
    return [round(getattr(value, field), 5)
            for value, fields in ((actor.get_actor_location(), 'xyz'),
                                  (actor.get_actor_rotation(), ('pitch', 'yaw', 'roll')),
                                  (actor.get_actor_scale3d(), 'xyz'))
            for field in fields]


def inspect_level(editor, parts, anchors, sites):
    use = baker._use_channel()
    channels = [unreal.CollisionChannel.ECC_VISIBILITY, use, unreal.CollisionChannel.ECC_PAWN,
                unreal.CollisionChannel.ECC_CAMERA, unreal.CollisionChannel.ECC_WORLD_STATIC,
                unreal.CollisionChannel.ECC_WORLD_DYNAMIC]
    expected = set(parts) | set(anchors) | {SENTINEL}
    states = {}
    for actor in editor.get_all_level_actors():
        tags = sorted(map(str, actor.tags))
        keys = [t for t in tags if t.startswith(('S47TownPart.', 'S47Anchor.town.', 'S47Baked.'))]
        if not keys:
            require(not isinstance(actor, unreal.StaticMeshActor)
                    and not any(t.startswith('S47Anchor.') for t in tags), f'Unbound {actor.get_name()}')
            continue
        key, = keys
        require(key in expected and key not in states, f'Unexpected or duplicate {key}')
        guid = actor.get_editor_property('actor_guid').to_string()
        state = dict(guid=guid, tags=tags, pose=pose(actor), folder=str(actor.get_folder_path()),
                     label=actor.get_actor_label())
        states[key] = state
        if key in anchors:
            require(tags == anchors[key], f'Anchor metadata changed {key}')
        if key not in parts:
            continue
        entry = parts[key]
        comp = actor.static_mesh_component
        require(comp.static_mesh and comp.static_mesh.get_path_name() == entry['StaticMesh'], f'Mesh {key}')
        materials = [m.get_path_name() if m else None for m in comp.get_materials()]
        responses = [comp.get_collision_response_to_channel(c).value for c in channels]
        state.update(materials=materials, mode=comp.get_collision_enabled().value, responses=responses)
        if key in sites:
            target = [entry[k][f] for k, fields in (('Location', 'xyz'), ('Rotation', ('pitch', 'yaw', 'roll')),
                                                    ('Scale3D', 'xyz')) for f in fields]
            require(all(abs(a - b) < .001 for a, b in zip(state['pose'], target)), f'Transform {key}')
            require(state['folder'] == 'Baked/Town/' + key.split('.')[1], f'Folder {key}')
            require(all(materials[m['SlotIndex']] == m['MaterialPath'] for m in entry['MaterialOverrides']),
                    f'Materials {key}')
            diner = key.startswith('S47TownPart.diner.')
            mode = unreal.CollisionEnabled.NO_COLLISION if diner else unreal.CollisionEnabled.QUERY_ONLY
            wanted = [unreal.CollisionResponseType.ECR_IGNORE.value] * 6
            if not diner:
                wanted[:2] = [unreal.CollisionResponseType.ECR_BLOCK.value] * 2
            require(comp.get_collision_enabled() == mode and responses == wanted, f'Collision {key}')
            require(comp.get_editor_property('visible') and not comp.get_editor_property('hidden_in_game')
                    and comp.get_editor_property('cast_shadow') == entry['CastShadow']
                    and comp.get_editor_property('receives_decals') == entry['ReceivesDecals'], f'Flags {key}')
    require(states.keys() == expected, f'Missing actors {expected - states.keys()}')
    require(len({s['guid'] for s in states.values()}) == len(states), 'Duplicate GUID')
    return states


def append_site(editor, key, entry):
    actor = editor.spawn_actor_from_class(unreal.StaticMeshActor, baker._ue_vec(entry['Location']),
                                          baker._ue_rot(entry['Rotation']))
    comp = actor.static_mesh_component
    comp.set_mobility(unreal.ComponentMobility.STATIC)
    comp.set_static_mesh(unreal.load_asset(entry['StaticMesh']))
    for slot in entry['MaterialOverrides']:
        comp.set_material(slot['SlotIndex'], unreal.load_asset(slot['MaterialPath']))
    comp.set_cast_shadow(entry['CastShadow'])
    comp.set_receives_decals(entry['ReceivesDecals'])
    baker._apply_walker_collision(comp, entry)
    actor.set_actor_scale3d(baker._ue_vec(entry['Scale3D']))
    baker._add_actor_tags(actor, [key])
    actor.set_actor_label(entry['ComponentName'])
    actor.set_folder_path('Baked/Town/' + key.split('.')[1])


def main(args):
    parts, anchors, sites = sources(args)
    content = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()))
    package = content / 'Signal47/Maps/Caliche_Town.umap'
    require(not package.is_symlink() and not args.backup.samefile(package), 'Require independent backup')
    before = digest(args.backup)
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    require(levels.load_level('/Engine/Maps/Entry') and levels.load_level(MAP), 'Cannot reopen Town')
    if args.mode == 'verify':
        report = json.loads(args.report.read_bytes())
        require(report['mode'] == 'append' and report['backup'] == before, 'Wrong append report')
        current = inspect_level(editor, {**parts, **sites}, anchors, sites)
        require(current == report['actors'], 'Actor state changed after reload')
    else:
        require(before == digest(package), 'Backup does not match the current map')
        require(not args.report.exists(), 'Use a new report path')
        current = inspect_level(editor, parts, anchors, sites)
        for entry in sites.values():
            for path in [entry['StaticMesh']] + [m['MaterialPath'] for m in entry['MaterialOverrides']]:
                require(unreal.load_asset(path) is not None, f'Missing {path}')
        if args.mode == 'append':
            for key, entry in sites.items():
                append_site(editor, key, entry)
            updated = inspect_level(editor, {**parts, **sites}, anchors, sites)
            require(all(updated[k] == v for k, v in current.items()), 'Existing actors changed')
            current = updated
        with args.report.open('x', encoding='utf-8') as output:
            json.dump(dict(mode=args.mode, backup=before, actors=current), output, allow_nan=False)
        if args.mode == 'append':
            require(digest(package) == digest(args.backup) == before, 'Concurrent map or backup edit')
            require(levels.save_current_level(), 'Town save failed')
    unreal.log(f'S47 Town sites {args.mode} PASS {len(current)} actors including 12 anchors and one sentinel')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('inventory', 'baseline', 'backup', 'report'):
        parser.add_argument('--' + arg, required=True, type=Path)
    parser.add_argument('--diner-log', type=Path)
    parser.add_argument('--mode', required=True, choices=('dry-run', 'append', 'verify'))
    main(parser.parse_args())
