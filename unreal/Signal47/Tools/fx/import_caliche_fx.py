"""CALICHE-ATMOS-20261208 (D323): Subtle atmospheric Niagara effects for Caliche Motor Service.

  bash Tools/fx/import.sh import_caliche_fx.py
  S47_FX_VERIFY_ONLY=1 bash Tools/fx/import.sh import_caliche_fx.py

Builds four CPU-sim systems using M_S47_FxDust (lit translucent):
  NS_S47_ShopDust     floating motes inside the lit shop cones
  NS_S47_CoolerMist   low cold condensation mist at the cooler and ice box
  NS_S47_DesertDrift  thin blowing desert dust across the lit forecourt
  NS_S47_CarExhaust   cold idling exhaust puffs from Night Shift cars
"""
import os
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s47fx_lib as L  # noqa: E402

L.REPORT = Path(os.environ.get('S47_FX_REPORT', '/tmp/s47-fx-caliche.json'))

DUST_USERS = [('Rate', 'float', 16.), ('Extent', 'vec3', (420., 520., 110.)),
              ('Size', 'float', 2.1), ('Color', 'color', (1., .96, .86, .14))]
MIST_USERS = [('Rate', 'float', 8.5), ('Extent', 'vec3', (35., 130., 22.)),
              ('Rise', 'float', -14.), ('Color', 'color', (.76, .90, 1., .09))]
DRIFT_USERS = [('Rate', 'float', 14.), ('Extent', 'vec3', (650., 880., 50.)),
               ('Wind', 'vec3', (45., 95., 5.)), ('Color', 'color', (.84, .72, .56, .08))]
EXHAUST_USERS = [('Rate', 'float', 0.), ('Velocity', 'vec3', (-80., 0., 16.)),
                 ('Color', 'color', (.78, .80, .84, .16))]

DUST_BOUNDS = L.box((-600., -700., -200.), (600., 700., 200.))
MIST_BOUNDS = L.box((-200., -240., -120.), (200., 240., 120.))
DRIFT_BOUNDS = L.box((-900., -1100., -150.), (900., 1100., 200.))
EXHAUST_BOUNDS = L.cube(2500.)


def make_shop_dust(dust):
    if not L.system('NS_S47_ShopDust', DUST_USERS):
        return
    L.emitter('Motes', DUST_BOUNDS)
    L.rate('User.Rate')
    L.life(4.0, 7.0)
    s = L.seeds('ShopDust')
    L.spawn('Particles.Origin', 'vec3', '(%s * 2.0 - 1.0) * User.Extent' % s)
    L.update('Particles.Position', 'position',
             'Particles.Origin + float3(sin(Particles.Age * 0.45 + %s.x * 6.28) * 14.0, '
             'cos(Particles.Age * 0.35 + %s.y * 6.28) * 14.0, '
             'sin(Particles.Age * 0.28 + %s.z * 6.28) * 10.0)' % (s, s, s))
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * User.Size * (0.7 + 0.6 * %s.x)' % s)
    L.update('Particles.Color', 'color', 'User.Color * float4(1.0, 1.0, 1.0, %s)' % L.FADE)
    L.sprites(dust)
    L.finish(DUST_BOUNDS)


def make_cooler_mist(dust):
    if not L.system('NS_S47_CoolerMist', MIST_USERS):
        return
    L.emitter('Mist', MIST_BOUNDS)
    L.rate('User.Rate')
    L.life(2.2, 3.8)
    s = L.seeds('CoolerMist')
    L.spawn('Particles.Position', 'position', '(%s * 2.0 - 1.0) * User.Extent' % s)
    L.spawn('Particles.Velocity', 'vec3', 'float3(12.0 + 18.0 * %s.x, (%s.y - 0.5) * 14.0, User.Rise)' % (s, s))
    L.update('Particles.Velocity', 'vec3',
             'lerp(Particles.Velocity, float3(20.0, 0.0, User.Rise * 0.25), saturate(1.2 * Engine.DeltaTime))')
    L.solver()
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * lerp(28.0, 72.0, sqrt(Particles.NormalizedAge))')
    L.update('Particles.SpriteRotation', 'float', '%s.z * 360.0 + Particles.Age * 15.0' % s)
    L.update('Particles.Color', 'color', 'User.Color * float4(1.0, 1.0, 1.0, %s)' % L.FADE)
    L.sprites(dust)
    L.finish(MIST_BOUNDS)


def make_desert_drift(dust):
    if not L.system('NS_S47_DesertDrift', DRIFT_USERS):
        return
    L.emitter('Drift', DRIFT_BOUNDS)
    L.rate('User.Rate')
    L.life(3.0, 5.5)
    s = L.seeds('DesertDrift')
    L.spawn('Particles.Position', 'position', '(%s * 2.0 - 1.0) * User.Extent' % s)
    L.spawn('Particles.Velocity', 'vec3', 'User.Wind * (0.7 + 0.6 * %s.x)' % s)
    L.solver()
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * lerp(90.0, 210.0, Particles.NormalizedAge) * (0.8 + 0.4 * %s.y)' % s)
    L.update('Particles.SpriteRotation', 'float', '%s.z * 360.0 + Particles.Age * 12.0' % s)
    L.update('Particles.Color', 'color', 'User.Color * float4(1.0, 1.0, 1.0, %s)' % L.FADE)
    L.sprites(dust)
    L.finish(DRIFT_BOUNDS)


def make_car_exhaust(dust):
    if not L.system('NS_S47_CarExhaust', EXHAUST_USERS):
        return
    L.emitter('Puffs', EXHAUST_BOUNDS, local=False)
    L.rate('User.Rate')
    L.life(1.2, 2.2)
    L.sphere(4.0)
    s = L.seeds('Exhaust')
    L.spawn('Particles.Velocity', 'vec3', 'User.Velocity + (%s * 2.0 - 1.0) * 14.0' % s)
    L.update('Particles.Velocity', 'vec3',
             'lerp(Particles.Velocity, float3(0.0, 0.0, 22.0), saturate(2.0 * Engine.DeltaTime))')
    L.solver()
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * lerp(10.0, 44.0, sqrt(Particles.NormalizedAge))')
    L.update('Particles.SpriteRotation', 'float', '%s.x * 360.0 + Particles.Age * 20.0' % s)
    L.update('Particles.Color', 'color', 'User.Color * float4(1.0, 1.0, 1.0, %s)' % L.FADE)
    L.sprites(dust)
    L.finish(EXHAUST_BOUNDS)


def build():
    m = L.shared_materials()
    dust = m['M_S47_FxDust']
    make_shop_dust(dust)
    make_cooler_mist(dust)
    make_desert_drift(dust)
    make_car_exhaust(dust)
    S = L.SPRITE
    return [
        ('NS_S47_ShopDust', DUST_USERS, {'Motes': ('CPUSim', S, dust, True, 'User.Rate')}),
        ('NS_S47_CoolerMist', MIST_USERS, {'Mist': ('CPUSim', S, dust, True, 'User.Rate')}),
        ('NS_S47_DesertDrift', DRIFT_USERS, {'Drift': ('CPUSim', S, dust, True, 'User.Rate')}),
        ('NS_S47_CarExhaust', EXHAUST_USERS, {'Puffs': ('CPUSim', S, dust, False, 'User.Rate')}),
    ]


L.run('caliche', build)
