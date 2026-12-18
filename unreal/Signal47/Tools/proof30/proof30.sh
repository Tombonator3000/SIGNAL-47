#!/bin/bash
# PROOF-1 / M7: a 30-night natural machine proof of the INSTALLED build, one run (-S47NaturalUntil=30), through q.py with a /tmp profile.
# Usage: proof30.sh [nights=30] [stand=tour|town|road|house|land] [outdir]
#   CHAIN=1  if the run ends before the last night (a death exits with status 2; a test run has nothing saved to load), the next chunk
#            starts at -S47NaturalDay=<next night> so the rest is still seen (cash and gear start over there; the report says so).
#   GAME=... the launcher (default /home/tom/Games/Signal47/Linux/Signal47.sh)
# Output: <outdir>/run<k>.log (+ .stdout), meta.txt, report.txt and report.json from proof30_report.py. Exit status is the report's (0 = PASS).
set -u
N=${1:-30}; STAND=${2:-tour}
GAME=${GAME:-$HOME/Games/Signal47/Linux/Signal47.sh}
[ "${S47_PROOF_OK:-0}" = 1 ] || { echo "GUARD: proof30 is parked (Tom 26 Nov 2026: «kutt test 30 nights inntil spillet er mer ferdig»); run only when Tom asks, with S47_PROOF_OK=1"; exit 2; }
HERE=$(cd "$(dirname "$0")" && pwd)

VER=$(grep -oE 'ProjectVersion=[0-9.]+' "$HOME/SIGNAL-47/unreal/Signal47/Config/DefaultGame.ini" | cut -d= -f2)
O=${3:-$HOME/scratch-bm/m1-20261121/proof30-$VER}; mkdir -p "$O"
Q=$HOME/.claude/skills/signal47-nattskift/scripts/q.py
[ -x "$GAME" ] || { echo "no launcher at $GAME" >&2; exit 3; }
echo "start $(date +%T) nights=$N stand=$STAND ver=$VER chain=${CHAIN:-0}" >> "$O/meta.txt"
FROM=0; K=1; LOGS=()
while :; do
  U=/tmp/s47-proof30-$K; rm -rf "$U"
  DAY=(); [ "$FROM" -gt 1 ] && DAY=(-S47NaturalDay=$FROM)
  # a night is about 5 to 8 minutes of wall clock at x60; the limit is a ceiling, not a plan
  python3 "$Q" timeout -s TERM $(( (N-FROM+1)*480 + 900 )) "$GAME" -UserDir=$U -S47Freeform -S47NaturalNight=60 -S47NaturalStand=$STAND \
    -S47NaturalHold=0 -S47NaturalCards=1 -S47NaturalBig=1 "${DAY[@]}" -S47NaturalUntil=$N -unattended -windowed -ResX=1280 -ResY=720 \
    -abslog="$O/run$K.log" > "$O/run$K.stdout" 2>&1
  RC=$?; echo "run$K end $(date +%T) rc=$RC from=$FROM" >> "$O/meta.txt"; LOGS+=("$O/run$K.log")
  grep -q "natural run COMPLETE" "$O/run$K.log" 2>/dev/null && break
  [ "${CHAIN:-0}" = 1 ] || break
  LAST=$(grep -ho "natural night [0-9]* summary" "$O/run$K.log" | tail -1 | grep -o "[0-9]*")
  # a death exits at once without that night's summary: continue after the dead night, not on it
  DEADN=$(grep -ho "natural night [0-9]*: DEAD" "$O/run$K.log" | tail -1 | grep -o "[0-9]*")
  [ -n "$LAST" ] || [ -n "$DEADN" ] || break
  LAST=${LAST:-0}; [ -n "$DEADN" ] && [ "$DEADN" -gt "$LAST" ] && LAST=$DEADN
  FROM=$((LAST+1)); K=$((K+1)); [ "$FROM" -gt "$N" ] && break; [ "$K" -gt 6 ] && break
done
python3 "$HERE/proof30_report.py" --nights "$N" "${LOGS[@]}" > "$O/report.txt" 2>&1; RC=$?
python3 "$HERE/proof30_report.py" --nights "$N" --json "${LOGS[@]}" > "$O/report.json" 2>/dev/null
echo "DONE $(date +%T) report rc=$RC" >> "$O/meta.txt"
cat "$O/report.txt" | tail -15
exit $RC
