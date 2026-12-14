# SIGNAL / 47 i Unreal

**Status: Gjeldende inngang** · UE 5.8.4, Linux/Vulkan.

- [Start her: dokumentoversikt](../Docs/README.md).
- [Faktisk leveringsstatus](../Docs/Active/STATUS.md), [åpne oppgaver](../Docs/Active/TODO.md) og [beslutninger](../Docs/Active/DECISIONS.md).
- [Historie og design](../Docs/Design/README.md), [tekniske guider](../Docs/Active/Guides/README.md), [undersøkelser](../Docs/Research/README.md) og [leveringsbevis](../Docs/Evidence/README.md).
- [Arbeidsregler](AGENTS.md), [koordinering](OPPGAVER.md) og [append-only logg](log.md).

## Bygg og kjør

Prosjektet er `Signal47/Signal47.uproject`. Bruk de eksisterende skriptene under `Signal47/Scripts/` og én tung jobb om gangen. [Porteringsguiden](../Docs/Active/Guides/PORTERING.md) forklarer modulene, spillrommet og koordinatkonverteringen. Generert innhold, lokale lisensierte ressurser, Binaries, Intermediate og Saved committes ikke. Se AGENTS før bygging eller import.

Den tidligere lange [README-en er bevart](../Docs/Archive/Superseded/Unreal/README.md). Den er historikk, ikke en konkurrerende statuskilde.


## Rediger verdenen i Unreal Editor

Åpne `Signal47/Signal47.uproject` i UE 5.8.4 når ingen spilløkt eller motorjobb kjører. Startkartet `CalicheCounty_Editor` viser områdene i felles veikoordinater. Bruk **Tools → SIGNAL 47 - County Views**.

- Velg **SARO Observatory**, **Antenna Field**, **Gas Station** eller **Highway** for å flytte kameraet. Aktører i **Editor Preview** viser dagslys, antenner og utvalgte modeller. Endringer i disse kopiene følger ikke med til spillet. De fem delte kartlagene låses når oversikten åpnes. La dem være låst. Kameravalgene kontrollerer blant annet at antennene stemmer med kildene. Etter at du har lagret en ny S-03-plassering, åpne **Open County Overview**. Hvis det varsles om avvik for S-03, velg **Align Four S-03 Preview Parts to Saved SARO** i samme meny. Den flytter de fire visningsdelene som én angrebar handling. Kontroller resultatet med **Antenna Field**. Lagre bare `CalicheCounty_Editor` dersom du vil beholde den oppdaterte visningen. Andre avvik må undersøkes separat.
- Stopp Play før du bytter kart. **Edit SARO Source Level** velger byggets utvendige skall. **Edit Caliche Source Level** kontrollerer og velger de fire bensinstasjonsdelene. Bruk **Alt+3** (Unlit) hvis kildekartet mangler lys, og **Alt+4** (Lit) i oversikten. Trykk **F** for å fokusere på valget.
- I **Edit SARO Source Level** lar du det opprinnelige skallet være valgt. **Add or Check S-03 Mount on Selected SARO Owner** legger til festet hvis det mangler. Velg deretter `S03Assembly` i Details. Bare relativ Y fra −4200 til −4190 cm er støttet. Ikke flytt selve skallet.
- Bruk **Check S-03 or Gas Station Before Saving** i kildekartet mens endringene fortsatt er ulagret. I Caliche kontrollerer og velger den alle fire delene. Behold modell og plassering, se materialbegrensningene nedenfor. Ingen av menyvalgene lagrer.
- Lagre bare tilsiktede endringer. Velg **Open Gameplay Map for Play** for å åpne `CalicheCounty_Main` og bruk den grønne Play-knappen der. **Open County Overview** tar deg tilbake etter stopp. Kartbytte fra menyen krever at ingen pakker har ulagrede endringer.

### Små Roswell-aliens i F10-menyen

Under **Roswell aliens** velges 1, 2, 3 eller 6 individer. Ståprøven varer åtte aktive sekunder. **Curious: stalk and hide** gir lytting, lusking, vindus-/hjørnetitting og flukt ved oppdagelse. **Hunt** er en eksplisitt utviklerprøve uten historieskade. Gruppen kan bytte atferd på stedet eller fjernes samlet; egne valg prøver fysisk takvandring. Plasseringen avviser manglende gulv og opptatte steder og viser faktisk antall opprettet. Individene deler modellressurs, men har hver sin riggpose, navigasjon, oppfatningsminne og fotlyd. Den store Pale-jakten er separat.

Den avgrensede utviklerprøven kjøres med `-S47Freeform -UserDir=/tmp/<egen-profil> -S47RoswellAIContract=/absolutt/bildemappe`: et Freeform-utviklerspill i sak 0 som aldri lagres, og prøven setter selv spilleren på sitt punkt i SARO (til 23. november sto Story-kvelden `-S47Case=0 -S47Evening=parking` her). Den bruker de vanlige menyhandlingene og kontrollerer flere kropper, ståtid, pause, lusking/fotkontakt, eksplisitt jakt, tak og nullstilling. Lydprøven lagres i bildemappen. Dette er en isolert test, ikke en hel natt eller menneskelig spillaksept.


### Freeform

**NEW FREEFORM** oppretter en egen sak med lokal recovery eller valgfri død/lasting. Meny og lagringskort viser hvilken modus saken tilhører. Eksisterende saker uten modusfelt åpnes som Story.

Et døgn varer 75 aktive minutter: dag kl.06:00–19:00 tar 30 minutter, natt kl.19:00–06:00 tar 45. Pause og vanlige menyer holder tiden; fysisk PC- og lydbetjening lar verden fortsette.

Arbeidsordren og oppdragene finnes ved hjørne-PC/telex. Høyre PC retter antennene, midt-PC tar opp, venstre PC viser tilstand, og lydutstyret sammenligner original og kontroll. Rutinearbeid registreres digitalt; undersøkelser får merket pakke ved skriveren og originaler i arkivet. Servicebenken står ved den tilgjengelige fasaden til bygget ved SARO-skiltet. Caliches forsyningsluke selger deler og film som hentes, lastes og leveres fysisk. Film fylles på ved benken uten tap av gamle fotografier.

PC-handlingene vises på de faktiske CRT-glassene; ESC går tilbake til rommet. Spolebåndutstyret ved telefonen har fysiske velger-, avspillings- og merkeknapper. Dagskort varierer faktisk innstillingene og bevares ved lasting. REGULAR-pumpen ved bensinstasjonen fyller den parkerte servicebilen i målte kvart-enheter for $1, med hendene fri og bilen nær pumpen.

Utviklerprøven bruker eksplisitt `-S47FreeformTest -UserDir=/tmp/<egen-profil>`. Den starter en isolert utviklersak og skriver `Saved/FreeformTest/result.json` og runtime-bilder. Prøven bruker produksjonscallbacker og navngitte plasserings-/hendelsesfixtures; den er ikke menneskelig input/lytting eller naturlig tre døgn med spillfølelse. Vanlig Freeform startes fra menyen. Se STATUS for faktisk bygget og installert versjon.

OPS har en valgfri **Service work order** med valg mellom SARO-reservedel og en ny forsyningstur. Neste servicehandling følger deg i HUD og notatbok; den kan nedprioriteres uten å miste arbeidet. Den valgte forsyningsruten må ha en ny relé-/donorpakke lastet i bilen og levert ved benken. S-03 må gjennomføre faktisk bevegelsestest før OPS kan signere resultatet.

Med en pakke i hendene: se på ledig gulv og bruk vanlig interaksjon for håndtering, kontrollert nedsetting eller slipp. Se på cargo-racket for å laste; pakken må være sikret før kjøring. En gratis gjenbrukbar servicekasse kan hentes og returneres ved benken. Pose og fysisk tilstand følger lagringen.

Den målrettede `-S47FreeformInWorldTest -UserDir=/tmp/<egen-profil>` prøver fysisk CRT-visning, klokke, dagskort, målt bensinbetaling, pause/Flow og fysisk lydsammenligning. Den bruker eksplisitte plasseringer; menneskelig spillfølelse og naturlig kjøretur erstattes ikke av prøven.
