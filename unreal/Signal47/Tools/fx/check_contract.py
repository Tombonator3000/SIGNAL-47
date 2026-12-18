#!/usr/bin/env python3
"""NIAGARA-PASS-20261116: the C++ side and the import scripts name the same User parameters. No engine needed.

  python3 unreal/Signal47/Tools/fx/check_contract.py

Reads S47FxPass::Users (Source/Signal47/Private/S47FxPass.cpp) and the *_USERS lists of import_storm.py, import_glow.py and
import_ground.py (by parsing, not importing: they need the editor), and checks:
  * every system has the same names in the same order on both sides;
  * every TEXT("User.X") S47FxPass.cpp writes is a parameter of some pass system;
  * the default types the scripts give match the kind S47FxPass writes (int, float, vec3, color);
  * no Niagara import script writes HLSL the CPU Vector VM cannot compile (s47fx_lib.VM_UNSUPPORTED, e.g. smoothstep);
  * no import script deletes a system (delete_fx.py does that, in a run of its own).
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
NIAGARA_SCRIPTS = ('import_fx.py', 'arc_trajectory.py', 'import_night.py', 'import_station.py', 's47fx_lib.py', 'import_gore.py', 'import_caliche_fx.py', *SCRIPTS)
# S2 GORE (round 3): its owner is S47MidnightGore.cpp, not S47FxPass. Every User.X the C++ writes must be a parameter of the system
# whose path it loads, with the kind the script gives it.
GORE_CPP = HERE.parent.parent / 'Source/Signal47/Private/S47MidnightGore.cpp'
GORE_KIND = {'Int': 'int', 'Float': 'float', 'Vec3': 'vec3', 'Color': 'color'}


def gore_check():
    tree = ast.parse((HERE / 'import_gore.py').read_text())
    lists = {}
    for node in tree.body:
        if isinstance(node, ast.Assign) and isinstance(node.targets[0], ast.Name) and node.targets[0].id in ('BURST_USERS', 'DRIP_USERS'):
            lists[node.targets[0].id] = {e.elts[0].value: e.elts[1].value for e in node.value.elts}
    src = GORE_CPP.read_text()
    fails = []
    burst = src[src.index('void FS47MidnightGore::FireFx'):src.index('// ---------- the hooks')]
    written = dict(re.findall(r'Add\(TEXT\("User\.(\w+)"\),EK::(\w+)', burst))
    if set(written) != set(lists['BURST_USERS']):
        fails.append('NS_S47_BloodBurst: C++ writes %s, the script makes %s' % (sorted(written), sorted(lists['BURST_USERS'])))
    fails += ['NS_S47_BloodBurst User.%s: C++ %s, script %s' % (n, GORE_KIND[k], lists['BURST_USERS'].get(n))
              for n, k in written.items() if GORE_KIND[k] != lists['BURST_USERS'].get(n)]
    step = src[src.index('void FS47MidnightGore::Step'):src.index('bool FS47MidnightGore::StartMop')]
    drip = {n: {'Float': 'float', 'LinearColor': 'color'}[k] for k, n in re.findall(r'SetVariable(Float|LinearColor)\(TEXT\("User\.(\w+)"\)', step)}
    if drip != lists['DRIP_USERS']:
        fails.append('NS_S47_BloodDrip: C++ writes %s, the script makes %s' % (drip, lists['DRIP_USERS']))
    print('gore: %d burst and %d drip writes checked' % (len(written), len(drip)))
    return fails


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


def vm_lint():
    """String constants only (comments and docstrings name the functions too). Material HLSL lives elsewhere."""
    lib = ast.parse((HERE / 's47fx_lib.py').read_text())
    banned = next(ast.literal_eval(n.value) for n in lib.body
                  if isinstance(n, ast.Assign) and isinstance(n.targets[0], ast.Name) and n.targets[0].id == 'VM_UNSUPPORTED')
    fails = []
    for name in NIAGARA_SCRIPTS:
        tree = ast.parse((HERE / name).read_text())
        docs = {id(n.body[0].value) for n in ast.walk(tree) if isinstance(n, (ast.Module, ast.FunctionDef)) and n.body
                and isinstance(n.body[0], ast.Expr) and isinstance(n.body[0].value, ast.Constant)}
        for node in ast.walk(tree):
            if isinstance(node, ast.Constant) and isinstance(node.value, str) and id(node) not in docs:
                for f in banned:
                    if f in node.value and node.value != f:
                        fails.append('%s:%d uses %s, which the Vector VM cannot compile' % (name, node.lineno, f))
            if isinstance(node, ast.Attribute) and node.attr == 'delete_asset':
                fails.append('%s:%d deletes an asset; only delete_fx.py may (never delete and remake in one run)' % (name, node.lineno))
    print('vm lint: %d scripts' % len(NIAGARA_SCRIPTS))
    return fails


def main():
    fails = vm_lint()
    fails += gore_check()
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
