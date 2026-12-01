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
# import_glow.py also saves its shared materials (M_S47_FxGlow, FxStreak, FxDust, FxWarp) and force-saves the systems it keeps and
# checks (NS_S47_Glow, NS_S47_BeamDust). Those six tracked assets are put back from Git after the run (git checkout), so only
# NS_S47_Rift changes; S47_RIFT_KEEP_OTHERS=1 keeps what the run wrote. A failed run after the delete puts NS_S47_Rift back from Git.
# The asset as it was is first copied to ~/scratch-bm/rift-fix-<time>/ (the run stops if that copy is not there).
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
FXDIR="Content/Signal47/FX"
ASSET="$D/$FXDIR/NS_S47_Rift.uasset"
OTHERS=("$FXDIR/M_S47_FxGlow.uasset" "$FXDIR/M_S47_FxStreak.uasset" "$FXDIR/M_S47_FxDust.uasset" "$FXDIR/M_S47_FxWarp.uasset"
        "$FXDIR/NS_S47_Glow.uasset" "$FXDIR/NS_S47_BeamDust.uasset")
[ -f "$FX/import.sh" ] || { echo "S47 rift fix: no $FX/import.sh (run it from a full checkout)"; exit 2; }
[ -f "$ASSET" ] || { echo "S47 rift fix: no $ASSET to rebuild"; exit 2; }
python3 "$D/Scripts/unreal_guard.py" require-idle
python3 "$FX/check_contract.py"
if ! grep -aq smoothstep "$ASSET"; then
  echo "S47 rift fix: $ASSET has no smoothstep already; only the check"
  S47_FX_VERIFY_ONLY=1 bash "$FX/import.sh" import_glow.py
  exit 0
fi
BACKUP="${S47_RIFT_BACKUP_DIR:-$HOME/scratch-bm/rift-fix-$(date +%Y%m%d-%H%M%S)}"
mkdir -p "$BACKUP"
cp -a "$ASSET" "$BACKUP/NS_S47_Rift.uasset"
cmp -s "$ASSET" "$BACKUP/NS_S47_Rift.uasset" || { echo "S47 rift fix: FAIL, the backup $BACKUP/NS_S47_Rift.uasset is not there; nothing done"; exit 1; }
echo "S47 rift fix: backup $BACKUP/NS_S47_Rift.uasset"
restore() {
  echo "S47 rift fix: FAIL after the delete; NS_S47_Rift put back from Git"
  git -C "$D" checkout -- "$FXDIR/NS_S47_Rift.uasset" || cp -a "$BACKUP/NS_S47_Rift.uasset" "$ASSET"
}
# 1 Dec: in the commandlet EditorAssetLibrary.delete_asset returned True but left the package file on disk (and the
# registry still listed it), so the editor delete run cannot be trusted here. The asset is backed up above and tracked
# in Git, and nothing else references it by object, so the file is removed directly; import_glow.py then makes it anew.
rm -f "$ASSET"; [ ! -f "$ASSET" ] || { restore; exit 1; }
RC=0
bash "$FX/import.sh" import_glow.py || RC=$?   # NS_S47_Glow and NS_S47_BeamDust exist and are kept; NS_S47_Rift is made and checked
if [ "${S47_RIFT_KEEP_OTHERS:-0}" != "1" ]; then
  git -C "$D" checkout -- "${OTHERS[@]}"
  echo "S47 rift fix: the shared materials, NS_S47_Glow and NS_S47_BeamDust put back from Git (S47_RIFT_KEEP_OTHERS=1 keeps them)"
fi
if [ $RC -ne 0 ] || [ ! -f "$ASSET" ] || grep -aq smoothstep "$ASSET"; then
  [ $RC -ne 0 ] && echo "S47 rift fix: import_glow.py failed (rc $RC)"
  [ -f "$ASSET" ] && grep -aq smoothstep "$ASSET" && echo "S47 rift fix: the new asset still holds smoothstep"
  restore; exit 1
fi
echo "S47 rift fix: what changed under $FXDIR (git status --short):"
CHANGED=$(git -C "$D" status --short -- "$FXDIR")
echo "${CHANGED:-  (nothing)}"
OTHER=$(echo "$CHANGED" | grep -v "NS_S47_Rift.uasset" | grep . || true)
if [ -n "$OTHER" ]; then echo "S47 rift fix: NOTE, more than NS_S47_Rift changed (above); commit NS_S47_Rift.uasset alone unless you mean the rest"; fi
echo "S47 rift fix: PASS, NS_S47_Rift rebuilt (Glints, Dust, Warp, Flash compiled); commit $ASSET by name"
