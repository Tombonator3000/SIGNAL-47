# SIGNAL / 47 — Kodeopprydding Rapport (Etappe 7)

**Gren:** `codex/caliche-originalbutikk` · **Start-HEAD (etter Caliche_E-løft):** `d810eccc4` · **Dato:** 17. desember 2026

## 1. Del 1 fullført: `Caliche_E.umap` 100 % gråboksfri på alle aktive spillsteder
- `92c86734a`: Caliche Fuel + 300 m vei
- `2d1bc9d95` + `a06996970`: Alderete-gården + SARO kontrollrom & gårdsplass
- `a05d2f6c9`: Sierra Sands Motel
- `bab81725f`: Western Ranch
- `5a1f54fc2`: Caliche Town Sør (Feed, Laundry, Diner)
- `bf8ad3183`: Caliche Town Midt/Nord (Cinema, Sheriff, Grange, Church, Souvenir)
- `c74e89da5`: Caliche Town Boliger (`H01–H08`) & Caliche School
- `297e922d6`: Område 7 (`mine`, `oldPump`, `testSite`) — verifisert i live PIE (`sites_01_mine.png`..`sites_04_testsite_hut.png`)
- `01b6b36f0`: Område 8 (`TrailerPark`, `loneTrailer`) — verifisert i live PIE (`trailerpark_01..03.png`, `lonetrailer_04.png`)
- `d810eccc4`: Null-gråboks-audit (`0` bygningsgråbokser i `Caliche_E.umap`) + fjernet revne bakgrunnsklipper (`E7_Caliche_Mesa_03..08`) verifisert i `town_6c_horizon_fix_tower.png`.

---

## 2. Før- og etter-måling (`unreal/Signal47/Source`)

| Måltall | FØR (Fase A, `d810eccc4`) | ETTER (Fase E + Slutt) | Diff |
|---|---:|---:|---:|
| Totalt kildefiler (`.cpp` + `.h` + `.inl`) | **1 716** (`923` `.cpp`, `778` `.h`, `15` `.inl`) | *venter* | — |
| Linjer C++ (`Source/`) | **678 768** | *venter* | — |
| Registrerte `s47.*`-CVars | **1 280** (`147` prefiksgrupper; `1 594` unike `s47.*`-strenger) | *venter* | — |
| `IsCountyE`-referanser | **77** | *venter* | — |
| `CalicheCounty_Main`-referanser | **9** | *venter* | — |
| `S47FarmWorld`-referanser | **393** | *venter* | — |
| Filer > 3 500 linjer | **15** (topp: `S47MidnightStation.cpp` 10 401, `S47Happenings.cpp` 10 270, `S47Freeform.cpp` 10 179, `S47FreeformTest.cpp` 6 529, `S47Flow.cpp` 6 267, `S47FreeformDirector.cpp` 4 718, `S47DevWaves.cpp` 4 524, `S47TownRemodel.cpp` 4 401, `S47Web.cpp` 4 285, `S47TownSites.cpp` 4 246, `SS47Notebook.cpp` 3 918, `S47CalicheLift.cpp` 3 844, `S47MidnightTest.cpp` 3 780, `S47Places.cpp` 3 727, `S47World.cpp` 3 652) | *venter* | — |
| Ledig diskplass på `/home` | **139 GB** (`>= 100 GB` krav oppfylt) | *venter* | — |

---

## 3. Klassifisering fra Fase A (parallelle `research`-subagenter)

### A. `s47.*`-CVars (`1 280` stk i `147` prefiksgrupper)
- **BEHOLDES:**
  - Spillerinnstillinger: `s47.hud.AimDot`, `s47.Look86`, `s47.display.*` (7).
  - Aktiv Etappe 7C atmosfære/himmel/lys: `s47.sky` (1), `s47.clouds` (12), `s47.fog` (30), `s47.nighthaze` (23), `s47.dusk` (14), `s47.flood` (24), `s47.moon` (4), `s47.heathaze` (3), `s47.haze` (4), `s47.eastwing` (16).
  - Aktiv Etappe 7F lyd: `s47.audio.*` (29, bl.a. `NoYtAll=1`).
  - Åpne `TODO.md`-valg / aktive QA-/dev-brytere: `s47.dev` (3), `s47.caliche` (51), `s47.look.GasModels*` (25), `s47.look.Megaplants`, `s47.look.SaroLightMercury`, `s47.look.Fab1123*`, `s47.look.*` testbrytere, `s47.townmap` (7), `s47.tv.Programme`, `s47.nature.Set`, `s47.pointer.OriginWatch`, `s47.fix.World04`, `s47.econ.FirstSheet40`/`CaseTestsUnpaid`, `s47.tension.Finale47`, `s47.cryptid.FigureShade`/`NewShade`, `s47.invasion.Lock`/`PathDebug`/`Anim2`, `s47.perf.MirrorEveryOther`/`MirrorLite*`, `s47.gaze.Log`, `s47.ui.TextAudit`, `s47.alien.InPlay`/`Hive*`, `s47.hive.Mark*`, `s47.input.PadAll`, `s47.startup.*`, `s47.save.AsyncWrite`.
- **BRENNES INN (Fase C):** Alle godkjente standarder (~635+ CVars), inkludert `s47.dread` (29), `s47.body` (13), `s47.horror` (12), `s47.ufo` (21), `s47.photo` (26), `s47.m1` (19), `s47.saro` (22), `s47.anchor` (8), `s47.dossier` (8), `s47.case` (6), `s47.story` (6), `s47.ward` (5), `s47.motel` (5), `s47.taken` (6), `s47.farm` (10), `s47.flash` (9), `s47.shedglow` (9), `s47.light` (7), `s47.place` (7), `s47.bignight`/`farmlights`/`felt`/`sneak`/`spine`/`text` (24), vedtatte `s47.loop` (39) / `s47.scen` (31) / `s47.econ` (12 av 14) / `s47.town` (25) / `s47.fx` (17) / `s47.night` (16) / `s47.array` (15) / `s47.field` (11) / `s47.signal` (11) / `s47.week` (11) / `s47.neon` (11–12), 2- og 1-CVar-grupper (~79), samt godkjente `s47.look.*`-delgrupper (`LampLift`, `SaroLight`, `GasPhoto`, `OneStation`, `Saro`, `EyeAdapt`, `DarkGrain`, `PP`, osv.). Tilhørende `SelfTest()`-oppslag oppdateres samtidig.

### B. Fase B — Pensjonering av `CalicheCounty_Main` & prosedyrell dobbeltspawning
- **B1:** Lukk aktiv prosedyrell lekkasje i Caliche Town på `Caliche_E` (`S47TownRemodel.cpp`: kun `radio` på `IsCountyE`; `S47CalicheAccess.cpp`: hopp over `assembly.json` gråboks-/skallbygg på `IsCountyE`; `S47Flow.cpp`: skjerme `S47FarmWorld::Reconcile` på `IsCountyE`).
- **B2:** Flytt tester/prober (`S47FirstHourTest.cpp`, `S47MissionAldereteTest.cpp`, `S47FreeformTest.cpp`, `S47GameMode.cpp`, `S47Office.cpp`, `S47AtmosViews.cpp`, `S47AnchorShotsTest.cpp`, `S47ReliefProbe.cpp`, `S47Flow.cpp`) og Alderete-oppdragsankere fra `CalicheCounty_Main`/`S47FarmWorld` over på `Caliche_E.umap`.
- **B3:** Pensjoner `S47FarmWorld`, `CalicheCounty_Main` / legacy sublevel-cook i `DefaultGame.ini`, og `!bCounty`-prosedyrell verdensbygging i `S47Web.cpp`, `S47TownSites.cpp`, `S47CalicheNewHomes.cpp`, `S47CalicheNature.cpp` (behold `bCountyRadio` i `S47TownRemodel`, `bCountyTown` i `S47Props`, `S47CountyPlaces`, `S47CountyAudio`, `S47CountySave`, `FCountyGround`, `S47FreeformWorld`).
- **B4:** Forenkle overflødige `IsCountyE()`-grener som bare skilte gammelt og nytt kart.

### C. Fase D — Fullfør `STORY-OUT` & slett død kode
- **D1:** Rut gjenværende testflagg i `US47Flow::Boot()` (`S47Flow.cpp`) til Freeform; fjern `-S47Jump=` og `-S47EveningTimeline` (også fra `caliche-nature-review.py`/`graphics-review.py`).
- **D2:** Fjern `S47Evening*`, `S47EveningPack*`, `S47EveningPackTest`, `S47EveningVisual*`, `S47Takeaway*`, gi `FS47OfficePapers` rent Freeform-eierskap (11 dokumenter), fold døde `M->Evening && M->Evening->Enabled()`-vakter.
- **D3:** Fjern prolog-metoder og `bEveningTimeline` fra `AS47Story` (`S47Story.cpp/.h` + ~24 filer) og rydd `S47SelfSession`, mens Freeform-verten (`BeginFreeform`, `ApplyFeederPower`, klokke, notater, `SaveRoutine`) beholdes.
- **D4:** Slett døde moduler uten kallere (`S47Panels2.*`, døde paneler i `S47Panels.*`, `S47CosmicPreviewCommandlet.*`, `S47IsolatedRoute.cpp`, ubrukt `S47EventScript::SceneKnown`, ubrukte `#include`).

### D. Fase E — Trygg oppdeling av gjenstående store filer (> ~3 500 linjer)
- Splitt eventuelle gjenværende store filer (`S47MidnightStation.cpp`, `S47Happenings.cpp`, `S47Freeform.cpp`, `S47Flow.cpp`, `S47Web.cpp` osv.) etter rene ansvarsområder uten atferdsendring.

---

## 4. Gjennomføringslogg (bolke for bolke)

- **Fase B1 (`6a4b17834`):** Lukket dobbeltspawning i `S47TownRemodel.cpp`, `S47CalicheAccess.cpp`, `S47Flow.cpp` på `Caliche_E` (`syntaxcheck.sh` PASS, bygg `58.77 s`, `798c9a36` **APPROVED**, `-S47SelfTest` **PASS `11 402` checks, `0 FAIL`**).
- **Fase B2a (`4851a9900`):** Åpnet aktive tester og prober for `S47CountyMap::IsCountyE` (`S47AnchorShotsTest.cpp`, `S47AtmosViews.cpp`, `S47FreeformTest.cpp`, `S47Office.cpp`, `S47ReliefProbe.cpp`); begrenset `PointCase` på `Caliche_E` til gyldige SARO/Fuel/Radio-lag og holdt legacy Outposts-projeksjon adskilt til B3b (`syntaxcheck.sh` PASS, bygg `39.65 s`, `a391c2e6` **APPROVED**, `-S47SelfTest` **PASS `11 402` checks, `0 FAIL`**).
- **Fase B2b:** Innført innfødt `Caliche_E`-støtte i `S47MissionAlderete` (`FCountyFarm` mot `S47County.Farm.Barn`/`House` med `OriginLocation`-cache, `BarnRoadPos`, `Circle`, `Observe`, `VantageRoad`/`LightRoad`/`KitchenRoad`/`NoteRoad`/`PrintRoad`), `S47AlbumSubjects` (`Alderete farm`), `S47Flow` (`PlaceName` + rent `Caliche_E`-sporet `-S47CountyFileTest`), `S47FirstHourTest` og `S47MissionAldereteTest` (`syntaxcheck.sh` PASS, bygg `36.85 s`, `2b938c88` **APPROVED**, `-S47SelfTest` **PASS `11 402` checks, `0 FAIL`**).
- **Fase B3a (`da88c4953`):** Pensjonerte `CalicheCounty_Main` og de 5 utgåtte rotkartene fra `DefaultGame.ini` (`+MapsToCook` beholdt kun `Caliche6B/*`), fjernet `S47CountyMap::Main`, `S47Flow`-fallbacker (`-S47SaveCompatTest`/`OpenSave`), `S47LayerReuseTest`/`S47WebReuseTest`/`S47TestBorrowedLayers` (`S47GameMode.*`, `S47WorldLayer.cpp`), og `Main`-fallbacker i `S47AtmosViews`/`S47AnchorShotsTest`/`S47ReliefProbe`/`S47Office`/`S47FreeformTest`/`S47Props`, samt slettet de 6 utgåtte testfilene (`S47FarmWorldTest.*`, `S47FarmV2RouteTest.*`, `S47MotelV2RouteTest.*`) (`syntaxcheck.sh` PASS, bygg `43.12 s`, `b7b4a9aa` **APPROVED**, `-S47SelfTest` med `-game` **PASS `11 402` checks, `0 FAIL`**, `smoke test OK`).
- **Fase B3b (`b7b9e790f`):** Pensjonerte `S47FarmWorld::Reconcile` og utgått prosedyrell gårdsspawning/dekaler/terreng/steinrydding i `S47FarmWorld.*`, `S47World.cpp`, `S47Flow.cpp`, `S47WorldSnapshot.cpp`, `S47AlbumSubjects.cpp` (beholdt rene matte-, kjøretøy- og port-hjelpere + `SelfTest`), samt fjernet utgått `Caliche_TerrainRoads`/`Caliche_Outposts` sublevel-strømming og `ApplyRoom6BedPlacement`/`DetachBaked*Duplicates` fra `S47Web.*`, `S47FieldModels.cpp` og `S47NightLights.cpp` (`syntaxcheck.sh` PASS, UHT/bygg `556/556` `771.49 s`, `c8f13f03` **APPROVED**, `-S47SelfTest` **PASS `11 402` checks, `0 FAIL`**, `caliche-shift-test.py` `rooms` **PASS** (`369 cents`) + `d330-features` **PASS** (`8/8`)).
- **Fase B3c (`5824a269c`):** Forenklet overflødige `IsCountyE()`-kartforgreninger i `S47FirstHourTest.cpp`, `S47MissionAldereteTest.cpp`, `S47FreeformTest.cpp`, `S47World.cpp` og `S47ExteriorLighting.cpp` (fjernet død `!bCountyE` `TownNightGlows`/`TownBeacons`-kode) + fjernet 3 ubrukte `#include`-linjer i `S47Web.cpp`, samtidig som Editor/PIE- og `SelfTest`-kontrakter ble bevart (`syntaxcheck.sh` PASS, bygg `53.32 s`, `92e9f097` **APPROVED**, `-S47SelfTest` **PASS `11 402` checks, `0 FAIL`**, visuell `caliche-pilot`-sjekk **PARTIAL PASS 10 PNGs** inspisert ok på `/tmp/s47-e7-b3c-shots`).
- **Fase C1a (`675349f10`):** Brent inn 41 historiske `s47.{dread,horror,bignight,felt,sneak}.*`-CVars over 27 `.cpp`-filer med uendret standardoppførsel (beholdt `s47.bignight.Contour` for `S47HappeningsDev.cpp`, samt `s47.body.*`, `s47.saro.SomeoneWasHere`, `s47.attention.FeltTiers`, `s47.signal.CircleFelt` og `s47.perf.LedgerCache` til sine bolker); oppdaterte `S47Dread30::BeatOn`/`BeatOnSlow` og `SelfTest` i `S47Dread30`/`S47DreadEcho`/`S47Happenings` (`syntaxcheck.sh` PASS, bygg `71.50 s`, `0d010eac` **APPROVED**, `-S47SmokeTest -S47Seconds=8 -S47SelfTest -S47Face=room` med `-game` **PASS `11 401` checks, `0 FAIL`**, `smoke test OK`).
- **Fase C1b (`699ec974c`):** Brent inn alle historiske `s47.{body,ufo,taken}.*`-CVars over 19 `.cpp`-filer pluss ryddet gjenstående test-/F10-referanser (`S47MarkWorldShotsTest.cpp`, `S47DevFreeform.cpp`, `S47FarmLightsDev.cpp`) med uendret standardoppførsel (`SeenScale() == 2.`, `TownMode() == 1`, `HiveWiredOn() == LureHookOn()`, N-73/N-88 rekkefølge bevart i `S47FreeformFieldEvidence.cpp`); beholdt `s47.study.OneGate`, `s47.dossier.YouFile`, `s47.field.Questions`, `s47.loop.*` og `s47.look.*` til sine bolker (`syntaxcheck.sh` PASS, bygg `38.51 s`, `cfb7213f`/`3425e97d` **APPROVED**, `-S47SmokeTest -S47Seconds=8 -S47SelfTest -S47Face=room` med `-game` **PASS `11 398` checks, `0 FAIL`**, `smoke test OK`).
- **Fase C2 (`f1969e0c7`):** Brent inn 68 historiske `s47.{photo,flash,dossier,case,ward,story,text,spine}.*`-CVars over 36 kildefiler (`.cpp`/`.h`) med uendret standardoppførsel (inkl. `s47.flash.*` standardverdier og interne test-hold `bForcedSteps`/`HoldWard` uten CVar for `S47Darkroom::StepsForTest` og `S47CasesWard::FSwitches` frem til C3); fjernet utgåtte `LetterV1`/`RulesSheetV1` og stale CVar-sperrer i `S47DriveOut`/`S47FreeformDossier`/`S47DevFreeform`, lagt inn direkte `#include "HAL/IConsoleManager.h"` i `S47HudGauges`/`S47NightLog`, samt oppdatert `SelfTest`-kontraktene (`syntaxcheck.sh` PASS, bygg `55.72 s` (`24/24`), `3ee64244` **APPROVED**, `-S47SmokeTest -S47Seconds=8 -S47SelfTest -S47Face=room` med `-game` **PASS `11 393` checks, `0 FAIL`**, `smoke test OK`).
- **Fase C3a (`087cb41f7`):** Brent inn 34 historiske `s47.{signal,field,econ}.*`-CVars over 29 kildefiler (`.cpp`/`.h`) med eksakte standardverdier (`1`/`true` unntatt `s47.econ.ControlCloseWork` = `0`/`false`, mens `BEHOLDES`-bryterne `s47.econ.FirstSheet40` og `s47.econ.CaseTestsUnpaid` er bevart urørt); beholdt `Force*` / interne ikke-CVar `FTestHold`/`FEconTestHold`-vakter for `SelfTest` (`S47Crosstalk`, `S47SignalKept`, `S47FieldOutcome`, `S47FieldQuestions`, `S47Ordinary`, `S47EconFollow`, `S47Freeform`/`S47EvidenceStanding`/`S47HUD`/`S47CasesWard`), ryddet `S47FeltShotsTest.cpp:65` og `S47ArrayWorkDev.cpp`/`S47WorldFixesDev.cpp` (`syntaxcheck.sh` PASS, bygg `623.48 s` (`410/410`), `6ec85e2f` **APPROVED**, `-S47SmokeTest -S47Seconds=8 -S47SelfTest -S47Face=room` med `-game` **PASS `11 393` checks, `0 FAIL`**, `smoke test OK`).
- **Fase C3b (`53022c5f0`):** Brent inn 46 registrerte `TAutoConsoleVariable`-brytere (`s47.scen.*`, `s47.week.*`, `s47.night.*`) og fjernet 4 `FindConsoleVariable`-oppslag over 34 `.cpp`-filer (`+101/-240` linjer) med eksakte standardverdier (`Pale()=1.`, `Eyes()=1.`, `NightBase = Clamp(InvasionLift, 1.0, 12.0)`, `FloorDipIn=4.f`, `FloorDipOut=10.f`, `FloorDipTo=1.0`, `FS47Sky::FreeNightFloor`, `ChalkSightUp=.5`); beholdt `s47.cryptid.Arc`, `s47.m1.OrbsNight`, `s47.alien.Contract`, `s47.fog.*`, `s47.look.DarkGrain.*`, `s47.near.PassFloor`, `s47.gaze.GlancePeak` og `s47.moon*` samt rene ikke-CVar testflagg i `SelfTest` (`syntaxcheck.sh` PASS, bygg `59.21 s` (`35/35`), `0a52d503` **APPROVED**, `-S47SmokeTest -S47Seconds=8 -S47SelfTest -S47Face=room` med `-game` **PASS `11 392` checks, `0 FAIL`**, `smoke test OK`).
- **Fase C3c:** Brent inn alle 39 historiske `s47.loop.*`-CVars på tvers av 15 definerende `.cpp`-filer og 11 test-/dev-kallere (`26` filer endret i `Source/`, med interne ikke-CVar `S47LoopTest`-hjelpere lagt i `Private/S47CasesWard.h` for å unngå høy-fanout Public-headere) og bevart eksakte standardverdier (`RepairSteps == 4`, `TakenRest == 2`, `FieldVisitHours == 1.5`, `Week2Lull == 0`, `1`/`true` for øvrige 35, `HoldWard[4]` for hele `S47CasesWard`, `TestWeeks` bevart i `S47FreeformJobs`); `grep` 0 kodeoppslag (`Source/`, `Config/`, `Tools/`), `syntaxcheck.sh` PASS, `03d9e7a4` **APPROVED**, re-bygg `31.49 s` (`6/6`), `-S47SmokeTest -S47Seconds=8 -S47SelfTest -S47Face=room` med `-game` **PASS `11 392` checks, `0 FAIL`**, `smoke test OK`.
