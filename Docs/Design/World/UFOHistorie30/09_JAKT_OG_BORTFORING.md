# 09 Jakt og bortføring: spilleren som mål

**Status:** Under arbeid. Designforslag. **Gjelder:** spilleren som mål gjennom nettene 1–30. **Sist kontrollert:** 28. november 2026.

Alle bortføringer av spilleren går gjennom `FS47Taken::Gate` [K: `H/S47Taken.h:56–69` på HEAD aeeb9a03d]. Sier porten nei, blir møtet en skremsel, og natta får sin lettelse [K: samme blokk]. Regissøren og Hive kan aldri åpne porten. De kan bare holde igjen eller flytte til spilleren (FORSLAG 2.3). F10 og prøvestarter slipper forbi porten (`bForced` [K]). Det står under [Søvn, SARO og F10](#søvn-saro-og-f10).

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
| Radioen drukner før noe kommer (1420 og jevnt sus på walkien) | Natt 6 (Earl natt 7) | Natt 8, 16, 17, 18, 19, 23, 24, 25, 30 | Et forsprang før noe kommer. Tegnet lyver aldri: etter en drukning kommer alltid noe, innen 40 s |
| Tonen: lederen er her. De små stanser, men lederen kan ta. Ser den høye deg etter tonen (trykket), er du dens. «De små» er alle lagets lavere figurer: små, bleke og droner | Forstått natt 9 eller 12: spilleren hører tonen og ser de små stanse. Natt 5 er bare hørt. Reserve natt 15 (dronene stanser ved vinduene), og da er natt 15 lærenatt for den spilleren | Natt 12, 15, 26, 29, 30 | Et kort vindu mot de små, og en advarsel: ser den høye deg etter tonen, er du dens. Natt 12 kommer tonen tidlig bare til den som er stille med lykta av |
| Dronen lyser hvitt og går: den bleke kommer fra den retningen | Natt 10 (hvilken som helst natt i uke 2), eller natt 11 i AGAIN-versjonen | Natt 12 (gjentakelsen på Caliche-veien), 13, 16, 27, 28 | Bryt sikten med en gang, så kommer ikke hendene |
| Lyset står over før det går | Natt 17 (Darlene morgen 18 hvis spilleren tar telefonen, ellers Dale natt 19), virker fra natt 18 | Natt 20 (første gjenkjennelse), 24, 30 | Gå til en vegg, ikke ut på åpen plass |
| Den bleke går ikke lenger når den ses (stirreregelen) | Natt 19 (telefonen kl. 03:10 er bortvendingen; trygt lært gjennom vinduet for den som blir inne). Koden: `S47Stare::BoldFrom` 5 → 19 bak en cvar [NY-M, S: 10 #59] | Natt 28, 29 | Ikke snu ryggen til den. Den bleke synes i måne- og stjernelys på 30 m, så stirringen virker uten lykt innenfor det |
| Søkket, vasket og einerkanten ved Saucer Rock | Natt 7 (slepesporet), 9 og 13 (blyantmerket på kartet) | Natt 24 | Den kjente omveien når veien er sperret |
| Lagets lys går rundt cryptidenes steder | Natt 22 (Plaza i mørkleggingen) | Natt 29 | Kinoen er et sted laget ikke går |
| Hvor lagets lys leter | Natt 25 (store natt runde 3 over vogna), natt 28 | Natt 29 | Spilleren vet hvor de er, og hvor de ikke er |

Tegnet «drukner» brukes ikke natt 29. Da er det død luft i stedet, fordi Earl er borte ([07](07_NETTER_21-30.md)).

---

## Kjerne og unntak

Én side for byggerne. Alt spilleren må lære, står i sju regler. Ingen ny natt får en regel som ikke er et eksempel på kjernen. Hvert unntak har natt, grunn og en selvtest [NY-M, S: 10 #22, #27, #32].

**Sju kjerneregler**

1. De ser lys og bevegelse og hører lyd. Blitsen ses av alle.
2. Merket: vær stille og bryt sikten, så faller de tilbake.
3. Fire tegn før de tar: radioen drukner, dronen melder, tonen, lyset som står over. Tegnporten: hver bortføring, ute og inne, krever at et lært tegn kom i samme møte. Hvilen (to netter) og lærenatta stenger den uansett.
4. Tonen: lederen er her. De små stanser, men lederen kan ta. Ser den høye deg etter tonen (trykket), er du dens. Vinduet og faren følger av den ene betydningen.
5. Lyset som står over: gå til en vegg.
6. Fra uke 3 står den bleke når du ser på den og kommer når du ser bort.
7. Bilen er trygg mens den kjører. Hjemme er ikke trygt fra natt 15.

**Fire målere, ett tegn hver**

| Måler | Trinn | Tegnet spilleren ser | Deler aldri tegn med |
|---|---|---|---|
| Varseltrinnet | Rolig, merket, leter | Merket-stikket og figurens egen lyd | Tonen, drukningen |
| Valgt | Sett, valgt, sikker | 1: droner over bilen i skumringen. 2: håndavtrykket på frontruta. 3: den bleke i kanten av antennefeltet hver natt | Klokkene (de hører til lyset). «Noen har vært her» (SARO forstyrret ved retur er bare regelen fra natt 3) |
| Bildeverdien | Avstand, nytt tegn, NEW/SEEN | Stemplet på bildet i mørkerommet | Ingenting |
| Tellingen | Ett merke per bortføring | Blyantmerket på dørkarmen inn til kontrollrommet | Reyes' tre merker på linjehytta (sammenlignes, telles ikke) |

**Lydlista: én betydning per lyd**

| Lyd | Betyr bare | Netter |
|---|---|---|
| Merket-stikket (0,3 s, felles) | Noen i laget har merket deg | Alle |
| Tørt klikk | En liten har merket deg | 5– |
| Våt rasp | Den bleke har merket deg | 8– |
| Skrangel | Krabben har merket deg | 23, 30 |
| Dronesuset som skifter tone | Dronen har merket deg | 10– |
| Trykket i ørene, spillerens egen pust løftes | Den høye har merket deg | 5, 12, 15, 26, 29 |
| Tonen | Lederen er her og kan ta. De små stanser | 5, 9, 12, 15, 26, 29, 30 |
| Jevnt sus på walkien, 1420 drukner (bærebølgen) | Noe kommer, alltid innen 40 s | 6, 8, 16, 17, 18, 19, 23, 24, 25, 30 |
| Full stillhet | Store natt sekund 0, eller lyset står over (natt 17: drukningen først, stillheten når lyset står over. Natt 20: bare stillheten, radioen er borte uten sus. Natt 22: stillheten først, så lyset ovenfra i rom 6. Natt 24: sirissene borte mens motoren går) | 2/3, 17, 20, 21, 22, 23, 24, 30 |
| Klangen fra skålene, vinden som stopper, surret | Store natt runde 2, 1 og 3 | 16, 13, 25 |
| Død luft | Earl er borte | 29 |
| Drivene og printeren som starter | Arrayet gjør noe (en lyd som kommer) | 1, 4, 15 |
| Knirket fra Baca-mølla | Høres ved mølla og i Earls opptak natt 6, så på delen av Reyes’ bånd som ble tatt opp ved mølla | 6, 27 |
| To knepp og så stilner klirringen fra gjerdet | Noe griper tak i gjerdet på sørsida. Vinden fortsetter | 28 |
| Klokketikk | Lyset og det det tok: dashklokka hopper med ett tikk under lyset, hans armbåndsur går igjen | 17, 20, 21, 30 |

Pust er bare spillerens. Tale på walkien er ikke et tegn (stemmene natt 24 er radiotrafikk, med squelch-klikk og uten sus). Ingen lyd betyr det motsatte av en annen: lyder som kommer (drivene, printeren) varsler arrayet, lyder som forsvinner (stillheten, drukningen) varsler laget.

**Unntak**

| Unntak | Natt | Grunn | Selvtest |
|---|---|---|---|
| Utfall E ved skjulet | 5 | Toms unntak. Tegnet er hodevendingen (merket), sagt av Dale 01:50, ikke tonen. Krever to merker; blitsbildet av den høye er alltid det første | Tatt natt 5 bare med to merker i møtet |
| Lærenatta tar ingen | 6, 9, 10 (og 11 for den som først lærer meldingen der i AGAIN-versjonen, og 15 for den som først lærer tonen der) | Tegnet læres nå | `Gate` sier nei natt 6, 9, 10, og natt 15 under tak når `taught:tone` settes samme natt |
| Natt 17 stengt for spilleren | 17 | Natta er hans | `Gate` sier nei hele natt 17 |
| Hvile to netter | T, T+1 | Toms regel. Skremselen koster alltid (hviletabellen) | `RestRefuses(2,14,14)`, `(2,14,15)`, `!(2,14,16)` |
| Bortføring ute bare etter 23 | 8–30 | Toms tidsnivå. Uke 2 ute: nærkontakt fra 22:00 bare som skremsel, bortføring fra 23:00, og den som fortsatt er ute etter 23:00, får tegnet på nytt i samme møte | `Gate` ute før 23:00 sier nei. Natt 8: andre drukning 23:00; natt 13: dronen melder igjen etter 23:00 |
| Tredje bortføring bare ute | Alle | `LastStretchOut`: den tredje kan aldri skje under tak eller på SARO | `Gate` under tak sier nei når spilleren har to merker |
| Off watch før nattas hendelse | 1–14 | Tom 27. nov: natt 1 avvises før ledehendelsen. Natt 2–14 kortes hvilen til vekkingen for tidligste åpne kort, AGAIN-kort medregnet, Dale: «I'll wake you.» **Vekkeregelen (10 #60):** Dale vekker spilleren ved kortets klokkeslett minus kjøretiden fra SARO på kartet og 15 min (kjøretiden er 0 for kort på SARO), for kort med frist («by»-kort og NOW-rader med frist) trekkes også tiden jobben tar ([09](09_JAKT_OG_BORTFORING.md#tall-for-byggerne)), og en pris som faller før fristen (ringen kjøles 14:00 natt 3), teller som fristen. Dale-linjer som falt mens spilleren sov, sier han når han vekker, og falt ingen, sier han kortet: «Up. [verbet] at [tiden].» Vekkeregelen for dagkort og frister gjelder alle dager, også fra natt 15 (natt 19 AGAIN, 21, 22 og 25), og sjansespillet fra natt 15 gjelder bare søvn etter mørket. En Dale-linje som er skrevet for natta, går foran den faste linja (10 #60). | Natt 1: Off watch før ledehendelsen gir avslag. Natt 2–14: hvilen slutter ved vekkingen (natt 3 om dagen: 12:45 minus kjøretiden, ringen kjøles 14:00, og 19:55 for «POST BOX · by 20:30»; natt 4: 01:55; natt 7 AGAIN-skjulet: 01:55; natt 10: 19:10 for fremkallingen, 20:15, 22:15 for «by 23:00», og AGAIN-vanntanken 22:45 minus kjøretiden; natt 11 med AGAIN: 20:15; natt 12 med AGAIN: 21:25; natt 14 om dagen: 17:50 og 18:15, porten vekkes 20:00). Kom store natt på natt 3, vekkes spilleren til WINDMILL BASE kl. 17:15 minus kjøringen fra SARO (30 min arbeid og 15 min margin før 18:00). Postkortet utgår i den varianten, og ringens dagslysscene flyttes til natt 4. Fra natt 15 gjelder samme regel for dagkort og frister. På natt 15 vekker Dale en spiller som fremdeles sover på SARO etter hvile startet før mørket kl. 00:55 for låvekortet (20 min kjøring og 15 min margin). Hvile startet etter mørket utløser nattens varsel kl. 02:01 for den som fortsatt sover. |
| Den høye natt 12 | 12 | Hive sender alltid lederen til kirka (100 %), som natt 26 | Natt 12 har alltid en høy i nivået |
| Tidshopp i bilen og ved disken | 8, 15, 21, 25 | Tidshopp (#80) finnes bare natt 8, 15, 21 og 25. Når spilleren sitter stille, spoler tiden til neste stopp som ligger foran klokka: natt 8 i bilen ved beiteporten til 21:57:30 og 22:59:30, natt 15 i bilen ved Alderete-låven til 01:29:30, natt 21 i bilen ved Mesa Diner eller Sierra Motor Court til 21:59:30 og, etter at dineren åpner kl. 22:00, 00:55. Ved disken i Mesa Diner er stoppet 01:04:30, natt 25 i bilen ved vogn 23 til 20:59:30 og 22:59:30, med første hopp etter at drukningen ved solnedgang er ferdig og andre hopp etter Dales samtale kl. 21. Gjenbruker feltsenghoppet | Sjekk alle stopp, riktige sittesteder, ingen hopp til tidligere klokkeslett og ingen hopp på andre netter |
| Tonen tidlig natt 12 | 12 | Redningen krever ferdighet: stille, lykta av | Tone på tre benker bare etter 5 s stille uten lykt |
| Pumpa natt 18 | 18 | Redningen krever ferdighet: ute av synet | Klikk bare når den bleke ikke ser spilleren |
| Natt 24 uten tone | 24 | Den høye er ikke der. Vinduet er rekka som snur | Ingen tone når ingen høy er i nivået |
| Krabben flytter spilleren | 23, 30 | `CrabTerms`: 150–300 m, 2–4 t | Oppvåkning 150–300 m fra tatt-stedet |
| Taket og arkivdøra natt 30 | 30 | Bare `TakenGlimpse`, overeksponert bilde, ingen telling | Ingen nytt dørkarmmerke natt 30 |
| Tre netter inne på rad | Uke 3–4 | Hjemme er ikke trygt | Neste farlige møte legges på SARO |
| Plaza som ly | 29 | Laget går ikke dit (lært 22) | Ingen lagfigur innen kinoens tomt |
| Dronene er øyne | 3, 10, 11 (AGAIN-versjonen), 12, 13, 19 | Ikke nærkontakt | `NearEarlyShare` stenger ikke droner |
| Nordic aldri nærmere enn 40 m | Alle netter han står | Han ser, men hjelper ikke | Avstand til spilleren alltid ≥ 40 m |
| F10 og prøvestarter | Alle | `bForced` og `carry` | Hoppet natt N setter samme flagg som spilt natt |

---

## Bortføringskalenderen

Koden bestemmer når det kan skje. Historien legger seg etter det, ikke omvendt.

**Hvem tar** [K: `ES47Taker`, `H/S47Taken.h:15`]:
- **Den bleke** tar for laget ute. I dag finnes ingen egen kropp for den bleke. Terningene velger Roswell (de små). `ES47Taker::Pale` legges til med Roswell-vilkårene (35–70 min, våkner der de sto), og terningene som velger Roswell, velger Pale [NY-M, S: 10 #23]. Da holder hierarkiregelen «de små tar aldri en person» (ting kan de ta: lykta natt 7, kameraet natt 9).
- **Krabben** kommer for ting, men kan ta den som står i veien (Crab [K]).
- **Den høye** tar bare det som er sikkert (Tall, 300–420 min, våkner på feltsenga, `bHome` [K: `:28`]).
- **Cryptidene** (Shade, Grade, Ridge) tar med egne regler og egne tegn [K: `:13–20`]. De er ikke laget.

**Når porten kan si ja:**

| Netter | Lagets bortføring av spilleren | Hvorfor |
|---|---|---|
| 1–7 | Nei. Unntak: utfall E ved skjulet natt 5, og bare for den som ble merket to ganger | Ingen fare natt 1–4. E er Toms unntak, levert i HEAD (`s47.loop.WeekCaseEarlyTake 1` [K: `H/S47Taken.h`]) |
| 8–16, ute til fots | Ja, men bare av den bleke, bare etter kl. 23:00 og bare etter et lært tegn i samme møte: radioen drukner (fra natt 8), dronen meldte (fra natt 11) eller tonen (fra natt 11; natt 10 lærer meldingen og tar ingen). Lyset som står over: nei. Før 23:00 blir møtet en skremsel med pris | Tom 27. nov, runde 2: i uke 2 kan spilleren tas ute, varslet av et tegn de allerede har lært [NY-M, S: 10 #22, tegnporten] |
| 15–16, under tak på SARO | Ja, når tonen kom i samme møte og `taught:tone` er satt | Samme regel som ute. Lyset i vinduet, strømmen som synker og printeren er varselet, ikke tegnet porten krever. Uten `taught:tone` blir natta skremsel |
| 17 | Nei for spilleren, hele natta | Natt 17 er hans. `taught:over` settes i natt og virker fra natt 18 |
| Fra 18 | Ja, ute og inne, når et lært tegn kom i samme møte. Ute bare etter 23:00 | Tegnene er lært. Natt 19 drukner walkien 02:50 ved skålen, natt 23 drukner den når krabben går mot arkivdøra |
| Etter avreisen natt 30 | Nei | `CrewAwayRefuses` [K: `:70`] |
| Taket og arkivdøra natt 30 | Bare `TakenGlimpse`, uten tellemerke. Glimtet gir det overeksponerte bildet: hvitt, bare kantene av skålene | Slutten skal ikke tas fra spilleren etter 29 netter, men det å bli for ett bilde til koster et svakere sluttbilde |

**Tegnporten** [NY-M, S: 10 #22] erstatter over-porten. Regelen er én, og den står likt i 05–07, 09 og 10:

> Tegnporten: hver bortføring, ute og inne, krever at et lært tegn kom i samme møte. Hvilen (to netter) og lærenatta stenger den uansett.

Hvert tegn har et flagg:

| Flagg | Settes | Tegnet i møtet |
|---|---|---|
| `taught:drown` | Natt 6 (eller Earl natt 7) | 1420 eller walkien drukner før den bleke kommer |
| `taught:report` | Natt 10 (eller første melding senere i uke 2) | En drone lyste hvitt og gikk, og den bleke kom fra den retningen |
| `taught:tone` | Natt 9 eller 12: første gang spilleren hører tonen **og** ser de små stanse (forstått). Natt 5 gir bare «hørt» og åpner ingen port. Reserve natt 15: dronene stanser ved vinduene 4–6 s ved tonen; flagget settes, men natt 15 er da lærenatt for den spilleren | Tonen. Porten under tak natt 15–16 og lederens bortføringer |
| `taught:over` | Natt 17 (Darlene morgen 18 hvis spilleren tar telefonen, ellers Dale natt 19). Virker fra natt 18 | Lyset står over |

- Lærenatta for et tegn tar ingen: natt 6, 9 og 10 (og 11 i AGAIN-versjonen) blir skremsel eller tapt utstyr.
- Lyset i vinduet natt 15 er et annet bilde enn «lyset står over». Det står 70 aktive sekunder ved kontrollromsvinduet og ca. 20 aktive sekunder ved hvert av de neste. Det senker seg aldri. Det er varselet, ikke et tegn porten bruker.
- Til `taught:over` virker (natt 18): `Gate` sier nei til `BeginOver` på spilleren, `figure_near` ender uten lys over (den bleke går inn i mørket, lykta blafrer), og ingen scene viser lyset stå over spilleren.
- Uten et lært tegn blir møtet en skremsel med en pris: lykta blir liggende, eller siste ramme på filmen er svart (gameplay-r2).
- Hver fare nattekstene skriver, må kunne slå til under porten. Står det en fare i en scene, står tegnet i samme møte også (natt 8 den andre drukningen fra kl. 23:00, natt 13 dronen som melder igjen ved vasket eller over tunet etter 23:00, natt 16 suset 23:40, natt 19 suset 02:50, natt 22 lyset over rom 6 (stillheten og lyset ovenfra), natt 23 suset ved arkivdøra, natt 25 drukningen i bilen, natt 26 og 29 tonen, natt 28 dronen som melder, natt 30 suset ved arkivdøra og lyset over taket).

### Hvile

Tatt natt T gir nei natt T og T+1 [K på HEAD: `s47.loop.TakenRest 4`, `P/S47Taken.cpp:68`; branchen `claude/story-code1-20261127`: standard 2 og selvtesten `RestRefuses(2,14,14)`, `RestRefuses(2,14,15)`, `!RestRefuses(2,14,16)`, Tom 27. nov]. Porten er åpen igjen natt T+2. Når porten hviler, spilles nattas scene likevel, med samme varsel og ruter, men lyset slipper til slutt. Det er lettelsen. **Hvilen stenger bare selve bortføringen. Skremselen koster alltid noe**, og prisen står på hver rad. Spilleren får aldri vite at porten hviler.

**Dette er den eneste hviletabellen.** 05–07 lenker hit, og hver natt som kan bli hvilenatt, har én linje «Hviler porten (tatt natt T)» som sier det samme som raden.

| Tatt natt | Skremsel natt | Åpen igjen | Hva skremselen koster |
|---|---|---|---|
| 5 (E) | 6 | 7 | Natt 6 er lærenatt og tar ingen uansett. Prisen er nattas egen: merker de små spilleren, rydder de det fjerde merket |
| 8 | 9 | 10 | Natt 9 er lærenatt og tar ingen uansett. Prisen: når den lille spilleren, river den kameraet ut av hånda, og de tre siste rammene er tåket |
| 11 | 12 | 13 | Kirka tar ingen under tak før natt 15 uansett. Prisen: den sene tonen koster filmen (siste ramme svart) |
| 12 | 13 | 14 | Den bleke ved vasket og gjerdet tar ingen. Prisen: lyskasterne på tunet slukker når den står ved gjerdet, og bildet av den er svart |
| 13 | 14 | 15 | Prisen per spor: låsen: servicedøra glir opp 02:41 og den nye låsen blir ødelagt. Det endrer dørtilstanden, mens utført arbeid fortsatt styrer AGAIN-sporet. Linjehytta: lykta blir liggende ved hytta (hentes dagen etter) |
| 14 | 15 | 16 | Lyset i vinduet og den høye på tunet som vanlig, men lyset slipper. Prisen: ble spilleren sett, tar den høye fra permen: om morgenen ligger én original ute på tunet, våt av duggen og ødelagt. Teller ikke mot Stays eller KnowsEnough |
| 15 | 16 | 17 | Ingen bortføring. Prisen: én original mangler. Beholdt: permen er lukket som før, men lampa over pulten er slukket, og den øverste lomma er tom. Sendt: MORNING SLIP «ONE ORIGINAL NOT RECEIVED · $40 withheld». Teller ikke mot Stays eller KnowsEnough. (17 er stengt uansett) |
| 16 | 17 | 18 | Natt 17 er stengt for spilleren uansett. Griper spilleren inn, er prisen filmen, som for alle |
| 18 | 19 | 20 | Reparasjonen er farlig som vanlig, men porten sier nei. Prisen: den bleke tar verktøykassa hvis den når spilleren (natt 26 uten kasse) |
| 19 | 20 | 21 | Lyset står over, og veggen holder alltid. Prisen: lyset eksponerer filmen i kameraet |
| 20 | 21 | 22 | Dineren er som vanlig. Parkeringen: lyset står over parkeringen og eksponerer filmen (bildet av rom 6-vinduet tapt) |
| 21 | 22 | 23 | Skyggen kommer straks i rom 6. Det store kortet kan bare fotograferes, ikke leses |
| 22 | 23 | 24 | Krabben tar både bildet fra veggen og det som ligger på arkivbordet. Ingen tar spilleren |
| 23 | 24 | 25 | Det tapte blir liggende i ringen, og bilen står ved ferista til neste ettermiddag |
| 24 | 25 | 26 | Store natt runde 3 går ikke over taket. Spilleren ser buen bare halvt |
| 25 | 26 | 27 | Antennefeltet spilles som skremsel. Prisen: batteriet tømmes uansett |
| 26 | 27 | 28 | Dronen ved vinduet slår av lampa. Båndets siste elleve sekunder er tomt bånd uten knirk |
| 27 | 28 | 29 | Nordic står som vanlig, men den bleke kommer tidligere opp sørsiden. Prisen: bildet av Nordic er tapt |
| 28 | 29 | 30 | Den høye tar det spilleren har i hendene (kameraet eller filmen), og frontlysene på vogn 23 slukker for godt |
| 29 | 30 | – | Laget tar det de kom for i arkivet uansett valg. Bare bildet fra taket er igjen, og taket gir ikke `TakenGlimpse` |

Natt 1–4, 6, 7, 9, 10 og 17 tar ingen (ingen fare, lærenatt eller hans natt), og natt 11 tar ingen for den som har AGAIN-versjonen (lærenatt for meldingen), så ingen bortføring der gir en egen rad. Natt 9 og 12 står likevel som hvilenetter i tabellen, fordi de følger en natt som kan ta.

Krabben som tar den som holder arkivdøra natt 30, gir også `TakenGlimpse`: spilleren våkner på tunet, 150–300 m ute, i grålysningen, med det overeksponerte bildet, og det laget kom for, er borte fra arkivet. Ingen av sidene gir Gone.

**Tredje gang** [K: `FS47Predecessor::TakenTooOften = 3`, `P/S47Predecessor.cpp:186`, `:914`; `s47.loop.LastStretchOut 1`, `P/S47Taken.cpp:82`]:
- Den tredje bortføringen gir utfallet Gone **morgenen etter**, ikke dag 30. En ny operatør tar over. Reprieve («Not yet») gir nettene tilbake [D: GAME_BIBLE].
- Gone dag N betyr at nettene N–30 ikke spilles av denne operatøren. «Not yet» gir dem tilbake.
- Utfall E ved skjulet natt 5 teller som første merke.
- Den tredje kan bare skje ute, aldri under tak eller på SARO.
- Det må kunne leses før det skjer. Hver bortføring gir et nytt blyantmerke på **dørkarmen inn til kontrollrommet på SARO**, der spilleren går forbi hver natt (T8, [10 #13](10_KONTROLL.md#nye-mekanikker-og-nytt-innhold)). Reyes' tre merker står på linjehyttas dørkarm. Spilleren ser begge tellingene og kan sammenligne. Etter den andre sier Dale: «Twice now. He had three.» [F, ny tekst].

---

## Varseltrinnet: når de merker deg

Ett sansespråk for hele laget [NY-M, M: 10 #27]. Hver figur har sin regel for hva den ser, men alle går gjennom de samme tre trinnene:

| Trinn | Hva spilleren ser og hører | Hva spilleren kan gjøre |
|---|---|---|
| **Rolig** | Figuren arbeider eller går sin rute | Se, fotografere på avstand |
| **Merket** | Hodet snur, et kort stillstand. Først **merket-stikket** (én felles kort lyd for hele laget), så en kort lyd per figur: de små et tørt klikk, den bleke en våt rasp, den høye **trykket** (romlyden dempes som trykk i ørene, og spilleren hører sin egen pust), krabben skrangel, dronen et sus som skifter tone | Fryse, slå av lykta, bryte sikt. Stille og ute av lyset en liten stund faller den tilbake til rolig |
| **Leter** | Går til siste sted spilleren var synlig, leter i en ring, gir opp | Gå en annen vei. Kaste en ting for å lokke |

- **Lys og bevegelse ses.** Løping, motor, startforsøk og kastede ting høres. **Blitsen ses av alle.**
- Dronen som merker, melder: den lyser hvitt og går i rett linje mot horisonten. Brytes sikten med en gang, melder den ikke ([05](05_NETTER_01-10.md#natt-10-øynene-melder)).
- **Merket-stikket** kommer foran hver merketlyd, så spilleren hører «merket» før de hører hvem. Pust hører bare til spilleren (trykket). Ingen figur puster.
- **Fire lyder, fire betydninger.** Tonen betyr «lederen er her og kan ta; de små stanser». Trykket i ørene betyr «den høye har merket deg». Full stillhet (Oz) betyr bare sekund 0 i store natt og lyset som står over. Walkien har bare én betydning: et jevnt sus betyr at radioen drukner. Walkien knitrer ikke ved «merket» [NY-I, S: lyddesign, 10 #32].
- Bilen er ikke fri. Motor og frontlys høres og ses som alt annet. Mens bilen kjører, kan ingen bortføring skje [K: `P/S47Taken.cpp:195`, `:218`, `bDriving`]. Et bilde fra bil i fart er ett avstandstrinn ned (10 #29).
- Feltguiden får én side første gang spilleren ser «merket».
- Søket logges for spilletesten: `S47: search: <figur> from <sett/hørt/blits> at <m>` [NY-M, S: 10 #14].

## Valgt: hva laget vet om deg

Trinnene i [03](03_HIERARKI_I_SPILL.md#4-hvordan-atferden-endrer-seg-med-det-spilleren-har-gjort) får hvert sitt faste, synlige tegn [NY-M, S–M: 10 #28]:

| Trinn | Tegnet spilleren kan se | Hva det gir |
|---|---|---|
| **1 Sett** | Dronene står over bilen på tunet i skumringen | De små titter inn. Dronene ses der spilleren pleier å være |
| **2 Valgt** | Et langt håndavtrykk i støvet på frontruta til bilen om morgenen. Det blir lengre for hver natt på trinnet (gjenbruker avtrykket, 10 #39). Klokkene brukes ikke: de hører til lyset | `Refind` oftere. Lyset kan stå over spilleren (fra natt 18) |
| **3 Sikker** | Den bleke står i kanten av antennefeltet hver natt. (SARO forstyrret ved retur er ikke et valgt-tegn, bare regelen «noen har vært her» fra natt 3) | Den høye venter ved SARO. Ruter blir avskåret oftere |

**Ned igjen:** to netter uten å bli merket gir ett trinn ned. Å sende originalene med ROUTING 7 dag 16 gir også ett trinn ned. Aldri under 1 etter natt 15. Det gir spilleren et ekte valg: holde seg usett to netter, eller presse på for bedre bevis og ta et høyere trinn.

**Nedgangen synes.** Tegnet går tilbake den morgenen trinnet synker, og notatboka får en NOW-rad [NY-M, S: 10 #28]:

| Ned fra | Det spilleren ser | NOW-raden |
|---|---|---|
| 3 til 2 | Feltkanten er tom | «NOW: the field edge is empty.» |
| 2 til 1 | Frontruta er ren om morgenen | «NOW: the windshield is clean.» |
| 1 til 0 (bare før natt 15) | Ingen droner over bilen i skumringen | «NOW: no lights over the truck.» |

## Opptrappingsstigen

Samme figur skal aldri skremme likt to ganger [NY-M, S: 10 #27, stigen som data]. Hver gjentakelse endrer én ting:

- **Den bleke:** (1) i kanten av lykta, går når den ses (natt 8, 10); (2) står ved SARO-gjerdet når spilleren kommer hjem, for den som ble meldt ved steinen (13), og en benk nærmere i kirka for den som ble meldt på veien (12); (3) raker grusen og snur seg for lyd (18); (4) går ikke når den ses, står stille, stirreregelen, første gang med en ny lyd: raspen stopper (19); (5) kommer opp sørsiden av varden mens spilleren ser bort, og gjerdet på sørsida gir to knepp og stilner 10 aktive sekunder før (28).
- **Dronene:** over skålene (uke 1), ved vinduene på hovedbygget (15), over bilen (19), over stedet de leter (24), utenfor kontrollromsvinduet (27).

## Søvn, SARO og F10

[NY-M, S–M: 10 #30]

- **Søvn natt 1–14** er trygg. Nattas ledehendelse vekker spilleren (`s47.tension.WakeForBeat`, høyst to ganger, TOM-1127-18). Toasten: «You wake. Outside, the drives are running.»
- **Off watch før nattas hendelse** (Tom 27. nov): natt 1 avvises Off watch før nattas ledehendelse har spilt. Toast: «Dale: "Not yet. Twenty to one."». Natt 2–14 kortes hvilen i stedet: spilleren sover til vekkingen for tidligste åpne kort, AGAIN-kort medregnet, toasten er «Dale: "I'll wake you."», og Dale vekker på walkien [NY-M, S: 10 #60]. **Vekkeregelen (10 #60):** Dale vekker spilleren ved kortets klokkeslett minus kjøretiden fra SARO på kartet og 15 min (kjøretiden er 0 for kort på SARO), for kort med frist («by»-kort og NOW-rader med frist) trekkes også tiden jobben tar ([09](09_JAKT_OG_BORTFORING.md#tall-for-byggerne)), og en pris som faller før fristen (ringen kjøles 14:00 natt 3), teller som fristen. Dale-linjer som falt mens spilleren sov, sier han når han vekker, og falt ingen, sier han kortet: «Up. [verbet] at [tiden].» Vekkeregelen for dagkort og frister gjelder alle dager, også fra natt 15 (natt 19 AGAIN, 21, 22 og 25), og sjansespillet fra natt 15 gjelder bare søvn etter mørket. En Dale-linje som er skrevet for natta, går foran den faste linja (10 #60). Hvilen kan tas flere ganger. Det fjerner dødtiden natt 2, 4, 7, 10 og 14. Spillprøven 27. nov viste hvorfor: «Off watch 21:13 to 06:00» tok hele natt 1, og ti beats falt bort. En glippet ledehendelse gir en avslagslinje i nattloggen og NOW-raden «NOT SEEN · again tomorrow».
- **Søvn fra natt 15** på SARO er et sjansespill: lyset i vinduet kan komme til den som sover. Spilleren vekkes med 20–40 s, som natt 15. Legger spilleren seg etter mørket fra natt 15, er toasten «Dale: "You're on your own tonight."» i stedet for «I'll wake you.», og Dale vekker ikke for kveldskort. Dagkort og frister vekkes som før (10 #60). På natt 15 vekker Dale en spiller som fremdeles sover på SARO etter hvile startet før mørket kl. 00:55 for låvekortet (20 min kjøring og 15 min margin). Hvile startet etter mørket utløser nattens varsel kl. 02:01 for den som fortsatt sover.
- **En natt uten logg på OPS** koster standing.
- **Tre netter inne på rad i uke 3–4:** neste farlige møte kommer på SARO.
- **Bli på SARO hele måneden:** historien går fram, men uten bevis. Ward vurderer det som finnes, og det blir utfallet [K: brevets telling].
- **F10-hopp** til natt N kjører `carry` for hver hoppet natt (bensinstasjonsmannen borte etter 17, nøkkelen etter 21, skålen på 026 etter 26) og logger hvilke flagg som ble satt. F10-`Vanish` blokkeres nettene 10–16, så natt 17 ikke kan ødelegges.
- **Continue midt i en scene ute:** ute lagres ingenting. Spilleren starter på SARO med samme frø, og scenen kan komme igjen samme natt hvis vinduet er åpent.

---

## Lyset utenfor huset

**Natt 15, SARO.** Midtpunktet. Første natt der hjemmet ikke er trygt.

- **Utløser:** planlagt. Kortene kommer ett om gangen: «ALDERETE BARN · 01:30 · collect the trail camera», så «SARO OPS · from 02:00 · log the array». Jobben sender spilleren hjem, og på vei hjem følger lyset bilen som før, men ved porten snur det ikke ([06](06_NETTER_11-20.md)). Låvekortet lukkes kl. 02:00. Den som kommer tidlig til porten, har lyset stående over veien bak bilen til 02:01:00. Kommer spilleren ikke tilbake via grinda, kan scenen starte inne fra kl. 02:01 før daggry. Dersom kameraet ble hentet, viser siste ramme lyset over låvetaket. Den er tatt kl. 01:22 uansett når spilleren kom til låven. Rammen før er tom. Kameraet står på gjerdestolpen vendt mot låven, satt opp 13. april. Dale: «The station's camera. On Alderete's fence since April. Nobody brought it back.» Porten kan si ja under tak fra natt 15, på `taught:tone` [D].
- **Pauser, i aktive sekunder:** hvert varsel får stå alene. 0 s fra 02:01 ved grinda eller første inngang etter 02:01. Ved grinda snur lyset ikke. 20 s det står utenfor kontrollromsvinduet. 40 s lysrørene summer lavere. 60 s printeren slår én linje i sekundet. 90 s lyset flytter seg til neste vindu. 2 min 30 s tonen, og printeren stopper.
- **Varsel:**
  - Strømmen synker (lysrørene summer lavere).
  - Printeren skriver av seg selv (`printer_line` [K], i løkke [S]). Første linje viser klokkeslettet lyset kom til vindu 2: «HH:MM · WINDOW 2 · LAMP».
  - Lyset står utenfor kontrollromsvinduet fra +20 til +90 aktive sekunder, og flytter seg så til neste vindu. Det senker seg aldri. Det er ikke «lyset står over».
  - GLANCE 7: servicedøra står åpen i enden av gangen. Spilleren så natt 14 at låsen var slitt.
- **Hvordan de søker:**
  - Den høye står på tunet og holder posisjon. Den venter på en åpning [K: ALIENPROFILER]. Tonen kommer når den kommer.
  - Lyset går fra vindu til vindu. Det er dronene, øynene. Når tonen kommer, stanser de ved vinduene i 4–6 s. Det er reserven for tegnet fra natt 9 og 12.
  - Ser et vindu spilleren, går den høye mot den døra.
- **Fluktruter og siktbrudd:**
  - Kontrollrommet → arkivet → gangen → servicedøra → ut. Eller kontrollrommet → gangen → hoveddøra → bilen.
  - Pulten og arkivbordet gir skjul [K: `H/S47Hide.h`].
  - Lyset av og stillhet: den høye går etter 3–5 min. Dale sier det når lyset glir over gjerdet: «Lamp. Off.» Walkien står åpen, fordi Dale ba spilleren rapportere fra porten, og han hører at spilleren slutter å snakke.
- **Risiko med gevinst:** etter tonen står den høye på tunet i lyset fra vinduet. Et bilde av den gjennom vinduet er et nytt tegn (4×, den høye på SARO). Men vinduet ser spilleren, trykket kommer, og porten er åpen, fordi tonen gikk foran i samme møte.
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
  - Nådd av den lille: ingen bortføring (de små tar aldri, og tonen læres i natt). Den lille river kameraet ut av hånda og slipper det i søkket. Når fartøyet letter, får kameraet lyset, og de tre siste rammene er tåket [NY-M, S]. Det er nærbildet spilleren risikerte. Bildet fra høyden lenger fram på rullen er helt.
- **Lærdom:** de leter der de sist så deg, ikke der du er. Det gjelder resten av måneden.

---

## Vitnet blir neste mål

**Natt 19.** Dagen etter posten. Hvile, men tegnene som kom hos bensinstasjonsmannen, kommer nå hos spilleren.

- **Utløser:** spilleren er valgt (trinn 2). Det skjer når spilleren:
  - så bensinstasjonsmannen bli tatt med sikt,
  - fotograferte den bleke,
  - eller kjørte inn under taket natt 17.

  Ellers kommer det fra Hives minne av alt spilleren har gjort (trinn 2 nås på SARO også, [03](03_HIERARKI_I_SPILL.md#4-hvordan-atferden-endrer-seg-med-det-spilleren-har-gjort)).
- **Varsel** (fire, med pauser mellom): sabotasjen på antenne 4 i skumringen, hundene på Alderete tier kl. 22, en drone står over bilen på tunet kl. 00:30 (trinn 1 sitt tegn), og kl. 02:50 suser walkien jevnt i 6–8 s: radioen drukner, lært natt 6. Når suset slipper, står den bleke i kanten av antennefeltet. Det er tegnet i møtet, og porten er lovlig åpen ved skålen. Dashklokka og 1420 er spart til natt 20.
- **Sikten:** den bleke synes i måne- og stjernelys på 30 m. Stirringen virker uten lykt innenfor det. Lykta gjør bare at den ser spilleren tilbake.
- **Hvordan de søker:** lykta treffer den bleke, og den går ikke. Raspen stopper, og den står stille (stigen, trinn 4). Kl. 03:10 ringer telefonen på OPS-pulten, med ryggen mot vinduet. Spilleren må snu seg for å svare. Når spilleren snur seg tilbake, står den bleke ved gjerdet, halvveis nærmere. Det er stirreregelen, lært i det sekundet spilleren ser bort [K: `H/S47Stare.h`; kodebehov 10 #59].
- **Dale ringer 03:10** uten oppdrag (03:10 er et bevisst motiv: Dales time, da Reyes ringte ham siste gang, [07](07_NETTER_21-30.md#natt-27-båndet)): «Read me the sky. What do you see.» Spilleren snur seg mot vinduet. «Good. Nothing is good.» Han hører ikke at spilleren ikke svarer. Han blir på linja ett minutt til [F, 10 #19]. Reserven for `taught:over` er Dale kl. 21:00 samme kveld, og den står bare i [06](06_NETTER_11-20.md#natt-19-du-er-neste).
- **Inne er stedet å lære stirreregelen trygt:** den som blir inne, får Dales samtale 03:10 i telefonen, ser bort fra vinduet og ser den bleke nærmere når de ser tilbake. LEARNED-raden «LEARNED: it comes when you look away» kommer når spilleren ser at den bleke har flyttet seg etter at de så bort. Den som er ute, lærer den med en pris.
- **Risikoen, én gang:** porten er åpen natt 19 hvis spilleren ikke ble tatt natt 18, og bare etter suset 02:50. Inne er forberedelsen nattas arbeid: lyset av, dørene låst, permen flyttet (én NOW-rad tennes med alarmen kl. 02:30, med tre avkryssinger i blyant). Forberedelse og full feilsøking bruker samme vindu, 02:30–02:50. Selve reparasjonen gjøres etter suset fra kl. 02:50 dersom feilsøkingen er ferdig. Kortet er «SARO CONTROL ROOM · 02:30 · prepare the room», og alarmen 02:30 tenner lysene og åpner servicedøra, så forberedelser gjort før teller ikke. Reparasjonen av antenne 4 (ferdig eller halvferdig fra natt 16) er valgfri og er nattas fare (feilen spores fra 02:30, og reparasjonen krever at feilsøkingen er ferdig): spilleren må vende seg mot skålen for å jobbe, og hver gang de ser bort fra den bleke, er den nærmere. Tre arbeidsrunder gir ferdig skål. Ved 5 m tar den bleke verktøykassa, og skålen er tapt for natta. Avbrutt reparasjon gir standing ned og en drone over bilen natt 20 (trinnet opp). Verktøykassa trengs igjen natt 26 for å starte strømmen i driftsbygget. Uten den må spilleren bruke reservebryteren i hovedbygget, som ligger lengre unna.
- **Følger:** forberedelsen virker natt 20, og spilleren ser at den virker, også den som blir inne: låst dør gjør at håndtaket ikke rører seg, ulåst dør prøves én gang. Lys av gjør at lyset går forbi vinduet.
- **Hvorfor det virker:** spilleren kjenner tegnene fordi de så dem i går hos en annen. Det er Toms regel 1.

---

## Lyset over spilleren

**Natt 20.** Første konkrete forsøk. Samme fenomen som tok bensinstasjonsmannen.

- **Utløser:**
  - Spilleren er ute til fots etter 23:00, eller på SARO-tunet etter 02. Kortet er «SARO YARD · after 23:00».
  - Porten sier ja (natt 20, ute eller under tak), med mindre spilleren ble tatt natt 19. Tegnet i møtet er lyset som står over.
  - Ute til fots 22:00–23:00 kan lyset stå langt borte over flaten, men det kommer ikke nærmere. Det er en skremsel, og prisen er lykta, som flimrer og dør til spilleren er under tak.
- **Varsel:**
  - Lyset står stille 15–20 m over bakken et stykke foran spilleren.
  - Det lyser ikke ned. Det står bare, svakt, lenge nok til å lese og gå [K: `H/S47Taken.h:52–55`].
  - Radioen er borte. Sirissene er borte. Full stillhet, som over pumpene natt 17.
  - Dashklokka hopper ett minutt, med ett tikk. Det er samme tegn som hos ham, og det eneste som høres.
  - **Ingen GLANCE.** Spilleren må kjenne det igjen fra natt 17.
- **Hvordan de søker:**
  - Etter 20 s begynner lyset å gå mot spilleren [K].
  - Den bleke står ved siste sted spilleren var synlig.
  - Lyset følger spilleren, ikke stedet.
- **Fluktruter og siktbrudd:** vei ut er avstand, en vegg eller å vente det ut [K: `H/S47Taken.h:53–54`].
  - Til en vegg: låven, linjehytta, et skap i antennefeltet. Ikke ut på åpen plass, slik han gjorde. Når spilleren når veggen, står lyset over taket og glir så mot hjørnet. I 30–70 s leter det rundt bygget, og spilleren holder veggen mellom seg og lyset. Så står det stille over den andre siden og går. Det er mestring i 40 sekunder [K: `BeginOver` følger spilleren].
  - Bildet: lyset som står over bakken, tatt fra veggen, er et nytt tegn (4× innen 40 m). Den som løper til bilen, får det ikke.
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
  - Hvem som tar, bestemmer hvor lenge og hvor spilleren våkner [K: `H/S47Taken.h:13–31`, `H/S47TakenWake.h`]: kirkegården, et bakrom i byen, rom 6, feltsenga, der de sto (den bleke) eller 150–300 m unna (krabben).
  - Én ekstra ramme på neste film, eller en drøm [K: `H/S47TakenGlimpse.h`].
  - Utstyr kan bli liggende [K: `Leaves`].
- **Det historien legger til [F]:**
  1. **Lappen i egen hånd.** Ved oppvåkning står en linje i notatboka spilleren ikke husker å ha skrevet: tiden de mistet, i minutter. Idéen finnes i lost-nights-koden (webkode, ikke kontrollert for Freeform) [D: `H/S47LostNights.h`] og i FORSLAG natt 15.
  2. **Tellingen fortsetter.** Hver bortføring gir dørkarmen inn til kontrollrommet på SARO et nytt merke (T8). Reyes' telling på linjehyttas dørkarm stoppet på tre. Etter den andre sier Dale: «Twice now. He had three.»
  3. **Loggen er uenig.** Arrayets logg og stasjonsklokka viser hver sin tid for bortføringen (Hill-motivet). Gapet måles, det forklares ikke (GAME_BIBLE regel 6). Dashklokka brukes ikke her: den hører til lyset (hopper natt 20, stopper natt 20 inne og natt 30).
- **Natt 23:**
  - Blir spilleren tatt i arkivet (krabben, Crab), våkner de ute på tunet, 150–300 m fra arkivet, 2–4 timer senere (krabbens regel, `CrabTerms` [K: `P/S47Taken.cpp:61`]), med lappen i lomma.
  - Lappen er i egen håndskrift, med et klokkeslett en halvtime før oppvåkningen, for eksempel «04:12. Binder open. I did not open it.» for den som våkner 04:42 [F, ny tekst].
  - Permen er åpen, og én lomme er tom.
- **Følger:** ingen ny jakt ved oppvåkning (GAME_BIBLE regel 7). Porten hviler i natta og natta etter. Et nytt merke på dørkarmen inn til kontrollrommet. Den tredje gir Gone morgenen etter ([kalenderen](#bortføringskalenderen)).

---

## Omringet: veien hjem er sperret

**Natt 24, Saucer Rock og ferista.** Det samme området som natt 9 og 13. Nå leter de der. Det er tredje og siste gang stedet brukes.

- **Utløser:** spilleren er ved Saucer Rock etter mørket. Fra 22 til 23 sveiper dronene ringen lavt, så den som går inn da, blir sett. Kl. 23:00 trekker dronene seg ut, og rekka av små starter. Uke 4 ute: fullt fra mørket [K]. Mange kommer for å hente det krabben tok natt 23, som ligger i landingsringen ([07](07_NETTER_21-30.md)). **Fella ved ferista kommer bare når dronene har sett spilleren** (i letefeltet, eller kl. 22:30 når én dronelinje går langs kanten). Den som ble sett før 23, møter kveget i ferista uansett tid, og lyset bak bilen går mot bilen først 23:00. Den som henter tingen fra kanten, lavt og i rekkas vindu, kan kjøre hjem. Vinduet er rekka av små: den starter 23:00, så spilleren kan lese feltet fra kanten i en time før, og ved enden av hver linje snur de og går tilbake, 8–10 s med ryggen til ringen. Natt 24 har ingen tone, fordi den høye ikke er der. Den som går rett inn, blir sett, og fella kommer. Den som ikke henter, kjører hjem og mangler tingen fra neste natt: er det lykta, har spilleren ingen lykt natt 25–26 (natt 26 tar arbeidet i driftsbygget da dobbelt så lang tid, fordi det er mørkt der inne), og ny lykt kommer som en linje i MORNING SLIP dag 27: «MAIN ST. STORE: LAMPS IN · $18»; er det bildet fra veggen, står rektangelet tomt, og Wards telex natt 25 får tillegget «ONE PRINT SHORT.»
- **Varsel:**
  - Dronene går linjer lavt over flaten («over stedet» [K: ALIEN_AGENDA uke 4]).
  - Kuene står i veien ved ferista. Ikke i ring, men i en rekke, alle hoder mot bilen.
  - Radioen drukner 25 s før kveget står der, så den som kjenner tegnet, får forspranget. Så blir bakspeilet lyst: bak bilen, over veien, står et lys stille (lært natt 17).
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
  - For sent (etter 23:00, etter drukningen 25 s før ferista): bortføring ved lyset over veien (`BeginOver`, tegnet er lyset som står over), og spilleren våkner der de sto. Ingen `Pale` natt 24.
- **Hvorfor det virker:** Toms regel 2. Rolige timer ga tid til å lære stedet. Nå har kunnskapen verdi.

---

## Alt er tapt (natt 29)

**Natt 29.** Lederen er sikker. Spilleren står alene.

- **Utløser:** natt 29 for alle. Kortet er «WAGON 23 · after 23:00 · take the last picture». Scenen starter når spilleren er 40 m fra vogna **og** klokka er over 23:00. Kommer spilleren før, står vogna mørk i død luft (fra 22:40), med termosen synlig gjennom ruta. Trinn 3 gjør det tettere.
- **Varsel:** ingen radio. Earl går til død luft kl. 22:40, ikke bærebølge [NY-M, S: 10 #38]. På vei ut gjennom byen er alt mørkt. Bare Plaza-kinoen lyser, og lagets lys går rundt den. NOW-raden «NOW: PLAZA CINEMA · lights on» kommer når spilleren passerer. Dale forsvinner midt i en setning når spilleren er 40 m fra vogna («Are you at the car? Tell me what—»), utløst av ankomsten etter 23:00 [F]. Ikke et walkiesignal, han er bare borte.
- **Høyst én tilbakekomst:** har spilleren glippet både natt 25 og natt 28, flyttes MERIDIAN-bilen til morgenen natt 30 (den står ved SARO-porten og kjører når spilleren kommer ut). Natt 29 skal være ensom.
- **Hvordan de søker:**
  - Ved vogna (ett av de tre 1947-stedene, ikke Tafoya Flat): frontlysene på vogn 23 går på av seg selv når spilleren er 40 m unna. Tonen kommer bak spilleren, nær.
  - Den høye går ut av mørket bak vogna. Den går, løper aldri. Det er første gang den går rett mot spilleren i det åpne. Den går mot siste sikre sted og venter der: den stiller seg mellom spilleren og bilen. Spilleren må gå rundt, langs buen fra natt 25 eller linjene fra natt 28.
  - Den bleke går foran og finner igjen.
  - De små holder linjene ute. Når den høye snur seg, stanser de (natt 9 og 26). Det gir vinduet.
- **Fluktruter og siktbrudd:**
  - Ved vogna: tilbake samme vei er sperret av den høye, så spilleren går rundt. Tilfluktet ved vogna er linjehytta (to dører) eller bilen. Valget er **bildet, eller bilen**.
  - På SARO: rundløypa og antennefeltets serviceveier.
- **Hvis den åpenbare veien er sperret i byen:** Plaza-kinoen med Skyggemannen er tilfluktsstedet natt 29 for den som er i byen [F, avklart med Tom 27. nov]. Laget går ikke dit (lært natt 22). Fra vogna er kinoen for langt til fots. Sidedøra står åpen natt 29, og Skyggemannen kommer tidligst 03:00 [NY-M, S: 10 #37]. Etter det har kinoen sin egen fare og kan selv gi tapt tid [K: `H/S47ShadowMan.h`].
- **Følger:** spilleren som kommer hjem, har bildet av vogna i frontlyset med skikkelsen. Ingen tap som avgjør slutten (Tom 25. nov), men en bortføring her kan være den tredje.
- **Hviler porten** (tatt natt 28): samme scene, men den høye når spilleren og tar det de holder i hendene, kamera eller film. Frontlysene på vogn 23 slukker for godt. Spilleren vet ikke at porten hvilte.

---

## Regler som gjelder alle scenene

1. Før kontakt finnes et sansbart varsel og en gjennomførbar retrett [D: GAME_BIBLE regel 1].
2. Høyst ett farlig møte per natt til og med natt 21, to fra natt 22 [D]. En «topp» (spenning) er noe annet: to topper er lov fra uke 3, med 30 min hvile.
3. Ingen allvitende sporing. Figurene vet bare det de så eller hørte [K: `H/S47Observe.h`].
4. Hver flukt har to ruter som går begge veier (AGENTS-regelen).
5. Bilen er trygg mens den kjører [K: `P/S47Taken.cpp:181`, `:204`]. Den kan dø eller bli omringet, men den tar aldri.
6. Etter en bortføring hviler porten i natta og natta etter [K: `s47.loop.TakenRest`, standard fra 4 til 2, Tom 27. nov].
7. Tegnporten: hver bortføring, ute og inne, krever at et lært tegn kom i samme møte. Hvilen (to netter) og lærenatta stenger den uansett.
8. Det farligste står alltid i kanten av lyset, aldri midt i det.
9. **Ingen nærkontakt før kl. 22.** Uke 2 ute: nærkontakt fra 22:00 bare som skremsel, bortføring fra 23:00, og den som fortsatt er ute etter 23:00, får tegnet på nytt i samme møte. Før 22 ses figurene bare langt unna eller som tegn: den bleke i kanten av beitet i skumringen natt 8, dronene over flaten natt 13, lyset over vogna natt 25. Bortføring ute bare etter kl. 23. Kodens `NearEarlyShare` (15 %) må gi bare fjernsyn før 22 [NY-M, S: 10 #61]. Dronene er øyne, ikke nærkontakt: dronene over antennene natt 3, over spilleren natt 10, over bilen på Caliche-veien natt 12 (21:40), over flaten natt 13 og over bilen natt 19 (00:30) stenges ikke av regelen.
10. **Full stillhet (Oz) bare ved store natt og lyset som står over.** Hver store natt-runde har sin egen lyd: natt 2 stillheten, natt 13 vinden som stopper, natt 16 klangen fra skålene (alle skålene snur mot Caliche, og stålet ringer lavt i 10–15 s), natt 25 et lavt surr fra lyset som leter. «Bærebølgen» er bare drukningen. Den høyes merket er trykket i ørene.

---

## Tall for byggerne

### Solnedgang i Socorro

Socorro, New Mexico, 34,06° N og 106,89° V. Tidene følger NOAA-beregningen i lokal sommertid (MDT) og er avrundet til nærmeste minutt. Lav sol er vinduet som er angitt på kortet for den enkelte natta. Forskjellen mellom vinduene følger hva lyset må treffe. Grunne dekkspor i grus trenger lavere sol enn sporene på natt 13.

| Natt | Dato (1986) | Solnedgang (MDT) |
|---|---|---|
| 1 | 28.04. | 19:48 |
| 2 | 29.04. | 19:49 |
| 3 | 30.04. | 19:49 |
| 4 | 01.05. | 19:50 |
| 5 | 02.05. | 19:51 |
| 6 | 03.05. | 19:52 |
| 7 | 04.05. | 19:53 |
| 8 | 05.05. | 19:53 |
| 9 | 06.05. | 19:54 |
| 10 | 07.05. | 19:55 |
| 11 | 08.05. | 19:56 |
| 12 | 09.05. | 19:56 |
| 13 | 10.05. | 19:57 |
| 14 | 11.05. | 19:58 |
| 15 | 12.05. | 19:59 |
| 16 | 13.05. | 20:00 |
| 17 | 14.05. | 20:00 |
| 18 | 15.05. | 20:01 |
| 19 | 16.05. | 20:02 |
| 20 | 17.05. | 20:03 |
| 21 | 18.05. | 20:03 |
| 22 | 19.05. | 20:04 |
| 23 | 20.05. | 20:05 |
| 24 | 21.05. | 20:05 |
| 25 | 22.05. | 20:06 |
| 26 | 23.05. | 20:07 |
| 27 | 24.05. | 20:08 |
| 28 | 25.05. | 20:08 |
| 29 | 26.05. | 20:09 |
| 30 | 27.05. | 20:10 |

### Tider og terskler

Natt 19 gir ett nytt forsøk fra natt 14. Er ett spor fullført, kommer det andre igjen. Er ingen fullført, kommer det sist forsøkte igjen, ellers låsen. Start eller sperret forsøk på låsearbeidet teller. På linjehytta teller et lest merke. Ett eller to leste merker blir i notatboka. Vis hvilket spor som kommer igjen og, ved to glipp, hvilket som er borte.

Tallene under er for dem som bygger og prøver. De står aldri på skjermen, og nattekstene i 05–07 lærer bare regelen, ikke tallet. Ett tall per regel; endres et tall, endres det her.

| Regel | Tall | Brukes |
|---|---|---|
| Merket faller tilbake til rolig | 4–6 s stille og ute av lyset | Alle figurer |
| Merket-stikket | Én kort lyd, 0,3 s, foran hver merketlyd | Alle figurer |
| Trykket (den høyes merket) | Lavpass på romlyden i 2–4 s, pusten løftes | 5, 12 (bare hvis den høye i døra ser spilleren), 15, 26, 29 |
| Tonen tidlig natt 12 | Spilleren stille med lykta av i minst 5 s når den bleke er tre benker unna | 12 |
| Pumpa natt 18 | Klikker bare når spilleren er ute av synet til den bleke | 18 |
| Den bleke synes uten lykt | 30 m i måne- og stjernelys | 19– |
| Skjulet: utfall E | Andre gang merket i samme møte | 5 |
| Tonen: de små stanser | 4–6 s | 9, 12, 15, 26, 29, 30 |
| Lederen avbryter en liten som jakter | Innen 40 m | 03 regel 6 |
| Dronen melder | Hvit i 3 s, så rett linje. Den bleke kommer fra den retningen samme natt, når spilleren er der: tidligst 22:00 som skremsel, bortføring etter 23:00 (natt 10: 23:05; natt 12: kirka etter 02:00; natt 13: vasket eller gjerdet fra 22:00; natt 16: kanten av feltet 23:40:36; natt 27: sørsiden 5–10 min etter, fordi spilleren står ved varden; natt 28: sørsiden 10 aktive sekunder etter at klirringen fra gjerdet stanser) | 10 (lært), 11 (lært i AGAIN-versjonen), 12, 13, 16, 27, 28 |
| Dronene ved antennene viker | Ca. 7 m | 3 |
| Radioen drukner | Bærebølge 6–8 s. Noe kommer alltid innen 40 s (natt 8: den bleke 40 aktive sekunder etter suset, og igjen 40 aktive sekunder etter det andre suset fra kl. 23:00 med slepet synlig i ytterligere 150 aktive sekunder; natt 16: den bleke 36 s etter; natt 18: kassaklokka 30 s etter; natt 23: krabben med en gang; natt 25: to ganger, ved solnedgang og etter 23) | 6, 8, 16, 17, 18, 19, 23, 24, 25, 30 |
| Blitsen lader ikke nær fartøyet | Innen 30 m | 9, 30 |
| Skjulet: bilen er vei ut | Leteren over 40 m unna og 20 s stille, uansett etter 5 min | 5, 7 (reserven) |
| Den høye leter ved skjulet | 90 s eller fire sjekker (reserven natt 7: 150 s) | 5, 7 |
| Den bleke leter etter oppdaget | 60 s | 8 |
| Tidshopp i bilen og ved disken | Tidshopp (#80) finnes bare natt 8, 15, 21 og 25. Når spilleren sitter stille, spoler tiden til neste stopp som ligger foran klokka: natt 8 i bilen ved beiteporten til 21:57:30 og 22:59:30, natt 15 i bilen ved Alderete-låven til 01:29:30, natt 21 i bilen ved Mesa Diner eller Sierra Motor Court til 21:59:30 og, etter at dineren åpner kl. 22:00, 00:55. Ved disken i Mesa Diner er stoppet 01:04:30, natt 25 i bilen ved vogn 23 til 20:59:30 og 22:59:30, med første hopp etter at drukningen ved solnedgang er ferdig og andre hopp etter Dales samtale kl. 21. Slepet natt 8 starter 40 aktive sekunder etter suset fra kl. 23 og varer deretter 150 aktive sekunder. Første møte venter på spilleren ved kalven fra kl. 22, så lenge det andre møtet ennå ikke har begynt | 8, 15, 21, 25 |
| Kortet hvile natt 2–14 | Spilleren våkner ved vekkingen for tidligste åpne kort, AGAIN medregnet: kortets tid minus kjøretiden fra SARO og 15 min, for frister også arbeidstiden. Kjøretid: Alderete 20 min, ellers kartets tid (NOW «HOME · 20 min»). Arbeidstid: kjøp 15 min, postkassa 20 min tur-retur (natt 3), viltkamera 30 min, skål 3 30 min, fremkalling 30 min, låsen 75 min (AGAIN-låsen natt 19: 80 min), ring, søk og slepespor 60 min. Natt 14 er låsen og linjehytta vinduskort «from 18:30» (vinduet fra 18:30 til solnedgang, 19:58, natt 19 20:02): vekkingen regnes fra 18:30, og linjehytta har ca. 25 min kjøring hver vei (17:50 for hytta, 18:15 for låsen). Låsen startes senest 18:43 (natt 19 AGAIN: 18:42), og merkene kommer fram 18:30, ca. 19:15 og ca. 19:50: lås først gir hytta 20:10, etter at sola gikk, og hytta først gir hjemkomst 20:15, etter sperren for låsen, så bare ett spor rekkes. Portkortet åpner etter fullført spor eller ved solnedgang hvis begge glipper. Klokka 20:15 åpner portscenen, som starter når spilleren tar i grinda før 02:30. Vekking 20:00. Hvis vekkingen er passert mens portkortet fortsatt er åpent, minner Dale om grinda med én gang, uten at spilleren sovner. Kom store natt på natt 3, vekkes spilleren til WINDMILL BASE kl. 17:15 minus kjøringen fra SARO (30 min arbeid og 15 min margin før 18:00). Postkortet utgår i den varianten, og ringens dagslysscene flyttes til natt 4. På natt 15 vekker Dale en spiller som fremdeles sover på SARO etter hvile startet før mørket kl. 00:55 for låvekortet (20 min kjøring og 15 min margin). Hvile startet etter mørket utløser nattens varsel kl. 02:01 for den som fortsatt sover. En pris som faller før fristen, teller som fristen (natt 3: ringen kjøles 14:00). «After»-kort der hendelsen kommer på veien fra porten (natt 7 veiglimtet, natt 12 dronen), har kjøretid 0, og «after»-kort på et sted (natt 9 Saucer Rock, natt 10 AGAIN-vanntanken) trekker kjøretiden dit. Dale-linjer som falt i søvne, sies ved vekkingen. Alarmen 02:30 natt 19 vekker også en sovende spiller. Fra natt 15 vekkes dagkort og frister etter samme regel (natt 19 AGAIN, 21, 22 og 25); sjansespillet gjelder søvn etter mørket | 2–14, 15–25 |
| Lyset står over før det går | 20 s, går etter 60–90 s | 17, 20, 24 |
| Bilen starter ikke under lyset | 10 s | 20 |
| Vegg innen rekkevidde | Innen 40 m på hvert sted natt 20 | 20 |
| Lyset i vinduet natt 15 | 70 aktive sekunder ved det første vinduet, ca. 20 ved hvert av de neste. Den høye går etter 3–5 min i mørke og stillhet | 15 |
| Vekking fra søvn fra natt 15 | 20–40 s varsel | 15– |
| «Noen har vært her» | Første inngang fra 20:10 med posten, eller etter minst 20 min borte. Etter 40 min vises også loggboka. Store natt-varianten flytter det til natt 4 | 3–4 |
| Stirreregelen | Aldri nærmere enn 5 m. Natt 19: tre arbeidsrunder på skålen, verktøykassa tas ved 5 m | 19– |
| Bilde fra bil i fart | Ett avstandstrinn ned | Alle |
| Ingen nærkontakt | Før 22:00. Bortføring ute bare etter 23:00 | 5– |
| Hvile etter bortføring | Natt T og T+1 | Alle |
| Valgt ned | To netter uten å bli merket | Alle |
| Ringen kjøles | Natt 6: de små ved ringen i 45 spillminutter fra landing. Ringen er varm til 05:00. Natt 2: kjølt kl. 14:00 neste dag | 2, 6 |
| Store natt-vinduet | Koden: 02:06–03:36. Historien låser hver runde (runde 1 natt 13 i skumringen, runde 2 natt 16 kl. 23:40 etter suset, med klangen, runde 3 natt 25 fra 02:00). Form, time og sted må låses per runde (10 #26) | 2/3, 13, 16, 25 |

