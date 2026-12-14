"""Prepare both school pads and the basement for a private terrain trial. Never save the level."""
from pathlib import Path
import runpy

if __name__ == '__main__':
    import unreal
    here = Path(__file__).resolve().parent
    school = runpy.run_path(str(here.parent/'world_overhaul/select_school.py'))
    extras = here.parent/'world_overhaul/town_extras.py'
    if extras.is_file():
        school['town_extras'] = runpy.run_path(str(extras))
    runpy.run_path(str(here/'grange_pad.py'))['export_selection'](unreal, school)
