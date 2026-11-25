#!/bin/bash
# ROCK-STRIPS-BAKED-20261125: bake_rock_strips.py (read-only in the project) in the editor, one heavy Unreal job at a time:
#   S47_PROJECT_ROOT=<project with the private kit and Fab20261116> python3 ~/.claude/skills/signal47-nattskift/scripts/q.py bash Tools/routenature/run_bake_rock_strips.sh
# Writes Config/Walk/rock_strips.json of the checkout this script is in (S47_ROCK_STRIPS_OUT to change it); the OBJ go to
# S47_RN_WORK (default ~/scratch-bm/Signal47-rockstrips-20261125), never into the project.
set -euo pipefail
UE_ROOT=${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.8.4}
HERE="$(cd "$(dirname "$0")" && pwd)"
PROJECT_ROOT=${S47_PROJECT_ROOT:-"$(cd "$HERE/../.." && pwd)"}
export S47_ROCK_STRIPS_OUT=${S47_ROCK_STRIPS_OUT:-"$(cd "$HERE/../.." && pwd)/Config/Walk/rock_strips.json"}
export S47_RN_WORK=${S47_RN_WORK:-$HOME/scratch-bm/Signal47-rockstrips-20261125}
mkdir -p "$S47_RN_WORK" "$(dirname "$S47_ROCK_STRIPS_OUT")"
LOG=$S47_RN_WORK/bake_rock_strips.log; : > "$LOG"
python3 "$PROJECT_ROOT/Scripts/unreal_guard.py" require-idle
"$UE_ROOT/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT_ROOT/Signal47.uproject" -run=pythonscript \
  -script="$HERE/bake_rock_strips.py" -unattended -nullrhi -nosplash -NoSound >> "$LOG" 2>&1 || true
grep -E 'S47 ROCK STRIPS|Traceback|Error:' "$LOG" | tail -30
if grep -q 'S47 ROCK STRIPS -> ' "$LOG" && ! grep -q 'Traceback\|S47 ROCK STRIPS FAIL' "$LOG"; then echo "ROCK STRIPS PASS ($S47_ROCK_STRIPS_OUT)"; else echo "ROCK STRIPS FAIL ($LOG)" >&2; exit 1; fi
