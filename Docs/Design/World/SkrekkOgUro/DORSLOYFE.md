# Dørsløyfen på SARO

**Status** · Under arbeid. Forslag til første spillbare prøve.

**Gjelder** · Unreal, dørsløyfen i Freeform. Første prøve på SARO.

**Sist kontrollert** · 15. november 2026.

## Hvorfor dagens overgang føles som et hopp

Ved bruk av en lukket sløyfedør spiller `FS47DoorLoop::Use` klinkelyden og tar over interaksjonen før dørbladet går opp. Deretter kommer en kort mørkning og `Cut` plasserer spilleren på et beregnet ankomstpunkt, med egen retning. Det finnes også en sjekk for spilleren som går over terskelen når døra allerede er åpen. Denne går via samme kutt. Tak- og gulvfasene bruker egne bevegelser etter omplassering. [Dørsløyfen i Unreal-koden](../../../../unreal/Signal47/Source/Signal47/Private/S47DoorLoop.cpp)

## Første gjennomgang

1. Reyes bruker den kjente ytterdøra på SARO. Håndtaket går ned og dørbladet åpner som vanlig. I sprekken ser Reyes allerede **inn i SARO fra østdøra**. Velg ett fast, kjent landemerke som faktisk kan sees fra den vinkelen i bygget.
2. Reyes kan stoppe, gå sidelengs eller bøye seg. Perspektivet på den andre siden endres som i en ekte døråpning. Dørbladet og karmen skjuler deler av synet. Spilleren kan trekke seg tilbake, og sløyfen har fortsatt registrert null gjennomganger.
3. Ved kryssing av terskelen fortsetter Reyes ut av østdøra og inn i rommet som lå foran dem. Blikk, høyde, bevegelse og sideforskyvning fortsetter over terskelen. Ingen mørkning i denne prøven. Stemningen kan endres etter passeringen. Lyden fra et kjent objekt ved østdøra kan høres svakt gjennom åpningen før Reyes går inn.
4. La spilleren bekrefte fenomenet med én til passering. På neste runde kan ett gjenkjennelig trekk endre seg, for eksempel at lyset fra kontrollrommet er borte. En fungerende utgang vises ved at man igjen kan se den ekte utsiden og høre romlyden derfra. Døra åpner og spilleren går ut selv.

Den første prøven isolerer én visuell overgang mellom de eksisterende dørpunktene `exitDoor` og `doorEast`. Bekreft faktisk åpningsbredde, gulvhøyde, landemerker og hvilke sider av hver dør som danner et sammenhengende løp. Tak- og gulvfasene er egne surrealistiske valg som kan vurderes etterpå. Begge retninger må kunne håndteres ved en åpen forbindelse. Bruk tidlig prøve uten jakt for å se om spilleren forstår sløyfen på egen hånd. I jaktvarianten må varslet om farlig dør og en kjent vei ut kunne leses før spilleren tar valget.

## Slik kan Unreal vise den andre siden

- Bruk én `USceneCaptureComponent2D` med render target. Sett fangstkameraet i forhold til den andre døras terskel ut fra spillerkameraets relative posisjon og orientering ved den første døra. Bruk samme projeksjon for riktig perspektiv. Vis resultatet projisert innenfor den fysiske åpningen, med dørblad og karm foran.
- Klipp vekk geometri på feil side av ankomstplanet med en clip plane. Epic krever støtte for globalt klippeplan i prosjektinnstillingene. Denne er ikke satt eksplisitt i prosjektets `DefaultEngine.ini`. Prøv funksjonen tidlig på Linux/Vulkan. [Epic om SceneCaptureComponent2D](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/SceneCaptureComponent2D?application_version=5.8)
- Bruk samme dørtransform for bildet og den faktiske passeringen. Bruk spillerens eksisterende terskelsjekk som grunnlag, med en liten toleranse mot dobbeltutløsning og en gåbar, kollisjonsfri ankomst. `Run.Press()` skal telle kryssing. En dør som blir åpnet og lukket, eller en spiller som rygger fra karmen, skal ikke bruke en runde. Flytt spilleren med terskelpasseringen, og hold overgangen mellom syn og kollisjon samordnet.
- Kjør fangst mens åpningen faktisk er synlig. Start med ett synlig par og en komposisjon der den andre portalflaten ligger utenfor synslinjen, så prøven slipper rekursive portalvisninger. Bruk samme lys og eksponering som spillerens bilde trenger. Speilene i pickupen er lokal referanse for å opprette, oppdatere og rydde en slik fangst. Perspektivet i døråpningen må beregnes ut fra de to dørene. [Prosjektets speilfangst](../../../../unreal/Signal47/Source/Signal47/Private/S47Mirrors.cpp)

Prosjektbiblioteket ga Portal64 som konseptuell referanse til portalmekanikk. Den profilerte N64-versjonen er uverifisert og bruker en annen renderer. Den tekniske skissen bygger på Unreal-API-et og prosjektets egen speilkode.

## Spillprøve

Bruk utviklermenyens eksisterende dørsløyfeinngang ved SARO. Se åpningen på skrå, stå helt inntil terskelen, åpne og lukk uten å passere, gå gjennom, og rygg tilbake over grensen. Prøv også å gå diagonalt og titte fra begge høyder. Kjenn igjen samme landemerke før og etter passering, og se etter hopp i posisjon, lys, lyd eller tempo. Kontroller kjøring på Low og vanlig grafikk med åpningen i bildet, og at synsfangsten stopper når døra lukkes eller sløyfen avvikles. Prøv normal utgang, avbrudd og gjenopptakelse. Når en jaktvariant eventuelt prøves, test blokkert hovedinngang og hovedtrapp der det er relevant, og sjekk alternative ruter med faktisk kollisjon, dører og sikt.

Den første menneskelige prøven kan besvare to ting. Kjenner spilleren igjen hvor de er på den andre siden før de går gjennom? Forsøker de å forstå hvilken åpning som fører ut, eller begynner de bare å trykke på neste dør?
