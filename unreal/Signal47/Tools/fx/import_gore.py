"""S2 GORE (Night Shift round 3, 8 Dec; Tom: "absurd amounts of blood and gore"). Blood for Caliche Night Shift, made the
Tools/fx way: Niagara's Minimal emitter, engine modules by reference, our own HLSL in SetParameters, materials from expressions.

  bash Tools/fx/import.sh import_gore.py
  S47_FX_VERIFY_ONLY=1 bash Tools/fx/import.sh import_gore.py      # read back only
  S47_GORE_MESH_CHUNKS=1 bash Tools/fx/import.sh import_gore.py    # NEVER TRIED: the pieces as sphere meshes (see below)

The C++ owner is Source/Signal47/Private/S47MidnightGore.cpp. It works without anything here (code drops and marks on
M_Web_Lit_Opaque); when these assets exist it adds the burst and the drip, and draws its marks as decals.

NS_S47_BloodBurst (local space; C++ puts the component at the wound with identity rotation, fires it once per burst):
  Spray   streaks stretched with their speed in a wide fan (about 60 degrees) round User.Direction, one in eight a thick rope,
          sideways drag so they stop in the room, analytic fall onto the floor plane User.FloorZ, a short slide there.
  Drops   fat drops thrown up, falling and spreading where they land.
  Mist    a lit cloud (M_S47_FxDust) that swells round the wound: it shows round a body that hides the spray.
  Chunks  pieces (level 3 only): one bounce on the floor, then they lie. Sprites by default; meshes only with S47_GORE_MESH_CHUNKS=1.
  Colour  User.Color, a green-dominant (copy) colour lifted x2.5 (the copy's black-green read black on the wood wall).
User: Count, Drops, Mist, Chunks int; Color color (rgb blood, a 1); Direction vec3 (unit, component space = world);
  FloorZ float (cm below the wound, negative); Seed float; Speed float (cm/s).

NS_S47_BloodDrip (local space; under the bleeding clerk's hand): drops falling to User.FloorZ at User.Rate per second.
User: Rate float, Color color, FloorZ float.

M_S47_FxBlood   translucent, lit (volumetric non-directional, like M_S47_FxDust), a hard round drop with a small emissive
                wet glint (GLINT): blood is dark at night, the glint says wet.
M_S47_BloodDecal deferred decal, translucent: coverage = the code's Mask, or the material's own noise splat while Mask is the white
  default (the first try drew solid dark squares); Opacity = coverage * Opacity; BaseColor = Color lifted (red x2.6, green x5.2),
  darker in the middle; Roughness from Wetness (wet .06, dry .65), specular .6.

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
GLINT = 0.45  # the wet glint's emissive strength on a blood sprite
# User.Color as given, a green-dominant (copy) colour lifted x2.5: the copy's .02/.05/.015 read black on the wood wall
COL = 'float4(User.Color.rgb * lerp(1.0, 2.5, saturate((User.Color.g - User.Color.r) * 40.0)), 1.0)'


# ---------- materials ----------

def blood_sprite(name):
    """Lit translucent, a hard-edged drop; base colour ParticleColor.rgb, opacity drop * ParticleColor.a, and a small
    emissive glint up and to the left of the centre so a drop reads wet (volumetric translucency has no specular)."""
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
    # the glint: saturate(1 - 5 * |uv - (.36, .3)|)^3 * GLINT * opacity, white
    uv = L.expression(mat, unreal.MaterialExpressionTextureCoordinate, -1400, 500)
    at = L.expression(mat, unreal.MaterialExpressionConstant2Vector, -1400, 620, r=.36, g=.3)
    d = L.expression(mat, unreal.MaterialExpressionDistance, -1200, 540)
    M.connect_material_expressions(uv, '', d, 'A')
    M.connect_material_expressions(at, '', d, 'B')
    d5 = L.expression(mat, unreal.MaterialExpressionMultiply, -1050, 540, const_b=5.0)
    M.connect_material_expressions(d, '', d5, 'A')
    inv = L.expression(mat, unreal.MaterialExpressionOneMinus, -900, 540)
    M.connect_material_expressions(d5, '', inv, '')
    sat = L.expression(mat, unreal.MaterialExpressionSaturate, -780, 540)
    M.connect_material_expressions(inv, '', sat, '')
    pw = L.expression(mat, unreal.MaterialExpressionPower, -660, 540, const_exponent=3.0)
    M.connect_material_expressions(sat, '', pw, 'Base')
    k = L.expression(mat, unreal.MaterialExpressionMultiply, -520, 540, const_b=GLINT)
    M.connect_material_expressions(pw, '', k, 'A')
    g = L.expression(mat, unreal.MaterialExpressionMultiply, -380, 540)
    M.connect_material_expressions(k, '', g, 'A')
    M.connect_material_expressions(op, '', g, 'B')
    M.connect_material_property(g, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    rough = L.expression(mat, unreal.MaterialExpressionConstant, -200, 300, r=.15)
    M.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
    usages = [unreal.MaterialUsage.MATUSAGE_NIAGARA_SPRITES]
    if MESH_CHUNKS:
        usages.append(unreal.MaterialUsage.MATUSAGE_NIAGARA_MESH_PARTICLES)
    L._done(mat, path, usages)
    return path + '.' + name


def noise(mat, x, y, scale):
    """Engine Noise at the pixel's world position (a decal reconstructs it from depth), 0..1, no turbulence."""
    n = L.expression(mat, unreal.MaterialExpressionNoise, x, y, scale=float(scale), output_min=0.0, output_max=1.0, levels=4)
    try:
        n.set_editor_property('turbulence', False)
    except Exception as e:
        L.step('noise turbulence left at default', str(e)[:200])
    return n


def blood_decal(name):
    """Deferred decal, translucent (8 Dec: the first try drew every mark as a solid dark square: the whole box at full opacity,
    which is what the default white Mask gives when the code's transient mask never arrives).

    The splat's coverage no longer depends on the code's texture alone: the material draws its own ragged pool with satellite
    drops from world-space noise (so every mark differs) and uses it whenever the Mask parameter is still the white default
    (the default is white in its corner; the code's splats are always empty there); a real mask from the code is used as it is.
    Opacity = coverage * Opacity. BaseColor = Color lifted to read wet in a dim shop (the code's fresh red .075 reads black,
    the copy's .008/.022/.006 is black): red x2.6, a green-dominant colour x5.2, thicker (darker) toward the middle.
    Roughness from Wetness (wet .06, dry .65), specular .6 so the shop's tubes catch it."""
    M = L.M
    mat, path = L.fresh_material(name, unreal.BlendMode.BLEND_TRANSLUCENT, unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    mat.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL)
    white = unreal.load_asset(WHITE)
    L.check(name + ' default mask texture loads', white is not None, WHITE)
    tex = L.expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -900, 0, parameter_name='Mask')
    tex.set_editor_property('texture', white)
    corner_uv = L.expression(mat, unreal.MaterialExpressionConstant2Vector, -1100, -150, r=.03, g=.03)
    corner = L.expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -900, -150, parameter_name='Mask')
    corner.set_editor_property('texture', white)
    M.connect_material_expressions(corner_uv, '', corner, 'UVs')
    # r: 0 at the decal's centre, 1 at the middle of its edges
    uv = L.expression(mat, unreal.MaterialExpressionTextureCoordinate, -1700, 300)
    mid = L.expression(mat, unreal.MaterialExpressionConstant2Vector, -1700, 420, r=.5, g=.5)
    dist = L.expression(mat, unreal.MaterialExpressionDistance, -1550, 340)
    M.connect_material_expressions(uv, '', dist, 'A')
    M.connect_material_expressions(mid, '', dist, 'B')
    r = L.expression(mat, unreal.MaterialExpressionMultiply, -1420, 340, const_b=2.0)
    M.connect_material_expressions(dist, '', r, 'A')
    # the pool: edge = .42 + .3 * coarse noise + .12 * fine noise; coverage saturate((edge - r) * 14)
    n1 = noise(mat, -1700, 600, .07)
    n2 = noise(mat, -1700, 760, .32)
    e1 = L.expression(mat, unreal.MaterialExpressionMultiply, -1500, 600, const_b=.3)
    M.connect_material_expressions(n1, '', e1, 'A')
    e2 = L.expression(mat, unreal.MaterialExpressionMultiply, -1500, 760, const_b=.12)
    M.connect_material_expressions(n2, '', e2, 'A')
    e12 = L.expression(mat, unreal.MaterialExpressionAdd, -1380, 680)
    M.connect_material_expressions(e1, '', e12, 'A')
    M.connect_material_expressions(e2, '', e12, 'B')
    edge = L.expression(mat, unreal.MaterialExpressionAdd, -1260, 680, const_b=.42)
    M.connect_material_expressions(e12, '', edge, 'A')
    gap = L.expression(mat, unreal.MaterialExpressionSubtract, -1140, 560)
    M.connect_material_expressions(edge, '', gap, 'A')
    M.connect_material_expressions(r, '', gap, 'B')
    gap14 = L.expression(mat, unreal.MaterialExpressionMultiply, -1020, 560, const_b=14.0)
    M.connect_material_expressions(gap, '', gap14, 'A')
    pool = L.expression(mat, unreal.MaterialExpressionSaturate, -900, 560)
    M.connect_material_expressions(gap14, '', pool, '')
    # satellites: fine noise above .64 inside the circle
    n3 = noise(mat, -1700, 920, .55)
    s1 = L.expression(mat, unreal.MaterialExpressionSubtract, -1500, 920, const_b=.64)
    M.connect_material_expressions(n3, '', s1, 'A')
    s2 = L.expression(mat, unreal.MaterialExpressionMultiply, -1380, 920, const_b=12.0)
    M.connect_material_expressions(s1, '', s2, 'A')
    s3 = L.expression(mat, unreal.MaterialExpressionSaturate, -1260, 920)
    M.connect_material_expressions(s2, '', s3, '')
    inside = L.expression(mat, unreal.MaterialExpressionOneMinus, -1260, 1040)
    M.connect_material_expressions(r, '', inside, '')
    inside4 = L.expression(mat, unreal.MaterialExpressionMultiply, -1140, 1040, const_b=4.0)
    M.connect_material_expressions(inside, '', inside4, 'A')
    insideS = L.expression(mat, unreal.MaterialExpressionSaturate, -1020, 1040)
    M.connect_material_expressions(inside4, '', insideS, '')
    sats = L.expression(mat, unreal.MaterialExpressionMultiply, -1020, 920)
    M.connect_material_expressions(s3, '', sats, 'A')
    M.connect_material_expressions(insideS, '', sats, 'B')
    own = L.expression(mat, unreal.MaterialExpressionMax, -780, 700)
    M.connect_material_expressions(pool, '', own, 'A')
    M.connect_material_expressions(sats, '', own, 'B')
    # coverage: the code's mask, or our own while the mask is the white default
    cover = L.expression(mat, unreal.MaterialExpressionLinearInterpolate, -600, 300)
    L.check(path + ' mask alpha connected', M.connect_material_expressions(tex, 'A', cover, 'A'))
    M.connect_material_expressions(own, '', cover, 'B')
    L.check(path + ' default-mask switch connected', M.connect_material_expressions(corner, 'A', cover, 'Alpha'))
    opacity = L.expression(mat, unreal.MaterialExpressionScalarParameter, -600, 450, parameter_name='Opacity', default_value=.97)
    op = L.expression(mat, unreal.MaterialExpressionMultiply, -400, 300)
    M.connect_material_expressions(cover, '', op, 'A')
    M.connect_material_expressions(opacity, '', op, 'B')
    M.connect_material_property(op, '', unreal.MaterialProperty.MP_OPACITY)
    # colour: lifted, green-dominant lifted more, darker where it is thick (the middle)
    color = L.expression(mat, unreal.MaterialExpressionVectorParameter, -900, -400, parameter_name='Color',
                         default_value=unreal.LinearColor(.075, .004, .003, 1.))
    gr = L.expression(mat, unreal.MaterialExpressionSubtract, -700, -500)
    M.connect_material_expressions(color, 'G', gr, 'A')
    M.connect_material_expressions(color, 'R', gr, 'B')
    gr60 = L.expression(mat, unreal.MaterialExpressionMultiply, -580, -500, const_b=60.0)
    M.connect_material_expressions(gr, '', gr60, 'A')
    grs = L.expression(mat, unreal.MaterialExpressionSaturate, -460, -500)
    M.connect_material_expressions(gr60, '', grs, '')
    gain = L.expression(mat, unreal.MaterialExpressionLinearInterpolate, -340, -500, const_a=2.6, const_b=2.3)
    M.connect_material_expressions(grs, '', gain, 'Alpha')
    lifted = L.expression(mat, unreal.MaterialExpressionMultiply, -220, -420)
    M.connect_material_expressions(color, '', lifted, 'A')
    M.connect_material_expressions(gain, '', lifted, 'B')
    thick = L.expression(mat, unreal.MaterialExpressionLinearInterpolate, -340, -300, const_a=.6, const_b=1.0)
    rs = L.expression(mat, unreal.MaterialExpressionSaturate, -460, -300)
    M.connect_material_expressions(r, '', rs, '')
    M.connect_material_expressions(rs, '', thick, 'Alpha')
    base = L.expression(mat, unreal.MaterialExpressionMultiply, -120, -360)
    M.connect_material_expressions(lifted, '', base, 'A')
    M.connect_material_expressions(thick, '', base, 'B')
    M.connect_material_property(base, '', unreal.MaterialProperty.MP_BASE_COLOR)
    wet = L.expression(mat, unreal.MaterialExpressionScalarParameter, -600, 800, parameter_name='Wetness', default_value=1.)
    rough = L.expression(mat, unreal.MaterialExpressionLinearInterpolate, -300, 800, const_a=.65, const_b=.04)
    M.connect_material_expressions(wet, '', rough, 'Alpha')
    M.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
    spec = L.expression(mat, unreal.MaterialExpressionConstant, -300, 950, r=.90)
    M.connect_material_property(spec, '', unreal.MaterialProperty.MP_SPECULAR)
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


def fall(prefix, v, slide, drag=0.0):
    """Analytic fall from Particles.<prefix>P onto the plane User.FloorZ, then a short slide (slide: share of the speed kept).
    drag > 0 slows the sideways motion (x and y) as exp(-drag * t): a drop thrown at 7 m/s goes 7/drag metres at most, so the
    spray stops in the room instead of flying through the wall behind the body (8 Dec: the first spray was not on the picture).
    The fall itself (z) has no drag, so the landing time stays exact."""
    p, hit = 'Particles.%sP' % prefix, 'Particles.%sHit' % prefix
    L.spawn(hit, 'float', '(sqrt(%s.z * %s.z + %.1f * max(0.0, %s.z - User.FloorZ)) + %s.z) / %.1f' % (v, v, 2 * G, p, v, G))
    age = 'Particles.Age'
    dt = '(%s - %s)' % (age, hit)
    if drag > 0:
        reach = lambda t: '((1.0 - exp(-%.2f * %s)) / %.2f)' % (drag, t, drag)
        keep = lambda t: 'exp(-%.2f * %s)' % (drag, t)
    else:
        reach = lambda t: t
        keep = lambda t: '1.0'
    before = 'float3(%s.xy + %s.xy * %s, %s.z + %s.z * %s - %.1f * %s * %s)' % (p, v, reach(age), p, v, age, G / 2, age, age)
    after = 'float3(%s.xy + %s.xy * %s + %s.xy * %s * %.3f * min(%s, 0.15), User.FloorZ + 0.4)' % (p, v, reach(hit), v, keep(hit), slide, dt)
    L.update('Particles.Position', 'position', '%s < %s ? %s : %s' % (age, hit, before, after))
    L.update('Particles.Velocity', 'vec3', '%s < %s ? float3(%s.xy * %s, %s.z - %.1f * %s) : float3(%s.xy * %s * 0.05, -0.01)'
             % (age, hit, v, keep(age), v, G, age, v, keep(hit)))
    return hit


# ---------- systems ----------

def make_burst(blood, dust):
    """8 Dec, second look: big and unmistakable from the clerk's eye even when the throw points away from the camera
    (the change at the counter throws back toward the wall): a wide fan (about 60 degrees off the throw), sideways drag so
    it stays in the room, streaks stretched with their speed, one in eight a thick rope, fat drops thrown up, a mist that
    swells round the wound, and everything sized to read at three metres. Counts are the code's (User.Count etc.)."""
    if not L.system('NS_S47_BloodBurst', BURST_USERS):
        return
    # Spray: streaks along their motion, length from speed; one in eight a thick rope; they land and slide
    L.emitter('Spray', BURST_BOUNDS)
    L.once('User.Count')
    L.life(1.0, 1.7)
    s = seeds('Spray')
    v = cone('Spray', s, 1.7, 'User.Speed * (0.3 + 1.0 * %s.z)' % s)
    L.spawn('Particles.SprayLift', 'vec3', '%s + float3(0.0, 0.0, 40.0 + 160.0 * %s.x)' % (v, s))
    L.spawn('Particles.SprayP', 'vec3', '(%s - 0.5) * 12.0' % s)
    L.spawn('Particles.SprayW', 'float', '(1.4 + 2.2 * %s.y) * (%s.x < 0.12 ? 2.4 : 1.0)' % (s, s))
    hit = fall('Spray', 'Particles.SprayLift', .25, drag=3.2)
    L.update('Particles.SpriteSize', 'vec2',
             'Particles.Age < %s ? float2(Particles.SprayW, clamp(length(Particles.Velocity) * 0.04, Particles.SprayW * 1.6, 34.0))'
             ' : float2(1.0, 1.0) * Particles.SprayW * 2.2 * (1.0 + 1.6 * saturate((Particles.Age - %s) * 8.0))' % (hit, hit))
    L.update('Particles.Color', 'color', '%s * float4(1.0, 1.0, 1.0, saturate((1.0 - Particles.NormalizedAge) * 3.0))' % COL)
    L.sprites(blood, alignment='VelocityAligned')
    # Drops: fat, thrown up, falling, spreading where they land
    L.emitter('Drops', BURST_BOUNDS)
    L.once('User.Drops')
    L.life(1.5, 2.3)
    s = seeds('Drops')
    v = cone('Drops', s, 1.5, 'User.Speed * 0.45 * (0.4 + 0.9 * %s.z)' % s)
    L.spawn('Particles.DropsLift', 'vec3', '%s + float3(0.0, 0.0, 120.0 + 260.0 * %s.x)' % (v, s))
    L.spawn('Particles.DropsP', 'vec3', '(%s - 0.5) * 16.0' % s)
    hit = fall('Drops', 'Particles.DropsLift', .12, drag=2.2)
    L.update('Particles.SpriteSize', 'vec2', 'Particles.Age < %s ? float2(3.4, 5.2) * (0.7 + 0.9 * %s.y) : float2(6.0, 6.0) * (0.7 + 0.9 * %s.y) * (1.0 + 1.0 * saturate((Particles.Age - %s) * 5.0))'
             % (hit, s, s, hit))
    L.update('Particles.Color', 'color', '%s * float4(1.0, 1.0, 1.0, saturate((1.0 - Particles.NormalizedAge) * 4.0))' % COL)
    L.sprites(dust if DUST_ONLY else blood, alignment='VelocityAligned')
    # Mist: a lit cloud that swells round the wound and drifts with the throw (visible round a body in the way)
    L.emitter('Mist', BURST_BOUNDS)
    L.once('User.Mist')
    L.life(1.1, 1.9)
    s = seeds('Mist')
    L.update('Particles.Position', 'position',
             'normalize(User.Direction + float3(0.0, 0.0, 0.0001)) * (15.0 + 75.0 * %s.x) * sqrt(Particles.NormalizedAge)'
             ' + (%s - 0.5) * 110.0 * sqrt(Particles.NormalizedAge) - float3(0.0, 0.0, 25.0) * Particles.NormalizedAge' % (s, s))
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * lerp(22.0, 115.0, sqrt(Particles.NormalizedAge)) * (0.7 + 0.6 * %s.z)' % s)
    L.update('Particles.SpriteRotation', 'float', '%s.y * 360.0' % s)
    L.update('Particles.Color', 'color', '%s * float4(1.5, 1.5, 1.5, 0.5 * (1.0 - Particles.NormalizedAge) * saturate(Particles.NormalizedAge * 12.0))' % COL)
    L.sprites(dust)
    # Chunks: one bounce, then they lie on the floor plane
    L.emitter('Chunks', BURST_BOUNDS)
    L.once('User.Chunks')
    L.life(2.6, 3.2)
    s = seeds('Chunks')
    v = cone('Chunks', s, 1.2, 'User.Speed * 0.5 * (0.5 + 0.7 * %s.z)' % s)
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
    L.update('Particles.Color', 'color', '%s * float4(0.6, 0.6, 0.6, saturate((1.0 - Particles.NormalizedAge) * 6.0))' % COL)
    if MESH_CHUNKS:
        L.update('Particles.Scale', 'vec3', 'float3(1.0, 1.0, 0.7) * (0.03 + 0.04 * %s.x)' % s)
        mesh_renderer(blood)
    else:
        L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * (5.0 + 6.0 * %s.x)' % s)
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
    L.update('Particles.SpriteSize', 'vec2', 'Particles.Age < %s ? float2(1.1, 3.6) : float2(4.0, 4.0)' % fall_t)
    L.update('Particles.Color', 'color', '%s * float4(1.0, 1.0, 1.0, saturate((1.0 - Particles.NormalizedAge) * 6.0))' % COL)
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
