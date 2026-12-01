# Story-ut: kart over prologen, Anomaly og Evening-kjernen

**Status:** Under arbeid · **Gjelder:** kildekoden på `claude/story-out-26-20261125` (fra 0e8243f22, 0.9.210), STORY-OUT 28 på `claude/storyout-20261201` (fra da18f5cd8), STORY-OUT 29 på `claude/storyout2-20261201` (fra b3c1dc9b2) · **Sist kontrollert:** 2. des 2026 (lest kode og syntakskompilert, ikke bygget eller kjørt)

Tom 24. nov («ja flytt og fjern», [DECISIONS](../DECISIONS.md)): selvtesten flyttes til Freeform, deretter fjernes prologen, Anomaly og Evening-kjernen.

## Trinn 1: porten (gjort, 8bce3bf88)

- Før: portens selvsjekk (`-S47SmokeTest -S47Seconds=8 -S47SelfTest -S47Face=room`, `-UserDir` under /tmp) gikk i `US47Flow::Boot` (S47Flow.cpp) til testgrenen `HasTestFlag() && !bTitle` og `M->Story->Start()` med `FS47Anomaly::Begin` og `FS47AnomalyWorld::Begin`.
- Nå: `US47Flow::SelfCheckOnFreeform` (`-S47Freeform`, eller `-S47SelfTest` og `-S47SmokeTest` uten `-S47Title`) sender den til Freeform-starten (`StartGame`, `bDev`, `bFreeform`). Den starter et utviklerspill som aldri lagres.
- Øktlinja i `AS47HUD::FinishSmokeTest` bruker samme regel. Hvis spillet likevel kom opp som Story, skriver den `S47: self check session FAIL`, og porten stopper.
- Alle selvtester kjører i `AS47HUD::Start` før `Boot`. Tallet blir 7935 (d198) + 4 = 7939 hvis ingenting annet endres.
- `rx`, `evidence` og `regress` har `-S47FreeformTest` eller `-S47Freeform` og /tmp-profil. De gikk allerede til Freeform. Leveringens kandidatprøve (`-S47Title -S47SelfTest -S47SmokeTest`) blir på tittelen som før.

## Hva som fortsatt starter prologen

`HasTestFlag() && !bTitle` uten Freeform-flagg: alle andre `-S47…`-kjøringer uten `-S47Freeform` eller /tmp-profil. Eksempler er `Scripts/screenshots.sh` og `Scripts/test-tv.sh` når de ikke får `-S47Freeform`, og `-S47Jump=`. (`-S47Evening`, `-S47Evening=` og `-S47EveningRoute=` startet kveldsverten direkte; startgrenen er ute i STORY-OUT 29, så de spiller prologen som alle andre testflagg.) `graphics-review.py` og `caliche-nature-review.py` bruker `-S47Freeform -S47Relaunched`. Deres `-S47EveningTimeline` leses bare under `-S47Jump`, altså aldri der.

## Filer

| Del | Filer | Linjer |
|---|---|---|
| ~~Anomaly-piloten~~ | ~~S47Anomaly.cpp/.h~~ (slettet, STORY-OUT 26) | ~~717 + 76~~ |
| ~~Anomaly-verden og -frykt~~ | ~~S47AnomalyWorld.cpp/.h, S47AnomalyDread.cpp/.h~~ (slettet, STORY-OUT 26) | ~~407 + 59, 238 + 51~~ |
| Evening-kjernen | S47Evening.cpp/.h | 601 + 98 (STORY-OUT 29) |
| Kveldspakken | S47EveningPack.cpp/.h, S47EveningPackTest.cpp | 457 + 104, 171 |
| Kveldsbildet | S47EveningVisual.cpp/.h (ankomstfeltet og personbilens mål står i `S47ArrivalArea.h` siden STORY-OUT 27; kveldsbildet videresender dit) | 403 + 71 |
| Story-verten | S47Story.cpp/.h: prologdelene `Start`, `Jump`, `ResetAll`, `BeginEveningShift`, `Event`/`Ring`/`Answer`/`Alarm` osv. Verten selv (klokka, `BeginFreeform`, `Label`/`Use`, rutinen) brukes av Freeform og blir | 1288 + 236 |

## Kallere (filer utenfor delene selv; antall treff)

- **FS47Anomaly, FS47AnomalyWorld:** ingen (STORY-OUT 26).
- **FS47Evening:** S47Flow (15), S47SubstationFollowup (12), S47HUD (10), S47TownLayer (8), S47Main (7), S47Office (7), S47Substation (6), S47World (5), S47Freeform.cpp (4; delvis falske treff: Freeforms egen lokale `Evening`), S47Waitress (3), S47SkyVisitors (3), S47Takeaway (3), S47OfficePapers.h (3), SS47Widgets (2), S47WorldLife (2), S47Night (2), S47SaroRooms, S47Drive, S47Lived, S47Main.h. Mange av dem er `if (M->Evening && M->Evening->Enabled())`-vakter som blir døde når kjernen er borte.
- **FS47EveningPack:** S47Takeaway.cpp/.h, S47OfficePapers.cpp/.h, S47EventScript.cpp.
- **FS47EveningVisual:** bare S47Evening (STORY-OUT 27: S47World og S47Truck leser `S47ArrivalArea`).
- **`bEveningTimeline`:** rundt 40 filer leser flagget, og i Freeform er det alltid false (StartGame: `!bFreeform && …`). Hver lesning blir en konstant.

## Skiveplan (hver skive: synw rc=0 på alle berørte .cpp, så en port)

1. **Alle testkjøringer til Freeform.** La `HasTestFlag() && !bTitle` uten Story-flagg starte Freeforms utviklerspill når profilen er under /tmp eller `-S47Relaunched` er gitt. Uten det skal kjøringen nekte med en tydelig linje. Ta ut grenene for `-S47Jump`, `-S47Evening` og `-S47EveningRoute`. Rett `screenshots.sh` og `test-tv.sh`. Dette er siste kaller av `AS47Story::Start` og `Jump`. *Må kjøres i motoren:* se at verktøyene som brukte prologen fortsatt gir bilder.
2. ~~**Anomaly ut.**~~ Gjort i STORY-OUT 26 (8696bd8c5): de seks filene, de to selvtestene, kallene i Flow, HUD, Night, PhotoLab, Main, Story-verten og Evening, `bAnomalyBegun`/`bAnomalyBusy` i øktlinja, og Towns pilotkall (`SetPilotCutout`, `ReleasePilotCutout`, `PilotCutoutAt`, `CutoutObject`, `bAnomalyCutoutOwned`, `bAnomalyBaseline`). En gammel Story-lagrings «anomaly»-felt bæres videre urørt (Carry); Freeform dropper det som før. `Content/Anomaly/ReferenceWindow.jpg` leses ikke av kode lenger, men står. Selvtesttallet synker med pilotens to selvtester og én øktsjekk; mål det i neste port.
3a. ~~**Strømmen til SARO i Story: nattsekvensen (rute 2) med strømbruddet på Caliche-fødeledningen.**~~ Gjort i STORY-OUT 28: `FS47Evening::SignalOutage`, `AnswerFeederCall`, `NightStep`, `NightSequence`, `FeederOutage`, `FeederFaultVisible`, `FeederCallAnswered`, `DriveTimeSkipped` og de fem flaggene; `AS47Story::NightSequence`, `FeederOutage`, `FeederFaultVisible`, `AdvanceClockTo` og grenene deres (Story, Flow, Substation, SubstationArc, FreeformAudioDesk). Bare Story nådde dem: `NightSequence()` krevde `Enabled()`, og kveldsverten startes bare av Story (Flow `-S47Evening` og Story-lagring; motell-prøven starter den forbi åpningen, altså uten rute 2). Et Story-spill tar nå tjenesteruta (rute 1). `AS47Story::ApplyFeederPower` og `FeederPowerHeld` blir: Freeforms egen strøm bruker dem (`FS47FreeformSession::Step` og `Stop`, INVASION). Lagring: `serviceRouteVersion` 2 leses som rute 1; `feederFailed`, `feederRestored`, `feederCallAnswered` og `serviceDriveSkipped` og nattsekvensens restfelt i `routine` leses ikke lenger (bare Story-lagringer har dem). `S47Timeline::FeederDrive` og `EveningFiled` står ubrukt.
3b. ~~**Evening-kjernen, første del: teststarten, etterforskningsmodusen og T01-tjenesteruta.**~~ Gjort i STORY-OUT 29: Flows `-S47Evening`/`-S47Evening=`/`-S47EveningRoute=`-gren med `FS47Evening::BootstrapTest`, `TestMode` og rutevakten (`CaseId=0`), og `US47World::BeginCommute`s `-S47EveningRoute=`-autopilot; `BeginInvestigation` og `bInvestigationOnly` (bare de fjernede kapitlene startet modusen, ecb7e2036/bca0b218e); T01-ruta: `ServicePending`, `ServiceObjective`, `ServiceTasks`, `ValidateServiceRestore`, `AtShiftFolder`, `FiledRoutineObjective`, `bServiceRoute`, `bServiceFiled`, arkiveringen i `Use` og målet i `Step`, med kallerne i Story (`Tasks`, `StagePassed`s vakt), World (lastebilens «Caliche Junction inspection») og SkyVisitors (andre tidlige passering under T01-turen). Alle krevde `bEnabled` (bare Story) eller flagg ingen skript, Tools-mappe eller `checks.json` gir. Et Story-spill tar nå den gamle ruta (målingen uten inspeksjonskort). Lagring: `investigationOnly`, `serviceRouteVersion` og `serviceFiled` leses ikke lenger (logges for `investigationOnly`) og skrives ikke. Blir: `ValidateInvestigationRestore` (kjører for alle Story-kvelder), `CommitWorldScene` (Office), `PersonalCarPosition`/`Heading` (World::RestoreTransport i alle økter), `PhysicalSpeech` (ingen kallere, men `Tools/metahuman/integrate.py` legger den inn igjen), `FS47SkyVisitorState::OfferEarlyPass` (selvtest og lagret felt). Motellprøven (`-S47MotelTv=programme-opening`) bruker `Begin(nullptr,true)`, `Save` og `Begin(Arrival)` uten tjenesterute og er uendret.
3. **Evening-kjernen ut.** `FS47Evening` med vaktene i rundt 20 filer: erstatt med `false` og fjern døde grener fil for fil. `FS47EveningPack` og `FS47Takeaway` ut hvis kontorpapirene ikke trenger dem (`FS47OfficePapers` fikk en Freeform-eier i skive 5; kontroller dette). Ankomstfeltet er flyttet ut av `FS47EveningVisual` (STORY-OUT 27, 133b9d830: `S47ArrivalArea.h`, samme verdier; World og Truck inkluderer ikke kveldsbildet lenger). Personbilens plasser og lagring i `FS47Evening::SelfTest` går ut; jevn parkering er også dekket av `S47Drive::SelfTest`.
4. **Prologen i Story-verten ut.** `Start`, `Jump`, `BeginEveningShift`, prologens hendelseskjede og `TimelineSelfTest`. Gjør `bEveningTimeline` til en konstant og fjern den. Verten beholdes for Freeform.
5. **Rydd porten.** Ta ut `S47SelfSession`-grenen for prologen (ikke spurt om Freeform) når ingen kjøring kan komme dit.

Anomaly-delene er slettet (STORY-OUT 26). Prologen og Evening-kjernen har fortsatt kallere.

**Før skive 1 (25. nov):** disse kjører spillet med `-S47…`-flagg uten /tmp-profil og uten `-S47Freeform`, og spiller derfor prologen i dag. Med skive 1 som planlagt blir de nektet (eller Freeform), så de må rettes og prøves i motoren samtidig: `Tools/cows/install.py` (`-S47SelfTest` alene, `-S47Pasture=still`, `-S47Pasture=missing`, `-S47Ninth`) og `Tools/webaudio-compare/compare.py` (`-S47SmokeTest -S47AudioCompare=`). Ingen skript i `unreal/Signal47/Scripts` eller `Tools` gir `-S47Jump=`, `-S47Evening` eller `-S47EveningRoute=` lenger (søk 25. nov).
