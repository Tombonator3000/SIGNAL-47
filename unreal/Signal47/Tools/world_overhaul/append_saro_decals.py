"""One additive SARO pass, in separate UE PythonScript commandlets for dry-run, append and verify."""
import argparse
from collections import Counter
import hashlib
import json
import math
import os
from pathlib import Path
import re

import unreal

CONTENT = Path(__file__).resolve().parents[2] / 'Content'
MAP = '/Game/Signal47/Maps/SARO_Observatory'
TARGET = CONTENT / 'Signal47/Maps/SARO_Observatory.umap'
ORIGINAL = 'f71204a08ad3bdfd3ab66159472f62a8661c702b4e88af5b1bba4dc73a786979'
INVENTORY = 'c99e0482c8dad84ee51fa159e2cbbda0945d77fb18ff034cb92288d8ef1f01bf'
SENTINEL = 'S47Baked.SARO_Observatory'
PREFIX = 'S47SaroDecal.'
# Neither C++ builder overrides UDecalComponent's zero SortOrder. Only the inside wear fades.
GROUPS = {'EastWingGrime': (170, 'S47Web_0:S47EastWing', 0.),
          'SaroInsideWear': (119, 'S47Web_0:SpatialSaro', .002)}
COUNTS = {'GrimeWallBase': 87, 'FloorEdgeDust': 67, 'GrimeScuff': 79, 'GrimeStreaks': 56}
MATERIALS = {f'/Game/EastWing/Decals/M_EW_{k}.M_EW_{k}': n for k, n in COUNTS.items()}


def require(ok, reason):
    if not ok:
        raise RuntimeError('SARO decals: ' + reason)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def sources(snapshot):
    raw = snapshot.read_bytes()
    require(hashlib.sha256(raw).hexdigest() == INVENTORY, 'wrong snapshot')
    chosen = {}
    for row in json.loads(raw)['Decals']:
        name = row['ComponentName']
        group = name.partition('_')[0]
        if group not in GROUPS:
            continue
        count, owner, fade = GROUPS[group]
        key = PREFIX + name
        require(re.fullmatch(group + r'_[0-9]{3}', name) and int(name[-3:]) < count and key not in chosen
                and row['SourceOwner'] == owner and row['Area'] == 'SARO' and row['bVisible']
                and row['Rotation']['pitch'] in (0, -90) and all(v == 1 for v in row['Scale3D'].values())
                and all(v > 0 for v in row['DecalSize'].values()), f'wrong source {name}')
        chosen[key] = dict(row, fade=fade, folder='Baked/SARO/Decals/' + group)
    require(len(chosen) == 289 and Counter(x['DecalMaterial'] for x in chosen.values()) == MATERIALS,
            'unexpected decal set')
    return chosen


def pose(actor):
    p, r, s = actor.get_actor_location(), actor.get_actor_rotation(), actor.get_actor_scale3d()
    angles = [r.pitch, r.yaw, r.roll]
    # For pitch -90, yaw + roll is the effective angle. Keep wall roll, including upside-down bands.
    if abs(r.pitch + 90.) < .0001:
        angles = [-90., r.yaw + r.roll, 0.]
    return ([round(v, 5) for v in (p.x, p.y, p.z)] + [round(a % 360., 5) % 360. for a in angles]
            + [round(v, 5) for v in (s.x, s.y, s.z)])


def inspect(editor, decals):
    records = {}
    for actor in editor.get_all_level_actors():
        tags = sorted(map(str, actor.tags))
        keys = [t for t in tags if t.startswith(('S47SaroPart.', 'S47Anchor.saro.', 'S47Baked.', PREFIX))]
        if not keys:
            require(not isinstance(actor, (unreal.StaticMeshActor, unreal.DecalActor, unreal.TargetPoint, unreal.Light)),
                    'unbound actor ' + actor.get_name())
            continue
        key, = keys
        require(key not in records and actor.get_level().get_outer().get_path_name() == MAP + '.SARO_Observatory',
                'duplicate key or foreign level ' + key)
        rec = dict(guid=actor.get_editor_property('actor_guid').to_string(), tags=tags, pose=pose(actor),
                   folder=str(actor.get_folder_path()), label=actor.get_actor_label(), hidden=actor.get_editor_property('hidden'))
        records[key] = rec
        if key.startswith('S47SaroPart.'):
            c = actor.static_mesh_component
            require(c.static_mesh and rec['hidden'] and c.get_editor_property('visible')
                    and not c.get_editor_property('hidden_in_game') and not c.get_editor_property('generate_overlap_events')
                    and c.get_collision_enabled() == unreal.CollisionEnabled.NO_COLLISION
                    and c.get_editor_property('mobility') == unreal.ComponentMobility.MOVABLE, key)
            rec.update(mesh=c.static_mesh.get_path_name(), materials=[m.get_path_name() if m else None for m in c.get_materials()],
                       casts=c.get_editor_property('cast_shadow'), receives=c.get_editor_property('receives_decals'))
        elif not key.startswith(PREFIX):
            require(isinstance(actor, unreal.TargetPoint), key)
        else:
            row = decals[key]
            c = actor.decal
            v = c.get_editor_property('decal_size')
            rec.update(size=[round(x, 5) for x in (v.x, v.y, v.z)], material=c.get_decal_material().get_path_name(),
                       fade=c.get_editor_property('fade_screen_size'), sort=c.get_editor_property('sort_order'))
            require(tags == [key] and rec['label'] == row['ComponentName'] and rec['folder'] == row['folder']
                    and rec['hidden'] and c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game')
                    and c.get_editor_property('mobility') == unreal.ComponentMobility.MOVABLE
                    and rec['material'] == row['DecalMaterial'] and rec['sort'] == 0
                    and abs(rec['fade'] - row['fade']) < 1e-7, 'wrong properties ' + key)
            for field, values in [('Location', rec['pose'][:3]), ('Scale3D', rec['pose'][6:]), ('DecalSize', rec['size'])]:
                require(math.dist(values, [row[field][k] for k in 'xyz']) < .001, field + ' ' + key)
            require(all(abs(math.remainder(a - row['Rotation'][f], 360.)) < .001
                        for a, f in zip(rec['pose'][3:6], ('pitch', 'yaw', 'roll'))), 'orientation ' + key)
    require(SENTINEL in records and len(records) == 27 + len(decals)
            and len({r['guid'] for r in records.values()}) == len(records)
            and sum(k.startswith('S47SaroPart.') for k in records) == 6
            and sum(k.startswith('S47Anchor.saro.') for k in records) == 20
            and decals.keys() <= records.keys(), 'actor set or GUID mismatch')
    return records


def vec(v):
    return unreal.Vector(*(v[k] for k in 'xyz'))


def add(editor, key, row, mat):
    actor = editor.spawn_actor_from_class(unreal.DecalActor, vec(row['Location']), unreal.Rotator(**row['Rotation']))
    actor.set_actor_hidden_in_game(True)
    c = actor.decal
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_decal_material(mat)  # C++ creates a fresh MID for each decal, including the opacity and probe tint.
    c.set_editor_property('decal_size', vec(row['DecalSize']))
    c.set_editor_property('sort_order', 0)
    c.set_editor_property('fade_screen_size', row['fade'])
    c.set_visibility(True)
    actor.set_editor_property('tags', [unreal.Name(key)])
    actor.set_actor_label(row['ComponentName'])
    actor.set_folder_path(row['folder'])


def main(args):
    require(re.search(r'(?i)(?:^|\s)-run=pythonscript(?:\s|$)', unreal.SystemLibrary.get_command_line()),
            'use an isolated PythonScript commandlet')
    require(args.mode in ('dry-run', 'append', 'verify') and
            Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir())).resolve() == CONTENT,
            'wrong mode or project')
    require(not TARGET.is_symlink() and not args.backup.is_symlink() and not args.backup.samefile(TARGET)
            and digest(args.backup) == ORIGINAL, 'independent original backup required')
    verify = args.mode == 'verify'
    if verify:
        report = json.loads(args.report.read_bytes())
        require(report['mode'] == 'append' and report['backup'] == ORIGINAL and report['snapshot'] == INVENTORY
                and report['saved'] == digest(TARGET), 'wrong append report or changed map')
    else:
        require(args.report.suffix == '.json' and not os.path.lexists(args.report)
                and args.report.parent.is_dir() and digest(TARGET) == ORIGINAL,
                'need a fresh report path and the original map')
    selected = sources(args.snapshot)
    materials = {path: unreal.load_asset(path) for path in MATERIALS}
    for path, mat in materials.items():
        lib = unreal.MaterialEditingLibrary
        require(isinstance(mat, unreal.Material) and mat.get_path_name() == path
                and 'opacity' in {str(n).lower() for n in lib.get_scalar_parameter_names(mat)}
                and 'tint' in {str(n).lower() for n in lib.get_vector_parameter_names(mat)}, 'wrong material ' + path)
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    require(not unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages(), 'dirty map before load')
    require(levels.load_level('/Engine/Maps/Entry') and levels.load_level(MAP), 'reopen failed')
    if verify:
        records = inspect(editor, selected)
        require(report['actors'] == records and all(records[k] == v for k, v in report['original'].items())
                and len(report['original']) == 27, 'changed actor after reload')
    else:
        original = inspect(editor, {})
        # Rehearse the complete addition in memory before authorizing any save.
        for key, row in selected.items():
            add(editor, key, row, materials[row['DecalMaterial']])
        records = inspect(editor, selected)
        require(all(records[k] == v for k, v in original.items()), 'original actor changed')
        with args.report.open('x', encoding='utf-8') as f:
            require(digest(TARGET) == digest(args.backup) == ORIGINAL, 'concurrent map or backup change')
            if args.mode == 'append':
                require(levels.save_current_level(), 'save failed')
            json.dump(dict(mode=args.mode, backup=ORIGINAL, snapshot=INVENTORY, saved=digest(TARGET),
                           actors=records, original=original), f, allow_nan=False)
    unreal.log(f'S47 SARO decals {args.mode} PASS actors={len(records)} selected={len(selected)}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--snapshot', required=True, type=Path)
    parser.add_argument('--mode', required=True, choices=('dry-run', 'append', 'verify'))
    parser.add_argument('--backup', required=True, type=Path)
    parser.add_argument('--report', required=True, type=Path)
    main(parser.parse_args())
