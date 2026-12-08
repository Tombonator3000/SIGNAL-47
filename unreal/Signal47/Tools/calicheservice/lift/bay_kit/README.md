# bay_kit: verkstedets løse utstyr

Bølge 5 (8. desember 2026), Caliche Night Shift. Egne mesh for det som står langs veggene i verkstedet: oljefat, fatpumpe, spilloljepanne, spilloljevogn, filleboks, dekkstativ med dekk, boblebalanserer, liggebrett, jekkbukker og det som henger på hullplatene (verktøy, malte omriss, kileremmer, pakninger). Alt er bygd fra tall. Ingen eksterne modeller eller teksturer (se `LICENSE.txt`).

## Ikke modellert, fordi prosjektet har en ekte modell

Oppdraget ba om flere ting som allerede finnes som egne modeller i `/Game/EastWing` (se `INVENTAR.md`, I-06 til I-10 og I-54). De er ikke laget på nytt:

| Bedt om | Bruk i stedet |
|---|---|
| Arbeidsbenk med skrustikke, skuffer og hylle | `SM_EW_MechanicBench` (har skrustikke og skuff), eventuelt `SM_EW_GreenBench` eller `SM_EW_DrawerCabinet` ved siden av |
| Hullplata og skrunøkler/skrutrekkere | `SM_EW_Pegboard` (122 x 122 cm, tre stykker) og `SM_EW_WallTools` |
| Kompressor med slange | `SM_EW_AirCompressor` |
| Slangetrommel på vegg | `SM_EW_HoseReel` |
| Rullende verktøykiste | `SM_EW_RedToolChest` |
| Dekkstabel som eget mesh | `SM_EW_TyreStack` |
| Garasjejekk | `SM_EW_FloorJack` |
| Sikringsskap med rør | `SM_Fab1123_ElectricalBox` står allerede (I-54); rør: `SM_EW_CeilingConduit` |

Følger av dette: skrustikka har ikke kjeften som eget mesh, kompressoren er den stående EastWing-modellen og ikke en liggende tank med remdeksel, og verktøykista har ikke hjul. Oljefatene er modellert selv om `SM_Barrel_02` finnes, fordi den er kjøpt (utenfor Git, kan mangle i en kopi) og ikke kan bære de to oppdiktede merkene. Dekkbytter er ikke laget (balansereren ble valgt).

## Bygg

```sh
V=~/scratch-bm/night-20261207/lift/cooler_wall/venv/bin/python
O=~/scratch-bm/night-20261207/lift/bay_kit/out
$V bay_labels.py $O/labels                                   # trykkark med Pillow, uten Blender
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py blender -b --factory-startup -P build_bay_kit.py -- $O        # ca. 6 min
python3 make_config.py $O                                     # skriver Config/Props/caliche_lift/bay_kit.json fra målt rapport
```

`build_bay_kit.py -- $O geo` hopper over bakingen (2 min, viser prosedyrematerialene). Skriptet bygger, pakker UV, baker tre sett, lager LOD1, eksporterer, leser hver FBX inn igjen og skriver `bay_kit_report.json` og 13 forhåndsvisninger. Siste kjøring: `problems` er tom, alle tilbakelesinger stemmer.

## Meshene

Mål i cm (B x D x H), trekanter målt. Sum LOD0 34559.

| Mesh | Ytre mål | LOD0 | LOD1 | Materiale |
|---|---|---|---|---|
| `SM_CalicheLift_BayDrumA` | 58.8 x 58.8 x 88.0 | 1704 | 596 | `M_CalicheLift_BayOil` |
| `SM_CalicheLift_BayDrumB` | 58.8 x 58.8 x 88.0 | 1704 | 596 | `M_CalicheLift_BayOil` |
| `SM_CalicheLift_BayDrumPump` | 7.3 x 35.9 x 37.6 | 756 | ingen | `M_CalicheLift_BayOil` |
| `SM_CalicheLift_BayDrumPumpCrank` | 12.6 x 3.2 x 18.2 | 216 | ingen | `M_CalicheLift_BayOil` |
| `SM_CalicheLift_BayDrainPan` | 55.2 x 50.9 x 11.8 | 676 | ingen | `M_CalicheLift_BayOil` |
| `SM_CalicheLift_BayOilCaddy` | 40.4 x 49.9 x 80.0 | 1168 | ingen | `M_CalicheLift_BayOil` |
| `SM_CalicheLift_BayOilCaddyFunnel` | 42.0 x 42.0 x 63.3 | 452 | ingen | `M_CalicheLift_BayOil` |
| `SM_CalicheLift_BayRagsBin` | 41.9 x 47.6 x 46.0 | 990 | ingen | `M_CalicheLift_BayOil` |
| `SM_CalicheLift_BayRagsBinLid` | 38.2 x 38.7 x 9.3 | 536 | ingen | `M_CalicheLift_BayOil` |
| `SM_CalicheLift_BayShopRag` | 38.4 x 32.0 x 3.1 | 264 | ingen | `M_CalicheLift_BayOil` |
| `SM_CalicheLift_BayTyreRack` | 157.0 x 55.0 x 180.0 | 1044 | ingen | `M_CalicheLift_BayTyre` |
| `SM_CalicheLift_BayTyre` | 20.8 x 66.0 x 66.0 | 1344 | ingen | `M_CalicheLift_BayTyre` |
| `SM_CalicheLift_BayBalancer` | 52.0 x 52.0 x 84.0 | 2368 | 828 | `M_CalicheLift_BayTyre` |
| `SM_CalicheLift_BayCreeper` | 102.0 x 45.1 x 12.8 | 1504 | 526 | `M_CalicheLift_BayTyre` |
| `SM_CalicheLift_BayJackStand` | 27.0 x 26.8 x 27.5 | 276 | ingen | `M_CalicheLift_BayTyre` |
| `SM_CalicheLift_BayJackStandPost` | 9.2 x 4.4 x 29.7 | 248 | ingen | `M_CalicheLift_BayTyre` |
| `SM_CalicheLift_BayPegBelts` | 109.0 x 6.5 x 96.0 | 3676 | 1286 | `M_CalicheLift_BayWall` |
| `SM_CalicheLift_BayToolBallPeen` | 10.0 x 3.1 x 31.6 | 272 | ingen | `M_CalicheLift_BayWall` |
| `SM_CalicheLift_BayToolMallet` | 11.6 x 6.0 x 32.1 | 136 | ingen | `M_CalicheLift_BayWall` |
| `SM_CalicheLift_BayToolHacksaw` | 43.0 x 2.4 x 12.7 | 120 | ingen | `M_CalicheLift_BayWall` |
| `SM_CalicheLift_BayToolPliersSlip` | 5.8 x 1.3 x 21.2 | 144 | ingen | `M_CalicheLift_BayWall` |
| `SM_CalicheLift_BayToolPliersGroove` | 8.4 x 1.8 x 30.0 | 144 | ingen | `M_CalicheLift_BayWall` |
| `SM_CalicheLift_BayToolPliersNeedle` | 6.1 x 1.4 x 25.3 | 144 | ingen | `M_CalicheLift_BayWall` |
| `SM_CalicheLift_BayToolSnips` | 7.2 x 1.5 x 27.9 | 240 | ingen | `M_CalicheLift_BayWall` |
| `SM_CalicheLift_BayToolWrench` | 3.9 x 0.7 x 27.3 | 156 | ingen | `M_CalicheLift_BayWall` |
| `SM_CalicheLift_BayPegDress` | 105.0 x 4.9 x 114.8 | 2169 | 759 | `M_CalicheLift_BayWall` |
| `SM_CalicheLift_BayTyreRackLoad` | 135.9 x 66.0 x 146.3 | 10752 | 3762 | `M_CalicheLift_BayTyre` |
| `SM_CalicheLift_BayPegToolsSet` | 104.4 x 6.5 x 69.1 | 1356 | ingen | `M_CalicheLift_BayWall` |

LOD1 (35 prosent) finnes bare for mesh over 1 500 trekanter. FBX-ene har ingen UCX; enkle kollisjonsmål står i `placement[].collision` i JSON-fila.

Egne mesh for deler som beveger seg: `DrumPumpCrank` (om lokal X), `RagsBinLid` (hengsel om lokal X), `OilCaddyFunnel` (løftes langs Z, for eksempel under en bil på løfta), `JackStandPost` (løftes langs Z, 2,4 cm per hakk). De åtte verktøyene er egne mesh med pivot i kroken, og finnes også samlet som `PegToolsSet`. `Tyre` er ett løst dekk; `TyreRackLoad` er åtte dekk på plass i stativet.

`PegDress` er krokene, de malte omrissene og blikkskiltet for den midtre hullplata. Den har omriss for åtte verktøy som henger der og fem som mangler (en hammer, to fastnøkler, to skrutrekkere). Tar spillet et verktøy bort, står kroken og omrisset igjen.

## Teksturer

Tre sett i 2048 px, bakt med Cycles fra prosedyrematerialer: BC (sRGB, AO bakt inn), N (OpenGL), N_DX (det `materials.json` peker på), R, M og AO.

| Sett | Tetthet | Dekning | UV-overlapp |
|---|---|---|---|
| `M_CalicheLift_BayOil` | 520 px/m | 52 % | 0.0 |
| `M_CalicheLift_BayTyre` | 560 px/m (stativet 448) | 50 % | 0.0 |
| `M_CalicheLift_BayWall` | 1161 px/m | 38 % | 0.0 |

`TyreRackLoad` og `PegToolsSet` deler UV med `Tyre` og enkeltverktøyene med vilje. Omrissene i `PegDress` ligger delvis oppå hverandre i samme plan; de har samme farge i samme punkt og er holdt utenfor AO-bakingen.

Trykket tekst (engelsk, oppdiktede merker, kontrollert mot forbudte ord og sifre i `bay_labels.py`): ARROYO MOTOR OIL, TRES PIEDRAS GEAR OIL 90, ROTO-FLO, USED OIL DRAIN CADDY, OILY WASTE, CIMARRON HIGHWAY KING (dekkside), USED TIRES, TRU-SPIN BUBBLE WHEEL BALANCER, 3 TON, ZIA BELT & HOSE, SANGRE GASKET SET, RETURN TOOLS TO THE BOARD. Alle strengene står i `preview/label_regions.json`.

## Akser og plassering

Blender: x til høyre sett forfra, -y er fronten, z opp. Etter `import_recipe.import_mesh` er Unreal lokal (x, -y, z) i cm, så fronten er lokal +Y. `yaw_ue` i JSON-fila er `FRotator(0, yaw, 0)` i `S47CalicheLift::Placed()`: 180 for ting som står mot nordveggen, -90 for ting mot vestveggen. Yaw-verdiene er regnet og bare prøvd i et speilet Blender-rom, ikke i motoren.

Plasseringene står i `placement` (stasjonens tre-koordinater, verkstedgulvet 6.158):

| Hva | X, Z | Erstatter |
|---|---|---|
| `PegBelts`, `PegDress` + verktøy | vestveggen X 7973.212, underkant Bay+1.05, Z 2079.48 og 2080.70 | fargede klosser på hullplata |
| `RagsBin` | 7973.45, 2082.75 | nytt (mellom benk og kiste) |
| `JackStand` x 2 | 7973.45, 2085.62 og 7973.47, 2085.93 | nytt (nord for dør 6) |
| `TyreRack` + `TyreRackLoad` | 7974.75, 2087.44 | de tre dekkstablene |
| `Balancer` | 7976.00, 2087.38 | nytt (vest for skapbanken) |
| `OilCaddy` | 7980.50, 2087.36 | nytt |
| `DrumA` med pumpe, `DrumB` med fille | 7981.15 og 7981.80, 2087.42 | det blå fatet |
| `DrainPan` | 7981.15, 2086.86 | nytt (under tuten) |
| `Creeper` | 7979.30, 2083.10 | dagens liggebrett, samme sted |

Fri bredde og ruter står i `routes`: døra til delelageret er uendret (nærmeste bukk 0,39 m nord for karmen), 1,84 m fra dekkene til den nordre løftestolpen, merkene Cover, BellSwitch, FirstAid, Bay, TokenBay og ShopBreaker er frie. Oljepanna stikker 0,35 m lenger ut i nordøsthjørnet enn dagens fat.

## Dette må integrasjonen gjøre

1. Stripe dagens klosser ut av `_Lift`-nettet med boksene i `strip` (fem bokser med materialfilter, de samme som PLAN.md bølge 3B; ikke kjørt, må kontrolleres i `strip.log`). Stasjonen er felles for alle spillmoduser, så dette gjelder bare Night Shift bak bryteren `s47.look.GasModels.BayKit`.
2. Sette inn EastWing-modellene fra tabellen over (forslag til plass i `skipped_existing_models`).
3. Plassere med pivot, ikke med `Prop()`, og ikke overstyre materialet.
4. Måle forsiden på `SM_EW_Pegboard` i motoren: `PegDress` og `PegBelts` har y = 0 på plateflata, og omrissene er bare 0,5 mm tykke.
5. Kjøre `import_bay_kit.py` (skrevet etter `import_yard_bin.py`, ikke kjørt i motoren).

## Kontroll og det som fortsatt er svakt

`preview/01..13_*.png` er Cycles-bilder med de bakte kartene i et speilet rom med verkstedets mål, fra øyehøyde 1,6 m på 4 m og 1,5 m, og nærbilder. De brune platene i bildene er stedfortredere for `SM_EW_Pegboard` og følger ikke med. Ingenting er sett i motoren.

- Tettheten på gulvsettene er 520 til 560 px/m, omtrent halvparten av planens 1024 inne. Tre 2K-sett rekker ikke lenger med to fat og et dekkstativ. Den lille teksten på fatene er uskarp nærmere enn en meter.
- Dekkmønsteret ligger bare i normalkartet; dekkene er glatte i omrisset. Skriften på dekksiden er svak.
- Balansereren, spilloljevogna og filleboksen er dreide former med få påsatte deler. De leses riktig på 4 m, men er enkle på 1,5 m.
- Jekkbukkene har ikke utsparinger i sideplatene, og liggebrettets hjul er grove.
- Verktøyene er flate profiler uten smidde former (tengene særlig), og omrisset for hammeren som mangler har et litt hakkete hode.
- Kileremmene henger stivt og symmetrisk, og ermene er rette esker.
- Slitasjen er prosedyral: avskalling nederst og på kanter, renner og støv på flater som vender opp. Den er ikke plassert for hånd etter hvor hver ting faktisk tas i.
- UV-pakkingen fyller bare 38 til 52 prosent av arkene.
- Fillen er ensidig.
