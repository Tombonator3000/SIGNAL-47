# SIGNAL / 47 · Produksjonsmal for realistiske, spillbare bygg

**Status** · Referanse og utfyllbar produksjonsmal.

**Gjelder** · Nye og reviderte bygg i SIGNAL / 47, fra design og Blender til Unreal Engine 5.8.

**Sist kontrollert** · 19. november 2026.

Bruk bestillingsfeltet og tabellene som passer oppdraget. En overflatejobb kan starte med eksisterende romplan og ett prøvefelt. Et nytt spillbart bygg trenger mål, sammenhengende ferdsel og troverdig konstruksjon før detaljering. Legg byggets utfylte grunnlag under `Docs/Design/World/<Bygg>`. [Prosjektreglene](../../../../AGENTS.md) · [Kort arbeidsmal](../../../Active/Guides/BLENDER_BUILDING_WORKFLOW.md)

[Bestilling](#1-bestilling) · [Grunnlag](#2-grunnlag-og-gjenbruk) · [Spillruter](#3-plan-spillruter-og-sikt) · [Modellering](#4-geometri-og-byggemåte) · [Materialer](#5-materialer-og-teksturer) · [Slitasje og decals](#6-slitasje-skader-og-decals) · [Lys og tåke](#7-lys-eksponering-og-tåke) · [Import](#8-integrasjon-i-unreal) · [Kontroll](#9-kontroll-og-levering) · [Eksempler](#10-eksempler-i-signal--47) · [Kilder](#11-videoer-oppskrifter-og-referanser)

[Videre arbeid med realisme](REALISME_OPPFOLGING.md) beskriver fem undersøkelser og en første sammenlignbar spillerute i East Wing.

## 1. Bestilling

Kopier blokken inn i byggets arbeidsgrunnlag. Før mål eller plasseringer som antakelser der kildegrunnlaget er åpent.

```text
Bygg, område og funksjon:
Omfang: [nybygg / ombygging / fasade / interiør / material- og lyspass]
Byggeår eller periode, nåværende bruk og vedlikehold:
Rolle i Story og Freeform:
Spillerens formål og hva som må være lesbart:
Ankomst, veien mellom sporene, returen og en alternativ utgang:
Tilgjengelige etasjer og eventuelle kjellerforbindelser:
Visuelt mål på avstand / ved terskel / tett på:
Referanser, kjente mål og åpne antakelser:
Eksisterende plassering, dører, interaksjoner og lys som skal bevares:
Materialer, normal slitasje og stedsspesifikke skader:
Mål for dag, skumring, natt og relevante strøm-/værtilstander:
Første prøvefelt og tilhørende spillrute:
Målmaskin, grafikkprofil og avtalt frametid:
Kilder, ønsket leveranse og eier av arbeidet:
```

Velg et prøvefelt som viser flere materialer og et fysisk møte mellom dem. En inngang gir ofte vegg, karm, terskel, bakke og skygger i ett utsnitt. Finn ett bilde som viser hvordan helheten skal leses, og bruk nærbilder for dimensjoner, overflater og sammenføyninger.

## 2. Grunnlag og gjenbruk

- **Sted og tid.** Finn referanser for den aktuelle typen bygg i New Mexico rundt 1986. Se etter takform, vindusinntrukking, materialer, festeanordninger, ledninger, skilt, utskiftede deler og terrengkontakt. Bruk oppdiktede merkevarer der prosjektreglene krever det. La et bygg i drift ha synlige reparasjoner og rengjorte soner.
- **Eksisterende kilder.** Les design, gjeldende byggeplan, Blender-kilde, generator, assetmanifest, runtime-innlasting og materialbinding før utskifting. Søk prosjektbiblioteket og prosjektets egne assets. Se deretter etter aktuelle filer i de lokale Cosmos- og FAB-bibliotekene. Hold Cosmos-modeller og rippede modeller utenfor referanser og input til Tripo3D og bildeverktøy. Følg repoets lisens- og importpraksis for innhold fra assetbibliotekene. [Prosjektets teksturbank](../Textures_20261112/README.md) · [Gratisressurser](../../../Research/FREE_ASSET_CATALOG.md)
- **Nullpunkt.** Ta ett bilde av bygget og ett fra den viktigste spillerposisjonen. Ved ombygging registreres world-root, akser, orientering, gulvhøyde, terrengkontakt, plassering av dører/hengsler, interaksjons-ID-er, kollisjon, eventuell navmesh og relevante strøm-, Story- og lagringstilstander før endring.
- **Referansepakke og plansje.** Vis fasade og reelle åpninger, romplan for hver tilgjengelige etasje og de viktigste snittene. Bruk den faste referansepakken for viktige interaktive gjenstander. Kryssjekk skjematiske illustrasjoner mot målsatt byggegrunnlag før modellering. [Regler for viktige gjenstander](../../../../AGENTS.md#fast-regel-viktige-gjenstander-lages-etter-referansepakke-tom-12-november-2026)

| Kilde eller asset | Brukes til | Målt eller antatt | Kilde-/lisensstatus | Hvor i prosjektet |
| --- | --- | --- | --- | --- |
| [Referanse eller eksisterende mesh] | [Form/materiale/rekvisitt] | [Mål med enhet] | [Egen/privat/annen] | [Repo-/assetsti] |

## 3. Plan, spillruter og sikt

1. **Plasser funksjonen først.** Marker ankomst, mål/spor, arbeidsplass, eventuell trussel og veien ut. Gi viktige undersøkelsesområder minst to sammenhengende, brukbare ruter. Bruk troverdige forbindelser mellom rom og fordel utgangene. For et lite enromsbygg kan to utganger med en utvendig forbindelse gi en rundløype.
2. **Tegn faktiske åpninger.** Før ID, tilstøtende rom, fri bredde/høyde, slagretning og eventuell lås. Tegn trapp, repos, rampe og gulv på begge sider. Der størrelsen tillater det, gi kjeller eller utsatt etasje en alternativ forbindelse til uteområdet. Påkrevde fluktruter skal kunne brukes begge veier uten en ukjent nøkkel eller uvarslet mekanikk.
3. **Legg inn siktbrudd og plass til å passere.** Bruk veggfelt, opake møbler, hjørner eller nisjer. Tegn gangsonen rundt dem. Kontroller sikt fra stående og huk, også gjennom vinduer. Skjul kan bryte sikt, og en trussel som så spilleren gå inn kan fortsatt undersøke stedet.
4. **Prøv rutene før detaljering.** Sperr hovedinngangen og prøv alternativet. Sperr hovedtrappa i bygg med etasjer og prøv alternativet. Kontroller adgang, dørslag, terskel, trapp, sikt og eventuelt trussel med faktisk spillerkollisjon i Unreal. Bruk romgrafen til å finne blindveier tidlig.

| Rom / punkt | Hva spilleren gjør | Vei inn | Alternativ vei ut | Skjul eller siktbrudd |
| --- | --- | --- | --- | --- |
| [Spor eller rom] | [Handling] | [Dør-ID og sammenhengende rute] | [Dør-ID og sammenhengende rute] | [Opak flate og passasje] |

| ID og etasje | Fra / til | Fri åpning og terskel | Dørslag eller trapp | Lås eller tilstand | Retur mulig |
| --- | --- | --- | --- | --- | --- |
| [D01] | [Rom–ute] | [Mål] | [Retning] | [Normal / hendelse] | [Ja / vilkår] |

[Byggeregelen i repoet](../../../../AGENTS.md#fast-regel-undersøkelse-sniking-jakt-og-flukt-i-bygg) · [Målsatt eksempel i Caliche-skolen](../CalicheSchool_V2/BYGGESPESIFIKASJON_V2.md)

## 4. Geometri og byggemåte

| Gjennomgang | Bygg og vurder |
| --- | --- |
| **Gråboks** | Sett fundament, veggtykkelser, gulv, tak, etasjer og målte åpninger. Se bygget i faktisk terreng og fra spillerhøyde. Kontroller rute og romproporsjoner før interiør og materialer. |
| **Konstruksjon** | Vis hvordan bygningsdelene møtes. Modellér reelle vindusrecesser, terskler, sålbenker, gesims, sokkel, beslag, ventilasjon, renner og nedløp der typologien tilsier det. Plasser feste, kabel og avrenning med en tydelig ende eller overgang. |
| **Moduler** | Del langs naturlige skjøter. Bruk felles grid og pivotkontrakt. Gjenbruk karmer, profiler og lister. Skill dørblad, glass og interaktive deler fra statisk skall der det trengs. |
| **Spillavstand** | På avstand skal silhuett, taklinje og inngang leses. Ved terskel skal åpning, dybde og materialskjøt leses. Tett på skal kontaktdetaljer og slitasje tåle skrålys. Gi bakgrunnsbygg detaljnivå etter faktisk innsyn. |
| **Avfasing og dybde** | Bruk geometri på kanter som må egne seg for nær silhuett, skygge eller fotkontakt. Bak små fasetter og ruhet i normal-/ruhetskart. Bruk trim sheet når flere modeller kan dele de samme UV-båndene, med nok padding for mips. |
| **Kollisjon og LOD** | Bruk tilpasset kollisjonsproxy, ekte åpninger og fri dørbevegelse. Hold LOD-er i samme koordinatramme og sjekk silhuett, gulv, retning og åpninger ved bytte. Velg LOD eller Nanite etter den faktiske import- og renderløypen. |

Før mål for fundament, inntrukne vinduer, takkant, gulv og spillkritisk klaring. Legg før/etter i samme kameravinkel. Rett store proporsjons- og konstruksjonsfeil mens det fremdeles er raskt å flytte geometri. [Eksempel på redigerbar Blender-kilde og importkontrakt](../../../../unreal/Signal47/Tools/mesadiner/README.md)

## 5. Materialer og teksturer

| Beslutning | Start her |
| --- | --- |
| **Grunnflate** | Bruk eksisterende PBR-sett for puss, blokk, betong, stål, tre eller flis der de passer. Kontrollér skala med sjakkmønster og kjent mål. En prøve for fint puss kan være en 2K-flis over **2 × 2 m**. Mål fugehøyde og korn mot referanse. |
| **UV-er** | I TownRemodel er UV0 i meter og `UVScale = 1 / tile_m`. Bruk modellenes eksisterende kontrakt andre steder. Behold retning på murfuger, treverk og korrugering. Bruk ledig unik UV-kanal til lokalt malte masker. Kontroller kanalbruk, UV-strekk og padding. |
| **Fargerom og pakking** | Base Color i sRGB. Normal, roughness, metallic, height, AO og masker som lineære data. TownRemodels **ORH** bruker R = AO, G = Roughness, B = Height. Test at avslag leses som fordypning i skrålys og vend kun grønnkanalen der normalformatet krever det. |
| **Variasjon** | Start med jevn base, så svak makromaske for farge og ruhet over større felt. TownRemodel har allerede makroskalaer på ca. 3,1 og 7,3 m. Beskytt lesbar orientering på modulene. Verdenskoordinater kan gi sammenhengende makro på statiske flater. Lokale UV-er holder mønsteret i ro på bevegelige dører. |
| **Ruhet og normal** | Se flaten i dagslys og med bevegelig spillerlykt. Bruk egne ruhetsverdier for støv, puss, maling og metall. Prøv normalstyrke på halv verdi hvis flaten ser for grov ut. Legg mikrorelieff i normal og tydelige formendringer i geometri. |
| **Masker og baking** | Bruk en unik malt maske for bestemt plassering, vertexfarge for brede soner der mesh har tetthet, og en bakt tekstur der Cycles-prosedyren lager detaljene. Bak normal fra high til low med aktivt mål, kontrollert cage/ray distance og mipsjekk. Blender-noder for Bevel, Pointiness, AO og kompositering gir forfatterdata. Eksporter maskene og kartene som Unreal-materialet faktisk bruker. |

Sett `VertexDirt` først etter verifisert import av vertexfargene. TownRemodel forventer R for utvendig bakkesmuss, G for innvendig slitasje, B for solbleking og A for relieffmaske. Manglende vertexfarger kan tolkes som helt hvitt. Nanite støtter vertexfarger på assetet. For instansvis maling på Nanite kan en unik masketekstur eller Texture Color være aktuelt, avhengig av Virtual Textures og prosjektoppsett. [TownRemodel-materialgenerator](../../../../unreal/Signal47/Tools/townremodel/look_materials.py) · [Unreal Mesh Paint](https://dev.epicgames.com/documentation/en-us/unreal-engine/activating-and-using-mesh-paint-mode-in-unreal-engine)

| Flate / slot | Grunnsett og flisstørrelse | Farge / normal / ruhet | Makro / lokal maske | Avstand og målprofil |
| --- | --- | --- | --- | --- |
| [Fasade eller karm] | [Navn, meter] | [Kart og skala] | [UV / kanal / styrke] | [Meter, Low/High] |

## 6. Slitasje, skader og decals

Plasser hvert synlige spor ut fra bruk og materialet under. Omkring håndtak kan maling bli blankere før den flasser. På garasjegulvet finnes slitasje langs hjulspor eller under arbeidsbenken. Støv samler seg ved bakke og i skjermede kanter. Avrenning starter ved en dryppkant, over en åpning eller ved faktiske beslag. Bruk stedets bakkefarge som utgangspunkt for støv. La reparasjoner ha forskjell i farge og ruhet der de møter original flate.

| Spor | Velg teknikk | Utførelse |
| --- | --- | --- |
| Solbleking og støv mot bakken | Makromaske, bred vertexmaske eller unik tekstur | Svake farge- og ruhetsskift. Bruk høyde relativt til sokkel eller terreng og ujevn kant. |
| Avskallet maling eller pussreparasjon | Malt maske og to materialtilstander | Avgrens området manuelt. Bryt den malte maska med grunge. Bruk `Lerp` først. Bruk `HeightLerp` og eventuelt et smalt normalbånd hvis overgangen trenger mer form. Underlaget får egen respons. |
| Slitt karmkant | Bakt kantmaske, lokale skrap og støv | Prøv `saturate(malt sone × kant × grunge)`. Slitasjen skal bare slå inn ved reell kontakt. Bart metall får metallrespons. Rust, støv og maling er dielektriske. |
| Hårfin sprekk, skrap, flekk, avrenning eller skilt | Projisert decal eller bakt stensil | La sprekken følge en sannsynlig skjøt eller belastning. Bruk retningsstyrt skrap på metall. Bak et fast, unikt merke til tekstur hvis plasseringen hører til modellen. |
| Merke som fortsetter rundt kant | Mesh decal | La geometrien følge overflaten. Sjekk flimmer og dybde, samt målprofilens kostnad i bevegelse. |
| Dyp sprekk, knekt kant, løs profil | Egen meshvariant og kontroll av kollisjon | Bruk ekte dybde og modellér det synlige underlaget. Test fotkontakt, åpning og fri passasje på nytt hvis skadeformen berører ferdsel. |

**Unreal-oppsett.** Start med eksisterende decal-materialer og plasseringsløype. For et nytt projisert merke brukes Deferred Decal, Translucent eller Alpha Composite og en opacity-maske. Velg kanaler etter merket. En oljeflekk trenger typisk farge og ruhet. Grunne avslag kan trenge normalbidrag. Sjekk `Receives Decals`, `Decal Response`, sortering ved overlapp og om det finnes en manuell `ApplyDBuffer` i mottakeren. En manuell DBuffer-applikasjon bør bruke `Decal Response = None` hvis den håndterer responsen selv, for å unngå dobbel behandling. Hold projeksjonsboksen tett rundt flaten. East Wing bruker ofte 4–6 cm halvdybde på vegg. Prøv dør åpen og lukket, se langs veggen og vurder evt. naturlig utfading på avstand. [East Wing-kilden](../../../../unreal/Signal47/Source/Signal47/Private/S47EastWing.cpp) · [Epics decal-guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/decal-materials-in-unreal-engine)

| Merke / ID | Hva forårsaket det | Flate og plassering | Utstrekning / metode | Berørte kanaler | Kontroller |
| --- | --- | --- | --- | --- | --- |
| [Skrap, sokkelstøv eller reparasjon] | [Bruk, vær eller byggemåte] | [Mesh/slot og lokal posisjon] | [cm / decal, maske eller mesh] | [Farge, roughness, normal] | [Spillavstander, lekkasje, UV] |

## 7. Lys, eksponering og tåke

1. **Lys for en spiller i bevegelse.** Lag et mørkere forgrunnslag med for eksempel en karm, legg handlingen i et tydelig mellomplan og gi bakgrunnen en lesbar form. Bruk praktiske lyskilder som vindu, lysrør, arbeidslampe eller skilt. Et enkelt svakt fyll kan støtte lesbarheten ved behov. Bevar forskjellen mellom dagslys, skumring og faktisk nattemørke.
2. **Begynn i Clean med stabil eksponering.** Bruk eksisterende himmel, klokke, vær og strømdriver. `S47Web.cpp` oppretter global manuell eksponering uten fysisk kamera og bruker `M_WebTone`. `S47Lighting.cpp` legger scenens EV-bidrag til brukerens verdi. Behold dette samspillet. Test små scenejusteringer rundt null, for eksempel **−0,10 / 0 / +0,10 EV**, først når lysbasen fungerer. Sjekk lyse vinduer, mørke dørkarmer og leseflater før Local Exposure, glød og Carpenter. Fysiske lysenheter gir et sammenlignbart utgangspunkt. Bruk lux for sol, lumen for armaturer eller candela for kjegler der aksial intensitet skal holdes stabil ved vinkelendring.
3. **Skap én tydelig lysstråle der den passer.** Behold en svak global atmosfære fra eksisterende Exponential Height Fog. Bruk én lokal tåkelomme rundt en synlig lyskilde og form strålen med karm, persienne eller bjelke. Sammenlign lyskildens `Volumetric Scattering Intensity` på **0 / 0,4 / 0,8** og behold samme overflatelys. Prøv `Cast Volumetric Shadow` på kilden som trenger form. Sjekk veggens bakside og lukket dør for lekkasje.
4. **Velg tåke etter bruk.** Bruk Local Fog Volume til lomme med myk kant. Begynn med uniform skalering og sjekk kontur fra flere sider. Ved dårlig nærrespons les av global og lokal startavstand. Lokal UE 5.8.4 har global standard **1000 cm**. En diagnostisk prøve på **150 cm** påvirker alle lokale volum, så gjenopprett forrige verdi etter testen. Prøv en kortere `View Distance` for å konsentrere voxels i en avgrenset interiørtest. Bruk fjerne fog sheets der spillerens innsyn er avgrenset og kontroller overdraw. Volume-materiale med myke kanter og sakte støy kan vurderes der en sfære trenger en annen form.
5. **Prøv i faktiske spilltilstander.** På rask håndlykt eller blinkende lys kan temporal reprojeksjon gi striper. Sammenlign lavere volumspredning før du endrer overflatelyset. Test dag/natt, strøm, vær og feltkamera der det er relevant. Prøv Clean og Carpenter, og les av Off/Low/High. Ved kildekontroll var tåketrinnene Off = volumgrid av, Low = **16/64** og High = **8/96** for `GridPixelSize/GridSizeZ`. Lokal dis kan fortsatt tegnes med volumgrid av. Mål kandidatens faktiske profil før finere grid vurderes. Hold filmopptak med Movie Render Queue og kompositering som egne opptaksvalg.

### Utvendig nattlys etter William Faucher

- **Les silhuetten først.** Bruk eksisterende måne som retningslys over takkant, karm eller antenne. Gi formen en rolig bakgrunn med mørk himmel eller tynn dis, og løft de mørkeste flatene forsiktig med dagens himmelfyll ved behov. Sjekk formen fra ankomst, siden og returen. [Moonlight 8:18](https://www.youtube.com/watch?v=1LfiYtKDsac&t=498s) · [Sky Light 17:03](https://www.youtube.com/watch?v=1LfiYtKDsac&t=1023s)
- **Bruk bygget til å forme strålen.** Test takutstikk, stolper og virkelige åpninger som volumetriske lysblokkere. Se langs og på tvers av strålen. Lavere `Scattering Distribution` gir jevnere spredning. Høyere verdi fremhever lysstrålen når spilleren ser mot lyskilden. Sammenlign med dagens fase før en lokal justering. [Tåke 10:07](https://www.youtube.com/watch?v=1LfiYtKDsac&t=607s) · [Spredningsretning 15:27](https://www.youtube.com/watch?v=1LfiYtKDsac&t=927s)
- **La synlige lamper gi retning.** Varmt lys fra et eksisterende armatur kan vise terskel, port eller arbeidsplass. Prøv eventuelt ett lokalt kant- eller fylllys med avgrenset rekkevidde. Hold nødvendig dørmerking og ferdsel lesbar også når tåka er av, og vurder bildet ved relevant strømbrudd. Videoens tall og rendererinnstillinger gjelder et filmutsnitt i UE4.27. Bruk spillets UE5.8-oppsett og test lyskilder, skygger og indirekte lys i aktuelle grafikkprofiler. [Praktiske lys 18:27](https://www.youtube.com/watch?v=1LfiYtKDsac&t=1107s) · [Fyll og kantlys 19:44](https://www.youtube.com/watch?v=1LfiYtKDsac&t=1184s) · [Nattlysoppskriften i prosjektet](../CinematicFog/OPPSKRIFT.md#natt-ute-etter-william-faucher)

| Rom / ståsted | Lys, enhet og plassering | Lys / strøm / tid | Ønsket lesbarhet | Tåke og GPU-kontroll |
| --- | --- | --- | --- | --- |
| [Terskel, benk, tun] | [Kilde, intensitet og vinkel] | [Profil og tilstand] | [Spor, utgang, siktbrudd] | [Område, valgt trinn, resultat] |

[Detaljert lys- og tåkeoppskrift med kilde- og startverdier](../CinematicFog/OPPSKRIFT.md) · [Spillets filmprofiler](../../../Active/Guides/FILM_LOOKS.md)

Når stoff, vegetasjon eller støv er synlig langs ruta, prøv retning og vindkast sammen fra spillerkameraet. Bruk eksisterende vind som grunnlag og en lokal vektmaske til å holde stoffets feste i ro. [Vindoppskriften](../Vind/OPPSKRIFT.md) · [AI i spillutviklingen](AI_I_SPILLUTVIKLING.md)

## 8. Integrasjon i Unreal

- Behold redigerbar Blender-kilde og nødvendige kart. Bruk prosjektets eksisterende eksport og import for bygget. Registrer Blender- og Unreal-versjon ved faktisk eksportjobb samt hvilke koordinater, enheter, pivot og materialbindinger som er autoritative. Se visuell geometri og kollisjon samlet etter import.
- Kontroller riktig `/Game/…`-sti, materialslotter, kartimport, runtime-eier av dører, lys og decals, samt at mesh og interaksjon flyttes eller bevares som en enhet. Behold Story-/Freeform-kontrakten og verifiser lagring der endringen treffer den.
- Legg justerbare verdier i eksisterende instanser, konfigurasjon eller generator der den eier flaten. Lag én avgrenset kandidat og behold en reproducerbar sammenligning mot dagens utgave. Bruk eksisterende lookdev- og capture-verktøy når de dekker feltet.
- Kontroller om lokale bakte data, LOD-er og texel density overlever reimport, og om Low viser det spilleren trenger. For endringer med mange innholdsfiler følger pakking og opprydding prosjektets regler for arbeidskopier og disk. [Lookdev-pakken](../../../../unreal/Signal47/Tools/lookdev/README.md) · [Unreal-reglene](../../../../unreal/AGENTS.md)

## 9. Kontroll og levering

Bruk før/etter og én rask sjekk i vanlige iterasjoner. Tabellen er en meny for kontroll ved risiko, sluttkandidat eller når Tom ber om bredere test. Kjør tunge jobber sekvensielt etter prosjektets regler.

| Kontroll | Slik sammenligner du | Ferdig når |
| --- | --- | --- |
| **Form** | Samme perspektiv mot referanse, deretter fra faktiske ankomstretninger og relevante sider. | Fundament, taklinje, åpninger og terrengkontakt leses og plasseringen er korrekt. |
| **Materialeffekt** | Dagens bygg → grunnmateriale → grunnmateriale med maskert slitasje → samme med decals. Bruk ca. 10 m, 2–3 m og 0,5–1 m der avstanden er naturlig. Hold kamera, klokke, vær, lysstyrke og profil faste i hvert par. | Teksturskala, skjøter og ruhet ser troverdige ut. Skaden har riktig underlag, årsak og dybde. |
| **Materialfeil** | Bruk Buffer Visualization for Base Color, Roughness, Metallic og World Normal. Gå langs veggen med skrå spillerlykt. | Ingen tydelig flisrepetisjon, grønnkanalfeil, flimmer, synlig decal-boks eller lekkasje til andre flater. |
| **Ferdsel og sikt** | Gå begge veier, åpne og lukk, prøv alternativ inngang og trapp der aktuelt, og test faktiske interaksjoner, lagring og eventuell AI ved berørte funksjoner. | Spor kan undersøkes, dørtreff fungerer, klaringer er intakte og fluktruter og sikt oppfører seg som planlagt. |
| **Lys og spillerbilde** | Prøv Clean og valgt filmfilter. Gå gjennom lys/mørke, prøv synlige spor og feltkamera. Slå tåke og relevante lampetilstander av/på. | Spilleren finner neste handling og utvei. Lysstråler lekker ikke gjennom lukket vegg eller dør. Bevegelse og lysendringer gir lesbart bilde. |
| **Ytelse** | Mål samme skjermprosent, oppløsning og profil etter oppvarming. Bruk `stat gpu` / `ProfileGPU`, `stat streaming` og relevante visninger ved behov. Noter Base Pass, decal-/fog-pass, samlet GPU-tid og p95 frametid for sammenlignbare kjøringer. | Kandidaten møter avtalt budsjett på målmaskinen og kan leses på påkrevd lavere profil. |

For sluttprøven, legg relevante før/etter-bilder og et kort ruteklipp sammen med resultatet. Bruk grafikkstatistikk når effekten kan påvirke GPU eller teksturminne. Under iterasjon kan du gå direkte fra bilde til neste konkrete rettelse. [Epics visningsmoduser](https://dev.epicgames.com/documentation/en-us/unreal-engine/viewport-modes-in-unreal-engine) · [Epics GPU- og stat-kommandoer](https://dev.epicgames.com/documentation/en-us/unreal-engine/stat-commands-in-unreal-engine)

```text
Bygg og kilde/revisjon:
Leveranse: [design / Blender-kilde / importert kandidat / pakket bygg]
Gjenbrukte assets og materialer:
Mål eller visuelle valg gjort ut fra antakelse:
Bilder eller klipp:
Kontroll, profil, utfall: [PASS / FAIL / UNVERIFIED]
Feil eller åpne kontroller:
Viktigste neste rettelse ved behov:
```

## 10. Eksempler i SIGNAL / 47

| Sted | Sett teknikkene sammen |
| --- | --- |
| **SARO East Wing, serviceinngang** | Start med dagens vegg, karm, terskel og rampe. Ta referanse fra tunet. Prøv riktig materialskala, ett grunt betongavslag, støv langs sokkel og én lokal oljeflekk i garasjen. Hold den gamle avrenningen ved serviceåpningen borte i samsvar med dagens geometri. Prøv dør begge veier og kjør ruten med lykt. Bruk `-S47EastWingDecalProbe` ved orienteringsfeil og eksisterende inngangs-/dørtester når adkomst endres. |
| **SARO East Wing, lab** | Hold benken og utgangen synlige. Bruk persiennene til å forme én lysstråle og dagens 4500 K armatur som nattens arbeidslys. Sammenlign `EastWingHaze_Lab` sin radial/høyde-ekstinksjon **0,35 / 0,15** med forslaget **0,18 / 0,08**. Disse verdiene er oppsettsgrunnlag og prøveverdier. |
| **Caliche, bolig eller butikk** | Bruk passende puss eller blokk. Gi én vegg litt solbleking, støv i sokkelhøyde og en lokal pussreparasjon med synlig overgang. Vurder dør og vindu fra fortauet og i skrålys. Behold en lesbar passasje og bruk makrovariasjon over flere moduler. |
| **Mesa Diner** | Bruk originalen med blek puss, rød gesims, dype vinduer og lesbar entré som grunnlag. Bruk mild avrenning og tydelig teksturrespons i karm og terskel. Ved V2-arbeid, følg den målsatte byggeplanen for D01, D02, gjesterutene og faktisk dørslag. |

[Detaljplan for Mesa Diner V2](../MesaDinerV2/UNREAL_BYGGEPLAN.md) · [East Wing-designgrunnlag](../../EastWing/EAST_WING_PLAN.md)

## 11. Videoer, oppskrifter og referanser

- **Materialer, skader og stensiler.** [Cov Phillips / CG Boost](https://www.youtube.com/watch?v=ilaD-V8R1gI) viser grunnmaterialer, maskert puss-skade og decals. [Nico Linde](https://www.youtube.com/watch?v=s-kGlEsXTQw) viser skaleringsvariasjon, ruhet og materialtilpasning til omgivelsene. [Jamie Dunbar](https://www.youtube.com/watch?v=hAWLqRpzK6I) viser fargemiks, kantmasker, sprekker og høydegradient for smuss.
- **Unreal-materialoppskrifter.** [Ben Cloward](https://www.youtube.com/watch?v=pXOknekvmwE) viser teksturblanding ved ulike skalaer. [Tech Art Aid](https://techartaid.com/posts/procedural-building-random/) viser modulvariasjon. [Clara Tan](https://80.lv/articles/the-workflow-behind-an-abandoned-bar-modular-environment) viser puss, height blend og kantnormal. [Morten Olsen / Insomniac](https://gdcvault.com/play/1022323/The-Ultimate-Trim-Texturing-Techniques) viser gjenbruk av trim sheet og normalbakte fasetter. [National Park Service om puss](https://www.nps.gov/orgs/1739/upload/preservation-brief-22-stucco.pdf) viser typiske kilder til fukt- og sprutskade.
- **Filmatisk lys og tåke.** [Karim Yasser](https://www.youtube.com/watch?v=ey7r9WJksTI) viser atmosfære, fog sheets og stråler. [Andrew Averkin](https://www.youtube.com/watch?v=nIZpZyCrmMc) dekker fysisk lys, eksponering og gradering. [Josh Toonen](https://www.youtube.com/watch?v=Kjg6kCW2BtY) viser lokal volumtåke, blokkere, spredning per lys og GPU-profilering. [William Faucher](https://www.youtube.com/watch?v=1LfiYtKDsac) viser utendørs nattlys med månekantlys, himmelfyll, formet tåke og synlige armaturer.
- **Prosjektets gjennomganger.** [Bygningsoverflater med kapitellenker](../BuildingSurfaces/OPPSKRIFT.md) · [Volumetrisk tåke og filmatisk lys](../CinematicFog/OPPSKRIFT.md) · [Porteringsguiden](../../../Active/Guides/PORTERING.md).
- **Prosjektbiblioteket.** [AnyScene](https://github.com/Tombonator3000/prosjektbibliotek/blob/main/docs/ANYSCENE.md) ga arbeidsprinsippene om lokalt smuss, motiverte lys og sammenlignbare bilder. [Rom fra Blender til Unreal](https://github.com/Tombonator3000/prosjektbibliotek/blob/main/ressurser/x-2111849852350894319.md) ga kontekst for arbeidsdelingen. [EL4CTEOs tekstureringsreferanse](https://github.com/EL4CTEO/blender-skills/blob/b1b21dfb73bc40b874ebf2aa12645931bfed3523/skills/blender-texturing/SKILL.md) ga eksempler på bakte kantmasker. Disse kildenes skript og Unreal-integrasjon er uprøvd her. Native material- og importkontrakter i SIGNAL / 47 styrer produksjonen.
