# Kritikk av helheten, med terskler per uke

**Status** · Under arbeid (kritikk og målbare terskler, ikke vedtatt). **Gjelder** · Freeform slik koden står 3. desember 2026 (HEAD `dfadc6103`, installert d249): gameplay-løkka, skrekk, foto, det spilleren faktisk ser, og faste innslag mot tilfeldig innhold. **Sist kontrollert** · 3. desember 2026.

Skrevet etter [Spillerreise_SARO](../Spillerreise_SARO/SPILLERREISE.md), de seks kritikerrapportene der, [UFOHistorie30](../UFOHistorie30/README.md), TOTAL-PAKKE (skiftnotat `scratch-bm/night-20261202/TOTAL-PAKKE.md`) og koden. Ingen naturlig natt er spilt av Tom siden d237. Alle bilder som finnes er iscenesatte prøvebilder. Det betyr at **ingenting i denne kritikken er opplevd av en spiller**, og det er i seg selv den første kritikken.

## 1. Dommen

Spillet har for mange forfattere og for få tilskuere. Fire planleggere skriver natta hver for seg: nattryggraden, Hive (med lokkere, merker og LoudSlots), regissøren (lys og hendelser, Dread30, Happenings) og J–N-scenariene. Hver av dem er gjennomtenkt. Ingen av dem vet hvor spilleren ser. Resultatet er at en natt kan ha fire pekere til tre steder, og at det som skjer, skjer et sted spilleren ikke står.

Det som mangler er ikke flere innslag. Det er:

1. **Én eier per natt.** Én fast ting, ett sted, ett klokkeslett eller én utløser. Alt annet underordner seg.
2. **En tilskuerplass.** Et innslag teller først når spilleren har sett det (se [ANKERPUNKTER](ANKERPUNKTER.md)).
3. **En følge som synes neste natt.** I dag lærer Hive av spilleren, men spilleren merker ikke at Hive lærte.

## 2. Gameplay-løkka

**Løkka på papiret:** signal på SARO, velg spor, dra ut, undersøk, møt fenomenet, velg under risiko, kom hjem med bevis, bruk det neste vakt.

**Løkka i koden:**

| Ledd | Hva skjer | Brudd |
|---|---|---|
| Signal | CROSSTALK på TUNE, bare synlig på mottakersiden mens bæreren er inne | Spilleren ved OPS eller ute får ingen glipp-rad ([kritiker 2](../Spillerreise_SARO/kritikk/kritiker2-oppfatning-handling.md), 1.1) |
| Velg spor | Lokkerens sirkel, OPS-saken (PointOut), nattryggradens rad, Dale-oppdrag | Opptil fire pekere samme natt. d248 (`s47.hive.HookWaits`) lot ryggraden vike for en fanget lokker, men saken og lappen er ikke samkjørt for alle netter |
| Dra ut | Kjøretur, bilradio | Ingenting på veien bærer signalet før uke 3 |
| Undersøk | Merker, magnetometer, gips | Fra sirkelens kant (260 m) til midten finnes ingen landemerke |
| Møt fenomenet | Krokakt, ukens fartøy, figure_near | Fartøyet går over hodet. Figuren kommer etter terning og port, kanskje |
| Velg under risiko | Nær, foto, gjem, trekk deg | Å trekke seg koster ingenting. Å bli på SARO er gratis |
| Kom hjem | Bilder, funn | d249 stopper at saken lukker seg selv med «Animals and weather» (`s47.case.Honest`), ikke prøvd i spill |
| Bruk neste vakt | Hive husker steder | Spilleren merker ingenting. MarkFewer tok telefonringen natt 11 |

**Kritikk:** løkka er komplett i kode og brutt i opplevelse. Den svakeste lenken er *valget*. Når det ikke koster noe å la være, er det ikke et valg. Den nest svakeste er *bruk neste vakt*: ingenting av det spilleren lærte, endrer hvordan neste signal ser ut.

**Retning:** hvert spor har tre utfall som synes neste kveld. Fulgt: noe på SARO er galt når du kommer hjem (LureAway finnes). Ikke fulgt: det kommer til deg i stedet, som skygge over tunet eller lys i vinduene (ShadowPass, SaroWindows finnes). Halvveis: AGAIN-rad, verre (ryggraden har «missed»). Dette er TOTAL-PAKKEs «spilleren velger aldri trygt», og det er riktig, men det er bare delvis koblet.

## 3. Skrekk

**Det som virker på bilder:** Skyggemannen V2 i nattlys, merket på TUNE i uke 2, den fremmede OPS-linja.

**Det som ikke virker:**
- **Stillheten har fire betydninger i uke 2** (sirissene stopper, død luft, «for stille», mørket som lyver). En spiller kan lære én. UFOHistorie30 sier «stillheten har én betydning» (04, Den røde tråden), og koden har fire. FloorDipLies (på, Tom 3. des) legger til en femte: mørket uten årsak.
- **Ærefrykten mangler.** Ukens fartøy er en rosa klump i senit. Store natt er fjern. Det finnes ikke ett øyeblikk i uke 1–2 der noe stort står foran spilleren mot en kjent silhuett.
- **Det skumleste vesenet som er sett, er av** (Skyggemannen på figure_near, `s47.cryptid.FigureShade` 0). Det som er på (den bleke via figure_near), er ikke sett.
- **For mye på papiret i uke 1.** TOTAL-PAKKE, UFOHistorie30 og Dread30 har hver sin uke 1. Tom vil at uke 1 skal ha «merkbare, ufarlige hendelser hver natt» (V: 22. nov). Det betyr én ting per natt som synes, ikke tre som kan skje.

**Prinsipp fra referansene:** Left 4 Dead har en Relax-fase der regissøren bevisst ikke gjør noe. Alien: Isolation sender vesenet bak scenen når måleren er full. Begge gjør stillheten til et løfte fordi det som kommer etterpå er pålitelig. Hos oss er stillheten ikke pålitelig, så den er bare venting.

## 4. Foto

**Bra:** Fotoet er spillerens eneste måte å ta noe med hjem som ikke er tekst. Fremkallingen kan vise mer enn spilleren så (det fjerde punktet i orbfotoet). Blits avslører spilleren. Usett og nær gir bedre karakter.

**Kritikk:**
- **Kameraet tvinger ikke blikket.** Fatal Frames poeng er at kameraet *tvinger* spilleren til å se rett på det skumle. Her kan spilleren ta bilde av retningen og få et brukbart bilde uten å ha sett noe. Det gjør foto til en avkrysning.
- **Foto og ukestak:** to gode bilder fyller ukestaket på 10 (Spillerreise brudd 3). Etter det betaler ingenting. Da er det ingen grunn til å gå ut igjen i uka utenom historien.
- **Merket betaler aldri** (TOTAL-PAKKE 2.3.4). Riktig for mysteriet, men da må noe annet gjøre fotoet av merket verdt det: at fremkallingen viser noe spilleren ikke så.

**Retning:** hvert anker av typen horisont, lyktkant og vindu har ett fotomoment. Bildet tatt fra Seat mens innslaget står, får `seen` og en egen markør i fremkallingen. Bildet tatt i retningen uten blikk får det ikke.

## 5. Det spilleren faktisk ser

Målt mot de iscenesatte bildene (d242–d249):

| Kanal | Synlig? | Merknad |
|---|---|---|
| TUNE-merket uke 2 | Ja, tydelig | Bare på mottakersiden |
| TUNE-merket uke 3 | Nei i 1080p | «For ren» som tegn virker ikke |
| TUNE-merket uke 4 | Svakere enn uke 2 | Skal rettes |
| OPS-linja | Ja, ett klikk dypt | SHOW EARLIER WORK |
| Bakkemerket | Flate mørke pytter (d247), runde 2 ikke vurdert (d249) | Krokformen ikke lesbar ennå |
| Ukens fartøy | Rosa klump i senit | Ingen horisont |
| Skyggemannen | Ja, godt | Av på natt 10 |
| Lappen | Sier «SARO, Right PC» når spilleren står ute | d248 retter det for kroken, ikke prøvd |

**Kritikk:** prosjektet har gode bildeprøver, men de setter kameraet der det ser best ut. Det beviser at ting *kan* sees, ikke at de *blir* sett. [ANKERPUNKTER, avsnitt 5](ANKERPUNKTER.md) foreslår at prøvekameraet står på tilskuerplassen og at spillet logger blikket.

## 6. Tilfeldig innhold mot faste innslag

**Tallene i dag:**
- **Faste netter i UFOHistorie30:** 1, 2/3, 5, 9, 12, 13, 15, 16, 17, 18, 20, 22, 25, 26, 28, 29, 30 (17 av 30 har en nøkkelscene).
- **Faste rader i koden:** nattryggraden har rader og beats på natt 2 (bare når store natt er 3), 4, 8, 10, 14, 16, 19, 21, 22, 25. Store natt er fast 13, 16 og 25. Ukesakene er 5 (med ryggraden), 12, 18, 26.
- **Tilfeldig:** Hive-akter og lokkere, regissørens lys, Happenings-trekket, Dread30-beats, ukens fartøy (1/2/3 per uke), J–N-scenariene.

**Den største skjulte konflikten:** med `s47.cryptid.Arc` av (Toms vedtak 3. des) er J–N-scenariene **ikke** av. S47EarlyJN gir hver av dem 2–3 netter i sin uke (I: `Public/S47EarlyJN.h:4-8`, `:22`): Red Hill og Grade i uke 2, Pump i uke 3, Siege og Haulroad i uke 4. Det kan bli 10–15 scenarionetter. Med Arc av regnes de som unntatte faste innslag i LoudSlots og viker aldri (I: `Public/S47LoudSlots.h:28-30`). Arc på skulle *redusere* dem til to. Å holde Arc av for å være forsiktig gir altså flere kryptidnetter, ikke færre, og de spiser nattas ene plass i uke 1–2. Dette bør Tom få vite før neste spilling.

**Kritikk:** forholdet er feil vei. Det faste er for detaljert på papiret (UFOHistorie30 har replikker, minutter og vekkeregler) og for tynt i koden (ryggraden har en rad og en lapp). Det tilfeldige er for rikt i koden (mange systemer med egne trekk) og for svakt styrt (LoudSlots sier bare nei, aldri «her»).

**Retning:** den faste delen av en natt skal være én linje som kan stå på et kort: STED · TID · VERB, og ett anker. Den tilfeldige delen er Hive, som velger *hvordan* (hvilket vesen, hvilken variant, hvilken kandidat blant 2–4 ankre), ikke *om* natta har en ting. Mortuary Assistant og Phasmophobia gjør det slik: fast jobb og faste bevistyper, tilfeldig hvem.

**Mer fra koden:**
- Nattryggradens rader og beats teller ikke i LoudSlots (I: `Public/S47LoudSlots.h:51`). Taket gjelder alt unntatt det som skulle eie natta.
- Regissørens valg mellom lys over gården og lys over byen bruker `FMath::RandBool` (I: `Private/S47FreeformDirector.cpp:2047`), ikke frøet. Etter Fortsett kan natta bli en annen. Det gjør også en prøve av samme natt umulig å gjenta.
- Gårdsskrekken har ingen nattport (I: `Private/S47FarmScares.cpp:327-349`).

## 7. Dokumentene seg imellom

- **Natt 10 har fem utgaver** (Spillerreise). Det samme gjelder i mindre grad natt 2, 19, 21 og 25. Se [NETTENE](NETTENE.md), der hver natt har én foreslått versjon.
- **UFOHistorie30 skriver mange nye Dale-replikker** merket «[F, ny tekst]». Tom har kuttet uinnspilt crosstalk fra Dale (V: 3. des 00:45), og briefen sier ingen nye replikker fra Dale. Det meste av kroken i UFOHistorie30 hviler på Dale. Kroken må bæres av lappen, OPS, telex, telefonen og ting spilleren ser.
- **Tilfluktsstedet natt 29** er «kinoen» i DECISIONS 27. nov og Dales linje, «Plaza» i TOTAL-PAKKE. Det er samme bygg (Plaza cinema). Men det er bare bak `s47.cryptid.Arc`, og da har det ingen grunn spilleren merker (V: 3. des 08:45).
- **Stillheten:** se 3.

## 8. Terskler som kan prøves per uke

Alle tersklene måles i installert bygg, på en naturlig natt uten F10-hopp, helst med en blind spiller. «Blikkloggen» er ankerloggen foreslått i [ANKERPUNKTER](ANKERPUNKTER.md). Til den finnes, brukes skjermopptak og observatørens notater.

### Uke 1 (natt 1–7): rolig, lær tegnene

| # | Terskel | Hvordan prøves | Bestått |
|---|---|---|---|
| 1.1 | Hver natt har én ting spilleren ser eller hører uten å lete | Observatør noterer «så/hørte» per natt | 7 av 7 netter |
| 1.2 | Ingen kropp nærmere enn 100 m, ingen fare | Blikklogg, avstand | 0 brudd |
| 1.3 | Spilleren kan peke på nattas sted før hen drar | Spør ved bildøra | 5 av 7 netter |
| 1.4 | Natt 1: skålene snur i vinduet mens spilleren ser | Blikklogg `saro:ctrl_window` seen | Ja |
| 1.5 | Spilleren kan gjengi ett tegn hen lærte (radioen drukner, eller treeren) | Spørsmål etter natt 7 | Ja |
| 1.6 | Høyst én peker per natt på skjermen (lapp, OPS-sak, sirkel) | Skjermbilde ved 22:00 | 7 av 7 |

### Uke 2 (natt 8–14): regelen

| # | Terskel | Hvordan prøves | Bestått |
|---|---|---|---|
| 2.1 | Spilleren ser merket på TUNE og knytter det til et sted | Observatør, spørsmål «hvorfor dro du dit?» | Minst én natt av 7 uten hjelp |
| 2.2 | Første vesen i lyktkanten, sett i minst 1 s | Blikklogg `seen` | Ja, natt 8–12 |
| 2.3 | Én ærefrykt: noe stort foran en silhuett, sett i minst 3 s | Blikklogg horisontanker | Ja |
| 2.4 | Å la være å følge et spor gir en synlig følge neste natt | Spill to netter, følg ikke | Spilleren nevner følgen uspurt |
| 2.5 | Stillhet betyr én ting | Spørsmål: «hva betyr det når sirissene stopper?» | Samme svar som designet |
| 2.6 | Saken stempler ikke det spilleren så som «Animals and weather» | Logg og skjermbilde | 0 ganger uten spillerens eget valg |

### Uke 3 (natt 15–21): brudd

| # | Terskel | Hvordan prøves | Bestått |
|---|---|---|---|
| 3.1 | Natt 15: lyset snur ikke ved porten, og spilleren ser det fra innsiden | Blikklogg `saro:ctrl_window` | Ja |
| 3.2 | Spilleren merker at en regel fra uke 2 ikke holder lenger | Spørsmål etter natt 17 | Spilleren sier det med egne ord |
| 3.3 | Spilleren ser noen andre bli tatt (natt 17) | Blikklogg `town:gas_forecourt` | Ja |
| 3.4 | Én natt der SARO ikke føles trygt, men ingen bortføring på SARO | Observatør, logg | Ja, og 0 bortføringer på SARO |
| 3.5 | Høyst to høye ting per natt (LoudSlots uke 3) | Logg «loud slots» | 7 av 7 |

### Uke 4 (natt 22–28): rettet mot spilleren

| # | Terskel | Hvordan prøves | Bestått |
|---|---|---|---|
| 4.1 | Hive bruker et sted eller en ting spilleren selv har brukt | Blikklogg, Hive-journal | Minst to netter |
| 4.2 | Noe spilleren eide, er flyttet eller tatt, og spilleren oppdager det selv | Observatør | Ja (natt 23) |
| 4.3 | Spilleren trekker seg minst én gang av redsel, ikke regel | Observatør | Ja |
| 4.4 | Høyst tre høye ting per natt | Logg | 6 av 6 (22–27) |

### Natt 29 og 30

| # | Terskel | Hvordan prøves | Bestått |
|---|---|---|---|
| 29.1 | Spilleren har en grunn til å søke kinoen som hen har *sett*, ikke lest | Spørsmål: «hvorfor gikk du dit?» | Svaret viser til noe sett (lagets lys gikk rundt Plaza natt 22) |
| 29.2 | Død luft fra 22:40 merkes | Observatør | Spilleren kommenterer det |
| 30.1 | Finalen viser noe som avhenger av hva spilleren gjorde | To ulike lagringer gir to ulike finaler | Ja |
| 30.2 | Tallet 47 vises bare når de 47 sekundene faktisk skjer | Logg (`Finale47` mot OPS-linja) | Ja |

## 9. Det viktigste, i rekkefølge

1. **Én eier per natt.** Bruk tabellen i [NETTENE](NETTENE.md) som fasit, og la ryggraden, Hive og PointOut slå opp i den.
2. **Ankre med blikklogg, først på SARO og gården.** Bruk regimerkene (`Public/S47DirectorMarks.h`) som verktøy: Tom eller en agent flyr rundt og slipper utsikt- og stedsmerker, og ankerlista leses fra `marks.json`. Uten dette kan ingen av tersklene over måles.
3. **Fortell Tom om J–N med Arc av** (avsnitt 6). Det er en vedtaksbeslutning, ikke en kodefeil.
4. **Flytt ukens fartøy til horisontanker.** Største gevinst for ærefrykt med minst ny kode.
5. **Én betydning for stillhet** i uke 1–2. De andre stillhetene venter til uke 3, der de er brudd.
