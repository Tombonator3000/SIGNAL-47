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
switch = 'Interchange.FeatureFlags.Import.FBX'
previous = unreal.SystemLibrary.get_console_variable_int_value(switch)
try:
    unreal.SystemLibrary.execute_console_command(None, switch+' 0')
    mesh = R.import_mesh(Path(os.environ['S47_CALICHE_NEON_FBX']), target)
    used = set()
    for index, slot in enumerate(mesh.get_editor_property('static_materials')):
        name = str(slot.material_slot_name)
        material = unreal.load_asset(source+name)
        assert material, name
        mesh.set_material(index, material)
        used.add(name)
    assert {'M_SignRed','M_SignBlue','M_PanelWhite','M_SteelDark'} <= used, used
    assert unreal.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False)
    unreal.log('Caliche double-sided neon imported '+str(mesh.get_bounds()))
finally:
    unreal.SystemLibrary.execute_console_command(None, switch+' '+str(previous))
