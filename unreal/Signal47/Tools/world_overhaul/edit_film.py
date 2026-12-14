"""Execute in SARO_Observatory with the photo lab archive bench selected."""
from pathlib import Path
import runpy


if __name__ == '__main__':
    import unreal
    tool = Path(__file__).resolve().with_name('edit_mount.py')
    runpy.run_path(str(tool))['edit_mount'](unreal, reserve_film=True)
