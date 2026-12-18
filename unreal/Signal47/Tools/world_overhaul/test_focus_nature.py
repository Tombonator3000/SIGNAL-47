"""CPU tests only. The Unreal selection interface requires a live editor."""
import unittest
from types import SimpleNamespace as NS
from unittest.mock import Mock
import focus_nature as tool


def v(x, y=0., z=0.):
    return NS(x=x, y=y, z=z)


class FocusTests(unittest.TestCase):
    def pick(self, points, ids=None):
        group = Mock()
        group.get_instance_count.return_value = 151596
        group.get_instances_overlapping_sphere.return_value = list(points) if ids is None else ids
        group.get_instance_transform.side_effect = lambda i, world: NS(translation=points[i]) if world else None
        result = tool._pick(group, v(751327.795, 176000., 2922.), v(0, 1.))
        group.get_instances_overlapping_sphere.assert_called_once()
        group.update_instance_transform.assert_not_called()
        group.set_editor_property.assert_not_called()
        return result

    def test_dense_world(self):
        p = v(751327.79541, 176447.998047, 2922.339821)
        result = self.pick({85591:p, 90:v(p.x, 175990., p.z), 875:v(p.x+21, p.y, p.z)})
        self.assertEqual(result, (85591, (p.x, p.y, p.z)))

    def test_bad_picks(self):
        p = v(751327.795, 176400., 2922.)
        for data, ids in (({}, None), ({1:p, 2:p}, None), ({3:p, 4:v(p.x, p.y+10, p.z)}, None),
                          ({1:v(p.x, 178000., p.z)}, None), ({1:v(float("nan"))}, None),
                          ({}, [-1]), ({}, [151596]), ({}, range(2049))):
            with self.subTest(ids=ids), self.assertRaises(RuntimeError):
                self.pick(data, ids)

    def test_native_selection(self):
        from unittest.mock import patch
        for error, direct in (("locked", False), ("", False), ("", True)):
            with self.subTest(error=error, direct=direct):
                u, levels, actors, actor, component = (Mock() for _ in range(5))
                u.SystemLibrary.get_command_line.return_value = "-editor"
                u.get_editor_subsystem.side_effect = [levels, actors]
                levels.get_level_viewport_camera_info.return_value = (v(0), Mock())
                actors.get_selected_level_actors.return_value = [actor]
                actor.is_hidden_ed.return_value = False
                component.get_instances_overlapping_sphere.return_value = [85591]
                component.get_instance_count.return_value = 151596
                component.get_instance_transform.return_value = NS(translation=v(200))
                u.MathLibrary.get_forward_vector.return_value = v(1)
                u.Vector.side_effect = v
                bridge = u.S47WorldEditorTools
                bridge.focus_nature_instance.return_value = error
                bridge.is_nature_instance_selected.return_value = direct
                with patch.object(tool.runpy, "run_path", return_value={"_nature":lambda a: component}):
                    if direct:
                        self.assertEqual(tool.focus(u), 85591)
                    else:
                        with self.assertRaises(RuntimeError):
                            tool.focus(u)
                        u.log.assert_not_called()
                bridge.focus_nature_instance.assert_called_once_with(component, 85591, v(200))
                if not error:
                    bridge.is_nature_instance_selected.assert_called_once_with(component, 85591)
                component.update_instance_transform.assert_not_called()
                component.set_editor_property.assert_not_called()

    def test_no_ui(self):
        for cmd in ("-RUN=pythonscript", "-game", "MyCommandlet"):
            u = Mock()
            u.SystemLibrary.get_command_line.return_value = cmd
            with self.assertRaises(RuntimeError):
                tool.focus(u)
            u.get_editor_subsystem.assert_not_called()


if __name__ == "__main__":
    unittest.main()
