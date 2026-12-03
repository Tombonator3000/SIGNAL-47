# Nettene 1–30, fra mørket til daggry

**Status** · Under arbeid (designforslag, ikke vedtatt eller integrert som helhet). **Gjelder** · Freeform, nettene 1–30: én foreslått versjon per natt, med det som er fast, det som er tilfeldig, og det spilleren ikke kan overse. **Sist kontrollert** · 3. desember 2026 (kode på `dfadc6103`).

Tom 3. desember: «bryte ned hver enkelt natt, fra mørke fremtreden (kl 2000) hva som skjer, bryte ned i enkelt deler og lage detaljerte punkter hva som skal skje hvor».

## Slik leses dokumentet

**Merking per linje:**
- **V** vedtatt av Tom (DECISIONS med dato).
- **I** integrert i kode, med fil:linje (stier relative til `unreal/Signal47/Source/Signal47/`). Integrert betyr ikke sett i spill.
- **N** nytt forslag i dette dokumentet, eller design fra UFOHistorie30 eller TOTAL-PAKKE som ikke er i koden.
- **Motstrid:** der dokumentene og koden sier ulike ting, og hvilken versjon som foreslås.

**Hver natt har de samme sju linjene:**
1. **Fast:** hva, hvor og når. Det er én ting. Den eier natta.
2. **Kvelden (20–22), natta (22–02), sent (02–daggry):** hva som skjer i hver blokk.
3. **Tilfeldig rom:** det Hive eller regissøren kan fylle, innenfor LoudSlots (I: `Public/S47LoudSlots.h:10`, uke 1: 1, uke 2: 1, uke 3: 2, uke 4: 3, natt 28–29: 2, natt 30: 1).
4. **Den ene tingen:** det spilleren skal se eller høre og ikke kan overse, med ankeret fra [ANKERPUNKTER](ANKERPUNKTER.md).
5. **Valget.**
6. **Prisen.**
7. **Natta etter:** det som merkes.

**Rammer for alle netter:**
- Nær kontakt sjelden før 22:00 og aldri før natt 5 (V: 17. nov, 22. nov, 2. des).
- Ingen fare natt 1–4. Bortføring ute fra natt 8, under tak og på SARO først fra natt 15, alltid gjennom porten med et lært tegn (V: 22. nov, 27. nov).
- SARO er tryggere, ikke trygg (V).
- Én høy hendelse per natt etter ukenivået (V: LoudSlots 1/1/2/3, 3. des).
- Ingen nye replikker fra Dale. Uinnspilt crosstalk fra Dale er kuttet (V: 3. des 00:45). Det som UFOHistorie30 merker «[F, ny tekst]» for Dale, er derfor ute. Kroken bæres av lappen (TONIGHT/NOW), OPS, telex, telefon uten tale, bilradioen og det spilleren ser.
- Kryptidbuen (`s47.cryptid.Arc`) og Skyggemannens kropp på figure_near (`s47.cryptid.FigureShade`) står av til Tom sier ja (V: 3. des 08:45).
- Hendelser venter på spilleren. Ett Dale-oppdrag om gangen (V: 26. nov).
- **Nattryggradens rader og beats teller ikke i LoudSlots** (I: `Public/S47LoudSlots.h:51`). Forslaget er at de gjør det, som nattas egen ting, slik store natt og ukesakene gjør.

**Klokka (avgjort 3. des 16:30: mørket er 19:00, se [DECISIONS](../../../Active/DECISIONS.md)):** Tom sa først at mørket kommer kl. 20:00. Koden regner mørket fra 19:00 (solnedgang 18:27 pluss skumring, V: 17. nov, `S47NightTiers.h`). UFOHistorie30 natt 10 bruker solnedgang 19:55. **Motstrid:** tre klokker for mørket. **Forslag:** behold 19:00 i koden (stjernehimmelen og lyset er stilt etter den), og la nattas faste innslag aldri starte før 20:00, så den første timen er overgang og jobb.

**Tre faste ting går igjen og omtales ikke hver natt:**
- Morgenen kl. 08: én historielinje alene, så MORNING SLIP (N: UFOHistorie30 05, «Morgenen»).
- En glipp kommer igjen én gang, verre. Nattryggradens rader og beats skriver «missed» på kartet og en lapp ved telefonen neste morgen (I: `Private/S47SpineWeek1.cpp:173-180`, `Private/S47SpineBeats.cpp:8`).
- En fanget lokker går foran ryggradens rad samme natt (I: `Private/S47SpineWeek1.cpp:156`, `s47.hive.HookWaits`, d248).

---

## Uke 1 (natt 1–7): rolig, lær tegnene

Ukas regel: ingen fare. Alt kan sees uten lykt. Hive viser at noe sender. Spilleren lærer treeren og at radioen drukner før noe kommer. Høyst én høy ting per natt.

**Motstrid for hele uka:**
- TOTAL-PAKKE, UFOHistorie30 og Dread30 har hver sin uke 1. S47EarlyJN gir ingen kryptid i uke 1 (I: `Public/S47EarlyJN.h:4-8`).
- Gårdsskrekken (FarmScares) har ingen nattport og ingen plass i LoudSlots. Den høye kan stå 25–32 m unna allerede natt 1 (I: `Private/S47FarmScares.cpp:327-349`). Det bryter «ingen kropp nær i uke 1». **Forslag:** port fra natt 5 og 22:00, som annen nær kontakt.

### Natt 1: Skålene snur

- **Fast:** utbruddet 22:00–22:15 på mottakeren eller bilradioen peker på Alderete-låven. Kl. 00:41 snur alle skålene seg selv (I: `Private/S47FirstDay.cpp:60`, `:113`, `s47.loop.FirstHour`). GLANCE tar blikket mot skålene om spilleren er inne og våken (I: `Private/S47FirstDay.cpp:606`).
- **20–22:** jobben ved OPS, lappen tennes (N: lappen alene, uten Dales nye linje). **22–02:** utbruddet, låven svarer i treere, kjøreturen hjem, 00:41. **02–daggry:** rolig. Wards telex «ON REMOTE» kl. 08 (I).
- **Tilfeldig rom:** ingenting høyt. Den lille i høyluka bare i forstørreren (I: FirstHour).
- **Den ene tingen:** skålene som svinger i kontrollromsvinduet. Anker `saro:ctrl_window`.
- **Valget:** bli ved låven for det beste bildet, eller rekke vinduet kl. 00:40.
- **Prisen:** bli ved låven gir bedre betaling, men ingen første peiling.
- **Natta etter:** glipp gir AGAIN 00:38 natt 2 (N: UFOHistorie30). Sett gir saken THE REPEATED INTERVAL (I).

### Natt 2: Store natt, eller vindmølla

- **Fast:** frøet trekker store natt til natt 2 eller 3 (I: `Private/S47BigNight.cpp:101`, `RoundFrom` 2). Er det natt 2: sekund 0 med full stillhet, så en søyle eller et fall over landskapet bak vindmølla, 02:06–03:36. Er store natt natt 3: vindmølla på Baca banker uten vind, 21:00–00:15, og venter på spilleren (I: `Private/S47SpineWeek1.cpp:104`, `s47.spine.Week1b`).
- **20–22:** ledekjeden (hunder, dyr). **22–02:** vindmølleraden eller ventetid. **02–daggry:** store natt.
- **Tilfeldig rom:** ingenting (store natt er unntatt og fyller plassen).
- **Den ene tingen:** sekund 0, når alt blir stille, så søylen. Anker `saro:roof_west` (horisont).
- **Valget:** fotografere, eller holde mottakeren på kilden. Ikke begge godt (N: UFOHistorie30).
- **Prisen:** bilde gir penger og et stort søkefelt. Mottakeren gir et punkt og ingen penger.
- **Natta etter:** etterdønningen (natt 3).
- **Motstrid i koden:** ryggraden leser frøets store natt (I: `Private/S47Happenings.cpp:3502`), mens planen flytter store natt fra 3 til 2 når natt 3 er stille (I: `Private/S47BigNight.cpp:525`). Da kan natt 2 få både vindmølla og store natt. **Forslag:** vindmøllraden sjekker den faktiske planen (`BigHolds`).
- **Motstrid:** UFOHistorie30 lar Dale hviske «Don't talk.» (ny replikk). **Forslag:** ingen tale. Walkien gir bare et brudd i suset.

### Natt 3: Etterdønning

- **Fast:** natta etter store natt får raden MARKED GROUND til merkene, med frist ved daggry (I: `Private/S47SpineWeek1.cpp:22-49`). Er store natt i natt, gjelder natt 2 sin oppskrift i stedet.
- **20–22:** raden til merkene. **22–02:** spilleren i ringen. **02–daggry:** telefonen ringer tom (Dread30 WrongCall, åpningen natt 3, I: `Public/S47Dread30.h:13-16`).
- **Tilfeldig rom:** ingen.
- **Den ene tingen:** ringen i bakken, fire merker (tre før natt 6). Anker `farm:pasture_ring` eller stedets egen bakkeflekk.
- **Valget:** gå ut før daggry, eller la være.
- **Prisen:** glipp gir lappen «Alderete's cattle went through there» og nedtråkkede merker (I: `Private/S47SpineWeek1.cpp:42-49`).
- **Natta etter:** peilingen og stedet kjennes igjen natt 4.
- **Motstrid:** UFOHistorie30 har stolen snudd mot vinduet (noen har sittet der). Dread30 EmptyChair er ikke tillatt før natt 5. **Forslag:** stolen flyttes til natt 14 (uke 2, SARO-natt). Natt 3 har den tomme ringen.

### Natt 4: Printeren 02:14

- **Fast:** kl. 02:14 går drivene tre sekunder av seg selv, og printeren slår én linje med peilingen over fôrskjulet. Raden «Be at the desk by 02:10» (I: `Private/S47SpineWeek1.cpp:39-40`, `:52-80`).
- **20–22:** bensinstasjonen (kjøpe én ting for ukepengene, N: UFOHistorie30). **22–02:** viltkameraet på gården. **02–daggry:** 02:14 ved pulten.
- **Tilfeldig rom:** én ufarlig hendelse fra regissøren (I: Happenings).
- **Den ene tingen:** skålene som rykker i vinduet og printeren som slår. Anker `saro:ctrl_window`.
- **Valget:** være ved pulten 02:14, eller ute ved gården.
- **Prisen:** ute gir linja uten å se drivene. Ved pulten gir den ingenting fra viltkameraet før morgenen.
- **Natta etter:** peilingen peker på skjulet. Ukesak 1.
- **Motstrid:** «for stille» natt 4 (TOTAL-PAKKE 7.5) er ikke bak Arc. Den går med `s47.cryptid.Quiet` (på): 60–90 s etter 22:30, aldri på SARO (I: `Public/S47Cryptid.h:33-34`). Den kan dermed komme samme natt som 02:14. **Forslag:** behold den, men bare når spilleren er ute før 01:30, så den ikke tar plassen til printeren.

### Natt 5: Skjulet (ukesak 1)

- **Fast:** ukesak 1 ved Alderete-skjulet er alltid natt 5 med nattryggraden (I: `Public/S47WeekCase.h:49`, `StoryCaseNight=5`). Dales nattrop 01:50 (I: `:47`, eksisterende linje), ankomst 02:00–04:00.
- **20–22:** lappen «ALDERETE SHED · after 02:00 · stay low». **22–02:** ventetid. **02–daggry:** skjuldøra, tonen.
- **Tilfeldig rom:** ingen. Ukesaken eier natta (LoudSlots unntak).
- **Den ene tingen:** skjuldøra som buler i lyset fra sprekkene. Første ekte skrekk. Anker `farm:shed_door`.
- **Valget:** holde seg lav og vente, eller gå nær med kamera.
- **Prisen:** nær gir bilde og at noe merker deg. Bortføring kan skje (V: «Ignorer nekt før natt 8», 27. nov).
- **Natta etter:** «SHED, ALDERETE: CLOSED» om morgenen, bildet i mørkerommet.

### Natt 6: Landingen bak vindmølla

- **Fast:** nattryggradens ledehendelse er landingen, 23:00–03:30 (I: `Private/S47Happenings.cpp:173`, `:3488`, `:3494`).
- **20–22:** radio på (1420). **22–02:** radioen drukner før noe kommer (tegnet). Landingen bak vindmølla. **02–daggry:** fremkalling.
- **Tilfeldig rom:** ingen (landingen fyller plassen).
- **Den ene tingen:** vindmølla i silhuett mot gløden, med bladene stive. Anker `road:windmill_view` (horisont).
- **Valget:** kjøre mot gløden, eller stå og fotografere fra veien.
- **Prisen:** nær gir merker, langt gir det beste bildet.
- **Natta etter:** fremkallingen viser et fjerde punkt (ukas eneste fjerde, N: TOTAL-PAKKE OrbPhoto). Spilleren har lært: radioen drukner før noe kommer.

### Natt 7: Noe krysser veien

- **Fast:** veiglimtet 00:15–02:00 på fylkesveien (I: `Private/S47Happenings.cpp:173`, `:3488`, `:3494`).
- **20–22:** lappen «COUNTY ROAD · after 00:15 · drive slow». **22–02:** kjøringen. **02–daggry:** sporet.
- **Tilfeldig rom:** ingen.
- **Den ene tingen:** fire sekunder i frontlysene, noe lavt med noe blekt, som stanser og snur hodet. Anker `road:county_bend`.
- **Valget:** stoppe og gå ut i mørket for første gang, eller kjøre videre.
- **Prisen:** ute gir spor og et glimt av to lys som venter. Ingen fare (uke 1).
- **Natta etter:** kalven på beitet.

---

## Uke 2 (natt 8–14): regelen

Ukas regel: merket («den fjerde») betyr «sendt for å bli funnet» (V: TOTAL-PAKKE som pakke, 2. des). Første vesen i lyktkanten. Bortføring ute fra 23:00 med tegn. Én høy ting per natt.

**Motstrid for hele uka:** med `s47.cryptid.Arc` av har Red Hill og Grade 2–3 netter hver i uke 2 (I: `Public/S47EarlyJN.h:4-8`, `:22`, `:32-33`), og de regnes som unntatte faste innslag (I: `Public/S47LoudSlots.h:28-30`). Det kan gi 4–6 kryptidnetter i en uke der LoudSlots har én plass per natt, og de viker aldri. **Forslag:** Tom avgjør ett av to: (a) `s47.cryptid.Arc 1`, som gir Red Hill bare natt 10 og Grade bare natt 21, eller (b) `s47.scen.EarlyJN 0`, som flytter alle J–N etter natt 30. Natta under er skrevet for (b), så den holder uansett.

### Natt 8: Kalven

- **Fast:** en død ku på beitet fra 20:30, ligger i to dager (I: `Private/S47SpineWeek1.cpp:108`). Første lokker på TUNE 20–23 (I: `s47.hive.LureHook`, `Public/S47HiveAuthor.h:22`).
- **20–22:** CROSSTALK på TUNE med tre topper og en fjerde for tidlig. **22–02:** kuene i ring rundt kalven snur hodene. Den bleke i kanten, første gang. **02–daggry:** WalkieEcho på vei hjem (I: Dread30).
- **Tilfeldig rom:** Hive velger krokakten (cattle_ring eller landing_trace) og plasserer den **på beitet** (N: kroken legges på ryggradens sted når begge finnes).
- **Den ene tingen:** kuene som snur seg samtidig mot kanten. Anker `farm:pasture_edge` (lyktkant).
- **Valget:** gå mot kanten med lykt, eller slukke og trekke seg til bilen.
- **Prisen:** med lykt blir du sett. Bortføring mulig etter 23:00 (V).
- **Natta etter:** fremkallingen, peilingen mot Saucer Rock.
- **Motstrid:** ryggraden og lokkeren kan peke to steder. d248 lar ryggraden vike (I: `:156`). **Forslag:** i uke 2 velger Hive krokens sted *blant ryggradens steder* den natta, så de er det samme.

### Natt 9: Saucer Rock

- **Fast:** fartøyet står landet ved Saucer Rock. To små stanser når en høy kommer ut (N: UFOHistorie30 nøkkelscene 2). Ukens fartøy (uke 2: 1) legges hit (I: `Public/S47UfoClose.h:13-21`, kvoten; plassering N). Saucer Rock-oppdraget i Alderete-kjeden starter natt 9 (I: `Public/S47EarlyJN.h:58`).
- **20–22:** sirkelen fra natt 8, lappen «SAUCER ROCK · after 23:00». **22–02:** fartøyet på bakken, tonen. **02–daggry:** hjem.
- **Tilfeldig rom:** ingen.
- **Den ene tingen:** tre silhuetter i motlyset fra fartøyet. Anker `road:saucer_wash` (N: bekkefaret som Seat, fartøyet som Stage, 60–120 m).
- **Valget:** ligge i bekken og se, eller gå nærmere for bilde.
- **Prisen:** nær gir bildet og at den høye ser deg.
- **Natta etter:** tonen er lært (`taught:tone`).
- **Motstrid:** ukesak 2 (kirka) har vindu 9–12 i koden og lander i praksis natt 9 eller 11, fordi 10 er ryggradsnatt og 12 ligger inntil store natt 13 (I: `Public/S47WeekCaseChurch.h:78`, `Private/S47WeekCaseChurch.cpp:176-191`). Kommentaren i `Public/S47Happenings.h:567` sier 12, men det stemmer ikke med koden. **Forslag:** kirka fast natt 12, og kirkeklokka natt 11 som forvarsel. Store natt 13 må da tåle en ukesak natta før.

### Natt 10: Lyset melder

Natt 10 finnes i fem utgaver ([Spillerreise](../Spillerreise_SARO/SPILLERREISE.md), brudd 1): skål 3 og den bleke fra hakket (UFOHistorie30), kryptidnatt Red Hill (TOTAL-PAKKE), gruva i vest (ryggraden), åpen mark øst for highwayen (PointOut) og gården (lokkeren).

**Forslag, én versjon:** stedet er hakket i den vestre mesaen, som er det samme som gruva (ryggradens egen kommentar kaller gruva «the hole in the mesa», I: `Private/S47SpineWeek1.cpp:112-115`).

- **Fast:** kl. 20:30 kommer lave lys inn over skålene (I: `Private/S47SpineBeats.cpp:25`, `s47.spine.Weeks24b`), ser spilleren og går vestover mot mesaen. Raden OLD MINE etter 00:15 (I: `Private/S47SpineWeek1.cpp:118`). Hives krok legges ved gruva samme natt (N).
- **20–22:** lysene over skålene, TUNE. **22–02:** gruva, banking i treere. Lyset stiger bak mesaen, under 30° over horisonten, venter på blikket og holder 3 s (N: Spillerreise). **02–daggry:** den bleke i lyktkanten i retningen lyset forsvant, når spilleren gjør noe (bilde, går inn i merket).
- **Motstrid i koden:** gruveraden faller bort når gruveoppdraget eller en lokker tar natta (I: `Private/S47SpineWeek1.cpp:156-161`, `Private/S47Happenings.cpp:3522`). Med Arc på planlegger Hive natt 10 stille for Red Hill, mens ryggraden likevel planlegger figure_near (I: `Private/S47HiveAuthor.cpp:143-155`). Lysene over skålene og figure_near tar ingen plass i LoudSlots.
- **Tilfeldig rom:** Hive velger lokkerens form, men ikke stedet. PointOut holder av natta (N: `S47PointOut.cpp:110-122`, kveldens sted først).
- **Den ene tingen:** lyset som holder foran mesaen. Anker `road:mesa_notch` (horisont).
- **Valget:** nærme seg for bilde, slukke lykta og gå baklengs, eller gå til bilen.
- **Prisen:** nær merker deg hos Hive. Bilen: den bleke står i speilet når motoren starter (N, anker `farm:truck_mirror` brukt på veien).
- **Natta etter:** lært: dronen som lyser hvitt, melder. Ny OPS-linje med peilingen lyset gikk i.

### Natt 11: Klokka i kirka

- **Fast:** kirkeklokka ringer i Caliche kl. 23:00 (N: UFOHistorie30). Telefonen 03:10 med Dales opptak spilt feil (I: Dread30 WrongCall).
- **20–22:** CB-prat (N, ikke Dale). **22–02:** klokka, sidedøra ulåst, servietten hos Marlene. **02–daggry:** telefonen.
- **Tilfeldig rom:** ingen høy ting (klokka fyller plassen).
- **Den ene tingen:** klokkerepet som beveger seg bak et låst vindu, og en liten silhuett i lydluka. Anker `town:church_tower` (lydanker) og `town:church_side_door`.
- **Valget:** gå inn, eller bare lytte (lappen sier «do not go in» uten Dale).
- **Prisen:** går du inn, merker de det. Natt 12 står den bleke én benk nærmere.
- **Natta etter:** ukesak 2.

### Natt 12: Kirka (ukesak 2)

- **Fast:** ukesak 2 i kirka, 02:00 (I: saken finnes, `Public/S47WeekCaseChurch.h:78`; natt 12 som fast natt er N, se natt 9).
- **20–22:** AGAIN-raden fra natt 10 om den ble glippet. **22–02:** venting. **02–daggry:** inne i kirka stanser jakten når tonen kommer fra tårnet.
- **Tilfeldig rom:** ingen (ukesaken eier natta).
- **Den ene tingen:** den høye i sidedøra, et øyeblikk, mens de andre står med hodet ned. Anker `town:church_side_door`.
- **Valget:** vente stille med lykta av på tonen, eller løpe.
- **Prisen:** løper du, kan den bleke ta filmen.
- **Natta etter:** sakens slutning. Hierarkiet er lært.

### Natt 13: Store natt runde 1

- **Fast:** store natt runde 1 er fast natt 13 (I: `Private/S47BigNight.cpp:305`, `Public/S47Happenings.h:571`). Formen og stedet fra frøet. Sporene ved Saucer Rock i skumringen (N: UFOHistorie30).
- **20–22:** sporene, gipsen. **22–02:** formasjonen, sett fra marka, vinden stopper. **02–daggry:** rolig.
- **Tilfeldig rom:** ingen.
- **Den ene tingen:** første gang merket står på himmelen: tre lys og det fjerde som faller (N: TOTAL-PAKKE). Anker `saro:roof_west` eller `road:windmill_view`.
- **Valget:** stå på taket, eller være ute der sporene var.
- **Prisen:** vinden tar sporene. Den som ikke støpte, har bare bildet.
- **Natta etter:** natt 14 er rolig.

### Natt 14: Lampa i linjehytta, hånden på vinduet

- **Fast:** lampa i vinduet i linjehytta, 21:00–02:00 (I: `Private/S47SpineWeek1.cpp:122`). Om morgenen et håndavtrykk høyt på kontrollromsvinduet (N: UFOHistorie30).
- **20–22:** raden til linjehytta. **22–02:** spilleren ute. Mens spilleren er borte: OPERATOR LOGON på CONSOLE 1 (I: Dread30 NightOperator) og stolen snudd (flyttet fra natt 3, N). **02–daggry:** hjem.
- **Tilfeldig rom:** én lokker om spilleren fulgte lokkere i uka (N: TOTAL-PAKKE, LureAway).
- **Den ene tingen:** avtrykket i morgensola. Anker `saro:ctrl_glass_high`.
- **Valget:** dra ut til hytta, eller bli på SARO.
- **Prisen:** blir du, ser du påloggingen mens den skjer. Drar du, finner du den.
- **Natta etter:** midtpunktet.

---

## Uke 3 (natt 15–21): brudd

Ukas regel: merket kommer før tingen (V: TOTAL-PAKKE). Det spilleren lærte i uke 2, holder ikke lenger. Bortføring under tak mulig fra natt 15. To høye ting per natt.

### Natt 15: Lyset snur ikke (midtpunktet)

- **Fast:** lyset som har fulgt bilen hjem, snur ikke ved porten. Det glir over gjerdet og stopper utenfor kontrollromsvinduet (N: UFOHistorie30). **Ikke funnet i koden:** at lyset følger bilen hjem natt 9–14 og snur ved porten. Uten det har natt 15 ingenting å bryte. Det som finnes: SaroWindows fra natt 15 (I: `Public/S47UfoClose.h:42-46`) og bortføring under tak fra 15 (V).
- **20–22:** låvekortet (viltkameraet 01:30). **22–02:** lyset følger bilen hjem. **02–daggry:** lyset ved vinduet, servicedøra åpen.
- **Tilfeldig rom:** én til.
- **Den ene tingen:** lyset som står stille utenfor vinduet. Anker `saro:ctrl_window`, så `saro:hall_service_door`.
- **Valget:** lys av og stille, eller gå ut til det.
- **Prisen:** gå ut, og porten er åpen.
- **Natta etter:** telexen ROUTING 7.
- **Forslag:** lag «lyset følger bilen og snur ved porten» natt 9–14 som en liten, fast ting (N). Uten læring finnes ingen regel å bryte.

### Natt 16: Solgt, sabotasjen og store natt runde 2

- **Fast:** telex 08:00 dag 16, ROUTING 7 (I: `s47.story.Routing16`, `Private/S47CasesWard.cpp:308-347`). Sabotasjen på SARO fra 23:30, sikker, venter på spilleren (I: `Public/S47SpineWeek1.h:128-129`). Store natt runde 2 fast natt 16 (I: `Public/S47Happenings.h:571`), og sabotasjen holdes rundt store natts time (I: `Private/S47SpineWeek1.cpp`, `SabHeldForBig`).
- **20–22:** 1420, bensinstasjonsmannen «I close at ten» (eksisterende stemme). **22–02:** sabotasjen under antenne 4. **02–daggry:** klangen fra skålene.
- **Tilfeldig rom:** én til (uke 3: 2, store natt teller én).
- **Den ene tingen:** arbeidslampa som blafrer under antennen mens stemmen på bilradioen forsvinner. Anker `saro:array_gap`.
- **Valget:** reparere under antennen, eller stå på taket for store natt.
- **Prisen:** reparerer du, hører du drukningen. Står du på taket, er sabotasjen ikke rettet.
- **Natta etter:** invitasjonen til bensinstasjonen.
- **Motstrid:** ukesak 3 har vindu 16–21 i koden (I: `Public/S47WeekCasePost.h:35`). **Forslag:** fast natt 18.

### Natt 17: Vitnet

- **Fast:** bensinstasjonsmannen tas under et lys over pumpene, 22:00 (N: UFOHistorie30 nøkkelscene 1). **Ikke funnet i koden** som egen scene. Happenings holder natt 17 fri for store natt (I: `Public/S47Happenings.h:567`).
- **20–22:** lappen «CALICHE GAS · 22:00». **22–02:** lyset står over, mannen går ut med klokka løftet. Marlene i dinervinduet. **02–daggry:** tom plass.
- **Tilfeldig rom:** ingen (historien eier natta).
- **Den ene tingen:** lyset over pumpetaket og mannen under. Anker `town:gas_forecourt`, Seat ved dineren.
- **Valget:** gå over det åpne for å hjelpe, eller se fra dineren.
- **Prisen:** over det åpne er det for sent, og du står under lyset selv.
- **Natta etter:** lært: lyset står over før det tar (`taught:over`).

### Natt 18: Den tomme posten (ukesak 3)

- **Fast:** ukesak 3 på bensinstasjonen (I: `Public/S47WeekCasePost.h:35`). I koden kan den komme natt 16–21, bare når noen er borte, og den sjekker ikke ryggradsnettene (I: `Private/S47WeekCasePost.cpp:124-139`). Den kan dermed lande oppå natt 19 eller 21. **Forslag:** fast natt 18 (N).
- **20–22:** Darlenes telefon om morgenen (eksisterende stemme). **22–02:** den bleke raker grusen under pumpetaket. **02–daggry:** hovedboka.
- **Tilfeldig rom:** ingen.
- **Den ene tingen:** den bleke som raker en rund flekk i lyset fra butikken. Anker `town:gas_forecourt`.
- **Valget:** rundt det åpne, eller over.
- **Prisen:** over: den som raker, hører.
- **Natta etter:** tegnene kommer til spilleren.

### Natt 19: Du er neste

- **Fast:** hundene på Alderete stilner, fra 22:00 (I: `Private/S47SpineWeek1.cpp:126`). Lyset over bilen på tunet fra 00:30 (I: `Private/S47SpineBeats.cpp:30`). Fra 02:50 drukner 1420 i en bærer, og walkien åpner på ingen (I: `:34`). Telefonen 03:10 uten noe å si (N: UFOHistorie30, ingen ny tale).
- **20–22:** OPS. **22–02:** hundene, lyset over bilen. **02–daggry:** drukningen, telefonen, den bleke ved gjerdet.
- **Tilfeldig rom:** én til, men ikke en bortføring (Hive holder igjen, N).
- **Den ene tingen:** den bleke ved gjerdet, halvveis nærmere når spilleren snur seg fra telefonen. Anker `saro:yard_lamp_edge`.
- **Valget:** holde blikket, eller se bort.
- **Prisen:** ser du bort, kommer den nærmere (stirreregelen lært her, N: `S47Stare::BoldFrom` må til 19).
- **Natta etter:** lyset over spilleren.

### Natt 20: Lyset over spilleren

- **Fast:** et lys står stille over bakken foran spilleren (N: UFOHistorie30). Nærmeste i koden: CarDiesCraft over bilen (I: `Public/S47UfoClose.h:35-39`).
- **20–22:** lappen «SARO YARD · after 23:00 · watch the sky». **22–02:** lyset. **02–daggry:** etterspill.
- **Tilfeldig rom:** én til.
- **Den ene tingen:** lyset over grusen. Anker `saro:yard_lamp_edge` (Stage i luften).
- **Valget:** holde en vegg mellom seg og lyset, eller gå ut til det.
- **Prisen:** går du ut, porten er åpen.
- **Natta etter:** mannen kommer tilbake.

### Natt 21: Klokka

- **Fast:** porten på verkstedet ved bensinstasjonen går opp uten lys, fra 21:00 (I: `Private/S47SpineWeek1.cpp:130`). Lys over Saucer Rock sett fra bensinstasjonen, og bensinstasjonsmannen stopper og ser på dem (I: `Private/S47SpineBeats.cpp:36`, `:40`).
- **20–22:** han står ved pumpe 2 med klokka (N: UFOHistorie30). **22–02:** lysene over steinen. **02–daggry:** rolig natt.
- **Tilfeldig rom:** ingen (rolig natt).
- **Den ene tingen:** mannen ved pumpa med armbåndsuret i hånda. Anker `town:gas_forecourt`.
- **Valget:** ta imot klokka.
- **Prisen:** ingen. Det er hvilen.
- **Natta etter:** rom 6.
- **Motstrid:** TOTAL-PAKKE gjør natt 21 til Grade-natt (krever Arc). **Forslag:** koden og historien.

---

## Uke 4 (natt 22–28): rettet mot spilleren

Ukas regel: det fjerde punktet er spilleren. Hive bruker steder og ting spilleren har brukt. Tre høye ting per natt (natt 28: to).

**Motstrid for hele uka:**
- Med Arc av har Siege og Haulroad 2–3 netter hver i uke 4 (I: `Public/S47EarlyJN.h:7`), unntatt LoudSlots. TOTAL-PAKKE sier «uke 4 tilhører Hive». Samme forslag som uke 2.
- Ukens fartøy har kvote 3 i uke 4, og med Hive-koblingen bare på natt 22–24 (I: `Private/S47HiveAuthor.cpp:581-589`). Det gir fartøy tre netter på rad, også natt 22 med rom 6 og Wards mandag. **Forslag:** fartøyet natt 23 eller 24 og én av 26–28, aldri 22.

### Natt 22: Rom 6

- **Fast:** nøkkelen hos butikkmannen på Main om dagen. Room 6-TV-en står på i vinduet 23:00–04:00 (I: `Private/S47SpineWeek1.cpp:134`; nøkkelen I: `Private/S47PredecessorRoom6.cpp`). Skyggemannen åpner på Plaza fra 01:00, sjelden (I: `S47ShadowMan.cpp:11`).
- **20–22:** dagkortet. **22–02:** rom 6, kortveggen. **02–daggry:** hjem forbi Plaza.
- **Tilfeldig rom:** to til.
- **Den ene tingen:** en for høy skygge som glir over veggkanten ved døra mens spilleren leser. Anker `town:room6_window` (fra veien), inne `motel:room6_wall` (N).
- **Valget:** lese ferdig, eller gå når skyggen kommer.
- **Prisen:** den som blir lenge, blir funnet.
- **Natta etter:** lært uten ord: lagets lys går rundt Plaza (N: dette er grunnen til kinoen natt 29, og den må *sees*, anker `town:plaza_marquee`).

### Natt 23: Det de vil ha

- **Fast:** krabben kommer inn på SARO etter 01:00 og tar et innrammet bilde fra arkivveggen (N: UFOHistorie30). TOTAL-PAKKE: LureAway tar originalene mens spilleren er borte.
- **20–22:** lappen «SARO ARCHIVE · after 01:00 · keep your lamp on» (uten Dales linje). **22–02:** venting. **02–daggry:** klørne i lyskjeglen.
- **Tilfeldig rom:** to til, men ikke på SARO.
- **Den ene tingen:** krabbens bein i randen av lyskjeglen. Anker `saro:hall_service_door` og `saro:archive_window`.
- **Valget:** stå i veien, eller la den ta.
- **Prisen:** den tar den som står i veien.
- **Natta etter:** det som ble tatt, ligger i ringen ved Saucer Rock.
- **Motstrid:** ukesak 4 har vindu 23–28 (I: `Public/S47WeekCaseField.h:111`). **Forslag:** fast natt 26 (`PreferNight` 26).

### Natt 24: Omringet

- **Fast:** hente det tatte i ringen ved Saucer Rock, etter 22:00 (N: UFOHistorie30). Ukens fartøy nr. 2 av 3 (I: kvoten).
- **Den ene tingen:** bakspeilet: kveg foran, et lys som står over veien bak. Anker `road:rearview`.
- **Valget:** bilen, eller terrenget (bekken fra natt 9).
- **Prisen:** bilen er ikke alltid veien ut.
- **Natta etter:** inspektøren.

### Natt 25: Inspektøren, store natt runde 3

- **Fast:** pulten er ryddet av noen, to strimler ringet inn, fra 15:00 (I: `Private/S47SpineBeats.cpp:42`). Store natt runde 3 fast natt 25 (I: `Public/S47Happenings.h:571`). Fortalt natt i LoudSlots og Dread30 (I: `Public/S47LoudSlots.h:47`, `Public/S47Dread30.h:16`).
- **Den ene tingen:** MERIDIAN-bilen ved vogn 23 med førerdøra åpen og radioen på (N), eller lyset som leter rundt vogna. Anker `road:wagon23`.
- **Valget:** følge dekksporene, eller vente på store natt.
- **Prisen:** et farlig møte ved vogna etter 23:00.
- **Natta etter:** ukesak 4.

### Natt 26: Antennefeltet (ukesak 4)

- **Fast:** ukesak 4, strømmen går, hele laget mellom skålene (I: `Public/S47WeekCaseField.h:111`, `PreferNight` 26).
- **Den ene tingen:** strømmen kommer tilbake, og én skål står feil, høyt mot himmelen. Anker `saro:array_gap`.
- **Valget:** lage tonen selv, eller holde seg i mørket ved hovedbygget.
- **Prisen:** saken.
- **Natta etter:** båndet.

### Natt 27: Båndet

- **Fast:** fortalt natt (I: LoudSlots og Dread30 holder den fri, `Public/S47Dread30.h:16`). **Ingen scene for natt 27 er funnet i koden.** Natta er sperret for andre ting og tom. Telefonen 03:10, elleve sekunder båndsus og Reyes' stemme ved varden, han sier «Dale» én gang (V: 27. nov runde 2).
- **Den ene tingen:** telefonrøret i mørket ved vinduet, en drone utenfor glasset. Anker `saro:phone_hall` og `saro:ctrl_window`.
- **Valget:** ved telefonen, eller langs gjerdet (lappen viser to spor).
- **Prisen:** ingen. Rolig natt.
- **Natta etter:** varden.
- **Motstrid:** UFOHistorie30 lar Dale si «Tonight I call you late …» (ny replikk). **Forslag:** telefonen ringer uten innledning. Båndet er Reyes, ikke Dale.

### Natt 28: Varden

- **Fast:** vardene etter 02:00, der Reyes sto (N: UFOHistorie30; scenarioet finnes, I: `Public/S47CairnTest.h:30`).
- **Den ene tingen:** Nordic på høyden, nærmere enn noen gang, vendt bort. Anker `road:cairn_rise`.
- **Valget:** stå der han sto, eller holde avstand.
- **Prisen:** den bleke fra sør.
- **Natta etter:** alt er tapt.

---

## Natt 29: Kinoen

- **Fast:** død luft fra 22:40. Ved vogn 23 tennes frontlysene av seg selv når spilleren er 40 m unna etter 23:00, og den høye går ut av mørket (N: UFOHistorie30, TOTAL-PAKKE). Telexutskrift natt 29 (I: Dread30 DreadPrinter, levert 2. des).
- **Den ene tingen:** frontlysene på vogn 23. Anker `road:wagon23`.
- **Tilflukt:** kinoen. Den finnes i dag bare bak `s47.cryptid.Arc` og har ingen grunn spilleren merker (V: 3. des 08:45). Dales linje «If it goes bad in town, the cinema» er ny og står ute.
- **Forslag:** grunnen må være *sett* tidligere. Natt 22 (og en gang til natt 24 eller 25) ser spilleren lagets lys gå i en bue rundt Plaza (anker `town:plaza_marquee`, Seat fra hovedgata). Natt 29 er kinoen den ene bygningen med lys. Det krever ikke Arc, bare at lysene runder Plaza. Skyggemannen i salen fra 03:00 (bare stående) krever Arc og er Toms valg.
- **Valget:** kinoen, eller bli ved vogna for det siste bildet.
- **Prisen:** ved vogna: den høye tar det spilleren holder hvis spilleren ble tatt natt 28 (N).
- **Natta etter:** Wards brev.

## Natt 30: De drar

- **Fast:** avreisen 01:30–04:00 over SARO (I: `Private/S47SkyVisitors.cpp:1433-1460`). Valget mellom taket for bildet og arkivet for døra (N, vedtatt som retning 27. nov).
- **Den ene tingen:** bæreren over skålene. Anker `saro:roof_west` og `saro:archive_window`.
- **Valget:** taket eller arkivet. Ikke begge.
- **Prisen:** det andre.
- **Etterpå:** sluttbildet i fremkallerbadet.
- **Motstrid:** OPS skriver «47 SEC» selv om `s47.tension.Finale47` er 0 (I: `Private/S47SkyVisitors.cpp:1446-1452`, `Private/S47Tension.cpp:323-324`). Showet er det samme for alle utfall. **Forslag:** linja skrives bare når de 47 sekundene faktisk holdes. Utfallet styrer hva laget henter (V: 27. nov).

---

## Oversikt: den ene tingen per natt

| Natt | Uke | Den ene tingen | Anker | Kilde |
|---|---|---|---|---|
| 1 | 1 | Skålene snur 00:41 | `saro:ctrl_window` | I |
| 2 | 1 | Sekund 0 og søylen (eller vindmølla) | `saro:roof_west` | I |
| 3 | 1 | Ringen i bakken | `farm:pasture_ring` | I |
| 4 | 1 | Printeren 02:14 | `saro:ctrl_window` | I |
| 5 | 1 | Skjuldøra buler | `farm:shed_door` | I |
| 6 | 1 | Vindmølla mot gløden | `road:windmill_view` | I |
| 7 | 1 | Noe i frontlysene | `road:county_bend` | I |
| 8 | 2 | Kuene snur seg | `farm:pasture_edge` | I og N |
| 9 | 2 | Tre silhuetter ved fartøyet | `road:saucer_wash` | N |
| 10 | 2 | Lyset holder foran mesaen | `road:mesa_notch` | I og N |
| 11 | 2 | Klokkerepet i tårnet | `town:church_tower` | N |
| 12 | 2 | Den høye i sidedøra | `town:church_side_door` | I |
| 13 | 2 | Merket på himmelen | `saro:roof_west` | I og N |
| 14 | 2 | Håndavtrykket | `saro:ctrl_glass_high` | I og N |
| 15 | 3 | Lyset som ikke snur | `saro:ctrl_window` | N |
| 16 | 3 | Lampa under antennen | `saro:array_gap` | I |
| 17 | 3 | Mannen under lyset | `town:gas_forecourt` | N |
| 18 | 3 | Den bleke raker | `town:gas_forecourt` | I og N |
| 19 | 3 | Den bleke ved gjerdet | `saro:yard_lamp_edge` | I og N |
| 20 | 3 | Lyset over grusen | `saro:yard_lamp_edge` | N |
| 21 | 3 | Klokka i hånda | `town:gas_forecourt` | I og N |
| 22 | 4 | Skyggen over veggen i rom 6 | `town:room6_window` | I og N |
| 23 | 4 | Krabben i lyskjeglen | `saro:hall_service_door` | N |
| 24 | 4 | Bakspeilet | `road:rearview` | N |
| 25 | 4 | Vogn 23 | `road:wagon23` | I og N |
| 26 | 4 | Skålen som står feil | `saro:array_gap` | I |
| 27 | 4 | Telefonrøret og dronen | `saro:phone_hall` | I og N |
| 28 | 4 | Nordic på høyden | `road:cairn_rise` | N |
| 29 | slutt | Frontlysene på vogn 23 | `road:wagon23` | N |
| 30 | slutt | Bæreren over skålene | `saro:roof_west` | I og N |

**Telling:** 13 netter har sin ene ting i koden i dag, 11 delvis, 6 bare på papiret (9, 11, 15, 17, 20, 23, 24, 28, 29 har hovedinnslaget som N). Natt 15 og 17 er midtpunktet og nøkkelscene 1. De er de viktigste hullene.
