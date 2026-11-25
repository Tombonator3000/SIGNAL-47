"""SKY-FLICKER-20261125: NS_S47_SkyFlare, the flare layer on the strange lights and the sky lights (S47SkyFlicker.h).

Tom, 25 November, after 0.9.208: the lights low over SARO should flicker as lights on aircraft do at night, and Niagara should
show what it can. C++ (S47SkyFlicker) does the timing: the strobe's double flash, the beacon's swell, the air's twinkle and the
heat shimmer, every frame, held with the game. This system only draws what C++ asks for.

  Halo     one wide soft sprite round the light, breathing (User.Halo) and following its brightness (User.Bright).
  FlareH   a long thin horizontal streak through the core: the anamorphic flare of a bright point in a lens. Faint always,
           thrown out wide on each flash (User.Flare).
  FlareV   a shorter vertical streak, only on a flash.
  Pop      a bloom pop on each flash: a soft sprite that swells with User.Flare.
  Sparkle  sparkles shed round the core in world space (a moving light leaves them in the air behind it), each twinkling on
           its own clock; User.Sparkle a second.
  Trail    a faint ribbon trail in world space when a light crosses the sky fast; User.Trail links a second (0 when still).
User: Color color (the light's), Size float (cm: the core's size where the component is), Bright float (the glow's brightness,
  about one), Flare float (0 .. 1.5), Halo float (.8 .. 1.5), Sparkle float (per second, at most 60), Trail float (per second),
  Phase float (C++ time, held with the game).

Materials: the Niagara pass's own M_S47_FxGlow, M_S47_FxStreak (import_glow.py, s47fx_lib.shared_materials) and M_S47_FxBolt
(import_night.py). They must exist; this script does not remake them (that would rewrite their packages for nothing).

The script lives here and not in Tools/fx because it was written in a sparse worktree; it uses Tools/fx/s47fx_lib.py.
Run (one heavy Unreal job at a time; through q.py on Tom's machine):

  S47_FX_REPORT=/tmp/s47-fx-skyflare.json UnrealEditor-Cmd Signal47.uproject -run=pythonscript \\
      -script=$PWD/Tools/atmos/import_skyflare.py -unattended -nullrhi -nosplash -NoSound
  S47_FX_VERIFY_ONLY=1 ... (the same: read back only)

A system that exists is kept (never deleted and remade in one run); delete it in a run of its own (Tools/fx/delete_fx.py with
S47_FX_DELETE=NS_S47_SkyFlare) to rebuild.
"""
import os
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'fx'))
import s47fx_lib as L  # noqa: E402

L.REPORT = Path(os.environ.get('S47_FX_REPORT', '/tmp/s47-fx-skyflare.json'))

# The same names, in the same order, as S47SkyFlicker::FlareUsers() in C++.
FLARE_USERS = [('Color', 'color', (1.0, .93, .88, 1.)), ('Size', 'float', 300.), ('Bright', 'float', 1.), ('Flare', 'float', 0.),
               ('Halo', 'float', 1.), ('Sparkle', 'float', 0.), ('Trail', 'float', 0.), ('Phase', 'float', 0.)]
# User.Size reaches 3000 cm (S47SkyFlicker::FlareSizeCm); the longest streak is 15 times it
BOUNDS = L.cube(25000.)
MATS = ('M_S47_FxGlow', 'M_S47_FxStreak', 'M_S47_FxBolt')


def materials():
    out = {}
    for n in MATS:
        path = L.FOLDER + '/' + n
        L.check(n + ' exists (made by import_glow.py / import_night.py)', L.E.does_asset_exist(path), path)
        out[n] = path + '.' + n
    return out


def make_flare(m):
    if not L.system('NS_S47_SkyFlare', FLARE_USERS):
        return
    glow, streak, bolt = m['M_S47_FxGlow'], m['M_S47_FxStreak'], m['M_S47_FxBolt']
    flash = 'min(User.Flare, 1.0)'
    # the halo: wide, soft, breathing
    L.emitter('Halo', BOUNDS)
    L.once(1)
    L.life(100000.)
    L.update('Particles.Position', 'position', 'float3(0.0, 0.0, 0.0)')
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * User.Size * 7.0 * User.Halo')
    L.update('Particles.Color', 'color', 'float4(User.Color.rgb * (0.07 * User.Bright * User.Halo), 1.0)')
    L.sprites(glow)
    # (colours: rgb carries the brightness, alpha stays one: the materials multiply both, so a scaled alpha would square it)
    # the anamorphic streak: faint always, wide on a flash
    L.emitter('FlareH', BOUNDS)
    L.once(1)
    L.life(100000.)
    L.update('Particles.Position', 'position', 'float3(0.0, 0.0, 0.0)')
    L.update('Particles.SpriteRotation', 'float', '90.0')
    L.update('Particles.SpriteSize', 'vec2', 'float2(User.Size * 0.07, User.Size * (3.0 + 12.0 * %s) * (1.0 + 0.06 * sin(User.Phase * 9.0)))' % flash)
    L.update('Particles.Color', 'color',
             'float4(lerp(User.Color.rgb, float3(1.0, 1.0, 1.0), 0.45) * (0.12 * User.Bright + 2.4 * User.Flare), 1.0)')
    L.sprites(streak)
    # the vertical streak, only on a flash
    L.emitter('FlareV', BOUNDS)
    L.once(1)
    L.life(100000.)
    L.update('Particles.Position', 'position', 'float3(0.0, 0.0, 0.0)')
    L.update('Particles.SpriteSize', 'vec2', 'float2(User.Size * 0.05, User.Size * (1.5 + 5.0 * %s))' % flash)
    L.update('Particles.Color', 'color', 'float4(lerp(User.Color.rgb, float3(1.0, 1.0, 1.0), 0.45) * (1.3 * User.Flare), 1.0)')
    L.sprites(streak)
    # the bloom pop
    L.emitter('Pop', BOUNDS)
    L.once(1)
    L.life(100000.)
    L.update('Particles.Position', 'position', 'float3(0.0, 0.0, 0.0)')
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * User.Size * (1.2 + 3.0 * %s)' % flash)
    L.update('Particles.Color', 'color', 'float4(lerp(User.Color.rgb, float3(1.0, 1.0, 1.0), 0.6) * (1.8 * User.Flare * User.Flare), 1.0)')
    L.sprites(glow)
    # sparkles shed round the core, left in the air (world space), each twinkling on its own clock
    L.emitter('Sparkle', BOUNDS, local=False)
    L.rate('User.Sparkle')
    L.life(.45, 1.3)
    L.sphere(1.0)
    s = L.seeds('Spark')
    L.spawn('Particles.Position', 'position', 'Engine.Owner.Position + (Particles.Position - Engine.Owner.Position) * User.Size * 0.7')
    L.spawn('Particles.Velocity', 'vec3',
            '(Particles.Position - Engine.Owner.Position) * (0.8 + 1.2 * %s.x) + float3(0.0, 0.0, -0.3) * User.Size' % s)
    L.spawn('Particles.SparkSize', 'float', 'User.Size * (0.05 + 0.08 * %s.z)' % s)
    L.solver()
    L.update('Particles.SpriteSize', 'vec2', 'float2(1.0, 1.0) * Particles.SparkSize * (1.0 - 0.6 * Particles.NormalizedAge)')
    tw = '(0.6 + 5.0 * pow(saturate(sin(Particles.Age * (14.0 + 22.0 * {s}.x) + {s}.y * 40.0)), 10.0))'.format(s=s)
    L.update('Particles.Color', 'color',
             'float4(lerp(User.Color.rgb, float3(1.0, 1.0, 1.0), 0.55) * %s * (0.5 + 0.5 * User.Bright), %s)' % (tw, L.FADE))
    L.sprites(glow)
    # the trail: a faint ribbon a fast light leaves across the sky
    L.emitter('Trail', BOUNDS, local=False)
    L.rate('User.Trail')
    L.life(1.2)
    L.spawn('Particles.Position', 'position', 'Engine.Owner.Position')
    L.spawn('Particles.RibbonLinkOrder', 'float', 'float(Particles.UniqueID)')
    L.spawn('Particles.TrailWidth', 'float', 'User.Size * 0.3')
    L.update('Particles.RibbonWidth', 'float', 'Particles.TrailWidth * (1.0 - Particles.NormalizedAge)')
    L.update('Particles.Color', 'color',
             'float4(User.Color.rgb * (1.2 * pow(1.0 - Particles.NormalizedAge, 2.0) * (0.5 + 0.5 * User.Bright)), 1.0)')
    L.renderer({'material': {'refPath': bolt}, 'TessellationMode': 'Disabled'}, L.RIBBON)
    L.finish(BOUNDS)


def build():
    m = materials()
    make_flare(m)
    S, R = L.SPRITE, L.RIBBON
    glow, streak, bolt = m['M_S47_FxGlow'], m['M_S47_FxStreak'], m['M_S47_FxBolt']
    flare = {'Halo': ('CPUSim', S, glow, True, None), 'FlareH': ('CPUSim', S, streak, True, None), 'FlareV': ('CPUSim', S, streak, True, None),
             'Pop': ('CPUSim', S, glow, True, None), 'Sparkle': ('CPUSim', S, glow, False, 'User.Sparkle'),
             'Trail': ('CPUSim', R, bolt, False, 'User.Trail')}
    return [('NS_S47_SkyFlare', FLARE_USERS, flare)]


L.run('skyflare', build)
