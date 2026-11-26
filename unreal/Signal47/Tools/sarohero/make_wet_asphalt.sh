#!/bin/bash
# Builds /Game/Licensed/Fab20261116/Asphalt/M_SaroHero_AsphaltWet (make_wet_asphalt.py) headless and checks its report.
# One heavy Unreal job at a time: run it through the queue (q.py). The commandlet can hang after it is done, so it is held to a
# timeout; the report decides, not the exit code. The real RHI, so the shaders are in the derived-data cache for the game.
set -uo pipefail
UE_ROOT=${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.8.4}
PROJECT_ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
WORK=${S47_SAROHERO_WORK:-$HOME/scratch-bm/saro-hero-20261126/logs}
mkdir -p "$WORK"
REPORT="$WORK/make_wet_asphalt.$(date +%Y%m%d-%H%M%S).json"
S47_SAROHERO_REPORT="$REPORT" timeout "${S47_SAROHERO_TIMEOUT:-420}" "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT_ROOT/Signal47.uproject" \
 -run=pythonscript -script="$PROJECT_ROOT/Tools/sarohero/make_wet_asphalt.py" -unattended -nullrhi -nosplash -NoSound > "${REPORT%.json}.log" 2>&1 < /dev/null
python3 - "$REPORT" <<'PY'
import json, sys
r = json.load(open(sys.argv[1]))
print('S47 SAROHERO wet asphalt', r.get('status'), len(r['checks']), 'checks', r.get('asset'), sys.argv[1])
for c in r['checks']:
    if not c['pass']: print('  FAIL', c['name'], c.get('detail'))
if r.get('error'): print(r['error'])
sys.exit(0 if r.get('status') == 'PASS' else 1)
PY
