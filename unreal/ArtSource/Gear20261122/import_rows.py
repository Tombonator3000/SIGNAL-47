"""GEAR-MODELS-20261115: the Unreal import rows for the four gear props, as data (README.md has the same as tables).

Imported by unreal/Signal47/Tools/gear/import_gear.py (UnrealEditor-Cmd -run=pythonscript), which reads these rows. Target
/Game/Gear20261122/<Prop>/. Every instance is parented to the web's lit master like the trailer park textures
(/Game/Web/Base/M_Web_Lit_Opaque; the lantern globe to its translucent twin M_Web_Lit_Trans, which has the same parameters).
The rows say what each instance should be; the importer reads the masters' real parameters and sets these names, failing on
any it does not find, with two mapped gaps (the d177 masters, read 22 Nov: no AO input and no EmissivePower):
  - AO: the ORM's R into AOMap (static switch HasAOMap, AOIntensity) when the master has all three; with none of them, the
    importer bakes the AO into a staged copy of the BaseColor (Tools/gear/bake_ao.py, as the trailer park's) and sets none.
  - EmissivePower: set when the master has it; else the power is multiplied into the Emissive colour (0 = black = off).
The master reads a packed ORM the glTF way: RoughnessMap .G, MetalnessMap .B (and AOMap .R), so one T_*_ORM goes into all.
Emissive slots keep the same maps and add EmissiveMap; Emissive is the colour and EmissivePower the switch the game drives
(0 = off, as S47Openings does for the yard floods; the ember is on, a lit cigarette always glows). The powers are starting
points to tune in the game. The cigarette set has one texture set per mesh (T_Cigarette_* 512, T_Cigarette_Pack_* 1024,
T_Cigarette_Lighter_* 512).

    python3 import_rows.py      # checks that every source file named below exists, prints the rows
"""
import os

ASSETS = os.environ.get('S47_GEAR_OUT') or os.path.expanduser('~/Assets/gear-20261122')
DEST = '/Game/Gear20261122'
LIT = '/Game/Web/Base/M_Web_Lit_Opaque'
TRANS = '/Game/Web/Base/M_Web_Lit_Trans'

# texture settings (the master's samplers: Map and EmissiveMap Color, NormalMap Normal, the ORM ones LinearColor)
TEXTURE_SETTINGS = {
    'BaseColor': {'srgb': True, 'compression': 'TC_DEFAULT'},
    'Normal': {'srgb': False, 'compression': 'TC_NORMALMAP', 'flip_green_channel': False},   # DirectX already (green flipped)
    'ORM': {'srgb': False, 'compression': 'TC_DEFAULT'},        # not TC_MASKS: the master samples it as LinearColor
    'Emissive': {'srgb': True, 'compression': 'TC_DEFAULT'},
}
# FBX: static mesh, no materials or textures from the file, the UCX_ hulls as collision, no automatic collision
FBX_OPTIONS = {'combine_meshes': True, 'auto_generate_collision': False, 'one_convex_hull_per_ucx': True, 'convert_scene': True,
               'convert_scene_unit': True, 'force_front_x_axis': False, 'import_rotation': (0, 0, 0),
               'normal_import_method': 'FBXNIM_IMPORT_NORMALS', 'generate_lightmap_u_vs': False,
               'import_materials': False, 'import_textures': False}


# the AO parameters (all or none on a master) and the emissive power: see the docstring
AO_PARAMS = {'textures': ('AOMap',), 'scalars': ('AOIntensity',), 'switches': ('HasAOMap',)}
EMISSIVE_POWER = 'EmissivePower'
# which ORM channel each sampler must read (the importer checks the master's graph where the editor lets it)
ORM_CHANNELS = {'RoughnessMap': 'G', 'MetalnessMap': 'B', 'AOMap': 'R'}


def maps(tset, emissive=False):
    t = {'Map': 'T_%s_BaseColor' % tset, 'NormalMap': 'T_%s_Normal' % tset, 'RoughnessMap': 'T_%s_ORM' % tset,
         'MetalnessMap': 'T_%s_ORM' % tset, 'AOMap': 'T_%s_ORM' % tset}
    if emissive:
        t['EmissiveMap'] = 'T_%s_Emissive' % tset
    return t


BASE_SCALARS = {'UseMap': 1.0, 'MapIsLinear': 0.0, 'UseRoughnessMap': 1.0, 'Roughness': 1.0, 'UseMetalnessMap': 1.0,
                'Metallic': 1.0, 'AOIntensity': 1.0}
BASE_SWITCHES = {'HasAOMap': True}


def mi(prop, slot, parent=LIT, emissive=None, opacity=None, power=0.0, tset=None):
    """tset: the texture set (default the prop's own); the instance is MI_<set>_<slot>."""
    tset = tset or prop
    row = {'asset': '%s/%s/MI_%s_%s' % (DEST, prop, tset, slot), 'parent': parent, 'set': tset, 'textures': maps(tset, bool(emissive)),
           'scalars': dict(BASE_SCALARS), 'vectors': {}, 'switches': dict(BASE_SWITCHES)}
    if emissive:
        row['scalars'].update({'UseEmissiveMap': 1.0, EMISSIVE_POWER: power})
        row['vectors']['Emissive'] = emissive
    if opacity is not None:
        row['scalars']['Opacity'] = opacity
    return row


PROPS = {
    'Lantern': {
        'sets': {'Lantern': ['BaseColor', 'Normal', 'ORM', 'Emissive']},
        'meshes': {'SM_Lantern': {'Body': 'MI_Lantern_Body', 'Globe': 'MI_Lantern_Globe', 'Bulb': 'MI_Lantern_Bulb'}},
        'instances': [mi('Lantern', 'Body'), mi('Lantern', 'Globe', TRANS, (1.0, 0.85, 0.62, 1.0), opacity=0.15),
                      mi('Lantern', 'Bulb', LIT, (1.0, 0.9, 0.75, 1.0))],
    },
    'Cup': {
        'sets': {'Cup': ['BaseColor', 'Normal', 'ORM']},
        'meshes': {'SM_Cup': {'Body': 'MI_Cup_Body'}},
        'instances': [mi('Cup', 'Body')],
    },
    'Cigarette': {
        'sets': {'Cigarette': ['BaseColor', 'Normal', 'ORM', 'Emissive'], 'Cigarette_Pack': ['BaseColor', 'Normal', 'ORM'],
                 'Cigarette_Lighter': ['BaseColor', 'Normal', 'ORM']},
        'meshes': {'SM_Cigarette': {'Body': 'MI_Cigarette_Body', 'Ember': 'MI_Cigarette_Ember'},
                   'SM_Cigarette_Pack': {'Body': 'MI_Cigarette_Pack_Body'},
                   'SM_Cigarette_Lighter': {'Body': 'MI_Cigarette_Lighter_Body'}},
        # (the ember's map is the glow's own orange, 255/132/36 at its hottest: a white tint, an orange one over it read red)
        'instances': [mi('Cigarette', 'Body'), mi('Cigarette', 'Ember', LIT, (1.0, 1.0, 1.0, 1.0), power=8.0),
                      mi('Cigarette', 'Body', tset='Cigarette_Pack'), mi('Cigarette', 'Body', tset='Cigarette_Lighter')],
    },
    'Floodlight': {
        'sets': {'Floodlight': ['BaseColor', 'Normal', 'ORM', 'Emissive']},
        'meshes': {'SM_Floodlight': {'Body': 'MI_Floodlight_Body', 'LampFace_01': 'MI_Floodlight_LampFace_01',
                                     'LampFace_02': 'MI_Floodlight_LampFace_02'}},
        'instances': [mi('Floodlight', 'Body'), mi('Floodlight', 'LampFace_01', LIT, (1.0, 0.92, 0.78, 1.0)),
                      mi('Floodlight', 'LampFace_02', LIT, (1.0, 0.92, 0.78, 1.0))],
    },
}


def rows():
    """(kind, unreal asset, source file or None, settings)."""
    out = []
    for prop, p in PROPS.items():
        for tset, names in p['sets'].items():
            for m in names:
                out.append(('texture', '%s/%s/T_%s_%s' % (DEST, prop, tset, m), os.path.join(ASSETS, prop, 'Textures', 'T_%s_%s.png' % (tset, m)),
                            dict(TEXTURE_SETTINGS[m], set=tset, map=m)))
        for inst in p['instances']:
            out.append(('instance', inst['asset'], None, inst))
        for mesh, slots in p['meshes'].items():
            out.append(('mesh', '%s/%s/%s' % (DEST, prop, mesh), os.path.join(ASSETS, prop, mesh + '.fbx'),
                        {'fbx': FBX_OPTIONS, 'slots': {s: '%s/%s/%s' % (DEST, prop, m) for s, m in slots.items()}}))
    return out


if __name__ == '__main__':
    missing = []
    for kind, asset, src, settings in rows():
        print('%-8s %-52s %s' % (kind, asset, os.path.relpath(src, ASSETS) if src else settings['parent']))
        if src and not os.path.isfile(src):
            missing.append(src)
    print('missing:', missing or 'none')
