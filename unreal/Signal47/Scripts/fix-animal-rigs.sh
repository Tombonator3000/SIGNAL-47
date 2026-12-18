#!/bin/bash
# PLAY-1127-D: import the farm dog and the coyote again with their node transforms baked in, so S47Animals shows the rigs
# (one heavy Unreal job at a time; never while Tom plays). Logs: ~/scratch-bm/Signal47-animals-{import,check}-<time>.log.
# import_animals.py copies /Game/Free/Animals/<Animal> to ~/scratch-bm/animals-before-<time>/ before it deletes it, and puts it back if
# the import fails; a bake whose frames do not agree stops before anything is deleted.
#
# Cause (from the game log and the glTF files, Scripts/tests/test_glb_skin_bake.py): "S47: animals Dog rig not shown: the mesh and its
# skeleton are in different frames (paws 38 % and head 39 % up the mesh; 38936 units along up)", the coyote 54 % and 54 %. Both files
# carry rotation -90 deg about x and scale 100 on the armature node and on the skinned mesh node; the import put the mesh node's on the
# vertices, the skeleton (from the inverse bind matrices) has none, so the body stands a quarter turned and far too big round its
# bones, and RigFramesAgree refuses it (as it should: animated, it swept through the ground, PT-FARM-GROUND-20261109).
#
# Steps: 1. Tools/animals/import_animals.sh (bakes each glb with Scripts/glb_skin_bake.py first, S47_ANIMALS_BAKE_NODES 1, and refuses
# a bake whose frames do not agree; deletes and remakes /Game/Free/Animals/<Animal>); 2. Tools/animals/set_material_usage.py (skeletal
# usage on the new material instances: /Game/Free is outside Git, so it is redone after every import); 3. Tools/animals/check_rig.py
# (read only: "ONE FRAME" for both). /Game/Free is gitignored and always cooked (DefaultGame.ini): nothing to commit; the next package
# carries it. In game: "S47: animals Dog rigged: ..." and RigReport's "rigged".
#   bash unreal/Signal47/Scripts/fix-animal-rigs.sh [PROJECT_DIR]      (default: this script's project, unreal/Signal47)
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
D="$(cd "${1:-$HERE/..}" && pwd)"
UE_ROOT=${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.9.0}
python3 -IB "$(dirname "$0")/check_engine.py" "$D/Signal47.uproject" "$UE_ROOT" || exit 1
A="$D/Tools/animals"
STAMP=$(date +%Y%m%d-%H%M%S)
IMPORT_LOG=$HOME/scratch-bm/Signal47-animals-import-$STAMP.log
LOG=${S47_ANIMALS_FIX_LOG:-$HOME/scratch-bm/Signal47-animals-check-$STAMP.log}
[ "$(realpath -m "$LOG")" != "$(realpath -m "$IMPORT_LOG")" ] || { echo "S47 animal rigs: the check log is the import log ($LOG)"; exit 2; }
for f in "$A/import_animals.sh" "$A/import_animals.py" "$A/set_material_usage.py" "$A/check_rig.py" "$HERE/glb_skin_bake.py" "$HERE/tests/test_glb_skin_bake.py"; do
  [ -f "$f" ] || { echo "S47 animal rigs: no $f (run it from a full checkout with this branch)"; exit 2; }
done
grep -q "S47_ANIMALS_BAKE_NODES" "$A/import_animals.py" || { echo "S47 animal rigs: $A/import_animals.py has no bake step (old branch?)"; exit 2; }
for f in "$A"/src/quaternius_husky.glb "$A"/src/quaternius_wolf.glb; do
  [ "$(head -c 4 "$f")" = "glTF" ] || { echo "S47 animal rigs: $f is not a glb here (git lfs pull first)"; exit 2; }
done
python3 "$HERE/tests/test_glb_skin_bake.py"
python3 "$D/Scripts/unreal_guard.py" require-idle
S47_ANIMALS_BAKE_NODES=1 S47_ANIMALS_LOG="$IMPORT_LOG" bash "$A/import_animals.sh" "$D"
run() { "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor-Cmd" "$D/Signal47.uproject" -run=pythonscript -script="$1" -unattended -nullrhi -nosplash 2>&1 | tee -a "$LOG" | grep -o "$2.*" | awk '!seen[$0]++' || true; }
: > "$LOG"
run "$A/set_material_usage.py" S47USAGE
run "$A/check_rig.py" S47RIGCHECK
if grep -q "DIFFERENT FRAMES" "$LOG"; then echo "S47 animal rigs: FAIL, check_rig.py still finds different frames ($LOG)"; exit 1; fi
grep -q "ONE FRAME" "$LOG" || { echo "S47 animal rigs: FAIL, check_rig.py said nothing about the frames ($LOG)"; exit 1; }
echo "S47 animal rigs: PASS (one frame, usage set); /Game/Free is outside Git, the next package carries it"
