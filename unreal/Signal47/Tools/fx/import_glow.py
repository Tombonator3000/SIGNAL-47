"""Niagara pass: the lights in the air, dust in a beam, and the cold rift where a figure comes and goes.

  bash Tools/fx/import.sh import_glow.py
  S47_FX_VERIFY_ONLY=1 bash Tools/fx/import.sh import_glow.py

NS_S47_Glow (local space; replaces NS_S47_Orb in FS47StrangeLights when present, same four parameters plus three):
  Core, Halo  a hot small core and a wide soft glow; C++ breathes, flickers and dims them through Size and Brightness.
  Rays        up to six short, slowly turning streaks through the centre (User.Rays of them show), each swelling on its own.
  Motes       world-space specks shed into the air round it and left behind (a moving light leaves a wake); User.Glint
              makes some of them catch the light in a hard cold glint now and then.
User: OrbColor color, Size float (cm), Brightness float, Phase float (C++ time), Rays float (0..6), Motes float (per second),
  Glint float (0..1).

NS_S47_BeamDust (world-space particles, the component at the lamp with local +X along the beam): dust hanging in the air in a
  cone of light. The dust stays where it is in the world and is only lit while it is inside the cone, so a swinging
  flashlight sweeps through it instead of carrying it. User: Length (cm), Radius (cm at the far end), Rate (per second),
  Tint color (rgb the light's colour, a its strength), Wind vec3 (world cm/s), Glint float (0..1).

NS_S47_Rift (local space at the figure's feet; C++ re-activates it for each appearance or disappearance):
  Glints  cold specks drawn in to the figure (appearing) or thrown off it (vanishing), User.Glints of them.
  Dust    User.Dust lit puffs kicked out along the ground.
  Warp    one short ring of refraction round the body.
  Flash   one very short cold glow.
User: Height, Radius (cm), Color color, Strength float (0..1), Mode float (1 appear, -1 vanish), Glints int, Dust int.
"""
import os
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s47fx_lib as L  # noqa: E402

L.REPORT = Path(os.environ.get('S47_FX_REPORT', '/tmp/s47-fx-glow.json'))

GLOW_USERS = [('OrbColor', 'color', (1.0, .78, .46, 1.)), ('Size', 'float', 90.), ('Brightness', 'float', 1.), ('Phase', 'float', 0.),
              ('Rays', 'float', 4.), ('Motes', 'float', 10.), ('Glint', 'float', 0.)]
BEAM_USERS = [('Length', 'float', 1800.), ('Radius', 'float', 450.), ('Rate', 'float', 8.), ('Tint', 'color', (1.0, .92, .78, .5)),
              ('Wind', 'vec3', (0., 0., 0.)), ('Glint', 'float', 0.)]
RIFT_USERS = [('Height', 'float', 240.), ('Radius', 'float', 80.), ('Color', 'color', (.55, .75, 1.0, 1.)), ('Strength', 'float', 1.),
              ('Mode', 'float', 1.), ('Glints', 'int', 40), ('Dust', 'int', 14)]
GLOW_BOUNDS = L.cube(1500.)
MOTE_BOUNDS = L.cube(6000.)
BEAM_BOUNDS = L.cube(4000.)
RIFT_BOUNDS = L.box((-800., -800., -100.), (800., 800., 900.))


def make_glow(m):
    if not L.system('NS_S47_Glow', GLOW_USERS):
        return
    glow, streak = m['M_S47_FxGlow'], m['M_S47_FxStreak']
    shimmer = '(0.9 + 0.1 * sin(User.Phase * 5.3) * sin(User.Phase * 2.1 + 0.4))'
    for name, scale, hot in (('Core', 1.0, 22.), ('Halo', 6.0, .5)):
        L.emitter(name, GLOW_BOUNDS)
        L.once(1)
        L.life(100000.)
        L.update('Particles.Position', 'position', 'float3(0.0, 0.0, 0.0)')
        L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * User.Size * %.2f * %s' % (scale, shimmer))
        L.update('Particles.Color', 'color', 'User.OrbColor * float4(%.2f, %.2f, %.2f, 1.0) * User.Brightness * %s' % (hot, hot, hot, shimmer))
        L.sprites(glow)
    L.emitter('Rays', GLOW_BOUNDS)
    L.once(6)
    L.life(100000.)
    L.spawn('Particles.RayK', 'float', '(float(Particles.UniqueID) - 6.0 * floor(float(Particles.UniqueID) / 6.0))')
    k = 'Particles.RayK'
    L.update('Particles.Position', 'position', 'float3(0.0, 0.0, 0.0)')
    L.update('Particles.SpriteRotation', 'float', '%s * 60.0 + 9.0 * sin(User.Phase * 0.31 + %s) + User.Phase * 3.0' % (k, k))
    L.update('Particles.SpriteSize', 'vec2', 'float2(0.07, 2.4 + 1.1 * sin(User.Phase * 1.7 + %s * 2.3)) * User.Size' % k)
    L.update('Particles.Color', 'color',
             'User.OrbColor * User.Brightness * float4(1.6, 1.6, 1.6, step(%s + 0.5, User.Rays) * pow(0.55 + 0.45 * sin(User.Phase * 2.3 + %s * 1.7), 2.0))' % (k, k))
    L.sprites(streak)
    L.emitter('Motes', MOTE_BOUNDS, local=False)
    L.rate('User.Motes')
    L.life(1.6, 3.2)
    L.sphere(1.0)
    s = L.seeds('Mote')
    L.spawn('Particles.Position', 'position', 'Engine.Owner.Position + (Particles.Position - Engine.Owner.Position) * User.Size * 1.1')
    L.spawn('Particles.Velocity', 'vec3', '(%s - 0.5) * float3(36.0, 36.0, 24.0) + float3(0.0, 0.0, 8.0)' % s)
    L.solver()
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * (1.2 + 2.2 * %s.z) * (1.0 - 0.5 * Particles.NormalizedAge)' % s)
    glint = '(1.0 + User.Glint * 9.0 * pow(saturate(sin(Particles.Age * 7.0 + %s.x * 40.0)), 40.0))' % s
    L.update('Particles.Color', 'color', 'User.OrbColor * User.Brightness * float4(3.0, 3.0, 3.2, %s * %s)' % (L.FADE, glint))
    L.sprites(glow)
    L.finish(MOTE_BOUNDS)


def make_beam(m):
    if not L.system('NS_S47_BeamDust', BEAM_USERS):
        return
    L.emitter('Dust', BEAM_BOUNDS, local=False)
    L.rate('User.Rate')
    L.life(4.0, 7.5)
    s = L.seeds('Beam')
    # uniform in the cone's volume, in the lamp's frame, then into the world
    L.spawn('Particles.BeamLocal', 'vec3',
            'float3(User.Length * pow(max(%s.x, 0.02), 0.3333), 0.0, 0.0) + float3(0.0, cos(%s.z * 6.2832), sin(%s.z * 6.2832)) * User.Radius * pow(max(%s.x, 0.02), 0.3333) * sqrt(%s.y)' % (s, s, s, s, s))
    L.spawn('Particles.Position', 'position', 'mul(float4(Particles.BeamLocal, 1.0), Engine.Owner.SystemLocalToWorld).xyz')
    a = 'Particles.Age'
    p = '(%s * 6.2832)' % s
    L.update('Particles.Velocity', 'vec3',
             'User.Wind + float3(sin({a} * 0.9 + {p}.x), cos({a} * 0.7 + {p}.y), 0.6 * sin({a} * 0.5 + {p}.z)) * 5.0'.format(a=a, p=p))
    L.solver()
    L.update('Particles.BeamNow', 'vec3', 'mul(float4(Particles.Position, 1.0), Engine.Owner.SystemWorldToLocal).xyz')
    n = 'Particles.BeamNow'
    along = '(%s.x / max(User.Length, 1.0))' % n
    inside = ('(saturate((1.0 - length(%s.yz) / max(User.Radius * max(%s, 0.04), 1.0)) * 3.0) * saturate(%s * 8.0) * saturate((1.0 - %s) * 5.0))'
              % (n, along, along, along))
    # nearer the lamp the light is stronger (a soft inverse square, not to infinity)
    near = '(1.0 / (0.25 + 3.0 * %s * %s))' % (along, along)
    glint = '(1.0 + User.Glint * 10.0 * pow(saturate(sin(%s * 5.0 + %s.x * 50.0)), 48.0))' % (a, s)
    L.update('Particles.Color', 'color', 'User.Tint * float4(1.0, 1.0, 1.0, %s * %s * %s * %s * 0.25)' % (L.FADE, inside, near, glint))
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * (1.1 + 2.4 * %s.y)' % s)
    L.sprites(m['M_S47_FxGlow'])
    L.finish(BEAM_BOUNDS)


def make_rift(m):
    if not L.system('NS_S47_Rift', RIFT_USERS):
        return
    L.emitter('Glints', RIFT_BOUNDS)
    L.once('User.Glints')
    L.life(.5, 1.3)
    s = L.seeds('Rift')
    # smoothstep written out: the CPU Vector VM has no smoothstep (16 Nov compile error)
    t = '(Particles.NormalizedAge * Particles.NormalizedAge * (3.0 - 2.0 * Particles.NormalizedAge))'
    r = ('lerp(lerp(User.Radius * 0.15, User.Radius * (1.4 + 0.8 * {s}.z), {t}), lerp(User.Radius * (1.4 + 0.8 * {s}.z), User.Radius * 0.15, {t}), step(0.0, User.Mode))'
         .format(s=s, t=t))
    L.update('Particles.RiftR', 'float', r)
    ang = '(%s.x * 6.2832 + %s * 1.3 * User.Mode)' % (s, t)
    L.update('Particles.Position', 'position',
             'float3(cos(%s) * Particles.RiftR, sin(%s) * Particles.RiftR, User.Height * (0.05 + 0.95 * %s.y) - User.Mode * 20.0 * %s)' % (ang, ang, s, t))
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * (1.5 + 3.5 * %s.z)' % s)
    L.update('Particles.Color', 'color', 'User.Color * float4(7.0, 7.0, 7.0, User.Strength * %s)' % L.FADE)
    L.sprites(m['M_S47_FxGlow'])
    L.emitter('Dust', RIFT_BOUNDS)
    L.once('User.Dust')
    L.life(1.2, 2.4)
    s = L.seeds('RiftDust')
    out = 'User.Radius * (0.6 + Particles.NormalizedAge * 1.6 * (0.6 + 0.4 * %s.y))' % s
    L.update('Particles.Position', 'position',
             'float3(cos(%s.x * 6.2832) * %s, sin(%s.x * 6.2832) * %s, 10.0 + 60.0 * Particles.NormalizedAge * %s.z)' % (s, out, s, out, s))
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * lerp(60.0, 220.0, sqrt(Particles.NormalizedAge))')
    L.update('Particles.SpriteRotation', 'float', '%s.z * 360.0' % s)
    L.update('Particles.Color', 'color', 'float4(0.36, 0.33, 0.30, 0.3 * User.Strength * %s)' % L.FADE)
    L.sprites(m['M_S47_FxDust'])
    L.emitter('Warp', RIFT_BOUNDS)
    L.once(1)
    L.life(.7)
    L.update('Particles.Position', 'position', 'float3(0.0, 0.0, User.Height * 0.55)')
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * lerp(User.Radius * 1.2, User.Height * 1.8, Particles.NormalizedAge)')
    L.update('Particles.Color', 'color', 'float4(0.0, 0.0, 0.0, User.Strength * (1.0 - Particles.NormalizedAge))')
    L.sprites(m['M_S47_FxWarp'])
    L.emitter('Flash', RIFT_BOUNDS)
    L.once(1)
    L.life(.3)
    L.update('Particles.Position', 'position', 'float3(0.0, 0.0, User.Height * 0.6)')
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * User.Height * 1.5 * (1.0 - 0.5 * Particles.NormalizedAge)')
    L.update('Particles.Color', 'color', 'User.Color * float4(2.2, 2.2, 2.2, User.Strength * pow(1.0 - Particles.NormalizedAge, 2.0))')
    L.sprites(m['M_S47_FxGlow'])
    L.finish(RIFT_BOUNDS)


def build():
    m = L.shared_materials()
    make_glow(m)
    make_beam(m)
    make_rift(m)
    S = L.SPRITE
    glow = {'Core': ('CPUSim', S, m['M_S47_FxGlow'], True, None), 'Halo': ('CPUSim', S, m['M_S47_FxGlow'], True, None),
            'Rays': ('CPUSim', S, m['M_S47_FxStreak'], True, None), 'Motes': ('CPUSim', S, m['M_S47_FxGlow'], False, 'User.Motes')}
    beam = {'Dust': ('CPUSim', S, m['M_S47_FxGlow'], False, 'User.Rate')}
    rift = {'Glints': ('CPUSim', S, m['M_S47_FxGlow'], True, None), 'Dust': ('CPUSim', S, m['M_S47_FxDust'], True, None),
            'Warp': ('CPUSim', S, m['M_S47_FxWarp'], True, None), 'Flash': ('CPUSim', S, m['M_S47_FxGlow'], True, None)}
    return [('NS_S47_Glow', GLOW_USERS, glow), ('NS_S47_BeamDust', BEAM_USERS, beam), ('NS_S47_Rift', RIFT_USERS, rift)]


L.run('glow', build)
