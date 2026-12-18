"""Import av dørfamilien (MODEL-PLAN punkt 8) til /Game/CalicheService/Lift/Doors.
Kjøres av integrasjonsagenten under motorlåsen, ikke av modellagenten (legg 'doors' i ORDER i lift/import_lift.py):
  UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=.../import_doors.py -unattended -NullRHI
Kilde: S47_LIFT_OUT/doors/out (S47_LIFT_OUT: ~/scratch-bm/night-20261207/lift), felles regel (lift/import_lift.py).
Ikke kjørt av modellagenten; første kjøring er også prøven av skriptet.

Sporet M_GlassNight lages ikke her: det bindes til stasjonens eget glass, som S47StationWindow og S47StationSurfaces
finner på navnet."""
import json, os, sys
from pathlib import Path
import unreal
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[2] / 'fieldintegration'))
import import_recipe as R
SRC = (Path(os.path.expanduser(os.environ.get('S47_LIFT_OUT', '~/scratch-bm/night-20261207/lift'))) / 'doors' / 'out').resolve()
DEST = '/Game/CalicheService/Lift/Doors'
GLASS_NIGHT = '/Game/Free/Town/gas_station/Materials/M_GlassNight'
R.REPORT = SRC / 'native-import.json'
R.report = {'status': 'RUNNING', 'checks': [], 'meshes': []}
E = R.E
contract = json.loads((HERE.parents[3] / 'Config/Props/caliche_lift/doors.json').read_text())
try:
    rows = json.loads((HERE / 'materials.json').read_text())
    mats = {row['name']: R.material(row, DEST + '/Materials', SRC) for row in rows}
    R.check('M_GlassNight finnes', E.does_asset_exist(GLASS_NIGHT), GLASS_NIGHT)
    mats['M_GlassNight'] = E.load_asset(GLASS_NIGHT)
    for part in contract['parts']:
        name = part['mesh']
        mesh = R.import_mesh(SRC / (name + '.fbx'), DEST)
        slots = [str(s.get_editor_property('material_slot_name')) for s in mesh.get_editor_property('static_materials')]
        R.check(name + ' material slots', sorted(slots) == sorted(part['slots']), slots)
        for index, slot in enumerate(slots):
            mesh.set_material(index, mats[slot])
        R.check(name + ' LOD1', R.import_lod_same_frame(mesh, 1, SRC / (name + '_LOD1.fbx'), DEST) == 1)
        R.check_lod_frames(mesh, name)  # (målt i check_report.json: LOD1 avviker høyst 0,13 cm, standard 3 cm holder)
        settings = mesh.get_editor_property('nanite_settings'); settings.enabled = False
        mesh.set_editor_property('nanite_settings', settings)
        E.save_loaded_asset(mesh)
        for lod, want in enumerate(part['lod_triangles']):
            R.check(name + ' triangles LOD%d' % lod, mesh.get_num_triangles(lod) == want, {'actual': mesh.get_num_triangles(lod), 'expected': want})
        # Målt kant: Blender (x,y,z) m -> UE (x,-y,z) cm, som import_recipe.import_mesh baker inn.
        low, hi = part['bounds_local_m']
        b = mesh.get_bounds()
        centre = [(low[0] + hi[0]) * 50, -(low[1] + hi[1]) * 50, (low[2] + hi[2]) * 50]
        extent = [(hi[k] - low[k]) * 50 for k in range(3)]
        R.check(name + ' bounds centre cm', all(abs(a - c) < .35 for a, c in zip([b.origin.x, b.origin.y, b.origin.z], centre)), {'actual': str(b.origin), 'expected': centre})
        R.check(name + ' bounds extent cm', all(abs(a - c) < .35 for a, c in zip([b.box_extent.x, b.box_extent.y, b.box_extent.z], extent)), {'actual': str(b.box_extent), 'expected': extent})
        if part['ucx_boxes']:
            body = mesh.get_editor_property('body_setup')
            hulls = len(body.get_editor_property('agg_geom').get_editor_property('convex_elems')) + len(body.get_editor_property('agg_geom').get_editor_property('box_elems')) if body else 0
            R.check(name + ' UCX collision', hulls >= 1, {'actual': hulls, 'expected': part['ucx_boxes']})
        R.report['meshes'].append({'name': name, 'asset': mesh.get_path_name(), 'bounds_local_m': part['bounds_local_m']})
    R.report['status'] = 'PASS'
except Exception:
    import traceback
    R.report['status'] = 'FAIL'; R.report['error'] = traceback.format_exc()
    raise
finally:
    R.flush()
