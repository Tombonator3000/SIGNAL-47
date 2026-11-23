#!/bin/bash
# FAB 23. november, A-lista: Unreal-importen (import_assets.py) gjennom motorkøen (q.py), mot hovedprosjektet i ~/SIGNAL-47.
# Editoren lukket, ingen spilløkt, ingen annen motorjobb, ingen leveringskjede i gang. prepare.py må ha laget manifest.json først.
# Sjekker etterpå: status PASS_FAB1123 i import-report.json og ingen «Failed to compile Material» om Fab1123 i editorloggen.
set -euo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
OUT="${S47_FAB_1123_OUT:-$HOME/Assets/fab-20261123}"
PROJECT="${S47_PROJECT:-$HOME/SIGNAL-47/unreal/Signal47/Signal47.uproject}"
EDITOR="$HOME/.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd"
test -f "$OUT/manifest.json" || { echo "mangler $OUT/manifest.json: kjør prepare.py først (README.md)"; exit 1; }
LOGFILE="$(dirname "$PROJECT")/Saved/Logs/Signal47.log"
python3 "$HOME/.claude/skills/signal47-nattskift/scripts/q.py" "$EDITOR" "$PROJECT" -run=pythonscript -script="$HERE/import_assets.py" \
  -unattended -nop4 -nosplash -NullRHI -NoSound '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0'
STATUS="$(python3 -I -c 'import json,sys; print(json.load(open(sys.argv[1]))["status"])' "$OUT/import-report.json")"
echo "import: $STATUS"
if grep -n "Failed to compile Material" "$LOGFILE" | grep -i "Fab1123"; then echo "FAIL: materialfeil i $LOGFILE"; exit 1; fi
test "$STATUS" = PASS_FAB1123
