"""STRIKE-FIELD Niagara pass: the lightning strike and the rain over Tafoya Flat (S47StrikeField.cpp).

  bash Tools/fx/import.sh import_storm.py           build what is missing, then verify both
  S47_FX_VERIFY_ONLY=1 bash Tools/fx/import.sh import_storm.py

NS_S47_Strike (local space; C++ seats the component at the strike's foot, rotation identity, and re-activates it per strike):
  Channel    one jagged ribbon from User.Top down to the foot (local 0), 40 links, seeded by User.Seed: same shape every
             return stroke, as a real channel is. Width and light come from C++ every frame.
  Branch0..2 three thinner ribbons off the upper two thirds of the channel, out and down; Branch k shows while k < User.Branches.
  Glow       one wide soft sprite just over the foot: the air lit at the ground.
  Embers     User.Embers hot specks thrown from the foot, ballistic, landing and cooling (analytic, no collision).
  Steam      User.Smoke slow lit puffs rising off the scorch after the flash.
User parameters: Top vec3 (cm, local), Seed float, Lit float (0..1, the return-stroke flicker C++ already computes),
  Width float (cm, C++ keeps it a pixel or two wide at any distance), Branches float (0..3), Color color (HDR, under 10),
  Embers int, Smoke int.

NS_S47_Rain (local space; C++ keeps the component at the player's feet while it rains in the field):
  StreaksCPU / StreaksGPU  the same velocity-aligned streak, one CPU and one GPU emitter: C++ feeds User.Rate or User.RateGPU
                           by quality (Low/Medium CPU, High GPU), the other stays at 0.
  Splash                   small short-lived splashes on the ground plane (CPU), User.Splash per second.
User parameters: Rate, RateGPU, Splash float (per second); Extent vec3 (half box, cm); Fall float (cm/s); Wind vec3 (local cm/s);
  GroundZ float (local cm); Tint color (rgb what the rain catches, a its strength).
"""
import os
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s47fx_lib as L  # noqa: E402

L.REPORT = Path(os.environ.get('S47_FX_REPORT', '/tmp/s47-fx-storm.json'))

LINKS = 40
BRANCH_LINKS = 12
STRIKE_USERS = [('Top', 'vec3', (0., 0., 130000.)), ('Seed', 'float', 1.), ('Lit', 'float', 0.), ('Width', 'float', 60.),
                ('Branches', 'float', 3.), ('Color', 'color', (2.6, 2.5, 3.4, 1.)), ('Embers', 'int', 60), ('Smoke', 'int', 6)]
RAIN_USERS = [('Rate', 'float', 0.), ('RateGPU', 'float', 0.), ('Splash', 'float', 0.), ('Extent', 'vec3', (2200., 2200., 1400.)),
              ('Fall', 'float', 900.), ('Wind', 'vec3', (0., 0., 0.)), ('GroundZ', 'float', 0.), ('Tint', 'color', (.55, .6, .7, .35))]
STRIKE_BOUNDS = L.box((-40000., -40000., -500.), (40000., 40000., 140000.))
RAIN_BOUNDS = L.box((-6000., -6000., -1000.), (6000., 6000., 3000.))


def h(a, b, salt):
    """A seeded hash in [-0.5, 0.5) of two numbers and the strike's seed."""
    return '(frac(sin(%s * 12.9898 + %s * 78.233 + User.Seed * %.3f) * 43758.5453) - 0.5)' % (a, b, salt)


def frame():
    """Two unit vectors across the channel."""
    L.update('Particles.StrikeA', 'vec3', 'normalize(cross(normalize(-User.Top), float3(0.37, 0.59, 0.71)))')
    L.update('Particles.StrikeB', 'vec3', 'cross(normalize(-User.Top), Particles.StrikeA)')


def channel(u):
    """Channel position at link parameter u (0 at the cloud, 1 at the foot): pinned at both ends, the middle wanders most,
    a slow bend plus a hard per-link jag. Jitter scales with the channel's length."""
    jit = '(length(User.Top) * 0.045)'
    env = 'pow(sin(%s * 3.14159265), 0.6)' % u
    w1 = 'sin(%s * 7.1 + User.Seed * 1.3)' % u
    w2 = 'sin(%s * 17.0 + User.Seed * 2.1)' % u
    k = 'floor(%s * %.1f + 0.5)' % (u, LINKS - 1)
    return ('(User.Top * (1.0 - %s) + (Particles.StrikeA * (%s * 0.7 + %s * 0.25 + %s * 0.55) + Particles.StrikeB * (%s * 0.35 + %s * 0.55)) * %s * %s)'
            % (u, w1, w2, h(k, '1.0', 37.7), w2, h(k, '2.0', 11.1), jit, env))


def ribbon_ids(links):
    u = '((float(Particles.UniqueID) - %.1f * floor(float(Particles.UniqueID) / %.1f)) / %.1f)' % (links, links, links - 1)
    L.spawn('Particles.StrikeU', 'float', u)
    L.spawn('Particles.RibbonLinkOrder', 'float', 'Particles.StrikeU')


def make_strike(bolt_mat, glow_mat, spark_mat, dust_mat):
    if not L.system('NS_S47_Strike', STRIKE_USERS):
        return
    L.emitter('Channel', STRIKE_BOUNDS)
    L.once(LINKS)
    L.life(100000.)
    ribbon_ids(LINKS)
    frame()
    L.update('Particles.Position', 'position', channel('Particles.StrikeU'))
    L.update('Particles.RibbonWidth', 'float', 'User.Width * (0.75 + 0.25 * Particles.StrikeU)')
    L.update('Particles.Color', 'color', 'User.Color * float4(User.Lit, User.Lit, User.Lit, 1.0)')
    L.renderer({'material': {'refPath': bolt_mat}, 'TessellationMode': 'Disabled'}, L.RIBBON)
    for k in range(3):
        L.emitter('Branch%d' % k, STRIKE_BOUNDS)
        L.once(BRANCH_LINKS)
        L.life(100000.)
        ribbon_ids(BRANCH_LINKS)
        frame()
        # the root sits on a link of the channel (so it meets it exactly), in its upper two thirds
        root = '(floor(lerp(4.0, %.1f, %s + 0.5)) / %.1f)' % ((LINKS - 1) * .66, h('%d.0' % (k + 3), '5.0', 3.3), LINKS - 1)
        L.update('Particles.BranchRoot', 'vec3', channel(root))
        th = '(6.2832 * (%s + 0.5) + %d.0 * 2.1)' % (h('%d.0' % (k + 3), '6.0', 7.9), k)
        L.update('Particles.BranchDir', 'vec3',
                 'normalize((Particles.StrikeA * cos(%s) + Particles.StrikeB * sin(%s)) * 0.85 + normalize(-User.Top) * 0.65)' % (th, th))
        ln = '(length(User.Top) * (0.10 + 0.12 * (%s + 0.5)))' % h('%d.0' % (k + 3), '7.0', 5.5)
        v = 'Particles.StrikeU'
        kk = 'floor(%s * %.1f + 0.5)' % (v, BRANCH_LINKS - 1)
        L.update('Particles.Position', 'position',
                 'Particles.BranchRoot + Particles.BranchDir * %s * %s + (Particles.StrikeA * %s + Particles.StrikeB * %s) * %s * 0.35 * pow(%s, 0.7)'
                 % (ln, v, h(kk, '%d.5' % k, 21.3), h(kk, '%d.7' % k, 9.7), ln, v))
        L.update('Particles.RibbonWidth', 'float', 'User.Width * 0.45 * (1.0 - 0.8 * %s) * step(%d.5, User.Branches)' % (v, k))
        L.update('Particles.Color', 'color', 'User.Color * float4(User.Lit * 0.7, User.Lit * 0.7, User.Lit * 0.7, 1.0)')
        L.renderer({'material': {'refPath': bolt_mat}, 'TessellationMode': 'Disabled'}, L.RIBBON)
    L.emitter('Glow', STRIKE_BOUNDS)
    L.once(1)
    L.life(100000.)
    L.update('Particles.Position', 'position', 'float3(0.0, 0.0, 180.0)')
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * (1400.0 + 900.0 * User.Lit)')
    L.update('Particles.Color', 'color', 'User.Color * float4(0.55 * User.Lit, 0.55 * User.Lit, 0.6 * User.Lit, 1.0)')
    L.sprites(glow_mat)
    L.emitter('Embers', STRIKE_BOUNDS)
    L.once('User.Embers')
    L.life(.8, 2.2)
    s = L.seeds('Ember')
    L.spawn('Particles.EmberV', 'vec3',
            'float3(cos(%s.x * 6.2832) * (150.0 + 500.0 * %s.y), sin(%s.x * 6.2832) * (150.0 + 500.0 * %s.y), 300.0 + 700.0 * %s.z)' % (s, s, s, s, s))
    L.spawn('Particles.Position', 'position', 'float3(0.0, 0.0, 20.0)')
    a = 'Particles.Age'
    L.update('Particles.Position', 'position',
             'float3(Particles.EmberV.x * {a}, Particles.EmberV.y * {a}, max(2.0, 20.0 + Particles.EmberV.z * {a} - 490.0 * {a} * {a}))'.format(a=a))
    L.update('Particles.Velocity', 'vec3', 'float3(Particles.EmberV.x, Particles.EmberV.y, Particles.EmberV.z - 980.0 * Particles.Age)')
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 3.0) * (1.6 + 2.4 * %s.z) * (1.0 - 0.5 * Particles.NormalizedAge)' % s)
    # white-orange at the flash, cooling to a dull red where it lands
    L.update('Particles.Color', 'color',
             'lerp(float4(6.0, 3.3, 1.2, 1.0), float4(1.2, 0.22, 0.05, 1.0), saturate(Particles.NormalizedAge * 1.6)) * float4(1.0, 1.0, 1.0, %s)' % L.FADE)
    L.sprites(spark_mat, alignment='VelocityAligned')
    L.emitter('Steam', STRIKE_BOUNDS)
    L.once('User.Smoke')
    L.life(3.5, 6.0)
    s = L.seeds('Steam')
    L.spawn('Particles.Position', 'position', 'float3((%s.x - 0.5) * 220.0, (%s.y - 0.5) * 220.0, 30.0)' % (s, s))
    L.update('Particles.Position', 'position',
             'Particles.Position + float3(sin(Particles.Age * 0.7 + %s.x * 6.28) * 14.0, cos(Particles.Age * 0.6 + %s.y * 6.28) * 14.0, 55.0 + 40.0 * %s.z) * Engine.DeltaTime' % (s, s, s))
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * lerp(120.0, 520.0, sqrt(Particles.NormalizedAge)) * (0.8 + 0.4 * %s.z)' % s)
    L.update('Particles.SpriteRotation', 'float', '%s.x * 360.0 + Particles.Age * 12.0 * (%s.y - 0.5)' % (s, s))
    L.update('Particles.Color', 'color', 'float4(0.42, 0.40, 0.38, 0.22 * %s)' % L.FADE)
    L.sprites(dust_mat)
    L.finish(STRIKE_BOUNDS)


def streaks(name, sim, user, mat):
    L.emitter(name, RAIN_BOUNDS, sim=sim, persistent=False)
    L.rate(user)
    L.life(1.0)
    L.sphere(1.0)
    # the unit-sphere point (random, CPU or GPU) is the seed and, stretched, the place in the box over the ground
    L.spawn('Particles.RainSeed', 'vec3', 'Particles.Position * 0.5 + 0.5')
    s = 'Particles.RainSeed'
    L.spawn('Particles.Position', 'position',
            'float3((%s.x * 2.0 - 1.0) * User.Extent.x, (%s.y * 2.0 - 1.0) * User.Extent.y, User.GroundZ + (0.15 + 0.85 * %s.z) * User.Extent.z)' % (s, s, s))
    L.spawn('Particles.Velocity', 'vec3', 'User.Wind + float3(0.0, 0.0, -User.Fall * (0.85 + 0.3 * frac(%s.x * 91.7)))' % s)
    # it lives until it reaches the ground
    L.spawn('Particles.Lifetime', 'float', 'max(0.05, (Particles.Position.z - User.GroundZ) / max(100.0, -Particles.Velocity.z))')
    L.solver()
    L.update('Particles.SpriteSize', 'vec2', 'float2(0.6, 48.0 + 30.0 * %s.y)' % s)
    L.update('Particles.Color', 'color', 'User.Tint * float4(1.0, 1.0, 1.0, saturate(Particles.NormalizedAge * 8.0))')
    L.sprites(mat, alignment='VelocityAligned')


def make_rain(streak_mat, glow_mat):
    if not L.system('NS_S47_Rain', RAIN_USERS):
        return
    streaks('StreaksCPU', 'CPUSim', 'User.Rate', streak_mat)
    streaks('StreaksGPU', 'GPUComputeSim', 'User.RateGPU', streak_mat)
    L.emitter('Splash', RAIN_BOUNDS, persistent=False)
    L.rate('User.Splash')
    L.life(.16, .32)
    L.sphere(1.0)
    L.spawn('Particles.Position', 'position', 'float3(Particles.Position.x * User.Extent.x * 0.7, Particles.Position.y * User.Extent.y * 0.7, User.GroundZ + 3.0)')
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * lerp(2.0, 11.0, Particles.NormalizedAge)')
    L.update('Particles.Color', 'color', 'User.Tint * float4(1.4, 1.4, 1.4, 0.8 * (1.0 - Particles.NormalizedAge))')
    L.sprites(glow_mat)
    L.finish(RAIN_BOUNDS)


def build():
    bolt = L.FOLDER + '/M_S47_FxBolt.M_S47_FxBolt'
    spark = L.FOLDER + '/M_S47_FxSpark.M_S47_FxSpark'
    L.check('M_S47_FxBolt and M_S47_FxSpark exist (import_night.py, import_fx.py first)',
            L.E.does_asset_exist(L.FOLDER + '/M_S47_FxBolt') and L.E.does_asset_exist(L.FOLDER + '/M_S47_FxSpark'))
    m = L.shared_materials()
    glow, streak, dust = m['M_S47_FxGlow'], m['M_S47_FxStreak'], m['M_S47_FxDust']
    make_strike(bolt, glow, spark, dust)
    make_rain(streak, glow)
    E = L.SPRITE
    R = L.RIBBON
    strike = {'Channel': ('CPUSim', R, bolt, True, None), 'Glow': ('CPUSim', E, glow, True, None), 'Embers': ('CPUSim', E, spark, True, None),
              'Steam': ('CPUSim', E, dust, True, None)}
    strike.update({'Branch%d' % k: ('CPUSim', R, bolt, True, None) for k in range(3)})
    rain = {'StreaksCPU': ('CPUSim', E, streak, True, 'User.Rate'), 'StreaksGPU': ('GPUComputeSim', E, streak, True, 'User.RateGPU'),
            'Splash': ('CPUSim', E, glow, True, 'User.Splash')}
    return [('NS_S47_Strike', STRIKE_USERS, strike), ('NS_S47_Rain', RAIN_USERS, rain)]


L.run('storm', build)
