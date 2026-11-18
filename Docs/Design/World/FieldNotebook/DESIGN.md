# Feltnotatboka

**Status** Gjeldende. **Gjelder** Notatbokas grensesnitt i SIGNAL / 47, Unreal. **Sist kontrollert** 18. november 2026.

Spilleren åpner boka for å finne neste oppgave, slå opp et funn eller føre inn en observasjon. Venstre side er registeret, høyre side viser detaljen eller skjemaet. Håndskrift brukes til overskrifter og egne notater. Maskinskrift brukes til oppslag, status, skjemavalg og lengre dokumenter.

- **Faner og fokus.** Vannrette fanenavn ved bokkanten, mørk blå aktiv fane og en loddrett strek ved valgt rad. Underfanene bruker samme farge for aktivt oppslag. Tastatur og kontroller har hver sine kontrollhint. Komma og venstre spakklikk blar mellom seksjoner. Oppslaget ruller fram til det sist valgte elementet.
- **Now og Kit.** Oppgaven står øverst på høyresiden med detaljer, sted og merknader under. Utstyr står på en fast linje under stedet der det ligger. Tilstand står under navnet og READY står ved høyre marg når gjenstanden kan brukes med en gang.
- **Knowledge og Documents.** Registeret gir tittel, kilde og lest-status for funn. Dokumentregisteret bruker hele sidebredden i Freeform. Søkefeltet har lys papirbakgrunn og blå ramme ved fokus. Originalteksten på høyresiden følger dokumentets lengde og kan rulles. Å åpne originalen fungerer som før.
- **Events.** Venstre side viser tid, sted og type over observasjonen. Høyre side lar spilleren velge type, velge én merknad og registrere. En hake viser avkrysning og en blå strek viser navigasjonsfokus. Siden beholder rulleposisjonen under valg og viser en kvittering når observasjonen er registrert.

Kontroller i Unreal med `-S47NotebookViews` og `-S47SelfTest`. Prøv Events med piltaster og D-pad, en lang original som må rulles, og store fonter i et mindre vindu. Kontroller at kartets venstre spakklikk fortsatt sentrerer på spilleren.

## Visuelt konsept

Varmt elfenbenspapir, mørkeblått blekk og slitasje langs ytterkantene. Håndskrift gir overskriftene personlighet. Maskinskrift bærer oppgaver, funn, kontrollvalg og dokumenttekst. Vis tastetips for aktive handlinger, og la den aktive fanen skille seg med både form og farge.

| Oppslag | Valgt grep |
| --- | --- |
| [Now](Konsepter/now.png) | Neste oppgave får en egen linje. Frist, sted og handling kan leses i samme blikk på høyresiden. |
| [Knowledge](Konsepter/knowledge.png) | Et kompakt funnregister til venstre. Kilden åpner visuelt som et festet bevisark til høyre. |
| [Events](Konsepter/events.png) | Tidslinjen kan leses separat fra skjemaet. Avkrysning har hake, fokus har sidestrek, og registreringsknappen kommer etter begge valg. |
| [Kit](Konsepter/kit.png) | Utstyr grupperes etter plassering. Én tegning, bruksstatus og tilgjengelig handling for det valgte utstyret. |

Eksempeltekster og tastetips i plansjene illustrerer plassering og hierarki. Spillet leverer faktiske oppgaver, tastetips, avkrysninger og verdier. Kartoppslaget skal beholde dagens grafikk, lagdeling og betjening.

## Grafikk til oppslagene

| PNG | Bruk |
| --- | --- |
| [Bokoppslag](Grafikk/bokoppslag.png) | Blank bok med omslag og binding. Hold bokas proporsjoner og legg linjering og tekst over lesefeltene. |
| [Papirstruktur](Grafikk/papirstruktur.png) | Lys overflate til lesefelt. Bruk som rolig flate under tegnede linjer og tekst. |
| [Faneark](Grafikk/faneark.png) | Ett nøytralt manilaark til faner. La tekst, tastetrykk og aktiv markering komme fra Slate. |
| [Bevisark](Grafikk/bevisark.png) | Tomt ark med tape i hjørnene. Hold teipen ved toppkanten og la lange dokumenter rulle i lesefeltet. |
| [Notatark](Grafikk/notatark.png) | Lyst linjert ark med revet spiralrand til korte feltnotater. |
| [Post-it](Grafikk/post-it.png) | Gul lapp for én kort påminnelse eller neste steg. |
| [Aktiv fane](Grafikk/fane-aktiv.png) | Mørkeblå variant av manilafanen, med lys tekst fra Slate. |
| [Teip](Grafikk/teip.png) | Gjennomsiktig papirstrimmel som kan feste løse ark og hjørner. |
| [Binders](Grafikk/binders.png) | Lite feste til løsark og dokumentutdrag. |
| [Lommelykt](Grafikk/lommelykt.png) | Utstyrstegning til detaljsiden i Kit. Batteri og bryterstatus hentes fra spillet. |

Grafikken har alfakanal der den ligger over andre flater. Papirstrukturen er heldekkende. [Bildeprompter](PROMPTER.md).

[Grafikk for hele inventaret](INVENTAR.md) og [beskjed til Claude om innbygging](TIL_CLAUDE.md).
