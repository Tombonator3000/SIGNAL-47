# Testing, lagring og levering

Velg sjekkene som dekker endringen. Bruk tidligere resultater når endringen lar det som ble testet være intakt.

## Velg testen som svarer på spørsmålet

| Spørsmål | Egnet sjekk |
| --- | --- |
| Hvordan ser modellen ut under lys og fra ulike vinkler? | Blender-render med kjent revisjon, kamera og positur |
| Hvordan ser den ut i det aktuelle bygget? | Opptak fra spillet |
| Laster spillet riktig tilstand etter feil eller omstart? | Kontrollert test av lagring og gjenoppretting |
| Klarer spilleren å utføre handlingen og gå videre? | Spill gjennom med de faktiske kontrollene |
| Holder bygget ytelsesmålet? | Mål bygget på oppgitt maskin og med oppgitte innstillinger |

Test fokus, bekreftelse, avbryt og tilbake i menyer som endres. Bruk aktuelle skjermstørrelser hvis oppsettet endres. For ytelse, oppgi maskinvare, renderer, oppløsning, kvalitetsnivå, oppvarming og måleperiode. Se etter lange enkeltbilder i tillegg til gjennomsnittlig FPS.

## Test lagring med en egen profil

Bruk en testprofil som kan kastes når du fremprovoserer feil. Bevar ekte lagringer og sammenlign kildefilene etterpå hvis testen bruker kopier. Sjekk at eventuelle bilder og lydfiler faktisk kan åpnes.

Bestem når en lagring er fullført, og hva som skal bevares hvis skrivingen feiler eller avbrytes. Prøv de tilfellene endringen berører, som manglende eller skadet hovedlagring, gyldig reservekopi, avbrutt skriving, scenebytte og omstart. Bevar gamle filer før en ny gjennomspilling tar over. Bruk bare reservekopier som tilhører den aktuelle gjennomspillingen, og kontroller at innlastingen bruker samme lagring som spilleren så i forhåndsvisningen. Hvis en lagring består av flere filer, prøv avbrudd mellom skrivingene og sjekk hvilke filer som er bevart.

## Prøv pakken som skal leveres

Knytt pakken til kilderevisjonen og noter eventuelle lokale endringer. Kontroller filinnhold, arkivstier og kjøretillatelser. Bruk sjekksum for pakken som faktisk skal leveres. Pakk ut til en annen sti, start med pakkens starter og bruk en egen profil. Stopp testen hvis utpakking eller oppslag av starteren feiler. Kontroller hvilket bygg som faktisk kjørte.

Før resultatet i prosjektets eksisterende overlevering med bygg, framgangsmåte og testbevis. Bruk PASS for bestått sjekk, FAIL med observert feil, UNVERIFIED med manglende test og N/A med grunn. Behold fungerende standardbygg hvis en nødvendig test mangler for kandidaten. Sjekk mål og synlighet før autorisert publisering, og riktig gren og kontrollstatus ved en autorisert merge.
