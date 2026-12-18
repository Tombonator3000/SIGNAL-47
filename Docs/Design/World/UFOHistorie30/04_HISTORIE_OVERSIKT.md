# 04 Historien på én side

**Status:** Under arbeid. Designforslag. **Gjelder:** Freeform, nettene 1–30 og morgenen dag 31. **Sist kontrollert:** 28. november 2026.

## Spillerfantasi og moro

Tom 27. nov: «spillerfantasien er å være den som oppdager noe umulig, skaffer bevis og kommer seg hjem med det.» Og: «tenk som en film med scener som skal utspilles.» Hver natt er derfor én scene med ett bilde, ett valg og en følge. Hver natt gir minst én av tre former for moro:

- **Oppdagelse:** se noe rart, danne en teori, dra dit for å sjekke den.
- **Mestring under press:** lese terreng og figurenes bevegelser, velge hvor nær man tør å gå, finne veien ut når situasjonen endrer seg.
- **Innlevelse i UFO-skrekk:** radioen som svikter, en skikkelse ved et landet fartøy, valget om å løfte kameraet.

Tre regler binder måneden sammen:

1. Tegn lært tidlig kan brukes senere. Ingen tegn brukes mot spilleren før det er lært.
2. Faren finnes hver natt, og intensiteten varierer.
3. Et mislykket forsøk gir en ny situasjon, ikke et tap. En glippet nøkkelscene kommer én gang igjen, under verre forhold.

Og én regel for fortellingen: **telex, brev og Dale kan bekrefte, aldri avsløre.** Avsløringen skjer i mørket foran spilleren.

Hele sitatet står i [README](README.md#spillerfantasi-og-moro-designkjernen). Prøven per natt står i [10](10_KONTROLL.md#prøven-med-toms-tre-spørsmål).

## Hovedmysteriet

**Det spilleren skal finne ut:** hva som skjedde med Reyes og Mara Ortiz natta 13. april, og hvorfor arrayet peker på noe uten at noen har sendt det dit.

**Svaret, slik spillet viser det uten å si det:**

- Et lag gjør samme jobb som spilleren: observerer, tar prøver, registrerer.
- De leter etter noe som ble igjen i 1947.
- Arrayet hører dem lete. Derfor er opptakene verdt noe for begge sider, og for MERIDIAN, som henter originalene over Wards hode.
- Reyes skjønte mønsteret. På båndet tok han opp Baca-vindmølla ved mølla og leste inn sted og tid ved varden kl. 02:14 natta 13.–14. april. Kl. 03:10 ringte han Dale og spilte båndet. Så stoppet tellingen hans på tre.
- Ortiz kom aldri fram. Vogn 23 står fortsatt der hun ble borte.
- Spilleren følger Reyes' spor og blir neste i rekka.

Spillet sier aldri hva de er eller hva de vil [D: ALIEN_AGENDA]. Spilleren kan forstå **hvordan de arbeider**: hvem som ser, hvem som tar og hvem som bestemmer. Det er nok til å ta valg.

## Personlig innsats

Spilleren risikerer fire ting som vokser uke for uke:

1. **Bevisene:** bildene, båndene og originalene i permen. Den bleke kan ta filmen (natt 12). Krabben kan ta det spilleren har beholdt (natt 23), og det må hentes der laget leter (natt 24).
2. **Tryggheten på SARO:** lyset som følger bilen hjem, snur ved porten til og med natt 14. Natt 15 gjør det ikke.
3. **Tiden og kroppen:** tapt tid, utstyr som blir liggende, og tellingen. Den tredje bortføringen gir utfallet Gone morgenen etter [K: `H/S47Predecessor.h:56`, `P/S47Predecessor.cpp:186`]. Merkene på dørkarmen inn til kontrollrommet på SARO viser hvor nær spilleren er, ved siden av Reyes' tre på linjehytta.
4. **Menneskene i Caliche:** bensinstasjonsmannen, som solgte spilleren kamerautstyr natt 4 (én ting for ukepengene, to for den som har låvebildet; våt sjekk gir ett kjøp på kreditt), og Marlene, som skriver ned lysene og ser det samme som spilleren.

## Fire akter og vendepunktene

| Uke | Tittel (FORSLAG 3.1) | Spørsmålet | Vendepunkt |
|---|---|---|---|
| 1 (n. 1–7) | Noe er galt med jobben | Er det noe der ute? | **Natt 1:** skålene snur seg mens spilleren ser på. **Natt 5, skjulet:** noe stort er låst inne, og det er ikke et dyr. En tone ingen forklarer |
| 2 (n. 8–14) | Noe er der ute | Hvem er de, og hva gjør de? | **Natt 9, Saucer Rock:** tonen, og to stanser når en tredje kommer ut. **Natt 12, kirka:** jakten brytes når lederen kommer. **Natt 14:** et håndavtrykk høyt på kontrollromsvinduet |
| 3 (n. 15–21) | Det vet om deg | Hva vil de med meg? | **Natt 15 (midtpunktet):** lyset snur ikke ved porten. **Dag 16:** ROUTING 7, «og mens du satt der, solgte de deg». **Natt 17:** spilleren ser bensinstasjonsmannen bli tatt. **Natt 20:** det samme lyset står over spilleren |
| 4 (n. 22–30) | Det kommer for å hente | Hva gjør jeg med det jeg vet? | **Natt 22, rom 6:** Reyes' kort. **Natt 26, antennefeltet.** **Natt 28, varden:** observatøren nær. **Natt 29: alt er tapt.** **Natt 30:** de drar, og spilleren velger mellom beviset og det laget kom for |

### Midtpunktet (natt 15 og dag 16)

Et filmmidtpunkt er ett bilde. Natt 9–14 følger et svakt lys bilen hjem og snur ved SARO-porten. Natt 15 snur det ikke. Det glir over gjerdet og stopper utenfor kontrollromsvinduet. Samme natt snur regelen: bortføring under tak er mulig fra natt 15 [D].

Telexen kommer **etter** at hjemmet er brutt: ROUTING 7 morgenen dag 16 sier rett ut at det finnes en menneskelig kontrakt over Wards kontor, og at den henter originaler [K: `P/S47CasesWard.cpp:308–347`]. I koden kommer telexen kl. 08:00 dag 16 med standardinnstillingen `s47.story.Routing16=1`. Verdien 0 gir den eldre varianten på dag 15 [K: `P/S47CasesWard.cpp`, `EarlyRoutingDue`].

### Alt er tapt (natt 29)

Spilleren mister ingenting som avgjør slutten (Tom 25. nov), men står alene. Earl går til død luft. Byen er mørk, bare Plaza lyser. Ved vogn 23 går frontlysene på av seg selv når spilleren er 40 m unna og klokka er over 23:00. Dale forsvinner midt i en setning i det samme minuttet (utløst av ankomsten etter 23:00), og den høye går ut av mørket. Er spilleren tatt natt 28, er natt 29 skremsel med pris: den høye tar det spilleren holder (kamera eller film), og frontlysene på vogna slukker for godt. Se [07](07_NETTER_21-30.md#natt-29-alt-er-tapt).

### Slutten

Dag 30 kommer Wards brev med ett av fem utfall [K, via SA]. Utfallet avgjør hva laget tar med seg natt 30 [D: Tom 27. nov, svar 3]:

| Utfall | Hva laget kommer for natt 30 | Hva spilleren kan gjøre |
|---|---|---|
| **Stays** | Originalene i permen | Holde arkivdøra, flytte permen, eller la dem ta og gå på taket for bildet |
| **KnowsEnough** | Permen og kortene fra rom 6, eller notatboka | Være der først, eller ta notatboka med ut |
| **ClosedOriginals / ClosedNothing** | Det som er igjen før stasjonen stenger | Ta bildet. Det er det eneste som blir igjen |
| **Gone** | Ingen natt 30 for denne operatøren | Gone kommer morgenen etter den tredje bortføringen, ikke på dag 30 [K: `P/S47Predecessor.cpp:914`]. Reprieve «Not yet» gir nettene tilbake [D: GAME_BIBLE]. Brevet går til neste operatør [K] |

**Foreslått detaljregi for toppen natt 30** (forslag 3.4. Se [STATUS](../../../Active/STATUS.md) for hva som er levert):

- Strømmen går. Arrayet snur seg selv, uten GLANCE, som natt 1.
- Lysene samles over skålene. Det laget kom for, lyser i arkivvinduet.
- Bæreren står over skålene i **47 sekunder**. Tonen holder. Alle klokker stopper, også klokka fra bensinstasjonsmannen, som begynte å gå under lyset natt 17. Det er den eneste gangen tallet 47 står i spillet [D: Tom 27. nov]. «1947» teller ikke.
- **Valget:** taket for månedens skarpe bilde, eller arkivet for å holde døra. Ikke begge. Valget finnes i alle utfall unntatt Gone ([07](07_NETTER_21-30.md#natt-30-de-drar)). På arkivdøra prøver krabben håndtaket to ganger, hardere andre gang, og slipper når bæreren stiger etter 47 sekunder. Arkivvinduet vender mot skålene. Begge hender på håndtaket holder døra. Den som holder med én hånd, kan holde kameraet mot glasset med den andre, men døra gir etter ved andre forsøk, og bildet blir uten zoom, uten blits, uskarpt og med eget speilbilde i ruta. Samme regel som natt 23. Blitsen lader ikke nær fartøyet (Dale: «Never near it», natt 5; sett natt 9). Hviler porten natt 30 (tatt natt 29), tar laget det de kom for i arkivet uansett valg, og bare bildet fra taket blir igjen.
- Så er det stille til daggry. I mørkerommet fremkaller spilleren. **Sluttbildet er spillerens eget fotografi i badet:** det skarpe fra taket, eller det uskarpe gjennom arkivglasset med speilbildet. Dale og Earl kommer som lyd mens bildet framkalles: telefonen i gangen, radioen svakt fra kontrollrommet. Det er slutten.
- Rulleteksten ruller når spilleren går ut i morgenlyset [D: FORSLAG skive 1b]. Printeren er stikket.

**Stikket morgenen etter rulleteksten:** når spilleren er tilbake etter Continue, starter printeren på SARO av seg selv fra kl. 08 dagen etter rulleteksten og skriver ROUTING 7 punkt 4 som telex (koden: `Part4AfterCreditsDue`, `Today > CreditsOn` og kl. ≥ 08 [K: `P/S47CasesWard.cpp` og `P/S47Predecessor.cpp`]): nettene 1.–13. april ble «hentet i sin helhet fra operatøren før» [F: T5]. Spilleren skjønner at MERIDIAN visste om Reyes, og at kontrakten var et kjøp. Hva laget er, sies fortsatt ikke. Med standardinnstillingen `s47.story.Part4After=1` kan rulleteksten gå før punkt 4. Den eldre rekkefølgen kan brukes med verdien 0 [K: `P/S47Predecessor.cpp`, `CreditsWaitForPart4`].

## Den røde tråden: tegn som brukes igjen

Det spilleren lærer som vitne, skal redde dem senere. Åtte tegn bærer måneden. Ingen av dem brukes mot spilleren før det er lært ([09](09_JAKT_OG_BORTFORING.md#2-hva-det-spilleren-lærte-gjør-nå)).

> Tegnporten: hver bortføring, ute og inne, krever at et lært tegn kom i samme møte. Hvilen (to netter) og lærenatta stenger den uansett.

| Tegn | Lært (reserve) | Brukt | Hvordan det hjelper |
|---|---|---|---|
| Radioen drukner før noe kommer (1420 og jevnt sus på walkien) | Natt 6 (Earl natt 7) | Natt 8, 16, 17, 18, 19, 23, 24, 25, 30 | Et forsprang. Noe kommer alltid innen 40 s |
| **Tonen: lederen er her. De små stanser, men lederen kan ta. Ser den høye deg etter tonen (trykket), er du dens.** «De små» er alle lagets lavere figurer (små, bleke, droner). Den høyes «merket deg» er trykket i ørene: romlyden dempes, og spilleren hører sin egen pust | Hørt natt 5 (åpner ingen port), forstått natt 9 eller 12 (reserve natt 15) | Natt 12, 15, 26, 29, 30 | Et kort vindu mot de små, og et varsel om lederen |
| Dronen lyser hvitt og går: den bleke kommer | Natt 10 (uke 2), eller natt 11 i AGAIN-versjonen | Natt 12, 13, 16, 27, 28 | Bryt sikten med en gang |
| Stirreregelen: den bleke står stille så lenge du ser på den, og kommer nærmere når du ser bort | Natt 19 (telefonen kl. 03:10 er bortvendingen) | Natt 28, 29 | Hold blikket, gå baklengs |
| Krabben kommer for ting | Natt 23 | Natt 24, 30 | Vite hva den vil ha, og hvor det ligger |
| Lyset står over stedet før det går | Natt 17 (Darlene 18, Dale 19), virker fra 18 | Natt 20 (første gjenkjennelse), 24, 30 | Vegg, avstand eller vente det ut [K: `H/S47Taken.h:52–55`] |
| Terrenget ved Saucer Rock | Natt 7, 9, 13 | Natt 24 | Den kjente omveien |
| Lagets lys går rundt cryptidene | Natt 22 | Natt 29 | Kinoen som ly |

**Tre klokkeslett er bevisste motiver:** 23:40 er bensinstasjonsmannens klokke (4, 16, 17, 21, 30), 02:14 er lagets minutt (viltkameraet og arrayloggen natt 4, stempelet «02:14, 14. april» på båndet natt 27) og 03:10 er Dales time, da Reyes ringte ham siste gang (19, 27). Ingen andre scener bruker dem.

**Stillheten har én betydning.** Full stillhet (Oz) er bare sekund 0 i store natt og lyset som står over. Hver store natt-runde har sin egen lyd: natt 2 stillheten, natt 13 vinden som stopper, natt 16 klangen fra skålene (alle skålene snur mot Caliche, og stålet ringer lavt; drukningen 23:40 går foran som tegnet) og natt 25 lyset som leter, med et lavt surr. Den høyes merket er trykket i ørene, ikke stillhet.

Første gang et tegn vises, kan spillet ta blikket et øyeblikk (GLANCE, [08](08_NOKKELSCENER.md#glance-når-spillet-tar-blikket)) eller skrive en LEARNED-rad i notatboka. Neste gang må spilleren se det selv.

## Personene og buene

| Person | Buen | Scenene |
|---|---|---|
| **Dale** (walkie og telefon) | Stiv → sårbar → borte → i live | Natt 1 «tell me they are still». Natt 6 kjenner han igjen lyden og nevner båndet han spilte én gang. Natt 19 kl. 03:10 «Read me the sky». Natt 27 båndet. Natt 29 forsvinner han midt i en setning, når spilleren kommer fram til vogna. Han bekrefter, men avslører aldri hva som kommer. Natt 30 ringer han mens bildet framkalles |
| **Bensinstasjonsmannen** | Spøker → redd → tatt → tom | Natt 4 klokka på 23:40 og «Don't stand under 'em». Natt 16 på 1420, «I close at ten». Natt 17 tatt. Natt 21 gir han spilleren klokka, som går igjen. Natt 30 stopper den i 47 s |
| **Marlene** (natt) og **Darlene** (dag) | Den som skriver ned → det andre vitnet | Natt 11 servietten. Natt 17 blikket gjennom glasset. Dag 18 Darlene ringer med søsterens minutt (én gang). Natt 21 ringer Marlene fra huset før vakta, kl. 18, med lista som peker på rom 6. Ved disken får hun samme observasjon fra motellets nattevakt på telefon |
| **Reyes** | Fravær → en venn av Dale | Kortene natt 22, båndet natt 27 (han sier «Dale» én gang), tellingen på tre |
| **Ward og inspektøren** | Telex → har stått der du sov | Dag 16 ROUTING 7. Natt 25 har inspektøren vært på SARO, og Dale vet ikke hvem. Natt 29 kommer Wards brev dagen etter. Ward er bare telex og brev |
| **Earl** (1420) | Stemmen i bilen → borte → tilbake | Natt 6 drukner han. Natt 29 død luft. Natt 30 «Still here, folks» |
| **Ortiz** | Et ark → en bil som venter | Natt 18 «UNIT 23 — not returned». Natt 25 lyser det over vogna. Natt 29 frontlysene |

## Hva som er fast, og hva som varierer

- **Fast** (nattryggraden, [10 #21](10_KONTROLL.md#nye-mekanikker-og-nytt-innhold)): hver natt har én ledehendelse, ett TONIGHT-kort («STED · klokkeslett · ett verb», to spor på de rolige nettene 14, 21, 25 og 27), én regel og én glipp. En glippet hendelse kommer igjen én gang, verre. NOW-raden sier hva og når, for eksempel «NOT SEEN · again tomorrow», og den kvelden har TONIGHT-kortet første linje «AGAIN». Et utløpt spor kan stå som «NOT SEEN · … · gone» uten AGAIN-kort. Kirka natt 12 og avtrykket natt 14 har heller ingen ny scene. Natt 19 gir ett nytt forsøk fra natt 14. Er ett spor fullført, kommer det andre igjen. Er ingen fullført, kommer det sist forsøkte igjen, ellers låsen. Start eller sperret forsøk på låsearbeidet teller. På linjehytta teller et lest merke. Ett eller to leste merker blir i notatboka. Vis hvilket spor som kommer igjen og, ved to glipp, hvilket som er borte. Nøkkelnettene er:
  - natt 1
  - store natt (2 eller 3, stillheten), og runde 1–3 natt 13 (sett fra marken, vinden stopper), 16 (hørt i antennefeltet, klangen fra skålene etter drukningen) og 25 (lyset som leter rundt vogna, lavt surr)
  - ukesakene natt 5, 12, 18 og 26
  - midtpunktet 15
  - vitnet 17
  - lyset over spilleren 20
  - rom 6 (22)
  - varden 28
  - alt er tapt 29
  - finalen 30
- **Lovet:** det som er meldt, venter på spilleren (d228).
- **Varierer:** resten. The Hive og frøet velger [K]. Hive kan også sende lederen når en jakt varer (03 regel 6). Hver natt har likevel én funksjon i historien, se [10](10_KONTROLL.md#per-natt-funksjon-og-poeng-å-slå).
