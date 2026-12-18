"""County E greyboxes. Pure geometry in UE metres, opt-in editor append, no save."""
import json
import math
from pathlib import Path
import runpy
from typing import NamedTuple

MAP = '/Game/Signal47/Maps/Caliche6B/Caliche_E'
# The County 01 site is the centre of the gravel turnaround. Keep it open.
RANCH = (-1170., 335., 26.95)
TRAILER_PARK = (940., 1730., 8.85)
FLOOR = .10  # finished floor above site datum, with buried footings below datum
WALL = .20
ROOF = .16


class Part(NamedTuple):
    key: str
    center: tuple[float, float, float]
    size: tuple[float, float, float]
    shape: str = 'Cube'
    pitch: float = 0
    roll: float = 0


def shell(name, origin, size, north, south, *, divider=(), footing=.15):
    """Rectangular shell. Gaps are (centre along wall, width, clear height)."""
    x, y, z = origin
    w, d, h = size
    top = h - ROOF

    def box(key, dx, dy, bottom, sx, sy, ceiling):
        return Part(name + '.' + key, (x+dx, y+dy, z+(bottom+ceiling)/2),
                    (sx, sy, ceiling-bottom))

    def wall(key, along_y, offset, length, gaps):
        def panel(label, start, end, bottom):
            mid, span = (start+end)/2, end-start
            if along_y:
                return box(label, offset, mid, bottom, WALL, span, top)
            return box(label, mid, offset, bottom, span, WALL, top)

        start = -length/2
        for i, (position, width, clear) in enumerate(gaps, 1):
            lo, hi = position-width/2, position+width/2
            if not (start < lo < hi < length/2 and 0 < clear < top-FLOOR):
                raise ValueError(f'{name}.{key} opening {i}')
            yield panel(f'{key}.Pier{i}', start, lo, FLOOR)
            yield panel(f'{key}.Header{i}', lo, hi, FLOOR+clear)
            start = hi
        yield panel(key+'.End', start, length/2, FLOOR)

    yield box('Footing', 0, 0, -footing, w, d, 0)
    yield box('Floor', 0, 0, 0, w, d, FLOOR)
    yield box('Roof', 0, 0, top, w, d, h)
    yield from wall('North', False, -(d-WALL)/2, w, north)
    yield from wall('South', False, (d-WALL)/2, w, south)
    yield from wall('West', True, -(w-WALL)/2, d-2*WALL, ())
    yield from wall('East', True, (w-WALL)/2, d-2*WALL, ())
    if divider:
        yield from wall('Divider', True, 0, d-2*WALL, divider)


def ranch_parts():
    x, y, z = RANCH
    # West kitchen and east living room join at both ends of the sight break.
    yield from shell('House', (x+13, y-26, z), (10, 8, 3.6),
                     north=[(-2.5, 1.5, 2.3)], south=[(2.5, 1.5, 2.3)],
                     divider=[(-2.2, 1.5, 2.3), (2.2, 1.5, 2.3)])
    yield from shell('Barn', (x-12, y+27, z), (7, 11, 4.2),
                     north=[(0, 3.6, 3.3)], south=[(1.6, 1.6, 2.4)])
    # Opaque hay stack splits the aisle. Both bypasses lead to both doors.
    yield Part('Barn.Hay', (x-12, y+27, z+FLOOR+1.1), (2.2, 3., 2.2))
    yield Part('Tank.Footing', (x-2, y+26, z-.075), (5., 5., .15), 'Cylinder')
    yield Part('Tank.Body', (x-2, y+26, z+.6), (5., 5., 1.2), 'Cylinder')


def trailer_park_parts():
    """TrailerCourt sizes and tower offset, lots set back around the County E apron."""
    x, y, z = TRAILER_PARK
    # x, lane-facing end, length, plinth lift. The SE ground rises by up to
    # 28 cm, while the rear of the NW row falls away by about 25 cm.
    lots = [(-26, -15, 16.5, 0), (-9, -22, 18.3, 0), (9, -22, 19.2, 0), (26, -6, 20.1, 0),
            (-26, 8, 20.1, 0), (-9, 23, 18.3, .20), (9, 23, 16.5, .22), (26, 8.75, 19.2, .22)]
    for i, (dx, end, length, lift) in enumerate(lots, 1):
        name = f'Home{i:02}'
        cx = x+dx
        cy = y+end+(-length/2 if end < 0 else length/2)
        base = z+lift
        yield from shell(name, (cx, cy, base), (4.3, length, 3.3),
                         north=[(-1.1, 1.4, 2.2)], south=[(1.1, 1.4, 2.2)], footing=.34)
        # A tall cupboard leaves a 1.4 m bypass on either side.
        yield Part(name+'.Cupboard', (cx, cy, base+FLOOR+1), (1.1, 1.4, 2.))
        if end < -10 or lift:
            # Both the downhill rear and the raised front face north.
            yield Part(name+'.Step', (cx-1.1, cy-length/2-.55, base-.21), (1.8, 1.1, .30))

    # The centre has 19 gravel bands. Shift the two ends 2 m south to clear the spur.
    for side, sign in [('West', -1), ('East', 1)]:
        yield Part('Lane.'+side, (x+sign*24.9, y+2, z-.02), (13., 7., .20))
    for name, dx, dy in [('Sedan', -19, 18), ('Pickup', 19, -18)]:
        yield Part(name+'.Body', (x+dx, y+dy, z+.44), (1.8, 4.6, .96))
        yield Part(name+'.Cab', (x+dx, y+dy, z+1.185), (1.65, 2.35, .53))

    tx, ty = x-41, y-3
    yield Part('Tower.Base', (tx, ty, z), (4.8, 4.8, .4))
    for i, (dx, dy) in enumerate(((-2.2,-2.2), (-2.2,2.2), (2.2,-2.2), (2.2,2.2)), 1):
        yield Part(f'Tower.Leg{i}', (tx+dx, ty+dy, z+7.1), (.3, .3, 13.8))
    yield Part('Tower.Tank', (tx, ty, z+16.5), (6.4, 6.4, 5.), 'Cylinder')


# UE XY from County01/routes.json. Terrain heights sampled on the reopened E13
# grid. The anchor marks the clear approach, independent of the buildings.
FIELD_SITES = {
    'mine': (-1560, -1030, 117.07),
    'loneTrailer': (1670, -835, 122.08625),
    'oldPump': (-1350, 1440, 12.3225),
    'testSite': (1680, 1450, 25.0875),
}
GRAVEL = '/Game/Signal47/Maps/Caliche6B/Finish/MI_CountyGravel.MI_CountyGravel'


def _track(site):
    # Local gravel only. The outer end is a tie-in for a future county spur.
    x, y, z = FIELD_SITES[site]
    start, end, low, high, roll = {
        'mine': (0, 40, z, 111.6075, .92),
        'loneTrailer': (-40, 0, 118.91875, z, 1.43),
        'oldPump': (0, 40, z, 10.87, 1.15),
        'testSite': (-46, -26, 23.2275, 23.9975, .73),
    }[site]
    angle = math.atan2(high-low, end-start)
    return Part('Access.Gravel', (x+(start+end)/2, y, (low+high)/2+.045),
                (math.hypot(end-start, high-low), 5., 1.), 'Plane', math.degrees(angle), roll)


def _room(name, origin, width, depth, door, steps=0):
    x, y, z = origin
    yield from shell(name, origin, (width, depth, 3.3),
                     north=[(door, 1.4, 2.2)], south=[(door, 1.4, 2.2)], footing=.65)
    yield Part(name+'.Cabinet', (x, y, z+FLOOR+1), (1., 1.5, 2.))
    for i in range(steps):
        # Southern steps meet the downhill end of the lot.
        yield Part(f'{name}.Step{i+1}', (x+door, y+depth/2+.35+i*.7, z-.31-.16*i),
                   (1.8, .7, .5))


def _compound(x, y):
    # Both approaches finish flush with the pad. Keep the central 5 m clear.
    deck = 25.76
    yield Part('Pad.Slab', (x, y, deck-.7), (20., 20., 1.4))
    for side, a, b, za, zb in [('West', -26, -10, 24.08, deck), ('East', 10, 16, deck, 25.92)]:
        pitch = math.atan2(zb-za, b-a)
        # Offset the centre down the slab's normal to put the top edge at deck.
        yield Part('Access.'+side, (x+(a+b)/2+.7*math.sin(pitch), y, (za+zb)/2-.7*math.cos(pitch)),
                   (math.hypot(b-a, zb-za), 5., 1.4), pitch=math.degrees(pitch))
    for end, sign in [('North', -1), ('South', 1)]:
        yield Part('Fence.'+end, (x, y+sign*9.9, deck+1), (20., .2, 2.))
        for side, dx in [('West', -9.9), ('East', 9.9)]:
            yield Part('Fence.'+side+end, (x+dx, y+sign*6.15, deck+1), (.2, 7.3, 2.))
    yield from _room('Control', (x, y+5.5, deck), 6., 5., 1.1)


def field_parts(site):
    """Greybox solids and a non-colliding surface for the local approach."""
    x, y, _ = FIELD_SITES[site]
    yield _track(site)
    if site == 'mine':
        # Open timber portal, 2.5 m along Y, facing the uphill direction.
        yield Part('Adit.Sill', (x-5, y, 117.69), (1., 2.5, .30))
        for end, dy in [('North', -1.125), ('South', 1.125)]:
            yield Part('Adit.'+end, (x-5, y+dy, 118.965), (1., .25, 2.25))
        yield Part('Adit.Header', (x-5, y, 120.215), (1., 2.5, .25))
        for group, dy, width, depth, base in [('North', -7, 7.5, 6., 116.65), ('South', 7, 6.5, 5., 116.50)]:
            yield Part(group+'.Spoil', (x-1, y+dy, base+.7), (width, depth, 1.4))
            yield Part(group+'.Scrap', (x-2, y+dy, base+1.7), (3., 2., .6))
    elif site == 'loneTrailer':
        yield from _room('Trailer', (x+7, y, 122.89), 4.3, 16.5, 1.1, 2)
        yield from _room('Shed', (x-6, y+8, 121.63), 4.5, 5., 1.1, 1)
        yield Part('Wreck.Hull', (x-7, y-7, 121.98), (2.1, 4.6, 1.))
        yield Part('Wreck.Cab', (x-7, y-7.5, 122.73), (1.9, 2., .5))
    elif site == 'oldPump':
        yield from _room('Shed', (x-8, y, 12.75), 5.5, 5., -1.1, 1)
        yield Part('Tank.Base', (x+6, y+8, 11.9), (7., 7., .6), 'Cylinder')
        yield Part('Tank.Body', (x+6, y+8, 13.5), (7., 7., 2.6), 'Cylinder')
        yield Part('Trough.Basin', (x+6, y-8, 12.48), (3.6, 1.2, .8))
        yield Part('Windmill.Base', (x-1, y-7, 12.48), (3., 3., .36))
        yield Part('Windmill.Mast', (x-1, y-7, 17.61), (.35, .35, 9.9))
        yield Part('Windmill.Wheel', (x-1.25, y-7, 22.56), (2.6, 2.6, .15), 'Cylinder', pitch=90)
    elif site == 'testSite':
        yield from _compound(x, y)


def append_field_site(u, site):
    return _append(u, site, field_parts(site), anchor=FIELD_SITES[site])


def append_ranch(u):
    return _append(u, 'Ranch', ranch_parts())


def append_trailer_park(u):
    return _append(u, 'TrailerPark', trailer_park_parts())


def _append(u, site, geometry, *, anchor=None):
    """Append once to the persistent level. Refuse existing work, including partial sets."""
    import bake_sublevel as baker

    prefix = 'S47County.' + site + '.'
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    if not world or editor.get_game_world() or world.get_outermost().get_name() != MAP:
        raise RuntimeError('Open Caliche_E in the editor and stop Play')
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    for a in actors.get_all_level_actors():
        if any(str(s).casefold().startswith(prefix.casefold()) for s in [a.get_actor_label(), *a.tags]):
            raise RuntimeError(site + ' already present: ' + a.get_actor_label())
    parts = list(geometry)
    meshes = {s: u.load_asset('/Engine/BasicShapes/'+s+'.'+s) for s in {p.shape for p in parts}}
    if not all(meshes.values()) or len({p.key.casefold() for p in parts}) != len(parts):
        raise RuntimeError('Missing basic shape or duplicate key for ' + site)

    gravel = u.load_asset(GRAVEL) if 'Plane' in meshes else None
    if 'Plane' in meshes and not gravel:
        raise RuntimeError('Missing County E gravel')
    created = []

    def spawn(cls, key, center, rotation):
        location = u.Vector(*(v*100 for v in center))
        a = actors.spawn_actor_from_class(cls, location, rotation)
        if not a:
            raise RuntimeError('Spawn failed for ' + key)
        created.append(a)
        if a.get_level().get_outermost().get_name() != MAP:
            raise RuntimeError('Select the persistent level of Caliche_E')
        a.set_actor_label(prefix + key)
        a.set_editor_property('tags', [u.Name(prefix + key)])
        a.set_folder_path('Caliche6B/' + site + '/' + key.split('.')[0])
        return a

    with u.ScopedEditorTransaction('Append County E ' + site):
        try:
            if anchor is not None:
                spawn(u.TargetPoint, 'Anchor', anchor, u.Rotator())
            for part in parts:
                rot = u.Rotator(pitch=part.pitch, yaw=0., roll=part.roll)
                a = spawn(u.StaticMeshActor, part.key, part.center, rot)
                c = a.static_mesh_component
                c.set_mobility(u.ComponentMobility.STATIC)
                c.set_static_mesh(meshes[part.shape])
                if c.static_mesh != meshes[part.shape]:
                    raise RuntimeError('Mesh assignment failed for ' + part.key)
                if part.shape == 'Plane':
                    c.set_material(0, gravel)
                    baker._apply_walker_collision(c, dict(CollisionEnabled='NoCollision'))
                else:
                    baker._apply_walker_collision(c, dict(VisibilityResponse='Block', CollisionEnabled='QueryOnly'))
                a.set_actor_scale3d(u.Vector(*part.size))
        except Exception:
            kept = []
            for a in reversed(created):
                label = a.get_actor_label()
                if not actors.destroy_actor(a):
                    kept.append(label)
            if kept:
                raise RuntimeError('Rollback incomplete. Do not save: ' + ', '.join(kept))
            raise
    return created


PROJECT = Path(__file__).resolve().parents[2]


class _Plan:
    """Local plan rectangles in metres. Origin Z is the finished ground floor."""

    def __init__(self, name, origin):
        self.name, self.origin, self.parts = name, origin, []

    def box(self, key, rect, bottom, top):
        x, y, z = self.origin
        a, b, c, d = rect
        if not (a < b and c < d and bottom < top):
            raise ValueError((self.name, key, rect, bottom, top))
        self.parts.append(Part(self.name+'.'+key, (x+(a+b)/2, y+(c+d)/2, z+(bottom+top)/2),
                               (b-a, d-c, top-bottom)))

    def wall(self, key, axis, at, start, end, doors=(), *, bottom=0, top=3.6, thick=.2):
        """Doors are (name, centre, clear width) along the wall."""
        def segment(label, a, b, base):
            band = (at-thick/2, at+thick/2)
            rect = (a, b, *band) if axis == 'x' else (*band, a, b)
            self.box(label, rect, base, top)

        for name, center, width in doors:
            lo, hi = center-width/2, center+width/2
            segment(key+'.Before'+name, start, lo, bottom)
            segment('Header.'+name, lo, hi, bottom+2.2)
            start = hi
        segment(key+'.End', start, end, bottom)

    def flight(self, key, rect, axis, heights, count, *, fill_to=None):
        """First and last heights at increasing coordinates, including descending flights."""
        a, b, c, d = rect
        z0, z1 = heights
        for i in range(count):
            lo, hi = i/count, (i+1)/count
            top = z0+(z1-z0)*(hi if z1 > z0 else lo)
            tread = ((a+(b-a)*lo, a+(b-a)*hi, c, d) if axis == 'x' else
                     (a, b, c+(d-c)*lo, c+(d-c)*hi))
            base = top-abs(z1-z0)/count if fill_to is None else fill_to
            self.box(f'{key}.{i+1:02}', tread, base, top)


def _remodel(name, origin):
    """Keep the authored wall splits, corridors, door IDs and stair voids."""
    source = PROJECT/'Config/TownRemodel'/(name.lower()+'.json')
    data = json.loads(source.read_bytes())
    p = _Plan(name, origin)
    roof = data['height']-.16
    p.box('Floor', data['footprint'], -.35, 0)
    p.box('Roof', data['footprint'], roof, data['height'])
    for w in data['walls']:
        lo, hi = w['z']
        if name == 'Cinema':
            if w['id'].endswith('_rail_top'):
                lo, hi = 3., 4.05
            elif hi == 2.49 or (lo < 0 and w['id'].startswith('EXT_')):
                # Source rectangles are partial collision spans. Meet the upper shell.
                hi = 2.5
            elif hi == 5 and w['id'].startswith('EXT_'):
                hi = roof
            elif hi == 5:
                hi = 5.7
        else:
            hi = roof
        p.box('Wall.'+w['id'], w['rect'], max(0,lo), hi)
    for door in data['doors']:
        x, y = door['at']
        along = door['width']/2
        half = .075
        if name == 'Cinema' and door['kind'] == 'exterior':
            # No frame mesh in the greybox. Fill its 8 cm jamb allowance above each door.
            along += .08
            half = .15
        dx, dy = (along,half) if door['axis']=='x' else (half,along)
        ceiling = roof if name == 'Sheriff' else 2.5 if not door['floor'] else 5.7
        p.box('Header.'+door['id'], (x-dx,x+dx,y-dy,y+dy), door['floor']+door['height'], ceiling)
    if name == 'Cinema':
        booth = next(r for r in data['rooms'] if r['id']=='booth')
        p.box('Booth.Floor', booth['rect'], booth['floor']-.2, booth['floor'])
        for side, y in [('South',-5), ('North',5)]:
            p.box('Booth.Threshold'+side, (-8.18,-6.82,y-.075,y+.075), 2.8,3.)
        for stair in data['stairs']:
            for i, flight in enumerate(stair['flights']):
                p.flight(f"{stair['id']}.F{i}", flight['rect'], flight['axis'], flight['z'], 8)
            for i, deck in enumerate(stair['landings']):
                p.box(f"{stair['id']}.Landing{i}", deck['rect'], deck['z']-.2, deck['z'])
    else:
        for item in data['furniture']:
            if item['id'].startswith('island_'):
                p.box(item['id'], item['rect'], *item['z'])
    return p.parts


def _diner():
    p = _Plan('Diner', (316,1512,8.1))
    p.box('Footing', (0,18,0,10), -.3,-.1)
    p.box('Floor', (0,18,0,10), -.1, 0)
    p.box('Roof', (0,18,0,10), 3.6, 3.76)
    p.wall('Front','x',.1,0,18,[('D01',9,1.2)])
    p.wall('Rear','x',9.9,0,18,[('D03',12.775,1.15)])
    p.wall('West','y',.1,.2,9.8)
    p.wall('East','y',17.9,.2,9.8,[('D02',5.4,1.2)])
    p.wall('Kitchen','x',7.075,.2,17.8,[('D04',1.825,1.05), ('D05',14.7,1.1), ('D06',16.625,1.05)],
           thick=.15)
    p.wall('WC','y',15.625,7.15,9.8,thick=.15)
    p.box('Counter', (4,12,4.6,5.4), 0, 1.3)
    return p.parts


def _school():
    # Requires a landscape opening below the north half and the external stair.
    p = _Plan('School', (244,1712,8.5))
    # Landscape vertices are 4 m apart. Cover the slopes at the perimeter
    # of the cut, leaving both the stairwell and its northern entry clear.
    for side, rect in [('West',(-4,0,8,24)), ('East',(30.15,36,8,24)),
                       ('Entry',(28,30.15,8,14.96)), ('Back',(28,30.15,22.15,24)),
                       ('South',(-4,36,24,28))]:
        p.box('Apron.'+side, rect, -.92, -.60)
    p.box('Foundation', (0,28,0,12), -.8,-.25)
    p.box('Floor', (0,28,0,18), -.25, 0)
    for side, a, b in [('West',0,12), ('East',16,28)]:
        p.box('Floor.'+side, (a,b,18,24), -.25, 0)
    p.box('Roof', (0,28,0,24), 3.6, 4)
    p.box('Basement.Floor', (0,28,12,24), -3.65, -3.4)
    for lower in (False, True):
        tag = 'Lower' if lower else 'Upper'
        base = 12 if lower else 0
        z = dict(bottom=-3.4,top=-.25) if lower else {}
        p.wall(tag+'Front','x',base+.15,0,28,[] if lower else [('E1',14,2)], thick=.3, **z)
        p.wall(tag+'Back','x',23.85,0,28,thick=.3, **z)
        for side, edge, at, centre in [('West',.15,12,3), ('East',27.85,16,24)]:
            west = side=='West'
            exits = ([] if west else [('E4',21,1.2)]) if lower else [('E2' if west else 'E3',21,1.2)]
            p.wall(tag+side,'y',edge,base+.3,23.7,exits,thick=.3, **z)
            hall = [(tag+side+str(v), v, 1.1) for v in ([14,17] if lower else [2,6,11,17])]
            p.wall(tag+side+'Hall','y',at,base+.3,23.7,hall,thick=.15, **z)
            a, b = (.3,11.925) if west else (16.075,27.7)
            door = ('D5' if west else 'D6') if lower else ('D3' if west else 'D4')
            p.wall(tag+side+'Class','x',16,a,b,[(door,centre,1.1)],thick=.15, **z)
            if not lower:
                for v, at_door, number in [(4,3,'D1'), (8,8,'D2')]:
                    p.wall(side+str(v),'x',v,a,b,[(number,at_door,1.1)] if west else [],thick=.15)
    p.flight('S1.Upper', (12.3,13.8,18,20.8), 'y', (0,-1.7), 10)
    p.flight('S1.Lower', (14.2,15.7,18,20.8), 'y', (-3.4,-1.7), 10)
    p.box('S1.Landing', (12.075,15.925,20.8,23.7), -1.9,-1.7)
    p.box('S1.Rail', (13.92,14.08,18,20.8), -3.4,.95)
    # Exterior landing, cheek walls and solid flight bear at Z=4.90 m,
    # 8 cm into the planned Z=4.98 m landscape cut.
    p.box('S2.Landing', (28,30,20,22), -3.6,-3.4)
    p.box('S2.EastWall', (30,30.15,14.96,22), -3.6,-.6)
    p.box('S2.BackWall', (28,30,22,22.15), -3.6,-.6)
    p.box('S2.Rail', (30,30.15,14.96,19.9), -.6,.5)
    p.box('E3.Rail', (28,30,20,20.1), 0,1)
    p.flight('S2.Run', (28,30,14.96,20), 'y', (-.54,-3.4), 17, fill_to=-3.6)
    for door, a, b in [('E2',-2,0), ('E3',28,30)]:
        p.box(door+'.Landing', (a,b,20,22), -.2,0)
    p.flight('E2.Exit', (-3.2,-2,20,22), 'x', (-.6,0), 4)
    p.flight('E3.Exit', (30,31.2,20,22), 'x', (0,-.6), 4)
    p.box('E1.Landing', (12,16,-1.6,0), -.7,0)
    p.flight('E1.Exit', (12,16,-2.8,-1.6), 'y', (-.6,0), 4)
    return p.parts


def town_parts():
    yield from _remodel('Cinema', (335,1594,8.1))
    yield from _remodel('Sheriff', (335,1625,8.1))
    yield from _diner()
    yield from _school()
    for name, x, y, z, w, d, h in [
            ('Feed',320,1475,8,20,16,6.58), ('Laundry',300,1496,7.97,10,14,3.6),
            ('Grange',300,1632,8,28,15,6), ('Souvenir',321,1752,8,9,12,3.6),
            ('Church',321,1718,8,14,9,5)]:
        yield from shell(name, (x,y,z), (w,d,h), [(-2,1.6,2.3)], [(2,1.6,2.3)])
        yield Part(name+'.Screen', (x,y,z+1.2), (2,.5,2.2))
    for n in range(1,9):
        x, y = (245 if n%2 else 265), (1585,1610,1635,1654)[(n-1)//2]
        z = 7.9 if n%2 else 7.95
        w,d = (7.8,2.8) if n==8 else (7.5,9) if n in (2,5) else (9,10)
        name = f'H{n:02}'
        yield from shell(name, (x,y,z), (w,d,3.3), [(-1.6,1.3,2.2)], [(1.6,1.3,2.2)])
        yield Part(name+'.Screen', (x,y,z+1.1), (.5,.6 if n==8 else 2,2))


def site_grades(original):
    """Sparse additive CountySites heights in cm on the 4 m County E grid."""
    if len(original) != 1009**2:
        raise ValueError('Not a County E grid')
    edits = {}
    for y in range(1720, 1741, 4):
        for x in range(240, 281, 4):
            index = (504+y//4)*1009 + 504+x//4
            height = original[index]
            if not 750 < height < 825:
                raise ValueError(('Unexpected school parcel height', x, y, height))
            target = 498 if 244 <= x <= 276 and 1724 <= y <= 1736 else 789
            if height != target:
                edits[index] = target - height
    return edits


def append_town(u):
    return _append(u, 'Town', town_parts())


def farm_parts():
    # Use the same two storeys, split walls and stair treads as Alderete V2.
    plan = runpy.run_path(str(PROJECT/'Tools/alderetev2/plan.py'))
    p = _Plan('House', (-546,1264.5,15.1))
    p.box('Floor', (0,12,0,9), -.35,0)
    p.box('Veranda', plan['VERANDA'], -.3,0)
    p.box('Roof', (0,12,0,9), plan['CEIL2'], plan['EAVE'])
    a,b,c,d = plan['T1_VOID']
    upper = plan['FLOOR2']
    for i,rect in enumerate([(0,a,0,9), (b,12,0,9), (a,b,0,c), (a,b,d,9)]):
        p.box(f'Upper.{i}', rect, upper-plan['SLAB2'], upper)
    for wall in plan['walls']():
        z0, z1 = (0,upper-plan['SLAB2']) if wall['storey']==1 else (upper,plan['CEIL2'])
        # Butt-join walls which deliberately overlap in V2's collision-only boxes.
        if wall['name'] == 'S1_stair':
            wall['hi'] = 6.825
        elif wall['name'] == 'S1_bathE':
            wall['lo'] = 6.975
        elif wall['name'] == 'S1_stueBryggers':
            wall['lo'] = 2.075
        for i,rect in enumerate(plan['boxes'](wall)):
            p.box(f"{wall['name']}.{i}", rect, z0,z1)
        for i,(lo,hi,head) in enumerate(wall['openings']):
            t = wall['thick']/2
            band = (wall['at']-t,wall['at']+t)
            rect = (lo,hi,*band) if wall['along']=='x' else (*band,lo,hi)
            p.box(f"{wall['name']}.Header{i}", rect, z0+head,z1)
    for key in ('T1','T2'):
        stair = plan[key]
        a,b,_,_ = stair['run']
        for i,(c,d,h) in enumerate(plan['treads'](stair)):
            # The T1 bathroom wall abuts the final tread.
            p.box(f'{key}.Step{i:02}', (a,b,c,min(d,6.825)), h-plan['RISER'],h)
    p.box('T1.Guard', (1.925,2.075,5.875,6.9), upper,upper+1.05)
    p.box('T2.Guard', (13.55,13.64,6.3,8.05), upper,upper+1.05)
    p.box('T2.Lower', plan['T2']['lower'], -.3,0)
    p.box('T2.Upper', plan['T2']['upper'], upper-.25,upper)
    p.box('kitchen.Counter', (8,10.4,8.1,8.7), 0,.9)
    p.box('backroom.Shelf', (3,4.5,6.4,6.8), 0,1.65)
    yield from p.parts
    yield from shell('Barn', (-540,1212,15), (15.8,10.8,5), [(-4,1.6,2.4)], [(0,4,3.6)])
    yield Part('Barn.Crates', (-540,1212,16.2), (4,2.4,2.2))
    for label, y in [('ShedA',1231), ('ShedB',1249)]:
        yield from shell(label, (-568,y,15), (7,5,3.1), [(-1.3,1.4,2.2)], [(1.3,1.4,2.2)])
        yield Part(label+'.Screen', (-568,y,16.1), (.6,1.2,2))


def motel_parts():
    # Align the gallery with the highway. Two driveway aprons skirt the office.
    yield from shell('Office', (245,1330,8), (12.16,8.01,4.42), [(-2,1.5,2.2)], [(2,1.5,2.2)])
    yield Part('Office.Desk', (245,1330,8.7), (3,.8,1.2))
    court = _Plan('Court', (252,1330,8.035))
    court.box('Floor', (0,12,-31,31), -.35,0)
    for side, y in [('North',-29), ('South',23)]:
        court.box('Access'+side, (-22,0,y,y+6), -.35,0)
    yield from court.parts
    p = _Plan('Wing', (266.85,1305.45,8))
    # Eleven 20 cm walls enclose ten rooms. Preserve Room 6's exact lining.
    p.box('Floor', (0,6.39,0,49.1), -.4,0)
    p.box('Roof', (0,6.39,0,49.1), 2.6,2.8)
    p.box('Gallery', (-2.85,0,.05,49.05), -.4,0)
    p.box('rear-pool-route', (6.39,8.89,-2.5,51.6), -.4,0)
    for side, y in [('North',-2.5), ('South',49.1)]:
        p.box('Link'+side, (-2.85,6.39,y,y+2.5), -.4,0)
    front, rear = [], []
    pos = 0.
    for n in range(1,11):
        room = f'Room{n:02}'
        p.box(room+'.Partition', (.2,6.19,pos,pos+.2), 0,2.6)
        pos += .2
        width = 4.5 if n == 6 else (49.1-11*.2-4.5)/9
        front.append((room+'Front',pos+1.15,1.3))
        rear.append((room+'Rear',pos+width-1.15,1.3))
        p.box(room+'.Wardrobe', (2.8,3.6,pos+1.7,pos+width-1.7), 0,2)
        pos += width
    p.box('End', (.2,6.19,48.9,49.1), 0,2.6)
    p.wall('GalleryWall','y',.1,0,49.1,front,top=2.6)
    p.wall('PoolWall','y',6.29,0,49.1,rear,top=2.6)
    yield from p.parts


def append_farm(u):
    return _append(u, 'Farm', farm_parts())


def append_motel(u):
    return _append(u, 'Motel', motel_parts())


def _cover_surface(h, x, y):
    """Height in metres, face slope in degrees and local concavity. Interior samples only."""
    gx, gy = x/4+504, y/4+504
    i, j = int(gx), int(gy)
    u, v = gx-i, gy-j
    k = j*1009+i
    # County Landscape triangles share the (0,0) to (1,1) diagonal.
    if u >= v:
        dx, dy = h[k+1]-h[k], h[k+1010]-h[k+1]
    else:
        dx, dy = h[k+1010]-h[k+1009], h[k+1009]-h[k]
    z = (h[k]+u*dx+v*dy)*.01
    slope = math.degrees(math.atan(math.hypot(dx, dy)/400))
    # Relative height under a 24 m chord, cancelling the grade of planar hillsides.
    k += (u >= .5) + 1009*(v >= .5)
    hollow = (h[k-3]+h[k+3]+h[k-3027]+h[k+3027]-4*h[k])*.0025
    return z, slope, min(1., max(0., hollow/.75))


def _cover_field(rng, span):
    """Continuous noise across tile boundaries, including negative world coordinates."""
    width = math.ceil(4032/span)+2
    values = [rng.random() for _ in range(width*width)]

    def field(x, y):
        u, v = (x+2016)/span, (y+2016)/span
        i = int(u)+width*int(v)
        u, v = u-int(u), v-int(v)
        u, v = u*u*(3-2*u), v*v*(3-2*v)
        a = values[i]*(1-u)+values[i+1]*u
        b = values[i+width]*(1-u)+values[i+width+1]*u
        return a*(1-v)+b*v
    return field


def desert_cover(heights, exclusions):
    """Yield (kind, x, y, planted_z, yaw_deg, scale) in UE metres, from County heights in cm.

    Exclusions are closed world XY rectangles (min x, min y, max x, max y), already padded.
    Z includes burial at the seed point. The caller accounts for individual mesh pivots.
    """
    from random import Random

    if len(heights) != 1009**2 or not all(map(math.isfinite, heights)):
        raise ValueError('Expected finite County E heights')
    # 16 m bins. Include a narrow fringe for road gravel beyond the caller's keep-out.
    bins = {}
    for box in exclusions:
        a, b, c, d = box
        if not all(map(math.isfinite, box)) or a > c or b > d:
            raise ValueError(('Invalid County exclusion', box))
        for i in range(max(-126, math.floor((a-2)/16)), min(125, math.floor((c+2)/16))+1):
            for j in range(max(-126, math.floor((b-2)/16)), min(125, math.floor((d+2)/16))+1):
                bins.setdefault((i, j), []).append(box)

    fields = Random(47031986)
    fine, broad = _cover_field(fields, 27), _cover_field(fields, 93)
    # Scale range and minimum base radius at unit scale. One shared pruning pass for all species.
    sizes = {'creosote': (.55, 1.25, .83), 'yucca': (.72, 1.30, .55), 'grass': (.6, 1.2, .28),
             'juniper': (.55, 1.12, 1.45), 'talus': (.45, 1.15, 1.30), 'pebble': (.08, .22, .5)}
    occupied = {}
    # 32 x 32 independent 126 m tiles. Draw a fixed number of variates per trial, even
    # under a changed road. An edit must not reseed a different valley or move a distant plant.
    for tile in range(1024):
        x0, y0 = (tile%32-16)*126, (tile//32-16)*126
        if any(a <= x0 and b <= y0 and c >= x0+126 and d >= y0+126
               for a,b,c,d in bins.get((x0//16, y0//16), ())):
            continue
        draw = Random(470000+tile).random
        for _ in range(260):
            x, y = x0+126*draw(), y0+126*draw()
            chance, pick, yaw, size, depth = draw(), draw(), draw()*360-180, draw(), draw()
            if max(abs(x), abs(y)) >= 2002:
                continue
            blocked = fringe = False
            for a,b,c,d in bins.get((math.floor(x/16), math.floor(y/16)), ()):
                if a <= x <= c and b <= y <= d:
                    blocked = True
                    break
                # AABBs have no roles. Only small padded segment-sized boxes suggest a verge.
                if 8 <= min(c-a,d-b) and max(c-a,d-b) <= 28 and a-2 <= x <= c+2 and b-2 <= y <= d+2:
                    fringe = True
            if blocked:
                continue
            z, slope, wash = _cover_surface(heights, x, y)
            if slope > 35:
                continue
            patch = .58*fine(x,y)+.42*broad(x,y)
            if fringe and slope <= 20 and pick < .65:
                kind = 'pebble'
            else:
                if chance >= .56 + 1.45*(patch-.5) + .19*wash:
                    continue
                weights = (('creosote', .46-.18*wash if slope <= 16 else 0),
                           ('yucca', .135 if slope <= 15 else 0),
                           ('grass', .20+.31*wash if slope <= 20 else 0),
                           ('juniper', .12+.22*wash+.004*slope if 6 <= slope <= 34 else 0),
                           ('talus', .09+.009*slope if 10 <= slope <= 35 else 0),
                           ('pebble', .23*wash if slope <= 20 else 0))
                pick *= max(1., sum(w for _,w in weights))
                for kind, weight in weights:
                    pick -= weight
                    if pick < 0:
                        break
                else:
                    continue
            lo, hi, radius = sizes[kind]
            scale = lo+(hi-lo)*size
            radius *= scale
            ix, iy = math.floor(x/4), math.floor(y/4)
            if any((x-u)**2+(y-v)**2 < (radius+r)**2
                   for i in range(ix-1, ix+2) for j in range(iy-1, iy+2)
                   for u,v,r in occupied.get((i,j), ())):
                continue
            occupied.setdefault((ix,iy), []).append((x,y,radius))
            sink = .08+.07*depth if kind == 'talus' else .03 if kind == 'pebble' else .03+.05*depth
            yield kind, x, y, z-sink, yaw, scale
