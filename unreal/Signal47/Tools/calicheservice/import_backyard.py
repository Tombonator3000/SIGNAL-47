"""Import the two rear-opening meshes using the original station's material slots."""
import importlib.util
import os
from pathlib import Path
import unreal

directory=Path(os.environ['S47_CALICHE_DOOR_FBX']).resolve()
recipe=Path(__file__).resolve().parents[1]/'fieldintegration'/'import_recipe.py'
spec=importlib.util.spec_from_file_location('s47_service_mesh_recipe',recipe)
R=importlib.util.module_from_spec(spec);spec.loader.exec_module(R)
source=unreal.load_asset('/Game/Free/Town/gas_station/StaticMeshes/gas_station_Station')
assert source
materials={str(slot.material_slot_name):slot.material_interface for slot in source.get_editor_property('static_materials')}
switch='Interchange.FeatureFlags.Import.FBX'; previous=unreal.SystemLibrary.get_console_variable_int_value(switch)
try:
    unreal.SystemLibrary.execute_console_command(None,switch+' 0')
    for name in ('SM_CalicheBackyard','SM_CalicheBackyard_NoRegularPump'):
        mesh=R.import_mesh(directory/(name+'.fbx'),'/Game/CalicheService')
        for index,slot in enumerate(mesh.get_editor_property('static_materials')):
            key=str(slot.material_slot_name)
            assert key in materials,key
            mesh.set_material(index,materials[key])
        body=mesh.get_editor_property('body_setup')
        assert body
        body.set_editor_property('collision_trace_flag',unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        bounds=mesh.get_bounds(); baseline=source.get_bounds()
        low,high=bounds.origin-bounds.box_extent,bounds.origin+bounds.box_extent
        old_low,old_high=baseline.origin-baseline.box_extent,baseline.origin+baseline.box_extent
        # Only the east bound may grow, when the roadside sign is moved
        # beyond the forecourt. Ground, height, and both ends stay aligned.
        assert (low-old_low).length()<3.,(bounds,baseline)
        assert abs(high.y-old_high.y)<3. and abs(high.z-old_high.z)<3.,(bounds,baseline)
        assert -3.<high.x-old_high.x<150.,(bounds,baseline)
        assert unreal.EditorAssetLibrary.save_loaded_asset(mesh,only_if_is_dirty=False)
        unreal.log('Caliche rear connections imported '+mesh.get_path_name())
finally:
    unreal.SystemLibrary.execute_console_command(None,switch+' '+str(previous))
