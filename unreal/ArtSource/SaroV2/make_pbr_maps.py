#!/usr/bin/env python3
"""Prepare crisp 1986 PNG textures and calibrated DirectX PBR maps for SARO V2 (pure Pillow)."""
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageOps

ART_DIR = Path('/home/tom/.gemini/antigravity/brain/1fff4a87-6bec-4de9-ab65-267ff5368c24')
OUT_DIR = Path(__file__).resolve().parent / 'textures'
OUT_DIR.mkdir(parents=True, exist_ok=True)

SOURCES = {
    'MonumentPlaque': ('t_sarov2_monumentplaque_bc_v2_1796834511231.jpg', (2048, 1024)),
    'VendingFront': ('t_sarov2_vendingfront_bc_1796834493995.jpg', (1024, 2048)),
    'CorridorPosters': ('t_sarov2_corridorposters_bc_1796834511571.jpg', (2048, 2048)),
    'CMU_Painted': ('t_sarov2_cmu_painted_bc_v3_1796834558470.jpg', (2048, 2048)),
}


def normal_dx_from_gray(gray: Image.Image, strength: float = 2.4) -> Image.Image:
    """Fast C-accelerated Sobel DirectX normal map from height image."""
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
            gx = (
                (px[ym + xp] + 2 * px[yc + xp] + px[yp + xp]) -
                (px[ym + xm] + 2 * px[yc + xm] + px[yp + xm])
            ) * k
            gy = (
                (px[yp + xm] + 2 * px[yp + x] + px[yp + xp]) -
                (px[ym + xm] + 2 * px[ym + x] + px[ym + xp])
            ) * k
            nx = -gx
            ny = -gy
            inv = 1.0 / ((nx * nx + ny * ny + 1.0) ** 0.5)
            idx = (yc + x) * 3
            out[idx] = max(0, min(255, int((nx * inv * 0.5 + 0.5) * 255.0 + 0.5)))
            out[idx + 1] = max(0, min(255, int((ny * inv * 0.5 + 0.5) * 255.0 + 0.5)))
            out[idx + 2] = max(0, min(255, int((inv * 0.5 + 0.5) * 255.0 + 0.5)))
    return Image.frombytes('RGB', (w, h), bytes(out))


def main():
    for key, (fname, size) in SOURCES.items():
        src = ART_DIR / fname
        assert src.is_file(), f'Missing generated image: {src}'
        im = Image.open(src).convert('RGB')
        if im.size != size:
            im = im.resize(size, Image.Resampling.LANCZOS)
        bc_path = OUT_DIR / f'T_SaroV2_{key}_BC.png'
        im.save(bc_path, optimize=True)
        print('Saved', bc_path, im.size)

    # 1. CMU Painted Block
    cmu = Image.open(OUT_DIR / 'T_SaroV2_CMU_Painted_BC.png').convert('L')
    # Mortar is recessed in joints; emphasize fine aggregate and crisp mortar groove
    blur = cmu.filter(ImageFilter.GaussianBlur(radius=5.0))
    detail = ImageChops.add(ImageChops.subtract(cmu, blur, scale=1.0, offset=128), cmu, scale=2.0, offset=-64)
    normal_dx_from_gray(detail, strength=5.2).save(OUT_DIR / 'T_SaroV2_CMU_Painted_N.png', optimize=True)
    # Darken deepest mortar grooves slightly in BC so block courses read under soft fill lighting
    cmu_bc = Image.open(OUT_DIR / 'T_SaroV2_CMU_Painted_BC.png').convert('RGB')
    mortar_mask = blur.point(lambda v: max(210, min(255, int(198 + v * 0.45))))
    cmu_bc = ImageChops.multiply(cmu_bc, Image.merge('RGB', (mortar_mask, mortar_mask, mortar_mask)))
    cmu_bc.save(OUT_DIR / 'T_SaroV2_CMU_Painted_BC.png', optimize=True)
    # Semi-matte enamel ~0.58; darker pores slightly rougher ~0.78
    cmu_r = ImageOps.invert(cmu).point(lambda v: max(115, min(220, int(125 + v * 0.35))))
    cmu_r.save(OUT_DIR / 'T_SaroV2_CMU_Painted_R.png', optimize=True)

    # 2. Monument Plaque
    mon_l = Image.open(OUT_DIR / 'T_SaroV2_MonumentPlaque_BC.png').convert('L')
    mon_smooth = mon_l.filter(ImageFilter.GaussianBlur(radius=1.2))
    normal_dx_from_gray(mon_smooth, strength=2.8).save(OUT_DIR / 'T_SaroV2_MonumentPlaque_N.png', optimize=True)
    mon_m = mon_l.point(lambda v: max(12, min(220, int((v - 75) * 2.1))))
    mon_m.save(OUT_DIR / 'T_SaroV2_MonumentPlaque_M.png', optimize=True)
    # Keep navy enamel (v < 110) matte (0.74..0.84 -> 188..214) so dusk grazing light never washes out plaque; silver text satin (0.32..0.40 -> 82..102)
    mon_r = mon_l.point(lambda v: max(188, min(214, int(214 - v * 0.23))) if v < 110 else max(82, min(110, int(126 - (v - 110) * 0.30))))
    mon_r.save(OUT_DIR / 'T_SaroV2_MonumentPlaque_R.png', optimize=True)

    # 3. Vending Front (1024x2048)
    ven = Image.open(OUT_DIR / 'T_SaroV2_VendingFront_BC.png').convert('RGB')
    w, h = ven.size
    normal_dx_from_gray(ven.convert('L'), strength=1.5).save(OUT_DIR / 'T_SaroV2_VendingFront_N.png', optimize=True)

    ven_r = Image.new('L', (w, h), 130)  # walnut/steel ~0.51
    dr = ImageDraw.Draw(ven_r)
    dr.rectangle((int(w * 0.025), int(h * 0.058), int(w * 0.975), int(h * 0.172)), fill=60)  # marquee semi-gloss
    dr.rectangle((int(w * 0.085), int(h * 0.188), int(w * 0.735), int(h * 0.755)), fill=36)  # glass front 0.14
    ven_r.save(OUT_DIR / 'T_SaroV2_VendingFront_R.png', optimize=True)

    em_mask = Image.new('L', (w, h), 0)
    de = ImageDraw.Draw(em_mask)
    de.rectangle((int(w * 0.025), int(h * 0.058), int(w * 0.975), int(h * 0.172)), fill=245)  # marquee lit
    de.rectangle((int(w * 0.085), int(h * 0.188), int(w * 0.735), int(h * 0.755)), fill=110)  # snacks softly lit behind glass
    de.rectangle((int(w * 0.790), int(h * 0.210), int(w * 0.925), int(h * 0.275)), fill=180)  # LED display
    em_mask = em_mask.filter(ImageFilter.GaussianBlur(radius=2.0))
    ven_em = ImageChops.multiply(ven, Image.merge('RGB', (em_mask, em_mask, em_mask)))
    ven_em.save(OUT_DIR / 'T_SaroV2_VendingFront_E.png', optimize=True)

    # 4. Corridor Posters Roughness
    pos_l = Image.open(OUT_DIR / 'T_SaroV2_CorridorPosters_BC.png').convert('L')
    pos_r = pos_l.point(lambda v: max(95, min(185, int(155 - v * 0.14))))
    pos_r.save(OUT_DIR / 'T_SaroV2_CorridorPosters_R.png', optimize=True)

    print('All SARO V2 PBR maps generated cleanly.')


if __name__ == '__main__':
    main()
