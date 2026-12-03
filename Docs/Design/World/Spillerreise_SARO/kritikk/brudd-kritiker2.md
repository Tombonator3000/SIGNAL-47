# Bruddrunde, kritiker 2: oppfatning og handling

Jeg har prøvd å bryte samlet-vakt-utkast.md (utkast 1) ut fra hva spilleren oppfatter og kan gjøre. Kodehenvisningene gjelder HEAD `b54604434`. Ingenting er kjørt.

Hvert brudd har tre deler:
- **Galt:** hva som går galt.
- **Merkes av:** hvilken spiller som oppdager det. A = går glipp av første tegn, B = tar en annen rute, C = trekker seg tidlig, alle = alle tre.
- **Endring:** hva vakta bør si i stedet.

## 1. De tre spillerne gjennom vakta

### Spiller A står ved OPS kl. 21:30 når lokkeren går

**A1. Vakta har ingen gren for den som ikke fanget lokkeren.**
- Galt: Tabellen sier at kilen og saken peker på samme sted, men kilen finnes bare etter en fangst. Uten fangst peker saken etter dagens regel (gårsdagens peiling eller et sted ingen har nevnt) et helt annet sted. Det eneste sporet er OPS-linja, og den ligger ett klikk ned under SHOW EARLIER WORK. Å kjøre etter peilingen 212 gir ingenting, fordi ventingen og ankomsten krever fangst (`Ear.Promised`, S47Crosstalk.cpp:871, :902).
- Merkes av: A.
- Endring: En lokker som går forbi uten fangst, gir likevel kveldens sted. Saken peker dit med årsaken «Bearing», og OPS-linjas peiling settes på kartet som en vid sirkel (`NoteCircle`, større spredning enn ved fangst). Kroken venter på ankomst også da. Fangsten gir smalere sirkel og mer tid, ikke selve muligheten.

**A2. Uken skal lære spilleren merket, og nettopp A ser det ikke.**
- Galt: Vakta legger lærdommen for uke 2 på TUNE-zoomen. A ser den aldri, og ingen annen kanal viser den fjerde den natta.
- Merkes av: A.
- Endring: For den som ikke fanget lokkeren, keyer monitorhøyttaleren i kontrollrommet motivet én gang, svakt, når spilleren går forbi mottakeren. Det er samme mekanisme som uke 4 (S47Crosstalk.cpp:1251), og den brukes bare én gang i uke 2.

**A3. Vakta lover noe tidsstempelet ikke gjør i uke 2.**
- Galt: Vakta sier «OPS-loggen får den fremmede linja med feil klokkeslett». Feil klokkeslett er designet for uke 3 (TOTAL-PAKKE 2.4 D). I uke 2 er stempelet nå-tid (O, ops_w2.png: 23:30:00 ved klokka 23:36).
- Merkes av: alle.
- Endring: Uke 2 bruker sekunder, ingen avsender og LY, som integrert. Ta bort «feil klokkeslett» fra uke 2.

### Spiller B kjører mot gruva eller følger saken i stedet

**B1. Ryggradsraden for natt 10 står fortsatt.**
- Galt: Vakta nevner ikke ryggradsraden «OLD MINE / ... west side» (S47SpineWeek1.cpp:118-120). Den venter på spilleren og sender en lapp neste morgen. B får to kort, og «ett sted per natt» er brutt i koden.
- Merkes av: B.
- Endring: Vakta sier at ryggradsraden for natt 10 vike for lokkeren når lokkeren går. Kortet viser bare lokkerens sted, og gruveraden flytter til en senere natt. Natt 14 har sjakten, så gruva kan flyttes dit.

**B2. Stillheten forutsetter at spilleren går de siste 200 m.**
- Galt: Siste 200 m til fots skal gi stillhet. Spilleren som kjører helt fram, hører motoren og får ingen stillhet. Merkene sees også bare til fots med lykt innen 6 m (`GroundSeen`, S47HiveMark.cpp:471). Kjører B rundt i sirkelen med frontlys, finner hen ingenting og drar.
- Merkes av: B, og C som ikke går ut av bilen.
- Endring: Stillheten kobles til avstand, ikke til om spilleren går. Innenfor 200 m stopper sirissene uansett. Kjører spilleren, går radioen i bilen over til bærerens motiv i 10 s (Aftermath-mekanismen bruker allerede bilradioen). Frontlysene treffer støvskyen (Haze, som allerede finnes). Da er stedet synlig fra bilen.

**B3. Peilingen fra lysets retning er en usynlig fortsettelse.**
- Galt: «Retningen blir peilingen på neste natts OPS-linje» er bare tekst neste natt. B, som ikke så lyset, får linja likevel og forstår ikke at den henger sammen med noe.
- Merkes av: B.
- Endring: Linja kommer bare til den som så lyset. Den som ikke var der, får en AGAIN-rad.

### Spiller C kommer fram, ser merkene og kjører

**C1. Vakta motsier seg selv om hva det koster å dra.**
- Galt: Det står både «Trekker hen seg: ingenting mer i natt» og «Løpe: han står ved bilen når den starter». Den som løper, blir straffet, mens den som går rolig, slipper.
- Merkes av: C.
- Endring: Behold flukten og gi den en synlig pris som ikke stenger veien. Når bilen starter, står figuren i speilet, ikke ved døra. FarmScares sin regel «the way to the truck always open» gjelder. Neste natt står merkene kortere tid, og OPS-linja mangler peilingen. Det er prisen.

**C2. Kroken venter og blir aldri utløst.**
- Galt: Når kroken venter til spilleren kommer, og C drar før lyset stiger, kommer kroken aldri. Vakta sier ikke hva som skjer da.
- Merkes av: C.
- Endring: Lyset stiger senest 90 s etter ankomst, uansett hva spilleren gjør. Drar spilleren før det, ser hen lyset i speilet på vei bort (kameraøyeblikket finnes, TOM-1127-21). Det gir AGAIN-rad med «seen leaving».

## 2. Hendelser som forsvinner mens spilleren ser på noe annet

**I1. Lyset holder i 3 s mens spilleren ser ned.**
- Galt: Lyset holder hvitt i 3 s, men spilleren ser ned i bakken med lykta på merkene. Vakta legger begge i samme rad, og 3 s rekker ikke at spilleren løfter blikket.
- Merkes av: alle.
- Endring: Forvarsel: sirissene stopper, lykta synker (FloorDip eller Omen) og trykket kommer i ørene. Lyset holder til kameraet har vært rettet over horisonten i 1 s, og høyst 20 s. Så forsvinner det i én retning.

**I2. Fartøyet går over bilen.**
- Galt: Fartøyet passerer over bilen mens spilleren kjører, og takkanten skjuler alt over 20 grader.
- Merkes av: B og C.
- Endring: Vakta legger fartøyet lavt foran mesaen, i fartsretningen eller i speilet, aldri rett over bilen.

**I3. Skjermtekst dekker hendelsene.**
- Galt: Saken og jobbteksten dekker nedre tredjedel av bildet (O, ground_w2.png og lights_w3.png).
- Merkes av: alle.
- Endring: Mens et merke vises eller lyset er oppe, holdes alle skjermtekster tilbake (køen finnes, s47.ui.DangerPriority).

## 3. Valg som ikke synes

| Valg i vakta | Hva spilleren ser i dag | Endring |
|---|---|---|
| «Gå inn i mønsteret er Hive-akten» | Ingenting | Står spilleren i det fjerde merket, blir lyden fra bakken stille, og lykta flimrer én gang. Ellers kutt valget. |
| «Vent på bedre peiling» | Andre peiling finnes bare når en kile allerede er tegnet (`WedgeNow`, S47Crosstalk.h:226). Første lokkenatt i uke 2 er en sirkel, ikke en kile | Ta bort valget fra natt 10, eller la EXT-05-telexen krysse sirkelen. Rett også «Peilingen tegnes som kile» til «sirkel». |
| «Nærme seg: høyere oppmerksomhet hos Hive» og «Hive husker valget» | Usynlig | Det som skal merkes neste natt: OPS-linjas avstand (LY) hopper ett trinn nærmere for den som gikk nær, og står stille for den som slukket lykta. |
| «Ta øremerket» | Øremerket kan ikke plukkes opp, og det har ingen tekst (S47FarmSite.cpp:607) | Bruk den vanlige opplukkingen (`RecordEvidence`) og et album-bilde. Rett også «kua med øremerke 25 i lyset»: øremerket tilhører den savnede kua og ligger i det fjerde merket, ikke på en ku. |
| «Fotoet viser et fjerde punkt» | Fjerde punkt er designet for bilder av lys (`PhotoStage`), ikke av bakken. Det synes først etter fremkalling | Si det slik, eller la fjerde punkt gjelde lyset spilleren fotograferte. |

## 4. Steder der vakta krever at spilleren leser

| Steg | Hva spilleren må lese | Hva som kan bære det uten tekst |
|---|---|---|
| Velg spor | Kortet og saken | Blyant på kartet og lyden i monitoren |
| Peilingen | Kartet åpnes med TAB | Peileren i bilen. I uke 2 finnes den ikke før en kile er tegnet |
| Stillheten | Uten forvarsel er stillhet bare stillhet | Uke 1 må vise stillhet før noe kommer, minst én gang |
| Kom hjem | Arkivering, Ward og telex | Fremkallingen i mørkerommet, der bildet selv viser hva spilleren så |
| Neste vakt | Reyes-notat og OPS-linje | Merkene står igjen i dagslys, og gjerdet er trampet ned i retningen lyset gikk |

**Endring:** Hver overgang i tabellen i vakta skal ha minst én bærer som ikke er tekst. Der det mangler, lag en kolonne «uten tekst».

## 5. Figuren er feil vesen

- Galt: Skyggemannen i lyktkanten på en Hive-lokkenatt bryter TOTAL-PAKKE 2.3.2: merket hører alltid Hive til, og Hive viker for kryptidene. `s47.cryptid.FigureShade` står av til Tom sier ja (DECISIONS 3. des). Spilleren lærer at merket og Skyggemannen hører sammen, og natt 29 slutter å gi mening.
- Merkes av: alle.
- Endring: Natt 10 er det den bleke (P) fra Hive, eller de små grå. Skyggemannen kommer aldri på en natt med merke.

## 6. Låven og våningshuset

**L1. Låven har ingen fluktvei med hovedinngangen sperret.**
- Galt: Vakta nevner låven bare som brudd. Med figuren ved skyvedøra finnes bare gangdøra noen meter bort på samme sørvegg (barn.py:19, :71). Det er ingen siktbrudd mellom dem, ingen åpning i nord eller vest og ingen trapp. barn_in slamrer døra bak spilleren (S47FarmScares.cpp:96).
- Merkes av: B, som går inn i låven for å skjule seg.
- Endring: Natt 10 holder enten låven stengt for besøk (`ArmBarn` ikke på lokkenatt), eller gir den en nordre gangdør og en høyrygg av høy som bryter sikten mellom de to sørdørene. Prøv med sperret skyvedør i blokkmodellen før en jakt slås på.

**L2. Våningshuset er ikke prøvd.**
- Galt: Rundløypa og D02, D03 og T2 i huset står bare på papiret (UNREAL_BYGGEPLAN.md:50-54). Status er «Under arbeid», og S47FarmV2RouteTest er ikke vist kjørt her.
- Merkes av: B og C, som søker ly i huset.
- Endring: Vakta skal ikke sende spilleren inn i huset som ly før rutetesten er kjørt grønn med D01 og T1 sperret.

**L3. Fluktveien blir stengt.**
- Galt: «Han står ved bilen» gjør bilen til en felle i en åpen mark der den er den eneste fluktveien.
- Merkes av: C.
- Endring: Se C1.

## 7. Mindre rettelser

- **Merkenes varighet:** Merkene står til kl. 12 (`ClearAt`, S47FarmSite.cpp:589), ikke 18:00. Skal de stå til 18:00, er det en kodeendring. Ellers skriv 12:00.
- **Spilleprøven:** Hopper man til natt 10 kl. 20:00 med «vanlig tilstand», kan ingen ha lært merket i uke 1. Prøven bør starte natt 8 eller 9, ellers måler spørsmål 5 ikke læring.
