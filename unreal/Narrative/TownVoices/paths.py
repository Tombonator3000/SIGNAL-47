"""Where the game's audio pipeline lives, and the townsfolk roles, for the TownVoices scripts (VOICE-DESIGNED-20261123).

unreal/Signal47 with Content/Audio and Scripts: this checkout's, or, in a sparse worktree without Content/Audio,
the main copy's (git's common directory), as RadioHostVoice/paths.py.

Every role is a person in FS47Caliche (S47Caliche.cpp, People()) whose lines were text since the ensemble's clones
(stack, stanton, lynch) went out. Each has its own designed voice (profile = the role's key), its own metadata folder
here and its own takes in the cache; all of them are one bank, "townvoices", keyed by voice and text as
FS47NpcDialogue (kind ensemble) looks a line up. The role key is the person's id and the voice name in the bank.
"""
from pathlib import Path
import os
import subprocess

HERE = Path(__file__).resolve().parent
BANK = 'townvoices'
FOLDER = '/Game/Audio/Voice/TownVoices'
SYNC = 'TownVoices'          # Content/Audio/TownVoices/<role>/ (generate.py --sync)
CACHE = Path.home() / '.cache/signal47-town-voices'
ROLE_ENV = 'SIGNAL47_TOWNVOICE_ROLE'

ROLES = {
    'deputy': {'speaker': 'THE DEPUTY', 'label': 'The deputy', 'actor': 'DEPUTY', 'prefix': 'DP'},
    'attendant': {'speaker': 'THE ATTENDANT', 'label': 'The gas attendant', 'actor': 'ATTENDANT', 'prefix': 'AT'},
    'radio_woman': {'speaker': 'THE WOMAN', 'label': 'The woman at the laundromat', 'actor': 'WOMAN', 'prefix': 'RW'},
    'souvenir_man': {'speaker': 'THE SOUVENIR MAN', 'label': 'The souvenir man', 'actor': 'SOUVENIR', 'prefix': 'SM'},
}


def game_root():
    local = HERE.parent.parent / 'Signal47'
    if (local / 'Scripts').is_dir() and (local / 'Content/Audio').is_dir():
        return local
    common = subprocess.run(['git', '-C', str(HERE), 'rev-parse', '--path-format=absolute', '--git-common-dir'],
                            capture_output=True, text=True).stdout.strip()
    main = Path(common).parent / 'unreal/Signal47'
    if not common or not (main / 'Scripts').is_dir():
        raise SystemExit('Found no unreal/Signal47/Scripts here or in the main copy')
    return main


def take_role(argv):
    """Remove --role NAME from argv and put the choice in the environment (the base's own subprocesses inherit it)."""
    name = os.environ.get(ROLE_ENV, '')
    if '--role' in argv:
        at = argv.index('--role')
        if at + 1 >= len(argv):
            raise SystemExit('--role needs a name: ' + ', '.join(ROLES))
        name, argv = argv[at + 1], argv[:at] + argv[at + 2:]
    if name not in ROLES:
        raise SystemExit(f'--role needs one of: {", ".join(ROLES)} (got {name!r})')
    os.environ[ROLE_ENV] = name
    return name, argv
