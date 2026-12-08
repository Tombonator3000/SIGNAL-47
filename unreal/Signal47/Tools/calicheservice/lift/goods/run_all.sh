#!/bin/bash
# Hele løypa for varene: kart (numpy) -> mesh, FBX og bilder (Blender) -> config med målte tall.
# Bruk: run_all.sh [bilder ...]   f.eks. run_all.sh front trekvart naer gondol kjoler kartong
# Blender går bare gjennom køen (q.py) og bare når BLENDER_OK finnes (BRIEF-MODEL.md).
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="${S47_LIFT_GOODS:-$HOME/scratch-bm/night-20261207/lift/goods/out}"
PY="${S47_LIFT_PY:-$HOME/scratch-bm/night-20261207/lift/cooler_wall/venv/bin/python}"   # vanlig Python med numpy og Pillow
OK="$HOME/scratch-bm/night-20261207/BLENDER_OK"
Q="$HOME/.claude/skills/signal47-nattskift/scripts/q.py"
B="$HOME/.local/bin/blender"
cd "$HERE"
mkdir -p "$OUT"
if [ "${S47_GOODS_SKIP_PAINT:-0}" != 1 ]; then "$PY" paint_goods.py "$OUT" > "$OUT/paint.log" 2>&1; tail -1 "$OUT/paint.log"; fi
python3 make_config.py "$OUT" > /dev/null
until [ -e "$OK" ]; do sleep 30; done
python3 "$Q" "$B" -b --factory-startup -P build_goods.py -P preview_goods.py -- "$OUT" "$@" > "$OUT/build.log" 2>&1 || true
grep -E "^@@|Traceback|Error|error:" "$OUT/build.log" || true
python3 make_config.py "$OUT"
# QA fra blender-skills (egen kjøring gjennom køen): tall for alle mesh i goods.blend og én FBX lest tilbake
if [ "${S47_GOODS_QA:-0}" = 1 ]; then
  until [ -e "$OK" ]; do sleep 30; done
  QA_OUT="$OUT/qa" python3 "$Q" "$B" -b --factory-startup "$OUT/goods.blend" -P "$HOME/.claude/skills/blender-skills/scripts/run_qa.py" -- goods "$OUT/SM_CalicheLift_Goods_MotorOilCan.fbx" "$OUT/SM_CalicheLift_Goods_CartonOpen_Motor.fbx" > "$OUT/qa.log" 2>&1 || true
  grep -E "@@DONE@@|Traceback|Error" "$OUT/qa.log" || true
fi
