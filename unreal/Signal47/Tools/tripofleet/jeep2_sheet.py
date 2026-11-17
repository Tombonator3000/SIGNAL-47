"""Jeep 2: critic sheet, Tom's reference beside our stills in one PNG (system python3 + PIL).

  python3 jeep2_sheet.py out.png reference.png still1.png [still2.png still3.png]
"""
import sys
from PIL import Image, ImageDraw

out, paths = sys.argv[1], sys.argv[2:]
W, H = 1280, 720
cols = 2; rows = (len(paths) + 1) // 2
sheet = Image.new('RGB', (W * cols, H * rows), (20, 20, 20)); d = ImageDraw.Draw(sheet)
for i, path in enumerate(paths):
    im = Image.open(path).convert('RGB'); k = min(W / im.width, H / im.height)
    im = im.resize((round(im.width * k), round(im.height * k)), Image.LANCZOS)
    x, y = (i % cols) * W, (i // cols) * H
    sheet.paste(im, (x + (W - im.width) // 2, y + (H - im.height) // 2))
    d.text((x + 12, y + 8), ('REFERENCE: ' if i == 0 else 'OURS: ') + path.split('/')[-1], fill=(255, 230, 90))
sheet.save(out); print(out)
