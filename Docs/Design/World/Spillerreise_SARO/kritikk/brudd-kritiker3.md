# Bruddrunde, kritiker 3: SARO, feltarbeid, økonomi og buen mot Ward og natt 30

3. desember 2026. Gjelder `samlet-vakt-utkast.md` (utkast 1). Jeg har lest koden, men ikke endret eller kjørt noe.

**Merking:**
- **[V] vedtatt:** står i et vedtatt designdokument.
- **[I] integrert:** finnes i koden. Fil:linje er oppgitt.
- **[U] utkastet:** står i vakta.

Stier: `P/` er `unreal/Signal47/Source/Signal47/Private`, og `H/` er `.../Public`.

Bruddene står i rekkefølge etter hvor alvorlige de er.

---

## B1. Å bli hjemme er gratis, og å løpe overalt lønner seg for natt 30

**Hva går galt:**
- **Å bli koster ingenting.** I raden «Velg spor» står det at den som blir, får en AGAIN-rad neste natt [U]. Vakta sier ikke at AGAIN er verre.
  - Den lønnsomme planen er da: ta pultlønna i natt og følg lokkeren på AGAIN-natta, når felttaket ($60 i uka, `H/S47Freeform.h:709`) og merketaket (10 i uka, `:725`) fortsatt er åpne [I].
  - Utkastet sier også at den som trekker seg, får «ingenting mer i natt». Den forsiktige får altså verken opplevelse eller kunnskap. Prisen for en ignorert lokker, ShadowPass, vises bare ute (`P/S47UfoTropes.cpp:176`) [I].
- **Å løpe overalt blir premiert.** Natt 30 skal lese «hvor mange Hive-steder spilleren faktisk sto i» [U].
  - Det belønner den som kjører til hver sirkel, står der et sekund og drar uten å ta noen risiko.
  - Penger og Ward-merker har tak i uka, men denne tellingen har ikke noe tak.

**Hvem merker det:**
- **Den som optimaliserer:** oppdager i uke 2 at det lønner seg å vente på AGAIN.
- **Den som samler:** oppdager i uke 3 at det er nok å stå i ringen.
- **Den forsiktige:** opplever at det ikke skjer noe på SARO i lokkernetter, og konkluderer at spillet er tomt.

**Endring i vakta:**
- **AGAIN skal være verre, som vedtatt.** Regel 3 i 04 og eksemplene fra natt 9 og 10 i 05 sier at en glipp kommer igjen én gang, under verre forhold [V]. I tabellen blir det for eksempel: «AGAIN neste natt: senere, mørkere, kroken nærmere, uten kile, bare sirkel».
- **Den som blir, får vite noe, ikke ingenting.** På lokkerminuttet skriver OPS-loggen en pålogging på CONSOLE 1, og arrayet står feil når spilleren går ut. Natteoperatøren (Dread30) og LureAway (`P/S47HiveAuthor.cpp:805`) finnes alt [I]. Utkastet må si at disse også vises for den som er inne, ikke bare for den som er borte.
- **Natt 30 skal ikke telle steder, men bekreftede rapporter.** Det som teller, er feltrapporter Ward har bekreftet (se B2), høyst én per uke. Fire uker gir da høyst fire, uansett hvor mye spilleren løper.

---

## B2. «Spilleren arkiverer selv» og «Ward bekrefter i batch» går i stykker mot telexen og ukestaket

**Hva går galt:**
- **Utkastet sier to ting som ikke går sammen.**
  - I raden «Kom hjem» står det at Ward bekrefter tre om gangen.
  - Samme rad sier at telexen om morgenen svarer på det spilleren skrev.
  - Svarer telexen hver morgen, er hver rapport fasit enkeltvis, og batchen faller bort.
- **To valg er for lite.** Med bare «Animals and weather» eller «Unexplained» blir en batch på tre en ren gjetteoppgave. En spiller som merker alt som «Unexplained», får alltid rett, fordi alle Hive-netter er Hive.
  - Obra Dinn virker fordi hver rad har mange felt og mange mulige svar.
- **Den forsiktige får aldri svar.** Hun har kanskje én eller to Hive-rapporter i uka, og tre i samme batch kommer aldri. Rapportene fra natt 28 og 29 rekker ikke en mandag før Wards brev dag 30.
- **Ukestaket gir dobbel lønn.** Hvis bekreftelser gir Ward-merker i tillegg til fotomerkene, får samme hendelse betalt to ganger, og taket mister poenget (`H/S47Freeform.h:725-727`) [I].

**Hvem merker det:**
- **Hvem som helst ved første morgentelex:** ser fasiten og forstår at batchen er pynt.
- **Den som tester systemet:** finner ut at «alltid Unexplained» gir full pott.
- **Den forsiktige:** får aldri noen bekreftelse og tror systemet ikke virker.

**Endring i vakta:**
- **Morgentelexen bekrefter bare mottak.** Den sier «FILED, NOT CHECKED». Teksten «has not been checked» finnes alt (`P/S47Freeform.cpp:6672`) [I].
- **Ward svarer bare i mandagsnotatet** (`P/S47EvidenceStanding.cpp:102`) [I], og i brevet dag 30 med den siste batchen.
  - Hun sier «N of your M field reports agree with the station's log», og ikke hvilke.
  - Høyst én batch i uka. Rapporter som er ført opp, rulles videre til neste uke.
- **Raden får tre felt i stedet for ett binært valg.** Alle tre gjenbruker noe som finnes:
  - samme minutt på arrayet, ja eller nei (`S47FreeformMinute`)
  - hva som var der: merker, lys eller skikkelse
  - om det var samme hendelse som signalet, ja eller nei
- **Fasiten er Hive-journalen for natta.** En rad bare med «Unexplained» uten de andre feltene teller ikke som riktig.
- **Bekreftelse erstatter fotomerker for Hive-hendelser.** Den skal ikke komme i tillegg, og den teller innenfor samme ukestak på 10.

---

## B3. Skyggemannen på et Hive-sted bryter tilfluktsregelen for natt 29

**Hva går galt:**
- Raden «Valg under risiko» setter Skyggemannen i lyktkanten på lokkerstedet natt 10 [U]. Det bryter tre vedtatte ting:
  - **Merket og kryptiden møtes ikke.** «Hvor merket mangler, er Hive ikke», og kryptidnetter er Hive-stille (TOTAL-PAKKE 2.3 regel 2 og del 3) [V].
  - **Bryteren er av.** Skyggemannens kropp på `figure_near` (`s47.cryptid.FigureShade`) står av til Tom sier ja (DECISIONS 3. des) [V].
  - **Kinoen mister grunnen sin.** Kinoen er tilflukt natt 29 nettopp fordi kryptidene og Hive ikke deler sted. Tom krever at et tilfluktssted har en grunn spilleren merker (DECISIONS 3. des) [V]. Har spilleren sett Skyggemannen og merket sammen natt 10, er den grunnen borte.

**Hvem merker det:**
- **Den oppmerksomme:** når hun kommer til natt 29, gir det ingen mening at kinoen med Skyggemannen skal være tryggere enn gården.
- **Tom:** ser at det går mot det han nettopp har sagt nei til.

**Endring i vakta:**
- **På lokkerstedet natt 10 kommer en av lagets egne:** `figure_near` i Hives form (den bleke). Den er allerede planlagt fra 23:00 av spinen (`P/S47SpineBeats.cpp:8`) [I].
- **Skyggemannen tas ut av vakta.** Hvis han skal være med i uke 2, må det være på en kryptidnatt uten merke, og bare når Tom har slått på `s47.cryptid.Arc`.

---

## B4. Natt 30 kan bare lese en del av det vakta lover, uten nye systemer

**Hva går galt:** av fire ting vakta vil at natt 30 skal lese, finnes bare noen.

| Natt 30 skal lese | Status |
|---|---|
| Steder spilleren sto i | Finnes som `S47Hive::PlaceNightsBefore` og PlaceMemory [I]. Men se B1: dette er feil mål |
| Bilder arkivert som «Unexplained» | Finnes ikke. Det trengs et nytt felt per bilde |
| «Om spilleren trakk seg» | Finnes ikke. Vakta sier heller ikke hva det skulle endre |
| Sluttbildet fra egen rull | `S47PhotoLab` finnes [I], men rekkefølgen er farlig, se under |

**Rekkefølgen for sluttbildet:**
- Rulleteksten startes av `CreditsDue`. Det skjer når brevet er lest, ROUTING er sendt, klokka er 08 til 19, spilleren er på SARO og det er rolig (`H/S47Predecessor.h:130`) [I].
- Det kan skje dag 31 før rullen fra natt 30 er fremkalt.
- Utfallet Gone har ingen natt 30.

**Hvem merker det:**
- **Den som går rett inn morgenen dag 31:** får rulleteksten før bildet.
- **Den som ble tatt for tredje gang:** får ikke se noen finale.

**Endring i vakta:** natt 30 skal lese bare to ting som allerede finnes.
- **Wards utfall** (`Predecessor->Result()`). Det bestemmer hva laget henter, via `S47AgendaOriginals` Retrieve mot permen i arkivet [I].
- **Antall bekreftede feltrapporter** (B2), høyst fire. Det bestemmer hvor mange av spillerens egne bilder som henger på arkivveggen. Det er de bildene laget går forbi, eller tar.

**Sluttbildet:**
- `CreditsDue` får et nytt vilkår: rullen fra natt 30 er fremkalt, eller spilleren har ingen rull.
- «Om spilleren trakk seg» strykes fra utkastet.
- Gone får ett eget avsnitt: brevet til neste operatør er slutten (som vedtatt i 04).

---

## B5. Natt 10 som mønster gjør måneden forutsigbar

**Hva går galt:**
- Tabellen har fast rekkefølge og faste tider:
  - CROSSTALK rundt 21:30
  - én kile og ett sted
  - stillhet de siste 200 m
  - merker, så lys som holder i 3 s
  - over 60 s, så skikkelse
  - retningen lyset forsvant i, blir neste natts OPS-linje
- **Spilleren lærer manuset fort.** Brukt som mal for alle lokkernetter kan spilleren det utenat før natt 12: «se lyset, gå før 60 s».
- **Kjeden «neste natt» kolliderer med historien.**
  - Natt 11 er kirka i 06. I TOTAL-PAKKE er natt 11 uten peiling.
  - Natt 12 er ukesaken, og der viker Hive.

**Hvem merker det:**
- **Den som spiller mye:** merker i uke 2 at hver tur er lik.
- **Alle:** merker at natt 11 og 12 sier «følg retningen» og samtidig sender dem til kirka.

**Endring i vakta:** skriv at tabellen er formen for **uke 2**. Skill tydelig mellom det som er fast, og det som varierer.

- **Fast:**
  - ett sted per natt
  - kroken venter på spilleren
  - merket følger ukeregelen
- **Varierer:**
  - Rekkefølgen av merker, lys og skikkelse trekkes av Hive.
  - Skikkelsen utløses av en handling, ikke av en klokke. Eksempler: spilleren går inn i mønsteret, tar blits eller slår av lykta. Tiden på 60 s strykes.
  - Lyset som holder, kommer høyst én gang i uka (samme budsjett som `s47.hive.LoudSlots`) [I].
- **Ukeregelen muterer** (TOTAL-PAKKE 2.2) [V]:
  - Uke 3: merket ligger der før noe har skjedd, så den som drar tidlig, finner merker uten akt.
  - Uke 4: det fjerde merket ligger ved bilen.
- **Retningen havner på OPS-linja neste Hive-natt**, ikke neste natt. Natt 11 og 12 følger historien.
