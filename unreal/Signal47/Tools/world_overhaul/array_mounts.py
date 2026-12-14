"""Optional SARO dish origins. Only edit the original arch in its own source level."""
import json
import re
import runpy
from pathlib import Path

HERE = Path(__file__).resolve().parent
MOUNT = runpy.run_path(str(HERE/'edit_mount.py'))
require, xyz, aligned = (MOUNT[k] for k in ('require', 'xyz', 'aligned'))


def layout():
    dishes = json.loads((HERE.parents[1]/'Content/WebData/manifest.json').read_text())['dishes']
    require(len(dishes) == 27 and {d['id'] for d in dishes} == {f'S-{n:02}' for n in range(1, 28)},
            'expected S-01 through S-27.')
    return dishes


def origin(d):
    return (100*d['x'], 100*d['z'], 0.)


def in_range(d, x, y):
    if d['id'] == 'S-03':
        return abs(x-950.) < .00001 and -4200. <= y <= -4190.
    bx, by, _ = origin(d)
    return abs(x-bx) <= 50. and abs(y-by) <= 50.


def audit_array(u, actors, host, *, offset=(0., 0., 0.)):
    """Return only authored mounts, in SARO cm. Overview uses the streamed level offset."""
    root = host.root_component
    MOUNT['verify_s03_root'](u, host, offset)
    if not any(offset):
        MOUNT['audit_s03'](u, actors)
    dishes = {d['id'].replace('-', ''): d for d in layout()}
    found = {}
    tag = MOUNT['S03_HOST']
    require([a for a in actors if any(str(t).casefold() == tag.casefold() for t in a.tags)] == [host]
            and list(map(str, host.tags)) == [tag] and root == host.static_mesh_component
            and host.get_editor_property('actor_guid').to_string().upper() == MOUNT['S03_ID']
            and not host.get_attach_parent_actor() and not host.get_editor_property('is_editor_only_actor'),
            'expected the original SARO exterior arch.')
    for a in actors:
        require(not any(re.match(r'S47Mount\.S\d', str(t), re.I) for t in a.tags),
                'put dish tags on scene components only.')
        for c in a.get_components_by_class(u.ActorComponent):
            tags = list(map(str, c.get_editor_property('component_tags')))
            name = c.get_name()
            if not (a == host and c != root and isinstance(c, u.SceneComponent)
                    or re.fullmatch(r'S\d+Assembly', name, re.I)
                    or any(re.match(r'S47Mount\.S\d', t, re.I) for t in tags)):
                continue
            code = name.removesuffix('Assembly')
            require(a == host and code in dishes and name == code+'Assembly'
                    and tags == ['S47Mount.'+code] and c.get_class().get_name() == 'SceneComponent'
                    and c.get_owner() == host and c.get_attach_parent() == root
                    and str(c.get_attach_socket_name()) == 'None' and c.get_editor_property('visible')
                    and not any(c.get_editor_property(k) for k in (
                        'is_editor_only', 'hidden_in_game', 'absolute_location', 'absolute_rotation', 'absolute_scale')),
                    'unexpected array component, parent or tag: '+name)
            dish = dishes[code]
            key = dish['id']
            t = c.get_relative_transform()
            point = x, y, z = xyz(t.translation)
            require(key not in found, 'duplicate '+name)
            require(in_range(dish, x, y) and abs(z) < .00001 and aligned(t, point)
                    and aligned(c.get_world_transform(), tuple(a+b for a,b in zip(offset, point))),
                    f'{name}: check relative location near {origin(dish)}, zero rotation and unit scale.')
            found[key] = point
    return found


def add_missing(u, actors, host, *, s03=False):
    """Called after the source-level and selected-owner checks. One Undo for the whole batch."""
    require(list(actors.get_selected_level_actors()) == [host], 'select only the SARO exterior arch.')
    before = audit_array(u, actors.get_all_level_actors(), host)
    missing = {d['id']: origin(d) for d in layout()
               if (d['id'] == 'S-03') == s03 and d['id'] not in before}
    if not missing:
        return 0
    subsystem = u.get_engine_subsystem(u.SubobjectDataSubsystem)
    handles = subsystem.k2_gather_subobject_data_for_instance(host)
    require(handles, 'no instance handle.')
    params = u.AddNewSubobjectParams(parent_handle=handles[0], new_class=u.SceneComponent, blueprint_context=None)

    def components():
        return list(host.get_components_by_class(u.ActorComponent))

    original = components()
    with u.ScopedEditorTransaction('Add SARO dish mounts'):
        try:
            host.modify()
            for key, point in missing.items():
                code = key.replace('-', '')
                previous = components()
                handle, error = subsystem.add_new_subobject(params)
                require(not str(error), str(error))
                child, = [c for c in components() if c not in previous]
                require(child.get_attach_parent() == host.root_component
                        and subsystem.rename_subobject(handle, code+'Assembly'), 'cannot attach or name '+code)
                child.modify()
                child.set_editor_property('component_tags', [u.Name('S47Mount.'+code)])
                child.set_editor_property('relative_location', u.Vector(*point))
            require(audit_array(u, actors.get_all_level_actors(), host) == {**before, **missing},
                    'unexpected array change.')
        except Exception:
            # Re-gather after rename. Remove only components added by this transaction.
            context = subsystem.k2_gather_subobject_data_for_instance(host)[0]
            added = [subsystem.find_handle_for_object(context, c) for c in components() if c not in original]
            if added:
                subsystem.k2_delete_subobjects_from_instance(context, added)
            require(len(components()) == len(original) and all(c in components() for c in original)
                    and audit_array(u, actors.get_all_level_actors(), host) == before,
                    'incomplete rollback. Undo the mount operation before saving.')
            raise
    return len(missing)
