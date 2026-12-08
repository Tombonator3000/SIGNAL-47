"""Forhåndsvisninger av gondolene (Cycles på CPU, 960x540, tidsgrense per bilde).

  q.py blender -b --factory-startup UTMAPPE/gondola.blend -P preview_gondola.py -- BILDEMAPPE [kamera ...] [--varer]
Baksider vises i magenta, slik at en snudd flate ikke slipper gjennom. --varer setter grå prøveklosser
i facing-rutenettet på ett dekk, for å se hylla både tom og full (klossene eksporteres aldri).
"""
import bpy, math, os, sys
from mathutils import Vector
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gondola_spec as G

args = sys.argv[sys.argv.index('--') + 1:]
OUT = args[0]
want = [a for a in args[1:] if not a.startswith('--')]
os.makedirs(OUT, exist_ok=True)
sc = bpy.context.scene
sc.render.engine = 'CYCLES'
sc.cycles.device = 'CPU'
sc.cycles.samples = 48
sc.cycles.time_limit = 34
sc.cycles.use_denoising = True
sc.render.resolution_x, sc.render.resolution_y = 960, 540
sc.render.resolution_percentage = 100
sc.view_settings.view_transform = 'AgX'
sc.render.threads_mode = 'FIXED'
sc.render.threads = 8

# baksider i magenta
mat = bpy.data.materials['M_CalicheLift_Gondola']
nt = mat.node_tree
outn = next(n for n in nt.nodes if n.type == 'OUTPUT_MATERIAL')
bsdf = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')
geo = nt.nodes.new('ShaderNodeNewGeometry')
em = nt.nodes.new('ShaderNodeBsdfDiffuse'); em.inputs['Color'].default_value = (1, 0, 1, 1)   # diffus: lekker ikke lys gjennom sprekker
mx = nt.nodes.new('ShaderNodeMixShader')
nt.links.new(geo.outputs['Backfacing'], mx.inputs['Fac'])
nt.links.new(bsdf.outputs['BSDF'], mx.inputs[1]); nt.links.new(em.outputs['BSDF'], mx.inputs[2])
nt.links.new(mx.outputs['Shader'], outn.inputs['Surface'])

col = bpy.data.collections['Forhandsvisning']
def flat(name, rgb, rough=0.5):
    m = bpy.data.materials.new(name); m.use_nodes = True
    b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    b.inputs['Base Color'].default_value = (*rgb, 1); b.inputs['Roughness'].default_value = rough
    return m
# gulv med butikkens sjakkruter (30 cm), bare som målestokk
fm = bpy.data.materials.new('Vis_Gulv'); fm.use_nodes = True
fb = next(n for n in fm.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
ch = fm.node_tree.nodes.new('ShaderNodeTexChecker'); ch.inputs['Scale'].default_value = 1 / 0.6
ch.inputs['Color1'].default_value = (0.62, 0.56, 0.42, 1); ch.inputs['Color2'].default_value = (0.42, 0.17, 0.08, 1)
tc = fm.node_tree.nodes.new('ShaderNodeTexCoord')
fm.node_tree.links.new(tc.outputs['Object'], ch.inputs['Vector']); fm.node_tree.links.new(ch.outputs['Color'], fb.inputs['Base Color'])
fb.inputs['Roughness'].default_value = 0.35
bpy.ops.mesh.primitive_plane_add(size=14, location=(0, 0, 0)); bpy.context.object.data.materials.append(fm)
wm = flat('Vis_Vegg', (0.16, 0.08, 0.04), 0.6)
for (loc, rot) in (((0, 4.3, 1.5), (math.pi / 2, 0, 0)), ((0, -5.5, 1.5), (math.pi / 2, 0, 0)), ((-3.5, 0, 1.5), (math.pi / 2, 0, math.pi / 2)), ((4.5, 0, 1.5), (math.pi / 2, 0, math.pi / 2))):
    bpy.ops.mesh.primitive_plane_add(size=14, location=loc, rotation=rot); bpy.context.object.data.materials.append(wm)
cm = flat('Vis_Tak', (0.6, 0.55, 0.42), 0.8)
bpy.ops.mesh.primitive_plane_add(size=14, location=(0, 0, 3.1)); bpy.context.object.data.materials.append(cm)
for (x, y) in ((-0.6, 1.05), (0.9, 1.05), (-0.6, -1.05), (0.9, -1.05), (-0.6, 3.0), (0.9, -3.1), (2.6, 0.0), (2.6, -2.1)):
    L = bpy.data.lights.new('LGT_Key_Lysror', 'AREA'); L.shape = 'RECTANGLE'; L.size, L.size_y = 1.2, 0.14
    L.energy = 55; L.use_temperature = True; L.temperature = 4100
    o = bpy.data.objects.new(L.name, L); o.location = (x, y, 3.0); sc.collection.objects.link(o)
w = bpy.data.worlds.new('W'); sc.world = w; w.use_nodes = True
w.node_tree.nodes['Background'].inputs['Color'].default_value = (0.05, 0.04, 0.03, 1)

if '--varer' in args:
    gm = flat('Vis_Vare', (0.35, 0.37, 0.4), 0.6)
    ox, _, oz = G.run_origin('B')
    for d in G.decks('B') + G.decks('C'):
        if not (d['id'].startswith('B-N1') or d['id'].startswith('C-E')):
            continue
        p0, al, ou = d['first_facing_front_left_town'], d['along'], d['out']
        for k in range(d['facings']):
            wdt, dep, hgt = 0.09, min(0.2, d['facing_depth']), 0.16
            c = [p0[i] + al[i] * (k + 0.5) * d['facing_width'] - ou[i] * dep / 2 for i in range(3)]
            bpy.ops.mesh.primitive_cube_add(size=1, location=(c[0] - ox, -(c[2] - oz), c[1] - G.FLO + hgt / 2))
            b = bpy.context.object; b.scale = (wdt if abs(al[0]) > 0.5 else dep, dep if abs(al[0]) > 0.5 else wdt, hgt); b.data.materials.append(gm)

CAMS = {
    'front':    ((0.15, -1.62, 1.55), (0.1, -0.3, 0.80), 18),
    'trekvart': ((3.3, -3.9, 1.62), (0.35, -0.9, 0.62), 22),
    'naer':     ((0.42, -0.92, 1.12), (0.02, -0.47, 0.98), 35),
    'gavl':     ((2.75, -2.1, 1.5), (1.2, -2.1, 0.62), 24),
    'tom':      ((-0.75, 1.5, 1.45), (-0.3, 0.45, 0.72), 22),
    'under':    ((0.5, -1.15, 0.5), (0.1, -0.42, 0.95), 28),
    'topp':     ((2.3, -3.3, 2.0), (1.05, -2.1, 1.2), 30),
    'sokkel':   ((1.9, -3.0, 0.55), (1.15, -2.3, 0.12), 35),
}
for name in (want or ['front', 'trekvart', 'naer']):
    pos, tgt, lens = CAMS[name]
    cd = bpy.data.cameras.new(name); cd.lens = lens; cd.sensor_width = 36; cd.clip_start = 0.02
    cam = bpy.data.objects.new('Kam_' + name, cd); sc.collection.objects.link(cam)
    cam.location = pos
    cam.rotation_euler = (Vector(tgt) - Vector(pos)).to_track_quat('-Z', 'Y').to_euler()
    sc.camera = cam
    sc.render.filepath = os.path.join(OUT, name + '.png')
    bpy.ops.render.render(write_still=True)
    print('@@BILDE@@', sc.render.filepath)
