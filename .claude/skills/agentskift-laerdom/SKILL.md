---
name: agentskift-laerdom
description: Lærdom fra lange agentskift med flettemanus, Unreal-bygg og spillprøver (SIGNAL / 47, november 2026). Bruk før og under et skift med mange agenter og grener, når en flettegruppe feiler, når en prøve henger eller er ustabil, før import/levering, og når noe forsvinner. Triggers: flettekø, mergegate, batch, revert, prøve henger, flaky test, import, levering, lydfiler borte, nattskift.
---

# Lærdom fra agentskift

Hver regel kommer fra en faktisk feil. Les «Før skiftet» og «Flettekøen» først; resten når situasjonen oppstår. Legg til nye punkter nederst med dato når noe går galt igjen.

## Før skiftet

- Start alle agenter med arbeidsmappen inne i repoet. Worktree-opprettelse feiler ellers («not in a git repository»). Har du `cd`-et ut, gå tilbake først.
- Høyst fire arbeidskopier totalt (hovedkopi + tre). Fire parallelle agenter med worktree er fem kopier og spiser 20 GB; vent heller.
- Sperre mot hvile med sluttid; forleng den hvis skiftet varer lenger enn planlagt.
- Når brukeren spiller: ingen motorjobber. Agenter skriver kode og syntakssjekker. Prøver som bruker musepeker, fokus eller vindu feiler når brukeren bruker PC-en samtidig (fokustap åpner pause, OS-pekeren tar hover fra en knapp).

## Flettekøen

- **Commit aldri i hovedkopien mens flettemanuset tester.** Manuset tilbakestiller bare hvis HEAD fortsatt er flettecommiten. En commit oppå en feilende gruppe gjør at gruppen blir liggende, og alle senere grupper arver feilen (16. nov: fire grupper feilet på samme test).
- Grupper på 4–5 grener; stopp ved første feil; les FAIL-linjene før du kjører igjen. Én feilende selvtest i arbeidsgrenen gjør hver gruppe rød.
- **Reverter du en flettecommit, må du «reverte revertet» før grenene kan flettes igjen** (ellers ser git dem som flettet). Lag en egen gren med `git revert <revert-sha>` og flett den først. Rekkefølgen betyr noe: gjeninnfør det grenene bygger på før grenene selv, ellers får du falske konflikter.
- Grener som bygger på hverandre (meny → INVASION) kan ikke flettes før grunnlaget er inne. Planlegg rekkefølgen etter avhengigheter, ikke etter når agentene ble ferdige.
- **Rediger aldri et køskript som kjører** (bash leser fila mens den går). Skriv et nytt som venter på det gamle med `while kill -0 PID`.
- Vent på PID eller fil, aldri med `pgrep -f "<tekst>"` (treffer seg selv). For spillet: `pidof <binær>`.
- Et køskript som avsluttes, stopper ikke barneprosessen (gate/editor). Sjekk og vent på den.
- Integrasjonsgren uten full arbeidskopi: `git merge-tree --write-tree A B` + `git commit-tree` + `git branch -f`. Raskere og sparer disk.
- En ny tilleggsprøve i manuset må ha egen tidsgrense og skrive PASS/FAIL. En prøve som aldri starter (manglende flagg) henger til tidsavbrudd og tilbakestiller en ellers grønn gruppe.

## Import og levering

- **Importer etter flettingen, ikke før.** Et importskript i hovedkopien som ikke matcher den nye eksporten feiler (KeyError på ny del).
- En import eller et byggesteg som tømmer en mappe skal ha en eksplisitt beholdliste. Sjekk hva den sletter før du kjører den (15. nov: full lydimport slettet 22 genererte lydfiler, blant dem kulydene; leveringene etter manglet dem).
- Når noe mangler i en levering: sammenlign pakkenes innhold (`UnrealPak <pak> -List | grep`) mot forrige levering. Hent filer tilbake med `-Extract`; på Linux bygger UnrealPak en sti med `\` — lag en symlenke med det bokstavelige navnet `<mappe>\<pak>` ved siden av.
- Leveringsskript med faste navn (testprofiler i /tmp, d74-…) kolliderer med forrige levering. Bruk leveringens eget navn.
- En leveringstjeneste som venter på køen bør sjekke at hovedkopien er ren og at ingen gate kjører før den fryser HEAD.

## Prøver som er ustabile

- Les loggen fra en feilende og en bestått kjøring side om side før du endrer noe. Se etter lange bilder («frame over 100 ms»), lydklokkedrift og fokus/pekerhendelser.
- Spillmekanikk som pauser ved tidsavvik (båndopptaker) må prøven håndtere som en spiller (trykke PLAY), ikke tolke som slutt.
- Pekerklikk i Slate krever hover og capture når knappen slippes; hold pekeren på plass til klikket er levert.
- Når du endrer en regel (kulyd 420 → 200 m), søk etter alle selvtester som måler den gamle verdien før fletting.
- Gangsteg og annen bevegelse regnet som fart × Dt hopper ved hakk; begrens Dt. Prøver som venter på tid i stedet for tilstand blir ustabile når Dt begrenses.

## Spillprøver med brukeren

- Skriv funnene i en notatfil mens brukeren spiller; ett nummer per funn. Les spillets egen logg før du svarer på «hvorfor skjedde X».
- Alt som sender spilleren ut skal ha melding, NOW-linje og kartmerke. Når et oppdrag går videre, må gamle merker hakes av.
- Planlagte oppdrag eier sine steder; tilfeldige hendelser skal ikke velge dem mens oppdraget er aktivt.
- Utløsere som er for smale (bare to utsiktspunkter) oppleves som «ingenting skjer». Gi en tanke som peker videre etter en stund.
- Ekte vindusåpninger trengs for scener som skjer «i vinduet»; malte vinduer på en modell er ikke nok.

## Etter en feil

Skriv punktet her (kort: hva skjedde, regelen) og i prosjektets lærdomsfil. Si fra til brukeren at det var din feil når det var det, og hva som er rettet.

## Sjekk grenrefen før du starter køen på nytt (16. nov)
En agent i worktree «committet på claude/invasion-shotguns», men committen lå på worktree-grenen; jeg startet gaten på den gamle refen, stoppet den midt i og måtte nullstille en uprøvd flettecommit. Før ny kjøring: `git log -1 <gren>` skal vise agentens commit-hash; ellers `git branch -f <gren> <hash>` (etter `merge-base --is-ancestor`). Stopp aldri en gate midt i uten å sjekke HEAD etterpå.

## Ikke slett forrige byggs candidate før neste levering (16. nov)
delivery.py bruker `FIRST/candidate/Linux` som tilbakerullingskopi (ROLL) og feiler i freeze hvis den mangler. Ved plassmangel: slett eldre candidates (to bygg tilbake og eldre), Saved/StagedBuilds og ferdige agent-worktrees – aldri candidate for bygget som er installert nå. Gjenoppretting: `cp -a --reflink=always ~/Games/Signal47/Linux <dNN>/candidate/Linux` (samme innhold, ingen ekstra plass på Btrfs).

## Dagskift 18. nov: fire feil
- **Uvaktede Blender-kall:** to kunstagenter kjørte `blender --version` utenom køen og stoppet pakkingen. Alle Blender-kall går gjennom `q.py`, også korte. Under levering holder en `DELIVERING`-lås (holdt av `s47-hold-blender`) Blender unna.
- **Gate stoppet midt i:** den etterlot en uprøvd fletting i hovedkopien. Etter hver stopp: `git log -1`, og `git reset --keep <forrige HEAD>` hvis flettingen ikke er prøvd.
- **Import og leveringslås:** importskript som sjekker `DELIVERING`, nekter import mens køen holder låsen. Kopier importøren fra hovedkopien, ikke fra en eldre gren, og sjekk delelista (jeep2: 36 deler).
- **HF-«cache» er et verktøy:** `~/.cache/huggingface` holdt stemmemodellene og ble slettet i en «trygg» rydding. Modellene ligger nå i `~/.local/share/signal47/huggingface` (lenket). List alltid hva som bruker en cache før den kalles trygg.
- **Worktree byttet gren under en kjørende enhet:** en agent byttet wt-look til ny gren mens en stemmeenhet brukte samme kopi. Én kopi, én jobb: ingen agent får en kopi som en kjørende enhet bruker.

## Vranglås mellom levering og Blender-kø (18. nov)
Jeg lot `q.py` holde Blender-jobber tilbake mens en leveringsenhet kjørte, mens leveringens `quiet.sh` ventet på «ingen blender» med `pgrep -f`, som også traff de ventende `q.py`-linjene. Begge ventet på hverandre i tjue minutter. Regel: to ventere må aldri vente på hverandres kommandolinjer; tell prosesser på navn (`pgrep -x blender`), ikke på argumenter. Etter en ny sperre: se etter fem minutter at køen faktisk beveger seg.
