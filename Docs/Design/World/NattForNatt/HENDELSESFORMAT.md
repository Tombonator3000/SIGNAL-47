# Hendelsesformat og kommandovokabular

**Status** · Første skive levert på grenen `claude/event-vocab-20261204` (PLAN punkt 11). **Gjelder** · Hvordan hendelser og akter virker på ting i verden: lys på og av, flimmer, lås. **Sist kontrollert** · 4. desember 2026.

Dette er en samling, ikke en omskriving. Hver kommando går til koden som fantes fra før, uendret. Ingen spillsystem er flyttet ennå. Linjetall gjelder grenen ved levering og er i `unreal/Signal47/Source/Signal47`.

## Vokabularet

`Public/S47WorldCmd.h` og `Private/S47WorldCmd.cpp`.

Tekst: `<art>[:<id>] <verb> [varighet] [styrke] [frø]`, for eksempel `room:control off`, `flashlight flicker 2.5 0.7`, `lamp:farm_yard flicker 2.5`.

| Verb | Alias | Betydning |
|---|---|---|
| on | show, lit, paa, på | på, synlig, stødig igjen |
| off | hide, dark, out, av | av, skjult, mørkt |
| flicker | flimre | flimrer med styrke |
| lock | laas, lås | låst |
| unlock | | låst opp |
| pulse | wave | går ut og kommer tilbake av seg selv, eller ett tegn som varer en stund |

Ruter (mål og verb som virker), alle til eksisterende kode:

| Mål | Verb | Går til |
|---|---|---|
| `flashlight` | flicker, on | `FS47Flashlight::Flicker` (`Private/S47Flashlight.cpp:234`), styrke per kilde; on er Flicker(0) |
| `town[:lamps]` | pulse | `FS47Town::LampWave` (`Public/S47Town.h:24`), Caliches gatelys går ut ett og ett og kommer tilbake |
| `node:<nøkkel>` | on, off | `AS47Web::SetVisible` (`Public/S47Web.h:224`) |
| `room:<rom>` | on, off | `FS47RoomLights::SetDark` (`Private/S47RoomLights.cpp:81`), et SARO rom mørkt et øyeblikk, ingenting lagres |
| `door:<dør>` | lock, unlock | `S47SaroLocks::SetLocked` (`Private/S47SaroLocks.cpp:349`), bare låsens tilstand, ny liten tilgang ved siden av `LoadState`. Aldri i en ferdig utgave, og bare i en utviklerkjøring når F10 låser utviklerlinjene |
| `gear` | pulse | `FS47Omen::Post` (`Private/S47Omen.cpp:242`) ved spilleren |

`S47WorldCmd::Apply` er den ene ruteren. Hver kommando gir én logglinje `S47: cmd <mål> <verb> ... (from <kilde>): <resultat>`. Ukjent mål, mål som ikke er her og verb målet ikke tar, gir én linje og ingen virkning. Frø følger med, men ingen rute trekker ennå. Et flimmer fra en kommando slutter av seg selv etter varigheten (1,5 s når den er 0), per kilde, og manusløperens Stop avslutter alle kilder som begynner med `event:`. Konsollen `s47.cmd room:control off` virker bare i en utviklerkjøring, med samme sperre som F10.

## Hva som er flyttet

Bare hendelsesmanusenes takter som svarer én til én (`Private/S47EventScript.cpp`):

* `light` med kind `town` er nå `town:lamps pulse` (linje 723 til 729).
* `light` med kind `lamp` er nå `flashlight flicker <secs> <strength>` (linje 730 til 737). Manuset holder tiden selv som før (`LampLeft`), og slutten er `flashlight on` (hjelperen `Steady`, linje 67).
* `show` og `hide` er nå `node:<nøkkel> on` og `off` (linje 777 og utover). `prop` er som før.
* Ny takt `cmd` med feltet `cmd`: én kommando med ord fylt inn (linje 877). Lint avviser en kommando som ikke kan leses og varsler om en art ingen ruter.

De gamle taktnavnene er beholdt. Loggen fra takten er den samme som før, og i tillegg kommer `S47: cmd`. Ingen oppførsel er endret, derfor ingen cvar.

## Kartet: hvor verden blir slått på, av, flimret og låst i dag

Lys

* Lampeløftet (glorie, luftlys, tier): `Private/S47LampLift.cpp:542` (`Step`). Ren utseende, ingen av og på fra hendelser.
* Gårdslysene (låvepære, gårdslampe, huset på tidsur): `Private/S47FarmLights.cpp:326` (`Update`), flimmer fra `FS47Omen` via `Flicker` (linje 276). Ingen direkte kommando ennå, derfor går `lamp:farm_yard` til ingen rute.
* Gårdens nattlamper: `Private/S47FarmNight.cpp:260` (`SetOn`).
* SARO lys, flimmer: `Private/S47SaroLight.cpp:252` (`FlickerAt`), lysrørene: `Public/S47TubeFlicker.h:56` (`BreakLevel`).
* Romlysene på SARO: `Private/S47RoomLights.cpp:81` (`SetDark`), linje 103 (`SetQuietly`), hendelseslys: `Private/S47FreeformDirector.cpp:1335` (`SetEventLight`).
* Lysene svikter (FELT-0212, `s47.dread.LightsFail`): `Private/S47NightOperator.cpp:727` og 789 (`SetDark` på og av rom for rom).
* Lommelykten: `Private/S47Flashlight.cpp:234` (`Flicker`), linje 226 (`Toggle`), `FlickerOut` i `Public/S47Flashlight.h:34`.
* Utstyret svarer på tegn: `FS47Omen::Post` (`Private/S47Omen.cpp:242`), `Public/S47GearFlicker.h:27`.
* Gatelysene i Caliche: `Public/S47Town.h:24` (`LampWave`).
* Det rare lyset: `Private/S47StrangeLight.cpp:110` (`Flicker` med frø).
* Linjelysene: `Private/S47LineLights.cpp:182` (`TurnOff`).

Dører og låser

* SARO låsene: `Private/S47SaroLocks.cpp:97` (`Toggle`, spillerens nøkkel og vrider), 330 (`RefuseHandle`), 341 (`LoopReleases`), 349 (`SetLocked`, ny).
* Dørløkka og besøket ved døra: `Private/S47DoorLoop.cpp:62`, `Private/S47DoorVisit.cpp:62`.
* Bensinstasjonens portdør: `Private/S47GasBayDoor.cpp:122` (`LockNow`).
* Gårdens skurdør (låst, brutt, åpen): `Private/S47FarmShedDoor.cpp:58`.

Apparater

* Kontorets TV: `Private/S47OfficeTv.cpp:188` (`Switch`). Motellets TV: `Private/S47MotelTv.cpp`.
* Radioen: `Public/S47Radio.h:80` (`Listen`). Tallstasjonen: `Private/S47NumbersStation.cpp:31`.
* Bilens lys: `Public/S47Truck.h:108` (`SetHeadlights`), kalt fra `Private/S47Away.cpp:208`, `Private/S47ExposedPlay.cpp:243`, `Private/S47AtmosViews.cpp:620`.
* Strømbrudd på SARO: `FS47FreeformSession::SetPowerFault` (`Public/S47Freeform.h:1610`).

Manussystemene

* Hendelsesmanus (`S47EventScript`): taktene står i `Public/S47EventScript.h` og `Private/S47EventScript.cpp:44`. Lys og ting: `light` (723), `tv` (740), `show`, `hide`, `prop` (777), `tube` (845), `cmd` (877).
* Regimodus og scenarioredigereren (`S47Script`, `S47ScriptPlayer`): handlingene er figure, sky, sound, dish, fault, line, toast, note, evidence, look, wait, shot (`Private/S47Script.cpp:9`). Ingen av dem svarer én til én. `fault power` kutter strøm (`Private/S47ScriptPlayer.cpp:789`) og `fault omen` er et tegn; de er spillsystemer og står til neste skive.

## Neste skiver

1. Gi gårdslampene, bilens lys, TV-ene og radioen egne ruter, så `lamp:farm_yard flicker` virker.
2. La regimodusens `fault` bruke `gear pulse` og en ny `power:saro off`.
3. La FELT-0212 og andre redselsslag sende kommandoer i stedet for å kalle `SetDark` direkte, bak `s47.event.OneVocab`.
4. Flytt denne filen til `Docs/Design/World/NattForNatt/HENDELSESFORMAT.md` (stien fantes ikke i den spredte arbeidskopien).
