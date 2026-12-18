# Til Claude Code om feltnotatboka

**Status** Under arbeid. **Gjelder** Innbygging av notatbokgrafikk i Unreal. **Sist kontrollert** 18. november 2026.

Tom ber om å bruke [konseptene og grafikken](DESIGN.md) i spillet. UI-endringene er allerede flettet lokalt som `06cc0fdd4`. Det gjenstående arbeidet er å koble opp de grafiske lagene og utstyrstegningene i Slate og kontrollere resultatet i spillet. Kartoppslaget og kartbetjeningen skal beholdes slik de er.

Spilleren skal kunne finne neste handling, lese en original, føre inn en observasjon og sjekke hvor utstyr ligger uten å lete gjennom en vegg av håndskrift. Bilder av materialene gir notatboka en fysisk plass i 1986. Maskinskrift, tydelig fokus og faste kontrollhint gjør den rask å bruke i felt. Konseptbilder viser hierarki og plassering. Spillkoden eier tekster, frister, mengder, lesestatus, avkrysning, fokus og tastetips.

1. Bruk `SS47Notebook.cpp` som inngang. Legg bokoppslag, papir, notatark, post-it, teip og faner inn som egne grafiske flater. Bruk post-it til én relevant kort beskjed, eksempelvis neste steg i Now. Behold tilstrekkelig flate for lengre tekst og store fonter.
2. Bruk lyst faneark for øvrige faner og mørkeblått ark for aktiv fane. Tegn fanetekst og fokus over grafikken. Behold eksisterende treffområder, seksjonsvalg og tastatur-/kontrollerflyt.
3. Bruk rullbare bevisark i Knowledge og Documents. Hold arkets festepunkter ved toppen mens teksten får plass etter lengde. Bevar åpning av originalen og skillet mellom kilde og registrert observasjon.
4. Slå opp Kit-grafikken etter stabil ID fra `US47Flow::KitItems` og `S47Holdings::Gather`. [INVENTAR.md](INVENTAR.md) og [filkartet](Inventar/inventar.json) dekker både utstyr, oppgraderinger og stock-/statusrader. Bruk samme grafikk når gjenstanden flytter sted eller får en ny tilstand. Bruk standardvisningen når en rad har en ukjent ID eller en fil mangler. Figurene i Kit er UI-tegninger og krever ingen endring av spillmodellen.
5. Bruk den etablerte teksturlastingen for Slate i Unreal. `S47Image::Art` leser dagens Kit-tegninger fra generert `Content/WebData/art`; kildene i denne designmappa må inngå i den avtalte Unreal-stagingen eller importeres som egne UI-teksturer. Test med den pakken Tom skal spille.
6. Kjør `-S47NotebookViews` og `-S47SelfTest`. Se Now, Events, Documents og Kit i spillet. Åpne en lang original, registrer én hendelse med tastatur og én med kontroller, og sjekk et tomt samt et sent inventar. Sammenlign kartoppslaget mot referansebildet fra før innbygging.

Arbeidet her leverer PNG-kilder, konseptbilder og kontrollert ID-dekning. Innbygging og verifisering i det kjørende spillet gjenstår.
