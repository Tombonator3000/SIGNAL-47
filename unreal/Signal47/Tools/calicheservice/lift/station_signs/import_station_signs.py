"""Import of the station signs to /Game/CalicheService/Lift/StationSigns.
Run by the integration agent under the engine lock, not by the model agent:
  UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=.../import_station_signs.py -unattended -NullRHI
Source: S47_LIFT_OUT/station_signs/out (S47_LIFT_OUT: ~/scratch-bm/night-20261207/lift), the shared rule (lift/import_lift.py; add 'station_signs' to ORDER there).
NOT RUN by the model agent; the first run is also the test of this script. The pattern is lift/canopy/import_canopy.py.
The pole sign has a third LOD; the 60 numeral and letter tiles are single-LOD meshes read from the folder."""
import json, os, sys
from pathlib import Path
import unreal
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[2] / 'fieldintegration'))
import import_recipe as R
SRC = (Path(os.path.expanduser(os.environ.get('S47_LIFT_OUT', '~/scratch-bm/night-20261207/lift'))) / 'station_signs' / 'out').resolve()
DEST = '/Game/CalicheService/Lift/StationSigns'
R.REPORT = SRC / 'native-import.json'
R.report = {'status': 'RUNNING', 'checks': [], 'meshes': []}
E = R.E
contract = json.loads((HERE.parents[3] / 'Config/Props/caliche_lift/station_signs.json').read_text())


def no_nanite(mesh):
    settings = mesh.get_editor_property('nanite_settings'); settings.enabled = False
    mesh.set_editor_property('nanite_settings', settings)


export = json.loads((SRC / 'build_report.json').read_text())
try:
    rows = json.loads((HERE / 'materials.json').read_text())
    mats = {row['name']: R.material(row, DEST + '/Materials', SRC) for row in rows}
    for part in contract['parts']:
        name = part['mesh']
        mesh = R.import_mesh(SRC / part['fbx'], DEST)
        slots = [str(s.get_editor_property('material_slot_name')) for s in mesh.get_editor_property('static_materials')]
        R.check(name + ' material slots', sorted(slots) == sorted(part['slots']), slots)
        for index, slot in enumerate(slots):
            if slot in mats:
                mesh.set_material(index, mats[slot])
        R.check(name + ' LOD1', R.import_lod_same_frame(mesh, 1, SRC / part['lod1_fbx'], DEST) == 1)
        if part.get('lod2_fbx'):
            R.check(name + ' LOD2', R.import_lod_same_frame(mesh, 2, SRC / part['lod2_fbx'], DEST) == 2)
        for lod in range(1, mesh.get_num_lods()):
            bounds = export[f'lod{lod}'][f'{name}_LOD{lod}']
            R.check_authored_lod_box(mesh, lod, name, bounds['min_m'], bounds['max_m'])
        no_nanite(mesh)
        E.save_loaded_asset(mesh)
        for lod, want in enumerate(part['lod_triangles']):
            R.check(name + ' triangles LOD%d' % lod, mesh.get_num_triangles(lod) == want, {'actual': mesh.get_num_triangles(lod), 'expected': want})
        low, hi = part['bounds_local_m']
        b = mesh.get_bounds()
        centre = [(low[0] + hi[0]) * 50, -(low[1] + hi[1]) * 50, (low[2] + hi[2]) * 50]
        extent = [(hi[k] - low[k]) * 50 for k in range(3)]
        R.check(name + ' bounds centre cm', all(abs(a - c) < .35 for a, c in zip([b.origin.x, b.origin.y, b.origin.z], centre)), {'actual': str(b.origin), 'expected': centre})
        R.check(name + ' bounds extent cm', all(abs(a - c) < .35 for a, c in zip([b.box_extent.x, b.box_extent.y, b.box_extent.z], extent)), {'actual': str(b.box_extent), 'expected': extent})
        body = mesh.get_editor_property('body_setup')
        agg = body.get_editor_property('agg_geom') if body else None
        hulls = len(agg.get_editor_property('convex_elems')) + len(agg.get_editor_property('box_elems')) if agg else 0
        R.check(name + ' UCX collision', hulls == part['ucx_boxes'], hulls)
        R.report['meshes'].append({'name': name, 'asset': mesh.get_path_name(), 'bounds_local_m': part['bounds_local_m']})
    tiles = 0
    for kind in ('digits', 'letters'):
        stem = 'SM_CalicheLift_SignDigit_' if kind == 'digits' else 'SM_CalicheLift_SignLetter_'
        for ch, cell in contract[kind]['cells'].items():
            mesh = R.import_mesh(SRC / (stem + cell['mesh_suffix'] + '.fbx'), DEST + '/Tiles')
            slots = [str(s.get_editor_property('material_slot_name')) for s in mesh.get_editor_property('static_materials')]
            for index, slot in enumerate(slots):
                if slot in mats:
                    mesh.set_material(index, mats[slot])
            no_nanite(mesh)
            E.save_loaded_asset(mesh)
            tiles += 1
    R.check('numeral and letter tiles', tiles == 60, tiles)
    R.report['status'] = 'PASS'
except Exception:
    import traceback
    R.report['status'] = 'FAIL'; R.report['error'] = traceback.format_exc()
    raise
finally:
    R.flush()
