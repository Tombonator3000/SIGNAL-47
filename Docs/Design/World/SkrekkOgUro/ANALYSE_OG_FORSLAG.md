# Skrekk og uro i SIGNAL / 47

**Status** · Referanse for kodegjennomgangen og forslag til spillprøve.

**Gjelder** · Unreal 0.9.74 (d74), primært Freeform, med egen anvendelse for Story.

**Sist kontrollert** · 15. november 2026.

## Dagens spill

Den installerte binærfilen og spillpakkene er fra nattens d74-levering. Gjennomgangen bruker `cea9335f` og lokal kilde `be9d07ad`, med lik kode i de undersøkte delene. Leveringsstatusen oppgir 5900 automatiske kontroller og en flernattkjøring i editoren med 23 netter, fire besøk av de små grå og fire jakter. Dette gir bevis på at hendelser forekommer. Hvor godt spilleren hører retningen, hva de tror skjedde og om de finner en utvei, gjenstår å observere. Denne gjennomgangen omfatter kodelesing og eksisterende testresultater, uten en ny spillgjennomgang. [Leveringsstatus](../../../Active/STATUS.md#installert-15-november-kl-0344-d74-versjon-0974-cea9335f-på-claudefreeform-20261112)

| Det spilleren kan oppleve | Hva koden gjør | Viktigste spørsmål |
| --- | --- | --- |
| Bilalarm fra egen pickup | Spiller romlig, syntetisk alarm fra der bilen står i ni sekunder. Ved naturlig utløsning er bilen 20–220 meter unna. Retningen avhenger av hvor spilleren ser. | Vil vi at spilleren skal bli oppmerksom på bilen generelt, eller snu seg fordi noe nettopp skjedde bak dem? Dagens oppsett løser det første. |
| Lys og bil langs veien | I `cb_stranded` står en rigg med blinkende nødlys etter en CB-melding eller et tips. Den kan ha en sjåfør, stå tom eller erstattes av et enslig CB-håndsett. Undersøkelse av tom rigg beskriver motor på tomgang og fotspor som slutter ved et gjerde. Egen pickup har også kupélysvarianten og den separate `car_light` med lys ovenfra og motorstans. | La spilleren oppdage den blinkende riggen med øynene på en vanlig kjøretur. Dagens hendelse introduserer stedet gjennom CB eller et tips. |
| En figur nærmer seg | `figure_near` begynner med at sirissene stilner. Figuren står først langt ute fremme på skrå, dukker senere opp nærmere fra siden og deretter omtrent 22 meter bak. Trinnet bak får en romlig fotlyd. Etter kl. 02 kan manuset overta blikket i omtrent to sekunder. Lyset senker seg der figuren sto. Bil, tak og avstand kan avslutte forløpet før lyset er nede. | Hører spilleren steget og snur seg frivillig? Lærer de å se etter dekning, eller å vente på at kameraet viser hvor de skal se? |
| Små avvik på SARO og i byen | Freeform har 25 urovarianter i kode, blant annet bank, radiosus, stemme bak spilleren, og kjøleskap som stilner. Første uke sikter mot én per natt. Senere er taket tre, to på en rolig natt. Systemet sjekker avstand i tid, gjentakelse og kjente farer. | Et relevant lite avvik kan farge resten av et ærend. Et gjentatt avvik ved samme handling kan røpe utløseren. |
| Reell fare og etterforskning | Feltjakten har siste kjente sted, søk og tapt spor. D74 har også feltkilder med utstyrsfeil, lokal sender eller ukjent fenomen som mulige forklaringer på en ekstra puls. Nyere beslutning gir ett farlig nærmøte per natt som startverdi. | Spilleren kan være usikker på årsaken, samtidig som det går an å forstå hvorfor en figur fant dem og hvordan de kom unna. |

[Kode for hendelsene](../../../../unreal/Signal47/Source/Signal47/Private/S47Happenings.cpp) · [Manus for nærfiguren](../../../../unreal/Signal47/Content/Director/Events/figure_near_close.json) · [Tid og farevilkår](../../../../unreal/Signal47/Content/Director/director.json) · [Urolisten](../../Director/URO.md) · [Beslutninger](../../../Active/DECISIONS.md)

Urolisten merker de siste reglene som «ikke bygget». De finnes i d74-kilden, der selvtesten også kaller kontrollene for tak og mellomrom. Individuell hørbarhet og timing er fremdeles åpne spørsmål. Filmisk lys, lyd i verden, tanker fra Reyes og kamerabevegelse kan alle peke på samme hendelse. Før det legges på mer, bør de prøves med én tydelig ledetråd om gangen.

Story-delen har egne forfattede sekvenser. Bruk motivene i denne analysen der de kan sette opp en senere scene, som en tom bil på turen ut og et gjenkjennelig lysmønster ved returen. Freeforms små urohendelser har egen trekking og kontekstkontroll. Story har også en trussel som varsler nærvær og undersøker siste kjente posisjon. [Storys trusselkode](../../../../unreal/Signal47/Source/Signal47/Private/S47HorrorThreat.cpp) · [Storys nattakt](../../../../unreal/Signal47/Content/Director/Story/beats/night_hunt.json)

## Hva andre verk gjør

| Verk | Grepet | Bruk i SIGNAL / 47 |
| --- | --- | --- |
| *Voices of the Void* | Rutinen med å finne og behandle signaler gir spilleren forventninger om hva instrumentene gjør og hva som er en ordinær dag. | La spilleren få høre pickupen, walkien og ventilasjonen i vanlig bruk. Gjør ett kjent avvik merkbart midt i et reelt ærend. [Utviklerens spillside](https://mrdrnose.itch.io/votv) |
| *P.T.* | Den samme gangen passeres igjen. Små endringer får vekt fordi spilleren kjenner stedet og selv velger hvor de ser. | Ved andre passering av samme veikant ligger bilen der fortsatt, men én detalj har endret seg. Plassering, retning og landemerke gir spilleren noe å sammenligne. [Konami på PlayStation Blog](https://blog.playstation.com/2014/10/31/p-t-on-ps4-survival-tips-for-konamis-horror-hit/) |
| *Amnesia: The Bunker* | Støy kan trekke til seg trusselen. Kjennskap til rom og alternative løsninger lar spilleren bruke den regelen i egen plan. | I en ekte jakt skal det være mulig å lese at figuren undersøker en lyd eller siste synspunkt. Spilleren må kunne endre rute mens den leter. [Thomas Grip om spillet](https://blog.playstation.com/2023/06/01/amnesia-the-bunker-launches-june-6/) |
| *The Haunting* (Robert Wise, 1963) | Banking og stemmer på den andre siden av en dør gjør rommet utenfor nærværende før tilskueren får se noe der. Døra gir lyden en avgrenset kilde. | Legg ett grussteg i verden bak spilleren. Gi tid til å lytte, snu seg eller gå. Ved én anledning kan det bli med steget. [Filmens handlingsreferat hos AFI](https://catalog.afi.com/Catalog/moviedetails/23698) |
| *The Haunting of Hill House* (Shirley Jackson, 1959) | Åpningen beskriver et solid, tilsynelatende stabilt hus og lar leseren tolke antydningen om hva som går der. Visshet om stedet og usikkerhet om nærværet virker sammen. | Hold det spilleren kan kontrollere konkret. Bilen sto ved et bestemt veimerke, og lyset kom i to pulser. La årsaken være åpen til spilleren eventuelt samler mer. [Forlagets utdrag](https://www.penguinrandomhouseretail.com/book/?isbn=9780143122357) |

Thomas Grip beskriver også hvordan gjentatt eksponering gjør spilleren fortrolig med trusselen. For SIGNAL tilsier det at korte avvik bør kunne slutte stille, og at en jakt får mer vekt hvis flere turer ender i ordinært arbeid. [Frictional Games, 9 Years, 9 Lessons on Horror](https://frictionalgames.com/2019-10-9-years-9-lessons-on-horror/)

## Tre forslag i prioritert rekkefølge

[Flere uro- og skrekkscener, med forslag til første prøver](SCENEFORSLAG.md)

### 1. Bilalarmen bak Reyes

Bruk eksisterende alarm og fysisk pickup. Når Reyes har parkert, gått videre til fots og har bilen ute av synsfeltet bak seg, kan alarmen starte fra bilen. Prøv først 20–35 meter, i den nære enden av dagens avstand, og noen få sekunders lyd. La ett blink fra bilen kaste lys på grusen eller gjerdet. Hvis spilleren snur seg, skal de finne sin egen tomme bil på riktig sted. Hvis de fortsetter, kan lyden dø ut uten følge eller krav. Prøv dagens variant og denne etter samme korte ærend. Sjekk om spillerens første blikk treffer bilen, og om scenen fortsatt har effekt etter at lyden stilner.

### 2. Ukjent bil ved veien

Gjenbruk riggen og nødlysene fra `cb_stranded` som en variant spilleren kan komme over uten CB-melding, kartmarkør eller eget ærend. Plasser bilen på en avkjørsel med en gjenkjennelig sving eller et veimerke. Spilleren ser to korte blink, en pause, og eventuelt én gjentakelse. Ingen motorlyd. Speiling på grusen gjør det tydelig hvor lyset kommer fra. Det går an å kjøre forbi, stoppe i trygg avstand eller gå bort. I første prøve står bilen fortsatt der ved retur, med lysene slukket og eventuelt ett undersøkelsesbart spor, for eksempel varm panserflate. Kjøringen og den aktive feltoppgaven skal fungere hele veien. Hvis en senere variant gir et saksspor, knytt det til én faktisk observasjon og eksisterende kilderegister. En bil som står tom og aldri forklares kan også være hele hendelsen.

### 3. Figuren bak spilleren

Prøv nærtrinnet i `figure_near` med kameravending og musikalsk sting av. Manuset ber om sting før det sjekker om kameraet kan vende seg, så kamerainnstillingen alene isolerer ikke grussteget. Kontroller at stikket er stille i denne varianten. [Manuskjøring](../../../../unreal/Signal47/Source/Signal47/Private/S47EventScript.cpp) Bruk et plassert punkt bak spilleren, gjerne ved en grøft eller et gjerde, og sjekk terreng, sikt og avstand før figuren vises. Hvis spilleren allerede ser dit, bruk lyd eller la øyeblikket passere. Spillerens egen vending er avsløringen. Med et kort, ufarlig glimt kan figuren stå stille og forsvinne først når sikt brytes. Den farlige varianten bruker eksisterende varsling, tydelig tid til å reagere og gjenkjennelige utveier. Vurder lydsteget og lysfasen hver for seg, så én detalj som virker får plass. Ved senere bruk inne i bygg skal det finnes to sammenhengende veier å velge fra undersøkelsesområdet, med reelt siktbrudd. Prøv blokkert hovedinngang og hovedtrapp der de finnes, deretter dører, kollisjon og sikt i Unreal.

## Første spillprøve

Spill én vanlig runde fra ekstra puls og peiling ved SARO til feltet og hjem. Bruk eksisterende d74-guide som arbeidsforløp. Prøv alarm eller veikantbil på returen, med en kontrollrunde uten hendelsen. Prøv figuren separat gjennom utviklermenyen for å sammenligne fri vending og dagens regi. Bruk deretter et naturlig forløp for å se om timingen fortsatt virker uten at spilleren leter etter effekten. Første prøve trenger bare noen få observasjoner.

- **Ved tegnet** · Hvor ser spilleren først? Stanser de, snur de seg eller kjører de videre?
- **Etterpå** · Hva mente de skjedde? Endret det måten de kjørte, lyttet eller så seg rundt på?
- **Ved fare** · Hvilken utvei valgte de, og kunne de forklare hvorfor den virket? Kontroller også at avbrutt undersøkelse kan gjenopptas.
- **Ved reprise** · Prøv fortsettelse fra lagring, rask vending, forbikjøring og aktivt panel. Sjekk at lyd og lys avsluttes og at hendelsen ikke gjentas utilsiktet.

Hvis alarmen bare gir et kort rykk, prøv tydeligere retning og rom for etterklang før volumet økes. Hvis veikantbilen oppfattes som et obligatorisk oppdrag, fjern eventuelle oppdragsmarkører og se om spilleren likevel husker stedet. Hvis figuren oppleves som et bakholdsangrep uten motspill, flytt den lenger unna og gjør den nærmeste utveien lesbar før nærtrinnet. [Spillprøveguide for d74](../../../Active/Guides/SPILLPROVE_20261115.md)

Prosjektbibliotekets SIGNAL / 47-profil ble brukt for historisk kontekst om feltkamera og etterforskning. Profilen dekker Unity. Status og forslag her tar utgangspunkt i gjeldende Unreal-kilde, som allerede har relevante hendelser og verktøy.
