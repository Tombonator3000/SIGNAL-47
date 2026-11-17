"""Import the original Jeep 2 (cab, body, wheels) as candidate assets. Root runs it in an engine window.

Plan outside Unreal:
  python3 import_jeep2.py --manifest ~/scratch-bm/jeep-model-20261117/delivery/manifest.json
Editor (never while Tom plays or a delivery packages): S47_JEEP2_MANIFEST, S47_JEEP2_APPLY=1 and
S47_JEEP2_REPORT=/private/native-import.json, then
  UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=Tools/tripofleet/import_jeep2.py
      -EnablePlugins=GeometryScripting -unattended -nullrhi -nosplash
Assets land in /Game/Licensed/TripoFleet/jeep2. The game binds them only when every part is
there (S47TripoFleet.cpp InstallJeep2); until then the previous Jeep stays.
"""
from pathlib import Path
import argparse
import json
import os
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import import_assets as fleet

CAB = ('Cab', 'CabFloor', 'Seats', 'Steering', 'SpeedFace', 'FuelFace', 'TempFace', 'RadioFace', 'IgnitionKey',
       'Toggle0', 'Toggle1', 'Toggle2', 'Toggle3', 'SwitchLights', 'KnobPull', 'RadioKnobVolume', 'RadioKnobTune',
       'CBKnobSquelch', 'CBMic', 'CBCord', 'TurnStalk', 'PedalClutch', 'PedalBrake', 'PedalGas', 'GearLever',
       'TransferLever', 'WiperL', 'WiperR')
BODY = ('Body', 'WheelFL', 'WheelFR', 'WheelRL', 'WheelRR', 'SpareWheel')
PARTS = {'SM_Jeep2_' + suffix for suffix in CAB + BODY}   # the same list as JEEP2 in S47TripoFleet.cpp


def plan(path):
    data = fleet.make_plan(path, {'jeep2'})
    model = data['models'][0]
    fleet.require({p['name'] for p in model['parts']} == PARTS, 'Jeep 2 import must contain exactly the parts the game binds',
                  sorted({p['name'] for p in model['parts']} ^ PARTS))
    for row in model['materials']:
        fleet.require(row['name'].startswith(('M_Jeep2_', 'MI_JeepMirrorGlass_')), 'Foreign material in the Jeep 2 delivery', row['name'])
    anchors_path = Path(model['root']) / 'anchors.json'
    fleet.require(anchors_path.is_file(), 'Missing Jeep 2 anchors')
    anchors = json.loads(anchors_path.read_text())
    fleet.require(anchors['driver_eye_three_m'] == [-.41, 1.70, .65] and anchors['wheel']['hub_three_m'] == [-.41, 1.29, .08],
                  'Cab frame differs from the truck controller')
    for part in model['parts']:
        fleet.require(part['pivot_three_m'] == anchors['parts'][part['name']]['pivot_three_m'], 'Pivot differs from anchors', part['name'])
    data['runtime_notes'] = {
        'parts': sorted(PARTS), 'anchors': str(anchors_path),
        'pivots_three_m': {p['name']: p['pivot_three_m'] for p in model['parts']},
        'live_faces': 'Speed/Fuel/Temp/Radio faces receive the live MGauge MID at runtime; UVs crop the same DashRT.',
        'fallback': 'S47TripoFleet.cpp keeps the previous Jeep until every Jeep 2 mesh loads.'}
    return data


def main():
    if 'unreal' in sys.modules or os.environ.get('S47_JEEP2_APPLY') == '1':
        fleet.require(os.environ.get('S47_JEEP2_APPLY') == '1', 'Native Jeep 2 import needs the explicit apply flag')
        filename = os.environ.get('S47_JEEP2_MANIFEST'); report = os.environ.get('S47_JEEP2_REPORT')
        fleet.require(filename and report, 'Set the private Jeep 2 manifest and report paths')
        fleet.import_candidates(plan(filename), report)
    else:
        parser = argparse.ArgumentParser(description=__doc__); parser.add_argument('--manifest', required=True)
        args = parser.parse_args(); data = plan(args.manifest)
        print(json.dumps({'status': 'PLAN_ONLY', 'parts': data['runtime_notes']['parts'],
                          'materials': [row['name'] for row in data['models'][0]['materials']],
                          'pivots_three_m': data['runtime_notes']['pivots_three_m']}, indent=1))


if __name__ == '__main__': main()
