# Kritikk av Codex' forslag: foto som høydepunkt og enklere løkke

**20. november 2026.** Tre kritikere leste Codex' to tekster (foto som høydepunkt, overkomplisert løkke) mot koden og dokumentene. Ingen av dem spilte spillet. Én sjekket påstandene mot kilden, én vurderte designet, og én fulgte spillerens tre første netter steg for steg i koden. Linjehenvisninger gjelder `unreal/Signal47/Source/Signal47/Private` ved 0.9.150.

## Konklusjon

Codex har rett i retningen og tar feil i midlet. Spillet tar i dag funnet fra spilleren på akkurat de stedene Codex peker på. Men ingenting i koden tvinger kjøp, mapper eller rapporter, så å ta dem ut løser ikke problemet og fjerner det som bærer 30 netter. Friksjonen ligger i hvor mye spillet forteller, og i veien fra «jeg hører noe» til «jeg ser bildet».

## Der Codex har rett (bekreftet i koden)

| Påstand | Slik er det i dag |
|---|---|
| Hendelser dreier og zoomer blikket i fotoøyeblikk | `camera_snap` brukes i `beam_figure`, `eyes_window`, `dish_lights` og `figure_near_close`. I `beam_figure` står figuren i 1,7 s, og spillet sikter for spilleren (`S47Happenings.cpp:4900`). |
| Spillet sier fasiten for tidlig | Array-utbruddet gir seks pip, en toast med asimut, kartsirkel, nål og tanken «It's on my map», pluss en OPS-linje «Drive out and look» (`array_burst.json`, `S47Happenings.cpp:1357`). Ankomstteksten beskriver sporet. Bildet får en beskrivende tittel allerede ved eksponering. |
| Blitsbonusen står i veiledningen | $5 for blitsbelyst figur nevnes i første-gangs-toasten og i butikkteksten (`S47CameraKit.h:48`, `S47Openings.cpp:55`). |
| Harmløse turer mangler en ordentlig slutt | Sju falske alarmer finnes (ku, skurdør, hare, kjøleskap osv.), men de er lyder der spilleren står, med en tanke som forklaring. Ingen harmløs hendelse man kjører ut til og ser forklaringen på. |

## Der Codex tar feil eller mangler noe

- **Ingen plikt til å kjøpe, føre mapper eller rapportere.** Kameraet og en rull på 36 bilder er gratis, mappene fylles av seg selv, og linse ($55) og blits ($32) er valgfrie. Presset er bare økonomisk (ukearket).
- **Nærbilder er ikke alltid mest verdt.** Ved feltkilder gir avstand ingen bonus (Toms avgjørelse 4). Uten kilde teller motivets størrelse i bildet 0,6–1,25×.
- **Fremkallingen viser allerede spillerens eget utsnitt** (ekte opptak), og forstørreren kan avsløre små ting man ikke så (`S47Enlarger.cpp:150`).
- **Tre ting Codex tror finnes, finnes ikke:** verdi for sammenheng i vide bilder, at zoom svekker hørselen, og at blits avslører spilleren andre steder enn på gården.
- **Fatal Frame lar seg ikke overføre direkte.** Der er kameraet et våpen. Hos oss gjør det ingenting med motivet, så «tør jeg vente til den snur seg» trenger en egen gevinst (sjeldnere positur, bedre original).
- **«Oppdag selv» uten sikkerhetsnett svikter.** Tre bomturer på rad gir en spiller som blir hjemme. Peilingen må bære oppdagelsen.
- **Uten kjøp og vurdering skiller ingenting natt 3 fra natt 20.** Codex foreslår ingen erstatning for månedens ryggrad (Dales vurdering, tak på $60 i uka, stigende utgifter).

## Veien i dag: 14 påkrevde steg

Fra «hører noe» til «ser bildet»: lese toast og kart, hente kameraet i fotolaben (én gang), låse seg ut, starte bilen, kjøre, gå til stedet, løfte kameraet, ta bildet, kjøre hjem, lukke labdøra og slå på mørkeromslyset, fremkalle, flytte til fiksér, hente bildet, registrere ved OPS. Første signal med peiling kommer ca. 40 minutter ut i natt 1, etter en opplæring på fem steg uten kamera. Første natt har ikke noe levende motiv som kan ses fra bilen; glimt varer 1,7–3,8 s.

**Bærer spenning:** kjøreturen i mørket, veien ut til fots, ventingen, blitsvalget og hvor nær man tør stå. **Ren friksjon:** å hente kameraet, tre trykk ved benken, egen tur til OPS for å registrere.

## Anbefalte endringer, rangert

| # | Type | Endring | Billigste prøve |
|---|---|---|---|
| 1 | Kutt | Ta `camera_snap` ut av de fire fotoøyeblikkene, og la figuren i `beam_figure` stå lenger (5–8 s) så spilleren rekker å finne og løfte kameraet selv. | Spillprøve: «Hva fikk deg til å ta akkurat det bildet?» |
| 2 | Kutt | Array-utbruddet: behold lyden og skriveren, fjern toasten med stedsnavn og tanken «It's on my map». Peilingen står på utskriften og kartet for den som ser etter. | Tell hvor mange som drar ut uoppfordret natt 1. |
| 3 | Kutt | Fjern den beskrivende tittelen ved eksponering og blitsbonusen fra veiledningen. La bildet få navn først når det er fremkalt og studert. | Spør: «Hvorfor brukte du blits?» |
| 4 | Juster | Kameraet ligger i jeepen eller i hånda fra start. Benken blir ett trykk med en kort venting. Betaling ved henting, uten egen tur til OPS. | Mål tiden fra bilde til fremkalt bilde. |
| 5 | Legg til (lite) | Én harmløs hendelse man kjører ut til og ser forklaringen på gjennom søkeren (to lys som rygger en tilhenger). Høyst én av fire turer. Bygges på `missing_person`-pickupen og lysene som finnes. | Spør: «Stolte du på lysene natta etter?» |
| 6 | Juster | Gevinst for å vente: holder man en figur i søkeren til den snur seg, gir bildet en sjeldnere positur og bedre kvalitet. Dales ukevurdering leser beste bilde, ikke bare penger. Etter to bomturer smalner neste peiling. | Logg hvor ofte spillere holder mot å knipse. |

Kjøp, mapper og ukeark blir stående som frie valg. Array-reparasjonen er allerede fredelig og ikke et vilkår for observasjon (unntatt under seks antenner).

## Ikke avklart uten spillprøve

Om klokka står under opplæringen, reell kjøretid, om spilleren i det hele tatt rekker et utbrudd natt 1, om toasten oppleves som invitasjon eller plikt, og om en vanlig natts signal kan høres endre seg uten hjelp.
