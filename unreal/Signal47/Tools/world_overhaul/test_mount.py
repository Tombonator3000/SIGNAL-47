"""Offline component identity and transform checks. No level writes."""
import runpy
from pathlib import Path
from types import SimpleNamespace as N
import unittest

api = runpy.run_path(str(Path(__file__).with_name('edit_mount.py')))


def transform(x=0., y=0., z=0.):
    return N(translation=N(x=x, y=y, z=z), rotation=N(x=0., y=0., z=0., w=1.), scale3d=N(x=1., y=1., z=1.))


class Object:
    def get_editor_property(self, name):
        return getattr(self, name, False)

    def get_name(self):
        return self.name

    def get_class(self):
        return N(get_name=lambda: self.kind)

    def get_attach_parent(self):
        return self.parent

    def get_owner(self):
        return self.owner

    def get_world_transform(self):
        return self.world


class Marker(unittest.TestCase):
    def setUp(self):
        self.ue = N(StaticMeshActor=Object, ActorComponent=Object, log=lambda s: None)
        a, r, c = self.a, self.r, self.c = Object(), Object(), Object()
        self.actors = [a]
        self.components = [r, c]
        a.tags, a.kind = [api['S03_HOST']], 'StaticMeshActor'
        a.actor_guid = N(to_string=lambda: api['S03_ID'])
        a.get_level = lambda: N(get_outer=lambda: N(get_name=lambda: 'SARO_Observatory'))
        a.get_attach_parent_actor = lambda: None
        a.get_components_by_class = lambda _: self.components
        a.root_component = a.static_mesh_component = r
        r.owner, r.parent, r.name, r.component_tags, r.world = a, None, 'Root', [], transform()
        r.static_mesh = N(get_path_name=lambda: '/Game/Signal47/Art/Saro1986/V2/SM_SaroV2_ExteriorArch.SM_SaroV2_ExteriorArch')
        c.name, c.kind, c.owner, c.parent = 'S03Assembly', 'SceneComponent', a, r
        c.component_tags, c.visible = ['S47Mount.S03'], True
        c.get_attach_socket_name = lambda: 'None'
        c.world, c.local = transform(950., -4200.), transform(950., -4200.)
        c.get_relative_transform = lambda: c.local

    def audit(self):
        return api['audit_s03'](self.ue, self.actors)

    def test_all_dish_limits(self):
        array = runpy.run_path(str(Path(__file__).with_name('array_mounts.py')))
        for dish in array['layout']():
            x, y, _ = array['origin'](dish)
            if dish['id'] == 'S-03':
                self.assertTrue(array['in_range'](dish, x, y+10))
                self.assertFalse(array['in_range'](dish, x+1, y))
                continue
            for sign in (-1, 1):
                self.assertTrue(array['in_range'](dish, x+50*sign, y-50*sign))
                self.assertFalse(array['in_range'](dish, x+51*sign, y))
                self.assertFalse(array['in_range'](dish, x, y+51*sign))

    def test_mixed_dishes_in_overview(self):
        import copy
        array = runpy.run_path(str(Path(__file__).with_name('array_mounts.py')))
        self.ue.SceneComponent = Object
        offset = (802400., -30000., 0.)
        self.r.world = transform(*offset)
        self.c.world = transform(offset[0]+950, offset[1]-4200)
        first = copy.copy(self.c)
        first.name, first.component_tags = 'S01Assembly', ['S47Mount.S01']
        first.get_relative_transform = lambda: transform(-4775, -6600)
        first.world = transform(offset[0]-4775, offset[1]-6600)
        self.components.append(first)

        def audit():
            return array['audit_array'](self.ue, self.actors, self.a, offset=offset)

        self.assertEqual(audit(), {'S-01': (-4775, -6600, 0), 'S-03': (950, -4200, 0)})
        self.components.append(copy.copy(first))
        with self.assertRaises(RuntimeError):
            audit()
        self.components.pop()
        self.r.static_mesh = None
        with self.assertRaises(RuntimeError):
            audit()

    def test_range(self):
        for y in (-4200., -4195., -4190.):
            self.c.local.translation.y = self.c.world.translation.y = y
            self.assertEqual(self.audit(), (950., y, 0.))
        self.components.pop()
        self.assertIsNone(self.audit())

    def test_world_limits(self):
        for y, offset in ((-4200., -.000005), (-4190., .000005)):
            self.r.world.translation.y = offset
            self.c.local.translation.y = y
            self.c.world.translation.y = y + offset
            with self.assertRaises(RuntimeError):
                self.audit()

    def test_reject(self):
        a, c = self.a, self.c
        for obj, key, value in [
            (c, 'component_tags', []), (c, 'name', 'Other'), (c, 'kind', 'AudioComponent'),
            (c, 'hidden_in_game', True), (c, 'absolute_rotation', True), (c, 'parent', None),
            (c.local.translation, 'y', -4189.), (c.world.translation, 'y', -4191.),
            (c.world.translation, 'x', float('nan')), (c.world.scale3d, 'z', 1.01),
            (a, 'tags', ['S47Mount.S03']), (a, 'actor_guid', N(to_string=lambda: 'F'*32)),
            (self.r.world.translation, 'z', 1.), (a, 'is_editor_only_actor', True),
        ]:
            with self.subTest(key=key):
                old = getattr(obj, key, False)
                setattr(obj, key, value)
                with self.assertRaises(RuntimeError):
                    self.audit()
                setattr(obj, key, old)
        self.components.append(c)
        with self.assertRaises(RuntimeError):
            self.audit()


class Safelight(unittest.TestCase):
    def setUp(self):
        Marker.setUp(self)
        a, r, c = self.a, self.r, self.c
        self.world = N(get_name=lambda: 'SARO_Observatory',
                       get_path_name=lambda: '/Game/Signal47/Maps/SARO_Observatory.SARO_Observatory')
        self.level = N(get_outer=lambda: self.world)
        a.tags = [api['SAFE_HOST']]
        a.actor_guid = N(to_string=lambda: '01A26B4CE17C70648DD4B39D7553106D')
        a.is_hidden_ed = lambda: False
        a.get_level = lambda: self.level
        r.visible = True
        r.static_mesh = N(get_path_name=lambda: '/Game/Signal47/Art/PhotoLab/SM_PhotoLab_UtilityDetail.SM_PhotoLab_UtilityDetail')
        c.name, c.component_tags = 'SafelightMount', ['S47Mount.Safelight']
        c.local, c.world = transform(1280., -205., 135.), transform(1280., -205., 135.)
        self.ue.CollisionEnabled = N(NO_COLLISION=0, QUERY_ONLY=1)
        a.get_actor_enable_collision = lambda: True
        r.get_collision_enabled = lambda: self.ue.CollisionEnabled.NO_COLLISION
        self.ue.SceneComponent = Object
        self.ue.UnrealEditorSubsystem = N(get_game_world=lambda: None, get_editor_world=lambda: self.world)
        self.ue.get_editor_subsystem = lambda kind: kind
        self.ue.EditorLevelUtils = N(get_levels=lambda _: [self.level])
        self.ue.EditorActorSubsystem = N(get_all_level_actors=lambda: self.actors, get_selected_level_actors=lambda: [a])

    def edit(self, **options):
        return api['edit_mount'](self.ue, safelight=True, **options)

    def audit(self):
        return api['audit_safelight'](self.ue, self.actors)

    def test_safelight_collision(self):
        for owner, mode in ((False, self.ue.CollisionEnabled.NO_COLLISION),
                            (True, self.ue.CollisionEnabled.QUERY_ONLY)):
            for exists in (True, False):
                with self.subTest(owner=owner, mode=mode, exists=exists):
                    self.a.get_actor_enable_collision = lambda: owner
                    self.r.get_collision_enabled = lambda: mode
                    self.components[:] = [self.r, self.c] if exists else [self.r]
                    before = self.components[:]
                    with self.assertRaisesRegex(RuntimeError, 'actor collision enabled'):
                        self.edit()
                    self.assertEqual(before, self.components)
                    if exists:
                        with self.assertRaisesRegex(RuntimeError, 'actor collision enabled'):
                            self.audit()

    def test_keep(self):
        for y in (-205., -208.125, -215.):
            self.c.local.translation.y = self.c.world.translation.y = y
            self.edit()
            self.assertEqual(self.audit(), (1280., y, 135.))
        self.assertIsNone(api['audit_s03'](self.ue, self.actors))
        for option in ('reserve_film', 's03'):
            with self.assertRaises(RuntimeError):
                self.edit(**{option: True})

    def test_absent_and_add(self):
        from contextlib import nullcontext
        self.components.pop()
        self.assertIsNone(self.audit())
        c = self.c
        c.name, c.component_tags, c.local, c.world = 'New', [], transform(), transform()

        def set_prop(key, value):
            if key == 'relative_location':
                c.world.translation = c.local.translation = value
            else:
                setattr(c, key, value)

        self.ue.ScopedEditorTransaction = lambda _: nullcontext()
        self.ue.AddNewSubobjectParams = lambda **kwargs: kwargs
        self.ue.SubobjectDataSubsystem = N(
            k2_gather_subobject_data_for_instance=lambda _: [1],
            add_new_subobject=lambda _: (self.components.append(c), ''),
            rename_subobject=lambda _, name: setattr(c, 'name', name) is None)
        self.ue.get_engine_subsystem = lambda kind: kind
        self.ue.Name, self.ue.Vector = str, lambda x, y, z: N(x=x, y=y, z=z)
        c.modify = self.a.modify = lambda: None
        c.set_editor_property = set_prop
        self.edit()
        self.edit()
        self.assertEqual(len(self.components), 2)
        self.assertEqual(self.audit(), (1280., -205., 135.))

    def test_invalid(self):
        c, a, r = self.c, self.a, self.r
        for obj, key, value in [
            (a, 'actor_guid', N(to_string=lambda: 'A'*32)), (a, 'is_editor_only_actor', True),
            (a, 'tags', [api['SAFE_HOST'], api['SAFE']]), (a, 'kind', 'Actor'),
            (a, 'get_attach_parent_actor', lambda: a), (r, 'static_mesh', None),
            (r, 'visible', False), (r.world.translation, 'y', .01), (c, 'parent', None),
            (c, 'owner', r), (c, 'visible', False), (c, 'hidden_in_game', True),
            (c, 'absolute_location', True), (c, 'is_editor_only', True),
            (c, 'get_attach_socket_name', lambda: 'Socket'), (c, 'kind', 'StaticMeshComponent'),
            (c, 'component_tags', []), (c, 'component_tags', [api['SAFE'], 'extra']),
            (c.local.translation, 'y', -215.000001), (c.world.translation, 'y', -204.999999),
            (c.world.translation, 'y', -206.), (c.world.translation, 'x', float('nan')),
            (c.local.translation, 'z', 136.), (c.world.scale3d, 'z', 1.01),
            (c.local.rotation, 'x', .01), (c.world.rotation, 'y', .01),
        ]:
            with self.subTest(key=key):
                old = getattr(obj, key, False)
                setattr(obj, key, value)
                with self.assertRaises(RuntimeError):
                    self.edit()
                setattr(obj, key, old)
        self.components.append(c)
        with self.assertRaises(RuntimeError):
            self.edit()
        self.components.pop()
        self.actors.append(N(tags=[], get_components_by_class=lambda _: [c]))
        with self.assertRaises(RuntimeError):
            self.edit()
        self.components.pop()
        with self.assertRaises(RuntimeError):
            self.edit()
        self.actors[-1] = N(tags=[api['SAFE_HOST']], get_components_by_class=lambda _: [])
        with self.assertRaises(RuntimeError):
            self.edit()


class Archive(unittest.TestCase):
    def setUp(self):
        Safelight.setUp(self)
        guid, tag, role, name, pos = api['MOUNTS']['SARO_Observatory']
        self.a.hidden = True
        self.a.tags, self.a.actor_guid = [tag], N(to_string=lambda: guid)
        self.r.static_mesh = N(get_path_name=lambda: '/Game/Signal47/Art/PhotoLab/SM_PhotoLab_ArchiveDetail.SM_PhotoLab_ArchiveDetail')
        self.c.name, self.c.component_tags = name, [role]
        self.c.local, self.c.world = transform(*pos), transform(*pos)
        f = self.f = Object()
        f.name, f.kind, f.owner, f.parent = 'ReserveFilmPickup', 'SceneComponent', self.a, self.r
        f.visible, f.component_tags = True, [api['FILM']]
        f.get_attach_socket_name = lambda: 'None'
        f.local, f.world = transform(1855., -250., 98.), transform(1855., -250., 98.)
        f.get_relative_transform = lambda: f.local
        self.components.append(f)

    def audit(self):
        return api['audit_archive'](self.ue, self.actors)

    def edit(self, film=False):
        api['edit_mount'](self.ue, reserve_film=film)

    def test_roles(self):
        for x, y in ((1845., -198.), (1855., -172.), (1865., -170.)):
            self.c.local = self.c.world = transform(x, y, 89.)
            self.edit()
            self.edit(True)
            self.assertEqual(self.audit(), {api['CAMERA']: (x, y, 89.), api['FILM']: (1855., -250., 98.)})
        for child in (self.c, self.f):
            self.components[:] = [self.r, child]
            self.assertEqual(list(self.audit()), child.component_tags)
        self.components[:] = [self.r]
        self.assertEqual(self.audit(), {})

    def test_reject(self):
        a, r, c, f = self.a, self.r, self.c, self.f
        for obj, key, value in [
            (a, 'hidden', False), (c, 'component_tags', []), (f, 'component_tags', []), (c, 'name', 'Other'),
            (c, 'visible', False), (c, 'hidden_in_game', True), (f, 'visible', False),
            (c, 'absolute_scale', True), (f, 'parent', c), (c, 'owner', r),
            (c, 'get_attach_socket_name', lambda: 'Socket'), (c, 'kind', 'AudioComponent'),
            (c.world.translation, 'x', 1854.), (c.local.translation, 'x', 1844.),
            (c.world.translation, 'y', -169.), (f.world.translation, 'y', -249.),
            (f.local.translation, 'z', 99.), (c.world.rotation, 'y', .01),
            (c.world.scale3d, 'x', .9), (c.world.translation, 'z', float('nan')),
            (a, 'get_actor_enable_collision', lambda: False), (r, 'get_collision_enabled', lambda: 1),
            (a, 'actor_guid', N(to_string=lambda: 'A'*32)), (a, 'tags', ['wrong']),
            (r, 'static_mesh', None), (r, 'visible', False), (r.world.translation, 'x', .01),
            (self.world, 'get_path_name', lambda: '/Game/Other.SARO_Observatory'),
        ]:
            with self.subTest(key=key):
                old = getattr(obj, key, False)
                setattr(obj, key, value)
                with self.assertRaises(RuntimeError):
                    self.audit()
                with self.assertRaises(RuntimeError):
                    self.edit(obj == c)
                setattr(obj, key, old)

    def test_add(self):
        from contextlib import nullcontext
        self.components[:] = [self.r]
        self.ue.ScopedEditorTransaction = lambda _: nullcontext()
        self.ue.AddNewSubobjectParams = lambda **kwargs: kwargs
        self.ue.get_engine_subsystem = lambda kind: kind
        self.ue.Name, self.ue.Vector = str, lambda x, y, z: N(x=x, y=y, z=z)
        self.a.modify = lambda: None
        for film, child in ((False, self.c), (True, self.f)):
            child.name, child.component_tags, child.local, child.world = 'New', [], transform(), transform()
            child.modify = lambda: None

            def set_prop(key, value, c=child):
                if key == 'relative_location':
                    c.world.translation = c.local.translation = value
                else:
                    setattr(c, key, value)

            child.set_editor_property = set_prop
            self.ue.SubobjectDataSubsystem = N(
                k2_gather_subobject_data_for_instance=lambda _: [1],
                add_new_subobject=lambda _, c=child: (self.components.append(c), ''),
                rename_subobject=lambda _, name, c=child: setattr(c, 'name', name) is None)
            self.edit(film)
            self.edit(film)
        self.assertEqual(self.audit(), {api['CAMERA']: (1855., -190., 89.), api['FILM']: (1855., -235., 98.)})
        self.assertEqual(len(self.components), 3)

    def test_other_owners(self):
        other = N(tags=[], get_components_by_class=lambda _: [self.c])
        self.actors.append(other)
        for present in (True, False):
            if not present:
                self.components.remove(self.c)
            with self.assertRaises(RuntimeError):
                self.audit()
            with self.assertRaises(RuntimeError):
                self.edit(True)
        self.actors.pop()
        self.components.append(self.f)
        with self.assertRaises(RuntimeError):
            self.audit()
        self.components.pop()
        self.actors.append(N(tags=[api['CAMERA']], get_components_by_class=lambda _: []))
        with self.assertRaises(RuntimeError):
            self.audit()


if __name__ == '__main__':
    unittest.main()
