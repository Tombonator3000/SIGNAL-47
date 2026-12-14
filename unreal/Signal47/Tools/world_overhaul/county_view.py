"""Build the editor-only county overview once. Never write any source sublevel."""
import json
import runpy
from pathlib import Path
import unreal as u

CONTENT = Path(__file__).resolve().parents[2] / 'Content'
MAP = '/Game/Editor/CalicheCounty_Editor'
ROOT = '/Game/Signal47/Maps/'
# Inverse of S47HighwayLandscape::AreaTransform("saro"), cm in road world.
NAV = runpy.run_path(str(CONTENT/'Python/s47_county_views.py'))
SARO = NAV['SARO_OFFSET']
LAYERS = dict(Caliche_TerrainRoads=(0,0,0), Caliche_Town=(0,0,0), SARO_Observatory=SARO,
              Caliche_Outposts=(0,0,0), CalicheWorld_Art=(0,0,0))
FILES = u.EditorLoadingAndSavingUtils
LEVELS = u.EditorLevelUtils
EDITOR = u.get_editor_subsystem(u.UnrealEditorSubsystem)
ACTORS = u.get_editor_subsystem(u.EditorActorSubsystem)


def require(test, message):
    if not test:
        raise RuntimeError('County view: ' + message)


def check_clean():
    require(not EDITOR.get_game_world(), 'stop play first')
    require(not FILES.get_dirty_map_packages() and not FILES.get_dirty_content_packages(), 'save your changes first')


def check_sources(world):
    for name, offset in LAYERS.items():
        s = u.GameplayStatics.get_streaming_level(world, ROOT + name)
        require(s and s.get_loaded_level(), 'missing ' + name)
        t = s.get_editor_property('level_transform')
        require((t.translation - u.Vector(*offset)).length() < .01 and abs(t.rotation.w) > .999999
                and (t.scale3d - u.Vector(1,1,1)).length() < .0001, 'wrong transform ' + name)
    actors = ACTORS.get_all_level_actors()
    def find(label):
        matches = [a for a in actors if a.get_actor_label() == label]
        require(len(matches) == 1, label + ' count ' + str(len(matches)))
        return matches[0]
    shell = find('saro_v2_exteriorArch')
    require((shell.get_actor_location()-u.Vector(*SARO)).length() < 10000, 'SARO not at highway')
    for part in ['gasStation','gasInsideTubes','gasCanopyTubes','gasSignFaces']:
        obj = find('Store_' + part)
        require((obj.get_actor_location()-u.Vector(798334,206491,394)).length()<10000 and
                obj.static_mesh_component.static_mesh, 'store binding ' + part)
    require(find('N1243').static_mesh_component.static_mesh, 'road')
    print('S47VIEW source actors',len(actors),'SARO',shell.get_actor_location(),'gas',find('Store_gasStation').get_actor_location())
    return shell


def camera(site='SARO'):
    views = NAV['VIEWS']
    _, pos, pitch, yaw = views[site]
    EDITOR.set_level_viewport_camera_info(u.Vector(*pos),u.Rotator(pitch=pitch,yaw=yaw,roll=0))


def assemble():
    check_clean()
    require(EDITOR.get_editor_world().get_name()=='CalicheCounty_Main','open Main first')
    require(not (CONTENT/'Editor/CalicheCounty_Editor.umap').exists() and not u.EditorAssetLibrary.does_asset_exist(MAP),'already exists')
    require(all(u.EditorAssetLibrary.does_asset_exist(ROOT+n) for n in LAYERS),'missing source')
    world = FILES.new_blank_map(False)
    require(world and world.get_name()=='Untitled','expected new empty world')
    for name, offset in LAYERS.items():
        t = u.Transform()
        t.translation = u.Vector(*offset)
        stream = LEVELS.add_level_to_world_with_transform(world, ROOT+name, u.LevelStreamingDynamic, t)
        require(stream and stream.get_loaded_level(), name)
        stream.set_editor_property('initially_loaded',False)
        stream.set_editor_property('initially_visible',False)
        print('S47VIEW added',name)
    check_sources(world)
    camera()
    print('S47VIEW assembled')


def new_world():
    w = EDITOR.get_editor_world()
    require(not EDITOR.get_game_world() and w.get_name() == 'Untitled', 'need fresh overview')
    package = w.get_outermost()
    require(package.get_name().startswith('/Temp/Untitled') and
            all(p == package for p in FILES.get_dirty_map_packages()) and
            not FILES.get_dirty_content_packages(), 'unexpected edits')
    sub = u.get_editor_subsystem(u.LevelEditorSubsystem)
    require(sub.set_current_level_by_name(package.get_name().split('/')[-1]) and
            sub.get_current_level().get_outer() == w, 'not persistent')
    return w


def poses(shell):
    dishes = json.loads((CONTENT/'WebData/manifest.json').read_text())['dishes']
    require(len(set(d['id'] for d in dishes)) == len(dishes) == 27, 'array layout')
    mounts = [c for c in shell.get_components_by_class(u.SceneComponent)
              if c.get_name() == 'S03Assembly' or c.component_has_tag('S47Mount.S03')]
    owners = [a for a in ACTORS.get_all_level_actors() if a.get_level()==shell.get_level()]
    marked = [c for a in owners for c in a.get_components_by_class(u.ActorComponent)
              if c.component_has_tag('S47Mount.S03')]
    require(not any(a.actor_has_tag('S47Mount.S03') for a in owners)
            and len(mounts) <= 1 and mounts == marked, 'ambiguous S03')
    if mounts:
        m = mounts[0]
        p = m.get_world_location()-u.Vector(*SARO)
        require(m.get_name()=='S03Assembly' and m.get_attach_parent()==shell.static_mesh_component
                and shell.actor_has_tag('S47SaroPart.saro:v2:exteriorArch')
                and abs(p.x-950)<1e-5 and -4200<=p.y<=-4190 and abs(p.z)<1e-5,
                'invalid S03 mount')
    for d in dishes:
        k = d['scale'] * 15 / 3.4
        base = u.Vector(SARO[0]+100*d['x'], SARO[1]+100*d['z'], 0)
        if mounts and d['id'] == 'S-03':
            base = mounts[0].get_world_location()
        for part, height in [('Base',0),('Azimuth',62),('Elevation',262),('Dish',262)]:
            rot = u.Rotator(pitch=0, yaw=d['az'] if height else 0,
                            roll=d['el']-90 if height == 262 else 0)
            yield d['id'], part, base+u.Vector(0,0,height*k), rot, u.Vector(k,k,k)


def dress():
    w = new_world()
    shell = check_sources(w)
    layout = list(poses(shell))
    meshes = {part:u.load_asset('/Game/RadioArray/AnyDish15/SM_AnyDish_'+part)
              for part in set(p[1] for p in layout)}
    require(all(meshes.values()), 'missing array meshes')
    existing = {a.get_actor_label():a for a in ACTORS.get_all_level_actors()}

    def add(cls, label, loc, rot, folder):
        label = 'Preview '+label
        a = existing.get(label)
        if a:
            require(a.get_level().get_outer()==w and a.get_editor_property('is_editor_only_actor')
                    and isinstance(a,cls), 'unexpected '+label)
        else:
            a = ACTORS.spawn_actor_from_class(cls, loc, rot)
            require(a and a.get_level().get_outer()==w, 'wrong layer')
            a.set_editor_property('is_editor_only_actor', True)
            a.set_actor_label(label)
            a.set_folder_path('Editor Preview/'+folder)
        return a

    sun = add(u.DirectionalLight,'Sun',u.Vector(*SARO),u.Rotator(pitch=-44,yaw=125,roll=0),'Daylight')
    light = sun.get_component_by_class(u.DirectionalLightComponent)
    light.set_mobility(u.ComponentMobility.MOVABLE)
    light.set_editor_property('atmosphere_sun_light',True)
    light.set_intensity(5.)
    add(u.SkyAtmosphere,'Atmosphere',u.Vector(0,0,0),u.Rotator(),'Daylight')
    sky = add(u.SkyLight,'Sky',u.Vector(*SARO),u.Rotator(),'Daylight')
    skylight = sky.get_component_by_class(u.SkyLightComponent)
    skylight.set_mobility(u.ComponentMobility.MOVABLE)
    skylight.recapture_sky()
    for key, part, loc, rot, scale in layout:
        a = add(u.StaticMeshActor,key+' '+part,loc,rot,'Antennas/'+key)
        a.set_actor_location_and_rotation(loc,rot,False,True)
        a.static_mesh_component.set_static_mesh(meshes[part])
        a.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        a.set_actor_scale3d(scale)
    ACTORS.set_selected_level_actors([])
    camera()
    print('S47VIEW preview ready')


def mixed_parts():
    # Outposts and Art each span multiple gameplay frames. Project only their
    # off-county static meshes. Never modify their original transforms or tags.
    for a in ACTORS.get_all_level_actors():
        if not isinstance(a,u.StaticMeshActor):
            continue
        layer = a.get_level().get_outer().get_name()
        if layer == 'CalicheWorld_Art':
            group = str(a.get_folder_path()).split('/')[0]
        elif layer == 'Caliche_Outposts':
            group = ('03_Motel' if a.actor_has_tag('S47Scope.MotelSaro') else
                     '05_Station01' if a.actor_has_tag('S47Scope.Station01') else '')
        else:
            continue
        t = a.get_actor_transform()
        if group in ('01_SARO','03_Motel','04_AldereteFarm'):
            t.translation += u.Vector(*SARO)
        elif group == '05_Station01':
            # S47Geo::StationToRoad, inverse of the station frame in cm.
            p = t.translation
            t.translation = u.Vector(739700+p.y-803140,53200-p.x-1925,p.z-19.95696785843847)
            t.rotation = u.Rotator(pitch=0,yaw=-90,roll=0).quaternion() * t.rotation
        else:
            continue
        yield group, a, t


def project_mixed():
    w = new_world()
    entries = list(mixed_parts())
    require(entries and not any(str(a.get_folder_path()).startswith('Editor Preview/Sites')
                              for a in ACTORS.get_all_level_actors()), 'already projected or missing')
    for group, src, t in entries:
        original = src.static_mesh_component
        require(original.static_mesh, src.get_actor_label())
        obj = ACTORS.spawn_actor_from_class(u.StaticMeshActor,t.translation,t.rotation.rotator())
        require(obj.get_level().get_outer()==w, 'wrong owner')
        obj.set_editor_property('is_editor_only_actor',True)
        obj.set_actor_label('View '+src.get_actor_label())
        obj.set_folder_path('Editor Preview/Sites/'+group)
        obj.set_actor_scale3d(t.scale3d)
        comp = obj.static_mesh_component
        comp.set_static_mesh(original.static_mesh)
        comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        comp.set_editor_property('override_materials',original.get_editor_property('override_materials'))
    ACTORS.set_selected_level_actors([])
    print('S47VIEW projected',len(entries))


def _inspect(refresh=False):
    w = EDITOR.get_editor_world()
    shell = check_sources(w)
    previews = {}
    for a in ACTORS.get_all_level_actors():
        if a.get_level().get_outer() != w:
            continue
        if not str(a.get_folder_path()).startswith('Editor Preview/'):
            continue
        require(a.get_editor_property('is_editor_only_actor'), 'game actor in preview')
        name = a.get_actor_label()
        if name.startswith('Preview '):
            require(name not in previews,'duplicate '+name)
            previews[name] = a
    require(len(previews)==111,'preview count '+str(len(previews)))
    pending = []
    for key,part,pos,rot,k in poses(shell):
        a = previews['Preview '+key+' '+part]
        current = a.get_actor_location()
        if refresh and key == 'S-03':
            src = a.static_mesh_component
            require(a.get_class().get_name()=='StaticMeshActor' and a.root_component==src
                    and not a.get_attach_parent_actor() and not a.get_attached_actors()
                    and str(a.get_folder_path())=='Editor Preview/Antennas/S-03'
                    and abs(current.x-pos.x)<.001 and abs(current.z-pos.z)<.001
                    and -4200 <= current.y-SARO[1] <= -4190, 'unexpected S-03 preview placement')
            pending.append((a,current,pos))
        else:
            require((current-pos).length()<.05,key+' '+part)
        require(a.static_mesh_component.static_mesh.get_name()=='SM_AnyDish_'+part and
                (a.get_actor_scale3d()-k).length()<.001 and
                (a.get_actor_up_vector()-rot.get_up_vector()).length()<.001 and
                (a.get_actor_forward_vector()-rot.get_forward_vector()).length()<.001,key+' '+part)
    def signature(mesh, t):
        p = t.translation
        return (mesh.get_path_name(),round(p.x,1),round(p.y,1),round(p.z,1))
    actual = [signature(a.static_mesh_component.static_mesh,a.get_actor_transform())
              for a in ACTORS.get_all_level_actors() if a.get_level().get_outer()==w
              and str(a.get_folder_path()).startswith('Editor Preview/Sites/')]
    expected = [signature(a.static_mesh_component.static_mesh,t) for _,a,t in mixed_parts()]
    require(expected and sorted(actual)==sorted(expected), 'site projection mismatch')
    return pending


def verify():
    _inspect()
    print('S47VIEW verified 27 arrays, 4 gas parts, 5 layers')


def refresh_s03():
    check_clean()
    world = EDITOR.get_editor_world()
    require(world and world.get_outermost().get_name()==MAP, 'open County Overview first')
    pending = _inspect(refresh=True)
    require(len(pending)==4 and all(abs(p.y-pending[0][1].y)<.001 for _,p,_ in pending),
            'expected four aligned S-03 preview parts')
    if all((old-pos).length()<.001 for _,old,pos in pending):
        return 'The S-03 preview is already aligned.'
    with u.ScopedEditorTransaction('Align S-03 Preview to SARO'):
        try:
            for actor,_,pos in pending:
                actor.modify()
                actor.root_component.modify()
                actor.set_actor_location(pos,False,True)
            verify()
            require(all((a.get_actor_location()-pos).length()<.001 for a,_,pos in pending),
                    'preview did not move')
        except Exception:
            for actor,old,_ in pending:
                actor.set_actor_location(old,False,True)
            require(all((a.get_actor_location()-old).length()<.001 for a,old,_ in pending),
                    'incomplete rollback. Undo the preview operation before saving')
            raise
    return 'Updated four S-03 preview parts. Undo is available. Save only CalicheCounty_Editor to keep the preview.'


def save():
    w = new_world()
    verify()
    require(not (CONTENT/'Editor/CalicheCounty_Editor.umap').exists()
            and not u.EditorAssetLibrary.does_asset_exist(MAP),'refusing overwrite')
    camera()
    require(FILES.save_map(w,MAP),'save failed')
    print('S47VIEW saved', MAP)
