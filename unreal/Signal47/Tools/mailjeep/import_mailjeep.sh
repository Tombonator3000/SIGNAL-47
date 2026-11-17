#!/bin/bash
# Postjeepen inn i /Game/Free/MailJeep (ignorert av Git). Krever bygd editor og ingen editor av prosjektet åpen; ikke mens Tom spiller.
# Bruk: Tools/mailjeep/import_mailjeep.sh [MAPPE]   (standard ~/scratch-bm/mailjeep-20261117: FBX + contract.json fra prepare.py)
set -euo pipefail
UE_ROOT=${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.8.4}
D="$(cd "$(dirname "$0")/../.." && pwd)"
SRC=${1:-$HOME/scratch-bm/mailjeep-20261117}
test -f "$SRC/contract.json" || { echo "mangler $SRC/contract.json: kjør prepare.py først" >&2; exit 1; }
S47_MAILJEEP_DIR="$SRC" "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor-Cmd" "$D/Signal47.uproject" -run=pythonscript \
 -script="$D/Tools/mailjeep/import_mailjeep.py" -unattended -nullrhi -nosplash 2>&1 | tee "$SRC/import.log" | grep -o "S47MAILJEEP.*\|Traceback.*\|Error:.*" | awk '!seen[$0]++'
grep -q "S47MAILJEEP OK" "$SRC/import.log"
