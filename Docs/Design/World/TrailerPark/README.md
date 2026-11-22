# Trailerparken ved riksveien

**Status** Referanse · **Gjelder** Trailerparken ved Caliche og parkens vanntårn, sørøstlige New Mexico i 1986 · **Sist kontrollert** 22. november 2026.

Åtte konseptbilder og ni materialsett til de eksisterende trailerhusene og vanntårnet. Mål og åpninger følger [bestillingen](BESTILLING_CODEX_20261122.md). [Manifestet](texture_manifest.json) har kartfiler, flismål, prompter og kontroller.

## Konseptbilder

| Bilde | Bruk i byggingen |
| --- | --- |
| [Riksveien, dag](Konsept/01_Riksveien_Dag.jpg) og [samme utsnitt i skumring](Konsept/02_Riksveien_Skumring.jpg) | Caliche fra asfalten, fire single-wide på hver side med kortenden mot innkjøringen, to biler og et tomt skilt på to stolper. Tomtene har ulik avstand og tilbaketrekk, bilene står på skrå, og tårnet er trukket ut av veiaksen. Bruk dagsbildet for støv og falmet maling, skumringsbildet for varme vinduer og verandalys. |
| [Trailer på skrå](Konsept/03_Trailer_Skra.jpg) og [riss med plan](Konsept/04_Trailer_Riss.jpg) | Sokkel, lavt tak og kjøler. Langsiden har to dører og tre skyvevinduer. Risset er tegnet etter målene under. |
| [Fargeark](Konsept/05_Trailer_Fargeark.jpg) | Samme fasade i krem/turkis, gul/hvit, hvit/brun og lysegrønn/krem i leseretning. Bruk to hus per kombinasjon, fordelt mellom radene. |
| [Detaljer](Konsept/06_Detaljer.jpg) | Øverst i leseretning vises dør med trinn og metallmarkise, skyvevindu med gardin og fordampingskjøler. Nederst vises sokkel, propanflaske og vinduskarm med vannflekker. |
| [Vanntårn på skrå](Konsept/07_Vanntarn_Skra.jpg) og [riss med fotplan](Konsept/08_Vanntarn_Riss.jpg) | Klinket tank, kjegletak med lufting, gangring, bur rundt stigen og rustent fagverk. I venstre riss ligger bakre bein bak de fremre. Risset til høyre vrir visningen 18° så alle fire bein og føtter kan leses. |


**Arbeidsrekkefølge.** Match først kameraet ved riksveiskulderen i dagens scene. Bruk dagsbildet for plassering, silhuetter, grus og materialfarge. Bruk samme kamera i skumring for å vurdere verandalys, gardinvinduer og om grusveien fortsatt er lesbar. Ta mål og åpninger fra rissene. Bruk skråbildene og detaljarket til takkant, sokkel, markise, trinn og slitasje. JPG-ene brukes som visuelle referanser i sammenligningen.

## Mål og ferdsel

- Trailerlengder 16,50 / 18,30 / 19,20 / 20,10 m. Bredde 4,30 m og høyde 3,30 m til møne fra bakken. Kjøleren kommer over taket. Referanserisset viser 18,30 m. Sokkel til gulv er 0,57 m i risset.
- Langsiden måles fra kortenden mot grusveien. Hold begge døråpninger på 3,20–4,20 m og 12,20–13,20 m, også på de andre lengdene. Fri dørhøyde 2,05 m. Skyvevinduene på langsiden i 18,30 m-risset ligger på 5,70–7,55 m, 9,40–11,25 m og 15,35–17,20 m. Ved annen huslengde følger det bakerste vinduet bakenden. Flytt det like mye som lengden endres fra 18,30 m. Hold de to vinduene mellom dørene fast.
- Planen viser et mulig interiør dersom et skall senere åpnes. Stue og kjøkken er sammenhengende. Badet har dør til gangen, og soverommet har egen åpning fra enden av gangen. Den okerfargede firkanten viser et mulig spor på kjøkkenbenken. Den blå løypa går mellom sporet og begge dørene, ned separate trinn og tilbake rundt huset til grusveien. Hold cirka 1,10 m fri bredde inne og minst 1,20 m ute etter dekor. Høy skillevegg ved badet og husets hjørne bryter sikt. Bruk begge utganger uten lås i denne ruten.
- Ved blokkert fremre inngang eller fremre trinn går ruten via sidedøren ved 12,20–13,20 m, trinnene og den frie siden av huset. Ved blokkert bakre trinn fungerer fremre dør og trinn. Ved sperret avkjøring til riksveien gir åpne passasjer mellom husene veien mellom grusen og utsiden av husrekkene. Rundt tårnet går ferdselen på bakken på begge sider av fundamentene. Hold passasjene åpne når tomtene spres, og parker bilene utenfor ganglinjene. Tårnstigen er vist som servicetilkomst.
- Tårnbeina står 4,40 × 4,40 m senter til senter. Tankens sylindriske del starter 14,00 m over terrenget, er Ø 6,40 m og 5,00 m høy. Risset foreslår 0,72 m takstigning over tanken, pluss lufting. Fire separate betongføtter. Behold gangringen rundt tankbunnen, midtrøret og to felt med kryssavstivning.

Rissene gir plassering og mål. Skråbildene gir materialer og slitasje. Fargevarianter og dekaler kan prøves på eksisterende skall der UV-ene tillater det.

## Materialer og dekaler

Alle kart er 2048 × 2048 PNG. Hvert materialsett har BaseColor, tangentnormal i DirectX, Roughness, AO og 16-bit Height. Bruk sRGB på BaseColor og lineære data på de øvrige kartene. Bruk normalmap-innstilling i Unreal med beholdt grønnkanal. For Siding bruker fasaden ett BaseColor for grunnfargen og ett for båndet. De seks fargefilene dekker de fire kombinasjonene med samme normal, ruhet, AO og høyde. Båndet kan avgrenses med UV-er, materialfelt eller maske etter hva skallet støtter.

| Sett | Meter per flis, U × V |
| --- | --- |
| Siding | 1,20 × 1,20. 12 ribber à 0,10 m. |
| Trim | 1,00 × 1,00. Slipingen går langs U. |
| Door | 1,00 × 1,00. Selve dørbladets emalje. |
| Skirting | 1,12 × 1,12. 16 loddrette bølger à 0,07 m. |
| Roof | 2,40 × 2,40. Fire tjæresømmer à 0,60 m. |
| TankSteel | 2,513274 × 2,50. Åtte repetisjoner rundt og to opp tanken. |
| TowerSteel | 1,60 × 1,60. Bein, stag og gangring. |
| Concrete | 1,25 × 1,25. Betongføttene. |
| Caliche | 3,00 × 3,00. Støvete grusvei og kjørespor. |

### Importer ett materialsett og prøv det på én flate

| Fil | Import i Unreal | Inngang i materialet |
| --- | --- | --- |
| BaseColor | sRGB på, fargekomprimering. | Base Color. |
| Normal | Normalmap-komprimering, sRGB av, Flip Green Channel av. Kartet er allerede DirectX. | Normal, i tangentrom. |
| Roughness | Lineær gråtone, sRGB av. | Roughness, les R. |
| AO | Lineær gråtone, sRGB av. | Ambient Occlusion, les R. Behold Base Color separat. |
| Height | Behold 16-bit lineær kilde. | Valgfritt høydegrunnlag for videre baking eller godkjent høydeeffekt. Bruk Normal for relieff i første pass. |

Gjenbruk prosjektets grunnmateriale der det støtter kartene. Test en materialinstans på én trailer og tårntanken. For lakk, rust, støv og grus brukes dielektrisk respons som utgangspunkt. Dersom en flate har synlig bart metall, bruk en egen maske for de områdene. Pakken har ingen Metallic-fil. [Epic om teksturinnstillinger](https://dev.epicgames.com/documentation/en-us/unreal-engine/texture-asset-editor-in-unreal-engine)

Bruk samme UV-er for alle kart i et sett og Wrap i begge akser. Når en UV-øy dekker 0–1, sett repetisjon per akse til fysisk lengde delt på flismålet. En kledningsflate på 6,0 × 2,4 m bruker for eksempel 5 × 2 repetisjoner. Legg ribbene vannrett og sokkelbølgene loddrett. På tanken bruker UV-ene åtte repetisjoner rundt og to i høyden, med den loddrette UV-skjøten vendt vekk fra riksveien.

Sjekk Tripo-skallets materialslotter og UV-er før du bytter kart. Der fasaden har egnet slot eller maske, tildel grunnfarge og fargebånd fra samme palett i fargearket. Del normal, ruhet og AO mellom fargene. Hvis en enkelt bakt atlasflate også dekker vinduer, karmer og dører, behold den på plass og prøv lokal tint via en presis fasademaske eller projiserte dekaler. Bruk egne slotter der tårntank, stag, føtter eller grus allerede er separert.

[Dekalarket](Textures/Decals/Decals_BaseColor.png) har rett alfa og fire felt med gjennomsiktige marger. UV-koordinatene er målt fra øvre venstre bildekant. Klipp til ett felt om gangen og behold margen i mippene.

| Felt | U | V | Plassering og startmål |
| --- | --- | --- | --- |
| Øverst til venstre | 0–0,5 | 0–0,5 | Rust fra nagler, kantprofiler eller beslag. 0,65 × 0,90 m. |
| Øverst til høyre | 0,5–1 | 0–0,5 | Calichestøv ved nedre veggkant. 1,40 × 0,55 m. |
| Nederst til venstre | 0–0,5 | 0,5–1 | Mineralrenner under vinduskarm. 0,85 × 0,65 m. |
| Nederst til høyre | 0,5–1 | 0,5–1 | Skitt rundt håndtak. 0,30 × 0,30 m. |

### Bruk alfa på hvert merke

1. Klipp gjerne ut ett 1024 × 1024 RGBA-felt per merke med hele den gjennomsiktige margen intakt. Bruk pikselgrensene 0, 1024 og 2048 i begge akser. Importer utsnittene som fargeteksturer med sRGB på, Clamp i U og V, og **Compress Without Alpha av**. Se på A-kanalen i Texture Editor før du kobler materialet.
2. Gjenbruk prosjektets projiserte decal-oppsett. For denne fargepakken brukes materialdomene **Deferred Decal** og **Translucent**. Koble RGB til **Base Color** og A × en justerbar styrke til **Opacity**. Alfakanalen er rett alfa. La Normal og Roughness på mottakerflaten stå som før. Sjekk at mottakeren har **Receives Decals** på og at **Decal Response** inkluderer Color. Ved egen DBuffer-blanding følger du mottakermaterialets eksisterende oppsett. [Epic om decal-materialer](https://dev.epicgames.com/documentation/en-us/unreal-engine/decal-materials-in-unreal-engine)
3. Hvis du bruker hele arket i ett materiale, la en materialinstans velge feltet med `AtlasUV = LocalUV * 0.5 + Offset`. Bruk offset `(0, 0)`, `(0.5, 0)`, `(0, 0.5)` og `(0.5, 0.5)` i leseretning. Bruk de separate utsnittene hvis et nabomerke blør inn ved lavere mipnivåer.
4. Rett projeksjonen inn mot flaten og gjør boksen grunn. Størrelsene over er hel bredde × høyde. For prosjektets `UDecalComponent` angis `DecalSize` som **halvdybde, halvbredde, halvhøyde i cm**. Vindusdekalet på 0,85 × 0,65 m kan starte med `(4, 42.5, 32.5)`. Hold det under karmen og utenfor glasset. La håndtaksmerket følge dørbladet dersom døra kan åpnes. [East Wing-oppsettet i repoet](../../../../unreal/Signal47/Source/Signal47/Private/S47EastWing.cpp)
5. Prøv fra riksveien, langs veggen og tett på. Slå av og på dekalene i samme lys. Sjekk at markeringsboksene er usynlige, at rust og vann renner nedover, og at merkene holder seg på riktig flate i skrålys og på avstand. Sammenlign deretter hele tunet mot dag- og skumringsbildet fra samme kamera.

## Kontroll og opphav

- Sømløse kart er forskjøvet 1024 piksler i begge akser og sett på som ark. Kantoverganger er sammenlignet med forskjellene mellom nabopiksler inne i flisa. Sømmer i takbelegget og klinkeplater er del av materialet. Dekalarket er kontrollert for gjennomsiktige skiller mellom feltene.
- Normalretning og styrke er sammenlignet med høydekartets gradient i meter. Ruheten ligger innenfor 0,35–0,95. Basefargene bruker flat farge med slitasjevariasjon. Relieff og lokal okklusjon ligger i egne kart. Restlys i grusgrunnlaget er vurdert visuelt.
- Alle åtte JPG-ene er sett over for lesbar tekst, logoer og synlige moderne detaljer. Dører, vinduer, bein og proporsjoner er kontrollert mot rissene og målene over. Fotokonseptene har perspektiv og gir omtrentlige, visuelle proporsjoner.
- Førsteutkastet og de nye bildegenereringene er egenprodusert i ChatGPT/Codex. Tripo-forhåndsvisningen ble sett på for skallformen. Prosjektbibliotekets CHORD- og Material Maker-profiler ble brukt til metodevurdering. Kartene er bakt fra periodiske høydefelt og bearbeidede egne teksturutkast med NumPy, SciPy og Pillow.
- UV-tilpasning på de eksisterende skallene, import, ferdsel, sikt, kollisjon og lys i Unreal gjenstår hos Claude. Ruteprøven her er en kontroll av åpninger og sammenheng på planen.
