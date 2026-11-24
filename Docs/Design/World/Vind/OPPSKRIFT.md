# Vind som spilleren kan se, høre og undersøke

**Status** · Referanse. Kildegjennomgang og forslag til prøve.

**Gjelder** · Blender og Unreal Engine 5.8 i SIGNAL / 47.

**Sist kontrollert** · 19. november 2026 mot `efaa8de9d`.

Stoff, busker, støv og lyd skal gi spilleren en sammenhengende opplevelse av været. En løs kant reagerer raskt, en busk bøyer seg på sin egen måte, og en tung pendel bygger opp bevegelsen gradvis. Bruk dette til å gjøre rolig vær troverdig. Når en pumpe eller huske beveger seg på en stille natt, blir bruddet tydeligere.

## Det Zach viser i Blender

Transkripsjonen av CG Boost-videoen beskriver en visuell stoffeffekt med **Displace**, en gråtone-**Clouds**-tekstur og et animert **Empty** som objektkoordinat for teksturen. Når Empty flytter seg, vandrer mønsteret over meshens flate. Strength og Midlevel begrenser forskyvningen. En malt **Vertex Group** styrer hvor mye hvert punkt beveger seg. Festet kan ligge stille mens løse kanter får mer bevegelse. Videoens `#frame`-driver er et verktøy for forhåndsvisning i Blender. [Zachs video](https://www.youtube.com/shorts/pU3OBHKPu8w) · [Blender Displace](https://docs.blender.org/manual/en/4.3/modeling/modifiers/deform/displace.html)

**Overføring til Unreal.** Bruk en oppdelt stoffmesh med nok vertices til de foldene spilleren skal se. Behold grunnformen og marker festet med vekt 0, med jevn overgang mot 1 på den frie kanten. Eksporter masken i en ledig vertexkanal eller som tekstur på egnede UV-er. Implementer forskyvningen med **World Position Offset** og en lokal materialinstans. En lavfrekvent bølge kan vise draget langs stoffet. En svakere, raskere bølge kan gi liv til kanten. Bruk samme verdensretning som vegetasjonen, projisert til stoffets relevante akser. Match hvor bevegelsen øker i vindkastet og når den roer seg igjen. Kontrollér festepunkt, bakside, gjennomskjæring, skygge, bounds og bevegelse ved LOD-bytte. [Epics WPO-funksjoner](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-position-offset-material-functions-in-unreal-engine)

## Hva SIGNAL / 47 allerede har

| I spillet | Hva vi kan lære |
| --- | --- |
| `S47Wind::WindAt` lager grunnvind med tidsvariasjon og retning. `Storm` øker amplituden og vender retningen mot live-været. `S47WorldLife` setter `WindTime` og `WindAmp` på materialkolleksjonen og sender retningen til florapatchene. | Bruk samme signal til stoff. `Strength` er en visuell forskyvningsskala, med meter som utgangspunkt for plantetuppen. Værvarselets mph er en egen størrelse. Innendørs le bør dempe en lokal respons. [Vindmodell](../../../../unreal/Signal47/Source/Signal47/Private/S47Wind.cpp) · [WorldLife](../../../../unreal/Signal47/Source/Signal47/Private/S47WorldLife.cpp) · [Været](../../../../unreal/Signal47/Source/Signal47/Private/S47Weather.cpp) |
| Trafikksignalet i Caliche svinger om opphenget. Mesh, lys og glødpunkt følger samme transform. | For tunge ting i stivt oppheng passer avgrenset pendelbevegelse. Hold lyd, lys og festepunkt på riktig sted når objektet beveger seg. [Trafikksignalet](../../../../unreal/Signal47/Source/Signal47/Private/S47TownSignal.cpp) |
| Nedslagsstedets røyk får vindvektor med lavere hastighet og hastighetsgrense. Utendørs ambience dempes for rom og bil. | Effektene kan dele retning og et vindkast uten å få identisk amplitude. Prøv først hvordan dagens romlyd reagerer ved døråpningen. Kildegrunnlaget viser romdemping. Samvariasjon med samme vindkast må måles i spillet. [Røyken](../../../../unreal/Signal47/Source/Signal47/Private/S47ImpactSite.cpp) · [Lyddriveren](../../../../unreal/Signal47/Source/Signal47/Private/S47AudioWeb.cpp) |
| Takprøven lagrer styrke og retning ved klargjøring. Den bruker vindreferansen for å avgjøre når lytting teller, og lar et synlig bånd reagere på vinden. Vindmøllebanking og huskeknirk er eksempler på hendelser knyttet til stille vær. | En spiller skal kunne stole på signalet som brukes til etterforskning. Juster stoffets lokale uttrykk før en felles endring i vindstyrke. Sjekk at stille vær fremdeles oppleves stille rundt hendelser som avhenger av det. [Takprøven](../../../../unreal/Signal47/Source/Signal47/Private/S47CaseFieldTests.cpp) · [Stedshendelsene](../../../../unreal/Signal47/Source/Signal47/Private/S47NightPlaces.cpp) |

Vindens visuelle fase kommer i dag fra forløpt sanntid i `S47WorldLife`. Samme spillklokkeslett kan gi ulik fase. Start A/B-opptak med samme vær og spillerposisjon. Hvis en eksakt sammenligning kreves, bruk en kontrollert fase i en editorprøve og sammenlign deretter en vanlig spillerute.

## Prøvefelt ved SARO East Wing

1. **Ta opp dagens rute** fra tunet, langs vegetasjonen, til serviceåpningen og inn i garasjen. Bruk rolig vær og en eksisterende vindfull værtilstand. Sjekk hvor retningen allerede leses i buskene og i eventuell støvbevegelse.
2. **Velg ett stykke stoff**, eksempelvis en fastbundet presenning ved utvendig utstyr dersom plass og referanse støtter det. Hold passasjen fri. Prøv to bevegelser i samme utsnitt. A er svak visuell deformasjon med fast feste og rolig kant. B er samme variant med tydeligere vindkast på fri kant. Vekten ved festet skal være uendret.
3. **Sjekk at signalene stemmer.** Se stoffet fra siden, i spillerlykta og fra returen. Se buskene reagere på samme kast, med lokal faseforskyvning og forskjellig vekt. Lytt inne og ute med dør åpen og lukket. Prøv en skjermet side av bygget før eventuell bred utrulling. Bevegelse som bare er dekorativ kan dempes lokalt.
4. **Sjekk Low og styrken i rolig vær.** Kontroller at utskjæringen og skyggen holder seg gjennom avstanden og at spisse folder ikke flimrer. Mål GPU hvis effekten utvides til mange objekter. WPO er egnet for enkel dekorativ bevegelse. Hvis et viktig stoffobjekt skal berøres eller foldes rundt geometri, prøv **Chaos Cloth** på det konkrete objektet og sammenlign. [Chaos Cloth i UE 5.8](https://dev.epicgames.com/community/learning/tutorials/Wb2V/unreal-engine-chaos-cloth-updates-5-8)
5. **Ta med ett spillbevis der det er relevant.** Vis vindbånd og lyttevilkår dersom oppgaven berører takprøven, eller en stille natt før og under vindmøllehendelsen dersom den berører Baca. Merk hva som er sett fra spillerkamera og hva som bare er lest ut av koden.

Prosjektbibliotekets Ultra Dynamic Weather-kort ble lest som sammenligning for ett delt signal til vindkast, partikler, stoff og lyd. Kortet beskriver en annen produktintegrasjon. Prøven bruker spillets eksisterende vind- og værløype. [Bibliotekets vindreferanse](https://github.com/kevinpbuckley/unreal-engine-skills/blob/bbddc3c3b0ac7156d98d187f24495a68fb8f17f3/skills/ultra-dynamic-weather/ue-udw-particles-lightning-wind-sounds/SKILL.md) · [Videre realismeprøver](../Byggemal/REALISME_OPPFOLGING.md)
