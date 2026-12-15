"""County E greyboxes. Pure geometry in UE metres, opt-in editor append, no save."""
from typing import NamedTuple

MAP = '/Game/Signal47/Maps/Caliche6B/Caliche_E'
PREFIX = 'S47County.Ranch.'
# The County 01 site is the centre of the gravel turnaround. Keep it open.
RANCH = (-1170., 335., 26.95)
FLOOR = .10  # finished floor above site datum, with buried footings below datum
WALL = .20
ROOF = .16


class Part(NamedTuple):
    key: str
    center: tuple[float, float, float]
    size: tuple[float, float, float]
    shape: str = 'Cube'


def shell(name, origin, size, north, south, *, divider=()):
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

    yield box('Footing', 0, 0, -.15, w, d, 0)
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


def append_ranch(u):
    """Append once to the persistent level. Refuse existing work, including partial sets."""
    import bake_sublevel as baker

    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    if not world or editor.get_game_world() or world.get_outermost().get_name() != MAP:
        raise RuntimeError('Open Caliche_E in the editor and stop Play')
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    for a in actors.get_all_level_actors():
        if any(str(s).casefold().startswith(PREFIX.casefold()) for s in [a.get_actor_label(), *a.tags]):
            raise RuntimeError('Ranch already present: ' + a.get_actor_label())
    parts = list(ranch_parts())
    meshes = {s: u.load_asset('/Engine/BasicShapes/'+s+'.'+s) for s in {p.shape for p in parts}}
    if not all(meshes.values()) or len({p.key.casefold() for p in parts}) != len(parts):
        raise RuntimeError('Missing basic shape or duplicate ranch key')

    created = []
    with u.ScopedEditorTransaction('Append County E ranch'):
        try:
            for part in parts:
                key = PREFIX + part.key
                location = u.Vector(*(v*100 for v in part.center))
                a = actors.spawn_actor_from_class(u.StaticMeshActor, location, u.Rotator())
                if not a:
                    raise RuntimeError('Spawn failed for ' + key)
                created.append(a)
                if a.get_level().get_outermost().get_name() != MAP:
                    raise RuntimeError('Select the persistent level of Caliche_E')
                c = a.static_mesh_component
                c.set_mobility(u.ComponentMobility.STATIC)
                c.set_static_mesh(meshes[part.shape])
                if c.static_mesh != meshes[part.shape]:
                    raise RuntimeError('Mesh assignment failed for ' + key)
                baker._apply_walker_collision(c, dict(VisibilityResponse='Block', CollisionEnabled='QueryOnly'))
                a.set_actor_scale3d(u.Vector(*part.size))
                a.set_actor_label(key)
                a.set_editor_property('tags', [u.Name(key)])
                a.set_folder_path('Caliche6B/Ranch/' + part.key.split('.')[0])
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
