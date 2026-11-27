# 09 Jakt og bortføring: spilleren som mål

**Status:** Under arbeid. Designforslag. **Gjelder:** spilleren som mål gjennom nettene 1–30. **Sist kontrollert:** 27. november 2026.

Alle bortføringer av spilleren går gjennom `FS47Taken::Gate` [K: `H/S47Taken.h:56–61`]. Sier porten nei, blir møtet en skremsel, og natta får sin lettelse [K: `:58–59`]. Regissøren og Hive kan aldri åpne porten. De kan bare holde igjen eller flytte til spilleren (FORSLAG 2.3).

## 1. Buen over måneden

Hierarkiet avgjør hvem som leter, hvem som gir ordren og hvem som handler ([03](03_HIERARKI_I_SPILL.md)).

| Uke | Form | Hvem leter | Hvem bestemmer | Hva spilleren merker | Topp |
|---|---|---|---|---|---|
| 1 | **Mistanke** | Dronene ser. De små titter | Ingen. Laget kartlegger | Ting er flyttet på SARO. Dronene over antennene. Lys langt borte | Skjulet natt 5 (den høye leter, tar ikke) |
| 2 | **Korte møter** | Den bleke, etter at dronene har sett | Den høye ved fartøyet | Den bleke i kanten av lyskjeglen. `figure_near` står nærmere hver gang | Jakt i einerkanten natt 9. Kirka natt 12 |
| 3 | **Aktiv leting** | Den bleke finner igjen, og lyset står over | Den høye venter ved SARO | Lyset utenfor huset. Tegnene fra betjenten på deg selv | Lyset over spilleren natt 20 |
| 4 | **Avskjæring og henting** | Rekker av små, dronene over stedet | Den høye jakter selv natt 29 | Veier sperret, bilen dør, observatøren nærmere | Avskåret natt 24. Full jakt natt 29 |

Mistanke, korte møter og full jakt veksler. Etter hver topp kommer en hvile (FORSLAG 2.1 C). Natta etter en bortføring holder laget seg lavt [K: HIVE].

## 2. Hva det spilleren lærte, gjør nå

| Lært | Når | Brukes | Hvordan det hjelper |
|---|---|---|---|
| Radioen drukner før noe kommer | Natt 6 | Natt 17, 20, 29 | 20–40 s forsprang |
| Dronene ser, så kommer den bleke | Natt 10 | Natt 19, 23, 24 | Unngå øynene, så slipper man hendene |
| De små stanser når lederen kommer | Natt 9, 12 | Natt 26, 29 | Et vindu på 4–6 s |
| Lyset står over før det går | Natt 17 | Natt 20, 24, 30 | Gå til en vegg, ikke ut på åpen plass |
| Søkket, vasket og einerkanten ved Saucer Rock | Natt 9, 21 | Natt 24 | Den kjente omveien når veien er sperret |
| Hvor lagets lys leter | Natt 28 | Natt 29 | Spilleren vet hvor de er, og hvor de ikke er |

---

## Lyset utenfor huset

**Natt 15, SARO.** Midtpunktet. Første natt der hjemmet ikke er trygt.

- **Utløser:** planlagt. Første gang spilleren er inne på SARO etter 02 natt 15. Gate kan si ja under tak fra natt 15 [D].
- **Varsel:**
  - Strømmen synker (lysrørene summer lavere).
  - Printeren skriver én linje av seg selv (`printer_line` [K]).
  - Et lys står stille utenfor kontrollromsvinduet i 20 s og flytter seg til neste vindu.
  - GLANCE 7: servicedøra står åpen i enden av gangen.
- **Hvordan de søker:**
  - Den høye står på tunet og holder posisjon. Den venter på en åpning [K: ALIENPROFILER].
  - Lyset går fra vindu til vindu: det er dronene, øynene.
  - Ser et vindu spilleren, går den høye mot den døra.
- **Fluktruter og siktbrudd:**
  - Kontrollrommet → arkivet → gangen → servicedøra → ut. Eller kontrollrommet → gangen → hoveddøra → bilen.
  - Pulten og arkivbordet gir skjul [K: `H/S47Hide.h`].
  - Lyset av og stillhet: den høye går etter 3–5 min.
- **Hvis den åpenbare veien er sperret:** står den høye ved hoveddøra, er servicedøra ut mot antennene veien, og omvendt. Begge går til bilen.
- **Følger:**
  - Stille: om morgenen er en stol flyttet og et skap åpent [K: `H/S47SaroDisturbed.h`].
  - Oppdaget: et dørbesøk med håndtaket som prøves. Spilleren holder døra med E [K: `H/S47DoorVisit.h`].
  - Bortført: tapt tid. Spilleren våkner på feltsenga [K: `bHome`].
- **Hvorfor det virker:** SARO har vært trygt i to uker. Det er Resident Evils trygge rom som slutter å være trygt (FORSLAG kilder). Spilleren vet at hjemmet har to utganger. Nå trenger de dem.

---

## Jakt i einerkanten etter UFO-bildet

**Natt 9, Saucer Rock.** Scenen står i [08](08_NOKKELSCENER.md#scene-2-fotografere-et-landet-fartøy). Her står jakten.

- **Utløser:**
  - Blitsen ved fartøyet gir jakt straks [K: `H/S47CameraKit.h:19–22`].
  - Uten blits: spilleren reiser seg, lyser eller løper innen 60 m.
- **Varsel:** den lille snur seg mot spilleren og står stille 1 s før den går. Det er tydelig hodevending [K: ALIENPROFILER Roswell].
- **Hvordan de søker:**
  - Den lille går til stedet spilleren sist var synlig og leter i en ring [K: `H/S47FieldChase.h`].
  - Hører den en gjenstand som faller, går den dit [K: `S47Noise`].
  - Gir opp etter et minutt.
  - Den høye følger ikke. Den går inn i fartøyet, og det letter.
- **Fluktruter og siktbrudd:**
  - Søkket tilbake til bilen.
  - Einerkanten mot vest, der sikten brytes etter 20 m.
  - Vasket mot gruva.
- **Hvis den åpenbare veien er sperret:** står den lille i munningen av søkket, går spilleren langs einerkanten og rundt knausen.
- **Følger:**
  - Unnslapp med bildet: valgt (trinn 2). Natt 10 kommer den bleke.
  - Bortført: kameraet blir liggende på flaten (`Leaves` [K]). Filmen hentes om dagen.
- **Lærdom:** de leter der de sist så deg, ikke der du er. Det gjelder resten av måneden.

---

## Vitnet blir neste mål

**Natt 19.** Dagen etter posten. Hvile, men tegnene som kom hos betjenten, kommer nå hos spilleren.

- **Utløser:** spilleren er valgt. Det skjer når spilleren:
  - så betjenten bli tatt med sikt,
  - fotograferte den bleke,
  - eller hjalp ham.

  Ellers kommer det fra Hives minne av alt spilleren har gjort (trinn 2 nås på SARO også, [03](03_HIERARKI_I_SPILL.md#4-hvordan-atferden-endrer-seg-med-det-spilleren-har-gjort)).
- **Varsel** (de samme som betjenten hadde):
  - dashklokka går foran stasjonsklokka
  - 1420 drukner
  - hundene på Alderete tier
  - en drone står over bilen på tunet
- **Hvordan de søker:** den bleke står i kanten av antennefeltet og ser mot hovedbygget. Den går når den ses. I natt bare ser den.
- **Fluktruter:** ikke nødvendig i natt. Det er forberedelse: velg hvor natta skal tilbringes, slå av lyset, lukk dørene, flytt permen.
- **Følger:** neste natt er forsøket. Den som har forberedt seg, har bedre kort.
- **Hvorfor det virker:** spilleren kjenner tegnene fordi de så dem i går hos en annen. Det er Toms regel 1.

---

## Lyset over spilleren

**Natt 20.** Første konkrete forsøk. Samme fenomen som tok betjenten.

- **Utløser:**
  - Spilleren er ute til fots etter 22, eller på SARO-tunet etter 02.
  - Gate sier ja (natt 20, ute eller under tak [D]).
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
  - Til en vegg: låven, linjehytta, et skap i antennefeltet. Ikke ut på åpen plass, slik betjenten gjorde.
  - Til bilen: den starter ikke de første 10 s når lyset står over den [F].
  - Under tak og stille.
- **Hvis den åpenbare veien er sperret:** står lyset mellom spilleren og bilen, er nærmeste vegg veien. Hvert sted spilleren kan være natt 20, har en vegg innen 40 m [F: rutekontroll per sted].
- **Følger:**
  - Lykkes: lyset går etter 60–90 s. Det blir et rundt merke i grusen, og geigertelleren tikker der.
  - For sent: bortføring. Se under.
- **Hva spilleren lærte som vitne:**
  - Betjenten gikk ut på det åpne og ble tatt.
  - Lyset sto over ham før det tok.
  - Den bleke ventet i mørket.

  Alt dette er sant nå også.

---

## Et hull i hukommelsen

**Hver bortføring, og en fortalt variant natt 23.** Passer det som finnes: tapt tid er allerede bygget [K].

- **Hva som finnes:**
  - Klokka går fram én gang. `SafeAt` er «Last time I am sure of» [K: `H/S47Taken.h:47`].
  - Hvem som tar, bestemmer hvor lenge og hvor spilleren våkner [K: `H/S47Taken.h:13–31`, `H/S47TakenWake.h`]: kirkegården, et bakrom i byen, rom 6, feltsenga eller der de sto.
  - Én ekstra ramme på neste film, eller en drøm [K: `H/S47TakenGlimpse.h`].
  - Utstyr kan bli liggende [K: `Leaves`].
- **Det historien legger til [F]:**
  1. **Lappen i egen hånd.** Ved oppvåkning står en linje i notatboka spilleren ikke husker å ha skrevet. Det er tiden spilleren mistet, i minutter. Den finnes som idé i lost-nights-koden («the minutes they lost, which they do not remember writing» [K: `H/S47LostNights.h`]) og i FORSLAG natt 15.
  2. **Tellingen fortsetter.** Ved hver bortføring får linjehyttas dørkarm et nytt merke (T8). Reyes' telling stoppet på tre. Spillerens telling er synlig neste gang de kommer dit.
  3. **Klokkene er uenige.** Dashklokka, stasjonsklokka og arrayets logg viser hver sin tid (Hill-motivet). Gapet måles, det forklares ikke (GAME_BIBLE regel 6).
- **Natt 23:**
  - Blir spilleren tatt på SARO, våkner de ved OPS-pulten.
  - Lappen sier: «04:12. Binder open. I did not open it.» [F, ny tekst]
  - Permen er åpen, og én lomme er tom.
- **Følger:** ingen ny jakt ved oppvåkning (GAME_BIBLE regel 7). Den neste natta er rolig. Etter tre bortføringer er utfallet Gone [K].

---

## Avskåret: veien hjem er sperret

**Natt 24, Saucer Rock og ferista.** Det samme området som natt 9 og 21. Nå leter de der.

- **Utløser:** spilleren er ved Saucer Rock etter mørket. Uke 4 ute: fullt fra mørket [K].
- **Varsel:**
  - Dronene går linjer lavt over flaten («over stedet» [K: ALIEN_AGENDA uke 4]).
  - Kuene står i veien ved ferista. De er ikke i ring, men i en rekke.
- **Hvordan de søker:**
  - To små går i en rekke over flaten med lys foran seg [K: SCENEFORSLAG «Lyset leter over tunet»].
  - Krabben står på ferista.
  - Den bleke venter ved bilen.
- **Fluktruter og siktbrudd:**
  - Ferista er sperret: krabben og kveget, og motoren dør (`car_dies` [K]).
  - **Den kjente omveien:** vasket mot gruva (natt 9), så linjehytta med to dører, så veien til fots.
  - Spilleren som lærte søkket og einerkanten natt 21, vet hvor sikten brytes.
- **Hvis den åpenbare veien er sperret:** det er hele scenen. Bilen er ikke veien. Terrenget er det.
- **Følger:**
  - Hjem til fots med bildene. Bilen hentes om dagen (koster tid).
  - For sent: bortføring, og spilleren våkner der de sto.
- **Hvorfor det virker:** Toms regel 2. En rolig natt ga tid til å lære stedet. Nå har kunnskapen verdi.

---

## Full jakt (natt 29)

**Natt 29.** Lederen er sikker. Den høye jakter selv for første gang.

- **Utløser:** trinn 3. Spilleren har stått på varden etter rom 6 (natt 28), eller beholder originalene. Det er på uansett natt 29 for spilleren som har nådd trinn 2.
- **Varsel:**
  - Alle tegnene på en gang: radioen, hundene, dronene.
  - GLANCE-skyggen fra natt 22 på en vegg der spilleren er, uten GLANCE nå.
- **Hvordan de søker:**
  - Den høye går, den løper aldri. Den går mot siste sikre sted og venter der.
  - Den bleke går foran og finner igjen.
  - De små holder linjene ute.
  - Når den høye snur seg, stanser de små (natt 9 og 26). Det gir vinduet.
- **Fluktruter og siktbrudd:**
  - Ved 1947-stedet: tilbake samme vei er sperret av den høye, så spilleren går rundt.
  - På SARO: rundløypa, og antennefeltets serviceveier.
- **Hvis den åpenbare veien er sperret:** cryptidenes steder er der laget ikke går (natt 11). Plaza-kinoen med Skyggemannen er tilfluktsstedet natt 29 [F, avklart med Tom 27. nov]. Den har sin egen fare og kan selv gi tapt tid [K: `H/S47ShadowMan.h`].
- **Følger:** spilleren som kommer hjem, har bildet av letingen. Bortført: den tredje gangen gir Gone.

---

## Regler som gjelder alle scenene

1. Før kontakt finnes et sansbart varsel og en gjennomførbar retrett [D: GAME_BIBLE regel 1].
2. Høyst ett farlig møte per natt, to fra natt 22 [D].
3. Ingen allvitende sporing. Figurene vet bare det de så eller hørte [K: `H/S47Observe.h`].
4. Hver flukt har to ruter som går begge veier (AGENTS-regelen).
5. Bilen er trygg mens den kjører [K: `S47Taken.cpp:90`, via UKESAKER]. Den kan dø, men den tar aldri.
6. Etter en bortføring kommer ro [K: HIVE, D: GAME_BIBLE regel 7].
