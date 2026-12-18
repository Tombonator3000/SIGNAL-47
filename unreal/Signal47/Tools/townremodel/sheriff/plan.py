"""Lensmannskontoret i Caliche (sheriff/dispatch): plangrunnlaget i tall (Docs/Design/World/SheriffDispatch/BYGGESPESIFIKASJON.md).

Ren Python uten bpy. Alt står rett i rammen B fra CONTRACT_SCHEMA.md: meter, x mot øst (gatefasaden er planet x = 0, bygget
ligger på x < 0), y mot nord, z opp fra ferdig gulv. Spesifikasjonens cm-akser (Xs langs gata, Ys bakover) er SPEILET langs gata:
bx = -Ys/100, by = 7.4 - Xs/100, så E1 står på dagens dør (by 4.4) og spesifikasjonens X = 0 er nordenden.

python3 plan.py            skriver ut og kontrollerer reglene
python3 contract.py r1     skriver sheriff.contract.json (trenger manifest.json fra build.py)
"""
import math
import sys
from collections import deque
from pathlib import Path

HERE = Path(__file__).resolve().parent
X0, X1, Y0, Y1 = -16.0, 0.0, -8.6, 7.4      # fotavtrykk (ytterflater)
OUTER, INNER = .30, .15                      # yttervegg ligger innenfor fotavtrykket; innervegg står midt på romgrensa
CEIL = 3.20                                  # underside tak (dekke), spesifikasjonen
HUNG = 2.85                                  # nedhengt himling (T-profil, 0,6 x 1,2 m plater)
ROOF_TOP = 3.45
PARAPET = 4.00
GROUND = -.02
DOOR_W, DOOR_H, MAIN_W, WC_W = 1.20, 2.20, 1.50, .90
JAMB = .05
THRESH = .012
WALK, MINW = 1.40, .90
OUTSIDE = 2.00


def spec(xs, ys):
    """Spesifikasjonens cm -> B (speilet langs gata)."""
    return (-ys / 100.0, 7.4 - xs / 100.0)


# Romgrenser = veggakser (x0, x1, y0, y1) i B. Spesifikasjonens tabell, speilet.
ROOMS = {
    'reception': (-8, 0, 1.4, 7.4),      # Xs 0-600, Ys 0-800
    'records': (-16, -8, 1.4, 7.4),      # Xs 0-600, Ys 800-1600
    'corridor': (-16, 0, -2.6, 1.4),     # Xs 600-1000, Ys 0-1600
    'dispatch': (-8, 0, -8.6, -2.6),     # Xs 1000-1600, Ys 0-800
    'office': (-16, -8, -8.6, -2.6),     # Xs 1000-1600, Ys 800-1600
}
WC = (-16, -14, -8.6, -6.6)              # Xs 1400-1600, Ys 1400-1600 (i kontoret)
ROOM_NO = {'reception': 'Resepsjon', 'records': 'Arkiv', 'corridor': 'Midtkorridor', 'dispatch': 'Dispatch', 'office': 'Sheriffkontor', 'wc': 'WC'}
ROOM_EN = {'reception': 'Reception', 'records': 'Records', 'corridor': 'Corridor', 'dispatch': 'Dispatch', 'office': "Deputy's office", 'wc': 'WC'}

# Dører. along 'x': veggen går langs x ved y = at; 'y': langs y ved x = at. c = dørsenter langs veggen.
# a = rommet på siden med lavest koordinat på tvers, b = høyest. swing +1/-1: bladet slår mot b/a.
# hinge 'a'/'b' = hengsel ved laveste/høyeste koordinat langs veggen.
# kind: entry (tredør med glass, to like blad), flush (innerdør i tre), exit (ståldør med panikkbeslag), wc.
DOORS = [
    dict(id='E1', a='reception', b='outside_east', along='y', at=X1 - OUTER / 2, c=4.4, w=MAIN_W, kind='entry', swing=-1,
         leaves=[('E1_L', .75, 'a'), ('E1_R', .75, 'b')]),
    dict(id='D1', a='corridor', b='reception', along='x', at=1.4, c=-4.0, w=DOOR_W, kind='flush', swing=+1, leaves=[('D1', 1.20, 'a')]),
    dict(id='D2', a='corridor', b='records', along='x', at=1.4, c=-12.0, w=DOOR_W, kind='flush', swing=+1, leaves=[('D2', 1.20, 'a')]),
    dict(id='D3', a='dispatch', b='corridor', along='x', at=-2.6, c=-4.0, w=DOOR_W, kind='flush', swing=-1, leaves=[('D3', 1.20, 'a')]),
    dict(id='D4', a='office', b='corridor', along='x', at=-2.6, c=-12.0, w=DOOR_W, kind='flush', swing=-1, leaves=[('D4', 1.20, 'b')]),
    dict(id='D5', a='records', b='reception', along='y', at=-8.0, c=4.4, w=DOOR_W, kind='flush', swing=+1, leaves=[('D5', 1.20, 'b')]),
    dict(id='D6', a='office', b='dispatch', along='y', at=-8.0, c=-5.6, w=DOOR_W, kind='flush', swing=-1, leaves=[('D6', 1.20, 'a')]),
    dict(id='E2', a='outside_west', b='corridor', along='y', at=X0 + OUTER / 2, c=-.6, w=DOOR_W, kind='exit', swing=-1, leaves=[('E2', 1.20, 'a')]),
    dict(id='E3', a='records', b='outside_north', along='x', at=Y1 - OUTER / 2, c=-12.0, w=DOOR_W, kind='exit', swing=+1, leaves=[('E3', 1.20, 'a')]),
    dict(id='WC', a='wc', b='office', along='y', at=-14.0, c=-7.6, w=WC_W, kind='wc', swing=+1, leaves=[('WC', .90, 'a')]),
]
DOOR = {d['id']: d for d in DOORS}
EXITS = ['E1', 'E2', 'E3']
for _d in DOORS:
    _d['thick'] = OUTER if _d['id'] in EXITS else INNER
    _d['lo'], _d['hi'] = _d['c'] - _d['w'] / 2, _d['c'] + _d['w'] / 2
# Spesifikasjonens dørpunkter (cm) til kontrollen.
SPEC_DOORS = {'E1': (300, 0), 'D1': (600, 400), 'D2': (600, 1200), 'D3': (1000, 400), 'D4': (1000, 1200), 'D5': (300, 800), 'D6': (1300, 800),
              'E2': (800, 1600), 'E3': (0, 1200), 'WC': (1500, 1400)}

# Vinduer i yttervegg: (navn, vegg, fra, til, brystning, overkant, rom, gitter, persienne 0-1). Gittervinduer er ikke fluktruter.
WINDOWS = [
    ('V_dispatch', 'east', -6.70, -4.50, .95, 2.15, 'dispatch', True, .55),
    ('V_corridor', 'east', -1.30, .10, 1.00, 2.15, 'corridor', True, .35),
    ('V_reception_s', 'east', 1.90, 3.10, .95, 2.15, 'reception', True, 0),
    ('V_reception_n', 'east', 5.70, 6.90, .95, 2.15, 'reception', True, .7),
    ('V_records_n1', 'north', -15.00, -13.90, 1.50, 2.15, 'records', True, 0),
    ('V_records_n2', 'north', -10.30, -9.20, 1.50, 2.15, 'records', True, 0),
    ('V_records_w', 'west', 1.80, 2.80, 1.50, 2.15, 'records', True, 0),
    ('V_office_w', 'west', -5.30, -4.10, 1.40, 2.15, 'office', True, .4),
    ('V_office_s', 'south', -11.60, -10.20, 1.10, 2.15, 'office', True, .5),
    ('V_dispatch_s', 'south', -5.60, -4.40, 1.20, 2.15, 'dispatch', True, 0),
    ('V_wc', 'south', -15.15, -14.65, 1.70, 2.15, 'wc', True, 0),
]
# Luke med skyveglass fra dispatch til korridoren (pauseplassen). Spesifikasjonen legger korridoren mellom dispatch og resepsjonen.
HATCH = dict(wall='cs', lo=-3.15, hi=-1.95, sill=1.05, head=2.00)
PORTAL = dict(y0=3.20, y1=5.60, depth=.42, pier=.38, canopy_z0=2.50, canopy_z1=2.68, out=1.30)   # inntrukket inngang: to pilastre og baldakin
STOOPS = {'E1': (0.0, 1.60, 3.00, 5.80), 'E2': (-17.30, -16.0, -1.60, .40), 'E3': (-13.00, -11.00, 7.40, 8.70)}


def _f(name, room, x0, x1, y0, y1, h, facing='S', solid=True, sight=False, z0=0.0, **kw):
    return dict(name=name, room=room, rect=(x0, x1, y0, y1), h=h, z0=z0, facing=facing, solid=solid, sight=sight, **kw)


# Møbler og faste installasjoner: rect (x0, x1, y0, y1) i B, h = høyde over gulv, facing = siden fronten vender mot (S/E/N/W).
# solid: sperrer gangen. sight: tett og minst 1,8 m høy (H i plansjen).
FURNITURE = [
    # Resepsjon: publikumsdel mot gata (x > -2,7), skranke med svingport, kontordel bak
    _f('counter', 'reception', -3.30, -2.70, 3.20, 7.10, 1.08, 'E', hide='behind'),
    _f('counter_stub', 'reception', -3.30, -2.70, 1.475, 1.80, 1.08, 'E'),
    _f('gate', 'reception', -3.04, -2.96, 1.80, 3.20, .92, 'E', solid=False),
    _f('lobby_bench', 'reception', -2.40, -.60, 6.60, 7.10, .86, 'S'),
    _f('wait_chair_1', 'reception', -2.30, -1.75, 1.50, 2.05, .82, 'N', seat=True),
    _f('wait_chair_2', 'reception', -1.65, -1.10, 1.50, 2.05, .82, 'N', seat=True),
    _f('ash_stand', 'reception', -.62, -.36, 6.30, 6.56, .62, 'S'),
    _f('flag_stand', 'reception', -.74, -.36, 1.52, 1.90, 2.25, 'N'),
    _f('notice_board', 'reception', -2.45, -.75, 7.04, 7.10, 2.20, 'S', solid=False, z0=1.10),
    _f('leaflet_rack', 'reception', -2.30, -1.50, 1.475, 1.60, 1.90, 'N', solid=False, z0=1.10),
    _f('clerk_desk', 'reception', -5.40, -3.80, 5.70, 6.50, .76, 'S'),
    _f('clerk_chair', 'reception', -4.85, -4.35, 5.10, 5.60, .88, 'N', seat=True),
    _f('lobby_files', 'reception', -7.40, -5.90, 6.50, 7.10, 1.35, 'S'),
    _f('corner_files', 'reception', -7.925, -6.70, 1.475, 2.10, 1.35, 'N'),
    _f('key_board', 'reception', -7.925, -7.87, 5.45, 6.25, 1.95, 'E', solid=False, z0=1.25),
    # Midtkorridor: pauseplass mot gata, holdebenk, garderobeskap, lager ved bakdøra
    _f('kitchenette', 'corridor', -2.90, -1.10, .725, 1.325, .90, 'S'),
    _f('fridge', 'corridor', -1.02, -.40, .70, 1.325, 1.50, 'S'),
    _f('break_table', 'corridor', -1.25, -.35, -2.50, -1.60, .74, 'N'),
    _f('break_chair_w', 'corridor', -1.78, -1.34, -2.27, -1.83, .85, 'E', seat=True),
    _f('break_chair_n', 'corridor', -1.02, -.58, -1.52, -1.08, .85, 'S', seat=True),
    _f('hold_bench', 'corridor', -10.60, -8.80, .86, 1.325, .46, 'S'),
    _f('wait_row', 'corridor', -8.20, -6.60, .80, 1.325, .82, 'S'),
    _f('duty_table', 'corridor', -7.20, -5.40, -2.525, -1.95, .76, 'N'),
    _f('water_cooler', 'corridor', -6.30, -5.90, .92, 1.325, 1.05, 'S'),
    _f('lockers', 'corridor', -10.60, -9.40, -2.525, -2.07, 1.80, 'N', sight=True),
    _f('supply_cabinet', 'corridor', -8.60, -7.60, -2.525, -2.03, 1.95, 'N', sight=True),
    _f('store_shelf', 'corridor', -15.70, -14.50, .875, 1.325, 2.00, 'S', sight=True),
    _f('boot_bench', 'corridor', -14.60, -13.40, -2.525, -2.15, .45, 'N'),
    _f('duty_board', 'corridor', -7.30, -5.70, -2.525, -2.47, 2.10, 'N', solid=False, z0=1.25),
    # Dispatch
    _f('dispatch_desk', 'dispatch', -3.90, -1.30, -8.30, -7.45, .78, 'N', hide='under'),
    _f('dispatch_chair', 'dispatch', -2.85, -2.35, -7.25, -6.75, .95, 'S', seat=True),
    _f('teletype', 'dispatch', -.95, -.30, -8.30, -7.30, .98, 'W'),
    _f('credenza', 'dispatch', -.75, -.30, -6.60, -4.60, .75, 'W'),
    _f('radio_rack', 'dispatch', -7.925, -7.30, -8.30, -7.55, 1.95, 'E', sight=True),
    _f('logger', 'dispatch', -7.925, -7.30, -7.55, -6.80, 1.50, 'E'),
    _f('log_files', 'dispatch', -7.925, -7.40, -4.00, -2.90, 1.35, 'E'),
    _f('report_desk', 'dispatch', -6.60, -4.60, -8.30, -7.55, .76, 'N'),
    _f('report_chair', 'dispatch', -6.25, -5.81, -6.75, -6.31, .85, 'S', seat=True),
    _f('plot_table', 'dispatch', -5.90, -4.40, -5.75, -4.85, .95, 'N'),
    _f('coat_stand', 'dispatch', -.72, -.36, -3.08, -2.72, 1.80, 'S'),
    _f('status_board', 'dispatch', -7.30, -5.10, -2.73, -2.675, 2.15, 'S', solid=False, z0=1.25),
    _f('hatch_shelf', 'dispatch', -3.15, -1.95, -2.93, -2.675, 1.05, 'S', solid=False, z0=1.01),
    # Sheriffkontor (lensmannsbetjentens kontor) med WC
    _f('sheriff_desk', 'office', -12.90, -11.10, -6.30, -5.40, .78, 'S'),
    _f('sheriff_chair', 'office', -12.25, -11.75, -7.00, -6.50, 1.05, 'N', seat=True),
    _f('visitor_chair_w', 'office', -12.90, -12.40, -5.00, -4.50, .85, 'S', seat=True),
    _f('visitor_chair_e', 'office', -11.60, -11.10, -5.00, -4.50, .85, 'S', seat=True),
    _f('credenza_office', 'office', -12.90, -11.10, -8.30, -7.85, .75, 'N'),
    _f('office_files', 'office', -10.90, -9.30, -8.30, -7.70, 1.35, 'N'),
    _f('storage_screen', 'office', -14.30, -13.80, -5.60, -3.70, 2.00, 'E', sight=True, hide='behind'),
    _f('bookcase', 'office', -8.50, -8.075, -7.70, -6.42, 1.90, 'W', sight=True),
    _f('gun_cabinet', 'office', -15.70, -15.25, -3.72, -2.72, 1.90, 'E', sight=True),
    _f('evidence_safe', 'office', -15.70, -15.15, -4.50, -3.85, .92, 'E'),
    _f('hat_stand', 'office', -8.52, -8.14, -8.26, -7.88, 1.80, 'N'),
    _f('wall_map', 'office', -8.13, -8.075, -4.65, -3.05, 2.20, 'W', solid=False, z0=1.00),
    _f('toilet', 'wc', -15.60, -15.10, -8.30, -7.60, .78, 'N'),
    _f('wc_sink', 'wc', -15.70, -15.28, -7.25, -6.80, .86, 'E', solid=False, z0=.60),
    # Arkiv: to forskjøvede, tette skapøyer (2,0 m), bevishyller, arkivskap og lesehylle
    _f('island_a', 'records', -13.90, -13.10, 3.00, 5.70, 2.00, 'EW', sight=True, hide='behind'),
    _f('island_b', 'records', -10.60, -9.80, 2.90, 5.20, 2.00, 'EW', sight=True),
    _f('evidence_shelf', 'records', -15.70, -15.30, 3.00, 6.90, 2.10, 'E', sight=True),
    _f('reading_shelf', 'records', -11.10, -9.50, 6.65, 7.10, .92, 'S'),
    _f('records_files_n', 'records', -8.525, -8.075, 5.90, 7.00, 1.60, 'W'),
    _f('records_files_s', 'records', -8.525, -8.075, 1.60, 2.80, 1.60, 'W'),
    _f('cartons', 'records', -15.65, -14.95, 1.52, 2.15, .70, 'N'),
]
FURN = {f['name']: f for f in FURNITURE}

# Bruksplasser: at = der spilleren står, target = punktet de ser på.
SPOTS = [
    dict(id='front_counter', room='reception', at=(-2.10, 5.20), target=(-3.00, 5.20, 1.10), note='Publikumssiden av skranken'),
    dict(id='sheriff_desk', room='office', at=(-12.00, -4.95), target=(-12.00, -5.85, .80), note='Betjentens skrivebord (skrivemaskin, telefon, Reyes-saken)'),
    dict(id='dispatch_radio', room='dispatch', at=(-3.30, -6.90), target=(-3.00, -8.00, 1.00), note='Basestasjonen på sambandsbordet og loggboka'),
    dict(id='map_board', room='office', at=(-9.00, -3.95), target=(-8.10, -3.85, 1.60), note='Fylkeskartet med nåler'),
    dict(id='files', room='records', at=(-11.30, 4.00), target=(-10.60, 4.00, 1.20), note='Skapøy B: saksmapper og permer'),
    dict(id='reyes_file', room='records', at=(-12.15, 4.89), target=(-12.95, 4.89, .78), note='Reyes-mappa: halvt ute av en åpen skuff i arkivskapene (skapøy A), andre skap fra nord, nest nederste skuff'),
    dict(id='coffee', room='corridor', at=(-2.00, .22), target=(-1.72, 1.05, 1.05), note='Kaffetrakteren på pauseplassen'),
    dict(id='dispatch_log', room='dispatch', at=(-1.80, -6.95), target=(-1.80, -7.75, .82), note='Dispatch-loggen (sammenlignes med arkivmappa)'),
    dict(id='notice_board', room='reception', at=(-1.60, 6.10), target=(-1.60, 7.05, 1.55), note='Oppslagstavla og etterlysningene'),
    dict(id='teletype', room='dispatch', at=(-1.45, -7.05), target=(-.65, -7.80, 1.0), note='Fjernskriveren'),
    dict(id='reading_shelf', room='records', at=(-10.30, 6.10), target=(-10.30, 6.85, .95), note='Lesehylla under vinduet'),
    dict(id='evidence', room='records', at=(-14.70, 6.20), target=(-15.45, 6.20, 1.30), note='Bevishyllene'),
]
NPCS = [
    dict(id='desk_seat', room='office', pose='sit', at=(-12.00, -6.75), face=(-12.00, -4.00), seat_z=.48, chair='sheriff_chair', note='Betjenten ved skrivebordet, vendt mot D4'),
    dict(id='dispatch_seat', room='dispatch', pose='sit', at=(-2.60, -7.00), face=(-2.60, -8.20), seat_z=.48, chair='dispatch_chair', note='Ved basestasjonen'),
    dict(id='board_stand', room='office', pose='stand', at=(-8.95, -3.70), face=(-8.08, -3.70), seat_z=0, note='Foran fylkeskartet'),
    dict(id='coffee_stand', room='corridor', pose='stand', at=(-2.00, .30), face=(-2.00, 1.30), seat_z=0, note='Ved kaffetrakteren'),
    dict(id='files_stand', room='records', pose='stand', at=(-12.45, 3.60), face=(-13.10, 3.60), seat_z=0, note='Ved arkivskapene i skapøy A'),
    dict(id='window_stand', room='reception', pose='stand', at=(-.90, 2.50), face=(1.00, 2.50), seat_z=0, note='Ved gatevinduet, ser ut'),
    dict(id='door_in', room='reception', pose='stand', at=(-1.25, 4.40), face=(1.00, 4.40), seat_z=0, note='Rett innenfor E1'),
    dict(id='counter_stand', room='reception', pose='stand', at=(-3.75, 4.60), face=(-2.00, 4.60), seat_z=0, note='Bak skranken'),
    dict(id='notice_stand', room='reception', pose='stand', at=(-1.60, 6.05), face=(-1.60, 7.05), seat_z=0, note='Foran oppslagstavla'),
    dict(id='hatch_stand', room='dispatch', pose='stand', at=(-2.55, -3.35), face=(-2.55, -2.00), seat_z=0, note='Dispatcheren ved luka mot korridoren'),
    dict(id='teletype_stand', room='dispatch', pose='stand', at=(-1.50, -7.00), face=(-.65, -7.80), seat_z=0, note='Dispatcheren ved fjernskriveren'),
    dict(id='stoop_knock', room='outside_east', pose='stand', at=(.85, 4.40), face=(-.20, 4.40), seat_z=0, note='På repos foran E1: banke på, eller betjenten som svarer i døra'),
    dict(id='stoop_step', room='outside_east', pose='stand', at=(2.90, 4.40), face=(0.0, 4.40), seat_z=0, note='Foran trinnet (dagens OffSteps, verden 7986.9 / 2101.6)'),
    dict(id='car', room='outside_east', pose='stand', at=(2.20, 1.00), face=(3.70, -.50), seat_z=0, note='Ved patruljebilens førerdør (dagens off.car, verden 7986.2 / 2105.0)'),
    dict(id='patrol', room='outside_east', pose='stand', at=(3.70, -.50), face=(3.70, -3.0), seat_z=0, note='Parkeringsplassen: bilen står her, betjenten er borte med den (dagens patrol, verden 7987.7 / 2106.5)'),
]
HIDES = [
    dict(id='records_west_aisle', room='records', at=(-14.60, 4.00), crouch=False, kind='behind', cover=['island_a', 'evidence_shelf'],
         note='Vestre gang bak skapøy A (2,0 m): skjult fra D2, D5 og E3; synlig langs gangen fra nord og sør'),
    dict(id='office_behind_screen', room='office', at=(-14.85, -5.00), crouch=False, kind='behind', cover=['storage_screen'],
         note='Kroken bak oppbevaringsskjermen (2,0 m høy, 1,9 m lang): skjult fra hele D4- og D6-åpningen og fra skrivebordet; to veier rundt (1,03 og 0,93 m)'),
    dict(id='dispatch_under_report_desk', room='dispatch', at=(-5.40, -7.85), crouch=True, kind='under', cover=['report_desk'],
         note='Knehullet under rapportbordet: 1,5 m bredt, 0,72 m høyt, tett rygg mot veggen; stolen står trukket 0,8 m ut, så det er fritt å krype inn'),
    dict(id='reception_behind_counter', room='reception', at=(-3.75, 4.10), crouch=True, kind='behind', cover=['counter'],
         note='Lavt bak skranken (1,08 m): bare på huk, skjult fra E1 og publikumsdelen, ikke fra D5 og D1'),
    dict(id='wc', room='wc', at=(-14.70, -7.40), crouch=False, kind='inside', cover=[], note='WC er en blindvei: skjul bak lukket dør, ingen annen utgang'),
]
HUNG_Z = HUNG
LIGHTS = []
for _r, _pts in dict(reception=[(-1.5, 4.4), (-5.6, 3.2), (-5.6, 5.6)], corridor=[(-1.8, -.6), (-5.6, -.6), (-9.4, -.6), (-13.4, -.6)],
                     dispatch=[(-2.6, -6.8), (-5.6, -5.2), (-2.4, -4.0)], office=[(-12.0, -5.6), (-10.0, -3.9), (-14.8, -4.4)],
                     records=[(-14.6, 4.3), (-12.0, 2.6), (-12.0, 5.9), (-9.0, 4.3)]).items():
    LIGHTS += [dict(id=f'troffer_{_r}_{i + 1}', kind='troffer', room=_r, at=(x, y, HUNG), color=(.92, .96, 1.0), lumen=2400) for i, (x, y) in enumerate(_pts)]
LIGHTS += [
    dict(id='wc_lamp', kind='globe', room='wc', at=(-14.9, -7.45, HUNG), color=(1.0, .84, .62), lumen=450),
    dict(id='desk_lamp_office', kind='desk', room='office', at=(-12.68, -5.62, 1.17), color=(1.0, .74, .44), lumen=380),
    dict(id='desk_lamp_dispatch', kind='desk', room='dispatch', at=(-3.72, -8.10, 1.17), color=(1.0, .74, .44), lumen=380),
    dict(id='desk_lamp_records', kind='desk', room='records', at=(-10.92, 6.90, 1.31), color=(1.0, .74, .44), lumen=320),
    dict(id='flag_uplight', kind='uplight', room='outside_east', at=(.16, 7.02, 2.02), color=(1.0, .86, .62), lumen=500),
    dict(id='lamp_e1', kind='canopy', room='outside_east', at=(.62, 4.40, 2.44), color=(1.0, .80, .52), lumen=900),
    dict(id='lamp_e2', kind='bulkhead', room='outside_west', at=(-16.14, -.60, 2.62), color=(1.0, .80, .52), lumen=600),
    dict(id='lamp_e3', kind='bulkhead', room='outside_north', at=(-12.0, 7.54, 2.62), color=(1.0, .80, .52), lumen=600),
] + [dict(id=f'sign_lamp_{i + 1}', kind='gooseneck', room='outside_east', at=(.58, y, 3.86), color=(1.0, .82, .56), lumen=900) for i, y in enumerate((-3.9, -1.5, .9))]
# Nattilstand: bare disse lyser når kontoret er stengt (betjenten sover hjemme): én korridorarmatur som nattlys,
# bordlampa og instrumentene i dispatch, og utelampene. Alt annet er mørkt.
NIGHT_ON = ('troffer_corridor_3', 'desk_lamp_records', 'flag_uplight', 'desk_lamp_dispatch', 'lamp_e1', 'lamp_e2', 'lamp_e3', 'sign_lamp_1', 'sign_lamp_2', 'sign_lamp_3')
HOURS = (8.0, 18.0)
SIGN = dict(text='COUNTY SHERIFF', sub='CALICHE SUBSTATION', y=-.95, z=3.20, height=.45, sub_z=2.80, sub_height=.15, star=(-4.92, 3.07, .45), band=(-5.62, 2.55, 2.62, 3.52))
CLOSED_ENTRY = 'E3'      # utenfor åpningstiden er E1 og E2 låst utenfra; arkivdøra i nord har en slitt lås og er veien inn

# Ruter (romgraf). Sløyfene og utgangene står i spesifikasjonen.
LOOP_NORTH = ['corridor', 'D1', 'reception', 'D5', 'records', 'D2', 'corridor']      # spesifikasjonens «vestsløyfe» (speilet: nord)
LOOP_SOUTH = ['corridor', 'D3', 'dispatch', 'D6', 'office', 'D4', 'corridor']        # spesifikasjonens «østsløyfe» (speilet: sør)


def room_inner(name):
    """Fri romflate innenfor veggene (x0, x1, y0, y1)."""
    x0, x1, y0, y1 = WC if name == 'wc' else ROOMS[name]

    def face(v, lim, lo):
        if abs(v - lim[0]) < 1e-9:
            return v + OUTER
        if abs(v - lim[1]) < 1e-9:
            return v - OUTER
        return v + INNER / 2 if lo else v - INNER / 2
    return (face(x0, (X0, X1), True), face(x1, (X0, X1), False), face(y0, (Y0, Y1), True), face(y1, (Y0, Y1), False))


def room_center(name):
    if name.startswith('outside'):
        return {'outside_east': (2.5, 4.4), 'outside_west': (-18.5, -.6), 'outside_north': (-12.0, 9.9), 'outside_south': (-8.0, -10.8)}[name]
    c = {'reception': (-5.6, 3.6), 'records': (-12.0, 2.2), 'corridor': (-8.0, -.6), 'dispatch': (-3.4, -4.6), 'office': (-10.2, -4.6), 'wc': (-14.75, -7.2)}
    return c[name]


def room_of(x, y):
    w = room_inner('wc')
    if w[0] - .08 <= x <= w[1] + .08 and w[2] - .08 <= y <= w[3] + .08:
        return 'wc'
    for k, (x0, x1, y0, y1) in ROOMS.items():
        if x0 <= x <= x1 and y0 <= y <= y1:
            return k
    return 'outside_east' if x > X1 else 'outside_west' if x < X0 else 'outside_north' if y > Y1 else 'outside_south'


def walls():
    """Veggstykker: dict(name, along, at, lo, hi, thick, outer, openings=[(fra, til, z0, z1, hva)]). Åpninger er rå veggåpninger."""
    o, i = OUTER, INNER
    ws = [dict(name='south', along='x', at=Y0 + o / 2, lo=X0, hi=X1, thick=o, outer=True),
          dict(name='north', along='x', at=Y1 - o / 2, lo=X0, hi=X1, thick=o, outer=True),
          dict(name='west', along='y', at=X0 + o / 2, lo=Y0 + o, hi=Y1 - o, thick=o, outer=True),
          dict(name='east', along='y', at=X1 - o / 2, lo=Y0 + o, hi=Y1 - o, thick=o, outer=True),
          dict(name='cn', along='x', at=1.4, lo=X0 + o, hi=X1 - o, thick=i, outer=False),
          dict(name='cs', along='x', at=-2.6, lo=X0 + o, hi=X1 - o, thick=i, outer=False),
          dict(name='rx', along='y', at=-8.0, lo=1.4 + i / 2, hi=Y1 - o, thick=i, outer=False),
          dict(name='ox', along='y', at=-8.0, lo=Y0 + o, hi=-2.6 - i / 2, thick=i, outer=False),
          dict(name='wc_e', along='y', at=-14.0, lo=Y0 + o, hi=-6.6 - i / 2, thick=i, outer=False),
          dict(name='wc_n', along='x', at=-6.6, lo=X0 + o, hi=-14.0 + i / 2, thick=i, outer=False)]
    for w in ws:
        w['openings'] = []
        for d in DOORS:
            if d['along'] == w['along'] and abs(d['at'] - w['at']) < 1e-6 and w['lo'] - 1e-6 <= d['lo'] and d['hi'] <= w['hi'] + 1e-6:
                w['openings'].append((d['lo'] - JAMB, d['hi'] + JAMB, 0.0, DOOR_H + JAMB, d['id']))
        for n, side, a, b, s, h, room, barred, blind in WINDOWS:
            if side == w['name']:
                w['openings'].append((a, b, s, h, n))
        if w['name'] == HATCH['wall']:
            w['openings'].append((HATCH['lo'], HATCH['hi'], HATCH['sill'], HATCH['head'], 'hatch'))
        w['openings'].sort()
    return ws


def wall_rects(blocked=()):
    """Kollisjonsrektangler (x0, x1, y0, y1) for vegger med døråpningene åpne; blocked = dør-ID-er som regnes som stengt."""
    out = []
    for w in walls():
        cuts = sorted((a + JAMB, b - JAMB) for a, b, z0, z1, n in w['openings'] if z0 == 0 and n not in blocked)
        t = w['thick'] / 2
        last = w['lo']
        for a, b in cuts + [(w['hi'], w['hi'])]:
            if a - last > 1e-6:
                out.append((last, a, w['at'] - t, w['at'] + t) if w['along'] == 'x' else (w['at'] - t, w['at'] + t, last, a))
            last = b
    return out


def portal_rects():
    """Pilastrene ved inngangen (står på repos, utenfor fotavtrykket)."""
    p = PORTAL
    return [(0.0, p['depth'], p['y0'], p['y0'] + p['pier']), (0.0, p['depth'], p['y1'] - p['pier'], p['y1'])]


def hinge(d, leaf):
    """Hengselpunkt, lukket retning og slag for et dørblad: dict(id, hinge (x, y), closed_yaw, open_yaw, width). Grader mot klokka fra +x."""
    name, width, end = leaf
    u = d['lo'] if end == 'a' else d['hi']
    n = d['at'] + d['swing'] * (d['thick'] / 2 - .045)   # bladet ligger i veggflukt på slagsiden
    p = (u, n) if d['along'] == 'x' else (n, u)
    if d['along'] == 'x':
        closed = 0.0 if end == 'a' else 180.0
        sign = d['swing'] if end == 'a' else -d['swing']
    else:
        closed = 90.0 if end == 'a' else 270.0
        sign = -d['swing'] if end == 'a' else d['swing']
    return dict(id=name, door=d['id'], hinge=p, closed_yaw=closed, open_yaw=closed + sign * 95.0, width=width, kind=d['kind'])


# ---------- gangkontroll på rutenett (5 cm): hindre blåses opp med radius, deretter bredde-først-søk ----------
CELL = .05
GX0, GX1, GY0, GY1 = -21.0, 5.0, -13.0, 12.0
NX, NY = int(round((GX1 - GX0) / CELL)), int(round((GY1 - GY0) / CELL))


def _grid(rects, r):
    g = [bytearray(NX) for _ in range(NY)]
    for x0, x1, y0, y1 in rects:
        i0, i1 = max(0, int((x0 - r - GX0) / CELL) - 1), min(NX - 1, int((x1 + r - GX0) / CELL) + 1)
        j0, j1 = max(0, int((y0 - r - GY0) / CELL) - 1), min(NY - 1, int((y1 + r - GY0) / CELL) + 1)
        for j in range(j0, j1 + 1):
            y = GY0 + (j + .5) * CELL
            dy = max(y0 - y, 0, y - y1)
            row = g[j]
            for i in range(i0, i1 + 1):
                x = GX0 + (i + .5) * CELL
                dx = max(x0 - x, 0, x - x1)
                if dx * dx + dy * dy < r * r - 1e-9:
                    row[i] = 1
    return g


def _cell(p):
    return int((p[0] - GX0) / CELL), int((p[1] - GY0) / CELL)


def _reach(g, start):
    seen = [bytearray(NX) for _ in range(NY)]
    i, j = _cell(start)
    if g[j][i]:
        return seen
    seen[j][i] = 1
    q = deque([(i, j)])
    while q:
        i, j = q.popleft()
        for a, b in ((i + 1, j), (i - 1, j), (i, j + 1), (i, j - 1)):
            if 0 <= a < NX and 0 <= b < NY and not seen[b][a] and not g[b][a]:
                seen[b][a] = 1
                q.append((a, b))
    return seen


def solid_rects(skip=()):
    return [f['rect'] for f in FURNITURE if f['solid'] and f['name'] not in skip]


def walk_grid(radius, blocked=(), portals=False, skip=()):
    g = _grid(wall_rects(blocked) + portal_rects(), radius)
    if portals:  # dørene er 1,20 brede: åpne en smal stripe gjennom hver åpen dør, så ganglinjekravet gjelder rommene
        for d in DOORS:
            if d['id'] in blocked:
                continue
            t = d['thick'] / 2 + radius + .06
            s = (d['c'] - .15, d['c'] + .15, d['at'] - t, d['at'] + t) if d['along'] == 'x' else (d['at'] - t, d['at'] + t, d['c'] - .15, d['c'] + .15)
            for j in range(max(0, int((s[2] - GY0) / CELL)), min(NY, int((s[3] - GY0) / CELL) + 1)):
                for i in range(max(0, int((s[0] - GX0) / CELL)), min(NX, int((s[1] - GX0) / CELL) + 1)):
                    g[j][i] = 0
    f = _grid(solid_rects(skip), radius)
    for j in range(NY):
        a, b = g[j], f[j]
        for i in range(NX):
            if b[i]:
                a[i] = 1
    return g


def rules():
    """Returnerer (linjer, feil). Samme regler som kjøretidens SelfTest, pluss spesifikasjonens bredder."""
    lines, bad = [], []

    def ok(cond, text):
        (lines if cond else bad).append(('OK   ' if cond else 'FEIL ') + text)

    ok((X1 - X0, Y1 - Y0) == (16.0, 16.0) and (X0, X1, Y0, Y1) == (-16.0, 0.0, -8.6, 7.4), f'fotavtrykk {X1 - X0} x {Y1 - Y0} m, B {X0}..{X1} / {Y0}..{Y1}')
    want = {'reception': (0, 600, 0, 800), 'records': (0, 600, 800, 1600), 'corridor': (600, 1000, 0, 1600), 'dispatch': (1000, 1600, 0, 800), 'office': (1000, 1600, 800, 1600)}
    for k, (xa, xb, ya, yb) in want.items():
        (bx1, by1), (bx0, by0) = spec(xa, ya), spec(xb, yb)
        ok(all(abs(a - b) < 1e-9 for a, b in zip(ROOMS[k], (bx0, bx1, by0, by1))), f'{k}: romgrenser som spesifikasjonen (speilet) {ROOMS[k]}')
    (bx1, by1), (bx0, by0) = spec(1400, 1400), spec(1600, 1600)
    ok(all(abs(a - b) < 1e-9 for a, b in zip(WC, (bx0, bx1, by0, by1))), f'WC i kontorets hjørne {WC}')
    ok((CEIL, PARAPET, OUTER, INNER) == (3.2, 4.0, .30, .15), 'underside tak 3,20, parapet 4,00, yttervegg 0,30, innervegg 0,15')
    for k, (sx, sy) in SPEC_DOORS.items():
        d = DOOR[k]
        p = (d['c'], d['at']) if d['along'] == 'x' else (d['at'], d['c'])
        w = spec(sx, sy)
        ok(abs(p[0] - w[0]) <= OUTER / 2 + 1e-9 and abs(p[1] - w[1]) <= OUTER / 2 + 1e-9, f'{k} står ved spesifikasjonens ({sx}, {sy}) = B ({w[0]:.1f}, {w[1]:.1f})')
        need = MAIN_W if k == 'E1' else WC_W if k == 'WC' else DOOR_W
        ok(d['w'] >= need - 1e-9 and sum(l[1] for l in d['leaves']) >= d['w'] - 1e-9, f'{k} fri bredde {d["w"]:.2f} >= {need:.2f}, høyde {DOOR_H:.2f}')
        ok(len({l[1] for l in d['leaves']}) == 1, f'{k}: like dørblad')
    # møbler: innenfor eget rom, ingen overlapp, ikke i døråpninger eller dørslag
    for f in FURNITURE:
        r = room_inner(f['room'])
        x0, x1, y0, y1 = f['rect']
        ok(x0 >= r[0] - 1e-6 and x1 <= r[1] + 1e-6 and y0 >= r[2] - 1e-6 and y1 <= r[3] + 1e-6, f'{f["name"]} står inne i {f["room"]}')
    sol = [f for f in FURNITURE if f['solid']]
    for n, a in enumerate(sol):
        for b in sol[n + 1:]:
            ra, rb = a['rect'], b['rect']
            if ra[0] < rb[1] - 1e-6 and rb[0] < ra[1] - 1e-6 and ra[2] < rb[3] - 1e-6 and rb[2] < ra[3] - 1e-6:
                bad.append(f'FEIL {a["name"]} overlapper {b["name"]}')
    wr = wall_rects()
    for f in sol:
        ra = f['rect']
        hit = [rb for rb in wr if ra[0] < rb[1] - .005 and rb[0] < ra[1] - .005 and ra[2] < rb[3] - .005 and rb[2] < ra[3] - .005]
        ok(not hit, f'{f["name"]} står ikke i en vegg')
    for d in DOORS:
        t = 1.00
        land = (d['lo'], d['hi'], d['at'] - t, d['at'] + t) if d['along'] == 'x' else (d['at'] - t, d['at'] + t, d['lo'], d['hi'])
        hit = [f['name'] for f in sol if f['rect'][0] < land[1] - .005 and land[0] < f['rect'][1] - .005
               and f['rect'][2] < land[3] - .005 and land[2] < f['rect'][3] - .005]
        ok(not hit, f'{d["id"]} har fri passasjestripe 1,00 m på begge sider' + (f' (sperret av {hit})' if hit else ''))
    for d in DOORS:
        for leaf in d['leaves']:
            h = hinge(d, leaf)
            a = math.radians(h['open_yaw'])
            tip = (h['hinge'][0] + math.cos(a) * h['width'], h['hinge'][1] + math.sin(a) * h['width'])
            x0, x1 = sorted((h['hinge'][0], tip[0]))
            y0, y1 = sorted((h['hinge'][1], tip[1]))
            hit = [f['name'] for f in FURNITURE if (f['solid'] or f['name'] == 'gate') and f['rect'][0] < x1 - .02 and x0 + .02 < f['rect'][1]
                   and f['rect'][2] < y1 - .02 and y0 + .02 < f['rect'][3]]
            ok(not hit, f'{h["id"]} slår fritt opp' + (f' (treffer {hit})' if hit else ''))
    # skapøyene og skjermen: 2,0 m høye, tette, passasje rundt
    def gaps(f):
        x0, x1, y0, y1 = f['rect']
        r = room_inner(f['room'])
        if f['room'] == 'office':
            r = (r[0], r[1], WC[3] + INNER / 2, r[3]) if x0 < WC[1] + .2 else r
        others = [o['rect'] for o in sol if o is not f and o['room'] == f['room']]
        w = x0 - max([r[0]] + [o[1] for o in others if o[1] <= x0 + 1e-6 and o[2] < y1 and y0 < o[3]])
        e = min([r[1]] + [o[0] for o in others if o[0] >= x1 - 1e-6 and o[2] < y1 and y0 < o[3]]) - x1
        s = y0 - max([r[2]] + [o[3] for o in others if o[3] <= y0 + 1e-6 and o[0] < x1 and x0 < o[1]])
        n = min([r[3]] + [o[2] for o in others if o[2] >= y1 - 1e-6 and o[0] < x1 and x0 < o[1]]) - y1
        return w, e, s, n
    for name in ('island_a', 'island_b'):
        g = gaps(FURN[name])
        ok(min(g) >= WALK - 1e-6, f'{name}: passasje rundt V {g[0]:.2f}, Ø {g[1]:.2f}, S {g[2]:.2f}, N {g[3]:.2f} m (krav 1,40)')
        ok(FURN[name]['h'] >= 1.95, f'{name} er {FURN[name]["h"]:.2f} m høy og tett')
    a_, b_ = FURN['island_a']['rect'], FURN['island_b']['rect']
    ok(abs(a_[2] - b_[2]) >= .1 and abs(a_[3] - b_[3]) >= .1 and min(a_[3], b_[3]) - max(a_[2], b_[2]) > 1.0, 'skapøyene er forskjøvet og overlapper langs D5-linja')
    g = gaps(FURN['storage_screen'])
    ok(g[2] >= MINW and g[3] >= MINW, f'oppbevaringsskjermen har to veier rundt: S {g[2]:.2f}, N {g[3]:.2f} m (krav 0,90)')
    ok(FURN['storage_screen']['h'] >= 1.95, 'oppbevaringsskjermen er 2,0 m høy og tett')
    # gang: 0,90 m fri bredde overalt på rutene, også med E1 og hver innerdør sperret hver for seg
    inner = list(ROOMS)
    outside = (3.0, 0.0)
    for blocked in [()] + [(k,) for k in ('E1', 'D1', 'D2', 'D3', 'D4', 'D5', 'D6', 'E2', 'E3')]:
        seen = _reach(walk_grid(MINW / 2 - .001, blocked), outside)
        miss = [r for r in inner if not seen[_cell(room_center(r))[1]][_cell(room_center(r))[0]]]
        ok(not miss, f'alle rom når uteområdet med {blocked[0] if blocked else "ingenting"} sperret, 0,90 m bredde' + (f' (mangler {miss})' if miss else ''))
    # ganglinjer 1,40 m mellom møblene (selve døråpningene på 1,20 m er unntatt), også med hver dør sperret
    for blocked in [()] + [(k,) for k in ('E1', 'D1', 'D2', 'D3', 'D4', 'D5', 'D6')]:
        s2 = _reach(walk_grid(WALK / 2 - .001, blocked, True), outside)
        miss = [r for r in inner if not s2[_cell(room_center(r))[1]][_cell(room_center(r))[0]]]
        ok(not miss, f'1,40 m ganglinje til alle rom med {blocked[0] if blocked else "ingenting"} sperret' + (f' (mangler {miss})' if miss else ''))
    # hver dør nås med 1,40 m ganglinje fra begge sider (punktet 0,95 m inn i rommet foran døra)
    s2 = _reach(walk_grid(WALK / 2 - .001, (), True), outside)
    for d in DOORS:
        if d['id'] == 'WC':
            continue
        for side in (-1, 1):
            n = d['at'] + side * (d['thick'] / 2 + .80)
            p = (d['c'], n) if d['along'] == 'x' else (n, d['c'])
            ok(bool(s2[_cell(p)[1]][_cell(p)[0]]), f'{d["id"]}: 1,40 m ganglinje helt fram til døra på {"b" if side > 0 else "a"}-siden')
    # utvendig omvei 2,00 m rundt hele bygget (gate, nordgang, bakgård, sørgang)
    g = walk_grid(OUTSIDE / 2 - .001, EXITS)
    for name, wall_side, target in (('nord', (-8.0, 0.0, -11.0, Y0), (-18.5, -.6)), ('sør', (-8.0, 0.0, Y1, 10.0), (-18.5, -.6))):
        g2 = [bytearray(r) for r in g]
        for j in range(NY):
            y = GY0 + (j + .5) * CELL
            if wall_side[2] < y < wall_side[3]:
                for i in range(NX):
                    x = GX0 + (i + .5) * CELL
                    if -8.2 <= x <= -7.8:
                        g2[j][i] = 1
        s3 = _reach(g2, outside)
        c = _cell(target)
        ok(bool(s3[c[1]][c[0]]), f'utvendig omvei via {name}siden til bakgården har 2,00 m fri bredde')
    for s in SPOTS:
        ok(not _grid(wall_rects() + portal_rects() + solid_rects(), .35)[_cell(s['at'])[1]][_cell(s['at'])[0]], f'bruksplass {s["id"]} har 0,35 m klaring')
        ok(room_of(*s['at']) == s['room'], f'bruksplass {s["id"]} ligger i {s["room"]}')
    for s in NPCS:
        ok(not _grid(wall_rects() + solid_rects((s.get('chair'),)), .35)[_cell(s['at'])[1]][_cell(s['at'])[0]], f'figurplass {s["id"]} har 0,35 m klaring')
        ok(room_of(*s['at']) == s['room'], f'figurplass {s["id"]} ligger i {s["room"]}')
    free = _grid(wall_rects() + [f['rect'] for f in sol if f['name'] != 'report_desk'], .27)
    for h in HIDES:
        ok(not free[_cell(h['at'])[1]][_cell(h['at'])[0]], f'skjul {h["id"]} er fritt (0,27 m)')
    ok(len(EXITS) >= 2 and len(HIDES) >= 2, f'{len(EXITS)} utganger og {len(HIDES)} skjul')
    return lines, bad


if __name__ == '__main__':
    lines, bad = rules()
    for l in lines + bad:
        print(l)
    print(f'{len(lines)} OK, {len(bad)} feil')
    sys.exit(1 if bad else 0)
