# Kritiker 3: SARO, feltarbeidet og 30-nettersbuen

3. desember 2026. Kilde: arbeidskopien `/home/tom/SIGNAL-47`, gren `codex/ufo-historie-runde11-20261128`, `b54604434`. Bare lest, ingenting endret eller kjørt.

**Merking:**
- **[V] vedtatt:** står i DECISIONS, UFOHistorie30 eller TOTAL-PAKKE.
- **[I] integrert:** finnes i koden. Fil:linje er oppgitt.
- **[O] opplevd i bygg:** sett på bilder fra installert bygg. Alle bildene jeg har (d243, d245) er iscenesatte prøver med `-S47TuneShots` og `-S47MarkWorldShots`. Prøvene bruker isolert profil og tvunget klokke. **Ingen av dem er en naturlig spilt natt.** Tom har ikke spilt d238 til d241 (STATUS linje 9 og 13).

Stier: `P/` er `unreal/Signal47/Source/Signal47/Private`, og `H/` er `.../Public`.

---

## 0. Først: hvilken natt 10?

Det finnes tre ulike netter 10, og ingen av dem er natta kritikerne fikk beskrevet.

| Kilde | Natt 10 | Natt 11 |
|---|---|---|
| UFOHistorie30 05, «Øynene melder» [V] | Kortet «ANTENNA FIELD · 20:30 · check dish 3». Dronen lyser hvitt og går mot et hakk i mesaen, og den bleke kommer ut av samme hakk 23:05. Hele natta er på SARO | Klokka i kirka |
| TOTAL-PAKKE del 3, rad 10 [V-forslag] | Kryptidnatt (Red Hill). **Ingen signal, CROSSTALK tom, ingen lokker** | Telefonen 03:10:44 |
| Koden [I] | `s47.spine.Weeks24b`: lave lys over skålene fra 20:30 og `figure_near` fra 23:00 der spilleren er (`P/S47SpineBeats.cpp:8`, `:24`). Hive-lokkeren på TUNE i tillegg (`P/S47HiveAuthor.cpp`, LureHook). Kryptidbuen er av, fordi `s47.cryptid.Arc` er 0 (DECISIONS 3. des 08:45) | Ingen egen rad |

Skiftet vi vurderer (lokker, så gården, så merkene) er altså **kodens** natt 10. Det er en ukeplan fra Hive som overlapper historiens natt. Historien vil at spilleren skal stå ved skål 3 og lære at «øynene melder». Lokkeren drar spilleren 3 til 4 km bort. Ifølge koden følger `figure_near` etter til gården. Der blir den en generisk skikkelse uten hakket i mesaen, og læringen som var natta sitt poeng, forsvinner. Lappen oppe til venstre på feltbildene sier hele tiden «SARO, Right PC, Tonight: find the selected source by ear…» (`ground_w2.png`, `ground_w4.png`) [O, iscenesatt]. TONIGHT-kortet viser en pultjobb mens spilleren står ute på marka.

---

## 1. Hvorfor akkurat dit, og hva lærer spilleren som endrer neste signal?

**Hva signalet gir spilleren:**
- **Bare en retning, ikke et innhold.** Fangsten gir «Bearing 212, circled on your map» med ±25° i uke 2 (`H/S47Crosstalk.h:13-22`, `P/S47Crosstalk.cpp:464-470`) [I].
- **Ofte ikke engang ordet «dra».** Med `QuietToasts` sier NOW-raden bare «An unscheduled carrier gave a bearing. Circled on your map, …», uten «Drive out and look» (`P/S47Crosstalk.cpp:475`) [I].
- **Ingen grunn til å velge dette stedet.** Signalet sier ingenting om hva som er der. Spilleren har ingen hypotese å teste, bare en sirkel.

**Det spilleren ser på TUNE** (`tune_w2.png`) [O, iscenesatt]:
- Tre små topper og en fjerde ved TUNED-streken.
- To hvite klosser i fossefallet.
- Dette ser ut som støy rundt jobbkortets mål. Samtidig roper skjermen «NOT POINTED: POINT ARRAY AT TRACKING (right PC) FIRST».
- Merket skal lese som «noe som ikke hører hjemme her» (TOTAL-PAKKE 2.4 A). I bildet leser det som en ujevn grunnlinje. STATUS sier selv at uke 4 er «svakere enn uke 2».

**OPS-linja** (`ops_w2.png`, `23:30:00 1419.63 212 -16 LY . . . .`) [O, iscenesatt]:
- Linja er god: den er fremmed, uten avsender og med lysår.
- Den står under tre vanlige linjer og kan ikke velges.
- Hver Hive-lokker lager den, «caught or not» (`H/S47HiveAuthor.h:31`) [I]. Den kommer så ofte at den blir tapet i loggen, ikke et funn.

**Hva feltet lærer spilleren:**
- **Designet [V]:** i uke 2 betyr merket en lokker, og i uke 3 betyr det en advarsel (TOTAL-PAKKE 2.2).
- **I koden [I]:** spilleren får aldri sjansen til å lære forskjellen.
  - En ærlig lekkasje og en lokker gir samme slags akt på stedet. I uke 2 gir LureHook «a low land act» (`H/S47HiveAuthor.h:22`).
  - Den eneste forskjellen er LureAway: noe besøker SARO mens spilleren er borte (`P/S47HiveAuthor.cpp:805`).
  - Ingen ting setter de to sammen for spilleren. Det finnes ingen sammenligning av OPS-logg og stasjon, og ingen notatlinje som sier «da du var ute, logget noen seg på».
- **Sånn blir neste signal lest:** «en sirkel til, kjør». Neste signal endres av hva Hive har lært om spilleren (PlaceMemory, LureLearn), ikke av hva spilleren har lært om Hive. Læringen går feil vei.

---

## 2. Hører signal, fartøy eller vesen, spor og bilde til samme hendelse?

**Nei.** De kommer fra fire systemer som tilfeldigvis treffer samme sted.

- **Signalet:** Hive-utslipp med peiling mot `SetActPlace` [I].
- **Merkene:** `FS47FarmSite::Arm`/`ArmFresh`. Hives merke legges med `MarkNext` (`H/S47FarmSite.h:41-55`) [I].
- **Skikkelsen:** spinens `figure_near` «where the player is» (`P/S47SpineBeats.cpp:8`) [I]. Den kommer fra historiens natt 10, ikke fra lokkeren.
- **Saken:** OUT ON THE LAND. Den lukkes med **en sannhet trukket fra frøet**:
  - `Cases[I].Truth=Seeded(Seed,I)` (`P/S47FreeformCases.cpp:415`).
  - `FollowLand` velger frøets egen årsak når ingen kontroll motsier den (`:526-541`).
  - `SettlePieces` lukker saken automatisk når **tre biter hva som helst** er levert (`P/S47CasesWard.cpp:203-210`, `H/S47FreeformCases.h:168`) [I].

**Resultatet er vist i bygg.** `ground_w4.png` (dag 24) [O, iscenesatt]:
- Spilleren står med lykta på Hives landingsring, med kua i midten.
- Spillet skriver «OUT ON THE LAND: that is enough to close the question … Assessment filed: Animals and weather.»
- Spillet har kalt Hives merke for dyr og vær. Det er det motsatte av «det som skjer må merkes» (Tom 3. des).

Tidligere står det i `ground_w2.png`: «A new question on the OPS case board: OUT ON THE LAND. Bring in what you find for it.» Rett under står «The case points out the open ground east of the highway: nobody has named it to you yet.» Stedet ble altså pekt ut av **saksbrettet** (`S47PointOut`), ikke av signalet. To systemer konkurrerer om å sende spilleren dit, og ingen av dem sier hvorfor.

**Bildet:**
- Et foto av merket er «et vanlig foto» og «betaler aldri» (TOTAL-PAKKE 2.3 regel 4) [V].
- Bildet av den bleke ved gården gir CLOSE eller CLEAR med `+$10 close work` (`H/S47Freeform.h:403`) [I].
- Ingenting i mørkerommet knytter bildet til signalet. Det finnes ingen kantlinje «212° / 23:30» og ingen SAME MINUTE ON ARRAY for lokkeren.
- `S47FreeformMinute` finnes og gir «SAME MINUTE ON ARRAY: YES/NO» [I]. Men YES gjør bare én ting: det stryker «Animals and weather» (`P/S47FreeformMinute.cpp:5`). Det er nettopp koblingen som kunne hindret feilen over. I `ground_w4` skjedde det ikke.

---

## 3. Godt bevis, halvt bevis eller bare egen observasjon

**Hva som skjer i koden [I]:**

| Hjem med | Penger | Ward | Saken | Der spilleren merker det |
|---|---|---|---|---|
| CLOSE-foto av skikkelsen | Halv sats under felttaket $60 (`EvidencePay`, `H/S47Freeform.h:722`) + $10 nærarbeid | 6 merker. Taket er 10 i uka, 5 merker per poeng (`:725-727`) | Én bit av tre | Lønnstoast på OPS. Mandagsnotatet «Mostly on the strength of what came in from the land» (`P/S47EvidenceStanding.cpp:102`) |
| FAINT-foto, tåkede rammer eller bare merkene | 0 til $2 | 1 merke | Én bit (ankomstrekorden `lights_trace_…arrive`) | Toasten |
| Bare egen observasjon (CROSSTALK fanget, ingen bilde) | $0 | 1 merke, høyst 2 i uka (`H/S47Crosstalk.h:27`) | Ingenting | Ingenting |

**Hvor det svikter:**
- **Kvaliteten treffer et tak etter to gode bilder i uka.** Selvtesten sier det rett ut: «four CLOSE frames in one night are 2 points» (`P/S47EvidenceStanding.cpp:132-134`).
- **Kvaliteten endrer aldri hva verden gjør.** Godt og halvt bevis teller like mye for saken, med én bit hver. Saken lukkes på antall og konkluderer på frøet.
- **Egen observasjon gir ingenting.** Den er nesten verdiløs i systemet, selv om designet sier at nærbildet natt 9 skal gi «teorien om hvem som bestemmer» (05, natt 9-tabellen) [V].
- **Spilleren merker følgen bare som tall og telex.** Det finnes ingen følge i verden: Dale, Marlene eller neste natt reagerer ikke på *hva* bildet viste.

---

## 4. Lønner det seg å sitte på SARO, eller å løpe på alt?

**Tallene [I]:**
- Kortet betaler $3, $2 eller $1 i grunnsats, med bonuser opp til omtrent $9 (`H/S47Freeform.h:626`, DECISIONS ECON-TUNE21).
- Felttaket er $60 i uka med EvidenceStanding (`SideCapNow`, `:709`).
- Driften øker til $70 i uka.

**Hvis spilleren blir på SARO:**
- Kassa holder seg i pluss, men synker (DECISIONS-tabellen: +126/+77/+58/+50).
- Ward krever minst én sak med feltbit (`FieldToStay=1`, `CasesToStay=1`; `P/S47Predecessor.cpp:193`). Bare pult gir derfor ikke Stays.
- Forsiktighet innendørs gir nesten ingen opplevelse. ShadowPass, prisen for en ignorert lokker, vises bare for den som står ute (`P/S47UfoTropes.cpp:176`, `!G.bIndoors`) [I]. Spilleren som velger det trygge, ser ikke at det hadde en pris.
- Designet sier «Spilleren velger aldri trygt» (TOTAL-PAKKE bindinger) [V]. I koden gjør spilleren det, og får stillhet.

**Hvis spilleren løper på alt:**
- Etter første gode tur i uka gir resten 0 i penger og 0 i Ward-poeng.
- Oppmerksomheten øker (Hive-læring, `figure_near` nærmere).
- Uten at noe sier fra, straffer spillet nysgjerrighet på materielt nivå fra tur to.

**Konklusjon:** spillet belønner i praksis **én tur i uka og ellers pult**. Ingen av dem er en dum strategi, men ingen av dem gir en ny vei videre. Nysgjerrighet etter taket må bæres av historien, og historien kobler ikke tilbake (punkt 2 og 5).

**Hva som mangler:** forsiktighet må gi en annen *informasjon*, ikke bare tryggere tall. Eksempel: den som blir på SARO under en lokker, ser i OPS-loggen at noen logger seg på CONSOLE 1 på lokkerminuttet. Natteoperatøren og LureAway finnes alt, men bare når spilleren er borte. Da lærer den forsiktige hva lokkeren er, og den nysgjerrige hva den gjør.

---

## 5. Mot natt 30: hva får spilleren se eller velge fordi de gjorde noe?

**Wards vurdering [I]** (`P/S47Predecessor.cpp:160-198`):
- Den er en sum av:
  - saker (2 poeng per sak, høyst 3 saker)
  - skåler
  - lesbare opptak
  - bevismerker (høyst 2 poeng i uka)
  - logger, bånd og tillit
  - dossier
  - hel array
  - Reyes (vogn 23 og notatboka hos betjenten, 1 poeng hver, `:185`)
- Stays krever 6 poeng.
- KnowsEnough krever Known≥10, vogna og «gap».
- Det er en god, ærlig sjekkliste, men den er blind for *hva* spilleren så. Natt 9 med søkket og natt 10 med den bleke ved skål 3 er bare merker i ukebunken.

**Natt 30 i koden [I]** (`P/S47SkyVisitors.cpp:1433-1460`, `P/S47Tension.cpp:323-324`):
- Lysene venter til spilleren er ute på SARO.
- Strømmen går, og arrayet snur seg selv.
- Dale er stille.
- OPS skriver `HELD OVER ARRAY 47 SEC -0 LY . . . .` (`P/S47HiveMark.cpp:403`).

**Det som ikke er bygget, men er vedtatt [V]** (04 «Slutten», DECISIONS 27. nov punkt 3):
- **Utfallet styrer ikke hva laget kommer for.** Finalegrenen leser verken `Predecessor->Result()` eller `Outcome`. Grep i S47Tension og S47SkyVisitors gir ingen treff.
- **Valget mellom taket og arkivet finnes ikke.**
- **Krabben på arkivdøra finnes ikke.**
- **Sluttbildet fremkalt i badet finnes ikke.** Grep etter FinalPhoto, MonthPhoto og lignende gir ingen treff.

**De 47 sekundene stemmer ikke med showet.** `s47.tension.Finale47` er 0 (venter på Tom), så showet henger sin egne korte tid. OPS-linja skriver likevel «47 SEC» uansett (`P/S47SkyVisitors.cpp:1446-1452`). Spillet sier dermed tallet som ikke skjedde, den eneste gangen det skal stå.

**Hva spilleren får på slutten fordi de gjorde noe:**
- Et brev med ett av fem utfall.
- Rulletekst.
- Et lysshow som er likt for alle.
- Spillerens egne netter (merkene, bildet ved skål 3, den bleke) kommer ikke tilbake. Merket «fire i sluttbildet» (TOTAL-PAKKE 2.4 K) er vedtatt, ikke integrert.

---

## 6. Referansespill: Return of the Obra Dinn, regelen om tre

**Situasjonen:**
- Spilleren fyller inn navn og skjebne for de døde i en loggbok.
- Spillet bekrefter **bare når tre skjebner er riktige samtidig**, og låser dem da i fast skrift.
- Gjetning lønner seg ikke, og en bekreftelse forteller indirekte at de andre åpne svarene er feil.
- Kilder:
  - [Wikipedia: Return of the Obra Dinn](https://en.wikipedia.org/wiki/Return_of_the_Obra_Dinn)
  - [Film Stories: Exploring Return of the Obra Dinn's rule of three](https://filmstories.co.uk/features/exploring-return-of-the-obra-dinns-rule-of-three/)

**Hva spilleren merker, gjør og får:**
- **Merker:** spilleren ser selv en detalj i scenen, for eksempel en tatovering eller et språk.
- **Gjør:** skriver sin egen slutning.
- **Får:** bekreftelsen kommer forsinket og samlet, og den viser at *spillerens egen lesning* var riktig. Det er spillerens observasjon som blir sannhet, ikke en terning.

**Slik passer det til SARO-skift og analogt feltarbeid:**
- **OUT ON THE LAND skal ikke lukke seg selv.** Spilleren arkiverer sin egen slutning per hendelse, en rad per natt:
  - kilde: signal 212°, 23:30
  - spor: fire merker
  - vesen: blek
  - sammenheng: samme hendelse, ja eller nei
- **Ward bekrefter i batch.** Telexen mandag morgen sier «3 OF YOUR 5 FIELD REPORTS AGREE WITH THE ARRAY LOG». Hvilke tre sier den ikke.
- **Fasiten er hva Hive faktisk gjorde** (Hive-journalen per natt), ikke et frø.
- **Mørkerommet og SAME MINUTE ON ARRAY er spillerens verktøy** for å fylle raden. Det er analogt arbeid: tid, papir og kryssing av klokkeslett.
- **Det gjenbruker** `FS47FreeformCases::FollowCause`, `S47FreeformMinute`, Hive-journalen og Wards mandagsnotat. Ingen ny mekanikk.

---

## 7. De tre viktigste bruddene, rangert

### 1. Saken lyver om hendelsen
**Hvor:** `P/S47CasesWard.cpp:203-210` (SettlePieces), `P/S47FreeformCases.cpp:415`, `:526-541`, `:672-682` [I]. Vist i `ground_w4.png` [O, iscenesatt].

**Bruddet:** OUT ON THE LAND lukkes automatisk på tre vilkårlige biter, med en sannhet fra frøet. Hives merker, lokkerens akt og den bleke kan bli arkivert som «Animals and weather». Signal, spor, vesen og konklusjon henger ikke sammen. Dette er Toms «skjer på papiret, men merkes ikke», bare snudd: her merkes det, men spillet benekter det.

**Fiks:**
- Når en bit kommer fra en Hive-akt, setter `BringPiece` årsaken med den eksisterende `FollowCause(LandLine, 2)` («Not accounted for»). Hive-akter er `lights_trace_`-ankomst, `hmFresh`, landing, CROSSTALK-sirkel eller figurfoto innen `FollowM` og `FollowAfterS`. Bare en bit uten Hive-akt kan trekke frøet.
- `SettlePieces` skal be spilleren arkivere (eksisterende `ConcludeCase` med valg), ikke lukke saken av seg selv.
- Wards bekreftelse kommer i batch på mandagstelexen (Obra Dinn-regelen).
- Bak bryter, for eksempel `s47.case.LandTruth` (1 nytt, 0 som før).

### 2. Natt 30 vet ikke hva spilleren gjorde
**Hvor:** `P/S47SkyVisitors.cpp:1433-1460` og `P/S47Tension.cpp:323-324` [I]. Vedtatt i 04 «Slutten» og DECISIONS 27. nov punkt 3 og 5 [V].

**Bruddet:** finalen er det samme lysshowet for alle utfall. Valget mellom taket og arkivet, det laget henter og sluttbildet finnes ikke. OPS skriver «47 SEC» mens `Finale47=0`.

**Fiks:**
- Finalegrenen skal lese `Predecessor->Result()`.
- Ved Stays og KnowsEnough bruker den eksisterende `S47AgendaOriginals` henting (Retrieve) mot permen i arkivet på natt 30. Kode og bryter finnes, og originalet ligger alt «på gulvet ved permen» (`P/S47AgendaOriginals.cpp:161`). Da står spilleren mellom arkivdøra og taket.
- Sluttbildet: siste ramme på natt 30 går til `S47PhotoLab` ved daggry, med `S47TakenGlimpse` `bExtraFrame` som den fjerde.
- Skriv `HeldLine` bare når `S47Tension::Finale47On()`, ellers bare `. . .`.

### 3. Lokkeren tråkker over nattas historie
**Hvor:** `P/S47SpineBeats.cpp:8`, `:24`, `H/S47HiveAuthor.h:22`, og bildene `ground_w2.png` og `ground_w4.png` med TONIGHT-lappen [I og O]. Konflikten står i tabellen i punkt 0.

**Bruddet:**
- Natt 10 skal lære «øynene melder» ved skål 3, med hakket i mesaen og den bleke fra hakket.
- Hive-lokkeren sender spilleren til gården samtidig.
- `figure_near` følger etter, og læringen blir borte.
- TONIGHT-lappen viser en pultjobb ute i felt.
- TOTAL-PAKKE sier at natt 10 skal være Hive-stille. Det gjelder bare med `s47.cryptid.Arc`, som er av.

**Fiks:**
- På spinenetter (`S47SpineBeats` rad for natt 10, 19, 21 og 25) skal Hive-planen peke lokkeren til **spinens sted**. Eksisterende `S47Hive::SetActPlace` kan peke på antennefeltet og hakket. Ellers kan `PrepareNight` hoppe over lokkeren mens spineraden venter (samme mønster som `S47EarlyJN::EarlyNight`).
- TONIGHT-lappen skal foretrekke spineraden fremfor pultkortet når spilleren er ute.
- Da leder signalet, skåla, hakket, den bleke og bildet til samme hendelse. Natt 11 kan bruke `taught:report` som det vedtatte tegnet.

---

### Kort om natt 11 og veien videre fra natt 10 (koden i dag)

**Det spilleren faktisk merker natt 11 [I]:**
- En telex med saksavgjørelsen («Animals and weather»).
- Kanskje en ny lokker mot samme sted (PlaceMemory).
- Kanskje noe feil på SARO hvis lokkeren ble fulgt (LureAway, samme natt).
- Mandagsnotatet dag 14 sier «Mostly on the strength of what came in from the land».

**Det som ikke kommer:**
- AGAIN-raden for natt 10 i UFOHistorie-formen.
- Håndavtrykket på frontruta (`taught:report`).
- Dales klage om skål 3.
- Prologen i mørkerommet med hodet vendt mot kameraet.

Disse er vedtatt, og jeg finner dem ikke koblet til lokkerturen.
