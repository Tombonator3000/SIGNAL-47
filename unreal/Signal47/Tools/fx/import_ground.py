"""Niagara pass: dust and smoke on the ground. Lit translucent (M_S47_FxDust), so the sun and headlights light it.

  bash Tools/fx/import.sh import_ground.py
  S47_FX_VERIFY_ONLY=1 bash Tools/fx/import.sh import_ground.py

NS_S47_DustDevil (local space; C++ moves the component over the ground, the column goes with it):
  Column  puffs carried up and round a narrow foot that widens toward the top, leaning with User.Lean.
  Skirt   low wide puffs rolling out round the foot.
User: Height, Radius (foot), Top (radius at the top) cm; Spin float (rad/s); Rate, Skirt float (per second);
  Lean vec3 (cm offset of the top); Tint color (rgb the dust, a its density).

NS_S47_Smoke (world space; puffs stay behind a moving source): exhaust, gravel dust behind the truck, smoke off a hurt
  transformer. One emitter, everything from C++:
User: Rate float (per second), Velocity vec3 (world cm/s at birth), Rise float (cm/s it settles to), Spread float (cm/s at
  random), Size, Grow float (cm at birth and at death), Life float (s), Color color (rgb, a density).
"""
import os
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s47fx_lib as L  # noqa: E402

L.REPORT = Path(os.environ.get('S47_FX_REPORT', '/tmp/s47-fx-ground.json'))

DEVIL_USERS = [('Height', 'float', 1800.), ('Radius', 'float', 110.), ('Top', 'float', 650.), ('Spin', 'float', 3.2),
               ('Rate', 'float', 40.), ('Skirt', 'float', 6.), ('Lean', 'vec3', (250., 0., 0.)), ('Tint', 'color', (.62, .52, .40, .35))]
SMOKE_USERS = [('Rate', 'float', 0.), ('Velocity', 'vec3', (0., 0., 0.)), ('Rise', 'float', 40.), ('Spread', 'float', 30.),
               ('Size', 'float', 30.), ('Grow', 'float', 180.), ('Life', 'float', 2.5), ('Color', 'color', (.12, .12, .12, .25))]
DEVIL_BOUNDS = L.box((-2500., -2500., -100.), (2500., 2500., 3000.))
SMOKE_BOUNDS = L.cube(8000.)


def make_devil(dust):
    if not L.system('NS_S47_DustDevil', DEVIL_USERS):
        return
    L.emitter('Column', DEVIL_BOUNDS)
    L.rate('User.Rate')
    L.life(2.5, 4.5)
    s = L.seeds('Devil')
    L.update('Particles.DevilH', 'float', 'pow(saturate(Particles.NormalizedAge), 0.8) * User.Height * (0.6 + 0.4 * %s.z)' % s)
    hk = '(Particles.DevilH / max(User.Height, 1.0))'
    L.update('Particles.DevilR', 'float', 'lerp(User.Radius, User.Top, pow(%s, 1.5)) * (0.7 + 0.5 * %s.y)' % (hk, s))
    ang = '(%s.x * 6.2832 + Particles.Age * User.Spin * (1.4 - 0.8 * %s))' % (s, hk)
    L.update('Particles.Position', 'position',
             'float3(cos(%s), sin(%s), 0.0) * Particles.DevilR + float3(0.0, 0.0, Particles.DevilH) + User.Lean * %s * %s' % (ang, ang, hk, hk))
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * (70.0 + 260.0 * %s) * (0.8 + 0.4 * %s.x)' % (hk, s))
    L.update('Particles.SpriteRotation', 'float', '%s.y * 360.0 + Particles.Age * 40.0' % s)
    L.update('Particles.Color', 'color', 'User.Tint * float4(1.0, 1.0, 1.0, %s * (1.0 - 0.65 * %s))' % (L.FADE, hk))
    L.sprites(dust)
    L.emitter('Skirt', DEVIL_BOUNDS)
    L.rate('User.Skirt')
    L.life(2.0, 3.5)
    s = L.seeds('Skirt')
    out = 'User.Radius * (1.2 + 2.2 * Particles.NormalizedAge * (0.6 + 0.4 * %s.y))' % s
    ang = '(%s.x * 6.2832 + Particles.Age * User.Spin * 0.35)' % s
    L.update('Particles.Position', 'position', 'float3(cos(%s) * %s, sin(%s) * %s, 25.0 + 70.0 * Particles.NormalizedAge * %s.z)' % (ang, out, ang, out, s))
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * lerp(140.0, 420.0, sqrt(Particles.NormalizedAge))')
    L.update('Particles.SpriteRotation', 'float', '%s.z * 360.0' % s)
    L.update('Particles.Color', 'color', 'User.Tint * float4(1.0, 1.0, 1.0, 0.7 * %s)' % L.FADE)
    L.sprites(dust)
    L.finish(DEVIL_BOUNDS)


def make_smoke(dust):
    if not L.system('NS_S47_Smoke', SMOKE_USERS):
        return
    L.emitter('Puffs', SMOKE_BOUNDS, local=False)
    L.rate('User.Rate')
    L.set_enum('ParticleSpawnScript', 'InitializeParticle', ['Lifetime Mode'], 'Direct Set')
    L.set_input('ParticleSpawnScript', 'InitializeParticle', ['Lifetime'], L.link('User.Life', 'float'))
    L.sphere(6.0)
    s = L.seeds('Smoke')
    L.spawn('Particles.Velocity', 'vec3', 'User.Velocity + (%s * 2.0 - 1.0) * User.Spread + float3(0.0, 0.0, User.Rise * 0.3)' % s)
    # drag toward a slow rise, then the engine solver integrates
    L.update('Particles.Velocity', 'vec3',
             'lerp(Particles.Velocity, float3(0.0, 0.0, User.Rise), saturate(1.6 * Engine.DeltaTime))')
    L.solver()
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * lerp(User.Size, User.Grow, sqrt(Particles.NormalizedAge)) * (0.8 + 0.4 * %s.z)' % s)
    L.update('Particles.SpriteRotation', 'float', '%s.x * 360.0 + Particles.Age * 25.0 * (%s.y - 0.5)' % (s, s))
    L.update('Particles.Color', 'color',
             'User.Color * float4(1.0, 1.0, 1.0, saturate(Particles.NormalizedAge * 10.0) * pow(1.0 - Particles.NormalizedAge, 1.5))')
    L.sprites(dust)
    L.finish(SMOKE_BOUNDS)


def build():
    m = L.shared_materials()
    dust = m['M_S47_FxDust']
    make_devil(dust)
    make_smoke(dust)
    S = L.SPRITE
    devil = {'Column': ('CPUSim', S, dust, True, 'User.Rate'), 'Skirt': ('CPUSim', S, dust, True, 'User.Skirt')}
    smoke = {'Puffs': ('CPUSim', S, dust, False, 'User.Rate')}
    return [('NS_S47_DustDevil', DEVIL_USERS, devil), ('NS_S47_Smoke', SMOKE_USERS, smoke)]


L.run('ground', build)
