"""Import av verkstedets loese utstyr (bay_kit) til /Game/CalicheService/Lift/BayKit.
Kjoeres av integrasjonsagenten under motorlaasen, ikke av modellagenten:
  UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=.../import_bay_kit.py -unattended -NullRHI
Kilde: S47_LIFT_BAY_KIT (mappe med FBX og PNG), ellers ~/scratch-bm/night-20261207/lift/bay_kit/out.
IKKE kjoert i motoren ennaa: skrevet etter import_yard_bin.py og import_recipe. Foerste kjoering er ogsaa proeven av skriptet."""
import json, os, sys
from pathlib import Path
import unreal
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[2] / 'fieldintegration'))
import import_recipe as R
SRC = Path(os.environ.get('S47_LIFT_BAY_KIT', Path.home() / 'scratch-bm/night-20261207/lift/bay_kit/out'))
DEST = '/Game/CalicheService/Lift/BayKit'
R.REPORT = SRC / 'native-import.json'
R.report = {'status': 'RUNNING', 'checks': [], 'meshes': []}
E, S = R.E, R.S
contract = json.loads((HERE.parents[3] / 'Config/Props/caliche_lift/bay_kit.json').read_text())
try:
    rows = json.loads((HERE / 'materials.json').read_text())
    mats = {row['name']: R.material(row, DEST + '/Materials', SRC) for row in rows}
    for name, part in contract['meshes'].items():
        mesh = R.import_mesh(SRC / part['file'], DEST)
        slots = mesh.get_editor_property('static_materials')
        R.check(name + ' one material slot', len(slots) == 1, [str(s.material_slot_name) for s in slots])
        mesh.set_material(0, mats[part['material']])
        if part.get('lod1_file'):
            R.import_lod_same_frame(mesh, 1, SRC / part['lod1_file'], DEST)
        settings = mesh.get_editor_property('nanite_settings'); settings.enabled = False
        mesh.set_editor_property('nanite_settings', settings)
        E.save_loaded_asset(mesh)
        for lod, want in enumerate(part['lod_triangles']):
            # Unreal forkaster trekanter uten areal, saa tallet kan ligge litt under kildens.
            got = mesh.get_num_triangles(lod)
            R.check(name + ' triangles LOD%d' % lod, want * .97 <= got <= want, {'actual': got, 'expected': want})
        # Blender (x, y, z) m -> UE (x, -y, z) cm, som import_recipe.import_mesh baker inn.
        low, hi = part['bounds_local_m']
        b = mesh.get_bounds()
        centre = [(low[0] + hi[0]) * 50, -(low[1] + hi[1]) * 50, (low[2] + hi[2]) * 50]
        extent = [(hi[k] - low[k]) * 50 for k in range(3)]
        R.check(name + ' bounds centre cm', all(abs(a - c) < .35 for a, c in zip([b.origin.x, b.origin.y, b.origin.z], centre)), {'actual': str(b.origin), 'expected': centre})
        R.check(name + ' bounds extent cm', all(abs(a - c) < .35 for a, c in zip([b.box_extent.x, b.box_extent.y, b.box_extent.z], extent)), {'actual': str(b.box_extent), 'expected': extent})
        R.report['meshes'].append({'name': name, 'asset': mesh.get_path_name(), 'bounds_local_m': part['bounds_local_m']})
    # MODELS5 (the integrator): SM_EW_Pegboard measured in the engine, for PegDress and PegBelts (y = 0 on the board's face): its bounds in
    # its own frame (cm); S47CalicheLift places the board against the wall by these and hangs the dress on its front at runtime
    peg = unreal.load_asset('/Game/EastWing/Props/Workshop/SM_EW_Pegboard')
    R.check('SM_EW_Pegboard loads', peg is not None)
    if peg:
        pb = peg.get_bounding_box()
        R.report['pegboard_bounds_cm'] = {'min': [pb.min.x, pb.min.y, pb.min.z], 'max': [pb.max.x, pb.max.y, pb.max.z]}
        unreal.log('S47 LIFT bay_kit: SM_EW_Pegboard bounds min (%.2f, %.2f, %.2f) max (%.2f, %.2f, %.2f) cm' % (pb.min.x, pb.min.y, pb.min.z, pb.max.x, pb.max.y, pb.max.z))
    R.report['status'] = 'PASS'
except Exception:
    import traceback
    R.report['status'] = 'FAIL'; R.report['error'] = traceback.format_exc()
    raise
finally:
    R.flush()
