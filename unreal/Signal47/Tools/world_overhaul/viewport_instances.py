"""Unreal Editor: open Caliche_TerrainRoads alone, select one Nature group
in the Outliner, run this file with Execute Python Script and deselect.
Click a plant in the viewport, move, rotate or scale as usual. Save manually.
Run again on the same actor to switch back to group selection.
"""
import unreal


def _nature(actor):
    editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    # The Python commandlet has GEditor but no GUnrealEd. IsInPlayInEditor()
    # dereferences the latter. Use the actual PIE world context instead.
    if editor.get_game_world() is not None:
        raise RuntimeError("Stop Play or Simulate first.")
    if not isinstance(actor, unreal.TargetPoint) or not world:
        raise RuntimeError("Select a baked Nature group in the Outliner.")
    level = actor.get_level()
    if (level.get_outer() != world or list(unreal.EditorLevelUtils.get_levels(world)) != [level]
            or world.get_path_name() != "/Game/Signal47/Maps/Caliche_TerrainRoads.Caliche_TerrainRoads"):
        raise RuntimeError("Open Caliche_TerrainRoads by itself before editing instances.")
    if (str(actor.get_folder_path()) != "Baked/TerrainRoads/Nature"
            or list(map(str, actor.tags)) != ["S47Scope.SharedLandscape"]):
        raise RuntimeError("Only Nature groups are supported. Leave road and cable groups intact.")
    parts = actor.get_components_by_class(unreal.HierarchicalInstancedStaticMeshComponent)
    if len(parts) != 1 or parts[0].get_owner() != actor or not parts[0].static_mesh:
        raise RuntimeError("Expected one instanced mesh on the selected actor.")
    return parts[0]


def _set(component, enabled):
    key = "has_per_instance_hit_proxies"
    if component.get_editor_property(key) == enabled:
        return
    # Each selectable instance costs an editor hit proxy. Avoid a bulk allocation
    # on the two dense slope groups (more than 120,000 instances each).
    if enabled and not 0 < component.get_instance_count() <= 12000:
        raise RuntimeError("Choose a nonempty group of at most 12,000 instances.")
    with unreal.ScopedEditorTransaction("Change per-instance viewport selection"):
        component.modify()
        component.set_editor_property(key, enabled)
        if component.get_editor_property(key) != enabled:
            raise RuntimeError("Unreal did not retain the selection setting.")
    unreal.log("Instance selection " + ("enabled" if enabled else "disabled")
               + " for " + component.get_owner().get_actor_label() + ". Save the level to keep it.")


def enable(actor):
    """Idempotent entry point for editor automation."""
    _set(_nature(actor), True)


if __name__ == "__main__":
    selected = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_selected_level_actors()
    if len(selected) != 1:
        raise RuntimeError("Select exactly one Nature group in the Outliner.")
    mesh = _nature(selected[0])
    _set(mesh, not mesh.get_editor_property("has_per_instance_hit_proxies"))
