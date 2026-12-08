"""Noedlys og EXIT-skilt til Caliche Night Shift (boelge 5, `exit_light`).

  <venv>/bin/python paint_exit.py UT/work          (trykkarket, uten Blender)
  q.py blender -b --factory-startup -P build_exit_light.py -- UT [geo] [nopreview]

Seks mesh, ett 2K-sett (T_CalicheLift_ExitLight_*), fire materialspor (M_CalicheLift_ExitLight, M_ExitFace,
M_LampLens, M_Pilot). Alt bygges fra tallene i exit_spec.py. Akser: x hoeyre, vegg y = 0, front -y, z opp.
"""
import bpy, sys, os, json, math
from math import pi, sin, cos, radians
from mathutils import Vector, Euler

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import kit as K
import exit_spec as X

ARGV = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
OUT = os.path.abspath(ARGV[0])
GEO = 'geo' in ARGV; NOPREV = 'nopreview' in ARGV
K.CFG.update(atlas=2048, tex=X.TEX, main=X.MAT, out=OUT, tag='exit_light', panel_k=1.5,
             panel_ks=dict(red=.6, down=.8, unit_front=2.4, combo_face=1.7, exit_face=1.4, lens=1.5))
P = 'SM_CalicheLift_'
WALLPAINT = (.62, .55, .40)
K.MATDEF.update(
    paint=dict(col=(.66, .65, .57), rough=.42, wear=.50, dust=.85, wearcol=(.23, .22, .21), wearrough=.45, overpaint=('y', .011, WALLPAINT)),
    paint_c=dict(col=(.66, .65, .57), rough=.42, wear=.50, dust=.85, wearcol=(.23, .22, .21), wearrough=.45, overpaint=('z', .008, (.74, .72, .64))),
    paint_n=dict(col=(.66, .65, .57), rough=.42, wear=.50, dust=.85, wearcol=(.23, .22, .21), wearrough=.45),
    unit=dict(col=(.52, .50, .42), rough=.48, wear=.55, dust=.85, wearcol=(.25, .24, .23), wearrough=.42, hammer=.10,
              overpaint=('y', .012, WALLPAINT)),
    head=dict(col=(.52, .50, .42), rough=.48, wear=.55, dust=.85, wearcol=(.25, .24, .23), wearrough=.42, hammer=.10),
    back=dict(col=(.2, .2, .2), rough=.7, k=.2, dust=0.),
    galv=dict(col=(.56, .57, .57), rough=.40, metal=1., var=.14, dust=.6),
    chrome=dict(col=(.78, .78, .76), rough=.24, metal=1., var=.10, dust=.4),
    black=dict(col=(.025, .025, .025), rough=.5, dust=.4),
    redbtn=dict(col=(.38, .03, .02), rough=.38, dust=.2, wear=.2, wearcol=(.5, .2, .18), wearmetal=0., wearrough=.6),
    red=dict(col=(.30, .01, .008), rough=.34, dust=0., var=0., slot='M_ExitFace'),
    down=dict(col=(.66, .60, .40), rough=.5, dust=0., var=0., slot='M_ExitFace', bumpdist=.0008),
    lens=dict(col=(.5, .5, .48), rough=.10, dust=.15, var=0., slot='M_LampLens', bumpdist=.0008),
    pilot=dict(col=(.42, .02, .015), rough=.18, dust=0., var=0., slot='M_Pilot'),
)


def conduit_top(b, x, y, z, stub):
    b.lathe((x, y, z), (0, 0, 1), [(.0155, 0), (.0155, .004)], 6, 'galv', cap1=True)
    b.lathe((x, y, z), (0, 0, 1), [(.0125, .004), (.0125, .019), (.0105, .022), (.0091, .022)], 20, 'galv')
    b.cyl((x, y, z + .018), (x, y, z + stub), X.CONDUIT['r'], 20, 'galv', cap0=False)
    b.cyl((x, y - .012, z + .012), (x, y - .016, z + .012), .0026, 8, 'galv', cap0=False)


def knuckle(b, x, y, z):
    b.lathe((x, y, z), (0, 0, 1), [(.014, 0), (.014, .004), (.0072, .006), (.0072, X.KNUCKLE_H - .008)], 20, 'chrome')
    r = .0105
    prof = [(r * cos(a), X.KNUCKLE_H + r * sin(a)) for a in [radians(t) for t in (-58, -30, 0, 30, 58, 80)]]
    b.lathe((x, y, z), (0, 0, 1), prof, 20, 'chrome', cap1=True)


def button(b, x, y, z, pilot):
    o, ax = (x, y, z), (0, -1, 0)
    if pilot:
        b.lathe(o, ax, [(.0082, 0), (.0082, .0025), (.0062, .0036), (.0052, .0036)], 20, 'chrome')
        b.lathe(o, ax, [(.0052, .0030), (.0050, .0052), (.0036, .0074), (.0016, .0084)], 20, 'pilot', cap1=True)
    else:
        b.lathe(o, ax, [(.0105, 0), (.0105, .002), (.0082, .0032), (.0066, .0032)], 24, 'chrome')
        b.lathe(o, ax, [(.0066, .0026), (.0066, .0062), (.0056, .0072)], 24, 'redbtn', cap1=True)


def sign(name, S, cz, y_front, double, word_z=0., paint='paint'):
    """Skiltkasse. cz = kassens midte i z. y_front = frontplatas y. Baksiden er y_front + d."""
    W, H, D, r = S['w'], S['h'], S['d'], S['r']
    yb = y_front + D
    b = K.B()
    c = .002
    fn = lambda ins: K.rrect(0, cz, W, H, r, 5, inset=ins)
    prof1 = fn(c)
    b.loft(list(reversed(K.round_y(fn, yb, -1, c, 2))) + K.round_y(fn, y_front, 1, c, 2), paint,
           cap0=False if double else 'back')
    wz = cz + word_z
    for fd, yy in ((-1, y_front),) + (((1, yb),) if double else ()):
        L = X.letters(0, wz, mirror=fd > 0)
        b.plate(prof1 if fd < 0 else list(reversed(prof1)), [L[ch] for ch in 'EXIT'], yy, fd, 0, .0015, paint, paint)
        yr = yy - fd * .0015
        hw, hh = X.WORD_W / 2 + .005, X.LET_H / 2 + .005
        ids = [b.vert(p) for p in ((-hw, yr, wz - hh), (hw, yr, wz - hh), (hw, yr, wz + hh), (-hw, yr, wz + hh))]
        b.fo(ids, 'red', (0, fd, 0))
        K.panel(name, 'exit_face' if S is not X.COMBO else 'combo_face', (fd * W / 2, yy, cz - H / 2), (-fd, 0, 0), (0, 0, 1), W, H)
        K.panel(name, 'red', (fd * .132, yr, wz - .086), (-fd, 0, 0), (0, 0, 1), .264, .172)
    # frostet lysspalte i bunnen (lyser opp doera under)
    ym = (y_front + yb) / 2; zb = cz - H / 2
    hd = min(.022, D / 2 - .012)
    b.box(-.120, .120, ym - hd, ym + hd, zb - .002, zb + .001, 'down', skip='+z')
    K.panel(name, 'down', (-.120, ym + .022, zb - .002), (1, 0, 0), (0, -1, 0), .240, .044)
    return b


def build_wall():
    n = P + 'ExitSignWall'; S = X.SIGN
    b = sign(n, S, 0., -S['d'], False)
    conduit_top(b, 0, -X.CONDUIT['wall'], S['h'] / 2, X.CONDUIT['stub'])
    return K.join(n, [b.build(n)])


def build_ceiling():
    n = P + 'ExitSignCeiling'; S = X.CEIL
    cw, cd, ch = S['canopy']
    top = -(ch + S['stem'])
    b = sign(n, S, top - S['h'] / 2, -S['d'] / 2, True, paint='paint_n')
    for sx in (-1, 1):
        b.cyl((sx * S['stem_x'], 0, top - .001), (sx * S['stem_x'], 0, -ch + .001), .0085, 18, 'paint_n', False, False)
        b.lathe((sx * S['stem_x'], 0, top), (0, 0, 1), [(.014, 0), (.014, .004), (.0085, .006)], 6, 'galv')
    c = K.B()
    pr0 = [(x, y) for x, y in K.rrect(0, 0, cw, cd, .008, 3)]
    pr1 = [(x, y) for x, y in K.rrect(0, 0, cw, cd, .008, 3, inset=.004)]
    c.loft([K.ring_z(pr0, 0), K.ring_z(pr0, -ch + .004), K.ring_z(pr1, -ch)], 'paint_c', cap1=True)
    for sx in (-1, 1):                                          # skruene som holder dekkplata
        c.lathe((sx * .132, 0, -ch), (0, 0, -1), [(.0042, 0), (.0042, .0012), (.003, .002)], 8, 'galv', cap1=True)
    return K.join(n, [b.build(n), c.build(n + '_c')])


def build_combo():
    n = P + 'ExitCombo'; S = X.COMBO
    b = sign(n, S, 0., -S['d'], False, S['word_z'])
    conduit_top(b, 0, -X.CONDUIT['wall'], S['h'] / 2, X.CONDUIT['stub'])
    for sx in (-1, 1):
        knuckle(b, sx * S['head_x'], -S['d'] / 2, S['h'] / 2)
    button(b, S['btn'][0], -S['d'], S['btn'][1], False)
    button(b, S['pilot'][0], -S['d'], S['pilot'][1], True)
    return K.join(n, [b.build(n)])


def build_unit():
    n = P + 'EmergencyUnit'; U = X.UNIT
    W, H, D = U['w'], U['h'], U['d']
    b = K.B()
    fn = lambda ins: K.rrect(0, 0, W, H, U['r'], 5, inset=ins)
    b.loft(list(reversed(K.round_y(fn, 0, -1, .003, 3))) + K.round_y(fn, -D, 1, .003, 3), 'unit', cap0='back', cap1=True)
    conduit_top(b, 0, -X.CONDUIT['wall'], H / 2, X.CONDUIT['stub'])
    for sx in (-1, 1):
        knuckle(b, sx * U['head_x'], -D / 2, H / 2)
    yf = -D - .0015
    button(b, U['btn'][0], yf, U['btn'][1], False)
    button(b, U['pilot'][0], yf, U['pilot'][1], True)
    b.cyl((-.135, yf + .0005, -H / 2 + .0035), (.135, yf + .0005, -H / 2 + .0035), .0032, 8, 'unit')
    b.lathe((W / 2, -.062, .01), (1, 0, 0), [(.0115, 0), (.0115, .0007)], 14, 'unit', cap1=True)   # utslagsblindlokk
    c = K.B()
    c.box(-(W / 2 - .004), W / 2 - .004, yf, -D + .0002, -(H / 2 - .004), H / 2 - .004, 'unit', skip='+y')
    K.panel(n, 'unit_front', (-(W / 2 - .004), yf, -(H / 2 - .004)), (1, 0, 0), (0, 0, 1), W - .008, H - .008)
    return K.join(n, [b.build(n), c.build(n + '_c', bevel=(.0011, 1))])


def build_head():
    n = P + 'EmergencyHead'; Hd = X.HEAD
    b = K.B()
    b.lathe((0, 0, -.008), (0, 0, 1), [(.012, 0), (.016, .003), (.016, .022)], 20, 'head', cap0=True)
    b.cyl((.013, 0, .002), (.027, 0, .002), .003, 8, 'chrome', cap0=False)
    b.box(.027, .030, -.008, .008, -.003, .007, 'chrome')
    o = (0, Hd['rear_y'], Hd['lens_z'])
    prof = [(.012, 0), (.022, .0015), (.031, .005), (.039, .010), (.046, .017), (.051, .026), (.055, .036), (.058, .047), (.060, .058),
            (.062, .060), (.062, .0705), (.0612, .0735), (.058, .075), (.0545, .075), (.0545, .071)]
    b.lathe(o, (0, -1, 0), prof, 44, 'head', cap0=True, cap1='lens',
            mats=['head'] * 9 + ['chrome'] * 5)
    b.lathe(o, (0, 1, 0), [(.007, -.001), (.007, .007), (.005, .009)], 10, 'black', cap1=True)
    K.panel(n, 'lens', (-Hd['lens_r'], Hd['lens_y'], Hd['lens_z'] - Hd['lens_r']), (1, 0, 0), (0, 0, 1), Hd['lens_r'] * 2,
            Hd['lens_r'] * 2)
    return K.join(n, [b.build(n)])


def build_conduit():
    n = P + 'ExitConduit'; C = X.CONDUIT
    b = K.B()
    b.cyl((0, 0, 0), (0, 0, C['piece']), C['r'], 20, 'galv')
    b.lathe((0, 0, 0), (0, 0, 1), [(.0112, 0), (.0112, .030), (.0092, .031)], 20, 'galv', cap0=True)
    b.cyl((0, -.0112, .008), (0, -.0142, .008), .0024, 8, 'galv', cap0=False)
    z0, z1 = .242, .258
    b.lathe((0, 0, z0), (0, 0, 1), [(.0092, 0), (.0104, .0006), (.0104, z1 - z0 - .0006), (.0092, z1 - z0)], 20, 'galv')
    b.box(-.007, .007, .006, C['wall'], z0, z1, 'galv', skip='+y')
    b.box(.007, .034, C['wall'] - .0022, C['wall'], z0, z1, 'galv', skip='+y')
    b.lathe((.023, C['wall'] - .0022, (z0 + z1) / 2), (0, -1, 0), [(.0042, 0), (.0042, .0016), (.003, .0026)], 8, 'galv', cap1=True)
    return K.join(n, [b.build(n)])


# ----------------------------------------------------------------------------- forhaandsvisning
def preview(made, dest):
    sc = bpy.context.scene
    os.makedirs(dest, exist_ok=True)
    O = bpy.data.objects
    FLOOR, CEILZ = 0., 3.03

    def mat(name, col, rough, emit=0):
        m = bpy.data.materials.new(name); m.use_nodes = True
        pb = m.node_tree.nodes['Principled BSDF']
        pb.inputs['Base Color'].default_value = (*col, 1); pb.inputs['Roughness'].default_value = rough
        return m

    def box(name, lo, hi, m):
        bpy.ops.mesh.primitive_cube_add(size=1, location=[(a + b) / 2 for a, b in zip(lo, hi)])
        ob = bpy.context.object; ob.name = name; ob.scale = [abs(b - a) for a, b in zip(lo, hi)]; ob.data.materials.append(m)
        return ob
    wall = mat('PV_Wall', WALLPAINT, .7); panelm = mat('PV_Panel', (.30, .14, .06), .5); dark = mat('PV_Dark', (.01, .01, .01), .9)
    box('PV_WallUp', (-4, 0, 1.2), (4, .1, CEILZ), wall); box('PV_WallLow', (-4, 0, 0), (4, .1, 1.2), panelm)
    box('PV_Floor', (-4, -6, -.1), (4, .1, 0), mat('PV_Floor', (.25, .20, .14), .6))
    box('PV_Ceil', (-4, -6, CEILZ), (4, .1, CEILZ + .1), mat('PV_Ceil', (.74, .72, .64), .8))
    box('PV_Door', (-.45, -.004, 0), (.45, .02, 2.03), dark)
    fr = mat('PV_Frame', (.20, .25, .16), .5)
    box('PV_FrL', (-.52, -.03, 0), (-.45, .02, 2.10), fr); box('PV_FrR', (.45, -.03, 0), (.52, .02, 2.10), fr)
    box('PV_FrT', (-.52, -.03, 2.03), (.52, .02, 2.10), fr)
    place = {P + 'ExitSignWall': (0, 0, 2.245), P + 'EmergencyUnit': (1.15, 0, 2.20), P + 'ExitCombo': (-1.35, 0, 2.26),
             P + 'ExitSignCeiling': (2.3, -1.3, CEILZ)}
    for k, loc in place.items():
        O[k].location = loc
    cd = O[P + 'ExitConduit']
    top = place[P + 'ExitSignWall'][2] + X.SIGN['h'] / 2 + X.CONDUIT['stub']
    cd.location = (0, -X.CONDUIT['wall'], top); cd.scale = (1, 1, (CEILZ - top) / X.CONDUIT['piece'])
    heads = []
    hd = O[P + 'EmergencyHead']
    spots = []
    for base, hx, S in ((P + 'EmergencyUnit', X.UNIT['head_x'], X.UNIT), (P + 'ExitCombo', X.COMBO['head_x'], X.COMBO)):
        for sx in (-1, 1):
            h = hd if not heads else hd.copy()
            if heads:
                sc.collection.objects.link(h)
            heads.append(h)
            bl = place[base]
            h.location = (bl[0] + sx * hx, bl[1] - S['d'] / 2, bl[2] + S['h'] / 2 + X.KNUCKLE_H)
            h.rotation_euler = Euler((radians(32), 0, radians(sx * 24)), 'XYZ')
            sp = bpy.data.lights.new('PV_Spot', 'SPOT'); sp.spot_size = radians(70); sp.energy = 0; sp.color = (1, .9, .75)
            so = bpy.data.objects.new('PV_Spot', sp); sc.collection.objects.link(so)
            bpy.context.view_layer.update()
            so.location = h.matrix_world @ Vector((0, -.06, .058))
            so.rotation_euler = Euler((radians(-58), 0, radians(sx * 24)), 'XYZ')
            spots.append(sp)
    for o in [o for o in O if o.type == 'LIGHT' and not o.name.startswith('PV_')]:
        bpy.data.objects.remove(o)
    tube = bpy.data.lights.new('PV_Tube', 'AREA'); tube.shape = 'RECTANGLE'; tube.size, tube.size_y = 1.22, .13
    tube.use_temperature = True; tube.temperature = 4100
    to = bpy.data.objects.new('PV_Tube', tube); to.location = (.3, -1.9, CEILZ - .08); sc.collection.objects.link(to)
    sc.world = bpy.data.worlds.new('PV_World'); sc.world.use_nodes = True
    bg = sc.world.node_tree.nodes['Background']
    sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = 40; sc.cycles.use_denoising = True
    sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = 960, 540, 100
    sc.view_settings.view_transform = 'AgX'
    for look in ('AgX - Punchy', 'AgX - Medium High Contrast', 'Medium High Contrast'):
        try:
            sc.view_settings.look = look
            break
        except Exception:
            pass
    sc.render.image_settings.file_format = 'PNG'
    cam = bpy.data.objects.new('PV_Cam', bpy.data.cameras.new('PV_Cam')); sc.collection.objects.link(cam); sc.camera = cam
    cam.data.clip_start = .02

    def state(power, outage):
        """power: nettet er paa (skilt og ladelampe lyser). outage: lampehodene lyser, taklyset er av."""
        e = lambda slot, v: made[slot].node_tree.nodes['Principled BSDF'].inputs['Emission Strength'].__setattr__('default_value', v)
        e('M_ExitFace', 2.2 if (power or outage) else 0.); e('M_Pilot', 6. if power else 0.); e('M_LampLens', 60. if outage else 0.)
        tube.energy = 0 if outage else (75 if power else 8)
        for sp in spots:
            sp.energy = 60 if outage else 0
        bg.inputs[0].default_value = (.02, .018, .015, 1) if not outage else (.001, .001, .001, 1)
    SHOTS = {   # navn: (kamera, maal, brennvidde, stroem, stroembrudd)
        'front_4m': ((.25, -4.0, 1.6), (.25, 0, 2.15), 32, True, False),
        'trekvart_1m5': ((-1.0, -1.5, 1.6), (.15, 0, 2.25), 35, True, False),
        'naer_exit': ((.38, -.85, 1.95), (.0, -.03, 2.26), 60, True, False),
        'naer_enhet': ((1.52, -.80, 1.90), (1.15, -.06, 2.24), 60, True, False),
        'naer_kombi': ((-1.75, -.85, 1.90), (-1.35, -.05, 2.30), 55, True, False),
        'tak_dobbel': ((1.5, -3.0, 1.6), (2.3, -1.3, 2.86), 60, True, False),
        'slukket_naer': ((.75, -1.5, 1.6), (.55, 0, 2.24), 45, False, False),
        'stroembrudd_4m': ((.25, -4.0, 1.6), (.25, 0, 1.9), 28, False, True),
    }
    for name, (loc, tgt, lens, power, outage) in SHOTS.items():
        state(power, outage)
        cam.location = loc; cam.data.lens = lens
        cam.rotation_euler = (Vector(tgt) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
        sc.render.filepath = os.path.join(dest, name + '.png')
        bpy.ops.render.render(write_still=True)
        K.log('PREVIEW', name)


def main():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    K.load_sheets(os.path.join(OUT, 'work'))
    objs = [f() for f in (build_wall, build_ceiling, build_combo, build_unit, build_head, build_conduit)]
    rep, imgs, made, lods = K.pipeline(objs, [], 300, .35, {'M_ExitFace': 5., 'M_LampLens': 0., 'M_Pilot': 6.}, GEO)
    rep['textures'] = {k: X.TEX + '_' + k + '.png' for k in ('BC', 'N', 'N_DX', 'R', 'M')}
    json.dump(rep, open(os.path.join(OUT, 'exit_light_report.json'), 'w'), indent=1)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'exit_light.blend'))
    K.log('DONE tris', rep['tris_total_lod0'], 'lod1', rep['tris_total_lod1'], 'PROBLEMS', K.PROBLEMS)
    for k, m in rep['meshes'].items():
        K.log(' ', k, m)
    if not GEO and not NOPREV:
        preview(made, os.path.join(OUT, 'preview'))


main()
