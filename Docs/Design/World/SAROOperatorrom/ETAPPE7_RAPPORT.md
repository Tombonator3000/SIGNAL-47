# Etappe 7 — Leveranserapport (SARO Operatørrom + Caliche-piloten)

- **Tidspunkt:** 17. desember 2026 kl. 16:13 CET (oppdatert milepæl `v7` etter Bolke 9 & Bolke 10)
- **Git-gren og commit:** `codex/caliche-originalbutikk` @ `d64d6a4d0` (inkl. `5b6754df4`, lokalt, ikke pushet)
- **Pakket testkandidat:** `/home/tom/scratch-bm/Signal47-day-20261106/e7-ue59-candidate/Linux/Signal47.sh`
- **Skrivebordssnarvei:** `/home/tom/Desktop/signal47-ue59-test.desktop` (`-S47Title -UserDir=/home/tom/.local/share/signal47/ue59-etappeb-test/`)
- **Avgrensning:** Kun **SARO Operatørrom** (`Serie01` + `7A`/`7C`/`7D`/`7E`/`7F`/`7K`) og **Caliche-piloten** (`Caliche Motor Service` + ~300 m innkjøring og riksveikorridor i Freeform `Caliche_E`). Ingen bred utrulling utført; `/home/tom/Games/Signal47/Linux` er helt urørt.

---

## 1. Hovedendringer i Etappe 7 (Bolke 1–10)

### A. SARO Operatørrom & Gårdsplass (`Serie01`, Bolke 5A, 5D, 6A, 7B, 8A, 9A & 10A)
- **Pultopprydding, `D06`, `crtLeft`/`crtRight`, `D08`, `D12` & `A04` (`SM_SaroE7_OperatorDeskKit`, `SM_Lived_ControlDressing`, commits `d71c26a06`..`d64d6a4d0`):**
  - Fjernet kolliderende øst-askebeger, overdimensjonert beige tape-rull og overlappende permer/g219-geometri i `unreal/ArtSource/Lived/control_dressing.py`, eksportert på nytt til FBX (`34 940` triangler, `28` materialer) og trygt reimportert i UE 5.9.0 med legacy FBX-importer uten sletting (`30 588` triangler, `27` materialspor, `SHARED_ORIGIN_OK`).
  - **Bolke 6A (`D06`, `build_saro_e7_firstslice.py` + `import_saro_e7.py` + `S47ProductionViews.cpp`):** Flyttet D06-breakout, kontaktplate, støpt strømplugg med 5-rings strekkavlaster, koaks-hylse, børstet stål P-klips og ny børstet/gummi bordgrommet `(0.515, by, -4.085)` ut til høyre-bakre flanke av `crtCenter` (`X=0.320..0.522`) midt i skrivebordslampens lyskjegle uten kollisjon med ShiftLog eller lampefot, samt oppgradert `M_SaroE7_BrassTag` til patinert metallisk messing (`metallic=0.88, roughness=0.26`, med stålmalje og nagle).
  - **Bolke 7B (`crtLeft` & `crtRight` kabelseler, `221cf6264`):** Refaktorert `add_crt_cable_harness(g, base_x, surf_y, include_brass_tag, side_sign)` og montert komplett breakout, plugger, 5-rings strekkavlaster, koaks, P-klemme og bordgjennomføring både på høyre flanke av `crtLeft` (`X=-2.15, side_sign=+1.0`) og speilet på romsynlig venstre flanke av `crtRight` (`X=+2.15, side_sign=-1.0`, god klaring til `foam_cup`, `pen_box` og permer), verifisert i Blender-nærbilder (`A03_crtLeft_cable`, `A04_crtRight_cable`) og i UE-bildene `console`/`a03`/`a01`.
  - **Bolke 8A (`D08` 1986 Magnetbånd-transport, `fb5f18e54`):** Lagt til `add_d08_tape_transport(g)` montert flukt under spolene i NW-kabinettet (`X=-5.386..-5.363, Y=1.186..1.304`): stålchassis, 2 ytre styreruller med bakre flenser, spennrulle, gummi klemmevalse, sentral 3-hodeblokk med messing kalibreringsplate, fysisk 1/2"-båndstreng fra spole til spole og 5 transportknapper (midtre STOP-knapp i gummi). Reimportert trygt med `S47_E7_ONLY_DESK_KIT=1` (`SM_SaroV2_HeroConsoles.uasset` helt urørt).
  - **Bolke 9A (`D12` skriverstasjon & `EXCEPTIONS`-kontroll, `5b6754df4`):** Lagt til `add_d12_printer_station(g)` med veggkoblingsboks over brystningslisten (`Y=1.065`, med messingmerke), vertikalt EMT-rør med 2 veggklemmer opp til kabelstige, parallelle strøm- og seriekabler (26–32 mm separasjon) gjennom dobbel P-klemme og skrue på bordkanten til matriseskriver, samt utskriftsbrett i børstet stål med grønnstripet ark og blyant flukt mot bordplate (`14 082` triangler, `saro_e7_import_report.json` = `PASS`). Blå `EXCEPTIONS`-permrygg kontrollert skarp og lesbar i pakket bygg (`std=21.6`).
  - **Bolke 10A (`A04` radiobenk-koblingsboks & kabelstamme, `d64d6a4d0`):** Lagt til `add_a04_radio_bench_conduit(g)` med sørvegg-koblingsboks over brystningslist (`(-1.550, 1.065, 4.462)` klar av dør `-1.865` og oppslag `>= -0.68`), vertikalt EMT-rør til takstige (`Y=2.60, Z=4.30`), og parallelle RF-/strømkabler med 4 vegg-P-klemmer og dobbel P-klemme langs radiobenken frem til `cbBase`, `terminal_3278` og `reel_tc510` (`16 830` triangler, `saro_e7_import_report.json` = `PASS`).
- **Bolke 5A — SARO gårdsplass & nordvindu (`S47CalicheNature.cpp`, commit `86e8f9ffa`):**
  - Spawner en egen `S47SaroPilotNature`-aktør i `SaroFrame` med `1 450` strengt `Landscape`-sporede kratt-/gress-/stein-HISM-er + `48` New Mexico kaktus-/steinklynge-instanser (`SM_Fab1123_Cactus11`, ikke saguaro/`BranchCactus`) + `6` `RoadDebris`-grusdekaler synlige i opplyste sandsoner gjennom nordvinduet (`a02`, `d08`, `d10`, `l15`, `l16`), med full klaring mot betongplate, portsti, nordtrapp, antennerad-gjerder og antennesilhuetter.
- **Bolke 5D — `7F` SARO ytterdør-lyddemping (`S47IndoorAudio.cpp`, commit `0b4441f35`):**
  - Innført `SaroDoorInterior(...)` og sjekk av `exitDoor` / `doorEast` / `doorSouth` i `Interior01`: når begge ytterdørene er lukket (eller `exitDoor` er bak lukket `doorSouth` i operatørrommet), holdes `interior 1.00, outdoor 0.000`; når relevant ytterdør står åpen, lekker utelyden gradvis inn etter avstand (`1 - DoorLeak(Dist)`).
- **Lysstudie (`7C`), luftpartikler & `7K` Røykepause-UX:**
  - Nullet flytende oransje kulebillboards over antennefeltet på `Caliche_E`, strammet `LivedRackGlow`/`LivedCorridorCrack`, lagt inn `e7-l13`–`l16`, kjøpstips mot askebeger (`BuyToPouch`) og håndbeskjeden `"Set down what you carry to light a cigarette"`.

### B. Caliche-piloten & Nattehimmel (`Caliche_E` Freeform, C1–C5, Bolke 5B, 5C, 6B, 7A, 8B, 9B & 10B)
- **Utvidet ~300 m New Mexico-ørkenkorridor (`S47CalicheNature.cpp`, commits `233573e98`..`d64d6a4d0`):**
  - **Bolke 9B & 10B (`5b6754df4` & `d64d6a4d0`, `S47CalicheNature.cpp` + `S47StationSurfaces.cpp` + `gas_grime.json`):**
    - Identifiserte og maskerte bakte svarte `M_OilStain`-blekkflekker på `SM_CalicheBackyard_Lift` (slot `37 M_OilStain`) og `FuelLevel`-static-mesh med `M_Web_Lit_Masked` (`Opacity = 0.f`, tilbakestilt rent ved `K.Surfaces <= 0.0`), og dempet oljeflekkoppskriftene i `gas_grime.json` (`0.22..0.34`, alle 62 flekker og `SelfTest`-grenser bevart). Byttet ut harde `OilSpecs` med 2 dempede `PumpDebrisSpecs`.
    - Utvidet `AddAnchoredStone` med `MeshPebB` (`SM_Fab1116_ClusterRock`) og `ShopAndC5StoneCoords` (4 forankrede lavprofil-kantsteiner langs nordvegg/innkjørsel og `c5`), strammet `DrivewaySamples` til `3.2 m` steg (`FZ 2044.0..2108.5`, `MaxX < 8017.75`) med varmere grustoning (`Tint (1.16, 1.00, 0.80)`) og bredere dekaler (`2.35..3.05 x 1.10..1.50`), til totalt `41` oppkjørselsgrusdekaler og `51` varme NM-sandsteinsklynger (`SM_Fab1116_PileRock`/`ClusterRock`, `NoCollision`, `CastShadow=true`).
- **Bolke 5B (`7B`) veikant-delineering & gammel ranch-inngjerding:** `123` `SM_Yard_BarbedSpan`-piggtrådspenn langs øst-/vestsiden utenfor veibåndet (`RoadMarginCm >= 620 cm`, hoppet over ved stasjonen og `TownCross`-kryss, `8 %` naturlige åpninger, `FRotationMatrix::MakeFromXZ`/`MakeFromYZ` + bakkepivot `Z=0`) og `41` `SM_Yard_FencePost`-stolper (ranch-endestolper + skulderdelinatorer hvert `22 m` langs skulderbeltet `210..460 cm` utenfor asfalt, unntatt vest-innkjørsel).
- **Himmel og bevegelige skyskygger (`S47Sky.cpp`, `S47Clouds.cpp`, commits `233573e98` & `08284c8fe`):**
  - Senket stjernegulv i åpen mørk ørken (`DawnOut` `0.30..0.46`) med nålestikkstjerner (`PROut <= 0.34`) og justert `s47.clouds.NightThin = 0.76`.
  - **Bolke 5C (`7C`) skyskygger:** `s47.clouds.ShadowStrength` (`0.90`) og `s47.clouds.ShadowExtent` (`24.0` km) i `BuildClouds()`/`SetClouds()`, skalert mykt mot `SkyDawn` (`0.06..0.30`).
- **Klokke-/lysavviksmerknad for `C3` (`e7-c3-1940-approach`):** Beholder soltids-offsettet `-(5 + 26/60) * 3600` (`18:34` MST på HUD) for å bevare `18:27`-almanakken og eksisterende himmelselvtester.
- **Notert til Bolke 11:** Under første pakkede `v7`-opptak av `night-e7-caliche-shop.png` traff et tilfeldig tørrlynglimt (`FS47Sky::Update`) kvartoppløsningsbufferet for volumetriske skyer og ga midlertidig sjakkbrettmønster over åsen (`P1`). Rent gjenopptak av `v7` bekreftet `0` skyregresjon (`maxRGB=(102, 102, 112)`), og underliggende lynglimt-/opptaksdeterminismefiks tas i Bolke 11.

---

## 2. Streng verifikasjonstabell (`PASS / FAIL / UNVERIFIED`)

| Kontroll | Status | Bevis / måling |
|---|---|---|
| `syntaxcheck.sh` (endrede C++-filer) | **PASS** | `Tools/mergegate/syntaxcheck.sh . HEAD` ga `SYNTAX/LINT PASS` for alle endrede C++-filer (`S47CalicheNature.cpp`, `S47StationSurfaces.cpp`). |
| Uavhengig kodegjennomgang & Gauntlet-kritikk | **PASS** | Kodegjennomgang `APPROVED` for Bolke 9 (`6ad0467a`) og Bolke 10 (`6a97385c`); visuelt Gauntlet-sluttblikk (`47fab086`) på pakket `packaged_final_v7/` (29/29 PNG etter lukket `e7-caliche-shop`-merknad) mot `packaged_final_v6/` og `wave19_bolke10/` returnerte **`APPROVED`** (`0` åpne P0–P2-funn). |
| `7A` Isolert `.umap`-redigerbarhet & lagring | **PASS** | [qa_7a_editability.txt](file:///home/tom/SIGNAL-47/Docs/Design/World/SAROOperatorrom/Serie01/Kontroll/qa_7a_editability.txt): `S47_7A_EDITABILITY_PASS z=65.00 ... intensity=425.0 ... dup_cubes=0 dup_lights=0`, `0 error(s)`. |
| Beskyttede `.umap`-kart (`Original.sha256`) | **PASS** (kart) | Alle 6 `.umap`-filene (`CalicheCounty_Main`, `CalicheWorld_Art`, `Caliche_Outposts`, `Caliche_TerrainRoads`, `Caliche_Town`, `SARO_Observatory`) er `OK`. (`Signal47.uproject` har forventet UE 5.9 `EngineAssociation`-endring.) |
| Pakking (`package-linux.sh`, UE 5.9.0) | **PASS** | `BuildCookRun` fullført på `384.07 s` (`BUILD SUCCESSFUL`, `ExitCode=0`, `11 269` pakker / `33 438` UFS-filer, `0` materialfeil). |
| Pakket `-S47SmokeTest -S47SelfTest -S47Face=room` | **PASS** | `S47: self test OK (11396 checks)`, `S47: smoke test OK, RHI Vulkan, frame 197, viewport 1600x872, parts 3988, phase 1, modal none`, `0` `FAIL`, `0` `Default Material`. |
| Night Shift regresjon (`rooms` i pakket bygg) | **PASS** | `caliche-shift-test.py ... rooms`: `exit 0`, `S47 Midnight PASS` (`369 cents`). |
| Night Shift D330 (`d330-features` i pakket bygg) | **PASS** | `caliche-shift-test.py ... d330-features`: `exit 0`, `S47 Midnight D330 PASS` (`8/8`). |
| Pakket bildeopptak (`etappe7`) | **PASS** | `packaged_final_v7/` (`29` PNG, `Caliche driveway gravel decals=41 rock_clusters_stones=51`, `37 M_OilStain=MID_M_Web_Lit_Masked_2147479853`, `masked 1 baked Fuel M_OilStain static mesh slots`, `0` `Default Material`); `packaged_final_v4_detail/` (`2` PNG for `7B`). |
| `7F` Automatisk lyd- og romdempingskontroll | **PASS** | [qa_7f_audio.txt](file:///home/tom/SIGNAL-47/Docs/Design/World/SAROOperatorrom/Serie01/Kontroll/qa_7f_audio.txt): `48000 Hz`, `195 recordings`, `8 recipes`, `S47IndoorAudio::SelfTest` (inkl. `SaroDoorInterior`) PASS, `interior 1.00, outdoor 0.000`. |
| `7H` Ytelse & VRAM (delt `-UserDir`, `1600x872` Vulkan, `ctrl`/`yard`) | **PASS** | [qa_7h_perf.txt](file:///home/tom/SIGNAL-47/Docs/Design/World/SAROOperatorrom/Serie01/Kontroll/qa_7h_perf.txt): oppvarmet snitt `high ctrl` `17.37 ms` (`gpu 16.11 ms`, r3 `17.31 ms`, ~`57.6 FPS`), `high yard` `17.60 ms` (`gpu 16.38 ms`, r3 `17.50 ms`, ~`56.8 FPS`), `ultra` `26.92–27.81 ms`, `max` `34.34–46.34 ms`, topp VRAM `6355 / 6766 MB`, `demoted = 0 MB` over alle presets. |
| `7F` Subjektiv lytting i hodetelefon / stereo | **UNVERIFIED** | Krever fysisk ørelytting av Tom ved manuell spilltest (`venter på Tom`). |
| Bred utrulling utover SARO Operatørrom & Caliche-piloten | **UNVERIFIED** | Holdt tilbake etter instruks inntil Tom har godkjent bildene. |

---

## 3. Før / etter og bildebevis (`packaged_final_v7/`)

- **Referansefasit (SARO Kontrollrom):** `Docs/Design/World/WorldAndSaroOverhaul/Referanser/ref_1986_saro_controlroom.png`
- **Bildelogg (Serie 01 + C1–C5 + 7B):** [Bildelogg_UE59.csv](file:///home/tom/SIGNAL-47/Docs/Design/World/SAROOperatorrom/Serie01/Bildelogg_UE59.csv)
- **Endelige pakkede bilder (29 + 2 stk.):** `Docs/Design/World/SAROOperatorrom/Serie01/UE59/packaged_final_v7/` og `Docs/Design/World/SAROOperatorrom/Serie01/UE59/packaged_final_v4_detail/`
  - SARO Operatørrom & nordvindu-natur (Bolke 5A, 6A, 7B, 8A, 9A, 10A): `night-e7-a01-door-wide.png`, `night-e7-a02-operator-seat.png`, `night-e7-a03-console-angle.png` (`crtLeft`+`crtRight`+`D12`), `night-e7-a04-window-back.png` (**`A04` radiobenk-koblingsboks/kabelstamme**), `night-e7-d05-crt-desk.png`, `night-e7-d06-cable-rear.png` (**`D06` `Godkjent teknisk`**), `night-e7-d08-recorder.png` (**`D08` magnetbånd-transport**), `night-e7-d09-log-lamp.png`, `night-e7-d10-lamp-glass.png`, `night-e7-d11-chair-floor.png`, `night-e7-d12-rx-rack.png` (**`D12` skriverkabler/brett + skarp `EXCEPTIONS`**)
  - Lysstudie (`7C`): `night-e7-l13-night-base.png`, `night-e7-l14-lamp-off.png`, `night-e7-l15-parked.png`, `night-e7-l16-blackout.png`
  - Caliche-piloten (`C1–C5` + `7B` + `7C` + `6B/7A/8B/9B/10B` NM-sandstein, maskerte oljeflekker & varm grus): `night-e7-c1-0800-door.png`, `night-e7-c2-1300-pumps.png`, `night-e7-c3-1940-approach.png`, `night-e7-c4-2300-canopy.png`, `night-e7-c5-0300-plains.png`, samt `night-e7-caliche-approach.png`, `night-e7-caliche-shop.png` og `packaged_final_v4_detail/night-b7-caliche-roadside-east.png` / `west.png`.

---

## 4. Prøv dette først

1. Start testkandidaten via **`SIGNAL / 47 (UE 5.9 Test)`** på skrivebordet (egen testprofil `-UserDir=/home/tom/.local/share/signal47/ue59-etappeb-test/`, rører ikke `/home/tom/Games/Signal47/Linux`).
2. **SARO Operatørrom:** Se `crtLeft`/`crtCenter`/`crtRight` bakkabler, nytt `D08` magnetbånd-transportdekk i NW-kabinettet, `D12` koblingsboks/EMT-rør/dobbel P-klemme og utskriftsbrett ved matriseskriveren, `A04` koblingsboks/kabelstamme over sørveggens brystningslist, utsyn gjennom nordvinduet (5A New Mexico-ørken), test røykepause (`7K`), og åpne/lukk ytterdørene (`exitDoor` / `doorEast` / `doorSouth`) med fysisk lyd på (`7F`).
3. **Caliche-piloten (`C1–C5`):** Kjør strekningen forbi `CALICHE MOTOR SERVICE` i morgen-/ettermiddags-/skumringslys (`08:00`, `13:00`, `18:34` MST) og se ranch-piggtrådgjerdene, skulder-delinatorene (`7B`), maskert `M_OilStain`, varme NM-sandsteinsklynger og tette 2K grusdekaler langs oppkjørsel/butikk/MESA-skilt, drivende skyskygger (`7C`), samt `23:00` / `03:00` nattehimmel.
4. Gi beskjed om `7F` ørelytting, `D08`/`D12`/`A04`, eller bred utrulling når ønsket.
