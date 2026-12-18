#!/bin/bash
# Hele løypa for kjøleveggen: geometri/atlas -> AO-bake og FBX (Blender) -> kart (numpy) -> forhåndsvisning (Blender).
# Bruk: run_all.sh [bilder ...]   f.eks. run_all.sh front trekvart naer
# Blender går bare gjennom køen (q.py) og bare når BLENDER_OK finnes (BRIEF-MODEL.md).
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="${S47_LIFT_COOLER_WALL:-$HOME/scratch-bm/night-20261207/lift/cooler_wall/out}"
PY="${S47_LIFT_PY:-$OUT/../venv/bin/python}"        # vanlig Python med numpy og Pillow
OK="$HOME/scratch-bm/night-20261207/BLENDER_OK"
Q="$HOME/.claude/skills/signal47-nattskift/scripts/q.py"
B="$HOME/.local/bin/blender"
cd "$HERE"
python3 cooler_geom.py "$OUT/cooler_atlas.json"
until [ -e "$OK" ]; do sleep 30; done
python3 "$Q" "$B" -b --factory-startup -P build_cooler_wall.py -P verify_cooler.py -- "$OUT" --ao > "$OUT/build.log" 2>&1
grep -E "^AO |tid |Traceback|Error" "$OUT/build.log" || true
"$PY" paint_cooler.py "$OUT" > "$OUT/paint.log" 2>&1
python3 make_config.py "$OUT"
until [ -e "$OK" ]; do sleep 30; done
python3 "$Q" "$B" -b --factory-startup "$OUT/cooler_wall.blend" -P preview_cooler.py -- "$HERE/preview" "$@" > "$OUT/preview.log" 2>&1
grep -E "skrev|Traceback|Error" "$OUT/preview.log" || true
