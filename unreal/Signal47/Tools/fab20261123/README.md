# Toms Fab/Megascans 23. november: A-lista

**Status:** Under arbeid (forberedelse kjørt 23. november; første Unreal-import 23. november feilet, rettet etter review, ikke kjørt på nytt; ikke sett i spillet). **Gjelder:** UE 5.8.4, Linux, Fab-lisens (Quixel Megascans). **Sist kontrollert:** 23. november 2026.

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
