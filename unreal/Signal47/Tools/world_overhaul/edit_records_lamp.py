"""Select Records_workTable in SARO_Observatory, then run this script.
Move RecordsLampMount in Details along relative X from 58 to 68 cm.
Keep Y at -25 and Z at 77. Run again to check. Save the level yourself.
The moved lamp needs the replacement extinguisher, bracket and room fittings.
"""
from pathlib import Path
import runpy


if __name__ == '__main__':
    import unreal
    tool = Path(__file__).resolve().with_name('edit_mount.py')
    runpy.run_path(str(tool))['edit_mount'](unreal, records_lamp=True)
