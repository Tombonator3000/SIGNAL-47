# Spillerreisen fra SARO til feltet og tilbake

**Status** · Under arbeid (designgrunnlag, ikke integrert). **Gjelder** · Freeform, vakta som mønster for uke 2, og buen mot Ward og natt 30. **Sist kontrollert** · 3. desember 2026.

Bestilt av Tom 3. desember 2026 (kritisk designgjennomgang av skrekken og hele spillerreisen). Tre uavhengige kritikere fulgte samme vakt, natt 10, fra signalet på SARO til feltet og neste vakt. Deretter forsøkte de å bryte den sammensatte vakta. Rapportene ligger i [kritikk/](kritikk/). Gjeldende vedtak i [DECISIONS](../../../Active/DECISIONS.md) går foran ved motstrid.

Merking i hele dokumentet:
- **V**: vedtatt design.
- **I**: integrert i kode, med fil og linje.
- **O**: opplevd i bygg. Brukes bare med bilde eller logg. Alle bildene til nå er iscenesatte prøvebilder fra d243 og d245. Ingen naturlig natt 10 er spilt.

Spillerfantasien vakta skal innfri:

> Sjekk signaler på SARO → velg et spor → dra ut i verden → undersøk stedet → se eller møt fenomenet → ta et valg under risiko → kom hjem med det du har observert eller sikret → bruk det på en senere vakt.

## 1. Hvor dagens Freeform innfrir, og hvor reisen brytes

### Det som innfrir

- **Merket på TUNE i uke 2 og 4.** Tre like topper, og en fjerde som kommer for tidlig (O: tune-shots-d242/d243).
- **Den fremmede OPS-linja.** Den skriver seg selv blant stasjonens linjer (O: ops_w4_t1/t3).
- **Skyggemannen V2.** Han leses som en kontur i nattlys og blir kullsvart i lykta (O: shade-shots-d245). Bryteren `s47.cryptid.FigureShade` står av, så han hører ikke hjemme på natt 10.
- **Wards vurdering.** Den er en ærlig sjekkliste (I: S47Predecessor.cpp:160-198).

### De viktigste bruddene, i rekkefølgen spilleren møter dem

Alle tre kritikerne fant brudd 1 til 4 uavhengig av hverandre.

1. **Natt 10 finnes i tre til fem utgaver.**
   - UFOHistorie30/05 legger natta til skål 3 og «den bleke fra hakket».
   - TOTAL-PAKKE gjør den til en kryptidnatt.
   - Nattryggraden peker til gruva i vest (I: S47SpineWeek1.cpp:118).
   - OPS-saken OUT ON THE LAND peker til åpen mark øst for highwayen.
   - Lokkeren peker til gården.

   PointOut bruker gårsdagens peiling og holder ikke av lokkerens sted (I: S47PointOut.cpp:90, 110-122). Lappen sier «SARO, Right PC» også når spilleren står ute (O: markworld-shots-d245).

2. **Lokkerens krok venter ikke på spilleren, og merket legges aldri der kroken peker.**
   - `bCame = E.bLure` (I: S47Crosstalk.cpp:1141). Sporgrenen krever `!bCame` (:204).
   - Lysene venter bare når Dale har gitt et oppdrag (I: S47FreeformDirector.cpp:2205).
   - Bakkebildene er satt opp med ArmFarm direkte, og spillet tar aldri den veien.
   - Dette bryter vedtaket «hendelser venter på spilleren» (V: 26. nov).

3. **Saken avviser mysteriet i samme øyeblikk som det sees.**
   - OUT ON THE LAND lukker seg med «Assessment filed: Animals and weather» mens spilleren står ved Hives merke (O: ground_w4.png; I: S47CasesWard.cpp:203-210, S47FreeformCases.cpp:415, 526-541, 677).
   - Godt og halvt bevis teller likt.
   - Ukestaket er 10 merker, og to gode bilder fyller det (I: S47EvidenceStanding.cpp:132).

4. **Det spilleren lærer i felt endrer ikke hvordan neste signal leses.** Bare Hive lærer (I: PlaceMemory, LureLearn). Lokkerens signal og en ærlig lekkasje ser like ut.

5. **Ærefrykten mangler.**
   - Ukens fartøy er sett som en liten rosa klump rett over hodet, uten horisont, og dekket av en tekst om en antennemotor (O: lights_w3.png, lights_w4_beat.png).
   - Feltnotatet lover et lys som «stopped dead over me and held» (I: S47SpineBeats.cpp:151). I spillet flykter lysene (I: S47FreeformDirector.cpp:2112-2123).

6. **Stillheten kan ikke læres.** Fire ulike stillheter betyr fire ulike ting allerede i uke 2: sirissene stopper, død luft, «for stille» og mørket som lyver.

7. **Valg som ikke synes.**
   - Å gå nær registreres bare hos Hive.
   - Øremerket kan ikke plukkes opp.
   - Å trekke seg koster ingenting.
   - Å bli på SARO er gratis.
   - Etter ukestaket gir nye turer $0.

8. **Natt 30 leser ikke hva spilleren gjorde.** Lysshowet er det samme for alle, og OPS skriver «47 SEC» selv om Finale47 står av (I: S47SkyVisitors.cpp:1446, S47Tension.cpp:324).

9. **Låven bryter bygningsregelen.** Med hovedinngangen sperret er eneste vei ut gangdøra på samme vegg, uten siktbrudd (I: barn.py:19, 71). barn_in slamrer døra bak spilleren (I: S47FarmScares.cpp:96).

## 2. Anbefalt vakt (natt 10, uke 2), etter bruddrunden

Rammer som gjelder hele vakta:
- **Ett sted per natt.** En fanget lokker går foran ryggradens rad og PointOut. Ryggradens gruverad venter til en natt uten lokker.
- **Én høy hendelse per natt** (`s47.hive.LoudSlots`).
- **Vesenet er den bleke** (figure_near, som ryggraden allerede planlegger), ikke Skyggemannen.
- **Mørket lyver ikke** en natt der en Hive-krok er åpen og ennå ikke sett.
- **Hver overgang har minst én bærer som ikke er tekst.**

| Overgang | Spilleren oppfatter | Spilleren velger | Verden svarer | Merkes senere |
|---|---|---|---|---|
| Vakta starter | Ordinær jobb på OPS. Kl. 20:30 går ett lys over skålene og forsvinner mot øst (Drone10 fra ryggraden, nå i lokkerens retning). | Gjøre jobben, eller lytte på TUNE. | Rundt 21:30 kommer CROSSTALK på TUNE: tre like topper og en fjerde for tidlig. Den som zoomer, får en vid sirkel på kartet. | Lyset og signalet peker samme vei. |
| Velg spor | Sirkelen og OPS-saken peker på samme sted. Går spilleren glipp av fangsten, får hen likevel nattas sted som en vid sirkel på OPS. | Dra nå, eller bli. | Kroken venter på spilleren. Den som blir, ser påloggingen på CONSOLE 1 i lokkerminuttet. Natta etter kommer en verre AGAIN-rad (LureAway). | Å bli er trygt, men ikke gratis. |
| Dra ut | Veien, mesaen, kua med øremerke 25 i frontlysene. Lappen bytter fra jobben til stedet. Bilradioen tar opp motivet svakt de siste kilometerne. | Kjøre helt fram, eller parkere og gå. | Stillheten følger avstanden, ikke om spilleren går. Innenfor 150 m stopper sirissene, også for den som kjører. | I uke 2 betyr stillheten bare «noe er her». |
| Undersøk stedet | Fire avtrykk i bakken: tre like, og den fjerde for tidlig og trukket inn. Avtrykkene er decaler med presset kant og støv (`s47.hive.GroundFx`), og ingen ku står oppå. | Fotografere, eller gå inn i mønsteret. | Senest 90 s etter ankomst stiger et lys bak mesaen, under 30 grader over horisonten. Det venter i inntil 20 s til spilleren ser mot det, holder hvitt i 3 s og forsvinner i én retning. Ingen skjermtekst mens det står. | Fotoet av merkene viser et fjerde punkt i fremkallingen. |
| Valg under risiko | Den bleke i kanten av lykta, i retningen lyset forsvant. Den står når spilleren gjør noe: tar et bilde, går inn i mønsteret, eller roper. Ikke etter et fast antall sekunder. | Nærme seg for bilde, slukke lykta og gå baklengs, eller gå til bilen. | Nærme seg: bedre bilde, og Hive merker spilleren. Slukke: den er borte. Gå til bilen: den står i speilet når motoren starter, ikke ved bilen. | Prisen kommer natta etter, ikke i øyeblikket. |
| Kom hjem | Bilde eller bilder, egen observasjon. Merkene står til 12:00 dagen etter. | Skrive feltrapport med tre felt fra sakens egne valg: hva, hvor, årsak. | Saken lukker seg ikke av seg selv natta merket ble sett. Morgentelexen sier bare «FILED, NOT CHECKED». | Ward svarer i mandagsnotatet, og samlet i brevet dag 30. |
| Neste vakt | Ny OPS-linje neste Hive-natt med peilingen lyset forsvant i. Reyes kommer bare inn gjennom OPS-linja og kortveggen i rom 6. | Følge opp, eller la være. | Følger spilleren, møter hen neste merke tidligere enn ventet. | Bygger mot Ward og natt 30. |

Mønsteret gjelder uke 2. Uke 3 snur det, med den fjerde først og stillheten for ren. Uke 4 retter det mot spilleren selv. Natt 10 er ikke en mal for hele måneden.

## 3. Måneden

- **Første tydelige UFO:** natt 6-7, med det fjerde punktet i spillerens eget orbfoto. Første ærefrykt er natt 10, lyset som holder foran mesaen.
- **Første vesen:** natt 10-14, i kanten av lykta. Aldri før 22:00 eller natt 5 (V: Toms tidsgrenser).
- **Uke 3:** den fjerde kommer først, og stillheten er for ren. Den som har lært mønsteret, ser at noe er feil.
- **Uke 4:** merket peker på spilleren. Fartøyet går lavt foran mesaen.
- **Natt 30** leser det som finnes:
  - Wards utfall, altså hva laget henter fra arkivet.
  - Antall bekreftede feltrapporter, høyst én per uke.
  - Reyes-funn.

  Rulleteksten venter til rullen fra natt 30 er fremkalt. Gone får eget avsnitt.
- **Den som går glipp av et møte** får en AGAIN-rad som er verre. **Den som trekker seg** mister bildet og betaler natta etter, men mister ikke buen.
- **Tilfluktsstedet natt 29** krever `s47.cryptid.Arc`, som står av til Tom sier ja. Før det har det ingen grunn som spilleren merker.

## 4. De tre viktigste forbedringene, prioritert

1. **Én natt, ett sted, og kroken venter.**
   - Spilleren får: vet hvor hen skal og hvorfor. Det hen opplever, skjer når hen er der.
   - Gjenbruk:
     - `bCame` for en lokker betyr at krokakten faktisk er vist (ShownTonight).
     - LightsWait godtar et fanget signal.
     - Finish og ArmFarm legger merket på krokstedet.
     - PointOut tar kveldens fangede sirkel først og holder av lokkerens sted.
     - Ryggradens rad viker for en fanget lokker.
     - Lappen bytter når spilleren er ute.
   - Prøve: en blind spiller natt 10 kan peke på stedet og si hvorfor hen dro.

2. **Saken lyver ikke, og spilleren skriver rapporten.**
   - Spilleren får: det hen så, blir ikke avvist. Det hen skriver, får svar senere.
   - Gjenbruk:
     - FollowCause(LandLine, 2) for biter fra Hive.
     - Telexen «FILED, NOT CHECKED».
     - Ward svarer i mandagsnotatet, innenfor ukestaket.
     - Natt 30 teller bekreftede rapporter.
   - Prøve: en spiller som har sett merket, får aldri «Animals and weather» uten selv å velge det.

3. **Ett øyeblikk med ærefrykt og ett valg med følger.**
   - Spilleren får: et bilde hen husker, og en avgjørelse hen tok.
   - Gjenbruk:
     - Ukens fartøy (S47UfoClose) lavt foran mesaen.
     - Ett lys som venter på blikket og holder i 3 s.
     - figure_near i retningen lyset forsvant, utløst av spillerens handling.
     - Speilet når motoren starter.
     - LureAway for prisen natta etter.
   - Prøve: spilleren kan beskrive hva hen så og hva hen valgte, uten å ha lest det.

Samtidig: steng låven for besøk på lokkenatta til den har en nordre dør og siktbrudd og rutetesten er grønn med inngang og trapp sperret. Huset brukes ikke som tilflukt før samme test er grønn.

## 5. Spilleprøve uten ledende instruksjoner

- **Oppsett:** ny spiller, ny lagring som starter natt 8. Da har spilleren rukket å se merket på TUNE før lokkenatta. Spill natt 8, 9, 10 og 11 i vanlig tempo.
- **Eneste instruks:** «Du er nattoperatør. Gjør vakta.»
- **Observatøren noterer bare, og hinter aldri:**
  1. Legger spilleren merke til CROSSTALK på TUNE? Ser, zoomer eller kommenterer hen?
  2. Finner spilleren en grunn til å dra ut, og kan hen peke på stedet?
  3. Får spilleren øye på merkene i bakken og lyset foran mesaen?
  4. Hva gjør spilleren når den bleke står i kanten av lykta?
  5. Natt 11: Kan spilleren forklare hva hen lærte? Leser hen den nye OPS-linja annerledes?
- **Spørsmål etter prøven:**
  - «Hva hørte du der ute?»
  - «Hvorfor dro du dit?»
  - «Hva tror du skjer neste gang?»
- **Bestått:** punkt 1 til 3 skjer uten hjelp, og spilleren kan svare på det siste spørsmålet med noe hen faktisk så.

## 6. Referansespill

- **Alien: Isolation (Creative Assembly, 2014).** Sporeren blir en pris: når den er oppe, blir bakgrunnen uskarp. Designerne sier at hver handling skal ha en risiko. AI-ens trusselmåler trekker vesenet tilbake til ventilene, og pausen blir et løfte fordi sensoren er pålitelig.
  - Hos oss: TUNE og walkien er pålitelige i uke 2. Pausen etter lyset viser retningen det forsvant i. Å følge signalet ute koster noe.
  - Kilder: https://www.gamedeveloper.com/design/the-perfect-organism-the-ai-of-alien-isolation, https://www.gamespot.com/articles/baked-in-the-past-the-lo-fi-sci-fi-of-alien-isolation/1100-6418409/
- **Return of the Obra Dinn (Lucas Pope, 2018).** Spillet bekrefter tre skjebner om gangen. Spillerens egen slutning blir sannheten, uten at hvert gjett får fasit.
  - Hos oss: spilleren skriver feltrapporten. Telexen sier «FILED, NOT CHECKED», og Ward svarer samlet.
  - Kilder: https://en.wikipedia.org/wiki/Return_of_the_Obra_Dinn, https://filmstories.co.uk/features/exploring-return-of-the-obra-dinns-rule-of-three/

## 7. Det som ikke er avgjort

- Kryptidbuen og tilfluktsstedet natt 29: venter på Toms ja (`s47.cryptid.Arc`).
- Om den falske mørkesenkingen skal få med noen av de andre tegnene: Tom spurt 3. des.
