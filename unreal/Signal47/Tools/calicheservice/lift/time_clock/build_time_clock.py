"""Stempelur, kort og kortstativ til personalrommet i Caliche Night Shift (boelge 5, `time_clock`).

  <venv>/bin/python paint_clock.py UT/work          (trykkarket, uten Blender)
  q.py blender -b --factory-startup -P build_time_clock.py -- UT [geo] [nopreview]

Ni mesh, ett 2K-sett (T_CalicheLift_TimeClock_*), spor M_CalicheLift_TimeClock (glasset: M_CalicheLift_ClockGlass).
Alt bygges fra tallene i clock_spec.py. Akser: x hoeyre, vegg y = 0, front -y, z opp.
"""
import bpy, sys, os, json, math
from math import pi, sin, cos, tan, radians
from mathutils import Vector, Euler

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import kit as K
import clock_spec as C

ARGV = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
OUT = os.path.abspath(ARGV[0])
GEO = 'geo' in ARGV; NOPREV = 'nopreview' in ARGV
K.CFG.update(atlas=2048, tex=C.TEX, main=C.MAT, out=OUT, tag='time_clock', panel_k=2.4,
             panel_ks=dict(front=2.6, dial=2.8, side_r=1.3, side_l=1.5, top=1.0, rail=2.0, rail_r=2.0, rack_head=2.4))
P = 'SM_CalicheLift_'
STEEL = (.30, .29, .28)
K.MATDEF.update(
    case=dict(col=(.062, .080, .066), rough=.36, wear=.55, wearcol=STEEL, wearrough=.40, hammer=.55, dust=.9, bumpdist=.0005),
    plate=dict(col=(.05, .06, .055), rough=.5, wear=.4, wearcol=STEEL, dust=.8, k=.5),
    back=dict(col=(.1, .1, .1), rough=.7, k=.15, dust=0.),
    chrome=dict(col=(.78, .78, .76), rough=.22, metal=1., var=.10, dust=.5),
    steel=dict(col=(.52, .52, .50), rough=.30, metal=1., var=.16, dust=.3),
    galv=dict(col=(.56, .57, .57), rough=.40, metal=1., var=.14, dust=.5),
    black=dict(col=(.022, .022, .022), rough=.42, dust=.5, wear=.35, wearcol=(.10, .10, .10), wearmetal=0., wearrough=.25),
    slotdark=dict(col=(.004, .004, .004), rough=.9, dust=0., var=0.),
    dial=dict(col=(.70, .64, .46), rough=.5, dust=0., var=0.),
    hand=dict(col=(.015, .015, .015), rough=.35, dust=0., var=0., k=2.),
    rack=dict(col=(.070, .090, .074), rough=.38, wear=.65, wearcol=STEEL, wearrough=.38, hammer=.4, dust=.9, bumpdist=.0004,
              bevel=.0012),
    rackback=dict(col=(.060, .078, .064), rough=.45, dust=.2, k=.45),
    card=dict(col=(.66, .55, .30), rough=.82, dust=0., var=.03, k=1.35, grain=.25, bumpdist=.00008, bevel=.0003),
    cardhid=dict(col=(.66, .55, .30), rough=.82, dust=0., var=.03, k=.25, bevel=.0003),
)
CS = C.CASE


def build_clock():
    n = P + 'TimeClock'
    W, D = CS['w'], CS['d']
    Hh = CS['z1'] - CS['z0']; zc = (CS['z1'] + CS['z0']) / 2
    b = K.B()
    fn = lambda ins: K.rrect(0, zc, W, Hh, CS['r'], 6, inset=ins)
    b.loft(list(reversed(K.round_y(fn, 0, -1, .003, 1))) + K.round_y(fn, -D, 1, .004, 3), 'case', cap0='back', cap1=True)
    # pianohengsel langs venstre forkant (fronten er ei doer)
    b.cyl((-W / 2 - .0012, -D + .0125, CS['z0'] + .022), (-W / 2 - .0012, -D + .0125, CS['z1'] - .022), .0034, 10, 'case')
    K.panel(n, 'front', (-W / 2, -D, CS['z0']), (1, 0, 0), (0, 0, 1), W, Hh)
    K.panel(n, 'side_r', (W / 2, -D, CS['z0']), (0, 1, 0), (0, 0, 1), D, Hh)
    K.panel(n, 'side_l', (-W / 2, 0, CS['z0']), (0, -1, 0), (0, 0, 1), D, Hh)
    K.panel(n, 'top', (-W / 2, -D, CS['z1']), (1, 0, 0), (0, 1, 0), W, D)
    # urskive bak krom ring
    o = (0, -D, 0)
    b.lathe(o, (0, -1, 0), [(C.BEZEL_R, 0), (C.BEZEL_R, .006), (.0994, .0085), (.0978, .0106), (.0952, .0118), (.092, C.BEZEL_H), (.090, .0115), (.0885, .010), (.0875, .0008)], 64,
            'chrome', cap1='dial')
    K.panel(n, 'dial', (-C.DIAL_R, -D - .0008, -C.DIAL_R), (1, 0, 0), (0, 0, 1), 2 * C.DIAL_R, 2 * C.DIAL_R)
    b.lathe((0, -D - .0008, 0), (0, -1, 0), [(.004, 0), (.004, .0074)], 10, 'black', cap1=True)
    # kortspalten paa toppen: traktformet fuering i blankslitt staal
    ty, z1 = C.THROAT['y'], CS['z1']
    R = lambda hx, hy, z: [(-hx, ty - hy, z), (hx, ty - hy, z), (hx, ty + hy, z), (-hx, ty + hy, z)]
    ht = C.THROAT['top']
    b.loft([R(.056, .015, z1), R(.060, .019, ht - .002), R(.060, .019, ht)], 'steel')
    b.loft([R(.060, .019, ht), R(.0555, .0145, ht)], 'steel', want=(0, 0, 1))
    ids = b.loft([R(.0555, .0145, ht), R(C.THROAT['w'] / 2, C.THROAT['gap'] / 2, z1 + .0012)], 'steel', want='in')
    b.fo(ids[-1], 'slotdark', (0, 0, 1))
    # inn/ut-velger, laas, spakens lager
    b.lathe((C.SELECT['x0'], -D, C.SELECT['z']), (0, -1, 0), [(.0075, 0), (.0075, .006), (.0068, .0078), (.005, .0086)], 20, 'black', cap1=True)
    lx, lz = C.LOCK
    b.lathe((lx, -D, lz), (0, -1, 0), [(.0105, 0), (.0105, .003), (.009, .0045)], 28, 'chrome', cap1=True)
    b.box(lx - .0009, lx + .0009, -D - .0049, -D - .0044, lz - .0038, lz + .0038, 'slotdark', skip='+y')
    L = C.LEVER
    b.lathe((L['x'], L['y'], L['z']), (1, 0, 0), [(.017, 0), (.017, .004), (.014, .006)], 32, 'chrome', cap1=True)
    # bakplate med fire skruer
    BP = C.BACKPLATE
    c = K.B()
    c.box(-BP['w'] / 2, BP['w'] / 2, -BP['t'], 0, BP['z0'], BP['z1'], 'plate', skip='+y')
    s = K.B()
    for sx in (-1, 1):
        for z in (BP['z0'] + .008, BP['z1'] - .008):
            s.lathe((sx * (BP['w'] / 2 - .0065), -BP['t'], z), (0, -1, 0), [(.0042, 0), (.0042, .0012), (.003, .002)], 8, 'galv', cap1=True)
    return K.join(n, [b.build(n), c.build(n + '_c', bevel=(.0009, 1)), s.build(n + '_s')])


def build_hand(name, pts):
    b = K.B()
    b.extrude([(x, .0004, z) for x, z in pts], (0, -.0008, 0), 'hand')
    if 'Minute' in name:
        b.lathe((0, 0, 0), (0, -1, 0), [(.0058, -.0004), (.0058, .0014), (.004, .0022)], 12, 'chrome', cap1=True)
    else:
        b.lathe((0, 0, 0), (0, -1, 0), [(.0075, -.0004), (.0075, .0008)], 12, 'hand', cap1=True)
    return K.join(name, [b.build(name)])


def build_lever():
    n = P + 'TimeClockLever'; L = C.LEVER
    b = K.B()
    b.lathe((.004, 0, 0), (1, 0, 0), [(.011, 0), (.011, .008), (.009, .010)], 24, 'chrome', cap0=True, cap1=True)
    r = L['knob_r']; cy = .018
    prof = [(.006, 0), (.006, .006)] + [(r * cos(radians(a)), cy + r * sin(radians(a))) for a in (-62, -44, -26, -8, 10, 28, 46, 62, 76, 86)]
    b.lathe((.009, -(L['arm'] + r - cy), 0), (0, -1, 0), prof, 24, 'black', cap1=True)
    a = K.B()
    a.box(.0065, .0115, -(L['arm'] + r - cy) - .001, .005, -.0055, .0055, 'chrome')
    return K.join(n, [b.build(n), a.build(n + '_a', bevel=(.0012, 1))])


def build_glass():
    n = P + 'TimeClockGlass'
    b = K.B()
    b.lathe((0, C.GLASS_Y, 0), (0, -1, 0), [(.0878, 0), (.062, .0014), (.032, .0023)], 32, 'dial', cap1=True)
    ob = K.join(n, [b.build(n)])
    K.unwrap(ob)
    m = bpy.data.materials.new('M_CalicheLift_ClockGlass'); m.use_nodes = True
    pb = m.node_tree.nodes['Principled BSDF']
    pb.inputs['Base Color'].default_value = (.9, .92, .9, 1); pb.inputs['Roughness'].default_value = .06
    pb.inputs['Transmission Weight'].default_value = 1.; pb.inputs['IOR'].default_value = 1.01
    ob.data.materials.clear(); ob.data.materials.append(m)
    return ob


def card_pts():
    w, h, cl = C.CARD['w'] / 2, C.CARD['h'], C.CARD['clip']
    return [(-w, 0), (w, 0), (w, h - cl), (w - cl, h), (-w, h)]


def build_card(name, front):
    b = K.B()
    t = C.CARD['t'] / 2
    b.extrude([(x, t, z) for x, z in card_pts()], (0, -2 * t, 0), 'card')
    K.panel(name, front, (-C.CARD['w'] / 2, -t, 0), (1, 0, 0), (0, 0, 1), C.CARD['w'], C.CARD['h'])
    K.panel(name, 'card_back', (C.CARD['w'] / 2, t, 0), (-1, 0, 0), (0, 0, 1), C.CARD['w'], C.CARD['h'])
    return K.join(name, [b.build(name)])


def build_rack():
    n = P + 'CardRack'; R = C.RACK
    W, H, D = R['w'], R['h'], R['d']
    b = K.B()
    b.box(-W / 2, W / 2, -.0012, 0, 0, H, 'rackback', skip='+y')
    for sx in (-1, 1):
        x0, x1 = sorted((sx * (W / 2 - .006), sx * W / 2))
        b.box(x0, x1, -D + .0015, -.0012, 0, H, 'rack', skip='+y')
        x0, x1 = sorted((sx * (W / 2 - .012), sx * W / 2))
        b.box(x0, x1, -D, -D + .0015, 0, H, 'rack', skip='+y')
    b.box(-(W / 2 - .006), W / 2 - .006, -D + .0015, -.0012, 0, .010, 'rack', skip='+y -x +x')
    hz = R['header_z']
    b.box(-W / 2, W / 2, -D - .002, -D, hz, H, 'rack', skip='+y')
    b.box(-(W / 2 - .006), W / 2 - .006, -D, -.0012, H - .0015, H, 'rack', skip='+y -y')        # lokk
    K.panel(n, 'rack_head', (-W / 2, -D - .002, hz), (1, 0, 0), (0, 0, 1), W, H - hz)
    K.panel(n, 'rail', (-(W / 2 - .012), -D, 0), (0, 0, 1), (-1, 0, 0), H, .012)
    K.panel(n, 'rail_r', (W / 2, -D, 0), (0, 0, 1), (-1, 0, 0), H, .012)
    t = tan(C.TILT); hw = W / 2 - .006
    for i in range(R['slots']):
        zt = R['lip_top0'] - i * R['pitch']; zb = zt - R['lip_h']
        yt = -R['c'] - .0010; yb = yt + (zt - zb) * t
        b.extrude([(-hw, yb + .0003, zb), (-hw, yb - .0003, zb), (-hw, yt - .0003, zt), (-hw, yt + .0003, zt)], (2 * hw, 0, 0), 'rack',
                  cap0=False, cap1=False)
        b.cyl((-hw, yt - .0004, zt), (hw, yt - .0004, zt), .0009, 6, 'rack', cap0=False, cap1=False)   # ombrettet kant
    s = K.B()
    for sx in (-1, 1):
        s.lathe((sx * (W / 2 - .005), -D - .002, H - .006), (0, -1, 0), [(.003, 0), (.003, .001), (.002, .0017)], 8, 'galv', cap1=True)
    return K.join(n, [b.build(n, bevel=(.0005, 1)), s.build(n + '_s')])


def build_rack_cards():
    n = P + 'CardRackCards'
    b = K.B()
    w, h, th = C.CARD['w'] / 2, C.CARD['h'], C.CARD['t'] / 2
    split = h - .050
    ca, sa = cos(C.TILT), sin(C.TILT)
    for slot in sorted(C.DRESS):
        (px, py, pz), _ = C.slot_pose(slot)
        tf = lambda p: (px + p[0], py + p[1] * ca - p[2] * sa, pz + p[1] * sa + p[2] * ca)
        start = len(b.v)
        b.box(-w, w, -th, th, 0, split, 'cardhid', skip='+z')
        b.box(-w, w, -th, th, split, h, 'card', skip='-z')
        b.v[start:] = [tf(p) for p in b.v[start:]]
        K.panel(n, 'ct%d' % slot, tf((-w, -th, split)), (1, 0, 0), (0, -sa, ca), 2 * w, .050)
    return K.join(n, [b.build(n)])


# ----------------------------------------------------------------------------- forhaandsvisning
def preview(dest):
    sc = bpy.context.scene
    os.makedirs(dest, exist_ok=True)
    O = bpy.data.objects

    def mat(name, col, rough):
        m = bpy.data.materials.new(name); m.use_nodes = True
        pb = m.node_tree.nodes['Principled BSDF']
        pb.inputs['Base Color'].default_value = (*col, 1); pb.inputs['Roughness'].default_value = rough
        return m

    def box(name, lo, hi, m):
        bpy.ops.mesh.primitive_cube_add(size=1, location=[(a + b) / 2 for a, b in zip(lo, hi)])
        ob = bpy.context.object; ob.name = name; ob.scale = [abs(b - a) for a, b in zip(lo, hi)]; ob.data.materials.append(m)
    box('PV_WallUp', (-3, 0, 1.2), (3, .1, 3.0), mat('PV_Wall', (.62, .57, .44), .7))
    box('PV_WallLow', (-3, 0, 0), (3, .1, 1.2), mat('PV_Oil', (.10, .16, .13), .45))
    box('PV_Floor', (-3, -5, -.1), (3, .1, 0), mat('PV_Floor', (.25, .20, .14), .6))
    box('PV_Ceil', (-3, -5, 3.0), (3, .1, 3.1), mat('PV_Ceil', (.6, .58, .5), .8))
    Z = 1.45
    L = C.LEVER
    hh, mm_ = 10, 58
    place = {'TimeClock': ((0, 0, Z), (0, 0, 0)), 'TimeClockGlass': ((0, 0, Z), (0, 0, 0)),
             'ClockHandHour': ((0, C.HAND_Y['hour'], Z), (0, radians((hh + mm_ / 60) * 30), 0)),
             'ClockHandMinute': ((0, C.HAND_Y['minute'], Z), (0, radians(mm_ * 6), 0)),
             'TimeClockLever': ((L['x'], L['y'], Z + L['z']), (radians(L['rest_deg']), 0, 0)),
             'CardRack': ((.30, 0, 1.02), (0, 0, 0)), 'CardRackCards': ((.30, 0, 1.02), (0, 0, 0)),
             'TimeCard': ((0, C.THROAT['y'], Z + C.CARD_IN_Z + .02), (0, 0, 0)),
             'TimeCardUsed': ((-.42, -.0005, 1.24), (0, radians(-3), 0))}
    for k, (loc, rot) in place.items():
        O[P + k].location = loc; O[P + k].rotation_euler = rot
    for o in [o for o in O if o.type == 'LIGHT']:
        bpy.data.objects.remove(o)
    tube = bpy.data.lights.new('PV_Tube', 'AREA'); tube.shape = 'RECTANGLE'; tube.size, tube.size_y = 1.22, .13
    tube.use_temperature = True; tube.temperature = 4100; tube.energy = 70
    to = bpy.data.objects.new('PV_Tube', tube); to.location = (.2, -1.5, 2.9); sc.collection.objects.link(to)
    sc.world = bpy.data.worlds.new('PV_World'); sc.world.use_nodes = True
    sc.world.node_tree.nodes['Background'].inputs[0].default_value = (.02, .018, .015, 1)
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
    SHOTS = {
        'front_4m': ((.12, -4.0, 1.6), (.12, 0, 1.45), 40),
        'front_1m5': ((.12, -1.5, 1.6), (.13, 0, 1.44), 32),
        'trekvart_hoyre': ((.98, -1.05, 1.6), (.10, -.06, 1.42), 45),
        'trekvart_venstre': ((-.80, -.80, 1.55), (-.02, -.08, 1.42), 45),
        'naer_skive': ((-.10, -.60, 1.56), (0, -.16, 1.43), 50),
        'naer_stativ': ((.55, -.62, 1.64), (.30, -.02, 1.63), 50),
        'naer_topp': ((-.26, -.48, 1.82), (0, -.09, 1.62), 50),
        'naer_kort': ((-.36, -.66, 1.40), (-.42, 0, 1.355), 50),
    }
    for name, (loc, tgt, lens) in SHOTS.items():
        cam.location = loc; cam.data.lens = lens
        cam.rotation_euler = (Vector(tgt) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
        sc.render.filepath = os.path.join(dest, name + '.png')
        bpy.ops.render.render(write_still=True)
        K.log('PREVIEW', name)


def main():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    K.load_sheets(os.path.join(OUT, 'work'))
    objs = [build_clock(),
            build_hand(P + 'ClockHandHour', [(-.0045, -.013), (.0045, -.013), (.0048, .028), (.0022, .050), (-.0022, .050), (-.0048, .028)]),
            build_hand(P + 'ClockHandMinute', [(-.0030, -.017), (.0030, -.017), (.0033, .048), (.0013, .077), (-.0013, .077), (-.0033, .048)]),
            build_lever(), build_card(P + 'TimeCard', 'card_front'), build_card(P + 'TimeCardUsed', 'card_used'),
            build_rack(), build_rack_cards()]
    glass = build_glass()
    rep, imgs, made, lods = K.pipeline(objs, [glass], 300, .35, {}, GEO)
    rep['textures'] = {k: C.TEX + '_' + k + '.png' for k in ('BC', 'N', 'N_DX', 'R', 'M')}
    json.dump(rep, open(os.path.join(OUT, 'time_clock_report.json'), 'w'), indent=1)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'time_clock.blend'))
    K.log('DONE tris', rep['tris_total_lod0'], 'lod1', rep['tris_total_lod1'], 'PROBLEMS', K.PROBLEMS)
    for k, m in rep['meshes'].items():
        K.log(' ', k, m)
    if not GEO and not NOPREV:
        preview(os.path.join(OUT, 'preview'))


main()
