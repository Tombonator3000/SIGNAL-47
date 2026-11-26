# SIGNAL / 47 · Gamle webmodeller og kodebokser som fortsatt tegnes

**Status:** Under arbeid (kartlegging, ikke levering). **Gjelder:** Freeform i Unreal 5.8, gren `claude/batch-d227`. **Sist kontrollert:** 26. november 2026.

Denne lista hører til [kunstbibelen](ART_BIBLE.md). Den viser hva som må ut for at et område skal få én stil. SARO står først, fordi helhetsbildet (hero shot) skal tas der. Kilder: webscenens manifest (`Content/WebData/manifest.json`, 1863 noder og 799 materialer `MI_W*`), kildekoden og innholdslistene. Kartleggingen bygger videre på [stedsoversikten fra 13. november](World/STEDER_MODELLER_20261113.md). Ingenting er sett på bilde i denne runden. «Synlig» er vurdert ut fra plassering og spillerens ruter. Raden må kontrolleres i installert spill før arbeidet starter.

Kolonner: **Synlig** er H (helhetsbilde/hånd), M (middels) eller B (bakgrunn). **Innsats** er S (under en halv dag), M (1–2 dager) eller L (flere dager eller egen Blender-runde). FAB betyr Toms eide Megascans/FAB-filer i `~/Desktop/SIGNAL 47/FAB`. «Importert» betyr at de allerede ligger i `Content/Licensed/Fab20261116` eller `Fab20261123`.

## 1. SARO

Webmaterialene her har 512–1024 px-teksturer, malte flater ned til 64 × 64 px og fast ruhet på 0,9–1,0. I kontrollrommet har 134 av 189 webmesher ingen tekstur. Det er det største bruddet mot de nye delene (East Wing, toalett V2, arkivrommet og FAB-rekvisittene).

### Utvendig

| Nr | Node eller fil | Hva | Synlig | Forslag til erstatning | Innsats |
|---|---|---|---|---|---|
| S1 | `room.outside` (node 148), `annex.outside` (480), `ext.house[1]` (23), `ext.group` (22, malt flate 512 × 160) | Skallet på hovedbygget fra webversjonen (`Exterior.ts`), lappet med `SM_Lived_SaroExterior`, Toms fototeksturer (d64) og 19 betongbokser fra `g435` (`S47SaroArrival`) | H | Ny egen Blender-modell etter fotoreferansene, med FAB `cinder_blocks_wall`, `concrete_wall`, `old_stucco` (ikke importert) gjennom `M_TR_Surface`. East Wing har allerede erstattet fløyen og glasset (`S47SaroSite` gir plass). | L |
| S2 | `roofFrost` (enhet, SW, SE), takkantene `look:roofLipSW/SE`, takaggregatet (`look:roofUnit`, S47RoofSteps) | Tak, takkant og AC-enhet | H (sees fra forplassen og stigen) | Tas med i S1-modellen. AC-enheten fra OvergrownFactoryENV (allerede brukt på takene i byen, d157). | M |
| S3 | `world.grounds.group` (633–638, `art/desert` og `art/concrete` 1024 px), `world.crossing.group` (627–629) | Bakken og betongen rundt bygget | H | FAB-asfalt `M_Fab1116_AsphaltLot` og `MI_Fab1123_LotGravel` (importert) + oljeflekk- og lappdekaler (importert) | S |
| S4 | `S47SaroArrival`: oppmerking, `wheelStop`, `westKerb`; `S47SaroYardReadable`: kanter, rekkverk og småløs ved lasteplassen; `S47SaroLampFeet` | Kodebygde bokser (`BasicShapes/Cube`) | H/M | Oppmerkingen kan bli dekaler (FAB `yellow_road_line`). Hjulstopp og kantstein lages som én liten Blender-del med `concrete_slab`. Rekkverket lages i Blender. | S |
| S5 | `yard.occluders[2]` (22 mesher), `yard.objs.labDoor`, `yard.objs.b12Control`, `clutter:lab` | Fotolabben eller mørkeromsskuret i tunet, utvendig | M/H | Egen Blender-modell med FAB `rusty_corrugated_metal`, `painted_wooden_planks` og `old_wooden_door` (ikke importert) | M |
| S6 | `yard.objs.motorBus` (8 mesher), `yard.vane` og `yard.vaneStripe`, `yard.echo` | Motorbuss/strømboks, vindfløy og ekkoplate | M | Bussen og boksen: FAB `electrical_cabinet` og `electrical_box` (importert). Vindfløyen: liten Blender-modell. | S |
| S7 | `flora:saro` (869: `flora-grass+sage`, `creosote+stalks`, `succulent`, `stones`, `stain`) | Lavpolyplanter og -stein fra webversjonen. `S47Flora` fyller dem på nytt hver gang. | M | FAB `dead_shrubs`, `xeric_grass`, `shrub_greasewood`, kaktusene (importert), `pile_rock_small` (importert) + Megaplants via Tom | M |
| S8 | `world.field.cabinets[0..26].proxy/mast` (772), via `/Game/ArrayCabinet/StaticMeshes/g*` | Skapene og mastene ved de 27 antennene. Bare S-03 har egen modell (`SM_S03CabinetBody/Door`). | M | Rulle ut S-03-modellen til alle 27 skapene, eller bruke FAB `electrical_cabinet` (importert). Mast fra Blender. | S |
| S9 | `world.field.gateHinge`, `gateProxy`, `world.field.screen` | Porten og skjermen ved antennefeltet (gjerdet er allerede Cosmos MilitaryBarriers) | M (H om natta) | FAB `modular_fence_post`, `military_trenches_wire_barbed_set` (ikke importert) + Blender-port | S/M |
| S10 | `ext.dishArray.parts[0..4]` (9–13, `art/concrete`) | Fundamenter og plater under parabolene (parabolene er egne, `RadioArray/Dish`) | M | FAB `concrete_slab` (ikke importert) på en enkel Blender-sokkel | S |
| S11 | `saroCorridor` (952): `saroCorridorGround`, `ranchRoad`, `wear` | Bakken og grusveien ut fra SARO | M | FAB `gravel_dirt_road` (GravelRoad importert), `dirt_road`, bakkematerialet fra `S47FreeformTerrain` | S |
| S12 | `mesas:near` (33), `Sierra Motor Court` (26–27), `MotelFront` (662) | Fjerne mesaer, motellets reklameskilt og motellfronten sett fra SARO | B | Mesaene: FAB-klippene XL (importert) eller `SM_FF_Range`. Kontroller om `mesas:near` faktisk er skjult (d140). Skiltet: nytt kort med Codex-grafikk. | S |

### Innvendig

| Nr | Node eller fil | Hva | Synlig | Forslag til erstatning | Innsats |
|---|---|---|---|---|---|
| S13 | `room.group` (133, 44 mesher uten eget navn), `room.doorHinge`, `room.southDoorHinge` | Vegger, tak, vinduskarmer og dører i kontrollrommet (`ControlRoom.ts`). Gulvet er allerede `SM_Lived_ControlFloor`. | H | Eget Blender-skall i samme kontrakt som East Wing: blokk eller malt betong, lister og dører. East Wing-dekalene til smuss. | L |
| S14 | `room.crtLeft/Center/Right.group`, `room.objs.decoder` (6), `telex` (6), `radio` (5), `opsTerminal` (3), `printer` (4), `room.reels[0..1]` (10), `room.leds`, `room.lever` | Mottakerkonsollene, CRT-ene, telexen, skriveren og båndspolene: flate farger | H | Pipelinen for viktige objekter, én konsoll om gangen: referansepakke, Blender og bakt PBR. FAB `panel_console_modular` (ikke importert) til rack og sider. Skjermflatene (spill-UI) beholdes. | L |
| S15 | `room.objs.coffeePot` (5), `mug` (3), `logbook` (3), `binder` (5), `jacket` (4), `serviceRecord`, `workOrder`, `rfiCard`, `fieldCamera` (5), `phone` (3) | Småting på bordene | H (hånd) | FAB `old_book`, `file_paper_stacked`, `envelope_paper_stacked`, `lamp_metal_old` (de fleste importert). Telefonen finnes som `Saro1986/SM_Saro_Phone*`. Kanne, krus og kamera lages i Blender. | M |
| S16 | `room.tubes[0..3]`, `annex.flickerTube` | Lysrørene | M | `Saro1986/SM_Saro_Fluorescent*` finnes. Sjekk at webrørene er skjult. Ellers FAB `fluorescent_ceiling_lamp`. | S |
| S17 | `annex.interior` (483, 45 mesher), `annex.objs.exitDoor`, `officeDoor`, `restroomDoor`, `annex.recordsHinge`, `annex.exitHinge` | Gangen og annekset: vegger, tak og dører (`Annex.ts`). Arkivrommet og toalett V2 er allerede egne. | H | Blender-skall som S13. FAB `industrial_abandonedfactory_door_single_metal` og `old_wooden_door` (ikke importert). | L |
| S18 | `annex.objs.vending` (2), `workTable`, `lineage`, `recPhone`/`recPhoneModel`, `fieldBox`/`fieldBoxModel`, `annex.arc.group` (`drawer`, `reel`, `papers`) | Automaten, arbeidsbordet, slektstavla, telefonen og arkivskuffen | H/M | FAB `metal_table`, `drawer_metal_old`, `cabinet_metal_medium` (importert som `SM_Fab1123_MetalTable`, `DrawerUnit` og `FilingCabinet`). Automaten lages i Blender. | M |
| S19 | `clutter:annex` (`labels`, `dirt`, `archive_box`) | Webskitt og -etiketter | M | East Wing-dekalene. Arkivboksene finnes i `Licensed/SaroInteriors`. | S |
| S20 | `S47SaroCot`, `S47SaroLocks`, `S47SaroToilet` (4 bokser), `S47ArrayAlarmLamp` (3), `S47Darkroom`/`S47DarkroomWall` | Kodebygde bokser: feltseng, låser, toalettdeler, alarmlampe og mørkeromsvegg | M | Hver del kontrolleres. Det som synes, erstattes av FAB- eller Blender-deler. Feltsenga: Cosmos eller Blender. | S–M |

### De ti viktigste ved SARO (for helhetsbildet)

1. **S1** skallet på hovedbygget. 2. **S3** bakken og forplassen. 3. **S2** taket. 4. **S4** kantstein, hjulstopp og oppmerking. 5. **S7** plantene og steinene i tunet. 6. **S5** fotolabskuret. 7. **S13** skallet på kontrollrommet. 8. **S14** konsollene og CRT-ene. 9. **S8** de 27 skapene. 10. **S9** porten ved antennefeltet.

Rekkefølgen følger utsnittet fra forplassen først (1–6), deretter innsiden (7–8) og til slutt antennefeltet (9–10). S3, S4, S7, S8 og S10 kan gjøres med deler som allerede er importert.

## 2. Station 01

| Node eller fil | Hva | Synlig | Erstatning | Innsats |
|---|---|---|---|---|
| 1103 `stationGround`, 1104 `stationGravel` (MI_W484/496) | Websand | H | `S47Station01Fix` legger SARO-bakken på. Bryteren `s47.look.Station01Fix` står på 0 og bør slås på etter Toms blikk. Deretter FAB-grus. | S |
| 1105–1109 `scatter-*` | Kantete busker og stein | H/M | Skjules av samme bryter. FAB-planter og -stein som S7. | S |
| 1077 `walkGate`, 1078 `gate`, gjerde, stolpe, skur | Port, gjerde og skur fra webversjonen | H | FAB `modular_wooden_fence`, `modular_fence_post` og `rusty_corrugated_metal` + Blender-skur | M |
| 1079–1095 (`truckSpot`, `footing`, markører, `lamp`, `cable`, `transit`) | Små utendørs webdeler | M/B | FAB `power_cable`, `jerrycan` og `wire_spool` (delvis importert) | S |
| Ingen relieff (`EReliefFrame::None`) | Flat bakke rundt stasjonen | M | Relieff som ved SARO (TODO SURVEY-01) | M |

Hytta og instrumentene er allerede egne (FieldStation). De gamle fjellene (node 1072) er fjernet på `claude/survey01-20261126`. Den grenen er ikke bygget.

## 3. Bensinstasjonen og veien

| Node eller fil | Hva | Synlig | Erstatning | Innsats |
|---|---|---|---|---|
| 1496 `town:pumps`, 1498 `payphone`, 1500–1504 `gasDoor`/`gasWindow`/`gasSign` | Pumper, telefonkiosk, dører og skilt fra webversjonen | H | Pumpene: Toms Tripo-pumpe står, og FAB-pumpa ligger bak `s47.look.Fab1123Pump`. Dører: FAB `urban_gas_station_door_metal_large`. Kiosken lages i Blender. | M |
| 1242–1253 og `ranchRoad` | Bakke og asfalt fra webversjonen langs veien | H | FAB-asfalt og `RoadEdge`. Sjekk at webmeshen er skjult. | S |
| 1267 `roadClosed` (20 mesher), 1289 (8) | Sperringer | M | FAB `stop_slow_traffic_sign`. Cosmos MilitaryBarriers. | S |
| `S47HighwayRanch` (g910–912, 300 trekanter) | Den gamle ranchen fra Story | B | Fjernes i Freeform hvis den ikke er en del av gården | S |
| 1818–1861 `oldroad` | Gamle veien med Kessler-stedet | M | Ikke kartlagt. Egen runde. | ? |

## 4. Caliche

| Node eller fil | Hva | Synlig | Erstatning | Innsats |
|---|---|---|---|---|
| `S47TownRemodel` front (`town-remodel:front:*`) | Kodebygde fortausplater og kantstein | H | Blender-kantstein og FAB `concrete_slab` | S |
| 1564 `town:runtime` (32 mesher), gruppene 1432, 1466, 1480 og 1487 | Webfasader og gate. De fleste byggene er erstattet (TownBuildings, TownRemodel, CalicheHomes, CalicheStreet). | H/M | Kontroller hvilke webmesher som fortsatt synes. Det som står igjen, fjernes. | S |
| Hus H05–H07 | Ingen egen modell i `CalicheHomes` | M | Varianter av H01–H04 | M |
| `S47TownSites` trailerparken («TRAILER PARK (TEMP)»: 8 trailere, 2 biler, vanntårn) | Bokser | H (første stopp fra SARO) | Tripo-bobiler og campere (`Licensed`) etter ny UV og baking. Vanntårnet: FAB `metal_water_tank`. | M |
| `S47TownSites` Breather (hule, fjell, ramme, gjerde, billettbu) | Mange bokser | M | Blender + FAB-klipper | L |
| `S47TownSites` kirkegården (port og gjerde) | Bokser | B | FAB `modular_fence_post` og Cosmos-jerngjerdet | S |
| `S47TownSites` Baca-stedet (hus, skur og tank) | Tre bokser | M | Blender-hus med FAB-flater | M |
| Grange, skolen | TEMP-boksen er bare reserve, modellene står | M | Ingenting nå | – |

## 5. Gården og stedene på landet

| Node eller fil | Hva | Synlig | Erstatning | Innsats |
|---|---|---|---|---|
| `S47FarmWorld` `farm:trough:*` (76,251) | Vannkaret som bokser | M | FAB `old_wooden_trough` (ikke importert) | S |
| `S47FarmWorld` `farm:fence:*` | Stolper og bord som bokser. `SM_Yard_FencePost` finnes. Det er ikke kontrollert om boksene skjules. | M | `SM_Yard_FencePost` + FAB `modular_wooden_fence` | S |
| Grinden (`S47FarmGate`, 192 trekanter fra webversjonen) | Grind | M | Blender | S |
| `S47Places` innendørs ting (tellebok, stol, kaffeboks) | Bokser | H (hånd) | FAB `chair_wood_old`, `old_book` | S |
| `S47Places` landmålerstake, vanntank og saltslikk | Bokser og sylinder | B | FAB `metal_water_tank`, `old_wooden_trough` | S |
| `S47Places` Saucer Rock (søyle og lokk) | Primitiver. Ringsteinene er Poly Haven. | M | FAB-stein | S |
| Gruva, varden, linjehytta og vindmølla | Egne modeller (`LandPlaces`). Boksene er bare reserve. | – | Ingenting nå | – |

## Merknader

- FAB-filer merket «ikke importert» ligger som zip i `~/Desktop/SIGNAL 47/FAB`. De importeres til `Content/Licensed` (aldri Git), med en bryter tilbake til det gamle utseendet (DECISIONS 23. nov).
- Kartleggingen av områdene utenfor SARO er gjort med raske søk. «Skjult i Freeform» er bare sporet for `Station01Fix`, `S47SaroSite` og `ReconcileFarmRanch`. De andre radene må kontrolleres på bilde.
- Nodenavn uten eget navn i manifestet er oppgitt med nærmeste navngitte forelder eller handle.
