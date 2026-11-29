# Sniking, virkelighetsforvrengning og gamepad

29. november 2026 · Forslag og kildekontroll av 0.9.232 (`edfa5eb7b`).

## Sniking i dagens spill

**Krav for alle skapningsmøter:** Huking, fottrinn, lykt og faktisk dekning skal gi spilleren en reell fordel. Det gjelder også de fem nyere Tripo3D-figurene, digitale reservekropper, dyr og korte glimt. Hver type beholder sin rekkevidde, reaksjonstid og særregel. Direkte kontakt, egen lyskilde og sist kjente posisjon har fortsatt betydning. I korte glimt kan gevinsten være mer tid til å observere eller å kunne trekke seg unna uoppdaget. [Gjennomgang per vesen og scene](VESENREGISTER.md)

**Ja, huking påvirker både bevegelse og hva romvesenene oppfatter.** Standardbinding er Ctrl eller klikk på høyrestikken. Full huking senker øyehøyden med 62 cm og halverer gangfarten. Grunntallene for de små er 40 % kortere synsrekkevidde og 60 % kortere rekkevidde for lyden av skritt når spilleren huker seg. Andre trusler bruker egne regler, og en tent lykt kan røpe spilleren. Under enkelte bord på SARO finnes et eget skjul. Jakta kan søke ved sist kjente posisjon og ta opp igjen forfølgelsen ved ny observasjon.

Alderete sender allerede spillerens huking inn i den delte syns- og lydtesten for den lille, den bleke og den høye. Den felles lyssekvensen måler også et lavere treffpunkt ved huking. Scener med egne regler, som Skyggemannens forløp ved Plaza, må kontrolleres hver for seg. For hver type og egen scene sammenlignes stående, hukende, hukende med lykt, spilleren bak et siktbrudd og spilleren som går i skjul mens figuren ser det.

Gjenbruk spillerens huking, syns- og lydtestene og den eksisterende jakta. Forbedre lesbarheten i Alderete med lave, hørbare skritt, tydelig lyktestatus og en reaksjon på at noe hørte lyd. Figuren kan stoppe og se mot lydkilden før den går dit. Spilleren kan endre rute etter å ha brutt sikt. Et gjemmested må tåle at figuren undersøker der den faktisk så spilleren forsvinne. En effekt eller animasjon i seg selv skal aldri endre hva figuren vet.

**Prøve i Alderete:** Bruk to faktisk sammenhengende ruter fra undersøkelsesområdet til uteområdet, basert på den eksisterende plantegningen. Prøv begge retninger med spillkollisjon, dører og eventuell AI. Sperr hovedinngang og hovedtrapp hver for seg og samtidig. Sammenlign stående med lykt, lav og mørk, og inngang i skjul mens figuren ser spilleren. Prøv samme obligatoriske spor og samme flukt for alle tre. [Byggeplan for Alderete](../AldereteFarmV2/UNREAL_BYGGEPLAN.md#undersøkelse-sniking-og-flukt)

## Virkelighetsforvrengning ved kontakt

Dagens bortføringssekvens har flimring i lykta, sveipende lys, nedtoning og endret bevegelse i lyset. Den første visuelle prototypen bygger på samme kontaktforløp og på prosjektets eksisterende tonepass. Velg én hendelse ved Alderete og bygg den i tre lesbare trinn.

| Kontakt | Hva spilleren opplever | Hva som styrer det |
| --- | --- | --- |
| Nærvær | Noen metallkanter bøyer seg svakt rundt lysretningen. Romlyden dempes, mens skritt og dører er tydelige. | Den eksisterende hendelsen varsler et nærvær som spilleren kan oppfatte. |
| Direkte kontakt | Forvrengningen følger lyskjeglen. Gjerdestolper og dørkarmer forskyves lokalt i bildet. Et kort punktlys kaster en skygge som avslører at fenomenet står i rommet. | Eksisterende kontakt eller faktisk treff av lyset. Masker med scenedybde hvis effekten ellers lekker gjennom vegger. |
| Etterklang | Det siste rykket trekker seg tilbake fra fenomenets plassering. Lyden kommer gradvis tilbake. Spilleren kan straks lese dør, kompass og utstyr. | Kontakt opphører eller scenen går inn i sin eksisterende slutt. |

Koble fasene til én transient kontaktprofil med verdensposisjon, styrke og inn- og utfasing. Start med ett postprosessmateriale som forvrenger scenefargen innenfor en myk, projisert maske. Legg til dynamisk lys og lyd fra samme posisjon for dybde og retning. Bruk en kort visuell forskyvning fremfor å endre spillerklokka. Behold eksisterende tonemapping og prøv passrekkefølgen mot tonepass og TSR i UE 5.8.4. Fjern materialpasset når det ikke er aktivt. Kameraets bevegelse, forstyrret bilde og vibrasjon skal ha egne avgrensninger. Bruk de eksisterende innstillingene for dempet blinking og redusert bevegelse, med en lesbar versjon som kan uttrykkes gjennom roligere lys og lyd. [Epic om postprosessmaterialer i UE 5.8](https://dev.epicgames.com/documentation/unreal-engine/post-process-material-user-scene-textures-in-unreal-engine?application_version=5.8)

Sjekk samme utsnitt med og uten effekt på lokal Vulkan og over Moonlight. Bruk en scene med en døråpning, en vegg og en synlig trussel. Spillerens HUD, retikkel, dørprompt og undertekst skal være lesbare gjennom hele forløpet. Sammenlign GPU-tid og enkeltrammer i oppvarmet 1440p og sjekk profilene med og uten komfortvalg. Se spesielt etter etterslep i TSR og synlig blokkstøy etter TV-koding. Kontroller at pause, avbrudd og last slipper bildet og lyden tilbake til riktig tilstand, og at ingen endring gjør et feltfoto til bevis uten vanlig bevisregel.

## Hele spillet med gamepad

**Første PC-tilpasning i kildekoden:** TRACKING får `A` for å aktivere eller avslutte styringen av siktemerket, D-pad for retning og `X` for å veksle mellom 5° og 1°. Deretter velges den vanlige `POINT ARRAY`-knappen. ARRAYs antenner kan velges med D-pad og `A`. RECEIVER får `LB/RB` for tilgjengelige faner, og `X` holdt inne gir grovjustering mens en skive redigeres med D-pad. Bygg, selvtest og en kontrollerprøve fra TRACKING til en lagret opptakslinje gjenstår.

0.9.232 har allerede bevegelse, blikk, huking, bil, kamera, menyer, notatbok og virtuell peker. Den gamle kontrollerløypa beviser utvalgte handlinger gjennom Linux, SDL og Slate. En full runde på dagens pakke via Moonlight gjenstår. Walkie-snakk har en knapp. Handlingen for kanalbytte mangler en direkte gamepad-binding.

| Arbeid | Oppførsel som skal gå an å bruke fra sofaen |
| --- | --- |
| Handlingsregister | Gå gjennom spillerhandlinger og kontekstene til fots, i bil, med kamera, med radio og i paneler. En handling må ha en direkte knapp eller en synlig gamepad-vei. Første retting er walkiekanal via radiopanelet med samme kanalhandling som tastaturet, deretter prøves radiopanelet også i bilen. |
| Slate og instrumenter | Gi modalene forutsigbart startfokus, synlig fokus og tilbake til riktig rad. Legg inn trinnvis kontroll for frekvens, finjustering, array, spoling og kart. Erstatt obligatorisk kortdrag med et valg for å plukke opp og plassere. Behold høyrestikkpekeren for fri plassering. |
| Andre spillmodi og avbrudd | Prøv tittelskjerm, innstillinger, ny sak, lagring, Fortsett, pause, Freeform, Story og INVASION. Knappetekst skal vise aktiv enhet, og frakobling, ny tilkobling og lukking av panel skal aldri overføre en holdt avtrekker til gass eller lukker. |

**Leveringskrav:** Gjennomfør start, bil, walkie og kanalbytte, Alderete med sniking og foto, mørkerom, signalmåling, funn i notatboka, lagring og Fortsett med en fysisk gamepad koblet til TV-ens Moonlight-klient. En spiller skal også kunne løse alle påkrevde paneler og fullføre de øvrige spillmodusene med gamepad. Før resultat per spillflate og per konkret oppgave. Bruk den eksisterende testløypa for raske regresjoner og TV-prøven for fokus, ergonomi, strømming og eventuelle haptiske signaler. [Prosjektets gamepad-guide](../../../Active/Guides/GAMEPAD.md) · [Epic om fokus og analog peker i UE 5.8](https://dev.epicgames.com/documentation/en-us/unreal-engine/commonui-input-technical-guide-for-unreal-engine?application_version=5.8)

Rekkefølge for en første spillbar prøve er radiobinding og menyfokus, deretter Alderete med syn, lyd og flukt, så kontakteffekten på samme rute. Prosjektbibliotekets `unreal-gameplay` ga metoden for å følge produksjonsinput og tilstand. `unreal-lookdev` ga før/etter-kontrollen i motor med samme utsnitt og grafikkprofil.
