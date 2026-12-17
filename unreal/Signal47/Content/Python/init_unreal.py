import unreal

args = unreal.SystemLibrary.get_command_line().lower().split()
if not any(a.startswith(("-run=", "-game", "-server", "-unattended", "-nullrhi")) for a in args):
    import s47_county_views
    s47_county_views.register()

    try:
        import s47_sideband_fx
        s47_sideband_fx.register()
    except Exception as exc:
        unreal.log_warning(f"SIDEBAND FX menu unavailable: {exc}")
