# Gjeldende beslutninger

**Status:** Gjeldende. **Gjelder:** Retning og arbeidsregler for SIGNAL / 47. **Sist kontrollert:** 13. desember 2026.

Dette dokumentet samler beslutninger som ellers ligger spredt i historiske notater. Det dokumenterer føringer, ikke at funksjonene er ferdig implementert. Se [STATUS](STATUS.md) for levering og [TODO](TODO.md) for arbeidet som gjenstår.

## 13. desember 2026 | Tom | Lyd og grafikk har lik prioritet

Lyd bærer navigasjon, etterforskning, atmosfære og historie fra første utkast til spilltest. Ved en viktig hendelse skal det være mulig å etterprøve hva som skjedde, hvor og når, på tvers av lyd, bilde, signaler og spor. Sentrale valg må også kunne oppdages uten lyd. Behold SIDEBAND og eksisterende hendelsesregi. [Lydregi og lytteprøve](../Design/World/AudioDirector/LYDREGI.md) beskriver hva som skal prøves. Teknologivalg er åpne.

Søk i lokale kilder og inkluderte pakker først. AudioHero er prioritert ekstern katalog. Ingen kjøp eller bruk av kreditter uten Toms uttrykkelige godkjenning. Kontroller pakken og bruksretten før bruk. Hold originaler private og utenfor KI-systemer, også ved analyse.

## 13. desember 2026 | Teknisk valg i e90cc3d38 | Reaksjoner etter Fortsett

Bygg oppfølgingen på 1420 AM fra lagret, fulgt lokker og samsvarende loggfunn forrige natt. Det direkte innslaget kan avvises av en opptatt kanal, og programkøen nullstilles ved Fortsett. Send oppfølgingen etter stasjonskallet kl. 21 i det ordinære programmet. Behold eksisterende tipssending, høyrangerte fortellinger og ett nytt svar per beboer per dag. Ved nattluken bryter låveryktet bare lik rang med et annet rykte. Ingen endring i sjansen for å møte fenomenet.

## 13. desember 2026 | Tom | Visuell kandidat for Etappe 7C

**Godkjent som referanse** Cloud Tank V2, The Wake, i `Docs/Design/World/CalichePilot/CloudTank/V2/` er grunnlag for utprøving ved SARO natt 30. Integrasjon og ytelse er uavklart. Behold spillerens synsvinkel og prøv fra både observatoriet og veien etter Etappe 6. Bensinstasjonen med omtrent 300 meter vei er fortsatt første område for visuell kvalitetskontroll.

## 13. desember 2026 | Teknisk valg i 7018a49be | Fjern Carrier og feltfoto

**IMPLEMENTED, til vurdering i vanlig spill** Den gamle fristen på 180 spillsekunder utløp etter 25 m ved avreise fra SARO. Når en Carrier starter i SARO-området med registrert gårdsanker utenfor 320 m, får den inntil resten av egen uavklarte sending, høyst tre aktive minutter. Minstetiden beholdes. Lengre varighet holder også den felles telleren opptatt. Følg opp virkningen på andre hendelser. Øvrige lokkere og deres trekksjanser er uendret.

Lysmåleren på et feltfoto tatt nedenfra skal lese underskroget på den importerte tallerkenen. Rotasjon gjorde den ytre boksen større enn motivet. Krev fri sikt til både senter og nedre skrog. Behold helfigur for størrelse og gradering, samme filmterskel og én måling. F10 knytter motivet til den åpne Hook-raden med riktig natt og navn.

## 12. desember 2026 | Vedtatt av Tom | Redigerbar Unreal-verden

Fullfør Etappe 6 i UE 5.8.4 med dagens koordinatøyer og AreaTransform/LevelTransform. Behold den eksisterende strømmemodellen. Prioritet ved samme ankernøkkel er LiveActor > marks.json > DefaultDef. RebuildResolved legger inn standard, markeringer og levende aktører i denne rekkefølgen. Flytting må også verifiseres i spillet.

Editoren skal være primær for visuell plassering. Bevar manuelle endringer, stabile identiteter og spillreferanser ved ny generering. Bruk varige ressurser og redigerbare grupper der instanser trengs. Simulering og vedvarende spilltilstand kan fortsatt ligge i C++. Eksponer relevante valg gjennom Unreal-egenskaper, Blueprint, dataressurser, tabeller, materialinstanser og editorverktøy.

**Implementert i 2C** Legg til kontrollerte deler i Caliche_Town fra en gjennomgått liste. En ny kjøring skal avvise ukjente eller doble nøkler før lagring. Kontroller eksisterende aktører mot sikkerhetskopien og åpne kartet i en ny prosess. Plan-ID følger aktøren også om byggerekkefølgen endres. Skole og Grange har egne vegger og trapper i gangplanen. Ved avvik i grunnriss, rotasjon eller skala melder spillet feil og bruker byggemodellen fra planen. Flytting av hele bygg med samlet kollisjon er fortsatt åpen.

**Implementert i 929088c0c** Caliche_Town eier plassering, form, farge og grunnstyrke for 138 lys i de fire ombygde bygningene. ID for bygg og lyspunkt følger aktør og komponent. Ordinær lysmodus bruker nivået. Eksisterende styring av åpningstider, strøm, glød, flimmer og skygger beholdes. Andre lysmoduser og manglende binding bruker fortsatt spillets bygger. Verifiser faktisk binding per bygg mot en separat, ubundet referanse. Antall registrerte lys alene beviser ikke at kartet er i bruk.

**Implementert i 1ba0c3a08** Faste deler av kirkegårdens mur, portinnramming og gjerde ligger i Caliche_Town. Farge og ruhet kommer fra 14 delte materialinstanser. MPC_Web styrer NativeLighting. Portblad og bruk blir i spillet. Bare deler merket S47SiteAutoSeat får automatisk vertikal bakketilpasning.

**Implementert i b9e04be5d** 30 faste deler ved skolen følger samme høyderegel. Fjern S47SiteAutoSeat på delen for å beholde egen høyde. Bevar nøklene under S47TownPart.school.Yard_ ved redigering. Tillegget krever riktig originalkart og sikkerhetskopi. Bevegelsen til den tredje husken, lyd, spor, nattbesøk og valgfrie modeller styres fortsatt av spillet.

**Implementert i ea8ff4c40** SARO beholder posisjon, rotasjon og størrelse på 39 dekaler i kartet. Bevar S47SaroDecal.ArrivalPale og ArrivalLedge med hvert nummer ved flytting. To delte dynamiske materialer styrer avstand, lys og vær i spill. En eksisterende nøkkel med uforenlig materiale skal gi synlig feil og hindre en ekstra runtime-kopi. Et eldre kart uten nøkkelen bruker opprinnelig plassering. Tillegget krever verifisert utgangspunkt og separat sikkerhetskopi.

**Implementert i 673ef1a7d, af782ebd1 og e07df8c4f** Main er standard for editor og spill. Kunstnivå, Town og SARO er AlwaysLoaded. UE 5.8.4 låser synligheten på slike nivåer. Terreng og utposter er derfor innlastede dynamiske nivåer med identitetstransform og områdestyrt synlighet. Tre private projeksjoner betjener andre koordinatsystemer. GameMode oppretter Web og Story. Web returnerer lånte nivåer og frigir egne hjelpere ved eksplisitt fjerning. En rest fra en tidligere lampe får beholde navnet sitt frem til opprydding, og nytt lys beholder lampeindeksen sist i navnet. Ingen endring i lysstyring.

**Implementert i 80e4a8ecb** De ti faste fotolabmodellene er egne aktører i Baked/SARO/PhotoLab/Fixed. Behold importert plassering og modellidentitet. Geometrien har verdenskoordinater, mens brukspunkter, kamera, kollisjon, brett og lys følger eksisterende spillkode. Fri flytting må omfatte disse koblingene før den kan støttes. For sammenligning av Freeform-bilder settes spillerens klokke i isolert profil. Kontroller også Story-klokke og faktisk himmel før bildet tas.

**Implementert i 446dc26a8** AS47ConventPart lar Town lagre identitet, plassering, materialvalg og skygger uten hard avhengighet av den lokale modellpakken. Eksisterende plan velger modell med S47TownPart.convent.<id>. Delen får en midlertidig modellkomponent i editor og spill når hele pakken er tilgjengelig. Med reservekirken er den tom. Gangplanen begrenser plassering. Flyttes delen ut av stilling, logges avvik og eksisterende plassering brukes i spill. Behold terrengtilpasning, dørblad og lys i spillkoden.

**Implementert i b8cda382b** Samme aktørtype lagrer de 33 faste delene med formkrav, farge, valgfritt materiale og skygge. Behold 20 modeller og tre tavledeler som følger faktisk terreng i spillkoden. Skillet bevarer grunnkontakt og den eksisterende reservekirken. Prøven med fysisk frakoblet pakke krever at alle 28 modeller mangler og at kirken ikke er slått av med bryter.

**Implementert i e83de80a2** Sakristiets gulv fortsetter forbi kirkens romsone. Legg en sammenhengende gangsone gjennom bakre bue i road og diner. Utenfor romsonen testet fotgjengeren den faste sperren fra kjøretøylisten også med åpen dør. Behold sperren for kjøretøy, de to aktive dørkollisjonene, veggene og møblene. Den fysiske delprøven krever å nå terrenget utenfor gangsonen.

**Implementert i e51a5f482** AS47OptionalMeshPart lagrer modell og materialer som myke referanser. Kartet beholder identitet, transform og innstillinger også på maskiner uten privat innhold. Komponenten opprettes når modellen finnes. Dales rekvisitter aktiveres ved treff på riktig manifest-ID og bruker anneksgruppens synlighet. Ved retur skilles det mellom synlighetsflagg og registrerte komponenter.

**Implementert i 679f7c573** Mesa V2 aktiverer de sju faste delene samlet når modellsett og gangplan passer. Ved frakoblet privat pakke eller eldre variant forblir kartdelene skjult og originalbygget brukes. Materialer og skygger kan redigeres. Dørene og gangplanen styres fortsatt i kode. Valgt delrute krever oppvarming og egne PARTIAL-resultater. Ugyldig eller gjentatt rutevalg skal feile.

**Implementert i a68b88275** Kontrollrommets passive gulv, konsoll og RX3 eies av SARO_Observatory. Nivået kan overstyre plassering og materialer innenfor formkravene. Delene arver rommets synlighet og har ingen egen kollisjon. Uavhengige brytere for innredning og mottakerdetaljer beholdes. Koden eier fortsatt lampene, indikatorene, strømhendelen, interaksjonene og de eksisterende kollisjonsformene. Det skal være trygt å starte på et eldre kart.

**Implementert i 5047cf515** Synligheten til annex.interior styrer hva de fire takrørene viser. Strøm, rombryter og øvrige foreldre styrer fortsatt tenning og flimmer. På korte SARO-ruter som møter dørkarmen skrått, prøver planleggeren en sving ved en åpen dør før fullt grafsøk. Begge strekninger krever ordinær klaring, gulv og fysisk kollisjonskontroll innen opprinnelig budsjett.

På den opprinnelige bakken uten TownBuildings gir sporingen andre helninger og høyder. Bruk den sammenhengende beregnede gangplanen ved -S47PropsOff og -S47TownBuildingsOff. Behold kartdelene skjult uten kollisjon i disse variantene og samme toleranser for vanlig spill.

**Implementert i dd964d3f5** Toalettets seks faste modeller ligger i SARO_Observatory. WC, vask, bøtte og håndklær har spørringskollisjon på S47Use mens de er bundet. Alle seks skal være passive når de leveres tilbake. Speil og lysrør beholder dynamiske materialer. Samme koordinater som i importen er nødvendig for samsvar med spillfunksjonene.

**Implementert i 69c7dc9f2** Kontorprøven kontrollerer aktivt materiale mot opprinnelig spor og registrert Lookdev-binding på samme komponent, inkludert kilden, modellen, erstatningen og forelderen. Arkivet oppgir faktisk veggmateriale. Toalettkuttet på g313 må bevare nøyaktig den ordnede indekslisten uten de 14 trekantene i det avgrensede feltet. Behold kontroll av vindusåpning, transform og glass etter begge endringene.

**Implementert i 5a1c5f5f8** Den tegnede instrumentskinnen har fast høyde på 68 piksler. Behold fast tekststørrelse i denne stripen. Sidene under bruker valgt tekststørrelse. OPS-menyen får mer bredde ved stor tekst, og fanelinjen kan gå over flere rader. Bruk samme 36 poster og vent på ny tegning av samme terminal før hvert ekstra bilde. StationWorld måler innfading på forespurt bilde, uten å utsette bildet.

**Implementert i 75c6b6769** Vanlig bake kan opprette et kart én gang. Avvis eksisterende kart også når en redigering fortsatt ligger under Baked. Det beskytter GUID-er og manuelle plasseringer og materialvalg. Videre endringer krever avgrenset migrering med sammenligning mot sikret kart. Bruk en ny JSON-sti utenfor Content ved rapport. Kontroller eventuell ufullstendig førstegangsfil ved avbrudd.

**Implementert i første SARO-kart** Førstegangsverktøyet godtar bare de seks kontrollerte flatene og ti ankerpar med nøyaktig utvalgsavtrykk. Både filsystem og ressursregister sperrer eksisterende kart. Senere tillegg krever kontrollert utvidelse med bevaring av redigerte aktører. Bruk fortsatt eksisterende logikk for skjermer, dørblad, automat og lysstyring.

**Implementert i b397f796b** Ståsted og hendelsespunkt slås opp uavhengig. Posisjonen fra en synlig nivåaktør leses på nytt ved bruk. Bare marks.json og standardverdiene kan ligge i mellomlageret. Håndavtrykket følger glassets flate med høyde over kontrollromsgulvet. Kontrollerte flyttinger er begrenset til utviklertesten i en isolert spillprosess.

**Implementert lokalt i 2D** SARO_Observatory lagrer grunnmateriale, plassering, størrelse og sortering for 289 dekaler med stabile nøkler. EastWing og SaroInside eier styrke og synlighet i spill. Legg bare til fra verifisert original med separat kopi og kontroll av eksisterende aktører. Avvis endret kart før lagring.

**Implementert i 78651d877** Arkivets etiketter bruker den levende forelderens transform og et fast motiv per nøkkel. Påkrevde passasjer og siktlinjer binder møbler til kontrollerte plasseringer. Løse permer og esker kan flyttes med positiv, uniform skala. Ved avvik bevares redigeringen i kartet og spillet kan falle tilbake til kjent plassering. Delprøven med lagret hyttetilstand teller aldri som gjennomført kjøretur.

**Implementert i 62daec0da og 75c0ef6b0** Østfløyens 28 faste detaljer følger Parts uten nye Web-noder. Lånte aktører får opprinnelig synlighet tilbake. De to flate gulvbeleggene har egne materialer og ingen gangkollisjon. Ved fremtidig import avvises ukjent målfil, ulagret endring og avvik mellom filnavn og modell før skriving. Tidligere FBX-er beholdes. Nye eksporter utelater tomme kollisjonsformer på disse flatene.

**IMPLEMENTED i d78b2dbae** De fem faste østfløydelene har stabile navn under Baked/SARO/EastWing/Shell. Vegg og tak beholder QueryOnly. Listverk, vindusglass og skilt har ingen kollisjon. Spillkoden låner delene etter at alle modellene og skiltet er tilgjengelige. Farge og skiltmateriale ligger i kartet. Dørblad, strøm, gangfelt og skifte av område styres videre i C++. Skallet må ha samme plassering som døråpningene til de kan flyttes samlet. Ugyldige koblinger skal gi loggfeil og underkjenne testen.

**Forslag til 3** Tre faste nivåer for Art, Town og SARO. TerrainRoads og Outposts trenger dynamisk synlighet for koordinatøyene. Prøv dem forhåndslastet med identitetstransform og hver sin opprinnelige synlighet. Verifiser lånte aktører, private projeksjoner, retur av materialer og ny Web før oppstartskartet endres.

**Forslag til utprøving** Teknikkene i [Etappe 7](TODO.md#etappe-7) vurderes etter migreringen. Endringer krever målbar nytte for spill eller atmosfære og kontroll av kostnad på utviklingsmaskinen.

## Tom 7. desember kl. 22.45: svar om spilløkka i Night Shift

Gjelder Caliche Night Shift. Beslutningene er tatt; kode og bygg følger i D316 og er ikke installert.

- **Feilfri betjent jaktes likevel:** en betjent som aldri slipper inn en kopi møter jakta (G-03).
- **Ny prøve stokker om:** etter tap kommer nye kopier blant kundene (G-12).
- **Lokale kan dø:** en kopi som slipper inn kan koste en lokal livet (G-02), med tak så minst fire kontoer lever.
- **Rottelønn liten:** skadedyr betaler i kassas skala (G-09, 25 cent per dyr).
- **Kontrakten utvides, men må ha slutt og vinntilstand:** 15 netter med to slutter (G-13, `ENDING-DESIGN.md`).
- **Hele butikken får ekte lager** i flere hyller (`STOCK-DESIGN.md`).
- **Bedre modeller av Fable 5.2:** for lavpoly og for lite realistisk planløsning i dag (`MODEL-PLAN.md`).

## Tom 5. desember om nattskiftet i Caliche

Bensinstasjonen i Caliche får en egen bonusmodus på startmenyen. Butikkarbeidet, kundeundersøkelsen og følgene av en feilvurdering bygger på spillet til *Shift at Midnight*. Fremmede etterligner lokale kunder. [Bonusskiftets forløp](../Design/World/CalicheNightShift/README.md).

## Tom 3. desember: natt for natt, mørket og kryptidene

- **Lærdommen inn i spillet:** «Ta all lærdom og inkorporer inn i SIGNAL 47, sett opp liste og plan, så iterering» (14:45). Plan og rekkefølge i [NattForNatt/PLAN](../Design/World/NattForNatt/PLAN.md); del 1 levert i d250.
- **Mørket kommer kl. 19:00** (16:30). Koden og «Mørket åpner fylket» står; 19:55 og 20:00 i UFOHistorie30 og NattForNatt er avvik.
- **Kryptidene:** Tom overlot valget til Claude («Velg cryptids som du mener er best», 16:30). Claude valgte `s47.cryptid.Arc 1` som standard: kryptidnettene følger designet (Red Hill natt 10, veien natt 21, kvinna ved veien én gang i uke 3, Skyggemannen natt 22–27 og stående natt 29) og viker for LoudSlots. 0 gir S47EarlyJN-ukene med opptil 15 kryptidnetter.
- **Plassholdere lages prosedyrisk i kode** (16:30) når et anker eller en hendelse trenger noe å vise, ikke som nye modeller.

## Tom 2. desember kveld: skrekk, mørke og UFO-er

- **Skrekk først:** «vi skal lage det skumleste spillet som finnes» (19:40). Feltarbeidet skal merkes (FELT-0212, 18:00).
- **Mørket senkes ved fiender:** «Ja senk mørket ved fiender» (22:30). Nattgulvet fra 16. november står, men senkes mykt når ekte fare er nær (`s47.night.FloorDip`). Stjernehimmelen endres ikke.
- **Hive er hjernen:** «Hive må være hjernen. Skal jo være ufo skrekk» (22:42). Alle vesener, UFO-er og skrekkscener skal planlegges av Hive. Mer UFO-nærvær over alle kontakttyper 1–5, innenfor portene (nær kontakt sjelden før 22:00 og natt 5, stigende uke for uke).

## Tom 2. desember: bilder og plakater rett på veggen i hele SARO

- **Ingen tomme rammer:** albumrammene skulle være en måte å henge opp egne og funne bilder på. Tomme rammer i alle rom var ikke ønsket. Bilder, fotografier og plakater limes rett på veggene i alle rom på SARO, slik som i mørkerommet (`s47.room.WallPins`, bygger på `s47.saro.PinAnywhere` og `s47.saro.WallFinds`). Det som allerede henger i en ramme i en lagring, flyttes til veggen på samme sted.
- **Startmenyen:** veksler mellom SARO innenfra med utsikt mot arrayet og nærbilder av skålene, etter Toms konseptbilder (`s47.ui.MenuShots`).

## Tom 30. november: svar fra kritikerrunden 14. november (FELT-WEEK1)

Kritikeren som fulgte én spiller gjennom natt 1–14 (14. nov, 5/10 for uke 1–2) la tre spørsmål til Tom. Svarene ble gitt 30. nov i en skyøkt uten motor; ingenting er kodet ennå. Se [TODO](TODO.md) under FELT-WEEK1-REST-20261114.

- **Lystipset flyttes bare ved kollisjon.** Tipset om lys over et sted holdes tilbake til etter nattevakta bare når de to kolliderer, slik det er kodet i `4a20e3beb`. Tips på netter uten kollisjon beholder sin tid.
- **Pulsarkortet mater bevismappene fra uke 1.** Et uvanlig opptak på pulsarkortet skal gi et TAPE-ark i bevismappene allerede i uke 1–2, ikke først fra dag 15. Regelen fra LOOP-ANOMALY-ANY-CARD (avviket på pulsaren eller tredjekortet fra dag 15) står ellers som før. Kontroller ved kodingen hvordan dette møter `s47.loop.CasesFromWeek2` (sakene åpner i uke 2, 24. nov) før det bygges.
- **Økonomispørsmålet er avgjort tidligere.** Spørsmålet om grunnlønn eller høyere ukeregning er besvart av økonomirunde 3 (17. nov) og pengene i uke 1 (24. nov: uke 1 innenfor $0–150).

## Tom 27. november morgen: historie, saker, lagringer og SARO

- **47-vernet fjernes:** «Fjern 47 vern». Vernet fra Story-tiden (`S47Script.cpp:548–575`) som forbyr 47 og 1947 i Freeform-tekst, tas bort, så tittelen og lagets 1947-agenda kan innfris (STORY_ANALYSE T10).
- **Sakene får tydelig slutning:** «Saker må få tydelig slutning». Hver sak skal ende i en tydelig konklusjon spilleren kjenner, ikke bare telling (STORY_ANALYSE T13).
- **Tittelen er usikker:** «er også blitt usikker på tittelen vår signal 47 om passer lengre». Ikke avgjort; alternativer legges fram for Tom.
- **Rene lagringer:** alle lagringer i det installerte spillet er slettet for en ny gjennomgang (sikkerhetskopi `~/scratch-bm/savegames-backup-20261127.tgz`).
- **Referansebilder:** bilder av gården og alle bygg sendes til Codex for 1980-talls fotoreferanser (som SARO-heltebildet), også ovenfra og ned for layout, stier og veier.
- **SARO:** veiene inn skal gli bedre inn i omgivelsene (for rette kanter nå), og innsiden av SARO skal også opp på demonivå. Gløden rundt gatelysene mot stjernene er godkjent.
- **Hendelser og skrekk:** mer sammenhengende hendelser med triggere ved spilleren, så skrekkelementene er lettere å styre sammen med de andre systemene; forslag til en flyt gjennom 30 dager der uroen øker og spillet blir mer og mer skrekk.
- **Disk:** rydd det vi ikke bruker.
- **Skrekkflyt, svar på forslaget** (`~/scratch-bm/horror-flow-20261127/FORSLAG.md`): (1) regissøren: «hva er best?» → anbefalt og valgt: først måle og innfri løfter (skive 1–2), så holde igjen (skive 3) etter én naturlig natt med logg; (2) ukesak 2 i kirka og ukesak 4 i antennefeltet: ja; (3) utfallet natt 30 styrer hva laget tar med seg (originalene, rom 6, notatboka): ja; (4) spørsmålet på saksbrettet er på fra start: ja; (5) de 47 sekundene natt 30 er den ene gangen tallet sies: ja.
- **Noen har vært der:** når spilleren drar fra SARO med lys på eller dører åpne, kan han komme tilbake til slukket lys og lukkede dører, og omvendt (TOM-1127-10).
- **Fotobetaling:** utbetales på OPS-PC-en, ikke i mørkerommet (TOM-1127-16).
- **Personlig SARO:** bilder kan henges på alle innvegger i SARO, og spilleren kan finne og kjøpe bilder og plakater (TOM-1127-17).
- **Spillerfantasi (Tom 27. nov):** å være den som oppdager noe umulig, skaffer bevis og kommer seg hjem med det. Tre former for moro: oppdagelse (teori → sjekke stedet), mestring under press (terreng, alienbevegelser, hvor nær, veien ut) og innlevelse i UFO-skrekk (radio svikter, skikkelse ved landet fartøy, løfte kameraet eller ikke). Tegn spilleren lærer som vitne, varsler senere faren mot spilleren selv; faren finnes hver natt med varierende styrke; mislykkede forsøk gir ny situasjon. Grunnlag for `Docs/Design/World/UFOHistorie30/`.
- **30-nattershistorien** (`Docs/Design/World/UFOHistorie30/`): betjenten bortføres natt 17 og kan ikke reddes; det landede fartøyet ved Saucer Rock i uke 2; Plaza med Skyggemannen er tilfluktssted natt 29; kameraovertakelser «så mange som trengs».
- **Kamera-overtakelse** (glance) godkjent som virkemiddel for å vise tegn spilleren må lære (TOM-1127-21).
- **Ukesak utfall E:** «Ignorer nekt før natt 8» — bortføring ved skjulet natt 5 skal kunne skje (gren `claude/weekcase-e-20261127`).
- **Hvile før nattas hendelse (Tom 27. nov ~14:20):** natt 1 nektes Off watch før nattas ledehendelse; natt 2–14 kortes hvilen i stedet: spilleren sover til 15 min før hendelsen, Dale: «I'll wake you.».
- **30-nattershistorien, runde 2 (Tom 27. nov ~13:15):** (1) hvile etter bortføring: to netter (ikke fire); (2) i uke 2 skal spilleren ute kunne bortføres, ikke bare skremmes og miste utstyr — bortføringen må varsles av et tegn spilleren allerede har lært; (3) Reyes kan si «Dale» én gang på båndet natt 27; (4) ROUTING 7 flyttes til dag 16, og del 4 kommer etter rulleteksten (kodeendring godkjent); (5) store natt runde 1–3 blir i måneden, på natt 13, 16 og 25.
- **Meny:** Toms mockup (`~/scratch-bm/menu-v2-20261127/tom-mockup.png`) er målet for hovedmeny V2.

## Tom 25. november natt: the Hive og CROSSTALK

- **The Hive** (romvesenenes planlegger): går gjennom hendelsene og scenariene for alle ukene, lager en plan per natt og handler etter den, som en liten hjerne. Hvert spill blir ulikt, men uke 1–4 avslører fortsatt gradvis. Den fører journal i spillet (F10 og `Saved/S47Hive/`) for prøving, lærer innenfor et spill og kan justeres mellom versjoner. Bryter `s47.alien.Hive`, av til 30-nattersprøven er ren. Design: [HIVE](../Design/World/HIVE.md).
- **CROSSTALK** (Toms navn): signalarbeidet på SARO svarer på det The Hive planlegger. Hver planlagt handling lekker et radiosignal før den skjer; spilleren kan fange det på mottakeren, og peilingen kan føre til scenariet. Uke 1 svake støt uten peiling, uke 2 peiling, uke 3 lytter The Hive tilbake, uke 4 sterke, direkte signaler. En dristig Hive kan bruke CROSSTALK som lokkemat. «The Hive planlegger, CROSSTALK lekker.»
- **Fable 5.2** brukes bare til The Hive. Annen modellering og koding med Fable bare etter at Tom har sagt ja.

## Tom 25. november natt: originaler, regn, matboks og dagarbeid

- **Matboksen** i kontrollrommet slettes fra spillet. Ingen ny modell i Blender.
- **Originaler i uke 4:** et original som hentes, er borte bare midlertidig, ikke for alltid. Slutten skal ikke kunne tapes på dette alene.
- **Regnet i INVASION-stormen** skal være lysere om natta, så det synes uten lyn.
- **FX-LIFT** (Tom 25. nov ca. 09): dronelysene ser bra ut, de andre UFO-ene og effektene ser mangelfulle ut. Løftes med Niagara og Lumen (Opus, ikke Fable): lys på himmelen, UFO over veien, nærkontakt og den store natta; gatelykter, vegglamper, politilys og frontlys får svak lyskjegle i tåka (dybde) og en mykere lampe. Hver del bak egen bryter, 0 = som før.
- **Korridoren på SARO** (Tom 25. nov ca. 03): serviceskapet med reservenøkkelen til Dales kontor fjernes fra gangen (trang gang); nøkkelen legges på kommoden i gangen, der walkien ligger.
- **Penger for dagarbeidet** (Tom 25. nov ca. 03): de tre vanlige kortene betaler som før; dagsurveyene gir $1 hver, og uke 1 holder seg innenfor $0–150. Ingen taper på gamle vaner.
- **Arbeid om dagen:** spilleren skal ikke måtte vente til kl. 19 på arbeid etter at han har våknet. Alternativt flere enn tre jobber per dag, et tilfeldig antall opp til 6–7. (Svar på spørsmålet om Taurus A som formiddagskort: generelt, ikke bare ett kort.)

## Tom 24. november kveld: spilltest på 0.9.203

- **Samtalevinduet:** «B Ta filmtekst uten boks og c som logg». Replikkene vises som filmteksting nederst uten boks, valgene på én linje, og samtalen skrives inn i notatboka som logg.
- **Servitrisen:** «dama i blå er servitrise, vi har ikke kokk npc figur». Hun har pauser om dagen, og nattskiftet tas av en tvillingsøster med et annet navn og samme utseende («mer absurd tvilling med annet navn på nattskift»). De ses aldri samtidig.
- **MetaHuman:** skal ut av spillet («Meta human skulle være fjernet fra spillet?»). Filene slettes ikke uten at Tom bestemmer det.
- **Dagjobber:** kortene på dag 2 og senere åpner når kilden står opp, også om dagen. Et formiddagskort trenger en ny kilde (Taurus A); ikke avgjort.
- **Radio:** 1420 med de genererte stemmene skal ikke tas bort. Nye programmer kommer i tillegg. Tom lager musikk selv etter `~/scratch-bm/radio-20261124/MUSIKK_TIL_TOM.md`.
- **INVASION:** generatorsabotasjen er bra; klokka kan stå så lenge det er natt. Håndkontroll med vanlig skytespilloppsett.
- **Arbeidsform:** «fiks alt du finner av feil». Feil fra logg og agenter rettes fortløpende bak brytere; valg som endrer spillet spørres om først.

## Tom 24. november kl. 11: mottakeren, reparasjon, bevis og droner

- **Mottakeren:** «spiller MÅ utføre TRACKING med høyere lyd når punkt er nådd så Point array DÅ acquire riktige punkt på himmelen SÅ tune (og gjør så Tuning signaler og ser forskjell ut hver gang)». Alle fire stegene er påkrevd. Dette erstatter valget tidligere samme dag om at kilden finnes én gang (`s47.rx.FindOnReceiver 0` er standard fra d200).
- **Reparasjon av antenner:** «Kombiner minispill med forenkling». Ett trykk åpner det tegnede minispillet, som er kort (`s47.loop.RepairSteps 4`). Alt rundt er forenklet (`s47.loop.QuickRepair`).
- **Bevis:** «Bygg blanding». Bilder og bevis gir først og fremst poeng mot å holde SARO åpen, pluss litt penger (`s47.econ.EvidenceStanding`).
- **Lommelykta:** «Likte ikke at lommelykt er byttet ut med en lykt». Spilleren starter med en vanlig lommelykt, og en bedre kan kjøpes og bygges ut (`s47.light.Flashlight`).
- **Agendaen:**
  - «Krabbe og crawler er samme Alien egentlig.» Crawleren er lagets krabbe, ikke en cryptid.
  - «lysdrone er øynene». Dronene er lagets øyne, og «må de synes andre steder innimellom» for å hinte om at de leter.
  - Etter natt 30 kommer laget tilbake, og det er mer cryptid-aktivitet imens.
  - De tre stedene for sporet fra 1947 og én bryter: «enig».
- **Grafikk venter:** «grafikk tar vi etter at alt av gameplay loops er spikret (men fx som gnister og lys er greit)». Grange-hallen trenger bedre bakke rundt bygget.
- **Flyt:** «Kanskje vi må på sikt optimalisere spill for å bedre flyt.»

## Tom 24. november: romvesenenes skjulte agenda

Forslaget står i [ALIEN_AGENDA](../Design/World/ALIEN_AGENDA.md). Agendaen sies aldri til spilleren. Den styrer hva figurene gjør uke for uke.

- **Agendaen:** de er et feltlag som gjør samme jobb som spilleren (observere, ta prøver, registrere), og de leter samtidig etter noe som ble igjen i 1947. Tom: «forslaget ditt i forbindelse med at de leter etter noe fra 1947 i samme slengen».
- **Fasene:** uke 1 kartlegging, uke 2 prøver, uke 3 lytteren og originalene, uke 4 henting.
- **Cryptids:** Skyggemannen «og de andre rare vesnene» er ikke en del av laget. De er cryptids som krydrer spillet med merkelige hendelser.
- **Natt 30:** de drar. For dem som spiller videre etter Fortsett, lages det mer: «bare gjenbruk men farligere uker».

## Tom 25. november: Hive, romvesenenes felles hode

Beskrevet i [HIVE](../Design/World/HIVE.md). Bygger på agendaen under og endrer ikke fasene.

- **Plan:** «make the AI aliens go through the events and scenarios in the game for all weeks so they make a plan and act accordingly, thinking like a mini-LLM alien hivemind, making the game different every time but still following the basic week 1-4 gradual reveal pattern». Ingen språkmodell i spillet: en planlegger med frø.
- **Logg og læring:** «the hive mind should log itself in game for testing purposes and possibility for self improvement». Journal per lagring, læring innenfor faste grenser, og et verktøy som leser mange journaler.
- **Signaler:** radioarbeidet på SARO skal svare på planen. En planlagt handling kan lekke et signal på forhånd. Bare Hives side er bygget; mottakeren kommer etterpå.
- **Bryter:** `s47.alien.Hive` er 0 til 30-natters-beviset er kjørt med den på.

## Tom 24. november: enklere løkke, bilder, utstyr og agenda

Etter analysen (`~/scratch-bm/m1-20261121/ANALYSE-SPILLET-20261124.md`) sa Tom: spillet er «for avansert», og løkka skal bli enklere. «Dine anbefalinger følges og legges bak bryter tilfelle vi endrer mening.» Ny oppførsel er standard, og 0 gir den gamle.

- **Løkka:** finn signal, avgjør om det er rart, dra ut, ta bevis med fare for bortføring, bedre bevis gir mer penger, fullfør registrering.
  - `s47.econ.EvidenceLeads`: feltbevis betaler etter kvalitet og er største inntekt. Uke 1 holder seg innenfor $0–150.
  - `s47.loop.DeckDecides`: båndspilleren avgjør rart eller ikke.
  - `s47.loop.AutoFile`: rutinekort arkiverer seg selv.
  - `s47.econ.OneLineBill`: ukeregningen er én linje pluss reparasjoner.
- **Saker:** hypotesefunksjonen forenkles (`s47.loop.SimpleCases`) og åpner i uke 2 (`s47.loop.CasesFromWeek2`).
- **Ward og originalene:** de fem kravene vises som fremdriftslinjer (`s47.ward.Ledger`). Telexen om originalene kommer ved inngangen til uke 3, og spilleren velger å sende dem opp eller beholde dem (`s47.ward.OriginalsEarly`).
- **Utstyr:** «utstyr må gi fordeler». Hver ting gjør jobben noen prosent lettere (`s47.gear.Edge`). Walkien og flimrende utstyr er gratis grunnhjelp.
- **Mørkerommet:** «må mere til der». Fremkalling tar tid, og det skjer ting der (`s47.darkroom.Life`).
- **Bildevegg:** bildene kan limes på veggene i mørkerommet der spilleren vil, uten faste rammer, «kaotisk men morsomt» (`s47.photo.Wall`).
- **Bilder:** Fatal Frame er inspirasjon. Bedre bilder gir bedre karakter og mer penger (`s47.photo.Grade`). Kameraet er aldri et våpen.
- **Agendaen:** avgjort samme dag, se bolken over.

## Tom 24. november: penger i uke 1 og porten

- **Penger i uke 1:** «reduser penger så innenfor mål». Uke 1 skal havne innenfor $0–150. Begge bryterne fra LOOP-CASH-20261123 er på som standard:
  - `s47.econ.CaseTestsUnpaid 1`: en casetest betaler saken, ikke penger.
  - `s47.econ.FirstSheet40 1`: vedlikeholdet på første ukeregning er $40, deretter $55 og $70.
  - 0 gir verdiene fra 13. og 21. november.
- **Porten:** «ja flytt og fjern». Selvtesten flyttes fra den gamle Story-prologen til Freeform. Deretter fjernes prologen, Anomaly og Evening-kjernen.

## Tom 18. november: nettutgaven fjernet

Nettutgaven (`web/`) ble fjernet fra repoet 18. nov 2026 etter Toms avgjørelse («rydd bort nettutgaven»); den finnes bare i Git-historikken. Lyd- og bildekildene Unreal fortsatt importerer ble flyttet med historikk til `unreal/AudioSource` og `unreal/ArtSource/ScreenArt`, kreditering til `unreal/THIRD_PARTY_NOTICES.md`. `S47Web*` er bare navn på spillverdenens moduler og beholdes.

## Tom 18. november: nærkontakt CE-1 til CE-5 og stemmer

Kode: `close-encounters-20261118`, installert i d114 (0.9.114). Ikke sett i spillet av Tom.

- **Nærkontakt etter Hynek:** CE-1 (lys nær), CE-2 (spor og virkning på ting), CE-3 (vesen sett). **CE-4 er bortføring.** **CE-5 starter spilleren selv:** sende tilbake gjennom antenna, og lyssignal med bilens frontlykter.
- **Farlig fra natt 5.** Natt 1–4 sier de seedede kastene nei, som for øvrig nærkontakt.
- **Før kl. 22 er det sjeldent:** på 18 % av nettene med bortføring (taking nights). Fra kl. 22 gjelder reglene for mørket ute som før.
- **Én port for bortføring:** alle bortføringer går gjennom samme port, betaling skjer én gang, og lederne følger faren.
- **Stemmer:** ingen del av spillet leser en stemmeklon av en virkelig person. 1420 (Night Line) og Earl i byen bruker de egne designede bankene `radiohost` og `radiohost-town`. Klonene `artbell` og `artbell-town` ble fjernet 18. nov 2026 etter Toms avgjørelse (import, casting og proveniensmapper er ute av Git; filene forsvant med nettutgaven samme dag).

## Tom 18. november: Earl, bilutstyr, Dale og notatboka

- **Earls stemme:** `radiohost_weathered` (Toms valg) på 1420 og i byen. Earl skal ha samme følelse og stemning som de gamle nattradioprogrammene, men aldri en klon av en ekte person.
- **Ekstralys på jeepen:** modellert og synlig bare når de er kjøpt i bilbutikken (`truck_lamps` $40, `truck_lightbar` $75).
- **Spotlys på veltebøylen ($35):** håndholdt lys til signalering. Blink med det teller for CE-5 bare ved ekte F-trykk.
- **Radio, CB og tenning** slås av og på med pekeklikk i bilen. Walkie kanal 3 svarer også på CE-5.
- **Dales opptak:** fem FF_ASK-opptak med små ASR-avvik (stedsnavn, nesten-like ord) er godtatt av Tom («godta dale»). Godkjenningen gjelder bare filene med de lagrede sha256-verdiene i `asr-review.json`; nye opptak krever ny godkjenning.
- **Notatboka:** Codex' tegnede grafikk ([FieldNotebook](../Design/World/FieldNotebook/DESIGN.md)) er grunnlaget. Kritikere vurderer resultatet mot designet før større endringer.

## Tom 17. november: oppstartsbåndet

Tom 17. november: oppstartsteksten («SARO / SYSTEM INITIALIZATION») og «PRESS ANY KEY» henger igjen fra webspillet og skal bort. I stedet starter spillet som en VHS-kassett sent på kvelden på 1980-tallet. Kode: `BUMPER-20261117`.

- **Innhold:** en animert logo i typisk 1980-tallsstil for Toms spillfirma, «Toms happy happy funtimes emporium», med advarsel, sporingsfeil og litt skurring. Først var planen at den amerikanske nasjonalsangen skulle bryte inn før menyen; det ble endret, se under.
- **Stil (Toms liste):** 3D-krom og gull, rutenett mot horisonten, lasere og stjernehimmel, lysspor etter bokstavene (Scanimate), fet retroskrift og neonskrift for «Home Video», syntfanfare med «whoosh», og båndets egne feil: sporingslinjer, flimring, fargeblødning og et varmt, litt uskarpt bilde.
- **Toms referansebilder** (advarselskort, fargestolper, varselplakat, sign-off) gir stemningen. Ingen tekster, segl eller ansikter hentes derfra, og ingen ekte etatssegl brukes.
- **Etter første utkast (Tom samme dag):** «Flott, nesten perfekt», men overgangen til nasjonalsangen fungerte ikke. Nasjonalsangen og flagget er tatt bort: logoen glitcher rett over til hovedmenyen. På veien glimter et romvesen av Roswell-typen inn to ganger, formet av selve TV-snøen, for uro og frempek: først stille, så nærmere, med munnen åpen mens ansiktet strekkes ut og glir vekk, som om det skriker.
- **Slik er det løst:** båndet spilles mens spillet laster. Åpningen varer 14,3 s. Logoen holder seg så i en sløyfe på fire sekunder til spillet er klart, og avslutningen (1,9 s) fører over i menyen, uten «PRESS ANY KEY». Etter at spillet er klart, hopper en tast, et museklikk eller en knapp på kontrolleren over resten. Automatiske prøver kjører uten bånd.
- **Gjenbruk:** bildepakken bygger på formatet til TV-programmet i spillet. Logoen, kortene, ansiktet og musikken lages av `Tools/bumper`.
- **Navnet på skjermen:** «TOM'S HAPPY HAPPY FUNTIMES EMPORIUM» med engelsk apostrof, til Tom sier noe annet.

## Tom 17. november: hendelser hver natt (hovedregel)

Toms formulering, gjeldende fra 17. november. Kode: `loop-r15a`.

**Hver natt skal spilleren få minst én merkbar hendelse å reagere på.** Det kan være et signal å undersøke, en endring å følge opp eller en trussel å håndtere.

- **Planlagte oppdrag og sekvenser starter garantert** når de står på planen: «Signalet ved Alderete» første natt, de store sekvensene natt 2 og 3 og ukesaken. Regissørskript og de store sekvensene kan starte tidligere på natta når det er ønsket.
- **Andre hendelser velges av den eksisterende hendelsesregissøren** ut fra situasjonen.
- **Netter uten planlagt innhold:** regissøren sørger for at minst én hendelse når spilleren før natta er over. Har ingen hendelse nådd spilleren innen et fastsatt tidspunkt, velger regissøren en egnet reservehendelse. **Reserven kan være rolig, urovekkende eller farlig.**
- **M1 er oppfylt når ingen netter er tomme.** En hendelse teller når den gir spilleren et merkbart signal eller en konkret endring de kan reagere på. Maskinprøven 14. november ga 3–7 hendelser per natt og ingen tomme netter; det er testresultatet. Minstekravet er én merkbar hendelse hver natt.

I koden: det fastsatte tidspunktet er gulvet kl. 02:00 (`S47Happenings` `FloorOpen`/`StepFloor`, 02:00–05:30, fra natt 2, ikke på planlagte netter). Det tilbød til nå bare rolige og urovekkende hendelser. Fra `loop-r15a` kan reserven også være farlig: én gang per natt avgjør en trekning med ukas faretall (0 natt 1–4, 0,5 fra natt 5, se kurven) om farlige hendelser som passer der spilleren er, prøves først. De følger sine egne regler (første dag, ro etter fare, høyst ett farlig møte per natt); passer ingen, prøves de rolige og urovekkende som før.

Utvidet samme dag (kode `loop-r16a`, `loop-r17b`, `loop-r18a`):

- **Søvn hopper ikke over natta.** Har natta ikke hatt noe merkbart, brytes søvnen ved 02:00–02:20 (på stasjonen, i felt og på motellet) så reserven kan komme. Dette går foran «aldri to netter på rad». **Rolige netter får være i fred** (Tom 17. nov kl. 16:20): på en rolig natt brytes ikke søvnen; er spilleren våken, kommer fortsatt én liten ting (kode `loop-r20a`). Motellets egen natt (håndtak, bil på tomgang, telefon) teller som merkbar.
- **Planlagt stor natt som ikke starter:** den holder reserven stengt bare til en time etter sin planlagte time (senest 04:30; 03:30 hvis timen er ukjent).
- **Hendelser hvor som helst (ANYWHERE):** en landing ingen så, meldes samme natt – sjåførens egne ord på CB i bilen, eller gjennom Dale på walkien når han kan høres. En fastkjørt sjåfør kan også nå spilleren til fots gjennom Dale. Kartmerke, «kjent» og «merket» settes først når meldingen faktisk er hørt; peilingen er vag (minst ±15°, aldri nærmere enn 5°). På SARO gjelder fortsatt én utpeking per natt.
- **Uro som forvarsel (UNEASE):** av og til (aldri natt 1, ~20 % i uke 1, ~40 % senere) kommer én uroting 10–25 spillminutter før en ekte hendelse den passer til (banking før øyne i vinduet, bilalarm før lys ved bilen, pust i telefonen før et anrop, fugler før en landing). Den teller mot nattas urogrenser. Reserven går alltid foran når natta ennå ikke har hatt noe merkbart.
- **Nærkontakt, Toms svar 17. nov kl. 16 (kode `loop-r20a`):** «skal være sjelden før 22» – før kl. 22 kommer feltbesøk og stedsbesøk bare på et lite mindretall av nettene (15 %, ett tall i koden); fra kl. 22 gjelder reglene for mørket ute som før. Ellers gjelder regelen på 25–50 % per natt ute («bruk 25–50 % regel», Tom 17. nov kl. 16:20); det legges ikke noe tak på tiden mellom 22 og 02. Natt 2–4: Tom spurte hva som er best for spilløkka. Valgt: nærkontakt følger farekurven de første dagene, så ingen feltbesøk eller stedsbesøk natt 2–4, tidligst natt 5. Grunnen: de første nettene skal lære spilleren at det lønner seg å dra ut, natt 2 og 3 har de store planlagte sekvensene, og det er fortsatt skummelt ute (skikkelsen i horisonten, glimt langs veien, uro, reserven). Tom kan overstyre. Tvungne starter fra F10 og prøvene går forbi de to nye reglene. Glimt, hint, uro og den fjerne skikkelsen er ikke nærkontakt og er uendret.
- **Kortere mottakeroverskrift (8a):** «tar senere» (Tom 17. nov kl. 16:20); uendret.
- **Ordkontrollen:** «Ignorer forbudt ord fremover» – ordlista i hendelsene (navn, merker, britisk stavemåte) stopper ikke lenger et bygg; det den finner, noteres i loggen. Testbeskrivelser over flere linjer leses ikke lenger som spillertekst. Ordkontrollene på butikk-, radio- og besøkstekstene er uendret.
- **Gratis lydeffekter:** «bruk mp3, ta de du synes er best, så mange som mulig, ikke nightjar» – CC0-opptak (Freesound) erstatter egne syntetiske effekter der målingene stemmer med tittelen; syntesen står igjen som reserve når fila mangler. Kilder og lisens i `Docs/Research/Assets/FREE_SFX_20261117.md` (kode `sfx-free-20261117`). Ingen har hørt på filene før Tom.

## Tom 17. november kveld: rask vei om dagen og flyten

Tom: «det har vært merkelig mye feil de siste dagene … Hva kan vi gjøre bedre så vi får tilbake den fine flyten vi hadde før?» og «vil ha rask vei om dagen, som gir omtrent halv leveringstid».

- **Det loggene viste (d85–d96):** seks av tolv leveringer hadde minst ett mislykket forsøk, og to til sto bak en som feilet. Ingen av stoppene var en feil i spillet: ustabile eller foreldede prøver, ordkontrollen, verktøy (kompilatoren på 24 GB, håndlagde leveringsskript) og venting ingen fulgte med på. Selvtesten vokste fra 4159 til 6696 kontroller på en uke.
- **Rask vei om dagen:** en levering om dagen går gjennom bygg og selvtest, og så pakking, prøve av kandidaten og installasjon. Mottakerprøven, bevisprøven, regresjonen og normalreisen kjøres én gang om kvelden på dagens siste bygg. Dette er regelen «iterer først» fra 30. oktober og 5. november brukt på flettegaten.
- **Uendret:** hver agentendring leses av en uavhengig gjennomgang før den flettes (det er der de ekte feilene er funnet), og dagens grener samles i få leveringer.
- **Verktøy:** ett fast leveringsskript, en vakt som sier fra når noe stopper, og én statuskommando (`Tools/mergegate/chain/`). En kandidatprøve som feiler etter bestått gate, prøves én gang til, og kontrollen føres opp for retting.
- **Nærkontakt, bekreftet:** «mente 22, kl. ti på kvelden. Å ha kun skumle ting etter 02 er for begrenset og gjør spillet mindre morsomt.» Skumle ting skal altså også komme før kl. 02; bare nærkontakt før kl. 22 er sjelden.

## Tom 17. november morgen: tallene fra nattskiftet

Toms svar på morgenrapporten. Kode: `loop-r14b`.

- **Økonomi runde 3:** «ta det du synes er best». Tallene under «Økonomi runde 3» gjelder som de står. Regningen over $80-taket varsles allerede to dager før og i ukeoppgjøret («WRITTEN OFF ABOVE THE $80 CARRY LIMIT»); ikke nytt varsel.
- **Glimt:** «oftere glimt». Kurven får eget `glimpse`-tall (1,0 / 1,0 / 1,1 / 1,25 / 1,45, slutten av måneden 1,6) i stedet for nærværstallet, som i uke 1 holdt glimtene nede. `horizon_figure` kan komme hver natt (19:30–02:30), `beam_figure` fra natt 6, `road_glimpse` fra natt 2 og høyst én gang per natt. Modell: glimt per kveld ute i uke 1 fra ~0,14 til ~0,6, med fjerne syn ~0,9. Ingen av dem blir fulle møter; mellomrommet på 2–6 min og mørkeregelen gjelder som før.
- **Fare:** «hev fare til 0,5». Kurven fra natt 5: 0,3 → 0,5; uke 2 0,4 → 0,6 og uke 3 0,6 → 0,7, så eskaleringen holder. Uke 4 0,85 og slutten av måneden 1,0 uendret.
- **Ingen fast garantert fare.** Som avtalt før (1. nov regissøren, 15. nov planlagte stedsscenarier, M1 «noe hver natt»): hver natt skjer noe tilfeldig, valgt av regissøren etter sted og situasjon. Gulvet mot døde netter finnes (`S47Happenings` `FloorOpen`/`StepFloor`, 02:00–05:30); se «hendelser hver natt» over for reserven. Det som er garantert er de regisserte oppdragene (Alderete, store natt, ukesaken) som kan legges inn for å gi spilleren et bestemt oppdrag.
- **Kortere mottakeroverskrift (8a):** vurderes; uendret til Tom bestemmer.
- **Runde 9a** (tegnede dagsspor, ekstra lapp mellom Alderete og gruva, betalt vindmøllebilde): «ja». Levert i d90.
- **Kjøring:** «litt fortere på grusvei og i naturen». Bilens toppfart på grus og løs mark er 17 % høyere (grus ~20 → ~23,5 m/s, mark ~12 → ~14 m/s); asfalt uendret. Lagt på bilens egen faktor (`S47Outfit` `StockLooseTop`), så underlagene og opptaksprøvene fra webversjonen står. Dekkene gir fortsatt mer.

## Tom 17. november: etter Wards vurdering

Tom svarte på kritikerens tre spørsmål om slutten av måneden i Freeform. Kode: `LOOP-R12A-20261117`.

- **ROUTING 7-telex etter vurderingen:** «tydelig». Morgenen etter at vurderingsbrevet er lest kommer én telex fra MERIDIAN / ROUTING 7. Den sier rett ut at kontrakten ligger over Wards kontor, at den henter originalene av alt arrayet tar opp som ikke passer med en kjent kilde, og at nettene 1.–13. april ble hentet i sin helhet fra operatøren før. Ordlyden følger utfallet (blir: kontrakten fortsetter; stenging: originalene hentes etter skjema før stenging) og sjekkvalget i SARO-KNOWS. Hva som er der ute, sies fortsatt ikke.
- **INVASION låses opp når vurderingsbrevet er lest** (alle utfall): «ja. (Men la være på Meny under utvikling)». Opplåsingen skrives til `S47Unlocks.json` og vises i en toast. Under utvikling står INVASION på tittelmenyen som før (`s47.invasion.Lock=0`). Andre store natt låser ikke lenger opp.
- **Etter «Stays»:** «rulletekst, deretter continue mulighet». Rulleteksten (samme som Storys) kommer når brevet er lest, ved første rolige stund på SARO om dagen. Deretter kommer en Continue-side tilbake til samme spill; ingenting nullstilles. Stengingsutfallene får det samme, og varselet og stengingen gjelder som før.

## Mørket åpner fylket, 17. november 2026

Tom 17. november: «Spill må gradvis eskalere i fare og horror. Spiller må motiveres til å utforske miljøet utenfor saro, skumle ting kan skje så fort det mørkner ute ikke bastant 02 og utover natten.»

Tidsnivåene fra 9. november (hint 18–24, glimt 24–02, fulle møter fra 02; uke 4 en time tidligere) gjelder nå bare på SARO (området og bygningene) og inne i andre bygninger. Ute i fylket, borte fra SARO og ikke under tak (til fots eller i bilen), åpner mørket nivåene:

| Uke | Glimt ute | Fulle møter ute | På SARO og innendørs |
|---|---|---|---|
| 1 (natt 2–7) | fra mørkets frembrudd (19:00) | fra 00:00 | glimt 24, fullt 02 |
| 2 (natt 8–14) | fra 19:00 | fra 23:00 | glimt 24, fullt 02 |
| 3 (natt 15–21) | fra 19:00 | fra 22:00 | glimt 24, fullt 02 |
| 4 (natt 22–) | fra 19:00 | fra mørkets frembrudd | glimt 23, fullt 01 |

- Dette overstyrer 9. november-nivåene for spilleren ute borte fra SARO. SARO forblir det relativt trygge knutepunktet; faren og gevinsten ligger ute.
- Første natt er forfattet og følger SARO-nivåene også ute; fylkets nivåer gjelder fra natt 2.
- Motellets gårdsplass regnes som SARO (den ligger i SARO-området i spillverdenen). Et besøk som startet ute før SARO-tiden, følger ikke spilleren inn under tak: går spilleren inn før kl. 02 (01 i uke 4), er besøket over uten bortføring.
- «Deres timer» ute starter like mye tidligere som det fulle nivået flytter seg ute, med nattens egne terninger; rolige netter er fortsatt rolige, og alt slutter fortsatt kl. 06.
- Mørket er solnedgang 18:27 pluss skumringen, kl. 19:00 (samme grense som rytmens «night»-timer). Stjernehimmelen er ikke endret.
- Hendelser som `director.json` holder til SARO alene (`areas: ["saro"]`, for eksempel tjenestegården, bilen på personalplassen og antennene) beholder SARO-tidene uansett hvor spilleren er. Forfattede tidlige starter (`early`) gjelder som før.
- Trekkene i `director.json` (per_night, kurven og klokkeslettene for trekkene) er ikke endret. Kode: `DARK-OUT-20261117` i `S47NightTiers.h` (`AtPlace`, `AwayOutdoors`).

## Økonomi runde 3 (17. nov, godkjent av Tom samme morgen)

Foreløpige designvalg etter en uavhengig økonomikritikk (pulten ga ~$434/uke mot felttak $35, feltarbeid gikk i minus fra uke 2, startkassen gjorde første kjøp meningsløse, taket kunne fylles risikofritt). Tom ser over tallene. Mål: å dra ut skal være beste vei videre (penger, utstyr, mysterium), pulten et trygt gulv, penger knappe nok til at kjøp er valg i uke 1–2, og risiko skal betale. Kode: `ECON-R3-20261117`.

- **Pultkort:** grunnsats $14 → $8 (eldre kort $6/$4/$2); bonusene som før. Godt kort $13, tre per natt ~$39. Opplæringskortet betaler fortsatt $20.
- **Felttak:** $35 → $60/uke, for kildebevis (bilder, prøver, opptak, avstøpninger, nattbilder ved en hendelse). Overstyrer «taket på $35 står» fra 14. november (punkt 4).
- **Småpenger:** souvenirkopier og radiotips betales utenfor taket, $3/dag samlet (lagres som `oddDay`/`oddPaid`, valgfritt).
- **Nærarbeid:** +$10 utenfor taket for et bevis tatt mens kilden var aktiv (fra den ble møtt til `Until`, eller en time når `Until` mangler) eller med vesenet i bildet (figurbilde). Én gang per bevis; vises i lønnstoasten som «+$10 close work».
- **Ukens nye slag:** «first of its kind» $15 beholdes; fra uke 2 gir første levering av hvert slag kilde i en uke +$10 utenfor taket (telles fra lagrede rader, ingen nye lagringsfelt).
- **Startkasse:** $120 → $60. Blits $32 og linse $48 uendret.
- **Strømregning:** feiltariff per antenne ute $1/$1,50/$2 → $2/$2,50/$3 (uke 1/2–3/4+). Østgreina (to reléer à $25, fire antenner) sparer $8–12/uke og betaler seg på 4–6 uker. Med alt ute $10–91. Første ukeregning med 12 antenner er $55; en ny pultspiller har ~$347 dag 7.
- **Geiger:** $25 på OPS, $22 i postordrekatalogen (posten er alltid billigere enn disken og OPS, før porto).
- **F10-turen** ga $5 gratis når kassa var under $5, og F10 kan åpnes i vanlig spill; gratispengene er fjernet.

Modell (kritikerens `model.py` med uke-spesifikke engangsbeløp), netto uke 1 / uke 2: pult $401/$394 → $246/$239; ett felttur per natt $462/$345 → $387/$300; maks felt $486/$323 → $431/$318. Feltarbeid etter egne kostnader i uke 2: −$14/−$36 → +$82/+$100. Pulten er fortsatt største enkeltinntekt; neste steg kan være at feltturer koster pulttid.

## Freeform er grunnspillet, 16. november 2026

Tom 16. november: «Fjern Story-modus fra menyen. Vi fokuserer heretter kun på Freeform som grunnspill og lar Reyes' historie bare være noe man finner hint om gjennom Freeform, som det er i dag. INVASION skal etter hvert bli en bonus som kan låses opp.»

- Story er fjernet fra tittelmenyen. «NEW GAME» starter Freeform. Story-koden beholdes (Freeform og prøvene bruker den) og utviklerflagg kan starte den; eksisterende Story-lagringer slettes ikke, men vises ikke i Continue eller LOAD CASE.
- Reyes' historie finnes bare som hint i Freeform, som i dag. Story-punktene i [TODO](TODO.md) er merket lagt bort.
- INVASION blir en bonus som låses opp senere (TODO: INVASION-UNLOCK).
- Fiende-AI-en lages som felles modul for INVASION og Freeform (TODO: ALIEN-AI).

## Rydding og refaktorering, 19. november 2026

Tom 19. november: «er det påtide med en refactor snart? fjerne gammel død kode og optimalisere?» → «kartlegging så rydding i nattskift». Kartleggingen ligger i `~/scratch-bm/refactor-20261119/` (`dead-code.md`, `cost.md`).

- **Story-koden fjernes** (Tom 19. nov; erstatter «Story-koden beholdes» fra 16. nov). Først flyttes det Freeform bruker ut av kapitlene (for eksempel annekset til SARO-strømmen), deretter fjernes kapittel 1–6, scenene SC04/SC08/SC11 og NEW STORY. Det felles (klokke, mottaker, dokumenter) og Reyes-hintene i Freeform blir. Gamle Story-lagringer kan ikke lenger åpnes.
- **De gamle bybyggene fjernes** (kino, 1420 AM, Feed & Seed, sheriff under `S47TownRemodel`), og `-S47TownRemodelOff` forsvinner.
- **Rå WAV komprimeres** i pakken: «Rå wav tar for mye plass». Dette avgjør SIDEBAND-STEMS-ADPCM; formatet velges etter det spillet kan lese, med lytteprøve A/B. Valgt 19. nov (d145): **Ogg Vorbis q6** for musikk, stammer og radioplater (2539 MB → 250 MB). ADPCM ga hørbar sus på stille flater og bare 4:1. Kopiene i `/Game/Audio/Music`, `Radio` og `Voice` kokes ikke. Tilbake til PCM: `S47_MEDIA_PCM=1` ved pakking eller `-S47MediaPcm` i spillet. Stemmebankene er fortsatt WAV.
- **FAB-asfalt overalt** og **ingen gamle Story-fjell** (`SM_Caliche_Mesas`); horisonten er `SM_FF_Range`.
- Ryddingen går i uavhengige skiver på nattskift, med flettegate per skive og normalreisen etterpå.
- Dette overstyrer «Story fortsetter når Freeform er ferdig» (6. november) og Story-på-Freeform-retningen (11. november).

## Samlet game bible og UFO-feltundersøkelser, 6. november

Tom bestiller alt spilldesign, gameplay og Story samlet i [GAME BIBLE](../Design/GAME_BIBLE.md) på GitHub. Hovedbibelen er samlet designfasit; gamle detaljplaner, originale kildepakker og produksjons-JSON bevares som sporbare vedlegg. Active beholder egne roller for status, oppgaver og vedtak.

Tom vil kunne følge UFO-observasjoner og nærkontakter utenfor SARO på tvers av motellet, byen, gården og andre spillbare steder: observere, fotografere, finne gjenstander og undersøke. Hendelser og etterspor bygger på eksisterende saksmotor, Director og fotoløkken. SARO er fortsatt arbeidssted og sted for analyse. Dette utvider D-23/D-25s første avgrensning til basen og byens forsyningsrolle; det opphever ikke Story-kanon.

Gården skal også gi skrekk: mange mystiske lys sett fra SARO, tur ut, søkbart forlatt gårdshus, mystiske ulyder, lett tåke og ubehagelig atmosfære. Noe rart kan skje, med mulig flukt eller bortføring og tapt tid i Freeform. Dette overstyrer eldre avgrensning mot tidstap for akkurat det nye Freeform-forløpet; Storys tilfeldige hendelser får fortsatt ikke hoppe over faste tidspunkt. Huset er ny designbestilling, ikke ferdig interiør; kuer og eksisterende gårdsadkomst bevares. Detaljert varighet, plassering og balansering er åpne i bibelen. Sikret arbeid og en praktisk vei tilbake skal bevares.

## Freeform først, 6. november 2026

Tom bestemte at alt til Freeform fullføres først. Story fortsetter når han er fornøyd med Freeform, fordi all mekanikk og grafikk da er ferdig. Eksisterende Story skal fortsatt bestå selvtestene, men Story-punkter venter med mindre Tom ber om dem.

Tom 7. november: Freeform går foran Story, og Freeform skal brukes til Story-elementer. Story tilpasses Freeform senere, så endringer i modeller, terreng og oppførsel skjermes ikke for Story.

## Toms avgjørelser etter kritikerrundene, 7. november 2026

Bygg: gårdshusets gamle boks og SARO utvendig må bli troverdige, og kontrollrommet mangler følelsen av et sted der folk har levd. Jeepen byttes til en generisk bil. **Sekskantgulvet i SARO byttes;** dette går foran `SARO_1986.md`. Spill: Tom er enig i kritikerens funn om hva som løfter spillet: dag til forberedelse, kveld til jobb, natt til fare, grunn til å dra ut og retning i uke to. Noe kan komme før kl. 01, så kl. 02 er ikke lenger en fast grense, men kvelden skal fortsatt være vanlig jobb. Tid skal ha en pris, og bortføring skal koste. Fremgang, godkjent av Tom: peiling fra antennene, nye steder, CB-radio og 1420 AM, lyskaster på bilen og magnetometer først; deretter feltlogger nr. 2, bedre film og kamera, sikkerhetslys og alarm på SARO, tillit i Caliche og feltseng og motellrom. Director og editor, godkjent av Tom: ett regelsett og en datafil, ikke omskriving, og en lokal nettside som editor, med rytmen først og saker etterpå. Ro etter fare gjelder alle systemer. Høyst ett farlig møte per natt: dør, stedsbesøk, `service_presence` og bortføring teller, ikke titting og lys. Datafilen overstyres i installert spill bare med egen startbryter. Story-filer er bare til lesing til Freeform er ferdig. Mer skal skje i løpet av en natt, og F10 skal kunne teste alt. Bakkens farger beholdes som installert i `d150d75d`, og fjellene får farger fra flyfoto.

Story: Tom 7. november: «Flat verden i Story utgår.» Story går over til samme verden som Freeform (relieff, fjell, veikant, gårdsbygg, bakke). Tom 7. november, retning for Story: enklere og med mer hvorfor. Kjernen er at Reyes ringer etter hjelp og Ortiz blir tatt, fordi han ringte. Story går over 3-5 kvelder og netter og ender i den faste finalen 14. april. Se [forslaget](../Design/Proposals/STORY_ENKLERE_2026-11-07.md), som går foran scenerekkefølgen og «én natt» i bibelen. Figur per jakt, åpent land under jakt og Earl er ikke avgjort.

Freeforms motivasjon, Tom 7. november: «Forrige nattvakt: Reyes fra Story mode.» Freeform foregår etter Story: Reyes og Ortiz er borte, og spilleren er ny nattevakt. Røde tråd er hva som skjedde med forgjengeren. Forslag fra Claude, gjelder til Tom sier annet: start mandag 28. april 1986; spilleren er ikke Reyes; Freeform viser bare utsiden (at han var nattevakt, forsvant 14. april, at Ortiz også er borte, at originalene er borte), aldri 47 sekunder, 1947-bildet, C eller den tredje silhuetten. SARO skal legges ned med mindre stasjonen virker; vurdering etter ca. 30 dager med ulike utfall, og spilleren kan dra og få egen slutt. Den tidligere Story-modusen brukte Reyes som spillerfigur. Gjeldende rolle og fortellerforløp er oppsummert i [game bible](../Design/GAME_BIBLE.md) og [UFO-historien over 30 netter](../Design/World/UFOHistorie30/README.md).

Dale, Tom 7. november: Dale er en sint tysker, og temperamentet er inspirert av Klaus Kinski. Han er en oppdiktet kontaktperson via telefon og walkie-talkie og møtes aldri fysisk. Temperamentet er inspirasjon: ikke navn, ekte sitater eller etterligning av den virkelige personen.

Dales stemme, Tom 9. november: Dale får en egen, oppdiktet stemme i stedet for Kinski-klonen. Tom ba ca. 14:00 om «stemme som du mener er best». Valget er designprofilen `dale_de_design`: en middelaldrende mann med lav stemme, der den tyske aksenten kommer fra modellen via en tysk prøvetekst. Ingen virkelig person ligger bak, og den er ikke en klone av en ekte stemme. Kinski-profilen brukes ikke til nye replikker. De gamle Kinski-takes i Story byttes før spillet deles. Maler med sted eller retning som settes inn under spillet, vises som tekst uten stemme inntil videre. Se `unreal/Narrative/DaleVoice/`.

Saker og OPS, Tom 9. november ca. 16:40 (svar på gjennomgangen i [SAKER_OPS](../Research/Gameplay/SAKER_OPS_2026-11-09.md)):
1. To lukkeregler beholdes, men saksarket sier tydelig hvilken som gjelder: prøvesak (svar med en gang) eller vurdering (svar neste morgen).
2. Første sak åpnes når jobben er registrert på OPS, ikke ved RETAIN på spoledekket.
3. Telex blir fysisk papir: svar og nattlogg rives av ved telexmaskinen.

Samme melding: byfolket skal ikke skli over bakken. Animasjoner fra andre figurer kan overføres (retargeting). Caliche trenger kanskje et par hus til, så folk har steder å bo. Kinski-opplesningen av papirer skal slettes.

Spilløkka, Tom 9. november ca. 18:20 (svar på [HELHETLIG_LOKKE](../Research/Gameplay/HELHETLIG_LOKKE_2026-11-09.md)):
1. Tråder spilleren knytter selv på pinboardet teller ikke som bevis. Tidsstempel og samme minutt bærer bevisene.
2. Høyst én utpeking per natt, og kort 3 er valget mellom jobb og tur ut.
3. Sak 0 og 1 får ingen prøve ute ennå. Det vurderes på nytt etter neste kritikerrunde.

Samme melding: mer nattradio. CB-radioen skal være i bilen. Testvinduer fra Unreal skal åpnes på venstre skjerm og ikke ta fokus fra det Tom gjør.

## Skrekk og bortføring over hele verden, 6. november 2026

Tom vil at skrekk og bortføring i Freeform også kan skje andre steder enn gården, for eksempel kirken, kinoen, fôrbutikken og bensinstasjonen. Inngangen er at spilleren ser rare lys eller får beskjed på walkie-talkie. Lys, spor, reaksjon og bortføring bygges derfor som ett gjenbrukbart system med gården som første sted. [Referanser til gårdshuset](../Design/Concepts/Farmhouse/README.md).

## Opptakslyd på slitt stasjon, 6. november 2026

Tom valgte at opptakslyd skal virke med redusert målehastighet. Slitasje gir en tidskostnad, men stopper ikke lydarbeidet. Originalen lagres i signaltid og spilles av i normal hastighet; under et saktere opptak høres vanlig mottakerlyd.

## Nattskift 4. til 5. november 2026

Tom bestiller arbeid på TODO så langt tiden rekker, med agenter og eksisterende harness, frem til 5. november kl. 08:00 Europe/Oslo. Gameplay-løkken beholder førsteprioritet. Fra 07:30 prioriteres sikring og nødvendige leveringskontroller. Én tung jobb om gangen; den samlede nattstartkontrollen av arbeidskopier og disk gjenbrukes gjennom skiftet. Ingen offentlig spillutgave er bestilt.

## Freeform-arrayets kapasitetsvirkning, 4. november 2026

Som implementeringsvalg for FF-ARRAY-CONSEQUENCES-01 bruker gyldige arraymålinger tilgjengelige antennepar relativt til fullt anlegg: `N*(N-1)/(27*26)`. Eksisterende minimum på 24 antenner beholdes. Det gir 100 % ved 27, omtrent 93 % ved 26 og 79 % ved 24; under 24 stanser opptak og arraykontroll. Dette er spillbalanse, ikke en full radiometersimulering. Trackingmotorer, lokal servicetest, intern åttesekunders referanse og verdensklokke beholder egne tider. Carrier lock viser fortsatt tuning, mens måleraten viser kapasitet; eksisterende lagret kvalitetsfaktor beholdes. Reparasjon gjenoppretter kapasitet fra faktisk antennetilstand, uten en ny lagringsvariabel. Toms vurdering av spillfølelse gjenstår.

## Adaptiv musikk og tydelig lyddesign, 3. november 2026

Tom ønsker VHS-lyd på startskjermen, mer urovekkende klang for skumle signaler og et iMUSE-lignende musikksystem som følger ro, uro og action. Morbidiums eksisterende musikkdirigent er gjenbruksgrunnlag for lydklokke og overgangsprinsipper, tilpasset Unreal og SIGNALs opptak. Viktige lytteøyeblikk og stillhet beholdes. Modem er fortsatt forbeholdt PC/dataoverføringer. Kontrollerte musikkfraser, tempo og separate instrumentlag må skilles fra frie overganger mellom dagens ferdige spor.

## Lydmotor og modem, 3. november 2026

Tom bestiller en lydmotor som kombinerer eksisterende lydopptak i lag og bearbeider dem til nye lyder. Modemlyder er reservert for PC-overføringer og lignende datakommunikasjon. De brukes ikke som array-, radio- eller VHS-forstyrrelser. Arrayets etablerte fire/sju-mønster beholdes. Oppskrifter og motor kan være offentlige; lokale referanseopptak holdes utenfor Git og offentlig distribusjon. Toms oppfølgende bestilling 3. november autoriserer eksplisitt klargjøring, pakking og installasjon lokalt med NASA, Nebula og de øvrige lydkildene; `--stage-runtime` er den bevisste inngangen. Se [lydverkstedet](../../unreal/Signal47/Tools/sound-workshop/README.md).

## Gameplay-løkken er førsteprioritet, 3. november 2026

Tom bestemte kl. 10 at gameplay og gameplay-løkken går foran grafikk og annet arbeid. Claude og Codex samarbeider om en engasjerende løkke bygget på gameplaygjennomgangen (GP-01 til GP-20) og sammenligningen med Signal Simulator, Voices of the Void og Greyhill Incident. Retningen er [saksløkken i Freeform](../Design/Gameplay/FREEFORM_CASE_LOOP.md): rutine betaler driften, mens spilleren tester forklaringer på avvik med fysiske forsøk; en konklusjon godtas bare når forsøkene støtter den. Arbeidsdeling føres i [OPPGAVER](../../unreal/OPPGAVER.md). Kritiske krasj- og verdensfeil beholder sin plass når de blokkerer spilling.

## Nattskift 2. til 3. november 2026

Tom bestiller arbeid med agenter og eksisterende harness frem til 3. november kl. 08:00 Europe/Oslo. Jeep ferdigstilles først; Codex fortsetter nå og samordner med Claude når hans nye tilgjengelighet begynner kl. 02:10. Dette er ikke en ferdigfrist for Claude. Etter Jeep skal Claude også hjelpe med prioriterte TODO-oppgaver og bruke agenter dersom kapasiteten tillater det. Fra kl. 07:30 prioriteres sikring, nødvendige leveringskontroller og morgenstatus. Den samlede ryddingen 2. november kl. 21:32 gjenbrukes gjennom skiftet. Bestillingen gjelder dette nattskiftet; ingen offentlig spillutgave er bestilt.

## UFO-regi og motorvei, 2. november 2026

Tom bestilte implementering med flere agenter og agent-harness ut fra fire visuelle referanser. Retningen er små røde/hvite lys over mørkt landskap, lys på fysiske flater, lav jakt langs veien, et avgrenset hvitt nærpass og en mørk finale med varm underside. Eksisterende modeller, vei og lagringer gjenbrukes; referansebildene er visuell veiledning.

Motorveihendelsen lar spilleren følge, stoppe eller kjøre videre. En egen følgevariant gir faktisk flukt. Maras forsvinning og spillerens observasjon av den er separate fakta, slik at bortvendt kamera ikke fryser historien eller gir en oppdiktet vitneforklaring. Spillerens/bilens eksisterende 47-sekundersregler beholdes. Fotodokumentasjon bruker eksisterende originalkrav og engangsregistrering. Dette er lokal spillimplementering; offentlig utgivelse er ikke bestilt.

## Gameplay og dokumentasjonsfoto, 2. november 2026

Tom har godkjent implementeringsplanen for SARO, Freeform og TAB-dagboken: seks tydelige hovedfaner, frivillige hint i tre nivåer, riktig neste handling på tvers av apparater, konsistente målinger og bevaring av eksisterende saker. Flere agenter implementerer og kryssvurderer; ekte tastatur-/mus-beta skal skilles fra utviklerfixturer.

Senere samme økt bestilte Tom fotografering av ukjente fenomener som del av inntektsløkken. Spillet handler om å undersøke stjerner, signaler og møter med det ukjente. Standard i denne implementeringen: ett tydelig, faktisk rendret og bevart fotografi kan registreres fysisk på OPS for $20 dokumentasjonskreditt per hendelse; samme hendelse kan ikke betale gjentatte ganger. Betaling beviser ikke objektets opprinnelse. Ordinær signaljobb gir fortsatt $20. Nye fenomener gjenbruker faktiske native aktører; tekst alene skal ikke representere en usett ku-abduksjon eller simulert sabotasje.

Toms eksempler omfatter UFO på himmelen, ku-abduksjon, skikkelser ved trafo og array, samt byobservasjoner varslet av sheriff eller radio. Skillet mellom implementerte hendelser og videre forslag føres i [TODO](TODO.md) og [status](STATUS.md). Ingen gjenstart av tidligere stoppet TODO-automasjon eller offentlig utgivelse følger av bestillingen.

## Nattskift 1. til 2. november 2026

Tom bestilte1. november arbeid fra kl.22:00 til kl.08:00 neste morgen, Europe/Oslo, for å gjennomføre mest mulig av TODO. Prioriter felles fysisk PC-betjening og lysstyring, deretter tydelig utstyrsrespons, etterprøvbare arbeidsrelaterte hendelser og skrekk som reagerer på spillerens handlinger. Se [nattprioriteringene](../Archive/TODO_FERDIG_2026-11-11.md#nattskift-1-november-kl2200-til-2-november-kl0800). Engangsbestillingen er avsluttet 2. november ved fristen kl. 08:00; trådautomasjonen `signal-47-nattskift-22-08` er slettet. Dette var ett nattskift, ikke en stående daglig bestilling. Vanlige prosjektregler om kildevern, reduserte tester, én tung jobb og samlet opprydding gjelder.

## Freeform-verdensprøve 1. november

Tom bestiller Survey Station01 åpen og tilgjengelig i Freeform, med kontroll av opplevd grafisk regresjon og ruten til/fra stasjonen. Alderete-avkjøringen ved SARO skal brukes som gårdsadkomst og åpnes; kuene knyttes til gården nærmere SARO, på høyre side etter motellet slik Tom angir. Dette overstyrer eldre avgrensning av gården som stengt bakgrunnsdekor. Ved motellet fjernes skiltet nærmest veien og det gjenværende får mer neon. De fortsatt rapporterte kontorveggene og brå verdensovergangene er åpne P1-funn. [Oppgaver og originalbilder](TODO.md).

## Pakkehåndtering og gjenbruk, oppfølging 1. november

Tom ønsker enkel billasting: Hold en pakkbar gjenstand og bruk egen parkerte bil for å legge den i lasterommet. Lasting prioriteres foran kjøring når hendene er opptatt, med tydelig kvittering og bevart cargo-tilstand. Den fremste gjennomtrengelige av to gjerderekker langs veien fjernes. Den gamle telefonkioskmodellen ved bensinstasjonen erstattes ved å gjenbruke den nyere modellen på andre siden av gaten. Se TRUCK-01, WORLD-03 og PHONE-01 i [TODO](TODO.md).

## Prosjekt og kanon

| ID | Beslutning | Grunnlag |
| --- | --- | --- |
| D-01 | Videre spillarbeid gjelder Unreal-utgaven. Web og Unity bevares som historikk og referanse. | Toms beslutning 22. oktober, [rotens AGENTS](../../AGENTS.md) og [Unreal-reglene](../../unreal/AGENTS.md). |
| D-02 | Spillet er kosmisk etterforskning ved SARO i New Mexico, 1986. Bevar 1420.405 MHz, 47 sekunder, 27 antenner og azimut 026. Spilltekst er engelsk, prosjektdokumentasjon norsk. | Gjeldende AGENTS og historisk kanonreferanse. |
| D-03 | Faktisk kode og siste relevante test-/leveringskvittering avgjør hva som er implementert. Designbilder, manus og en main-merge er separate fra pakket, installert og publisert spill. | Gjeldende arbeidsregler og [STATUS](STATUS.md). |
| D-04 | Lisensierte MetaHuman-/Fab-kilder og avledede private assets holdes utenfor offentlig Git. Bevar egne redigerbare kilder, proveniens og kreditering. | [Unreal-reglene](../../unreal/AGENTS.md) og de enkelte assetrapportene. |

## Historie: hvilke planer styrer?

Nyere eksplisitte beslutninger går foran eldre planer for den delen de endrer. De erstatter ikke automatisk alle andre krav.

1. **Toms siste direkte instrukser** gjelder først. Samlet spilldesign og det avklarte forløpet leses nå i [GAME BIBLE](../Design/GAME_BIBLE.md). Den godkjente [tidslinjen fra 29. oktober](../Design/Story/TIDSLINJE_SC01_SC13_2026-10-29.md) og [produksjonsmanuset fra 30. oktober](../Design/Story/PRODUKSJON_SC01_SC13.md) overstyrer de eldre tidene nedenfor. Punkt 2 til 5 er bevarte detaljkilders innbyrdes rekkefølge, ikke separate designfasiter.
2. **[Ny kveldsrekkefølge, 28. oktober](../Design/Story/KVELD_PLAN_2026-10-28.md)** styrer den endrede forbindelsen mellom SC01, signal/strøm, trafotur og SC02/SC03. Den senere mørke trafoturen og enklere SC01 overstyrer eldre rekkefølge der de er uenige.
3. **[SC02 til SC13-revisjonen](../Design/Story/HISTORIE_SC02_SC13_REVISJON.md)** styrer revidert dramaturgi og fire aktleveranser der den avviker fra den eldre planen. Ny talende sjåfør i SC12 og diktering av måletabeller er kuttet; H08/H09 er slått sammen. Dette er ikke en beskjed om å fjerne den eksisterende bakgrunnssjåføren i diner.
4. **[Implementeringsplanen](../Design/Story/HISTORIE_IMPLEMENTERINGSPLAN.md)** fører scenario-/verdenskontrakter og produksjonsgrunnlag under revisjonene ovenfor. Den gamle regelen om full separat levering per scenario er erstattet av fire sammenhengende akter og det reduserte testregimet.
5. **[MISSION_FLOW](../Design/Story/MISSION_FLOW_1800_ROSWELL.md)** og eldre detaljvedlegg brukes for kontrollverdier, bevis og delscener der nyere beslutninger ikke sier noe annet.

De engelske forfatterkildene i [Narrative/HorrorStory](../../unreal/Narrative/HorrorStory/README.md) er produksjonsgrunnlag. En skrevet scene er ikke en ferdig verdenshandling. Gamle lagrede saker skal ikke få retroaktive krav fra nye innholdsrevisjoner.

## Nye føringer fra spillprøven

Tom bestemte 31. oktober at **0.1, liten Roswell-alien**, kommer først: referansebilder, faktisk Tripo3D-modell, Blender-klargjøring, Unreal-import og bruk i spillets Glimpse-møter. Dette overstyrer arbeidsrekkefølgen, men lukker eller nedgraderer ikke de åpne krasj-/progresjonsfeilene. Den store jakt-alienen beholdes.

| ID | Beslutning | Konsekvens |
| --- | --- | --- |
| D-05 | Signalet rundt 00:13 skal utløse strømsvikten; trafoturen skjer senere i mørket, og første egentlige SC02-møte flyttes mot kl. 02. | Kvelds-/strøm-/reisekoordinatoren og relevante tekster må samordnes. Dette er pågående arbeid, ikke ferdig levering. |
| D-06 | SC01 skal bruke klask mot ruta og avtrykk, med enklere lampekontroll. | Ikke viderefør den tydelige hånden eller unødvendige turer inn/ut som fremtidig fasit. |
| D-07 | Rolig kveldsarbeid og uro skal fylle tiden før midnatt; nye hovedhendelser må passe den endrede rekkefølgen. | Kveldens oppgaver og SKY01 skal gi sammenheng uten tidlige alienmøter eller ventetid som innhold. |
| D-08 | Godkjent terreng/himmel, eksisterende interaksjoner og personlige lagringer bevares under visuelle forbedringer. Nye konkrete spillerfunn er åpne selv om en eldre leveranse bestod tester. | Følg [feilrapporten](Reports/PLAYTEST_TODO_2026-10-28.md); ikke lukk nye feil med gamle matriser. |
| D-09 | Første personpass er MetaHumans som stille stående/sittende mannekenger på de eksisterende stedene. | Radio-kvinne, røykende mann og diner-sjåfør får poserte statiske erstatninger. Bevar dagens servitrise og alle samhandlings-/tilstedeværelsesregler. [Produksjonskontrakt](../../unreal/Signal47/Tools/metahuman/mannequins-plan.json). |
| D-10 | Nanite utvides etter innhold og faktisk nytte, særlig tette solide miljømodeller. | Ingen global konvertering av vegetasjon, glass eller effekter; bevar RT-fallback og collision. [Kildegjennomgang](../Research/Unreal/UNREAL_SKILLS_2026-10-28.md). |
| D-11 | Den ønskede visuelle retningen er et troverdig retro New Mexico-motell og sammenhengende 1986-farger gjennom dag/natt. | Bevar keramikkmønster, mørkt trepanel, KELVORA-TV og de tre detaljerte bilene. Bare den dårlige blokkbilmodellen skulle bort. Fargeforsøk må passe dagens `M_WebTone`. |
| D-12 | Finalen skal vurderes med en stor, langsom UFO-avsløring bak to skybanker som velter fremover fra hver sin side. | SC13 er anbefalt hovedplassering. Konsepter er regi, ikke implementert effekt. [Finalenotat](../Design/Proposals/FINALE_CLOUD_TANK_UFO.md). |
| D-13 | Dales kontor skal være et personlig, rotete konspirasjonskontor fra 1986. Forbindelsesgangen skal få reell plass og bedre geometri; kontor/gang/dører prioriteres før arkiv/fotolab. | Toms føring 29. oktober. Bruk eide originalmodeller før ny modellering/Tripo, bevar fungerende dokumenter, nøkkel/skuff/dører, lysdrivere og Saved. Ingen kjøp eller automatisk fysisk Dale-scene. Tom godkjente den viste og installerte kontorpiloten fra PR251 30. oktober 2026; denne er visuell referanse for videre romarbeid. |
| D-14 | Tom 30. oktober ber om alle14 eksisterende Tripo-figurer importert og plassert som statiske mannekenger foreløpig. | Bruk eksisterende rolleankre og scenevilkår, bevar originalriggene og fungerende dialog. Tripo-servitrisen er reserve ved kjøkkenet; MetaHuman ved disken beholdes. Ingen ny animasjonsløype bestilles nå. |

| D-15 | SARO-gangen forbedres først, deretter kontrollrommet, med samme metode som visuelt godkjent Dales kontor. | Toms bestilling 30. oktober. Bruk eksisterende eide modeller, egne PBR-overflater og faktisk før/etter i Unreal; bevar fungerende spillankre og lagringer. Tom godkjente begge rommene for nå 30. oktober, for installert PR258. |
| D-16 | Troverdig 1980-tallsdesign er en kjerne i spillet. SARO skal ha gjenkjennelige instrumenter, møbler, telefoner, beholdere og tekstiler, med forskjellige materialer og funksjonelle detaljer. | Toms presisering og fire kontorreferanser 30. oktober. Nytt detaljpass prioriterer RX3 og gjenbrukbare Tripo-armaturer; plakater monteres foran maling og blokklær fjernes eller erstattes. [Analyse og føring](../Design/SARO_1986.md). |
| D-17 | Gjenbruk først ved 3D-arbeid. Søk i eksisterende prosjektassets, Toms Tripo-modeller og eide kilder før ny modellering; bruk egnede bibliotekmodeller når samlet kvalitet og tidsbruk blir bedre. | Toms bestilling 31. oktober etter gjennomgang av arbeidsprinsippet. [Konkret arbeidsflyt](../../unreal/AGENTS.md). Bevar plassering, retning, hengsler, gulv og interaksjoner ved teknisk utskifting; sluttkontroll i Unreal. Verktøyvalg er fleksibelt og innebærer ingen automatisk installasjon, betaling eller publisering av råassets. |
| D-18 | Prøv Toms nye Tripo-kjøretøy: truck ved dineren, politibil i politirollen og jeep som kjørbart SARO-kjøretøy. Den gamle SARO-trucken beholdes på sideparkeringen. | Toms bestilling 31. oktober under spilltest. Prøvebytte, ikke endelig kjøretøyvalg. Identifiser originalmodellene, klargjør i Blender og bevar progresjon, inn-/utstigning og lagring. PLAY-31-14 i [TODO](TODO.md) fører implementeringen. |
| D-19 | Bærbar SARO-walkietalkie på skrivebordet ved start, med pickup og uvanlig skurring nær aktive aliens. Alienmøter skal også ha et tydelig lydsignal eller en musikalsk markering, samordnet med radioen. | Toms bestilling 31. oktober. PLAY-31-20/21 i [TODO](TODO.md) fører implementering. Senere Dale-kontakt er foreløpig et forslag. Bevar eksisterende Rom6-radio og dens historie-/lydrolle. |
| D-20 | Stjernehullet skal være større og tydeligere; signalet klargjør meteorregnet, utgang fra bygget starter det, og nok meteorbaner skal gå bak og skjules av tomrommet. | Toms bestilling 31. oktober. PLAY-31-23 og gjenåpnet FX-01 i [TODO](TODO.md). Denne regien går foran tidligere hendelsesklokke alene og baner som bare unngår hullet. Bevar retning/antennekobling, lagring og fri kamerastyring. |
| D-21 | Dagens sammenhengende spill videreføres som Story med planlagt natt, personer, oppdrag og fast slutt. | Toms føring 31. oktober etter VotV-gjennomgangen. By- og motellreisene beholder sine begrunnede roller i historien. [Modusplan](../Design/Story/SARO_STORY_FREEFORM.md). |
| D-22 | Senere Freeform skal ha vedvarende dager og netter, SARO-arbeid og varierte tilfeldige hendelser, aliens og skrekk, uten Story-finalen. | Tom ba om separat modus. Freeform-grunnlaget er siden levert via PR297. Del SARO og relevante systemer, men gi modusene egne fremdriftsregler og lagringer. [TODO](TODO.md). |
| D-23 | Undersøkelsesløkken skal hovedsakelig foregå på SARO-basen, ved antennefeltet og i teknisk område. Første implementering styrker Story-kvelden før 00:00. | Toms bestilling 31. oktober: normalreferanse, avvik, fysisk kontroll, sikret bevis, sammenligning og forståelig neste handling. Gjenbruk Observing-kvelden, bevar den senere historieeskaleringen og gamle lagringer. VOTV-01 i [TODO](TODO.md) fører leveringen. |
| D-24 | SARO-utstyret får faste aktive roller, faktisk antennebevegelse og flere fysiske servicesteg i Story før midnatt. | Tom godkjente gjennomføringsplanen 31. oktober: Story først, S-03-service i flere steg, maskinregistrering og fysisk arkiv. Nabobygget føres til senere Freeform. [Plan](../Design/Story/SARO_STORY_FREEFORM.md#aktive-arbeidsstasjoner-og-antenneservice). |
| D-25 | Byen får en forsynings- og reparasjonsrolle i senere Freeform, med SARO som hovedarbeidssted. | Tom ba 31. oktober om å føre bensinstasjon, brukt/ødelagt utstyr, reservedeler og feeder-vedlikehold inn i planen. Første prøve er liten: sikringer, relé, aggregatdrivstoff, reservelager og enkelt døgnbudsjett. [Plan](../Design/Story/SARO_STORY_FREEFORM.md#byen-som-forsynings--og-reparasjonssted-i-freeform), MODE-03C i TODO. |
| D-26 | Freeform bruker vedvarende døgn, hendelsesregissør og fremgang gjennom mysterier og bedre base. | Tom godkjente gjennomføring: 75 aktive minutter per døgn innen valgt 60–90-minuttersramme, lokal recovery som standard og valgfri død/lasting per ny sak. Ingen våpen; bruk utstyr, dører, skjul og flukt. Fysiske besøk kombineres med tvetydige målefunn. [Gjennomføringsplan](../Design/Story/SARO_STORY_FREEFORM.md#godkjent-gjennomføring-vedvarende-døgn-og-hendelsesregissør). |

Tom utvidet 0.1 etter modellleveransen: Roswell-figurene skal ha nysgjerrig, sky AI med lusking/skjul, gode bevegelser og romlige småsteg/taklyder. Dev-menyen skal styre antall og velge stilleståing, aktiv lusking eller jakt. Dette er bestilt implementering; jakt blir et eksplisitt dev-valg, mens vanlige bakgrunnsmøter beholder den nysgjerrige rollen.

## Linux som distribusjonsmål, 31. oktober

Mottakerens Arch/niri/Nvidia-rapport understreker at Linux-distribusjonen skal beskrive faktiske arkitektur-, ABI-, driver- og øktkrav fremfor å kreve Ubuntu. Utviklingsmaskin og støttet spillermaskin holdes atskilt; kompatibilitet krever konkret grafisk prøve. [Linux-veiledningen](Guides/LINUX_RUNTIME.md) fører dagens krav og begrensninger. Bedre oppstartssjekker prioriteres i PLAY-31-38; Flatpak vurderes i SHIP-04 som tillegg, ikke som allerede vedtatt eller verifisert erstatning.

## Arbeid, testing og levering

- **Én aktiv status og todo:** Oppdater [STATUS](STATUS.md) og [TODO](TODO.md) ved relevante endringer. Nye leveringsnotater skal beskrive én leveranse og lenke hit for dagens status, fremfor å opprette konkurrerende «current»-dokumenter.
- **Arbeidsdeling:** [OPPGAVER](../../unreal/OPPGAVER.md) fører hvem som eier filene og den pågående jobben. `log.md` er append-only historikk, ikke en ekstra statusfasit. Bruk avgrensede subagenter aktivt med tydelige filansvar.
- **Test etter risiko:** Raske relevante kontroller og én målrettet prøve av det som er endret. Dokumentasjon trenger ikke motorbygg. Ikke fullmatrise per liten modell, menyfane eller PR. En nødvendig samlet kontroll før installasjon/offentlig release kjøres én gang; gjenta bare ved nye relevante endringer, feil eller konkret uavklart risiko.
- **Én tung jobb:** Blender, Unreal og pakking kjøres sekvensielt gjennom prosjektets vern. Ingen tester samtidig med Toms spilløkt. Ingen fremmed prosess stoppes for å skaffe testvindu.
- **Vanlig Git-levering:** Spill-PR-er går mot `main`; kontroller riktig head og relevante sjekker før merge og bekreft faktisk resultat. Gitt autorisasjon til vanlig PR/main-merge gir ikke automatisk autorisasjon til en ny offentlig spillrelease.
- **Lokal installasjon:** Bevar personlige Saved, testet payload og kontrollert tilbakekopi. Git-merge, lokal installasjon og offentlig nedlasting føres hver for seg.
- **Lagringsplass:** Behold gjeldende verifiserte testbygg og maksimalt to eldre komplette testbygg. Installerte standardfiler og aktive nødvendige kandidater vernes; kanonisk prune bevarer kilder, assets, Saved, logger og bevis.

Uavklarte eldre notater skal merkes og henvises til gjeldende beslutning. De slettes ikke og blir ikke automatisk gjort til nye oppgaver bare fordi et gammelt avkrysningsfelt står åpent.

## Fysisk betjening og oppgavevariasjon i Freeform, 1. november

Tom ber om at PC-handlinger utføres på selve maskinene i spillverdenen, med arbeidsdeling mellom status, mottaker, tracking og OPS. Lydsammenligning får fysiske kontroller ved telefonens spolebåndutstyr. Dette er aktivt arbeid: klokke, antenner og hendelser fortsetter ved utstyret; pausemenyen holder tiden. Fysiske dokumentoriginaler beholdes ved skriver og arkiv.

Bensin skal kunne kjøpes fra bensinstasjonens faktiske REGULAR-pumpe til den parkerte servicebilen. Levering og betaling følger samme måler; lasting skal ikke gjenta en betaling. Eksisterende aggregatkanne og nødvei beholdes.

Tilfeldig variasjon bygger på eksisterende kontekststyrte hendelsesregissør og en avgrenset dagskortgenerator. Generatoren varierer støttede kilder og faktiske måleinnstillinger, bevarer oppgaven gjennom lagring og lager ingen ubegrensede tekstoppdrag uten tilhørende spillhandling. Vedlikehold følger faktisk utstyrstilstand. Flere hendelsesfamilier og langsiktig balanse føres videre i TODO.

Tripo-bilen, Tom 8. november: git-historikken skrives ikke om. Modellen ble laget på betalt Tripo-plan. Bilen skal ligne mer på en jeep og være mindre kantete, uten varemerker eller kopiert design.

Hendelser hvor som helst, Tom 8. november: gårdens hendelser skal kunne komme ved nesten alle bygg i verden, som landing i ørkenen eller som noen som sitter fast langt ute og ber om hjelp. Stedet trekkes tilfeldig (med frø), ikke fast på gården hver gang.

Prioritet, Tom 8. november: hendelser og elementer som mangler går foran perfekt grafikk. Interiørmodeller kan gjenbrukes flere steder.

Nattskift og tre valg, Tom 8. november ca. 22:30: (1) stemmevalg som viser til ekte personer får navn fra spillets egen verden (Night Narrator, Dale, Earl på 1420 AM); (2) i Freeform kan man bare lagre på SARO, men spillet lagrer alltid automatisk når man drar fra SARO; (3) Tripo3D-modellene kommer fra Tom 9. november. Nattarbeid gjennom TODO til kl. 10:00 9. november.

HUD og kart, Tom 8. november ca. 23:10 etter mockupene: kartet skal være det detaljerte USGS-kartet fra mockupen. HUD: batteri med fem streker; LCD-klokke som i C, men mindre og svakere; pågående oppdrag ikke som digital tekst, men håndskrevet som i C; ikke bilradiolooken fra C; oppgavelinja toner ut etter seks sekunder; walkie-bølgen vises bare når noen sender. Ny mockup (D) før bygging.

HUD D valgt, Tom 8. november ca. 23:40: LCD-klokke fra C (mindre og svakere), håndskrevet oppdragslapp på kassettomslag som toner ut etter seks sekunder, batteri med fem streker, walkie-linje bare ved sending. Fargevalg for batteri og walkie vurderes i en egen kritikkrunde før bygging.

HUD-farge, Tom 8. november ca. 23:55: V4. Klokke og batteri i samme turkis (VFD/LCD), walkie- og CB-linja i ravgult, CB og walkie skilles på teksten; lavt batteri skifter til rødt. Spilleren kan velge HUD-farge selv i innstillingene (Station teal som standard, Amber, Phosphor green, Paper white, Red night).

Pengeløkka, Tom 9. november ca. 10:50: mindre betalt per jobb (ca. $12–14) med tillegg for godt utført arbeid; tid som valuta nr. 2; utgifter som vokser med uka; oppgraderinger som åpner utforsking, og bilen oppgraderes (raskere, mer lasterom osv.) i stedet for nye biler; penger fra etterforskning med tak; mål saldo $0–150 ved ukegjennomgang med to jobber per kveld. Første uke skal ha en stor natt (natt 2 eller 3) etter ca. 02:00. Wards første brev nevner kravet om en sak ført gjennom. Unarius-klippet vises også på andre tv-er (f.eks. Dales kontor) i både Freeform og Story; rettighetene er ikke avklart, og klippet ligger bare lokalt. Spilleren starter foran postkassen første gang. Bakgrunn: [pengeløkka](../Research/Gameplay/OKONOMI_LOKKE_2026-11-09.md).

Tidsnivåer for det uforklarlige, Tom 9. november ca. 11:45 (erstatter «ingen alien før ca. 02:00»): 18–24 vanlig jobb med hint som kan bortforklares (fjerne lys, lyder, radio, data som ikke stemmer, øyeglimt langt unna); 24–02 glimt (silhuett i kanten av lykta eller langt ute, noe som krysser veien langt foran bilen; aldri nært, aldri kontakt, ingen bortføring); etter 02 fulle møter. Forfattede store netter og regissørskript kan starte tidligere når det er satt med vilje, og grensene kan krype litt tidligere i uke 4.

Bildetaket, Tom 11. november morgen: ukestaket for fotokostnader blir værende på $35 (forslaget om $80 er avvist).

Story bygger på Freeform, Tom 11. november: alt Freeform har av ressurser og funksjoner brukes også i Story: samme terreng og fjell, samme grafikk, samme systemer. Story skal ikke ha egne fjell, egne kart eller andre grafiske forskjeller. Eneste forskjell: Story er en klart regissert utgave av Freeform med en konkret historie og hendelser som spilles gjennom én natt, med begynnelse, midte og slutt. Retningen er alltid fra Freeform inn i Story; Freeform endres ikke for Storys skyld. Erstatter tidligere egne Story-oppsett der de avviker.

## Gjentakelsesprøven fjernet, 13. november

Tom 13. november: gjentakelsesprøven er fjernet («bare fjern prøven, den er for dårlig til gameplay»). «Repeat in the same window» tilbys ikke lenger i THE REPEATED INTERVAL, THE SAME MINUTE eller THE PRINTED MINUTE, og saksbrett, kveldens plan, HUD, notatlapp og records-telex nevner den ikke. De to prøvene som er igjen (aggregatstrøm og ved siden av kilden) skiller alle tre forklaringene i hver av de tre sakene. Tittelen THE REPEATED INTERVAL står, den beskriver signalet. Eldre lagringer: en planlagt gjentakelsesprøve fjernes stille ved Continue, et allerede tatt opptak blir vanlig arbeid, og et lagret resultat gjelder fortsatt som bevis.

## Tom 13. november: spilløkka etter kritikerrunden

Tom godkjente anbefalingene etter de to kritikerne 13. november («gjør som du anbefaler»).

- **Nattevakta (LOOP-NIGHT-WATCH, kritikerfunn 2): arbeidet flyttes mot natta.** Fra dag 2 er det ukentlige tredjekortet (hydrogendrift eller Virgo A) nattevakta: kilden er oppe mellom 01:15 og 01:45 (foreslått 01:45–02:15), kortet arbeides på SARO inn i to-timen, og det venter fra 04:00 til neste natt. Samme kort, samme lønn og samme trinn; bare vinduet flyttes. Kortet hører til skiftets dag (08:00–08:00) og betaler som på sin dag. OPS foreslår ikke hvile fra 19:00 til 02:30 fra dag 2, med mindre spilleren er utslitt (trøtthetsregelen); hvilereglene og prisene er uendret. Første natt (dag 1, også Story-netter) beholder sine egne korttider, og lagrede kort beholder tidene de fikk.
- **Tett kveld (LOOP-NIGHT-WATCH, kritikerfunn 5): de to første kortene åpner nesten samtidig.** Pekekorset er oppe kl. 19:00 og pulsaren rundt 19:30 (19:20–19:40). Fra omtrent 20:30 til nattevakta er tiden spillerens egen: peilelappen på kartet, kameraet eller byen. OPS og notatlappen sier det rett ut.
- **Nattevakta går foran reparasjonsmålet om natta (LOOP-NIGHT-WATCH, Tom 13. november: «nattevakta gå foran»).** Fra 19:00 til nattens kort er gjort eller nattevakta har stengt kl. 04:00, kommer kveldens kort og nattevaktbeskjeden («the time is yours») foran stasjonsmålet, også når spilleren har delene til reparasjonen: på HUD-kortet, OPS, arbeidsstasjonenes NEXT-linje, notatlappen og i notatboka (der står nattevaktkortet over målet). Målet er aldri borte: det står kort etter nattevaktlinja, slik 01:06-linja alt gjorde. Når vakta er gjort, står «paid work is done … or rest» foran et mål som venter på dagslys. Om dagen leder reparasjonen som før. Hva reparasjonen krever og når den kan gjøres, er uendret.
- **Bevismappene gir noe (LOOP-DOSSIER-GIVES-20261113, → M3, M4).** Et trinn i en mappe er ferdig først når spilleren merker det og det får en følge. OUTLINE: stedet der mappa først ble logget ute, blyantføres på feltkartet med «UNKNOWN n» ved siden av. MARKS: arrayet kan peke ut én gang mer enn nattens ene peiling, én gang per mappe, med den vanlige målrekkefølgen, aldri på den store natta, aldri for første dags gratis lapp, og alle tidsnivåer og andre avslag gjelder. Lappen, toasten og kveldens plan sier «the station knows what to listen for now», uten å nevne hva. HABITS: kveldens plan får én linje med timene mappa er logget på så langt. Under trinnet på THEM og på permens UNKNOWNS-ark står én linje om hva trinnet ga. Ingen ny mekanikk; spillet navngir fortsatt aldri et slag, og sølvmannen og den som lyser stopper på MARKS. Se [EVIDENCE_SPECIES](../Design/Freeform/EVIDENCE_SPECIES_20261113.md#følger-av-trinnene-13-november).
- **Regelen om tapt tid blir lesbar (LOOP-GONE-LEGIBLE-20261113, → M7).** Regelen og farenivåene er uendret (tre strekk med tapt tid, så får en annen posten; «Not yet» som før). Dr. Ward sier den nå før den kan slå til, i sine egne kanaler: et brev fra kontoret hennes etter første strekk (nytt, «ward-hours», samme postgang som brevet etter andre strekk og derfor i postkassa med neste runde), brevet etter andre som før, men med «It has happened twice», en setning i mandagsnotatet også etter første, og en linje når spilleren spør henne om vurderingen på telefonen. I notatboka (WHO & WHAT, DR. WARD) står hennes ord i blyant: én gang, så to ganger. Aldri hvordan det skjer, aldri ordet «taken», og ingen ny advarsel etter det tredje.
- **Peilingen er siste side i avvikspakken (LOOP-SLIP-IN-PACKET-20261113, → M3; Tom «1: ja»).** Et avvik som registreres på OPS, gir ikke lenger en egen peilelapp bak pakken. Peilingen avgjøres ved registreringen med de samme reglene og i samme målrekkefølge (én utpeking per natt pluss mappenes ekstra, aldri på den store natta, første dags gratis lapp, ukesaken uendret), og nattens utpeking brukes da. Den skrives som pakkens siste avsnitt, «OFF-BEAM BEARING», med retning, spredning, sirkelen på kartet og «GOOD UNTIL NOON», på samme utskrift og med én henting. Når avviket kom av noe som er ute i natt og peilingen peker på det samme, sier avsnittet det i spillerens egne merker («the extra ticks between your MARK IN at 9.0 s and your MARK OUT at 13.0 s came in on this bearing»), aldri hva det er; ellers sier det at peilingen ble logget med registreringen og ikke sier at de to er det samme. Toasten, sirkelen på kartet, NOW-raden, feltnotatet `bearing_dN` og notatbokdokumentet «Bearing slip, D0N» kommer når pakken hentes. Rutinearbeid som gir peiling, beholder den egne lille lappen. Eldre lagringer: en lapp som alt står på skriveren, hentes som før; en pakke registrert før denne utgaven har ingen peiling i seg.
- **Nøyaktig arbeid lønner seg (LOOP-CAREFUL-PAYS-20261113, → M3, M2; Tom «ja»).** Rentopptaksbonusen ($3) betales bare når spilleren tok himmelfiksen selv: trakk assistenten siktet inn (assist i gang ved låsen), står det «FIX BY ASSIST / NO CLEAN BONUS» på kartet, i mottakerens beskjed, på kortets betalingslinje og i lønnslinja. Hintet etter 6 s koster ingenting. Den programmatiske veien (`AcquireSky`: boter, tester, kortspilleren) regnes som håndfiks, så økonomitestene og kortspilleren betaler som før; en eldre lagring uten opplysningen betaler også som før. For et avvik tar hver av to ting ett trinn av peilingens spredning og sirkelen, på samme stige som reparerte grener (40/20/12/7/4 grader, 450/320/240/180/140 m), aldri forbi det smaleste: en himmelfiks uten assist, og egne merker tett rundt tikkene (dekker tikkene 9,3–12,6 s med høyst 1 s til overs til sammen; 9,0–13,0 er tett, 8,0–13,5 ikke). Pakken sier hvorfor på én linje («HAND FIX / MARKS TIGHT: AREA NARROWER BY TWO STEPS.»), eller hvordan det kunne vært smalere. Målet står fortsatt inne i sirkelen (`RingOf`).
- **Avviket kan komme på alle kort etter uke 2 (LOOP-ANOMALY-ANY-CARD-20261113, → M7; Tom «ja»).** Fra dag 15 kan opptaket som blir rart av det som er ute i natt, falle på pulsarkortet eller tredjekortet (hydrogendrift eller Virgo A, nattevakta), ikke pekekorset: 3C 286-opptaket kan være 12 s og slutte før siste ekstra tikk (12,6 s), og det har sitt eget fempunktskors. Frøet og dagen velger dagens bærer; det andre kortet kan ta det bare når bærerens kort er gjort uten avvik. Høyst ett per natt, og alle gamle porter gjelder (stor natt, ukesak, første dager, Story, nattens utpeking). Instrumentfeilene til Director blir på pulsaren. Ekstratikkene høres nå live på kortet som bærer dem, og nattens signatur under støyen følger opptaket, ikke kilden. Lagrede kort beholder avgjørelsen de har.

## Tom 13. november: oppgavelista (ti endringer)

Tom spilte d68 og sa at spillerens oppgaveliste ikke fungerer godt nok: jobber kommer forvirrende, og det er for mye rot. To kritikere gikk gjennom den, og Tom godkjente alle ti endringene («Godtar ti endringene»). Ingen ny mekanikk, ikke noe nytt innhold, lagringer fra før virker. Kode: TASKS-TEN-20261113.

Tre givere, ikke flere. **STATION** gir det som har lønn og klokke: jobbkortene, avvikspakken, sakstestene, reparasjonene og arbeidsordren. **WARD** gir brevene, mandagsnotatet, ukerapporten og vurderingen. **THE LAND** gir nattens peiling, mappas ekstra peiling, ukesaken, de store nettene, det Dale ber om og sporene. Hva THE LAND er verdt, står alltid som «unknown».

1. **Hovedlinja blir stående.** HUD-kortet forsvinner ikke etter sju sekunder: det legger seg lite og svakt i hjørnet, uten bevegelse, og lyser opp igjen når oppgaven endres. Det skjules som før (paneler, søker, regissørkameraet, bølgeskyteren, holdte scener).
2. **Én dommer.** HUD-kortet, pausemenyens TONIGHT-Next, notatbokas pil og arbeidsstasjonenes NEXT kommer fra én rekkefølge: HUD-stigen (den trengte minst kode, fordi den allerede kjenner blokkeringene og alle trinnene; notatet følger raden stigen velger). Rekkefølgen: blokkerer nå (papir på skriveren eller telexen, strøm, et opptak midt i, RETAIN) > et vindu åpent nå > et betalt kort som er oppe > nattevakta eller kveldskortet med tid > en frist før middag (peilelapp, rapport, verdt en titt, det Dale ba om) > fri tid. Nattevakta går fortsatt foran reparasjonen om natta; om dagen med delene i hånd leder reparasjonen fri tid som før. Motsigelsen «bli i bygningen til morgenen» mot «gå ut med kameraet» er borte.
3. **Status- og ventelinjer er ikke oppgaver.** «YOU / Tired», postflagget, pakke ventet, «SARO under review», ryktet om pusteren og «Job cards: N open» står ikke på lista. Der en påminnelse trengs, er den et merke (postflagget på kartet, trøtthetens egne tegn). «Waits for daylight» står bare som halvlinja etter nattas siste linje. Mappas timer (HABITS) står under OPEN MATTERS.
4. **Jobbkort telles på én måte overalt** (HUD, notat, NOW, kartets OPS, OPS): kortene som er oppe nå. Et kort som ikke er oppe, navngis med vinduet sitt og telles aldri som åpent.
5. **HUD-linje 2 og GUIDE-sidas «Tonight's list» er fjernet**; over NOW står bare ukelinja.
6. **TONIGHT-kortet i pausemenyen har høyst fire linjer**, gruppert WORK (kort, saksvinduer, resultatark) / FOLLOW-UP (peilingen, verdt en titt, rapporterte lys, mappas ekstra peiling, det Dale ba om) / YOUR OWN TIME (kamera, reparasjon med deler, runden, posten), og én linje «+N open matters» som peker til notatboka. En sak kommer inn når den kan gjøres før 08:00 og har tidsramme, og går ut når den er gjort (krysset av til 08:00 som før) eller når vinduet stenger.
7. **Det Dale ber om, lagres.** Hver gang han ber om noe på walkien («get outside and look», «put it on your map», «write it in the night log»), blir det en rad «DALE ASKED / …» under FOLLOW-UP på NOW og en linje i nattloggen, i hans egne ord; krysset av når det er gjort, borte kl. 08:00. Ingen ny replikk.
8. **En planlagt sakstest er ikke en «unfinished observation».** Den står på sakens egen rad og telles ikke blant kortene. (En sakstest-jobb har ikke datert vindu etter at gjentaksprøven ble trukket; feltkontrollene som venter på vinduet sitt, navngis med tid.)
9. **Hver rad har giver, vindu og verdi i fast kortform**: «STATION / 01:45-02:15 / $19», «WARD / by Monday / counts for the review», «THE LAND / until noon / unknown». Handlingen står med stedet først og én setning, uten «THEN» og uten rådsetning. NOW får en andre seksjon, OPEN MATTERS, gruppert Cases / Station (arraykjeden og arbeidsordren som én rad med neste steg inne) / Post / Unknowns / Ward (med ukerapporten, som før bare sto på OPS), uten haker; en sak kommer inn når den kommer og går ut først når den er lukket.
10. **Spilleren kan feste én rad** («dette gjør jeg»): F2 eller høyre stikke (eller Enter på en rad uten FOLLOW) på en NOW-rad, med stjerna som forfallsfanene bruker. Med feste viser HUD-linja den festede sakens neste steg; det som blokkerer nå bryter fortsatt gjennom, og én linje «CLOSES HH:MM» kan stå ved siden av når noe annet stenger innen 30 minutter. Uten feste velger dommeren som i punkt 2. Et feste der vinduet har stengt, blir inaktivt og fjernes kl. 08:00. Lagret med notatboka.

## Tom 13. november: musikksystemet heter SIDEBAND

Tom: «Heretter kalles den Sideband.» Navnet gjelder det iMUSE-aktige musikksystemet: musikk som reagerer sømløst på det som skjer.

- **Hva det er:** musikken er bærebølgen, og spillets tilstand former den. Systemet har to deler: fargebussen (fire bånd som farger musikken i sanntid: WORN, BROKEN, WIDE, FAR) og kanalene (lagene i de egne stykkene, som tas inn og ut etter spenningen og bytter på taktstrekene).
- **Navn i kode og dokumenter:** `S47Sideband`. Brukes fra første linje når fargebussen bygges.
- **Status:** Tom hørte begge prøverundene 13. november og godkjente dem: «Likte alt. Bygg Sideband og Flares.» Kodet samme dag, ikke bygget og ikke hørt i spill. Beskrivelsen står i [SIDEBAND](../Design/Audio/SIDEBAND_20261113.md).
- **FLARES er den tredje delen:** en mørk bunn som bare finnes inne i en hendelse, og høyst ett musikalsk slag per hendelse, valgt etter tidstrinnene (hint, glimt, fullt). Den milde BROKEN gjelder. FLARES tar over bunnen og treffet fra den kjøpte møtelyden når filene finnes: én eier per jobb, aldri to bunner eller to treff for samme hendelse.
- **Lisens:** Tom bekreftet 13. november at Function Loops-lisensen tillater kommersiell bruk. Råfilene fra pakken legges aldri i Git og følger aldri med spillet; bare bakte og bearbeidede former gjør det.
- **Grenser:** fargingen skal aldri dekke tale eller signallyder, og det skal finnes en innstilling for å skru den av.

## Tom 14. november: feltundersøkelser med kilder

Tom la fram [forslaget om randomiserte feltundersøkelser](../Design/World/FreeformFieldResearch/FORBEDRINGSFORSLAG.md), tre kritikere vurderte det ([kritikken](../Design/World/FreeformFieldResearch/KRITIKK_20261114.md)), og Tom bestemte dette. Gjelder Freeform; Story beholder sine forfattede hendelser.

1. **Nærkontakt og bortføring før kl. 02: ja, sjelden.** Nærkontakt blir vanligere utover natta. Går spilleren tett på et aktivt fenomen tidlig, kan det oppdage og forfølge, med bortføring som mulig utfall. Alltid lesbare tegn og en mulighet til å trekke seg unna. Dette endrer tidsnivåene fra 9. november for Freeform.
2. **Høyst ett farlig nærmøte per natt** som startverdi, på tvers av feltet og SARO. Fjerne lys, spor etter en landing og de små grå som nysgjerrig undersøker SARO kommer i tillegg. Går et besøk over i jakt eller bortføring, bruker det samme grense.
3. **Jobbkortene er grunnlønna.** Det sene nattkortet blir fleksibelt når det kolliderer med en aktiv feltundersøkelse: det kan tas senere uten lønnstrekk. Rutinen består, og et ferskt spor kan følges.
4. **Feltgrensa på $35 i uka står** i første spillprøve. Mål hva film og drivstoff koster i en vanlig feltuke, og hev grensa hvis et par gode undersøkelser tømmer potten. Betaling én gang per kilde og bevistype; avstand gir ingen bonus.
5. **Første time:** én vanlig signaljobb, så ekstra puls som første avvik å følge. I første spillprøve er årsaken den lokale senderen ute, så hele turen prøves (bånd og peiling, feltmåling, oppføring, betaling). I vanlig Freeform trekkes årsaken mellom utstyrsfeil, sender og ukjent fenomen. Landing eller bortføring den første timen er mulig, ikke garantert.
6. **Når et bilde teller som bevis** (erstatter «fotokrav per møte»): et møte kan arkiveres med lyd og observasjon uten bilde; et brukbart bilde fyller ut utseendet i oppslagsverket. Et bilde tatt før en bortføring teller hvis originalen er sikret.
7. **Bevis er mer enn bilder:** prøver fra bakken, blod, rester og lignende, med opphav (sted, tid, kilde).
8. **Peilinger:** én peiling per kilde, med et samlet tak (erstatter «høyst én utpeking per natt» fra 9. november).
9. **Rekkefølge:** kritikkens trinn 1–3 først (kilderegister, ekstra puls med tre årsaker, betaling per kilde og bevis med fenomenoppføring). Samme avvik prøves med alle tre årsakene.

## Tom 14. november kveld: kaffe, søvn, røyk og gjenstander

Etter tre kritikere på Toms notat om kaffe, røyking og søvn (oppsummert i [kritikken](../Design/World/FreeformFieldResearch/KRITIKK_20261114.md), seksjon «Kaffe, røyk, søvn og gjenstander»). Gjelder Freeform.

1. **Ingen ufrivillige blunder i feltet.** Tretthet varsles med gjesp og tunge øyelokk; spilleren velger selv å sove. Ingenting tar styringen av mottakeren eller bilen.
2. **Kaffe er gratis på SARO og kjøpes på Mesa Diner.** **Termos i bilen:** fylles gratis på SARO.
3. **Nattkortet holdes bare av feltarbeid**, ikke av søvn.
4. **Pause på trappa** (kaffe, røyk eller et stille minutt) gir et stressfall som merkes i pust og syn; uten at det merkes, kuttes det etter spillprøven. **Røykepausen** kommer sammen med koppen; gløden som kan røpe spilleren venter. Aldersgrense og butikkregler for røyking sjekkes før utgivelse.
5. **Ingen hender:** bare gjenstandene vises i bildet når de er i bruk (walkie eller lykt til venstre, geiger, kopp, sigarett eller stein til høyre). Koppen kan tas opp og settes ned og står der den ble satt.
6. **Inventaret** vises samlet i notatboka i fire grupper (på meg, feltkofferten, bilen, SARO), uten rutenett og uten ny lagring.
7. Trinn 1–4 (plassering i bildet, synlige gjenstander, kopp og sigarett, inventarvisning) i nattskiftet 14.–15. november.

## Tom 15. november: spillprøven av d74 og kvelden etter

Toms valg under og etter spillprøven av d74. Funnene står i spillprøvenotatene, og rettelsene er flettet (STATUS, d75).

- **Farlige møter:** fra dag 22 er to farlige møter per natt tillatt.
- **Repoet:** satt privat igjen 15. november. Endres bare av Tom.
- **CB-lyd:** «ja, vi prøver». Ekte mumling fra et offentlig CB-opptak i stedet for hvit sus; hver replikk er en egen sending med squelch og hale. Tom etter prøven: «CB virker greit nå.»
- **Alt som sender spilleren ut** skal gi tydelig melding, en linje i NOW-lista og et kartmerke.
- **Loggeren:** KISS-regelen. Fire steg, og grå knapper sier alltid hvorfor og hva man kan gjøre nå.
- **Stjernehimmelen:** følger solhøyden om morgenen (ingen stjerner på blå himmel) og er full kl. 20 om kvelden.
- **Bodycam-looken:** lysblød fra sterke lys (glød og objektivgjenskinn), etter et bilde Tom viste fra et annet spill. Bare stilen, ikke utseendet ellers.
- **Planlagte stedsscenarier:** i tillegg til de tilfeldige hendelsene skal planlagte oppdrag kunne legges inn, spesielt første natt. Først «Signalet ved Alderete», når Alderete Farm V2 er ferdig og rutene er gått (TODO MISSION-ALDERETE-20261115).
- **Tripo-modellene 15. november** (Alderete, Mesa Diner, single-wide, tre kyr) er grunnmodeller: plantegningene gir mål, interiør, dører og trapper. Kyrne og trailerhusene er i spillet. Dineren og gården er gått i motor og står som standard fra 19. november (gården: `-S47FarmV2Off` gir det gamle huset til oppryddingen). Kildene holdes utenfor Git.
- **Jobbregel, effektivitet:** «vi må prøve å være effektive som mulig». Flett 4–5 grener per kjøring, stopp ved første feil, samle rettelser, la agenter jobbe mens motoren er opptatt.

## Tom 15. november kveld: musikken

- **Grunnlaget er de kjøpte loopene** (Function Loops: Neon Highway, Retrowave, Darkwave, ABYSS, Ambience), arrangert til egne stykker i `Tools/music/build_music.py`. Ikke prosedyral musikk fra bunnen. Aldri en kjøpt loop alene; råfilene holdes utenfor Git.
- **«Sør mot Caliche»** (Codex) er favoritten: retro-synthwave og litt rar. Ett Neon Highway-sett, rundt 80 BPM, en akkordrunde med én lånt akkord, filtre som åpner seg sakte, kick bare som dyp puls.
- **Stranger Things-retningen** er godkjent som sjanger (stilen, aldri melodien).
- **Hvor stykkene brukes:** «Sør mot Caliche», «Vest mot mesaen» og «Nord mot Socorro» ved kjøring; «Sør for bylysene», «Etter siste avkjøring» og «Langt ute på sletta» (med ekte NASA-astronautopptak, bare nattambient) om natta; «Siste mil før gården» og «Feil lys over jordet» ved uro; «Hjem før gatelysene» ved utforsking av Caliche; «Under kraftlinjene» når som helst (natt, kjøring, by, daggry).
- **Sniking:** egen horror-ambient når spilleren huker seg der noe kan være: «Stille bak låven» (holder pusten) og «Noe ved vindmølla» (når noe høres komme). Tom: «De to var helt bra.»
- **Ingen hvit støy:** Tom hørte «høy brusing». Kilden var Cosmic Ambient (nesten hvit støy over 4 kHz). Laget er nå filtrert over 1,6 kHz, i spillet og i lyttekopiene. Nye stykker måles: 4–12 kHz minst like lavt som Cold Dish.

## Skrekkrunde 4 (claude/loop-r4c), 16. november: regler som bøyes for spenningens skyld

Toms føring: «spenning og skummelt slår faste regler». En uavhengig skrekk-kritiker fant at uka ble flat etter natt 4. Disse reglene bøyes, med vilje:

- **«De rømmer når de blir sett.»** Fra natt 5 rømmer skikkelsen ikke lenger når spilleren ser lenge på den (over 2 s). Den fryser i minst 4 s og sniker seg nærmere bare mens spilleren ser bort, til 5 m (før 9 m). Den rømmer fortsatt når spilleren går helt inn på den (3,5 m), og den rører aldri spilleren. Natt 1–4 som før.
- **«Uke 1 har ingen fare.»** Fra natt 5 har kurven litt fare (0,2) og mer nærvær (0,5): natteplassen, hund → dyr-kjeden og varselskiltene kan komme natt 5–7. Natt 1–4 er uendret, også månen. HABITS i saksmappa venter fortsatt på uke 2.
- **«Dale svarer alltid på walkien når han er våken.»** På den store natta svarer han ikke fra 45 min før.
- **Lyset under toalettdøra kommer fra gangen.** Fra natt 4 synes stripa med føttene i mens noe står ved døra, også når gangen er mørk.
- **Musikken spiller etter 4–15 s pause.** Under 20 spillminutter før natteplassen eller den store natta blir pausen 60–120 s, og den brytes idet noe vises.

## Tom 21. november: ett scenario per vesen

Tom svarte «Ja til alt» på spørsmålene i [ALIEN_SCENARIOS_20261121](../Design/Freeform/ALIEN_SCENARIOS_20261121.md#toms-svar-21-november-ja-til-alt). Toms liste med tolv typer er den gjeldende typelista. Pale One oppreist kommer inn i Freeform. C, F og G er planlagte oppdrag; A, B, E og H er tilfeldige stedsbesøk. Rekkefølgen stokkes av frøet innenfor ukas farenivå. Nattens vesen styrer stedsbesøket (`LeanVisit`). Skyggemannen kan gi tapt tid eller jakt. Når spilleren svarer lysene med lykta (H), blir natta mer utsatt; ingen bortføring direkte. De fem Tripo-figurene (J–N) kommer etter natt 30 med egne mapper. Spilleren er fortsatt ubevæpnet. (22. nov: J–N kommer fra uke 2, se «Scenario J–N fra uke 2» nederst.)

## Økonomi, godkjent 21. nov (ECON-TUNE21-20261121)

Godkjent: Tom 21. nov ca. 20:25: «kjør på, ta det som du synes er best». Opprinnelig forslag, nå vedtak. Stasjonens drift står som egen linje (STATION UPKEEP) på ukeregningen og midtukearket. En naturlig 30-natts kjøring med nøyaktig kortspiller (kasse $62 → $964, +$190 til $240 i uka, aldri i minus, ukeregning bare $57/$65/$65/$73 fordi alle 16 utilgjengelige antenner står ute og ingenting repareres) lå godt over målet «saldo $0–150 ved ukegjennomgang» (9. nov) og over R3-modellens ~$240 for pulten. Pengeløkka er meningsløs fra uke 2. Bryter: `s47.econ.Tune21` (standard 1; 0 = R3-tallene som før).

- **Kortets grunnsats $8 → $4** (eldre kort $3/$2/$1, aldri null). Bonusene står (i tide +$2, rent opptak +$3, kontroll +$1, Virgo A +$2): godt kort $9 (før $13), ullent men i tide $6, ullent og sent $1–2. Kvalitet er det som betaler. Opplæringskortet er fortsatt $20.
- **Stasjonens drift stiger med ukene:** +$25 på første ukeregning, deretter +$15 i uka, tak $70 (uke 4 og utover), lagt til strømlinja (`UpkeepRamp`). Den er lik for alle anlegg, så en reparert antenne sparer like mye som før ($8–12 i uka for østgreina); pulten alene blir et gulv som tynnes ut.
- Uendret: feltgodtgjørelse $60, nærarbeid $10, ukens nye slag $10, småpenger $3, startkasse $60, gjeldstak $80, bilslitasje, film, kassetter, reparasjoner.

Projeksjon, saldoendring per uke etter ukeregningen (regnet fra loggen: 20/18/18/21 kort i uke 1–4 med faktisk inntekt, regning $57/$65/$65/$73 før og $82/$105/$120/$143 etter). Feltspiller: 14 kort i uka, felt $55 godtgjørelse + $25 nærarbeid/nye slag + $9 småpenger, kostnader $25 (slitasje, film, kassett); uten kjøp av oppgraderinger (lamper $40, opptaker $60 osv. kommer fra denne saldoen).

| | Uke 1 | Uke 2 | Uke 3 | Uke 4 | Kasse etter uke 4 |
|---|---|---|---|---|---|
| Kun pult, før | +231 | +189 | +185 | +204 | $871 |
| Kun pult, etter | +126 | +77 | +58 | +50 | $373 |
| Pult + felt, før | +202 | +194 | +194 | +186 | $838 |
| Pult + felt, etter | +118 | +95 | +80 | +57 | $412 |
| Pult + felt, etter, østgreina reparert i uke 2 ($50 releer) | +118 | +55 | +90 | +69 | $394 |

Lesning: pulten alene lander på $50–126 i uka (under $150, over null, synkende), og kostnadene gir et lite men ekte rom for feltarbeid ($16–$25 i uka mer enn ren pult; før var feltarbeid omtrent uten gevinst i penger, som i R3-kritikken). Feltarbeidets egentlige gevinst er utstyr, mysterium og alternativ til pulten, ikke penger; hvis Tom vil at felt skal betale tydeligere i penger, er neste knapp feltgodtgjørelsen ($60 → $75), ikke flere kortsatser. Selvtester: `FS47FreeformSession` (ECON-TUNE21: et forsiktig pultuke-regnestykke ligger under $150 og over null i uke 1–8, og de gamle tallene lå over $150); selvtestene som låser lønns- og tariffverdier sjekker begge bryterstillinger.

## 22. november 2026: første natt og fotobeslutninger (Tom)

- **«Natt én er én linje» (FIRST-HOUR-20261122):** Tom valgte forslag 1 fra designpanelet («Ta nr 1»). Første natt bindes til én peiling:
  - middagsstrimmelens linje mot Baca-vindmølla
  - Alderete-gården i krysset kl. 22
  - radioen som våkner med de tre pulsene
  - lys i låven som svarer i treer
  - en figur som bare forstørreren finner
  - morgenoverlevering med lønnsslipp, telex og sak
  - for den som blir hjemme: parabolen som snur kl. 00:41

  Gjelder bak `s47.loop.FirstHour`. Forslaget står i skiftets notater; gjennomføringen i STATUS når den er levert.
- **PHOTO-OWN-20261120, to av valgene:** Tom 22. nov: «La kameraet ligge i foto lab. Ward kommenter beste bilde.»
  - Kameraet blir i fotolabben, ikke i jeepen fra start.
  - Wards ukesvar leser ukens beste fremkalte bilde i observasjonsord, uten å navngi vesen eller gi fasit (`s47.photo.WardReads`).
  - De andre valgene i PHOTO-OWN står fortsatt åpne.
- **Scenario J–N fra uke 2 (Tom 22. nov: «Godtar fra uke 2»).** Dette erstatter regelen om at de fem Tripo-vesenene først kom etter måned 1.
  - Uke 2: M (det røde lyset) og J (graden).
  - Uke 3: K (pumpa ved karet), andre netter enn vannkaret.
  - Uke 4: L (beleiringen) og N (veien for lastebilene).
  - Uke 1 er fortsatt uten fare. Ingen av J–N tar spilleren før natt 22.
  - Ett scenario per natt, ikke på samme sted samme natt som A–I, og stokket innenfor uka.
  - Etter natt 30 fortsetter de som før. Gjelder bak `s47.scen.EarlyJN`, der 0 gir natt 31 og utover.

## 22. november 2026 kveld: spenningskurve, TV-klippet og egne teksturer (Tom)

- **Spenningen øker uke for uke (QUIET-WEEK1-20261109 besvart):** Tom kl. 19:45: «Første uke i spillet skal ikke være ekstremt stille uten at noe skjer, men gradvis økning og verre og verre for hver uke i spenning.» Uke 1 får merkbare, ufarlige hendelser hver natt, og hver uke blir tydelig verre enn den forrige. Reglene står: ingen fare i uke 1, nærkontakt sjelden før kl. 22 og fra natt 5, høyst ett farlig møte per natt (to fra natt 22), bortføring bare gjennom `FS47Taken::Gate`. Planen står i skiftets notater (`SPENNINGSKURVE_PLAN_20261122`); gjennomføringen føres i STATUS når den er levert.
- **TV-klippet:** UNARIUS-klippet blir standard på TV-ene, som bestemt 9. november. Den oppdiktede kultsendingen fra 22. november blir liggende i spillet bak `s47.tv.Programme cult`, klar til en delt utgave. Tom: «Greit la det nye tv klippet være og la unarius ligge.»
- **Egne teksturer:** Tom: «texturer du lager kan byttes ut senere med codex texturer eller lignende.» Claude kan lage teksturer selv (prosedyrisk eller i Blender) når Codex ikke er tilgjengelig; de skal kunne byttes ut senere uten kodeendring.

## 22. november 2026 kl. 20:50: Toms svar på det samlede spørsmålsarket

Tom: «Fjern [golferens navn], sterling Stack og Stanton må fjernes. Tar dine anbefalinger på spørsmålene, untatt ny dør til Dale ikke lag den, hunde lydene var dårlige så må finne ekte, resten ok, implementere spenningskurven.» Arket står i skiftets notater (`SPORSMAL_TIL_TOM_SAMLET_20261122`). Det betyr:

- **Stemmekloner ut:** Serling-fortelleren og stemmene `stack` og `stanton` fjernes, både filer og kodestier. Replikkene står som tekst til egne stemmer finnes. HF-cachen røres ikke.
- **Golferens navn ut:** navnet fjernes fra radio, avis og dinerens radio («en veteran på 46»).
- **Spenningskurven bygges med anbefalingene:** ett ufarlig nærmøte på natt 5–7, ingen bortføring i uke 1, bortføring ute fra natt 8 og under tak og på SARO først fra natt 15; figuren på skjermen kommer oftere for hver uke.
- **Økonomi:** vinsj, arbeidslys og 20 minutter per kort beholdes. Ingen grunnlønn på $15. Fotokreditten står ikke utenfor taket (punktet lukkes). Nattkameraets forsterkning avgjøres når Tom har sett bildet.
- **Fotoløkka:** bonus for sammenheng (+$10 utenfor taket), betaling ved henting, smalere peiling etter to bomturer og én harmløs hendelse å kjøre ut til. Benken i mørkerommet avgjøres etter Toms prøve. Tom 26. nov: ett trykk på benken (`s47.photo.BenchOnePress`), og maskinen ved siden av er forstørreren for bilder man vil se større (`s47.photo.Enlarger`); begge på som standard.
- **Sene saker:** ja, ja, nei (ingen tvungen forsvinning), ja, ja.
- **Lagring:** bare på SARO i 1.0, ingen feltlagring.
- **Etter dag 3–4:** penger og reparasjon åpner utstyr som gir nye kilder og steder; en bortføring koster tid og penger, ikke utstyr.
- **Rom 6:** åpnes etter uke 3 med en nøkkel fra Caliche; det er Reyes' rom med sporene hans (bare hint).
- **Skrekkideer:** nr. 11 først (flyttede møbler og åpne skap på SARO), så nr. 10; nr. 12 strykes.
- **Arkivrommet:** ingen ny dør til Dales kontor. Skjulet flyttes ut av siktlinjen.
- **Jeep-blink:** lysene av i 0,3 sekunder.
- **Lyskulesporet:** bare et spor i saken, ingen nattlønn hos Ward.
- **Dales walkie-replikker:** godkjent, men «Still there? Over.» strykes.
- **Notatboka:** NOW med ett stort «gjør dette», og uro i boka utover uka (kafferinger, skjelven skrift).
- **Stillhetsregelen:** godtas som navngitt unntak fra sansereglene (innenfor 6 m merker de deg).
- **SIDEBAND:** tre lag beholdes.
- **Lyd:** klør på tak og blikk, dobbelt hjerteslag og død CB kan inn i spillet. Hundeklynkene var for dårlige; det skal finnes ekte opptak (CC0 eller eid).

## 23. november 2026 kl. 08:00–09:15: Toms svar og nye bestillinger

- **Gamle NEW STORY-lagringer:** «ja». De vises i Continue og åpnes som Freeform (`s47.save.NewStoryAsFreeform 1`). Gamle kapittellagringer fra Story er fortsatt skjult.
- **Ekte hunder:** begge klynkene (A og B) høres bra ut og beholdes (`s47.audio.DogReal 1`, CC0-opptak).
- **AnyMachine-parabolen:** 15 m og på som standard (`s47.look.AnyDish 1`, `s47.look.AnyDishMetres 15`).
- **Døde etterbehandlingsvolumer:** «ja». Forplassen ved bensinstasjonen, kinoen, fôrbutikken og sheriffkontoret slås på, hvert med egen bryter (`s47.look.PPForecourt`, `PPCinema`, `PPFeed`, `PPSheriff`) og før/etter i F10. Stjernehimmelen holdes urørt (SkyKeep).
- **Skolen og Grange:** skal få runder i Blender med referansebilder av skoler og Grange-haller fra 1980-tallet. Referansene med lisens ligger utenfor Git (`~/scratch-bm/refs/school-grange-20261123`). Grange får sin første ekte modell i stedet for TEMP-boksene.
- **Nye FAB-eiendeler (Desktop/SIGNAL 47/FAB, 23. nov):** de skal tas i bruk, og duplikater fjernes. Alt importeres til `Content/Licensed` (aldri Git), og hver utskifting har en bryter tilbake til det gamle utseendet. Megaplants (som dry common reed) kan bare legges inn fra Unreal-editorens Fab-plugin. Tom gjør det i editoren, og Claude sprer dem etterpå med vegetasjonskoden.
- **Feil Tom så i 0.9.185:** introfilmen (VHS-logoen) stopper i rundt 10 sekunder mens verden bygges, og fjerne fjell og objekter har et lyst omriss mot himmelen. Begge skal rettes, med bryter tilbake.

## 26. november 2026: Toms valg om brytere og åpne spørsmål

#### Toms valg 26. november ca. 10:35 (brytere og spørsmål)
Tom: «1:på 2:nei 3:ja 4:på.5:på.6:ok.7:ja.8: bra! 12:kan hoppes over hvis nok spill er lastet inn. 13:nei.14:nei.15: er merged.» Godkjente også de nye stemmelinjene («godtar nye lyd linjer»).
- På som standard: `s47.loop.StaleTakeReset`, `RepairWaive`, `LastStretchOut`, `s47.perf.NaniteDice`, `s47.perf.ShadowNoHZB`, `s47.look.ToiletV2Haze` (toalett V2 godkjent), `s47.alien.DoorPass2`.
- `s47.loop.Week2Lull` forblir av. `MirrorEveryOther` dekkes av «Mirror quality» i grafikkvalgene.
- Startbåndet kan hoppes over når spillet er klart nok til menyen (`s47.startup.TapeSkip`).
- Nei til å ta i bruk «You hear that up top?»-linjen og til nye designede stemmer for servitrisen, Nora Vega, sjåføren og romvesenene.
- Skolen: Tom har ikke kjørt seg fast; SCHOOL-V2-kontrollturen er ikke en feil.
- Prosjektbiblioteket PR #15 er flettet.

#### Toms valg 26. november ca. 10:50 (eldre spørsmål 16–25)
Tom: «16:slå på. 17:behold. 18: ett trykk, men la maskinen på siden fungere som oppskalereren for bilder man ønsker forstørret. 19:sett inn som valg i options så jeg får testet. 20:lokalt enn så lenge. 21:vil ha klatring i spillet ved stiger (også ved saro). 22: ja også 1420. 23: ja. 24:ligger der. 25: a:gi meg lytteprøve så avgjør jeg. b: ja»
- The Hive på som standard (`s47.alien.Hive 1`).
- Sheriffbilen: Fairheaven LT '80 i fylkets brune og hvite lakk beholdes (SHERIFF-CAR-CHOICE lukkes).
- Mørkerommet: benken blir ett trykk; maskinen ved siden blir forstørreren for bilder spilleren vil ha større.
- look86 blir et valg i grafikkvalgene (av som standard) så Tom kan prøve.
- Unarius-klippet: bare lokalt inntil videre.
- Klatring i stiger: låven og SARO.
- Intro Drive spilles også på 1420 AM.
- Himmellysene større på avstand; flare-laget også på låve- og oppdragslys.
- `rock_strips.json` blir liggende i repoet.
- Cosmic ambient: Tom avgjør etter lytteprøve (sendt 26. nov). Tripo-modellen Cosmic i glimtene: ja.

- Stemmelinjene fra 26. nov (Dale-hendelser, SCEN-REDHILL, bylinjer) er godkjent: «godtar nye lyd linjer».

#### Cosmic ambient, Tom 26. nov ca. 11:20
Tom: «cosmic-laget + NASA Earth chorus: mye bedre men susing må dempes kraftig og stemmer mye mer frem», så «bare demp susing i begynnelsen til nesten stille, og demp stemmer bittelitt så er det godkjent». Godkjent mal: `~/scratch-bm/cosmic-20261126/cosmic-astronaut-v3.wav` (susing −13 dB og lavpass 1,8 kHz, nesten stille de første 6 s, NASA-astronautradio fremme). I spillet bak `s47.audio.CosmicMix2` (1).

#### Kunstbibel og webmodeller, Tom 26. nov ca. 13:20
Tom: «Enig i dine Art Bible meninger web Audit». [ART_BIBLE](../Design/ART_BIBLE.md) gjelder med alle forslag (teksturtetthet, én pussfamilie på FAB stucco/old_stucco, lys og etterbehandling), og [WEB_MODEL_AUDIT](../Design/WEB_MODEL_AUDIT.md) er arbeidslista for å bytte ut gamle webmodeller, SARO først. Ett område av gangen; grafikkløft på som standard; Fable brukes der det gir mest, andre agenter etter styrke.

#### Lampehoder, Tom 26. nov ca. 13:40 og 14:10
Tom (med bilde, vårt mot referanse): «en ting jeg VIRKELIG vil ha med etterhvert er selve armaturet på lyktestolpene.. de skal være som ekte lysstoffer som lyser, ikke det lyspunktet som er i dag», og etter runde 3: «selve kuppelen må være gjennomsiktig/hvit så lyset strømmer utifra». Gatelykter skal ha en lysende skål/glass under huset, ikke et lyspunkt eller en glorie utenpå. Gjelder alle lyktestolper; SARO først (0.9.222).

#### SARO-vegger, Tom 26. nov ca. 16:58
Tom: «Ta blokkvegg». SARO-heltebildet bruker FAB-blokkveggen (`MI_Fab1126_CinderBlocks`) som standard i stedet for pussfamilien fra kunstbibelen; `s47.look.SaroHero.Dev "Walls=1"` gir puss, `Walls=0` den gamle huden. Pussfamilien gjelder fortsatt for andre bygg.


#### Hendelser venter på spilleren, Tom 26. nov ca. 20:12
Tom under spilling: «må ha triggere kanskje ved når spiller dukker opp så hendelser ikke går forbi». Meldte hendelser holder et synlig venter-trinn til spilleren er framme, og spilles da; frist til daggry med synlig spor. Ett Dale-oppdrag om gangen. Bak bryter, PÅ som standard (PLAY-1126-01/02).

#### SARO før neste sted, Tom 26. nov ca. 21:10
Tom: «fortsett med SARO oppgradering før vi går videre til neste sted. kjør gjennom natten». SARO-heltebildet fullføres før neste område.

#### SID-musikk til INVASION, Tom 26. nov ca. 23:30
Tom: «Veldig bra sid musikk, men bare litt mer skummel action aktig», og etter versjon 2: «Godkjenner de sid der». INVASION får SID-temaet, boss-loopen og jinglene fra v2 (`~/scratch-bm/sid-invasion-20261126/out/v2/`, egen komposisjon og syntese). 8-bit-lydene fra Ultimate SFX (kjøpt, utenfor Git) brukes til skudd, treff, bølge og game over.

## 2.–3. desember 2026: skrekk, Hive og den samlede pakken (Tom, nattskift)

#### Mørket senkes ved fiender, Tom 2. des ca. 22:30
Tom: «Ja senk mørket ved fiender». `s47.night.FloorDip` (på): nattgulvet blir mørkere nær ekte fiender; ellers gjelder det løftede nattgulvet fra 16. nov.

#### Hive er hjernen, Tom 2. des ca. 22:42
Tom: «Hive må være hjernen. Skal jo være ufo skrekk.» Hive-planleggeren bestemmer alle vesen- og UFO-opptredener og skrekkscenene (`s47.hive.Author`), med mer UFO-nærvær i CE1–CE5. Lokkesignalene ligger på TUNE som CROSSTALK, ikke som vanlige oppdrag; i tillegg ukjente linjer i OPS-loggen og én falsk jobb i uke 3–4 (`s47.hive.LureOps`, `s47.hive.FakeJob`).

#### Én samlet pakke med Hives merke, Tom 2. des ca. 23:13
Tom: lokkingen på TUNE trenger grafisk identitet som hinter at den ikke hører hjemme, og skrekk, signaler, UFOer, aliens og Hive skal knyttes til én helhet. Merket «den fjerde» går igjen i alle kanaler (`s47.hive.Mark`, `MarkWorld`, `MarkRest`). Design: `~/scratch-bm/night-20261202/TOTAL-PAKKE.md`.

#### Den høye i startmenyen, Tom 2. des ca. 23:40
Tom: «Legg til en tall one står der så man bare ser vagt omrisset og det hvite i øynene dens». Vindusbildet i menyen får den høye ved gjerdet (`s47.menu.TallWatch`).

#### Kutt, Tom 3. des ca. 00:45
Tom: «Flytt humorscener i uke 2–4 til etter 30dagers spillet. Kutt overlappende lyshendelser. Kutt uinspilt crosstalk fra Dale.» Brytere: `s47.happen.HumorLate`, `s47.lights.NoOverlap`, `s47.crosstalk.NoDaleLines` (alle på). De andre foreslåtte kuttene er ikke besvart og er ikke gjort. Kryptidfamilien (`s47.cryptid.Quiet`) er på; nattbuen for kryptidene (`s47.cryptid.Arc`) og Skyggemannens kropp på figure_near (`s47.cryptid.FigureShade`) står av til Tom sier ja.

#### Svar på de åpne spørsmålene, Tom 3. des ca. 08:45
- Kryptidnettene i buen (`s47.cryptid.Arc`): «ikke ennå». Står av. Tilfluktsstedet natt 29 finnes bare bak denne bryteren og har i dag ingen grunn spilleren merker.
- Mørket lyver: «ja». `s47.night.FloorDipLies` (på): nattgulvet senkes også noen ganger uten fiende, fra uke 2 og etter 22:00, uten annet som røper det.
- Halvparten av merkekanalene kuttes: «ja». `s47.hive.MarkFewer` (på): notatboka, skriveren før natt 29, hundene, dashbordet og telefonringen bærer ikke lenger merket. TUNE, fossefallet, OPS, bakken, lysene, fotoet og lyden beholdes.
- Den nye Skyggemannen (V2, `s47.cryptid.NewShade`): «ser bra ut». Motiv-WAV-ene og slaget som avslutter den døde lufta: «fungerer».

#### Det som skjer må merkes, Tom 3. des ca. 08:45
Tom: «Et stort problem hittil er at "mye skjer" på papiret men ikke synlig eller merkbart for spiller.» Skrekk vurderes etter hva spilleren faktisk ser og hører i installert bygg (bilder, blinde spilleprøver), ikke etter design. Et tilfluktssted må ha en grunn spilleren merker for å søke det.
