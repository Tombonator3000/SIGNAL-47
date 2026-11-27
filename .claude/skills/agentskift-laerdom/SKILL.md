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

## Dagskiftet 19. nov: leveranser som stoppet
- **Agent bygget midt i pakkingen:** d140 feilet tre ganger med «Heavy Unreal job already running», fordi en agent i en annen worktree startet UBT/dotnet mellom `q.py`-sjekkene. Regel i briefen: ingen motorjobb mens en `s47-d*-chain`-enhet kjører eller `mergegate/DELIVERING` finnes; ved levering, be kjørende agenter vente på `installed.json`.
- **Editor-API i spillkode:** den raske gaten bygger bare editoren, så `UStaticMesh::IsNaniteEnabled()` (bare i editoren) slapp gjennom og stoppet pakkingen. Bruk `HasValidNaniteData()`. Be agentene grep'e diffen for `WITH_EDITOR`-API-er før rapport.
- **Gjenopptak etter stopp:** en avbrutt pakking etterlater `FileOpenOrder/*.log` endret og `package.json` i `dN/`. Sett de genererte filene tilbake (`git checkout -- unreal/Signal47/Build/Linux/FileOpenOrder/`) og start med en ren `dN/` (flytt den gamle til `dN-failedX`) før ny `freeze`.
- **Fremmed dokumentendring stopper versjonsløftet:** chain stopper på enhver sporet endring (her Codex' `BLENDER_BUILDING_WORKFLOW.md`). Parker alle fremmede dokumentendringer med `git stash push -- <filer>` før `start-chain.sh` og pop etterpå.
- **Commit i hovedkopien mens en agent har byttet gren der:** STATUS-commiten havnet på agentens gren. Sjekk `git rev-parse --abbrev-ref HEAD` før hver commit i en kopi en agent bruker.
- **Bilder fra feil oppstart:** `-S47Freeform` med UserDir utenfor `/tmp` og uten `-S47Relaunched` starter Story, med gamle mesaer i bildet. Tom trodde de var i spillet. Bruk riktig Freeform-oppstart i alle bildeturer.
- **Se på før/etter, ikke tallene:** skumringsstrekket «besto» testene, men bildene viste at det rosa kom tidligere i stedet for å vare lenger. Les bildeseriene selv før fletting.

## Natt 22. nov: utsatt tilstand, startkappløp og pausemenyen
- **En endring som utsetter en tilstand bryter prøver som sjekker den med en gang:** strømfallet (sag før bruddet) gjorde at regresjonsprøve 90 flyttet seg til veien før kretsen var brutt, og d166-gaten stoppet. Grep etter prøver som leser den samme tilstanden (`*Test.cpp`) før en forsinkelse flettes, og la dem vente på et flagg (`PowerSagging()`).
- **To spill startet i samme sekund:** integratorens prøve og M1-beviset gikk forbi `q.py`-sjekken samtidig, og det ene krasjet i gjengivingstråden. `q.py` tar nå en startlås (`~/.cache/s47-q-start.lock`).
- **Pausemenyen stoppet beviset:** en lang naturlig kjøring med `-unattended` mistet vindusfokus kl. 03:55 og ble stående på pausemenyen i 80 minutter (dag 1 08:00), uten feil og med rc 0. `AutomatedRun` i S47Flow kjente bare `-S47…Test`-flagg. Rettet i d167. Til da: legg til `-S47M1ProofTest`. Les alltid at klokka i spillet går (`F10 natural area`-linjer) før du stoler på en kjøring.
- **`rc=$?` etter `$(date)` i samme `echo` viser alltid 0:** kommandoerstatningen setter `$?` på nytt. Ta vare på `RC=$?` først.
- **Spillvinduet får ikke fokus (KDE Wayland):** 22. nov kom kritikeren aldri forbi hovedmenyen, fordi KDEs vern mot fokustyveri holdt det nye spillvinduet i bakgrunnen. Det var ikke Tom som brukte maskinen. `playtester.py` nekter input uten fokus. Når ingen bruker maskinen: `bash ~/scratch-bm/m1-20261121/focus-game.sh <pid>` ber øktens KWin (qdbus6 og et KWin-skript) aktivere vinduet. Ikke gjett at brukeren er der; spør eller sjekk.
- **XTest når ikke spillet (22. nov, KDE Wayland):** selv med spillvinduet i fokus kom `playtester.py` key/look/click (XTest) ikke fram. Kritikeren brukte en virtuell uinput-enhet (`/dev/uinput`, eget skript) og `focus-game.sh` før hver handling. Uinput går til det vinduet som har fokus, så bruk den bare når Tom har sagt at maskinen er fri, og fokuser spillet rett før hver handling.
- **Gammel Licensed-mappe i en worktree (22. nov):** wt-bfix hadde en egen `Content/Licensed` fra 19. nov uten Tripo5. To scenarioprøver feilet fordi figuren manglet i prøvebygget, ikke i koden. Før prøver med nye lisensierte modeller: sjekk at worktreens Content-mapper peker på hovedkopiens (`ls -la Content/Licensed`), og lenk inn manglende undermapper.
- **Kjør selvtesten før gaten (22. nov, d173):** scenarioprøvene og regresjonen besto i worktreen, men gaten stoppet på en ny selvtestkontroll i scenario J (kontrollen ga 1 s, koden begrenser et steg til 0,5 s). Etter et nytt bygg med nye `SelfTest`-er: kjør `-S47SelfTest` i worktreen (1–2 min) før `start-chain`. En stoppet gate koster 6–8 minutter pluss ny kø.
- **Ikke bytt gren i wt-look (22. nov):** den er sparse og har Content-undermapper som er symlenker til hovedkopien. `git checkout -B` der listet hundrevis av Content-stier («present despite sparse patterns»). Ingenting ble slettet, og hovedkopien hadde 0 slettede filer etterpå, men det er samme kombinasjon som slettet filer 20. nov. Bruk en annen worktree til nye grener; sjekk `git status | grep -c '^ D'` i hovedkopien etter enhver checkout i wt-look.

## Natt 25.–26. nov: sneglefart (Tom: «hva har skjedd med workflowen vår?»)
Seks leveringer (d211–d216) med 1–2 små grener hver, full gate hver gang, og en egen forhåndstest (bygg, selvtest, toalett, Looks 8 min) som gjentok gatens bygg og selvtest. 30-netters-beviset holdt GPU-en i 2,5 t. Agenter i sparse kopier kunne ikke bygge, så kompileringsfeil kom først i batchen. Ingen uavhengig gjennomgang, ingen haiku-sortering av TODO, nesten bare Opus-agenter, og jeg ventet ofte mens kjeden gikk.
- **Regel:** skriv mange grener parallelt → batch 4–6 → ett bygg + selvtest i batch-kopien → `start-chain.sh -q`. Full gate, Looks og andre sveip én gang ved skiftslutt eller ved utseendeendringer. Ingen forhåndstest som gjentar gaten.
- **Hver agentgren leses av en uavhengig Sonnet-leser før fletting**; funnene tilbake til den som skrev.
- **Modell etter oppgave:** haiku for sortering og logger, sonnet for avgrenset kode og gjennomgang, opus for vanskelig feilsøking og målinger på tvers. Ikke Opus som standard.
- **Aldri bare vent:** mens kjeden går, skal neste batch skrives og leses.
- **Lange bevis (proof30) bare når Tom ber om det.**
- **Syntakssjekk uten bygg (26. nov):** en agent i en sparse kopi kan kontrollere endrede .cpp med motorens egen clang og hovedkopiens .rsp-filer (`@<Intermediate/.../Foo.cpp.o.rsp> -fsyntax-only -Werror -Wshadow`). Det fanger de fleste kompileringsfeil før batchen; unity-bygg og lenking gjenstår. Be agenter gjøre dette før rapport.
- **Integrasjonsgren må finnes lokalt (26. nov):** chain.sh sjekker `claude/<gren>` lokalt, ikke origin. Lages batchen med merge-tree + push, kjør `git branch claude/<batch> origin/claude/<batch>` (ingen checkout) før start-chain.
- **Loggtekst i selvtester (26. nov):** en selvtest som tvinger fram en feil må ikke logge ordet FAIL/FAILED i en S47-linje; gaten teller `S47.*\bFAIL(ED)?\b` uansett om feilen er ønsket. Skriv «not written», «refused» o.l. (d219 stoppet på det).
- **Gitignorerte assets fra agenter (26. nov):** en agent laget `M_SaroHero_AsphaltWet` i wt-bfix sin `Content/Licensed` (utenfor Git); pakken bygges fra hovedkopien, så 0.9.222 manglet materialet og falt tilbake til harde vannpytter. Kopier slike assets til hovedkopien før levering, og grep loggen fra installert spill etter «missing».
- **Sjekk loggens objekt-ID før du retter (26. nov):** dørprøven sa «node #175 (geo 77)» ved rampefoten; manifestet viste at det er stasjonsgulvet langt unna. Bekreft treffet (posisjon og komponentnavn) mot kildedata før en kollisjon rettes.
- **Omstart av en stoppet kjede (26. nov):** stopper kjeden etter at delivery.py er pekt om (f.eks. på ukommitert fil i hovedkopien), legg tilbake `tools/delivery-d<forrige>.py` før ny start, og start alltid via wrapperen (run-dNNNx.sh) som parkerer usporede filer; ellers stopper `delivery.py freeze` på «Unexpected source/index change». Commit aldri i hovedkopien mens en kjede går, heller ikke dokumenter.
- **Grener som konflikter med hverandre (27. nov):** start-chain sjekker hver gren alene mot arbeidsgrenen; to grener som begge la til en include på samme linje, stoppet d228 på «CONFLICT». Prøveflett hele settet i rekkefølge (`git merge` i en ledig kopi) før start, og les run-dNNN.out etter start (STOPPED kommer på sekunder). Etter en retting pushet fra en annen kopi: kjeden bruker den LOKALE grenen, så spol den fram (`git merge --ff-only origin/...` i kopien som har den ute, eller `git branch -f` hvis ingen har den) før omstart.
