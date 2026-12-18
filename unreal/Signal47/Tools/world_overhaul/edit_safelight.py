"""Run with Photo lab - Utility fittings selected in SARO_Observatory."""
from pathlib import Path
import runpy


if __name__ == '__main__':
    import unreal
    tool = Path(__file__).resolve().with_name('edit_mount.py')
    runpy.run_path(str(tool))['edit_mount'](unreal, safelight=True)
