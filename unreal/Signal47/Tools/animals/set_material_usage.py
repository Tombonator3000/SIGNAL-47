"""Sets material usage flags that a cooked game cannot add (PT-FARM-GROUND-20261109). Idempotent: a flag already set is not touched and
nothing is saved for it. Prints one line per material and flag starting S47USAGE, with before and after.

  - skeletal mesh usage on every material of the rigged farm animals (/Game/Free/Animals/Dog/SK_Dog, .../Coyote/SK_Coyote): without it
    the engine draws its grey default material on the skinned body (Tom's "something big and grey" by the cows). The glTF import's
    instances get the override on themselves (the shared Interchange master is left alone), a plain Material gets the base flag.
  - instanced static mesh usage on /Game/TownBuildings/Materials/M_Town_Metal and M_Town_DarkWood (drawn through the HISM path).

Which assets are in Git: the two M_Town_* materials are tracked; /Game/Free/ (the animals) is gitignored (unreal/.gitignore), so the dog
and coyote change stays on this machine and must be redone after a fresh import (rerun this script, it is cheap).

Run with no other Unreal job, through the reservation:
  python3 ~/.claude/skills/signal47-nattskift/scripts/q.py UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=Tools/animals/set_material_usage.py -unattended -nullrhi -nosplash
(cwd unreal/Signal47; use the full path of UnrealEditor-Cmd if it is not on PATH.) Set S47_USAGE_DRY=1 to only report.
"""
import os
from pathlib import Path
import sys
import unreal

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from material_usage import ensure_usage  # noqa: E402

E = unreal.EditorAssetLibrary
APPLY = os.environ.get('S47_USAGE_DRY') != '1'
SKELETAL = unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH
INSTANCED = unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES
ANIMALS = ('Dog', 'Coyote')
TOWN = ('/Game/TownBuildings/Materials/M_Town_Metal', '/Game/TownBuildings/Materials/M_Town_DarkWood')
changed = 0


def report(rows):
    global changed
    for r in rows:
        flipped = (not r['before']) and r['after']
        changed += 1 if flipped else 0
        unreal.log_warning('S47USAGE %s %s before=%s after=%s%s' % (
            r['material'], r['usage'], r['before'], r['after'], ' CHANGED' if flipped else ('' if r['after'] else ' STILL MISSING' if APPLY else ' (dry run)')))


def animal_materials(animal):
    path = '/Game/Free/Animals/%s/SK_%s' % (animal, animal)
    mesh = E.load_asset(path)
    if not mesh:
        unreal.log_warning('S47USAGE %s: no mesh at %s (not imported on this machine)' % (animal, path))
        return
    seen = set()
    for slot in mesh.get_editor_property('materials'):
        mat = slot.get_editor_property('material_interface')
        if not mat:
            unreal.log_warning('S47USAGE %s: a slot has no material' % animal)
            continue
        if mat.get_path_name() in seen:
            continue
        seen.add(mat.get_path_name())
        yield mat


for animal in ANIMALS:
    for mat in animal_materials(animal):
        try:
            report(ensure_usage(mat, [SKELETAL], APPLY))
        except Exception as err:
            unreal.log_warning('S47USAGE %s: %s' % (mat.get_path_name(), err))

for path in TOWN:
    mat = E.load_asset(path)
    if not mat:
        unreal.log_warning('S47USAGE %s: not found' % path)
        continue
    try:
        report(ensure_usage(mat, [INSTANCED], APPLY))
    except Exception as err:
        unreal.log_warning('S47USAGE %s: %s' % (path, err))

unreal.log_warning('S47USAGE DONE: %d flag(s) set%s' % (changed, '' if APPLY else ' (dry run: nothing saved)'))
