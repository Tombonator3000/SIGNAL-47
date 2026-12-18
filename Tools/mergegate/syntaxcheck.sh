#!/bin/bash
# Rask kompileringssjekk (clang -fsyntax-only, -Werror/-Wshadow som i bygget) av .cpp-filer en gren har endret.
# Bruk: Tools/mergegate/syntaxcheck.sh <arbeidskopi> [base]   (base: codex/ufo-historie-runde11-20261128)
# Bruker hovedkopiens UBT-responsfiler og PCH, med arbeidskopiens kildemapper først. Tar 10-40 s per fil i stedet for et
# fullt bygg. Endrede headere sjekkes gjennom .cpp-filene som tar dem med (alle endrede .cpp + én fast fil).
# Linter enum-switcher på endrede linjer med samme Clang som Unreal-bygget.
# Exit 0: rent. Exit 1: feil. Exit 2: manglende verktøy i vanlig 5.8-oppsett.
set -u
WTROOT=$(cd "${1:?arbeidskopi}" && pwd -P); BASE=${2:-codex/ufo-historie-runde11-20261128}
HERE=$(cd "$(dirname "$0")" && pwd)
MERGE_BASE=$(git -C "$WTROOT" merge-base HEAD "$BASE") || exit 1
WT=$WTROOT/unreal/Signal47/Source/Signal47
# Hold verktøykjede og UBT-data på samme motor, også under isolert migrering.
UBT=${S47_SYNTAX_PROJECT:-$HOME/SIGNAL-47/unreal/Signal47}
MAIN=$UBT/Source/Signal47
RSPDIR=$UBT/Intermediate/Build/Linux/x64/UnrealEditor/Development/Signal47
E=${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.9.0}/Engine
# gate.py tolker status 2 som SKIP. Avvis feil versjon med status 1.
if ! version=$(python3 -IB - "$WTROOT/unreal/Signal47" "$UBT" "$E" 2>&1 <<'CHECK'
import json, os, sys
from pathlib import Path
work, project, engine = map(Path, sys.argv[1:])
def read(path):
    return json.loads(path.read_bytes())
version = read(engine / "Build/Build.version")
association = f"{version['MajorVersion']}.{version['MinorVersion']}"
for path in (work, project):
    if read(path / "Signal47.uproject")["EngineAssociation"] not in (association, "UE_" + association):
        sys.exit(f"Feil motor for {path}, forventet {association}")
receipt = project / "Binaries/Linux/Signal47Editor.target"
if receipt.exists():
    target = read(receipt)
    if target["TargetName"] != "Signal47Editor" or target["Platform"] != "Linux" or target["Configuration"] != "Development" or any(
        target["Version"][key] != version[key] for key in ("MajorVersion", "MinorVersion", "PatchVersion", "Changelist")
    ):
        sys.exit("UBT-kvitteringen tilhører et annet bygg")
elif association != "5.8" or "S47_SYNTAX_PROJECT" in os.environ:
    sys.exit("Mangler UBT-kvittering for migreringen")
print(association)
CHECK
); then
  echo "FAIL Unreal: $version"
  exit 1
fi
missing() {
  if [[ "$version" == 5.8 && -z "${S47_SYNTAX_PROJECT+x}" ]]; then echo "$1"; exit 2; fi
  echo "FAIL Unreal: $1"
  exit 1
}
CLANGS=("$E"/Extras/ThirdPartyNotUE/SDKs/HostLinux/Linux_x64/*/x86_64-unknown-linux-gnu/bin/clang++)
[ "${#CLANGS[@]}" -eq 1 ] || { echo "FAIL flere Unreal Clang-versjoner"; exit 1; }
CLANG=${CLANGS[0]}
[ -x "$CLANG" ] || missing "mangler Unreal Clang"
[ -f "$RSPDIR/Signal47.Shared.rsp" ] || missing "mangler $RSPDIR/Signal47.Shared.rsp"
grep -Fxq -- "-I\"$MAIN/Private\"" "$RSPDIR/Signal47.Shared.rsp" || { echo "FAIL feil UBT-kildesti"; exit 1; }
OUT=$(mktemp -d "${S47_LINT_TMPDIR:-/tmp}/s47-syntax-XXXXXX") || exit 1
trap 'rm -rf "$OUT"' EXIT
mapfile -t FILES < <(git -C "$WTROOT" diff --name-only -z --diff-filter=ACMRT "$MERGE_BASE" -- 'unreal/Signal47/Source/Signal47/Private/*.cpp' | xargs -0rn1 basename)
if git -C "$WTROOT" diff --name-only "$MERGE_BASE" -- 'unreal/Signal47/Source/Signal47/Public/*.h' 'unreal/Signal47/Source/Signal47/Private/*.h' | grep -q .; then
  FILES+=(S47Places.cpp)   # en endret header: minst én fast fil som tar med mye
fi
[ ${#FILES[@]} -eq 0 ] && { echo "ingen endrede C++-filer"; exit 0; }
sed -e "s#-I\"$MAIN/Private\"#-I\"$WT/Private\"#" -e "s#-I\"$MAIN/Public\"#-I\"$WT/Public\"#" \
    -e "s#-I\"$UBT/Source\"#-I\"$WT/..\"#" "$RSPDIR/Signal47.Shared.rsp" | grep -v -E '^-c\s*$' > "$OUT/shared.rsp"
git -C "$WTROOT" -c core.quotePath=false diff --no-color --no-ext-diff --no-textconv --no-prefix --unified=0 "$MERGE_BASE" -- unreal/Signal47/Source > "$OUT/changes" || exit 1
FAIL=0
: > "$OUT/clang.log"
mapfile -t FILES < <(printf '%s\n' "${FILES[@]}" | sort -u)
for base in "${FILES[@]}"; do
  [ -f "$WT/Private/$base" ] || continue
  rsp=$RSPDIR/$base.o.rsp; [ -f "$rsp" ] || rsp=$RSPDIR/S47Places.cpp.o.rsp   # ny fil: lån en annens flagg
  grep -Fxq -- "@\"$RSPDIR/Signal47.Shared.rsp\"" "$rsp" || { echo "FAIL feil UBT-grunnlag for $base"; exit 1; }
  grep -v -E '^-c\s*$|^-o |^-MD|\.cpp"$' "$rsp" | sed -e "s#@\"$RSPDIR/Signal47.Shared.rsp\"#@\"$OUT/shared.rsp\"#" > "$OUT/$base.rsp"
  echo "\"$WT/Private/$base\"" >> "$OUT/$base.rsp"
  LOG=$(cd "$E/Source" && "$CLANG" @"$OUT/$base.rsp" -fsyntax-only -fno-color-diagnostics -fno-caret-diagnostics -fdiagnostics-show-option \
    -Wswitch -Wswitch-enum -Wno-error=switch -Wno-error=switch-enum 2>&1); RC=$?
  printf '%s\n' "$LOG" >> "$OUT/clang.log"
  if [ $RC -ne 0 ]; then FAIL=1; echo "FAIL $base"; echo "$LOG" | grep -E "error|warning" | head -20; else echo "ok   $base"; fi
done
python3 "$HERE/check_enum_switches.py" "$WTROOT" "$OUT/changes" < "$OUT/clang.log" || FAIL=1
[ $FAIL -eq 0 ] && echo "SYNTAX/LINT PASS" || echo "SYNTAX/LINT FAIL"
exit $FAIL
