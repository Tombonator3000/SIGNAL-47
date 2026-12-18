"""Build & export SARO V2 control room meshes: SM_SaroV2_ControlShell & SM_SaroV2_HeroConsoles.

Preserves all live CRT screens (N184, N197, N210, N335), lic:crt_terminal,
SM_Saro1986_RX3Detail (RX3 at 5.34, -2.4), 24 LEDs, power lever, serviceRecord,
Telex at (-4.20, 0, 4.18), East door (6.0, Z 1.1..2.1), South door (Z 4.5, X -2.9..-1.9).

Usage:
  blender -b -t 4 -P build_saro_v2_control.py
"""
from pathlib import Path
import sys
import bpy

ROOT = Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
import saro_v2_geo as G

EXPORT_DIR = ROOT / 'Export'

MAT_DEFS = {
    'M_SaroV2_RubberBase': {'color': (0.04, 0.042, 0.045), 'roughness': 0.72},
    'M_SaroV2_DarkSteel': {'color': (0.055, 0.065, 0.068), 'roughness': 0.44, 'metallic': 0.65},
    'M_SaroV2_BrushedSteel': {'color': (0.46, 0.48, 0.49), 'roughness': 0.34, 'metallic': 0.85},
    'M_SaroV2_BeigeEnamel': {'color': (0.48, 0.45, 0.38), 'roughness': 0.48, 'metallic': 0.12},
    'M_SaroV2_Walnut': {'color': (0.16, 0.095, 0.055), 'roughness': 0.42},
    'M_SaroV2_CabinetGrey': {'color': (0.18, 0.21, 0.21), 'roughness': 0.50, 'metallic': 0.25},
}


def build_control_shell():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    g = G.Geo()

    # 1. Cove rubber baseboard (Y 0..0.11, breaking cleanly at doors, RX3, credenza Z 0.24..1.06, west shelves)
    # East wall (X = 5.966)
    g.box('M_SaroV2_RubberBase', (5.966, 0.052, -3.62), (0.022, 0.104, 1.72), bevel=0.003)
    g.box('M_SaroV2_RubberBase', (5.966, 0.052, -0.90), (0.022, 0.104, 2.24), bevel=0.003)
    g.box('M_SaroV2_RubberBase', (5.966, 0.052, 3.32), (0.022, 0.104, 2.30), bevel=0.003)
    # South wall (Z = 4.466)
    g.box('M_SaroV2_RubberBase', (-4.46, 0.052, 4.466), (3.06, 0.104, 0.022), bevel=0.003)
    g.box('M_SaroV2_RubberBase', (2.06, 0.052, 4.466), (7.86, 0.104, 0.022), bevel=0.003)
    # West wall (X = -5.966)
    g.box('M_SaroV2_RubberBase', (-5.966, 0.052, -3.03), (0.022, 0.104, 1.22), bevel=0.003)
    g.box('M_SaroV2_RubberBase', (-5.966, 0.052, 0.25), (0.022, 0.104, 3.55), bevel=0.003)
    g.box('M_SaroV2_RubberBase', (-5.966, 0.052, 3.80), (0.022, 0.104, 1.38), bevel=0.003)
    # North wall ends
    g.box('M_SaroV2_RubberBase', (-4.72, 0.052, -4.482), (2.48, 0.104, 0.022), bevel=0.003)
    g.box('M_SaroV2_RubberBase', (4.72, 0.052, -4.482), (2.48, 0.104, 0.022), bevel=0.003)

    # 2. Dado steel chair rail (Y = 0.94..1.00) matching teal/light CMU transition
    g.box('M_SaroV2_DarkSteel', (5.972, 0.975, -3.62), (0.024, 0.048, 1.74), bevel=0.004)
    g.box('M_SaroV2_DarkSteel', (5.972, 0.975, -0.90), (0.024, 0.048, 2.24), bevel=0.004)
    g.box('M_SaroV2_DarkSteel', (5.972, 0.975, 3.32), (0.024, 0.048, 2.34), bevel=0.004)
    g.box('M_SaroV2_DarkSteel', (-4.46, 0.975, 4.472), (3.06, 0.048, 0.024), bevel=0.004)
    g.box('M_SaroV2_DarkSteel', (2.06, 0.975, 4.472), (7.86, 0.048, 0.024), bevel=0.004)
    g.box('M_SaroV2_DarkSteel', (-5.972, 0.975, -3.03), (0.024, 0.048, 1.22), bevel=0.004)
    g.box('M_SaroV2_DarkSteel', (-5.972, 0.975, 0.25), (0.024, 0.048, 3.55), bevel=0.004)
    g.box('M_SaroV2_DarkSteel', (-5.972, 0.975, 3.80), (0.024, 0.048, 1.38), bevel=0.004)

    # 3. Hollow-metal door frames + hydraulic door closers (clear of leaf swing)
    # East door (Z 1.07..2.13, Y 0..2.14, X=5.975)
    g.box('M_SaroV2_DarkSteel', (5.978, 1.07, 1.045), (0.036, 2.14, 0.060), bevel=0.004)
    g.box('M_SaroV2_DarkSteel', (5.978, 1.07, 2.155), (0.036, 2.14, 0.060), bevel=0.004)
    g.box('M_SaroV2_DarkSteel', (5.978, 2.165, 1.60), (0.036, 0.065, 1.17), bevel=0.004)
    g.box('M_SaroV2_BrushedSteel', (5.945, 2.08, 1.38), (0.055, 0.055, 0.24), bevel=0.005)
    # South door (X -2.91..-1.89, Y 0..2.14, Z=4.475)
    g.box('M_SaroV2_DarkSteel', (-2.935, 1.07, 4.478), (0.060, 2.14, 0.036), bevel=0.004)
    g.box('M_SaroV2_DarkSteel', (-1.865, 1.07, 4.478), (0.060, 2.14, 0.036), bevel=0.004)
    g.box('M_SaroV2_DarkSteel', (-2.40, 2.165, 4.478), (1.13, 0.065, 0.036), bevel=0.004)
    g.box('M_SaroV2_BrushedSteel', (-2.18, 2.08, 4.445), (0.24, 0.055, 0.055), bevel=0.005)

    # 4. North window sill apron lip (clear below interiorWindowSill Y 0.92..0.955), mullions & overhead Venetian-blind valance box
    g.box('M_SaroV2_DarkSteel', (0.0, 0.892, -4.48), (11.02, 0.028, 0.14), bevel=0.004)
    for k in range(7):
        mx = -5.4 + k * 1.8
        g.box('M_SaroV2_DarkSteel', (mx, 1.85, -4.515), (0.050, 1.80, 0.08), bevel=0.003)
    g.box('M_SaroV2_DarkSteel', (0.0, 2.785, -4.465), (11.02, 0.095, 0.09), bevel=0.004)

    # 5. Wall-ceiling perimeter shadow cove angle (Y = 2.975) + upgraded fluorescent troffer housings
    for z in (-4.48, 4.48):
        g.box('M_SaroV2_DarkSteel', (0.0, 2.982, z), (11.96, 0.032, 0.035), bevel=0.002)
    for x in (-5.98, 5.98):
        g.box('M_SaroV2_DarkSteel', (x, 2.982, 0.0), (0.035, 0.032, 8.96), bevel=0.002)

    for fx in (-3.5, 0.0, 3.5):
        for fz in (-1.8, 1.8):
            g.box('M_SaroV2_BrushedSteel', (fx, 2.96, fz - 0.18), (1.32, 0.055, 0.032), bevel=0.003)
            g.box('M_SaroV2_BrushedSteel', (fx, 2.96, fz + 0.18), (1.32, 0.055, 0.032), bevel=0.003)
            g.box('M_SaroV2_BrushedSteel', (fx - 0.65, 2.96, fz), (0.035, 0.055, 0.36), bevel=0.003)
            g.box('M_SaroV2_BrushedSteel', (fx + 0.65, 2.96, fz), (0.035, 0.055, 0.36), bevel=0.003)

    # 6. Exposed ceiling-to-fixture EMT conduit & East wall light switchplate north of East door
    for fz in (-1.8, 1.8):
        g.tube('M_SaroV2_BrushedSteel', [(-5.85, 2.965, fz), (-4.18, 2.965, fz)], 0.011, 6)
        g.tube('M_SaroV2_BrushedSteel', [(-2.82, 2.965, fz), (-0.68, 2.965, fz)], 0.011, 6)
        g.tube('M_SaroV2_BrushedSteel', [(0.68, 2.965, fz), (2.82, 2.965, fz)], 0.011, 6)
        g.tube('M_SaroV2_BrushedSteel', [(4.18, 2.965, fz), (5.85, 2.965, fz)], 0.011, 6)
    g.box('M_SaroV2_BeigeEnamel', (5.975, 1.24, 2.32), (0.018, 0.115, 0.075), bevel=0.002)
    g.box('M_SaroV2_DarkSteel', (5.962, 1.24, 2.32), (0.010, 0.024, 0.012), bevel=0.001)

    ob, tris = G.build(g, 'SM_SaroV2_ControlShell', MAT_DEFS, {
        'M_SaroV2_RubberBase': 1.0,
        'M_SaroV2_DarkSteel': 1.0,
        'M_SaroV2_BrushedSteel': 1.0,
        'M_SaroV2_BeigeEnamel': 1.0,
    })
    exported_tris = G.export_fbx(ob, EXPORT_DIR / 'SM_SaroV2_ControlShell.fbx')
    print(f'SM_SaroV2_ControlShell exported: {exported_tris} tris')


def build_hero_consoles():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    g = G.Geo()

    # 1. Main desk backsplash & under-desk knee-well steel kick / cable loom (Y <= 0.78, Z -4.44..-3.44)
    g.box('M_SaroV2_Walnut', (0.0, 0.815, -4.425), (6.88, 0.07, 0.028), bevel=0.003)
    g.box('M_SaroV2_DarkSteel', (0.0, 0.56, -4.34), (6.72, 0.40, 0.018), bevel=0.002)
    g.tube('M_SaroV2_RubberBase', [(-3.30, 0.62, -4.28), (-2.15, 0.55, -4.24), (-1.10, 0.62, -4.28),
                                   (0.0, 0.54, -4.22), (1.10, 0.62, -4.28), (2.15, 0.55, -4.24), (3.25, 0.62, -4.28)], 0.014, 6)

    # 2. Low-profile 1986 steel sub-console instrumentation turrets in CLEAR desk gaps (-1.12 and +1.12)
    for gx in (-1.12, 1.12):
        g.box('M_SaroV2_DarkSteel', (gx, 0.845, -4.20), (0.62, 0.13, 0.22), pitch=-0.22, bevel=0.005)
        g.box('M_SaroV2_BeigeEnamel', (gx, 0.85, -4.09), (0.58, 0.10, 0.016), pitch=-0.22, bevel=0.002)
        for k in range(5):
            kx = gx - 0.20 + k * 0.10
            g.cyl('M_SaroV2_BrushedSteel', (kx, 0.845, -4.075), 0.014, 0.016, axis='z', sides=10)

    # 3. 1986 Desktop props (clear of CRTs & keyboards)
    g.box('M_SaroV2_BeigeEnamel', (-1.28, 0.815, -3.66), (0.18, 0.07, 0.20), yaw=0.18, bevel=0.006)
    g.box('M_SaroV2_BeigeEnamel', (-1.28, 0.875, -3.63), (0.21, 0.035, 0.055), yaw=0.18, bevel=0.008)
    g.box('M_SaroV2_Walnut', (-3.15, 0.815, -3.86), (0.26, 0.068, 0.30), yaw=-0.12, bevel=0.003)
    g.box('M_SaroV2_DarkSteel', (1.35, 0.805, -3.72), (0.24, 0.048, 0.29), yaw=0.20, bevel=0.003)
    g.tube('M_SaroV2_RubberBase', [(-0.74, 0.80, -3.64), (-0.72, 0.855, -3.57), (-0.64, 0.855, -3.57), (-0.62, 0.80, -3.64)], 0.008, 6)
    g.cyl('M_SaroV2_DarkSteel', (-0.75, 0.81, -3.64), 0.034, 0.022, axis='x', sides=10)
    g.cyl('M_SaroV2_DarkSteel', (-0.61, 0.81, -3.64), 0.034, -0.022, axis='x', sides=10)

    # 4. East low cabinet credenza dress around node 301 (NORTH of Service Yard door: X 5.42..5.97, Z 0.26..1.04, Y 0..0.99)
    cx, cz = 5.69, 0.65
    g.box('M_SaroV2_DarkSteel', (cx, 0.04, cz), (0.50, 0.08, 0.76), bevel=0.003)
    g.box('M_SaroV2_CabinetGrey', (cx, 0.51, cz), (0.54, 0.87, 0.78), bevel=0.004)
    g.box('M_SaroV2_Walnut', (cx, 0.962, cz), (0.58, 0.034, 0.82), bevel=0.005)
    for sz in (-0.19, 0.19):
        g.box('M_SaroV2_CabinetGrey', (5.412, 0.51, cz + sz), (0.016, 0.82, 0.365), bevel=0.003)
        g.box('M_SaroV2_BrushedSteel', (5.398, 0.62, cz + sz - (0.12 if sz > 0 else -0.12)), (0.016, 0.11, 0.014), bevel=0.002)

    ob, tris = G.build(g, 'SM_SaroV2_HeroConsoles', MAT_DEFS, {
        'M_SaroV2_Walnut': 1.0,
        'M_SaroV2_DarkSteel': 1.0,
        'M_SaroV2_BrushedSteel': 1.0,
        'M_SaroV2_CabinetGrey': 1.0,
    })
    exported_tris = G.export_fbx(ob, EXPORT_DIR / 'SM_SaroV2_HeroConsoles.fbx')
    print(f'SM_SaroV2_HeroConsoles exported: {exported_tris} tris')
    bpy.ops.import_scene.fbx(filepath=str(EXPORT_DIR / 'SM_SaroV2_ControlShell.fbx'))
    G.render_qa('control_composite', [
        ('main_view', (-4.2, 1.68, 2.2), (0.8, 1.15, -2.2)),
        ('east_cab_rx3', (2.2, 1.50, 1.2), (5.7, 0.90, 1.2)),
    ], lens=24.0)


if __name__ == '__main__':
    build_control_shell()
    build_hero_consoles()
