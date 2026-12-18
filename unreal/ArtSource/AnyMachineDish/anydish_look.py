"""Procedural 1986 looks for the AnyDish parts, made only to be baked into two 2K atlases.

Every look gives one colour, one roughness and one height (bump) from the same masks:
faded, mottled paint; chips on the edges (Bevel normal against the true normal); dust on what
faces up at the dish's resting pose and in the crevices (AO, own part only); a little rust in
crevices and round the rivets and bolts. Rivets, seams and pits are bump only (under 8 mm).
"""
import math
import bpy

# linear colours (sRGB reference in the comment)
LOOKS = {
    # paint and metal                 base                 rough chip colour            chip_r chips dust rust pattern
    'reflector':     dict(base=(0.66, 0.64, 0.56), rough=0.62, chip=(0.36, 0.36, 0.35), chip_r=0.35, chips=0.25, dust=1.0, rust=0.10, pattern='rivets', grime=0.15),
    'paint_white':   dict(base=(0.66, 0.64, 0.56), rough=0.60, chip=(0.36, 0.36, 0.35), chip_r=0.35, chips=0.55, dust=0.8, rust=0.12, grime=0.2),
    'stencil':       dict(base=(0.60, 0.58, 0.50), rough=0.60, chip=(0.20, 0.20, 0.20), chip_r=0.40, chips=0.30, dust=0.6, rust=0.05, grime=0.2),
    'cast_alu':      dict(base=(0.36, 0.36, 0.35), rough=0.55, chip=(0.40, 0.40, 0.39), chip_r=0.45, chips=0.0, dust=0.6, rust=0.0, grime=0.25),
    'horn_inside':   dict(base=(0.035, 0.035, 0.035), rough=0.80, chip=(0.1, 0.1, 0.1), chip_r=0.6, chips=0.0, dust=0.3, rust=0.0, grime=0.0),
    'junction_grey': dict(base=(0.15, 0.17, 0.15), rough=0.55, chip=(0.30, 0.30, 0.29), chip_r=0.40, chips=0.45, dust=0.7, rust=0.20),
    'steel_grey':    dict(base=(0.20, 0.21, 0.22), rough=0.55, chip=(0.11, 0.07, 0.05), chip_r=0.50, chips=0.60, dust=0.8, rust=0.40),
    'olive':         dict(base=(0.11, 0.13, 0.065), rough=0.50, chip=(0.16, 0.16, 0.15), chip_r=0.40, chips=0.50, dust=0.8, rust=0.30),
    'motor_grey':    dict(base=(0.19, 0.21, 0.24), rough=0.50, chip=(0.08, 0.08, 0.08), chip_r=0.45, chips=0.45, dust=0.7, rust=0.20),
    'gear_steel':    dict(base=(0.055, 0.05, 0.045), rough=0.40, chip=(0.25, 0.24, 0.22), chip_r=0.30, chips=0.3, dust=0.3, rust=0.55),
    'bolt':          dict(base=(0.28, 0.27, 0.25), rough=0.45, chip=(0.25, 0.24, 0.22), chip_r=0.40, chips=0.0, dust=0.4, rust=0.95),
    'conduit':       dict(base=(0.38, 0.38, 0.36), rough=0.50, chip=(0.30, 0.30, 0.30), chip_r=0.4, chips=0.0, dust=0.7, rust=0.20),
    'cable':         dict(base=(0.022, 0.022, 0.022), rough=0.72, chip=(0.05, 0.05, 0.05), chip_r=0.7, chips=0.0, dust=0.6, rust=0.0, grime=0.1),
    'concrete':      dict(base=(0.40, 0.36, 0.30), rough=0.92, chip=(0.30, 0.28, 0.24), chip_r=0.95, chips=0.35, dust=0.6, rust=0.0, pattern='concrete', grime=0.25),
    'lamp_red':      dict(base=(0.42, 0.018, 0.012), rough=0.25, chip=(0.42, 0.018, 0.012), chip_r=0.25, chips=0.0, dust=0.3, rust=0.0, grime=0.05),
}
DUST = (0.36, 0.25, 0.15)     # caliche dust
RUST = (0.16, 0.05, 0.015)


class NB:
    """A tiny node-graph builder: numbers or sockets in, sockets out."""

    def __init__(self, mat):
        self.nt = mat.node_tree
        self.nt.nodes.clear()

    def node(self, kind, **props):
        n = self.nt.nodes.new(kind)
        for k, v in props.items():
            if hasattr(n, k):
                setattr(n, k, v)
        return n

    def put(self, sock, v):
        if isinstance(v, (int, float)):
            sock.default_value = v
        elif isinstance(v, tuple):
            sock.default_value = v if len(sock.default_value) == len(v) else tuple(v) + (1.0,)
        else:
            self.nt.links.new(v, sock)

    def m(self, op, a, b=None, c=None, clamp=False):
        n = self.node('ShaderNodeMath', operation=op, use_clamp=clamp)
        self.put(n.inputs[0], a)
        if b is not None:
            self.put(n.inputs[1], b)
        if c is not None:
            self.put(n.inputs[2], c)
        return n.outputs[0]

    def add(self, a, b): return self.m('ADD', a, b)
    def sub(self, a, b): return self.m('SUBTRACT', a, b)
    def mul(self, a, b): return self.m('MULTIPLY', a, b)
    def clamp(self, a): return self.m('ADD', a, 0.0, clamp=True)
    def absv(self, a): return self.m('ABSOLUTE', a)
    def mx(self, a, b): return self.m('MAXIMUM', a, b)
    def mn(self, a, b): return self.m('MINIMUM', a, b)

    def frac_centered(self, a):
        """a - round(a): in [-0.5, 0.5]."""
        return self.sub(a, self.m('ROUND', a))

    def vdot(self, a, b):
        n = self.node('ShaderNodeVectorMath', operation='DOT_PRODUCT')
        self.put(n.inputs[0], a)
        self.put(n.inputs[1], b)
        return n.outputs['Value']

    def mixc(self, a, b, fac):
        n = self.node('ShaderNodeMix', data_type='RGBA', blend_type='MIX', clamp_factor=True)
        sock = {s.identifier: s for s in n.inputs}
        self.put(sock['Factor_Float'], fac)
        self.put(sock['A_Color'], a)
        self.put(sock['B_Color'], b)
        return [s for s in n.outputs if s.identifier == 'Result_Color'][0]

    def mulc(self, a, b):
        n = self.node('ShaderNodeMix', data_type='RGBA', blend_type='MULTIPLY', clamp_factor=True)
        sock = {s.identifier: s for s in n.inputs}
        self.put(sock['Factor_Float'], 1.0)
        self.put(sock['A_Color'], a)
        self.put(sock['B_Color'], b)
        return [s for s in n.outputs if s.identifier == 'Result_Color'][0]

    def noise(self, vec, scale, detail=4.0, rough=0.55):
        n = self.node('ShaderNodeTexNoise', noise_dimensions='3D')
        self.put(n.inputs['Vector'], vec)
        n.inputs['Scale'].default_value = scale
        n.inputs['Detail'].default_value = detail
        n.inputs['Roughness'].default_value = rough
        return n.outputs['Fac']

    def rgb(self, c):
        n = self.node('ShaderNodeRGB')
        n.outputs[0].default_value = tuple(c) + (1.0,)
        return n.outputs[0]

    def gray(self, v):
        n = self.node('ShaderNodeCombineColor')
        for i in range(3):
            self.put(n.inputs[i], v)
        return n.outputs[0]


def rivet_field(nb, obj):
    """Dish frame (origin on the axle, reflector round +Z): 16 radial seams, a ring seam at
    1.15 m and one at 1.96 m, rivets every 10 cm along them. Returns (height, halo)."""
    sep = nb.node('ShaderNodeSeparateXYZ')
    nb.put(sep.inputs[0], obj)
    x, y = sep.outputs[0], sep.outputs[1]
    r = nb.m('SQRT', nb.add(nb.mul(x, x), nb.mul(y, y)))
    th = nb.m('ARCTAN2', y, x)
    s = 2 * math.pi / 16
    dth = nb.mul(nb.frac_centered(nb.mul(th, 1.0 / s)), s)
    d_rad = nb.absv(nb.mul(r, dth))
    along = nb.absv(nb.mul(nb.frac_centered(nb.mul(r, 10.0)), 0.10))
    inside = nb.mul(nb.m('GREATER_THAN', r, 0.36), nb.m('LESS_THAN', r, 1.94))

    def dome(d2, rad):
        return nb.clamp(nb.sub(1.0, nb.mul(d2, 1.0 / (rad * rad))))

    dist_rad2 = nb.add(nb.mul(d_rad, d_rad), nb.mul(along, along))
    riv1 = nb.mul(dome(dist_rad2, 0.0065), inside)
    groove1 = nb.mul(nb.clamp(nb.sub(1.0, nb.mul(d_rad, 1 / 0.0022))), inside)
    rivs, grooves, halos = [riv1], [groove1], [nb.mul(dome(dist_rad2, 0.022), inside)]
    for ring in (1.15, 1.96):
        dr = nb.absv(nb.sub(r, ring))
        arc = nb.absv(nb.mul(nb.frac_centered(nb.mul(th, ring / 0.10)), 0.10))
        d2 = nb.add(nb.mul(dr, dr), nb.mul(arc, arc))
        rivs.append(dome(d2, 0.0065))
        grooves.append(nb.clamp(nb.sub(1.0, nb.mul(dr, 1 / 0.0022))))
        halos.append(dome(d2, 0.022))
    riv = nb.mx(nb.mx(rivs[0], rivs[1]), rivs[2])
    groove = nb.mx(nb.mx(grooves[0], grooves[1]), grooves[2])
    halo = nb.mx(nb.mx(halos[0], halos[1]), halos[2])
    height = nb.sub(nb.mul(riv, 0.0016), nb.mul(groove, 0.0005))
    return height, halo, groove, riv


def make_look(name, look, up):
    """One material: a Principled (normal from the bump) and an Emission the bakes switch to."""
    p = LOOKS[look]
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nb = NB(mat)
    out = nb.node('ShaderNodeOutputMaterial')
    tc = nb.node('ShaderNodeTexCoord')
    obj = tc.outputs['Object']
    geo = nb.node('ShaderNodeNewGeometry')
    N = geo.outputs['Normal']
    bev = nb.node('ShaderNodeBevel', samples=8)
    bev.inputs['Radius'].default_value = 0.007
    ao_n = nb.node('ShaderNodeAmbientOcclusion', samples=16, only_local=True, inside=False)
    ao_n.inputs['Distance'].default_value = 0.22
    ao = ao_n.outputs['AO']

    broad = nb.noise(obj, 2.2, 5.0, 0.55)
    mid = nb.noise(obj, 17.0, 8.0, 0.6)
    fine = nb.noise(obj, 90.0, 3.0, 0.5)

    edge = nb.clamp(nb.mul(nb.sub(1.0, nb.vdot(bev.outputs['Normal'], N)), 30.0))
    # chips: edges broken up by the mid noise, and a few in the open (stone strikes)
    chip_in = nb.add(nb.mul(edge, 1.1), nb.mul(nb.sub(mid, 0.5), 0.9))
    chip_open = nb.mul(nb.m('GREATER_THAN', fine, 0.87), 0.6)
    chips = nb.mul(nb.clamp(nb.mul(nb.sub(nb.add(chip_in, chip_open), 1.15 - 0.55 * p['chips']), 7.0)), 1.0 if p['chips'] > 0 else 0.0)

    up_dot = nb.vdot(N, tuple(up))
    dust_top = nb.clamp(nb.mul(nb.sub(up_dot, 0.25), 1.4))
    dust_crev = nb.mul(nb.sub(1.0, ao), 0.55)
    dust = nb.clamp(nb.mul(nb.add(nb.mul(dust_top, nb.add(0.35, nb.mul(broad, 0.9))), dust_crev), p['dust'] * 0.75))

    rust = nb.clamp(nb.mul(nb.add(nb.mul(nb.sub(1.0, ao), 1.3), nb.mul(nb.sub(mid, 0.55), 2.2)), p['rust']))
    height = nb.mul(nb.sub(fine, 0.5), 0.0006)
    # rain and grime streaks along the part's own Z (down the pedestal; out along the dish's boresight)
    stretch = nb.node('ShaderNodeVectorMath', operation='MULTIPLY')
    nb.put(stretch.inputs[0], obj)
    stretch.inputs[1].default_value = (7.0, 7.0, 0.9)
    streak = nb.clamp(nb.mul(nb.sub(nb.noise(stretch.outputs[0], 3.0, 6.0, 0.6), 0.52), 3.0))
    grime = nb.mul(streak, p.get('grime', 0.35))
    seam = None

    if p.get('pattern') == 'rivets':
        h, halo, groove, riv = rivet_field(nb, obj)
        height = nb.add(height, h)
        # a little rust round the rivets and rim bolts, not on all of them
        rust = nb.mx(rust, nb.clamp(nb.mul(nb.mul(halo, nb.clamp(nb.mul(nb.sub(mid, 0.36), 3.0))), 0.85)))
        seam = nb.clamp(nb.add(nb.mul(groove, 0.45), nb.mul(riv, 0.2)))
        # dust lies in the bottom of the bowl: the +Y side is low at the resting elevation (front faces only)
        sep = nb.node('ShaderNodeSeparateXYZ')
        nb.put(sep.inputs[0], obj)
        sepn = nb.node('ShaderNodeSeparateXYZ')
        nb.put(sepn.inputs[0], N)
        low = nb.mul(nb.clamp(nb.mul(nb.sub(sep.outputs[1], 0.1), 0.6)), nb.clamp(nb.mul(sepn.outputs[2], 3.0)))
        dust = nb.mx(dust, nb.clamp(nb.mul(nb.mul(low, nb.add(0.55, nb.mul(broad, 0.8))), 0.85)))
    if p.get('pattern') == 'concrete':
        vor = nb.node('ShaderNodeTexVoronoi', feature='F1')
        nb.put(vor.inputs['Vector'], obj)
        vor.inputs['Scale'].default_value = 55.0
        pits = nb.clamp(nb.sub(1.0, nb.mul(vor.outputs['Distance'], 9.0)))
        height = nb.add(height, nb.sub(nb.mul(nb.sub(broad, 0.5), 0.004), nb.mul(pits, 0.0018)))
        sep = nb.node('ShaderNodeSeparateXYZ')
        nb.put(sep.inputs[0], obj)
        splash = nb.clamp(nb.mul(nb.sub(0.09, sep.outputs[2]), 12.0))
        dust = nb.mx(dust, nb.mul(splash, 0.6))
        # water stains and darker pits in the cast surface
        stains = nb.clamp(nb.mul(nb.sub(broad, 0.42), 2.6))
        grime = nb.mx(grime, nb.add(nb.mul(stains, 0.32), nb.mul(pits, 0.35)))

    # chipped paint sits a hair below the paint
    height = nb.sub(height, nb.mul(chips, 0.00035))

    # colour
    base = nb.rgb(p['base'])
    # sun-faded, chalky patches (lighter and a touch yellow) and duller ones
    faded = nb.rgb(tuple(min(0.78, c * 1.10 + 0.02 + (0.01 if i < 2 else -0.005)) for i, c in enumerate(p['base'])))
    dull = nb.rgb(tuple(c * 0.86 for c in p['base']))
    paint = nb.mixc(base, faded, nb.clamp(nb.mul(nb.sub(broad, 0.38), 2.6)))
    paint = nb.mixc(paint, dull, nb.clamp(nb.mul(nb.sub(mid, 0.62), 3.0)))
    paint = nb.mulc(paint, nb.gray(nb.add(0.93, nb.mul(fine, 0.12))))
    col = nb.mixc(paint, nb.rgb(p['chip']), chips)
    col = nb.mulc(col, nb.gray(nb.sub(1.0, grime)))
    if seam is not None:
        col = nb.mulc(col, nb.gray(nb.sub(1.0, seam)))
    col = nb.mixc(col, nb.rgb(RUST), nb.mul(rust, 0.9))
    col = nb.mixc(col, nb.rgb(DUST), nb.mul(dust, 0.7))
    col = nb.mulc(col, nb.gray(nb.add(0.70, nb.mul(ao, 0.30))))

    rough = nb.add(p['rough'], nb.mul(nb.sub(fine, 0.5), 0.12))
    rough = nb.m('MULTIPLY_ADD', nb.sub(p['chip_r'], rough), chips, rough)
    rough = nb.m('MULTIPLY_ADD', nb.sub(0.85, rough), rust, rough)
    rough = nb.clamp(nb.m('MULTIPLY_ADD', nb.sub(0.93, rough), dust, rough))

    bump = nb.node('ShaderNodeBump')
    bump.inputs['Strength'].default_value = 1.0
    bump.inputs['Distance'].default_value = 1.0
    nb.put(bump.inputs['Height'], height)
    bsdf = nb.node('ShaderNodeBsdfPrincipled')
    nb.put(bsdf.inputs['Base Color'], col)
    nb.put(bsdf.inputs['Roughness'], rough)
    bsdf.inputs['Metallic'].default_value = 0.0
    nb.put(bsdf.inputs['Normal'], bump.outputs['Normal'])
    emit = nb.node('ShaderNodeEmission')
    emit.name = 'BAKE_EMIT'
    emit.inputs['Strength'].default_value = 1.0
    bsdf.name = 'BAKE_BSDF'
    # remember the two sources the bakes route to the emission
    mat['bake_color'] = col.node.name
    mat['bake_rough'] = rough.node.name
    nb.nt.links.new(bsdf.outputs['BSDF'], out.inputs['Surface'])
    return mat


def route(mat, what):
    """Point the material output at the bake source: 'color', 'rough' or 'bsdf'."""
    nt = mat.node_tree
    out = [n for n in nt.nodes if n.bl_idname == 'ShaderNodeOutputMaterial'][0]
    emit, bsdf = nt.nodes['BAKE_EMIT'], nt.nodes['BAKE_BSDF']
    for l in list(out.inputs['Surface'].links):
        nt.links.remove(l)
    for l in list(emit.inputs['Color'].links):
        nt.links.remove(l)
    if what == 'bsdf':
        nt.links.new(bsdf.outputs['BSDF'], out.inputs['Surface'])
        return
    src = nt.nodes[mat['bake_color' if what == 'color' else 'bake_rough']]
    sock = [s for s in src.outputs if s.enabled and (s.identifier == 'Result_Color' or what == 'rough')][0]
    nt.links.new(sock, emit.inputs['Color'])
    nt.links.new(emit.outputs['Emission'], out.inputs['Surface'])
