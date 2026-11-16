"""Delete named Niagara systems under /Game/Signal47/FX, in a run of their own, so the import scripts can rebuild them.

  S47_FX_DELETE=NS_S47_Strike,NS_S47_Rift bash Tools/fx/import.sh delete_fx.py

Deleting and remaking a system in one editor run crashed the editor (5 and 16 November), so the import scripts never
delete: they keep a system that exists. This script only deletes, and only NS_S47_* systems named in S47_FX_DELETE.
Materials are never deleted (the systems that are kept reference them). A name that does not exist is reported, not an error.
"""
import json
import os
import traceback
from pathlib import Path

import unreal

E = unreal.EditorAssetLibrary
FOLDER = '/Game/Signal47/FX'
REPORT = Path(os.environ.get('S47_FX_REPORT', '/tmp/s47-fx-delete.json'))
report = {'engine': unreal.SystemLibrary.get_engine_version(), 'checks': [], 'steps': [], 'deleted': [], 'missing': []}


def save():
    REPORT.write_text(json.dumps(report, indent=1, default=str) + '\n')


def check(name, condition, detail=None):
    report['checks'].append({'name': name, 'pass': bool(condition), 'detail': detail})
    save()
    if not condition:
        raise AssertionError((name, detail))


def main():
    names = [n.strip() for n in os.environ.get('S47_FX_DELETE', '').split(',') if n.strip()]
    check('S47_FX_DELETE names at least one system', names, names)
    for name in names:
        check(name + ' is an NS_S47_ system name', name.startswith('NS_S47_') and '/' not in name and '.' not in name, name)
    for name in names:
        path = FOLDER + '/' + name
        if not E.does_asset_exist(path):
            report['missing'].append(name)
            unreal.log('S47 FX: %s does not exist; nothing to delete' % name)
            continue
        check(path + ' is a Niagara system', isinstance(unreal.load_asset(path), unreal.NiagaraSystem), path)
        check(path + ' deleted', E.delete_asset(path), path)
        check(path + ' gone', not E.does_asset_exist(path), path)
        report['deleted'].append(name)
        unreal.log('S47 FX: deleted %s; run its import script in a new run to rebuild it' % name)
    report['status'] = 'PASS'
    save()


try:
    main()
except Exception:
    report['status'] = 'FAIL'
    report['error'] = traceback.format_exc()
    save()
    unreal.log_error('S47 FX delete FAIL: ' + report['error'])
    raise
