"""Cup (ref_cup.png): a dented enamel camping cup. Off-white enamel over steel, a rolled dark-blue rim, a strap handle,
a dent low on the front-left, a chip on the rim beside the handle, rust specks round the foot, coffee tide marks inside.
8.5 cm tall, 8.0 cm across the rim (11.1 cm with the handle). Pivot at the centre of the base; handle on +X.
Export slot: Body (one material)."""
import math

from mathutils import Vector

NAME = 'Cup'
SEG = 36
DENT_A, DENT_Z, DENT_R, DENT_D = math.radians(-135.0), 0.0385, 0.0150, 0.0040
CHIP_A, CHIP_Z = math.radians(-24.0), 0.0838


def dent(co, i, a):
    r = math.hypot(co.x, co.y)
    if r < 0.0360 or not (0.010 < co.z < 0.075):
        return co
    da = (a - DENT_A + math.pi) % (2 * math.pi) - math.pi
    s, t = r * da, (co.z - DENT_Z) / 0.85
    # a pinched dent: deepest a little left of centre, with a short crease running up-right
    d = math.hypot(s - 0.15 * t, t)
    if d >= DENT_R:
        return co
    f = (1 - (d / DENT_R) ** 2) ** 2
    crease = math.exp(-((s - 0.55 * t) / 0.0035) ** 2) * max(0.0, 1 - abs(t) / DENT_R)
    k = (r - DENT_D * f - 0.0009 * crease * f) / r
    return Vector((co.x * k, co.y * k, co.z))


def materials(L):
    lin = L.lin

    def enamel(g):
        P = g.P
        x, y, z = g.xyz(P)
        r = g.vec('LENGTH', g.comb(x, y, 0.0))
        a = g.azimuth(P)
        radial = g.vec('NORMALIZE', g.comb(x, y, 0.0))
        inner_wall = g.mr(g.vec('DOT_PRODUCT', g.N, radial), 0.10, -0.10)
        floor_in = g.mul(g.mr(g.up(), 0.5, 0.8), g.mul(g.mr(z, 0.0008, 0.0014), g.mr(r, 0.0372, 0.0360)))
        handle = g.mul(g.mr(x, 0.0392, 0.0402), g.mr(g.m('ABSOLUTE', y), 0.0090, 0.0075))
        inner = g.mul(g.clamp(g.add(inner_wall, floor_in)), g.inv(handle))
        # enamel
        col = g.mix(lin((0.875, 0.845, 0.765)), lin((0.835, 0.800, 0.715)), g.noise(P, 40, 3))
        col = g.mix(col, lin((0.85, 0.80, 0.68)), g.mul(inner, 0.5))
        # the rolled rim, cobalt blue on both sides
        blue = g.mr(z, 0.0806, 0.0814, smooth=True)
        col = g.mix(col, g.mix(lin((0.055, 0.075, 0.27)), lin((0.035, 0.05, 0.19)), g.noise(P, 300, 2)), blue)
        # crazing: fine crack lines in patches
        craze = g.mul(g.cracks(P, 260, 0.035), g.mr(g.noise(P, 18, 2), 0.46, 0.60))
        col = g.mix(col, lin((0.55, 0.50, 0.40)), g.mul(craze, 0.45))
        # coffee: three tide marks with runs below them, a stained floor
        wob = g.mul(g.sub(g.noise(P, 55, 3), 0.5), 0.006)
        stain = 0.0
        for zl, k in ((0.0610, 0.9), (0.0470, 0.75), (0.0340, 0.6)):
            dz = g.sub(z, g.add(zl, wob))
            line = g.mr(g.m('ABSOLUTE', dz), 0.0016, 0.0, smooth=True)
            below = g.mul(g.mr(dz, 0.0, -0.012), g.mr(g.noise(P, 25, 2), 0.35, 0.60))
            stain = g.add(stain, g.mul(g.add(line, g.mul(below, 0.55)), k))
        runs = g.mul(g.mr(g.noise(g.mapping(P, scale=(1.0, 1.0, 0.08)), 70, 2), 0.62, 0.72), g.mr(z, 0.064, 0.020))
        pool = g.mul(g.mr(z, 0.016, 0.002), g.mr(g.noise(P, 30, 3), 0.20, 0.50))
        wash = g.mul(g.mr(z, 0.064, 0.030), g.mr(g.noise(P, 14, 3), 0.40, 0.70))
        stain = g.mul(g.clamp(g.add(g.add(stain, g.mul(runs, 0.5)), g.add(g.add(pool, g.mul(wash, 0.45)), g.mul(floor_in, 0.45)))), inner)
        col = g.mix(col, g.mix(lin((0.72, 0.55, 0.32)), lin((0.46, 0.29, 0.12)), g.noise(P, 90, 2)), g.mul(stain, 0.85))
        # chips: the big one on the rim beside the handle, specks round the foot and a few on the wall
        da = g.m('ABSOLUTE', g.m('WRAP', g.sub(a, CHIP_A), math.pi, -math.pi))
        dchip = g.vec('LENGTH', g.comb(g.mul(da, 0.040), g.mul(g.sub(z, CHIP_Z), 1.3), 0.0))
        dchip = g.add(dchip, g.mul(g.sub(g.noise(P, 900, 3), 0.5), 0.0016))
        chip = g.mr(dchip, 0.0034, 0.0029)
        ground = g.mr(dchip, 0.0043, 0.0036)
        foot = g.mul(g.mr(z, 0.0100, 0.0020), g.inv(inner))
        specks = g.mr(g.noise(P, 220, 4, 0.65), 0.57, 0.61)
        low = g.mr(z, 0.040, 0.008)
        wall_specks = g.mul(g.mr(g.noise(P, 190, 4, 0.7), g.sub(0.735, g.mul(low, 0.05)), g.sub(0.745, g.mul(low, 0.05))), g.inv(inner))
        bare = g.clamp(g.add(chip, g.add(g.mul(foot, specks), wall_specks)))
        ground = g.clamp(g.sub(g.add(ground, g.mul(g.mul(foot, g.mr(g.noise(P, 220, 4, 0.65), 0.53, 0.57)), 1.0)), bare))
        rusty = g.clamp(g.add(g.mul(foot, 1.0), g.mul(wall_specks, 0.8)))
        steel = g.mix(lin((0.56, 0.56, 0.54)), lin((0.42, 0.24, 0.11)), g.mul(rusty, g.mr(g.noise(P, 700, 3), 0.35, 0.55)))
        col = g.mix(col, lin((0.05, 0.05, 0.07)), ground)
        col = g.mix(col, steel, bare)
        metal = g.mul(bare, g.inv(g.mul(rusty, 0.8)))
        # grime low on the outside
        col = g.mix(col, lin((0.45, 0.40, 0.32)), g.mul(g.mul(g.mr(z, 0.012, 0.0), g.inv(inner)), 0.35))
        rough = g.add(0.14, g.mul(craze, 0.10))
        rough = g.mixf(rough, 0.28, g.mul(stain, 0.8))
        rough = g.mixf(rough, g.mixf(0.42, 0.88, rusty), bare)
        rough = g.mixf(rough, 0.55, ground)
        h = g.sub(g.mul(g.clamp(g.add(bare, ground)), -0.00022), g.mul(craze, 0.00002))
        h = g.add(h, g.mul(g.mul(bare, rusty), g.mul(g.noise(P, 1500, 2), 0.00008)))
        return {'color': col, 'rough': rough, 'metal': metal, 'height': h}

    return {'enamel': enamel}


SLOTS = {'enamel': 'Body'}
SLOT_ORDER = ['Body']


def geometry(L, mats):
    mb = L.MB('Cup_body')
    outer = [(0.0332, 0.0000), (0.0362, 0.0010), (0.0381, 0.0035), (0.0390, 0.0075), (0.0391, 0.0130), (0.0391, 0.0200),
             (0.0391, 0.0270), (0.0391, 0.0320), (0.0391, 0.0370), (0.0391, 0.0420), (0.0391, 0.0470), (0.0391, 0.0540),
             (0.0392, 0.0630), (0.0393, 0.0720), (0.0394, 0.0800), (0.0399, 0.0826), (0.0400, 0.0841), (0.0391, 0.0850)]
    inner = [(0.0381, 0.0842), (0.0382, 0.0815), (0.0383, 0.0720), (0.0382, 0.0630), (0.0381, 0.0540), (0.0381, 0.0470),
             (0.0381, 0.0420), (0.0381, 0.0370), (0.0381, 0.0320), (0.0381, 0.0270), (0.0381, 0.0200), (0.0380, 0.0130),
             (0.0374, 0.0070), (0.0358, 0.0035), (0.0330, 0.0018)]
    mb.lathe(outer + inner, SEG, 'enamel', deform=dent, split=(len(outer),), cap0='enamel', cap1='enamel', cap_prio=0.6)
    # the strap handle: a D in the XZ plane on +X, ends sunk in the wall
    arc = [(0.0500 + 0.0190 * math.cos(math.radians(t)), 0, 0.0475 + 0.0267 * math.sin(math.radians(t)))
           for t in range(90, -91, -20)]
    path = [(0.0386, 0, 0.0738), (0.0445, 0, 0.0744)] + arc + [(0.0445, 0, 0.0206), (0.0386, 0, 0.0212)]
    p = 4.0
    def section(k):
        t = 2 * math.pi * (k + 0.5) / 8
        c, s = math.cos(t), math.sin(t)
        return (math.copysign(abs(c) ** (2 / p), c), math.copysign(abs(s) ** (2 / p), s))
    mb.sweep(path, 8, 0.0027, 'enamel', ry=0.0068, up=(0, 1, 0), section=section, prio=0.9)
    return [mb.build(mats, sharp_deg=50.0)]


def spec(L, mats):
    objs = geometry(L, mats)
    return {
        'name': NAME, 'objects': objs, 'ao_dist': 0.03, 'ao_in_color': 0.35, 'emissive': False,
        'exports': [{'mesh': 'SM_Cup', 'parts': objs, 'slots': SLOTS, 'slot_order': SLOT_ORDER,
                     'ucx': [L.cyl_pts(0.0400, 0.0, 0.0850, 12), L.box_pts(0.0385, 0.0715, -0.0068, 0.0068, 0.0190, 0.0765)],
                     'budget': 3000}],
        'pivot': 'centre of the base (z 0), handle on +X, dent toward -X-Y (front left)',
        'target_size_m': {'height': 0.085, 'rim_diameter': 0.080},
    }
