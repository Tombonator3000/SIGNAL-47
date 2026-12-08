"""Previews of the station signs standing at their places (collection "assembly" in station_signs.blend), with Tom's
station, an apron and the road as the stage. The stage is read from ~/Assets/signal47-free/own/gas_station (read only);
the old roadside sign is cut out of the stage's copy with the same box the config gives as `strip`, and what the box
took is written to strip_check.json.

Called by build_signs.py (--preview DIR), or alone on the saved file:
  blender -b OUTDIR/station_signs.blend -P preview_signs.py -- DIR [view,view,...]

Cameras stand where a player or a driver is: on the road 60, 25 and 8 m north of the pole, 60 m south of it, at the
pumps, on the stoop. Cycles on the CPU, 960 x 540, each view time-boxed.
"""
import bpy, bmesh, sys, os, math, time, json
from mathutils import Vector

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import signs_spec as SP
import signs_geo as G

SRC = os.path.expanduser('~/Assets/signal47-free/own/gas_station')
SIGN = (SP.POLE_AT[0], 10.6, SP.POLE_AT[2])
# name: (camera three-world, target three-world, lens mm, night, exposure)
VIEWS = {
    'road60_day': ((7998.2, 5.55, 1982.0), SIGN, 26, False, 0.0),
    'road25_day': ((7998.2, 5.55, 2017.0), (7993.15, 9.6, 2042.0), 22, False, 0.0),
    'road8_day': ((7998.2, 5.55, 2034.0), (7993.3, 8.6, 2042.0), 15, False, 0.0),
    'road60_night': ((7998.2, 5.55, 1982.0), SIGN, 26, True, 0.0),
    'road25_night': ((7998.2, 5.55, 2017.0), (7993.15, 9.6, 2042.0), 22, True, 0.0),
    'road8_night': ((7998.2, 5.55, 2034.0), (7993.3, 8.6, 2042.0), 15, True, 0.0),
    'south60_day': ((8001.8, 7.2, 2102.0), (7993.15, 10.2, 2042.0), 30, False, 0.0),
    'south25_night': ((8001.8, 5.9, 2067.0), (7993.15, 9.6, 2042.0), 22, True, 0.0),
    'fascia_pumps_day': ((7988.3, 6.25, 2056.5), (7983.7, 9.3, 2069.5), 20, False, 0.0),
    'fascia_pumps_night': ((7988.3, 6.25, 2056.5), (7983.7, 9.3, 2069.5), 20, True, 0.0),
    'fascia_road_day': ((7997.5, 5.9, 2071.0), (7983.7, 8.6, 2072.5), 20, False, 0.0),
    'fascia_road_night': ((7997.5, 5.9, 2071.0), (7983.7, 8.6, 2072.5), 20, True, 0.0),
    'fascia_near_day': ((7987.2, 6.5, 2068.6), (7983.7, 9.6, 2070.6), 24, False, 0.0),
    'door_day': ((7984.55, 7.02, 2068.75), (7983.03, 7.15, 2068.1), 32, False, 0.3),
    'toppers_night': ((7993.3, 5.95, 2046.3), (7989.75, 7.75, 2055.0), 22, True, 0.0),
    'toppers_day': ((7992.6, 6.0, 2049.0), (7989.75, 7.9, 2054.2), 26, False, 0.8),
    'air_day': ((7993.4, 6.2, 2064.2), (7989.75, 6.5, 2061.7), 30, False, 0.5),
    'bay_day': ((7989.6, 6.9, 2080.6), (7982.7, 7.3, 2084.2), 20, False, 0.0),
    'aframe_day': ((7986.5, 6.9, 2077.6), (7984.6, 5.8, 2079.8), 32, False, 0.0),
    'pole_base_day': ((7990.4, 5.85, 2044.6), (7993.0, 5.5, 2042.0), 24, False, 0.0),
    'pole_base_near_day': ((7992.3, 5.85, 2043.6), (7993.1, 4.85, 2042.0), 28, False, 0.0),
    'pole_up_day': ((7992.2, 5.85, 2047.5), (7993.15, 9.9, 2042.0), 20, False, 0.0),
    'pole_up_night': ((7994.3, 5.85, 2036.0), (7993.15, 9.9, 2042.0), 20, True, 0.0),
    'shingle_day': ((7991.9, 5.85, 2045.2), (7992.65, 6.6, 2042.0), 40, False, 0.0),
}


def P(tw):
    return Vector((tw[0] - SP.STATION_AT[0], SP.STATION_AT[2] - tw[2], tw[1] - SP.STATION_AT[1]))


def look(cam, at, to):
    cam.location = at
    cam.rotation_euler = (Vector(to) - Vector(at)).to_track_quat('-Z', 'Y').to_euler()


def flat(name, colour, rough=0.9):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*colour, 1)
    b.inputs['Roughness'].default_value = rough
    return m


def stage(out_dir):
    col = bpy.data.collections.new('stage')
    bpy.context.scene.collection.children.link(col)
    report = {}
    path = os.path.join(SRC, 's47_gas_station.blend')
    names = ['Station', 'CanopyTubes', 'Door', 'RollUp', 'InsideTubes']
    with bpy.data.libraries.load(path, link=False) as (src, dst):
        dst.objects = [n for n in names if n in src.objects]
    for ob in dst.objects:
        if ob is not None:
            col.objects.link(ob)
    st = bpy.data.objects.get('Station')
    if st:
        # the strip box, tried on Tom's unmoved source: everything of the old sign must go, nothing else
        lo3, hi3 = SP.STRIP_SOURCE['min_three_world'], SP.STRIP_SOURCE['max_three_world']
        a, b = st.matrix_world.inverted() @ P(lo3), st.matrix_world.inverted() @ P(hi3)
        lo = [min(a[k], b[k]) - 1e-3 for k in range(3)]
        hi = [max(a[k], b[k]) + 1e-3 for k in range(3)]
        bm = bmesh.new()
        bm.from_mesh(st.data)
        names_m = [(m.name.split('.')[0] if m else '') for m in st.data.materials]
        take, per, straddle = [], {}, {}
        for f in bm.faces:
            ins = [all(lo[k] <= v.co[k] <= hi[k] for k in range(3)) for v in f.verts]
            mat = names_m[f.material_index]
            if all(ins):
                take.append(f)
                per[mat] = per.get(mat, 0) + len(f.verts) - 2
            elif any(ins):
                straddle[mat] = straddle.get(mat, 0) + 1
        report = {'box': SP.STRIP_SOURCE, 'faces_taken': len(take), 'triangles_by_material': per, 'faces_straddling_by_material': straddle,
                  'materials_listed': SP.STRIP[0]['materials'], 'unlisted_taken': sorted(set(per) - set(SP.STRIP[0]['materials']))}
        bmesh.ops.delete(bm, geom=take, context='FACES')
        bm.to_mesh(st.data)
        bm.free()
        with open(os.path.join(out_dir, 'strip_check.json'), 'w') as fh:
            json.dump(report, fh, indent=1)
    # the apron as Town.ts drapes it, the road, the land
    sys.path.insert(0, os.path.join(SRC, 'src'))
    try:
        import gs_ground
        AX, AZ, AY = gs_ground.AX, gs_ground.AZ, gs_ground.AY
    except Exception:
        AX, AZ, AY = [-17.6, -5.6], [2040, 2090], [[4.26, 4.26], [5.8, 5.8]]
    verts, faces = [], []
    for j, z in enumerate(AZ):
        for i, x in enumerate(AX):
            verts.append(tuple(P((8000 + x, AY[j][i] - 0.012, z))))
    nx = len(AX)
    for j in range(len(AZ) - 1):
        for i in range(nx - 1):
            faces.append((j * nx + i, (j + 1) * nx + i, (j + 1) * nx + i + 1, j * nx + i + 1))

    def mesh(name, v, f, mat):
        me = bpy.data.meshes.new(name)
        me.from_pydata(v, [], f)
        ob = bpy.data.objects.new(name, me)
        me.materials.append(mat)
        col.objects.link(ob)
        return ob
    mesh('apron', verts, faces, flat('stage_concrete', (0.42, 0.40, 0.36)))
    # the road and its shoulders follow the apron's east edge
    rv, rf = [], []
    for j, z in enumerate([1900] + list(AZ) + [2200]):
        y = AY[max(0, min(len(AZ) - 1, j - 1))][-1]
        for x in (-5.6, -3.7, 3.7, 9.0):
            rv.append(tuple(P((8000 + x, y - 0.012, z))))
    for j in range(len(AZ) + 1):
        for i in range(3):
            rf.append((j * 4 + i, (j + 1) * 4 + i, (j + 1) * 4 + i + 1, j * 4 + i + 1))
    road = mesh('road', rv, rf, flat('stage_dirt', (0.36, 0.29, 0.22)))
    road.data.materials.append(flat('stage_asphalt', (0.10, 0.10, 0.105), 0.8))
    for k, f in enumerate(road.data.polygons):
        f.material_index = 1 if k % 3 == 1 else 0
    lv, lf = [], []
    for j, z in enumerate([1900] + list(AZ) + [2200]):
        y0 = AY[max(0, min(len(AZ) - 1, j - 1))][0]
        for x, dy in ((-80.0, -0.2), (-17.6, 0.0)):
            lv.append(tuple(P((8000 + x, y0 - 0.06 + dy, z))))
    for j in range(len(AZ) + 1):
        lf.append((j * 2, (j + 1) * 2, (j + 1) * 2 + 1, j * 2 + 1))
    mesh('land', lv, lf, bpy.data.materials['stage_dirt'])
    # north of the apron (z < 2040) the land between the shop side and the road
    mesh('land_north', [tuple(P(p)) for p in ((7982.4, 4.14, 1900), (7994.4, 4.25, 1900), (7994.4, 4.25, 2040), (7982.4, 4.14, 2040))], [(0, 1, 2, 3)], bpy.data.materials['stage_dirt'])
    mesh('land_south', [tuple(P(p)) for p in ((7982.4, 5.82, 2090), (7994.4, 5.82, 2090), (7994.4, 5.82, 2200), (7982.4, 5.82, 2200))], [(0, 1, 2, 3)], bpy.data.materials['stage_dirt'])
    return col, report


def lights():
    night = bpy.data.collections.new('night')
    day = bpy.data.collections.new('day')
    for c in (night, day):
        bpy.context.scene.collection.children.link(c)
    # the canopy's eight fixtures (town.json gasCanopyTubes), warm white
    for x in (7987.65, 7991.85):
        for z in (2048.10, 2052.35, 2057.65, 2061.90):
            ld = bpy.data.lights.new('tube', 'AREA')
            ld.shape, ld.size, ld.size_y = 'RECTANGLE', 0.26, 2.3
            ld.color, ld.energy = (1.0, 0.88, 0.70), 95.0
            ob = bpy.data.objects.new('tube', ld)
            ob.location = P((x, 8.56, z))
            night.objects.link(ob)
    # the four goosenecks: a spot at each mouth, looking where the shade looks
    mouth, aim = G.goose_aim()
    for pl in SP.PLACEMENTS:
        if 'gooseneck' not in pl['id']:
            continue
        at = SP.place(mouth, pl['at'], pl['yaw'])
        to = SP.place((mouth[0] + aim[0], mouth[1] + aim[1], mouth[2] + aim[2]), pl['at'], pl['yaw'])
        ld = bpy.data.lights.new('goose', 'SPOT')
        ld.spot_size, ld.spot_blend, ld.shadow_soft_size = math.radians(125), 0.5, 0.03
        ld.color, ld.energy = (1.0, 0.80, 0.55), 55.0
        ob = bpy.data.objects.new('goose', ld)
        look(ob, P(at), P(to))
        night.objects.link(ob)
    # the shop's windows, and a street lamp up the road
    win = bpy.data.lights.new('window', 'AREA')
    win.shape, win.size, win.size_y, win.color, win.energy = 'RECTANGLE', 4.4, 1.6, (1.0, 0.86, 0.66), 260.0
    wo = bpy.data.objects.new('window', win)
    look(wo, P((7983.2, 7.0, 2073.0)), P((7990.0, 6.0, 2073.0)))
    night.objects.link(wo)
    sd = bpy.data.lights.new('sodium', 'POINT')
    sd.color, sd.energy, sd.shadow_soft_size = (1.0, 0.52, 0.17), 9000.0, 0.25
    so = bpy.data.objects.new('sodium', sd)
    so.location = P((8005.0, 12.5, 2026.0))
    night.objects.link(so)
    sun = bpy.data.lights.new('sun', 'SUN')
    sun.energy, sun.angle = 3.4, math.radians(1.5)
    su = bpy.data.objects.new('sun', sun)
    # mid-morning: the sun in the south-east, so the shop front, the pole's road side and face A are lit
    look(su, Vector((0, 0, 0)) + Vector((0.55, -0.62, 0.62)) * 10, Vector((0, 0, 0)))
    day.objects.link(su)
    return night, day


def world(night):
    sc = bpy.context.scene
    w = sc.world or bpy.data.worlds.new('World')
    sc.world = w
    w.use_nodes = True
    bg = w.node_tree.nodes['Background']
    bg.inputs['Color'].default_value = (0.012, 0.016, 0.035, 1) if night else (0.50, 0.66, 0.92, 1)
    bg.inputs['Strength'].default_value = 0.10 if night else 1.0


def glow(night):
    """Lit faces by night; by day the tubes are off and the faces are plain plastic."""
    for m in bpy.data.materials:
        if 'glow' in m and m.use_nodes:
            m.node_tree.nodes['Principled BSDF'].inputs['Emission Strength'].default_value = m['glow'] if night else 0.0
        if not night and m.name.split('.')[0] in ('M_TubeLens', 'M_TubeBody', 'M_SignWhite', 'M_SignRed', 'M_SignBlue', 'M_InTube', 'M_CoolerLit'):
            pass


def render_all(out_dir, views=None, log=print, report_dir=None):
    os.makedirs(out_dir, exist_ok=True)
    sc = bpy.context.scene
    _, rep = stage(report_dir or out_dir)
    log('stage; strip box took', json.dumps(rep.get('triangles_by_material')), 'straddling', json.dumps(rep.get('faces_straddling_by_material')), 'unlisted', rep.get('unlisted_taken'))
    night, day = lights()
    cd = bpy.data.cameras.new('cam')
    cam = bpy.data.objects.new('cam', cd)
    sc.collection.objects.link(cam)
    sc.camera = cam
    cd.clip_start, cd.clip_end = 0.05, 600
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = 72
    sc.cycles.use_denoising = True
    sc.cycles.time_limit = 11.0
    sc.cycles.max_bounces = 4
    sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = 960, 540, 100
    sc.render.image_settings.file_format = 'PNG'
    try:
        sc.view_settings.view_transform = 'AgX'
    except TypeError:
        pass
    for name, (at, to, lens, is_night, exposure) in VIEWS.items():
        if views and name not in views:
            continue
        t0 = time.time()
        night.hide_render, day.hide_render = not is_night, is_night
        world(is_night)
        glow(is_night)
        sc.view_settings.exposure = (-0.6 if is_night else -0.5) + exposure
        cd.lens = lens
        look(cam, P(at), P(to))
        sc.render.filepath = os.path.join(out_dir, name + '.png')
        bpy.ops.render.render(write_still=True)
        log('preview', name, '%.1f s' % (time.time() - t0))


if __name__ == '__main__':
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    render_all(os.path.abspath(argv[0]) if argv else os.path.join(HERE, 'preview'), argv[1].split(',') if len(argv) > 1 else None)
