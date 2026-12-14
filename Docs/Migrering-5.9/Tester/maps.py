import unreal as u, json, pathlib
r={}
for name in ['SARO_Observatory','Caliche_Town','CalicheCounty_Main']:
    path='/Game/Signal47/Maps/'+name
    world=u.EditorLoadingAndSavingUtils.load_map(path)
    if not world or world.get_name()!=name: raise RuntimeError(path)
    actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    r[name]=len(actors)
    u.log('S47_59_MAP '+str(r))
    if not actors: raise RuntimeError(name)
pathlib.Path(__file__).with_suffix('.json').write_text(json.dumps(r))
