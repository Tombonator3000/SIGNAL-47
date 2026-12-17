#!/usr/bin/env python3
"""Prepare crisp 2048x2048 1986 PBR textures (BC/N/R/M) for Etappe 7 First Slice."""
from pathlib import Path
from PIL import Image, ImageChops, ImageFilter, ImageOps

ART_DIR = Path('/home/tom/.gemini/antigravity/brain/1fff4a87-6bec-4de9-ab65-267ff5368c24')
OUT_DIR = Path(__file__).resolve().parent / 'textures_e7'
FAB_CABLE = Path('/tmp/e7_refs/cable')


def normal_dx_from_gray(gray: Image.Image, strength: float = 2.0) -> Image.Image:
    g = gray.convert('L')
    w, h = g.size
    px = g.tobytes()
    out = bytearray(w * h * 3)
    k = strength * 0.25 / 255.0
    for y in range(h):
        ym = ((y - 1) % h) * w
        yc = y * w
        yp = ((y + 1) % h) * w
        for x in range(w):
            xm = (x - 1) % w
            xp = (x + 1) % w
            gx = ((px[ym + xp] + 2 * px[yc + xp] + px[yp + xp]) -
                  (px[ym + xm] + 2 * px[yc + xm] + px[yp + xm])) * k
            gy = ((px[yp + xm] + 2 * px[yp + x] + px[yp + xp]) -
                  (px[ym + xm] + 2 * px[ym + x] + px[ym + xp])) * k
            nx, ny = -gx, -gy
            inv = 1.0 / ((nx * nx + ny * ny + 1.0) ** 0.5)
            idx = (yc + x) * 3
            out[idx] = max(0, min(255, int((nx * inv * 0.5 + 0.5) * 255.0 + 0.5)))
            out[idx + 1] = max(0, min(255, int((ny * inv * 0.5 + 0.5) * 255.0 + 0.5)))
            out[idx + 2] = max(0, min(255, int((inv * 0.5 + 0.5) * 255.0 + 0.5)))
    return Image.frombytes('RGB', (w, h), bytes(out))


def load_2k(fname: str, size=(2048, 2048)) -> Image.Image:
    src = ART_DIR / fname
    assert src.is_file(), f'Missing source artifact: {src}'
    im = Image.open(src).convert('RGB')
    if im.size != size:
        im = im.resize(size, Image.Resampling.LANCZOS)
    return im


def main():
    OUT_DIR.mkdir(parents=True, exist_ok=True)

    # 1. Walnut laminate console top
    wal = load_2k('src_walnut_1797461823058.jpg')
    wal.save(OUT_DIR / 'T_SaroE7_ConsoleWalnut_BC.png', optimize=True)
    wal_l = wal.convert('L')
    wal_blur = wal_l.filter(ImageFilter.GaussianBlur(radius=3.0))
    wal_detail = ImageChops.add(ImageChops.subtract(wal_l, wal_blur, scale=1.0, offset=128), wal_l, scale=2.0, offset=-64)
    normal_dx_from_gray(wal_detail, strength=2.2).save(OUT_DIR / 'T_SaroE7_ConsoleWalnut_N.png', optimize=True)
    wal_r = wal_l.point(lambda v: max(112, min(182, int(172 - v * 0.25))))
    wal_r.save(OUT_DIR / 'T_SaroE7_ConsoleWalnut_R.png', optimize=True)

    # 2. 1986 Beige ABS chassis
    abs_bc = load_2k('src_beige_abs_1797461820674.jpg')
    abs_bc.save(OUT_DIR / 'T_SaroE7_BeigeChassis_BC.png', optimize=True)
    abs_l = abs_bc.convert('L')
    abs_blur = abs_l.filter(ImageFilter.GaussianBlur(radius=2.0))
    abs_detail = ImageChops.subtract(abs_l, abs_blur, scale=1.0, offset=128)
    normal_dx_from_gray(abs_detail, strength=2.8).save(OUT_DIR / 'T_SaroE7_BeigeChassis_N.png', optimize=True)
    abs_r = ImageOps.invert(abs_l).point(lambda v: max(110, min(176, int(124 + v * 0.25))))
    abs_r.save(OUT_DIR / 'T_SaroE7_BeigeChassis_R.png', optimize=True)

    # 3. Shift Log ledger & dot-matrix printout (matte aged paper, dark ink, never blows out under lamp)
    from PIL import ImageEnhance
    log_raw = load_2k('src_shiftlog_v2_1797461857573.jpg')
    log_con = ImageEnhance.Contrast(log_raw).enhance(1.18)
    r_c, g_c, b_c = log_con.split()
    r_c = r_c.point(lambda v: max(10, min(176, int(v * 0.71))))
    g_c = g_c.point(lambda v: max(10, min(168, int(v * 0.68))))
    b_c = b_c.point(lambda v: max(8, min(152, int(v * 0.62))))
    log_bc = Image.merge('RGB', (r_c, g_c, b_c))
    log_bc.save(OUT_DIR / 'T_SaroE7_ShiftLog_BC.png', optimize=True)
    log_l = log_bc.convert('L')
    normal_dx_from_gray(log_l.filter(ImageFilter.GaussianBlur(radius=1.0)), strength=1.5).save(
        OUT_DIR / 'T_SaroE7_ShiftLog_N.png', optimize=True)
    log_r = log_l.point(lambda v: max(218, min(248, int(218 + v * 0.14))))
    log_r.save(OUT_DIR / 'T_SaroE7_ShiftLog_R.png', optimize=True)

    # 4. Reused FAB 2K cable textures -> PNG (calibrated)
    fab_map = {
        'BaseColor': ('T_SaroE7_Cable_BC.png', 'RGB'),
        'Normal': ('T_SaroE7_Cable_N.png', 'RGB'),
        'Roughness': ('T_SaroE7_Cable_R.png', 'L'),
        'Metalness': ('T_SaroE7_Cable_M.png', 'L'),
    }
    for key, (out_name, mode) in fab_map.items():
        p = FAB_CABLE / f'Radio_Equipment_Cable_wdqqeae_Mid_2K_{key}.jpg'
        assert p.is_file(), f'Missing FAB map: {p}'
        Image.open(p).convert(mode).save(OUT_DIR / out_name, optimize=True)

    print('Etappe 7 PBR maps written cleanly to', OUT_DIR)


if __name__ == '__main__':
    main()
