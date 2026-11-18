#!/usr/bin/env python3
"""The 1420 host's own designed voice over every voiced line of manifest.json, through the existing pipeline.

All synthesis, trimming, levelling and resampling is EveningShift/voice/generate.py (OmniVoice, English, seed 42
and retakes.json, broadcast mastering, -20 dBFS active RMS, peak <= -2 dBFS, trimmed with 80/200 ms air,
48 kHz PCM16 mono), exactly as DaleVoice/generate.py uses it. Only the cue list and the profile differ:

  --voice radiohost   the pinned profile "radiohost" in casting.json here (create_profiles.py --pin).
                      Metadata here, takes in ~/.cache/signal47-radiohost-voice/radiohost/takes.
  --voice CANDIDATE   a candidate made by create_profiles.py (profiles.json), for auditions. Metadata and
                      takes in ~/.cache/signal47-radiohost-voice/CANDIDATE.

The old artbell bank (a clone of a real radio host, deprecated_for_new_lines) is never read or written, and no
take is ever made with that profile: role_for() only knows radiohost and the design candidates.

  python3 generate.py --voice radiohost_low --only NL_e01 NL_c03_host NL_f01_host RA_sign_off_seq_2
  python3 generate.py --limit 40                    # next 40 missing takes, voice radiohost
  python3 generate.py --until-asr ID... --attempts 3
  python3 generate.py --sync <Signal47>/Content/Audio/RadioHostVoice
  python3 generate.py --set town ...                # Earl in town (EARL-TOWN-20261118): the manifest's pack town,
                                                    # metadata in town/, takes in ~/.cache/signal47-radiohost-voice/town/

It refuses to start (ReservationBusy, exit 75) while the game or an Unreal editor is running, so
~/.claude/skills/signal47-nattskift/scripts/q.py waits for its turn. Use session.py for real runs: it also
holds the heavy production reservation and stops VoiceStudio afterwards.
"""
from pathlib import Path
import importlib.util
import json
import os
import shutil
import subprocess
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from paths import game_root, take_set  # noqa: E402,F401  (session.py and catalog.py use it from here too)
NARRATIVE = HERE.parent
BASE_PATH = NARRATIVE / 'EveningShift/voice/generate.py'
CASTING = HERE / 'casting.json'
CREATED = HERE / 'profiles.json'
CACHE = Path.home() / '.cache/signal47-radiohost-voice'
ROLE = 'radiohost'
ACTOR = 'HOST'
SPOKEN = ('voice', 'time_part', 'time_frame')


def take_voice(argv):
    """Remove --voice NAME from argv (the base parser does not know it); the choice also goes to the
    environment, so the base's own retake subprocess (--until-asr) runs with the same voice."""
    voice = os.environ.get('SIGNAL47_RADIOHOST_VOICE', ROLE)
    if '--voice' in argv:
        at = argv.index('--voice')
        if at + 1 >= len(argv):
            raise SystemExit('--voice needs a name: radiohost or a candidate in profiles.json')
        voice, argv = argv[at + 1], argv[:at] + argv[at + 2:]
    os.environ['SIGNAL47_RADIOHOST_VOICE'] = voice
    return voice, argv


def role_for(voice):
    """The VoiceStudio profile the takes are bound to; the base checks name, kind and reference hash live."""
    if voice == ROLE:
        role = json.loads(CASTING.read_text())['profiles'][ROLE]
        if not role.get('profile_id'):
            raise SystemExit('Profile radiohost is still a proposal: choose a candidate and run create_profiles.py --pin NAME')
        return role
    created = json.loads(CREATED.read_text())['profiles'] if CREATED.exists() else {}
    if voice not in created:
        raise SystemExit(f'No created candidate {voice!r}: run create_profiles.py first (profiles.json)')
    return {**created[voice], 'actors': [ACTOR]}


def meta_dir(voice):
    """generation.json, retakes.json and verification.json: committed here for radiohost, in the cache for auditions."""
    here = HERE / SET['meta']
    if voice == ROLE:
        here.mkdir(exist_ok=True)
        return here
    target = CACHE / SET['cache'] / voice / 'meta'
    target.mkdir(parents=True, exist_ok=True)
    for name in ('speech-overrides.json', 'asr-review.json'):
        if (here / name).exists():
            shutil.copy2(here / name, target / name)
    return target


def manifest_cues():
    manifest = json.loads((HERE / 'manifest.json').read_text())
    return [{'line_id': e['id'], 'actor': ACTOR, 'channel': e['channel'], 'voice_profile': ROLE, 'text': e['text'],
             'source': e['source'], 'pack': e['pack']}
            for e in manifest['lines'] if e['status'] in SPOKEN and e['pack'] == SET['pack']]


def busy_process():
    """The game, or a live Unreal editor or commandlet (the kernel cuts names to 15 characters).
    Zombies left behind by a finished job do not count."""
    listing = subprocess.run(['ps', '-eo', 'stat=,comm='], capture_output=True, text=True).stdout
    for row in listing.splitlines():
        stat, _, comm = row.strip().partition(' ')
        comm = comm.strip()
        if stat.startswith('Z'):
            continue
        if comm == 'Signal47' or comm.startswith('UnrealEditor'):
            return comm
    return None


def refuse_while_busy(argv):
    if '--sync' in argv:
        return
    name = busy_process()
    if name:
        print(f'ReservationBusy: {name} is running; no GPU work while Tom plays or Unreal works', file=sys.stderr)
        raise SystemExit(75)


LINE_SET, SET, sys.argv = take_set(sys.argv)
VOICE, sys.argv = take_voice(sys.argv)
spec = importlib.util.spec_from_file_location('signal47_existing_voice_pipeline', BASE_PATH)
base = importlib.util.module_from_spec(spec)
spec.loader.exec_module(base)
base.HERE = meta_dir(VOICE)
base.PACK = HERE
base.HOME_DATA = CACHE / SET['cache'] / VOICE
base.__file__ = str(Path(__file__).resolve())
base.cues = manifest_cues
base.load_casting = lambda: {'profiles': {ROLE: role_for(VOICE)}}
HOME_DATA = base.HOME_DATA
for name in ('RATE', 'PEAK_CAP_DBFS', 'TARGET_ACTIVE_RMS_DBFS', 'metrics', 'atomic_json', 'integrated_lufs'):
    globals()[name] = getattr(base, name)
cues = manifest_cues

if __name__ == '__main__':
    refuse_while_busy(sys.argv)
    base.main()
