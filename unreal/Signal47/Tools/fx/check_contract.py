#!/usr/bin/env python3
"""NIAGARA-PASS-20261116: the C++ side and the import scripts name the same User parameters. No engine needed.

  python3 unreal/Signal47/Tools/fx/check_contract.py

Reads S47FxPass::Users (Source/Signal47/Private/S47FxPass.cpp) and the *_USERS lists of import_storm.py, import_glow.py and
import_ground.py (by parsing, not importing: they need the editor), and checks:
  * every system has the same names in the same order on both sides;
  * every TEXT("User.X") S47FxPass.cpp writes is a parameter of some pass system;
  * the default types the scripts give match the kind S47FxPass writes (int, float, vec3, color).
"""
import ast
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
CPP = HERE.parent.parent / 'Source/Signal47/Private/S47FxPass.cpp'
HDR = HERE.parent.parent / 'Source/Signal47/Public/S47FxPass.h'
SCRIPTS = {'import_storm.py': {'STRIKE_USERS': 'NS_S47_Strike', 'RAIN_USERS': 'NS_S47_Rain'},
           'import_glow.py': {'GLOW_USERS': 'NS_S47_Glow', 'BEAM_USERS': 'NS_S47_BeamDust', 'RIFT_USERS': 'NS_S47_Rift'},
           'import_ground.py': {'DEVIL_USERS': 'NS_S47_DustDevil', 'SMOKE_USERS': 'NS_S47_Smoke'},
           'import_invasion.py': {'COSMIC_USERS': 'NS_S47_Cosmic', 'UFO_USERS': 'NS_S47_Ufo'}}
KIND = {'F': 'float', 'I': 'int', 'V3': 'vec3', 'Col': 'color'}


def script_users():
    out = {}
    for name, lists in SCRIPTS.items():
        tree = ast.parse((HERE / name).read_text())
        for node in tree.body:
            if isinstance(node, ast.Assign) and isinstance(node.targets[0], ast.Name) and node.targets[0].id in lists:
                out[lists[node.targets[0].id]] = [(e.elts[0].value, e.elts[1].value) for e in node.value.elts]
    return out


def cpp_users():
    src = CPP.read_text()
    hdr = HDR.read_text()
    consts = dict(re.findall(r'inline constexpr const TCHAR\* (\w+) = TEXT\("/Game/Signal47/FX/(NS_S47_\w+)\.', hdr))
    table = {}
    for const, names in re.findall(r'\{ (\w+), \{ ((?:TEXT\("\w+"\)(?:, )?)+) \} \}', src):
        table[consts[const]] = re.findall(r'TEXT\("(\w+)"\)', names)
    written = re.findall(r'\b(F|I|V3|Col)\(TEXT\("User\.(\w+)"\)', src)
    return table, written


def main():
    fails = []
    py = script_users()
    cpp, written = cpp_users()
    for system in sorted(set(py) | set(cpp)):
        a = [n for n, _ in py.get(system, [])]
        b = cpp.get(system, [])
        if a != b:
            fails.append('%s: scripts %s, C++ %s' % (system, a, b))
        else:
            print('ok %s: %s' % (system, ', '.join(a)))
    kinds = {}
    for users in py.values():
        for n, k in users:
            kinds.setdefault(n, set()).add(k)
    for fn, name in written:
        if name not in kinds:
            fails.append('C++ writes User.%s, which no pass system has' % name)
        elif KIND[fn] not in kinds[name]:
            fails.append('C++ writes User.%s as %s; the scripts make it %s' % (name, KIND[fn], sorted(kinds[name])))
    print('%d writes checked' % len(written))
    for f in fails:
        print('FAIL', f)
    print('PASS' if not fails else 'FAIL')
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
