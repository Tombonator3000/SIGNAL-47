# Kritiker 1: UFO-møter, vesener og skrekk, natt 10 (uke 2)

3. desember 2026. Lest i hovedkopien (`b54604434`, grenen `codex/ufo-historie-runde11-20261128`), bare lesing. Ingen motor, ikke noe spill kjørt.

**Merking:**
- **vedtatt**: står i DECISIONS, UFOHistorie30 eller TOTAL-PAKKE, ikke nødvendigvis i kode.
- **integrert**: lest i koden med fil og linje, ikke sett.
- **opplevd i bygg**: sett i et bilde fra et installert eller pakket bygg, med filnavn.

Alle bildene jeg har sett, er fra fikstur-kjøringer der spilleren og hendelsen er flyttet på plass ("explicit event fixtures", `markworld-shots-d245/result.json`). Ingen av dem viser en naturlig natt 10.

## Dom i fem linjer

1. Natt 10 finnes i tre utgaver som ikke er like:
   - Historien (05, «Øynene melder») har dronen ved skål 3 og den bleke fra hakket.
   - TOTAL-PAKKE har Hive stille, CROSSTALK tom og Red Hill som kryptid.
   - Koden har nattryggradens lys over skålene kl. 20:30, Hives lokker med en spor-akt på land og kanskje ukens fartøy.

   Skiftet vi følger, går bare i koden, og der er det ingen som forteller spilleren at de tre henger sammen.
2. Spilleren får to pekere som ikke peker samme sted: CROSSTALK-kilen og OPS-saken OUT ON THE LAND. Midt ute på marka står lappen fortsatt på «SARO, Right PC». Dette er opplevd i bygg.
3. Bakkemerkene er sett i bygg som en svak ring i lyktkjeglen. Krok-mønsteret (tre og den fjerde) kan ikke leses i bildet, og saken lukker seg selv med «Assessment filed: Animals and weather» uten at spilleren velger noe. Begge deler er opplevd i bygg. Mysteriet blir avvist i samme øyeblikk som det blir sett.
4. Fartøyet er sett i bygg bare som en liten rosa blomst rett over hodet (senit), uten landskap. Det gir ikke ærefrykt.
5. Den eneste skapningen som kan få spilleren til å trekke seg på natt 10, er `figure_near` etter rapporten fra lysene. Den er integrert, men ikke sett. Årsaken (lyset så deg) står bare på papiret: feltnotatet beskriver noe spillet aldri viser.

---

## 1. Hva ser og hører spilleren?

### Kart over natt 10 slik koden faktisk kjører den

| Tid | Hva | Status | Bevis |
|---|---|---|---|
| 20:30– | Lave lys over skålene (`dusk_orb`). De venter på at spilleren er på SARO. Står spilleren ute innen 40 m i 4 s, er spilleren «sett». | integrert | `S47SpineBeats.cpp:8` (s47.spine.Weeks24b), `S47SpineBeatsPlay.cpp:147-160`, `S47SpineBeats.h:79` |
| samme | Det spilleren faktisk ser: lysene stiger rett opp og flykter når spilleren kommer nær. Én gang i spillet kommer også toasten «A low light moves between ... Worth a photograph.» | integrert | `S47FreeformDirector.cpp:2108, 2112-2123` |
| 20:00–23:00 | Hives lokker på TUNE: tre topper og en fjerde ved TUNED-streken, hvite blokker i fossefallet | opplevd i bygg | `tune-shots-d243/tune_w2.png` (07-MAY-86, dag 10) |
| samme | OPS-loggen: `23:30:00 1419.63 212 -16 LY . . . .` | opplevd i bygg | `tune-shots-d243/ops_w2.png` |
| ved fangst | Uke 2 etter første sirkel: bare en kile fra SARO. Spilleren trenger en andre peiling (bilens retningsfinner eller EXT-05-telexen) før det blir en sirkel. | integrert | `S47Crosstalk.cpp:65, 495, 518-526` |
| ved fangst | Hookens akt i uke 2 er alltid et spor på land: `farm_lights`, `landing_trace`, `cattle_ring`, `carcass`, `truck_tracks` eller `cairn_stones` | integrert | `S47HiveAuthor.cpp:295` |
| samme natt | OPS-saken OUT ON THE LAND peker ut ett sted: «the open ground east of the highway: nobody has named it to you yet» | opplevd i bygg | `markworld-shots-d245/ground_w2.png`, `S47PointOut.cpp:90`, stedet `balloon` i `S47EventPlaces.cpp:74` |
| ute | Bakkemerkene som Hives merke | opplevd i bygg som ring, krok-mønsteret ikke lesbart | `ground_w2.png`. Leseløftet GROUND-SEEN (`9ccf17364`) kom etter bildet og er bare integrert. |
| 22:15– | Ukens fartøy (kvote 1 i uke 2), en lydløs passering 60–100 m opp i 20 s, sirissene stopper 4 s før | integrert for natt 10; opplevd i bygg bare for natt 17 og 24 | `S47UfoClose.h:13-21, 60-64`, `lights_w3.png`, `lights_w4_beat.png` |
| 23:00– | Har lysene rapportert, legges `figure_near` til «der spilleren er» | integrert | `S47SpineBeatsPlay.cpp:162-190` |
| hjem | LureAway: noe er galt på SARO når spilleren kommer tilbake | integrert | `S47HiveAuthor.cpp:52` |

### Én klar UFO-observasjon som gir ærefrykt

- **Det som finnes:** ukens fartøy (`s47.ufo.CraftWeekly`).
  - Stillheten kommer før det: sirissene og gulvet under senga går til null.
  - Så glir et strukturert fartøy over spilleren, 60–100 m opp og 20–60 m til siden, uten lyd, med lamper som pulserer, mens det dunker lavt i brystet (`S47UfoClose.h:13-21`). **Integrert.**
- **Det som er sett:** `lights_w3.png` og `lights_w4_beat.png`. Kameraet peker rett opp, og fartøyet er en rosa tre-lapp på omtrent 100 px i et bilde på 1920 px, med et lysspor under seg. Det er ingen horisont, ingen mesa og ingen skala. Rammen på dag 17 har attpåtil en ARRAY ALARM-toast over seg. **Opplevd i bygg, og svakt.** Lampenes blomstring dekker skroget, så det leses som et lys og ikke som en maskin.
- **Hvorfor ærefrykten uteblir:**
  - Passeringen er lagt rett over spilleren (Side 20–60 m, Alt 60–100 m). En spiller som går med blikket mot horisonten, ser den bare hvis hen tilfeldigvis titter rett opp i løpet av 20 sekunder.
  - Ærefrykt krever skala mot noe kjent: skålene, mesaen, gårdslampa.
  - Tom har bestemt at det ikke skal sies noe i øyeblikket. Da finnes det ingen annen grunn til å se opp enn at sirissene stopper i 4 s.
- **Nattryggradens lys over skålene kl. 20:30 er et bedre ærefrykt-øyeblikk.** De står mot kjente silhuetter, de er tett på, og de er på SARO. I koden flykter de bare når spilleren kommer nær. **Integrert, ikke sett.**

### Ett møte med en skapning som får spilleren til å vurdere å trekke seg

- **Det som finnes for natt 10:** `figure_near` (`S47Happenings.h:68-69`).
  - En skikkelse på åpen mark som er borte når den blir sett, og som står nærmere neste gang.
  - Slutten er et lys som kommer ned over den som fortsatt er ute (S47Taken). Porten er åpen ute fra natt 8, etter 23:00 i uke 2.
  - Skikkelsen legges til fra 23:00 bare når lysene over skålene «så» spilleren, og bare når ingen annen fare er planlagt (`S47SpineBeatsPlay.cpp:176-190`). **Integrert, ikke sett i bygg.**
- **Skyggemannen er sett** (`shade-shots-d245/shade_6m_edge.png`): en svart, 196 cm høy silhuett mellom skålene, tydelig mot gatelysene. Det er det beste vesenbildet i settet. Men på natt 10 i et vanlig spill er den **av**:
  - `s47.cryptid.FigureShade` står på 0 og venter på Tom (`S47Cryptid.cpp:24`).
  - Skyggemannen-scenarioet gjelder Plaza fra natt 22 (`S47ShadowMan.cpp:11`).
  - Bildet var en fikstur på natt 9 (`DevShadeAt`).
- **Konklusjon:** det skumleste vesenet som faktisk er sett, kommer ikke på natt 10. Det som kommer på natt 10, er ikke sett.

---

## 2. Før, under og etter: fra vanlig skift til nysgjerrighet, uro, fare og etterspill

**Før (SARO).**
- Kortarbeid ved høyre PC (`ops_w2.png`: 3C 286, PSR, HI strip).
- Lysene over skålene fra 20:30 er det første rare. **Integrert.**
- CROSSTALK på TUNE er den første nysgjerrigheten. Merket i uke 2 er lesbart (`tune_w2.png`, **opplevd i bygg**).
- **Brudd:** spilleren må holde FREQUENCY-skiva på bæreren mens den keyer. Toasten som sier det, kommer én gang per lagring (`S47Crosstalk.cpp:76`). Den som ikke tilfeldigvis er på TUNE mellom 20 og 23, får bare OPS-linja.
- OPS-linja er sterk i form, men gir ingen handling. Den har peiling (212), ingen avstand spilleren kan bruke, og ingen sirkel.

**Under (ute).**
- Nysgjerrighet går over til uro bare hvis spilleren finner frem. Spilleren har en kile (uke 2), en sak som peker et annet sted (`S47PointOut.cpp:122` bruker bare *gårsdagens* peiling, `B.Day==Today-1`) og en lapp på skjermen som sier «SARO, Right PC, Tonight» (`ground_w2.png`, **opplevd i bygg**).
- Ved merkene er det en ku, en ring og en lang toast midt i bildet (`ground_w2.png`). Toasten er saksspråk («Bring in what you find there»), ikke skrekk. Den kommer samtidig med at spilleren står i lyktkjeglen, og dreper øyeblikket.
- Faren (`figure_near`) avhenger av at spilleren ble «sett» ved skålene kl. 20:30–21. Spilleren får aldri vite at det var der den ble avgjort. Feltnotatet sier «stopped dead over me and held there» (`S47SpineBeats.cpp:151`), men lysene i spillet flykter (`S47FreeformDirector.cpp:2112-2123`). Notatet beskriver altså noe spillet aldri viser. Dette er det mest presise eksemplet på Toms «skjer på papiret».

**Etter (hjem og natt 11).**
- LureAway legger noe galt på SARO når spilleren kommer hjem. **Integrert, ikke sett.**
- Saken lukker seg selv: «OUT ON THE LAND: that is enough to close the question ... Assessment filed: Animals and weather» (`ground_w4.png`, **opplevd i bygg** på dag 24). Konklusjonen er sakens skjulte frø (`S47FreeformCases.cpp:677`), ikke det spilleren så. Spilleren står over Hives merke, og spillet arkiverer det som dyr og vær.
- Merkene ryddes neste morgen (`S47FarmSite.h:25-26`, «until the next morning»). Det finnes ingen dagstur for å fotografere eller støpe dem i ro.
- TOTAL-PAKKE sier at natt 11 er feil samtale 03:10:44 (Dread30 WrongCall) og ikke har noen kobling til merkene. Det spilleren tok med hjem fra natt 10, blir ikke brukt natt 11. Hive lærer at spilleren så bakken (`S47FarmSite.cpp:745`, NoteNoticed), men det merkes først som flere bakkemerker senere, ikke som en følge natt 11.

---

## 3. Stillhet: forventning eller venting, mønster eller brudd

**Når stillhet er forventning:** når den er et varsel som har lovet noe før.
- Sirissene som stopper 4 s før fartøyet (`S47UfoClose.h:14-16`), er riktig form.
- Men 4 s er for kort til å snu seg, og natt 10 er første gang i uke 2. Spilleren har ikke lært tegnet ennå.

**Når stillhet blir venting:**
- Mellom lokkeren (20–23) og akten (`HookLure`, aldri før 22:15 for fare, `S47HiveAuthor.cpp:321`) og videre til `figure_near` kl. 23:00 kan det gå 1–3 timer uten at noe forteller spilleren at natten fortsatt er åpen.
- Hvilen kortes bare for kort med klokkeslett (05 «Vekkeregelen»). En CROSSTALK-sirkel er ikke et kort.

**Problemet er at det er for mange stillhetstyper, og de betyr forskjellige ting allerede i uke 2:**

| Stillhet | Betydning | Kilde |
|---|---|---|
| Sirissene stopper | Fartøy | UfoClose |
| Død luft | Planlagt akt om 30–90 s | `S47HiveAuthor.cpp:577-588` |
| «For stille» | Kryptid, Hive viker | `s47.cryptid.Quiet` |
| FloorDipLies | Mørket senkes uten fiende fra uke 2 | DECISIONS 3. des |

Fire stillheter med fire betydninger i samme uke gir ingen regel spilleren kan lære. Den som skal kunne lese et brudd i uke 3, må først ha lært regelen i uke 2.

**Når mønsteret skal gjentas, og når det skal brytes:**
- **Uke 2:** Hives tegn skal stemme hver gang. Sirissene stopper, så kommer fartøyet. Merket på TUNE, så finnes merket på bakken der kilen peker.
- **Uke 3:** speilvendingen («den fjerde først», vedtatt) skal endre det spilleren tror.
- Det betyr at FloorDipLies ikke bør lyve på en lokkenatt før hookens akt er sett. Det er forenlig med Toms ja til FloorDipLies fra uke 2: løgnen beholdes, bare ikke den natta regelen læres.

---

## 4. Klar observasjon, men fortsatt et mysterium

Spillet har alt som trengs, men saksmaskinen kortslutter det:
- **Observasjonen må være klar:** fartøyet mot en kjent silhuett, merket lesbart i lyktkjeglen fra 5 m (GROUND-SEEN, integrert).
- **Mysteriet må stå åpent:** et funn med Hives merke skal ikke telle som en brikke som lukker OUT ON THE LAND automatisk med frøets «Animals and weather».
  - La den heller stryke «Animals and weather» (slik SAME MINUTE ON ARRAY: YES gjør, `S47FreeformMinute.cpp:5, 379`).
  - Da står spilleren igjen med «People and vehicles» eller «Not accounted for» og må selv velge.
- **Det som ikke stemmer, er kroken:**
  - Bildet fra mørkerommet viser ett punkt mer enn spilleren så (vedtatt, TOTAL-PAKKE 2.4 K).
  - OPS-linjas avstand er feil.
  - Merkene ligger der neste dag hvis spilleren kommer før 08:00.
- Ward leser ukens beste bilde i observasjonsord uten fasit (`s47.photo.WardReads`, vedtatt 22. nov). Det er riktig mekanisme, men den kommer først ved ukesvaret.

---

## 5. Referanse: Alien: Isolation, trusselmåleren og ventilene

Kilde: Tommy Thompson, «The Perfect Organism: The AI of Alien: Isolation», Game Developer: https://www.gamedeveloper.com/design/the-perfect-organism-the-ai-of-alien-isolation

- **Hva spilleren merker:** romvesenet er nær. Det er i synsfeltet, eller det er nær på bevegelsessensoren selv om det er i et annet rom.
- **Hva spilleren gjør:** gjemmer seg, leser sensoren og velger rute.
- **Hva regissøren gjør:** artikkelen beskriver en «menace gauge» som stiger når vesenet er nær, synlig eller nær på sensoren. Når måleren topper, trekker regissøren vesenet tilbake til ventilene: «when the alien is closer, the game is scarier, but we need to give players a break after a while.» I ventilene beveger det seg mot ventiler den regner med at spilleren går mot. Pausen er altså ikke tom. Den er et løfte om at faren venter foran deg.
- **Virkning på spenningen:** stillheten etter et nærmøte er forventning og ikke venting, fordi spilleren vet at vesenet er et sted og har en plan. Sensoren er pålitelig, og nettopp derfor er det skremmende når den viser noe.
- **Hvordan det tilpasses SIGNAL / 47:**
  - **Sensoren er mottakeren.** TUNE og walkien skal være pålitelige i uke 2: et signal betyr at noe er der. Det lærer spilleren å lytte. Løgnen kommer i uke 3, som vedtatt.
  - **Ventilene er Hives tilbaketrekking.** Når lysene ved skålene har sett spilleren kl. 20:30, skal pausen før 23:00 vise hvor de gikk: en peiling spilleren kan se, eller et blink i neste hakk som i 05. Da blir pausen et løfte og ikke tomrom.
  - **Fri ferdsel:** «ventilen» er en retning på kartet. Kilen fra CROSSTALK og retningen lyset forsvant i skal være samme linje.
  - **Analogt feltarbeid:** spilleren peiler med bilens retningsfinner, slik sensoren peiler i Alien.
  - **SARO-skift:** SARO er rommet der spilleren puster ut, men loggen fortsetter (OPS-linja). Det tilsvarer ventilene over hodet.

---

## 6. De tre viktigste bruddene, rangert

### 1. To pekere og en lapp som peker hjem: spilleren vet ikke hvor natta er

- **Bevis:**
  - `ground_w2.png` (opplevd i bygg): lappen sier «SARO, Right PC, Tonight», toasten peker på «the open ground east of the highway: nobody has named it to you yet».
  - `S47PointOut.cpp:90, 122`: saken bruker bare gårsdagens peiling, ellers neste ukjente sted.
  - `S47Crosstalk.cpp:65, 495`: CROSSTALK gir i uke 2 bare en kile som trenger en andre peiling.
  - Hookens akt kan ligge et helt annet sted enn saken (`S47HiveAuthor.cpp:295`).
- **Rettelse med eksisterende systemer:** i `S47PointOut::Choose` (kalt rundt `S47PointOut.cpp:122`) tar saken først en peiling fra i dag med `Why==NoteXWedge` eller `NoteXCross` (finnes i `FS47Places::Bearings`, se `S47Crosstalk.cpp:619, 629`), og velger målet til den peilingen.
  - Lappen og NOW-raden får samme sted (OUT ON THE LAND-planens id bærer stedet allerede, `S47PointOut.h:10-12`).
  - Bak en ny bryter, for eksempel `s47.case.PointOutTonight`, med 1 som standard.
- **Prøve:** fangst kl. 21 på dag 10, så skal saken, kilen og lappen nevne samme sted innen 2 s.

### 2. Merket blir sett og avvist i samme øyeblikk

- **Bevis:**
  - `ground_w2.png`: ringen er svak, og de fire merkene kan ikke skilles. GROUND-SEEN (`9ccf17364`) er bare integrert.
  - `ground_w4.png` (opplevd i bygg): «that is enough to close the question ... Assessment filed: Animals and weather».
  - Kode: `S47CasesWard.cpp:205-210` (`SettlePieces`) og `S47FreeformCases.cpp:677` (`ConcludeByPieces` velger sakens skjulte `Truth`).
  - Merkene er borte om morgenen (`S47FarmSite.h:25-26`).
- **Rettelse:**
  - En brikke fra et sted med Hives merke (`S47HiveMark::GroundSeen`, `S47FarmSite.cpp:745`) stryker «Animals and weather» på samme måte som `FS47FreeformMinute` gjør (`S47FreeformMinute.cpp:379`). Den lukker ikke saken.
  - Toasten i øyeblikket fjernes, og feltrapporten sier det etterpå, slik UfoClose allerede gjør.
  - Merkene med Hives merke står til 18:00 dagen etter (FarmSite `ClearAt`), så spilleren kan komme tilbake i dagslys med kamera og avstøpning.
- **Prøve:** markworld-bildet på dag 10 tatt på nytt. Testeren skal peke på «den fjerde» innen 3 s, saken står åpen etterpå, og «Animals and weather» er strøket.

### 3. Lysene på natt 10 melder på papiret, ikke på skjermen, og fartøyet står i senit

- **Bevis:**
  - Feltnotatet «stopped dead over me and held there» (`S47SpineBeats.cpp:151`) mot lys som flykter (`S47FreeformDirector.cpp:2112-2123`).
  - `figure_near` legges der spilleren er, uten retning fra lysene (`S47SpineBeatsPlay.cpp:180-187`).
  - Fartøyet er bare sett rett ovenfra (`lights_w4_beat.png`), og PassShape gir 60–100 m opp og 20–60 m til siden (`S47UfoClose.h:62-63`).
- **Rettelse:**
  - (a) På natt 10, når `OrbSawPlayer` utløses, holder ett lys seg 3 s rett over spilleren og blir hvitt (DuskOrb-tilstedeværelse, ingen ny modell). Så går det i rett linje mot en peiling. Den peilingen blir ankeret for `figure_near` kl. 23:00 i `PalePlanned`, så den bleke kommer fra den retningen lyset forsvant i.
  - (b) Ukens fartøy får ett av kameraøyeblikkene som finnes (TOM-1127-21) når sirissene stopper, og `PassShape` legges lavere mot horisonten (Side 80–150 m, Alt 40–70 m), så det passerer foran mesaen eller skålene.
  - Ingen tekst i øyeblikket, som Tom har bestemt.
- **Prøve:** bilde fra spillerhøyde med horisont. Fartøyet skal stå foran en kjent silhuett. Logglinja `spine night 10: the low lights saw the player` skal komme etter et synlig hvitt hold.

---

## Andre funn (kortere)

- **Tre versjoner av natt 10:** 05 (dronen ved skål 3, den bleke fra hakket), TOTAL-PAKKE 3 (Hive stille, Red Hill, «ingen merke») og koden (spine Drone10, Hive-lokker, ukens fartøy). En av dem må vinne. Ellers bygger agentene videre på hver sin.
  - Med `s47.cryptid.Arc 0` (står av til Tom sier ja) er natt 10 ikke en kryptidnatt i koden (`S47HiveAuthor.cpp:143-155`). Ifølge `S47Cryptid.cpp:23` er det bare Arc 1 som legger Red Hill fast til natt 10; med Arc 0 trekker frøet Red Hill på to eller tre netter i uke 2. Hive kan derfor lokke natt 10 med full kraft (`ops_w2.png` viser en linje med peiling 212 på dag 10).
- **Datoen i bildene:** dag 10 vises som 07-MAY-86. Historien sier april–mai, men critique4 fant allerede at kalenderen går foran testklokka. Det må sjekkes før noen skriver datoer i tekst.
- **ARRAY ALARM-toasten over fartøyet** (`lights_w3.png`): en jobbtoast oppå klimaks bryter Toms regel om ingenting i øyeblikket. Køen bør holde jobbtoaster mens `S47UfoClose` har en passering i gang.
- **Skyggemannen V2** er det beste vesenbildet (`shade_6m_edge.png`). Med FigureShade 0 kommer den ikke ut på marka før natt 22. Hvis Tom vil ha noe som får spilleren til å trekke seg i uke 2, er det å slå på FigureShade det raskeste, men det er Toms valg.
