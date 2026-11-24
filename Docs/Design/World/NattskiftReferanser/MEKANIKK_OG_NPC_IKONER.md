# The Night Shift: mekanikker og NPC-ikoner

**Status:** Referanse og designforslag, ikke implementert eller spilltestet.
**Gjelder:** SIGNAL / 47 i Unreal, NPC-lesbarhet og feltundersøkelse.
**Sist kontrollert:** 16. november 2026.

Det mest relevante er å gjøre figurens neste handling lesbar, samtidig som spilleren må tolke det som skjer. Prøv ett kort ikon for samtale ved Mesa Diner. For inntrengeren ved SARO, prøv først kropp og romlig lyd; bruk et valgfritt ikon hvis spillere ikke forstår forskjellen på «undersøker en lyd» og «har sett meg».

## Hva referansene faktisk gjør

| Spill | Mekanikk | Hva SIGNAL / 47 kan bruke |
| --- | --- | --- |
| [The Night Shift, Red Spiral Studios](https://store.steampowered.com/app/2468610/) | Spilleren utfører vanlige arbeidsoppgaver i et varehus, lærer rommene og går dypere inn over flere skift. Utstillingsdukkene flytter seg når de ikke observeres; utvikleren beskriver også variable hendelser og gradvise endringer i kjente rom. [Pressesett](https://www.thenightshiftgame.com/press-kit) | La en tidlig rutine lære spilleren rom og landemerker. På returen har én synlig detalj endret seg. Bruk eventuelt endret plassering på et kort, ufarlig glimt. Den reaktive inntrengeren i SIGNAL / 47 kan bevege seg mens Reyes ser den. |
| [The Night Shift: The Reporter](https://www.thenightshiftgame.com/supporter-pack) | En reporter følger et tips om savnede personer og går inn med kamera for å sikre bevis. Utviklerens side dokumenterer premisset, men gir ikke grunnlag for å anta en bestemt fotomekanikk. | Bruk et tips som gir et etterprøvbart sted eller objekt. Bildet må dokumentere noe konkret og kunne sammenholdes med en annen kilde. |
| [Shift at Midnight, Bun Muen](https://store.steampowered.com/app/3722330/Shift_At_Midnight/) | Butikkarbeid veksler med å observere kunden, lese ID og sjekke den mot et register. Feil vurdering kan få konsekvenser senere på skiftet. Et gameplay-klipp rundt [07:18](https://www.youtube.com/watch?v=UcTlPUR5s4w&t=438s) er sporet til kundebobler om butikkmiljøet; funnet bygger på [klippets indekserte sammendrag](https://videohighlight.com/v/UcTlPUR5s4w), så eksakt symbol og utløser er ubekreftet. | Vis at en person vil snakke eller har registrert noe. La innholdet i samtalen og faktasjekken avgjøre hva Reyes vet. Boblen bør aldri fortelle om vitnet lyver eller om et fenomen er ekte. |
| [The Night Shift, MediaVerse Labs](https://store.steampowered.com/app/5428700/) | Et annet spill med samme tittel. Skrivebordsdeduksjon med saksmapper, forfalskninger, alibier og tidsfrist. | Kryssjekk en påstand mot to uavhengige kilder. La spilleren få tid til å lese obligatoriske bevis. |

Jeg inspiserte bilder tatt hvert tredje sekund fra begge offisielle Steam-trailerene. I Red Spiral-traileren viser ca. 0:00–0:06 dukker i lommelyktlys, uten synlige statusikoner i de undersøkte bildene. I Shift at Midnight viser ca. 0:18–0:21 kunde og database, mens ca. 0:42 viser en egen «Verify»-meny med hode, klær, lemmer og bevegelser. Denne menyen er en sjekkliste ved siden av kunden. Den bekrefter ikke kundeboblene. [Oppdatering 1.15](https://steamdb.info/patchnotes/21678129/) beskriver valgfrie konturer rundt interaktive gjenstander. Det er en egen type hjelp, uavhengig av NPC-ikoner.

## Første prøve: vitne på Mesa Diner

Reyes kjenner den vanlige situasjonen i dineren. Et vitne får øyekontakt, vender seg mot Reyes og spør om han har et øyeblikk. Ved behov vises en kort, fargenøytral snakkeboble med tilgjengelig tekst «Snakk». Den krever fri sikt, kort avstand og en faktisk tilgjengelig samtale, og forsvinner når man ser bort eller begynner å snakke. Stemmen og bevegelsen formidler den samme invitasjonen.

Vitnet beskriver når noe skjedde, eksempelvis «like før telefonen ringte». Reyes kan sammenligne utsagnet med et dokumentert tidspunkt i notatboka. Ikonet betyr at samtalen er mulig; det tildeler ingen bevisverdi. Hvis spilleren avbryter, kan samtalen og sikrede funn tas opp igjen. Ingen jakt legges oppå lesing av det obligatoriske sporet.

## Andre prøve: reaktiv inntrenger

Bruk samme rute og hendelse i to varianter. I grunnvarianten stanser inntrengeren og vender seg mot lydkilden. Ved bekreftet oppdagelse endrer den bevegelse og går etter Reyes. I varianten med ekstra hjelp vises et kort øre når den undersøker en lyd, og eventuelt et øye i det øyeblikket den får øye på Reyes. Ikonene følger faktisk atferd. De skjules ved brutt sikt og brukes ikke til å spore figuren bak en vegg. Unngå permanent måler og la form, animasjon og lyd virke uten farge.

I et eksisterende, egnet område med to sammenhengende ruter: La spilleren lese en kroppsvending fra dekning, velge kjent siderute eller avlede med en kjent lyd, og se om reaksjonen gir nok tid til å handle. Kontroller rute ved blokkert hovedinngang og eventuell hovedtrapp, deretter dører, spillerkollisjon, faktisk sikt og fiendebevegelse i Unreal. Ferdig dokumentasjon av bevis skal overleve avbrudd. Be spillere forklare hva figuren reagerte på og hvorfor de valgte ruten. Dersom lyd og kropp allerede gir samme forståelse, behold ikonet kun som valgfri hjelp.

Se [spillbibelen](../../GAME_BIBLE.md). Prosjektbiblioteket ble søkt etter Unreal, NPC og sniking. Det nærmeste treffet gjaldt Blender-miljødesign for sniking; ingen løsning for NPC-ikoner eller persepsjon ble tatt inn.

## Flere mekanikker fra Shift at Midnight

Bun Muen lar butikkarbeid, kundeundersøkelse og senere konsekvenser dele samme skift. Utvikleren beskriver også at kundemøtene varierer mellom skiftene. [Spillets beskrivelse og gameplaytrailer](https://store.steampowered.com/app/3722330/Shift_At_Midnight/)

| Forslag | Prøve i SIGNAL / 47 |
| --- | --- |
| La en rutine gi noe å sammenligne med | Reyes gjør én normal kontroll ved SAROs servicestolpe. Når samme punkt senere skal sjekkes, står en lokal måler fortsatt stabilt mens feltloggen viser brudd. Spilleren kan sjekke om avviket følger utstyret eller stedet. |
| La et valg få et synlig etterspill | Et vitne ved Sierra Motor Court skal videre. Spør om ståsted nå og få pekepinn med en gang, eller prioriter et annet ærend og rekonstruer ståstedet senere ved hjelp av romnummer og parkert bil. Den senere ruten må gi tilgang til det nødvendige sporet. |
| Skill mistenkelig fra uforklarlig | Bruk samme observasjon i to møter. Lys over motellet kan i ett tilfelle gjenskapes med frontlykter fra innkjøringen. I et annet stemmer vinkelen dårlig fra vitnets ståsted, slik at Reyes får grunn til å sjekke en ny siktlinje. |
| Varier hverdagen på returbesøk | Flytt en kjent bil mellom plausible parkeringsplasser, eller bytt hvilket vitne som er til stede i Freeform. Behold den faktiske hendelsen og uavhengige veier til obligatoriske spor. |

Første prøve er ett vitne, én siktlinje og to måter å rekonstruere observasjonen på ved Sierra Motor Court. La en spiller beskrive hvor lyset kom fra og hva som endret vurderingen. Dette er et designforslag til den eksisterende feltundersøkelsen ved motellet.
