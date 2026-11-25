#!/bin/bash
# HIVE-20261125: build and run the hive's console harness (no engine). Usage: run.sh [print <seed> <style 0-3>]
set -e
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../../.." && pwd)
B=${TMPDIR:-/tmp}/s47-hive-harness; mkdir -p "$B"
python3 "$H/gen_catalog.py" "$R" > "$B/catalog.inc"
# CXX: any C++20 compiler. Without one on the machine, the engine's own toolchain serves (S47_UE_SDK: its x86_64-unknown-linux-gnu directory).
if [ -z "$CXX" ]; then
 if command -v g++ >/dev/null; then CXX=g++; elif command -v clang++ >/dev/null; then CXX=clang++
 else T=${S47_UE_SDK:-$(ls -d "$HOME"/.local/opt/UnrealEngine-*/Engine/Extras/ThirdPartyNotUE/SDKs/HostLinux/Linux_x64/*/x86_64-unknown-linux-gnu 2>/dev/null | tail -1)}
  CXX="$T/bin/clang++ --sysroot=$T -fuse-ld=lld -static-libstdc++ -static-libgcc"; fi
fi
$CXX -std=c++20 -O1 -Wall -Wshadow -I"$R/Source/Signal47/Public" -I"$B" "$H/harness.cpp" -o "$B/harness"
"$B/harness" "$@"
