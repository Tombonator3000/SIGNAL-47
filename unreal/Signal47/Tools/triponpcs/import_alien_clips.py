"""PLAY-1126-14 (INVASION-ANIM2): import the clips retarget_alien_clips.py made onto a body's existing skeleton, and nothing else.

Unlike import_pale_one.py this never removes or replaces the body, its skeleton or its other clips: it refuses a clip that is already
there unless S47_ANIM2_FORCE=1. Each clip is read back bone by bone against Blender (within 1 cm). Run in UnrealEditor-Cmd against the
project that owns Content/Licensed, through q.py (one heavy job at a time):

    S47_PALE_ONE_PREPARED=<retarget output> UnrealEditor-Cmd <project> -run=pythonscript -script=<this> -unattended -nullrhi ...

Nothing here enters Git: the clips land under /Game/Licensed (Tom's Tripo bodies).
"""
import json
import os
import sys
from pathlib import Path

import unreal

sys.path.insert(0, os.environ.get('S47_TRIPONPCS_TOOLS', str(Path(__file__).resolve().parent)))
import import_pale_one as IP  # noqa: E402

ROOT = IP.ROOT
R = IP.R
require = IP.require


def main():
    flag = 'Interchange.FeatureFlags.Import.FBX'
    unreal.SystemLibrary.execute_console_command(None, flag + ' 0')
    require('legacy FBX translator selected', unreal.SystemLibrary.get_console_variable_int_value(flag) == 0)
    data = json.loads((ROOT / 'manifest.json').read_text())
    dest = data['dest']
    # as import_pale_one.py: the body's skeleton is <mesh name>_Skeleton next to it
    skeleton = unreal.load_asset(dest + '/' + data['name'] + '_Skeleton')
    require('skeleton there', isinstance(skeleton, unreal.Skeleton), dest + '/' + data['name'] + '_Skeleton')
    names = [b[0] for b in data['bones']]
    reference = unreal.AnimPoseExtensions.get_reference_pose(skeleton)
    have = set(str(n) for n in unreal.AnimPoseExtensions.get_bone_names(reference))
    require('same bones as the skeleton', set(names) <= have, sorted(set(names) - have)[:8])
    parents = dict(data['bones'])
    force = os.environ.get('S47_ANIM2_FORCE') == '1'
    clips = []
    for row in data['clips']:
        path = dest + '/' + row['name']
        # S47_ANIM2_REPLACE names the one clip that may be replaced (S47_ANIM2_FORCE=1: any); back up the old uasset first
        if R.E.does_asset_exist(path) and not (force or row['name'] == os.environ.get('S47_ANIM2_REPLACE')):
            require('clip not there before (S47_ANIM2_REPLACE=<name> or S47_ANIM2_FORCE=1 replaces it)', False, path)
        sequence = IP.import_clip(row, skeleton)
        require('on the body skeleton', sequence.get_editor_property('skeleton') == skeleton, row['name'])
        length = float(unreal.AnimationLibrary.get_sequence_length(sequence))
        require('clip length', abs(length - row['seconds']) < .05, (row['name'], length, row['seconds']))
        worst = IP.check_clip(sequence, row, parents)
        clips.append({'name': row['name'], 'path': sequence.get_path_name(), 'seconds': length, 'worst_bone_error_cm': worst})
        unreal.log('ANIM2 CLIP ' + json.dumps(clips[-1]))
    (ROOT / 'imported.json').write_text(json.dumps({'skeleton': skeleton.get_path_name(), 'clips': clips}, indent=2) + '\n')
    worst_all = max(c['worst_bone_error_cm'] for c in clips)
    unreal.log('ANIM2 IMPORT COMPLETE worst %.3f cm' % worst_all)
    require('clips match Blender within 1 cm', worst_all < 1., worst_all)


if __name__ == '__main__':
    main()
