"""Build and PBR-bake D330 hero counter props, 2-slot glass jars, 1986 desk radio, UV decal quad & shell extras in Blender 5.2.2.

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
import bmesh
import bpy
from mathutils import Matrix, Vector

ARGS = [a for a in (sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]) if a != "--textures"]
OUT_DIR = Path(ARGS[0] if len(ARGS) >= 1 else os.path.expanduser("~/scratch-bm/d330-codex/counter_extras/out")).resolve()
PREVIEW_PNG = Path(ARGS[1] if len(ARGS) >= 2 else os.path.expanduser("~/scratch-bm/d330-codex/preview_d330_props.png")).resolve()
PREP_DIR = OUT_DIR / "_prep"
RADIO_GLTF = Path("/home/tom/Assets/signal47-free/polyhaven/vintage_radio_transceiver/vintage_radio_transceiver_2k.gltf")
OUT_DIR.mkdir(parents=True, exist_ok=True)
PREVIEW_PNG.parent.mkdir(parents=True, exist_ok=True)

PIVOT_X, PIVOT_Y, PIVOT_Z = 7983.344057464599, 3.9399999991059302, 2064.9074993133545


def to_blender_station(x3, y3_up, z3):
    return Vector((x3 - PIVOT_X, PIVOT_Z - z3, y3_up - PIVOT_Y))


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def normal_from_height(h_arr, strength=2.5):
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
    return np.clip(gl, 0.0, 1.0).astype(np.float32), np.clip(dx_n, 0.0, 1.0).astype(np.float32)


def _bilinear_upsample(grid_arr, size):
    gh, gw = grid_arr.shape
    ys = np.linspace(0.0, gh - 1.0, size, dtype=np.float32)
    xs = np.linspace(0.0, gw - 1.0, size, dtype=np.float32)
    y0 = np.floor(ys).astype(np.int32)
    x0 = np.floor(xs).astype(np.int32)
    y1 = np.minimum(y0 + 1, gh - 1)
    x1 = np.minimum(x0 + 1, gw - 1)
    wy = (ys - y0)[:, None]
    wx = (xs - x0)[None, :]
    top = grid_arr[np.ix_(y0, x0)] * (1.0 - wx) + grid_arr[np.ix_(y0, x1)] * wx
    bot = grid_arr[np.ix_(y1, x0)] * (1.0 - wx) + grid_arr[np.ix_(y1, x1)] * wx
    return top * (1.0 - wy) + bot * wy


def fbm_noise(size, octaves=(8, 24, 72), seed=47):
    rng = np.random.default_rng(seed)
    acc = np.zeros((size, size), dtype=np.float32)
    w_sum = 0.0
    for idx, grid in enumerate(octaves):
        w = 0.55 ** idx
        low = rng.uniform(0.0, 1.0, (grid, grid)).astype(np.float32)
        acc += _bilinear_upsample(low, size) * w
        w_sum += w
    return np.clip(acc / w_sum, 0.0, 1.0)


def load_prep_rgb(name):
    """Load a pre-cropped image from OUT_DIR/_prep/ top-down in float32 [H,W,3]."""
    p = PREP_DIR / name
    if not p.exists():
        raise FileNotFoundError(f"Missing prepped texture {p}; run prep_textures.py first.")
    im = bpy.data.images.load(str(p), check_existing=False)
    im.colorspace_settings.name = "Non-Color"
    w, h = im.size[0], im.size[1]
    arr = np.array(im.pixels[:], dtype=np.float32).reshape(h, w, 4)
    bpy.data.images.remove(im)
    return arr[::-1, :, :3].copy()


def save_np_png(arr_f32, path: Path, grayscale=False):
    """Save a top-down float32 [H,W] or [H,W,3] array as 8-bit PNG via bpy.data.images."""
    h, w = arr_f32.shape[:2]
    if grayscale or arr_f32.ndim == 2:
        g = np.clip(arr_f32, 0.0, 1.0)
        rgb = np.stack([g, g, g], axis=-1)
    else:
        rgb = np.clip(arr_f32[..., :3], 0.0, 1.0)
    rgba = np.empty((h, w, 4), dtype=np.float32)
    rgba[..., :3] = rgb[::-1]
    rgba[..., 3] = 1.0
    im = bpy.data.images.new(name=f"_tmp_{path.stem}", width=w, height=h, alpha=False, float_buffer=False)
    im.colorspace_settings.name = "Non-Color"
    im.pixels.foreach_set(rgba.ravel())
    im.filepath_raw = str(path)
    im.file_format = "PNG"
    im.save()
    bpy.data.images.remove(im)


def luma(rgb):
    return 0.299 * rgb[..., 0] + 0.587 * rgb[..., 1] + 0.114 * rgb[..., 2]


def generate_counter_extras_atlas(out_dir: Path):
    """2048x2048 PBR atlas for CounterExtras using real photo-generated 1986 textures."""
    S = 2048
    H = S // 2
    n_fine = fbm_noise(S, (16, 64, 192), seed=1986)
    n_med = fbm_noise(S, (6, 18, 48), seed=47)
    bc = np.zeros((S, S, 3), dtype=np.float32)
    r = np.full((S, S), 0.72, dtype=np.float32)
    m = np.zeros((S, S), dtype=np.float32)
    h = np.full((S, S), 0.5, dtype=np.float32)

    # Q1 Top-Left (y: 0..H, x: 0..H): Kraft Paper Bag with CALICHE SERVICE stamp
    bag = load_prep_rgb("bag.png")
    bc[:H, :H] = bag * (0.94 + 0.10 * n_fine[:H, :H])[..., None]
    r[:H, :H] = np.clip(0.84 + 0.12 * n_fine[:H, :H], 0.60, 0.98)
    h[:H, :H] = 0.5 + 0.16 * (luma(bag) - 0.5) + 0.08 * (n_fine[:H, :H] - 0.5)

    # Q2 Top-Right (y: 0..H, x: H..S): Creased dark charcoal polyethylene waste sack
    poly = np.array([0.058, 0.062, 0.066], dtype=np.float32)
    dust = np.clip((n_med[:H, H:] - 0.56) * 2.0, 0.0, 0.36)
    dust_col = np.array([0.24, 0.21, 0.17], dtype=np.float32)
    yy = np.linspace(0.0, 1.0, H)[:, None]
    xx = np.linspace(0.0, 1.0, H)[None, :]
    fold = (
        0.55 * np.sin(24.0 * yy + 8.0 * xx + 4.5 * n_med[:H, H:])
        + 0.45 * np.sin(36.0 * yy - 10.0 * xx + 3.0 * n_fine[:H, H:])
    )
    fold_n = 0.5 + 0.5 * fold
    bc[:H, H:] = np.clip(poly * (0.82 + 0.36 * fold_n[..., None]) * (1.0 - dust[..., None]) + dust_col * dust[..., None], 0.02, 0.9)
    r[:H, H:] = np.clip(0.24 + 0.22 * n_fine[:H, H:] + 0.38 * dust, 0.18, 0.88)
    h[:H, H:] = 0.5 + 0.26 * fold + 0.06 * (n_fine[:H, H:] - 0.5)

    # Q3 Bottom-Left (y: H..S, x: 0..H): NIGHT SHIFT FUEL LOG (0..737) + Red Enameled Pointer (737..H)
    nw = 737
    note = load_prep_rgb("fuel_note.png")
    bc[H:, :nw] = note * (0.94 + 0.10 * n_fine[H:, :nw])[..., None]
    r[H:, :nw] = np.clip(0.74 + 0.14 * n_fine[H:, :nw], 0.55, 0.95)
    h[H:, :nw] = 0.5 + 0.10 * (n_med[H:, :nw] - 0.5) + 0.06 * (luma(note) - 0.5)
    # Red metal flapper pointer
    red_enamel = np.array([0.48, 0.08, 0.07], dtype=np.float32)
    bc[H:, nw:H] = np.clip(red_enamel * (0.86 + 0.20 * n_fine[H:, nw:H])[..., None], 0.03, 0.92)
    r[H:, nw:H] = 0.34 + 0.16 * n_fine[H:, nw:H]
    m[H:, nw:H] = 0.68

    # Q4 Bottom-Right (y: H..S, x: H..S):
    # - Top-Left sub-quad (H..H+512, H..H+512): Formica speckled stand + steel rim
    # - Top-Right sub-quad (H..H+512, H+512..S): Real LUCKY SPIN 12-wedge wheel face
    # - Bottom strip (H+512..S, H..S): Stamped brass trade token
    hh = H + H // 2
    hw = H + H // 2
    n_speck = fbm_noise(S, (48, 128, 256), seed=303)
    formica = np.array([0.74, 0.70, 0.61], dtype=np.float32)
    specks = (n_speck[H:hh, H:hw] > 0.75).astype(np.float32) * 0.15
    bc[H:hh, H:hw] = np.clip(formica * (0.93 + 0.10 * n_fine[H:hh, H:hw])[..., None] - specks[..., None], 0.05, 0.92)
    r[H:hh, H:hw] = 0.42 + 0.16 * n_fine[H:hh, H:hw]
    m[H:hh, H:hw] = 0.08
    rim_y = H + int(H * 0.38)
    bc[rim_y:hh, H:hw] = np.array([0.46, 0.47, 0.48]) * (0.90 + 0.14 * n_fine[rim_y:hh, H:hw])[..., None]
    r[rim_y:hh, H:hw] = 0.32
    m[rim_y:hh, H:hw] = 0.88

    # Real LUCKY SPIN dial cropped tightly onto wheel circle box
    wheel = load_prep_rgb("wheel.png")
    bc[H:hh, hw:S] = wheel
    r[H:hh, hw:S] = np.clip(0.46 + 0.16 * n_fine[H:hh, hw:S] - 0.12 * (1.0 - luma(wheel)), 0.25, 0.78)
    m[H:hh, hw:S] = 0.06
    h[H:hh, hw:S] = 0.5 + 0.14 * (luma(wheel) - 0.5)

    # Brass Trade Token (y: hh..S, x: H..S)
    brass = np.array([0.72, 0.55, 0.22], dtype=np.float32)
    bc[hh:, H:] = np.clip(brass * (0.82 + 0.26 * n_fine[hh:, H:])[..., None], 0.05, 0.95)
    r[hh:, H:] = 0.26 + 0.16 * n_fine[hh:, H:]
    m[hh:, H:] = 0.94
    relief = luma(load_prep_rgb("token_relief.png")) - 0.5
    h[hh:, H:] = 0.5 + 0.45 * relief
    bc[hh:, H:] = np.clip(bc[hh:, H:] * (0.88 + 0.35 * relief[..., None]), 0.04, 0.95)

    n_gl, n_dx = normal_from_height(h, strength=2.8)
    for suffix, arr in [("BC", bc), ("N", n_gl), ("N_DX", n_dx)]:
        save_np_png(arr, out_dir / f"T_CalicheLift_CounterExtras_{suffix}.png", grayscale=False)
    for suffix, arr in [("R", r), ("M", m)]:
        save_np_png(arr, out_dir / f"T_CalicheLift_CounterExtras_{suffix}.png", grayscale=True)


def generate_shell_extras_atlas(out_dir: Path):
    """1024x1024 PBR atlas for ShellExtras (T-bars, cove plinth, HVAC vents, photo riveted HV junction box)."""
    S = 1024
    H = S // 2
    n_fine = fbm_noise(S, (12, 48, 128), seed=86)
    n_med = fbm_noise(S, (6, 16, 36), seed=1986)
    bc = np.zeros((S, S, 3), dtype=np.float32)
    r = np.full((S, S), 0.5, dtype=np.float32)
    m = np.zeros((S, S), dtype=np.float32)
    h = 0.5 + 0.08 * (n_fine - 0.5)

    alu = np.array([0.52, 0.54, 0.55], dtype=np.float32)
    streak = np.repeat(fbm_noise(S // 2, (16, 48), seed=12)[:, :1], H, axis=1)
    bc[:H, :H] = alu * (0.88 + 0.22 * streak[..., None])
    r[:H, :H] = 0.32 + 0.14 * n_fine[:H, :H]
    m[:H, :H] = 0.88

    cove = np.array([0.075, 0.068, 0.062], dtype=np.float32)
    bc[:H, H:] = cove * (0.85 + 0.25 * n_fine[:H, H:])[..., None]
    r[:H, H:] = 0.58 + 0.15 * n_fine[:H, H:]

    vent_paint = np.array([0.58, 0.56, 0.51], dtype=np.float32)
    bc[H:, :H] = vent_paint * (0.88 + 0.18 * n_fine[H:, :H])[..., None]
    r[H:, :H] = 0.44 + 0.16 * n_fine[H:, :H]
    m[H:, :H] = 0.38
    yy = np.linspace(0.0, 1.0, H)[:, None]
    xx = np.linspace(0.0, 1.0, H)[None, :]
    in_cavity = (xx > 0.10) & (xx < 0.90) & (yy > 0.10) & (yy < 0.90)
    slat_wave = np.broadcast_to(0.5 + 0.5 * np.sin((yy - 0.10) * 14.0 * 2.0 * math.pi), (H, H))
    dark_slot = np.clip((0.28 + 0.72 * slat_wave) * (0.82 + 0.20 * n_med[H:, :H]), 0.08, 1.0)
    bc[H:, :H][in_cavity] *= dark_slot[in_cavity][..., None]
    h[H:, :H][in_cavity] = 0.30 + 0.40 * slat_wave[in_cavity]
    r[H:, :H][in_cavity] = np.clip(0.82 - 0.35 * slat_wave[in_cavity], 0.35, 0.95)

    # Conduit upper strip (y: H..H+256) + photo riveted HIGH VOLTAGE 240V PANEL B lower strip (y: H+256..S)
    jbox = np.array([0.34, 0.37, 0.36], dtype=np.float32)
    bc[H:H + 256, H:] = jbox * (0.86 + 0.20 * n_fine[H:H + 256, H:])[..., None]
    r[H:H + 256, H:] = 0.36 + 0.18 * n_fine[H:H + 256, H:]
    m[H:H + 256, H:] = 0.78

    panel_raw = load_prep_rgb("jbox_panel.png")
    bc[H + 256:, H:] = panel_raw
    r[H + 256:, H:] = np.clip(0.42 + 0.24 * n_fine[H + 256:, H:], 0.28, 0.85)
    m[H + 256:, H:] = np.clip(0.60 - 0.35 * luma(panel_raw), 0.15, 0.72)
    h[H + 256:, H:] = 0.5 + 0.22 * (luma(panel_raw) - 0.5)

    n_gl, n_dx = normal_from_height(h, strength=2.0)
    for suffix, arr in [("BC", bc), ("N", n_gl), ("N_DX", n_dx)]:
        save_np_png(arr, out_dir / f"T_CalicheLift_ShellExtras_{suffix}.png", grayscale=False)
    for suffix, arr in [("R", r), ("M", m)]:
        save_np_png(arr, out_dir / f"T_CalicheLift_ShellExtras_{suffix}.png", grayscale=True)


def generate_hero_shop_atlas(out_dir: Path):
    """2048x2048 PBR atlas for HeroShop: 3D jar contents + curved labels + soda crates + Nov 1986 calendar."""
    S = 2048
    H = S // 2
    n_fine = fbm_noise(S, (16, 64, 192), seed=1987)
    n_med = fbm_noise(S, (6, 20, 56), seed=86)
    bc = np.zeros((S, S, 3), dtype=np.float32)
    r = np.full((S, S), 0.55, dtype=np.float32)
    m = np.zeros((S, S), dtype=np.float32)
    h = 0.5 + 0.08 * (n_fine - 0.5)

    # --- Top-Left (x: 0..1024, y: 0..1024): 3 jar rows (each 341px: y0..lid_y split left=3D content swatch, right=real label; lid_y..y1=metal lid) ---
    bands = [
        (0, 340, 272, "lbl_eggs.png", np.array([0.85, 0.79, 0.62]), np.array([0.62, 0.11, 0.09]), 0.34),
        (340, 680, 612, "lbl_sticks.png", np.array([0.34, 0.14, 0.09]), np.array([0.10, 0.10, 0.11]), 0.42),
        (680, 1024, 956, "lbl_gumballs.png", None, np.array([0.78, 0.58, 0.14]), 0.14),
    ]
    for idx, (y0, y1, lid_y, lbl_name, content_col, lid_col, content_r) in enumerate(bands):
        bh = lid_y - y0
        if content_col is not None:
            bc[y0:lid_y, :512] = np.clip(content_col * (0.86 + 0.24 * n_med[y0:lid_y, :512])[..., None], 0.04, 0.95)
            r[y0:lid_y, :512] = content_r + 0.12 * n_fine[y0:lid_y, :512]
            h[y0:lid_y, :512] = 0.5 + 0.14 * (n_med[y0:lid_y, :512] - 0.5)
        else:
            gcols = [
                (0.78, 0.14, 0.12), (0.86, 0.70, 0.14), (0.14, 0.54, 0.24),
                (0.14, 0.34, 0.70), (0.88, 0.42, 0.12), (0.88, 0.85, 0.78),
            ]
            step = 512 // len(gcols)
            for gi, gc in enumerate(gcols):
                xa, xb = gi * step, (gi + 1) * step if gi < len(gcols) - 1 else 512
                bc[y0:lid_y, xa:xb] = np.array(gc) * (0.92 + 0.12 * n_fine[y0:lid_y, xa:xb])[..., None]
                r[y0:lid_y, xa:xb] = 0.14 + 0.05 * n_fine[y0:lid_y, xa:xb]
        lbl = load_prep_rgb(lbl_name)
        bc[y0:lid_y, 512:H] = np.clip(lbl * (0.94 + 0.10 * n_fine[y0:lid_y, 512:H])[..., None], 0.04, 0.95)
        r[y0:lid_y, 512:H] = 0.76 + 0.12 * n_fine[y0:lid_y, 512:H]
        h[y0:lid_y, 512:H] = 0.5 + 0.08 * (luma(lbl) - 0.5)
        knurl = 0.5 + 0.5 * np.sin(np.linspace(0, 64 * math.pi, H))[None, :]
        bc[lid_y:y1, :H] = np.clip(lid_col * (0.84 + 0.22 * knurl + 0.10 * n_fine[lid_y:y1, :H])[..., None], 0.04, 0.92)
        r[lid_y:y1, :H] = 0.26 + 0.12 * n_fine[lid_y:y1, :H]
        m[lid_y:y1, :H] = 0.82
        h[lid_y:y1, :H] = 0.5 + 0.20 * (knurl - 0.5)

    # --- Bottom-Left (y: H..S, x: 0..H): NO CHECKS plaque (top) + real NOVEMBER 1986 calendar (bottom) ---
    hh = H + H // 2
    bc[H:hh, :H] = load_prep_rgb("no_checks.png") * (0.92 + 0.10 * n_fine[H:hh, :H])[..., None]
    r[H:hh, :H] = 0.36 + 0.14 * n_fine[H:hh, :H]

    cal = load_prep_rgb("calendar.png")
    bc[hh:, :H] = cal * (0.95 + 0.08 * n_fine[hh:, :H])[..., None]
    r[hh:, :H] = 0.78 + 0.10 * n_fine[hh:, :H]
    h[hh:, :H] = 0.5 + 0.08 * (n_med[hh:, :H] - 0.5)

    # --- Top-Right (y: 0..H, x: H..S): COLD POP 79c topper ---
    bc[:H, H:] = load_prep_rgb("cold_pop.png") * (0.92 + 0.10 * n_fine[:H, H:])[..., None]
    r[:H, H:] = 0.62 + 0.14 * n_fine[:H, H:]

    # --- Bottom-Right Upper (y: H..hh, x: H..S): Real 1986 Corrugated Cardboard Soda Crates ---
    crates = load_prep_rgb("soda_crates.png")
    flute = 0.5 + 0.5 * np.sin(np.linspace(0, 180 * math.pi, H))[None, :]
    bc[H:hh, H:] = np.clip(crates * (0.94 + 0.08 * n_fine[H:hh, H:])[..., None], 0.03, 0.96)
    r[H:hh, H:] = np.clip(0.76 + 0.14 * n_fine[H:hh, H:], 0.55, 0.96)
    h[H:hh, H:] = 0.5 + 0.10 * (flute - 0.5) + 0.14 * (luma(crates) - 0.5)

    # --- Bottom-Right Lower (y: hh..S, x: H..S): Weathered Pine Wood Shipping Pallet ---
    bc[hh:, H:] = np.array([0.46, 0.34, 0.21]) * (0.78 + 0.34 * n_fine[hh:, H:])[..., None]
    r[hh:, H:] = 0.88 + 0.08 * n_fine[hh:, H:]
    h[hh:, H:] = 0.5 + 0.22 * (n_fine[hh:, H:] - 0.5)

    n_gl, n_dx = normal_from_height(h, strength=2.4)
    for suffix, arr in [("BC", bc), ("N", n_gl), ("N_DX", n_dx)]:
        save_np_png(arr, out_dir / f"T_CalicheLift_HeroShop_{suffix}.png", grayscale=False)
    for suffix, arr in [("R", r), ("M", m)]:
        save_np_png(arr, out_dir / f"T_CalicheLift_HeroShop_{suffix}.png", grayscale=True)


def generate_desk_radio_textures(out_dir: Path):
    """Ensure DeskRadio textures generated by prep_textures.py are present in OUT_DIR."""
    for out_prefix in ("DeskRadioBody", "DeskRadioAcc"):
        for suffix in ("BC", "N", "N_DX", "R", "M"):
            p = out_dir / f"T_CalicheLift_{out_prefix}_{suffix}.png"
            if not p.exists():
                raise FileNotFoundError(f"Missing {p}; run prep_textures.py first.")


def generate_uv_notes(out_dir: Path):
    """Ensure 3 Reyes UV Phosphor Note cutout RGBA PNGs generated by prep_textures.py are present."""
    for i in range(3):
        p = out_dir / f"T_CalicheUvNote_{i}.png"
        if not p.exists():
            raise FileNotFoundError(f"Missing {p}; run prep_textures.py first.")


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


def make_jar_glass_blender_material():
    mat = bpy.data.materials.new(name="M_CalicheLift_JarGlass")
    mat.use_nodes = True
    nt = mat.node_tree
    bsdf = nt.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = (0.86, 0.93, 0.89, 1.0)
    bsdf.inputs["Roughness"].default_value = 0.05
    bsdf.inputs["IOR"].default_value = 1.50
    bsdf.inputs["Transmission Weight"].default_value = 0.90
    bsdf.inputs["Alpha"].default_value = 0.34
    return mat


def make_uv_decal_blender_material(out_dir: Path):
    mat = bpy.data.materials.new(name="M_CalicheLift_UvNoteDecal")
    mat.use_nodes = True
    nt = mat.node_tree
    bsdf = nt.nodes.get("Principled BSDF")
    img = bpy.data.images.load(str(out_dir / "T_CalicheUvNote_0.png"), check_existing=True)
    img.colorspace_settings.name = "sRGB"
    n = nt.nodes.new("ShaderNodeTexImage")
    n.image = img
    nt.links.new(n.outputs["Color"], bsdf.inputs["Base Color"])
    nt.links.new(n.outputs["Alpha"], bsdf.inputs["Alpha"])
    return mat


def assign_box_uv_region(mesh, u0, v0, u1, v1, flip_pos_y=False):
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


def finalize_object(name, bm, mat, uv_rect, bottom_center=True, exact_size_m=None, smooth_angle_deg=38.0, flip_pos_y=False, skip_uv=False):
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
    if not skip_uv:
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
    if len(ob.data.polygons) > 1 and any(len(p.vertices) > 4 for p in ob.data.polygons):
        tri = ob.modifiers.new("Tri", "TRIANGULATE")
        tri.quad_method = "BEAUTY"
        tri.ngon_method = "BEAUTY"
        bpy.ops.object.modifier_apply(modifier=tri.name)
    fbx = out_dir / f"{ob.name}.fbx"
    bpy.ops.export_scene.fbx(
        filepath=str(fbx), use_selection=True, object_types={"MESH"},
        apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
        axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE", use_tspace=True,
    )
    if len(ob.data.polygons) > 4:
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
    bm = bmesh.new()
    nz = 12
    hw, hd, H = 0.14, 0.09, 0.22
    t_wall = 0.004
    outer_rings, inner_rings = [], []
    for iz in range(nz + 1):
        tz = iz / nz
        z = tz * H
        swell = 1.0 + 0.06 * math.sin(tz * math.pi)
        saw = 0.004 if (iz == nz) else 0.0
        o_pts, i_pts = [], []
        perim = [
            (-hw, -hd), (0.0, -hd), (hw, -hd),
            (hw * 0.84 if 0.12 < tz < 0.9 else hw, 0.0),
            (hw, hd), (0.0, hd), (-hw, hd),
            (-hw * 0.84 if 0.12 < tz < 0.9 else -hw, 0.0),
        ]
        for idx, (px, py) in enumerate(perim):
            gust = 0.012 * math.sin(idx * 1.7 + tz * 7.0) * (1.0 - 0.5 * tz)
            ox = px * swell + gust * 0.15
            oy = py * swell + (0.004 * math.sin(tz * 9.0) if idx in (1, 5) else 0.0)
            oz = z + (saw if idx % 2 else 0.0)
            o_pts.append(bm.verts.new((ox, oy, oz)))
            shrink_x = (hw - t_wall) / hw
            shrink_y = (hd - t_wall) / hd
            iz_in = max(oz, t_wall) if iz == 0 else oz
            i_pts.append(bm.verts.new((ox * shrink_x, oy * shrink_y, iz_in)))
        outer_rings.append(o_pts)
        inner_rings.append(i_pts)
    n_p = len(outer_rings[0])
    for iz in range(nz):
        for k in range(n_p):
            k2 = (k + 1) % n_p
            bm.faces.new((outer_rings[iz][k], outer_rings[iz][k2], outer_rings[iz + 1][k2], outer_rings[iz + 1][k]))
            bm.faces.new((inner_rings[iz][k2], inner_rings[iz][k], inner_rings[iz + 1][k], inner_rings[iz + 1][k2]))
    for k in range(n_p):
        k2 = (k + 1) % n_p
        bm.faces.new((outer_rings[-1][k], outer_rings[-1][k2], inner_rings[-1][k2], inner_rings[-1][k]))
    bm.faces.new(list(reversed(outer_rings[0])))
    bm.faces.new(inner_rings[0])
    return finalize_object("SM_CalicheLift_PaperBag", bm, mat, (0.04, 0.54, 0.46, 0.96), exact_size_m=(0.28, 0.18, 0.22), flip_pos_y=True)


def build_waste_sack(mat):
    bm = bmesh.new()
    segs, stacks = 40, 28
    rings = []
    for s in range(stacks + 1):
        t = s / stacks
        z = t * 0.38
        if t < 0.72:
            u = t / 0.72
            rad = 0.18 * math.sin(u * math.pi * 0.88 + 0.14) ** 0.78
        elif t < 0.83:
            u = (t - 0.72) / 0.11
            rad = 0.064 * (1.0 - 0.56 * math.sin(u * math.pi))
        else:
            u = (t - 0.83) / 0.17
            rad = 0.032 + 0.056 * (u ** 0.82)
        ring = []
        for k in range(segs):
            ang = 2.0 * math.pi * k / segs
            pleat = 1.0 + (0.14 if t > 0.65 else 0.055) * math.cos(9.0 * ang + t * 3.0)
            lump = 1.0 + (0.06 * math.sin(3.0 * ang + t * 5.0) + 0.025 * math.cos(5.0 * ang - t * 4.0) if t < 0.68 else 0.0)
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
    return finalize_object("SM_CalicheLift_WasteSack", bm, mat, (0.52, 0.52, 0.98, 0.98), exact_size_m=(0.36, 0.34, 0.38), smooth_angle_deg=70.0)


def build_check_fuel_note(mat):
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
    for ix in range(nx):
        bm.faces.new((front[0][ix], back[0][ix], back[0][ix + 1], front[0][ix + 1]))
        bm.faces.new((front[nz][ix], front[nz][ix + 1], back[nz][ix + 1], back[nz][ix]))
    for iz in range(nz):
        bm.faces.new((front[iz][0], front[iz + 1][0], back[iz + 1][0], back[iz][0]))
        bm.faces.new((front[iz][nx], back[iz][nx], back[iz + 1][nx], front[iz + 1][nx]))
    return finalize_object("SM_CalicheLift_CheckFuelNote", bm, mat, (0.01, 0.02, 0.35, 0.48), exact_size_m=(0.34, 0.02, 0.26), smooth_angle_deg=25.0, flip_pos_y=True)


def build_prize_wheel_stand(mat):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation((0.0, 0.0, 0.03)) @ Matrix.Diagonal((1.10, 0.14, 0.06, 1.0)))
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation((0.0, 0.035, 0.62)) @ Matrix.Diagonal((0.18, 0.06, 1.18, 1.0)))
    ret_disc = bmesh.ops.create_cone(
        bm, cap_ends=True, cap_tris=False, segments=32, radius1=0.455, radius2=0.455, depth=0.04,
        matrix=Matrix.Translation((0.0, 0.02, 0.70)) @ Matrix.Rotation(math.radians(90.0), 4, "X"),
    )
    disc_verts = set(ret_disc["verts"])
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation((0.0, -0.02, 1.19)) @ Matrix.Diagonal((0.12, 0.08, 0.06, 1.0)))
    ob = finalize_object("SM_CalicheLift_PrizeWheelStand", bm, mat, (0.51, 0.26, 0.74, 0.49), exact_size_m=(1.10, 0.14, 1.22), smooth_angle_deg=32.0)

    # Map the circular front & back wheel faces directly onto the LUCKY SPIN dial sub-quadrant [0.75..1.0] x [0.25..0.50]
    bm2 = bmesh.new()
    bm2.from_mesh(ob.data)
    uv = bm2.loops.layers.uv.verify()
    cx, cz, rad = 0.0, 0.70, 0.455
    for f in bm2.faces:
        if abs(f.normal.y) > 0.7 and (f.calc_center_median() - Vector((cx, 0.02, cz))).length < 0.48:
            pts = [v.co for v in f.verts]
            # Only faces whose vertices all lie within disc circle & near disc Y (avoid stand column overlap)
            if max((p.x * p.x + (p.z - cz) ** 2) ** 0.5 for p in pts) <= rad + 0.01 and abs(f.calc_center_median().y - 0.02) <= 0.025:
                for loop in f.loops:
                    sx = (loop.vert.co.x / (2.0 * rad)) + 0.5
                    if f.normal.y > 0.0:
                        sx = 1.0 - sx
                    tz = ((loop.vert.co.z - cz) / (2.0 * rad)) + 0.5
                    loop[uv].uv = (0.755 + min(max(sx, 0.0), 1.0) * 0.240, 0.255 + min(max(tz, 0.0), 1.0) * 0.240)
    bm2.to_mesh(ob.data)
    bm2.free()
    _ = disc_verts
    return ob


def build_prize_wheel_pointer(mat):
    bm = bmesh.new()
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
    bm = bmesh.new()
    y_bar = 8.538
    for i in range(8):
        x = 7973.80 + i * 1.20
        c = to_blender_station(x, y_bar, 2071.99)
        bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c) @ Matrix.Diagonal((0.024, 11.45, 0.014, 1.0)))
    z = 2066.80
    while z <= 2077.40:
        c = to_blender_station(7978.00, y_bar + 0.002, z)
        bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c) @ Matrix.Diagonal((9.50, 0.022, 0.011, 1.0)))
        z += 0.61
    return finalize_object("SM_CalicheLift_CeilingTBars", bm, mat, (0.02, 0.52, 0.48, 0.98), bottom_center=False)


def build_shell_plinth(mat):
    bm = bmesh.new()
    y_c = 5.4455 + 0.045
    segs = [
        (7973.21, 7973.23, 2066.22, 2069.80),
        (7973.21, 7973.23, 2070.47, 2075.11),
        (7973.21, 7973.23, 2076.50, 2077.76),
        (7973.22, 7982.96, 2066.21, 2066.23),
        (7973.22, 7982.96, 2077.75, 2077.77),
        (7982.96, 7982.98, 2066.22, 2066.96),
        (7982.96, 7982.98, 2068.00, 2070.48),
        (7982.96, 7982.98, 2075.52, 2077.76),
    ]
    for x0, x1, z0, z1 in segs:
        c = to_blender_station((x0 + x1) * 0.5, y_c, (z0 + z1) * 0.5)
        bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c) @ Matrix.Diagonal((x1 - x0, z1 - z0, 0.090, 1.0)))
    return finalize_object("SM_CalicheLift_ShopPlinth", bm, mat, (0.52, 0.52, 0.98, 0.98), bottom_center=False)


def build_shell_ceiling_vents(mat):
    bm = bmesh.new()
    y_ceil = 8.541
    for vx, vz in [(7975.60, 2070.155), (7979.20, 2074.425)]:
        c0 = to_blender_station(vx, y_ceil, vz)
        for dx, dy, ox, oy in [(0.60, 0.045, 0.0, -0.258), (0.60, 0.045, 0.0, 0.258), (0.045, 0.56, -0.278, 0.0), (0.045, 0.56, 0.278, 0.0)]:
            bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c0 + Vector((ox, oy, -0.006))) @ Matrix.Diagonal((dx, dy, 0.014, 1.0)))
        bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c0 + Vector((0.0, 0.0, 0.004))) @ Matrix.Diagonal((0.52, 0.48, 0.008, 1.0)))
        for k in range(-3, 4):
            by = k * 0.062
            bmesh.ops.create_cube(
                bm, size=1.0,
                matrix=Matrix.Translation(c0 + Vector((0.0, by, -0.007))) @ Matrix.Rotation(math.radians(32.0), 4, "X") @ Matrix.Diagonal((0.50, 0.028, 0.005, 1.0)),
            )
    return finalize_object("SM_CalicheLift_CeilingVents", bm, mat, (0.02, 0.02, 0.48, 0.48), bottom_center=False)


def build_shell_wall_junction_box(mat):
    bm = bmesh.new()
    bx, bz = 7982.715, 2075.88
    c_box = to_blender_station(bx, 7.42, bz)
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c_box) @ Matrix.Diagonal((0.085, 0.32, 0.38, 1.0)))
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c_box + Vector((-0.045, 0.0, 0.0))) @ Matrix.Diagonal((0.016, 0.335, 0.395, 1.0)))
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c_box + Vector((-0.052, 0.165, 0.0))) @ Matrix.Diagonal((0.018, 0.028, 0.075, 1.0)))
    conduit_h = 8.54 - 7.60
    conduit_mid = 7.60 + conduit_h * 0.5
    for off_z in (-0.065, 0.065):
        c_pipe = to_blender_station(bx + 0.012, conduit_mid, bz + off_z)
        bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=10, radius1=0.014, radius2=0.014, depth=conduit_h, matrix=Matrix.Translation(c_pipe))
    for cy in (7.95, 8.32):
        c_clamp = to_blender_station(bx + 0.014, cy, bz)
        bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c_clamp) @ Matrix.Diagonal((0.022, 0.21, 0.024, 1.0)))
    ob = finalize_object("SM_CalicheLift_WallJunctionBox", bm, mat, (0.52, 0.28, 0.98, 0.48), bottom_center=False)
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
                        s = 1.0 - s
                    t = (loop.vert.co.z - lo_z) / max(hi_z - lo_z, 1e-4)
                elif ax == 1:
                    s = (loop.vert.co.x - lo_x) / max(hi_x - lo_x, 1e-4)
                    t = (loop.vert.co.z - lo_z) / max(hi_z - lo_z, 1e-4)
                else:
                    s = (loop.vert.co.x - lo_x) / max(hi_x - lo_x, 1e-4)
                    t = (loop.vert.co.y - lo_y) / max(hi_y - lo_y, 1e-4)
                loop[uv].uv = (0.51 + s * 0.48, 0.01 + t * 0.23)
        bm2.to_mesh(ob.data)
    bm2.free()
    return ob


def build_hero_counter_jar(name, mat_opaque, mat_glass, kind, v0, v1, lid_v0, lid_v1):
    """Build 2-slot hero jar: Slot 0 (HeroShop) = 3D contents + metal screw lid + front curved paper label; Slot 1 (JarGlass) = clear glass body."""
    bm = bmesh.new()
    uv = bm.loops.layers.uv.verify()
    content_v0 = v0 + 0.032

    def add_faces_uv(ret_verts, u_a, v_a, u_b, v_b, mat_idx=0):
        faces = list({f for v in ret_verts for f in v.link_faces})
        pts = [v.co for f in faces for v in f.verts]
        lo = [min(p[i] for p in pts) for i in range(3)]
        hi = [max(p[i] for p in pts) for i in range(3)]
        sp = [max(hi[i] - lo[i], 1e-4) for i in range(3)]
        for f in faces:
            f.material_index = mat_idx
            ax = max(range(3), key=lambda k: abs(f.normal[k]))
            ia, ib = ((0, 2) if ax == 1 else (1, 2) if ax == 0 else (0, 1))
            for loop in f.loops:
                s = (loop.vert.co[ia] - lo[ia]) / sp[ia]
                t = (loop.vert.co[ib] - lo[ib]) / sp[ib]
                loop[uv].uv = (u_a + s * (u_b - u_a), v_a + t * (v_b - v_a))
        return faces

    # 1) Slot 1: Translucent smooth glass jar body (outer radius 0.097m so curved label at 0.100m sits 3mm proud with 0 z-fighting)
    segs = 32
    rings_spec = [(0.086, 0.000), (0.097, 0.012), (0.097, 0.214), (0.088, 0.240), (0.072, 0.252), (0.072, 0.278)]
    ring_verts = [[bm.verts.new((rad * math.cos(2 * math.pi * k / segs), rad * math.sin(2 * math.pi * k / segs), z)) for k in range(segs)] for rad, z in rings_spec]
    glass_faces = []
    for ir in range(len(ring_verts) - 1):
        ra, rb = ring_verts[ir], ring_verts[ir + 1]
        for k in range(segs):
            k2 = (k + 1) % segs
            f = bm.faces.new((ra[k], ra[k2], rb[k2], rb[k]))
            f.material_index = 1
            glass_faces.append(f)
    for cap in (list(reversed(ring_verts[0])), ring_verts[-1]):
        f = bm.faces.new(cap)
        f.material_index = 1
        glass_faces.append(f)
    bm.normal_update()
    for f in glass_faces:
        if abs(f.normal.z) > 0.7:
            for loop in f.loops:
                loop[uv].uv = (0.05 + (loop.vert.co.x / 0.22 + 0.5) * 0.4, 0.05 + (loop.vert.co.y / 0.22 + 0.5) * 0.4)
        else:
            for loop in f.loops:
                ang = math.atan2(-loop.vert.co.y, -loop.vert.co.x)
                loop[uv].uv = (0.05 + (0.5 + ang / (2 * math.pi)) * 0.4, 0.05 + (loop.vert.co.z / 0.28) * 0.4)

    # 2) Slot 0: Ribbed metal screw lid & knob
    ret_lid = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=32, radius1=0.078, radius2=0.076, depth=0.026, matrix=Matrix.Translation((0.0, 0.0, 0.289)))
    add_faces_uv(ret_lid["verts"], 0.02, lid_v0 + 0.003, 0.48, lid_v1 - 0.003, 0)
    ret_knob = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=16, radius1=0.024, radius2=0.020, depth=0.020, matrix=Matrix.Translation((0.0, 0.0, 0.310)))
    add_faces_uv(ret_knob["verts"], 0.02, lid_v0 + 0.003, 0.48, lid_v1 - 0.003, 0)

    # 3) Slot 0: Front curved vintage label wrap facing -X (shop aisle side) sitting at r = 0.099..0.100m
    l_segs, arc_lo, arc_hi, z_lo, z_hi = 14, math.radians(-52.0), math.radians(52.0), 0.048, 0.185
    lbl_front, lbl_back = [], []
    for iz, z_val in enumerate((z_lo, z_hi)):
        rf, rb = [], []
        for ik in range(l_segs + 1):
            a = arc_lo + (arc_hi - arc_lo) * (ik / l_segs)
            ca, sa = -math.cos(a), -math.sin(a)  # centered on -X
            rf.append(bm.verts.new((0.1002 * ca, 0.1002 * sa, z_val)))
            rb.append(bm.verts.new((0.0982 * ca, 0.0982 * sa, z_val)))
        lbl_front.append(rf)
        lbl_back.append(rb)
    for ik in range(l_segs):
        t0, t1 = ik / l_segs, (ik + 1) / l_segs
        u_a = 0.258 + t0 * 0.236
        u_b = 0.258 + t1 * 0.236
        f_out = bm.faces.new((lbl_front[0][ik], lbl_front[0][ik + 1], lbl_front[1][ik + 1], lbl_front[1][ik]))
        f_out.material_index = 0
        for loop, uu, vv in zip(f_out.loops, (u_a, u_b, u_b, u_a), (content_v0 + 0.004, content_v0 + 0.004, v1 - 0.004, v1 - 0.004)):
            loop[uv].uv = (uu, vv)
        f_in = bm.faces.new((lbl_back[0][ik], lbl_back[1][ik], lbl_back[1][ik + 1], lbl_back[0][ik + 1]))
        f_in.material_index = 0
        for loop, uu, vv in zip(f_in.loops, (u_a, u_a, u_b, u_b), (content_v0 + 0.004, v1 - 0.004, v1 - 0.004, content_v0 + 0.004)):
            loop[uv].uv = (uu, vv)

    # 4) Slot 0: Real 3D interior contents cleanly enclosed inside r <= 0.084m, touching each other (enclosed, no floating/zfight)
    rng = np.random.default_rng({"eggs": 19861, "sticks": 19862, "gumballs": 19863}[kind])
    if kind == "eggs":
        for layer in range(4):
            zc = 0.036 + layer * 0.044
            n_ring = 5 if layer < 3 else 3
            for k in range(n_ring):
                ang = (2.0 * math.pi * k / n_ring) + layer * 0.5
                rr = 0.044 if layer < 3 else 0.030
                loc = Vector((rr * math.cos(ang), rr * math.sin(ang), zc))
                m_egg = Matrix.Translation(loc) @ Matrix.Rotation(rng.uniform(-0.4, 0.4), 4, "X") @ Matrix.Rotation(rng.uniform(-0.4, 0.4), 4, "Y") @ Matrix.Diagonal((0.025, 0.025, 0.033, 1.0))
                ret = bmesh.ops.create_icosphere(bm, subdivisions=2, radius=1.0, matrix=m_egg)
                add_faces_uv(ret["verts"], 0.02, content_v0 + 0.005, 0.23, v1 - 0.005, 0)
            # Center egg per layer bridging cluster into one connected enclosed group
            ret_c = bmesh.ops.create_icosphere(bm, subdivisions=2, radius=1.0, matrix=Matrix.Translation((0.0, 0.0, zc + 0.008)) @ Matrix.Diagonal((0.026, 0.026, 0.034, 1.0)))
            add_faces_uv(ret_c["verts"], 0.02, content_v0 + 0.005, 0.23, v1 - 0.005, 0)
    elif kind == "sticks":
        # Vertical & subtly splayed smoked beef jerky sticks filling lower 80% of jar
        for ring_r, count in [(0.0, 1), (0.028, 6), (0.056, 12)]:
            for k in range(count):
                ang = (2.0 * math.pi * k / count) + rng.uniform(-0.12, 0.12)
                lx, ly = ring_r * math.cos(ang), ring_r * math.sin(ang)
                tilt_x, tilt_y = rng.uniform(-0.07, 0.07), rng.uniform(-0.07, 0.07)
                h_stick = 0.195 + rng.uniform(-0.015, 0.018)
                m_st = Matrix.Translation((lx, ly, h_stick * 0.5 + 0.012)) @ Matrix.Rotation(tilt_x, 4, "X") @ Matrix.Rotation(tilt_y, 4, "Y")
                ret = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=8, radius1=0.0095, radius2=0.0085, depth=h_stick, matrix=m_st)
                add_faces_uv(ret["verts"], 0.02, content_v0 + 0.005, 0.23, v1 - 0.005, 0)
    else:
        # Packed multi-colored 3D gumballs inside jar (each mapped cleanly to 1 of 6 candy colors)
        palette = [(0.01 + i * 0.038, content_v0 + 0.006, 0.044 + i * 0.038, v1 - 0.006) for i in range(6)]
        ci = 0
        for layer in range(6):
            zc = 0.030 + layer * 0.032
            rings = [(0.0, 1), (0.036, 5), (0.068, 9)] if layer < 5 else [(0.0, 1), (0.034, 4)]
            for rr, count in rings:
                for k in range(count):
                    ang = (2.0 * math.pi * k / count) + layer * 0.42
                    loc = Vector((rr * math.cos(ang), rr * math.sin(ang), zc + rng.uniform(-0.002, 0.002)))
                    ret = bmesh.ops.create_icosphere(bm, subdivisions=1, radius=0.020, matrix=Matrix.Translation(loc))
                    u_a, v_a, u_b, v_b = palette[ci % len(palette)]
                    add_faces_uv(ret["verts"], u_a, v_a, u_b, v_b, 0)
                    ci += 1

    mesh = bpy.data.meshes.new(name)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    pts = np.array([v.co[:] for v in mesh.vertices])
    lo, hi = pts.min(0), pts.max(0)
    cur = hi - lo
    sx, sy, sz = (0.20 / max(cur[0], 1e-6), 0.20 / max(cur[1], 1e-6), 0.32 / max(cur[2], 1e-6))
    cx, cy = (lo[0] + hi[0]) * 0.5, (lo[1] + hi[1]) * 0.5
    for v in mesh.vertices:
        v.co.x = (v.co.x - cx) * sx
        v.co.y = (v.co.y - cy) * sy
        v.co.z = (v.co.z - lo[2]) * sz
    mesh.materials.append(mat_opaque)
    mesh.materials.append(mat_glass)
    ob = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(ob)
    bpy.ops.object.select_all(action="DESELECT")
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.object.shade_auto_smooth(angle=math.radians(45.0))
    return ob


def build_hero_soda_crate_stack(mat):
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
                if (ax == front_axis and f.normal[ax] > 0) or (ax == 0 and f.normal[0] < 0):
                    s = 1.0 - s
                t = (loop.vert.co[ib] - lo[ib]) / sp[ib]
                loop[uv].uv = (u0 + s * (u1 - u0), v0 + t * (v1 - v0))

    pallet_faces = []
    for y in (-0.19, 0.0, 0.19):
        ret = bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation((0.0, y, 0.032)) @ Matrix.Diagonal((0.48, 0.055, 0.064, 1.0)))
        pallet_faces.extend({f for v in ret["verts"] for f in v.link_faces})
    for x in (-0.18, -0.06, 0.06, 0.18):
        ret = bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation((x, 0.0, 0.072)) @ Matrix.Diagonal((0.085, 0.48, 0.016, 1.0)))
        pallet_faces.extend({f for v in ret["verts"] for f in v.link_faces})
    map_box(pallet_faces, 0.52, 0.02, 0.98, 0.18)

    # Quadrant UVs matching 2x2 tex_soda_crates_1986.png inside HeroShop [0.5..1.0] x [0.1875..0.50]
    brand_uvs = [
        (0.506, 0.372, 0.744, 0.494),  # YUCCA CITRUS
        (0.756, 0.372, 0.994, 0.494),  # RED ROCK ORANGE
        (0.506, 0.216, 0.744, 0.338),  # CACTUS ROOT
        (0.756, 0.216, 0.994, 0.338),  # MESA COLA
    ]
    skews = [0.0, 0.035, -0.042, 0.028]
    for layer in range(3):
        zc = 0.08 + layer * 0.156 + 0.078
        yaw = (0.0 if layer % 2 == 0 else math.radians(90.0)) + skews[layer]
        for ix_i, ix in enumerate((-0.106, 0.106)):
            for iy_i, iy in enumerate((-0.106, 0.106)):
                local_skew = math.radians(2.2 if (ix_i + iy_i) % 2 else -1.8)
                c = Matrix.Rotation(yaw, 4, "Z") @ Vector((ix, iy, zc))
                ret = bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c) @ Matrix.Rotation(yaw + local_skew, 4, "Z") @ Matrix.Diagonal((0.204, 0.204, 0.156, 1.0)))
                cube_faces = {f for v in ret["verts"] for f in v.link_faces}
                outside_faces = set(bm.faces) - cube_faces
                cedges = list({e for v in ret["verts"] for e in v.link_edges})
                bmesh.ops.bevel(bm, geom=cedges, offset=0.005, segments=1, affect="EDGES")
                cfaces = list(set(bm.faces) - outside_faces)
                bu0, bv0, bu1, bv1 = brand_uvs[(layer + ix_i + iy_i * 2) % 4]
                map_box(cfaces, bu0, bv0, bu1, bv1)

    rot_sign = Matrix.Rotation(math.radians(-45.0), 4, "Z")
    ret_post = bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation((0.0, 0.0, 0.61)) @ rot_sign @ Matrix.Diagonal((0.020, 0.028, 0.13, 1.0)))
    map_box(list({f for v in ret_post["verts"] for f in v.link_faces}), 0.52, 0.02, 0.98, 0.18)

    ret_sign = bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation((0.0, 0.0, 0.76)) @ rot_sign @ Matrix.Diagonal((0.024, 0.36, 0.20, 1.0)))
    sign_faces = list({f for v in ret_sign["verts"] for f in v.link_faces})
    inv_sign = rot_sign.inverted()
    for f in sign_faces:
        n_loc = inv_sign.to_3x3() @ f.normal
        for loop in f.loops:
            p_loc = inv_sign @ (loop.vert.co - Vector((0.0, 0.0, 0.76)))
            if abs(n_loc.x) > 0.5:
                s = (p_loc.y + 0.18) / 0.36
                if n_loc.x < 0:
                    s = 1.0 - s
                t = (p_loc.z + 0.10) / 0.20
            elif abs(n_loc.z) > 0.5:
                s = (p_loc.y + 0.18) / 0.36
                t = (p_loc.x + 0.012) / 0.024
            else:
                s = (p_loc.x + 0.012) / 0.024
                t = (p_loc.z + 0.10) / 0.20
            loop[uv].uv = (0.51 + min(max(s, 0.0), 1.0) * 0.48, 0.51 + min(max(t, 0.0), 1.0) * 0.48)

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
    bpy.ops.object.shade_auto_smooth(angle=math.radians(28.0))
    return ob


def build_hero_wall_calendar86(mat):
    bm = bmesh.new()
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


def build_desk_radio(mat_body, mat_acc):
    """Import CC0 Polyhaven vintage_radio_transceiver_2k.gltf, keep transceiver + dial + speaker + antenna + mic, normalize for counter."""
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=str(RADIO_GLTF))
    imported = [o for o in bpy.data.objects if o not in before and o.type == "MESH"]
    keep, discard = [], []
    for o in imported:
        lname = o.name.lower()
        if "morse_key" in lname or "cables" in lname or lname == "cube" or lname.startswith("cube."):
            discard.append(o)
        else:
            keep.append(o)
    for o in discard:
        bpy.data.objects.remove(o, do_unlink=True)
    bpy.ops.object.select_all(action="DESELECT")
    for o in keep:
        o.select_set(True)
    bpy.context.view_layer.objects.active = keep[0]
    bpy.ops.object.join()
    ob = bpy.context.active_object
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    ob.name = "SM_CalicheLift_DeskRadio"
    mesh = ob.data
    mesh.name = "SM_CalicheLift_DeskRadio"

    # Build slot mapping BEFORE clearing mesh.materials (clearing materials resets polygon.material_index to 0)
    slot_map = {}
    for i, slot in enumerate(mesh.materials):
        slot_name = (slot.name if slot else "").lower()
        slot_map[i] = 1 if "accessories" in slot_name else 0
    face_slots = [slot_map.get(p.material_index, 0) for p in mesh.polygons]
    mesh.materials.clear()
    mesh.materials.append(mat_body)
    mesh.materials.append(mat_acc)
    for p, m_idx in zip(mesh.polygons, face_slots):
        p.material_index = m_idx

    # Fit cleanly with uniform scale so tall whip antenna never squashes transceiver chassis
    pts = np.array([v.co[:] for v in mesh.vertices])
    lo, hi = pts.min(0), pts.max(0)
    cur = hi - lo
    s_uni = 0.36 / max(cur[0], cur[1], 1e-6)
    cx, cy = (lo[0] + hi[0]) * 0.5, (lo[1] + hi[1]) * 0.5
    for v in mesh.vertices:
        v.co.x = (v.co.x - cx) * s_uni
        v.co.y = (v.co.y - cy) * s_uni
        v.co.z = (v.co.z - lo[2]) * s_uni
    bpy.ops.object.shade_auto_smooth(angle=math.radians(38.0))
    return ob


def build_uv_note_quad(mat_decal):
    """Thin 28x14 cm centered wall-flush quad for transparent handwritten Reyes UV phosphor notes."""
    bm = bmesh.new()
    uv = bm.loops.layers.uv.verify()
    hw, hh = 0.14, 0.07
    v0 = bm.verts.new((0.0, -hw, -hh))
    v1 = bm.verts.new((0.0, hw, -hh))
    v2 = bm.verts.new((0.0, hw, hh))
    v3 = bm.verts.new((0.0, -hw, hh))
    f = bm.faces.new((v0, v1, v2, v3))
    for loop, coords in zip(f.loops, ((0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0))):
        loop[uv].uv = coords
    return finalize_object("SM_CalicheLift_UvNoteQuad", bm, mat_decal, (0.0, 0.0, 1.0, 1.0), bottom_center=False, skip_uv=True, smooth_angle_deg=0.0)


def render_cycles_preview(objs, preview_path: Path):
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 48
    scene.cycles.use_denoising = True
    scene.render.resolution_x = 1600
    scene.render.resolution_y = 900
    scene.view_settings.view_transform = "AgX"

    poses = {
        "SM_CalicheLift_PaperBag":          (-1.02, -0.05, 0.0),
        "SM_CalicheLift_WasteSack":         (-0.68,  0.04, 0.0),
        "SM_CalicheLift_CheckFuelNote":     (-0.34,  0.02, 0.02),
        "SM_CalicheLift_JarPickledEggs":    ( 0.02, -0.04, 0.0),
        "SM_CalicheLift_JarMeatSticks":     ( 0.25, -0.04, 0.0),
        "SM_CalicheLift_JarGumballs":       ( 0.48, -0.04, 0.0),
        "SM_CalicheLift_DeskRadio":         (-0.18, -0.34, 0.0),
        "SM_CalicheLift_SodaCrateStack":    ( 1.00,  0.22, 0.0),
        "SM_CalicheLift_TradeToken":        ( 0.68, -0.15, 0.0),
        "SM_CalicheLift_PrizeWheelPointer": ( 0.82, -0.15, 0.0),
        "SM_CalicheLift_PrizeWheelStand":   (-0.52,  0.95, 0.0),
    }
    for ob in objs:
        if ob.name in poses:
            ob.location = Vector(poses[ob.name])
            if ob.name.startswith("SM_CalicheLift_Jar"):
                ob.rotation_euler = (0.0, 0.0, math.radians(90.0))  # show -X front label toward -Y preview cam
        elif ob.name == "SM_CalicheLift_WallCalendar86":
            pts = np.array([ob.matrix_world @ v.co for v in ob.data.vertices])
            bc = Vector(((pts[:, 0].min() + pts[:, 0].max()) * 0.5, (pts[:, 1].min() + pts[:, 1].max()) * 0.5, pts[:, 2].min()))
            ob.location = Vector((0.40, 0.95, 0.45)) - bc
        else:
            ob.hide_render = True

    bpy.ops.mesh.primitive_plane_add(size=10.0, location=(0.2, 0.0, -0.001))
    bg = bpy.context.active_object
    bg_mat = bpy.data.materials.new("Backdrop")
    bg_mat.use_nodes = True
    bg_mat.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.14, 0.14, 0.14, 1.0)
    bg.data.materials.append(bg_mat)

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
    cam.location = Vector((0.18, -2.45, 0.86))
    d = Vector((0.18, 0.02, 0.34)) - cam.location
    cam.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
    bpy.context.collection.objects.link(cam)
    scene.camera = cam
    scene.render.filepath = str(preview_path)
    bpy.ops.render.render(write_still=True)


def main():
    generate_counter_extras_atlas(OUT_DIR)
    generate_shell_extras_atlas(OUT_DIR)
    generate_hero_shop_atlas(OUT_DIR)
    generate_desk_radio_textures(OUT_DIR)
    generate_uv_notes(OUT_DIR)
    if TEX_ONLY:
        print("TEXTURES_DONE", OUT_DIR, flush=True)
        return

    clear_scene()
    mat_c = make_blender_material("M_CalicheLift_CounterExtras", "T_CalicheLift_CounterExtras", OUT_DIR)
    mat_s = make_blender_material("M_CalicheLift_ShellExtras", "T_CalicheLift_ShellExtras", OUT_DIR)
    mat_h = make_blender_material("M_CalicheLift_HeroShop", "T_CalicheLift_HeroShop", OUT_DIR)
    mat_glass = make_jar_glass_blender_material()
    mat_rb = make_blender_material("M_CalicheLift_DeskRadioBody", "T_CalicheLift_DeskRadioBody", OUT_DIR)
    mat_ra = make_blender_material("M_CalicheLift_DeskRadioAcc", "T_CalicheLift_DeskRadioAcc", OUT_DIR)
    mat_uv = make_uv_decal_blender_material(OUT_DIR)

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
        build_hero_counter_jar("SM_CalicheLift_JarPickledEggs", mat_h, mat_glass, "eggs", 0.835, 0.995, 0.835, 0.865),
        build_hero_counter_jar("SM_CalicheLift_JarMeatSticks", mat_h, mat_glass, "sticks", 0.669, 0.830, 0.669, 0.700),
        build_hero_counter_jar("SM_CalicheLift_JarGumballs", mat_h, mat_glass, "gumballs", 0.502, 0.665, 0.502, 0.533),
        build_hero_soda_crate_stack(mat_h),
        build_hero_wall_calendar86(mat_h),
        build_desk_radio(mat_rb, mat_ra),
        build_uv_note_quad(mat_uv),
    ]
    qa_blend = OUT_DIR / "counter_extras_qa.blend"
    bpy.ops.wm.save_as_mainfile(filepath=str(qa_blend))
    print("QA_BLEND_SAVED", qa_blend, flush=True)
    render_cycles_preview(list(objs), PREVIEW_PNG)
    print("PREVIEW_RENDERED", PREVIEW_PNG, flush=True)
    for ob in objs:
        ob.location = Vector((0.0, 0.0, 0.0))
        ob.rotation_euler = (0.0, 0.0, 0.0)
        export_with_lod1(ob, OUT_DIR, lod_ratio=0.5)
        print("EXPORTED", ob.name, len(ob.data.polygons), "polys", flush=True)


if __name__ == "__main__":
    main()
