#!/bin/bash
# ARRAY-MINI round 2: the junction box minigames' photo art into /Game/Signal47/ArrayMini.
# make_assets.py (plain Python + Pillow) cuts the parts from unreal/ArtSource/ArrayMini/src; this imports the four PNGs.
# Needs the editor target built and no editor of this project running. Run through q.py (one engine job at a time).
set -euo pipefail
UE_ROOT=${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.8.4}
D="$(cd "$(dirname "$0")/../.." && pwd)"
python3 "$D/Scripts/unreal_guard.py" require-idle
python3 -I "$D/Tools/arraymini/make_assets.py"
rm -f "$D/Saved/arraymini-import.json"
nice -n 10 "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor-Cmd" "$D/Signal47.uproject" -run=pythonscript -script="$D/Tools/arraymini/import_assets.py" -unattended -nullrhi -nosplash 2>&1 | grep -o "S47ARRAYMINI.*\|Traceback.*\|Error:.*" | awk '!seen[$0]++' || true
grep -q '"pass": true' "$D/Saved/arraymini-import.json" && echo "arraymini: imported, see Saved/arraymini-import.json" || { echo "arraymini: import FAILED"; exit 1; }
