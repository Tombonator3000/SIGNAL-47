#!/usr/bin/env python3
"""TOWN-REMODEL-20261118: et helt eksempel på en byggkontrakt (lensmannskontoret etter BYGGESPESIFIKASJON.md, gråboksmøbler).

Bare et eksempel og prøvedata for check_contract.py og S47TownRemodel: ingen modell hører til, og spillet leser den ikke
(spillet leser Config/TownRemodel/<id>.json). Speilet langs gata slik CONTRACT_SCHEMA.md del 1 har avgjort:
bx = -Ys/100, by = 7.4 - Xs/100.   python3 make_sheriff_example.py  -> sheriff_example.json
"""
import json
from pathlib import Path

T_OUT, T_IN = 0.30, 0.15
doors = [
    dict(id='E1', spec='E1', kind='exterior', at=[0, 4.4], axis='y', width=1.5, height=2.2, floor=0.0, rooms=['reception', 'outside:street'],
         leaves=[dict(part='SM_TR_Sheriff_Door_E1', hinge=[-0.15, 5.15], swing_deg=-95, opens_to='reception')], start='open', use='sheriffDoor'),
    dict(id='D1', spec='D1', kind='interior', at=[-4, 1.4], axis='x', width=1.2, height=2.2, floor=0.0, rooms=['reception', 'corridor'], leaves=[], start='open'),
    dict(id='D2', spec='D2', kind='interior', at=[-12, 1.4], axis='x', width=1.2, height=2.2, floor=0.0, rooms=['records', 'corridor'], leaves=[], start='open'),
    dict(id='D3', spec='D3', kind='interior', at=[-4, -2.6], axis='x', width=1.2, height=2.2, floor=0.0, rooms=['dispatch', 'corridor'], leaves=[], start='open'),
    dict(id='D4', spec='D4', kind='interior', at=[-12, -2.6], axis='x', width=1.2, height=2.2, floor=0.0, rooms=['office', 'corridor'], leaves=[], start='open'),
    dict(id='D5', spec='D5', kind='interior', at=[-8, 4.4], axis='y', width=1.2, height=2.2, floor=0.0, rooms=['reception', 'records'], leaves=[], start='open'),
    dict(id='D6', spec='D6', kind='interior', at=[-8, -5.6], axis='y', width=1.2, height=2.2, floor=0.0, rooms=['dispatch', 'office'], leaves=[], start='open'),
    dict(id='E2', spec='E2', kind='exterior', at=[-16, -0.6], axis='y', width=1.2, height=2.2, floor=0.0, rooms=['corridor', 'outside:back'], leaves=[], start='open'),
    dict(id='E3', spec='E3', kind='exterior', at=[-12, 7.4], axis='x', width=1.2, height=2.2, floor=0.0, rooms=['records', 'outside:north'], leaves=[], start='open'),
    dict(id='DW', spec='WC', kind='interior', at=[-14, -7.6], axis='y', width=0.9, height=2.1, floor=0.0, rooms=['wc', 'office'], leaves=[], start='closed'),
]
walls = []


def line(name, axis, c0, c1, a, b, z=(-0.5, 2.0)):
    """En vegg langs axis fra a til b, tykkelsen c0..c1 på tvers, delt ved dørene som står i den."""
    gaps = sorted((d['at'][0 if axis == 'x' else 1], d['width']) for d in doors
                  if d['axis'] == axis and c0 - .01 <= d['at'][1 if axis == 'x' else 0] <= c1 + .01
                  and a < d['at'][0 if axis == 'x' else 1] < b)
    at, k = a, 0
    for mid, w in gaps + [(None, 0)]:
        end = b if mid is None else mid - w / 2
        if end - at > 0.01:
            rect = [at, end, c0, c1] if axis == 'x' else [c0, c1, at, end]
            walls.append(dict(id='%s_%d' % (name, k), rect=[round(v, 3) for v in rect], z=list(z)))
            k += 1
        if mid is not None:
            at = mid + w / 2


line('front', 'y', -T_OUT, 0, -8.6, 7.4)
line('back', 'y', -16, -16 + T_OUT, -8.6, 7.4)
line('north', 'x', 7.4 - T_OUT, 7.4, -16, 0)
line('south', 'x', -8.6, -8.6 + T_OUT, -16, 0)
line('corr_n', 'x', 1.4 - T_IN / 2, 1.4 + T_IN / 2, -15.7, -0.3)
line('corr_s', 'x', -2.6 - T_IN / 2, -2.6 + T_IN / 2, -15.7, -0.3)
line('rec', 'y', -8 - T_IN / 2, -8 + T_IN / 2, 1.475, 7.1)
line('off', 'y', -8 - T_IN / 2, -8 + T_IN / 2, -8.3, -2.675)
line('wc_e', 'y', -14 - T_IN / 2, -14 + T_IN / 2, -8.3, -6.6)
line('wc_n', 'x', -6.6 - T_IN / 2, -6.6 + T_IN / 2, -15.7, -14.075)

rooms = [
    dict(id='reception', name='Reception', kind='public', rect=[-7.925, -0.3, 1.475, 7.1], floor=0.0, ceiling=3.2, dead_end=False),
    dict(id='records', name='Records', kind='staff', rect=[-15.7, -8.075, 1.475, 7.1], floor=0.0, ceiling=3.2, dead_end=False),
    dict(id='corridor', name='Corridor', kind='corridor', rect=[-15.7, -0.3, -2.525, 1.325], floor=0.0, ceiling=3.2, dead_end=False),
    dict(id='dispatch', name='Dispatch', kind='staff', rect=[-7.925, -0.3, -8.3, -2.675], floor=0.0, ceiling=3.2, dead_end=False),
    dict(id='office', name="Sheriff's office", kind='staff', rect=[-15.7, -8.075, -8.3, -2.675], floor=0.0, ceiling=3.2, dead_end=False),
    dict(id='wc', name='WC', kind='wc', rect=[-15.7, -14.075, -8.3, -6.675], floor=0.0, ceiling=3.2, dead_end=True),
]
furniture = [
    dict(id='front_counter', rect=[-4.6, -3.9, 3.4, 6.6], z=[0, 1.1], floor=0.0, tall=False),
    dict(id='bench', rect=[-2.6, -0.5, 6.5, 7.0], z=[0, 0.45], floor=0.0, tall=False),
    dict(id='cab_a', rect=[-13.9, -13.2, 3.2, 5.8], z=[0, 2.0], floor=0.0, tall=True),
    dict(id='cab_b', rect=[-11.0, -10.3, 2.9, 5.2], z=[0, 2.0], floor=0.0, tall=True),
    dict(id='dispatch_desk', rect=[-3.4, -1.2, -7.9, -7.1], z=[0, 0.78], floor=0.0, tall=False),
    dict(id='dispatch_chair', rect=[-2.6, -2.1, -7.0, -6.5], z=[0, 0.9], floor=0.0, tall=False, seat=True),
    dict(id='sheriff_desk', rect=[-12.6, -10.6, -5.9, -5.0], z=[0, 0.78], floor=0.0, tall=False),
    dict(id='sheriff_chair', rect=[-11.85, -11.35, -6.6, -6.1], z=[0, 0.9], floor=0.0, tall=False, seat=True),
    dict(id='storage_screen', rect=[-13.6, -13.4, -5.4, -3.6], z=[0, 2.0], floor=0.0, tall=True),
    dict(id='coffee_table', rect=[-15.6, -15.0, -5.4, -4.6], z=[0, 0.9], floor=0.0, tall=False),
]
contract = dict(
    version=1, id='sheriff', title="Sheriff's substation", revision='example',
    frame=dict(root_world_three_m=[7984, 7.192696, 2106], front=1, spec_to_local='bx=-Ys/100; by=7.4-Xs/100 (mirrored)'),
    footprint=[-16, 0, -8.6, 7.4], height=4.0, skirt_bottom=-2.0,
    parts=[
        dict(name='SM_TR_Sheriff_Shell', role='shell', fbx='SM_TR_Sheriff_Shell.fbx', lods=['SM_TR_Sheriff_Shell_LOD1.fbx', 'SM_TR_Sheriff_Shell_LOD2.fbx'],
             materials=['M_TR_Sheriff_Stucco'], triangles=0, triangles_degenerate=0, bounds_local_m=[[-16, -8.6, -2], [0.4, 7.4, 4]], collision='complex'),
        dict(name='SM_TR_Sheriff_Structure', role='structure', fbx='SM_TR_Sheriff_Structure.fbx', lods=['SM_TR_Sheriff_Structure_LOD1.fbx', 'SM_TR_Sheriff_Structure_LOD2.fbx'],
             materials=['M_TR_Sheriff_Plaster'], triangles=0, triangles_degenerate=0, bounds_local_m=[[-16, -8.6, -0.2], [0, 7.4, 3.4]], collision='complex'),
        dict(name='SM_TR_Sheriff_Fixtures', role='fixtures', fbx='SM_TR_Sheriff_Fixtures.fbx', lods=[], materials=['M_TR_Sheriff_LampGlow'],
             triangles=0, triangles_degenerate=0, bounds_local_m=[[-15, -8, 2.8], [0.6, 7, 3.6]], collision='none'),
        dict(name='SM_TR_Sheriff_Door_E1', role='door', fbx='SM_TR_Sheriff_Door_E1.fbx', lods=[], materials=['M_TR_Sheriff_Oak'],
             triangles=0, triangles_degenerate=0, bounds_local_m=[[-0.03, -1.5, 0], [0.03, 0, 2.2]], collision='complex'),
    ],
    materials_file='sheriff-materials.json',
    glow=[dict(part='SM_TR_Sheriff_Fixtures', slot='M_TR_Sheriff_LampGlow', group='room:reception', max=4.0)],
    rooms=rooms, platforms=[dict(id='stoop_E1', kind='stoop', rect=[0, 1.6, 3.2, 5.6], z=0.0)],
    walls=walls, doors=doors,
    windows=[dict(id='W_reception', at=[0, 1.9], axis='y', width=1.4, sill=0.9, head=2.1, rooms=['reception', 'outside:street'], barred=True, peek=True, peek_stand=[0.9, 1.9]),
             dict(id='W_dispatch', at=[0, -5.6], axis='y', width=1.4, sill=0.9, head=2.1, rooms=['dispatch', 'outside:street'], barred=True, peek=True, peek_stand=[0.9, -5.6])],
    stairs=[], furniture=furniture,
    use_spots=[
        dict(id='front_counter', room='reception', stand=[-3.3, 5.0], look=[-4.25, 5.0, 1.1]),
        dict(id='sheriff_desk', room='office', stand=[-11.6, -4.4], look=[-11.6, -5.4, 0.8]),
        dict(id='dispatch_radio', room='dispatch', stand=[-2.3, -6.3], look=[-2.3, -7.5, 0.9]),
        dict(id='map_board', room='office', stand=[-9.0, -4.0], look=[-8.1, -4.0, 1.6]),
        dict(id='files', room='records', stand=[-12.6, 4.4], look=[-13.5, 4.4, 1.2]),
        dict(id='coffee', room='office', stand=[-14.5, -5.0], look=[-15.3, -5.0, 1.0]),
    ],
    npc_spots=[
        dict(id='desk_seat', room='office', pose='sit', at=[-11.6, -6.35], face=[-11.6, -4.0], seat_z=0.47),
        dict(id='dispatch_seat', room='dispatch', pose='sit', at=[-2.35, -6.75], face=[-2.35, -8.0], seat_z=0.47),
        dict(id='board_stand', room='office', pose='stand', at=[-9.0, -4.0], face=[-8.0, -4.0]),
        dict(id='coffee_stand', room='office', pose='stand', at=[-14.5, -5.0], face=[-15.6, -5.0]),
        dict(id='files_stand', room='records', pose='stand', at=[-12.6, 4.4], face=[-13.6, 4.4]),
        dict(id='window_stand', room='reception', pose='stand', at=[-0.9, 1.95], face=[1.0, 1.95]),
        dict(id='door_in', room='reception', pose='stand', at=[-1.2, 4.4], face=[1.0, 4.4]),
    ],
    lights=[dict(id=r['id'] + '_lamp', room=r['id'], at=[(r['rect'][0] + r['rect'][1]) / 2, (r['rect'][2] + r['rect'][3]) / 2, 2.9], type='point',
                 color=[1.0, 0.84, 0.63], lumens=650 if r['id'] != 'wc' else 200, reach=8.0, shadow=r['id'] in ('reception', 'office'), on='always')
            for r in rooms] + [dict(id='porch', room='outside:street', at=[0.5, 4.4, 2.6], type='point', color=[1.0, 0.8, 0.55], lumens=300, reach=6.0, shadow=False, on='night')],
    hides=[dict(id='h_records', room='records', at=[-14.6, 4.5], kind='behind', cover=['cab_a']),
           dict(id='h_office', room='office', at=[-14.4, -3.6], kind='behind', cover=['storage_screen'])],
    routes=[
        dict(id='escape_back', kind='escape', path=['reception', 'D1', 'corridor', 'E2']),
        dict(id='escape_north', kind='escape', path=['reception', 'D5', 'records', 'E3']),
        dict(id='loop_west', kind='loop', path=['corridor', 'D1', 'reception', 'D5', 'records', 'D2', 'corridor']),
        dict(id='loop_east', kind='loop', path=['corridor', 'D3', 'dispatch', 'D6', 'office', 'D4', 'corridor']),
    ],
    ground_links=[
        dict(id='g_E1', door='E1', kind='steps', top=[0, 1.6, 3.2, 5.6], dir='+x', width=2.4),
        dict(id='g_E2', door='E2', kind='steps', top=[-16.9, -16, -1.4, 0.2], dir='-x', width=1.6),
        dict(id='g_E3', door='E3', kind='steps', top=[-12.8, -11.2, 7.4, 8.3], dir='+y', width=1.6),
    ],
    anchors=[dict(id='sign_sheriff', kind='sign', at=[0.05, 0.0, 3.3], normal=[1, 0], size=[4.0, 0.6], text='SHERIFF'),
             dict(id='map', kind='board', at=[-8.1, -4.0, 1.6], normal=[-1, 0], size=[1.6, 1.1]),
             dict(id='notice_board', kind='board', at=[-4.0, 7.05, 1.5], normal=[0, -1], size=[1.2, 0.9])],
    exterior=dict(lot=[-19, 4, -8.6, 7.4], parking=[dict(at=[3.7, -0.5], along='y')], street_view=[13, 0], yard_view=[-19, -0.6]),
    views=[dict(name='office-from-door', at=[-12, -3.2, 1.6], look=[-11.6, -6.3, 1.0])],
    notes=['Example only: grey-box furniture, no model. Mirrored along the street (CONTRACT_SCHEMA 1).'],
)
out = Path(__file__).resolve().parent / 'sheriff_example.json'
out.write_text(json.dumps(contract, indent=1) + '\n')
print(out, len(walls), 'walls')
