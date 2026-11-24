# AI i utviklingen av SIGNAL / 47

**Status** · Referanse. Erfaringer fra prosjektet og forslag til avgrensede prøver.

**Gjelder** · Utvikling med AI for design, Blender, Unreal, kildekode og spillprøving.

**Sist kontrollert** · 19. november 2026.

Vurder AI-arbeid etter hvor raskt det gir en **spillbar kandidat vi kan vurdere fra spillerens ståsted**. Et nyttig resultat kan være en bedre modell, en kontrollert gjenbruksbeslutning, en raskere feilretting eller et klipp som avslører en svakhet før vi bruker mer tid på den.

## Hva vi kan lære av det vi har gjort

| Erfaring | Hva vi tar videre |
| --- | --- |
| **Mesa Diner V2.** Tripo-skallet ga et formgrunnlag. Etter import viste det første spillbildet et nesten svart interiør og et gjennomgangskamera inne i disken. Kandidaten ble lagt bak flagg. | Bruk generert geometri som formforslag. Lås mål, dører, ganglinjer, hengsler og interaksjonsankre i gråboks. Se inngang, disk og urørt spillerkamera tidlig. Ta et bilde i eksisterende lys før detaljert teksturarbeid. [V2-byggeplan](../MesaDinerV2/UNREAL_BYGGEPLAN.md) · [Prosjektets arbeidsliste](../../../Active/TODO.md) |
| **Original Mesa Diner.** Den eksisterende Blender-løypen har redigerbar kilde, versjonerte exports og en modellkontrakt. Fasadepasset kunne sjekke at de beskyttede interiørkartene var byteidentiske. | Bruk AI til å lese kontrakten, finne riktige slotter og foreslå en avgrenset endring. Behold reproducerbar kilde. Kjør fil- eller geometriavlesing der den kan fange en konkret regresjon, og se resultatet i spillet når det gjelder visuell kvalitet. [Mesa Diner-kilden](../../../../unreal/Signal47/Tools/mesadiner/README.md) |
| **Takprøven og den forseglede porten.** Prosjektet bruker faktisk lytting og synlige spor, sammenlignbare forhold og lagring av delsteg. | Bruk AI til å gå gjennom scenario, avbrudd og lastetilstander. La eksisterende spillegler styre hva som teller som bevis, og prøv handlingen fra spillerens inngangspunkt. [Feltprøvenes kilde](../../../../unreal/Signal47/Source/Signal47/Private/S47CaseFieldTests.cpp) · [Dokumentert oppfølging](../../../Active/TODO.md) |
| **Agentskiftene.** Lærdomsnotatet beskriver blant annet feil fra prøver som ventet på feil tilstand, parallelle motorjobber og en full lydimport som fjernet genererte filer. | Gi agentene avgrenset filansvar der prosjektet faktisk bruker flere. Del byggeforutsetninger og bruk prosjektets regler for arbeidskopier og én tung jobb av gangen. Når en test feiler, les hva som faktisk skjedde og hva som ble prøvd før neste kjøring. [Unreal-reglene](../../../../unreal/AGENTS.md) |

## Hvor AI gir mest verdi

1. **Design og referanser.** Be om flere målbare forslag til én scene. Be agenten peke på hva som er målt, hva som kommer fra fotografi eller kildetekst og hva som er en antakelse. La menneskelig gjennomgang avgjøre periodepreg, følelse og historisk kontekst.
2. **Det som kan gjentas i produksjonen.** La agenten klargjøre kildelister, generere eller redigere et avgrenset Blender- eller Unreal-skript, sjekke importskala og finne konkrete forskjeller mellom to kandidater. Gjenbruk materialer, generatorer, kollisjonskontrakter og eksisterende prosjektverktøy. Behold redigerbar kilde og følg prosjektets asset- og lisensregler.
3. **Spilltekst og variasjon.** AI kan gi forslag til variasjoner av korte stedsreaksjoner og radioreplikker. Bruk etablerte karakterer, tone, årstall og hva figuren kan vite på dette tidspunktet. Velg og rediger forslagene før de blir del av spillet. Ubisoft beskriver denne typen avgrensning i Ghostwriter, der verktøyet lager utkast til korte replikker som forfatteren arbeider videre med. [Ubisoft La Forge](https://news.ubisoft.com/en-gb/article/7Cm07zbBGy4Xml6WgYi25d/the-convergence-of-ai-and-creativity-introducing-ghostwriter)
4. **Feilsøking og prøver.** Bruk agenten til å koble symptom, logger, konkret kilde og spillerens faktiske steg. Ha ett A/B-opptak eller én målrettet replay under iterasjon. Ved behov kan en separat gjennomgang vurdere samme klipp og samme kilde. Behold observasjoner som kan etterprøves. AI kan lese en romgraf, men dørslag, bevegelse, lydbilde og spillerforståelse må vurderes i spillet.

Et game jam-studie beskriver en utvikler som kuraterte commits selv og redigerte forslag fra AI underveis. Et produksjonsrettet postmortem fra `Academical` beskriver tung menneskelig oppfølging av generert innhold. Begge er avgrensede erfaringer. For oss kan nytten prøves ved å sammenligne tid til første spillbare kandidat, omfanget av etterarbeid og resultatet i Unreal. [Game jam-studien](https://openaccess.thecvf.com/content/CVPR2025W/CV2/papers/Spjut_A_Generative_AI_Game_Jam_Case_Study_from_October_2024_CVPRW_2025_paper.pdf) · [Postmortem fra Academical](https://par.nsf.gov/servlets/purl/10539226)

## Første praktiske forsøk med vind

- **Oppdrag til agenten.** Finn hvor en dekorativ stoffmesh kan lese eksisterende vind og en lokal vektmaske. Identifiser riktig scene, kildefiler og importbehov. Gi én enkel materialvariant med svak bevegelse og én med tydeligere kast. Bevar kontrakten for takprøven og eksisterende stille-vær-hendelser. [Vindoppskriften](../Vind/OPPSKRIFT.md)
- **Vurdering.** Spill av A og B fra samme ståsteder, først med lyd og så med bildet alene. Se på festepunkt og skygge, og lytt gjennom døråpningen. Noter delene som kunne gjenbrukes, antall rettelser etter første klipp og valg av den beste varianten. Mål GPU hvis flere objekter skal få effekten.
- **MCP som eget verktøyforsøk.** Epic beskriver Unreal MCP som eksperimentelt i 5.8. Prosjektet har allerede et forslag om å prøve det. For en avgrenset sammenligning kan en senere prøve i editor lese én materialinstans, endre én uttrykkelig valgt parameter og bekrefte verdien etterpå. Verifiser hva den lokale 5.8.4-installasjonen faktisk støtter før oppsett. Sammenlign med vanlig prosjektstyrt skript eller editorarbeid på samme oppgave. [Epics UE 5.8-notater](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-7-release-notes) · [Eksisterende MCP-oppgave](../../../Active/TODO.md)

Prosjektbibliotekets kort om agentroller ga et sammenligningsgrunnlag for tydelig arbeidsdeling. Kortet er merket **UNVERIFIED**. Lærdommen om byggejobber og prøver kommer fra det lokale agentskiftnotatet og prosjektets egne regler. [Bibliotekets agentrollekort](https://github.com/Tombonator3000/prosjektbibliotek/blob/main/ressurser/x-2035278896946454835.md)
