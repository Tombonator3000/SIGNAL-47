#!/bin/bash
# Share q.py's start lock with an interactive launch. Never stop a running job.
set -eu
game="$HOME/Games/Signal47/Linux/Signal47.sh"
if [[ ! -x "$game" ]]; then echo "Missing launcher: $game" >&2; exit 1; fi
busy() {
    local rc
    if pgrep -x "$1" >/dev/null; then return 0; else rc=$?; fi
    if (( rc != 1 )); then echo "Cannot check running processes" >&2; exit "$rc"; fi
    return 1
}
if busy 'Signal47|Signal47[.]sh'; then echo "SIGNAL / 47 is already running" >&2; exit 75; fi
# Serialise requests separately, so that a second click cannot queue a second game.
exec 8>>"$HOME/.cache/s47-play.lock"
flock -n 8 || exit 75
exec 9>>"$HOME/.cache/s47-q-start.lock"
flock -x 9
delivery() {
    if [[ -e "$HOME/scratch-bm/mergegate/DELIVERING" ]]; then
        echo "A delivery is reserved. Try again after it finishes." >&2
        exit 75
    fi
}
while busy 'UnrealEditor.*|ShaderCompileW.*|blender'; do
    delivery
    if [[ ! ${waiting:-} ]]; then echo "Waiting for the active GPU job to finish." >&2; waiting=1; fi
    sleep 2
done
delivery
if busy 'Signal47|Signal47[.]sh'; then echo "SIGNAL / 47 is already running" >&2; exit 75; fi
# The installed launcher runs the game in the foreground. Never pass locks to its children.
"$game" "$@" 8>&- 9>&-
