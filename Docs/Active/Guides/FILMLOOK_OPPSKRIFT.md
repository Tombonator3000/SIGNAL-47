# Oppskrift: volumtåke og filmlook i SIGNAL / 47

**Status:** Referanse/forslag · **Gjelder:** UE 5.8.4 (Linux/Vulkan, RTX 3080 10 GB) · **Sist kontrollert:** 19. november 2026 mot `main` ved `d842927a8`, grenen `origin/claude/nighthaze3-20261119` (`5cf3c9979`) og lokal motorkilde i `~/.local/opt/UnrealEngine-5.8.4`.

Oppskriften bygger på [Codex' oppskrift for East Wing](../../Design/World/CinematicFog/OPPSKRIFT.md). Den er testplanen for laben, og denne filen gjentar den ikke. Alle forsøkene så langt står i [forsøksloggen](FILMLOOK_FORSOKSLOGG.md). Her står det vi har lært av rundene 19. november, hva motorkilden faktisk gjør, og hva vi bør prøve videre ute.

Lenker til koden går fra `Docs/Active/Guides/`. Motorkilde er oppgitt som `Engine/...:linje` i lokal UE 5.8.4.

## Kort om det vi har lært

1. **Tåkelommer nærmere enn 10 m vises ikke.** `r.LocalFogVolume.GlobalStartDistance` er 1000 cm som standard. Motoren bruker grensen både i volumtåken og i den analytiske tegningen. I laben står spilleren nesten alltid nærmere enn 10 m. ([Epic: Local Fog Volumes](https://dev.epicgames.com/documentation/en-us/unreal-engine/local-fog-volumes-in-unreal-engine); `Engine/Shaders/Private/VolumetricFog.usf:193` og `:212`)
2. **Med 1200 m volumrekkevidde blir lagene i dybden grove.** Fordelingen er eksponentiell, med 32 som skala. Ved 1200 m blir hvert dybdelag 9 m tykt på Low (64 lag) og 4 m på High (96 lag), også 10–40 m fra kameraet. En tåkelomme på 6,5 m havner da i ett til to lag. Det passer med den kornete oransje skyen i Caliche. (Utregnet fra `Engine/Source/Runtime/RenderCore/Public/RenderUtils.h:721`; se tabellen under.)
3. **Lokale tåkevolum må skaleres likt i alle akser.** Epic sier at ulik skalering per akse ikke støttes. Både lommene og labvolumet ble skalert ulikt i hver akse. ([Epic: Local Fog Volumes](https://dev.epicgames.com/documentation/en-us/unreal-engine/local-fog-volumes-in-unreal-engine))
4. **Volumets egen `FogPhaseG` gjelder ikke i volumtåken.** Når et lokalt volum legges inn i volumtåken, bidrar det bare med tetthet og albedo. Retningen på spredningen kommer fra den globale `VolumetricFogScatteringDistribution`. Hos oss er den 0,35. (`Engine/Shaders/Private/VolumetricFog.usf:262–275` og `:554`. Dette står ikke i Epics dokumentasjon.)
5. **Volumtåken legger seg også over himmelen.** Volumtåke støtter ikke Fog Cutoff Distance. Lys luft foran stjernene løfter derfor himmelen. Det er grunnen til at frontlysene gjennom frontruta ga +36 % på himmelen. ([Epic: Volumetric Fog](https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-fog-in-unreal-engine); `Engine/Source/Runtime/Engine/Classes/Components/ExponentialHeightFogComponent.h:132`)
6. **`M_WebTone` erstatter hele tonemapperen.** Da kjører ikke Unreal sin LUT/fargegradering, Local Exposure, filmkorn, vignett, kromatisk aberrasjon eller bloom-blanding. Innstillinger for dette i Post Process Volume har ingen virkning. All filmlook må lages i `film_tone.hlsl`. (`Engine/Source/Runtime/Renderer/Private/PostProcess/PostProcessing.cpp:1083–1084`, `Engine/Shaders/Private/PostProcessTonemap.usf:91, 226, 413`)
7. **Det som virket:** den rosa skumringen og neonlyset ble levert og likt. Fra runde 3 fungerte den myke lyse luften under kalesjen og gløden rundt hodene på SARO-tunet. Begge er små steder med blokkere og nær bakken.

## Hvorfor de tidligere rundene feilet

| Runde og resultat | Årsak | Kode |
| --- | --- | --- |
| **Runde 1–2: global natthaze** (`s47.nighthaze`, nå av). Haze syntes knapt ved lampene og løftet himmelen ved SARO. | Haze ligger i det andre laget av den globale høydetåken. Det fyller luften overalt, og blikket opp går gjennom laget før det når himmelen. Med Reach 260 m blir alt lys i laget med i volumtåken foran stjernene. Lampene ble satt ned til 0,4 av spredningen sin for ikke å gi glorie, så tettere luft ga omtrent samme lys som før. | [S47Atmos.cpp:30](../../../unreal/Signal47/Source/Signal47/Private/S47Atmos.cpp) (`s47.nighthaze`), `:42` (`LampScatter` 0,4), `:56` (`Reach` 260), `:202` (`ApplyNightHaze`) |
| **Runde 3: tåkelommer på fire steder samtidig, uten blokkere.** Svake klumper. I Caliche ble det en kornete oransje sky. | (a) Volumrekkevidden i Caliche er 1200 m. Det gir dybdelag på 4–9 m. (b) Lommene var skalert ulikt i hver akse, og det støttes ikke. (c) `PocketPhase` 0,6 hadde ingen virkning i volumtåken. (d) Innenfor 10 m var lommene borte på grunn av GlobalStartDistance. (e) Hodene i Caliche har lite rundt seg som kan blokkere lyset. | [S47Lighting.cpp:704](../../../unreal/Signal47/Source/Signal47/Private/S47Lighting.cpp) (`Lerp(14000, 120000, Caliche)`); på grenen: `S47Atmos.cpp:490` (`SetWorldScale3D(R/5, R/5, H/5)`), `:492` (`SetFogPhaseG`), `:98` (`PocketSpecs`) |
| **East Wing-lab: haze vises svakt.** | Labvolumet har radius ca. 2,75–3 m og ligger midt i et rom på ca. 5 × 10 m. Fra døra og fra benken er det under 10 m unna. Den skalerte ellipsoiden bryter også regelen om lik skalering. g = 0,55 gjelder ikke i volumtåken. | [S47EastWing.cpp:508](../../../unreal/Signal47/Source/Signal47/Private/S47EastWing.cpp), `:654`, `:55` (`s47.eastwing.LabHaze`) |
| **Lommelyktstriper** (en risiko, ikke målt). | Volumtåken jitter og gjenbruker forrige bilde med vekt 0,9. Lys som beveger seg fort, etterlater et spor. | [S47Flashlight.cpp:40](../../../unreal/Signal47/Source/Signal47/Private/S47Flashlight.cpp) (`s47.flash.Scatter` 0,8); `r.VolumetricFog.HistoryWeight` 0,9 i `Engine/Source/Runtime/Renderer/Private/VolumetricFog.cpp:152` |
| **Bloom, vignett og korn i PPV gjør ingenting.** | `M_WebTone` er `BL_ReplacingTonemapper`. Bloom finnes bare i Bodycam, gjennom `PostProcessInput2`. | [S47Web.cpp:806–822](../../../unreal/Signal47/Source/Signal47/Private/S47Web.cpp); `Tools/webexport/import_web.py:1573`; [FILM_LOOKS](FILM_LOOKS.md) |

### Tykkelsen på dybdelagene

Formel: lag = log2(z·B + O) · S. S er `r.VolumetricFog.DepthDistributionScale` (32). Nærplanet er 10 cm + 9,5 cm. Tabellen viser tykkelsen på laget (m) i en gitt avstand.

| Rekkevidde | Lag (Z) | 5 m | 10 m | 20 m | 40 m | 80 m |
| --- | --- | --- | --- | --- | --- | --- |
| 140 m (SARO i dag) | 64 / 96 | 1,1 / 0,5 | 1,2 / 0,7 | 1,4 / 0,9 | 1,9 / 1,3 | 2,8 / 2,2 |
| 260 m (natthaze-Reach) | 64 / 96 | 2,0 / 0,9 | 2,1 / 1,0 | 2,3 / 1,2 | 2,7 / 1,7 | 3,6 / 2,5 |
| 1200 m (Caliche i dag) | 64 / 96 | 8,8 / 3,8 | 9,0 / 3,9 | 9,2 / 4,2 | 9,6 / 4,6 | 10,4 / 5,4 |
| 1200 m, S = 16 | 96 | 1,1 | 1,3 | 1,7 | 2,6 | 4,4 |

Til sammenligning brukte Assassin's Creed IV et rutenett på 160×90×64 med 50–128 m rekkevidde ([Wronski, SIGGRAPH 2014, notatene til lysbilde 45–46](https://www.advances.realtimerendering.com/s2014/wronski/bwronski_volumetric_fog_siggraph2014.pdf)). Epic advarer også mot at lang rekkevidde gir undersampling ([Epic: Volumetric Fog](https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-fog-in-unreal-engine)).

## Oppskriften lag for lag

### 1. Lys først

- **Bruk få kilder, og la hver ha en grunn.** Hvert sted får én hovedkilde som spilleren kan se: kalesjen, gatehodet, mastelampen eller lysrøret. Lyset skal danne lyspøler med mørke mellom. Dean Cundey brukte «China hats» som sendte lyskjeglen nedover og ga lyspøler og mørke i The Thing ([ASC: Flashback – The Thing](https://theasc.com/article/flashback-the-thing/)). Gjør det samme med armaturene våre.
- **Behold enhetene vi har.** Spot bruker candela, rektangellys bruker lumen og månen bruker lux. Ved 1000 cd blir det 1000 lux på 1 m ([Epic: Physical Lighting Units](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-physical-lighting-units-in-unreal-engine)). Månen er 0,055 × NightBase lux på SARO og opptil 0,24 lux i Caliche ([S47Lighting.cpp:825](../../../unreal/Signal47/Source/Signal47/Private/S47Lighting.cpp)). Det er innenfor ekte måneskinn, under 1 lux ([Unity HDRP: Physical Light Units](https://docs.unity3d.com/Packages/hdrp/manual/Physical-Light-Units.html)). Ikke regn om til fysisk eksponering. Juster forholdet mellom lampe og måne i stedet.
- **Kantlys fra månen før fyll.** Bruk måneretningen til å tegne takkant, parabol og karm mot himmelen. Løft Sky Light bare litt, slik at terskelen ikke forsvinner. Faucher viser rekkefølgen: måne, tåke, Sky Light, synlige kilder og til slutt kantlys. ([Faucher 8:18](https://www.youtube.com/watch?v=1LfiYtKDsac&t=498s), [17:03](https://www.youtube.com/watch?v=1LfiYtKDsac&t=1023s), [19:44](https://www.youtube.com/watch?v=1LfiYtKDsac&t=1184s). Tidspunktene er hentet fra Codex' oppskrift og ikke sett på nytt.)
- **Lighting Channels bare for ett heltobjekt.** Det finnes 3 kanaler. De gjelder bare direkte lys på opake flater og er laget mest for filmsekvenser. Eksempelet hos Epic kostet 0,42 → 0,53 ms. Bruk dem bare hvis parabolen eller UFO-en trenger et kantlys som ikke skal treffe bakken. Indirekte lys og tåke må sjekkes for seg, siden siden ikke omtaler dem. ([Epic: Lighting Channels](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-lighting-channels-in-unreal-engine))

### 2. Eksponering og tonekurve (M_WebTone)

- **Eksponeringen ligger fast og skal ligge fast.** PPV-en er Manual, uten fysisk kamera, og `AutoExposureBias = ExposureOffset + Look.ExposureEV` ([S47Web.cpp:810–812](../../../unreal/Signal47/Source/Signal47/Private/S47Web.cpp), [S47Lighting.cpp:786](../../../unreal/Signal47/Source/Signal47/Private/S47Lighting.cpp)). Med Manual gir ett trinn i EV dobbel eller halv lysstyrke ([Epic: Auto Exposure](https://dev.epicgames.com/documentation/en-us/unreal-engine/auto-exposure-in-unreal-engine)). Juster scenen med ±0,10 EV, slik Codex foreslår. Ikke slå på automatisk eksponering. Den ville endre stjernehimmelen hver gang en lampe kommer inn i bildet.
- **Local Exposure finnes ikke hos oss.** Den kjøres i Unreal sin tonemapper (`PostProcessTonemap.usf:413–422`), og den hoppes over når `M_WebTone` erstatter tonemapperen. Når et vindu er for lyst, er løsningen lys: mindre lumen i vinduet eller mer fyll inne. Velger vi en gang Unreal sin tonemapper, anbefaler Epic Highlight/Shadow Contrast 0,6–1 og Detail Strength 1 ([Epic: Auto Exposure](https://dev.epicgames.com/documentation/en-us/unreal-engine/auto-exposure-in-unreal-engine)).
- **Fargegradering og LUT må ligge i `film_tone.hlsl`.** Carpenter 35 mm gir allerede blå nøytrale skygger og varme praktiske lys ([FILM_LOOKS](FILM_LOOKS.md)). Bedøm lys og tåke først i Clean og deretter i Carpenter.
- **Kontroller at bias faktisk når bildet.** `film_tone.hlsl` leser `SceneTextureLookup(…, 14, …)` direkte og bruker ikke EyeAdaptation. Bias virker derfor bare gjennom pre-eksponeringen. Les av `actualExposureEV` i loggen og sammenlign to bilder med ±0,5 EV før du stoler på finjustering. (Dette er ikke kontrollert i spillet.)

### 3. Global tåke

- **La den globale tåken være som i dag.** Tettheten skrives hvert bilde i `UpdateNativeFog`: tetthet ([S47Lighting.cpp:679](../../../unreal/Signal47/Source/Signal47/Private/S47Lighting.cpp)), fase 0,35 (`:670`), start 70 m i Caliche (`:699`) og volumrekkevidde 140–1200 m (`:704`). Himmelen er godkjent med disse verdiene. Hver endring her må gjennom himmelkontrollen.
- **Ikke legg ny tetthet i det andre laget (`SecondFogData`).** Det laget er globalt og når himmelen. Runde 1–2 viste dette.
- **Gjør volumrekkevidden kortere i stedet for å legge til lag.** I Caliche bør volumtåken gå ca. 260–400 m. Lengre ut tar den analytiske høydetåken over. Epic sier at volumtåke og høydetåke ikke kan blandes nøyaktig ved grensen. Se derfor etter en søm ved grensen. ([Epic: Volumetric Fog](https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-fog-in-unreal-engine))
- **Rutenettet.** High er 8 px / 96 lag og Low er 16 px / 64 lag ([S47Lighting.cpp:489–491](../../../unreal/Signal47/Source/Signal47/Private/S47Lighting.cpp)). Ved 1440p gir det 320×180 og 160×90 celler i bredden og høyden. Det er dybden som er grov, ikke bredden. Prøv `r.VolumetricFog.DepthDistributionScale` 16 før du øker GridSizeZ. Det flytter lag inn mot kameraet uten å koste flere celler.

### 4. Lokal tåke og stråler med blokkere

- **Én lomme per sted, under lampen, med en blokker.** Codex' regel om én stråle per sted gjelder fortsatt. Velg steder der noe skjærer lyset: kalesjekanten, persienner, en karm eller en stolpe ([Toonen: blokkere 3:41](https://www.youtube.com/watch?v=Kjg6kCW2BtY&t=221s). Tidspunktet er fra Codex' oppskrift).
- **Lik skalering.** Bruk `SetWorldScale3D(FVector(R / 5))`, der enhetsvolumet har radius 5 m. Høyden styres med `HeightFogFalloff` og `HeightFogOffset`, ikke med Z-skalaen ([Epic: Local Fog Volumes](https://dev.epicgames.com/documentation/en-us/unreal-engine/local-fog-volumes-in-unreal-engine)).
- **Startavstand.** Sett `r.LocalFogVolume.GlobalStartDistance` til 150 cm i prøven, og ikke lavere enn 100 cm. Motoren klemmer den til minst 10 cm (`LocalFogVolumeRendering.cpp:154–156`). Variabelen gjelder alle lokale volum. Sett den derfor fra spillet, sammen med lommene, og ikke bare i konsollen.
- **Hold tettheten under taket.** Tetthet som legges inn i volumtåken, klemmes til `r.LocalFogVolume.MaxDensityIntoVolumetricFog` = 0,01 per cm, altså 1 per m. Det er for å unngå lekkasje i gjenbruken av forrige bilde. Startverdiene våre er godt under: 0,18 radial og 0,08 i høyden (`VolumetricFog.usf:272`).
- **Retningen styres globalt.** Vil du ha en sterkere stråle mot kilden, må den globale fasen endres. Det endrer også himmelen, så gjør det i en egen prøve. Ikke stol på lommens egen g.
- **Sett lommens toppunkt under lampen.** Lommene på grenen hadde topp = lampehøyde + 0,5 m. Himmelutsnittet var da innenfor 0,3 %. Behold det.
- **Off-nivået:** uten volumtåke tegnes lommene analytisk og uten lampelys ([Epic: Local Fog Volumes](https://dev.epicgames.com/documentation/en-us/unreal-engine/local-fog-volumes-in-unreal-engine)). Lommene skal være av på Off, slik grenen allerede gjør (`FogTier > 0`).

### 5. Spredning per lys

- **Bare strålelyset sprer.** Strålelyset får 0,4–0,8, og fyll- og bakgrunnslys får 0. Lys med skygge koster omtrent tre ganger så mye i volumtåken som lys uten skygge ([Epic: Volumetric Fog](https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-fog-in-unreal-engine)). Gi `Cast Volumetric Shadow` bare til strålelyset.
- **Sjekk antennefeltet.** Alle feltlampene har spredning 0,6 og volumetrisk skygge på ([S47Lighting.cpp:219–222](../../../unreal/Signal47/Source/Signal47/Private/S47Lighting.cpp)). Tell hvor mange som er tent innenfor rekkevidden, og mål kostnaden før det legges til flere.
- **Raske lys.** Epic sier at lommelykter og munningsflammer gir spor i volumtåken, og at spredning 0 fjerner sporet ([Epic: Volumetric Fog](https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-fog-in-unreal-engine)). Frostbite har samme problem: animert materiale etterlater spor ([Hillaire, SIGGRAPH 2015](https://www.ea.com/news/physically-based-unified-volumetric-rendering-in-frostbite)). Lommelykten står på 0,8 og frontlysene på 0,8 ([S47Truck.cpp:258](../../../unreal/Signal47/Source/Signal47/Private/S47Truck.cpp)). Lys som peker oppover eller fremover mot himmelen, gir mest løft av himmelen.
- **Lys med mer enn 1 i spredning** er egne effekter, som skurlyset, det store lyset og UFO-strålene. De beholder verdiene sine ([S47Atmos.cpp](../../../unreal/Signal47/Source/Signal47/Private/S47Atmos.cpp), `StepBeams`).

### 6. Etterbehandling

Alt som står her, må lages i `film_tone.hlsl` (`S47_ONLY=picture`). Se [FILM_LOOKS](FILM_LOOKS.md).

| Effekt | Passer til 1986-film | I spillet | Forslag |
| --- | --- | --- | --- |
| Filmkorn | Ja, fint korn som følger lysstyrken | Ok. Spillere slår det ofte av | Behold Carpenter-kornet (0,018). Gi det en egen glidebryter senere, slik Dead Space har en bryter for filmkorn ([EA: Dead Space, visning](https://www.ea.com/able/resources/dead-space/dead-space/pc/display-graphics)) |
| Vignett | Svak | Ok | Behold dagens svake vignett. Ikke mørkere hjørner der spor skal leses |
| Bloom/glød | Ja, glorie rundt praktiske lys | Ok i små mengder | Standard (Gaussian) bloom passer for de fleste spill. Convolution er for filmsekvenser og kraftig maskinvare ([Epic: Bloom](https://dev.epicgames.com/documentation/en-us/unreal-engine/bloom-in-unreal-engine)). Vi kan prøve å legge `PostProcessInput2` inn i Carpenter med lav styrke, slik Bodycam gjør |
| Kromatisk aberrasjon | Lite i Panavision-optikk | Mange får vondt av det | Ikke bruk i spillet. Hogwarts Legacy og 007 First Light lar spilleren slå CA av ([WB: Hogwarts Legacy](https://portkeygamessupport.wbgames.com/hc/en-us/articles/11893402078355)) |
| Dybdeskarphet | Ja, i film | Skjuler spor | Av i vanlig spill. Kan brukes i nærbilder av dokumenter og i fotokameraet. Cinematic DOF skalerer, og `r.DOF.Kernel.MaxBackgroundRadius` begrenser kostnaden ([Epic: Cinematic DOF](https://dev.epicgames.com/documentation/en-us/unreal-engine/cinematic-depth-of-field-in-unreal-engine)) |
| Anamorfisk | Cundey liker anamorfisk format ([ASC](https://theasc.com/article/flashback-the-thing/)) | Bredere bilde og ovale bokeh hjelper ikke spilleren | Bare en svak horisontal stripe på svært sterke kilder, som UFO-en og det store lyset, i hendelsen |
| Linserefleks | Sjelden | Bare i hendelser | Bare for UFO og plutselige lys. Ikke for vanlige lamper |
| Bevegelsesuskarphet | — | Av (0) | Behold av |

## Stjernehimmelen: slik sikrer vi den

Toms regel gjelder: «Ikke endre stjernehimmelen punktum». Det er bare lov at stjernene kommer gradvis frem i skumringen.

1. **Ingen ny global tetthet.** Ikke endre `FogDensity`, `SecondFogData`, `FogInscatteringColor`, `DirectionalInscattering*` eller `FogMaxOpacity` for å få frem haze. Alle disse når himmelkula på 30 km ([S47Web.cpp:791](../../../unreal/Signal47/Source/Signal47/Private/S47Web.cpp)).
2. **Ny tåke bare i lokale volum som slutter under lampen.** Lyset sprer bare der volumet har tetthet. Når ingen lomme når over lampen, får blikket opp mot stjernene ingen ny lys luft.
3. **En endret volumrekkevidde endrer også himmelen.** Volumtåken støtter ikke Fog Cutoff Distance. Lyset i volumtåken legges derfor over himmelpikslene. Går Caliche fra 1200 til 260 m, betyr det at strekningen 260–1200 m får analytisk tåke i stedet for volumtåke. Det må gjennom himmelkontrollen. Hvis himmelen endrer seg, juster `FogInscatteringColor` kun for strekningen bak volumtåken, eller behold 1200 m og bruk `DepthDistributionScale` i stedet.
4. **Ikke bruk `FogCutoffDistance` som snarvei.** Den ville ta bort den analytiske tåken som ligger på himmelen i dag, og da endres himmelen. Den kan bare brukes hvis himmelmaterialet først tar over tåkebildet vi har i dag.
5. **Kontroll med et utsnitt av bare himmelen.** Ta `sky-up`, `sky-horizon` og kontrollbildene i [S47AtmosViews.cpp](../../../unreal/Signal47/Source/Signal47/Private/S47AtmosViews.cpp) ved samme klokke, vær og månefase. Ta også ett bilde fra hvert prøvested med 40° mot himmelen. Bruk bare piksler over horisontlinjen og helst bare der dybden er over 25 km. Krav:
   - snittluminansen endres høyst ±1 %;
   - 95-persentilen endres høyst ±1 %;
   - antall stjerner er det samme (lokale toppunkter over en fast terskel), og ingen stjerne forsvinner.

   Grenen målte innenfor 0,3 %. ATMOS2 feilet med mer enn 2 %.

## Neste prøver, rangert etter verdi per time

Alle prøvene bruker samme klokke (02:15, eller 18:50 for skumring), samme vær, 2560×1440, High, og Clean før Carpenter. Hver prøve tar før- og etterbilde fra samme kamera og et kort klipp der spilleren går. Ytelse: `stat gpu` (radene VolumetricFog og LocalFogVolumes) og `ProfileGPU`, tre kjøringer, snitt og p95 etter oppvarming. Himmelkontrollen står over.

**1. East Wing-lab: startavstanden (ca. 1 time, bare CVars).**
`r.LocalFogVolume.GlobalStartDistance 150; s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.4` og deretter `0.8`; `s47.eastwing.TubeScatter 0`. Gjør A/B mot 1000. Bruk de tre kameraene fra Codex: fra tunet mot inngangen, fra terskelen mot benken og fra benken mot utgangen. Forventet resultat: haze vises i det hele tatt. Himmel: bare hvis et vindu viser himmel. Ytelse: under 0,2 ms ekstra.

**2. Caliche: tykkere dybdelag nær kameraet (ca. 1 time, bare CVars).**
`r.VolumetricFog.DepthDistributionScale 32` mot `16` på High (96), med `s47.nighthaze.Pockets 0`. Sammenlign gaten, Plaza-neonen og hodene, og se etter flimmer i det fjerne. Gjenta på Low (64). Himmel: full kontroll, `sky-up` og `sky-horizon` sør for byen. Ytelse: kostnaden skal være omtrent uendret.

**3. Caliche: kortere volumrekkevidde (ca. 2 timer, liten kodeendring).**
Lag en ny CVar, for eksempel `s47.fog.CalicheVolReach` i meter, som erstatter 120000 i [S47Lighting.cpp:704](../../../unreal/Signal47/Source/Signal47/Private/S47Lighting.cpp). Prøv 1200 (i dag), 400 og 260. Se etter en søm ved grensen, fra bilen og til fots. Himmel: obligatorisk (punkt 3 over). Ytelse: forventet uendret eller litt lavere.

**4. Bensinstasjonen: én lomme under kalesjen (ca. 2 timer, på grenen nighthaze3).**
Rett lik skalering (`FVector(FMath::Max(R, H) / 5)`) og bruk høydefallet til formen. Kjør `s47.nighthaze.Pockets 1; s47.nighthaze.PocketOnly gas; r.LocalFogVolume.GlobalStartDistance 150`. Start med PocketDensity 0,22, Thick 1 og PocketScatter 1,5. Kalesjekanten er blokkeren. Bilder: fra pumpeøya, fra veien og fra butikkdøra. Himmel: et skrått bilde mot himmelen over kalesjen. Ytelse: lommen alene, målt mot 0,1–0,6 ms på grenen.

**5. SARO-tunet: én mastelampe som stråle (ca. 2 timer).**
`PocketOnly yard`, med `S47Exterior_Yard02` som eneste strålelys: spredning 0,8 og volumetrisk skygge på. Mastefoten eller parabolen blokkerer. Bilder: fra serviceveien og fra døra. Himmel: punkt 5 er kritisk her, fordi SARO er stedet der himmelen ble løftet. Prøv også med lommelykten tent.

**6. Lommelyktstriper (ca. 1 time).**
Bruk SARO-tunet. Snu 180° på 0,5 s med `s47.flash.Scatter 0.8`, `0.4` og `0`. Hvis 0,4 fortsatt gir striper, prøv `r.VolumetricFog.HistoryMissSupersampleCount 8`. Den koster mer, så mål den. Bruk et klipp, ikke stillbilder. Himmel: et bilde med lykten rettet 20° over horisonten.

**7. Carpenter-glød rundt praktiske lys (3–4 timer, endring i M_WebTone).**
La `PostProcessInput2` gå inn i Carpenter med styrke 0,1–0,2, og sett en bloom-terskel. Krever `S47_ONLY=picture` og en ny PSO-kontroll. Steder: dinerneonen og bensinstasjonen. Himmel: stjernene må ikke få glorie. Sammenlign topp-50-stjernene.

**8. Kantlys fra månen på parabolen (ca. 2 timer, lav prioritet).**
Prøv bare hvis 1–5 er levert. Bruk en Lighting Channel og mål kostnaden.

## Ytelsesbudsjett per grafikknivå

Mål: RTX 3080, 1440p, 60 fps (16,7 ms). Caliche ligger i dag på ca. 10,5 ms i snitt, og kontrollrommet har p95 over 16,7 ms ([FILM_LOOKS](FILM_LOOKS.md)). Der må det spares like mye som det legges til. Referanser: Epic oppgir ca. 1 ms på PS4 High og ca. 3 ms på GTX 970 Epic ([Epic: Volumetric Fog](https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-fog-in-unreal-engine)). AC IV brukte ca. 1,1 ms totalt ([Wronski 2014](https://www.advances.realtimerendering.com/s2014/wronski/bwronski_volumetric_fog_siggraph2014.pdf)).

| Nivå | Rutenett | Volumtåke totalt | Lys med volumskygge innenfor rekkevidden | Lokale volum på skjermen | Rekkevidde |
| --- | --- | --- | --- | --- | --- |
| Off | — | 0 ms | 0 | ingen lommer (av) | — |
| Low / Standard | 16 px / 64 lag | ≤ 1,0 ms | ≤ 3 | ≤ 2 | ≤ 260 m, eller S = 16 ved 1200 m |
| High | 8 px / 96 lag | ≤ 2,0 ms | ≤ 6 | ≤ 4 | ≤ 400 m, eller S = 16 ved 1200 m |

Lokale volum sorteres i ruter på 128 px, og kostnaden følger hvor mye av skjermen de dekker ([Epic: Local Fog Volumes](https://dev.epicgames.com/documentation/en-us/unreal-engine/local-fog-volumes-in-unreal-engine)). Carpenter koster +0,4–0,5 ms i dag. Ny glød (prøve 7) får høyst +0,3 ms.

## Resultat av prøvene 19. november (runde 4)

Prøve 1–4 er kjørt. Grenen er `claude/fog4-20261119`. Bildene ligger i `~/scratch-bm/fog4-pairs/`. Ingen standardverdi er endret.

| Prøve | Resultat | Himmel | Avgjørelse |
| --- | --- | --- | --- |
| 1. Startavstand 150 i laben | En svak slør (−0,7 %) og ingen stråle. Samme resultat ved spredning 0,4 og 0,8. | Innenfor støyen | Av. Årsaken er rettet (`s47.eastwing.LabStart`), men tettheten i laben er for lav til at noe synes. Neste prøve er høyere tetthet i laben sammen med startavstand 150. |
| 2. DepthDistributionScale 16 | Gloriene ser like ut, og flimmeret er det samme. | +1,15 % (High) og +1,34 % (Low) i horisontutsnittet | Forkastet |
| 3. Rekkevidde 400 og 260 m i Caliche | Ingen synlig søm til fots. Ikke prøvd fra bilen. | +1,08 % (400 m) og +1,34 % (260 m) | Forkastet |
| 4. Én lomme under kalesjen | Myk, lys luft under kalesjen | Fra gaten: +0,36 %. Himmelen forbi kalesjekanten sett fra undersiden: +4,8 % | Av |

**Rettelse 19. november kveld:** målingen i prøve 1 var feil (himmeltest brukt inne i laben), og stjernetellingen feiler av seg selv. Labresultatet står derfor ikke. Se [forsøksloggen](FILMLOOK_FORSOKSLOGG.md).

Lærdom: alt som endrer volumtåken der blikket når himmelen, løfter himmelen mer enn 1 %. Lokal tåke må derfor holdes inne i rom eller under tak, der himmelen ikke er i bildet bak den. Støyen i himmelmålingen er ±0,1 % i Caliche og opptil ±1 % på SARO-tunet. Antall stjerner varierer ±1–2 % bare fordi stjernene blinker.

## Kilder

- Epic: [Volumetric Fog](https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-fog-in-unreal-engine) · [Local Fog Volumes](https://dev.epicgames.com/documentation/en-us/unreal-engine/local-fog-volumes-in-unreal-engine) · [Auto Exposure / Local Exposure](https://dev.epicgames.com/documentation/en-us/unreal-engine/auto-exposure-in-unreal-engine) · [Physical Lighting Units](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-physical-lighting-units-in-unreal-engine) · [Bloom](https://dev.epicgames.com/documentation/en-us/unreal-engine/bloom-in-unreal-engine) · [Lighting Channels](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-lighting-channels-in-unreal-engine) · [Cinematic DOF](https://dev.epicgames.com/documentation/en-us/unreal-engine/cinematic-depth-of-field-in-unreal-engine)
- Lokal UE 5.8.4-kilde: `Shaders/Private/VolumetricFog.usf` (193, 212, 262–275, 554), `Source/Runtime/Renderer/Private/LocalFogVolumeRendering.cpp` (26–76, 154–161), `Source/Runtime/Renderer/Private/VolumetricFog.cpp` (110–170, 1364–1369), `Source/Runtime/RenderCore/Public/RenderUtils.h:721`, `Source/Runtime/Renderer/Private/PostProcess/PostProcessing.cpp:1083`, `Shaders/Private/PostProcessTonemap.usf`, `Source/Runtime/Engine/Classes/Components/ExponentialHeightFogComponent.h:118–185`
- B. Wronski, [Volumetric Fog, SIGGRAPH 2014](https://www.advances.realtimerendering.com/s2014/wronski/bwronski_volumetric_fog_siggraph2014.pdf) (rutenettet 160×90×64/128, 50–128 m, ca. 1,1 ms)
- S. Hillaire, [Physically Based and Unified Volumetric Rendering in Frostbite, SIGGRAPH 2015](https://www.ea.com/news/physically-based-unified-volumetric-rendering-in-frostbite) (jitter, gjenbruk av forrige bilde, spor)
- Remedy, [How Northlight makes Alan Wake 2 shine](https://remedygames.com/article/how-northlight-makes-alan-wake-2-shine) og [REAC 2024](https://enginearchitecture.org/downloads/REAC_2024_Remedy.pdf) (volumetrisk raymarching bare for utvalgte lys. Fra et søkesammendrag, ikke lest i sin helhet)
- ASC, [Flashback: The Thing](https://theasc.com/article/flashback-the-thing/) (anamorfisk format, blå natt, lyspøler fra «China hats»)
- Faucher, [natt ute](https://www.youtube.com/watch?v=1LfiYtKDsac) · Toonen, [Fog & God Rays](https://www.youtube.com/watch?v=Kjg6kCW2BtY) · Averkin, [Cinematic Lighting](https://www.youtube.com/watch?v=nIZpZyCrmMc) · Yasser, [Hidden Fog Techniques](https://www.youtube.com/watch?v=ey7r9WJksTI). Tidspunktene er fra [Codex' oppskrift](../../Design/World/CinematicFog/OPPSKRIFT.md)
- Valg for spillerne: [EA Dead Space](https://www.ea.com/able/resources/dead-space/dead-space/pc/display-graphics) · [WB Hogwarts Legacy](https://portkeygamessupport.wbgames.com/hc/en-us/articles/11893402078355)
- Unity HDRP, [Physical Light Units](https://docs.unity3d.com/Packages/hdrp/manual/Physical-Light-Units.html) (måneskinn under 1 lux)

## Ikke kontrollert

- Silent Hill 2-remaken, Hellblade 2, Returnal og Stalker 2: jeg fant ingen offentlig teknisk gjennomgang av tåken med tall. Det finnes bare omtaler («Lumen», «UE 5.1»). Ingen påstander her bygger på disse spillene.
- Alan Wake 2: bare et søkesammendrag av Remedys artikkel og REAC-lysbildene. Jeg har ikke lest dem i sin helhet.
- Wronskis 1,1 ms: notatet oppgir ikke plattform i teksten jeg hentet ut.
- At bias når `M_WebTone` gjennom pre-eksponering, er utledet fra koden og ikke målt.
- At volumtåken legger seg over himmelpikslene, er utledet fra Epics merknad om Fog Cutoff Distance og målingene fra ATMOS2. Jeg har ikke lest shaderen for sammensetningen.
- Tidspunktene i videoene er ikke sett på nytt.
