"""SIGNAL / 47 editor tool. The standalone player is also the editor's floating mixer."""
from pathlib import Path
import os
import shutil
import subprocess
import sys

import unreal as u


def player_file():
    project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
    return (project / "Tools" / "sideband" / "SidebandFX.html").resolve()


def _message(text):
    u.log_warning("SIDEBAND FX: " + text)
    u.EditorDialog.show_message("SIDEBAND FX", text, u.AppMsgType.OK)


def open_player():
    page = player_file()
    if not page.is_file():
        _message("Missing player: " + str(page))
        return False

    # Keep playback independent of editor stalls and PIE. No web server, embedded
    # codec dependencies, external scripts, or changes to the user's browser flags.
    try:
        if sys.platform.startswith("linux"):
            env = os.environ.copy()
            for key in ("LD_LIBRARY_PATH", "LD_PRELOAD", "PYTHONHOME", "PYTHONPATH"):
                env.pop(key, None)
            browser = next((p for name in ("google-chrome", "chromium", "chromium-browser")
                            if (p := shutil.which(name))), None)
            command = ([browser, "--app=" + page.as_uri(), "--window-size=1120,880"]
                       if browser else ["xdg-open", str(page)])
            subprocess.Popen(command, env=env, start_new_session=True)
        elif sys.platform == "win32":
            os.startfile(str(page))
        else:
            subprocess.Popen(["open", str(page)])
    except OSError as exc:
        _message(f"Could not open the local player.\n{page}\n{exc}")
        return False
    return True


def import_render():
    """Let the user choose a file and use Unreal's own interactive import path."""
    if u.get_editor_subsystem(u.LevelEditorSubsystem).is_in_play_in_editor():
        _message("Stop Play before importing a mix.")
        return False
    destination = u.EditorUtilityLibrary.get_current_content_browser_path()
    if not destination or not (destination == "/Game" or destination.startswith("/Game/")):
        _message("Open a project folder in the Content Browser first.")
        return False
    u.AssetToolsHelpers.get_asset_tools().import_assets_with_dialog(destination)
    return True


def register():
    menus = u.ToolMenus.get()
    if not menus:
        return False
    tools = menus.extend_menu("LevelEditor.MainMenu.Tools")
    sub = tools.add_sub_menu("S47FX", "S47FX", "S47SidebandFX", "SIGNAL 47 - SIDEBAND FX",
                             "Local music effects and manual WAV import")
    for name, label, action in (
        ("S47OpenFX", "Open MP3 player and effects", "open_player"),
        ("S47ImportFX", "Import rendered WAV into current content folder...", "import_render"),
    ):
        entry = u.ToolMenuEntry(name=name, type=u.MultiBlockType.MENU_ENTRY)
        entry.set_label(label)
        entry.set_string_command(u.ToolMenuStringCommandType.PYTHON, "",
                                 "import s47_sideband_fx; s47_sideband_fx." + action + "()")
        sub.add_menu_entry("SidebandFX", entry)
    menus.refresh_all_widgets()
    return True
