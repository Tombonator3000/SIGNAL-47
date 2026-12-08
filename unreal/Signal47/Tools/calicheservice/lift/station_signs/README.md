# Stasjonens skilt (`station_signs`)

Skiltene Caliche Motor Service manglet ute (Tom 8. desember 2026: stasjonen mangler «a proper name sign outside the gas station»): et høyt veiskilt med MESA-oval, prisbord og bokstavtavle, navneskiltet CALICHE MOTOR SERVICE på butikkens baldakin med fire svanehalslamper, et veggskilt på verkstedet og småskiltene på forplassen. Alt er eget arbeid, bygd og malt fra tall med fast seed (1986). Ingen kilder utenfra.

Status: se «Kontroll» nederst. Ikke importert i Unreal, ikke sett i spillet.

## Kjøring

```sh
PY=~/scratch-bm/night-20261207/lift/cooler_wall/venv/bin/python   # numpy og Pillow
Q=~/.claude/skills/signal47-nattskift/scripts/q.py
OUT=~/scratch-bm/night-20261207/lift/station_signs/out
python3 signs_geo.py                          # trekanttall og ytre mål uten Blender
$PY signs_paint.py $OUT                       # teksturene, ca. 80 s, uten Blender
$PY soft_preview.py $OUT /tmp/soft            # grovbilder uten Blender (feil vinding vises som hull)
python3 $Q blender -b --factory-startup -P build_signs.py -- $OUT --preview $PWD/preview
python3 make_config.py $OUT                   # Config/Props/caliche_lift/station_signs.json og materials.json
```

Start aldri Blender utenfor køen, og aldri uten `BLENDER_OK`. Maling, telling og grovbilder trenger ikke Blender.

| Fil | Gjør |
|---|---|
| `signs_spec.py` | Mål, tekster, atlasoppsett, plasseringer, `strip`-bokser og ordkontroll. Leses av alle de andre. |
| `signs_lib.py` | Atlas (skyline-pakking) og geometrihjelpere uten bpy. |
| `signs_paint.py` | Maler de tre tekstursettene og de to tegnatlasene med numpy. |
| `signs_geo.py`, `signs_bulbs.py` | Geometri og UV som rene lister (LOD0, LOD1, veiskiltets LOD2), tegnbrikkene og brikkeplassene. |
| `build_signs.py` | Blender: mesh, materialer, FBX, måling, tilbakelesing, `.blend` med skiltene på plass. |
| `preview_signs.py` | Blender: forhåndsvisninger med Toms stasjon som kulisse, og prøven av `strip`-boksen. |
| `soft_preview.py` | Grovbilde uten Blender. |
| `make_config.py` | Skriver `station_signs.json` og `materials.json` med målte tall. |
| `import_station_signs.py`, `materials.json` | Import i Unreal etter fellesregelen. Ikke kjørt. |

## Akser og pivot

Three-verden: x øst (veien ved x 8000), y opp, z sør. Sørgående trafikk kjører mot +z i feltet x 7998,2 og har stasjonen på høyre hånd. Blender: X = bylokal x, Y = minus bylokal z, Z opp, som i de tidligere bølgene.

Hvert skilt er modellert i sin egen ramme: bredden langs +X, forsiden (side A) mot -Y, Z opp. Det settes på plass med en yaw om Z (Blender, mot klokka sett ovenfra). Etter FBX-import er Unreal-yaw lik minus Blender-yaw. Yaw 0 ser mot sør, yaw 90 ser mot øst (veien). Pivot per mesh står i tabellen under og i JSON-fila (`parts[].pivot`).

## Hva som kommer ut

Trekanttall er målt i Blender (`out/build_report.json`). LOD1 ligger i egne filer (`<navn>_LOD1.fbx`), veiskiltet har også `_LOD2.fbx`.

| Mesh | LOD0 / LOD1 / LOD2 | Pivot | Spor |
|---|---|---|---|
| `SM_CalicheLift_SignPole` | 7 030 / 1 772 / 368 | bakken i stolpens akse | `M_CalicheLift_StationSignPole`, `M_SignFaceLit`, `M_SignPriceLit`, `M_SignReaderLit`, `M_SignBulbA`, `M_SignBulbB`; UCX_01 (fot) og UCX_02 (stolpe) |
| `SM_CalicheLift_SignCardBracket` | 356 / 224 | stolpens akse i armens høyde | `M_CalicheLift_StationSignSmall` |
| `SM_CalicheLift_SignCardShingle` | 108 / 12 | midt på kroklinja (skiltet henger under) | `M_CalicheLift_StationSignSmall` |
| `SM_CalicheLift_SignFascia` | 592 / 218 | på baldakinens tak under tavlas forside, midt på | `M_CalicheLift_StationSignFascia` |
| `SM_CalicheLift_SignGooseLamp` | 740 / 223 | flensen på tavlas topplist | `M_CalicheLift_StationSignFascia`, `M_GooseLens` |
| `SM_CalicheLift_SignBayWall` | 232 / 10 | veggflaten bak skiltets midte | `M_CalicheLift_StationSignFascia` |
| `SM_CalicheLift_SignTopperSelf`, `...TopperFull` | 192 / 44 | kalesjens himling over skiltets midte | `M_CalicheLift_StationSignSmall` |
| `SM_CalicheLift_SignNoSmoking` | 192 / 44 | som over | `M_CalicheLift_StationSignSmall` |
| `SM_CalicheLift_SignAirWater` | 172 / 14 | stolpens fot; UCX_01 | `M_CalicheLift_StationSignSmall` |
| `SM_CalicheLift_SignHours` | 110 / 10 | veggflaten bak platas midte | `M_CalicheLift_StationSignSmall` |
| `SM_CalicheLift_SignRestrooms` | 110 / 10 | som over | `M_CalicheLift_StationSignSmall` |
| `SM_CalicheLift_SignTireFrame` | 276 / 72 | bakken under midten; UCX_01 | `M_CalicheLift_StationSignSmall` |
| `SM_CalicheLift_SignDigit_<tegn>` (12 stk.) | 10 | brikkas midte, på baksiden | `M_SignDigitLit` |
| `SM_CalicheLift_SignLetter_<tegn>` (48 stk.) | 10 | brikkas midte, på baksiden | `M_SignLetterLit` |

Budsjett: veiskiltet 7 030 av 15 000. Resten 3 272 av 12 000 (hvert mesh talt én gang; svanehalsen står fire ganger, altså 5 496 på skjermen). Med alle 108 brikkeplassene fylt kommer 1 080 trekanter i tillegg på veiskiltet.

### Veiskiltet

9 m høyt, sett nedenfra og opp:

- rund betongfot (r 0,28 m, 0,42 m over bakken og 0,30 under), understøp, rund flens med seks ankerbolter, mutre og skiver, seks knekter og sveis;
- stålstolpe Ø 0,30 m, med luke (1,0 m), skiltbryter i grå boks med to stroppeband og rør opp fra bakken (vestsiden, mot forplassen);
- kortskiltet WE HONOR på en arm mot vest (egne mesh, kan svaie);
- en gul lyspil som peker inn på forplassen, 11 pærer på hver side i to grupper (det blinkende elementet: slike piler sto ved hver veikant i 1986);
- bokstavtavle 2,60 x 1,10 m, tre linjer med 15 løse bokstaver i skinner;
- prisbord 2,60 x 1,50 m: REGULAR, UNLEADED og DIESEL (pumpenes tre farger), tre tallbrikker per sort og et fast 9/10;
- MESA-ovalen 3,40 x 2,20 m, innvendig belyst, hvelvet plast i rød stålring.

Under hver kasse ligger to kanaljern med U-bolter rundt stolpen, og hver kasse har hengsler og lås på østenden.

### Navneskiltet

Skiltmalt ståltavle 7,20 x 0,90 m i tre plater på vinkeljernsramme, fire stolper og fire skråstag ned i baldakinens tak. Teksten er CALICHE MOTOR SERVICE i rødt med svart skygge, MESA-merket i hver ende og linja GROCERY - ICE - GAS - OIL under. Fire svanehalslamper med grønn emaljeskjerm står på topplista og lyser tilbake på tavla (ett mesh, fire forekomster; pæra er sporet `M_GooseLens`).

### Småskiltene

SELF SERVE og FULL SERVE henger fra kalesjens himling over hver sin pumpe, NO SMOKING / STOP MOTOR mellom dem. FREE AIR / WATER står på en U-profilstolpe på øya. RESTROOMS med pil og en timeplate står ved inngangsdøra. TIRE SALE / FLATS FIXED er en håndmalt bukk i kryssfiner ved verkstedhjørnet. Verkstedveggen har et blikkskilt med LUBRICATION, TIRES, BATTERIES.

## Plasseringer

Alle tall står i `station_signs.json` (`placements`) i three-verden, bymeter og stasjonslokalt, med begrunnelse. Kort:

| Skilt | Three-verden (x, y, z) | Yaw | Hvorfor |
|---|---|---|---|
| Veiskilt | 7993,15 / 4,25 / 2042,0 | 0 | Der dagens GAS/DIESEL-skilt står i spillet. Gangblokka og trafikkodens boks (0,56 m) gjelder allerede en fot av denne størrelsen. Flatene ser nord og sør: sørgående trafikk møter side B først, nordgående ser side A forbi kalesjens østkant. |
| Kortarm og kortskilt | 7993,15 / 7,03 / 2042,0 og 7992,65 / 6,955 / 2042,0 | 0 | Armen peker vest, bort fra veien. Underkant 2,0 m over bakken. |
| Navneskilt | 7983,67 / 9,15 / 2071,55 | 90 | Står på baldakinen over butikkfronten, 8 cm bak forkanten, midt på. Ingenting på bakken. |
| Svanehalser | fire, se JSON | 90 | På tavlas topplist, x -2,7, -0,9, 0,9 og 2,7 m langs tavla. |
| Verkstedskilt | 7982,625 / 7,95 / 2086,45 | 90 | På veggpillaren sør for rulleporten. |
| Timeplate | 7983,025 / 6,90 / 2068,02 | 90 | Ved dørens låsside, i øyehøyde fra trappa. |
| RESTROOMS | 7983,025 / 7,47 / 2068,21 | 90 | Over timeplata; pila peker mot døra. |
| SELF SERVE | 7989,75 / 8,7558 / 2052,4 | 0 | Fra himlingen over pumpa; leses langs kjørefeltene. |
| FULL SERVE | 7989,75 / 8,7558 / 2057,6 | 0 | Samme over den andre pumpa. |
| NO SMOKING | 7989,75 / 8,7558 / 2055,0 | 0 | Mellom pumpene. |
| FREE AIR / WATER | 7989,75 / 4,7275 / 2061,7 | 90 | På øya mellom sørsøylen og luftstolpen. |
| Dekkbukk | 7984,6 / 5,296 / 2079,8 | 20 | Ved hjørnet mellom butikk og verksted, vest for alle kjøreruter. Settes på bakken. |

### Kjøreruter og gangveier

Lest fra `S47MidnightTraffic.cpp` (bare lest):

- **In1** svinger inn øst for stolpen. Kurven går gjennom x 7996,9 ved z 2042, så en lastebils side er ved 7995,6. Kassene rekker til x 7994,45 og henger fra 3,7 m.
- **In2** går over forplassen ved z 2037 og inn i butikkfeltet (x 7986,05). Nærmeste punkt er 2,6 m vest for kortskiltet.
- **In3**, **Out1**, **Out2** og vindusplassen går over forplassen mellom z 2058 og 2084 øst for x 7986. Dekkbukken står på x 7984,6.
- Trafikkodens hindringsboks for stolpen (7992,87 til 7993,43, 2041,72 til 2042,28) og gangblokka i `town.json` (stasjonslokalt 9,526 til 10,086, -23,187 til -22,627) passer den nye foten uendret.
- Luft- og vannstolpen står på øya. Skiltene under kalesjen henger 3,1 m over øya.

Dekkbukken og luftstolpen har UCX-boks; får de gangkollisjon, trenger de egne rektangler i `town.json`.

## Lys

Alle lysende spor er fargekartet ganget med `EmissiveFactor` (`materials.json`), som `M_CalicheLift_CanopySignLit`.

| Spor | Hva | Styrke i Blender |
|---|---|---|
| `M_SignFaceLit` | MESA-ovalens to flater | 2,2 |
| `M_SignPriceLit` | prisbordets to flater | 1,9 |
| `M_SignReaderLit` | bokstavtavlas to flater | 1,9 |
| `M_SignDigitLit` | tallbrikkene (hold lik prisbordet) | 1,9 |
| `M_SignLetterLit` | bokstavbrikkene (hold lik tavla) | 1,9 |
| `M_SignBulbA`, `M_SignBulbB` | pilas pærer, annenhver | 9,0 |
| `M_GooseLens` | svanehalsens pære | 14,0 |

Styrkene er satt etter Blender-bildene og må stilles i spillet. Skal skiltene følge flomlysplanen og strømbrudd, må integrasjonen lage MID per spor og gange faktoren.

Pila blinker når koden bytter styrken på `M_SignBulbA` og `M_SignBulbB` omtrent to ganger i sekundet. Døde lysrør er malt inn: ett bak ovalens side A, ett bak tavlas side A og ett bak prisbordets side B.

Svanehalsene lyser ikke av seg selv på tavla. JSON-fila gir fire punkt med retning for spotlys (`emission.lights_for_the_game.gooseneck_spots`).

## Tall og bokstaver for koden

Materialene fra `import_recipe.material()` har ingen UV-forskyvning. Derfor er hvert tegn sitt eget lille mesh (10 trekanter), og koden bytter mesh per plass. JSON-fila gir alle plassene i veiskiltets ramme og i three-verden (`digits.places`, `letters.places`).

**Tallene.** 3 sorter x 3 plasser x 2 sider = 18 plasser. Atlas `T_CalicheLift_SignDigits` er 1024 x 512 med 6 x 2 ruter:

```
0 1 2 3 4 5
6 7 8 9 _ -      (_ er blank)
```

Brikka er 0,24 x 0,36 m. Standard er blank-8-9, blank-9-4 og blank-9-2 (89,9, 94,9 og 92,9 cent, pumpeøyas priser). Første plass er blank fordi prisene i 1986 lå under en dollar. Regel: aldri 4 fulgt av 7 i en rad, og aldri 4 over 7 i samme kolonne.

**Bokstavene.** 3 linjer x 15 plasser x 2 sider = 90 plasser. Atlas `T_CalicheLift_SignLetters` er 2048 x 1024 med 12 x 4 ruter:

```
A B C D E F G H I J K L
M N O P Q R S T U V W X
Y Z 0 1 2 3 4 5 6 7 8 9
_ . , ! ? & - ' / $ ¢ :
```

Brikka er 0,15 x 0,225 m, delingen 0,16 m. Standardmelding: HOT COFFEE 35¢ / ICE COLD POP / CLEAN RESTROOMS, hver linje midtstilt. En tom plass har ingen brikke. Meshnavn: `SM_CalicheLift_SignLetter_A` osv.; tegnene heter `Blank`, `Period`, `Comma`, `Bang`, `Query`, `And`, `Dash`, `Apos`, `Slash`, `Dollar`, `Cent`, `Colon`.

På side A er brikkene dreid 0 grader, på side B 180. Brikkenes UV er hele ruta, så én brikke og et materiale med UV-forskyvning går også (regelen står i JSON-fila).

## Fjerning fra stasjonsmeshet (`strip`)

Bare veiskiltet krever fjerning.

| Boks | Tar | Materialer |
|---|---|---|
| `old roadside sign (as moved in SM_CalicheBackyard)` x 7991,30 til 7995,00, y 4,10 til 11,80, z 2041,69 til 2042,31 | fot, stolpe, krage, begge kassene med rammer, prisbordets skinner og bokstaver | `M_ConcreteClean`, `M_Galv`, `M_PaintWhite`, `M_PaintRed`, `M_SteelDark`, `M_LetterBlack`, `M_LetterRed` |

Boksen er den `move_roadside_sign()` i `prepare_backyard.py` bruker, flyttet 8,35 m med skiltet. I Toms urørte kilde står skiltet på x 7982,95 til 7986,65 (`strip_in_toms_source`). Stripen må kjøres etter flyttingen, eller med kildeboksen før den.

I tillegg, med bryteren på:

- Skjul meshet til `gasSignFaces` (`SM_CalicheRoadNeon`). `S47CalicheStreet` flytter proxyen `world.town.proxies.gasSign` til komponentens bounds, så komponenten må bestå eller proxyen settes til x 7993,15, z 2042,0.
- De to røde lysene til `gasSignFaces` passer ikke et hvitt og rødt plastskilt. Gjør dem varmhvite eller slå dem av med bryteren.
- L-07 (`s47.look.GasPhoto.Neon`) styrer materialene `RoadNeonBlue` og `RoadPricePanel`. Det nye skiltet har ikke dem.
- `S47Caliche.cpp:329` («GAS. DIESEL. No brand, just the words.») og `S47Looks.cpp:218` beskriver det gamle skiltet. Tekstene må endres hvis MESA-skiltet blir stående.

Valgfritt (`strip_optional`): den malte linja CALICHE SERVICE på veggen under baldakinen. GROCERY blir stående. Uten denne stripen står navnet to steder: gammel veggmaling under baldakinen og det nye skiltet over.

## Tekstursett

| Sett | Størrelse | Tetthet |
|---|---|---|
| `T_CalicheLift_StationSignPole_*` | 4096 x 4096 | 512 px/m; kassenes kanter og ovalens ring 435 px/m |
| `T_CalicheLift_StationSignFascia_*` | 2048 x 2048 | 512 px/m; verkstedskiltet 384 px/m |
| `T_CalicheLift_StationSignSmall_*` | 2048 x 2048 | 1024 px/m; dekkbukken 768 px/m |
| `T_CalicheLift_SignDigits_*` | 1024 x 512 | 711 px/m |
| `T_CalicheLift_SignLetters_*` | 2048 x 1024 | 1138 px/m |

Hvert sett har `_BC`, `_N` (OpenGL), `_N_DX` (grønn snudd, den `materials.json` bruker), `_R` og `_M`. AO og skitt er malt inn i fargekartet.

## Slitasje med årsak

- **Ovalen:** side A ser mot sør og er solbleket; plasten er gulnet; skitt har rent ned fra ringens overkant; silt og døde insekter ligger innvendig langs bunnen; fugleskitt renner fra toppen. Side B har et steinsprang med sprekker og et manglende flak der et lysrør synes; østre plate er byttet og hvitere.
- **Bokstavtavla:** hvitere felt der bokstaver har stått i årevis; side A har en sprukket plate nede i øst, rammehjørnet er bøyd ut der steinen traff, og bunnlista på side B henger i to skruer.
- **Kassene:** støv og fugleskitt på toppen, rust ved dreneringshullene i bunnen, renner fra skjøtene på endene. Et gammelt reir ligger på prisbordet i le av stolpen.
- **Stolpen:** krittet hvit lakk, tynnest på solsiden; rust som kryper opp fra sveisen med blærer; rustrenner under luka, stroppebandene og kortarmens klammer; en støtfangerstripe ned til stålet på veisiden; teip og skyggen av et oppslag mot forplassen.
- **Foten:** forskalingsrørets spiral, støpeskjøt, avslått kant, rust fra de seks boltene, hvite malingsdrypp fra da stolpen ble malt, sprut fra bakken og et hundehjørne mot forplassen.
- **Navneskiltet:** malingen er bleket av morgensola, mest på de to gamle platene (nordplata er byttet og en tone lysere); lakken slipper langs bunnfalsen og plateskjøtene med rust under; rust renner fra skruene; fugleskitt under hver lampearm.
- **Småskiltene:** emaljen er slått av i kantene og rundt skruene; skiltene under kalesjen har eksos og døde møll, ikke regn; dekkbukken har mistet malingen langs veden nederst, der den står i væta.

## Avvik fra briefen

- **Samme sted som dagens skilt.** Briefen ber om et veiskilt i forplassens veihjørne. Jeg har satt det der dagens GAS/DIESEL-neonskilt står, fordi kjøreruter, gangblokk og trafikkboks allerede gjelder det punktet. Det betyr at neonskiltet må vike når bryteren er på (se over).
- **Tegn som egne mesh**, ikke én quad per plass, fordi fellesmaterialet mangler UV-forskyvning.
- **UV-overlapp:** små dobbeltsidige skilt viser samme malte felt på begge sider. Bolter, stropper, rammer, stolper og rør bruker delte trimfelt. Store lesbare flater har unik UV.
- **Ingenting er bakt.** Kartene er malt fra tall i hver flates egne meter. Normalkartet er helningen av malte høyder (ganget med 2).
- **LOD1** er 26 prosent for veiskiltet og mellom 4 og 63 prosent for resten (flate plater blir 10 trekanter).
- **Timeplata står på veggen ved døra**, ikke på dørbladet: den løftede inngangsdøra har allerede OPEN 6 AM - 10 PM innenfor glasset. Tekstene er like.
- **NO SMOKING henger fra himlingen:** kalesjesøylen har allerede en liten emaljeplate med samme tekst.
- **Ingen CC0-underlag** er brukt.

## Det integrasjonen må gjøre

1. Legg `station_signs` i `ORDER` i `lift/import_lift.py` og i `LIFT_PARTS` i `prepare_backyard.py` (`('station_signs', 'StationSigns')`; `strip` er en liste med `min_three_world`, `max_three_world` og `materials`, som for `canopy`).
2. Ny bryter `s47.look.GasModels.StationSigns`. Ved 1: vis alle plasseringene i JSON-fila, skjul `gasSignFaces` sitt mesh og det strippede gamle skiltet. Ved 0: `SM_CalicheOld_StationSigns` og neonskiltet som i dag.
3. Sett tall- og bokstavbrikker på plassene (`digits.places`, `letters.places`) og bytt mesh etter pris og melding. Kontroller 47-regelen før visning.
4. Fire spotlys ved svanehalsene, og eventuelt rektangellys ved veiskiltets flater.
5. Blink pila (bytt `M_SignBulbA` og `M_SignBulbB`).
6. Stasjonen er felles for Night Shift, Dead Air County og grunnspillet. Skal skiltene stå i de andre modusene, må samme stripe gjøres for `gas_station_Station`, der skiltet står urørt på x 7984,80.
7. Kontroller grønnkanalen i skrålys etter import, og veiskiltets høyde over bakken (pivot y 4,25 er anslått fra forplassens kant; foten går 0,30 m ned).

## Kontroll

Siste bygg 8. des 12:48 (`out/run1.log`), etter siste endring i `signs_geo.py`. `make_config.py` kjørt etterpå (konfig og `materials.json`).

- `out/build_report.json`: trekanttall per LOD og spor, mål, UV-dekning og `fbx_read_back` (alle FBX lest tilbake: samme trekanttall, spor og mål, `fbx_read_back_all_same` = true). Budsjett: veiskiltet 7 030 av 15 000, resten 3 272 av 12 000.
- UV: de store lesbare flatene har unik UV (navnetavla 0 overlappende texler; veiskiltet 7 753 av 8,6 millioner, der kanter møter trimfelt). Delte trimfelt og tosidige småskilt er med vilje.
- `out/strip_check.json` og loggen: stripeboksen tar fot, stolpe, krage, kasser og bokstaver (M_ConcreteClean 72, M_Galv 48, M_PaintWhite 24, M_PaintRed 96, M_SteelDark 72, M_LetterBlack 4 352, M_LetterRed 1 176 trekanter), ingen flate ligger over kanten av boksen. Prøvd på Toms urørte kilde med kildeboksen, ikke på `SM_CalicheBackyard`.
- Tekst: `signs_spec.py` stopper bygget på «47» og ordlista; standardprisene er 89, 94 og 92.
- Jeg har sett på alle ni forhåndsvisningene (se under).

## Kollisjon og ganglinjer

- UCX: veiskiltets fot og stolpe, luft- og vannstolpen, dekkbukken. Alt annet henger over hodehøyde eller ligger flatt på en vegg.
- Veiskiltets fot står i dagens gangblokk og i trafikkodens hindringsboks; ingen endring.
- Luft- og vannstolpen står inne i øyas blokk 0; ingen ny blokk.
- Dekkbukken (x 7984,25..7984,95, z 2079,45..2080,15) står vest for alle kjøreruter (trafikkoden holder biler ute av x < 7984,5 mellom z 2064 og 2090). Skal spilleren ikke gå gjennom den, trengs ett nytt rektangel i `town.json`. Rektangelet står i `station_signs.json` under `collision.walk_blocks`.
- Frihøyder: veiskiltets kasser 3,7 m, skiltene under kalesjen 3,1 m over øya, kortskiltet 2,0 m.

## Forhåndsvisninger (`preview/`)

Blender (Eevee), Toms stasjon som kulisse med stripen brukt, ikke spillet.

- `road25_day`, `road25_night`: 25 m sør på veien, sørgående felt. MESA-ovalen, prisbordet og tavla leses; pila lyser oransje om natta.
- `road8_day`: 8 m. Priser 89 / 94 / 92 og meldingen HOT COFFEE 35¢ / ICE COLD POP / CLEAN RESTROOMS leses.
- `fascia_pumps_day`, `fascia_pumps_night`: fra pumpene. Navnetavla og svanehalsene står på baldakinen.
- `door_day`: RESTROOMS og timeplata ved døra.
- `toppers_day`: SELF SERVE, NO SMOKING og FULL SERVE under kalesjen.
- `bay_day`: verkstedskiltet og dekkbukken.
- `pole_base_day`: foten, bryterboksen og kortskiltet WE HONOR.

## Svakt

- Navnetavla er vanskelig å lese fra pumpene: den står høyt og ses nesten fra siden. Om natta lyser svanehalsene ikke på tavla i forhåndsvisningen (spotlysene er ikke satt der); i spillet trengs de fire spotlysene fra JSON-fila, ellers er tavla mørk.
- Dekkbukken står 0,5 m øst for tønna i Toms gangblokk 4 (x 7983,07..7983,73, z 2079,07..2079,73) og ser tett ut i `bay_day`; de overlapper ikke. Spilleren går øst om den.
- Kortskiltet henger tett inntil stolpen; kortarmen er kort.
- Lysstyrkene er satt etter øyet i Blender og må stilles i spillet.
- Ikke importert og ikke sett i Unreal.

## Ikke gjort

- Unreal er ikke startet. `import_station_signs.py` er skrevet etter `import_canopy.py`, men ikke kjørt.
- Ingen kode er endret. Bryteren, innkoblingen, brikkene og stripen er integrasjonens.
- Stripen er ikke prøvd mot `SM_CalicheBackyard`.
