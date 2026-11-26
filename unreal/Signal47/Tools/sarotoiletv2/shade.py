"""Shader-node helpers and the restroom's procedural materials (Cycles), baked later to BC/R/M/N.

The grime overlay (AO contact dirt, upward dust, foot dirt) is adapted from AnyScene's scenes/*/scripts/grime.py
(github.com/apekshik/anyscene, MIT, Copyright (c) Apekshik Panigrahi): the idea of wrapping a material's Base Color and
Roughness with AO dirt and normal-up dust is theirs; the code here is rewritten for our materials. Object origins are the SARO
origin, so Object coordinates are the room's own Blender coordinates (x, -z three, y three) and stains are placed in them.
"""
import bpy

# ---------------------------------------------------------------- nodes ----------------------------------------------------------------


def S(x):
    return x if isinstance(x, bpy.types.NodeSocket) else x.outputs[0]


def setin(nt, sock, v):
    if v is None:
        return
    if isinstance(v, (int, float)):
        sock.default_value = v
    elif isinstance(v, tuple):
        if sock.type == 'RGBA' and len(v) == 3:
            v = (*v, 1.0)
        sock.default_value = v
    else:
        nt.links.new(S(v), sock)


def node(nt, kind, **props):
    n = nt.nodes.new(kind)
    for k, v in props.items():
        setattr(n, k, v)
    return n


def M(nt, op, a, b=0.0, clamp=False):
    n = node(nt, 'ShaderNodeMath', operation=op, use_clamp=clamp)
    setin(nt, n.inputs[0], a)
    setin(nt, n.inputs[1], b)
    return n.outputs[0]


def _sock(n, name, kind, out=False):
    for s in (n.outputs if out else n.inputs):
        if s.name == name and s.type == kind:
            return s
    raise KeyError((n.bl_idname, name, kind))


def mixc(nt, fac, a, b, blend='MIX'):
    n = node(nt, 'ShaderNodeMix', data_type='RGBA', blend_type=blend, clamp_factor=True)
    setin(nt, _sock(n, 'Factor', 'VALUE'), fac)
    setin(nt, _sock(n, 'A', 'RGBA'), a)
    setin(nt, _sock(n, 'B', 'RGBA'), b)
    return _sock(n, 'Result', 'RGBA', True)


def mixf(nt, fac, a, b):
    n = node(nt, 'ShaderNodeMix', data_type='FLOAT', clamp_factor=True)
    setin(nt, _sock(n, 'Factor', 'VALUE'), fac)
    vals = [s for s in n.inputs if s.type == 'VALUE' and s.name in ('A', 'B')]
    setin(nt, vals[0], a)
    setin(nt, vals[1], b)
    return [s for s in n.outputs if s.type == 'VALUE'][0]


def smooth(nt, v, lo, hi, to_lo=0.0, to_hi=1.0):
    n = node(nt, 'ShaderNodeMapRange', interpolation_type='SMOOTHSTEP', clamp=True)
    setin(nt, n.inputs[0], v)
    n.inputs[1].default_value, n.inputs[2].default_value = lo, hi
    n.inputs[3].default_value, n.inputs[4].default_value = to_lo, to_hi
    return n.outputs[0]


def coords(nt, kind='Object'):
    return node(nt, 'ShaderNodeTexCoord').outputs[kind]


def xyz(nt, vec):
    n = node(nt, 'ShaderNodeSeparateXYZ')
    setin(nt, n.inputs[0], vec)
    return n.outputs['X'], n.outputs['Y'], n.outputs['Z']


def scaled(nt, vec, sx, sy, sz):
    n = node(nt, 'ShaderNodeMapping')
    setin(nt, n.inputs['Vector'], vec)
    n.inputs['Scale'].default_value = (sx, sy, sz)
    return n.outputs[0]


def noise(nt, vec, scale, detail=4.0, rough=0.55):
    n = node(nt, 'ShaderNodeTexNoise')
    setin(nt, n.inputs['Vector'], vec)
    n.inputs['Scale'].default_value = scale
    n.inputs['Detail'].default_value = detail
    n.inputs['Roughness'].default_value = rough
    return n.outputs['Fac']


def voronoi(nt, vec, scale, out='Distance'):
    n = node(nt, 'ShaderNodeTexVoronoi')
    setin(nt, n.inputs['Vector'], vec)
    n.inputs['Scale'].default_value = scale
    return n.outputs[out]


def dist2(nt, vec, cx, cy, sx=1.0, sy=1.0):
    """Distance in the xy plane from (cx, cy), the axes scaled (an ellipse)."""
    x, y, _ = xyz(nt, vec)
    dx = M(nt, 'MULTIPLY', M(nt, 'SUBTRACT', x, cx), sx)
    dy = M(nt, 'MULTIPLY', M(nt, 'SUBTRACT', y, cy), sy)
    return M(nt, 'SQRT', M(nt, 'ADD', M(nt, 'MULTIPLY', dx, dx), M(nt, 'MULTIPLY', dy, dy)))


def band(nt, v, lo, hi, soft=0.01):
    """1 inside [lo, hi], soft edges."""
    return M(nt, 'MULTIPLY', smooth(nt, v, lo - soft, lo + soft), smooth(nt, v, hi + soft, hi - soft))


def ao(nt, dist):
    n = node(nt, 'ShaderNodeAmbientOcclusion', samples=12)
    n.inputs['Distance'].default_value = dist
    return n.outputs['AO']


def bump(nt, height, strength=0.4, distance=0.002, normal=None):
    n = node(nt, 'ShaderNodeBump')
    n.inputs['Strength'].default_value = strength
    n.inputs['Distance'].default_value = distance
    setin(nt, n.inputs['Height'], height)
    if normal is not None:
        setin(nt, n.inputs['Normal'], normal)
    return n.outputs['Normal']


# ---------------------------------------------------------------- materials ----------------------------------------------------------------


def new_mat(name, base=(0.5, 0.5, 0.5), rough=0.5, metal=0.0):
    m = bpy.data.materials.new(name)
    try:
        m.use_nodes = True
    except Exception:
        pass
    nt = m.node_tree
    nt.nodes.clear()
    b = node(nt, 'ShaderNodeBsdfPrincipled')
    o = node(nt, 'ShaderNodeOutputMaterial')
    nt.links.new(b.outputs[0], o.inputs['Surface'])
    b.inputs['Base Color'].default_value = (*base, 1)
    b.inputs['Roughness'].default_value = rough
    b.inputs['Metallic'].default_value = metal
    return m, nt, b


def finish(nt, b, col, rough, metal=None, normal=None):
    setin(nt, b.inputs['Base Color'], col)
    setin(nt, b.inputs['Roughness'], rough)
    if metal is not None:
        setin(nt, b.inputs['Metallic'], metal)
    if normal is not None:
        setin(nt, b.inputs['Normal'], normal)


def grime(nt, col, rough, ao_k=0.0, ao_dist=0.06, dust=0.0, foot=0.0, edge=0.0, edge_col=(0.12, 0.11, 0.10)):
    """AnyScene-style overlay: contact dirt from AO, dust on what faces up, dirt at the floor, wear at the edges."""
    co = coords(nt)
    blot = noise(nt, co, 7.0, 6.0, 0.6)
    if ao_k:
        dirt = M(nt, 'MULTIPLY', M(nt, 'SUBTRACT', 1.0, ao(nt, ao_dist)), M(nt, 'ADD', 0.5, blot))
        col = mixc(nt, M(nt, 'MULTIPLY', dirt, ao_k, True), col, (0.10, 0.075, 0.045), 'MULTIPLY')
        rough = mixf(nt, M(nt, 'MULTIPLY', dirt, 0.6 * ao_k, True), rough, 0.85)
    if foot:
        _, _, z = xyz(nt, co)
        low = M(nt, 'MULTIPLY', smooth(nt, z, 0.10, 0.0), M(nt, 'ADD', 0.4, blot))
        col = mixc(nt, M(nt, 'MULTIPLY', low, foot, True), col, (0.30, 0.24, 0.16), 'MULTIPLY')
    if edge:
        bev = node(nt, 'ShaderNodeBevel', samples=8)
        bev.inputs['Radius'].default_value = 0.004
        geo = node(nt, 'ShaderNodeNewGeometry')
        dot = node(nt, 'ShaderNodeVectorMath', operation='DOT_PRODUCT')
        nt.links.new(bev.outputs[0], dot.inputs[0])
        nt.links.new(geo.outputs['Normal'], dot.inputs[1])
        wear = smooth(nt, M(nt, 'MULTIPLY', M(nt, 'SUBTRACT', 1.0, dot.outputs['Value']), M(nt, 'ADD', 0.3, noise(nt, co, 40.0))), 0.04, 0.12)
        col = mixc(nt, M(nt, 'MULTIPLY', wear, edge, True), col, edge_col)
    if dust:
        geo = node(nt, 'ShaderNodeNewGeometry')
        _, _, nz = xyz(nt, geo.outputs['Normal'])
        up = smooth(nt, nz, 0.55, 0.9)
        dk = M(nt, 'MULTIPLY', M(nt, 'MULTIPLY', up, M(nt, 'ADD', 0.35, noise(nt, co, 60.0, 4.0, 0.7))), dust, True)
        col = mixc(nt, dk, col, (0.36, 0.33, 0.29))
        rough = mixf(nt, dk, rough, 1.0)
    return col, rough


def stain(nt, col, rough, mask, color, k=1.0, rough_to=None, blend='MULTIPLY'):
    col = mixc(nt, M(nt, 'MULTIPLY', mask, k, True), col, color, blend)
    if rough_to is not None:
        rough = mixf(nt, M(nt, 'MULTIPLY', mask, k, True), rough, rough_to)
    return col, rough


def streaks(nt, co, scale_xy=38.0, scale_z=1.6, lo=0.45, hi=0.7):
    """Vertical runs: noise stretched along z."""
    return smooth(nt, noise(nt, scaled(nt, co, scale_xy, scale_xy, scale_z), 1.0, 5.0, 0.6), lo, hi)


def build_materials(R):
    """R: the room constants. Returns name -> material."""
    mats = {}

    # porcelain of the WC: scrubbed, but the rim jets left rust runs to the water and limescale sits at the line
    m, nt, b = new_mat('wc_porcelain', (0.88, 0.875, 0.83), 0.07)
    co = coords(nt)
    col, rough = grime(nt, (0.88, 0.875, 0.83, 1), 0.07, ao_k=0.9, ao_dist=0.05, foot=0.9)
    _, _, z = xyz(nt, co)
    inside = M(nt, 'MULTIPLY', smooth(nt, dist2(nt, co, R['wc_x'], R['wc_y'], 1 / 1.25, 1.0), 0.175, 0.15), band(nt, z, 0.27, 0.392, 0.006))
    col, rough = stain(nt, col, rough, M(nt, 'MULTIPLY', inside, streaks(nt, co, 55.0, 2.0, 0.5, 0.72)), (0.50, 0.30, 0.13), 0.85, 0.2)
    line = M(nt, 'MULTIPLY', smooth(nt, dist2(nt, co, R['wc_x'], R['wc_y'], 1 / 1.25, 1.0), 0.15, 0.10), band(nt, z, 0.268, 0.29, 0.004))
    col, rough = stain(nt, col, rough, line, (0.70, 0.60, 0.42), 0.8, 0.5)
    finish(nt, b, col, rough)
    mats[m.name] = m

    m, nt, b = new_mat('wc_seat', (0.026, 0.025, 0.023), 0.38)
    col, rough = grime(nt, (0.026, 0.025, 0.023, 1), mixf(nt, noise(nt, coords(nt), 90.0), 0.3, 0.55), ao_k=0.3, edge=0.25, edge_col=(0.07, 0.065, 0.06))
    finish(nt, b, col, rough)
    mats[m.name] = m

    # the closet-bolt caps (round 2): off-white snap-on plastic, duller than the china, dirt packed round the seam with the floor and
    # in the dome's foot, mop-water grey on the side toward the door
    m, nt, b = new_mat('wc_boltcap', (0.78, 0.76, 0.69), 0.42)
    co = coords(nt)
    _, _, z = xyz(nt, co)
    col, rough = grime(nt, (0.78, 0.76, 0.69, 1), mixf(nt, noise(nt, co, 140.0), 0.36, 0.5), ao_k=1.0, ao_dist=0.012, foot=0.6)
    seam = smooth(nt, z, R['floor'] + 0.006, R['floor'] + 0.0015)
    col, rough = stain(nt, col, rough, M(nt, 'MULTIPLY', seam, M(nt, 'ADD', 0.45, noise(nt, co, 260.0))), (0.36, 0.31, 0.24), 0.9, 0.75)
    finish(nt, b, col, rough)
    mats[m.name] = m

    m, nt, b = new_mat('chrome', (0.78, 0.78, 0.77), 0.16, 1.0)
    co = coords(nt)
    spots = smooth(nt, voronoi(nt, co, 260.0), 0.25, 0.05)
    col, rough = grime(nt, (0.78, 0.78, 0.77, 1), mixf(nt, M(nt, 'MULTIPLY', spots, 0.6), 0.16, 0.45), ao_k=0.7, ao_dist=0.03, foot=0.6)
    pit = M(nt, 'MULTIPLY', smooth(nt, noise(nt, co, 120.0, 3.0), 0.68, 0.8), 0.9)
    col, rough = stain(nt, col, rough, pit, (0.32, 0.20, 0.10), 1.0, 0.7, 'MIX')
    finish(nt, b, col, rough, metal=mixf(nt, pit, 1.0, 0.2))
    mats[m.name] = m

    m, nt, b = new_mat('wc_water', (0.10, 0.10, 0.075), 0.02)
    mats[m.name] = m

    # the basin: a rust run from the cold tap's spout down the bowl to the drain, soap scum on the deck, a dark drain ring
    m, nt, b = new_mat('basin_porcelain', (0.88, 0.875, 0.83), 0.08)
    co = coords(nt)
    x, y, z = xyz(nt, co)
    col, rough = grime(nt, (0.88, 0.875, 0.83, 1), 0.08, ao_k=0.85, ao_dist=0.04, dust=0.25)
    run = M(nt, 'MULTIPLY', smooth(nt, M(nt, 'ABSOLUTE', M(nt, 'SUBTRACT', x, M(nt, 'ADD', R['basin_x'] + 0.012, M(nt, 'MULTIPLY', noise(nt, co, 9.0), 0.02)))), 0.028, 0.006),
            smooth(nt, z, 0.845, 0.80))
    in_bowl = smooth(nt, dist2(nt, co, R['basin_x'], R['basin_bowl_y'], 1 / 0.20, 1 / 0.14), 1.02, 0.9)   # the bowl only, not the front lip
    run = M(nt, 'MULTIPLY', run, in_bowl)
    col, rough = stain(nt, col, rough, M(nt, 'MULTIPLY', run, M(nt, 'ADD', 0.5, noise(nt, scaled(nt, co, 20, 4, 20), 1.0))), (0.55, 0.30, 0.10), 0.85, 0.3)
    drain = smooth(nt, dist2(nt, co, R['basin_x'], R['basin_bowl_y']), 0.045, 0.018)
    col, rough = stain(nt, col, rough, M(nt, 'MULTIPLY', drain, smooth(nt, z, 0.76, 0.72)), (0.30, 0.20, 0.12), 0.9, 0.5)
    deck = M(nt, 'MULTIPLY', smooth(nt, z, 0.83, 0.86), smooth(nt, noise(nt, co, 25.0), 0.5, 0.7))
    col, rough = stain(nt, col, rough, deck, (0.78, 0.74, 0.64), 0.7, 0.55, 'MIX')
    finish(nt, b, col, rough)
    mats[m.name] = m

    m, nt, b = new_mat('tap_index_hot', (0.55, 0.06, 0.04), 0.3)
    mats[m.name] = m
    m, nt, b = new_mat('tap_index_cold', (0.05, 0.12, 0.45), 0.3)
    mats[m.name] = m

    # the mirror: silver going black at the edges and the foot, smudges on the glass
    m, nt, b = new_mat('mirror_glass', (0.92, 0.92, 0.90), 0.03, 1.0)
    co = coords(nt)
    x, y, z = xyz(nt, co)
    u = M(nt, 'DIVIDE', M(nt, 'SUBTRACT', x, R['mirror_x0']), R['mirror_x1'] - R['mirror_x0'])
    v = M(nt, 'DIVIDE', M(nt, 'SUBTRACT', z, R['mirror_z0']), R['mirror_z1'] - R['mirror_z0'])
    e = M(nt, 'MINIMUM', M(nt, 'MINIMUM', u, M(nt, 'SUBTRACT', 1.0, u)), M(nt, 'MINIMUM', v, M(nt, 'SUBTRACT', 1.0, v)))
    blots = noise(nt, co, 24.0, 6.0, 0.7)
    edge = M(nt, 'MULTIPLY', smooth(nt, e, 0.06, 0.0), smooth(nt, blots, 0.4, 0.62))
    foot = M(nt, 'MULTIPLY', smooth(nt, v, 0.16, 0.0), smooth(nt, blots, 0.5, 0.66))
    spot = smooth(nt, voronoi(nt, co, 38.0), 0.09, 0.03)
    dsv = M(nt, 'ADD', M(nt, 'ADD', edge, foot), M(nt, 'MULTIPLY', spot, smooth(nt, e, 0.3, 0.05)), True)
    smudge = smooth(nt, noise(nt, scaled(nt, co, 6, 6, 10), 1.0, 3.0), 0.55, 0.75)
    col = mixc(nt, dsv, (0.92, 0.92, 0.90, 1), (0.045, 0.040, 0.034, 1))
    rough = mixf(nt, dsv, mixf(nt, smudge, 0.03, 0.14), 0.55)
    finish(nt, b, col, rough, metal=mixf(nt, dsv, 1.0, 0.05))
    mats[m.name] = m

    m, nt, b = new_mat('stainless', (0.70, 0.70, 0.68), 0.32, 1.0)
    col, rough = grime(nt, (0.70, 0.70, 0.68, 1), mixf(nt, noise(nt, scaled(nt, coords(nt), 400, 400, 4), 1.0), 0.26, 0.4), ao_k=0.6, ao_dist=0.02, dust=0.8)
    finish(nt, b, col, rough)
    mats[m.name] = m

    # baked enamel (the towel cabinet, the fixture): dust on top, chips at the edges
    for name, base in (('enamel_towels', (0.80, 0.78, 0.71)), ('enamel_tube', (0.83, 0.82, 0.77))):
        m, nt, b = new_mat(name, base, 0.36)
        col, rough = grime(nt, (*base, 1), 0.36, ao_k=0.7, ao_dist=0.03, dust=1.0, edge=0.7, edge_col=(0.14, 0.13, 0.12))
        finish(nt, b, col, rough)
        mats[m.name] = m
    m, nt, b = new_mat('slot_dark', (0.02, 0.02, 0.02), 0.6)
    mats[m.name] = m
    m, nt, b = new_mat('paper_towel', (0.60, 0.53, 0.40), 0.92)
    mats[m.name] = m
    m, nt, b = new_mat('paper_roll', (0.84, 0.82, 0.77), 0.9)
    col, rough = grime(nt, (0.84, 0.82, 0.77, 1), 0.9, ao_k=0.4, ao_dist=0.02)
    finish(nt, b, col, rough)
    mats[m.name] = m

    # the bucket and the mop
    m, nt, b = new_mat('galvanised', (0.56, 0.57, 0.56), 0.42, 0.85)
    co = coords(nt)
    spangle = voronoi(nt, co, 35.0, 'Color')
    col = mixc(nt, 0.25, (0.56, 0.57, 0.56, 1), spangle, 'MULTIPLY')
    col, rough = grime(nt, col, mixf(nt, noise(nt, co, 30.0), 0.35, 0.6), ao_k=0.8, ao_dist=0.04, foot=1.0, dust=0.3)
    _, _, z = xyz(nt, co)
    scum = band(nt, z, 0.16, 0.185, 0.008)
    col, rough = stain(nt, col, rough, scum, (0.30, 0.27, 0.20), 0.8, 0.8)
    finish(nt, b, col, rough, metal=mixf(nt, scum, 0.85, 0.3))
    mats[m.name] = m
    m, nt, b = new_mat('mop_water', (0.12, 0.11, 0.085), 0.04)
    mats[m.name] = m
    m, nt, b = new_mat('mop_wood', (0.34, 0.22, 0.11), 0.5)
    co = coords(nt)
    col = mixc(nt, noise(nt, scaled(nt, co, 60, 60, 2), 1.0), (0.34, 0.22, 0.11, 1), (0.22, 0.13, 0.06, 1))
    _, _, z = xyz(nt, co)
    col, rough = stain(nt, col, 0.5, band(nt, z, 0.9, 1.25, 0.08), (0.45, 0.40, 0.33), 0.8, 0.75)
    finish(nt, b, col, rough)
    mats[m.name] = m
    m, nt, b = new_mat('mop_strands', (0.56, 0.53, 0.46), 0.96)
    co = coords(nt)
    _, _, z = xyz(nt, co)
    col, rough = stain(nt, (0.56, 0.53, 0.46, 1), 0.96, smooth(nt, z, 0.30, 0.18), (0.32, 0.30, 0.25), 1.0)
    col, rough = grime(nt, col, rough, ao_k=0.8, ao_dist=0.03)
    finish(nt, b, col, rough)
    mats[m.name] = m

    # the lens: prismatic acrylic, dust and a few dead moths lying in its bottom
    m, nt, b = new_mat('tube_lens', (0.86, 0.88, 0.84), 0.3)
    co = coords(nt)
    x, y, z = xyz(nt, co)
    low = smooth(nt, z, R['ceil'] - 0.05, R['ceil'] - 0.075)
    moth = M(nt, 'MULTIPLY', smooth(nt, voronoi(nt, scaled(nt, co, 1, 3, 1), 9.0), 0.06, 0.03), smooth(nt, noise(nt, co, 3.0), 0.55, 0.6))
    dust = M(nt, 'MULTIPLY', low, M(nt, 'ADD', 0.3, noise(nt, co, 50.0)))
    col = mixc(nt, M(nt, 'MULTIPLY', dust, 0.5, True), (0.86, 0.88, 0.84, 1), (0.55, 0.50, 0.40, 1))
    col = mixc(nt, M(nt, 'MULTIPLY', moth, low, True), col, (0.10, 0.08, 0.06, 1))
    prism = voronoi(nt, scaled(nt, co, 1, 1, 0.2), 180.0, 'Distance')
    finish(nt, b, col, 0.3, normal=bump(nt, prism, 0.25, 0.001))
    b.inputs['Emission Color'].default_value = (0.94, 1.0, 0.92, 1)
    b.inputs['Emission Strength'].default_value = 0.0   # the preview sets this; the bake takes the base colour only
    mats[m.name] = m

    shell_materials(R, mats)
    return mats


def shell_materials(R, mats):
    # ---- floor: 12 in VCT, two lots, a replaced row, wax and dirt at the walls, a rust halo round the drain, a water mark under the basin
    m, nt, b = new_mat('shell_floor', (0.62, 0.56, 0.45), 0.45)
    co = coords(nt)
    x, y, z = xyz(nt, co)
    brick = node(nt, 'ShaderNodeTexBrick', offset=0.0, offset_frequency=1, squash=1.0, squash_frequency=1)
    setin(nt, brick.inputs['Vector'], co)
    brick.inputs['Scale'].default_value = 1.0
    brick.inputs['Brick Width'].default_value = 0.3048
    brick.inputs['Row Height'].default_value = 0.3048
    brick.inputs['Mortar Size'].default_value = 0.0008
    brick.inputs['Mortar Smooth'].default_value = 0.3
    brick.inputs['Bias'].default_value = 0.0
    brick.inputs['Color1'].default_value = (0.60, 0.545, 0.44, 1)
    brick.inputs['Color2'].default_value = (0.66, 0.60, 0.49, 1)
    brick.inputs['Mortar'].default_value = (0.20, 0.17, 0.13, 1)
    col = brick.outputs['Color']
    # one row of a later lot (greyer), along the south wall
    lot = band(nt, y, R['y_s'] - 0.01, R['y_s'] + 0.3048 * 1.0 - 0.02, 0.002)
    col = mixc(nt, M(nt, 'MULTIPLY', lot, 0.8), col, (0.55, 0.54, 0.50, 1))
    speck = smooth(nt, noise(nt, co, 220.0, 2.0), 0.62, 0.72)
    col = mixc(nt, M(nt, 'MULTIPLY', speck, 0.5), col, (0.30, 0.26, 0.20, 1))
    rough = mixf(nt, noise(nt, co, 4.0), 0.30, 0.55)
    # wax and dirt built up where the mop does not reach: AO, wide
    a = M(nt, 'SUBTRACT', 1.0, ao(nt, 0.28))
    dirt = M(nt, 'MULTIPLY', smooth(nt, a, 0.05, 0.6), M(nt, 'ADD', 0.6, noise(nt, co, 9.0, 6.0, 0.65)))
    col = mixc(nt, M(nt, 'MULTIPLY', dirt, 0.7, True), col, (0.16, 0.12, 0.07, 1), 'MULTIPLY')
    rough = mixf(nt, M(nt, 'MULTIPLY', dirt, 0.6, True), rough, 0.8)
    # the ring round the WC's foot
    ring = M(nt, 'MULTIPLY', smooth(nt, dist2(nt, co, R['wc_x'] + 0.07, R['wc_y'], 1 / 1.7, 1.0), 0.16, 0.12), smooth(nt, noise(nt, co, 14.0), 0.35, 0.55))
    col, rough = stain(nt, col, rough, ring, (0.48, 0.36, 0.18), 0.9, 0.7)
    # under the basin: dried drips
    drip = M(nt, 'MULTIPLY', smooth(nt, dist2(nt, co, R['basin_x'], R['y_n'] - 0.16, 1.0, 1.4), 0.24, 0.08), smooth(nt, noise(nt, co, 18.0), 0.45, 0.6))
    col, rough = stain(nt, col, rough, drip, (0.55, 0.47, 0.36), 0.7, 0.25)
    # the floor drain: grate, rust halo
    dr = dist2(nt, co, R['drain_x'], R['drain_y'])
    halo = M(nt, 'MULTIPLY', smooth(nt, dr, 0.16, 0.06), M(nt, 'ADD', 0.4, noise(nt, co, 20.0)))
    col, rough = stain(nt, col, rough, halo, (0.45, 0.25, 0.10), 0.9, 0.6)
    rim = band(nt, dr, 0.050, 0.062, 0.002)
    grate = M(nt, 'MULTIPLY', smooth(nt, dr, 0.051, 0.049), smooth(nt, M(nt, 'ABSOLUTE', M(nt, 'SINE', M(nt, 'MULTIPLY', x, 520.0))), 0.6, 0.75))
    col = mixc(nt, rim, col, (0.40, 0.38, 0.34, 1))
    col = mixc(nt, grate, col, (0.015, 0.012, 0.01, 1))
    metal = mixf(nt, rim, 0.0, 0.7)
    height = M(nt, 'SUBTRACT', M(nt, 'MULTIPLY', brick.outputs['Fac'], -1.0), M(nt, 'MULTIPLY', grate, 1.0))
    finish(nt, b, col, rough, metal=metal, normal=bump(nt, M(nt, 'ADD', height, M(nt, 'MULTIPLY', noise(nt, co, 30.0), 0.15)), 0.35, 0.0015))
    mats[m.name] = m

    # ---- lower walls: 4.25 in cream glaze, grey-brown grout, a green bullnose course, runs under the basin and behind the WC
    m, nt, b = new_mat('shell_tile', (0.83, 0.79, 0.66), 0.12)
    uv = node(nt, 'ShaderNodeUVMap', uv_map='Meters').outputs['UV']
    s, h, _ = xyz(nt, uv)
    co = coords(nt)
    x, y, z = xyz(nt, co)
    brick = node(nt, 'ShaderNodeTexBrick', offset=0.0, offset_frequency=1, squash=1.0, squash_frequency=1)
    setin(nt, brick.inputs['Vector'], uv)
    brick.inputs['Scale'].default_value = 1.0
    brick.inputs['Brick Width'].default_value = 0.108
    brick.inputs['Row Height'].default_value = 0.108
    brick.inputs['Mortar Size'].default_value = 0.0016
    brick.inputs['Mortar Smooth'].default_value = 0.4
    brick.inputs['Bias'].default_value = 0.0
    brick.inputs['Color1'].default_value = (0.82, 0.78, 0.64, 1)
    brick.inputs['Color2'].default_value = (0.86, 0.82, 0.69, 1)
    grout_low = smooth(nt, z, 0.5, 0.0)
    brick.inputs['Mortar'].default_value = (0.38, 0.34, 0.27, 1)
    col = brick.outputs['Color']
    mortar = brick.outputs['Fac']
    col = mixc(nt, M(nt, 'MULTIPLY', mortar, M(nt, 'MULTIPLY', grout_low, 0.8)), col, (0.18, 0.15, 0.10, 1))
    rough = mixf(nt, mortar, mixf(nt, noise(nt, co, 12.0), 0.08, 0.2), 0.85)
    cap = smooth(nt, z, 1.395, 1.405)
    col = mixc(nt, cap, col, (0.21, 0.33, 0.26, 1))
    rough = mixf(nt, cap, rough, 0.18)
    a = M(nt, 'SUBTRACT', 1.0, ao(nt, 0.12))
    dirt = M(nt, 'MULTIPLY', smooth(nt, a, 0.05, 0.55), M(nt, 'ADD', 0.5, noise(nt, co, 8.0, 6.0, 0.6)))
    col = mixc(nt, M(nt, 'MULTIPLY', dirt, 0.55, True), col, (0.14, 0.11, 0.07, 1), 'MULTIPLY')
    # splash at the foot
    col = mixc(nt, M(nt, 'MULTIPLY', smooth(nt, z, 0.14, 0.0), M(nt, 'ADD', 0.3, noise(nt, co, 25.0))), col, (0.45, 0.38, 0.27, 1), 'MULTIPLY')
    # runs under the basin (north wall) and behind the WC (east wall)
    runs = streaks(nt, co, 45.0, 1.4, 0.5, 0.7)
    under_basin = M(nt, 'MULTIPLY', M(nt, 'MULTIPLY', smooth(nt, M(nt, 'ABSOLUTE', M(nt, 'SUBTRACT', x, R['basin_x'])), 0.30, 0.12), smooth(nt, z, 0.72, 0.4)), smooth(nt, y, R['y_n'] - 0.02, R['y_n'] + 0.0))
    col, rough = stain(nt, col, rough, M(nt, 'MULTIPLY', under_basin, runs), (0.52, 0.40, 0.24), 0.8, 0.4)
    behind_wc = M(nt, 'MULTIPLY', M(nt, 'MULTIPLY', smooth(nt, M(nt, 'ABSOLUTE', M(nt, 'SUBTRACT', y, R['wc_y'])), 0.32, 0.18), smooth(nt, z, 0.45, 0.05)), smooth(nt, x, R['x_e'] - 0.02, R['x_e']))
    col, rough = stain(nt, col, rough, M(nt, 'MULTIPLY', behind_wc, M(nt, 'ADD', 0.4, runs)), (0.55, 0.42, 0.20), 0.8, 0.45)
    # two chipped tiles (west of the basin, and by the door)
    chips = M(nt, 'ADD', smooth(nt, dist2(nt, uv, 0.23, 1.05), 0.03, 0.018), smooth(nt, dist2(nt, uv, 6.40, 0.35), 0.025, 0.014))   # on the perimeter (s, h)
    chip_mask = M(nt, 'MULTIPLY', chips, smooth(nt, noise(nt, co, 60.0), 0.4, 0.55), True)
    col = mixc(nt, chip_mask, col, (0.55, 0.50, 0.42, 1))
    rough = mixf(nt, chip_mask, rough, 0.9)
    height = M(nt, 'ADD', M(nt, 'MULTIPLY', mortar, -1.0), M(nt, 'MULTIPLY', chip_mask, -0.7))
    finish(nt, b, col, rough, normal=bump(nt, M(nt, 'ADD', height, M(nt, 'MULTIPLY', noise(nt, scaled(nt, uv, 9.26, 9.26, 1), 3.0), 0.08)), 0.45, 0.0015))
    mats[m.name] = m

    # ---- upper walls: cream semi-gloss gone yellow, scuffs at hip height (above the tiles), a brown streak from the fan, a ceiling leak
    m, nt, b = new_mat('shell_paint', (0.78, 0.74, 0.60), 0.5)
    co = coords(nt)
    x, y, z = xyz(nt, co)
    col = mixc(nt, smooth(nt, noise(nt, co, 2.5, 4.0), 0.35, 0.7), (0.80, 0.76, 0.62, 1), (0.70, 0.64, 0.47, 1))
    rough = mixf(nt, noise(nt, co, 15.0), 0.42, 0.6)
    col, rough = grime(nt, col, rough, ao_k=0.5, ao_dist=0.15)
    fan = M(nt, 'MULTIPLY', M(nt, 'MULTIPLY', smooth(nt, M(nt, 'ABSOLUTE', M(nt, 'SUBTRACT', y, R['fan_y'])), 0.24, 0.10), smooth(nt, z, R['fan_z'] - 0.65, R['fan_z'] - 0.1)),
            M(nt, 'MULTIPLY', smooth(nt, z, R['fan_z'] + 0.2, R['fan_z'] + 0.15), smooth(nt, x, R['x_e'] - 0.02, R['x_e'])))
    col, rough = stain(nt, col, rough, M(nt, 'MULTIPLY', fan, M(nt, 'ADD', 0.3, streaks(nt, co, 30.0, 1.2, 0.45, 0.7))), (0.40, 0.30, 0.18), 0.9, 0.7)
    leak = M(nt, 'MULTIPLY', smooth(nt, dist2(nt, co, R['x_e'], R['y_s'], 1.0, 1.0), 0.6, 0.2), smooth(nt, z, 1.75, 2.45))
    edge_ring = M(nt, 'MULTIPLY', leak, smooth(nt, noise(nt, co, 6.0, 5.0), 0.45, 0.62))
    col, rough = stain(nt, col, rough, edge_ring, (0.62, 0.50, 0.30), 0.8)
    finish(nt, b, col, rough, normal=bump(nt, noise(nt, co, 40.0, 3.0), 0.08, 0.002))
    mats[m.name] = m

    m, nt, b = new_mat('ctx_ceiling', (0.80, 0.79, 0.74), 0.9)
    mats[m.name] = m
    m, nt, b = new_mat('clay', (0.6, 0.6, 0.6), 0.6)
    mats[m.name] = m
    return mats
