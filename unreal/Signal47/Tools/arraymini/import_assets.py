"""ARRAY-MINI round 2: imports the four PNGs of unreal/ArtSource/ArrayMini to /Game/Signal47/ArrayMini as UI textures
(no mips, not streamed, uncompressed: they are drawn by Slate at about their own size). Run by import_assets.sh."""
import json
import os
from pathlib import Path

import unreal

HERE = Path(__file__).resolve().parent
ART = HERE.parents[2] / 'ArtSource' / 'ArrayMini'
DEST = '/Game/Signal47/ArrayMini'
REPORT = Path(unreal.Paths.project_saved_dir()) / 'arraymini-import.json'
NAMES = ['T_ArrayMini_Box', 'T_ArrayMini_Meter', 'T_ArrayMini_Roll', 'T_ArrayMini_Parts']
out = {'pass': False, 'textures': []}
try:
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    for name in NAMES:
        task = unreal.AssetImportTask()
        task.filename = str(ART / (name + '.png'))
        task.destination_path = DEST
        task.destination_name = name
        task.automated = True
        task.replace_existing = True
        task.save = False
        tools.import_asset_tasks([task])
        tex = unreal.EditorAssetLibrary.load_asset(DEST + '/' + name)
        if not tex:
            raise RuntimeError('not imported: ' + name)
        tex.set_editor_property('srgb', True)
        tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        tex.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        tex.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI)
        tex.set_editor_property('never_stream', True)
        unreal.EditorAssetLibrary.save_asset(DEST + '/' + name, only_if_is_dirty=False)
        out['textures'].append({'name': name, 'x': tex.blueprint_get_size_x(), 'y': tex.blueprint_get_size_y()})
        unreal.log('S47ARRAYMINI imported %s %dx%d' % (name, tex.blueprint_get_size_x(), tex.blueprint_get_size_y()))
    out['pass'] = len(out['textures']) == len(NAMES)
except Exception as e:  # noqa: BLE001
    out['error'] = repr(e)
    unreal.log_error('S47ARRAYMINI import failed: %r' % (e,))
REPORT.write_text(json.dumps(out, indent=1))
