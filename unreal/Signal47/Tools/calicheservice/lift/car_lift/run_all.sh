#!/bin/bash
# Hele lopet for bilheisen. Blender gaar gjennom koen (q.py) og venter paa BLENDER_OK og paa at spillet ikke kjorer.
#   ./run_all.sh [flagg til build_car_lift.py, f.eks. --noao --views=front,armer]
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="${S47_LIFT_CAR:-$HOME/scratch-bm/night-20261207/lift/car_lift/out}"
OK="$HOME/scratch-bm/night-20261207/BLENDER_OK"
until [ -e "$OK" ]; do sleep 30; done
while pgrep -x Signal47 >/dev/null; do sleep 30; done
python3 "$HOME/.claude/skills/signal47-nattskift/scripts/q.py" blender -b --factory-startup -P "$HERE/build_car_lift.py" -- "$OUT" "$@" 2>&1 \
  | grep -a "\[lift\|\[paint\|Error\|Traceback\|  File\|assert\|q.py" | cut -c1-900 | tee "$OUT/build.log"
python3 "$HERE/make_config.py" "$OUT" 2>&1 | tail -3
