# Gjeldende status for SIGNAL / 47

**Status:** Gjeldende. **Gjelder:** Unreal-utgaven, UE 5.8.4 på Linux/Vulkan. **Sist kontrollert:** 12. desember 2026.

Dette er den samlede statusinngangen. [TODO](TODO.md) fører åpne oppgaver; [DECISIONS](DECISIONS.md) fører beslutningene som styrer dem. Leveringsrapporter og testbevis dokumenterer et bestemt bygg, ikke automatisk dagens installasjon eller alle senere feil.

[Overleveringen for bonusmodusene](../CURRENT_HANDOFF.md) samler spillflyt, innhold, testgrunnlag og åpne punkter for Caliche Night Shift og Dead Air County.

**Nettutgaven fjernet 18. november (Tom):** `web/` er ute av repoet. Lyd og bilder Unreal fortsatt importerer ligger nå i `unreal/AudioSource` og `unreal/ArtSource/ScreenArt`; se [DECISIONS](DECISIONS.md).

## 12. desember 2026 | Etappe 6 | 2A og 2B VERIFIED i editor | 2C IN PROGRESS

Installert standard er fortsatt D333 fra a983be1c5 (binær kontrollert mot kvitteringen). d84a212d9 dokumenterte leveransen. Lokalt utgangspunkt er f3595b98c på codex/caliche-originalbutikk. Ingen ny installasjon.

- **IMPLEMENTED** Ankerregister, eksportør og streaming av Caliche_TerrainRoads. **VERIFIED** v3-loggene viser 0 feil og advarsler ved baking og ny innlasting, 504 aktører, 141 dekaler, 14 ankere og 84 HISM med 366 341 instanser, ingen skjulte HISM-aktører. 7356a20ef tar inn synlighetsrettelsen fra 79688133f separat. Kart og Baked er lokale, usporede kilder. Git alene gjenoppretter dem ikke.
- **VERIFIED** Stolper og kabler er tilbake på 08 og 08b. Sammenlignet 01, 02, 04, 04b, 05, 06, 07, 08 og 08b. Station 01 er tatt på nytt med v3 og avsluttet med kode 0. f7572446b gjenoppretter fjerning av gamle stolper ved motellet og yttergjerdet og kobler ut doble stolper N1247/N1248. Ny kontroll med -S47EditorClouds etter ferdig shader viste samsvar i skumringslys. Editorens spillmodus har ellers skyer av som standard.
- **VERIFIED** 2A v3 med f7572446b i UnrealEditor -game. Syntaks, bygg og 11 294 selvtester PASS. Town M4 19/19, MotelV2 16/16 (589,1 m, 14 blikk), FarmV2 28/28 inkludert D01 og T1 sperret samtidig. Alle tre logget baked=1 og avsluttet med kode 0. Eldre Chaos-varsler for East Wing gjelder to dekorflater med NoCollision. Pakket kontroll gjenstår i underetappe 5.
- **IMPLEMENTED** 07a38ea8b integrerer wt-lift fe4d50dc6 og binder hytte og gruvedekor. Ny eksport bare av Outposts. 77 kontrollerte filer uendret. Bygg og 11 294 selvtester PASS før kartet. Caliche_Outposts v2 lagret og gjenåpnet uten feil eller advarsler. 362 statiske komponenter, 14 HISM med 219 instanser, 22 lys, 163 dekaler, 24 ankere og én markør. Lokal kopi i ~/scratch-bm/etappe6/backup/Caliche_Outposts-v2-1212.umap.
- **VERIFIED** Delprøver på 2B-kartet. Hytte og gruve med før/etter-bilder, 11 faste deler ved hyttedøra og stopp ved gruvesjakten. 22573e2a8 rettet doble ankere, vegetasjon, gårdsmaterialer, deaktiverte treffområder ved motellet (før 13/16) og 12 173 bom på bakken ved porten. Nye bilder og logger i outposts_v3_1212. Begge motellvinduer 0 cm avvik. Station 01 F10 6/6, StationWorldRoute 17 kontroller med fire områdeskifter, 2 881 m og lagring i bygget. Ingen doble ankere, null bom på bakken. FarmV2 28/28, også med D01 og T1 sperret.
- **VERIFIED** c75c4a2ba gjenoppretter lakk ved motellet og det separate interiøret i rom 6. Førbildet viste spilleren 2,099 m under gulvet. Rommet har eget nullnivå og beholder egne aktører i runtime. Bygg og 11 294 selvtester PASS. MotelV2 med -S47MotelV2ReyesKey PASS 16/16, 589,1 m, 14 blikk. Begge dørinteraksjoner og gulvtreff ute og inne. Testnøkkel gitt direkte, henting i butikken ikke prøvd. Åpen horisont fra svalgangen i det separate rommet krever vurdering.
- **VERIFIED** Ranch, frakt, lagring og port 24 kontroller i FarmWorldTest. Farm lights (T) 20/20. Motellserien fra ProductionViews ga dagslys også med nattetikett. Bruk de fem faktiske 23.30-bildene i outposts_v4_1212/dark for neon og vinduer. Bassenget ligger mørkt. Disse resultatene gjelder editor, ikke pakke eller fri redigering av terreng. Portens høydemåling bruker fortsatt kildeflatene.
- **IN PROGRESS** 2C. Eldre Caliche_Town.json har 2 648 meshkomponenter, 104 lys hvor 29 mangler rolle, 118 dekaler og 12 ankere. Undersøk før baking. Underetappe 4 i wt-loopb er ikke runtimeverifisert.

## SIGNAL / 47 0.9.333 — Samlet natt-/dagskift (installert standard 10. desember 2026)

- **0.9.333 er installert som standard i `~/Games/Signal47/Linux` (`codex/caliche-originalbutikk` @ `a983be1c520cc2ff02129fdc2527766a85c7bbcb`).** Kvittering: `~/scratch-bm/Signal47-day-20261106/d333/installed.json` (`status: "PASS"`, `saved_unchanged: 342`, rollback `~/scratch-bm/Signal47-day-20261106/d332/candidate/Linux`, binær SHA-256 `a99c047db14d351e9ff0d1eb6aa1c1599ba2bf1fdd7cc7f30aa91bcbd3223249` bekreftet på installert `/home/tom/Games/Signal47/Linux/Signal47/Binaries/Linux/Signal47`, `installed-smoke.json` `rc=0` / `66.73 s`, `132G` ledig på `/home`).
- **Utgangspunkt & fremdrift:** 27 sammenhengende bolker (`Bolke 1–27`, fra D332 `c763711e4` til `3aa2a5cfba`) + versjonsbump (`ff5687175`) + 3 test-harness-rettinger i `S47NormalJourney.cpp` (`2ff515f8e` -> `a983be1c5`) besto kodegjennomgang/syntakssjekk og `gate.py`.
- **Viktigste kode-, ytelses- og stabilitetsløft (`Bolke 1–27`):**
  - **Feltarbeid, 30-netters ryggrad & kontroller:** Fullført `NattForNatt` (`S47Gaze`, gårdsankre, én hendelsesteller og frølåst trekning), `FELT-0212`-sjekker, `Week case (T)` **37/37 PASS** (`PLAN-CHECK-1/2`, `S47CaseShot::Offer`), `TOM-1127-22` Natt 3/19/21/25 + `S47SpineBeats::SelfTest`, samt `SS47TapePanel` tastatur-/håndkontrollfokus for Alderete-spoleopptak (`24C`).
  - **Ytelse, VRAM & oppstart (`GPU-FPS-20261123` / `LAG-STARTUP`):** Innendørs `ShadowRank`-tak (maks 4 skyggelys per bygg) + `16/18 m` utelyssupprimering (`cinema-room-foyer-a-night` skyggelys `14 -> 5`), `s47.startup.EarlyTownCheck` på som standard (`waited 0.000 s` for `cinema`, `radio` og `feed` i `School (M4)`), og `s47.perf.MirrorEveryOther` satt til standard `1` (avlastet førerhusspeil med bevart `SelfTest`-paritet for `0`/`1`). Målt ved `Town (M4)` (`38.7 fps`, `gpu 14.5 ms`), `School (M4)` (`37.6–43.7 fps`, `gpu 12.3–14.7 ms`) og `Grange hall (M4)` (`42.8 fps`, `gpu 14.0 ms`, `5204/7731 MB` VRAM, `0` shadow pool-overløp og `0` VRAM-avvisninger).
  - **Verden, bygg, lyd & AI (`M4`–`M7`):** `CALICHE-GROUND` + `GRANGE-GROUND` bakt (`SM_FF_Ground_Road`, `s47.town.GroundFeedSheriff=1`), `TOILET-LOOK` runde 2 (`SM_SaroToiletV2_WC` ovale boltehetter, slitt speil, generator flyttet sør for toalettvegger + `SelfTest`), `PT-FARM-GROUND` `MATUSAGE_InstancedStaticMeshes`-vakt og fallback i `S47OpenLand.cpp`, `PLAY-31-32` tydeligere `PITCH`/`TIME`/`SPACE` + limiter + `Start()`-snap i `S47Decoder.cpp`, `PLAY-31-19`/`ALIEN-AI` `eastwing:lock-*`-sporing, `DoorBoxArea`-sikring og toveis dørpassering i `S47AlienPath`/`S47RoswellGroup`, `PLAY-1126-08` `CattleRig2`-oppsett (`Rig2SeatY = 0.15` + `SelfTest`), og synkroniserte aktive walk/drive-bokser (`Town (M4)` **`19/19 PASS`**, `Walker held at 432/432, truck at 335/335`).
  - **Caliche Night Shift (`order-wholesale`, G-05 Watcher, bakrom):** Rettet `ThreatNavigation`-tak + diskgang-waypoint (`23A`), ekspeditørvendt `+Z` `ParkedCaseAimOffset` (`24A`), G-05 Watcher siktlinjesjekk i `StepBin` og `pump-island`-klarering (`25A`, `watcher` **`PASS`**), `ResolveShopWasteUse` sikteprioritet (`26A`, `bin-pile` **`PASS`**, `d330-features` **`PASS`**), og Natt 6 døråpning (`27D`, **`order-wholesale` `PASS`**), samt dempet verkstedsgulv-lys/glans og `62/62` dekaler (`05-verksted.png`).
- **Verifisert i D333:**
  - **Full `gate.py` (`codex/release-d333`, `ff5687175`):** **PASS** (`build` 22.0 s, `self` 104.1 s, `rx` 177.0 s / 584 PASS, `evidence` 238.8 s / stage78, `regress` 435.1 s / 272 PASS, `0 FAIL`). Etterfølgende `gate.py --quick` etter `S47NormalJourney.cpp`-tilpasninger (`a983be1c5`): **PASS** (`syntax` 3 s, `build` 26.1 s, `self` 100.5 s, `0 FAIL`).
  - **`package` & `smoke` (`0.9.333`, `a983be1c5`):** **PASS** (`BuildCookRun` 952 s, **0** `Failed to compile Material`, **0** `Default Material`, **0** nye `SkipPackage`, `candidate-package-check.txt` **PASS**; `candidate-smoke` `rc=0` / `66.25 s`; `installed-smoke` `rc=0` / `66.73 s`).
  - **9/9 pakkede Night Shift-ruter PASS** direkte mot `d333/candidate/Linux/Signal47.sh`: `d330-features`, `night-all`, `order-wholesale`, `backroom-hunt`, `odd-visitors-5`, `odd-visitors-9`, `bin-pile`, `ending-clean` og `ending-taken`.
  - **Pakket 4-modus & rombilder PASS:** `capture_d330.py` (`one-station-20261210-151358/results.json`) **PASS** for `nightshift`, `freeform`, `invasion` og `deadair`, og `capture_all_rooms.py` (`01,03,04,05,07`) + `installed.png` visuelt kontrollert.
  - **`-S47NormalJourney` (`a983be1c5`):** Fase **1–5 PASS** (`/tmp/nj333-v4-p{1..5}.log`). Fase **6** nådde `stage 602` (`FF-D0002-J2`), der `S47FreeformDirector` utløste tilfeldig dag-2-hendelse `s03_failure` på S-05 etter 17 s opptak og utløste 114 s tidsavbrudd (fase 6 **FAIL**, fase 7 **UNVERIFIED** i `-S47NormalJourney`; v3 lydopptak/spoledekke er verifisert i `rx` 584/584).
- **UNVERIFIED (gjenstår alltid):** `-S47NormalJourney` fase 6/7 uten tilfeldig `s03_failure` under opptaket, full 30-netters manuell gjennomspilling og lytte-/utseende-aksept fra Tom direkte i `~/Games/Signal47/Linux`.

## World & SARO Overhaul 0.9.332 (installert standard 9. desember 2026)

- **D332 er installert som standard i `~/Games/Signal47/Linux` (`0.9.332`, `c763711e4742157a486da27e88e73b5364b41d28` på `codex/caliche-originalbutikk`).** Kvittering: `~/scratch-bm/Signal47-day-20261106/d332/installed.json` (`status: "PASS"`, `saved_unchanged: 342`, rollback `d331/candidate/Linux`, SHA-256 `d8511a4fa9...` bekreftet på installert binær, `137G` ledig på `/home`).
- **Etappe 0–1 (Rendering, Art-sublevel & kraftlinjer):** Innført `Content/Signal47/Maps/CalicheWorld_Art.umap` (strømmet og lagt i `MapsToCook`), ACES/GTAO/`BM_SOG` Bloom (> 1.0), deaktivert `M_WebTone`/`M_WebGlow`, og buede, vindvaiende strømledninger (`S47HighwayPower.cpp`, `SM_S47_PowerWireSpan`, `M_S47_PowerWireWind`).
- **Etappe 2 (Veikurver, terreng & innramming):** Catmull-Rom S-svinger og terrengprofil (`S47RoadTerrain.cpp`, `S47RoadShape.cpp`) samt 443 plasserte mesaer, steiner, gjerder, dekaler og ørkenflora i `CalicheWorld_Art.umap` (`populate_art_sublevel.py`; defekt `S_Dead_Shrubs`-billboard fjernet i `c763711e4` så alle 11 141 kokte pakker kompilerer rent).
- **Etappe 3 (SARO V2):** Helhetlig 1986 Blender/PBR-observatorium (`Content/Signal47/Art/Saro1986/V2`: eksteriør, kontrollrom, helte-konsoller med bevarte skjermer/array-styring, anneks-korridor, automat, monumentskilt og bakromsdører/fluktruter).
- **Etappe 4 (Verdensopprydding, stjernehimmel & nærfelts Niagara):** Gaussisk punktstjernehimmel (`M_Caliche_Stars`, `S47Sky.cpp`), kalibrert ACES/Bloom UFO-presentasjon (`S47UfoPresentation.cpp`, `S47FxLift.cpp`), nærfelts `NS_S47_ShopDust` / `NS_S47_DesertDrift` / `NS_S47_CarExhaust` i Freeform og SARO V2, samt erstatning av `TEMP`/`BasicShapes` på Trailer Park, The Breather, Alderete Farm (`SM_Yard_FencePost`, `SM_Yard_FeedBunk`), Saucer Rock og `FreeformTrace` (`SM_Fab1116_PileRock`).
- **Etappe 5 (Freeform Natt 1–7 & mørk humor, `cad31a436`):** Konsolidert og fjernet 4 foreldede lapp-CVars i `S47FreeformDirector.cpp` (`S47LightsWithdrawGameMin = 35.0`, `S47FeederLand`), hindret falsk vindblokkering av Natt 2 `windmill_knock`, lagt til OPS gjenhentingslapper etter glippet Natt 6/7 (`S47Happenings.cpp`), aktivert `BigAfter` 1420 AM på innendørs radioer (`S47BigNight.cpp`), samt utvidet 1420 AM Night Line (`S47NightLine.cpp`) og Caliche-beboerne (`S47Townsfolk.cpp`) med hendelsesspesifikke reaksjoner for Natt 1–7.
- **Verifisert i D332:**
  - Full `gate.py` på `codex/overhaul-e5-freeform` (`cad31a436` -> `codex/caliche-originalbutikk`): **PASS** (`syntax` 20s, `build` 42.6s, `self` 118.9s, `rx` 182.5s, `evidence` 239.6s, `regress` 432.9s, 0 FAIL).
  - Uavhengig kode- + visuell kritiker (Etappe 1–5): **PASS** (`0 MUST-FIX`, `0` nye CVars).
  - Pakket `d332/smoke` + `installed/smoke` på `c763711e4`: **PASS** (`SkipPackage`: 7 unike, 0 nye, `0` failed material compilations).
  - Pakket visuell verifisering direkte på `d332/candidate/Linux/Signal47.sh`: **PASS** (`d332_packaged_verify` + `d332_packaged_nightshift`).
- **UNVERIFIED:** Helhetlig manuell gjennomspilling av alle 30 netter / Natt 1–7 av Tom direkte i `~/Games/Signal47/Linux`.

## Caliche Night Shift 0.9.331 (tidligere standard, nå rollback)

- **D331 er installert som standard i `~/Games/Signal47/Linux` (`0.9.331`, `62647c2a53fc474724334d30c86035dfb61310f9` på `codex/caliche-originalbutikk`).** Kvittering: `~/scratch-bm/Signal47-day-20261106/d331/installed.json` (`status: "PASS"`, `saved_unchanged: 342`, rollback `d329/candidate/Linux`, SHA-256 `39bcf27491...` bekreftet på installert binær, `150 GB` ledig på `/home`). Avslått mellomkandidat `d330` er arkivert i `~/scratch-bm/Signal47-day-20261106/d330-failed-visual-gauntlet` uten `candidate/` (`d326/candidate` også ryddet; `d329` og `d321` er bevart).
- **D330 (`49d21ddeb` -> `b13b90b37`):**
  - 4 nye «ekte 1986 foto»-referanser for bakrom (`Docs/Design/World/CalicheNightShift/Referanser1986/{ref_1986_workshop,staffroom,stockroom,restrooms}.png`).
  - Null-PIL Blender 5.2.2 + 4K/2K bildegenerert PBR (`HeroShop`, `CounterExtras`, `ShellExtras`, `DeskRadioBody`/`DeskRadioAcc`): ombygde gjennomsiktige 3D-diskkrukker med innhold, skrulokk og u-speilvendte etiketter, `SodaCrateStack` på pall, `WasteSack` med myk skyggelegging, `PaperBag`, `PrizeWheelStand`, `CheckFuelNote`, `WallCalendar86` (november 1986) og gjenbrukt `SM_CalicheLift_DeskRadio` (`vintage_radio_transceiver_2k`; `native-import.json` 221 sjekker, 0 feil, 17 meshes).
  - Håndskrevne Reyes UV-fosfordekaler på vegg (`s47.caliche.UvTells`), fysiske UV-merker og falske kort-vannmerker på kopier + urolig blikk/lysrørs- og radioforstyrrelse ved disken, romlig `DeskRadio` via `US47Main::Radio` (1420/1230/1090 AM med demping og jakt/strømbrudd-skurr), og vedvarende butikkoppgraderinger (`ShopUpgrades`, 8 runder på tidskort).
  - Uteteppe/forplass (`gas_grime.json` med oljesheen), dempet stjerneprikking og nattehimmel (`S47Sky.cpp`), bloom-terskel & kuldedis/møll/gnister (`S47StationLook.cpp`, `S47Moths.cpp`, `S47CalicheFx.cpp`), og oppstartsfiks på strukket skrog (`S47MidnightTurn.cpp`).
- **D331 (`042e0a3a6` -> `62647c2a53fc474724334d30c86035dfb61310f9`, målrettet visuell finpuss etter uavhengig kritiker-Gauntlet):**
  - Kollapset hamskifte-kropp (`S47MidnightTurn::MakeShell` / `Reveal`) flyttet klar av stående kunde og posert med `S47MidnightDeathAnim::LiePose` + `Topple` + `FloorGap` slik at figuren ligger flatt på ryggen uten knestående/T-pose-vridning (bekreftet i ubeskåret fangst `04c-corpse-from-counter.png`).
  - Mørkere og blankere olje-smaragd kopi-ichor (`S47MidnightGore.cpp`: `CopyInk`, `Wet`, `Roughness .07`).
  - Bakromslys og -møblering (`S47MidnightBackrooms.cpp`, `S47MidnightStaffRoom.cpp`): `AA BATTERIES`-hyllemerket skalert inn i hylleramma (`4.6f`), dempet gulvblending (`0.56f` / `0.18f` spec) med bjelkefyll i verksted (`05`), lager (`07`) og delelager (`08`), todelt 1986-retrokjøleskap med håndtak og magneter, rammet korktavle med 6 lapper, skapssømmer/håndtak, 1986-stolrygger med kromstag og kaffekopp i ansattrom (`06`), samt stålrammer og referansekort på delelager-skilleveggen (`08`). Merknad fra kritiker: verkstedsgulvets midtfelt er noe lyst sammenlignet med `ref_1986_workshop.png` (forbedret bjelkelesbarhet `5.0 -> 6.5`; ansattrom `4.5 -> 8.0`, lager `6.5 -> 8.5`, delelager `6.0 -> 7.8`).
- **Verifisert i D330 + D331:**
  - Full `gate.py` på `codex/d330-caliche-aaa-gameplay` (`49d21ddeb`): **PASS** (`build` 67.9s, `self` 120.2s, `rx` 182.8s/590, `evidence` 245.7s, `regress` 437.7s/273, 0 FAIL).
  - Full `gate.py` på `codex/d331-caliche-visual-polish` (`62647c2a5`): **PASS** (`syntax` 9s, `build` 30.8s, `self` 129.7s, `rx` 183.8s/575, `evidence` 246.4s, `regress` 436.1s/272, 0 FAIL).
  - Pakket `d331/smoke` på `62647c2a5`: **PASS** (0 manglende bruksflagg eller Default Material-advarsler).
  - **21/21 pakkede `caliche-shift-test.py`-ruter PASS på D331** (`d331/candidate/Linux/Signal47.sh`, logger i `~/scratch-bm/d331-codex/route-*.log`): `d330-features` (`desk radio 1420/1230/1090 cycle, UV phosphor note ($0.50), shop upgrade 8-round persist (8)`), `night-all`, `staff-room`, `gore-carry`, `backroom-hunt` (`9.07 metres, 100 health`), `backroom-hunt-hide-on`, `rooms`, `outage`, `first-sale`, `copy-claims`, `pc`, `brace`, `focus`, `footsteps`, `fullwalk-goods` (`$15.74 / Target $12.00`), `hide-found`, `hide-latched`, `odd-visitors-3`, `speech`, `take-fx`, `traffic-1208`.
  - **Visuell verifikasjon:** 4-modus sjekk (`capture_d330.py`) **PASS one station** i `nightshift`, `freeform`, `invasion` og `deadair` (`results.json` i `~/scratch-bm/d330-codex/one-station-20261209-122050/`), pluss 10 `D331`-rom (`~/scratch-bm/d331-codex/after_rooms/01..10`) og ubeskåret `04c-corpse-from-counter.png`.
- **UNVERIFIED:** Øvrige ruter utenom de 21 ovenfor (bl.a. `odd-visitors-5`/`-9`, `bin-pile`, `ending-clean`/`-taken`), 4-modus `capture` kjørt på nytt etter ren D331 C++-bakromspolering (C++-endringene berørte ikke mode-spesifikk logikk utover Caliche), samt Toms egen live gjennomspilling i installert `~/Games/Signal47/Linux`.

## Caliche Night Shift 0.9.329 (tidligere standard, nå rollback)

- **D329 er nå rollback i `~/scratch-bm/Signal47-day-20261106/d329/candidate/Linux` (`0.9.329`, `a20d95608c32eb72d6d9d3d543556b1d145da8ce` på `codex/caliche-originalbutikk`).** Kvittering: `~/scratch-bm/Signal47-day-20261106/d329/installed.json` (`status: "PASS"`, `saved_unchanged: 342`).
- **D327 (`2cd5c870d`):** Fjerning av 3 bakte fasetterte diskkrukker (`889` flater i `prepare_backyard.py`), `2048x2048` `HeroShop`-atlas + 5 Blender-hero-assets (`JarPickledEggs`, `JarMeatSticks`, `JarGumballs`, `SodaCrateStack`, `WallCalendar86`), balansert kjøleskap- og graderingstuning i `gas_look.json`, våtere/blankere blod/ichor (`S47MidnightGore.cpp`, `DropBrokenStock`, `MaskSize 128`), lilla UV-farging på `NS_S47_BeamDust` og kalesje-fasadelys i `S47StationExterior.cpp`.
- **D328 (`25b244656`):** Aktiv UV-etterforskning (`s47.caliche.UvTells`, 3 Reyes-merker inspiserbare med `E` + \$0,50/stk i oppgjøret, nærbilde/UV-reaksjoner ved kassa), taktisk ringeklokke på disken under jakt (`s47.caliche.HuntLure`), og 15 tørre Caliche County-notater per natt (`s47.caliche.CountyMemos`) på terminalen.
- **D329 (`795cf06f1` -> `56d3f3e49` -> `a20d95608`):** Bred og myk kalesje-fasadevask (`S47CalicheCanopyFascia_East`/`_South` med `BarnDoorAngle 88`, bred rekkevidde og dempet lumen for å fjerne det skarpe rektangulære midtlysfeltet rundt `MESA`), reparert `ProbeBackroomHuntForTest` for D301 vestfløy (`Doors[2]`/`Doors[4]`, 4-punktsrute ut bak vestre murvegg), samt lagret `bUsedWithInstancedStaticMeshes=True` på `/Game/ArchiveProps/Materials/M_ArchiveProps_Paper` (291 hylleetiketter via `HISM`, fjernet `"Default Material will be used in game"` i røyktesten).
- **Verifisert i D329:**
  - Full `gate.py` på `codex/d329-backroom-hunt-final` (`56d3f3e49`): **PASS** (`syntax` 3s, `build` 30.6s, `self` 122.5s, `rx` 186.6s, `evidence` 252.5s, `regress` 439.5s).
  - Pakket `smoke` på `a20d95608`: **PASS** (0 manglende bruksflagg eller Default Material-advarsler).
  - **20/20 pakkede `caliche-shift-test.py`-ruter PASS** (`d329/candidate/Linux/Signal47.sh`, logg i `~/scratch-bm/d329-codex/routes-batch.txt`): `backroom-hunt` (`9.07 m, 100 health`), `backroom-hunt-hide-on` (`9.08 m, 100 health`), `first-sale`, `outage`, `focus`, `take-fx`, `traffic-1208`, `gore-carry`, `staff-room`, `night-all`, `fullwalk-goods` (`$15.74 / Target $12.00`), `hide-latched`, `hide-found`, `brace`, `speech`, `pc`, `rooms`, `footsteps`, `copy-claims`, `odd-visitors-3`.
  - **4-modus visuell sjekk (`capture_d329.py`):** 32 skjermbilder (8 kameraer × 4 moduser: `nightshift`, `freeform`, `invasion`, `deadair`) i `~/scratch-bm/d329-codex/one-station-20261209-100936/` + **PASS one station** i samtlige 4 moduser; `01` og `13` bekrefter jevn kalesjefront uten lysrektangel.
- **UNVERIFIED:** Øvrige ruter utenom de 20 ovenfor (bl.a. `odd-visitors-5`/`-9`, `bin-pile`, `ending-clean`/`-taken`), samt Toms egen gjennomspilling av installert D329 (UV-filter `[U]`/`[E]`, skrivebordsklokke under jakt, fylkesnotater og visuell opplevelse).

## Caliche Night Shift 0.9.323–0.9.326 (tidligere kandidat D326, erstattet av D329)

- **D321 er fortsatt standardinstallasjonen.** D326 er flettet til `codex/caliche-originalbutikk` (`40c8efef0`, uassets `b89cb5c0a`) og pakket som egen spillbar kandidat i `~/scratch-bm/Signal47-day-20261106/d326/candidate/Play.sh` (`Linux/Signal47.sh`). Verifisert `d323` er ryddet for plass (`118 GB` ledig på `/home` etter pakking); `d321` og `d325` er bevart urørt.
- **Etappe 1 (D323, `9a8bac908` / `86eb20b8f`):** Caliche AAA Lookdev (`s47.look.CalicheAAA`, `s47.look.CalicheAtmos`, dempet fasadelys, `s47.caliche.NpcOutline 0`), fikset `FS47InvasionStage`-avslutningssperre (`WM_DELETE_WINDOW` exit 0 uten SIGSEGV) og 4 Niagara-effekter (`NS_S47_ShopDust`, `NS_S47_CoolerMist`, `NS_S47_DesertDrift`, `NS_S47_CarExhaust` + `NS_S47_ArcSparks`).
- **Etappe 2 (D324, `1ef86b11d` / `5546aebf9`):** Nano Banana 1986-referanser -> 9 PBR-assets i Blender (`SM_CalicheLift_PaperBag`, `WasteSack`, `CheckFuelNote`, `PrizeWheelStand`, `PrizeWheelPointer`, `TradeToken`, `CeilingTBars`, `ShopPlinth`, `EastWindowBand`), våt/blank oljesheen på forplassen (`gas_grime.json`), `GooseTrim 0.18` for skarpt takskilt, økt strip av bakte varer (5 196 flater fjernet, 200 gjenstående på tvers) og `CircuitMatchesForTest` rettet for `ScannerBeam`/`ScannerBeamLift` (`GetVisibleFlag()`).
- **Etappe 3 (D325, `e0f957bc2` -> flettet `72cff6df8`):** Vekslebart 365 nm UV-filter på lommelykten i Night Shift (`s47.caliche.UvFlashlight`, `U`-tast, synkronisert med ID-kortsjekk fra natt 9 og 3 UV-merkinger), 3-fase `Prepare -> Hunt`-spenning (`s47.caliche.HuntTension`), sikringsboks-drønn etter strømbrudd, 8 s jegeragitasjon ved nært pistolskudd, tørre 1986 New Mexico-kundekommentarer ved blod/tomme hyller fra natt 2, responsivt nærblikk (`s47.caliche.LiveCounter`), `Muteki Taiga` retning rettet (`YawOverride = 90.`) og oppdatert `caliche-shift-test.py:49` for `outage`.
- **Etappe 4 / Låst fasit (D326, `4609bd428` -> `40c8efef0`, uassets `b89cb5c0a`):** Fjernet `SM_CalicheLift_EastWindowBand` etter Toms låste referansebilder; lagt til `SM_CalicheLift_CeilingVents` og `SM_CalicheLift_WallJunctionBox` (`"120 / 240V"` u-speilvendt mot vest); rettet `normal_from_height` OpenGL (`_N.png`) vs DirectX (`_N_DX.png`) normal-retning på tvers av alle 10 CounterExtras/ShellExtras-meshes (108/108 import-sjekker PASS); oljet valnøttpanel og vinylgulv justert i `gas_look.json`; `floor-aisle-wear` og `floor-counter-front-wear` lagt til i `gas_grime.json` uten `KeepOuts`-konflikt.
- **Verifisert i D326:** `gate-quick.py` **PASS** (`syntax` 2s, `build` 30.2s, `self` 184.3s), Blender Cycles-forhåndsvisning + hodeløs Unreal-import (`native-import.json` 108 sjekker **PASS**), pakke `smoke` **PASS**, pakkede ruter **PASS** (`outage`, `first-sale`, `focus`, `take-fx`), og `capture_one_station.py` **PASS** i `invasion` (`WM_DELETE_WINDOW` exit 0, 7/7 bilder) og `nightshift` (`PASS one station (Night Shift)`, 5 bilder inspisert i `~/scratch-bm/d326-codex/one-station-20261209-011637/nightshift/`, tidsavbrudd 40s på bilde 13).
- **Kjent pre-eksisterende FAIL & UNVERIFIED:** Full `gate.py` (`rx`/`evidence`/`regress`) er ikke kjørt på nytt etter D325 (kun `gate-quick.py` + 4 Night Shift-pakkeruter + `one-station` kjørt i D326); `backroom-hunt-hide-on` fra D318–D320 er ikke kjørt om igjen i D326. Live spilling av Tom (inkludert visuell kontroll av 365 nm UV-stråle, nye hendelser i Night Shift og nærkontroll av `WallJunctionBox`) er **UNVERIFIED** til Tom spiller kandidaten.

## Caliche Night Shift 0.9.321 og 0.9.322

- **D321 er standardinstallasjonen.** Kilde `61581e5dfc32238f7519282488de6a6eea95fd64` på `codex/caliche-originalbutikk`. Alle 54 rutene er verifisert mot Linux-pakken, inkludert de 21 som ble kjørt om igjen etter driverstoppet. Installasjonskvitteringen bekrefter 342 uendrede lagringsfiler. [Stempelur, EXIT og skap i installert spill og Blender](../Design/World/CalicheNightShift/D321Modellkontroll/README.md)
- **D322 er pakket som egen spillbar kandidat.** Kilde `60e1302f9ac3755f6893296f8d729f853483a594` på `codex/caliche-originalbutikk`. Kandidaten har importert butikkvindu, neonlys, stasjonsskilt og effekter når jegeren tar betjenten i bakrommene. Instruksen ved stempeluret er flyttet over kortrackene. Flettegate, Vulkan-røyktest, 11 058 selvtester og seks målrettede ruter mot pakken besto. Editorprøven gikk fra tittelskjermen gjennom seks kunder til signert kort og neste vakt.
- **Visuell stasjonsprøve i pakken.** Butikkvindu, neon og stasjonsskilt besto i Night Shift, Freeform, Invasion på Caliche Street og handleturen i Dead Air County. Lys fra fasadelampene vasker ut deler av skiltingen like over vinduet om natta. Den automatiske Invasion-prøven krasjet i musikkoppryddingen ved lukking av vinduet etter bestått stasjonsprøve. [Sammenlign bilder fra de fire modusene](../Design/World/CalicheNightShift/D322SkiltOgVindu/README.md)
- **Lokale kvitteringer.** `~/scratch-bm/night-20261207/rel321/routes-54-verified.json` og `~/scratch-bm/Signal47-day-20261106/d321/installed.json` for D321. Start D322 fra `~/scratch-bm/Signal47-day-20261106/d322/candidate/Play.sh`. Pakkens manifest og Vulkan-kvittering ligger i samme leveringsmappe. Bruk en isolert profil ved nye prøver.

## Caliche Night Shift 0.9.318: lyd, nærblikk, skjulerom, modelløft bølge 2 og runde 3

**Status:** installert 8. des. ca. kl. 05.53 fra `c20ebfab2` på `codex/caliche-originalbutikk` (kvittering `d318/installed.json` er PASS, rollback er D317-pakken). Bygd: gaten (bygg og selvtest) besto. Prøvd: de nye rutene besto i editorbygg (fire runder, siste `try r4`, alle PASS), og rutekjeden mot selve pakken besto med 34 av 34 ruter. Ikke spilt av Tom, og utseendet er ikke bedømt av ham.

Innhold, hvert bak egen bryter (1 = ny, 0 = D317):

- Lyd, `s47.caliche.Sounds`: tolv egne lyder (dørklokke inn og ut, slangeklokke per aksel, bilmotor, tut, pistolklikk, kasse, diskklokke, kjøledisk). Naturlyden er åpen på forplassen og i gården. Funn: natta sto låst «innendørs» i hele Night Shift, og jegerens skritt spilte ikke. Begge rettet. Ti av lydene er sendt til Tom som WAV, ikke hørt av ham.
- Nærblikk, `s47.caliche.CloserLook`: zoom med høyre mus. Øynene teller fra 60 m med linsa. Slippes når skiftet stopper og når betjenten er tatt.
- Skjulerom, `s47.caliche.HideRooms`: vaskerom låses innenfra. Jegeren følger sporet, leter i skjulerommene, banker på låst dør, kan bryte låsen og åpner aldri varemottaket. Av i samspill.
- Modelløft bølge 2: `s47.look.GasModels.Canopy`, `.Doors`, `.Goods` og `.Pumps` (kalesje, dører, varer som solgte enheter, pumpeøy). Beholdningen tegnes som enheter etter lagertallene, med kartonger og bakromsdører. Gavlene A, B og C og én kjølerhylle er enheter. Resten av varene er fortsatt bakt.
- Runde 3, fem nye moduler: `s47.caliche.TrueForm` (forvandling, én per natt, kan skytes og bli nattens jeger), `s47.caliche.Gore` med `GoreLevel` og `GoreDecals` (blod og gørr, Niagara og decals), `s47.caliche.Traffic` (biler som kjører inn, parkerer og kjører ut) og `s47.caliche.Restless` (urolige kunder som stjeler hvis de ikke blir sett til). De er koblet sammen, og ruten `night-all` kjører alt på samtidig.
- Feil funnet av de første motorkjøringene og rettet: varematerialet manglet instansflagget (varene sto svarte), kalesjens linser var mørke, jegeren så gjennom lukkede bakdører (modelldørene har ingen kollisjon), og modelløftet slapp sikt og skudd gjennom alle utbyttede objekter (disk, hyller, kjøler, pumper, dører). Den siste feilen gjelder også den installerte D317. Dessuten flere rutefeil (`transform`, `traffic`, `night-all`).

Åpent i D318:

- Ruten `backroom-hunt` (og `-hide-on`) er foreldet: den bygger på stasjonens eldre oppsett og trenger nye veipunkter. Den er tatt ut av kjeden.
- 630 gamle vareflater ligger igjen i stasjonsmeshet (stripepass bølge 2 fant dem på tvers av kant).
- Blodlooken er bare bedømt fra to bilder av Claude. De svarte firkantene i decalene er ikke lenger sett i siste bilde, men er ikke prøvd av Tom.
- Meshretningen på tre kjøretøy er ikke kontrollert.
- Glimt (S6) og spesialgjester (S3) er ikke med i D318; de kom i D319. Førti lokale (S7) er ikke startet.
- Tom har åtte åpne spørsmål om runde 3 i `ROUND3-PLAN.md`. Claudes standarder til da: gørrnivå 3 og spesialgjester som aldri jakter.

## Caliche Night Shift 0.9.319: glimt, spesialgjester og bakkamera ute

**Status:** installert 8. des. ca. kl. 07.30 (`d319/installed.json` PASS). 42 av 42 ruter besto mot pakken. Kilde `638a26d71`. Ruta `odd-visitors-9` var tatt ut av kjeden (se under). Ikke prøvd av Tom.

Innhold, hvert bak egen bryter (1 = ny, 0 = D318):

- Glimt (S6), `s47.caliche.Glimpses`: glimt av skapninger ved veien, i kassevinduet, i gangen på CAM 01, ved pumpene, under en parkert bil og bak betjenten fra natt 9. Et glimt som er sett flytter jaktstarten.
- Spesialgjester (S3), `s47.caliche.OddVisitors`: den lille i skjorte og hatt med den for nye sedelen, sangeren i den rosa cabrioleten som holder jaktvarselet i høyst 75 sekunder og gir driks, og den store hårete ved søppelcontaineren. Sangen spilles ikke, fordi lisensstatusen til innspillingen ikke er dokumentert.
- CAM 02 flyttet ut bak bakdøra, bak `s47.caliche.RearCamOutside` (0 gir den gamle innevisningen akkurat).
- Dokumenter for D317 og D318.

Åpent i D319:

- Skuddet mot den hårete gjesten (neste lokale går ut) er ikke pålitelig i D319: en kopi som står ved kassa bruker opp virkningen. Rettet i `e30be5c56` på `claude/int-d319-20261208`, men ikke bygd og ikke med i D319. Ruten `odd-visitors-9` er tatt ut av D319-kjeden av den grunn (feilet i `try r6` på siste steg).
- De skriptede «avslørt»-bildene av glimtene og sangeren viser ikke figurene (kameraretning). Plasseringen er derfor ikke sett av noen.
- Alt de åpne punktene i D318 over gjelder fortsatt.

## Caliche Night Shift 0.9.317: modelløft bølge 1 synlig i butikken

**Status:** installert 8. des. ca. kl. 03.09 fra `37cfe8faf` på `codex/caliche-originalbutikk` (kvittering PASS, rollback er D316-pakken). Bygd og gatet. Prøvd mot pakken: 23 av 23 ruter besto. Ikke spilt av Tom, og utseendet er ikke bedømt av ham.

Innhold: seks bygde modeller (checkout_kit, counter, gondola, cooler_wall, tube_fixture, yard_bin) er importert og vises i spillet når `s47.look.GasModels` og de seks delbryterne er på. Stripepass fjerner de gamle delene, og lagermerkene følger modellen. Fangsten fra pakken viser alle seks modellene. Fra bildene (Claudes vurdering, ikke Toms): den svarte flekken på gulvet ved varestativet er en skygge, ikke slitasje, og finnes også med modellene av.

Kjent feil: modelløftet slipper sikt og skudd gjennom utbyttede objekter. Rettet først i D318 (`8ded60ad4`).

## Caliche Night Shift 0.9.316: fotolook runde 3, kontrakt med to slutter og hel butikk skive 1

**Status:** installert 8. des. ca. kl. 01.50 fra `7c1304dd9` på `codex/caliche-originalbutikk` (kvittering PASS, rollback er D315-pakken). Bygd og gatet: bygg og selvtest besto i gaten. Prøvd mot pakken: 23 av 23 ruter besto (åtte nye eller endrede: `retry-reshuffle`, `ending-clean`, `ending-taken`, `whole-shop`, `staff-struck`, `staff-left`, `tall-provoked`, `fullwalk`, pluss de 15 fra D315). Ikke spilt av Tom, og utseendet er ikke bedømt av ham.

En første pakke av samme versjon ble lagt til side fordi tre ruter feilet på feil i testdriveren, ikke i spillet (bryterlønn natt 7 og senere i tallfixturen, og `fullwalk` ventet på gammel kassetekst). Samtidig var innelyset i look runde 3 for mørkt i bilder fra pakken. Begge deler er rettet før den installerte pakken (`b5657027b`, `a076fa6b9`).

Innhold, hvert bak egen bryter (1 = ny, 0 = D315):

- Fotolook runde 3 myknet etter bilder: `s47.look.GasPhoto.Falloff`, `.Specular` og `.Grade`. L-10 skitt og slitasje, L-11 hyllepynt (prislapper, løse pakker, kartonger) og L-12 vindusrefleks (nattvindu som speiler rommet, av ved strømbrudd).
- G-12 `s47.caliche.RetryReshuffle`: en ny prøve etter tap stokker om kopiene.
- G-13 `s47.caliche.ContractEnding`: kontrakten på 15 netter med to slutter, HANDED OVER CLEAN og DAY SHIFT TAKEN. Sluttbalansen står i `ENDING-DESIGN.md`: pistolkreditt bare fra natt 10 og høyst to, natt 14 uten avløser, og den høye skikkelsen avgjør ett merke.
- Hel butikk, skive 1, `s47.caliche.WholeShop`: fire nye seksjoner, kartonger og bestillinger, lagret på tidskortet. Hull vises på hyllekanten, ennå ikke som manglende varer.
- Modellkode (`s47.look.GasModels` og seks delbrytere). Gjør ingenting før modellene er importert.

Kjent og åpent ved D316: en for svart flekk på gulvet ved varestativet ble sett i bilde fra pakken. Senere funnet å være en skygge (se D317). Seks forbedrede modeller er bygd i Blender, men ikke importert (stripepass og import følger `LIFT-RUNBOOK.md`, neste motorvindu). Fire til lages (varer som enkeltenheter, dører, pumpeøy, kalesje). Alt som bare kan sjekkes i spill, står i `PLAN.md` og designene. Hva spilleren merker følger planen, ikke et bevist forløp.

## Caliche Night Shift 0.9.315: spilløkka i Night Shift (G-01 til G-11)

**Status:** installert 7. des. ca. kl. 22.58 fra `19774e56d` på `codex/caliche-originalbutikk` (kvittering PASS, rollback er D314-pakken). Bygd og gatet: selvtesten besto i gaten. Prøvd mot pakken: 15 av 15 ruter besto (11 nye og 4 gamle). Ikke spilt av Tom, og utseendet er ikke bedømt av ham.
Pakken inneholder også fotolook runde 2 (tallene er justert i motoren, se D314).

Revisjonen i `LOOP-AUDIT.md` fant hull i løkka, og elleve punkter er skrevet, hver bak sin egen bryter (1 = ny oppførsel, 0 = d313). To uavhengige gjennomganger fant og rettet kritiske feil før gate, blant annet at G-01 aldri kjørte fordi `Depart()` fanget den serverte kopien. Rutene er kjørt mot pakken (se under).

- G-01 `s47.caliche.CopyLeavesWrong`: en betjent kopi går langs veggen til den blå containeren og blir stående der med to røde øyne.
- G-02 `s47.caliche.CopyClaimsAccount`: kontoen til en betjent kopi står som død på tidskortet neste natt. Tak: minst fire levende kontoer.
- G-03 `s47.caliche.TurnedAwayReturn`: fra natt 5 kommer en avvist kopi som ikke er skutt tilbake etter stengetid, med en kort jakt.
- G-04 `s47.caliche.CopyRamp`: flere og mindre synlige kopier utover kontrakten, opptil fire fra natt 9.
- G-05 `s47.caliche.WatcherNights`: skikkelsen ved veien er der hver natt og står ett steg nærmere for hver natt du har sett rett på den. Nytt lagringsfelt `watcherStep`.
- G-06 `s47.caliche.CarryInjury`: treff gir lavere maks helse neste natt (gulv 60) til førstehjelpsskapet er brukt. Nye lagringsfelt `healthCap` og `deathNotices`.
- G-07 `s47.caliche.ReliefCopyHunts`: en avløser med feil merke er med i jakta.
- G-08 `s47.caliche.LocalPatience`: en lokal med mer enn fire spørsmål sukker og dropper ekstravaren. En kopi svarer rolig.
- G-09 `s47.caliche.PestPayScale`: skadedyrlønn i kassas skala, 25 cent per dyr og $1,25 i bonus.
- G-10 `s47.caliche.EchoNights`: containeren banker igjen natt 7, og høy kollega kommer også natt 11.
- G-11 `s47.caliche.Night13Mirror`: natt 13 har dagsjåføren stasjonens kjeledress og samme DESK-nummer som du stemplet med.

Elleve nye prøveruter i `Scripts/caliche-shift-test.py`: `copy-depart`, `turned-away-return`, `relief-copy`, `copy-ramp`, `patience`, `echo-knock`, `mirror`, `copy-claims`, `watcher`, `watcher-unseen` og `carried-injury`. Rutene ble kjørt mot kandidatpakken sammen med fire eldre (`station-watch`, `yard-bin`, `footsteps`, `tall-quiet`): 15 av 15 besto. Ruten `turned-away-return` måtte kjøres to ganger: første gang ga spillet PASS og avsluttet 0, men kvitteringen ble ugyldig fordi en annen Unreal-prosess startet (kilden er ukjent). Andre kjøring besto. Spillet besto altså begge ganger. Rutene viser at hver mekanikk kan utløses og lagres, ikke at den merkes eller er god å spille.

Kjente hull, ikke rettet og bare mulig å sjekke i spill: en mislykket natt med Avslutt og Fortsett gir skaden fra siste signerte kort. Samspillgjesten ser ikke kamera-øyne riktig natt 7 og senere. Jaktstart ved pumpeøya (7989,75 / 2058,2) og vinduet (7985,4 / 2070,4) kan ligge i geometri og er ikke sjekket i spill. «Sett»-testen for øynene natt 7 og senere er ikke prøvd, og øynene forsvinner innen 3,5 m gjennom vegg. Patience-ruten natt 2 og senere er ikke gjort. Jakt fra G-03 og G-07 teller i `HuntsSurvived` (én linje å snu). Beskrivelsene av hva spilleren merker følger planen, ikke et bevist forløp. Åpne spørsmål til Tom står i [TODO](TODO.md).

## Caliche Night Shift 0.9.314: fotolook på bensinstasjonen (L-01 til L-09)

**Status:** installert 7. des. ca. kl. 22.00 fra `d20941967` på `codex/caliche-originalbutikk` (kvittering PASS, rollback er D313-pakken). Kommer fra `claude/look-int-20261207` (`7b9b155e9`). Flettegaten (bygg og selvtest) bestod kl. 21.43, og alle effektlinjer i loggen slo inn (7 rør, 5 flater, kalesje og neon, ingen MISSING). Før og etter-bilder fra installert spill er tatt og sendt Tom. Ikke spilt av Tom.

Vurdert av Claude ut fra bildene, ikke av Tom: inne et lite, men riktig steg (tak lyser rundt rørene, gulvet brunere), rørene fortsatt grå staver. Ute for mørkt: kalesjen mistet lyspølene, og den røde neonvasken traff takkanten for sterkt. Runde 2 rettet dette i `gas_look.json` (kalesjelys opp, mindre dempet dis, rød vask ned og kortere, rør og takspill justert) og følger med i D315. Om stasjonen ser mer ut som et 1980-tallsfoto avgjør Tom. Stjernehimmelen og global tåketetthet er ikke rørt.

Hovedbryter `s47.look.GasPhoto` (standard 1, 0 gir d312-looken). Delbrytere under den:

- L-01 `s47.look.GasPhoto.TubeGlow`: takrørene lyser som staver med halo.
- L-02 `s47.look.GasPhoto.Fixtures`: lys per armatur med fall og variasjon.
- L-03 `s47.look.GasPhoto.Floor`: voksglans og riktig fliskulør.
- L-04 `s47.look.GasPhoto.Canopy`: kalesjelys og lyspøler på forplassen.
- L-05 `s47.look.GasPhoto.Spill`: vindusspill og den opplyste butikkboksen.
- L-06 `s47.look.GasPhoto.Surfaces` og `.Surfaces.Grain`: treverk, disk og himling.
- L-07 `s47.look.GasPhoto.Neon`: neon som farger omgivelsene og en sliten pristavle.
- L-08 `s47.look.TubePhase`: rør som flimrer hver for seg. Virker bare når hovedbryteren er over 0.
- L-09 `s47.look.GasPhoto.Cooler`: kjøler og fryseboks gløder.

F10 har linjene «Gas photo», «Gas canopy» og «Gas neon». Gaten fanget tre feil under gjennomgangen: L-08 lå utenfor hovedbryteren, glorie-materialet ble slått opp og advart om hvert bilde, og neonvaskene hadde faste objektnavn.

Gjenstår ved D314: L-10, L-11, L-12 og runde 3, som siden er installert i D316 (se over). Før-fangsten fra D313 feilet; før og etter ble tatt samlet etter D314 (GasPhoto 0 er d312-looken).

## Caliche Night Shift 0.9.313: N-74 til N-92

Installert 7. desember kl. 21.30 fra `2abf395f2` på `codex/caliche-originalbutikk`, oppå D312. Samlegrenen `claude/batch-pqrst-20261207` flettet batch-pq og batch-rst (`6e780e393`). Flettegaten bestod (bygg 569 s, selvtest 131 s) etter tre kompileringsrettinger. Pakken og den installerte røykprøven besto, installert selvtest ga «self test OK», og 339 personlige lagringsfiler var uendret. Rollback er D312-pakken. Punktene er ikke spilt av Tom. Linjene sier hva spilleren skal merke.

- N-74: én studielogg og én port for alle «du blir studert»-hendelsene, og binderen har en mappe der saken er deg (UNKNOWN 0).
- N-75: Wards vurdering og ROUTING 7 skriver deg inn som kilde.
- N-76: ute i mørket uten lykt blir du ikke ført i nattarket.
- N-77: natt 29-arket er måneden der du var saken, med dine egne minutter.
- N-78: lokkemerket på kartet får en prikk du ikke laget, og de lærer trikset.
- N-79: natt 30 drar de ut langs peilingen der du ble fulgt mest.
- N-80: på avreisen står noen på stedet du fotograferte fra.
- N-81: målingen din ligger i steiner på SARO-grusen natt 22 og senere.
- N-82: du våkner på minuttet du ble tatt natta før.
- N-83: der du ble tatt, forsvinner 3 til 6 minutter igjen.
- N-84: på SARO sover du tynt og må velge mellom stolen og motellet.
- N-85: øynene bruker lengre tid på mørket etter en bortføring.
- N-86: én gang våkner du ved ytterdøra med egne spor i støvet.
- N-87: uret ditt mister minutter og stilles ved OPS.
- N-88: hår der hodet lå, og Ward spør hvem som klippet det.
- N-89: kompassnåla lener seg mot stedet du ble tatt.
- N-90: bilder tatt mens kroppen leser over bakgrunnen får et grått slør.
- N-91: kroppen har et felles budsjett for ettervirkningene av en bortføring.
- N-92: nattskyene lyses av månen over et svakt himmelgløds, ikke oransje.

## Caliche Night Shift 0.9.311

Installert 7. desember fra `60711740e` på `codex/caliche-originalbutikk`. Posen i den fulle butikkbøtta kan knytes, bæres, settes ned, plukkes opp og kastes i containeren ved pumpene. Containeren står der hver natt. Natt 3 beholder bankingen, svaret og messingsjetongen. Butikken har tydeligere vareflater, mørkeblå prisskinner på originalreolen og bedre klaring ved bøtta. [Spillerbilder og visuelle prøver](../Design/World/CalicheNightShift/Soppelrunde/README.md)

D311 besto søppelrunden med virtuell Xbox-håndkontroll, natt 3, den fysiske kasseprøven og selvtesten fra installasjonen. Kontrollsummene for 337 personlige filer stemte før og etter installasjonen.

## Caliche på tvers av modusene 0.9.310

Installert 7. desember fra `ab3e7b124` på `codex/caliche-originalbutikk`. Hele veiskiltet ble flyttet 8,35 meter mot veien. Stolpesenteret står 0,85 meter utenfor veiskulderen. Neon, pristavle, fot og brukspunkt følger plasseringen. Bilder fra samme kameraposisjon i D309 og D310 viser avstanden. [Før](../Design/World/CalicheNightShift/Veiskilt/D309-fra-veien.jpg) · [Etter](../Design/World/CalicheNightShift/Veiskilt/D310-fra-veien.jpg) · [Natt](../Design/World/CalicheNightShift/Veiskilt/D310-fra-veien-natt.jpg)

D310 besto pakkeprøven ved skiltet, Night Shifts natt 3-runde og selvtest fra installasjonen. Kontrollsummene til 337 personlige lagringsfiler stemte. Spilleflyt og tidligere verifiserte bygg for begge bonusmodusene er samlet i [overleveringen](../CURRENT_HANDOFF.md).

## Caliche Night Shift 0.9.309

Installert 7. desember fra `823cf9cf1` på `codex/caliche-originalbutikk`. Den blå containeren står langs veggen mot pumpene, under butikkvinduet. Den pakkede natt 3-prøven gikk til lokket, møtte skikkelsen, tok én sjetong og fullførte vakta. Veiskiltet bruker tosidige røde og blå neonrør, med den gamle rammen, stolpen og pristavla. Skiltet ble kontrollert i dagslys og fra begge sider om natta. Installert selvtest besto og kontrollsummene til 337 personlige lagringsfiler stemte. [Veiskiltet](../Design/World/CalicheNightShift/Veiskilt/Natt.jpg) · [Containeren](../Design/World/CalicheNightShift/Veiskilt/Container.jpg).

## Caliche Night Shift 0.9.308

Installert 7. desember fra `982ef26b8` på `codex/caliche-originalbutikk`. Små batterilamper markerer sikringsruten. De felles lysstoffrørene mister strømmen og henger synlig i taket. Cola, chilikjeks og AA-batterier fylles i den opprinnelige reolen. Varebåndet er ryddet for pynt, og innringingen fra fylket besvares på dreieskivetelefonen ved kassa.

Den pakkede prøven gikk til sikringsskapet og gjenopprettet strøm, PC og kundekø. Pakken besto fysisk kassesalg, samtalen på telefonen, lagerplukk, påfyll og salg av varen som ble lagt på hylla. Installert selvtest besto og kontrollsummene til 337 personlige lagringsfiler var uendret. [Nødlys](../Design/World/CalicheNightShift/Bakbygg/D308/Nodlys.jpg) · [Varebånd](../Design/World/CalicheNightShift/Bakbygg/D308/Vareband.jpg) · [Originalreol](../Design/World/CalicheNightShift/Bakbygg/D308/Originalreol.jpg) · [Fasttelefon](../Design/World/CalicheNightShift/Bakbygg/D308/Fasttelefon.jpg).

## Caliche Night Shift 0.9.307

Installert 7. desember fra `1f0b758d5`. Ved strømbrudd viser røde batterilamper veien fra kassa, forbi hyllene og gjennom åpningen til sikringsskapet i verkstedet. Lampene slukker når hovedstrømmen er tilbake. Den pakkede natt 3-prøven gikk til skapet og brukte det. Terminalen og kundekøen startet igjen. Installert selvtest besto, og kontrollsummene til 335 personlige lagringsfiler var uendret. [Gangveien](../Design/World/CalicheNightShift/Bakbygg/D307-nodlys-fra-kassa.png) · [Sikringsskapet](../Design/World/CalicheNightShift/Bakbygg/D307-sikringsskap.png).

## Caliche Night Shift 0.9.306

Installert 7. desember fra `48cf22a9c`. Last Sale, Open All Night og County Line roterer på den rolige vakta. Dead Circuit spiller under strømbrudd og varslet fare. Something in the Lot spiller under aktiv jakt. Miksingen demper musikken under dialog og bruker spillets vanlige musikkinnstilling. Night Shift bruker SIGNAL / 47s nattlydbilde med samme romdemping som hovedspillet.

Linux-pakken besto strømbrudd og jakt med de tilsvarende musikkbyttene, samt oppstart og selvtest etter lokal installasjon. Kontrollsummene til 333 personlige lagringsfiler var uendret.

## Caliche Night Shift og SARO 0.9.305

Installert 7. desember fra `573d4a141` på `codex/caliche-originalbutikk`. Night Shift bruker SAROs eksisterende terreng, fjell, vegetasjon og utelys med egen nattklokke. Begge modusene bruker den ombygde Caliche-stasjonen med samme bakbygg. De to første skiftene har en observatør på motsatt side av veien som vises som et par lysende øyne.

Linux-pakken besto Freeform-hylleplukk, betaling, transport og Continue, Night Shift-øynene og tilnærming, fysisk varemottak og hyllepåfyll, SARO-varekjøp i Night Shift og opprydding ved kassa. Den installerte versjonen besto selvtesten. Kontrollsummene for 333 personlige lagringsfiler stemte før og etter installasjonen. [WC-gang i SARO](../Design/World/CalicheNightShift/Bakbygg/D305-SARO-WC-gang.png) · [Gata i Night Shift](../Design/World/CalicheNightShift/Bakbygg/D305-Night-Shift-oye-over-veien.png).

## Caliche Night Shift 0.9.304

Installert 7. desember fra `62fae9727` på `codex/caliche-originalbutikk`. Fire nye varer roterer i kundekurvene. Kasse og lager bruker én typet varekatalog. Pakken besto kassesalg, lagerpåfyll og samspill med én felles kvittering. Installert selvtest besto 10 593 sjekker. Kontrollsummene til alle 330 personlige lagringsfiler stemte. [Vareutvalg og måling](../Design/World/CalicheNightShift/Salgsvarer/Salgsvarer.md) · [Koderegel](../../unreal/AGENTS.md#enkelhet-typer-og-lint).

## Caliche Night Shift 0.9.303

Installert 7. desember fra `06edc6160` på `codex/caliche-originalbutikk`. Elleve salgsvarer har egne modeller og 1986-trykk. Cola, chilikjeks og AA-batterier bruker samme modeller fra lager og salgshylle til kassa. Den pakkede prøven besto skanning, pose og kvittering, samt telling og fysisk påfyll. Installert selvtest besto 10 592 sjekker. Alle 330 personlige lagringsfiler var uendret. [Salgsvarer og spillbilder](../Design/World/CalicheNightShift/Salgsvarer/Salgsvarer.md).

## Caliche Night Shift 0.9.302

Installert 6. desember fra `e084dcecb` på `codex/caliche-originalbutikk`. Kundetavla henger over brødhylla. Lagerdøra har fri karm og reolen ender i en gavl. Colaboksene står på hylleflaten ved riktig merke. Kjøleskapet står langs nordveggen, og søppelbøtta har brukspunkt bak kassa. Gangruten, fysisk varepåfyll og plakatfunksjonen besto fra pakken. [Før og etter i spillet](../Design/World/CalicheNightShift/Bakbygg/Inventarkontroll-D302/01-for-og-etter.jpg).

## Caliche Night Shift 0.9.301

Installert 6. desember fra `f29c1a3f3` på `codex/caliche-originalbutikk`. Bakbygget har to innvendige WC, direkte dør til butikklageret og en personalrunde gjennom verkstedets delelager. Verkstedporten har fri front. Stasjonsfasaden har rød sokkel og gesims, mørkeblå stripe og begge opprinnelige takhøyder. [Plan og fasader](../Design/World/CalicheNightShift/Bakbygg/Byggenotat.md).

Den pakkede spillprøven gikk fra kassa gjennom verksted, lagre og WC, ut varemottaket og tilbake til et salg på 3,69 dollar. En egen pakkeprøve besto mottak, telling, kontroll av feil varerad og fysisk påfyll. Selvtesten besto 10 592 sjekker fra installasjonen. Alle 330 personlige lagringsfiler hadde samme kontrollsummer.

## Caliche Night Shift 0.9.300

Installert 6. desember fra `f3524f3ab` på `codex/caliche-originalbutikk`. Lager og to WC ligger utenfor vestveggen. Kunden kommer fra pumpene, vareleveransen fra gårdsplassen. Begge rutene er gått med virtuell håndkontroll i Linux-pakken. Kasseapparatet tar betaling etter skanning. Fylkes-PC-en viser kundeopplysninger, kameraer og kassajournal. Cola, chilikjeks og AA-batterier har synlig beholdning og fysisk påfyll. [Bilder fra pakken](../Design/World/CalicheNightShift/Originalbutikk/d300-vestfloey.jpg).

## Dead Air County 0.9.299

Installert 6. desember 2026 fra `c5be7e9a71780a16110dd6b61bae0a002fcb14dc` på `codex/dead-air-localradio-1206`. Dead Air County, Freeform og Caliche Night Shift bruker samme hovedmeny. Studioet har to belyste telefonknapper, separate fadere og signalstyrte VU-målere. Portkortet har foto og leseforstørrelse. [Samme kameravinkler i D298 og D299](../Design/World/DeadAirCounty/D298-D299-studio.jpg)

Fra miksebordet kan DJ-en gå til Caliche Motor Service, møte betjenten, kjøpe en C-60 for 2,49 dollar og gå tilbake med kvitteringen. I pakkeprøven gikk den samme plata uten avbrudd fra studio til gate og butikk. Spolene lot spilleren ta opp Ben på begge måter. Med kjøpt kassett kunne DJ-en også krysse Ettas forklaring mot salgstiden, spille butikkens B-side og svare på takkesamtalen. På turen gikk sendeklokken 1144,917 sekunder mot Freeforms 2289,835. Lesetid er skjermet fra saksfristen. [Bilder fra den pakkede sendingen](../Design/World/DeadAirCounty/D299-over-gata.jpg)

Pakket kjøpsrute og installert reservespole ga henholdsvis *The County Witness* og *The Borrowed Voice*. Spilleren gikk tilbake til tittelen og stemplet inn på vanlig butikkvakt. En separat installert prøve viste nynningen ved fryseren, butikkradioens stasjons-ID 1,08 sekunder senere og gjenbesøk for kaffe til 40 cent. Prøvene brukte virtuelle Xbox-kontrollere gjennom Linux/SDL og egne profiler. Den installerte selvtesten bestod 10 592 sjekker, og kontrollsummene til alle 328 personlige lagringsfiler stemte etterpå. Ved kaffetur kan Ben-arket vise den samme returmeldingen to ganger. [Kaffe og fryserkunden i installert spill](../Design/World/DeadAirCounty/D299-kaffe-og-fryser.jpg)

## DEAD AIR COUNTY i 0.9.298 (D298)

Installert 6. desember 2026 fra `f4e633fd090d95469fe9f72f37bba25dec86c73e` på `codex/dead-air-archive-1206`. Fylkets tre første saksark varsler drapet på sendetekniker Tomas Vela. I den fjerde saken må operatøren avlytte to identiske stemmer, dekke sendingen med en plate, finne en spole, spille den ved klippebenken og komme tilbake for å instruere fylkets bil. Åstedsfotografiet kan åpnes fra saksarket. Rapporten har fire mulige utfall.

I den pakkede Linux/Vulkan-versjonen gikk spilleren 28,88 meter med en virtuell Xbox-kontroller og nådde *The County Witness*. I en ny profil fra installert spill gikk spilleren 26,61 meter, valgte en annen spole og nådde *The Borrowed Voice*. Begge rundene startet fra tittelskjermen og gikk videre til bensinstasjonen etter sendingen. Selvsjekken dekket alle fire utfallene. De 328 personlige lagringsfilene hadde identiske kontrollsummer etter prøvene. Installasjonskvitteringen oppga 115,59 GB ledig. [Bilder fra pakken](../Design/World/DeadAirCounty/D298-spillbilder.jpg) · [Alternativ sluttrapport fra installert spill](../Design/World/DeadAirCounty/D298-alternativ-slutt.jpg)

## DEAD AIR COUNTY i 0.9.297 (d297)

Installert 6. desember 2026 kl. 14.12 på Linux fra `9d01cc1c3d1a66a9582d8384ffad54d5d42ca916` på `codex/dead-air-county-1206`. Hovedmenyen har både DEAD AIR COUNTY og Caliche Night Shift. En sending på 1420 AM har tre innringere, to platesider, fylkespapirer og en sluttrapport for åtte personer. [Bilder fra den pakkede sendingen](../Design/World/DeadAirCounty/1420-am-i-spillet.jpg)

Med virtuell Xbox-håndkontroll spilte pakketesten begge platene, leste arkivpapirene, rettet en overdøvet beskjed og fikk alle åtte hjem. Fra sluttrapporten gikk samme spiller tilbake til tittelen og stemplet inn i bensinstasjonen. En egen logikkprøve endte med fem og med null reddet. Installert selvtest besto 10 592 sjekker. Alle 328 personlige Saved-filer hadde samme innhold etter installasjonen. D296 er bevart for tilbakerulling. [Installasjonskvittering](/home/tom/scratch-bm/Signal47-day-20261106/d297/installed.json)

## Caliche Night Shift i 0.9.296 (d296)

Installert 6. desember kl. 13.18 fra `20ded42052bb9c650f9eb2a19466e1f1375613f0` på `codex/caliche-yard-bin-1206`. Butikken har igjen trepanelet og det varme lyset fra D289. Ved disken kan betjenten bruke tidskort, kasse, fylkesarkiv, servicemanual og sikkerhetsmonitor. På fylkes-PC-en åpner **Station watch** tre direktebilder av salgsgulvet, bakdøra og pumpene. [Sammenlign utsikten fra kassa](../Design/World/CalicheNightShift/Butikk1986/d296-kassa-sammenligning.jpg) · [Se menyene og de tre kameraene i spill](../Design/World/CalicheNightShift/Butikk1986/d296-menyer-og-kamera.jpg)

En virtuell Xbox-håndkontroll gjennom Linux og SDL gikk fra tittelskjermen via innstempling til kunden, fylkes-PC-en og kassa. Bytte til tastatur og mus og tilbake ga riktige hint. Fysisk håndholdt kontroller er uprøvd. Den pakkede prøven dekket også fysisk varelevering, påfylling, gårdsplass og begge WC-dører. Den installerte Vulkan-versjonen besto 10 590 selvtestsjekker. Alle 328 personlige Saved-filer hadde samme innhold etter installasjonen. [Pakkeprøver](/home/tom/scratch-bm/Signal47-day-20261106/d296/tested.json) · [Installasjonskvittering](/home/tom/scratch-bm/Signal47-day-20261106/d296/installed.json)

## Caliche Night Shift i 0.9.294 (d294)

Installert 06.12.2026 kl. 07.40 fra `619eb3b3f67c7ed8af7b0bc8f58644abe5a57aab` på `codex/ufo-historie-runde11-20261128`. Når lyset kommer tilbake på tredje vakt, kan du la skikkelsen ved døra stå eller provosere den. På sjette vakt kan du be en besøkende levere tilbake en cola. Lar du vedkommende gå, fører kassa 65 cent i svinn. Under jakt kan jegeren høre skritt bak en vegg. Snik deg bort mens den undersøker der lyden kom fra.

To lokale spillprosesser prøvde kundestemme og skifte av replikk under et delt intervju. Fluktruten ble prøvd med 45 bilder i sekundet. I første pakkeforsøk med fri bildefrekvens fikk jegeren øye på betjenten igjen ved hjørnet. [Spillprøver](/home/tom/scratch-bm/Signal47-day-20261106/d294/verified-functions.json) · [Installasjonskvittering](/home/tom/scratch-bm/Signal47-day-20261106/d294/installed.json)

## Caliche Night Shift i 0.9.293 (d293)

Installert 06.12.2026 kl. 05.47 fra `ce8625b1be78ef78f1f2d627fa412879f3a42084` på `codex/ufo-historie-runde11-20261128`. Butikkvarene har lesbart trykk, og to betjenter kan dele intervju eller dra gjennom bakrommet. I den pakkede parprøven åpnet gulvbetjenten WC fra innsiden under fellesjakt. Lønnskrav, varemottak og varesvinn har egne linjer i oppgjøret. Installasjonen lot alle 328 personlige lagringsfiler stå urørt.

## Caliche Night Shift i 0.9.292 (d292)

Installert 06.12.2026 kl. 04.03 fra `b439be106cfd507defb41c43819f5527a8bb0a2c` på `codex/ufo-historie-runde11-20261128`. I Linux-pakken gikk betjenten fra kassa gjennom verkstedet og begge toalettene, kastet papirrullen og fullførte samme salg etter returen ut bakdøra. På vakt fem ble én feiltelling rettet, én mottatt vare lagt på riktig hylle og tatt av en kunde. Oppgjøret førte $1,50 én gang. Under jakt fulgte alien inn på lageret. Nordveggen brøt sikten mens betjenten gikk rundt dørkarmen. Gårdsplassen har en skiltet vei tilbake til pumpene. Prøvene kjøres på egne profiler. Installasjonen bevarte 328 filer i spillerens Saved.

## Caliche Night Shift i 0.9.291 (d291)

Installert 06.12.2026 kl. 02.10 fra `547afb1135a7c0645aba3716e02f04edf6150129` på `codex/ufo-historie-runde11-20261128`. Betjenten kan ta imot et fysisk kort ved skanneren og se kunden gå ut med vareposen. Hender og pistol deler et utstyrsbelte. Ved sikting får én kunde eller vare et omriss. En annen spiller kan delta fysisk ved disken.

Sju isolerte ruter besto i Linux-pakken. Skadedyrvakta ble prøvd både ved full fangst og ved tidsavbrudd. To separate spillprosesser delte én kvittering på 2,90 dollar etter at gulvbetjenten kom inn midt i handelen. Den installerte selvtesten besto 10582 sjekker. Alle 328 filene i spillerens Saved var uendret.

## Caliche Night Shift i 0.9.290 (d290)

Installert 06.12.2026 kl. 00.24 fra `a14a688b8d62fdceccb1816e3f68f6e8a99f3549` på `codex/ufo-historie-runde11-20261128`. På kundevakta kan betjenten stille spørsmål fra fylkesfila, beholde kundens svar og føre det på oppgjøret. Kundene tømmer tre faktiske hyllerader. Spilleren sorterer varene, kan trykke og flytte en plakat og kan bryte kontakten etter et angrep for å forbinde en skade. En annen spiller kan delta fra fylkes-PC-en.

Seks isolerte ruter besto i Linux-pakken. To spillprosesser delte kvittering, stans i handelen og gjentilkobling. Installert selvtest besto 10582 sjekker. Filkontrollen bekreftet 328 uendrede filer i spillerens Saved.

## Caliche Night Shift i 0.9.289 (d289)

Installert 5. desember kl. 22.05 fra `dfb8eabe5e8899d23a7a3c1db542656dd9c44765` på `codex/ufo-historie-runde11-20261128`. Kunden står synlig under samtalen. Spilleren kan undersøke fire kjennetegn og holde svarene opp mot fylkes-PC-en. Hele handlekurven ligger på disken. Hver vare går i posen før betaling på kassa. Etter et væpnet inngrep kan spilleren bære ut ødelagte varer og vaske gulvet. Fem messingsjetonger gir ett forsøk på serviceklubbens premiehjul.

Sju isolerte ruter i Linux-pakken besto. Kassaprøven kontrollerte gjentatt spørsmål, tidlig betaling, salg, sjetonger og premie ved neste innstempling. De øvrige prøvde inngrep og rengjøring, jakt, strømbrudd, siste vakt og begge svar på fylkesmeldingen. Installert selvtest besto 10579 sjekker. Filkontrollen fant 328 uendrede filer i spillerens Saved. [Modus og vaktforløp](../Design/World/CalicheNightShift/README.md).

## Caliche Night Shift i 0.9.288 (d288)

Installert 5. desember kl. 20.18 fra `90dd467e0` på `codex/ufo-historie-runde11-20261128`. Bonusvalget **CALICHE NIGHT SHIFT** åpner en kontrakt på tretten vakter. Kortleser, åtte modellportretter, direkte kundekontroll, UV-segl og oppslag på fylkes-PC knytter den enkelte kunden til en etterprøvbar avgjørelse. Tavla viser nattas betalte arbeid. Et svar om Elena på vakt 12 bestemmer hvem som kommer til verkstedporten på vakt 13. Ved daggry venter skyssen ved pumpa nærmest veien. [Spillerforløp og referanseopptak](../Design/World/CalicheNightShift/README.md).

6 isolerte ruter i Linux-pakken besto. Vakt 13 ga seks kortlesninger med to brudd i UV-seglet og $2,75 i ekstraarbeid før sjåføren signerte. Begge svar på fylkesmeldingen ble prøvd via retur til hovedmenyen. En avbrutt prøve forkastet det usignerte svaret. Øvrige ruter dekket kundeinngrep, strømbrudd og jakt. Installert røyktest besto 10579 selvtestsjekker. Alle 328 filer under Saved beholdt innholdet. Tilbakeføringsbygg er d287.

## Caliche Night Shift i 0.9.287 (d287)

Installert 5. desember kl. 19.33 fra `947f612a3` på `codex/ufo-historie-runde11-20261128`. Velg **CALICHE NIGHT SHIFT** i startmenyen. Kassa, den fysiske fylkes-PC-en og skiltet på bilen er egne arbeidssteder. Kundekort, portrett, messingbrikke og kjøreordre kan sammenholdes. En betjent som griper inn med stasjonspistolen kan stoppe en alien eller skyte en lokal. Da viser fylkesregisteret dødsfallet. [Forløp og sammenligning med demoen](../Design/World/CalicheNightShift/README.md).

Åtte isolerte kjøringer i Linux-pakken dekket vaktoppgjør, riktig og feil inngrep ved disken, avstemming av bilregisteret, ren vakt, skjul og fangst ved første jakt, flere jegere, blikk og avledning samt gjenoppretting av skranke-PC etter strømutfall. Testene brukte normal meny og interaksjon med styrt plassering og kortere ventetid. Installert røyktest besto 10578 selvtestsjekker. Alle 328 filer under Saved beholdt innholdet. Tilbakeføringsbygg er d286.

## Caliche Night Shift i 0.9.286 (d286)

Installert 5. desember kl. 18.39. Velg **CALICHE NIGHT SHIFT** i hovedmenyen. Betjenten tar imot seks kunder på bensinstasjonen, sammenholder legitimasjon, messingbrikke og muntlige svar med registeret, betjener pumpa og avstemmer kassa. En fremmed som kommer gjennom kan vende tilbake etter stengetid. Bonusskiftet har eget tidskort og brukes fra tittelmenyen. [Skiftets forløp](../Design/World/CalicheNightShift/README.md).

Tre prøver gikk fra hovedmenyen i Linux-pakken med egne testprofiler. Ved korrekt kundekontroll kunne betjenten levere seks kundebilag og tre butikkjobber og åpne neste vakt. I jaktprøven slapp 2 fremmede gjennom. Betjenten sikret inngangene og overlevde bak reservedelsskapene. Ute på fortauet ble betjenten tatt og kunne prøve den samme vakta på nytt. Prøvene brukte kontrollerte spillerplasseringer og raskere venting. Den eksisterende testsaken beholdt samme innhold.

Bygggrunnlag `796903922` på `codex/ufo-historie-runde11-20261128`. Bygg, selvtest og røyktest besto. Den installerte utgaven besto 10574 selvtestsjekker, og alle 328 filer under Saved var byteidentiske etter installasjon. Tilbakeføringsbygg er d285.

## Dag 3 og natt 3 i 0.9.285 (d285)

Installert 5. desember kl. 17.34 fra `codex/ufo-historie-runde11-20261128` (`538aa4485`). Flettegaten besto bygg og selvtest. Begge rutene besto i isolerte profiler i Linux-pakken. Den installerte versjonen besto røyktesten med 10570 selvtestsjekker. Alle 328 filer under Saved var byteidentiske. Tilbakeføringsbygg er d284.

- Etter en registrert rutinejobb kan spilleren ta en frivillig måling av 3C 286. Fra kl. 13.00 kunne operatøren velge å vente til kilden ble synlig kl. 17.15. Dagsopptaket overlevde Continue. Ved å gjenta målingen etter skumring fikk operatøren samme antennerespons i begge originaler ved 1419,952 MHz. Ward kvitterte for originalene og de fire merkene ved vindmølla på Baca.
- Operatøren som valgte skumring direkte, kunne følge Dale til samme sted og rapportere de fire merkene. Ward kvitterte for feltfunnet alene. Årsaken sto åpen i begge rapportene.

[Prøveresultater og oppfølging av tempo](../Design/World/FreeformEtterforskning/DAGSKIFT_OG_SJANGER.md#begge-rutene-i-linux-pakken).

## Installert 5. desember kl. 12.51, versjon 0.9.284 (d284)

Bygggrunnlag `3bc8c25a4` på `codex/ufo-historie-runde11-20261128`. Flettegaten besto bygg, selvtest, natt 3, finale og foto. Linux-pakken besto samme natt 3- og finaleprøve, og standardinstallasjonen besto røyktesten med 10570 selvtestsjekker. Alle 328 filer under Saved var byteidentiske før og etter. Tilbakeføringsbygg er d281 (`2dae71f57`). Nye lagringer bruker formatrevisjon 2, så eldre bygg stanser før de kan forkaste finalefasen eller saksoppfølgingen.

- **Natt 3:** Feil kanal ga ingen landingsmarkering. Etter kanalbytte fikk landingsryktet forrang kl. 20.00 og beholdt samme sted etter Continue. Linjehytta ga feltpeiling som sidespor. Det undersøkte brannsporet kom på nattloggen, og Ward-kontoret kvitterte etter at rapporten var sendt.
- **Nattregi og saksflyt:** Selvtesten dekket frigitt nattkapasitet etter oversett vindusfigur og én oppfølging ved sett figur. Hive før og etter ordinære feltfunn overlevde serialisering og gjenopptak. Sakslista, detaljen og OPS viser samme neste handling.
- **Fotoregistrering:** Enkeltregistrering og `PHOTO PAY` ga samme bevis, Ward-kreditt og utbetaling ved full kvote, også etter Continue.
- **Finale:** Den pakkede kandidaten målte 47,013 sekunder fra samlet formasjon til avreise, med 47 sekunder i OPS. Continue beholdt fasen, peilingen 305° og strømbruddets frist. Én avreise og én OPS-innføring.

- **30-nettersprøven (PROOF-1):** Kjøringen 5. desember kl. 13.07–15.27 fullførte 30 av 30 netter i en isolert profil. Alle åtte automatkontroller besto. Ingen netter uten registrerte hendelser, ingen dødsfall og begge bortføringer gikk gjennom porten (natt 14 og 16). Ukesaldoene økte med 99, 40, 55 og 30 dollar. Ward lot SARO fortsette på dag 30 (`stays`). Formasjonen holdt 47,054 sekunder og OPS registrerte 47. Alle 328 filer under den installerte pakkens Saved-mapper var byteidentiske. Målet om økning hver uke står åpent etter at registrerte hendelser falt fra 8,3 til 7,9 per natt i uke 4.

[Plan og reproduksjoner](../Design/World/FreeformEtterforskning/PLAN_20261205.md). De avgrensede prøvene brukte isolerte profiler og kontrollert start og plassering.

## Installert 4. desember: 0.9.266 (d266)

Installert ca. 21:00. Full gate PASS, installert røyktest ALL PASS, selvtest 10143 OK. Lampene går ned til 6 % ved en passering (`s47.near.PassFloor`, .2 gir som før; gjelder alle lamper på kurven), ny F10-sveip «Farm pass (T)» med før-, topp- og etterbilder ved tunet, låven og huset, og F10-linja viser de dempede verdiene. Tilbakeføring d265.

## Installert 4. desember: 0.9.265 (d265)

Installert 20:26. Full gate PASS, installert røyktest ALL PASS, selvtest 10142 OK. Gårdens lamper følger passeringskurven (plan punkt 6): låvepæra, huslampa med vindusgløden og de tre stolpelampene dempes til ca. 20 % med flimring og kommer tilbake (`S47PassCurve::FarmLampFactor`, under `s47.near.LampsCrickets`). Passlinja i loggen teller lamper dempet av eierne. Tilbakeføring d264.

## Installert 4. desember: 0.9.264 (d264)

Installert 19:45. Full gate PASS, installert røyktest ALL PASS, selvtest 10142 OK. Logoen lavere i menyen (dekket VHS-merket PLAY). Plan natt for natt punkt 5 og 6: én nærhetsverdi teller også lys over et sted og ankrenes skikkelser (`s47.near.One`), og lamper og siriss følger den (`s47.near.LampsCrickets`; bare ekte passeringer demper lampene, lampene står rolig i kryptidens stillhet). Punkt 4: gjelden etter tilbaketrekking merkes (`s47.hive.LureDebt`): også en natt der alt ute ble «missed» gir halv gjeld, lokket kommer nærmere SARO i samme peiling, OPS-linja RETURNED og en setning i CROSSTALK-opptaket. Tilbakeføring d263.

## Installert 4. desember: 0.9.263 (d263)

Installert 18:52. Full gate PASS, installert røyktest ALL PASS, selvtest 10127 OK. Toms nye logo i hovedmenyen (hvit på natt, `s47.menu.Logo` 0 gir teksttittelen, `s47.menu.LogoWidth` .40; kilder og SVG i `unreal/ArtSource/UI/Logo/`). Bensintakets lampeløft dempes fra ×5 til ×2 når bakketåka kommer (`s47.fog.GroundNight.GasTame`, `GasLiftMul`). Tilbakeføring d262.

## Installert 4. desember: 0.9.262 (d262)

Installert 18:04. Full gate PASS, installert røyktest ALL PASS, selvtest 10127 OK. SAROs veggpakker og parkeringspakken mister lysspredningsløftet gradvis når bakketåka kommer (`s47.fog.GroundNight.LampTame`), så inngangen ikke vaskes hvit; gatedisen ved bensinstasjonen holdes lav (falloff etter radius mens masken er på). Tilbakeføring d261.

## Installert 4. desember: 0.9.261 (d261)

Installert 17:14. Full gate PASS, installert røyktest ALL PASS, selvtest 10127 OK. Bakketåka tynnes ved sterke lamper (`s47.fog.GroundNight.LampFade`, 15 m, ref 500 cd, ned til .3); de øvrige tåkevolumene (støvvirvel, glørøyk, toalett, inne på SARO, gatedis i Caliche, gårdsdis, flomlysrom) tegnes nå med maske og styrke .35 (`s47.fog.PocketMask.Gain`, `s47.look.FarmHaze`). Tilbakeføring d260.

## Installert 4. desember: 0.9.260 (d260)

Installert 16:37. Full gate PASS, installert røyktest ALL PASS, selvtest 10127 OK. Hurtigretting av d259: SARO-tunet ble en oransje tåkevegg om natta. SAROs heltelommer, dotter og bakkedis har gamle verdier (`s47.fog.PocketMask.Hero` 0), andre maskerte lommer ×.35 (`s47.fog.PocketMask.Gain`), bakketåke .05. Tilbakeføring d258 (ikke d259).

## Installert 4. desember: 0.9.259 (d259)

Installert 15:51. Full gate PASS, installert røyktest ALL PASS, selvtest 10127 OK. Ikke spilt av Tom. Tilbakeføring d258.

- **Lokale tåkevolumer tegnes:** UE 5.8 ganger radial og høydedekning, så et volum med én modus 0 tegnet ingenting (LocalFogVolumeCommon.ush:271-273, VolumetricFog.usf:264-266). Bakketåka fikk radial maske 6 (`s47.fog.GroundNight.Radial`); tåkelommene (NIGHTHAZE3, SARO-tunet, trailerparken, skrekk-lomma) og SAROs lampedotter fikk maske (`s47.fog.PocketMask`, 0 gir gamle verdier).

## Installert 4. desember: 0.9.258 (d258)

Installert 15:03. Full gate PASS, installert røyktest ALL PASS, selvtest 10127 OK. Ikke spilt av Tom. Tilbakeføring d257.

- **Fotoet beviser høydepunktet** (`s47.photo.GazeProof`): lysene fra «Peak comes» står for kameraet; lysene over SARO kan bevises gjennom vinduet; 30 s ekstra etter blikkvinduet.
- **Ankre på SARO og veien** (`s47.anchor.Saro`, `s47.anchor.Road`): de 11 ankrene som bare var data, har fått hver sin hendelse (håndavtrykk i duggen, tre lys i vest fra taket, den lave mellom parabolene, den høye i døråpningen ved gjemmestedene, arbeidslampa i feltet, telefonrøret, skjær bak vindmølla, fartøy og frontlys ved vogn 23, lys foran mesaen, skikkelse på varden). Skikkelser aldri før 22:00 og natt 5.
- **Bakketåka synlig:** gulvet følger bakken under spilleren (lå under terrenget før), tetthet .10, svak glød, vises fra 2 m (`s47.fog.GroundNight.*`); FSSS .06/.09.

## Installert 4. desember: 0.9.257 (d257)

Installert 11:02. Full gate PASS (alle fem prøver), installert røyktest ALL PASS, selvtest 10109 OK. Ikke spilt av Tom. Tilbakeføring d256.

- **Gårdsskikkelsen synlig i mørket** (`s47.farm.ScareReadable`, `ScareRimLm` 1600, `ScareKeyLm` 450): kantlys og frontlys bare på skikkelsen (lyskanal 1), øyeglimt 5 px; logglinje om hvorfor plassen ved tunlampa ble valgt bort.
- **Himmellys trekker seg** (`s47.lights.Withdraw`, `WithdrawGameMin` 22): lys over spillerens sted stiger rett opp og forsvinner 22 spillminutter etter at de er sett. Lys som venter på spilleren (Dale-oppdrag, lokkemiddel) er unntatt.
- **Døra merket CONTROL** i lapp og notatbok.
- **Skumringshimmel** (`s47.look.DuskSky`, `DuskSkyMoon` .25, `DuskSkyThin` .6): skylaget etter skumringen får månelys etter månefasen og tynnes; stjerner, tåke og eksponering urørt.
- **Mer tåke:** FSSS på alle steder i skumring og natt fra Medium (`s47.fog.ScatterWide`, tones inn), bakketåke om natta som følger terrenget (`s47.fog.GroundNight`), varmedis 11–17 og av på Low (`s47.fog.HeatHaze`).

## Installert 4. desember: 0.9.256 (d256)

Installert 05:49. Full gate PASS (første forsøk stoppet i regresjonen på observatøren, rettet: tvungne starter går som før), installert røyktest ALL PASS, selvtest 10108 OK. Ikke spilt av Tom. Tilbakeføring d255.

- **Inngangen brukbar:** døra slår innover (`s47.saro.EntranceInward`), én E låser opp og åpner, låsing bare med Q senere (`s47.saro.LockSafe`), sjakkbrett-tekstur på innsiden borte, reservenøkkelen på kommoden kan tas, lettere å treffe nøkkel, walkie og opptaker (`s47.inter.SmallAim`), lapp og hint sier det samme.
- **Hendelser som merkes** (`s47.events.Felt`): lyskula nærmere og større med flimrende tunlamper og hint om kameraet, skritt på taket med støv og svingende lampe, lampa som slukker synlig, sirissene stilner helt i 20 s, observatøren som skikkelse 40–60 m unna før natt 5 (før kom kroppen 6 m unna natt 1).
- **Natt 1 synlig:** gårdsskikkelsen i lyset fra tunlampa med kantlys (`s47.farm.ScareReadable`), Dales «Go get some sleep» venter til ettervaret (`s47.dale.SleepLineLate`), ett gjentatt tegn 23–02 ute (`s47.night.SecondSign`), lommelykta 9,5 timer med tydelig flimring som varsel.
- **Caliche-ankre puss** og kartnotater som ikke går ut over kanten.

Blind kritikertest d255 (ekte nytt spill): frykt 4, klarhet 5, dagarbeid 4, nattrytme 4 (d254: 3, 6, 7, 2). Rapport i `~/scratch-bm/crit-playtest-20261203/RAPPORT-d255.md`.

## Installert 4. desember: 0.9.255 (d255)

Installert 03:01. Full gate før pakking PASS, installert røyktest ALL PASS, selvtest 10090 OK. Ikke spilt av Tom. Tilbakeføring d254.

- **Høydepunktet når spilleren** (`s47.night.PeakComes`): kommer ingenting innen 20 spilleminutter etter at høydepunktet starter, sender regissøren drivende lys inn i blikket 200–450 m unna (ute) eller lys over stasjonen (SARO). Venter til spilleren er ute av bilen, respekterer ukesaken og fri sikt. Ett nytt tegn hvis det blir oversett.
- **Ankre i Caliche** (PLAN 8, `s47.anchor.Town`): pumpetaket (fartøykropp), dinervinduet, kirkas inngangsdør (skikkelse), kirketårnet (klokke og form), kinoen (små kropper, natt 29 varmt lys som tilflukt), rom 6 (skygge mot tent vindu). Bildeprøve T: alle seks `seen`.
- **Hendelsesformat** (PLAN 11, `S47WorldCmd`).
- **Kritikerrettinger:** lommelykta varer 9 spilltimer og varsler en time før (`s47.gear.LampHours`), «Stopped»-teksten forsvinner, notatboka åpner på kartet ved ny peiling, gjerdet ved SARO holder bil og gående, betong på dokkrampen.
- **Testverktøy:** `-S47PlayCase=N` starter et ekte nytt spill fra /tmp-profil. Kritikertesten d254 var en utviklernatt (Hive av); funnene der er derfor bare delvis gyldige.

## Installert 4. desember: 0.9.254 (d254)

Installert 00:16 fra `d7de2173c`. Full gate før pakking PASS (bygg, selvtest, rx, bevis, regresjon), installert røyktest ALL PASS, selvtest 10043 OK. Ikke spilt av Tom. Tilbakeføring d253.

- **SARO-inngangen:** dis rundt vegglampene og taklampa (`s47.look.SaroLightHaze` 3), flat glorie ved glasset som forsvinner fra siden (`s47.look.SaroLightHaloFace`), resepsjonsskiltet inntil veggen, støvbåndet i veggmodellen og flekken i døråpningen kuttet ved alle seks døråpninger (reimport), matt dørmaling.
- **F10-menyen** som panel ved høyre kant: kategorier og deler, ikoner, versjon og «n/m», valgt rad som ravfarget felt, verdier som «OFF ▶», søk, mus og håndkontroll (`-S47DevMenuShot`).
- **Poengbudsjett per natt** (PLAN 9, `s47.night.Budget`): kostnad 1–4 og tidligste natt per vesen, budsjett 2/3/4–5/6–7 per uke; de gamle plassene er fortsatt tak, kryptidbuens netter går foran.
- **Nattas faste form** (PLAN 10, `s47.night.Shape`): stille til 19:00, tegn, reise, høydepunkt ved stedet (senest 22:00 ute, 23:00 på SARO), hjem, ettervar. Fasen står på F10 Tonight.
- **Tvunget blikk** (PLAN 13, `s47.gaze.ForcedGlance`): ett fottrinn ved den bleke i lyktkanten, kameraet dras høyst ett sekund mot lyden, høyst én gang i uka.
- Ikke spilt gjennom av noen: nattform, budsjett og blikk er bare prøvd i selvtesten. Blind kritikertest venter på at Tom godkjenner KDE-varselet om fjernstyring.

Flettet etter d254 (rask gate PASS): ett hendelsesformat (PLAN 11, `S47WorldCmd`, verbene on/off/flicker/lock/unlock/pulse), bare hendelsesskriptene flyttet over, uten endret oppførsel. Se [HENDELSESFORMAT](../Design/World/NattForNatt/HENDELSESFORMAT.md).

## Installert 3. desember: 0.9.253 (d253)

Installert 22:32 fra `21b72f10e`. Full gate før pakking PASS (bygg, selvtest, rx, bevis, regresjon), installert røyktest ALL PASS, selvtest 9991 OK. Ikke spilt av Tom. Tilbakeføring d252.

- **Flere ankre:** parabolene snur natt 1 kl. 00:41 og kjører natt 4 kl. 02:14 når du ser fra kontrollromsvinduet (høyst 20 s venting); servicedøra fra natt 15; veien: kryssingen natt 7 ved avkjøringen, haikeren i speilet fra natt 8 (`s47.anchor.Saro`, `s47.anchor.Road`). Bildeprøve A-D PASS, naturlig start.
- **Blikksjekken** ser forbi skjulte pekehjelpere (`s47.gaze.SkipHidden`), ikke gjennom skjulte vegger.
- **Dagarbeid:** dag 1 fylles til ettermiddagen, flere målinger per uke (ca. 5,5 / 6,8 / 7,9), nye typer fra uke 2-3 (`s47.loop.DayWorkWeeks`).
- **Feller:** flere lokkenetter per uke (0 / 30 / 45 / 59 %), tre nye varianter: feltrapport på OPS, bilen våkner, åpen kanal (`s47.hive.MoreLures`).
- **Fartøykropper:** fire egne, prosedyrale former med lamper rundt (`s47.craft.Bodies`), tredje runde etter bilder.
- **Tallstasjon:** fem PD-opptak bryter sjelden inn mellom kanalene på TUNE (`s47.rx.Numbers`).
- **Lysløft på SARO:** lamperoller, myke kjegler, skyggebudsjett, kontrollrom, vindusspill (`s47.look.SaroLight`, +0-2 % GPU); kvikksølv på parabolfeltet av til Tom velger. Inngangen: lyskule, dobbelt rekkverk, dobbelt nøkkelhull, vegglampe ved parkering rettet.
- **Grafikk:** MAX-nivå og MegaLights (av), `-S47VramProbe`; filmlooken holdes når vakten senker nivået.

## Installert 3. desember: 0.9.252 (d252)

Installert 19:57 fra `b81da5101`. Kandidat og installert røyktest ALL PASS, selvtest 9845 OK. Ikke spilt av Tom. Tilbakeføring d251.

- **Alle tre ankrene vist i bildeprøven** (`-S47AnchorShots`, `night-20261202/anchor-shots-6`): lyset foran mesaen fra gårdstunet (seen 5,0 s, 321 m), den bleke i lyktkanten (seen 1,9 s, 10 m, hodet snur 54 grader) og de lave lysene over parabolene sett fra kontrollromsvinduet (`s47.anchor.Saro`, seen 4,0 s, 44 m).
- **Fotoet beviser blikket** (`s47.photo.GazeProof`): et bilde der tingen står i rammen med fri sikt får SEEN på baksiden og ett trinn høyere karakter; et bilde bare i riktig retning får ingenting.
- **SARO-ankrene** som data (10), to koblet (kontrollromsvinduet via de lave lysene, lyset over bilen på tunet fra natt 8).
- **F10 «Tonight»**: nattas høye hendelser i klokkerekkefølge med plass, start og slutt, blikk og foto.

## Installert 3. desember: 0.9.251 (d251)

Installert 19:12 fra `b3751e4b7` (NATT-ANKER del 2). Kandidat og installert røyktest ALL PASS, selvtest 9810 OK. Ikke spilt av Tom. Tilbakeføring d250 (d249-kandidaten slettet etter Toms valg for diskreserven).

- **Kryptidene følger designet** (`s47.cryptid.Arc` 1 som standard, Toms valg overlatt til Claude 16:30): Red Hill natt 10, veien natt 21, kvinna ved veien én gang i uke 3, Skyggemannen natt 22–27; viker for LoudSlots.
- **Gjeld ved tilbaketrekking** (`s47.hive.RetreatDebt`): ignorert lokker, hjemme når noe var meldt ute, eller forlatt felt mens noe pågikk gir skjult gjeld; natta etter sikter et lokk mot stedet (høyst annenhver natt, tre per uke, aldri på rolige eller faste netter, natt 8–27).
- **Nærhet som én verdi** (`s47.presence.OneNear`): nærmeste ekte trussel (kropp 20→3 m, fartøy 150→30 m, vektet etter alvor) styrer lyktflimmer, mottakerstøy og SIDEBAND; nær kryptid er lykt og radio rene.
- **Lys og lyd på samme kurve** (`s47.night.PassCurve`): når et fartøy passerer, dimmes utelamper innen 150 m (med lampehoder) og sirissene stilner, så kommer begge tilbake.
- **Gårdsankrene rettet:** den bleke settes i kanten av lyskjeglen (~10 m) utenfor synsfeltet og vrir hodet når du ser bort (bildeprøve PASS, `night-20261202/anchor-shots-2`). Lyset foran mesaen kan trekkes til tunet, ignorerer oppdragshold, holdes 30 m over bakken; blikksjekken stopper nå ved husvegger og ankrene virker ikke innendørs. Lyset foran mesaen er ennå ikke vist i bildeprøven (feil i prøven, rettes i batch 16).

## Installert 3. desember: 0.9.250 (d250)

Installert 15:52 fra `0304367ac` (NATT-ANKER del 1, [plan](../Design/World/NattForNatt/PLAN.md)). Kandidat og installert røyktest ALL PASS, selvtest 9768 OK. Ikke spilt av Tom, ikke prøvd i naturlig natt. Tilbakeføring d249.

- **Blikksjekk `s47.gaze.Log`:** én felles sjekk (15 grader, fri sikt til føtter, midje og hode, samme siktregler som stedshendelsene). Hver ting får én loggrad `S47: gaze <id> seen|glimpsed|missed`, en linje i Hive-journalen og «Gaze tonight» i F10 under Farm lights. Koblet til stedshendelsene og gårdsankrene; de andre siktsjekkene flyttes senere.
- **Gårdsankre `s47.anchor.Farm`:** `farm:mesa_light`: når spilleren er på gårdstunet og lysene over gården kommer, står de 320 m unna mot mesaveggen ved gruva, venter inntil 20 s på blikket og går så rett opp. `farm:lamp_edge`: den bleke settes i lyktkanten og står stille; hodet snur seg bare når spilleren ikke ser, og bare mot det den selv vet. Merker i marks.json med notat `farm:mesa_light` eller `farm:lamp_edge` overstyrer stedet. Én gang per natt, så to netters hvile. Endrer bare hvor og hvordan, ikke når.
- **Én teller `s47.night.OneTally`:** nattryggradens slag og kryptidscenene teller nå i LoudSlots som nattas eget innslag (én plass mer, aldri nektet). En høy hendelse kan ikke starte mens en annen pågår (`S47: tally`), og søvn og feltventing leser telleren.
- **Frølåst trekning `s47.night.Seeded`:** lys over gården eller byen, tomme biler, nattens hendelser og kurvetegnet trekkes fra Hives lagrede frø, så Fortsett gir samme natt.

## Installert 3. desember: 0.9.249 (d249)

Installert 12:02 fra `08fb2ffe7`. Kandidat og installert røyktest ALL PASS, selvtest 9743 OK. Ikke spilt av Tom. Tilbakeføring d248.

Formiddag 3. desember (FELT-0212, nattskift forts.): d242 (06:25, seen2), d243 (07:33, seen3 og ny Skyggemann), d244 (08:10, `-S47ShadeShots`), d245 (08:50, `-S47MarkWorldShots`, mørkere Skyggemann), d246 (09:50, batch 12), d247 (10:28, bakkemerker som decal og Niagara) d248 (11:10, kroken venter) og d249 (12:02, bakkemerker runde 2 og saken lyver ikke):

- **Batch 12 (d246):** `s47.cryptid.ShadeGlint` (svakt øyeglimt i lyktkanten), `s47.hive.MarkFewer` (fem merkekanaler kuttet før natt 29, Toms ja 3. des), `s47.night.FloorDipLies` (falske mørkesenkinger uke 2-4, Toms ja), `s47.hive.GroundReads` (krokmønster i bakken).
- **Bakkemerker (d247):** `s47.hive.GroundFx` gjør Hives fire merker til projiserte decaler med generert normal/AO, støvkrans, svimerke uke 4, støvdrag (NS_S47_Smoke) når lykta først treffer og glo (NS_S47_Glow) uke 4. Bilder fra installert bygg: plastringene borte, men merkene leses som flate mørke pytter. Runde 2 (d249): jordtekstur fra FAB-grusvei, lysere og bredere kant, lysere støvkrans, sortering over gårdens decaler. Bildetesten sikter lykta mellom merkene, så utseendet er ikke vurdert ennå.
- **Kroken venter (d248):** `s47.hive.HookWaits`. En lokker teller som kommet først når kroken er vist; kroken venter på spilleren og merket legges der den peker. Lysene venter på en fanget lokker. OPS-saken peker på kveldens lokker (vid sirkel om den ikke er fanget). Natt 10s gruverad viker når spilleren har møtt kroken. Lappen viser stedet når spilleren er ute. Ikke prøvd i naturlig spill.
- **Designgjennomgang:** [Spillerreise_SARO](../Design/World/Spillerreise_SARO/SPILLERREISE.md), tre kritikere og bruddrunde (Toms bestilling 3. des).

- **Saken lyver ikke (d249):** `s47.case.Honest`. Landsaken lukker seg ikke selv med «Animals and weather» når et funn kommer fra Hives merke; årsaken holdes som «Not accounted for», spilleren arkiverer selv blant sakens tre svar når nok er inne, morgentelexen sier bare «FILED, NOT CHECKED.», og Ward svarer i mandagsnotatet (2 merker innenfor taket på 10). Gode bilder teller dobbelt bare i Hive-saker. Feltrapport med tre felt og Ward i batch er ikke bygget (krever ny UI). Full gate PASS 12:27 (gaten startet ved en køfeil under pakkingen, så d249 ble pakket med grenen før gaten var ferdig; selvtesten besto i d249).

## Installert 3. desember: 0.9.241 (d241)

Installert 05:21 fra `09001ade4`. Kandidat og installert røyktest ALL PASS. Ikke spilt av Tom. Tilbakeføring d240.

Natt til 3. desember (FELT-0212, nattskift): d238 (00:26, batch 6 og 7 stemning, den høye i menyen), d239 (01:21, Hive-forfatteren, filmklisjeer, Hive-merket i alle kanaler), d240 (03:10, kutt, kryptidfamilien, landing på ferske merker, fremmede linjer i OPS-loggen, `-S47TuneShots`) og d241 (05:21, batch 11):

- **Merket synlig** (`s47.hive.MarkPlain`, `s47.hive.OpsLogInQueue`, `s47.hive.HonestNotice` med flere): uke 2 og 4 viser tre topper og den fjerde ved bærebølgen på TUNE og større krok i fossefallet; uke 1 nesten usynlig og uke 3 «for ren» som før. OPS-loggen står under SHOW EARLIER WORK. Bilder fra installert bygg: uke 2 tydelig, uke 4 fortsatt svakere enn uke 2 (rettes).
- **Budsjett for store hendelser per natt** (`s47.hive.LoudSlots`): 1/1/2/3 per uke, 2 natt 28–29, 1 natt 30; den høye i menyen følger siste lagring (`s47.menu.TallWatchSave`).
- Alle endringer bak brytere med standard 1, unntatt `s47.cryptid.Arc` og `s47.cryptid.FigureShade` (0, venter på Toms ja).

## Flettet natt til 1. desember, ikke pakket

Arbeidsgrenen `codex/ufo-historie-runde11-20261128` står på `ed8476736`. Alle grenene gikk gjennom flettegaten med bygg, selvtest (8 824 sjekker til slutt), mottakerprøve, bevis og regresjon. Ingenting er pakket, installert eller spilt av Tom; Tom sa nei til pakking 30. nov kveld. Alle endringer ligger bak brytere med standard 1, unntatt `s47.horror.Presence` (0, se under).

- **Mer skrekk, foto og sniking** (`f65f4220b`, analysen i [SKREKK_FREKVENS](../Research/Gameplay/SKREKK_FREKVENS_FOTO_SNIK_2026-11-30.md)): lengre trekkevindu og erstatning blant det som kan skje der spilleren er, oppmerksomhetsgulv fra natt 5, færre rolige netter, kortere stillhet i uke 1, J–N unna de store nettene; usett og nær gir bedre fotokarakter, lav og mørk tåler 2 s blikk, blits nær gir CLOSE, andre blikk én gang per natt, Cairn-mannen nærmere, viltkameraet gir Dale en linje. Doblet nærvær ga glimt ved SARO hver natt 3–7 og er derfor av som standard.
- **Kameraøyeblikk** (`fe0ee36fe`, TOM-1127-21) ved arrayvending, første figur og titting ved vindu; **vindusforvarsel** (`0778c5a7f`, FELT-WEEK1 7); **bilde eller skisse på Knowledge-arket** og småfeil fra 27. nov (`0778c5a7f`).
- **Historie og spenning** (`75634710f`): Reyes-funn teller hos Ward, tre MERIDIAN-emner; spenningsregissøren skive 5, 7 og 8 (utløsere ved spilleren, finalen natt 30, F10-panel).
- **Tekst** (`89e27fdaf`, `f04935f71`): ingen gjentatte «Noted for the case board», viktige meldinger spres, oppgavelappen sier sted og tid først, F10 sjekker utviklerkjøring før flytting.
- **Ingen YouTube-lyd** (`b5bd9c4a7`, `s47.audio.NoYtAll`): ni banklyder byttet. Pakkeskriptet (`Scripts/noyt-stage.py`, `dc7dd7be6`) holder de gamle WAV-ene ute av pakken og avviser den om de likevel er med.
- **Saksavslutninger** (`dc7dd7be6`, `s47.case.Endings`), **manus** natt 1–7 og senere brev (`e4b66b70a`, `b9fad81d6`, `85995c088`, `s47.text.Manus1`, 55 endringer, ingen innspilte linjer rørt).
- **Nattryggraden** (`42fef8ff3`, `bdcee2919`, `s47.spine.Week1b`, `s47.spine.Weeks24`): etterdønningen etter store natt, arrayloggen 02:14 natt 4 med skåler som snur, ledehendelse natt 2 (når store natt er 3), 8, 10, 14, 16, 19, 21 og 22 med rad, ventende sted, «missed» på kartet og lapp neste morgen. Selvtest 8 811 (`add911c01`). En rad markeres bare «missed» når hendelsen faktisk kunne startet.
- **Sniking i scenarioene** (`6489d7380`, `s47.scen.Sneak`): Grade (J), Siege (L), Haulroad (N), CE-5-lysene (H) og Pale One i fôrbutikken ser og hører en lav, mørk og langsom spiller på kortere hold, med samme sanseforhold som den delte AI-en. **Wards nattloggsvar** varierer etter hva som ble sett, aldri likt to netter på rad (`f87957e40`).
- **Integrasjonsrettinger** (`471318937`), etter en samlet lesning av alle nattens flettinger: sabotasjen natt 16 går ikke tapt ved hvile, besøket måles over det hevede oppmerksomhetsgulvet slik varsel og sabotasje gjør, natt 4 viser både skriverlinja og etterspillsraden, ventende tilbud overlever Fortsett, vindusspeilet fyrer ikke under et kameraovertak, og et ekstra blikk starter ikke mens en natterad venter eller finalen natt 30 går.

## Flettet 2. desember etter d237, ikke pakket

- FELT-0212 skrekk batch 6 (`d6edeab35`, full gate PASS 22:43): stillere skrekk (ingen forklaring i øyeblikket, skrekk betaler ikke, uregelmessig rytme, store netter i fred, nesten-hull, stolbildet tatt i spillet), settstykker uten vesenets tilstand med hørbar «over», rumlebunn som ikke er faremåler, telexutskrift natt 29–30, skikkelsen der du pleier å stå, notatboka lyver én gang, lyd B (kjøpte skritt og skrekklyder, ekkoskritt, mottakeren svarer, vakuum der ingen bilder er synket). Ikke spilt.

## Installert 2. desember kl. 22:10 (d237), versjon 0.9.237

Pakkegrunnlag `fe8718f22`. Inneholder alt under «Flettet 2. desember etter d236» nedenfor: FELT-0212 feltarbeid og skrekk batch 3 og 5. Kandidaten og installasjonen besto prøvestart og 9 341 selvtestsjekker. Alle 254 filer under Saved var identiske før og etter. Tilbakeføringspakke d236. Ikke spilt av Tom.

## Flettet 2. desember etter d236, nå i d237

- FELT-0212 skrekk batch 5 (`0da5f9ea9`, full gate PASS 21:52): Dread30-styring over 30 netter (stillhet uke 2, aldri før natt 5/22:00, aldri 25/27, aldri natta etter bortføring), feil samtale og walkie-ekko, nattoperatør (logon, opptak, vindusskikkelse), lysene dør, falsk lettelse, stille hull i tid, båndhullet, den tomme stolen, notatet fram i tid, skålene ser på deg (SKEWED til nullstilt for hånd), bilpuls, lyd rom og stillhet (hush innendørs, vakuum, bak-skygge, romklang, førerhus, hjerteslagkropp, rumlebunn). Alt bak cvarer. Ikke spilt av Tom.
- FELT-0212 feltarbeidet og skrekk-kritikken (`40adc4100`, full gate PASS 21:17): ukesak uke 4 (S-08 mot 026), levende søker i kameraet, feltverktøy som svarer på egne spørsmål (magnetometer, bånd, avstøpning), merkbar fare (rumle, oppmerksomhet, jaktsteg, ankomst), INVASION-sniking og lysbryter, feltutfall som endrer verden, CROSSTALK-peilinger, Hive husker steder og gjemmesteder, én skrekkstige med ukeform, stille regler, etterspill. Alt bak cvarer (1 = nytt). Ikke spilt av Tom.

## Installert 2. desember kl. 16:44 (d236), versjon 0.9.236

Pakkegrunnlag `1eb1ccc51`. Inneholder alt under «Flettet 2. desember etter d235» nedenfor: ukesakens bruddtid og F10-utfall, naturen runde 21–45, Codex' dokumentsamordning og nye åpningstekst, startmenyens fire bilder (runde 1–5) og bilder rett på veggene i hele SARO. Kandidaten og installasjonen besto Vulkan-prøvestart og 9 018 selvtestsjekker. Alle 242 filer under Saved var identiske før og etter. Tilbakeføringspakke d235. Ikke spilt av Tom.

## Flettet 2. desember etter d235, nå i d236
- **Startmenyen, runde 4–5** (`e00b4025b`, `s47.ui.MenuShots`, ny `s47.ui.MenuShotsFillRoad`): veibildet og det vide bildet får kjølig fyll så skålene ikke blir svarte, det vide bildet tilbake til runde 3, nærbildet uten lyktestolpen, varsellysene større men begrenset nær øyet. Lampa i vindusbildet sto under bildekanten; nå synes den, men leses som en lysende stav og ikke som konseptets lampe (kritiker A4 B6 C7 D6). Ikke prøvd i spill: `MenuShots 0` og overgangen til Play.
- **Naturen, runde 21–31** (`29757ad35`, `s47.look.Nature`): SARO-gårdens sand i ørkenens farge (fargetoneforskjell 0, metning +0,05 mot ørkenen; før +8° og +0,08), det lyse båndet av runde støvflekker dempet, einer i klynger med bar mark imellom, roligere skumring på åsene (hwy-n solside .057 mot mål .054), mørkere ur uten blek skjørt, gårdsplassen mindre gjørmete. Svakt: rutemønster fra skyggedekalene i gården, svak rest av båndet, åsfoten fra veien, mesasider i skumring (.014 mot .040). Ikke pakket, ikke spilt av Tom.
- **Naturen, runde 32–42** (`ae4f38294`, `s47.look.Nature`): SARO-gården uten rutemønster (støyterskelen på skyggedekalene skar flekkene langs et fast verdensgitter), flekkene spredt av gitteret og tynnet over 9 m, et 4–8 m bredt støvslør fra asfaltkanten inn i gården i stedet for en rad runde stempler, lysere skyggeside om dagen (sol/skygge 8,1 til 7,7, målet). Svakt: støvtungene langs plassene ser fortsatt runde ut ovenfra, mesasider i skumring (.014 mot .040), blek flekk i yard-w kl. 18:45 (også i gammelt utseende). Ikke pakket, ikke spilt av Tom.
- **Bilder og plakater rett på veggen i hele SARO** (`22d09e137`, `s47.room.WallPins`, Tom 2. des): ingen tomme albumrammer i noe rom. Bilder og plakater limes på hvilken som helst vegg (bygger på `s47.saro.PinAnywhere` og `WallFinds`). Det som hang i en ramme i lagringen, flyttes én gang til veggen på samme sted. Plakater festes fra YOUR POSTERS i albumet eller fra hylla. Selvtest 9018 OK med bryteren både på og av. Ikke prøvd: YOUR POSTERS-skjermen åpnet i spill, håndkontroll har ingen knapp til den. Ikke pakket.
- **Startmenyen, runde 2–3** (`4d2ce33fb`, `e682b5549`): bildene står stille bak åpningsskjermen og paneler, kjølig fyllys på skålene, røde varsellys på skålkanten som blinker sakte (`s47.ui.MenuShotsBeacons`), større skåler i B og D, pult med kopp og papirer i vindusbildet. Svakt: vindusbildet (A) har hvit skjerm som dominerer og lampa utenfor bildet; runde 4 pågår. Ikke pakket.
- **Naturen, runde 45** (`444f80e7b`): mesasidene lysere i skumring (.014 til .025, mål .040), einerne mykere og mindre svarte. Stripen ved plasskanten kommer fra bakken eller asfalten selv, ikke fra dekalene; den bleke flekken er bar mark uten okerflekker. Ikke pakket.
- **Startmenyen veksler mellom fire bilder** (`ad97d058c`, `s47.ui.MenuShots`, 0 gir den gamle menyen): kontrollromsvinduet ut mot en skål, veien mot arrayet, én skål nær og den gamle vide vinkelen, 14 s hver med 0,7 s fade. Etter Toms konseptbilder 2. des. Svakt: vindusbildet mangler varm pult og lampe, skålene er silhuetter uten plattformlys og røde varsellys, fadene kan gå bak åpningsskjermen (rettes i neste runde). Ikke pakket.
- **Dokumentasjonen samordnet** (`c55ad4771`, Codex): Freeform, spillerrollen, 30-nettersbuen og ROUTING 7 uten selvmotsigelser; åpningsteksten sier at spilleren er den nye nattoperatøren og at Reyes var forgjengeren.
- **Naturen, runde 43–44** (`94d47f31c`, `s47.look.Nature`): grusflekkene på asfaltkanten ved SARO ligger nå lange langs kanten som vinddrev i stedet for runde puffer, støvtungene er lengre og smalere, dagstøvet svakere. Svakt: mørk, ujevn stripe ved plasskanten i skumring. Ikke pakket, ikke spilt av Tom.
- **Tid til å løpe ved bruddet og F10 tving utfall** (`89414bc14`, `s47.week.BreachHold`): leteren blir 3 s i skjulet når spilleren står til fots innen 25 m av døra, støtet rister kameraet; F10 kan tvinge B–E (skjulet) og A–E (kirken) og hoppe til morgenen.

## Installert 2. desember kl. 06:08 (d235), versjon 0.9.235

Pakkegrunnlag `6d28e2c76`. Inneholder alt under «Flettet 1. desember etter d234» nedenfor: naturen runde 1–20, mesaer, gatelys som SARO, SARO fra veien og innvendig, SARO-veiene, nattryggraden, saksavslutninger, saksadganger, saksbrettet som peker ut, ukesakens leter og ukesak uke 2 i kirken, INVASION-animasjon, Plaza-sniking, grindriggen, håndkontroll overalt og Story-fjerningen. Kandidaten og installasjonen besto Vulkan-prøvestart og 9 006 selvtestsjekker. Alle 242 filer under Saved var identiske før og etter. Tilbakeføringspakke d234. Ikke spilt av Tom.

## Flettet 1. desember etter d234, nå i d235

Arbeidsgrenen står på `54fe15b74`. Hver fletting har full gate PASS (bygg, selvtest, sist 8 933 kontroller, mottakerprøve, bevis, regresjon). Ikke pakket, ikke spilt av Tom.

- **Ekte sted for Hivens hendelser** (`d089574e8`, `s47.hive.RealPlaces`) og **jobbsignalet kan være en lekkasje** (`s47.hive.JobLeak`): uke 2 og senere, 35 %, aldri natt 13, 16, 25 eller ukesaken.
- **Arrayvendingen natt 1** (`s47.array.TurnLightShow`): lyset på himmelen venter i høyst 120 s til spilleren kan se det, kameraet snur seg mot det, og stigningen varer dobbelt så lenge.
- **Gatelysene** (`s47.look.LampsAll`, `s47.look.LampsAllSaroSet`, `fe1409c79`): alle gatelys (motorveien ved SARO, arrayfeltet, Caliche, motellet, gårdsveien, gårdslampa, kirkegården) får samme skål og lyskjegle som SARO-gården, de 24 nærmeste innen 260 m. Bensinstasjonen, vegglamper og verandalys er uendret. Tom 1. des: «Alle lampene i spillet skal se ut som SARO Gate lampene».
- **Lys inn i Records room** (`s47.look.RecordsBleed`): rommets vegger, gulv og himling kaster skygge fra begge sider, og nødutgangslyset utenfor vestveggen dempes mens spilleren er i rommet. Årsaken er antatt, ikke sett i spillet.
- **Mesaer** (`48bbe6c9c`, `s47.look.Mesas`, `-S47MesasOff`): fire mesaer, to frittstående topper og en spiss, egen prosedyrisk Nanite-mesh `SM_S47_Mesas` med CC0- og egne teksturer, minst 900 m utenfor det åpne landet, uten kollisjon og skygge. Tom 1. des: «få med noen Mesa og ikke bare Fjell Hauger». Svakt: små fra SARO-gården, ingen synlig fra Caliche mot nord.
- **Menyen** viser bare taglinjen, uten egen SARO-linje (`s47.ui.MenuSaroLine` 0).
- **Rampefoten** (`ac942f1c6`, `s47.alien.RampFoot`): rette ruter på tunnivå tas bare når hele linja holder kroppens radius fra rekkverk og kanter; dørprøven fra rampefoten gjennom utgangsdøra består.
- **Nattryggraden natt 10, 19, 21 og 25** (`40042bfff`, `s47.spine.Weeks24b`): lave lys over skålene og så en skikkelse natt 10, lys over bilen og 1420 som drukner natt 19, lys over klippen vest for byen natt 21, den ryddede OPS-pulten natt 25. Hver venter på spilleren og gir «missed» og lapp ved glipp. Uten nye replikker.
- **Saksavslutninger på stedet** (`40042bfff`): sluttscene i dagslys og spor for utfall B–E ved posten i uke tre, lagt foran døra og på bakken.
- **Håndkontroll overalt** (`40042bfff`, `s47.input.PadAll`): radio, instrumenter, skyvere og saksbrett med håndkontroll; LB alene åpner notatboka når den slippes.
- **SARO sett fra veien og i menyen** (`66cac146d`, `s47.look.SaroFar`, `s47.look.SaroNearXZ`): menyen bruker tittelkameraet, vegghuden står på i saro, og glødkort og opplyst vindu vises fra 260 m til 2 km, også fra veiområdet. Nær-avstanden regnes nå også nord-sør.
- **Småfeil** (`66cac146d`): romvesenenes dørregler gjelder også toalett- og kontorterskelen (`s47.alien.DoorThresholds`). Skript for å bygge Rift-effekten og hund/coyote på nytt (`fix-rift-glints.sh`, `fix-animal-rigs.sh`).
- **Naturen** (`56daaab17`, `s47.look.Nature`, live justering `s47.nature.Set`): sju runder mot New Mexico-referanser. Lagdelte åser, skarpere fjellkjede med kløfter, mesaklippe, varm-grå til blåfiolett dis mot de fjerne fjellene, mørke silhuetter i skumringen (automatisk kontroll mot «snøfjell»), okersand på SARO-tunet, tørrere creosote. Skråningsplanter (`s47.look.SlopePlants`): 316 885 egne einer og busker i skråningene, uten kollisjon. Bilder i `~/scratch-bm/nature-20261201/rounds/r7`. GPU omtrent som før (+0,6 ms for plantene om dagen).
- **Rift-effekten** (`7f37b378a`): `NS_S47_Rift` bygget på nytt uten den ugyldige Glints-emitteren; hund- og coyoteriggen importert på nytt med bakt armatur (`0ce4fa386`, /Game/Free er utenfor Git). Ikke sett i spill.
- **Animasjon i INVASION** (`53d00c43d`, `s47.invasion.Anim2`): PaleOne løper og faller, Nordic faller (overført fra Tall One, Tripo-innhold utenfor Git), andre segner sammen i knærne i stedet for å vippe 90°. Bare i INVASION; Freeform uendret.
- **Sniking i Plaza** (`550acd330`, `s47.scen.SneakPlaza`): Skyggemannen merker en lav spiller i mørket senere, holder pusten én gang og snur ikke hodet etter; i jakten hjelper bare å stå stille.
- **Grindriggen** (`3f502a57e`-forelder, `s47.events.CattleRig2`): C10-pickup og dyrehenger, sjåfør i ryggelyset, kveglyd, rygging når spilleren ser den innen 260 m eller er innen 60 m, ellers etter 5 min.
- **SARO innvendig** (`3f502a57e`, `s47.look.SaroInside`): én lysrørsfarge (kald, litt grønn), sterkere kontrollrom om natta, lyspøler i korridoren, grågrønn blokkvegg i Records, slitasje langs vegger og gangveier, støv i lyset om kvelden. Albumrammene er tomme med mørk bakplate.
- **Story-modus ut, skive 3a og 3b** (`c999dea7e`, `75b6eff9a`): Story-koden fjernet videre, også `-S47Evening`-starten, etterforskningsmodus og T01-serviceruten. Freeform uendret.
- **Integrasjonsrettinger** (`b3c1dc9b2`, `s47.spine.HoldPlace`, `s47.look.LampsAllNoPocket`): nattryggradens steder holdes unna andre hendelser, gatelys uten lyslomme, ytelsesbuffere.
- **Naturen, runde 8–11** (`ffdbc3b9a`): støvete oliven creosote (egen prosedyrisk tekstur), grå steinur ved foten av åsene og ujevne lag, varm skumring uten snøpreg (automatisk snøkontroll 5,7 % til 0,1 %), blå fjell kl. 21 borte. Svakt: einer synes nesten ikke på avstand, skumringen er halvparten så lys som referansen. Runde 12 pågår.
- **Opprydding** (`fa49dd6fd`): 39 ubrukte funksjoner fjernet; bykartets trappeprøve kjører nå i selvtesten.
- **Saksadganger** (`d0de8f734`, `s47.case.Tokens`): fire av seks adganger leses. Nattloggen hos nestkommanderende (sak 1), Eloy Bacas vitneutsagn (sak 2), linjeskriveren på stolpe 31-B (sak 3), og bergingslaget kommer en dag senere etter store netter (sak 7, stedet holdes unna andre hendelser). Telex, toast og merke på kartet. `emptyPost` og `printedMinute` har ingen plan og venter på Tom.
- **SARO-veiene** (`e05d56e0f`, `s47.look.SaroRoads`): ujevn jordkant og sandtunger langs motorveien ved SARO, innkjøringen og tunkanten, avrundede hjørner ved munningen. Bare visuelt. Strekningen sør for anlegget har fortsatt rett kant.
- **Ukesakens leter** (`1ddc0fc91`, `s47.week.Searcher`): fase 3 får en leter som sjekker fire gjemmesteder på gården (bak traktoren, høystakken, vanntanken, hønsehuset) i trukket rekkefølge, styrt bare av det den ser og hører. Gir opp etter 90 s eller fire blikk (utfall C), tar spilleren til fots (utfall E), aldri i bilen. Tanker sier hvor man gjemmer seg og når det holdt. Lyd sendt Tom.
- **Saksbrettet peker ut et sted** (`fcb07fe16`, `s47.case.PointOut`): én plass om dagen (noe flyttet i går, gårsdagens peiling, et sted man har hørt om, ellers et ukjent), tegnet på kartet og holdt unna andre hendelser; nattevakten holdes innen 1 km. På det testede brettet svarer bare en magnetometermåling på stedet. Earl takker på 1420 med en innspilt linje (`NL_rx_sheriff`) når et foto bekrefter et tips, og tilliten i byen stiger med én.
- **Ukesak uke 2 i kirken** (`851bf49dc`, `s47.week.Case2`): én av nettene 9–12. Klokka slår, alterlampa tennes, bærebølge i skipet, noe sitter på bakerste benk. Det banker på sakristidøra, døra går inn, og det leter gjennom tre gjemmesteder. Lav og mørk blir ikke funnet; funnet gir 6 s til å komme seg ut. Dale bruker bare innspilte linjer; resten er lapper og nattlogg. Klokkelyd sendt Tom.
- **Naturen, runde 12–20** (`54fe15b74`, `s47.look.Nature`): einerprikker som synes i grupper (1,8–4,8 % mørke prikker, tettest mot nord og i forsenkninger), lysere og varmere skumring (fortsatt under referansen), bredere og mørkere ur og løftet solside bare om dagen, dempet cholla. Svakt: einerne leses som jevne hull på nært hold, de røde åsene gløder litt i skumringen, uren har hard fotlinje.

## Installert 1. desember kl. 09:53 (d234), versjon 0.9.234

Tom 1. des: «Pakk nå». Pakkegrunnlag `c35a4540d`. Inneholder alt fra nattskiftet 30. nov–1. des (se over) og Toms valg samme morgen: tittelen vises som SIGNAL / 47 med SARO som egen linje (`s47.ui.TitleSaro`), `s47.horror.Presence` på med uendret nærvær ved SARO, og SIDEBAND av i INVASION (`s47.music.SidebandInvasion` 0). Kandidaten og installasjonen besto Vulkan-prøvestart og 8 826 selvtestsjekker. d231- og d232-pakkene er fjernet for diskreserven; d233 er tilbakeføringspakke. Ikke spilt av Tom.

## Installert 29. november kl. 18:48 (d233), versjon 0.9.233

Pakkegrunnlag `1b1bc646b`. Inneholder direkte håndkontrollstyring på SARO-terminalene, knappetips i lagre-/lastemenyen og felles snikepersepsjon for romvesenene. Linux-kandidaten og installasjonen besto Vulkan-prøvestart og 8 663 selvtestsjekker. Alle 213 filer under Saved var identiske før og etter. Fysisk håndkontrollprøve av Alderete gjenstår.

Fjernet den verifiserte, genererte d230-pakken for å sikre plass til pakkingen. d231 og d232 er beholdt, med d232 som tilbakeføringspakke. Etter installasjonen var 113,7 GB ledig.

## Installert 29. november kl. 10:04 (d232), versjon 0.9.232

Pakkegrunnlag `edfa5eb7b`. Linux-kandidaten og installasjonen besto røyktest på Vulkan og 8 660 selvtestsjekker. Alle 201 lagringsfiler var identiske før og etter installasjonen. Tilbakeføringspakken er d231.

Den første automatiske runden for hvile på natt 1 besto 19 av 19 sjekker i Unreal-editoren (`06caa6ccd`). Off watch ble avvist kl. 20:00 med klokka på samme tidspunkt. Skålene snudde kl. 00:41. Hvile kl. 02:00 førte til dag 2 med arrayloggen, lønnsslippen og den nye saken i behold.

Hvilen beskytter den åpne ledehendelsen, Alderete-saken har forberedelse på dag 4 og åpner natt 5, og nattsporet holdes synlig i det korte oppdragskortet. I den automatiske månedsprøven (30/30 på `b8b95fa86`) startet landingen ved Baca-vindmølla natt 6. Prøven gikk glipp av veiglimtet natt 7 og fikk avtrykkene ved veien. En egen spilleprøve av Alderete og en kjøreprøve av selve veiglimtet gjenstår. Fremdriften for de øvrige nettene står i [TODO](TODO.md).

## Installert 29. november kl. 00:27 (d231), versjon 0.9.231

Pakkegrunnlag `3f3b8340e`. Editor- og Linux-bygg besto, med 8 651 selvtestsjekker og Vulkan-røyktest av både kandidaten og installasjonen. Kvitteringen bekrefter at 201 lagringsfiler var identiske før og etter installasjonen. Tilbakeføringspakken er d230.

- Hvilen etter bortføring gjelder bortføringsnatta og natta etter. Runde 1–3 av store natt er lagt til natt 13, 16 og 25 i nye spill. For eldre lagringer som er forbi en runde, bevares det opprinnelige vinduet.
- Månedsprøven passerte 30 sjekker i den samme spillkoden etter at testdriveren ble rettet (`247ba8eb4`). ROUTING 7 kom på dag 16, rulleteksten på dag 31, og punkt 4 på telex dag 32 etter Continue.
- [30-nattershistorien](../Design/World/UFOHistorie30/README.md) er revidert etter Claudes kritikerrunde 11. De nye manusvalgene har egne byggebehov og prøver i kontrollarket.

## Installert 27. november kl. 13:50 (d230), versjon 0.9.230

Bygg og selvtest besto hurtigkontrollen. Pakket kandidat og installert spill besto røyktesten. Pakkegrunnlag `55c3d686c`, med kvittering for at 201 lagringsfiler ble bevart. Ingen menneskelig spilleprøve er registrert for denne leveringen.

- Tekstrettinger fra spilleprøven, skapzoom med panel og en lønnsslipp som forklarer beløpene.
- Ukesakens utfall E kan skje ved skjulet fra natt 5. SARO viser tegn på at noen har vært der.

## Installert 27. november kl. 12:33 (d229), versjon 0.9.229

Skift 26.–27. nov, levering 5, etter Toms spilleprøve av 0.9.228. Full gate og levering ALL PASS. Ni grener, hver lest av en uavhengig leser og rettet etter funnene; settet ble bygget og selvtestet samlet først (8607 sjekker, 0 FAIL, Freeform-regresjon 273 PASS). Ikke spilt av menneske.

- **SARO-heltebilde runde 10–11** (`s47.look.SaroHero`): kjeglen som myk glød og linseglød (Tom godkjente gløden over stjernene), bakkedis, blått himmellys skumring og natt, annekset belyst nederst, oransje sokkellinje borte, bredere vegg-striper, forgrunn med kaktus og yucca, brutte asfaltkanter på gårdsplassen.
- **Lys på avstand og sirkler** (PLAY-1126-03/04/05, `s47.events.ReadableFar` 1): fjerne lyspunkter fra andre områder; «sett» innen 40 m eller 400 m i sikt; sirkler aldri over SARO, med klokkeslett og «good till», tre sluttilstander på kartet; ett forsiktig-opptak om gangen.
- **Tilbakemelding i sirkelen** (TOM-1127-12, `s47.events.CircleFeedback` 1): nåla peker mot sirkelens mål, «Look for: …», én innspilt Dale-linje, «Logged. Circle closed.» / «Nothing out there.».
- **Hovedmeny V2** (TOM-1127-09, `s47.ui.MenuV2` 1): kortere meny etter Toms mockup, INVASION egen skjerm, smal markør, løftet himmel og dempede stjerner **bare i menyen**.
- **Spenningsregissør, skive 1, 1b og 2** (`s47.tension.*` 1): måler det spilleren merket (logg, F10); rulletekst etter vurderingsnatta og ROUTING 7 punkt 4 dagen etter; CROSSTALK-løfter holdes; vekking før arraybeats (`WakeForBeat`); erstatningshendelser spør rytmen (`Substitute`, PLAY-1127-A); 47-vernet fjernet (`s47.story.No47Guard`).
- **Vind** (TOM-1127-13, `s47.audio.WindReal` 1): ca. 8 dB lavere på rolige netter, stille perioder og kast.
- **Notatboka** (`s47.ui.NbNoGhost` 1): tegningene uten dobbel skyggekopi.
- **Lyd** (TOM-1127-15, `s47.audio.OrbHum`, `BatSounds`, `TvSnow` 1): CC0-summing fra kula og høyere drønn, flaggermus ved lyktene, TV-sne i stedet for blip.
- **Fotobetaling på OPS-PC-en** (TOM-1127-16, `s47.econ.PayAtOps` 1): mørkerommet lager kopien; OPS betaler opp til ukas tak, resten venter.
- **Bilder på alle SARO-vegger** (TOM-1127-17, `s47.saro.PinAnywhere`, `WallFinds` 1): oppheng på alle innvegger, plakater og nye bilder å kjøpe og finne.

## Installert 27. november kl. 08:32 (d228), versjon 0.9.228

Skift 26.–27. nov, levering 4. Full gate og levering ALL PASS (to stopp på flettekonflikt mellom to grener først; rettet). Tre grener, hver lest av en uavhengig leser og rettet etter funnene. Ikke spilt av menneske.

- **SARO-heltebilde runde 9** (`s47.look.SaroHero`): synlige lyskjegler med dis under gårdslampene igjen (Tom 05:43: «mangler lyskjegler med dis»), svakere kjegler bak bilen, tett glorie rundt lampeglasset, våtere innkjøring. Kritikerne uenige (6,5 mot 5).
- **Hendelser venter på spilleren** (PLAY-1126-01/02, `s47.events.WaitForPlayer` 1): meldte steder (kinoen, vinduet, kveg m.m.) står til spilleren kommer eller til daggry, deretter «missed» på arket; lys Dale har meldt henger til spilleren er nær (høyst 2,5 t); ett Dale-oppdrag om gangen (høyst 90 min), minst 30 min mellom og høyst 3 per natt; ventende meldinger går ut etter 45 min. Selvtest og Freeform-regresjon består; ingen naturlig natt spilt.
- **Tekst etter kritikerrunde** (`s47.text.Critic1127` 1): «taken» fjernet fra 23 spillertekster, notatbokguiden sier at benken betaler for foto, lange toasts kortet, «TAKE KEPT.», CE-5 heter CONTACT, amerikansk stavemåte. Innleste Dale-linjer ikke endret.

## Installert 27. november kl. 05:51 (d227), versjon 0.9.227

Skift 26.–27. nov, levering 3. Full gate (selvtest, mottaker, bevis, regresjon) og levering ALL PASS. Tre grener, hver lest av en uavhengig leser og rettet etter funnene. Ikke spilt av menneske.

- **SARO-heltebilde runde 8** (`s47.look.SaroHero`): annekset lyses av lampen i innkjøringen og myk refleks, vegglampene har smalere og varmere kjegler, bilen og fatene er ikke utbrent, mykere stolpeskygge i skumring, den oransje klatten i horisonten er borte, jordvoller langs rampa. Kritiker 5,5 → 6,0–6,8. Tom 05:43: lyskjeglene med dis under gatelysene mangler nå; tas i runde 9.
- **SARO-skall** (`s47.look.SaroShell` 1): ny Blender-modell med takdekk, brystning, takrenner, ventiler, kabelrør og dør- og vinduskarmer i FAB-materialer; den gamle taknoden skjules bare der skallet vises.
- **Foto betales ved fremkallerbenken** (PLAY-1126-11, `s47.econ.PhotoPayText` 1): all tekst sier samme sted; lappen viser ukas tak og at det nullstilles mandag; «No money left» sier hvordan man tjener; lukkeren sier «Photo exposed.».
- **Knowledge-arket** (del av PLAY-1126-12, `s47.ui.KnowledgeTidy` 1): stempel og overskrift vises én gang, og en avkuttet tittel som gjentar teksten skjules. Skisse/bilde på arket gjenstår.

## Installert 27. november kl. 03:17 (d226), versjon 0.9.226

Nattskift 26.–27. nov, levering 2. Full gate (selvtest, mottaker, bevis, regresjon) og levering ALL PASS. Fire grener, hver lest av en uavhengig leser (dørfiks to ganger). Ikke spilt av menneske.

- **SARO-heltebilde runde 7** (`s47.look.SaroHero`): rampa om natta har FAB-betong, våt respons og eget lys; okersand helt inn mot belegget (77 små flekker); busker og småstein i forgrunnen; sumpkjøler og kondensator på takene. Store asfaltlapper fra BatchB fjernet (`s47.saro.BatchB.NoPatch` 1, 0 = som før). Kritiker 4,5 → 5,5 (ny vinkel 6,5). GPU +1,1–1,6 ms i 1440p.
- **INVASION-lyd** (`s47.invasion.Chip` 1): SID-musikk v2 (Tom: «Godkjenner de sid der») og 8-bit-lyder. Ikke lyttet til i spillet.
- **Dørterskler ved SARO** (`s47.alien.DoorFloor` 1): planlegging og kropp er enige om gulv i dørene (hull i terskelkollisjonen ved utgangsdøra, sømmer i gulvet ved sørdøra). Editorprøve: utgang 4/4, sør 4/4. Terskelkollisjonen bør også rettes i modellen.
- **Damen på benken svever ikke lenger** (PLAY-1126-09, `s47.npc.BenchGround` 1): føttene og benken settes på bakken ved vaskeriet. Ikke sett på skjerm ennå.

## Installert 26. november kl. 23:26 (d225), versjon 0.9.225

Nattskift 26.–27. nov (Tom: «fortsett med SARO oppgradering ... iterer til SARO får demo standard»). Full gate (selvtest, mottaker, bevis, regresjon) og levering ALL PASS. Fire grener, hver lest av en uavhengig leser. Ikke spilt av menneske.

- **SARO-heltebilde runde 6** (`s47.look.SaroHero`): varmt opplyst vindu i operasjonsrommets bakvegg, mørkere matte flekker på den lyse sanden, myk asfaltkant med støv, småstein og tuster, hjulstopp, stein og kratt i forgrunnen. GPU +0,9–1,5 ms i 1440p.
- **Bodycam-spøkelser rettet** (PLAY-1126-13, `s47.look.Photo86.BodyBend` 1): daggraderingen leser nå dybden der linsen hentet pikselen fra.
- **SARO-modeller del 1** (`s47.saro.BatchB` med `.Ground`, `.Kerbs`, `.Flora`): FAB-flekker og lapper på asfalten, betong på bilplassen, kantstein, hjulstopp og striper med ekte mål, galvaniserte rekkverk, ekte gress, salvie og stein i stedet for webkort. Taket/AC (S2) gjenstår.
- **Benkedamen og romvesener får ikke bakkedecaler** (PLAY-1126-09, `s47.npc.NoDecals`); **tydelige fotspor ved bilen** (PLAY-1126-10, `s47.grey.ClearPrints`).
- **SARO-rampen** (`s47.alien.RampApron`): romvesenene kommer nå fra gården opp rampa (utgangsdøras to-start består i editorbygg); utgangsdøras open-replan feiler fortsatt på en egen feil (gulv under sålen mellom prøvepunkter).

## Installert 26. november kl. 17:20 (d224), versjon 0.9.224

Rask gate og levering ALL PASS (kjeden stoppet to ganger på egne driftsfeil, ikke spillet; pakkingen fullført for hånd). SARO-heltebildet bruker nå FAB-blokkvegg som standard (Tom 26. nov: «Ta blokkvegg»); `s47.look.SaroHero.Dev "Walls=1"` gir puss. Bilde fra installert spill: `~/scratch-bm/saro-hero-20261126/installed-d224/`. Ikke spilt av menneske.

## Installert 26. november kl. 16:50 (d223), versjon 0.9.223

Rask gate og levering ALL PASS. Samme spill som 0.9.222, men pakken har nå det våte asfaltmaterialet til SARO-heltebildet (`M_SaroHero_AsphaltWet`, utenfor Git). 0.9.222 ble pakket uten det og tegnet vannpytter med harde kanter. Prøvd i installert spill 0.9.222: stiger 24/24, sørdøra PASS, utgangsdøra FAIL ved rampefoten (kjent).

## Installert 26. november kl. 16:30 (d222), versjon 0.9.222

Dagskift 26. nov. Ikke spilt av menneske. Full gate (bygg, selvtest 8481 sjekker, mottaker, bevis, regresjon) og levering ALL PASS. Fire grener, hver lest av en uavhengig leser; funnene ble rettet før fletting.

- **SARO-heltebilde** (`s47.look.SaroHero`, 1; Tom 26. nov: ett område av gangen, SARO først): gatelyktene har lysende skål under et mørkt hus i stedet for et lyspunkt (Toms ønske), våt asfalt og gang som speiler lampene i regn, FAB-puss på veggene, varmere og sterkere vegglamper, én kald aksent ved inngangen, tåkelommer i gården. `s47.look.SaroHero.Wet` tvinger vått for bilder; `s47.look.SaroHero.Dev "Navn=verdi"` justerer uten bygg (`Walls=2` gir blokkvegg). GPU +0,9 til 1,7 ms på High. Kritiker ca. 5/10; modellene er nå det som mangler.
- **Romvesener i døråpninger** (`s47.alien.DoorPass3`, 1; PLAY-31-19): veigitteret leses ferdig mens de små er ute, en kropp løsner fra inntil 10 cm vegg, og skjulte brukbokser i dørene stenger ikke lenger. Sørdøra består alle tilfeller; utgangsdøra feiler fortsatt før døra, ved rampefoten i gården.
- **Stiger:** SARO-stigens fot ved lagring halvveis bruker nærmeste gangbare punkt.
- **FAB-importskript** for overflatene (`Tools/fab20261126`).

## Installert 26. november kl. 13:01 (d221), versjon 0.9.221

Dagskift 26. nov. Ikke spilt av menneske. Rask gate og levering ALL PASS.

- **Grafikkløft på som standard (Tom 26. nov: «slå på forbedringer»):** `s47.look.LandPlaces2`, `s47.look.TownRoadEdge`, `s47.look.Station01Fix` er nå 1 (fototeksturer 2 og toalettdisen var allerede på). Av fortsatt: bakken ved Feed & Seed og sheriffen (må bakes), Megaplants (håndimport), speilkuttene.
- **Stiger:** stigen på SARO kan tas fra taket (stigefoten lå utenfor gangbar sone); høyet på låveloftet stenger nå (smal gang).
- **Dørprøven for romvesener:** to feil i selve prøven rettet (måling over to rammer, oppstart før kameraet fulgte); spillet var ikke feil.
- **Dokumenter:** [ART_BIBLE](../Design/ART_BIBLE.md) (stil, lys, teksturtetthet; utkast, Tom avgjør) og [WEB_MODEL_AUDIT](../Design/WEB_MODEL_AUDIT.md) (gamle webmodeller, SARO først).

## Installert 26. november kl. 12:36 (d220), versjon 0.9.220

Dagskift 26. nov. Ikke spilt av menneske. Rask gate og levering ALL PASS (første forsøk stoppet på en selvtest for SARO-stigen som sammenlignet med float-PI; testen er rettet). Fem grener, hver lest av en uavhengig leser.

- **Mørkerommet (Tom 26. nov):** benken er ett trykk (`s47.photo.BenchOnePress`, 1); maskinen ved siden er forstørreren (`s47.photo.Enlarger`, 1): velg et av de seks nyeste bildene, en del og 2x/4x; $1 papir og 3 minutter; små fjerne motiv på negativet kan bekreftes hos OPS.
- **Klatring i stiger** (`s47.play.Ladders`, 1): låvestigen til høyloftet (gangbar del med full takhøyde) og stålstigen til kontrollromstaket på SARO (taket regnes som ute). Lagring på stige eller tak gir stigefoten.
- **Cosmic ambient med astronautradio** (`s47.audio.CosmicMix2`, 1; nivå `s47.audio.CosmicMix2Gain`, 11,4 dB): Toms godkjente v3-miks.
- **Nye stemmelinjer:** Dales hendelseslinjer, «Something red on …» tre steder og bylinjer (godkjent av Tom; alle tolv nye Dale-linjer ASR-eksakte).
- **Land places** (`s47.look.LandPlaces2`) og **Station01** (`s47.look.Station01Fix`): av i denne versjonen, på fra neste (Tom: «slå på forbedringer»).

## Installert 26. november kl. 11:40 (d219), versjon 0.9.219

Dagskift 26. nov. Ikke spilt av menneske. Rask gate og levering ALL PASS (første forsøk stoppet fordi en selvtest som tvinger fram en skrivefeil logget ordet FAILED; ordlyden er rettet). Seks grener, hver lest av en uavhengig leser.

- **Toms valg 26. nov på som standard:** `s47.loop.StaleTakeReset`, `s47.taken.RepairWaive`, `s47.loop.LastStretchOut`, `s47.perf.NaniteDice`, `s47.perf.ShadowNoHZB`, `s47.look.ToiletV2Haze`, `s47.alien.DoorPass2`, `s47.alien.Hive` (CROSSTALK følger med). `s47.loop.Week2Lull` er av.
- **Grafikkvalg «1986 film look»** OFF/SUBTLE/FULL (av som standard) under «Mirror quality».
- **Intro Drive også på 1420 AM** (`s47.radio.IntroDrive1420`, 1). **Himmellysene større på avstand** og et svakt jevnt skjær på låve- og oppdragslys (`s47.look.SkyFlareFar`, 1).
- **Startbåndet kan hoppes over** når spillet er klart (`s47.startup.TapeSkip`, 1).
- **Av som standard (Tom avgjør):** autolagring skrevet i bakgrunnen (`s47.save.AsyncWrite`), 8K-teksturer strømmet på 4K under Ultra (`s47.perf.Tex8kBias`), bakken ved Feed & Seed og sheriffen (`s47.town.GroundFeedSheriff`, må bakes først), grusskulder langs byveiene (`s47.look.TownRoadEdge`).
- **Jeep 2:** reservehjulet innenfor lengden (`s47.jeep.SpareFit`, 1; uten virkning på r15-kroppen).
- **Sheriffens svar** lover ikke lenger patrulje som ikke finnes (T16-17).

## Installert 26. november kl. 10:54 (d218), versjon 0.9.218

Dagskift 26. nov. Ikke spilt av menneske. Rask gate (bygg og selvtest) og levering ALL PASS. Seks grener i én batch, hver lest av en uavhengig leser før fletting.

- **WORLD-04-vakt (`s47.fix.World04`, 1):** hullet i SARO-veggen var tre deler av kontorrommet som ikke ble tegnet (bilde 16 gjenskapt én til én). Dagens bygg viser det ikke (12 bilder over kveld, bytur og hvile); vakten viser delene igjen og logger hva som skjulte dem hvis det skjer.
- **Romvesener i dører (PLAY-31-19, `s47.alien.DoorPass2`, 0 i denne versjonen; 1 fra Toms valg i neste):** ny rute når en dør på veien lukkes eller åpnes; prøven `-S47AlienDoorTest`.
- **Garasjeporten på bensinstasjonen** (`s47.town.GasRollUpModel`, 1): splittet modell importert.
- **Fototeksturer runde 2** (`s47.look.PhotoTex2`, 1): seks flater koblet; F10-gruppe «Photo textures 2 (M6)».
- **Usynlige vegger ved dineren:** kjente bokser i diner V2-fotavtrykket.
- **Stemmemanifest:** nye Dale-hendelseslinjer og bylinjer i manifestet (lyden importeres i neste levering).

## Installert 26. november kl. 10:03 (d217), versjon 0.9.217

Dagskift 26. nov. Ikke spilt av menneske. Rask gate (bygg og selvtest), som avtalt for leveranser i løpet av skiftet.

- **Speilkvalitet i grafikkvalgene (Tom 26. nov):** ny linje «Mirror quality» (LOW / STANDARD / FULL) under «Vehicle mirrors». Forhåndsvalgene: Very Low og Low = LOW (lette speil, annenhver ramme), Medium og High = STANDARD (lette speil uten egne skygger, ny standard), Ultra = FULL (som før). En innstillingsfil uten nøkkelen får forhåndsvalgets speil. `s47.perf.MirrorLite`/`MirrorEveryOther` er nå bare utviklerbrytere.
- **Raskere oppstart, fire brytere av som standard (Tom avgjør):** `s47.startup.EarlyTownCheck` (byggkontrollene i Caliche på arbeidstråder fra kartlastingen), `s47.startup.EarlyManifest` (manifestet lest tidlig), `s47.startup.SharedManifest` (lest én gang), `s47.startup.QuickReady` (ingen fast 3 s-venting). Målt i editor: første bilde 5,3 s tidligere, klar 4,7 s tidligere. Menyen kommer fortsatt etter startbåndet (ca. 18,5 s), som er den egentlige grensen.
- **Prøver:** selvtest OK; rask gate PASS, levering ALL PASS. Uavhengig gjennomgang av begge grenene før fletting.

## Installert 26. november kl. 08:05 (d216), versjon 0.9.216

Nattskift 25.–26. nov. Ikke spilt av menneske.

- **Bilspeilene (`s47.perf.MirrorLite`, 0 som standard, Tom avgjør):** speilfangstene tegner ikke egne dynamiske skygger. Målt i editor -game (High, 1440p, 60 %): førerhuset 32,7 → 26,0 ms GPU. Speilbildet er nesten likt; i venstre sidespeil mister tanken sin lille skygge og lampedisen blir litt flatere. Funn: show-flaggene i `MakeCaptures` (skygger, tåke, partikler av) ble aldri brukt, fordi `OnRegister` skriver klassestandarden tilbake.
- **`s47.perf.ShadowNoHZB` (0 som standard):** `r.Shadow.Virtual.UseHZB 0`; målt 0,8–1,6 ms mindre GPU ved SARO og i Main Street, likt bilde. Ikke målt under kjøring.
- **`s47.perf.MirrorEveryOther`** er nå målt: −3,4 til −4,7 ms i førerhuset, litt mer hakking (p95 37 ms).
- **Prøver:** selvtest OK; toalettprøven PASS med 1 og 0; Looks 82 PASS, 3 FAIL (Main Street, kjent); full gate PASS, levering ALL PASS.

## Installert 26. november kl. 06:30 (d215), versjon 0.9.215

Nattskift 25.–26. nov. Ikke spilt av menneske.

- **Bildefrekvens (GPU-FPS-20261123), to kutt av som standard (Tom avgjør):** `s47.perf.NaniteDice` lar Nanite-tesselleringen dele i 4 interne piksler under 100 % oppløsningsskala (målt 0,5–1,9 ms mindre GPU i alle visninger på 0.9.214, likt bilde); `s47.perf.MirrorEveryOther` fanger høyst ett bilspeil annenhver ramme (anslått rundt 7 ms i førerhuset, ikke målt). Målingene står i `~/scratch-bm/gpu-fps-20261126/REPORT.md`; grafikkselvtesten sjekker at kuttene finnes og står på 0.
- **Prøver:** selvtest OK; toalettprøven PASS med 1 og 0; Looks 82 PASS, 3 FAIL (Main Street, kjent; første forsøk krasjet i motorens oppstart, gjentok seg ikke); full gate PASS, levering ALL PASS.

## Installert 26. november kl. 05:09 (d214), versjon 0.9.214

Nattskift 25.–26. nov. Ikke spilt av menneske.

- **Toalettet, runde 2 (`s47.look.ToiletV2`):** lave plasthetter på doens bolter i stedet for hvite kuler; speilglasset skarpere (glassruhet skalert, kantene og rammen beholder matt avflassing); valgfri støvdis i lysrørets lys (`s47.look.ToiletV2Haze`, 0 = av som standard, 1 = svak glød, 2 = bare lysrørets spredning; Tom avgjør).
- **Dieselaggregatet** står 32 cm lenger sør med nytt toalett, så det ikke går inn i toalettets hjørne (Looks: SARO-veggene uten treff).
- **Fastlåst opptakssak (`s47.loop.StaleTakeReset`, 0 som standard, Tom avgjør):** et opptak som ble stående halvferdig etter strømbrudd eller at antennen svingte, nektet alle kort i fem netter i 30-netters-kjøringen (netter 12–16, betaling $8, 0, 0, 0, 0). Med bryteren på slippes en slik sak kl. 08:00 neste dag, med melding til spilleren.
- **Uke 2 (`s47.loop.Week2Lull`, 0 som standard):** litt tettere småhendelser i uke 2 (etter 65 min, inntil tre per natt).
- **Prøver:** selvtest OK; toalettprøven 16/16 PASS med dis 0 og 1 og med gammelt toalett; Looks 83 PASS, 3 FAIL (Main Street, kjent); full gate PASS, levering ALL PASS.

## Installert 26. november kl. 01:59 (d213), versjon 0.9.213

Nattskift 25.–26. nov. Ikke spilt av menneske.

- **Nytt toalett på SARO (`s47.look.ToiletV2`, 1 = nytt, 0 = gammelt):** laget etter AnyScene-metoden (apekshik/anyscene, MIT) med egne prosedurale Blender-modeller og bakte 4-kanals PBR-teksturer (`Content/SaroToiletV2`, `Tools/sarotoiletv2`): flisvegger med skitne fuger og grønn kantlist, vinylgulv, do med rustrenner og kalkring, vask med rustrenne, avflasset speil, håndkleskap, bøtte med mopp og lysrørsarmatur som av og til flimrer. Det gamle gulvet og veggene står usynlig igjen for Lumen, så rommet er mørkt med lyset av.
- **Bryterskapet til generatoren** stod inne på toalettet; med nytt toalett henger det på annekset sør for tilbygget.
- **Toalettprøven:** gangen gjennom døra går nå klar av moppbøtta i gangen (prøvens sti var foreldet; spilleren kom alltid inn).
- **Prøver:** selvtest OK; toalettprøven PASS med 1 og 0, også i installert pakke («fixtures V2»); full gate PASS, levering ALL PASS.
- **Kjent:** dieselaggregatet går 7 cm inn i toalettets sørøstre hjørne; rettet i neste bygg.

## Installert 26. november kl. 00:21 (d212), versjon 0.9.212

Nattskift 25.–26. nov. Ikke spilt av menneske.

- **Story-rester ute:** Anomaly-piloten er fjernet (STORY-OUT 26, −1646 linjer); ankomstområdet har egen fil `S47ArrivalArea.h` (STORY-OUT 27). Ingen endring i spillet.
- **Prøvebildene:** lampeprøven parkerer sheriffbilen ute mens bildet tas (ikke lagret), så blinklysene på bilen kan måles; lyktestolpe-prøven leser de faktiske trekantene etter kuttet, også i pakken.
- **Prøver:** selvtest OK; Lamps (lift) 23/23 PASS; Looks 84 PASS, 3 FAIL (Main Street: 4 usynlige blokker, kjent); full gate PASS, levering ALL PASS.
- **Kjent:** toalettprøven feiler på gangen inn gjennom den åpne døra (en navnløs kolliderer ved x 1,29 z 5,46). Under arbeid.

## Installert 25. november kl. 23:19 (d211), versjon 0.9.211

Nattskift 25.–26. nov. Ikke spilt av menneske.

- **Egne stemmer i Caliche (`s47.voice.TownVoices`):** visesheriffen, betjenten på bensinstasjonen, kvinna på vaskeriet og suvenirmannen har designede stemmer (OmniVoice-design fra egenskaper, ingen opptak av ekte personer; banken townvoices, 61 av 64 linjer, tre står som tekst). Ikke lyttet på av meg; prøver sendt Tom.
- **Deler fra disken:** linjene på feederen, S-03-panelet og i notatboka sier hvor delene er (lomma, bilen innen rekkevidde) i stedet for «pakk ut på GARAGE RECEIVING»; alarmboksen på gården tar sikringen fra pakken (`s47.loop.PartsAtHand`).
- **Lampetåke:** Main Street i Caliche får lommer ut til 120 m, lamper i synsfeltet først, lommene holder lampa og toner inn og ut (`s47.look.LampLiftAirTownReach`, `AirView`, `AirHold`, `AirFade`); ingen lommer på Lav/Svært lav, høyst 4 på Middels (`AirTier`).
- **Usynlige vegger:** steinføttene bruker bakte omriss når pakken ikke kan lese modellen (`s47.walk.RockStripsBaked`, `Config/Walk/rock_strips.json`); Grange holder bilen med veggene sine (`s47.town.TruckFoot`); høyriva og ballestabelen på gården har sirkler som passer (`s47.farm.FitSolids`). Looks-prøven skiller nå målt og umålt i pakken.
- **Prøver:** selvtest OK; i editor Looks: usynlige blokker SARO 0, gården 0, Main Street 4 (21 før); full gate PASS, levering ALL PASS.

## Installert 25. november kl. 20:59 (d210), versjon 0.9.210

Nattskift 25.–26. nov. Ikke spilt av menneske.

- **30-nattersprøven (PROOF-W4):** bortføringen eldes i prøvens tempo (`s47.taken.AgeAtPace`, bare utviklerkjøring; før holdt den natta i fem spilltimer), og uke 4 får fyll etter 30 min stillhet, høyst 6 per natt (`s47.loop.Week4Lull`). Prøvespilleren holder seg inne etter Wards siste advarsel (`s47.dev.NaturalHeedsWard`). To brytere som endrer spillet står AV til Tom avgjør: Ward stryker reparasjonene for bortføring når uka ikke betalte regningen (`s47.taken.RepairWaive`), og den tredje bortføringen kan ikke skje inne eller på SARO (`s47.loop.LastStretchOut`).
- **Looks (M6):** toalettdøras deler ble feilmeldt fordi veggtabellen manglet døråpningen; tønnene i garasjen er kjent (bare boksen måles i pakken); bildet i arkivrommet hang 72 mm inne i veggen og henger nå på sin egen vegg (`s47.look.DecorSlotFace`); lampene på antennefeltet og generatorhylla meldes «ikke kontrollert her» i pakken i stedet for FAIL.
- **Prøver:** selvtest OK; full gate PASS, levering ALL PASS. I editorbygget feiler Looks fortsatt på lampene og usynlige blokker (Main Street 21, gården 2, SARO 1); i installert 0.9.209 var blokkene 0.

## Installert 25. november kl. 19:19 (d209), versjon 0.9.209

Toms spilltest av 0.9.208 i kveld. Ikke spilt av menneske etter rettelsene.

- **Billys (`s47.look.LampLiftAirCarStill`):** tåkelommen i frontlysene toner ut når bilen kjører, inn igjen når den står.
- **Alderete-låven (`s47.look.LampLiftAirFlat`, `LampLiftAirFarm`, `LampLiftFarm`):** gårdslampene var regnet som vegglamper og ble en hvit kule; nå egen, svak andel og lomma ligger under lampa. Lysene inne i låven står lavt mot bakveggen og under loftsbjelkene (`s47.farm.BarnLightLow`).
- **Telefonen (`s47.phone.RingEarshot` 40 m):** høres og varsles bare nær kontrollromstelefonen, lyden kommer fra telefonen; også Dales og Wards anrop.
- **Kranlyden kl. 03 (`s47.unease.TapSeconds` 10):** uro-hendelsen med rennende kran stopper av seg selv, også gjennom pause.
- **Motell-TV-en (`s47.motel.TvSteady`):** jevnt sus etter sendeslutt, ingen pumpende brumming.
- **Kartet (`s47.map.WorthALookMark`):** WORTH A LOOK-kort om feederen og veiskulderen får merke på kartet mens de er åpne.
- **Feederen (`s47.place.FeederArrival`):** funnet kommer også når feederen ligger i diner-området.
- **Esperanza-gruva (`s47.mission.MineDay`):** besøk om dagen gir trekken og plankene og sier at du må komme tilbake etter mørkets frembrudd.
- **Intro Drive (`s47.score.IntroDriveRadioOnly`):** bare på radioen (1090-stasjonen), ikke i bakgrunnsmusikken.
- **Himmellys (`s47.fx.SkyFlicker`, `SkyStrobe`, `SkyTwinkle`, `SkyShimmer`, `SkyFlare`, `SkyTrail`, `FilmNoDepth`):** flyblink (dobbel strobe, rødt fyr), glimt og flimmer, ny Niagara `NS_S47_SkyFlare` (glorie, striper, gnister, spor); den mørke prikken i kjernen er borte. Stjernehimmelen urørt.
- **Butikken (`s47.ui.ShopClear`, `s47.ui.TabCash`):** CASH øverst, én kort rad per vare med pris og status, det du har samlet på én linje, detaljer nederst; notatboka viser CASH øverst.
- **Prøver:** selvtest OK (8440), F10 Sky 7/7 og Lamps 12/12; full gate PASS, levering ALL PASS.

## Installert 25. november kl. 13:37 (d208), versjon 0.9.208

FX-LIFT (Toms ønske 25. nov). Ikke spilt av menneske.

- **Lamper (`s47.look.LampLift`, `LampLiftAir*`):** de åtte nærmeste lampene innen 60 m får en svak lomme av opplyst tåke under seg, så lyset står som en kjegle i lufta: gårdslampene på SARO, veggarmaturene, taket på bensinstasjonen, lastebillysene, politilysene. Styrken stilles med `s47.look.LampLiftAirK`. F10 «Lamps (lift)».
- **Lys på himmelen (`s47.fx.SkyGlow`, `SkyGlowSprite`):** de rare lysene har glød, stråler og streker og er minst like sterke som dronelysene. Stjernehimmelen er urørt.
- **UFO (`s47.fx.UfoLift`, `UfoAir`, `UfoBeamDust`):** strålen står i opplyst luft, mindre støv. F10 «Highway (lift)».
- **Uke 4 (`s47.alien.AgendaFarSigns`):** fjerne tegn på nettene 22–29, så kurven ikke faller i siste uke. Ikke bekreftet med 30-nattersprøve ennå.
- **Lagring (`s47.save.BakTrust`, `s47.save.TimeLog`):** autolagringen kopierer en uendret lagringsfil til .bak som klone i stedet for å lese, sjekke og skrive den på nytt (mindre hakk); trege lagringer logges.
- **Prøver:** selvtest OK, F10 Lamps 12/12, Sky 4/4, Highway 6/6, First big night (M7) 50/50 (prøven gir nå walkien før kallet); full gate PASS, levering ALL PASS. Åpent: politibilen kommer ikke i bildet i prøven, Caliche-lampene ligger mest over 60 m unna, tåkelommene er bare prøvd på høy grafikk.

## Installert 25. november kl. 08:33 (d207), versjon 0.9.207

Ikke spilt av menneske.

- **Avreise og hjemkomst (`s47.alien.AgendaLeaveShow`):** natt 30 samles lysene over antennene, blusser og drar i en rask linje mot vest-nordvest; natt 36 (og hver ny runde) kommer en langsom V inn fra samme retning. Et svakt knitter i mottakeren. Én gang per lagring. F10 «Sky»: «Crew leaves (night 30)» og «Crew returns (night 36)». 0 gir de gamle passeringene.
- **Dales fire CROSSTALK-linjer** har stemme (230 av 230 Freeform-linjer med opptak).
- **NS_S47_Glow** finnes nå i spillet (manglet i Content); de rare lysene får stråler og gnister.
- **Roswell ved SARO:** fotolabens skittfilm svever ikke lenger som tak over gården (`s47.saro.HideLabDirt`), gresstuster stopper ikke kroppene (`s47.alien.RoswellGrassThrough`), stolper og rekkverk er i rutenettet (`s47.alien.PathSaroProps`), trappekanter er myke (`s47.alien.PathStepEdges`), sidesteg rundt utstikkende ting (`s47.alien.RoswellSweepFix`).
- **Prøver:** selvtest OK, F10 Sky 3/3 og Roswell 8/8, veifinning PASS 48/48; full gate PASS, pakke installert. Kjent: F10 «SARO fixes (T)» 27/33 «Generator outside» feiler i bygget (mangler CPU-data for g55/g60), bare utviklervisning.

## Installert 25. november kl. 04:18 (d206), versjon 0.9.206

Toms svar i natt og nye systemer. Ikke spilt av menneske.

- **Dagarbeid (`s47.loop.DayWorkMore`):** 5–7 kort per dag fra dag 2, første kl. 08:00, spredt gjennom dagen. De tre vanlige kortene betaler som før; dagsurveyene gir $1 hver, høyst $10 i uka (uke 1 maks ca. $140).
- **Originaler (`s47.alien.AgendaOriginals`, `AgendaRetrieve`, `AgendaReturn`):** i uke 3 trekker originaler oppmerksomhet og kan komme ut av lomma; i uke 4 hentes et som er latt ute, og kommer tilbake på gulvet ved permen natta etter (senest to netter). Slutten kan ikke tapes på dette.
- **Romvesenenes roller (`s47.alien.AgendaCards`, `CryptidGroup`):** Nordic står på åsen og krysser veien, Cosmic viser seg bare netter hun svarer, krabben har egen andel per uke; kryptidene er egen gruppe.
- **Regn:** vanlige byger i Freeform har nå synlig regn (`s47.weather.ShowerRain`), lysere om natta (`s47.weather.RainNightLit`), aldri inne. Stjernehimmelen urørt.
- **SARO:** matboksen er borte fra kontrollrommet (`s47.look.NoLunchPail`); serviceskapet er ute av gangen og reservenøkkelen ligger på kommoden ved walkien (`s47.saro.KeyInDresser`).
- **The Hive og CROSSTALK** er bygget, men av (`s47.alien.Hive 0`) til 30-nattersprøven er ren.
- **F10 «Weather (all)»:** 11 værtilstander, 37 bilder, alle PASS.
- **Veifinning:** kontoret nås gjennom åpen dør, Roswell-rutene går rundt rekkverk (sidesteg), telling og prøve rettet.
- **Rettelser:** 11 fra uavhengig gjennomlesing (bl.a. lønnsgulv, Hive-tilstand i selvtester, CROSSTALK-fangst etter ny plan, regnkomponent).
- **Prøver:** forprøve med selvtest OK, F10 4/4, 8/8 og 37/37, veifinning PASS 48/48, regresjon PASS. Full gate PASS, pakke installert.

## Installert 25. november kl. 01:09 (d205), versjon 0.9.205

Ikke spilt av menneske.

- **INVASION og romvesenene:** felles veifinning (`s47.invasion.Pathing`, `s47.alien.SharedPathing`); SARO får et ekte veigitter (rommene innen 40 m), og gitteret oppdateres bare der en kollider flyttet seg (`s47.alien.PathTiles`, idé fra Recast TileCache). Håndkontroll i INVASION, og Freeform-meldinger stopper der. Prøve `-S47InvasionPathTest`: 48 av 48 kom fram (alle seks typer) til kontrollrommet, fotolaben, østfløyen og garasjen.
- **Regn inne (`s47.weather.RainOcclusion`):** regnet faller bare under åpen himmel. Måles nå også uten effekten; bilder av streker må tas i installert spill (effekten er gyldig der, ikke i editorprøven).
- **SARO:** radioen er ute av stasjonen, med skilt om radioforbud (`s47.saro.NoRadio`); toalettdøra, inngangsdøra og den østre servicedøra fyller karmen (`s47.look.DoorFit`); telex runde 2, kalenderen fram fra båndhylla.
- **Dale** om scenariene (20 linjer, tekst til stemmen er laget); dronen kan fotograferes ute i landet og gir krav (`s47.orb.PhotoClaim`).
- **Autolagring uten hakk:** bildet til lagringsruta leses fra grafikkortet i bakgrunnen (`s47.save.AsyncThumb`).
- **Rettelser:** 8 fra en uavhengig gjennomlesing (kø-låsen i INVASION, reserveruta, gittersignaturen, dronebildet, regnbryter 0, Printf, selvtestløkker) og 2 prøvefeil.
- **Prøver:** forprøve med selvtest OK, F10 4/4 og 8/8, regresjon PASS, bilder av dører, telex, rekvisitter og regn. Full gate PASS, pakke installert.

## Installert 24. november kl. 23:10 (d204), versjon 0.9.204

Toms funn og valg fra kveldsprøven på 0.9.203 (24. nov). Ikke spilt av menneske.

- **Lagring:** autolagring hvert 45. sekund og ved milepæler, og lagring når spillet lukkes.
- **Dales stemme** til 64 linjer (`dale_de_design`): lys, støy, steder, varianter.
- **SARO:** dørene i østfløyen, alarmlampa, kontrollrommet (plakat, eske, utskrift), telex runde 1, trykksperre på knapper (en ny trykk innen kort tid svelges).
- **Antennene:** lyd og svingetid, og antennene som snur seg selv når lys er på himmelen; lysglimtet over dronene.
- **Verden:** stolpene langs veien sitter i bakken, trafostasjonen med ny sikringsboks (feeder V2), postkasse og radioprogrammer, dagjobber, kartsirkler.
- **Personene:** filmteksting uten boks og logg i notatboka (Toms valg B+C), Darlene om dagen og Marlene om natta. MetaHuman er fjernet (mappa og tilleggene).
- **Velkomstbrevet** og meldingskøen. 13 rettelser fra en uavhengig gjennomlesing og 5 fra selvtesten.
- **Prøver:** forprøve med selvtest OK, F10 4/4 og 8/8, regresjon PASS; bilder av alt nytt (dører, telex, rekvisitter, stolper, sikringsboks, alarmlampe). Full gate PASS (bygg, selvtest, mottaker, bevis, regresjon), pakke installert.

## Installert 24. november kl. 17:58 (d203), versjon 0.9.203

Ikke spilt av menneske.

- **Alarmlampa ved ARRAY-PC-en (`s47.look.ArrayAlarmLamp`):** en liten varsellampe med rød linse, festet med plate og to skruer på høyre side av skjermen, med kabel og lapp. Den gamle røde kuben som svevde 36 cm over PC-en, er borte, og lyset farger ikke lenger hele rommet (5 lm, 2,5 m). Sett på bilder fra spillet etter tre runder med lyset.
- **Dale om det som skjer der spilleren står (`s47.dale.PlaceHint`):** 36 linjer for låven, vindmølla, antennene som snur seg selv, troa, kadaver, kveg, hunder, bilen, lysene i byen og varden, og åtte grupper som dekker 96 hendelser. Rekkefølge per kall: støyadvarsel, sted, lysene.
- **Dales vanlige svar** har 11 nye varianter og gjentas ikke rett etter hverandre.
- **Prøver:** forprøve med selvtest OK, F10 3/3 og 8/8, regresjon PASS. Full gate PASS, pakke installert.
- **Ikke gjort:** Dales stemme til 63 nye linjer (vises som tekst). Scenariene (Red Hill, pumpa, Tafoya Flat, vogna) har ingen egne linjer.

## Installert 24. november kl. 16:55 (d202), versjon 0.9.202

Toms funn fra spillprøven på 0.9.201 (kl. 14:30–15:36, dag 1 og natta til 02:13). Ikke spilt av menneske.

- **Lyd på antennene, runde 3:** i 0.9.201 var lyden der, men for svak og for dyp til å høres (0,22 mot generatoren, 40 m til nærmeste antenne fra kontrollrommet). Nå: drivlyd 0,6 fra 8 m med rekkevidde 150 m, aldri under 0,30 inne, en lys motorhvin ved nærmeste antenne, og et «dunk» når siste antenne har stilt seg inn (`s47.array.SoundLevel`). Målt i lydopptak: 0,031 ute på 20 m og 0,053 fra kontrollrommet, mot generatoren 0,045. Loggen sier når arrayen starter og stopper.
- **Dører:** dørbladet teller som døra, så inngangen til SARO kan åpnes på armlengdes avstand. I døråpningen til toalettet og kontoret tegnes rommene (`s47.saro.RoomVisBands`); før sto man i en stripe utenfor alle innesoner.
- **Bilen:** bakenden velger lasten, førerhuset «gå inn» (`s47.m1.TruckRearCargo`).
- **Reparasjon:** valgt antenne blir en fast rad på oppgavelista med del, sted og neste steg, og merkes på kartet (`s47.loop.RepairRow`). «Show on ARRAY PC» merker antennen og sier det. Opplæringskortet sier «TRAINING CARD DONE».
- **Deler for hånden (`s47.loop.PartsAtHand`):** deler i en pakke du bærer, har satt ned, eller har i bilen innen 40 m, teller. Smådeler kjøpt over disken går rett i veska. Én handling pakker ut hele pakken.
- **Bildeveggen:** en klikkboks dekket bildet. Rettet. Trykk på et festet bilde åpner det stort, X tar det ned.
- **Lysdronene (`s47.orb.AscentSound`):** de stiger når de drar, med sus og et drønn etterpå.
- **Dale:** hint om lysene hvis han kalles rett etter (`s47.dale.OrbHint`, 11 linjer). Walkien er støy: et kall høres innen 30 m (`s47.walkie.Noise`). Linjene er tekst til stemmen er laget.
- **Grafikkminnet:** teksturlageret vokser tilbake (sjekkes hvert 2. sekund), og vernet begynner ved 640 MB ledig (`s47.display.VramEarly`). Målt i Toms økt: Ultra kjørte som High, 44–63 bilder per sekund til fots og 27–36 i bilen; det er kjøringen som koster, ikke byen.
- **Prøver:** forprøve med selvtest OK (ca. 8 200 kontroller), F10 3/3 og 8/8, regresjon PASS. Full gate PASS, pakke installert.
- **Ikke prøvd:** ingenting er sett eller hørt i spillet. Bildeveggen er ikke sett på bilde. Reléhakk og vind i nettet ble skrudd opp uten ny måling. 30-nattersprøven er ikke kjørt.

## Installert 24. november kl. 14:09 (d201), versjon 0.9.201

Det Tom venter på og tester. Inneholder alt fra d200, pluss dette. Ikke spilt av menneske.

- **Lyd på antennene, runde 2 (`s47.array.Sound`):**
  - De seks nærmeste antennene som svinger, høres (`s47.array.SoundDishes 6`), med litt ulik tonehøyde og forskjøvet start.
  - Inne høres svingingen dempet gjennom veggen (lavpass 550 Hz, `s47.array.SoundIndoorGain 1.2`). Før gikk lyden i utekanalen, som er av inne.
  - Alt som beveger en antenne, høres: testen etter reparasjon, den store natta, parkering. En antenne som melder seg tilbake, får kontaktorklikk.
  - Tre egne lyder fra `Scripts/make-array-sounds.py` (laget av kode, ingen opptak): vind og knirk i nettet, summing ved sokkelen, relé som hakker.
- **Grafikkminnet (PLAYLOG-20261124):** vernet fra d187 fikk alltid Ultra til å passe ved å krympe teksturlageret til null margin. Et nivå over High må nå ha 800 MB til overs (`s47.display.VramSessionReserve`), så Ultra kjører som High på 10 GB i 1440p. Lagre krympes når minnet blir trangt (`s47.display.VramPressure`), og loggen får én linje i minuttet (`s47.display.VramLog`). Ikke målt.
- **Småfeil fra Toms logg:** «the night is over» om dagen, «tonight» i en tanke om morgenen, stopp-hintet i bilen som gjentok seg (`s47.ui.StopHintOnce`), «On tomorrow's 08:00 slip.», og fokusfeilen når paneler åpnes. Stansen etter pause er bare målt (`s47.pause.ResumeProbe`).
- **Prøver:** forprøve med selvtest OK, F10 «Low lights (orbs)» 3/3 og «Roswell aliens» 8/8, regresjon PASS. Full gate PASS, pakke installert. Lydfiler fra `-S47ExportSounds` er sendt til Tom.
- **Ikke prøvd:** lydnivåene (arrayen er målt fire til fem ganger svakere enn låsen på TRACKING), grafikkminnet i byen, og 30-nattersprøven.

## Installert 24. november kl. 13:07 (d200), versjon 0.9.200

Toms valg kl. 11 ([DECISIONS](DECISIONS.md)). Tom hopper over denne og venter på d201. Ikke spilt av menneske.

- **Mottakeren:** alle fire stegene er påkrevd (`s47.rx.FindOnReceiver 0`). Søket på TRACKING har tydelig lås med lyd og lampe (`s47.rx.TrackPeak`), og tuningen ser forskjellig ut for hvert kort (`s47.rx.TuneVariety`).
- **Reparasjon av antenner (`s47.loop.QuickRepair`):** én linje sier feil, sted og del. Ett trykk ved skapet åpner den tegnede boksen, og fire klikk gjør jobben (`s47.loop.RepairSteps`). Test, tilbakemelding og kvittering går av seg selv. Klokka går, og Esc lagrer jobben.
- **Lyd på antennene (`s47.array.Sound`):** summing ved sokkelene, drivlyd ved de to nærmeste som svinger, verktøylyder.
- **Lommelykta (`s47.light.Flashlight`):** vanlig lommelykt fra start. Seksvolts håndlykt til $18 på bensinstasjonen, og batteripakke som bygges på benken.
- **Bevis gir poeng og litt penger (`s47.econ.EvidenceStanding`):** merker etter bildekarakter, høyst ti per uke, og halv betaling. Uke 1 er beregnet til +$100 (skrivebord) og +$137 (med felt).
- **Agendaen:** crawleren er lagets krabbe. Lysdronene er lagets øyne og ses også ute i landet, nærmere stedet fra 1947 uke for uke. Laget kommer tilbake natt 36, og natt 31–35 har mer cryptid-aktivitet.
- **Prøver:** forprøve med selvtest OK (8 089 kontroller), F10 «Low lights (orbs)» 3/3 og «Roswell aliens» 8/8. Første kjede stoppet i regresjonen (trinn 46 gikk den gamle reparasjonen); trinnene holder nå den gamle flyten. Full gate PASS, pakke installert.
- **Ikke prøvd:** 30-nattersprøven, lydnivåene, størrelsen på reparasjonsboksen, og dronen ute i landet på bilde.

## Installert 24. november kl. 11:44 (d199), versjon 0.9.199

Toms valg 24. nov etter analysen og spillprøven på 0.9.198 ([DECISIONS](DECISIONS.md)). Alt er nytt som standard, og hver bryter gir det gamle på 0. Ikke spilt av menneske.

- **Penger i uke 1 og porten:** `s47.econ.CaseTestsUnpaid 1` og `s47.econ.FirstSheet40 1`. Selvtesten kjører i et Freeform-spill, ikke i Story-prologen.
- **Enklere løkke (LOOP-SIMPLE):**
  - Feltbevis betaler etter kvalitet (`s47.econ.EvidenceLeads`): feltkvote $120 i uka, og et kort gir $3.
  - Båndspilleren avgjør om opptaket er rart (`s47.loop.DeckDecides`).
  - Rutinekort arkiverer seg selv (`s47.loop.AutoFile`).
  - Ukeregningen er én linje pluss reparasjoner (`s47.econ.OneLineBill`).
- **Saker og Ward:**
  - En sak er ett spørsmål som lukkes med tre bevis (`s47.loop.SimpleCases`). Tavla åpner dag 8 (`s47.loop.CasesFromWeek2`).
  - Mandagsnotatet viser de fem kravene som linjer (`s47.ward.Ledger`).
  - Telexen fra ROUTING 7 kommer dag 15, og et rart opptak kan sendes opp eller beholdes (`s47.ward.OriginalsEarly`).
  - Arket om vurderingen kommer dag to (`s47.ward.RulesDay2`).
- **Utstyr gir fordeler (`s47.gear.Edge`):** én tabell med prosent per ting, og butikkteksten sier fordelen. Pakker går rett til lageret (`s47.loop.ParcelToDepot`), og butikklista er kortere i uke 1 (`s47.loop.KitFromWeek2`).
- **Bilder og mørkerom:**
  - Bildekarakter FAINT, FAIR, CLEAR og CLOSE (`s47.photo.Grade`).
  - Fremkalling tar spilletid, og det skjer ting i mørkerommet (`s47.darkroom.Life`).
  - Kopier kan festes hvor som helst på veggene i mørkerommet (`s47.photo.Wall`).
  - Bildet av antennene er ute av førstedagslista (`s47.loop.NoArrayPhoto`).
- **Romvesenenes agenda (`s47.alien.Agenda`, [ALIEN_AGENDA](../Design/World/ALIEN_AGENDA.md)):** fire faser uke for uke, sporet fra 1947, cryptids som egen gruppe, og farligere uker etter natt 30 (`s47.alien.AfterThirty`).
- **Feil Tom fant i 0.9.198:**
  - Museklikk i menyene: en vakt retter vindusposisjonen som drev til 0,0 (`s47.pointer.OriginWatch`).
  - Mottakeren hoppet over ACQUIRE (`s47.rx.TrackingCarriesFix 0`). **Merk:** 0.9.199 har `s47.rx.FindOnReceiver 1`, der TRACKING ikke har søk. Tom snudde dette kl. 11:10, og d200 setter 0.
  - Siktepunkt, også i bilen (`s47.hud.AimDot`, innstilling under Picture).
  - Antennens stige, gangbro, dør og fot i menneskestørrelse (`s47.look.AnyDishHuman`, nye modeller i `RadioArray/AnyDish15`).
- **Prøver:** forprøve med selvtest OK (8 043 kontroller) og F10 «Roswell aliens» 8/8. Full gate PASS (bygg, selvtest, rx, bevis, regresjon), pakke installert. En uavhengig gjennomlesing fant åtte feil i de nye sakene, og alle er rettet.
- **Ikke prøvd:** 30-nattersprøven er ikke kjørt på 0.9.199. Ingenting av dette er sett i spill av et menneske, og lyd og utseende er ikke vurdert.

## Installert 24. november kl. 06:18 (d198), versjon 0.9.198

- **Roswell-vesenene titter frem i byen, rettet (`s47.roswell.TownPeekFit`, 0 = punktene fra d197):** punktene stemte ikke med byggene.
  - Ved Feed & Seed var karmen for lav, og ved bensinstasjonen sto telefonkiosken i veien.
  - Ved motellet sto en bil i siktlinjen, og i kirken stoppet glasset sikten.
  - Vesenet kan nå flytte seg langs veggen og titte frem fra kirkedøra og døra inn til bensinstasjonen.
  - Usynlige kollisjonsbokser i døråpninger stopper ikke lenger sikten. Alt som tegnes, gjør det fortsatt.
  - F10 sier nå hvorfor et punkt ble avvist. Alle 8 F10-stedene besto.
- **Prøveboten i 30-natters-beviset:** den sto fast fra natt 2 i 0.9.197. Den trykket opptak midt i den store nattas opptak og hentet aldri peilingslappen som kom ut. Boten henter nå slappen og trykker på nytt. En spiller ledes til slappen av oppgavelinja, så spillet selv var ikke låst. Det er lest i koden, ikke spilt.
- Prøver: forprøve med selvtest OK og F10 «Roswell aliens» 8/8 PASS. Full gate PASS (selvtest, rx, bevis, regresjon), pakke installert. Ikke spilt av menneske.

## Installert 24. november kl. 04:00 (d197), versjon 0.9.197

- **Løkka, hullene fra kritikerrunden (LOOP-GAPS-20261124):**
  - **Oppmerksomheten** faller saktere uke for uke, og den har et gulv i uke 2–4 (`s47.loop.WeekAttention`). Siden gulvet i uke 3–4 er over terskelen, blir hvert bilde en «varm ramme» (+$5). «LOOKED BACK» vises én gang og ikke ved hver hendelse (`s47.loop.LookedBackOnce`).
  - **Advarselen** som roper ulv, holdes fra natt 8 (`s47.loop.WarningKept`), og ærend eldes og faller bort (`s47.loop.ErrandAges`).
  - **Antennen** svarer på det du trekker i (`s47.loop.ArrayPulls`).
  - **Under opptak** gir stille stunder bare hørt uro (`s47.loop.TapeLull`).
- **Hvile etter bortføring (PROOF-1):** porten holder stengt fire netter etter en bortføring (`s47.loop.TakenRest 4`, 0 = som før). 30-nattersprøven på 0.9.196 fikk bortføringer natt 14, 16 og 17, og neste operatør tok over dag 18 før advarslene kunne brukes.
- **Roswell-vesenene titter frem i byen (PLAY-31-37):** fra hjørnet eller vinduet ved Feed & Seed, kirken, bensinstasjonen og motellet (`s47.roswell.TownPeek`). F10-runden fant bare kirkehjørnet. Rettelsen er på `claude/peek-spots-20261124` og er ikke levert ennå.
- **Egne mål for vesenene (ALIEN-AI, `s47.alien.Goals`):**
  - Den bleke leter der spilleren er på vei.
  - Den høye holder seg utenfor bilen.
  - De små iakttar fra 10 m og viser seg i sine timer, én gang per natt.
- **T16:** nøklene for reparasjon etter bortføring lagres.
- Prøver: forprøve med selvtest OK (0 FAIL) og F10 «School (M4)» 23/23 PASS. Full gate PASS (selvtest, rx, bevis, regresjon), pakke installert. Ikke spilt av menneske.

## Installert 24. november kl. 00:26 (d196), versjon 0.9.196

- **Ladera, runde 2:** farmmaterialene tegnet seg som motorens grå rutenett. De mangler flagget for instanserte modeller, så murer og hus lages nå som egne modeller med varme adobefarger. Kirken har lys kalket leirpuss, klokkegavl, klokke og kors. Torg og tomter har grus og caliche-jord, og veien flytter seg ikke lenger når stedet bygges på nytt.
- **En bortføring koster penger (T16-17 punkt 7, Tom 22. nov):** batteriet og lyktene på bilen er svidd, eller lommelykt og opptaker hvis bilen ikke var i lyset. Regningen er $8–12 og kommer som egen linje på neste ukeregning, innenfor taket på $12 for reparasjoner (`s47.taken.RepairBill`). Vinsjens tekst i butikken sier hvilken gjørme den er til for (`s47.econ.WinchSaysWhere`).
- Prøver: full gate PASS (selvtest, rx, bevis, regresjon), pakke installert. Ikke spilt av menneske.

## Installert 23. november kl. 23:37 (d195), versjon 0.9.195

- **Ladera, runde 1 (PCG-CALICHE):** pusset gårdsmateriale på murer og hus. Tolv varme dørlamper uten skygge er tent fra kl. 19; kirken og trappestolpene lyser hele natta. Det vokser ikke lenger planter på vei, tomter, terrasser og trapper (`SetBare`, bare med `s47.townmap.Enable 1`). Bildene i F10 tas på avstand, utviklermerkene skjules, og en F10-runde skriver aldri om kartfila.
- **Ukekurven (LOOP-CURVE-20261123):**
  - Et feltbesøk som ikke tar spilleren, slipper etter 1,5 time (`s47.loop.FieldVisitHours`, 0 = 3 t). I uke 4 holdt feltbesøkene natta fra 22 til 01 og ga 47 avslag.
  - Uro og fyllet i stille stunder stiger med uka. Fra uke 3 prøver fyllet noe sterkere først (`s47.loop.WeekRise`), og det er færre småting i uke 3–4 (`WeekRiseQuiet`).
  - 30-nattersrapporten teller nå bortføringer riktig. 0.9.193 hadde to, natt 13 og 17, begge gjennom porten.
- **Pengene i uke 1 (LOOP-CASH-20261123):** nattsammendraget venter på ukeregningen kl. 08 (`s47.dev.SummaryAfterReview`). Riktig målt beholdt uke 1 $164. To grep som gir rundt $122, ubetalte casetester og første regning med $40 i vedlikehold (`s47.econ.CaseTestsUnpaid`, `FirstSheet40`), er bygget, men står AV inntil Tom sier ja (de endrer ECON-TUNE21).
- **Skrekkidé 11 videre:** et besøk på SARO etterlater én forandring neste gang du er der eller våkner der: stolen snudd, skuffen åpen eller fotspor. Du får knirk, en notis i notatboka og litt mer oppmerksomhet. Det skjer aldri før natt 4 og aldri to netter på rad, oftere i uke 3–4, og forandringen settes tilbake neste kveld (`s47.horror.Disturbed`; 0 = som i d181).
- **F10 «School (M4)»:** kritikerbilder, seks gangruter og gjemmestedene H1–H15.
- Prøver: full gate PASS (selvtest, rx, bevis, regresjon), pakke installert. Ikke spilt av menneske.

## Installert 23. november kl. 22:50 (d194), versjon 0.9.194

- **Byverktøy (PCG-CALICHE-20261123, M0–M4):** vektorkart i `Config/TownMap/*.json` og generatorer for vei, tomter, terrasser, trapper, murer med åpninger og fasadegrammatikk. Gangdata, dører og gjemmesteder kommer fra samme kart, og byggeregelen sjekkes for hvert sted (to utganger, lys, forbindelse). F10 har gruppen «Town map (M4)» for å flytte punkter, bygge på nytt, skrive kartet og sjekke stedet.
- Prøvestedet er den oppdiktede grenda Ladera (`mesa_hamlet.json`) under den sørøstre mesaen: én grusvei, to tomter, tre terrasser, tre trapper, en adobemur rundt kirken og sju hus. Kontrollen i spillet gir 10 regler PASS og 0 FAIL.
- **Alt er AV som standard** (`s47.townmap.Enable 0` = byen som i 0.9.193). Ingen eksisterende bygning er endret.
- Prøver: full gate PASS, pakke installert. Ikke spilt av menneske.

## Installert 23. november kl. 16:37 (d193), versjon 0.9.193

- **Glass uten kollisjon:** skolens klare glass og persienner og Grange-hallens glass og lampeglass stopper ikke lenger sikt- og bruksstråler (`Tools/freemodels`: `no_collision_materials` per modell). Glassblokkene og det matte glasset på skolens toaletter stopper fortsatt innsyn (PLAN 7.4). Begge modellene er importert på nytt.
- **Grange:** det døde lysrøret over vestenden lyser ikke lenger; røret over bingobordene flimrer om natta.
- **`credits.py`** oppdaterer bare sine egne avsnitt i `CREDITS.txt` (det slettet 88 linjer ved hver import); `python3 -I credits.py --check` prøver det.
- I F10 «Grange hall (M4)» (på d192) besto alle gangrutene og alle åtte gjemmestedene.
- Prøver: full gate PASS (selvtest, rx, bevis, regresjon), pakke installert. Ikke spilt av menneske.

## Installert 23. november kl. 15:58 (d192), versjon 0.9.192

- **Grange-hallen er en ekte bygning (Tom 23. nov: «Grange må få runder i Blender»):** tre Blender-runder med to kritikere hver, mot bilder av Grange-haller fra Colorado, Kansas og Idaho. Hallen er 21 × 7,8 m med hvit kledning som flasser mest på sør- og vestsiden, galvanisert blikktak med rust ved takfoten, steinmur, inngangsparti med dobbeltdør, scene, kjøkkenfløy og fire utganger. Skiltet sier CALICHE GRANGE No. 61. Gjemmestedene og rutene følger byggeregelen; TEMP-boksene er borte (`s47.place.GrangeV2`, 0 gir boksene).
- **Skolen, runde 3:** riktig mursteinsstørrelse og mer dempet rødbrun mur, stålvinduer med glassblokk, inngangsparti i art deco, bokhyller, takaggregater og ventiler, mørkere sokkel, skiftelag over vinduene. De svarte flatene og hjørnene fra før er borte. Plasseringen i koden er uendret.
- Begge modellene er egne (Blender-skript og CC0-teksturer) og importert til `Content/Free/Town`; Grange er lagt inn i `Tools/freemodels/models.json`.
- Kjent: glasset i begge byggene har fortsatt kollisjon fra importen. Rettes i neste import.
- Prøver: full gate PASS (selvtest, rx, bevis, regresjon), pakke installert. Ikke spilt av menneske.

## Installert 23. november kl. 14:33 (d191), versjon 0.9.191

- **Gjørma ved vannkaret** er nå mørk og våt i stedet for oransje (fargen settes i spillet, ingen ny import).
- **Saguaroen er tatt ut** (`s47.look.Fab1123Saguaro 0`): den vokser ikke i New Mexico. Plassene har fått den lille kaktusen, og prøven av modellnavn avviser «saguaro» som den avviser «joshua».
- **FAB B:** sementsekkene står i lyset i lageret (`s47.look.Fab1123BCementLit`), og oppslagstavla på SARO er skjult (`s47.look.Fab1123BSaroOff`), fordi veggmalingen lå foran filten og det ikke var ledig plass å flytte den til.
- **Megaplants klart (`s47.look.Megaplants 0`):** spillet finner Greasewood, Dry Common Reed og Utah Juniper når Tom har lagt dem inn med Fab-pluginen, og sprer dem først når de er slått på etter en ytelsesmåling. Oppskrift for Tom: `~/scratch-bm/fab-20261123/MEGAPLANTS_TOM.md`.
- Prøver: full gate PASS (selvtest, rx, bevis, regresjon), pakke installert. Ikke spilt av menneske.

## Installert 23. november kl. 13:49 (d190), versjon 0.9.190

- **FAB A-lista synes nå:** klippene står nærmere riksveien og er større (XL02 48–66 m, XL14 26–36 m), playaen er større, lysere og har tydelige sprekker, grusen har sterkere struktur, og kaktusene står på siden mot veien. Gjørma ved vannkaret legges også i F10-kjøringer.
- **F10 «FAB 23 Nov (M6)»:** hvert kamera står 10–25 m fra tingene, før- og etterbilde tas fra samme kamera, og loggen sier SEES IT eller MISSES. Alle sju så tingene.
- Funnet på bildene og rettes i d191: gjørma er for oransje, og den høye grenkaktusen er en saguaro, som ikke vokser i New Mexico.
- Prøver: full gate PASS (selvtest, rx, bevis, regresjon), pakke installert. Ikke spilt av menneske.

## Installert 23. november kl. 13:08 (d189), versjon 0.9.189

- **FAB-eiendelene, B-lista (`s47.look.Fab1123B`):** kontorinventar og pynt i sheriffkontoret (stol, vifte, radiokabel, lampe, filer, kart, kalender, oppslagstavle, radiator, søppelkasse, brannalarm, presenning), i Feed & Seed (radiator, stol, verktøykasse og håndverktøy, kabelrull, strømkabel, sementsekker, avis og boks, postkasse, el-skap), et el-skap ved transformatorstasjonen, et rustent hjul bak bensinstasjonen og en oppslagstavle på SARO. Ingenting står i veien for ruter eller gjemmesteder. Arkivskapene venter til Tom har prøvd gjemmestedet i arkivrommet. FAB-pumpa ligger bak en avslått bryter (`s47.look.Fab1123Pump 0`); Toms Tripo-pumpe står.
- **Kinoen og de andre ombygde husene lastes i bakgrunnen** fra kartet starter (`s47.startup.AsyncTown`), så byen venter mindre ved oppstart.
- **Oppvarming ved inngang til verden (`s47.startup.Warmup`):** de første bildene etter Ny/Fortsett skjules kort mens skyggeleggere og teksturer lastes, og loggen sier hva som tok tid.
- TODO er synket med leveringene d183–d188.
- Prøver: full gate PASS (selvtest, rx, bevis, regresjon), pakke installert. Ikke spilt av menneske.

## Installert 23. november kl. 12:17 (d188), versjon 0.9.188

- **Toms nye FAB-eiendeler, A-lista (`s47.look.Fab1123`, `-S47Fab1123Off`):** tre store klippeformasjoner ved fjellfoten (18 stykker), sprukken leire på playaen (28 fliser), grov gjørme ved vannkaret der bilen setter seg fast, grus på 33 plasser i Caliche, skiltene DANGER KEEP OUT ved SARO-porten og CAUTION HIGH VOLTAGE ved transformatorstasjonen, og kaktuser rundt klippeutspringene langs ruten (36). Alt ligger i `Content/Licensed/Fab20261123`, utenfor Git. På F10-bildene synes bare skiltene; kameraene rettes i neste levering.
- **Omrisset rundt fjerne fjell (NOEDGEHALO):** tonematerialet er bygget på nytt, så rettingen virker nå (`s47.look.NoEdgeHalo`).
- **Bensinstasjonen:** kjølig lys og butikkens gradering som i d186, nå bekreftet på bilde.
- Leveringen stoppet tre ganger etter bestått port: Blender-jobber (byggrundene og forberedelsen av FAB B-lista) startet mens pakken ble laget. Køen kjenner nå igjen Blender bak `timeout`, og Blender ble sperret under fjerde forsøk.
- Prøver: full gate PASS (selvtest, rx, bevis, regresjon), pakke installert. Ikke spilt av menneske.

## Installert 23. november kl. 11:25 (d187), versjon 0.9.187

- **Musa etter FULLSCREEN (Tom 09:20):** på Linux gir FULLSCREEN nå kantløs fullskjerm, slik at musa virker i menyer og i spillet; en lagret FULLSCREEN fra før leses riktig ved oppstart (`s47.display.LinuxExclusive 0`). Etter et bytte av skjermmodus eller når vinduet får fokus tilbake, henter spillet pekeren og klikkene tilbake. Årsaken var at motoren flyttet Slates vindusposisjon til 0,0 mens vinduet sto på høyre skjerm.
- **Introfilmen (VHS-logoen) stopper ikke lenger i 10 s (Tom 09:10):** tapen spilles videre av Unreals lastetråd mens verden bygges (`s47.startup.BumperCover`). Byggingen er like tung som før, så filmen kan rykke litt.
- **Grafikkminnet (krasjet på Ultra, Tom 09:20):** vakten leser hvor mye minne driveren faktisk gir spillet (rundt 6,2 GB av 10 på Toms kort). Et nivå som ikke får plass, kappes med en melding i stedet for å krasje. High er uendret på Toms kort; Ultra kjører som High der (`s47.display.VramGuard`). Rutinelagringer har minst 10 s mellomrom.
- **Omrisset rundt fjerne fjell (Tom 09:15):** koden er med (`s47.look.NoEdgeHalo`), men tonematerialet må bygges på nytt før den virker. Det kommer i d188.
- **SIGNAL-EXT-04, opptak som hørt (`s47.signal.KeptAsHeard`):** tilbake; prøven var gal, ikke opptaket.
- **Grange:** stedet er klart for den nye modellen (`s47.place.GrangeV2`), og boksene står til den er importert. **Story-ut skive 5:** kontorpapirene har fått en Freeform-eier. **Regissørmodus trinn 5:** spill av fra et valgt punkt, pause og tilbake.
- Prøver: full gate PASS (selvtest, rx, bevis, regresjon), pakke installert. Ikke spilt av menneske.

## Installert 23. november kl. 10:16 (d186), versjon 0.9.186

- **Toms svar 23. nov 08:00:** gamle NEW STORY-lagringer vises og åpnes som Freeform (`s47.save.NewStoryAsFreeform 1`). AnyMachine-parabolen står på, 15 m (`s47.look.AnyDish 1`, `AnyDishMetres 15`; modellen importert). De døde etterbehandlingsvolumene lever: forplassen ved bensinstasjonen, kinoen, fôrbutikken og sheriffkontoret (`s47.look.PPForecourt`, `PPCinema`, `PPFeed`, `PPSheriff`), med stjernehimmelen urørt og forplassens gradering overlatt til butikkens inne i butikken.
- **Bensinstasjonens butikk (GAS-STATION-LIFT-02, `s47.look.GasCool`):** kjølige hvite rør, og butikkens gradering tegnes nå. Den hadde aldri virket i UE 5.8, fordi boksen manglet en fysisk kropp.
- **Story-koden videre ut (STORY-OUT 14–21):** selvtesten sier hvilken økt den spilte og kan kjøres i Freeform. ENV-kontraktene som aldri kjørte, Story-knappene på utviklerskjermen og det tomme anomaly-feltet i lagringer er fjernet.
- **Romvesenene:** én profiltabell for alle figurene (`s47.alien.Profiles`) og én felles sansing (`s47.alien.SharedSense`), med dagens tall.
- **Mottakeren (SIGNAL-EXT-03/05, `s47.signal.Instrument`):** frekvens, båndbredde og forsterkning høres; lyd og visning bygger på samme pulser.
- **Ekte hunder (`s47.audio.DogReal 1`):** elleve CC0-klipp i stedet for de syntetiske.
- **Regissørmodus trinn 3–4:** bilde der du står (også inne og i rom 6), og trinn 4. **Notatboka:** blyantikoner (`s47.notebook.PencilIcons`). Garasjeportens rulledel venter på modellen.
- SIGNAL-EXT-04 (opptak som hørt) ble tatt ut etter at selvtesten feilet; prøven var gal, og den kommer i d187.
- Prøver: full gate PASS (selvtest, rx, bevis, regresjon), pakke installert. Ikke spilt av menneske.

## Installert 23. november kl. 08:50 (d185), versjon 0.9.185

Inneholder det som var samlet som d185 og d186; første forsøk stoppet i porten (en plassering av rulleporten før modellen var importert, og så en kompilering stoppet av en av Claudes egne vakter).

- **Story-koden ut (STORY-OUT 1–13):** kapittelverten og kapittelkortet, kapittelnumrene, Story-prøver som ikke lenger kunne kjøre, Evening-prøvene, Observing-verten og skrekkscenene SC01–SC03 er fjernet (rundt 11 000 linjer). SARO-rommets dører, radio, veggklokke, kart, Dales kort, Halley-plakaten, jakka, kruset og kaffekanna har fått en Freeform-eier (`FS47SaroRoomThings`) og oppfører seg som før. Veggklokka sier bare klokkeslettet i Freeform (`s47.saro.WallClockStoryLine 0`). Pausens LOAD viser ikke lenger gamle Story-lagringer (`s47.save.PauseListsStory 0`).
- **Én beslutningseier per figur (ALIEN-AI):** den høye (`s47.alien.TallOwner`), den bleke (`s47.alien.PaleOwner`) og de små bestemmer ut fra det de vet om spilleren (sett, lampe holdt på dem), ikke spillerens sanne posisjon. INVASION er unntaket.
- **Felles signalgrunnlag (SIGNAL-EXT-02, `s47.signal.SharedBasis`):** hver kilde har sin egen pulsrytme, klang og avvik, felles for lytting, graf og opptak; dårlig mottak skjuler mønsteret.
- **Lys utenfra v3 (T16-14):** kaldere stråler ved kinoen, og gårdshusets nye vinduer slipper lyset inn igjen.
- **Notatboka runde 2 (`s47.notebook.Vignette` m.fl.):** mørke sidekanter og to andre forslag fra kritikken.
- Rekvisittakse for telefoner og lamper, plakater (LISTEN og 1984-flyer), død kode fjernet (13 funksjoner, én uregistrert prøve), garasjeportens rulledel klar til modellen importeres.
- Prøver før gate: selvtest OK (7586 sjekker), romvesener i spill 4/4, skolegården 19/19, gamle lagringer 4/4, redningsreisen 83/83. Full gate PASS, pakke installert. Ikke spilt av menneske.

## Installert 23. november kl. 06:57 (d184), versjon 0.9.184

- **VHS-lagringene (SAVE-VHS-POLISH, `s47.ui.SaveVhsPolish`):** kassettene står i en mørk trehylle med riflede rygger og hvit etikett skrevet med tusj (natt, sted, klokke), og valgt kassett glir ut. AUTO har et rødt klistremerke, og en grønn VCR-visning viser PLAY, REC eller STOP med teller. Omslaget er en notatbokside med blå penn. En ødelagt kassett har tape som henger ut, rødt kryss, snø og TRACKING LOST. Lagringsformatet er uendret.
- **Tapt tid i byen (FF-FARM-MISSING-TIME-01):** etter en bortføring i Caliche kan du våkne i et rom i byen, du hører at du kommer til deg selv, og den tapte tiden blir lengre uke for uke. F10 «Taken: waking in town».
- **Bensinstasjonen (GAS-STATION-LIFT-01):** butikken er mørkere fordi lysene inne er skrudd ned. Kameraets eksponering er uendret, og rørene er hvite i stedet for oransje. F10 «Gas station shop (M6)» tar bildene i Toms to utsnitt.
- **Veikant 2 (`s47.look.RoadEdge2`):** sandtunger inn over asfalten, ingen skulderstripe, dekkspor.
- Prøver før gate: selvtest 0 feil, romvesener i spill 4/4, redningsreisen 83/83. Full gate PASS, pakke installert. Ikke spilt av menneske.

## Installert 23. november kl. 06:06 (d183), versjon 0.9.183

- **Caliche om natta (NPC-DAY, TOWN-USE):** Earl står i døra på bensinstasjonen til ut på natta (`s47.town.EarlNightLine`), visesheriffen kjører en kveldsrunde, og den som blir tatt i byen, blir tatt etter planen og ikke tilfeldig (`TakenByPlan`).
- **Kirkegården bak kirken (CHURCH-CEMETERY, `s47.place.CemeteryV2`):** adobemur med jernbue og navneskilt, smijernsport som åpnes og lukkes med E, piggtrådgjerde med tre lave steder å komme over, en kvikksølvlampe som summer og slukner når noe er nær, plastblomster og et falmet flagg. F10 «Cemetery (M4)».
- **Lys utenfra og dis på SARO (T16-13, T16-14):** dis i rommene når lampene står på, og det massive lyset utenfor kaster stråler inn gjennom vinduene.
- **Luskingen (ROSWELL-SNEAK):** en redd liten figur går lavere og kortere, holder hendene inn mot magen, rykker til ved lyd og lys og kan fryse helt; løkkene i klippene er sydd sammen så skrittet ikke hakker (`s47.alien.SneakFear`, `ClipLoopFix`).
- **Rom og rekvisitter:** plakater og pynt i flere rom (ROOM-DECOR), 38 gjenbrukte rekvisitter plassert (PROPS-REUSE), utstyrsmodellene (lykt, kopp, sigarettsett, lyskaster) importert.
- **Skråninger:** bilen graver seg ned i bratt løst terreng, og til fots går det seinere og du kan skli (`s47.walk.SlopeFeel`). Skriptet for bakkematerialet ved gården er rettet (kompilerer), men materialet er ikke lagt inn igjen ennå.
- Første bygg krasjet i selvtesten: en header ble flettet inn mens et bygg kompilerte, og én fil ble bygget med gammel størrelse på en struktur. Rent bygg rettet det; ingen kodefeil. Kirkegårdens skiltprøve rettet.
- Prøver før gate: på det rene bygget selvtest 0 feil og redningsreisen 83/83; «Natt én» 163/163, romvesener i spill 4/4 og skolegården 20/20 kjørte på det første bygget. Full gate PASS, pakke installert. Ikke spilt av menneske.

## Installert 23. november kl. 03:22 (d182), versjon 0.9.182

- **Romvesen fast i døra (PLAY-31-19):** en dør som lukkes eller åpnes over en liten figur gjorde stedet den sto på ugyldig, og den kom seg aldri løs. Nå rykker den ut av døråpningen, krøker seg redd et øyeblikk og går videre; blokkert i en åpning snur den (`s47.alien.DoorUnstick`). SARO-veggene som forsvant før hvile (WORLD-04) var trolig rettet 1. nov; ny logging peker ut syndebukken om det skjer igjen.
- **Skolegården:** prøven består for første gang siden 21. nov (20/20).
- **Station01 (WORLD-01, SURVEY-01):** bakken er hel rundt stasjonen, og ruten virker i Freeform.
- **Utstyrsmodellene** (lykt, kopp, sigarettsett, lyskaster) er koblet inn i koden; modellene importeres til d183. Parabolen består QA.
- **Økonomi:** kusporenes avstøpning tjente $10 utenfor taket hver natt uten risiko; en kontrollavstøpning gir ikke lenger «arbeid tett på» (`s47.econ.ControlCloseWork 0`).
- Prøver før gate: selvtest 0 feil, romvesener i spill 4/4, gipsavstøpning 11/11, gamle lagringer 4/4, skolegården 20/20, feltjakten 4/4. Full gate PASS, pakke installert. Ikke spilt av menneske.

## Installert 23. november kl. 02:18 (d181), versjon 0.9.181

- **Spenningskurven (Toms beslutning 22. nov):** uke 1 får to tegn hver natt på SARO også i det tomme tidsrommet 00:00–02:00, lys over parabolene og figuren ved antennene oftere; på morgenen dag 8, 15 og 22 kommer et telex fra Ward. Bortføring ute først fra natt 8, under tak og på SARO først fra natt 15; en nektet bortføring ender i lettelse. Figuren i skjermkanten oftere for hver uke (`s47.loop.WeekCurve`, `WeekCurveGates`, `WeekCurveScreen`, alle på).
- **Fotoløkka:** +$10 for sammenheng (motiv og kjent landemerke, én gang per natteark), betaling ved henting, smalere peiling etter to bomturer, og en harmløs hendelse å kjøre ut til (`s47.photo.*`).
- **Rom 6** på motellet åpner etter uke 3 med en nøkkel fra Caliche; Reyes' rom med sporene hans, bare hint (`s47.motel.Room6`).
- **Skrekkidé 11 og 10:** på SARO er noe flyttet når du kommer tilbake (stol, skuff, svake fotspor), aldri mens du ser; etter en bortføring kan én ekstra, utydelig ramme komme ut av fremkallingstanken, eller et glimt i søvnen (`s47.horror.Moved`, `Glimpse`).
- **Notatboka:** NOW har ett stort «gjør dette», og boka blir mer urolig utover uka (kafferinger, skjelven skrift) (`s47.notebook.DoThis`, `Unease`).
- **Lyd:** klør på tak og blikk, dobbelt hjerteslag og død CB i scenario L, M og N (Toms ja 22. nov).
- **Fjell og bakke med egne eiendeler:** FAB-steiner og palett ved fjellfoten. Bakkematerialet ved gården kompilerte ikke og er tatt ut til skriptet er rettet.
- Parabolen (AnyMachine) er bygget men står av til Tom avgjør størrelsen; Jeep 2 runde 15 er importert.
- Prøver før gate: selvtest 0 feil, «Natt én» 163/163, feltjakten, stillhet inne 54/54, gården 28/28, vannkaret 22/22. Prøven av romvesener i spill og gipsavstøpningen rettet til d182. Full gate PASS. Leveringen stoppet to ganger (et bakkemateriale som ikke kompilerte; for lite disk etter det) og ble kjørt på nytt. Ikke spilt av menneske.

## Installert 22. november kl. 23:30 (d180), versjon 0.9.180

- **Toms svar 22. nov kl. 20:50:** Serling-fortelleren og stemmene stack, stanton og ensemble (kloner av virkelige personer) er fjernet, både filer og kodestier; replikkene står som tekst. `radiocast` beholdes (CC0-donorer og egne stemmer). Golferens navn er byttet med «a veteran of forty-six» i radio, avis og dinerens radio. «Still there? Over.» er strøket. Skjulet i arkivrommet står i nisjen bak kartoteket (`s47.hide.RecordsNook`), ingen ny dør. Den tvungne forsvinningen dag 15–20 er av (`s47.late.ForcedPost 0`). Stillhetsregelen er navngitt unntak fra sansereglene.
- **Ekte 1986 i nyhetene** (`s47.news.Real1986`): 1420 AM leser en kort bulletin kl. 22 og 24 (Tsjernobyl, Libya, Halley, Hands Across America eller bensinpris, pluss vær); avisen følger samme bryter. Ingen ekte personer.
- **Sølvmannen og Den som lyser bruker sine egne rigger og klipp** (`s47.alien.RigNordicCosmic`); varden (E) 48/48, lysene som teller (H) 34/34.
- **Den blakke reisen** som egen prøve (`-S47FreeformTest -S47BrokeJourneyTest`, 48/48): fra $0 og bil i gjørma til reparert array innen ett døgn.
- **UFO-lysene 2 ganger større** i stedet for 4 (`s47.ufo.SeenScale 2`; Tom 9. nov «litt større»).
- Møll som synes (`s47.look.MothsSeen`), M1-tellingen teller merket uro, verktøyet for 30-natters bevis (`Tools/proof30`), Jeep 2 runde 15 i kode (lysblink på F, `s47.truck.Blink`; modellen importeres med d181), verktøy for kokelista.
- Prøver før gate: selvtest 0 feil, «Natt én» 163/163, Haulroad 28/28. Full gate PASS, pakke installert. Ikke spilt av menneske.

## Installert 22. november kl. 21:53 (d179), versjon 0.9.179

- **«Natt én er én linje» står nå på** (`s47.loop.FirstHour 1`): prøven består både for den som drar ut (163/163, alle 59 hendelser) og den som blir hjemme (131/131). Dales kveldsmelding på walkien kl. 23:55 fyller den tomme strekningen.
- **J–N lever:** pust, svai, dreining mot det de ser på, Flatwoods svever, Kelly bytter vindu i kutt, Petare glir i løpet (`s47.scen.Life`). Alle fem scenarioprøvene består (J 35, K 30, L 24, M 28, N 28).
- **Caliche om kvelden** (`s47.town.WalkHome`, `HomeLife`): folk går hjem i skumringen, vinduene tennes etter at de er inne, TV-lys, klessnor, hund som bare bjeffer om dagen, lysene slukkes ett og ett, én nattugle.
- **Liv i verden** (`s47.world.Life`, `s47.town.Humour`): bilene står der eierne er, harer i skumringen, fugler på ledningen, flaggermus ved lysene, prærieulvøyne i lyset; fem humorhendelser i byen om dagen.
- **Kuspor til gipsavstøpning og røykepausen med glød** (`s47.cast.CowTracks`, `s47.pause.Smoke`).
- **TV:** UNARIUS er standard som Tom bestemte; den oppdiktede kultsendingen ligger bak `s47.tv.Programme cult`.
- **Skolegården:** krittet, lampa og klokka sto 2,8 m nede i betongen under plassen; de står nå på dekket (`s47.scen.SchoolYardOnFloor`), og krittet blir funnet. Ett senere steg i skolegårdsprøven er fortsatt rødt.
- Prøver før gate: selvtest 0 feil, redningsreisen 83/83. Full gate PASS, pakke installert. Ikke spilt av menneske.

## Installert 22. november kl. 20:14 (d178), versjon 0.9.178

- **Økonomi (ECON-FOLLOW, Toms ja 21. nov):** vinsj ($95 fra uke 3; løs på 6 min, men lyden bærer), arbeidslys på veltebøylen ($35, L i førerhuset, gjør deg synlig), og 20 minutter ved pulten per kort (`s47.econ.FollowWinch`, `FollowWorkLights`, `FollowCardTime`). Gjørme ved vannkaret og trauet.
- **UFO-lysene 3–5 ganger større med langsomt fargeflimmer** (`s47.ufo.Seen`), øyeglimt på Pale One og Den høye. Stjernehimmelen uendret.
- **Bevismappene trinn 2–3** (koden fra 14. nov) med Wards poeng av; selvtester.
- **Fiende-AI-en: observasjonskontrakten** (`s47.alien.Contract`): Roswell og feltjakten handler bare på det de ser, hører eller får høre, aldri på spillerens sanne plass. INVASION er eneste navngitte unntak. Risikoprøvene er 44.
- **SARO:** lyskastere med bevegelsessensor og alarmhorn (kjøpet til $60 utvidet; lys trekker oppmerksomhet fra uke 2), feltsenga og motellrommet som merkbare hvileplasser.
- **Codex-kunst:** krittegninger i skolegården, klo- og hovspor, opplyste vinduer i trailerparken og Caliche, fototeksturer på låve, trafo og motellbasseng (`Content/CodexArt`, `Content/PhotoTex2`).
- Lane D1: trafostolpen står på vist bakke, J–N holder seg unna Saucer Rock og Esperanza.
- Prøver før gate: feltjakten 4/4, fôrlageret 19/19, J 35/35; skolegården og redningsreisen rettet til d179. Full gate PASS. Leveringen stoppet to ganger (et bygg i køen startet mellom gate og pakking; mappenavnet `CodexArt/Windows` er sperret ved pakking og er nå tillatt i `DefaultGame.ini`) og ble kjørt på nytt. Ikke spilt av menneske.

## Installert 22. november kl. 18:21 (d177), versjon 0.9.177

- **Trailerparken med Codex' teksturer** (`s47.town.TrailerTextures`): kledning i seks falmede farger, trim, dører, sokkel, takbelegg, klinket tank og rustent tårnstål, betong og caliche-grus (32 teksturer, 15 materialer). Lit-masteren har ingen AO-inngang, så AO er bakt inn i grunnfargen før import (`bake_ao.py`).
- **Romvesenscenariene J–N fra uke 2** (`s47.scen.EarlyJN`, Toms valg 22. nov): J og M 2–3 netter i uke 2, K i uke 3, L og N i uke 4, pluss de sene vinduene etter natt 30 som før. Ny felles regel (`S47EarlyJN`) holder dem unna hverandre og unna A–I samme natt og sted (350 m). Ingen tar spilleren før natt 22.
- **Månedsprøven** går nå gjennom ROUTING 7, rulleteksten, Skip og Continue-siden (LOOP-R12A); INVASION-låsen har egne selvtester. Ikke kjørt som nattjobb ennå.
- **Natt én** står fortsatt av (`s47.loop.FirstHour 0`); prøven feilet på fire punkter, rettinger ligger på grenen `claude/firsthour-fix2-20261122` til neste bygg.
- Prøver før gate: selvtest 0 feil, Haulroad (N) 27/27, Alderete 54/54. Full gate PASS. Levering stoppet først på frysen fordi `Content/TrailerPark` ikke var i Git; mappa er sjekket inn (LFS) og leveringen kjørt på nytt. Ikke spilt av menneske.

## Installert 22. november kl. 17:01 (d176), versjon 0.9.176

- «Natt én er én linje» (`s47.loop.FirstHour`, Toms valg 22. nov) er bygget, men står AV som standard. Egenprøven viste at utbruddet kl. 22 ble holdt av kulebesøket i skumringen. Det er rettet på grenen og kommer i d177, slått på når prøven består.
- Scenario N: går spilleren mot skikkelsene, løper alle. Bare en som har kommet bort av seg selv, kan man prøve å ta.
- Full gate PASS, pakke installert. Ikke spilt av menneske.

## Installert 22. november kl. 15:44 (d175), versjon 0.9.175

- To spillfeil som gjorde funn umulige, er rettet:
  - Siktlinjer stopper ikke lenger i deler av et område som ikke vises. Den gamle Roswell-veiens skjulte bakke blokkerte sikten ved vanntråget omtrent 1 m over bakken. Skjulte vegger og bokser i området spilleren står i, blokkerer som før.
  - Falske alarmer («bare en jakthare») venter mens et scenariomøte pågår. Før startet de en hvilepause på 90 s som varte lenger enn møtet, så skikkelsene på veiskulderen (N) aldri kom til.
- Scenario K består nå hele prøven (27 PASS). Forhåndssjekk: selvtest 0 feil, L 21 PASS.
- Full gate PASS, pakke installert. Ikke spilt av menneske.

## Installert 22. november kl. 14:46 (d174), versjon 0.9.174

- Arcadekabinettet våkner (`s47.town.ArcadeWakes`):
  - Dineren er åpen hele natta, så kabinettet står uten strøm fra kl. 01.
  - Én natt i uka fra natt 3, mellom 01:00 og 03:15, slår det seg på av seg selv med en melodi og en radarskjerm. Viseren peker mot peilingen spilleren jakter på, og tikkene følger signalets rytme.
  - Bruk gir en rekordliste med spillerens egne initialer øverst.
  - Følger: notat, Dales kommentar neste kveld og en klage på morgenarket.
  - Melodien er laget i kode og ventet på Toms lytting (WAV sendt 22. nov).
- Egne bevismapper for J–N (visir, klør, beleiring, rød dis, transportvei). Fotoet av hver Tripo-figur gjelder nå sin egen skapning.
- Ward leser ukens beste fremkalte bilde i ukesvaret (`s47.photo.WardReads`, Toms beslutning 22. nov). Et godt bilde gir litt tillit. Uten bilde peker hun mot fotolabben.
- VHS-menyen pusset: kassettrygger med vindu, ravfarget linje for kassetten i spilleren, blå VCR-skjerm med PLAY, og siste kassett med synopsis under «Continue».
- J–N:
  - Figuren ved Baca har egne teksturer og lys.
  - Stripen på åsen er svidd jord og strå.
  - Saltsteinen ved karet er gårdens modell.
  - J venter på shaderne før bildene.
  - K og N fikk spillfeilrettinger: mudderet i skråning, og panserets sikt forbi bilens skjulte boks.
- Forhåndssjekk i worktree: selvtest 0 feil, J 32 PASS. Full gate PASS, pakke installert. Ikke spilt av menneske.

## Installert 22. november kl. 13:54 (d173), versjon 0.9.173

- Fem nye romvesenscenarier fra natt 31 (J–N i [ALIEN_SCENARIOS](../Design/Freeform/ALIEN_SCENARIOS_20261121.md#4-de-fem-figurene-fra-tripo-scenarier-etter-måned-1)), skrevet av Opus, hver med egen cvar og egen prøve. Farereglene gjelder som før: bortføring bare gjennom den felles porten.
  - J, linja som aldri ble lagt (`s47.scen.Grade`): et mørkt objekt på den gamle graden med en kort figur ved siden av. Går spilleren for nær, holdes beina i 6–8 s, varslet 1,5 s før. Etterpå ligger fire hull med svidd grus der, og geigertelleren slår ut. Prøven: 30 PASS.
  - K, pumpa ved karet (`s47.scen.Pump`): prøven består til trinn 14. Trinn 15 (sporene i gjørma om dagen) er rettet i d174.
  - L, beleiringen ved Baca (`s47.scen.Siege`): 21 PASS.
  - M, det røde lyset på åsen (`s47.scen.RedHill`): 22 PASS.
  - N, veien for lastebilene (`s47.scen.Haulroad`): prøven består til trinn 4. Sporene på panseret er rettet i d174; to spillfeil hindret at spilleren kunne finne dem.
  - De to nye fangerne (J og M) er slått sammen i den felles fanger-lista.
- Liv i trailerparken (`s47.town.TrailerLife`): TV-flimmer i tre vinduer og en leselampe i ett. En gammel countrysang spiller lavt fra én trailer og tier når noe skal skje. En hund bjeffer ved hundehuset.
- Verandagloriene står ute foran endeveggen, ikke inni den, og gloriene er sterkere som standard.
- Første gateforsøk stoppet på en selvtestkontroll i J (et tidssteg). Rettet. Full gate PASS, pakke installert. Ikke spilt av menneske.

## Installert 22. november kl. 12:07 (d172), versjon 0.9.172

- Trailerparken om natta (`s47.town.TrailerHalos`):
  - Myke, varme glorier sitter i lufta ved hvert verandalys, ved tårnets lampe og langs lyslenkene. De er laget med gatelysenes velprøvde lysflekk (M_WebGlow).
  - Svak, varm dis ligger nede ved bakken i hver lyspøl.
  - Gloriene kom til fordi dislommen var for svak i det mørke tunet; på bildene syntes den ikke engang på 6×.
  - Styrken kan justeres uten nytt bygg: `s47.town.TrailerHaloGain` og `s47.town.TrailerMistGain`.
- Maskinbevis på d171: byen fikk 27 merkede hendelser mot 23 på d166. Starter som aldri ble hørt sank fra 31 til 17, og ingen netter var uten noe merket i gata. Veien har nå bare natt 1 uten noe i tellingen, men der slår radioen seg på kl. 23:42, så spilleren hører noe.
- Full gate PASS, pakke installert. Ikke spilt av menneske.

## Installert 22. november kl. 11:05 (d171), versjon 0.9.171

- VHS-lagremeny (`s47.ui.SaveVhs`, Tom 22. nov: «implementere det!»):
  - Hver lagring er en kassett i en hylle, med håndskrevet etikett (natt, sted, klokke) og AUTO-merke for autolagring. Den valgte kassetten glir ut.
  - Til høyre vises bildet på en CRT med PLAY ▶ og båndteller, og sporingsstøy når du bytter kassett.
  - Under står en synopsis på omslaget, laget når spillet lagrer: natt, sted, siste merkede hendelse, åpen sak og Dales siste ønske. Eldre lagringer får en linje fra kapittel og dato.
  - Handlingene heter Play, Record over, Erase og Eject. En ødelagt lagring vises som oppspist bånd.
  - Gamle lagringer leses som før, og det nye feltet er valgfritt. Eksempelkassetter (`-S47SaveMenuSample`) finnes bare i prøvekjøringer og kan ikke røre disken.
- F10 «Town (M4)»: nattbilder av trailerparken og arcadekabinettet.
- Full gate PASS, pakke installert. Ikke spilt av menneske.

## Installert 22. november kl. 10:30 (d170), versjon 0.9.170

- Trailerparken bebodd (Tom: «må se ut som godt levd … litt søppel, litt rot»), alt med cvar tilbake:
  - Hver bolig har trinn under dørene, kjøleaggregat på taket og et sokkelbånd (`s47.town.TrailerSpread`).
  - Rundt boligene står 76 ting fra eksisterende modeller og kode (`s47.town.TrailerLived`): søppelspann, brennetønner, klessnorer, hundehus, propan, dekk, kasser, papp, flasker, campingstoler, kjølebag, barnesykkel og to C-båndparaboler.
  - Tre lyslenker henger mellom boligene og til en stolpe, og lyser kl. 19–01 (`s47.town.TrailerLights`).
  - En lav nattdis ligger over tunet og gløder rundt lysene (`s47.town.TrailerHaze`). Stjernehimmelen er urørt, og de andre dislommene står fortsatt av.
- Arcadekabinett på Mesa Diners østre gangvei, vendt mot trailerparken (`s47.town.DinerArcade`), et nikk til en kjent film fra 1984. Spillet på skjermen er originalt, bygget i kode med egne demorammer og uten tekst eller logo fra filmen. Om natta gir det et svakt blått lys på bakken. Bruk gir en tanke og et myntklikk.
- Lastebilen (`s47.m1.TruckNear`): står spilleren innen 2,6 m fra den parkerte bilen og ser mot den, vises «Get in / SARO service work», selv om blikkstrålen bommer på den usynlige boksen. To kritikere fant ingen ledetekst ved førerdøra.
- Full gate PASS, pakke installert. Ikke spilt av menneske. Nattbilder av trailerparken og kabinettet kommer etter d171.

## Installert 22. november kl. 08:58 (d169), versjon 0.9.169

- Trailerparken (`s47.town.TrailerSpread`, Tom 22. nov: «spre dem litt så det ikke ser så maskinelt ut»): de åtte Tripo-trailerne står med ulik avstand, ulikt tilbaketrekk fra veien (5,8–8,4 m) og litt dreid (−4 til +5°). Hver har sin falmede farge (turkis, krem, gul, hvit, laks, lyseblå, brun, lysegrønn). Bilene står på skrå, og vanntårnet er flyttet ut av veiens akse, med tanken brunlig av rust og beina rustbrune. Kollisjonen følger dreiningen (striper på 0,25 m). Fargene kommer fra fotomålet Codex laget i samme utsnitt. Konsept og teksturer er bestilt hos Codex ([bestilling](../Design/World/TrailerPark/BESTILLING_CODEX_20261122.md)).
- Fjernt tegn F (`s47.m1.ShadeSeen`): den høye skyggen ved tanken står foran et mykt kaldt baklys og har sterkere kantlys.
- Rom 6 sett fra veien (`s47.m1.Room6Seen`): det tente vinduet er en blå glødeplate som vokser med avstanden og blinker som en skjerm, og telles som sett bare innenfor 700 m.
- Første gateforsøk stoppet på selvtesten (bilenes kollisjonsstriper sto 1,22 m utenfor). Rettet. Full gate PASS, pakke installert. Ikke spilt av menneske.

## Installert 22. november kl. 07:33 (d168), versjon 0.9.168

- Bilen (`s47.m1.RadioWakes`): sitter spilleren i bilen med radioen av, kan uroen der radioen finner en gammel sang slå på radioen av seg selv. Skalaen lyser, sangen spiller i seks sekunder, og radioen slår seg av igjen etter 7 s. På d166 hadde veien i parkert bil to døde netter, fordi den eneste lille tingen førersetet hadde, krevde at radioen sto på.
- Full gate PASS, pakke installert. Ikke spilt av menneske. Lyden er ikke ny (radiosprak og sang fra før).

## Installert 22. november kl. 07:04 (d167), versjon 0.9.167

M1-rettinger etter maskinbeviset på d166. Beviset var 8 naturlige netter fra hvert av tre ståsteder i det installerte bygget. Merkede hendelser: SARO-runden 33, ingen døde netter; byen 23, ingen døde netter; veien i parkert bil 10, med natt 1 og 5 døde. Hver retting har en cvar med 1 som standard; 0 gir det gamle.
- Lydsteder (`s47.m1.HeardBand`): vindmølla, husken, gruva og verkstedporten starter bare der lyden regnes som hørt, innenfor halve rekkevidden. På d166 startet husken tolv ganger 120–240 m unna uten å bli hørt, og startet på nytt hver gang.
- Tomme strekk (`s47.m1.LullHeard`): fyllet prøver først det som høres der spilleren er, så uro, og til slutt det som bare kan sees. På d166 ble ei kubjelle 228 m unna valgt, og ingen hørte den.
- Ombytting (`s47.m1.RedrawSite`): en hendelse som mangler sitt eget sted (tomt hus, telefon i tom bygning, grunn, dør) trekkes på nytt, og trekkes ikke tilbake samme natt. På d166 sto «lys i tomt hus» planlagt i gata i tre netter.
- Byens glød (`s47.m1.SoftGlow`): myk ravfarget kuppel i horisonten i stedet for en skarp skive. Fjernt skilt F (`s47.m1.FarShade`): sterkere kald glans, men fortsatt ikke synlig på 140 m på bildene.
- Prøvekjøringer med `-unattended` pauser ikke lenger når vinduet mister fokus. By og vei sto 80 minutter på pausemenyen i første bevisforsøk.
- Prøveoppsett: M1-bildeprøven når veien og består; fôrlagerprøven består; skolegårdsprøven er fortsatt rød (krittet finnes ikke).
- Full gate PASS (selvtest, rx, bevis, regresjon), pakke installert. Ikke spilt av menneske.

## Installert 22. november kl. 03:12 (d166), versjon 0.9.166

M1-rettinger etter kritikerprøven på d165 (natt 1–2: natt 1 uten startede hendelser, kontrollrommet tomt i timevis, kuleforvarsel uten besøk, tekst før lyd, strømbrudd som bare tekst, ingen «bruk» ved førerdøra). Hver retting har en cvar med 1 som standard; 0 gir det gamle.
- Hendelser der spilleren er (`s47.m1.WhereIAm`): en hendelse som avvises for stedet trekkes på nytt blant dem som passer der spilleren står (høyst 3 per natt). Kontrollrommet teller som utsyn mot parabolene, og en skikkelse på høyden legges i vindusutsynet.
- Scenario A (`s47.m1.OrbsNight`): et forvarsel gir kulebesøk samme kveld (19:00–21:30) når spilleren er på SARO, også ute i tunet. Kulene i skumringen natt 1 er beholdt som første tegn.
- Følger (`s47.m1.Follow`): tanke og notat kommer noen sekunder etter lyden og bare hvis spilleren kunne merke den. Tankene passer nå til lyden, uten sporlinjer. Skriverlinja havner på morgenarket, telefonringen nevnes i Dales neste samtale, og antennekniret vises på PC-linja.
- Tomme strekk (`s47.m1.Lull`): har spilleren ikke merket noe på 75 spillminutter, kommer én liten hendelse eller uro som passer der hen er (høyst 2 per natt, fra natt 2).
- Strømbrudd (`s47.m1.PowerFelt`): lyset sakker i to trinn, summingen på SARO dør, releet i racket klakker, og teksten kommer 1,5 s etter. Når spilleren ikke er på SARO, går strømmen rett.
- Bilen: førerdøra og bilene fanges av den samme bredere sikteballen som dørene.
- Fôrlageret (G): midten av butikken finnes også når møbler sperrer den, og besøket venter på sin time i stedet for å forkaste natta. Fjerne tegn E og F er flyttet nærmere (90 og 140 m).
- Full gate PASS (selvtest, rx, bevis, regresjon), pakke installert. Første gateforsøk stoppet på regresjonstrinn 90, fordi sakkingen forsinket kuttet. Det er rettet. Prøvene for fôrlager, skolegård og M1-bilder er fortsatt røde som prøveoppsett. Ikke spilt av menneske.

## Installert 21. november kl. 23:54 (d165), versjon 0.9.165

- Scenario D, Skolegården (`s47.scen.SchoolYard`): krittegninger, husken som svinger selv, skoleklokka, 2–4 små i lyset fra gårdslampa; netter i uke 2 trukket av frøet sammen med Den lave.
- Økonomi (Tom 21. nov, «kjør på»): kortsats $4 i stedet for $8, stigende stasjonsdrift $25 → $70 per uke som egen linje på ukearket og midtukearket, med totalsum (`s47.econ.Tune21`).
- Rytmeradene for M1 (by, vei, humor, antennelys) styres nå av `s47.m1.Reach`/`s47.scen.SchoolYard` i koden i stedet for i dataene.
- Rettinger fra forhåndsgjennomgangen. Full gate PASS. Ikke spilt av menneske.

## Installert 21. november kl. 23:09 (d164), versjon 0.9.164

- Codex' saksløkke (GAMEPLAY-LOOP-01) gjort ferdig: feltloggerens sammenligning er et spor i OUT ON THE LAND, ikke en kontroll; sak 2 «Disagreeing records» åpner fra et avvikende pulsarkort fra dag 2. Feltloggerprøven og en ukes naturlig kjøring besto.
- Scenario I, Skyggemannen på Plaza (`s47.scen.ShadowMan`), og G, Pale One oppreist i fôrlageret som oppdrag (`s47.scen.FeedStore`).
- M1: tips over CB/walkie om hendelser spilleren ikke ser, spor etter små lyder på SARO, by og vei senere på natta, humor og radioinnringer gir funn, rom 6 sett fra veien, byens lys som slukner sett fra SARO (`s47.m1.Reach`); fjerne tegn fra SARO for C, E, F og G (`s47.m1.FarSigns`); nye ståsteder `town` og `road` for naturlig kjøring.
- Kalibreringskrysset går videre på automatisk skann etter 15 s uten klikk; i 30-netters naturlig kjøring tjente 23 av 30 netter penger, ingen døde netter.
- 24 feil funnet og bekreftet ved forhåndsgjennomgang (84 agenter) før bygg. Full gate PASS: selvtest 7169, regresjon, mottaker og bevis. Ikke spilt av menneske.

## Installert 21. november kl. 13:00 (d163), versjon 0.9.163

- Utstyrssakene skriver konklusjonssvaret på telexen. Spilleren kan rive det av og finne det igjen i notatboka og OPS-skuffen. Saksbrettet har sidevalg for de åpne og avsluttede sakene.
- I Arroyo blir det igjen tre grupper klospor på bakken. Prøven i den vestre ravinen lot spilleren løpe ut etter at stillhetsregelen brøt, hente sporet og få 25 dollar for en komplett rapport. 19 kontroller besto. Flukt opp på høyere terreng står fortsatt åpen.
- Kortspilleren kjørte første natt fra kontrollrommet med akselerert klokke. Første båndavvik, to kontroller, resultatsedler, konklusjon, feltlogger og svar fra telexen fungerte. Kjøringen ble avsluttet etter natt 1 for å prioritere pakking.
- Ward-prøven brukte tidshopp, forberedte arbeidskort og feltbevis. Brevet, «KEPT OPEN» og arrayfinalen dag 30 besto 17 kontroller. M7 står åpen for sammenhengende gjennomspilling. Sak 2 og feltloggeren i bruk har fortsatt prioritet.
- Kode fra `8705a79ee`. Alle 7107 selvtester, innholdskontrollen og Vulkan-røyktesten besto på kandidaten og installasjonen. Installatøren bekreftet 269 uendrede Saved-filer.

## Installert 21. november kl. 09:32 (d162), versjon 0.9.162

- Freeform har Arroyoen under gruva med Den lave, Vannkaret med Den høye, og Lys som teller med lyssvar og den utsatte natta. Vannkaret kan vente på ledig hendelsesplass etter varslet. Den lave gir spilleren tid til å prøve stillhetsregelen før den stopper og vender seg.
- Antennelysene, Ferista og Varden fikk en gjennomgang av scenenes synlighet og testoppsett. Pakken inneholder de fem Tripo-figurene som statiske glimt og har dem samlet i utviklermenyen.
- Bygget og alle 7105 selvtestene besto. Røyktesten besto både på kandidaten og etter installasjon. Egne Unreal-prøver besto for Lys som teller og den utsatte natta (29), Vannkaret (15) og Arroyoen (12, utfallet der spilleren blir stående). De tre eldre scenarioprøvene fra Claudes synlighetspass besto. Flukt opp i terrenget og ettersporet i arroyoen, samt full opptaksrunde og fysiske pilotlamper i antennescenarioet, gjenstår å prøve. Dette er automatiserte prøver.
- Installert fra `429544765` på `claude/freeform-20261112`. Installatøren sammenlignet 269 Saved-filer før og etter.

## Installert 19. november og natt til 20. november (d139–d161): versjon 0.9.161 på `claude/freeform-20261112`

Tom 19. nov kl. 07:50: «Start todo og fikse dette», deretter spørsmålene om bildekaler, neon, FAB-asfalt, varmedis, skumring og de gamle fjellene. Alle bygg gikk gjennom flettegaten (**rask**: bygg og selvtest), ble pakket, røyktestet og installert.

| Bygg | Versjon | Installert | Gate | Levert |
|---|---|---|---|---|
| d139 | 0.9.139 | 19. nov 08:30 | rask | Bilene tar ikke lenger bakkedekaler (El Alamo hel falmet rødbrun, fylkesbilen ren lakk med stjerne); kinoens nattlamper lyser innover; Feed & Seed-fortauet flatt med tomta; notatboka runde 2. |
| d140 | 0.9.140 | 19. nov 10:02 | rask | FAB-asfalt (`M_Fab1116_AsphaltLot`) på Caliche-tomtene og annen gammel asfalt, også ved bensinstasjonen; de gamle Story-mesaene skjult, USGS-fjellet (`SM_FF_Range`) står. `-S47FabWorldOff` gir det gamle. |
| d141 | 0.9.141 | 19. nov 11:10 | rask | Varmedis over asfalten midt på dagen (`s47.heathaze` 1). Natthaze ligger bak `s47.nighthaze` (av). |
| d142 | 0.9.142 | 19. nov 12:35 | rask | Rosa ettergløding i skumringen (`s47.dusk.Rose` 1): rosa ca. 18:15–18:47, lamper fra 18:40, glir til natt innen 19:00, stjerner tones inn fra ca. 18:55 (stjernehimmelen selv urørt). `s47.dusk.Stretch` er av; første forsøk flyttet rosa tidligere i stedet for å forlenge det. |
| d143 | 0.9.143 | 19. nov 13:06 | rask | Neon som ser ut som 1980-tallsneon om natta (`s47.neon` 1): kjerne, glorie og lysspill på bakken, flimmer, PLAZA-skiltet der A-en faller ut, diner og motell, summing innen 12 m. |
| d144 | 0.9.144 | 19. nov 14:46 | rask | Mesa Diner V2 er standard (`-S47MesaDinerV2Off` gir den gamle). Gangprøve med spillets egen gåer: 13 ruter begge veier, også med D01 eller D02 sperret; D02, D03 og D05 kunne ikke gås gjennom før, nå rettet. Sjåføren vender mot bordet, kjøkkenlys, spilleplassene flyttet fra møblene. Kostnad 0,2–0,4 ms. |
| d145 | 0.9.145 | 19. nov 15:16 | rask | Musikk, stammer og radioplater som Ogg Vorbis (2539 → 250 MB), ubrukte lydkopier kokes ikke; installert spill 8,2 GB. Tittelmusikken spilte fra pakka i røyktesten. |
| d146 | 0.9.146 | 19. nov 17:16 | rask | Rydding skive 3–5: 33 døde funksjoner, 9 gamle prober (ca. 1500 linjer) og 12 Old/Legacy-brytere ute; selvtestene for StationLook og TownDay kjører nå. |
| d147 | 0.9.147 | 19. nov 17:49 | rask | De gamle bybyggene og diner V1 er ute av koden (`-S47TownRemodelOff` finnes ikke lenger). Dinerens fasade har rent materiale uten avtrykk av gamle vinduer og dør. |
| d148 | 0.9.148 | 19. nov 19:16 | rask | Story-prøvene ute (−2136 linjer). Fotolaben er egen `FS47PhotoLab`; Annex, STATION 01, rom 6 og motellet eies av `US47Main`. |
| d149 | 0.9.149 | 19. nov 23:22 | rask | (Møbler og materialer manglet i pakken til d153.) Alderete V2 er standardhuset (`-S47FarmV2Off` gir det gamle): 28 møbler, lys i vinduene 18:15–06:15, mer lys i gangen, jevnere planker. Gangprøve 28/28, oppdragsprøve 52/52. Rommene er mørkere på dagtid enn i det gamle huset, og det er en tynn lysstripe ved kjøkkentaket i skumringen. |
| d150 | 0.9.150 | 19. nov 23:46 | rask | Story-kapitlene 1–6, NEW STORY, StoryDirector og kapittel seks' finale er ute av koden (ca. 23 600 linjer, 50 kildefiler). Gamle lagringer med Story-felt åpner (ny prøve `-S47SaveCompatTest`). Regresjon 289 PASS, normalreise 7 av 7 faser mot editoren. Evening, Horror SC01–03 og Observing står igjen. |
| d151 | 0.9.151 | 20. nov 03:18 | rask | Fem grener i ett bygg. **Foto:** ingen blikkstyring i fire fotoøyeblikk, figuren i lyskjeglen står 6,5 s, array-utbruddet sier ikke fasiten, tittel først på fremkalt bilde, ingen blitstips (`s47.photo.OwnFind`, `.QuietBurst`, `.LateTitle`, alle 1). **Alien-AI:** risikoprøver i selvtesten (28 kontroller); skjult spillerposisjon og feil lydvalg rettet. **Alderete V2:** lyst pusstak, dagslys som i det gamle huset, lysstripen i kjøkkenet tettet. **Rydding:** døde flagg og Story-rester ute, verktøy byttet til Freeform, ny ruteprøve for motellet (16/16). **Laben:** nattstemning bak `s47.eastwing.LabMood` (av). Bare `beam_figure` er sett i motoren av fotoendringene; alien-prøvene er logikkprøver. |
| d152 | 0.9.152 | 20. nov 04:08 | **full** + normalreise | Gårdsjakten hører den lyden den faktisk hører best (fire nye kontroller). Et for mørkt bilde sier bare «Photograph taken.» ved lukkeren; «Nothing came out.» står først på det fremkalte bildet. Full gate: bygg, selvtest, mottaker, bevis og regresjon PASS. Normalreisen på det installerte bygget: PASS. |
| d153 | 0.9.153 | 20. nov 06:08 | **full** + normalreise | **Rettelse:** `/Game/AldereteV2` kokes nå. I pakkene d149–d152 manglet møblene, vinduslysene og de rene materialene, så Alderete V2 sto umøblert med flate flater i det installerte spillet (prøvene og bildene var tatt fra arbeidskopien). Bekreftet med bilder fra det installerte d153: møbler, teksturer og pusstak er med. Full gate og normalreise PASS. |
| d154 | 0.9.154 | 20. nov 09:39 | rask | East Wing-lyd (godkjent av Tom etter WAV): utelyd som følger dørene, romklang per rom, summing fra lysrør, kjøleskap, veggklokke, dørlyder, vinylskritt i laben. Ikke hørt i spill av agentene. |
| d155 | 0.9.155 | 20. nov 12:49 | rask | Array-arbeid: hver gren hører sin sektor (utbrudd, parabollys og peiling bare fra virkende sektorer, funnet navngir parabolen), feilene vises ved parabolen (drev summer/rister, død lampe, skjev 15–20°), reparasjon i steg 32–47 s, teatralsk sabotasje (gnister, blåhvitt glimt, røyk, spor som kan fotograferes for $14), array-PC med defektliste per nummer og alarm med rødt varsellys. Raskere måling og smalere peiling som før. `s47.array.*`, F10 «Array work». Selvtest 6 785 / 0 FAIL, array-prøven 82/82. Ikke spilt for hånd, Freeform-regresjonen ikke kjørt. |
| d156 | 0.9.156 | 20. nov 13:52 | rask | FAB-pakken OvergrownFactoryENV (utenfor Git): dieselaggregat på SARO, kabeltromler ved S-01/02/04/05, tønner og palletralle i garasjen, trillebår, kasse og tønner på gården; mose av. `s47.fab.Factory 0` gir det gamle, F10 «FAB props». Bekreftet med bilde fra installert d156; ingen nye `SkipPackage`. Kollisjon ikke gått. |
| d157 | 0.9.157 | 20. nov 14:53 | **full** | FAB runde 2: kabler langs bakken til koblingsboks på stolpe ved S-02/03/05, elskap i garasjen og ved aggregatet (det siste ikke sett på bilde), dekk, fat, oljesøl, papp og kjegle på bensinstasjonen og bak sheriff/radio, AC på takene. Gåprøve 25/25, full gate PASS. Bekreftet med bilde fra installert d157 (oljesøl og fat med). Ikke kjørt inn i med bil. |
| d158 | 0.9.158 | 20. nov 21:29 | **full** | Utelyder inne: vind, dyr og vindkast er stille i alle bygg i Caliche, bensinstasjon, diner, Alderete, gårdsbygg og SARO, åpen dør slipper inn 3–12 % dempet, kalesjen regnes som ute, regn på taket høres inne (`s47.audio.IndoorQuiet`, prøve 50/50). Nødaggregat med hoste-start, svart røyk, blafrende lys og signallamper (`s47.gen.Show`). Lysfiguren i strålen mindre flat turkis. Array-reparasjon som minispill runde 1: sikring, relé, skjøt, motor og finjustering (`s47.array.MiniGames`). Full gate PASS, ny pakkekontroll 121/121. Pakking kjørt på nytt 21:13 etter at ukommiterte bildefiler stoppet første forsøk. |
| d159 | 0.9.159 | 21. nov 00:02 | **full** | Spilløkker (Toms carte blanche): A natta har retning (ærend 20:30–01:15, spor etter hendelser kl. 02 på kartet, Dales kveldsvurdering, varsel følges alltid opp; `s47.loop.Direction`); B kostnader og lønn synlige (ett stemplet lønnsslipp, $2 kjemikalier, slitasje på bilen, Virgo-valg, blyantring, «hot frame» +$5; `s47.loop.Ledger`); C storhendelse med valg og pengeløkke i uke 1 (lykter og opptaker dag 4, midtukeark dag 5 med ACCOUNT LOW; `s47.loop.Week1`); D pulten spilles (hold nivået med GAIN, klikk krysspunktene, betaling ved fikserbadet; `s47.loop.Desk`). Romvesen i vanlig spill fra natt 5 i fareuker, teller som nattens farlige møte (`s47.alien.InPlay`). Romlyd i 14 bygg (`s47.audio.RoomTone`). Natt 1 uten opphold over 3,75 min (`s47.loop.Night1`). Selvtest 6919, regresjon 287, romvesenprøve PASS, full gate PASS, pakkekontroll 121/121. Ikke spilt av menneske. |
| d160 | 0.9.160 | 21. nov 02:56 | **full** | Dagslys mot GPT 1986-foto (`s47.look.Photo86`, av om natta, stjernehimmel ±1 %). Terrengkant uten 53 m trinn. Flernattsprøve: `-S47NaturalUntil`, nattsammendrag, to tidtakere fulgte ikke testtempo. Array-minispill runde 2 på 1986-foto av skapet (`s47.array.MiniLook`), relé teller først når bryteren er på, feil koster spilltid. SARO-tunet: tre trapper ut av fellene, gul kantmaling og små lys (`s47.saro.YardReadable`). Rettinger etter spilltest av d159: dagsinnslag natt 1 kom aldri (veiledningen ventet på første skift), aggregatet brant tanken med nettstrøm på (nå tomgang 1/8), flimmer i innelyd ved døra, tastatur/håndkontroll i dialoger og OPS, bekreft QUIT og lasting, bruk-meldinger gjennom vegg, dører til fotolab og østfløy, senga på kart og NOW-liste, kildefunn på TRACKING gjelder på mottakeren. Full gate PASS. |
| d161 | 0.9.161 | 21. nov 06:22 | **full** | Romvesenscenarioer fra ALIEN_SCENARIOS_20261121: A kulene over antennene (`s47.scen.ArrayOrbs`), B crawleren ved ferista (`s47.scen.CattleGuard`), E mannen på varden (`s47.scen.Cairn`), alle uten fare. Rettinger etter spilltest av d160: ærend også med kort oppe (fra 22), lønnsslipp for vanlige kort, Virgo-valget på kveldslista, mørkerommet sender ikke til OPS; strømbrudd i mørket (rødt varsellys og relétikk på aggregatboksen, NOW-rad, hjelp for lommelykta, lading ved hvile), lys i østfløylaben om natta, nødlys i trappene; fokus i pausemenyen etter avbrutt lasting, status etter reparasjon (ingen ny feil samme dag, riktig feiltype), tekst på feltsenga, nattvaktkort ikke dobbelt, mottakerpanelet hopper ikke. Full gate PASS. Scenarioenes spillprøver ikke kjørt. |

- **Prøvd:** selvtest og røyktest av pakken for hvert bygg; bilder før og etter fra spillet for hver runde (sendt Tom). Ingen normalreise på d139–d143; den kjøres på siste bygg natt til 20. november.
- **Ikke sett av Tom i spillet** utover bildene.
- **Gjenstår:**
  - natthazen trenger lokale tåkelommer;
  - skjøtene på bakkeflisene foran radioen;
  - radioreklamen for «Feed and Hardware» spilles inn på nytt;
  - Plaza-reklamens dager rettes;
  - motorveiens FAB-detaljer (webmaterialene importeres på nytt);
  - malte linjer i Caliche-gata;
  - neonrørene mangler i kinoens LOD2 (løst foreløpig med låst LOD);
  - motellskiltet har bare én plass.
- **Rydding og refaktorering:** kartlagt 19. nov. Planen ligger i `~/scratch-bm/refactor-20261119/PLAN.md` og føringene i [DECISIONS](DECISIONS.md); den utføres i skiver natt til 20. november.

## Tidligere: installert natt til 19. november (nattskiftet, d131–d138): versjon 0.9.138 på `claude/freeform-20261112`

Tom 18. nov 17:15: bybyggene i Caliche bygges om etter spesifikasjonene fra 12. november (TOWN-REMODEL). Fire nye, originale bygg modellert i Blender (Fable), satt inn med den datadrevne modulen `S47TownRemodel` (én kontrakt per bygg i `Config/TownRemodel`, modeller i `Content/TownRemodel`), deretter teksturløft (Tom: «trenger virkelig et løft med teksturer og Lumen, Nanite og Niagara»).

| Bygg | Versjon | Installert | Gate | Levert |
|---|---|---|---|---|
| d131 | 0.9.131 | 18. nov 18:49 | rask | Kjøremodulen `S47TownRemodel` (bryter av). |
| d132 | 0.9.132 | 18. nov 20:34 | rask | 1420 AM, Feed & Seed og Plaza-kinoen bak bryteren; Earl sitter ved pulten kl. 01; verdensprøve med ekte spillerfigur. |
| d133 | 0.9.133 | 18. nov 23:29 | rask | Alle fire (også sheriffen) i siste modellrunde med teksturløft: CC0, Toms fototeksturer og 47 teksturer fra Codex; Nanite per del; lys per rom med flimmer; møll ved dørlampene; kinofilmen «Teenagers from Outer Space» (1959, offentlig eiendom) på lerretet når kinoen er åpen. Bryter av. |
| d134 | 0.9.134 | 18. nov 23:56 | **full** | De fire nye byggene står **som standard** (`s47.TownRemodel=all`; `-S47TownRemodelOff` gir de gamle). **JOURNEY PASS** 19. nov 00:23. |
| d135 | 0.9.135 | 19. nov 02:24 | rask | Integrasjonsrunde 2: Earl synlig ved pulten inne, fotbånd mot bakken, Feed & Seed-trapp 3 m og nattlys, riktig teksturskala, natthaze, prosjektørstråle/damp/støv, skrekkroker (`SetGroupLevel`, `SetGroupFlicker`, `Blackout`), filmen 640 × 480 i 24 bilder/s, patruljebilen på plass. |
| d136 | 0.9.136 | 19. nov 03:24 | rask | Earl ses fra gata gjennom bredere kontrollromsvindu (radio r5); mattene hos sheriffen tilbake; svak prosjektørstråle (`s47.TownRemodelBeam`). |
| d137 | 0.9.137 | 19. nov 05:31 | rask | «DOUBLE FEATURE» på markisen (kino r5); betonggang med kantstein og repos foran byggene, oljeflekker hos sheriffen; svake nattlys i stengte rom; ny bil foran kinoen, ny sidedør. **JOURNEY PASS** 05:59. |
| d138 | 0.9.138 | 19. nov 06:44 | rask | De harde grå asfaltlappene foran kino og sheriff (malt inn i `town_tex.py`) erstattet med lappede reparasjoner (`M_Lived_LotAsphaltWorn`). |

- **Prøvd:** selvtest med og uten bryteren, verdensprøven (433 kontroller: hvert rom, trapp, dør og NPC-plass med ekte spillerfigur), full gate og normalreisen på d134. Kostnad målt i bildeturen: +0,63 ms GPU i snitt, +70 MB teksturminne; ett utsyn (sheriffen fra gata midt på dagen) +1,96 ms.
- **Kritikere i spillet** (dag/natt av 10): runde 1 kino 6/6, radio 5/7, Feed & Seed 6/5, sheriff 7/6; runde 2 (d136) 7/6, 6/7, 7/6, 7,5/6,5. Kostnad etter d138: omtrent +0,6 ms GPU i snitt mot de gamle byggene; sheriffen fra gata +0,8 ms.
- **Ikke sett av Tom i spillet.** Gjenstår: lakk på El Alamo og patruljebil, gnister/drypp/fluer, egne glødespor for neonbokstavfall, relieff (displacement) i stucco og blikk.
- **Codex-teksturer:** fem papirark har feil måned (november 1986); rettelsen ligger i `~/scratch-bm/town-remodel-20261118/look/CODEX_RETTELSE_DATOER.md`.
- **Filmrettigheter:** offentlig eiendom etter Wikipedia, AFI og Internet Archive (fornyelse 1987 ikke gjort); ett oppslag i fornyelsesregisteret gjenstår.

## Tidligere: installert 18. november (dagskiftet, d116–d130): versjon 0.9.116–0.9.130 på `claude/freeform-20261112`

Alle gikk gjennom flettegaten, ble pakket, røyktestet som kandidat og installert. Gate: **rask** (bygg og selvtest) unntatt d127 (**full**). **Normalreisen bestod (JOURNEY PASS) på d130** mot den installerte pakka, alle sju fasene. Ikke spilt av Tom unntatt det han har meldt om underveis (alienlyder «bra», jazz og nattpiano borte, sideband bra, jeep «begynner å se bra ut»).

| Bygg | Versjon | Installert | Gate | Levert |
|---|---|---|---|---|
| d116 | 0.9.116 | 18. nov morgen | rask | Bildetur `-S47VehicleViews` for bilene. |
| d117 | 0.9.117 | 18. nov 08:33 | rask | Radio, CB og tenning slås av og på med pekeklikk i bilen; walkie kanal 3 svarer også på 5. grad. |
| d118 | 0.9.118 | 18. nov 08:55 | rask | Alienstemmer og -lyder; TODO-revisjonen. |
| d119 | 0.9.119 | 18. nov 09:19 | rask | Film leveres til fremkalling på Caliche Drug, hovavtrykk, rettet kamera i bildeturen. |
| d120 | 0.9.120 | 18. nov 11:38 | rask | Dale varsler om 5. grad; mer radioinnhold og Earl med `radiohost_weathered`; walkie kanal 2/3 og datoregler for 1986. |
| d121 | 0.9.121 | 18. nov 12:06 | rask | Viltkamera. |
| d122 | 0.9.122 | 18. nov 12:36 | rask | Jeep 2 r11; ekstralys kjøpes i bilbutikken (`truck_lamps` $40, `truck_lightbar` $75) og vises bare når de er kjøpt. |
| d123 | 0.9.123 | 18. nov 12:59 | rask | Notatboka: NOW og WHO & WHAT, bildetur `-S47NotebookViews`. |
| d124 | 0.9.124 | 18. nov 13:15 | rask | Gården: mer liv inne og ute (`Content/Lived/Farmyard`). |
| d125 | 0.9.125 | 18. nov 13:57 | rask | Jeep 2 r14 (flere detaljer); Codex' notatbokendringer. |
| d126 | 0.9.126 | 18. nov 14:13 | rask | Håndholdt spotlys på veltebøylen ($35); blink med det teller for 5. grad bare ved ekte F-trykk. |
| d127 | 0.9.127 | 18. nov 14:41 | **full** | Art Bell-bankene ute av spill og pakke; nettutgaven (`web/`) fjernet, data flyttet til `unreal/AudioSource` og `unreal/ArtSource/ScreenArt`. |
| d128 | 0.9.128 | 18. nov 15:08 | rask | Notatboka med Codex' tegnede grafikk (bok, papir, faner, post-it, bevisark, kitikoner) og første kritikerretting; Dales fem siste FF_ASK-opptak (godkjent av Tom). |
| d129 | 0.9.129 | 18. nov 16:03 | rask | Notatboka, kritikerrunde 2: tastehjelpen på kartet går ikke over ringene, kontrollsiden får plass, riktige fanenavn og taster i Kit og Guide, Album sier hvor kameraet ligger, WHERE viser «SARO / TRACKING (right PC)», luft på bevisarket. |
| d130 | 0.9.130 | 18. nov 16:18 | rask | Notatboka: Events-skjemaet har tegnede avkrysningsbokser og blå RECORD OBSERVATION-knapp; Kit-siden har tittel øverst og tegningen under. |

- **Stemmer:** ingen stemmeklon av en virkelig person ligger lenger i spillet eller pakka for Earl. `serling`, `stack` og `stanton` var fortsatt importert i disse byggene. Tom bestemte 22. november (A5) at de skal ut: `serling`, `serling-intro` og `ensemble` (med `stack` og `stanton`) er fjernet (kodet, ikke bygget); `radiocast` beholdes.

## Tidligere: installert 18. november kl. 06:43 (d115): versjon 0.9.115, `151d3b4c` på `claude/freeform-20261112`

Leveransene d99–d115 kom fra kvelden 17. november og natten til 18. november. Alle gikk gjennom flettegaten, pakket, røyktestet som kandidat og installert. Gate: **rask** (bygg og selvtest) for alle unntatt d114 (**full**). **Normalreisen bestod (JOURNEY PASS) på d110 og d114**; de tunge prøvene (mottaker, bevis, regresjon) bestod på d108. Ikke spilt av Tom; ingenting av dette er hørt eller sett av ham.

| Bygg | Versjon | Installert | Gate | Levert |
|---|---|---|---|---|
| d99 | 0.9.99 | 17. nov 21:57 | rask | Oppstartsbåndet spilles bare for Tom, ikke for prøver og omstarter; flettet med tittelflyten. |
| d100 | 0.9.100 | 17. nov 22:24 | rask | Toms spillprøve: tenningsklikk, østfløy og SARO-dører, skjult kildepeiling til den er funnet på øret, notisbok «Done tonight». |
| d101 | 0.9.101 | 17. nov 23:09 | rask | Toms spillprøve: skjerm og ark, fremkalling viser det små, kartet rammer inn peilelapp og arraystøt. |
| d102 | 0.9.102 | 17. nov 23:27 | rask | Kua og aggregatet: Reyes-lappen på gamle bein, aggregatet høres. |
| d103 | 0.9.103 | 17. nov 23:56 | rask | Besøket ved SARO får form og slutt (den lille grå), dører låses ved nøkkelhullet, den høye ved skjermen fra 22:00. |
| d104 | 0.9.104 | 18. nov 00:19 | rask | Antennemotoren høres, målehastigheten stiger per reparert antenne, nedslagsstedet med krater og glør. |
| d105 | 0.9.105 | 18. nov 00:39 | rask | Nummersamtalen: nummeret bak på kontrakten høres først i røret. |
| d106 | 0.9.106 | 18. nov 01:05 | rask | Fotobetaling først etter fremkalling, Dale gir ett råd per oppdrag, peilelapper fører alltid til noe, look86 (filmlook, av som standard). |
| d107 | 0.9.107 | 18. nov 01:24 | rask | Postbilen er en gratis postjeep fra Libau Media (CC BY 4.0). |
| d108 | 0.9.108 | 18. nov 01:35 | rask | 1420: Night Line-verten har Earls opprinnelige designede stemme (`radiohost`); `artbell` leses ikke lenger. |
| d109 | 0.9.109 | 18. nov 02:41 | rask | Reisen: fase 6 på dag 2 rettet. Reisen feilet i fase 6 (opptakets lyd). |
| d110 | 0.9.110 | 18. nov 03:22 | rask | Hver natts pulsarkort tar opp ekte mottakerlyd; Dales 42 FF_ASK-replikker med stemme. **JOURNEY PASS.** |
| d111 | 0.9.111 | 18. nov 04:22 | rask | Ny SARO-jeep (Jeep 2): modell, felger, panser, verneboyle og slitasje. Kritikere 5/10 mot Toms firebildeark. |
| d112 | 0.9.112 | 18. nov 04:34 | rask | Look86 B: synlig 1986-look i farger, nattnivåene beholdt, stjernehimmelen urørt. |
| d113 | 0.9.113 | 18. nov 04:46 | rask | `M_StationLook` bygd på nytt med himmelmaske og GrainBlack. |
| d114 | 0.9.114 | 18. nov 06:01 | **full** | Nærkontakt CE-1 til CE-5 etter Hynek; én port for bortføring, ledere følger faren. Full gate og **JOURNEY PASS**. |
| d115 | 0.9.115 | 18. nov 06:43 | rask | Earl i byen med samme originale stemme (`radiohost-town`, 16 takes, ASR kontrollert); aldri klonen. |

- **Nærkontakt (d114):** reglene står i [DECISIONS](DECISIONS.md#tom-18-november-nærkontakt-ce-1-til-ce-5-og-stemmer). Ikke sett i spillet av Tom.
- **Jeep 2 (d111):** langt fra Toms firebildeark (kritikere 5/10); neste runde står i [TODO](TODO.md).
- **Look86 (d106, d112–d113):** av som standard; styrken er ikke vurdert av Tom.
- **Stemmer:** ingen del av spillet leser en stemmeklon av en virkelig person. 1420 og Earl i byen bruker `radiohost`-bankene. `artbell` er fjernet fra import og Git 18. nov (Toms avgjørelse); genererte filer i hovedkopien ryddes i samlet kjøring.
- **Feilede forsøk underveis (ikke feil i spillet):** d100 og d102 stoppet på en travel motor, d103 og d107 på selvtest som ble rettet, d106 på en fletting som ble løst. d109-reisen feilet i fase 6 og bestod på d110.

## Tidligere: installert 17. november kl. 17:17 (d98): versjon 0.9.98, `2ad7bced` på `claude/freeform-20261112`

Pakket, røyktestet som kandidat og installert (selvtest OK, 6706 kontroller) på **rask vei**: flettegaten kjørte bygg og selvtest. Mottakerprøven, bevisprøven, regresjonen og normalreisen er ikke kjørt på d98; de kjøres én gang om kvelden. Ikke spilt av Tom.

- **Gratis lydopptak (SFX-FREE):** tolv lydgrupper, 36 CC0-klipp, i stedet for egne syntetiske lyder: bilalarm, banking, generator, telex-motor, torden, lastebil på hovedveien, transformatordur, kontaktor, geigerteller, kameralukker, metallbank og vindusskrangling. Valgt med målinger, ikke hørt av noen før Tom. Syntesen er reserve når fila mangler. Metallbanken (vindmølla, verkstedporten) er hørbar for første gang.
- **Normalreisen:** fire foreldede steg rettet (ut av garasjen, registreringsknappen, kvitteringsteksten, dagskortet dag 2), og en fastkjørt bil gir feil etter 30 s. Ikke kjørt etter rettingen.
- **Arbeidsmåte:** rask vei om dagen, ett leveringsskript og vakt på køen (`Tools/mergegate/chain/`, DECISIONS «rask vei om dagen og flyten»).

## Tidligere: installert 17. november kl. 16:56 (d97): versjon 0.9.97, `e7a30c06` på `claude/freeform-20261112`

Pakket, røyktestet som kandidat og installert, gjennom full flettegate (bygg, selvtest, mottaker, bevis, regresjon). Ikke spilt av Tom.

- **Nærkontakt (Toms svar 17. nov):** feltbesøk og stedsbesøk kommer tidligst natt 5 (følger farekurven), og før kl. 22 bare på om lag 15 % av nettene; fra kl. 22 gjelder 25–50 % per natt ute som før. Tvungne starter fra F10 og prøvene går forbi de to reglene.
- **Rolige netter får være i fred:** søvnen brytes ikke på en rolig natt; er spilleren våken, kommer fortsatt én liten ting.
- **Prøvene:** ni ustabile selvtester gjort robuste; ordkontrollen i hendelsene noterer bare i loggen.
- **Normalreisen** stoppet i fase 2 mot d96 (prøvens autopilot i garasjeveggen); rettet i neste bygg. Spilleren er ikke rammet.

## Tidligere: installert 17. november kl. 16:08 (d96): versjon 0.9.96, `6df6d9c1` på `claude/freeform-20261112`

Pakket, røyktestet som kandidat og installert (selvtest OK, 6696 kontroller). d94–d96 kom fra dagskiftet 17. november; hver gruppe gjennom flettemanuset, og hver agentendring gjennom uavhengig gjennomgang før fletting. Ikke spilt av Tom; ingen av de nye hendelsene er sett eller hørt i spillet.

- **Hendelser hver natt (d94–d96, Toms hovedregel):** reserven kl. 02:00 kan være rolig, urovekkende eller farlig (aldri farlig natt 1–4); søvn brytes ved 02:00–02:20 når natta ikke har hatt noe merkbart, også på motellet; en planlagt stor natt som ikke starter, stenger reserven bare til en time etter sin time.
- **Hendelser hvor som helst (d96):** en landing ingen så, meldes samme natt på CB eller gjennom Dale på walkien; en fastkjørt sjåfør kan nå spilleren til fots; kartmerke først når meldingen er hørt.
- **Uro som forvarsel (d96):** av og til én uroting 10–25 spillminutter før en ekte hendelse den passer til.
- **Dale (d94):** alle 99 replikkene i Freeform har stemme (`dale_de_design`); 26 nye, ikke hørt av Tom.
- **Oppstartsbåndet (d95):** følger lagret hovedvolum; firmanavnet står i rulleteksten.
- **Prøver:** bildeturene `-S47ProductionViews` og `-S47SaroViews` avslutter selv. Normalreisen er ikke kjørt ferdig mot noe bygg siden d86 (postkassetrinnet var foreldet, rettet i d94).

## Tidligere: installert 17. november kl. 13:20 (d93): versjon 0.9.93, `87894bd2` på `claude/freeform-20261112`

Pakket, røyktestet som kandidat og installert (delivery.py: freeze, package, test, install PASS). Leveransene d77–d93 kom fra dagskiftet 16. november og nattskiftet til 17. november; hver gruppe gikk gjennom flettemanuset. Ikke spilt av Tom.

- **Oppstartsbåndet (d93):** et VHS-bånd fra en sen tv-kanal på 1980-tallet for «Toms happy happy funtimes emporium» erstatter oppstartsteksten og «PRESS ANY KEY». Logoen holder i sløyfe til spillet er klart; så avslutningen med ansiktet i snøen, og så menyen. Godkjent av Tom. Sjekket i pakka: klar etter 8,9 s, båndet ferdig etter 16,2 s, 15 av 471 bilder sene (i ett lastehakk), menymusikken starter etterpå. **Ikke prøvd:** å hoppe over båndet med en tast.
- **Spilløkka (nattskiftet, runde 2–14):** klarere første time for ny spiller, økonomi runde 3 (godkjent av Tom 17. nov), skrekk og fare fra natt 5 (0,5), oftere glimt, forvarsel før store natta, tredje oppdrag «The ring at Saucer Rock», INVASION låses opp ved vurderingen, telex og ukesak i uke 3, tegnede dagsspor, raskere bil på grus og løs mark.
- **SARO:** toalettet som gjemmested (d82), hint om at SARO vet mer (d83), dører og skjermer.
- **Lagring:** atomisk skriving og sikkerhetskopier (d88); ustabil arkivtest rettet (d93).
- **Bygg:** selvtesten kompileres uten optimalisering i pakka (clang brukte ~24 GB).

## Tidligere: installert 16. november kl. 06:38 (d76): versjon 0.9.76, `67630fee` på `claude/freeform-20261112`

Pakket, røyktestet og installert (delivery.py ALL PASS). Nattskiftet 15.–16. november; hver gruppe gjennom flettemanuset. Ikke spilt av Tom.

- **«Signalet ved Alderete»:** første planlagte oppdrag, aktivt første natt i vanlig spill, på et lite rammeverk for planlagte stedsscenarier i Freeform Director (faser, scener, bevis, én kreditt per foto, venter på andre hendelser). Oppdragsprøven 30/30 med og uten `-S47FarmV2`. Plassholdere: notatkort, støvflekk, CB-mumling som stemme, tunge fottrinn på taket.
- **Alderete Farm V2** (bak `-S47FarmV2`): ruteprøven 19/19 (alle ruter begge veier, D01 og T1 sperret, huking, trapper, lasting i plan 02, bilen). Rommene er ikke innredet.
- **Mesa Diner V2** (bak `-S47DinerV2`): innredet etter Toms målbilder (himling, skolelamper, turkis flis, disk med krakker, kaffetrakter, kasse, båser, menytavle), fasade med rød gesims og turkis stripe; gjennomgangen `-S47MesaDinerAudit` består.
- **Gange:** et gangsteg regnes over høyst 0,1 s, så spilleren hopper ikke når spillet hakker.
- **Kontrollrommet:** innredningen importert på nytt (utskriften på gulvet).
- **Kjent:** blind spilltest-agent kom ikke forbi tittelskjermen (vinduet mistet fokus).

## Tidligere: installert 15. november kl. 21:05 (d75): versjon 0.9.75, `18cc40c4` på `claude/freeform-20261112`

Pakket, røyktestet som kandidat og installert (delivery.py: freeze, package, test, install ALL PASS). Hver gruppe av grener gikk gjennom flettemanuset (bygg, selvtest, mottaker, bevis, regresjon). Ikke spilt av Tom; musikken er ikke hørt i spillet.

- **Toms spillprøve av d74 (35 funn):** loggeren i fire steg; melding, NOW-linje og kartmerke når spilleren sendes ut; grå knapper sier hvorfor; telefonen kan besvares; kaffe med RT; ANOMALY DETECTED etter 3–5 s med blink; flere tanker; spillprøvelogg med F8-merke; gjerdeledningene langs veien borte; sheriffen etter UFO-en; taklysene på SARO etter trafoen; stolen ved OPS; D-pad i OPS Records; postordrekatalogen; pakker i hendene; troverdige dyr; summing nær lave lys.
- **Himmel og bilde:** stjernene følger solhøyden om morgenen og er fulle kl. 20; bodycam-lysblød (glød og objektivgjenskinn) via filmtonen.
- **Lyd:** CB-lyd fra ekte opptak; ti nye stykker fra Function Loops-loopene (Codex' tre, tre i runde tre, fire retro) i musikkvalget; snikemusikk når spilleren huker seg; Cosmic Ambient filtrert over 1,6 kHz (ingen hvit støy).
- **Modeller:** tre Tripo-kyr ved kufunnene og felles trailerhus på de åtte tomtene. Mesa Diner V2 og Alderete Farm V2 bak `-S47DinerV2` / `-S47FarmV2`.
- **Ikke prøvd av menneske:** alt over. Kjent: blind spilltest-agent stoppet ved tittelskjermen (fokus).

## Tidligere: installert 15. november kl. 03:44 (d74): versjon 0.9.74, `cea9335f` på `claude/freeform-20261112`

Pakket, røyktestet som kandidat og installert (selvtest OK, 5900 kontroller; Saved urørt, de gamle lagringene er tatt bort etter Toms ord, kopi i `~/scratch-bm/saves-archive-20261114`). Hver gren gikk gjennom flettemanuset (`Tools/mergegate`: bygg, selvtest, mottakerprøve, bevisprøve, regresjon, pluss egne prøver) og en uavhengig leser. Naturlig flernatt i editoren (23 netter, natt 6–28, uten flagg): ingen S47-feil, ingen døde netter, 7 ekstra pulser, 10 kilder, 4 besøk av de små, 4 jakter. Tilbakerulling: d73 (`79eea403`). Ledig disk: 119 GB. **Ikke spilt av noen.** Oppskrift for første spillprøve: [SPILLPROVE_20261115](Guides/SPILLPROVE_20261115.md).

- **Feltundersøkelser med kilder (FIELD-SOURCES trinn 1–3, → M1, M3):** kilderegister; ekstra puls med tre årsaker (utstyr, sender, ukjent; `-S47PulseCause=`); én peiling per kilde med tak 2 per natt; holdt nattkort til 06:30 ved feltarbeid; betaling én gang per kilde og bevistype; prøvesett (O) og benken i østfløyen; bilderegelen; fenomenoppføring i bevismappene; $6 for avklart kilde.
- **Feltet og SARO:** jakt med siste kjente sted, søk og tapt spor; de små grå på egne ærend med spor; oppmerksomhet per fenomen med skumlere besøk (tegn alltid først).
- **Verktøy og ting:** geigertelleren (kartlegging, referanse, benk, ermet); gipsavstøpning; butikkene i Caliche (Feed & Hardware, filmdisk, katalogen, OPS bare stasjonsdeler); kaffe gratis på SARO og 35 cent på Mesa, termos; ingen ufrivillige blunder; synlige gjenstander uten hender (walkie, lykt, geiger, kopp, sigarett), pause på trappa; inventaret samlet i notatboka; oppdagbarhet (O på kontrollsiden, hint).
- **Annet:** samme møll ved alle utelys som på bensinstasjonen; «WAVES (DEV)» på startmenyen; Codex: Earl, Night Line, CB, Ledger-tekster og to pressebilder.
- **Ikke bekreftet:** møllene er ikke sett på bilde (for små på avstand); bølgeskyteren fra menyen er ikke prøvd i pakken (60 s uten inndata ga ingen bølgelinje i loggen); lykta, koppen og sigaretten er enkle former; Codex-tekstene er ikke lest eller hørt i spillet; plassering av rigg, løs ledning, askebeger og hyller er regnet, ikke sett.

## Tidligere: installert 14. november kl. 16:57 (d73): versjon 0.9.73, `79eea403` på `claude/freeform-20261112`

Pakket, røyktestet som kandidat og installert (selvtest og røyktest OK, Saved urørt). Editorprøvene på landstedene før pakkingen: selvtest OK (5681 kontroller), bildeprøvene for linjehytta, gruva og varden uten materialfeil. Tilbakerulling: d72 (`7071222a`). Ledig disk etterpå: 108 GB (arkivene fra Linux-utgaven 11. november slettet etter Toms valg; d70 og d71 sine pakkefiler pensjonert). Ikke spilt av Tom.

- **Landstedene (LAND-PLACES, → M1, M6):** linjehytta, Esperanza-gruva inne i fjellet (Cosmos-hulen lastes hvis den finnes, `-S47MineCaveOff` som reserve) og varden. Gruva r5 og varden r2 er ikke vurdert av kritikere i spillet.
- **Kjent:** ingen regresjon (`-S47FreeformTest`) kjørt på akkurat denne kilden etter at gruva ble lagt i fjellet; neste flettebygg kjører den.

## Tidligere: installert 14. november kl. 12:51 (d72): versjon 0.9.72, `7071222a` på `claude/freeform-20261112`

Editor BUILD 0, selvtest OK (5651 kontroller), mottakerprøven PASS 847, bevisprøven PASS 102, regresjon PASS 252 (i editoren på samme kilde), pakket, røyktestet som kandidat og installert (selvtest og røyktest OK, Saved urørt: 158 filer). Tilbakerulling: d71 (`27755a47`). Ledig disk etterpå: 105 GB (d69s pakkefiler pensjonert før pakkingen). Ikke spilt av Tom.

- **Båndstasjonen (REEL-DIRECT, → M3):** RETAIN på båndet registrerer et vanlig avvik med en gang (ingen tur til OPS); saken åpnes og pakken skrives ut som før. Ravfarget lampe ved skiltet REEL DECK når opptaket venter der. Andre avspilling av originalen har tre dempede dunk som ikke var der første gang (én gang per opptak, aldri bevis).
- **Mottakerprøven** er rettet for den nye flyten og for to kontroller fra gjennomgangen som ikke var kjørt; bevisprøvens PLAY-kontroll (rød siden 5. nov) er rettet.
- **Kjent:** dunkene er ikke hørt av noen; lampen er sett i prøvebildet.

## Tidligere: installert 14. november kl. 10:40 (d71): versjon 0.9.71, `27755a47` på `claude/freeform-20261112` (flettet i main, PR #515)

Editor BUILD 0, selvtest OK (5652 kontroller), pakket, røyktestet som kandidat og installert (selvtest og røyktest OK i installasjonen, Saved urørt: 158 filer). Regresjonen og mottakerprøven er ikke kjørt på denne kandidaten. Tilbakerulling: d70 (`b9e4b91a`). Ledig disk etterpå: 114 GB. Ikke spilt av Tom.

- **Vindmølla på Baca-leasen og gårdens vindmølle (→ M6, M1):** egen modell med gittermast, hjul med 18 blader, girhode, pumpehus med lokk som spilleren åpner, tank med vann; Baca-mølla står surret og går bare under bankingen. De gamle boksene er reserve (`-S47LandMillOff`).
- **Landstedene (→ M1, M6):** linjehytta og varden virker mens de ennå er kodebokser; Reyes' lapp i skapet har en uferdig linje om lykta (FELT-WEEK1).
- **Bevismappene trinn 3 (→ M3, M4)** og bydagens gjennomgang (lysrør, kokken, Dales walkie-linjer).
- **Mottakerskjermen:** 15 av 16 funn fra en uavhengig leser rettet.
- **UI-klikk og TV-snø fra lydbiblioteket** (FIX10-7), syv hinttekster rettet, seks korte 1986-notiser i Ledgeren.
- **ADPCM-stammer:** dekoderen er med, men settet er ikke pakket; spillet spiller PCM som før til Tom har lyttet.
- **Kjent:** ingen av de nye lydene, vindmølla eller natthendelsene er sett eller hørt av Tom.

## Tidligere: installert 14. november kl. 00:48 (d70): versjon 0.9.70, `b9e4b91a` på `claude/freeform-20261112`

Editor BUILD 0, selvtest OK (5535 kontroller), regresjon PASS 252, mottakerprøven PASS 321, oppgavebildeprøven PASS 7, pakket, røyktestet og installert. Tilbakerulling: d69 (`8fd3a2fb`). Ledig disk etterpå: 129 GB (pakkene d67 og d68 fjernet, kvitteringene beholdt). Ikke spilt av Tom.

- **Rettet feil fra d69 (uavhengig gjennomlesing):** feltguidens NOW-side fikk tilbake lenker og avkryssing (to kodelinjer lå bak en kommentar: rader ble ikke strøket, Enter festet i stedet for å følge, punkter sto to ganger). Ingen tall i spillerteksten leser 47: båndsekunder, klokkeslett, tellere, mil og kassettnummer går gjennom felles formatering (`S47Script::TapeSeconds`, `PlayerClock`, `PlayerCounter`). Festet Ward-sak slipper når rapporten er sendt; nattevakta venter til neste natt slik beslutningen sier; en peiling som ligger i en uhentet pakke, regnes fra hentingen.
- **Arkivrommet (→ M6, Toms referanseark):** blokkvegg, vinylflis, himling med to armaturer, banklampe som lyser bordplata, egne modeller for skrivemaskin, lampe, bord, reoler, esker, arkivskap, korktavle; vifte og brannslukker fra Cosmos. Fri gange rundt bordet (minst 0,81 m). Alt spillet henger på, står der det sto.
- **Mottakerskjermen (→ M3, M6, Toms målbilde):** egen ramme på alle faner, himmelkule med stjernefelt, stjernebilder, gradtall og timer, gult sikte, peilinger som tynne linjer, fossefall, FFT, sporingspanel og I/Q. To runder sett i motoren.
- **Usynlig vegg ved Baca-vindmølla:** en lav veistein fra den gamle verdenen; steiner under 45 cm sperrer ikke lenger i Freeform. Loggen sier nå hva bilen stoppet mot.
- **Bevismappene trinn 2 (→ M3, M4):** hver nær type har eget kjennetegn på tape, bakken, geiger, dyr og lykt; funn telles bare når spilleren har oppfattet dem; mapper som hører sammen, vises side om side. Gjennomlest av uavhengig leser, seks funn rettet.
- **Natthendelser ute i landskapet (→ M1):** ni nye ved vindmølla, skolen, linjehytta, motorveien, bensinstasjonen, kirkegården, varden, gruva og saltsteinen; uro-reglene (høyst tre per natt, aldri samme to netter på rad, 45 minutter mellom) håndheves. Gjennomlest, ti funn rettet (lamper som ellers ville brent usett, ord over CB når spilleren er langt unna).
- **Småfeil:** spoledekkets merkelapp og akse, RECORD-fanens kolonner, kartstempelet bare når det er sant, merkene på radene større, SIDEBAND-dukkingen i dB som i prøven, myk inngang på stingeren, ingen klikk når radioverten eller skrekkbunnen skifter, «Now playing» under SOUND.
- **Kjent:** den andre reolen i arkivrommet har blank rygg mot rommet; lampeskjermen ser ut som plast; fossefallet på mottakeren er grovt; lyder og musikkendringer er ikke hørt av Tom; natthendelsene er ikke sett i spill.
- **Underveis:** Fable modellerer vindmølla ved Baca etter referansepakken; bevismappenes trinn 3, dagsplaner for bypersoner, lysrør som ryker i kontrollrommet og kalenderen skrives.

## Tidligere: installert 13. november kl. 19:51 (d69): versjon 0.9.69, `8fd3a2fb` på `claude/freeform-20261112`

Editor BUILD 0, selvtest OK (5421 kontroller), regresjon PASS 252, mottakerprøven PASS 310, oppgavebildeprøven PASS 7, pakket, røyktestet og installert. Tilbakerulling: d68 (`2d9eca0e`). Ledig disk etterpå: 120 GB. Ikke spilt av Tom.

- **Oppgavelista (→ M3, ti endringer, Tom):** HUD-kortet blir stående dempet (55 %/80 %); én rekkefølge for HUD, pausekort, notatbok og arbeidsstasjon; status ut av lista; én telling av jobbkort; pausekortet har høyst fire linjer under WORK / FOLLOW-UP / YOUR OWN TIME; det Dale ber om lagres; hver rad har giver (STATION, WARD, THE LAND), vindu og verdi; ÅPNE SAKER i notatboka; én rad kan festes (F2). Nattevakta går foran reparasjonsmålet om natta.
- **SIDEBAND (→ M2, M5):** fargebussen på musikken (WORN, BROKEN, WIDE, FAR) styrt av spillets tilstand, FLARES (skrekkseng og stingere etter tidstrinn; tar over for det gamle møtelaget når filene finnes), kanaler (lag) for de ni egne stykkene på 22 kHz (518 MB). Innstillinger «Music reacts» og «Stingers». Målt mot prøven i motoren; ikke hørt i spill av noen.
- **Kjent:** dukkingen etter stingeren er grunnere enn i prøven; kanalene er ikke hørt i opptak; kartstempelet «NOT TO LEAVE THE BUILDING» står ved en peiling som sier kjør ut; Ward-brevet går foran et ufestet jobbkort; merkene på radene er små.
- **Underveis:** Codex lager referansebilder for vindmølla, linjehytta, gruva og varden (`~/scratch-bm/refs/land-places-20261113/`); oversikten over steder og modeller ligger i [Design/World](../Design/World/STEDER_MODELLER_20261113.md).

## Tidligere: installert 13. november kl. 16:43 (d68): versjon 0.9.68, `2d9eca0e` på `claude/freeform-20261112`

Editor BUILD 0, selvtest OK (5296 kontroller), regresjon PASS 252, mottakerprøven (hele avviksflyten) PASS, pakket, røyktestet og installert. Tilbakerulling: d67 (`b2db7eb4`). Ledig disk etterpå: 121 GB. Ikke spilt av Tom.

- **Avviksflyten (→ M3, Tom etter d67):** ANOMALY DETECTED → RECORD-fanen: START RECORDING, RETAIN TAKE / RECORD REFERENCE 8 s → spolebåndet: MARK IN/OUT eller to klikk på båndet, REFERENCE, RETAIN → OPS → pakke → perm. Avslag sier hvorfor.
- **Spilløkka etter kritikerrunden (Tom: «gjør som du anbefaler»):** peilingen er siste side i avvikspakken; nattevakt (kort 3 rundt 01:30) og tett kveld; bevismappene gir kartmerke, ekstra peiling og timer; rent-opptak-bonus bare for egen himmelfiks, og nøyaktig arbeid gir trangere sirkel; avviket kan komme på pulsaren eller nattevakta fra dag 15; Ward varsler etter første og andre natt med timer uten forklaring (regelen uendret).
- **Lyd:** Toms søkelyd følger nærheten på ACQUIRE og TUNE; byens siste jazzspor ute; vindmøllas knirk bærer 240 m og er halvert tett på; ARRAY pulserer ikke før peking.
- **Verden:** San Isidro er misjonskirke av Colonial Convent-delene (gåbar, bakdør mot kirkegården; den hvite kirka er reserve uten pakken); gjemmestedets grå boks under pultene er skjult.
- **Kjent:** RECORD-panelets kolonner flyter sammen, en etikett på spolebåndet er kuttet; pakkesiden med peilingen er ikke sett i motoren; gjerdet Tom møtte ved Baca-vindmølla er ikke funnet i dagens kode (ingen tegnet der); med deler i hånda går reparasjonsmålet foran nattevaktbeskjeden 20:30–01:00.

## Tidligere: installert 13. november kl. 13:26 (d67): versjon 0.9.67, `b2db7eb4` på `claude/freeform-20261112`

Editor BUILD 0, selvtest OK (5246 kontroller), regresjon PASS 251, pakket, røyktestet og installert. Tilbakerulling: d66 (`a756625b`). Ledig disk etterpå: 125 GB. Ikke spilt av Tom.

- **Mottakeren (→ M3):** fanen som holder neste steg, pulserer rolig og har en stjerne (ARRAY, ACQUIRE, TUNE, RECORD, DATA); START RECORDING pulserer på TUNE; DAILY WORK på OPS får stjerne når neste steg er der. Med rolige blink står fanen fast markert. Ikke sett pulsere i spill ennå.
- **Musikk:** fem rolige ambient-miks (Third Shift, Dry Lake, Vacancy, Grey Hour, Standing Wave) i nattens, motellets og morgenens lister. Ikke hørt i spill.

## Tidligere: installert 13. november kl. 12:46 (d66): versjon 0.9.66, `a756625b` på `claude/freeform-20261112`

Editor BUILD 0, selvtest OK (5238 kontroller), regresjon PASS 251, pakket, røyktestet og installert. Tilbakerulling: d65 (`13430204`). Ledig disk etterpå: 121 GB. Ikke spilt av Tom.

- **Mottakeren (→ M3):** ACQUIRE er et himmelkart der spilleren finner området antennene peker på (peilelinjer, sikte, lås), deretter TUNE; ni nye lyder. Sakene vises uten nummer. Gjentakelsesprøven er fjernet fra alle tre sakene (Tom).
- **Bevismapper trinn 1 (→ M3, M4):** bevis logges der det tas, UNKNOWN 1–5 i notatboka og i permens UNKNOWNS; nøytrale bildetitler på OPS.
- **Verden:** gjerdet langs motorveien er borte; kuene høres bare ved gården (svakt ved SARO under hendelser); verksteddøra på bensinstasjonen åpnes og lukkes; kaffemaskinen snudd, lavpoly-trakter og gammel stol byttet (felles modellkatalog).
- **Musikk:** jazzen og nattpianoet (Cylinder One) ute; steelgitar, synth og gamle plater inne; fire egne miks av 80-tallsloopene; Toms Intro Drive.
- **Story (→ M8):** egen stasjonsvogn og radio med stemme på kjøreturen er tilbake, med Intro Drive fra starten. Ikke prøvd i spill.
- **Kjent:** rulledørens håndtak og hengelås henger igjen nederst når verksteddøra er oppe (krever egen del i modellen); Uuriter-sporenes lisens spriker (side CC BY 4.0, filmerker BY-NC-SA) og loop-pakkens vilkår må bekreftes før offentlig utgivelse; de gamle bytrim-meshene ved bensinstasjonen mangler i pakken (også i d65).

## Tidligere: installert 13. november kl. 09:44 (d65): versjon 0.9.65, `13430204` på `claude/freeform-20261112`

Editor BUILD 0, selvtest OK (5134 kontroller), regresjon PASS 251, pakket, røyktestet og installert. Tilbakerulling: d64 (`1e9a3964`). Ledig disk etterpå: 120 GB. Ikke spilt av Tom.

- **M1:** fjerde naturlige rundtur ga 23 netter uten én tom natt (1–4 lagt merke til per natt); reserven åpner kl. 02 og har alltid noe som passer der spilleren er; nattsummen teller møter fra alle systemer.
- **M7:** innholdet er spredd over 30 dager (hendelser låses opp uke for uke, stasjonsfilene til dag 24, sene saker åpner senest dag 12/15/18, fjerde store natt dag 23–26, jobbkort roterer per uke). Faren og regelen for å bli borte er ikke endret (Tom avgjør).
- **M2–M5:** skikkelsen på åpen mark venter lenger når spilleren huker med lykta av; en forstørrelse fra negativet kan registreres på OPS; kirkegården er hendelsessted med et funn; måne og sand avgjør hvor langt de små ser.
- **Ellers:** Reyes' notatbok som spor gjennom måneden, San Isidro-kirkegården bak kirken (Cosmos-gravminner, utenfor Git), fototeksturer i Caliche, besøk på gården slutter senest kl. 06.
- **Utviklerlek (bare F10):** bølgeskyting ved SARO med egen karabin, HUD og lyder. Sett i automatiske kjøringer på bølge 1 og 2; resten er kodet, ikke sett. Lydene er ikke hørt av noen.
- **Lærdom:** maskinen gikk i hvile 05:22–08:41 (30 minutter uten tastetrykk). Skift starter nå med `systemd-inhibit`, se nattskift-skillen.

## Tidligere: installert 13. november kl. 01:34 (d64): versjon 0.9.64, `1e9a3964` på `claude/freeform-20261112`

Ikke merget (PR #514 åpen); rask levering. I tillegg til d63: kartet viser saksforsøk og logger, gjort arbeid strøket over, tegnforklaring; hinderlista uten falske treff; SARO med Toms fototeksturer (blokkhud ute, østfløyen, kontorsettet); ingen tomme netter (en liten hendelse ved spilleren kl. 03 når ingenting er merket); Free100-gange for sheriffen bak `-S47Free100=walk,idle` (standard uendret); 14 rettinger etter kritikk (bl.a. lys på bilen etter alien, bilpanelet med pakke, peilegrensen). Selvtest 5041, regresjon PASS 251. Tilbakerulling: d63 (`ac5663cd`). Ikke spilt av Tom.

## Tidligere: installert 12. november kl. 22:37 (d63): versjon 0.9.63, `ac5663cd` på `claude/freeform-20261112`

Ikke merget; rask levering. Freeform (Story står på vent): avviksjobben strømlinjeformet (ANOMALY DETECTED → opptak → spolebånd → bekreft på OPS → print → perm), ny perm i arkivrommet, peilesirkelen klar rød og blir stående til stedet er sjekket, musepekeren på kartet, tanker midt på og glir bort + flere anledninger, stedskort, TV-ens sign-off med ekte nasjonalsang (US Navy Band), F10 lukker seg ikke lenger, biloppbevaringen viser hva som er i bilen, aliens undersøker en bil på tomgang; bakken og Cosmos-lekeplassen ved skolen (fra d62) er med. Selvtest 5019, regresjon PASS 250. Tilbakerulling: d62 (`e63eea04`). Ikke spilt av Tom.

## Tidligere: installert 12. november kl. 20:04 (d62): versjon 0.9.62, `e63eea04` på `claude/story-drive-20261112`

Ikke merget (PR #513 åpen); rask levering. Innhold i tillegg til d61: bakken flates og graves ut der et bygg ber om det (`S47GroundEdits`, bakt i terrengmeshen) – skolens kjellertrapp og lysgraver er åpne; Cosmos-lekeplassen ved skolen (ni deler, lastes hvis den finnes, aldri i Git). Gåprøve 65/65, selvtest 4965, regresjon PASS 251. Tilbakerulling: d61 (`fd5a625b`). Ikke spilt av Tom.

## Tidligere: installert 12. november kl. 19:05 (d61): versjon 0.9.61, `fd5a625b` på `claude/story-drive-20261112`

Ikke merget (PR #513 åpen); rask levering (pakket, røyktestet, installert). Innhold: Story starter 17:20 i bilen mot SARO (radio, valgfri Mesa med Freeforms kasse, ankomst, overlevering) og har alle tre akter (natt: jakt, sheriff, spor og stjernehull, antennefelt, rom 6; morgen: telex, besøk, Ward, slutten); rettet at Story-startede hendelser ble avvist; d60-funn: rennende kran i løkke, tastene i bilen, 24-timersklokke; skolen: usynlig vegg fjernet, gåprøve 65/65, rekkverk ved trappa, kjellervinduer. Selvtest 4961, regresjon PASS 251. Tilbakerulling: d60 (`fc1e0fab`). Story-aktene er ikke spilt gjennom.

## Tidligere: installert 12. november kl. 17:10 (d60): versjon 0.9.60, `fc1e0fab` på `claude/story-on-freeform`

Ikke merget (PR #512 åpen); rask levering (pakket, røyktestet, installert). Innhold: natta 11.–12. og dagskiftet 12. november: saksløkken i naturlig natt, strømvalget (materen låses, aggregat eller reparasjon med risiko ved sabotert trafo, fylkets mannskap etter 180 spillminutter), 25 terminalhint, gårdshuset og stedene gir saksspor, skikkelse fra vinduet og egne notater, rørgnist, østfløyens bryter, stasjonsfiler, HUD-frekvens, Story steg 5–6, bensinstasjonen med fototeksturer, skolen V2 i Caliche med lekeplass. Selvtest 4934, regresjon PASS 251, naturlig natt med kortspilleren. Første pakkeprøve krasjet fordi grafikkminnet var fullt etter sju dager uten omstart (d59 krasjet likt); bestått etter omstart. Tilbakerulling: d59 (`381fc28c`). Ikke spilt av Tom.

## Tidligere: installert 11. november kl. 15:27 (d59): versjon 0.9.59, `381fc28c` på `claude/story-on-freeform`

Ikke merget; rask levering (pakket, røyktestet, installert). Innhold: Story steg 1 (NEW STORY er en Freeform-økt med hele Freeform-verdenen, merket STORY, uten historie ennå) og tenningslås med tomgang og frontlys (K / Y). Selvtest 4764 (st55), regresjon PASS 251, journey 59, inworld 77, evidence 114. Tilbakerulling: d58 (`f16655f0`). Ikke spilt av Tom.

## Installert 11. november kl. 10:16 (d58): versjon 0.9.58, `f16655f0` på `claude/day-20261111`

PR #510 merget til main av Tom. Pakket, røyktestet og installert. Innhold: arbeidet etter d57 (oppmerksomhet som forklarer seg selv, sabotasje som varierer, pakkeslipp med fall og dunk, Dales tekst). Selvtest 4764 (st53), regresjon PASS 251. Tilbakerulling: d57 (`168af36f`). Ikke spilt av Tom.

**Linux-testutgave 11. november** ([release](https://github.com/Tombonator3000/SIGNAL-47/releases/tag/playtest-linux-2026-11-11), [kvittering](../Evidence/UnrealDeliveries/LINUX_RELEASE_2026-11-11.md)): samme kilde som d58, kokt for seg uten de tre lokale tredjepartsklippene (Unarius-TV og alien_interference). Pakket matrise 112/112, Freeform-reisen 59, utpakket fra ZIP og startet gjennom Play.sh (selvtest 4764, tittel 0.9.58). Ikke prøvd på en annen PC.

## Tidligere: installert 11. november kl. 06:19 (d57): versjon 0.9.57, `168af36f` på `claude/day-20261109`

Pakket, røyktestet og installert (selvtest OK, 4756 kontroller). Tilbakerulling: d56 (`e12603e5`). Disk etterpå: 122 GB (d53-, d54- og d55-pakkene og generert `Saved/StagedBuilds` + `Saved/Cooked` ryddet; neste pakking koker derfor fra start). Ikke spilt av Tom.

Nytt siden d56 (kritikk av dørsløyfen, 6,5/10): under jakt blir du tatt hvis du går ut døra du hørte noen rasle i (steg 3 sier «Not that one.» når bygget har to dører); taket og gulvet (steg 4–5) har egne tanker og skritt over deg, og gulvtonen har en 92 Hz-deltone som høres på små høyttalere; lysfarger, sted i taket og tanker varierer fra natt til natt; kort toning mot svart før kuttet; strobens laveste nivå hevet (mindre lysforskjell, fortsatt høyst 2,5 blink i sekundet).

Kontroll: regresjon PASS 251; first og sky PASS.

**Etter d57 på grenen (testet i editor, ikke installert):** oppmerksomhet som forklarer seg selv (Dale: interessen går over etter noen dager; tanke når besøket gir opp; hver sabotasje peker på lysrør i par ved butikkdisken i Caliche), sabotasjetypen trekkes per natt uten gjentakelse og med to tekstvarianter, og en sluppet pakke blir ikke lenger hengende i lufta ved pumpen (faller og dunker). Selvtest OK 4764, regresjon PASS 251, mail PASS 38. Hele testrekka er nå grønn: `-S47FreeformJourneyTest` PASS 59 etter pakkerettingen og to testrettinger ved S-03-skapet (ett trykk åpner luka, ett setter reléet).

## Tidligere: installert 11. november kl. 05:25 (d56): versjon 0.9.56, `e12603e5` på `claude/day-20261109`

Pakket, røyktestet og installert (selvtest OK, 4754 kontroller). Tilbakerulling: d55. Disk etterpå: 127 GB (d52-pakken ryddet). Ikke spilt av Tom.

Nytt siden d55 (tredje kritikk av første uke, 7/10): dyrevarsler fra dag 3, Dales hint på dag 3 kommer også om det aldri blir stille, én stor ting per natt gjelder nå dørsløyfe, jakt, besøk og landing, tvungen landing tidligst natt 5, roen etter fare har tre varianter (også Dales linje), svakt hundebjeff langt borte etter oppmerksomhetstegnet, og hulens port svarer med lyd når ingenting skjer.

Kontroll: regresjon PASS 251; files, menu, tv, service, wear, dusk, ictl, ictlearly, mail, spine, capacity PASS på d55-koden; in-world (77) og evidence (114) PASS kjørt alene etter testrettinger. Kjent: `-S47FreeformJourneyTest` stopper på pakkefysikk (steg 4).

## Tidligere: installert 11. november kl. 04:21 (d55): versjon 0.9.55, `05a54edb` på `claude/day-20261109`

Pakket, røyktestet og installert (selvtest OK, 4749 kontroller; ingen materialadvarsler). Tilbakerulling: d54. Disk etterpå: 127 GB (d51-pakken ryddet). Ikke spilt av Tom.

Nytt siden d54: nattens spillertekster gjennomgått (Dale uten sammentrekninger, tydeligere dørsløyfe-tanker), skritt på taket og S-03-feilen i trinnvise manus, OPS-navigasjonstesten grønn igjen.

Kontroll: regresjon PASS 251; first, opsnav, casefield, sky PASS. Kjent: `-S47FreeformJourneyTest` stopper på pakkefysikk (steg 4), som før i dag.

## Tidligere: installert 11. november kl. 03:27 (d54): versjon 0.9.54, `1b347bcd` på `claude/day-20261109`

Pakket, røyktestet og installert (selvtest OK, 4725 kontroller; ingen materialadvarsler). Tilbakerulling: d53 (`f2e9f55d`). Disk etterpå: 127 GB (d50-pakken ryddet). Ikke spilt av Tom.

Nytt siden d53 (andre spillkritikk av første uke, 6,5/10): jakt og dørsløyfe først fra natt 4, Dales hint bare i stille øyeblikk og med nøytral ordlyd på dag 3, dyrevarsel fra dag 4 med avstand til falske alarmer, én stor ting per natt, tre varianter av banke-tanken (bare nær døra), lærte regler betaler som feltnotat.

Kontroll: regresjon PASS 251; first, dusk, service PASS.

## Tidligere: installert 11. november kl. 02:54 (d53): versjon 0.9.53, `f2e9f55d` på `claude/day-20261109`

Pakket, røyktestet og installert (selvtest OK, 4714 kontroller; ingen materialadvarsler). Tilbakerulling: d52 (`8b0750c0`). Disk etterpå: 127 GB (d49-pakken ryddet). Ikke spilt av Tom.

Nytt siden d52 (etter en spillkritikk av første uke, 5/10): nye ting slippes gradvis inn (falske alarmer dag 2, dyrevarsel dag 3, dørsløyfe dag 4), flere falske alarmer inne og kjøleskapet høyst én gang i uka, stillhet som ikke kuttes av en kortere, sjeldnere dyrevarsel og iblant uten noe etter, lettelse som varierer etter hvor man er, Dales regler tidlig i uka, advarsler tidligere, rykter om hulen, første jakt hver uke ender i dørsløyfen, vitnebonus $8.

Kontroll: regresjon PASS 251; first, dusk, casefield PASS.

## Tidligere: installert 11. november kl. 02:03 (d52): versjon 0.9.52, `8b0750c0` på `claude/day-20261109`

Pakket, røyktestet og installert (selvtest OK, 4697 kontroller; ingen materialadvarsler). Tilbakerulling: d51 (`cefe6d8f`). Disk etterpå: 127 GB (d48-pakken ryddet). Ikke spilt av Tom.

Nytt siden d51: rommets skjermer viser siste side og framdrift; trip camera fanger landinger og skikkelser og bildene har overvåkningspreg (D46-13); skiftloggen viser faktisk beløp; sporbok på CASE BOARD; veggvakt for WORLD-04 med F10 «SARO wall check»; kantstein bare mot asfalt.

Kontroll: regresjon PASS 251; service, casefield, ictl, first PASS.

## Tidligere: installert 11. november kl. 01:11 (d51): versjon 0.9.51, `cefe6d8f` på `claude/day-20261109`

Pakket, røyktestet og installert (selvtest OK, 4688 kontroller; ingen materialadvarsler). Tilbakerulling: d50 (`030f3b66`). Disk etterpå: 127 GB (d47-pakken ryddet). Ikke spilt av Tom.

Nytt siden d50: gjemme seg under pulten i kontrollrommet og arkivbordet, vitneutsagn i notatboka som betaler med eget bilde, folkas dagsvaner i Caliche, rettinger etter kritikken (falske alarmer med avstand, lettelse bare om natta, regelbruddet tydeligere, hulen høres kortere, seks slags dagsspor).

Kontroll: regresjon PASS 251; first, sky, dusk, casefield PASS.

## Tidligere: installert 11. november kl. 00:12 (d50): versjon 0.9.50 på `claude/day-20261109`

Pakket, røyktestet og installert (selvtest OK, 4671 kontroller; ingen materialadvarsler). Tilbakerulling: d49 (`9f8ed0ba`). Disk etterpå: 127 GB (kandidatpakkene d45 og d46 ryddet for plass). Ikke spilt av Tom.

Nytt siden d49: falske alarmer, lettelse etter fare, ett uforklart spor om dagen, mål på tre nivåer i notatboka, regelen som læres og brytes én gang (Pale), PHOTO-02/GAMEPLAY-04, hulen the Breather i Caliche.

Kontroll: regresjon PASS 251; first, sky, files, casefield, dusk PASS.

## Tidligere: installert 10. november kl. 23:05 (d49): `9f8ed0ba` på `claude/day-20261109`

Versjon 0.9.49. Pakket, røyktestet og installert (selvtest OK, 4607 kontroller; ingen materialadvarsler). Tilbakerulling: d48 (`d6b9679a`). Disk etterpå: 124 GB. Ikke spilt av Tom.

Nytt siden d48: dørsløyfen på SARO (N1110-6), dørsløyfen under jakt med flomlys, strobe (maks tre blink i sekundet) og farger på SARO, i gårdshuset og i rom i byen (N1110-7), fire hendelser i trinnvise manus (horizon_figure, figure_near, landing, car_light), rettinger etter kritikken.

Kontroll: regresjon PASS 251; first, sky, service, mail, dusk, casefield PASS.

## Tidligere: installert 10. november kl. 22:00 (d48): `d6b9679a` på `claude/day-20261109`

Versjon 0.9.48. Pakket, røyktestet og installert (selvtest OK, 4532 kontroller; ingen materialadvarsler). Tilbakerulling: d47 (`d44bc8b3`). Disk etterpå: 129 GB. Ikke spilt av Tom.

Nytt siden d47 (nattskift, TODO «Nattskift 10.–11. november»): oppmerksomhet og sabotasje (stirrer man for lenge eller plager dem, kommer advarsler, sabotasje og til slutt besøk på SARO), kameramomenter (øyne i vinduet, skikkelse i lyktestrålen, lys over antennene), stillhet før og flimmer under, dyr som varsler, lysrør som går to og to ved sabotasje med nye rør å kjøpe, batteribytte i lykta, Caliches historie i spillet (avis, skilt, dineren, hulebrosjyre, nattradio, stasjonsfil 09), rettinger etter skrekk-kritikken.

Kontroll: regresjon PASS 251; first, sky, files, dusk PASS.

## Tidligere: installert 10. november kl. 20:31 (d47): `d44bc8b3` på `claude/day-20261109`

Versjon 0.9.47. Editor BUILD 0, pakket, røyktestet og installert (selvtest OK, 4422 kontroller; ingen materialadvarsler). Tilbakerulling: d46 (`ebe038ad`). Disk etterpå: 134 GB. Ikke spilt av Tom.

Nytt siden d46 (TODO «Toms ønsker etter d46», D46-1..28): avisbilde fra verdenen, pinboard bort i Freeform, første døgn med flere hendelser og cliffhanger kl. 00:41, mer vær, tanker på skjermen, kaffe og søvn, hendelsesmanus i JSON, ny jeep med frontrute og trip camera-modell (Fable), versjon på startskjermen uten sted og dato; romvesentyper med egne signaler, receiver-fanene og referanser som teller, vindmølla på dag 1, hendelseslogg i notatboka, nytt CASE BOARD og PHOTOGRAPHS, skjermene fyller mer av glasset, mykere UFO-lys med datostempel på bildene, bildeutbetaling for alt rart, ballongen med modell, blinker og belønning, trip camera på kartet, musepekeren holdt i vinduet.

Kontroll: regresjon PASS 251; trinnprøvene ictlearly, mail, first, service, wear, dusk, sky, files, ictl, spine PASS. `-S47OpsNavigationTest` stopper på at ORIGINALS-fanen ikke er unik (testoppsett). Lyd og nye effekter er ikke hørt eller sett av Tom.

## Tidligere: installert 10. november kl. 16:47 (d46): `ebe038ad` på `claude/day-20261109`

Editor BUILD 0, pakket, røyktestet og installert (selvtest OK, 4297 kontroller; ingen materialadvarsler). Tilbakerulling: d45 (`d99bd64f`). Ledig disk etterpå: 124 GB. Ikke spilt av Tom.

Nytt siden d45: Toms 29 funn fra testingen av d45 (TODO «Toms testfunn i d45», D45-1..29): roligere CRT, sikte og tikk på tracking, kontrollopptak rett etter opptaket og ny reel-front, vedlikehold med valgfri rekkefølge og røde lamper, peilelapp med ring på kartet og NOW-liste etter viktighet, naturlige tekster, aggregatlyd og skurring i stedet for «wah wah», sterkere gatelys, mørkerom med rødlys, butikkliste i bånd, levende array-tall, lader på kommoden, Bodycam 1986, Tall One og musikk som går over i skrekk, Caliche Ledger som ekte avis med klikkbare steder, mer på natt 1, geigerklikk, glør og røyk ved brente ringer, alien-bobblehead på dashbordet, Cosmos-gjerdet og Cosmos-fotsteg. Private filer (gjerde, bobblehead, røyk, fotsteg) er utenfor Git.

Kontroll: regresjon PASS 251; trinnprøvene first, sky, files, tv, service, wear, dusk, ictl, ictlearly, mail, casefield, spine, capacity PASS. Kjente testproblemer står i TODO. Nivåer på lyd er målt, ikke hørt.

## Tidligere: installert 10. november kl. 12:40 (d45): `d99bd64f` på `claude/day-20261109`

Editor BUILD 0, pakket, røyktestet og installert (selvtest OK, 4159 kontroller). Tilbakerulling: d43 (`7d1ae9ec`). Ledig disk etterpå: 130 GB. Ikke spilt av Tom. Kandidaten d44 (`f4e86536`) ble stoppet av leveringstesten: kommoden i gangen fikk grått standardmateriale i pakket spill, fordi modellens materiale bygger på motorens glTF-standard, som ikke er merket for Nanite. En slik prop tegnes nå uten Nanite (`d99bd64f`).

Nytt siden d43 (Toms retteliste FIX10, se TODO):
- CRT-skjermene og spolebåndet har fått liv og lyd, OPS har PHOTOGRAPHS, og array-PC-en har en drivprøve (FIX10-1).
- Nødaggregatet tar over når nettet faller, og åtte stasjonsfiler ligger under OPS / RECORDS (FIX10-2, 3).
- Første start ved postkassen: velkomstbrevet åpnes med en gang, nøklene ligger der, stasjonen er låst og mørk, og walkie-talkien og opptakeren ligger på kommoden i gangen (FIX10-4, 8).
- TV-ene: én kanal, bryter, sendeslutt med flagg og nasjonalsang, forstyrrelser ved møter (FIX10-5).
- F10-menyen i to felt med søk og «Used last» (FIX10-6).
- Uhyggelag under møter fra det kjøpte lydbiblioteket (FIX10-7), med lavere nivå etter kritikerrunden.

Kontroll på `f4e86536`: regresjon PASS 251, trinnprøvene first, sky, files, menu og tv PASS. På `d99bd64f`: selvtest 4159 OK og first PASS.

Kjente svakheter: se FIX10-10 i TODO; i tillegg gjelder svakhetene under d43.

## Tidligere: installert 10. november kl. 06:40 (d43): `7d1ae9ec` på `claude/day-20261109`

Editor BUILD 0, pakket, røyktestet og installert (selvtest OK, 4116 kontroller). Tilbakerulling: d42 (`84510b26`). Ledig disk etterpå: 142 GB. Ikke spilt av Tom.

Nytt siden d42: under den store natta høres Dales replikker også fra walkien som ligger igjen på pulten, når spilleren er i SARO-bygget og ikke har tatt den med. Før falt alle replikkene bort, også «Get outside and look south of the station» (testspilling inne, natt 2). Replikkene for runde 2 og 3 og de nye linjene er tekst med apparatets lyd; Dales stemme er ikke spilt inn for dem.

Kontroll av d42 gjelder fortsatt koden under: månedsprøvene routine og cases PASS på `84510b26`. På `7d1ae9ec` (d43): månedsprøvene investigator (431 kontroller) og taken (424) PASS, og testspilling med spiller ute natt 15–24 uten feil (27 hendelser startet, 22 merket, stor natt runde 3 sett natt 18).

Kjente svakheter: en landing som holdes igjen av en annen, mister ventetiden ved lasting midt i natta; meldingen om en sett landing kan komme to ganger; relieftabellen har et sprang på 53 m i ytterkanten (TERRAIN-01, ikke rørt); en spiller som blir inne, har lite å merke natt 1 og 3; feltbesøk kommer omtrent annenhver natt for en spiller som står ved gården.

## Tidligere: installert 10. november kl. 05:39 (d42): `84510b26` på `claude/day-20261109`

Editor BUILD 0, pakket, røyktestet og installert (selvtest OK, 4116 kontroller). Tilbakerulling: d41 (`f2ca5e72`). Ledig disk etterpå: 147 GB. Ikke spilt av Tom.

Nytt siden d41, funnet i automatisk testspilling med en spiller som står ute fra kl. 21 (natt 5–14):
- En utpekt landing kommer nå aldri før midnatt. I d40 og d41 kunne den komme om kvelden når den var trukket for kvelden (sett kl. 22:34 natt 6).
- Feltbesøket på jordet venter på netter som eies av den store natta, og kommer etter nattens utpekte landing. Før tok det plassen til begge (natt 10 og natt 13).
- Samme spilling: 22 hendelser startet og 18 merket på ti netter, første merket mellom 22:15 og 00:16, utpekte landinger sett natt 6, 9 og 13, stor natt sett natt 10. Feltbesøk fem av ti netter for en spiller som står ved gården.

## Tidligere: installert 10. november kl. 04:11 (d41): `f2ca5e72` på `claude/day-20261109`

Editor BUILD 0, pakket, røyktestet og installert (selvtest OK, 4116 kontroller). Tilbakerulling: d40 (`7c26148b`). Ledig disk etterpå: 152 GB. Månedsprøvene routine og cases besto på `219a46c5`, ikke på endelig commit. Ikke spilt av Tom.

Nytt siden d40:
- Dale har egne replikker i runde 2 og 3 av den store natta (16 nye, uten opptak, vises som tekst). Runde 3 («stigningen», natt 18) er kjørt i automatisk testspilling.
- En utpekt landing som står på bakken, tar ikke lenger trekkvinduet fra andre hendelser, og flyttes langs peilelinja når spilleren står for nær.
- Mateledningen faller ikke ut på netter med ledetråd eller stor natt. Sett i testspilling natt 15–25: to feil, begge på netter uten ledetråd.
- Skriverens linje om natta følger kveldskartet (tidligst kl. 19). Før kom den nesten aldri, fordi kartet tas før kl. 20.
- Lappen om i kveld og saksprøvene sier det samme som reglene (takprøve: ett minutt i kontrollrommet i vind som referansen; hoppet tid teller ikke).

Kjente svakheter: lagring og lasting mens en utpekt landing står, nullstiller tiden andre hendelser ble holdt tilbake. Kortspilleren i testene går aldri ut, så «sett» og feltpenger er ikke målt.

## Tidligere: installert 10. november kl. 02:38 (d40): `7c26148b` på `claude/day-20261109`

Editor BUILD 0, pakket, røyktestet og installert (selvtest OK, 4112 kontroller). Tilbakerulling: d39 (`17e11f59`). Ledig disk etterpå: 157 GB. Månedsprøvene routine og cases besto på `148151bb` pluss tekstpatchen, ikke på endelig commit. Ikke spilt av Tom.

Nytt siden d39 (nattskift 9.–10. november):
- [Sammenfletting](../Research/Gameplay/SAMMENFLETTING_2026-11-09.md) trinn 2–5: nattark med tre linjer (penger, åpnet, Ward), funn åpner varer, Ward krever én sak med noe hentet ute, sakene velges før prøven vises og ett spor stemmer alltid, store netter også i uke 2 og 3 (ubrukte varianter, nye steder), regelrettingene, glimt fra SARO-vinduene og Earl/CB som nevner natta.
- Utpekt landing står tent på bakken 180–360 s, letter når spilleren nærmer seg (300/200/120 m etter tidsnivå), kan ses fra vinduene. Den kunne likevel komme før midnatt når den var trukket for kvelden; rettet i d42. Sett i automatisk testspilling natt 6 og 9; kortspilleren ser ikke ut, så «sett» er ikke målt.
- Stor natt i uke 2 kjørt i testspilling (natt 9, «fallet» ved den tørre bekken, 1625 m). Dales replikker er de samme som i uke 1; egne replikker ligger som patch.
- UFO-lys større med fargeblink og størrelsesblink; dempes av innstillingen for rolige blink.
- Feltpengene heter «field allowance» overalt; ukearket viser taket.
- Småpunkter: PT-MAIL, MOON-DARK, PT-TONIGHT-NOTE, WARD-PHONE, tørt aggregat ødelegger prøve, kort som ikke tas faller ut kl. 08.

Kjente svakheter: en landing som står, holder andre bakkehendelser tilbake (opptil 1,5 spilltime); mateledningen faller ofte ut (natt 5, 8, 10, 12 i testspilling) og stopper peilingen til den er reparert.

## Tidligere: installert 9. november kl. 22:15 (d39): `17e11f59` på `claude/day-20261109`

Editor BUILD 0, pakket, røyktestet og installert (selvtest OK, 4073 kontroller). Tilbakerulling: d38 (`53cfda05`). Ledig disk etterpå: 127 GB. Kandidatpakkene d30–d35 er overflødige og kan ryddes ved neste samlede kjøring.

Nytt siden d38 (ikke spilt, bare selvtest):
- [Sammenfletting](../Research/Gameplay/SAMMENFLETTING_2026-11-09.md) trinn 1: nattens hendelse (landing, kadaver, savnet, bobil, sjåfør) får stedet sitt trukket på forhånd, pulsarkortet viser avvik den natta, og peilelappen peker på det stedet.
- Saksprøver: planlagt mottakerprøve kan avbrytes fra saksbrettet, ødelagt prøve står som TEST SPOILED på raden, saksjobben blir stående i lista på senere dager, tydeligere meldinger.

## Tidligere: installert 9. november kl. 20:30 (d38): alt etter d37, `53cfda05` på `claude/day-20261109` (PR #510 mot `main`)

Bygget og selvtestet kl. 19:03 på `d9c7309e` (editor BUILD 0, selvtest 4055/4059; de fire feilene er rettet i `2010d8e8`, men ikke bygget). Syntakssjekk av alle endrede C++-filer er ren. d38 pakket, røyktestet og installert 20:30 etter Toms beskjed (`53cfda05`). For å nå diskreserven ble pakkene fra tre mislykkede kandidater slettet (d34-failed-mem, d34-failed-2 og d38-failed-2); bevisfilene er beholdt. Tilbakerulling: d37 (`2c88bf9f`).

Nytt siden d37 (ikke spilt):
- Nattradio på 1420 fra 20 til 04, og CB bare i bilen.
- Spilløkka trinn 3–4: samme minutt på telexen, og magnetometerets historie.
- Ukesak uke 1, patch 1–3: eier, krok, døra, lyset, lydene, bilen, tanker og Dale.
- Meldte steder gir alltid et funn, og den store natta eier natta.
- Porten ved gården.
- Bilene ved SARO er fjernet, og S-03 er dekket.
- Én melding om gangen, og bilhintet kommer én gang.
- Notatboka: NOW som TONIGHT, dokumenter uten dubletter, og WHO & WHAT med skriblerier.
- Den store natta er myk og kan ikke overses.
- Generatoren startes ute, og rampa på SARO er rettet.
- Jevn vignett, og ingen pust i loop etter bortføring.
- Krasj etter lang pause er rettet (lydhendelser).
- Nordic og Cosmic i F10.
- Tastehint følger kontrolleren.
- Kritikk 9 er rettet.
- Støvvirvelen, sheriffbilens lys og øyeglimtet er rettet.

Krever editoren før neste pakke: `Tools/sarofixes/prepare_cpu.py` (g55 og g60 for hylla), Blender og import av døra til fôrskjulet (`Tools/farmbuildings/README.md`), og staging av skjullydene (`prepare.py --stage`).

## Tidligere installert 9. november kl. 17:03, dagskift: Toms testfunn fra d36, by med dagsplan og nye hus, saker og telex, spilløkka trinn 1–2, Dales nye stemme

`2c88bf9f` på `claude/day-20261109` (PR #510 mot `main`). Selvtest 3843 (editor), livsprøve 72, regresjon 251, postprøve 35, månedsprøver routine, investigator, taken og cases PASS. Pakken er testet og installert med røyktest. Bilderunder (F10): Town day 11/11, SARO fixes 28/28, World fixes 19/19, Tripo new 23/23, Farm lights 15/15, First big night 15/15, Looks 39/40 (lyktefot rettet etterpå). Tilbakerulling: `d36` (`5ed456ba`) og `d35`.

Nytt: gatelys som lyser fra armaturet og synes på avstand (også STATION 01); lys i låven, på tunet og i gårdshuset; SARO-rampe, stier, gang, arkivrom, brytere og Dales lys; månen med NASA-tekstur; steiner snudd; fjernt fjellmateriale; telefonautomaten ved bensinstasjonen; nådeperiode i sanden, synlig bil etter tauing og Saucer Rock; hunden og bilene ikke grå; byen har dagsplan, fire nye hus og åtte figurer med egne animasjoner; lyktene på antennefeltet byttet; saksbrett med neste steg, resultatark og RULED OUT, første sak åpnes ved registrering, telex som rives av, TONIGHT-lappen; peilelapp fra avvik og sak 8 OUT ON THE LAND; Dale med oppdiktet stemme (139 replikker), Kinski, bacall, price og lynch fjernet; kritikk 6–8 rettet. Ikke spilt av menneske; lyd ikke hørt.

## Tidligere installert 9. november kl. 10:15, dagskift: M7 Freeform 1.0 (vurdering, kurve, første økt, lagring, økonomi), øyeglimt, UFO-lys, byger, fjell og bakke

`5ed456ba` på `claude/day-20261109` (PR stablet på #509). Selvtest 3524 i pakken og installert; regresjon 251, livsprøve 64, postprøve 35 (på `ea9e44a9`–`e48f987b`); F10: Eye glint 38/38, Sky lights 4/4, Weather and sleep 15/15. Tilbakerulling: `d35` (`d3a94124`) og `d34`.

Nytt: Wards vurdering dag 30 krever en sak ført gjennom (gjetning gir 0), tredje bortføring får følge morgenen etter, KEPT OPEN har følge i verden og egen sluttside, utfallet skjult til brevet er lest, fylkesinspektøren dag 22; nettene bygger seg opp mot vurderingen (uke 4 og finalen tettest, første uke stille inne); lyd før tekst og færre lyskuler med spor etter foto; første økt peker mot Ward-brevet og walkien, HUD-kort høyst 70 tegn; rutinelagring bare inne på SARO, LOG NOT FILED; tom tank og tauing koster, pumpa fyller, lykta må lades, to dyre kjøp fra dag 15; øyeglimt på alle aliens; UFO-lys 1,5x med skimring; byge med myk sky, virga og våt bakke; fjell med lagdelt stein (Poly Haven CC0) og uten oransje skorpeflater ved gården; motellkontorets gamle fasade kuttet bort; lomme med tre steiner; 44 tekstrettinger. Kritikk 5 (6–8/10, 16 funn) rettes etter Toms test. Ikke spilt av menneske; lyd ikke hørt.

## Tidligere installert 9. november kl. 08:06, nattskift: steinlokk, takstige, motorvei begge veier, motellets lykter

`d3a94124` på `claude/m6-20261109` (PR #509). Selvtest 3413 i pakken og installert; regresjon 251 og livsprøve 64 (på `bd323eb3`); F10 «Physics (M5)» 11/11, «Reach and skies (T16)» 31/32 (den røde er prøvens egen, rettet i samme bygg). Tilbakerulling: `d34` (`34c9751f`) og `d33`.

Nytt: steinen lokker en nysgjerrig liten bort; fast stige til takplaten på SARO (T16-11); UFO-møtet på motorveien går sør når det skal (T16-06); motellets lykter som cobra head; F10-gruppe som måler hvor langt man kommer fra gården (1–4 km til fjellfoten eller kanten i alle retninger, ingen usynlige vegger funnet). Ikke spilt av menneske; lyd ikke hørt.

## Tidligere installert 9. november kl. 06:46, nattskift: M6 utseende første runde, Toms testfunn, kritikk 4

`34c9751f` på `claude/m6-20261109` (lagt oppå `claude/m4-20261109`; ikke pushet da dette ble skrevet). Selvtest 3401 i pakken og installert; regresjon 251, livsprøve 64, postprøve 35 (på `0372c0c6`); F10 «Looks (M6)» 31/33. Tilbakerulling: `d33` (`da2b5ece`) og `d32`.

Nytt: originale cobra head-gatelykter på motorveien, i Caliche, på SARO-gården og ved gården (motellets står som før i d34); Dales vindu synes utenfra; trafoen med piggtråd, transformator nr. 2 og kollider på gjerdet; grunnmur under svevende bygg i Caliche; motell-tv med eget testkort i Freeform; ingen oransje kuler eller glorier ved lyktene; 40 usynlige bokser fra bydressingen tatt ut; ting på SARO flyttet ut av veggene; garasjeporten følger lagringen; walkie-talkien knitrer i stedet for å skrike; modemlyden stopper utenfor kontrollrommet; kalenderen på veggen; litt mer dis i SARO. Kritikk 4 (6–7/10, 13 funn) rettet. To kandidater ble stoppet før installasjon fordi pakket spill gikk over 15 GB; årsak funnet og rettet (`S47SaroClip::Vertices`). Ikke spilt av menneske; lyd ikke hørt.

## Tidligere installert 9. november kl. 04:34, nattskift: M4 folk og steder, M5 vær, tretthet og fysikk, kritikk 3

`da2b5ece` på `claude/m4-20261109` (PR #508). Selvtest 3389 i pakken og installert; F10: Town 16/16, Townsfolk 7/7, Visitors 8/8, Motel 6/6, Weather 13/13, Physics 10/11.

Nytt: midlertidige bokser for trailerpark, skole, Grange-hall og Baca; 1420 AM, Feed & Seed og suvenirsjappa med funksjon; fire byfolk som sladrer og kan forsvinne; Eloy Baca, Sky Watch og militæret (rydder synlig); motellnatt uten lagring; vær etter `S47Weather` (sandstorm, byge, dis) som stemmer med avisa; tretthet med kaffe og søvn; plukke, bære og kaste med støy som lokker; feltseng på SARO. Kritikk 3 (4–6,5/10, 35 funn) rettet. Kjent: steinlokket virker i selvtest, men ikke i F10-prøven; bygen er en første versjon. Ikke spilt av menneske; lyd ikke hørt.

## Tidligere installert 9. november kl. 01:33, nattskift: M1–M3, kritikk 2, HUD D, lagring på SARO

`16f33ecd` etter PR506. Selvtest 3275 i pakken, normalreisen, regresjon 251, livsprøve 64, postprøve 35; 154 uendrede Saved-filer. Tilbakerulling: `d31` (`ca0822e5`) og `d30`.

Nytt: hendelser hvor som helst (44 steder), alle 31 natthendelser, uro, geigerteller, M2 (walkie, CB, sniking, utstyrssvikt, nattlyder CC0, coyote og hund CC0, stress, batteri, bil som strander), M3 (detaljert USGS-kart med zoom, eksakt pil, antennenumre, oppdrag og hint; nattlogg; kassettspiller; sporbok på saksbrettet; forstørrer; ukerapport til Ward; post med postkasse, postbil, katalog og The Caliche Ledger). Kritikk 2 rettet (M1 rytme og fare til fots, tvetydige varsler, post og avis). HUD D (V4) med fem fargevalg. Lagring bare på SARO, autolagring ved avreise. Stemmenavn uten ekte personer. Tekstrunder: 243 rettinger. Ikke spilt av menneske; lyd ikke hørt.

## Tidligere installert 8. november kl. 10:40, kritikerrunden: spillbarhet, nattrytme, lys, gårdshus og Caliche

`ca0822e5` etter PR488 og PR489. Selvtest 2931 i pakken, regresjon 251, normalreisen alle faser, 146 uendrede Saved-filer. Tilbakerulling: `/home/tom/scratch-bm/Signal47-day-20261106/d30/candidate/Linux` (`e128479f`) og `d29` (`41d5dad9`).

To nye kritikere ga Freeform og verden 5/10. Rettet: magnetometer uten bortføring, én fare per natt også for lyset over bilen, fredet første natt, feltkamera som fanger det som skjer, vurdering etter poeng med ekte nedleggelse, ukesutgifter, varsel etter to bortføringer, «truck», lagringskort. Nattrytme: ingen tomme netter, feltfare omtrent annenhver natt ute, ny `roof_tick`. Verden: varm skumring, myk lommelykt, vindmølle og tank, lampehoder og isolatorer, kreosot langs tørrløp, lilla skumringsskyer, byens bakke mot sanden. Bygg: gårdshuset med dagslys, kalkpuss, panel, portal og nisjer; kontrollrom og korridor; plasser foran Caliche-byggene. Natt-standarden er Toms godkjente. Ikke spilt av menneske; lyden (særlig `roof_tick`) er ikke hørt; skyene og bybakken i siste runde er ikke sett i bilde.

## Tidligere installert 8. november kl. 04:36, Toms testfunn, Reyes-sporet, fremgang og rytme

`41d5dad9` etter PR485 og PR486, selvtest 2907 i pakken, 146 uendrede Saved-filer. Tilbakerulling: `/home/tom/scratch-bm/Signal47-day-20261106/d28/candidate/Linux`.

Etter Toms test 7. november: åpen slette uten gjerder langs veien, skumring med synlig bakke, fjellfarge fra flyfoto, kanten ved gården borte, UFO-formasjoner og forhåndsvisning, motorvei begge veier, Pale One i F10, lyskuler som droner, kalender med ekte dato, rettet dato under klokka, modemlyd, sidedør, takplate, roligere walkie-talkie, massivt lys utenfra med lyssøyler, levd kontrollrom med nytt gulv, ett gårdshus, ombygd generisk bil og SARO utvendig. Freeform starter 28. april 1986, med Reyes-sporet, Ward, Dale, vurdering etter 30 dager og nøklene; fremgang (peiling, steder, CB og 1420 AM, lyskaster, magnetometer og mer), døgnrytme, pris på tid, bortføring som koster, feltbesøk, bil og feller, F10 for alle hendelser, og ro etter fare med høyst ett farlig møte per natt. Prøvd i editor: selvtest 2907, regresjon 251, `-S47MenuPointerRelief`, normalreisen, `-S47ReyesTest`, `-S47FreeLifeTest`, lyskuler, en naturlig natt. Ikke spilt av et menneske, og lyd er ikke hørt. Kjent: gårdshuset er mørkt inne om dagen, SARO utvendig kan være for skittent, planter mot lav sol er for lyse, garasjeporten er stengt i Freeform, kinoens titting og to steder mangler lys i F10.

## Tidligere installert 7. november kl. 16:04, fjell, ny bakke, veikant, nye figurer og lyskuler

`d150d75d` etter PR482 er nå standard, med rask installasjon: `SM_FF_Range` fra dreneringsnett med stans ved foten, bakke med CC0-skanninger og variasjon, `S47RoadEdge` med jord og støv over veikanten, Pale One, Tall One og Roswell 2 med klipp, Crab med plantede lemmer, og lyskuler om natten ved ekte utstyr. Selvtest 2663 i pakken, regresjon 251, `-S47MenuPointerRelief` og normalreisen i editor; 144 uendrede Saved-filer. Ikke spilt av et menneske, og lyd er ikke hørt. Kjent: bakken er svart ved skumring, gul `DryGrass` ved dineren og E ved kinodøra (DUSK-20261107-03, patcher skrevet), fjellfoten er en rett linje fra øyehøyde, bleik by, svake sandtunger, og relieffkartet har et trinn på 53 m ved kanten. Tilbakerulling: `/home/tom/scratch-bm/Signal47-day-20261106/d27/candidate/Linux`.

## Tidligere installert 7. november kl. 11:18, ekte terreng og gården på bakken

`51fedcb0` etter PR480 er nå standard, med rask installasjon: bakke fra USGS-data med relieff bare i Freeform, gårdsbygg uten sokler med Codex-teksturer, tun og vei som følger bakken, ny kreosot, dørmøte og lykt som påvirker kroppene. Selvtest 2647, regresjon 251 og normalreisen i editor; 144 uendrede Saved-filer. Ikke spilt av et menneske, og lyd er ikke hørt. `-S47MenuPointerRelief` har 17 av 3000 punkter over grensen nord for antennefeltet, og fase 7 i normalreisen feilet én gang av tre. Tilbakerulling: `/home/tom/scratch-bm/Signal47-day-20261106/d26/candidate/Linux`.

## Tidligere installert 7. november kl. 05:54, rettet spillerreise, første mysterium og etterspor

`0086c91d` etter PR479 er nå standard, med rask installasjon: rettelser etter gjennomgang av reisen (hendelser under kjøring, hvile, vekking, kveldsjobb fra dag 2, HUD mot neste gren), sak 4 «The same minute», etterspor etter bortføring, lys over tom bil etter kl. 02 og reel-dekket etter konseptet. Selvtest 2582, 144 uendrede Saved-filer. Ikke spilt av et menneske, og lyd er ikke hørt. Tilbakerulling: `/home/tom/scratch-bm/Signal47-day-20261106/d24/candidate/Linux`.

## Tidligere installert 7. november kl. 04:42, krasj på tavla rettet

`0f120225` etter PR478 er nå standard, med rask installasjon: tavla i Freeform henger og krasjer ikke lenger etter at du har hentet en original, og to starter på samme profil lukker den andre selv. Selvtest 2535, 144 uendrede Saved-filer, dobbel start prøvd på pakken. Tavla er ikke prøvd med en ekte original i spill. Tilbakerulling: `/home/tom/scratch-bm/Signal47-day-20261106/d23/candidate/Linux`.

## Tidligere installert 7. november kl. 04, mer variert natur

`55080249` er nå standard, med rask installasjon: kreosot uten rutenett, døde grå busker, flere tuer, tørrere fjell og bakke, og ryddigere fotobenk. Selvtest OK, 144 Saved-filer uendret. Ikke spilt av et menneske. Tilbakerulling: `/home/tom/scratch-bm/Signal47-day-20261106/d22/candidate/Linux`.

## Tidligere installert 7. november, aliens i ekte hendelser og egne planter

`65075857` etter PR476 er nå standard, med rask installasjon: ingen kropper før ca. kl. 02, hvile som vekker hvis noe er på gang, Crab og Tall i besøk, kikking i kontrollrommets vindu, radio som knitrer nærmere dem, og egne modeller av cholla, yucca og mesquite. Ikke spilt av et menneske, og lyd er ikke hørt. [Installasjonskvittering](../Evidence/UnrealDeliveries/INSTALL_2026-11-07_aliens-planter.md).

## Tidligere installert 7. november, gårdsbygg og natur

`5a68c650` etter PR475 er nå standard, med rask installasjon: fire egne gårdsbygg i Freeform, bakke i jordfarge om dagen, kreosot i bestand og feilretting for tunlampe og lagret bil. Før dette samme natt: ekte bortføring og stedsbesøk (`421b8d43`) og blikk i øynene, kua som stirrer og bilde på filmen (`20d9d513`). Selvtest 2523 og 144 uendrede Saved-filer. Ikke spilt av et menneske, og lyd er ikke hørt. [Installasjonskvittering](../Evidence/UnrealDeliveries/INSTALL_2026-11-07_gardsbygg-natur.md).

## Tidligere installert 6. november, stolpelampe og øyeglimt

`d1923eed` etter PR465 er nå standard, med rask installasjon: bil og gange i hele array-feltet i Freeform, servicedør på alle antenner, dører i gårdshuset, øyeglimt bare i mørke innen 50 m, ny Roswell-lusking, og Tall og Crab i utviklermenyen. Pakken har et privat filmklipp og skal ikke deles. [Installasjonskvittering](../Evidence/UnrealDeliveries/INSTALL_2026-11-06_d1923eed.md).

## Tidligere installert 6. november, gårdsvei og nattlys

`4ffb7210` etter PR455 er nå standard, med rask installasjon: ryddet gårdsvei, gatelys ved avkjørselen, lampe over trafoskiltet og lyd på gården. [Installasjonskvittering](../Evidence/UnrealDeliveries/INSTALL_2026-11-06_4ffb7210.md).

## Tidligere installert 6. november kl. 14:13

`c3c7bd99` etter PR453 er nå standard, med rask installasjon: lys og spor over stedene i byen, det forlatte gårdshuset som blokkmodell og Codex' alien-interferens. 2515 selvtester og 138 uendrede Saved-filer. [Installasjonskvittering](../Evidence/UnrealDeliveries/INSTALL_2026-11-06_c3c7bd99.md).

## Tidligere installert 6. november kl. 12:47

`183e8db1` etter PR449 er nå standard, med rask installasjon: gårdslysene stikker av når spilleren nærmer seg og etterlater spor, dis og lyd til neste morgen. Selvtester og 138 uendrede Saved-filer. Normalreisen og Freeform-regresjonen er ikke kjørt på pakken. Forrige grunnlag ligger i `~/scratch-bm/Signal47-day-20261106/d6`, gjeldende i `d7`.

## Tidligere installert 6. november, gårdslys

`e0e6c6fe` etter PR447 er nå standard, med rask installasjon: lys over gården sett fra plassen ved SARO, første steg av gårdsreisen. 138 uendrede Saved-filer. [Installasjonskvittering](../Evidence/UnrealDeliveries/INSTALL_2026-11-06_e0e6c6fe.md).

## Tidligere installert 6. november kl. 11:29

`9e8a80fe` etter PR445 er nå standard, med rask installasjon: opptakslyd med redusert målehastighet og knapper for tracking-markøren. 2508 selvtester og 138 uendrede Saved-filer. [Installasjonskvittering](../Evidence/UnrealDeliveries/INSTALL_2026-11-06_9e8a80fe.md).

## Tidligere installert 6. november kl. 11:07

`8ceed8e4` etter PR442 er nå standard, med rask installasjon: tracking-markør som dras til kilden. 2504 selvtester og 138 uendrede Saved-filer. Normalreisens sju faser besto på forrige pakke; Freeform-regresjonen er ikke kjørt. [Installasjonskvittering](../Evidence/UnrealDeliveries/INSTALL_2026-11-06_8ceed8e4.md).

## Tidligere installert 6. november kl. 10:35

`72637b13` fra PR440 er nå standard (spillkoden er lik `40797a65` på main), med rask installasjon: egne foto i fire rammer på vestveggen i kontrollrommet i Freeform. 2504 selvtester og 138 uendrede Saved-filer. [Installasjonskvittering](../Evidence/UnrealDeliveries/INSTALL_2026-11-06_72637b13.md).

## Tidligere installert 6. november kl. 10:16

`45fe414c` etter PR438 er nå standard, med rask installasjon: våtbenk med numrerte trinn, statuskolonne i arkivet og rettet Album. 2504 selvtester og 138 uendrede Saved-filer. Normalreisen og Freeform-regresjonen er ikke kjørt på pakken. [Installasjonskvittering](../Evidence/UnrealDeliveries/INSTALL_2026-11-06_45fe414c.md).

## Tidligere installert 6. november kl. 09:57

`612b903c` etter PR435 er nå standard, med rask installasjon: mindre hakking ved grafikkbytte, menypekerretting, lysobjekt i hovedmenyen og Album med kasting. 2504 selvtester, tittelkontrakt og 138 uendrede Saved-filer. Normalreisen og Freeform-regresjonen er ikke kjørt på denne pakken, og Album er ikke prøvd på skjerm. [Installasjonskvittering](../Evidence/UnrealDeliveries/INSTALL_2026-11-06_612b903c.md).

## Nattskift 4. til 5. november: gameplayforenkling og feltkontroller

**Installert 5. november kl.20:17:** `d2da46c0` etter PR426 er nå standard, med rask installasjon: 2494 selvtester, tittel og internkontroll/båndpanel (22) på pakken, 130 Saved-filer uendret. Freeform-regresjonen besto bare i editor, og normalreisen er ikke kjørt på denne pakken. Tilbakerulling: `Signal47-delivery-20261105g/delivery/candidate/Linux`.

**Utstyrsstabelen samlet på veggbordet (Tom 5. november):** I Freeform står signalanalysator, VU-meter, hodetelefoner og mikrofon nå ved båndspilleren, og E på stabelen åpner samme panel. Story beholder stabelen ved konsollen. Radio og bordmikrofon er flyttet litt mot enden av bordet i begge moduser. Editorbygg, 2494 selvtester, 22, 12 og 247 kontroller består. Story er ikke kjørt.

**Installert 5. november kl.19:47:** `67d6f382` fra PR425 er nå standard. [Installasjonskvittering](../Evidence/UnrealDeliveries/INSTALL_2026-11-05_67d6f382.md). Normalreisens fase 3 til 7 er ikke kjørt på denne pakken.

**Natt til 6. november, sist installert kl. 23:34 fra `8457d9b1` med main og Codex' kosmiske lag innflettet (flettet til main 6. november kl. 07:22 som PR428/429/431/432, `6edef2e3`; spillkoden er lik den installerte):** Reel deck har vei ut, klartekst, sjekkliste, klikk-merking og Toms olivenlook. Permen har tydelig knapp og bekreftelse. Trafostasjonen har Niagara-lyn opp og ned portalbeina. Skumringskulene er tre Niagara-kuler med ekte lys som snuser rundt og flykter rett opp innenfor 7 m. Opplesning ved inspeksjon er fjernet, hele modemlyden spilles, musikken dempes til 22 % ved receiver, søket har mer liv, og menyen viser ett lysende objekt. Pakke: 2496 selvtester, oppstart og 136 Saved-filer uendret. Editor: Freeform 247, InternalControl 30, SubstationLive, DuskOrb 107, ArrayWear 41, Workshop 56. Kulene kommer også tilbake hver skumring etter første foto, Jeep-panelet er forenklet og feiltilstanden ved trafoen har gnistdusj. Normalreisen består alle sju faser på den installerte pakken `8457d9b1`, kjørt 6. november: 32, 20, 21, 51, 22, 46 og 22 kontroller i separate prosesser. Fase 6 og 7 spiller opptakene gjennom lydgrafen, men ingen menneske har lyttet. Siste pakke: 2501 selvtester og oppstart. Ikke prøvd: fysisk mus, menneskelig lytting. `S47FreeformEvidenceTest` består nå hele løypa i editor med 108 kontroller, inkludert permens knapp og disk-Continue; feilen lå i testens sikte og jobboppslag, ikke i spillet.

**Ny Freeform-start, internkontroll og båndstasjon (Tom 5. november):** Nye spill starter til fots ved besøksinngangen med alle dører lukket og Jeepen i lukket garasje; lukket port stopper bilen, og veggbryteren åpner. RECORD-fanen forklarer internkontrollen og har egen startknapp; racket virker fortsatt. Båndspilleren har skilt og ett skjermpanel med signalspor og frekvensstolper i stedet for små nøkler, bare i Freeform. Menyen spiller Toms egen «Signal 47 - menu» fra den private lydmappa; «Signal to Noise» beholdes på sluttskjermen. PC-en på radiobordet vender mot rommet. Editorbygg, `S47GarageStartTest` (12), `S47InternalControlTest` (21) og rackvarianten (9) består. Fysisk mus, lytting og menneskelig vurdering er ikke prøvd. `S47FreeformEvidenceTest` stopper fortsatt på den doble DAILY WORK-knappen.

**Installert 5. november kl.17:52:** `6d6a43c8` etter PR421 til PR423 er nå standard. [Installasjonskvittering](../Evidence/UnrealDeliveries/INSTALL_2026-11-05_6d6a43c8.md). Stedhenvisningen følger nå slitasjegrensen i stedet for å sende alle jobber til ARRAY STATUS under 24 antenner.

**Slitt stasjon i nye Freeform-spill (Tom 5. november):** Nye spill starter på 12 av 27 antenner; S-13 til S-27 er ute på fire grener (3, 4, 4, 4) med hver sin feil: sikringer fra eget lager, reléer, kabelskjøt fra verkstedet og drivmotor. Reparasjon skjer ved grenens koblingsskap, status vises ved OPS / SERVICE og i notatboken. Målehastigheten er 43 % ved 12 antenner og når vanlig kurve ved 24; sperren er seks antenner. Gamle lagringer og eldre Freeform-tester beholder hel array og uendrede regler. 2494 selvtester, `S47ArrayWearTest` (40), Freeform-regresjonen (247) og de fem normalreisefasene (146) består. Kjøring ut til antennene, butikkturen for deler, tempoet og lampeutseende er ikke vurdert av menneske. Skapenes grønne lampefarge er ikke endret og kan villede på døde grener.

**Installert 5. november kl.15:15:** `eb300842` etter PR418 og PR419 er nå standard. [Installasjonskvittering](../Evidence/UnrealDeliveries/INSTALL_2026-11-05_eb300842.md).

**Ryddigere verksted og arkiv:** Verkstedet viser deler til venstre og valgt oppskrift med sjekkliste til høyre; én knapp tester alle deler, og panelet kommer tilbake av seg selv etter benkens tre sekunder. Arkivet har faner for originaler, feltfunn og service/benk, liste pluss detalj, lesbare titler og det som skal arkiveres øverst. 2484 selvtester, verkstedreisen (56) og Freeform-regresjonen (247) består; panelene er visuelt kontrollert. `S47FreeformEvidenceTest` feiler på et DAILY WORK-steg også i den installerte `bef9fa88`, altså uavhengig av dette, og er ikke rettet.

**Verksted og crafting i Freeform:** Caliche selger brukt feltopptaker, tørrceller og skjermefolie. På kalibreringsbenken demonteres opptakeren til fire deler med egen identitet, hver testes (død eller god, første giver har dødt tidsur, andre død opptaksmodul), og delene ligger synlig på benken. Tre oppskrifter viser eksakt mangel: egen feltlogger (åpner feltarbeid uten lån eller saksadgang), batteripakke (6 til 12 timer) og folieskjermet ledning (tre firedeler lavere lokal støy på originalen). Alt kan demonteres med vist utbytte; celler og folie kommer ikke tilbake. Jobbene overlever lagring. Editorbygg, 2484 selvtester og 56 native kontroller med tre diskreturer består, med erklært startlager og plassering. Butikkturen i spill, en full to-timers tape og menneskelig aksept er ikke prøvd.

**Installert samlet 5. november kl.12:36:** `bef9fa88` etter PR415 og PR416 er nå standard. 2464 selvtester og 213 pakkede reisekontroller består, og alle 126 Saved-filer er uendret. [Installasjonskvittering](../Evidence/UnrealDeliveries/INSTALL_2026-11-05_bef9fa88.md). SC04-returen er prøvd i editor, ikke i pakket bygg.

**Dagbokoppfølging etter nattkandidaten:** Now viser nå riktig navngitt serviceantenne med ett tydelig fokus, og fotoreturplaner kan velges og følges uavhengig av betaling, med egen tilstand når originalen mangler. Editorbygg, 2464 selvtester og 118 native kontroller består, og tre skjermbilder er visuelt kontrollert. Prøven bruker erklærte fixtures og SButton-kall, ikke to naturlige hendelser, OS-mus eller fullført service. SC04-returen kom i egen PR.

**SC04-retur gjennom dører:** Figuren mistet returen når den åpnet arkivdøren, fordi kollisjonskontrollen traff dørbladet mens det svingte. Den venter nå til bladet har stoppet, og utgangsdørens usynlige klikkflate sperrer ikke lenger åpningen. Lukket dør gir fortsatt Listen. Editorbygg og `sc04doors` med 22 kontroller består over begge dører. Prøven bruker erklært plassering, ikke naturlig oppdagelse på patrulje eller menneskelig skrekkvurdering.

**Nattkandidat 5. november, nå erstattet:** `e9857608` etter PR393 til PR414 var standard til `bef9fa88`. Pakke og standardstarter består 2461 selvtester; pakket sjuprosessreise består 213 kontroller. Alle 126 eksisterende Saved-filer er uendret. [Samlet leveringskvittering](../Evidence/UnrealDeliveries/NIGHTSHIFT_2026-11-05.md). Installasjonsforbehold i de tidligere enkeltavsnittene nedenfor beskriver tiden før denne samlede leveransen; menneskelige og brede funksjonsforbehold gjelder fortsatt.

Bevisbrettets avviste drahandling er nå prøvd gjennom faktisk Slate-ruting og musefangst. 26 native kontroller/én diskretur og 2461 selvtester består; tre visuelt kontrollerte tidsbilder viser én hel grå linje og etterfølgende utløp, med gyldige tråder og foto beholdt. Dette er syntetiske FPointerEvents, ikke fysisk OS-mus eller menneskelig aksept. Ingen produktregel er endret.

Opptakslyden er nå også prøvd gjennom vanlig Save Case og separat prosess-Continue i den normale spillprofilen. Etter grunnreisens fem prosesser tar fase seks faktisk pulsaroriginal, printer og egen referanse, spiller begge og overskriver SAVE3 med vanlig bekreftelse. Fase sju velger nøyaktig denne lagringen fra tittelen og spiller begge opptakene etter endret nåværende tuning. Bygg og 45 + 22 native kontroller består; oppskrifter, bevispulser, dokument, foto, penger og leverte varer beholdes. SAVE1/2 er byteidentiske etter fase seks, alle tre etter fase sju. Eksplisitt avviks-/tuning-/tilnærmingsfixture beholdes; naturlig anomalioppdagelse og menneskelig lytting er ikke påstått. Pakket kontroll følger samlet kandidat.

Et faktisk fremkalt lysfoto kan nå beholde en valgfri plan for senere lokal støymåling. Planen fryser original og tidspunkt, gir konkret adgangs-/utstyrsveiledning og endrer ingen målinger, penger eller fotofokus. Gratis fotoretur er uavhengig. Loggerbenken viser hvorfor tuning eller henting er utilgjengelig og bruker samme vern som backend; valgt kort kan tunes med faktisk knappetrykk. Bygg og 2461 selvtester består. Fotoløypen består 104 native kontroller/tre diskreturer; hele den nye teksten er visuelt kontrollert på CRT etter endelig linjebryting. Logger-/filmprøven består 52 kontroller/tre diskreturer. Tomt batteri, full kapasitet og manglende kort er erklærte tilstandsfixtures, ikke nye feltmålinger. Bred crafting og naturlig samlet undersøkelse er fortsatt åpne. Installasjon følger samlet kandidat.

Fire eldre Nanite-varsler er rettet i det private Web-materialgrunnlaget. Bare bruksflagget på den delte opaque-masteren er endret; fire materialinstanser, tekstur og fem Nanite-mesher er byteidentiske. Separat føraudit/etteraudit bekrefter lagret arv og uendrede parametre; ny grafisk kjøring har ingen av de tidligere standardmaterialvarslene. Generatoren hadde allerede riktig policy. Originalbackup og alle 13 eksplisitte private kandidatinputs bevares; den oppdaterte SARO-kopien må ikke avvikles før de unike private kildene er sikret. Pakket kontroll følger samlet kandidat.

Første dags pulsaropptak kan nå bevare hele lydforløpet med faktiske mottaksinnstillinger og bevispulser, samt en separat åtte sekunders referanse. Dette gjelder full målehastighet; avbrudd bruker tydelig kompatibel lyd uten å forkaste målingen. Båndet klargjøres før PLAY, og klargjøring gir ingen lyttedekning. Eldre opptak beholdes. Editorbygg og 2457 selvtester består; modellrender av live/bånd er sampleidentisk ved 8 og 48 kHz. Standardveien består 24 native kontroller med faktisk lydkilderender, seek/pause, full avspilling og Session JSON-gjenoppretting. En separat prosess laster samme faktiske opptak med deaktivert lyd og består 14 transportkontroller uten å endre originalene. Jobbvalg, anomali og tilnærming er eksplisitte fixtures. Vanlig meny-Continue er prøvd separat som beskrevet over; flere kilder, menneskelig lytting og bred SIGNAL-EXT-04/08 er fortsatt åpne. Installasjon følger samlet kandidat.

Motellstolpen ved asfaltkanten har nå en 36cm sokkel med plate, krage og bolter. Den følger begge dekker og den avrundede gårdskanten, med minst25mm nedstikk. Stolpe, lysankre og eksisterende40cm kollisjon beholdes. Editorbygg, før-/etterbilder, identiske81+1 aktive bakketreff og fire sammenhengende gangsegmenter i hver prøve består. Bildene er visuelt kontrollert; øvrige armaturdetaljer/LOD og ruten er fortsatt åpne. Installasjon følger samlet kandidat.

Feltloggeren beholder nå faktisk opptaksoverlapp per SARO-original; et kort første opptak sperrer ikke en senere gyldig original. Flere gyldige originaler krever eksplisitt valg, og valgt sammenligning kan ikke flyttes i ettertid. Eldre bånd migrerer bare kjent overlapp. Bygg og 2410 selvtester består. Den native lånekitreisen består 37 kontroller/to disk-Continue med fysisk utlån, montering, kalibrering, 7200 sekunder faktisk feltdekning, 14 sekunder SARO-overlapp, utskrift, henting og én sammenligning. Adgang/plassering/tuning er erklærte fixtures; flervalgsgrenen har modelltester, ikke en naturlig to-opptaksreise. Lokalstøy er ikke Visitors-/himmelbevis. Installasjon følger samlet kandidat.

Fotoreturplaner har nå lagret fokusvalg på OPS. Kamera/Now følger valgt brukbar plan og faller tilbake når originalen mangler eller planen er ferdig. Sammenligningsknapp og backend bruker samme vern. En nyere ufremkalt eller utilgjengelig claim-original skjuler ikke lenger den uavhengig frosne planen. Editorbygg, 2397 selvtester og 87 native kontroller/tre disk-Continue består. Knappprøven bruker to eksplisitte planfiksturer fra samme faktiske original, gjenoppretter historikken og viser ingen ny betaling; dette er ikke to naturlig opptjente hendelser eller menneskelig flytaksept.

Portforseglingen overvåkes nå fra fysisk klargjøring helt til inspeksjon. Åpning eller kryssing før/etter selve målevinduet ugyldiggjør kontrollen; lukking reparerer ikke forseglingen. Nytt editorbygg, 2389 selvtester og 89 native kontroller/sju disk-Continue består, inkludert et helt aktivt tre timers vindu. Den destruktive etterprøven gjenoppretter uttrykkelig en separat, faktisk innsamlet gyldig testgren for å kontrollere begge utfall. Ingen dekning er fabrikkert; dette er fortsatt en styrt prøve. Installasjon følger samlet kandidat.

En faktisk Nanite-advarsel på mesa-materialet er rettet i det private assetgrunnlaget, med verifisert originalbackup. Bare materialets Nanite-bruksflagg er endret. Ny separat audit bekrefter lagret flagg; GPU-kjøring viser fjellmaterialet uten den tidligere standardmateriale-advarselen. Den redigerbare materialgeneratoren setter nå samme flagg ved senere import. Installasjon følger samlet kandidat.

[PR402](https://github.com/Tombonator3000/SIGNAL-47/pull/402) leverer Story-regresjonen fra både hentet og uhentet Freeform-kamera: etter Story-start og verifisert disk-Continue stopper tre faktiske gangforsøk og egen Jeep ved låste innganger, uten progresjonsendring. Kamerareisene består 60/seks og 47/fem totale diskreturer, hvorav fire er Story. Fysisk henting, motorlogg, faktisk S-03-bilde, lukket mørkerom, tank-/fiksertid og fremkalt original er prøvd; bildet er visuelt kontrollert. Dette bruker eksplisitte tilnærmings-/Story-start-fixtures og WriteSave/title-callback, ikke vanlig Story-meny eller separat prosessrestart. Installasjon følger samlet kandidat.

[PR401](https://github.com/Tombonator3000/SIGNAL-47/pull/401), flettet som `e0e949f2`, separerer nedre veggoverlegg fra kontrollrommets nye veggflater: 20 hele smusstrekanter flyttes12mm, med minst11mm klaring og uendret UV/normal/farge. Generatorresultatet er byteidentisk med runtimegrunnlaget. Bygg og fire faste samt fem glidende kamerabilder før/etter består; undersøkte kanter og merker er visuelt kontrollert. Bord skjuler deler av sørveggen; dette erstatter ikke en full spillerprøve. Installasjon gjenstår.

[PR400](https://github.com/Tombonator3000/SIGNAL-47/pull/400), flettet som `ab82ac4c`, utvider butikkprøven til 58 kontroller/fire disk-Continue. Et faktisk betalt varekurvinnhold beholdes før henting og etter bæring/slipp med bakkekontakt. Posisjon, saldo og varer overlever Continue; faktisk gjenhenting og senere levering gir lagerkreditt én gang. Lagergrenser og atomisk avvisning består fortsatt. Dette er styrte tilnærminger og transportfixtures, ikke en full kjøretur eller vanlig lagringsmeny.

[PR399](https://github.com/Tombonator3000/SIGNAL-47/pull/399), flettet som `b6592fa1`, gjør at OPS viser CONTINUE TODAY øverst etter første skift, med navngitt neste observasjon og konkret kamera-/film-/labhjelp. Bygg og 56 native kontroller/fem disk-Continue består: kl.23:00-fixturen fullfører neste jobb gjennom ekte antennebevegelse, opptak, utskrift og registrering. Første original bevares og betaling skjer én gang. Den fysiske CRT-en er visuelt kontrollert; naturlig spillerflyt og installasjon gjenstår.

[Den samlede normale spillerreisen](../Evidence/UnrealDeliveries/NORMAL_FREEFORM_JOURNEY_2026-11-05.md) består i fem separate editorprosesser: 146 kontroller med vanlig Save Case, fire eksakte Continue-valg og to bekreftede overskrivinger. Rutineoriginal, to faktiske foto, fremkalling, naturlig dusk, betaling, hele handleturen og én levering beholdes. Øvrige manuelle lagringer er byteidentiske. Lastestrålen ved dineren er rettet; vanlig boarding virker fortsatt. Spillerplassering, tast-/Slate-input og kjøreautopilot er teststyrt; menneskelig oppdagelse/kjørefølelse og lokal installasjon gjenstår.

[PR398](https://github.com/Tombonator3000/SIGNAL-47/pull/398), flettet som `549e0475`, gjør at legacy-printeren lagrer avvisningen av et duplikat uten uavhengige tellere. Original og ufullført jobb beholdes, uten nytt bevis eller betaling, mens neste gyldige ark slipper gjennom. Editorbygg og målprøver består: legacy 25 kontroller/tre disk-Continue, moderne printer 26/to returer. Utvidet butikkprøve består 41 kontroller/to returer, inkludert lager98/99, avvist kjøp uten trekk og atomisk avvist levering. Betalte og droppede pakker er senere prøvd som beskrevet over; samlet arbeids-/foto-/handelsreise gjennom vanlig lagring er senere prøvd som beskrevet over; Story-regresjonen er prøvd som beskrevet over. Installasjon følger samlet nattkandidat.

[PR397](https://github.com/Tombonator3000/SIGNAL-47/pull/397), flettet som `c77de2b9`, gir fotoplanen en faktisk returkontroll: ekte kamerastilling følger nye eksponeringer, planen fryser første original, og søker/Now gir levende avstands- og retningshjelp. Et separat senere bilde må matche sted, retning og objektiv, fremkalles og registreres på OPS. Begge originaler og tider beholdes, uten automatisk motivtolkning eller ny betaling. Eldre bilder får ingen oppdiktet kamerastilling. 2373 selvtester og den native reisen med 69 kontroller/tre disk-Continue består; Både CRT-teksturen og den fysiske monitoren er visuelt kontrollert med to originaler, tider og sammenligningsknapp; bildeformat er bevart. Feltforflytning og avslutning av den påtvungne passasjen er testfiksturer. Kobling mot samtidige signalmålinger, naturlig feltreise og bred PHOTO-04 er fortsatt åpent. Installasjon gjenstår.

[PR396](https://github.com/Tombonator3000/SIGNAL-47/pull/396), flettet som `67e13fa7`, samler vedlikehold til undersøk/isoler/åpne, monter én del og lukk/start funksjonstest. Eldre lagrede mellomstadier virker fortsatt. Bygg og målprøve består med 185 kontroller og seks disk-/Continue-runder: S-03 og tre ordinære antenner, feil skap, montert del, strømbrudd og faktisk ut-og-tilbake-bevegelse før REMOTE. Spillerplassering, lager og feilvalg er eksplisitte testforutsetninger; dette måler ikke en naturlig forsyningsreise. Installasjon gjenstår.

[PR395](https://github.com/Tombonator3000/SIGNAL-47/pull/395), flettet som `75aa6b2b`, retter østfløyens personell- og garasjeportkarmer i editorgrunnlaget: seks bakflater lå i murens innerplan og har nå én centimeter klaring i alle tre LOD-er. Native import og 12 før-/12 etterbilder består; begge sider er kontrollert lukket, under faktisk åpning og helt åpne. Ujevn overlapp på innsidene er borte. Bare trimmeshen og den redigerbare generatoren er endret; dørblad, åpninger, UCX og ankre er bevart. Bildeserien er en styrt visuell kontroll, ikke en kontinuerlig menneskelig spilltest. Installasjon gjenstår.

[PR393](https://github.com/Tombonator3000/SIGNAL-47/pull/393) er flettet i main som `aeb66909`. Ferdige rutinejobber flyttes straks til EARLIER WORK og mister aktivt fokus; første skift bruker den samme registreringen som senere rutinearbeid. Eldre treningspakker beholder fysisk arkivering. Når betalt dagsarbeid er ferdig, finnes en frivillig referansemåling uten ny betaling. Feltplanen har eget lagret fokus og egen Now-oppføring; fysisk forsøksvindu følger i feltpakken nedenfor.

Fotolabens tank, fiksering og henting følger én benkeøkt. OPS og Now peker ufremkalte originaler til laben. En fysisk filmkartong ved kamerabenken bruker eksisterende lager, med én reservepakke kun i nye spill. Loggeren lånes først i delelageret; senere klargjøring, henting, retur og sammenligning skjer ved kalibreringsbenken, med lagret utlånsføring. Saksbrev lister bare faktisk registrerte forsøk; uforklart resultat identifiserer ingen besøkende eller alien, og Continue omskriver ikke måleresultatet til skjult fasit.

Editorbygg og 2346 selvtester består. Fotopanelet er visuelt kontrollert med bevart bildeformat og uten avkuttet instruksjonslinje. Native målprøver: arbeid/fokus 23 kontroller og to disk-/Continue-runder; foto 59/fire runder; logger/film 44/tre runder; første skift 36/tre runder. Foto- og loggerprøvene bruker reelle objekter, knapper og originalbilder, men eksplisitt tilgang/plassering; dette er ikke en naturlig feltreise eller menneskelig flytvurdering. Opplæringen bruker faktisk antennebevegelse, opptak og printer. Lokal testmappe: `~/scratch-bm/Signal47-nightshift-20261104/`. Ingen ny installasjon eller offentlig spillutgave fra denne pakken ennå.

[PR394](https://github.com/Tombonator3000/SIGNAL-47/pull/394), flettet som `1a9dea03`, kobler feltfokus til fysisk takklargjøring og portforsegling, konkrete skiftdager og trygg venting. Søvn avregner drivstoff og loggerbatteri, men gir ingen observasjonsdekning. 2367 selvtester og en native prøve med 67 kontroller og fem disk-/Continue-runder består, inkludert faktisk taklytting og et helt tre timers portvindu gjennom vanlig spilltid. En separat kort prøve med 11 kontroller bekrefter fysisk takklargjøring og rettet skala; portbildet bruker en uttrykkelig merket geometrifikstur. To striper og kryssende merker følger den faktiske gangflaten. Lysfenomenet består 36 native kontroller/to disk-Continue, og bilder fra kontrollrom, felt og fotolab er visuelt kontrollert. Dette er styrte prøver, ikke naturlig oppdagelse eller menneskelig lytting. Ingen ny installasjon fra nattpakken ennå. Tostedersforsøket er tydelig utilgjengelig med dagens RF-logger; eldre planer og resultater beholdes.

## Service på alle antenner, installert 4. november

OPS SERVICE viser nå faktisk reparasjonstrinn og en fortsett-knapp; sluttkontroll tilbys først etter bestått lokal bevegelsestest. S-03 er første planlagte opplæringsordre. Vanlig service kan ramme alle 27 antenner, med vedvarende mål og kontroll mot feil skap. Gamle S-03-lagringer videreføres.

Editorbygg, 2346 selvtester og en native prøve med 167 kontroller består: S-03 samt S-01, S-16 og S-22 repareres med faktisk encoderbevegelse, ett relé hver og fire disk-/Continue-runder. Linux-pakke, pakkeselvtest og installert oppstart består. 126 personlige Saved-filer er bevart. Dette er en styrt funksjonsprøve med plasserte spiller-/lagerforutsetninger, ikke en naturlig gåtur eller full langtidsbalanseprøve.

## Rikere Freeform-mottaker, installert 4. november

Kontinuerlig pip er erstattet av to deterministiske radiolag per kilde: støy og kildetekstur med sveipende modulasjon. Frekvens, gain, båndbredde og faktisk antennepeking/stabilisering avgjør hva som blir hørbart. Storys bæretone og fire/sju-signatur er uendret. Nye opptak beholder startens lydinnstilling ved Save/Continue; gamle opptak beholder tidligere rekonstruksjon. Eksisterende pulsrytme og TraceTicks er fortsatt bevisgrunnlaget.

Editorbygg, selvtester og fire lydprøver gjennom faktisk mottakergraf består, inkludert søk, innstilling, klart signal og avslått mottaker. Linux-pakke, pakkeselvtest og installert oppstart består; 124 personlige Saved-filer er uendret. Menneskelig vurdering av klang og komfort gjenstår. SIGNAL-EXT er fortsatt åpen: fullstendige tuningsegmenter i opptak, felles spektralgrunnlag og samlet spilleraksept er ikke ferdigmeldt.

## SARO-blafring og østfløyens dører, installert 4. november

Gamle slitasjeflater ved gulv og tak er skilt fra de nye overflatene; seks nedløpsflekker ligger nå mot muren i stedet for gjennom rørene. Eksisterende atlas, UV-er og materialer beholdes. Personell- og servicedøren i østfløyen kan åpnes/lukkes fra begge sider i Freeform og lagres ved Fortsett. De synlige knappene på begge garasjeportpanelene treffer nå riktig interaksjon. Story-låsingen beholdes.

Editorbygg, tre før-/etterutsnitt og målrettet dørprøve består. Linux-pakken består 2326 selvtester og samme dørprøve, inkludert lukket passasje, gjenåpning og lagret dørtilstand. Installert oppstart består; 121 personlige Saved-filer er uendret. Dette er native kamera-/interaksjonsprøver, ikke en menneskelig spilløkt.

## PR382 installert lokalt, 4. november

PR382s tittellys, VHS-livssyklus og lagring/avbryting av feltplaner er installert i den vanlige Linux-spillmappen. Linux-pakken består 2326 selvtester og 12 tittelkontroller i vanlig vindu; installert selvtest og kort oppstart består. Alle 121 personlige Saved-filer er uendret, og forrige installasjon er beholdt for tilbakeføring. En feil i selvtestens oppsett for ufullført mottakerjobb ble rettet i oppfølgings-PR387. Den skjulte Vulkan-prøven fikk device-lost; den ordinære vinduskjøringen består uten renderer-overstyring.

## Første skift og sammenhengende SARO-adkomst, 4. november

Første nye Freeform-spill har nå seks steg gjennom én virkelig jobb: aksept på OPS, antennepeking, opptak, original, registrering/betaling og fysisk arkivering. Jobbidentitet og steg overlever lagring/Continue. Andre jobber og vanlige hendelser venter til opplæringen er ferdig; eldre lagringer får ingen ny tutorial.

Innkjøring og begge parkeringsområder er én plan asfaltflate med felles teksturskala. Fem gamle vei-/grusflater og de separate parkeringsplatene er erstattet; gangforbindelsene bruker én betongtype. Rampens usynlige sperre er fjernet, med høydekontroll for lave kanter og hopp. Bygninger, rekkverk og bilkollisjon beholdes.

Levert lokalt med editorbygg, materialimport, fem runtime-bilder, 34 gang-/kjørekontroller og pakket tutorialkontroll med 40 sjekker og tre disk-/Continue-runder. Pakket selvtest og installert vindusoppstart består. Personlige Saved-filer er uendret. Kameraplassering og hopphøyde i de fokuserte prøvene er kontrollerte fixtures, ikke en menneskelig spilløkt eller ytelsesbenchmark.

## SARO og østfløy, lokal installasjon 4. november kl.14:57

[PR380](https://github.com/Tombonator3000/SIGNAL-47/pull/380) er flettet i `main` via `f62b1c73` og installert lokalt. Leveransen inkluderer østfløyens oppdaterte innredning/arbeidsbenker, kjørbar parkering, bakketeksturer og Nanite-/parallax-relieff beskrevet nedenfor.

Editorbygg og Linux-pakking består. Den pakkede versjonen består 2314 selvtester og en isolert SARO-prøve med kontrollerte nær-/skråbilder. Installert oppstart består med selvtest og røyktest. Alle 128 personlige Saved-filer er uendret; forrige installasjon er bevart for tilbakeføring. Den vanlige snarveien bruker den oppdaterte installasjonen. Ingen offentlig spillutgave er publisert; menneskelig spillfølelse/ytelsesbenchmark er ikke utført i dette passet.

## SARO-mikrorelieff, editorleveranse 4. november

Sand, caliche og grus har fått tre estimerte 16-bits høydekart rekonstruert fra eksisterende normaler. Åtte parallax-steg gir nærdetaljer med 1,2 cm dybde og avstandsuttoning fra 6 til 16 meter. Nanite forskyver de fem ørkenmeshene inntil ±3,5 cm, totalt 7 cm. De opprinnelige flatene beholdes for kollisjon; gang-/kjøreregler og lagringer er uendret. [Kilder og import](../../unreal/ArtSource/Backdrop/GROUND_TEXTURES.md).

Editorbygg, native import av alle fem Nanite-mesher og Vulkan-kjøring består uten material-/shaderfeil. Før-/etterbilder ved kl.16 og nær-/skråbilder ved kl.17 er kontrollert, også med Nanite-forskyvning av/på. Kjøreprøven består med 24 kontroller. Effekten er holdt lav; ingen ytelsesbenchmark inngår. Inkludert i den lokale installasjonen ovenfor.

## SARO-parkering og innkjøring, editorleveranse 4. november

Hele den asfalterte forplassen er åpnet for kjøring, sammen med innkjøringen. Den tidligere usynlige grensen ved den smale garasjekorridoren er fjernet. Vegger, parkerte biler og port beholder kollisjon; garasjeinteriøret følger fortsatt Freeform/Story-reglene. Jeep-parkering på forplassen krever plass til hele bilen, mens Storys eksisterende ankomstplass beholdes.

Asfalten gjenbruker prosjektets Caliche-kart med sammenhengende teksturstørrelse i meter. Det gamle Mesa-bildets gjentatte sandkant er fjernet fra denne plassen. Støv følger ytterkanten, og slitt oppmerking gir tre plasser vest for garasjeportens innkjøringsfelt. Materialene er ført i cook-oppsettet. [Kilder og import](../../unreal/ArtSource/Backdrop/PARKING.md).

Editorbygg og native materialimport består. Målrettet kjøreprøve består med 24 kontroller i Freeform og ni i Story, inkludert kjøring på tvers av plassen, vestlig adkomst, bilhindring og port. Før-/etterbilder er kontrollert fra samme ettermiddagsutsnitt, i tillegg til nærbilde og innkjøringsvinkel. Leveransen er flettet og installert som beskrevet ovenfor.

## SARO-bakketeksturer, editorleveranse 4. november

Tre egne ImageGen-materialsett for sand, caliche-skorpe og grus erstatter T4-plassholderne i bakkens fargelag. Ni PNG-er og native teksturer inkluderer BaseColor, NormalGL og Roughness; normal/ruhet følger lagmaskene. Sandens skalablanding og nøytrale fargetoning er justert etter før-/etterbilder. Originalene er 1254 kvadrat, resamplet til 2048; normalene er genererte estimater. [Kilder, prompter og import](../../unreal/ArtSource/Backdrop/GROUND_TEXTURES.md).

Native import/materialbygg består uten rapporterte kompileringsfeil. Vulkan-bilder fra like kameravinkler og klokkeslett viser materialet på SARO-bakken; dette editorarbeidet er senere flettet og installert som beskrevet ovenfor. Resten av [bakkeoverleveringen](../Design/Environment/SARO_GROUND_HANDOVER.md) står fortsatt åpen.

## Jaktspor og avbrutte grep, Linux-verifisert 4. november

Kandidaten `codex/greyhill-hunt-linux-20261104` bygger på main `0d9c5815` etter PR379. SC02 undersøker siste synspunkt før lokalt søk, følger ferske lydpunkter uten å gi dem status som bekreftet syn og krever vedvarende syn før ny jakt. SC08/SC11 avbryter griping når syn, nærhet eller fysisk kontakt brytes, eller spilleren kommer inn i kabinen. Eksisterende Freeform-AI og SC04 beholdes.

Linux-editorbygget på UE5.8.4 består. `S47.Gameplay.Hunt` består med 74 loggførte produksjonskontroller, null feil/advarsler og exit0. En feil i testinnpakningen er rettet: ordet «fail» i en bestått beskrivelse («fail closed») skal ikke markere testen som mislykket; testenes faktiske returverdier avgjør resultatet.

Native Vulkan-scenarier består: `sc08caught` 12 kontroller og `sc11caught` 11 kontroller. Begge prøver faktisk fangst/restart, flukt, bevart progresjon gjennom JSON-gjenoppretting og overgang til neste kapittel. SC11 bevarer originalene og lar spilleren flykte i bilen. Kjøringene bruker eksisterende navngitte posisjons-/rute- og API-fixtures; dette er ikke menneskelig input eller full naturlig gjennomspilling. Brudd på sikt, rekkevidde, fysisk kontakt og kabinstatus er prøvd i produksjonens tilstandstester; alle slike brudd er ikke separat fremprovosert med ekte glass/dører i verden. SC02s nye syns-/lydvalg er prøvd i tilstandsmaskinen, ikke en ny full SC02-spillerreise.

Alle tre endelige testkjøringer og bygget var uten motoroverlapp under production_lease/unreal_guard. Lokale logger: `~/scratch-bm/Signal47-pr381-20261104/` (`build-r2`, `hunt-r4`, `automation-r4`, `sc08-r1`, `sc11-r1`). Kommando for Hunt etter bygg: `-ExecCmds="Automation RunTests S47.Gameplay.Hunt; SoftQuit"`, med separat `/tmp`-UserDir og ReportExportPath. SoftQuit lar automation avslutte med korrekt exitkode; `-TestExit`-loggmatch brukte tvungen avslutning. [PR381](https://github.com/Tombonator3000/SIGNAL-47/pull/381) er flettet i main via `1b262137`; ikke pakket eller installert som del av denne leveransen. Ingen Windows-portabilitetsendringer eller kopierte Greyhill-assets inngår.

## Nattskift 3.–4. november: østfløy og Freeform, under kontroll

PR382 er konfliktløst mot main etter tutorial-/SARO-leveransen. Editorbygg og målrettet sluttkontroll består 4. november: tittel 12 kontroller, feltplan 12 kontroller med én disk-/Continue-runde og tutorial 40 kontroller med tre disk-/Continue-runder. Tittellys og VHS-livssyklus er editorverifisert; lokal pakking/installasjon er senere fullført som beskrevet øverst.

[Oppdatert regresjonsgjennomgang](Reports/PR379_REGRESSION_REVIEW_2026-11-04.md) finner en statisk printerkøfeil for eldre originaler uten tellerlinje og avgrenser hull i ordinær Continue, samlet økonomireise og Story-modusbytte. Testkandidatene på nattgrenen er nå bygget; printer-/butikkprøvene er ikke kjørt på nytt i den avgrensede konfliktkontrollen. Tidligere grønne deltester lukker ikke disse funnene.

Østfløyen er samlet i PR379 fra Claude og Codex: detaljert Blender-skall, native materialer og innredning, separate steder for prøveanalyse, deler, loggerutlån, kalibrering og varemottak. Dette er foreløpig en editorleveranse, ikke en ny installasjon. PR379 ble flettet 4. november kl.06:59 CET med head `cc071f46` og merge `0d9c5815`; pakking/installasjon er ikke gjennomført i denne kontrollen.

Opprinnelig rekvisittimport består for 26 modeller / 78 LOD-er og åtte materialsett. Skallet har åtte assets / 24 LOD-er; puss, betong og mur bruker dokumenterte CC0-kilder. Claude har lagt til 22 egne Extras-modeller og møblert lab, lager og garasje. Codex har deretter lagt til prøveholder og fire fysiske bordskilt: samlet Extras-import består for 27 modeller / 81 LOD-er. Gammel skittgeometri er klippet ved den nye servicedøren, og gulvjekken er flyttet ut av dørpassasjen. Nye runtime-bilder viser frie åpninger og kontakt mellom de nye detaljene og benkeplatene.

Claudes siste samlede kontroll på a6acc316: 2281 selvtester, FreeformTest 244/0, EvidenceTest 108/0 og DriveTest 15/0. Full Freeform-kjøring består etter GC-rettelsen. Codex har tidligere kontrollert fotofremkalling med 53 native kontroller og fire disk-/Continue-runder. Etter de siste modell-/plasseringstilpasningene består editorbygg og native import; 17 nye rombilder er tatt og berørte vinkler er gjennomgått. Story-prøven består: garasjekjøring er stengt, og alle tre innganger har aktive ganglåser og lukkede dørkollisjoner. Ingen menneskelig vurdering av spillfølelse eller lyskomfort er påstått. [Oppgavelogg](../../unreal/OPPGAVER.md).

Freeform-printeren har nå fysisk papirmating og printerlyd for original, registrert pakke og separat kopi. Utskriftskøen følger jobben gjennom jobbvalg, strømbrudd og Continue; ferdige ark kan hentes uten strøm. Editorbygg og en målrettet native prøve består 26 kontroller med to disk-/Continue-runder, aktiv lydgraf og bevart original/betaling. Dette er en editorleveranse i PR379, ikke installert eller subjektivt lyttet til.

Nye Freeform-spill henter kameraet fysisk fra fotolabens arkivbenk. Eierskap lagres eksplisitt; eldre lagringer beholder sitt tidligere tildelte kamera. Bygg og 23 målrettede kontroller består: faktisk sikting/henting, eksponering, to disk-/Continue-runder, legacy-migrering og tilbakeføring til Storys opprinnelige plassering. Før-/etterbilder viser kameraet på benken og fjernet etter henting. Også dette inngår i PR379 uten installasjon.

Caliche-handelen skjer nå inne ved den eksisterende butikkdisken. Flere kjøp kan legges til én betalt pakke uten å lukke menyen; innholdet følger henting, transport og Continue og blir lagerført én gang ved GARAGE RECEIVING. Lagergrensen kontrolleres før betaling og levering, og eldre enkeltpakker migreres. Bygg og 34 målrettede kontroller med to disk-/Continue-runder består; native sikting, menyknapper og last-/leveringshandlinger er prøvd med eksplisitte spiller-/bilplasseringer. Disk og meny er visuelt kontrollert. Ingen ny full kjøretur eller installasjon er påstått.

OPS-navigasjonen er kontrollert gjennom alle seks sider med samme PC-visning. Serviceaksept og målbytte beholder nå vinduet; OVERVIEW går hjem og Escape går til rommet. Dagskøen forklarer flere oppdrag og ferdig arbeid, og tomt arkiv viser konkret neste steg. Bygg og 37 native kontroller består med gjennomgåtte skjermbilder. Tomt/utfylt arkiv og fullført dagskø bruker eksplisitte testtilstander; ingen full arbeidsreise eller installasjon hevdes.

Oppgavehint og stedvisning er samordnet for opptak, automatiske kontroller, sammenligning og arkivering. Pågående kontroller peker til måleutstyret; ferdige instrumentmålinger peker til OPS / DAILY WORK og riktig knapp. Service-/feeder-/benkoverganger og kartets butikkhenvisning er oppdatert. Bygg og 28 representative tilstandskontroller består, inkludert én disk-/Continue-runde med bevart valgt steg og nøyaktig hint. Ingen ny full spillerreise eller installasjon.

Utilgjengelige antenner reduserer nå Freeforms målerate etter tilgjengelige antennepar: 27 gir 100 %, 26 omtrent 93 % og 24 omtrent 79 %. Eksisterende minimum 24 og kvalitetsfaktor beholdes. Kapasitet og reparasjonsbehov vises separat fra receiverens tuning. Bygg og 21 kontroller består, med målte Step-vinduer ved redusert/gjenopprettet kapasitet og én disk-/Continue-runde av faktisk S-03-feil. Receiver/tracking-bilder gjennomgått. Dette er kontrollert spillbalanse i editor, ikke menneskelig balanseaksept eller installasjon.

Tittelarbeidet i PR382 gir periodiske stiliserte UFO-lys og ryddet VHS-livssyklus. Editorbygg, 12 meny-/timingkontroller og den innebygde PCM-prøven består uten motoroverlapp. Tre native tittelbilder er tatt. Installert lydnivå og menneskelig komfortvurdering gjenstår.

Separat Visitors-gjennomgang bekrefter at de tre feltforsøkene mangler produksjonskobling til verden; saken er ikke spillbart ferdig. En avgrenset rettelse bevarer planlagte feltprøver ved Continue og lar spilleren avbryte dem uten resultat eller belønning. Rettelsen i PR382 er bygget og består 12 native kontroller med én disk-/Continue-runde. Testen registrerer et eksplisitt funn gjennom det offentlige API-et; den påstår ikke fysisk gjennomføring av feltforsøket.

## Kosmisk ambientprototype, 5. november

Ekstra musikklag med original stereosyntese og valgfrie lokale NASA-/Nebula-opptak er implementert i egen kildegren. Det følger musikkstemning og musikkvolum, holder lytteplass ved mottakeren, fryser ved pause og beholder teksturen mellom sanger. Unreal-editorbygg, 56 musikk-/grafkontroller og en 72-sekunders offline-graf med tre lokale referanser består; utgangen holder seg under 0,021 peak og slutthalen er eksakt null. 21 selvstendige DSP-sjekker og lokal før/etter-skisse består også. Dette er ikke en installert spillutgave eller menneskelig lytting. [Kilde, konsept og prøveverktøy](../../unreal/Signal47/Tools/cosmic-ambient/README.md). Ingen nye opptak eller modeller er lagt i offentlig Git.

## Mottakersøk og Freeform-musikk installert, 3. november kl.15:20

Runtime-kilde `c424ac39` er installert lokalt. RECEIVER / ACQUISITION spiller nå kontinuerlig bæretone og radiostøy etter samme kvalitet som mottaksmåleren; frekvens, gain og båndbredde påvirker lyden. Musikken viker under lytting. Lukking, skjermbytte, strømbrudd og sesjonsstopp frigir mottakerlyden. Dette er instrumentrespons, ikke et opptak eller en ny fire/sju-signatur.

Freeform ignorerer stillhetsflagg fra Story-lag som ikke oppdateres der. Bymusikk får prioritet over morgenstemning; kjøring beholder sitt musikkvalg, mens hørbar radio fortsatt får lytteplass. Native prøve bekrefter kontinuerlig mottakersøk, skjerm-/strømlivssyklus og at importert musikk starter ute. Hele den tidligere rapporterte utendørsstillheten er ikke rekonstruert fra Toms økt; menneskelig lytting under videre spilling gjenstår.

Editorbygg, Linux-pakke, målrettet fysisk CRT-/uteprøve og installert Vulkan-oppstart består. 2262 installerte selvtester inkluderer faktisk renderte PCM-prøver for mottakeren og valg/hold for Freeform-by/kjøring/radio. Alle 115 personlige Saved-filer er uendret. Privat kandidat og reflink-rollback er bevart; 114,75 GB ledig etter installasjon. Bevis ligger i `~/scratch-bm/Signal47-receiver-search-20261103/`. De sju nye funnene fra Toms spilltest er åpne i [TODO](TODO.md), ikke implementert som del av lydleveransen.

## Lydmotor, NASA/Nebula og Freeform installert lokalt, 3. november

[PR375](https://github.com/Tombonator3000/SIGNAL-47/pull/375) og [PR376](https://github.com/Tombonator3000/SIGNAL-47/pull/376), runtime-kilde `cc7d3179`, er installert kl.14:11 CET. Banken laster automatisk fra pakket Content: 15 kilder og 15 oppskrifter. De fem bevarte NASA-opptakene og den kjøpte Nebula-atmosfæren finnes ved SARO-pultens REF NEXT / REF PLAY / REF STOP. NASA-referansene beholder hastighet 1 og avspilles uten løkke; referanselytting gir ingen måling, sammenligningsdekning eller funn. Originaler, proveniens og kreditering er bevart; de fem eksisterende observatorieopptakene er fortsatt i bruk. NASA-kildene er radio-/plasmamålinger gjort hørbare, mens Nebula er designet atmosfære.

Contact og svak Nebula-tekstur følger mottaker og RAW-hastighet med uendret fire/sju-signatur. VHS spiller på startmenyen; apparatbrum og lysstoffrør følger strøm og romlys. Modem er reservert for vellykket OPS-dataoverføring, også i Freeform. Freeforms musikk følger egen klokke og sted, med ro/uro/action-overganger; Storys kapittel-, fase- og TAPE A-stillhet skal ikke holde den stille. Faktisk tape- og referanselytting får lytteplass. [Bruk og kilder](../../unreal/Signal47/Tools/sound-workshop/README.md).

Linux-pakke og sluttbygg består. Offline lydgraf består for alle 15 oppskrifter, NASA-referanser og mottaker/RAW ved normal og halv hastighet. Faktisk Freeform-prøve består med 51 kontroller: importert musikk starter, lysstoffrør spiller, seks referanser virker gjennom native kontroller, musikken holdes under lytting og slippes etterpå. Installert Vulkan-prøve består med 2240 selvtester og 10 sekunders oppstart. Alle 111 aktuelle personlige Saved-filer har uendrede hasher. Lokal kandidat og forrige payload er bevart med reflink; ingen offentlig lyddistribusjon. Bevis: `~/scratch-bm/Signal47-audio-install-20261103/installed.json` og tilhørende logger.

Menneskelig lytting for klang, nivå og komfort gjenstår. Dagens ferdige musikkspor bruker frie crossfades; slag-/taktplanlegging krever verifiserte tempodata, og harmoniske broer eller separate instrumentlag krever egnet musikalsk innhold.

## Freeform feltforskning, bygget 3. november

På `codex/freeform-field-research-20261103`: Director beholder faktisk hørte taklyder, sette skikkelser og undersøkte markeringer som daterte observasjoner med grov retning, sted og eventuell foto-ID. Høye himmelbaner har egen sjelden, lagret tidsplan; bortvendt kamera og søvn skaper ingen observasjoner eller ny sjanse. Ingen levende UFO-markør.

Feltloggeren åpnes av sak 1s `access.fieldlogger`, med lånemodul, benk, kalibrering, to feltposter og fysisk transport/henting. Første målemodell gjelder lokal elektrisk støy og faktisk overlapp med SARO-opptak ved samme frekvens. Uavhengig måling av himmelsignal og Visitors-sakens import/forsøk krever Claudes nye saksmotorkall; kontrakt og tre forsøksforutsigelser står i [OPPGAVER](../../unreal/OPPGAVER.md). Hele FF-RESEARCH-04 og den naturlige reisen over to netter er ikke ferdigmeldt. Felles editorbygg med Claudes pågående sak 2-kilde, 2186 selvtester og kort Vulkan-røyktest består. Dette verifiserer logikk og integrasjon, ikke naturlig observasjon, fysisk loggerreise over to netter eller menneskelig lyd-/spillaksept. Ingen pakking eller installasjon.

## Jeep-lyd og ryddet politibil installert 3. november

Kilde `e7a4cfe3` (PR365) er installert kl. 08:07 CET. Jeepen har motorlyd fra tre CC0-opptak av Jeeper og en ny løkke for grus og jord som stiger med fart og skrens. Politibilen har dreide hjul, egne lakk-, krom- og lyktmaterialer og helt nye tonede front- og bakruter (Tripos malte ruter med utkutt er fjernet, r5 kl. 09:20); atlas og merking er bevart.

Bygg/pakke, 2150 selvtester, motorvei-UFO-jakten (14 kontroller, patruljebil synlig) og installert røyktest består. Alle 126 personlige Saved-filer er uendret. Ingen har lyttet ennå, og politibilen er ikke vurdert visuelt i spillets lys.

## Kinoplakater, dørklaring og arbeidspause installert 3. november

Kilde `501cbe81` er installert kl. 07:45 CET. To Plaza-plakater følger dagens åpne kinobygning. Caliche-dører avviser lukking rundt spilleren, og Freeform holder internkontroll og antenner under bilovergangen, sammen med spillklokken.

Bygg/pakke, 2147 selvtester, kinoens fysiske dør-/diskprøve og Freeforms faktiske overgang består. Begge feilene ble gjenskapt før retting. Alle 126 personlige Saved-filer er uendret. [Bilder og prøvegrenser](../Evidence/UnrealDeliveries/CINEMA_ACCESS_2026-11-03.md).

## Pale-bevegelser installert 3. november

Kilde `b0535f89` er installert kl. 05:29 CET. Den originale store Pale-riggen får egne bevegelser for lytting, gange, løp, vending og grep mot faktisk spillermål. Fotfeste og skritt følger forflytningen; modell, rigg, AI og lagringsformat beholdes.

Bygg/pakke, 2147 selvtester, High/Low-opptak og SC04 med fangst, nytt forsøk og lokking består. Alle 126 personlige Saved-filer er uendret. Kryping, høyde-/passasjetilpasning, full sluttanimasjon og menneskelig bevegelses-/lydvurdering står åpne. [Levering og prøvegrenser](../Evidence/UnrealDeliveries/PALE_MOTION_2026-11-03.md).

## SARO-vei og lampefundamenter installert 3. november

Kilde `7b81ddd2` er installert kl. 04:55 CET. SARO-innkjøringen får en gradvis 32-meters overgang med sammenfallende synlig vei, kollisjon og gulvhøyde. Tre stasjonslamper og åtte veilamper får terrengtilpassede fundamenter og beslag; originale stolper og lysankre beholdes.

Bygg/pakke, 2147 selvtester, 79 meter gange, automatisk kjøring begge veier og gjennomsette High/Low-bilder består. Alle 126 personlige Saved-filer er uendret. Motellfundamenter og videre armaturdetaljering står åpne. [Levering og prøvegrenser](../Evidence/UnrealDeliveries/SARO_GROUND_2026-11-03.md).

## Ward og dekodermusikk installert 3. november

Kilde `40b2fc92` er installert kl. 03:36 CET. Ward bruker egen stemmebank eller tekst uten Dale-/fortellerreserve. Tilfeldig bakgrunnsmusikk holdes under dekodersvaret og etter TAPE A ved SARO; motellet, kjøring og andre områder beholder egne regler.

Bygg/pakke, 2147 installerte selvtester, Ward15 med gjennomsette bilder og musikkens før/etter samt 12 oppfølgingskontroller i både editor og pakke består. Alle 126 personlige Saved-filer er uendret. Native lydgraf og Flow-minneretur er prøvd; menneskelig lytting og nyprosess-Continue er ikke påstått. [Levering og prøvegrenser](../Evidence/UnrealDeliveries/AUDIO_2026-11-03.md).

## Stjernehull og meteorpassasje installert 3. november

Kilde `765409cc` er installert kl. 03:01 CET. Større tomrom og en tett 36-sekunders passasje starter ved faktisk SARO-utgang etter signalet. Meny, inne og andre områder holder tiden; lagring fortsetter uten replay. High/Low har opptil ti/fem samtidige meteorer, med baner bak felles maske. F10-regnet har egen pool.

Bygg/pakke, 2141 selvtester, High/Low 100+100 kontroller med 17+17 Flow-returer, faktisk F10-komponentmåling og gjennomsette bilder består. Alle 126 personlige Saved-filer er uendret. [Bilder og prøvegrenser](../Evidence/UnrealDeliveries/METEOR_2026-11-03.md).

## Himmellys og skjermvalg installert 3. november

Kilde `8e56365b` er installert kl. 02:17 CET. UFO-lys trinn 2–5 er tydeligere, og F10-forhåndsvisning kan gjentas uten å endre naturlig progresjon eller observasjoner. Trinn 1 er uendret. Lagret Linux-vindusstørrelse bevares nå gjennom oppstartens native vinduskonfigurasjon.

Bygg/pakke, 2130 selvtester, pakket preview-prøve, fire gjennomsette trinnbilder og 89/19 display-write/read-kontroller består. Faktisk vindu, FPS/VSync, Keep, ti sekunders rollback og ny prosess er kontrollert; alle 126 personlige Saved-filer er uendret. [Bilder og avgrensninger](../Evidence/UnrealDeliveries/SKY_DISPLAY_2026-11-03.md).

## CRT-respons installert 3. november

Kilde `3efa4bd2` er installert kl. 01:21 CET. De fire fysiske CRT-bildene får oppdaterte tall uten å vente på den temporale bildehistorikken; global AA beholdes. Før/etter på High og Low viser korrekt tidlig tekst og skjuling bak rammen fra begge sider. Små bokstaver får noe grovere pikselkanter.

Bygg, pakking, 2130 selvtester, pakket fire-skjerm-prøve og installert oppstart består. Alle 126 personlige Saved-filer er uendret. [Bilder og avgrensninger](../Evidence/UnrealDeliveries/CRT_RESPONSE_2026-11-03.md).

## Automatisk tavlegruppering installert 3. november

Kilde `7b8a2a00`, [PR357](https://github.com/Tombonator3000/SIGNAL-47/pull/357), er installert kl. 00:55 CET. Kort og notater samles lokalt langs etablerte spillertråder, med plass til forankrede Findings. Manuelle og eldre lagrede posisjoner bevares. Automatisk plassering har eget lagret eierskap; stor tekst og gjenåpning beholder oppsettet. Ingen kobling eller konklusjon opprettes av sorteringen.

Bygg/pakking, 2130 selvtester og 17 native kontroller med én disk-/Flow-retur består. Alle målte kort-/Finding-grenser er uendret etter Continue; faktisk trådvekst, avvist kobling, manuell overstyring og pan/zoom er kontrollert. Dette er en eksplisitt avgrenset Slate/API-prøve. Installert kort oppstart består, og alle 126 personlige Saved-filer er uendret. [Bilder og prøvegrenser](../Evidence/UnrealDeliveries/BOARD_CLUSTERS_2026-11-03.md).

## Kollisjonsretting installert 3. november

Kilde `6706f6e3`, [PR356](https://github.com/Tombonator3000/SIGNAL-47/pull/356), er installert kl. 00:25 CET. Overlappende stol-/vegg-/skrivebordskollisjoner kan ikke lenger skyve spilleren gjennom en tidligere behandlet flate. En allerede fastlåst moderne lagring ved Dales stol flyttes bare til en nærliggende, ledig plass i samme rom, med fremdrift og synsvinkel bevart. Gyldige lagringer flyttes ikke.

Bygg/pakking, 2112 selvtester, 320 målrettede kontorkontroller og to disk-/Flow-returer består i editor og ferdig pakke. Installert kort oppstart består; alle 126 personlige Saved-filer er uendret. Prøvene bruker eksplisitte fixtures, ikke Toms personlige fastlåste lagring. [Levering og avgrensning](../Evidence/UnrealDeliveries/COLLISION_01_2026-11-03.md).

## Jeep ferdigstilt og installert 2. november

Kilde `444012cb`, [PR355](https://github.com/Tombonator3000/SIGNAL-47/pull/355), er installert lokalt kl. 23:43 CET. Kabinen har ryddet gulv/seterygger og tilpassede putesømmer. Fire hjul fra originalmodellen ruller, styrer og følger fjæringen separat på alle tre LOD-er. Levende side-/ryggespeil har et lagret Options-valg; dører lukkes etter bruk og spillerens egen kjøring har den nye kjøredynamikken. Verdensankre, instrumenter, lasting og lagringsformat er beholdt.

Editorbygg, pakking, 2112 selvtester, 691 kabinimport- og 379 hjulimportkontroller består. Native før/etter og pakkede bil-/speilbilder er gjennomsett. Ufullstendig hjulsett beholdt komplett reservekarosseri; faktisk 8,554 m kjøring med automatisk testinput bekreftet komponenter og hjultransformasjoner. Vanlig tastaturmeny, lasting og gange er også prøvd, men Jeep ble ikke nådd uten fungerende mus. Vanlig Jeep-input og menneskelig kjørefølelse er fortsatt uverifisert. Alle 126 personlige Saved-filer er hashidentiske etter installasjonen. [Bilder, levering og prøvegrenser](../Evidence/UnrealDeliveries/JEEP_FINISH_2026-11-02.md).

Nattens leverte rettelser er ferdigstilt etter Toms bestilling om commit og PR 3. november. Siste lokale installasjon er `501cbe81` fra kl. 07:45. Videre åpne oppgaver står i TODO; Claudes separate Jeep-lyd-/politibilarbeid føres i OPPGAVER. Ingen offentlig spillutgave er publisert.

## UFO-bortføring og motorveijakt installert 2. november

UFO-leveransen, kilde `97b58e3c` i [PR354](https://github.com/Tombonator3000/SIGNAL-47/pull/354), er installert lokalt kl.20:45 CET. Tre underagenter har implementert og kryssvurdert felles røde/hvite UFO-lys, lyskontakt på vei og terreng, sheriffjakt og en egen følgevariant som kan unnslippes. Spilleren beholder styringen og kan stoppe eller forlate hendelsen. Synlig UFO kan fotograferes gjennom den eksisterende original-/OPS-økonomien. Freeforms nærpassering har fast verdensrute, sammenfallende lyd og korrekt avslutning ved sceneskifte. Spiller-/bilbortføring beholder 47-sekundersmekanikken med fysisk lys; finalens eksisterende underside har varmere lys.

SC03 løfter og fjerner Mara også når spilleren ser bort. Forsvinning og faktisk observert bortføring lagres separat; usett forsvinning gir egen undersøkelse/rapport uten oppdiktet observasjon. Vogn og personer er flyttet samlet omtrent 4,6 m øst til åpen plass utenfor det faktiske pumpetaket. Fem native siktstråler bekrefter fri løftekolonne. Lagring midt i løftet og etter avreise bevarer fase og slukker fullførte effekter.

Editorbygg og pakking består. Installert binær består 2078 selvtester og isolert titteloppstart. Målrettede prøver: nærpassering/foto/Low/komfort 16 kontroller, sheriffjakt 14, egen flukt 15, pakket Low-jakt med fortsatt kjøring 14, og pakket SC03 sett/usett 22 kontroller og tre disk-/Flow-returer hver. Spiller- og billyskontakt samt finalens varme underside er kontrollert i faktiske pakkebilder. Harnessets 26 lette tester, 38 manustester og ti identiske genererte eksportfiler består. Alle 125 personlige Saved-filer er hashidentiske etter installasjon.

SC03-prøvene bruker en uttrykkelig lokal posisjonsfixture og ordinær interaksjon/dialog/lagring; de beviser ikke hele reisen gjennom Caliche. Den lengre automatiske ruten stoppet ved pumpe-/takstolper og er fortsatt uverifisert. Menneskelig vurdering av tempo, lyd og komfort gjenstår. Seks UFO-scenarioer og kjørevalg står i [gameplay-harnesset](../../unreal/Signal47/Tools/gameplay_audit/README.md); F10 har «UFO encounters» for lokal prøving. Private bilder og installasjonskvittering ligger i `~/scratch-bm/Signal47-ufo-20261102`. Offentlig nedlasting er ikke oppdatert. Egne motorjobber er avsluttet, reservasjonen frigitt; kandidat/cache og forrige verifiserte pakke beholdes til neste samlede opprydding.

## Gameplay, dagbok og fotoøkonomi installert 2. november

Gameplaypasset er flettet gjennom [PR352](https://github.com/Tombonator3000/SIGNAL-47/pull/352), kilde `9ad74ff0`, og installert lokalt kl.19:36 CET. Receiver, printer, OPS og dagbok bruker stadiumsbestemt neste handling; opptak pauser ved ugyldig mottak, originalens pulser beholdes, og servicefokus, eldre jobber, nødutlegg og tapte nattkast er rettet. TAB har seks hovedfaner, valgfri trinnvis hjelp, søk i egne dokumenter og faktisk utstyr/lager. Fenomenfoto kan registreres fysisk ved OPS for $20 én gang per hendelse; fotografiet må finnes som original. Nærvær ved trafo og array bruker eksisterende synlige figurer. Kubortføring og sheriff-/byhendelser er fortsatt forslag i TODO.

Oppdatert lokal pakke og editor består 2060 selvtester. Fotoprøven med fysisk spor består 22 kontroller og to disk-/Flow-returer, inkludert ubetalt og betalt gjenopptakelse, manglende original, avstandsavslag og gjentatt innlevering. Dette er eksplisitt plassering, ikke en naturlig hendelse. Nattfigur ved trafo består separat prøve med 31 kontroller og to disk-/Flow-returer. Motivområdet måles i den beholdte originalen; den erstattede usynlige silhuetten blokkerer ikke lenger figurens egen fotostråle. Storys SARO-løkke består 167 kontroller og ni disk-/Flow-returer. Harnessets 26 lette tester består.

En agent uten kildekodefasit fullførte vanlig tastatur/mus-rutine fra tracking til printer og OPS, med $120 til $140, og Save/title/Continue bevarte original og fremdrift. Prøven nådde naturlig kl.23:06 fra08:00 i isolert sak. Forsyningsreise og to hele døgn er ikke ferdig vurdert. Funn fra prøven er rettet i kilden: større skyverfelt, hele fanenavn ved stor tekst, ryddig Kit-til-Map, tydelig printer-/bilplassering, forklaring av automatisk referansescan og fjernet feilaktig Story-migrasjonsmelding i Freeform. Stor tekst og historikk-knappen er visuelt kontrollert i den nye pakken. En kort vanlig Fortsett-prøve bekreftet Kit-budsjett, kart og guide. Videre native reise er blokkert av museadapteren: verken ny uinput-mus eller eksperimentell XTest ga pålitelig bevegelse/treff på dette skrivebordet. Den isolerte saken er lagret ved kl.00:21; teknisk venting regnes ikke som gameplay. CRT-etterbilde ved raske tekstendringer er avgrenset som egen åpen oppgave. Installert titteloppstart i isolert profil består; binærfilen samsvarer med kandidaten, og alle 124 personlige Saved-filer er hashidentiske. Den offentlige nedlastingen er ikke oppdatert.

## Ny Linux-nedlasting 2. november

[Linux-utgaven er publisert](https://github.com/Tombonator3000/SIGNAL-47/releases/tag/playtest-linux-2026-11-02) gjennom [PR344](https://github.com/Tombonator3000/SIGNAL-47/pull/344). Den bruker det verifiserte bfa1c26d-bygget med Play.sh, programmeny-/skrivebordssnarvei og automatisk descriptor-buffer for RTX 50. Andre GPU-er beholder standardvalget. Tolv startertestgrupper, 112 pakkede scenarioer, nattkontrakt i editor (106 kontroller / åtte restores) og oppstart fra de tre faktiske ZIP-arkivene består. Ny mottakerprøve på RTX 5090 gjenstår; tidligere testpakke ble bekreftet startet. [Levering og prøvegrenser](../Evidence/UnrealDeliveries/LINUX_RELEASE_2026-11-02.md).

ARRAY-03 er implementert i eksisterende S-03-kabelskap: original dør åpnes og servicedelene sitter inne i skapet. Den ekstra servicekonstruksjonen er fjernet. Installert via [PR345](https://github.com/Tombonator3000/SIGNAL-47/pull/345), runtime `55990d45`: pakking, 1997 selvtester, 58 servicekontroller/fire diskreturer og installert røykprøve består. 161 Saved-elementer er uendret. [Før/etter og prøvegrenser](../Evidence/UnrealDeliveries/S03_CABINET_2026-11-02.md). Deretter fortsetter prioritert TODO til Tom stopper arbeidet.

## Lokal oppfølging 2. november

Meny-/pause-VHS er installert fra `50e9aea4`, [PR349](https://github.com/Tombonator3000/SIGNAL-47/pull/349). Tracking-rader, dropouts og svak fargeuro går på Slate-tid og følger bilde-/komfortvalg. Pakking,2006 selvtester, gjennomsett pausebilde og10sekunders installert tittelprøve består;161 Saved-elementer bevart. Menneskelig vurdering av bevegelsens styrke gjenstår.

Motellskiltets lokale nattglød og tydeligere APPLY DISPLAY/status er installert fra `741db904`, [PR346](https://github.com/Tombonator3000/SIGNAL-47/pull/346). Pakking,1997 selvtester, eksisterende Slate-/lagringsprøve47 og kort installert titteloppstart består;161 Saved-elementer uendret. Nattlig før/etter er gjennomsett. Skjermmodusbekreftelse/rollback og menneskelig neonaksept gjenstår. Offentlig nedlasting er fortsatt det separate verifiserte bfa1c26d-bygget.

## Nattskiftet 1. til 2. november er avsluttet

Sluttkontroll 2. november kl. 08:01 CET. Sju nattoppdateringer var installert ved morgenkontrollen; nattens siste spillversjon var `bfa1c26d` fra kl. 07:03. Siste pakke består 1997 selvtester og installert Fortsett. Alle 164 personlige Saved-elementer er bevart.

Natten leverte felles fysisk Story-/Freeform-PC og signalveiledning, lokal S-03-service og Jeep-last, lagrede rombrytere og dagsstyrte utelys, utstyrsrespons og en reaktiv lyshendelse, fungerende bevisinnlevering, sammenhengende Station01-adgang, telefon-/gjerde-/motellskiltrettelser, åpen Alderete-gård og synlig trafostrøm med tett rampeskjøt. De sju leveringsavsnittene nedenfor beskriver faktisk prøving og begrensninger.

Fortsatt åpent: WORLD01s svarte terrengstriper, WORLD04s SARO-veggfeil, motellkontorets rapporterte veggfeil og den eldre SARO-renderstansen. Survey-polering, finere motellneon og menneskelig lytte-/spillaksept gjenstår. Den siste 48,5 m inngangs-/OPS-/Rest-prøven gjenskapte ikke veggfeilen; ingen årsaksretting er påstått. [Åpne oppgaver](TODO.md).

Alle ferdige endringer er sikret gjennom PR-er til main. Egne motorjobber er avsluttet, og den private diagnosekoden er tatt ut igjen. Engangsautomasjonen `signal-47-nattskift-22-08` er slettet. De tre tidligere beskyttede untracked-områdene er urørt. Ingen ny rydding eller spillinstallasjon inngår i morgenkontrollen.

## Sjuende nattleveranse: lukket skjøt ved traforampen

Runtime `bfa1c26d`, [PR340](https://github.com/Tombonator3000/SIGNAL-47/pull/340), er installert 2. november kl. 07:03 CET. Grusen møter rampens sider og tå på alle tre LOD-er. De øvrige Field-modellene/materialene, gulv og T02-ankre er bevart; kulverten beholdes som fungerende T02-referanse.

Pakke/1997 selvtester, 15 kontroller og omtrent 12 m vanlig gange samt gjennomsette bilder med samme kamera før/etter består. Storys lokale inspeksjons-/diskprøve og installert Fortsett består; 164 Saved-elementer er uendret. [Levering og prøvegrenser](../Evidence/UnrealDeliveries/SARO_SUBSTATION_APRON_2026-11-02.md).

## Sjette nattleveranse: synlig trafostrøm gjennom reparasjon

Runtime `62b5eaa4`, [PR338](https://github.com/Tombonator3000/SIGNAL-47/pull/338), er installert2. november kl.06:39 CET. Trafoen har bevegelige buer oppover/mellom støttene og romlig summing/knitring i begge moduser. Freeform-feil og faktisk isolering/reparasjon driver effekten; Low og komfort beholder bevegelsen. Storys manusporter beholdes.

Pakke/1997 selvtester,31 målrettede kontroller/én ordinær isolert Fortsett og fire gjennomsette pakkede bilder består. Installert Fortsett består;164 Saved-elementer er uendret. Toms lytting/spillaksept og rampeskjøten gjenstår. [Levering og prøvegrenser](../Evidence/UnrealDeliveries/SARO_SUBSTATION_LIVE_2026-11-02.md).

## Femte nattleveranse: fungerende innlevering og presist dagslys

Runtime `2e1cef62`, [PR335](https://github.com/Tombonator3000/SIGNAL-47/pull/335) og [PR336](https://github.com/Tombonator3000/SIGNAL-47/pull/336), er installert 2. november kl. 05:45 CET. En skjult Freeform-brukshandling på Records-permen er rettet. Hele observasjon-/kontroll-/lytte-/papir-/arkivreisen kan gjennomføres og gjenfinnes etter vanlig Fortsett. Aktive Caliche- og motellutelys følger dagslyset; blandet Office-glød beholder taklyset inne.

Pakken består 1 995 selvtester, helreise med 93 kontroller/94,79 m/én Fortsett og 336 lyskontroller med seks pakkede dag-/nattbilder. Installert Fortsett består; 164 personlige Saved-elementer er uendret. Motellvegger og WORLD01/04 er fortsatt åpne. [Bilder, resultat og tydelige prøvegrenser](../Evidence/UnrealDeliveries/SARO_EVIDENCE_LIGHT_2026-11-02.md).

## Fjerde nattleveranse: åpen Alderete-gård og tilgjengelig last

Runtime `19b0ab0b`, [PR331](https://github.com/Tombonator3000/SIGNAL-47/pull/331) og [PR332](https://github.com/Tombonator3000/SIGNAL-47/pull/332), er installert 2. november kl.04:00 CET. Freeform har åpen kjørbar gårdsvei, terrengtilpasset placeholdergård og ni kuer med samordnede foto-/kollisjonsankre. Story beholder sin stengte port og originalplassering. Last kan velges fysisk gjennom Jeepens brede interaksjonsfelt og tas ut/inn etter Fortsett.

Pakke/1 995 selvtester, hel native reise 24 kontroller/ 249 m bil/124 m gange/3 restores og to pakkede gårdsbilder består. Installert Fortsett består; 164 personlige Saved-elementer er uendret. WORLD01/04 og motellvegger står fortsatt åpne. [Bilder, omfang og prøvegrenser](../Evidence/UnrealDeliveries/SARO_ALDERETE_2026-11-02.md).

## Tredje nattleveranse: reaktivt lys og ett motellskilt

Runtime `20252b01`, [PR329](https://github.com/Tombonator3000/SIGNAL-47/pull/329), er installert2. november kl.02:12 CET. Ekte OFF-betjening kan gi en sjelden lagret lyshendelse ved retur; original og fysisk kontroll kan undersøkes og arkiveres. Gamle OFF-saves armerer ingenting. Det store doble motellskiltet og fjernkopien er fjernet, med sterkere nattlys på det gjenværende skiltet. Storys manus/fotoankre beholdes.

Pakke/1993 selvtester, reaktiv spillerreise22/3 restores og to pakkede motellprøver består. Installert Fortsett består;164 Saved-elementer er uendret. WORLD-01/04 ble ikke gjenskapt og står fortsatt åpne. [Bilder og tydelige prøvegrenser](../Evidence/UnrealDeliveries/SARO_REACTIVE_MOTEL_2026-11-02.md).

## Andre nattleveranse: rombrytere og sammenhengende Station 01-rute

Runtime `f96349fd`, [PR327](https://github.com/Tombonator3000/SIGNAL-47/pull/327), er installert2. november kl.01:10 CET. Fire fysiske SARO-rombrytere lagrer spillerens valg uten å slå av instrumentene. Freeform får faktisk bevegelses-/relérespons; Station 01 beholder det delte landskapet og er tilgjengelig til fots i Freeform. Dobbelt dekorativt gjerde er fjernet, og blå telefonmodell gjenbrukes ved bensinstasjonen. Props-styrte fasade-/canopylys følger dagslys; øvrige dekormaterialer gjenstår.

Pakke/1982 selvtester, fire brytere42, service/lyd53 med3 restores og sammenhengende2,88km stationreise14 med hut-Continue består. Pakket ressurskontroll og installert Fortsett består;164 Saved-elementer er uendret. Svarte terrengstriper WORLD-01 er fortsatt sett; WORLD-04s veggfeil er uavklart. [Bilder, omfang og prøvegrenser](../Evidence/UnrealDeliveries/SARO_LIGHT_WORLD_2026-11-02.md).

## Første nattleveranse: fysiske PC-er, S-03 og billasting

Runtime `b8e1d3fb`, PR325, er installert1. november kl.23:57 CET. Story og Freeform deler fysisk CRT-/båndbetjening. Mottakeren har signalgraf, reell mottaksprosent og tydelig neste handling; hele visningen ligger innenfor glasset. S-03 har nåbar lokal service, og bruk av den parkerte Jeepen med pakke laster den før kjøring. Freeform-kontoret oppdaterer og lagrer dør/skuff korrekt uten Story-avreise. Registrerte ordinære utelys følger dagslyset; noen dekormaterialer og rombrytere gjenstår.

Bygg/pakke,1974 selvtester, Story-arbeidsreisen183/9 restores, Freeform transport/service47/3, utstyr77/2, kontor15 og pakket fire-PC-kontroll22 består. Installert Fortsett består;164 Saved-elementer er uendret. WORLD-04s opprinnelige veggfeil er fortsatt uavklart. [Bilder, omfang og prøvegrenser](../Evidence/UnrealDeliveries/SARO_NIGHTSHIFT_2026-11-01.md).

## Antennefundamenter har bakkekontakt

Runtime `5ea2803d` er installert1. november kl.20:31 CET. Alle27 antenner får betongforlengelser under de fire føttene. Antennestyring, bevegelige pivoter og servicepunkter beholder plasseringen. Bygg/pakke,1957 selvtester,108 fundamentinstanser og gjennomsett pakket dagslysbilde består; installert Fortsett består og158 Saved-elementer er uendret. [Før/etter og prøvegrenser](../Evidence/UnrealDeliveries/ARRAY_GROUNDING_2026-11-01.md).

Denne eldre fundamentleveransen omfattet ikke PC-/lysarbeid; se den nyere nattleveransen ovenfor for MODE-08/LIGHT-01/02.

## Freeform-startmeny oppdatert og installert

Runtime `4d38c76f` er installert1. november kl.19:58 CET. Startvalget har egen fokusbar meny, eksplisitt tilbakevalg og ingen avbrytelse ved bakgrunnsklikk. Fulle lagringsplasser beholder Freeform-navnet. QUIT-klikkrettelsen fra PR315 inngår.

Pakking,1957 selvtester, fire automatiserte Slate-menyreiser og installert Fortsett består;155 Saved-elementer er uendret. Den opprinnelige returfeilen ble ikke gjenskapt, så brukerens bekreftelse på den nye menyen gjenstår. [Prøver og begrensninger](../Evidence/UnrealDeliveries/FREEFORM_MENU_2026-11-01.md).

## Vegetasjon og raytracing-overlegg rettet

Runtime `867dd44a`, PR314, er installert kl. 18:04 CET. Plantedekket beholdes rundt kameraet; Linux omgår feilaktige occlusion queries, og det røde raytracing-utvikleroverlegget er fjernet. Vanlig kamera-/avstandsculling og eksisterende artsgrenser beholdes.

Editorbygg, pakking, 1957 selvtester, fem faktiske kameraretninger og installert Fortsett består. Alle 151 personlige Saved-elementer er uendret. [Før/etter og prøvegrenser](../Evidence/UnrealDeliveries/VEGETATION_2026-11-01.md).

## Fysisk Freeform-utstyr og nye modeller installert

Runtime `b98c6fe1`, PR311/312, er installert kl. 16:35 CET. Freeform betjenes på fire faktiske CRT-skjermer og spolebåndknapper ved telefonen. Lagrede dagskort varierer de faktiske innstillingene; eksisterende regissør med 16 hendelsesfamilier beholdes. Toms tidsriktige Tripo-pumpe fyller den parkerte servicebilen med målt betaling. Jeepens frontruteramme og speil er rettet i egen Blender-derivat. Den parallelle 47-effekten etter fullført Story inngår.

Pakken består 1957 selvtester, 77 Freeform-kontroller / 2 restores og 11 tittelkontroller. Installert Fortsett består; 149 personlige Saved-elementer er uendret. Naturlig kjøretur, menneskelig lesbarhet/lytting og flerdøgnsbalanse gjenstår. [Levering, bilder og prøvegrenser](../Evidence/UnrealDeliveries/FREEFORM_EQUIPMENT_2026-11-01.md).

## Tittelen mister47 etter fullført Story

Samordnet runtime `b98c6fe1`, med PR311 og PR312, er installert kl.16:35 CET. Etter siste fotografi i Story-finalen skurrer og forskyves bare47 før tallet forsvinner. Fullføring og vist effekt lagres separat fra sakene og beholdes etter omstart. Freeform eller utviklerhopp låser ikke opp; rolig modus får myk uttoning.

Pakken består1 957 selvtester og11 målrettede tittelsjekker, med faktiske før/under/etter-bilder. Den installerte Fortsett-prøven består, og149 personlige Saved-elementer er uendret. Slutt- og Slate-aktivering er erklærte fixtures; menneskelig full gjennomspilling og lytting hevdes ikke. [Levering og prøvegrenser](../Evidence/UnrealDeliveries/TITLE_ERASURE_2026-11-01.md).

## Lengre Freeform-natt og fysisk servicearbeid installert

Nyeste lokale oppdatering er runtime `35adb849`, installert kl. 12:59 CET via PR310. Freeform bruker 30 minutter dag og 45 minutter natt innen samme 75-minuttersdøgn. Valgfri serviceordre på OPS beholder neste handling gjennom diagnose, lokal reservedel eller ny forsyningstur, fysisk relé-/donorlevering, reparasjon og signert bevegelsestest. Pakke og gratis servicekasse kan bæres, settes ned/slippes og gjenopptas etter lasting; frihåndsfysikk er avgrenset til disse. Kart/rutehjelp og sperre mot usikret biltransport inngår.

Pakke med 1932 selvtester, 45 målrettede kontroller/3 restores og installert Continue består. Personlig Saved er uendret. Den isolerte gamle SARO-saken består fire pause-/gjenopptaksrunder, tre faktiske OPS-handlinger og minst 120 sekunder etter AUTO HOLD i synlig High/HWRT/Vulkan-vindu. Vulkan-rotårsaken er fortsatt åpen. Naturlig hel kjøretur, flerdøgnsbalanse og menneskelig fysikk-/skrekkaksept gjenstår; testen bruker erklærte plasseringer. Se [levering og prøvegrenser](../Evidence/UnrealDeliveries/FREEFORM_JOURNEY_2026-11-01.md). Alle tidligere leverte Jeep-/dør-/radio-/Story-rettelser fra main inngår.

## Bærbar SARO-radio og alienvarsler installert

Runtime `af6cc33c`, PR308, er installert kl.09:41 CET. Feltradioen kan hentes fra kontrollromspulten og lagres med saken. Aktive aliens nær spilleren driver skurring og korte prioriterte nærvær-/oppdagelse-/jaktcues; Rom6-radioen og vanlig Foley beholdes. Gamle saker kan fortsatt hente radioen.

Editorbygg,1924 selvtester, målrettet faktisk pickup/Flow/nærvær utenfor bildet, normal Linux-pakke, før/etter-bilder og installert Fortsett fra isolert eldre SARO-sak består.149 Saved-elementer/118 filer er uendret. Linux-pakken har internstarter-/payloadkontroll og generisk forhåndssjekk, men kameratens grafiske Arch/niri/RTX5090-start er fortsatt uverifisert. SARO-renderstansen er åpen. Gjeldende og to eldre testpakker er beholdt, ferdige cook-/stagingcacher ryddet; omtrent24,3GB er ledig. [Levering og grenser](../Evidence/UnrealDeliveries/FIELD_RADIO_2026-11-01.md).

AnyScene er lagt i prosjektbiblioteket via bibliotek-PR10: [gjennomgang](https://github.com/Tombonator3000/prosjektbibliotek/blob/main/docs/ANYSCENE.md). Brukbar Blender-/lookdev-referanse; Linux/Unreal-runtime er UNVERIFIED, og ingen betalte genereringskall er gjort.

## Titler og manuell telefonoppfølging installert

Runtime `0460a428`, PR305/306, er installert kl.08:53 CET 1. november. Pause, Fortsett, lagringskort, notatbok og overgangskort bruker fortellingstitler uten kapittelnummer, også for eldre metadata. Ny overgang til The Amended Record beholder spillerens posisjon/blikk; telefonen ringer ved kontrollromspulten og må besvares manuelt. Interne ID-er, Ward-fakta og lagringsformat er bevart.

Editorbygg, målrettet scenestart/posisjon/ringing og ferdig pakke med1910 selvtester består. Faktisk pause før/etter og installert Fortsett består;149 Saved-elementer/118 filer er uendret. SC04/Jeep/Freeform inngår. Menneskelig lyd-/overgangsaksept og den gamle SARO-renderstansen står fortsatt åpne. [Levering og prøvegrenser](../Evidence/UnrealDeliveries/CHAPTER_PHONE_2026-11-01.md).

## SC04-dørpassering og fysisk tilbaketrekning installert

Runtime `2d7e5c1a`, PR304, er installert kl.08:11 CET 1. november. Ruten går med klaring rundt åpent korridordørblad; kroppsguarden/kvitteringen bruker riktig dør-ID; et bestemt ikke-solid dirt-overlay blokkerer ikke lenger full kollisjonssveip; jakten fullfører arkivåpningens rute før direkte styring. Eksisterende utvendig nordsti og avgrensede romgrenser gir fysisk tilbaketrekning fra øst uten ny historisk inngang eller teleport.

Editorbygg, 1909 selvtester og én målrettet native `sc04doors`-prøve med 14 kontroller består i editor og pakke. Synlig Tripo nekter lukking, passerer videre og tillater vanlig lukking. En uttrykkelig merket østlig rom-fixtur bekrefter sikt uten nåbar jakt og fysisk tilbaketrekning etter sikring, med alle fire originaler intakt. Installert Fortsett består på isolert original lagringskopi; 149 Saved-elementer/118 filer er uendret. Gjeldende og to eldre testpakker beholdes. Menneskelig input-/animasjonsaksept og den separate service-yard-regien står åpne. [Levering og prøvegrenser](../Evidence/UnrealDeliveries/SC04_DOORS_2026-11-01.md).

Den separate SARO-renderstansen er fortsatt uavklart. Syntetisk AUTO HOLD-avspilling fra lagringskopi består faktisk terminalhandling og 100 sekunder High/HWRT/Vulkan; 129 GPU-observasjoner topper på 6197 av10240 MiB uten observerte kernelhendelser. Dette er ikke den opprinnelige lange økten eller bevis for krasjårsak.

## Jeep-innside og SC04-oppfølging installert

Jeepens tilpassede Blender-innside og sju native deler er lokalt installert kl.02:18 CET 1. november fra runtime `e944b8ed`, PR301. Separat ratt følger styringen; runde instrumenter, kilometerteller og radio bruker levende spillsignaler. Pedaler, gir-/4WD-spak, hanskerom og kompasshus inngår. Originalmodeller og redigerbare kilder er bevart. Olje-/volt-skivene er kosmetiske, og separat hjulrigg står fortsatt åpen.

SC04 avviser utilgjengelige jaktruter, tar hensyn til synlig kropp ved dørbladet og krever faktisk kontorankomst ved telefonlokking. Fysisk tilbaketrekning etter sikrede kontrollromsdører fra main er samordnet. Lampeinsekter er redusert til 5–10 mm uten lyse avstandsklumper. Freeform inngår fortsatt.

Editorbygg, 1906 selvtester, sju native interiørdeler med tre LOD-er, målrettede Vulkan-bilder, SC04short med 17 kontroller, pakking og kort installert røykprøve består. Alle 149 Saved-elementer, inkludert 118 personlige filer, er uendret. Gjeldende og to eldre testpakker beholdes. Enkelte konkrete dørpasseringer og den eldre SARO-renderstansen er fortsatt åpne; menneskelig kjøre-/lyd-/skrekkaksept er ikke erstattet av bildene. [Levering og prøvegrenser](../Evidence/UnrealDeliveries/JEEP_INTERIOR_2026-11-01.md). Nattarbeidet er avsluttet ved søndag 1. november kl.09; automasjonen er slettet. Tom har deretter bedt om ny TODO-fortsettelse.

## Freeform lokalt installert

Freeform er implementert via PR297, pakket fra runtime `0f8f946e` og installert kl. 01:47 CET 1. november. Velg **NEW FREEFORM** for vedvarende døgn uten Story-slutt: daglige SARO-jobber, aktive arbeidsstasjoner, faktisk antenneservice, fysisk papirarkiv, forsyninger og transport, feeder/aggregat, 16 kontekststyrte hendelser og tre mysterielinjer. Story og eldre lagringer beholder egen identitet.

Pakke og 1902 selvtester, 248 native kontroller, 21 disk-/Flow-gjenopprettinger og installert Continue består; personlig Saved er uendret. Døgn er akselerert og hendelser valgt eksplisitt i prøven. Naturlig flerdøgnsbalanse, menneskelig kjøring/lytting/skrekkaksept og nytt nabobygginteriør gjenstår. Testbenken er tilgjengelig ved fasaden. Se [levering og prøvegrenser](../Evidence/UnrealDeliveries/FREEFORM_2026-11-01.md). Den eldre SARO-renderstansens utløsende årsak er fortsatt uavklart.

## Tripo-flåte, motellretting og varm solnedgang

Tom avsluttet spilltesten og ba om fullføring. Fem originale Tripo-modeller er bevart privat og klargjort i Blender med PBR og tre LOD-er. Nærmodellene er redusert fra 3 769 015 til 364 631 trekanter. Jeep erstatter servicekjøretøyet, den gamle SARO-trucken står i sideparkeringen, og dinerens trekkvogn og politibil er erstattet med Toms modeller. Politidøren beholder faktisk hengsel og interaksjon. UFO-ene har egne F10-forhåndsvisninger; historiens finale er bevart. Jeepens sammenbygde kildehjul er ennå ikke separat animert.

Caliche og motellets faktiske LOD-er bruker nå samme FBX-koordinatramme. Store motellskilt finnes også i nærverdenen, og hele bassenget er flyttet bak romrekken med terrasse, gjerde, adkomst og terrengkutt. TV-en oppdaterer filmer og lyd også i åpningsfasen. Terminalens viste 100 % og godkjenning bruker samme avrunding. Solnedgangen har egen varm ravgul horisont og gyllent skylys med kjøligere skygger, uten å endre nattprofilen.

Editorbygg, 1838 selvtester, faktiske filmrammer/lydklokker, inn-/utkobling av de to UFO-ene og målrettede bilder består. Kilde `c8c8fa89` er pakket og installert kl.23:55 CET via PR298/299. Pakken består 1838 selvtester og faktisk TV-film/lyd; installert startfil, solnedgang og jeep-førerplass består. Motellruten består 60 punkter, 14 interaksjoner og isolert disk/title/Continue. Alle 149 Saved-elementer, inkludert 118 personlige filer, er uendret. To eldre genererte payload er pensjonert; gjeldende bygg og to eldre beholdes. [Levering og prøvegrenser](../Evidence/UnrealDeliveries/TRIPO_MOTEL_2026-10-31.md). [Skript og begrensninger](../../unreal/Signal47/Tools/tripofleet/README.md).

## Aktive SARO-arbeidsstasjoner og antenneservice

Toms utvidede SARO-løkke er implementert og lokalt installert fra runtimekilde `3e723bba` kl.18:56 CET. En ny natt bruker venstre PC til antennestatus/diagnose, høyre PC til faktisk antenneretning, mottakeren til opptak, lydutstyret til original-/kontrollsammenligning og operasjonsterminalen til registrering. S-03 krever fysisk kontaktreparasjon og synlig lokal bevegelsestest. Merket papirpakke må hentes fra skriveren og legges i arkivmappen. Alle 27 antenner beveger seg; normalreferansen har fempunktsmåling, og opptak venter på stabil faktisk retning. Den nyeste Roswell-koden fra main inngår.

Editor og pakke består **163 målrettede kontroller, 9 disk-/Flow-gjenopprettinger og 1819 selvtester**. Installert startfil og Fortsett består med isolert kopi av saken; alle 152 personlige Saved-elementer er uendret. Prøv med **ny natt** for hele arbeidsflyten; eldre saker får ikke nye tilbakevirkende krav. Dette er skriptstyrt SARO-prøve, ikke helnatts-/menneskelig spillaksept. [Levering og bevisgrenser](../Evidence/UnrealDeliveries/SARO_WORKSTATIONS_2026-10-31.md). [Separat Freeform og senere nabobygg](../Design/Story/SARO_STORY_FREEFORM.md) står fortsatt i TODO. Midnattsforløpet og Story-slutten er beholdt.

## Oppfølging: Roswell armer og bakke-AI

Tom fant armklipping og stillestående Curious/Hunt. Rettingen bruker faktisk native referanserigg for armsidene, roterer rutebudsjettet rettferdig mellom individer og måler gulvhøyde ved hvert fysisk steg. Utvidet dev-plassering finner flere gyldige frontposisjoner uten å omgå kollisjon. Editorbygg, 1824 selvtester og strengere SARO-prøve består: hver av seks bakkeindivider beveger seg med egne fotkontakter og lyder i både Curious og Hunt. Native armprøve dekker fem positurer forfra/fra siden. Runtime `130f975f` er pakket og installert kl.20:03 CET; kort installert prøve av ståtid, pause og alle seks Curious-figurer består. Alle 155 personlige Saved-elementer, inkludert 126 filer, er uendret. [Levering og prøvegrenser](../Evidence/UnrealDeliveries/ROSWELL_REPAIR_2026-10-31.md). Naturlig møtefrekvens og menneskelig lyd-/spillaksept står fortsatt åpent.

## 0.1 levert: liten Roswell-alien

Tom har prioritert liten Roswell-alien foran resten av arbeidet: referansebilder, faktisk Tripo3D-modell, Blender, Unreal og bruk i Glimpse-møtene. To modellreferanser er generert og lagret privat. Den nye H3.1-modellen er generert fra frontreferansen i Tripo3D, retopologisert og rigget der, klargjort i Blender til 1,20 m med PBR-kart og tre LOD-er, og importert som en separat native Roswell-figur. Alle tre faktiske render-LOD-er har riktig størrelse/retning. Native Vulkan-før/etter viser vinduspeek, hodevending og plantet dukking helt bak karmen; 1778 selvtester og kort røyktest består. Dette er en kontrollert kamera-/modellprøve, ikke naturlig helnattsspilling. Linux-pakken `48ba239e` ble først installert kl. 17:02 CET og inngår i den nyere SARO-installasjonen over, med 1778 selvtester og pakket/installert vindusretrett. 124 personlige Saved-filer er uendret. [Levering og bevisgrenser](../Evidence/UnrealDeliveries/ROSWELL_INSTALL_2026-10-31.md). Den store jakt-alienen beholdes. Se delstegene i [TODO](TODO.md).

Utvidelsen med nysgjerrig gruppe-AI er nå implementert og bygget: individuelle minner om faktisk sett/hørt spiller, lytting, lusking, titting, fysisk skjul/flukt, egne riggposer og kontaktstyrt romlig Foley. F10 velger 1/2/3/6, åtte sekunders ståprøve, nysgjerrig oppførsel, eksplisitt testjakt, tak og samlet nullstilling. Dev-figurene oppdateres også i åpningsfasen. Synlig Annex-tak fikk avgrenset query-støtte etter at vindusutskjæringen hadde fjernet takets fysikk; støtte opprettes bare etter kontroll av dagens synlige taktriangler. Editorens målrettede Vulkan-prøve består med seks kropper, pause, bevegelse/lydkontakt, jakt, seks faktiske takvandrere og rydding. Pakke med 1804 selvtester og hele den avgrensede AI-/takprøven består. Runtime `de8962fa` er installert kl.18:22 CET, med kort installert prøve av seks kropper, ståtid, pause og lusking/lydkontakt; 124 personlige Saved-filer er uendret. Den nyere pakken inkluderer SARO Story-løkken over. [Levering og prøvegrenser](../Evidence/UnrealDeliveries/ROSWELL_AI_INSTALL_2026-10-31.md). Lydprøve er generert, men menneskelig lytting, naturlig møtefrekvens gjennom en natt og visuell spillaksept er fortsatt åpne vurderinger.

## Blender-/Tripo-materialer og separate lysoppsett

[Lookdev-skriptpakken](../../unreal/Signal47/Tools/lookdev/README.md) er laget etter Toms bestilling: selektiv materialforbedring, maskert overflateslitasje/bump, tynn og solid glassvariant, fysisk daghimmel, solretning/eksponering, egen nattrigg og avgrenset scattering/tåke. Original geometri, UV-er, transformasjoner og riggdata bevares. Blender 5.2.2-prøven består med 36 materialkontroller, dag/natt-bytte, åtte 512² PBR-kart, FBX og samme-kamera før/etter samt nattpreview. Ni importplankontroller består. En eksisterende H31-Tripo-GLB er også importert, materialforbedret og eksportert med fire bakte kart og uendret geometri. Native UE 5.8.4-editorprøve med NullRHI har opprettet fire materialgrafer, åtte teksturer og separate dag-/nattkart med native lys/tåke uten editorfeil. NullRHI er editor-/API-kontroll, ikke grafisk spillaksept.

Første produksjonspass er nå koblet til SARO og Sierra Motor Court: 17 native materialvarianter er klargjort, og runtime bruker variantene på 47 slotter (44 SARO, 3 motell), med bevart tekstur-/normalgrunnlag, egen overflatemaske og avgrenset vindusglass. Dynamiske materialer og Room6s levende glass er unntatt. Separate dag-/nattprofiler går gjennom eksisterende sol, himmel, eksponering og tåke; ingen ekstra himmelrigg opprettes. SARO-veggarmaturenes retning og kildestørrelse er rettet uten økt candela eller endrede strømkurser. Native editorbygg og samme-kamera før/etter i editorens `-game` på Vulkan består, inkludert kontrollrom, korridor, motell ute/inne og faktisk SARO-strømkutt/gjenoppretting. Dagslys ved 12:00 er prøvd med 47 slotter og null natt-EV. Tre målrettede Low-bilder beholder 47 slotter og har native volumtåke/FSSS av. Én Ultra-prøve bekrefter FSSS på ved tåke High. Dette er avgrensede bilder og native avlesning, ikke en full regresjonsmatrise. Produksjonspasset ble først pakket og lokalt installert fra `09b128e7` kl. 15:32 CET, inkludert pakkeretting for konfigurasjonslesing og kontorets CPU-/renderkopier. 1772 selvtester og pakket kontrollrom/motell består med 47 slotter. Installert startfil og ordinær Fortsett består på en isolert kopi av saken ved 03:48; 121 Saved-filer er uendret. [Levering og bevisgrenser](../Evidence/UnrealDeliveries/LOOKDEV_INSTALL_2026-10-31.md). Åpne krasj-, LOD- og øvrige spillerfunn beholdes.

## Linux-mottaker og nye SARO-lysfeil

PLAY-31-38/P1 fører manglende grafisk oppstart hos mottaker med RTX5090, Arch/niri og DMS. Den publiserte starteren heter `Spill-SIGNAL47.sh`; den er hentet og verifisert, og direkte lesing av hoved-ZIP-en bekrefter intern `Linux/Signal47.sh` med riktig hash. Mottakerens konkrete startfeil er fortsatt uavklart. [Ny Linux-veiledning](Guides/LINUX_RUNTIME.md) fører avhengigheter, korrekt startfil og avgrenset feilsøking. Flatpak er et forslag under SHIP-04, ikke levert distribusjon. Ingen starter-/motorendring, driverinstallasjon eller ny release er utført.

PLAY-31-39/40 fører Toms funn av utilstrekkelig lys fra SARO-utelampene og for store fluer/møll. To originalbilder er bevart byteidentisk. PLAY-31-39 har nå avgrenset retting og før/etter i native runtime som beskrevet over; sammenhengende historiereise gjenstår. Pakken og en isolert Fortsett ved 03:48 er prøvd og installert. PLAY-31-40 er fortsatt urettet.

## Nytt prioritert krasj: SARO kontrollrom

Tom har fått renderstans/krasj i installert `f32d4553` etter retur til SARO, spilltid 03:00 ved SC04/AUTO HOLD. PLAY-31-16/P1 i [TODO](TODO.md) er neste kritiske prioritet etter Toms nye 0.1-bestilling. Fatalrapporten bekrefter 60 sekunders venting på grafikktråden; symboliserte RHI-/rendertråder peker på Vulkan-presentasjon og GPU-occlusion-resultat. Utløsende årsak er fortsatt uavklart. Lagringer og full krasjmappe er kopiert og kontrollert, 43 filer/5 019 681 byte; originalene er uendret. Autosaven etter terminalhandlingen er gyldig JSON med kontrollrom/03:00 og lagret AUTO HOLD, men faktisk Continue etter krasjet er ikke prøvd. [Krasjfakta og bevisgrenser](../Evidence/Playtest-2026-10-31/saro-render-crash-facts.json). Ingen ny motorjobb, systemendring eller spillinstallasjon i oppfølgingen.

## SC04 etter gjenstart: dørtilbakemelding og jakt

Tom spiller igjen og rapporterer manglende respons ved dørlukking, trang flukt ved arkivet og alien som plutselig kommer fra gangen. PLAY-31-17/P1 fører mulig progresjonsstopp og manglende tilbakemelding; PLAY-31-18 fører hans alternative scene med banking/Dales stemme fra service yard, synlig inngang og utlokking før dørene sikres. [TODO](TODO.md) skiller bekreftet kode-/loggtilstand fra Toms forslag; [SC04-forslaget](../Design/Story/FORBEDRINGER_OG_URO_SC01_SC13.md) er oppdatert. Originalbildet, loggutdragets fulle lokale snapshot og en autosave er sikret uten endring av spillet. Gjenstart og videre spilling lukker ikke den tidligere renderfeilen. Ingen spillrettelse, bygg eller installasjon under den aktive økten.

Tom har også dokumentert alien overlappende med inngangsdøren og meldt fastlåsing, PLAY-31-19/P1. Ny bærbar feltradio fra skrivebordet ved start, skurring nær aliens og samordnet lyd-/musikkvarsling er bestilt gjennom PLAY-31-20/21 og D-19. Senere Dale-kontakt er fortsatt en idé. Ett nytt originalbilde er bevart. Dette er registrert arbeid, ikke implementerte radio-/AI-endringer.

Tom bestiller også et samlet animasjonspass for aliens, PLAY-31-22: walk/run/crab walk/grab og overganger. Dagens prosedyrestyrte Tripo-skin og eldre klipp for en annen fellesmodell er kartlagt lesende; kompatibilitet/retargeting og visuell forbedring gjenstår. Ett nytt originalbilde fra arkivdøren er bevart. Ingen animasjonsimport eller spillendring i denne oppfølgingen.

Tom bestiller større og tydeligere stjernehull, meteorregn som starter ved utgang etter signalet og meteorbaner bak tomrommet. PLAY-31-23/D-20 fører endringen, og FX-01 er gjenåpnet. Ett originalbilde er bevart. Gammel kilde bruker hendelsesklokka og baner utenfor hullet; den nye regien er ikke implementert eller installert.

Ny spilltestbestilling: PLAY-31-24/25 fører automatisk gruppering av sammenkoblede tavlespor og én fading hel linje ved avvist kobling. PLAY-31-26 fører mer detaljerte gatelykter med faktisk bakkefeste, dokumentert ved SARO-rampen. To originalbilder er bevart og tavlens eksisterende tegnelogikk er undersøkt lesende. Ingen tavle-, modell- eller lysrettelse er installert i denne oppfølgingen.

## Nye presiseringer: tavle, menyer, telefon og signal

PLAY-31-24 presiserer Finding automatisk under aktiv sak; PLAY-31-23 presiserer vesentlig tettere meteorregn også i 40-sekunders utviklerprøve. PLAY-31-27 til 37 i [TODO](TODO.md) fører VHS-meny, titler uten kapittelnummer, telefon uten automatisk forflytning, Ward-stemme/rolleforslag, signalprosessor, musikk etter dekoding, foreslått lysskade, APPLY, tydeligere himmellys stage 2 til 5 og små Roswell-Glimpse-aliens. Ti originale spillbilder er bevart i repoet; det brede Glimpse-skrivebordsbildet er sikret lokalt. Lesende kildeundersøkelse bekrefter telefonforflytningen, Ward-reservebindingen, fungerende kodekoblinger for DSP-knappene, APPLYs avgrensning og Glimpses fjernsilhuettregler. Dette er registrerte funn/bestillinger og navngitte forslag; ingen ny spillkode, modellgenerering, import eller installasjon er utført under Toms aktive spilltest.

## Ny spillerregresjon i Caliche

Tom har etter installert PR272 meldt feil plassering/orientering på kirken og flere bybygg, samt et løsrevet dørblad ved vaskeriet. PLAY-31-10/P1 er åpen og PLAY-31-02 er gjenåpnet i [TODO](TODO.md). De fire originalbildene er bevart. Importloggen bekrefter at CalicheAccess bruker legacy FBX for LOD0, men Interchange for LOD1/2. Det gir en konkret forklaring på avstandsavhengig feilretning og løsrevne dører. Eksakt geometriavvik og rettelse er ennå ikke bekreftet i en ny motorprøve. Regresjonen er meldt i `f32d4553` og er fortsatt åpen etter den nyere lookdev-installasjonen. Toms aktive spilløkt er ikke avbrutt; ingen ny spillkode, import, bygg eller installasjon er utført i denne oppfølgingen.

## Fortsatt spilltest: trafo, motell, kjøretøy og SARO-vei

Tom melder fortsatt utilstrekkelig trafoeffekt, glippe ved rampen, feil/mulig invertering i motellobbyen, svevende deler ved bassenget, svakt neonskilt og brått skifte i veibredde før SARO. PLAY-31-01 er gjenåpnet, PLAY-31-08 er fortsatt åpen med presisert effektbestilling, og PLAY-31-11 til 15 fører de øvrige funnene og bestilt Tripo-bilbytte i [TODO](TODO.md). Seks nye originalbilder er bevart. Kulverten ved gjerdet har en bekreftet T02-referansefunksjon i kildekoden. Truck ved dineren og politibil skal byttes med Toms modeller; jeep skal prøves som kjørbar SARO-bil med gammel service-truck bevart på sideparkeringen. Modellidentitet/import gjenstår. Ingen ny spillkode, motorjobb eller installasjon er utført mens spilltesten pågår; på rapporttidspunktet var installasjonen `f32d4553`.

## Spilltestrettelser levert 31. oktober

[PR272](https://github.com/Tombonator3000/SIGNAL-47/pull/272) er flettet og Linux-pakken `f32d4553` er installert kl. 10:39. Motell/Caliche, NPC-plassering, Tripo-modeller, lyd/trafo og logikkrettelser er med. Den faktisk blokkerte SC03-saken består 15 kontroller av vanlig Continue, inkludert SC04 og returlabel, uten nye vitnefakta eller endrede rapporttider.68 payload-noder og 126 Saved-noder er kontrollert; Saved er uendret. [Levering, bilder og grenser](../Evidence/UnrealDeliveries/PLAYTEST_FIXES_2026-10-31.md).

Pakking, 1772 selvtester, pakket High-gjenoppretting og Low-modellprøve består. Sheriffdøren er passert med native bevegelse. Dette lukker tekniske rettelser, ikke full SC01 til SC13-spilling, manuell bilkjøring eller menneskelig lytting. Radiostøy/trafo er levert til lyttetest. Snapzoom og [forbedringsforslagene for hver historiedel](../Design/Story/FORBEDRINGER_OG_URO_SC01_SC13.md) er fortsatt forslag.

## Diskplass og byggevedlikehold

Den første oppryddingen frigjorde 82.1 GB netto fra 37 regenererbare mapper, med 570416 bevarte filer kontrollert. Etter dagens pakking/installasjon er en eldre testpayload pensjonert etter gjeldende regel; gjeldende og to eldre komplette testpayloads beholdes. Kilder, bilder, logg, personlige Saved og tilbakeføringspayload er bevart. OPS-02 i [TODO](TODO.md) følger videre cachevedlikehold.

## Fire forskjellige leveringsnivåer

| Nivå | Bekreftet utgangspunkt | Hva det betyr |
| --- | --- | --- |
| Kildekode på `main` | Roswell gjennom [PR287](https://github.com/Tombonator3000/SIGNAL-47/pull/287), [PR284](https://github.com/Tombonator3000/SIGNAL-47/pull/284) og pakkerettingene i [lookdev-leveransen](../Evidence/UnrealDeliveries/LOOKDEV_INSTALL_2026-10-31.md), i tillegg til tidligere spilltestrettelser og historieflyt. | Sammenhengende SC01 til SC13-spilling gjenstår. |
| Teknisk kontrollert kandidat | `48ba239e`, [Roswell-pakke og grenser](../Evidence/UnrealDeliveries/ROSWELL_INSTALL_2026-10-31.md). | Pakking, 1778 selvtester og målrettet Roswell/Vulkan-prøve består. Tidligere lookdev videreføres. |
| Lokal installasjon | `48ba239e`, installert 31. oktober kl. 17:02. | 68 payload-noder og 152 Saved-noder kontrollert; 124 Saved-filer uendret; faktisk Roswell prøvd i isolert case 0. Tidligere Fortsett-prøve tilhører lookdev-pakken. |
| Offentlig nedlasting | Uendret, eldre enn lokal installasjon. [Komplett Linux-testutgave 29. oktober](https://github.com/Tombonator3000/SIGNAL-47/releases/tag/playtest-linux-2026-10-29), Farm R1 gjennom PR223. [Nedlasting og kvittering](../Evidence/UnrealDeliveries/DOWNLOAD_LINUX_2026-10-29.md). | Eldre enn dagens lokale SARO-installasjon. Én selvstendig startfil henter alle tre kontrollerte Farm R1-arkiver uten Git eller separate Artifacts. Andre maskiner er fortsatt UNVERIFIED. |

Git-fletting endrer ikke automatisk installasjonen eller nedlastingen. Den lokale installasjonen er nå Roswell-pakken `48ba239e`, med lookdev og spilltestrettelsene fra PR272 videreført; den offentlige29. oktober-utgaven er fortsatt eldre Farm R1.

## Hva som er levert, og hva som fortsatt mangler

| Område | Gjeldende status | Kilde eller neste steg |
| --- | --- | --- |
| Unreal som spillutgave | Gjeldende utviklingsløype. Web og Unity er historikk/referanse. | [Arbeidsregler](../../unreal/AGENTS.md). |
| Grafikkmeny | Flettet, pakket og lokalt installert. Fem presets, Custom og elleve individuelle kontroller. | [Grafikkrapport](Guides/GRAPHICS_SETTINGS.md). |
| SC01 | Spillbar og lokalt installert; finnes også i den offentlige Farm R1-pakken. | Klask/avtrykk, enklere lampetest og senere SC01-rettinger inngår i lokal Farm R1; den offentlige 29. oktober-pakken inneholder samme oppdatering. |
| SC02 og aliennavigasjon | Flettet via [PR190](https://github.com/Tombonator3000/SIGNAL-47/pull/190), pakket kontrollert og videreført i den lokale Farm R1-kilden/pakken. | [SC02-overlevering](../Evidence/UnrealDeliveries/SC02_AI_HANDOFF.md). Den nye nattsekvensen har egen avgrenset rapport nedenfor. |
| Arrayarbeid i den rolige kvelden | Ny kilde er flettet via [PR206](https://github.com/Tombonator3000/SIGNAL-47/pull/206): fire observasjoner 19:00 til 22:50 med papirer og hint. | Inngår nå i lokal Farm R1; [samlet installasjonskvittering](../Evidence/UnrealDeliveries/INSTALL_LAUNCHER_2026-10-29.md). Inngår også i offentlig 29. oktober-pakke. |
| Dales stemme ved besøksinngangen | Implementert og målrettet editor/game-kontrollert med lagret hendelse og opprydding ved sak/talebryter. | [Kilde, romlig lydmåling og kontrollgrenser](../Evidence/UnrealDeliveries/DOOR_VOICE_2026-10-29.md). Inngår nå i lokal Farm R1; offentlig 29. oktober-pakke er identisk. |
| Nye SC01-dispatch-opptak, STORY-04 | Levert kandidat R1 fra `c5d05fa2`, med main/motell samordnet. To faktiske nye takes, fersk ASR og pakket full SC01: 220 kontroller, 21 disk/Flow-restores, 273,16 m API-gange og to naturlig fullførte telefon-grafmålinger. [PR221](https://github.com/Tombonator3000/SIGNAL-47/pull/221) er flettet i main `5dcaa9ba`. | [Rapport og pakket kvittering](../Evidence/UnrealDeliveries/DISPATCH_RECORDINGS_2026-10-29.md). Dale-hørt er allerede true før dispatch og bevares; egen uhørt case er ikke prøvd. Menneskelig lytting/FPS er UNVERIFIED. Inngår nå i lokal Farm R1 med samlet 111/111-kontroll; offentlig 29. oktober-pakke er identisk. |
| Vulkan-minnetiltak på Linux | Kilde i PR215 og målrettet kandidat R1, med separat High/natt-R2. Første historiske startup-OOM er fortsatt uavklart. | [Kildebinding, målinger og begrensninger](../Evidence/UnrealDeliveries/DINER_VULKAN_2026-10-29.md). Det målrettede minnebevisets R1 er før PR216/TB2; tiltaket inngår nå også i installert Farm R1 med samlet 111/111-kontroll. |
| Trafoens feltutstyr og bakke, FIX-07 | Kilde/native kontrollert: fire modeller, 84 lagrede LOD-kontroller og ny T01 med 1709 selvtester. Claudes T02/SC02 og før-/etterbilder er bevart. | [Kvittering og begrensninger](../Evidence/UnrealDeliveries/SUBSTATION_FIELD_2026-10-29.md). Inngår nå i pakket og installert Farm R1 med samlet 111/111-kontroll. |
| Ny nattsekvens og SKY01 | Implementert gjennom PR209 og målrettet pakket i nattkandidat R2. Strømbrudd 00:13, trafotur 01:35, T01-strømrestore, SC02 ca. 02:00 og SC03-grense ca. 02:15. | [Leveringsrapport og bevisgrenser](../Evidence/UnrealDeliveries/NATTSEKVENS_2026-10-28.md). Inngår nå i lokal Farm R1; offentlig 29. oktober-pakke er identisk. |
| SC03 og resten av historien | Spine binder SC01-SC13. SC04/08/11 og SC09/10/12/13 fra Claude er med; PR260 samordner gjenværende produksjonsrettinger, SARO-telefon og kurérmerking. | [Levering og testgrenser](../Evidence/UnrealDeliveries/CLAUDE_CONTINUATION_2026-10-30.md). Vanlig helreise er fortsatt åpen; gammel alternativ Spine-v2 innføres ikke. |
| Motellreise, FIX-02 til FIX-05 | Levert kandidat R1 fra `2d13e231`: 1709 selvtester, 58 punkter, 14 interaksjoner, 7 dørnisjer, 4 blokkeringer og 1 611 gulvstråler over 178,70 m / 143,03 s. Pakket TV-GPU og ordinær disk/title/Continue består; editor R11, R6b og lagret native 32 er kontrollert separat. [PR220](https://github.com/Tombonator3000/SIGNAL-47/pull/220) er flettet i main. | [Rapport og pakket R1-kvittering](../Evidence/UnrealDeliveries/MOTEL_GROUNDING_2026-10-29.md). E04-klumpens identitet, menneskelig input, lytting og FPS er UNVERIFIED. Inngår nå i installert Farm R1 med samlet 111/111-kontroll; offentlig 29. oktober-pakke er identisk. |
| Tidligere motel, fotolab, trafo og lysbue | Tidligere leveranser er flettet og lokalt installert. Nye målrettede kilde-/editorprøver endrer ikke installasjonen. | [Motel](../Evidence/UnrealDeliveries/MOTEL_V2.md), [fotolab](../Evidence/UnrealDeliveries/PHOTOLAB_DETAIL.md), [trafo](../Evidence/UnrealDeliveries/SUBSTATION_DETAIL.md), [lysbue](../Evidence/UnrealDeliveries/FX_ARC_2026-10-28.md). |
| MetaHuman-servitrise | Én fungerende figur er lokalt installert, med uniform, hårkort og taleanimasjon. | [Figurpilot](../Evidence/UnrealDeliveries/METAHUMAN_WAITRESS.md). Videre visuell polering gjenstår. |
| Nye MetaHuman-mannekenger | PR224 er lukket som erstattet; forfatterkode er bevart som eksplisitt avskrudd prototype i PR260, med fitted inngang privat. Tripo14 er fortsatt standard. | Aktiv HUM01-utseende/runtime er ikke akseptert; HUM01/HUM02 er åpne for senere arbeid. |
| Tripo-figurer som statiske mannekenger | Alle 14 aktive figurer er importert, flettet og installert lokalt. Elleve rolleankre finnes direkte; Mara, Tall One og Crawler følger SC03 når scenen bygges. | [Installasjon og bilder](../Evidence/UnrealDeliveries/TRIPO_MANNEQUINS_2026-10-30.md), [plasseringer](../../unreal/Signal47/Tools/triponpcs/README.md). MetaHuman-servitrisen og SC02-kroppen beholdes. |
| Caliche TB2 | Blender-kilder og native import er flettet via PR179/PR216:20 meshes,78 nye materialer og21delte teksturer;15 editorbilder dag/skumring/natt kontrollert. Samlet aksept av spesialbygningene og menneskelig gange føres separat. | [Native bygningsløype](../../unreal/Signal47/Tools/townintegration/README.md). TB2 inngår nå i installert Farm R1; spesialbygningenes samlede menneskelige aksept gjenstår. Bolighusenes målrettede bevis står nedenfor. |
| Gård og stengt port, ENV-04 | Levert målrettet kandidat R1 fra `c301ead9`, [PR223](https://github.com/Tombonator3000/SIGNAL-47/pull/223): 1720 selvtester, 27 rutekontroller, 380,33 m bil og 30,97 m gange, begge fysiske barrierer, ti native bevaringsavlesninger og ordinær disk/title/Continue PASS. | [Rapport og pakket kvittering](../Evidence/UnrealDeliveries/FARM_ACCESS_2026-10-29.md). Gården er bakgrunnsdekor. Historisk E01-kamera/bygg og menneskelig input er UNVERIFIED. Denne R1 er nå installert etter samlet 111/111-kontroll; offentlig 29. oktober-pakke er identisk. |
| Caliche-boliger og innkjøringsskilt, ENV-02 | Levert kandidat R2 fra `1665723f`, flettet gjennom [PR219](https://github.com/Tombonator3000/SIGNAL-47/pull/219) i main `232a8738`. Fire hus/tolv native deler, to flyttede originalskilt, bevarte gameplayankre og disk/title/Continue. Pakket API-rute 634 kontroller/469,75 m nord/334,91 m sør/10,14 m gange; samlet Off-fallback 481. | [Rapport og hashbundet pakket kvittering](../Evidence/UnrealDeliveries/CALICHE_HOMES_2026-10-29.md). Alle seks rutebilder er gjennomsett; førerhustekstens subjektive lesbarhet og ekte input er UNVERIFIED. Inngår nå i lokal Farm R1 med samlet 111/111-kontroll; offentlig 29. oktober-pakke er identisk. |
| Seks skrivebordsark, ART-01 | Kandidat R1 fra `343e594d` består målrettet pakket kontroll: 1720 selvtester, fysisk seks-papir-reise/580 kontroller, fem diskforløp og tolv gjennomsette miljøbilder med 72 faktiske materialauditer. [PR226](https://github.com/Tombonator3000/SIGNAL-47/pull/226) leverer kilden. | [Rapport og kvittering](../Evidence/UnrealDeliveries/DOCUMENT_PROPS_2026-10-29.md). Kun seks ark; øvrig ART-01 er åpent. De seks arkene inngår i lokal Dale-revisjon30. oktober; offentlig29. oktober-pakke er fortsatt eldre. |
| To utvendige Plaza-plakater, ART-01 | [PR228](https://github.com/Tombonator3000/SIGNAL-47/pull/228) leverer kilden. Native R3/ferskleser fra `33ae8dc9` består 168/169. Målrettet editor fra `05a49e8a`: ni gjennomsette dag/skumring/nattbilder, vanlig fot/Closed/full disk-title-Continue87 og samletOff69 PASS, begge1720selvtester. Fem egne LFS-assets;293originaler uendret. | [Rapport og editorkvittering](../Evidence/UnrealDeliveries/CINEMA_POSTERS_2026-10-29.md). Pakket kontroll UNVERIFIED; planlagt i felles kandidat med HUM01. De fire innvendige kinoplakatene og øvrig ART01 står åpne. Ingen installasjon eller offentlig nedlasting av denne leveransen. |
| Nanite | Allerede i bruk på fire tette stein-/fjellmodeller langs ruten. Ingen generell konvertering av byen eller vegetasjonen er utført. | [Kandidatvurdering](../Research/Unreal/UNREAL_SKILLS_2026-10-28.md). |
| Meteorpassasje og UFO-finale | Meteor PR222 inngår i installert Farm R1; pakket Low/High18+18 og visuell kontroll PASS. UFO-finalen er flettet og lokalt installert, med egne simulerte volumskyer og rolig kamera. | [Pakke og installasjon](../Evidence/UnrealDeliveries/UFO_FINALE_2026-10-31.md). Visuell sluttvurdering gjenstår. [Verktøy og kilde](../../unreal/Signal47/Tools/finalesky/README.md), [UFO-retning](../Design/Proposals/FINALE_CLOUD_TANK_UFO.md). |
| Windows og andre maskiner | Byggegrunnlag/veiledning finnes. Ferdig verifisert Win64-leveranse og kompatibilitet på mottakermaskiner er ikke bekreftet. | Føres som åpne oppgaver i [TODO](TODO.md). |

## Pågående arbeid og kjente feil

**UFO-finalen:** [PR262](https://github.com/Tombonator3000/SIGNAL-47/pull/262) og [kameraretting PR263](https://github.com/Tombonator3000/SIGNAL-47/pull/263) er flettet og installert kl. 06:56. V5-fartøyet og to lokale skybanker med ni simulerte 256³-stadier gir fysisk tildekking og åpning. High bruker 128 marsjsteg, Low 28. Tom kabin, roligere stjerner, lokal værfading og korrigerte terrengsømmer støtter uttrekket. Første heving er målt til 21,455 grader/s, tidligere 116; mellompartiet holder 29,063. EVENT 47, uttrekk 34, siste 031°/48° og 1947-fotoet er beholdt. Nattpasset er gjennomført til kl. 08:00 etter Toms bestilling.

Installert kilde `a202d88a` består 1 750 selvtester og 98 sekunders High-/Low-kjøringer uten fangst. Et blandet finalevindu rundt 15 til 57 sekunder gir 92,7/113,9 FPS på denne maskinen ved 1080p utgang; Low bruker presetens oppskalering. Et helt opptak fra installasjonen fullfører gjennom originalfotoet med 7 872 HD-bilder og spillmiks. HD-/mobilfilm, kort utdrag og rene 4K-utviklerbilder er laget. [Leveringsrapporten](../Evidence/UnrealDeliveries/UFO_FINALE_2026-10-31.md) avgrenser prøvene. Ett tidlig Low device-lost er ikke reprodusert; årsaken er fortsatt ubevist. [Installasjonen](../Evidence/UnrealDeliveries/UFO_FINALE_2026-10-31/installation.json) matcher 68 payload-noder og bevarer alle 134 personlige Saved-noder. Toms visuelle sluttvurdering står åpen.

**Videreføring etter Claude:** [PR260 er installert](../Evidence/UnrealDeliveries/CLAUDE_CONTINUATION_2026-10-30.md). Den åpne PR-køen er samordnet: PR234 flettet, PR224/235/237 erstattet med beholdte nyttige kilder/rettinger. Samlet ordinær helreise og finalens valg står fortsatt åpne.

**SARO gang og kontrollrom:** [PR258 er installert](../Evidence/UnrealDeliveries/SARO_1986_PROPS_2026-10-30.md). Detaljpasset gir RX3 analoge instrumenter/kabler, konsollen valnøttfronter og brune stoler, riktig telefon/hule bøtter, tynn inventarjakke, korrekt monterte plakater og åtte armaturer fra siste Tripo-eksport med rette T12-rør. De to blokkformede dekorjakkene er fjernet. [Analyse og visuell føring](../Design/SARO_1986.md). Tom godkjente gangen og kontrollrommet «for nå» 30. oktober; ENV-06/ENV-07 er lukket for PR258. Mørkere Low-himling står som senere polering.

**Dale, visuelt godkjent kontorpilot:** [PR251 er installert](../Evidence/UnrealDeliveries/DALE_OFFICE_PILOT_2026-10-30.md), med synlig malingsflate, oppdaterte egne overflater,72 native rekvisitter og romlig vindus-/lampelys. Tom godkjente den viste og installerte kontorpiloten 30. oktober 2026 med beskjed «Godkjent». ENV-05 er lukket; kontoret er visuell referanse for videre romarbeid. Dette passet bruker ingen nye kreditter.

SARO-interiørpasset er levert i [PR236](https://github.com/Tombonator3000/SIGNAL-47/pull/236), flettet til main `5dce2c8b`, og faktisk installert lokalt. Kontor/gang/dører, arkiv og fotolab er native/visuelt kontrollert; alle33 arkiv-rendernivåer og den uavhengig beviste trågklonen består. Fryst kandidat95807f4f består samlet111/111,1723 selvtester og pakket fysisk Office/gang180/21,09m/16disk-fullFlow. Seks ark består580 kontroller. Installert payload68/68 og Saved134/134 er kontrollert; isolert faktisk tittel/Fortsett og27 Low-kameraer består. [Rapport med før/etter og leveringsgrenser](../Evidence/UnrealDeliveries/SARO_INTERIORS_2026-10-30.md). Ingen kjøp, ny fysisk Dale-scene eller offentlig release. Menneskelig input/FPS er ikke akseptert av API-/Walker-prøvene.

Codex sin nattsekvens er målrettet levert gjennom PR209. Claudes videre kvelds-/SC03-arbeid har egen arbeidskopi. Den lokale arbeidsdelingen føres i [OPPGAVER](../../unreal/OPPGAVER.md). En arbeidsgren, en kjørende test eller en manusendring er ikke en ferdig leveranse. Neste statusoppdatering må vise nøyaktig testet kandidat, merge og eventuell installasjon hver for seg.

[Toms feilrapport med seks originalbilder og to krasjvedlegg](Reports/PLAYTEST_TODO_2026-10-28.md) står åpen: diner-krasj, motellnivå/kollisjon/TV/basseng, SARO-dialog/dørhint, trafodeler, Caliche og trafikksignal. [Motell kandidat R1](../Evidence/UnrealDeliveries/MOTEL_GROUNDING_2026-10-29.md) har nå målrettet pakket aksept for gangnivå, adkomst, TV og lagring; klumpen fra E04 er fortsatt uidentifisert og FIX-04 er fortsatt delvis åpen. Gjenfunne komplette krasjlogger bekrefter Vulkan-OOM ved henholdsvis 128 og 256 MiB. Riktige binærer/debugfiler og den komplette andre pakken er sikret. Isolerte Ultra-prøver gjenskapte kritisk minnepress uten andre UE-jobber. Et enkelt VSM-reservetiltak fullførte deretter hele diner/2628 m-returruten med minst1767MiB globalt ledig; pakket Linux-R1 fra b70bf042 består 1709selvtester og full diner/2628 m-retur uten diagnoseoverstyring, minst1740MiBledig. Natt-R2 har 3159rå meldinger etter Continue uten synlig-instansoverløp. [Prøver og avgrensning](../Evidence/UnrealDeliveries/DINER_VULKAN_2026-10-29.md). Første historiske startup-OOM og samtidig editor er fortsatt uavklart. Tidligere beståtte matriser lukker ikke disse nye funnene.

## Kontrollgrunnlag og begrensninger

Produksjonsverktøy, 29. oktober: [produksjonskoordinator med Claude](Guides/PRODUCTION_SYSTEM.md)
samler varig oppgavekø, kildeoppslag, verktøykjøring og kontrollkvitteringer.
Leveransen gjelder utviklingsverktøy. Faktisk Claude-kjøring er avgrenset av
kontoens kvote; syntetiske tester og lokal kontroll er ført i veiledningen.
Dette endrer ingen av spillpakkenes leveringsnivåer ovenfor.

Farm R1-installasjonen er dokumentert i [samlet leveringsrapport og hashbundet kvittering](../Evidence/UnrealDeliveries/INSTALL_LAUNCHER_2026-10-29.md): én full 111/111-matrise, pakket meteor Low/High, bildegranskning, checksuminstallasjon og faktisk installert grafikk/Fortsett. Alle 92 personlige Saved-filer (119 noder) og begge launchere er uendret også etter faktisk prune. Reservasjonen er frigitt. Den kjente ikke-kritiske RT-residentadvarselen vises fortsatt ved Fortsett.

Tidligere natt-, krasj- og modellprøver beholder sine avgrensninger; den identiske runtimepakken er nå også offentlig 29. oktober-prerelease. Ingen menneskelig full gjennomspilling hevdes. Fysisk gamepad, subjektiv lytting og FPS/andre PC-er krever egne faktiske bevis.


## MotionBricks registrert som animasjonskandidat

[MotionBricks-referansen](../Research/MotionBricks/README.md) har fast NVIDIA-koderevisjon, kilde-/lisensmanifest og konkret Roswell-prøve i ANIM-01. Den er også søkbar i prosjektbiblioteket. Ingen installasjon, modell-/klippnedlasting eller runtimeendring er utført; Blender-retargeting og UE5.8.4-resultat er UNVERIFIED. Dette endrer ikke gjeldende installert spill.

2. november: PR347 er lokalt installert fra `902a8fd9`: Station01 bruker sine fem eksisterende bunndekkelag, også etter Fortsett, og avvist tavletråd er sammenhengende før fading. Pakke1997 selvtester, kort installert tittelprøve og161 uendrede Saved-elementer; ruteprøven består16 kontroller over2,88km. Publisert Linux-utgave er fortsatt `bfa1c26d`.

2. november: Finding under synlig sakskort er lokalt installert fra `3b715c3b`, PR348. Bygg/før-etter,2004 pakkeselvtester og10s installert røykprøve består;161 personlige Saved-elementer uendret. Spørsmål og registrert Finding beholder samme anker, gamle løse Finding-posisjoner ignoreres, og åpning/saksskifte fokuserer saken. Full gruppering av alle bevis er fortsatt åpen.

### 5. november 2026 kl.01:03: versjonert mottakertekstur

SIGNAL-EXT-09 har en mørkere v2-kildetekstur med jevn atmosfærisk svelling, valgt for nye Freeform-opptak og bevart i lagring/avspilling. V1-opptak beholder gammel lyd; statikk, målbare pulser og TraceTicks er uendret. Editorbygg og 2382 selvtester består. Åtte WAV-filer består 41 kontroller: alle fire v1-filer er byteidentiske med førbildet, v2 skiller seg fra v1 og alle går til eksakt stillhet etter avslag. Lydprøvene og røykprøven avslutter med kode 0. Workshop har de samme 34 pooled-buffer-varslene og 192 lekkasjeradene som v1-førbildet, med identiske størrelser/typer. Røykprøven har ingen pooled-buffer-varsler, bare to tidligere kjente Slate-fontvarsler. Ingen ny shutdown-regresjon er påvist; intern motorårsak er ikke fastslått. Menneskelig lytting, full tidsserie/fasesamsvar fra liveopptak og lokal installasjon gjenstår.

### 5. november 2026 kl.01:08: gjennomførbare neste handlinger

Avviste legacy-utskrifter beholdes med original/stadium og uten betaling, men blokkerer ikke en ny ubetalt referanse. Vanlige uferdige oppdrag og en pågående referanse blokkerer fortsatt. Loggerhjelpen følger utlån, benk, bæring, faktisk feltsted, stoppet opptak og full kapasitet; manglende dekning blir ikke et negativt funn. Editorbygg og 2389 selvtester består, inkludert sju nye guidetilstander. Arbeidsprøven består 27 kontroller/to diskreturer; logger-/filmprøven består 44/tre. Tilstandene er eksplisitte fixtures med produksjonshandlinger, ikke en ny full menneskelig feltreise. Installasjon følger nattkandidaten.
