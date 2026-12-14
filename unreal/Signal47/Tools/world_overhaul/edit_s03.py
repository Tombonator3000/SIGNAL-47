"""Run with the exterior arch selected in SARO_Observatory. No automatic save."""
from pathlib import Path
import runpy


if __name__ == '__main__':
    import unreal
    tool = Path(__file__).resolve().with_name('edit_mount.py')
    runpy.run_path(str(tool))['edit_mount'](unreal, s03=True)
