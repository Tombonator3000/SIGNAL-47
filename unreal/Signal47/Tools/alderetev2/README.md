# Alderete Farm V2: Tripo-skall, to etasjer og to trapper (ALDERETE-V2-20261115)

**Status:** Under arbeid. Standard i spillet fra 19. november (byggeplanens trinn 3 gått i motor, trinn 4 delvis); V1 står til oppryddingen. **Gjelder:** UE 5.8.4, Blender 5.2.2, Freeform-gården. **Sist kontrollert:** 20. november 2026.

Byggeplanens trinn 1 og 2 ([UNREAL_BYGGEPLAN](../../../../Docs/Design/World/AldereteFarmV2/UNREAL_BYGGEPLAN.md), [plantegningen](../../../../Docs/Design/World/AldereteFarmV2/Plantegning.png)). Toms Tripo-eksport fra 15. november er ytre form og tekstur. Planen gir mål, interiør, åpninger og trapper. Tripo-filene og alt som lages av dem, er private og skal aldri i Git. Dette gjelder `.blend`, FBX, teksturer og bilder. Assetene havner i `/Game/Licensed/Tripo20261115/Alderete/`, som er ignorert.

## Filer

| Fil | Hva |
| --- | --- |
| `plan.py` | Planen i tall, uten bpy: vegger per etasje, D01 til D09, frie åpninger, vinduene V01 til V15, T1 og T2, rekkverk, gulvvalg. Alt annet leser herfra. |
| `prepare.py` | Blender, uten rendering. Bruker skallet og bygger egne deler. Eksporterer FBX med UCX og leser målene tilbake fra FBX-ene. |
| `check_plan.py` | Ren Python. Kjører de samme kontrollene som `S47FarmHouseV2::SelfTest`, og sjekker at C++-tabellene for dører og vinduer er lik `plan.py`. |
| `preview.py` | Eevee-bilder fra `.blend`. Rendrer, så det skal kjøres gjennom `q.py`. |
| `cpu_preview.py` | Rask z-buffer på CPU uten renderer: `blender -b <blend> -t 4 --python cpu_preview.py -- ut.png x,y,h mål_x,mål_y,mål_h [linse]`. |
| `import_assets.py` | Unreal-import, med samme FBX-oppskrift som gårdsbyggene (`fieldintegration/import_recipe.py`). Tom kjører den. |

Kilde: `S47_ALDERETE_SOURCE`. Standard er `~/Desktop/SIGNAL 47/3D MODELLER/Tripo-eksport-2026-11-15/Bygg/S47_Alderete_Farm/`. Utmappe: `S47_ALDERETE_OUT`. Standard er `~/Assets/tripo-20261115-unreal/alderete/`, med `Alderete_V2.blend` (samlingen `EDITABLE_ALDERETE_V2`), `Export/` (sju FBX), `textures/`, `previews/`, `alderete-contract.json` og `alderete-materials.json`.

## v1 slik den står (registrert før utskifting)

Planaksen i v1 (`S47FarmHouse.cpp`) har verandaen ved v1 `y=9..11`. V2 har fronten ved `y=0`, og `y_v2 = 9 - y_v1`. Road-koordinatene er de samme.

| Hva | v1 i dag | V2 |
| --- | --- | --- |
| Pivot og plassering | Plan 12 x 9 m, `Road=(104-x, PadY, 216+9-y_v1)`. Gårdsbygget `house` er `SM_Lived_FarmHouse` i road (98, PadY, 220,5), yaw pi. SARO-rammen er `(-24, 0, 300)`. | Samme pivot, yaw og ramme. `SM_Alderete_Shell` er `house`. Struktur, trapper, gangstripe og karmer er egne gårdsbygg (`houseStructure` osv.) på samme pivot. |
| Gulv (`S47FarmWorld::FloorRoad`) | Én flate: `PadY()` er høyeste terreng under pad + veranda pluss 0,18 m, ellers terrenget. `S47FarmBuildings::FloorAt` hopper over huset. | `S47FarmHouseV2::FloorAt` velger etasje etter føttene (`FloorRoad(x, z, RefY)`, som `AS47Props::FloorAt`). `PadY` er uendret. |
| Vegger og kollisjon | `Solids()` er 2D-bokser i lista til lastebilen og gangeren, med møbelbokser fra `build_house.py`. | Gangeren: vegger per etasje som walk-collidere med `MinY/MaxY` (`wall:alderete:*`). Lastebilen: hele huset og T2 som to bokser. Gangeren slipper gjennom dem (`WalkOver`). |
| Dører (`FS47FarmHouseDoors`) | Sju: `south0` er fram, `north0` er bak, i tillegg `hallW0/1`, `hallE0/1` og `bath0`. Ytterdørene er lukket ved start, innerdørene åpne. Overligger 2,05, bladet 2,02. Lagres som `open`. | Ni: D01 er `south0` og D02 er `north0`, med samme hengsel og road-punkt. `d03` til `d09` er nye. D03 og D07 er lukket ved start og har aldri lås. Lagres også som `doors`, så en v1-lagring ikke stenger de nye. |
| Dørløkke og besøk (`S47DoorLoop`, `S47DoorVisit`) | Gjelder ytterdørene `north*/south*`. | Uendret. Bare D01 og D02, så D03 og D07 er alltid frie fluktveier. |
| Lys | Taklampe og pære: `S47FarmLights` ved v1-plan (9,3, 6,6), 2,40 m over gulv. Dagslys: `S47Lived` HouseDay/HouseFill ved v1-rom, 1,5 og 2,25 m. Vindusglød: `S47FarmBuildings::EastWindow` lokalt (6,05, -2,35), 1,5 m. | Står i samme road-punkt. Lampa er i spisestua, V2 (9,3, 2,4), under dekket på 2,55. Vindusglød: med V2 utenfor glasset i V02 (spisestua mot tunet), der østveggen ikke har vindu. |
| Funn (`S47Places`) | `kitchen` (tally book) i road (101,95, 217,75). `backroom` (stol ved vinduet) i road (95,7, 224). | Samme road-punkt. Det blir V2 (2,05, 1,75) i stua og V2 (8,3, 8,0) i kjøkkenet ved D03. Hvilket rom de bør ligge i, avgjøres ved møblering. |
| Fotomål | `HousePhotoPoint`: midten av låven og huset. | Flytter seg litt fordi skallet er høyere. |
| Tun og ankre | Gjerder (30..80, 215..265), trau (76, 251), grind ved road x 21, `HouseOffset` (-310, 0, 0), `HerdOffset` (92, 0, -316). Husets plott er (91, 213)-(105, 226). | Uendret. Plottet er utvidet til x 88,5 for T2 og gangstripa. |
| Dørløkkens gang og nattens grenser | `DoorLoop`: hall `Point(6, 4)`. `FarmNight`: `Point(0,0)..Point(12,9)`. | Samme punkter, som nå er gangen og fotavtrykket i V2. |

## Hva som er bygget

- **Skallet** (`SM_Alderete_Shell`, ett materiale med 4K basecolor). Tripo-mål i normaliserte enheter: vegger x -0,415 / 0,368 og y -0,28 / 0,47, dekke 0,04, takfot 0,52, møne 0,656, verandakant -0,479. De leses på nytt ved hver kjøring og må stemme innenfor 0,02. Skallet strekkes stykkevis til 12 x 9 m med veranda 2 m, takfot 5,50 og møne 6,55. Veggene rettes ut 5 mm utenfor egne yttervegger. Ingenting av skallet ligger inne i huset. Tripo-trappa er fjernet. Det samme gjelder alt utenfor østveggen under takfoten og falske dører og karmer som ligger tett inntil en planåpning. D01, D02, D03 og D07 er skåret gjennom skallet.
- **Struktur** (`SM_Alderete_Structure`, 50 UCX). Dekke plan 01 og dekke plan 02 på 2,80, med utsparing for T1 og fri høyde 2,55 nede. Himling 5,25 gir 2,45 oppe. Yttervegger er 0,30 og innervegger 0,15, med åpningene D01 til D09 og de frie åpningene i gangveggene. Under verandaen ligger betong, og det er et trinn mot tunet.
- **Trapper** (`SM_Alderete_Stairs`, 6 UCX). T1 er massiv innvendig, med rekkverk langs utsparingen oppe. T2 er en utvendig tretrapp med vanger, åpne inntrinn og håndløper. Den har nytt øvre repos (x 12 til 13,64, y 6,30 til 8,05) på bjelker, stolper og rekkverk på 1,05 m, og nedre repos i betong. Gangflatene er rampe-UCX.
- **Gangstripe** (`SM_Alderete_Walk`): grus x 12 til 15 langs østveggen. Gulvet der er max(PadY, terrenget).
- **Vinduer** (`SM_Alderete_Windows`, 16. november, FARM-V2-WINDOWS-20261116). Der skallet har malte vinduer: 13 ekte og 2 blinde. Plan 01 har fem ekte: fronten V01 stue og V02 spisestue, vest V03 stue, baksiden V05 bad og V06 kjøkken over benken med tidsnotatet. Plan 02 har åtte ekte: fronten V07 soverom 1 mot låven og V09 soverom 2 mot tunet, øst V10 soverom 2, vest V11 gang og V12 over T1, baksiden V13 repos, V14 og V15 gang. Blinde med lukket persienne foran hel vegg: V04 (vest nede, T1 bak) og V08 (fronten oppe, ville stått på skilleveggen mellom soverommene). Åpningene er 0,90 m brede og 0,70 til 1,20 m høye, brystning 0,75 til 1,10 nede og 0,50 til 0,85 over gulvet oppe, i plan med de malte vinduene. Skallets vindusøyer er fjernet, ekte åpninger er skåret gjennom skallet, og egen turkis karm dekker hullet (kontrollert med stråler uten glipp). Ramme med losholt og midtpost, glass (`M_Alderete_Glass`, gjennomsiktig og tosidig, ruhet 0,08 og spekulær 0,6, skitt i alfa fra `T_Alderete_GlassDirt`, 0,12 til 0,36), sålbenk ute og inne. Persienne halvt nede i V02 og V09 (én lamell mangler), gardin i V01, V03, V05 (kafégardin) og V07. Ingen kollisjon i meshen: siktstråler går gjennom, gangeren holdes av veggens gangboks.
- **Karmer** (`SM_Alderete_DoorFrames`): turkis rundt alle ni dører. **Dørblad** (`SM_Alderete_DoorLeaf`): enhetskube som `FS47FarmHouseDoors` skalerer, 2,11 m høyt (1 cm opp i overliggeren, se runde 3).

Rammen er mesh (x, y, z) = plan (x - 6, y - 4,5, h). Etter importen blir det UE (100x, -100y, 100z) cm. Spillet bruker road = (104 - x, PadY + h, 216 + y).

## Mål lest tilbake fra eksporten (`alderete-contract.json`)

Målt med stråler mot de re-importerte FBX-ene for struktur og trapper:

| Mål | Krav | Lest |
| --- | --- | --- |
| D07: fri høyde, bredde, terskel | ≥ 2,10, 1,10, 2,80 | 2,10, 1,10, 2,80 (repos 2,80) |
| D03: fri høyde, fri høyde under T2-reposet | ≥ 2,10 | 2,10, 2,74 |
| T1 og T2: opptrinn | 16 à 175 mm | 16 x 0,175 for begge |
| T2: øvre repos dybde x bredde, nedre repos dybde | ≥ 1,40 | 1,75 x 1,64, 1,40 |
| T1: øvre repos dybde | ≥ 1,40 | 1,45 |
| Gulv plan 02 over stua, fri høyde nede og oppe | 2,80, 2,55, 2,45 | 2,80, 2,55, 2,45 |
| Vinduer: åpning i strukturen, første treff utenfra, fri sikt gjennom vegg og skall, karm uten glipp | 13 ekte, 2 blinde | 13 x 0,90 m bred med planens brystning og overkant, glass først i alle 15, fri sikt i alle ekte (1,9 m til innerveggen i V11, ellers over 3 m), 0 glipp |

Trekanter med areal (det Unreal beholder), 16. november: skall 5646 (+60 uten areal), struktur 1080 (89 UCX), trapper 1028, gangstripe 12, karmer 324, vinduer 4848, dørblad 132. Før vinduene: skall 6381 og struktur 612. Utrettingen av skallveggene ga før ~1050 trekanter uten areal (7454 i alt, Unreal beholdt 6402); `prepare.py` løser dem nå opp før eksport.

## Kjørerekkefølge

Fra `unreal/Signal47/Tools/alderetev2/`:

```sh
blender -b -t 4 --python prepare.py              # Blender uten rendering: .blend, FBX, kontrakt (tar under ett minutt)
python3 check_plan.py                            # planen og C++-tabellen, uten motor
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py blender -b ~/Assets/tripo-20261115-unreal/alderete/Alderete_V2.blend -t 4 --python preview.py
```

Import i hovedprosjektet, når ingen editor eller spilltest kjører. Kjøres fra `unreal/Signal47`:

```sh
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py sh -c 'python3 Scripts/unreal_guard.py require-idle && S47_ALDERETE_REPORT="$HOME/scratch-bm/Signal47-alderete/import-$(date +%H%M%S).json" "$HOME/.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PWD/Signal47.uproject" -run=pythonscript -script="$PWD/Tools/alderetev2/import_assets.py" -unattended -nullrhi -nosplash -NoSound "-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0"'
```

Rapporten må ende med `"status": "PASS"`. Den sjekker materialslotter, trekanter, felles origo og akser (bounds mot Blender) og antall UCX. Kjør så `shell_material.py` (samme kommando som dinerens, se fila) og bygg editor og spill som vanlig. **V2 er standard fra 19. nov (ALDERETE-V2-20261119)** når alle sju meshene finnes. `-S47FarmV2Off` eller `-S47AldereteV1` på kommandolinja, eller `s47.FarmV2=0` under `[ConsoleVariables]` i Engine.ini (leses én gang, når gården bygges første gang), gir v1 nøyaktig som før til oppryddingen tar den ut. `-S47FarmV2` gjør ingen skade. Mangler en mesh, står v1.

Materialnavn: `prepare.py` gir delene felles materialer ved navn, og hver FBX bærer dem uten suffiks. Tilbakelesingen leste tidligere alle FBX-ene inn i samme Blender-scene, så Blender kalte trappas materialer `M_Alderete_Concrete.001` og `M_Alderete_Plaster.001`, og kontrakten fikk de navnene (importen feilet på «SM_Alderete_Stairs all materials»). Nå får de forrige delenes materialer et internt navn før neste import, og `prepare.py` stopper hvis et navn ikke er delens eget.

## Kode (C++)

- `S47FarmHouseV2.h/.cpp`: plantabellen (samme tall som `plan.py`), `FloorAt`, `WalkBoxes`, `TruckBoxes`/`WalkOver`, `DoorPlans`, `IsOuter` og `SelfTest`. Selvtesten dekker reserven, D07, opptrinn, repos, gulv over stua og rutene opp T2/inn D07/ned T1/ut D01, tunet/under reposet/inn D03/D05 og soverommene.
- `S47FarmHouse.cpp`: `HasModel`, `Solids`, `DoorPlans` og selvtesten går til V2 når den finnes. Dørene har V2-blad og høyde, collidere per etasje, V2-veggene som walk-collidere og listen `doors` i lagringen.
- `S47FarmWorld`: `FloorRoad(x, z, RefY)`. `S47World::LandY` gir gangerens `FloorY`. `OnLand` slipper gangeren gjennom husets lastebilbokser i SARO.
- `S47FarmBuildings`: V2-skallet som `house` og delene som egne gårdsbygg på samme pivot (`houseWindows` er vinduene), med utvidet plott.
- Vinduspunkter (`S47FarmHouseV2::WindowSpot`): glasset, retning ut og langs veggen, et øye inne og et punkt 1,5 m ute for hvert vindu, med navn som `WindowUpBarn` (soverom 1, øyet på linja mot låvedøra), `WindowUpYard`, `WindowKitchen`, `WindowUpEast`, `WindowStair` og `WindowLanding`; lista står i headeren. Vinduslyset i «Signalet ved Alderete» går forbi `WindowKitchen` ute (`KitchenSweep`, 1,6 m ut, 2,8 m til hver side), så over taket (`KitchenSweepOver`) og videre til låven. Før gikk det langs østveggen, der V2 ikke har vindu.

## Prøvd i motor 19. nov (`claude/alderete-v2-20261119`)

- **Gangprøven** (`-S47Freeform -S47FarmV2RouteTest`, nå uten flagg; isolert `/tmp`-UserDir) går med spillets egen gåer, kollisjon og gulvoppslag: 18 ruter (tun–D01–stue–bryggers–D02 og tilbake, D03 og østgangen begge veier, T1 opp og T2 ned og motsatt, D01 sperret, T1 sperret og begge, huket under T2-reposet og gjennom D03 med lukking i åpningen, stopp midt i T1 og T2), lagring og lasting i plan 02 og retur til bilen. Før rutene: trinnet mellom gangflate og land på hver kant man går over (verandaen, gangstripa, D02, T2-foten; FAIL over 0,30 m, gåerens hoppvakt, og navngitt over 35 mm) og spillankrene `kitchen` (tallyboka) og `backroom` (stolen) på plan 01 med et fritt ståsted innen bruksstrålen. Resultat 19. nov: PASS 28/28 (19 ruter og lastingen, 7 kanter, 2 ankre), 707 m gått på 10 minutter. Kantene har trinn på 0,19–0,25 m (verandaen, gangstripas ytterside og ender, D02 bakdør) og 0 ved T2-foten: under gåerens grense, men over 35 mm; ekte trinn eller terskler der er ikke modellert.
- **Funnet og rettet:** ruta tilbake til bilen gikk rett gjennom hundehuset (`S47FarmDressing`, plan 13, −6,2, fra d124); går nå øst om det. Plan 02 var svart midt på dagen: dagslyset og fyllet (`S47Lived` HouseDay/HouseFill) sto på v1s vinduer og rom, på bakkeplan; nå V2s 13 ekte vinduer og 11 rom i begge etasjer. Takbordene i skallet stakk ned gjennom himlingen i den øvre gangen langs nordveggen (`prepare.py` skjøv hvert hjørne ut for seg); flater inne i huset under himlingen tas nå bort (`shell_inner_faces_removed` i kontrakten, 350). Tripo-albedoen hadde lyse døromramminger ved siden av D01 og D02, et hvitt bånd under takfoten foran og strekkstriper: `M_Alderete_ShellClean` (`shell_material.py`, i Git under `/Game/AldereteV2/Materials`) legger rent stukk på de fire ytterveggenes plan og beholder albedoen på tak, takfot og veranda (teksturparameteren `TripoBC` fylles i spillet fra `/Game/Licensed`, så ingen lisensiert fil refereres fra Git). Der skallet mangler egen vegg (under takfoten foran) syntes strukturens hvite puss; `M_Alderete_StructureClean` gir strukturens ytterflater samme stukk og innsiden v1-husets slitte puss (`T_M_House_Plaster`), og gulvene og undersiden av dekket får v1-husets planker (`M_House_Plank`). Begge tester normalen i meshens egen ramme.
- **Bilder** kl. 08, 15, 18:30 og 23, ute (tunet, østsiden med T2, D07 fra gangstripa, baksiden) og inne (gangen, stua, kjøkkenet, T1, øvre gang, soverom 1), mot det gamle huset (`-S47FarmV2Off`), i `~/scratch-bm/aldv2-pairs/pairs` (utenfor Git) med bildetid og GPU-tid (`frames.csv`). `v2tripo-*` er V2 før rettingene.
- **Oppdraget** (`-S47Freeform -S47MissionAldereteTest`, V2 som standard): PASS 52/52. Første kjøring ga 51/52 (som 16. nov): prøven ventet til skrittscenen var sett, og da hadde radioscenens start nullstilt skrittelleren; den venter nå på de fem skrittene mens scenen går.
- **Ytelse** (bildeprøvens egne målinger, 1600 × 900): V2 og det gamle huset innen ±2,7 ms per bilde i alle 40 par (bildetid og GPU-tid 10–18 ms; enkeltmålinger på 3 s, støy av samme størrelse); `pairs/perf.txt`.
- **Hovedkopien:** skallet er importert på nytt bare i arbeidskopien. Kjør `prepare.py` og `import_assets.py` (kommandoene over) i hovedprosjektet; uten det står takbordene i den øvre gangen igjen. Materialet ligger i Git.

## Runde 2, 19. nov kveld: møbler, lys i vinduene, gangen og plankene

- **Møbler** (`furniture.py`, `furniture_import.py`, `/Game/AldereteV2/Furniture/SM_Alderete_Furnishings`, egne modeller i Git): det gamle husets møbler fra `ArtSource/Lived/house/build_house.py` bygget på nytt stykke for stykke i de samme materialene (`M_House_*`, `M_Farm_*`, `M_Lived_Card`) og satt i V2s rom: stua (sofa, gyngestol, kiste med TV), spisestua (bord og tre stoler, lav kommode, vedovn med rør), kjøkkenet (benk med vask under V06, der tidsnotatet nå ligger på benken; komfyr, kjøleskap, bord med tallyboka og to stoler), badet (servant med speil, toalett), vaskerommet (stålhyller med esker, esker), soverom 1 (jernseng, nattbord, klesskap, kommode med speil), soverom 2 (seng, nattbord, klesskap, kommode) og den øvre gangen (kommode). 28 stykker. `python3 furniture.py --check` holder hvert stykke inne i rommet sitt på etasjens gulv, ute av veggene, dørslagene (1,15 m til hver side av døra), vinduene fra brystningen og opp, dekorsettets ting (`SM_Yard_HouseDressingV2`) og alle gangerens linjer i rutene med radius 0,27, og at `S47AldereteFurnitureRows.inl` er den samme planen. Gangeren holdes av møblene (`S47FarmHouseV2::WalkBoxes`, `furn:*`), bare når meshen er i bygget; selvtesten går rutene med møblene inne og sjekker gulv, vegger og dørslag.
- **Tallyboka** (`S47Places` «kitchen») ligger i V2 på kjøkkenbordet (`S47FarmHouseV2::KitchenTable`, plan 10,7, 5,0). Planens punkt var i stua ved foten av T1, uten bord.
- **Lys i vinduene:** det gamle huset har opplyste glassflater (`M_Farm_WindowLit`) som `S47FarmWorld::ReconcileWindow` slår på om natta. V2 har `SM_Alderete_LitPanes`, fem slike flater bak V01, V02, V03, V05 og V06 nede, vendt utover, uten skygge, synlige fra 18:15 til 06:15. Oppe er mørkt (huset er tomt; oppdragets vinduslys og skrekkscenene står for resten).
- **Gangen nede** har tre fyll langs seg, og fyllene nede er tre ganger (gangen fire ganger) så sterke som oppe, vinduslyset 1,5 ganger (`S47Lived` `HouseRoomsV2`, under de mørke plankene). *Erstattet i runde 3: himlingen nede er puss, og lyset nede er tatt ned igjen.* **Plankene** i gulv og dekke er `M_Alderete_PlankClean` (`shell_material.py`): det gamle husets planker projisert på 2 m, ruere, uten normalkart (på strukturens UV ble de en meter store og flekkete).

## Runde 3, 20. nov natt: himling, dagslys og lysstripa (ALDERETE-V2-POLISH-20261120)

Gren `claude/alderete-v2-polish-20261120` fra 0.9.150. Ingen ny import av skallet; alt ligger i Git.

- **Himlingen nede** var undersiden av dekket med samme plankemateriale som gulvene (`M_Alderete_Plank`-slotten). Plankene har 3,5 % albedo (`T_House_Plank_BC` ,205 sRGB), så de tok dagslyset, og hvert fyllys 30 cm under dem sto som en stripete lysflekk. `M_Alderete_PlankClean` (`shell_material.py`) gir nå flater som vender ned (normalen i meshens ramme) det gamle husets himling: pussen `T_M_House_Plaster` (64 %), matt (ruhet ,92). Gulvene beholder plankene, løftet til slitt tre (`FloorTint` 2,0, ca. 7 %). `S47_ALDERETE_ONLY=M_Alderete_PlankClean` bygger bare det ene materialet; `S47_ALDERETE_FLOOR_TINT=r,g,b` prøver en annen gulvtone.
- **Dagslyset nede** (`S47Lived.cpp`, `FillLowV2` osv.): runde 2s påslag mot de mørke plankene er tatt bort. Fyll 1 (som det gamle huset og plan 02), gangens tre fyll ,67 (samme lys som det gamle husets to), vinduslys 1 (som det gamle huset; med 1,2 ble rommene 9–40 % lysere enn det gamle husets om dagen). Vaskerommet bak stua har ikke vindu og beholder 3. Plan 02 er urørt (1 og 1,5).
- **Lysstripa i kjøkkenet i skumringen** var lav sol gjennom 2 cm over dørbladet i D03: bladet var 2,08 m i en åpning på 2,10 (`S47FarmHouse.cpp` `LeafHeightV2`). Bladet er 2,11 og slutter 1 cm oppe i overliggeren. Gjelder alle ni dørene. Bilde med bare denne endringen: `~/scratch-bm/aldv2-pairs/v2door-1830/in-kitchen.png`.
- **Bilder** (utenfor Git): gammelt hus mot V2 kl. 08, 13, 18:30 og 23 i `~/scratch-bm/aldv2-pairs/pairs3/`, V2 før mot etter i `pairs3/v2/`, med bildetid, GPU-tid, snitt og 10-persentil i tittelen og i `stats.csv`. Bildene er like fra kjøring til kjøring (samme bygg ga samme snitt innen ,1), så tallene kan sammenlignes direkte.
- **Arbeidskopier med sparse-checkout:** `/unreal/Signal47/Content/AldereteV2/` må stå i arbeidskopiens `info/sparse-checkout`. Uten den fjernet `git checkout` til ny gren de fem assetene (møbler, lysruter og de tre materialene), og huset sto umøblert med importmaterialene uten at noe feilet. Loggen skal si «Alderete V2 furniture: 2 of 2 parts».
- **Ikke gjort:** bjelker (vigas) under himlingen som i det gamle huset; det er ny geometri og bør inn i `prepare.py` eller som egen mesh. Lino i kjøkken og bad.

## Før v1 slettes

Det bare v1-huset bruker (kartlagt 19. nov, ikke fjernet). Rekkefølge som for dineren: først kodegrenene, så assetene.

1. **Bryteren og reserven:** `S47FarmHouseV2::Off`/`Wanted`, `s47.FarmV2`, `-S47FarmV2Off`, `-S47AldereteV1`, `ForceReserve` og selvtestens reservelinje («without its meshes the farm keeps the v1 house»), `S47FarmHouse::SelfTest`s `SelfTestV1`. Uten meshene må gården da enten vente eller stå uten hus; avgjør det før reserven går.
2. **`S47FarmHouse.cpp`:** `Walls()`, `Blocks()`/`Pieces()` (kubehuset; tegnes bare uten noen modell, i `S47FarmWorld` ved `S47FarmHouse::Pieces()`), v1-grenen i `Solids()` med møbelboksene fra `build_house.py`, v1-grenen i `DoorPlans()` (sju dører), `HasModel()`s test på `SM_Lived_FarmHouse`, og v1-bladet `SM_Lived_HouseDoor` i `FS47FarmHouseDoors::Build`. **Behold** v1-dørnavnene i `Begin` (`Known`-lista): de leser gamle lagringer, og D01/D02 heter fortsatt `south0`/`north0`.
3. **`S47FarmBuildings.cpp`:** `bOne`-grenen i `Sites()` (`SM_Lived_FarmHouse`) og den gamle `SM_FarmHouse`-reserven, `OldHouse`-hoppet over v1-plottet, v1s `EastWindow`-punkt (6,05, −2,35) og v1-tallene i selvtesten (`Obstacles()` 108/133, `bStops` uten modell).
4. **`S47Lived.cpp`:** v1s `HouseWindows` og `HouseRooms` (dagslyset; V2 har `HouseRoomsV2` og vinduene fra `WindowSpot`).
5. **`S47FarmDressing`:** raden `house` (`SM_Yard_HouseDressing`, `When` v1) i `S47FarmDressingRows.inl` og `layout.py`, og assetet `/Game/Lived/Farmyard/SM_Yard_HouseDressing`.
6. **`S47Places.cpp`:** bordet i grunnformer under tallyboka når huset ikke har modell (`!HasModel()`).
7. **Assets:** `/Game/Lived/Farm/SM_Lived_FarmHouse` og `SM_Lived_HouseDoor` (kilde `unreal/ArtSource/Lived/house/build_house.py`, `house_tex.py`). `Lived/Farm/Materials` brukes også av gårdstunets modeller (`farmyard/build_farmyard.py`) og av V2 (gulvplankene `M_House_Plank` og pussteksturen `T_M_House_Plaster` inne) og blir. `/Game/FarmBuildings/SM_FarmHouse` er den eldste reserven (bare uten begge husmodellene).
8. **Ikke v1:** stedet `oldhouse` (S47EventPlaces, S47DoorLoop, oppdraget, Dale) er gården som sådan og blir. `S47FarmLights` og vindusgløden står på road-punkter som også V2 bruker.

## Ikke gjort eller prøvd

*Stand 19. nov; det som er gått og sett står under «Prøvd i motor 19. nov».* Ikke prøvd: AI eller en trussel inne i huset, «road»-området (der er huset fortsatt en hel kloss for gangeren; bare SARO-området har etasjene), Story (fjernes). Ikke gjort: møbler og skjul med fotavtrykk etter planen (skjenk, skap; trinn 4 delvis: V2-settet i `S47FarmDressing` holder seg inntil veggene), eget lys i rommene om natta (bare dagslys og lampa i spisestua; huset er tomt og mørkt etter solnedgang med vilje, lykta), skallets grunne relieff og de store turkise karmplatene rundt vinduene (krever Blender-retting i `prepare.py`), og trinn ved verandaen og D02 der gangprøven måler mer enn 35 mm mellom gulv og land.
