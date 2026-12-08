# janitor_kit: renholdssettet ved trappa og i vaskerommet

Bølge 5, 8. desember 2026. Eget arbeid, laget fra tall, går i Git. Ikke koblet inn: integrasjonen leser denne fila og `Config/Props/caliche_lift/janitor_kit.json` (alle tall under står også der).

Settet erstatter fire ting Tom pekte på i bilde 2 og i vaskerommet: den røde sylinderen (I-03), den gule sylinderen med pinne (I-02), kassevasken (I-16) og pinnekrysset (I-18, I-50). I tillegg kommer hyllevarene (I-17), en kost og et gulvskilt.

Bare Night Shift, bak bryter. Stasjonen er felles for Dead Air County og grunnspillet: der skal Toms bakte brannslukker, FIRE-skilt og bøtte stå som i dag.

## Mesh

Alle heter `SM_CalicheLift_JK_<navn>`. Sett A er `M_CalicheLift_JanitorA`, sett B er `M_CalicheLift_JanitorB`. Hvert mesh har ett materialspor.

<!-- TABELL -->
| Mesh | Hva | Sett | LOD0 | LOD1 | Mål x, y, z (m) | px/m |
| --- | --- | --- | --- | --- | --- | --- |
| AmmoniaJug | salmiakkanne | B | 352 | 198 | 0.127, 0.090, 0.254 | 824 |
| BleachJug | klorkanne | B | 352 | 198 | 0.158, 0.112, 0.294 | 823 |
| CleanserCan | skurepulverboks | B | 80 | 40 | 0.075, 0.075, 0.126 | 830 |
| ExtBracket | veggbrakett: skinne, gaffel, sal og spennbånd | A | 356 | ingen | 0.131, 0.159, 0.370 | 979 |
| Extinguisher | 10 lb pulverapparat: sylinder, ventil, klem- og bærehåndtak, splint med ring, slange, horn, måler, kontrollkort, etikett | A | 1976 | 714 | 0.235, 0.140, 0.494 | 1346 |
| FireSign | veggskilt FIRE EXTINGUISHER | A | 6 | ingen | 0.200, 0.002, 0.280 | 1500 |
| Mop | garnmopp med skaft | A | 5098 | 1395 | 0.314, 0.206, 1.506 | 798 |
| MopBucket | gul bøtte på fire hjul med bærebøyle | A | 1876 | 1012 | 0.494, 0.340, 0.385 | 926 |
| MopSink | gulvvask i terrazzo med sprutplate, servicekran, slange, tappekran og kobberrør | B | 2134 | 875 | 0.860, 0.631, 1.341 | 812 |
| MopWater | vannflaten (spor M_MopWater) | eget | 29 | ingen | 0.433, 0.288, 0.000 | 5795 |
| MopWringer | wringer i stål som henger på bøttekanten | A | 302 | 214 | 0.220, 0.300, 0.185 | 901 |
| PadBox | eske stålull | B | 44 | ingen | 0.115, 0.075, 0.050 | 726 |
| PineCleaner | furuoljeflaske | B | 256 | 174 | 0.090, 0.056, 0.230 | 830 |
| PowderBox | vaskepulvereske | B | 44 | ingen | 0.150, 0.060, 0.210 | 788 |
| PushBroom | skyvekost, bruksstilling | A | 243 | 126 | 0.626, 0.945, 1.261 | 856 |
| PushBroomStored | samme kost satt bort mot vegg | A | 243 | 126 | 0.626, 0.131, 1.571 | 856 |
| SprayBottle | sprayflaske | B | 284 | 122 | 0.068, 0.096, 0.227 | 818 |
| SupplyShelf | to hyller på skinner og knekter | B | 148 | 84 | 0.980, 0.292, 0.660 | 684 |
| ToolRack | brett med tre klyper | A | 146 | ingen | 0.560, 0.057, 0.090 | 895 |
| TowelCarton | kartong tørkeruller | B | 44 | ingen | 0.300, 0.220, 0.200 | 597 |
| WaxCan | gulvvoksdunk | B | 184 | 67 | 0.165, 0.105, 0.272 | 781 |
| WetFloorSign | gult A-skilt | A | 128 | 46 | 0.300, 0.296, 0.626 | 935 |
| WringerLever | wringer-armen (dreier) | A | 214 | 87 | 0.132, 0.028, 0.505 | 948 |

Sum: 14539 trekanter i LOD0 over 23 mesh. LOD1 finnes for 16 av dem og har 5478 trekanter (39 prosent av de samme meshenes LOD0). De andre er små (669 trekanter til sammen) og har ingen LOD1.
<!-- /TABELL -->

Budsjettet i briefen er 12 000 trekanter per objekt. Hele settet er under det for hvert mesh; summen står under tabellen.

## Akser og plassering

* Blender: x mot høyre sett forfra, -y er forsiden (mot rommet), +y mot veggen, z opp. FBX i meter, forward -Y, up Z, som naboene.
* Etter `import_recipe.import_mesh`: Unreal X = Blender x, Y = -Blender y (forsiden er +Y), Z opp, i cm.
* Sett hvert mesh med `SetWorldLocationAndRotation(ToUE(pivot_three_world), FRotator(0, yaw_ue, 0))`. Ikke bruk `Prop()`: den sentrerer og skalerer etter bounding box.
* yaw 0: forsiden mot tre +Z (nord). yaw 180: mot -Z (sør). yaw -90: mot +X (øst).
* Rotasjonene er regnet, ikke prøvd i motoren. Kontroll på første bilde: FIRE EXTINGUISHER og etiketten kan leses fra butikken, slangen henger på apparatets høyre side sett forfra (mot vest), wringeren står på bøttas østende (mot trappa), og kranen i vaskerommet peker ut i rommet.

| Mesh | pivot i tre-verden (X, høyde, Z) | yaw | Erstatter |
| --- | --- | --- | --- |
| Extinguisher, ExtBracket | 7976.30, FLO + 0.62, 2077.776 | 180 | I-03, `gs_shop.py:673..678` (bakt) |
| FireSign | 7976.30, FLO + 1.47, 2077.776 | 180 | FIRE-skiltet, `gs_shop.py:679..680` (bakt) |
| MopBucket, MopWringer, MopWater | 7974.25, FLO, 2077.40 | 180 | I-02, `gs_shop.py:681..686` (bakt) |
| WringerLever | 7974.355, FLO + 0.478, 2077.254 | 180 | ny |
| MopSink | 7965.76, FLO, 2069.43 | -90 | I-16, `DressJanitor()` :236..246 (kuber) |
| SupplyShelf | 7965.76, FLO + 1.459, 2070.12 | -90 | I-17, `DressJanitor()` :247 (kuber) |
| ToolRack | 7967.28, FLO + 1.18, 2066.145 | 0 | I-50, `DressJanitor()` :256..257 (kuber) |
| Mop | 7967.28, FLO, 2066.191 | 0 | I-18, `PlaceMop()` (sylinder og kuler) |
| PushBroomStored | 7967.46, FLO, 2066.145 | 0 | ny |
| WetFloorSign | 7967.95, FLO, 2066.75 (forslag) | 25 | ny |
| flasker og esker | se `placements` i JSON (12 plasseringer av 9 mesh) | -90 minus egen dreining | flaskekubene og `BagBrown` |

FLO er `ShopFloor` = 5.446. Nordveggens panelflate i butikken er 2077.776 (målt i stasjonskilden). Vaskerommets vegger er regnet fra `Shell()`: vest 7965.76, sør 2066.145. Dagens kuber står 4 til 5 cm ut fra de planene (karets bakkant 7965.80, krokbrettet 2066.196). Se på første bilde om karet, sprutplata og brettet sitter i veggen; har veggen en kledning, flyttes pivot ut tilsvarende.

Nye mål mot de gamle:
* Brannslukkeren er et 10 lb pulverapparat: 12,7 cm i diameter, 49 cm høy med ventil. Bunnen står på samme høyde som den gamle (FLO + 0.62), aksen 9,0 cm fra veggen (gammel 9,6).
* Skiltet er 20 × 28 cm (gammelt 12 × 20), senter 2 cm høyere.
* Bøtta er 48 × 33 cm og 38,5 cm høy uten wringer (gammel sylinder 38 cm i diameter, 30 cm høy). Wringer-toppen er 50 cm, armens topp 97 cm.
* Karet er en gulvvask: 76 cm langs veggen, 62 cm ut, 30 cm høyt (gammelt kar på bein 78 × 58, kant i 90 cm). Krana sitter 95 cm over gulvet. Sprutplata er 86 × 80 cm fra 32 til 112 cm. Kobberrøret går til 133,5 cm.
* Hylla har samme lengde og høyder som i dag (98 cm, hylletopper FLO + 1.459 og FLO + 1.829), men er 28 cm dyp (gammel 39).

## Bevegelige deler

* **WringerLever**: eget mesh med pivot i akslingen. Dreier om meshets lokale Y. Hvile er som modellert, 12 grader fra lodd mot wringer-enden. Ved press føres håndtakstoppen mot bøttas andre ende, inntil 70 grader. Fortegnet på pitch er ikke prøvd i motoren.
* **MopWater**: eget mesh, materialspor `M_MopWater` (ingen kart, vektorparameteren `Color` og skalarene fra oppskriften). Koden lager en MID og farger fra rent (0.030, 0.045, 0.040) mot skittent (forslag 0.11, 0.085, 0.045). Flaten ligger 27,0 cm over gulvet og er 3 mm større enn karet der, så den kan senkes inntil 4 cm uten glipe. Skjul den når bøtta er tom. Innsiden av bøtta har malt kalkrand og skittent felt under 27 cm.
* **Mop**: eget mesh, pivot under mopphodet, skaftet rett opp (1,505 m). Grepsmerke 0,95 m opp. Hjemme i midtre klype på brettet. I bøtta: `mop_in_bucket` i JSON gir pivot og skaftretning i tre-verden; bruk `FRotationMatrix::MakeFromZ(S47Three::DirToUE(retning))`. Garnet ligger da under vannflaten og innenfor bøtteveggene (målt i forhåndsvisningen, ikke i motoren).
* **MopBucket** med **MopWringer**: samme pivot og transform. Bøtta kan trilles eller bæres som én ting.
* **PushBroom** og **PushBroomStored**: samme kost i to stillinger. `PushBroom` står på busta med skaftet 38 grader bakover (for bruk og for å lene mot en vegg: skaftenden når 0,90 m bak pivot). `PushBroomStored` står med skaftenden i gulvet og hodet opp mot veggen.
* **Extinguisher** er eget mesh fra braketten, så apparatet kan tas ned senere. Splint, ring og kontrollkort er del av apparatet (ikke egne mesh).

## Strip (bare butikken)

Tre rader i `strip` i JSON, i tre-verdenens meter, samme form som `counter.json` (`what`, `box_three_world_m`, `materials`). `prepare_backyard.py` må få `("janitor_kit", "ShopKit")` i `LIFT_PARTS` og lese radene som for `counter`.

| Rad | Boks (x, y, z) | Materialer | Flater i kilden |
| --- | --- | --- | --- |
| brannslukker med brakett | 7976.16..7976.44, FLO+0.58..FLO+1.20, 2077.57..2077.80 | M_ExtRed, M_Black, M_SteelDark | 90 |
| FIRE-skiltet | 7976.16..7976.44, FLO+1.22..FLO+1.68, 2077.74..2077.80 | M_PaintRed, M_LetterWhite | 205 |
| bøtte, vann, moppstrimler, skaft | 7974.02..7974.47, FLO-0.005..FLO+1.49, 2077.19..2077.768 | M_BucketYellow, M_Brine, M_Mop, M_WoodTop | 162 |

Boksene er prøvd mot `~/Assets/signal47-free/own/gas_station/s47_gas_station.blend` med `strip_check.py` (samme regel som `lift_strip`: alle hjørner og midtpunktet i boksen, materialet i lista). Resultat i `out/strip_check.json`: 90, 205 og 162 flater tatt, ingen flate med de oppgitte materialene krysser en bokskant, ingen ligger igjen innen 15 cm. Åtte `M_Goods`-flater (kileremkortene på hullplata) krysser bøtteboksen og to ligger inni; de står ikke i lista og blir stående. Prøven er gjort mot Toms kilde, ikke mot stasjonen etter `prepare_backyard.py` sine egne kutt: se tallene i `strip.log`.

Vaskerommet har ingenting i stasjonsmeshet. Der byttes kubene i `DressJanitor()` og `PlaceMop()` bak bryteren.

Forslag til brytere (navn fra `play-20261208/PLAN.md`): `s47.look.GasModels.ShopKit` for det som trenger strip, `s47.look.GasModels.Janitor` for vaskerommet.

## Kollisjon

* UCX-boks i FBX for `MopBucket` (0,48 × 0,33 × 0,39) og `MopSink` (karet, 0,76 × 0,62 × 0,30). Resten har ingen.
* Dagens `Block(X-.29, X+.29, Z-.39, Z+.39)` for karet passer fortsatt nesten (nytt fotavtrykk når 3 cm lenger ut). Rektangler i tre-verden står i `collision` i JSON.
* Bøtta sto i Toms kilde som `furn('mop bucket', ...)` 0,40 × 0,40. Det nye fotavtrykket er 0,495 langs veggen.

## Kart

To sett i 2048: `T_CalicheLift_JanitorA_*` og `T_CalicheLift_JanitorB_*`, hver med `_BC`, `_N_DX` (brukes), `_N` (OpenGL), `_R`, `_M`. `materials.json` er tre rader for `import_recipe.material()`. Kartene er malt i numpy fra de samme tallene som meshene, ikke bakt i Blender, så det finnes ikke AO-kart.

Slitasjen har årsak: avskalling der brakettbåndet og klemma gnir på sylinderen, skitt nederst på bøtta og karet, renner fra kanter, kalkrand og skittent felt i vannlinja, mugg og sprut nederst på sprutplata, kalkrenner under kranene, ringer etter flasker på hyllene, mørkt grep på skaftene. Store flater er rolige.

<!-- TETTHET -->
Teksttetthet: sett A 936 px/m i grunnen (lapper fra 328 til 2809, median 936), 81 prosent av atlaset brukt; sett B 819 px/m i grunnen (lapper fra 164 til 1229, median 819), 78 prosent av atlaset brukt. Etikett, måler og kontrollkort på brannslukkeren og skiltet har 1,5 til 3 ganger grunntettheten; undersider og innsider har ned til 0,35.

Målt UV-overlapp utenom delte lapper (piksler av 2048 × 2048, alt er endelokk på rør): Extinguisher 488, MopBucket 216, MopSink 576, WringerLever 160. Speilede UV-flater: 0.
<!-- /TETTHET -->

Lapper som deles med vilje (samme UV flere steder): moppgarnet (fire garnlapper på 38 tråder), hjulene, hylleknektene, klypene på brettet, kranrattene. Endelokk på rør låner farge fra rørenden. `PushBroomStored` bruker samme UV som `PushBroom`. Alt annet har egne lapper uten overlapp; tallene står i `out/metrics.json`.

## Tekst

Alt er engelsk, oppdiktet og kontrollert mot forbudslista i `paint_janitor.py` (`ok()` stopper byggingen). Hele lista står i `printed_text` i JSON. Merkene: REDROCK, HIGH DESERT FIRE & SAFETY, MESA-MAID, MESA BRUSH WORKS, WHITE MESA, ARROYO, PINYON, BLU-VIEW, GRIT-OFF, HI-DESERT, DUNE SUDS, RANGE BOSS, TRI-COUNTY PAPER. De fire siste av dem finnes fra før i `goods/`. Gulvskiltet sier CAUTION / WET FLOOR / MOPPED TONIGHT · WALK SOFT på forsiden og CAUTION / MOPPING IN PROGRESS på baksiden. Skiltet over karet: MOP WATER ONLY / NO GREASE · NO PAINT · NO BAIT.

## Forhåndsvisninger

`preview/*.png`, Eevee 960 × 540, øyehøyde 1,6 m. Veggen og gulvet er enkle flater i omtrent spillets farger, ikke stasjonen.

* `shop_4m`, `shop_ext_1p5`, `shop_bucket_1p5`: butikkoppstillingen på 4 og 1,5 m, med avstandene fra spillet (2,05 m mellom brannslukker og bøtte).
* `close_ext`, `close_ext_top`, `close_bucket`, `close_wetsign`, `close_broom`: nærbilder.
* `jan_4m`, `jan_sink_1p5`, `jan_shelf_1p5`, `jan_rack_1p5`: vaskerommet på 4 og 1,5 m. Brettet står her på samme vegg som karet for å få alt i ett bilde; i spillet står det på sørveggen.
* `close_shelf`, `close_faucet`, `close_mop`: nærbilder.
* `lod1_3m`: alle LOD1 på rekke.

## Svakt

Sett på 1,5 og 4 m fra øyehøyde holder settet. Dette er svakt eller ikke prøvd:

* **Ikke prøvd i motoren:** import, rotasjonene (yaw), LOD-rammene, strip mot den ferdige stasjonen og hvordan metallet ser ut i butikkens lys. `import_janitor_kit.py` er skrevet etter `goods/import_goods.py`, men aldri kjørt.
* **Metall uten refleksjoner blir mørkt.** Wringeren, båndene og karets rustfrie kant har rent metallkart og ser nesten svarte ut i forhåndsvisningen der de speiler et mørkt rom. Blir de svarte i spillet også: senk metallkartet for `steel` og `stainless` i `paint_janitor.py` (MATS) til cirka 0,6.
* **Kostens bust** er én blokk med fibertekstur, uten enkeltbust og uten ujevn underkant. Flat på nært hold.
* **Moppgarnet** er 38 rør med seks sider. Det henger pent, men trådene ligger ikke oppå hverandre som på en våt mopp, og det finnes bare én form (ikke tørr og våt som planen nevnte).
* **Moppen i bøtta:** hodet står i vannflaten og ser ut som en rive ovenfra; garnet skjules av det ugjennomsiktige vannet. Gjøres `M_MopWater` gjennomsiktig, må garnet og bøttebunnen ses på.
* **Wringeren** har hull og presseplate som tekstur, ikke ekte hull, tannstang eller fjær. Armen er et rett rør med gummigrep.
* **Brannslukkeren:** klem- og bærehåndtaket er bøyde plater i to ledd, ikke presset stålprofil. Splinten har ingen plombe. Etiketten dekker 137 grader av sylinderen, så teksten kuttes når man ser den mer enn cirka 30 grader fra siden.
* **Gulvskiltet** er to flate plater uten bærehull og uten ribber.
* **Karet:** risten er tekstur på en lav kuppel, terrazzoen er jevn uten sprekker, og det er ingen varmtvannsbereder (planen nevnte en). Sprutplata har ingen list rundt.
* **Hyllevarene** er ugjennomsiktige (ingen væske synlig), avtrekkeren på sprayflaska er en plate, eskene er rene bokser.
* **Bøttehjulene** er enkle gafler av plater, og alle fire deler samme UV.
* **Ingen AO-kart.** Kontaktskygge mellom delene kommer bare fra spillets lys.
* **Veggplanene i vaskerommet** er regnet fra koden, ikke målt i bilde (se over).
* **Forhåndsvisningen** viser ikke stasjonens vegger, panel eller lys. Sammenligning mot `look/gpt/*/gpt1986.png` er ikke gjort for disse utsnittene; det finnes ingen 1986-mål for trappa eller vaskerommet der.

## Kjøring

```sh
bash run_all.sh            # maler (venv, uten Blender), så ETT Blender-kall gjennom q.py: bygg, kontroll, FBX, alle bilder; så config
bash run_all.sh close_ext  # samme, men bare ett bilde
S47_JK_SKIP_PAINT=1 bash run_all.sh
```

Filer: `jk_core.py` (flater, lapper, pakking), `jk_spec.py` (gjenstandene), `paint_janitor.py` (kartene), `build_janitor.py` og `preview_janitor.py` (Blender), `make_config.py` (JSON og `materials.json`), `jk_place.py` og `strip_check.py` (stripboksene og prøven av dem), `import_janitor_kit.py` (for integrasjonen, ikke kjørt), `sheet.py` (kontaktark).

Utdata i `~/scratch-bm/night-20261207/lift/janitor_kit/out/`: FBX per mesh og LOD1, de ti kartene, `janitor_kit.blend`, `metrics.json`, `paint_report.json`, `texts.json`, `strip_check.json`, `atlas_A.jpg`, `atlas_B.jpg`.

Import: legg `'janitor_kit'` i `ORDER` i `lift/import_lift.py`. `import_janitor_kit.py` følger `goods/import_goods.py` (materialer under `/Game/CalicheService/Lift/JanitorKit/Materials`, LOD1 med `import_lod_same_frame`, Nanite av, rapport i `out/native-import.json`). Mappa ligger under `/Game/CalicheService`, som allerede er i `DirectoriesToAlwaysCook`.
