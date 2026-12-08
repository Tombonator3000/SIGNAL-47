#!/bin/bash
# Hele lopet for pumpeoya. Hvert Blender-kall gaar gjennom koen (q.py) og venter paa BLENDER_OK.
#   ./run_all.sh [mal bygg mal bilder config ...]     (uten argumenter: mal bygg mal bilder config)
# mal = pump_paint.py (utenfor Blender), bygg = nett + AO + FBX + kontroll, bilder = forhandsvisning, config = JSON-kontrakten.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="${S47_LIFT_PUMP:-$HOME/scratch-bm/night-20261207/lift/pump_island/out}"
OK="$HOME/scratch-bm/night-20261207/BLENDER_OK"
PY="$HOME/scratch-bm/night-20261207/lift/cooler_wall/venv/bin/python"
Q="python3 $HOME/.claude/skills/signal47-nattskift/scripts/q.py"
B() { until [ -e "$OK" ]; do sleep 30; done; $Q blender -b --factory-startup "$@" 2>&1 | grep -a "\[pump\|\[preview\|Error\|Traceback\|  File\|assert" | cut -c1-600 ; }
cd "$HERE"
for s in ${*:-mal bygg mal bilder config}; do case $s in
  mal)    "$PY" pump_paint.py "$OUT" ;;
  bygg)   B -P build_pump_island.py -- "$OUT" ;;
  bilder) B "$OUT/pump_island.blend" -P preview_pump_island.py -- "$HERE/preview" ;;
  qa)     cp "$OUT/pump_island.blend" "$OUT/qa_copy.blend"
          QA_OUT="$OUT/qa" $Q blender -b --factory-startup "$OUT/qa_copy.blend" -P "$HOME/.claude/skills/blender-skills/scripts/run_qa.py" -- pump_island "$OUT/SM_CalicheLift_Dispenser.fbx" "$OUT/SM_CalicheLift_PumpIsland.fbx" 2>&1 | grep -a "QA\|SHIP\|WARN\|FAIL\|Error\|Traceback" | cut -c1-400
          rm -f "$OUT/qa_copy.blend" ;;
  config) python3 make_config.py "$OUT" ;;
esac; done
