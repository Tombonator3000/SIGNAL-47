"""Ett kall bygger alt for soda_machine: maler kartene (venv-python, utenfor Blender) og kjoerer saa lift_blender (FBX, LOD1, UCX,
forhaandsvisning, kontroll).

  python3 ~/.claude/skills/signal47-nattskift/scripts/q.py blender -b --factory-startup -P build_soda_machine.py -- UTMAPPE [build,preview,check]

Bare gjennom Blender-koeen og bare naar ~/scratch-bm/night-20261207/BLENDER_OK finnes. S47_LIFT_VENV peker paa en venv med
numpy og Pillow (standard: ~/scratch-bm/night-20261207/lift/cooler_wall/venv)."""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
a = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
OUT = os.path.abspath(a[0]) if a else os.path.join(HERE, 'out')
STAGES = (a[1] if len(a) > 1 else 'build,preview,check').split(',')
VENV = os.path.expanduser(os.environ.get('S47_LIFT_VENV', '~/scratch-bm/night-20261207/lift/cooler_wall/venv'))
subprocess.check_call([os.path.join(VENV, 'bin', 'python'), os.path.join(HERE, 'paint_soda.py'), OUT])
import lift_blender
lift_blender.job(os.path.join(HERE, 'soda_spec.py'), OUT, STAGES)
