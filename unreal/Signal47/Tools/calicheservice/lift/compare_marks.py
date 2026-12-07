#!/usr/bin/env python3
"""MODEL-LIFT-20261207: the Night Shift's stock marks against the new gondola and cooler facing grids. Reads only; changes nothing.

  python3 compare_marks.py

The marks are S47MidnightStation.cpp's (S47MidnightYard: StockDisplay, SectionMarks, FacingSpots; the blue rail at Base+(.123, -.056)
1.3 x W x 6.8 cm, the paper at +.130, the tag at +.133, Base = Aim - .065 up). They are copied here by hand with their line's
numbers; if the C++ changes, change them here. The grids are Config/Props/caliche_lift/gondola.json (runs.<R>.decks) and
cooler_wall.json (shelves, doors, facing_grid). Prints every disagreement over 5 mm with its numbers.
"""
import json
from pathlib import Path

CFG = Path(__file__).resolve().parents[3] / 'Config/Props/caliche_lift'
FLOOR = 5.446  # S47MidnightYard::ShopFloor
TOL = .005
# section: (name, aim x, aim z, run, cap side) and FacingSpots (up = deck + .065, across)
SECTIONS = {0: ('SectionGrocery', 7977.62, 2072.95, 'C', 'E'), 1: ('SectionSnacks', 7977.62, 2070.85, 'B', 'E'),
            2: ('SectionMotor', 7977.62, 2068.75, 'A', 'E'), 3: ('SectionCooler', 7973.90, 2069.70, None, None)}
FACINGS = [(0, .825, 0.), (0, .505, 0.), (0, .185, 0.),
           (1, .185, 0.), (1, .825, -.21), (1, .825, .21), (1, .505, -.21), (1, .505, .21),
           (2, 1.05, 0.),
           (3, 1.30, 0.), (3, 1.05, 0.), (3, .80, 0.)]
STOCK_DISPLAY = [.76, .44, .12]  # ShelfCola, ShelfCrackers, ShelfBatteries on gondola C's east cap


def main():
    g = json.loads((CFG / 'gondola.json').read_text())
    c = json.loads((CFG / 'cooler_wall.json').read_text())
    out = []
    say = out.append
    for f, (sec, up, across) in enumerate(FACINGS):
        name, ax, az, run, side = SECTIONS[sec]
        deck_h = up - .065
        z = az + across
        rail_x0, rail_x1 = ax + .123 - .0065, ax + .123 + .0065
        rail_y0 = deck_h - .056
        if run:
            caps = [d for d in g['runs'][run]['decks'] if d['id'].startswith(f'{run}-{side}-')]
            best = min(caps, key=lambda d: abs(d['height_over_floor'] - deck_h))
            dh = deck_h - best['height_over_floor']
            front = best['first_facing_front_left_three_world'][0]
            first_z = best['first_facing_front_left_three_world'][2]
            k = (z - first_z) / best['facing_width']
            strip_front = front + g['facing_grid']['price_strip']['in_front_of_facing_line_shelf'] if best['kind'] == 'shelf' else None
            line = (f'facing {f:2d} {name:15s} deck {deck_h:.3f} at z {z:.3f}: nearest {best["id"]} at {best["height_over_floor"]:.3f} '
                    f'(off {dh*100:+.1f} cm); along the deck {k:.2f} facings from its left edge (a whole number is a facing edge, x.5 a centre); '
                    f'rail x {rail_x0:.4f}-{rail_x1:.4f} vs deck front {front:.3f}')
            if strip_front is not None:
                line += f', new price strip front about {strip_front:.4f} ({(rail_x0-strip_front)*100:+.1f} cm to the rail)'
            if best['kind'] == 'base':
                nose = g['stock_display']['cap_base_front_x_town'] + 8000 if run == 'C' else front + .015
                line += f', base nose x {nose:.3f} ({(rail_x0-nose)*100:+.2f} cm: negative is inside the nose)'
            line += '  DISAGREES' if abs(dh) > TOL else ''
            say(line)
        else:
            levels = c['shelves']['levels_above_floor_m']
            best = min(levels, key=lambda h: abs(h - deck_h))
            door_front = c['doors']['instances'][0]['hinge_town_m'][0] + 8000 - .007
            handles = [(d['hinge_town_m'][2] + abs(c['doors']['handle']['local_m'][0]), d['door']) for d in c['doors']['instances']]
            hz, hd = min(handles, key=lambda h: abs(h[0] - z))
            hy0 = c['doors']['handle']['local_m'][2] - c['doors']['handle']['length_m'] / 2
            hy1 = hy0 + c['doors']['handle']['length_m']
            width = .28 if across == 0 else .18
            clash = abs(hz - z) < width / 2 and hy0 <= deck_h + .012 and rail_y0 <= hy1
            say(f'facing {f:2d} {name:15s} tag at {deck_h:.3f} (rail {rail_y0:.3f} to {rail_y0+.068:.3f}) z {z-width/2:.3f}-{z+width/2:.3f}: '
                f'nearest wire shelf {best:.2f} (off {(deck_h-best)*100:+.1f} cm); door plane x {door_front:.3f}, rail x {rail_x0:.4f}-{rail_x1:.4f} '
                f'({(rail_x0-door_front)*100:+.2f} cm in front of the glass); door {hd} handle at z {hz:.3f}, {hy0:.2f}-{hy1:.2f} m up, '
                f'{c["placement"]["note"].split("Håndtakene stikker ")[1].split(" foran")[0] if "Håndtakene stikker " in c["placement"]["note"] else "?"} out'
                + ('  CLASH with the handle' if clash else ''))
    caps = [d for d in g['runs']['C']['decks'] if d['id'].startswith('C-E-')]
    for h in STOCK_DISPLAY:
        best = min(caps, key=lambda d: abs(d['height_over_floor'] - h))
        dh = h - best['height_over_floor']
        say(f'stock display deck {h:.2f}: {best["id"]} at {best["height_over_floor"]:.3f}, front x {best["first_facing_front_left_three_world"][0]:.3f} '
            f'(aim 7977.62 is {(best["first_facing_front_left_three_world"][0]-7977.62)*100:.1f} cm behind it)' + ('  DISAGREES' if abs(dh) > TOL else ''))
    print('\n'.join(out))


if __name__ == '__main__':
    main()
