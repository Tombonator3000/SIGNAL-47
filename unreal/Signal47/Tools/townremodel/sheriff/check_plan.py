"""Lensmannskontoret: kontrollerer planen og den eksporterte modellen mot spesifikasjonen. Ren Python.

python3 check_plan.py
1) plan.rules(): rom, dører, møbler, ruter med sperret E1 og hver innerdør, bredder 0,90/1,40/2,00.
2) measure.json (stråler mot eksportert FBX, skrevet av build.py): fotavtrykk, høyder, romflater, fri døråpning, vinduer.
3) manifest.json: trekantbudsjett, navn, materialplasser, UV1, UCX, LOD-er, nullflater; teksturfilene finnes i utmappa.
4) check_contract.py (kjøretidens regler) på sheriff.contract.json.
"""
import json
import subprocess
import sys
from pathlib import Path

import plan as P
import materials as MT

HERE = Path(__file__).resolve().parent
ASSETS = Path.home() / 'Assets/townremodel-20261118/sheriff'
TOL = .006
BUDGET = {'shell': 16000, 'structure': 10000, 'interior': 14000, 'fixtures': 14000, 'glass': 200, 'door': 1500, 'ground': 1300}      # dørbladene i E1 og skiltet bærer bokstaver
TOTAL = 400000      # Nanite-budsjettet (NANITE.md); delbudsjettene over er fortsatt rundens egne
ok_n, bad = 0, []


def ok(cond, text):
    global ok_n
    if cond:
        ok_n += 1
    else:
        bad.append('FEIL ' + text)


def near(a, b, tol=TOL):
    return abs(a - b) <= tol


lines, rb = P.rules()
ok_n += len(lines)
bad += rb
m = json.loads((HERE / 'measure.json').read_text())
ok(near(m['west'], P.X0) and near(m['east'], P.X1) and near(m['south'], P.Y0) and near(m['north'], P.Y1),
   f'fotavtrykk målt {m["east"] - m["west"]:.3f} x {m["north"] - m["south"]:.3f} (16 x 16), B x {m["west"]:.3f}..{m["east"]:.3f}, y {m["south"]:.3f}..{m["north"]:.3f}')
ok(near(m['parapet'], P.PARAPET), f'parapet målt {m["parapet"]:.3f} (4,00)')
ok(near(m['roof_underside'], P.CEIL), f'underside tak målt {m["roof_underside"]:.3f} (3,20)')
ok(near(m['roof_top'], P.ROOF_TOP), f'overside tak målt {m["roof_top"]:.3f} ({P.ROOF_TOP})')
ok(m['skirt_bottom'] <= -2.0 + TOL, f'grunnmursskjørt ned til {m["skirt_bottom"]:.2f} (-2,0)')
for room, v in m['rooms'].items():
    r = P.room_inner(room)
    ok(all(near(a, b) for a, b in zip(v[:4], r)), f'{room}: målt {[round(x, 3) for x in v[:4]]}, plan {[round(x, 3) for x in r]}')
    ok(near(v[4], 0.0) and v[5] >= P.HUNG - .008, f'{room}: gulv {v[4]:.3f}, himling {v[5]:.3f} (0,00 / {P.HUNG})')
    if room in P.ROOMS:
        x0, x1, y0, y1 = P.ROOMS[room]
        ok(abs((v[1] - v[0]) - (x1 - x0)) <= 2 * P.OUTER + .01 and abs((v[3] - v[2]) - (y1 - y0)) <= P.OUTER + P.INNER / 2 + .01,
           f'{room}: {v[1] - v[0]:.2f} x {v[3] - v[2]:.2f} m fritt mot {x1 - x0:g} x {y1 - y0:g} på akser')
for d in P.DOORS:
    v = m['doors'][d['id']]
    ok(near(v['lo'], d['lo']) and near(v['hi'], d['hi']), f'{d["id"]}: fri åpning målt {v["lo"]:.3f} til {v["hi"]:.3f}, plan {d["lo"]:.3f} til {d["hi"]:.3f}')
    ok(v['width'] >= d['w'] - TOL, f'{d["id"]}: fri bredde {v["width"]:.3f} (krav {d["w"]:.2f})')
    ok(v['head'] >= P.DOOR_H - TOL, f'{d["id"]}: fri høyde {v["head"]:.3f} (krav 2,20)')
    ok(-TOL <= v['threshold'] <= .035, f'{d["id"]}: terskel {v["threshold"] * 1000:.0f} mm (høyst 35)')
for n, side, a, b, sill, head, room, barred, blind in P.WINDOWS:
    v = m['windows'][n]
    ok(abs(v['lo'] - a) <= .02 and abs(v['hi'] - b) <= .02 and abs(v['sill'] - sill) <= .02 and abs(v['head'] - head) <= .02,
       f'{n}: åpning målt {v["lo"]:.2f}..{v["hi"]:.2f}, {v["sill"]:.2f}..{v["head"]:.2f}; plan {a:.2f}..{b:.2f}, {sill:.2f}..{head:.2f}')
# skjulet under sambandsbordet: ingen geometri i knehullet (1,10 x 0,70 x 0,72 m), og ryggen mot veggen er tett
import rooms as R  # noqa: E402
from kit import Mesh  # noqa: E402
_f = P.FURN['report_desk']
_w, _d = _f['rect'][1] - _f['rect'][0], _f['rect'][3] - _f['rect'][2]
_a, _g = Mesh('t', 0), Mesh('tg', 0)
R.report_desk(_a, _g, _w, _d, _f['h'])
_in = [p for p in _a.v + _g.v if -.90 < p[0] < .57 and -_d / 2 - .01 < p[1] < _d / 2 - .045 and .001 < p[2] < .715]
ok(not _in, f'knehullet under rapportbordet er fritt: 1,47 m bredt, 0,72 m høyt, {_d - .045:.2f} m dypt ({len(_in)} punkter i veien)')
ok(any(t_ == 'Desk_modesty' for t_ in _a.tags), 'knehullet har rygg mot veggen (Desk_modesty)')
_c, _r = P.FURN['report_chair']['rect'], _f['rect']
ok(_c[2] - _r[3] >= .75, f'rapportstolen står {_c[2] - _r[3]:.2f} m ut fra bordet: skjulet krever ikke at noe flyttes')
# skjulet bak oppbevaringsskjermen: ingen siktlinje fra noe punkt i D4- eller D6-åpningen (kroppsbredde 0,27 m til hver side)
_s, _h = P.FURN['storage_screen']['rect'], [h for h in P.HIDES if h['id'] == 'office_behind_screen'][0]['at']


def _blocked(a, b, r):
    n = 200
    return any(r[0] <= a[0] + (b[0] - a[0]) * i / n <= r[1] and r[2] <= a[1] + (b[1] - a[1]) * i / n <= r[3] for i in range(n + 1))


for _did in ('D4', 'D6'):
    _dd = P.DOOR[_did]
    _pts = [((_dd['lo'] + (_dd['hi'] - _dd['lo']) * k / 10, _dd['at']) if _dd['along'] == 'x' else (_dd['at'], _dd['lo'] + (_dd['hi'] - _dd['lo']) * k / 10)) for k in range(11)]
    _leak = [p for p in _pts for off in ((-.27, 0), (.27, 0), (0, -.27), (0, .27), (0, 0)) if not _blocked(p, (_h[0] + off[0], _h[1] + off[1]), _s)]
    ok(not _leak, f'skjulet bak oppbevaringsskjermen ses ikke fra {_did}-åpningen ({len(_leak)} åpne siktlinjer)')
ok(P.CLOSED_ENTRY == 'E3', 'closed_entry er E3 (arkivdøra i nord)')
man = json.loads((HERE / 'manifest.json').read_text())
tot = 0
for name, p in man['parts'].items():
    ok(name.startswith('SM_TR_Sheriff_'), f'{name}: navn')
    ok(p['triangles'] <= BUDGET[p['role']], f'{name}: {p["triangles"]} trekanter (budsjett {BUDGET[p["role"]]})')
    ok(p['triangles_degenerate'] == 0, f'{name}: {p["triangles_degenerate"]} trekanter under UE-grensen')
    ok(all(s.startswith('M_TR_Sheriff_') and s[len('M_TR_Sheriff_'):] in MT.MATS for s in p['materials']), f'{name}: materialplasser {p["materials"]}')
    ok(p['uv_layers'] == ['UVMap', 'Lightmap'] and p['uv1_in_unit_square'], f'{name}: UV0 + UV1 {p["uv_layers"]}')
    _sl = [s[len('M_TR_Sheriff_'):] for s in p['materials']]
    if p.get('nanite'):
        ok(len(_sl) <= (8 if p['role'] == 'shell' else 10), f'{name}: {len(_sl)} plasser (høyst {8 if p["role"] == "shell" else 10})')
        ok(not [s for s in _sl if s in MT.GLASS or s in MT.DECALS or MT.MATS[s]['emit']], f'{name}: ingen glass-, dekal- eller lysende plass i en Nanite-del ({_sl})')
        ok(bool(p.get('vertex_colors')), f'{name}: Dirt-laget er med i FBX ({p.get("vertex_colors")})')
    if name != 'SM_TR_Sheriff_Dirt':
        ok(not [s for s in _sl if s in MT.DECALS], f'{name}: ingen dekalplass utenfor Dirt-delen')
    ok((ASSETS / p['fbx']).is_file() and all((ASSETS / l).is_file() for l in p['lods']), f'{name}: FBX-filene ligger i {ASSETS}')
    if p['role'] in ('shell', 'structure', 'interior'):
        ok(len(p['lods']) == 2 and p['lod_triangles'][0] <= p['triangles'] and p['lod_triangles'][1] < p['triangles'], f'{name}: LOD1/LOD2 {p["lod_triangles"]}')
    if name in ('SM_TR_Sheriff_Shell', 'SM_TR_Sheriff_Structure'):
        ok(p['ucx'] > 0, f'{name}: UCX {p["ucx"]}')
    if p['role'] == 'ground':
        ok(p['bounds_local_m'][0][2] <= -.149 and abs(p['bounds_local_m'][0][0] + p['bounds_local_m'][1][0]) < .7, f'{name}: pivot i foten, 15 cm fot under ({p["bounds_local_m"]})')
    if p['role'] == 'door':
        b0, b1 = p['bounds_local_m']
        ok(b0[0] <= .01 and b1[0] >= -.01 and b0[1] <= .01 and b1[1] >= -.01 and min(abs(b0[0]), abs(b1[0])) < .12 and min(abs(b0[1]), abs(b1[1])) < .12
           and 0 <= b0[2] <= .03, f'{name}: pivot i hengselaksen på gulvet {p["bounds_local_m"]}')
    tot += p['triangles']
sb = man['parts']['SM_TR_Sheriff_Shell']['bounds_local_m']
ok(sb[0][0] >= -17.4 and sb[1][0] <= 1.9 and sb[0][1] >= -9.1 and sb[1][1] <= 8.8, f'skallets grenser i B {sb}')
ok(tot <= TOTAL, f'LOD0 i alt {tot} trekanter (budsjett {TOTAL})')
roles = [p['role'] for p in man['parts'].values()]
ok(roles.count('door') == 11 and roles.count('interior') == 6 and roles.count('ground') == 2, f'11 dørblad, 6 romdeler og 2 terrengdeler ({roles.count("door")}, {roles.count("interior")}, {roles.count("ground")})')
rows = json.loads((ASSETS / 'sheriff-materials.json').read_text())
missing = [t for r in rows for t in r['textures'].values() if not (ASSETS / t).is_file()]
ok(not missing, f'teksturfilene i materialradene finnes i utmappa (mangler {missing[:4]})')
ok({r['name'] for r in rows} >= set(man['materials']), 'alle brukte materialplasser har en rad i sheriff-materials.json')
cc = Path('/home/tom/SIGNAL-47/unreal/Signal47/Tools/townremodel/check_contract.py')
if not cc.exists():
    cc = HERE.parent / 'check_contract.py'
cj = HERE / 'sheriff.contract.json'
if cj.exists():
    r = subprocess.run([sys.executable, str(cc), str(cj)], capture_output=True, text=True)
    out = r.stdout.strip().splitlines() or ['(ingen utskrift)']
    ok(r.returncode == 0, 'check_contract.py: ' + ' | '.join(out[-6:]))
    print('check_contract.py:', out[-1])
    c = json.loads(cj.read_text())
    ok([p['triangles'] for p in c['parts']] == [p['triangles'] for p in man['parts'].values()], 'kontraktens deler stemmer med manifest.json (kjør contract.py etter build.py)')
    cfg = HERE.parents[2] / 'Config/TownRemodel/sheriff.json'
    ok(cfg.exists() and cfg.read_text() == cj.read_text(), 'Config/TownRemodel/sheriff.json er lik kontrakten')
else:
    bad.append('FEIL sheriff.contract.json mangler (kjør contract.py)')
for b in bad:
    print(b)
print(f'check_plan: {ok_n} OK, {len(bad)} feil; LOD0 {tot} trekanter (LOD1 {man.get("total_triangles_lod1")}, LOD2 {man.get("total_triangles_lod2")})')
sys.exit(1 if bad else 0)
