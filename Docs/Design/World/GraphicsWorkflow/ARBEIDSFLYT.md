# Konseptbilder, materialer og dekaler i SIGNAL / 47

**Status** Gjeldende · **Gjelder** Alle nye og reviderte bygninger, uteområder, terrengflater, kjøretøy og rekvisitter i Unreal-utgaven · **Sist kontrollert** 22. november 2026

Ved nybygg eller større ombygging følger arbeidet bygget fra første referanse til ferdsel i spillet. Ved et avgrenset overflatebytte holder det å bruke eksisterende byggegrunnlag og prøve endringen på én representativ flate. Ta utgangspunkt i prosjektets egne modeller, materialer og importoppsett. [Prosjektreglene](../../../../AGENTS.md) · [Byggearbeid fra Blender til Unreal](../../../Active/Guides/BLENDER_BUILDING_WORKFLOW.md)

## 1. Bruk konseptbildene til å bygge og sammenligne

| Underlag | Bruk |
| --- | --- |
| Oversiktsbilde fra spillerhøyde | Plassering i terreng, silhuett, ankomst, inngang og avstand mellom elementer. Velg et utsnitt som kan gjentas i spillet. |
| Skråbilder og detaljark | Byggemåte, dybde, overganger, beslag, proporsjoner og hvor overflatene er slitt. |
| Målplan, riss og snitt | Fysiske mål, gulvhøyder, veggåpninger, etasjer, trapper og plassering av møbler. Løs avvik mellom bilde og målsatt grunnlag før modellering. |
| Farge- og lysreferanser | Grunnfarge og materialskiller i dagslys. Bruk samme utsnitt i skumring, natt eller relevante strøm- og værtilstander der lyset har en funksjon. |

Behold fungerende plassering, kollisjon og interaksjonsankre ved revisjon. For spillbare bygg dokumenteres formålet med rommene, ankomst, ruten mellom spor og veien ut. Viktige undersøkelsesområder trenger to sammenhengende rutevalg med faktiske åpninger. Vis dørslag, låser, trapper, siktbrudd og skjul på planen. Gå ruten i gråboks, også med hovedinngangen og, der det gjelder, hovedtrappa blokkert. Bakgrunnsbygg detaljeres etter spillerens avstand og faktiske innsyn. [Caliche-skolen som målsatt eksempel](../CalicheSchool_V2/BYGGESPESIFIKASJON_V2.md)

Les konseptet for tid, sted og konstruksjon. Mål fra riss eller byggeplan. Bruk materialkilder med flatt lys når du skal lage fargekart. Tilpass lyset i Unreal med lesbare kilder som vinduer, armaturer og verandalys.

## 2. Importer materialkartene etter overflatens behov

| Kart | Import og bruk |
| --- | --- |
| BaseColor | sRGB på. Koble RGB til Base Color. Bevar albedokilden med jevnt lys. |
| Normal | Lineært, Normalmap-komprimering og tangentsampler for tangentnormal. Behold grønnkanalen for DirectX. Vend den én gang ved konvertering fra OpenGL. |
| Roughness | Lineært, sRGB av. Koble kartets dokumenterte kanal til Roughness. Høy verdi gir mattere respons. |
| Metallic | Lineær maske eller konstant etter underlaget. Maling, tre, betong, jord og kraftig oksidasjon bruker dielektrisk respons. Masker bart metall der det er eksponert. |
| AO | Lineær lokal okklusjon. Koble til materialets AO-inngang når den finnes. Behold det separate kildekartet også ved tilpasning til et master-materiale uten AO-inngang. |
| Height | Lineær høyde med kjent enhet og amplitude. Behold kildepresisjonen dersom kartet brukes til ny baking eller relieff. Importer det i Unreal når materialet faktisk bruker det. |
| Pakkede kart | sRGB av. Koble R, G, B og eventuell A etter manifestet og mottakermaterialets kontrakt. Sjekk kanalrekkefølgen før gjenbruk. |

Se etter en materialinstans som allerede løser behovet. Bruk kartene eller konstantene som passer flaten. Sett dybde som endrer silhuett, skygge eller ganglinje i geometrien. Bruk normal og ruhet til mindre struktur. Der sceneimporten krever AO bakt inn, lag en avledet fargefil til den importen og behold de separate kildene. Unngå dobbel okklusjon i samme materialoppsett. [Epics teksturinnstillinger](https://dev.epicgames.com/documentation/en-us/unreal-engine/texture-asset-editor-in-unreal-engine) · [Prosjektets basefargepakke med manifest](../Textures_20261112/README.md)

**Flisskala.** Oppgi meter per flis i U og V. En UV-øy som dekker 0 til 1 bruker repetisjon lik overflatens mål delt på flismålet per akse. En vegg på 6 × 2,4 m med flis på 1,2 × 1,2 m bruker 5 × 2 repetisjoner. Dersom UV-ene allerede er i meter, bruk omvendt flismål direkte som UV-skala. Bruk Wrap for flisbare kart og samme transform på kartene som skal treffe hverandre. Sjekk ribberetning, vedretning, fuger, UV-strekk og overgang til naboøyer. Kontroller sømløse kart med 50 prosent forskyvning i begge akser. Sjekk dem også i lys og i bevegelse etter import.

**Variasjon.** Bruk større, svake variasjoner over grunnflisen og avgrens lokale reparasjoner eller kontrastfelt med materialslot eller maske. På en modell med bakt atlas, sjekk hva som deler UV-øyer eller slot før omfarging. Behold vinduer, karmer og andre flater utenfor fasademasken. Bruk lokal UV på bevegelige deler slik at mønsteret følger delen.

## 3. Bruk alfadekaler til avgrensede merker

1. **Velg plassering etter årsak.** Legg støv der bakken møter veggen, rust under utsatte beslag, mineralrenner nedenfor kanten de kommer fra, og slitasje rundt kontaktpunkter. Velg projeksjon for en lokal flekk på en forholdsvis flat mottaker. Bruk et decal-mesh eller en unik maske når merket må følge en kant, et sammensatt underlag eller en bevegelig del tett.
2. **Bevar alfa og margin.** Bruk RGBA med dokumentert alfa. For rett alfa er RGB fargen og A dekningen. Importer farge som sRGB med bevart alfakanal og **Compress Without Alpha av**. Bruk Clamp på utsnitt av enkeltmerker. Hvis arket brukes direkte, velg felt med dokumentert UV-rektangel og behold gjennomsiktig margin mellom feltene. For et likt 2 × 2-ark gir `UV * 0.5 + Offset` fire felt med offset `(0,0)`, `(0.5,0)`, `(0,0.5)`, `(0.5,0.5)`. Kontroller retningen i materialet. Bruk separate utsnitt dersom nabomerker blør inn ved lavere mipnivåer.
3. **Koble dekningen.** Gjenbruk prosjektets decal-parent der det passer. For et rett-alfa fargedekal i **Deferred Decal / Translucent** går RGB til Base Color, og A ganger ønsket styrke til Opacity. Behold mottakerens normal og ruhet for et rent fargemerke. Koble inn andre kart bare når merket skal endre den kanalen. Sjekk **Receives Decals** på mottakeren og **Decal Response** i materialet, eller mottakerens egen DBuffer-blanding. [Epic om decal-materialer](https://dev.epicgames.com/documentation/en-us/unreal-engine/decal-materials-in-unreal-engine)
4. **Hold projeksjonen grunn.** Rett den mot riktig flate, avgrens rundt kantene og bruk størrelse i fysiske mål. I East Wing-oppsettet angis `DecalSize` som halvdybde, halvbredde og halvhøyde i cm. Et merke på 80 × 50 cm kan starte med `(4, 40, 25)` mot en flat vegg. Sjekk glass, gulv, nabovegg, dørslag og overlapp fra siden. Fest et merke som skal følge en åpningsbar dør til dørbladet og sjekk begge dørtilstander. [East Wing-kilden](../../../../unreal/Signal47/Source/Signal47/Private/S47EastWing.cpp)

## 4. Lever og kontroller i riktig scene

- **Kildepakken.** Legg byggegrunnlag og grafikk under `Docs/Design/World/<StedEllerBygg>/`. Før hvilke bilder som styrer utsnitt, form og mål. Oppgi materialets flismål, filnavn, oppløsning, kanalbruk, normalformat og hvilke slotter det passer til. Før UV-rektangel eller pikselutsnitt, alfatype og startmål for hvert decal. Knytt pakken til kilde- og assetreglene i repoet.
- **Første prøve.** Sett materialet på én flate, ett bygg eller én rekvisitt før utbredelse. Se Base Color, Roughness og World Normal i relevante buffervisninger. Sjekk normalretning i skrålys, skjøter, flisrepetisjon, mipnivåer, alfakanter og decal-lekkasje. Bruk normalt spillerkamera og sjekk relevante grafikkprofiler.
- **Sammenligning.** Ta før og etter fra samme kamera og lysinnstillinger. Se stedet fra ankomst, ved terskel eller typisk brukspunkt, og tett på der spilleren kan komme. Gå forbi i bevegelse og sjekk at dører, trinn, spor, utganger og eventuell alternativ rute fungerer og kan leses.
- **Overlevering.** Før hvilken kildepakke, scene og kandidat som ble brukt og hvilke kontroller som faktisk er gjort. Registrer de gjenstående import- og spillprøvene der arbeidet følges opp.

[Ressursbibliotekets Unreal-lookdev](https://github.com/Tombonator3000/prosjektbibliotek/tree/main/skills/unreal-lookdev) · [Ressursbibliotekets arbeidsflyt for spillbare bygg](https://github.com/Tombonator3000/prosjektbibliotek/tree/main/skills/spillbare-bygg)
