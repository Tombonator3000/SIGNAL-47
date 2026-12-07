"""Importer disktoppens utstyr til /Game/CalicheService/Lift/CheckoutKit.

UnrealEditor-Cmd ... -run=pythonscript -script=import_checkout_kit.py -unattended -NullRHI
Eksportmappa er S47_LIFT_OUT/checkout_kit/out (S47_LIFT_OUT: ~/scratch-bm/night-20261207/lift), felles regel for alle seks (lift/import_lift.py).
IKKE kjoert i motoren ennaa: skrevet av modellagenten etter import_recipe, integratoren kjoerer foerste gang.
"""
import json
import os
import sys
from pathlib import Path

import unreal

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[2] / "fieldintegration"))
import import_recipe as recipe  # noqa: E402

DEST = "/Game/CalicheService/Lift/CheckoutKit"
SRC = (Path(os.path.expanduser(os.environ.get('S47_LIFT_OUT', '~/scratch-bm/night-20261207/lift'))) / "checkout_kit" / "out").resolve()
ROWS = json.loads((HERE / "materials.json").read_text())
recipe.REPORT = SRC / "native-import.json"
recipe.report = {"status": "RUNNING", "checks": [], "meshes": []}
# Skannerstraalen beholder spillets eget roede lysmateriale (S47MidnightStation setter det ogsaa ved kjoering).
SODA_RED_LIT = "/Game/Free/Town/gas_station/Materials/M_SodaRedLit"
# Ytre maal i cm etter import (Unreal x, y, z); Blender (x, y, z) blir (x, -y, z).
MESHES = {
    "SM_CalicheLift_CheckoutPad": (93.0, 47.0, 0.5),
    "SM_CalicheLift_ScannerBeam": (10.8, 0.8, 0.25),
    "SM_CalicheLift_CardReader": (23.0, 16.0, 4.0),
    "SM_CalicheLift_CashierDisplay": (23.0, 8.0, 16.5),
    "SM_CalicheLift_SidearmTray": (36.0, 24.0, 3.0),
}

kit = recipe.material(ROWS[0], DEST + "/Materials", SRC)
red = unreal.EditorAssetLibrary.load_asset(SODA_RED_LIT)
recipe.check("M_SodaRedLit finnes", red is not None)
for name, size in MESHES.items():
    mesh = recipe.import_mesh(SRC / (name + ".fbx"), DEST)
    recipe.check(name + " ett materialspor", len(mesh.get_editor_property("static_materials")) == 1)
    mesh.set_material(0, red if name.endswith("ScannerBeam") else kit)
    box = mesh.get_bounding_box()
    got = (box.max.x - box.min.x, box.max.y - box.min.y, box.max.z - box.min.z)
    recipe.check(name + " maal i cm", all(abs(a - b) < 0.05 for a, b in zip(got, size)), got)
    recipe.check(name + " pivot nederst i midten",
                 abs(box.min.z) < 0.02 and abs(box.min.x + box.max.x) < 0.05 and abs(box.min.y + box.max.y) < 0.05,
                 [box.min.x, box.min.y, box.min.z])
    settings = mesh.get_editor_property("nanite_settings"); settings.enabled = False
    mesh.set_editor_property("nanite_settings", settings)
    # Skannervinduet ligger paa +x og -y i Unreal (asymmetrisk merke): kontrolleres i bilde etter import.
    recipe.check(name + " lagret", unreal.EditorAssetLibrary.save_loaded_asset(mesh))
    recipe.report["meshes"].append({"name": name, "size_cm": got})
recipe.report["status"] = "PASS"
recipe.flush()
