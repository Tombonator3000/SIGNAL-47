# SIGNAL / 47 · Migrering fra Unreal 5.8.4 til 5.9

**Overlevering 14. desember 2026 · Linux/Vulkan · Etappe 6 pågår.** UE 5.9.0 har bygget spillmodulen, lagret og gjenåpnet SARO og nådd hovedmenyen med Vulkan. D335 på 5.8.4 er fortsatt standard. Behold dette skillet til den nye Linux-pakken har bestått kontrollene nedenfor.

**Gjeldende rekkefølge** · 6, deretter [6B – nytt terreng, veinett og gråbokser](Etappe-6B.md), så 7 med operatørrommet. [Åpne den oppdaterte Codex-prompten](Codex.md). Dette erstatter eldre rekkefølge i arkivet.

**Ny kontroll 14. desember · M2–M3, delresultat.** Isolert UE 5.9.0 CL 61469031 på `adc11e807` med gjennomgått kompatibilitetspatch, siste stasjonsvern og editorverktøy. 32 verktøytester besto. To editorprosesser lagret og gjenåpnet private kart. Alle 27 flyttede fester, 108 deler i oversikten og 18 lysfester ble kontrollert. Tre lys fikk +10 cm X og 75 % styrke. De sju opprinnelige 5.8-kontrollsummene stemte.

**Spillkontroll uten grafikk.** Første butikkprøve krasjet ved avlesning av teksturstrømming uten grafikkmotor. Etter vern i `S47VramGuard::Watch` besto butikkprøven på modul `1d329d4c2017` med 130 kontroller og fire tilbakeføringer fra disk. Alle 18 lysenes posisjon og lumen stemte ved oppstart. Dette måler ikke lysvirkning i bildet eller Fortsett i en ny prosess.

Samme modul besto 11 397 selvtester. Testreisen brukte feil henteposisjon og gikk mot disken. Etter å ha brukt butikkprøvens kundeposisjon og gangretning besto modul `8205176dcdeb` 60 kontroller og fire gjeninnlastinger i samme prosess. Dette inkluderte fysisk pakke, S-03, eldre v1-testdata og vern mot dobbel betaling. Spillets rekkevidde og kollisjon er uendret.

**M3 · Kald innlasting og Vulkan.** En separat prosess åpnet en skrivebeskyttet kopi av en eldre Freeform-lagring i SARO og kjørte 380 bilder i kompatibilitetsprøven uten grafikk. Begge filenes SHA-256 var uendret. Vulkan 1600 × 900 på de redigerte testkartene besto 212 kontroller, blant annet 108 antennedeler og fire bilkontakter ved S-02 og S-06. Mottakerbildet viste 12/27 og 100 % lås, men også 30 uferdige shadere. Dette er en styrt prøve.

**M4–M5 · Delprøver.** Med Vulkan besto bevisruten 102 og mottakerruten 560 kontroller. Ny prosess åpnet en beskyttet kopi av den nye lagringen fra bevisruten i SARO og kjørte 420 bilder. Menyprøven med egen profil nådde READY og avsluttet normalt. To minuttsmålinger ved SARO i bevisprøven ga 55,7 og 57,6 FPS. Modul `8205176dcdeb` besto Night Shift fra kasse gjennom verksted, lager, trapp og varemottak. INVASION nådde 48/48 mål i SARO. Dead Air County åpnet studio og butikk med aktivt ærend. Ingen full runde i disse modusene. Portrettet portrait_caliche_shift_earl.png mangler på samme sti i begge kildegrunnlag.

**Regresjon og minne.** Standardprøven nådde dag tre før 13 GiB-grensen. Med hyppigere minnefrigjøring i prøveprosessen fullførte ruten, men Slate meldte feil ved linjebryting etter S-03. Etter avrunding av meldingens linjehøydefaktor til 1/256 besto modul `5f981b8ff3c6` gate-regelen for regresjon med 263 kontroller, uten Slate-feilen. Samme modul nådde READY og avsluttet normalt via lokal prøvestarter med egen profil. Prøven bruker 12,1 s GC-intervall og MIMALLOC_PURGE_DELAY=0. Første økt uten minnevern endte i Linux OOM. Langtidsstabilitet er åpen.

**14. desember kl. 23.56 · M2, M3 og M6.** Kontroll mot 5.8 fant 15 468 byteidentiske innholdsfiler og én forventet endring i SARO-kartet. Alle 170 notatbokbilder ble gjenskapt identisk. Linux Development Game `2cb7abf10b1e` bygget på 17 min 29 s. Lasteren fant alle bibliotekene uten Unreal Editor. Tre API-varsler gjenstår. Ingen ny pakke eller installasjon.

På privat Town-kart beholdt 1420 AM-tavlen lokal X = 365 cm og samme identitet i en ny editorprosess. Alle 1 101 aktøridentitetene var unike. Med editorens spillmodul `5f981b8ff3c6` besto ED983 seks delkontroller fra inngang E1 til tavle og delehylle. Separat menyprøve startet Freeform fra NEW GAME og nådde dag 1 med fem oppdrag. Dette dekker verken kjøp, ordinær spillerprøve eller kald Continue fra menyen.

**Neste oppdrag** er vanlig Freeform og Fortsett etter kald oppstart med egen profil. M1–M7 er fortsatt åpne. Pakking avventer diskreserve. Behold D335. Se [teknisk oppskrift](Proevemigrering.md).

Denne mappen samler plan, testresultater, arbeidslister og en separat kompatibilitetspatch. GitHub-grenen main ved opprettelsen (`1cb2f0253`) er eldre enn den lokale utviklingsgrenen. En nedlasting av dokumentene alene gjenskaper ikke kildekoden, de private spilldataene eller installasjonen. Revisjoner nedenfor viser til prosjektets lokale Git-historikk.

## Hvor vi står

| Utgave | Hva ble faktisk prøvd | Hva kan vi bruke den til |
|---|---|---|
| D332 · `c763711e4` | Samlet kontroll etter etappe 0–5 | Visuelt og funksjonelt sammenligningsgrunnlag |
| D333 · `a983be1c5` | 27 arbeidsbolker med feltarbeid, nattregi, innhold, kontroller, skygger, oppstart og ytelse | Før redigeringen av kartlagene i etappe 6 |
| D334 · `4fac06223` | 11 357 selvtester, fire moduser, 14 rom, 18 dørblad, ni Night Shift-ruter, 86 utstyrskontroller | Historisk returversjon, første spillerfunn via Moonlight |
| D335 · `c4f7eb6fb` | Installert og verifisert. 11 373 selvtester, 580 mottaker-, 102 bevis- og 263 regresjonskontroller. 362 lagringsfiler uendret | Standard for sammenligning og retur |
| D336 · `1c730f53f` | Separat pakke med egen profil. Vulkan, meny, 11 395 selvtester, 180 mottakerkontroller, 108 antennedeler, 12 operative i prøven, 100 % lås og fire stasjonsbindinger | Nyere pakket 5.8-kandidat med opprinnelige plasseringer |
| 5.8.4 · `adc11e807` | Nyere lokalt kildearbeid med E6-LAMP1, meny og 11 395 selvtester | Grunnlag for videreføring. Bevar nyere endringer som kommer til etter dette |
| 5.9.0 · 61469031 | Isolert redigering, MCP og oppstart i spillmodus fra editor | Testspor. Vanlig spilling, ytelse, lagringskompatibilitet og pakking gjenstår |

## Etappene i 5.8

Numrene følger World & SARO Overhaul. Underpunktene 2A–2D og 3–5 i migreringsloggen hører til etappe 6.

| Etappe | Levert eller etablert | Bevar ved motorbyttet |
|---|---|---|
| 0 | Utgangspunkt, ressurskatalog og fotoreferanser fra perioden | Målestokk, tidsriktig utstyr og sammenlignbare utsnitt |
| 1 | ACES, GTAO, bloom, eget redigerbart CalicheWorld_Art, buede kraftlinjer som beveger seg i vinden | Kartlasting, lysnivå og kabelmaterialer |
| 2 | Svinger med Catmull-Rom, terrengprofil og 443 plasserte miljøelementer | Veihøyde, sideområder, hjulkontakt og vegetasjon |
| 3 | SARO V2 fra Blender med PBR, kontrollrom, konsoller, anneks, automat, skilt og fluktruter | Betjenbare skjermer, samtlige 27 antenner, dører, siktbrudd og alternative veier |
| 4 | Stjernehimmel, UFO-lys, Niagara-støv, sand og eksos. Utskifting av midlertidige modeller flere steder | Synlighet om natten, lokalt vær, orientering og materialer |
| 5 | Freeform natt 1–7, vindmølla natt 2, OPS etter tapte natt 6–7-spor, 1420 AM, Night Line og lokale reaksjoner | Hendelsesvilkår, konsekvenser, mørk humor og Fortsett |

## Etappe 6 · Redigerbar verden

**Bevar SARO med alle sidebygninger og antenner, bensinstasjonen og radiostasjonen.** Etappe 6 sikrer eksisterende spillfunksjoner og motorbyttet. Bruk gamle veier, kino, trafo og øvrige bygg som referanse. Utsett detaljarbeid på innhold som skal erstattes. Reparér feil som blokkerer spilling, lagring eller leveranse.

- **2A–2D.** CalicheCounty_Main samler Caliche_TerrainRoads, Caliche_Outposts, Caliche_Town, SARO_Observatory og CalicheWorld_Art. Et kontrollert hovedkart hadde 82 ankere og 366 560 instanser i 98 HISM-grupper. Fylkesoversikten er til oversikt og valg. Rediger de riktige kildeaktørene og spill fra hovedkartet.
- **6.1 · Plassering.** Faste deler har flyttet fra generering til kart. Bevar stabile identiteter, redigerbare materialer, lys og modellvalg. Dokumenter gjenværende kodeeiere. Ikke kjør full regenerering over redigerte kart. Bevar avvisning ved feil og vern mot duplikater.
- **6.2 · Spillkoblinger.** Kontroller at gangplan, kollisjon, dører, soner, bruksmål, lys og lyd følger redigering. Tidligere prøver omfatter Dales bord og ni rekvisitter, fotolab, arkiv, inngang, besøksskilt, kontrollpulter og utstyrsreise. Disse stikkprøvene dekker ikke alle bygg.
- **6.3 · Sammenheng.** Samle berørte kontroller fra 01–35. Prøv flytting, modell, materiale, lys, Angre/Gjenta, lagring, ny editorprosess, normal oppdatering, spill og Fortsett. Kontroller også avviste endringer. Skill lagret kart fra midlertidig visning. Se områdematrisen i [arbeidslisten](Arkiv/TODO.txt).
- **6.4 · Levering.** Samlet kandidat med kontrollerte endringer i den faktiske pakken gjenstår. Krev uavhengig gjennomgang, veiledning, verifisert start og retur. Velg én leveransekandidat etter kompatibilitetsprøven. Unngå full pakking av begge motorer uten et konkret behov.

### Viktige sammenligninger fra 5.8

| Område | Det som er målt | Neste kontroll i 5.9 |
|---|---|---|
| Antenner · ARRAY1–11 | 26 ordinære fester med ±50 cm på X/Y. S-03 har eget skap og 0 til +10 cm på Y. 108 deler etter Fortsett. Bil mot S-02 og S-06 fra begge sider | Verifiser retning, operativt utvalg, lås, gang- og bilkollisjon, bruksmål og diskretur på samme redigerte kart |
| Stasjon · VIEW og LAMP1 | Fire røtter, tre innvendige materialspor, 18 lyskilder på tre deler. Tre flyttet +10 cm X og satt til 75 %. Butikkruten 130/130 og fire Fortsett | Kontroller grense for inne/ute, strøm, brytere, nattlys og retur til originalverdi ved ugyldig feste |
| Oversikt | Fem låste lag. 3 671 aktører i privat visningsprøve, forskjellig fra spillkartets 3 280 | Gjentatt oppdatering uten forskyvning. Avvis feil kilde, ikke spill fra oversiktskartet |
| Vei og anlegg | D335 brukte 2,199 m akselavstand. Enkelte hjulavvik består. Trafoprøve ED977 avviste feil identitet. Radiotavle prøvd i privat kart | Kjør i begge retninger, mål bakken under bil og vegetasjon, sjekk trafogjerde, radiobetjening og kinolys |
| Spillerreise | Skole, nattluke, feltfoto, arkiv, hive, radio og oppdrag er prøvd i styrte forløp | Spill uten testkommandoer. Skill implementert, aktiverbar, oppdagbar, forståelig og verifisert i vanlig spill |

### Før vi bytter standardmotor

- [ ] **M1** Registrer spillerens observasjoner i 5.9 med bygg, sted, tidspunkt og lokal visning eller strøm. Gjør en ny runde etter at siste kilde er tatt inn.
- [ ] **M2** Bygg fra oppdatert 5.8-grunnlag med gjennomgått patch. Kontroller E6-LAMP1, egne verktøy, Python, MCP, plugins, nye kilder, private data og regenereringsvern.
- [ ] **M3** Gjennomfør 6.1–6.3 for prioriterte områder. Prøv også en ny lagring og en isolert kopi av en eldre lagring. Test avslutt, kald oppstart og Fortsett. Kontroller at originalene er uendret.
- [ ] **M4** Gjenta selvtester, mottaker, bevis, regresjon og modusruter. Prøv Freeform, Caliche Night Shift, Dead Air County og INVASION. Sammenlign feil og dekning med samme kildeversjon. Tellere er referanser.
- [ ] **M5** Mål varm og kald oppstart, minne, bilderate, bildetid, shaderarbeid, teksturbehov, krasj og avslutning. Samme maskin, rute, tid, innstillinger og oppløsning. Prøv lokal visning før Sunshine/Moonlight. Bekreft hvilket bygg TV-snarveien faktisk starter.
- [ ] **M6** Bygg Linux-målet uten editormoduler. Kjør prosjektets leveransekontroll, cook, pakking og røykprøve med egen profil. Gjenta de redigerte plasseringene i pakken. Test filintegritet og retur til D335. Dokumenter restfeil og få uavhengig kontroll.
- [ ] **M7** Når kravene er bestått, oppdater motorstier, startskript, versjonsbinding, CI, veiledning, STATUS, TODO, DECISIONS og arbeidskø samlet. Først da kan 5.9 bli standard. Ved blokkering behold D335 og registrer første konkrete feil. Etappe 6 lukkes bare med leveransebevis.

## Etappe 6B · Ny spillverden i samme prosjekt

- [ ] Mål referanseruten og sammenlign to høydeprofiler og traséer. Juster bygg og tomter samtidig med terrenget.
- [ ] Spilltest SARO → bensinstasjon → radiostasjon → SARO. Behold originalkartet og alle tre fungerende steder.
- [ ] Bygg resten som gråbokser med reelle spillkoblinger. Erstatt eldre høyde- og plasseringskode trinnvis. Test terreng, vegetasjon, kjøring, hendelser, eldre lagringer, Fortsett og pakke før kartbytte.

Følg [6B.1–6B.5 og akseptprøvene](Etappe-6B.md). M7 gjelder motorversjonen. 6B.5 gjelder standardkartet.

## Etappe 7 · Operatørrommet setter standarden

Etter godkjent etappe 6B begynner vi med operatørbord, CRT, radio og én kabel. Finn årsaken til lavt detaljnivå før utskifting. Sammenlign nøytral geometri, teksturinnlasting, LOD, materialer, lys og lokal visning mot TV. Gjør deretter hele rommet spillbart. **Tom godkjenner rommet i spill før bred utrulling.** Fortsett med SARO inne, ute, antennefelt, bensinstasjonen og 300 m vei, terreng og resten av Caliche.

Bruk [kvalitetsmetoden](Arkiv/Kvalitet.txt) ved hver visuelle endringsrunde. Ta fire faste vinkler i øyehøyde og nærbilder fra 30–50 cm dag og natt. Gå ruten fra døren via CRT og mottaker til utsynet over antennene og tilbake. Se selv på kontaktarkene. Logg kamera, lys, profil og ytelse. Rett konkrete avvik og gjenta berørte bilder. Vis Tom før/etter, kort spillrunde med original lyd og målt kostnad.

| Del | Arbeid og aksept |
|---|---|
| 7A | Bevar verktøyene fra etappe 6. Gjør hele redigeringsrunden repeterbar for enkeltobjekter og instanser. |
| 7B | Finpuss terrenget fra 6B med materialer, naturvariasjon, HISM og dekaler. Undersøk svevende bil, feil retning, veiskjøter og natur i asfalt. |
| 7C | Sammenlign Lumen, refleksjoner, virtuelle skygger, eksponering og fargetemperatur. Prøv strømbrudd, lokal tåke, Melkeveien, stjerner og skyen mot vinden. |
| 7D | Styr Niagara-støv, sand, insekter, damp, røyk, gnister og UFO-hendelser. Bevar lange rolige perioder. |
| 7E | Gjenbruk egne modeller først. Bruk Blender, Python og Geometry Nodes til kantprofiler, kabler, skruer og rister. Sjekk PBR, UV, ruhet, glass, kontakt, slitasje og Nanite. Vurder Abandoned Village-kirken separat med rettigheter og fluktruter. |
| 7F | Lyd teller like mye som bilde. Prøv romklang, okklusjon, MetaSounds, CRT, vifter, mottaker, antennemotor, strøm og avstand gjennom dører. Sjekk Master 0/1, walkie, 1420 AM og Fortsett. Se [lydregien](Arkiv/LYDREGI.txt). |
| 7G | Prøv Control Rig, IK, Animation Blueprints og Sequencer på instrumenter, figurer og maskineri uten å ta spillerkontrollen. |
| 7H | Mål CPU/GPU, RAM/VRAM, lastetid, bildeflyt, VSM og Vulkan på RTX 3080 10 GB. Sikt mot stabil 1080p60 der målingene tillater det. |
| 7I | Fysisk betjening fra sporing til opptak. Bevar Tab-notatboka, kartet, feltutstyret og lesbarheten. |
| 7J | Prøv hendelsesstyrt VHS-slitasje, tracking, snø, signalbrudd, lydforvrengning og [film over spillbildet](Arkiv/Filmoverlegg.txt). Sjekk demping, tilgjengelighet og samspill med PARKED. |
| 7K | [Hender og fysikk](Arkiv/7K.txt) med grep, plasser, kast og avledning. Kopp, eske og stein først. Følg colaboksen i Night Shift. Test røyk fra kjøp til askebeger ved SARO, tenning og Fortsett uten F10. |

Utendørsprøven i [Caliche](Arkiv/CalichePilot.txt) bruker C3 fra førersetet kl. 19.40 og C4 under taket kl. 23.00. Viktige bygg må ha reelle alternative veier mellom spor og utgang, siktbrudd og skjul. Prøv blokkert hovedinngang og hovedtrapp, dører, spillerkollisjon og eventuell jakt.

## Historien og videre spillarbeid

[Fortellergrunnlaget med alle 30 netter](Arkiv/UFOHistorie30.txt) styrer Freeform. Spilleren er ny nattoperatør våren 1986. Reyes er den forsvunne forgjengeren. Ta imot avvik, velg spor, sikre feltbevis, returner til SARO og rapporter slik at neste vakt endres. Gammel Story og SC01–SC13 er historikk. Hold bonusmodusene adskilt fra månedsbuen.

Etter migreringen prøves natt 4 kl. 02.14, rom 6, båndet, varden og avreisen. Følg vitnet gjennom natt 17, tom post 18 og retur dag 21 med og uten oppmøte. Kontroller fire bortføringer, én registrering per funn, brev, radio, fysisk bevis, Ward og natt 30. Spill forbi rulleteksten til dag 31. Behold fravær og alternative forløp. Test også Night Shift, Dead Air og INVASION for regresjoner. Ingen ny etappenummerering er vedtatt her.

## Historikk og videreføring

Arkivet er et datert tekstuttrekk. Filhenvisninger i utdragene gjelder opprinnelig kildetre. Nyere vedtak og faktiske målinger går foran gamle estimater og gamle standardversjoner.

- [Status til D331](Arkiv/STATUS_til_0.9.331.txt) og [D332–D336, etappe 6 og senere editorprøver](Arkiv/STATUS.txt)
- [Opprinnelig etappeplan](Arkiv/PLAN.txt), [vedtak og prioriteringer](Arkiv/DECISIONS.txt) og [alle åpne og avkryssede arbeidsoppgaver](Arkiv/TODO.txt)
- [Teknisk prøve, kontrollsummer, kodeendringer og gjenopptak](Proevemigrering.md)

Ved skift skal neste utvikler få revisjon, faktisk motor, profil, endrede filer, bestått prøve, første åpne feil og neste handling. Bruk målrettede utdrag, begrens parallelle agenter, gjenbruk relevante bevis og samle endringer før bygg. Kjør én tung jobb om gangen. Unngå ny pakking for små endringer.
