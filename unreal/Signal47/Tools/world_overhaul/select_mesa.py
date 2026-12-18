"""Select Mesa's existing Town owners for inspection. Never save, move or infer ownership by proximity."""
from pathlib import Path
import hashlib
import math
import runpy

TOWN = '/Game/Signal47/Maps/Caliche_Town.Caliche_Town'
PREFIX = 'S47TownPart.diner.'
ANCHORS = {'S47Anchor.town.' + role + '.diner_window' for role in ('seat', 'stage')}
# Original GUID + role pairs. A verified replacement takes the retired owner's one slot.
ROSTER = '63237e4107d811d9766cb293632249290064d552fe96b7b86b94a1bbb88eb3f9'


def require(ok, reason):
    if not ok:
        raise RuntimeError('Mesa inspection: ' + reason)


def group(u, rows, level):
    inventory = runpy.run_path(str(Path(__file__).with_name('town_extras.py')))
    swapped, count = inventory['audit'](u, rows, mesa_trial=True)
    parts, retired, decor = roster(rows, level, inventory)
    require(len(retired) == swapped and len(decor) == count, 'incomplete inventory')
    return parts, retired, decor


def roster(rows, level, inventory):
    parts, retired, decor, identities, fixed = [], [], [], [], []
    for a in rows:
        require(a.get_level() == level, 'unexpected level')
        tags = inventory['tags'](a)
        if inventory['marked'](a):
            decor.append(a)
            continue
        if any(t.startswith(inventory['RETIRED']) for t in tags):
            retired.append(a)
            continue
        keys = [t for t in tags if t.lower().startswith(PREFIX.lower()) or t.lower() in
                ('s47anchor.town.seat.diner_window', 's47anchor.town.stage.diner_window')]
        if not keys:
            continue
        require(len(keys) == 1 and not a.get_attach_parent_actor() and not a.get_attached_actors(),
                'ambiguous or attached part')
        role = keys[0]
        kind = 'StaticMeshActor'
        if role in ANCHORS:
            kind = 'TargetPoint'
        elif role.startswith(PREFIX + 'SM_MesaV2_'):
            kind = 'S47OptionalMeshPart'
            fixed.append(a)
        require(a.get_class().get_name() == kind, 'wrong owner for ' + role)
        guid = inventory['GUID'] if role == inventory['ROLE'] else inventory['guid'](a)
        identities.append(guid + ' ' + role)
        parts.append(a)
    require(len(parts) == 216 and len(fixed) == 7 and
            hashlib.sha256('\n'.join(sorted(identities)).encode()).hexdigest() == ROSTER,
            'missing, duplicate or reassigned owner')
    origin = fixed[0].get_actor_transform().translation
    for owner in fixed:
        t = owner.get_actor_transform()
        p, q, s = t.translation, t.rotation, t.scale3d
        require(math.dist((p.x,p.y,p.z), (origin.x,origin.y,origin.z)) < .001 and
                math.dist((q.x,q.y,q.z,abs(q.w),s.x,s.y,s.z), (0,0,0,1,1,1,1)) < .000001,
                'the seven fixed pieces must share their pivot and original axes')
    return parts, retired, decor


def select_mesa(u):
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    require(editor.get_game_world() is None and world and world.get_path_name() == TOWN,
            'stop Play and open Caliche_Town directly')
    levels = u.EditorLevelUtils.get_levels(world)
    require(len(levels) == 1 and levels[0].get_outer() == world, 'unexpected sublevel')
    ed = u.get_editor_subsystem(u.EditorActorSubsystem)
    old = list(ed.get_selected_level_actors())
    if len(old) == 216:
        try:
            pad = runpy.run_path(str(Path(__file__).resolve().parents[1]/'freeformterrain/mesa_pad.py'))
            result = pad['preview'](u, globals())
        except Exception as exc:
            u.log_error('Mesa preflight failed. Keep the map unsaved and inspect your selection. ' + str(exc))
            raise
        u.log('Mesa preflight. ' + result + ' No save or terrain approval.')
        return
    parts, retired, decor = group(u, list(ed.get_all_level_actors()), levels[0])
    require(old and (len(old) == 1 or len(old) == len(parts) and all(a in old for a in parts)) and all(a in parts for a in old),
            'select one active diner part or the complete set')
    if len(old) == 1:
        for part in parts:
            if not u.S47WorldEditorTools.can_move_in_editor(part):
                raise RuntimeError(f'Cannot move {part.get_actor_label()}. Check movement and selection locks, visibility and the current level.')
        try:
            ed.set_selected_level_actors(parts)
            current = list(ed.get_selected_level_actors())
            require(len(current) == len(parts) and all(a in current for a in parts), 'check editor locks or filters')
        except Exception:
            ed.set_selected_level_actors(old)
            require(list(ed.get_selected_level_actors()) == old, 'restore your selection manually')
            raise
    u.log('Mesa inspection only. 7 fixed parts, 207 props and 2 event anchors selected. '
          f'Excluded {len(retired)} retired and {len(decor)} independent Town decorations. '
          'Private trial only. Run select_mesa.py again with all 216 selected before saving.')


if __name__ == '__main__':
    import unreal
    select_mesa(unreal)
