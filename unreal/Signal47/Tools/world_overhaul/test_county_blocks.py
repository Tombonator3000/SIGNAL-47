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


def clear_curve(control, box, limit, depth):
    """Bisect a Bezier hull near obstructions. No gaps between samples."""
    if separation(box, [(min(row), max(row)) for row in control]) > limit:
        return True
    if not depth:
        return False
    left, right = [], []
    for a, b, c, d in control:
        mid = (a+3*b+3*c+d)/8
        left.append((a, (a+b)/2, (a+2*b+c)/4, mid))
        right.append((mid, (b+2*c+d)/4, (c+d)/2, d))
    return clear_curve(left, box, limit, depth-1) and clear_curve(right, box, limit, depth-1)


class Walk:
    def path(self, origin, points, *, lift=0, floor=None):
        # Sweep an 80 cm wide, 2 m high box continuously along each axis-aligned leg.
        feet = self.origin[2]+blocks.FLOOR+lift if floor is None else floor
        for a, b in zip(points, points[1:]):
            self.assertTrue(a[0] == b[0] or a[1] == b[1])
            swept = [(o+min(i,j)-.4, o+max(i,j)+.4) for o, i, j in zip(origin, a, b)]
            for p in self.parts:
                xy = bounds(p)
                lo, hi = xy[2]
                if lo < feet+2 and hi > feet+.001:
                    self.assertGreater(separation(xy, swept), 0, (a, b, p.key))


class Site(Walk):

    def test_gravel_clearance(self):
        x, y, z = self.origin
        routes, spurs = COUNTY/'routes.json', COUNTY/'Rural/spurs.json'
        if not (routes.is_file() and spurs.is_file()):
            self.skipTest('Local County01 routes.json and Rural/spurs.json required for surveyed road clearance')
        self.assertEqual([x, y], json.loads(routes.read_bytes())['sites'][self.site])
        nodes = json.loads(spurs.read_bytes())[self.site]
        self.assertLess(math.dist(nodes[-1][0], (x, y, z)), .01)
        # Apron bands extend 1.05 m beyond samples on a 19.5 m radius.
        for p in self.parts:
            if not p.key.startswith('Lane.'):
                self.assertGreater(separation(bounds(p), [(x,x), (y,y)]), 19.5+1.05+2)
        for i, ((a, _, leave), (b, arrive, _)) in enumerate(zip(nodes, nodes[1:])):
            # First 18 m flare from 5.8 to 9.8 m wide. Reserve both initial segments.
            width = 9.8 if i < 2 else 5.8
            control = [(a[j], a[j]+leave[j]/3, b[j]-arrive[j]/3, b[j]) for j in (0, 1)]
            hull = [(min(row), max(row)) for row in control]
            for p in self.parts:
                if p.key == 'Tower.Tank':
                    self.assertGreaterEqual(bounds(p)[2][0]-z, 14)
                    continue
                margin = .25 if p.key in ('Tower.Base', 'Lane.West') or p.key.startswith('Tower.Leg') else 2
                limit = width/2+.42+margin
                if separation(bounds(p), hull) <= limit:
                    self.assertTrue(clear_curve(control, bounds(p), limit, 6), p.key)

class Ranch(Site, unittest.TestCase):
    site = 'ranch'
    origin = blocks.RANCH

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


class TrailerPark(Site, unittest.TestCase):
    site = 'trailerPark'
    origin = blocks.TRAILER_PARK

    def setUp(self):
        self.parts = list(blocks.trailer_park_parts())
        self.homes = [p for p in self.parts if p.key.endswith('.Floor')]

    def test_court(self):
        self.assertEqual(len({p.key.casefold() for p in self.parts}), len(self.parts))
        self.assertEqual(len(self.homes), 8)
        self.assertEqual(self.origin, (940, 1730, 8.85))
        parts = {p.key:p for p in self.parts}
        self.assertEqual(parts['Tower.Tank'].center[:2], (899, 1727))
        self.assertEqual(parts['Tower.Tank'].size, (6.4, 6.4, 5.))
        for car in ('Sedan', 'Pickup'):
            self.assertEqual(parts[car+'.Body'].size[:2], (1.8, 4.6))
        west, east = bounds(parts['Lane.West']), bounds(parts['Lane.East'])
        self.assertEqual(west[1], east[1])
        self.assertEqual(west[1][1]-west[1][0], 7)
        street = [(west[0][0], east[0][1]), west[1]]
        for p in self.parts:
            if not p.key.startswith('Lane.'):
                self.assertGreater(separation(bounds(p), street), 0, p.key)
        for row in (self.homes[:4], self.homes[4:]):
            self.assertEqual(sorted(p.size[1] for p in row), [16.5, 18.3, 19.2, 20.1])
            for a, b in zip(row, row[1:]):
                gap = bounds(b)[0][0]-bounds(a)[0][1]
                self.assertTrue(12 <= gap <= 15)
            for floor in row:
                self.assertEqual(floor.size[0], 4.3)
                roof = parts[floor.key.replace('Floor', 'Roof')]
                self.assertAlmostEqual(bounds(roof)[2][1]-bounds(floor)[2][0], 3.3)

    def test_doors_and_return(self):
        for floor in self.homes:
            with self.subTest(home=floor.key):
                cx, cy, _ = floor.center
                half = floor.size[1]/2
                lift = bounds(floor)[2][0]-self.origin[2]
                north, south = -half-2, half+2
                for aisle in (-1.2, 1.2):
                    self.path((cx,cy), [(-1.1,north), (-1.1,-2), (aisle,-2),
                                         (aisle,2), (1.1,2), (1.1,south)], lift=lift)
                self.path((cx,cy), [(-1.1,north), (4,north), (4,south), (1.1,south)], lift=lift)
                front = -1.1 if cy > self.origin[1] else 1.1
                self.path((cx,cy), [(front, north if front < 0 else south),
                                    (front, self.origin[1]+2-cy)], lift=lift)


class Fields(Walk, unittest.TestCase):
    def test_anchors_and_access(self):
        expected = {'mine': (-1560, -1030), 'loneTrailer': (1670, -835),
                    'oldPump': (-1350, 1440), 'testSite': (1680, 1450)}
        self.assertEqual({k: v[:2] for k, v in blocks.FIELD_SITES.items()}, expected)
        for site, (x, y, z) in blocks.FIELD_SITES.items():
            with self.subTest(site=site):
                parts = list(blocks.field_parts(site))
                self.assertEqual(len(parts), len({p.key.casefold() for p in parts}))
                for p in parts:
                    self.assertTrue(all(math.isfinite(v) for v in (*p.center, *p.size, p.pitch, p.roll)))
                    self.assertGreater(min(p.size), 0)
                track, = [p for p in parts if p.shape == 'Plane']
                self.assertEqual(track.center[1], y)
                self.assertEqual(track.size[1], 5)
                a = math.radians(track.pitch)
                self.assertLess(abs(math.tan(a)), .14)
                dx = track.size[0]*math.cos(a)/2
                self.assertGreaterEqual(2*dx, 20-1e-6)
                left, right = track.center[0]-dx, track.center[0]+dx
                join = x-26 if site == 'testSite' else x
                self.assertAlmostEqual(min(abs(left-join), abs(right-join)), 0)
                if site != 'testSite':
                    self.assertAlmostEqual(track.center[2]+(x-track.center[0])*math.tan(a), z+.045)
                for p in parts:
                    if not p.key.startswith('Access.'):
                        self.assertGreater(separation(bounds(p), [(left,right), (y-2.5,y+2.5)]), 0, p.key)

    def test_mine(self):
        x, y, _ = blocks.FIELD_SITES['mine']
        self.parts = [p for p in blocks.field_parts('mine') if p.shape != 'Plane']
        portal = [bounds(p) for p in self.parts if p.key.startswith('Adit.') and p.key != 'Adit.Sill']
        for axis, extent in enumerate((1, 2.5, 2.5)):
            self.assertAlmostEqual(max(b[axis][1] for b in portal)-min(b[axis][0] for b in portal), extent)
        self.assertEqual(sum(p.key.endswith('.Spoil') for p in self.parts), 2)
        self.path((x,y), [(0,0), (-8,0)], floor=117.84)
        for side in (-1, 1):
            # Both sides of the timber frame and full loops around each pile.
            self.path((x,y), [(0,0), (0,side*2.6), (-8,side*2.6), (-8,0)], floor=117.1)
            self.path((x,y), [(0,0), (5,0), (5,side*12), (-8,side*12), (-8,0)], floor=117.1)

    def test_rooms(self):
        for site, rooms in [('loneTrailer', ['Trailer','Shed']), ('oldPump', ['Shed']), ('testSite', ['Control'])]:
            self.parts = [p for p in blocks.field_parts(site) if not p.key.startswith('Access.')]
            by_key = {p.key:p for p in self.parts}
            if site == 'oldPump':
                self.assertEqual(by_key['Tank.Body'].size, (7., 7., 2.6))
                self.assertEqual(by_key['Tank.Body'].shape, 'Cylinder')
                self.assertIn('Trough.Basin', by_key)
                self.assertIn('Windmill.Wheel', by_key)
            if site == 'loneTrailer':
                self.assertIn('Wreck.Hull', by_key)
            for name in rooms:
                with self.subTest(site=site, room=name):
                    slab = by_key[name+'.Floor']
                    x, y, _ = slab.center
                    level = bounds(slab)[2][1]
                    door = -1.1 if site == 'oldPump' else 1.1
                    span = slab.size[1]/2
                    # Each aisle reaches both exterior thresholds. The outer path
                    # connects them again without passing through the structure.
                    north = -span-1
                    south = span+(1 if name == 'Control' else 2)
                    for aisle in (-1.1, 1.1):
                        self.path((x,y), [(door,north), (door,-1.6), (aisle,-1.6),
                                          (aisle,1.6), (door,1.6), (door,south)], floor=level)
                    outside = slab.size[0]/2+1
                    self.path((x,y), [(door,north), (outside,north),
                                      (outside,south), (door,south)], floor=level)

    def test_compound(self):
        x, y, _ = blocks.FIELD_SITES['testSite']
        parts = {p.key:p for p in blocks.field_parts('testSite')}
        pad = parts['Pad.Slab']
        self.assertEqual(pad.size[:2], (20,20))
        deck = bounds(pad)[2][1]
        for side, sign in [('West', -1), ('East', 1)]:
            ramp = parts['Access.'+side]
            self.assertEqual(ramp.size[1], 5)
            pitch = math.radians(ramp.pitch)
            self.assertLess(abs(math.tan(pitch)), .11)
            length, _, depth = ramp.size
            edge = ramp.center[0] - (sign*length*math.cos(pitch)+depth*math.sin(pitch))/2
            top = ramp.center[2] + (depth*math.cos(pitch)-sign*length*math.sin(pitch))/2
            self.assertAlmostEqual(edge, x+sign*10)
            self.assertAlmostEqual(top, deck)
        self.parts = [p for p in parts.values() if not p.key.startswith('Access.')]
        for offset in (-2, 0, 2):
            self.path((x,y), [(-15,offset), (15,offset)], floor=deck)
        self.path((x,y), [(1.1,0), (1.1,9), (-5,9), (-5,0)], floor=deck+blocks.FLOOR)


if __name__ == '__main__':
    unittest.main()
