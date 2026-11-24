# Alienprofiler for SIGNAL / 47

[Åpne den interaktive AI-modellen](alien-ai-modell.html).

**Status** · Designforslag basert på kildene i arbeidskopien og Tripo-tråden fra 18. november. Hver profil er en kombinasjon av mål, sansegrunnlag og handlinger for samme AI-kjerne. Profilene beskriver hvordan spilleren kan møte og forstå figurene. Interne navn og foreslåtte hensikter er arbeidsverktøy for utvikling. [Felles AI-arkitektur](FELLES_AI_ARKITEKTUR.md).

## Hvilke figurer finnes i kildene?

| Figur eller rolle | Bekreftet i kode eller design |
| --- | --- |
| Roswell / Small | Egen hjerne med rollene Curious, Stand og Hunt. Farm Site bruker en Roswell-gruppe. Small i INVASION har egen profil. |
| Pale One | Egen oppreist Invasion-profil og eget visuelt konsept. Farm Site bruker også navnet Pale i regellogikken for besøkskode 1, som setter opp Crab-kroppen. |
| Tall One | Egen profil i INVASION, kropp i Farm Site og modellvalg for veiglimt. Første-lykt-regelen i Farm Site har egne kilder og skal testes per møte. |
| Crab | Egen lav, rask profil og kropp i INVASION. Farm Site bruker Crab-kropp og egne feltregler. |
| Crawler | Eget veiglimt og egen modellreferanse. Arkivet kan gruppere veiglimtet og lave stedsbesøk som «low». INVASION omtaler også Crab som «crawlers» i bølgeteksten. |
| Nordic / Sølvmannen | Figur i Freeform. Egen profil i INVASION, med valg mellom rigget kropp og statisk reserve. |
| Cosmic / Den som lyser | Figur med egen glød i Freeform. Egen INVASION-profil med effekt og modellreserve. |
| Skyggemannen | Designbibelens figur med eksplisitt observasjonsregel. Egen Tripo-kandidat i to versjoner. |
| Fjern skygge / shade | Kort fenomen i Freeform. En eksisterende shadow-man-modell kan brukes som visuell stand-in. Slik modellgjenbruk er utilstrekkelig grunnlag for å identifisere skyggen som Skyggemannen. |
| Pascagoula, Quarouble, Kelly–Hopkinsville, Flatwoods, Petare | Fem separate H3.1 HD-eksporter og designark fra GPT-tråd 01a1eb72-fd1a-73a2-82ae-1c07b1e1d38b. Kildemodeller for retopologi, med foreslåtte spillprofiler nedenfor. |

[Roswell-hjernen](../../../../unreal/Signal47/Source/Signal47/Private/S47RoswellBrain.cpp) · [INVASION-profiler](../../../../unreal/Signal47/Source/Signal47/Private/S47AlienAI.cpp) · [INVASION-kropp og modellreserve](../../../../unreal/Signal47/Source/Signal47/Private/S47DevWaves.cpp) · [Farm Site](../../../../unreal/Signal47/Source/Signal47/Private/S47FarmSite.cpp) · [Veiglimt](../../../../unreal/Signal47/Source/Signal47/Private/S47RoadGlimpse.cpp) · [Feltskisser](../AlienDossierSketches/README.md) · [Skyggemannen](../ShadowMan/README.md) · [Designark og fem Tripo-eksporter](../AlienEncounterConcepts/README.md).

## Profilkort for figurer som allerede har en rolle

N = nysgjerrighet, A = aggresjon, F = forsiktighet, U = utholdenhet. Verdiene lav, middels og høy angir retning for tuning. **A** teller bare når aktuell handling er tillatt. **U** gjelder oppfølging av figurens eget mål, som kan være å vente eller beskytte noe.

| Figur | N / A / F / U | Mål, signal og spillerens svar |
| --- | --- | --- |
| **Roswell** | Høy / lav / høy / middels | Undersøk det uventede fra trygg avstand. Ved hørbar lyd stanser den og vender hodet før den titter eller nærmer seg. Gi rom for å lokke den vekk eller trekke seg bak dekning. Gjenbruk feltreglene om lykt og stillhet der de er aktive. Curious, Stand og Hunt er roller som endrer mål og tillatelser i scenen. |
| **Pale One** | Middels / høy ved bekreftelse / middels / høy | Prøv å gjenfinne en sanset person. Følg siste sikre observasjon til en dør eller et siktbrudd, og lytt før neste valg. Bruk raspende pust og tydelig hodevending til å vise leting. En lukket dør gir tid, og en faktisk alternativ rute gir flukt. Den oppreiste Pale-profilen må kobles eksplisitt til eventuelle nye scener. |
| **Tall One** | Lav / høy ved åpning / høy / høy | Hold en posisjon og vent på en bekreftet åpning. Et lavt lydsignal og vektforskyvning varsler at den går fra venting til bevegelse. I Farm Site skal den etablerte reaksjonen i første lyskjegle være en egen prøve. Spilleren kan bruke pausen til å orientere seg og velge vei. |
| **Crab** | Lav / høy i nærkontakt som tillater det eller i INVASION / lav / middels | Bruk lav kropp og raske, korte etapper mot et bekreftet mål. Synlig senking før en spurt og reell oppbremsing ved tapt vei gjør presset lesbart. Skille fra Pale One gjennom bevegelsesrytme og fra Crawler gjennom aktiv oppfølging når møtet tillater det. |
| **Crawler** | Lav / lav / høy / lav | Kryss en vei eller rand av et område og kom deg ut av eksponering. Nærlys gir rask retrett til en tilgjengelig utgang. En lav silhuett, et bevegelsesspor og mulige spor i veikanten er nok til å undersøke stedet etterpå. Første variant beholder det korte veiglimtet. |
| **Nordic** | Middels / lav i felt / høy / middels | Hold avstand og prøv å observere eller svare. I felt kan et kort bekreftende signal gi spilleren grunn til å vente eller dokumentere. I INVASION kan et faktisk gruppesignal gi roller rundt en observert posisjon. Individene mottar kilde og alder på signalet. |
| **Cosmic** | Middels / lav i felt / høy / lav | Vis en avgrenset lys- eller radiosignatur og trekk deg ut. Gi spilleren en pause til å måle eller fotografere. Eventuell forflytning i INVASION må ha eget varsel og et validert punkt fra arenaen. Kompetanse og handlingsrom følger spillmodusen. |
| **Skyggemannen** | Lav / lav / høy / høy | Hold en plass ved synsranden. Frys under faktisk observasjon, også i periferi, søker og zoom. En flytting krever usett avgang og ankomst. Vent til vanlig spilling gjenopptas etter panel eller pause. Spilleren kan holde blikket, orientere seg og rygge mot en kjent rute. |
| **Fjern skygge** | Fast forløp | Behold den fjerne skikkelsen som kort, tvetydig fenomen. Bruk observasjons- og beviskontrakten for plassering og dokumentasjon dersom det trengs. Den får en egen profil i kjernen først hvis møtet krever selvstendige valg. |

Feltbevis kan bygge på det spilleren faktisk hørte, så eller målte. Semantikken til eksisterende mapper, lyktregler og lagringer må bevares ved migrering. Den spesielle reaktive inntrengeren i designbibelen kan bruke mål og oppgaver fra Pale-kortet. Modell, identitet og spilltest avgjøres i arbeidet med det konkrete møtet. [Feltbevis og lyktregler](../../Freeform/EVIDENCE_SPECIES_20261113.md) · [Designbibelen](../../../DesignBible-2026-10-27/DESIGNBIBEL.md#7-aliens-og-andre-trusler).

## Fem profiler for Tripo3D-figurene

Dette er nye forslag for spillet. Hvert kort får et eget mål og én handlingssignatur. Bruk en enkel plassholderkropp i første AI-prøve. Tripo-meshene trenger retopologi, materialkontroll og egnet rigg eller enkel animasjonsutfører før ordinær bruk.

| Figur | N / A / F / U | Mål og handling | Spillerens mulighet og bevis |
| --- | --- | --- | --- |
| **Pascagoula** | Lav / middels ved trengsel / middels / høy | Flytt en bestemt, tilgjengelig gjenstand. Prioriter oppgaven og fri vei videre. Bruk klørnes åpning, løft og mekanisk stillhet som signatur. Ved sperring stanser den eller bytter vei. | Spilleren kan gi plass, se hvor gjenstanden flyttes og undersøke merket den etterlot. Forslag til miljø er et rolig serviceområde ved vann eller et verksted. |
| **Quarouble** | Middels / lav / høy / middels | Gjør korte, kontrollerte målinger på et lite antall punkter. Drei visiret før neste måling. Trekk deg mot et kjent utgangspunkt hvis en fremmed kommer for nær. | Spilleren kan følge målemønsteret fra avstand, ta bilde av visirrefleksen eller måle samme sted etterpå. |
| **Kelly–Hopkinsville** | Høy / lav / høy / lav alene | Finn et skjermet sted å se fra. Korte kall mellom individer kan gjøre at én blir ved et vindu mens en annen flytter seg til et annet tilgjengelig utsiktspunkt. Gå i dekning ved direkte lys. | Spilleren kan skille et kall fra et fysisk spor, veksle mellom vinduer og se hvor figuren faktisk flyttet seg. Begynn med ett individ. |
| **Flatwoods** | Lav / lav / middels / høy | Fullfør en langsom svevende avsøking ved et synlig landemerke. Krage og lys vendes før et rolig sveip. En kontrollert høydeendring kan gjøre den lett å følge på avstand. | Opak skjerming skal bryte sikten. Spilleren kan se sveipet, velge en annen observasjonsvinkel og kontrollere målingen etter avgang. Bruk en avgrenset rute som tar hensyn til modellens bredde og kollisjon. |
| **Petare** | Middels / middels ved trengsel / høy / lav | Finn tilbake til dekning. Reager på en nær, faktisk bevegelse med en kort synlig spenningspose og et sprang til nærmeste brukbare skjul. Ved blokkert retur velger den en annen tilgjengelig vei eller holder avstand. | Gi tid og rom til å tre til side. Brede fotavtrykk viser retningen etterpå. Prøv én kort, avgrenset sti langs en skrent eller buskrekke. |

**Første nye kandidat er Quarouble.** En liten målerute kan prøves med eksisterende «gå, observer, trekk deg unna» og enkel hode- eller kroppsdreining. Sjekk deretter Flatwoods som prøve av en annen bevegelsesutfører, og bruk Petare som kontroll for at «trekk deg unna» kan se forskjellig ut i to kropper. Pascagoula kan først bruke en enkel interaksjonsmarkør. Gruppevarianten av Kelly–Hopkinsville kommer etter at én figur er lesbar.

## Skille mellom figur, scene og bevis

- **Profil** velger hva figuren vil og hva den kan sanse og utføre. **Kropp** leverer bevegelse, kollisjon, rigg, lyd og effekter. Registrer ønsket og faktisk kropp i feilsøking, særlig ved reservevalg.
- **Møterolle** kan gi samme Roswell en annen oppgave eller la en figur opptre som et veiglimt. Den avgjør hva scenen tillater, inkludert nærkontakt, og hvor lenge forløpet varer. Vanlig oppførsel må gi spilleren et lesbart varsel og de fluktmulighetene scenen lover.
- **Beviskategori** følger observerte trekk. «Low» kan fortsatt romme både Crawler og et lavt gårdsbesøk. En endring i figurens interne ID trenger en separat beslutning før den får følger for gamle funn, mapper eller lagringer.
- **Læring** endrer en begrenset preferanse innenfor profilens valg. Roswell kan lære å lytte først etter ubekreftede kast. Quarouble kan prøve et annet målepunkt etter en faktisk blokkering. Motstridende ferske observasjoner overstyrer erfaringen. Sceneregler, signaturhandling og spillerens mulighet til å trekke seg unna har faste rammer.

## Test om profilene skiller seg i spillet

1. **Samme stimulus, ulik hensikt.** Spill av samme opptak med lyd, så en kort synlig bevegelse nær figuren, til Roswell, Pale, Quarouble og Petare. Roswell undersøker forsiktig, Pale følger et troverdig spor, Quarouble vender tilbake til målingen etter vurdering, og Petare prioriterer tilgjengelig dekning ved nær fare. Samme sted og seed gjør forskjellene sporbare.
2. **Ulik rolle og skifte av kropp.** Spill et kort Crawler-veiglimt og et ordinært Crab-stedsbesøk. Kontroller hvem som får ta beslutninger, hvilket nærkontaktutfall scenen tillater, og hva arkivet kan utlede. Prøv en alternativ modell og sjekk at figurens profil fremdeles logges riktig der kroppen kan utføre handlingene. Ved manglende evner skal utføreren be om et gyldig reservevalg.
3. **Samme scene, ulike bevis.** Prøv Quarouble og Flatwoods ved det samme landemerket. En målerunde ved bakken og et svevende sveip skal kunne beskrives forskjellig av en spiller uten internt navn. Fotografi, skygge og måling må stemme med det som faktisk var synlig eller tilgjengelig.
4. **Bygg og flukt i Unreal.** Bruk East Wing med faktiske dører, kollisjon og sikt. Sperr hovedveien, prøv alternativet i begge retninger og bryt sikt ved to ulike utganger. Test Skyggemannen separat med periferisyn, søker, pause og usett avgang og ankomst. Registrer handling, observasjon, tillatelse, reservekropp og årsak til avbrudd.

Arbeidet her dekker kildeinventar og design. Det er ingen ny bekreftelse av disse profilene i en kjørende Unreal-scene.
