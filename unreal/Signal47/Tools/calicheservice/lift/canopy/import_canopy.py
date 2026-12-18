"""Import av kalesjen (brief J) til /Game/CalicheService/Lift/Canopy.
Kjøres av integrasjonsagenten under motorlåsen, ikke av modellagenten:
  UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=.../import_canopy.py -unattended -NullRHI
Kilde: S47_LIFT_OUT/canopy/out (S47_LIFT_OUT: ~/scratch-bm/night-20261207/lift), felles regel (lift/import_lift.py; legg 'canopy' i ORDER der).
IKKE KJØRT av modellagenten (ingen motor i natt); første kjøring er også prøven av skriptet. Mønsteret er lift/counter/import_counter.py.

Sporene M_Tube* på linsene er spillets egne glødematerialer: de lages ikke her. Finnes de i /Game/Free/Town/gas_station/Materials,
settes de som standard, slik at linsene lyser også før S47CalicheLift setter gasCanopyTubes' egne instanser på dem."""
import json, os, sys
from pathlib import Path
import unreal
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[2] / 'fieldintegration'))
import import_recipe as R
SRC = (Path(os.path.expanduser(os.environ.get('S47_LIFT_OUT', '~/scratch-bm/night-20261207/lift'))) / 'canopy' / 'out').resolve()
DEST = '/Game/CalicheService/Lift/Canopy'
GAME_GLOW = '/Game/Free/Town/gas_station/Materials'
R.REPORT = SRC / 'native-import.json'
R.report = {'status': 'RUNNING', 'checks': [], 'meshes': []}
E = R.E
contract = json.loads((HERE.parents[3] / 'Config/Props/caliche_lift/canopy.json').read_text())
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
            elif E.does_asset_exist(GAME_GLOW + '/' + slot):
                mesh.set_material(index, E.load_asset(GAME_GLOW + '/' + slot))
            else:
                R.check(name + ' glow slot ' + slot + ' has the game material', False, GAME_GLOW + '/' + slot)
        R.check(name + ' LOD1', R.import_lod_same_frame(mesh, 1, SRC / part['lod1_fbx'], DEST) == 1)
        # (wave-2 integration: armaturhusets LOD1 slipper linserammen under huset, så bunnen går fra -15,16 til -10,6 cm
        # (build_report.json: 4,56 cm); de andre delene avviker høyst 0,36 cm. Lærdommen fra bølge 1: en LOD1 som dropper en
        # utstikkende del over 3 cm feiler standardkontrollen, så armaturen får 5 cm og resten beholder 3.)
        R.check_lod_frames(mesh, name, tolerance=5.0 if name == 'SM_CalicheLift_CanopyFixture' else 3.0)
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
        body = mesh.get_editor_property('body_setup')
        agg = body.get_editor_property('agg_geom') if body else None
        hulls = len(agg.get_editor_property('convex_elems')) + len(agg.get_editor_property('box_elems')) if agg else 0
        R.check(name + ' UCX collision', hulls == part['ucx_boxes'], hulls)
        R.report['meshes'].append({'name': name, 'asset': mesh.get_path_name(), 'bounds_local_m': part['bounds_local_m']})
    R.report['status'] = 'PASS'
except Exception:
    import traceback
    R.report['status'] = 'FAIL'; R.report['error'] = traceback.format_exc()
    raise
finally:
    R.flush()
