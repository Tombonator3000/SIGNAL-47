#!/bin/bash
# Hele lopet for kassedisken: bygg (AO + maling + FBX), les tilbake, QA, forhandsvisning, kontraktfil.
# Hvert Blender-kall gar gjennom koen (q.py) og venter pa BLENDER_OK.  Bruk: ./run_all.sh [bygg|sjekk|bilder ...]
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="${S47_LIFT_COUNTER:-$HOME/scratch-bm/night-20261207/lift/counter/out}"
OK="$HOME/scratch-bm/night-20261207/BLENDER_OK"
Q="python3 $HOME/.claude/skills/signal47-nattskift/scripts/q.py"
B() { until [ -e "$OK" ]; do sleep 30; done; $Q blender -b --factory-startup "$@" 2>&1 | grep -a "counter \|preview\|@@\|Error\|Traceback\|  File\|assert" ; }
STEPS="${*:-bygg sjekk bilder}"
cd "$HERE"
for s in $STEPS; do case $s in
  bygg)   B -P build_counter.py -- "$OUT" && python3 make_config.py "$OUT" ;;
  sjekk)  B -P verify_counter.py -- "$OUT" | cut -c1-300
          cp "$OUT/counter.blend" "$OUT/qa_copy.blend"
          QA_OUT="$OUT/qa" B "$OUT/qa_copy.blend" -P "$HOME/.claude/skills/blender-skills/scripts/run_qa.py" -- counter "$OUT/SM_CalicheLift_Counter.fbx" "$OUT/SM_CalicheLift_CandyRack.fbx"
          rm -f "$OUT/qa_copy.blend" ;;
  bilder) B "$OUT/counter.blend" -P preview_counter.py -- "$HERE/preview" ;;
esac; done
