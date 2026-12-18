# 08 Nøkkelscener

**Status:** Under arbeid. Designforslag. **Gjelder:** natt 17 (vitne til en bortføring), natt 9 (fotografere et landet fartøy) og blikkbeaten GLANCE. **Sist kontrollert:** 27. november 2026.

**To faste setninger som gjelder begge scenene** ([09](09_JAKT_OG_BORTFORING.md#kjerne-og-unntak)):
- Tegnporten: hver bortføring, ute og inne, krever at et lært tegn kom i samme møte. Hvilen (to netter) og lærenatta stenger den uansett.
- Tonen: lederen er her. De små stanser, men lederen kan ta. Ser den høye deg etter tonen (trykket), er du dens.

---

## Scene 1: Vitne til en bortføring

**Natt 17. Bensinstasjonen i Caliche.** Den som tas, er bensinstasjonsmannen (`attendant` [K: `H/S47Townsfolk.h:8`]). Han mistet tid 19. oktober 1985 [D: `H/S47LostNights.h`, webkode, ikke kontrollert for Freeform]. Laget kommer tilbake til den som er tatt før [F]. Det er grunnen til at det er ham. (`Refind` i koden er noe annet: et søk etter en spiller en kropp mistet av syne [K: `H/S47AlienProfile.h:84`].)

**Logline:** spilleren ser en mann de har snakket med, gå ut under et lys som står stille, og så er plassen tom.
**Bildet:** han på den åpne plassen med klokka løftet mot lyset som står stille, og Marlene i dinervinduet som ser det samme.
**Regelen i natt:** lyset står over før det tar.

**Forarbeid:**
- Natt 4 selger han spilleren én ting for ukepengene (to for den som har låvebildet; våt sjekk gir ett kjøp på kreditt): blits, zoom eller film. Klokka hans står på 23:40: «Quit on me last fall.» Datoen stiller han for hånd hver morgen: «Date still works. Hands won't.» Han ber spilleren ikke stå under lysene [F].
- Natt 11 skriver Marlene klokkeslett for lys på en serviett på dineren ved siden av [F].
- Natt 16 ringer han inn til Earl om klokka som har stoppet igjen, og sier «I close at ten» [F]. Det er kroken.
- Spilleren som ikke vet noe, får Dales linje kl. 21 om lysene som blinker på bensinstasjonen, og kan komme over scenen ved å være i byen etter 22.
- Ingen annen i byen forsvinner nettene 10–16, og han tas med tvungen `Vanish` [NY-M, S: 10 #25].

### Beat for beat

| # | Beat | Hva spilleren merker | Mekanikk |
|---|---|---|---|
| 1 | **Oppdage** | 1420 drukner i bærebølgen i 6–8 s (tegnet fra natt 6). Lysrørene under pumpetaket blafrer. Hundene i byen tier | `S47Omen`, `dogs_hush` [K]; radioutfall [NY-M, S] |
| 2 | **Finne sikt** | Han snur skiltet til CLOSED og låser. Tre steder å se fra, se under | Stedet [K], plassering [F] |
| 3 | **Lyset står over** | Et svakt lys står stille over pumpene. Det lyser ikke ned. Det står bare. **GLANCE 8** tar blikket dit, bare før kameraet er løftet. Stillheten (Oz) faller over plassen. Tallene står i [09](09_JAKT_OG_BORTFORING.md#tall-for-byggerne) | `FS47Taken` sitt «lyset står over» [K: `H/S47Taken.h:52–55`], brukt på en annen person [NY-M, M] |
| 4 | **Klokka går** | Klokka på håndleddet hans, som har stått på 23:40 siden i fjor, begynner å tikke. 3 s: han stivner og ser på håndleddet. 5 s: han løfter klokka til øret og holder den der. 7 s: i stillheten hører spilleren tikkingen som den eneste lyden (miksen gjør den til en nærlyd, en filmfrihet som stillheten bærer). Gesten leses på 60 m. 9 s: han går ut på den åpne plassen bort fra taket, med klokka løftet mot lyset. Det er grunnen. Lyset begynner å gå mot ham. Natt 30 speiler det: hos ham gikk klokka, hos spilleren stopper den | Ny NPC-rutine og tikkelyd på håndleddet [NY-I, M] |
| 5 | **Den bleke venter** | I mørket bak ismaskinen står en blek skikkelse lavt og ser på ham, ikke på lyset | Den bleke [K], plassering [F] |
| 6 | **Bortført** | Lyset senker seg rundt ham. Lyden faller bort. Han løftes. Så er plassen tom | Presentasjonen fra `S47UfoPresentation` [K], på NPC [NY-I, M] |
| 7 | **Lyset svarer** | Høyt oppe blinker et kort lys én gang (Cosmic, sambandet) | `S47Exposed` sin kropp [K], som et kort svar [F] |
| 8 | **Den bleke rydder** | Den bleke går til stedet han sto, bøyer seg over bakken og snur hodet. Er spilleren synlig, ser den på spilleren | Feltjakt fra siste sted [K: `H/S47FieldChase.h`] |

### Tre steder å se fra

| Sted | Avstand | Bildet | Risiko |
|---|---|---|---|
| **Dinerparkeringen**, ved Marlenes vindu | 60 m | Med zoom: pumpetaket, skiltet og lyset. Godt landemerke (betaler mer [K: `H/S47PhotoLoop.h`]). I bakgrunnen, på mesaen bak byen, står en høy, stille skikkelse (Nordic), bare synlig på bildet. Når lyset senker seg, møtes blikkene til spilleren og Marlene gjennom glasset i 1 s, uten GLANCE | Lav. Marlene ser det også. Servietten hennes og bildet får samme minutt (bekreftelse [K: `H/S47Witness.h`]) |
| **Hjørnet ved verkstedporten** | 15 m | Han, lyset og den bleke i samme ramme. Nærbilde under 60 m av et nytt tegn: 4× [NY-M: 10 #29] | Høy. Den bleke ser spilleren ved beat 8. Når den spilleren, tar den filmen (#34), som i kirka natt 12. Porten er stengt, så ingen bortføring. Det beste beviset i måneden står på spill |
| **I bilen på veiskulderen** | 40 m | Uskarpt gjennom frontruta. Bilde fra bil i fart er ett trinn ned | Lav. Bilen kan kjøre, og `S47Taken` avviser bortføring mens man kjører [K: `P/S47Taken.cpp:195`, `:218`, `bDriving`] |

### Dokumentere eller gripe inn

Spilleren har 8–10 s mellom beat 3 og 6.

| Valg | Hva skjer | Kostnad |
|---|---|---|
| **Fotografere uten blits** | Det beste beviset i måneden: lyset over et menneske | Ingen straks. Bildet gjør spilleren valgt (trinn 2) |
| **Fotografere med blits** | Bedre bilde av den bleke | Den bleke jakter straks fra blitsens sted [K: `H/S47CameraKit.h:19–22`] |
| **Blinke med lys og tute** | Lyset stanser i 5 s. Han snur seg mot spilleren | Oppmerksomheten opp [K: `H/S47Attention.h`]. Hive blir dristigere |
| **Kjøre inn under taket** og åpne passasjerdøra | Han vil ikke inn. Lyset går ikke opp, og han tas uansett. Bilen og spilleren er nær nok til å bli sett | Den bleke har sett bilen. Spilleren er valgt (trinn 2) og får tegnene natt 19 sterkere [F] |
| **Se på og gjøre ingenting** | Han tas | Skyld. Darlenes ene samtale morgen 18 sier «She says your truck was there.» ([06](06_NETTER_11-20.md#natt-18-den-tomme-posten-ukesak-3)) |

**Han tas alltid natt 17 (Tom 27. nov).** Ingen handling redder ham, og det finnes ingen utsatt bortføring. Det spilleren velger, er hva de har med seg etterpå.
- Han er borte dag 18–20 og tilbake dag 21 kl. 08 [NY-M, S: 10 #25, `DaysAway` 3; i dag 2–4 dager, `P/S47Townsfolk.cpp:203`].
- Ukesak 3 får sin person.
- Han legger ingen lapp igjen. Natt 21 gir han spilleren klokka uten et ord, og det må stå alene.

### Følger

| For hvem | Hva som endres |
|---|---|
| **Bensinstasjonsmannen** | Borte dag 18–20. Kommer tilbake dag 21 og vil ikke si hvor. I kveldslyset ved pumpe 2 gir han spilleren klokka. Den begynte å gå under lyset, gikk til litt over midnatt (datoen sto på 14 fra morgenen, så vinduet viser 15), sto mens han var borte og går igjen nå. Han sier ingenting [F] |
| **Stedet** | Telleverket på pumpe 2 har gått ett hakk (SCENEFORSLAG «Pumpetallet») [F]. En rund, tørr flekk i duggen på betongen. Pærene under taket er svidd |
| **Byen** | De andre snakker om ham, og innringere på 1420 spør [K: `H/S47Townsfolk.h:16–17`]. Marlenes utsagn lagres som vitneutsagn [K: `H/S47Witness.h`]. Morgenen etter ringer Darlene SARO med det, én gang (dagvakt [K: `P/S47NpcTalk.cpp:183`]) |
| **Etterforskningen** | Ukesak 3 natt 18 [K: `H/S47WeekCasePost.h`]. Spillerens bilde og Marlenes utsagn fra samme natt gir bekreftelse og en liten bonus [K: `H/S47Witness.h`]. Biten «It stood over him first» |
| **Spilleren** | Trinn 2, valgt. `taught:over` settes ved beat 3, men porten er stengt for spilleren hele natt 17 og bruker tegnet først fra natt 18 [NY-M, S: 10 #22]. Natt 19 kommer tegnene på SARO. Natt 20 kommer lyset over spilleren |

**Glipp:** spilleren er ikke i byen. Da skjer det utenfor synet. Morgenen etter:
- Darlenes ene samtale (morgen 18, [06](06_NETTER_11-20.md#natt-18-den-tomme-posten-ukesak-3)) setter `taught:over` hvis spilleren tar telefonen. Samtalen er valgfri.
- Bensinstasjonen er stengt.
- Ukesak 3 går som planlagt.

Tegnet «lyset står over før det tar» er dermed fortsatt lært. Bare beviset og skylda er tapt. Natt 19 kl. 21:00 gjentar Dale det for den som heller ikke hørte Darlene ([06](06_NETTER_11-20.md#natt-19-du-er-neste), eneste reserve).

### Ordregel

Ingen tekst på skjermen bruker «taken». Bruk «went», «gone», «it came down on him», «he was not there».

---

## Scene 2: Fotografere et landet fartøy

**Natt 9. Saucer Rock.** Bygget på Toms eksempel, punkt for punkt.

**Logline:** du ligger i en tørr bekk og ser to små stanse når en høy kommer ut av et fartøy på bakken.
**Bildet:** to silhuetter med hodene senket mot en høyere, i motlyset fra fartøyet.

### Stedet

- Saucer Rock er en fjellknaus med en flat topp. Den er **høyden**.
- Mot sør faller en skråning ned til en **einerkant** (en lav rekke einer og pinjongfuru).
- Bak kanten ligger en åpen **flate**, der fartøyet lander.
- Et **søkk** (en tørr arroyo) går fra veien ved ferista opp til kanten av flaten.
- Vasket ved gruva er den lange veien rundt.
- Stedet finnes i katalogen (`saucer_rock`) [K]. Einerkanten og søkket må kontrolleres mot høydedataene, og kan trenge nytt terreng og planter [NY-I, M: 10 #10].
- Fartøyet har sitt eget utseende. Sporets runde ting (J, `S47Grade`) er en cryptid og brukes ikke [NY-I: 10 #4]. Landingen ved Saucer Rock er ikke bygget. Uten den skjer ikke scenen.

### Beat for beat

| # | Toms punkt | Hva spilleren gjør | Mekanikk |
|---|---|---|---|
| 1 | **Følge tegn** | CROSSTALK-sirkelen fra natt 8, kuenes hoder, eller 1420 som drukner. Spilleren kjører ut | CROSSTALK [K], `cattle_ring` [K], løftet holdes (FORSLAG skive 2) |
| 2 | **Lyset synker bak skogkanten** | Til fots ser spilleren et lys synke sakte bak einerkanten. **GLANCE 4** (1 s, bare første gang). Fra bilen bare lyden | `landing` [K: `director.json`], flyttet til Saucer Rock [F] |
| 3 | **Fra høyden: silhuetten** | Opp på knausen. Med zoomlinsen (50–135 mm) fotograferer spilleren fartøyets omriss mot gløden og dokumenterer landingen. På knausen bak flaten står en høy, stille skikkelse (Nordic), bare synlig med zoom | Zoom [K: `H/S47CameraKit.h:12–17`], landemerke [K: `H/S47PhotoLoop.h`] |
| 4 | **Langs søkket** | Ned igjen og inn i arroyoen, lavt og med lykta av. Søkket skjuler til 40–50 m fra flaten | Sniking [K: `H/S47Sneak.h`], sikt [K: `H/S47FieldChase.h`] |
| 5 | **To stanser når en tredje kommer** | To små måler bakken med noe som lyser svakt. **Tonen** (hørt ved skjulet natt 5). En høyere skikkelse kommer ut av fartøyet. De to stanser, senker hodet og går et skritt bakover i 4–6 s | Positur og tilstand [NY-M, S: [03](03_HIERARKI_I_SPILL.md#5-regler-som-holder-hierarkiet-sammen) regel 7]. Tonen [NY-I, S: 10 #32] |
| 6 | **Det nærmeste bildet** | Fra enden av søkket fanger rammen alle tre. Det er sporet om hvem som bestemmer. Veien tilbake er nå lengst | Fotokarakter etter størrelse i rammen [K: `H/S47CameraKit.h:15–17`] |
| 7 | **En reagerer på bevegelse** | Når spilleren reiser seg eller lyser, merker en av de små det: hodet snur, et tørt klikk, 1 s stillstand. Så går den til stedet spilleren sist var synlig | Varseltrinnet [NY-M, M: 10 #27]. Feltjakt: siste sted, letering, gir opp [K: `H/S47FieldChase.h`] |
| 8 | **Tre valg** | Trekke seg tidlig. Bryte sikten langs einerkanten og gå rundt. Eller ligge stille og vente til den har passert, og ta bildet | Huk, stillhet og lykt av gir mindre rekkevidde [K] |
| 8b | **Den høye ser langs kanten** | I tonen snur den høye hodet langsomt langs einerkanten, forbi søkket der spilleren ligger. Den stopper ikke. Natt 10 i mørkerommet viser nærbildet: hodet er vendt mot kameraet | Positur [NY-M, S: 10 #5] |
| 9 | **Det letter** | Når den høye har gått inn igjen, letter fartøyet. Den som har ventet med kameraet oppe, får det i søkeren akkurat idet det stiger | Avgangen [F], gjenbruk av lys og lyd fra `landing` [K]. På vei hjem følger et lys bilen og snur ved SARO-porten [NY-M, S: 10 #33] |

### Kameraet

- 36 frie rammer per natt [K: `H/S47Album.h`].
- Zoom: hold høyre museknapp eller LT, og hjulet går mellom 50 og 135 mm. Siktet går tregere og rister litt [K].
- **Blits:** F med kameraet oppe. Den lyser opp det nære mørket, men gir spilleren bort straks [K: `H/S47CameraKit.h:19–22`].
- **Nytt [NY-M, S: 10 #15]:** innen 30 m av fartøyet lader ikke blitsen. Regelen betaler natt 30, når blitsen ikke lader under bæreren. Lampa blinker og pipelyden faller. Det er Nope-grepet ([02](02_KILDER_OG_SCENER.md#2-filmene)): instrumentene svikter nær det, men det mekaniske kameraet virker. Da må spilleren ta nærbildet med fartøyets egen glød.
- Lyset på bildet: fartøyets glød gir motlys. Figurene blir silhuetter med en lys kant. Det er nok til positur, ikke til ansikter.
- Mørkerommet: fremkalles neste dag med døra lukket og rødt lys [K: `H/S47Darkroom.h`].

### Hva bildet avslører

| Bilde | Avstand | Viser | Betyr for spilleren |
|---|---|---|---|
| Silhuetten fra høyden | 250–400 m (1×) | Fartøyets form og Saucer Rock i rammen | **Hvor** det landet. Grunn til å komme tilbake |
| Fra midt i søkket | 80–120 m (2×) | Tre figurer og lys | **Hvor mange** |
| Nærbildet | 40–50 m (4×, nytt tegn) | To med hodet senket mot en høyere | **Hvem som bestemmer.** Saksbrettet spør «Who do they stop for?» |
| Avgangen | Variabel | Lys i en stripe, fartøyet halvt ute av rammen | Det klassiske bildet. Betaler som et sterkt glimt |
| Det uklare | Alle | Bevegelsesuskarphet | Spilleren lærte likevel hvilken vei skikkelsen gikk og når den reagerte |

### Oppdaget før eller etter bildet

| Når | Hva skjer | Følge |
|---|---|---|
| **Før** | Den lille går mot siste sted. Den høye går inn, og fartøyet letter tidlig. Hive blir forsiktig («sett») [K: HIVE] | Ingen nærbilde. Ringen og fire merker står neste dag. Spilleren prøver en annen vei neste gang (Toms regel 3) |
| **Etter, uten blits** | Spilleren har bildet, men har lengst vei hjem | Jakt gjennom søkket eller vasket. Valgt (trinn 2) |
| **Etter, med blits** | Alle ser blitsen. Den lille jakter og den høye ser selv | Valgt. Natt 10: dronen melder, og den bleke kommer hvis spilleren blir stående (`Refind`) |
| **Nådd på veien ut** | Ingen bortføring natt 9: tonen læres i natt, og de små tar aldri en person (tegnporten [NY-M, S: 10 #22]). Den lille river kameraet ut av hånda, og det blir liggende i søkket [F] | Filmen er der, men når fartøyet letter, får kameraet lyset, og de tre siste rammene er tåket [NY-M, S]. Det var nærbildet spilleren risikerte. Bildet fra høyden lenger fram på rullen er helt. Kameraet hentes om dagen |

### Veien ut

- **Hovedveien:** tilbake langs søkket til bilen ved ferista. Den er kortest, men går gjennom den lilles leteområde.
- **Omveien:** langs einerkanten mot vest og rundt knausen. Den bryter sikten tidlig.
- **Den lange:** ned vasket mot gruva. Den er trygg, men bilen må hentes.
- Alle tre fungerer begge veier (AGENTS-regelen).

### Neste natt

- Et grovt bilde er grunn til å komme tilbake (natt 13 for sporene i dagslys).
- Glipp: fartøyet lander én gang til natt 10, ved vanntanken, på åpen mark uten søkk [NY-M, M: 10 #31].
- Nærbildet gir teorien som brukes natt 12 i kirka og natt 26 på antennefeltet: når den tredje kommer, stanser de andre i noen sekunder.

---

## GLANCE: når spillet tar blikket

Tom 27. nov: «nøkkel scener: der spillet tar over kamera og viser noe, enten en snapp zoom mot arrays, zoom mot omrisset av skygger på sidene av en vegg, etc som et ledd for at spillere faktisk får med seg ting og kan veldig øke uro».

### Dette finnes allerede

Mekanikken finnes, men den er ikke samlet eller budsjettert:

- **`S47CameraMoment`** [K: `H/S47CameraMoment.h:7–23`]. Bildet smekker mot et punkt i 0,6–2,5 s, holder og glir tilbake. Spilleren går og snur seg under (bare det som tegnes tas). Den brukes av `camera_snap`-beaten i hendelsesskriptene (`eyes_window`, `beam_figure`, `dish_lights`). Innstillingen «Camera moments» slår den av (`US47Flow::bCameraMoments` [K: `H/S47Flow.h:129`]). «Head motion and bumps» av gir halv zoom og ingen risting. Den brukes ikke i bilen, og bare én om gangen.
- **`S47Shot`** [K: `H/S47Shot.h`]: et regissert bilde fra eget øye (shot beat, Tom 11. nov), med samme innstillinger.
- **`S47ArrayShot`** [K: `H/S47ArrayShot.h:9–14`]: kameraet tas til kontrollromsvinduet når skålene snur. I dag er den bundet til Story-prologens 02:15.
- **Merk:** `s47.photo.OwnFind` (Tom 20. nov) tok bort snappet i fire fotomomenter, så funnet er spillerens [K: `H/S47PhotoOwn.h:6`]. GLANCE skal respektere det. Den viser **tegnet**, aldri motivet spilleren skal fotografere.

### Bildetypene

| Type | Hvordan | Varighet | Brukes til |
|---|---|---|---|
| **Snapp-zoom** | Rask vending og FOV 70 → 40 | 0,25 inn, 1,0–1,2 hold, 0,9 ut | Noe lite og langt unna (skålen som står feil) |
| **Skyv** | Langsom vending og FOV 70 → 55 | 1,5–2 s | Noe stort som skjer (skålene som snur, lyset over pumpene) |
| **Dybdeskarphet** | Skarpheten flyttes fra nært til fjernt, FOV uendret | 1,5 s | En figur som har stått der hele tiden (Nordic ved varden) |
| **FOV-støt** | Kort innsnevring på 10 % uten vending | 0,4 s | En lyd bak spilleren eller en dør som smeller |
| **Hodevend** | Liten vending på 20–40°, FOV uendret | 0,8 s | Noe i kanten av synet (den bleke ved lyskjeglen, skyggen på veggkanten) |

Dybdeskarphet trenger et dybdetrinn i `ViewLayer` [NY-M, S–M]. De andre finnes i `FS47CameraSnap` (Fov, In, Hold, Out, Shake) [K].

### Lyden

| Bildetype | Lyd |
|---|---|
| Snapp-zoom | Ett SIDEBAND FLARES-stikk, høyst ett per hendelse [K: `H/S47Sideband.h`] |
| Skyv | Ingen stikk. Romlyden dempes, og kildens egen lyd står fram. Full stillhet (Oz) bare når tegnet er store natt eller lyset som står over (natt 2, 17). Ikke tonen: den betyr at lederen er her og kan ta. Ikke trykket: det betyr at den høye har merket spilleren |
| Dybdeskarphet | Ingenting. Stillheten er grepet |
| FOV-støt | Lyden som utløste det |
| Hodevend | Radioen faller ut i 1 s. Walkien brukes ikke, den har bare én betydning (jevnt sus når radioen drukner) [NY-M, S: radioutfall] |

### Reglene

1. **Sjelden:** høyst én per natt i startsettet (budsjettet kan gi flere). Ingen natt 3, 4, 6–8, 11, 13, 14, 16, 18–21, 23–25, 27, 29 og 30. Natt 6 lærer et lydtegn og får LEARNED-raden i stedet [NY-M, S: 10 #40].
2. **Budsjettert av spenningsmåleren:** en GLANCE koster 3 poeng (som et glimt) og kommer bare i oppbyggings- eller toppfasen, aldri i hvile eller bakscene (FORSLAG 2.1 C) [NY-M, S: krever skive 1]. Antallet er ikke fastlagt (Tom 27. nov: «så mange som trengs»). Budsjettet per natt styrer, og flere kan legges til der et tegn må læres.
3. **Aldri i bilen** og aldri når den kan koste livet: ikke under jakt, ikke når lyset står over spilleren, ikke på en stige eller kant. `S47CameraMoment` avviser allerede bilen [K].
4. **Kan slås av:** «Camera moments» av gir bare lyden. «Head motion and bumps» av gir halv zoom [K].
5. **Aldri to ganger for samme ting.** Hvert tegn har en id i lagringen (`glance_seen:<tegn>`) [NY-M, S].
6. **Den første gangen lærer tegnet.** Den andre gangen kommer uten GLANCE. Det er gjenkjennelsen som er belønningen.
7. **Bare når spilleren omtrent ser dit:** innen 60° av blikket. Ellers bare lyden. Ingen vending på 180°.
8. **Aldri på et fotomotiv mens kameraet er oppe** (OwnFind). GLANCE viser tegnet før spilleren løfter kameraet. Etter GLANCE er det spillerens eget funn å ta bildet.
9. **Aldri over Dale-tale** eller annen tekst. Tekstkøen holder resten tilbake til GLANCE er ferdig [NY-M, S–M: 10 #44].

### Startsettet (elleve plassert)

Tabellen er et startsett. Flere kan komme der et tegn må læres før det trengs.

| # | Natt | Tegnet | Type | Gjenkjent uten GLANCE |
|---|---|---|---|---|
| 1 | 1 | Skålene snur 00:41 | Skyv | Natt 30 |
| 2 | 2 | Søylen på store natt | Skyv | Natt 30 (lysene over skålene) |
| 3 | 5 | Skjuldøra buler (fase 2, før faren) | Skyv, lås mot døra | Natt 23 og 30 (håndtaket på arkivdøra prøves) |
| 4 | 9 | Lyset synker bak einerkanten (til fots) | Snapp-zoom | Natt 10 (vanntanken, ved glipp) og 25 (store natt over vogna) |
| 5 | 10 | Den bleke i kanten av lyskjeglen (etter 23:00) | Hodevend | Natt 19 (kanten av antennefeltet) og 28 (sørsiden av varden) |
| 6 | 12 | Lederen i sidedøra, etter at jakten er brutt | Hodevend | Natt 26 (de små stanser for tonen) |
| 7 | 15 | Servicedøra står åpen på SARO | Snapp-zoom | Natt 23 og hver gang «noen har vært der» |
| 8 | 17 | Lyset står over pumpene | Skyv | **Natt 20, over spilleren** |
| 9 | 22 | Skyggens omriss på veggkanten mens spilleren leser | Hodevend | Natt 29 (den høye bak vogna) |
| 10 | 26 | Skålen som står på 026, høyt | Snapp-zoom | Natt 30 (skålene snur) |
| 11 | 28 | Nordic ved varden | Dybdeskarphet | Natt 30 (han står på knausen) |

### Hva som må lages

`FS47Glance` [NY-M, M] er et tynt lag over `S47CameraMoment` og `S47Shot`:
- tegn-id
- kostnad i spenningsmåleren
- «sett før»
- fasevilkår
- 60°-regelen

Det kan skrives som en beat i regissørmodus' skripter (`camera_snap` finnes [K]), så Tom kan plassere dem med skripteditoren og triggerne (enter, look, dwell [K: `H/S47Script.h:28–75`]). `S47DirectorCam` er editorens kamera, ikke spillerens, og er ikke det som trengs her.
