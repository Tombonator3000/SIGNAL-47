"""Open Caliche_Town directly and select Diner_backPot105. No automatic save.
Replace the passive chrome pot with a ceramic one. Check the pair on repeat.
"""
from pathlib import Path
import runpy
_api = runpy.run_path(str(Path(__file__).resolve().with_name('town_extras.py')), run_name='s47_town_extras')
globals().update({key: value for key, value in _api.items() if not key.startswith('_')})

if __name__ == '__main__':
    import unreal
    replace_selected(unreal)
