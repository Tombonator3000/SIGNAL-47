# Etappe 7 — Leveranserapport (SARO Operatørrom + Caliche-piloten)

- **Tidspunkt:** 17. desember 2026 kl. 11:26 CET (oppdatert milepæl etter `wave8_nm_polish`-kritikk og ny pakking)
- **Git-gren og commit:** `codex/caliche-originalbutikk` @ `233573e98` (lokalt, ikke pushet)
- **Pakket testkandidat:** `/home/tom/scratch-bm/Signal47-day-20261106/e7-ue59-candidate/Linux/Signal47.sh`
- **Skrivebordssnarvei:** `/home/tom/Desktop/signal47-ue59-test.desktop` (`-S47Title -UserDir=/home/tom/.local/share/signal47/ue59-etappeb-test/`)
- **Avgrensning:** Kun **SARO Operatørrom** (`Serie01` + `7A`/`7C`/`7D`/`7E`/`7F`/`7K`) og **Caliche-piloten** (`Caliche Motor Service` + ~300 m innkjøring i Freeform `Caliche_E`). Ingen bred utrulling utført; `/home/tom/Games/Signal47/Linux` er helt urørt.

---

## 1. Hovedendringer i Etappe 7

### A. SARO Operatørrom (`Serie01`)
- **Første delprøve og pultopprydding (`SM_SaroE7_OperatorDeskKit`, `SM_Lived_ControlDressing`):**
  - Fjernet kolliderende øst-askebeger (`ashtray(3.34,Y,-3.72,4)`), overdimensjonert beige tape-rull (`tape_roll(3.0,Y,-3.52)`) og overlappende permer/g219-geometri i `unreal/ArtSource/Lived/control_dressing.py`, eksportert på nytt til FBX (`34 940` triangler, `28` materialer) og trygt reimportert i UE 5.9.0 med legacy FBX-importer uten sletting (`30 588` triangler, `27` materialspor, `SHARED_ORIGIN_OK`).
  - Bekreftet opprydding av `propfix-pail-0` i runtime (`removed 60 triangles; original UV, colors, slots and query body retained`).
  - Kalibrert `e7-d06-cable-rear` (kabelgjennomføring bak CRT uten at vinduskarmen dekker motivet) og `e7-d08-recorder` (NW open-reel båndopptaker og Roswell-kart) i `S47ProductionViews.cpp`.
- **Lysstudie (`7C`), luftpartikler og nattbalanse:**
  - Nullet flytende oransje kulebillboards over antennefeltet utenfor vinduene på `Caliche_E`, strammet inn `LivedRackGlow` og `LivedCorridorCrack`, dempet grønt overslag fra `prop:cbBase`, og lagt til `PixelDepth`-nærkamerauttoning i støvpartikler.
  - Lagt inn skytevarianter `e7-l13-night-base`, `e7-l14-lamp-off`, `e7-l15-parked` (parkerte antenner uten lys) og `e7-l16-blackout` (strømbrudd).
- **7K Røykepause-UX:**
  - Lagt inn tydelig kjøpstips mot askebegeret utenfor brannutgangen i `S47PartsAtHand.cpp` (`BuyToPouch`) og håndbeskjeden `"Set down what you carry to light a cigarette"` ved fulle hender i `S47Handling.cpp`.

### B. Caliche-piloten & Nattehimmel (`Caliche_E` Freeform, C1–C5)
- **Utvidet ~300 m New Mexico-ørkenkorridor (`S47CalicheNature.cpp`):**
  - Bygget `AS47Web::BuildCalichePilotNature()` på egen `S47CalichePilotNature`-aktør (slik at `RebaseOrigin` flytter den likt med `Landscape` og `Fuel`).
  - Plassert `8 213` strengt `Landscape`-sporede kratt-/gress-/stein-HISM-instanser (`Grass_A/B`, `Caliche_A/B`, `Sandstone_A`, `Sage`, `Yucca`, `Juniper`) pluss `108` New Mexico kaktus-/steinklynge-instanser (`SM_Fab1123_Cactus11`, ikke saguaro/`BranchCactus`, `SM_Fab1116_ClusterRock`/`PileRock`/`Mound`), `4` `SERVICE`-bay-rekvisitter (`RustyWheel`, `CementBags`, `WireSpool`, `TrashCan`) og `14` bakkedekaler (`OilStain` under vestre pumpespor og `RoadDebris` langs ytre veiskulder etter fjerning av `AsphaltPatch`-ringer fra `wave8`-kritikken).
- **Himmel og nattskyer (`S47Sky.cpp`, `S47Clouds.cpp`):**
  - Senket stjernegulv i åpen mørk ørken (`DawnOut` `0.30..0.46`) med bevart nålestikkstørrelse (`PROut <= 0.34`) og uendrede `SelfTest`-kontrakter.
  - Justert `s47.clouds.NightThin` til `0.76` for mykere, mindre blokkete nattskyer mot stjernehimmelen i `C5` og `L16`.
- **Varm skiltvask, støv og 5-klokkeslett-pilot (`C1–C5`):**
  - Aktivert `FS47StationInsects` (møll under baldakin) og `FS47CalicheFx` (`NS_S47_ShopDust`, `NS_S47_CoolerMist`, `NS_S47_DesertDrift`) også ved mild kveldsbriss (`Evening > 0.1` for `C3`), pluss varm `CalicheBillboardWash` under taklamper for `CALICHE MOTOR SERVICE`.
  - **Klokke-/lysavviksmerknad for `C3` (`e7-c3-1940-approach`):** For å bevare `S47Sky.cpp` sin eksisterende solnedgangskurve (`18:27` MST) og eksisterende himmelselvtester urørt, bruker `e7-c3-1940-approach` soltids-offsettet `-(5 + 26/60) * 3600` (vist som `18:34` MST på HUD).

---

## 2. Streng verifikasjonstabell (`PASS / FAIL / UNVERIFIED`)

| Kontroll | Status | Bevis / måling |
|---|---|---|
| `syntaxcheck.sh` (endrede C++-filer) | **PASS** | `Tools/mergegate/syntaxcheck.sh . HEAD` ga `SYNTAX/LINT PASS` (`ok` på `S47CalicheNature.cpp`, `S47Clouds.cpp`, `S47Sky.cpp`). |
| Uavhengig kodegjennomgang & Gauntlet-kritikk | **PASS** | Kodegjennomgang `APPROVED`; visuell Gauntlet-kritikk (`wave8_nm_polish/`) `APPROVED` etter fjerning av `AsphaltPatch`-ringer og justering av `SERVICE`-bay-rekvisitter. |
| Editor-kompilering (`build-editor.sh`) | **PASS** | `[2/2] Link libUnrealEditor-Signal47.so`, `Result: Succeeded` (`21.91 s`). |
| `7A` Isolert `.umap`-redigerbarhet & lagring | **PASS** | [qa_7a_editability.txt](file:///home/tom/SIGNAL-47/Docs/Design/World/SAROOperatorrom/Serie01/Kontroll/qa_7a_editability.txt): `S47_7A_EDITABILITY_PASS z=65.00 ... intensity=425.0 ... dup_cubes=0 dup_lights=0`, `0 error(s)`. |
| Beskyttede `.umap`-kart (`Original.sha256`) | **PASS** (kart) | Alle 6 `.umap`-filene (`CalicheCounty_Main`, `CalicheWorld_Art`, `Caliche_Outposts`, `Caliche_TerrainRoads`, `Caliche_Town`, `SARO_Observatory`) er `OK`. (`Signal47.uproject` har forventet UE 5.9 `EngineAssociation`-endring.) |
| Pakking (`package-linux.sh`, UE 5.9.0) | **PASS** | `BuildCookRun` fullført på `436.20 s` (`BUILD SUCCESSFUL`, `ExitCode=0`, `11 269` pakker, `0` materialfeil). |
| Pakket `-S47SmokeTest -S47SelfTest` | **PASS** | `S47: self test OK (11395 checks)`, `S47: smoke test OK, RHI Vulkan, frame 478, viewport 1600x872, parts 4005, phase 1, modal none`, `0` `Default Material`. |
| Night Shift regresjon (`rooms` i pakket bygg) | **PASS** | `caliche-shift-test.py --game ... rooms`: `exit 0` (`~91 s`), `S47 Midnight PASS: walked from till through workshop, parts room, internal stairs, two WC doors and independent receiving exit... one till receipt 369 cents`. |
| Night Shift D330 (`d330-features` i pakket bygg) | **PASS** | `caliche-shift-test.py --game ... d330-features`: `exit 0`, `S47 Midnight D330 PASS: desk radio 1420/1230/1090 cycle, UV phosphor note ($0.50), shop upgrade 8-round persist across title to night 2 (8/8)`. |
| Pakket bildeopptak (`etappe7`, `packaged_final_v3/`) | **PASS** | `PARTIAL PASS, 29 PNGs, view= light=2`, `8213 scrub HISM + 108 NM rock/cactus HISM + 4 bay props + 14 decals`, `0` `Default Material`. |
| `7F` Automatisk lyd- og romdempingskontroll | **PASS** | [qa_7f_audio.txt](file:///home/tom/SIGNAL-47/Docs/Design/World/SAROOperatorrom/Serie01/Kontroll/qa_7f_audio.txt): `48000 Hz`, `195 recordings`, `8 recipes`, alle radio-/lyd-SelfTests inkl. `US47Audio` & `S47IndoorAudio` (`interior 1.00, outdoor 0.000`). |
| `7H` Ytelse & VRAM (3 kjøringer `1600x872` Vulkan, `ctrl`/`yard`) | **PASS** | [qa_7h_perf.txt](file:///home/tom/SIGNAL-47/Docs/Design/World/SAROOperatorrom/Serie01/Kontroll/qa_7h_perf.txt): oppvarmet median `high ctrl` `16.61 ms` (~`60.2 FPS`), `high yard` `17.15 ms` (~`58.3 FPS`), `ultra` `26.15–26.44 ms` (~`37.8–38.2 FPS`), `max` `32.76–44.01 ms` (~`22.7–30.5 FPS`), topp VRAM `6229 / 6774 MB`, `demoted = 0 MB` over alle presets. |
| `7F` Subjektiv lytting i hodetelefon / stereo | **UNVERIFIED** | Krever fysisk ørelytting av Tom ved manuell spilltest (`venter på Tom`). |
| Bred utrulling utover SARO Operatørrom & Caliche-piloten | **UNVERIFIED** | Holdt tilbake etter instruks inntil Tom har godkjent bildene. |

---

## 3. Før / etter og bildebevis (`packaged_final_v3/`)

- **Referansefasit (SARO Kontrollrom):** `Docs/Design/World/WorldAndSaroOverhaul/Referanser/ref_1986_saro_controlroom.png`
- **Bildelogg (Serie 01 + C1–C5):** [Bildelogg_UE59.csv](file:///home/tom/SIGNAL-47/Docs/Design/World/SAROOperatorrom/Serie01/Bildelogg_UE59.csv)
- **Endelige pakkede bilder (29 stk.):** `Docs/Design/World/SAROOperatorrom/Serie01/UE59/packaged_final_v3/`
  - SARO Operatørrom & pultopprydding: `night-e7-a01-door-wide.png`, `night-e7-a02-operator-seat.png`, `night-e7-a03-console-angle.png`, `night-e7-a04-window-back.png`, `night-e7-d05-crt-desk.png`, `night-e7-d06-cable-rear.png`, `night-e7-d08-recorder.png`, `night-e7-d09-log-lamp.png`, `night-e7-d11-chair-floor.png`, `night-e7-d12-rx-rack.png`
  - Lysstudie (`7C`): `night-e7-l13-night-base.png`, `night-e7-l14-lamp-off.png`, `night-e7-l15-parked.png`, `night-e7-l16-blackout.png`
  - Caliche-piloten (`C1–C5` + natt): `night-e7-c1-0800-door.png`, `night-e7-c2-1300-pumps.png`, `night-e7-c3-1940-approach.png`, `night-e7-c4-2300-canopy.png`, `night-e7-c5-0300-plains.png`, `night-e7-caliche-shop.png`

---

## 4. Prøv dette først

1. Start testkandidaten via **`SIGNAL / 47 (UE 5.9 Test)`** på skrivebordet (egen testprofil `-UserDir=/home/tom/.local/share/signal47/ue59-etappeb-test/`, rører ikke `/home/tom/Games/Signal47/Linux`).
2. **SARO Operatørrom:** Se på midtkonsollen (`e7-d09`, skiftlogg/utskrift uten kollisjon), NW open-reel båndopptaker (`e7-d08`), bakveggen (`RADIO DECK`, dørsprekke, `RX-BANK 3`), og test røykepause (`7K`) ved askebegeret utenfor brannutgangen. Lytt samtidig etter inne-/utedemping og eventuelt ekko med fysisk lyd (`7F`).
3. **Caliche-piloten (`C1–C5`):** Kjør bort til `CALICHE MOTOR SERVICE` langs hovedveien (gjerne rundt skumring ~`18:30` og natt `23:00` / `03:00`) og sjekk `Cactus11`, klyngestein og bakkekontakt langs hele 300 m-korridoren, `SERVICE`-bay-rekvisitter, samt nattehimmelen (`03:00`).
4. Gi beskjed hvis stilen på operatørrommet og Caliche-piloten er godkjent før bred utrulling starter i neste steg av Etappe 7.
