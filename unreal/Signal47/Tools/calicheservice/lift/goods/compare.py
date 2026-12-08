"""Setter forhåndsvisningene ved siden av Codex-referansene (look/gpt/<visning>/gpt1986.png), og lager et kontaktark.

  <venv>/bin/python compare.py
"""
from pathlib import Path

from PIL import Image, ImageDraw

HERE = Path(__file__).resolve().parent
PRE = HERE / 'preview'
GPT = Path.home() / 'scratch-bm/night-20261207/look/gpt'


def side(a, b, out, la, lb):
    A, B = Image.open(a).convert('RGB'), Image.open(b).convert('RGB')
    h = 540
    A = A.resize((int(A.width * h / A.height), h), Image.LANCZOS)
    B = B.resize((int(B.width * h / B.height), h), Image.LANCZOS)
    s = Image.new('RGB', (A.width + B.width + 6, h + 22), (20, 20, 20))
    s.paste(A, (0, 22)); s.paste(B, (A.width + 6, 22))
    d = ImageDraw.Draw(s)
    d.text((6, 5), la, fill=(230, 230, 230)); d.text((A.width + 12, 5), lb, fill=(230, 230, 230))
    s.save(out, quality=90)
    print('skrev', out)


if (PRE / 'gondol.png').is_file():
    side(PRE / 'gondol.png', GPT / 'reol-gang/gpt1986.png', PRE / 'sammenlign_reol.jpg', 'goods: gondol B nord, seksjon 1, halvtom (Cycles)', 'Codex-referanse reol-gang (gpt1986)')
if (PRE / 'kjoler.png').is_file():
    side(PRE / 'kjoler.png', GPT / 'kjoel/gpt1986.png', PRE / 'sammenlign_kjoel.jpg', 'goods: kjøler dør 1 åpen, halvtom (Cycles)', 'Codex-referanse kjoel (gpt1986)')
names = [n for n in ('front', 'trekvart', 'naer', 'gondol', 'kjoler', 'kartong') if (PRE / (n + '.png')).is_file()]
if names:
    tiles = [Image.open(PRE / (n + '.png')).convert('RGB').resize((640, 360), Image.LANCZOS) for n in names]
    s = Image.new('RGB', (1280 + 6, ((len(tiles) + 1) // 2) * 366), (20, 20, 20))
    for i, t in enumerate(tiles):
        s.paste(t, ((i % 2) * 646, (i // 2) * 366))
    s.save(PRE / 'kontaktark.jpg', quality=88)
    print('skrev kontaktark med', names)
