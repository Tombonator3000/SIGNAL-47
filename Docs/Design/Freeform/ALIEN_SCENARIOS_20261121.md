# Ett scenario per vesen (Freeform)

**Status:** Uavklart. Forslaget venter på Toms valg. **Gjelder:** Freeform, stedsscenarier for hvert ukjent vesen, bygget på samme mal som gården. **Sist kontrollert:** 21. november 2026. Kontrollert mot kilden på `claude/freeform-20261112` (`503a9dfba`) ved å lese den. Ingenting er bygget eller spilt.

Tom skrev 21. november kl. 04:35: «Vi har nå et scenario påvirket farm som er utviklet, vi må lage et scenario for hver av alien-typene (lag liste av hver type), forslag til steder å plassere etc.»

Dokumentet har fire deler:

1. Gårdsscenariet beskrevet som en mal.
2. En liste over alle vesener og fenomener som finnes i kode, modeller og dokumenter.
3. Ett scenario per vesen, med stigende fare over måneden.
4. En samletabell og åpne spørsmål.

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
| 1 | **De små** (Roswell) | `roswell`, AlienAI `Small`, besøkskode 0, `ES47Taker::Roswell`, scenen `glimpse` | 1,2 m, grå, stort hode, bare føtter, ofte flere | `FS47RoswellBrain`: Stand, Curious, Hunt. Jakter etter 38 s på stedet. Titter i vinduer og rundt hjørner (`S47Glimpses`). | `SK_Tripo_Roswell2` med `A_Roswell2_{afraid, climb, fall, jump_down, listen, run, sneak, walk}` | Small. Bånd: tonestiger som ender i et spørsmål. Bakke: små bare spor, steiner snudd. Geiger ×0,55. Hundene bjeffer og tier. Lykt: står spilleren stille, ser de forbi ham. | Freeform: gården, `AlienInPlay`, `observer`, `service_presence`, `feeder_presence`, `array_presence`, øynene i vinduet (`eyes_window`). Også INVASION og F10. |
| 2 | **Den lave** (krabbekroppen, «Pale» i besøkskoden) | AlienAI `Crab`, besøkskode 1, `ES47Taker::Crab` | Lav, foldet, blek, rask | Korte spurter i sikksakk og flanking. Bryr seg ikke om lykta. Fra natt 4 etter kl. 02 kan den bryte stillhetsregelen. | PaleOne-skjelettet foldet i kode (`ApplyCrab`), ingen egne klipp. Lyder: `crab_{notice, attack, hit, death}` | Low. Bånd: dobbelt hjerteslag, raspende pust. Bakke: spor i firer. Geiger: bare bakgrunn. Coyoten stirrer og løper. | Freeform: stedsbesøk (12–45 % etter sted), `AlienInPlay`. INVASION fra bølge 3. |
| 3 | **Den bleke, oppreist** (Pale One) | AlienAI `Pale` | Tynn, blek, store mørke øyne | Flanker, stopper i raseri (Angry), stormer fram. Det finnes også en egen Story-jeger (`S47PaleBody`). | `SK_Tripo_PaleOne` med `A_PaleOne_{angry, climb, frustrated, idle, jump_down, walk}` | Low (samme mappe som den lave) | Ikke i Freeform. Bare INVASION og Story (SC04, SC08, SC11). |
| 4 | **Den høye** (Tall One) | `tall`, besøkskode 2, `tall_one`, `glimpse_tall`, gruppen `tallfigure` | Svært høy og tynn, langt steg, sitter av og til | Ligger i bakhold og venter. Fryser i den første lyskjeglen og sier «shh» innen 12 m. Kommer bare fra kl. 03. | `SK_Tripo_TallOne` med 14 klipp (blant dem `freeze`, `shh`, `observe`, `sit`, `sneak`). Statisk `SM_Tripo_tall_one`. | Tall. Bånd: dype pulser, to toner som gnisser, metall som knirker. Bakke: lange smale spor. Geiger ×1,6. Fuglene letter. | Freeform: stedsbesøk fra kl. 03, `AlienInPlay`, `road_glimpse`, `roadtracks_tall`. Også Story SC03 og INVASION. |
| 5 | **Krypende** (Crawler) | `crawler`, `glimpse_crawler` | Blek, på alle fire | Fast forløp: krysser veien foran bilen og løper. Har ingen AI-profil. | `SM_Tripo_crawler` (statisk) | Low (Tom 13. nov: samme mappe som den lave) | Freeform: `road_glimpse` og `roadtracks_low`. Også Story SC03. |
| 6 | **Sølvmannen** (Nordic) | `nordic`, `glimpse_nordic` | 1,96 m, blek mann, lyst hår, menneskeøyne, «for stille» | Kommer aldri nær av seg selv. Ved `figure_near` er han borte når han blir sett, og nærmere neste gang. I INVASION sirkler tre og tre. | `SM_Tripo_Nordic`. Rigget `SK_Tripo_Nordic` med `A_Nordic_{afraid, greet, idle, look_around, relax, run, walk}` ligger på disk, men er ikke tatt i bruk. | Silver. Mottakerens bånd: rene akkorder som går ut av stemning. Mappa stopper på MARKS. | Freeform: `horizon_figure`, `figure_near`, `road_glimpse`. INVASION fra bølge 2. |
| 7 | **Den som lyser** (Cosmic) | `cosmic`, `glimpse_cosmic` | 2,3 m, tynn, blågrønn, «stjerner inni» | Blinker vekk når den blir stirret på, går saktere i lys, går i oppløsning til lys (`AddCosmicGlow`). | `SM_Tripo_Cosmic`, `SK_Tripo_Cosmic` med `A_Cosmic_{climb, idle, jump_down, look_around, run, walk}` | Shining. Mottakerens bånd: pip i grupper som teller, så et svar. Synes i eget lys. Mappa stopper på MARKS. | Freeform: som sølvmannen, men sjeldnere (vekt 0,08). INVASION fra bølge 3. |
| 8 | **Skyggen** (shade) | `shade`, `glimpse_shadow`, gruppen `shadow` | Nesten svart, står stille langt ute | Fast forløp. Ses bare mer enn 25° ut fra blikket og over 40 m unna. | `SM_Tripo_shadow_man` farget nesten svart | Ingen mappe. Står uløst under SHADOWS (Tom 13. nov). | Freeform: `horizon_figure`, `figure_near`, `beam_figure`. |
| 9 | **Skyggemannen** | – | Mager, kullsvart hud, dype øyne. V2 har et for bredt smil. | Bare design: fryser mens han blir observert, også i periferien, i søkeren og ved zoom. Flytter seg bare usett. | [ShadowMan](../World/ShadowMan/README.md): to GLB-er fra Tripo H3.1 med ca. 1,9 M trekanter. Må retopologiseres og er uprøvd i Unreal. | Ingen mappe (som skyggen) | Bare konsept. I spillet finnes bare skyggen, som bruker modellen som stand-in. |
| 10 | **Lys og farkoster** | `dusk_orb`, `farm_lights`, `town_lights`, `response_lights`, `sky_formation`, `sky_high`, `close_pass`, `flyover`, `highway_ufo`, `landing`, `car_light`, `car_dies`, `big_night` | Lyskuler, lysklynger, høye formasjoner, skålformet farkost, landingslys | Kulene flykter når spilleren kommer nær (summingen øker). Motorveis-UFO-en følger bilen eller kommer med sheriffbil. `car_dies` gir Levelland-virkning på bilen. | `NS_S47_Orb`, `SM_TripoFleet_Saucer`. `SM_TripoFleet_Triangle` finnes bare i F10. | Ingen egen mappe. Gir CE-1 og CE-2 i feltrapporten. | Freeform, store deler av natta |
| 11 | **Fem figurer fra Tripo** (Pascagoula, Quarouble, Kelly–Hopkinsville, Flatwoods, Petare) | Ingen | Se [figurarkene](../World/AlienEncounterConcepts/README.md) | Bare profilforslag i [alienprofilene](../World/AlienAI/ALIENPROFILER.md#fem-profiler-for-tripo3d-figurene) | GLB fra H3.1 HD. Må retopologiseres. | Ikke bestemt | Bare konsept |
| – | Zet, Bigfoot, Singer | `humor` | Humorfigurer | Humorhendelser | `SM_Tripo_Zet`, `SM_Tripo_Bigfoot`, `SM_Tripo_Singer` | Ingen | Holdes utenfor skrekken, som før |

Det er fem mapper i spillet: de små, den lave (som rommer den bleke og den krypende), den høye, sølvmannen og den som lyser. Skyggen og Skyggemannen får aldri en mappe. Scenarioene under følger mappene. Den bleke, den krypende, lysene og Skyggemannen får egne scenarier fordi de bruker andre steder og andre mekanismer. De fem Tripo-figurene får korte skisser i del 4.

## 3. Scenarier, uke for uke

Faren skal stige gjennom måneden:

- **Uke 1:** lys og glimt, aldri kontakt.
- **Uke 2:** første nærkontakt med de små og den lave.
- **Uke 3:** den høye, den bleke inne i et bygg og svar fra den som lyser.
- **Uke 4:** Skyggemannen, og to farlige møter per natt.

Hvert scenario er bygget etter mønsteret i malen: varsel, spor, møte, valg, følger og morgen. Størrelse er S (data, tekst og eksisterende systemer), M (ny scenelogikk eller lyd og lys) eller L (ny modell, ny AI-regel eller nytt bygg).

### A. Kulene over antennene (lys og farkoster)

- **Vesen:** lyskulene (`dusk_orb`), med en farkost (`close_pass`) som avslutning.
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

### B. Veikanten ved ferista (den krypende)

- **Vesen:** den krypende, som er veiformen til den lave.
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

### C. Arroyoen under gruva (den lave)

- **Vesen:** den lave (krabbekroppen) på åpen mark.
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

### D. Skolegården (de små)

- **Vesen:** de små, nysgjerrige og i gruppe på 2–4.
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

### E. Mannen på varden (sølvmannen)

- **Vesen:** sølvmannen. Han kommer aldri nær og er aldri farlig.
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

### F. Vannkaret (den høye)

- **Vesen:** den høye. Venter, holder posisjonen og slår til når det åpner seg.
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

### G. Fôrlageret (den bleke, oppreist)

- **Vesen:** den bleke Pale One. Den lave «står opp» og kommer inn. Mappa er den samme (Low), men oppførselen er ny: den leter gjennom dører.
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

### H. Lys som teller (den som lyser)

- **Vesen:** den som lyser. Den vil bli forstått.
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

### I. Plaza etter siste forestilling (Skyggemannen)

- **Vesen:** Skyggemannen. Ingen mappe, og han rører aldri spilleren.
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

## 4. De fem figurene fra Tripo (konsept)

Ingen av dem finnes i spillet. Alle trenger retopologi, rigg og en avgjørelse om mappe. Forslagene følger [profilene](../World/AlienAI/ALIENPROFILER.md#fem-profiler-for-tripo3d-figurene).

| Figur | Scenarioskisse | Steder | Størrelse |
| --- | --- | --- | --- |
| Quarouble | Gjør korte målinger ved oppmålingsstikka. Pila på stikka peker tilbake mot der den står. Visirrefleks i lykta. | `stake`, `array`, `land:flat_north` | L |
| Pascagoula | Flytter en bestemt gjenstand: en pumpe eller en dunk fra verkstedet. Spilleren finner den flyttet neste dag med klomerker. | `gas` (verkstedet, `bay_door`), `feed` (lastemottaket), `trough` | L |
| Kelly–Hopkinsville | Kikker inn fra vinduer i et isolert hus. Korte kall, og ett individ bytter vindu. | `baca` (Baca-gården under østkanten), `h08`, `shack` | L |
| Flatwoods | Langsom svevende avsøking rundt et landemerke, med kragen og lyset som vendes før sveipet. | `saucer_rock`, `land:far_east`, `land:playa` | L |
| Petare | Sprang til nærmeste dekning ved nær bevegelse. Brede bare spor langs en skrent. | `land:far_east`, `land:wash_east`, `mine` | L |

Anbefaling: ta dem først etter at de fem mappene er fylt og spilt. Ellers bryter de beslutningen fra 13. november om ingen nye vesener («Crawler og tallfigure slås sammen …»). Quarouble er den letteste å prøve først, fordi den kan bruke stikka og antennene som finnes.

## 5. Samletabell

| Vesen | Scenario | Hovedsted (alternativer) | Uke / natt, klokke | Nytt arbeid |
| --- | --- | --- | --- | --- |
| Alle tre nære | Signalet ved Alderete og ukesaken (finnes) | `farm`, `barn`, `oldhouse` | Uke 1, natt 1 og 4–5 | – |
| Lys og farkoster | A. Kulene over antennene | `array` (`saro_yard`, `land:flat_north`) | Uke 1, natt 2–7, kl. 18:30–23:15 | S |
| Den krypende | B. Veikanten ved ferista | `road:cattle_guard` (`road:turnoff`, `road:pullout_south`) | Uke 1, natt 3–7, kl. 24–02 | S–M |
| Den lave | C. Arroyoen under gruva | `land:wash_mine` (`mine`, `land:wash_west`) | Uke 2, natt 8–14, fra kl. 23 | M |
| De små | D. Skolegården | `school` (`cemetery`, `h08`) | Uke 2, natt 8–12, fra kl. 22/02 | M |
| Sølvmannen | E. Mannen på varden | `cairn` (`motel`, `road:pullout_north`) | Uke 2–3, natt 8–21, fra kl. 19 | S |
| Den høye | F. Vannkaret | `tank` (`windmill`, `cemetery`) | Uke 3, natt 15–21, fra kl. 03 | M |
| Den bleke (oppreist) | G. Fôrlageret | `feed` (`sheriff`, `oldhouse`) | Uke 3–4, natt 18–24, fra kl. 01 | L |
| Den som lyser | H. Lys som teller | `land:playa` (`saucer_rock`, `array`) | Uke 3–4, natt 15–30, etter kl. 22 | M |
| Skyggemannen | I. Plaza etter siste forestilling | `cinema` (`saro`, `motel`) | Uke 4, natt 22–30, fra kl. 01 | L |
| Fem Tripo-figurer | Skisser i del 4 | Se del 4 | Etter måned 1 | L hver |

Alle steds-ID-ene finnes i [S47EventPlaces.cpp](../../../unreal/Signal47/Source/Signal47/Private/S47EventPlaces.cpp), [S47Places.cpp](../../../unreal/Signal47/Source/Signal47/Private/S47Places.cpp) eller [S47TownSites.cpp](../../../unreal/Signal47/Source/Signal47/Private/S47TownSites.cpp) (`school`, `cemetery`, `baca`). Ingen nytt sted må lages.

**Faren gjennom måneden:**

- I uke 1 er ingen av de nye scenarioene farlige. A og B er CE-1, CE-2 og glimt.
- I uke 2 har C og D hvert sitt farlige møte og deler grensen på ett per natt. E er et rolig mellomspill.
- I uke 3 kommer F og G. H er spillerens eget valg om å eskalere.
- I uke 4 er to farlige møter per natt tillatt, og I kommer i tillegg.

## 6. De tre som bør bygges først

1. **C. Arroyoen under gruva.** Den lave har flest bevistyper som bare finnes på gården. Scenariet viser spilleren at stillhetsregelen ikke gjelder for alle, og det er Freeforms viktigste lærdom i uke 2. Det er samme `FS47FarmSite` på et nytt sted. `Wash`-trekket og gruvekjeden fra Alderete finnes alt. Størrelse M.
2. **F. Vannkaret.** Den høye har mest ferdig materiale: 14 klipp, frysingen, «shh» og de sittende posene. Karet og tallyboka peker alt på stedet. Scenariet gir den tydeligste «lykta først»-vanen. Størrelse M.
3. **B. Veikanten ved ferista.** Det er billigst og fyller uke 1 med noe nytt uten å bryte farereglene. Det bruker `road_glimpse` og veispor som finnes. Størrelse S–M.

Deretter A (S) og E (S) som rolige tillegg. G og I venter på bygg og ny AI.

## 7. Åpne spørsmål til Tom

1. **Skal den bleke oppreist inn i Freeform** (G), eller holde seg i INVASION og Story? Den deler mappe med den lave. Tom bestemte 13. november at det ikke skal komme nye vesener.
2. **Skal hvert scenario være et planlagt oppdrag** som Alderete (`FS47Missions`, med peiling, rapport og $25), eller bare et tilfeldig stedsbesøk som regissøren velger når nattens vesen passer? Forslaget er oppdrag for C, F og G, og tilfeldig for A, B, E og H.
3. **Tilfeldig rekkefølge eller fast uke?** Skal vesenene komme i samme uke hver gang (lettere å balansere), eller skal frøet stokke rekkefølgen innenfor ukas fare?
4. **Skyggemannen (I):** skal han kunne gi tapt tid eller jakt, eller bare frykt? Designbibelen sier at han aldri rører spilleren.
5. **Den som lyser (H):** når spilleren har svart med lykta, skal bortføringen komme fra et av de nære vesenene, eller skal natta bare bli mer utsatt?
6. **De fem Tripo-figurene:** skal de vente til etter måned 1, og skal de få egne mapper?
7. **`LeanVisit` har ingen kaller.** Skal nattens vesen styre hvem som kommer på stedsbesøk, slik kommentaren i koden sier? Det må til hvis scenarioene skal følge nattens vesen.
