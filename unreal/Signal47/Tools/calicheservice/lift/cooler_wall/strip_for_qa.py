"""Gjør cooler_wall.blend klar for run_qa.py i samme kjøring (lagrer ingenting): bare den monterte kassa blir igjen.

  blender -b --factory-startup UT/cooler_wall.blend -P strip_for_qa.py -P ~/.claude/skills/blender-skills/scripts/run_qa.py -- cooler_wall UT/SM_...fbx

LOD1 og originalene av dør og hylle ligger oppå hverandre i origo og ville gitt falske z-fight-treff.
"""
import bpy
for ob in list(bpy.data.objects):
    n = ob.name
    if n.endswith('_LOD1') or n in ('SM_CalicheLift_CoolerDoor', 'SM_CalicheLift_CoolerShelf') or n.startswith(('UCX_SM_CalicheLift_CoolerDoor', 'UCX_SM_CalicheLift_CoolerShelf')):
        bpy.data.objects.remove(ob)
    else:
        ob.hide_viewport = ob.hide_render = False
        ob.hide_set(False)
print('QA-scene:', len(bpy.data.objects), 'objekter', flush=True)
