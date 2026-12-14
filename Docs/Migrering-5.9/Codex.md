# Arbeidsordre til Codex · SIGNAL / 47 · Unreal 5.9

Fortsett fra siste faktiske tilstand. Gjennomfør oppdraget selvstendig i rekkefølgen etappe 6, 6B og 7. Tom har valgt en ny verden i samme Unreal-prosjekt. Bevar fungerende spillkode, bygg og lagringer. Start med første uløste oppgave etter kontroll av aktiv spilløkt. Ikke stopp etter planlegging.

## 1. Finn riktig grunnlag

Les AGENTS.md og unreal/AGENTS.md. Start med Docs/Migrering-5.9/README.md, Proevemigrering.md og Etappe-6B.md. Hent dem fra https://github.com/Tombonator3000/SIGNAL-47/tree/main/Docs/Migrering-5.9 hvis nyeste vedtak mangler lokalt. Les bare berørte avsnitt i STATUS, TODO, DECISIONS, CURRENT_HANDOFF, unreal/OPPGAVER.md og arkivet. Denne 6B-planen går foran gamle føringer om å detaljmigrere veier og alle bygg eller gå rett til 7.

Sjekk lokal Git-status, siste commits, alle worktrees, endrede og usporede filer, arbeidsordrer, aktive motorjobber, spillerøkt og diskreserve. Ikke avbryt Tom. Nyeste komplette lokale utviklingsgren er utgangspunktet. GitHub main kan være eldre. Ingen blind pull, reset, overskriving eller sletting. Beskytt prøveprosjektet i Saved og private data. Maks fire arbeidskopier, én tung jobb via q.py, minst 100 GB ledig etter beregnet toppbruk.

## 2. Fullfør etappe 6 på 5.9

Følg åpne M1–M7. Kontroller den eksisterende 5.9-prøven mot oppdatert 5.8-arbeid. Kontroller UE59.patch med git apply --check i isolert kopi og tilpass kun avvik. Ta med siste stasjonsrettinger i S47Props.cpp, S47StationLampMount.h, E6-LAMP1, Python-verktøy, Narrative og nytt arbeid siden adc11e807. Beskytt D335, D336 og retur til 5.8.

Gjenbruk gyldige bevis fra C++-bygg, åpning av tre kart, kald gjenåpning av SARO, MCP og Vulkan-meny. Test ordinær Freeform, feltreise, bevis, lagring, kald oppstart og Fortsett. Bruk egne profiler og kopier av eldre lagringer. Kontroller bonusmodusene, ytelse, Linux-pakke og retur. Registrer hva som faktisk består. Meny alene er ikke spillgodkjenning.

Bevar SARO med alle bygg og antenner, bensinstasjonen og radiostasjonen. Ikke bruk kvote på detaljforbedringer av gamle veier, vegetasjon, kino, motell, boliger eller andre bygg som erstattes. Behold referanseverdenen spillbar. Ved blokkering dokumenteres årsak og neste konkrete handling. Fortsett uavhengig arbeid uten å erklære etappen ferdig.

## 3. Etappe 6B – bygg landskapet og veinettet på nytt

Lag et isolert redigerbart kart i det samme prosjektet. Bruk 6B.1–6B.5 i Etappe-6B.md. Finn nødvendige spillavhengigheter i den gamle verdenen. Gamle koordinater er sammenligningsgrunnlag. Du har frihet til å flytte bygg, endre høyder, omforme kryss og legge om veier når det gir bedre kjøring, orientering og spillrytme.

Første mål er en kjørbar prøve SARO → bensinstasjon → radiostasjon → SARO. Mål referanseruten. Sammenlign høydedrag og elvedal med to grove splineforslag i ett terreng. Vis oversiktskart, høydeprofil, tomter og utsikt i førerhøyde. Prøv samme bil begge veier, i dagslys og mørke. Velg etter faktisk kjøretid, sikt før kryss, stigning, hjulkontakt, landemerker, skjul og hendelsesrytme. Unngå detaljproduksjon av begge alternativer.

Bruk Landscape med Edit Layers, splines, tydelige veikryss, skuldre, grøfter, lokale tomtetilpasninger, avkjøringer, parkering og ganglinjer. Unngå dobbel høydeberegning. Bruk repeterbar PCG/Foliage med masker for vei, tomter, siktsoner og antenner. Endre en sving og bekreft at vegetasjonen følger med.

Bevar de tre stedene som fungerende helheter. Kontroller alle 27 antenner med 108 deler og stasjonens fire røtter med 18 lys. Gi øvrige bygg gråbokser med proporsjoner, rom, innganger, gulv, kontaktpunkter, fluktruter og kollisjon. Behold nødvendig historie, jakt, strøm og interaksjon. Test ruten med blokkert hovedinngang og hovedtrapp.

Vis en tidlig spillbar pilot med målinger og kort begrunnelse for valgt trasé. Utvid deretter til resten av verden. Behold gammel verden som returalternativ til godkjent prøve og pakke.

## 4. Rens kode kontrollert

Kartlegg brukere av S47Web, S47RoadShape, S47RoadTerrain, S47Relief, S47World, S47Drive, S47Three og eksisterende ankre. Skill mellom fungerende spilllogikk og gammel generering. Flytt én funksjon om gangen til stabile ID-er og lokale transformasjoner. Kontroller enheter og akser. Bruk eldre revisjoner til å hente dokumentert manglende funksjoner. Ikke fjern all kode med Web i navnet.

Versjoner lagringer. Test eldre innendørsposisjon, vei, parkert bil og manglende anker på kopier. Bevar natt, tid, utstyr, bevis, økonomi og hendelser. Ingen dobbel utbetaling eller ny utløsing ved retur. Fjern gammel logikk først etter at erstatningen er kontrollert. Oppdater dokumentasjon og sikre en reverserbar endring per sammenhengende leveranse.

## 5. Etappe 7 – operatørrommet først

Etter godkjent 6B starter du med bord, CRT, radio og kabel i SARO. Følg Kvalitet.txt i migreringsarkivet og oppdatert lokal kvalitetsplan. Søk i prosjektbibliotek, ressursoversikt og ved behov lydkart før valg. Ingen kjøp, betalte API-er, opplasting av privat materiale eller eksterne genereringstjenester uten godkjenning.

Bruk Blender, Python, Geometry Nodes og lokal AHa-3D-inspirert kontroll ved behov. Inspiser geometri, PBR, kantprofiler, kabelheng, kontaktflater, LOD og teksturinnlasting. Bruk MCP, Python eller eksisterende verktøy til fire faste vinkler, nærbilder fra 30–50 cm, dagslys, natt og strømbrudd. Se på bildene og korriger synlige feil. Mål ytelse og vurder romlyd og betjening.

Lever et spillbart operatørrom med før/etter-bilder, lyd og målte kostnader. Vent på Toms godkjenning før bred utrulling. Viderefør 7A–7K, inkludert visuell finpuss av landskapet fra 6B, Melkeveien, Niagara, lyd, analoge feil, filmoverlegg, hender, fysikk, røyk og Night Shift. Bevar den reviderte 30-nettersbuen i Freeform.

## 6. Spar kvote gjennom hele oppdraget

Bruk én hovedagent og bare nødvendig uavhengig gjennomgang eller konkret tidsbesparende delarbeid. Les korte utdrag og filtrerte logger. Bruk lokale skript, felles testgrunnlag, egen cache per motor, inkrementelle bygg og kontaktark. Samle endringer før en motorprøve. Full pakking ved leveransemilepæler. Vent på lokale jobber uten tett polling. Etter to like feil, revurder årsaken. Ikke endre abonnement eller modellvalg.

Rapporter kort ved spillbare milepæler. Oppgi revisjon, motor, profil, hva som er målt, hva Tom kan teste, første åpne avvik og neste handling. Sikre arbeid og oppdater GitHub-planen ved bekreftede resultater. Beskytt lisensierte filer, private kataloger og lagringer. Ved knapp kvote prioriter fungerende leveranse og presis overlevering fremfor mer analyse.

Begynn nå med første åpne kontroll.
