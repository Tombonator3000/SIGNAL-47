"""Run after moving the full Operations desk selection, before saving."""
from pathlib import Path
import runpy

if __name__ == '__main__':
    import unreal
    runpy.run_path(str(Path(__file__).with_name('select_dale.py')))['fit_dale_cable'](unreal)
