"""Materialplasser for lensmannskontoret (M_TR_Sheriff_*). Ren Python: brukes av build.py (Blender-materialer til forhåndsvisning) og
skrives som sheriff-materials.json (radformatet til Tools/fieldintegration/import_recipe.py:material) til Unreal-importen.

Teksturstier er relative til utmappa (~/Assets/townremodel-20261118/sheriff/), slik skjemaet krever: make_textures.py lager de egne
kartene der og kopierer inn de av prosjektets kart som brukes (textures/).
Kilder: TOM = Toms basefargeteksturer (Docs/Design/World/Textures_20261112, ImageGen 12. november 2026, prosjektets egne),
TB = prosjektets prosedyrale kart med normal og ruhet (Tools/townbuildings/textures), OWN = make_textures.py i denne mappa.
"""
PRE = 'M_TR_Sheriff_'
TEX = 'textures/'
TOM_SRC = 'Docs/Design/World/Textures_20261112/'
TB_SRC = 'unreal/Signal47/Tools/townbuildings/textures/'


def M(color, rough=.8, metal=0.0, tex=None, scale=1.0, tint=None, emit=None, strength=0.0, alpha=1.0, two=False, pbr=None, src=None, want=None):
    return dict(color=color, rough=rough, metal=metal, tex=tex, scale=scale, tint=tint, emit=emit, strength=strength, alpha=alpha, two=two, pbr=pbr, src=src, want=want)


def tom(path, color, rough=.8, metal=0.0, scale=1.0, tint=None, want=None):
    return M(color, rough, metal, TEX + 'tom_' + path.replace('/', '_') + '.png', scale, tint, src='TOM:' + path, want=want)


def tb(name, tint, rough=.8, metal=0.0, scale=1.0, want=None):
    return M(tint, rough, metal, TEX + 'tb_' + name + '_base_color.png', scale, tint, pbr=name, src='TB:' + name, want=want)


def own(name, color, rough=.8, metal=0.0, scale=1.0, tint=None, **kw):
    return M(color, rough, metal, TEX + 'T_Sheriff_' + name + '.png', scale, tint, src='OWN', **kw)


WARM, COOL = (1.0, .78, .52), (.90, .96, 1.0)
PH = 'Poly Haven (CC0) '
MATS = {
    # skall
    'Stucco': tom('town/stucco_beige', (.62, .50, .36), .93, want=PH + 'plastered_wall_04: normal + ruhet'),
    'StuccoTrim': tom('town/stucco_white', (.66, .60, .50), .9, scale=.5, tint=(.86, .80, .68), want=PH + 'plastered_wall_04: normal + ruhet'),
    'StuccoJoint': M((.30, .24, .17), .95),
    'StainDecal': own('Stain', (.2, .16, .11), .95, alpha=.99, want='dekalmateriale (translucent)'),
    'Coping': tom('saro/concrete_floor', (.42, .40, .37), .9, scale=.5, want=PH + 'concrete_wall_008: normal + ruhet'),
    'Concrete': tom('saro/concrete_floor', (.40, .38, .35), .92, scale=.4, want=PH + 'concrete_floor_02: normal + ruhet'),
    'RoofTar': tom('town/roof_tar', (.10, .10, .10), .95, scale=.33, want=PH + 'asphalt_02: normal + ruhet'),
    'SteelSash': M((.035, .07, .05), .5, .4, want=PH + 'green_metal_rust: ruhet'),
    'Bars': M((.045, .045, .05), .55, .7, want=PH + 'rusty_metal_02: ruhet blandet inn'),
    'ExitPaint': tb('MetalPaint', (.20, .23, .20), .6, .2),
    'CoolerPaint': tb('MetalPaint', (.40, .42, .38), .6, .3),
    'Galvanized': tom('saro/galvanized', (.5, .53, .55), .5, .8, want=PH + 'rusty_metal_02 blandet inn ute'),
    'SignPaint': M((.03, .035, .03), .7),
    'SignBand': M((.035, .075, .055), .6, want='malt puss-/blikkbånd, slitt i kantene'),
    'SignLetter': M((.70, .64, .46), .45, .3, want='malt aluminium, lett krakelert lakk'),
    'BarRust': M((.23, .09, .035), .9, .2, want=PH + 'rusty_metal_02'),
    'RoofPatch': M((.035, .035, .04), .55, want='blank takbek i skjøtene'),
    'StarGold': M((.62, .45, .14), .38, 1.0),
    'FlagCloth': own('Flag', (.6, .6, .6), .9, two=True),
    # bærende og flater inne
    'Plaster': tom('homes/stucco_cream', (.66, .62, .52), .9, scale=.4, tint=(.92, .92, .88), want=PH + 'beige_wall_001: normal + ruhet'),
    'PlasterDado': tom('saro/wall_panel', (.36, .42, .36), .6, scale=.4, tint=(.80, .84, .80), want='blank oljemaling: lav ruhet, normal som Plaster'),
    'BlockPaint': tom('saro/block_int', (.55, .55, .48), .85, scale=.5, want='normal fra blokkfugene i samme bilde'),
    'CeilingTile': tom('saro/ceiling_tile', (.72, .70, .62), .95, scale=1 / 1.2, want='normal fra hullmønsteret'),
    'FloorVCTTan': tom('school/vct_school', (.50, .42, .30), .5, scale=.74, want='ruhetskart med slitebaner mot dørene; normal fra fugene'),
    'FloorVCT': tom('saro/vct_floor', (.45, .42, .36), .55, scale=.74, want='ruhetskart med slitebaner; normal fra fugene'),
    'FloorConcrete': tom('saro/concrete_floor', (.36, .35, .33), .8, scale=.4, tint=(.85, .85, .85)),
    'FloorTile': tom('town/tile_green_cream', (.7, .65, .45), .35, scale=1.25),
    'WallTile': tom('town/tile_green_cream', (.7, .65, .45), .3, scale=1.25),
    'CeilingStain': own('WaterStain', (.35, .26, .15), .95, alpha=.99, want='dekalmateriale (translucent): vannskjolder på himlingsplater'),
    'Scuff': own('Scuff', (.1, .09, .08), .9, alpha=.99, want='dekalmateriale (translucent): slitemerker på gulv og dørblad'),
    'DoorWood': tb('Wood', (.30, .17, .09), .6, scale=.7, want=PH + 'wood_table_001'),
    'EntryWood': tb('Wood', (.20, .105, .05), .55, scale=.7, want=PH + 'dark_wood (mørk, slitt tredør)'),
    'DarkWood': tb('Wood', (.11, .06, .033), .5, want=PH + 'dark_wood'),
    'WoodPanel': tb('Wood', (.27, .15, .075), .58, scale=.22, want=PH + 'wood_table_001 (finér, 4 x 8-plater)'),
    'PanelGroove': M((.035, .02, .012), .8),
    'DeskWood': tb('Wood', (.36, .21, .10), .5),
    'Threshold': M((.5, .5, .48), .4, 1.0),
    'FixtureWhite': M((.74, .73, .68), .5),
    # gjenstander
    'ShelfMetal': tb('MetalPaint', (.23, .26, .22), .55, .3, want=PH + 'green_metal_rust: ruhet for slitasje'),
    'CabinetGrey': tb('MetalPaint', (.33, .34, .32), .55, .3),
    'LockerGreen': tb('MetalPaint', (.16, .24, .20), .5, .3),
    'RackGrey': tb('MetalPaint', (.19, .21, .21), .5, .3),
    'ConsoleGrey': tb('MetalPaint', (.14, .17, .155), .45, .3),
    'TxEnamel': tb('MetalPaint', (.21, .27, .235), .45, .3),
    'PanelBlack': M((.018, .018, .02), .4, .2),
    'PanelGrey': M((.30, .31, .31), .45, .4),
    'DarkMetal': M((.03, .03, .035), .5, .6),
    'Metal': M((.55, .55, .56), .35, 1.0),
    'Aluminium': M((.72, .72, .74), .3, 1.0),
    'Brass': M((.55, .38, .14), .35, 1.0),
    'Copper': M((.5, .25, .12), .4, 1.0),
    'Bakelite': M((.012, .012, .012), .35),
    'Rubber': M((.01, .01, .01), .9),
    'Paper': M((.72, .67, .54), .9),
    'Manila': M((.62, .50, .30), .85),
    'TapeBrown': M((.10, .05, .03), .3),
    'Felt': M((.05, .12, .07), .95),
    'Cardboard': M((.40, .29, .17), .9),
    'Ivory': M((.78, .74, .62), .4),
    'CreamEnamel': M((.74, .71, .60), .3),
    'Porcelain': M((.85, .85, .82), .15),
    'Mirror': M((.8, .8, .8), .03, 1.0),
    'Laminate': M((.55, .47, .30), .4),
    'LabelRed': M((.5, .05, .03), .6),
    'VinylSeat': M((.07, .11, .085), .5),
    'LeatherBrown': M((.16, .08, .045), .45),
    'Upholstery': own('Swatch', (.5, .5, .5), .9, two=True, want='fargekart 8 x 8 (tekstil, vinyl, blader); stoffnormal i motoren'),
    'UpholsteryRed': M((.33, .10, .07), .9),
    'CoatCloth': tb('Cloth', (.12, .10, .07), .95),
    'KhakiCloth': tb('Cloth', (.42, .36, .24), .95),
    'GrilleCloth': tb('Cloth', (.2, .15, .08), .95),
    'Blind': M((.70, .66, .52), .5, .3),
    'ClockFace': M((.85, .83, .75), .5),
    'Leaf': M((.05, .14, .04), .6, two=True),
    'Terracotta': M((.45, .2, .1), .9),
    'Cork': own('Cork', (.45, .30, .17), .95),
    'Prints': own('Papers', (.8, .78, .7), .8, two=True, want='trykkark 3 x 2: trykk, etterlysninger, oppslag, fylkeskart, flagg'),
    'Wanted': own('Wanted', (.8, .76, .64), .85),
    'Notices': own('Notices', (.8, .78, .7), .85),
    'TileYellowed': tom('saro/ceiling_tile', (.62, .55, .38), .95, scale=1 / 1.2, tint=(.86, .76, .52)),
    'Traffic': own('Traffic', (.1, .09, .08), .9, alpha=.99, want='dekalmateriale (translucent): gangspor i gulvet'),
    'CountyMap': own('Map', (.75, .72, .6), .8),
    'BinderSpines': own('Spines', (.5, .45, .38), .75, scale=.5),
    'FolderTabs': own('Folders', (.62, .52, .34), .85, scale=1.0),
    'Glass': M((.62, .72, .70), .05, alpha=.14, two=True, want='glass med skittlag i alfa'),
    'WireGlass': M((.55, .62, .58), .2, alpha=.45, two=True, want='trådglass: rutenett i alfa'),
    # lysende plasser som spillet styrer
    'Plastic': own('Swatch', (.5, .5, .5), .6, want='fargekart 8 x 8 (ensfargede småflater: plast, papir, papp, porselen); utseendeløftet legger familie Plastic'),
    'MetalSwatch': own('Swatch', (.5, .5, .5), .38, 1.0, want='fargekart 8 x 8 (blanke og mørke metaller)'),
    'EquipGrey': own('Swatch', (.5, .5, .5), .5, .3, want='fargekart 8 x 8 (lakkert stål: skap, rack, konsoll); hamret lakk som normal i motoren'),
    'GlowReception': own('Lens', (.9, .95, 1.0), .5, scale=1.0, emit=COOL, strength=4.0),
    'GlowCorridor': own('Lens', (.9, .95, 1.0), .5, emit=COOL, strength=4.0),
    'GlowDispatch': own('Lens', (.9, .95, 1.0), .5, emit=COOL, strength=4.0),
    'GlowOffice': own('Lens', (.9, .95, 1.0), .5, emit=COOL, strength=4.0),
    'GlowRecords': own('Lens', (.9, .95, 1.0), .5, emit=COOL, strength=4.0),
    'GlowWC': M((1.0, .9, .75), .5, emit=WARM, strength=4.0),
    'GlowCorridorBad': own('Lens', (.9, .95, 1.0), .5, emit=COOL, strength=4.0),
    'DeskLampOffice': M((1.0, .9, .75), .5, emit=WARM, strength=4.0),
    'DeskLampRecords': M((1.0, .9, .75), .5, emit=WARM, strength=4.0),
    'DeskLampNight': M((1.0, .9, .75), .5, emit=WARM, strength=4.0),
    'DoorLampGlow': M((1.0, .9, .7), .4, emit=(1.0, .78, .5), strength=4.0),
    'SignLampGlow': M((1.0, .9, .7), .4, emit=(1.0, .8, .55), strength=4.0),
    'MeterGlow': own('Meter', (.85, .75, .5), .4, emit=(1.0, .82, .5), strength=1.5),
    'PilotGlow': M((1.0, .4, .1), .4, emit=(1.0, .42, .1), strength=3.0),
    'PilotGreen': M((.2, 1.0, .3), .4, emit=(.2, 1.0, .35), strength=3.0),
    'LineLamp': M((1.0, .85, .5), .4, emit=(1.0, .8, .4), strength=2.0),
}
# Glødeplasser spillet styrer: plass -> gruppe (kontraktens glow)
GLOW_GROUPS = {'GlowReception': 'room:reception', 'GlowCorridor': 'room:corridor', 'GlowDispatch': 'room:dispatch', 'GlowOffice': 'room:office',
               'GlowRecords': 'room:records', 'GlowWC': 'room:wc', 'GlowCorridorBad': 'always', 'DeskLampOffice': 'room:office', 'DeskLampRecords': 'always',
               'DeskLampNight': 'always', 'DoorLampGlow': 'night', 'SignLampGlow': 'sign', 'MeterGlow': 'always', 'PilotGlow': 'always', 'PilotGreen': 'always',
               'LineLamp': 'always'}
# ---------- runde 2, utseendeløft: få plasser per del ----------
# Ensfargede småflater samles i fire plasser som leser fargen fra et fargekart (T_Sheriff_Swatch, 8 x 8 ruter): hver flate får
# UV midt i sin rute. Trykk samles i ett ark (T_Sheriff_Papers, 3 x 2). Navnene på de sammenslåtte plassene:
SWATCH_GROUPS = {   # NB: 'Upholstery' i lista under er den gamle røde stoffargen (UpholsteryRed)
    'Plastic': ['Bakelite', 'Rubber', 'Paper', 'Manila', 'Cardboard', 'TapeBrown', 'Ivory', 'Porcelain', 'Laminate', 'LabelRed', 'Blind', 'ClockFace', 'Terracotta',
                'FixtureWhite', 'SignPaint', 'SignLetter', 'RoofPatch', 'BarRust', 'PanelGroove'],
    'MetalSwatch': ['Metal', 'Aluminium', 'Brass', 'Copper', 'DarkMetal', 'Threshold', 'StarGold', 'Bars', 'SteelSash', 'Galvanized'],
    'EquipGrey': ['ShelfMetal', 'CabinetGrey', 'LockerGreen', 'RackGrey', 'ConsoleGrey', 'TxEnamel', 'ExitPaint', 'CoolerPaint', 'PanelBlack', 'PanelGrey', 'CreamEnamel', 'SignBand'],
    'Upholstery': ['UpholsteryRed', 'CoatCloth', 'KhakiCloth', 'GrilleCloth', 'Felt', 'Leaf', 'VinylSeat', 'LeatherBrown'],
}
SWATCH = {}            # gammel plass -> (ny plass, rutenummer)
for _slot, _names in SWATCH_GROUPS.items():
    for _n in _names:
        SWATCH[_n] = (_slot, len(SWATCH))
ATLAS = {'Prints': (0, 1), 'Wanted': (1, 1), 'Notices': (2, 1), 'CountyMap': (0, 0), 'FlagCloth': (1, 0)}      # gammel plass -> rute (kolonne, rad nedenfra) i T_Sheriff_Papers
ATLAS_N = (3, 2)
ALIAS = {'Coping': 'Concrete', 'WallTile': 'FloorTile', 'TileYellowed': 'CeilingTile'}
GLASS = ('Glass', 'WireGlass')
SWATCH_N = 8


def swatch_uv(idx):
    return ((idx % SWATCH_N + .5) / SWATCH_N, 1 - (idx // SWATCH_N + .5) / SWATCH_N)


DECALS = ('StainDecal', 'Scuff', 'CeilingStain', 'Traffic')


def texture_sources():
    """(kilde relativt til repo-roten, filnavn i textures/) for prosjektkartene som skal kopieres inn i utmappa."""
    out = {}
    for m in MATS.values():
        s = m['src'] or ''
        if s.startswith('TOM:'):
            out[TOM_SRC + s[4:] + '.png'] = m['tex'][len(TEX):]
        elif s.startswith('TB:'):
            for k in ('base_color', 'normal', 'roughness'):
                out[TB_SRC + f'{s[3:]}_{k}.png'] = f'tb_{s[3:]}_{k}.png'
    return out


def rows():
    out = []
    for name, m in MATS.items():
        r = dict(name=PRE + name, base_color_linear=list(m['color']) + [1], metallic=m['metal'], roughness=m['rough'], specular=.3,
                 uv_scale=round(m['scale'], 4), emission=list(m['emit'] or (0, 0, 0)) + [1], emission_strength=m['strength'],
                 textures={}, texture_tint_linear=list(m['tint'] or (1, 1, 1)) + [1])
        if m['tex']:
            r['textures']['base_color'] = m['tex']
            if m['pbr']:
                r['textures']['normal'] = TEX + 'tb_' + m['pbr'] + '_normal.png'
                r['textures']['roughness'] = TEX + 'tb_' + m['pbr'] + '_roughness.png'
                r['normal_strength'], r['normal_convention'] = .3, 'DirectX'
            s = m['src']
            r['source'] = ('Toms ImageGen-teksturer 12.11.2026 (prosjektets egne): ' + s[4:] if s.startswith('TOM:') else
                           'prosjektets prosedyrale kart (Tools/townbuildings/make_textures.py): ' + s[3:] if s.startswith('TB:') else
                           'Tools/townremodel/sheriff/make_textures.py (prosedyralt, egne)')
        if m['want']:
            r['wants'] = m['want']
        if m['alpha'] < 1:
            r['alpha_mode'], r['opacity'], r['alpha'] = 'translucent', m['alpha'], m['alpha']
            if name in DECALS:
                r['opacity_from_base_color'] = True
        if m['two']:
            r['two_sided'] = True
        out.append(r)
    return out
