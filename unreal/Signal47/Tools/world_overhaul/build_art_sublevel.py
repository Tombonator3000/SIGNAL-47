#!/usr/bin/env python3
"""Create & verify editable /Game/Signal47/Maps/CalicheWorld_Art.umap with 6 hero anchors.
Existing maps are checked without saving. Only a new six-anchor map can seed populate_art_sublevel.
"""
import hashlib
import json
import re
from pathlib import Path
import os
import sys
import unreal

MAP_PKG = '/Game/Signal47/Maps/CalicheWorld_Art'
OUT_REPORT = '/home/tom/scratch-bm/world-overhaul/art_sublevel_check.json'


def to_ue(x, y_up, z):
    # S47Three::ToUE(x, y, z) -> UE(x*100, z*100, y*100)
    return unreal.Vector(x * 100.0, z * 100.0, y_up * 100.0)


ANCHORS = [
    ('Anchor_01_SARO',            to_ue(0.0,    0.0,   0.0)),
    ('Anchor_02_Caliche',         to_ue(7990.0, 4.7,   2090.0)),
    ('Anchor_03_Motel',           to_ue(-2.5,   1.27,  650.0)),
    ('Anchor_04_AldereteFarm',    to_ue(112.0,  0.0,   505.0)),
    ('Anchor_05_Station01',       to_ue(0.0,   -0.15,  8000.0)),
    ('Anchor_06_HighwayCorridor', to_ue(8000.0, 0.0,   1000.0)),
]


def require(condition, why):
    if not condition:
        raise RuntimeError(why)


def target():
    # Loading a level could itself discard unsaved work in an interactive session.
    cmd = unreal.SystemLibrary.get_command_line()
    require(re.search(r'(?i)(?:^|\s)-run=pythonscript(?:\s|$)', cmd) and '--force' not in sys.argv,
            'Use a separate PythonScript process without --force')
    files = unreal.EditorLoadingAndSavingUtils
    require(not files.get_dirty_map_packages() and not files.get_dirty_content_packages(),
            'Unsaved changes before art pass')
    content = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()))
    path = content / (MAP_PKG.removeprefix('/Game/') + '.umap')
    require(path.resolve() == path and not os.path.lexists(path.with_suffix('.uasset')),
            'Unexpected art package or redirect')
    return path


def anchor_set(actors):
    labels = {name for name, _ in ANCHORS}
    found = [a for a in actors if a.get_actor_label() in labels]
    require(len(found) == len(labels) and {a.get_actor_label() for a in found} == labels
            and all(isinstance(a, unreal.TargetPoint) for a in found),
            'Missing, renamed or duplicate art anchors. Inspect this level manually.')
    return sorted(labels)


def identities(actors):
    ids = {a.get_editor_property('actor_guid').to_string() for a in actors}
    require(len(ids) == len(actors) and all(re.fullmatch('[a-fA-F0-9]{32}', key) and int(key, 16) for key in ids),
            'Duplicate or invalid GUID, art placements changed')
    return {a.get_actor_label(): a.get_editor_property('actor_guid').to_string()
            for a in actors if isinstance(a, unreal.TargetPoint)}


def current(eas):
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    require(world and world.get_path_name() == MAP_PKG + '.CalicheWorld_Art', 'Wrong art map')
    levels = unreal.EditorLevelUtils.get_levels(world)
    actors = list(eas.get_all_level_actors())
    require(len(levels) == 1 and levels[0].get_outer() == world
            and all(a.get_level() == levels[0] for a in actors), 'Unexpected level ownership')
    return actors


def fingerprint(path):
    require(path.is_file() and path.resolve() == path and path.stat().st_nlink == 1, 'Unsafe art file')
    return hashlib.sha256(path.read_bytes()).hexdigest()


def seed_report(digest):
    # Independent of the per-commandlet UserDir. An ordinary verify never issues a seed.
    return Path(OUT_REPORT).with_name('art_seed_' + digest + '.json')


def main():
    path = target()
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    present = os.path.lexists(path)
    require(unreal.EditorAssetLibrary.does_asset_exist(MAP_PKG) == present, 'Art registry mismatch')
    if present:
        before = fingerprint(path)
        require(les.load_level(MAP_PKG), 'Cannot load existing art level')
        actors = current(eas)
        labels = anchor_set(actors)
        identities(actors)
        require(fingerprint(path) == before, 'Art level changed during verification')
        print('CALICHE_WORLD_ART_PRESERVED', before, labels)
        return

    require(not os.path.lexists(path) and les.new_level(MAP_PKG), 'Cannot create art level')
    empty = fingerprint(path)
    require(not current(eas), 'New art level is not empty')
    for label, loc in ANCHORS:
        actor = eas.spawn_actor_from_class(unreal.TargetPoint, loc, unreal.Rotator(0.0, 0.0, 0.0))
        require(actor is not None, 'Failed to spawn ' + label)
        actor.set_actor_label(label)
        actor.set_folder_path('Anchors')
    require(len(current(eas)) == len(ANCHORS), 'Unexpected initial actors')
    anchor_set(current(eas))
    anchors = identities(current(eas))
    require(fingerprint(path) == empty, 'New level changed while adding anchors')
    require(les.save_current_level(), 'Failed to save new art level')
    saved = fingerprint(path)
    require(les.load_level('/Engine/Maps/Entry') and les.load_level(MAP_PKG), 'Reload failed')
    actors = current(eas)
    labels = anchor_set(actors)
    require(len(actors) == len(labels) and identities(actors) == anchors and fingerprint(path) == saved, 'Seed changed during reload')
    report = dict(status='PASS', map=MAP_PKG, created=len(labels), verified_anchors=labels, anchors=anchors, sha256=saved)
    receipt = seed_report(saved)
    receipt.parent.mkdir(parents=True, exist_ok=True)
    with receipt.open('x') as f:
        json.dump(report, f, indent=2)
    print('CALICHE_WORLD_ART_PASS', json.dumps(report))


if __name__ == '__main__':
    main()
