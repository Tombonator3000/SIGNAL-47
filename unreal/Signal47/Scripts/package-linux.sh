#!/bin/bash
# Builds, cooks and packages a Linux Development build into OUT (default ~/scratch-bm/Signal47-build).
set -euo pipefail
UE_ROOT=${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.9.0}
OUT=${1:-$HOME/scratch-bm/Signal47-build}
P="$(cd "$(dirname "$0")/.." && pwd)/Signal47.uproject"
python3 -IB "$(dirname "$0")/check_engine.py" "$P" "$UE_ROOT" || exit 1
python3 "$(dirname "$P")/Scripts/unreal_guard.py" require-idle
python3 -B "$(dirname "$P")/Scripts/pso-cache.py" preflight
# Town validates its placement against site_ground at runtime. Also require the reviewed
# visual and collision pair before any media staging. Update all three after a verified import.
(
  cd "$(dirname "$P")/Content/FreeformTerrain"
  sha256sum --strict --quiet --check - <<'ROAD_INPUTS'
68ae42e7d0f7adc7a07913cc0d34db8ad0187dc2ea909fd2f78f122c4a629f44  site_ground.json
056012d42d34229e428894362eade31c69930efce61a63949285db89dc3c537b  SM_FF_Ground_Road.uasset
f7ce86f1ac0d473e01521fd359533e6a75ff2f900838acda2eeb64cdb45536ed  SM_FF_Ground_Road_Col.uasset
ROAD_INPUTS
)
mkdir -p "$(dirname "$P")/Saved/Logs"
# Field notebook art lives in git-ignored Content/WebData/art; stage it so every package carries it (flat fallback if this fails).
python3 "$(dirname "$P")/Tools/webexport/fieldnotebook_art.py" || echo "package-linux: fieldnotebook art not staged; notebook falls back to its flat drawing" >&2
# AUDIO-SIZE-20261119: the long media (score, stems, records) as Ogg Vorbis, their PCM put aside where it is not staged
# (Tools/music/media_ogg.py). S47_MEDIA_PCM=1 packages the PCM instead (the stashed WAVEs back, the Ogg files removed).
if [[ "${S47_MEDIA_PCM:-0}" == 1 ]]; then
  python3 "$(dirname "$P")/Tools/music/media_ogg.py" restore
else
  python3 "$(dirname "$P")/Tools/music/media_ogg.py" encode --stash || {
    echo "package-linux: media_ogg.py failed; the PCM put back, package rejected" >&2
    python3 "$(dirname "$P")/Tools/music/media_ogg.py" restore; exit 1; }
fi
# VOICE-CLONES-20261122 (Tom 22 November): Audio/Raw is staged whole (DefaultGame.ini), so the retired voice banks (clones of real
# people's voices: serling, serling-intro, ensemble, ...) leave a Content tree imported before that day, and its voices.json and
# index.json, before the cook; nothing else is touched (Scripts/audio-raw.py --prune-retired).
python3 "$(dirname "$P")/Scripts/audio-raw.py" --prune-retired || { echo "package-linux: retired voice banks could not be pruned; package rejected" >&2; exit 1; }
# NOYT-STAGE-20261201: the YouTube-made sound-bank WAVEs (Scripts/noyt-stage.py) leave Audio/Raw for the cook and come back on exit.
NOYT="$(dirname "$P")/Scripts/noyt-stage.py"
trap 'python3 "$NOYT" restore' EXIT
python3 "$NOYT" stash || { echo "package-linux: YouTube-made sound files could not be kept out of the package; rejected" >&2; exit 1; }
BUILD_LOG=$(mktemp "$(dirname "$P")/Saved/Logs/package-linux.XXXXXXXX.log")
# UE 5.8's Zen oplog staging can stall after a recook. Cook loose packages for the
# normal IoStore container writer instead; this does not change the shipped renderer.
"$UE_ROOT/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$P" -noP4 -platform=Linux -clientconfig=Development \
  -build -cook -stage -pak -iostore -archive -archivedirectory="$OUT" -utf8output -nocompileeditor \
  '-UbtArgs=-MaxParallelActions=4 -NoUBA' '-AdditionalCookerOptions=-SkipZenStore' 2>&1 | tee "$BUILD_LOG"
# UAT can return success while replacing broken cooked materials with the default.
# Such a package is unusable for either visual comparison or PSO recording.
if grep -nE 'Failed to compile Material|Default Material will be used in game' "$BUILD_LOG"; then
  echo "Cooked material compilation failed; package rejected. Log: $BUILD_LOG" >&2
  exit 1
fi
# NOYT-STAGE-20261201: nothing YouTube-made in the staged tree or the paks.
python3 "$NOYT" verify "$(dirname "$P")/Saved/StagedBuilds/Linux" "$OUT/Linux" || { echo "Package rejected: YouTube-made sound files in the package" >&2; exit 1; }
# The 3D models' credits with their links (CC BY 4.0 asks for them), beside the game (Tools/freemodels/credits.py).
cp "$(dirname "$P")/CREDITS.txt" "$OUT/Linux/CREDITS.txt"

# Fail at packaging time if the release entry point or split payload was omitted.
# Keep Unreal's proven launcher unchanged; ship independent, read-only diagnostics.
LINUX_PACKAGE="$OUT/Linux"
for required in Signal47.sh Signal47/Binaries/Linux/Signal47; do
  [[ -s "$LINUX_PACKAGE/$required" ]] || { echo "Package rejected: missing $LINUX_PACKAGE/$required" >&2; exit 1; }
done
shopt -s nullglob
PAKS=("$LINUX_PACKAGE"/Signal47/Content/Paks/*.pak)
UTOCS=("$LINUX_PACKAGE"/Signal47/Content/Paks/*.utoc)
UCAS=("$LINUX_PACKAGE"/Signal47/Content/Paks/*.ucas)
((${#PAKS[@]} && ${#UTOCS[@]} && ${#UCAS[@]})) || { echo "Package rejected: incomplete PAK/UTOC/UCAS payload in $LINUX_PACKAGE" >&2; exit 1; }
chmod +x "$LINUX_PACKAGE/Signal47.sh" "$LINUX_PACKAGE/Signal47/Binaries/Linux/Signal47"
install -m 755 "$(dirname "$P")/Build/Linux/launch/Check-Linux.sh" "$LINUX_PACKAGE/Check-Linux.sh"
install -m 644 "$(dirname "$P")/Build/Linux/launch/README.md" "$LINUX_PACKAGE/LINUX-README.md"

# Portable root entry points are shipped with every archive, not just GitHub releases.
for launcher in Play.sh Play-Low.sh Install-Shortcut.sh; do
  install -m 755 "$(dirname "$P")/Build/Linux/launch/$launcher" "$OUT/$launcher"
done
install -m 644 "$(dirname "$P")/../ArtSource/Brand/icon_512.png" "$OUT/icon.png"
