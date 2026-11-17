#!/bin/bash
# watch.sh [minutes]: returns the moment anything in the delivery queue changes (a unit stops or fails, a RESULT or
# ALERT line, a journey phase), or after [minutes] (default 40) without change. Run it in the background after every
# start or restart of a chain, and again each time it returns: that is what tells Claude a run has stopped.
R=~/scratch-bm/mergegate; S=~/scratch-bm/Signal47-day-20261106; MAX=$(( ${1:-40} * 60 ))
sig(){ { systemctl --user list-units --all --plain --no-legend 's47-d*' 's47-*retest*' 2>/dev/null | awk '{print $1,$3,$4}'
  for f in $(ls -t $R/d*-chain.log 2>/dev/null | head -3); do echo "$f $(grep -cE 'RESULT|gate rc|delivery:|CONFLICT|FINAL DONE|waits for Claude' $f)"; done
  stat -c '%Y %s' $R/ALERT 2>/dev/null
  for f in $(ls -t $S/journey-d*.log 2>/dev/null | head -1); do echo "$f $(grep -cE 'PHASE|JOURNEY' $f)"; done; } | md5sum; }
A=$(sig); T=0
while [ "$(sig)" = "$A" ] && [ $T -lt $MAX ]; do sleep 20; T=$((T+20)); done
[ $T -ge $MAX ] && echo "(no change in $((MAX/60)) min)"
bash $R/status.sh
