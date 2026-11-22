"""Floodlight (ref_floodlight.png): a twin-PAR outdoor security flood with a motion-sensor dome, on a wall bracket.
Grey painted cast metal, peeling, with rust at the edges, round the screws and in runs down the faces.
About 38 cm wide (the two lamp heads), 23 cm out from the wall, 29 cm tall. Pivot at the wall mount: the back face of
the wall plate is x = 0 (the wall), the flood points out along +X, Z up, the plate centred on the origin.
Export slots: Body, LampFace_01 (the lens on +Y in Blender, -Y in Unreal), LampFace_02 (the other lens); each lens
its own emissive slot."""
import math

from mathutils import Matrix, Vector

NAME = 'Floodlight'
HEAD_P = (0.152, 0.115, 0.142)     # the yoke pivot of the +Y head (the -Y head mirrors it)
YAW, PITCH = 20.0, 22.0             # each head turned out from the middle and down
BOX = (0.085, 0.175, -0.120, 0.120, -0.052, 0.050)
SCREWS = [(0.110, 0.040), (-0.110, 0.040), (0.110, -0.042), (-0.110, -0.042)]   # (y, z) on the box's front face


def head_frame(side):
    yaw, pitch = math.radians(YAW) * side, math.radians(PITCH)
    d = Vector((math.cos(pitch) * math.cos(yaw), math.cos(pitch) * math.sin(yaw), -math.sin(pitch)))
    s = Vector((0, 0, 1)).cross(d).normalized()
    u = d.cross(s)
    P = Vector((HEAD_P[0], HEAD_P[1] * side, HEAD_P[2]))
    return P, s, u, d


def materials(L):
    lin = L.lin

    def paint(g):
        P = g.P
        x, y, z = g.xyz(P)
        col = g.mix(lin((0.545, 0.560, 0.555)), lin((0.470, 0.485, 0.480)), g.noise(P, 25, 3))
        col = g.mix(col, lin((0.60, 0.61, 0.60)), g.mul(g.noise(P, 220, 2), 0.25))
        # peeling: patches and the edges; inside a peel the primer, then bare rusted metal
        edge = g.edges(0.0030)
        pn = g.noise(P, 38, 5, 0.62)
        peel_f = g.add(pn, g.mul(edge, 0.30))
        peel_f = g.add(peel_f, g.mul(edge, g.mul(g.noise(P, 160, 3), 0.25)))
        peel = g.mr(peel_f, 0.60, 0.615)
        primer_ring = g.sub(g.mr(peel_f, 0.575, 0.59), peel)
        deep = g.mr(g.add(pn, g.mul(edge, 0.30)), 0.66, 0.69)
        rust_c = g.mix(lin((0.40, 0.21, 0.09)), lin((0.27, 0.14, 0.07)), g.noise(P, 260, 3))
        col = g.mix(col, lin((0.78, 0.77, 0.72)), g.mul(primer_ring, 0.8))
        col = g.mix(col, g.mix(lin((0.62, 0.60, 0.56)), rust_c, g.mr(deep, 0.0, 0.4)), peel)
        # small flecks of lost paint everywhere
        fleck = g.mr(g.noise(P, 300, 4, 0.7), 0.70, 0.72)
        col = g.mix(col, lin((0.76, 0.75, 0.70)), g.mul(fleck, 0.8))
        # rust runs down the faces from the top edges and the screws
        streak_n = g.noise(g.mapping(P, scale=(1.0, 1.0, 0.06)), 120, 3, 0.6)
        runs = g.mul(g.mr(streak_n, 0.54, 0.64), g.mr(g.noise(P, 9, 2), 0.38, 0.55))
        top_src = g.mr(g.sub(0.050, z), 0.07, 0.0)
        screw_run = 0.0
        for sy, sz in SCREWS:
            dy = g.m('ABSOLUTE', g.sub(y, sy))
            under = g.mul(g.mr(dy, 0.0035, 0.0012), g.mul(g.mr(z, sz, sz - 0.004), g.mr(z, sz - 0.040, sz - 0.010)))
            screw_run = g.add(screw_run, under)
        front = g.mr(x, 0.1735, 0.1748)
        run = g.clamp(g.add(g.mul(runs, g.add(0.25, top_src)), g.mul(g.mul(screw_run, front), g.mr(streak_n, 0.35, 0.55))))
        col = g.mix(col, rust_c, g.mul(run, 0.75))
        # screws on the box front: dome heads, a slot, rust round them
        sd = 1.0
        slot = 0.0
        for sy, sz in SCREWS:
            dd = g.vec('LENGTH', g.comb(g.sub(y, sy), g.sub(z, sz), 0.0))
            sd = g.mn(sd, dd)
            slot = g.mx(slot, g.mul(g.mr(dd, 0.0042, 0.0036), g.mr(g.m('ABSOLUTE', g.sub(z, sz)), 0.0007, 0.0004)))
        head = g.mul(g.mr(sd, 0.0046, 0.0040), front)
        halo = g.mul(g.mr(sd, 0.0075, 0.0045), front)
        col = g.mix(col, rust_c, g.mul(halo, 0.8))
        col = g.mix(col, g.mix(lin((0.36, 0.33, 0.30)), rust_c, g.noise(P, 500, 2)), head)
        col = g.mix(col, lin((0.08, 0.07, 0.06)), g.mul(slot, front))
        # the lid seam round the box near its top
        inbox = g.mul(g.band(x, 0.084, 0.176, 0.001), g.band(y, -0.121, 0.121, 0.001))
        seam = g.mul(g.mr(g.m('ABSOLUTE', g.sub(z, 0.039)), 0.0009, 0.0003), inbox)
        col = g.mix(col, lin((0.20, 0.18, 0.16)), g.mul(seam, 0.7))
        grime = g.mul(g.mr(g.up(), -0.2, -0.8), 0.25)
        col = g.mix(col, lin((0.25, 0.24, 0.22)), grime)
        rusty = g.clamp(g.add(g.mul(peel, g.mr(deep, 0.0, 0.4)), g.add(run, halo)))
        rough = g.mixf(g.add(0.58, g.mul(g.noise(P, 150, 2), 0.1)), 0.86, rusty)
        rough = g.mixf(rough, 0.70, g.mul(primer_ring, 0.8))
        h = g.add(g.mul(g.inv(peel), 0.00018), g.mul(g.mul(peel, g.noise(P, 900, 3)), 0.00012))
        h = g.add(h, g.mul(head, g.mul(g.mr(sd, 0.0046, 0.0), 0.0012)))
        h = g.sub(h, g.add(g.mul(g.mul(slot, front), 0.0006), g.mul(seam, 0.0005)))
        metal = g.mul(g.mul(peel, g.mr(deep, 0.4, 0.0)), 0.5)
        return {'color': col, 'rough': rough, 'metal': metal, 'height': h}

    def bolt(g):
        P = g.P
        n = g.noise(P, 600, 3)
        rust = g.mr(g.noise(P, 250, 3), 0.40, 0.60)
        col = g.mix(lin((0.42, 0.40, 0.37)), lin((0.36, 0.19, 0.08)), rust)
        return {'color': col, 'rough': g.add(0.55, g.mul(rust, 0.3)), 'metal': g.mul(g.inv(rust), 0.7), 'height': g.mul(n, 0.00008)}

    def sensor(g):
        LP = g.LP
        x, y, z = g.xyz(LP)
        az = g.m('ARCTAN2', y, x)
        el = g.m('ARCTAN2', z, g.vec('LENGTH', g.comb(x, y, 0.0)))
        fa = g.m('ABSOLUTE', g.sub(g.fract_turns(az, 16), 0.5))
        fe = g.m('ABSOLUTE', g.sub(g.m('FRACT', g.mul(el, 7 / (math.pi / 2))), 0.5))
        cell = g.mx(fa, fe)
        col = g.mix(lin((0.86, 0.86, 0.84)), lin((0.70, 0.70, 0.67)), g.mr(cell, 0.42, 0.5))
        col = g.mix(col, lin((0.50, 0.47, 0.40)), g.mul(g.mr(g.noise(g.P, 60, 3), 0.55, 0.75), 0.5))
        return {'color': col, 'rough': 0.32, 'metal': 0.0, 'height': g.mul(g.sub(0.5, cell), 0.0006)}

    def lens(g):
        LP = g.LP
        x, y, z = g.xyz(LP)
        fx = g.m('ABSOLUTE', g.sub(g.m('FRACT', g.mul(x, 1 / 0.0058)), 0.5))
        fy = g.m('ABSOLUTE', g.sub(g.m('FRACT', g.mul(y, 1 / 0.0058)), 0.5))
        cell = g.mx(fx, fy)
        r = g.vec('LENGTH', g.comb(x, y, 0.0))
        col = g.mix(lin((0.80, 0.80, 0.77)), lin((0.55, 0.55, 0.52)), g.mr(cell, 0.40, 0.5))
        col = g.mix(col, lin((0.92, 0.92, 0.90)), g.mul(g.mr(cell, 0.2, 0.0), 0.5))
        dirt = g.mr(g.noise(g.P, 40, 3), 0.50, 0.72)
        col = g.mix(col, lin((0.48, 0.44, 0.36)), g.mul(g.add(dirt, g.mr(r, 0.050, 0.060)), 0.35))
        hot = g.mr(r, 0.060, 0.0, 0.55, 1.0, smooth=True)
        emis = g.mix((0, 0, 0, 1), lin((1.0, 0.92, 0.78)), g.mul(hot, g.add(0.70, g.mul(g.mr(cell, 0.45, 0.1), 0.3))))
        return {'color': col, 'rough': g.add(0.10, g.mul(dirt, 0.3)), 'metal': 0.0, 'height': g.mul(g.sub(0.5, cell), 0.0007),
                'emis': emis}

    return {'paint': paint, 'bolt': bolt, 'sensor': sensor, 'lens1': lens, 'lens2': lens}


SLOTS = {'paint': 'Body', 'bolt': 'Body', 'sensor': 'Body', 'lens1': 'LampFace_01', 'lens2': 'LampFace_02'}
SLOT_ORDER = ['Body', 'LampFace_01', 'LampFace_02']
HEAD_PROF = [(0.0170, -0.0880), (0.0290, -0.0840), (0.0360, -0.0720), (0.0545, -0.0060), (0.0600, 0.0280), (0.0612, 0.0345),
             (0.0648, 0.0365), (0.0656, 0.0425), (0.0644, 0.0485), (0.0610, 0.0502),
             (0.0590, 0.0497), (0.0420, 0.0535), (0.0200, 0.0556), (0.0060, 0.0561)]


def geometry(L, mats):
    mb = L.MB('Flood_body')
    x0, x1, y0, y1, z0, z1 = BOX
    mb.add_bm(L.bm_box(0.0, 0.008, -0.033, 0.033, -0.088, 0.088, bevel=0.002), 'paint', prio=0.8)       # wall plate
    mb.add_bm(L.bm_box(0.006, 0.086, -0.017, 0.017, -0.017, 0.017, bevel=0.002), 'paint', prio=0.8)     # arm
    mb.add_bm(L.bm_box(x0, x1, y0, y1, z0, z1, bevel=0.004), 'paint')                                  # junction box
    for zc in (0.070, -0.070):                                                                          # plate screws
        xf = Matrix.Translation((0.008, 0, zc)) @ Matrix.Rotation(math.pi / 2, 4, 'Y')
        mb.lathe([(0.0055, -0.0005), (0.0055, 0.0018), (0.0040, 0.0032)], 8, 'bolt', xf=xf, cap1='bolt', prio=0.6)
    heads = []
    for side, lens in ((1, 'lens1'), (-1, 'lens2')):
        P, s, u, d = head_frame(side)
        xf = L.frame(P, s, u, d)
        rows = ['paint'] * 9 + [lens] * 4
        mb.lathe(HEAD_PROF, 20, 'paint', xf=xf, mats=rows, split=(6, 9), cap0='paint', cap1=lens, prio=1.0, cap_prio=0.6)
        R = 0.0615
        arc = [P + s * (R * math.cos(math.radians(t))) - u * (R * math.sin(math.radians(t))) for t in range(0, 181, 20)]
        sq = lambda k: ((1, 1), (-1, 1), (-1, -1), (1, -1))[k]
        mb.sweep(arc, 4, 0.0016, 'paint', ry=0.0065, up=d, section=sq, prio=0.7)
        bottom = P - u * R
        knuckle = Vector((bottom.x, bottom.y, z1))
        mb.lathe([(0.0130, -0.0010), (0.0130, 0.0080), (0.0105, 0.0110)], 10, 'paint', xf=Matrix.Translation(knuckle), cap1='paint',
                 prio=0.7)
        mb.sweep([knuckle + Vector((0, 0, 0.010)), bottom + Vector((0, 0, 0.001))], 6, 0.0055, 'paint', prio=0.6)
        for sgn in (1, -1):   # the yoke's pivot bolts, on the head's sides
            zz = s * sgn
            xx = u
            yy = zz.cross(xx)
            mb.lathe([(0.0056, -0.0010), (0.0056, 0.0035), (0.0044, 0.0052)], 6, 'bolt', xf=L.frame(P + s * (sgn * R), xx, yy, zz),
                     cap1='bolt', prio=0.5)
        heads.append((P, s, u, d))
    # the motion sensor: a faceted dome on the box front, low and in the middle, aimed out and down, under a hood
    a = Vector((1.0, 0.0, -0.6)).normalized()
    sx = Vector((0, 1, 0))
    sy = a.cross(sx)
    C = Vector((x1 - 0.002, 0.0, -0.020))
    xf = L.frame(C, sx, sy, a)
    mb.lathe([(0.0290, -0.0060), (0.0292, 0.0005), (0.0276, 0.0090), (0.0236, 0.0168), (0.0166, 0.0232), (0.0080, 0.0270)], 16,
             'sensor', xf=xf, cap1='sensor', prio=0.9)
    hood = [(0.0340, -0.0080), (0.0340, 0.0100), (0.0302, 0.0205), (0.0236, 0.0282), (0.0216, 0.0262), (0.0280, 0.0185),
            (0.0312, 0.0095), (0.0312, -0.0080)]
    mb.lathe(hood, 10, 'paint', xf=xf, arc=(math.radians(-8), math.radians(188)), loop=True, end_caps='paint', prio=0.6)
    ob = mb.build(mats, sharp_deg=42.0)
    return [ob], heads


def spec(L, mats):
    objs, heads = geometry(L, mats)
    x0, x1, y0, y1, z0, z1 = BOX
    ucx = [L.box_pts(0.0, 0.008, -0.033, 0.033, -0.088, 0.088), L.box_pts(0.006, 0.086, -0.017, 0.017, -0.017, 0.017),
           L.box_pts(x0, x1, y0, y1, z0, z1)]
    for P, s, u, d in heads:
        xf = L.frame(P, s, u, d)
        ucx.append(L.cyl_pts(0.0656, 0.030, 0.056, 10, xf) + L.cyl_pts(0.030, -0.088, -0.080, 6, xf))
    return {
        'name': NAME, 'objects': objs, 'ao_dist': 0.04, 'ao_in_color': 0.4, 'emissive': True,
        'exports': [{'mesh': 'SM_Floodlight', 'parts': objs, 'slots': SLOTS, 'slot_order': SLOT_ORDER, 'ucx': ucx, 'budget': 3000}],
        'pivot': 'the wall mount: back face of the wall plate at x 0, plate centred on the origin; the flood points +X, Z up',
        'target_size_m': {'width': 0.40},
    }
