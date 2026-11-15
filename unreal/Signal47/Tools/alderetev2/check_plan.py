"""Kontroll av plan.py uten Blender og Unreal: mål, gulvvalg, ruter til fots og at C++-tabellen har de samme dørene.

python3 check_plan.py   (fra hvor som helst; skriver PASS/FAIL per linje, exit 1 ved feil)
Samme sjekker som S47FarmHouseV2::SelfTest, så de to kan sammenlignes.
"""
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import plan as P  # noqa: E402

CPP = HERE.parents[1] / 'Source/Signal47/Private/S47FarmHouseV2.cpp'
R = .27
bad = 0


def line(ok, what):
    global bad
    print(('PASS ' if ok else 'FAIL ') + what)
    bad += not ok


def boxes():
    out = []
    for w in P.walls():
        lo, hi = P.storey_range(w['storey'])
        out += [(b, lo, hi, w['name']) for b in P.boxes(w)]
    out += [((x0, x1, y0, y1), lo, hi, n) for n, x0, x1, y0, y1, lo, hi in P.rails()]
    return out


BOX = boxes()


def blocked(x, y, h, r=R):
    for (x0, x1, y0, y1), lo, hi, name in BOX:
        if lo <= h <= hi and x0 - r < x < x1 + r and y0 - r < y < y1 + r:
            return name
    return None


def walk(legs, h):
    for x0, y0, x1, y1 in legs:
        n = max(1, int(((x1 - x0) ** 2 + (y1 - y0) ** 2) ** .5 / .05 + .999))
        for i in range(n + 1):
            x, y = x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n
            f = P.floor_at(x, y, h)
            if f is None:
                return None, f'ingen gulv ved {x:.2f} {y:.2f}'
            if abs(f - h) > P.RISER + .01:
                return None, f'sprang {f - h:.2f} ved {x:.2f} {y:.2f}'
            h = f
            hit = blocked(x, y, h)
            if hit:
                return None, f'stoppet av {hit} ved {x:.2f} {y:.2f} h {h:.2f}'
    return h, ''


d7 = next(d for d in P.DOORS if d['name'] == 'D07')
line(P.DOOR_H >= 2.10 and d7['b'] - d7['a'] >= .9 and not blocked(11.85, 7.2, P.FLOOR2, 0) and blocked(11.85, 6.9, 0, 0) and blocked(11.85, 6.6, P.FLOOR2, 0),
     'D07: 2,10 m fri høyde, 1,10 m bred i østveggen oppe, hel vegg under den nede')
ok = abs(P.RISERS * P.RISER - P.FLOOR2) < 1e-9
for st in (P.T1, P.T2):
    x0, x1, y0, y1 = st['run']
    ok &= abs((y1 - y0) - (P.RISERS - 1) * P.TREAD) < 1e-6
    hs = [h for a, b, h in P.treads(st)]
    ok &= all(abs(b - a - P.RISER) < 1e-9 for a, b in zip([0] + hs, hs + [P.FLOOR2]))
    ok &= all(abs(P.run_h(st, (a + b) / 2) - h) < P.RISER * .6 for a, b, h in P.treads(st))
line(ok, 'T1 og T2: 16 opptrinn à 175 mm og 15 inntrinn à 280 mm til 2,80')
u, lo = P.T2['upper'], P.T2['lower']
line(u[3] - u[2] >= 1.4 and u[1] - u[0] >= 1.4 and lo[3] - lo[2] >= 1.4 - 1e-9 and P.T1['upper'][3] - P.T1['upper'][2] >= 1.4
     and P.T2['run'][1] - P.T2['run'][0] - .16 >= 1.2 and u[2] <= d7['a'] and u[3] >= d7['b'],
     'T2: nytt øvre repos 1,64 x 1,75 m foran D07, de andre reposene minst 1,40 m, løpet 1,26 m fritt')
line(P.floor_at(3, 2, P.FLOOR2) == P.FLOOR2 and P.floor_at(3, 2, 0) == 0 and P.floor_at(3, 2) == 0 and P.floor_at(20, 4, 0) is None
     and P.floor_at(12.8, 7.2, 0) == 0 and P.floor_at(12.8, 7.2, 2.7) == P.FLOOR2,
     'gulv: 2,80 over stua oppe, 0 nede; under T2-reposet bakken, på det 2,80')
h, why = walk([(14.3, 1.4, 12.84, 1.4), (12.84, 1.4, 12.84, 7.2), (12.84, 7.2, 10, 7.2), (10, 7.2, 3, 7.6), (3, 7.6, 1.06, 7.6)], 0)
h2, why2 = walk([(1.06, 7.6, 1.06, 2.0), (1.06, 2.0, 4.6, 2.4), (4.6, 2.4, 6, 2.4), (6, 2.4, 6, -1)], P.FLOOR2) if h == P.FLOOR2 else (None, why)
line(h == P.FLOOR2 and h2 == 0, 'opp T2, inn D07, ned T1 og ut D01 ' + (why2 or why))
h, why = walk([(14.3, -1, 14.3, 7.6), (14.3, 7.6, 10.8, 7.6), (10.8, 7.6, 9, 5), (9, 5, 8.97, 3.8)], 0)
line(h == 0, 'fra tunet langs østveggen, under reposet, inn D03 og gjennom D05 ' + why)
a, why = walk([(3.3, 3, 3.3, 7)], P.FLOOR2)
b, why2 = walk([(8.8, 3, 8.8, 7)], P.FLOOR2)
line(a == P.FLOOR2 and b == P.FLOOR2 and blocked(5, 5.8, P.FLOOR2) and blocked(6.1, 3, P.FLOOR2), 'soverommene oppe har hver sin dør til gangen ' + why + why2)
# Hovedtrapp og hovedinngang sperret: soverom 2 -> D07 -> T2 -> tunet uten T1 og D01.
h, why = walk([(8.8, 3, 8.8, 7.2), (8.8, 7.2, 12.84, 7.2), (12.84, 7.2, 12.84, 1.4), (12.84, 1.4, 14.3, 1.4)], P.FLOOR2)
line(h == 0, 'T1 og D01 sperret: soverom 2 til tunet over D07 og T2 ' + why)
# C++-tabellen.
src = CPP.read_text()
rows = re.findall(r'\{TEXT\("(D\d\d)"\),TEXT\("(\w+)"\),(\d),(true|false),([\d.]+),([\d.]+),([\d.]+),(true|false),(true|false)\}', src)
same = len(rows) == len(P.DOORS)
for (name, ident, storey, along, at, a, b, hinge, outer), d in zip(rows, P.DOORS):
    same &= (name, ident, int(storey), along == 'true', float(at), float(a), float(b), hinge == 'true', outer == 'true') == \
        (d['name'], d['id'], d['storey'], d['along'] == 'x', d['at'], d['a'], d['b'], d['hinge'] == 'a', d['outer'])
line(same, f'C++-tabellen i {CPP.name} har de samme {len(P.DOORS)} dørene')
sys.exit(1 if bad else 0)
