#!/bin/bash
# MODEL-LIFT-20261207: the strip pass (prepare_backyard.py --lift) through the Blender queue. Not run by the integration agent.
#   bash run_strip.sh [OUT]     OUT default ~/scratch-bm/night-20261207/lift/backyard
# Writes SM_CalicheBackyard(.fbx, _NoRegularPump) exactly as before, and beside them SM_CalicheBackyard_Lift.fbx,
# SM_CalicheBackyard_NoRegularPump_Lift.fbx and SM_CalicheOld_Counter/_Gondola/_Cooler/_Tubes.fbx, and for wave 2 (8 Dec) SM_CalicheOld_Doors/_Canopy/_Pumps/_PumpRegular/_Goods.fbx, and for wave 5 (8 Dec) SM_CalicheOld_CarLift/_ShopKit/_SodaMachine/_BayKit.fbx, and for wave 6 (8 Dec, SIGNS) SM_CalicheOld_StoreFront/_StationSigns.fbx; log in OUT/strip.log.
# Waits for BLENDER_OK (no Blender during a delivery: the guard stops on any Blender process) and goes through q.py.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
OUT=${1:-$HOME/scratch-bm/night-20261207/lift/backyard}
BLEND=$HOME/Assets/signal47-free/own/gas_station/s47_gas_station.blend
OK=$HOME/scratch-bm/night-20261207/BLENDER_OK
mkdir -p "$OUT"
until [ -e "$OK" ]; do echo "run_strip: waiting for $OK"; sleep 30; done
python3 "$HOME/.claude/skills/signal47-nattskift/scripts/q.py" blender -b --factory-startup -P "$HERE/../prepare_backyard.py" -- \
  "$BLEND" "$OUT/SM_CalicheBackyard.fbx" --lift 2>&1 | tee "$OUT/strip.log"
grep -E "^Lift (strip|old part)" "$OUT/strip.log"
ls -la "$OUT"/*.fbx
