"""The CC0 animals (ANIMALS-20261108) into /Game/Free/Animals: Quaternius' wolf as the coyote, his husky as the ranch dog.

Run in UnrealEditor-Cmd through import_animals.sh (one heavy job at a time). Interchange reads the glTF as it is: a skinned mesh,
its skeleton and its clips. The game colours them itself (S47Animals: a dun coat, a pale belly, the eyes that shine) and scales
them to their size, so nothing here is changed but the names:

  /Game/Free/Animals/<Animal>/SK_<Animal>            the skeletal mesh
  /Game/Free/Animals/<Animal>/A_<Animal>_<Clip>       Walk, Gallop, Idle, Idle2, HeadLow, Eating, Attack

Reads back what it made: the mesh, its bones the game turns by (Head, Body, Tail1), its size, and each clip's length.

PLAY-1127-D (S47_ANIMALS_BAKE_NODES, 1 by default): each glTF is first baked by Scripts/glb_skin_bake.py into a copy where the
armature and the skinned mesh node have no transform (the armature's goes into the joints, the inverse bind matrices and the
vertices; what glTF draws is the same). The files as they are carry the same rotation and scale 100 on both nodes; Interchange put
the mesh node's on the vertices and not on the skeleton, and S47Animals refused both rigs ("different frames", the dog only heard,
the coyote the boxes). 0: the files as they are (as before). The copies go to S47_ANIMALS_BAKED (default ~/.cache/signal47/animals-baked).
"""
import os
import re
import shutil
import subprocess
import sys
import time

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
DEST = '/Game/Free/Animals'
ANIMALS = [
    {'name': 'Coyote', 'src': 'src/quaternius_wolf.glb'},
    {'name': 'Dog', 'src': 'src/quaternius_husky.glb'},
]
# the clips the game plays, by the glTF's own animation names
CLIPS = {'Walk': 'Walk', 'Gallop': 'Gallop', 'Idle': 'Idle', 'Idle2': 'Idle_2', 'HeadLow': 'Idle_2_HeadLow', 'Eating': 'Eating', 'Attack': 'Attack'}
BONES = ('Head', 'Body', 'Tail1')
E = unreal.EditorAssetLibrary
FAILS = []
STAMP = time.strftime('%Y%m%d-%H%M%S')


def log(s):
    unreal.log_warning('S47ANIMALS ' + s)


def require(what, ok, detail=''):
    log('%s %s %s' % ('PASS' if ok else 'FAIL', what, detail))
    if not ok:
        FAILS.append(what)


def set_if(obj, prop, value):
    try:
        obj.set_editor_property(prop, value)
    except Exception as err:  # a property this engine does not have: say so, go on
        log('note: %s.%s not set (%s)' % (type(obj).__name__, prop, err))


def pipelines(name):
    assets = unreal.load_asset('/Interchange/Pipelines/DefaultGLTFAssetsPipeline')
    gltf = unreal.load_asset('/Interchange/Pipelines/DefaultGLTFPipeline')
    set_if(assets, 'scene_name_sub_folder', False)
    set_if(assets, 'asset_type_sub_folders', False)
    set_if(assets, 'asset_name', name)
    common = assets.get_editor_property('common_meshes_properties')
    set_if(common, 'force_all_mesh_as_type', unreal.InterchangeForceMeshType.IFMT_NONE)
    set_if(common, 'bake_meshes', True)
    mesh = assets.get_editor_property('mesh_pipeline')
    set_if(mesh, 'import_static_meshes', False)
    set_if(mesh, 'import_skeletal_meshes', True)
    set_if(mesh, 'build_nanite', False)
    set_if(mesh, 'create_physics_asset', False)
    anim = assets.get_editor_property('animation_pipeline')
    set_if(anim, 'import_animations', True)
    return assets, gltf


def clip_key(asset_name):
    # "AnimalArmature_Walk", "Coyote_Anim_Walk", "Walk": the glTF name is the end of it
    for key, gltf in sorted(CLIPS.items(), key=lambda kv: -len(kv[1])):
        if re.search(r'(^|[_|])' + re.escape(gltf) + r'$', asset_name):
            return key, 'AnimalArmature' not in asset_name
    return None, False


def baked(name, src):
    """PLAY-1127-D: the source with its node transforms baked in (S47_ANIMALS_BAKE_NODES 1), else the source as it is."""
    if os.environ.get('S47_ANIMALS_BAKE_NODES', '1') == '0':
        log('%s imported as it is (S47_ANIMALS_BAKE_NODES 0)' % name)
        return src
    sys.path.insert(0, os.path.normpath(os.path.join(HERE, '..', '..', 'Scripts')))
    import glb_skin_bake
    out_dir = os.environ.get('S47_ANIMALS_BAKED') or os.path.expanduser('~/.cache/signal47/animals-baked')
    os.makedirs(out_dir, exist_ok=True)
    dst = os.path.join(out_dir, os.path.basename(src))
    for line in glb_skin_bake.bake_file(src, dst):
        log('%s bake: %s' % (name, line))
    gltf, binary = glb_skin_bake.read_glb(dst)
    tall, paws, head = glb_skin_bake.simulate_import(gltf, binary)
    ok = glb_skin_bake.frames_agree(paws, head)
    require('%s baked: mesh and skeleton in one frame' % name, ok, 'paws %.0f %% and head %.0f %% up the mesh' % (paws * 100, head * 100))
    return dst if ok else None


def disk_folder(name):
    return os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), 'Free', 'Animals', name)


def back_up(name):
    """PLAY-1127-D: /Game/Free/Animals/<name> is outside Git; copied to ~/scratch-bm/animals-before-<time>/<name> before it is deleted.
    Returns the copy ('' when there was nothing to copy), None when the copy failed (then nothing is deleted)."""
    here = disk_folder(name)
    if not os.path.isdir(here):
        return ''
    root = os.environ.get('S47_ANIMALS_BACKUP') or os.path.expanduser('~/scratch-bm/animals-before-%s' % STAMP)
    copy = os.path.join(root, name)
    os.makedirs(root, exist_ok=True)
    rc = subprocess.call(['cp', '-a', '--reflink=auto', here, copy])
    files = lambda d: sorted(os.path.relpath(os.path.join(a, f), d) for a, _, fs in os.walk(d) for f in fs)
    if rc != 0 or not os.path.isdir(copy) or files(copy) != files(here):
        log('FAIL %s backup of %s to %s (rc %d): nothing deleted' % (name, here, copy, rc))
        return None
    log('%s backup: %s (%d files)' % (name, copy, len(files(copy))))
    return copy


def restore(name, copy):
    """PLAY-1127-D: the folder as it was, from back_up's copy (the import failed)."""
    here = disk_folder(name)
    if not copy:
        log('%s: no backup to restore (there was no folder before)' % name)
        return
    shutil.rmtree(here, ignore_errors=True)
    rc = subprocess.call(['cp', '-a', '--reflink=auto', copy, here])
    log('%s restored from %s (rc %d); restart the editor before using it' % (name, copy, rc))


def import_one(animal):
    name = animal['name']
    folder = '%s/%s' % (DEST, name)
    src = os.path.join(HERE, animal['src'])
    require('%s source there' % name, os.path.isfile(src), src)
    if not os.path.isfile(src):
        return
    src = baked(name, src)
    if not src:
        log('%s: the baked file is refused; nothing deleted or imported' % name)
        return
    copy = back_up(name)
    if copy is None:
        FAILS.append('%s backup' % name)
        return
    before = len(FAILS)
    try:
        import_into(name, folder, src)
    except Exception as err:
        FAILS.append('%s import (%s)' % (name, err))
    if len(FAILS) > before:
        restore(name, copy)


def import_into(name, folder, src):
    if E.does_directory_exist(folder):
        E.delete_directory(folder)
    assets, gltf = pipelines(name)
    stack = unreal.InterchangePipelineStackOverride()
    stack.add_pipeline(assets)
    stack.add_pipeline(gltf)
    task = unreal.AssetImportTask()
    task.set_editor_property('filename', src)
    task.set_editor_property('destination_path', folder)
    task.set_editor_property('replace_existing', True)
    task.set_editor_property('automated', True)
    task.set_editor_property('save', True)
    task.set_editor_property('options', stack)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    made = list(task.get_editor_property('imported_object_paths') or [])
    log('%s imported %d objects' % (name, len(made)))
    mesh_path, clips = None, {}
    for path in E.list_assets(folder, recursive=True, include_folder=False):
        asset = E.load_asset(path)
        short = path.split('/')[-1].split('.')[0]
        if isinstance(asset, unreal.SkeletalMesh):
            mesh_path = path
        elif isinstance(asset, unreal.AnimSequence):
            key, plain = clip_key(short)
            # the clip without the armature's prefix first; the other copy only if there is no plain one
            if key and (plain or key not in clips):
                clips[key] = path
    require('%s skeletal mesh' % name, mesh_path is not None, mesh_path)
    if not mesh_path:
        return
    target = '%s/SK_%s' % (folder, name)
    if mesh_path.split('.')[0] != target:
        require('%s mesh named' % name, E.rename_asset(mesh_path.split('.')[0], target), target)
    mesh = E.load_asset(target)
    skeleton = mesh.get_editor_property('skeleton')
    require('%s skeleton' % name, skeleton is not None)
    try:
        bounds = mesh.get_bounds()
        log('%s bounds origin %s extent %s' % (name, bounds.origin, bounds.box_extent))
    except Exception as err:
        log('note: %s bounds not read (%s)' % (name, err))
    # (the bones the game turns by, Head, Body and Tail1, are looked up and logged by S47Animals itself when it loads the mesh)
    for key in CLIPS:
        path = clips.get(key)
        require('%s clip %s' % (name, key), path is not None or key in ('Eating', 'Attack'), path)
        if not path:
            continue
        dest = '%s/A_%s_%s' % (folder, name, key)
        if path.split('.')[0] != dest:
            E.rename_asset(path.split('.')[0], dest)
        seq = E.load_asset(dest)
        length = -1.0
        if seq:
            try:
                length = float(seq.get_play_length())
            except Exception:
                length = float(seq.get_editor_property('sequence_length'))
        log('%s clip %s %.2f s' % (name, key, length))
    E.save_directory(folder, only_if_is_dirty=False, recursive=True)


def main():
    for animal in ANIMALS:
        import_one(animal)
    log('DONE %s' % ('FAIL ' + ', '.join(FAILS) if FAILS else 'PASS'))


main()
