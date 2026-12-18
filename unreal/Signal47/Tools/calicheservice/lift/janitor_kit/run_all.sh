#!/bin/bash
# Hele løypa: kart (numpy, uten Blender) -> mesh, FBX, kontroll og bilder i ETT Blender-kall gjennom køen -> config.
# Bruk: run_all.sh [bilder ...]      S47_JK_SKIP_PAINT=1 hopper over malingen
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="${S47_LIFT_JK:-$HOME/scratch-bm/night-20261207/lift/janitor_kit/out}"
PY="${S47_LIFT_PY:-$HOME/scratch-bm/night-20261207/lift/cooler_wall/venv/bin/python}"
OK="$HOME/scratch-bm/night-20261207/BLENDER_OK"
Q="$HOME/.claude/skills/signal47-nattskift/scripts/q.py"
cd "$HERE"
mkdir -p "$OUT"
if [ "${S47_JK_SKIP_PAINT:-0}" != 1 ]; then "$PY" paint_janitor.py "$OUT" > "$OUT/paint.log" 2>&1; tail -1 "$OUT/paint.log"; fi
until [ -e "$OK" ]; do sleep 30; done
python3 "$Q" blender -b --factory-startup -P build_janitor.py -P preview_janitor.py -- "$OUT" "$@" > "$OUT/build.log" 2>&1 || true
grep -E "^@@|Traceback|Error|error:" "$OUT/build.log" || true
[ -f make_config.py ] && python3 make_config.py "$OUT" || true
