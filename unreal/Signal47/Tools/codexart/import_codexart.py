"""CODEXART-20261122: Codex's chalk, track, facade and window pictures into /Game/CodexArt. Unreal editor Python, one command:

    UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=Tools/codexart/import_codexart.py -unattended -nop4 -nosplash -NullRHI -NoSound \
        -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0 -- --src ~/scratch-bm/codex-art-20261122/ready

The arguments after "--" are read from the engine's command line (the commandlet gives the script no sys.argv of its own); they may also come
from the environment (S47_CODEXART_SRC, S47_CODEXART_REPORT):
  --src DIR      the folder with Codex's PNGs (default ~/scratch-bm/codex-art-20261122/ready)
  --report FILE  the JSON report (default ~/scratch-bm/codex-art-20261122/import-report.json)
T_CultBroadcast_1..4 are the TV lane's and are never imported here.

What it makes (only under /Game/CodexArt, only assets it made: S47Owner = S47CodexArt_v1; a re-run replaces them):
  /Game/CodexArt/Chalk/T_Chalk_1..4              RGBA, sRGB, alpha kept, clamped
  /Game/CodexArt/Tracks/T_TracksClaw, T_TracksHoof   sRGB, clamped
  /Game/CodexArt/Facade/T_FacadeStucco_BaseColor, T_FacadeClapboard_BaseColor   sRGB, wrapped (tileable)
  /Game/CodexArt/Windows/T_WindowCurtain, T_WindowTv  sRGB, clamped
  /Game/CodexArt/Materials/M_CodexArt_DecalChalk  deferred decal, translucent: Map's colour, its alpha as opacity (Opacity scalar scales it)
  /Game/CodexArt/Materials/M_CodexArt_DecalTrack  deferred decal, translucent: the picture is opaque, so the opacity is a soft rounded edge
                                                  in the graph (the track fades into the ground at its border; Opacity scalar scales it)
  /Game/CodexArt/Chalk/MI_Chalk_1..4              instances of the chalk decal master
  /Game/CodexArt/Tracks/MI_TracksHoof, MI_TracksClaw   instances of the track decal master (the plaster-cast lane finds these names)
No existing decal master has a texture parameter (the decal materials in the repo are one-offs: S47Lived, farmbuildings, townremodel), so the two
masters are made here. The report says "status": "PASS" at the end; any failed check raises and the report says FAIL.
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

E = unreal.EditorAssetLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
M = unreal.MaterialEditingLibrary
OWNER = 'S47CodexArt_v1'
DEST = '/Game/CodexArt'
REPORT = {'status': 'RUNNING', 'engine': unreal.SystemLibrary.get_engine_version(), 'dest': DEST, 'checks': [], 'textures': [], 'materials': [], 'notes': []}
REPORT_PATH = [None]

CLAMP = {'srgb': True, 'compression': 'TC_DEFAULT', 'lod_group': 'TEXTUREGROUP_WORLD', 'address': 'TA_CLAMP'}
WRAP = dict(CLAMP, address='TA_WRAP')
ALPHA = dict(CLAMP, compression_no_alpha=False)
# (file, asset path, settings)
TEXTURES = (
    [('T_Chalk_%d.png' % i, DEST + '/Chalk/T_Chalk_%d' % i, ALPHA) for i in (1, 2, 3, 4)]
    + [('T_TracksClaw.png', DEST + '/Tracks/T_TracksClaw', CLAMP), ('T_TracksHoof.png', DEST + '/Tracks/T_TracksHoof', CLAMP)]
    + [('T_FacadeStucco_BaseColor.png', DEST + '/Facade/T_FacadeStucco_BaseColor', WRAP),
       ('T_FacadeClapboard_BaseColor.png', DEST + '/Facade/T_FacadeClapboard_BaseColor', WRAP)]
    + [('T_WindowCurtain.png', DEST + '/Windows/T_WindowCurtain', CLAMP), ('T_WindowTv.png', DEST + '/Windows/T_WindowTv', CLAMP)])
MASTER_CHALK = DEST + '/Materials/M_CodexArt_DecalChalk'
MASTER_TRACK = DEST + '/Materials/M_CodexArt_DecalTrack'
INSTANCES = ([(DEST + '/Chalk/MI_Chalk_%d' % i, MASTER_CHALK, DEST + '/Chalk/T_Chalk_%d' % i) for i in (1, 2, 3, 4)]
             + [(DEST + '/Tracks/MI_TracksHoof', MASTER_TRACK, DEST + '/Tracks/T_TracksHoof'),
                (DEST + '/Tracks/MI_TracksClaw', MASTER_TRACK, DEST + '/Tracks/T_TracksClaw')])


def flush():
    if REPORT_PATH[0] is not None:
        REPORT_PATH[0].parent.mkdir(parents=True, exist_ok=True)
        REPORT_PATH[0].write_text(json.dumps(REPORT, indent=1, ensure_ascii=False, default=str) + '\n')


def require(name, condition, detail=None):
    REPORT['checks'].append({'name': name, 'pass': bool(condition), 'detail': detail})
    if not condition:
        flush()
        raise RuntimeError('CODEXART CHECK FAIL %s: %s' % (name, detail))


def arguments():
    argv = list(sys.argv[1:])
    if not any(a.startswith('--') for a in argv):
        line = unreal.SystemLibrary.get_command_line()
        try:
            tokens = shlex.split(line)
        except ValueError:
            tokens = line.split()
        argv = tokens[tokens.index('--') + 1:] if '--' in tokens else []
    p = argparse.ArgumentParser(prog='import_codexart.py', add_help=False)
    p.add_argument('--src', default=os.environ.get('S47_CODEXART_SRC') or str(Path.home() / 'scratch-bm/codex-art-20261122/ready'))
    p.add_argument('--report', default=os.environ.get('S47_CODEXART_REPORT') or str(Path.home() / 'scratch-bm/codex-art-20261122/import-report.json'))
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
    require('inside ' + DEST + ': ' + path, path.startswith(DEST + '/'), path)
    if not E.does_asset_exist(path):
        return None
    a = E.load_asset(path)
    tag = E.get_metadata_tag(a, 'S47Owner')
    require('ours: ' + path, tag in (OWNER, '', None), tag)
    require('class of ' + path, isinstance(a, cls), type(a).__name__)
    return a


def import_texture(src, file, path, s):
    folder, name = path.rsplit('/', 1)
    owned(path, unreal.Texture2D)
    f = src / file
    require('source ' + file, f.is_file(), str(f))
    task = unreal.AssetImportTask()
    task.set_editor_property('filename', str(f))
    task.set_editor_property('destination_path', folder)
    task.set_editor_property('destination_name', name)
    task.set_editor_property('replace_existing', True)
    task.set_editor_property('replace_existing_settings', True)
    task.set_editor_property('automated', True)
    task.set_editor_property('save', False)
    T.import_asset_tasks([task])
    tex = E.load_asset(path)
    require('imported ' + path, isinstance(tex, unreal.Texture2D))
    want = {'srgb': s['srgb'], 'compression_settings': getattr(unreal.TextureCompressionSettings, s['compression']),
            'lod_group': getattr(unreal.TextureGroup, s['lod_group']), 'address_x': getattr(unreal.TextureAddress, s['address']),
            'address_y': getattr(unreal.TextureAddress, s['address']), 'virtual_texture_streaming': False}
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
    except Exception:  # noqa: BLE001 (information only)
        pass
    REPORT['textures'].append({'asset': path, 'file': file, 'sha256': sha(f), 'settings': {k: str(v) for k, v in got.items()}, 'size': size})
    unreal.log('CODEXART TEXTURE ' + path)
    return tex


def expr(mat, cls, x, y, **props):
    node = M.create_material_expression(mat, cls, x, y)
    require('expression ' + cls.__name__, node is not None)
    for k, v in props.items():
        node.set_editor_property(k, v)
    return node


def link(a, a_pin, b, b_pin):
    require('connect %s.%s -> %s.%s' % (type(a).__name__, a_pin, type(b).__name__, b_pin), M.connect_material_expressions(a, a_pin, b, b_pin))


def make_master(path, tracks):
    """A deferred decal (translucent). Map is the colour; opacity is Map's alpha (chalk) or a soft rounded edge (tracks), times Opacity."""
    folder, name = path.rsplit('/', 1)
    mat = owned(path, unreal.Material)
    if mat is None:
        mat = T.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    require('master ' + path, isinstance(mat, unreal.Material) and mat.get_path_name().split('.')[0] == path)
    for x in list(M.get_material_expressions(mat)):
        M.delete_material_expression(mat, x)
    mat.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL)
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
    # UE 5.8: DecalBlendMode is protected; a deferred decal takes its mode from blend_mode (Translucent)
    smp = expr(mat, unreal.MaterialExpressionTextureSampleParameter2D, -700, 0, parameter_name='Map',
               sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    M.connect_material_property(smp, 'RGB', unreal.MaterialProperty.MP_BASE_COLOR)
    M.connect_material_property(expr(mat, unreal.MaterialExpressionConstant, -700, 200, r=.92 if tracks else .9), '', unreal.MaterialProperty.MP_ROUGHNESS)
    gain = expr(mat, unreal.MaterialExpressionScalarParameter, -700, 320, parameter_name='Opacity', default_value=1.0)
    mul = expr(mat, unreal.MaterialExpressionMultiply, -200, 320)
    link(gain, '', mul, 'B')
    if not tracks:
        link(smp, 'A', mul, 'A')
    else:
        # a rounded soft border: 1 - max(|2u-1|, |2v-1|), times 5, saturated: full inside, to nothing at the picture's edge
        tc = expr(mat, unreal.MaterialExpressionTextureCoordinate, -1200, 500)
        two = expr(mat, unreal.MaterialExpressionConstant, -1200, 640, r=2.0)
        one = expr(mat, unreal.MaterialExpressionConstant, -1200, 700, r=1.0)
        m2 = expr(mat, unreal.MaterialExpressionMultiply, -1000, 500)
        link(tc, '', m2, 'A'); link(two, '', m2, 'B')
        sub = expr(mat, unreal.MaterialExpressionSubtract, -850, 500)
        link(m2, '', sub, 'A'); link(one, '', sub, 'B')
        ab = expr(mat, unreal.MaterialExpressionAbs, -720, 500)
        link(sub, '', ab, '')
        cu = expr(mat, unreal.MaterialExpressionComponentMask, -600, 440, r=True, g=False, b=False, a=False)
        cv = expr(mat, unreal.MaterialExpressionComponentMask, -600, 560, r=False, g=True, b=False, a=False)
        link(ab, '', cu, ''); link(ab, '', cv, '')
        mx = expr(mat, unreal.MaterialExpressionMax, -480, 500)
        link(cu, '', mx, 'A'); link(cv, '', mx, 'B')
        inv = expr(mat, unreal.MaterialExpressionOneMinus, -380, 500)
        link(mx, '', inv, '')
        k = expr(mat, unreal.MaterialExpressionConstant, -380, 620, r=5.0)
        ramp = expr(mat, unreal.MaterialExpressionMultiply, -280, 500)
        link(inv, '', ramp, 'A'); link(k, '', ramp, 'B')
        sat = expr(mat, unreal.MaterialExpressionSaturate, -180, 500)
        link(ramp, '', sat, '')
        link(sat, '', mul, 'A')
    M.connect_material_property(mul, '', unreal.MaterialProperty.MP_OPACITY)
    errors = list(M.recompile_material(mat))
    require(name + ' compiles', not errors, errors)
    E.set_metadata_tag(mat, 'S47Owner', OWNER)
    require('saved ' + path, E.save_loaded_asset(mat, only_if_is_dirty=False))
    REPORT['materials'].append({'asset': path, 'kind': 'decal master', 'tracks': tracks})
    unreal.log('CODEXART MASTER ' + path)
    return mat


def make_instance(path, master_path, texture_path):
    folder, name = path.rsplit('/', 1)
    master = E.load_asset(master_path)
    tex = E.load_asset(texture_path)
    require(name + ' master', isinstance(master, unreal.Material), master_path)
    require(name + ' texture', isinstance(tex, unreal.Texture2D), texture_path)
    mi = owned(path, unreal.MaterialInstanceConstant)
    if mi is None:
        mi = T.create_asset(name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    require('instance ' + path, isinstance(mi, unreal.MaterialInstanceConstant) and mi.get_path_name().split('.')[0] == path)
    M.set_material_instance_parent(mi, master)
    M.clear_all_material_instance_parameters(mi)
    M.set_material_instance_texture_parameter_value(mi, 'Map', tex)
    M.set_material_instance_scalar_parameter_value(mi, 'Opacity', 1.0)
    M.update_material_instance(mi)
    # (5.8.4's setters return false even when they took: the values read back are what counts)
    require(name + ' parent', mi.get_editor_property('parent') == master)
    require(name + ' Map', M.get_material_instance_texture_parameter_value(mi, 'Map') == tex)
    require(name + ' Opacity', abs(M.get_material_instance_scalar_parameter_value(mi, 'Opacity') - 1.0) < 1e-4)
    E.set_metadata_tag(mi, 'S47Owner', OWNER)
    require('saved ' + path, E.save_loaded_asset(mi, only_if_is_dirty=False))
    REPORT['materials'].append({'asset': path, 'kind': 'instance', 'parent': master_path, 'texture': texture_path})
    unreal.log('CODEXART INSTANCE ' + path)


def main():
    args, rest = arguments()
    REPORT_PATH[0] = Path(args.report).expanduser()
    src = Path(args.src).expanduser().resolve()
    REPORT.update({'src': str(src), 'ignored_args': rest})
    require('source folder', src.is_dir(), str(src))
    require('the TV lane\'s pictures are not imported', not any('CultBroadcast' in t[0] for t in TEXTURES))
    flush()
    for file, path, s in TEXTURES:
        import_texture(src, file, path, s)
    flush()
    make_master(MASTER_CHALK, False)
    make_master(MASTER_TRACK, True)
    for path, master, tex in INSTANCES:
        make_instance(path, master, tex)
    REPORT['status'] = 'PASS'
    flush()
    unreal.log('CODEXART IMPORT PASS %d textures, %d materials, report %s' % (len(REPORT['textures']), len(REPORT['materials']), REPORT_PATH[0]))


if __name__ == '__main__':
    try:
        main()
    except Exception:
        REPORT['status'] = 'FAIL'
        REPORT['error'] = traceback.format_exc()
        flush()
        unreal.log_error('CODEXART IMPORT FAIL\n' + REPORT['error'])
        raise
