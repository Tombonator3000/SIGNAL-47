#!/bin/bash
# start-chain.sh [--full] [-j] [--small] [--no-review] N branch...   start one delivery as the user unit s47-dN-chain.
#   default: quick gate (build and self-test only)   --full  the heavy gate (receiver, proof, regression; once per shift / looks)
#   -j  run the normal journey afterwards   (-q is accepted and is the default)
# Guards (Tom 26 Nov 2026, «hvordan kan vi sørge for at disse reglene faktisk blir fulgt?»):
#   - a delivery should carry a batch: fewer than 3 merged branches stops unless --small;
#   - every branch needs a review note $R/reviews/<branch>.md (an independent reader's findings) unless --no-review.
J=0; QK=1; SMALL=0; NOREV=0
while [ $# -gt 0 ]; do case "$1" in
  -j) J=1;; -q) QK=1;; --full) QK=0;; --small) SMALL=1;; --no-review) NOREV=1;; *) break;; esac; shift; done
N=${1:?usage: start-chain.sh [--full] [-j] [--small] [--no-review] N branch...}
R=~/scratch-bm/mergegate; MAIN=/home/tom/SIGNAL-47
shift; BR=("$@")
git -C $MAIN fetch -q origin 2>/dev/null
MERGED=0
for b in "${BR[@]}"; do
  REF=origin/$b; git -C $MAIN rev-parse -q --verify $REF >/dev/null || REF=origin/claude/$b
  M=$(git -C $MAIN rev-list --first-parent --merges HEAD..$REF 2>/dev/null | wc -l); [ "$M" -lt 1 ] && M=1; MERGED=$((MERGED+M))
  if [ $NOREV = 0 ] && [ ! -s $R/reviews/$b.md ]; then echo "GUARD: no review note $R/reviews/$b.md (an independent reader's findings); add it or pass --no-review"; exit 2; fi
done
if [ $SMALL = 0 ] && [ $MERGED -lt 3 ]; then echo "GUARD: only $MERGED branch(es) in this delivery; batch 3-6 (rule batch-not-trickle) or pass --small"; exit 2; fi
echo "start-chain: d$N, $MERGED branch(es), gate $([ $QK = 1 ] && echo quick || echo full)$([ $SMALL = 1 ] && echo ', --small')$([ $NOREV = 1 ] && echo ', --no-review')" | tee -a $R/guard.log
S47_DRY=1 S47_QUICK=$QK S47_JOURNEY=$J bash $R/chain.sh $N "${BR[@]}" || { echo "dry run refused; nothing started"; exit 1; }
systemctl --user reset-failed s47-d$N-chain 2>/dev/null
systemd-run --user --unit=s47-d$N-chain --setenv=S47_JOURNEY=$J --setenv=S47_QUICK=$QK --working-directory=$MAIN bash -c "bash $R/chain.sh $N ${BR[*]} >> $R/d$N-chain.log 2>&1"
echo "started s47-d$N-chain; now start the watcher: bash $R/watch.sh (in the background)"
