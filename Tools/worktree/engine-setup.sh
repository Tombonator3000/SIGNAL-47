#!/bin/bash
# Gjør en sparsom arbeidskopi klar for motorarbeid (bygg, import, bilder), og rydder den etterpå.
#   Tools/worktree/engine-setup.sh <arbeidskopi>      lenker Content-mapper som mangler, henter uproject og Target.cs fra HEAD
#   Tools/worktree/engine-setup.sh <arbeidskopi> --down   fjerner nøyaktig det setup la til (bare symlenker og filene i lista)
# Regel (20. nov): kjør ALDRI `git sparse-checkout` i en kopi med Content-symlenker; det slettet hovedkopiens Content.
# s47_guard-kroken nekter det. Kjør --down først.
set -eu
WT=$(cd "${1:?arbeidskopi}" && pwd); MODE=${2:-up}
MAIN=/home/tom/SIGNAL-47
P=unreal/Signal47
[ "$WT" = "$MAIN" ] && { echo "NEKTET: ikke hovedkopien"; exit 2; }
[ -d "$WT/$P" ] || { echo "NEKTET: $WT/$P finnes ikke"; exit 2; }
LIST=$WT/$P/.s47-engine-setup
if [ "$MODE" = "--down" ]; then
  [ -f "$LIST" ] || { echo "ingenting å rydde (ingen $LIST)"; exit 0; }
  n=0
  while IFS= read -r f; do
    t=$WT/$P/$f
    if [ -L "$t" ]; then rm "$t"; n=$((n+1));
    elif [ -f "$t" ] && [ "${f%%/*}" != Content ]; then rm "$t"; n=$((n+1)); fi
  done < "$LIST"
  rm -f "$LIST"
  left=$(find "$WT/$P/Content" -maxdepth 1 -type l | wc -l)
  echo "ryddet $n; Content-symlenker igjen: $left"
  [ "$left" -eq 0 ] || exit 1
  # Git fjerner skip-worktree for filer den så gjennom lenkene; uten lenker er reapply trygt og setter dem tilbake
  # (ellers står tusenvis av filer som slettet, og en `commit -a` ville slettet dem).
  git -C "$WT" sparse-checkout reapply
  echo "git status etter rydding: $(git -C "$WT" status --short | grep -vc '^??') endrede sporede filer"
  exit 0
fi
: > "$LIST.new"
[ -f "$LIST" ] && cat "$LIST" >> "$LIST.new"
mkdir -p "$WT/$P/Content"
made=0
for src in "$MAIN/$P/Content"/*; do
  name=$(basename "$src")
  dst=$WT/$P/Content/$name
  [ -e "$dst" ] || [ -L "$dst" ] && continue
  ln -s "$src" "$dst"; echo "Content/$name" >> "$LIST.new"; made=$((made+1))
done
for f in Signal47.uproject Source/Signal47.Target.cs Source/Signal47Editor.Target.cs; do
  if [ ! -f "$WT/$P/$f" ]; then
    git -C "$WT" show "HEAD:$P/$f" > "$WT/$P/$f"; echo "$f" >> "$LIST.new"; made=$((made+1))
  fi
done
sort -u "$LIST.new" > "$LIST"; rm -f "$LIST.new"
echo "klar: $made nye (lenker og filer), liste i $LIST. Rydd med: $0 $WT --down"
