# Toms Fab/Megascans 23. november: A- og B-lista

**Status:** Under arbeid (A: importert og bestått 23. november, ikke sett i spillet. B: forberedt 23. november, ikke importert, ikke sett i spillet; se [B-lista](#b-lista-kontorsettet-utstyret-og-pumpa)). **Gjelder:** UE 5.8.4, Linux, Fab-lisens (Quixel Megascans). **Sist kontrollert:** 23. november 2026.

Tom kjøpte og lastet ned nye Fab-assets 23. november og sa: «bruk dem». Bruksplanen ligger i `~/scratch-bm/fab-20261123/USE_PLAN.md` (A-lista, M6). Lisensierte filer går aldri i Git: zip-ene på skrivebordet, de utpakkede og forberedte filene i `~/Assets/fab-20261123/` og de importerte assetene i `/Game/Licensed/Fab20261123` (Content/Licensed er ignorert, `/Game/Licensed` kokes i sin helhet). Bare skriptene og C++ ligger i Git.

Verktøyet gjenbruker `fab20261116` (funksjonene i `prepare.py` og `import_assets.py`, lastet fra filene sine) og FBX-oppskriften i `fieldintegration/import_recipe.py`. Ingen av dem er endret. I en sparse worktree uten de mappene brukes hovedkopiens (`S47_TOOLS` overstyrer).

## Kjørerekkefølge

```sh
cd unreal/Signal47/Tools/fab20261123
# 1. Uten Unreal: pakker ut A-lista til ~/Assets/fab-20261123/raw/, lager prepared/ og manifest.json (ca. 30 s, 310 MB)
uv run --no-project --with numpy --with pillow --with scipy python -I prepare.py
# 2. Unreal-importen gjennom motorkøen, mot hovedprosjektet (editoren lukket, ingen spilløkt, ingen annen motorjobb, ingen leveringskjede)
bash run_import.sh
# 3. run_import.sh sjekker selv: status PASS_FAB1123 i ~/Assets/fab-20261123/import-report.json og ingen «Failed to compile Material» om Fab1123.
```

`run_import.sh` kjører `q.py UnrealEditor-Cmd ~/SIGNAL-47/unreal/Signal47/Signal47.uproject -run=pythonscript -script=<denne mappa>/import_assets.py -unattended -nop4 -nosplash -NullRHI -NoSound -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0`. `S47_FAB_1123_ONLY=surfaces,masters,instances,meshes` importerer bare noen deler. Importen sjekker selv at alle LOD-er står i LOD0s ramme (LOD-AUDIT), innenfor 0,5 % av meshens lengste side og minst 3 cm. Hver mesh importeres og sjekkes i `Meshes/Incoming` og flyttes inn i `Meshes` først når den har bestått. En ny kjøring som feiler, lar meshen fra en tidligere kjøring stå. Statusen blir FAIL hvis skiltenes rader i `Config/Props/catalogue.json` ikke stemmer med det som ble målt. Assetene er da importert, og radene i `report.catalogue.rows` skal inn i katalogen.

## Hva som brukes, og hvor

| Asset | I spillet | Kode | Uten pakken eller med bryteren 0 |
| --- | --- | --- | --- |
| Cliff Layered XL 02, 14 og 06 | Fjellfoten. XL 02 (40–58 m, 4 stk.) og XL 14 (20–30 m, 6 stk.) står minst 260 m fra alle store steiner. Den lave hylla XL 06 (16–26 m, 8 stk.) står rundt dem. Nanite, ingen kollisjon. Plasseres etter de gamle, så ingen gamle steiner flytter seg. | `S47TerrainOwned` (`Kinds`) | som før |
| Dry Cracked Mud | Playaen øst for Baca-leasen (`land:playa`, vei-lokalt 900, 500). Et mykt område på 128 x 84 m, dreid 24 grader, med revet kant. Det er lagt som 30 m-fliser tilpasset bakken, som gårdsflekkene. Det legges ikke på bratte flater. | `S47TerrainOwned`, `S47Fab1123::Playa` | ingen playa |
| Mud Coarse 02 | Gjørma rundt vanntanken og trauet (`ff:mud`). Det er samme flekker som gjørma bilen setter seg fast i, med mørkere og våtere skanning. | `S47Fab1123::Reconcile` | den gamle mørke kuppelfargen |
| Gravel Dirt Road | Grusplassene i Caliche (`M_Lived_LotGravel`, `S47Lived` og stiene på byens tomter) under det gamle omrisset | `S47Fab1123::DressLot` (fra `S47Lived`, `S47TownSites`), `Reconcile` ved bryterskifte | gammel grus |
| Construction Sign Keep Out | `DANGER / KEEP OUT` på gjerdet ved gangporten til antennefeltet ved SARO (`outside.json`, `cat:fab1123KeepOut`) | `S47Props`, katalogen | ikke noe skilt |
| Construction Sign High Voltage | `CAUTION HIGH VOLTAGE` på frontgjerdet ved transformatorstasjonen (`substation.json`, `cat:fab1123HighVoltage`) | `S47Props`, katalogen | ikke noe skilt |
| Cactus Medium 11, Branch Cactus Large 01 | Rundt RouteNatures sju steingrupper: fire kaktus 11 (5–15 m ut, som i 16. novembers plan) og to grenkaktuser (6–16 m ut) per gruppe, uten kollisjon | `S47RouteNature` | ingen kaktus |

`s47.look.Fab1123` er 1 som standard og 0 for det gamle. Bryteren virker med en gang. `-S47Fab1123Off` gir spillet som før importen. F10-gruppa «FAB 23 Nov (M6)» har én linje per bruk med bilder før og etter, og en linje som sier hva bygget har. Selvtesten (`S47Fab1123::SelfTest`) består med og uten pakken. Med pakken feiler den hvis spillet avviser en asset som ligger i bygget (halv import, materiale uten nødvendig bruk). Stjernehimmelen røres ikke.

## Funn

- **Kaktus 11 i 16. novembers import:** Megascans oppgir «height» 0,3 m. Det er plantens dybde, mens høyden er 1,03 m. Importen krevde 0,3 m på Unreals Z og slettet meshen. Denne importen sammenligner Megascans' tre mål uansett akse. Høyden sjekkes mot FBX-ens egen Z-akse, målt av `fbxread.py`.
- **KEEP OUT-skiltet** sier `DANGER / EXPLOSIVES / KEEP OUT` i skanningen. `prepare.py` tar bort linja EXPLOSIVES i alle kart. Den bruker blank plate fra skiltets bakside og flytter KEEP OUT opp i midten. Det er ingen sprengstoff ved antennefeltet.
- **Skiltenes trykte side** er målt på fargekartets kontrast innenfor UV-ene på hver side. Begge får `+Y` i Unreal. Begge har foten i z 0.
- **Klippenes åpne side** er målt som summen av flatenes normaler. XL 02 er åpen bak og under. XL 06 er åpen langs baksiden. XL 14 er lukket.
- **Normalkartene** er OpenGL i alle ti settene (målt). `prepare.py` gjør dem om til DirectX.
- **Første import, 23. november:** materialinstansene stoppet på første parameter. I UE 5.8 returnerer `MaterialEditingLibrary.set_material_instance_*_parameter_value` alltid false (`bResult` settes aldri i motoren). Importen sjekker nå at parameteren finnes i foreldrematerialet, og leser verdien tilbake fra instansen.
- **Klippene i samme kjøring** ble slettet av LOD-sjekken med fast toleranse på 3 cm. LOD1 på XL 02 (54 m) ligger 9,4 cm fra LOD0 i den ene enden, XL 14 7,6 cm og XL 06 4,9 cm (LOD2). Toleransen er nå 0,5 % av lengste side, minst 3 cm. En vridd LOD, som sjekken skal finne, bommer med meter.
- **Grusplassene og skiltene** finnes uten objektskann. `S47Lived` og `S47TownSites` gir hver grusplass til `S47Fab1123::DressLot` når de lager den. Skiltene hentes fra S47Props' egen liste (`AS47Props::PlacedMesh`, samme id som katalograden) hvert 4. sekund de første ti minuttene, til begge er funnet.

## Ikke prøvd

Den rettede importen er ikke kjørt, og ingenting er sett i spillet. Ikke kontrollert:

- at materialene kompilerer i kokt spill (decal-materialet bruker en Custom-node med `ddx`/`ddy` som gårdsflekkene)
- at FBX-aksene kommer inn som `(x, -y, z)` (importen måler og rapporterer det)
- fargene mot bakken rundt
- hvor playaen faktisk ligger på relieffet
- skiltenes høyde og avstand til gjerdet
- ytelse

## B-lista: kontorsettet, utstyret og pumpa

B-lista i bruksplanen (Tom 23. november): kontorsettet til SARO, sheriffen og Grange-huset, utstyret rundt i byen og bensinstasjonens pumpe. 29 mesher, bare mesher (flatene og masterne er A-listas). Samme mappe, eier og staging som A. A-listas manifest, rapport og assets røres ikke.

```sh
cd unreal/Signal47/Tools/fab20261123
# 1. Uten Unreal (Blender headless for to av dem): manifest-b.json, inventory-b.md, prepared/meshes/<Rolle>/ (ca. 2 min).
#    Ikke mens en levering pakker: Blender stopper pakkingen (~/.local/bin/blender nekter da).
uv run --no-project --with numpy --with pillow --with scipy python -I prepare.py B --views
# 2. Unreal-importen gjennom motorkøen, mot hovedprosjektet (editoren lukket, ingen spilløkt, ingen annen motorjobb, ingen leveringskjede)
bash run_import.sh B
# 3. run_import.sh B sjekker selv: status PASS_FAB1123B i ~/Assets/fab-20261123/import-report-b.json og ingen «Failed to compile Material».
```

Importen legger `SM_Fab1123_<Rolle>` i `/Game/Licensed/Fab20261123/Meshes` med tre LOD-er i LOD0s ramme, ett materiale og en enkel boks for sikt og bruk der manifestet sier `box` (møbler, stolpene, pumpa). Kabler, papir og småting får ingen kollisjon. Hver mesh unntatt pumpa har en rad `fab1123b<Rolle>` i `Config/Props/catalogue.json`. Importen feiler hvis raden ikke har stien, målene (3 cm) og fronten som ble lest av bildene. Fronten godtas bare for den målte vendingen `(x,-y,z)`, som alle A-meshene kom inn med.

| Hva | Hvor (fil) | Merknad |
| --- | --- | --- |
| Gammel besøksstol | Sheriffens dispatch, mot nordveggen; Feed & Seeds kontor, ved gateveggen mellom vinduet og safen (`fab1123b_town.json`) | gangboks (`collide`) |
| Bordvifte | Credenzaen under gatevinduet i dispatch | |
| Radiokabel i kveil | Gulvet mellom radiostativet og rapportbordet i dispatch, utenfor kneet der man gjemmer seg | |
| Leddlampe, papirbunke | Ekspedisjonspulten i sheriffens lobby | |
| Kartrull, kalenderblokk | Arkivskapene i lobbyen | ingen årstall å lese |
| Filtoppslagstavle | Sheriffens korridor (nordveggen mellom lagerhylla og D2); SARO-korridoren (nordveggen, `fab1123b_saro.json`), men den henges ikke opp der som standard (se [Funn (B)](#funn-b)) | tom, ser ikke ut som en ledetråd; i SARO bare med `s47.look.Fab1123BSaroOff 0` |
| Radiator | Under gatevinduet i sheriffens korridor; under nordvinduet i Feed & Seeds kontor | |
| Søppeldunk | Sheriffens trapp, nordre hjørne ved dørene | gangboks |
| Brannalarmstolpe | Fortauet nord for sheriffen, døra mot gata | gangboks |
| Presenning | Bakgården bak sheriffen, flatt på bakken | |
| Verktøykasse, håndverktøy, trådsnelle | Pakkebordet i Feed & Seed | |
| Strømkabel i kveil | Pallestabelen i mottaket | rød CEE-plugg (europeisk) |
| Sementsekker | Lageret i Feed & Seed, mot østveggen mellom butikkdøra (D3) og tønnene, under lagerets lampe | gangboks; `s47.look.Fab1123BCementLit 0` gir det mørke hjørnet sør for butikkdøra fra 0.9.189 |
| Avis, bulket boks | Verandaen til Feed & Seed | |
| Postkasse (blå innsamlingskasse) | Fortauet ved verandaen, sjakta mot gata | gangboks, ingen emblem i skanningen |
| Elboks | Bakveggen på Feed & Seeds lager, nord for bakdøra | |
| Stort elskap | Innenfor gjerdet ved transformatorstasjonen, ved HIGH VOLTAGE-skiltet (`fab1123b_road.json`) | gjerdet er allerede sperret |
| Rustent hjul | Bak bensinstasjonen, forbi kjeglen | |
| Pumpa | Bensinstasjonens REGULAR-pumpe: `s47.look.Fab1123Pump 1` | 0 er standard (Toms Tripo-pumpe) |

**Venter:** arkivskapet og skuffeseksjonen står ingen steder før Tom har prøvd skjulet bak kartoteket (selvtesten feiler hvis de plasseres). Pulten, den lange hylla og stålbordet er importert og ligger i katalogen, men er ikke plassert. Det finnes ingen ledig vegg som er lang nok uten å stenge en rute: Grange-huset har egen sekretærpult i modellen og er i runde 2, sheriffens rom er fullt møblert etter kontrakten, og SARO-rommene har ingen ledig vegg på 2,2 m eller 3,4 m.

**Byggeregelen:** hver plass er kontrollert mot byggets kontrakt (`Config/TownRemodel/sheriff.json`, `feed.json`): rom, møbler, dører og dørbladenes sving, skjul, bruks- og NPC-plasser og løkker rundt møbler. Ingenting står i en dørs vei, på en løkke, på et møbel, ved et skjul eller der noen står. `S47Fab1123B::SelfTest` sjekker det samme fra filene. Bare stoler, søppeldunk, alarmstolpe, sementsekker og postkasse har gangboks. `s47.look.Fab1123B 0` tar dem ut av gangen med en gang.

**Pumpa:** `s47.look.Fab1123Pump 1` tegner FAB-pumpa på Tripo-pumpas fot, vendt med vinduet dit målerne ser (+X). Den er skalert til Tripo-pumpas høyde, men aldri så dyp at forsiden går forbi målerplatene. Forsiden står 3 mm bak dem, så platene og tallene synes. Skalaen holdes mellom 0,9 og 1,45, og skanningen er 1,22 m høy. Tripo-pumpa skjules for øyet, men kollisjonen, målerne, bruken og salget står som før. `TripoPumpLoaded` er fortsatt sann.

`s47.look.Fab1123B` er 1 som standard og 0 for det gamle, med en gang. `-S47Fab1123Off` gjelder hele partiet. F10-gruppa «FAB 23 Nov B (M6)» har én linje per sted med bilder før og etter, en linje for pumpa (FAB, så Tripo) og en linje som sier hva bygget har. Selvtesten består uten pakken. Stjernehimmelen røres ikke.

`s47.look.Fab1123BSaroOff` og `s47.look.Fab1123BCementLit` er 1 som standard og 0 for det som sto i 0.9.189, med en gang (se [Funn (B)](#funn-b)).

### Funn (B)

- **Håndverktøyene** ligger alle sju i origo oppå hverandre i FBX-en. FBX-oppskriften slår sammen meshene, så de ville stått som en klump. `blender_b.py layout` legger dem side om side (3 cm mellom) som én mesh.
- **SARO-tavla i 0.9.189:** Den lyse flekken over filten er korridorens maling, ikke materialet. `SM_Saro_CorridorFinishes` maler veggen over brystlista i z 4,835 (`ArtSource/SaroInteriors/corridor_finishes.py`, `WALL_NORTH`). Det er 3,5 cm foran den gamle flaten i 4,80, som plassen ble satt etter. Filten ligger −0,75 til +1,25 cm fra tavlas pivot (målt i FBX-en), så malingen står foran det meste av den. Samme mesh ser riktig ut i sheriffens korridor, og zip-en har ikke noe opasitetskart. Oppskriften er riktig, og ingen ny import trengs. Flyttet 3,5 cm ut ville tavla dekke det teipede kortet på veggen, og den overlapper allerede kanten på korktavla og toppen av brannslukkeren. Det er ingen ledig 1,3 m over brystlista på den veggen, så tavla henges ikke opp der (`s47.look.Fab1123BSaroOff 1`).
- **Sementsekkene i 0.9.189:** Hjørnet sør for butikkdøra var for mørkt til at sekkene syntes. De står nå mot østveggen mellom D3 og tønnene (bx −10,79 til −10,10, by −7,73 til −6,88), 0,67 m fra døråpningen og 8 cm fra tønnene. De stikker ikke lenger ut enn tønnene, så gangen er like bred. Lagerets egne lamper gir dem omtrent fem ganger så mye lys om dagen, og nattlampa over tønnene lyser dem om natta. Selvtesten regner det ut fra `feed.json`.
- **Postkassa** finnes bare som `.glb`. `blender_b.py glb` skriver den som FBX med en Megascans-FBX' egne akser (Y opp, front +Z, X på tvers, 1 cm). `prepare.py` kontrollerer aksene og at målene stemmer med Blenders på 1 cm. Kartene tas ut av `.glb`. glTF-normalen er OpenGL og snus til DirectX.
- **Frontene** er lest av bildene i `~/Assets/fab-20261123/views-b/<Rolle>/` (`prepare.py B --views`). Arkivskapets skuffer ser langs +X, lampas skjerm langs −X, og resten langs +Y.
- **Plasseringsfilenes `yaw`** er S47Props' (three.js om y): en +Y-front ser mot +z ved 0, mot +x ved 90 og mot −x ved −90. Katalogens tekst om «yaw −90 mot +x» gjelder Unreal-yaw, slik `gas_cosmos.json` bruker den.
- **Merker:** ingen lesbar logo eller tekst på pumpa (bare en liten blank plate), postkassa, alarmboksen, sementsekkene eller avisa i fargekartene.

### Ikke prøvd (B)

B er forberedt, men ikke importert og ikke sett i spillet. Ikke kontrollert:

- importen (LOD-er, kollisjonsbokser og at alle målene stemmer)
- om plassene står riktig på bord og vegger i bildet (sheriffens og Feed & Seeds møbler er bakt i modellen, og det som ligger på pultene er ikke i kontrakten)
- pumpas skala og målerplatene mot FAB-pumpas side
- om presenningen, hjulet og stolpene sitter på bakken der sporingen treffer
- ytelse
