# Felles AI for NPC-er, fiender og aliens

[Lærdom og neste prøver](LAERDOM.md).

[Åpne den interaktive AI-modellen](alien-ai-modell.html).

Forslag for SIGNAL / 47. Bygg videre på C++-arbeidet i S47AlienAI og Roswell. Målet er én beslutningskjerne med ett sett verktøy for feilsøking og spilltest, og profiler som gir hver figur en gjenkjennelig måte å handle på. [Gjennomgang av dagens kode](ANALYSE.md) · [S47AlienAI.h](../../../../unreal/Signal47/Source/Signal47/Public/S47AlienAI.h).

## Hva kjernen gjør

| Del | Ansvar |
| --- | --- |
| Sansing og kunnskap | En felles kontrakt for observasjoner med kilde, sted, tidspunkt og sikkerhet. Minne skiller siste sikt, hørsel og antakelser. Figurens egne sanser og kommuniserte observasjoner bestemmer hva den vet. |
| Regler og tillatelser | Spillmodus, sceneregler og figurens evner avgrenser hvilke handlinger som er gyldige. Kontroller både ved valg og utførelse. Gjenbruk gjeldende kontaktregler per møte, så Freeform-prøvens observatører, ordinære nærkontakter og INVASION beholder sine ulike tillatelser. |
| Valg av mål | Velg blant gyldige mål som undersøk, observer, beskytt, fortsett oppgaven, trekk deg unna eller forfølg. Bruk profilvekter og situasjonsfaktorer. Revurder ved meningsfull endring, eller når en handling fullføres, mislykkes eller utløper. En tydelig overgangsterskel holder figuren på en påbegynt handling til noe faktisk endrer seg. |
| Handling og kropp | Små oppgaver som «gå til punkt», «lytt», «varsle» eller «snakk». De rapporterer resultat tilbake. Bevegelse, kollisjon, animasjon og dialog bruker figurens eksisterende utførere bak felles grensesnitt. |
| Regi | Eksisterende Director kan styre når et møte får starte eller roe seg. Skapningens beslutning bruker dens egne observasjoner. Varsling mellom aktører følger en konkret handling og et signal med kilde og alder. |

Bruk poengvalg der flere mål konkurrerer. Gjennomfør hvert mål med et lite sett tydelige tilstander eller oppgaver. Behold absolutte regler i C++ og vurder Unreal Data Assets for redigerbare profiler etter at første prøve har vist hvilke verdier designere faktisk trenger. [Kevin Dill og Dave Mark om utility AI](https://www.gdcvault.com/play/1012410/Improving-AI-Decision-Modeling-Through2d) · [Epic om Data Assets](https://dev.epicgames.com/documentation/en-us/unreal-engine/data-assets-in-unreal-engine).

## Profiler og signaturer

Start med separate akser for **nysgjerrighet**, **aggresjon**, **forsiktighet** og **utholdenhet**. Nysgjerrighet avgjør hvor mye et ukjent spor frister. Aggresjon avgjør hvor lett figuren velger konfrontasjon når den er tillatt. Forsiktighet påvirker avstand, dekning og tilbaketrekning. Utholdenhet påvirker hvor lenge figuren følger opp en troverdig observasjon. En profil velger også hvilke mål og handlinger figuren har, og hvordan den varsler spilleren. Situasjonens alarm og frykt, samt korttidsminnet, tilhører individet.

Bygg hver figur av fire valg med eget ansvar. **Profilen** eier mål, temperament og signaturhandling. **Møterollen** angir scenens oppgave og tillatelser. **Kroppen** bestemmer hvilke bevegelser, riggklipp og effekter som kan utføres. **Beviskategorien** avgjøres av det spilleren faktisk observerer. Det lar Pale, Crab og Crawler ha forskjellige handlinger selv når en scene gjenbruker kropp eller dossierkategori. En menneskelig NPC kan bruke de samme grenseflatene til å fortsette en jobb, svare på kontakt eller varsle.

Evaluer i rekkefølgen **sans og minne → tillatte mål → valg av mål → oppgave → utførelse**. Ved lik poengsum brukes stabilt valg med kjent seed. En oppgave som ikke kan utføres, gir en eksplisitt grunn som kjernen kan bruke til å velge på nytt. Et utsatt rutesøk skal kunne fortsette når det får budsjett. Signaturregler som Skyggemannens stopp under observasjon kontrolleres også i utføreren og ved faktisk flytting.

[Alienregister, profilkort for spillets figurer og fem Tripo3D-profiler](ALIENPROFILER.md) · [Designbibelen](../../../DesignBible-2026-10-27/DESIGNBIBEL.md#7-aliens-og-andre-trusler).

## Pilot og overgang

1. Kartlegg faktiske innkoblinger og kontrakter for Roswell, FieldChase, INVASION og ordinære NPC-er. Bruk eksisterende S47AlienAI som inngang, og hent sanse- og ruteprøvene fra Roswell der de passer. Etabler én aktiv beslutningseier per figur, med kjent rute fra stimuli til utførelse.
2. Spill av samme registrerte stimuli i eksisterende logikk og i den foreslåtte kjernen. Logg hvilke mål som ble avvist, poeng for de gyldige og observerbart resultat. Test samme seed, lyddekning, skjult spillerposisjon, blokkert og utsatt rutesøk, avbrudd, kontaktregler og lagring.
3. Bruk East Wing til første spillbare prøve. Hør samme boks som observatørprofil og inntrengerprofil på hver sin kjøring. Etter et siktbrudd må spilleren kunne forstå hvorfor den ene lytter og den andre følger siste kjente spor. Prøv hovedruten blokkert og en toveis alternativ rute med faktisk kollisjon, dører, trapper og sikt.
4. Bruk én ordinær, fredelig NPC som tredje profil. Test rutine → henvendelse eller forstyrrelse → gjenopptatt oppgave. Når kontraktene er verifisert i ordinær spilling, flytt eierskap scene for scene. Fjern gamle beslutningsgrener når alle kallere er flyttet og eksisterende probe- og spillbevis er dekket.

For ytelse brukes hendelser for viktige endringer, sjeldnere beslutningsoppdatering langt fra spilleren og felles budsjett for kostbare sanse- og rutekall. Pause, nye sansehendelser og kontakt nær spilleren må fortsatt håndteres korrekt. Mål kostnad med flere samtidige aktører i representativt pakket spill.

Senere kan samme kjerne lære en liten, avtakende preferanse innen per-individets gyldige valg. Eksempelvis kan gjentatte ubekreftede kast gjøre «stopp og lytt» mer sannsynlig. Mini-LLM kan eventuelt foreslå en replikk i en dialogoppgave. Målvalg, sansegrunnlag og konsekvenser forblir styrt av spillkoden. [Erfaringslæring og LLM-prototype](ANALYSE.md).

Prosjektbibliotekets game-ai-skill bidro med grenseflatene fra sansing via beslutning til bevegelse. Arkitekturen og profilene er designforslag basert på kildegjennomgang. Første spillbare prøve gjenstår. [Game AI-kilden](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/blob/c6ca6c41c839b68319ffc08430b99ab768debc32/skills/disciplines/game-ai/SKILL.md).
