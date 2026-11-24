# Lærdom fra Alien-AI

**19. november 2026** · Kildegjennomgang, arkitektur og interaktiv oppførselsmodell for SIGNAL / 47. [AI-analyse](ANALYSE.md) · [Felles arkitektur](FELLES_AI_ARKITEKTUR.md) · [Profilregister](ALIENPROFILER.md).

## Hva vi lærte

| Funn | Beslutning for neste iterasjon |
| --- | --- |
| Pale, Crab og Crawler har navn, kropper og beviskategorier som overlapper i dagens kode. | Registrer profil, aktiv møterolle, ønsket og lastet kropp og faktisk bevis hver for seg. Bruk én beslutningseier per figur. En reservemodell eller en delt arkivkategori skal ikke velge AI-profilen. |
| Roswell har sanseminne og rutevalg som kan brukes videre. Kildegjennomgangen fant at en lyd velges før alle hørselsreglene brukes, og at enkelte adapterverdier kan inneholde skjult spillerposisjon. | Bevar gode sanser og ruteprøver. Avklar hvilke data beslutningen får lese, og prøv to samtidige lyder med ulik skjerming og to skjulte ruter med samme observasjoner før vi legger til ny læring. |
| Ulike mål gir tydeligere forskjeller å teste enn flere aggresjonsgrader alene. | Bruk aggresjon, nysgjerrighet, forsiktighet og utholdenhet som uavhengige preferanser. Gi hver profil et mål, en lesbar signaturhandling og et svar spilleren kan velge. Sceneregler avgjør hvilke handlinger som er tillatt. |
| Den interaktive modellen viser 14 figurer og fenomener gjennom forhåndsdefinerte situasjoner. | Bruk den til å avklare ønsket oppførsel. Godkjenn først integrasjonen når samme forskjell kan observeres i en ordinær Unreal-scene med faktisk sikt, lyd, dører og kollisjon. |

## Hold de tre AI-lagene tydelige

- **Vanlig spill-AI** eier sanser, korttidsminne, målvalg, handling, navigasjon og konsekvenser. Bygg videre på S47AlienAI og Roswell-koden gjennom en trinnvis overgang.
- **Erfaringslæring under spilling** er et foreslått tillegg til målvalget. Tell unike observerte hendelser, juster en liten lokal preferanse og la den avta. Et eksempel er at enkelte Roswell stopper og lytter etter gjentatte ubekreftede lokkelyder. Ny troverdig observasjon og scenens regler overstyrer preferansen.
- **Lokal mini-LLM** er et eget prototypeforslag. Første bruksområde er radio eller NPC-dialog, med korte, godkjente innspill fra spilltilstanden, avgrensede svar og vanlig forfattet replikk ved tidsavbrudd eller ugyldig svar. HTML-modellen og Unreal-arbeidet fra denne gjennomgangen inneholder ingen LLM-integrasjon.

## Prøvene som avklarer mest

| Risiko | Tidlig signal | Kontroll og avgjørelse |
| --- | --- | --- |
| Figuren bruker skjult informasjon. | Ulik avgjørelse ved samme observasjoner. | Bruk samme seed og endre kun skjult spillerposisjon. Spor hvilket felt førte til ulikt valg. Prøv også en svak hørbar lyd samtidig med en kraftig lyd bak en vegg. |
| Profilen er vanskelig å kjenne igjen. | Spilleren beskriver Roswell og Pale likt. | Kjør de samme stimuli i East Wing. Se om spilleren kan forklare forskjellen på å lytte fra dekning og å følge siste sikre spor. Bekreft toveis alternativ flukt med hovedruten sperret. |
| Språkmodellen gir mer venting enn verdi. | Radioskift blir langsommere eller inkonsistente. | Sammenlign samme dialoghendelser med ferdigskrevne replikker og en lokal prototype. Før median og p95-svartid, andel avviste svar, tilbakefall og spillerens forståelse. |

**Teststatus.** De 14 oppføringene og tre forhåndsdefinerte situasjonene ble kontrollert på mobil- og skrivebordsbredde i nettleseren. Kilderisikoene, den adaptive East Wing-prøven og LLM-prototypen gjenstår å verifisere i spill. Lærdommen bruker prosjektbibliotekets mal for å koble hvert funn til neste konkrete kontroll. [Agentskift og lærdom](https://github.com/Tombonator3000/prosjektbibliotek/blob/main/skills/agentskift-laerdom/SKILL.md).
