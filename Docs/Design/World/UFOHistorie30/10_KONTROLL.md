# 10 Kontroll: henger det sammen?

**Status:** Under arbeid. **Gjelder:** historien i 04–09. **Sist kontrollert:** 27. november 2026.

## Prøven med Toms tre spørsmål

Tom 27. nov: «Se om spilleren på eget initiativ vil gå nærmere, om de skjønner hva som utløser søket, og om funnet gir dem en idé om hva de vil undersøke neste natt.»

### Per natt

| Natt | Går nærmere på eget initiativ? | Skjønner hva som utløser søket? | Gir funnet en idé for neste natt? |
|---|---|---|---|
| 1 | Til låven, for å se hva som svarte | Ingen leting | Figuren i forstørreren: hva var det? |
| 2 | Opp på taket mot søylen | Ingen leting | Sporet på bakken: dra dit om dagen |
| 3 | Mot dronene (de flykter ved 7 m) | De flykter når man kommer nær | «Noen har vært på SARO» |
| 4 | Til skjulet om dagen | Ingen leting | Viltkameraet: hva står foran døra i natt? |
| 5 | Banke på, lyse på vinduet | Lyset og startforsøket får den høye til å lete | Utfallet gir en bit. Hva sto på ryggen? |
| 6 | Ut til landingsringen | Ingen leting. Radioen lærer et tegn | Kuene og peilingen |
| 7 | Snu bilen etter krabben | Lyset deres | Sporet peker mot gruva |
| 8 | Inn til kadaveret | Løping trekker den bleke | Kuenes hoder peker mot Saucer Rock |
| 9 | **Søkket mot fartøyet** | **Bevegelse og blits** | **Nærbildet: hvem stanser de for?** |
| 10 | Ut tross dronen | Dronen som så spilleren | Unngå øynene |
| 11 | Til kirkevinduet | Lyset på den lille | I morgen, etter 02 |
| 12 | Inn i skipet | Lykta på den lille. Søket brytes av tonen | Hvem stoppet dem? |
| 13 | Tilbake til ringen i dagslys | Ingen leting | Ett sett spor går ut alene |
| 14 | Følge sporene | Ingen leting | De peker mot SARO |
| 15 | Bort fra vinduet, eller ut | Lys i vinduet trekker den høye | Hvem var her mens jeg var ute? |
| 16 | Til bensinstasjonen om dagen | Lytting får svar | Betjenten er redd |
| 17 | **Hjørnet ved verkstedet** | **Den bleke ser deg etter at han er borte** | **Lyset sto over ham først** |
| 18 | Inn på posten | Lyd i verkstedet | Blokka og ROUTING 7 |
| 19 | (Hvile) | Øynene over bilen | Forbered natta |
| 20 | Bort fra lyset til en vegg | **Lyset står over: kjent fra 17** | Merket i grusen |
| 21 | Over flaten ved Saucer Rock | Dronen leter der | De leter her. Nøkkelen til rom 6 |
| 22 | Inn i rom 6 | Skyggen på veggen | Høyden |
| 23 | Holde arkivdøra | Krabben, så den bleke | Hva de vil ha |
| 24 | Inn i vasket | Rekkene av små | Bilen kan hentes. Bildene er hjemme |
| 25 | Hente loggeren | Ingen leting | Samme minutt: i morgen SARO |
| 26 | Over feltet | De små stanser når den høye snur seg | Skålen peker mot varden |
| 27 | (Lytte) | Ingen leting | 026, 32: høyden etter 02 |
| 28 | **Opp på varden** | Den bleke kommer opp sørsiden | **Lysene over 1947-stedet** |
| 29 | Til 1947-stedet | Den høye går mot siste sikre sted | Hvor skal permen være i morgen? |
| 30 | Ut på tunet eller taket | Det de kom for | Slutten. ROUTING 7 del 4 om morgenen |

Natt 9, 17, 20 og 28 er de fire nettene der alle tre spørsmålene møtes i én sekvens. Det er mønsteret Tom ba om, og det varieres:

- landet fartøy (9)
- vitne (17)
- gjenkjenne (20)
- observatøren (28)

### Spilletestprotokoll

Én spiller, naturlig natt uten F10-start, frøet notert. Spill natt 9, 17 og 20, hver i egen økt. Etterpå tre spørsmål til spilleren:

- «Hva fikk den til å lete?»
- «Hva vil du gjøre i morgen natt?»
- «Hvem bestemte?»

| Sjekk | Tegn i spill | Tegn i loggen | System som logger i dag |
|---|---|---|---|
| **Går nærmere selv** | Spilleren forlater høyden eller bilen uten at noen ber om det. Avstanden til fartøyet eller lyset faller under 120 m, så 60 m | Avstand ved `Noticed` per hendelse, og Hive-utfallet «went nearer» | `FS47Happenings::Noticed` / `OtherNoticed` (avstand, sikt, nær/fjern) [K, via FORSLAG: `P/S47Happenings.cpp:3261–3315`]. Hive-journalen `outcome` («gikk nærmere», «fotograferte») [K: HIVE «Loggen»] |
| **Skjønner hva som utløser søket** | Etter første oppdagelse huker spilleren seg, slår av lykta eller venter. Neste forsøk utløser ikke søket, eller utløser det senere | Tid fra spillerens bevegelse eller lys til figurens snu. Antall søk per økt, som skal falle fra første til andre forsøk | Feltjaktens tilstand (siste sted, ring, gir opp) [K: `H/S47FieldChase.h`]. **Logglinje må legges til** [NY-M, S]: `S47: search: <figur> from <sett/hørt/blits> at <m>`. Oppmerksomheten [K: `H/S47Attention.h`] |
| **Funnet gir en idé** | Spilleren drar tilbake til stedet neste natt, eller sier en teori høyt. Saksbrettets spørsmål besvares rett | Retur til samme sted innen to netter. Sirkelturer: fanget → fulgt. Svar på brettets spørsmål | CROSSTALK `Caught/Followed/Ignored` [K: `H/S47Hive.h:39`]. Hendelser som venter: «missed» på arket [K: `H/S47EventsWait.h`]. Sirkelinngang (`S47Places.cpp:1004`, TOM-1127-12) [K, via TODO] |
| **Følte noe** (felles) | Spilleren stopper, snur seg, rygger | Spenningsmålerens linje `S47: tension night N: target T felt F` | **Ikke bygget:** FORSLAG skive 1 [NY-M, S] |
| **Beviset betydde noe** | Spilleren fremkaller samme dag og ser på bildet i forstørreren | Fotokarakter og landemerke per ramme | `s47.photo.Grade`, `s47.photo.Coherence` [K: `H/S47PhotoLoop.h`, DECISIONS 24. nov] |

**Godkjent** når alle tre skjer i samme sekvens hos spilleren uten hjelp, minst på natt 9 og 20. **Ikke godkjent** når spilleren går nærmere bare fordi kameraet viste veien (da er GLANCE for sterk), eller ikke kan svare «hva fikk den til å lete».

## Henger det sammen når spilleren overser valgfrie spor?

Historiens ryggrad er det som er planlagt (fast i scenebanen) og det som kommer igjen gjennom en annen kanal. Hver nøkkelopplysning har minst to veier inn.

| Opplysning | Hovedvei (kan overses) | Reservevei (kommer uansett) |
|---|---|---|
| Noen andre styrer arrayet | Se skålene 00:41 | Dale «Not my bench» og Wards telex [K] |
| Radioen drukner før noe kommer | 1420 natt 6 | Earl sier det selv neste kveld [F]. Natt 17 igjen |
| Figurene har roller | Nærbildet natt 9 | Kirka natt 12 (planlagt). Antennefeltet natt 26 (planlagt) |
| De leter der de sist så deg | Jakten natt 9 | Kirka natt 12. Ukesak 1 natt 5 |
| Lyset står over før det tar | Se betjenten natt 17 | Marlenes utsagn om morgenen [F]. Betjenten selv natt 21 [F] |
| Spilleren er valgt | Bilde, jakt, tapt tid | Hives minne fra SARO-arbeidet (trinn 2 nås også hjemme) [F] |
| Reyes' linjer møtes på høyden | Rom 6 natt 22 | Betjenten (deputy) har sett rommet [F]. Dales bånd natt 27, ellers natt 29 [F] |
| Hvor laget leter | Varden natt 28 | Dronene «over stedet» i uke 4 [K]. CROSSTALK peker mot 1947-stedet oftere jo senere [K: HIVE] |
| MERIDIAN visste om Reyes | ROUTING 7 dag 15 | ROUTING 7 del 4 dag 31 [F: T5] |

**Det minste spilleren kan gjøre** er å sitte på SARO hele måneden. Da får de:
- natt 1 (arrayet)
- store natt (inne)
- Dales ukesaksvarsel
- lyset utenfor huset natt 15
- tegnene natt 19
- lyset over SARO-taket natt 20
- krabben ved permen natt 23
- antennefeltet natt 26
- Dales bånd
- finalen

Historien går fram, men uten bevis og uten forståelsen av hierarkiet. Det er riktig: belønningen er å gå ut.

## Følger alienenes reaksjoner hierarkiet?

| Regel ([03](03_HIERARKI_I_SPILL.md#5-regler-som-holder-hierarkiet-sammen)) | Nettene der den prøves | Holder? |
|---|---|---|
| De små tar aldri | 1, 7, 9, 11, 12, 24, 26 | Ja. De små leter og titter. Ingen bortføring av de små |
| Den bleke tar og finner igjen | 8, 10, 13, 17, 18, 19, 20, 23, 28, 29 | Ja |
| Den høye bestemmer, er aldri først | 5, 9, 12, 15, 22, 26, 29 | Ja, etter retting: natt 5 var den høye første figur i skjulet. Nå titter en liten fra låvevinduet først (05, natt 5) |
| Nordic observerer, aldri nær før natt 28 | 5, 6, 26, 28, 30 | Ja |
| Lyset svarer etter en bortføring | 17, og hver bortføring av spilleren | Ja, hvis `S47Exposed` sin kropp kan vises kort [F] |
| Hvile etter bortføring | 18 → 19, 20 → 21 | Ja |
| Cryptider følger ikke reglene | 11, 13, 19, 22, 29 | Ja. Laget går fra dem |

## Hver natts funksjon

| Natt | Funksjon | Type |
|---|---|---|
| 1 | Kroken: noen styrer arrayet | Observasjon |
| 2 | Første topp | Observasjon |
| 3 | Første spor med egne bein | Etterforskning |
| 4 | Forvarsel og forberedelse | Etterforskning |
| 5 | Første skrekk | Nærkontakt |
| 6 | Tolkning, radiotegnet | Tolkning |
| 7 | Krabben som redskap | Observasjon |
| 8 | Prøver og peiling | Etterforskning |
| 9 | Landet fartøy, hierarkiet | Nærkontakt |
| 10 | Følgen: valgt | Nærkontakt |
| 11 | Forvarsel, laget mot cryptidene | Observasjon |
| 12 | Kirka: jakten brytes | Nærkontakt |
| 13 | Sporene i dagslys | Tolkning |
| 14 | Pekene mot SARO | Etterforskning |
| 15 | Midtpunktet: hjemmet | Nærkontakt |
| 16 | Lytteren, betjentens tegn | Etterforskning |
| 17 | Vitne til en bortføring | Nærkontakt |
| 18 | Posten: de rydder | Etterforskning og nærkontakt |
| 19 | Tegnene på deg selv | Tolkning |
| 20 | Lyset over spilleren | Nærkontakt |
| 21 | Vitnet tilbake, stedet før faren | Tolkning |
| 22 | Rom 6 | Etterforskning |
| 23 | De henter det som er beholdt | Nærkontakt |
| 24 | Avskåret | Nærkontakt |
| 25 | Forvarsel | Etterforskning |
| 26 | Antennefeltet | Nærkontakt |
| 27 | Reyes' stemme | Tolkning |
| 28 | Varden | Etterforskning og nærkontakt |
| 29 | Full jakt | Nærkontakt |
| 30 | Finalen | Alt |

Vekslingen holder: aldri tre nærkontaktnetter på rad før uke 4. Tolkningsnetter følger etter topper (6, 13, 19, 21, 27). Uke 4 er tettest, som FORSLAG vil.

## Avvik fra FORSLAG

| Natt | FORSLAG | Her | Grunn |
|---|---|---|---|
| 9 | Første CROSSTALK-løfte som holdes | Samme, men løftet er det landede fartøyet ved Saucer Rock | Toms eksempel. Løftet blir nøkkelscene 2 |
| 10 | Den bleke finner igjen | Samme, med dronen som melder først | Hierarkiet: øyne før hender |
| 15 | «Én beat på SARO etter 02» | Utvidet til «Lyset utenfor huset» | Toms jaktscene 1 |
| 17 | Ukesak 3 varsles («noen er borte») | Betjenten bortføres foran spilleren | Gir posten sin person. `s47.late.ForcedPost` blir unødvendig |
| 18 | Posten, eller motellet som reserve | Posten er alltid bensinstasjonen | Fordi natt 17 alltid gir en person |
| 19 | Hvile, scenario K | Hvile med tegn | Toms «vitnet blir neste mål» |
| 20 | To topper lov | Lyset over spilleren | Toms jaktscene 4 |
| 21 | Rom 6 åpner | Nøkkelen kommer etter natt 21, rommet natt 22 | Som koden [K] |
| 23 | Originaler forsvinner | Samme, med krabben og hull i hukommelsen | Toms jaktscene 5 |
| 24 | Observatøren nærmere | Avskåret ved Saucer Rock | Toms «avskjæring av fluktrute» |
| 27 | Dales beskjed når Known ≥ 10 | Samme, ellers natt 29 | Så ingen går glipp av den |
| 29 | Finaleraden, alt tettere | Full jakt med den høye | Toms «konkret forsøk» |
| 30 | 47 sekunder | Logglinja «HELD OVER ARRAY 47 SEC» | Den ene gangen tallet står |

Tallene i FORSLAG (mål, budsjett, nivå) er uendret.

## Avvik og feil funnet i kildene

1. **GAME_BIBLE l. 27** sier «Spilleren er Reyes». Det er Story-tid. I Freeform er Reyes forgjengeren. Bør rettes i GAME_BIBLE.
2. **UKESAKER utfall E** («Tatt», natt 4–5): porten sier nei før natt 8 [K: `s47.loop.WeekCurveGates` er 1 i `P/S47WeekCurve.cpp:23`], men Tom 27. nov: «Ignorer nekt før natt 8». E er mulig fra natt 5 ved skjulet (gren `claude/weekcase-e-20261127`, ikke levert ennå; cvar `s47.loop.WeekCaseEarlyTake`, unntak bare ved skjulet, fortsatt via `FS47Taken::Gate`). Kommentaren i `H/S47Taken.h:58` sier «0 by default» og er utdatert.
3. **HIVE.md** sier «av som standard». Koden har `s47.alien.Hive 1` [K, via SA].
4. **Lost-nights** (`H/S47LostNights.h`) er webkode fra Story-tiden. Om den kjører i Freeform er ikke kontrollert. Historien bruker bare tråden (betjentens tapte tid i oktober 1985), ikke koden.
5. **Bestillingen antok at kameraopptak ikke fantes.** Det finnes alt: `S47CameraMoment` og `S47Shot` ([08](08_NOKKELSCENER.md#dette-finnes-allerede)). `S47DirectorCam` er editorens frie kamera.

## Nye mekanikker og nytt innhold

Sortert etter viktighet for historien. **S** er en dag eller mindre, **M** to til fire dager, **L** mer enn det.

| # | Hva | Type | Str. | Natt | Vever inn |
|---|---|---|---|---|---|
| 1 | **Spenningsmåleren og nattradene** (FORSLAG skive 1) | NY-M | S | Alle | `FS47Rhythm`, `Noticed`, `director.json` |
| 2 | **Løfter som holdes** (FORSLAG skive 2): CROSSTALK-sirkelen reserverer handlingen på stedet | NY-M | M | 9, 17 | `S47EventsWait`, Hive `SetActPlace`, CROSSTALK |
| 3 | **NPC-bortføring i synet:** lyset står over en annen, NPC-rutine, presentasjonen på NPC, `Vanish` etterpå. Følger portens nattregler for NPC | NY-M + NY-I | M | 17 | `FS47Taken` (`BeginOver`), `S47UfoPresentation`, `FS47Townsfolk::Vanish`, `S47Witness` |
| 4 | **Landet fartøy med figurer i uke 2:** flyttes til Saucer Rock (Tom 27. nov), gjenbruk av sporets runde ting (J), to små og den høye ved det, avgang | NY-I + NY-M | M | 9 | `S47Grade` (kroppen), `landing`, `FS47SmallOne`, `FS47TallOne`, `S47FieldChase` |
| 5 | **Hierarki-reglene:** små avbryter jakt når lederen er nær, og stanser når den kommer ut | NY-M | S | 9, 12, 26, 29 | `FS47SmallOne`, `FS47TallOne`, `S47AlienProfile` (`Hold`) |
| 6 | **GLANCE-laget:** tegn-id, kostnad, «sett før», 60°-regel, dybdeskarphet | NY-M | M | Startsett på 11 netter, flere ved behov | `S47CameraMoment`, `S47Shot`, `S47ArrayShot`, `camera_snap` i skripter, skripteditoren, spenningsmåleren |
| 7 | **Spillertriggere** (FORSLAG skive 5): `lamp_off`, `looked_away`, `still_for`, `door_shut_behind` og rombokser | NY-M | M | 12, 15, 26, 28 | `S47Script` triggere, `SS47ScriptEditor` |
| 8 | **Kirka spillbar inne:** skip, skriftestol, tårn, sakristi, tre utganger etter byggeregelen | NY-I | M–L | 11, 12 | `S47WeekCase`-maskinen, `S47TownPeek`, Blender-byggløypa |
| 9 | **Radioutfall som forvarsel:** 1420 og walkie drukner 20–40 s før | NY-M | S | 6, 17, 19, 20 | `S47RadioShows`, `S47Omen`, Uro som forvarsel |
| 10 | **Saucer Rock-terreng:** einerkant, søkk, sporsett ved ringen | NY-I | M | 9, 13, 21, 24 | Høydedata, `S47Flora`, landingsringen |
| 11 | Dales bånd og Reyes' stemme (T6) | NY-I | M | 27 | `UsePhone`, Dale-stemmen (designet, ingen klon) |
| 12 | Varden betaler (T7): Nordic nær etter 02 på 026 | NY-M | S | 28 | `S47Cairn`, `scen_cairn`, `r6_photo` |
| 13 | Lappen i egen hånd og tellingen på hyttedøra (T8) | NY-M | S | Hver bortføring | `S47Taken` `SafeAt`, notatboka, linjehytta |
| 14 | Søke-logglinje for spilletesten | NY-M | S | 9, 17, 20 | `S47FieldChase` |
| 15 | Blitsen lader ikke nær fartøyet | NY-M | S | 9 | `S47CameraKit`, `S47GearFlicker` |
| 16 | Ward kan spørres (T4) | NY-M | S | 16, 25 | Ward-emner, SARO-KNOWS |
| 17 | Natt 30: rulleteksten etter avreisen, 47-linja (FORSLAG 1b og 7, TOM-1127-01) | NY-M | S–M | 30 | `CreditsDue`, `AgendaLeaveShow`, `LintText` |
| 18 | ROUTING 7 delt i to (T5) | NY-M | S | 15, 31 | `EarlyRoutingText`, `RoutingText` |
| 19 | Nye replikker: Earl, betjenten, Marlene, Dale (ca. 15 linjer) | NY-I | S | 6, 11, 16, 17, 21, 25 | Tekstkøen, stemmebankene |
| 20 | Skyggekort i motellets gangvei, kalv for viltkameraet, krabbe med bør | NY-I | S hver | 4, 7, 22 | `S47TrailCamera`, `S47RoadGlimpse` |

### De ti viktigste

1. Spenningsmåleren og nattradene (S)
2. Løfter som holdes (M)
3. NPC-bortføring i synet (M)
4. Landet fartøy med figurer i uke 2 (M)
5. Hierarki-reglene (S)
6. GLANCE-laget (M)
7. Spillertriggere (M)
8. Kirka spillbar inne (M–L)
9. Radioutfall som forvarsel (S)
10. Saucer Rock-terreng (M)

## Avklart med Tom 27. november

1. **Betjenten bortføres natt 17:** ja.
2. **Kan spilleren redde ham for én natt:** nei. Han tas alltid den natta. Vitneutfallene beholdes ([08](08_NOKKELSCENER.md#scene-1-vitne-til-en-bortføring)).
3. **Det landede fartøyet flyttes til Saucer Rock i uke 2:** ja.
4. **Plaza-kinoen med Skyggemannen er tilfluktssted natt 29:** ja, fast ([07](07_NETTER_21-30.md#natt-29-den-siste-vanlige-natta), [09](09_JAKT_OG_BORTFORING.md#full-jakt-natt-29)).
5. **Antall kameraovertakelser (GLANCE):** «så mange som trengs», ikke fast elleve. Spenningsmåleren budsjetterer per natt. De elleve plasserte er et startsett, og flere kan komme der et tegn må læres.
6. **«Ignorer nekt før natt 8»:** utfall E (bortføring natt 4–5 ved skjulet) skal være mulig. Mulig fra natt 5 ved skjulet (gren `weekcase-e`, ikke levert ennå).
