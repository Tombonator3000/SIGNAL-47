# Bruddrunde, kritiker 1 (UFO-møter, vesen og skrekk)

3. desember 2026. Lest mot `samlet-vakt-utkast.md` og koden på `b54604434` i hovedkopien, bare lesing. Hvert brudd sier hva som går galt, hvilken spiller som merker det, og en konkret endring i vakta. De ni bruddene er rangert etter hvor mye de skader natt 10.

## 1. Skyggemannen i lyktkanten natt 10 strider mot vedtak

- **Hva som går galt:** vakta har «Skyggemannen i lyktkanten» under «Valg under risiko», og under 3 står «Første vesen: natt 10-14 ... Skyggemannen».
  - Skyggemannens kropp ute i fylket finnes bare med `s47.cryptid.FigureShade 1`, som står på 0 til Tom sier ja (`S47Cryptid.cpp:24`, DECISIONS 3. des 00:45 og 08:45).
  - Plaza-scenarioet hans gjelder natt 22-30 (`S47ShadowMan.cpp:11`).
  - Bildet vakta bygger på, `shade_6m_edge.png`, er en fikstur (`DevShadeAt`) på natt 9.
- **Hvem merker det:**
  - Tom, som har sagt «ikke ennå» om kryptid-buen.
  - Spilleren med standardbrytere, som får `figure_near` med Nordic- eller Cosmic-kropp og ikke den svarte skikkelsen vakta beskriver.
- **Endring:** skriv «figure_near (kroppen er frøets: Nordic eller Cosmic; Skyggemannen bare hvis Tom slår på `s47.cryptid.FigureShade`)». Stryk Skyggemannen fra «Første vesen natt 10-14».

## 2. Natta har plass til én høy hendelse, og vakta stabler tre eller fire

- **Hva som går galt:** `s47.hive.LoudSlots` (på, STATUS d241) gir uke 2 én høy hendelse per natt. Det felles budsjettet dekker lysakten, krokakten, ukens fartøy, kryptidens natt og ledger-slagene (`S47LoudSlots.cpp:10`).
  - Vakta legger krokens merker, lyset som holder over spilleren, figure_near og «mørket senkes» på samme natt.
  - I koden blir krokakten droppet når en annen har tatt plassen (`S47HiveAuthor.cpp:635-639`).
- **Hvem merker det:** spilleren som følger kilen ut og finner ingenting fordi lyset alt har tatt natta, eller det motsatte. Vakta er da usann for nesten alle frø.
- **Endring:** si uttrykkelig at natt 10 har ett høyt slag, og at det er lyset som holder (lysakten). Merkene er et stille spor (ingen plass), og figure_near er nattas ene fare (rytmen, ikke LoudSlots). Ukens fartøy legges på en annen natt i uke 2. Det er Hive-forfatterens jobb, og koden gjør det allerede når plassen er tatt.

## 3. Nattryggradens lys på SARO kl. 20:30 er glemt, så natta får to «melde»-slag

- **Hva som går galt:** koden har Drone10 fast på natt 10, med lys over skålene fra 20:30 som venter på spilleren på SARO (`S47SpineBeats.cpp:8`, `S47SpineBeatsPlay.cpp:147-190`). Vakta flytter «lyset som holder» ut på marka og sier ingenting om slaget på SARO.
- **Hvem merker det:**
  - Spilleren som blir på SARO til 21:30 og ser lysene flykte fra skålene. De legger figure_near «der spilleren er» kl. 23.
  - Etterpå holder et nytt lys over spilleren ute.
  - Det blir to forskjellige tegn for samme regel samme natt, og regelen kan ikke leses.
- **Endring:** én av to:
  - (a) Drone10 er natta. Lyset over skålene holder hvitt i 3 s over spilleren på SARO-tunet og går i retning av kilen. Lokkeren og merkene peker samme vei, og figure_near kommer derfra ute.
  - (b) Slå av Drone10 på netter der Hive har en krok (`s47.spine.Weeks24b` med Hive-unntak), og la lyset ute være det eneste.

  Jeg anbefaler (a). Det bruker et vedtatt og integrert slag og gir ærefrykt mot skålene, som er en kjent silhuett.

## 4. Stillheten lærer én regel, og samme natt bryter den

- **Hva som går galt:** vakta sier «Stillheten betyr én ting i uke 2: noe er her». To rader lenger ned står «Mørket senkes (ekte eller løgn)». FloorDipLies er vedtatt fra uke 2 etter 22:00 (DECISIONS 3. des 08:45). Hvis løgnen kommer samme natt som regelen skal læres, lærer spilleren ingenting.
- **Hvem merker det:** spilleren som er ute første gang i uke 2 og ser mørket senke seg uten at noe kommer. Neste gang overser hen tegnet.
- **Endring:** behold Toms vedtak, men skriv i vakta at løgnen ikke kommer natta en Hive-krok er åpen og ikke er sett ennå. Ta «(ekte eller løgn)» ut av natt 10-raden og legg løgnen til en stille natt senere i uke 2. Det er en betingelse i FloorDipLies-planen, ikke et nytt system.

## 5. «Trekker hen seg: ingenting mer i natt» gjør tilbaketrekning trygg

- **Hva som går galt:** TOTAL-PAKKE («Bindinger på tvers») sier at spilleren aldri velger trygt. En fulgt lokker gir noe galt på SARO (LureAway, `S47HiveAuthor.cpp:52`, på). Vakta lover «ingenting mer i natt» til den som trekker seg, og nevner ikke LureAway hjemme. Det strider også mot «SARO er tryggere, ikke trygg».
- **Hvem merker det:** spilleren som lærer at det å snu er gratis, og som slutter å kjenne risiko i valget.
- **Endring:** skriv «Trekker hen seg: ingen figur ute, men SARO har noe galt ved hjemkomst (LureAway: stolen, logon eller lampene)». Under «Kom hjem» står LureAway for begge valg.

## 6. «Han står ved bilen når den starter» og «sirissene stopper når kroken er nær» finnes ikke

- **Hva som går galt:**
  - Ingen kode setter figure_near eller noen figur ved bilen når den starter. Det er et nytt atferdsslag for en figur som etter design «er borte når den blir sett» (`S47Happenings.h:68-69`).
  - Sirissene som stopper, hører i koden til fartøyets passering (`S47UfoClose.h:14-16`), ikke til nærhet til et krokspor.
  - `s47.hive.GroundFx` finnes ikke i koden (null treff). Det som finnes, er `s47.hive.GroundReads` (GROUND-SEEN).
- **Hvem merker det:** utvikleren som bygger etter vakta og må lage nye systemer. Spilleren merker det hvis det er lovet i en spilleprøve.
- **Endring:**
  - «Løpe: han er borte; lyset kommer ned over den som fortsatt er ute etter tredje gang (figure_near som i dag, S47Taken fra natt 8 etter 23:00).»
  - «Stillheten før lyset»: død luft 30-90 s før planlagt akt (`S47HiveAuthor.cpp:577-588`, finnes), ikke siriss-stopp ved merkene.
  - Bytt GroundFx med GroundReads.

## 7. Ward bekrefter «mot Hive-journalen», og arkivvalget «Unexplained» er feil navn

- **Hva som går galt:** Hive skal aldri forklares eller navngis, og merket nevnes aldri av Dale, Ward eller feltrapport (TOTAL-PAKKE 2.3 regel 1). Wards lesning skal være i observasjonsord, uten fasit (`s47.photo.WardReads`, vedtatt 22. nov).
  - En Ward som «bekrefter mot Hive-journalen», gir spilleren fasit og dreper mysteriet som vakta prøver å holde åpent.
  - OUT ON THE LAND har heller ikke et valg som heter «Unexplained». Saken har sine egne tre årsaker (`S47FreeformCases.cpp:309`, «Not accounted for» er den tredje).
- **Hvem merker det:**
  - Spilleren som får svar og slutter å lure.
  - Den som bygger, og må legge et nytt årsaksnavn inn i saken.
- **Endring:**
  - «Ward leser beviset i observasjonsord, uten å si hva det var (WardReads), tre om gangen.»
  - Arkivvalgene er sakens egne. Et funn med Hives merke stryker «Animals and weather» (som `FS47FreeformMinute` allerede gjør), så spilleren velger mellom «People and vehicles» og «Not accounted for».

## 8. «Reyes' notat om samme sted» er nytt innhold på hvert sted

- **Hva som går galt:** dette er et notat per Hive-sted, og stedene trekkes av frøet. Det krever skrevet innhold for mange steder, ikke en kobling. Reyes er bare hint (vedtatt), og rom 6 åpnes etter uke 3.
- **Hvem merker det:** utvikleren. Spilleren merker det når notatet mangler for de fleste steder.
- **Endring:** «Følges peilingen: den fremmede OPS-linja natten etter har stedets peiling, og i uke 4 finnes ett av stedene på Reyes' kortvegg i rom 6 (vedtatt, TOTAL-PAKKE 2.4 O).»

## 9. Ærefrykten er fortsatt bare på papiret i tabellen

- **Hva som går galt:** «Ett lys stiger bak mesaen, holder hvitt» er bra, men ingen prøve sier hvordan det skal se ut fra spillerhøyde. Det eneste bildet av et fartøy er tatt rett opp (`lights_w4_beat.png`). Uten et krav om horisont blir det samme rosa klumpen i senit.
- **Hvem merker det:** spilleren som ikke ser opp i de 3 sekundene.
- **Endring:** legg til en akseptanse: bilde fra spillerhøyde der lyset står under 30 grader over horisonten, foran en kjent silhuett (mesaen eller skålene), uten tekst over. Lyset går først når spilleren har sett mot det i 1 s (hendelser venter på spilleren, vedtatt 26. nov). Det gjenbruker kameraøyeblikket (TOM-1127-21) og DuskOrb.
