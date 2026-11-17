#!/bin/bash
# status.sh: the delivery queue at one look.
R=~/scratch-bm/mergegate; S=~/scratch-bm/Signal47-day-20261106
echo "--- $(date '+%H:%M') status"
[ -s $R/ALERT ] && { echo "!!! ALERT (unhandled):"; cat $R/ALERT; }
INST=$(ls -d $S/d[0-9]*/installed.json 2>/dev/null | sort -V | tail -1); echo "installed: $(basename $(dirname ${INST:-none}))"
systemctl --user list-units --all --plain --no-legend 's47-*' 2>/dev/null | awk '{printf "unit %s %s/%s\n",$1,$3,$4}'
for f in $(ls -t $R/d*-chain.log 2>/dev/null | head -2); do echo "--- $(basename $f)"; grep -E "RESULT|gate rc|delivery:|CONFLICT|FINAL DONE|waits for Claude|^[a-z]+ +(PASS|FAIL)" $f | tail -6 | cut -c1-200; done
G=$(ls -t $R/q-d*.log 2>/dev/null | head -1); [ -n "$G" ] && [ $(( $(date +%s) - $(stat -c %Y $G) )) -lt 3600 ] && echo "--- $(basename $G) (gate, live): $(grep -E '^[a-z]+ +(PASS|FAIL)|^(PASS|FAIL), ' $G | tail -3 | cut -c1-60 | tr '\n' ';')"
L=$(ls -t $R/deliver-d*.log 2>/dev/null | head -1); [ -n "$L" ] && echo "--- $(basename $L): $(grep -E '^=== ' $L | tail -1 | cut -c1-120)"
J=$(ls -t $S/journey-d*.log 2>/dev/null | head -1); [ -n "$J" ] && [ $(( $(date +%s) - $(stat -c %Y $J) )) -lt 14400 ] && echo "--- $(basename $J): $(grep -E 'PHASE|JOURNEY' $J | tail -2 | cut -c1-200 | tr '\n' ' ')"
[ -s $R/flaky.log ] && echo "flaky notes: $(grep -c ' candidate test:' $R/flaky.log) (see $R/flaky.log)"
echo "disk $(( $(df -B1 --output=avail ~ | tail -1) / 1000000000 )) GB free; worktrees $(git -C ~/SIGNAL-47 worktree list | wc -l); game running: $(pidof Signal47 >/dev/null && echo yes || echo no); awake-lock: $(systemd-inhibit --list 2>/dev/null | grep -c claude)"
