# Story-ut: kart over prologen, Anomaly og Evening-kjernen

**Status:** Under arbeid · **Gjelder:** kildekoden på `claude/gate-freeform-20261124` (fra `claude/freeform-20261112` 25ea660cd) · **Sist kontrollert:** 24. nov 2026 (lest kode, ikke kjørt)

Tom 24. nov («ja flytt og fjern», [DECISIONS](../DECISIONS.md)): selvtesten flyttes til Freeform, deretter fjernes prologen, Anomaly og Evening-kjernen.

## Trinn 1: porten (gjort, 8bce3bf88)

- Før: portens selvsjekk (`-S47SmokeTest -S47Seconds=8 -S47SelfTest -S47Face=room`, `-UserDir` under /tmp) gikk i `US47Flow::Boot` (S47Flow.cpp) til testgrenen `HasTestFlag() && !bTitle` og `M->Story->Start()` med `FS47Anomaly::Begin` og `FS47AnomalyWorld::Begin`.
- Nå: `US47Flow::SelfCheckOnFreeform` (`-S47Freeform`, eller `-S47SelfTest` og `-S47SmokeTest` uten `-S47Title`) sender den til Freeform-starten (`StartGame`, `bDev`, `bFreeform`). Den starter et utviklerspill som aldri lagres.
- Øktlinja i `AS47HUD::FinishSmokeTest` bruker samme regel. Hvis spillet likevel kom opp som Story, skriver den `S47: self check session FAIL`, og porten stopper.
- Alle selvtester kjører i `AS47HUD::Start` før `Boot`. Tallet blir 7935 (d198) + 4 = 7939 hvis ingenting annet endres.
- `rx`, `evidence` og `regress` har `-S47FreeformTest` eller `-S47Freeform` og /tmp-profil. De gikk allerede til Freeform. Leveringens kandidatprøve (`-S47Title -S47SelfTest -S47SmokeTest`) blir på tittelen som før.

## Hva som fortsatt starter prologen

`HasTestFlag() && !bTitle` uten Freeform-flagg: alle andre `-S47…`-kjøringer uten `-S47Freeform` eller /tmp-profil. Eksempler er `Scripts/screenshots.sh` og `Scripts/test-tv.sh` når de ikke får `-S47Freeform`, og `-S47Jump=`, `-S47Evening`, `-S47Evening=` og `-S47EveningRoute=`. `graphics-review.py` og `caliche-nature-review.py` bruker `-S47Freeform -S47Relaunched`. Deres `-S47EveningTimeline` leses bare under `-S47Jump`, altså aldri der.

## Filer

| Del | Filer | Linjer |
|---|---|---|
| Anomaly-piloten | S47Anomaly.cpp/.h | 717 + 76 |
| Anomaly-verden og -frykt | S47AnomalyWorld.cpp/.h, S47AnomalyDread.cpp/.h (bare brukt av AnomalyWorld) | 407 + 59, 238 + 51 |
| Evening-kjernen | S47Evening.cpp/.h | 840 + 116 |
| Kveldspakken | S47EveningPack.cpp/.h, S47EveningPackTest.cpp | 457 + 104, 171 |
| Kveldsbildet | S47EveningVisual.cpp/.h (ankomstfeltet ved SARO brukes av S47World og S47Truck) | 411 + 72 |
| Story-verten | S47Story.cpp/.h: prologdelene `Start`, `Jump`, `ResetAll`, `BeginEveningShift`, `Event`/`Ring`/`Answer`/`Alarm` osv. Verten selv (klokka, `BeginFreeform`, `Label`/`Use`, rutinen) brukes av Freeform og blir | 1288 + 236 |

## Kallere (filer utenfor delene selv; antall treff)

- **FS47Anomaly:** S47Flow (9), S47HUD (7), S47Story (3), S47Night (2), S47PhotoLab (2), S47Main.cpp/.h.
- **FS47AnomalyWorld:** S47Flow (8), S47HUD (6), S47Night (5), S47Main (4), S47Main.h.
- **FS47Evening:** S47Flow (15), S47SubstationFollowup (12), S47HUD (10), S47TownLayer (8), S47Main (7), S47Office (7), S47Substation (6), S47World (5), S47Freeform.cpp (4; delvis falske treff: Freeforms egen lokale `Evening`), S47Waitress (3), S47SkyVisitors (3), S47Takeaway (3), S47OfficePapers.h (3), SS47Widgets (2), S47WorldLife (2), S47Night (2), S47SaroRooms, S47Drive, S47Lived, S47Main.h. Mange av dem er `if (M->Evening && M->Evening->Enabled())`-vakter som blir døde når kjernen er borte.
- **FS47EveningPack:** S47Takeaway.cpp/.h, S47OfficePapers.cpp/.h, S47EventScript.cpp.
- **FS47EveningVisual:** S47World (8), S47Truck (3).
- **`bEveningTimeline`:** rundt 40 filer leser flagget, og i Freeform er det alltid false (StartGame: `!bFreeform && …`). Hver lesning blir en konstant.

## Skiveplan (hver skive: synw rc=0 på alle berørte .cpp, så en port)

1. **Alle testkjøringer til Freeform.** La `HasTestFlag() && !bTitle` uten Story-flagg starte Freeforms utviklerspill når profilen er under /tmp eller `-S47Relaunched` er gitt. Uten det skal kjøringen nekte med en tydelig linje. Ta ut grenene for `-S47Jump`, `-S47Evening` og `-S47EveningRoute`. Rett `screenshots.sh` og `test-tv.sh`. Dette er siste kaller av `AS47Story::Start` og `Jump`. *Må kjøres i motoren:* se at verktøyene som brukte prologen fortsatt gir bilder.
2. **Anomaly ut.** Slett `FS47Anomaly`, `FS47AnomalyWorld` og `FS47AnomalyDread`, kallene i Flow, HUD, Night, PhotoLab og Main, og de to selvtestene i HUD. Ta også ut `bAnomalyBegun` og `bAnomalyBusy` i øktlinja. Gamle lagringer: Anomaly-feltet er allerede fjernet fra lagringene (STORY-OUT 14–21). Kontroller at `Restore` tåler et ukjent felt. Selvtesttallet synker med Anomaly-sjekkene; mål det før og etter.
3. **Evening-kjernen ut.** `FS47Evening` med vaktene i rundt 20 filer: erstatt med `false` og fjern døde grener fil for fil. `FS47EveningPack` og `FS47Takeaway` ut hvis kontorpapirene ikke trenger dem (`FS47OfficePapers` fikk en Freeform-eier i skive 5; kontroller dette). Flytt ankomstfeltet fra `FS47EveningVisual` til S47World før fila slettes. Personbilens plasser og lagring i `FS47Evening::SelfTest` går ut; jevn parkering er også dekket av `S47Drive::SelfTest`.
4. **Prologen i Story-verten ut.** `Start`, `Jump`, `BeginEveningShift`, prologens hendelseskjede og `TimelineSelfTest`. Gjør `bEveningTimeline` til en konstant og fjern den. Verten beholdes for Freeform.
5. **Rydd porten.** Ta ut `S47SelfSession`-grenen for prologen (ikke spurt om Freeform) når ingen kjøring kan komme dit.

Ingen del er slettet i denne runden: hver del har fortsatt kallere etter trinn 1.
