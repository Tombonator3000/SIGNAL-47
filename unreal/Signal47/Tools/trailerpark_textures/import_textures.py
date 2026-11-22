"""TRAILERPARK-TEXTURES-20261122: Codex's nine trailer park material sets into /Game/TrailerPark. Unreal editor Python.

Run by Tom (README), never while another engine job holds the project:

    UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=<this file> -unattended -nop4 -nosplash -NullRHI -NoSound \
        -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0 -- --src <Docs/Design/World/TrailerPark>

The arguments after "--" are read from the engine's command line (the commandlet gives the script no sys.argv of its own); they may
also come inside -script="<this file> --src <dir>", or from the environment (S47_TRAILERPARK_SRC, _REPORT, _ONLY):
  --src DIR        Codex's TrailerPark folder (texture_manifest.json, README.md, Textures/<Set>/); default the repo's copy
  --report FILE    the import report, JSON (default ~/Assets/trailerpark-20261122-unreal/import-report.json)
  --only A,B       only these sets (Siding ... Caliche, Decals); default all
  --skip-height    leave the 16-bit Height maps out (they are not used by any material in pass 1)

What it does, and nothing else (it writes only under /Game/TrailerPark, and only assets it made: S47Owner = S47TrailerPark_v1):
  1. trailerpark_sets.check(): the set list, metres per tile and asset paths against Codex's manifest and README, the game's table
     (S47TownSites) and the cook list. Any FAIL: nothing is imported.
  2. Every map as /Game/TrailerPark/Textures/<Set>/T_<Set>_<Map> (Siding's six paints T_Siding_BaseColor_<Colour>, the decal sheet
     T_Decals_BaseColor), replaced on each run, with Codex's settings: BaseColor sRGB; Normal TC_NORMALMAP, DirectX as delivered (no
     green flip); Roughness and AO linear (sRGB off); Height 16-bit Grayscale, linear; the decal sheet sRGB with its alpha, clamped.
  3. One material instance per set, /Game/TrailerPark/Materials/MI_TP_<Set> (and MI_TP_Siding_<Colour> per paint; MI_TP_Siding is
     Cream), parented to the web's lit master /Game/Web/Base/M_Web_Lit_Opaque: Map, NormalMap, RoughnessMap (AO baked into Map by bake_ao.py; the master has no AO input), one
     tile per UV unit (MapU/MapV and the Normal, Rough and AO rows); the game scales the rows per part (S47TownSites Wear).
  4. Reads everything back and writes the report ("status": "PASS" at the end).
Re-running replaces the textures and resets the instances' parameters; the master and every other asset are only read.
"""
import argparse
import hashlib
import json
import os
import shlex
import sys
import traceback
from pathlib import Path

import unreal

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import trailerpark_sets as TP  # noqa: E402

E = unreal.EditorAssetLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
M = unreal.MaterialEditingLibrary
OWNER = 'S47TrailerPark_v1'
TOL = 1e-4
REPORT = {'status': 'RUNNING', 'engine': unreal.SystemLibrary.get_engine_version(), 'dest': TP.DEST, 'master': TP.MASTER,
          'checks': [], 'textures': [], 'instances': [], 'notes': []}
REPORT_PATH = [None]


def flush():
    if REPORT_PATH[0] is not None:
        REPORT_PATH[0].parent.mkdir(parents=True, exist_ok=True)
        REPORT_PATH[0].write_text(json.dumps(REPORT, indent=1, ensure_ascii=False, default=str) + '\n')


def require(name, condition, detail=None):
    REPORT['checks'].append({'name': name, 'pass': bool(condition), 'detail': detail})
    if not condition:
        flush()
        raise RuntimeError('TRAILERPARK CHECK FAIL %s: %s' % (name, detail))


def arguments():
    argv = [a for a in sys.argv[1:]]
    if not any(a.startswith('--') for a in argv):
        line = unreal.SystemLibrary.get_command_line()
        try:
            tokens = shlex.split(line)
        except ValueError:
            tokens = line.split()
        argv = tokens[tokens.index('--') + 1:] if '--' in tokens else []
    p = argparse.ArgumentParser(prog='import_textures.py', add_help=False)
    p.add_argument('--src', default=os.environ.get('S47_TRAILERPARK_SRC') or str(TP.default_src()))
    p.add_argument('--report', default=os.environ.get('S47_TRAILERPARK_REPORT') or str(Path.home() / 'Assets/trailerpark-20261122-unreal/import-report.json'))
    p.add_argument('--only', default=os.environ.get('S47_TRAILERPARK_ONLY', ''))
    p.add_argument('--skip-height', action='store_true')
    args, rest = p.parse_known_args(argv)
    return args, rest


def sha(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for block in iter(lambda: f.read(1 << 20), b''):
            h.update(block)
    return h.hexdigest()


def owned(path, cls):
    """The asset at path when it is ours (or untagged) and of the class; None when there is none. Never deletes anything."""
    require('inside ' + TP.DEST + ': ' + path, path.startswith(TP.DEST + '/'), path)
    if not E.does_asset_exist(path):
        return None
    a = E.load_asset(path)
    tag = E.get_metadata_tag(a, 'S47Owner')
    require('ours: ' + path, tag in (OWNER, '', None), tag)
    require('class of ' + path, isinstance(a, cls), type(a).__name__)
    return a


def import_texture(src, row):
    path = row['asset']
    folder, name = path.rsplit('/', 1)
    owned(path, unreal.Texture2D)
    file = src / row['file']
    require('source ' + row['file'], file.is_file(), str(file))
    task = unreal.AssetImportTask()
    task.set_editor_property('filename', str(file))
    task.set_editor_property('destination_path', folder)
    task.set_editor_property('destination_name', name)
    task.set_editor_property('replace_existing', True)
    task.set_editor_property('replace_existing_settings', True)
    task.set_editor_property('automated', True)
    task.set_editor_property('save', False)   # saved below, with its settings
    T.import_asset_tasks([task])
    try:
        made = [str(p) for p in (task.get_editor_property('imported_object_paths') or [])]
    except Exception:  # noqa: BLE001 (the list is information only)
        made = []
    tex = E.load_asset(path)
    require('imported ' + path, isinstance(tex, unreal.Texture2D), made)
    stray = [p for p in made if p.split('.')[0] != path]
    require('the import made nothing else: ' + path, not stray, stray)
    s = row['settings']
    want = {'srgb': s['srgb'], 'compression_settings': getattr(unreal.TextureCompressionSettings, s['compression']),
            'lod_group': getattr(unreal.TextureGroup, s['lod_group']), 'address_x': getattr(unreal.TextureAddress, s['address']),
            'address_y': getattr(unreal.TextureAddress, s['address']), 'virtual_texture_streaming': False}
    if 'flip_green_channel' in s:
        want['flip_green_channel'] = s['flip_green_channel']    # Codex's normals are DirectX already: no flip
    if 'compression_no_alpha' in s:
        want['compression_no_alpha'] = s['compression_no_alpha']
    for key, value in want.items():
        tex.set_editor_property(key, value)
    E.set_metadata_tag(tex, 'S47Owner', OWNER)
    require('saved ' + path, E.save_loaded_asset(tex, only_if_is_dirty=False))
    got = {key: tex.get_editor_property(key) for key in want}
    require('settings of ' + path, all(got[k] == v for k, v in want.items()), {k: str(v) for k, v in got.items()})
    size = None
    try:
        size = [tex.blueprint_get_size_x(), tex.blueprint_get_size_y()]
    except Exception:  # noqa: BLE001 (information only: a texture still compiling may read 0)
        pass
    REPORT['textures'].append({'asset': path, 'file': row['file'], 'sha256': sha(file), 'set': row['set'], 'map': row['map'],
                               'variant': row['variant'], 'settings': {k: str(v) for k, v in got.items()}, 'size': size})
    unreal.log('TRAILERPARK TEXTURE ' + path)
    return tex


def master_parameters(master):
    names = {'texture': M.get_texture_parameter_names(master), 'scalar': M.get_scalar_parameter_names(master),
             'vector': M.get_vector_parameter_names(master), 'switch': M.get_static_switch_parameter_names(master)}
    return {k: sorted(str(n) for n in v) for k, v in names.items()}


def same_vector(a, b):
    return max(abs(a.r - b[0]), abs(a.g - b[1]), abs(a.b - b[2]), abs(a.a - b[3])) < TOL


def make_instance(row, master):
    path = row['asset']
    folder, name = path.rsplit('/', 1)
    mi = owned(path, unreal.MaterialInstanceConstant)
    if mi is None:
        mi = T.create_asset(name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    require('instance ' + path, isinstance(mi, unreal.MaterialInstanceConstant) and mi.get_path_name().split('.')[0] == path,
            mi.get_path_name() if mi else None)
    M.set_material_instance_parent(mi, master)
    M.clear_all_material_instance_parameters(mi)
    textures = {}
    for param, asset in row['textures'].items():
        tex = E.load_asset(asset)
        require(name + ' ' + param + ' texture ' + asset, isinstance(tex, unreal.Texture2D))
        textures[param] = tex
        M.set_material_instance_texture_parameter_value(mi, param, tex)
    for key, value in TP.INSTANCE_SCALARS.items():
        M.set_material_instance_scalar_parameter_value(mi, key, float(value))
    for key, value in TP.INSTANCE_VECTORS.items():
        M.set_material_instance_vector_parameter_value(mi, key, unreal.LinearColor(*value))
    for key, value in TP.INSTANCE_SWITCHES.items():
        M.set_material_instance_static_switch_parameter_value(mi, key, value, unreal.MaterialParameterAssociation.GLOBAL_PARAMETER, False)
    M.update_material_instance(mi)
    # (5.8.4's setters return false even when they took, calichehomes_native: the values read back are what counts)
    require(name + ' parent', mi.get_editor_property('parent') == master, str(mi.get_editor_property('parent')))
    for param, tex in textures.items():
        require(name + ' ' + param, M.get_material_instance_texture_parameter_value(mi, param) == tex)
    for key, value in TP.INSTANCE_SCALARS.items():
        got = M.get_material_instance_scalar_parameter_value(mi, key)
        require(name + ' ' + key, abs(got - value) < TOL, got)
    for key, value in TP.INSTANCE_VECTORS.items():
        got = M.get_material_instance_vector_parameter_value(mi, key)
        require(name + ' ' + key, same_vector(got, value), str(got))
    for key, value in TP.INSTANCE_SWITCHES.items():
        got = bool(M.get_material_instance_static_switch_parameter_value(mi, key))
        require(name + ' ' + key, got == value, got)
    E.set_metadata_tag(mi, 'S47Owner', OWNER)
    require('saved ' + path, E.save_loaded_asset(mi, only_if_is_dirty=False))
    REPORT['instances'].append({'asset': path, 'set': row['set'], 'variant': row['variant'], 'parent': TP.MASTER,
                                'tile_m': row['tile_m'], 'textures': row['textures'], 'scalars': TP.INSTANCE_SCALARS,
                                'vectors': TP.INSTANCE_VECTORS, 'switches': TP.INSTANCE_SWITCHES})
    unreal.log('TRAILERPARK INSTANCE ' + path)
    return mi


def main():
    args, rest = arguments()
    REPORT_PATH[0] = Path(args.report).expanduser()
    src = Path(args.src).expanduser().resolve()
    if src.name == 'Textures' and (src.parent / 'texture_manifest.json').is_file():
        src = src.parent
    only = {x.strip() for x in args.only.split(',') if x.strip()} or None
    REPORT.update({'src': str(src), 'only': sorted(only) if only else None, 'skip_height': args.skip_height, 'ignored_args': rest})
    if only:
        require('--only names sets', only <= set(TP.set_names()) | {'Decals'}, sorted(only))
    # 1. one table everywhere, or nothing is imported
    for name, ok, detail in TP.check(src, TP.REPO):
        require('consistency: ' + name, ok, detail)
    master = E.load_asset(TP.MASTER)
    require('master ' + TP.MASTER, isinstance(master, unreal.Material), type(master).__name__ if master else None)
    params = master_parameters(master)
    REPORT['master_parameters'] = params
    for kind, wanted in TP.MASTER_PARAMS.items():
        require('master has the ' + kind + ' parameters', set(wanted) <= set(params[kind]), sorted(set(wanted) - set(params[kind])))
    flush()
    # 2. the textures
    for row in TP.texture_rows(skip_height=args.skip_height, only=only):
        import_texture(src, row)
    flush()
    # 3. the instances
    for row in TP.instance_rows(only=only):
        make_instance(row, master)
    # 4. what else lies under /Game/TrailerPark (not touched; a note, e.g. from a later pass)
    planned = {r['asset'] for r in TP.texture_rows()} | {r['asset'] for r in TP.instance_rows()}
    others = sorted(a.split('.')[0] for a in E.list_assets(TP.DEST, recursive=True, include_folder=False) if a.split('.')[0] not in planned)
    if others:
        REPORT['notes'].append({'others_in_dest_untouched': others})
    REPORT['status'] = 'PASS'
    flush()
    unreal.log('TRAILERPARK IMPORT PASS %d textures, %d instances, report %s' % (len(REPORT['textures']), len(REPORT['instances']), REPORT_PATH[0]))


if __name__ == '__main__':
    try:
        main()
    except Exception:
        REPORT['status'] = 'FAIL'
        REPORT['error'] = traceback.format_exc()
        flush()
        unreal.log_error('TRAILERPARK IMPORT FAIL\n' + REPORT['error'])
        raise
