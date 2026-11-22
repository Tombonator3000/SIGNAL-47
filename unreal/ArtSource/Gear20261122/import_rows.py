"""GEAR-MODELS-20261115: the Unreal import rows for the four gear props, as data (README.md has the same as tables).

Import is done by Claude in the editor, not here. Target /Game/Gear20261122/<Prop>/. Every instance is parented to the web's
lit master like the trailer park textures (/Game/Web/Base/M_Web_Lit_Opaque; the lantern globe to its translucent twin
M_Web_Lit_Trans, which has the same parameters). The master reads a packed ORM the glTF way: RoughnessMap .G,
MetalnessMap .B, AOMap .R (static switch HasAOMap), so one T_*_ORM goes into all three. Emissive slots keep the same maps
and add EmissiveMap; Emissive is the colour and EmissivePower the switch the game drives (0 = off, as S47Openings does
for the yard floods; the ember is on, a lit cigarette always glows). The powers are starting points to tune in the game.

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


def maps(prop, emissive=False):
    t = {'Map': 'T_%s_BaseColor' % prop, 'NormalMap': 'T_%s_Normal' % prop, 'RoughnessMap': 'T_%s_ORM' % prop,
         'MetalnessMap': 'T_%s_ORM' % prop, 'AOMap': 'T_%s_ORM' % prop}
    if emissive:
        t['EmissiveMap'] = 'T_%s_Emissive' % prop
    return t


BASE_SCALARS = {'UseMap': 1.0, 'MapIsLinear': 0.0, 'UseRoughnessMap': 1.0, 'Roughness': 1.0, 'UseMetalnessMap': 1.0,
                'Metallic': 1.0, 'AOIntensity': 1.0}
BASE_SWITCHES = {'HasAOMap': True}


def mi(prop, slot, parent=LIT, emissive=None, opacity=None, power=0.0):
    row = {'asset': '%s/%s/MI_%s_%s' % (DEST, prop, prop, slot), 'parent': parent, 'textures': maps(prop, bool(emissive)),
           'scalars': dict(BASE_SCALARS), 'vectors': {}, 'switches': dict(BASE_SWITCHES)}
    if emissive:
        row['scalars'].update({'UseEmissiveMap': 1.0, 'EmissivePower': power})
        row['vectors']['Emissive'] = emissive
    if opacity is not None:
        row['scalars']['Opacity'] = opacity
    return row


PROPS = {
    'Lantern': {
        'textures': ['BaseColor', 'Normal', 'ORM', 'Emissive'],
        'meshes': {'SM_Lantern': {'Body': 'MI_Lantern_Body', 'Globe': 'MI_Lantern_Globe', 'Bulb': 'MI_Lantern_Bulb'}},
        'instances': [mi('Lantern', 'Body'), mi('Lantern', 'Globe', TRANS, (1.0, 0.85, 0.62, 1.0), opacity=0.15),
                      mi('Lantern', 'Bulb', LIT, (1.0, 0.9, 0.75, 1.0))],
    },
    'Cup': {
        'textures': ['BaseColor', 'Normal', 'ORM'],
        'meshes': {'SM_Cup': {'Body': 'MI_Cup_Body'}},
        'instances': [mi('Cup', 'Body')],
    },
    'Cigarette': {
        'textures': ['BaseColor', 'Normal', 'ORM', 'Emissive'],
        'meshes': {'SM_Cigarette': {'Body': 'MI_Cigarette_Body', 'Ember': 'MI_Cigarette_Ember'},
                   'SM_Cigarette_Pack': {'Body': 'MI_Cigarette_Body'},
                   'SM_Cigarette_Lighter': {'Body': 'MI_Cigarette_Body'}},
        'instances': [mi('Cigarette', 'Body'), mi('Cigarette', 'Ember', LIT, (1.0, 0.45, 0.15, 1.0), power=8.0)],
    },
    'Floodlight': {
        'textures': ['BaseColor', 'Normal', 'ORM', 'Emissive'],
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
        for m in p['textures']:
            out.append(('texture', '%s/%s/T_%s_%s' % (DEST, prop, prop, m), os.path.join(ASSETS, prop, 'Textures', 'T_%s_%s.png' % (prop, m)),
                        TEXTURE_SETTINGS[m]))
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
