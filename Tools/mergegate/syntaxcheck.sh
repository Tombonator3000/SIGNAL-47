#!/bin/bash
# Rask kompileringssjekk (clang -fsyntax-only, -Werror/-Wshadow som i bygget) av .cpp-filer en gren har endret.
# Bruk: Tools/mergegate/syntaxcheck.sh <arbeidskopi> [base]   (base: codex/ufo-historie-runde11-20261128)
# Bruker hovedkopiens UBT-responsfiler og PCH, med arbeidskopiens kildemapper først. Tar 10-40 s per fil i stedet for et
# fullt bygg. Endrede headere sjekkes gjennom .cpp-filene som tar dem med (alle endrede .cpp + én fast fil).
# Exit 0: rent. Exit 1: feil. Exit 2: mangler responsfiler (bygg hovedkopien én gang først).
set -u
WTROOT=$(cd "${1:?arbeidskopi}" && pwd); BASE=${2:-codex/ufo-historie-runde11-20261128}
WT=$WTROOT/unreal/Signal47/Source/Signal47
MAIN=/home/tom/SIGNAL-47/unreal/Signal47/Source/Signal47
RSPDIR=/home/tom/SIGNAL-47/unreal/Signal47/Intermediate/Build/Linux/x64/UnrealEditor/Development/Signal47
E=/home/tom/.local/opt/UnrealEngine-5.8.4/Engine
CLANG=$(ls $E/Extras/ThirdPartyNotUE/SDKs/HostLinux/Linux_x64/*/x86_64-unknown-linux-gnu/bin/clang++ | head -1)
[ -f "$RSPDIR/Signal47.Shared.rsp" ] || { echo "mangler $RSPDIR/Signal47.Shared.rsp"; exit 2; }
OUT=$(mktemp -d /tmp/s47-syntax-XXXX)
mapfile -t FILES < <(git -C "$WTROOT" diff --name-only --diff-filter=AM "$(git -C "$WTROOT" merge-base HEAD "$BASE")" -- 'unreal/Signal47/Source/Signal47/Private/*.cpp' | xargs -rn1 basename)
if git -C "$WTROOT" diff --name-only "$(git -C "$WTROOT" merge-base HEAD "$BASE")" -- 'unreal/Signal47/Source/Signal47/Public/*.h' | grep -q .; then
  FILES+=(S47Places.cpp)   # en endret header: minst én fast fil som tar med mye
fi
[ ${#FILES[@]} -eq 0 ] && { echo "ingen endrede .cpp-filer"; rm -rf "$OUT"; exit 0; }
sed -e "s#-I\"$MAIN/Private\"#-I\"$WT/Private\"#" -e "s#-I\"$MAIN/Public\"#-I\"$WT/Public\"#" \
    -e "s#-I\"/home/tom/SIGNAL-47/unreal/Signal47/Source\"#-I\"$WT/..\"#" "$RSPDIR/Signal47.Shared.rsp" | grep -v -E '^-c\s*$' > "$OUT/shared.rsp"
FAIL=0
for base in $(printf '%s\n' "${FILES[@]}" | sort -u); do
  [ -f "$WT/Private/$base" ] || continue
  rsp=$RSPDIR/$base.o.rsp; [ -f "$rsp" ] || rsp=$RSPDIR/S47Places.cpp.o.rsp   # ny fil: lån en annens flagg
  grep -v -E '^-c\s*$|^-o |^-MD|\.cpp"$' "$rsp" | sed -e "s#@\"$RSPDIR/Signal47.Shared.rsp\"#@\"$OUT/shared.rsp\"#" > "$OUT/$base.rsp"
  echo "\"$WT/Private/$base\"" >> "$OUT/$base.rsp"
  LOG=$(cd "$E/Source" && "$CLANG" @"$OUT/$base.rsp" -fsyntax-only 2>&1); RC=$?
  if [ $RC -ne 0 ]; then FAIL=1; echo "FAIL $base"; echo "$LOG" | grep -E "error|warning" | head -20; else echo "ok   $base"; fi
done
rm -rf "$OUT"
[ $FAIL -eq 0 ] && echo "SYNTAX PASS" || echo "SYNTAX FAIL"
exit $FAIL
