#!/bin/bash
# FAB 23. november: Unreal-importen (import_assets.py) gjennom motorkøen (q.py), mot hovedprosjektet i ~/SIGNAL-47.
#   bash run_import.sh      A-lista (manifest.json, import-report.json, PASS_FAB1123)
#   bash run_import.sh B    B-lista (manifest-b.json, import-report-b.json, PASS_FAB1123B): kontorsettet, utstyret og pumpa
# Editoren lukket, ingen spilløkt, ingen annen motorjobb, ingen leveringskjede i gang. prepare.py (B: prepare.py B) må ha laget manifestet først.
# Sjekker etterpå: status i rapporten og ingen «Failed to compile Material» om Fab1123 i editorloggen.
set -euo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
OUT="${S47_FAB_1123_OUT:-$HOME/Assets/fab-20261123}"
PROJECT="${S47_PROJECT:-$HOME/SIGNAL-47/unreal/Signal47/Signal47.uproject}"
EDITOR="$HOME/.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd"
LIST="${1:-A}"
case "$LIST" in
  A|a) LIST=A; MANIFEST=manifest.json; REPORT=import-report.json; PASS=PASS_FAB1123 ;;
  B|b) LIST=B; MANIFEST=manifest-b.json; REPORT=import-report-b.json; PASS=PASS_FAB1123B ;;
  *) echo "bruk: run_import.sh [A|B]"; exit 2 ;;
esac
test -f "$OUT/$MANIFEST" || { echo "mangler $OUT/$MANIFEST: kjør prepare.py først (README.md)"; exit 1; }
LOGFILE="$(dirname "$PROJECT")/Saved/Logs/Signal47.log"
S47_FAB_1123_LIST="$LIST" python3 "$HOME/.claude/skills/signal47-nattskift/scripts/q.py" "$EDITOR" "$PROJECT" -run=pythonscript -script="$HERE/import_assets.py" \
  -unattended -nop4 -nosplash -NullRHI -NoSound '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0'
STATUS="$(python3 -I -c 'import json,sys; print(json.load(open(sys.argv[1]))["status"])' "$OUT/$REPORT")"
echo "import $LIST: $STATUS"
if grep -n "Failed to compile Material" "$LOGFILE" | grep -i "Fab1123"; then echo "FAIL: materialfeil i $LOGFILE"; exit 1; fi
test "$STATUS" = "$PASS"
