# Ankerpunkter: steder der skrekk kan skje

**Status** · Under arbeid (designforslag, ikke integrert). **Gjelder** · Freeform: plassholdere for skrekkscener («ankre») på SARO, gården, veien og i Caliche, og hvordan regissøren og Hive fyller dem. **Sist kontrollert** · 3. desember 2026.

Toms forslag 3. desember: «Kanskje vi må sette ut placeholder objekter til bruk som der skrekk kan skje?»

**Det beste funnet:** prosjektet har allerede et verktøy for Toms plassholdere. Regimerkene (`Public/S47DirectorMarks.h`) lar Tom fly rundt og slippe merker for sted, utsikt, sti og «ikke her» med bilde. De brukes i dag til regiskript, ikke av Hive eller regissøren. Se avsnitt 4.

**Vurdering i én setning:** ja, og det er den viktigste enkeltendringen for problemet «skjer på papiret, men merkes ikke». Et anker er ikke bare et sted. Det er et sted *pluss* en tilskuerplass: hvor spilleren må stå og se for at innslaget skal telle som sett. Spillet har mange steder (FS47EventPlaces har 47) men ingen tilskuerplasser. Derfor kan et innslag gå sin tid, logges som «skjedd» og likevel aldri bli sett.

Merking: **V** vedtatt, **I** integrert i kode (fil:linje), **N** nytt forslag. Filstier er relative til `unreal/Signal47/Source/Signal47/`.

## 1. Hvordan andre spill gjør det

| Spill | Hva de gjør | Hva vi tar med | Kilde |
|---|---|---|---|
| Alien: Isolation | To hjerner. Regissøren vet alltid hvor spilleren er, vesenet må finne spilleren med egne sanser. Regissøren måler en trusselmåler («menace»). Er den høy lenge, sendes vesenet «backstage» i ventilene. Regissøren gir vesenet et hint om område med jevne mellomrom. Vesenet teleporterer bare to ganger i hele spillet, til mellomsekvenser. | Hive er regissøren og får vite hvor spilleren er. Vesenene beholder ekte sanser (S47AlienSense). Når natta er full, går Hive bak scenen i stedet for å legge til mer. | [Game Developer: The Perfect Organism](https://www.gamedeveloper.com/design/the-perfect-organism-the-ai-of-alien-isolation) |
| Left 4 Dead | Regissøren måler følelsesmessig intensitet per spiller (skade, fall, nære drap), syklusen Build Up, Sustain Peak (3–5 s), Peak Fade og Relax. Fiender settes ut i et «Active Area Set» nær spillerne, på steder *ingen av dem ser*, og 75 % av flokkene kommer bakfra. Faste «boss»-hendelser er unntatt rytmen. | Ankrene er Hives aktive område. Hive velger ankre som spilleren ikke ser *nå*, men som hen vil se om litt. Faste innslag (nattas ene ting) er unntatt rytmen, som LoudSlots allerede gjør for store natt og ukesaker. | [Michael Booth, The AI Systems of Left 4 Dead (Valve, 2009, PDF)](https://cdn.fastly.steamstatic.com/apps/valve/2009/ai_systems_of_l4d_mike_booth.pdf) |
| The Outlast Trials | Ingen skriptede skvettøyeblikk. Designerne plasserer dusinvis av «jack-in-the-box»-overraskelser, og betingelser (avstand, om spilleren jages, om det er stille, om spilleren har siktlinje) avgjør hvilken som går. Utvikleren innrømmer at de gir fra seg noe kontroll. | Dette er nesten nøyaktig Toms plassholdere. Hvert anker bærer egne betingelser, og siktlinje er én av dem. | [Inverse, 2023, intervju med Philippe Morin](https://www.inverse.com/gaming/2023-horror-games-jump-scares-alan-wake-2) |
| Amnesia: The Bunker | «Everything is a potential encounter section.» Faste rom og oppgaver, mens nesten alle ressurser, koder og noen viktige gjenstander plasseres tilfeldig. | Faste steder og faste oppgaver. Tilfeldig *hvilket* anker som brukes og hva som ligger der. | [Kotaku](https://kotaku.com/amnesia-the-bunker-horror-release-date-steam-open-world-1850354518), [Epic Games Store](https://store.epicgames.com/news/amnesia-the-bunker-is-a-chilling-underground-obstacle-course-of-horror) |
| Phasmophobia | Tilfeldig spøkelsestype, faste bevistyper. Spøkelsesrommet er kartets anker for aktivitet, og spilleren finner det med instrumenter. | Natta kan ha én tilfeldig «identitet» (hvem eller hva), men bevistypene og stedet de leses på er faste og lesbare. Ett anker er nattas rom. (Svak kilde, bare søketreff.) | [Screen Rant](https://screenrant.com/phasmophobia-identify-haunted-ghost-room/) |
| The Mortuary Assistant | Faste arbeidsoppgaver hver vakt, mens demonen, hjemsøkelsene og skvettøyeblikkene varierer. Noe trekkes ved vaktstart, noe underveis. | Samme form som SARO: fast jobb ved pulten, variabel uro rundt den. Trekk *hvilke ankre* ved vaktstart, trekk *når* underveis. (Svak kilde.) | [Game Developer, pressemelding](https://www.gamedeveloper.com/press-release/embalm-and-exorcize-the-dead-in-supernatural-horror-game-the-mortuary-assistant) |
| Fatal Frame | Kameraet finnes for å tvinge spilleren til å se rett på det skumle. Noe vises bare i søkeren og reagerer når man sikter på det. | Et fotoanker er en egen type: det trenger at spilleren løfter kameraet mot det, og kan ha noe som bare synes i søkeren eller i fremkallingen. | [GamesRadar](https://www.gamesradar.com/games/survival-horror/fatal-frames-iconic-camera-exists-to-force-players-to-look-straight-at-something-scary-says-series-creator-we-thought-it-would-really-bring-out-the-scariness-of-the-ghosts) |
| Unreal Smart Objects | Designere plasserer objekter med plasser («slots») og tagger i nivået. AI spør etter dem med Gameplay Tags. Objektet bærer ikke selve logikken. | Ankeret er data, ikke logikk: posisjon, tagger og betingelser. Hive og regissøren spør. Vi trenger ikke Smart Objects-pluginen; vår egen liste er nok, men formen er den samme. | [Epic: Smart Objects](https://dev.epicgames.com/documentation/unreal-engine/smart-objects-in-unreal-engine---overview) |

**Ikke kontrollert:** jeg fant ingen utviklertekst om hvordan man *garanterer* at spilleren ser et innslag. Det nærmeste er Outlast-betingelsene og vanlig siktsjekk (prikkprodukt mot blikket pluss en stråle for skjul, testet på flere punkter av målet, ikke bare midten). Prosjektbiblioteket har en Unreal AI-skill (quodsoler/unreal-engine-skills: ue-ai-navigation) som dekker Smart Objects og AI Perception, som referanse.

## 2. Forslaget: ankre for SIGNAL / 47

### 2.1 Hva et anker er

Et anker hører til et sted i FS47EventPlaces (I: `Public/S47EventPlaces.h:37-51`, `Private/S47EventPlaces.cpp:38-87`). Stedet sier *hvor i fylket*. Ankeret sier *hvor på stedet, og hvor spilleren må se fra*.

Hvert anker har:

| Felt | Hva det er | Hvorfor |
|---|---|---|
| `Id` og `Place` | `farm:barn_gap`, knyttet til stedet `barn` | Lagres med navn, som stedene |
| `Type` | En av ankertypene i 2.2 | Sier hvilke innslag som passer |
| `Stage` | Punktet der innslaget vises (føtter, lys eller merke), med høyde | Der vesenet står eller lyset henger |
| `Seats` | 1–3 tilskuerplasser: punkt, radius og retning mot Stage | Der spilleren må stå for å se det. Uten tilskuerplass er det ikke et anker |
| `SeeMin`, `SeeMax` | Avstand fra Seat til Stage (for eksempel 12–45 m for en figur, 300–1500 m for et fartøy foran mesaen) | Under SeeMin er det nærkontakt (egen port), over SeeMax er det for lite |
| `Backdrop` | Hva som står bak: himmel, mesa, vegg, lyktkant | Et fartøy uten horisont gir ikke ærefrykt (Spillerreise brudd 5) |
| `Exit` | Fluktvei fra Seat: retning, lengde til dekning, og om den krysser Stage | Bygningsregelen: alltid en vei ut som ikke går forbi trusselen |
| `Cover` | Nærmeste gjemmested eller siktbrudd | Valget «bryt sikten» må finnes fysisk |
| `Light` | Hva som lyser Stage: månelys, gårdslampe, frontlys, bare lykt | Avgjør om noe kan sees uten lykt (natt 1–4: aldri bare i lykta) |
| `Tags` | Uke, tid, vær, hvem som kan bruke det (Hive, kryptid, historie) | Regissøren spør med tagger |
| `Rest` | Netter ankeret hviler etter bruk | Samme anker to netter på rad blir vane |

### 2.2 Ankertyper

| Type | Eksempel | Hva skjer der | Hva spilleren gjør |
|---|---|---|---|
| **Vindu med innsyn** | Kontrollromsvinduet mot skålene, arkivvinduet, Room 6-vinduet fra veien, dinervinduet | Noe står ute og ser inn, eller lys feier inn. Spilleren ser fra innsiden | Står ved pulten. Kan slukke lyset, gå bort fra glasset |
| **Lyktkant** | 12–20 m foran spilleren på åpen mark, i retningen hen lyser | Konturen i kanten av lyskjeglen, ShadeGlint-øynene | Holder lykta, senker den, går baklengs |
| **Døråpning** | Låvens gangdør, servicedøra i enden av SARO-gangen, kirkas sidedør | En skikkelse passerer eller står i åpningen. Døra står åpen når den var lukket | Stenger, går rundt, gjemmer seg |
| **Horisont foran mesa** | Fra SARO-taket mot vest, fra gårdstunet mot Saucer Rock, fra fylkesveien mot den vestre mesaen | Fartøyet eller lyset står lavt, under 30° over horisonten, med en silhuett bak | Ser, fotograferer, holder mottakeren på kilden |
| **Speil og rute** | Bakspeilet i bilen, sidespeilet, vindusruta om natta (speilbilde) | Noe står bak spilleren, bare i speilet | Snur seg eller kjører |
| **Bakkeflekk** | Hives merke, kalven, ringen, avtrykket | Merket ligger, blir sett i lyset, fotografert, avstøpt | Går inn i det eller rundt det |
| **Gjemmested** | Under pulten, bak kortarkivet, låvehjørnet, Room 6-bordet | Spilleren sitter skjult mens noe går forbi | Holder seg i ro |
| **Veikant** | Frontlysene på fylkesveien, vogn 23, vindmølla fra veien | Noe krysser eller står i grøfta | Bremser, stopper, kjører forbi |
| **Lydanker** | Gruveinngangen, kirketårnet, vindmølla, telefonen i gangen | Lyden starter der når spilleren er innenfor hørevidde | Går mot lyden eller bort |

### 2.3 Hva ankeret må vite før det fyrer

Et anker fyrer bare når alle fem er sanne. Det er dette som gjør at innslaget venter på spilleren (V: «hendelser venter på spilleren», 26. nov).

1. **Spilleren står på en Seat**, innenfor radiusen.
2. **Siktlinje**: en stråle fra spillerens øyne til Stage er fri, testet på tre punkter (føtter, midje, hode), ikke bare midten.
3. **Avstand** mellom SeeMin og SeeMax.
4. **Retning**: ankeret vet om spilleren ser mot det nå. Det fyrer enten *rett før* spilleren snur seg dit (L4D: sett ut der ingen ser, like ved), eller *mens* spilleren ser dit, etter typen. En figur i lyktkanten settes ut utenfor synsfeltet og blir stående til blikket kommer. Et fartøy foran mesaen venter i inntil 20 s på blikket, slik [Spillerreise](../Spillerreise_SARO/SPILLERREISE.md) foreslår.
5. **Fluktvei** finnes og krysser ikke Stage.

Etter at det har fyrt, måler ankeret **blikket**: hvor mange sekunder Stage var innenfor 15° av synsretningen med fri sikt. Det skrives som `seen`, `glimpsed` eller `missed`.

- `seen`: minst 1,0 s innenfor 15°, fri sikt.
- `glimpsed`: 0,2–1,0 s, eller innenfor 30°.
- `missed`: ellers.

### 2.4 Hvordan regissøren velger anker

Ankeret erstatter ikke Hive, LoudSlots eller nattryggraden. Det er stedet de leverer til.

1. **Ved vaktstart (PrepareNight)** velger Hive nattas *innslag* som i dag (I: `Private/S47HiveAuthor.cpp:498`) og LoudSlots setter taket (I: `Public/S47LoudSlots.h:10`, uke 1: 1, uke 2: 1, uke 3: 2, uke 4: 3).
2. **For hvert innslag** spør Hive etter ankre med tagger: type (figur trenger lyktkant, døråpning eller vindu; fartøy trenger horisont), uke, sted, og ikke brukt de siste `Rest` nettene. Svaret er 2–4 kandidater, ikke ett. Det gir tilfeldighet med rammer.
3. **Underveis** følger ankeret spilleren. Det kandidatankeret spilleren først kommer til en Seat på, vinner. De andre slippes.
4. **Glipp**: kommer spilleren ikke til noen Seat før vinduet lukkes, brukes AGAIN-raden (I: nattryggradens «missed», `Private/S47SpineWeek1.cpp:173-180`). Neste natt får innslaget et anker *nærmere SARO eller nærmere spillerens vanlige rute*.
5. **Ukestigningen** styrer ankertypene, ikke bare antallet:

| Uke | Ankertyper som er åpne | Avstand | Regel |
|---|---|---|---|
| 1 | Horisont, vindu (utenfra og inn, lys bare), lydanker, bakkeflekk | Langt (over 100 m for alt som beveger seg) | Ingen kropp nær. Alt kan sees uten lykt |
| 2 | + lyktkant (fra natt 8, aldri før 22:00), veikant, speil | Middels (20–60 m) | Samme ankertype gjentas, så spilleren lærer regelen |
| 3 | + døråpning, gjemmested, vindu med figur | Nær (8–30 m) | Ankeret som ga trygghet i uke 2, brukes mot spilleren |
| 4 | Alle, også SARO innendørs | Nær, og ankre spilleren selv har brukt (stedet hen fotograferte fra, gjemmestedet hen brukte) | Rettet mot spilleren: Hive velger ankre fra spillerens egen historie |

Gjeldende porter står uendret: nær kontakt sjelden før 22:00 og aldri før natt 5, SARO tryggere men ikke trygg, ingen bortføring under tak før natt 15 (V: DECISIONS 17. og 22. nov).

## 3. Hvilke steder trenger ankre først

Rekkefølgen følger hvor spilleren faktisk er. Kritikerne fant at spilleren er på SARO det meste av natta og ute på én tur i uka ([kritiker 3](../Spillerreise_SARO/kritikk/kritiker3-saro-bue.md), avsnitt 4).

### 3.1 SARO (først, 10 ankre)

| Anker | Type | Seat | Stage | Brukes av |
|---|---|---|---|---|
| `saro:ctrl_window` | Vindu | Pulten, stolen | Skålene, 30–60 m | Natt 1 skålene snur, natt 10 lyset over skålene, natt 15 lyset som ikke snur |
| `saro:ctrl_glass_high` | Vindu | Pulten | Rutas øvre del, utenpå | Natt 14 håndavtrykket |
| `saro:roof_west` | Horisont | Taket, mot vest | Over vindmølla, 800–1500 m | Store natt, ukens fartøy uke 2 |
| `saro:yard_lamp_edge` | Lyktkant | Tunet ved bilen | Gjerdet under gårdslampa, 25 m | Den høye ved gjerdet (menybildet), Skyggemannen |
| `saro:hall_service_door` | Døråpning | Gangen ved kontrollromsdøra | Servicedøra i enden, 12 m | Natt 15, natt 23 |
| `saro:archive_window` | Vindu | Arkivet | Skålene | Natt 30 |
| `saro:desk_hide` | Gjemmested | Under pulten (I: `Private/S47Hide.cpp:42`) | Døra | Uke 3–4 |
| `saro:records_nook` | Gjemmested | Bak kortarkivet (I: `Private/S47Hide.cpp:55`) | Døra | Uke 3–4 |
| `saro:array_gap` | Lyktkant | Mellom skål 3 og 4 | 15–30 m | Natt 26 |
| `saro:phone_hall` | Lydanker | Gangen | Telefonen | Natt 19 kl. 03:10, natt 27 |

### 3.2 Alderete-gården (andre, 8 ankre)

| Anker | Type | Seat | Stage | Merknad |
|---|---|---|---|---|
| `farm:yard_lamp` | Lyktkant | Tunet | Fôrskjulet under tunlampa | Natt 1, 5 |
| `farm:shed_door` | Døråpning | 15 m foran skjulet | Skjuldøra | Natt 5, ukesak 1 |
| `farm:pasture_ring` | Bakkeflekk | Gjerdet | Kalven, Hives merke | Natt 8, 10 |
| `farm:pasture_edge` | Lyktkant | Ringen | Kanten mot Saucer Rock, 30–45 m | Den bleke natt 8 |
| `farm:west_horizon` | Horisont | Tunet mot vest | Mesaen | Lys som holder (natt 10) |
| `farm:barn_gap` | Døråpning | Låveporten | Gangdøra | **Sperret** til låven har nordre dør og siktbrudd (Spillerreise brudd 9) |
| `farm:house_window` | Vindu | Innsiden av våningshuset | Tunet | Etter rutetest |
| `farm:truck_mirror` | Speil | Førersetet | 10–20 m bak bilen | Når motoren starter |

### 3.3 Veien (tredje, 6 ankre)

`road:county_bend` (veikant, natt 7 krabben), `road:windmill_view` (horisont og lydanker, natt 2 og 6), `road:wagon23` (veikant, natt 25 og 29), `road:mesa_notch` (horisont mot hakket i mesaen, natt 10 i historien), `road:cairn_rise` (horisont, natt 28), `road:rearview` (speil, uke 2–4).

### 3.4 Caliche (fjerde, 6 ankre)

`town:gas_forecourt` (horisont over pumpetaket, natt 17), `town:diner_window` (vindu, Marlene, natt 17), `town:church_side_door` (døråpning, natt 12), `town:church_tower` (lydanker, natt 11), `town:plaza_marquee` (lyktkant og tilflukt, natt 29), `town:room6_window` (vindu fra veien, natt 22).

Til sammen 30 ankre. Det er nok for måneden. Flere ankre gir ikke mer skrekk; samme anker brukt igjen med ny betydning gjør (uke 3 snur uke 2).

## 4. Hva som finnes i koden og kan gjenbrukes

| Byggekloss | Hvor | Brukes til i ankeret |
|---|---|---|
| Stedslista med egenskaper (Indoors, Door, Window, Open, Far, Saro, Array), radius og lyshøyde | I: `Public/S47EventPlaces.h:15-51` | Foreldrene til ankrene. Ankeret legger Seat, Stage og Exit til et sted som finnes |
| Gjemmestedene på SARO og Room 6 | I: `Private/S47Hide.cpp:40-58` | Ankertypen gjemmested, ferdig |
| Gjemmestedene på gården | I: `Public/S47FarmHides.h:49` | Samme |
| GLANCE: spillet tar blikket, med budsjett (3 per natt, 2 lærende ganger per type, så bare et lite dytt), nekter når punktet ikke er i sikt | I: `Public/S47Glance.h:7-23`, `:37-39`, `:54` | Når et anker er `missed` første gang for et tegn spilleren *må* lære, kan GLANCE ta blikket |
| Spenningsmåleren med fasene Build, Peak, Rest, Backstage | I: `Public/S47Tension.h:31`, `:53-62` | Samme som L4D og Alien: Isolation. Ankeret spør om fasen før det fyrer |
| LoudSlots, ett felles tak per natt | I: `Public/S47LoudSlots.h:10-40` | Ankeret fyrer bare med en plass fra LoudSlots |
| Siktsjekker, minst sju separate | I: `Private/S47FarmScares.cpp:245` (LookingAt), `Private/S47ScriptPlayer.cpp:547`, `Private/S47PhotoOwn.cpp:47`, `Private/S47LampLift.cpp:601`, `Public/S47DreadArray.h:54`, `Private/S47TownHumour.cpp:175`, `Private/S47SaroMoved.cpp:320` | Samles til én: `S47Anchor::Sees(Eye, Fwd, Stage, Cone)`. I dag svarer hvert system på «ble det sett?» på sin egen måte, og ingen fører det samlet |
| Vesenenes egne sanser (ViewDot .34) | I: `Public/S47AlienSense.h:122` | Vesenet ser spilleren med sine sanser, ankeret måler om spilleren ser vesenet. Begge trengs |
| GroundSeen for Hives bakkemerke (6 m med lykt) | I: `Private/S47FarmSite.cpp:1034` | Det første eksempelet på et anker som registrerer at det ble sett. Mønsteret skal brukes for alle |
| ShadeGlint, øyeglimtet i lyktkanten | I: `Private/S47EyeGlint.cpp:32` | Lyktkant-ankeret: glimtet er det som gjør konturen lesbar |
| LampLift, glorie og lysvask, med egen synsfeltsjekk | I: `Private/S47LampLift.cpp:601`, `:663` | Vindu- og lyktkant-ankre som trenger at lampen leser |
| StandAt i prøvene: setter spilleren på et punkt og ser mot et annet | I: `Public/S47RedHillTest.h:43`, `Public/S47GradeTest.h:44`, `Public/S47CairnTest.h:30` og flere | Prøven av et anker: sett spilleren på Seat, se mot Stage, ta bilde |
| Nattryggradens rader med «missed» og lapp neste morgen | I: `Private/S47SpineWeek1.cpp:103-150`, `:173-180` | Glipp-raden for et anker |
| Ryggraden viker for en fanget lokker | I: `Private/S47SpineWeek1.cpp:156` | «Ett sted per natt» |
| Ukens fartøy legges over spilleren, 20–60 m til siden og 60–100 m opp | I: `Public/S47UfoClose.h:13-21`, `:66-68` | Må flyttes til et horisontanker. I dag går det rett over hodet, og spilleren ser det bare hvis hen ser rett opp (Spillerreise brudd 5) |
| **Regimerkene:** Tom flyr med fritt kamera og slipper merker av typen place, view, path og avoid, med bilde av utsikten. De skrives til `marks.json` med øyepunkt, retning, synsvinkel og nærmeste sted, og kan gjøres om til utløser og kameraskudd | I: `Public/S47DirectorMarks.h:9-41` | **Dette er Toms plassholdere, nesten ferdig.** Et `view`-merke er en Seat, et `place`-merke er en Stage, et `path`-merke er en fluktvei, et `avoid`-merke er et sted der ingenting skal skje. Ankerlista kan lages ved at Tom eller en agent flyr rundt på SARO og gården og slipper merker |
| TownPeek: faste vindus- og hjørnepunkter ved fôrbutikken, kirka, bensinstasjonen og motellet | I: `Public/S47TownPeek.h:34-45` | Vindusankre i Caliche, ferdige |
| Gårdsvinduene, med reservasjon | I: `Public/S47FarmScares.h:34-45` | Vindusankre på gården |
| WindowWarn: speilbildet i kontrollromsglasset, med rene funksjoner for bak, speiler og rute | I: `Public/S47WindowWarn.h:30-75` | Speil- og ruteankeret på SARO |
| Stedshendelsenes siktregel: 35° for å starte, 22° for «sett» | I: `Public/S47Happenings.h:807-810` | Det nærmeste en felles regel. Ankeret bør bruke de samme tallene |
| FS47Seen: logg over hva natta gjorde og om spilleren så på det (vinkel, avstand, på skjermen), overført fra nettutgaven | I: `Public/S47Seen.h:1-30` | Blikkloggen finnes som form. Ikke kontrollert om Freeform skriver til den i dag |
| UfoClose skriver «seen: a field record» eller «not seen» | I: `Private/S47UfoClose.cpp:141-147`, `:219`, `:285` | Mønster for blikkloggen |
| FirstHour logger «never in the picture» når 00:41 ikke ble sett | I: `Private/S47FirstDay.cpp:1321-1357` | Samme mønster, natt 1 |

Det som **mangler**:
- Selve ankerlista (N). Regimerkene gir formatet.
- Én felles siktsjekk som skriver `seen`, `glimpsed` eller `missed` per innslag til Hive-journalen og F10 (N). I dag finnes minst ti egne svar på «ble det sett?» (lista over, pluss `DroneSees`, `AttendantSees` i `Private/S47SpineBeats.cpp:107`, `:130` og `S47Cryptid::LensSees`).
- At nattryggradens beats telles i LoudSlots. I dag krever de ingen plass (I: `Public/S47LoudSlots.h:51`, bare Dread, Trope, Light, Craft, Flood, Cryptid, Hook og Glimpse teller).
- At innslagene spør ankeret før de fyrer, i stedet for å regne posisjon ut fra spilleren (UfoClose) eller fra stedets midtpunkt (FS47EventPlaces X, Z) (N).

## 5. Prøven: ble ankeret sett?

Tom 3. des: skrekk vurderes etter hva spilleren faktisk ser og hører i installert bygg (V). Ankeret gjør det målbart.

1. **Blikklogg (automatisk, hver natt):** hver gang et anker fyrer, skriver spillet én linje: `S47: anchor farm:pasture_edge figure_near seen 2.4s dist 31m lamp on` eller `missed`. F10 viser nattas linjer. Hive-journalen tar dem med.
2. **Ankerbilder (prøve, kandidatbygg):** en prøvemodus `-S47AnchorShots` setter spilleren på hver Seat med StandAt, ser mot Stage, fyrer innslaget og tar bilde med HUD-en på. Bildet viser det spilleren får, med lapp, toasts og lys. Forskjellen fra dagens iscenesatte bilder: kameraet står der spilleren *må* stå, ikke der det ser best ut.
3. **Naturlig natt (kveldsprøve):** en spilletester eller Tom spiller natt 8–11 uten hint (oppsettet i [Spillerreise, avsnitt 5](../Spillerreise_SARO/SPILLERREISE.md)). Bestått: blikkloggen har minst én `seen` for nattas faste innslag hver natt, og spilleren kan si hva hen så.
4. **Terskel:** et innslag som er `missed` i to av tre naturlige netter, er feil plassert. Det flyttes til et annet anker, ikke gjøres større.

## 6. Risiko

- **For mange ankre blir et nytt lag som ingen fyller.** Start med SARO (10) og gården (8), og bare for innslagene i [NETTENE](NETTENE.md).
- **Ankre gjør skrekk forutsigbar.** Motvekt: 2–4 kandidater per innslag, hvile etter bruk, og uke 3 som bryter regelen fra uke 2 på samme anker.
- **Blikkmåling kan gjøre at alt venter for lenge.** Hvert anker har en øvre ventetid. Etter den brukes AGAIN-raden.
- **Bygningsregelen:** et anker uten fluktvei som ikke krysser Stage, kan ikke brukes til jakt. Låven er sperret til den er rettet.
