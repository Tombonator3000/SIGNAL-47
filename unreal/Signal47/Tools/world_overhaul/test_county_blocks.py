"""CPU geometry only. Walker integration and actor persistence require the editor."""
import json
import math
from pathlib import Path
import unittest

import county_blocks as blocks

COUNTY = Path(__file__).resolve().parents[4] / 'Docs/Design/World/Caliche6B/County01'


def bounds(part):
    return [(c-s/2, c+s/2) for c, s in zip(part.center, part.size)]


def separation(a, b):
    return math.hypot(*(max(0., x-v, u-y) for (x, y), (u, v) in zip(a, b)))


class Ranch(unittest.TestCase):
    def setUp(self):
        self.parts = list(blocks.ranch_parts())

    def test_geometry(self):
        self.assertEqual(len({p.key.casefold() for p in self.parts}), len(self.parts))
        for p in self.parts:
            self.assertTrue(all(math.isfinite(v) for v in (*p.center, *p.size)))
            self.assertGreater(min(p.size), 0)
            self.assertEqual(p.shape, 'Cylinder' if p.key.startswith('Tank.') else 'Cube')
        # Foundations below the site datum do not count towards height.
        for name, size in [('House', (10, 8, 3.6)), ('Barn', (7, 11, 4.2)), ('Tank', (5, 5, 1.2))]:
            shell = [bounds(p) for p in self.parts if p.key.startswith(name+'.')
                     and not p.key.endswith('.Footing')]
            for axis, expected in enumerate(size):
                self.assertAlmostEqual(max(b[axis][1] for b in shell)-min(b[axis][0] for b in shell), expected)
            self.assertAlmostEqual(min(b[2][0] for b in shell), 26.95)
        with self.assertRaises(ValueError):
            list(blocks.shell('Bad', blocks.RANCH, (10, 8, 3.6), [(0, 2, 2), (1, 2, 2)], []))

    def test_gravel_clearance(self):
        x, y, z = blocks.RANCH
        self.assertEqual([x, y], json.loads((COUNTY/'routes.json').read_bytes())['sites']['ranch'])
        nodes = json.loads((COUNTY/'Rural/spurs.json').read_bytes())['ranch']
        self.assertLess(math.dist(nodes[-1][0], (x, y, z)), .01)
        # Apron bands extend 1.05 m beyond samples on a 19.5 m radius.
        for p in self.parts:
            self.assertGreater(separation(bounds(p), [(x,x), (y,y)]), 19.5+1.05+2)
        for (a, _, leave), (b, arrive, _) in zip(nodes, nodes[1:]):
            # The Bezier control hull contains the entire UE cubic Hermite segment.
            hull = []
            for i in (0, 1):
                controls = (a[i], a[i]+leave[i]/3, b[i]-arrive[i]/3, b[i])
                hull.append((min(controls), max(controls)))
            for p in self.parts:
                self.assertGreater(separation(bounds(p), hull), 9.8/2+.42+2)

    def path(self, origin, points):
        # Sweep an 80 cm wide, 2 m high box continuously along each axis-aligned leg.
        feet = blocks.RANCH[2]+blocks.FLOOR
        for a, b in zip(points, points[1:]):
            self.assertTrue(a[0] == b[0] or a[1] == b[1])
            swept = [(o+min(i,j)-.4, o+max(i,j)+.4) for o, i, j in zip(origin, a, b)]
            for p in self.parts:
                xy = bounds(p)
                lo, hi = xy[2]
                if lo < feet+2 and hi > feet+.001:
                    self.assertGreater(separation(xy, swept), 0, (a, b, p.key))

    def test_house_exits(self):
        # Each room reaches either exterior door independently of the other door.
        house = (-1157, 309)
        self.path(house, [(-2.5,0), (-2.5,-5.5)])
        self.path(house, [(2.5,0), (2.5,5.5)])
        for y in (-2.2, 2.2):
            self.path(house, [(-2.5,0), (-2.5,y), (2.5,y), (2.5,0)])

    def test_barn_exits(self):
        for x in (-2.2, 2.2):
            self.path((-1182, 362), [(0,-7), (0,-3), (x,-3), (x,3), (1.6,3), (1.6,7)])


if __name__ == '__main__':
    unittest.main()
