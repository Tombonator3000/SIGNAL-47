# Ett scenario per vesen (Freeform)

**Status:** Under arbeid. A, B og E er bygget i d161. C, F og H er bygget i d162, sammen med den utsatte natta og statiske glimt av de fem Tripo-figurene. De øvrige scenariene og egne scenarioer for J–N er fortsatt planlagt. **Gjelder:** Freeform i Unreal. **Sist kontrollert:** 22. november 2026. Se [leveringsstatus](../../Active/STATUS.md) for prøveomfang.

Tom skrev 21. november kl. 04:35: «Vi har nå et scenario påvirket farm som er utviklet, vi må lage et scenario for hver av alien-typene (lag liste av hver type), forslag til steder å plassere etc.»

Dokumentet har disse delene:

0. Toms kanoniske typeliste og hvordan kode-ID-er og arbeidsnavn henger sammen med den.
1. Gårdsscenariet beskrevet som en mal.
2. En liste over alle vesener og fenomener som finnes i kode, modeller og dokumenter.
3. Scenarioene A–I, med stigende fare over måneden.
4. Scenarioene J–N for de fem Tripo-figurene (etter måned 1, og etter Toms beslutning 22. november også i uke 2–4).
5. Samletabell og eskalering.
6. De som bør bygges først, og åpne spørsmål.

Reglene i [DECISIONS](../../Active/DECISIONS.md) gjelder for alle scenarioene:

- Ingen fare natt 1–4.
- Ingen bortføring før natt 5. All bortføring går gjennom samme port (`FS47Taken::Gate`).
- Høyst ett farlig møte per natt. Fra natt 22 er to tillatt.
- Nærkontakt er sjelden før kl. 22.
- Den høye kommer først fra kl. 03.
- Spillet sier aldri hva noe er. Navn, opprinnelse og hensikt nevnes ikke, og ordene på forbudslista brukes ikke.

Kilder:

- [Game bible](../GAME_BIBLE.md#gården-lysene-bak-beitet)
- [Feltbevis per vesen](EVIDENCE_SPECIES_20261113.md)
- [Alienprofiler](../World/AlienAI/ALIENPROFILER.md)
- [Alien-AI-analyse](../World/AlienAI/ANALYSE.md)
- [Hendelser i Freeform](../Director/HENDELSER.md)
- [Nærkontaktgrader](../Director/NAERKONTAKT-GRADER.md)
- [Alderete-oppdraget](../World/FreeformForsteNatt/OPPDRAG_ALDERETE.md)
- [Stedsscenarier i Caliche](../World/FreeformUfoHendelser/STEDSSCENARIOER.md)

Alienprofilene og analysen ligger foreløpig utenfor Git som Codex' arbeid.

Kodestier under er relative til `unreal/Signal47/Source/Signal47/`.

## 0. Kanonisk typeliste (Tom, 21. november)

Denne tabellen er fasit for navn. Resten av dokumentet bruker disse navnene. Kode-ID-er står i parentes der de nevnes. Navnene er interne og vises aldri i spillet.

| Navn | Type og kjennetegn | Referanse |
| --- | --- | --- |
| Roswell Grey / De små | Liten, spinkel grey med stort hode og mørke øyne. | Feltskisse |
| Pale One | Blek humanoid med hul overkropp, store mørke øyne og lange lemmer. | Modellreferanse |
| Tall One / Den høye | Svært høy og tynn, oppreist humanoid med lange armer og bein. | Modellreferanse |
| Crawler | Lav, blek skapning som beveger seg på alle fire. | Modell i Tripo |
| Nordic / Sølvmannen | Menneskelignende, blek mann med lyst hår og urovekkende stillhet. | Feltskisse |
| Cosmic / Den som lyser | Tynn, blågrønn lysfigur med et stjernelignende indre. | Feltskisse |
| Shadow Man / Skyggemannen | Mørk, menneskeformet silhuett uten tydelig ansikt. | Feltskisse |
| Pascagoula | Kompakt humanoid med kraftig rynket hud og store gripeklør (beretningen fra 1973). | Designark |
| Quarouble | Kort, bred figur i mørk drakt med stor hjelm og mørkt visir (1954). | Designark |
| Kelly–Hopkinsville | Liten skapning med store spisse ører, lange armer og klofingre (1955). | Designark |
| Flatwoods | Høy, svevende figur med rustrødt ansikt, bladformet krage og vid grønn underkropp (1952). | Designark |
| Petare | Lav, bustete skapning med flatt ansikt, kraftige underarmer og brede føtter (1954). | Designark |

De fem siste har nedlastede Tripo-GLB-er i [Tripo-mappa](../World/AlienEncounterConcepts/Tripo/). De klargjøres nå for Unreal som statiske glimtrekvisitter. Rigg kommer senere.

**Hvordan arbeidsnavn og kode henger sammen med listen:**

- I løpende tekst brukes de norske kortformene De små, Den høye, Sølvmannen, Den som lyser og Skyggemannen. De betyr det samme som navnet i listen.
- **Crawler** er den lave, bleke skapningen på alle fire. Den har modellen `SM_Tripo_crawler` og kjent bruk som veiform (`crawler`, `glimpse_crawler`).
- **Den lave (krabbekroppen)** er i koden PaleOne-skjelettet foldet til firbeint (`ApplyCrab`, AlienAI `Crab`). Den har ingen egen modell. Det er altså *Pale One i krabbeform*, ikke en tolvte type. Om den skal regnes som Crawler eller som Pale One er **ikke avklart** (spørsmål 8). Frem til det brukes «Den lave (krabbekroppen)» i dette dokumentet, og begge ligger i mappa Low.
- **Skyggen** (`shade`, `glimpse_shadow`) er glimtformen til **Shadow Man / Skyggemannen**, med samme stand-in-modell. Tom har bare én type i listen. Om de to skal slås sammen helt, står under spørsmål 9.
- **Lys og farkoster** (kulene, `close_pass`) er et fenomen, ikke en type i listen. Scenario A beholdes som fenomen.

## 1. Malen: den påvirkede gården

Gårdsscenariet er ikke én klasse. Det er fire lag som deler regissørens ene hendelsesplass.

| Lag | Kode | Rolle |
| --- | --- | --- |
| Oppdraget «Signalet ved Alderete» | [S47MissionAlderete.cpp](../../../unreal/Signal47/Source/Signal47/Private/S47MissionAlderete.cpp), rammeverket `FS47MissionDef/State/Scene/Facts` i `S47Mission.h` | Planlagt første natt. Fører spilleren fra peiling til rapport. |
| Uro på gården | [S47FarmScares.cpp](../../../unreal/Signal47/Source/Signal47/Private/S47FarmScares.cpp) | Uten kontakt. Hver scene kommer én gang per besøk, med varsel først (`FS47Omen`). |
| Farlig stedsbesøk | [S47FarmSite.cpp](../../../unreal/Signal47/Source/Signal47/Private/S47FarmSite.cpp), `FS47FieldChase`, `FS47RoswellGroup` | Lys over gården gir merker. Merkene kan gi besøk, besøket kan gi jakt, og jakten kan ende i bortføring. |
| Ukesaken med skurdøra | `FS47WeekCase`, [S47FarmShedDoor.cpp](../../../unreal/Signal47/Source/Signal47/Private/S47FarmShedDoor.cpp) | Natt 4–5 etter kl. 02. Fem utganger: la det være, kjør, gjem deg og kjør, gå til fots, bli tatt. |

### Gangen i scenariet, og det hvert nytt scenario trenger

1. **Varsel fra avstand.**
   - SARO LOG og Dale på walkie (`DaleOpens`).
   - En peiling på mottakeren mot et sted. Den første går til Baca-vindmølla, den neste til gården.
   - Lys over gården sett fra SARO (`farm_lights`, ca. 45 % per natt, med radiotips).
   - *Hvert scenario trenger:* en lyd- eller lyssignatur som kan oppfattes fra SARO eller fra veien, og en peiling eller et tips som peker på stedet.
2. **Spor før møtet.**
   - Tidsnotatet på kjøkkenet og stolen ved vinduet.
   - Ni nedtrykte merker i en ring på ca. 30 fot (`farm_trace`).
   - Lukt før kl. 24, svidd gress kl. 24–02 og noe dødt etter kl. 02.
   - Kuene slutter å raute, og én ku stirrer (`FS47FarmNight`).
   - *Hvert scenario trenger:* ett fysisk spor og én dyre- eller maskinvirkning som er særegen for vesenet.
3. **Møtet.**
   - Først advarer dyrene (`WarnAnimals`).
   - Så kommer besøket i fire trinn: varsel, sniking, jakt, slutt.
   - Hvem som kommer, avgjøres i `PickWho`. På gården er det den lave (krabbekroppen) i 30 %, den høye i 20 % fra kl. 03, ellers de små.
   - Lysserien ved låven kommer som tre blink tre ganger etter 2,5 s forvarsel.
   - *Hvert scenario trenger:* et lesbart forvarsel, en reell vei ut og én oppførsel som skiller vesenet fra de andre.
4. **Spillerens valg.**
   - Foto. `TagPhoto` sier hvorfor et bilde ikke ble brukbart.
   - Lykta. De små går forbi hvis spilleren står stille med lykta av (`rule-still-held`). Den høye fryser i lyset (`rule-tall-froze`). Den lave kan bryte regelen (`rule-pale-broken`).
   - Under tak er besøket over (`RoofEnds`). Bilen avbryter scenen.
   - En bil som står på tomgang lokker vesenet til seg (`FS47IdleLure`), og oppmerksomheten øker med 3–6.
   - Gå derfra.
   - *Hvert scenario trenger:* minst tre valg som gir ulike følger: dokumentere, trekke seg unna og eskalere.
5. **Følger.**
   - Funn: `alderete-*`, `farm_trace`, `_prints`, `_visit` og `rule-*`.
   - Dossiermerker etter bevistype (SHAPE, TAPE, GROUND, LAMP, GEIGER, ANIMALS).
   - Rapporten betaler $25 med brukbart foto. Ellers blir den foreløpig og går til `retry`.
   - Tapt tid etter hvem som tok spilleren: de små 35–70 min, den lave 120–240 min, den høye 300–420 min.
   - Etterspill: en ku er borte, og det står en linje i notatboka som spilleren ikke skrev (`FS47Aftermath`).
   - *Hvert scenario trenger:* nye funn i de bevisboksene vesenet faktisk har (se matrisen i [feltbeviset](EVIDENCE_SPECIES_20261113.md#matrise-hvert-vesen--seks-bevistyper)) og en følge neste dag.
6. **Morgenen.**
   - Dagslyssiden på stedet (`PrintsText`, `MarksBy`).
   - Geigeren over merkene.
   - Ny peiling eller nytt oppdrag. Alderete leder videre til Esperanza-gruva og så Saucer Rock.
   - *Hvert scenario trenger:* et dagslysspor som gir mening også for den som kom for sent.

**Systemer et nytt scenario kan bruke uten endring:**

- **Oppdrag og regi:** `FS47Missions`, `FS47Places` og `FS47EventPlaces`, `S47NightTiers`, `FS47CloseEncounter`.
- **Varsel og dyr:** `FS47Omen`, `FS47FieldRadio`, `FS47AnimalWarn`, `S47Herd`.
- **Lys:** `S47StrangeLook` og `FS47StrangeLights`.
- **Vesener, jakt og bortføring:** `FS47FieldChase`, `FS47RoswellGroup/Brain`, `FS47PaleBody`, `FS47Taken`, `FS47Attention`, `FS47VisitAttention`, `FS47RuleBreak`, `FS47IdleLure`.
- **Spor og bevis:** `S47Dossier`, `S47Cast`/`S47HoofPrints`, viltkameraet.
- **Etterspill og vurdering:** `FS47Aftermath`, `FS47Predecessor` (Ward).

**To ting funnet i kilden:**

- `S47AlienKinds::LeanVisit` har ingen kaller. Det er usikkert om nattens vesen faktisk påvirker hvem som kommer på stedsbesøk.
- `S47Abduction.cpp` (Story) er ikke koblet til gården.

## 2. Alle vesener og fenomener

Arbeidsnavnene vises aldri i spillet. «Mappe» er dossierets slag (`S47Dossier::EKind`).

| # | Vesen (arbeidsnavn) | ID-er i koden | Utseende | Oppførsel i koden | Modell og klipp | Mappe og trekk | Finnes i dag |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | **Roswell Grey / De små** | `roswell`, AlienAI `Small`, besøkskode 0, `ES47Taker::Roswell`, scenen `glimpse` | 1,2 m, grå, stort hode, bare føtter, ofte flere | `FS47RoswellBrain`: Stand, Curious, Hunt. Jakter etter 38 s på stedet. Titter i vinduer og rundt hjørner (`S47Glimpses`). | `SK_Tripo_Roswell2` med `A_Roswell2_{afraid, climb, fall, jump_down, listen, run, sneak, walk}` | Small. Bånd: tonestiger som ender i et spørsmål. Bakke: små bare spor, steiner snudd. Geiger ×0,55. Hundene bjeffer og tier. Lykt: står spilleren stille, ser de forbi ham. | Freeform: gården, `AlienInPlay`, `observer`, `service_presence`, `feeder_presence`, `array_presence`, øynene i vinduet (`eyes_window`). Også INVASION og F10. |
| 2 | **Den lave (krabbekroppen)** = Pale One i krabbeform, ikke avklart mot Crawler (del 0). «Pale» i besøkskoden | AlienAI `Crab`, besøkskode 1, `ES47Taker::Crab` | Lav, foldet, blek, rask | Korte spurter i sikksakk og flanking. Bryr seg ikke om lykta. Fra natt 4 etter kl. 02 kan den bryte stillhetsregelen. | PaleOne-skjelettet foldet i kode (`ApplyCrab`), ingen egne klipp. Lyder: `crab_{notice, attack, hit, death}` | Low. Bånd: dobbelt hjerteslag, raspende pust. Bakke: spor i firer. Geiger: bare bakgrunn. Coyoten stirrer og løper. | Freeform: stedsbesøk (12–45 % etter sted), `AlienInPlay`. INVASION fra bølge 3. |
| 3 | **Pale One** (oppreist) | AlienAI `Pale` | Tynn, blek, store mørke øyne | Flanker, stopper i raseri (Angry), stormer fram. Det finnes også en egen Story-jeger (`S47PaleBody`). | `SK_Tripo_PaleOne` med `A_PaleOne_{angry, climb, frustrated, idle, jump_down, walk}` | Low (samme mappe som den lave) | Ikke i Freeform. Bare INVASION og Story (SC04, SC08, SC11). |
| 4 | **Tall One / Den høye** | `tall`, besøkskode 2, `tall_one`, `glimpse_tall`, gruppen `tallfigure` | Svært høy og tynn, langt steg, sitter av og til | Ligger i bakhold og venter. Fryser i den første lyskjeglen og sier «shh» innen 12 m. Kommer bare fra kl. 03. | `SK_Tripo_TallOne` med 14 klipp (blant dem `freeze`, `shh`, `observe`, `sit`, `sneak`). Statisk `SM_Tripo_tall_one`. | Tall. Bånd: dype pulser, to toner som gnisser, metall som knirker. Bakke: lange smale spor. Geiger ×1,6. Fuglene letter. | Freeform: stedsbesøk fra kl. 03, `AlienInPlay`, `road_glimpse`, `roadtracks_tall`. Også Story SC03 og INVASION. |
| 5 | **Crawler** (veiformen) | `crawler`, `glimpse_crawler` | Blek, på alle fire | Fast forløp: krysser veien foran bilen og løper. Har ingen AI-profil. | `SM_Tripo_crawler` (statisk) | Low (Tom 13. nov: samme mappe som den lave) | Freeform: `road_glimpse` og `roadtracks_low`. Også Story SC03. |
| 6 | **Nordic / Sølvmannen** | `nordic`, `glimpse_nordic` | 1,96 m, blek mann, lyst hår, menneskeøyne, «for stille» | Kommer aldri nær av seg selv. Ved `figure_near` er han borte når han blir sett, og nærmere neste gang. I INVASION sirkler tre og tre. | `SM_Tripo_Nordic`. Rigget `SK_Tripo_Nordic` med `A_Nordic_{afraid, greet, idle, look_around, relax, run, walk}` ligger på disk, men er ikke tatt i bruk. | Silver. Mottakerens bånd: rene akkorder som går ut av stemning. Mappa stopper på MARKS. | Freeform: `horizon_figure`, `figure_near`, `road_glimpse`. INVASION fra bølge 2. |
| 7 | **Cosmic / Den som lyser** | `cosmic`, `glimpse_cosmic` | 2,3 m, tynn, blågrønn, «stjerner inni» | Blinker vekk når den blir stirret på, går saktere i lys, går i oppløsning til lys (`AddCosmicGlow`). | `SM_Tripo_Cosmic`, `SK_Tripo_Cosmic` med `A_Cosmic_{climb, idle, jump_down, look_around, run, walk}` | Shining. Mottakerens bånd: pip i grupper som teller, så et svar. Synes i eget lys. Mappa stopper på MARKS. | Freeform: som sølvmannen, men sjeldnere (vekt 0,08). INVASION fra bølge 3. |
| 8 | **Shadow Man / Skyggemannen**, glimtformen «skyggen» (`shade`) | `shade`, `glimpse_shadow`, gruppen `shadow` | Nesten svart, står stille langt ute | Fast forløp. Ses bare mer enn 25° ut fra blikket og over 40 m unna. | `SM_Tripo_shadow_man` farget nesten svart | Ingen mappe. Står uløst under SHADOWS (Tom 13. nov). | Freeform: `horizon_figure`, `figure_near`, `beam_figure`. |
| 9 | **Shadow Man / Skyggemannen**, designformen | – | Mager, kullsvart hud, dype øyne. V2 har et for bredt smil. | Bare design: fryser mens han blir observert, også i periferien, i søkeren og ved zoom. Flytter seg bare usett. | [ShadowMan](../World/ShadowMan/README.md): to GLB-er fra Tripo H3.1 med ca. 1,9 M trekanter. Må retopologiseres og er uprøvd i Unreal. | Ingen mappe (som skyggen) | Bare konsept. I spillet finnes bare skyggen, som bruker modellen som stand-in. |
| 10 | **Lys og farkoster** | `dusk_orb`, `farm_lights`, `town_lights`, `response_lights`, `sky_formation`, `sky_high`, `close_pass`, `flyover`, `highway_ufo`, `landing`, `car_light`, `car_dies`, `big_night` | Lyskuler, lysklynger, høye formasjoner, skålformet farkost, landingslys | Kulene flykter når spilleren kommer nær (summingen øker). Motorveis-UFO-en følger bilen eller kommer med sheriffbil. `car_dies` gir Levelland-virkning på bilen. | `NS_S47_Orb`, `SM_TripoFleet_Saucer`. `SM_TripoFleet_Triangle` finnes bare i F10. | Ingen egen mappe. Gir CE-1 og CE-2 i feltrapporten. | Freeform, store deler av natta |
| 11 | **Pascagoula** (1973) | Ingen | Kompakt, rynket hud, store gripeklør | Bare profilforslag i [alienprofilene](../World/AlienAI/ALIENPROFILER.md#fem-profiler-for-tripo3d-figurene). Scenario K. | `S47_Pascagoula_H31.glb` (Tripo H3.1). Statisk glimtrekvisitt først, rigg senere. | Ikke bestemt | Bare konsept |
| 12 | **Quarouble** (1954) | Ingen | Kort, bred, mørk drakt, stor hjelm, mørkt visir | Scenario J | `S47_Quarouble_H31.glb`. Som over. | Ikke bestemt | Bare konsept |
| 13 | **Kelly–Hopkinsville** (1955) | Ingen | Liten, store spisse ører, lange armer, klofingre | Scenario L | `S47_Kelly_Hopkinsville_H31.glb`. Som over. | Ikke bestemt | Bare konsept |
| 14 | **Flatwoods** (1952) | Ingen | Høy, svevende, rustrødt ansikt, bladkrage, grønn underkropp | Scenario M | `S47_Flatwoods_H31.glb`. Som over. | Ikke bestemt | Bare konsept |
| 15 | **Petare** (1954) | Ingen | Lav, bustete, flatt ansikt, kraftige underarmer, brede føtter | Scenario N | `S47_Petare_H31.glb`. Som over. | Ikke bestemt | Bare konsept |
| – | Zet, Bigfoot, Singer | `humor` | Humorfigurer | Humorhendelser | `SM_Tripo_Zet`, `SM_Tripo_Bigfoot`, `SM_Tripo_Singer` | Ingen | Holdes utenfor skrekken, som før |

Det er fem mapper i spillet: de små, den lave (som rommer den bleke og den krypende), den høye, sølvmannen og den som lyser. Shadow Man / Skyggemannen (både skyggen og designformen) får aldri en mappe. Scenarioene følger mappene. Pale One, Crawler, lysene og Skyggemannen får egne scenarier fordi de bruker andre steder og andre mekanismer. De fem Tripo-figurene får egne scenarier i del 4 (J–N).

## 3. Scenarier, uke for uke

Faren skal stige gjennom måneden:

- **Uke 1:** lys og glimt, aldri kontakt.
- **Uke 2:** første nærkontakt med Roswell Grey / De små og Den lave (krabbekroppen). Fra 22. november også M (Flatwoods, ufarlig utenom kvalmen og fargetapet) og J (Quarouble, lammelsen er nattens farlige møte, aldri bortføring).
- **Uke 3:** Tall One / Den høye, Pale One inne i et bygg og svar fra Cosmic / Den som lyser. Fra 22. november også K (Pascagoula), aldri på nettene til vannkaret (F) når F står ved karet.
- **Uke 4:** Shadow Man / Skyggemannen, og to farlige møter per natt. Fra 22. november også L (Kelly–Hopkinsville) og N (Petare).
- **Etter måned 1 (natt 31 og utover):** de fem Tripo-figurene (del 4), på sine egne netter som før.

**Toms beslutning 22. november:** Tom spurte «Er det greit å flette inn Romvesenscenariene J–N tidligere? Fra uke to feks». J–N veves derfor inn i uke 2–4 bak bryteren `s47.scen.EarlyJN` (standard 1). Med 0 gjelder nøyaktig de gamle vinduene, natt 31 og utover. Reglene for de tidlige ukene:

- Hvert scenario får to eller tre av ukas netter. Frøet stokker dem innenfor uka, slik det gjør for A–I.
- To av J–N kommer aldri samme natt.
- J–N kommer aldri på en natt da et av A–I er på samme sted eller nærmere enn 350 m. Karet (`tank`) og tråget (`trough`) regnes som samme vann. A–I regnes etter sine egne trekninger: nettene deres, de åpne oppdragsvinduene og stedet frøet gir.
- Ingen av J–N tar spilleren før natt 22, uansett hva `FS47Taken::Gate` sier.
- Faren holder seg innenfor ukas regler: ett farlig møte per natt før natt 22, nærkontakt sjelden før kl. 22, ingenting i uke 1.
- Etter natt 30 går de videre som før.
- Regelen ligger i [S47EarlyJN.cpp](../../../unreal/Signal47/Source/Signal47/Private/S47EarlyJN.cpp).

Hvert scenario er bygget etter mønsteret i malen: varsel, spor, møte, valg, følger og morgen. Størrelse er S (data, tekst og eksisterende systemer), M (ny scenelogikk eller lyd og lys) eller L (ny modell, ny AI-regel eller nytt bygg).

### A. Kulene over antennene (lys og farkoster)

- **Vesen:** lyskulene (`dusk_orb`), med en farkost (`close_pass`) som avslutning. Et fenomen, ikke en type i Toms liste.
- **Status:** bygget i d161 (`s47.scen.ArrayOrbs`).
- **Signatur:**
  - Summing som stiger nær kulene (`S47OrbBuzz`).
  - Mottakeren får korte drop-outs på S-02 og S-03.
  - Lampene i serviceskapet blinker i takt.
- **Varsel:** kulene sees i skumringen ved S-02 og S-03 fra kontrollrommet. Etter tre kvelder er det fire kuler. Earl på 1420 nevner «lights over the dishes».
- **Steder:**
  - `array` (S-02 og S-03)
  - `saro_yard`
  - `land:flat_north` (flaten nord for stasjonen)
- **Tid:** natt 2–7, kl. 18:30–23:15. Ingen fare, så reglene for natt 1–4 holder. `close_pass` kan komme fra natt 5 etter kl. 22.
- **Valg og følger:**
  - *Gå ut og fotografere med antenna i bildet.* Gir CE-1 og et feltfoto.
  - *Gå helt inn til kula.* Den flykter, og summingen slutter brått. Funnet er at kulene holder avstand.
  - *Ta opp med feltbåndet ved skapet.* Drop-out-mønsteret står i loggen og gir peiling mot neste sted, Alderete eller vindmølla.
  - *Bli inne.* Morgenloggen viser hullene i målingene.
- **Bevis:** ingen mappe. Gir CE-1 og et dagslysspor: svidde isolatorer på S-03 og et grønt skjær på bolten.
- **Gjenbruk:** `S47DuskOrb`, `S47OrbBuzz`, `close_pass`, `S47ArrayWear`, mottakerloggen. **Nytt:** drop-out koblet til kula og dagslysmerket. **Størrelse:** S.
- **Risiko:** kan bli bakgrunnsstøy. Derfor må tredje kveld ha en tydelig endring, for eksempel at én kule står over bilen.

### B. Veikanten ved ferista (Crawler)

- **Vesen:** Crawler, veiformen. Står i dossieret under Low sammen med den lave (krabbekroppen).
- **Status:** bygget i d161 (`s47.scen.CattleGuard`).
- **Signatur:**
  - Bilradioen skifter til et dobbelt hjerteslag i susen.
  - Frontlysene dempes et halvt sekund.
  - Kuene langs gjerdet står vendt mot veien.
- **Varsel:**
  - Fra natt 3: en innringer på 1420 om «something on the cattle guard».
  - Ved ferista ligger et dyr død i veikanten (`place_cow`-stilen).
  - Coyoter løper over veien den andre veien.
- **Steder:**
  - `road:cattle_guard` (ferista på riksveien)
  - `road:turnoff` (avkjøringen til fylkesveien)
  - `road:pullout_south` (avkjøringslomma sør for Caliche)
- **Tid:** natt 3–7, kl. 24–02 (glimt). Krysser 60–120 m foran bilen og kommer aldri nær.
- **Valg og følger:**
  - *Stopp og gå ut med lykta.* Spor i firer på veiskulderen og en tynn stripe gjennom gjerdet. Gir funnet GROUND til den lave.
  - *Kjør videre.* Neste dag står sporene der fortsatt (`roadtracks_low`).
  - *La bilen stå på tomgang.* Hjerteslaget i radioen blir sterkere. Fra natt 5 kan dette gå over i et feltbesøk (se C).
- **Bevis:** Low: SHAPE fra foto i frontlyset, GROUND og ANIMALS (coyoter).
- **Gjenbruk:** `S47RoadGlimpse`, `roadtracks_low`, `FS47IdleLure`, `car_dies`, `S47TripRadio`. **Nytt:** hjerteslaget i bilradioen og et fast sted ved ferista. **Størrelse:** S–M.
- **Risiko:** lyset fra bilen må vise kroppen lenge nok til å fotografere, ca. 1,5 s.

### C. Arroyoen under gruva (Den lave, krabbekroppen)

- **Status i spillet.** D162 bruker `s47.scen.Arroyo`. Prøven dekket varslet, møtet, stillhetsregelen og utfallet der spilleren ble stående. Flukt til høyde og etterspor gjenstår å prøve.
- **Vesen:** Den lave (krabbekroppen), altså Pale One i krabbeform, på åpen mark. Forholdet til Crawler er åpent (spørsmål 8).
- **Signatur:**
  - Feltbåndet: dobbelt puls og raspende pust.
  - Geigeren viser bare bakgrunn, og det er selve sporet.
  - Kompassnåla på magnetometeret blir urolig.
- **Varsel:**
  - En peiling mot vasken.
  - Coyoter som hyler og så tier.
  - Ved bredden et kadaver uten fluer.
  - Gruvebanking (`mine_knock`) som svarer i takt med hjerteslaget.
- **Steder:**
  - `land:wash_mine` (arroyoen under gruva)
  - `mine` (Esperanza-gruva, som Alderete-kjeden alt fører til)
  - `land:wash_west` (vasken under vestmesaen)
- **Tid:** natt 8–14. Fulle møter ute fra kl. 23 i uke 2. Før kl. 22 bare på de sjeldne tidlige nettene.
- **Møte:** den lave kommer i korte etapper langs bunnen av vasken. Den senker kroppen synlig før en spurt og bremser når den mister sporet.
- **Valg og følger:**
  - *Stå stille med lykta av.* Det hjelper ikke mot denne (`rule-pale-broken`). Spilleren lærer at den lave må møtes annerledes enn de små.
  - *Kom deg opp.* Opp på tipphaugen, på biltaket eller inn i gruvemunningen. Den følger bare innen 14 m. Vanen blir «Get indoors, or get up high».
  - *Foto fra kanten.* SHAPE.
  - *Bli tatt.* 120–240 min tapt tid. Spilleren våkner 150–300 m unna, i vasken.
- **Bevis:** Low: GROUND (spor i firer ut av vasken i løp), TAPE, LAMP (regelbruddet) og GEIGER («ingenting»).
- **Gjenbruk:** `FS47FarmSite` med et nytt sted, `FS47FieldChase`, `FS47RuleBreak`, `FS47Taken`, `FS47MissionMine`. **Nytt:** stedsbesøk i vasker (`Wash`-trekket finnes alt i `FS47EventPlaces`), rute opp av vasken og en sikker høyde. **Størrelse:** M.
- **Risiko:** terrenget må gi en reell rute opp på begge sider. Det må prøves med gåeren.

### D. Skolegården (Roswell Grey / De små)

- **Vesen:** Roswell Grey / De små, nysgjerrige og i gruppe på 2–4.
- **Signatur:**
  - Tonestiger som ender i et spørsmål, på walkie og feltbånd.
  - Huska knirker i vindstille (`school_swing`).
  - Hundene i byen bjeffer og tier samtidig.
- **Varsel:**
  - Servitøren eller innringere på 1420 forteller at barn har sett «small faces at the fence».
  - Små bare spor i sanden under klatrestativet, sett i dagslys.
- **Steder:**
  - `school` (Caliche-skolen)
  - `cemetery` (San Isidro-kirkegården, mellom gravene)
  - `h08` (traileren forbi kokkens hus)
- **Tid:** natt 8–12, fra kl. 22 (inne i byen gjelder SARO-tidene: glimt fra kl. 24, fullt fra kl. 02). Første «ordentlige» nærkontakt i måneden.
- **Møte:** de små undersøker det som er nytt: bilen, lykta og en kastet boks. De stopper, vender hodet og titter rundt hjørner. Etter 38 s kan de begynne å lete etter spilleren.
- **Valg og følger:**
  - *Lykta av og stå stille.* De går forbi. Gir funnet LAMP (`rule-still-held`).
  - *Kast noe for å lokke dem vekk.* Brukes av Roswell-hjernen.
  - *Gjem deg inne i skolen.* Byggeregelen gir alternative ruter og to trapper. Under tak er besøket over.
  - *Foto med blits.* De begynner å lete etter spilleren.
  - *Bli tatt.* 35–70 min tapt tid.
- **Bevis:** Small: SHAPE, TAPE, GROUND (steiner snudd med fuktig side opp) og ANIMALS (hundene).
- **Gjenbruk:** `FS47RoswellGroup/Brain`, `school_swing`, `FS47VisitAttention`, `FS47AnimalWarn`. **Nytt:** stedsbesøk i byen med gruppe, og at skolen er ferdig etter SCHOOL-V2. **Størrelse:** M.
- **Risiko:** skolens dører og trapper er ikke gått gjennom ennå ([TODO](../../Active/TODO.md)). Før det kan scenariet foregå i skolegården alene.

### E. Mannen på varden (Nordic / Sølvmannen)

- **Vesen:** Nordic / Sølvmannen. Han kommer aldri nær og er aldri farlig.
- **Status:** bygget i d161 (`s47.scen.Cairn`).
- **Signatur:**
  - Mottakerens uvanlige opptak: rene akkorder som sakte går ut av stemning.
  - Radioen i bilen faller i samme akkord når den står ved varden.
  - Ingen dyr og ingen spor.
- **Varsel:**
  - Varden er nybygd og vendt mot antennene ([varden](../World/LandPlaces/README.md)).
  - En figur sees på høyden fra SARO om kvelden (`horizon_figure`).
  - Neste kveld står han nærmere.
- **Steder:**
  - `cairn` (varden på høyden, med sikt til både SARO og gården)
  - `motel` (gårdsplassen, «32 · Sølv i solnedgangen»)
  - `road:pullout_north` (avkjøringslomma nord for SARO)
- **Tid:** natt 8–21, fra kl. 19 (glimt). Ingen fare og ingen bortføring.
- **Møte:** han står helt stille. Ser spilleren på ham, er han borte. Ser spilleren bort, står han nærmere neste gang, men aldri innen ca. 40 m.
- **Valg og følger:**
  - *Ta opp akkordene på mottakeren og spill dem av ved spolen.* Gir TAPE.
  - *Foto i lyskjeglen.* Gir SHAPE («still»).
  - *Bygg varden om.* Legg en stein feil. Neste morgen er den rettet, og det er det eneste fysiske tegnet.
  - *Ignorer ham.* Ingen følge.
- **Bevis:** Silver: SHAPE og TAPE. Stopper på MARKS, slik Tom bestemte.
- **Gjenbruk:** `horizon_figure`, `figure_near`, `cairn_stones`, `DossierHeardTake`. **Nytt:** at varden kan endres og rettes, og at radioen faller i akkorden. **Størrelse:** S.
- **Risiko:** han må ikke bli en faretrussel. Han er et pusterom i uke 2 og 3.

### F. Vannkaret (Tall One / Den høye)

- **Status i spillet.** D162 bruker `s47.scen.WaterTank`. Prøven dekket varslet, den sittende figuren, lysfrys, retrett og innlevering.
- **Vesen:** Tall One / Den høye. Venter, holder posisjonen og slår til når det åpner seg.
- **Signatur:**
  - Dype pulser og metall som knirker. Vindmøllehjulet med bremsen på knirker likevel.
  - Fuglene letter i mørket.
  - Geigeren gir en klar stigning (×1,6).
- **Varsel:**
  - Tallyboka på kjøkkenet nevner karet med klokkeslett etter mørkets frembrudd.
  - Ved karet er det ingen spor ved kanten.
  - En lang skygge sitter på kanten av karet fra kl. 03.
  - Øyeglimt 40–48 m unna (gjenbruk av `tall` fra gårdsuroen).
- **Steder:**
  - `tank` (vannkaret på den gamle traseen)
  - `windmill` (Baca-vindmølla)
  - `cemetery` (San Isidro, med «48 · Den andre klokka» som innledning)
- **Tid:** natt 15–21, bare fra kl. 03.
- **Møte:** den høye sitter eller står og venter. Når spilleren går inn i åpent lende, flytter den vekten (lavt lydsignal) og begynner å gå.
- **Valg og følger:**
  - *Lykta på den først.* Den fryser (`rule-tall-froze`) og sier «shh». Spilleren kan rygge mot bilen. Vanen blir «Lamp on it first. It stops. Then back off.»
  - *Foto mens den fryser.* Gir SHAPE i nærbilde. Faren er at frysingen slutter når lyset går av for blitsen.
  - *Snu ryggen til.* Den sniker seg nærmere.
  - *Bli tatt.* 300–420 min tapt tid. Spilleren våkner på SARO.
- **Bevis:** Tall: SHAPE, TAPE, GROUND (lange smale spor, et steg på nesten fire fot), LAMP, GEIGER og ANIMALS (fuglene).
- **Gjenbruk:** `FS47FarmSite` med kode 2 på et nytt sted, `A_TallOne_{sit, freeze, shh, observe}`, `windmill_knock`, `FS47FieldChase`. **Nytt:** sittende venteposisjon ved karet og vektforskyvningen som varsel. **Størrelse:** M.
- **Risiko:** fra kl. 03 er natta trang. Scenariet må startes av en peiling tidlig på natta, slik at spilleren rekker fram.

### G. Fôrlageret (Pale One)

- **Vesen:** Pale One, oppreist. Den lave (krabbekroppen) «står opp» og kommer inn. Mappa er den samme (Low), men oppførselen er ny: den leter gjennom dører.
- **Signatur:**
  - Raspende pust bak vegger.
  - Lysrørene i butikken blafrer i takt med pusten.
  - Fôrsekkene lukter svidd.
  - Musene i lageret er borte, og fellene er tomme.
- **Varsel:**
  - Fra natt 15: Baca eller fôrbutikkens eier ringer om låsen på lastemottaket som var brutt opp innenfra.
  - Neste kveld er lasterampa åpen, og det ligger spor i firer i melet på gulvet.
- **Steder:**
  - `feed` (Feed & Seed med butikk, kontor, pakkerom, fôrlager og lastemottak)
  - `sheriff` (sheriffkontoret, med celler og dispatch)
  - `oldhouse` (Alderete V2, med øvre repos og utvendig trapp D07)
- **Tid:** natt 18–24, fra kl. 01 (inne i byen gjelder SARO-tidene. Fra natt 22 kryper de en time).
- **Møte:** den følger siste sikre observasjon til en dør eller et siktbrudd og lytter før neste valg. En lukket dør gir tid. En alternativ rute gir flukt.
- **Valg og følger:**
  - *Lukk døra bak deg.* Den stanser og lytter. Spilleren vinner tid.
  - *Ut via lasterampa eller kontoret.* Byggeregelen krever to veier ut.
  - *Gjem deg i pakkerommet.* Den går forbi bare hvis spilleren ikke ble sett gå inn.
  - *Ta opp pusten gjennom veggen.* Gir TAPE, med pust i stedet for hjerteslag. Samme mappe, ny linje.
  - *Bli tatt.* Gjennom den felles porten.
- **Bevis:** Low: TAPE, GROUND (melspor) og LAMP (bryr seg ikke om lykta). Spilleren kan føre den i en egen mappe og først senere se at den hører sammen med den lave (`FILE AS ONE`).
- **Gjenbruk:** `SK_Tripo_PaleOne` og klipp, `S47AlienAI` Pale-profilen, dørbesøket (`S47DoorVisit`), `FS47Taken`. **Nytt:** Freeform-bruk av den oppreiste profilen (finnes bare i INVASION nå), dører som den faktisk prøver, og fôrbutikkens rom. **Størrelse:** L.
- **Risiko:** fôrbutikkens innside er ikke ferdig bygget ([TOWN-REMODEL](../../Active/TODO.md)). Første prøve kan foregå i Alderete V2, der rutene er prøvd 28/28.

### H. Lys som teller (Cosmic / Den som lyser)

- **Status i spillet.** D162 bruker `s47.scen.CE5` og `s47.scen.Exposed`. Lyssvaret gjør natta utsatt frem til kl. 06. Prøven viste alle sju trinn og ett farlig møte. Selve lyssvaret gir ingen bortføring.
- **Vesen:** Cosmic / Den som lyser. Den vil bli forstått.
- **Signatur:**
  - Pip i grupper som teller (2, 3, 5), så et svar.
  - Lys uten skygge: bakken rundt figuren lyser, men den kaster ingen skygge.
  - Klokka i bilen går foran (`clock_ahead`).
- **Varsel:**
  - Mottakeren fanger pipgruppene. Spilt av ved spolen svarer de på SEND BACK (CE-5, `reply_d*`).
  - Ward eller Dale reagerer: «You don't wave at a thing like that.»
- **Steder:**
  - `land:playa` (playaen øst for Baca-leiet, flatt og åpent, så lyset sees langt)
  - `saucer_rock` (steinringen som «ingenting har krysset»)
  - `array` (antennene, der svaret allerede kommer på mottakeren)
- **Tid:** natt 15–30, etter kl. 22 (CE-5-regelen: fra natt 5, etter kl. 22, høyst én gang per natt).
- **Møte:** figuren står i sitt eget lys. Blinker spilleren med lykta 2–6 ganger, blinker lyset like mange ganger tilbake. Så tar den ett steg nærmere for hvert svar.
- **Valg og følger:**
  - *Svar med lykta.* Gir CE-5 og +20 oppmerksomhet, og natta åpnes for bortføring.
  - *Fotografer uten å svare.* Gir SHAPE («shines»). Den blinker vekk.
  - *Ta opp pipene ved playaen og sammenlign med mottakeren.* Samme mønster, og det gir TAPE.
  - *Gå.* Lyset slukker bak spilleren.
- **Bevis:** Shining: SHAPE og TAPE. Stopper på MARKS. CE-5-rapporten betales én gang.
- **Gjenbruk:** `S47CloseEncounter` (lyssignal og kalibreringslinje), `AddCosmicGlow`, `clock_ahead`, `FS47Attention`. **Nytt:** at figuren går ett steg nærmere per svar, og lys uten skygge. **Størrelse:** M.
- **Risiko:** CE-5 er spillerens eget valg. Bortføringen etterpå må komme fra et *annet* vesen gjennom porten, fordi den som lyser aldri tar noen selv. Det må Tom bekrefte.

### I. Plaza etter siste forestilling (Shadow Man / Skyggemannen)

- **Vesen:** Shadow Man / Skyggemannen. Ingen mappe, og han rører aldri spilleren.
- **Signatur:**
  - All romlyd blir borte i en sone (`quiet_zone`).
  - Projektoren går uten film.
  - Eneste lyd er et usynkront pust, ett for hver gang spilleren blunker. Det kan erstattes av en kort svart ramme i bildet.
- **Varsel:**
  - Fra natt 22: maskinisten har sett «somebody in row F after the last show».
  - Skyggen ses i periferien på flere netter (`horizon_figure` med skygge).
- **Steder:**
  - `cinema` (Plaza-kinoen, salen og maskinrommet)
  - `saro` (østfløyen, korridorene)
  - `motel` (rom og gang på Sierra Motor Court)
- **Tid:** natt 22–30, fra kl. 01.
- **Møte:**
  - Han står i salen, et nytt sted hver gang spilleren ikke ser.
  - Han fryser under faktisk observasjon, også i periferien, i søkeren og ved zoom.
  - Han kommer ett sete nærmere for hver gang spilleren ser bort.
  - Han går aldri gjennom en lukket dør.
- **Valg og følger:**
  - *Hold blikket og rygg mot utgangen.* Spilleren kommer seg ut.
  - *Ta bilde.* Bildet viser et tomt sete. Det andre bildet viser ham ett sete nærmere.
  - *Slukk projektoren.* Det blir helt mørkt, og spilleren må finne døra med lykta.
- **Bevis:** ingen mappe. Under SHADOWS står bare tidspunktene. Rapporten er «no classification».
- **Gjenbruk:** `quiet_zone`, `S47Glimpses` (periferiregelen), Plaza-salen og projektoren. **Nytt:** retopologisert modell, observasjonsregelen som egen AI-regel og usett flytting. **Størrelse:** L.
- **Risiko:**
  - Regelen må virke i alle kameraer (foto, søker, zoom), ellers blir den urettferdig.
  - Det er uavklart om han skal være farlig i det hele tatt (se spørsmål 4).

### Alderete, til sammenligning

Gården (natt 1 og ukesaken natt 4–5) blir stående som første møte, med alle tre som kommer nær. De nye scenarioene tar hvert sitt vesen bort fra gården og gir det sitt eget sted, slik at gården ikke må bære alt.

## 4. De fem figurene fra Tripo (scenarier etter måned 1)

Ingen av dem finnes i spillet. GLB-ene fra Tripo H3.1 ligger i [Tripo-mappa](../World/AlienEncounterConcepts/Tripo/) og klargjøres nå for Unreal som statiske glimtrekvisitter. Rigg og retopologi kommer senere. Hvert scenario nedenfor er først bygget med statiske figurer (glimt, silhuett, spor og lyd), og får bevegelse først når riggen finnes. Profilene ligger i [alienprofilene](../World/AlienAI/ALIENPROFILER.md#fem-profiler-for-tripo3d-figurene), og figurarkene i [figurarkene](../World/AlienEncounterConcepts/README.md).

**Felles rammer for J–N:**

- **Når:** natt 31 og utover, som før. Månedsdelen var avgrenset av Toms beslutning om at nye vesener ikke skal komme før de fem mappene er fylt og spilt (spørsmål 6 og 10). **Toms beslutning 22. november, bak `s47.scen.EarlyJN` (standard 1):** hvert scenario får også to eller tre netter i én uke i måneden:
  - M og J i uke 2 (natt 8–14).
  - K i uke 3 (natt 15–21), aldri på nettene til vannkaret (F) når F står ved karet. Det vil si fra natta F åpner (natt 15–17) til natt 21.
  - L og N i uke 4 (natt 22–30).

  Aldri to av J–N samme natt, og aldri samme sted som et av A–I samme natt (se del 3). Ingen bortføring før natt 22. Bryteren satt til 0 gir bare natt 31 og utover.
- **Farereglene** er de samme (ett farlig møte per natt, to fra natt 22, bortføring bare gjennom `FS47Taken::Gate`, nærkontakt sjelden før kl. 22, aldri navn i spillet). Etter måneden gjelder grensen på to per natt. Ingen av dem tar spilleren før kl. 22, og i de tidlige ukene ingen før natt 22.
- **Kilden er et sted og en hovedhandling**, ikke figuren som selv. Hver hovedhandling er hentet fra den virkelige beretningen og lagt til 1986 på landsbygda i New Mexico. Ingen navn på ekte personer brukes, og spillet nevner aldri hendelsesstedet.
- **Spillet har ingen elv, jernbane eller tog.** Der beretningen krever det, brukes det som finnes: karet og den gamle traseen (`tank`), tråget (`trough`), den utlagte jernbanegraden som aldri fikk skinner, og veiene.
- **Ingen mappe er bestemt.** Midlertidig stopper alle på MARKS, slik som Sølvmannen og Den som lyser.
- **Størrelse:** L hver, fordi figuren må ha ferdig modell. Bare det statiske trinnet er M.

### J. Linja som aldri ble lagt (Quarouble)

- **Vesen:** Quarouble: kort og bred, mørk drakt, stor hjelm og mørkt visir. Den som står ved et landet objekt og ser mot sporet.
- **Beretningen:** en mann ved jernbanelinjen ser et landet, kuleformet objekt og tre små skikkelser. Han lammes av en stråle idet han vil gå nærmere.
- **Signatur:**
  - Et lavt, jevnt summ som setter inn og slutter brått.
  - Kompassnåla på magnetometeret peker langs graden, ikke mot nord.
  - Lykta og bilradioen flimrer i samme takt som summet.
- **Varsel (teatralsk):**
  - Fra natt 31: en innringer på 1420 om «a man on the old grade, standing very straight».
  - Landingsspor: fire like dype hull i bakken i en firkant, og svidd, glassaktig grus mellom dem.
  - Oppmålingsstikka (`stake`) peker mot graden når peilingen leses baklengs.
- **Steder:**
  - `tank` (vannkaret og den gamle graden. Skinnene ble aldri lagt, så graden er det eneste «sporet»)
  - `stake` (oppmålingsstikka, som peker hit)
  - `land:flat_north` (flaten nord for stasjonen, der objektet kan stå synlig fra SARO)
- **Tid:** natt 31–40, kl. 22–03. Bare fra kl. 22 (nærkontakt sjelden før). Fra 22. november (`s47.scen.EarlyJN`) også to eller tre netter i uke 2. Der er lammelsen nattens farlige møte, og den blir aldri bortføring.
- **Møte:** et mørkt objekt står stille på graden med et mykt gulrødt lys. Figuren står ved siden av det og vender hodet mot bilen. Går spilleren nærmere enn ca. 25 m, flimrer lykta og beina nekter å følge. Dette er lammelsen: spilleren kan snu hodet og bruke kamera, men ikke gå framover i 6–8 s. Så er objektet borte.
- **Valg og følger:**
  - *Gå nærmere.* Lammelsen. Gir tapt tid på 15–30 min og et upålitelig bilde (SHAPE med bevegelsesuskarphet).
  - *Foto fra bilen med lyskasteren.* Visirrefleksen i lykta er det som skiller figuren fra de andre. Gir SHAPE.
  - *Ta opp summet ved stikka.* Gir TAPE og en peiling tilbake mot graden.
  - *Rygg bort og kjør.* Ingen følge. Neste morgen står de fire hullene der.
  - *Bli tatt (kun med natt 22+ og oppmerksomhet over terskelen).* Gjennom den felles porten. Tapt tid 60–120 min. Spilleren våkner på graden.
- **Bevis og dossier:** SHAPE (visir og hjelm), TAPE (summet), GROUND (firkantspor og svidd grus) og GEIGER (en klar topp ved hullene). Egen mappe er ikke bestemt.
- **Gjenbruk:** `stake` og peilingen (`S47Places`), `FS47IdleLure`, `S47StrangeLook` og `FS47StrangeLights` for lys, `FS47CloseEncounter` (CE-1 og CE-2) og `S47ArrayWear`. **Nytt:** lammelsesregelen (gangen sperres, kameraet virker), landingsmerke i fire punkter, figurmodell og et fast sted på graden. **Størrelse:** L. Det er den letteste av de fem å prøve først, fordi stikka og antennene finnes.
- **Risiko:** lammelsen må føles som et tap av kontroll uten at spilleren tror spillet henger. Lyd og lys må varsle den i 1,5 s før.

### K. Pumpa ved karet (Pascagoula)

- **Vesen:** Pascagoula: kompakt, kraftig rynket hud og store gripeklør.
- **Beretningen:** to menn fisker fra en brygge om kvelden. Et summende objekt dukker opp, og tre skikkelser fører dem svevende inn i det.
- **Tilpasning til 1986 og Caliche:** ingen brygge og ingen båt. Stedet er karet og tråget der de som arbeider på nattskiftet henter vann. «Svevingen» er lammelsen og løftet, og klørne er sporene som blir igjen.
- **Signatur:**
  - Summing som skifter høyde, som rundt en elektrisk transformator.
  - Vannet i karet kruser uten vind.
  - Hundene bjeffer ikke. De legger seg ned og piper.
- **Varsel (teatralsk):**
  - Fra natt 31: på kjøkkenet står en bøtte som er flyttet fra ett sted til et annet. Bøttehanken er bøyd av noe med store fingre.
  - Fra natt 33: tallyboka nevner karet to ganger med samme klokkeslett.
  - Ved tråget er det våte avtrykk av en stor, bred hånd på kanten.
- **Steder:**
  - `trough` (tråget, der sporene fra hjorden leder videre)
  - `tank` (vannkaret)
  - `gas` (verkstedet, `bay_door`, der pumpa og dunkene hører hjemme)
- **Tid:** natt 33–42, kl. 22–03. Bare fra kl. 22. Fra 22. november (`s47.scen.EarlyJN`) også to eller tre netter i uke 3, men aldri på vannkarets netter når F står ved karet. Vannkarets netter går fra natta oppdraget åpner (natt 15–17) til natt 21. I spill der F åpner natt 15 ved karet, får K derfor ingen natt i uke 3. Sporene kommer fra natt 13 og tallyboka fra natt 15. Den tar ingen før natt 22.
- **Møte:** spilleren er ved vann når summingen setter inn. Figuren står på den andre siden og stirrer. Den vil ha en bestemt gjenstand (pumpa, dunken) og tar den. Bare hvis spilleren står i veien eller har lykta mot den, kommer den mot ham.
- **Valg og følger:**
  - *Gi den gjenstanden.* Den tar den og er borte. Ingen følge, bare tapt gjenstand.
  - *Lykta på den.* Den stopper, og klørne hever seg. Gir SHAPE i nærbilde, men trekker oppmerksomheten opp med 3–6.
  - *Løpe for bilen.* Summingen øker og spilleren løftes noen centimeter fra bakken (kameraeffekt, spilleren mister styringen i 3 s). Slutter når han kommer under tak.
  - *Bli tatt.* Gjennom den felles porten. Tapt tid 90–180 min. Spilleren våkner ved karet, våt til knærne.
- **Bevis og dossier:** SHAPE, GROUND (brede håndavtrykk i gjørme og fire dype klorspor), TAPE (summet) og ANIMALS (hundene som legger seg).
- **Gjenbruk:** `FS47FarmSite` med et nytt sted, `FS47AnimalWarn`, `S47OrbBuzz` (summing), `FS47Taken`, `FS47Aftermath` (gjenstanden som er flyttet). **Nytt:** at figuren er ute etter en bestemt gjenstand, flytteeffekten, kameraløftet og modell. **Størrelse:** L.
- **Risiko:** Uten elv og båt må brygga-bildet bæres av karet og summingen alene. Se spørsmål 10.

### L. Beleiringen ved Baca (Kelly–Hopkinsville)

- **Vesen:** Kelly–Hopkinsville: liten, store spisse ører, lange armer og klofingre. Flere, men aldri skutt ned.
- **Beretningen:** en familie på en avsides gård i en landsby ser lys falle ned og små skikkelser komme mot huset. De skyter, men skuddene har ingen virkning. Figurene dukker opp ved vinduer og på taket gjennom natta.
- **Signatur:**
  - Skrapende lyd på taket og over verandaen.
  - Hundene i gården skjærer seg og kryper under huset.
  - Et svakt, varmt lys i ene hjørnet av jordet uten kilde.
- **Varsel (teatralsk):**
  - Fra natt 34: Baca ringer og forteller om et lys som «came down behind the barn». Han gjentar det neste kveld, med flere ord.
  - Hønsene er stille. Ett sted ligger ei verpehøne uten fjær på ryggen.
  - Vindusbrettet på kjøkkenet er flyttet fra innsiden.
- **Steder:**
  - `baca` (Baca-gården under østkanten. Den enkleste av stedene for en beleiring, siden den er isolert)
  - `h08` (traileren forbi kokkens hus, som reserve i byen)
  - `shack` (hytta, hvis spilleren er alene ute)
- **Tid:** natt 34–45, kl. 22–04. Bare fra kl. 22. Den siste halvtimen før lyset er farligst. Fra 22. november (`s47.scen.EarlyJN`) også to eller tre netter i uke 4. Bacas to anrop kommer kvelden før den første av dem og kvelden etter, og der kan høyst én beleiring møtes. Etter måneden ringer han igjen som før.
- **Møte:** spilleren er inne i huset (eller i bilen foran). Små, ørete skikkelser dukker opp ved ett vindu, så et annet. Ett individ bytter vindu mens spilleren ser en annen vei. Bacas hagle høres utenfra og inne, men uten at figuren faller. Spilleren har ikke våpen. Skuddene er bare lyd og regissert uro.
- **Valg og følger:**
  - *Stenge og lukke alle skodder.* Hver lukket skodde tar tid. Figuren som ses på et lukket vindu, flytter seg til et annet.
  - *Slukke alle lys.* Figurene går forbi hvis spilleren står stille og mørkt, men ett lys i et annet rom lokker dem.
  - *Bli i huset til daggry.* Trygt, men nattens hendelser er over. Funnet er avtrykkene på taket.
  - *Ut og til bilen.* Rute via bakdøra. Bilen på tomgang lokker (`FS47IdleLure`).
  - *Foto fra vinduet med blits.* Gir SHAPE (silhuett med ørene), men den som ses lyses opp, og flere kommer.
  - *Bli tatt.* Bare hvis spilleren går ut alene. Tapt tid 35–70 min. Spilleren våkner på verandaen.
- **Bevis og dossier:** SHAPE (ørene i vinduet), GROUND (små klosporene på taket og i støvet ved veggen), TAPE (skrapelyd) og ANIMALS (hundene under huset). Egen mappe er ikke bestemt. Skal den slås sammen med De små?
- **Gjenbruk:** `S47Glimpses` (vindusglimt, som De små), `FS47RoswellGroup` (gruppeoppførsel), `eyes_window`, `FS47AnimalWarn`, regelen om at tak avslutter besøket, `FS47IdleLure`. **Nytt:** en beleiringsmodus der hendelsene går mellom vinduene i ett hus, vindu-bytte som regel og modell. **Størrelse:** L.
- **Risiko:** `baca` er et byggeprosjekt i M4 og må ha vinduer og to veier ut. Byggeregelen om alternative ruter gjelder.

### M. Åsen med det røde lyset (Flatwoods)

- **Vesen:** Flatwoods: høy, svevende figur med rustrødt ansikt, bladformet krage og vid grønn underkropp.
- **Beretningen:** en gruppe unge ser noe falle ned bak en ås og går opp. Et pulserende rødt lys og en kvalmende, søtlig tåke ligger over toppen, og figuren står mot lyset.
- **Signatur:**
  - Et rødt lys som pulserer med en rytme som likner en puls (2 s mellom hver).
  - En søtlig, kvalm lukt som kommer med vinden (røyk og noe råttent). Spilleren får et lett kvalmefilter (skjerm og pust).
  - Geigeren stiger sakte og jevnt. Hunden snur.
- **Varsel (teatralsk):**
  - Fra natt 35: Dale på walkien om «something red on the ridge».
  - En stripe av skadet gress og døde insekter i en rett linje oppover åsen.
  - Fra SARO sees et rødt pulserende punkt på åsen.
- **Steder:**
  - `land:far_east` (den østlige åsen, som gir høyde og sikt)
  - `saucer_rock` (steinringen, som landemerke og sikker pause)
  - `cairn` (varden, som utsiktspunkt)
- **Tid:** natt 35–45, kl. 22–03. Bare fra kl. 22. Fra 22. november (`s47.scen.EarlyJN`) også to eller tre netter i uke 2. Der er den ufarlig utenom kvalmen og fargetapet, og midten tar ingen før natt 22.
- **Møte:** spilleren går oppover mot lyset. Tåken tetter seg til og kvalmen øker. Figuren svever langsomt rundt landemerket og snur kragen og lyset mot spilleren før den sveiper. Den gjør ingenting mot spilleren, men skjermen mister fargene når den ser rett på ham.
- **Valg og følger:**
  - *Fortsette opp.* Kvalmen stiger. Gir SHAPE mot lyset og et nærbilde av kragen, men spilleren må ned igjen innen 40 s eller besvime. Besvimelse gir tapt tid 20–40 min.
  - *Stoppe og ta bilde fra åsfoten.* SHAPE som silhuett, uten detaljer.
  - *Ta opp lyset med geigeren.* Gir GEIGER.
  - *Gå ned.* Tåken følger ikke.
  - *Bli tatt.* Gjennom den felles porten, fra natt 35 og bare fra tåkens midte. Tapt tid 90–150 min.
- **Bevis og dossier:** SHAPE (kragen og det røde ansiktet), GROUND (lang, rett stripe), GEIGER (stigende), LAMP (rødt lys i stedet for lykta). Egen mappe er ikke bestemt.
- **Gjenbruk:** `S47StrangeLook` for lys, `FS47StrangeLights` (puls), geigeren, `AddCosmicGlow` som utgangspunkt for lysskjæret, `FS47Omen`. **Nytt:** kvalmefilter, svevebevegelse rundt et landemerke (se `A_Cosmic`-klippene som ligner), rødt lys og modell. **Størrelse:** L.
- **Risiko:** kvalmefilteret må ikke gjøre spillet ubehagelig på en måte som skader. Det må være kort og kunne slås av.

### N. Veien for lastebilene (Petare)

- **Vesen:** Petare: lav, bustete, flatt ansikt, kraftige underarmer og brede føtter.
- **Beretningen:** to lastebilsjåfører på en landevei om natten møter små, hårete vesener med lysende øyne. De prøver å løfte en av dem.
- **Signatur:**
  - To små, lysende øyepar langs veikanten, i lyskjeglen.
  - Lastebilradioen (CB) knitrer med korte, hakkete trykk uten tale.
  - Motoren stopper kort og går igjen (`car_dies`-stilen).
- **Varsel (teatralsk):**
  - Fra natt 36: en trailersjåfør på radioen om «little hairy things on the road».
  - Brede, bare fotspor i støvet i veikanten. Håret fester seg i en pigg eller et gjerde.
  - Dyrene flykter fra veikanten.
- **Steder:**
  - `road:pullout_south` (avkjøringslomma sør for Caliche)
  - `land:far_south` (slettene sør for byen)
  - `land:wash_east` (østvasken, der sporene fører)
- **Tid:** natt 36–46, kl. 22–03. Bare fra kl. 22. Fra 22. november (`s47.scen.EarlyJN`) også to eller tre netter i uke 4. Trailersjåføren høres da kvelden natt 22.
- **Møte:** to eller tre figurer kommer ut av mørket, løper til nærmeste dekning når spilleren beveger seg og kommer fram igjen når han står stille. De lyser i øynene. Rører spilleren seg mot én, løper alle. Hvis spilleren er ute av bilen, forsøker en å gripe i buksa og løfte i et sekund (kameraet rykker, spilleren mister noen sekunder). Så slipper den.
- **Valg og følger:**
  - *Bli i bilen.* Trygt. Lysende øyne i frontruta, spor på panseret.
  - *Gå ut med lykta.* De løper, men noen er igjen. Gir SHAPE (flatt ansikt) og GROUND.
  - *Følge sporene til vasken.* Fører til et hi (to-tre hull i skrenten). Gir GROUND og peiling.
  - *Forsøk å ta en.* Det løftes, men spilleren faller ned igjen. Ingen tapt tid, men oppmerksomhet +6.
  - *Bli tatt.* Bare gjennom porten fra natt 22. Tapt tid 35–70 min.
- **Bevis og dossier:** SHAPE (øyne og flatt ansikt), GROUND (brede bare spor og hår), TAPE (CB-knitringen) og ANIMALS (dyr som flykter). Egen mappe er ikke bestemt.
- **Gjenbruk:** `S47RoadGlimpse` (veiforløpet), `roadtracks_*`, `FS47IdleLure`, `S47TripRadio`, `FS47AnimalWarn`, `S47EyeGlint` (øyne i mørket). **Nytt:** løpe-til-dekning-regelen (kjenner bevegelse), løftet, hi i skrenten og modell. **Størrelse:** L.
- **Risiko:** den ligner veiforløpet til Crawler (B). Petare må bære flere enn én figur og løpe til dekning, ellers blir den en variant av B.

**Anbefalt rekkefølge:** J først (stikka, graden og antennene finnes), så N (veien og radioen finnes), så M og K. L sist, siden den trenger et ferdig hus.

## 5. Samletabell

| Vesen | Scenario | Hovedsted (alternativer) | Uke / natt, klokke | Nytt arbeid |
| --- | --- | --- | --- | --- |
| Alle tre nære (De små, Den lave, Den høye) | Signalet ved Alderete og ukesaken (finnes) | `farm`, `barn`, `oldhouse` | Uke 1, natt 1 og 4–5 | – |
| Lys og farkoster (fenomen) | A. Kulene over antennene (bygget d161) | `array` (`saro_yard`, `land:flat_north`) | Uke 1, natt 2–7, kl. 18:30–23:15 | S |
| Crawler | B. Veikanten ved ferista (bygget d161) | `road:cattle_guard` (`road:turnoff`, `road:pullout_south`) | Uke 1, natt 3–7, kl. 24–02 | S–M |
| Den lave (krabbekroppen) | C. Arroyoen under gruva | `land:wash_mine` (`mine`, `land:wash_west`) | Uke 2, natt 8–14, fra kl. 23 | M |
| Roswell Grey / De små | D. Skolegården | `school` (`cemetery`, `h08`) | Uke 2, natt 8–12, fra kl. 22/02 | M |
| Nordic / Sølvmannen | E. Mannen på varden (bygget d161) | `cairn` (`motel`, `road:pullout_north`) | Uke 2–3, natt 8–21, fra kl. 19 | S |
| Tall One / Den høye | F. Vannkaret | `tank` (`windmill`, `cemetery`) | Uke 3, natt 15–21, fra kl. 03 | M |
| Pale One | G. Fôrlageret | `feed` (`sheriff`, `oldhouse`) | Uke 3–4, natt 18–24, fra kl. 01 | L |
| Cosmic / Den som lyser | H. Lys som teller | `land:playa` (`saucer_rock`, `array`) | Uke 3–4, natt 15–30, etter kl. 22 | M |
| Shadow Man / Skyggemannen | I. Plaza etter siste forestilling | `cinema` (`saro`, `motel`) | Uke 4, natt 22–30, fra kl. 01 | L |
| Quarouble | J. Linja som aldri ble lagt | `tank` (`stake`, `land:flat_north`) | Uke 2, to–tre av natt 8–14 (Tom 22. nov., `s47.scen.EarlyJN`); etter måned 1, natt 31–40; fra kl. 22 | L |
| Pascagoula | K. Pumpa ved karet | `trough` (`tank`, `gas`) | Uke 3, to–tre av natt 15–21, ikke på vannkarets netter (Tom 22. nov., `s47.scen.EarlyJN`); etter måned 1, natt 33–42; fra kl. 22 | L |
| Kelly–Hopkinsville | L. Beleiringen ved Baca | `baca` (`h08`, `shack`) | Uke 4, to–tre av natt 22–30 (Tom 22. nov., `s47.scen.EarlyJN`); etter måned 1, natt 34–45; fra kl. 22 | L |
| Flatwoods | M. Åsen med det røde lyset | `land:far_east` (`saucer_rock`, `cairn`) | Uke 2, to–tre av natt 8–14 (Tom 22. nov., `s47.scen.EarlyJN`); etter måned 1, natt 35–45; fra kl. 22 | L |
| Petare | N. Veien for lastebilene | `road:pullout_south` (`land:far_south`, `land:wash_east`) | Uke 4, to–tre av natt 22–30 (Tom 22. nov., `s47.scen.EarlyJN`); etter måned 1, natt 36–46; fra kl. 22 | L |

Alle steds-ID-ene finnes i [S47EventPlaces.cpp](../../../unreal/Signal47/Source/Signal47/Private/S47EventPlaces.cpp), [S47Places.cpp](../../../unreal/Signal47/Source/Signal47/Private/S47Places.cpp) eller [S47TownSites.cpp](../../../unreal/Signal47/Source/Signal47/Private/S47TownSites.cpp) (`school`, `cemetery`, `baca`). Ingen nytt sted må lages. J–N bruker bare ID-er som finnes. Det finnes ingen elv, brygge eller jernbane i verdenen (se del 4).

**Faren gjennom måneden:**

- I uke 1 er ingen av de nye scenarioene farlige. A og B er CE-1, CE-2 og glimt.
- I uke 2 har C og D hvert sitt farlige møte og deler grensen på ett per natt. E er et rolig mellomspill. Med `s47.scen.EarlyJN` kommer M og J på noen netter. J sin lammelse deler grensen på ett per natt, og ingen av dem tar spilleren.
- I uke 3 kommer F og G. H er spillerens eget valg om å eskalere. Med bryteren kommer K på noen netter, men aldri på vannkarets netter. K tar ingen før natt 22.
- I uke 4 er to farlige møter per natt tillatt, og I kommer i tillegg. Med bryteren kommer L og N på noen netter.
- **Etter måned 1** (natt 31 og utover) trappes det opp videre med de fem Tripo-figurene. Rekkefølgen er J (Quarouble, minst fare: lammelse og tapt tid), N (Petare, flere små og et kort løft), M (Flatwoods, miljøfare med tåke og kvalme), K (Pascagoula, tap av gjenstand og løft) og L (Kelly–Hopkinsville, en lang beleiring). To farlige møter per natt er fortsatt tak, og J–N regnes som ett hver. Tom bestemte 13. november at nye vesener ikke skal komme før de fem mappene er fylt og spilt. 22. november bestemte han at J–N også kan veves inn fra uke 2 (`s47.scen.EarlyJN`, se del 3). Med bryteren satt til 0 kommer de ikke før månedsskiftet. Det må avklares om månedsskiftet er et reelt spillskifte (spørsmål 10).

## 6. De tre som bør bygges først

1. **C. Arroyoen under gruva.** Den lave har flest bevistyper som bare finnes på gården. Scenariet viser spilleren at stillhetsregelen ikke gjelder for alle, og det er Freeforms viktigste lærdom i uke 2. Det er samme `FS47FarmSite` på et nytt sted. `Wash`-trekket og gruvekjeden fra Alderete finnes alt. Størrelse M.
2. **F. Vannkaret.** Den høye har mest ferdig materiale: 14 klipp, frysingen, «shh» og de sittende posene. Karet og tallyboka peker alt på stedet. Scenariet gir den tydeligste «lykta først»-vanen. Størrelse M.
3. **B. Veikanten ved ferista.** (Bygget i d161.) Det er billigst og fyller uke 1 med noe nytt uten å bryte farereglene. Det bruker `road_glimpse` og veispor som finnes. Størrelse S–M.

Deretter A (S) og E (S) som rolige tillegg (begge bygget i d161). G og I venter på bygg og ny AI. Av de fem Tripo-figurene er J først i køen.

## 7. Åpne spørsmål til Tom

1. **Skal den bleke oppreist inn i Freeform** (G), eller holde seg i INVASION og Story? Den deler mappe med den lave. Tom bestemte 13. november at det ikke skal komme nye vesener.
2. **Skal hvert scenario være et planlagt oppdrag** som Alderete (`FS47Missions`, med peiling, rapport og $25), eller bare et tilfeldig stedsbesøk som regissøren velger når nattens vesen passer? Forslaget er oppdrag for C, F og G, og tilfeldig for A, B, E og H.
3. **Tilfeldig rekkefølge eller fast uke?** Skal vesenene komme i samme uke hver gang (lettere å balansere), eller skal frøet stokke rekkefølgen innenfor ukas fare?
4. **Skyggemannen (I):** skal han kunne gi tapt tid eller jakt, eller bare frykt? Designbibelen sier at han aldri rører spilleren.
5. **Den som lyser (H):** når spilleren har svart med lykta, skal bortføringen komme fra et av de nære vesenene, eller skal natta bare bli mer utsatt?
6. **De fem Tripo-figurene (J–N):** er det greit at de ligger etter måned 1, og skal de få egne mapper eller slås sammen med eksisterende (for eksempel Kelly–Hopkinsville med De små, Petare med Low)?
7. **`LeanVisit` har ingen kaller.** Skal nattens vesen styre hvem som kommer på stedsbesøk, slik kommentaren i koden sier? Det må til hvis scenarioene skal følge nattens vesen.
8. **Crawler, Den lave og Pale One:** er Den lave (krabbekroppen) det samme som Crawler, eller er den Pale One i krabbeform? Koden bruker PaleOne-skjelettet foldet, og Crawler har en egen modell. Forslaget er at Crawler er veiformen og at begge ligger i mappa Low.
9. **Skyggen og Skyggemannen:** er `shade` (glimtformen) og Shadow Man / Skyggemannen én og samme type i spillet? Toms liste har bare Shadow Man / Skyggemannen.
10. **Etter måned 1:** finnes det et skifte etter natt 30 der J–N kan komme? Pascagoula og Quarouble trenger elv og jernbane i beretningene. Passer tilpasningen med karet og den utlagte graden, eller skal verdenen få en elv eller en linje?
11. **Skudd som ikke virker (L):** er det greit at spilleren ikke har våpen, og at skuddene bare er Bacas lyd?

### Toms svar 21. november: «Ja til alt»

Der spørsmålet hadde to valg, ble det første valget lagt til grunn. Tom presiserte punkt 3, 4 og 5 samme morgen.

1. Pale One oppreist kommer inn i Freeform (G).
2. Oppdrag for C, F og G; tilfeldig stedsbesøk for A, B, E og H.
3. **Rettet av Tom samme morgen:** rekkefølgen stokkes av frøet innenfor ukas farenivå, så to spill blir ulike.
4. Skyggemannen kan gi tapt tid eller jakt.
5. **Rettet av Tom samme morgen:** etter svar med lykta i H kommer ingen bortføring direkte; natta blir mer utsatt (oppmerksomheten stiger).
6. J–N kommer etter måned 1 og får egne mapper. (22. november: også i uke 2–4 bak `s47.scen.EarlyJN`, se del 3.)
7. `LeanVisit` kobles på: nattens vesen styrer hvem som kommer på stedsbesøk.
8. Crawler er veiformen; Den lave er Pale One i krabbeform; begge i mappa Low.
9. `shade` og Skyggemannen er samme type.
10. Det finnes et skifte etter natt 30 for J–N, og tilpasningen med karet og den utlagte graden er godtatt.
11. Spilleren er ubevæpnet i L; skuddene er bare Bacas lyd.
