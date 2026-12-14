"""Open Caliche_Town directly. Running this file only selects the board or reception.
Python console: import runpy, unreal
radio = runpy.run_path(r'/absolute/path/to/select_radio.py')['select_radio']
radio(unreal, x=365, create=True)  # new marker only
radio(unreal, x=360)               # existing marker only, start from a clean map
Inspect in Details. Undo or save manually, then reopen and run again to check.
"""
from pathlib import Path
import runpy

MAP = '/Game/Signal47/Maps/Caliche_Town'
HOST = '01A26A022AD4713F9EF876482D1C8CB0'
ROLE = 'S47TownPart.radio.SM_TR_Radio_Interior_Reception'
TAG = 'S47Placement.RadioBoard'


def need(ok, why):
    if not ok:
        raise RuntimeError('1420 AM: ' + why)


def select_radio(u, *, x=None, create=False):
    need(type(create) is bool and (not create or x is not None), 'supply x for explicit creation')
    need(x is None or (type(x) in (int, float) and 355 <= x <= 365), 'local X must be 355..365 cm')
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    need(editor.get_game_world() is None and world and world.get_path_name() == MAP + '.Caliche_Town',
         'stop Play and open Caliche_Town directly')
    levels = u.EditorLevelUtils.get_levels(world)
    need(len(levels) == 1 and levels[0].get_outer() == world, 'unexpected sublevel')
    level = levels[0]
    ed = u.get_editor_subsystem(u.EditorActorSubsystem)
    fs = u.EditorLoadingAndSavingUtils
    lib = runpy.run_path(str(Path(__file__).resolve().with_name('town_extras.py')), run_name='radio_inventory')

    def inspect():
        actors = list(ed.get_all_level_actors())
        lib['audit'](u, actors)
        return {lib['guid'](a): a for a in actors}, lib['radio_board'](u, actors, level)

    actors, point = inspect()
    owner = actors.get(HOST)
    can_move = u.S47WorldEditorTools.can_move_in_editor
    need(owner and list(map(str, owner.tags)) == [ROLE] and owner.get_level() == level
         and owner.get_class() == u.StaticMeshActor.static_class() and can_move(owner),
         'expected unlocked Reception')
    need(not point or can_move(point), 'unlock RadioBoard')
    need(not create or point is None, 'already created, omit create=True to adjust')
    old = list(ed.get_selected_level_actors())

    def select(a):
        ed.set_selected_level_actors([a])
        need(list(ed.get_selected_level_actors()) == [a], 'check selection filters or groups')

    if x is None:
        try:
            select(point or owner)
        except BaseException:
            ed.set_selected_level_actors(old)
            raise
        u.log('1420 AM: ' + (f'RadioBoard X={point.root_component.get_relative_transform().translation.x} cm.'
              if point else 'Reception selected. Create explicitly with select_radio(unreal, x=360, create=True).'))
        return point

    need(point or create, 'no marker, use create=True explicitly')
    need(not fs.get_dirty_map_packages() and not fs.get_dirty_content_packages(), 'start with clean packages')
    origin = owner.root_component.get_world_transform().translation
    target = u.Vector(origin.x + x, origin.y - 667., origin.z + 150.)
    prev = point.root_component.get_relative_transform().translation if point else None
    with u.ScopedEditorTransaction('Position 1420 AM radio board'):
        try:
            if create:
                point = ed.spawn_actor_from_class(u.TargetPoint, target, u.Rotator())
                need(point and point not in actors.values() and point.get_level() == level, 'spawn failed')
                point.modify()
                point.root_component.modify()
                owner.root_component.modify()
                point.set_actor_label('1420 AM - Radio Board')
                point.set_folder_path(owner.get_folder_path())
                point.set_editor_property('tags', [u.Name(TAG)])
                point.set_actor_hidden_in_game(True)
                point.set_actor_enable_collision(False)
                keep = u.AttachmentRule.KEEP_WORLD
                need(point.attach_to_component(owner.root_component, u.Name('None'), keep, keep, keep, False),
                     'could not attach to Reception')
            else:
                point.modify()
                point.root_component.modify()
            point.root_component.set_editor_property('relative_location', u.Vector(x, -667., 150.))
            select(point)
            after, found = inspect()
            need(found == point and can_move(point) and len(after) == len(actors) + int(create)
                 and all(after.get(g) == a for g, a in actors.items()), 'inventory changed')
            pos = point.get_actor_transform().translation
            need(all(abs(getattr(pos, k) - getattr(target, k)) < 1e-7 for k in 'xyz'), 'wrong board location')
            need([p.get_name() for p in fs.get_dirty_map_packages()] == [MAP]
                 and not fs.get_dirty_content_packages(), 'unexpected dirty packages')
        except BaseException:
            try:
                if create and point and point not in actors.values():
                    need(ed.destroy_actor(point), 'cannot undo spawn, discard map changes')
                elif not create:
                    point.root_component.set_editor_property('relative_location', prev)
                need(inspect()[0] == actors, 'rollback failed, discard map changes')
            finally:
                ed.set_selected_level_actors(old)
            raise
    u.log(f'1420 AM: RadioBoard X={x} cm, Y=-667, Z=150. Check Details, undo or save Town manually.')
    return point


if __name__ == '__main__':
    import unreal
    select_radio(unreal)
