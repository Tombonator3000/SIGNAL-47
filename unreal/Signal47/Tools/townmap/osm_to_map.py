#!/usr/bin/env python3
"""osm_to_map.py: an OSM extract or a hand-drawn GeoJSON to a town map (Config/TownMap/<place>.json), PCG-CALICHE-20261123.

    python3 osm_to_map.py extract.osm   --place my_place --origin LAT,LON --at X,Z [--rotate DEG] -o out.json
    python3 osm_to_map.py extract.geojson --place my_place --origin LAT,LON --at X,Z -o out.json
    python3 osm_to_map.py drawing.geojson --place my_place --local [--at X,Z] -o out.json

Geographic input is projected flat around --origin (equirectangular, fine over a few km) and placed so that the origin
lands on road-local (X, Z): x east, z south (north is -Z), metres. --rotate turns the whole place clockwise seen from
above. --local: the GeoJSON is already in metres, [x, y] with y north (as drawn in most tools), shifted by --at.

What becomes what:
  highway=steps                         -> stairs (from the first to the last node; from_on/to_on left for the designer)
  highway=* (other, not footway/path)   -> roads (width from the tag table or width=*; track and unpaved are gravel)
  building=*                            -> buildings (two doors added: the edge nearest a road and the edge opposite,
                                           and a yard lot 4 m round it for the back door)
  barrier=wall|retaining_wall|fence     -> walls
  landuse/amenity/leisure areas, place=square -> lots
  GeoJSON "properties.townmap" may say road/lot/terrace/stair/wall/building directly (the hand-drawn path).
Names are never copied (no real names in the game): ids are made from the kind and a running number, or from
properties.id in a hand-drawn file. Run check_map.py on the result: an import is a start, not a finished map.
"""
import argparse
import json
import math
import sys
import xml.etree.ElementTree as ET

ROAD_W = {'motorway': 11, 'trunk': 9, 'primary': 8, 'secondary': 7, 'tertiary': 6.5, 'residential': 6, 'unclassified': 5,
          'service': 4, 'living_street': 4.5, 'track': 3.5, 'pedestrian': 4}
SKIP_HW = {'footway', 'path', 'cycleway', 'bridleway', 'corridor', 'elevator', 'proposed', 'construction'}
GRAVEL = {'gravel', 'unpaved', 'dirt', 'ground', 'compacted', 'fine_gravel', 'sand', 'earth'}
WALL = {'wall': ('adobe', 1.6), 'retaining_wall': ('stone', 1.2), 'fence': ('picket', 1.2), 'city_wall': ('stone', 4.0)}
EARTH_R = 6371008.8


class Proj:
    def __init__(self, origin, at, rotate, local):
        self.lat0, self.lon0 = origin if origin else (0.0, 0.0)
        self.ax, self.az = at
        self.rot = math.radians(rotate)
        self.local = local

    def __call__(self, lon_or_x, lat_or_y):
        if self.local:
            e, n = lon_or_x, lat_or_y
        else:
            e = math.radians(lon_or_x - self.lon0) * EARTH_R * math.cos(math.radians(self.lat0))
            n = math.radians(lat_or_y - self.lat0) * EARTH_R
        x, z = e, -n
        c, s = math.cos(self.rot), math.sin(self.rot)
        x, z = x * c - z * s, x * s + z * c
        return [round(x + self.ax, 2), round(z + self.az, 2)]


def closed(pts):
    return len(pts) >= 4 and pts[0] == pts[-1]


def num(v, default):
    try:
        return float(str(v).split()[0])
    except (ValueError, IndexError, TypeError):
        return default


class Builder:
    def __init__(self, place):
        self.m = {'version': 1, 'place': place, 'area': 'road', 'roads': [], 'lots': [], 'terraces': [], 'stairs': [], 'walls': [], 'buildings': []}
        self.n = {}

    def nid(self, kind, given=None):
        if given:
            return str(given)
        self.n[kind] = self.n.get(kind, 0) + 1
        return f'{kind}_{self.n[kind]:02d}'

    def add(self, tags, pts, given_id=None):
        t = tags.get('townmap')
        hw = tags.get('highway')
        if t == 'stair' or hw == 'steps':
            if len(pts) >= 2:
                self.m['stairs'].append({'id': self.nid('st', given_id), 'from': pts[0], 'to': pts[-1], 'width': num(tags.get('width'), 1.4), 'from_on': tags.get('from_on', ''), 'to_on': tags.get('to_on', '')})
        elif t == 'road' or (hw and hw not in SKIP_HW and not t):
            kind = tags.get('kind') or ('gravel' if hw == 'track' or tags.get('surface') in GRAVEL else 'asphalt')
            self.m['roads'].append({'id': self.nid('road', given_id), 'kind': kind, 'width': num(tags.get('width'), ROAD_W.get(hw, 5)), 'shoulder': 1.0, 'curb': 0.0 if kind == 'gravel' else 0.15, 'points': pts, 'smooth': len(pts) > 2})
        elif t == 'building' or ('building' in tags and not t):
            if closed(pts):
                self.m['buildings'].append({'id': self.nid('b', given_id), 'footprint': pts[:-1], 'floors': int(num(tags.get('building:levels') or tags.get('floors'), 1)), 'style': tags.get('style', 'adobe_flat'), 'front': '', 'doors': [], 'grammar': None, 'remodel': None, 'hides': []})
        elif t == 'wall' or tags.get('barrier') in WALL:
            kind, h = WALL.get(tags.get('barrier'), (tags.get('kind', 'adobe'), 1.6))
            w = {'id': self.nid('w', given_id), 'points': pts[:-1] if closed(pts) else pts, 'height': num(tags.get('height'), h), 'kind': tags.get('kind', kind), 'openings': []}
            if closed(pts):
                w['closed'] = True
            self.m['walls'].append(w)
        elif t == 'terrace':
            if closed(pts):
                self.m['terraces'].append({'id': self.nid('t', given_id), 'polygon': pts[:-1], 'top': tags.get('top', 'auto'), 'wall': tags.get('wall', 'stone'), 'rail': bool(tags.get('rail', False))})
        elif t == 'lot' or (closed(pts) and (tags.get('landuse') or tags.get('amenity') or tags.get('leisure') or tags.get('place') == 'square')):
            if closed(pts):
                self.m['lots'].append({'id': self.nid('lot', given_id), 'polygon': pts[:-1], 'surface': tags.get('surface_kind', 'gravel'), 'road': ''})

    def finish(self):
        """Doors for buildings without them (nearest edge to a road, and the opposite one), fronts and lots' roads."""
        lines = [(r['id'], r['points']) for r in self.m['roads']]

        def nearest_road(p):
            best = (float('inf'), '')
            for rid, pts in lines:
                for i in range(len(pts) - 1):
                    a, b = pts[i], pts[i + 1]
                    abx, abz = b[0] - a[0], b[1] - a[1]
                    l2 = abx * abx + abz * abz or 1.0
                    t = max(0.0, min(1.0, ((p[0] - a[0]) * abx + (p[1] - a[1]) * abz) / l2))
                    best = min(best, (math.dist(p, (a[0] + abx * t, a[1] + abz * t)), rid))
            return best
        for b in self.m['buildings']:
            fp = b['footprint']
            mids = [((fp[i][0] + fp[(i + 1) % len(fp)][0]) / 2, (fp[i][1] + fp[(i + 1) % len(fp)][1]) / 2) for i in range(len(fp))]
            scored = [(nearest_road(mp), i) for i, mp in enumerate(mids)]
            (d, rid), front = min(scored)
            b['front'] = rid if d < 40 else ''
            if not b['doors']:
                back = (front + len(fp) // 2) % len(fp)
                b['doors'] = [{'edge': front, 'at': 0.5}, {'edge': back if back != front else (front + 1) % len(fp), 'at': 0.5, 'kind': 'back'}]
                # a yard 4 m round it, so the back door has somewhere to go (check_map: every door reaches a road or a lot)
                x0, x1 = min(q[0] for q in fp) - 4, max(q[0] for q in fp) + 4
                z0, z1 = min(q[1] for q in fp) - 4, max(q[1] for q in fp) + 4
                yard = [[round(x0, 2), round(z0, 2)], [round(x1, 2), round(z0, 2)], [round(x1, 2), round(z1, 2)], [round(x0, 2), round(z1, 2)]]
                self.m['lots'].append({'id': 'yard_' + b['id'], 'polygon': yard, 'surface': 'packed', 'road': b['front']})
                b['on'] = 'yard_' + b['id']
        for lot in self.m['lots']:
            if lot['road']:
                continue
            c = (sum(p[0] for p in lot['polygon']) / len(lot['polygon']), sum(p[1] for p in lot['polygon']) / len(lot['polygon']))
            d, rid = nearest_road(c)
            lot['road'] = rid if d < 60 else ''
        return self.m


def read_osm(path, proj, b):
    root = ET.parse(path).getroot()
    nodes = {n.get('id'): (float(n.get('lon')), float(n.get('lat'))) for n in root.iter('node')}
    for w in root.iter('way'):
        tags = {t.get('k'): t.get('v') for t in w.iter('tag')}
        pts = [proj(*nodes[nd.get('ref')]) for nd in w.iter('nd') if nd.get('ref') in nodes]
        if len(pts) >= 2:
            b.add(tags, pts)


def read_geojson(path, proj, b):
    g = json.load(open(path))
    feats = g['features'] if g.get('type') == 'FeatureCollection' else [g]
    for f in feats:
        geom, props = f.get('geometry') or {}, dict(f.get('properties') or {})
        kind = geom.get('type')
        rings = []
        if kind == 'LineString':
            rings = [geom['coordinates']]
        elif kind == 'Polygon':
            rings = [geom['coordinates'][0]]
        elif kind == 'MultiPolygon':
            rings = [p[0] for p in geom['coordinates']]
        elif kind == 'MultiLineString':
            rings = geom['coordinates']
        for r in rings:
            pts = [proj(c[0], c[1]) for c in r]
            if len(pts) >= 2:
                b.add(props, pts, props.get('id') if len(rings) == 1 else None)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('input')
    ap.add_argument('--place', required=True)
    ap.add_argument('--origin', help='LAT,LON that lands on --at (geographic input)')
    ap.add_argument('--at', default='0,0', help='road-local X,Z of the origin (default 0,0)')
    ap.add_argument('--rotate', type=float, default=0.0, help='degrees clockwise seen from above')
    ap.add_argument('--local', action='store_true', help='GeoJSON already in metres, [x, y-north]')
    ap.add_argument('-o', '--out', help='output file (default: stdout)')
    a = ap.parse_args()
    if not a.local and not a.origin:
        ap.error('geographic input needs --origin LAT,LON (or --local for a drawing in metres)')
    origin = tuple(float(v) for v in a.origin.split(',')) if a.origin else None
    at = tuple(float(v) for v in a.at.split(','))
    proj = Proj(origin, at, a.rotate, a.local)
    b = Builder(a.place)
    if a.input.lower().endswith(('.osm', '.xml')):
        read_osm(a.input, proj, b)
    else:
        read_geojson(a.input, proj, b)
    m = b.finish()
    text = json.dumps(m, indent=1)
    if a.out:
        open(a.out, 'w').write(text + '\n')
    else:
        print(text)
    counts = ', '.join(f'{len(m[k])} {k}' for k in ('roads', 'lots', 'terraces', 'stairs', 'walls', 'buildings'))
    print(f'osm_to_map: {a.place}: {counts}. Now run check_map.py on it.', file=sys.stderr)
    return 0


if __name__ == '__main__':
    sys.exit(main())
