"""Cup (ref_cup.png): a dented enamel camping cup. Off-white enamel over black ground coat over steel; sides that flare
about 2.5 degrees, a rolled base, a rolled cobalt rim bead (3.2 mm), a thin strap handle (a D with a clear gap, welded on
with two oval pads), a sharp impact dent low on the front-left (4.2 mm deep, creased), heavy chipping at the foot, round
the handle and on the rim (a big chip beside the handle down to steel), rust rings, grime and a dark ringed coffee
stain inside. 8.5 cm tall, 8.0 cm across the rim. Pivot at the centre of the base; handle on +X.
Export slot: Body (one material)."""
import math

import bmesh
from mathutils import Matrix, Vector

NAME = 'Cup'
SEG = 32
R_TOP, Z_TOP = 0.0380, 0.0819          # the outer wall where the rim bead starts
TAPER = math.tan(math.radians(2.5))
WALL = 0.0016                           # QA 22 Nov: at 1.0 mm the two skins were within the 1 mm contact distance (2050 back-to-back pairs)
BEAD_C, BEAD_R = (R_TOP + 0.0006, 0.0834), 0.0016
DENT_A, DENT_Z, DENT_D = math.radians(-135.0), 0.0400, 0.0042
RS_L, RS_R, RT = 0.0075, 0.0220, 0.0170   # dent: steep to the left, a long slope to the right, its height
CREASES = (0.75, -0.65)                   # slopes (dz per arc length) of the two creases from the deepest point
CHIP_A, CHIP_Z = math.radians(-40.0), 0.0836
S_R = 0.0362                              # arc-length radius for the dent's coordinates


def ro(z):
    return R_TOP - (Z_TOP - z) * TAPER


def wrap(a):
    return (a + math.pi) % (2 * math.pi) - math.pi


def dent_depth(s, t):
    rs = RS_L if s < 0 else RS_R
    rho = math.hypot(s / rs, t / RT)
    if rho >= 1.0:
        return 0.0
    base = (1.0 - rho) ** 1.15
    crease = 0.0
    if s > 0:
        for k in CREASES:
            d = abs(t - k * s) / math.sqrt(1 + k * k)
            crease += math.exp(-(d / 0.0016) ** 2) * max(0.0, 1.0 - s / (RS_R * 0.9))
    return DENT_D * base + 0.0007 * crease * min(1.0, base * 4)


def profile():
    outer = [(0.0200, 0.0010), (0.0300, 0.0006), (0.0322, 0.0000), (0.0338, 0.0005), (0.0352, 0.0018), (0.0353, 0.0030),
             (0.0346, 0.0044)]
    outer += [(ro(z), z) for z in (0.0062, 0.0150, 0.0250, 0.0350, 0.0450, 0.0550, 0.0650, 0.0740, Z_TOP)]
    for deg in (-65, -25, 15, 55, 95, 135, 175):
        t = math.radians(deg)
        outer.append((BEAD_C[0] + BEAD_R * math.cos(t), BEAD_C[1] + BEAD_R * math.sin(t)))
    inner = [(ro(z) - WALL, z) for z in (0.0810, 0.0720, 0.0620, 0.0520, 0.0420, 0.0320, 0.0220, 0.0140)]
    # the floor 1.6 mm over the underside (it was 0.2 to 0.8 mm: back to back with the base in the QA)
    inner += [(ro(0.008) - WALL - 0.00015, 0.0080), (0.0330, 0.0038), (0.0312, 0.0026), (0.0280, 0.0024), (0.0200, 0.0026),
              (0.0110, 0.0027), (0.0040, 0.0027)]
    return outer, inner


def post_dent(bm):
    """Refines the walls round the dent (both faces of the steel), puts the new vertices back on the walls, presses the dent."""
    sel = []
    for f in bm.faces:
        c = f.calc_center_median()
        r = math.hypot(c.x, c.y)
        if r < 0.030 or not (0.022 < c.z < 0.058):
            continue
        da = wrap(math.atan2(c.y, c.x) - DENT_A)
        if -0.30 < da < 0.70:
            sel.append(f)
    edges = list({e for f in sel for e in f.edges})
    bmesh.ops.subdivide_edges(bm, edges=edges, cuts=2, use_grid_fill=True, smooth=0.0)
    for v in bm.verts:
        co = v.co
        r = math.hypot(co.x, co.y)
        if r < 0.030 or not (0.012 < co.z < 0.068):
            continue
        a = math.atan2(co.y, co.x)
        da = wrap(a - DENT_A)
        if not (-0.45 < da < 0.85):
            continue
        rt = ro(co.z) if r > ro(co.z) - WALL * 0.5 else ro(co.z) - WALL
        s, t = S_R * da, co.z - DENT_Z
        rt -= dent_depth(s, t)
        v.co = Vector((rt * math.cos(a), rt * math.sin(a), co.z))


def materials(L):
    lin = L.lin

    def enamel(g):
        P = g.P
        x, y, z = g.xyz(P)
        r = g.vec('LENGTH', g.comb(x, y, 0.0))
        a = g.azimuth(P)
        radial = g.vec('NORMALIZE', g.comb(x, y, 0.0))
        inner_wall = g.mul(g.mr(g.vec('DOT_PRODUCT', g.N, radial), 0.10, -0.10), g.mr(z, 0.0822, 0.0814))
        floor_in = g.mul(g.mr(g.up(), 0.5, 0.8), g.mul(g.mr(z, 0.0009, 0.0011), g.mr(r, 0.0336, 0.0322)))
        handle = g.mul(g.mul(g.mr(x, 0.0380, 0.0392), g.mr(g.m('ABSOLUTE', y), 0.0075, 0.0060)), g.mr(z, 0.0772, 0.0760))
        inner = g.mul(g.clamp(g.add(inner_wall, floor_in)), g.inv(handle))
        outside = g.inv(inner)
        bead = g.mr(z, 0.0811, 0.0819, smooth=True)
        # ---- the dent: the same coordinates as the geometry; sharp crease lines, a buckled edge, cracked paint round it
        da = g.m('WRAP', g.sub(a, DENT_A), math.pi, -math.pi)
        s = g.mul(da, S_R)
        t = g.sub(z, DENT_Z)
        rs = g.mixf(RS_L, RS_R, g.mr(s, -0.0002, 0.0002))
        rho = g.vec('LENGTH', g.comb(g.m('DIVIDE', s, rs), g.mul(t, 1 / RT), 0.0))
        in_dent = g.mul(g.mr(rho, 1.0, 0.85), outside)
        creases = 0.0
        for k in CREASES:
            d = g.mul(g.m('ABSOLUTE', g.sub(t, g.mul(s, k))), 1 / math.sqrt(1 + k * k))
            taper = g.mr(s, 0.0170, 0.0020)
            line = g.mul(g.mr(d, g.mul(taper, 0.0009), 0.0, smooth=True), g.mul(g.mr(s, 0.0, 0.0010), g.mr(s, 0.0170, 0.0090)))
            creases = g.mx(creases, line)
        creases = g.mul(creases, outside)
        buckle = g.mul(g.mul(g.mr(g.m('ABSOLUTE', g.sub(rho, 0.93)), 0.07, 0.0, smooth=True), g.mr(s, 0.0005, -0.0005)), outside)
        dent_ring = g.mul(g.band(rho, 0.70, 1.20, 0.10), outside)
        # ---- chips (each: steel core, black ground coat round it); rust rings round the foot chips
        dchip = g.vec('LENGTH', g.comb(g.mul(g.m('ABSOLUTE', g.m('WRAP', g.sub(a, CHIP_A), math.pi, -math.pi)), S_R / 0.0050),
                                       g.mul(g.sub(z, CHIP_Z), 1 / 0.0034), 0.0))
        dchip = g.add(dchip, g.mul(g.sub(g.noise(P, 700, 3), 0.5), 0.45))
        big_core = g.mr(dchip, 0.80, 0.70)
        big_ground = g.mr(dchip, 1.08, 0.98)
        n_foot = g.add(g.noise(P, 150, 4, 0.65), g.mul(g.mr(z, 0.0110, 0.0015), 0.22))
        foot = g.mul(g.mr(z, 0.0160, 0.0100), outside)
        n_bead = g.noise(P, 260, 4, 0.65)
        near_h = g.vec('LENGTH', g.comb(g.mul(g.m('ABSOLUTE', y), 1.0), g.mul(g.m('ABSOLUTE', g.sub(z, 0.0470)), 0.42), 0.0))
        handle_zone = g.clamp(g.add(g.mul(g.mr(near_h, 0.0120, 0.0080), g.mr(x, 0.0300, 0.0350)), handle))
        n_hand = g.noise(P, 190, 4, 0.65)
        n_wall = g.noise(P, 210, 4, 0.7)
        def layers(n, th):
            return g.mr(n, th, th + 0.012), g.mr(n, th + 0.040, th + 0.050), g.mr(n, th - 0.06, th - 0.005)
        fg, fc, fh = layers(n_foot, 0.66)
        bg, bc, _ = layers(n_bead, 0.68)
        hg, hc, _ = layers(n_hand, 0.67)
        wg, wc, _ = layers(n_wall, 0.735)
        ground = g.clamp(g.add(g.add(g.mul(fg, foot), g.mul(bg, bead)), g.add(g.mul(hg, handle_zone), g.add(g.mul(wg, outside), big_ground))))
        core = g.clamp(g.add(g.add(g.mul(fc, foot), g.mul(bc, bead)), g.add(g.mul(hc, handle_zone), g.add(g.mul(wc, outside), big_core))))
        core = g.mul(core, ground)
        halo = g.clamp(g.sub(g.mul(fh, foot), ground))
        near_chip = g.clamp(g.add(g.add(g.mul(fh, foot), g.mul(g.mr(dchip, 1.8, 1.1), 1.0)), g.add(g.mul(dent_ring, 0.9), g.mul(handle_zone, 0.5))))
        # ---- enamel: cream, yellowed and grimy in broad patches
        col = g.mix(lin((0.865, 0.835, 0.755)), lin((0.80, 0.755, 0.655)), g.mr(g.noise(P, 11, 4, 0.55), 0.35, 0.75))
        col = g.mix(col, lin((0.70, 0.62, 0.48)), g.mul(g.mr(g.noise(P, 34, 3), 0.48, 0.80), 0.6))
        col = g.mix(col, lin((0.62, 0.55, 0.42)), g.mul(g.mul(g.mr(g.noise(P, 7, 2), 0.55, 0.75), outside), 0.35))
        # fine crazing, only near the chips, round the dent and the handle (3-5 mm cells)
        craze = g.mul(g.cracks(P, 330, 0.030), near_chip)
        col = g.mix(col, lin((0.56, 0.50, 0.40)), g.mul(craze, 0.35))
        # outside grime: brown staining low down and in the dent, a couple of coffee runs from the rim
        low = g.mul(g.mr(z, 0.028, 0.002), outside)
        runs = g.mul(g.mul(g.mr(g.noise(g.mapping(P, scale=(1.0, 1.0, 0.07)), 60, 2), 0.60, 0.70), g.mr(z, 0.080, 0.030)),
                     g.mul(g.mr(g.noise(P, 6, 2), 0.50, 0.62), outside))
        grime = g.clamp(g.add(g.add(g.mul(low, g.add(0.35, g.mul(g.noise(P, 70, 3), 0.65))), g.mul(runs, 0.7)),
                              g.add(g.mul(in_dent, 0.35), g.mul(creases, 0.8))))
        col = g.mix(col, lin((0.48, 0.36, 0.22)), g.mul(grime, 0.7))
        # ---- the rim: cobalt blue, worn darker where lips go
        blue = g.mix(lin((0.065, 0.085, 0.30)), lin((0.045, 0.06, 0.22)), g.noise(P, 300, 2))
        worn_blue = g.mul(g.mr(g.noise(P, 90, 3), 0.48, 0.70), g.mr(g.up(), 0.3, 0.8))
        blue = g.mix(blue, lin((0.035, 0.040, 0.10)), g.mul(worn_blue, 0.7))
        col = g.mix(col, blue, bead)
        # ---- coffee inside: a dark ringed stain on the floor, tide lines on the wall with washes under them
        wob = g.mul(g.sub(g.noise(P, 55, 3), 0.5), 0.005)
        stain = 0.0
        for zl, k in ((0.0610, 0.9), (0.0470, 0.8), (0.0330, 0.7)):
            dz = g.sub(z, g.add(zl, wob))
            line = g.mr(g.m('ABSOLUTE', dz), 0.0014, 0.0003, smooth=True)
            below = g.mul(g.mr(dz, 0.0, -0.012), g.mr(g.noise(P, 25, 2), 0.25, 0.55))
            stain = g.add(stain, g.mul(g.add(line, g.mul(below, 0.75)), k))
        wall_in = g.mul(inner_wall, g.inv(handle))
        drips = g.mul(g.mr(g.noise(g.mapping(P, scale=(1.0, 1.0, 0.08)), 70, 2), 0.60, 0.70), g.mr(z, 0.066, 0.020))
        corner = g.mr(z, 0.0110, 0.0025)
        stain = g.mul(g.clamp(g.add(g.add(stain, g.mul(drips, 0.6)), g.mul(corner, 0.9))), wall_in)
        rw = g.add(r, g.mul(g.sub(g.noise(P, 80, 2), 0.5), 0.003))
        rings = 0.0
        for rr in (0.0110, 0.0185, 0.0255, 0.0305):
            rings = g.mx(rings, g.mr(g.m('ABSOLUTE', g.sub(rw, rr)), 0.0012, 0.0002, smooth=True))
        pool = g.mul(g.mr(g.noise(P, 30, 3), 0.25, 0.55), 0.8)
        floor_stain = g.mul(g.clamp(g.add(g.add(0.65, pool), g.mul(rings, 0.6))), floor_in)
        stain = g.clamp(g.add(stain, floor_stain))
        dark = g.clamp(g.add(g.mul(rings, floor_in), g.add(g.mul(corner, wall_in), g.mul(g.mr(g.noise(P, 40, 3), 0.55, 0.75), floor_in))))
        cof = g.mix(lin((0.66, 0.47, 0.25)), lin((0.36, 0.20, 0.08)), g.clamp(g.add(g.mul(g.noise(P, 90, 2), 0.5), dark)))
        col = g.mix(col, cof, g.mul(stain, 0.9))
        # ---- chips over everything: black ground coat, then steel (rusty at the foot), a rust ring round the foot chips
        rust_c = g.mix(lin((0.45, 0.24, 0.09)), lin((0.30, 0.15, 0.06)), g.noise(P, 500, 3))
        col = g.mix(col, rust_c, g.mul(halo, 0.55))
        col = g.mix(col, lin((0.035, 0.035, 0.045)), ground)
        rusty = g.clamp(g.add(g.mul(foot, g.mr(g.noise(P, 700, 3), 0.30, 0.55)), g.mul(handle_zone, 0.3)))
        steel = g.mix(lin((0.55, 0.55, 0.53)), rust_c, rusty)
        col = g.mix(col, steel, core)
        # ---- roughness: glossy enamel, polished-wet where hands rub, matte where stained or grimy
        rough = g.add(0.11, g.mul(g.noise(P, 60, 2), 0.05))
        polished = g.mul(g.mr(g.noise(P, 16, 3), 0.55, 0.70), outside)
        rough = g.mixf(rough, 0.05, polished)
        rough = g.mixf(rough, 0.42, g.clamp(g.add(g.mul(grime, 0.9), g.mul(craze, 0.25))))
        rough = g.mixf(rough, g.mixf(0.22, 0.42, g.noise(P, 40, 2)), stain)
        rough = g.mixf(rough, 0.55, ground)
        rough = g.mixf(rough, g.mixf(0.40, 0.85, rusty), core)
        rough = g.mixf(rough, 0.75, g.mul(halo, 0.6))
        metal = g.mul(core, g.inv(g.mul(rusty, 0.85)))
        h = g.sub(g.mul(ground, -0.00012), g.mul(core, 0.00014))
        h = g.sub(h, g.add(g.mul(craze, 0.00002), g.mul(creases, 0.00025)))
        h = g.add(h, g.mul(buckle, 0.00006))
        h = g.add(h, g.mul(g.mul(core, rusty), g.mul(g.noise(P, 1500, 2), 0.00008)))
        return {'color': col, 'rough': rough, 'metal': metal, 'height': h}

    return {'enamel': enamel}


SLOTS = {'enamel': 'Body'}
SLOT_ORDER = ['Body']


def section(k, n=16, p=3.0):
    """A flattened, rounded strap section (superellipse)."""
    t = 2 * math.pi * (k + 0.5) / n
    c, s = math.cos(t), math.sin(t)
    return (math.copysign(abs(c) ** (2 / p), c), math.copysign(abs(s) ** (2 / p), s))


def geometry(L, mats):
    mb = L.MB('Cup_body')
    outer, inner = profile()
    n_out = len(outer)
    mb.lathe(outer + inner, SEG, 'enamel', split=(6, 15, n_out - 1, n_out + 11), cap0='enamel', cap1='enamel', cap_prio=0.6)
    # the strap handle: a D in the XZ plane on +X, 9.6 mm wide and 3.8 mm thick, ends sunk in the wall under two oval pads
    pts = [(0.0368, 0, 0.0714), (0.0650, 0, 0.0718), (0.0652, 0, 0.0232), (0.0345, 0, 0.0228)]
    path = L.fillet(pts, [0.0150, 0.0150], 8)
    mb.sweep(path, 16, 0.0019, 'enamel', ry=0.0048, up=(0, 1, 0), section=section, prio=0.9)
    for zc in (0.0714, 0.0228):
        xw = ro(zc) - 0.0004
        xf = Matrix.Translation((xw, 0, zc)) @ Matrix.Rotation(math.pi / 2, 4, 'Y') @ Matrix.Diagonal((0.74, 1.0, 1.0, 1.0))
        mb.lathe([(0.0062, 0.0), (0.0058, 0.0007), (0.0042, 0.0013), (0.0018, 0.0016)], 12, 'enamel', xf=xf, cap1='enamel', prio=0.8)
    return [mb.build(mats, sharp_deg=55.0, post=post_dent)]


def spec(L, mats):
    objs = geometry(L, mats)
    return {
        'name': NAME, 'objects': objs, 'ao_dist': 0.03, 'ao_in_color': 0.35, 'emissive': False,
        'exports': [{'mesh': 'SM_Cup', 'parts': objs, 'slots': SLOTS, 'slot_order': SLOT_ORDER,
                     'ucx': [L.cyl_pts(0.0402, 0.0, 0.0850, 12), L.box_pts(0.0370, 0.0675, -0.0050, 0.0050, 0.0205, 0.0740)],
                     'budget': 4000}],
        'pivot': 'centre of the base (z 0), handle on +X, dent toward -X-Y (front left)',
        'target_size_m': {'height': 0.085, 'rim_diameter': 0.080},
    }
