"""PLAY-1126-14 (INVASION-ANIM2, 1 Dec 2026): clips the Pale One and the Nordic were never given, from the Tall One's own.

The Pale One, the Nordic, the Cosmic one and the Tall One are all Tom's Tripo bodies on one and the same 80-bone Tripo rig (UE5 names,
same hierarchy; see each prepared manifest.json). Only the Tall One came with Tripo's fall, run, sneak and listen. This bakes those
clips onto another of the bodies with the tested retarget of prepare_rigged_townsfolk.py (world rotation from rest, rest directions
aligned, hips path scaled by the ratio of hip heights), every bone mapped to its namesake. Blender, one body at a time:

    blender -b -t 4 --python-exit-code 1 --python retarget_alien_clips.py -- \
        --target-blend <prepared>/SK_Tripo_PaleOne.blend --prefix A_PaleOne_ --dest /Game/Licensed/TripoNPC/Animated \
        --clips fall.001=fall,run.001=run --output <private folder>

The target .blend (prepare_pale_one.py's, already in the game's frame) and the source GLB are only read. The output folder gets one
FBX per clip and a manifest.json that import_alien_clips.py reads; nothing here enters Git (Licensed, private model folder).
"""
import argparse
import json
import os
import sys
from pathlib import Path

import math

import bpy
import numpy as np
from mathutils import Quaternion, Vector

# its siblings (a sparse worktree may only have this file: S47_TRIPONPCS_TOOLS names the folder that has them)
sys.path.insert(0, os.environ.get('S47_TRIPONPCS_TOOLS', str(Path(__file__).resolve().parent)))
import prepare_roswell as PR  # noqa: E402
import prepare_pale_one as PP  # noqa: E402
import prepare_rigged_townsfolk as PT  # noqa: E402

MODELS = Path.home() / 'Documents/ChatGPT/Signal 47/modeller'
DEFAULT_SOURCE = MODELS / 'pale-one-2026-11-07/Tall-One.glb'


def mend_loop(scene, arm, first, last, path, frames):
    """A loop's last frame onto its first (the frame after it plays the first again), over its last `frames`, eased in.

    Every bone's rotation takes a growing share of what turns its last frame onto its first; the hips' place the same, but for the
    clip's own travel along the ground (what the game reads as its stride), which is kept.
    """
    bones = list(arm.pose.bones)
    scene.frame_set(first)
    q0 = {b.name: b.rotation_quaternion.copy() for b in bones}
    l0 = {b.name: b.location.copy() for b in bones}
    scene.frame_set(last)
    dq = {b.name: q0[b.name] @ b.rotation_quaternion.inverted() for b in bones}
    for b in bones:
        if dq[b.name].w < 0:
            dq[b.name].negate()
    dl = {b.name: l0[b.name] - b.location for b in bones}
    # the hips' travel in their own rest frame (armature space = rest 3x3 @ basis location: the root above them stands still)
    rest = arm.data.bones['pelvis'].matrix_local.to_3x3()
    ahead = Vector((path[-1][0] - path[0][0], path[-1][1] - path[0][1], 0.))
    if ahead.length > 1e-6:
        along = (rest.inverted() @ ahead.normalized()).normalized()
        e = dl['pelvis']
        dl['pelvis'] = e - along * e.dot(along)
    worst = max(math.degrees(d.angle) for d in dq.values())
    for f in range(last - frames + 1, last + 1):
        u = (f - (last - frames)) / frames
        w = u * u * (3 - 2 * u)
        scene.frame_set(f)
        for b in bones:
            q = Quaternion().slerp(dq[b.name], w) @ b.rotation_quaternion
            b.rotation_quaternion = q.normalized()
            b.location = b.location + dl[b.name] * w
            b.keyframe_insert('location', frame=f, group=b.name)
            b.keyframe_insert('rotation_quaternion', frame=f, group=b.name)
    print('ANIM2 LOOP mended over %d frames: worst bone %.1f deg, hips %.3f m off the loop' % (frames, worst, dl['pelvis'].length), flush=True)


def args():
    parser = argparse.ArgumentParser()
    parser.add_argument('--target-blend', required=True)
    parser.add_argument('--prefix', required=True)
    parser.add_argument('--dest', required=True)
    parser.add_argument('--clips', required=True, help='source name start=short, comma separated')
    parser.add_argument('--output', required=True)
    parser.add_argument('--source', default=str(DEFAULT_SOURCE))
    parser.add_argument('--loop', default='', help='short names of looping clips whose seam is mended, comma separated')
    parser.add_argument('--loop-seconds', type=float, default=.25)
    return parser.parse_args(sys.argv[sys.argv.index('--') + 1:])


def main():
    o = args()
    target = Path(o.target_blend).resolve(strict=True)
    source = Path(o.source).resolve(strict=True)
    output = Path(o.output).resolve()
    output.mkdir(parents=True, exist_ok=True)
    shas = {target: PR.sha(target), source: PR.sha(source)}
    wanted = dict(pair.split('=', 1) for pair in o.clips.split(','))
    loops = set(filter(None, o.loop.split(',')))

    bpy.ops.wm.open_mainfile(filepath=str(target))
    scene = bpy.context.scene
    scene.render.fps, scene.render.fps_base = 24, 1
    arm = next(ob for ob in scene.objects if ob.type == 'ARMATURE')
    meshes = PT.skinned(scene.objects)
    if not meshes:
        raise RuntimeError('No skinned mesh in ' + str(target))
    arm.animation_data_create()
    PP.still(arm)

    before = set(scene.objects)
    own = {a.name for a in bpy.data.actions}
    bpy.ops.import_scene.gltf(filepath=str(source))
    added = [ob for ob in scene.objects if ob not in before]
    src = next(ob for ob in added if ob.type == 'ARMATURE')
    src_meshes = PT.skinned(added)
    src.animation_data_create()
    for track in list(src.animation_data.nla_tracks):
        src.animation_data.nla_tracks.remove(track)
    src_rot, src_off, src_height, _ = PT.canon(src, src_meshes)
    src_rot4 = src_rot @ src.matrix_world
    src_hip = (src_rot4 @ src.data.bones['pelvis'].head_local - src_off).z
    tgt_hip = arm.data.bones['pelvis'].head_local.z
    k = tgt_hip / src_hip
    # Same rig: every target bone from its namesake.
    PT.MAP.clear()
    PT.MAP.update({b.name: b.name for b in arm.data.bones if b.name in src.data.bones and b.name != 'root'})
    missing = [b.name for b in arm.data.bones if b.name not in src.data.bones]
    print('ANIM2 bones mapped %d, target only: %s, hip ratio %.3f' % (len(PT.MAP), missing, k), flush=True)

    made = []
    for start, short in wanted.items():
        # only the source's own actions (the target's .blend may hold Tripo names of its own)
        found = [a for a in bpy.data.actions if a.name not in own and a.name.startswith(start)]
        if len(found) != 1:
            raise RuntimeError('Clip %s not found once in the source: %s' % (start, [a.name for a in found]))
        first, last, path = PT.retarget(scene, src, src_rot, src_off, arm, found[0], o.prefix + short, k)
        if short in loops:
            mend_loop(scene, arm, first, last, path, max(2, int(round(o.loop_seconds * 24))))
        travel = float(np.hypot(*(path[-1][:2] - path[0][:2])))
        seconds = (last - first) / 24
        made.append((short, bpy.data.actions[o.prefix + short], first, last, travel, seconds, path))
        print('ANIM2 CLIP %s frames %d-%d seconds %.2f travel %.3f m speed %.3f m/s pelvis z %.3f..%.3f' % (
            short, first, last, seconds, travel, travel / max(seconds, .01), path[:, 2].min(), path[:, 2].max()), flush=True)

    # Only the body goes out.
    for ob in added:
        data = ob.data
        bpy.data.objects.remove(ob, do_unlink=True)
        if isinstance(data, bpy.types.Mesh):
            bpy.data.meshes.remove(data)

    rows = []
    for short, action, first, last, travel, seconds, hips in made:
        PP.use_action(arm, action)
        scene.frame_start, scene.frame_end = first, last
        check = []
        for frame in sorted({first, first + (last - first) // 3, first + 2 * (last - first) // 3, last}):
            scene.frame_set(frame)
            bpy.context.view_layer.update()
            check.append({'seconds': (frame - first) / 24, 'ue_cm': {
                b: [100 * arm.pose.bones[b].head.x, -100 * arm.pose.bones[b].head.y, 100 * arm.pose.bones[b].head.z] for b in PP.PROBE_BONES}})
        feet, heads = [], []
        for frame in range(first, last + 1):
            scene.frame_set(frame)
            feet.append(min(arm.pose.bones['ball_l'].head.z, arm.pose.bones['ball_r'].head.z))
            heads.append(arm.pose.bones['head'].head.z)
        scene.frame_set(first)
        fbx = output / (o.prefix + short + '.fbx')
        PR.select([arm] + meshes, arm)
        bpy.ops.export_scene.fbx(filepath=str(fbx), use_selection=True, object_types={'MESH', 'ARMATURE'},
                                 apply_unit_scale=True, apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z',
                                 add_leaf_bones=False, use_armature_deform_only=False, mesh_smooth_type='FACE', use_tspace=True,
                                 bake_anim=True, bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False,
                                 bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True,
                                 bake_anim_step=1, bake_anim_simplify_factor=0)
        rows.append({'name': o.prefix + short, 'short': short, 'source': source.name + ':' + short, 'fbx': fbx.name,
                     'frames': [first, last], 'seconds': seconds, 'check': check, 'travel_m': travel,
                     'pelvis_z_m': [float(hips[:, 2].min()), float(hips[:, 2].max())],
                     'ball_low_m': [float(min(feet)), float(max(feet))], 'head_z_m': [float(min(heads)), float(max(heads))]})
    PP.use_action(arm, None)
    PP.still(arm)
    for path, sha in shas.items():
        if PR.sha(path) != sha:
            raise RuntimeError('Source changed: ' + str(path))
    manifest = {'version': 1, 'name': target.stem, 'loops_mended': sorted(loops), 'prefix': o.prefix, 'dest': o.dest, 'target_blend': str(target),
                'target_sha256': shas[target], 'clip_source': str(source), 'clip_source_sha256': shas[source],
                'retarget': {'method': 'world rotation from rest, rest directions aligned, hips path scaled by hip height (prepare_rigged_townsfolk.retarget)',
                             'hip_ratio': k, 'target_hip_m': tgt_hip, 'source_hip_m': src_hip, 'source_height_m': src_height,
                             'map': 'every bone to its namesake', 'target_only_bones': missing},
                'bones': [[b.name, b.parent.name if b.parent else None] for b in arm.data.bones], 'clips': rows}
    (output / 'manifest.json').write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + '\n')
    print('ANIM2 PREPARED ' + json.dumps({r['short']: {'s': round(r['seconds'], 2), 'travel': round(r['travel_m'], 3),
                                                      'ball_z': [round(v, 3) for v in r['ball_low_m']],
                                                      'head_z': [round(v, 3) for v in r['head_z_m']]} for r in rows}), flush=True)


if __name__ == '__main__':
    main()
