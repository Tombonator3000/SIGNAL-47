"""Prepare the existing station mesh for the back rooms and working checkout."""
from pathlib import Path
import sys
import json

import bpy
import bmesh
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from mathutils.kdtree import KDTree

ARGS = sys.argv[sys.argv.index('--') + 1:]
source, output = (Path(arg).resolve() for arg in ARGS[:2])
# MODEL-LIFT-20261207: --lift also writes the stripped variants and the removed parts (see lift_strip below); without it the
# output is exactly as before.
LIFT = '--lift' in ARGS[2:]
assert source.is_file() and output.suffix == '.fbx'
output.parent.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.open_mainfile(filepath=str(source))
obj = bpy.data.objects['Station']
pivot = json.loads((source.parent / 'placement.json').read_text())['three_world']
def local(x, height, z):
    return obj.matrix_world.inverted() @ Vector((x-pivot[0], pivot[2]-z, height-pivot[1]))

def move_roadside_sign():
    # The sign's shell and pole are baked into Station. The neon faces and
    # lamps are placed together by town.json, which supplies the same offset.
    config = Path(__file__).resolve().parents[2] / 'Config/Props/town.json'
    sign = next(prop for prop in json.loads(config.read_text())['props'] if prop['id'] == 'gasSignFaces')
    offset = sign['at'][0] - round(pivot[0], 4)
    low = local(7982.95, 4.10, 2042.31)
    high = local(7986.65, 11.80, 2041.69)
    mesh = bmesh.new()
    mesh.from_mesh(obj.data)
    faces = [face for face in mesh.faces if all(
        all(low[i] <= vertex.co[i] <= high[i] for i in range(3)) for vertex in face.verts)]
    assert faces, 'Original sign geometry missing'
    vertices = {vertex for face in faces for vertex in face.verts}
    # A partially selected bezel would stretch from the new position to the old one.
    assert {face for vertex in vertices for face in vertex.link_faces} == set(faces)
    assert min(vertex.co.z for vertex in vertices) < local(7984.80, 4.20, 2042.0).z
    assert max(vertex.co.z for vertex in vertices) > local(7984.80, 11.70, 2042.0).z
    shift = local(7984.80+offset, 4.209, 2042.0) - local(7984.80, 4.209, 2042.0)
    bmesh.ops.translate(mesh, vec=shift, verts=list(vertices))
    mesh.to_mesh(obj.data)
    mesh.free()
    print(f'Moved {len(faces)} roadside sign faces {offset:.2f} m towards the road', flush=True)

def remove_volume(west, east, south, north, bottom, top, materials=None):
    corners=(local(west,bottom,north),local(east,top,south))
    lo,hi=corners
    assert all(lo[i]<hi[i] for i in range(3))
    bm=bmesh.new()
    bm.from_mesh(obj.data)
    def eligible(face):
        return materials is None or obj.data.materials[face.material_index].name.split('.')[0] in materials

    def intersects(face):
        return all(max(v.co[i] for v in face.verts)>=lo[i]-.001
                   and min(v.co[i] for v in face.verts)<=hi[i]+.001 for i in range(3))
    for i in range(3):
        normal=Vector((0,0,0))
        normal[i]=1
        for coord in (lo[i],hi[i]):
            plane=Vector((0,0,0))
            plane[i]=coord
            faces=[face for face in bm.faces if eligible(face) and intersects(face)]
            geometry=set(faces)
            for face in faces:
                geometry.update(face.verts)
                geometry.update(face.edges)
            bmesh.ops.bisect_plane(bm,geom=list(geometry),dist=.00001,plane_co=plane,plane_no=normal)
    inside=[face for face in bm.faces
            if eligible(face) and all(lo[i]-.00001<=face.calc_center_median()[i]<=hi[i]+.00001 for i in range(3))]
    assert inside,(south,north)
    bmesh.ops.delete(bm,geom=inside,context='FACES')
    bmesh.ops.triangulate(bm,faces=[face for face in bm.faces if len(face.verts)>4])
    bm.to_mesh(obj.data)
    bm.free()
    print(f"Removed {len(inside)} faces from {south:.3f}–{north:.3f}",flush=True)

def cut(west,east,south,north,floor,height):
    remove_volume(west,east,south,north,floor-.008,floor+height)
    bm=bmesh.new()
    bm.from_mesh(obj.data)
    tree=BVHTree.FromBMesh(bm)
    try:
        for z in (south+.07,(south+north)*.5,north-.07):
            for dy in (.13,.6,1.4,1.97):
                a,b=local(west-.01,floor+dy,z),local(east+.01,floor+dy,z)
                hit=tree.ray_cast(a,(b-a).normalized(),(b-a).length)
                assert hit[0] is None,(z,dy,hit)
    finally:
        bm.free()

move_roadside_sign()

# Recess the former west-wall shop rack from the door, including the cut-off
# products and placard. Keep the structural wall outside the original portal cut.
remove_volume(7973.197,7973.91,2074.90,2076.72,5.435,8.31,{
    'M_ShelfCream','M_Channel','M_Pegboard','M_Goods','M_PackWhite','M_PackGold',
    'M_BagOrange','M_CanTop','M_Cardboard','M_PackRed','M_PackGreen','M_Paper',
})
cut(7972.84,7973.40,2066.98,2067.98,5.446,2.18)
cut(7972.84,7973.72,2075.135,2076.485,5.446,2.18)
cut(7972.84,7973.72,2083.855,2085.105,6.158,2.18)

# The working belt occupies the counter return. Keep its countertop and clear
# the baked jar, bell, lighter display and ticket spike from the working area.
remove_volume(7979.59,7980.90,2069.82,2070.45,6.394,6.74,{
    'M_BagBrown','M_BagYellow','M_Chrome','M_GlassClear','M_Goods',
    'M_PackGold','M_PaintRed','M_Paper','M_SteelDark',
})

# D327: Strip the 3 faceted baked countertop jars (pickled eggs, jerky sticks,
# penny candy at X~7979.58, Z 2071.85..2072.40) for 32-segment hero PBR replacements.
remove_volume(7979.45,7979.71,2071.73,2072.52,6.394,6.73,{
    'M_BagBlue','M_BagBrown','M_BagOrange','M_BagYellow','M_Brine',
    'M_GlassClear','M_PackGold','M_PackGreen','M_PackRed','M_PaintRed',
    'M_Paper','M_PickledEgg','M_SteelDark',
})

# Clear the former decorative phone and the original third gondola's east
# endcap stock. Its decks, back panel and edge channels stay in the mesh.
remove_volume(7982.35,7982.68,2073.745,2074.006,6.184,6.355,{'M_Black','M_Chrome'})
remove_volume(7977.439,7977.79,2072.499,2073.401,5.564,6.48,{'M_Goods','M_CanTop'})
# The flat advert on the end panel and the holder for the little oil card.
remove_volume(7977.439,7977.447,2072.52,2073.38,6.542,6.789,{'M_Goods','M_Paper'})
remove_volume(7977.69,7977.75,2072.79,2073.11,6.81,7.14,{'M_Goods','M_Paper'})
remove_volume(7977.689,7977.711,2072.849,2073.051,6.794,6.847,{'M_ShelfCream'})

# Check the approach volume beyond the hinge for old shelf fronts and the
# entire former placard, including its unprinted backing.
with_clear_faces=bmesh.new()
with_clear_faces.from_mesh(obj.data)
tree=BVHTree.FromBMesh(with_clear_faces)
for z in (2074.95,2075.20,2075.65,2076.56):
    for y in (5.70,6.455,7.25,7.51,7.60):
        a,b=local(7973.92,y,z),local(7973.31,y,z)
        assert tree.ray_cast(a,(b-a).normalized(),(b-a).length)[0] is None,(y,z)
with_clear_faces.free()

def round_stock_containers(bm,materials,low,high):
    """Subdivide and round existing label bands, glass and caps without replacing UVs."""
    radial={materials.index(name) for name in ('M_Goods','M_CanTop','M_GlassGreen','M_GlassBrown')}
    visited=set()
    edge_set=set()
    samples=[]
    pieces=0
    for f in bm.faces:
        if f.material_index not in radial or f.verts[0] in visited:
            continue
        if not all(all(low[i]<=v.co[i]<=high[i] for i in range(3)) for v in f.verts):
            continue
        shell=set(f.verts)
        pending=list(shell)
        while pending:
            v=pending.pop()
            for e in v.link_edges:
                other=e.other_vert(v)
                if other not in shell:
                    shell.add(other)
                    pending.append(other)
        visited.update(shell)
        if not 9<=len(shell)<=64 or any(f.material_index not in radial for v in shell for f in v.link_faces):
            continue
        if not all(all(low[i]<=v.co[i]<=high[i] for i in range(3)) for v in shell):
            continue
        width=max(v.co.x for v in shell)-min(v.co.x for v in shell)
        if not .035<width<.12:
            continue
        rings={}
        for v in shell:
            rings.setdefault(round(v.co.z,5),set()).add(v)
        if any(len(ring) not in (8,9) for ring in rings.values()):
            continue
        rounded=[]
        for ring in rings.values():
            centre=sum((v.co for v in ring),Vector((0.,0.,0.)))/len(ring)
            rim={v for v in ring if (v.co-centre).length>.012}
            if len(rim)!=8:
                continue
            radii=[(v.co-centre).length for v in rim]
            radius=sum(radii)/8.
            if max(radii)-min(radii)>.0015:
                continue
            chords={e for v in rim for e in v.link_edges
                    if e.other_vert(v) in rim and .65<e.calc_length()/radius<.9}
            if len(chords)==8:
                rounded.append((centre,radius,chords))
        if len(rounded)!=len(rings):
            continue
        pieces+=1
        for centre,radius,chords in rounded:
            for edge in chords:
                edge_set.add(edge)
                for t in (1./3.,2./3.):
                    point=edge.verts[0].co.lerp(edge.verts[1].co,t)
                    samples.append((point,centre+(point-centre).normalized()*radius))
    assert pieces>=150,pieces
    points=KDTree(len(samples))
    for i,(before,_) in enumerate(samples):
        points.insert(before,i)
    points.balance()
    split=bmesh.ops.subdivide_edges(bm,edges=list(edge_set),cuts=2,use_grid_fill=True)
    moved=set()
    for vertex in set(split['geom_inner']+split['geom_split']):
        if not isinstance(vertex,bmesh.types.BMVert):
            continue
        _,i,distance=points.find(vertex.co)
        if distance<.000025:
            vertex.co=samples[i][1]
            moved.add(vertex)
    assert len(moved)>=len(samples)*.98,(len(moved),len(samples))
    bm.normal_update()
    for f in {f for v in moved for f in v.link_faces}:
        if abs(f.normal.z)<.85:
            f.smooth=True
    print(f'Caliche retail detail: {pieces} cylindrical pieces rounded to 24 edges',flush=True)


def refine_sales_floor():
    """Soft edges on the existing stock and folded supports below the steel decks."""
    bm=bmesh.new()
    bm.from_mesh(obj.data)
    materials=[mat.name.split('.')[0] for mat in obj.data.materials]
    cream=materials.index('M_ShelfCream')
    channel=materials.index('M_Channel')
    goods=materials.index('M_Goods')
    board=materials.index('M_Cardboard')
    paper=materials.index('M_Paper')
    uv=bm.loops.layers.uv.active

    def folded_detail(origin,dims,material):
        made=bmesh.ops.create_cube(bm,size=1.)
        for vertex in made['verts']:
            vertex.co=origin+Vector([vertex.co[i]*dims[i] for i in range(3)])
        for face in {f for v in made['verts'] for f in v.link_faces}:
            face.material_index=material
            face.normal_update()
            axes=sorted(range(3),key=lambda i:abs(face.normal[i]))[:2]
            for loop in face.loops:
                loop[uv].uv=tuple((loop.vert.co[i]-origin[i])/dims[i]+.5 for i in axes)

    checked=set()
    parts=[]
    low=local(7973.35,5.51,2077.42)
    high=local(7977.73,7.56,2066.275)
    round_stock_containers(bm,materials,low,high)
    for face in bm.faces:
        mat=face.material_index
        if face in checked or mat not in (cream,channel,goods,board) or len(face.verts)!=4:
            continue
        if not all(all(low[i]<=v.co[i]<=high[i] for i in range(3)) for v in face.verts):
            continue
        neighbors={f for v in face.verts for f in v.link_faces}
        # The six faces of an isolated package or punched-steel part share eight vertices.
        vertices={v for f in neighbors for v in f.verts}
        shell={f for v in vertices for f in v.link_faces}
        checked.update(shell)
        if len(shell)!=6 or len(vertices)!=8 or any(f.material_index!=mat for f in shell):
            continue
        if not all(all(low[i]<=v.co[i]<=high[i] for i in range(3)) for v in vertices):
            continue
        edges={edge for f in shell for edge in f.edges}
        if len(edges)!=12 or not all(edge.is_manifold for edge in edges):
            continue
        lo=Vector([min(v.co[i] for v in vertices) for i in range(3)])
        hi=Vector([max(v.co[i] for v in vertices) for i in range(3)])
        size=hi-lo
        if mat==goods and not (.018<=min(size) and max(size)<.40):
            continue
        # Taped shipping cartons are the larger closed boxes on top of the gondolas.
        if mat==board and not (lo.z>=local(7975.,6.81,2070.).z and min(size)>.10 and max(size)<.50):
            continue
        parts.append((mat,edges,lo,hi))
    counts={goods:0,cream:0,channel:0,board:0}
    bevels={}
    for mat,edges,lo,hi in parts:
        radius=min(.0035 if mat==goods else .0028,min(hi-lo)*.20)
        radius=max(.0002,round(radius,4))
        bevels.setdefault(radius,[]).extend(edges)
        counts[mat]+=1
    for radius,edges in sorted(bevels.items()):
        result=bmesh.ops.bevel(bm,geom=edges,offset=radius,segments=2,
                              affect='EDGES',harden_normals=True)
        for face in result['faces']:
            face.smooth=True
    braces=0
    for mat,_,lo,hi in parts:
        size=hi-lo
        if mat==board:
            centre=(lo+hi)*.5
            centre.z=hi.z+.001
            folded_detail(centre,Vector((size.x*.92,.046,.003)),paper)
            for side in (-1,1):
                folded_detail(Vector((centre.x+side*(size.x*.5+.001),centre.y,hi.z-.036)),
                              Vector((.004,.046,.052)),paper)
        if mat!=cream or not (.012<size.z<.025 and min(size.x,size.y)>.23):
            continue
        # Fit the braces under the deck, inset from its edges and the stock above it.
        depth=int(size.x>size.y)
        width=1-depth
        for at in (lo[width]+.048,hi[width]-.048):
            origin=(lo+hi)*.5
            origin[width]=at
            origin.z=lo.z-.017
            dims=Vector((.016,.016,.04))
            dims[depth]=size[depth]-.09
            folded_detail(origin,dims,channel)
            braces+=1
    assert counts[goods]>=300 and counts[cream]>=30 and braces>=40,(counts,braces)
    bmesh.ops.triangulate(bm,faces=[face for face in bm.faces if len(face.verts)>4])
    bm.normal_update()
    bm.to_mesh(obj.data)
    bm.free()
    print(f'Caliche retail detail: {counts[goods]} packages, {counts[board]} taped cartons, {counts[cream]+counts[channel]} shelf parts, {braces} deck supports',flush=True)


refine_sales_floor()

FBX = dict(use_selection=True,object_types={'MESH'},apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',
           axis_up='Z',bake_anim=False,mesh_smooth_type='FACE',use_tspace=True,path_mode='AUTO',embed_textures=False)


def export(target, path):
    bpy.ops.object.select_all(action='DESELECT')
    target.select_set(True); bpy.context.view_layer.objects.active=target
    bpy.ops.export_scene.fbx(filepath=str(path),**FBX)


def remove_regular_pump(stripped=False):
    # A restored Freeform scene may already carry its separate REGULAR pump; keep it separate.
    # (MODEL-LIFT wave 2: on the stripped station the pump island's strip has already taken the REGULAR pump into
    # SM_CalicheOld_PumpRegular; then only what its material list left, if anything, goes here.)
    bm=bmesh.new(); bm.from_mesh(obj.data)
    p0,p1=local(7989.15,4.48,2053.01),local(7990.35,6.76,2051.79)
    pump_faces=[f for f in bm.faces if not obj.data.materials[f.material_index].name.startswith(('M_Concrete','M_CurbYellow')) and
                all(all(p0[i]<=v.co[i]<=p1[i] for i in range(3)) for v in f.verts)]
    assert stripped or len(pump_faces)>250
    if stripped: print(f'Lift strip: {len(pump_faces)} REGULAR pump faces left after PumpRegular removed for _NoRegularPump_Lift',flush=True)
    bmesh.ops.delete(bm,geom=pump_faces,context='FACES'); bm.to_mesh(obj.data); bm.free()


# MODEL-LIFT-20261207 (MODEL-PLAN.md, the integration agent's strip pass): the counter, the gondolas' shelves, the cooler wall and the
# ceiling channels leave the station mesh, each as its own SM_CalicheOld_<Part> in the station's own frame (the same object, the same
# material slots), so the game shows that old part again at its switch's 0 (S47CalicheLift). What goes is read from each model's
# Config/Props/caliche_lift/<name>.json "strip": boxes in three-world metres (local() above), with the materials to take, or for the
# cooler everything but its bottles. A face goes when all its corners lie in the union of its part's boxes that take its material;
# a face only partly inside stays and is counted as "straddling" (look at those numbers: each is a sliver left in the shop).
LIFT_CONFIG = Path(__file__).resolve().parents[2]/'Config/Props/caliche_lift'
LIFT_PARTS = (('counter','Counter'),('gondola','Gondola'),('cooler_wall','Cooler'),('tube_fixture','Tubes'),
              # wave 2 (8 Dec): the front door's old aluminium frame, the canopy, the pump island (its REGULAR pump as a part of its
              # own, PumpRegular, so the _NoRegularPump stations never show it again), and the baked goods inside the stocked sections
              ('doors','Doors'),('canopy','Canopy'),('pump_island','Pumps'),('pump_island','PumpRegular'),('goods','Goods'),
              # wave 5 (8 Dec, MODELS5): the service bay's old two-post lift (three boxes), the shop's baked extinguisher, FIRE sign and
              # mop bucket by the stair (ShopKit), and the forecourt's red soda box (SodaMachine)
              ('car_lift','CarLift'),('janitor_kit','ShopKit'),('soda_machine','SodaMachine'),
              # and the bay's loose kit (bay_kit: bench, pegboard and tools, tool chest, tyre stacks, drum, pump and compressor, creeper)
              ('bay_kit','BayKit'),
              # wave 6 (8 Dec, SIGNS): the shop window's old white frame, its glass, the slider's rails and speaker and the old tray
              # (storefront.json: two boxes), and the old roadside sign's foot, pole and cabinets as moved to the road by
              # move_roadside_sign() above (station_signs.json: one box, the moved one; the neon signs take nothing)
              ('storefront','StoreFront'),('station_signs','StationSigns'))

# MODEL-LIFT wave 2, stock slice 2: the baked goods on the shelves the game stocks (FS47MidnightShelves) leave the station as
# SM_CalicheOld_Goods, because S47CalicheLift draws each facing's real count there as instanced units. The same shelves as the game
# finds (S47MidnightStation.cpp SectionMarks, S47CalicheLift::FitGondolaCap and FitCooler): the east caps of gondola A (MOTOR, centre
# z 2068.75) and B (SNACKS, 2070.85) over the three old decks (.12, .44, .76; STOCK-DESIGN.md 11: x 7977.439 to 7977.79, height
# 5.564 to 6.48, the box line 118 already clears on gondola C for the grocery), and the one cooler shelf the COOLER facing is on (the
# wire level nearest the old deck .985, behind the door nearest z 2069.70, the lower z at a tie). Goods take only faces no earlier
# part took, so a shelf's own wires stay with the cooler. Every other shelf (the gondolas' sides, B's top deck, the other 19 cooler
# shelves, the south wall rack where TRAVEL is, the candy racks) keeps its baked goods.
GOODS_MATERIALS={'M_Goods','M_Cardboard','M_PackWhite','M_BagOrange','M_PackGold','M_CanTop','M_GlassBrown','M_GlassGreen',
                 'M_PackGreen','M_PackRed'}
GOODS_COOLER_AIM_Z,GOODS_COOLER_OLD_DECK=2069.70,.985


def goods_boxes(gondola,cooler):
    """[(label, lo3, hi3, materials)] in three-world metres"""
    rows=[]
    for run,label in (('A','MOTOR'),('B','SNACKS')):
        decks=[d for d in gondola['runs'][run]['decks'] if d['id'].split('-')[1]=='E']
        z0=min(d['first_facing_front_left_three_world'][2] for d in decks)
        z1=max(d['first_facing_front_left_three_world'][2]+d['facings']*d['facing_width'] for d in decks)
        rows.append((label+' cap '+run,(7977.42,5.550,z0-.035),(7977.82,6.650,z1+.035),GOODS_MATERIALS))
    shelves=cooler['shelves']
    levels=shelves['levels_above_floor_m']
    level=min(range(len(levels)),key=lambda i:abs(levels[i]-GOODS_COOLER_OLD_DECK))
    floor=cooler['floor_y']
    best=min((e for e in shelves['instances'] if e['level']==level),key=lambda e:(round(abs(e['at_town_m'][2]-GOODS_COOLER_AIM_Z),6),e['at_town_m'][2]))
    x,_,z=best['at_town_m']; half_w=shelves['size_m']['width']*.5; half_d=shelves['size_m']['depth']*.5
    top=levels[level+1] if level+1<len(levels) else levels[level]+shelves['clear_height_m'][level]
    rows.append((f'COOLER door {best["door"]} shelf {level}',(8000+x-half_d,floor+levels[level]-.02,z-half_w),(8000+x+half_d,floor+top-.02,z+half_w),
                 set(cooler['strip']['keep_materials'])|{'M_Wire'}))
    return rows


def lift_boxes():
    """{part: [(label, lo, hi, take, keep)]}: lo/hi in the station's local frame; take a set of materials or None (all but keep)."""
    def box(lo3,hi3):
        a,b=local(*lo3),local(*hi3)
        return Vector([min(a[i],b[i]) for i in range(3)]),Vector([max(a[i],b[i]) for i in range(3)])
    plan={}
    for name,part in LIFT_PARTS:
        cfg=json.loads((LIFT_CONFIG/(name+'.json')).read_text())
        rows=[]
        strip=cfg.get('strip')
        def regular(row):
            # the pump island's REGULAR pump box: the short one over today's remove_regular_pump spot (z 2052.4), not the island's
            b=row['box_three_world_m']; return b['z'][0]<2052.4<b['z'][1] and b['z'][1]-b['z'][0]<2. and b['x'][0]<7989.75<b['x'][1]
        if name in ('counter','car_lift','janitor_kit','soda_machine','bay_kit','storefront'):
            for row in strip:
                b=row['box_three_world_m']
                rows.append((row.get('what','box'),*box((b['x'][0],b['y'][0],b['z'][0]),(b['x'][1],b['y'][1],b['z'][1])),set(row['materials']),set()))
        elif name=='cooler_wall':
            b=strip['box_three_world_m']
            rows.append(('cooler',*box((b['x'][0],b['y'][0],b['z'][0]),(b['x'][1],b['y'][1],b['z'][1])),None,set(strip['keep_materials'])))
        elif name=='gondola':
            for run,row in sorted(cfg['runs'].items()):
                b=row['strip']['box_three_world']
                rows.append(('run '+run,*box(b['min'],b['max']),set(row['strip']['materials']),set()))
        elif name=='tube_fixture':
            for row in strip:
                rows.append((row['id'],*box(row['min_three_world'],row['max_three_world']),{row['material']},set()))
        elif name=='doors':
            for row in strip:
                b=row['box_three_world_m']
                rows.append((row.get('what','box'),*box((b['x'][0],b['y'][0],b['z'][0]),(b['x'][1],b['y'][1],b['z'][1])),set(row['materials']),set()))
        elif name in ('canopy','station_signs'):
            for row in strip:
                rows.append((row['id'],*box(row['min_three_world'],row['max_three_world']),set(row['materials']),set()))
        elif name=='pump_island':
            for row in strip:
                if regular(row)!=(part=='PumpRegular'): continue
                b=row['box_three_world_m']
                rows.append((row.get('what','box')[:40],*box((b['x'][0],b['y'][0],b['z'][0]),(b['x'][1],b['y'][1],b['z'][1])),set(row['materials']),set()))
        elif name=='goods':
            for label,lo3,hi3,mats in goods_boxes(json.loads((LIFT_CONFIG/'gondola.json').read_text()),json.loads((LIFT_CONFIG/'cooler_wall.json').read_text())):
                rows.append((label,*box(lo3,hi3),set(mats),set()))
        assert rows,name
        plan[part]=rows
    return plan


def lift_strip():
    """Strip the lift parts from obj.data, write SM_CalicheOld_<Part>.fbx beside output; returns {part: faces taken}."""
    plan=lift_boxes()
    names=[(m.name.split('.')[0] if m else '') for m in obj.data.materials]
    bm=bmesh.new(); bm.from_mesh(obj.data); bm.faces.ensure_lookup_table()
    tol=.001
    def inside(co,lo,hi): return all(lo[i]-tol<=co[i]<=hi[i]+tol for i in range(3))
    def takes(row,mat): return (mat in row[3]) if row[3] is not None else (mat not in row[4])
    taken={}; owner={}
    for part,rows in plan.items():
        faces=set(); straddle=0; per={row[0]:0 for row in rows}
        for f in bm.faces:
            if part=='Goods' and f.index in owner: continue  # (goods take only what no earlier part took)
            mat=names[f.material_index]
            fitting=[row for row in rows if takes(row,mat)]
            if not fitting: continue
            hits=[all(inside(v.co,row[1],row[2]) for v in f.verts) for row in fitting]
            corners=[any(inside(v.co,row[1],row[2]) for row in fitting) for v in f.verts]
            centre=f.calc_center_median()
            if all(corners) and any(inside(centre,row[1],row[2]) for row in fitting):
                faces.add(f.index)
                for row,hit in zip(fitting,hits):
                    if hit: per[row[0]]+=1; break
            elif any(corners):
                straddle+=1
        if part=='Cooler':
            # the cooler box takes everything but the bottles; small wire islands (caps, the plan's note) stay with the bottles
            islands=[]; seen=set()
            for index in sorted(faces):
                if index in seen: continue
                stack=[bm.faces[index]]; island=[]
                while stack:
                    f=stack.pop()
                    if f.index in seen or f.index not in faces: continue
                    seen.add(f.index); island.append(f)
                    stack.extend(g for v in f.verts for g in v.link_faces if g.index not in seen)
                islands.append(island)
            for island in islands:
                pts=[v.co for f in island for v in f.verts]
                size=max(max(p[i] for p in pts)-min(p[i] for p in pts) for i in range(3))
                if size<.06 and all(names[f.material_index]=='M_Wire' for f in island):
                    faces.difference_update(f.index for f in island)
        for index in faces:
            assert index not in owner,('face claimed twice',part,owner.get(index))
            owner[index]=part
        assert faces,('nothing to strip',part)  # (a wave-2 box that finds nothing stops here too: look at its config before import)
        taken[part]=faces
        print(f'Lift strip {part}: {len(faces)} faces ({", ".join(f"{k} {v}" for k,v in per.items())}), {straddle} straddling a box edge (left in the station)',flush=True)
    for part,faces in taken.items():
        piece=obj.copy(); piece.data=obj.data.copy(); piece.name='SM_CalicheOld_'+part
        bpy.context.scene.collection.objects.link(piece)
        pb=bmesh.new(); pb.from_mesh(piece.data); pb.faces.ensure_lookup_table()
        bmesh.ops.delete(pb,geom=[f for f in pb.faces if f.index not in faces],context='FACES')
        pb.to_mesh(piece.data); pb.free()
        export(piece,output.with_name(piece.name+'.fbx'))
        print(f'Lift old part {piece.name}: {len(piece.data.polygons)} faces, {len(piece.data.materials)} slots, in the station frame',flush=True)
        mesh=piece.data; bpy.data.objects.remove(piece); bpy.data.meshes.remove(mesh)
    bmesh.ops.delete(bm,geom=[bm.faces[i] for i in sorted(owner)],context='FACES')
    bm.to_mesh(obj.data); bm.free()
    return {part:len(faces) for part,faces in taken.items()}


obj.name='SM_CalicheBackyard'
export(obj,output)
if LIFT:
    full=obj.data.copy()
    counts=lift_strip()
    obj.name='SM_CalicheBackyard_Lift'
    export(obj,output.with_name(obj.name+'.fbx'))
    remove_regular_pump(stripped='PumpRegular' in counts)
    obj.name='SM_CalicheBackyard_NoRegularPump_Lift'
    export(obj,output.with_name(obj.name+'.fbx'))
    stripped=obj.data; obj.data=full; bpy.data.meshes.remove(stripped)
    print(f'Lift strip done: {counts}; SM_CalicheBackyard_Lift and _NoRegularPump_Lift written beside {output.name}',flush=True)
    obj.name='SM_CalicheBackyard'
remove_regular_pump()
obj.name='SM_CalicheBackyard_NoRegularPump'
export(obj,output.with_name(obj.name+'.fbx'))
