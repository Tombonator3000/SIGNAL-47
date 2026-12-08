#!/bin/bash
# Ett kall for begge settene: maler (venv), Blender gjennom koeen (FBX, kontroll, forhaandsvisning), gloed paa nattbildene.
#   ./run_all.sh [build,check,preview] [visninger]
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
V=${S47_LIFT_VENV:-$HOME/scratch-bm/night-20261207/lift/cooler_wall/venv}/bin/python
SF=$HOME/scratch-bm/night-20261207/lift/storefront/out
NE=$HOME/scratch-bm/night-20261207/lift/neon_signs/out
STAGES=${1:-build,check,preview}
if [ -z "$SKIP_PAINT" ]; then
  $V "$HERE/paint_storefront.py" "$SF" > "$SF/paint.log" 2>&1
  $V "$HERE/../neon_signs/paint_neon.py" "$NE" > "$NE/paint.log" 2>&1
fi
[ -e $HOME/scratch-bm/night-20261207/BLENDER_OK ] || { echo "BLENDER_OK mangler"; exit 3; }
rm -rf "$SF/preview_raw"
python3 $HOME/.claude/skills/signal47-nattskift/scripts/q.py blender -b --factory-startup -P "$HERE/lift2_blender.py" -- "$STAGES" "$SF" "$NE" $2 > "$SF/blender.log" 2>&1 || true
grep -E "@@|Error|Traceback|error" "$SF/blender.log" | head -60
if [ -d "$SF/preview_raw" ]; then $V "$HERE/post_bloom.py" "$SF/preview_raw" "$HERE/preview" "$HERE/../neon_signs/preview"; fi
