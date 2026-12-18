#!/bin/bash
# Import build_toilet.py's output into /Game/SaroToiletV2 (run through q.py). PROJECT: a full checkout's unreal/Signal47.
set -euo pipefail
UE_ROOT=${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.8.4}
PROJECT=${PROJECT:-$HOME/SIGNAL-47/unreal/Signal47}
SRC=${S47_TOILETV2_SRC:-$HOME/scratch-bm/anyscene-20261125/toiletv2/full}
HERE="$(cd "$(dirname "$0")" && pwd)"
REPORT="$SRC/import-report.json"
S47_TOILETV2_SRC="$SRC" S47_TOILETV2_REPORT="$REPORT" "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT/Signal47.uproject" \
 -run=pythonscript -script="$HERE/import_assets.py" \
 -unattended -nullrhi -nosplash -NoSound '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0'
python3 - "$REPORT" <<'PY'
import json,sys
r=json.load(open(sys.argv[1]));assert r.get('status')=='PASS' and all(c['pass'] for c in r['checks']),r.get('error') or [c for c in r['checks'] if not c['pass']]
print('SAROTOILETV2 IMPORT PASS',len(r['meshes']),'meshes',len(r['created']),'assets',sys.argv[1])
PY
