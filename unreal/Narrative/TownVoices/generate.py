#!/usr/bin/env python3
"""The townsfolk's own designed voices over their lines in manifest.json, through the existing pipeline (VOICE-DESIGNED-20261123).

All synthesis, trimming, levelling and resampling is EveningShift/voice/generate.py (OmniVoice, English, seed 42 and
retakes.json, -20 dBFS active RMS, peak <= -2 dBFS, trimmed, 48 kHz PCM16 mono), as RadioHostVoice/generate.py uses it.
One role at a time (--role, paths.ROLES); only the cue list and the profile differ:

  --voice ROLE        the pinned profile of that role in casting.json here (create_profiles.py --pin ROLE CANDIDATE).
                      Metadata in <role>/ here, takes in ~/.cache/signal47-town-voices/<role>/<role>/takes.
  --voice CANDIDATE   a candidate made by create_profiles.py (profiles.json), for auditions. Metadata and
                      takes in ~/.cache/signal47-town-voices/<role>/CANDIDATE.

No clone is ever read or written: role_for() only knows the pinned designs and the design candidates of the role.

  python3 generate.py --role deputy --voice deputy_flat --only DP_first_1 DP_map_3
  python3 generate.py --role deputy                  # every missing take, the pinned profile
  python3 generate.py --role deputy --until-asr ID... --attempts 3
  python3 generate.py --role deputy --sync <Signal47>/Content/Audio/TownVoices/deputy

It refuses to start (ReservationBusy, exit 75) while the game or an Unreal editor runs. Use session.py for real runs:
it also holds the heavy production reservation and stops VoiceStudio afterwards.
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
from paths import game_root, take_role, ROLES, CACHE  # noqa: E402,F401
BASE_PATH = HERE.parent / 'EveningShift/voice/generate.py'
CASTING = HERE / 'casting.json'
CREATED = HERE / 'profiles.json'
VOICE_ENV = 'SIGNAL47_TOWNVOICE_VOICE'


def take_voice(argv, role):
    voice = os.environ.get(VOICE_ENV, role)
    if '--voice' in argv:
        at = argv.index('--voice')
        if at + 1 >= len(argv):
            raise SystemExit('--voice needs a name: the role or one of its candidates in profiles.json')
        voice, argv = argv[at + 1], argv[:at] + argv[at + 2:]
    os.environ[VOICE_ENV] = voice
    return voice, argv


def role_for(role, voice):
    """The VoiceStudio profile the takes are bound to; the base checks name, kind and reference hash live."""
    casting = json.loads(CASTING.read_text())['profiles'][role]
    if voice == role:
        if not casting.get('profile_id'):
            raise SystemExit(f'Profile {role} is still a proposal: run create_profiles.py --pin {role} CANDIDATE')
        return casting
    if voice not in casting['candidates']:
        raise SystemExit(f'{voice!r} is not a candidate of {role}')
    created = json.loads(CREATED.read_text())['profiles'] if CREATED.exists() else {}
    if voice not in created:
        raise SystemExit(f'No created candidate {voice!r}: run create_profiles.py first (profiles.json)')
    return {**created[voice], 'actors': [ROLES[role]['actor']]}


def meta_dir(role, voice):
    """generation.json, retakes.json and verification.json: committed in <role>/ for the pinned voice, in the cache for auditions."""
    here = HERE / role
    here.mkdir(exist_ok=True)
    if voice == role:
        return here
    target = CACHE / role / voice / 'meta'
    target.mkdir(parents=True, exist_ok=True)
    for name in ('speech-overrides.json', 'asr-review.json'):
        if (here / name).exists():
            shutil.copy2(here / name, target / name)
    return target


def manifest_cues():
    manifest = json.loads((HERE / 'manifest.json').read_text())
    return [{'line_id': e['id'], 'actor': ROLES[ROLE]['actor'], 'channel': e['channel'], 'voice_profile': ROLE, 'text': e['text'],
             'source': e['source'], 'pack': 'town'}
            for e in manifest['lines'] if e['status'] == 'voice' and e['role'] == ROLE]


def busy_process():
    """The game, or a live Unreal editor or commandlet (zombies do not count)."""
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


ROLE, sys.argv = take_role(sys.argv)
VOICE, sys.argv = take_voice(sys.argv, ROLE)
spec = importlib.util.spec_from_file_location('signal47_existing_voice_pipeline', BASE_PATH)
base = importlib.util.module_from_spec(spec)
spec.loader.exec_module(base)
base.HERE = meta_dir(ROLE, VOICE)
base.PACK = HERE
base.HOME_DATA = CACHE / ROLE / VOICE
base.__file__ = str(Path(__file__).resolve())
base.cues = manifest_cues
base.load_casting = lambda: {'profiles': {ROLE: role_for(ROLE, VOICE)}}
HOME_DATA = base.HOME_DATA
for name in ('RATE', 'PEAK_CAP_DBFS', 'TARGET_ACTIVE_RMS_DBFS', 'metrics', 'atomic_json', 'integrated_lufs'):
    globals()[name] = getattr(base, name)
cues = manifest_cues

HOLD = CACHE / 'HOLD_CONTENT'  # while a delivery chain packages from the main copy: no writes under Content/

if __name__ == '__main__':
    if '--sync' in sys.argv and HOLD.exists():
        raise SystemExit(f'{HOLD} exists: a delivery is packaging, so nothing is synced to Content/ now (remove it and run --sync again)')
    refuse_while_busy(sys.argv)
    base.main()
