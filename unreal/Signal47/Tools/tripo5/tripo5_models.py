"""The five Tripo figures of the AlienEncounterConcepts sheets (Tom, H3.1 HD, 18 November 2026): one table for prepare.py,
preview.py, inspect_glb.py and import_assets.py. Private paid-plan output: nothing here or made from it goes into Git but these
scripts; the native assets go to /Game/Licensed/Tripo5 (Content/Licensed is ignored, /Game/Licensed is cooked whole).
"""
from pathlib import Path
import os

SRC = Path(os.environ.get('S47_TRIPO5_SRC', str(Path.home() / 'SIGNAL-47/Docs/Design/World/AlienEncounterConcepts/Tripo')))
OUT = Path(os.environ.get('S47_TRIPO5_OUT', str(Path.home() / 'Assets/tripo5-20261121-unreal')))
DEST = '/Game/Licensed/Tripo5'

# height_m: the whole figure, foot (or the Flatwoods hem) to the top. The account each follows is in the README.
MODELS = [
    {'id': 'pascagoula', 'src': 'S47_Pascagoula_H31.glb', 'name': 'SM_Tripo5_Pascagoula', 'height_m': 1.50,
     'label': 'Pascagoula (1973): compact wrinkled figure with grasping claws'},
    {'id': 'quarouble', 'src': 'S47_Quarouble_H31.glb', 'name': 'SM_Tripo5_Quarouble', 'height_m': 1.00,
     'label': 'Quarouble (1954): short broad figure in a dark suit, big helmet, dark visor'},
    {'id': 'kelly', 'src': 'S47_Kelly_Hopkinsville_H31.glb', 'name': 'SM_Tripo5_Kelly', 'height_m': 1.00,
     'label': 'Kelly-Hopkinsville (1955): small, big pointed ears, long arms, claw fingers'},
    {'id': 'flatwoods', 'src': 'S47_Flatwoods_H31.glb', 'name': 'SM_Tripo5_Flatwoods', 'height_m': 3.00, 'hover': True,
     'label': 'Flatwoods (1952): tall hovering figure, rust-red face, leaf collar, wide green lower body'},
    {'id': 'petare', 'src': 'S47_Petare_H31.glb', 'name': 'SM_Tripo5_Petare', 'height_m': .90,
     'label': 'Petare (1954): low bristly figure, flat face, heavy forearms, broad feet'},
]
LOD0_TRIS = 40000
LOD1_TRIS = 10000
