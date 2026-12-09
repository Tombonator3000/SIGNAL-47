"""Build & export SARO V2 Annex Corridor meshes: SM_SaroV2_VendingMachine & SM_SaroV2_CorridorDetail.

Usage:
  blender -b -t 4 -P build_saro_v2_corridor.py
"""
from pathlib import Path
import sys
import bpy

ROOT = Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
import saro_v2_geo as G

EXPORT_DIR = ROOT / 'Export'
TEX_DIR = ROOT / 'textures'

MAT_DEFS = {
    'M_SaroV2_VendingFront': {
        'color': (1.0, 1.0, 1.0),
        'roughness': 0.36,
        'metallic': 0.10,
        'base_color_tex': str(TEX_DIR / 'T_SaroV2_VendingFront_BC.png'),
        'emissive_tex': str(TEX_DIR / 'T_SaroV2_VendingFront_E.png'),
        'emissive_strength': 1.8,
    },
    'M_SaroV2_Walnut': {'color': (0.16, 0.095, 0.055), 'roughness': 0.44},
    'M_SaroV2_BrushedSteel': {'color': (0.48, 0.50, 0.52), 'roughness': 0.30, 'metallic': 0.85},
    'M_SaroV2_DarkSteel': {'color': (0.045, 0.048, 0.052), 'roughness': 0.45, 'metallic': 0.65},
    'M_SaroV2_RubberBase': {'color': (0.03, 0.032, 0.035), 'roughness': 0.72},
    'M_SaroV2_AcousticTile': {'color': (0.50, 0.51, 0.47), 'roughness': 0.88},
    'M_SaroV2_CreamTrim': {'color': (0.64, 0.62, 0.55), 'roughness': 0.55},
}


def build_vending_machine():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    g = G.Geo()
    # Local origin (0, 0, 0) = floor bottom center; placed at Three (1.35, 0, 6.55)
    # Envelope <= 0.70 D (X) x 1.78 H (Y) x 0.72 W (Z), staying inside [0.95..1.75, 0..1.80, 6.185..6.91].
    # Illuminated front faces WEST (-X) straight down the annex corridor toward the player/camera!

    # 1. Four heavy rubber leveling feet + recessed dark plinth base
    for fx in (-0.29, 0.29):
        for fz in (-0.31, 0.31):
            g.cyl('M_SaroV2_RubberBase', (fx, 0.0, fz), 0.026, 0.032, axis='y', sides=10)
    g.box('M_SaroV2_DarkSteel', (0.0, 0.068, 0.0), (0.66, 0.072, 0.70), bevel=0.004)

    # 2. Main walnut-steel cabinet shell (Y 0.10..1.78)
    g.box('M_SaroV2_Walnut', (0.01, 0.94, 0.0), (0.68, 1.67, 0.72), bevel=0.006)
    # Dark rear service backplate on East (+X) against wall
    g.box('M_SaroV2_DarkSteel', (0.345, 0.94, 0.0), (0.02, 1.64, 0.70), bevel=0.002)

    # 3. Wrap-around brushed aluminum corner extrusions framing West (-X) front AND corner reveals
    for sz in (-1, 1):
        g.box('M_SaroV2_BrushedSteel', (-0.325, 0.94, sz * 0.358), (0.032, 1.68, 0.026), bevel=0.004)
        g.box('M_SaroV2_BrushedSteel', (0.342, 0.94, sz * 0.358), (0.026, 1.66, 0.022), bevel=0.004)
    g.box('M_SaroV2_BrushedSteel', (-0.325, 1.772, 0.0), (0.034, 0.030, 0.72), bevel=0.004)
    g.box('M_SaroV2_BrushedSteel', (-0.325, 0.112, 0.0), (0.034, 0.028, 0.72), bevel=0.004)

    # 4. Crisp front elevation panel mapped 0..1 to T_SaroV2_VendingFront_BC/E on WEST (-X) face
    z0, z1 = -0.345, 0.345
    y0, y1 = 0.125, 1.755
    fx = -0.336
    # Viewer at -X looking +X toward machine: left is -Z (North), right is +Z (South)
    g.quad([(fx, y0, z0), (fx, y0, z1), (fx, y1, z1), (fx, y1, z0)],
           'M_SaroV2_VendingFront', [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)])

    # 3D physical bezels framing the marquee, display window & PUSH flap on -X face
    g.box('M_SaroV2_BrushedSteel', (-0.340, 1.67, 0.0), (0.014, 0.016, 0.71), bevel=0.002)
    g.box('M_SaroV2_BrushedSteel', (-0.340, 1.46, 0.0), (0.014, 0.016, 0.71), bevel=0.002)
    g.box('M_SaroV2_DarkSteel', (-0.341, 0.42, -0.075), (0.016, 0.16, 0.45), bevel=0.003)  # lower retrieval flap bump

    # 5. North (-Z) & South (+Z) side trim strips, cooling louver bank & power cord
    for sz in (-1, 1):
        g.box('M_SaroV2_BrushedSteel', (0.0, 1.47, sz * 0.362), (0.64, 0.022, 0.012), bevel=0.002)
    g.box('M_SaroV2_DarkSteel', (0.04, 0.42, -0.362), (0.32, 0.24, 0.012), bevel=0.003)
    for k in range(6):
        g.box('M_SaroV2_BrushedSteel', (0.04, 0.34 + k * 0.032, -0.368), (0.26, 0.010, 0.008), bevel=0.001)
    g.tube('M_SaroV2_RubberBase', [(0.34, 0.18, -0.20), (0.35, 0.10, -0.26), (0.355, 0.22, -0.32)], 0.008, 6)

    ob, tris = G.build(g, 'SM_SaroV2_VendingMachine', MAT_DEFS, {
        'M_SaroV2_Walnut': 0.8,
        'M_SaroV2_DarkSteel': 1.0,
        'M_SaroV2_BrushedSteel': 1.0,
        'M_SaroV2_RubberBase': 1.0,
    })
    exported_tris = G.export_fbx(ob, EXPORT_DIR / 'SM_SaroV2_VendingMachine.fbx')
    print(f'SM_SaroV2_VendingMachine exported: {exported_tris} tris')
    G.render_qa('vending', [
        ('west_front', (-2.2, 1.15, -0.4), (0.0, 0.95, 0.0)),
        ('corridor_angle', (-2.6, 1.35, -1.1), (0.0, 0.95, 0.0)),
    ], lens=30.0)


def build_corridor_detail():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    g = G.Geo()
    # World-origin in annex.interior (Three metres), NoCollision

    # 1. Clean acoustic ceiling access hatch closing the legacy crooked-tile gap (X -2.02..-1.12, Z 5.53..6.32)
    g.box('M_SaroV2_AcousticTile', (-1.57, 2.782, 5.925), (0.88, 0.022, 0.77), bevel=0.001)
    g.box('M_SaroV2_CreamTrim', (-1.80, 2.767, 5.925), (0.024, 0.010, 0.78), bevel=0.001)
    g.box('M_SaroV2_CreamTrim', (-1.20, 2.767, 5.925), (0.024, 0.010, 0.78), bevel=0.001)
    g.box('M_SaroV2_CreamTrim', (-1.57, 2.768, 6.00), (0.90, 0.010, 0.024), bevel=0.001)
    # Flush brushed-steel ceiling access hatch neatly centered inside panel (-1.50, 5.72) with off-white steel door
    g.box('M_SaroV2_BrushedSteel', (-1.50, 2.764, 5.50), (0.468, 0.014, 0.026), bevel=0.002)
    g.box('M_SaroV2_BrushedSteel', (-1.50, 2.764, 5.94), (0.468, 0.014, 0.026), bevel=0.002)
    g.box('M_SaroV2_BrushedSteel', (-1.72, 2.764, 5.72), (0.026, 0.014, 0.412), bevel=0.002)
    g.box('M_SaroV2_BrushedSteel', (-1.28, 2.764, 5.72), (0.026, 0.014, 0.412), bevel=0.002)
    g.box('M_SaroV2_CreamTrim', (-1.50, 2.765, 5.72), (0.410, 0.010, 0.410), bevel=0.001)

    # 2. Overhead galvanized EMT conduit run & junction boxes along corridor north & south upper walls
    g.tube('M_SaroV2_BrushedSteel', [(-5.85, 2.65, 4.86), (1.85, 2.65, 4.86)], 0.011, 6)
    for jx in (-4.4, -2.4, -0.35, 1.55):
        g.box('M_SaroV2_BrushedSteel', (jx, 2.65, 4.86), (0.10, 0.10, 0.042), bevel=0.003)

    # 3. Heavy steel kickplates & closer hardware on corridor doors (Control X=-2.4, Records X=-3.9, Restroom X=1.98)
    # Keep strictly on wall surrounds / trim edge, clear of swinging door leaves
    g.box('M_SaroV2_BrushedSteel', (-2.04, 2.12, 4.86), (0.22, 0.044, 0.048), bevel=0.004)  # Control closer box on frame (clear of 2.072m leaf)
    g.box('M_SaroV2_BrushedSteel', (-4.24, 2.07, 6.55), (0.22, 0.052, 0.048), bevel=0.004)  # Records closer box
    g.box('M_SaroV2_BrushedSteel', (1.94, 2.07, 5.38), (0.048, 0.052, 0.22), bevel=0.004)   # Restroom closer box

    # 4. Wall thermostat + fire alarm strobe/pull station box near West Fire Exit (-5.88, Z=5.06)
    g.box('M_SaroV2_DarkSteel', (-5.96, 1.38, 5.04), (0.036, 0.15, 0.11), bevel=0.004)
    g.box('M_SaroV2_CreamTrim', (-1.25, 1.46, 6.57), (0.085, 0.125, 0.025), bevel=0.003)  # Thermostat box west of passing bay

    ob, tris = G.build(g, 'SM_SaroV2_CorridorDetail', MAT_DEFS, {
        'M_SaroV2_AcousticTile': 1.2,
        'M_SaroV2_CreamTrim': 1.0,
        'M_SaroV2_BrushedSteel': 1.0,
        'M_SaroV2_DarkSteel': 1.0,
    })
    exported_tris = G.export_fbx(ob, EXPORT_DIR / 'SM_SaroV2_CorridorDetail.fbx')
    print(f'SM_SaroV2_CorridorDetail exported: {exported_tris} tris')
    # Render composite corridor view with vending machine imported
    bpy.ops.import_scene.fbx(filepath=str(EXPORT_DIR / 'SM_SaroV2_VendingMachine.fbx'))
    ven = bpy.data.objects.get('SM_SaroV2_VendingMachine')
    if ven:
        ven.location = (1.35, -6.55, 0.0)
    G.render_qa('corridor_composite', [
        ('west_down_hall', (-5.2, 1.55, 5.7), (1.9, 1.35, 5.7)),
        ('ceiling_hatch', (-3.2, 1.65, 5.7), (-1.57, 2.75, 5.90)),
    ], lens=24.0)


if __name__ == '__main__':
    build_vending_machine()
    build_corridor_detail()
