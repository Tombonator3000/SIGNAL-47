# Kritiker 2: oppfatning og handling, natt 10 (uke 2)

3. desember 2026. Skrivebeskyttet gjennomgang av `/home/tom/SIGNAL-47`, HEAD `b54604434` (batch12 med GROUND-SEEN flettet). Spillet og motoren er ikke kjørt.

**Merking.** Hver påstand har ett merke:
- **[vedtatt]:** Toms beslutning i DECISIONS, eller design han har godkjent.
- **[integrert]:** står i koden med fil:linje, men er ikke sett spilt.
- **[opplevd i bygg]:** sett på et bilde fra et bygg, med filnavn.

Om bevisgrunnlaget:
- Installert bygg er d241 (STATUS.md, «Installert 3. desember: 0.9.241»).
- Bildene i tune-shots-d243 og markworld/shade-shots-d245 er automatiske bildeprøver fra kandidatbygg. De er iscenesatt av prøvekoden, ikke spilt.
- GROUND-SEEN-20261203 kom etter d245. Den finnes ikke i noe bilde.
- **Ingenting i dette skiftet er dermed opplevd av en spiller.** «Opplevd i bygg» betyr her «sett i en iscenesatt prøve».

---

## 0. Den største feilen før vi går gjennom skiftet: natt 10 har fem forskjellige design

| Kilde | Hva natt 10 er | Merke |
|---|---|---|
| UFOHistorie30/05, natt 10 «Øynene melder» | ANTENNA FIELD 20:30, dronen melder, den bleke fra hakket i mesaen 23:05 | Under arbeid, ikke vedtatt (README linje 3) |
| TOTAL-PAKKE del 3, uke 2-tabellen | Kryptidnatt (Red Hill), «Hive-stille: ingen lokker, ingen merke-kanal» | `s47.cryptid.Arc` står av. Tom 3. des 08:45: «ikke ennå» [vedtatt at den er av] |
| Nattryggraden | Raden «OLD MINE / After midnight, go out on foot toward the old mine on the west side and listen», og et ventende sted | [integrert] `S47SpineWeek1.cpp:118-120` |
| OUT ON THE LAND (PointOut) | «The case points out the open ground east of the highway: nobody has named it to you yet» | [integrert] `S47PointOut.cpp:90`; [opplevd i bygg] `ground_w2.png` |
| CROSSTALK-lokkeren (skiftet vi skal følge) | Krokakt i uke 2: farm_lights, landing_trace eller cattle_ring | [integrert] `S47HiveAuthor.cpp:295` |

Natt 10 kan altså sende spilleren mot vest (gruva), mot gården (lokkeren) og mot den åpne marka øst for highwayen (saken), alt på én kveld.

Tom har vedtatt én rad om gangen: «Ett TONIGHT-kort om gangen» (UFOHistorie30 README, faste regler) og «Ett Dale-oppdrag om gangen» [vedtatt 26. nov]. Det spilleren faktisk ser, er tre blyantmerker og en lapp i hjørnet av skjermen. På lappen står det «SARO, Right PC, Tonight: Find the selected source by car on the plot, then point the array», mens spilleren står ute ved kua [opplevd i bygg: lappen øverst til venstre i alle seks markworld-bildene].

---

## 1. Skiftet, steg for steg

### 1.1 CROSSTALK-lokkeren på TUNE

**Hvor spilleren ser.** Spilleren ser bare lokkeren hvis hen er ved mottakeren, på TUNE-siden, mens bæreren er på lufta.
- I uke 2 kommer ingenting ut av høyttaleren i kontrollrommet før uke 4 [integrert, `S47Crosstalk.cpp:1251`, «week four ... off the receiver page»].
- Spilleren som jobber ved OPS, går runden eller er ute, går glipp av den uten å vite det.
- Teller som oversett, ikke som glipp: en lokker regnes bare som oversett (Ignored) hvis spilleren var på stasjonen (`Ear.Seen`, `S47Crosstalk.cpp:1117-1121`). Var spilleren ute, skjer det ingen ting, ikke engang en glipp-rad.

**Hva TUNE viser.**
- På bildet fra d243 (`tune_w2.png` mot `tune_w2_off.png`) står to-tre smale topper til venstre for den gule TUNED-streken. Fossefallet har to hvite blokker. Uten sammenligningsbildet ved siden av ville jeg ikke sett at noe var annerledes [opplevd i bygg].
- I uke 3 (`cmp_tune_w3.jpg`) er forskjellen bare en litt flatere støylinje. Det er i praksis usynlig i 1080p [opplevd i bygg].
- MarkBigOnce/MarkPlain er laget for å gjøre den første lokkenatta tydelig [integrert, `S47HiveMark.h:213`], men ingen bilder viser natt 10 med den på.

**Fangsten.** Spilleren må holde FREQUENCY-skiva på bæreren i noen sekunder (`CatchKHz 2.5`, `HoldS`).
- Da kommer en blyantsirkel på kartet [integrert, `S47Crosstalk.h:13-18`].
- Teksten som lærer spilleren hva som skjedde, sies bare én gang i en lagring (`QuietToasts`, `S47Crosstalk.h:99-103`).
- Dale sier ingenting (`NoDaleLines`, [vedtatt 3. des 00:45]).

**Etterpå.** OPS-linja `23:30:00 1419.63 212 -16 LY . . . .` står i konsollloggen, fanget eller ikke [integrert, `S47Crosstalk.cpp:1108`; opplevd i bygg, `ops_w2.png`].
- Linja står i en liten rute nederst på DAILY WORK, under tre vanlige linjer. STATUS sier at loggen nå står under SHOW EARLIER WORK, altså ett klikk dypere.
- Peilingen 212 er et spor spilleren kan finne i ettertid. Men å kjøre etter den gir ingenting: løftet og ventingen kommer bare med fangst (`Ear.Promised`, `S47Crosstalk.cpp:871`, `:902`).
- **Spilleren som leser loggen og gjør det riktige, blir altså ikke belønnet.**

### 1.2 OPS-saken viser «OUT ON THE LAND»

PointOut velger stedet for saken i denne rekkefølgen: noe som er flyttet, så gårsdagens peiling, så et sted spilleren har hørt om, og til slutt et sted ingen har nevnt [integrert, `S47PointOut.cpp:24-31`]. Den regner bare med peilinger med `B.Day==Today-1` (`S47PointOut.cpp:122`).

Kveldens CROSSTALK-sirkel teller derfor aldri, og lokkerens sted holdes ikke av (`Held` har bare ryggraden, bergingslaget og oppdragene, `:110-113`).

Resultatet på bildet er to blyantmerker til to steder samme natt:
- Skjermteksten om saken kommer kl. 23:30 mens spilleren står ute ved merkene.
- Saken peker på et annet sted («east of the highway») enn der spilleren står [opplevd i bygg, `ground_w2.png`].
- Teksten dekker nedre tredjedel av bildet, akkurat der merkene er.

### 1.3 Kjøreturen til gården og den åpne marka

**Underveis i bilen.**
- Peileren i bilen virker bare når en kile er tegnet, altså etter at minst én sirkel er tegnet tidligere (`WedgeNow`, `S47Crosstalk.h:226-229`). Den første lokkenatta har ingen peiler i bilen.
- Det spilleren hører i bilen, er ingenting nytt. Bæreren svinger ikke i radioen før uke 3 (`LureHook2`).

**Ved ankomst til sirkelen.**
- Bæreren keyes i ørene, kontrollen rister lavt, og det kommer ingen tekst (`ArrivalQuiet`, [integrert] `S47Crosstalk.cpp:1168-1180`).
- Det er riktig retning. Men lyden kommer én gang, og radiusen er 260 m (`FollowM`). Hvor i sirkelen spilleren skal lete, må hen finne selv. Ingenting i landskapet viser vei inn mot midten.

**Krokakten venter ikke.** For en lokker settes `bCame = E.bLure` (`S47Crosstalk.cpp:1141`, «the drawing out is the act itself»). `PromiseStep` gir da `Kept` med en gang (`S47Tension.cpp:250`), så krokakten blir aldri holdt igjen til spilleren kommer.
- Er krokakten farm_lights, holder lysene bare hvis Dale har gitt et lys-oppdrag (`bTold`, `S47FreeformDirector.cpp:2205-2206`).
- Dale gir ikke noe oppdrag for CROSSTALK. Lysene går dermed sine høyst 240 s og slukner, enten spilleren sitter i bilen eller ikke.
- **Dette bryter Toms vedtak «Hendelser venter på spilleren» [vedtatt 26. nov].** En fanget peiling er en melding.

### 1.4 Hives merker i bakken

**Når merkene ligger som Hive-merket.** Det skjer bare når noen kaller `S47CrosstalkMark2::Ground` rett før en `Arm` [integrert, `S47Crosstalk.cpp:965-977`]. Det gjøres bare i tre tilfeller:
1. Sporgrenen, når akten aldri kom 20 spillminutter etter ankomst (`:1194`, `:1203`).
2. LureHook2 i uke 3 og senere (`:1243`).
3. Ferske merker i uke 3 (`:1376`).

Sporgrenen krever `!bCame` (`ArrivalDo`, `S47Crosstalk.cpp:204`), og for en lokker er `bCame` alltid sann. **En lokker i uke 2 legger derfor aldri merket i bakken.**
- Krokaktens egne merker (farm_lights → `FS47FreeformDirector::Finish`, `S47FreeformDirector.cpp:2298-2300`) legges uten `MarkNext`, altså «som før».
- I normalt spill ser spilleren merket i bakken i uke 2 bare ved en fanget akt som ikke er en lokker og som ble avvist. Det er det motsatte av designregelen for uke 2: merket = «sendt for å bli funnet», bare på lokkere (TOTAL-PAKKE 2.2 og 2.4 G) [vedtatt 2. des 23:13 som pakke].

**Prøvebildet beviser ikke dette.** `ground_w2.png` er laget med `MarkNext` + `ArmFarm` direkte (`S47MarkWorldShotsTest.cpp:218-222`). Prøvekommentaren (`:31-34`) viser selv til `:1194/:1202/:1242` som veien i spill, uten å se at `:1194/:1202` er stengt for lokkere.

**Det som faktisk synes på bildet** [opplevd i bygg, `ground_w2.png`, d245 før GROUND-SEEN]:
- Én blek skive i lyskjeglen og en ku som står midt på merkene.
- Ingen fire avtrykk, ingen krok.
- Teksten om saken ligger over den nedre delen.

GROUND-SEEN skal rette dette med mørkere kjerne, kant og 1,85 m mellom avtrykkene, og skal holde flokken unna ringen [integrert, `S47HiveMark.cpp:30`, `S47FarmSite.cpp:286-430`]. Den er ikke sett.

**Øremerket.** Det gule øremerket i det fjerde merket [integrert, `S47FarmSite.cpp:607-609`] har ingen tekst og kan ikke plukkes opp. Spilleren kan ikke ta det med hjem eller koble det til noe. Det er pynt, ikke et spor.

**Merket ødelegges av saken.** I `ground_w4.png` lukker spillet saken selv mens spilleren står ved merket: «that is enough to close the question ... Assessment filed: Animals and weather» [opplevd i bygg]. `SettlePieces → ConcludeCase(Line,0,true)` arkiverer saken med den skjulte årsaken når det er nok biter (`S47CasesWard.cpp:205-210`, `S47FreeformCases.cpp:677`).
- Hovedfunnet i uka får stempelet «dyr og vær» i samme sekund som spilleren ser det, uten at spilleren har valgt noe.
- Klovavtrykkene (`HoovesFor`) peker samme vei.
- Det kan være slik det skal være for en vanlig sak, men på Hives merke tar det knekken på skrekken.

### 1.5 Mulig fartøy eller skapning

**Fartøyet.** UfoClose sitt fartøy bærer merket bare i uke 3 og 4. Uke 2 avviser alt som ikke er en lokker (`S47MarkWorldShotsTest.cpp:37-40`, `S47HiveMark.cpp:126`) [integrert].
- På `lights_w3.png` og `lights_w3_beat.png` er fartøyet en liten rosa klump midt i et stjernebilde.
- Halve tiden står en tekst om en defekt antennemotor over det: «ARRAY ALARM / S-05 / NO DRIVE ... buy one at Caliche» [opplevd i bygg].
- **Det største øyeblikket i uka konkurrerer med en handleliste.**

**Skapningen** ved merkene (site_visit) kommer etter terningen (`SiteVisitChance`, rundt 0,6, `S47FarmSite.cpp:583`), etter timeregelen og etter nærkontakt-porten.
- Jakten bruker ekte sikt, lykt, huking og lyd [integrert, `S47FieldChase.h:7-20`].
- Interessen bygger seg opp i tre hørbare trinn (`HuntFelt`, `S47FarmSite.h:120-131`). Det er bra og kan leses.
- Ingen bilder viser en skapning ved merkene på gården. Skyggemannen på `lit_cmp.png` står rett opp og ned i lyskjeglen på SARO-tunet. Det er en posert prøve, ikke en jakt.

### 1.6 Veien hjem

- Aftermath (lyden fra stedet i bilradioen, lykta som hakker) kommer bare etter en jakt spilleren har overlevd (`AftermathWith`, `S47FarmSite.h:140`).
- En rolig natt ved merkene gir ingen ting på veien hjem.
- WalkieEcho «på vei hjem» står i uke 2-tabellen (TOTAL-PAKKE, natt 8), men ikke for natt 10.

### 1.7 Hva som merkes natt 11

- Å se merkene på 6 m med lykt registreres (`GroundSeen`, `S47FarmSite.cpp:745`). Hive lener seg da mot bakken, men på høyst 30 % av sine rolige netter [integrert]. Det er usynlig for spilleren.
- Rapporten om merkene i dagslys finnes (`DaylightText`), men merkene ryddes kl. 12 (`ClearAt`).
- Natt 11 i TOTAL-PAKKE har merket i telefonringen (tre ring og en fjerde). Den kanalen er kuttet av `MarkFewer` [vedtatt 3. des 08:45].
- **Natt 11 har altså ingen kanal som svarer på det spilleren så natt 10.** Fantasien bryter på «bruk det på en senere vakt».

---

## 2. Svar på spørsmålene

### 2.1 Hvor ser spilleren, og kan det forsvinne?

| Øyeblikk | Spilleren ser på | Kan det forsvinne? | Spor før eller etter |
|---|---|---|---|
| Lokkeren | TUNE-zoomen, et lite felt | Ja: spilleren er ved OPS eller ute og får ingen glipp-rad (`:1117`) | OPS-linja med peilingen (ett klikk dypere), men å følge den gir ingenting uten fangst |
| Saken | Skjermteksten | Nei, men den peker et annet sted | Blyantmerke |
| Krokakten (lysene) | Veien gjennom frontruta | **Ja: lysene venter ikke på lokkeren** (`S47FreeformDirector.cpp:2205`) | Merkene etter lysene, men ikke som Hive-merket |
| Merkene | Bakken i lyskjeglen | Står til kl. 12 | Dagslysrapporten, gipsavstøpning, klovavtrykk |
| Fartøyet | Himmelen | Ja, det er et forbipass | Ingenting i uke 2 |

Problemet går igjen: hver kanal krever at spilleren ser i én retning til ett bestemt minutt, og to av dem tar fra hverandre (TUNE eller OPS, himmelen eller skjermteksten).

### 2.2 Fra signal til sted, og hva spilleren må oppdage selv

- Fra signalet til sirkelen er det godt nok [integrert].
- Fra sirkelen til punktet finnes det ingen landemerker. Det er ingen lavt hengende støvsky, ingen ku som står og stirrer, ingen fortsatt lyd fra stedet. Lyden fra stedet (`SoundIn`) virker bare innenfor 140 m (`S47FarmSite.cpp:758`), og radiusen er 260 m.
- Fra merkene og videre finnes det ingen spor som leder ut. Øremerket er dødt, og avtrykkene peker ingen steder.
- Det spilleren må oppdage selv er bra i prinsippet: at fire merker er en krok, og at OPS-linja hører til samme ting.
- Men alt dette er tegnet så svakt at bare den som allerede vet det, ser det [opplevd i bygg: `tune_w2`, `ground_w2`].

### 2.3 Valg i øyeblikket

| Valg | Hva spilleren ser | Hva spilleren tar med hjem | Risiko | Merke |
|---|---|---|---|---|
| Bli og observere | Lysene i sin tid, merkene | Ankomstrapporten, utsagnet i saken | Bygger interesse i tre trinn | integrert |
| Gå nærmere | Merkene på 6 m med lykt | En usynlig tilbøyelighet hos Hive | Lykta øker siktavstanden | integrert |
| Ta bilde | Merkene på bildet, fjerde punkt på lysbildet | Bilde. «Merket betaler aldri» (TOTAL-PAKKE 2.3.4) | Blitsen avslører spilleren (`FlashSeen`, `S47FarmSite.h:236`) | integrert |
| Gjemme seg | Ingenting nytt | Ingenting | Lavere synlighet (`S47Sneak`) | integrert |
| Trekke seg ut | Ingenting | Ingenting, ingen glipp-rad for lokkeren | Ingen | integrert |

Bilde gir bevis, nærhet gir ingenting spilleren kan se, og å trekke seg ut koster ingenting. Det mangler en ting å vinne ved å bli. Det mangler også en kostnad ved å dra som kommer tilbake neste natt, slik UFOHistorie30 har det med AGAIN-raden («En glipp kommer igjen én gang, verre», README). Den er ikke integrert for lokkere.

### 2.4 Tre spillere

**A. Går glipp av det første tegnet** (står ved OPS når bæreren går).
- Ingen glipp-rad, ingen AGAIN.
- Saken sender hen øst og ryggraden sender hen vest. Lokkeren har aldri skjedd.
- Gruveraden (`S47SpineWeek1.cpp:119`) venter og gir en lapp neste morgen. Det er det eneste som bærer.

**B. Tar en annen vei** (følger OPS-peilingen 212 eller saken i stedet for sirkelen).
- Ingen ankomst og ingen merker, fordi `Ear.Promised` krever fangst.
- Saken kan stenge seg selv med «Animals and weather».
- Hen kommer hjem med en vanlig sak.

**C. Trekker seg tidlig ut** (ankommer og kjører straks).
- Krokakten har kanskje allerede gått.
- Uten jakt er det ingen Aftermath, og neste natt kommer ingen ting tilbake.
- Det koster ingenting, og spilleren lærer at det er trygt.

**Jakt i bygg.** Det mulige bygget på dette skiftet er låven (`ArmBarn`, den ene ventende skapningen. Låvetaket er unntatt fra `RoofEnds`, så besøket fortsetter innendørs, `S47FarmSite.h:241-243`).

| Rute | Hva som finnes | Merke |
|---|---|---|
| Hovedinngangen | Skyvedøra i sørgavlen (`barn.py:19`) | integrert |
| Med hovedinngangen sperret | Gangdøra i sørskuret (`barn.py:71-72`), noen få meter fra skyvedøra på samme fasade. Det er ingen trapp, ingen åpning i nord (nordskuret har bare et vindu 1,2-1,85 m opp, `:81`) og ingen dør i vest | integrert |
| Sikt | En skapning ved skyvedøra ser begge utgangene. Det finnes ikke noe siktbrudd mellom dem | integrert |
| Scenen barn_in | Slamrer «the only» døra bak spilleren (`S47FarmScares.cpp:96`), og spilleren må skyve den opp igjen | integrert |
| Bygningsregelen (AGENTS.md linje 50, 53, 56) | Brutt for låven | vedtatt regel, brudd integrert |

Våningshuset har rundløype, D02/D03 og T2 på papiret (`AldereteFarmV2/UNREAL_BYGGEPLAN.md:50-54`). Det er ikke kontrollert i bygg her.

### 2.5 Referansespill: Alien: Isolation, bevegelsessporeren

**Situasjonen.** Når spilleren løfter sporeren, kommer skjermen i fokus og bakgrunnen blir uskarp. Pipene kan trekke romvesenet til seg.
- Ledende designer Hugh Langley: «With the motion tracker blurring the background, we wanted every action to have a risk associated» ([TechRadar](https://techradar.com/news/gaming/the-technology-of-fear-how-alien-isolation-will-scare-you-back-to-the-1970s-1267946/2)).
- Spilleren bytter informasjon om omgivelsene mot informasjonen på skjermen ([GameSpot](https://www.gamespot.com/articles/baked-in-the-past-the-lo-fi-sci-fi-of-alien-isolation/1100-6418409/)).
- Lyden fra sporeren kan trekke romvesenet ([Wikipedia](https://en.wikipedia.org/wiki/Alien:_Isolation)).

**Hva spilleren merker og gjør.** Det er et valg mellom instrumentet og verden. Spilleren senker sporeren for å se og løfter den for å vite. Spenningen stiger fordi å se på instrumentet er en handling med en pris.

**Slik kan det overføres, med det som finnes:**
- **SARO:** TUNE-zoomen er sporeren. Når et Hive-bærer er inne, kan rommet bak skjermen bli mørkere og tettere. Det finnes allerede i FloorDip/Omen.
- **Merket som pris.** Mens spilleren holder skiva på bæreren de sekundene fangsten tar, kan noe skje i vinduet bak, for eksempel at skålene snur seg (`S47DreadArray`). Da betyr fangsten «jeg så bort».
- **Ute:** bilens peiler og lommeradioen er sporeren. Når spilleren holder radioen opp for å finne midten av sirkelen, kan lykta senkes, og skapningens interesse (`HuntFelt`) kan øke litt.
- **Vaktsyklusen:** et instrument som brukes ute, lagrer det det har hørt. Det spilleren tar med hjem, er båndet, ikke en tekst.

---

## 3. De tre viktigste bruddene, rangert

### Brudd 1. Den lokkede ankomsten venter ikke og legger ikke merket

**Kode:**
- `S47Crosstalk.cpp:1141` (`bool bCame = E.bLure;`)
- `S47Crosstalk.cpp:204` (sporet krever `!bCame`)
- `S47FreeformDirector.cpp:2205` (lysene venter bare når Dale har gitt oppdraget)
- `S47FreeformDirector.cpp:2300` (`Arm` uten `MarkNext`)

**Følger:**
- Lokkeren i uke 2 er selve agnet, og den legger aldri Hive-merket i bakken.
- Krokakten kan være ferdig før spilleren kommer fram.
- Bildet `ground_w2.png` er iscenesatt og viser en vei som spillet ikke tar.

**Løsning med det som finnes:**
- Sett `bCame` for lokkere til «krokakten vist i natt» (`S47HiveAuthor::ShownTonight(HookActName(Night), Night)`, som allerede brukes på `:1233`). Da holder `PromiseStep` krokakten til spilleren kommer, og sporgrenen kan gå.
- La `LightsWait` ta `bTold || CrosstalkPromised(LightPlace)`.
- Kall `S47CrosstalkMark2::Ground` i `Director::Finish` når `LightPlace` er krokaktens sted i kveld.
- Kjør MarkWorldShots på nytt gjennom fangst og ankomst, ikke gjennom `ArmFarm`.

### Brudd 2. Tre pekere og en lapp som sier SARO på samme natt

**Kode og dokumenter:**
- `S47PointOut.cpp:122` (bare gårsdagens peilinger)
- `:110-113` (lokkerens sted holdes ikke av)
- `S47SpineWeek1.cpp:118-120` (gruva mot vest)
- UFOHistorie30 README («Ett TONIGHT-kort om gangen»)
- DECISIONS 26. nov («Ett Dale-oppdrag om gangen»)
- Bilde: `ground_w2.png` (saken peker øst mens spilleren står ved gården, og lappen sier «SARO, Right PC»)

**Følger:** Spilleren kan ikke vite hva som er kveldens spor. Lokkeren drukner i mengden.

**Løsning:**
- La `PointOut::PickFor` ta med kveldens fangede CROSSTALK-sirkel (`Day==Today` med `NoteCrosstalk`) som `EWhy::Bearing` først.
- Legg lokkerens sted til i `Held` når den ikke er fanget, slik at saken ikke peker et tredje sted.
- La ryggradsraden for natt 10 vike når `S47HiveAuthor::HookNight==10` er fanget. Det er den samme én-om-gangen-regelen som `S47EventsWait::CallFate`.
- Skjul jobblappen øverst til venstre når spilleren er ute av SARO og ikke har noen jobb ute. HUD-stigen er allerede «én dommer» [vedtatt, DECISIONS linje 498].

### Brudd 3. Det spilleren ser, blir stemplet eller glemt med en gang

**Kode og bilder:**
- `S47CasesWard.cpp:205-210` og `S47FreeformCases.cpp:677` (saken lukker seg selv med den skjulte årsaken)
- Bilde: `ground_w4.png`, «Animals and weather» ved Hive-merket
- `S47FarmScares.cpp`/`S47FarmSite.cpp:607` (øremerket er dødt)
- `MarkFewer` kutter telefonen natt 11
- Natt 11 har ingen kanal som svarer

**Følger:** Fantasien «kom hjem med det og bruk det på neste vakt» får ingen ende. Funnet blir enten bortforklart eller borte.

**Løsning:**
- Hindre `SettlePieces` i å lukke saken i den natta en bit kommer fra et sted med `CurMk.bShow`. La saken vente til spilleren tar avgjørelsen ved OPS (`ConcludeCase` finnes).
- Gjør øremerket til et funn med den vanlige opplukkingen (`RecordEvidence` med nøkkelen `ear_tag_d<night>`). La OPS-linja neste natt ha peilingen fra SARO til merket (`OpsMarkLine` med `bBrg`). Da peker det spilleren tok med hjem, mot neste lokkested.
- Legg til en AGAIN-rad for en oversett lokker, ved hjelp av «missed»-raden som allerede finnes i ryggraden (STATUS, nattryggraden).

**Utenfor de tre:** låven bryter bygningsregelen (2.4). Prioriter den før en jakt i låven slås på for alvor.
