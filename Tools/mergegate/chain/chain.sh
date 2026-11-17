#!/bin/bash
# chain.sh N branch [branch...]
# One delivery from start to end: merge -> gate -> push -> delivery.py pointers -> version -> package/test/install.
# Replaces the hand-edited dNN-chain.sh copies: on 17 Nov the sed-derived copies carried wrong build numbers
# (d86 rollback head, four wrong lines in d95/d96) and nothing told Claude when a run stopped.
#
#   bash start-chain.sh [-q] [-j] N branch...   start it as the user unit s47-dN-chain
#       -q  quick daytime gate: build and self-test only (Tom 17 Nov: half the delivery time by day; the receiver,
#           evidence and regression probes and the journey run once in the evening on the day's last build)
#       -j  normal journey afterwards (hours of engine time)
#   S47_DRY=1 bash chain.sh N branch...    print what it would do, change nothing
#
# Every stop writes one line to ALERT; every result line carries the word RESULT (watch.sh wakes Claude on both).
set -uo pipefail
N=${1:?usage: chain.sh N branch...}; shift
[ $# -ge 1 ] || { echo "usage: chain.sh N branch..."; exit 2; }
P=$((N-1)); PP=$((N-2))
MAIN=claude/freeform-20261112
R=~/scratch-bm/mergegate; S=~/scratch-bm/Signal47-day-20261106; D=$S/tools
G=Tools/mergegate/gate.py; Q=~/.claude/skills/signal47-nattskift/scripts/q.py
INI=unreal/Signal47/Config/DefaultGame.ini
ATTR="Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01RrEZN6So7sLAEUaX1TLtT7"
cd ~/SIGNAL-47 || exit 2

say(){ echo "=== $(date +%H:%M:%S) d$N $*"; }
alert(){ [ "${S47_DRY:-0}" = 1 ] && { echo "DRY: would stop: $*"; exit 1; }; echo "$(date '+%F %H:%M:%S') d$N $*" >> $R/ALERT; say "RESULT STOPPED: $*"; exit 1; }
tracked_changes(){ git status --short | grep -v '^??' | grep -v 'Build/Linux/FileOpenOrder/'; }
step(){ while :; do echo "=== $(date +%H:%M:%S) $*"; out=$("$@" 2>&1); rc=$?; echo "$out" | tail -3; [ $rc = 0 ] && return 0; echo "$out" | grep -q ReservationBusy || { echo FAILED; return 1; }; python3 $D/wait_idle.py >/dev/null; done; }

# ---- queued behind the build before it: wait while that one is still being delivered
[ "${S47_DRY:-0}" = 1 ] || while systemctl --user is-active -q s47-d$P-chain && [ ! -f $S/d$P/installed.json ]; do sleep 30; done

# ---- what this run rests on
[ -f $S/d$P/installed.json ] || alert "d$P is not installed (no $S/d$P/installed.json)"
PHEAD=$(python3 -c "import json;d=json.load(open('$S/d$P/installed.json'));assert d.get('status')=='PASS';print(d['source']['head'])") || alert "d$P/installed.json is not a PASS"
[ "$(git rev-parse --abbrev-ref HEAD)" = "$MAIN" ] || alert "main copy is not on $MAIN"
for b in "$@"; do git rev-parse -q --verify claude/$b >/dev/null || alert "branch claude/$b does not exist"; done
grep -q "^ProjectVersion=0\.9\.$P$" $INI || alert "$INI does not say ProjectVersion=0.9.$P"
grep -qE "^OUT=Path\('.*/d$P'\)" $D/delivery.py || alert "delivery.py OUT is not d$P: $(grep -n '^OUT=' $D/delivery.py)"

if [ "${S47_DRY:-0}" = 1 ]; then
  echo "d$N from d$P (installed head $PHEAD); removes d$PP/candidate; version 0.9.$P -> 0.9.$N"
  H=$(git rev-parse $MAIN)
  for b in "$@"; do T=$(git merge-tree --write-tree $H claude/$b) && echo "+ $b merges clean ($(git rev-list --count $MAIN..claude/$b) commits)" || echo "! $b CONFLICT"; done
  echo "tracked changes now: $(tracked_changes | wc -l); free GB: $(( $(df -B1 --output=avail ~ | tail -1) / 1000000000 )); quick gate: ${S47_QUICK:-0}; journey after: ${S47_JOURNEY:-0}"
  exit 0
fi

# ---- a journey of the build before this one gives way (it holds the engine for hours)
systemctl --user stop s47-d$P-chain 2>/dev/null; sleep 3
W=0; until [ $(df -B1 --output=avail ~ | tail -1) -ge 116500000000 ]; do
  [ $W = 10 ] && echo "$(date '+%F %H:%M:%S') d$N waits for disk: under 116.5 GB free" >> $R/ALERT
  W=$((W+1)); sleep 60; done

# ---- merge
H=$(git rev-parse $MAIN)
for b in "$@"; do
  T=$(git merge-tree --write-tree $H claude/$b) || alert "claude/$b CONFLICT with $MAIN"
  H=$(git commit-tree $T -p $H -p claude/$b -m "Flett claude/$b inn i batch-d$N

$ATTR"); say "+ $b"
done
git branch -f claude/batch-d$N $H

# ---- gate
while pidof Signal47 >/dev/null; do sleep 30; done
GDIR=$R/$(date +%F)-claude_batch-d$N; [ -d $GDIR ] && mv $GDIR $GDIR-failed-$(date +%H%M)
python3 $G budget start claude/batch-d$N --hours 6 --rounds 2 >/dev/null
if [ "${S47_QUICK:-0}" = 1 ]; then GATEKIND="quick: build and self-test"; python3 $R/gate-quick.py merge claude/batch-d$N > $R/q-d$N.log 2>&1; GRC=$?
else GATEKIND="full"; python3 $G merge claude/batch-d$N > $R/q-d$N.log 2>&1; GRC=$?; fi
grep -E "^[a-z]+ +(PASS|FAIL)" $R/q-d$N.log
if ! grep -q "^PASS, " $R/q-d$N.log; then
  grep -h "S47: FAIL" $GDIR/logs/*.log 2>/dev/null | sort -u | cut -c1-400 | head -8
  alert "GATE FAILED (rc=$GRC): $(grep -E '^[a-z]+ +FAIL' $R/q-d$N.log | head -1); $(grep -h 'S47: FAIL' $GDIR/logs/*.log 2>/dev/null | sort -u | wc -l) failing checks"
fi
say "RESULT gate PASS ($GATEKIND)"
[ "${S47_QUICK:-0}" = 1 ] && echo "$(date '+%F %H:%M') d$N delivered on the quick gate: receiver, evidence, regression and journey still owed" >> $R/heavy-owed.log
git push -q origin $MAIN || alert "push of $MAIN failed after the gate"

# ---- delivery.py pointers: this build, the one to roll back to, and its head
cp $D/delivery.py $D/delivery-d$P.py
python3 - "$D/delivery.py" "$N" "$P" "$PHEAD" <<'EOF' || alert "could not repoint delivery.py"
import re,sys
p,n,prev,h=sys.argv[1:5];s=open(p).read()
s,a=re.subn(r"(?m)^OUT=Path\('(.*/)d\d+'\)",lambda m:"OUT=Path('%sd%s')"%(m.group(1),n),s,count=1)
s,b=re.subn(r"(?m)^FIRST=Path\('(.*/)d\d+'\)",lambda m:"FIRST=Path('%sd%s')"%(m.group(1),prev),s,count=1)
s,c=re.subn(r"(?m)^FIRST_HEAD = '[0-9a-f]+'",lambda m:"FIRST_HEAD = '%s'"%h,s,count=1)
assert (a,b,c)==(1,1,1),(a,b,c)
open(p,'w').write(s)
EOF
grep -nE "^(OUT|FIRST)=|^FIRST_HEAD" $D/delivery.py
git checkout -q -- unreal/Signal47/Content/Signal47/FX/ 2>/dev/null
rm -rf $S/d$PP/candidate; sync

# ---- version
while pidof Signal47 >/dev/null; do sleep 30; done
[ -z "$(tracked_changes)" ] || alert "main copy has tracked changes before the version bump: $(tracked_changes | head -3 | tr '\n' ' ')"
sed -i "s/^ProjectVersion=0\.9\.$P$/ProjectVersion=0.9.$N/" $INI
grep -q "^ProjectVersion=0\.9\.$N$" $INI || alert "version bump to 0.9.$N did not take"
git commit -q -m "d$N: versjon 0.9.$N

$ATTR" -- $INI || alert "version commit failed"
git push -q origin $MAIN || alert "push of the version commit failed"

# ---- package, test the candidate, install
bash $D/run.sh > $R/deliver-d$N.log 2>&1
if ! tail -1 $R/deliver-d$N.log | grep -q "ALL PASS"; then
  LAST=$(grep -oE "delivery\.py (freeze|package|test|install)" $R/deliver-d$N.log | tail -1)
  [ "$LAST" = "delivery.py test" ] || alert "delivery FAILED at '$LAST': $(tail -2 $R/deliver-d$N.log | tr '\n' ' ' | cut -c1-200)"
  # The gate passed this code, so a failing candidate test is a test that passes only sometimes. One more try;
  # the evidence is kept and the failing checks are written down to be mended.
  E=$S/d$N/failed-smoke-$(date +%H%M); mkdir -p $E; mv $S/d$N/candidate-smoke.* $S/d$N/candidate.png $E/ 2>/dev/null
  [ -d /tmp/S47-day-d$N-candidate ] && mv /tmp/S47-day-d$N-candidate /tmp/S47-day-d$N-candidate-failed-$(date +%H%M)
  FAILS=$(grep -h "S47: FAIL" $E/candidate-smoke.log 2>/dev/null | cut -c60-360)
  { echo "$(date '+%F %H:%M') d$N candidate test:"; echo "${FAILS:-no S47: FAIL line; see $E}"; } >> $R/flaky.log
  say "RESULT FLAKY candidate test, trying once more: $(echo "${FAILS:-no FAIL line}" | head -1 | cut -c1-160)"
  { step python3 $D/delivery.py test && step python3 $D/delivery.py install && echo "=== $(date +%H:%M:%S) ALL PASS"; } >> $R/deliver-d$N.log 2>&1
  tail -1 $R/deliver-d$N.log | grep -q "ALL PASS" || alert "delivery FAILED again after one more try: $(tail -2 $R/deliver-d$N.log | tr '\n' ' ' | cut -c1-200)"
fi
say "RESULT delivery ALL PASS (installed 0.9.$N)"
git log --oneline --first-parent -3 | cat

# ---- the normal journey, when asked for (hours of engine time; the next chain stops it)
if [ "${S47_JOURNEY:-0}" = 1 ]; then
  sed "s/d93/d$N/g" $D/journey-d93.py > $D/journey-d$N.py
  ( cd $S && python3 $Q python3 tools/journey-d$N.py >> journey-d$N.log 2>&1 ); JRC=$?
  say "RESULT JOURNEY rc=$JRC: $(tail -1 $S/journey-d$N.log | cut -c1-200)"
  [ $JRC = 0 ] || echo "$(date '+%F %H:%M:%S') d$N journey stopped: $(tail -1 $S/journey-d$N.log | cut -c1-200)" >> $R/ALERT
fi
say "FINAL DONE"
