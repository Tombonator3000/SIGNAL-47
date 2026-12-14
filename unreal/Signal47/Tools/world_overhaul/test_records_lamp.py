"""Offline checks for the Records table lamp. No Unreal imports or map writes."""
from pathlib import Path
import runpy
from types import SimpleNamespace as N
import unittest


fixtures = runpy.run_path(str(Path(__file__).with_name('test_mount.py')))
api, transform = fixtures['api'], fixtures['transform']


class RecordsLamp(unittest.TestCase):
    def setUp(self):
        fixtures['Safelight'].setUp(self)
        desk, root, mount = self.a, self.r, self.c
        desk.actor_guid = N(to_string=lambda: '01A270739A8A78EC82B520C6B16DAD7B')
        desk.tags = ['S47SaroPart.records.workTable']
        desk.hidden = True
        root.world = transform(-365., 860., 0.)
        root.static_mesh = N(get_path_name=lambda: '/Game/RecordsRoom/SM_Rec_WorkTable.SM_Rec_WorkTable')
        root.get_children_components = lambda recursive: [c for c in self.components[1:] if c.parent == root]
        self.ue.ComponentMobility = N(MOVABLE='Movable')
        root.mobility = self.ue.ComponentMobility.MOVABLE
        mount.name, mount.component_tags = 'RecordsLampMount', ['S47Mount.RecordsLamp']
        self.position(58.)

    def position(self, x):
        self.c.local = transform(x, -25., 77.)
        self.c.world = transform(x - 365., 835., 77.)

    def check(self, **options):
        api['edit_mount'](self.ue, records_lamp=True, **options)
        return api['audit_records_lamp'](self.ue, self.actors)

    def test_preserve_adjustments(self):
        for x in (58., 62.125, 68.):
            self.position(x)
            for _ in range(2):
                self.assertIs(self.check(), self.c)
                self.assertEqual(self.c.local.translation.x, x)
                self.assertEqual(self.components, [self.r, self.c])

    def test_cord_limits_and_pose(self):
        for x in (57.999, 68.001, float('nan')):
            self.position(x)
            self.assertRaises(RuntimeError, self.check)
        self.position(60.)
        self.c.world.translation.x -= 1.
        self.assertRaises(RuntimeError, self.check)
        self.position(60.)
        self.c.local.rotation.z = .01
        self.assertRaises(RuntimeError, self.check)

    def test_identity_and_visibility(self):
        for item, key, bad in ((self.a, 'hidden', False), (self.a, 'actor_guid', N(to_string=lambda: '0'*32)),
                               (self.r, 'component_tags', self.c.component_tags), (self.c, 'name', 'Other'),
                               (self.c, 'parent', None), (self.c, 'hidden_in_game', True), (self.c, 'visible', False),
                               (self.c, 'absolute_location', True), (self.c, 'is_editor_only', True)):
            with self.subTest(field=key):
                old = getattr(item, key, False)
                setattr(item, key, bad)
                self.assertRaises(RuntimeError, self.check)
                setattr(item, key, old)
        self.assertIs(self.check(), self.c)

    def test_no_duplicates_or_combined_roles(self):
        for other in ('s03', 'safelight', 'reserve_film'):
            self.assertRaises(RuntimeError, self.check, **{other: True})
        self.actors.append(self.a)
        self.assertRaises(RuntimeError, self.check)
        self.actors.pop()
        self.components.append(self.c)
        self.assertRaises(RuntimeError, self.check)


if __name__ == '__main__':
    unittest.main()
