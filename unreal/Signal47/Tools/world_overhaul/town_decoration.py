"""In Caliche_Town, place one untagged StaticMeshActor or Alt-drag existing decoration.
Move clear of the source, select only the new object and run this script before saving.
This is for passive scenery. Actor Hidden In Game is deliberate until Town becomes visible.
"""
from pathlib import Path
import runpy
_api = runpy.run_path(str(Path(__file__).resolve().with_name('town_extras.py')), run_name='s47_town_extras')
globals().update({key: value for key, value in _api.items() if not key.startswith('_')})

if __name__ == '__main__':
    import unreal
    approve_selected(unreal)
