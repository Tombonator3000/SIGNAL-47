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
