"""Import the two rear-opening meshes using the original station's material slots.

MODEL-LIFT-20261207: with S47_CALICHE_LIFT=1 it imports instead what prepare_backyard.py --lift wrote beside them: the stripped
SM_CalicheBackyard_Lift and SM_CalicheBackyard_NoRegularPump_Lift (same checks as the two above), and the removed parts
SM_CalicheOld_Counter/_Gondola/_Cooler/_Tubes (and wave 2's _Goods/_Doors/_Canopy/_Pumps/_PumpRegular when written) into
/Game/CalicheService/Lift/Old, in the station's frame, on the station's materials
by slot name and with the station's complex collision (S47CalicheLift shows them at a switch's 0). The two plain meshes are left as
they are."""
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
    lift=os.environ.get('S47_CALICHE_LIFT')=='1'
    names=('SM_CalicheBackyard_Lift','SM_CalicheBackyard_NoRegularPump_Lift') if lift else ('SM_CalicheBackyard','SM_CalicheBackyard_NoRegularPump')
    if lift:
        # SIGNS review: a stripped station written by this strip pass lacks the shop window's old frame and the old pole sign, so it
        # must come with their old parts, or switch 0 (and S47CalicheLift's fallback for a missing plan) shows holes there. The game
        # opens a station stripped before wave 6 without them (it traces that the faces are still there); this pass may not
        need=[directory/('SM_CalicheOld_'+part+'.fbx') for part in ('StoreFront','StationSigns')]
        lacking=[p.name for p in need if not p.is_file()]
        if (directory/'SM_CalicheBackyard_Lift.fbx').is_file() and lacking:
            raise RuntimeError('SM_CalicheBackyard_Lift.fbx was written without '+', '.join(lacking)+': rerun prepare_backyard.py --lift (wave 6); nothing imported')
    for name in names:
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
        if lift:
            # (wave 2: the canopy, the pump island and its kit leave the stripped variants too and may have set a bound, so a lift
            # variant only has to lie inside the plain station's box, the east side 150 cm wider for the moved sign)
            assert all(getattr(low,a)>=getattr(old_low,a)-3. for a in 'xyz'),(bounds,baseline)
            assert high.y<=old_high.y+3. and high.z<=old_high.z+3. and high.x<=old_high.x+150.,(bounds,baseline)
        else:
            assert (low-old_low).length()<3.,(bounds,baseline)
            assert abs(high.y-old_high.y)<3. and abs(high.z-old_high.z)<3.,(bounds,baseline)
            assert -3.<high.x-old_high.x<150.,(bounds,baseline)
        assert unreal.EditorAssetLibrary.save_loaded_asset(mesh,only_if_is_dirty=False)
        unreal.log('Caliche rear connections imported '+mesh.get_path_name())
    if lift:
        # the removed parts: in the station's frame, so they stand where they stood when placed on the station's transform
        baseline=source.get_bounds()
        b_low,b_high=baseline.origin-baseline.box_extent,baseline.origin+baseline.box_extent
        # wave 1's four always; wave 2's parts (Goods: the baked goods inside the section boxes, Doors: the front door's old aluminium
        # frame, Canopy, Pumps and PumpRegular: the REGULAR pump on its own, shown only on the plain _Lift station) when the strip pass
        # wrote them. S47CalicheLift takes a wave-2 object as stripped only when its old part is imported.
        # (wave 5, 8 Dec: CarLift, ShopKit and SodaMachine the same way: each only when written)
        # (wave 6, 8 Dec, SIGNS: StoreFront, the shop window's old frame and tray, and StationSigns, the old roadside sign as moved
        # east to the road: its box may reach 150 cm past the plain station's east side, as the lift variants may)
        wave2=('Goods','Doors','Canopy','Pumps','PumpRegular','CarLift','ShopKit','SodaMachine','BayKit','StoreFront','StationSigns')
        for part in ('Counter','Gondola','Cooler','Tubes')+wave2:
            # (StoreFront and StationSigns are never skipped here: checked above)
            if part in wave2 and not (directory/('SM_CalicheOld_'+part+'.fbx')).is_file():
                unreal.log('Caliche lift old part SKIPPED (not written by the strip pass) SM_CalicheOld_'+part)
                continue
            mesh=R.import_mesh(directory/('SM_CalicheOld_'+part+'.fbx'),'/Game/CalicheService/Lift/Old')
            for index,slot in enumerate(mesh.get_editor_property('static_materials')):
                key=str(slot.material_slot_name)
                assert key in materials,key
                mesh.set_material(index,materials[key])
            body=mesh.get_editor_property('body_setup')
            assert body
            body.set_editor_property('collision_trace_flag',unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
            bounds=mesh.get_bounds(); low,high=bounds.origin-bounds.box_extent,bounds.origin+bounds.box_extent
            # inside the station's own box, and small: a part of the shop, not the station
            assert all(getattr(low,a)>=getattr(b_low,a)-3. and getattr(high,a)<=getattr(b_high,a)+(150. if part=='StationSigns' and a=='x' else 3.) for a in 'xyz'),(part,bounds,baseline)
            assert max(bounds.box_extent.x,bounds.box_extent.y,bounds.box_extent.z)<1200.,(part,bounds)
            assert unreal.EditorAssetLibrary.save_loaded_asset(mesh,only_if_is_dirty=False)
            unreal.log('Caliche lift old part imported '+mesh.get_path_name()+' sections '+str(mesh.get_num_sections(0))+' triangles '+str(mesh.get_num_triangles(0)))
finally:
    unreal.SystemLibrary.execute_console_command(None,switch+' '+str(previous))
