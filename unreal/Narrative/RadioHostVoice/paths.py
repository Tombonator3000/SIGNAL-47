"""Where the game's audio pipeline lives, for the RadioHostVoice scripts.

unreal/Signal47 with Content/Audio and Scripts: this checkout's, or, in a sparse worktree without Content/Audio,
the main copy's (git's common directory). That is where the pipeline keeps its git-ignored audio anyway.
"""
from pathlib import Path
import subprocess

HERE = Path(__file__).resolve().parent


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


# EARL-TOWN-20261118: two sets of lines in the same designed voice (profile radiohost), each its own bank, as the old
# artbell / artbell-town pair was. "radio" is Earl on 1420 AM (FS47Radio::HostBank, kind host); "town" is Earl met at
# the station door in Caliche (FS47EarlDialogue, kind earl). Chosen with --set NAME or SIGNAL47_RADIOHOST_SET, which
# the scripts pass on to their own subprocesses.
SETS = {
    'radio': {'pack': 'freeform', 'bank': 'radiohost', 'folder': '/Game/Audio/Voice/RadioHost', 'sync': 'RadioHostVoice',
              'meta': '', 'cache': '', 'time_bank': True, 'pack_id': 'signal47_radiohost_freeform',
              'voice': 'Earl, 1420 AM host, original designed synthetic voice',
              'scope': 'Freeform 1420 host lines with status voice and the time bank; templates with other runtime parts '
                       'and Story lines are not in this bank.'},
    'town': {'pack': 'town', 'bank': 'radiohost-town', 'folder': '/Game/Audio/Voice/RadioHostTown', 'sync': 'RadioHostTownVoice',
             'meta': 'town', 'cache': 'town', 'time_bank': False, 'pack_id': 'signal47_radiohost_town',
             'voice': 'Earl in town (Caliche, the 1420 door), the same original designed synthetic voice',
             'scope': "Earl's lines in his conversation at the station door in Caliche (S47Caliche.cpp, person host)."},
}
SET_ENV = 'SIGNAL47_RADIOHOST_SET'


def take_set(argv):
    """Remove --set NAME from argv and put the choice in the environment; returns (name, the set, argv)."""
    import os
    name = os.environ.get(SET_ENV, 'radio')
    if '--set' in argv:
        at = argv.index('--set')
        if at + 1 >= len(argv):
            raise SystemExit('--set needs a name: ' + ', '.join(SETS))
        name, argv = argv[at + 1], argv[:at] + argv[at + 2:]
    if name not in SETS:
        raise SystemExit(f'Unknown set {name!r}: ' + ', '.join(SETS))
    os.environ[SET_ENV] = name
    return name, SETS[name], argv
