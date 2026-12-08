#!/bin/bash
# DEATHANIM-20261208 (Night Shift, Tom 8 Dec): Epic's death and hit-reaction clips from Free100Animations (the template's
# Anims/Death and Anims/Rifle/HitReact, on SK_Mannequin) into SIGNAL / 47, then retargeted onto the eight Tripo townsfolk the
# Night Shift customers wear. Two steps in one call, one heavy Unreal job after the other (run the whole thing through q.py):
#   1. import: the folders in selection-deaths.json "copy" go into a new throwaway 5.8 project, migrate.py moves them to
#      /Game/Licensed/Free100 and checks them in a fresh process, and ONLY the "keep" folders (the two clip folders) are copied
#      into Content/Licensed/Free100 (the mesh, skeleton and materials are there already from ANIM-TRY; same source, same paths).
#   2. retarget: retarget.py in Signal47.uproject with S47_ANIMTRY_SELECTION=selection-deaths.json: IK rig and retargeter for each
#      role (the deputy's from ANIM-TRY are used as they are), A_F100_<role>_<clip> under Retargeted/<role>, then verify.
# Content/Licensed is git-ignored (licensed files never in the public repo): the script stops if Git would see them.
#   S47_PROJECT       the Signal47 project folder that gets the clips (default the main copy, ~/SIGNAL-47/unreal/Signal47; a
#                     worktree's Content is empty)
#   S47_FREE100_SRC   the unpacked pack (default as import.sh)
#   S47_ANIMTRY_WORK  a work folder (default ~/scratch-bm/animtry-deaths); it must not hold an earlier run
#   S47_DEATHS_STEP   all (default), import, retarget (S47_ANIMTRY_FORCE=1 to make the clips again) or verify
set -euo pipefail
UE_ROOT=${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.8.4}
EDITOR="$UE_ROOT/Engine/Binaries/Linux/UnrealEditor-Cmd"
HERE="$(cd "$(dirname "$0")" && pwd)"
PROJECT=${S47_PROJECT:-$HOME/SIGNAL-47/unreal/Signal47}
SRC=${S47_FREE100_SRC:-$HOME/Assets/signal47-free/_inbox/free100animations-20261111/unpacked/Free100Animations}
WORK=${S47_ANIMTRY_WORK:-$HOME/scratch-bm/animtry-deaths}
STEP=${S47_DEATHS_STEP:-all}
SEL="$HERE/selection-deaths.json"
DEST="$PROJECT/Content/Licensed/Free100"
export S47_ANIMTRY_SELECTION=selection-deaths.json
[ -f "$PROJECT/Signal47.uproject" ] || { echo "S47 DEATHS: no Signal47.uproject in $PROJECT" >&2; exit 2; }
[ -f "$DEST/Mannequins/Meshes/SK_Mannequin.uasset" ] || { echo "S47 DEATHS: $DEST has no mannequin; run import.sh (ANIM-TRY) first" >&2; exit 2; }
git -C "$PROJECT" check-ignore -q "$DEST/Mannequins/Anims/Death/MM_Death_Back_01.uasset" || { echo "S47 DEATHS: Content/Licensed is not ignored by Git; stop" >&2; exit 3; }
python3 "$PROJECT/Scripts/unreal_guard.py" require-idle
FREE=$(df -B1 --output=avail "$PROJECT/Content" | tail -1)
[ "$FREE" -gt $((101*1024*1024*1024)) ] || { echo "S47 DEATHS: under 101 GB free; stop" >&2; exit 5; }

if [ "$STEP" = all ] || [ "$STEP" = import ]; then
 [ -f "$SRC/Free100Animations.uproject" ] || { echo "S47 DEATHS: no unpacked project at $SRC" >&2; exit 2; }
 [ -e "$WORK/proj58" ] && { echo "S47 DEATHS: $WORK/proj58 is there from an earlier run; clear $WORK first" >&2; exit 4; }
 for keep in $(python3 -I -c 'import json,sys; print(" ".join(json.load(open(sys.argv[1]))["keep"]))' "$SEL"); do
  [ -e "$DEST/$keep" ] && { echo "S47 DEATHS: $DEST/$keep is there already; nothing is overwritten (S47_DEATHS_STEP=retarget to retarget only)" >&2; exit 4; }
 done
 mkdir -p "$WORK/proj58/Content"
 python3 -I -c 'import json,sys; [print(p) for p in json.load(open(sys.argv[1]))["copy"]]' "$SEL" | while read -r rel; do
  case "$rel" in *..*|/*) echo "S47 DEATHS: bad copy path $rel" >&2; exit 6;; esac
  mkdir -p "$WORK/proj58/Content/$(dirname "$rel")"
  cp -a --reflink=auto "$SRC/Content/$rel" "$WORK/proj58/Content/$rel"
 done
 cat > "$WORK/proj58/AnimTry58.uproject" <<'EOF'
{ "FileVersion": 3, "EngineAssociation": "UE_5.8", "Category": "", "Description": "",
  "Plugins": [ { "Name": "PythonScriptPlugin", "Enabled": true }, { "Name": "EditorScriptingUtilities", "Enabled": true } ] }
EOF
 for mode in import verify; do
  # (the editor can hang after the script has finished: the report, not the exit, says how it went)
  S47_ANIMTRY_MODE=$mode S47_ANIMTRY_REPORT="$WORK/$mode.json" timeout 540 nice -n 19 "$EDITOR" \
   "$WORK/proj58/AnimTry58.uproject" -run=pythonscript -script="$HERE/migrate.py" -unattended -nullrhi -nosplash -NoSound -NoLiveCoding \
   > "$WORK/$mode.log" 2>&1 < /dev/null || true
  python3 -c "import json,sys; r=json.load(open(sys.argv[1])); print('S47 DEATHS', sys.argv[2], r['status'], 'clips', sorted(r.get('clips', {})), 'failed', r.get('failed', {})); sys.exit(r['status'] != 'PASS')" "$WORK/$mode.json" $mode
 done
 for keep in $(python3 -I -c 'import json,sys; print(" ".join(json.load(open(sys.argv[1]))["keep"]))' "$SEL"); do
  case "$keep" in *..*|/*) echo "S47 DEATHS: bad keep path $keep" >&2; exit 6;; esac
  mkdir -p "$DEST/$(dirname "$keep")"
  cp -a --reflink=auto "$WORK/proj58/Content/Licensed/Free100/$keep" "$DEST/$keep"
 done
 [ -z "$(git -C "$PROJECT" status --porcelain -- Content/Licensed)" ] || { echo "S47 DEATHS: Git sees Content/Licensed; stop" >&2; exit 7; }
 cp "$WORK/verify.json" "$HERE/verification-deaths.json"
 echo "S47 DEATHS: import PASS, clips in $DEST/Mannequins/Anims"
fi

if [ "$STEP" = all ] || [ "$STEP" = retarget ] || [ "$STEP" = verify ]; then
 # verify: only the measurements and checks on the clips already made (retarget.py S47_ANIMTRY_MODE=verify, a fresh process)
 [ "$STEP" = verify ] && export S47_ANIMTRY_MODE=verify
 mkdir -p "$WORK"
 S47_ANIMTRY_RETARGET_REPORT="$HERE/retarget-report-deaths.json" timeout 1500 nice -n 19 "$EDITOR" "$PROJECT/Signal47.uproject" \
  -run=pythonscript -script="$HERE/retarget.py" -unattended -nullrhi -nosplash -NoSound -NoLiveCoding \
  > "$WORK/retarget.log" 2>&1 < /dev/null || true
 python3 -c "import json,sys; r=json.load(open(sys.argv[1])); print('S47 DEATHS retarget', r['status'], r.get('error', ''), 'warnings', len(r.get('warnings', []))); sys.exit(r['status'] != 'PASS')" "$HERE/retarget-report-deaths.json"
 [ -z "$(git -C "$PROJECT" status --porcelain -- Content/Licensed)" ] || { echo "S47 DEATHS: Git sees Content/Licensed; stop" >&2; exit 7; }
 echo "S47 DEATHS: retarget PASS; new files:"
 ( cd "$PROJECT/Content/Licensed/Free100" && find Mannequins/Anims/Death Mannequins/Anims/Rifle/HitReact Rigs Retargeted -name '*.uasset' -newer "$SEL" | sort )
fi
