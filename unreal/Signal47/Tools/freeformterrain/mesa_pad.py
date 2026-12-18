"""Draft two Mesa walks after saving and reopening the measured private Town. No map writes."""
from pathlib import Path
import copy
import json
import re
import runpy
import tempfile
from hashlib import sha256
from math import hypot

BASE = '68ae42e7d0f7adc7a07913cc0d34db8ad0187dc2ea909fd2f78f122c4a629f44'
MOVED = 'c1a80be1de38a4ba7ea6de2b58876bf267cd0e9afdfac846dbf160ea90d72252'
FRAME = (797995., 199995., 430.9006389843889)
# Each complete, reopened Town inventory with only the 216 active placements translated.
INVENTORIES = {
    1100: '2b80b2ab63e13a68752ad93da9dfbeb467ebd0d9201c1cb901fa69d12857b725',
    1103: '1bb2842152fdaa7fd6cb006627b3e5e1b2a2478b2530e32b679c704874cff13f',
}


def require(ok, message):
    if not ok:
        raise ValueError('Mesa draft: ' + message)


def pads(frame):
    # S47MesaDinerV2.cpp:68-81,193-195,819-828. Road-local metres from Unreal world cm.
    x,z,y=frame[0]/100-8000,frame[1]/100,frame[2]/100
    step=3*.40
    out=[]
    for a,b,c,d in ((18.,20.75+step,-.8-step,11.6+step),
                    (11.7-step,18.,10.,11.6+step)):
        out.append(dict(x=round(x+2-(c+d)/2,4),z=round(z+9-(a+b)/2,4),
                        hx=round((d-c)/2,4),hz=round((b-a)/2,4),
                        yaw=0.,y=round(y-.03-.02,4),bank=1.5))
    return out


def draft(blob):
    require(sha256(blob).hexdigest() == BASE, 'unrecognized site list')
    frame = FRAME[0], FRAME[1] + 10., FRAME[2]
    data=json.loads(blob)
    mesa=data['sites']['mesaDinerV2']
    require(mesa==dict(pads=pads(FRAME),cuts=[]),'old walks')
    shifted=pads(frame)
    east,rear=shifted
    require(abs(east['z']+east['hz']-rear['z']+rear['hz'])<1e-8,'gap')
    # Fixed outer walking zone (LotZones), not a property survey. The concrete steps
    # extend 1.20 m into the parking walk zone. Their bank stays within its Z range.
    require(abs(east['x']+east['hx']-(-17.25)-1.2)<1.e-8 and
            1983.95<east['z']-east['hz']-1.5 and east['z']+east['hz']+1.5<2015.95,'lot')
    for key,site in data['sites'].items():
        if key=='mesaDinerV2':continue
        for other in site['pads']+site['cuts']:
            radius=hypot(other['hx'],other['hz'])+other.get('bank',0)
            for p in shifted:
                require(abs(p['z']-other['z'])>p['hz']+p['bank']+radius or
                        abs(p['x']-other['x'])>p['hx']+p['bank']+radius,'near '+key)
    # Byte preservation outside the only two changed centre coordinates.
    for old,new in zip(mesa['pads'],shifted):
        token=('"z": '+str(old['z'])+',').encode()
        require(blob.count(token)==1,'ambiguous centre')
        blob=blob.replace(token,('"z": '+str(new['z'])+',').encode())
    mesa['pads']=shifted
    require(json.loads(blob)==data,'unexpected delta')
    return blob


def vec(v):return [round(t,3) for t in (v.x,v.y,v.z)]
def pose(t):
 q=t.rotation
 return vec(t.translation)+[round(v,5) for v in (q.x,q.y,q.z,q.w)]+vec(t.scale3d)
def actor_state(u,a):
 t=a.get_actor_transform()
 q=t.rotation
 raw=[t.translation.x,t.translation.y,t.translation.z,q.x,q.y,q.z,q.w,t.scale3d.x,t.scale3d.y,t.scale3d.z]
 def material(m):
  if not m:return None
  if not isinstance(m,u.MaterialInstanceDynamic):return m.get_path_name()
  color=m.get_vector_parameter_value('Color')
  return [m.get_editor_property('parent').get_path_name(),color.r,color.g,color.b,color.a,m.get_scalar_parameter_value('Roughness')]
 meshes={}
 for c in a.get_components_by_class(u.StaticMeshComponent):
  require(c.get_owner()==a and c.get_name() not in meshes,'unique model component')
  meshes[c.get_name()]=[c.static_mesh.get_path_name() if c.static_mesh else None,
      [material(m) for m in c.get_materials()],[material(m) for m in c.get_editor_property('override_materials')],
      pose(c.get_relative_transform()) if c!=a.root_component else None]
 return dict(pose=raw,meshes=meshes,parent=a.get_attach_parent_actor().get_name() if a.get_attach_parent_actor() else None,
     hidden=a.get_editor_property('hidden'),collision=a.get_actor_enable_collision())

def serialized(rows):
    return json.dumps(rows, sort_keys=True, separators=(',', ':'), allow_nan=False).encode()


def fingerprint(rows):
    return sha256(serialized(rows)).hexdigest()


def surveyed(rows):
    """Compare the measured frame, undoing only supported edits in a scratch copy."""
    sample = copy.deepcopy(rows)
    stacks = {}
    def surface(name):
        return '/Game/MesaDiner/Materials/M_Mesa_' + name + '.M_Mesa_' + name
    finishes = {surface(n) for n in ('Ceramic','Chrome','DarkMetal','TealPaint','PaintRed','Wood')}
    for row in sample.values():
        tags = row['tags']
        if len(tags) != 1 or not tags[0].startswith('S47TownPart.diner.'):
            continue
        role = tags[0].removeprefix('S47TownPart.diner.')
        pair = re.fullmatch(r'(cups[012]0):(low|high)', role)
        if pair:
            pos = row['actor']['pose']
            x = pos[0]
            require(type(x) in (int,float) and 797521. <= x <= 797541., role + ' outside the counter')
            stacks.setdefault(pair[1], {})[pair[2]] = x
            pos[0] = 797521.
        condiment = re.fullmatch(r'(?:table[1-9]|counterEast|counterWest):(salt|pepper|saltCap|pepperCap|sugarTop|holder)', role)
        if condiment:
            original = {'salt':'Ceramic', 'pepper':'Ceramic', 'pepperCap':'DarkMetal'}.get(condiment[1], 'Chrome')
        elif re.fullmatch(r'cups[012][01]:(low|high)|(?:hatch|back)Plates(?:Low|High)?[0-9]+', role):
            original = 'Ceramic'
        else:
            continue
        # Check both effective and explicit material. Never mask a removed override,
        # a second slot, a dynamic instance or a mesh change.
        model = row['actor']['meshes']['StaticMeshComponent0']
        require(len(model[1]) == 1 and model[1] == model[2] and isinstance(model[1][0], str)
                and model[1][0] in finishes, 'unverified finish on ' + role)
        model[1] = model[2] = [surface(original)]
    require(len(stacks) == 3 and all(set(p) == {'low','high'} and p['low'] == p['high']
                                    for p in stacks.values()), 'move both cups of each front stack together')
    return fingerprint(sample)


def inventory(rows):
    digest = fingerprint(rows)
    require(surveyed(rows) == INVENTORIES.get(len(rows)),
            'expected the surveyed Town with the active diner group moved +10 cm along world Y')
    return digest


def selected_rows(u, selector, *, require_group=False):
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    require(editor.get_game_world() is None and world and world.get_path_name() == selector['TOWN'],
            'stop Play and open Caliche_Town alone')
    levels = u.EditorLevelUtils.get_levels(world)
    require(len(levels) == 1 and levels[0].get_outer() == world, 'unexpected level')
    ed = u.get_editor_subsystem(u.EditorActorSubsystem)
    items = list(ed.get_all_level_actors())
    parts, _, _ = selector['group'](u, items, levels[0])
    old = list(ed.get_selected_level_actors())
    complete = len(old) == len(parts) and all(a in old for a in parts)
    require(complete or (not require_group and len(old) == 1 and old[0] in parts),
            'select all 216 active owners' if require_group else 'select one diner part or the active group')
    terrain = runpy.run_path(str(Path(__file__).resolve().with_name('grange_pad.py')))['terrain_actors']
    rows = {}
    for a in terrain(u, items, levels[0]):
        key = a.get_editor_property('actor_guid').to_string().upper()
        require(key not in rows, 'duplicate GUID')
        flags = {c.get_name(): [c.get_editor_property('visible'), c.get_editor_property('hidden_in_game'),
                                str(c.get_collision_enabled()), c.get_editor_property('cast_shadow')]
                 for c in a.get_components_by_class(u.StaticMeshComponent)}
        rows[key] = dict(actor=actor_state(u, a), label=a.get_actor_label(), kind=a.get_class().get_name(),
                         folder=str(a.get_folder_path()), tags=list(map(str, a.tags)), hidden=a.is_hidden_ed(), flags=flags)
    return rows


def selected(u, selector):
    return inventory(selected_rows(u, selector))


def preview(u, selector):
    # Exact stock snapshots (ED257), never accepted by the draft or receipt paths.
    stock = {
        1100: '1bd6ea8af4861ac4801e6dd2983ffbb5fa9ac8c2e4d24ea8d2dc1773c1affabd',
        1103: 'a69c67c4b1660e992e66f1d46f58864bed0f5b1336ada9aef6f47f4dcfeb3b43',
    }
    rows = selected_rows(u, selector, require_group=True)
    digest = surveyed(rows)
    if digest == stock.get(len(rows)):
        return 'Original placement (world Y +0 cm).'
    require(digest == INVENTORIES.get(len(rows)),
            'Town differs from both surveyed layouts. Check all 216 owners and unrelated edits.')
    return 'World Y +10 cm matches the surveyed group. Save privately, reopen Town and run mesa_pad.py.'


def placement(project, town, path, digest, file_hash):
    require(town == project/'Content/Signal47/Maps/Caliche_Town.umap'
            and path.parent.name.startswith('MesaDraft-') and path.name == 'site_ground.json', 'unexpected map or draft')
    if digest not in INVENTORIES.values():
        # Bind every custom value to this receipt, in addition to the actual map hash.
        proof = path.with_name('inventory.json')
        require(proof.is_file() and proof.stat().st_size <= 4*1024*1024 and file_hash(proof) == digest,
                'missing or stale custom inventory')
        require(inventory(json.loads(proof.read_bytes())) == digest, 'invalid custom inventory')
    ground = project/'Content/FreeformTerrain'
    require(file_hash(path) == MOVED and file_hash(ground/'site_ground.json') == BASE, 'stale draft')
    assets = {n: file_hash(ground/(n+'.uasset')) for n in ('SM_FF_Ground_Road', 'SM_FF_Ground_Road_Col')}
    return dict(key='mesaDinerV2', dy_cm=10, inventory=digest, town=file_hash(town), terrain=assets, draft=MOVED)


def export_selection(u):
    here = Path(__file__).resolve().parent
    selector = runpy.run_path(str(here.parent/'world_overhaul/select_mesa.py'))
    file_hash = runpy.run_path(str(here/'grange_pad.py'))['file_hash']
    project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
    saved = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))
    require(saved == project/'Saved' and saved.resolve(strict=True) == saved and saved.is_dir(), 'local Saved required')
    town = project/'Content/Signal47/Maps/Caliche_Town.umap'
    before = file_hash(town)
    util = u.EditorLoadingAndSavingUtils
    def clean():
        require(not util.get_dirty_map_packages() and not util.get_dirty_content_packages(),
                'save privately and reopen Town before drafting')
    clean()
    rows = selected_rows(u, selector)
    digest = inventory(rows)
    source = project/'Content/FreeformTerrain/site_ground.json'
    require(file_hash(source) == BASE, 'unexpected ground source')
    data = draft(source.read_bytes())
    require(sha256(data).hexdigest() == MOVED, 'unexpected pad changes')
    clean()
    folder = Path(tempfile.mkdtemp(prefix='MesaDraft-', dir=str(saved)))
    path = folder/'site_ground.json'
    with path.open('xb') as f:
        f.write(data)
    if digest not in INVENTORIES.values():
        with (folder/'inventory.json').open('xb') as f:
            f.write(serialized(rows))
    record = placement(project, town, path, digest, file_hash)
    require(record['town'] == before, 'Town changed while measuring')
    receipt = folder/'placement.json'
    with receipt.open('x') as f:
        json.dump(record, f, allow_nan=False)
    u.log('Mesa draft only. No level or terrain changed. Private review required. '
          'site_ground.py --edits "' + str(path) + '" --placement-sha ' + file_hash(receipt)
          + ' --root <original-terrain-folder> --stage <new-private-folder>')
    return path


if __name__ == '__main__':
    import unreal
    export_selection(unreal)
