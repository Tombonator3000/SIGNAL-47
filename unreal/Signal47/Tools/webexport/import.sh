#!/bin/bash
# Rebuilds the web game's scene in Unreal: imports the exported scene in OUT (import_web.py).
# WEB-OUT-20261118: Tom removed the web version from the repository on 18 November 2026. The export in OUT
# (outside Git) is what the game's /Game/Web and Content/WebData are made from; it is imported as it is.
# To export it afresh, check out the web version from history (git worktree add <dir> 22addd5e0; its web/
# needs npm, the signal47 venv with Playwright and the private SIGNAL-47-assets clone) and set S47_WEB_SRC=<dir>/web.
# Needs the editor target built.
# Usage: [S47_WEB_SRC=<old web/>] Tools/webexport/import.sh [OUT]   (default ~/scratch-bm/Signal47-web)
set -euo pipefail
UE_ROOT=${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.8.4}
D="$(cd "$(dirname "$0")/../.." && pwd)"
OUT=${1:-$HOME/scratch-bm/Signal47-web}
if [ -n "${S47_WEB_SRC:-}" ]; then
  WEB="$(cd "$S47_WEB_SRC" && pwd)"
  (cd "$WEB" && npm run build:single >/dev/null)
  (cd "$WEB" && S47_WEB_SRC="$WEB" S47_GPU=1 "$HOME/.venvs/signal47/bin/python" "$D/Tools/webexport/export.py" "$OUT")
else
  [ -f "$OUT/manifest.json" ] || { echo "S47: no export in $OUT and no S47_WEB_SRC (the web version is gone from the repository; see the head of this script)" >&2; exit 1; }
  echo "S47: importing the existing export in $OUT (no S47_WEB_SRC: not exported afresh)"
fi
S47_WEB="$OUT" "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor-Cmd" "$D/Signal47.uproject" -run=pythonscript -script="$D/Tools/webexport/import_web.py" -unattended -nullrhi -nosplash 2>&1 | grep "S47WEB\|Traceback\|Error:" | sort -u
# A new import writes /Game/Web/Geo afresh without CPU copies. The runtime clones a few generated batches without old geometry
# (wires, the ranch, the farm, the office, the arrival, the street lamps' old poles) and needs their CPU data; without it each keeps
# the old geometry and warns. Each script changes only allow_cpu_access. Tools/radiowoman/prepare_cpu.py needs its private sources
# and is run by hand (its README).
for PREP in highwaypower highwayranch farmworld office saroarrival streetlamps sarofixes; do
  "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor-Cmd" "$D/Signal47.uproject" -run=pythonscript -script="$D/Tools/$PREP/prepare_cpu.py" -unattended -nullrhi -nosplash 2>&1 | grep "_CPU_PASS\|Traceback\|Error:" | sort -u
done
# the notebook's kit drawings and portraits (Content/WebData/art)
python3 "$D/Tools/webexport/notebook_art.py"
