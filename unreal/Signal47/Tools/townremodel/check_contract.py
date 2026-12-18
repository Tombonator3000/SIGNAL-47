#!/usr/bin/env python3
"""TOWN-REMODEL-20261118: kontroll av en byggkontrakt (cinema | radio | feed | sheriff) uten Blender og uten Unreal.

Samme regler som spillets S47TownRemodel::SelfTest (Source/Signal47/Private/S47TownRemodel.cpp): gangeren (radius 0,27 m) flyter
over kontraktens gulv, trapper, vegger og møbler i et rutenett på 10 cm. Skjemaet står i
~/scratch-bm/town-remodel-20261118/CONTRACT_SCHEMA.md. Endres en regel her, endres den også i C++ (Plan::Check).

  python3 check_contract.py <id>.contract.json [--map ut.txt]
Skriver PASS eller hver feil; avslutter med 1 ved feil.
"""
import json
import sys
from collections import deque

R = 0.27          # gangerens radius
STEP = 0.10       # rutenett
RISE = 0.30       # høyeste trinn mellom to naboruter
EPS = 1e-6

# Avgjort i CONTRACT_SCHEMA.md del 1: rot, front, fotavtrykk og hoveddørens bruksnøkkel.
DECIDED = {
    'cinema': dict(root=[7985, 8.987393, 2162], front=1, footprint=[-24, 0, -10, 10], use='cinema', hides=2),
    'radio': dict(root=[8020, 4.442167, 2036.4], front=-1, footprint=[0, 12, -7, 7], use='radioLobbyDoor', hides=1),
    'feed': dict(root=[7985, 11.325557, 2202], front=1, footprint=[-20, 0, -12, 4], use='feed', hides=1),
    'sheriff': dict(root=[7984, 7.192696, 2106], front=1, footprint=[-16, 0, -8.6, 7.4], use='sheriffDoor', hides=2),
}
REQUIRED = {
    'cinema': dict(use=['ticket_booth', 'kiosk', 'projector', 'hall_seat'],
                   npc=['ticket_seat', 'kiosk_clerk', 'projectionist', 'usher', 'patron_1', 'patron_2', 'patron_3'],
                   anchors=['poster_n', 'poster_s', 'marquee', 'screen', 'booth_port']),
    'radio': dict(use=['radio_board', 'console', 'tape_shelf'], npc=['air_seat', 'reception_desk', 'staff_coffee'],
                  anchors=['buzzer', 'onair', 'sign_1420', 'studio_window']),
    'feed': dict(use=['feed_counter', 'price_board', 'office_desk', 'dock_edge'], npc=['clerk', 'customer', 'office_seat', 'dock_hand'],
                 anchors=['sign_feed', 'price_board']),
    'sheriff': dict(use=['front_counter', 'sheriff_desk', 'dispatch_radio', 'map_board', 'files', 'coffee'],
                    npc=['desk_seat', 'dispatch_seat', 'board_stand', 'coffee_stand', 'files_stand', 'window_stand', 'door_in'],
                    anchors=['sign_sheriff', 'map', 'notice_board']),
}
ROLES = {'shell', 'structure', 'interior', 'glass', 'fixtures', 'stairs', 'door', 'ground', 'dirt'}  # dirt: a decal sheet (look lift): no collision, no shadow, never Nanite


def rect_ok(r):
    return isinstance(r, list) and len(r) == 4 and r[0] < r[1] and r[2] < r[3]


def inside(r, x, y, pad=0.0):
    return r[0] - pad <= x <= r[1] + pad and r[2] - pad <= y <= r[3] + pad


def overlap(a, b, eps=0.005):
    return min(a[1], b[1]) - max(a[0], b[0]) > eps and min(a[3], b[3]) - max(a[2], b[2]) > eps


def passage(d, reach=0.6):
    """Døråpningens gulv: bredden langs veggen, reach til hver side av den."""
    x, y = d['at']
    w = d['width'] / 2
    return [x - w, x + w, y - reach, y + reach] if d['axis'] == 'x' else [x - reach, x + reach, y - w, y + w]


def blocker(d):
    """En stengt/låst dør som vegg tvers over åpningen."""
    x, y = d['at']
    w = d['width'] / 2
    return [x - w, x + w, y - .08, y + .08] if d['axis'] == 'x' else [x - .08, x + .08, y - w, y + w]


class Plan:
    def __init__(self, c):
        self.c = c
        self.fails = []
        self.warns = []
        self.rooms = c.get('rooms', [])
        self.doors = c.get('doors', [])
        self.walls = c.get('walls', [])
        self.furniture = c.get('furniture', [])
        self.platforms = c.get('platforms', [])
        self.stairs = c.get('stairs', [])
        # Flater gangeren kan stå på: (navn, rekt, z-funksjon)
        self.surfaces = []
        for r in self.rooms:
            self.surfaces.append(('room:' + r['id'], r['rect'], self._flat(r.get('floor', 0.0))))
        for p in self.platforms:
            self.surfaces.append(('platform:' + p['id'], p['rect'], self._flat(p['z'])))
        for d in self.doors:
            self.surfaces.append(('door:' + d['id'], passage(d), self._flat(d.get('floor', 0.0))))
        for s in self.stairs:
            for k, f in enumerate(s.get('flights', [])):
                self.surfaces.append(('flight:%s:%d' % (s['id'], k), f['rect'], self._ramp(f)))
            for k, l in enumerate(s.get('landings', [])):
                self.surfaces.append(('landing:%s:%d' % (s['id'], k), l['rect'], self._flat(l['z'])))
        xs = [s[1][0] for s in self.surfaces] + [s[1][1] for s in self.surfaces]
        ys = [s[1][2] for s in self.surfaces] + [s[1][3] for s in self.surfaces]
        self.x0, self.y0 = min(xs) - .5, min(ys) - .5
        self.nx = int((max(xs) + .5 - self.x0) / STEP) + 1
        self.ny = int((max(ys) + .5 - self.y0) / STEP) + 1

    @staticmethod
    def _flat(z):
        return lambda x, y: z

    @staticmethod
    def _ramp(f):
        r, (za, zb) = f['rect'], f['z']
        if f['axis'] == 'x':
            return lambda x, y: za + (zb - za) * min(1.0, max(0.0, (x - r[0]) / (r[1] - r[0])))
        return lambda x, y: za + (zb - za) * min(1.0, max(0.0, (y - r[2]) / (r[3] - r[2])))

    def solids(self, shut=(), grow=R):
        """(rekt blåst opp med grow, z0, z1) for vegger, møbler, låste dører og dørene i shut."""
        out = []
        for w in self.walls:
            z = w.get('z', [-0.5, 2.0])
            out.append((w['rect'], z[0], z[1]))
        for f in self.furniture:
            if f.get('seat'):
                continue
            fl = f.get('floor', 0.0)
            out.append((f['rect'], fl - .4, fl + .9))
        for d in self.doors:
            if d.get('start') == 'locked' or d['id'] in shut:
                fl = d.get('floor', 0.0)
                out.append((blocker(d), fl - .4, fl + .9))
        return [([r[0] - grow, r[1] + grow, r[2] - grow, r[3] + grow], a, b) for r, a, b in out]

    def clear(self, ax, ay, bx, by, z, pad=0.2):
        """Rett gange mellom to punkter på ett gulv, fri for vegger, møbler og låste dører (blåst opp med pad)."""
        sol = self.solids(grow=pad)
        n = max(1, int(((bx - ax) ** 2 + (by - ay) ** 2) ** .5 / .1 + .999))
        for k in range(n + 1):
            x, y = ax + (bx - ax) * k / n, ay + (by - ay) * k / n
            if any(a - EPS <= z <= b + EPS and r[0] < x < r[1] and r[2] < y < r[3] for r, a, b in sol):
                return False
        return True

    def walk_nodes(self):
        """NPC-dagens noder (S47TownRemodel::DayGraph): 0,75 m på hver side av hver dør, og midten av hvert rom der den er fri."""
        out = []
        rooms = {r['id']: r for r in self.rooms}
        for d in self.doors:
            if d.get('start') == 'locked':
                continue
            for side in (-1.0, 1.0):
                x = d['at'][0] + (0 if d['axis'] == 'x' else side * .75)
                y = d['at'][1] + (side * .75 if d['axis'] == 'x' else 0)
                room = next((rid for rid in d['rooms'] if rid in rooms and inside(rooms[rid]['rect'], x, y, .2)), None)
                if room:
                    out.append((room, x, y))
        for r in self.rooms:
            x, y = (r['rect'][0] + r['rect'][1]) / 2, (r['rect'][2] + r['rect'][3]) / 2
            if self.clear(x, y, x, y, r.get('floor', 0.0), .3):
                out.append((r['id'], x, y))
        return out

    def flood(self, starts, shut=()):
        """Bredde først fra startpunktene [(x, y, z)]. Gir mengden nådde (i, j, flate)."""
        solids = self.solids(shut)
        free = {}

        def node_free(i, j, s):
            key = (i, j, s)
            if key in free:
                return free[key]
            x, y = self.x0 + i * STEP, self.y0 + j * STEP
            name, rect, zf = self.surfaces[s]
            ok = inside(rect, x, y, EPS)
            if ok:
                h = zf(x, y)
                for r, a, b in solids:
                    if a - EPS <= h <= b + EPS and r[0] < x < r[1] and r[2] < y < r[3]:
                        ok = False
                        break
            free[key] = ok
            return ok

        cells = {}
        for s, (name, rect, zf) in enumerate(self.surfaces):
            for i in range(max(0, int((rect[0] - self.x0) / STEP)), min(self.nx, int((rect[1] - self.x0) / STEP) + 2)):
                for j in range(max(0, int((rect[2] - self.y0) / STEP)), min(self.ny, int((rect[3] - self.y0) / STEP) + 2)):
                    if inside(rect, self.x0 + i * STEP, self.y0 + j * STEP, EPS):
                        cells.setdefault((i, j), []).append(s)
        seen = set()
        queue = deque()
        for x, y, z in starts:
            i, j = round((x - self.x0) / STEP), round((y - self.y0) / STEP)
            for s in cells.get((i, j), []):
                if abs(self.surfaces[s][2](self.x0 + i * STEP, self.y0 + j * STEP) - z) <= RISE and node_free(i, j, s):
                    seen.add((i, j, s))
                    queue.append((i, j, s))
        while queue:
            i, j, s = queue.popleft()
            h = self.surfaces[s][2](self.x0 + i * STEP, self.y0 + j * STEP)
            for di, dj in ((1, 0), (-1, 0), (0, 1), (0, -1), (0, 0)):
                a, b = i + di, j + dj
                for t in cells.get((a, b), []):
                    if (a, b, t) in seen:
                        continue
                    if abs(self.surfaces[t][2](self.x0 + a * STEP, self.y0 + b * STEP) - h) > RISE:
                        continue
                    if node_free(a, b, t):
                        seen.add((a, b, t))
                        queue.append((a, b, t))
        return seen

    def reached_surface(self, seen, name):
        s = next((k for k, v in enumerate(self.surfaces) if v[0] == name), None)
        return s is not None and any(n[2] == s for n in seen)

    def near_reached(self, seen, x, y, z, reach):
        i0, j0 = round((x - self.x0) / STEP), round((y - self.y0) / STEP)
        n = int(reach / STEP) + 1
        for i, j, s in seen:
            if abs(i - i0) <= n and abs(j - j0) <= n:
                px, py = self.x0 + i * STEP, self.y0 + j * STEP
                if (px - x) ** 2 + (py - y) ** 2 <= reach * reach + EPS and abs(self.surfaces[s][2](px, py) - z) <= 0.6:
                    return True
        return False


def check(c, map_path=None):
    fails, warns = [], []
    F = fails.append
    bid = c.get('id')
    if bid not in DECIDED:
        return ['id must be cinema, radio, feed or sheriff: %r' % bid], warns
    D = DECIDED[bid]
    Id = bid.capitalize()
    if c.get('version') != 1:
        F('version must be 1')
    fr = c.get('frame', {})
    if [round(v, 4) for v in fr.get('root_world_three_m', [])] != [round(v, 4) for v in D['root']]:
        F('frame.root_world_three_m must be %s (CONTRACT_SCHEMA 1)' % D['root'])
    if fr.get('front') != D['front']:
        F('frame.front must be %d' % D['front'])
    foot = c.get('footprint')
    if not rect_ok(foot) or any(abs(a - b) > 0.011 for a, b in zip(foot, D['footprint'])):
        F('footprint must be %s (CONTRACT_SCHEMA 1), got %s' % (D['footprint'], foot))
        foot = D['footprint']
    # ---- deler
    parts = {p.get('name'): p for p in c.get('parts', [])}
    for name, p in parts.items():
        if not str(name).startswith('SM_TR_%s_' % Id):
            F('part %s: name must start with SM_TR_%s_' % (name, Id))
        if p.get('role') not in ROLES:
            F('part %s: role %r' % (name, p.get('role')))
        if p.get('fbx') != '%s.fbx' % name:
            F('part %s: fbx must be %s.fbx' % (name, name))
        if p.get('role') in ('shell', 'structure', 'interior') and len(p.get('lods', [])) != 2:
            F('part %s: needs LOD1 and LOD2 files' % name)
        for m in p.get('materials', []):
            if not m.startswith('M_TR_%s_' % Id):
                F('part %s: material slot %s must start with M_TR_%s_' % (name, m, Id))
        b = p.get('bounds_local_m')
        if not (isinstance(b, list) and len(b) == 2 and all(len(v) == 3 for v in b)):
            F('part %s: bounds_local_m [[x,y,z],[x,y,z]] read back from the FBX' % name)
    for role in ('shell', 'structure'):
        if not any(p.get('role') == role for p in parts.values()):
            F('no part with role %s' % role)
    hours = c.get('hours')
    def clock(v):
        return isinstance(v, str) and len(v.split(':')) == 2 and all(x.isdigit() for x in v.split(':'))
    if hours is not None and not (isinstance(hours, list) and len(hours) == 2):
        ok = isinstance(hours, dict) and ((isinstance(hours.get('open'), list) and len(hours['open']) == 2) or (clock(hours.get('open')) and clock(hours.get('close'))))
        if ok:
            ok = all(str(d).lower()[:3] in ('mon', 'tue', 'wed', 'thu', 'fri', 'sat', 'sun') for d in hours.get('open_days', []))
        if not ok:
            F('hours: [from, to], or {"open": [from, to], "onair": [from, to]}, or {"open": "18:00", "close": "23:30", "open_days": ["fri", "sat", "sun"]}')
    if c.get('sign_until', 'dawn') not in ('dawn', 'closing'):
        F('sign_until: dawn (default) or closing')
    entry = c.get('closed_entry') or (hours.get('closed_entry') if isinstance(hours, dict) else None)
    if entry is not None:
        d = next((d for d in c.get('doors', []) if d.get('id') == entry), None)
        if not d or d.get('kind') != 'exterior' or not d.get('leaves'):
            F('closed_entry %r must be an exterior door with a leaf' % entry)
    for gp in c.get('ground_props', []):
        part = parts.get(gp.get('part'))
        at = gp.get('at', [])
        if not part or part.get('role') != 'ground' or len(at) != 2 or inside(foot, at[0], at[1]) or ('rect' in gp and not rect_ok(gp['rect'])):
            F('ground_prop %s: part with role ground, at [x,y] outside the footprint, optional rect' % gp.get('id'))
    for g in c.get('glow', []):
        grp = str(g.get('group', ''))
        if grp not in ('sign', 'night', 'always', 'onair', 'open', 'show', 'never') and not grp.startswith('room:'):
            F('glow %s/%s: group sign|night|always|onair|open|room:<roomId>' % (g.get('part'), g.get('slot')))
        if g.get('part') not in parts or g.get('slot') not in parts.get(g.get('part'), {}).get('materials', []):
            F('glow %s/%s is not a slot of a listed part' % (g.get('part'), g.get('slot')))
    # ---- rekter
    for kind in ('rooms', 'platforms', 'walls', 'furniture'):
        for row in c.get(kind, []):
            if not rect_ok(row.get('rect')):
                F('%s %s: rect must be [x0,x1,y0,y1] with x0<x1, y0<y1' % (kind, row.get('id')))
    if fails:
        return fails, warns
    rooms = {r['id']: r for r in c.get('rooms', [])}
    doors = {d['id']: d for d in c.get('doors', [])}
    if len(rooms) != len(c.get('rooms', [])) or len(doors) != len(c.get('doors', [])):
        F('room and door ids must be unique')
    for r in rooms.values():
        if not inside(foot, (r['rect'][0] + r['rect'][1]) / 2, (r['rect'][2] + r['rect'][3]) / 2):
            F('room %s lies outside the footprint' % r['id'])
        if r.get('ceiling', 0) - r.get('floor', 0) < 2.2:
            F('room %s: ceiling less than 2.20 over the floor' % r['id'])
    for d in doors.values():
        if d.get('axis') not in ('x', 'y') or d.get('kind') not in ('exterior', 'interior') or len(d.get('at', [])) != 2:
            F('door %s: needs at [x,y], axis x|y, kind exterior|interior' % d['id'])
            continue
        if d.get('width', 0) < 0.9:
            F('door %s: clear width %.2f under 0.90 (the walker does not pass); the spec wants 1.20' % (d['id'], d.get('width', 0)))
        elif d['width'] < 1.2 - EPS:
            warns.append('door %s: clear width %.2f under the spec minimum 1.20' % (d['id'], d['width']))
        if d.get('height', 0) < 2.0:
            F('door %s: height under 2.00' % d['id'])
        rs = d.get('rooms', [])
        if len(rs) != 2 or rs[0] not in rooms or not (rs[1] in rooms or str(rs[1]).startswith('outside:')):
            F('door %s: rooms must be [room, room|outside:street|north|south|back]' % d['id'])
        if (d['kind'] == 'exterior') != str((rs + ['', ''])[1]).startswith('outside:'):
            F('door %s: kind exterior goes with an outside: second room, interior with a room' % d['id'])
        for leaf in d.get('leaves', []):
            if leaf.get('part') not in parts or parts[leaf['part']].get('role') != 'door':
                F('door %s: leaf part %s is not a listed part with role door' % (d['id'], leaf.get('part')))
            if len(leaf.get('hinge', [])) != 2 or 'swing_deg' not in leaf:
                F('door %s: leaf needs hinge [x,y] and swing_deg' % d['id'])
        if d.get('start', 'open') not in ('open', 'closed', 'locked'):
            F('door %s: start open|closed|locked' % d['id'])
    if fails:
        return fails, warns
    ext = [d for d in doors.values() if d['kind'] == 'exterior' and d.get('start') != 'locked']
    main = [d for d in doors.values() if d.get('use')]
    if len(main) != 1 or main[0].get('use') != D['use'] or main[0]['kind'] != 'exterior' or not main[0].get('leaves'):
        F('exactly one exterior door carries "use": "%s" (the main street door) and it has a leaf' % D['use'])
        return fails, warns
    main = main[0]
    if len(ext) < 2:
        F('at least two exterior doors that are not locked')
    # ---- møbler mot vegger, døråpninger og trapper
    plan = Plan(c)
    for f in plan.furniture:
        fz = [f.get('floor', 0.0) - .4, f.get('floor', 0.0) + .9]
        for w in plan.walls:
            z = w.get('z', [-0.5, 2.0])
            if overlap(f['rect'], w['rect']) and z[0] <= fz[1] and z[1] >= fz[0]:
                F('furniture %s stands in wall %s' % (f['id'], w.get('id')))
        for d in doors.values():
            if abs(d.get('floor', 0.0) - f.get('floor', 0.0)) < 1.0 and overlap(f['rect'], passage(d, 1.0)):
                F('furniture %s stands in the passage of door %s (its width, 1.0 m each side)' % (f['id'], d['id']))
        for s in plan.stairs:
            for fl in s.get('flights', []):
                if overlap(f['rect'], fl['rect']) and min(fl['z']) - .4 <= f.get('floor', 0.0) <= max(fl['z']) + .4:
                    F('furniture %s stands on a flight of %s' % (f['id'], s['id']))
    for s in plan.stairs:
        for fl in s.get('flights', []):
            r = fl['rect']
            run = (r[1] - r[0]) if fl.get('axis') == 'x' else (r[3] - r[2])
            wide = (r[3] - r[2]) if fl.get('axis') == 'x' else (r[1] - r[0])
            rise = abs(fl['z'][1] - fl['z'][0])
            if run <= 0 or rise / run > 0.70:
                F('stair %s: a flight steeper than 0.70 (rise %.2f over %.2f)' % (s['id'], rise, run))
            if wide < 1.2 - EPS:
                F('stair %s: a flight narrower than 1.20' % s['id'])
    # ---- gangeren
    def start_of(d):
        x, y = d['at']
        return [(x, y, d.get('floor', 0.0))]

    def door_reached(seen, d):
        return plan.reached_surface(seen, 'door:' + d['id']) and plan.near_reached(seen, d['at'][0], d['at'][1], d.get('floor', 0.0), 0.15)

    seen = plan.flood(start_of(main))
    if not seen:
        F('the main door %s is shut in by a wall or furniture' % main['id'])
        return fails, warns
    for d in doors.values():
        if d.get('start') != 'locked' and not door_reached(seen, d):
            F('door %s cannot be walked through from the main door (walled, furnished shut, or its rooms are cut off)' % d['id'])
    for r in rooms.values():
        if not plan.reached_surface(seen, 'room:' + r['id']):
            F('room %s cannot be reached from the main door' % r['id'])
    need = [r for r in rooms.values() if not r.get('dead_end')]
    # hoveddøra sperret: fra alle andre ytterdører
    others = [d for d in ext if d['id'] != main['id']]
    out = plan.flood([p for d in others for p in start_of(d)], shut={main['id']})
    for r in need:
        if not plan.reached_surface(out, 'room:' + r['id']):
            F('with the main door blocked, room %s reaches no other exterior door' % r['id'])
    # hver innerdør sperret etter tur: fra alle ytterdører
    for d in doors.values():
        if d['kind'] != 'interior' or d.get('start') == 'locked':
            continue
        both = [x for x in d['rooms'] if x in rooms and rooms[x].get('dead_end')]
        got = plan.flood([p for e in ext for p in start_of(e)], shut={d['id']})
        for r in need:
            if not plan.reached_surface(got, 'room:' + r['id']):
                F('with door %s blocked, room %s reaches no exterior door (mark a calm single-door room "dead_end": true)' % (d['id'], r['id']))
        del both
    # ---- punkter
    def spot(kind, row, key, sit=False):
        rid = row.get('room')
        if rid not in rooms and not str(rid).startswith('outside') and not str(rid).startswith('platform:'):
            F('%s %s: room %r is not a room' % (kind, row.get('id'), rid))
            return
        p = row.get(key)
        if not p or len(p) < 2:
            F('%s %s: needs %s [x,y]' % (kind, row.get('id'), key))
            return
        if rid in rooms:
            z = rooms[rid].get('floor', 0.0)
            if not inside(rooms[rid]['rect'], p[0], p[1], 0.01):
                F('%s %s: %s lies outside room %s' % (kind, row['id'], key, rid))
            elif not plan.near_reached(seen, p[0], p[1], z, 0.7 if sit else 0.12):
                F('%s %s: the walker cannot stand at %s (in a wall or furniture, or cut off)' % (kind, row['id'], p[:2]))

    for u in c.get('use_spots', []):
        spot('use_spot', u, 'stand')
        if len(u.get('look', [])) != 3:
            F('use_spot %s: look [x,y,z]' % u.get('id'))
    for n in c.get('npc_spots', []):
        if n.get('pose') not in ('stand', 'sit', 'lean'):
            F('npc_spot %s: pose stand|sit|lean' % n.get('id'))
        spot('npc_spot', n, 'at', sit=n.get('pose') == 'sit')
        if len(n.get('face', [])) != 2:
            F('npc_spot %s: face [x,y]' % n.get('id'))
    for h in c.get('hides', []):
        spot('hide', h, 'at', sit=True)
    # NPC-dagen går rett fra en dør i rommet (eller rommets midte) til plassen: det siste steget må være fritt.
    nodes = plan.walk_nodes()
    for n in c.get('npc_spots', []):
        rid = n.get('room')
        if rid in rooms and len(n.get('at', [])) >= 2:
            z = rooms[rid].get('floor', 0.0)
            pad = 0.0 if n.get('pose') == 'sit' else 0.12
            if not any(room == rid and plan.clear(x, y, n['at'][0], n['at'][1], z, pad) for room, x, y in nodes):
                F('npc_spot %s: no straight walk to it from a door of room %s or from the room\'s middle (furniture or a wall in the way)' % (n.get('id'), rid))
    have = dict(use={u.get('id') for u in c.get('use_spots', [])}, npc={n.get('id') for n in c.get('npc_spots', [])},
                anchors={a.get('id') for a in c.get('anchors', [])})
    for key, label in (('use', 'use_spots'), ('npc', 'npc_spots'), ('anchors', 'anchors')):
        for want in REQUIRED[bid][key]:
            if want not in have[key]:
                F('%s: required id %s is missing' % (label, want))
    for a in c.get('anchors', []):
        if len(a.get('at', [])) != 3 or len(a.get('normal', [])) != 2 or len(a.get('size', [])) != 2:
            F('anchor %s: at [x,y,z], normal [x,y], size [w,h]' % a.get('id'))
    if bid == 'cinema':
        for a in c.get('anchors', []):
            want = {'poster_n': [0.16, 7.0, 1.51], 'poster_s': [0.16, -7.0, 1.51]}.get(a.get('id'))
            if want and any(abs(x - y) > 0.011 for x, y in zip(a.get('at', [0, 0, 0]), want)):
                F('anchor %s must be at %s: the existing poster prints stay there' % (a['id'], want))
    if len(c.get('hides', [])) < D['hides']:
        F('at least %d hides' % D['hides'])
    # ---- lys
    lit = {l.get('room') for l in c.get('lights', [])}
    for r in rooms.values():
        if r['id'] not in lit:
            F('room %s has no light' % r['id'])
    for l in c.get('lights', []):
        if l.get('type') not in ('point', 'spot', 'rect', 'tube') or len(l.get('at', [])) != 3 or len(l.get('color', [])) != 3:
            F('light %s: type point|spot|rect|tube, at [x,y,z], color [r,g,b]' % l.get('id'))
        if l.get('on') not in ('open', 'night', 'always', 'sign', 'show', 'onair', 'never'):
            F('light %s: on open|night|always|sign|show|onair|never' % l.get('id'))
    # ---- vinduer
    for w in c.get('windows', []):
        if w.get('peek'):
            p = w.get('peek_stand')
            if not p or inside(foot, p[0], p[1]):
                F('window %s: peek_stand must be a point outside the footprint' % w.get('id'))
    # ---- nedganger
    links = {g.get('door') for g in c.get('ground_links', [])}
    for d in doors.values():
        if d['kind'] == 'exterior' and d['id'] not in links:
            F('exterior door %s has no ground_links row' % d['id'])
    for g in c.get('ground_links', []):
        if g.get('kind') not in ('steps', 'ramp') or g.get('dir') not in ('+x', '-x', '+y', '-y') or not rect_ok(g.get('top')):
            F('ground_link %s: kind steps|ramp, dir +x|-x|+y|-y, top rect' % g.get('id'))
        elif g['kind'] == 'ramp' and g.get('run', 0) <= 0:
            F('ground_link %s: a ramp needs run' % g.get('id'))
    # ---- ruter
    escapes = set()
    for rt in c.get('routes', []):
        path = rt.get('path', [])
        ok = len(path) >= 2 and path[0] in rooms
        for k in range(1, len(path), 2):
            d = doors.get(path[k])
            a = path[k - 1]
            b = path[k + 1] if k + 1 < len(path) else None
            if not d or a not in d['rooms'] or (b is not None and b not in d['rooms']) or d.get('start') == 'locked':
                ok = False
        if not ok:
            F('route %s: rooms and doors must alternate, each door joining its two neighbours, no locked door' % rt.get('id'))
        elif rt.get('kind') == 'escape':
            last = doors.get(path[-1])
            if not last or last['kind'] != 'exterior':
                F('route %s: an escape ends in an exterior door' % rt.get('id'))
            else:
                escapes.add(last['id'])
    if len(escapes) < 2:
        F('at least two escape routes ending in different exterior doors')
    ex = c.get('exterior', {})
    for key in ('street_view', 'yard_view'):
        if len(ex.get(key, [])) != 2 or inside(foot, *ex.get(key, [0, 0])[:2]):
            F('exterior.%s: a point [x,y] outside the footprint' % key)
    if map_path:
        write_map(plan, seen, map_path)
    return fails, warns


def write_map(plan, seen, path):
    """Grunnplanet slik gangeren ser det: # vegg, f møbel, . nådd, x gulv som ikke nås. Nord opp, øst til høyre."""
    solids = plan.solids()
    reached = {(i, j) for i, j, s in seen if plan.surfaces[s][2](plan.x0 + i * STEP, plan.y0 + j * STEP) < 1.0}
    rows = []
    for j in range(plan.ny - 1, -1, -2):
        line = ''
        for i in range(0, plan.nx, 2):
            x, y = plan.x0 + i * STEP, plan.y0 + j * STEP
            ch = ' '
            if any(inside(w['rect'], x, y) and w.get('z', [-.5, 2])[0] <= 0 for w in plan.walls):
                ch = '#'
            elif any(inside(f['rect'], x, y) and abs(f.get('floor', 0)) < .5 for f in plan.furniture):
                ch = 'f'
            elif (i, j) in reached:
                ch = '.'
            elif any(inside(s[1], x, y) and s[2](x, y) < 1.0 for s in plan.surfaces):
                ch = 'x'
            line += ch
        rows.append(line.rstrip())
    del solids
    open(path, 'w').write('\n'.join(rows) + '\n')


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    c = json.load(open(argv[1]))
    map_path = argv[argv.index('--map') + 1] if '--map' in argv else None
    fails, warns = check(c, map_path)
    for w in warns:
        print('WARN', w)
    for f in fails:
        print('FAIL', f)
    print('%s %s revision %s: %d rooms, %d doors, %d walls, %d furniture; %d failures, %d warnings' % (
        'FAIL' if fails else 'PASS', c.get('id'), c.get('revision'), len(c.get('rooms', [])), len(c.get('doors', [])),
        len(c.get('walls', [])), len(c.get('furniture', [])), len(fails), len(warns)))
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
