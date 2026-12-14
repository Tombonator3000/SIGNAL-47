"""Check optional station light groups against the actual town plan without starting UE."""
from pathlib import Path
from types import SimpleNamespace as N
import runpy
import unittest

fixtures = runpy.run_path(str(Path(__file__).with_name('test_mount.py')))
station = runpy.run_path(str(Path(__file__).with_name('select_station.py')))
Object, transform = fixtures['Object'], fixtures['transform']


class LampGroup(unittest.TestCase):
    def setUp(self):
        self.ue = N(S47StationLampMount=Object)
        self.parts = {}
        for key, points in station['lamp_plan']().items():
            owner = self.parts[key] = Object()
            owner.root_component = Object()
            owner.lamps = []
            owner.get_components_by_class = lambda cls, a=owner: a.lamps
            for i, pos in enumerate(points):
                c = Object()
                c.name = f'StationLamp{i:02}'
                c.component_tags = [f'S47Lamp.{key}.{i:02}']
                c.owner, c.parent = owner, owner.root_component
                c.get_attach_socket_name = lambda: 'None'
                c.relative = transform(*pos)
                c.get_relative_transform = lambda c=c: c.relative
                c.brightness_scale = 1.
                owner.lamps.append(c)
        self.tubes = self.parts['gasInsideTubes'].lamps

    def audit(self):
        return station['audit_lamps'](self.ue, self.parts)

    def test_optional_groups(self):
        self.assertEqual(len(self.audit()), 18)
        self.tubes.clear()
        self.assertEqual(len(self.audit()), 6)
        for owner in self.parts.values():
            owner.lamps.clear()
        self.assertFalse(self.audit())

    def test_partial_or_duplicate(self):
        last = self.tubes.pop()
        self.assertRaises(RuntimeError, self.audit)
        self.tubes.append(self.tubes[0])
        self.assertRaises(RuntimeError, self.audit)
        self.tubes[-1] = last
        last.component_tags = ['S47Lamp.gasSignFaces.00']
        self.assertRaises(RuntimeError, self.audit)

    def test_limits_and_room(self):
        c = self.tubes[0]
        c.relative.translation.z += 12
        self.assertRaisesRegex(RuntimeError, 'shop boundary', self.audit)
        c.relative.translation.z -= 12
        c.relative.translation.x += 50
        c.brightness_scale = 0
        self.assertEqual(self.audit()['gasInsideTubes',0][-1], 0)
        c.relative.translation.y += 1
        self.assertRaises(RuntimeError, self.audit)

    def test_invalid_properties(self):
        c = self.tubes[0]
        for field, bad in [('brightness_scale', float('nan')), ('brightness_scale', 2.01),
                           ('is_editor_only', True), ('absolute_location', True), ('parent', Object())]:
            with self.subTest(field=field):
                old = c.get_editor_property(field)
                setattr(c, field, bad)
                self.assertRaises(RuntimeError, self.audit)
                setattr(c, field, old)


if __name__ == '__main__':
    unittest.main()
