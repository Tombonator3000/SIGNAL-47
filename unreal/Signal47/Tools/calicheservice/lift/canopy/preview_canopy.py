"""Previews of the assembled canopy (collection "assembly" in canopy.blend), from where the player stands.

Called by build_canopy.py (--preview DIR), or alone on the saved file:
  blender -b OUTDIR/canopy.blend -P preview_canopy.py -- DIR [view,view,...]

Night views: the lenses' own glow, one warm-white area lamp under each fixture (the game's rect lights, L-04's colour),
a sodium street lamp from the road side, a little sky. Cycles on the CPU, 960 x 540, each view time-boxed.
"""
import bpy, sys, os, math, time
from mathutils import Vector

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import canopy_spec as SP

GROUND = 4.35 - SP.SOF                       # the apron under the canopy, in the deck's frame (about -4.41)
EYE = GROUND + 1.70
# name: (camera, target, lens mm, night, exposure)
VIEWS = {
    'forecourt_eye': ((2.9, -8.3, EYE), (-0.6, 1.5, -1.0), 20, True, 0.0),             # in the east lane, looking along it
    'road': ((17.0, -21.0, EYE - 0.25), (0.5, -0.5, -1.6), 30, True, 0.0),             # from the shoulder, as forplass-veien
    'soffit_up': ((0.9, -3.6, EYE), (1.7, -6.4, 0.0), 22, True, 0.0),                  # looking up at a fixture, the collar, the pipe
    'column_base': ((1.45, -7.0, EYE), (0.05, -6.0, GROUND + 0.75), 35, True, 0.6),    # the south post's foot from standing height
    'fascia_sign': ((10.5, -2.5, EYE), (4.0, -0.2, 0.25), 40, True, 0.0),              # the lit sign box from the forecourt's edge
    'day_threequarter': ((13.0, -17.0, EYE), (0.0, -1.0, -1.4), 28, False, 0.0),       # plain daylight, to read the paint
    'day_column': ((1.2, -7.3, GROUND + 1.0), (0.0, -6.0, GROUND + 0.6), 35, False, 0.0),
    'day_soffit': ((0.9, -3.6, EYE), (1.7, -6.4, 0.0), 22, False, 0.0),
}


def look(cam, at, to):
    cam.location = at
    d = Vector(to) - Vector(at)
    cam.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()


def flat(name, colour, rough=0.85):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*colour, 1)
    b.inputs['Roughness'].default_value = rough
    return m


def stage():
    """The apron, the island and two pump-sized boxes, so the light has something to fall on."""
    col = bpy.data.collections.new('stage')
    bpy.context.scene.collection.children.link(col)

    def mesh(name, verts, faces, mat):
        me = bpy.data.meshes.new(name)
        me.from_pydata(verts, [], faces)
        ob = bpy.data.objects.new(name, me)
        me.materials.append(mat)
        col.objects.link(ob)
        return ob
    conc = flat('stage_concrete', (0.22, 0.21, 0.19))
    mesh('apron', [(-40, -45, GROUND), (40, -45, GROUND), (40, 45, GROUND), (-40, 45, GROUND)], [(0, 1, 2, 3)], conc)
    zn, zs = SP.ISLAND_TOP[0] - SP.SOF, SP.ISLAND_TOP[1] - SP.SOF
    y0, y1 = -(2063.4 - 2055.0), -(2046.6 - 2055.0)
    isl = [(-0.8, y0, zs + 0.03), (0.8, y0, zs + 0.03), (0.8, y1, zn - 0.03), (-0.8, y1, zn - 0.03),
           (-0.8, y0, GROUND), (0.8, y0, GROUND), (0.8, y1, GROUND), (-0.8, y1, GROUND)]
    mesh('island', isl, [(0, 1, 2, 3), (4, 5, 1, 0), (5, 6, 2, 1), (6, 7, 3, 2), (7, 4, 0, 3)], flat('stage_island', (0.42, 0.40, 0.36)))
    for i, (py, c) in enumerate(((2.6, (0.5, 0.12, 0.1)), (-2.6, (0.14, 0.32, 0.2)))):
        zb = zn + (zs - zn) * (y1 - py) / (y1 - y0)
        v = [(x, py + y, z) for z in (zb, zb + 1.65) for (x, y) in ((-0.28, -0.42), (0.28, -0.42), (0.28, 0.42), (-0.28, 0.42))]
        mesh('pump%d' % i, v, [(4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], flat('stage_pump%d' % i, c, 0.5))
    return col


def lights():
    night = bpy.data.collections.new('night')
    day = bpy.data.collections.new('day')
    for c in (night, day):
        bpy.context.scene.collection.children.link(c)
    for fx in SP.FIXTURES:
        x, y, z = SP.to_blender(fx['town'], SP.DECK_PIVOT_TOWN)
        ld = bpy.data.lights.new('tube', 'AREA')
        ld.shape, ld.size, ld.size_y = 'RECTANGLE', 0.26, 2.3
        ld.color = (1.0, 0.88, 0.70)
        ld.energy = 0.0 if 'HalfDead' in fx['lamp'] else 95.0
        if 'HalfDead' in fx['lamp']:
            ld.energy = 50.0
        ob = bpy.data.objects.new('tube', ld)
        ob.location = (x, y, z - 0.165)
        night.objects.link(ob)
    sd = bpy.data.lights.new('sodium', 'POINT')
    sd.color, sd.energy, sd.shadow_soft_size = (1.0, 0.52, 0.17), 6000.0, 0.25
    so = bpy.data.objects.new('sodium', sd)
    so.location = (15.0, -13.0, GROUND + 8.0)
    night.objects.link(so)
    sun = bpy.data.lights.new('sun', 'SUN')
    sun.energy, sun.angle = 3.2, math.radians(2.0)
    su = bpy.data.objects.new('sun', sun)
    su.rotation_euler = (math.radians(58), 0, math.radians(125))
    day.objects.link(su)
    return night, day


def world(night):
    sc = bpy.context.scene
    w = sc.world or bpy.data.worlds.new('World')
    sc.world = w
    w.use_nodes = True
    bg = w.node_tree.nodes['Background']
    bg.inputs['Color'].default_value = (0.012, 0.016, 0.035, 1) if night else (0.55, 0.68, 0.9, 1)
    bg.inputs['Strength'].default_value = 0.12 if night else 1.1


def render_all(out_dir, views=None, log=print):
    os.makedirs(out_dir, exist_ok=True)
    sc = bpy.context.scene
    stage()
    night, day = lights()
    cd = bpy.data.cameras.new('cam')
    cam = bpy.data.objects.new('cam', cd)
    sc.collection.objects.link(cam)
    sc.camera = cam
    cd.clip_start, cd.clip_end = 0.05, 300
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = 96
    sc.cycles.use_denoising = True
    sc.cycles.time_limit = 20.0
    sc.cycles.max_bounces = 5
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
        sc.view_settings.exposure = (-0.9 if is_night else -0.4) + exposure
        cd.lens = lens
        look(cam, at, to)
        sc.render.filepath = os.path.join(out_dir, name + '.png')
        bpy.ops.render.render(write_still=True)
        log('preview', name, '%.1f s' % (time.time() - t0))


if __name__ == '__main__':
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    render_all(os.path.abspath(argv[0]) if argv else os.path.join(HERE, 'preview'), argv[1].split(',') if len(argv) > 1 else None)
