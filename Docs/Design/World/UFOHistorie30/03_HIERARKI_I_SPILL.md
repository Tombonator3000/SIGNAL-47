# 03 Hierarkiet i spill: hvem ser, hvem gjør, hvem bestemmer

**Status:** Under arbeid. Designforslag. **Gjelder:** lagets figurer i Freeform, nettene 1–30. **Sist kontrollert:** 27. november 2026.

Rollene står i [ALIEN_AGENDA](../ALIEN_AGENDA.md) [D, vedtatt 24. nov]. Figurenes beslutningseiere finnes i koden [K: `H/S47SmallOne.h`, `H/S47PaleOne.h`, `H/S47TallOne.h`]. Det som mangler, er at spilleren kan **se** rangordenen. Spillet sier den aldri. Spilleren skal slutte seg til den fra atferd og spor.

## 1. Tre nivåer

| Nivå | Hvem | Hva de gjør | Hva de aldri gjør |
|---|---|---|---|
| **Observere** | Lysdronene (øynene), Nordic (observatøren), de små (måler og titter) | Ser, måler, kartlegger. Melder videre: ser en drone spilleren nær, stiger oppmerksomheten [K: ALIEN_AGENDA, `H/S47Attention.h`] | Tar noen. Jakter lenge |
| **Utføre** | Den bleke (prøvetakeren), krabben (redskapet), lyset ved henting | Tar prøver, bærer, leter der spilleren sist ble sett (mål `Refind` [K: `H/S47AlienProfile.h:84`]). Den bleke tar for laget ute (`ES47Taker::Pale` [NY-M, S: 10 #23]). Krabben kommer for ting, men kan ta den som står i veien (Crab [K]) | Bestemmer hva som tas |
| **Bestemme** | Den høye (lederen). Cosmic svarer for laget etter et stort opptak | Avgjør. Tar bare det som er sikkert (Tall, våkner på SARO [K: `H/S47Taken.h:28`]). Holder posisjon og venter på en åpning [K: ALIENPROFILER]. Har to lyder: **tonen** når den kommer (lederen er her og kan ta; de små stanser) og **trykket** når den merker spilleren (romlyden dempes som trykk i ørene, lavpass, og spillerens egen pust høres) [NY-I, S: 10 #32]. Full stillhet (Oz) brukes aldri som den høyes lyd. Den hører bare til store natt og lyset som står over | Løper. Viser seg uten grunn |

The Hive er lagets felles hode over alle tre [K: `H/S47Hive.h`]. Den velger nattens taktikk etter det laget har sett av spilleren. Hives lynne og læring styrer **hvor** og **hvor ofte**. Hierarkiet styrer **hvem** som kommer når.

## 2. Slik reagerer hvert nivå når spilleren blander seg inn

| Det spilleren gjør | Observatørene | Utførerne | Den som bestemmer |
|---|---|---|---|
| Ser på avstand, stille | Fortsetter, men melder (oppmerksomhet litt opp) | Fortsetter arbeidet | Ingenting |
| Lyser med lykta | De små dukker og trekker seg [K: `H/S47VisitAttention.h`]. Dronene stiger rett opp | Den bleke stanser og lytter, så går den mot siste sted den så lyset | Snur hodet. Venter |
| Fotograferer uten blits | Dronene kommer nærmere neste natt [F] | Ingenting straks | Hive blir forsiktigere: «sett og fotografert» [K: HIVE «Humør»] |
| Fotograferer **med blits** | Alle ser det [K: `H/S47CameraKit.h:19–22`] | Jakten begynner fra blitsens sted | Kommer ut og ser selv (nøkkelscene 2) |
| Jager eller stirrer lenge | Fra natt 19, i et fullt møte: en kropp fryser mens den ses og kryper nærmere når blikket går [K: `H/S47Stare.h:8–15`]. Koden har `BoldFrom=5`. Den må til 19 bak en cvar [NY-M, S: 10 #59] | Den bleke markerer spilleren som valgt [F] | Hive blir dristigere [K: HIVE] |
| Griper inn i en prøvetaking | De små sprer seg | Den bleke slipper prøven og leter etter spilleren | Den høye kommer til stedet. Fra uke 3: venter ved SARO |
| Beholder originaler på SARO | Dronene går til permen sitt vindu [F] | Krabben henter i uke 4 [K: `P/S47AgendaOriginals.cpp`, via SA] | Taktikken «ta det som er beholdt» [K: HIVE] |
| Svarer lysene med lykta (CE-5) | Cosmic svarer [K: `H/S47Exposed.h`] | Ingenting direkte | Natta blir mer utsatt [D 21. nov] |

## 3. Slik kan spilleren lese hierarkiet

Hvert tegn er en scene i 05–08. Ingen tekst sier hva tegnet betyr.

| Tegn | Hva spilleren ser | Første gang | Hva spilleren kan slutte |
|---|---|---|---|
| **De stanser når den tredje kommer** | To små måler ved fartøyet. Den høye kommer ut. De små stanser, senker hodet og trekker seg et skritt bakover | Natt 9 (nøkkelscene 2) | Den høye bestemmer over de små |
| **Tonen: lederen er her** | En lav, ren tone. De små stanser midt i et steg, senker hodet og går tilbake. Tonen: lederen er her. De små stanser, men lederen kan ta. Ser den høye deg etter tonen (trykket), er du dens. «De små» i denne regelen er alle lagets lavere figurer: de små, den bleke og dronene. Den høyes «merket deg» er trykket i ørene, ikke tonen | Hørt natt 5 (uforklart, åpner ingen port), forstått natt 9 eller 12 (`taught:tone`), betalt natt 12, porten inne natt 15, brukt natt 26 og 29, holdt i 47 s natt 30. Den låter litt annerledes hver gang (nærmere, lavere, lengre) | De små jakter ikke på egen hånd. Tonen gir et kort vindu mot de små, men er også varselet om at lederen kan ta |
| **Øynene kommer før hendene** | En drone ser spilleren nær, lyser hvitt og går i rett linje mot horisonten. Litt senere kommer den bleke fra den retningen [NY-M, S: 10 #46; tall i [09](09_JAKT_OG_BORTFORING.md#tall-for-byggerne)] | Natt 10 | Dronene melder. Bryt sikten med en gang, så kommer ikke hendene |
| **Han står der hver gang** | Nordic står langt unna: på ryggen ved skjulet (5), på knausen bak flaten, bare synlig med zoom (9), på mesaen bak byen i bakgrunnen av dinerparkeringen (17). Natt 26 er han borte for første gang. Natt 30 står han på knausen i vinduet mot øst. Natt 28 står han ved varden, nærmest hittil (40 m, MinM [K: `H/S47Cairn.h`]) | Natt 5, sett på et bilde natt 6. Bildene side om side natt 28 | Noen ser på arbeidet, ikke på spilleren |
| **Lyset står over før det tar** | Et svakt lys står stille over et sted før det går mot den som står der | Natt 17 (Darlene morgen 18, Dale natt 19). Aldri brukt mot spilleren før natt 18 (tegnporten [NY-M, S: 10 #22]) | Gå til en vegg, ikke ut på det åpne |
| **Lyset svarer etter** | Etter en bortføring kommer et kort lys høyt oppe, alltid | Natt 17 | Noen tar imot det som er tatt |
| **Krabben bærer** | Crawleren krysser veien med noe i klørne | Natt 7 | Den er et redskap, ikke et dyr |
| **Stirreregelen** | Den bleke står stille så lenge spilleren ser på den. Når spilleren snur seg mot telefonen kl. 03:10, står den halvveis nærmere | Natt 19. Aldri brukt før | Hold blikket. Gå baklengs |
| **De kommer tilbake til samme person** | Bensinstasjonsmannen mistet tid i oktober 1985 [D, webkode]. Han tas natt 17. Har spilleren selv mistet tid, eller sett ham tas, kommer den bleke til spilleren natt 19 [F] | Natt 17–20 | De finner igjen dem de har tatt før |
| **De holder avstand til de rare** | I mørkleggingen natt 22 går lagets lys i en bue rundt Plaza-kinoen, aldri over den | Natt 22 | Laget og cryptidene er ikke det samme. Kinoen er ly natt 29 |

**Prinsippet:** ett tegn per scene, vist to ganger før det betyr noe. Første gang er det rart. Andre gang er det et mønster. Tredje gang kan spilleren bruke det. **Ingen natt bruker et tegn mot spilleren før det er lært** ([09](09_JAKT_OG_BORTFORING.md#2-hva-det-spilleren-lærte-gjør-nå)).

## 4. Hvordan atferden endrer seg med det spilleren har gjort

Hive husker allerede hva spilleren gjør [K: HIVE «Minne»]. Historien legger ett lag oppå: **hva laget har oppdaget om spilleren**. Det er fire trinn. Trinnene er en fortolkning av oppmerksomheten [K] og Hives minne, ikke et nytt tall [F]. Hvert trinn får et synlig tegn, og spilleren kan gå ned igjen ved å holde seg usett to netter ([09](09_JAKT_OG_BORTFORING.md#valgt-hva-laget-vet-om-deg)) [NY-M, S–M: 10 #28].

| Trinn | Hva laget vet | Utløses av (det som finnes) | Hva som endres |
|---|---|---|---|
| **0 Ukjent** | At noen jobber på SARO | Start | Kartlegging. Dronene over antennene |
| **1 Sett** | At operatøren går ut | Drone har sett spilleren nær, eller et bilde av en figur | Dronene står over bilen på tunet i skumringen. De små titter inn |
| **2 Valgt** | At operatøren samler dem | Blitsbilde, nærbilde av lederen, jakt, eller første tapte tid | Et langt håndavtrykk i støvet på frontruta om morgenen, lengre for hver natt på trinnet (klokkene hører til lyset). Den bleke finner spilleren oftere (`Refind`). Lyset kan stå over spilleren fra natt 18 (lært natt 17) |
| **3 Sikker** | At operatøren har det de leter etter | Originaler beholdt i uke 3, eller spilleren har stått på varden etter rom 6 | Den bleke står i kanten av antennefeltet hver natt (SARO forstyrret ved retur er bare regelen «noen har vært her», ikke et valgt-tegn). Den høye venter ved SARO. Fluktruter blir avskåret |

En spiller som aldri går ut, kommer også til trinn 2. Da skjer det på SARO: originalene og lyttingen gjør dem interessante (Hives taktikk «arbeide på stasjonen» [K]). Det sikrer at historien går videre uten valgfrie spor ([10](10_KONTROLL.md)).

## 5. Regler som holder hierarkiet sammen

1. Hver figur gjør bare sin rolle [D: ALIEN_AGENDA regel 1]. En liten jakter aldri lenger enn til lederen sier stopp.
2. Den høye er aldri første figur spilleren møter på en natt. Noen andre har sett først.
3. Det som tas, tas av utførerne (den bleke, krabben) eller av lederen selv. De små tar aldri en person (ting kan de ta: lykta natt 7, kameraet natt 9). I koden velger terningene i dag Roswell (de små) som standard tar. Det må bli `ES47Taker::Pale` [NY-M, S: 10 #23; kontinuitet #7].
4. Etter en bortføring hviler laget. Porten er stengt i natta og natta etter [K: `s47.loop.TakenRest`, `P/S47Taken.cpp:68` på HEAD aeeb9a03d, standard fra 4 til 2 (Tom 27. nov) på branchen `claude/story-code1-20261127`; D: ALIEN_AGENDA regel 3]. Hvilen stenger bare selve bortføringen. Skremselen i hvilenettene koster likevel noe (natt 29 og 30, [09](09_JAKT_OG_BORTFORING.md#bortføringskalenderen)).
5. Cryptidene bryter alle disse reglene, fordi de ikke er laget. Det skal kjennes annerledes: ingen droner, ingen lyd som varsler, ingen leder.
6. **Ny regel [NY-M, S: 10 #5]:** når en leder er innen 40 m av en liten som jakter, avbryter den lille og går til lederen. Det er én linje i `FS47SmallOne` sin beslutning (mål `Hold` når lederen er nær). Tonen spilles når lederen kommer innen 40 m. Hive kan sende lederen når en liten eller den bleke har lett i ca. 30–40 s (sjanse etter trinn og uke), så regelen også gir situasjoner utenfor manus (gameplay #3). I ukesakene (natt 12 og 26) sender Hive alltid lederen.
7. **Ny regel [NY-M, S]:** når lederen kommer ut av fartøyet, går de små til «stå» i 4–6 s med hodet ned. Det er en positur og en tilstand, ingen ny AI.
8. **Tegnporten: hver bortføring, ute og inne, krever at et lært tegn kom i samme møte. Hvilen (to netter) og lærenatta stenger den uansett.** Ingen figur tar spilleren på et tegn spilleren ikke har lært ([09](09_JAKT_OG_BORTFORING.md#bortføringskalenderen)).
