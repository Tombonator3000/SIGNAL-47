#!/usr/bin/env python3
# The pictures for the Unreal version's screens (S47Image::Art reads Content/WebData/art):
#   the kit drawings (runtime/kit_*.webp, the web version's ui/kitArt.ts) as PNG, and
#   the portraits of the people in the case (people/portrait_*.jpg, core/portraits.ts),
#   and the field notebook's graphics (fieldnotebook_art.py, which also runs alone).
# WEB-OUT-20261118: the sources are unreal/ArtSource/ScreenArt (moved there from web/src/assets/art when Tom
# removed the web version on 18 November 2026); art-ids.json there is the web version's core/art.ts import table.
# Content/WebData is ignored by Git; import.sh runs this.
# Usage: Tools/webexport/notebook_art.py   (needs Pillow with WebP)
import glob
import os
import shutil
import sys

from PIL import Image

D = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(D, '..', '..', '..', '..'))
ART = os.path.join(ROOT, 'unreal', 'ArtSource', 'ScreenArt')
OUT = os.path.join(D, '..', '..', 'Content', 'WebData', 'art')
os.makedirs(OUT, exist_ok=True)
n = 0
for f in sorted(glob.glob(os.path.join(ART, 'runtime', 'kit_*.webp'))):
    name = os.path.splitext(os.path.basename(f))[0]
    Image.open(f).convert('RGBA').save(os.path.join(OUT, name + '.png'))
    n += 1
for f in sorted(glob.glob(os.path.join(ART, 'people', 'portrait_*.jpg'))):
    shutil.copy(f, os.path.join(OUT, os.path.basename(f)))
    n += 1
# core/art.ts's pictures by their ids (artUrl('cardField'), the documents' papers and pictures):
# every `import <id> from '../assets/art/...'` there (art-ids.json: id -> path), under the id
import json
with open(os.path.join(ART, 'art-ids.json'), encoding='utf-8') as fh:
    for ident, rel in json.load(fh).items():
        src = os.path.join(ART, rel)
        if not os.path.exists(src):
            continue
        ext = os.path.splitext(rel)[1].lower()
        if ext == '.webp':
            Image.open(src).convert('RGBA').save(os.path.join(OUT, ident + '.png'))
        else:
            shutil.copy(src, os.path.join(OUT, ident + ext))
        n += 1
# story/motelTv.ts loads this supplied blank card directly, outside core/art.ts.
shutil.copy(os.path.join(ART, 'motel', 'tv_testcard_blank.jpg'), os.path.join(OUT, 'tv_testcard_blank.jpg'))
n += 1
# FIELDNOTEBOOK-ART-20261118: the field notebook's book, paper, tabs, sheets and Kit drawings (Docs/Design/World/FieldNotebook)
sys.path.insert(0, D)
import fieldnotebook_art  # noqa: E402
n += fieldnotebook_art.stage()
print('notebook art: %d pictures in %s' % (n, os.path.normpath(OUT)))
sys.exit(0 if n else 1)
