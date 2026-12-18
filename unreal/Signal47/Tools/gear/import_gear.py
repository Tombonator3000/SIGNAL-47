"""GEAR-MODELS-20261115: the four gear props (lantern, enamel cup, cigarette set, SARO floodlight) into /Game/Gear20261122.
Unreal editor Python, modelled on Tools/trailerpark_textures/import_textures.py. One engine job at a time (q.py):

    UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=<this file> -unattended -nop4 -nosplash -NullRHI -NoSound \
        -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0 -- --src ~/Assets/gear-20261122

(the FBX flag keeps the legacy FBX importer, whose options below are the ones measured; the arguments after "--" are read from the
engine's command line, or from the environment: S47_GEAR_SRC, S47_GEAR_REPORT, S47_GEAR_ONLY, S47_GEAR_ROWS)
  --src DIR      the delivery (ArtSource/Gear20261122/build.py's output): <Prop>/SM_*.fbx, Textures/, build.json
  --rows FILE    the rows (default ../../../ArtSource/Gear20261122/import_rows.py from this file)
  --stage DIR    where the AO-baked BaseColor copies go when the master has no AO input (default ~/Assets/gear-20261122-unreal/stage)
  --report FILE  the JSON report (default ~/Assets/gear-20261122-unreal/import-report.json)
  --only A,B     only these props (Lantern, Cup, Cigarette, Floodlight)

What it does (it writes only under /Game/Gear20261122, and only assets it made or untagged ones: S47Owner = S47Gear20261122_v1):
  1. Checks before anything is imported: every folder name on the way is no restricted or platform name (d178: a Content folder
     called Windows stopped the package), /Game/Gear20261122 is in DefaultGame.ini's DirectoriesToAlwaysCook, every source file
     exists, and the masters' REAL parameters (M_Web_Lit_Opaque, M_Web_Lit_Trans) hold every parameter the rows set. Two gaps are
     mapped, each written in the report: no AO input (AOMap/HasAOMap/AOIntensity all missing: the ORM's AO is baked into a staged
     BaseColor by bake_ao.py, as the trailer park's, and no AO parameter is set) and no EmissivePower (the power goes into the
     Emissive colour). Any other missing name: FAIL, nothing imported. Where the editor lets it, the graph is read too: the ORM
     must be read RoughnessMap .G and MetalnessMap .B (and AOMap .R), and each emissive slot's master must draw EmissiveMap into
     its emissive output.
  2. Textures T_<Set>_<Map>: BaseColor and Emissive sRGB, Normal TC_NORMALMAP without a green flip (DirectX already), ORM linear
     TC_DEFAULT (the master samples it as LinearColor).
  3. Instances MI_<Set>_<Slot> under their master, parameters set and read back.
  4. Static meshes SM_* from the FBX: no materials or textures from the file, UCX_ hulls as the collision (one hull per UCX,
     no generated collision), normals imported, no lightmap UVs, Nanite off; each slot gets its instance. Read back: the slots,
     the triangles, the convex hulls (as many as the FBX has), and the bounds against build.json in Unreal's (x, -y, z) cm
     (a turned or mirrored import fails here, with the mapping it looks like).
  5. The report, "status": "PASS" at the end.
Re-running replaces the textures, meshes and instance parameters; the masters and every other asset are only read.
"""
import argparse
import hashlib
import importlib.util
import json
import os
import shlex
import subprocess
import sys
import traceback
from pathlib import Path

import unreal

HERE = Path(__file__).resolve().parent
E = unreal.EditorAssetLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
M = unreal.MaterialEditingLibrary
OWNER = 'S47Gear20261122_v1'
TOL = 1e-4
BOUNDS_TOL_CM = 0.05
REPORT = {'status': 'RUNNING', 'engine': unreal.SystemLibrary.get_engine_version(), 'owner': OWNER, 'checks': [], 'routes': {},
          'textures': [], 'instances': [], 'meshes': [], 'notes': []}
REPORT_PATH = [None]
# Not to be used as a folder name anywhere on an asset's path: Unreal's restricted names (FPaths::GetRestrictedFolderNames) and the
# platform names a package stage drops for other platforms (d178: Content/CodexArt/Windows). The engine's own platform folders are
# added at run time.
RESTRICTED = {'limitedaccess', 'notforlicensees', 'noredist', 'carefullyredist', 'epicinternal', 'restricted', 'platforms',
              'windows', 'win64', 'win32', 'mac', 'linux', 'linuxarm64', 'unix', 'apple', 'microsoft', 'android', 'ios', 'tvos',
              'visionos', 'vulkanpc', 'ps4', 'ps5', 'xboxone', 'xsx', 'wingdk', 'switch', 'switch2', 'desktop'}


def flush():
    if REPORT_PATH[0] is not None:
        REPORT_PATH[0].parent.mkdir(parents=True, exist_ok=True)
        REPORT_PATH[0].write_text(json.dumps(REPORT, indent=1, ensure_ascii=False, default=str) + '\n')


def require(name, condition, detail=None):
    REPORT['checks'].append({'name': name, 'pass': bool(condition), 'detail': detail})
    if not condition:
        flush()
        raise RuntimeError('GEAR CHECK FAIL %s: %s' % (name, detail))


def arguments():
    argv = list(sys.argv[1:])
    if not any(a.startswith('--') for a in argv):
        line = unreal.SystemLibrary.get_command_line()
        try:
            tokens = shlex.split(line)
        except ValueError:
            tokens = line.split()
        argv = tokens[tokens.index('--') + 1:] if '--' in tokens else []
    home = Path.home()
    p = argparse.ArgumentParser(prog='import_gear.py', add_help=False)
    p.add_argument('--src', default=os.environ.get('S47_GEAR_SRC') or str(home / 'Assets/gear-20261122'))
    p.add_argument('--rows', default=os.environ.get('S47_GEAR_ROWS') or str(HERE.parents[2] / 'ArtSource/Gear20261122/import_rows.py'))
    p.add_argument('--stage', default=os.environ.get('S47_GEAR_STAGE') or str(home / 'Assets/gear-20261122-unreal/stage'))
    p.add_argument('--report', default=os.environ.get('S47_GEAR_REPORT') or str(home / 'Assets/gear-20261122-unreal/import-report.json'))
    p.add_argument('--only', default=os.environ.get('S47_GEAR_ONLY', ''))
    args, rest = p.parse_known_args(argv)
    return args, rest


def load_rows(path, src):
    """import_rows.py by its path (a module of the same name elsewhere must not shadow it), with ASSETS pointed at --src."""
    os.environ['S47_GEAR_OUT'] = str(src)
    spec = importlib.util.spec_from_file_location('s47_gear_import_rows', str(path))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def sha(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for block in iter(lambda: f.read(1 << 20), b''):
            h.update(block)
    return h.hexdigest()


def owned(dest, path, cls):
    """The asset at path when it is ours (or untagged) and of the class; None when there is none. Never deletes anything."""
    require('inside ' + dest + ': ' + path, path.startswith(dest + '/'), path)
    if not E.does_asset_exist(path):
        return None
    a = E.load_asset(path)
    tag = E.get_metadata_tag(a, 'S47Owner')
    require('ours: ' + path, tag in (OWNER, '', None), tag)
    require('class of ' + path, isinstance(a, cls), type(a).__name__)
    return a


# ---------------------------------------------------------------------------------------------------------- the checks before import

def restricted_names():
    names = set(RESTRICTED)
    engine = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.engine_dir()))
    for sub in ('Platforms', 'Config'):
        d = engine / sub
        if d.is_dir():
            names |= {c.name.lower() for c in d.iterdir() if c.is_dir() and c.name not in ('Layouts', 'Localization')}
    return names


def check_paths(R, rows):
    bad = restricted_names()
    REPORT['restricted_names'] = sorted(bad)
    paths = sorted({r[1] for r in rows})
    hits = [(p, seg) for p in paths for seg in p.split('/')[2:-1] if seg.lower() in bad]
    require('no restricted or platform folder name under ' + R.DEST, not hits, hits)


def check_cook_list(R):
    ini = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_config_dir())) / 'DefaultGame.ini'
    text = ini.read_text(errors='replace') if ini.is_file() else ''
    want = '+DirectoriesToAlwaysCook=(Path="%s")' % R.DEST
    require('cook list: ' + want, any(line.strip() == want for line in text.splitlines()), str(ini))


def master_parameters(master):
    names = {'texture': M.get_texture_parameter_names(master), 'scalar': M.get_scalar_parameter_names(master),
             'vector': M.get_vector_parameter_names(master), 'switch': M.get_static_switch_parameter_names(master)}
    return {k: sorted(str(n) for n in v) for k, v in names.items()}


def graph_channels(material, prop, param):
    """The outputs of the texture parameter `param` that feed material property `prop` (e.g. {'G'}), read from the graph; None when
    the editor's API does not give the graph (then it is a note, not a check)."""
    try:
        start = M.get_material_property_input_node(material, prop)
    except Exception as e:  # noqa: BLE001
        return None, 'no graph API: %r' % e
    if start is None:
        return set(), 'nothing connected'
    found, seen, stack = set(), set(), [start]

    def is_param(node):
        return isinstance(node, unreal.MaterialExpressionTextureSampleParameter) and str(node.get_editor_property('parameter_name')) == param
    if is_param(start):
        try:
            found.add(str(M.get_material_property_input_node_output_name(material, prop)))
        except Exception:  # noqa: BLE001
            found.add('?')
    try:
        while stack:
            ex = stack.pop()
            key = ex.get_path_name()
            if key in seen:
                continue
            seen.add(key)
            names = list(M.get_material_expression_input_names(ex))
            nodes = list(M.get_inputs_for_material_expression(material, ex))
            for name, node in zip(names, nodes):
                if node is None:
                    continue
                if is_param(node):
                    found.add(str(M.get_input_node_output_name_for_material_expression(ex, name)))
                stack.append(node)
    except Exception as e:  # noqa: BLE001
        return None, 'graph walk failed: %r' % e
    return found, '%d nodes read' % len(seen)


def plan_parameters(R, masters, rows):
    """Maps each instance row onto the masters' real names. Returns the AO route ('orm' or 'baked'), the emissive route and the
    rows to set; fails on anything the rows set that a master does not have."""
    params = {path: master_parameters(m) for path, m in masters.items()}
    REPORT['master_parameters'] = params
    ao_names = [(k, n) for k, ns in R.AO_PARAMS.items() for n in ns]
    kind_of = {'textures': 'texture', 'scalars': 'scalar', 'vectors': 'vector', 'switches': 'switch'}
    ao_have = {path: [n in p[kind_of[k]] for k, n in ao_names] for path, p in params.items()}
    for path, have in ao_have.items():
        require('AO input all or nothing on ' + path, all(have) or not any(have), dict(zip([n for _, n in ao_names], have)))
    ao = 'orm' if all(all(h) for h in ao_have.values()) else 'baked' if not any(any(h) for h in ao_have.values()) else None
    require('the two masters agree on the AO input', ao is not None, ao_have)
    power = {path: R.EMISSIVE_POWER in p['scalar'] for path, p in params.items()}
    REPORT['routes'] = {'ao': ao, 'emissive_power': power,
                        'why': ('the masters have AOMap, HasAOMap and AOIntensity: the ORM goes in as it is' if ao == 'orm' else
                                'the masters have no AO input (as d177 found): the ORM\'s AO is baked into a staged BaseColor by '
                                'bake_ao.py, and no AO parameter is set')}
    planned = []
    for kind, asset, _src, row in rows:
        if kind != 'instance':
            continue
        p = params[row['parent']]
        out = {'textures': dict(row['textures']), 'scalars': dict(row['scalars']), 'vectors': dict(row['vectors']),
               'switches': dict(row['switches'])}
        if ao == 'baked':
            for k, n in ao_names:
                out[k].pop(n, None)
        if R.EMISSIVE_POWER in out['scalars'] and not power[row['parent']]:
            k = out['scalars'].pop(R.EMISSIVE_POWER)
            if 'Emissive' in out['vectors']:
                c = out['vectors']['Emissive']
                out['vectors']['Emissive'] = (c[0] * k, c[1] * k, c[2] * k, c[3] if len(c) > 3 else 1.0)
        missing = sorted(['%s %s' % (kind_of[k], n) for k in out for n in out[k] if n not in p[kind_of[k]]])
        require('master %s has every parameter of %s' % (row['parent'], asset), not missing, missing)
        if row['textures'].get('EmissiveMap'):
            need = [('texture', 'EmissiveMap'), ('scalar', 'UseEmissiveMap'), ('vector', 'Emissive')]
            require('emissive slot %s: its master draws an emissive map' % asset, all(n in p[k] for k, n in need), need)
        planned.append((asset, row, out))
    # the graph, where the editor gives it: the ORM's channels and the emissive map
    checks = [('RoughnessMap', unreal.MaterialProperty.MP_ROUGHNESS), ('MetalnessMap', unreal.MaterialProperty.MP_METALLIC)]
    if ao == 'orm':
        checks.append(('AOMap', unreal.MaterialProperty.MP_AMBIENT_OCCLUSION))
    REPORT['graph'] = {}
    for path, m in masters.items():
        for param, prop in checks:
            got, how = graph_channels(m, prop, param)
            want = R.ORM_CHANNELS[param]
            REPORT['graph']['%s %s' % (path, param)] = {'outputs': sorted(got) if got is not None else None, 'how': how, 'want': want}
            # (a definite wrong channel fails; a sampler the walk does not reach, behind a function or a reroute, is a note)
            if got:
                require('%s reads %s .%s' % (path, param, want), want in got, sorted(got))
        got, how = graph_channels(m, unreal.MaterialProperty.MP_EMISSIVE_COLOR, 'EmissiveMap')
        REPORT['graph']['%s EmissiveMap' % path] = {'outputs': sorted(got) if got is not None else None, 'how': how}
    unchecked = sorted(k for k, v in REPORT['graph'].items() if not v['outputs'])
    if unchecked:
        REPORT['notes'].append({'graph_not_read': unchecked})
    return ao, planned


# ---------------------------------------------------------------------------------------------------------- textures

def stage_ao(args, src, props):
    stage = Path(args.stage).expanduser().resolve()
    tool = HERE / 'bake_ao.py'
    py = '/usr/bin/python3' if Path('/usr/bin/python3').is_file() else 'python3'
    cmd = [py, '-I', str(tool), '--src', str(src), '--out', str(stage), '--props', ','.join(props)]
    r = subprocess.run(cmd, capture_output=True, text=True)
    REPORT['stage'] = {'cmd': cmd, 'rc': r.returncode, 'out': r.stdout[-4000:], 'err': r.stderr[-4000:]}
    require('bake_ao.py staged the BaseColors', r.returncode == 0, r.stderr[-800:])
    man = json.loads((stage / 'stage.json').read_text())
    REPORT['stage']['sets'] = man['sets']
    return {(row['prop'], row['set']): Path(row['out']) for row in man['sets']}


def import_texture(R, path, file, s):
    folder, name = path.rsplit('/', 1)
    owned(R.DEST, path, unreal.Texture2D)
    require('source ' + str(file), file.is_file(), str(file))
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
    except Exception:  # noqa: BLE001 (information only)
        made = []
    tex = E.load_asset(path)
    require('imported ' + path, isinstance(tex, unreal.Texture2D), made)
    stray = [p for p in made if p.split('.')[0] != path]
    require('the import made nothing else: ' + path, not stray, stray)
    normal = s['compression'] == 'TC_NORMALMAP'
    want = {'srgb': s['srgb'], 'compression_settings': getattr(unreal.TextureCompressionSettings, s['compression']),
            'lod_group': unreal.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP if normal else unreal.TextureGroup.TEXTUREGROUP_WORLD,
            'virtual_texture_streaming': False}
    if 'flip_green_channel' in s:
        want['flip_green_channel'] = s['flip_green_channel']
    for key, value in want.items():
        tex.set_editor_property(key, value)
    E.set_metadata_tag(tex, 'S47Owner', OWNER)
    require('saved ' + path, E.save_loaded_asset(tex, only_if_is_dirty=False))
    got = {key: tex.get_editor_property(key) for key in want}
    require('settings of ' + path, all(got[k] == v for k, v in want.items()), {k: str(v) for k, v in got.items()})
    size = None
    try:
        size = [tex.blueprint_get_size_x(), tex.blueprint_get_size_y()]
    except Exception:  # noqa: BLE001 (a texture still compiling may read 0)
        pass
    REPORT['textures'].append({'asset': path, 'file': str(file), 'sha256': sha(file), 'set': s['set'], 'map': s['map'],
                               'settings': {k: str(v) for k, v in got.items()}, 'size': size})
    unreal.log('GEAR TEXTURE ' + path)
    return tex


# ---------------------------------------------------------------------------------------------------------- instances

def same_vector(a, b):
    return max(abs(a.r - b[0]), abs(a.g - b[1]), abs(a.b - b[2]), abs(a.a - (b[3] if len(b) > 3 else 1.0))) < TOL


def make_instance(R, path, row, out, masters, folder_textures):
    folder, name = path.rsplit('/', 1)
    master = masters[row['parent']]
    mi = owned(R.DEST, path, unreal.MaterialInstanceConstant)
    if mi is None:
        mi = T.create_asset(name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    require('instance ' + path, isinstance(mi, unreal.MaterialInstanceConstant) and mi.get_path_name().split('.')[0] == path,
            mi.get_path_name() if mi else None)
    M.set_material_instance_parent(mi, master)
    M.clear_all_material_instance_parameters(mi)
    textures = {}
    for param, tname in out['textures'].items():
        asset = folder_textures(tname)
        tex = E.load_asset(asset)
        require(name + ' ' + param + ' texture ' + asset, isinstance(tex, unreal.Texture2D))
        textures[param] = tex
        M.set_material_instance_texture_parameter_value(mi, param, tex)
    for key, value in out['scalars'].items():
        M.set_material_instance_scalar_parameter_value(mi, key, float(value))
    for key, value in out['vectors'].items():
        M.set_material_instance_vector_parameter_value(mi, key, unreal.LinearColor(*value))
    for key, value in out['switches'].items():
        M.set_material_instance_static_switch_parameter_value(mi, key, value, unreal.MaterialParameterAssociation.GLOBAL_PARAMETER, False)
    M.update_material_instance(mi)
    # (5.8.4's setters return false even when they took, calichehomes_native: the values read back are what counts)
    require(name + ' parent', mi.get_editor_property('parent') == master, str(mi.get_editor_property('parent')))
    for param, tex in textures.items():
        require(name + ' ' + param, M.get_material_instance_texture_parameter_value(mi, param) == tex)
    for key, value in out['scalars'].items():
        got = M.get_material_instance_scalar_parameter_value(mi, key)
        require(name + ' ' + key, abs(got - value) < TOL, got)
    for key, value in out['vectors'].items():
        got = M.get_material_instance_vector_parameter_value(mi, key)
        require(name + ' ' + key, same_vector(got, value), str(got))
    for key, value in out['switches'].items():
        got = bool(M.get_material_instance_static_switch_parameter_value(mi, key))
        require(name + ' ' + key, got == value, got)
    E.set_metadata_tag(mi, 'S47Owner', OWNER)
    require('saved ' + path, E.save_loaded_asset(mi, only_if_is_dirty=False))
    REPORT['instances'].append({'asset': path, 'parent': row['parent'], 'set': row.get('set'), 'textures': out['textures'],
                                'scalars': out['scalars'], 'vectors': out['vectors'], 'switches': out['switches'],
                                'as_rows': {'scalars': row['scalars'], 'vectors': row['vectors'], 'switches': row['switches']}})
    unreal.log('GEAR INSTANCE ' + path)
    return mi


# ---------------------------------------------------------------------------------------------------------- meshes

def mesh_options(R):
    o = R.FBX_OPTIONS
    ui = unreal.FbxImportUI()
    ui.set_editor_property('automated_import_should_detect_type', False)
    ui.set_editor_property('import_mesh', True)
    ui.set_editor_property('import_as_skeletal', False)
    ui.set_editor_property('import_animations', False)
    ui.set_editor_property('mesh_type_to_import', unreal.FBXImportType.FBXIT_STATIC_MESH)
    ui.set_editor_property('import_materials', bool(o['import_materials']))
    ui.set_editor_property('import_textures', bool(o['import_textures']))
    d = ui.get_editor_property('static_mesh_import_data')
    d.set_editor_property('combine_meshes', bool(o['combine_meshes']))
    d.set_editor_property('auto_generate_collision', bool(o['auto_generate_collision']))
    d.set_editor_property('one_convex_hull_per_ucx', bool(o['one_convex_hull_per_ucx']))
    d.set_editor_property('generate_lightmap_u_vs', bool(o['generate_lightmap_u_vs']))
    d.set_editor_property('normal_import_method', getattr(unreal.FBXNormalImportMethod, o['normal_import_method']))
    d.set_editor_property('convert_scene', bool(o['convert_scene']))
    d.set_editor_property('convert_scene_unit', bool(o['convert_scene_unit']))
    d.set_editor_property('force_front_x_axis', bool(o['force_front_x_axis']))
    d.set_editor_property('import_rotation', unreal.Rotator(*o['import_rotation']))
    d.set_editor_property('import_translation', unreal.Vector(0, 0, 0))
    d.set_editor_property('import_uniform_scale', 1.0)
    return ui


def mapped_bounds(lo, hi):
    """Blender metres (x, y, z) to Unreal centimetres (x, -y, z), as min and max."""
    return [lo[0] * 100, -hi[1] * 100, lo[2] * 100], [hi[0] * 100, -lo[1] * 100, hi[2] * 100]


def guess_mapping(lo_ue, hi_ue, lo_b, hi_b):
    """When the bounds disagree: which axis mapping they look like (a turned or mirrored import)."""
    best = None
    for name, f in {'(x, -y, z)': lambda v: (v[0], -v[1], v[2]), '(x, y, z)': lambda v: (v[0], v[1], v[2]),
                    '(-y, -x, z)': lambda v: (-v[1], -v[0], v[2]), '(y, x, z)': lambda v: (v[1], v[0], v[2]),
                    '(-x, y, z)': lambda v: (-v[0], v[1], v[2]), '(y, -x, z)': lambda v: (v[1], -v[0], v[2]),
                    '(-y, x, z)': lambda v: (-v[1], v[0], v[2])}.items():
        a, b = f([c * 100 for c in lo_b]), f([c * 100 for c in hi_b])
        lo, hi = [min(x, y) for x, y in zip(a, b)], [max(x, y) for x, y in zip(a, b)]
        err = max(abs(x - y) for x, y in zip(lo + hi, list(lo_ue) + list(hi_ue)))
        if best is None or err < best[1]:
            best = (name, err)
    return best


def import_mesh(R, S, path, fbx, slots, build_row, instances):
    folder, name = path.rsplit('/', 1)
    owned(R.DEST, path, unreal.StaticMesh)
    require('source ' + str(fbx), fbx.is_file(), str(fbx))
    task = unreal.AssetImportTask()
    task.set_editor_property('filename', str(fbx))
    task.set_editor_property('destination_path', folder)
    task.set_editor_property('destination_name', name)
    task.set_editor_property('replace_existing', True)
    task.set_editor_property('replace_existing_settings', True)
    task.set_editor_property('automated', True)
    task.set_editor_property('save', False)
    task.set_editor_property('options', mesh_options(R))
    task.set_editor_property('factory', unreal.FbxFactory())
    T.import_asset_tasks([task])
    try:
        made = [str(p) for p in (task.get_editor_property('imported_object_paths') or [])]
    except Exception:  # noqa: BLE001
        made = []
    mesh = E.load_asset(path)
    require('imported ' + path, isinstance(mesh, unreal.StaticMesh), made)
    stray = [p for p in made if p.split('.')[0] != path]
    require('the import made nothing else: ' + path, not stray, stray)
    # Nanite off (small props under 4k triangles), each slot its instance
    try:
        ns = mesh.get_editor_property('nanite_settings')
        ns.set_editor_property('enabled', False)
        mesh.set_editor_property('nanite_settings', ns)
    except Exception as e:  # noqa: BLE001
        REPORT['notes'].append({'nanite_settings': name, 'error': repr(e)})
    got_slots = []
    for index, slot in enumerate(list(mesh.get_editor_property('static_materials'))):
        sname = str(slot.get_editor_property('material_slot_name'))
        require(name + ' slot ' + sname + ' has a row', sname in slots, sorted(slots))
        mesh.set_material(index, instances[slots[sname]])
        got_slots.append(sname)
    require(name + ' slots as built', sorted(got_slots) == sorted(build_row['slots']), {'mesh': got_slots, 'build': build_row['slots']})
    E.set_metadata_tag(mesh, 'S47Owner', OWNER)
    require('saved ' + path, E.save_loaded_asset(mesh, only_if_is_dirty=False))
    # read back: triangles, hulls, bounds
    desc = mesh.get_static_mesh_description(0)
    tris = desc.get_triangle_count() if desc else -1
    require(name + ' triangles', abs(tris - build_row['tris']) <= max(2, build_row['tris'] // 200), {'unreal': tris, 'build': build_row['tris']})
    # d183: the subsystem can be None in a commandlet; read the hulls off the body setup then
    if S is not None:
        hulls = S.get_convex_collision_count(mesh)
    else:
        bs = mesh.get_editor_property('body_setup')
        hulls = len(bs.get_editor_property('agg_geom').get_editor_property('convex_elems')) if bs else 0
    require(name + ' UCX hulls as collision', hulls == len(build_row['ucx']), {'unreal': hulls, 'fbx': [u['name'] for u in build_row['ucx']]})
    box = mesh.get_bounding_box()
    lo_ue = [box.min.x, box.min.y, box.min.z]
    hi_ue = [box.max.x, box.max.y, box.max.z]
    want_lo, want_hi = mapped_bounds(build_row['min_m'], build_row['max_m'])
    err = max(abs(x - y) for x, y in zip(lo_ue + hi_ue, want_lo + want_hi))
    detail = {'unreal_cm': [lo_ue, hi_ue], 'expected_cm_(x,-y,z)': [want_lo, want_hi], 'error_cm': round(err, 4)}
    if err >= BOUNDS_TOL_CM:
        detail['looks_like'] = guess_mapping(lo_ue, hi_ue, build_row['min_m'], build_row['max_m'])
    require(name + ' bounds, scale and orientation', err < BOUNDS_TOL_CM, detail)
    REPORT['meshes'].append({'asset': path, 'fbx': str(fbx), 'sha256': sha(fbx), 'slots': {s: slots[s] for s in got_slots},
                             'triangles': tris, 'convex_hulls': hulls, 'bounds': detail})
    unreal.log('GEAR MESH %s %d tris %d hulls, bounds within %.3f cm' % (path, tris, hulls, err))
    return mesh


# ---------------------------------------------------------------------------------------------------------- main

def main():
    args, rest = arguments()
    REPORT_PATH[0] = Path(args.report).expanduser()
    src = Path(args.src).expanduser().resolve()
    R = load_rows(Path(args.rows).expanduser().resolve(), src)
    props = [p for p in R.PROPS if not args.only or p in {x.strip() for x in args.only.split(',')}]
    require('--only names props', not args.only or len(props) == len({x for x in args.only.split(',') if x.strip()}), args.only)
    REPORT.update({'src': str(src), 'rows': str(args.rows), 'dest': R.DEST, 'props': props, 'ignored_args': rest})
    rows = [r for r in R.rows() if r[1].split('/')[3] in props]
    # 1. the checks before anything is imported
    check_paths(R, rows)
    check_cook_list(R)
    for kind, asset, file, _ in rows:
        if file:
            require('source file ' + asset, os.path.isfile(file), file)
    build = {}
    for p in props:
        b = json.loads((src / p / 'build.json').read_text())
        build.update({e['mesh']: e for e in b['exports']})
    masters = {}
    for path in sorted({r[3]['parent'] for r in rows if r[0] == 'instance'}):
        m = E.load_asset(path)
        require('master ' + path, isinstance(m, unreal.Material), type(m).__name__ if m else None)
        masters[path] = m
    ao, planned = plan_parameters(R, masters, rows)
    flush()
    staged = stage_ao(args, src, props) if ao == 'baked' else {}
    # 2. textures (a BaseColor from the stage when the AO is baked into it)
    for kind, asset, file, s in rows:
        if kind != 'texture':
            continue
        prop = asset.split('/')[3]
        f = Path(file)
        if s['map'] == 'BaseColor' and ao == 'baked':
            f = staged.get((prop, s['set']))
            require('staged BaseColor for ' + asset, f is not None and f.is_file(), str(f))
        import_texture(R, asset, f, s)
    flush()
    # 3. instances
    instances = {}
    for asset, row, out in planned:
        prop = asset.split('/')[3]
        mi = make_instance(R, asset, row, out, masters, lambda t, prop=prop: '%s/%s/%s' % (R.DEST, prop, t))
        instances[asset] = mi
    flush()
    # 4. meshes
    S = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    for kind, asset, file, s in rows:
        if kind != 'mesh':
            continue
        mesh = asset.rsplit('/', 1)[1]
        require('build.json has ' + mesh, mesh in build, sorted(build))
        import_mesh(R, S, asset, Path(file), s['slots'], build[mesh], instances)
    # what else lies under the destination (not touched)
    planned_assets = {r[1] for r in R.rows()}
    others = sorted(a.split('.')[0] for a in E.list_assets(R.DEST, recursive=True, include_folder=False) if a.split('.')[0] not in planned_assets)
    if others:
        REPORT['notes'].append({'others_in_dest_untouched': others})
    REPORT['status'] = 'PASS'
    flush()
    unreal.log('GEAR IMPORT PASS %d textures, %d instances, %d meshes (AO %s), report %s'
               % (len(REPORT['textures']), len(REPORT['instances']), len(REPORT['meshes']), ao, REPORT_PATH[0]))


if __name__ == '__main__':
    try:
        main()
    except Exception:
        REPORT['status'] = 'FAIL'
        REPORT['error'] = traceback.format_exc()
        flush()
        unreal.log_error('GEAR IMPORT FAIL\n' + REPORT['error'])
        raise
