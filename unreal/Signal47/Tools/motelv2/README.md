# Motel V2: avgrenset modellimport

Disse verktøyene bygger på prosjektets prøvde `townintegration`-import i Unreal
5.8.4. De skriver bare egne native assets under `/Game/MotelV2`. De starter ingen
motor- eller byggeprosesser og aktiverer ikke modellen i runtime på egen hånd.

1. Lag først en separat kildepakke gjennom lesende inventar og den avgrensede
   [terrengkontakt-/rekvisittrettelsen](../../../ArtSource/MotelV2/README.md).
   Kjør `prepare_trims.py EXPORT OUT --previous CONTENT/TownBuildings` med den
   uendrede webeksporten og samme `grounding-contract.json`. Den gjenskaper og
   hashkontrollerer romkuttene før den fjerner eksakt identifiserte erstattede
   biler, basseng, ICE/avis, stoler, kontaktskygger og fundamentrester. Begge
   terrenglag åpnes under de faktiske native flatene, med bevarte originale
   bufferprefikser, interpolerte kantattributter og arealbevaring per trekant.
   Uavhengige stråleprøver leser de faktisk skrevne GLB-filene. Originale
   detaljbiler, TV-er, planter og spillinteraksjonenes ID-er beholdes.
2. Kjør `convert_trims.py` i Blender med `-- OUT`. Den kontrollerer antall trekanter,
   materialrekkefølge og akser, og skriver én FBX per ikke-tomt restmesh. Direkte
   GLB-import til Unreal unngås fordi den tidligere mistet tynne trekanter.
3. Sett `S47_MOTEL_SOURCE`, `S47_MOTEL_TRIMS` og en ny `S47_MOTEL_REPORT`.
   Kjør `import_assets.py` i eksisterende, låst/sekvensiell Unreal-commandletløype.
4. Kjør `verify_assets.py` i en ny editorprosess med ny rapportsti. Den leser lagrede
   native data: tre forfattede LOD-er og én generert fjern-LOD per ny modelldel, eksakte trekanttall/materialspor,
   hver LODs faktiske MeshDescription-grenser, UV-presisjon, probe og PBR-fargerom.
5. Kjør `stage_assembly.py --source EXPORT --trims TRIMS --project PROJECT
   --import-report IMPORT_JSON --verify-report VERIFY_JSON --report STAGE_JSON`.
   Den bruker den gjennomgåtte `runtime_layout.json`, krever reparasjons-ID og
   samme kontrakthash i kilde/trim, avleder alle synlige gulv og høyder fra
   kildekontrakten og sjekker at kildefilene fortsatt matcher begge native
   rapportene. Først da skriver den `Content/MotelV2/assembly.json`
   atomisk. Tidligere metadata sikres ved omkjøring. Pakk og prøv
   kjøring, mottak/telefon, rom 6, TV-program og lagring i isolerte testprofiler.

Ruteprøven er `-S47Freeform -S47MotelV2RouteTest` med en ny `-UserDir=/tmp/...`
(`S47MotelV2RouteTest.cpp`, skive H 19. november 2026). Den gamle prøven gikk inn
gjennom kapittel fire og forsvant med Story. Spillets egen Walker går 14 ruter,
hver vei: plassen, nattklokka og kontoret, alle åtte romdørene fra gangen, plassen
rett til rom 6 og ut nordover, telefon og ismaskin i sørgangen, bakveien til
bassenget, og fra rom 6 forbi kontoret til bakveien uten å bruke plassen. Ved hvert
stopp kontrolleres gulvet (`FS47MotelV2::FloorAt` og ni stråler mot den synlige
flaten), blikk på tingene og E på nattklokka. Freeform har ingen vei inn i rom 6;
prøven kaller `US47World::GoRoom6`/`LeaveRoom6` direkte, sier det i loggen, og går
videre til plassen fra der spilleren settes tilbake. Målt 20. november: inne i
rom 6 er det i Freeform ingen gulvflate under føttene og bildet er mørkt; rommet
er altså ikke et sted i Freeform nå, bare overgangen inn og ut er prøvd. Resultat: én linje per rute,
`S47 MotelV2 routes PASS/FAIL n/m`, `result.json` og bilder i
`Saved/MotelV2RouteTest/<tid>`. TV-avlesningen, pooldiagnosen og Continue fra rom 6
i den gamle prøven er ikke med. API-styrt gange, ikke en menneskelig spillprøve.

Normaler følger materialradens eksplisitte `normal_convention`: DIRECTX brukes
uendret, OPENGL får grønnkanalen vendt i teksturasseten. ORM har AO i R, roughness i G
og metallic i B, uten sRGB. Emissive deler beholder `EmissiveFactor`, som runtime
kan styre etter eksisterende kontor-/rom-/utebelysning.

Biblioteksøk: `scenario-unreal-pipeline-automation` ved festet revisjon
`f0adb5b5ebc1fc8f7e333554d2aeb767c5558d6b` ble lest som referanse. Kilden merker sine
motoranrop som uprøvd i Unreal; derfor gjenbrukes prosjektets allerede prøvde
FBX-/materialkode og ikke bibliotekets uprøvde motorløype. Prinsippene om eksplisitt
importpolicy, isolerte rapporter og kontroll av faktisk lagret LOD er videreført.

Kildeskript og ren geometriforberedelse kan kontrolleres uten motor. Native PASS
krever faktisk kjøring; det er ikke underforstått av syntakskontroll eller eksport.

## Avgrensede native rettelser

`set_rt_lod.py` legger til ett svært fjernt, ordinært LOD3 på de 24 nye motelldelene. Alle tre forfattede LOD-er, materialer, kollisjon og opprinnelige skjermgrenser kontrolleres uendret. LOD3 bruker skjermgrense .005 og et redusert trekantmål; små flater kopierer allerede liten LOD2. Faktisk generert geometri verifiseres etter lagring. Trims/probe og globalt RT-budsjett berøres ikke.

Første forsøk med egne RT-proxyinnstillinger var utilstrekkelig: Unreal 5.8 bygger disse bare innenfor Nanite-løypen. Disse modellene bruker ikke Nanite. At innstillingen var lagret, beviste derfor ikke at den påvirket den tegnede geometrien. De mislykkede spillprøvene er bevart som diagnostikk.

`repair_water.py` korrigerer bare eksisterende `M_MotelV2_PoolWater`: ensidig gjennomskinnelig overflate med den oppgitte vannfargen som tint på atlaset. Ruhet, normaler, opacity og geometri beholdes. Begge skript bruker `S47_MOTEL_SOURCE` og `S47_MOTEL_REPORT`; LOD-skriptet bruker også `S47_MOTEL_TRIMS`. Etter endringer kjøres `verify_assets.py` i en ny Unreal-prosess og `stage_assembly.py` før pakking. Native PASS erstatter ikke visuell kontroll i det pakkede spillet.

## Vrengte solider inne i større øyer (PLAY-31-01, 11. november)

Vinding mot lagret normal (S47MotelProbe) og negativt volum per vertexøy (`repair_playtest_walls.py`) fanger ikke en vegg som er bygd av flere bokser som deler kanter (kanter med fire flater). I 31. oktober-pakken er tre bokser i kontorets frontvegg (sørpilaren, brystningen under vinduet og pilaren mellom vindu og dør) og to i frontveggen til rom 2, 6, 7 og 8 vrengt: innerflaten peker inn i veggen, så man ser baksiden av ytterflaten 25 cm lenger inne, og vindus- og dørsmyg peker bort fra åpningen. `inside_out_regions.py FBX...` deler øyene langs mangfoldige kanter og melder lukkede solider med negativt volum (ren Python, ingen motor). `repair_inside_out_walls.py` (Blender, kø) snur bare disse flatene i 31. oktober-pakken, beholder posisjoner/UV/materialer og lager LOD1/LOD2 med samme forhold som før; `import_playtest_walls.py` med `S47_MOTEL_WALL_SOURCE` importerer og legger på LOD3.

## Presist dagslys på blandet Office-glød

`prepare_office_daylight.py` kloner bare `M_MotelV2_GlowOffice` og omslutter eksisterende emissive-utgang med lokal X-maske. Faktisk 31. oktober-FBX plasserer utvendig lightbox ved X268,85–270,15cm og innvendig takpanel ved X9,50–70,50cm; grensen200cm skiller dem i alle fire native LOD-er. Unreal5.8 bruker `MaterialExpressionLocalPosition`. Mesh, UV, normaler og originalmaterialet endres ikke. Root kjører verktøyet sekvensielt under guard; `S47_LIGHT01_REPORT` får resultatet. Shader-/lagringskontroll erstatter ikke faktisk GPU-bildekontroll.

`-S47ExteriorLightTest -UserDir=/tmp/S47-exterior-light-<navn>` tar seks eksplisitte dag-/nattkamerabilder og kontrollerer materialdrivere. Den bruker CameraOverride og klokkefixtures; den er ikke en spillerreise. Editor kontrollerer originalmaterialets bytehash, mens kokt bygg bare kontrollerer ressursidentitet og viser til kildekvitteringen.
