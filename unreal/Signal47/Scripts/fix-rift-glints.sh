#!/bin/bash
# PLAY-1127-D: rebuild NS_S47_Rift, whose Glints emitter never compiled (one heavy Unreal job; never while Tom plays).
#
# Cause (read from the asset): NS_S47_Rift.uasset (d57e01b1f, 16 Nov) still holds Glints' first HLSL, with smoothstep(); the CPU Vector
# VM has no smoothstep, so Glints is an invalid emitter, and UNiagaraSystem::IsValid is false for the whole system (an enabled emitter
# allowed by scalability that is not valid). Every game log says "fx pass .../NS_S47_Rift invalid: ... [Glints cpu INVALID] [Dust cpu
# valid] [Warp cpu valid] [Flash cpu valid]" and "absent; its owner draws as before": the shade and glimpse bodies come and go with no
# rift. A runtime switch cannot help: FNiagaraSystemInstance::Activate refuses an invalid system, and UNiagaraComponent::SetEmitterEnable
# does not change what IsValid says (cooked: bIsValidCached at load). import_glow.py writes the smoothstep out since 16 Nov
# (t*t*(3-2t)), but it never deletes a system that exists, so the broken one stayed. This deletes it in one run and builds it in the next
# (Tools/fx/README.md: deleting and making in one run crashed the editor), then checks the compile (per script) and the bytes.
#
# Use, from a full checkout with the editor target built, nothing else of Unreal running:
#   bash unreal/Signal47/Scripts/fix-rift-glints.sh [PROJECT_DIR]      (default: this script's project, unreal/Signal47)
# Then commit the one asset by name (Git LFS), e.g. in the main copy:
#   git add unreal/Signal47/Content/Signal47/FX/NS_S47_Rift.uasset && git commit -m "PLAY-1127-D: NS_S47_Rift bygget på nytt (Glints)"
# and look for "fx pass /Game/Signal47/FX/NS_S47_Rift.NS_S47_Rift present" in the next game log.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
D="$(cd "${1:-$HERE/..}" && pwd)"
FX="$D/Tools/fx"
ASSET="$D/Content/Signal47/FX/NS_S47_Rift.uasset"
[ -f "$FX/import.sh" ] || { echo "S47 rift fix: no $FX/import.sh (run it from a full checkout)"; exit 2; }
python3 "$D/Scripts/unreal_guard.py" require-idle
python3 "$FX/check_contract.py"
if [ -f "$ASSET" ] && ! grep -aq smoothstep "$ASSET"; then
  echo "S47 rift fix: $ASSET has no smoothstep already; only the check"
  S47_FX_VERIFY_ONLY=1 bash "$FX/import.sh" import_glow.py
  exit 0
fi
cp -a "$ASSET" "${S47_RIFT_BACKUP:-$HOME/scratch-bm/NS_S47_Rift.before-PLAY-1127-D.uasset}" 2>/dev/null || true
S47_FX_DELETE=NS_S47_Rift bash "$FX/import.sh" delete_fx.py
bash "$FX/import.sh" import_glow.py   # NS_S47_Glow and NS_S47_BeamDust exist and are kept; NS_S47_Rift is made and checked
[ -f "$ASSET" ] || { echo "S47 rift fix: FAIL, $ASSET was not written"; exit 1; }
if grep -aq smoothstep "$ASSET"; then echo "S47 rift fix: FAIL, the new asset still holds smoothstep"; exit 1; fi
echo "S47 rift fix: PASS, NS_S47_Rift rebuilt (Glints, Dust, Warp, Flash compiled); commit $ASSET by name"
