"""Lensmannskontoret: skriver kontrakten etter Tools/townremodel/CONTRACT_SCHEMA.md (v1) fra plan.py og manifest.json.

python3 contract.py [revisjon]
Skriver sheriff.contract.json her og i ~/Assets/townremodel-20261118/sheriff/ (ved siden av FBX-ene og sheriff-materials.json).
Består kontrakten check_contract.py, kopieres den også til unreal/Signal47/Config/TownRemodel/sheriff.json (den spillet leser).
Alt står allerede i rammen B, så tallene går rett fra plan.py.
"""
import json
import subprocess
import sys
from pathlib import Path

import plan as P
import shell as S
import materials as MT

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[4]
ASSETS = Path.home() / 'Assets/townremodel-20261118/sheriff'
REV = sys.argv[1] if len(sys.argv) > 1 else 'r2'
PRE = 'M_TR_Sheriff_'
OUTSIDE = {'outside_east': 'outside:street', 'outside_west': 'outside:back', 'outside_north': 'outside:north', 'outside_south': 'outside:south'}
KIND = {'reception': 'public', 'records': 'staff', 'corridor': 'corridor', 'dispatch': 'staff', 'office': 'staff', 'wc': 'wc'}
START = {'E1': 'closed', 'E2': 'closed', 'E3': 'closed', 'D1': 'open', 'D3': 'open'}
NPC_ROOM = {'stoop_knock': 'platform:stoop_E1'}


def r4(v):
    return round(v + 0.0, 4)


def rect(r):
    return [r4(v) for v in r]


def build():
    man = json.loads((HERE / 'manifest.json').read_text())
    parts, glow = [], []
    for name, p in man['parts'].items():
        row = dict(name=name, role=p['role'], fbx=p['fbx'], lods=p['lods'], materials=p['materials'], triangles=p['triangles'],
                   lod_triangles=p['lod_triangles'], triangles_degenerate=p['triangles_degenerate'], bounds_local_m=p['bounds_local_m'], collision=p['collision'],
                   uv_layers=p['uv_layers'], ucx=p['ucx'])
        if p['pivot']:
            row['pivot_local'] = [r4(v) for v in p['pivot']]
        row['nanite'] = bool(p.get('nanite'))
        if p.get('vertex_dirt') and p.get('vertex_colors'):
            row['vertex_dirt'] = True
        row.update(p.get('flags') or {})
        parts.append(row)
        for s in p['materials']:
            g = MT.GLOW_GROUPS.get(s[len(PRE):])
            if g:
                glow.append(dict(part=name, slot=s, group=g, max=MT.MATS[s[len(PRE):]]['strength']))
    rooms = [dict(id=k, name=P.ROOM_EN[k], kind=KIND[k], rect=rect(P.room_inner(k)), floor=0.0, ceiling=P.HUNG, dead_end=(k == 'wc')) for k in S.ALL_ROOMS]
    walls = [dict(id=f'w{i:02d}', rect=rect(r), z=[-0.5, 2.0]) for i, r in enumerate(P.wall_rects())]
    walls += [dict(id=f'portal_pier_{i}', rect=rect(r), z=[-0.5, 2.0]) for i, r in enumerate(P.portal_rects())]
    doors = []
    for d in P.DOORS:
        c = (d['c'], d['at']) if d['along'] == 'x' else (d['at'], d['c'])
        a, b = d['a'], d['b']
        ext = a.startswith('outside') or b.startswith('outside')
        inside, other = (b, a) if a.startswith('outside') else (a, b)
        if d['id'] == 'WC':
            inside, other = 'wc', 'office'
        opens = b if d['swing'] > 0 else a
        leaves = []
        for leaf in d['leaves']:
            h = P.hinge(d, leaf)
            leaves.append(dict(part='SM_TR_Sheriff_Door_' + leaf[0], hinge=[r4(h['hinge'][0]), r4(h['hinge'][1])], swing_deg=r4(h['open_yaw'] - h['closed_yaw']),
                               opens_to=OUTSIDE.get(opens, opens), width=leaf[1]))
        row = dict(id=d['id'], spec=d['id'], kind='exterior' if ext else 'interior', at=[r4(c[0]), r4(c[1])], axis=d['along'], width=d['w'], height=P.DOOR_H,
                   floor=0.0, rooms=[inside, OUTSIDE.get(other, other)], leaves=leaves, start=START.get(d['id'], 'closed'), door_type=d['kind'], threshold=P.THRESH)
        if d['id'] == 'E1':
            row['use'] = 'sheriffDoor'
        doors.append(row)
    side_n = {'south': (0, -1), 'north': (0, 1), 'east': (1, 0), 'west': (-1, 0)}
    windows = []
    for n, side, a, b, sill, head, room, barred, blind in P.WINDOWS:
        w = S.WALLS[side]
        c = ((a + b) / 2, w['at']) if w['along'] == 'x' else (w['at'], (a + b) / 2)
        nx, ny = side_n[side]
        peek = side == 'east'
        row = dict(id=n, at=[r4(c[0]), r4(c[1])], axis=w['along'], width=r4(b - a), sill=sill, head=head,
                   rooms=[room, OUTSIDE['outside_' + side]], barred=bool(barred), peek=peek, blind=blind)
        if peek:
            row['peek_stand'] = [r4(c[0] + nx * 1.30), r4(c[1] + ny * 1.30)]
        windows.append(row)
    g = P.HATCH
    hw = S.WALLS[g['wall']]
    windows.append(dict(id='hatch', at=[r4((g['lo'] + g['hi']) / 2), r4(hw['at'])], axis='x', width=r4(g['hi'] - g['lo']), sill=g['sill'], head=g['head'],
                        rooms=['dispatch', 'corridor'], barred=False, peek=False, note='sliding glass hatch between dispatch and the break corner; sight only'))
    furniture = []
    for f in P.FURNITURE:
        if not f['solid']:
            continue
        row = dict(id=f['name'], rect=rect(f['rect']), z=[f['z0'], f['h']], floor=0.0, tall=bool(f['sight']), room=f['room'])
        if f.get('seat'):
            row['seat'] = True
        furniture.append(row)
    use = [dict(id=s['id'], room=s['room'], stand=[r4(s['at'][0]), r4(s['at'][1])], look=[r4(v) for v in s['target']], note=s['note']) for s in P.SPOTS]
    npc = [dict(id=s['id'], room=NPC_ROOM.get(s['id'], OUTSIDE.get(s['room'], s['room'])), pose=s['pose'], at=[r4(s['at'][0]), r4(s['at'][1])], face=[r4(s['face'][0]), r4(s['face'][1])], seat_z=s['seat_z'], note=s['note'])
           for s in P.NPCS]
    lights = []
    for l in P.LIGHTS:
        x, y, z = S.light_at(l)
        k = l['kind']
        typ = {'troffer': 'rect', 'gooseneck': 'spot', 'uplight': 'spot'}.get(k, 'point')
        room = OUTSIDE.get(l['room'], l['room'])
        row = dict(id=l['id'], room=room, at=[r4(x), r4(y), r4(z - (.02 if k == 'troffer' else 0))], type=typ, color=list(l['color']), lumens=l['lumen'],
                   reach={'troffer': 7.0, 'desk': 3.0, 'gooseneck': 6.0, 'globe': 4.0}.get(k, 8.0), shadow=k in ('troffer', 'bulkhead', 'canopy', 'globe'),
                   glow_slot=PRE + S.glow_slot(l), fixture=k)
        row['on'] = 'night' if k in ('bulkhead', 'canopy', 'uplight') else 'sign' if k == 'gooseneck' else 'always' if l['id'] in P.NIGHT_ON else 'open'
        row['night'] = l['id'] in P.NIGHT_ON
        row['kelvin'] = 4100 if k == 'troffer' else 2700
        if k == 'troffer':
            row['shadow_rank'] = 0 if l['id'].endswith('_1') else 1
            row['at'][2] = r4(z - .10)      # lyset henger en håndsbredd under linsa
        if k == 'desk':
            row['at'][2] = r4(z - .095)     # 5 cm under skjermens nedre kant
        if l['id'] == 'troffer_corridor_3':
            row['flicker'] = 'tube'
        if typ == 'rect':
            row['aim'] = [r4(x), r4(y), 0.0]
            row['size'] = [.50, 1.10]
            row['source'] = [.50, 1.10]
        if typ == 'spot':
            row['cone'] = [35, 62] if k == 'gooseneck' else [18, 35]
            row['aim'] = [0.0, r4(y), 3.2] if k == 'gooseneck' else [1.1, r4(y), 3.5]
        lights.append(row)
    hides = [dict(id=h['id'], room=h['room'], at=[r4(h['at'][0]), r4(h['at'][1])], kind=h['kind'], cover=h['cover'], crouch=h['crouch'], note=h['note']) for h in P.HIDES]
    platforms = [dict(id='stoop_' + k, kind='stoop', rect=rect(r), z=0.0) for k, r in P.STOOPS.items()]
    links = [dict(id='g_E1', door='E1', kind='steps', top=rect(P.STOOPS['E1']), dir='+x', width=2.4),
             dict(id='g_E2', door='E2', kind='steps', top=rect(P.STOOPS['E2']), dir='-x', width=1.6),
             dict(id='g_E3', door='E3', kind='steps', top=rect(P.STOOPS['E3']), dir='+y', width=1.6)]
    sg = P.SIGN
    nb, wm = P.FURN['notice_board'], P.FURN['wall_map']
    anchors = [
        dict(id='sign_sheriff', kind='sign', at=[.045, sg['y'], sg['z']], normal=[1, 0], size=[3.2, sg['height']], text=sg['text'],
             note='extruded letters in the shell (slot SignPaint); sub line CALICHE SUBSTATION at z 2.78; lit by three goosenecks (on: sign)'),
        dict(id='sign_star', kind='sign', at=[.045, sg['star'][0], sg['star'][1]], normal=[1, 0], size=[2 * sg['star'][2] * 1.22, 2 * sg['star'][2] * 1.22], note='five-point star in a ring, slot StarGold'),
        dict(id='map', kind='board', at=[r4(wm['rect'][1] - .022), r4((wm['rect'][2] + wm['rect'][3]) / 2), r4((wm['z0'] + wm['h']) / 2)], normal=[-1, 0], size=[1.5, 1.1],
             note='county wall map with pins (slot CountyMap) on the east wall of the deputy\'s office'),
        dict(id='notice_board', kind='board', at=[r4((nb['rect'][0] + nb['rect'][1]) / 2), r4(nb['rect'][2] + .018), r4((nb['z0'] + .04 + nb['h'] - .14) / 2)], normal=[0, -1],
             size=[r4(nb['rect'][1] - nb['rect'][0] - .08), r4(nb['h'] - .14 - nb['z0'] - .04)], note='cork face of the notice/wanted board over the lobby bench (slots Cork, Wanted)'),
        dict(id='reyes_file', kind='board', at=[-12.88, 4.89, .70], normal=[1, 0], size=[.30, .40],
             note='Reyes\' case folder standing half out of the open drawer (file island A, second cabinet from the north, second drawer from the floor); use spot reyes_file'),
        dict(id='buzzer', kind='buzzer', at=[r4(P.PORTAL['depth'] + .012), r4(P.PORTAL['y0'] + .19), 1.35], normal=[1, 0], size=[.10, .14], note='night bell on the south portal pier'),
        dict(id='phone_dispatch', kind='phone', at=[-3.18, -8.02, .86], normal=[0, 1], size=[.2, .2], note='key telephone on the dispatch desk'),
        dict(id='phone_desk', kind='phone', at=[-11.36, -5.73, .86], normal=[0, 1], size=[.2, .2], note='telephone on the deputy\'s desk'),
        dict(id='phone_counter', kind='phone', at=[-2.88, 5.2, .84], normal=[-1, 0], size=[.2, .2], note='telephone on the work top behind the counter'),
    ]
    routes = [
        dict(id='escape_front', kind='escape', path=['corridor', 'D1', 'reception', 'E1']),
        dict(id='escape_back', kind='escape', path=['reception', 'D1', 'corridor', 'E2']),
        dict(id='escape_north', kind='escape', path=['reception', 'D5', 'records', 'E3']),
        dict(id='escape_office_back', kind='escape', path=['office', 'D4', 'corridor', 'E2']),
        dict(id='escape_dispatch_north', kind='escape', path=['dispatch', 'D3', 'corridor', 'D2', 'records', 'E3']),
        dict(id='loop_north', kind='loop', path=P.LOOP_NORTH, note='the spec\'s west loop (mirrored to the north side)'),
        dict(id='loop_south', kind='loop', path=P.LOOP_SOUTH, note='the spec\'s east loop (mirrored to the south side)'),
        dict(id='loop_eight', kind='loop', path=['corridor', 'D1', 'reception', 'D5', 'records', 'D2', 'corridor', 'D4', 'office', 'D6', 'dispatch', 'D3', 'corridor'],
             note='both loops as a figure of eight through the corridor'),
    ]
    c = dict(
        version=1, id='sheriff', title="Sheriff's substation", revision=REV, closed_entry=P.CLOSED_ENTRY, uv0_units='m',
        fx=[dict(id='moths_e1', kind='moths', light='lamp_e1'), dict(id='moths_e2', kind='moths', light='lamp_e2'), dict(id='moths_e3', kind='moths', light='lamp_e3'),
            dict(id='coffee_steam', kind='steam', at=[-1.30, 1.10, 1.18], room='corridor', note='over the percolator in the break corner (use spot coffee)'),
            dict(id='dispatch_haze', kind='haze', at=[-1.48, -7.65, .84], room='dispatch', note='the ashtray on the dispatch desk'),
            dict(id='ac_drip', kind='drip', at=[-6.90, -8.97, 2.24], extent=[.05, .05, 2.24], note='condensate under the wall AC on the south wall (stain sheet below it)'),
            dict(id='teletype_paper', kind='paper', part='SM_TR_Sheriff_Paper', at=[-.62, -7.66, .975], room='dispatch', note='paper tail of the teletype, pivot at the platen')],
        ground_props=[dict(id=gid, part=name, at=[r4(at[0]), r4(at[1])], yaw_deg=yaw, rect=rect(rc)) for name, b_, gid, at, yaw, rc, tx in S.build_ground()],
        frame=dict(root_world_three_m=[7984, 7.192696, 2106], front=1, spec_to_local='bx=-Ys/100; by=7.4-Xs/100 (mirrored)'),
        footprint=[P.X0, P.X1, P.Y0, P.Y1], height=P.PARAPET, hours=list(P.HOURS), skirt_bottom=-2.0,
        parts=parts, materials_file='sheriff-materials.json', glow=glow,
        rooms=rooms, platforms=platforms, walls=walls, doors=doors, windows=windows, stairs=[], furniture=furniture,
        use_spots=use, npc_spots=npc, lights=lights, hides=hides, routes=routes, ground_links=links, anchors=anchors,
        exterior=dict(lot=[-19.5, 4.0, -10.6, 9.4], parking=[dict(at=[3.7, -.5], along='y')], street_view=[13.0, 0.0], yard_view=[-19.5, -.6]),
        views=[dict(name='sheriff-street', at=[17.0, -1.5, 1.65], look=[0.0, -.4, 2.1]),
               dict(name='sheriff-lobby', at=[-.75, 4.4, 1.65], look=[-6.0, 4.3, 1.0]),
               dict(name='sheriff-dispatch-console', at=[-2.75, -6.15, 1.45], look=[-2.5, -8.2, .98]),
               dict(name='sheriff-office-desk', at=[-12.0, -3.05, 1.65], look=[-12.0, -7.6, .9]),
               dict(name='sheriff-records-aisle', at=[-14.6, 1.9, 1.65], look=[-14.6, 6.8, 1.1]),
               dict(name='sheriff-corridor', at=[-.9, -.3, 1.65], look=[-15.0, -.6, 1.2])],
        inner_loops=[
            dict(id='loop_island_a', room='records', around=['island_a'], min_width=1.4, waypoints=[[-14.6, 2.3], [-14.6, 6.3], [-12.4, 6.3], [-12.4, 2.3]],
                 note='round file island A: 1.40 m on every side'),
            dict(id='loop_island_b', room='records', around=['island_b'], min_width=1.4, waypoints=[[-11.3, 2.2], [-11.3, 5.9], [-9.1, 5.9], [-9.1, 2.2]],
                 note='round file island B: 1.40 m or more on every side'),
            dict(id='loop_storage_screen', room='office', around=['storage_screen'], min_width=0.9, waypoints=[[-13.3, -3.2], [-14.75, -3.2], [-14.75, -6.05], [-13.3, -6.05]],
                 note='round the storage screen: 1.03 m north, 0.93 m south of it (a 1.9 m screen in a 3.85 m bay; 1.40 m on both sides would leave a 1.05 m screen that hides nobody)'),
            dict(id='loop_counter_gate', room='reception', around=['counter'], min_width=1.4, waypoints=[[-1.6, 4.4], [-3.0, 2.5], [-4.6, 4.4]],
                 note='public side to staff side only through the swing gate (1.40 m gap, leaves stand open)'),
        ],
        outer_loops=[dict(id='loop_outside', min_width=2.0, doors=['E1', 'E3', 'E2'], note='2.00 m clear all round the building: street, north passage, back yard, south passage')],
        night=dict(lights_on=list(P.NIGHT_ON), glow_always=['GlowCorridorBad', 'DeskLampNight', 'DeskLampRecords', 'MeterGlow', 'PilotGlow', 'PilotGreen', 'LineLamp'],
                   note='Closed 18-08, nobody in (the deputy sleeps at home): E1 and E2 are locked from outside, the way in is E3 (closed_entry, worn latch on the records door). Two night light groups inside: one corridor troffer, and the reading lamp in records by Reyes\' files; plus the dispatch desk lamp and radio instruments. Outside: porch lamps, sign lamps and an uplight on the flag.'),
        ceilings=dict(hung=P.HUNG, roof_underside=P.CEIL, note='Spec: underside of roof 3.20 (the slab is there). The rooms have a hung T-bar ceiling at 2.85 under it; rooms.ceiling is 2.85.'),
        notes=[
            'Built directly in frame B. Spec axes mirrored along the street as CONTRACT_SCHEMA 1 decides: spec X=0 is the north end, E3 is on the north wall, E1 at by 4.4.',
            'Rooms, doors and heights are the spec numbers: five rooms + WC on the spec axes, outer walls 0.30 inside the footprint, inner walls 0.15 on the axes, doors 1.20 x 2.20 clear (E1 1.50 as an equal pair 0.75 + 0.75, WC 0.90).',
            'office is L-shaped round the WC: its rect is the bounding rect and overlaps the wc room; the WC walls are in walls.',
            'NO holding cell, basement or armoury: the spec forbids them. The lead\'s order asked for a cell; instead the corridor has a bolted hold bench with a cuff rail, and the deputy\'s office has a locked gun cabinet (a cabinet, not a room). Interview/break room and storage are zones of the 4 m wide corridor (break corner at the street end, lockers, supply cabinet and store shelf), not extra rooms.',
            'The entrance is recessed: two stucco piers (in walls as portal_pier_0/1) and a flat canopy stand on the E1 stoop outside the footprint (x 0..1.30).',
            'The hatch is a sliding glass window between dispatch and the corridor break corner (the spec puts the corridor between dispatch and reception). Glass and the low counter are sight only, not hides.',
            'The swing gate in the counter is modelled as two half leaves standing open toward the public side; it is decor (no collider), the 1.40 m gap is always passable.',
            'Hides: records west aisle (behind island A), behind the office storage screen (hidden from the whole D4 and D6 openings), WC (dead end) are full hides; under the report desk in dispatch (its chair stands 0.8 m out, nothing has to be moved) and behind the counter are crouch hides. The dispatch desk knee hole is NOT a hide (the dispatcher\'s chair and footswitch are there).',
            'Ceiling: the rooms have a hung T-bar ceiling at 2.85 m (rooms.ceiling); the spec\'s 3.20 is the underside of the roof slab above it (see ceilings).',
            'ground_props (role ground, terrain-seated): a trash drum behind the building and a SHERIFF VEHICLES ONLY sign post by the facade. No apron slab, wheel stops or fence: the parking in front is the existing one and a fence would cut the 2.00 m walk round the building. Gas meter, service mast, hose bib are on the walls (shell).',
            'Outside npc_spots: stoop_knock (on the E1 stoop), stoop_step, car (driver door of the patrol car), patrol (the parking bay, exterior.parking). Extra inside: notice_stand, hatch_stand and teletype_stand (dispatcher walk-to), counter_stand. reyes_file is its own use spot and anchor, apart from the generic files.',
            'LOOK LIFT (MODELLER_NOTES 18 Nov): uv0_units m; slots merged to at most 10 per solid part (Shell 5): one-colour faces sample a swatch atlas (T_Sheriff_Swatch 8 x 8) through the NEW slots Plastic, MetalSwatch, EquipGrey and through Upholstery (UV = swatch cell, not metres); printed art is one atlas (T_Sheriff_Papers 3 x 2) on slot Prints. Glass and WireGlass faces are all in SM_TR_Sheriff_Glass, decal sheets (StainDecal, Scuff, CeilingStain, Traffic, StuccoJoint) in SM_TR_Sheriff_Dirt, windows/grilles/sign/roof gear in SM_TR_Sheriff_Exterior, linings and trim in SM_TR_Sheriff_Structure_Trim, the dispatch desk with console in Interior_Dispatch_Hero, the teletype paper tail in SM_TR_Sheriff_Paper.',
            'NOT KNOWN TO THE CHECKER YET, written anyway: parts[].nanite, parts[].vertex_dirt, parts[].dirt / look_role (the Dirt part has role fixtures because role dirt is refused), parts[].hero, fx[], uv0_units, lights[].kelvin / shadow_rank / source / cone / flicker.',
            'Dirt vertex colour (float, linear, FBX vertex colour) on Shell, Structure, Structure_Trim, Interior parts and ground props: R ground splash outside (z 0..1.2), G floor wear inside (z 0..0.35), B sun fade (street facade and roof 1, sides 0.5). A (relief mask) is 0 everywhere: there are no bevels or inset edge loops yet, so displacement must stay off for this building until round 3.',
            'GlowCorridorBad is the third corridor troffer: the night light AND the failing tube (lights[].flicker tube).',
            'Decor only (no collider): gate, notice board, leaflet rack, key board, duty board, status board, hatch shelf, wall map, WC basin, clocks, pictures, blinds, door mats, waste bins, cones and bucket by the store shelf.',
            'height is the parapet (4.00). The radio antenna on the roof is thin decor and reaches z 9.85.',
            'Door start states: E1/E2/E3 closed (E2 and E3 have panic bars and work both ways), D1 and D3 stand open by day, the rest closed. No door is locked.',
        ],
    )
    return c


if __name__ == '__main__':
    c = build()
    text = json.dumps(c, indent=1, ensure_ascii=False) + '\n'
    (HERE / 'sheriff.contract.json').write_text(text)
    ASSETS.mkdir(parents=True, exist_ok=True)
    (ASSETS / 'sheriff.contract.json').write_text(text)
    cc = Path('/home/tom/SIGNAL-47/unreal/Signal47/Tools/townremodel/check_contract.py')      # hovedkopien har reglene for closed_entry og ground_props
    if not cc.exists():
        cc = HERE.parent / 'check_contract.py'
    r = subprocess.run([sys.executable, str(cc), str(HERE / 'sheriff.contract.json'), '--map', str(HERE / 'plan-map.txt')], capture_output=True, text=True)
    print(r.stdout.strip()[-3000:])
    cfg = REPO / 'unreal/Signal47/Config/TownRemodel'
    if r.returncode == 0:
        cfg.mkdir(parents=True, exist_ok=True)
        (cfg / 'sheriff.json').write_text(text)
    print(f'skrev sheriff.contract.json {REV} ({len(c["parts"])} deler, {len(c["walls"])} vegger, {len(c["doors"])} dører); '
          + ('kopiert til Config/TownRemodel/sheriff.json' if r.returncode == 0 else 'IKKE kopiert til Config (kontrakten feiler)'))
    sys.exit(r.returncode)
