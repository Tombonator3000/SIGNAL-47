"""Build and PBR-bake D324 hero counter props and architectural shell extras in Blender 5.2.2.

Usage (via q.py):
  python3 build_counter_extras.py --textures <OUT_DIR>
  python3 ~/.claude/skills/signal47-nattskift/scripts/q.py blender -b --factory-startup -P build_counter_extras.py -- <OUT_DIR> <PREVIEW_PNG>
"""
import math
import os
import sys
from pathlib import Path

import numpy as np

TEX_ONLY = "--textures" in sys.argv
if TEX_ONLY:
    from PIL import Image, ImageDraw, ImageFilter, ImageFont
else:
    import bmesh
    import bpy
    from mathutils import Matrix, Vector

ARGS = [a for a in (sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]) if a != "--textures"]
OUT_DIR = Path(ARGS[0] if len(ARGS) >= 1 else os.path.expanduser("~/scratch-bm/d324-codex/counter_extras/out")).resolve()
PREVIEW_PNG = Path(ARGS[1] if len(ARGS) >= 2 else os.path.expanduser("~/scratch-bm/d324-codex/preview_d324_props.png")).resolve()
OUT_DIR.mkdir(parents=True, exist_ok=True)
PREVIEW_PNG.parent.mkdir(parents=True, exist_ok=True)

# Exact station pivot in Three-world metres (town_origin + (8000, 0, 0))
PIVOT_X, PIVOT_Y, PIVOT_Z = 7983.344057464599, 3.9399999991059302, 2064.9074993133545


def to_blender_station(x3, y3_up, z3):
    """Three-world metres -> Station local Blender coords (X=East, Y=-Z, Z=Up)."""
    return Vector((x3 - PIVOT_X, PIVOT_Z - z3, y3_up - PIVOT_Y))


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def get_font(size, bold=True):
    paths = [
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf" if bold else "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
    ]
    for p in paths:
        if os.path.exists(p):
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()


def normal_from_height(h_arr, strength=2.5):
    """Compute OpenGL (+Y) and DirectX (-Y) uint8 normal RGB arrays from scalar height map."""
    dy, dx = np.gradient(h_arr.astype(np.float32))
    nx = -dx * strength
    ny_gl = dy * strength
    nz = np.ones_like(nx)
    norm = np.sqrt(nx * nx + ny_gl * ny_gl + nz * nz) + 1e-8
    nx /= norm
    ny_gl /= norm
    nz /= norm
    gl = np.stack([(nx * 0.5 + 0.5), (ny_gl * 0.5 + 0.5), (nz * 0.5 + 0.5)], axis=-1)
    dx_n = np.stack([(nx * 0.5 + 0.5), (-ny_gl * 0.5 + 0.5), (nz * 0.5 + 0.5)], axis=-1)
    return np.clip(gl * 255.0, 0, 255).astype(np.uint8), np.clip(dx_n * 255.0, 0, 255).astype(np.uint8)


def fbm_noise(size, octaves=(8, 24, 72), seed=47):
    rng = np.random.default_rng(seed)
    acc = np.zeros((size, size), dtype=np.float32)
    w_sum = 0.0
    for idx, grid in enumerate(octaves):
        w = 0.55 ** idx
        low = rng.uniform(0.0, 1.0, (grid, grid)).astype(np.float32)
        im = Image.fromarray((low * 255.0).astype(np.uint8), mode="L").resize((size, size), Image.Resampling.BICUBIC)
        acc += (np.asarray(im, dtype=np.float32) / 255.0) * w
        w_sum += w
    return np.clip(acc / w_sum, 0.0, 1.0)


def generate_counter_extras_atlas(out_dir: Path):
    """Build 4096x4096 PBR atlas for CounterExtras matching Nano Banana 1986 refs."""
    S = 2048  # Crisp 2048x2048 per-set atlas (>500 px/m on all counter/token props; fast, clean)
    bc = np.zeros((S, S, 3), dtype=np.float32)
    r = np.full((S, S), 0.75, dtype=np.float32)
    m = np.zeros((S, S), dtype=np.float32)
    h = np.full((S, S), 0.5, dtype=np.float32)

    n_fine = fbm_noise(S, (16, 64, 192), seed=1986)
    n_med = fbm_noise(S, (6, 18, 48), seed=47)
    H = S // 2

    # --- Q1 Top-Left (y: 0..H, x: 0..H): Kraft Paper Grocery Bag ---
    kraft_base = np.array([0.55, 0.41, 0.26], dtype=np.float32)
    fibers = 0.86 + 0.24 * n_fine[:H, :H]
    creases = 0.94 + 0.08 * (n_med[:H, :H] - 0.5) * 2.0 + 0.04 * np.sin(np.linspace(0, 4 * math.pi, H)[None, :] + 5.0 * n_med[:H, :H])
    bc[:H, :H] = np.clip(kraft_base[None, None, :] * (fibers * creases)[..., None], 0.04, 0.95)
    r[:H, :H] = np.clip(0.84 + 0.12 * n_fine[:H, :H], 0.55, 0.98)
    h[:H, :H] = 0.5 + 0.14 * (n_fine[:H, :H] - 0.5) + 0.08 * (creases - 0.94)
    # Stamp "CALICHE SUPPLY - NIGHT SHIFT" in faded red ink onto Q1 center
    q1_im = Image.fromarray((bc[:H, :H] * 255).astype(np.uint8))
    draw = ImageDraw.Draw(q1_im)
    f_big = get_font(68, True)
    f_sub = get_font(34, True)
    cx = H // 2
    draw.text((cx, int(H * 0.40)), "CALICHE", fill=(142, 42, 34), font=f_big, anchor="mm")
    draw.text((cx, int(H * 0.49)), "SUPPLY", fill=(142, 42, 34), font=f_big, anchor="mm")
    draw.text((cx, int(H * 0.57)), "- NIGHT SHIFT -", fill=(138, 46, 38), font=f_sub, anchor="mm")
    # Blend ink faintly with fiber texture
    q1_arr = np.asarray(q1_im, dtype=np.float32) / 255.0
    bc[:H, :H] = np.clip(bc[:H, :H] * 0.28 + q1_arr * 0.72, 0.03, 0.95)

    # --- Q2 Top-Right (y: 0..H, x: H..S): Dark Polyethylene Waste Sack ---
    poly_base = np.array([0.075, 0.080, 0.085], dtype=np.float32)
    dust_mask = np.clip((n_med[:H, H:] - 0.52) * 2.2, 0.0, 0.45)
    dust_col = np.array([0.28, 0.24, 0.19], dtype=np.float32)
    fold_rip = 0.5 + 0.5 * np.sin(np.linspace(0, 26 * math.pi, H)[:, None] + 4.0 * n_med[:H, H:])
    bc[:H, H:] = poly_base * (0.85 + 0.30 * fold_rip[..., None]) * (1.0 - dust_mask[..., None]) + dust_col * dust_mask[..., None]
    r[:H, H:] = np.clip(0.32 + 0.25 * n_fine[:H, H:] + 0.35 * dust_mask, 0.22, 0.92)
    h[:H, H:] = 0.5 + 0.18 * (fold_rip - 0.5) + 0.05 * n_fine[:H, H:]

    # --- Q3 Bottom-Left (y: H..S, x: 0..H): Yellow CHECK FUEL ID Note + Red Flapper ---
    # Left 70% note, right 30% red metal pointer + tape
    nw = int(H * 0.72)
    note_base = np.array([0.82, 0.74, 0.49], dtype=np.float32)
    bc[H:, :nw] = np.clip(note_base * (0.88 + 0.18 * n_fine[H:, :nw])[..., None], 0.05, 0.95)
    r[H:, :nw] = 0.78 + 0.12 * n_fine[H:, :nw]
    h[H:, :nw] = 0.5 + 0.08 * (n_med[H:, :nw] - 0.5)
    note_im = Image.fromarray((bc[H:, :nw] * 255).astype(np.uint8))
    nd = ImageDraw.Draw(note_im)
    f_note = get_font(86, True)
    ncx = nw // 2
    # Coffee ring stain
    nd.ellipse((int(nw * 0.54), int(H * 0.62), int(nw * 0.88), int(H * 0.94)), outline=(138, 98, 56), width=9)
    nd.text((ncx, int(H * 0.28)), "CHECK", fill=(162, 38, 32), font=f_note, anchor="mm")
    nd.text((ncx, int(H * 0.48)), "FUEL", fill=(162, 38, 32), font=f_note, anchor="mm")
    nd.text((ncx, int(H * 0.68)), "ID", fill=(162, 38, 32), font=f_note, anchor="mm")
    nd.line((int(nw * 0.26), int(H * 0.79), int(nw * 0.74), int(H * 0.78)), fill=(162, 38, 32), width=12)
    # Masking tape corners at top of note swatch
    nd.polygon([(12, 58), (168, 12), (192, 52), (36, 98)], fill=(208, 194, 152))
    nd.polygon([(nw - 188, 52), (nw - 36, 12), (nw - 12, 56), (nw - 164, 96)], fill=(204, 190, 148))
    note_im = note_im.filter(ImageFilter.GaussianBlur(radius=0.6))
    bc[H:, :nw] = np.clip(np.asarray(note_im, dtype=np.float32) / 255.0 * 0.86 + bc[H:, :nw] * 0.14, 0.04, 0.95)
    # Right strip: red enameled metal pointer + brushed rivet collar
    red_enamel = np.array([0.48, 0.08, 0.07], dtype=np.float32)
    bc[H:, nw:H] = np.clip(red_enamel * (0.85 + 0.22 * n_fine[H:, nw:H])[..., None], 0.03, 0.9)
    r[H:, nw:H] = 0.36 + 0.18 * n_fine[H:, nw:H]
    m[H:, nw:H] = 0.65

    # --- Q4 Bottom-Right (y: H..S, x: H..S): Cream Formica Wheel Stand (top half) + Stamped Brass Token (bottom half) ---
    hh = H + H // 2
    # Formica fine speckled cream stand + dark trim
    n_speck = fbm_noise(S, (48, 128, 256), seed=303)
    formica = np.array([0.75, 0.72, 0.64], dtype=np.float32)
    specks = (n_speck[H:hh, H:] > 0.76).astype(np.float32) * 0.14
    bc[H:hh, H:] = np.clip(formica * (0.94 + 0.08 * n_fine[H:hh, H:])[..., None] - specks[..., None], 0.05, 0.92)
    r[H:hh, H:] = 0.44 + 0.16 * n_fine[H:hh, H:]
    m[H:hh, H:] = 0.08
    # Brushed steel foot rim along bottom edge of Q4 top strip
    rim_y = H + int(H * 0.40)
    bc[rim_y:hh, H:] = np.array([0.46, 0.47, 0.48]) * (0.9 + 0.15 * n_fine[rim_y:hh, H:])[..., None]
    r[rim_y:hh, H:] = 0.34
    m[rim_y:hh, H:] = 0.88

    # Brass Trade Token (y: hh..S, x: H..S)
    brass = np.array([0.70, 0.54, 0.22], dtype=np.float32)
    bc[hh:, H:] = np.clip(brass * (0.82 + 0.26 * n_fine[hh:, H:])[..., None], 0.05, 0.95)
    r[hh:, H:] = 0.28 + 0.16 * n_fine[hh:, H:]
    m[hh:, H:] = 0.94
    tok_h, tok_w = S - hh, S - H
    tok_im = Image.new("L", (tok_w, tok_h), 128)
    td = ImageDraw.Draw(tok_im)
    tcx, tcy = tok_w // 2, tok_h // 2
    rad = min(tok_w, tok_h) // 2 - 28
    td.ellipse((tcx - rad, tcy - rad, tcx + rad, tcy + rad), outline=235, width=22)
    td.ellipse((tcx - rad + 26, tcy - rad + 26, tcx + rad - 26, tcy + rad - 26), outline=200, width=8)
    f_tok = get_font(42, True)
    td.text((tcx, tcy - 86), "1 TRADE TOKEN", fill=225, font=f_tok, anchor="mm")
    td.text((tcx, tcy + 88), "CALICHE NM 1986", fill=225, font=f_tok, anchor="mm")
    # Stylized pump silhouette center
    td.rectangle((tcx - 28, tcy - 44, tcx + 28, tcy + 46), fill=220)
    td.rectangle((tcx - 16, tcy - 32, tcx + 16, tcy - 4), fill=110)
    relief = (np.asarray(tok_im, dtype=np.float32) / 255.0) - 0.5
    h[hh:, H:] = 0.5 + 0.45 * relief
    bc[hh:, H:] = np.clip(bc[hh:, H:] * (0.88 + 0.35 * relief[..., None]), 0.04, 0.95)

    n_gl, n_dx = normal_from_height(h, strength=3.0)
    for suffix, arr in [("BC", (np.clip(bc, 0, 1) * 255).astype(np.uint8)), ("N", n_gl), ("N_DX", n_dx)]:
        Image.fromarray(arr, mode="RGB").save(out_dir / f"T_CalicheLift_CounterExtras_{suffix}.png")
    for suffix, arr in [("R", (np.clip(r, 0, 1) * 255).astype(np.uint8)), ("M", (np.clip(m, 0, 1) * 255).astype(np.uint8))]:
        Image.fromarray(arr, mode="L").save(out_dir / f"T_CalicheLift_CounterExtras_{suffix}.png")
    return out_dir / "T_CalicheLift_CounterExtras_BC.png"


def generate_shell_extras_atlas(out_dir: Path):
    """Build 1024x1024 PBR atlas for ShellExtras (Aluminum T-bars, Dark Cove Plinth, Louvered HVAC Vents, Steel Junction Box)."""
    S = 1024
    n_fine = fbm_noise(S, (12, 48, 128), seed=86)
    n_med = fbm_noise(S, (6, 16, 36), seed=1986)
    bc = np.zeros((S, S, 3), dtype=np.float32)
    r = np.full((S, S), 0.5, dtype=np.float32)
    m = np.zeros((S, S), dtype=np.float32)
    h = 0.5 + 0.08 * (n_fine - 0.5)
    H = S // 2

    # Top-left (Blender V 0.5..1.0, U 0.0..0.5): Brushed Anodized Aluminum (T-bars)
    alu = np.array([0.52, 0.54, 0.55], dtype=np.float32)
    streak = np.repeat(fbm_noise(S // 2, (16, 48), seed=12)[:, :1], H, axis=1)
    bc[:H, :H] = alu * (0.88 + 0.22 * streak[..., None])
    r[:H, :H] = 0.32 + 0.14 * n_fine[:H, :H]
    m[:H, :H] = 0.88

    # Top-right (Blender V 0.5..1.0, U 0.5..1.0): Dark charcoal-brown vinyl cove baseboard plinth
    cove = np.array([0.075, 0.068, 0.062], dtype=np.float32)
    bc[:H, H:] = cove * (0.85 + 0.25 * n_fine[:H, H:])[..., None]
    r[:H, H:] = 0.58 + 0.15 * n_fine[:H, H:]
    m[:H, H:] = 0.0

    # Bottom-left (Blender V 0.0..0.5, U 0.0..0.5): Recessed Louvered HVAC Ceiling Grille (cream-grey painted aluminum + dark plenum cavities)
    vent_paint = np.array([0.58, 0.56, 0.51], dtype=np.float32)
    bc[H:, :H] = vent_paint * (0.88 + 0.18 * n_fine[H:, :H])[..., None]
    r[H:, :H] = 0.44 + 0.16 * n_fine[H:, :H]
    m[H:, :H] = 0.38
    # Horizontal louver slats inside inner cavity + dust streaking
    yy = np.linspace(0.0, 1.0, H)[:, None]
    xx = np.linspace(0.0, 1.0, H)[None, :]
    in_cavity = (xx > 0.10) & (xx < 0.90) & (yy > 0.10) & (yy < 0.90)
    slat_wave = np.broadcast_to(0.5 + 0.5 * np.sin((yy - 0.10) * 14.0 * 2.0 * math.pi), (H, H))
    dark_slot = np.clip((0.28 + 0.72 * slat_wave) * (0.82 + 0.20 * n_med[H:, :H]), 0.08, 1.0)
    bc[H:, :H][in_cavity] *= dark_slot[in_cavity][..., None]
    h[H:, :H][in_cavity] = 0.30 + 0.40 * slat_wave[in_cavity]
    r[H:, :H][in_cavity] = np.clip(0.82 - 0.35 * slat_wave[in_cavity], 0.35, 0.95)

    # Bottom-right (Blender V 0.0..0.5, U 0.5..1.0): 1986 Institutional Painted Grey Steel Junction Box (lower V 0.0..0.25) & Plain Steel Conduit (upper V 0.25..0.5)
    jbox = np.array([0.34, 0.37, 0.36], dtype=np.float32)
    bc[H:, H:] = jbox * (0.82 + 0.24 * n_med[H:, H:] + 0.10 * n_fine[H:, H:])[..., None]
    r[H:, H:] = 0.46 + 0.22 * n_fine[H:, H:]
    m[H:, H:] = 0.55
    # Label placed on lower half of quadrant (PIL rows H + H//2 .. S -> Blender V 0.02 .. 0.24)
    jbox_im = Image.fromarray((np.clip(bc[H + H // 2:, H:], 0, 1) * 255).astype(np.uint8))
    jd = ImageDraw.Draw(jbox_im)
    jh = H // 2
    jd.rectangle((14, 14, H - 14, jh - 14), outline=(58, 63, 61), width=4)
    jd.rectangle((H // 2 - 58, jh - 80, H // 2 + 58, jh - 44), fill=(182, 136, 44), outline=(42, 34, 24), width=2)
    jd.text((H // 2, jh - 62), "120 / 240V", fill=(28, 24, 20), font=get_font(18, True), anchor="mm")
    bc[H + H // 2:, H:] = np.asarray(jbox_im, dtype=np.float32) / 255.0

    n_gl, n_dx = normal_from_height(h, strength=1.8)
    for suffix, arr in [("BC", (np.clip(bc, 0, 1) * 255).astype(np.uint8)), ("N", n_gl), ("N_DX", n_dx)]:
        Image.fromarray(arr, mode="RGB").save(out_dir / f"T_CalicheLift_ShellExtras_{suffix}.png")
    for suffix, arr in [("R", (np.clip(r, 0, 1) * 255).astype(np.uint8)), ("M", (np.clip(m, 0, 1) * 255).astype(np.uint8))]:
        Image.fromarray(arr, mode="L").save(out_dir / f"T_CalicheLift_ShellExtras_{suffix}.png")


def generate_hero_shop_atlas(out_dir: Path):
    """Build 2048x2048 PBR atlas for HeroShop: 3 counter jars, stacked 1986 soda crates, COLD POP sign, and Nov 1986 wall calendar / NO CHECKS plaque."""
    S = 2048
    H = S // 2
    n_fine = fbm_noise(S, (16, 64, 192), seed=1987)
    n_med = fbm_noise(S, (6, 20, 56), seed=86)
    bc = np.zeros((S, S, 3), dtype=np.float32)
    r = np.full((S, S), 0.55, dtype=np.float32)
    m = np.zeros((S, S), dtype=np.float32)
    h = 0.5 + 0.06 * (n_fine - 0.5)

    # --- Top-Left (y: 0..H, x: 0..H): 3 Horizontal Jar Bands (Glass Body + Ribbed Tin Lid Swatch) ---
    # Band 0: Pickled Eggs (y 0..340 -> Blender V 0.834..1.0; lid swatch y 288..340)
    rng = np.random.default_rng(198601)
    y0, y1, lid_y = 0, 340, 286
    brine = np.array([0.74, 0.58, 0.24], dtype=np.float32)
    bc[y0:lid_y, :H] = brine * (0.85 + 0.24 * n_med[y0:lid_y, :H])[..., None]
    r[y0:lid_y, :H] = 0.08 + 0.06 * n_fine[y0:lid_y, :H]
    h[y0:lid_y, :H] = 0.5 + 0.12 * n_med[y0:lid_y, :H]
    eggs_im = Image.fromarray((np.clip(bc[y0:lid_y, :H], 0, 1) * 255).astype(np.uint8))
    ed = ImageDraw.Draw(eggs_im)
    for _ in range(28):
        ex = int(rng.integers(40, H - 40))
        ey = int(rng.integers(32, (lid_y - y0) - 32))
        ew, eh = int(rng.integers(42, 68)), int(rng.integers(30, 48))
        ed.ellipse((ex - ew, ey - eh, ex + ew, ey + eh), fill=(230, 220, 184), outline=(186, 162, 108), width=2)
    for _ in range(90):
        px, py = int(rng.integers(10, H - 10)), int(rng.integers(10, (lid_y - y0) - 10))
        ed.ellipse((px - 3, py - 3, px + 3, py + 3), fill=(68, 54, 34))
    ed.rectangle((H // 2 - 140, (lid_y - y0) // 2 - 42, H // 2 + 140, (lid_y - y0) // 2 + 42), fill=(224, 214, 186), outline=(120, 36, 28), width=4)
    ed.text((H // 2, (lid_y - y0) // 2 - 14), "PICKLED EGGS", fill=(142, 32, 24), font=get_font(28, True), anchor="mm")
    ed.text((H // 2, (lid_y - y0) // 2 + 18), "25c EACH", fill=(42, 36, 30), font=get_font(22, True), anchor="mm")
    eggs_im = eggs_im.filter(ImageFilter.GaussianBlur(radius=0.8))
    bc[y0:lid_y, :H] = np.clip(np.asarray(eggs_im, dtype=np.float32) / 255.0 * 0.72 + brine * 0.28, 0.04, 0.94)
    # Subtle glass neck/base vignette + glossy vertical specular band
    vg = np.abs(np.linspace(-1.0, 1.0, lid_y - y0))[:, None] ** 2.2
    bc[y0:lid_y, :H] *= (1.0 - 0.18 * vg)[..., None]
    bc[lid_y:y1, :H] = np.array([0.64, 0.11, 0.09]) * (0.86 + 0.22 * n_fine[lid_y:y1, :H])[..., None]
    r[lid_y:y1, :H] = 0.26 + 0.12 * n_fine[lid_y:y1, :H]
    m[lid_y:y1, :H] = 0.80

    # Band 1: Smoked Jerky Sticks (y 340..680; lid swatch y 626..680)
    y0, y1, lid_y = 340, 680, 626
    bc[y0:lid_y, :H] = np.array([0.30, 0.24, 0.19]) * (0.82 + 0.26 * n_fine[y0:lid_y, :H])[..., None]
    r[y0:lid_y, :H] = 0.08 + 0.06 * n_fine[y0:lid_y, :H]
    st_im = Image.fromarray((np.clip(bc[y0:lid_y, :H], 0, 1) * 255).astype(np.uint8))
    sd = ImageDraw.Draw(st_im)
    for sx in range(28, H - 20, 26):
        c_meat = (int(rng.integers(95, 130)), int(rng.integers(42, 62)), int(rng.integers(28, 42)))
        sd.rounded_rectangle((sx - 8, 16, sx + 8, lid_y - y0 - 12), radius=5, fill=c_meat, outline=(62, 28, 20), width=1)
    sd.rectangle((H // 2 - 150, (lid_y - y0) // 2 - 48, H // 2 + 150, (lid_y - y0) // 2 + 48), fill=(216, 198, 152), outline=(88, 44, 24), width=4)
    sd.text((H // 2, (lid_y - y0) // 2 - 16), "MESA JERKY", fill=(116, 32, 22), font=get_font(28, True), anchor="mm")
    sd.text((H // 2, (lid_y - y0) // 2 + 18), "STICKS  10c", fill=(36, 28, 22), font=get_font(24, True), anchor="mm")
    bc[y0:lid_y, :H] = np.asarray(st_im, dtype=np.float32) / 255.0
    vg = np.abs(np.linspace(-1.0, 1.0, lid_y - y0))[:, None] ** 2.2
    bc[y0:lid_y, :H] *= (1.0 - 0.18 * vg)[..., None]
    bc[lid_y:y1, :H] = np.array([0.09, 0.095, 0.10]) * (0.84 + 0.24 * n_fine[lid_y:y1, :H])[..., None]
    r[lid_y:y1, :H] = 0.30 + 0.14 * n_fine[lid_y:y1, :H]
    m[lid_y:y1, :H] = 0.84

    # Band 2: Penny Gumballs (y 680..1024; lid swatch y 968..1024)
    y0, y1, lid_y = 680, H, 968
    bc[y0:lid_y, :H] = np.array([0.46, 0.44, 0.40]) * (0.88 + 0.16 * n_fine[y0:lid_y, :H])[..., None]
    r[y0:lid_y, :H] = 0.07 + 0.05 * n_fine[y0:lid_y, :H]
    gb_im = Image.fromarray((np.clip(bc[y0:lid_y, :H], 0, 1) * 255).astype(np.uint8))
    gd = ImageDraw.Draw(gb_im)
    gcols = [(192, 46, 42), (218, 182, 48), (52, 142, 74), (50, 98, 170), (222, 118, 40), (226, 220, 206)]
    for gy in range(24, lid_y - y0 - 16, 36):
        for gx in range(24, H - 16, 38):
            ox, oy = int(rng.integers(-6, 7)), int(rng.integers(-6, 7))
            col = gcols[int(rng.integers(0, len(gcols)))]
            shade = (max(col[0] - 42, 12), max(col[1] - 42, 12), max(col[2] - 42, 12))
            gd.ellipse((gx + ox - 16, gy + oy - 16, gx + ox + 16, gy + oy + 16), fill=col, outline=shade, width=1)
            gd.ellipse((gx + ox - 7, gy + oy - 8, gx + ox - 2, gy + oy - 3), fill=(246, 244, 240))
    gd.rectangle((H // 2 - 120, (lid_y - y0) // 2 - 40, H // 2 + 120, (lid_y - y0) // 2 + 40), fill=(238, 224, 176), outline=(146, 86, 24), width=4)
    gd.text((H // 2, (lid_y - y0) // 2 - 14), "PENNY CANDY", fill=(168, 42, 28), font=get_font(26, True), anchor="mm")
    gd.text((H // 2, (lid_y - y0) // 2 + 18), "5c ASSORTED", fill=(40, 34, 28), font=get_font(22, True), anchor="mm")
    bc[y0:lid_y, :H] = np.asarray(gb_im, dtype=np.float32) / 255.0
    vg = np.abs(np.linspace(-1.0, 1.0, lid_y - y0))[:, None] ** 2.2
    bc[y0:lid_y, :H] *= (1.0 - 0.18 * vg)[..., None]
    bc[lid_y:y1, :H] = np.array([0.78, 0.58, 0.14]) * (0.86 + 0.22 * n_fine[lid_y:y1, :H])[..., None]
    r[lid_y:y1, :H] = 0.28 + 0.12 * n_fine[lid_y:y1, :H]
    m[lid_y:y1, :H] = 0.78

    # --- Bottom-Left (y: H..S, x: 0..H): WallCalendar86 ("NO CHECKS" top half, "NOVEMBER 1986" calendar bottom half) ---
    hh = H + H // 2
    # NO CHECKS plaque (y: H..hh -> Blender V 0.25..0.50)
    bc[H:hh, :H] = np.array([0.84, 0.80, 0.71]) * (0.90 + 0.14 * n_fine[H:hh, :H])[..., None]
    r[H:hh, :H] = 0.36 + 0.14 * n_fine[H:hh, :H]
    nc_im = Image.fromarray((np.clip(bc[H:hh, :H], 0, 1) * 255).astype(np.uint8))
    ncd = ImageDraw.Draw(nc_im)
    ncd.rectangle((28, 28, H - 28, (H // 2) - 28), outline=(156, 36, 30), width=12)
    ncd.text((H // 2, int(H * 0.19)), "NO CHECKS", fill=(156, 34, 28), font=get_font(104, True), anchor="mm")
    ncd.text((H // 2, int(H * 0.35)), "THANK YOU", fill=(44, 40, 38), font=get_font(56, True), anchor="mm")
    bc[H:hh, :H] = np.asarray(nc_im, dtype=np.float32) / 255.0

    # NOVEMBER 1986 Calendar (y: hh..S -> Blender V 0.00..0.25)
    bc[hh:, :H] = np.array([0.86, 0.82, 0.73]) * (0.92 + 0.12 * n_fine[hh:, :H])[..., None]
    r[hh:, :H] = 0.76 + 0.10 * n_fine[hh:, :H]
    cal_im = Image.fromarray((np.clip(bc[hh:, :H], 0, 1) * 255).astype(np.uint8))
    cd = ImageDraw.Draw(cal_im)
    cd.rectangle((24, 24, H - 24, 152), fill=(168, 92, 46), outline=(52, 36, 24), width=4)
    cd.text((H // 2, 74), "CALICHE SUPPLY", fill=(242, 232, 206), font=get_font(42, True), anchor="mm")
    cd.text((H // 2, 126), "NOVEMBER 1986", fill=(250, 212, 132), font=get_font(34, True), anchor="mm")
    gx0, gy0, gw, gh = 64, 174, (H - 128) // 7, 56
    for row in range(5):
        for col in range(7):
            day = row * 7 + col - 4
            x_a, y_a = gx0 + col * gw, gy0 + row * gh
            cd.rectangle((x_a, y_a, x_a + gw, y_a + gh), outline=(110, 102, 92), width=2)
            if 1 <= day <= 30:
                cd.text((x_a + gw // 2, y_a + gh // 2), str(day), fill=(36, 34, 32), font=get_font(26, True), anchor="mm")
                if day == 14:
                    cd.ellipse((x_a + 18, y_a + 4, x_a + gw - 18, y_a + gh - 4), outline=(176, 32, 28), width=4)
    bc[hh:, :H] = np.asarray(cal_im, dtype=np.float32) / 255.0

    # --- Right Half (x: H..S): Top-Right COLD POP 79c Topper (V 0.50..1.0), Bottom-Right Soda Crates & Wood Pallet (V 0.0..0.50) ---
    bc[:H, H:] = np.array([0.88, 0.72, 0.16]) * (0.90 + 0.14 * n_fine[:H, H:])[..., None]
    r[:H, H:] = 0.70 + 0.14 * n_fine[:H, H:]
    sign_im = Image.fromarray((np.clip(bc[:H, H:], 0, 1) * 255).astype(np.uint8))
    sgd = ImageDraw.Draw(sign_im)
    sgd.rectangle((36, 36, H - 36, H - 36), outline=(168, 34, 28), width=18)
    sgd.text((H // 2, int(H * 0.28)), "COLD", fill=(168, 30, 24), font=get_font(170, True), anchor="mm")
    sgd.text((H // 2, int(H * 0.50)), "POP", fill=(168, 30, 24), font=get_font(170, True), anchor="mm")
    sgd.text((H // 2, int(H * 0.76)), "79c / 6-PK", fill=(32, 28, 24), font=get_font(104, True), anchor="mm")
    bc[:H, H:] = np.asarray(sign_im, dtype=np.float32) / 255.0

    # Bottom-right: Upper strip crate cartons (y: H..hh), lower strip weathered pine pallet (y: hh..S)
    bc[hh:, H:] = np.array([0.46, 0.34, 0.21]) * (0.78 + 0.36 * n_fine[hh:, H:])[..., None]
    r[hh:, H:] = 0.88 + 0.08 * n_fine[hh:, H:]
    h[hh:, H:] = 0.5 + 0.20 * (n_fine[hh:, H:] - 0.5)
    bc[H:hh, H:] = np.array([0.52, 0.14, 0.12]) * (0.88 + 0.18 * n_fine[H:hh, H:])[..., None]
    r[H:hh, H:] = 0.68 + 0.14 * n_fine[H:hh, H:]
    cr_im = Image.fromarray((np.clip(bc[H:hh, H:], 0, 1) * 255).astype(np.uint8))
    crd = ImageDraw.Draw(cr_im)
    brands = [
        (0, 0, (148, 32, 28), "FIZZ COLA"),
        (H // 2, 0, (194, 92, 28), "MESA ORANGE"),
        (0, H // 4, (44, 114, 52), "YUCCA LIME"),
        (H // 2, H // 4, (84, 52, 32), "CALICHE ROOT"),
    ]
    for bx0, by0, bcol, blabel in brands:
        crd.rectangle((bx0 + 6, by0 + 6, bx0 + H // 2 - 6, by0 + H // 4 - 6), fill=bcol, outline=(228, 214, 184), width=5)
        crd.text((bx0 + H // 4, by0 + H // 8), blabel, fill=(244, 236, 212), font=get_font(42, True), anchor="mm")
    bc[H:hh, H:] = np.asarray(cr_im, dtype=np.float32) / 255.0

    n_gl, n_dx = normal_from_height(h, strength=2.2)
    for suffix, arr in [("BC", (np.clip(bc, 0, 1) * 255).astype(np.uint8)), ("N", n_gl), ("N_DX", n_dx)]:
        Image.fromarray(arr, mode="RGB").save(out_dir / f"T_CalicheLift_HeroShop_{suffix}.png")
    for suffix, arr in [("R", (np.clip(r, 0, 1) * 255).astype(np.uint8)), ("M", (np.clip(m, 0, 1) * 255).astype(np.uint8))]:
        Image.fromarray(arr, mode="L").save(out_dir / f"T_CalicheLift_HeroShop_{suffix}.png")


def make_blender_material(name, tex_prefix, out_dir):
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    nt = mat.node_tree
    bsdf = nt.nodes.get("Principled BSDF")
    links = nt.links

    def tex_node(path, colorspace):
        n = nt.nodes.new("ShaderNodeTexImage")
        img = bpy.data.images.load(str(path), check_existing=True)
        img.colorspace_settings.name = colorspace
        n.image = img
        return n

    bc_n = tex_node(out_dir / f"{tex_prefix}_BC.png", "sRGB")
    r_n = tex_node(out_dir / f"{tex_prefix}_R.png", "Non-Color")
    m_n = tex_node(out_dir / f"{tex_prefix}_M.png", "Non-Color")
    n_n = tex_node(out_dir / f"{tex_prefix}_N.png", "Non-Color")
    nrm = nt.nodes.new("ShaderNodeNormalMap")
    links.new(bc_n.outputs["Color"], bsdf.inputs["Base Color"])
    links.new(r_n.outputs["Color"], bsdf.inputs["Roughness"])
    links.new(m_n.outputs["Color"], bsdf.inputs["Metallic"])
    links.new(n_n.outputs["Color"], nrm.inputs["Color"])
    links.new(nrm.outputs["Normal"], bsdf.inputs["Normal"])
    return mat


def assign_box_uv_region(mesh, u0, v0, u1, v1, flip_pos_y=False):
    """Map object faces cleanly into [u0..u1] x [v0..v1] using planar dominant-axis unwrap."""
    bm = bmesh.new()
    bm.from_mesh(mesh)
    uv = bm.loops.layers.uv.verify()
    lo = Vector([min(v.co[i] for v in bm.verts) for i in range(3)])
    hi = Vector([max(v.co[i] for v in bm.verts) for i in range(3)])
    span = Vector([max(hi[i] - lo[i], 1e-4) for i in range(3)])
    for f in bm.faces:
        ax = max(range(3), key=lambda k: abs(f.normal[k]))
        ia, ib = ((0, 2) if ax == 1 else (1, 2) if ax == 0 else (0, 1))
        for loop in f.loops:
            s = (loop.vert.co[ia] - lo[ia]) / span[ia]
            if flip_pos_y and ax == 1:
                cy = sum(v.co.y for v in f.verts) / max(len(f.verts), 1)
                if cy > 0.0:
                    s = 1.0 - s
            t = (loop.vert.co[ib] - lo[ib]) / span[ib]
            loop[uv].uv = (u0 + s * (u1 - u0), v0 + t * (v1 - v0))
    bm.to_mesh(mesh)
    bm.free()


def finalize_object(name, bm, mat, uv_rect, bottom_center=True, exact_size_m=None, smooth_angle_deg=38.0, flip_pos_y=False):
    mesh = bpy.data.meshes.new(name)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    if exact_size_m is not None or bottom_center:
        pts = np.array([v.co[:] for v in mesh.vertices])
        lo, hi = pts.min(0), pts.max(0)
        cur = hi - lo
        sx, sy, sz = (exact_size_m[i] / max(cur[i], 1e-6) for i in range(3)) if exact_size_m else (1.0, 1.0, 1.0)
        cx, cy = (lo[0] + hi[0]) * 0.5, (lo[1] + hi[1]) * 0.5
        for v in mesh.vertices:
            if bottom_center:
                v.co.x = (v.co.x - cx) * sx
                v.co.y = (v.co.y - cy) * sy
                v.co.z = (v.co.z - lo[2]) * sz
            else:
                v.co.x *= sx; v.co.y *= sy; v.co.z *= sz
    assign_box_uv_region(mesh, *uv_rect, flip_pos_y=flip_pos_y)
    mesh.materials.append(mat)
    ob = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(ob)
    bpy.ops.object.select_all(action="DESELECT")
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    if smooth_angle_deg > 0:
        bpy.ops.object.shade_auto_smooth(angle=math.radians(smooth_angle_deg))
    else:
        bpy.ops.object.shade_flat()
    return ob


def export_with_lod1(ob, out_dir: Path, lod_ratio=0.5):
    bpy.ops.object.select_all(action="DESELECT")
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    fbx = out_dir / f"{ob.name}.fbx"
    bpy.ops.export_scene.fbx(
        filepath=str(fbx), use_selection=True, object_types={"MESH"},
        apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
        axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE", use_tspace=True,
    )
    # Build clean Decimate LOD1
    mod = ob.modifiers.new("LOD1", "DECIMATE")
    mod.ratio = lod_ratio
    bpy.ops.object.modifier_apply(modifier=mod.name)
    lod_fbx = out_dir / f"{ob.name}_LOD1.fbx"
    bpy.ops.export_scene.fbx(
        filepath=str(lod_fbx), use_selection=True, object_types={"MESH"},
        apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
        axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE", use_tspace=True,
    )


def build_paper_bag(mat):
    """Gusseted kraft paper grocery bag (28 x 18 x 22 cm UE -> Blender X=0.28, Y=0.18, Z=0.22)."""
    bm = bmesh.new()
    nx, ny, nz = 12, 8, 12
    # Open hollow bag wall ring + bottom floor with thickness
    hw, hd, H = 0.14, 0.09, 0.22
    rings = []
    for iz in range(nz + 1):
        tz = iz / nz
        z = tz * H
        swell = 1.0 + 0.055 * math.sin(tz * math.pi)
        saw = 0.004 * abs(((iz % 2) * 2 - 1)) if iz == nz else 0.0
        pts = []
        # Walk perimeter loop CCW
        perim = [
            (-hw, -hd), (0.0, -hd), (hw, -hd),
            (hw * 0.86 if 0.15 < tz < 0.9 else hw, 0.0),
            (hw, hd), (0.0, hd), (-hw, hd),
            (-hw * 0.86 if 0.15 < tz < 0.9 else -hw, 0.0),
        ]
        for idx, (px, py) in enumerate(perim):
            gust = 0.014 * math.sin(idx * 1.7 + tz * 7.0) * (1.0 - 0.5 * tz)
            v = bm.verts.new((px * swell + gust * 0.15, py * swell + (0.003 * math.sin(tz * 9.0) if idx in (1, 5) else 0.0), z + (saw if idx % 2 else 0.0)))
            pts.append(v)
        rings.append(pts)
    n_p = len(rings[0])
    for iz in range(nz):
        for k in range(n_p):
            k2 = (k + 1) % n_p
            bm.faces.new((rings[iz][k], rings[iz][k2], rings[iz + 1][k2], rings[iz + 1][k]))
    bm.faces.new(list(reversed(rings[0])))
    # Inner liner lip
    bmesh.ops.solidify(bm, geom=list(bm.faces), thickness=0.003)
    return finalize_object("SM_CalicheLift_PaperBag", bm, mat, (0.02, 0.52, 0.48, 0.98), exact_size_m=(0.28, 0.18, 0.22))


def build_waste_sack(mat):
    """Tied heavy polyethylene waste sack (36 x 34 x 38 cm)."""
    bm = bmesh.new()
    segs, stacks = 36, 24
    rings = []
    for s in range(stacks + 1):
        t = s / stacks
        z = t * 0.38
        if t < 0.72:
            u = t / 0.72
            rad = 0.18 * math.sin(u * math.pi * 0.88 + 0.15) ** 0.78
        elif t < 0.83:
            u = (t - 0.72) / 0.11
            rad = 0.068 * (1.0 - 0.55 * math.sin(u * math.pi))
        else:
            u = (t - 0.83) / 0.17
            rad = 0.032 + 0.055 * (u ** 0.8)
        ring = []
        for k in range(segs):
            ang = 2.0 * math.pi * k / segs
            pleat = 1.0 + (0.12 if t > 0.65 else 0.04) * math.cos(8.0 * ang + t * 2.5)
            lump = 1.0 + (0.05 * math.sin(3.0 * ang + t * 5.0) if t < 0.65 else 0.0)
            rx = rad * pleat * lump
            ry = rx * (34.0 / 36.0)
            ring.append(bm.verts.new((rx * math.cos(ang), ry * math.sin(ang), z)))
        rings.append(ring)
    for s in range(stacks):
        for k in range(segs):
            k2 = (k + 1) % segs
            bm.faces.new((rings[s][k], rings[s][k2], rings[s + 1][k2], rings[s + 1][k]))
    bm.faces.new(list(reversed(rings[0])))
    bm.faces.new(rings[-1])
    return finalize_object("SM_CalicheLift_WasteSack", bm, mat, (0.52, 0.52, 0.98, 0.98), exact_size_m=(0.36, 0.34, 0.38), smooth_angle_deg=55.0)


def build_check_fuel_note(mat):
    """Curled yellowed paper note (34 x 2 x 26 cm UE) facing +/-Y cleanly."""
    bm = bmesh.new()
    nx, nz = 12, 10
    w, h = 0.34, 0.26
    front, back = [], []
    for iz in range(nz + 1):
        tz = iz / nz
        rf, rb = [], []
        for ix in range(nx + 1):
            tx = ix / nx
            x = (tx - 0.5) * w
            z = tz * h
            curl = 0.004 * ((1.0 - tz) ** 1.6) + 0.002 * math.sin(tx * math.pi)
            rf.append(bm.verts.new((x, curl - 0.008, z)))
            rb.append(bm.verts.new((x, curl + 0.008, z)))
        front.append(rf)
        back.append(rb)
    for iz in range(nz):
        for ix in range(nx):
            bm.faces.new((front[iz][ix], front[iz][ix + 1], front[iz + 1][ix + 1], front[iz + 1][ix]))
            bm.faces.new((back[iz][ix], back[iz + 1][ix], back[iz + 1][ix + 1], back[iz][ix + 1]))
    # Stitch outer rim cleanly
    for ix in range(nx):
        bm.faces.new((front[0][ix], back[0][ix], back[0][ix + 1], front[0][ix + 1]))
        bm.faces.new((front[nz][ix], front[nz][ix + 1], back[nz][ix + 1], back[nz][ix]))
    for iz in range(nz):
        bm.faces.new((front[iz][0], front[iz + 1][0], back[iz + 1][0], back[iz][0]))
        bm.faces.new((front[iz][nx], back[iz][nx], back[iz + 1][nx], front[iz + 1][nx]))
    return finalize_object("SM_CalicheLift_CheckFuelNote", bm, mat, (0.01, 0.02, 0.35, 0.48), exact_size_m=(0.34, 0.02, 0.26), smooth_angle_deg=25.0, flip_pos_y=True)


def build_prize_wheel_stand(mat):
    """Speckled Formica tabletop plinth + center pillar + circular wooden/cream prize wheel rim (110 x 14 x 122 cm UE)."""
    bm = bmesh.new()
    # Heavy Formica plinth base
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation((0.0, 0.0, 0.03)) @ Matrix.Diagonal((1.10, 0.14, 0.06, 1.0)))
    # Narrow central support column
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation((0.0, 0.035, 0.62)) @ Matrix.Diagonal((0.18, 0.06, 1.18, 1.0)))
    # Circular backing disc (radius 0.44m centered at z=0.70m, clear of outer frame)
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=32, radius1=0.455, radius2=0.455, depth=0.04,
                          matrix=Matrix.Translation((0.0, 0.02, 0.70)) @ Matrix.Rotation(math.radians(90.0), 4, "X"))
    # Top bracket boss for pointer at z=1.18m
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation((0.0, -0.02, 1.19)) @ Matrix.Diagonal((0.12, 0.08, 0.06, 1.0)))
    bmesh.ops.bevel(bm, geom=list(bm.edges), offset=0.004, segments=2, affect="EDGES")
    return finalize_object("SM_CalicheLift_PrizeWheelStand", bm, mat, (0.52, 0.26, 0.98, 0.48), exact_size_m=(1.10, 0.14, 1.22), smooth_angle_deg=32.0)


def build_prize_wheel_pointer(mat):
    """Riveted red metal flapper pointer (8 x 4 x 12 cm UE)."""
    bm = bmesh.new()
    # Tapered wedge pointing down
    pts_f = [(-0.04, -0.02, 0.12), (0.04, -0.02, 0.12), (0.012, -0.01, 0.0), (-0.012, -0.01, 0.0)]
    pts_b = [(-0.04, 0.02, 0.12), (0.04, 0.02, 0.12), (0.012, 0.01, 0.0), (-0.012, 0.01, 0.0)]
    vf = [bm.verts.new(p) for p in pts_f]
    vb = [bm.verts.new(p) for p in pts_b]
    bm.faces.new(vf)
    bm.faces.new(list(reversed(vb)))
    for i in range(4):
        j = (i + 1) % 4
        bm.faces.new((vf[i], vb[i], vb[j], vf[j]))
    bmesh.ops.bevel(bm, geom=list(bm.edges), offset=0.003, segments=2, affect="EDGES")
    return finalize_object("SM_CalicheLift_PrizeWheelPointer", bm, mat, (0.37, 0.02, 0.48, 0.48), exact_size_m=(0.08, 0.04, 0.12))


def build_trade_token(mat):
    """Stamped brass trade token coin (7.5 x 7.5 x 1.4 cm UE)."""
    bm = bmesh.new()
    segs = 32
    r_out, r_in, h, rec = 0.0375, 0.031, 0.014, 0.0115
    v_bot = [bm.verts.new((r_out * math.cos(2 * math.pi * k / segs), r_out * math.sin(2 * math.pi * k / segs), 0.0)) for k in range(segs)]
    v_top_o = [bm.verts.new((r_out * math.cos(2 * math.pi * k / segs), r_out * math.sin(2 * math.pi * k / segs), h)) for k in range(segs)]
    v_top_i = [bm.verts.new((r_in * math.cos(2 * math.pi * k / segs), r_in * math.sin(2 * math.pi * k / segs), h)) for k in range(segs)]
    v_rec_i = [bm.verts.new((r_in * math.cos(2 * math.pi * k / segs), r_in * math.sin(2 * math.pi * k / segs), rec)) for k in range(segs)]
    for k in range(segs):
        k2 = (k + 1) % segs
        bm.faces.new((v_bot[k], v_bot[k2], v_top_o[k2], v_top_o[k]))
        bm.faces.new((v_top_o[k], v_top_o[k2], v_top_i[k2], v_top_i[k]))
        bm.faces.new((v_top_i[k], v_top_i[k2], v_rec_i[k2], v_rec_i[k]))
    bm.faces.new(list(reversed(v_bot)))
    bm.faces.new(v_rec_i)
    return finalize_object("SM_CalicheLift_TradeToken", bm, mat, (0.52, 0.02, 0.98, 0.24), exact_size_m=(0.075, 0.075, 0.014))


def build_shell_ceiling_tbars(mat):
    """3D brushed aluminum ceiling T-bar grid in Station frame."""
    bm = bmesh.new()
    y_bar = 8.538  # Just beneath M_Ceiling (8.55 m)
    # Main runners N-S (along Z) spaced every 1.20 m from X=7973.8 to 7982.2
    for i in range(8):
        x = 7973.80 + i * 1.20
        c = to_blender_station(x, y_bar, 2071.99)
        bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c) @ Matrix.Diagonal((0.024, 11.45, 0.014, 1.0)))
    # Cross tees E-W (along X) spaced every 0.61 m
    z = 2066.80
    while z <= 2077.40:
        c = to_blender_station(7978.00, y_bar + 0.002, z)
        bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c) @ Matrix.Diagonal((9.50, 0.022, 0.011, 1.0)))
        z += 0.61
    return finalize_object("SM_CalicheLift_CeilingTBars", bm, mat, (0.02, 0.52, 0.48, 0.98), bottom_center=False)


def build_shell_plinth(mat):
    """Flush dark vinyl cove baseboard along shop perimeter walls clear of doorways."""
    bm = bmesh.new()
    y_c = 5.4455 + 0.045  # 9 cm high seated flush at floor 5.4455
    # West wall X=7973.21 (broken for door3/door4 Z=2069.82..2070.45 and Z=2075.135..2076.485)
    segs = [
        (7973.21, 7973.23, 2066.22, 2069.80),
        (7973.21, 7973.23, 2070.47, 2075.11),
        (7973.21, 7973.23, 2076.50, 2077.76),
        # South wall Z=2066.21
        (7973.22, 7982.96, 2066.21, 2066.23),
        # North wall Z=2077.76
        (7973.22, 7982.96, 2077.75, 2077.77),
        # East wall north segment X=7982.97 (clear of front door 2066.98..2067.98)
        (7982.96, 7982.98, 2066.22, 2066.96),
        (7982.96, 7982.98, 2068.00, 2070.48),
        (7982.96, 7982.98, 2075.52, 2077.76),
    ]
    for x0, x1, z0, z1 in segs:
        c = to_blender_station((x0 + x1) * 0.5, y_c, (z0 + z1) * 0.5)
        bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c) @ Matrix.Diagonal((x1 - x0, z1 - z0, 0.090, 1.0)))
    return finalize_object("SM_CalicheLift_ShopPlinth", bm, mat, (0.52, 0.52, 0.98, 0.98), bottom_center=False)


def build_shell_ceiling_vents(mat):
    """Two recessed louvered aluminum HVAC ceiling supply grilles aligned inside ceiling T-bar bays."""
    bm = bmesh.new()
    y_ceil = 8.541
    for vx, vz in [(7975.60, 2070.155), (7979.20, 2074.425)]:
        c0 = to_blender_station(vx, y_ceil, vz)
        # Perimeter trim collar (60 x 56 cm)
        for dx, dy, ox, oy in [
            (0.60, 0.045, 0.0, -0.258),
            (0.60, 0.045, 0.0,  0.258),
            (0.045, 0.56, -0.278, 0.0),
            (0.045, 0.56,  0.278, 0.0),
        ]:
            bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c0 + Vector((ox, oy, -0.006))) @ Matrix.Diagonal((dx, dy, 0.014, 1.0)))
        # Recessed ceiling plenum backing plate
        bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c0 + Vector((0.0, 0.0, 0.004))) @ Matrix.Diagonal((0.52, 0.48, 0.008, 1.0)))
        # 7 angled louver blades across cavity
        for k in range(-3, 4):
            by = k * 0.062
            bmesh.ops.create_cube(
                bm, size=1.0,
                matrix=Matrix.Translation(c0 + Vector((0.0, by, -0.007)))
                @ Matrix.Rotation(math.radians(32.0), 4, "X")
                @ Matrix.Diagonal((0.50, 0.028, 0.005, 1.0)),
            )
    return finalize_object("SM_CalicheLift_CeilingVents", bm, mat, (0.02, 0.02, 0.48, 0.48), bottom_center=False)


def build_shell_wall_junction_box(mat):
    """1986 painted grey steel electrical junction box + twin vertical EMT conduits on interior east wall beside front window."""
    bm = bmesh.new()
    # East wall inner face sits near X = 7982.75; Z = 2075.88 clears StoreFront window (2075.48) and fuseBox (2076.363).
    bx, bz = 7982.715, 2075.88
    c_box = to_blender_station(bx, 7.42, bz)
    # Main steel enclosure body (8.5 cm deep x 32 cm wide x 38 cm tall)
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c_box) @ Matrix.Diagonal((0.085, 0.32, 0.38, 1.0)))
    # Hinged front lid slightly proud facing -X (shop interior)
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c_box + Vector((-0.045, 0.0, 0.0))) @ Matrix.Diagonal((0.016, 0.335, 0.395, 1.0)))
    # Latch hasp on left edge (-Z / +Y Blender)
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c_box + Vector((-0.052, 0.165, 0.0))) @ Matrix.Diagonal((0.018, 0.028, 0.075, 1.0)))
    # Twin vertical rigid EMT conduits rising flush up into the ceiling (Y = 7.61 -> 8.54 m)
    conduit_h = 8.54 - 7.60
    conduit_mid = 7.60 + conduit_h * 0.5
    for off_z in (-0.065, 0.065):
        c_pipe = to_blender_station(bx + 0.012, conduit_mid, bz + off_z)
        bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=10, radius1=0.014, radius2=0.014, depth=conduit_h,
                              matrix=Matrix.Translation(c_pipe))
    # Wall saddle clamps binding conduits at Y = 7.95 & 8.32
    for cy in (7.95, 8.32):
        c_clamp = to_blender_station(bx + 0.014, cy, bz)
        bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c_clamp) @ Matrix.Diagonal((0.022, 0.21, 0.024, 1.0)))
    ob = finalize_object("SM_CalicheLift_WallJunctionBox", bm, mat, (0.52, 0.28, 0.98, 0.48), bottom_center=False)
    # Remap lower box/lid faces (Blender Z <= 3.70, i.e. world Y <= 7.64 m) unmirrored onto labelled lower half [0.52..0.98] x [0.02..0.24]
    bm2 = bmesh.new()
    bm2.from_mesh(ob.data)
    uv = bm2.loops.layers.uv.verify()
    z_split = to_blender_station(bx, 7.625, bz).z
    box_faces = [f for f in bm2.faces if all(v.co.z <= z_split for v in f.verts)]
    if box_faces:
        lo_y = min(v.co.y for f in box_faces for v in f.verts)
        hi_y = max(v.co.y for f in box_faces for v in f.verts)
        lo_z = min(v.co.z for f in box_faces for v in f.verts)
        hi_z = max(v.co.z for f in box_faces for v in f.verts)
        lo_x = min(v.co.x for f in box_faces for v in f.verts)
        hi_x = max(v.co.x for f in box_faces for v in f.verts)
        for f in box_faces:
            ax = max(range(3), key=lambda k: abs(f.normal[k]))
            for loop in f.loops:
                if ax == 0:
                    s = (loop.vert.co.y - lo_y) / max(hi_y - lo_y, 1e-4)
                    if f.normal.x < 0.0:
                        s = 1.0 - s  # Read left-to-right when facing East (-X wall face)
                    t = (loop.vert.co.z - lo_z) / max(hi_z - lo_z, 1e-4)
                elif ax == 1:
                    s = (loop.vert.co.x - lo_x) / max(hi_x - lo_x, 1e-4)
                    t = (loop.vert.co.z - lo_z) / max(hi_z - lo_z, 1e-4)
                else:
                    s = (loop.vert.co.x - lo_x) / max(hi_x - lo_x, 1e-4)
                    t = (loop.vert.co.y - lo_y) / max(hi_y - lo_y, 1e-4)
                loop[uv].uv = (0.52 + s * 0.46, 0.02 + t * 0.22)
        bm2.to_mesh(ob.data)
    bm2.free()
    return ob


def build_hero_counter_jar(name, mat, body_v0, body_v1, lid_v0, lid_v1):
    """32-segment beveled 1986 glass counter jar with ribbed tin screw lid & top knob (20 x 20 x 32 cm UE)."""
    bm = bmesh.new()
    segs = 32
    # Smooth glass jar profile (x,y in meters around 0, z from 0 to 0.285m)
    rings_spec = [
        (0.088, 0.000),
        (0.100, 0.012),
        (0.100, 0.215),
        (0.090, 0.240),
        (0.072, 0.252),
        (0.072, 0.278),
    ]
    ring_verts = []
    for rad, z in rings_spec:
        rv = [bm.verts.new((rad * math.cos(2 * math.pi * k / segs), rad * math.sin(2 * math.pi * k / segs), z)) for k in range(segs)]
        ring_verts.append(rv)
    for ir in range(len(ring_verts) - 1):
        r_a, r_b = ring_verts[ir], ring_verts[ir + 1]
        for k in range(segs):
            k2 = (k + 1) % segs
            bm.faces.new((r_a[k], r_a[k2], r_b[k2], r_b[k]))
    bm.faces.new(list(reversed(ring_verts[0])))
    bm.faces.new(ring_verts[-1])
    # Separate metal screw lid + knob so UV maps cleanly to lid swatch (Z > 0.274)
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=32, radius1=0.078, radius2=0.076, depth=0.026,
                          matrix=Matrix.Translation((0.0, 0.0, 0.289)))
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=16, radius1=0.024, radius2=0.020, depth=0.020,
                          matrix=Matrix.Translation((0.0, 0.0, 0.310)))
    ob = finalize_object(name, bm, mat, (0.02, body_v0, 0.48, body_v1), exact_size_m=(0.20, 0.20, 0.32), smooth_angle_deg=42.0)
    # Cylindrical wrap around Z centered so -X (angle pi, shop floor side) shows unmirrored front label at U=0.25
    bm2 = bmesh.new()
    bm2.from_mesh(ob.data)
    uv = bm2.loops.layers.uv.verify()
    for f in bm2.faces:
        fz = sum(v.co.z for v in f.verts) / max(len(f.verts), 1)
        if fz >= 0.275:
            for loop in f.loops:
                u = 0.04 + ((loop.vert.co.x + 0.08) / 0.16) * 0.42
                v = lid_v0 + ((loop.vert.co.z - 0.275) / 0.045) * (lid_v1 - lid_v0)
                loop[uv].uv = (min(max(u, 0.02), 0.48), min(max(v, lid_v0), lid_v1))
        else:
            angs = []
            for loop in f.loops:
                ang = math.atan2(-loop.vert.co.y, -loop.vert.co.x)  # 0 at -X (front facing shop)
                angs.append((ang, loop))
            # Unwrap seam neatly along +X (behind counter)
            base_a = angs[0][0]
            for ang, loop in angs:
                if ang - base_a > math.pi:
                    ang -= 2 * math.pi
                elif base_a - ang > math.pi:
                    ang += 2 * math.pi
                s = min(max(0.5 + ang / (2.0 * math.pi), 0.0), 1.0)
                t = min(max(loop.vert.co.z / 0.278, 0.0), 1.0)
                loop[uv].uv = (0.02 + s * 0.46, body_v0 + t * (body_v1 - body_v0))
    bm2.to_mesh(ob.data)
    bm2.free()
    return ob


def build_hero_soda_crate_stack(mat):
    """Weathered wooden shipping pallet + stacked 1986 soda crates + COLD POP 79c topper display (48 x 48 x 86 cm UE)."""
    bm = bmesh.new()
    uv = bm.loops.layers.uv.verify()

    def map_box(faces, u0, v0, u1, v1, front_axis=1):
        pts = [v.co for f in faces for v in f.verts]
        lo = [min(p[i] for p in pts) for i in range(3)]
        hi = [max(p[i] for p in pts) for i in range(3)]
        sp = [max(hi[i] - lo[i], 1e-4) for i in range(3)]
        for f in faces:
            ax = max(range(3), key=lambda k: abs(f.normal[k]))
            ia, ib = ((0, 2) if ax == 1 else (1, 2) if ax == 0 else (0, 1))
            for loop in f.loops:
                s = (loop.vert.co[ia] - lo[ia]) / sp[ia]
                if ax == front_axis and f.normal[ax] > 0:
                    s = 1.0 - s
                t = (loop.vert.co[ib] - lo[ib]) / sp[ib]
                loop[uv].uv = (u0 + s * (u1 - u0), v0 + t * (v1 - v0))

    # Pallet runners & deck slats (Z = 0 .. 0.08m) -> weathered pine swatch [0.52..0.98] x [0.02..0.22]
    pallet_faces = []
    for y in (-0.19, 0.0, 0.19):
        ret = bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation((0.0, y, 0.032)) @ Matrix.Diagonal((0.48, 0.055, 0.064, 1.0)))
        pallet_faces.extend({f for v in ret["verts"] for f in v.link_faces})
    for x in (-0.18, -0.06, 0.06, 0.18):
        ret = bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation((x, 0.0, 0.072)) @ Matrix.Diagonal((0.085, 0.48, 0.016, 1.0)))
        pallet_faces.extend({f for v in ret["verts"] for f in v.link_faces})
    map_box(pallet_faces, 0.52, 0.02, 0.98, 0.22)

    # 3 stacked interlocking layers of 2x2 six-pack cartons; each whole carton gets one crisp brand rectangle
    brand_uvs = [
        (0.505, 0.378, 0.745, 0.495),  # FIZZ COLA
        (0.755, 0.378, 0.995, 0.495),  # MESA ORANGE
        (0.505, 0.255, 0.745, 0.372),  # YUCCA LIME
        (0.755, 0.255, 0.995, 0.372),  # CALICHE ROOT
    ]
    for layer in range(3):
        zc = 0.08 + layer * 0.16 + 0.078
        yaw = 0.0 if layer % 2 == 0 else math.radians(90.0)
        for ix_i, ix in enumerate((-0.11, 0.11)):
            for iy_i, iy in enumerate((-0.11, 0.11)):
                c = Matrix.Rotation(yaw, 4, "Z") @ Vector((ix, iy, zc))
                ret = bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c) @ Matrix.Rotation(yaw, 4, "Z") @ Matrix.Diagonal((0.205, 0.205, 0.154, 1.0)))
                cfaces = list({f for v in ret["verts"] for f in v.link_faces})
                bu0, bv0, bu1, bv1 = brand_uvs[(layer + ix_i + iy_i * 2) % 4]
                map_box(cfaces, bu0, bv0, bu1, bv1)

    # Vertical post + prominent 45-deg seated "COLD POP 79c" topper sign facing +X / -Y (aisle & doorway)
    rot_sign = Matrix.Rotation(math.radians(-45.0), 4, "Z")
    ret_post = bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation((0.0, 0.0, 0.61)) @ rot_sign @ Matrix.Diagonal((0.020, 0.028, 0.13, 1.0)))
    map_box(list({f for v in ret_post["verts"] for f in v.link_faces}), 0.52, 0.02, 0.98, 0.22)

    ret_sign = bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation((0.0, 0.0, 0.76)) @ rot_sign @ Matrix.Diagonal((0.024, 0.36, 0.20, 1.0)))
    sign_faces = list({f for v in ret_sign["verts"] for f in v.link_faces})
    # Transform topper sign loops cleanly into sign-local right/up axes so BOTH faces read left-to-right!
    inv_sign = rot_sign.inverted()
    for f in sign_faces:
        n_loc = (inv_sign.to_3x3() @ f.normal)
        for loop in f.loops:
            p_loc = inv_sign @ (loop.vert.co - Vector((0.0, 0.0, 0.76)))
            if abs(n_loc.x) > 0.5:
                s = (p_loc.y + 0.18) / 0.36
                if n_loc.x < 0:
                    s = 1.0 - s  # Read unmirrored from BOTH -X/+Y and +X/-Y
                t = (p_loc.z + 0.10) / 0.20
            else:
                s = (p_loc.x + 0.012) / 0.024
                t = (p_loc.z + 0.10) / 0.20
            loop[uv].uv = (0.51 + min(max(s, 0.0), 1.0) * 0.48, 0.51 + min(max(t, 0.0), 1.0) * 0.48)

    # Wrap in finalize-compatible object without overwriting our custom per-carton/sign UVs
    mesh = bpy.data.meshes.new("SM_CalicheLift_SodaCrateStack")
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    pts = np.array([v.co[:] for v in mesh.vertices])
    lo, hi = pts.min(0), pts.max(0)
    cur = hi - lo
    sx, sy, sz = (0.48 / cur[0], 0.48 / cur[1], 0.86 / cur[2])
    cx, cy = (lo[0] + hi[0]) * 0.5, (lo[1] + hi[1]) * 0.5
    for v in mesh.vertices:
        v.co.x = (v.co.x - cx) * sx
        v.co.y = (v.co.y - cy) * sy
        v.co.z = (v.co.z - lo[2]) * sz
    mesh.materials.append(mat)
    ob = bpy.data.objects.new("SM_CalicheLift_SodaCrateStack", mesh)
    bpy.context.collection.objects.link(ob)
    bpy.ops.object.select_all(action="DESELECT")
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.object.shade_auto_smooth(angle=math.radians(25.0))
    return ob


def build_hero_wall_calendar86(mat):
    """Mounted NOVEMBER 1986 wall calendar + NO CHECKS enamel plaque on North walnut wall in Station frame."""
    bm = bmesh.new()
    # Mounted flush on North wall (Z=2077.768, 3 mm in front of IZ1=2077.771), left of CigPriceBoard (X>=7981.02) and right of PrizeWheel (X<=7979.75)
    c_nc = to_blender_station(7980.18, 7.96, 2077.764)
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c_nc) @ Matrix.Diagonal((0.36, 0.014, 0.28, 1.0)))
    c_cal = to_blender_station(7980.66, 7.96, 2077.764)
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c_cal) @ Matrix.Diagonal((0.34, 0.014, 0.42, 1.0)))
    ob = finalize_object("SM_CalicheLift_WallCalendar86", bm, mat, (0.005, 0.255, 0.495, 0.495), bottom_center=False, smooth_angle_deg=20.0)
    bm2 = bmesh.new()
    bm2.from_mesh(ob.data)
    uv = bm2.loops.layers.uv.verify()
    x_split = to_blender_station(7980.42, 7.96, 2077.764).x
    for f in bm2.faces:
        fx = sum(v.co.x for v in f.verts) / max(len(f.verts), 1)
        xs = [v.co.x for v in f.verts]
        zs = [v.co.z for v in f.verts]
        x0, x1 = min(xs), max(xs)
        z0, z1 = min(zs), max(zs)
        if fx >= x_split:
            for loop in f.loops:
                s = (loop.vert.co.x - x0) / max(x1 - x0, 1e-4)
                t = (loop.vert.co.z - z0) / max(z1 - z0, 1e-4)
                loop[uv].uv = (0.005 + s * 0.490, 0.005 + t * 0.240)
        else:
            for loop in f.loops:
                s = (loop.vert.co.x - x0) / max(x1 - x0, 1e-4)
                t = (loop.vert.co.z - z0) / max(z1 - z0, 1e-4)
                loop[uv].uv = (0.005 + s * 0.490, 0.255 + t * 0.240)
    bm2.to_mesh(ob.data)
    bm2.free()
    return ob


def render_cycles_preview(objs, preview_path: Path):
    """Arrange counter props + locked shell extras cleanly on studio sweep and render Cycles CPU QA preview."""
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 48
    scene.cycles.use_denoising = True
    scene.render.resolution_x = 1600
    scene.render.resolution_y = 900
    scene.view_settings.view_transform = "AgX"

    # Line up the 6 counter props + hero jars, soda display & wall calendar cleanly in one studio render
    poses = {
        "SM_CalicheLift_PaperBag":          (-1.05, 0.0, 0.0),
        "SM_CalicheLift_WasteSack":         (-0.68, 0.0, 0.0),
        "SM_CalicheLift_CheckFuelNote":     (-0.28, 0.0, 0.02),
        "SM_CalicheLift_JarPickledEggs":    ( 0.05, -0.05, 0.0),
        "SM_CalicheLift_JarMeatSticks":     ( 0.29, -0.05, 0.0),
        "SM_CalicheLift_JarGumballs":       ( 0.53, -0.05, 0.0),
        "SM_CalicheLift_SodaCrateStack":    ( 1.05, 0.20, 0.0),
        "SM_CalicheLift_TradeToken":        ( 0.72, -0.15, 0.0),
        "SM_CalicheLift_PrizeWheelPointer": ( 0.85, -0.15, 0.0),
        "SM_CalicheLift_PrizeWheelStand":   (-0.55, 0.95, 0.0),
    }
    for ob in objs:
        if ob.name in poses:
            ob.location = Vector(poses[ob.name])
        elif ob.name == "SM_CalicheLift_WallCalendar86":
            pts = np.array([ob.matrix_world @ v.co for v in ob.data.vertices])
            bc = Vector(((pts[:, 0].min() + pts[:, 0].max()) * 0.5, (pts[:, 1].min() + pts[:, 1].max()) * 0.5, pts[:, 2].min()))
            ob.location = Vector((0.40, 0.95, 0.45)) - bc
        else:
            ob.hide_render = True

    # Studio backdrop floor
    bpy.ops.mesh.primitive_plane_add(size=10.0, location=(0.2, 0.0, -0.001))
    bg = bpy.context.active_object
    bg_mat = bpy.data.materials.new("Backdrop")
    bg_mat.use_nodes = True
    bg_mat.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.14, 0.14, 0.14, 1.0)
    bg.data.materials.append(bg_mat)

    # Key + cool rim light
    for lname, loc, energy, col in [
        ("Key", (-1.5, -2.2, 2.5), 140.0, (1.0, 0.93, 0.84)),
        ("Fill", (2.2, -1.8, 1.6), 45.0, (0.76, 0.86, 1.0)),
    ]:
        ld = bpy.data.lights.new(lname, "AREA")
        ld.energy = energy; ld.color = col; ld.size = 1.4
        lo = bpy.data.objects.new(lname, ld)
        lo.location = Vector(loc)
        d = Vector((0.2, 0.0, 0.35)) - lo.location
        lo.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
        bpy.context.collection.objects.link(lo)

    cam_d = bpy.data.cameras.new("Cam")
    cam_d.lens = 42.0
    cam = bpy.data.objects.new("Cam", cam_d)
    cam.location = Vector((0.22, -2.55, 0.92))
    d = Vector((0.22, 0.05, 0.34)) - cam.location
    cam.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
    bpy.context.collection.objects.link(cam)
    scene.camera = cam
    scene.render.filepath = str(preview_path)
    bpy.ops.render.render(write_still=True)


def main():
    if TEX_ONLY:
        generate_counter_extras_atlas(OUT_DIR)
        generate_shell_extras_atlas(OUT_DIR)
        generate_hero_shop_atlas(OUT_DIR)
        print("TEXTURES_DONE", OUT_DIR, flush=True)
        return
    clear_scene()
    mat_c = make_blender_material("M_CalicheLift_CounterExtras", "T_CalicheLift_CounterExtras", OUT_DIR)
    mat_s = make_blender_material("M_CalicheLift_ShellExtras", "T_CalicheLift_ShellExtras", OUT_DIR)
    mat_h = make_blender_material("M_CalicheLift_HeroShop", "T_CalicheLift_HeroShop", OUT_DIR)

    objs = [
        build_paper_bag(mat_c),
        build_waste_sack(mat_c),
        build_check_fuel_note(mat_c),
        build_prize_wheel_stand(mat_c),
        build_prize_wheel_pointer(mat_c),
        build_trade_token(mat_c),
        build_shell_ceiling_tbars(mat_s),
        build_shell_plinth(mat_s),
        build_shell_ceiling_vents(mat_s),
        build_shell_wall_junction_box(mat_s),
        build_hero_counter_jar("SM_CalicheLift_JarPickledEggs", mat_h, 0.86, 0.99, 0.835, 0.858),
        build_hero_counter_jar("SM_CalicheLift_JarMeatSticks", mat_h, 0.695, 0.825, 0.669, 0.692),
        build_hero_counter_jar("SM_CalicheLift_JarGumballs", mat_h, 0.53, 0.66, 0.502, 0.526),
        build_hero_soda_crate_stack(mat_h),
        build_hero_wall_calendar86(mat_h),
    ]
    render_cycles_preview(list(objs), PREVIEW_PNG)
    print("PREVIEW_RENDERED", PREVIEW_PNG, flush=True)
    for ob in objs:
        ob.location = Vector((0.0, 0.0, 0.0))
        export_with_lod1(ob, OUT_DIR, lod_ratio=0.5)
        print("EXPORTED", ob.name, len(ob.data.polygons), "tris/polys", flush=True)


if __name__ == "__main__":
    main()
