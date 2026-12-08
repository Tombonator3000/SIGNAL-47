"""S2 GORE (Night Shift round 3, 8 Dec; Tom: "absurd amounts of blood and gore"). Blood for Caliche Night Shift, made the
Tools/fx way: Niagara's Minimal emitter, engine modules by reference, our own HLSL in SetParameters, materials from expressions.

  bash Tools/fx/import.sh import_gore.py
  S47_FX_VERIFY_ONLY=1 bash Tools/fx/import.sh import_gore.py      # read back only
  S47_GORE_MESH_CHUNKS=1 bash Tools/fx/import.sh import_gore.py    # NEVER TRIED: the pieces as sphere meshes (see below)

The C++ owner is Source/Signal47/Private/S47MidnightGore.cpp. It works without anything here (code drops and marks on
M_Web_Lit_Opaque); when these assets exist it adds the burst and the drip, and draws its marks as decals.

NS_S47_BloodBurst (local space; C++ puts the component at the wound with identity rotation, fires it once per burst):
  Spray   thin fast streaks in a cone round User.Direction, analytic fall onto the floor plane User.FloorZ, a short slide there.
  Drops   fewer, fatter, slower drops that land and spread a little.
  Mist    a dark lit puff (M_S47_FxDust) that hangs for a second.
  Chunks  pieces (level 3 only): one bounce on the floor, then they lie. Sprites by default; meshes only with S47_GORE_MESH_CHUNKS=1.
User: Count, Drops, Mist, Chunks int; Color color (rgb blood, a 1); Direction vec3 (unit, component space = world);
  FloorZ float (cm below the wound, negative); Seed float; Speed float (cm/s).

NS_S47_BloodDrip (local space; under the bleeding clerk's hand): drops falling to User.FloorZ at User.Rate per second.
User: Rate float, Color color, FloorZ float.

M_S47_FxBlood   translucent, lit (volumetric non-directional, like M_S47_FxDust), a hard round drop: blood is dark at night.
M_S47_BloodDecal deferred decal, translucent: BaseColor = Color, Opacity = Mask.A * Opacity, Roughness from Wetness (wet .08, dry .65).
  Mask is a texture parameter; C++ draws four splats into transient textures and sets one per mark.

What has worked before in this folder (README): CPU sprite emitters from Minimal, burst with once(), analytic gravity and a floor plane
in SetParameters (arc_trajectory.py, import_storm.py Embers), lit translucent sprites (M_S47_FxDust), fixed bounds, no shadows.
Never tried here, each with its fallback:
  * a material in the deferred decal domain made by script (M_S47_BloodDecal). Fallback: C++ checks the domain and otherwise lays
    flattened drops on M_Web_Lit_Opaque; the log says which ("gore marks drawn as ...").
  * a translucent lit material that is not dust (M_S47_FxBlood): only its shape and parameters differ from M_S47_FxDust.
    Fallback: delete NS_S47_BloodBurst and run with S47_GORE_DUST_ONLY=1, which draws every emitter with M_S47_FxDust.
  * the mesh renderer (S47_GORE_MESH_CHUNKS=1). Fallback is the default: Chunks as sprites.
  * Niagara's collision module, its decal renderer and events back to C++: not used at all. The floor is a plane from C++.
"""
import json
import os
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s47fx_lib as L  # noqa: E402

import unreal  # noqa: E402

L.REPORT = Path(os.environ.get('S47_FX_REPORT', '/tmp/s47-fx-gore.json'))
MESH_CHUNKS = os.environ.get('S47_GORE_MESH_CHUNKS') == '1'
DUST_ONLY = os.environ.get('S47_GORE_DUST_ONLY') == '1'
MESH = '/Script/Niagara.NiagaraMeshRendererProperties'
SPHERE = '/Engine/BasicShapes/Sphere.Sphere'
WHITE = '/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture'

# The same names, in the same order, as S47MidnightGore.cpp FireFx and Step write.
BURST_USERS = [('Count', 'int', 300), ('Drops', 'int', 120), ('Mist', 'int', 18), ('Chunks', 'int', 0),
               ('Color', 'color', (.22, .008, .006, 1.)), ('Direction', 'vec3', (1., 0., 0.)), ('FloorZ', 'float', -130.),
               ('Seed', 'float', 0.), ('Speed', 'float', 550.)]
DRIP_USERS = [('Rate', 'float', 0.), ('Color', 'color', (.22, .008, .006, 1.)), ('FloorZ', 'float', -95.)]
BURST_BOUNDS = L.box((-900., -900., -450.), (900., 900., 500.))
DRIP_BOUNDS = L.box((-60., -60., -320.), (60., 60., 40.))
G = 980.0


# ---------- materials ----------

def blood_sprite(name):
    """Lit translucent, a hard-edged round drop; base colour ParticleColor.rgb, opacity drop * ParticleColor.a."""
    mat, path = L.fresh_material(name, unreal.BlendMode.BLEND_TRANSLUCENT, unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    try:
        mat.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
    except Exception as e:
        L.step(name + ': translucency lighting mode left at default', str(e)[:200])
    shape, _ = L.radial(mat, .35)
    hard = L.expression(mat, unreal.MaterialExpressionMultiply, -560, 0, const_b=3.0)
    M = L.M
    M.connect_material_expressions(shape, '', hard, 'A')
    clip = L.expression(mat, unreal.MaterialExpressionSaturate, -440, 0)
    M.connect_material_expressions(hard, '', clip, '')
    pc = L.expression(mat, unreal.MaterialExpressionParticleColor, -500, 200)
    M.connect_material_property(pc, '', unreal.MaterialProperty.MP_BASE_COLOR)
    op = L.expression(mat, unreal.MaterialExpressionMultiply, -200, 100)
    M.connect_material_expressions(clip, '', op, 'A')
    L.check(path + ' alpha connected', M.connect_material_expressions(pc, 'A', op, 'B'))
    M.connect_material_property(op, '', unreal.MaterialProperty.MP_OPACITY)
    rough = L.expression(mat, unreal.MaterialExpressionConstant, -200, 300, r=.15)
    M.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
    usages = [unreal.MaterialUsage.MATUSAGE_NIAGARA_SPRITES]
    if MESH_CHUNKS:
        usages.append(unreal.MaterialUsage.MATUSAGE_NIAGARA_MESH_PARTICLES)
    L._done(mat, path, usages)
    return path + '.' + name


def blood_decal(name):
    """Deferred decal (never made by script here before): Color, Opacity, Wetness and the Mask texture's alpha."""
    M = L.M
    mat, path = L.fresh_material(name, unreal.BlendMode.BLEND_TRANSLUCENT, unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    mat.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL)
    tex = L.expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -900, 0, parameter_name='Mask')
    white = unreal.load_asset(WHITE)
    L.check(name + ' default mask texture loads', white is not None, WHITE)
    tex.set_editor_property('texture', white)
    color = L.expression(mat, unreal.MaterialExpressionVectorParameter, -600, -200, parameter_name='Color',
                         default_value=unreal.LinearColor(.075, .004, .003, 1.))
    opacity = L.expression(mat, unreal.MaterialExpressionScalarParameter, -900, 250, parameter_name='Opacity', default_value=.97)
    wet = L.expression(mat, unreal.MaterialExpressionScalarParameter, -600, 400, parameter_name='Wetness', default_value=1.)
    M.connect_material_property(color, '', unreal.MaterialProperty.MP_BASE_COLOR)
    op = L.expression(mat, unreal.MaterialExpressionMultiply, -400, 100)
    L.check(path + ' mask alpha connected', M.connect_material_expressions(tex, 'A', op, 'A'))
    M.connect_material_expressions(opacity, '', op, 'B')
    M.connect_material_property(op, '', unreal.MaterialProperty.MP_OPACITY)
    rough = L.expression(mat, unreal.MaterialExpressionLinearInterpolate, -300, 400, const_a=.65, const_b=.08)
    M.connect_material_expressions(wet, '', rough, 'Alpha')
    M.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
    M.recompile_material(mat)
    L.check(path + ' saved', L.E.save_loaded_asset(mat), path)
    got = mat.get_editor_property('material_domain')
    L.check(path + ' is a deferred decal', got == unreal.MaterialDomain.MD_DEFERRED_DECAL, str(got))
    L.report.setdefault('materials', []).append(path)
    return path + '.' + name


def materials():
    if L.VERIFY_ONLY:
        out = {}
        for n in ('M_S47_FxBlood', 'M_S47_BloodDecal', 'M_S47_FxDust'):
            L.check(n + ' exists', L.E.does_asset_exist(L.FOLDER + '/' + n))
            out[n] = L.FOLDER + '/%s.%s' % (n, n)
        return out
    dust = L.FOLDER + '/M_S47_FxDust.M_S47_FxDust'
    if not L.E.does_asset_exist(L.FOLDER + '/M_S47_FxDust'):
        dust = L.shared_materials()['M_S47_FxDust']
    else:
        L.step('M_S47_FxDust exists and is used as it is (not rebuilt)')
    return {'M_S47_FxBlood': blood_sprite('M_S47_FxBlood'), 'M_S47_BloodDecal': blood_decal('M_S47_BloodDecal'), 'M_S47_FxDust': dust}


# ---------- expressions ----------

def seeds(prefix, user_seed=True):
    """Three numbers in [0, 1) from the persistent id and (in the burst) User.Seed, so two bursts from one component differ.
    The drip has no User.Seed: its ids never repeat while it runs."""
    n = '(float(Particles.UniqueID) - 4096.0 * floor(float(Particles.UniqueID) / 4096.0)%s)' % (' + User.Seed * 7.31' if user_seed else '')
    L.spawn('Particles.%sSeed' % prefix, 'vec3', 'frac(sin(float3(%s * 12.9898 + 1.7, %s * 78.233 + 4.1, %s * 37.719 + 9.3)) * 43758.5453)' % (n, n, n))
    return 'Particles.%sSeed' % prefix


def cone(prefix, s, spread, speed):
    """Particles.<prefix>V: a velocity in a cone of tan(spread) round User.Direction, speed as an HLSL expression."""
    d, a, b = 'Particles.%sD' % prefix, 'Particles.%sA' % prefix, 'Particles.%sB' % prefix
    L.spawn(d, 'vec3', 'normalize(User.Direction + float3(0.0, 0.0, 0.0001))')
    L.spawn(a, 'vec3', 'normalize(cross(%s, abs(%s.z) < 0.9 ? float3(0.0, 0.0, 1.0) : float3(1.0, 0.0, 0.0)))' % (d, d))
    L.spawn(b, 'vec3', 'cross(%s, %s)' % (d, a))
    v = 'Particles.%sV' % prefix
    L.spawn(v, 'vec3', 'normalize(%s + (%s * cos(6.2832 * %s.x) + %s * sin(6.2832 * %s.x)) * %.3f * sqrt(%s.y)) * (%s)'
            % (d, a, s, b, s, spread, s, speed))
    return v


def fall(prefix, v, slide):
    """Analytic fall from Particles.<prefix>P onto the plane User.FloorZ, then a short slide (slide: share of the speed kept)."""
    p, hit = 'Particles.%sP' % prefix, 'Particles.%sHit' % prefix
    L.spawn(hit, 'float', '(sqrt(%s.z * %s.z + %.1f * max(0.0, %s.z - User.FloorZ)) + %s.z) / %.1f' % (v, v, 2 * G, p, v, G))
    age = 'Particles.Age'
    dt = '(%s - %s)' % (age, hit)
    before = '(%s + %s * %s + float3(0.0, 0.0, %.1f) * %s * %s)' % (p, v, age, -G / 2, age, age)
    after = 'float3(%s.xy + %s.xy * %s + %s.xy * %.3f * min(%s, 0.15), User.FloorZ + 0.4)' % (p, v, hit, v, slide, dt)
    L.update('Particles.Position', 'position', '%s < %s ? %s : %s' % (age, hit, before, after))
    L.update('Particles.Velocity', 'vec3', '%s < %s ? (%s + float3(0.0, 0.0, %.1f) * %s) : float3(0.0, 0.0, -0.01)' % (age, hit, v, -G, age))
    return hit


# ---------- systems ----------

def make_burst(blood, dust):
    if not L.system('NS_S47_BloodBurst', BURST_USERS):
        return
    # Spray: fast thin streaks, a slide on landing
    L.emitter('Spray', BURST_BOUNDS)
    L.once('User.Count')
    L.life(.45, .9)
    s = seeds('Spray')
    v = cone('Spray', s, .7, 'User.Speed * (0.45 + 0.9 * %s.z)' % s)
    L.spawn('Particles.SprayP', 'vec3', '(%s - 0.5) * 6.0' % s)
    hit = fall('Spray', v, .18)
    L.update('Particles.SpriteSize', 'vec2', 'Particles.Age < %s ? float2(1.3, 7.0) * (0.6 + 0.8 * %s.z) : float2(3.2, 3.2) * (0.6 + 0.8 * %s.z) * (1.0 + 2.5 * saturate((Particles.Age - %s) * 8.0))'
             % (hit, s, s, hit))
    L.update('Particles.Color', 'color', 'User.Color * float4(1.0, 1.0, 1.0, saturate((1.0 - Particles.NormalizedAge) * 4.0))')
    L.sprites(blood, alignment='VelocityAligned')
    # Drops: fat and slow, thrown a little up, spreading where they land
    L.emitter('Drops', BURST_BOUNDS)
    L.once('User.Drops')
    L.life(1.2, 1.8)
    s = seeds('Drops')
    v = cone('Drops', s, .9, 'User.Speed * 0.35 * (0.5 + 0.8 * %s.z)' % s)
    L.spawn('Particles.DropsLift', 'vec3', '%s + float3(0.0, 0.0, 60.0 + 120.0 * %s.x)' % (v, s))
    L.spawn('Particles.DropsP', 'vec3', '(%s - 0.5) * 10.0' % s)
    hit = fall('Drops', 'Particles.DropsLift', .1)
    L.update('Particles.SpriteSize', 'vec2', 'Particles.Age < %s ? float2(2.0, 2.8) * (0.7 + 0.9 * %s.y) : float2(4.0, 4.0) * (0.7 + 0.9 * %s.y) * (1.0 + 1.2 * saturate((Particles.Age - %s) * 5.0))'
             % (hit, s, s, hit))
    L.update('Particles.Color', 'color', 'User.Color * float4(1.0, 1.0, 1.0, saturate((1.0 - Particles.NormalizedAge) * 5.0))')
    L.sprites(dust if DUST_ONLY else blood, alignment='VelocityAligned')
    # Mist: a dark lit puff that hangs
    L.emitter('Mist', BURST_BOUNDS)
    L.once('User.Mist')
    L.life(.9, 1.4)
    s = seeds('Mist')
    L.update('Particles.Position', 'position',
             'normalize(User.Direction + float3(0.0, 0.0, 0.0001)) * (25.0 + 60.0 * %s.x) * sqrt(Particles.NormalizedAge) + (%s - 0.5) * 30.0 * Particles.NormalizedAge'
             % (s, s))
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * lerp(15.0, 70.0, sqrt(Particles.NormalizedAge)) * (0.8 + 0.4 * %s.z)' % s)
    L.update('Particles.SpriteRotation', 'float', '%s.y * 360.0' % s)
    L.update('Particles.Color', 'color', 'User.Color * float4(1.6, 1.6, 1.6, 0.32 * (1.0 - Particles.NormalizedAge))')
    L.sprites(dust)
    # Chunks: one bounce, then they lie on the floor plane
    L.emitter('Chunks', BURST_BOUNDS)
    L.once('User.Chunks')
    L.life(2.6, 3.2)
    s = seeds('Chunks')
    v = cone('Chunks', s, 1.0, 'User.Speed * 0.5 * (0.5 + 0.7 * %s.z)' % s)
    p, hit, reb = 'Particles.ChunksP', 'Particles.ChunksHit', 'Particles.ChunksRebound'
    L.spawn(p, 'vec3', '(%s - 0.5) * 8.0' % s)
    L.spawn(hit, 'float', '(sqrt(%s.z * %s.z + %.1f * max(0.0, %s.z - User.FloorZ)) + %s.z) / %.1f' % (v, v, 2 * G, p, v, G))
    L.spawn(reb, 'float', '(%.1f * %s - %s.z) * 0.22' % (G, hit, v))
    age = 'Particles.Age'
    dt = '(%s - %s)' % (age, hit)
    rest = 'min(%s, 2.0 * %s / %.1f)' % (dt, reb, G)
    before = '(%s + %s * %s + float3(0.0, 0.0, %.1f) * %s * %s)' % (p, v, age, -G / 2, age, age)
    after = ('float3(%s.xy + %s.xy * %s + %s.xy * 0.4 * %s, User.FloorZ + 1.0 + max(0.0, %s * %s - %.1f * %s * %s))'
             % (p, v, hit, v, rest, reb, rest, G / 2, rest, rest))
    L.update('Particles.Position', 'position', '%s < %s ? %s : %s' % (age, hit, before, after))
    L.update('Particles.Color', 'color', 'User.Color * float4(0.6, 0.6, 0.6, saturate((1.0 - Particles.NormalizedAge) * 6.0))')
    if MESH_CHUNKS:
        L.update('Particles.Scale', 'vec3', 'float3(1.0, 1.0, 0.7) * (0.03 + 0.04 * %s.x)' % s)
        mesh_renderer(blood)
    else:
        L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * (3.0 + 4.0 * %s.x)' % s)
        L.update('Particles.SpriteRotation', 'float', '%s.y * 360.0 + Particles.Age * 400.0 * (%s.z - 0.5)' % (s, s))
        L.sprites(dust if DUST_ONLY else blood)
    L.finish(BURST_BOUNDS)


def mesh_renderer(material):
    """NEVER TRIED: the mesh renderer through NiagaraToolsets. The new renderer is added first and the default sprite renderer
    removed only after it, so a failure leaves a renderer. The property names are read back and written to the report."""
    L.tool('AddRenderer', {'newRendererLocation': L.ref(L.EM), 'rendererClass': MESH})
    L.tool('RemoveRenderer', {'rendererToRemove': L.ref(L.EM, renderer=0)})
    r = L.ref(L.EM, renderer=0)
    rd = json.loads(L.tool('GetRendererData', {'rendererRef': r})['propertyValues'])
    L.step('mesh renderer properties', sorted(rd))
    keys = {k.lower(): k for k in rd}
    meshes = rd.get(keys.get('meshes', 'Meshes')) or [{}]
    meshes[0]['Mesh'] = {'refPath': SPHERE}
    rd[keys.get('meshes', 'Meshes')] = meshes[:1]
    rd[keys.get('boverridematerials', 'bOverrideMaterials')] = True
    rd[keys.get('overridematerials', 'OverrideMaterials')] = [{'ExplicitMat': {'refPath': material}}]
    rd[keys.get('bcastshadows', 'bCastShadows')] = False
    L.tool('SetRendererData', {'renderer': r, 'rendererData': {'propertyValues': json.dumps(rd)}})


def make_drip(blood):
    if not L.system('NS_S47_BloodDrip', DRIP_USERS):
        return
    L.emitter('Drip', DRIP_BOUNDS)
    L.rate('User.Rate')
    L.life(1.0)
    s = seeds('Drip', user_seed=False)
    L.spawn('Particles.DripP', 'vec3', 'float3((%s.x - 0.5) * 4.0, (%s.y - 0.5) * 4.0, 0.0)' % (s, s))
    fall_t = 'sqrt(2.0 * max(1.0, -User.FloorZ) / %.1f)' % G
    L.spawn('Particles.Lifetime', 'float', '%s + 0.5' % fall_t)
    L.update('Particles.Position', 'position', 'float3(Particles.DripP.xy, max(User.FloorZ + 0.4, -%.1f * Particles.Age * Particles.Age))' % (G / 2))
    L.update('Particles.Velocity', 'vec3', 'float3(0.0, 0.0, -%.1f * Particles.Age - 0.01)' % G)
    L.update('Particles.SpriteSize', 'vec2', 'Particles.Age < %s ? float2(0.5, 1.8) : float2(2.2, 2.2)' % fall_t)
    L.update('Particles.Color', 'color', 'User.Color * float4(1.0, 1.0, 1.0, saturate((1.0 - Particles.NormalizedAge) * 6.0))')
    L.sprites(blood, alignment='VelocityAligned')
    L.finish(DRIP_BOUNDS)


def build():
    m = materials()
    blood = m['M_S47_FxDust'] if DUST_ONLY else m['M_S47_FxBlood']
    dust = m['M_S47_FxDust']
    make_burst(blood, dust)
    make_drip(blood)
    S = L.SPRITE
    chunks = ('CPUSim', MESH, '', True, None) if MESH_CHUNKS else ('CPUSim', S, dust if DUST_ONLY else blood, True, None)
    burst = {'Spray': ('CPUSim', S, blood, True, None), 'Drops': ('CPUSim', S, dust if DUST_ONLY else blood, True, None),
             'Mist': ('CPUSim', S, dust, True, None), 'Chunks': chunks}
    drip = {'Drip': ('CPUSim', S, blood, True, 'User.Rate')}
    return [('NS_S47_BloodBurst', BURST_USERS, burst), ('NS_S47_BloodDrip', DRIP_USERS, drip)]


L.run('gore', build)
