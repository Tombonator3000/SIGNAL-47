"""INVASION (Tom 16 November): the Cosmic one's light and the craft over the arena between the waves.

  bash Tools/fx/import.sh import_invasion.py
  S47_FX_VERIFY_ONLY=1 bash Tools/fx/import.sh import_invasion.py

NS_S47_Cosmic (local space at the body's feet, +Z up; S47InvasionStage / S47DevWaves keep it on the Cosmic one):
  Core    a hot core in the chest that pulses with User.Pulse (C++ breathes it, never off).
  Halo    a wide soft glow round the whole body, its height User.Size.
  Ring    a few sparks that orbit the body slowly at chest height.
  Motes   world-space specks of light shed off the body and left rising behind it (a moving one leaves a trail).
User: Color color, Size float (cm, the body's height), Pulse float (0..1), Motes float (per second), Strength float (0..1, 0 gone).

NS_S47_Ufo (local space at the craft's belly, +Z up, the beam down -Z to the ground; C++ moves the component):
  Beam    a column of pale haze from the craft to the ground (User.Beam cm long), its strength User.BeamK.
  Ring    User.Lights points of light going round the rim (User.Radius cm), turned by User.Spin (radians, C++ time).
  Sparks  sparks that drop out of the rim and fall, User.Sparks a second.
  Dust    dust that rises slowly up the beam from the ground.
User: Color color, Radius float (cm), Beam float (cm), BeamK float (0..1), Spin float, Sparks float (per second),
  Lights float (0..12), Strength float (0..1).
"""
import os
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s47fx_lib as L  # noqa: E402

L.REPORT = Path(os.environ.get('S47_FX_REPORT', '/tmp/s47-fx-invasion.json'))

COSMIC_USERS = [('Color', 'color', (.45, .95, 1.0, 1.)), ('Size', 'float', 230.), ('Pulse', 'float', .5), ('Motes', 'float', 12.),
                ('Strength', 'float', 1.)]
UFO_USERS = [('Color', 'color', (.75, .9, 1.0, 1.)), ('Radius', 'float', 900.), ('Beam', 'float', 4500.), ('BeamK', 'float', 0.),
             ('Spin', 'float', 0.), ('Sparks', 'float', 0.), ('Lights', 'float', 8.), ('Strength', 'float', 1.)]
COSMIC_BOUNDS = L.box((-500., -500., -100.), (500., 500., 700.))
COSMIC_MOTE_BOUNDS = L.cube(6000.)
UFO_BOUNDS = L.box((-2000., -2000., -6000.), (2000., 2000., 600.))


def make_cosmic(m):
    if not L.system('NS_S47_Cosmic', COSMIC_USERS):
        return
    glow = m['M_S47_FxGlow']
    pulse = '(0.65 + 0.35 * User.Pulse)'
    L.emitter('Core', COSMIC_BOUNDS)
    L.once(1)
    L.life(100000.)
    L.update('Particles.Position', 'position', 'float3(0.0, 0.0, User.Size * 0.62)')
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * User.Size * 0.22 * %s' % pulse)
    L.update('Particles.Color', 'color', 'User.Color * float4(9.0, 9.0, 9.0, User.Strength) * %s' % pulse)
    L.sprites(glow)
    L.emitter('Halo', COSMIC_BOUNDS)
    L.once(3)
    L.life(100000.)
    L.spawn('Particles.HaloK', 'float', '(float(Particles.UniqueID) - 3.0 * floor(float(Particles.UniqueID) / 3.0))')
    k = 'Particles.HaloK'
    L.update('Particles.Position', 'position', 'float3(0.0, 0.0, User.Size * (0.25 + 0.25 * %s))' % k)
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * User.Size * (0.75 + 0.1 * %s) * (0.92 + 0.08 * User.Pulse)' % k)
    L.update('Particles.Color', 'color', 'User.Color * float4(0.55, 0.55, 0.55, User.Strength * (0.5 + 0.2 * User.Pulse))')
    L.sprites(glow)
    L.emitter('Ring', COSMIC_BOUNDS)
    L.once(7)
    L.life(100000.)
    L.spawn('Particles.RingK', 'float', '(float(Particles.UniqueID) - 7.0 * floor(float(Particles.UniqueID) / 7.0))')
    k = 'Particles.RingK'
    ang = '(%s * 0.8976 + Particles.Age * (0.6 + 0.07 * %s))' % (k, k)
    L.update('Particles.Position', 'position',
             'float3(cos(%s) * User.Size * 0.24, sin(%s) * User.Size * 0.24, User.Size * (0.45 + 0.08 * sin(Particles.Age * 1.3 + %s)))' % (ang, ang, k))
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * (5.0 + 3.0 * sin(Particles.Age * 2.1 + %s * 1.7))' % k)
    L.update('Particles.Color', 'color', 'User.Color * float4(6.0, 6.0, 6.0, User.Strength * (0.6 + 0.4 * User.Pulse))')
    L.sprites(glow)
    L.emitter('Motes', COSMIC_MOTE_BOUNDS, local=False)
    L.rate('User.Motes')
    L.life(1.8, 3.6)
    L.sphere(1.0)
    s = L.seeds('Cosmic')
    L.spawn('Particles.Position', 'position',
            'Engine.Owner.Position + float3((%s.x - 0.5) * User.Size * 0.35, (%s.y - 0.5) * User.Size * 0.35, User.Size * (0.15 + 0.8 * %s.z))' % (s, s, s))
    L.spawn('Particles.Velocity', 'vec3', '(%s - 0.5) * float3(20.0, 20.0, 10.0) + float3(0.0, 0.0, 28.0)' % s)
    L.solver()
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * (1.5 + 2.5 * %s.z) * (1.0 - 0.6 * Particles.NormalizedAge)' % s)
    L.update('Particles.Color', 'color', 'User.Color * float4(4.0, 4.0, 4.0, User.Strength * %s)' % L.FADE)
    L.sprites(glow)
    L.finish(COSMIC_MOTE_BOUNDS)


def make_ufo(m):
    if not L.system('NS_S47_Ufo', UFO_USERS):
        return
    glow, dust = m['M_S47_FxGlow'], m['M_S47_FxDust']
    L.emitter('Beam', UFO_BOUNDS)
    L.once(10)
    L.life(100000.)
    L.spawn('Particles.BeamI', 'float', '(float(Particles.UniqueID) - 10.0 * floor(float(Particles.UniqueID) / 10.0))')
    i = 'Particles.BeamI'
    L.update('Particles.Position', 'position', 'float3(0.0, 0.0, -User.Beam * (%s + 0.5) / 10.0)' % i)
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * lerp(User.Radius * 0.5, User.Radius * 1.1, (%s + 0.5) / 10.0)' % i)
    L.update('Particles.Color', 'color',
             'User.Color * float4(0.35, 0.35, 0.35, User.BeamK * User.Strength * (0.16 + 0.05 * sin(Particles.Age * 1.9 + %s * 0.7)))' % i)
    L.sprites(glow)
    L.emitter('Ring', UFO_BOUNDS)
    L.once(12)
    L.life(100000.)
    L.spawn('Particles.RimI', 'float', '(float(Particles.UniqueID) - 12.0 * floor(float(Particles.UniqueID) / 12.0))')
    i = 'Particles.RimI'
    ang = '(%s * 0.5236 + User.Spin)' % i
    L.update('Particles.Position', 'position', 'float3(cos(%s) * User.Radius, sin(%s) * User.Radius, 0.0)' % (ang, ang))
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * User.Radius * 0.12 * (0.8 + 0.2 * sin(User.Spin * 3.0 + %s))' % i)
    L.update('Particles.Color', 'color', 'User.Color * float4(8.0, 8.0, 8.0, User.Strength * step(%s + 0.5, User.Lights))' % i)
    L.sprites(glow)
    L.emitter('Sparks', UFO_BOUNDS)
    L.rate('User.Sparks')
    L.life(.9, 1.8)
    s = L.seeds('UfoSpark')
    L.spawn('Particles.Position', 'position', 'float3(cos(%s.x * 6.2832) * User.Radius, sin(%s.x * 6.2832) * User.Radius, -20.0)' % (s, s))
    L.spawn('Particles.Velocity', 'vec3', 'float3((%s.y - 0.5) * 120.0, (%s.z - 0.5) * 120.0, -200.0 - 300.0 * %s.y)' % (s, s, s))
    L.update('Particles.Velocity', 'vec3', 'float3((%s.y - 0.5) * 120.0, (%s.z - 0.5) * 120.0, -200.0 - 300.0 * %s.y - 700.0 * Particles.Age)' % (s, s, s))
    L.solver()
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * (2.0 + 3.0 * %s.z)' % s)
    L.update('Particles.Color', 'color', 'User.Color * float4(10.0, 9.0, 7.0, User.Strength * %s)' % L.FADE)
    L.sprites(glow)
    L.emitter('Dust', UFO_BOUNDS)
    L.rate('User.Sparks')
    L.life(3.0, 6.0)
    s = L.seeds('UfoDust')
    L.update('Particles.Position', 'position',
             'float3(cos(%s.x * 6.2832) * User.Radius * 0.8 * sqrt(%s.y), sin(%s.x * 6.2832) * User.Radius * 0.8 * sqrt(%s.y), -User.Beam * (1.0 - 0.35 * Particles.NormalizedAge * %s.z))'
             % (s, s, s, s, s))
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * lerp(80.0, 260.0, Particles.NormalizedAge)')
    L.update('Particles.Color', 'color', 'float4(0.45, 0.5, 0.55, 0.25 * User.BeamK * User.Strength * %s)' % L.FADE)
    L.sprites(dust)
    L.finish(UFO_BOUNDS)


def build():
    m = L.shared_materials()
    make_cosmic(m)
    make_ufo(m)
    S = L.SPRITE
    g = m['M_S47_FxGlow']
    cosmic = {'Core': ('CPUSim', S, g, True, None), 'Halo': ('CPUSim', S, g, True, None), 'Ring': ('CPUSim', S, g, True, None),
              'Motes': ('CPUSim', S, g, False, 'User.Motes')}
    ufo = {'Beam': ('CPUSim', S, g, True, None), 'Ring': ('CPUSim', S, g, True, None), 'Sparks': ('CPUSim', S, g, True, 'User.Sparks'),
           'Dust': ('CPUSim', S, m['M_S47_FxDust'], True, 'User.Sparks')}
    return [('NS_S47_Cosmic', COSMIC_USERS, cosmic), ('NS_S47_Ufo', UFO_USERS, ufo)]


L.run('invasion', build)
