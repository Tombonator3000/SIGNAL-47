#!/usr/bin/env python3
# The field notebook's graphics (Docs/Design/World/FieldNotebook/DESIGN.md, INVENTAR.md) for the Unreal notebook (SS47Notebook):
# the PNG sources in the design folder, cut and scaled for Slate, into Content/WebData/art (ignored by Git, staged with the build
# as UFS, read at runtime by S47Image::FromFile). Without them the notebook draws its flat look as before.
#   nb_book_left/right.png  bokoppslag.png cut to the book (1475 x 993) and halved at x 737 (SS47Notebook's FS47NbArt geometry)
#   nb_paper.png            papirstruktur.png, 1024 square, its edges feathered into the book's page
#   nb_tab.png, nb_tab_on.png   faneark.png, fane-aktiv.png cut to the tab, 128 high
#   nb_evidence.png         bevisark.png, 1024 wide (the tape at its top)
#   nb_note.png             notatark.png cut to the sheet, 640 wide
#   nb_postit.png, nb_tape.png, nb_clip.png   post-it.png, teip.png, binders.png cut to the thing
#   nb_flashlight.png       lommelykt.png cut to the lamp, 900 wide
#   field_notebook_<id>.png every Kit item's drawing by its stable id (Inventar/inventar.json, ':' as '_'; rows that share
#                           a drawing get a copy each, so the lookup needs only the id)
# Called by notebook_art.py (import.sh); runs alone too: python3 Tools/webexport/fieldnotebook_art.py
import json
import os
import sys

from PIL import Image, ImageFilter

D = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(D, '..', '..', '..', '..'))
SRC = os.path.join(ROOT, 'Docs', 'Design', 'World', 'FieldNotebook')
OUT = os.environ.get('S47_ART_OUT') or os.path.join(D, '..', '..', 'Content', 'WebData', 'art')

BOOK_CROP = (31, 21, 1506, 1014)  # bokoppslag.png's alpha bounds: the book, 1475 x 993
BOOK_CUT = 737                    # the spine: the left half 737 wide, the right 738


def body(im, frac=0.25):
    """The bounds of the thing itself: rows and columns where more than frac of the opaque run is opaque (stray specks left out)."""
    a = im.getchannel('A').point(lambda v: 255 if v > 128 else 0)
    w, h = im.size
    col = a.resize((w, 1), Image.BOX).load()
    row = a.resize((1, h), Image.BOX).load()
    peak_c = max(col[x, 0] for x in range(w))
    peak_r = max(row[0, y] for y in range(h))
    xs = [x for x in range(w) if col[x, 0] > peak_c * frac]
    ys = [y for y in range(h) if row[0, y] > peak_r * frac]
    return (xs[0], ys[0], xs[-1] + 1, ys[-1] + 1)


def bleed(im):
    """Colour the transparent texels from their opaque neighbours, so that filtering draws no dark or pale fringe."""
    im = im.convert('RGBA')
    r, g, b, a = im.split()
    pre = Image.merge('RGB', [Image.composite(c, Image.new('L', im.size, 0), a) for c in (r, g, b)])
    ab = a.filter(ImageFilter.BoxBlur(6))
    pb = pre.filter(ImageFilter.BoxBlur(6))
    # where some colour reached: premultiplied blur over blurred alpha; elsewhere the mean of the opaque
    fill = im.resize((1, 1), Image.BOX).getpixel((0, 0))[:3]  # (Pillow resizes RGBA premultiplied: the opaque texels' mean)
    px, ap, abp, pbp = im.load(), a.load(), ab.load(), pb.load()
    w, h = im.size
    for y in range(h):
        for x in range(w):
            if ap[x, y] < 250:
                k = abp[x, y]
                if k > 0:
                    c = pbp[x, y]
                    rgb = tuple(min(255, c[i] * 255 // k) for i in range(3))
                else:
                    rgb = fill
                if ap[x, y] == 0:
                    px[x, y] = rgb + (0,)
    return im


def save(im, name):
    im.save(os.path.join(OUT, name + '.png'), optimize=True)
    return 1


def width(im, w):
    return im.resize((w, max(1, round(im.size[1] * w / im.size[0]))), Image.LANCZOS)


def height(im, h):
    return im.resize((max(1, round(im.size[0] * h / im.size[1])), h), Image.LANCZOS)


def stage():
    os.makedirs(OUT, exist_ok=True)
    g = lambda f: Image.open(os.path.join(SRC, 'Grafikk', f)).convert('RGBA')
    n = 0
    book = g('bokoppslag.png')
    if book.size != (1536, 1024) or book.getchannel('A').getbbox() != BOOK_CROP:
        print('fieldnotebook art: WARNING bokoppslag.png is not the one measured (%s, %s); SS47Notebook FS47NbArt needs new numbers; the notebook keeps its flat drawing'
              % (book.size, book.getchannel('A').getbbox()), file=sys.stderr)
        return 0
    book = bleed(book.crop(BOOK_CROP))
    n += save(book.crop((0, 0, BOOK_CUT, book.size[1])), 'nb_book_left')
    n += save(book.crop((BOOK_CUT, 0, book.size[0], book.size[1])), 'nb_book_right')
    # the paper: feathered 40 px at its edges so that it lies into the book's page without a seam
    paper = Image.open(os.path.join(SRC, 'Grafikk', 'papirstruktur.png')).convert('RGB').resize((1024, 1024), Image.LANCZOS)
    fe = 40
    mask = Image.new('L', paper.size, 0)
    mask.paste(255, (fe, fe, paper.size[0] - fe, paper.size[1] - fe))
    mask = mask.filter(ImageFilter.GaussianBlur(fe / 2.5))
    paper.putalpha(mask)
    n += save(paper, 'nb_paper')
    for src, name in (('faneark.png', 'nb_tab'), ('fane-aktiv.png', 'nb_tab_on')):
        t = g(src)
        n += save(bleed(height(t.crop(body(t, 0.5)), 128)), name)
    n += save(bleed(width(g('bevisark.png'), 1024)), 'nb_evidence')
    note = g('notatark.png')
    n += save(bleed(width(note.crop(body(note, 0.5)), 640)), 'nb_note')
    p = g('post-it.png')
    n += save(bleed(p.crop(body(p, 0.5)).resize((384, 384), Image.LANCZOS)), 'nb_postit')
    t = g('teip.png')
    n += save(bleed(width(t.crop(body(t, 0.5)), 480)), 'nb_tape')
    c = g('binders.png')
    n += save(bleed(c.crop(c.getchannel('A').getbbox())), 'nb_clip')
    f = g('lommelykt.png')
    n += save(bleed(width(f.crop(f.getchannel('A').getbbox()), 900)), 'nb_flashlight')
    with open(os.path.join(SRC, 'Inventar', 'inventar.json')) as fh:
        inv = json.load(fh)
    for item_id, v in inv.items():
        name = 'field_notebook_' + item_id.replace(':', '_')
        src = os.path.join(SRC, 'Inventar', v['png'])
        if os.path.exists(src):
            n += save(Image.open(src).convert('RGBA'), name)
    # NOTEBOOK-20261118 (s47.notebook.PencilIcons): the Kit drawings and the lamp as pencil sketches, made from the drawings above by
    # Blyant/pencil.py; staged as they are (pencil_field_notebook_<id>.png, pencil_nb_flashlight.png) beside the old ones.
    pen = os.path.join(SRC, 'Blyant')
    if os.path.isdir(pen):
        for f in sorted(os.listdir(pen)):
            if f.startswith('pencil_') and f.endswith('.png'):
                n += save(Image.open(os.path.join(pen, f)).convert('RGBA'), f[:-4])
    print('fieldnotebook art: %d pictures in %s' % (n, os.path.normpath(OUT)))
    return n


if __name__ == '__main__':
    sys.exit(0 if stage() else 1)
