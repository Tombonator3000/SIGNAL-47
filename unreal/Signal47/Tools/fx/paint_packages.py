"""Lay out the Caliche shop's small printed packages at their physical aspect ratios."""
import argparse
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

# The native checkout keeps these stock lines in the same order.
GOODS = [
    None,  # Coffee is already printed on the existing ceramic mug.
    ("MESA", "CHILE", "CRACKERS", "#dbad46", "#712f22", "#3a482c", "NET WT 6 OZ"),
    ("CALICHE", "AA", "BATTERIES", "#243f56", "#e6cf88", "#ac4d35", "TWO CELLS"),
    ("NEW MEXICO", "ROAD", "ATLAS", "#c0ceb1", "#284844", "#b35b40", "1986 EDITION"),
    ("COUNTY", "WORK", "GLOVES", "#93513a", "#ecdaae", "#463b31", "ONE PAIR"),
    ("MOTOR SERVICE", "MOTOR", "OIL", "#303f42", "#edc766", "#a34936", "SAE 30"),
    ("CALICHE", "COLA", "BOTTLING CO.", "#ad3e36", "#f1deaf", "#683629", "12 FL OZ"),
    ("MOTOR SERVICE", "LAMP", "FUSE", "#c0b694", "#274442", "#915137", "FUSE LINK"),
    ("NEW MEXICO", "MESA", "POST CARDS", "#c18f61", "#403c34", "#536f6e", "SUNSET SERIES"),
    ("CALICHE", "HOSE", "TAPE", "#497071", "#f0dbb5", "#364541", "REPAIR ROLL"),
    ("MESA", "SALTED", "PEANUTS", "#aa4934", "#efd88e", "#553a2c", "NET WT 3 OZ"),
    ("MOTOR SERVICE", "FLASH", "LIGHT BULB", "#dfc068", "#333e45", "#747652", "ONE BULB"),
    ("RED MESA", "SPARK", "PLUG", "#bf3a32", "#f8e9c9", "#442a2a", "ONE RESISTOR PLUG"),
    ("HIGH SUN", "ORANGE", "SODA", "#ea8640", "#433129", "#fff1aa", "12 FL OZ"),
    ("LUNA", "MINT", "CHEWING GUM", "#37785c", "#f5eed0", "#8cd2a1", "5 FOIL STICKS"),
    ("BASIN", "SUNFLOWER", "SEEDS", "#e3c757", "#3f3626", "#a85a35", "NET WT 2 OZ"),
    ("CALICHE ELECTRIC", "CONTROL", "FUSE", "#933d34", "#fae1ac", "#412b33", "COUNTY SERVICE STOCK"),
    ("CALICHE DRUG", "35 MM", "COLOR FILM", "#cc8c2d", "#332828", "#fff4c6", "36 EXPOSURES"),
    ("COUNTY RADIO", "CABINET", "RELAY", "#305b65", "#e2e5bb", "#b46b36", "SARO SERVICE STOCK"),
    ("BASIN", "FOIL", "ALUMINIUM ROLL", "#49546a", "#eef0e6", "#bb784b", "HOUSEHOLD & FIELD"),
]
SIZE=256
COLUMNS=8
SIDE_ROWS=4

def face(fonts, sku):
    brand, name, sub, ground, ink, accent, detail=GOODS[sku]
    im=Image.new("RGB",(SIZE,SIZE),ground)
    d=ImageDraw.Draw(im)
    def type_line(text,y,height,width,colour,face="Oswald-Medium.ttf"):
        size=height
        while size>6:
            font=ImageFont.truetype(str(fonts/face), size)
            if d.textlength(text,font=font)<=width:break
            size-=1
        d.text((128,y),text,font=font,fill=colour,anchor="mt",stroke_width=0)
    # Repeated border and diagonal stock bands were printed on the same paper as the title.
    d.rectangle((8,8,247,247),outline=ink,width=3)
    d.rectangle((12,12,243,40),fill=ink)
    type_line(brand,16,22,212,ground)
    if sku==1: # Two peppers above the name of the cracker.
        for x,y in ((75,1),(135,5)):
            d.polygon([(x,48+y),(x+13,47+y),(x+19,54+y),(x+35,57+y),(x+50,52+y),(x+39,65+y),(x+24,70+y),(x+11,65+y)],fill=ink)
            d.line((x+2,51+y,x-7,43+y,x-13,45+y),fill=accent,width=4)
    elif sku==2:
        for x in (83,133):
            d.rectangle((x,52,x+34,69),fill=ink); d.rectangle((x+34,56,x+40,64),fill=ink)
            d.line((x+9,60,x+20,60),fill=ground,width=3); d.line((x+15,55,x+15,66),fill=ground,width=3)
    elif sku in (4,7,9):
        d.polygon([(12,49),(236,49),(212,64),(12,64)],fill=accent)
        d.polygon([(12,69),(115,69),(94,77),(12,77)],fill=ink)
    elif sku in (3,8):
        d.polygon([(12,82),(49,54),(66,67),(96,43),(143,77),(170,64),(210,79),(243,61),(243,91),(12,91)],fill=accent)
    elif sku in (5,11,12,16,18):
        for x in (13,39,65,91):
            d.polygon([(x,47),(x+18,47),(x+8,77),(x-7,77)],fill=accent)
    elif sku == 13:
        d.pieslice((101,38,155,91), 0, 180, fill=accent, outline=ink, width=2)
        for x in (107, 128, 149):
            d.line((128,65,x,84), fill=ink, width=2)
    elif sku in (14, 15):
        for j, (x, y) in enumerate(((95,61),(129,54),(160,61))):
            d.polygon([(x-13,y+9),(x-5,y-3),(x+12,y-13),(x+9,y-2),(x+1,y+8)],
                      fill=ink if j == 1 else accent)
    else:
        for dy in (0,7,14):
            d.arc((37,52+dy,217,93+dy),180,360,fill=accent,width=3)
    type_line(name,86,87 if len(name)<=4 else 78,216,ink)
    type_line(sub,165,35,214,ink)
    d.line((24,210,232,210),fill=ink,width=3)
    type_line(detail,216,20,205,ink)
    return im

def paint(fonts, output):
    """The upper half holds fronts, and the lower half carries reverse/side printing."""
    assert len(GOODS) <= COLUMNS * SIDE_ROWS
    atlas = Image.new("RGB", (SIZE*COLUMNS, SIZE*SIDE_ROWS*2), "#8a775e")
    font = ImageFont.truetype(str(fonts/"Oswald-Medium.ttf"), 17)
    small = ImageFont.truetype(str(fonts/"Oswald-Medium.ttf"), 12)
    for sku in range(1, len(GOODS)):
        brand, name, sub, ground, ink, accent, detail = GOODS[sku]
        x, y = (sku%COLUMNS)*SIZE, (sku//COLUMNS)*SIZE
        front = face(fonts, sku)
        draw = ImageDraw.Draw(front)
        # A few flecks in the outside ink catch the warm store light at handling distance.
        from random import Random
        rng = Random(sku+1986)
        for _ in range(120):
            u, v = rng.randrange(13,243), rng.randrange(13,243)
            base = front.getpixel((u,v))
            tint = rng.choice((-23,-12,14,24))
            draw.point((u,v),fill=tuple(max(0,min(255,c+tint)) for c in base))
        atlas.paste(front, (x,y))

        back = Image.new("RGB", (SIZE,SIZE), ground)
        draw = ImageDraw.Draw(back)
        draw.rectangle((10,10,245,245),outline=ink,width=3)
        draw.rectangle((15,15,241,53),fill=ink)
        draw.text((128,21), brand, font=font, fill=ground, anchor="mt")
        draw.text((25,68), name+"  "+sub, font=font, fill=ink)
        statements = {
            1: ("BAKED IN NEW MEXICO", "TOASTED CORN & RED CHILE", "KEEP SEALED IN A COOL PLACE"),
            2: ("1.5 V ZINC CARBON", "MATCH POLARITY TO YOUR RADIO", "DO NOT MIX OLD AND NEW CELLS"),
            3: ("STATE HIGHWAYS & COUNTY ROADS", "CALICHE DISTRICT MAP 47", "ROAD CONDITIONS MAY CHANGE"),
            4: ("REINFORCED PALM", "COTTON BACK / LEATHER GRIP", "BRUSH CLEAN / AIR DRY"),
            5: ("STRAIGHT WEIGHT MOTOR OIL", "CHECK DIPSTICK BEFORE FILLING", "CALICHE MOTOR SERVICE"),
            6: ("CARBONATED WATER / CANE SUGAR", "BOTTLED IN CALICHE, N.M.", "SERVE COLD"),
            7: ("REPLACE WITH SAME RATING", "CHECK VEHICLE SERVICE BOOK", "12 VOLT AUTOMOTIVE"),
            8: ("MESA SUNSET SERIES", "PRINTED IN NEW MEXICO", "ADDRESS BELOW THE LINE"),
            9: ("WRAP CLEAN HOSE TIGHTLY", "TEMPORARY ROAD REPAIR", "CALICHE MOTOR SERVICE"),
            10: ("ROASTED IN SHELL", "PEANUTS / SALT", "KEEP DRY"),
            11: ("MINIATURE SCREW BASE", "MATCH THE OLD BULB", "USE ONLY WITH TWO CELLS"),
            12: ("14 MM THREAD / CERAMIC INSULATOR", "CHECK YOUR SERVICE MANUAL", "RED MESA MOTOR PARTS"),
            13: ("SWEET ORANGE FLAVOR", "BOTTLED IN CALICHE, N.M.", "SERVE COLD"),
            14: ("COOL MINT FLAVOR", "FIVE INDIVIDUALLY WRAPPED STICKS", "KEEP COOL AND DRY"),
            15: ("ROASTED IN THE SHELL", "SUNFLOWER SEEDS / SEA SALT", "KEEP SEALED AFTER OPENING"),
            16: ("CERAMIC CONTROL FUSE", "MATCH THE PANEL SERVICE CARD", "CALICHE COUNTY STOCK"),
            17: ("DAYLIGHT COLOR NEGATIVE", "LOAD IN SHADE", "SOCORRO DEVELOPING AGENCY"),
            18: ("CABINET CONTROL RELAY", "CHECK SERVICE PART NUMBER", "COUNTY RADIO SUPPLY"),
            19: ("UNCOATED ALUMINIUM", "FOR WRAPPING AND SHIELDING", "TEAR AT THE BOX EDGE"),
        }
        for line, statement in enumerate(statements[sku]):
            draw.text((25,101+16*line), statement, font=small, fill=ink)
        draw.line((24,158,231,158),fill=accent,width=3)
        draw.text((26,167), detail, font=small, fill=ink)
        draw.rectangle((126,184,229,230), fill="#ebe1c8")
        bar=131
        while bar<224:
            width=rng.choice((1,1,2,3))
            draw.rectangle((bar,187,bar+width-1,215),fill="#211f1c")
            bar+=width+rng.choice((1,2,3))
        draw.text((177,215),f"47 01986 {sku:03d}",font=small,fill="#211f1c",anchor="mt")
        atlas.paste(back, (x,y+SIZE*SIDE_ROWS))
    output.parent.mkdir(parents=True,exist_ok=True)
    atlas.save(output)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("font_dir",type=Path);parser.add_argument("output",type=Path)
    args=parser.parse_args()
    paint(args.font_dir,args.output)
