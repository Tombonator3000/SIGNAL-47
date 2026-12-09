#!/usr/bin/env python3
"""Create & verify editable /Game/Signal47/Maps/CalicheWorld_Art.umap with 6 hero anchors.
Safe against overwriting an existing artist-edited map unless --force is passed.
"""
import json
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


def main():
    force = '--force' in sys.argv
    eal = unreal.EditorAssetLibrary
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    if eal.does_asset_exist(MAP_PKG) and not force:
        assert les.load_level(MAP_PKG), f'Failed to load existing {MAP_PKG}'
    else:
        assert les.new_level(MAP_PKG), f'Failed to create {MAP_PKG}'

    existing = {a.get_actor_label(): a for a in eas.get_all_level_actors()}
    created = 0
    for label, loc in ANCHORS:
        if label not in existing:
            actor = eas.spawn_actor_from_class(unreal.TargetPoint, loc, unreal.Rotator(0.0, 0.0, 0.0))
            assert actor is not None, f'Failed to spawn {label}'
            actor.set_actor_label(label)
            actor.set_folder_path('Anchors')
            created += 1

    assert les.save_current_level(), f'Failed to save {MAP_PKG}'

    # Round-trip reload verification
    assert les.load_level('/Engine/Maps/Entry')
    assert les.load_level(MAP_PKG), f'Round-trip load failed for {MAP_PKG}'
    reloaded = {a.get_actor_label() for a in eas.get_all_level_actors()}
    missing = [lbl for lbl, _ in ANCHORS if lbl not in reloaded]
    assert not missing, f'Missing anchors after round-trip reload: {missing}'

    report = {
        'status': 'PASS',
        'map': MAP_PKG,
        'created': created,
        'verified_anchors': sorted([lbl for lbl, _ in ANCHORS]),
    }
    os.makedirs(os.path.dirname(OUT_REPORT), exist_ok=True)
    with open(OUT_REPORT, 'w') as f:
        json.dump(report, f, indent=2)
    print('CALICHE_WORLD_ART_PASS', json.dumps(report))


if __name__ == '__main__':
    main()
