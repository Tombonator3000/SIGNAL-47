# Etappe 7 — Leveranserapport (SARO Operatørrom + Caliche-piloten)

- **Tidspunkt:** 17. desember 2026 kl. 14:33 CET (oppdatert milepæl `v6` etter Bolke 7 & Bolke 8)
- **Git-gren og commit:** `codex/caliche-originalbutikk` @ `fb5f18e54` (lokalt, ikke pushet)
- **Pakket testkandidat:** `/home/tom/scratch-bm/Signal47-day-20261106/e7-ue59-candidate/Linux/Signal47.sh`
- **Skrivebordssnarvei:** `/home/tom/Desktop/signal47-ue59-test.desktop` (`-S47Title -UserDir=/home/tom/.local/share/signal47/ue59-etappeb-test/`)
- **Avgrensning:** Kun **SARO Operatørrom** (`Serie01` + `7A`/`7C`/`7D`/`7E`/`7F`/`7K`) og **Caliche-piloten** (`Caliche Motor Service` + ~300 m innkjøring og riksveikorridor i Freeform `Caliche_E`). Ingen bred utrulling utført; `/home/tom/Games/Signal47/Linux` er helt urørt.

---

## 1. Hovedendringer i Etappe 7 (Bolke 1–8)

### A. SARO Operatørrom & Gårdsplass (`Serie01`, Bolke 5A, 5D, 6A, 7B & 8A)
- **Pultopprydding, `D06`, `crtLeft`/`crtRight` & `D08` (`SM_SaroE7_OperatorDeskKit`, `SM_Lived_ControlDressing`, commits `d71c26a06`, `221cf6264`, `fb5f18e54`):**
  - Fjernet kolliderende øst-askebeger, overdimensjonert beige tape-rull og overlappende permer/g219-geometri i `unreal/ArtSource/Lived/control_dressing.py`, eksportert på nytt til FBX (`34 940` triangler, `28` materialer) og trygt reimportert i UE 5.9.0 med legacy FBX-importer uten sletting (`30 588` triangler, `27` materialspor, `SHARED_ORIGIN_OK`).
  - **Bolke 6A (`D06`, `build_saro_e7_firstslice.py` + `import_saro_e7.py` + `S47ProductionViews.cpp`):** Flyttet D06-breakout, kontaktplate, støpt strømplugg med 5-rings strekkavlaster, koaks-hylse, børstet stål P-klips og ny børstet/gummi bordgrommet `(0.515, by, -4.085)` ut til høyre-bakre flanke av `crtCenter` (`X=0.320..0.522`) midt i skrivebordslampens lyskjegle uten kollisjon med ShiftLog eller lampefot, samt oppgradert `M_SaroE7_BrassTag` til patinert metallisk messing (`metallic=0.88, roughness=0.26`, med stålmalje og nagle).
  - **Bolke 7B (`crtLeft` & `crtRight` kabelseler, `221cf6264`):** Refaktorert `add_crt_cable_harness(g, base_x, surf_y, include_brass_tag, side_sign)` og montert komplett breakout, plugger, 5-rings strekkavlaster, koaks, P-klemme og bordgjennomføring både på høyre flanke av `crtLeft` (`X=-2.15, side_sign=+1.0`) og speilet på romsynlig venstre flanke av `crtRight` (`X=+2.15, side_sign=-1.0`, god klaring til `foam_cup`, `pen_box` og permer), verifisert i Blender-nærbilder (`A03_crtLeft_cable`, `A04_crtRight_cable`) og i UE-bildene `console`/`a03`/`a01`.
  - **Bolke 8A (`D08` 1986 Magnetbånd-transport, `fb5f18e54`):** Lagt til `add_d08_tape_transport(g)` montert flukt under spolene i NW-kabinettet (`X=-5.386..-5.363, Y=1.186..1.304`): stålchassis, 2 ytre styreruller med bakre flenser, spennrulle, gummi klemmevalse, sentral 3-hodeblokk med messing kalibreringsplate, fysisk 1/2"-båndstreng fra spole til spole og 5 transportknapper (midtre STOP-knapp i gummi). Reimportert trygt med `S47_E7_ONLY_DESK_KIT=1` (`12 132` triangler, `9` slotter, `SM_SaroV2_HeroConsoles.uasset` helt urørt).
- **Bolke 5A — SARO gårdsplass & nordvindu (`S47CalicheNature.cpp`, commit `86e8f9ffa`):**
  - Spawner en egen `S47SaroPilotNature`-aktør i `SaroFrame` med `1 450` strengt `Landscape`-sporede kratt-/gress-/stein-HISM-er + `48` New Mexico kaktus-/steinklynge-instanser (`SM_Fab1123_Cactus11`, ikke saguaro/`BranchCactus`) + `6` `RoadDebris`-grusdekaler synlige i opplyste sandsoner gjennom nordvinduet (`a02`, `d08`, `d10`, `l15`, `l16`), med full klaring mot betongplate, portsti, nordtrapp, antennerad-gjerder og antennesilhuetter.
- **Bolke 5D — `7F` SARO ytterdør-lyddemping (`S47IndoorAudio.cpp`, commit `0b4441f35`):**
  - Innført `SaroDoorInterior(...)` og sjekk av `exitDoor` / `doorEast` / `doorSouth` i `Interior01`: når begge ytterdørene er lukket (eller `exitDoor` er bak lukket `doorSouth` i operatørrommet), holdes `interior 1.00, outdoor 0.000`; når relevant ytterdør står åpen, lekker utelyden gradvis inn etter avstand (`1 - DoorLeak(Dist)`).
- **Lysstudie (`7C`), luftpartikler & `7K` Røykepause-UX:**
  - Nullet flytende oransje kulebillboards over antennefeltet på `Caliche_E`, strammet `LivedRackGlow`/`LivedCorridorCrack`, lagt inn `e7-l13`–`l16`, kjøpstips mot askebeger (`BuyToPouch`) og håndbeskjeden `"Set down what you carry to light a cigarette"`.

### B. Caliche-piloten & Nattehimmel (`Caliche_E` Freeform, C1–C5, Bolke 5B, 5C, 6B, 7A & 8B)
- **Utvidet ~300 m New Mexico-ørkenkorridor (`S47CalicheNature.cpp`, commits `233573e98`..`fb5f18e54`):**
  - `8 213` kratt-/gress-/stein-HISM-instanser + `108` New Mexico kaktus-/steinklynge-instanser + `4` `SERVICE`-bay-rekvisitter (`RustyWheel`, `CementBags`, `WireSpool`, `TrashCan`) + `15` bakkedekaler (`OilStain` + `RoadDebris`, inkl. bruksspor foran `Fizz COLA` i `caliche-shop`).
  - **Bolke 6B, 7A & 8B oppkjørselsgrus, varme NM-sandsteinsklynger & forplass (`S47CalicheNature.cpp`, commits `d71c26a06`, `221cf6264`, `fb5f18e54`):**
    - Automatisk asfaltytterkant-skanning (`ScanPavementBounds`, `Z=2044..2096`) med `24` 2K Megascans grus-/sand-overgangsdekaler (`M_Fab1123_SurfaceDecal` via delt `PlaceGravelSurfaceDecal`), inkludert dedikert grusovergang ved MESA-skiltfoten (`7993.15, 2042.00`), søndre pumpeøy-innkjørsel (`7990.80, 2064.20`), `caliche-shop`-forplassen (`7986.20, 2069.20` og `7984.80, 2074.50`) og `c5`-skulderen (`7996.40, 2045.80`), uten spredning ut i kjørefelt eller hovedvei (`MaxHitX < 8020.75`).
    - Erstattet ensformige grå småstein med `31` klynger av allerede VRAM-residente varme NM-sandstein (`SM_Fab1116_PileRock` `Scale 0.28..0.42` og `SM_Fab1116_ClusterRock` `Scale 0.18..0.28`, `NoCollision`, `CastShadow=true`, `0.75` skråningstilpasning), med bare sandflater mellom klyngene og forankrede skiltfot-/grunnmur-/forgrunnssteiner ved MESA-skiltet, butikken og `c5`.
- **Bolke 5B (`7B`) veikant-delineering & gammel ranch-inngjerding:** `123` `SM_Yard_BarbedSpan`-piggtrådspenn langs øst-/vestsiden utenfor veibåndet (`RoadMarginCm >= 620 cm`, hoppet over ved stasjonen og `TownCross`-kryss, `8 %` naturlige åpninger, `FRotationMatrix::MakeFromXZ`/`MakeFromYZ` + bakkepivot `Z=0`) og `41` `SM_Yard_FencePost`-stolper (ranch-endestolper + skulderdelinatorer hvert `22 m` langs skulderbeltet `210..460 cm` utenfor asfalt, unntatt vest-innkjørsel).
- **Himmel og bevegelige skyskygger (`S47Sky.cpp`, `S47Clouds.cpp`, commits `233573e98` & `08284c8fe`):**
  - Senket stjernegulv i åpen mørk ørken (`DawnOut` `0.30..0.46`) med nålestikkstjerner (`PROut <= 0.34`) og justert `s47.clouds.NightThin = 0.76`.
  - **Bolke 5C (`7C`) skyskygger:** `s47.clouds.ShadowStrength` (`0.90`) og `s47.clouds.ShadowExtent` (`24.0` km) i `BuildClouds()`/`SetClouds()`, skalert mykt mot `SkyDawn` (`0.06..0.30`).
- **Klokke-/lysavviksmerknad for `C3` (`e7-c3-1940-approach`):** Beholder soltids-offsettet `-(5 + 26/60) * 3600` (`18:34` MST på HUD) for å bevare `18:27`-almanakken og eksisterende himmelselvtester.

---

## 2. Streng verifikasjonstabell (`PASS / FAIL / UNVERIFIED`)

| Kontroll | Status | Bevis / måling |
|---|---|---|
| `syntaxcheck.sh` (endrede C++-filer) | **PASS** | `Tools/mergegate/syntaxcheck.sh . HEAD` ga `SYNTAX/LINT PASS` for alle endrede C++-filer (`S47CalicheNature.cpp` gjennom Bolke 7 & 8). |
| Uavhengig kodegjennomgang & Gauntlet-kritikk | **PASS** | Kodegjennomgang `APPROVED` for Bolke 7 (`526eaedd`) og Bolke 8 (`e5241125`); visuelt Gauntlet-sluttblikk (`1ff78a99`) på pakket `packaged_final_v6/` (29 PNG) mot `packaged_final_v5/` returnerte **`APPROVED`** (`0` P0–P3-funn). |
| `7A` Isolert `.umap`-redigerbarhet & lagring | **PASS** | [qa_7a_editability.txt](file:///home/tom/SIGNAL-47/Docs/Design/World/SAROOperatorrom/Serie01/Kontroll/qa_7a_editability.txt): `S47_7A_EDITABILITY_PASS z=65.00 ... intensity=425.0 ... dup_cubes=0 dup_lights=0`, `0 error(s)`. |
| Beskyttede `.umap`-kart (`Original.sha256`) | **PASS** (kart) | Alle 6 `.umap`-filene (`CalicheCounty_Main`, `CalicheWorld_Art`, `Caliche_Outposts`, `Caliche_TerrainRoads`, `Caliche_Town`, `SARO_Observatory`) er `OK`. (`Signal47.uproject` har forventet UE 5.9 `EngineAssociation`-endring.) |
| Pakking (`package-linux.sh`, UE 5.9.0) | **PASS** | `BuildCookRun` fullført på `444.33 s` (`BUILD SUCCESSFUL`, `ExitCode=0`, `11 269` pakker / `33 438` UFS-filer, `0` materialfeil). |
| Pakket `-S47SmokeTest -S47SelfTest -S47Face=room` | **PASS** | `S47: self test OK (11396 checks)`, `S47: smoke test OK, RHI Vulkan, frame 484, viewport 1600x872, parts 4005, phase 1, modal none`, `0` `FAIL`, `0` `Default Material`. |
| Night Shift regresjon (`rooms` i pakket bygg) | **PASS** | `caliche-shift-test.py --game ... rooms`: `exit 0`, `S47 Midnight PASS: walked from till through workshop, parts room, internal stairs, two WC doors and independent receiving exit... one till receipt 369 cents`. |
| Night Shift D330 (`d330-features` i pakket bygg) | **PASS** | `caliche-shift-test.py --game ... d330-features`: `exit 0`, `S47 Midnight D330 PASS: desk radio 1420/1230/1090 cycle, UV phosphor note ($0.50), shop upgrade 8-round persist across title to night 2 (8/8)`. |
| Pakket bildeopptak (`etappe7`) | **PASS** | `packaged_final_v6/` (`29` PNG, `Caliche driveway gravel decals=24 rock_clusters_stones=31`, `0` `Default Material`); `packaged_final_v4_detail/` (`2` PNG for `7B`). |
| `7F` Automatisk lyd- og romdempingskontroll | **PASS** | [qa_7f_audio.txt](file:///home/tom/SIGNAL-47/Docs/Design/World/SAROOperatorrom/Serie01/Kontroll/qa_7f_audio.txt): `48000 Hz`, `195 recordings`, `8 recipes`, `S47IndoorAudio::SelfTest` (inkl. `SaroDoorInterior`) PASS, `interior 1.00, outdoor 0.000`. |
| `7H` Ytelse & VRAM (3 kjøringer `1600x872` Vulkan, `ctrl`/`yard`) | **PASS** | [qa_7h_perf.txt](file:///home/tom/SIGNAL-47/Docs/Design/World/SAROOperatorrom/Serie01/Kontroll/qa_7h_perf.txt): oppvarmet snitt `high ctrl` `16.92 ms` (`gpu 15.67 ms`, r3 `16.79 ms`, ~`59.1 FPS`), `high yard` `16.59 ms` (`gpu 15.39 ms`, r3 `16.44 ms`, ~`60.3 FPS`), `ultra` `25.80–25.84 ms`, `max` `34.56–46.74 ms`, topp VRAM `6365 / 6767 MB`, `demoted = 0 MB` over alle presets. |
| `7F` Subjektiv lytting i hodetelefon / stereo | **UNVERIFIED** | Krever fysisk ørelytting av Tom ved manuell spilltest (`venter på Tom`). |
| Bred utrulling utover SARO Operatørrom & Caliche-piloten | **UNVERIFIED** | Holdt tilbake etter instruks inntil Tom har godkjent bildene. |

---

## 3. Før / etter og bildebevis (`packaged_final_v6/`)

- **Referansefasit (SARO Kontrollrom):** `Docs/Design/World/WorldAndSaroOverhaul/Referanser/ref_1986_saro_controlroom.png`
- **Bildelogg (Serie 01 + C1–C5 + 7B):** [Bildelogg_UE59.csv](file:///home/tom/SIGNAL-47/Docs/Design/World/SAROOperatorrom/Serie01/Bildelogg_UE59.csv)
- **Endelige pakkede bilder (29 + 2 stk.):** `Docs/Design/World/SAROOperatorrom/Serie01/UE59/packaged_final_v6/` og `Docs/Design/World/SAROOperatorrom/Serie01/UE59/packaged_final_v4_detail/`
  - SARO Operatørrom & nordvindu-natur (Bolke 5A, 6A, 7B, 8A): `night-e7-a01-door-wide.png`, `night-e7-a02-operator-seat.png`, `night-e7-a03-console-angle.png` (`crtLeft`+`crtRight` kabler), `night-e7-a04-window-back.png`, `night-e7-d05-crt-desk.png`, `night-e7-d06-cable-rear.png` (**`D06` `Godkjent teknisk`**), `night-e7-d08-recorder.png` (**`D08` magnetbånd-transport**), `night-e7-d09-log-lamp.png`, `night-e7-d10-lamp-glass.png`, `night-e7-d11-chair-floor.png`, `night-e7-d12-rx-rack.png`
  - Lysstudie (`7C`): `night-e7-l13-night-base.png`, `night-e7-l14-lamp-off.png`, `night-e7-l15-parked.png`, `night-e7-l16-blackout.png`
  - Caliche-piloten (`C1–C5` + `7B` + `7C` + `6B/7A/8B` NM-sandstein & grus): `night-e7-c1-0800-door.png`, `night-e7-c2-1300-pumps.png`, `night-e7-c3-1940-approach.png`, `night-e7-c4-2300-canopy.png`, `night-e7-c5-0300-plains.png`, samt `night-e7-caliche-approach.png`, `night-e7-caliche-shop.png` og `packaged_final_v4_detail/night-b7-caliche-roadside-east.png` / `west.png`.

---

## 4. Prøv dette først

1. Start testkandidaten via **`SIGNAL / 47 (UE 5.9 Test)`** på skrivebordet (egen testprofil `-UserDir=/home/tom/.local/share/signal47/ue59-etappeb-test/`, rører ikke `/home/tom/Games/Signal47/Linux`).
2. **SARO Operatørrom:** Se `crtLeft`/`crtCenter`/`crtRight` bakkabler, nytt `D08` magnetbånd-transportdekk i NW-kabinettet, utsyn gjennom nordvinduet (5A New Mexico-ørken), test røykepause (`7K`), og åpne/lukk ytterdørene (`exitDoor` / `doorEast` / `doorSouth`) med fysisk lyd på (`7F`).
3. **Caliche-piloten (`C1–C5`):** Kjør strekningen forbi `CALICHE MOTOR SERVICE` i morgen-/ettermiddags-/skumringslys (`08:00`, `13:00`, `18:34` MST) og se ranch-piggtrådgjerdene, skulder-delinatorene (`7B`), varme NM-sandsteinsklynger og 2K grusdekaler langs oppkjørsel/butikk/MESA-skilt, drivende skyskygger (`7C`), samt `23:00` / `03:00` nattehimmel.
4. Gi beskjed om `7F` ørelytting, `D08`, eller bred utrulling når ønsket.
