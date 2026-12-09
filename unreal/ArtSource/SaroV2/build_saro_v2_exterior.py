"""Build & export SARO V2 exterior meshes: SM_SaroV2_MonumentSign & SM_SaroV2_ExteriorArch.

Usage:
  blender -b -t 4 -P build_saro_v2_exterior.py
"""
from pathlib import Path
import math
import sys
import bpy

ROOT = Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
import saro_v2_geo as G

EXPORT_DIR = ROOT / 'Export'
TEX_DIR = ROOT / 'textures'

MAT_DEFS = {
    'M_SaroV2_MonumentPlaque': {
        'color': (0.06, 0.14, 0.25),
        'roughness': 0.42,
        'metallic': 0.20,
        'base_color_tex': str(TEX_DIR / 'T_SaroV2_MonumentPlaque_BC.png'),
    },
    'M_SaroV2_ExtCinder': {'color': (0.28, 0.27, 0.24), 'roughness': 0.88},
    'M_SaroV2_ExtConcrete': {'color': (0.44, 0.41, 0.36), 'roughness': 0.90},
    'M_SaroV2_DarkSteel': {'color': (0.04, 0.045, 0.048), 'roughness': 0.42, 'metallic': 0.72},
    'M_SaroV2_BrushedSteel': {'color': (0.48, 0.50, 0.52), 'roughness': 0.34, 'metallic': 0.85},
    'M_SaroV2_Galv': {'color': (0.42, 0.44, 0.43), 'roughness': 0.46, 'metallic': 0.78},
    'M_SaroV2_BeaconRed': {'color': (0.35, 0.03, 0.02), 'roughness': 0.28, 'metallic': 0.1},
}


def build_monument():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    g = G.Geo()
    # Local origin (0, 0, 0) = bottom center of monument (placed at Three -7.3, -0.60, 15.5)
    # 1. Stepped concrete foundation & curb collar (within X +-0.26, Z +-1.76)
    g.box('M_SaroV2_ExtConcrete', (0.0, 0.09, 0.0), (0.50, 0.22, 3.48), bevel=0.012)
    g.box('M_SaroV2_ExtConcrete', (0.0, 0.23, 0.0), (0.44, 0.06, 3.40), bevel=0.008)

    # 2. CMU masonry body + corner pilasters
    g.box('M_SaroV2_ExtCinder', (0.0, 0.79, 0.0), (0.38, 1.06, 3.26), bevel=0.008)
    for sz in (-1, 1):
        g.box('M_SaroV2_ExtCinder', (0.0, 0.80, sz * 1.56), (0.42, 1.08, 0.18), bevel=0.008)

    # 3. Overhanging precast cap + drip ledge
    g.box('M_SaroV2_ExtConcrete', (0.0, 1.375, 0.0), (0.52, 0.09, 3.50), bevel=0.014)
    g.box('M_SaroV2_ExtConcrete', (0.0, 1.320, 0.0), (0.47, 0.025, 3.40), bevel=0.004)

    # 4. Double-sided dark steel plaque frame + crisp enamel SARO plaques (West -X & East +X)
    pw, ph = 2.46, 0.92
    cy = 0.80
    for sx in (-1, 1):
        face_x = sx * 0.194
        plaque_x = sx * 0.200
        g.hollow_frame('M_SaroV2_DarkSteel', face_x, cy, 0.0, pw, ph, 0.042, 0.032, axis='x', bevel=0.004)
        # Backing plate
        g.box('M_SaroV2_DarkSteel', (face_x, cy, 0.0), (0.010, ph + 0.01, pw + 0.01), bevel=0.001)
        # 4 hex corner anchor bolts on outer frame
        for by in (cy - ph * 0.5 - 0.02, cy + ph * 0.5 + 0.02):
            for bz in (-pw * 0.5 - 0.02, pw * 0.5 + 0.02):
                g.cyl('M_SaroV2_BrushedSteel', (face_x + sx * 0.015, by, bz), 0.010, 0.014 * sx, axis='x', sides=6)

        y0, y1 = cy - ph * 0.5, cy + ph * 0.5
        z0, z1 = -pw * 0.5, pw * 0.5
        uv = [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)]
        if sx < 0:
            # West (-X) face: viewer at -X looking +X -> left is -Z, right is +Z
            pts = [(plaque_x, y0, z0), (plaque_x, y0, z1), (plaque_x, y1, z1), (plaque_x, y1, z0)]
        else:
            # East (+X) face: viewer at +X looking -X -> left is +Z, right is -Z
            pts = [(plaque_x, y0, z1), (plaque_x, y0, z0), (plaque_x, y1, z0), (plaque_x, y1, z1)]
        g.quad(pts, 'M_SaroV2_MonumentPlaque', uv)

    ob, tris = G.build(g, 'SM_SaroV2_MonumentSign', MAT_DEFS, {
        'M_SaroV2_ExtCinder': 1.2,
        'M_SaroV2_ExtConcrete': 1.5,
        'M_SaroV2_DarkSteel': 1.0,
        'M_SaroV2_BrushedSteel': 1.0,
    })
    exported_tris = G.export_fbx(ob, EXPORT_DIR / 'SM_SaroV2_MonumentSign.fbx')
    print(f'SM_SaroV2_MonumentSign exported: {exported_tris} tris')
    G.render_qa('ext_monument', [
        ('west', (-3.2, 1.15, 2.2), (0.0, 0.78, 0.0)),
        ('east', (3.0, 1.25, -2.0), (0.0, 0.78, 0.0)),
    ], lens=32.0)


def build_exterior_arch():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    g = G.Geo()
    # World-origin in ext.group (SARO Three metres, exterior ground Y = -0.60)
    # 1. Parapet dark-steel fascia & drip flashing bands around Main Control (Y 3.55..3.66), Annex (3.15..3.25), Lab (2.96..3.05)
    # Main Control: X -6.30..6.30, Z -4.80..4.80
    for z in (-4.825, 4.825):
        g.box('M_SaroV2_DarkSteel', (0.0, 3.60, z), (12.70, 0.095, 0.036), bevel=0.004)
        g.box('M_SaroV2_Galv', (0.0, 3.53, z), (12.66, 0.025, 0.022), bevel=0.002)
    for x in (-6.325, 6.325):
        g.box('M_SaroV2_DarkSteel', (x, 3.60, 0.0), (0.036, 0.095, 9.70), bevel=0.004)
        g.box('M_SaroV2_Galv', (x, 3.53, 0.0), (0.022, 0.025, 9.66), bevel=0.002)

    # Annex: X -6.30..2.30, Z 4.80..10.80
    g.box('M_SaroV2_DarkSteel', (-2.0, 3.20, 10.825), (8.70, 0.085, 0.036), bevel=0.004)
    for x in (-6.325, 2.325):
        g.box('M_SaroV2_DarkSteel', (x, 3.20, 7.80), (0.036, 0.085, 6.10), bevel=0.004)

    # Photolab: X 12.60..19.20, Z -6.00..1.00
    for z in (-6.025, 1.025):
        g.box('M_SaroV2_DarkSteel', (15.90, 3.00, z), (6.70, 0.080, 0.036), bevel=0.004)
    for x in (12.575, 19.225):
        g.box('M_SaroV2_DarkSteel', (x, 3.00, -2.50), (0.036, 0.080, 7.10), bevel=0.004)

    # 2. Precast water-table plinth skirt along walls (Y = -0.60..-0.42, breaking around every door aperture)
    # Main Control West & North & South-East
    g.box('M_SaroV2_ExtConcrete', (-6.32, -0.51, 0.0), (0.06, 0.18, 9.68), bevel=0.008)
    g.box('M_SaroV2_ExtConcrete', (0.0, -0.51, -4.82), (12.68, 0.18, 0.06), bevel=0.008)
    g.box('M_SaroV2_ExtConcrete', (4.3, -0.51, 4.82), (4.08, 0.18, 0.06), bevel=0.008)
    # East wall skips door Z 1.05..2.15
    g.box('M_SaroV2_ExtConcrete', (6.32, -0.51, -1.87), (0.06, 0.18, 5.84), bevel=0.008)
    g.box('M_SaroV2_ExtConcrete', (6.32, -0.51, 3.50), (0.06, 0.18, 2.70), bevel=0.008)
    # Annex West wall skips Exit door Z 5.15..6.25; South & East intact
    g.box('M_SaroV2_ExtConcrete', (-6.32, -0.51, 8.55), (0.06, 0.18, 4.60), bevel=0.008)
    g.box('M_SaroV2_ExtConcrete', (-2.0, -0.51, 10.82), (8.68, 0.18, 0.06), bevel=0.008)
    g.box('M_SaroV2_ExtConcrete', (2.32, -0.51, 7.80), (0.06, 0.18, 6.08), bevel=0.008)
    # Photolab plinth skipping Lab door Z -1.75..-0.65
    g.box('M_SaroV2_ExtConcrete', (12.58, -0.51, -3.90), (0.06, 0.18, 4.30), bevel=0.008)
    g.box('M_SaroV2_ExtConcrete', (12.58, -0.51, 0.20), (0.06, 0.18, 1.70), bevel=0.008)
    g.box('M_SaroV2_ExtConcrete', (15.90, -0.51, -6.02), (6.68, 0.18, 0.06), bevel=0.008)
    g.box('M_SaroV2_ExtConcrete', (15.90, -0.51, 1.02), (6.68, 0.18, 0.06), bevel=0.008)
    g.box('M_SaroV2_ExtConcrete', (19.22, -0.51, -2.50), (0.06, 0.18, 7.08), bevel=0.008)

    # 3. Sloped steel sun-hood eyebrow + vertical mullions over Main Control north windows (clear of tray Y=2.92)
    g.box('M_SaroV2_DarkSteel', (0.0, 2.78, -4.92), (11.10, 0.04, 0.26), pitch=0.14, bevel=0.004)
    for k in range(7):
        mx = -5.4 + k * 1.8
        g.box('M_SaroV2_DarkSteel', (mx, 1.85, -4.77), (0.055, 1.84, 0.14), bevel=0.003)
    g.box('M_SaroV2_DarkSteel', (0.0, 0.90, -4.85), (11.04, 0.05, 0.14), bevel=0.004)

    # 4. Exterior wall louver grilles, electrical meter/weatherhead box & Photolab steel canopy
    # Main Control West wall (arrival view) electrical meter panel & conduit riser
    g.box('M_SaroV2_Galv', (-6.36, 1.35, -2.40), (0.14, 0.56, 0.38), bevel=0.006)
    g.box('M_SaroV2_DarkSteel', (-6.42, 1.44, -2.40), (0.04, 0.20, 0.18), bevel=0.003)
    g.cyl('M_SaroV2_Galv', (-6.35, 1.63, -2.40), 0.022, 1.92, axis='y', sides=10)
    # West wall intake louver grille
    g.box('M_SaroV2_Galv', (-6.33, 2.55, 1.85), (0.05, 0.52, 0.72), bevel=0.004)
    for i in range(6):
        g.box('M_SaroV2_DarkSteel', (-6.36, 2.35 + i * 0.08, 1.85), (0.025, 0.02, 0.64), pitch=0.0, roll=0.45)

    # Annex west louver (between entrance corner & south corner)
    g.box('M_SaroV2_Galv', (-6.33, 2.25, 8.60), (0.05, 0.44, 0.62), bevel=0.004)
    for i in range(5):
        g.box('M_SaroV2_DarkSteel', (-6.36, 2.08 + i * 0.08, 8.60), (0.025, 0.02, 0.54), roll=0.45)

    # Photolab west door rain canopy awning (X 12.05..12.60, Y 2.18..2.26, Z -1.80..-0.60)
    g.box('M_SaroV2_DarkSteel', (12.32, 2.20, -1.20), (0.58, 0.045, 1.28), roll=0.08, bevel=0.004)
    for z in (-1.75, -0.65):
        g.box('M_SaroV2_Galv', (12.42, 1.96, z), (0.36, 0.025, 0.025), roll=0.65)

    # 5. Rooftop VHF/Telemetry Mast & Insulated HVAC Ducting
    # Telemetry mast at (-4.8, 3.60, -3.2) rising to Y=5.35
    g.box('M_SaroV2_Galv', (-4.80, 3.64, -3.20), (0.36, 0.08, 0.36), bevel=0.006)
    g.cyl('M_SaroV2_Galv', (-4.80, 3.64, -3.20), 0.032, 1.68, axis='y', sides=10)
    g.box('M_SaroV2_BrushedSteel', (-4.80, 4.95, -3.20), (0.72, 0.022, 0.022), bevel=0.002)
    g.box('M_SaroV2_BrushedSteel', (-4.80, 4.70, -3.20), (0.022, 0.022, 0.54), bevel=0.002)
    g.lathe('M_SaroV2_BeaconRed', (-4.80, 5.32, -3.20), [(0.028, 0.0), (0.028, 0.045), (0.0, 0.065)], 12, 'y')
    # Insulated rectangular HVAC duct from condenser (2.5, 3.6, -1.5) north-west onto curb
    g.box('M_SaroV2_Galv', (1.15, 3.68, -1.50), (0.90, 0.38, 0.42), bevel=0.012)
    g.box('M_SaroV2_Galv', (0.72, 3.50, -1.50), (0.42, 0.28, 0.44), bevel=0.008)

    ob, tris = G.build(g, 'SM_SaroV2_ExteriorArch', MAT_DEFS, {
        'M_SaroV2_ExtConcrete': 1.4,
        'M_SaroV2_DarkSteel': 1.0,
        'M_SaroV2_Galv': 1.0,
        'M_SaroV2_BrushedSteel': 1.0,
    })
    exported_tris = G.export_fbx(ob, EXPORT_DIR / 'SM_SaroV2_ExteriorArch.fbx')
    print(f'SM_SaroV2_ExteriorArch exported: {exported_tris} tris')
    G.render_qa('ext_arch', [
        ('west_north', (-13.5, 2.2, -10.5), (0.0, 1.8, -1.0)),
        ('arrival', (-16.0, 2.3, 14.5), (-1.5, 1.6, 2.0)),
    ], lens=26.0)


if __name__ == '__main__':
    build_monument()
    build_exterior_arch()
