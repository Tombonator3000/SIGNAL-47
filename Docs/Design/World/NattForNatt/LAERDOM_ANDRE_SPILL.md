# Lærdom fra tre andre spill

**Status** · Under arbeid (forslag, ikke vedtatt). **Gjelder** · Hvordan SIGNAL / 47 bygger netter, hendelser, blikk og skrekk. **Sist kontrollert** · 3. desember 2026.

Tom ba 3. desember 2026 om å se hva vi kan lære av hvordan Voices of the Void, They Are Here (demo) og Shift at Midnight (demo) er satt sammen. Tom eier spillene, og de er dekompilert lokalt på maskinen hans. Tre leseagenter beskrev mønstrene med egne ord. Dette dokumentet inneholder ingen kode, tekst, navn på interne filer eller ressurser fra spillene, og ingenting skal kopieres. Agentenes notater ligger utenfor Git i `~/scratch-bm/andre-spill-20261203/`.

Forbehold:
- Alt er lest fra kode og data, ingenting er spilt. Det er altså struktur, ikke bekreftet oppførsel.
- Store deler av They Are Here bygger på kjøpte pakker.
- Tegnene på dobbeltgjengere i Shift at Midnight ligger i krypterte data og ble ikke lest.

## Hvordan de tre spillene er bygd

| | Natt og progresjon | Tilfeldig | Regissør |
|---|---|---|---|
| Voices of the Void | Én glidende verdi over tid, få skriptede kvelder | Tabeller med vekt, tidsvindu og engangsflagg | Ingen sentral regissør. Mange små utløsere, én per fenomen |
| They Are Here | Lineært og håndskriptet | Nesten ingenting | Ingen. Hendelsespakker på aktører, utløst av soner og blikk |
| Shift at Midnight | Natta er en kø som går videre når spilleren er ferdig | Hendelsesrekken er låst med et frø i lagringen | Kø med fast intensitetsform |

Ingen av de tre har en sentral «forfatter» som konkurrerer med andre forfattere. SIGNAL / 47 har i dag fire: nattryggraden, Hive, regissøren og hendelsene. Det er kjernen i «skjer på papiret» (se [KRITIKK](KRITIKK.md)).

## Felles lærdom, det alle tre peker mot

1. **Én felles blikksjekk.**
   - Slik gjør de det: Voices of the Void krever at objektet nettopp er tegnet på skjermen og ligger innenfor om lag 15 grader av blikket. They Are Here teller sekunder med blikk og fokus før noe utløses. Shift at Midnight bruker vinkel, avstand og siktlinje for blikkvesenet sitt.
   - For oss: én hjelper, «ser spilleren X», som alle fenomener bruker. Den logger seen, glimpsed eller missed per natt (se [ANKERPUNKTER](ANKERPUNKTER.md)). I dag har vi minst ti egne sjekker.
2. **Ankerpunkter med tak.**
   - Slik gjør de det: Voices of the Void trekker et punkt på en ring rundt spilleren og fester det til bakken, ett eksemplar om gangen. Ellers stokker spillet forhåndsplasserte ankre og fyller dem opp til et tak. They Are Here bruker faste punkter der vesenet står stille og bare vrir hodet.
   - For oss: Toms plassholdere er riktig modell. Regimerkene (sted og utsikt) blir ankre, med et tak per natt.
3. **Hendelser starter på en handling, ikke på klokka.**
   - Slik gjør de det: i Shift at Midnight gir telefonen en oppgave, og hendelsen starter først når spilleren tar røret. Natta går videre når spilleren er ferdig. I They Are Here krever soner at spilleren står i dem en viss tid.
   - For oss: hver hendelse trenger en kjent bærer, som lapp, OPS, walkie eller telefon. Selve hendelsen starter når spilleren er på stedet og ser mot ankeret. Dette er videreføringen av kroken som venter (d248).
4. **Én teller som hindrer stabling.**
   - Slik gjør de det: Voices of the Void har én teller for pågående hendelser. Den stopper nye hendelser, låser søvn, fader trusselstemningen inn og ut og logger alt med tidspunkt og hvem som utløste det.
   - For oss: én teller som taket på høye hendelser, SIDEBAND, søvn og lagring og feillogging leser. Nattryggraden og kryptidscenene må telle med. I dag går de utenom taket.
5. **Tilfeldighet låst med et frø i lagringen.**
   - Slik gjør de det: Shift at Midnight lagrer frøet for hendelsesrekken.
   - For oss: alle trekninger per natt (for eksempel om lysene kommer over gården eller over byen) går gjennom et frø som lagres, slik at Fortsett gir samme natt.

## Lærdom fra hvert spill

### Skrekk og iscenesetting

- **Nærhet styrer bilde og lyd med samme verdi** (They Are Here). Glitch, uskarphet og støy skaleres jevnt fra om lag 20 m til 3 m.
  - For oss: én nærhetsverdi som styrer mottakerens støy, lyktflimmer og SIDEBAND samtidig, så spilleren lærer å lese den.
- **Et lys som aldri kommer nærmere** (They Are Here). Objektet flyttes hvert sekund slik at avstanden til spilleren alltid er den samme.
  - For oss: lyset over mesaen, uoppnåelig, og ærefrykt uten jakt.
- **Lys og lyd på samme kurve** (They Are Here). Lampene dimmes og lyden synker sammen når fartøyet passerer.
  - For oss: når fartøyet passerer, dimmes gårdslampene, og sirissene stilner på samme kurve.
- **Tvunget blikk, sjelden og kort** (They Are Here). Kameraet dreies mot noe.
  - For oss: høyst ett sekund, alltid etter en lyd, og høyst én gang i uka.
- **Få fenomener, hvert med sin egen regel** (Shift at Midnight). Ett vesen reagerer på blikk, andre på lyd og lukt, og ett objekt flytter seg litt hver natt i tre netter.
  - For oss: hvert vesen eller fenomen har én regel som kan læres, og regelen holder i uke 2 før den brytes i uke 3.
- **Stille, stedsbundne vesener** (They Are Here). Vesenet står og vrir bare hodet.
  - For oss: den bleke og de små grå står stille på et anker og vrir hodet når spilleren ser bort. Det er billig og leses som bevisst.
- **Falske hendelser finnes** (Voices of the Void). Det samsvarer med vedtaket om at mørket kan lyve. Det trenger regler, se KRITIKK.

### Valg og pris

- **Feil straffes sent og samlet** (Shift at Midnight). Det spilleren slipper gjennom, øker en skjult gjeld, og gjelden slår ut senere.
  - For oss: å trekke seg eller bli hjemme legger til gjeld som Hive bruker natta etter (LureAway). Spilleren ser prisen da, ikke i øyeblikket.
- **Hendelsenes størrelse styres av et poengbudsjett** (Shift at Midnight). Hvert vesen har en pris og en tidligste natt, og budsjettet vokser med feil og dag.
  - For oss: taket på høye hendelser blir et budsjett. Tidsgrensene (ikke nær kontakt før 22:00 og natt 5) blir tidligste natt per vesen.
- **Bildet som utløser og som valg** (They Are Here). Kameraet registrerer hva det traff. Film og nedkjøling gjør hvert bilde til et valg.
  - For oss: at fotoet traff ankeret, er beviset for at spilleren så hendelsen. Begrenset film gir prisen.

### Arbeid og rytme

- **Utstyret svikter av seg selv** (Voices of the Void). Antenner mister kalibreringen, og servere svikter.
  - For oss: rolig arbeid på SARO mellom hendelsene, som også er et påskudd for å gå ut i mørket.
- **Utstyr med begrenset levetid** (They Are Here). Lykt og batteri.
  - For oss: lykta og blitsen er allerede ressurser. Gjør dem synlige.
- **Progresjon som én glidende verdi** (Voices of the Void). Kravene øker jevnt den første uka, og ellers kommer få skriptede kvelder.
  - For oss: natt 1–30 som én verdi som styrer vekter og vilkår, og bare de faste innslagene i [NETTENE](NETTENE.md) er skriptet.
- **En fast dramatisk form på tilfeldig innhold** (Shift at Midnight). Utvalget er tilfeldig, men rekkefølgen følger en fast intensitetskurve.
  - For oss: hver natt har samme form, med rolig start, et tegn, en reise, høydepunktet ved ankeret, hjemreise og et ettervar. Hvem som fyller den, trekkes.

### Teknikk som kan overføres til Unreal C++

- **Ett hendelsesformat** (They Are Here). Hver hendelse er en pakke med utløser, teller, «bare én gang» og «etter N ganger», og den samler lyd, tekst, effekt, kamera og kommandoer.
- **Ett kommandovokabular** (They Are Here). Lys, dører, vesener og fartøy forstår de samme kommandoene, for eksempel på, av, flimre og lås. En utløser trenger da ikke vite hva målet er.
- **Utløsere i kartet som lagres og gjenskapes** (Voices of the Void). Det løser tilstand etter Fortsett.
- **En feilsøkingsmeny over alle hendelser og en logg med tidspunkt** (Voices of the Void). For oss: en F10-side som viser nattas hendelser med seen, glimpsed eller missed.

## Det vi ikke skal ta etter

- They Are Here har ingen variasjon fra natt til natt. Faste plasseringer gir ingen overraskelse når spillet spilles på nytt.
- Voices of the Void har ingen trinnvis opptrapping per fenomen. Opptrappingen skjer bare gjennom vekter, og det er for svakt for vår ukestigning.

## Forslag til rekkefølge, før Toms ja

1. Lag én felles blikksjekk med logg (seen, glimpsed, missed), og la én eksisterende hendelse bruke den. Prøve: nattloggen viser at spilleren så lyset.
2. La regimerkene bli ankre på gården (forbedring 3: lyset foran mesaen, og den bleke i lyktkanten).
3. Lag én hendelsesteller og én frølåst trekning per natt.
4. Gjør prisen for å trekke seg til gjeld som merkes natta etter.
