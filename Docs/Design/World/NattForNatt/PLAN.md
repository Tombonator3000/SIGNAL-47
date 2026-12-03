# Plan: lærdommen inn i SIGNAL / 47

**Status** · Under arbeid. Tom ga ja 3. desember 2026 kl. 14:45: «Ta all lærdom og inkorporer inn i SIGNAL 47, sett opp liste og plan, så iterering». **Gjelder** · Rekkefølgen for å bygge [ANKERPUNKTER](ANKERPUNKTER.md), [NETTENE](NETTENE.md) og [LAERDOM_ANDRE_SPILL](LAERDOM_ANDRE_SPILL.md) inn i spillet. **Sist kontrollert** · 4. desember 2026.

Gjeldende vedtak i [DECISIONS](../../../Active/DECISIONS.md) går foran. Hver ny oppførsel ligger bak en cvar med standard 1, og 0 gir gammel oppførsel. Hver del får en uavhengig gjennomgang før flettegaten.

## Del 1: grunnmuren (nå)

| Nr | Hva | Cvar | Prøve som viser at det virker |
|---|---|---|---|
| 1 | **Felles blikksjekk, `S47Gaze`.** Én hjelper svarer på «ser spilleren dette nå»: innenfor 15 grader av blikket, fri sikt til tre punkter (føtter, midje, hode), innenfor rekkevidde. En vakt teller sekunder med blikk mens et innslag står, og skriver `seen` (minst 1 s), `glimpsed` (under 1 s eller innenfor 35 grader) eller `missed`. Én loggrad per innslag, F10-side og Hive-journalen. De eksisterende sjekkene får bruke den etter hvert; først lyset over gården og stedshendelsene. | `s47.gaze.Log` | Selvtest av vinkel, sikt og grenser. I spill: nattloggen viser `S47: gaze ... seen` for lyset over gården. |
| 2 | **Ankre på gården.** Ankre er sted (Stage) pluss utsiktspunkt (Seat), lest fra regimerkene. To først: `farm:mesa_light`, lyset foran mesaen som holder fast avstand og venter inntil 20 s på blikket, og `farm:lamp_edge`, den bleke i lyktkanten som står stille og bare vrir hodet når spilleren ser bort. Hvert anker har tak, hvile etter bruk og øvre ventetid. Tidsgrensene står (nær kontakt sjelden før 22:00 og før natt 5). | `s47.anchor.Farm` | Bildeprøve fra Seat i naturlig natt. Blikkloggen viser `seen` for ankeret. |
| 3 | **Én hendelsesteller og frølåst trekning.** Nattryggradens rader og kryptidscenene teller i LoudSlots. Én teller for pågående høye hendelser hindrer at de stables. Nattas trekninger (lys over gården eller byen og de andre `FMath::Rand` i regissøren) bruker Hives frø per natt, slik at Fortsett gir samme natt. | `s47.night.OneTally`, `s47.night.Seeded` | Selvtest: samme frø og natt gir samme valg. Loggen viser «loud slots» med ryggraden talt. |

## Del 2: neste (etter del 1 er prøvd)

4. **Tilbaketrekking som gjeld.** Å trekke seg eller bli hjemme gir gjeld som Hive bruker natta etter (LureAway).
5. **Nærhet som én verdi.** Den samme verdien styrer mottakerstøy, lyktflimmer og SIDEBAND.
6. **Lys og lyd på samme kurve.** Gårdslampene dimmes og sirissene stilner når fartøyet passerer.
7. **Fotoet beviser blikket.** Et bilde tatt mens ankeret står og spilleren ser, får `seen` i fremkallingen.
8. **Ankre på SARO (10), veien (6) og Caliche (6)** etter [ANKERPUNKTER](ANKERPUNKTER.md) avsnitt 3.

## Del 3: senere

9. **Poengbudsjett per vesen** med tidligste natt, i stedet for et tak på antall. *Flettet natt til 4. desember, `s47.night.Budget`:* kostnad 1 (lys langt unna) til 4 (nær kontakt), budsjett 2 / 3 / 4–5 / 6–7 per uke, 6 natt 28–29, 3 natt 30. De gamle plassene er fortsatt tak på antall (uke 1–2 som før, deretter én til). Kryptidbuens netter går alltid foran.
10. **Nattas faste form:** rolig start, tegn, reise, høydepunkt ved ankeret, hjem, ettervar. *Flettet natt til 4. desember, `s47.night.Shape`:* stille til 19:00, tegn fra mørket, høydepunktet når spilleren kommer fram til ankeret eller stedet (senest 22:00 ute, 23:00 på SARO). I uke 1–2 er nattas ene innslag selve høydepunktet. Fasen vises på F10-sida Tonight.
11. **Ett hendelsesformat og ett kommandovokabular** (på, av, flimre, lås). *Første skive skrevet natt til 4. desember:* se [HENDELSESFORMAT](HENDELSESFORMAT.md). Bare hendelsesskriptene er flyttet over, uten endret oppførsel.
12. **F10-side over nattas hendelser** med seen, glimpsed og missed. *Levert i d252 (Tonight).*
13. **Tvunget blikk**, høyst ett sekund, etter en lyd, høyst én gang i uka. *Flettet natt til 4. desember, `s47.gaze.ForcedGlance`:* bare ved den bleke i lyktkanten på gården, etter ett fottrinn, ikke under kjøring eller når bevegelse er slått av i innstillingene.

## Arbeidsmåte

- Del 1 skrives i to grener: `claude/gaze-anchors-20261203` (1 og 2) og `claude/night-tally-20261203` (3).
- Gjennomgang, flettegate, pakke d250, Toms test.
- Etter hver del: blind kritikertest i naturlig natt (`-S47Freeform -S47NaturalDay=8`) og ny runde.
