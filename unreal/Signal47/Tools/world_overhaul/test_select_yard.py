"""Group validation only. Real locks, selection and save/reload require Unreal Editor."""
import math
from types import SimpleNamespace as NS
import unittest

import select_yard as tool


class Mesh(NS):
    pass


def fixture(offset):
    world = NS(get_path_name=lambda: tool.WORLD)
    level = NS(get_outer=lambda: world)

    def part(guid, role, origin):
        light = role == "Light"
        x, y, z = (coord + offset * along for coord, along in zip(origin, tool.AXIS))
        angles = NS(pitch=-23.3157739068 if light else 0., yaw=83.1245064584, roll=0.)
        pose = NS(rotation=NS(rotator=lambda: angles), translation=NS(x=x,y=y,z=z), scale3d=NS(x=1,y=1,z=1))
        props = dict(component_tags=[tool.LIGHT] if light else [], visible=True, hidden_in_game=False)
        component = (NS if light else Mesh)(
            get_owner=lambda: actor, get_attach_parent=lambda: None,
            get_class=lambda: NS(get_name=lambda: "SpotLightComponent"), get_world_transform=lambda: pose,
            static_mesh=NS(get_path_name=lambda: tool.MESHES[role]), get_collision_enabled=lambda: "NoCollision",
            get_editor_property=props.__getitem__)
        actor = NS(tags=[tool.SCOPE] + ([tool.LIGHT] if light else []), root_component=component,
                   static_mesh_component=component, locked=False, guid=guid,
                   get_actor_label=lambda: "S47FarmLightYard" + role + "_0", get_level=lambda: level,
                   get_editor_property=lambda k: NS(to_string=lambda: actor.guid) if k=="actor_guid" else False,
                   get_class=lambda: NS(get_name=lambda: "SpotLight" if light else "StaticMeshActor"),
                   get_attach_parent_actor=lambda: None, get_attached_actors=lambda: [], is_hidden_ed=lambda: False,
                   get_components_by_class=lambda cls: [component])
        return actor

    parts = [part(guid, *row) for guid, row in tool.PARTS.items()]
    chosen = [parts[0]]
    editor = NS(get_editor_world=lambda: world, get_game_world=lambda: None)
    actors = NS(get_all_level_actors=lambda: parts, get_selected_level_actors=lambda: list(chosen),
                set_selected_level_actors=lambda group: chosen.__setitem__(slice(None), group))
    u = NS(UnrealEditorSubsystem=editor, EditorActorSubsystem=actors, get_editor_subsystem=lambda s: s,
           EditorLevelUtils=NS(get_levels=lambda w: [level]), StaticMeshComponent=Mesh, MeshComponent=Mesh,
           LightComponent=NS, CollisionEnabled=NS(NO_COLLISION="NoCollision"), log=lambda text: None,
           S47WorldEditorTools=NS(can_move_in_editor=lambda actor: not actor.locked))
    return u, parts, chosen


class YardSelection(unittest.TestCase):
    def test_slide_from_each_part(self):
        for shift in (-15., -6.5, 0., .125, 10.):
            u, group, chosen = fixture(shift)
            for part in group:
                chosen[:] = [part]
                self.assertEqual(tool.select_yard(u), group)
                self.assertEqual(chosen, group)
                self.assertEqual(tool.select_yard(u), group)

    def test_reject_without_disturbing_selection(self):
        for change in (
            lambda a,b,c: b.pop(),
            lambda a,b,c: b.append(b[2]),
            lambda a,b,c: setattr(b[1], "guid", "bogus"),
            lambda a,b,c: b[2].tags.clear(),
            lambda a,b,c: b[2].root_component.get_editor_property("component_tags").clear(),
            lambda a,b,c: setattr(b[0], "locked", True),
            lambda a,b,c: setattr(b[1], "locked", True),
            lambda a,b,c: setattr(b[2], "locked", True),
            lambda a,b,c: setattr(a.UnrealEditorSubsystem, "get_game_world", lambda: True),
            lambda a,b,c: setattr(a.EditorLevelUtils, "get_levels", lambda w: []),
            lambda a,b,c: c.append(b[1]),
            lambda a,b,c: setattr(b[1].root_component.get_world_transform().translation, "x", math.nan),
            lambda a,b,c: setattr(b[1].root_component.get_world_transform().translation, "z", 334.),
            lambda a,b,c: setattr(b[1].root_component.get_world_transform().rotation.rotator(), "pitch", .012),
            lambda a,b,c: setattr(b[1].root_component.get_world_transform().scale3d, "z", .9),
            lambda a,b,c: setattr(b[1].root_component, "get_collision_enabled", lambda: "QueryOnly"),
            lambda a,b,c: setattr(b[1], "get_attach_parent_actor", lambda: b[0]),
            lambda a,b,c: setattr(a.EditorActorSubsystem, "set_selected_level_actors", lambda group: None),
        ):
            with self.subTest(line=change.__code__.co_firstlineno):
                u, group, chosen = fixture(0.)
                change(u, group, chosen)
                before = list(chosen)
                with self.assertRaises(RuntimeError):
                    tool.select_yard(u)
                self.assertEqual(before, chosen)
        for shift in (-15.001, 10.001):
            with self.assertRaises(RuntimeError):
                tool.select_yard(fixture(shift)[0])


if __name__ == "__main__":
    unittest.main()
