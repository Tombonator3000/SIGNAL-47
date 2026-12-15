"""County E greyboxes. Pure geometry in UE metres, opt-in editor append, no save."""
import math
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
