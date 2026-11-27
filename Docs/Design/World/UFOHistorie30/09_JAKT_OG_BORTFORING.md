# 09 Jakt og bortføring: spilleren som mål

**Status:** Under arbeid. Designforslag. **Gjelder:** spilleren som mål gjennom nettene 1–30. **Sist kontrollert:** 27. november 2026.

Alle bortføringer av spilleren går gjennom `FS47Taken::Gate` [K: `H/S47Taken.h:56–61`]. Sier porten nei, blir møtet en skremsel, og natta får sin lettelse [K: `:58–59`]. Regissøren og Hive kan aldri åpne porten. De kan bare holde igjen eller flytte til spilleren (FORSLAG 2.3). F10 og prøvestarter slipper forbi porten (`bForced` [K]). Det står under [Søvn, SARO og F10](#søvn-saro-og-f10).

## 1. Buen over måneden

Hierarkiet avgjør hvem som leter, hvem som gir ordren og hvem som handler ([03](03_HIERARKI_I_SPILL.md)).

| Uke | Form | Hvem leter | Hvem bestemmer | Hva spilleren merker | Topp |
|---|---|---|---|---|---|
| 1 | **Mistanke** | Dronene ser. De små titter | Ingen. Laget kartlegger | Stolen er flyttet på SARO. Dronene over antennene. Lys langt borte | Skjulet natt 5 (den høye leter, tonen) |
| 2 | **Korte møter** | Den bleke, etter at dronene har meldt | Den høye ved fartøyet | Den bleke i kanten av lyskjeglen. Dronen som lyser hvitt og går | Saucer Rock natt 9. Kirka natt 12 |
| 3 | **Aktiv leting** | Den bleke finner igjen, og lyset står over | Den høye venter ved SARO | Lyset utenfor huset. Tegnene fra bensinstasjonsmannen på deg selv | Lyset over spilleren natt 20 |
| 4 | **Omringing og henting** | Rekker av små, dronene over stedet | Den høye går rett mot spilleren natt 29 | Veier sperret, bilen omringet, Dale og Earl blir borte | Omringet natt 24. Alt er tapt natt 29 |

Mistanke, korte møter og full jakt veksler. Etter hver topp kommer en hvile (FORSLAG 2.1 C). Etter en bortføring hviler porten i natta og natta etter (under).

## 2. Hva det spilleren lærte, gjør nå

Ingen natt bruker et tegn mot spilleren før tegnet er lært.

| Lært | Når (reserve) | Brukes | Hvordan det hjelper |
|---|---|---|---|
| Radioen drukner før noe kommer (1420 og jevnt sus på walkien) | Natt 6 (Earl natt 7) | Natt 8–16 (tegnporten), 16, 17, 20 | Et forsprang før den bleke kommer |
| Tonen: lederen er her, de små stanser (bare det) | Natt 5 hørt, natt 9 forstått (natt 12, natt 15) | Natt 12, 26, 29, 30 | Et kort vindu |
| Dronen lyser hvitt og går: den bleke kommer fra den retningen | Natt 10 (hvilken som helst natt i uke 2) | Natt 11–16 (tegnporten), 19 | Bryt sikten med en gang, så kommer ikke hendene |
| Lyset står over før det går | Natt 17 (Darlene morgen 18, Dale natt 19), virker fra natt 18 | Natt 20 (første gjenkjennelse), 24, 30 | Gå til en vegg, ikke ut på åpen plass |
| Den bleke går ikke lenger når den ses (stirreregelen) | Natt 19 | Natt 23, 28 | Ikke snu ryggen til den |
| Søkket, vasket og einerkanten ved Saucer Rock | Natt 7 (slepesporet), 9 og 13 (blyantmerket på kartet) | Natt 24 | Den kjente omveien når veien er sperret |
| Lagets lys går rundt cryptidenes steder | Natt 22 (Plaza i mørkleggingen) | Natt 29 | Kinoen er et sted laget ikke går |
| Hvor lagets lys leter | Natt 25 (store natt runde 3 over vogna), natt 28 | Natt 29 | Spilleren vet hvor de er, og hvor de ikke er |

Tegnet «drukner» brukes ikke natt 29. Da er det død luft i stedet, fordi Earl er borte ([07](07_NETTER_21-30.md)).

---

## Bortføringskalenderen

Koden bestemmer når det kan skje. Historien legger seg etter det, ikke omvendt.

**Hvem tar** [K: `ES47Taker`, `H/S47Taken.h:12`]:
- **Den bleke** tar for laget ute. I dag finnes ingen egen kropp for den bleke. Terningene velger Roswell (de små). `ES47Taker::Pale` legges til med Roswell-vilkårene (35–70 min, våkner der de sto), og terningene som velger Roswell, velger Pale [NY-M, S: 10 #23]. Da holder hierarkiregelen «de små tar aldri».
- **Krabben** kommer for ting, men kan ta den som står i veien (Crab [K]).
- **Den høye** tar bare det som er sikkert (Tall, 300–420 min, våkner på feltsenga, `bHome` [K: `:28`]).
- **Cryptidene** (Shade, Grade, Ridge) tar med egne regler og egne tegn [K: `:13–20`]. De er ikke laget.

**Når porten kan si ja:**

| Netter | Lagets bortføring av spilleren | Hvorfor |
|---|---|---|
| 1–7 | Nei. Unntak: utfall E ved skjulet natt 5 | Ingen fare natt 1–4. E er Toms unntak (gren `weekcase-e`) |
| 8–16, ute til fots | Ja, men bare av den bleke og bare etter et lært tegn: radioen drukner (fra natt 8) eller dronen meldte (fra natt 11). Lyset som står over: nei | Tom 27. nov, runde 2: i uke 2 kan spilleren tas ute, varslet av et tegn de allerede har lært [NY-M, S: 10 #22, tegnporten] |
| 15–16, under tak på SARO | Ja | Varselet er lyset i vinduet, strømmen som synker og printeren. Det læres samme natt (GLANCE 7) |
| 17 | Nei for spilleren, hele natta | Natt 17 er hans. `taught:over` settes i natt og virker fra natt 18 |
| Fra 18 | Ja, ute og inne, med alle lærte tegn | Tegnene er lært |
| Etter avreisen natt 30 | Nei | `CrewAwayRefuses` [K: `:62`] |
| Taket natt 30 | Bare `TakenGlimpse`, uten tellemerke | Slutten skal ikke tas fra spilleren etter 29 netter |

**Tegnporten** [NY-M, S: 10 #22] erstatter over-porten. `Gate` slipper en bortføring av spilleren ute gjennom bare når et tegn spilleren har lært, gikk foran i samme møte. Hvert tegn har et flagg:

| Flagg | Settes | Tegnet i møtet |
|---|---|---|
| `taught:drown` | Natt 6 (eller Earl natt 7) | 1420 eller walkien drukner før den bleke kommer |
| `taught:report` | Natt 10 (eller første melding senere i uke 2) | En drone lyste hvitt og gikk, og den bleke kom fra den retningen |
| `taught:tone` | Natt 9 (eller natt 12) | Tonen. Brukes til lederens bortføringer |
| `taught:over` | Natt 17 (Darlene morgen 18, Dale natt 19). Virker fra natt 18 | Lyset står over |

- Lærenatta for et tegn tar ingen: natt 6, 9 og 10 blir skremsel eller tapt utstyr.
- Til `taught:over` virker (natt 18): `Gate` sier nei til `BeginOver` på spilleren, `figure_near` ender uten lys over (den bleke går inn i mørket, lykta blafrer), og ingen scene viser lyset stå over spilleren.
- Uten et lært tegn blir møtet en skremsel med en pris: lykta blir liggende, eller siste ramme på filmen er svart (gameplay-r2).

**Hvile** [K i dag: `s47.loop.TakenRest 4`, `P/S47Taken.cpp:67`, selvtest `:745`; NY-M, S: standard til 2, Tom 27. nov]: tatt natt T gir nei natt T og T+1. Porten er åpen igjen natt T+2. Når porten hviler, spilles nattas scene likevel, med samme varsel og ruter, men lyset slipper til slutt. Det er lettelsen. Hvilen stenger bare bortføringen. Filmen kan tas, og utstyr kan bli liggende.

| Tatt natt | Porten åpen igjen | Netter i historien som da blir skremsel |
|---|---|---|
| 5 (E) | 7 | Ingen (7 er stengt uansett) |
| 11–14 (ute) | T+2 | Natta etter (oftest en rolig natt) |
| 15 | 17 | Ingen (17 er stengt for spilleren uansett) |
| 18 | 20 | Ingen |
| 20 | 22 | 21 (rolig natt) |
| 23 | 25 | 24 |
| 24 | 26 | 25 (rolig natt) |
| 26 | 28 | 27 (rolig natt) |
| 28 | 30 | 29 |

**Tredje gang** [K: `FS47Predecessor::TakenTooOften = 3`, `P/S47Predecessor.cpp:186`, `:914`; `s47.loop.LastStretchOut 1`, `P/S47Taken.cpp:81`]:
- Den tredje bortføringen gir utfallet Gone **morgenen etter**, ikke dag 30. En ny operatør tar over. Reprieve («Not yet») gir nettene tilbake [D: GAME_BIBLE].
- Den tredje kan bare skje ute, aldri under tak eller på SARO.
- Det må kunne leses før det skjer. Hver bortføring gir et nytt blyantmerke på **dørkarmen inn til kontrollrommet på SARO**, der spilleren går forbi hver natt (T8, [10 #13](10_KONTROLL.md#nye-mekanikker-og-nytt-innhold)). Reyes' tre merker står på linjehyttas dørkarm. Spilleren ser begge tellingene og kan sammenligne. Etter den andre sier Dale: «Twice now. He had three.» [F, ny tekst].

---

## Varseltrinnet: når de merker deg

Ett sansespråk for hele laget [NY-M, M: 10 #27]. Hver figur har sin regel for hva den ser, men alle går gjennom de samme tre trinnene:

| Trinn | Hva spilleren ser og hører | Hva spilleren kan gjøre |
|---|---|---|
| **Rolig** | Figuren arbeider eller går sin rute | Se, fotografere på avstand |
| **Merket** | Hodet snur, et kort stillstand. En kort lyd per figur: de små et tørt klikk, den bleke et pust, den høye **stillhetsfallet** (romlyden faller bort, og spilleren hører sin egen pust), krabben skrangel, dronen et sus som skifter tone | Fryse, slå av lykta, bryte sikt. Stille og ute av lyset en liten stund faller den tilbake til rolig |
| **Leter** | Går til siste sted spilleren var synlig, leter i en ring, gir opp | Gå en annen vei. Kaste en ting for å lokke |

- **Lys og bevegelse ses.** Løping, motor, startforsøk og kastede ting høres. **Blitsen ses av alle.**
- Dronen som merker, melder: den lyser hvitt og går i rett linje mot horisonten. Brytes sikten med en gang, melder den ikke ([05](05_NETTER_01-10.md#natt-10-øynene-melder)).
- **Tre lyder, tre betydninger.** Tonen betyr bare «lederen er her, de små stanser». Stillhetsfallet betyr «den høye har merket deg». Walkien har bare én betydning: et jevnt sus betyr at radioen drukner. Walkien knitrer ikke ved «merket» [NY-I, S: lyddesign, 10 #32].
- Bilen er ikke fri. Motor og frontlys høres og ses som alt annet. Mens bilen kjører, kan ingen bortføring skje [K: `P/S47Taken.cpp:181`, `:204`, `bDriving`].
- Feltguiden får én side første gang spilleren ser «merket».
- Søket logges for spilletesten: `S47: search: <figur> from <sett/hørt/blits> at <m>` [NY-M, S: 10 #14].

## Valgt: hva laget vet om deg

Trinnene i [03](03_HIERARKI_I_SPILL.md#4-hvordan-atferden-endrer-seg-med-det-spilleren-har-gjort) får hvert sitt faste, synlige tegn [NY-M, S–M: 10 #28]:

| Trinn | Tegnet spilleren kan se | Hva det gir |
|---|---|---|
| **1 Sett** | Dronene står over bilen på tunet i skumringen | De små titter inn. Dronene ses der spilleren pleier å være |
| **2 Valgt** | Dashklokka går foran stasjonsklokka, og avviket vokser for hver natt | `Refind` oftere. Lyset kan stå over spilleren (fra natt 17) |
| **3 Sikker** | SARO er forstyrret ved hver retur. Den bleke står i kanten av antennefeltet hver natt | Den høye venter ved SARO. Ruter blir avskåret oftere |

**Ned igjen:** to netter uten å bli merket gir ett trinn ned. Å sende originalene med ROUTING 7 dag 16 gir også ett trinn ned. Aldri under 1 etter natt 15. Det gir spilleren et ekte valg: holde seg usett to netter, eller presse på for bedre bevis og ta et høyere trinn.

**Nedgangen synes.** Tegnet går tilbake den morgenen trinnet synker, og notatboka får en NOW-rad [NY-M, S: 10 #28]:

| Ned fra | Det spilleren ser | NOW-raden |
|---|---|---|
| 3 til 2 | SARO er urørt ved retur. Feltkanten er tom | «NOW: the field edge is empty.» |
| 2 til 1 | Dashklokka går likt med stasjonsklokka igjen | «NOW: the dash clock agrees again.» |
| 1 til 0 (bare før natt 15) | Ingen droner over bilen i skumringen | «NOW: no lights over the truck.» |

## Opptrappingsstigen

Samme figur skal aldri skremme likt to ganger [NY-M, S: 10 #27, stigen som data]. Hver gjentakelse endrer én ting:

- **Den bleke:** (1) i kanten av lykta, går når den ses (natt 8, 10); (2) på andre siden av bilen (13); (3) raker grusen og snur seg for lyd (18); (4) går ikke når den ses, står stille, stirreregelen, første gang med en ny lyd: pusten stopper (19); (5) står der spilleren var forrige natt (28).
- **Dronene:** over skålene (uke 1), over hovedbygget (14), over bilen (19), over stedet de leter (24).

## Søvn, SARO og F10

[NY-M, S–M: 10 #30]

- **Søvn natt 1–14** er trygg. Nattas ledehendelse vekker spilleren (`s47.tension.WakeForBeat`, høyst to ganger, TOM-1127-18). Toasten: «You wake. Outside, the drives are running.»
- **Søvn fra natt 15** på SARO er et sjansespill: lyset i vinduet kan komme til den som sover. Spilleren vekkes med 20–40 s, som natt 15.
- **En natt uten logg på OPS** koster standing.
- **Tre netter inne på rad i uke 3–4:** neste farlige møte kommer på SARO.
- **Bli på SARO hele måneden:** historien går fram, men uten bevis. Ward vurderer det som finnes, og det blir utfallet [K: brevets telling].
- **F10-hopp** til natt N kjører `carry` for hver hoppet natt (bensinstasjonsmannen borte etter 17, nøkkelen etter 21, skålen på 026 etter 26) og logger hvilke flagg som ble satt. F10-`Vanish` blokkeres nettene 10–16, så natt 17 ikke kan ødelegges.
- **Continue midt i en scene ute:** ute lagres ingenting. Spilleren starter på SARO med samme frø, og scenen kan komme igjen samme natt hvis vinduet er åpent.

---

## Lyset utenfor huset

**Natt 15, SARO.** Midtpunktet. Første natt der hjemmet ikke er trygt.

- **Utløser:** planlagt. På vei hjem følger lyset bilen som før, men ved porten snur det ikke ([06](06_NETTER_11-20.md)). Første gang spilleren er inne på SARO etter 02. Porten kan si ja under tak fra natt 15 [D].
- **Varsel:**
  - Strømmen synker (lysrørene summer lavere).
  - Printeren skriver én linje av seg selv (`printer_line` [K]).
  - Et lys står stille utenfor kontrollromsvinduet i 20 s og flytter seg til neste vindu.
  - GLANCE 7: servicedøra står åpen i enden av gangen. Spilleren så natt 14 at låsen var slitt.
- **Hvordan de søker:**
  - Den høye står på tunet og holder posisjon. Den venter på en åpning [K: ALIENPROFILER]. Tonen kommer når den kommer.
  - Lyset går fra vindu til vindu. Det er dronene, øynene. Når tonen kommer, stanser de ved vinduene i 4–6 s. Det er reserven for tegnet fra natt 9 og 12.
  - Ser et vindu spilleren, går den høye mot den døra.
- **Fluktruter og siktbrudd:**
  - Kontrollrommet → arkivet → gangen → servicedøra → ut. Eller kontrollrommet → gangen → hoveddøra → bilen.
  - Pulten og arkivbordet gir skjul [K: `H/S47Hide.h`].
  - Lyset av og stillhet: den høye går etter 3–5 min.
- **Hvis den åpenbare veien er sperret:** står den høye ved hoveddøra, er servicedøra ut mot antennene veien, og omvendt. Begge går til bilen.
- **Følger:**
  - Stille: om morgenen er en stol flyttet og et skap åpent [K: `H/S47SaroDisturbed.h`].
  - Oppdaget: et dørbesøk med håndtaket som prøves. Spilleren holder døra med E [K: `H/S47DoorVisit.h`].
  - Bortført: tapt tid. Spilleren våkner på feltsenga [K: `bHome`]. Første eller andre merke på dørkarmen.
- **Hvorfor det virker:** SARO har vært trygt i to uker, og spilleren har sett lyset snu ved porten. Nå ser de regelen brytes. Det er Resident Evils trygge rom som slutter å være trygt (FORSLAG kilder).

---

## Jakt i einerkanten etter UFO-bildet

**Natt 9, Saucer Rock.** Scenen står i [08](08_NOKKELSCENER.md#scene-2-fotografere-et-landet-fartøy). Her står jakten.

- **Utløser:**
  - Blitsen ved fartøyet gir jakt straks [K: `H/S47CameraKit.h:19–22`].
  - Uten blits: spilleren reiser seg, lyser eller løper innen 60 m.
- **Varsel:** den lille merker spilleren: hodet snur, et tørt klikk, 1 s stillstand før den går [K: ALIENPROFILER Roswell; NY-M: 10 #27].
- **Hvordan de søker:**
  - Den lille går til stedet spilleren sist var synlig og leter i en ring [K: `H/S47FieldChase.h`].
  - Hører den en gjenstand som faller, går den dit [K: `S47Noise`].
  - Gir opp etter et minutt.
  - Den høye følger ikke. Den går inn i fartøyet, og det letter.
- **Fluktruter og siktbrudd:**
  - Søkket tilbake til bilen.
  - Einerkanten mot vest, der sikten brytes etter 20 m.
  - Vasket mot gruva (slepesporet fra natt 7).
- **Hvis den åpenbare veien er sperret:** står den lille i munningen av søkket, går spilleren langs einerkanten og rundt knausen.
- **Følger:**
  - Unnslapp med bildet: valgt (trinn 2). Natt 10 melder dronene.
  - Nådd av den lille: ingen bortføring (de små tar aldri, og tonen læres i natt). Den lille river kameraet ut av hånda og slipper det i søkket. Filmen hentes om dagen [F].
- **Lærdom:** de leter der de sist så deg, ikke der du er. Det gjelder resten av måneden.

---

## Vitnet blir neste mål

**Natt 19.** Dagen etter posten. Hvile, men tegnene som kom hos bensinstasjonsmannen, kommer nå hos spilleren.

- **Utløser:** spilleren er valgt (trinn 2). Det skjer når spilleren:
  - så bensinstasjonsmannen bli tatt med sikt,
  - fotograferte den bleke,
  - eller kjørte inn under taket natt 17.

  Ellers kommer det fra Hives minne av alt spilleren har gjort (trinn 2 nås på SARO også, [03](03_HIERARKI_I_SPILL.md#4-hvordan-atferden-endrer-seg-med-det-spilleren-har-gjort)).
- **Varsel** (de samme som han hadde):
  - dashklokka går foran stasjonsklokka (trinn 2 sitt tegn),
  - 1420 drukner,
  - hundene på Alderete tier,
  - en drone står over bilen på tunet (trinn 1 sitt tegn).
- **Hvordan de søker:** den bleke står i kanten av antennefeltet og ser mot hovedbygget. I natt går den ikke når den ses. Den står stille (stigen, trinn 3).
- **Dale ringer 03:10** uten oppdrag (03:10 er et bevisst motiv: Dales time, da Reyes ringte ham siste gang, [07](07_NETTER_21-30.md#natt-27-båndet)): «Read me the sky. What do you see.» Spilleren går til vinduet. «Good. Nothing is good.» Han blir på linja ett minutt til [F, 10 #19]. Har spilleren ikke sett natt 17 eller hørt Darlene: «The light stood over him first. A long time. He walked out to it.» Det setter `taught:over`.
- **Fluktruter:** ikke nødvendig i natt. Det er forberedelse: lyset av, dørene låst, permen flyttet, og sabotasjen i feltet repareres før mørket (flyttet hit fra natt 16).
- **Følger:** forberedelsen virker natt 20, og spilleren ser at den virker, også den som blir inne: låst dør gjør at håndtaket ikke rører seg, ulåst dør prøves én gang. Lys av gjør at lyset går forbi vinduet.
- **Hvorfor det virker:** spilleren kjenner tegnene fordi de så dem i går hos en annen. Det er Toms regel 1.

---

## Lyset over spilleren

**Natt 20.** Første konkrete forsøk. Samme fenomen som tok bensinstasjonsmannen.

- **Utløser:**
  - Spilleren er ute til fots etter 22, eller på SARO-tunet etter 02.
  - Porten sier ja (natt 20, ute eller under tak), med mindre den hviler etter natt 18.
- **Varsel:**
  - Lyset står stille 15–20 m over bakken et stykke foran spilleren.
  - Det lyser ikke ned. Det står bare, svakt, lenge nok til å lese og gå [K: `H/S47Taken.h:52–55`].
  - Radioen er borte. Sirissene er borte.
  - **Ingen GLANCE.** Spilleren må kjenne det igjen fra natt 17.
- **Hvordan de søker:**
  - Etter 20 s begynner lyset å gå mot spilleren [K].
  - Den bleke står ved siste sted spilleren var synlig.
  - Lyset følger spilleren, ikke stedet.
- **Fluktruter og siktbrudd:** vei ut er avstand, en vegg eller å vente det ut [K: `H/S47Taken.h:53–54`].
  - Til en vegg: låven, linjehytta, et skap i antennefeltet. Ikke ut på åpen plass, slik han gjorde.
  - Til bilen: den starter ikke de første 10 s når lyset står over den [F].
  - Under tak og stille.
- **Hvis den åpenbare veien er sperret:** står lyset mellom spilleren og bilen, er nærmeste vegg veien. Hvert sted spilleren kan være natt 20, har en vegg innen 40 m [F: rutekontroll per sted].
- **Inne hele natta:** ingen ny beleiring. Lyset står over bilen på tunet en lang stund. Dashklokka stopper. Spilleren ser det fra vinduet. Er døra ulåst, prøves håndtaket én gang (kort dørbesøk). Er den låst, rører håndtaket seg ikke, og spilleren ser at forberedelsen natt 19 virket.
- **Følger:**
  - Lykkes: lyset går. Et rundt merke i grusen, og geigertelleren tikker der.
  - For sent: bortføring, se under.
  - *Glipp (kommer én gang igjen):* neste natt spilleren er ute til fots, til og med natt 24, står lyset over dem der nærmeste vegg er lenger unna [NY-M, M: 10 #31].
- **Hva spilleren lærte som vitne:**
  - Han gikk ut på det åpne og ble tatt.
  - Lyset sto over ham før det tok.
  - Den bleke ventet i mørket.

  Alt dette er sant nå også.

---

## Et hull i hukommelsen

**Hver bortføring, og en fortalt variant natt 23.** Tapt tid er allerede bygget [K].

- **Hva som finnes:**
  - Klokka går fram én gang. `SafeAt` er «Last time I am sure of» [K: `H/S47Taken.h:47`].
  - Hvem som tar, bestemmer hvor lenge og hvor spilleren våkner [K: `H/S47Taken.h:13–31`, `H/S47TakenWake.h`]: kirkegården, et bakrom i byen, rom 6, feltsenga eller der de sto.
  - Én ekstra ramme på neste film, eller en drøm [K: `H/S47TakenGlimpse.h`].
  - Utstyr kan bli liggende [K: `Leaves`].
- **Det historien legger til [F]:**
  1. **Lappen i egen hånd.** Ved oppvåkning står en linje i notatboka spilleren ikke husker å ha skrevet: tiden de mistet, i minutter. Idéen finnes i lost-nights-koden (webkode, ikke kontrollert for Freeform) [D: `H/S47LostNights.h`] og i FORSLAG natt 15.
  2. **Tellingen fortsetter.** Hver bortføring gir linjehyttas dørkarm et nytt merke (T8). Reyes' telling stoppet på tre. Etter den andre sier Dale: «Twice now. He had three.»
  3. **Klokkene er uenige.** Dashklokka, stasjonsklokka og arrayets logg viser hver sin tid (Hill-motivet). Gapet måles, det forklares ikke (GAME_BIBLE regel 6).
- **Natt 23:**
  - Blir spilleren tatt på SARO, våkner de ved OPS-pulten.
  - Lappen sier: «04:12. Binder open. I did not open it.» [F, ny tekst]
  - Permen er åpen, og én lomme er tom.
- **Følger:** ingen ny jakt ved oppvåkning (GAME_BIBLE regel 7). Porten hviler i natta og natta etter. Et nytt merke på dørkarmen inn til kontrollrommet. Den tredje gir Gone morgenen etter ([kalenderen](#bortføringskalenderen)).

---

## Omringet: veien hjem er sperret

**Natt 24, Saucer Rock og ferista.** Det samme området som natt 9 og 13. Nå leter de der. Det er tredje og siste gang stedet brukes.

- **Utløser:** spilleren er ved Saucer Rock etter mørket. Uke 4 ute: fullt fra mørket [K]. Mange kommer for å hente det krabben tok natt 23, som ligger i landingsringen ([07](07_NETTER_21-30.md)).
- **Varsel:**
  - Dronene går linjer lavt over flaten («over stedet» [K: ALIEN_AGENDA uke 4]).
  - Kuene står i veien ved ferista. Ikke i ring, men i en rekke, alle hoder mot bilen.
  - Radioen drukner. Bakspeilet blir lyst: bak bilen, over veien, står et lys stille (lært natt 17).
- **Hvordan de søker:**
  - To små går i en rekke over flaten med lys foran seg [K: SCENEFORSLAG «Lyset leter over tunet»].
  - Lyset bak bilen begynner etter en stund å gå mot den.
- **Bilen dør ikke.** Den er omringet: kveg foran, lys bak. Motoren går, frontlysene står på. Spilleren må forlate den. Det er en annen død enn natt 5.
- **Fluktruter og siktbrudd:**
  - Ferista er sperret av kveget.
  - **Den kjente omveien:** vasket mot gruva (natt 7, 9 og 13), så linjehytta med to dører, så veien til fots.
  - Søkket og einerkanten bryter sikten der spilleren lærte det natt 9.
  - Lyset kan stå over spilleren på flaten (lært natt 17). Veggen er linjehytta.
- **Hvis den åpenbare veien er sperret:** det er hele scenen. Bilen er ikke veien. Terrenget er det.
- **Følger:**
  - Hjem til fots med bildene. Bilen står ved ferista om morgenen med døra åpen og motoren kald. Den hentes om dagen (koster tid).
  - For sent: bortføring, og spilleren våkner der de sto.
- **Hvorfor det virker:** Toms regel 2. Rolige timer ga tid til å lære stedet. Nå har kunnskapen verdi.

---

## Alt er tapt (natt 29)

**Natt 29.** Lederen er sikker. Spilleren står alene.

- **Utløser:** natt 29 for alle. Trinn 3 gjør det tettere.
- **Varsel:** ingen radio. Earl går til død luft kl. 22:40, ikke bærebølge [NY-M, S: 10 #38]. Dale forsvinner midt i en setning kl. 02:00 (ikke et walkiesignal, han er bare borte). På vei ut gjennom byen er alt mørkt. Bare Plaza-kinoen lyser, og lagets lys går rundt den. Spilleren ser det fra veien før de kommer til Tafoya Flat.
- **Hvordan de søker:**
  - Ved vogna (1947-stedet): frontlysene på vogn 23 går på av seg selv når spilleren er 40 m unna. Tonen kommer bak spilleren, nær.
  - Den høye går ut av mørket bak vogna. Den går, løper aldri. Det er første gang den går rett mot spilleren i det åpne. Den går mot siste sikre sted og venter der.
  - Den bleke går foran og finner igjen.
  - De små holder linjene ute. Når den høye snur seg, stanser de (natt 9 og 26). Det gir vinduet.
- **Fluktruter og siktbrudd:**
  - Ved vogna: tilbake samme vei er sperret av den høye, så spilleren går rundt. Tilfluktet ved vogna er linjehytta (to dører) eller bilen. Valget er **bildet, eller bilen**.
  - På SARO: rundløypa og antennefeltets serviceveier.
- **Hvis den åpenbare veien er sperret i byen:** Plaza-kinoen med Skyggemannen er tilfluktsstedet natt 29 for den som er i byen [F, avklart med Tom 27. nov]. Laget går ikke dit (lært natt 22). Fra vogna er kinoen for langt til fots. Sidedøra står åpen natt 29, og Skyggemannen kommer tidligst 03:00 [NY-M, S: 10 #37]. Etter det har kinoen sin egen fare og kan selv gi tapt tid [K: `H/S47ShadowMan.h`].
- **Følger:** spilleren som kommer hjem, har bildet av vogna i frontlyset med skikkelsen. Ingen tap som avgjør slutten (Tom 25. nov), men en bortføring her kan være den tredje.

---

## Regler som gjelder alle scenene

1. Før kontakt finnes et sansbart varsel og en gjennomførbar retrett [D: GAME_BIBLE regel 1].
2. Høyst ett farlig møte per natt til og med natt 21, to fra natt 22 [D]. En «topp» (spenning) er noe annet: to topper er lov fra uke 3, med 30 min hvile.
3. Ingen allvitende sporing. Figurene vet bare det de så eller hørte [K: `H/S47Observe.h`].
4. Hver flukt har to ruter som går begge veier (AGENTS-regelen).
5. Bilen er trygg mens den kjører [K: `P/S47Taken.cpp:181`, `:204`]. Den kan dø eller bli omringet, men den tar aldri.
6. Etter en bortføring hviler porten i natta og natta etter [K: `s47.loop.TakenRest`, standard fra 4 til 2, Tom 27. nov].
7. Ingen bortføring på et tegn spilleren ikke har lært (tegnporten).
8. Det farligste står alltid i kanten av lyset, aldri midt i det.

---

## Tall for byggerne

Tallene under er for dem som bygger og prøver. De står aldri på skjermen, og nattekstene i 05–07 lærer bare regelen, ikke tallet. Ett tall per regel; endres et tall, endres det her.

| Regel | Tall | Brukes |
|---|---|---|
| Merket faller tilbake til rolig | 4–6 s stille og ute av lyset | Alle figurer |
| Tonen: de små stanser | 4–6 s | 9, 12, 15, 26, 29, 30 |
| Lederen avbryter en liten som jakter | Innen 40 m | 03 regel 6 |
| Dronen melder | Hvit i 3 s, så rett linje; den bleke kommer 5–10 min etter | 10, 11–16, 19 |
| Dronene ved antennene viker | Ca. 7 m | 3 |
| Radioen drukner | Bærebølge 6–8 s, 20–40 s før noe kommer | 6, 8–16, 16, 17, 20 |
| Blitsen lader ikke nær fartøyet | Innen 30 m | 9, 30 |
| Skjulet: bilen er vei ut | Leteren over 40 m unna og 20 s stille, uansett etter 5 min | 5, 7 (reserven) |
| Den høye leter ved skjulet | 90 s eller fire sjekker (reserven natt 7: 150 s) | 5, 7 |
| Den bleke leter etter oppdaget | 60 s | 8 |
| Lyset står over før det går | 20 s, går etter 60–90 s | 17, 20, 24 |
| Bilen starter ikke under lyset | 10 s | 20 |
| Vegg innen rekkevidde | Innen 40 m på hvert sted natt 20 | 20 |
| Lyset i vinduet natt 15 | 20 s per vindu; den høye går etter 3–5 min i mørke og stillhet | 15 |
| Vekking fra søvn fra natt 15 | 20–40 s varsel | 15– |
| «Noen har vært her» | Retur etter minst 20 min borte | 3 |
| Stirreregelen | Aldri nærmere enn 5 m | 19– |
| Hvile etter bortføring | Natt T og T+1 | Alle |
| Valgt ned | To netter uten å bli merket | Alle |
| Ringen kjøles | Varm til 05:00 | 6 |
| Store natt-vinduet | 02:06–03:36 (runde 1 natt 13 i skumringen, runde 2 natt 16 kl. 23:40) | 2/3, 13, 16, 25 |

