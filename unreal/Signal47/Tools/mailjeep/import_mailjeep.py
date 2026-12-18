"""Importerer postjeepen (Tools/mailjeep/prepare.py) til /Game/Free/MailJeep for FS47MailCarModel.

Libau Medias «FREE 1950s American Postal van (based on Jeep)», CC BY 4.0, endret. /Game/Free er ignorert av Git som de
andre gratismodellene; uten importen bygger FS47MailCarModel den gamle bilen av kube og sylinder.

Kjør gjennom import_mailjeep.sh (ingen editor av prosjektet åpen, ikke mens Tom spiller), eller:
  S47_MAILJEEP_DIR=~/scratch-bm/mailjeep-20261117 UnrealEditor-Cmd Signal47.uproject \
    -run=pythonscript -script=Tools/mailjeep/import_mailjeep.py -unattended -nullrhi -nosplash
Bruker den målte FBX-oppskriften (fieldintegration/import_recipe.py: UEcm=(Bx,-By,Bz)*100), ingen materialer importeres
(C++ toner sporene MJ_* med M_Web_Lit_Opaque). Kontrollerer mål, spor og navsentre mot contract.json og mot C++-konstantene,
og skriver rapporten import-report.json i kildemappen.
"""
import importlib.util
import json
import os
from pathlib import Path

import unreal

HERE = Path(__file__).resolve().parent
DEST = '/Game/Free/MailJeep'
SRC = Path(os.environ.get('S47_MAILJEEP_DIR', '~/scratch-bm/mailjeep-20261117')).expanduser()
PARTS = ['Body', 'Beacon', 'Wheel_FL', 'Wheel_FR', 'Wheel_RL', 'Wheel_RR']
# Samme tall som S47MailJeepLocal::Hubs og WheelRadius i S47MailBox.cpp (cm i bilens UE-ramme).
HUBS_CM = {'FL': (-62.65, -128.94, 35.42), 'FR': (62.65, -128.94, 35.42), 'RL': (-62.65, 100.24, 35.42), 'RR': (62.65, 100.24, 35.42)}
RADIUS_M = .3542
TOL_CM = 1.5


def main():
    os.environ.setdefault('S47_FIELD_REPORT', str(SRC / 'import-recipe-report.json'))
    spec = importlib.util.spec_from_file_location('s47_mailjeep_recipe', HERE.parent / 'fieldintegration/import_recipe.py')
    R = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(R)
    contract = json.loads((SRC / 'contract.json').read_text())
    report = {'source': str(SRC), 'destination': DEST, 'meshes': [], 'checks': []}

    def check(name, ok, detail=None):
        report['checks'].append({'name': name, 'pass': bool(ok), 'detail': detail})
        (SRC / 'import-report.json').write_text(json.dumps(report, indent=2) + '\n')
        if not ok:
            raise RuntimeError('MAILJEEP: %s: %s' % (name, detail))

    for tag, hub in HUBS_CM.items():
        got = contract['wheels'][tag]['hub_m']
        want = (got[0] * 100, -got[1] * 100, got[2] * 100)
        check('Nav %s som i C++' % tag, all(abs(a - b) < .5 for a, b in zip(want, hub)), (want, hub))
        check('Hjulradius %s som i C++' % tag, abs(contract['wheels'][tag]['diameter_m'] / 2 - RADIUS_M) < .005)
    for part in PARTS:
        name = 'SM_MailJeep_' + part
        row = contract['parts'][name]
        mesh = R.import_mesh(SRC / row['fbx'], DEST)
        slots = [str(s.get_editor_property('material_slot_name')) for s in mesh.get_editor_property('static_materials')]
        check(name + ' spor', sorted(slots) == sorted(row['slots']), slots)
        box = mesh.get_bounding_box()
        lo, hi = row['bounds_local_m']
        # UE=(Bx,-By,Bz)*100: y-grensene bytter plass.
        want_lo = (lo[0] * 100, -hi[1] * 100, lo[2] * 100)
        want_hi = (hi[0] * 100, -lo[1] * 100, hi[2] * 100)
        got_lo = (box.min.x, box.min.y, box.min.z)
        got_hi = (box.max.x, box.max.y, box.max.z)
        check(name + ' mål og retning', all(abs(a - b) < TOL_CM for a, b in zip(want_lo + want_hi, got_lo + got_hi)),
              {'want': [want_lo, want_hi], 'got': [got_lo, got_hi]})
        unreal.EditorAssetLibrary.set_metadata_tag(mesh, 'S47Owner', 'S47MailJeep_v1')
        unreal.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False)
        report['meshes'].append({'asset': DEST + '/' + name, 'tris': row['tris'], 'slots': slots})
    report['status'] = 'OK'
    (SRC / 'import-report.json').write_text(json.dumps(report, indent=2) + '\n')
    unreal.log_warning('S47MAILJEEP OK: %d meshes in %s' % (len(report['meshes']), DEST))


try:
    main()
except Exception as e:  # noqa: BLE001  (commandlet: logg tydelig, rapporten viser hvilken kontroll som feilet)
    unreal.log_error('S47MAILJEEP FAILED: %s' % e)
    raise
