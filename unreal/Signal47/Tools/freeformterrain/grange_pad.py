"""Run in Unreal Editor with only the Grange selected in Caliche_Town.
Draft only. Review, then use site_ground.py --edits to generate a private terrain pair.
The level retains yaw. This file describes only its pad, not the saved building or its collision.
Never saves the level, regenerates mesh data, or updates installed terrain.
"""
import hashlib
import json
import math
import tempfile
from pathlib import Path

TOWN = '/Game/Signal47/Maps/Caliche_Town.Caliche_Town'
KEY = 'S47TownPart.grange.Model'
GUID = '01A26A535621781795FFB46DE93C0C15'
MESH = '/Game/Free/Town/caliche_grange/StaticMeshes/caliche_grange.caliche_grange'
BASE = '68ae42e7d0f7adc7a07913cc0d34db8ad0187dc2ea909fd2f78f122c4a629f44'
NEIGHBOURS = '78d70b9cd5ab547e5c8c7197e9cb402121aac7dc0b12bad1a713fcafee4d5866'


def require(ok, reason):
    if not ok:
        raise ValueError('Grange pad: ' + reason)


def digest(blob):
    return hashlib.sha256(blob).hexdigest()


def clearance(x, z, sign):
    # S47TownSites::FitGrange, road metres. The two gravel grids never rotate.
    require(-58 < x-17.46 and x+17.46 < -18 and 2260 < z-12.64 and z+12.64 < 2288,
            'bank outside the original lot')
    fixed = [(16.5,3.5,.4,.4), (20.5,6.1,.2,2.4)]  # flag, marquee including posts
    gravel = [(15+3.5*i, -7.5+3.5*j) for i in range(2) for j in range(6)]
    gravel += [(-11+3.5*i, 11.6+3.5*j) for i in range(10) for j in range(4)]
    for a,b,w,h in fixed + [(i+2,j+2,4,4) for i,j in gravel]:
        require(abs(x-(-40+a)) > 12.96+w/2 or abs(z-(2272+b)) > 8.14+h/2,
                'building meets roadside gravel or furniture')
    # Conservative enclosing boxes for privy, open door and propane tank.
    for a,b,w,h in [(-14.9,-2.4,1.45,1.65),(-16.15,-3.07,1.3,.04),(-12,-5.7,2.9,1.03)]:
        u,v = x+sign*(a-1.36), z+sign*(b-1.9)
        require(-58+w/2 < u < -18-w/2 and 2260+h/2 < v < 2288-h/2,
                'yard piece outside lot')
        for i,j,r,s in fixed:
            require(abs(u-(-40+i)) > (w+r)/2+.27 or abs(v-(2272+j)) > (h+s)/2+.27,
                    'yard piece too near the flag or marquee')


def draft(source, pose, school_cm=None):
    require(digest(source) == BASE, 'terrain metadata changed, recheck the lot first')
    require(len(pose)==10 and all(type(n) in (float,int) and math.isfinite(n) for n in pose),
            'invalid transform')
    a,b,c,i,j,k,w,s,t,u = pose
    require(s==t==u==1, 'use unit scale')
    require(max(abs(i),abs(j)) < 1e-9 and
            min(max(abs(k),abs(abs(w)-1)),max(abs(w),abs(abs(k)-1))) < 1e-9,
            'use upright yaw 0 or 180 degrees only')
    data = json.loads(source.decode('utf-8-sig'))
    pad, = data['sites']['grange']['pads']
    x,z,y = a/100-8000,b/100,c/100+.28
    require(abs(x-pad['x']) <= .500000001 and abs(z-pad['z']) <= .500000001
            and abs(c-1227.2881637573241) <= 10.00000001, 'shift limited to 50 cm per axis and 10 cm vertically')
    for X,Z in ((x,z),(round(x,4),round(z,4))):
        clearance(X,Z,-1 if abs(k)>.5 else 1)
        for name,other in data['sites'].items():
            if name == 'grange':
                continue
            for r in other['pads']+other['cuts']:
                reach = math.hypot(r['hx'],r['hz'])+r.get('bank',0)+pad['bank']
                require(abs(X-r['x']) > reach+pad['hx'] or abs(Z-r['z']) > reach+pad['hz'],
                        'near pad or cut of '+name)
    pad.update(x=round(x,4), z=round(z,4), y=round(y,4))
    if school_cm is not None:
        require(type(school_cm) in (float,int) and 0. <= school_cm <= 10., 'school shift outside 0..10 cm')
        school = data['sites']['school']
        building, yard = school['pads']
        hole, = school['cuts']
        for r in (building, yard, hole):
            r['z'] = round(r['z'] + school_cm / 100, 4)
        require(abs(building['z'] + building['hz'] - yard['z'] + yard['hz']) < 1.e-8
                and building['y'] == yard['y'], 'the school and yard must share one seam')
        for name, other in data['sites'].items():
            if name == 'school':
                continue
            for r in other['pads'] + other['cuts']:
                for part in (building, yard):
                    reach = math.hypot(r['hx'], r['hz']) + r.get('bank', 0) + part['bank']
                    require(abs(r['x']-part['x']) > reach+part['hx'] or abs(r['z']-part['z']) > reach+part['hz'],
                            'school too near pad or cut of '+name)
    return json.dumps(data, indent=1, allow_nan=False).encode()


def pose_of(t):
    p,q,s = t.translation,t.rotation,t.scale3d
    return [p.x,p.y,p.z,q.x,q.y,q.z,q.w,s.x,s.y,s.z]


def neighbourhood(rows):
    # Same sign convention and spatial precision as the surveyed map.
    sign = '01A26A6C814870BCB185488504CEF808'
    edge = '01A26CEA19DD72DBA048B70E86BCEB72'
    model = '/Game/CalicheHomes/SM_Homes_SignSouth.SM_Homes_SignSouth'
    pair = {sign: (['S47TownPart.homes.SM_Homes_SignSouth'], model),
            edge: (['S47Anchor.town.lure.caliche_edge', 'S47Anchor.Group.roadside'], None)}
    roles = {tags[0].casefold() for tags, _ in pair.values()}
    north = '01A26A6C81487CC2B46F611E564496E9'
    north_tag = 'S47TownPart.homes.SM_Homes_SignNorth'
    north_model = '/Game/CalicheHomes/SM_Homes_SignNorth.SM_Homes_SignNorth'
    poses, linked, posts = {}, {}, {}
    for gid, tags, mesh, pose in rows:
        if gid == north or mesh == north_model or any(k.casefold()==north_tag.casefold() for k in tags):
            posts[gid] = (tags, mesh, pose)
        if gid in pair or model == mesh or any(k.casefold() in roles for k in tags):
            linked[gid] = (tags, mesh, pose)
        require(gid not in poses, 'duplicate actor GUID')
        if gid == GUID:
            require(tags==[KEY] and mesh==MESH, 'wrong Grange tag or model')
        else:
            require(KEY.casefold() not in [k.casefold() for k in tags] and mesh!=MESH,
                    'duplicate Grange tag or model')
        q = [round(n,7) for n in pose[3:7]]
        if next((n for n in reversed(q) if n),1)<0:
            q = [-n for n in q]
        poses[gid] = [round(n,3) or 0 for n in pose[:3]]+[n or 0 for n in q]+[round(n,3) or 0 for n in pose[7:]]
    require(poses.pop(GUID,None), 'missing Grange')
    def matches():
        return digest(json.dumps(poses,sort_keys=True,separators=(',',':')).encode())==NEIGHBOURS
    if matches():
        return
    # Only the surveyed +63 cm north pose may replace the original in the digest.
    # The south pair may remain at its original location or move together.
    south = (800870.,231500.,1274.590387)
    if north in posts and poses[north][:3] != [799140.,189500.,236.219]:
        tags, mesh, pose = posts[north]
        require(len(posts)==1 and tags==[north_tag] and mesh==north_model and len(pose)==10
                and math.dist(pose[:3], (799140.,189500.,299.2194839152013))<1.e-6
                and tuple(pose[3:6])==(0.,0.,0.) and abs(pose[6])==1 and tuple(pose[7:])==(1.,1.,1.),
                'unverified north sign or duplicate')
        poses[north][2] = 236.219
        if matches():
            south = (800860.,231500.,1274.7208479169467)
    # Check unrounded transforms before substituting the original positions in this local digest only.
    require(linked.keys()==pair.keys(), 'missing or duplicate south sign or beacon')
    require(math.dist(linked[sign][2][:3],linked[edge][2][:3]) < 1.e-6, 'sign and beacon separated')
    for gid, (tags, mesh, pose) in linked.items():
        require((tags, mesh)==pair[gid] and len(pose)==10 and
                math.dist(pose[:3], south)<1.e-6 and
                tuple(pose[3:6])==(0.,0.,0.) and abs(pose[6])==1 and tuple(pose[7:])==(1.,1.,1.),
                'unverified south sign or beacon')
        poses[gid][:3] = [800860.,231500.,1274.721]
    require(matches(), 'Town identities or neighbouring placements changed, review clearances again')


def terrain_actors(u, actors, level):
    # The non-colliding radio use point has no terrain footprint. The
    # placement receipt still pins the complete saved Town including it.
    if not any('S47Placement.RadioBoard' in map(str, a.tags) for a in actors):
        return actors
    import runpy
    path = Path(__file__).resolve().parent.parent/'world_overhaul/town_extras.py'
    board = runpy.run_path(str(path))['radio_board'](u, actors, level)
    require(board is not None, 'radio board validation failed')
    return [a for a in actors if a != board]


def surveyed_actors(u, actors, school):
    if school is None or (len(actors) == 1100 and 'town_extras' not in school):
        return actors
    extra = school.get('town_extras')
    require(extra is not None, 'missing Town inventory audit')
    replacements, decorations = extra['audit'](u, actors)
    original = []
    found = [0, 0]
    for a in actors:
        ident = extra['guid'](a)
        tags = extra['tags'](a)
        # The retired Mesa source is still one of the 1100 surveyed actors.
        if ident != extra['GUID'] and tags == [extra['ROLE']]:
            found[0] += 1
        elif tags == [extra['PREFIX'] + ident]:
            found[1] += 1
        else:
            original.append(a)
            continue
        c = a.root_component
        require(c.get_class().get_name() == 'StaticMeshComponent'
                and c.static_mesh.get_path_name() not in (MESH, school['MODEL'],
                    '/Game/CalicheHomes/SM_Homes_SignSouth.SM_Homes_SignSouth',
                    '/Game/CalicheHomes/SM_Homes_SignNorth.SM_Homes_SignNorth')
                and pose_of(c.get_world_transform()) == pose_of(a.get_actor_transform()),
                'unexpected extra mesh or transform: ' + ident)
        bounds = u.SystemLibrary.get_component_bounds(c)
        require(bounds and len(bounds) == 3, 'missing component bounds: ' + ident)
        center, size, radius = bounds
        scale = c.get_editor_property('bounds_scale')
        require(all(map(math.isfinite, (center.x,center.y,center.z,size.x,size.y,size.z,radius,scale)))
                and min(size.x,size.y,size.z,radius) > 0 and scale >= 1,
                'unproven world bounds: ' + ident)
        # Conservative X/Z envelopes in road metres. Include all permitted moves,
        # both banks, the basement, the approach path and the Grange gravel apron.
        p = c.get_world_transform().translation
        left, right = min(center.x-size.x,p.x)-800000, max(center.x+size.x,p.x)-800000
        low, high = min(center.y-size.y,p.y), max(center.y+size.y,p.y)
        for name,x0,x1,z0,z1 in (('Grange',-59,-14,2259,2300), ('school',5,66,2214,2280)):
            require(right < x0*100 or left > x1*100 or high < z0*100 or low > z1*100,
                    'extra actor overlaps the ' + name + ' lot: ' + ident)
    require(found == [replacements, decorations] and len(original) == 1100, 'unexpected extra Town actors')
    return original


def selected(u, school=None):
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    require(editor.get_game_world() is None, 'stop Play before drafting')
    world = editor.get_editor_world()
    require(world and world.get_path_name()==TOWN, 'open Caliche_Town directly')
    levels = u.EditorLevelUtils.get_levels(world)
    require(len(levels)==1 and levels[0].get_outer()==world, 'unexpected sublevels')
    ed = u.get_editor_subsystem(u.EditorActorSubsystem)
    selection = ed.get_selected_level_actors()
    def gid(a):
        return a.get_editor_property('actor_guid').to_string().upper()
    actors = list(ed.get_all_level_actors())
    shift = None
    if school is None:
        require(len(selection)==1, 'select only S47Site_grange_Model')
        actor = selection[0]
    else:
        group, offset = school['layout'](u, actors, levels[0])
        require(len(selection) in (1, len(group)) and all(a in group for a in selection)
                and (len(selection)==1 or all(a in selection for a in group)), 'select one school part or the full group')
        shift = offset[1]
        actor, = [a for a in actors if gid(a)==GUID]
    require(gid(actor)==GUID and actor.get_level()==levels[0] and actor.get_class().get_name()=='StaticMeshActor',
            'wrong actor or level')
    root = actor.root_component
    require(root and actor.static_mesh_component==root and root.get_owner()==actor and not root.get_attach_parent()
            and not actor.is_hidden_ed() and not actor.get_editor_property('hidden')
            and not actor.get_editor_property('is_editor_only_actor')
            and root.get_editor_property('visible') and not root.get_editor_property('hidden_in_game')
            and actor.get_actor_enable_collision(), 'invalid Grange root or visibility')
    pose = pose_of(actor.get_actor_transform())
    require(pose==pose_of(root.get_world_transform()), 'unexpected component transform')
    require(actor in actors and all(a.get_level()==levels[0] for a in actors), 'unexpected editor world')
    def row(a):
        comp = a.root_component
        mesh = comp.static_mesh if isinstance(comp,u.StaticMeshComponent) else None
        world = pose_of(a.get_actor_transform())
        # Compare the original neighbourhood only after checking every moved part.
        if shift is not None and gid(a) in school['PARTS']:
            require(world == pose_of(comp.get_world_transform()), 'school root transform differs')
            world[1] -= shift
        return gid(a),list(map(str,a.tags)),mesh.get_path_name() if mesh else None,world
    terrain = terrain_actors(u, actors, levels[0])
    neighbourhood(map(row,surveyed_actors(u,terrain,school)))
    return pose if school is None else (pose,shift)


def save(project, saved, pose, school_cm=None):
    require(saved==project/'Saved' and saved.resolve(strict=True)==saved and saved.is_dir(),
            'Saved must be a local project directory')
    source = project/'Content/FreeformTerrain/site_ground.json'
    data = draft(source.read_bytes(),pose,school_cm)
    folder = Path(tempfile.mkdtemp(prefix=('GrangeDraft-' if school_cm is None else 'SchoolDraft-'),dir=str(saved)))
    dest = folder/'site_ground.json'
    with dest.open('xb') as out:
        out.write(data)
    return dest


def file_hash(path):
    require(path.is_file() and path.resolve()==path, 'expected a local regular file: '+str(path))
    h = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(1024*1024), b''):
            h.update(block)
    return h.hexdigest()


def placement(project, town, pose, path, school_cm=None):
    """Bind the pose read in the editor to this exact Town and terrain revision."""
    ground = project/'Content/FreeformTerrain'
    require(town.name=='Caliche_Town.umap', 'wrong level')
    require(path.read_bytes()==draft((ground/'site_ground.json').read_bytes(),pose,school_cm), 'stale pad draft')
    assets = {n: file_hash(ground/(n+'.uasset')) for n in ('SM_FF_Ground_Road','SM_FF_Ground_Road_Col')}
    record = dict(key=KEY, guid=GUID, pose=pose, town=file_hash(town), terrain=assets, draft=file_hash(path))
    if school_cm is not None:
        record['school_cm'] = school_cm
    return record


def check_placement(project, town, path, pin, sources):
    record = path.with_name('placement.json')
    require(file_hash(record)==pin, 'placement receipt changed. Reopen Town and draft again')
    saved = json.loads(record.read_bytes())
    if path.parent.name.startswith('SchoolDraft-'):
        require(saved.get('school_cm') is not None, 'missing school shift')
    if path.parent.name.startswith('MesaDraft-') or saved.get('key') == 'mesaDinerV2':
        import runpy
        mesa = runpy.run_path(str(Path(__file__).with_name('mesa_pad.py')))
        expected_record = mesa['placement'](project, town, path, saved['inventory'], file_hash)
    else:
        expected_record = placement(project, town, saved['pose'], path, saved.get('school_cm'))
    require(saved == expected_record, 'map, terrain or draft changed since selection')
    # Only the two original uncut GLBs are valid inputs to this operation.
    expected = {
        'SM_FF_Ground_Road': '4889e2aacd729966ea91e667f9fca142d1eda51ae815272b3ba93acdc4b599b8',
        'SM_FF_Ground_Road_Col': '931bd5d4a4fa16042754854ff3aa302b2cf3e4bd6c470eb20463b90bdae8f0fe',
    }
    require({n:file_hash(p) for n,p in sources.items()}==expected, 'unknown source terrain pair')
    return saved


def export_selection(ue, school=None):
    project = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
    saved = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir()))
    town = project/'Content/Signal47/Maps/Caliche_Town.umap'
    util = ue.EditorLoadingAndSavingUtils
    before = file_hash(town)
    if school is None:
        pose, shift = selected(ue), None
        label = 'Grange'
    else:
        require(not util.get_dirty_map_packages() and not util.get_dirty_content_packages(),
                'save and reopen Town before preparing the school terrain')
        pose, shift = selected(ue, school)
        label = 'School'
    path = save(project,saved,pose,shift)
    if util.get_dirty_map_packages() or util.get_dirty_content_packages():
        ue.log(label+' preview only. Save and reopen Town before staging. Draft: '+str(path))
        return
    data = placement(project,town,pose,path,shift)
    require(data['town']==before, 'Town changed during selection')
    record = path.with_name('placement.json')
    with record.open('x') as f:
        json.dump(data,f,allow_nan=False)
    ue.log(label+' draft only. Map and terrain unchanged. Review both surfaces before import. '
           'site_ground.py --edits "'+str(path)+'" --placement-sha '+file_hash(record)
           +' --root <original-terrain-folder> --stage <new-private-folder>')


if __name__=='__main__':
    import unreal as ue
    export_selection(ue)
