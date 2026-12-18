"""TEXTURES-PHOTO-20261112, the second round: farm, substation, motel, school, road and door pictures into /Game/PhotoTex2. Unreal editor Python, one command
(after `photo_tex.py pt2 <dir>` has baked <dir>/pt2.json and the PNGs):

    UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=ArtSource/photo_tex2_import.py -unattended -nop4 -nosplash -NullRHI -NoSound \
        -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0 -- --dir <dir> [--report FILE]

Per picture: /Game/PhotoTex2/Textures/T_PT2_<Name>_base_color (sRGB), _roughness (linear), _normal (TC_NORMALMAP, DirectX as baked: no green flip), all wrapped,
and /Game/PhotoTex2/Materials/MI_PT2_<Name>, an instance of the web's lit opaque master /Game/Web/Base/M_Web_Lit_Opaque (as the trailer park's) with
Map, NormalMap and RoughnessMap and the UV rows repeating the baked picture map_u by map_v times over the old mesh's UV unit (pt2.json). S47PhotoTex2
puts the instance on the old material's slots while s47.look.PhotoTex2 is on. Writes only under /Game/PhotoTex2, only assets it made (S47Owner =
S47PhotoTex2_v1). Report: Saved/photo-tex2-import.json (or --report), "status": "PASS" at the end."""
import argparse
import json
import shlex
import sys
import traceback
from pathlib import Path

import unreal

E = unreal.EditorAssetLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
M = unreal.MaterialEditingLibrary
OWNER = 'S47PhotoTex2_v1'
DEST = '/Game/PhotoTex2'
MASTER = '/Game/Web/Base/M_Web_Lit_Opaque'
ROLES = {'base_color': ('Map', True, 'TC_DEFAULT', 'TEXTUREGROUP_WORLD'), 'roughness': ('RoughnessMap', False, 'TC_DEFAULT', 'TEXTUREGROUP_WORLD'),
         'normal': ('NormalMap', False, 'TC_NORMALMAP', 'TEXTUREGROUP_WORLD_NORMAL_MAP')}
REPORT = {'status': 'RUNNING', 'engine': unreal.SystemLibrary.get_engine_version(), 'dest': DEST, 'checks': [], 'textures': [], 'instances': []}
REPORT_PATH = [Path(unreal.Paths.project_saved_dir()) / 'photo-tex2-import.json']


def flush():
    REPORT_PATH[0].parent.mkdir(parents=True, exist_ok=True)
    REPORT_PATH[0].write_text(json.dumps(REPORT, indent=1, ensure_ascii=False, default=str) + '\n')


def require(name, condition, detail=None):
    REPORT['checks'].append({'name': name, 'pass': bool(condition), 'detail': detail})
    if not condition:
        flush()
        raise RuntimeError('PHOTOTEX2 CHECK FAIL %s: %s' % (name, detail))


def arguments():
    argv = list(sys.argv[1:])
    if not any(a.startswith('--') for a in argv):
        line = unreal.SystemLibrary.get_command_line()
        try:
            tokens = shlex.split(line)
        except ValueError:
            tokens = line.split()
        argv = tokens[tokens.index('--') + 1:] if '--' in tokens else []
    p = argparse.ArgumentParser(prog='photo_tex2_import.py', add_help=False)
    p.add_argument('--dir', required=True)
    p.add_argument('--report', default=None)
    args, rest = p.parse_known_args(argv)
    return args, rest


def owned(path, cls):
    require('inside ' + DEST + ': ' + path, path.startswith(DEST + '/'), path)
    if not E.does_asset_exist(path):
        return None
    a = E.load_asset(path)
    tag = E.get_metadata_tag(a, 'S47Owner')
    require('ours: ' + path, tag in (OWNER, '', None), tag)
    require('class of ' + path, isinstance(a, cls), type(a).__name__)
    return a


def import_texture(file, path, role):
    folder, name = path.rsplit('/', 1)
    _, srgb, comp, group = ROLES[role]
    owned(path, unreal.Texture2D)
    require('source ' + file, Path(file).is_file(), file)
    task = unreal.AssetImportTask()
    task.set_editor_property('filename', file)
    task.set_editor_property('destination_path', folder)
    task.set_editor_property('destination_name', name)
    task.set_editor_property('replace_existing', True)
    task.set_editor_property('replace_existing_settings', True)
    task.set_editor_property('automated', True)
    task.set_editor_property('save', False)
    T.import_asset_tasks([task])
    tex = E.load_asset(path)
    require('imported ' + path, isinstance(tex, unreal.Texture2D))
    want = {'srgb': srgb, 'compression_settings': getattr(unreal.TextureCompressionSettings, comp), 'lod_group': getattr(unreal.TextureGroup, group),
            'address_x': unreal.TextureAddress.TA_WRAP, 'address_y': unreal.TextureAddress.TA_WRAP, 'virtual_texture_streaming': False}
    if role == 'normal':
        want['flip_green_channel'] = False
    for k, v in want.items():
        tex.set_editor_property(k, v)
    E.set_metadata_tag(tex, 'S47Owner', OWNER)
    require('saved ' + path, E.save_loaded_asset(tex, only_if_is_dirty=False))
    got = {k: tex.get_editor_property(k) for k in want}
    require('settings of ' + path, all(got[k] == v for k, v in want.items()), {k: str(v) for k, v in got.items()})
    REPORT['textures'].append({'asset': path, 'file': file, 'settings': {k: str(v) for k, v in got.items()}})
    unreal.log('PHOTOTEX2 TEXTURE ' + path)
    return tex


def make_instance(row, master, tex):
    name = 'MI_PT2_' + row['name']
    path = DEST + '/Materials/' + name
    mi = owned(path, unreal.MaterialInstanceConstant)
    if mi is None:
        mi = T.create_asset(name, DEST + '/Materials', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    require('instance ' + path, isinstance(mi, unreal.MaterialInstanceConstant) and mi.get_path_name().split('.')[0] == path)
    M.set_material_instance_parent(mi, master)
    M.clear_all_material_instance_parameters(mi)
    for role, (param, _, _, _) in ROLES.items():
        M.set_material_instance_texture_parameter_value(mi, param, tex[role])
    for k, v in {'UseMap': 1.0, 'MapIsLinear': 0.0, 'UseRoughnessMap': 1.0, 'Roughness': 1.0, 'Metallic': 0.0}.items():
        M.set_material_instance_scalar_parameter_value(mi, k, v)
    su, sv = float(row['map_u']), float(row['map_v'])
    for u, v in (('MapU', 'MapV'), ('NormalU', 'NormalV'), ('RoughU', 'RoughV')):
        M.set_material_instance_vector_parameter_value(mi, u, unreal.LinearColor(su, 0, 0, 0))
        M.set_material_instance_vector_parameter_value(mi, v, unreal.LinearColor(0, sv, 0, 0))
    M.set_material_instance_vector_parameter_value(mi, 'Color', unreal.LinearColor(1, 1, 1, 1))
    M.update_material_instance(mi)
    # (5.8.4's setters return false even when they took: the values read back are what counts)
    require(name + ' parent', mi.get_editor_property('parent') == master)
    for role, (param, _, _, _) in ROLES.items():
        require(name + ' ' + param, M.get_material_instance_texture_parameter_value(mi, param) == tex[role])
    got = M.get_material_instance_vector_parameter_value(mi, 'MapU')
    require(name + ' MapU', abs(got.r - su) < 1e-3, str(got))
    E.set_metadata_tag(mi, 'S47Owner', OWNER)
    require('saved ' + path, E.save_loaded_asset(mi, only_if_is_dirty=False))
    REPORT['instances'].append({'asset': path, 'set': row['set'], 'old': row['old'], 'map_u': su, 'map_v': sv, 'note': row.get('note')})
    unreal.log('PHOTOTEX2 INSTANCE ' + path)


def main():
    args, rest = arguments()
    if args.report:
        REPORT_PATH[0] = Path(args.report).expanduser()
    src = Path(args.dir).expanduser().resolve()
    REPORT.update({'dir': str(src), 'ignored_args': rest})
    manifest = src / 'pt2.json'
    require('pt2.json', manifest.is_file(), str(manifest))
    rows = json.loads(manifest.read_text())
    require('rows', len(rows) > 0)
    master = E.load_asset(MASTER)
    require('master ' + MASTER, isinstance(master, unreal.Material))
    flush()
    for row in rows:
        tex = {}
        for role, file in row['files'].items():
            tex[role] = import_texture(file, '%s/Textures/T_PT2_%s_%s' % (DEST, row['name'], role), role)
        make_instance(row, master, tex)
        flush()
    REPORT['status'] = 'PASS'
    flush()
    unreal.log('PHOTOTEX2 IMPORT PASS %d instances, report %s' % (len(rows), REPORT_PATH[0]))


if __name__ == '__main__':
    try:
        main()
    except Exception:
        REPORT['status'] = 'FAIL'
        REPORT['error'] = traceback.format_exc()
        flush()
        unreal.log_error('PHOTOTEX2 IMPORT FAIL\n' + REPORT['error'])
        raise
