#!/usr/bin/env python3
"""Pure-PIL (no numpy) texture preprocessor for D330 build_counter_extras.py.
Crops/resizes all raw photo-generated 1986 texture sheets & Polyhaven radio textures into
OUT_DIR/prep/*.png (plus raw uint8 .bin buffers if needed) so Blender 5.2.2 (which has numpy)
can load them via bpy.data.images without needing Pillow inside Blender's embedded python.
"""
import os
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

RAW_DIR = Path(os.environ.get("S47_D330_RAW_TEX", "/home/tom/scratch-bm/d330-codex/textures_raw")).resolve()
RADIO_DIR = Path("/home/tom/Assets/signal47-free/polyhaven/vintage_radio_transceiver/textures")
OUT_DIR = Path(sys.argv[1] if len(sys.argv) > 1 else os.path.expanduser("~/scratch-bm/d330-codex/counter_extras/out")).resolve()
PREP_DIR = OUT_DIR / "_prep"
PREP_DIR.mkdir(parents=True, exist_ok=True)
OUT_DIR.mkdir(parents=True, exist_ok=True)


def get_font(size, bold=True):
    for p in (
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf" if bold else "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
    ):
        if os.path.exists(p):
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()


def main():
    cs = Image.open(RAW_DIR / "tex_counter_surfaces_1986.png").convert("RGB")
    cs.crop((1024, 0, 2048, 1024)).resize((1024, 1024), Image.Resampling.LANCZOS).save(PREP_DIR / "bag.png")
    cs.crop((0, 1024, 1024, 2048)).resize((737, 1024), Image.Resampling.LANCZOS).save(PREP_DIR / "fuel_note.png")
    cs.crop((42, 76, 982, 996)).resize((512, 512), Image.Resampling.LANCZOS).save(PREP_DIR / "wheel.png")
    cs.crop((1024, 1024, 2048, 2048)).resize((512, 256), Image.Resampling.LANCZOS).save(PREP_DIR / "jbox_panel.png")

    # Stamped Brass Trade Token relief (grayscale) + crisp plaques
    tok = Image.new("L", (1024, 512), 128)
    td = ImageDraw.Draw(tok)
    tcx, tcy, rad = 512, 256, 228
    td.ellipse((tcx - rad, tcy - rad, tcx + rad, tcy + rad), outline=235, width=22)
    td.ellipse((tcx - rad + 26, tcy - rad + 26, tcx + rad - 26, tcy + rad - 26), outline=200, width=8)
    f_tok = get_font(42, True)
    td.text((tcx, tcy - 86), "1 TRADE TOKEN", fill=225, font=f_tok, anchor="mm")
    td.text((tcx, tcy + 88), "CALICHE NM 1986", fill=225, font=f_tok, anchor="mm")
    td.rectangle((tcx - 28, tcy - 44, tcx + 28, tcy + 46), fill=220)
    td.rectangle((tcx - 16, tcy - 32, tcx + 16, tcy - 4), fill=110)
    tok.convert("RGB").save(PREP_DIR / "token_relief.png")

    jl = Image.open(RAW_DIR / "tex_jar_labels_calendar_1986.png").convert("RGB")
    jl.crop((0, 0, 1024, 1024)).resize((512, 272), Image.Resampling.LANCZOS).save(PREP_DIR / "lbl_eggs.png")
    jl.crop((1024, 0, 2048, 1024)).resize((512, 272), Image.Resampling.LANCZOS).save(PREP_DIR / "lbl_sticks.png")
    jl.crop((0, 1024, 1024, 2048)).resize((512, 276), Image.Resampling.LANCZOS).save(PREP_DIR / "lbl_gumballs.png")
    jl.crop((1024, 1024, 2048, 2048)).resize((1024, 512), Image.Resampling.LANCZOS).save(PREP_DIR / "calendar.png")

    sc = Image.open(RAW_DIR / "tex_soda_crates_1986.png").convert("RGB")
    sc.resize((1024, 512), Image.Resampling.LANCZOS).save(PREP_DIR / "soda_crates.png")

    # Enamel NO CHECKS plaque & COLD POP topper
    nc = Image.new("RGB", (1024, 512), (214, 204, 181))
    ncd = ImageDraw.Draw(nc)
    ncd.rectangle((28, 28, 996, 484), outline=(156, 36, 30), width=12)
    ncd.text((512, 194), "NO CHECKS", fill=(156, 34, 28), font=get_font(104, True), anchor="mm")
    ncd.text((512, 358), "THANK YOU", fill=(44, 40, 38), font=get_font(56, True), anchor="mm")
    nc.save(PREP_DIR / "no_checks.png")

    cp = Image.new("RGB", (1024, 1024), (219, 178, 41))
    cpd = ImageDraw.Draw(cp)
    cpd.rectangle((36, 36, 988, 988), outline=(168, 34, 28), width=18)
    cpd.text((512, 286), "COLD", fill=(168, 30, 24), font=get_font(170, True), anchor="mm")
    cpd.text((512, 512), "POP", fill=(168, 30, 24), font=get_font(170, True), anchor="mm")
    cpd.text((512, 778), "79c / 6-PK", fill=(32, 28, 24), font=get_font(104, True), anchor="mm")
    cp.save(PREP_DIR / "cold_pop.png")

    # Polyhaven DeskRadio textures -> PNG + channel splits directly with Pillow
    for out_prefix, src_prefix in [("DeskRadioBody", "vintage_radio_transceiver"), ("DeskRadioAcc", "vintage_radio_transceiver_accessories")]:
        Image.open(RADIO_DIR / f"{src_prefix}_diff_2k.jpg").convert("RGB").save(OUT_DIR / f"T_CalicheLift_{out_prefix}_BC.png")
        nor = Image.open(RADIO_DIR / f"{src_prefix}_nor_gl_2k.jpg").convert("RGB")
        nor.save(OUT_DIR / f"T_CalicheLift_{out_prefix}_N.png")
        r_ch, g_ch, b_ch = nor.split()
        g_dx = g_ch.point(lambda v: 255 - v)
        Image.merge("RGB", (r_ch, g_dx, b_ch)).save(OUT_DIR / f"T_CalicheLift_{out_prefix}_N_DX.png")
        arm = Image.open(RADIO_DIR / f"{src_prefix}_arm_2k.jpg").convert("RGB")
        _, ch_r, ch_m = arm.split()
        ch_r.save(OUT_DIR / f"T_CalicheLift_{out_prefix}_R.png")
        ch_m.save(OUT_DIR / f"T_CalicheLift_{out_prefix}_M.png")

    # 3 Reyes UV Phosphor Note Cutouts (1024x340 RGBA PNG)
    sheet = Image.open(RAW_DIR / "tex_uv_reyes_notes.png").convert("RGB")
    w, h = sheet.size
    band_h = h // 3
    for i in range(3):
        crop = sheet.crop((0, i * band_h, w, (i + 1) * band_h if i < 2 else h)).resize((1024, 340), Image.Resampling.LANCZOS)
        r_c, g_c, b_c = crop.split()
        # Use max channel luminance for clean alpha cutout
        lum_px = [max(rp, gp, bp) for rp, gp, bp in zip(r_c.getdata(), g_c.getdata(), b_c.getdata())]
        a_im = Image.new("L", crop.size)
        a_im.putdata([min(255, max(0, int((lv - 30) * 255 / 92))) for lv in lum_px])
        c_rgb = Image.new("RGB", crop.size, (184, 250, 255))
        Image.merge("RGBA", (*c_rgb.split(), a_im)).save(OUT_DIR / f"T_CalicheUvNote_{i}.png")

    print("PREP_TEXTURES_DONE", PREP_DIR, flush=True)


if __name__ == "__main__":
    main()
