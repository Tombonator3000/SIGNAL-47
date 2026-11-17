"""Tom's Happy Happy Funtimes Emporium: the 1980s home-video logo, built and rendered by Blender (EEVEE).

  blender -b --factory-startup -P logo_scene.py -- OUT_DIR PASS [FRAME ...]

PASS is 'bg' (grid, horizon glow, lasers on black) or 'fg' (the letters, neon and sparkles on a
transparent film). With frame numbers only those stills are rendered; without, the whole animation.
Both passes are put together, trailed, glowed and worn like a tape by build_bumper.py.
Fonts: Racing Sans One, Russo One, Michroma, Mr Dafoe (SIL OFL 1.1, fonts/*-LICENSE.txt)."""
import math
import os
import sys

import bpy

HERE = os.path.dirname(os.path.abspath(__file__))
FONTS = os.path.join(HERE, 'fonts')
argv = sys.argv[sys.argv.index('--') + 1:]
OUT, PASS = argv[0], argv[1]
STILLS = [int(a) for a in argv[2:]]
FPS, ANIM, LOOP = 30, 270, 120
FRAMES = ANIM + LOOP   # the animation, then one turn of the hold (it repeats: everything in it comes round in LOOP frames)
TURN = 2 * math.pi / LOOP
W, H = 960, 720

# ---------- an empty scene ----------
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
for engine in ('BLENDER_EEVEE', 'BLENDER_EEVEE_NEXT'):
    try:
        scene.render.engine = engine
        break
    except TypeError:
        pass
scene.render.resolution_x, scene.render.resolution_y, scene.render.resolution_percentage = W, H, 100
scene.render.fps = FPS
scene.frame_start, scene.frame_end = 1, FRAMES
scene.render.image_settings.file_format = 'PNG'
scene.render.image_settings.color_mode = 'RGBA' if PASS == 'fg' else 'RGB'
scene.render.film_transparent = PASS == 'fg'
scene.view_settings.view_transform = 'Standard'
scene.view_settings.look = 'None'
try:
    scene.eevee.taa_render_samples = 24
except AttributeError:
    pass

fg = bpy.data.collections.new('fg')
bg = bpy.data.collections.new('bg')
scene.collection.children.link(fg)
scene.collection.children.link(bg)


# ---------- easing ----------
def clamp01(t):
    return max(0.0, min(1.0, t))


def out_cubic(t):
    t = clamp01(t)
    return 1 - (1 - t) ** 3


def out_back(t, s=1.9):
    t = clamp01(t) - 1
    return t * t * ((s + 1) * t + s) + 1


def in_out(t):
    t = clamp01(t)
    return t * t * (3 - 2 * t)


def span(f, a, b):
    return clamp01((f - a) / float(b - a))


def lerp(a, b, t):
    return a + (b - a) * t


def again(f):
    """The hold repeats the animation's last LOOP frames: what happens once there (the light over the chrome, the
    stars) happens again every turn."""
    return f if f <= ANIM else ANIM - LOOP + 1 + (f - ANIM - 1) % LOOP


def key(owner, path, fn, index=-1):
    for f in range(1, FRAMES + 1):
        v = fn(f)
        if index >= 0:
            getattr(owner, path)[index] = v
        else:
            setattr(owner, path, v)
        owner.keyframe_insert(path, index=index, frame=f)


def key_xyz(ob, path, fn):
    for f in range(1, FRAMES + 1):
        setattr(ob, path, fn(f))
        ob.keyframe_insert(path, frame=f)


# ---------- materials ----------
def new_mat(name):
    m = bpy.data.materials.new(name)
    try:
        m.use_nodes = True
    except Exception:
        pass
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    return m, nt, nt.nodes.new('ShaderNodeOutputMaterial')


def ramp(nt, stops):
    r = nt.nodes.new('ShaderNodeValToRGB')
    els = r.color_ramp.elements
    while len(els) < len(stops):
        els.new(0.5)
    for el, (pos, col) in zip(els, stops):
        el.position = pos
        el.color = (col[0], col[1], col[2], 1)
    return r


ALPHA = {}  # material name -> its opacity socket
GLINTS = []  # Value nodes: the world x + 0.6 z the light band is at


def face_mat(name, stops, lo, hi, gloss=0.05):
    """A letter's front: the painted chrome (sky, bright horizon, dark earth, sand) up the letter, a light
    band that can sweep over it, and a little of the room in it."""
    m, nt, out = new_mat(name)
    tc = nt.nodes.new('ShaderNodeTexCoord')
    sep = nt.nodes.new('ShaderNodeSeparateXYZ')
    nt.links.new(tc.outputs['Object'], sep.inputs[0])
    mr = nt.nodes.new('ShaderNodeMapRange')
    mr.inputs['From Min'].default_value, mr.inputs['From Max'].default_value = lo, hi
    nt.links.new(sep.outputs['Y'], mr.inputs['Value'])
    cr = ramp(nt, stops)
    nt.links.new(mr.outputs[0], cr.inputs[0])
    em = nt.nodes.new('ShaderNodeEmission')
    nt.links.new(cr.outputs[0], em.inputs['Color'])
    # the light band: |x + 0.6 z - at| inside a narrow width
    geo = nt.nodes.new('ShaderNodeNewGeometry')
    dot = nt.nodes.new('ShaderNodeVectorMath')
    dot.operation = 'DOT_PRODUCT'
    dot.inputs[1].default_value = (1, 0, 0.6)
    nt.links.new(geo.outputs['Position'], dot.inputs[0])
    at = nt.nodes.new('ShaderNodeValue')
    at.outputs[0].default_value = -40
    GLINTS.append(at)
    sub = nt.nodes.new('ShaderNodeMath')
    sub.operation = 'SUBTRACT'
    nt.links.new(dot.outputs['Value'], sub.inputs[0])
    nt.links.new(at.outputs[0], sub.inputs[1])
    ab = nt.nodes.new('ShaderNodeMath')
    ab.operation = 'ABSOLUTE'
    nt.links.new(sub.outputs[0], ab.inputs[0])
    band = nt.nodes.new('ShaderNodeMapRange')
    band.inputs['From Min'].default_value, band.inputs['From Max'].default_value = 0.0, 0.55
    band.inputs['To Min'].default_value, band.inputs['To Max'].default_value = 2.6, 0.0
    nt.links.new(ab.outputs[0], band.inputs['Value'])
    em2 = nt.nodes.new('ShaderNodeEmission')
    em2.inputs['Color'].default_value = (1, 1, 1, 1)
    nt.links.new(band.outputs[0], em2.inputs['Strength'])
    add = nt.nodes.new('ShaderNodeAddShader')
    nt.links.new(em.outputs[0], add.inputs[0])
    nt.links.new(em2.outputs[0], add.inputs[1])
    gl = nt.nodes.new('ShaderNodeBsdfGlossy')
    gl.inputs['Roughness'].default_value = 0.12
    mix = nt.nodes.new('ShaderNodeMixShader')
    mix.inputs[0].default_value = gloss
    nt.links.new(add.outputs[0], mix.inputs[1])
    nt.links.new(gl.outputs[0], mix.inputs[2])
    nt.links.new(mix.outputs[0], out.inputs['Surface'])
    return m


def bevel_mat(name, col):
    m, nt, out = new_mat(name)
    p = nt.nodes.new('ShaderNodeBsdfPrincipled')
    p.inputs['Base Color'].default_value = (col[0], col[1], col[2], 1)
    p.inputs['Metallic'].default_value = 1
    p.inputs['Roughness'].default_value = 0.1
    nt.links.new(p.outputs[0], out.inputs['Surface'])
    return m


def side_mat(name, near, far, depth):
    """The block behind the letter: its colour from the front edge back."""
    m, nt, out = new_mat(name)
    tc = nt.nodes.new('ShaderNodeTexCoord')
    sep = nt.nodes.new('ShaderNodeSeparateXYZ')
    nt.links.new(tc.outputs['Object'], sep.inputs[0])
    mr = nt.nodes.new('ShaderNodeMapRange')
    mr.inputs['From Min'].default_value, mr.inputs['From Max'].default_value = depth, -depth
    nt.links.new(sep.outputs['Z'], mr.inputs['Value'])
    cr = ramp(nt, [(0.0, near), (1.0, far)])
    nt.links.new(mr.outputs[0], cr.inputs[0])
    em = nt.nodes.new('ShaderNodeEmission')
    nt.links.new(cr.outputs[0], em.inputs['Color'])
    gl = nt.nodes.new('ShaderNodeBsdfGlossy')
    gl.inputs['Roughness'].default_value = 0.2
    mix = nt.nodes.new('ShaderNodeMixShader')
    mix.inputs[0].default_value = 0.15
    nt.links.new(em.outputs[0], mix.inputs[1])
    nt.links.new(gl.outputs[0], mix.inputs[2])
    nt.links.new(mix.outputs[0], out.inputs['Surface'])
    return m


def glow_mat(name, col, strength=2.0, fade=False):
    """Plain light. Returns the material and its strength socket (for flicker). fade: thinner with distance."""
    m, nt, out = new_mat(name)
    em = nt.nodes.new('ShaderNodeEmission')
    em.inputs['Color'].default_value = (col[0], col[1], col[2], 1)
    em.inputs['Strength'].default_value = strength
    if fade:
        cam = nt.nodes.new('ShaderNodeCameraData')
        mr = nt.nodes.new('ShaderNodeMapRange')
        mr.inputs['From Min'].default_value, mr.inputs['From Max'].default_value = 6, 150
        mr.inputs['To Min'].default_value, mr.inputs['To Max'].default_value = strength, 0.0
        nt.links.new(cam.outputs['View Z Depth'], mr.inputs['Value'])
        nt.links.new(mr.outputs[0], em.inputs['Strength'])
    tr = nt.nodes.new('ShaderNodeBsdfTransparent')
    mix = nt.nodes.new('ShaderNodeMixShader')
    mix.inputs[0].default_value = 1.0
    nt.links.new(tr.outputs[0], mix.inputs[1])
    nt.links.new(em.outputs[0], mix.inputs[2])
    nt.links.new(mix.outputs[0], out.inputs['Surface'])
    m['alpha'] = 1.0
    ALPHA[name] = mix.inputs[0]
    return m, em.inputs['Strength']


CHROME = [(0.0, (1.0, 0.86, 0.55)), (0.26, (1.0, 0.5, 0.1)), (0.44, (0.2, 0.07, 0.02)), (0.485, (0.03, 0.01, 0.01)), (0.5, (1, 1, 1)), (0.55, (0.6, 0.9, 1.0)), (0.7, (0.1, 0.5, 1.0)), (0.86, (0.02, 0.22, 0.9)), (1.0, (0.0, 0.04, 0.45))]
GOLD = [(0.0, (1.0, 0.82, 0.3)), (0.28, (0.95, 0.42, 0.0)), (0.44, (0.4, 0.1, 0.0)), (0.485, (0.16, 0.03, 0.0)), (0.5, (1.0, 1.0, 0.85)), (0.58, (1.0, 0.88, 0.25)), (0.8, (1.0, 0.6, 0.02)), (1.0, (0.8, 0.3, 0.0))]


# ---------- text ----------
def text_mesh(name, body, font, size, extrude, bevel, shear=0.0, spacing=1.0, coll=fg):
    cu = bpy.data.curves.new(name + '_c', 'FONT')
    cu.body = body
    cu.font = bpy.data.fonts.load(os.path.join(FONTS, font), check_existing=True)
    cu.size, cu.extrude, cu.bevel_depth, cu.bevel_resolution = size, extrude, bevel, 2
    cu.shear, cu.space_character = shear, spacing
    cu.align_x, cu.align_y = 'CENTER', 'BOTTOM_BASELINE'
    tmp = bpy.data.objects.new(name + '_t', cu)
    scene.collection.objects.link(tmp)
    deps = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(tmp.evaluated_get(deps))
    bpy.data.objects.remove(tmp)
    ob = bpy.data.objects.new(name, me)
    coll.objects.link(ob)
    ob.rotation_euler = (math.pi / 2, 0, 0)  # standing, facing the camera (-Y)
    xs = [v.co.x for v in me.vertices]
    ys = [v.co.y for v in me.vertices]
    ob['w'], ob['x0'], ob['x1'], ob['y0'], ob['y1'] = max(xs) - min(xs), min(xs), max(xs), min(ys), max(ys)
    return ob


def dress(ob, face, bevel, side):
    me = ob.data
    for m in (face, bevel, side):
        me.materials.append(m)
    for p in me.polygons:
        nz = p.normal.z
        p.material_index = 0 if nz > 0.9 else 2 if nz < 0.25 else 1
        p.use_smooth = p.material_index == 1


def fit(ob, width):
    s = width / ob['w']
    ob.scale = (s, s, s)
    return s


def parent(name, coll=fg):
    e = bpy.data.objects.new(name, None)
    coll.objects.link(e)
    return e


# ---------- the letters ----------
DEPTH = 0.3
happy_face = face_mat('happy_face', CHROME, 0.0, 0.72)
happy_bev = bevel_mat('happy_bev', (0.95, 0.97, 1.0))
happy_side = side_mat('happy_side', (0.1, 0.35, 1.0), (0.35, 0.0, 0.5), DEPTH)
fun_face = face_mat('fun_face', GOLD, 0.0, 0.72)
fun_bev = bevel_mat('fun_bev', (1.0, 0.78, 0.3))
fun_side = side_mat('fun_side', (1.0, 0.3, 0.0), (0.45, 0.0, 0.12), DEPTH)

LAND1, LAND2, LAND3 = 50, 65, 96  # HAPPY, HAPPY, FUNTIMES


def word(name, body, font, width, face, bevel, side, shear=0.0):
    ob = text_mesh(name, body, font, 1.0, DEPTH, 0.03, shear)
    dress(ob, face, bevel, side)
    hold = parent(name + '_at')
    ob.parent = hold
    ob.parent_type = 'OBJECT'
    ob.rotation_euler = (math.pi / 2, 0, 0)
    return ob, hold


# HAPPY HAPPY: two words, 8.3 across, base z 1.2
h1, h1at = word('happy1', 'HAPPY', 'RacingSansOne-Regular.ttf', 0, happy_face, happy_bev, happy_side)
h2, h2at = word('happy2', 'HAPPY', 'RacingSansOne-Regular.ttf', 0, happy_face, happy_bev, happy_side)
GAP = 0.42
s = (8.3 - GAP) / (h1['w'] + h2['w'])
for o in (h1, h2):
    o.scale = (s, s, s)
ww = h1['w'] * s
H1X, H2X, HZ = -(ww + GAP) / 2, (ww + GAP) / 2, 1.22
# centre each word on its holder
for o in (h1, h2):
    o.location = (-(o['x0'] + o['x1']) / 2 * s, 0, 0)


def fly(hold, x, z, land, side):
    def loc(f):
        t = span(f, land - 44, land)
        e = out_back(t, 1.4)
        return (lerp(side * 7.5, x, e), lerp(-17.0, 0.0, e), lerp(4.6, z, e))

    def rot(f):
        t = span(f, land - 44, land)
        e = out_cubic(t)
        return (lerp(side * 0.9, 0, e), lerp(-side * 1.2, 0, e), lerp(side * 2.6, 0, e))
    key_xyz(hold, 'location', loc)
    key_xyz(hold, 'rotation_euler', rot)


fly(h1at, H1X, HZ, LAND1, -1)
fly(h2at, H2X, HZ, LAND2, 1)

# FUNTIMES: gold, 9.0 across, flips up out of the floor
fu, fuat = word('funtimes', 'FUNTIMES', 'RussoOne-Regular.ttf', 0, fun_face, fun_bev, fun_side, shear=0.18)
s = 9.0 / fu['w']
fu.scale = (s, s, s)
fu.location = (-(fu['x0'] + fu['x1']) / 2 * s, 0, 0)
FZ = -0.28


def fu_loc(f):
    e = out_back(span(f, LAND3 - 34, LAND3), 1.6)
    return (0, lerp(3.0, 0.0, e), lerp(-5.2, FZ, e))


def fu_rot(f):
    e = out_cubic(span(f, LAND3 - 34, LAND3))
    return (lerp(-1.75, 0, e), 0, 0)


key_xyz(fuat, 'location', fu_loc)
key_xyz(fuat, 'rotation_euler', fu_rot)

# EMPORIUM: letter by letter, from very wide apart to their places
emp_mat, emp_strength = glow_mat('emporium', (0.45, 0.95, 1.0), 1.15)
letters = [text_mesh('emp%d' % i, ch, 'Michroma-Regular.ttf', 0.6, 0.03, 0.006) for i, ch in enumerate('EMPORIUM')]
for o in letters:
    o.data.materials.append(emp_mat)
EZ, EGAP, EW0, EW1 = -1.14, 0.3, 112, 142
widths = [o['w'] for o in letters]
total = sum(widths) + EGAP * (len(letters) - 1)
finals, x = [], -total / 2
for o, w in zip(letters, widths):
    finals.append(x + w / 2 - (o['x0'] + o['x1']) / 2)
    x += w + EGAP
for o, fx in zip(letters, finals):
    centre = fx + (o['x0'] + o['x1']) / 2

    def loc(f, o=o, fx=fx, centre=centre):
        e = out_cubic(span(f, EW0, EW1))
        spread = lerp(5.5, 1.0, e)
        return (centre * spread - (o['x0'] + o['x1']) / 2, lerp(-6.0, 0.0, e), EZ)
    key_xyz(o, 'location', loc)
key(ALPHA['emporium'], 'default_value', lambda f: in_out(span(f, EW0, EW0 + 12)))

# the rules either side of EMPORIUM
rule_mat, _ = glow_mat('rule', (1.0, 0.2, 0.7), 1.1)
for side in (-1, 1):
    me = bpy.data.meshes.new('rule')
    x0, x1 = total / 2 + 0.3, 5.3
    me.from_pydata([(0, 0, -0.03), (x1 - x0, 0, -0.03), (x1 - x0, 0, 0.03), (0, 0, 0.03)], [], [(0, 1, 2, 3)])
    ob = bpy.data.objects.new('rule', me)
    fg.objects.link(ob)
    me.materials.append(rule_mat)
    ob.location = (side * x0, 0, EZ + 0.2)
    key_xyz(ob, 'scale', lambda f, side=side: (side * max(0.0001, out_cubic(span(f, EW1 - 6, EW1 + 14))), 1, 1))


# the neon: "Tom's" above, "Home Video" below
def neon(name, body, size, col, at, tilt, on, font='MrDafoe-Regular.ttf'):
    m, strength = glow_mat(name, col, 0.0)
    ob = text_mesh(name, body, font, size, 0.025, 0.012)
    ob.data.materials.append(m)
    ob.location = (at[0] - (ob['x0'] + ob['x1']) / 2, 0, at[1])
    ob.rotation_euler = (math.pi / 2, tilt, 0)
    flick = [(0, 0.0), (1, 1.3), (3, 0.1), (6, 0.06), (7, 1.2), (9, 0.2), (12, 1.0), (13, 0.12), (16, 1.3)]

    def level(f):
        d = f - on
        if d < 0:
            return 0.06
        v = 0.06
        for k, lv in flick:
            if d >= k:
                v = lv
        return v if d < 16 else 1.3 + 0.1 * math.sin(f * TURN * 40)
    key(strength, 'default_value', level)
    return ob


neon('toms', "Tom's", 1.75, (1.0, 0.08, 0.55), (-2.75, 2.42), math.radians(-7), 150)
neon('homevideo', 'Home Video', 1.02, (0.05, 0.9, 1.0), (2.35, -2.2), math.radians(-5), 172)

# sparkles: four-pointed stars that pop where the light catches
spark_mat, _ = glow_mat('spark', (1, 1, 1), 3.0)


def sparkle(at, when, size):
    pts, n = [], 16
    for i in range(n):
        a = 2 * math.pi * i / n
        r = (1.0 if i % 4 == 0 else 0.07) if i % 2 == 0 else 0.045
        pts.append((r * math.cos(a), 0, r * math.sin(a)))
    me = bpy.data.meshes.new('spark')
    me.from_pydata(pts + [(0, 0, 0)], [], [(i, (i + 1) % n, n) for i in range(n)])
    ob = bpy.data.objects.new('spark', me)
    fg.objects.link(ob)
    me.materials.append(spark_mat)
    ob.location = (at[0], -DEPTH - 0.15, at[1])

    def sc(f):
        v = max(0.0, 1 - abs(again(f) - when) / 9.0) ** 1.4 * size
        return (max(v, 0.0001),) * 3
    key_xyz(ob, 'scale', sc)
    key_xyz(ob, 'rotation_euler', lambda f: (0, (again(f) - when) * 0.05, 0))


sparkle((-4.25, 1.98), LAND1 + 3, 1.25)
sparkle((4.15, 1.3), LAND2 + 3, 1.05)
sparkle((-4.35, 0.62), LAND3 + 3, 1.7)
sparkle((4.3, -0.2), LAND3 + 9, 1.2)
sparkle((0.3, 2.02), 206, 1.5)
sparkle((3.3, 0.66), 224, 1.25)

# the light band over the chrome, twice
for at in GLINTS:
    def band(f):
        f = again(f)
        if f < 186:
            return lerp(-9.0, 9.0, span(f, LAND3 + 6, LAND3 + 30)) if f < LAND3 + 30 else 40.0
        return lerp(-9.0, 9.0, span(f, 196, 232)) if f < 232 else 40.0
    key(at.outputs[0], 'default_value', band)

# ---------- the room the chrome sees (fg pass only) ----------
world = bpy.data.worlds.new('room')
scene.world = world
try:
    world.use_nodes = True
except Exception:
    pass
wnt = world.node_tree
for n in list(wnt.nodes):
    wnt.nodes.remove(n)
wout = wnt.nodes.new('ShaderNodeOutputWorld')
wbg = wnt.nodes.new('ShaderNodeBackground')
wnt.links.new(wbg.outputs[0], wout.inputs['Surface'])
if PASS == 'fg':
    tc = wnt.nodes.new('ShaderNodeTexCoord')
    mp = wnt.nodes.new('ShaderNodeMapping')
    mp.vector_type = 'VECTOR'
    wnt.links.new(tc.outputs['Generated'], mp.inputs['Vector'])
    sep = wnt.nodes.new('ShaderNodeSeparateXYZ')
    wnt.links.new(mp.outputs[0], sep.inputs[0])
    mr = wnt.nodes.new('ShaderNodeMapRange')
    mr.inputs['From Min'].default_value, mr.inputs['From Max'].default_value = -1, 1
    wnt.links.new(sep.outputs['Z'], mr.inputs['Value'])
    cr = ramp(wnt, [(0.0, (0.3, 0.12, 0.03)), (0.42, (1.0, 0.7, 0.4)), (0.49, (0.06, 0.02, 0.01)), (0.51, (1, 1, 1)), (0.62, (0.6, 0.85, 1.0)), (1.0, (0.02, 0.16, 0.8))])
    wnt.links.new(mr.outputs[0], cr.inputs[0])
    wnt.links.new(cr.outputs[0], wbg.inputs['Color'])
    wbg.inputs['Strength'].default_value = 1.0
    rot = mp.inputs['Rotation']
    for f in range(1, FRAMES + 1):
        rot.default_value = (0.5 * math.sin(f * TURN), 0.35 * math.sin(f * TURN + 1), 0)
        rot.keyframe_insert('default_value', frame=f)
else:
    wbg.inputs['Color'].default_value = (0, 0, 0, 1)
    wbg.inputs['Strength'].default_value = 0

# ---------- the floor, the horizon and the lasers (bg pass) ----------
FLOOR, CELL = -2.75, 2.0
grid_mat, _ = glow_mat('grid', (1.0, 0.05, 0.72), 1.25, fade=True)
verts, faces = [], []


def quad(a, b, c, d):
    n = len(verts)
    verts.extend([a, b, c, d])
    faces.append((n, n + 1, n + 2, n + 3))


LW = 0.035
for i in range(-45, 46):
    x = i * CELL
    quad((x - LW, -20, 0), (x + LW, -20, 0), (x + LW, 260, 0), (x - LW, 260, 0))
for j in range(-10, 131):
    y = j * CELL
    quad((-90, y - LW, 0), (90, y - LW, 0), (90, y + LW, 0), (-90, y + LW, 0))
gme = bpy.data.meshes.new('grid')
gme.from_pydata(verts, [], faces)
grid = bpy.data.objects.new('grid', gme)
bg.objects.link(grid)
gme.materials.append(grid_mat)
key_xyz(grid, 'location', lambda f: (0, -((f / 6.0) % CELL), FLOOR))

# the glow along the horizon
hm, hnt, hout = new_mat('horizon')
tc = hnt.nodes.new('ShaderNodeTexCoord')
sep = hnt.nodes.new('ShaderNodeSeparateXYZ')
hnt.links.new(tc.outputs['Generated'], sep.inputs[0])
cr = ramp(hnt, [(0.0, (1.0, 0.36, 0.62)), (0.012, (0.78, 0.1, 0.6)), (0.05, (0.22, 0.03, 0.4)), (0.15, (0.035, 0.01, 0.13)), (0.4, (0.004, 0.0, 0.03)), (1.0, (0.0, 0.0, 0.01))])
hnt.links.new(sep.outputs['Z'], cr.inputs[0])
hem = hnt.nodes.new('ShaderNodeEmission')
hem.inputs['Strength'].default_value = 1.0
hnt.links.new(cr.outputs[0], hem.inputs['Color'])
hnt.links.new(hem.outputs[0], hout.inputs['Surface'])
hme = bpy.data.meshes.new('horizon')
hme.from_pydata([(-900, 0, 0), (900, 0, 0), (900, 0, 330), (-900, 0, 330)], [], [(0, 1, 2, 3)])
hor = bpy.data.objects.new('horizon', hme)
bg.objects.link(hor)
hme.materials.append(hm)
hor.location = (0, 262, FLOOR)

# the lasers: from a point on the horizon out past the camera, two fans turning against each other
SRC = (0.0, 70.0, FLOOR + 1.6)
cols = [(0.1, 0.95, 1.0), (1.0, 0.12, 0.9), (1.0, 0.85, 0.1)]
fans = [parent('fan%d' % k, bg) for k in range(2)]
for k, fan in enumerate(fans):
    fan.location = SRC
    key_xyz(fan, 'rotation_euler', lambda f, k=k: (0, (0.34 if k else -0.34) * math.sin(f * TURN + k * 1.3), 0))
beam_mats = [glow_mat('beam%d' % i, c, 1.15)[0] for i, c in enumerate(cols)]
for i in range(10):
    a = math.radians(14 + i * 17)
    end = (17 * math.cos(a), -84.0, 17 * math.sin(a) + 1.0)
    px, pz = -math.sin(a), math.cos(a)
    w0, w1 = 0.03, 0.13
    me = bpy.data.meshes.new('beam')
    me.from_pydata([(-px * w0, 0, -pz * w0), (px * w0, 0, pz * w0), (end[0] + px * w1, end[1], end[2] + pz * w1), (end[0] - px * w1, end[1], end[2] - pz * w1)], [], [(0, 1, 2, 3)])
    ob = bpy.data.objects.new('beam', me)
    bg.objects.link(ob)
    me.materials.append(beam_mats[i % 3])
    ob.parent = fans[i % 2]
    on = 70 + i * 4
    key_xyz(ob, 'scale', lambda f, on=on: (1, max(0.0001, out_cubic(span(f, on, on + 12))), 1))

# ---------- the camera: low, looking up, a slow push in ----------
cam_data = bpy.data.cameras.new('cam')
cam_data.lens, cam_data.sensor_width = 35, 36
cam_data.clip_start, cam_data.clip_end = 0.1, 2000
cam = bpy.data.objects.new('cam', cam_data)
scene.collection.objects.link(cam)
scene.camera = cam
AIM = 0.62


def cam_loc(f):
    return (0, lerp(-12.4, -10.6, out_cubic(span(f, 1, ANIM))), -1.35)


for f in range(1, FRAMES + 1):
    loc = cam_loc(f)
    cam.location = loc
    pitch = math.atan2(AIM - loc[2], -loc[1])
    cam.rotation_euler = (math.pi / 2 + pitch, 0, 0)
    cam.keyframe_insert('location', frame=f)
    cam.keyframe_insert('rotation_euler', frame=f)

# ---------- render ----------
for c in scene.view_layers[0].layer_collection.children:
    c.exclude = c.name != PASS
os.makedirs(OUT, exist_ok=True)
if STILLS:
    for f in STILLS:
        scene.frame_set(f)
        scene.render.filepath = os.path.join(OUT, '%s_%04d.png' % (PASS, f))
        bpy.ops.render.render(write_still=True)
else:
    scene.render.filepath = os.path.join(OUT, PASS + '_')
    bpy.ops.render.render(animation=True)
