# Pumpeøya (`pump_island`), MODEL-PLAN punkt 9

Forplassens pumpeøy som eget arbeid: betongøy med stålkant, en mekanisk bensinpumpe fra midten av 1980-tallet (funnet merke: VANTREL), pistol og slange som egne nett, og øyas utstyr (pullert, søppeldunk, vaskestativ, bøtte med nal, papirkasse). Alt bygges fra tall av skriptene her. Ingenting er hentet fra andre spill, kjøpte biblioteker eller Freeforms lisensierte pumpe.

Status: bygd, bakt, eksportert og lest tilbake i Blender 8. desember (trekanter, mål og UV-overlapp er målt, se `build_report.json`). Ikke importert til Unreal og ikke sett i spillet: det gjør integrasjonsagenten.

## Filer

| Fil | Hva |
|---|---|
| `pump_geo.py` | Geometri og UV-kart, ren Python. Brukes av Blender-skriptet, maleren og kontrolltegneren. `python3 pump_geo.py` skriver trekanter og mål. |
| `pump_paint.py` | Maler BC, N, N_DX, R og M rett i UV-kartene (numpy + Pillow, utenfor Blender). Ganger inn `ao_<sett>.npy` når den finnes. |
| `build_pump_island.py` | Blender: nett, vektede normaler, AO-baking, FBX (LOD0 med UCX, LOD1 i egne filer), `build_report.json`, `verify_report.json`, `pump_island.blend`. |
| `preview_pump_island.py` | Blender: sju forhåndsvisninger (Cycles på CPU, 960 x 540, hvert bilde stoppes etter 28 s). |
| `pump_soft.py` | Kontrollbilder uten Blender (z-buffer i numpy), brukt mens Blender var stengt. |
| `make_config.py` | Skriver `Config/Props/caliche_lift/pump_island.json` med mål, pivoter, plassering, merker og `strip`. |
| `import_pump_island.py`, `materials.json` | Import etter felles regel (`lift/import_lift.py`). Ikke kjørt av meg. |
| `run_all.sh` | `mal bygg mal bilder config`. Blender går gjennom `q.py` og venter på `BLENDER_OK`. |

Utdata: `~/scratch-bm/night-20261207/lift/pump_island/out/`. Maleren trenger venv-en `~/scratch-bm/night-20261207/lift/cooler_wall/venv`.

## Nett

Akser i alle nett (Blender): X = tre-verdenens x (øst), Y = minus tre-verdenens z (nord; +z er sør, mot butikken), Z = opp. Etter import er UE lokal (X, Y, Z) = tre (x, z, y), så komponentene settes med `S47Three::ToUE(pivot)` og `FRotator(0,0,0)`. Bruk ikke `Prop()`: den sentrerer og skalerer etter bounding box.

| Nett | Pivot | Materialspor | Trekanter | Budsjett |
|---|---|---|---|---|
| `SM_CalicheLift_PumpIsland` (+ `_LOD1`, 5 UCX) | forplassen midt under øya: tre (7989.75, 4.3415, 2055.0) | `M_CalicheLift_PumpIsland` | 1408 (LOD1 448) | 800 til 1 500 |
| `SM_CalicheLift_Dispenser` (+ `_LOD1`, 1 UCX) | midt i fotavtrykket, på øyas topp | 0 `M_CalicheLift_Dispenser`, 1 `M_CalicheLift_PumpLit` | 4416 (LOD1 1248) | 4 000 til 7 000 |
| `SM_CalicheLift_PumpNozzle` | der tuten henger i hylsa: (0.340, 0.320, 0.900) i pumpas meter | `M_CalicheLift_PumpHose` | 618 | 400 til 800 |
| `SM_CalicheLift_PumpHose` | pumpas pivot (hvilestilling, side øst) | `M_CalicheLift_PumpHose` | 696 | 300 til 800 |
| `SM_CalicheLift_IslandBollard` | nede, midt | `M_CalicheLift_IslandKit` | 398 | 200 til 800 |
| `SM_CalicheLift_TrashDrum` | nede, midt | `M_CalicheLift_IslandKit` | 660 | 200 til 800 |
| `SM_CalicheLift_SqueegeeBucket` | nede, midt | `M_CalicheLift_IslandKit` | 464 | 200 til 800 |
| `SM_CalicheLift_WasherStand` | nede, midt i stolpen | `M_CalicheLift_IslandKit` | 584 | 200 til 800 |
| `SM_CalicheLift_TowelBox` | bak, nede, midt på | `M_CalicheLift_IslandKit` | 310 | 200 til 800 |

Én pumpe brukes på begge plassene. Vestsiden av en pumpe er østsiden dreid 180 grader, så pistol og slange for vestsiden er de samme nettene med yaw 180 (pivotene per side står i JSON-fila under `pumps[].sides`).

### Sorten sitter i teksturen

Briefen ber om REGULAR / UNLEADED. Koden og dagens modell har REGULAR og DIESEL (`AtDiesel` i Freeform, «gallons of regular» i Night Shift). Jeg har derfor levert tre BC-varianter til samme nett, med felles N, R og M:

| Materiale | BC | Krone og sparkesone | Pris |
|---|---|---|---|
| `M_CalicheLift_Dispenser` + `M_CalicheLift_PumpLit` | `T_CalicheLift_Dispenser_BC.png` | rød, REGULAR | 89,9 (koden regner 90 cent) |
| `..._DispenserUnleaded` + `..._PumpLitUnleaded` | `..._Unleaded_BC.png` | blå, UNLEADED | 94,9 |
| `..._DispenserDiesel` + `..._PumpLitDiesel` | `..._Diesel_BC.png` | grønn, DIESEL | 92,9 |

Integratoren velger for pumpa på z 2057,6. JSON-fila foreslår DIESEL fordi Freeform-koden avviser jeepen der.

## Det som er holdt fast fra i dag

- **Øya:** samme omriss (1,60 x 16,80 m, halvsirkler r 0,80, tre x 7988,95 til 7990,55, z 2046,6 til 2063,4), toppen følger forplassen + 0,24 m. Blokk 0 i `town.json` dekker den uendret.
- **Pumpa:** samme sokkel (0,66 x 1,00 m), samme høyde (2,10 m over øytoppen), samme flateplan: hodet x ±0,315, skapet ±0,30, rammens forkant ±0,327, glasset ±0,317 (dagens svarte panel ±0,319). Vinduet er 0,54 x 0,51 m med midten 1,585 m over øytoppen, så Freeforms målerplater (`Face .348`) passer som før.
- **Slangen i koden** (`HoseVisible`) starter inne i hodet og bryter flaten 1,9 cm fra midten av det nye slangeuttaket (flens r 3,6 cm på hodets langside), så kodens slange ser ut til å komme ut av uttaket.
- **Pistolhylsa** står der dagens står (0,32 m fra pumpas midte, 0,88 til 1,085 m over øytoppen), spaken ved siden av.
- **Dunken** står i blokk 6 (0,606 m i diameter mot blokkens 0,66).

Avstanden fra hvert merke til nærmeste nye flate står i JSON-fila under `marks`. Ingen merker er flyttet og ingen har fått noe nytt nærmere enn 0,75 m, bortsett fra vokterens plass (7989.75, 2058.2), som står 0,10 m fra pumpesokkelen i dag også.

## Det integrasjonen må gjøre

1. **Stripe-pass** (`strip` i JSON-fila, fem bokser med materialfilter): REGULAR-pumpa (samme boks som `remove_regular_pump`), den andre pumpa, øya (`M_Concrete`, `M_CurbYellow`), bøttestolpen og den blå dunken. Søylene, oljeboksstativet og luftstolpen skal stå igjen; de står på samme topphøyde.
2. **Plassering** fra `pumps` og `placements` (tre-verdenens meter, yaw om opp-aksen). Øyas pivot er (7989.75, 4.3415, 2055.0).
3. **Mens det fylles** (`EPump::Filling`): skjul hvileslangen og pistolen på den siden, ellers vises de sammen med kodens slange.
4. **Cvar** `s47.look.GasModels.PumpIsland`. Med 0 vises de strippede delene (`SM_CalicheOld_PumpIsland`) som før.
5. **Freeform** bruker i dag den lisensierte pumpa. Skal lift-pumpa inn der, er pivoten `PumpPoint() - (0,1.59,0)`, uten skalering og uten yaw.
6. Høydene i JSON-fila er regnet fra samme høydenett som stasjonens kilde. Kontroller i spillet at øya ikke svever eller synker (spillets `GroundAt` kan avvike noen millimeter); skjørtet går 5 cm under forplassen.

## Teksturer

| Sett | Størrelse | Tetthet | Brukes av |
|---|---|---|---|
| `T_CalicheLift_PumpIsland` | 4096 | 512 px/m | øya |
| `T_CalicheLift_Dispenser` (+ `_Unleaded_BC`, `_Diesel_BC`) | 2048 | 501 px/m; ansikt, lysskilt og skiltplater 1002 px/m | pumpa |
| `T_CalicheLift_PumpHose` | 1024 | 1024 px/m | slange og pistol |
| `T_CalicheLift_IslandKit` | 2048 | 512 px/m (skilt og papirkasse 768) | utstyret |

Hvert sett har `_BC` (sRGB, AO ganget inn), `_N` (OpenGL), `_N_DX` (brukes av `materials.json`), `_R` og `_M`. Ingen UV-overlapp; tallene står i `build_report.json`.

Slitasje med årsak:
- Solkritting på flater mot vest og sør (lav sol kommer inn under taket): lysere, mattere lakk. Vestglasset og vestskiltene er blekere enn øst.
- Bensinsøl renner fra pistolhylsa ned til sokkelen på begge langsider, drypper på øytoppen under pistolen og renner over kanten der.
- Dekkgni og blankslitt stål på øyas kant: mest på nesa mot veien, der bilene kommer inn, og langs pumpene.
- Olje og skitt rundt pumpesokkelen og under oljeboksstativet, rust fra søyleføttenes plater, lysslitt betong der betjenten står.
- Avskalling på pumpas avrundede hjørner og i sparkesonen, håndskitt ved spak og hylse, slangegni under uttaket.

## Avvik og svakheter

- **LOD1 er lavere enn «omtrent halvparten»:** pumpa 28 %, øya 32 %. Silhuetten er den samme; skruer, hengsler, lameller og hjørnesegmenter er tatt ut.
- **Sorten:** briefen sier REGULAR / UNLEADED, spillet har REGULAR og DIESEL. Løst med tre BC-varianter i stedet for å velge (se over).
- **Tallhjulene er tekstur** og står på 00.00 / 00.0. Glasset er ugjennomsiktig (ingen BLEND, ingen Lumen-støy), så det er ingen ekte dybde bak ruta.
- **Pumpa er 2,10 m høy** som dagens, for at vinduet, slangepunktet i koden og Freeforms målerplater skal treffe. En ekte pumpe fra 1986 er oftere 1,5 til 1,9 m; den blir høy ved siden av en spiller på forplassen (øya legger til 0,24 m).
- **Pistolhylsa er kantete** (en støpt hette av seks flater), og pistolen er forenklet. Holder på 1,5 m, ikke i nærbilde.
- **Slangen er stiv:** ett nett i hvilestilling. Koden tegner sin egen slange under fylling.
- **Tettheten på pumpa er 501 px/m**, ikke 512 (atlaset på 2048 ble fullt); ansiktet 1002 px/m.
- **AO:** øya er bakt alene, så det er ingen kontaktskygge under pumper og stolper i BC (spillets lys må gi den). Pumpas AO har avtrykk av hylse, spak og skilt, men ikke av pistol og slange, fordi de kan flyttes.
- **Forhåndsvisningene** er Cycles på CPU i dagslys under et enkelt tak, ikke spillets nattlys. Bildene i første runde var overeksponerte og skjulte slitasjen; lyset ble rettet i runde to. Ingenting er sett i Unreal.
- **Ikke gjort:** padlåsen dagens pistol har («locked for the night»), en egen pullertvariant, og fototeksturer (alt er malt med støy).
- `import_pump_island.py` er skrevet etter `yard_bin` og ikke kjørt.

## Kontroll

`build_report.json`: 0 px UV-overlapp i hvert nett og mellom nettene i samme sett (rastrert i 2048), FBX lest tilbake med riktige mål i meter (`verify_report.json`). `qa/` har rapporten fra `blender-skills/scripts/run_qa.py`. Bilder: `preview/front.png` (fra PumpService-merket, øyehøyde), `trekvart.png`, `ansikt.png`, `hylse.png`, `vest.png`, `nordnese.png`, `oya.png`.

QA-skriptets dom: øya består (`pass: true`). Pumpa får `pass: false` på én regel, «floating/detached part» for takhetta (96 hjørner på z 2,093): den er et eget skall som står oppå kronen uten delte hjørner, altså stablet og ikke svevende. Skriptet varsler også 32 par bak-mot-bak-flater (lamellenes undersider mot skapet) og at laveste punkt er z -0,02 (sokkelen går 2 cm ned i øytoppen med vilje, fordi toppen heller). På hele `.blend`-fila melder det 6 koplanare trekantpar i pumpa og 6 i papirkassa som ikke kommer igjen i FBX-kontrollen; jeg har ikke funnet dem, så se etter flimmer på skiltplatene og papirkassas spalte i spillet. Min dom: SHIP til integrasjon og kritiker i spillet, ikke ferdig sett.
