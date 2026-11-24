# Skvettescener i SIGNAL / 47

**Status** · Referanse for kodegjennomgangen. Under arbeid som scenedesign.

**Gjelder** · Unreal Freeform, med Story som sammenligningsgrunnlag.

**Sist kontrollert** · 21. november 2026.

Den første prototypen bør være en figur som står 3–4 meter bak den nye nattevakten ved den parkerte pickupen. Ett grussteg får spilleren til å snu seg selv. Figuren står stille der lyden kom fra, og trekker seg bak et siktbrudd. Spilleren kan også rygge unna eller fortsette ærendet. Den korte avstanden gir et tydelig annet øyeblikk enn nærtrinnet vi allerede har på 22 meter.

## Hvorfor spilleren skvetter

Skvetten kommer idet et kjent rom eller en kjent lyd plutselig betyr noe annet. Frykten varer hvis spilleren deretter endrer oppførsel, for eksempel sjekker bak pickupen på neste tur. Thomas Grip beskriver hvordan Frictional fjernet de fleste skvettene i arbeidsværelset i *Amnesia: The Dark Descent* og ga mer plass til å undersøke slottet. Utviklerne opplevde at de gjenværende hendelsene traff bedre. I *Dead Space* lar Motive samme type lyd få ulike følger og gir pauser etter toppene. For SIGNAL betyr det at grus, reléer og pusten i walkien først må fungere som vanlige lyder. Noen vakter får bare et lite avvik. [Frictional Games](https://frictionalgames.com/2019-10-9-years-9-lessons-on-horror/) · [Motive om Intensity Director](https://www.ea.com/ea-studios/motive/news/inside-dead-space-4-the-intensity-director)

| Effekt | Når den passer i SIGNAL | Det spilleren gjør etterpå |
| --- | --- | --- |
| **Nærvær bak ryggen** | Et lokalisert steg fra et sted spilleren nettopp passerte. Et kort, tydelig syn av en kropp i kjent lys. Dette er førstevalget for en fysisk skvett. | Snur seg, rygger unna eller går videre. Neste tur kan de sjekke stedet tidligere. |
| **Plutselig funn i eget blikk** | Øyne på utsiden av glasset eller en kropp som trer fram i spillerens egen lyskjegle. Bruk silhuett og avstand som kan leses med én gang. | Velger selv om de skal se nærmere, ta fram kameraet eller forlate stedet. |
| **Lyd med åpent utfall** | Et slag i en vegg, en dør eller ett skritt på grus. Bruk sparsomt, med en kilde man kan plassere. En lyd kan ende i stillhet. | Lytter, undersøker eller går tilbake til arbeidet. |
| **Avsløring som går over i jakt** | En trussel spilleren allerede har sett tegn til kan oppdage dem. Varsel og lesbare fluktvalg gjør at skvetten blir til et valg. | Bryter sikt, tar en alternativ rute eller skjuler seg. |

I *Amnesia: The Bunker* kan støy tiltrekke trusselen, samtidig som spilleren har flere måter å komme gjennom dører på. Det er en god modell for motspill etter en skvett. I SIGNAL bør trusselen reagere på faktiske sanseinntrykk, og en spiller som bryter sikt skal kunne vinne tid. [Thomas Grip om The Bunker](https://blog.playstation.com/2023/06/01/amnesia-the-bunker-launches-june-6/)

## Hva som finnes i dag

Kilden er `5fc35a7ad` på `claude/freeform-20261112`. Unreal-treet matcher d161-commit `48e282a5c`. Leveringsloggen oppgir 0.9.161 som installert, og standardstarterens lokale binær har tidsstempel fra samme levering. Tabellen bygger på kode og leveringsstatus. Effekten på spillere er uprøvd i denne gjennomgangen. [Leveringsstatus](../../../Active/STATUS.md)

| Eksisterende scene | Hva koden gjør | Hva vi kan bruke |
| --- | --- | --- |
| **Figuren bak spilleren**, `figure_near` | Sirisser stilner. Figuren står langt ute, kommer tilbake fra siden og deretter rundt 22 m bak. Nærtrinnet spiller et grussteg og en svak fremmed stemme fra posisjonen. Forløpet kan ende i nedstigende lys og bortføring, med pickup, tak eller avstand som utveier. | Romlig lyd, posisjon og nattregi. Behold dette farlige forløpet som sammenligningsgrunnlag. |
| **Øyne i kontrollromsvinduet og figur i lykta** | Stillhet før avsløringen. Øynene vises utenfor ruta. Figuren står rundt 24 m ute og kan bli stående opptil 6,5 s med standardinnstillingen. | En eksisterende scene for å sammenligne funn i spillerens eget synsfelt med lyd bakfra. |
| **Gården** | Bleke figurer i låvedøra, en høy figur i mørket som senere kan stå ved gjerdet eller bak pickupen, skritt i huset og en låvedør som smeller. Gårdsuroen har en egen hendelsesrekke med åpen vei til bilen og uten skade eller bortføring. | Stedsstyrt, ufarlig uro. Gården har allerede flere virkemidler, så første test av den nye scenen bør få et roligere sted. |
| **Story SC01 og SC02** | SC01 har hånd ved vinduet og fysiske spor. SC02s trussel kan jage og gå tilbake til siste kjente posisjon når den mister sikt. | Eksisterende mønstre for et fysisk etterspor og en separat jakt med motspill. |
| **Nye Freeform-scenarioer** | Lys over antennene, crawler ved ferista og mannen på varden ligger i d161. Alle tre er ufarlige og har konsollbrytere som står på som standard i kilden. Leveringsloggen oppgir at scenarioenes egne spillprøver gjenstår. | Ferista gir sammenligningsgrunnlag for et plutselig miljøfunn. Varden bruker avstand til å skape uro. |

`s47.photo.OwnFind=1` lar spilleren beholde blikket i nærtrinnet, ved vinduet, i lykta og ved antennelysene. Når manussteget er tillatt, kan det korte musikalske stikket likevel spilles. Nærtrinnet har altså allerede fri vending som standard. Den nye testen bør isolere **avstand, romlig lyd og en lesbar silhuett**. Den opprinnelige kameravendingen er tilgjengelig for sammenligning med `OwnFind=0`. [Hendelseskode](../../../../unreal/Signal47/Source/Signal47/Private/S47Happenings.cpp#L4593) · [Kamerainnstilling](../../../../unreal/Signal47/Source/Signal47/Private/S47PhotoOwn.cpp#L8) · [Manuskjøring](../../../../unreal/Signal47/Source/Signal47/Private/S47EventScript.cpp#L765) · [Gårdsuro](../../../../unreal/Signal47/Source/Signal47/Public/S47FarmScares.h) · [Story-trussel](../../../../unreal/Signal47/Source/Signal47/Private/S47HorrorThreat.cpp#L597)

## Første prototype ved pickupen

1. **Legg scenen til slutten av et vanlig feltærend.** Velg én avkjørsel med eksisterende grus, en lampe som kan tegne silhuetten og et siktbrudd som kan skjule figurens tilbaketrekning. Spilleren skal ha passert stedet på vei inn. Bilveien og veien ut til fots holdes åpne. Punktet velges etter sjekk i editor.
2. **Bruk eksisterende Freeform-hendelser som vert.** Legg varianten i `FS47Happenings` med et eget hendelses-ID og et enkelt lydsteg i `Content/Director/Events`. Gjenbruk rytmesjekk, opprydding og lagring av at hendelsen er brukt. Start med `stepGravel4` ved figurens føtter og dagens figurasset. Bruk naturlig lys og spillerens kamera, med romlyd på normalnivå og uten musikalsk stikk i grunnvarianten.
3. **Valider punktet før lydsporet starter.** Ved start skal spilleren være ute, til fots og fri til å handle. Kontroller at punktet er utenfor faktisk synsfelt, med margin for en rask vending, har gulv og plass til kroppen, og er i samme åpne område. Kontroller også dørsveip og spillerrute. Bruk terrengplassering og siktprøve tilsvarende dagens hendelser, med egne kollisjonsprøver på kort hold. Ved ugyldig punkt kan scenen gå ut. Figuren skal stå på samme sted fra steget til spilleren ser den, også om spilleren flytter seg. [Epic om sikt- og kollisjonsspor](https://dev.epicgames.com/documentation/unreal-engine/traces-in-unreal-engine---overview)
4. **La spilleren oppdage og avslutte.** Prøv et vindu på 4–6 sekunder for å snu seg. Når spilleren ser figuren, la den stå lenge nok til at silhuetten leses og trekke seg bak dekning med synlig bevegelse hvis spilleren holder blikket. Hvis spilleren aldri ser den, avslutt uten å skrive en sikker observasjon i loggen. Hvis scenen avbrytes under lagring, last tilbake uten å spille steget på nytt. Hørsel og syn kan logges som separate observasjoner i utviklerprøven.
5. **Vurder farlig variant etter den første prøven.** En eventuell overgang til jakt eller tapt tid hører til en varslet scene i eksisterende system. For Skyggemannen er det forenlig med Toms vedtatte Plaza-scenario. Før jakt brukes inne, må to kjente, toveis ruter ha reelle veggåpninger og siktbrudd. Prøv med hovedinngangen stengt, og med hovedtrappa blokkert der den finnes. Bruk faktisk spillerkollisjon, dører og sikt i Unreal. [Toms scenariobeslutning](../../../Active/DECISIONS.md#tom-21-november-ett-scenario-per-vesen)

## Spillprøve

Sammenlign samme korte feltærend uten skvett, med den nye nærvarianten og med dagens `figure_near` som referanse. La ulike førstegangsspillere prøve uten å vite hvor effekten kommer. Logg hvilket sted de så mot først, om de oppfattet en kropp, og hvor de gikk. Spør etterpå hva de trodde skjedde. På neste vanlige tur kan man se om de sjekker plasseringen igjen.

Kjør først mekanisk med utviklerutløsning, deretter med naturlige vilkår. Prøv rask vending, å gå videre uten å snu seg, aktivt panel, pause og fortsett, to hendelser som konkurrerer om samme plass, og hodetelefoner og høyttalere ved vanlig volum. Hvis de fleste ser feil sted, juster kildens plassering og miksen. Hvis de finner kilden uten å lese kroppen, juster lys eller varighet. Hvis scenen sitter og senere turer fortsatt kjennes utrygge, behold den sjelden.

Grunnlag fra prosjektbiblioteket er `spilllyd` for romlig lyd og miks, og `unreal-gameplay` for tilstand, signaler og gjenopptak. Det brede katalogsøket ga ingen direkte gjenbrukbar skvettescene. [Tidligere skrekkgjennomgang for d74](ANALYSE_OG_FORSLAG.md) · [Eksisterende sceneforslag](SCENEFORSLAG.md)
