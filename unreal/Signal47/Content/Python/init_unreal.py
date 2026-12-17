import unreal

args = unreal.SystemLibrary.get_command_line().lower().split()
if not any(a.startswith(("-run=", "-game", "-server", "-unattended", "-nullrhi")) for a in args):
    try:
        import s47_sideband_fx
        s47_sideband_fx.register()
    except Exception as exc:
        unreal.log_warning(f"SIDEBAND FX menu unavailable: {exc}")

    # County Views is available only in projects with the county editor tools.
    try:
        import s47_county_views
    except ModuleNotFoundError as exc:
        if exc.name != "s47_county_views":
            raise
    else:
        s47_county_views.register()
