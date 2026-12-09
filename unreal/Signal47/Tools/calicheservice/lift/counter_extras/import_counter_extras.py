"""Import D324 hero counter props & architectural shell trims to /Game/CalicheService/Lift/CounterExtras.

UnrealEditor-Cmd ... -run=pythonscript -script=import_counter_extras.py -unattended -NullRHI
Interchange.FeatureFlags.Import.FBX=0 must be set so FbxFactory + import_recipe +90 deg convention applies.
"""
import json
import os
import sys
from pathlib import Path

import unreal

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[2] / "fieldintegration"))
import import_recipe as recipe  # noqa: E402

DEST = "/Game/CalicheService/Lift/CounterExtras"
SRC = Path(os.path.expanduser(os.environ.get("S47_D324_EXTRAS_OUT", "~/scratch-bm/d324-codex/counter_extras/out"))).resolve()
ROWS = json.loads((HERE / "materials.json").read_text())
recipe.REPORT = SRC / "native-import.json"
recipe.report = {"status": "RUNNING", "checks": [], "meshes": []}

# (target UE size in cm (x,y,z), material index in ROWS, enforce bottom-center pivot)
MESHES = {
    "SM_CalicheLift_PaperBag":         ((28.0, 18.0, 22.0),  0, True),
    "SM_CalicheLift_WasteSack":        ((36.0, 34.0, 38.0),  0, True),
    "SM_CalicheLift_CheckFuelNote":    ((34.0,  2.0, 26.0),  0, True),
    "SM_CalicheLift_PrizeWheelStand":  ((110.0, 14.0, 122.0), 0, True),
    "SM_CalicheLift_PrizeWheelPointer": ((8.0,   4.0, 12.0),  0, True),
    "SM_CalicheLift_TradeToken":       ((7.5,   7.5,  1.4),  0, True),
    "SM_CalicheLift_CeilingTBars":     (None, 1, False),
    "SM_CalicheLift_ShopPlinth":       (None, 1, False),
    "SM_CalicheLift_CeilingVents":     (None, 1, False),
    "SM_CalicheLift_WallJunctionBox":  (None, 1, False),
    "SM_CalicheLift_JarPickledEggs":   ((20.0,  20.0, 32.0), 2, True),
    "SM_CalicheLift_JarMeatSticks":    ((20.0,  20.0, 32.0), 2, True),
    "SM_CalicheLift_JarGumballs":      ((20.0,  20.0, 32.0), 2, True),
    "SM_CalicheLift_SodaCrateStack":   ((48.0,  48.0, 86.0), 2, True),
    "SM_CalicheLift_WallCalendar86":   (None, 2, False),
}

mats = [recipe.material(row, DEST + "/Materials", SRC) for row in ROWS]
for name, (size, mat_idx, check_bottom_center) in MESHES.items():
    fbx_path = SRC / (name + ".fbx")
    mesh = recipe.import_mesh(fbx_path, DEST)
    recipe.check(name + " one material slot", len(mesh.get_editor_property("static_materials")) == 1)
    mesh.set_material(0, mats[mat_idx])
    box = mesh.get_bounding_box()
    got = (box.max.x - box.min.x, box.max.y - box.min.y, box.max.z - box.min.z)
    if size is not None:
        recipe.check(name + " size cm", all(abs(a - b) < 0.25 for a, b in zip(got, size)), got)
    if check_bottom_center:
        recipe.check(
            name + " bottom-center pivot",
            abs(box.min.z) < 0.05 and abs(box.min.x + box.max.x) < 0.10 and abs(box.min.y + box.max.y) < 0.10,
            [box.min.x, box.min.y, box.min.z],
        )
    lod_path = SRC / (name + "_LOD1.fbx")
    if lod_path.is_file():
        recipe.import_lod_same_frame(mesh, 1, lod_path, DEST)
        recipe.check_lod_frames(mesh, name, tolerance=4.0)
    settings = mesh.get_editor_property("nanite_settings")
    settings.enabled = False
    mesh.set_editor_property("nanite_settings", settings)
    recipe.check(name + " saved", unreal.EditorAssetLibrary.save_loaded_asset(mesh))
    recipe.report["meshes"].append({"name": name, "size_cm": [round(x, 3) for x in got], "lods": mesh.get_num_lods()})

recipe.report["status"] = "PASS"
recipe.flush()
