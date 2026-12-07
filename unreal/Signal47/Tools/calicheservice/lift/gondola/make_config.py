#!/usr/bin/env python3
"""Skriver Config/Props/caliche_lift/gondola.json og materials.json fra gondola_spec og metrics.json.
Bruk: python3 make_config.py UTMAPPE"""
import json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gondola_spec as G

OUT = sys.argv[1]
metrics = json.load(open(os.path.join(OUT, 'metrics.json')))['meshes']
m0, m1, atlas, PL, PXM = G.layout()
r4 = lambda v: [round(x, 4) for x in v]
tw = lambda p: [round(p[0] + 8000.0, 4), round(p[1], 4), round(p[2], 4)]      # bylokal -> tre-verden

runs = {}
for R in 'ABC':
    r = G.RUNS[R]
    o = G.run_origin(R)
    name = 'SM_CalicheLift_GondolaRun_' + R
    hx = (G.GXE - G.GXW) / 2
    inst = []
    for mod, pos, yaw in G.run_instances(R):
        inst.append(dict(mesh=mod, at_three_world=tw(G.to_town(R, pos)), yaw_blender_deg=yaw, yaw_unreal_deg=-yaw))
    runs[R] = dict(
        mesh=name, lod1=name + '_LOD1', collision='UCX_%s_01' % name,
        at_town=r4(o), at_three_world=tw(o), yaw_unreal_deg=0,
        top_over_floor=r['top'], overstock_surface_over_floor=round(r['top'] + 0.03, 3),
        tris=metrics[name]['tris'], tris_lod1=metrics[name + '_LOD1']['tris'], size_m=metrics[name]['size'],
        texture_tint_linear=r['tint'],
        footprint_town=dict(x=[G.GXW, G.GXE], z=[round(r['z0'] - 0.03, 3), round(r['z1'] + 0.03, 3)]),
        collision_box_town=dict(x=[G.GXW, G.GXE], z=[round(o[2] - 0.478, 3), round(o[2] + 0.478, 3)], y=[G.FLO, round(G.FLO + r['top'] + 0.03, 4)]),
        walk_rect_station_local=[-8.124, -5.574, round(r['z0'] - 0.03 - 2064.907, 3), round(r['z1'] + 0.03 - 2064.907, 3)],
        deck_levels_over_floor=dict(south=r['south'], north=r['north'], west_cap=r['west'], east_cap=r['east']),
        strip=dict(materials=['M_ShelfCream', 'M_Channel', 'M_Pegboard'], keep=['M_Goods', 'M_Cardboard', 'M_PackWhite', 'M_BagOrange', 'M_PackGold', 'M_CanTop', 'M_GlassBrown', 'M_GlassGreen', 'kortmaterialene'],
                   box_three_world=dict(min=tw((G.GXW - 0.012, G.FLO - 0.005, r['z0'] - 0.04)), max=tw((G.GXE + 0.012, G.FLO + r['top'] + 0.055, r['z1'] + 0.04)))),
        instances=inst, decks=G.decks(R))

mods = {}
PIV = {'Base': 'gulvet, midt under ryggen', 'Upright': 'gulvet, stolpens midte', 'Back': 'gulvet, seksjonens midte',
       'EndCap': 'gulvet, midt i løpets endeplan; +Y (Blender) peker ut fra løpet', 'Shelf': 'bakkantens midte i enhetens startplan, Z = 0 er dekkets overside; +Y (Blender) ut mot gangen'}
for name in sorted(m0):
    kind = next(k for k in ('EndCap', 'Upright', 'Back', 'Base', 'Shelf') if k in name)
    mods[name] = dict(lod1=name + '_LOD1', tris=metrics[name]['tris'], tris_lod1=metrics[name + '_LOD1']['tris'],
                      size_m=metrics[name]['size'], min_m=metrics[name]['min'], max_m=metrics[name]['max'], pivot=PIV[kind])

cfg = dict(
    name='gondola', cvar='s47.look.GasModels.Gondola', master_cvar='s47.look.GasModels',
    unreal_dir='/Game/CalicheService/Lift/Gondola',
    source='unreal/Signal47/Tools/calicheservice/lift/gondola/build_gondola.py',
    out_dir='~/scratch-bm/night-20261207/lift/gondola/out',
    units='meter; FBX: 1 enhet = 1 m (FBX_SCALE_UNITS), forward -Y, up Z',
    axes='Blender X = bylokal +x, Blender Y = bylokal -z, Blender Z = opp. Etter FBX-import: Unreal X = x, Y = z (speilet Blender-Y), Z = opp. yaw_unreal_deg = -yaw_blender_deg.',
    three_world='x = bylokal x + 8000, y = høyde, z = bylokal z (som placement.json three_world)',
    floor_y=G.FLO, floor_y_game=5.446,
    material=dict(slot='M_CalicheLift_Gondola', row='materials.json',
                  textures=dict(base_color='T_CalicheLift_Gondola_BC.png', normal_opengl='T_CalicheLift_Gondola_N.png', normal_directx='T_CalicheLift_Gondola_N_DX.png',
                                roughness='T_CalicheLift_Gondola_R.png', metallic='T_CalicheLift_Gondola_M.png'),
                  size_px=G.TEX, px_per_m=PXM, px_per_m_undersides=PXM / 2,
                  tint='TextureTint (MID) per løp fra runs.<R>.texture_tint_linear; A lysest, B mest beige, C mellom'),
    use='Enklest: de tre ferdige løpene (runs.<R>.mesh, yaw 0, én UCX-boks hver). Modulene (modules + runs.<R>.instances) er de samme flatene som egne mesh, til instansering eller når hyller skal flyttes.',
    facing_grid=dict(facing_width=G.FACING_W, facings_per_deck=G.FACINGS, facing_depth_shelf=0.39, facing_depth_base=0.41, facing_depth_cap_shelf=0.25, facing_depth_cap_base=0.27,
                     rule='Facing k (0..7) har midten i first_facing_front_left_* + along * (k + 0.5) * facing_width; varen står med forkanten på den linja og går inn langs -out. top_y er dekkets overside.',
                     price_strip=dict(height=0.032, top_over_deck=0.0018, centre_below_deck=0.015, in_front_of_facing_line_shelf=0.0235, paper_height=0.021,
                                      note='Skinna sitter på hvert dekks forkant, også bunndekket. Papirfeltet er 21 mm høyt og ligger 2 mm inne i skinna.')),
    stock_display=dict(run='C', cap='east', decks=['C-E-L0', 'C-E-L1', 'C-E-L2'], heights_over_floor=[0.12, 0.44, 0.76], aim_x_three_world=7977.62,
                       cap_shelf_front_x_town=round(G.GXE - G.CAP + 0.03 + G.D_CAP, 3), cap_base_front_x_town=G.GXE),
    lod=dict(files='egne *_LOD1.fbx (import_recipe.import_lod_same_frame)', screen_sizes=[1.0, 0.3],
             note='LOD1 er ca. 20 % av LOD0: hullradene er skåret geometri i LOD0 og bare malt i LOD1; silhuetten er lik.'),
    collision=dict(type='én UCX-boks per løpsmesh, 2.49 x 0.956 m, fra gulv til toppdekk', modules='ingen UCX; bruk løpets boks eller gangrektanglene i town.json'),
    runs=runs, modules=mods,
    files=sorted(f for f in os.listdir(OUT) if f.endswith(('.fbx', '.png', '.blend'))))
dst = os.path.normpath(os.path.join(HERE, '../../../../Config/Props/caliche_lift/gondola.json'))
json.dump(cfg, open(dst, 'w'), indent=1, ensure_ascii=False)

rows = [dict(name='M_CalicheLift_Gondola', base_color=[1, 1, 1, 1], roughness=0.5, metallic=0.0, specular=0.5, normal_strength=1.0,
             texture_tint_linear=[1, 1, 1],
             textures=dict(base_color='T_CalicheLift_Gondola_BC.png', normal='T_CalicheLift_Gondola_N_DX.png',
                           roughness='T_CalicheLift_Gondola_R.png', metallic='T_CalicheLift_Gondola_M.png'),
             note='import_recipe.material() setter flip_green_channel = False, derfor DirectX-kartet (N_DX). T_CalicheLift_Gondola_N.png er samme kart i OpenGL (+Y) som planen ber om.')]
json.dump(rows, open(os.path.join(HERE, 'materials.json'), 'w'), indent=1, ensure_ascii=False)
print('skrev', dst, 'og materials.json;', sum(len(r['decks']) for r in runs.values()), 'dekk,', sum(len(r['instances']) for r in runs.values()), 'forekomster')
