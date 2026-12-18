#!/bin/bash
# ANYMACHINE-20261120 object 2: import the AnyMachine dish into /Game/RadioArray/AnyDish.
# Run from anywhere; imports into the project at S47_PROJECT (default: the main copy). Blocks while
# Unreal runs (unreal_guard). The FBX and textures come from ANYDISH_OUT (outside Git).
set -euo pipefail
UE_ROOT=${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.8.4}
PROJECT_ROOT=${S47_PROJECT:-$HOME/SIGNAL-47/unreal/Signal47}
HERE="$(cd "$(dirname "$0")" && pwd)"
export ANYDISH_OUT=${ANYDISH_OUT:-$HOME/scratch-bm/anymachine-dish}
export ANYDISH_REPORT=${ANYDISH_REPORT:-$ANYDISH_OUT/reports/unreal-import.json}
python3 "$PROJECT_ROOT/Scripts/unreal_guard.py" require-idle
test -f "$ANYDISH_OUT/exports/manifest.json"
"$UE_ROOT/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT_ROOT/Signal47.uproject" \
 -run=pythonscript -script="$HERE/import_anydish.py" \
 -unattended -nullrhi -nosplash -NoSound \
 '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0' \
 > "$ANYDISH_OUT/logs/unreal-import.log" 2>&1
python3 - "$ANYDISH_REPORT" <<'PY'
import json, sys
r = json.load(open(sys.argv[1]))
assert r['status'] == 'PASS', r.get('error', r)
assert all(c['pass'] for c in r['checks']), r
for m in r['meshes']:
    print(m['name'], 'tris', m['triangles'], 'size cm', [round(x, 1) for x in m['size_cm']])
print('ANYDISH IMPORT PASS ->', sys.argv[1])
PY
