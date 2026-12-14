"""Private selection check only. Open Caliche_Town alone, select one school part, then run.
A shared translation is a measurement, never clearance to save or use a moved school.
"""
import math

TOWN = '/Game/Signal47/Maps/Caliche_Town.Caliche_Town'
PREFIX = 'S47TownPart.school.'
MODEL = '/Game/Free/Town/caliche_school/StaticMeshes/caliche_school.caliche_school'
# GUID -> role, primitive, world XYZ in cm, scale. Model faces +90 degrees. Yard is unrotated.
PARTS = {
    '01A26A5356207583B081EDF47C421A55': ('Model', 'caliche_school', (804000.0, 224500.0, 792.9466903686524), (1.0, 1.0, 1.0)),
    '01A26C3F371C71DB9F4816A898826CC5': ('Yard_flagpole_002', 'Cylinder', (802300.0, 224500.0, 1472.9297828674316), (0.14, 0.14, 9.308147289276134)),
    '01A26C3F371D73BD9743892EEF95125C': ('Yard_path_003', 'Cube', (801400.0, 224500.0, 1042.1183844483762), (16.0, 1.5, 0.6761313360469927)),
    '01A26C3F371E73CE8D3EFB24584F9CF6': ('Yard_swings_004', 'Cylinder', (802800.0, 226400.0, 1207.6221466064453), (0.09, 0.09, 2.8039399719238336)),
    '01A26C3F371F7802A796173F0D32766D': ('Yard_swings_005', 'Cylinder', (802800.0, 227000.0, 1229.7959046602248), (0.09, 0.09, 2.803616686344151)),
    '01A26C3F371F770CB7F2A6AAFD6E150B': ('Yard_swings_006', 'Cube', (802800.0, 226700.0, 1366.6406339168543), (0.09, 6.2, 0.08999999999999986)),
    '01A26C3F37207CD28C7EC7459EE408B7': ('Yard_swings_007', 'Cube', (802800.0, 226580.00000000003, 1157.3557950973507), (0.5, 0.22, 0.05000000000000071)),
    '01A26C3F37207E3BBE8F6CBE2AC870B8': ('Yard_swings_008', 'Cube', (802800.0, 226560.0, 1251.1051254272456), (0.03, 0.03, 1.8499999999999996)),
    '01A26C3F37217FC88364D10AD6094EBB': ('Yard_swings_009', 'Cube', (802800.0, 226600.0, 1252.5844535827634), (0.03, 0.03, 1.8499999999999996)),
    '01A26C3F3721775E93BCB3E9B9B88089': ('Yard_swings_010', 'Cube', (802800.0, 226819.99999999997, 1166.2317640304564), (0.5, 0.22, 0.05000000000000071)),
    '01A26C3F37227008AF2E42D37A21093A': ('Yard_swings_011', 'Cube', (802800.0, 226800.0, 1259.981094360351), (0.03, 0.03, 1.8499999999999996)),
    '01A26C3F37227DB6AEE846441D3B35BB': ('Yard_swings_012', 'Cube', (802800.0, 226840.0, 1261.460422515869), (0.03, 0.03, 1.8499999999999996)),
    '01A26C3F37237E73A846E9A098F6A59B': ('Yard_fence_032', 'Cylinder', (802100.0, 227400.0, 1183.987684249878), (0.06, 0.06, 1.5521956005096555)),
    '01A26C3F3724725290C4AB4F687D2CAC': ('Yard_fence_033', 'Cylinder', (802400.0, 227400.0, 1181.949405670166), (0.06, 0.06, 1.5521956005096555)),
    '01A26C3F372477C0ADC8EA858754AC70': ('Yard_fence_034', 'Cylinder', (802700.0, 227400.0, 1180.0729084014893), (0.06, 0.06, 1.5521956005096573)),
    '01A26C3F37257053B17631F3881C569B': ('Yard_fence_035', 'Cylinder', (803000.0, 227400.0, 1178.4845438480377), (0.06, 0.06, 1.5529041986465586)),
    '01A26C3F37257BFAA2B34ECA81B282EA': ('Yard_fence_036', 'Cylinder', (803900.0, 227400.0, 1152.1482944488525), (0.06, 0.06, 1.5536127967834599)),
    '01A26C3F37267CC18C2A759A4621A5A4': ('Yard_fence_037', 'Cube', (802650.0, 227400.0, 1258.5472824096676), (11.0, 0.04, 0.03999999999999915)),
    '01A26C3F372672E5A7504080D1AD5251': ('Yard_fence_038', 'Cube', (803950.0, 227400.0, 1232.7706602096557), (5.0, 0.04, 0.03999999999999915)),
    '01A26C3F3727775BA8D5EF12D0D2E2F9': ('Yard_fence_039', 'Cylinder', (804200.0, 226200.0, 1112.4793434143066), (0.06, 0.06, 1.5530900650024506)),
    '01A26C3F37277B898A9BA863F2B2E414': ('Yard_fence_040', 'Cylinder', (804200.0, 227100.0, 1136.003999710083), (0.06, 0.06, 1.5530368900299205)),
    '01A26C3F3728769CB65E8E58FA3C3D26': ('Yard_fence_041', 'Cylinder', (804200.0, 227400.0, 1144.974136352539), (0.06, 0.06, 1.5530368900299205)),
    '01A26C3F37287FEE9B67FCEA9A078283': ('Yard_fence_042', 'Cube', (804200.0, 226350.0, 1194.2230562210082), (0.04, 3.0, 0.03999999999999915)),
    '01A26C3F37297690B9F5D47A7C200FFC': ('Yard_fence_043', 'Cube', (804200.0, 227150.0, 1219.5155651092527), (0.04, 5.0, 0.03999999999999915)),
    '01A26C3F3729735F8024608C307C4ED2': ('Yard_rack_050', 'Cylinder', (802450.0, 224050.0, 1044.8791885375974), (0.04, 0.04, 1.102327796936036)),
    '01A26C3F372A7D29A98157BF46E3A147': ('Yard_rack_051', 'Cylinder', (802450.0, 224100.0, 1046.4327478408811), (0.04, 0.04, 1.102327796936036)),
    '01A26C3F372A7C0F94D1ADB08C56EC00': ('Yard_rack_052', 'Cylinder', (802450.0, 224150.0, 1047.9863071441648), (0.04, 0.04, 1.102327796936036)),
    '01A26C3F372B7222BE97B57EA401FB21': ('Yard_rack_053', 'Cylinder', (802450.0, 224200.0, 1049.5398664474485), (0.04, 0.04, 1.102327796936036)),
    '01A26C3F372B7B60B235AED542536297': ('Yard_rack_054', 'Cylinder', (802450.0, 224250.0, 1051.0934257507322), (0.04, 0.04, 1.102327796936036)),
    '01A26C3F372C749F98B65AFE0FB21F33': ('Yard_rack_055', 'Cylinder', (802450.0, 224300.0, 1052.6469850540159), (0.04, 0.04, 1.102327796936036)),
    '01A26C3F372C73BC8B166F4F2EFA6066': ('Yard_rack_056', 'Cube', (802450.0, 224175.0, 1107.8565884590153), (0.04, 2.6, 0.03999999999999915)),
}


def require(ok, reason):
    if not ok:
        raise RuntimeError('School: ' + reason)


def offset(u, a, expected, level, use, allow_manual_height=False):
    role, mesh, base, scale = expected
    model = role == 'Model'
    # County can inspect a hand-seated yard part. Selection and terrain drafts
    # still require the full automatic layout, including the original height.
    actual = list(map(str, a.tags))
    manual = allow_manual_height and not model and actual == [PREFIX + role]
    tags = [PREFIX + role] if model or manual else [PREFIX + role, 'S47SiteAutoSeat']
    require(a.get_level() == level and a.get_class().get_name() == 'StaticMeshActor'
            and actual == tags, role + ': unexpected level, class or tags.')
    c = a.root_component
    path = MODEL if model else f'/Engine/BasicShapes/{mesh}.{mesh}'
    require(c and c == a.static_mesh_component and c.get_owner() == a
            and list(a.get_components_by_class(u.MeshComponent)) == [c]
            and not a.get_attach_parent_actor() and not a.get_attached_actors()
            and not c.get_attach_parent() and c.static_mesh and c.static_mesh.get_path_name() == path,
            role + ': expected one original, unattached mesh.')
    require(not a.is_hidden_ed() and not a.get_editor_property('is_editor_only_actor')
            and not a.get_editor_property('hidden') and a.get_actor_enable_collision()
            and not c.get_editor_property('is_editor_only') and c.get_editor_property('visible')
            and not c.get_editor_property('hidden_in_game')
            and c.get_editor_property('mobility') == (u.ComponentMobility.STATIC if model else u.ComponentMobility.MOVABLE)
            and c.get_collision_enabled() == u.CollisionEnabled.QUERY_ONLY
            and all(c.get_collision_response_to_channel(ch) == u.CollisionResponseType.ECR_BLOCK
                    for ch in (u.CollisionChannel.ECC_VISIBILITY, use)),
            role + ': visibility, mobility or collision differs from the school layout.')
    t = c.get_world_transform()
    p, q, s = t.translation, t.rotation, t.scale3d
    quat = (0., 0., math.sqrt(.5), math.sqrt(.5)) if model else (0., 0., 0., 1.)
    require(all(map(math.isfinite, (p.x, p.y, p.z, s.z))) and s.z > 0.
            and math.dist((s.x, s.y, scale[2] if manual else s.z), scale) < 1.e-6
            and any(math.dist((q.x, q.y, q.z, q.w), [sign*v for v in quat]) < 1.e-7 for sign in (1, -1)),
            role + ': keep the original rotation and scale and use finite coordinates.')
    return p.x-base[0], p.y-base[1], (0. if manual else p.z-base[2])


def layout(u, inventory, level, *, allow_manual_height=False):
    found, others = {}, []
    for a in inventory:
        gid = a.get_editor_property('actor_guid').to_string().upper()
        if gid in PARTS or any(str(t).casefold().startswith(PREFIX.casefold()) for t in a.tags):
            require(gid in PARTS and gid not in found, 'duplicate or unexpected school owner.')
            found[gid] = a
        elif a.get_level() == level:
            others.append(a)
    require(len(found) == 31 and found.keys() == PARTS.keys(), 'missing school or schoolyard part.')
    group = [found[k] for k in PARTS]
    use = next((getattr(u.CollisionChannel, k) for k in dir(u.CollisionChannel)
                if k.replace('_', '').upper() in ('ECCS47USE', 'ECCGAMETRACECHANNEL1')
                and getattr(u.CollisionChannel, k).value == 14), None)
    require(use is not None, 'S47Use channel is unavailable.')
    offsets = [offset(u, found[k], spec, level, use, allow_manual_height) for k, spec in PARTS.items()]
    require(all(math.dist(shift, offsets[0]) < 1.e-6 for shift in offsets),
            'inconsistent translation. Undo the partial move.')
    require(all(abs(dx) < 1.e-6 and abs(dz) < 1.e-6 and 0. <= dy <= 10. for dx, dy, dz in offsets),
            'only a common world Y shift of 0..10 cm is supported.')
    # Catch an untagged duplicate of the school or a coincident copy of a yard primitive.
    pivots = {}
    for a in group:
        c = a.root_component
        p = c.get_world_transform().translation
        pivots.setdefault(c.static_mesh.get_path_name(), []).append((p.x, p.y, p.z))
    for a in others:
        for c in a.get_components_by_class(u.StaticMeshComponent):
            if not c.static_mesh:
                continue
            path = c.static_mesh.get_path_name()
            if path in pivots:
                p = c.get_world_transform().translation
                require(path != MODEL and all(math.dist((p.x, p.y, p.z), xyz) > .001 for xyz in pivots[path]),
                        'another actor uses the school model or shares a yard pivot.')
    return group, offsets[0]


def select_school(u):
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    require(editor.get_game_world() is None and world and world.get_path_name() == TOWN,
            'stop Play and open Caliche_Town directly.')
    levels = u.EditorLevelUtils.get_levels(world)
    require(len(levels) == 1 and levels[0].get_outer() == world, 'unexpected sublevel.')
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    old = list(actors.get_selected_level_actors())
    group, shift = layout(u, actors.get_all_level_actors(), levels[0])
    require((len(old) == 1 and old[0] in group) or (len(old) == 31 and all(a in old for a in group)),
            'select a single school part or exactly the 31 school actors.')
    if len(old) == 1:
        for part in group:
            if not u.S47WorldEditorTools.can_move_in_editor(part):
                raise RuntimeError(f'Cannot move {part.get_actor_label()}. Check movement and selection locks, visibility and the current level.')
        try:
            actors.set_selected_level_actors(group)
            selected = list(actors.get_selected_level_actors())
            require(len(selected) == 31 and all(a in selected for a in group), 'check editor locks or filters.')
        except Exception:
            actors.set_selected_level_actors(old)
            require(list(actors.get_selected_level_actors()) == old, 'restore the prior selection manually.')
            raise
    u.log(f'School: 31 selected. Common world offset in cm {shift}. '
          'Inspection only. Walk plan and terrain are not approved for moves. Nothing saved.')
    return shift


if __name__ == '__main__':
    import unreal
    select_school(unreal)
