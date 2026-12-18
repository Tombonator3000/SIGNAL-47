"""Select one plant by its pivot, without allocating hit proxies for a whole slope.

Select just the Nature actor in the Outliner. In the active perspective viewport,
aim at the base of ONE nearby plant. Execute this script and check the gizmo and
unlocked Details panel before moving. Clicking a mesh may reselect its owner.
This is a geometric query, not a visibility trace. Nothing is moved or saved.
"""
import math
from pathlib import Path
import runpy


def _xyz(v):
    p = (v.x, v.y, v.z)
    if not all(map(math.isfinite, p)):
        raise RuntimeError("Invalid viewport or instance position.")
    return p


def _pick(component, start, forward):
    origin, direction = _xyz(start), _xyz(forward)
    if abs(math.hypot(*direction) - 1) > .0001:
        raise RuntimeError("Invalid view direction.")
    # World centimetres. HISM's broad phase tests bounds, not the actual pivot.
    indices = component.get_instances_overlapping_sphere(start, 1510., True)
    count = component.get_instance_count()
    if len(indices) > 2048:
        raise RuntimeError("Too many nearby instances. Use a less crowded view.")
    hits = []
    for index in indices:
        if not 0 <= index < count:
            raise RuntimeError("Stale instance index. Wait for the tree to rebuild.")
        p = _xyz(component.get_instance_transform(index, True).translation)
        delta = tuple(a-b for a, b in zip(p, origin))
        depth = sum(a*b for a, b in zip(delta, direction))
        lateral = math.hypot(*(a-depth*b for a, b in zip(delta, direction)))
        if 40 <= depth <= 1500 and lateral <= min(35., .04 * depth):
            hits.append((index, p))
    if len(hits) != 1:
        raise RuntimeError(f"Found {len(hits)} pivots. Aim at one plant base within 15 m.")
    return hits[0]


def focus(u):
    cmd = u.SystemLibrary.get_command_line().lower()
    if "-run=" in cmd or "-game" in cmd or "commandlet" in cmd:
        raise RuntimeError("Use a full interactive level editor.")
    if not u.SystemLibrary.get_console_variable_int_value("TypedElements.EnableSMInstanceElements"):
        raise RuntimeError("Static mesh instance selection is disabled.")
    level = u.get_editor_subsystem(u.LevelEditorSubsystem)
    key = level.get_active_viewport_config_key()
    if str(key) in ("", "None"):
        raise RuntimeError("Activate the level viewport first.")
    view = level.get_level_viewport_camera_info(key)
    selected = u.get_editor_subsystem(u.EditorActorSubsystem).get_selected_level_actors()
    if not view or len(selected) != 1:
        raise RuntimeError("Use a perspective viewport and select one Nature group.")
    actor = selected[0]
    tool = Path(__file__).resolve().with_name("viewport_instances.py")
    component = runpy.run_path(str(tool))["_nature"](actor)
    if actor.is_hidden_ed() or not component.get_editor_property("visible"):
        raise RuntimeError("Unhide the group first.")
    location, rotation = view
    index, pivot = _pick(component, location, u.MathLibrary.get_forward_vector(rotation))
    tools = u.S47WorldEditorTools
    error = tools.focus_nature_instance(component, index, u.Vector(*pivot))
    if error or not tools.is_nature_instance_selected(component, index):
        raise RuntimeError(error or "Lost the direct instance selection. Do not move the group.")
    u.log(f"Selected {actor.get_actor_label()}[{index}] at {pivot} cm. Check the gizmo before moving.")
    return index


if __name__ == "__main__":
    import unreal
    focus(unreal)
