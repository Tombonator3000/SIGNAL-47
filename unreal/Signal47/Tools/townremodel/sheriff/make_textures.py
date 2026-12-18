"""Egne prosedyrale teksturer til lensmannskontoret (PIL, fast frø) og kopi av prosjektkartene som brukes.

python3 make_textures.py  ->  ~/Assets/townremodel-20261118/sheriff/textures/{T_Sheriff_*.png, tom_*.png, tb_*.png}
Egne: rennemerker, slitemerker, kork, trykkark (kalender 1986, diplom, ti-koder, vaktliste), etterlysninger, fylkeskart,
permrygger, mappefaner, instrument, flagg. All tekst og alle figurer er egne; ingen ekte personer, merker eller våpenskjold.
"""
import math
import random
import shutil
import subprocess
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageChops

import materials as MT

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[4]
MAIN = Path('/home/tom/SIGNAL-47')           # hovedkopien: bare lesing, for kart som ikke er sjekket ut i denne arbeidskopien
OUT = Path.home() / 'Assets/townremodel-20261118/sheriff/textures'
OUT.mkdir(parents=True, exist_ok=True)
INK = (30, 28, 26)


def noise(size, seed, blur, lo, hi):
    r = random.Random(seed)
    n = Image.new('L', (size // 4, size // 4))
    n.putdata([r.randint(lo, hi) for _ in range((size // 4) ** 2)])
    return n.resize((size, size), Image.BICUBIC).filter(ImageFilter.GaussianBlur(blur))


def worn(im, seed, lo=108, hi=142):
    n = noise(1024, seed, 2, lo, hi).resize(im.size)
    return ImageChops.multiply(im, Image.merge('RGB', [n.point(lambda v: min(255, v * 2))] * 3))


def big(im, x, y, t, fill=INK, k=3):
    tmp = Image.new('L', (len(t) * 7 + 4, 14), 0)
    ImageDraw.Draw(tmp).text((1, 1), t, fill=255)
    tmp = tmp.resize((tmp.width * k, tmp.height * k), Image.NEAREST)
    im.paste(Image.new('RGB', tmp.size, fill), (int(x), int(y)), tmp)


def mid(im, x0, x1, y, t, fill=INK, k=3):
    big(im, (x0 + x1) / 2 - (len(t) * 7 + 4) * k / 2, y, t, fill, k)


def stain():
    W, H = 256, 512
    r = random.Random(3)
    a = Image.new('L', (W, H), 0)
    d = ImageDraw.Draw(a)
    for _ in range(26):
        x, w, L = r.randint(8, W - 8), r.randint(3, 16), r.randint(H // 4, H - 10)
        for y in range(0, L, 4):
            v = int(120 * (1 - y / L) ** 1.5)
            d.rectangle([x - w // 2, y, x + w // 2, y + 4], fill=max(v, a.getpixel((x, y))))
    a = a.filter(ImageFilter.GaussianBlur(5))
    edge = Image.new('L', (W, H), 0)
    ImageDraw.Draw(edge).rectangle([14, 0, W - 14, H], fill=255)
    a = ImageChops.multiply(a, edge.filter(ImageFilter.GaussianBlur(8)))
    Image.merge('RGBA', [Image.new('L', (W, H), 52), Image.new('L', (W, H), 40), Image.new('L', (W, H), 28), a]).save(OUT / 'T_Sheriff_Stain.png')


def scuff():
    """Slitemerker: korte mørke streker og en avslitt flekk, tones ut mot kanten (alfa)."""
    S = 256
    r = random.Random(8)
    a = Image.new('L', (S, S), 0)
    d = ImageDraw.Draw(a)
    d.ellipse([40, 60, S - 40, S - 60], fill=46)
    for _ in range(70):
        x, y, L, ang = r.randint(30, S - 30), r.randint(30, S - 30), r.randint(10, 60), r.uniform(-.5, .5)
        d.line([x, y, x + L * math.cos(ang), y + L * math.sin(ang)], fill=r.randint(60, 150), width=r.randint(1, 3))
    a = a.filter(ImageFilter.GaussianBlur(1.6))
    edge = Image.new('L', (S, S), 0)
    ImageDraw.Draw(edge).ellipse([18, 18, S - 18, S - 18], fill=255)
    a = ImageChops.multiply(a, edge.filter(ImageFilter.GaussianBlur(14)))
    Image.merge('RGBA', [Image.new('L', (S, S), 26), Image.new('L', (S, S), 23), Image.new('L', (S, S), 20), a]).save(OUT / 'T_Sheriff_Scuff.png')


def water_stain():
    """Vannskjold på himlingsplate: ujevn brun flekk med mørkere rand (alfa)."""
    S = 256
    n = noise(S, 61, 10, 0, 255)
    edge = Image.new('L', (S, S), 0)
    ImageDraw.Draw(edge).ellipse([34, 34, S - 34, S - 34], fill=255)
    edge = edge.filter(ImageFilter.GaussianBlur(26))
    blob = ImageChops.multiply(n.point(lambda v: min(255, int(v * 1.7))), edge).point(lambda v: 255 if v > 92 else 0).filter(ImageFilter.GaussianBlur(3))
    inner = blob.filter(ImageFilter.GaussianBlur(9)).point(lambda v: 255 if v > 200 else 0).filter(ImageFilter.GaussianBlur(5))
    ring = ImageChops.subtract(blob, inner.point(lambda v: int(v * .62)))
    a = ring.point(lambda v: int(v * .62))
    Image.merge('RGBA', [Image.new('L', (S, S), 112), Image.new('L', (S, S), 84), Image.new('L', (S, S), 48), a]).save(OUT / 'T_Sheriff_WaterStain.png')


def cork():
    S = 512
    r = random.Random(5)
    im = Image.merge('RGB', [noise(S, 20 + k, 1, a, b) for k, (a, b) in enumerate(((150, 200), (105, 150), (60, 95)))])
    d = ImageDraw.Draw(im)
    for _ in range(2600):
        x, y, s = r.randint(0, S), r.randint(0, S), r.randint(1, 3)
        d.ellipse([x, y, x + s, y + s], fill=r.choice([(95, 62, 34), (190, 150, 100), (120, 82, 46)]))
    im.filter(ImageFilter.GaussianBlur(.6)).save(OUT / 'T_Sheriff_Cork.png')


def spines():
    W, H = 1024, 512
    r = random.Random(47)
    im = Image.new('RGB', (W, H), (60, 50, 40))
    d = ImageDraw.Draw(im)
    pal = [(60, 66, 60), (120, 44, 40), (44, 60, 70), (70, 62, 58), (150, 132, 96), (40, 40, 44), (90, 104, 70), (112, 96, 70)]
    x = 0
    while x < W:
        w = r.choice([40, 48, 56, 64])
        c = tuple(max(0, min(255, v + r.randint(-12, 12))) for v in r.choice(pal))
        d.rectangle([x, 0, min(W, x + w) - 1, H], fill=c)
        d.line([x, 0, x, H], fill=(24, 22, 20), width=2)
        ly = r.randint(70, 150)
        d.rectangle([x + 6, ly, x + w - 6, ly + 150], fill=(226, 218, 196))
        for k in range(r.randint(3, 7)):
            d.line([x + 10, ly + 14 + k * 18, x + w - 10, ly + 14 + k * 18], fill=(60, 56, 60), width=2)
        d.ellipse([x + w / 2 - 8, 400, x + w / 2 + 8, 416], outline=(190, 190, 186), width=3)
        x += w
    worn(im, 9, 100, 156).save(OUT / 'T_Sheriff_Spines.png')


def folders():
    """Hengemapper sett forfra: manilakanter med faner og maskinskrevne etiketter."""
    W, H = 1024, 256
    r = random.Random(86)
    im = Image.new('RGB', (W, H), (150, 120, 72))
    d = ImageDraw.Draw(im)
    x = 0
    while x < W:
        w = r.choice([10, 12, 14, 18])
        c = r.choice([(176, 146, 92), (166, 134, 82), (188, 160, 106), (150, 122, 76), (120, 128, 96)])
        d.rectangle([x, 44, x + w - 1, H], fill=c)
        d.line([x, 44, x, H], fill=(84, 64, 36), width=1)
        if r.random() < .5:
            tx = r.choice([0, 1, 2])
            d.rectangle([x, 12 + tx * 8, x + w + 22, 44], fill=(206, 190, 150), outline=(96, 80, 50))
            d.line([x + 3, 26 + tx * 8, x + w + 18, 26 + tx * 8], fill=(40, 40, 46), width=2)
        x += w
    worn(im, 12).save(OUT / 'T_Sheriff_Folders.png')


def meter():
    S = 256
    im = Image.new('RGB', (S, S), (224, 200, 140))
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, S - 1, S - 1], outline=(20, 18, 16), width=10)
    cx, cy, R = S / 2, S * .92, S * .62
    for k in range(21):
        a = math.radians(-50 + k * 5)
        col = (170, 30, 20) if k >= 15 else INK
        l = 16 if k % 5 == 0 else 9
        d.line([cx + math.sin(a) * R, cy - math.cos(a) * R, cx + math.sin(a) * (R - l), cy - math.cos(a) * (R - l)], fill=col, width=3)
    d.arc([cx - R, cy - R, cx + R, cy + R], 220, 295, fill=INK, width=3)
    d.arc([cx - R, cy - R, cx + R, cy + R], 295, 320, fill=(170, 30, 20), width=6)
    a = math.radians(-22)
    d.line([cx, cy, cx + math.sin(a) * (R - 6), cy - math.cos(a) * (R - 6)], fill=(10, 10, 10), width=3)
    big(im, S * .3, S * .56, 'SIGNAL', k=2)
    d.rectangle([0, S * .86, S, S], fill=(20, 18, 16))
    im.save(OUT / 'T_Sheriff_Meter.png')


def flag():
    """Enkelt stripeflagg med stjernefelt (generisk, sett sammenrullet på stang)."""
    W, H = 512, 256
    im = Image.new('RGB', (W, H), (190, 184, 170))
    d = ImageDraw.Draw(im)
    for k in range(13):
        if k % 2 == 0:
            d.rectangle([0, k * H / 13, W, (k + 1) * H / 13], fill=(140, 36, 34))
    d.rectangle([0, 0, W * .4, H * 7 / 13], fill=(34, 42, 84))
    for j in range(5):
        for i in range(6):
            d.ellipse([14 + i * 32, 12 + j * 26, 22 + i * 32, 20 + j * 26], fill=(214, 210, 200))
    worn(im, 5).save(OUT / 'T_Sheriff_Flag.png')


def prints():
    """2 x 2 trykkark: 0 kalender november 1986, 1 diplom, 2 ti-koder, 3 vaktliste."""
    S = 512
    im = Image.new('RGB', (S * 2, S * 2), (230, 224, 204))
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, S - 1, 150], fill=(44, 70, 56))
    mid(im, 0, S, 24, 'NOVEMBER 1986', (240, 236, 220), 4)
    mid(im, 0, S, 104, 'CALICHE FEED & SEED', (240, 236, 220), 2)
    for k, t in enumerate('SMTWTFS'):
        big(im, 34 + k * 66, 165, t, k=3)
    day = 1
    for row in range(6):
        for col in range(7):
            if (row == 0 and col < 6) or day > 30:
                continue
            x, y = 22 + col * 66, 212 + row * 48
            d.rectangle([x, y, x + 62, y + 44], outline=(120, 110, 100))
            big(im, x + 8, y + 6, str(day), k=2)
            if day < 18:
                d.line([x + 6, y + 38, x + 56, y + 6], fill=(150, 40, 30), width=3)
            day += 1
    ox = S
    d.rectangle([ox + 16, 16, ox + S - 16, S - 16], outline=(60, 70, 60), width=6)
    d.rectangle([ox + 30, 30, ox + S - 30, S - 30], outline=(60, 70, 60), width=2)
    mid(im, ox, ox + S, 60, 'CERTIFICATE', k=4)
    mid(im, ox, ox + S, 130, 'OF COMMISSION', k=3)
    mid(im, ox, ox + S, 196, 'DEPUTY SHERIFF', k=3)
    mid(im, ox, ox + S, 250, 'COUNTY OF THE MESA, NEW MEXICO', k=2)
    for k in range(5):
        d.line([ox + 70, 300 + k * 22, ox + S - 70, 300 + k * 22], fill=(90, 90, 96), width=2)
    pts = [(ox + 120 + 44 * math.cos(math.radians(90 + k * 36)) * (1 if k % 2 == 0 else .45), 440 - 44 * math.sin(math.radians(90 + k * 36)) * (1 if k % 2 == 0 else .45)) for k in range(10)]
    d.polygon(pts, fill=(170, 130, 50), outline=(90, 64, 20))
    d.line([ox + 270, 462, ox + 440, 462], fill=(30, 30, 60), width=2)
    oy = S
    d.rectangle([0, oy, S - 1, oy + S - 1], fill=(236, 228, 196))
    mid(im, 0, S, oy + 22, 'RADIO TEN-CODES', k=3)
    codes = (('10-1', 'RECEIVING POORLY'), ('10-4', 'ACKNOWLEDGED'), ('10-7', 'OUT OF SERVICE'), ('10-8', 'IN SERVICE'), ('10-9', 'REPEAT'), ('10-20', 'LOCATION'),
             ('10-22', 'DISREGARD'), ('10-23', 'ARRIVED AT SCENE'), ('10-33', 'EMERGENCY'), ('10-42', 'END OF WATCH'))
    for k, (a, b) in enumerate(codes):
        big(im, 40, oy + 84 + k * 41, a, (120, 30, 24), 2)
        big(im, 150, oy + 84 + k * 41, b, k=2)
        d.line([40, oy + 116 + k * 41, S - 40, oy + 116 + k * 41], fill=(170, 160, 136))
    d.rectangle([ox, oy, ox + S - 1, oy + S - 1], fill=(222, 216, 198))
    mid(im, ox, ox + S, oy + 22, 'DUTY ROSTER', k=3)
    mid(im, ox, ox + S, oy + 70, 'WEEK OF NOV 17', k=2)
    for k in range(8):
        y = oy + 120 + k * 46
        d.line([ox + 30, y, ox + S - 30, y], fill=(110, 104, 96), width=2)
    for x in (30, 150, 270, 390, 482):
        d.line([ox + x, oy + 120, ox + x, oy + 120 + 7 * 46], fill=(110, 104, 96), width=2)
    for k, t in enumerate(('DAY', 'EVE', 'NIGHT')):
        big(im, ox + 172 + k * 120, oy + 128, t, k=2)
    for k, t in enumerate(('MON', 'TUE', 'WED', 'THU', 'FRI', 'SAT')):
        big(im, ox + 44, oy + 176 + k * 46, t, k=2)
        for c in range(3):
            if (k + c) % 3:
                d.line([ox + 170 + c * 120, oy + 196 + k * 46, ox + 250 + c * 120, oy + 190 + k * 46], fill=(40, 44, 90), width=3)
    worn(im, 31).save(OUT / 'T_Sheriff_Prints.png')


def lens():
    """Prismatisk linse til armaturene: små pyramideruter, lyse med mørkere fuger og to rørskygger."""
    S = 256
    im = Image.new('RGB', (S, S), (236, 240, 244))
    d = ImageDraw.Draw(im)
    for k in range(0, S, 8):
        d.line([k, 0, k, S], fill=(196, 204, 212))
        d.line([0, k, S, k], fill=(196, 204, 212))
    for j in range(0, S, 8):
        for i in range(0, S, 8):
            d.point((i + 4, j + 4), fill=(255, 255, 255))
    glowm = Image.new('L', (S, S), 150)
    gd = ImageDraw.Draw(glowm)
    gd.rectangle([S * .22, 0, S * .34, S], fill=255)
    gd.rectangle([S * .66, 0, S * .78, S], fill=255)
    glowm = glowm.filter(ImageFilter.GaussianBlur(14))
    ImageChops.multiply(im, Image.merge('RGB', [glowm] * 3)).save(OUT / 'T_Sheriff_Lens.png')


def traffic():
    """Gangspor: langt, mykt mørkt bånd med ujevn kant (alfa)."""
    W, H = 128, 512
    n = noise(512, 91, 6, 60, 200).resize((W, H))
    band = Image.new('L', (W, H), 0)
    ImageDraw.Draw(band).rectangle([30, 26, W - 30, H - 26], fill=255)
    band = band.filter(ImageFilter.GaussianBlur(20))
    a = ImageChops.multiply(band, n).point(lambda v: int(v * .55))
    Image.merge('RGBA', [Image.new('L', (W, H), 34), Image.new('L', (W, H), 30), Image.new('L', (W, H), 26), a]).save(OUT / 'T_Sheriff_Traffic.png')


def typed(im, x0, x1, y, lines, k=1, fill=INK, gap=16):
    for i, t in enumerate(lines):
        big(im, x0, y + i * gap * k, t[:int((x1 - x0) / (7 * k))], fill, k)


def notices():
    """2 x 2 maskinskrevne oppslag og kort: fylkesmelding, vaktmelding, auksjon, tapt hund."""
    S = 512
    im = Image.new('RGB', (S * 2, S * 2), (232, 226, 206))
    d = ImageDraw.Draw(im)
    sheets = (('COUNTY OF THE MESA', ['OFFICE OF THE SHERIFF', '', 'TO ALL RESIDENTS:', 'BURN PERMITS ARE REQUIRED', 'FROM NOV 1 THROUGH APR 30.', 'APPLY AT THIS OFFICE,', 'WEEKDAYS 8 TO 5.', '', 'LIVESTOCK ON COUNTY ROAD 9', 'IS THE OWNER\'S LIABILITY.', '', '          - SHERIFF\'S DEPT.']),
              ('MEMORANDUM', ['TO:   ALL DEPUTIES', 'FROM: SUBSTATION, CALICHE', 'DATE: NOV 14 1986', '', 'LOG ALL NIGHT CALLS ON', 'THE DISPATCH SHEET. NO', 'EXCEPTIONS. RADIO CHECKS', 'ON THE HOUR AFTER 2200.', '', 'UNIT 2 IS DUE FOR TIRES.']),
              ('SHERIFF\'S SALE', ['BY ORDER OF THE COURT', '', '1 STOCK TRAILER, 16 FT', '1 WELDER, GAS DRIVEN', '40 JOINTS DRILL PIPE', 'MISC. HAND TOOLS', '', 'SAT NOV 22, 10 AM', 'COUNTY YARD, MESA', 'TERMS: CASH']),
              ('LOST DOG', ['BLUE HEELER, MALE', 'ANSWERS TO "DUKE"', 'LAST SEEN NEAR THE', 'OLD SARO ROAD GATE', 'SUN NIGHT.', '', 'CALL FEED & SEED', 'OR LEAVE WORD HERE.', '', 'REWARD']))
    for k, (head, lines) in enumerate(sheets):
        ox, oy = (k % 2) * S, (k // 2) * S
        d.rectangle([ox + 6, oy + 6, ox + S - 6, oy + S - 6], outline=(150, 142, 120), width=2)
        mid(im, ox, ox + S, oy + 34, head, k=4 if len(head) < 12 else 3)
        d.line([ox + 50, oy + 100, ox + S - 50, oy + 100], fill=INK, width=3)
        typed(im, ox + 44, ox + S - 30, oy + 126, lines, 2, gap=14)
    worn(im, 55, 104, 140).save(OUT / 'T_Sheriff_Notices.png')


def wanted():
    """2 x 2 etterlysninger og oppslag: tegnede silhuetter, egen tekst, ingen ekte personer."""
    S = 512
    r = random.Random(1986)
    im = Image.new('RGB', (S * 2, S * 2), (222, 212, 184))
    d = ImageDraw.Draw(im)
    heads = (('WANTED', 'BY THE COUNTY OF THE MESA', ['ARMED ROBBERY, MESA, 9-12-86', 'WHITE MALE, 30-35, 5 FT 10', 'BROWN HAIR, SCAR LEFT HAND', 'DRIVES A GREEN PICKUP', 'CONSIDER ARMED'], 'NOTIFY ANY PEACE OFFICER'),
             ('MISSING', 'HAVE YOU SEEN THIS PERSON', ['LAST SEEN OCT 1986', 'NEAR CALICHE, N.M.', 'AGE 41, 5 FT 8, 160 LBS', 'TAN JACKET, WORK BOOTS', 'COUNTY EMPLOYEE'], 'CALL THE SHERIFF, CALICHE'),
             ('WANTED', 'FOR QUESTIONING', ['CATTLE THEFT, DRY WELLS', 'TWO MEN, STOCK TRAILER', 'NO PLATES, NIGHT OF 10-30', 'BRAND: ROCKING K'], 'REWARD $250'),
             ('NOTICE', 'BY ORDER OF THE COUNTY', ['CURFEW FOR MINORS 10 PM', 'NO FIREARMS DISCHARGED', 'WITHIN TOWN LIMITS.', 'ROAD TO THE SARO ARRAY', 'IS CLOSED AFTER DARK', 'EXCEPT TO STAFF.'], 'SHERIFF, SUBSTATION CALICHE'))
    for k, (h, a, lines, b) in enumerate(heads):
        ox, oy = (k % 2) * S, (k // 2) * S
        d.rectangle([ox + 10, oy + 10, ox + S - 10, oy + S - 10], outline=(60, 50, 40), width=4)
        mid(im, ox, ox + S, oy + 22, h, (120, 24, 20) if h != 'NOTICE' else INK, 6)
        mid(im, ox, ox + S, oy + 110, a, k=2)
        if h == 'NOTICE':
            d.line([ox + 60, oy + 150, ox + S - 60, oy + 150], fill=INK, width=3)
            typed(im, ox + 60, ox + S - 40, oy + 180, lines, 2, gap=18)
        else:   # fotorute med raster: skuldre og hode uten trekk, ingen hatt
            d.rectangle([ox + 30, oy + 150, ox + 220, oy + 390], fill=(168, 162, 148), outline=INK, width=3)
            cx = ox + 125
            d.ellipse([cx - 44, oy + 186, cx + 44, oy + 292], fill=(84, 80, 74))
            d.polygon([(cx - 90, oy + 390), (cx - 70, oy + 322), (cx - 28, oy + 296), (cx + 28, oy + 296), (cx + 70, oy + 322), (cx + 90, oy + 390)], fill=(84, 80, 74))
            for j in range(0, 240, 6):
                d.line([ox + 31, oy + 151 + j, ox + 219, oy + 151 + j], fill=(150, 144, 132))
            typed(im, ox + 240, ox + S - 16, oy + 160, lines, 1, gap=30)
            for j in range(5):
                d.line([ox + 240, oy + 330 + j * 14, ox + S - 30 - r.randint(0, 80), oy + 330 + j * 14], fill=(90, 86, 80), width=2)
        mid(im, ox, ox + S, oy + 430, b, (120, 24, 20), 2)
    worn(im, 77, 100, 140).save(OUT / 'T_Sheriff_Wanted.png')


def county_map():
    """Fylkeskart: rutenett, høydedrag, veier og stedsnavn fra spillet (Caliche, Mesa). Nålene er geometri."""
    W, H = 1024, 704
    r = random.Random(47)
    im = Image.new('RGB', (W, H), (214, 204, 170))
    d = ImageDraw.Draw(im)
    for k in range(60):
        cx, cy, a, b = r.randint(0, W), r.randint(0, H), r.randint(40, 190), r.randint(30, 120)
        for j in range(3):
            d.ellipse([cx - a + j * 14, cy - b + j * 10, cx + a - j * 14, cy + b - j * 10], outline=(186, 170, 130))
    for x in range(0, W, 64):
        d.line([x, 0, x, H], fill=(170, 160, 132))
    for y in range(0, H, 64):
        d.line([0, y, W, y], fill=(170, 160, 132))
    d.line([(0, 420), (260, 400), (520, 352), (760, 360), (W, 300)], fill=(150, 40, 30), width=7, joint='curve')
    d.line([(520, 0), (508, 200), (520, 352), (560, 520), (540, H)], fill=(150, 40, 30), width=5, joint='curve')
    for pts in ([(120, 700), (200, 520), (260, 400)], [(760, 360), (820, 200), (980, 120)], [(300, 60), (420, 150), (508, 200)], [(560, 520), (720, 560), (900, 640)]):
        d.line(pts, fill=(60, 56, 50), width=3, joint='curve')
    d.line([(0, 110), (300, 180), (640, 120), (W, 210)], fill=(70, 100, 130), width=3, joint='curve')
    for x, y, t in ((520, 352, 'CALICHE'), (820, 200, 'MESA'), (200, 520, 'DRY WELLS'), (720, 560, 'SARO RD')):
        d.ellipse([x - 9, y - 9, x + 9, y + 9], fill=INK)
        big(im, x + 14, y - 30, t, k=2)
    d.rectangle([4, 4, W - 5, H - 5], outline=(60, 54, 44), width=6)
    d.rectangle([24, H - 86, 330, H - 22], fill=(226, 218, 190), outline=INK, width=2)
    big(im, 34, H - 78, 'COUNTY OF THE MESA', k=2)
    big(im, 34, H - 50, 'SHERIFF PATROL SECTORS', k=2)
    worn(im, 14, 110, 140).save(OUT / 'T_Sheriff_Map.png')


def swatch():
    """Fargekart 8 x 8: én rute per ensfarget gammel plass (materials.SWATCH), sRGB."""
    C = 32
    im = Image.new('RGB', (C * MT.SWATCH_N, C * MT.SWATCH_N), (128, 128, 128))
    d = ImageDraw.Draw(im)
    for name, (slot, idx) in MT.SWATCH.items():
        col = tuple(int(255 * max(0, min(1, v)) ** (1 / 2.2)) for v in MT.MATS[name]['color'])
        x, y = (idx % MT.SWATCH_N) * C, (idx // MT.SWATCH_N) * C
        d.rectangle([x, y, x + C - 1, y + C - 1], fill=col)
    im.save(OUT / 'T_Sheriff_Swatch.png')


def papers():
    """Trykkark 3 x 2 (1024 per rute): rad øverst Prints, Wanted, Notices; nederst Map, Flag, tom."""
    S = 1024
    im = Image.new('RGB', (S * 3, S * 2), (230, 224, 204))
    for name, (cx, cy) in (('Prints', (0, 1)), ('Wanted', (1, 1)), ('Notices', (2, 1)), ('Map', (0, 0)), ('Flag', (1, 0))):
        im.paste(Image.open(OUT / f'T_Sheriff_{name}.png').convert('RGB').resize((S, S), Image.LANCZOS), (cx * S, (1 - cy) * S))
    im.save(OUT / 'T_Sheriff_Papers.png')


def sync():
    """Kopier prosjektkartene som materialradene peker på inn i utmappa (reflink der filsystemet støtter det)."""
    n = 0
    want = set(MT.texture_sources().values())
    for old in OUT.glob('t[ob]m_*.png'):
        if old.name not in want:
            old.unlink()
    for old in OUT.glob('tb_*.png'):
        if old.name not in want:
            old.unlink()
    for src, name in MT.texture_sources().items():
        p = REPO / src if (REPO / src).exists() else MAIN / src
        assert p.exists(), src
        if not (OUT / name).exists() or (OUT / name).stat().st_size != p.stat().st_size:
            subprocess.run(['cp', '--reflink=auto', str(p), str(OUT / name)], check=True)
        n += 1
    return n


if __name__ == '__main__':
    stain(), scuff(), water_stain(), lens(), traffic(), notices(), cork(), spines(), folders(), meter(), flag(), prints(), wanted(), county_map(), swatch(), papers()
    n = sync()
    print('skrev', len(list(OUT.glob('T_Sheriff_*.png'))), 'egne kart og kopierte', n, 'prosjektkart til', OUT)
