"""LOGO-20261204: Tom's logo (4 Dec 2026) as two UI textures for the main menu (SS47Menus.cpp, S47MenusLocal::LogoTexture):
  signal47-logo-hvit-2048.png  -> /Game/Signal47/UI/Logo/T_S47Logo_White   (white: dark backgrounds, the night title)
  signal47-logo-svart-2048.png -> /Game/Signal47/UI/Logo/T_S47Logo_Black   (black: light backgrounds)
UI group, no mips, sRGB, UserInterface2D (uncompressed RGBA: crisp edges), max 2048, clamped. The -4096 PNGs and the SVG here are
the masters. Runs in the editor's python (see run_import_logo.py). Report: Saved/logo-import.json."""
from pathlib import Path
import json
import unreal

HERE = Path(__file__).resolve().parent
DEST = '/Game/Signal47/UI/Logo'
ROWS = (('T_S47Logo_White', 'signal47-logo-hvit-2048.png'), ('T_S47Logo_Black', 'signal47-logo-svart-2048.png'))

E_ = unreal.EditorAssetLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
report = {'status': 'RUNNING', 'textures': []}
REPORT = Path(unreal.Paths.project_saved_dir()) / 'logo-import.json'
bad = 0
for name, png in ROWS:
    src = HERE / png
    asset = DEST + '/' + name
    row = {'asset': asset, 'source': str(src), 'pass': False}
    report['textures'].append(row)
    if not src.is_file():
        row['why'] = 'no source file'; bad += 1; continue
    task = unreal.AssetImportTask()
    task.filename = str(src); task.destination_path = DEST; task.destination_name = name
    task.replace_existing = True; task.automated = True; task.save = False
    T.import_asset_tasks([task])
    tex = E_.load_asset(asset)
    if not isinstance(tex, unreal.Texture2D):
        row['why'] = 'import made no Texture2D'; bad += 1; continue
    tex.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)  # "UserInterface2D (RGBA)"
    tex.set_editor_property('srgb', True)
    tex.set_editor_property('never_stream', True)
    tex.set_editor_property('address_x', unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property('address_y', unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property('max_texture_size', 2048)
    E_.save_loaded_asset(tex, False)
    row.update({'pass': True, 'size': [tex.blueprint_get_size_x(), tex.blueprint_get_size_y()]})
    unreal.log('S47 LOGO ' + asset + ' <- ' + png + ' %dx%d' % (row['size'][0], row['size'][1]))
report['status'] = 'PASS' if bad == 0 else 'FAIL'
REPORT.write_text(json.dumps(report, indent=1))
unreal.log('S47 LOGO %s %d textures, %d failed' % (report['status'], len(report['textures']), bad))
