#!/bin/bash
# Builds the game's sounds for Unreal from unreal/AudioSource and imports them (WEB-OUT-20261118: Tom removed
# the web version on 18 November 2026; the recordings it held for the game were moved to unreal/AudioSource):
#   Content/Audio/Raw     the recordings core/Audio.ts decodes (the free sounds, the character lines on the
#                         telephone) as WAVE files with index.json, and voices.json
#                         (every voice bank's catalog), for the game's own Web Audio (Scripts/audio-raw.py)
#                         plus bounded-stream PCM in Raw/media/{music,radio}, and the lazy voice banks
#                         in Raw/voice (the RadioVoice banks; outside index.sources, never all preloaded)
#   Content/Licensed/Raw  the same for the bought sounds, if the private clone is there
#   /Game/Audio/Sfx       the free sounds in AudioSource/sfx (CC0 and CC BY, see unreal/THIRD_PARTY_NOTICES.md)
#   /Game/Audio/Music     the music in AudioSource/music (CC BY, credited in the game)
#   /Game/Audio/Radio     the radio programmes in AudioSource/radio
#   /Game/Audio/Voice/<Bank>  the voice banks (radiocast) as v_<file>, looked up through
#                         Content/Audio/Raw/voices.json (S47_AUDIO_VOICES=0 leaves them out). KINSKI-READ-OUT,
#                         Tom 9 November 2026: the kinski bank (a clone of a real person's voice) is not imported
#                         any more. VOICE-OUT-3, the same day: nor are the ensemble's bacall, price and lynch clips
#                         (clones too; RETIRED_BANKS in audio-raw.py). VOICE-CLONES-20261122 (Tom 22 November):
#                         the Serling banks (serling, serling-intro) and the rest of the ensemble (stanton, stack)
#                         are gone from AudioSource as well; nothing of theirs is staged or imported
#   /Game/Audio/Synth     tones the prologue still plays by file name (beep_1200 ...), made here as WAV
#   /Game/Licensed/Sfx    the bought sounds from the private SIGNAL-47-assets clone's sfx, if it is there
#                         (S47_LICENSED_SFX; default where it was cloned, web/src/assets/licensed/sfx, outside Git)
# Content/Audio and Content/Licensed are ignored by Git; run this after a fresh clone. The raw step needs
# only python3 and ffmpeg; the asset import needs the editor target built and no editor of this project open.
# S47_PROJECT=<dir of Signal47.uproject> imports into another checkout (its unreal/AudioSource is the source).
# S47_AUDIO_RAW_ONLY=1 refreshes only the runtime recordings, without an Unreal asset import.
# S47_AUDIO_EVENING_ONLY=1 imports only the supplied EveningShift bank and preserves all other audio.
# S47_EVENING_WAV_DIR overrides Content/Audio/EveningShift (the 53 approved originals of the other roles;
# Dale's 56 come from Content/Audio/DaleVoice).
set -euo pipefail
UE_ROOT=${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.9.0}
SCRIPTS="$(cd "$(dirname "$0")" && pwd)"
D="$(cd "${S47_PROJECT:-$SCRIPTS/..}" && pwd)"
python3 -IB "$(dirname "$0")/check_engine.py" "$D/Signal47.uproject" "$UE_ROOT" || exit 1
ROOT="$(cd "$D/../.." && pwd)"
STAGE=${S47_AUDIO_STAGE:-$HOME/scratch-bm/Signal47-audio}
SRC="$ROOT/unreal/AudioSource"
LICENSED_SFX=${S47_LICENSED_SFX:-$ROOT/web/src/assets/licensed/sfx}
# Check executables, not parent shell command strings mentioning an editor command.
python3 - <<'PY'
import os
import sys
for pid in os.listdir('/proc'):
    if not pid.isdigit():
        continue
    try:
        executable = os.path.basename(os.readlink('/proc/%s/exe' % pid))
    except (FileNotFoundError, PermissionError, ProcessLookupError):
        continue
    if executable in ('UnrealEditor', 'UnrealEditor-Cmd'):
        sys.exit('S47: an Unreal editor is running (PID %s); close it before importing audio.' % pid)
PY
evening_dir=${S47_EVENING_WAV_DIR:-$D/Content/Audio/EveningShift}
raw_options=()
if [ "${S47_AUDIO_EVENING_ONLY:-0}" = 1 ]; then
  raw_options+=(--evening-only)
fi
if [ -d "$evening_dir" ] || [ "${S47_AUDIO_EVENING_ONLY:-0}" = 1 ]; then
  raw_options+=(--evening-wav-dir "$evening_dir")
fi
python3 "$SCRIPTS/audio-raw.py" --source "$SRC" --licensed "$LICENSED_SFX" --content "$D/Content" "${raw_options[@]}"
# Freeform's recorded night (CC0, Tools/nightsounds/KILDER.md): Raw/night, read by the game at run time
python3 -I "$D/Tools/nightsounds/prepare.py" --stage "$D/Content"
# CB-SOUND-20261115: the CB's and the walkie's recorded chatter (Public Domain Mark, Tools/cbsounds/KILDER.md): Raw/cb, read at run time
python3 -I "$D/Tools/cbsounds/prepare.py" --stage "$D/Content"
# ARRAY-SOUND3-20261124: the array's own made sounds (the mesh's wind and creaks, the pedestal's hum, a burnt relay's chatter): Raw/night
python3 -I "$SCRIPTS/make-array-sounds.py" --stage "$D/Content"
[ "${S47_AUDIO_RAW_ONLY:-0}" != 1 ] || exit 0
rm -rf "${STAGE:?}/wav"
mkdir -p "$STAGE/wav"

conv() { # group srcdir [rate [prefix]]: rate '' keeps each file's own
  local group=$1 dir=$2 rate=${3-44100} prefix=${4-}
  [ -d "$dir" ] || { echo "skip $group: no $dir"; return; }
  mkdir -p "$STAGE/wav/$group"
  for f in "$dir"/*.mp3 "$dir"/*.wav; do
    [ -f "$f" ] || continue
    local name; name=$(basename "${f%.*}")
    if [ -n "$rate" ]; then
      ffmpeg -loglevel error -y -i "$f" -ar "$rate" -c:a pcm_s16le "$STAGE/wav/$group/$prefix$name.wav"
    else
      ffmpeg -loglevel error -y -i "$f" -c:a pcm_s16le "$STAGE/wav/$group/$prefix$name.wav"
    fi
  done
  echo "$group: $(ls "$STAGE/wav/$group" | wc -l) files"
}
if [ "${S47_AUDIO_EVENING_ONLY:-0}" != 1 ]; then
  conv Sfx "$SRC/sfx"
  conv Music "$SRC/music"
  conv Radio "$SRC/radio"
  conv Licensed "$LICENSED_SFX"
  if [ "${S47_AUDIO_VOICES:-1}" != 0 ]; then
    # VOICE-CLONES-20261122: radiocast only; serling, serling-intro and ensemble (clones of real people's voices) are gone
    for bank in radiocast:Radiocast; do
      conv "Voice/${bank#*:}" "$SRC/voice/${bank%%:*}" '' v_
    done
  fi
  python3 "$SCRIPTS/make-synth.py" "$STAGE/wav/Synth"
  echo "Synth: $(ls "$STAGE/wav/Synth" | wc -l) files"
fi
if [ -d "$evening_dir" ] && [ "${S47_AUDIO_VOICES:-1}" != 0 ]; then
  mkdir -p "$STAGE/wav/Voice/Evening"
  for f in "$evening_dir"/*.wav; do
    cp -- "$f" "$STAGE/wav/Voice/Evening/v_$(basename "$f")"
  done
  # DALE-STORY-SWAP: Dale's evening cues are his own takes (Content/Audio/DaleVoice), as the manifest says
  while IFS= read -r f; do
    cp -- "$D/Content/Audio/$f" "$STAGE/wav/Voice/Evening/v_$(basename "$f")"
  done < <(python3 -c 'import json,sys; m=json.load(open(sys.argv[1])); [print(r["audio_file"]) for r in m["recordings"] if r["recording_required"] and (r["audio_file"] or "").startswith("DaleVoice/")]' "$ROOT/unreal/Narrative/EveningShift/generated/recording_manifest.json")
  echo "Voice/Evening: $(ls "$STAGE/wav/Voice/Evening" | wc -l) original PCM files staged without conversion"
fi
PYTHONPATH="$SCRIPTS${PYTHONPATH:+:$PYTHONPATH}" python3 -c 'from unreal_guard import require_idle; require_idle()'
S47_AUDIO_STAGE="$STAGE/wav" "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor-Cmd" "$D/Signal47.uproject" -run=pythonscript -script="$SCRIPTS/import-audio.py" -unattended -nullrhi -nosplash 2>&1 | grep -E "S47:|Error:|Traceback" | grep -v "LogPython: Display: Python" | grep -v "Toolset\|toolset\|ToolsetDefinition" | tail -40
