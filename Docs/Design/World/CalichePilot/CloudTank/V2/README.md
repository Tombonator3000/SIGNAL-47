# SIGNAL 47 · Cloud Tank 02 · The Wake

**Status** Visuell kandidat til spillfinalen i Etappe 7C · 13. desember 2026 · SARO, natt 30

## Kandidat til spillet

[Åpne mobilversjonen lokalt](mobile.html) eller [se den private nettvisningen](https://signal47-wake-v2.angrynorwegian.chatgpt.site). Trykk 39 s og veksle mellom V1 og V2. Bruk 0 s for hele forløpet. Mobilvisningen gjenbruker filmene i denne mappen og mappen over. Behold hele CloudTank samlet.

**Anbefaling for Etappe 7C** Bruk V2 som visuell referanse for avsløringen ved SARO på natt 30. Behold det kalde lyset som forsvinner inn i skybanken, virvlene langs skroget og den gradvise avdekkingen av undersiden. Test en svak ekstra lyspuls mellom 20 og 35 sekunder før regien låses. Spilleren må kunne se hendelsen fra bakken uten kameratvang.

**Verifisert** Videovisningen, versjonsbyttet og storskjerm ble prøvd ved 390 pikslers bredde. Shaderen er gjengitt med Mesa. WebGL 2 på fysisk mobil og spillets GPU er fortsatt uprøvd. Nettversjonens kilde er `d28cabae7b2483ad321ea555d81df7e2383d518c`. Den lokale kopien tilpasser filstiene til repoen.

**Før bruk i spillet** Lag en avgrenset Unreal-test med fysisk skrog og volum. Sammenlign fra SARO og veien ved 39, 43 og 47 sekunder, og mål bildeflyt og minnebruk i pakket Linux-bygg. Bruk filmene til sammenligning. Skybevegelsen i prototypen er en tilnærming. Ingen spillkode er endret.

## Nettleserforsøk

Åpne [index.html](index.html) direkte i en nettleser med WebGL 2. Ingen nettverk eller pakker trengs. [Dagstudien](../index.html) beholder hele den første versjonen. V2 undersøker bare finalen. Det er ingen endringer i spillets lagring, nattklokke eller Unreal-kode.

## Se etter dette

Startbildet er fra sekund 39. Trykk Replay for hele forløpet. Pause og dra tidslinjen, så Show V1 og Show V2 for samme tidspunkt og verdier. Kameraets innramming kan variere på høykant. Cinema skjuler kontrollene. Trykk i bildet eller bruk Escape for å komme tilbake. Advance flytter også klokken gjennom de siste 17 sekundene. Sun styrer lysnivået, Density styrer optisk tetthet og Vortex styrer hvor kraftig skyene ruller. Ved redusert bevegelse starter testen på pause.

| Tid | Observasjon og kriterium |
| --- | --- |
| 0–12 s | Et ravfarget lys vandrer i skybanken. Man skal kunne ane bevegelse før silhuetten kan leses. |
| 12–30 s | Det kalde lyset stiger inn i skyen. Sjekk at lyset svekkes bak tett damp. |
| 30–39 s | Trykket øker, den flate undersiden av skyen brytes lokalt. Sammenlign Vortex 0 og 72 ved samme tid. Se etter sideveis rulning. |
| 39–44 s | Undersiden og minst én skrogkant bør kunne leses uten at tåken blir borte. Sammenlign Density 40 og 86. |
| 47 s | Behold skyer foran deler av skroget. Sjekk om gjentatte paneler, flimmer eller plutselige lysbrudd røper trikset. |

Video viser en separat standardtagning av shaderen uten nettleserens antenner og kontroller. For å lage filmen på nytt, kjør `nice -n 15 python3 render.py` i denne mappen på Linux med Python 3, Mesa EGL/GLES 3 og FFmpeg med libx264 og libvpx-vp9. Bruk en tom utmappe med en kopi av index.html og render.py hvis reveal.mp4 eller reveal.webm finnes. Manuset overskriver ikke en eksisterende film. 640 × 320, 12 bilder/s, 565 bilder inkludert sluttbildet. Uten WebGL 2 brukes video automatisk. Åpne [MP4](reveal.mp4) eller [WebM](reveal.webm) direkte om nettleseren blokkerer automatisk avspilling.

## Lærdom for bibel og design

Gi spilleren en avlesbar årsak og virkning. Fra SARO kan en operatør se at den lave skybanken holder høyden mens resten driver. På dag 4 kan samme korte lyspuls observeres i skyen og på mottakeren. La instrumentutslag og himmel dele hendelse og posisjon. Behold det som en observasjon i den eksisterende notatboken. Ingen ekstra måler eller ny oppdragskjede. På natt 30 skal spilleren kjenne igjen mønsteret før skroget blir synlig. Dette er forslag til regi. Dagene før finalen er ikke implementert i V2.

### Hva vi tar med fra filmarbeidet

- [VFX Voice om Trumbull, Squires og EEG](https://vfxvoice.com/close-encounters-with-an-effects-milestone/) beskriver separate lysopptak og miniatyrer i røyk. Test skrog, lys og atmosfære hver for seg, og la dem dele dybde når de settes sammen.
- [The Hungry Creatures om cloud tanks](https://www.thehungrycreatures.com/cc-cloud-tank-history) forklarer hvordan tetthetsgrensen lager et gulv og hvorfor to opptak blir forskjellige. Hold gulvet rolig på avstand. Varier virvlene i nærheten av objektet.
- [John Knoll hos ILM](https://www.ilm.com/john-knoll-discusses-rogue-one/) beskriver uregelmessigheter i modellene og sammenhengen mellom lysavstand og skygger. Bruk store rolige metallflater mellom små grupper av detaljer. Se etter troverdig skala i motlys før flere lys settes inn.

### Hva forsøket faktisk gjør

V1 åpner et spor langs skjermens x-akse. Skroget er en silhuett og lampene legges over tåken. V2 beregner nærmeste treff på fire skrå ellipsoider, bruker normaler og paneler i objektrom og stopper lysintegrasjonen ved overflaten. Hver lampe får en egen prøve gjennom tåken. Skyfeltet bøyes rundt en ring som følger skroget. Et ujevnt trykkfelt reduserer tettheten nær fartøyet. Første prøver med svakt trykk skjulte hele skroget, mens den første panelinndelingen ga for mye høyfrekvent flimring. Behold samme frø (47) ved justering.

Dette er en prosedyreeffekt. Tetthet flyttes ikke massebevarende. Skyggen og kollisjonen bruker hovedformen som tilnærming. Små deler kan skjære gjennom tåken. Ortografisk kamera, stilisert horisont og lav videofrekvens er begrensninger. Ingen ferdig Blender-modell eller fysisk væskesimulering følger med.

## Etappe 7C · foreslått rekkefølge

1. Lås utsnitt ved SARO og én posisjon ute ved veien. Lag referanser ved 12, 30, 39, 44 og 47 s med like lysverdier.
2. Gjenskap den rolige hyllen og de tyngre foldene i et kort lokalt volum. Behold vanlig vær utenfor hendelsen.
3. Sammenlign avstandsfeltet med en forhåndssimulert Mantaflow-test med bevegelig kollisjonsform. Se etter virvler som blir igjen når objektet passerer.
4. Bygg originalt skrog i Blender med skala, underside og tydelige nivåforskjeller. Test fra begge kameraposisjoner.
5. Erstatt panelstøy med utvalgte detaljer. Sjekk metall og skygger med alle egne lamper slukket.
6. Test lys bak, inni og foran volumet. Sjekk at tett tåke skjuler lyskilden gradvis og at skroget kan blokkere den helt.
7. Knytt lyd til samme posisjon og tid. Lytt fra kontrollrom og ute. Bevar muligheten til å oppdage hendelsen uten lyd.
8. Koble eksisterende hendelser til himmel og notatbok. La spilleren bevege seg gjennom avsløringen. Unngå at fremdrift krever at spilleren så i riktig retning.
9. Mål GPU-tid, minne og hakking i pakket Linux-bygg med og uten volum. Én GPU-jobb om gangen. Behold rimelig reservevariant til ytelsen er målt. Ingen Unreal-ytelse er målt i denne prøven.

## Sammenligning

![V1 til venstre og V2 til høyre ved 39, 43 og 47 sekunder](compare.jpg)

Venstre kolonne viser V1, høyre V2. Radene er fra 39, 43 og 47 sekunder. V2 holder igjen silhuetten lenger. Vurder om det mørke partiet fra 20 til 35 sekunder bør få én tydeligere puls før neste test.
