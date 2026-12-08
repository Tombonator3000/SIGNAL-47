"""Import av pumpeoya (MODEL-PLAN punkt 9) til /Game/CalicheService/Lift/PumpIsland.
Kjoeres av integrasjonsagenten under motorlaasen (r.motor), ikke av modellagenten:
  UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=.../import_pump_island.py -unattended -NullRHI
Kilde: S47_LIFT_OUT/pump_island/out (S47_LIFT_OUT: ~/scratch-bm/night-20261207/lift), felles regel (lift/import_lift.py).
Ikke kjoert av modellagenten; foerste kjoering er ogsaa proeven av skriptet. Skrevet etter lift/yard_bin/import_yard_bin.py."""
import json, os, sys
from pathlib import Path
import unreal
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[2] / 'fieldintegration'))
import import_recipe as R
SRC = (Path(os.path.expanduser(os.environ.get('S47_LIFT_OUT', '~/scratch-bm/night-20261207/lift'))) / 'pump_island' / 'out').resolve()
DEST = '/Game/CalicheService/Lift/PumpIsland'
R.REPORT = SRC / 'native-import.json'
R.report = {'status': 'RUNNING', 'checks': [], 'meshes': []}
E = R.E
contract = json.loads((HERE.parents[3] / 'Config/Props/caliche_lift/pump_island.json').read_text())
try:
    rows = json.loads((HERE / 'materials.json').read_text())
    mats = {row['name']: R.material(row, DEST + '/Materials', SRC) for row in rows}      # ogsaa sortsvariantene
    parts = [contract['island'], contract['dispenser'], contract['nozzle'], contract['hose']] + contract['accessories']
    for part in parts:
        name = part['mesh']
        mesh = R.import_mesh(SRC / (name + '.fbx'), DEST)
        slots = [str(s.material_slot_name) for s in mesh.get_editor_property('static_materials')]
        R.check(name + ' material slots', len(slots) == len(part['material_slots']), slots)
        for want in part['material_slots']:
            index = next((i for i, s in enumerate(slots) if s == want), -1)
            R.check(name + ' slot ' + want, index >= 0, slots)
            if index >= 0:
                mesh.set_material(index, mats[want])
        if 'lod1_file' in part:
            # (import_lod_same_frame keeps import_mesh's rotation; S.import_lod would turn LOD1 90 degrees)
            R.check(name + ' LOD1', R.import_lod_same_frame(mesh, 1, SRC / part['lod1_file'], DEST) == 1)
            R.check_lod_frames(mesh, name)  # (build_report.json: øya og pumpa har LOD1 i samme ytre mål, 0 cm avvik)
        settings = mesh.get_editor_property('nanite_settings'); settings.enabled = False
        mesh.set_editor_property('nanite_settings', settings)
        E.save_loaded_asset(mesh)
        for lod, want in enumerate(part.get('lod_triangles', [part['triangles']])):
            R.check(name + ' triangles LOD%d' % lod, mesh.get_num_triangles(lod) == want, {'actual': mesh.get_num_triangles(lod), 'expected': want})
        # Maalt kant: Blender (x,y,z) m -> UE (x,-y,z) cm, som import_recipe.import_mesh baker inn.
        low, hi = part['bounds_local_m']
        b = mesh.get_bounds()
        centre = [(low[0] + hi[0]) * 50, -(low[1] + hi[1]) * 50, (low[2] + hi[2]) * 50]
        extent = [(hi[k] - low[k]) * 50 for k in range(3)]
        R.check(name + ' bounds centre cm', all(abs(a - c) < .35 for a, c in zip([b.origin.x, b.origin.y, b.origin.z], centre)), {'actual': str(b.origin), 'expected': centre})
        R.check(name + ' bounds extent cm', all(abs(a - c) < .35 for a, c in zip([b.box_extent.x, b.box_extent.y, b.box_extent.z], extent)), {'actual': str(b.box_extent), 'expected': extent})
        R.report['meshes'].append({'name': name, 'asset': mesh.get_path_name(), 'bounds_local_m': part['bounds_local_m']})
    R.report['status'] = 'PASS'
except Exception:
    import traceback
    R.report['status'] = 'FAIL'; R.report['error'] = traceback.format_exc()
    raise
finally:
    R.flush()
