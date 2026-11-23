#!/usr/bin/env python3
"""check_map.py: the town map's rules before the game starts (PCG-CALICHE-20261123).

    python3 check_map.py Config/TownMap/mesa_hamlet.json [--relief DIR] [--clear occupied.json] [-v]
    python3 check_map.py --selftest

The rules are the same as S47TownMap::CheckMap in C++ (S47TownMap.cpp), which runs them again on the real ground at the
Freeform start and in "s47.townmap.Check <place>":
  - ids present and unique;
  - polygons closed (3 or more points, an area, not crossing themselves);
  - road widths 3..14 m, stair widths 0.9..4 m, doors and openings 0.8 m or wider, wall heights 0..6 m;
  - references (lot.road, stair from_on/to_on, wall on, building front/on) name elements of the map;
  - stair ends reach what they stand on, and the pitch is 40 degrees or less;
  - every door reaches a road, lot or terrace within 6 m of its outside;
  - every building has two exits (doors 2 m or more apart).
Two rules of the C++ tools are checked here too, so that a map that passes here is not stopped in the game:
  - each building's facade grammar (its "grammar", else its style's in styles.json, else the default) parses with the
    modules of S47TownFacade::Parse: Corner, Wall, Win (Window), Door, Buttress (S47TownFacade "facade: grammar: ...");
  - the walk graph (S47TownWalk "walk/connected"): the ground joins every road, a lot its road, a stair its from_on and
    to_on (empty: the ground), a building with doors its front (else what it stands on, else the ground); every lot,
    terrace and building with a door must be reached from the ground. A terrace is reached by a stair only: its edge
    holds feet that are more than 35 cm under it, so a road that ends at a terrace needs a stair onto it.
styles.json is read from the map's folder (or --styles).
Heights: a point's y, a terrace's numeric top, or (with --relief) an estimate of the ground from the relief data
(Content/FreeformTerrain relief.bin + range_foot.bin, without the base grid: good to a metre or two over a hamlet).
Without heights a stair's pitch is not checked here (it says so); the C++ check always measures it.
--clear: fail when a building, lot, terrace, stair or wall is nearer than "clear_m" (default 150) to a point of
occupied.json. Roads are not held to it: they join the existing roads on purpose (their nearest approach is noted).
Exit code 0 when the map passes, 1 when a rule breaks, 2 on a file that does not load.
"""
import argparse
import json
import math
import os
import sys

STEP_RISE, STEPS_PER_FLIGHT, MAX_STAIR_DEG = 0.18, 12, 40.0
MIN_ROAD_W, MAX_ROAD_W, MIN_STAIR_W, MAX_STAIR_W, MIN_DOOR_W = 3.0, 14.0, 0.9, 4.0, 0.8
DOOR_REACH = 6.0
MODULES = {'corner': 'Corner', 'wall': 'Wall', 'win': 'Win', 'window': 'Win', 'door': 'Door', 'buttress': 'Buttress'}   # S47TownFacade NameToModule
DEFAULT_GRAMMAR = '[Corner][Wall|Win]*[Door][Wall|Win]*[Corner]'


def parse_grammar(g):
    """S47TownFacade::Parse: a list of (choices, repeat), or raises ValueError with the same reason."""
    out, i, n = [], 0, len(g)
    while i < n:
        c = g[i]
        if c.isspace():
            i += 1
            continue
        if c != '[':
            raise ValueError(f"grammar: '{c}' at {i} (a term starts with '[')")
        close = g.find(']', i + 1)
        if close < 0:
            raise ValueError(f"grammar: the '[' at {i} is not closed")
        body = g[i + 1:close]
        if '[' in body:
            raise ValueError(f"grammar: '[' inside the term at {i}")
        choices = []
        for nm in body.split('|'):
            if not nm.strip():
                raise ValueError(f'grammar: an empty choice in the term at {i}')
            m = MODULES.get(nm.strip().lower())
            if not m:
                raise ValueError(f"grammar: unknown module '{nm.strip()}' (Corner, Wall, Win, Door, Buttress)")
            if m not in choices:
                choices.append(m)
        i = close + 1
        while i < n and g[i].isspace():
            i += 1
        rep = i < n and g[i] == '*'
        if rep:
            i += 1
            if 'Door' in choices:
                raise ValueError('grammar: a door cannot repeat ([Door]* ): doors come from the map')
        out.append((choices, rep))
    if not out:
        raise ValueError('grammar: empty')
    return out


# ---------------------------------------------------------------- geometry (mirrors S47TownMap.cpp)
def catmull_rom(p0, p1, p2, p3, t):
    def knot(ti, a, b):
        return ti + max(math.sqrt(math.dist(a, b)), 1e-4)
    t0 = 0.0
    t1 = knot(t0, p0, p1); t2 = knot(t1, p1, p2); t3 = knot(t2, p2, p3)
    u = t1 + (t2 - t1) * t
    def mix(a, b, ta, tb):
        return ((tb - u) / (tb - ta) * a[0] + (u - ta) / (tb - ta) * b[0], (tb - u) / (tb - ta) * a[1] + (u - ta) / (tb - ta) * b[1])
    a1 = mix(p0, p1, t0, t1); a2 = mix(p1, p2, t1, t2); a3 = mix(p2, p3, t2, t3)
    b1 = mix(a1, a2, t0, t2); b2 = mix(a2, a3, t1, t3)
    return mix(b1, b2, t1, t2)


def sample_line(pts, smooth, step=1.0):
    if not pts:
        return []
    out = [tuple(pts[0])]
    n = len(pts)
    for i in range(n - 1):
        p1, p2 = pts[i], pts[i + 1]
        p0 = pts[i - 1] if i > 0 else (2 * p1[0] - p2[0], 2 * p1[1] - p2[1])
        p3 = pts[i + 2] if i + 2 < n else (2 * p2[0] - p1[0], 2 * p2[1] - p1[1])
        steps = max(1, math.ceil(math.dist(p1, p2) / max(step, 0.05)))
        for k in range(1, steps + 1):
            t = k / steps
            if k == steps:
                out.append(tuple(p2))
            elif smooth and n > 2:
                out.append(catmull_rom(p0, p1, p2, p3, t))
            else:
                out.append((p1[0] + (p2[0] - p1[0]) * t, p1[1] + (p2[1] - p1[1]) * t))
    return out


def seg_dist(p, a, b):
    abx, abz = b[0] - a[0], b[1] - a[1]
    l2 = abx * abx + abz * abz
    t = 0.0 if l2 <= 0 else max(0.0, min(1.0, ((p[0] - a[0]) * abx + (p[1] - a[1]) * abz) / l2))
    return math.dist(p, (a[0] + abx * t, a[1] + abz * t)), t


def line_nearest(line, p):
    best, s_best, s = float('inf'), 0.0, 0.0
    if len(line) == 1:
        return 0.0, math.dist(line[0], p)
    for i in range(len(line) - 1):
        d, t = seg_dist(p, line[i], line[i + 1])
        seg = math.dist(line[i], line[i + 1])
        if d < best:
            best, s_best = d, s + seg * t
        s += seg
    return s_best, best


def signed_area(poly):
    return 0.5 * sum(poly[i][0] * poly[(i + 1) % len(poly)][1] - poly[(i + 1) % len(poly)][0] * poly[i][1] for i in range(len(poly)))


def point_in_polygon(poly, x, z):
    inside, j = False, len(poly) - 1
    for i in range(len(poly)):
        if (poly[i][1] > z) != (poly[j][1] > z) and x < (poly[j][0] - poly[i][0]) * (z - poly[i][1]) / (poly[j][1] - poly[i][1]) + poly[i][0]:
            inside = not inside
        j = i
    return inside


def dist_to_edge(poly, x, z):
    return min(seg_dist((x, z), poly[i], poly[(i + 1) % len(poly)])[0] for i in range(len(poly)))


def seg_cross(a, b, c, d):
    def orient(p, q, r):
        return (q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0])
    d1, d2, d3, d4 = orient(c, d, a), orient(c, d, b), orient(a, b, c), orient(a, b, d)
    return ((d1 > 0 > d2) or (d1 < 0 < d2)) and ((d3 > 0 > d4) or (d3 < 0 < d4))


def is_simple(poly):
    n = len(poly)
    for i in range(n):
        for j in range(i + 1, n):
            if j == i + 1 or (i == 0 and j == n - 1):
                continue
            if seg_cross(poly[i], poly[(i + 1) % n], poly[j], poly[(j + 1) % n]):
                return False
    return True


def bounds(poly):
    xs, zs = [p[0] for p in poly], [p[1] for p in poly]
    return min(xs), max(xs), min(zs), max(zs)


def poly_of(raw):
    pts = [(float(p[0]), float(p[1])) for p in raw]
    if len(pts) >= 2 and math.dist(pts[0], pts[-1]) < 1e-6:
        pts.pop()
    return pts


# ---------------------------------------------------------------- ground estimate from the relief data
class Relief:
    def __init__(self, folder):
        import array
        j = json.load(open(os.path.join(folder, 'relief.json')))
        self.r = j
        self.ra = array.array('h')
        self.ra.frombytes(open(os.path.join(folder, 'relief.bin'), 'rb').read())
        if sys.byteorder != 'little':
            self.ra.byteswap()
        self.f = None
        fp = os.path.join(folder, 'range_foot.json')
        if os.path.exists(fp):
            self.f = json.load(open(fp))
            self.fb = open(os.path.join(folder, 'range_foot.bin'), 'rb').read()

    def _bilinear(self, get, ox, oz, cell, w, h, x, z):
        u, v = (x - ox) / cell, (z - oz) / cell
        i, k = max(0, min(w - 2, int(math.floor(u)))), max(0, min(h - 2, int(math.floor(v))))
        fu, fv = max(0.0, min(1.0, u - i)), max(0.0, min(1.0, v - k))
        a, b, c, d = get(i, k), get(i + 1, k), get(i, k + 1), get(i + 1, k + 1)
        return (a * (1 - fu) + b * fu) * (1 - fv) + (c * (1 - fu) + d * fu) * fv

    def __call__(self, x, z):
        r = self.r
        y = self._bilinear(lambda i, k: self.ra[k * r['width'] + i] * r['scale_m'], r['origin_x'], r['origin_z'], r['cell_m'], r['width'], r['height'], x, z)
        if self.f:
            f = self.f
            foot = self._bilinear(lambda i, k: self.fb[k * f['width'] + i] * f['scale_m'] + f.get('bias_m', -2.0), f['origin_x'], f['origin_z'], f['cell_m'], f['width'], f['height'], x, z)
            y += max(foot, 0.0)
        return y


# ---------------------------------------------------------------- the check
class Check:
    def __init__(self, m, ground=None, styles=None):
        self.m, self.ground, self.fails, self.notes = m, ground, [], []
        self.styles = styles or {}
        self.place = m.get('place', '?')
        self.roads = {r.get('id', ''): r for r in m.get('roads', [])}
        self.lots = {l.get('id', ''): l for l in m.get('lots', [])}
        self.terraces = {t.get('id', ''): t for t in m.get('terraces', [])}
        self.lines = {}
        for rid, r in self.roads.items():
            self.lines[rid] = sample_line([(float(p[0]), float(p[1])) for p in r.get('points', [])], bool(r.get('smooth', False)))
        self.polys = {k: poly_of(v.get('polygon', [])) for k, v in list(self.lots.items()) + list(self.terraces.items())}
        self.levels = {}
        for tid, t in self.terraces.items():
            top = t.get('top', 'auto')
            if isinstance(top, (int, float)):
                self.levels[tid] = float(top)
            elif self.ground and len(self.polys[tid]) >= 3:
                self.levels[tid] = self.max_ground(self.polys[tid]) + 0.05
        for lid in self.lots:
            if self.ground and len(self.polys[lid]) >= 3:
                self.levels[lid] = self.max_ground(self.polys[lid]) + 0.05

    def fail(self, eid, why):
        self.fails.append(f'{self.place} {eid} {why}')

    def max_ground(self, poly):
        hi = max(self.ground(x, z) for x, z in poly)
        x0, x1, z0, z1 = bounds(poly)
        nx, nz = max(1, min(64, math.ceil(x1 - x0))), max(1, min(64, math.ceil(z1 - z0)))
        for i in range(nx + 1):
            for j in range(nz + 1):
                x, z = x0 + (x1 - x0) * i / nx, z0 + (z1 - z0) * j / nz
                if point_in_polygon(poly, x, z):
                    hi = max(hi, self.ground(x, z))
        return hi

    def min_ground(self, poly):
        lo = min(self.ground(x, z) for x, z in poly)
        x0, x1, z0, z1 = bounds(poly)
        for i in range(0, 33):
            for j in range(0, 33):
                x, z = x0 + (x1 - x0) * i / 32, z0 + (z1 - z0) * j / 32
                if point_in_polygon(poly, x, z):
                    lo = min(lo, self.ground(x, z))
        return lo

    def road_half(self, rid):
        r = self.roads[rid]
        return float(r.get('width', 6)) / 2 + float(r.get('shoulder', 1.5)) + float(r.get('curb', 0.15))

    def road_y(self, rid, p):
        r = self.roads[rid]
        pts = r.get('points', [])
        given = [q for q in pts if len(q) >= 3]
        if len(given) == len(pts) and pts:
            # every point gives y: lerp between the two nearest given points by arc length (as the loader does)
            line = self.lines[rid]
            s, _ = line_nearest(line, p)
            ctrl = [line_nearest(line, (float(q[0]), float(q[1])))[0] for q in pts]
            for i in range(len(pts) - 1):
                if ctrl[i] <= s <= ctrl[i + 1] and ctrl[i + 1] > ctrl[i]:
                    return float(pts[i][2]) + (float(pts[i + 1][2]) - float(pts[i][2])) * (s - ctrl[i]) / (ctrl[i + 1] - ctrl[i])
            return float(pts[-1][2])
        if self.ground:
            line = self.lines[rid]
            s, _ = line_nearest(line, p)
            acc = 0.0
            for i in range(len(line) - 1):
                seg = math.dist(line[i], line[i + 1])
                if acc + seg >= s:
                    t = (s - acc) / seg if seg > 0 else 0
                    return self.ground(line[i][0] + (line[i + 1][0] - line[i][0]) * t, line[i][1] + (line[i + 1][1] - line[i][1]) * t)
                acc += seg
            return self.ground(*line[-1])
        return None

    def on_y(self, eid, p):
        if eid in self.roads:
            return self.road_y(eid, p)
        if eid in self.levels:
            return self.levels[eid]
        if not eid and self.ground:
            return self.ground(*p)
        return None

    def is_place(self, eid):
        return eid in self.roads or eid in self.lots or eid in self.terraces

    def reach(self, on, p, slack):
        if on in self.roads:
            return line_nearest(self.lines[on], p)[1] <= self.road_half(on) + slack
        poly = self.polys.get(on)
        return bool(poly) and len(poly) >= 3 and (point_in_polygon(poly, *p) or dist_to_edge(poly, *p) <= slack)

    def check_poly(self, eid, poly):
        if len(poly) < 3:
            self.fail(eid, f'polygon not closed: {len(poly)} points (3 or more)')
        elif abs(signed_area(poly)) < 1.0:
            self.fail(eid, 'polygon has no area')
        elif not is_simple(poly):
            self.fail(eid, 'polygon crosses itself')

    def run(self):
        m = self.m
        seen = set()
        for group in ('roads', 'lots', 'terraces', 'stairs', 'walls', 'buildings'):
            for e in m.get(group, []):
                i = e.get('id', '')
                if not i:
                    self.fail(f'<{group[:-1]}>', 'has no id')
                    continue
                if i in seen:
                    self.fail(i, 'id used twice')
                seen.add(i)
        for rid, r in self.roads.items():
            if len(r.get('points', [])) < 2:
                self.fail(rid, 'road with fewer than 2 points')
            w = float(r.get('width', 6))
            if not MIN_ROAD_W <= w <= MAX_ROAD_W:
                self.fail(rid, f'road width {w:.2f} outside {MIN_ROAD_W:.1f}..{MAX_ROAD_W:.1f}')
            if float(r.get('shoulder', 1.5)) < 0 or float(r.get('curb', 0.15)) < 0:
                self.fail(rid, 'negative shoulder or curb')
        for lid, l in self.lots.items():
            self.check_poly(lid, self.polys[lid])
            if l.get('road') and l['road'] not in self.roads:
                self.fail(lid, f"lot's road {l['road']} is not in the map")
        for tid in self.terraces:
            self.check_poly(tid, self.polys[tid])
            if self.ground and len(self.polys[tid]) >= 3 and tid in self.levels:
                fill = self.levels[tid] - self.min_ground(self.polys[tid])
                self.notes.append(f'terrace {tid}: top {self.levels[tid]:.2f}, retaining wall up to {fill:.1f} m (estimate)')
        for s in m.get('stairs', []):
            sid = s.get('id', '')
            w = float(s.get('width', 1.4))
            if not MIN_STAIR_W <= w <= MAX_STAIR_W:
                self.fail(sid, f'stair width {w:.2f} outside {MIN_STAIR_W:.1f}..{MAX_STAIR_W:.1f}')
            a, b = (float(s['from'][0]), float(s['from'][1])), (float(s['to'][0]), float(s['to'][1]))
            fo, to = s.get('from_on', ''), s.get('to_on', '')
            for on in (fo, to):
                if on and not self.is_place(on):
                    self.fail(sid, f'stair end on {on}, which is not in the map')
            if fo and self.is_place(fo) and not self.reach(fo, a, 1.5):
                self.fail(sid, f"stair's foot does not reach {fo}")
            if to and self.is_place(to) and not self.reach(to, b, 1.5):
                self.fail(sid, f"stair's head does not reach {to}")
            run = math.dist(a, b)
            ya, yb = self.on_y(fo, a), self.on_y(to, b)
            if run < 0.3:
                self.fail(sid, 'stair shorter than 0.3 m')
            elif ya is None or yb is None:
                self.notes.append(f'stair {sid}: pitch not checked here (heights from the ground; give --relief or let the game check it)')
            else:
                rise = abs(yb - ya)
                deg = math.degrees(math.atan2(rise, max(run, 1e-6)))
                steps = math.ceil(rise / STEP_RISE) if rise > 0 else 0
                self.notes.append(f'stair {sid}: rise {rise:.2f} m on {run:.2f} m, {deg:.1f} deg, {steps} steps, {max(0, (steps - 1) // STEPS_PER_FLIGHT)} landing(s)')
                if deg > MAX_STAIR_DEG:
                    self.fail(sid, f'stair pitch {deg:.1f} deg over {MAX_STAIR_DEG:.0f} (rise {rise:.2f} m on {run:.2f} m)')
        for wl in m.get('walls', []):
            wid = wl.get('id', '')
            pts = [(float(p[0]), float(p[1])) for p in wl.get('points', [])]
            if len(pts) < 2:
                self.fail(wid, 'wall with fewer than 2 points')
            h = float(wl.get('height', 1.6))
            if not 0 < h <= 6:
                self.fail(wid, f'wall height {h:.2f} outside 0..6')
            if wl.get('on') and not self.is_place(wl['on']):
                self.fail(wid, f"wall on {wl['on']}, which is not in the map")
            length = sum(math.dist(pts[i], pts[i + 1]) for i in range(len(pts) - 1))
            if wl.get('closed') and len(pts) > 2:
                length += math.dist(pts[-1], pts[0])
            for o in wl.get('openings', []):
                at, ow = float(o.get('at', 0)), float(o.get('width', 1.2))
                if at - ow / 2 < 0 or at + ow / 2 > length or ow < MIN_DOOR_W:
                    self.fail(wid, f"opening at {at:.1f} (width {ow:.1f}) not on the wall's {length:.1f} m or narrower than {MIN_DOOR_W:.1f}")
        for b in m.get('buildings', []):
            bid = b.get('id', '')
            fp = poly_of(b.get('footprint', []))
            self.check_poly(bid, fp)
            if len(fp) < 3:
                continue
            if b.get('front') and not self.is_place(b['front']):
                self.fail(bid, f"front {b['front']} is not in the map")
            if b.get('on') and b['on'] not in self.lots and b['on'] not in self.terraces:
                self.fail(bid, f"stands on {b['on']}, which is no lot or terrace")
            exits = []
            for di, d in enumerate(b.get('doors', [])):
                e = int(d.get('edge', 0))
                if e < 0 or e >= len(fp):
                    self.fail(bid, f'door {di} on edge {e}, the footprint has {len(fp)}')
                    continue
                if float(d.get('width', 1.0)) < MIN_DOOR_W:
                    self.fail(bid, f'door {di} narrower than {MIN_DOOR_W:.1f}')
                at = max(0.0, min(1.0, float(d.get('at', 0.5))))
                p0, p1 = fp[e], fp[(e + 1) % len(fp)]
                mid = (p0[0] + (p1[0] - p0[0]) * at, p0[1] + (p1[1] - p0[1]) * at)
                ln = math.dist(p0, p1) or 1.0
                n = ((p1[1] - p0[1]) / ln, -(p1[0] - p0[0]) / ln)
                if point_in_polygon(fp, mid[0] + n[0] * 0.1, mid[1] + n[1] * 0.1):
                    n = (-n[0], -n[1])
                out = (mid[0] + n[0] * 0.5, mid[1] + n[1] * 0.5)
                if not any(self.reach(k, out, DOOR_REACH) for k in list(self.roads) + list(self.lots) + list(self.terraces)):
                    self.fail(bid, f'door {di} reaches no road, lot or terrace within {DOOR_REACH:.0f} m')
                if not any(math.dist(q, mid) < 2.0 for q in exits):
                    exits.append(mid)
            if len(exits) < 2:
                self.fail(bid, f'{len(exits)} exit(s), every building needs two (doors 2 m or more apart)')
            if not b.get('remodel'):
                st = self.styles.get('buildings', {}).get(b.get('style') or 'adobe_flat', {})
                g = b.get('grammar') or st.get('grammar') or DEFAULT_GRAMMAR
                try:
                    parse_grammar(g)
                except ValueError as e:
                    self.fail(bid, f'facade: {e}')
        self.walk_graph()
        return self.fails

    def walk_graph(self):
        """S47TownWalk's 'connected' rule on the map alone (the links the tools write: lot drives, stairs, doors to the front)."""
        m, ground = self.m, '~ground'
        node = lambda i: ground if not i or i == 'ground' else i
        g = {}

        def edge(a, b):
            if a and b and a != b:
                g.setdefault(a, set()).add(b)
                g.setdefault(b, set()).add(a)
        for rid in self.roads:
            edge(rid, ground)
        for lid, l in self.lots.items():
            if l.get('road'):
                edge(lid, l['road'])
        for s in m.get('stairs', []):
            edge(node(s.get('from_on', '')), node(s.get('to_on', '')))
        for b in m.get('buildings', []):
            if b.get('doors'):
                edge(b.get('id', ''), node(b.get('front') or b.get('on') or ''))
        seen, todo = {ground}, [ground]
        while todo:
            for n in g.get(todo.pop(), ()):
                if n not in seen:
                    seen.add(n)
                    todo.append(n)
        for lid in self.lots:
            if lid not in seen:
                self.fail(lid, 'walk/connected: lot is not on the walk graph: no road, link or stair reaches it')
        for tid in self.terraces:
            if tid not in seen:
                self.fail(tid, 'walk/connected: terrace is not on the walk graph: no stair or link reaches it')
        for b in m.get('buildings', []):
            if b.get('doors') and b.get('id', '') not in seen:
                self.fail(b['id'], 'walk/connected: building is not on the walk graph: its front reaches no road')

    def clear(self, occupied, clear_m):
        """Nothing of the map within clear_m of an occupied point, apart from where a road joins (its first point)."""
        pts = []
        for b in self.m.get('buildings', []):
            pts += [(b['id'], tuple(p)) for p in poly_of(b.get('footprint', []))]
        for k, poly in self.polys.items():
            pts += [(k, p) for p in poly]
        for s in self.m.get('stairs', []):
            pts += [(s['id'], tuple(s['from'])), (s['id'], tuple(s['to']))]
        for w in self.m.get('walls', []):
            pts += [(w['id'], (p[0], p[1])) for p in w.get('points', [])]
        for o in occupied:
            ox, oz, r = float(o['x']), float(o['z']), float(o.get('r', 0))
            worst = min(((math.dist(p, (ox, oz)) - r, eid) for eid, p in pts), default=(float('inf'), ''))
            road = min(((math.dist(p, (ox, oz)) - r, rid) for rid, line in self.lines.items() for p in line), default=(float('inf'), ''))
            if road[0] < clear_m:
                self.notes.append(f"road {road[1]} passes {road[0]:.0f} m from {o['id']}")
            if worst[0] < clear_m:
                self.fail(worst[1], f"{worst[0]:.0f} m from {o['id']} (keep {clear_m:.0f} m clear)")
        return self.fails


# ---------------------------------------------------------------- self-test (the same cases as S47TownMap::SelfTest)
GOOD = r'''{
  "version": 1, "place": "selftest",
  "roads": [{"id": "r", "kind": "gravel", "width": 5, "points": [[0, 0], [40, 0], [40, 40, 120]], "smooth": true}],
  "lots": [{"id": "lot", "polygon": [[5, 5], [25, 5], [25, 25], [5, 25], [5, 5]], "surface": "gravel", "road": "r"}],
  "terraces": [{"id": "t", "polygon": [[5, -30], [25, -30], [25, -10], [5, -10]], "top": "auto", "wall": "adobe", "rail": true}],
  "stairs": [{"id": "st", "from": [15, -3], "to": [15, -10], "width": 1.4, "from_on": "r", "to_on": "t"}],
  "walls": [{"id": "w", "points": [[5, 26], [25, 26]], "height": 1.6, "kind": "adobe", "openings": [{"at": 10, "width": 1.2, "kind": "gate"}]}],
  "buildings": [{"id": "b", "footprint": [[8, 8], [16, 8], [16, 16], [8, 16]], "floors": 1, "style": "adobe_flat", "front": "r",
                 "doors": [{"edge": 0, "at": 0.5}, {"edge": 2, "at": 0.5}], "grammar": null, "remodel": null, "hides": ["inside_back"]}]
}'''
CASES = [
    ('open polygon', '[[5, 5], [25, 5], [25, 25], [5, 25], [5, 5]]', '[[5, 5], [25, 5]]', 'polygon not closed'),
    ('narrow road', '"width": 5,', '"width": 2,', 'road width'),
    ('steep stair', '"top": "auto"', '"top": 110', 'stair pitch'),
    ('one exit', '{"edge": 0, "at": 0.5}, {"edge": 2, "at": 0.5}', '{"edge": 0, "at": 0.5}', 'exit(s)'),
    ('door far from all', '[[8, 8], [16, 8], [16, 16], [8, 16]]', '[[80, 80], [88, 80], [88, 88], [80, 88]]', 'reaches no road'),
    ('twice an id', '"id": "w"', '"id": "b"', 'id used twice'),
    ('missing ref', '"to_on": "t"', '"to_on": "t_gone"', 'not in the map'),
    ('opening off the wall', '"at": 10,', '"at": 30,', 'opening at'),
    ('unknown module', '"grammar": null', '"grammar": "[Corner][Tower]*[Door][Corner]"', "unknown module 'Tower'"),
    ('repeating door', '"grammar": null', '"grammar": "[Corner][Door]*[Corner]"', 'a door cannot repeat'),
    ('terrace island', '"from_on": "r", "to_on": "t"', '"from_on": "t", "to_on": "t"', 'terrace is not on the walk graph'),
]


def selftest():
    errs = []
    slope = lambda x, z: 100 + 0.1 * x
    lin = sample_line([(0, 0), (10, 0), (10, 10)], False)
    if len(lin) != 21:
        errs.append(f'spline: polyline sampled to {len(lin)} points, expected 21')
    s, d = line_nearest(lin, (12, 3))
    if abs(s - 13) > 1e-9 or abs(d - 2) > 1e-9:
        errs.append(f'spline: nearest {s:.3f} {d:.3f}, expected 13 and 2')
    cr = sample_line([(0, 0), (10, 0), (10, 10)], True, 0.5)
    off = max(min(seg_dist(p, (0, 0), (10, 0))[0], seg_dist(p, (10, 0), (10, 10))[0]) for p in cr)
    if not 0.05 < off < 2.5:
        errs.append(f'spline: Catmull-Rom strays {off:.2f} m')
    if not is_simple([(0, 0), (4, 0), (4, 4), (0, 4)]) or is_simple([(0, 0), (4, 4), (4, 0), (0, 4)]):
        errs.append('poly: bow tie not caught')
    try:
        church = parse_grammar('[Buttress][Wall]*[Door][Wall]*[Buttress]')
        if church[0] != (['Buttress'], False) or church[1] != (['Wall'], True) or parse_grammar(' [ corner ] [ wall | window ] * ')[1] != (['Wall', 'Win'], True):
            errs.append(f'grammar: parsed {church}')
    except ValueError as e:
        errs.append(f'grammar: the church grammar is refused: {e}')
    gs = json.loads(GOOD)
    gs['stairs'][0]['from_on'] = ''
    c = Check(gs, slope)
    if any('walk graph' in f for f in c.run()):
        errs.append('walk: a stair from the ground (from_on empty) does not join the ground: ' + '; '.join(c.fails))
    c = Check(json.loads(GOOD), slope)
    if c.run():
        errs.append('rules: the good map fails: ' + '; '.join(c.fails))
    if abs(c.levels.get('t', 0) - 102.55) > 1e-6:
        errs.append(f"loader: terrace auto top {c.levels.get('t')}, expected 102.55")
    for name, a, b, want in CASES:
        if a not in GOOD:
            errs.append(f'rules: case {name} does not apply')
            continue
        c = Check(json.loads(GOOD.replace(a, b)), slope)
        got = '; '.join(c.run())
        if want not in got:
            errs.append(f'rules: case {name} should fail with "{want}", got: {got or "no fails"}')
    for e in errs:
        print('SELFTEST FAIL:', e)
    print('SELFTEST', 'PASS' if not errs else 'FAIL', f'({len(errs)} fail(s))')
    return 0 if not errs else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('map', nargs='?')
    ap.add_argument('--relief', help='folder with relief.json/.bin and range_foot.json/.bin (Content/FreeformTerrain) for a ground estimate')
    ap.add_argument('--clear', help='occupied.json: points that must stay clear of the map')
    ap.add_argument('--styles', help="styles.json (default: the one in the map's folder)")
    ap.add_argument('-v', '--verbose', action='store_true')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    if not a.map:
        ap.error('a map file, or --selftest')
    try:
        m = json.load(open(a.map))
    except (OSError, ValueError) as e:
        print(f'TOWNMAP LOAD FAIL: {a.map}: {e}')
        return 2
    if m.get('version') != 1 or not m.get('place'):
        print(f'TOWNMAP LOAD FAIL: {a.map}: needs "version": 1 and a "place"')
        return 2
    ground = Relief(a.relief) if a.relief else None
    sp = a.styles or os.path.join(os.path.dirname(os.path.abspath(a.map)), 'styles.json')
    styles = None
    if os.path.exists(sp):
        try:
            styles = json.load(open(sp))
        except ValueError as e:
            print(f'TOWNMAP LOAD FAIL: {sp}: {e}')
            return 2
    elif a.styles:
        print(f'TOWNMAP LOAD FAIL: {sp}: not found')
        return 2
    c = Check(m, ground, styles)
    if styles is None:
        c.notes.append(f'no styles.json at {sp}: the facade grammars are checked against the default only')
    c.run()
    if a.clear:
        occ = json.load(open(a.clear))
        c.clear(occ['points'], float(m.get('clear_m', occ.get('clear_m', 150))))
    if a.verbose:
        for n in c.notes:
            print('  ' + n)
    for f in c.fails:
        print('S47 TOWNMAP FAIL:', f)
    counts = ', '.join(f"{len(m.get(k, []))} {k}" for k in ('roads', 'lots', 'terraces', 'stairs', 'walls', 'buildings'))
    print(f"TOWNMAP CHECK {m['place']}: {'PASS' if not c.fails else 'FAIL'} ({counts}; {len(c.fails)} fail(s))")
    return 0 if not c.fails else 1


if __name__ == '__main__':
    sys.exit(main())
