#!/usr/bin/env python3
"""MODEL-LIFT-20261207: the Night Shift's stock marks against the new gondola and cooler facing grids. Reads only; changes nothing.

  python3 compare_marks.py          today's marks (the switch at 0, or before the import) against the models
  python3 compare_marks.py --after  the marks as S47CalicheLift::FitGondolaCap / FitCooler move them while the lift shows

The marks are S47MidnightStation.cpp's (StockDisplay, SectionMarks, FacingSpots, with each facing's section from
FS47MidnightShelves::Facings in S47MidnightRetail.cpp: facings 0-2 snacks, 3-7 motor, 8 cooler, 9-11 travel; the blue holder at
Base+(.123, -.056) 1.3 x W x 6.8 cm, the paper at +.130, the tag at +.133, Base = Aim - .065 up). They are copied here by hand; if
the C++ changes, change them here. The fit copies the C++ rules in S47CalicheLift.cpp. The grids are Config/Props/caliche_lift/
gondola.json (runs.<R>.decks, facing_grid, stock_display) and cooler_wall.json (placement, shelves, doors, facing_grid).
Prints every disagreement over 5 mm.
"""
import json
import math
import sys
from pathlib import Path

CFG = Path(__file__).resolve().parents[3] / 'Config/Props/caliche_lift'
TOL = .005
HOLDER = .0065  # half the holder's 1.3 cm depth
# section: (name, aim x, aim z, model); section 0 is the grocery stock display (StockDisplay); the travel rack is not modelled
SECTIONS = {1: ('SectionSnacks', 7977.62, 2070.85, 'gondola'), 2: ('SectionMotor', 7977.62, 2068.75, 'gondola'),
            3: ('SectionCooler', 7973.90, 2069.70, 'cooler'), 4: ('SectionTravel', 7977.60, 2066.52, None)}
# FacingSpots (up = deck + .065, across) with each facing's section (FS47MidnightShelves::Facings)
FACINGS = [(1, .825, 0.), (1, .505, 0.), (1, .185, 0.),
           (2, .185, 0.), (2, .825, -.21), (2, .825, .21), (2, .505, -.21), (2, .505, .21),
           (3, 1.05, 0.),
           (4, 1.30, 0.), (4, 1.05, 0.), (4, .80, 0.)]
STOCK_DISPLAY = [.76, .44, .12]  # ShelfCola, ShelfCrackers, ShelfBatteries on gondola C's east cap, aim 7977.62, 2072.95


def east_decks(g, z):
    """The decks facing the aisle (+x) whose facings run along +z over z (the east cap under the mark)."""
    for key in sorted(g['runs']):
        decks = [d for d in g['runs'][key]['decks'] if d['out'][0] > .99 and d['along'][2] > .99
                 and d['first_facing_front_left_three_world'][2] <= z <= d['first_facing_front_left_three_world'][2] + d['facing_width'] * d['facings']]
        if decks:
            return decks
    return []


def strip_out(g, deck):
    if deck['kind'] != 'base':
        return g['facing_grid']['price_strip']['in_front_of_facing_line_shelf']
    sd = g['stock_display']
    base = next(d for d in g['runs'][sd['run']]['decks'] if d['id'] == sd['decks'][0])
    return sd['cap_base_front_x_town'] - base['first_facing_front_left_town'][0]


def fit_gondola(g, aim_z, across, old, half):
    decks = east_decks(g, aim_z)
    best = min(decks, key=lambda d: abs(d['height_over_floor'] - old), default=None)
    if best is None or abs(best['height_over_floor'] - old) >= .15:
        return None
    first = best['first_facing_front_left_three_world']
    w, n = best['facing_width'], best['facings']
    z = aim_z + across
    if across != 0:
        z = first[2] + w * (min(max(round((z - first[2]) / w - .5), 0), n - 1) + .5)
    if 2 * half <= w * n:
        z = min(max(z, first[2] + half), first[2] + w * n - half)
    return dict(deck=best['id'], up=best['height_over_floor'], across=z - aim_z, front=first[0], first_z=first[2], width=w,
                holder=first[0] + strip_out(g, best) + HOLDER)


def fit_cooler(c, aim_z, across, old):
    at = c['placement']['three_world_m']
    levels = c['shelves']['levels_above_floor_m']
    lv = min(range(len(levels)), key=lambda i: abs(levels[i] - old))
    if abs(levels[lv] - old) >= .2:
        return None
    # the case's yaw -90: mesh cm (X, Y) -> three (x + Y/100, z - X/100), as ReadPlaces composes the doors and shelves
    shelves = [(at[2] - s['at_mesh_cm'][0] / 100, s) for s in c['shelves']['instances'] if s['level'] == lv]
    sz, shelf = min(shelves, key=lambda t: (abs(t[0] - (aim_z + across)), t[0]))
    y_front = c['facing_grid']['first_slot_shelf_local_m'][1] - c['facing_grid']['facing_depth'] / 2
    return dict(deck=f'door {shelf["door"]} shelf {lv}', up=levels[lv], across=sz - aim_z, front=at[0] + shelf['at_mesh_cm'][1] / 100 - y_front,
                holder=at[0] + shelf['at_mesh_cm'][1] / 100 + c['shelves']['size_m']['depth'] / 2 + HOLDER, shelf_z=sz,
                half_shelf=c['shelves']['size_m']['width'] / 2)


def handle_clash(c, z, width, rail_y0, deck_h, rail_back):
    door_front = c['doors']['instances'][0]['hinge_town_m'][0] + 8000 - .007
    handles = [(d['hinge_town_m'][2] + abs(c['doors']['handle']['local_m'][0]), d['door']) for d in c['doors']['instances']]
    hz, hd = min(handles, key=lambda h: abs(h[0] - z))
    hy0 = c['doors']['handle']['local_m'][2] - c['doors']['handle']['length_m'] / 2
    hy1 = hy0 + c['doors']['handle']['length_m']
    outside = rail_back > door_front - c['doors']['blade_m']['thickness']
    return outside and abs(hz - z) < width / 2 and hy0 <= deck_h + .012 and rail_y0 <= hy1, door_front, hd, hz


def main(after):
    g = json.loads((CFG / 'gondola.json').read_text())
    c = json.loads((CFG / 'cooler_wall.json').read_text())
    out, bad, modelled = [], 0, 0
    marks = [(f'row {r}    ', 0, 7977.62, 2072.95, h, 0., .14) for r, h in enumerate(STOCK_DISPLAY)]
    marks += [(f'facing {f:2d}', sec, SECTIONS[sec][1], SECTIONS[sec][2], up - .065, across, .09 if across else .14)
              for f, (sec, up, across) in enumerate(FACINGS)]
    for label, sec, ax, az, deck_h, across, half in marks:
        name = 'StockDisplay' if sec == 0 else SECTIONS[sec][0]
        model = 'gondola' if sec == 0 else SECTIONS[sec][3]
        if model is None:
            out.append(f'{label} {name:14s} deck {deck_h:.3f}: the travel rack is not modelled; unchanged')
            continue
        modelled += 1
        fit = fit_gondola(g, az, across, deck_h, half) if model == 'gondola' else fit_cooler(c, az, across, deck_h)
        if fit is None:
            out.append(f'{label} {name:14s} deck {deck_h:.3f}: NO FIT on the model  DISAGREES')
            bad += 1
            continue
        # today's deck, tag centre, holder centre and goods' centre; or where the fit puts them
        up, z, hold, goods = deck_h, az + across, ax + .123, ax
        if after:
            up, z, hold, goods = fit['up'], az + fit['across'], fit['holder'], fit['front'] - .033  # (a 6.6 cm can's centre)
        issues = []
        if abs(up - fit['up']) > TOL:
            issues.append(f'deck {up:.3f} vs model {fit["up"]:.3f} ({(up - fit["up"]) * 100:+.1f} cm)')
        back = hold - HOLDER
        if model == 'gondola':
            strip = fit['holder'] - HOLDER
            if abs(back - strip) > .001:
                issues.append(f'holder back x {back:.4f} vs the strip front {strip:.4f} ({(back - strip) * 100:+.2f} cm: '
                              + ('floats in front of the strip' if back > strip else 'inside the strip') + ')')
            k = (z - fit['first_z']) / fit['width']
            if across != 0 and abs(k - math.floor(k) - .5) > .05:
                issues.append(f'half tag at {k:.2f} facings (on an edge, not a facing centre)')
        else:
            clash, door_front, hd, hz = handle_clash(c, z, 2 * half, up - .056, up, back)
            if clash:
                issues.append(f'holder back x {back:.4f} in front of the glass ({door_front:.3f}) across door {hd}\'s handle at z {hz:.3f}')
            if abs(z - fit['shelf_z']) > fit['half_shelf'] - half + .001:
                issues.append(f'tag at z {z:.3f} off the door shelf at z {fit["shelf_z"]:.4f} (on the post between two doors)')
        if goods > fit['front'] - .02 + 1e-9 or goods < fit['front'] - .05:  # (goods' fronts on the line: a centre 2 to 5 cm behind it)
            issues.append(f'goods centred at x {goods:.3f}, {(fit["front"] - goods) * 100:.1f} cm behind the facing line x {fit["front"]:.3f}')
        bad += bool(issues)
        out.append(f'{label} {name:14s} deck {up:.3f} z {z:.3f} on {fit["deck"]}: ' + ('; '.join(issues) + '  DISAGREES' if issues else 'agrees'))
    print('\n'.join(out))
    when = 'after: the marks while the lift shows' if after else 'before: the marks as d312 (the switch at 0)'
    print(f'SUMMARY ({when}): {bad} of {modelled} marks on modelled shelves disagree')


if __name__ == '__main__':
    main('--after' in sys.argv)
