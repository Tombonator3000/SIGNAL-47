# 03 Hierarkiet i spill: hvem ser, hvem gjør, hvem bestemmer

**Status:** Under arbeid. Designforslag. **Gjelder:** lagets figurer i Freeform, nettene 1–30. **Sist kontrollert:** 27. november 2026.

Rollene står i [ALIEN_AGENDA](../ALIEN_AGENDA.md) [D, vedtatt 24. nov]. Figurenes beslutningseiere finnes i koden [K: `H/S47SmallOne.h`, `H/S47PaleOne.h`, `H/S47TallOne.h`]. Det som mangler, er at spilleren kan **se** rangordenen. Spillet sier den aldri. Spilleren skal slutte seg til den fra atferd og spor.

## 1. Tre nivåer

| Nivå | Hvem | Hva de gjør | Hva de aldri gjør |
|---|---|---|---|
| **Observere** | Lysdronene (øynene), Nordic (observatøren), de små (måler og titter) | Ser, måler, kartlegger. Melder videre: ser en drone spilleren nær, stiger oppmerksomheten [K: ALIEN_AGENDA, `H/S47Attention.h`] | Tar noen. Jakter lenge |
| **Utføre** | Den bleke (prøvetakeren), krabben (redskapet), lyset ved henting | Tar prøver, bærer, leter etter den som er valgt (mål `Refind` [K: `H/S47AlienProfile.h:84`]) | Bestemmer hva som tas |
| **Bestemme** | Den høye (lederen). Cosmic svarer for laget etter et stort opptak | Avgjør. Tar bare det som er sikkert. Holder posisjon og venter på en åpning [K: ALIENPROFILER] | Løper. Viser seg uten grunn |

The Hive er lagets felles hode over alle tre [K: `H/S47Hive.h`]. Den velger nattens taktikk etter det laget har sett av spilleren. Hives lynne og læring styrer **hvor** og **hvor ofte**. Hierarkiet styrer **hvem** som kommer når.

## 2. Slik reagerer hvert nivå når spilleren blander seg inn

| Det spilleren gjør | Observatørene | Utførerne | Den som bestemmer |
|---|---|---|---|
| Ser på avstand, stille | Fortsetter, men melder (oppmerksomhet litt opp) | Fortsetter arbeidet | Ingenting |
| Lyser med lykta | De små dukker og trekker seg [K: `H/S47VisitAttention.h`]. Dronene stiger rett opp | Den bleke stanser og lytter, så går den mot siste sted den så lyset | Snur hodet. Venter |
| Fotograferer uten blits | Dronene kommer nærmere neste natt [F] | Ingenting straks | Hive blir forsiktigere: «sett og fotografert» [K: HIVE «Humør»] |
| Fotograferer **med blits** | Alle ser det [K: `H/S47CameraKit.h:19–22`] | Jakten begynner fra blitsens sted | Kommer ut og ser selv (nøkkelscene 2) |
| Jager eller stirrer lenge | Fra natt 5 fryser en kropp som stirres på, og går når blikket går [K: `H/S47Stare.h:8–15`] | Den bleke markerer spilleren som valgt [F] | Hive blir dristigere [K: HIVE] |
| Griper inn i en prøvetaking | De små sprer seg | Den bleke slipper prøven og leter etter spilleren | Den høye kommer til stedet. Fra uke 3: venter ved SARO |
| Beholder originaler på SARO | Dronene går til permen sitt vindu [F] | Krabben henter i uke 4 [K: `P/S47AgendaOriginals.cpp`, via SA] | Taktikken «ta det som er beholdt» [K: HIVE] |
| Svarer lysene med lykta (CE-5) | Cosmic svarer [K: `H/S47Exposed.h`] | Ingenting direkte | Natta blir mer utsatt [D 21. nov] |

## 3. Slik kan spilleren lese hierarkiet

Hvert tegn er en scene i 05–08. Ingen tekst sier hva tegnet betyr.

| Tegn | Hva spilleren ser | Første gang | Hva spilleren kan slutte |
|---|---|---|---|
| **De stanser når den tredje kommer** | To små måler ved fartøyet. Den høye kommer ut. De små stanser, senker hodet og trekker seg et skritt bakover | Natt 9 (nøkkelscene 2) | Den høye bestemmer over de små |
| **Jakten brytes når lederen kommer** | En liten følger spilleren mot gjerdet. En lav tone. Den lille stopper midt i et steg og går tilbake | Natt 12 (kirka) | De små jakter ikke på egen hånd |
| **Øynene kommer før hendene** | En drone ser spilleren nær ved antennene. Innen en time finner den bleke spilleren der ute | Natt 10 | Dronene melder. Den bleke kommer etter meldingen |
| **Han står der hver gang** | Nordic står langt unna ved skjulet, ved kirka, ved posten og ved antennefeltet. Han nærmer seg aldri | Natt 5, sett på et bilde natt 6 | Noen ser på arbeidet, ikke på spilleren |
| **Lyset svarer etter** | Etter en bortføring kommer et kort lys høyt oppe, alltid | Natt 17 | Noen tar imot det som er tatt |
| **Krabben bærer** | Crawleren krysser veien med noe i klørne | Natt 7 | Den er et redskap, ikke et dyr |
| **Den bleke kommer tilbake til samme person** | Betjenten mistet tid i oktober 1985. Han tas natt 17. Har spilleren selv mistet tid, eller sett ham tas, kommer den bleke til spilleren natt 19 | Natt 17–20 | De finner igjen dem de har tatt før |
| **De holder avstand til de rare** | Natta Red Hill lyser, går dronene den andre veien. Ved kinoen med Skyggemannen er det ingen droner | Natt 11, 22 | Laget og cryptidene er ikke det samme |

**Prinsippet:** ett tegn per scene, vist to ganger før det betyr noe. Første gang er det rart. Andre gang er det et mønster. Tredje gang kan spilleren bruke det.

## 4. Hvordan atferden endrer seg med det spilleren har gjort

Hive husker allerede hva spilleren gjør [K: HIVE «Minne»]. Historien legger ett lag oppå: **hva laget har oppdaget om spilleren**. Det er fire trinn. Trinnene er en fortolkning av oppmerksomheten [K] og Hives minne, ikke et nytt tall [F].

| Trinn | Hva laget vet | Utløses av (det som finnes) | Hva som endres |
|---|---|---|---|
| **0 Ukjent** | At noen jobber på SARO | Start | Kartlegging. Dronene over antennene |
| **1 Sett** | At operatøren går ut | Drone har sett spilleren nær, eller et bilde av en figur | Dronene ses der spilleren pleier å være. De små titter inn |
| **2 Valgt** | At operatøren samler dem | Blitsbilde, nærbilde av lederen, jakt, eller første tapte tid | Den bleke kan finne spilleren igjen (`Refind`). Lyset kan stå over spilleren |
| **3 Sikker** | At operatøren har det de leter etter | Originaler beholdt i uke 3, eller spilleren har stått på varden etter rom 6 | Den høye venter ved SARO. Fluktruter blir avskåret |

En spiller som aldri går ut, kommer også til trinn 2. Da skjer det på SARO: originalene og lyttingen gjør dem interessante (Hives taktikk «arbeide på stasjonen» [K]). Det sikrer at historien går videre uten valgfrie spor ([10](10_KONTROLL.md)).

## 5. Regler som holder hierarkiet sammen

1. Hver figur gjør bare sin rolle [D: ALIEN_AGENDA regel 1]. En liten jakter aldri lenger enn til lederen sier stopp.
2. Den høye er aldri første figur spilleren møter på en natt. Noen andre har sett først.
3. Det som tas, tas av utførerne. Lederen er til stede, eller lyset svarer etterpå.
4. Etter en bortføring hviler laget [D: ALIEN_AGENDA regel 3; K: Hive «natta etter en bortføring holder laget seg lavt»].
5. Cryptidene bryter alle disse reglene, fordi de ikke er laget. Det skal kjennes annerledes: ingen droner, ingen lyd som varsler, ingen leder.
6. **Ny regel [NY-M, S]:** når en leder er innen 40 m av en liten som jakter, avbryter den lille og går til lederen. Det er én linje i `FS47SmallOne` sin beslutning (mål `Hold` når lederen er nær). Det er tegnet «jakten brytes når lederen kommer».
7. **Ny regel [NY-M, S]:** når lederen kommer ut av fartøyet, går de små til «stå» i 4–6 s med hodet ned. Det er en positur og en tilstand, ingen ny AI.
