"""Import the original Jeep 2 (cab, body, wheels) as candidate assets. Root runs it in an engine window.

Plan outside Unreal:
  python3 import_jeep2.py --manifest ~/scratch-bm/jeep-model-20261117/delivery/manifest.json
Editor (never while Tom plays or a delivery packages): S47_JEEP2_MANIFEST, S47_JEEP2_APPLY=1 and
S47_JEEP2_REPORT=/private/native-import.json, then
  UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=Tools/tripofleet/import_jeep2.py
      -EnablePlugins=GeometryScripting -unattended -nullrhi -nosplash
Refuses (both modes) while ~/scratch-bm/mergegate/DELIVERING exists or another UnrealEditor/RunUAT runs.
Assets land only in /Game/Licensed/TripoFleet/jeep2 (Content/Licensed is git-ignored). The game binds them only when every part is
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
# r9 (18 November): the lamps the station can buy, each a part of its own. The game shows one only when it is owned
# (JEEP2_AUX in S47TripoFleet.cpp, FS47Fleet::SetAuxLamps); the stock truck installs without them.
AUX = ('RoofBar', 'DrivingLamps')
PARTS = {'SM_Jeep2_' + suffix for suffix in CAB + BODY + AUX}   # 36: the same lists as JEEP2 and JEEP2_AUX in S47TripoFleet.cpp
FOLDER = fleet.DEST + '/jeep2'   # the only package path this importer writes (Content/Licensed is git-ignored)
DELIVERING = Path.home() / 'scratch-bm/mergegate/DELIVERING'
ENGINE_TOOLS = ('UnrealEditor', 'RunUAT', 'AutomationTool')


def engine_busy():
    """Other Unreal editors or RunUAT jobs on the machine (this process and its parents excluded)."""
    mine, pid = set(), os.getpid()
    while pid > 1 and pid not in mine:
        mine.add(pid)
        try:
            pid = int(Path('/proc/%d/stat' % pid).read_text().rsplit(')', 1)[1].split()[1])
        except (OSError, ValueError, IndexError):
            break
    busy = []
    for entry in Path('/proc').iterdir():
        if not entry.name.isdigit() or int(entry.name) in mine:
            continue
        try:
            argv = (entry / 'cmdline').read_bytes().split(b'\0')[:2]
        except OSError:
            continue
        names = [os.path.basename(a.decode(errors='replace')) for a in argv if a]
        if any(n.startswith(ENGINE_TOOLS) for n in names):
            busy.append('%s %s' % (entry.name, ' '.join(names)))
    return busy


def guard():
    # never while a delivery packages (mergegate) or another engine job runs: one engine job at a time
    fleet.require(not DELIVERING.exists(), 'A delivery is packaging; Jeep 2 import refused', DELIVERING)
    busy = engine_busy()
    fleet.require(not busy, 'An Unreal editor or RunUAT job is running; Jeep 2 import refused', busy)


def plan(path):
    data = fleet.make_plan(path, {'jeep2'})
    model = data['models'][0]
    fleet.require(data['destination'] == fleet.DEST and all(p['asset_folder'] == FOLDER for p in model['parts']),
                  'Jeep 2 assets must land only in ' + FOLDER, sorted({p['asset_folder'] for p in model['parts']}))
    fleet.require({p['name'] for p in model['parts']} == PARTS, 'Jeep 2 import must contain exactly the parts the game binds',
                  sorted({p['name'] for p in model['parts']} ^ PARTS))
    for row in model['materials']:
        fleet.require(row['name'].startswith(('M_Jeep2_', 'MI_JeepMirrorGlass_')), 'Foreign material in the Jeep 2 delivery', row['name'])
    anchors_path = Path(model['root']) / 'anchors.json'
    fleet.require(anchors_path.is_file(), 'Missing Jeep 2 anchors')
    anchors = json.loads(anchors_path.read_text())
    fleet.require(anchors['driver_eye_three_m'] == [-.41, 1.70, .65] and anchors['wheel']['hub_three_m'] == [-.41, 1.29, .08],
                  'Cab frame differs from the truck controller')
    aux = anchors['body'].get('aux_lamps', {})
    fleet.require({row['part'] for row in aux.values()} == {'SM_Jeep2_' + suffix for suffix in AUX} and all(row['lamps_three_m'] for row in aux.values()),
                  'Bought lamp parts differ from the lamp anchors', sorted(aux))
    for part in model['parts']:
        fleet.require(part['pivot_three_m'] == anchors['parts'][part['name']]['pivot_three_m'], 'Pivot differs from anchors', part['name'])
    body_bounds = anchors['parts'].get('SM_Jeep2_Body', {}).get('bounds_blender_m')
    spare_bounds = anchors['parts'].get('SM_Jeep2_SpareWheel', {}).get('bounds_blender_m')
    rear_reach = {}
    if body_bounds:
        rear_reach['body_m'] = round(-body_bounds[0][1], 4)
    if spare_bounds:
        rear_reach['spare_m'] = round(-spare_bounds[0][1], 4)
    if rear_reach:
        rear_reach['max_m'] = round(max(rear_reach.values()), 4)
        rear_reach['within_half_length_2_12'] = rear_reach['max_m'] <= 2.12
    data['runtime_notes'] = {
        'parts': sorted(PARTS), 'anchors': str(anchors_path),
        'bought_lamps': {name: row['lamps_three_m'] for name, row in aux.items()},
        'pivots_three_m': {p['name']: p['pivot_three_m'] for p in model['parts']},
        'rear_reach_m': rear_reach,
        'live_faces': 'Speed/Fuel/Temp/Radio faces receive the live MGauge MID at runtime; UVs crop the same DashRT.',
        'fallback': 'S47TripoFleet.cpp keeps the previous Jeep until every Jeep 2 mesh loads.'}
    return data


def main():
    guard()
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
                          'pivots_three_m': data['runtime_notes']['pivots_three_m'],
                          'rear_reach_m': data['runtime_notes']['rear_reach_m']}, indent=1))


if __name__ == '__main__': main()
