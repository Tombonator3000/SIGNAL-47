#!/bin/bash
# start-chain.sh [-q] [-j] N branch...   start one delivery as the user unit s47-dN-chain.
#   -q  quick daytime gate (build and self-test only);  -j  run the normal journey afterwards.
J=0; QK=0
while [ "${1:-}" = "-j" ] || [ "${1:-}" = "-q" ]; do [ "$1" = "-j" ] && J=1; [ "$1" = "-q" ] && QK=1; shift; done
N=${1:?usage: start-chain.sh [-q] [-j] N branch...}
R=~/scratch-bm/mergegate
S47_DRY=1 S47_QUICK=$QK S47_JOURNEY=$J bash $R/chain.sh "$@" || { echo "dry run refused; nothing started"; exit 1; }
systemctl --user reset-failed s47-d$N-chain 2>/dev/null
systemd-run --user --unit=s47-d$N-chain --setenv=S47_JOURNEY=$J --setenv=S47_QUICK=$QK --working-directory=/home/tom/SIGNAL-47 bash -c "bash $R/chain.sh $* >> $R/d$N-chain.log 2>&1"
echo "started s47-d$N-chain; now start the watcher: bash $R/watch.sh (in the background)"
