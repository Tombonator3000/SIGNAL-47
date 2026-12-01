#!/usr/bin/env python3
"""Slope plants baked on SM_S47_NatureRange (bake_slopeplants.py --range-glb) keep, in each record's spare byte, how far the old range
(SM_FF_Range) lies above the new one under them, so S47SlopePlants can stand them on whichever range is drawn (s47.look.Nature).

    python3 plants_dy.py --terrain <freeformterrain> --nature <sharpen_range.py --out> --plants <bake_slopeplants.py --out>

dy = old - new in steps of STEP m, 128 = 0; only for a plant on the range's surface (a mesa's plants keep 128). The JSON gets
"nature_dy_step_m", which tells the game the byte means this (an older bake has 0 there and no such key).
"""
import argparse
import json
from pathlib import Path

import numpy as np
from scipy import ndimage as ndi

STEP = .15
EXTENT = 24000.0
CELL = EXTENT / 4096
X0, Z0 = -1100.0 - EXTENT / 2, -200.0 - EXTENT / 2
MESA_Z = 2060.0

ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument('--terrain', type=Path, required=True)
ap.add_argument('--nature', type=Path, required=True)
ap.add_argument('--plants', type=Path, required=True)
a = ap.parse_args()
old = np.load(a.terrain / 'cache' / 'range_R.npy', mmap_mode='r')
new = np.load(a.nature / 'range_R_nature.npy', mmap_mode='r')
raw = np.fromfile(a.plants / 'slope_plants.bin', np.uint8).reshape(-1, 16)
xyz = raw[:, :12].copy().view('<f4').reshape(-1, 3)
c = (xyz[:, 0] - X0) / CELL
r = (xyz[:, 2] + MESA_Z - Z0) / CELL
hn = ndi.map_coordinates(np.asarray(new), [r, c], order=1, mode='nearest')
ho = ndi.map_coordinates(np.asarray(old), [r, c], order=1, mode='nearest')
on_range = np.abs(xyz[:, 1] - hn) < 2.5
dy = np.where(on_range, ho - hn, 0.0)
raw[:, 15] = np.clip(np.round(dy / STEP) + 128, 0, 255).astype(np.uint8)
raw.tofile(a.plants / 'slope_plants.bin')
js = json.loads((a.plants / 'slope_plants.json').read_text())
js['nature_dy_step_m'] = STEP
js['nature_dy'] = {'on_range': int(on_range.sum()), 'p1_p99_m': np.percentile(dy, [1, 99]).tolist()}
(a.plants / 'slope_plants.json').write_text(json.dumps(js, indent=1) + '\n')
print(json.dumps(js['nature_dy']))
