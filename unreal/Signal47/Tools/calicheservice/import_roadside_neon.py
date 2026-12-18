"""Import the double-sided roadside sign using the existing glass and price-panel materials."""
import importlib.util
import os
from pathlib import Path

import unreal

recipe = Path(__file__).resolve().parents[1] / 'fieldintegration' / 'import_recipe.py'
spec = importlib.util.spec_from_file_location('s47_neon_mesh_recipe', recipe)
R = importlib.util.module_from_spec(spec)
spec.loader.exec_module(R)
target = '/Game/CalicheService'
source = '/Game/Free/Town/gas_station/Materials/'
tuning = {
    'M_SignBlue': ('M_CalicheRoadNeonBlue', (.01, .07, .25), (.22, 1.35, 5.7)),
    'M_PanelWhite': ('M_CalicheRoadPricePanel', (.87, .83, .76), (1.45, 1.28, .96)),
}

def sign_material(name):
    if name in tuning:
        asset_name, colour, glow = tuning[name]
        return R.material({'name':asset_name, 'base_color_linear':(*colour,1),
                           'emission':(*glow,1), 'emission_strength':1., 'roughness':.35}, target, Path.cwd())
    material = unreal.load_asset(source+name)
    assert material, name
    return material

switch = 'Interchange.FeatureFlags.Import.FBX'
previous = unreal.SystemLibrary.get_console_variable_int_value(switch)
try:
    unreal.SystemLibrary.execute_console_command(None, switch+' 0')
    mesh = R.import_mesh(Path(os.environ['S47_CALICHE_NEON_FBX']), target)
    used = set()
    for index, slot in enumerate(mesh.get_editor_property('static_materials')):
        name = str(slot.material_slot_name)
        mesh.set_material(index, sign_material(name))
        used.add(name)
    assert {'M_SignRed','M_SignBlue','M_PanelWhite','M_SteelDark'} <= used, used
    assert unreal.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False)
    unreal.log('Caliche double-sided neon imported '+str(mesh.get_bounds()))
finally:
    unreal.SystemLibrary.execute_console_command(None, switch+' '+str(previous))
