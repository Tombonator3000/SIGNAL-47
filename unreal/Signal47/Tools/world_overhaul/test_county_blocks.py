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


class CountyBuildings(Walk, unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.town = list(blocks.town_parts())
        cls.farm = list(blocks.farm_parts())
        cls.motel = list(blocks.motel_parts())

    def test_envelopes(self):
        from itertools import combinations
        for group in (self.town, self.farm, self.motel):
            boxes = {p.key:bounds(p) for p in group}
            self.assertEqual(len(group), len({k.casefold() for k in boxes}))
            for key, box in boxes.items():
                self.assertTrue(all(math.isfinite(a+b) and b>a for a,b in box), key)
            for a,b in combinations(boxes,2):
                self.assertTrue(any(min(r,t)-max(l,s) < .0001 for (l,r),(s,t)
                                    in zip(boxes[a],boxes[b])), (a,b))
        parts = {p.key:p for p in self.town+self.farm+self.motel}
        for key, w, d in [('School.Roof',28,24), ('House.Floor',12,9), ('House.Veranda',12,2),
                ('Barn.Floor',15.8,10.8), ('Wing.Gallery',2.85,49), ('Wing.Floor',6.39,49.1),
                ('Office.Floor',12.16,8.01), ('Church.Floor',14,9), ('Diner.Floor',18,10),
                ('Cinema.Floor',24,20), ('Sheriff.Floor',16,16), ('Feed.Floor',20,16),
                ('Laundry.Floor',10,14), ('Souvenir.Floor',9,12), ('Grange.Floor',28,15)]:
            self.assertAlmostEqual(parts[key].size[0], w, msg=key)
            self.assertAlmostEqual(parts[key].size[1], d, msg=key)
        self.assertAlmostEqual(parts['School.Floor'].center[2]+.125-
                               bounds(parts['School.Basement.Floor'])[2][1],3.4)
        for key, height in [('Cinema',9.65), ('Sheriff',4.), ('Wing',2.8)]:
            self.assertAlmostEqual(bounds(parts[key+'.Roof'])[2][1]-bounds(parts[key+'.Floor'])[2][1],height)

    def test_yards_and_roads(self):
        from itertools import combinations
        for group in (self.town,self.farm):
            lots = {}
            for p in group:
                lots.setdefault(p.key.split('.')[0], []).append(bounds(p))
            extents = {key:[(min(v[axis][0] for v in g), max(v[axis][1] for v in g))
                            for axis in (0,1)] for key,g in lots.items()}
            for a,b in combinations(extents,2):
                self.assertGreaterEqual(separation(extents[a],extents[b]),2,(a,b))
            if group is self.farm:
                for key,box in extents.items():
                    self.assertGreater(separation(box,[(-540,-540),(1240,1240)]),22, key)
        sources = [COUNTY/'Town/streets.json', COUNTY/'Rural/spurs.json', COUNTY/'controls.json']
        if not all(f.is_file() for f in sources):
            self.skipTest('Local County01 town, rural and valley spline controls required')
        roads = {k:v for f in sources for k,v in json.loads(f.read_bytes()).items()}
        for key, limit in [('TownMain',6.92), ('TownCross',5.92), ('farm',5.32), ('valley',4.9)]:
            for (a,_,s),(b,t,_) in zip(roads[key], roads[key][1:]):
                control = [(a[j],a[j]+s[j]/3,b[j]-t[j]/3,b[j]) for j in (0,1)]
                hull = [(min(r),max(r)) for r in control]
                for part in self.town+self.farm+self.motel:
                    box = bounds(part)
                    if separation(box,hull) < limit:
                        self.assertTrue(clear_curve(control,box,limit,6), (key, part.key))

    def test_authored_openings(self):
        self.parts = self.town
        for name, origin, count in [('cinema',(335,1594),5), ('sheriff',(335,1625),3)]:
            data = json.loads((blocks.PROJECT/'Config/TownRemodel'/(name+'.json')).read_bytes())
            self.assertEqual(sum(d['kind']=='exterior' for d in data['doors']),count)
            for door in data['doors']:
                x,y = door['at']
                dx,dy = (0,.25) if door['axis']=='x' else (.25,0)
                self.path(origin, [(x-dx,y-dy),(x+dx,y+dy)], floor=8.1+door['floor'])
        for side in (-1,1):
            self.path((335,1594), [(-15,0), (-19,0), (-19,side*8.7), (-17,side*8.7), (-17,side*11)],floor=8.1)
            self.path((335,1594), [(-7.5,0),(-7.5,side*5.8)],floor=11.1)
        self.path((335,1625), [(-12,8.5),(-12,-.6),(-17,-.6)],floor=8.1)
        record = next(r['rect'] for r in data['rooms'] if r['id']=='records')
        for item in data['furniture']:
            if item['id'].startswith('island_'):
                a,b,c,d = item['rect']
                self.assertGreaterEqual(min(a-record[0],record[1]-b,c-record[2],record[3]-d),1.4-1e-6)

    def test_cinema_facade_seams(self):
        # Sweep each wall centreline above the lintels. Include the entire
        # perimeter, since a matching height at each pier can still miss a jamb.
        for axis, fixed, start, end in [(0,1584.15,311,335), (0,1603.85,311,335),
                                        (1,311.15,1584,1604), (1,334.85,1584,1604)]:
            for z in (8.1+2.21, 8.1+2.499, 8.1+2.501):
                spans = []
                for p in self.town:
                    if not p.key.startswith('Cinema.'):
                        continue
                    b = bounds(p)
                    if b[2][0] <= z <= b[2][1] and b[1-axis][0] <= fixed <= b[1-axis][1]:
                        spans.append(b[axis])
                cursor = start
                for lo,hi in sorted(spans):
                    self.assertLessEqual(lo,cursor+1e-6,(fixed,z,cursor))
                    cursor = max(cursor,hi)
                self.assertAlmostEqual(cursor,end)

    def test_grade_area(self):
        import array
        grid = array.array('f', [790.]) * 1009**2
        change = blocks.site_grades(grid)
        self.assertEqual(len(change), 66)
        self.assertEqual(list(change.values()).count(-292), 36)
        for i in change:
            y,x = divmod(i,1009)
            self.assertTrue(240 <= (x-504)*4 <= 280 and 1720 <= (y-504)*4 <= 1740)
        grid[min(change)] = 900
        with self.assertRaises(ValueError):
            blocks.site_grades(grid)

    def test_school_cut(self):
        for p in self.town:
            if p.key.startswith('School.S2.') and p.key != 'School.S2.Rail':
                bottom,top = bounds(p)[2]
                self.assertAlmostEqual(4.98-bottom,.08,msg=p.key)
                self.assertGreaterEqual(top,5.1-1e-6,p.key)

    def test_diner(self):
        self.parts = self.town
        self.path((316,1512), [(9,-1),(9,2),(1.825,2),(1.825,8.5),(14.7,8.5),
                               (14.7,5.4),(19,5.4)],floor=8.1)
        self.path((316,1512), [(12.775,8.5),(12.775,11)],floor=8.1)
        self.assertTrue(any(p.key=='Diner.WC.End' and p.size[1]>=2.64 for p in self.parts))

    def test_school(self):
        self.parts = self.town
        origin = (244,1712)
        for level,y in [(8.5,11),(5.1,14)]:
            for x in (3,24):
                self.path(origin, [(14,y),(x,y),(x,17),(14,17),(14,y)],floor=level)
        self.path(origin, [(14,-1),(14,2),(3,2),(3,6),(8,6),(8,11),(14,11)],floor=8.5)
        self.path(origin, [(-1,21),(3,21),(3,17),(24,17),(24,21),(29,21)],floor=8.5)
        self.path(origin, [(15,17),(24,17),(24,21),(29,21)],floor=5.1)

    def test_smaller_sites(self):
        self.parts = self.town+self.farm
        for floor in self.parts:
            name = floor.key.split('.')[0]
            if not floor.key.endswith('.Floor') or name not in (
                    'Feed','Church','Laundry','Souvenir','Grange','ShedA','ShedB',*[f'H{i:02}' for i in range(1,9)]):
                continue
            x,y,z = floor.center
            w,d,_ = floor.size
            if name.startswith('H'):
                self.assertEqual((w,d),(7.8,2.8) if name=='H08' else (7.5,9) if name in ('H02','H05') else (9,10))
            offset = 1.6 if name.startswith('H') else 1.3 if name.startswith('Shed') else 2
            turn = d/2-.65
            for k in (-1,1):
                self.path((x,y), [(-offset,-d/2-1),(-offset,k*turn),(offset,k*turn),(offset,d/2+1)],floor=z+.05)
        self.path((-540,1212), [(-4,-7),(-4,3),(0,3),(0,7)],floor=15.1)

    def test_farm(self):
        self.parts = self.farm
        origin=(-546,1264.5)
        self.path(origin, [(6,-1),(6,10)],floor=15.1)
        self.path(origin, [(6,2.4),(9,2.4),(9,6.35),(6,6.35)],floor=15.1)
        self.path(origin, [(6,6.35),(11,6.35),(11,7.8),(13,7.8)],floor=15.1)
        self.path(origin, [(1,7.6),(5,7.6),(5,7.2),(13,7.2)],floor=17.9)

    def test_stairs(self):
        for group, prefix, count, rise in [
                (self.town,'School.S1.',20,.17), (self.town,'School.S2.Run.',17,2.86/17),
                (self.town,'Cinema.stair_s.F',16,1.5/8), (self.town,'Cinema.stair_n.F',16,1.5/8),
                (self.farm,'House.T1.Step',15,.175), (self.farm,'House.T2.Step',15,.175)]:
            steps = [p for p in group if p.key.startswith(prefix) and p.key[-1].isdigit()]
            self.assertEqual(len(steps),count)
            if prefix == 'School.S2.Run.':
                first = bounds(next(p for p in group if p.key == 'School.S2.Landing'))[2][1]
                for i,step in enumerate(reversed(steps),1):
                    self.assertAlmostEqual(bounds(step)[2][1], first+i*rise)
            for step in steps:
                if prefix != 'School.S2.Run.':
                    self.assertAlmostEqual(step.size[2],rise)
                self.assertGreaterEqual(min(step.size[:2]),.20)
                self.assertGreaterEqual(max(step.size[:2]),1.4)
                level = bounds(step)[2][1]
                for p in group:
                    if p is step:
                        continue
                    z0,z1 = bounds(p)[2]
                    if z0<level+2 and z1>level+.001:
                        self.assertGreater(separation(bounds(p),[(a,a) for a in step.center[:2]]),0,step.key)

    def test_motel(self):
        self.parts=self.motel
        self.path((245,1330), [(-2,-5),(-2,2),(2,2),(2,5)],floor=8.1)
        self.path((266.85,1305.45), [(-1,-1),(-1,50),(7.5,50),(7.5,-1),(-1,-1)],floor=8)
        partitions=[p for p in self.parts if p.key.endswith('.Partition')]
        partitions.append(next(p for p in self.parts if p.key=='Wing.End'))
        for i,(a,b) in enumerate(zip(partitions,partitions[1:]),1):
            start, end = bounds(a)[1][1],bounds(b)[1][0]
            if i==6:
                self.assertAlmostEqual(end-start,4.5)
                self.assertAlmostEqual(a.size[0],5.99)
            self.path((266.85,start), [(-1,1.15),(5,1.15),(5,end-start-1.15),(7.5,end-start-1.15)],floor=8)


class DesertCover(unittest.TestCase):
    # Keep two complete tiles for fast synthetic checks, crossing the origin and many bin edges.
    frame = [(-2016,-2016,-126,2016), (126,-2016,2016,2016),
             (-126,-2016,126,0), (-126,126,126,2016)]

    def test_moving_road(self):
        from array import array
        grid = array('f', [800.])*1009**2
        west, east = [(-68.,y,-54.,y+16) for y in range(0,126,2)], [(52.,0,68.,126)]
        before = list(blocks.desert_cover(grid, self.frame+west))
        after = list(blocks.desert_cover(grid, self.frame+east))
        self.assertEqual(before, list(blocks.desert_cover(grid, reversed(west+self.frame))))
        self.assertTrue(any(52 <= x <= 68 for _,x,*_ in before))
        self.assertTrue(any(-68 <= x <= -54 for _,x,*_ in after))
        self.assertEqual([p for p in before if abs(p[1]) < 36], [p for p in after if abs(p[1]) < 36])
        for records, boxes in ((before, west), (after, east)):
            self.assertGreater(len(records), 100)
            self.assertEqual(len(records), len({p[1:3] for p in records}))
            for kind, x, y, z, yaw, scale in records:
                self.assertFalse(any(a <= x <= c and b <= y <= d for a,b,c,d in self.frame+boxes))
                self.assertIn(kind, ('grass', 'yucca', 'creosote', 'pebble'))
                self.assertTrue(7.92 <= z <= 7.97 and -180 <= yaw < 180)
        with self.assertRaises(ValueError):
            next(blocks.desert_cover(grid, [(3,2,1,0)]))
        with self.assertRaises(ValueError):
            next(blocks.desert_cover(grid[:-1], []))

    def test_triangles_and_drainage(self):
        from array import array
        grid = array('f', [800.])*1009**2
        k = 504*1010
        grid[k+1], grid[k+1009], grid[k+1010] = 900., 600., 850.
        for x,y,z,run in ((3,1,8.625,math.hypot(1,.5)), (1,3,7.125,math.hypot(2,2.5)),
                          (2,2,8.25,math.hypot(1,.5))):
            hit, slope, _ = blocks._cover_surface(grid,x,y)
            self.assertAlmostEqual(hit,z)
            self.assertAlmostEqual(slope, math.degrees(math.atan(run/4)))
        self.assertEqual(blocks._cover_surface(grid,0,0)[2],0.)
        grid[k] -= 100
        self.assertEqual(blocks._cover_surface(grid,0,0)[2],1.)

    def test_county_grid(self):
        from array import array
        from collections import Counter
        src = blocks.PROJECT/'Saved/UE59/AP2/land-vulkan/land.bin'
        if not src.is_file() or not (COUNTY/'controls.json').is_file() or not (COUNTY/'routes.json').is_file():
            self.skipTest('Local AP2 terrain and County01 spline survey required')
        h = array('f')
        h.frombytes(src.read_bytes())
        roads = json.loads((COUNTY/'controls.json').read_bytes())
        plots = json.loads((COUNTY/'routes.json').read_bytes())['plots']
        boxes = [p['bounds'] for p in plots.values()]
        # Hermite plan samples approximate road reserves for this CPU test. Runtime callers
        # supply the actual edited map exclusions, including the sight corridors.
        for rows in roads.values():
            for (a,_,leave),(b,arrive,_) in zip(rows,rows[1:]):
                n = max(1, math.ceil(math.dist(a,b)))
                for j in range(n+1):
                    t = j/n
                    x,y = (a[i]*(1-t)**2*(1+2*t) + leave[i]*t*(1-t)**2
                           + b[i]*t*t*(3-2*t) - arrive[i]*t*t*(1-t) for i in (0,1))
                    boxes.append((x-7,y-7,x+7,y+7))
        limits = {'creosote': (0,16,.55,1.25), 'yucca': (0,15,.72,1.3), 'grass': (0,20,.6,1.2),
                  'juniper': (6,34,.55,1.12), 'talus': (10,35,.45,1.15), 'pebble': (0,20,.08,.22)}
        counts = Counter()
        # Independent check by horizontal scanline. No reuse of the generator's bins.
        scan = {}
        for box in boxes:
            for row in range(math.floor(box[1]), math.floor(box[3])+1):
                scan.setdefault(row, []).append(box)
        for kind,x,y,z,yaw,scale in blocks.desert_cover(h, boxes):
            counts[kind] += 1
            self.assertFalse(any(a <= x <= c and b <= y <= d for a,b,c,d in scan.get(math.floor(y), ())))
            low, high, small, big = limits[kind]
            hit, slope, _ = blocks._cover_surface(h, x, y)
            self.assertTrue(low <= slope <= high and small <= scale <= big and -180 <= yaw < 180)
            lo, hi = (.08,.15) if kind == 'talus' else (.03,.08)
            self.assertTrue(lo-1e-7 <= hit-z <= hi+1e-7)
        self.assertEqual(set(counts), set(limits))
        self.assertTrue(85000 <= sum(counts.values()) <= 150000, counts)


if __name__ == '__main__':
    unittest.main()
