# mergegate

### Frivillig oppstart i et testvindu

Fra repoet kan du kjøre `bash Tools/mergegate/play.sh` med de vanlige spillargumentene. Skriptet bruker standardinstallasjonen, deler startlås med q.py og venter på synlige editor-, shader- og Blender-prosesser. En ekstra start eller aktiv DELIVERING gir avslutningskode 75. Direkte oppstart fra andre programmer og eksisterende snarveier er uendret.

Låsen dekker ikke en jobb som venter på å starte en ny underprosess etter at q.py har sluppet låsen. q.py kan gå uten lås etter tre timers venting. Unngå derfor oppstart under leveranser og hele serier med reserverte motorjobber. Se også unreal/OPPGAVER.md.

### Integrasjon

Flettemanus: hver oppgave har egen gren og eget budsjett; grenen flettes bare hvis prøvene består.

    python3 Tools/mergegate/gate.py budget start <oppgave> --hours 3 --rounds 4
    python3 Tools/mergegate/gate.py merge claude/<gren> --dry
    python3 Tools/mergegate/gate.py merge claude/<gren> [-q|--quick] [--into claude/freeform-20261112] [--extra "navn:args:pass-regex"] [--budget-min N] [--push]
    python3 Tools/mergegate/gate.py budget tick|status [<oppgave>]

`merge` kjører i hovedkopien (`--repo`, standard ~/SIGNAL-47). Den nekter hvis hovedkopien er skitten eller ikke står på `--into`, hvis budsjettet er brukt, eller hvis den nyeste leveransemappa (høyeste d<N, uten "failed") har freeze.json uten installed.json og enten en leveranse kjører eller freeze er yngre enn 6 timer. Deretter kjører den `git merge --no-ff`, bygg og prøver via `q.py`. Med `-q`/`--quick` kjøres bare `syntax`, `build` og `self` (rask gate for daglig iterering); uten `-q` kjøres full gate (`self`, `rx`, `evidence`, `regress`). Reglene ligger i `checks.json`. Ved FAIL: `reset --hard` til forrige HEAD, men bare hvis HEAD fortsatt er flettecommiten. Ved PASS beholdes fletten (ingen push uten `--push`).

Rapport: `~/scratch-bm/mergegate/<dato>-<gren>/report.md` og `report.json`, logger i `logs/`. Budsjett: `~/scratch-bm/mergegate/budgets.json`. Penger og tokens måles ikke; `estimated_cost` fylles av hovedøkten. Hver `merge` teller som en runde. OPPGAVER føres av hovedøkten.

Tester: `cd Tools/mergegate && python3 -m unittest test_gate`.

## Leveringskjede og vakt (17. november 2026)

Skriptene i `chain/` kjører én hel levering og sier fra når noe stopper. De brukes fra `~/scratch-bm/mergegate/` (kopier dem dit); her ligger de for at de ikke skal gå tapt.

| Skript | Hva det gjør |
|---|---|
| `start-chain.sh [-q] [-j] N gren…` | Prøvekjører, og starter så leveringen `dN` som brukerenheten `s47-dN-chain`. `-q` er rask vei (bygg og selvtest), `-j` kjører normalreisen etterpå. |
| `chain.sh` | Fletter grenene, kjører gaten, peker `delivery.py` på riktig bygg og riktig bygg å rulle tilbake til, setter versjonen, pakker, prøver kandidaten og installerer. Regner ut byggnumrene selv. Hver stopp skrives i `ALERT`. Feiler kandidatprøven etter bestått gate, prøves den én gang til, og de feilende kontrollene føres i `flaky.log`. |
| `gate-quick.py` | Gaten med den raske planen: bare `build` og `self`. Laster denne mappas `gate.py` og korter ned rekkefølgen, så det finnes én gate. |
| `watch.sh [minutter]` | Returnerer i det noe i køen endrer seg (en enhet stopper, en RESULT- eller ALERT-linje, en fase i reisen), eller etter 40 minutter uten endring. Startes i bakgrunnen etter hver start, og på nytt hver gang den returnerer. |
| `status.sh` | Hele køen på ett blikk: installert bygg, enheter, gatens trinn, siste levering, reisen, ALERT. |

Rask vei om dagen (Tom 17. november): `start-chain.sh -q …`. Mottakerprøven, bevisprøven, regresjonen og normalreisen kjøres én gang om kvelden på dagens siste bygg, med full gate (`start-chain.sh -j …` uten `-q`). Leveringer på rask vei føres i `heavy-owed.log` til de tunge prøvene er kjørt.


## Pakkeinnhold og symboler (20. november 2026)

`package_check.py log <smoke.log>` teller unike `SkipPackage: /Game/` fra den pakkede røykkjøringen og feiler over `skippackage_baseline.txt` (121 navn, d157; listen skal bare krympe; `--write-baseline` lager den på nytt). `package_check.py static` advarer for `/Game/...`-stier i C++ som ikke dekkes av `DirectoriesToAlwaysCook`. Testene: `python3 -m unittest test_package_check`. `delivery.py` (utenfor Git) kobles til med `chain/delivery-package-check.patch`, som også kopierer `Signal47.debug`/`.sym` til installasjonen (og fjerner gamle hvis bygget ikke har dem).

## Syntakssjekk før bygget (1. des 2026)

`syntaxcheck.sh <arbeidskopi> [base]` kjører `clang -fsyntax-only` med byggets egne flagg (-Werror, -Wshadow) på .cpp-filene grenen har endret, også ucommittede. Tar ca. 10 s. Gaten kjører den etter flettingen og før bygget (`--no-syntax` hopper over). Agenter kjører den før de leverer. Den fant `-Wshadow`-feilen som kostet et 6-minutters bygg 1. des.

### Lint i samme kompilatorkjøring

Clang sjekker uttømmende enum-switcher med `-Wswitch` og `-Wswitch-enum`. Varsler på endrede linjer stopper gaten. Headerfiler sjekkes gjennom oversettelsesenhetene syntakksjekken faktisk kompilerer. Sjekken bruker Unreal-verktøykjeden lokalt. Gaten viser `SKIP` når kompileringsgrunnlaget mangler. [Koderegelen](../../unreal/AGENTS.md#enkelhet-typer-og-lint).
