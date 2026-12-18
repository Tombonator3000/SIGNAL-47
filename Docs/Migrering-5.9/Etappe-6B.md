# Etappe 6B · Nytt terreng, veinett og plassering av bygg

**Vedtatt retning 14. desember 2026. Planlagt arbeid.** [Etappe 6](README.md) sikrer 5.9 og en fungerende referanse. I 6B lager vi et separat kart i samme prosjekt. Først når den nye verdenen er spillbar, starter den visuelle etappe 7 i SAROs operatørrom. Denne rekkefølgen gjelder foran eldre arkivtekster.

## Hva skal endres?

Vi kan flytte både veier og tomter. Tidligere koordinater brukes for å finne avhengigheter og sammenligne reisetider. Behold kjennemerker, funksjoner og nødvendige relasjoner mellom steder. Velg høyder og avstander etter kjøring, orientering og dramatikk fra spillerens synsvinkel.

| Innhold | Beslutning i 6B |
|---|---|
| SARO, kontrollrom og sidebygninger, garasje, anneks, 27 antenner | Bevar som fungerende helhet. Flytt samlet med interne avstander og orientering intakt først. Kontroller sikt til himmelen, kabler og adkomst ved endret terreng. |
| Bensinstasjonen | Bevar bygg, pumper, butikk, lager, nattvakt, strøm, lys og betjening. Prøv innkjøring, parkering og varelevering fra begge retninger. |
| Radiostasjonen 1420 AM | Bevar bygning og funksjoner. Prøv adkomst, tavle, kontaktpunkter, strøm, lyd og retur til vei. |
| Øvrige bygg og anlegg | Bruk gråbokser i det nye kartet, også kino, skole, kirke, diner, gårder, motell, boliger og trafo. Behold nødvendige funksjoner i enkle erstatninger. Gode enkeltdeler kan gjenbrukes senere. |
| Veier, landskap og natur | Bygg på nytt i Unreal. Bruk egne lag for terreng, veier, tomter og vegetasjon. Hold originalkartene tilgjengelige for sammenligning og retur. |
| Spillkode | Behold fungerende systemer. Flytt romlige bindinger trinnvis til navngitte steder og lokale posisjoner. Bruk eldre revisjoner som kilde ved dokumentert funksjonstap. |

## Første leveranse er en kjørbar rute

- [ ] **6B.1 – Mål dagens rute.** Kjør fra SARO til pumpene og radiostasjonen og hjem. Logg kjøretid, høydeprofil, avkjøringer, første synlige landemerke, hendelser, stopp og relevante lagringsposisjoner. Merk hvilke steder som skal synes fra hverandre og hvilke som skal skjules. Ta samme utsnitt fra kupeen i skumring og mørke.
- [ ] **6B.2 – Sammenlign to enkle alternativer.** Lag én grov terrengmodell med to redigerbare traséforslag. Vis oversiktskart, høydeprofil langs veien og tomtegrenser. Bruk samme tre mål og samme bil. Det holder med enkle volumer og linjer før byggene kobles på.
- [ ] **6B.3 – Bygg og kjør valgt pilot.** Legg inn beholdte steder på valgte tomter. Kjør begge veier i vanlig spill med avstikker, stopp og gjenopptak. Vis Tom en spillbar prøve med kart og kort begrunnelse for trasévalget før detaljproduksjon.
- [ ] **6B.4 – Utvid veinett og gråbokser.** Legg til de øvrige stedene, fysiske rom, kjørbare forbindelser, oppdragsankre, alternative ruter og nødvendige natursoner. Behold hendelsesrekkefølgen og juster tid eller rekkevidde bare ved dokumentert behov.
- [ ] **6B.5 – Godkjenn verdenen.** Kontroller lagring og Fortsett i ny prosess, versjonert overgang fra gammel verden, full rute, bonusmoduser, editorendringer, pakket Linux-kandidat og retur. Registrer hva som er åpnet, kjørt, pakket og manuelt sett. Først da kan nytt kart erstatte referansekartet.

### To forslag som skal prøves

**A · Høydedraget.** La SARO ligge på en bred, slak terrasse med fri horisont mot antennene. Prøv en svingete grusvei ned langs en åsrygg. Fra et pass ser spilleren bensinstasjonens lys i dalen. Hovedveien følger dalbunnen. Radiostasjonen ligger på en lavere ås med egen avkjøring.

**B · Den tørre elvedalen.** La SARO ligge på kanten av et vidt platå. Veien følger en tørr elvedal rundt en mesa som skjuler byen. Pumpetaket blir synlig sent, før avkjøringen. Prøv radiostasjonen langs en gjennomgående sidevei som gir en annen vei hjem.

Dette er utprøvbare forslag. Ingen bestemt høyde, stigning eller tomt er låst. Sammenlign sikt før kryss, bremselengde, hvor lett det er å finne fram uten markør, reisetid, mulige omveier og hvor terrenget avslører eller skjuler en UFO. Velg den løsningen som fungerer best i faktisk spill. Behold målingene fra begge.

## Bygg terreng og vei sammen

1. Form store høydeforskjeller først i Landscape med Edit Layers. Bruk høydedrag, platå, arroyoer og dalsøkk som naturlige grenser. Behold nok sammenhengende flate rundt SARO og arrayet. Unngå en flat verden med isolerte hauger under hvert bygg.
2. Lag hovedvei, bygater, grusveier og adkomst med splines. Juster lengdeprofil, kurver, veibredde, veiskuldre, grøfter og terreng samtidig. Kontroller bakketopper, bunner og kryss fra førersetet. Unngå blinde avkjøringer, knekk i veibanen og doble kollisjonsflater.
3. Legg tomter i forhold til veinettet. Marker inngang, parkering, leveringsside, ramper, fundament og gangforbindelser. Tilpass terrenget lokalt. Kontroller terskler til fots og prøv å svinge, rygge og snu med spillerens bil.
4. Fordel stein, busker, kaktus, tørrgress og trær etter høyde, helning, underlag og fuktighet. Prøv PCG/Foliage med repeterbart frø og masker for asfalt, skuldre, siktsoner, bygg, gjerder og antennenes arbeidsområder. Beskytt manuelle plasseringer. Flytt én veisving og regenerer bare berørte felt for å vise at naturen følger endringen.
5. Bruk enkel visuell kvalitet til kjøringen fungerer. I 7B raffineres landskap, lag, materialer, detaljer og overganger. Bruk prosjektbibliotekets ue-auto-landscape-materials som metodekandidat etter lokal kontroll.

## Flytt funksjoner uten å arve gamle koordinater

Undersøk S47Web.cpp, S47RoadShape.cpp, S47RoadTerrain.cpp, S47Relief.cpp, S47World.cpp, S47Drive og S47Three samt kartlag og ankerregister. Følg faktiske kall fra veikontakt, høyde, områdeskifte, lyd, lys, AI, spawn, hendelser og lagring. Navnet «Web» alene sier lite om hva som fortsatt trengs.

- Før en liten oversikt per sted med stabil ID, gammel posisjon og koordinatsystem, ny eier, lokal transform, inngang, bilstopp, brukspunkt og berørt test. Kontroller meter mot Unreal-centimeter og akser før konvertering.
- La scene, bil, fotgjenger, natur og hendelser bruke samme veibane og terrenggrunnlag i det nye kartet. Unngå å legge gammel høydekorreksjon oppå ny terrenghøyde. Kontroller både dekkkontakt og spillerens kollisjon over skjøter.
- Bevar tid, inventar, bevis, radiosending, økonomi, oppdragsstatus og valg. Lagre kartversjon og forankret posisjon. Ved flyttet sted oversettes gammel posisjon til trygg plass. Test også et punkt uten passende anker, parkert bil, inne i bygg og midt på gammel vei. Behold originalfilen og vis avvik ved reserveplassering.
- Erstatt kode per funksjon. Dokumenter gammel og ny eier, sammenlign resultat og fjern overflødig logikk først når alle brukere er overført. Behold en fungerende retursti. Ikke importer gamle kildekataloger samlet.
- Hver gråboks må ha riktig størrelse, etasjer, døråpninger, gulv, kollisjon og nødvendig oppdragsinnhold. Gi viktige leteområder reelle alternative ruter og skjul. Test blokkert hovedinngang og hovedtrapp, også ved jakt. Utseende kan vente.

## Aksept og retur

| Prøve | Hva skal kunne vises |
|---|---|
| Kjøring | Samme bil i begge retninger, dag og natt. Ingen utilsiktet sveving, fastkjøring, gjennomslag eller brå høydehopp. Dokumenter verste avvik, stigning, kjøretid og bilder ved problemsteder. |
| Orientering | Spilleren finner alle tre steder og veien hjem uten testkommandoer. Kontroller at en synlig avkjøring gir tid til å bremse. Bevar nødvendig mørke og siktbrudd. |
| Spill | Spor signal, gå ut, kjør, tank, bruk butikken og radiostasjonen, sikre bevis og returner. Kontroller én registrering og én betaling. Sjekk lys ved strømbrudd og alle 108 antennedeler etter Fortsett. |
| Redigering | Flytt en tomt og et veipunkt. Lagre, åpne på nytt, regenerer berørt natur og kontroller alle koblinger. Ingen duplikater eller overskrevne manuelle endringer. |
| Drift | Sammenlign samme rute lokalt før TV-test. Mål bildetid, hakking, VRAM og oppstart. Verifiser at spillpakken bruker riktig kart og at referanseverdenen fortsatt kan startes separat. |

Ved avvik, behold nytt kart som testkart. Start gammel verden med dens egen profil. Ikke lagre en konvertert 5.9-fil tilbake i 5.8. Oppdater [hovedplanen](README.md) og aktiv status med konkret resultat og neste åpne punkt.
