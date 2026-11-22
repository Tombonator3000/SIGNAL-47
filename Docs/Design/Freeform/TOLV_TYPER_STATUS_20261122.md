# Toms tolv typer: status

**Status:** Under arbeid. **Gjelder:** Freeform i Unreal, kildekoden i batch-d177 med grenen `claude/jn-life-20261122`. **Sist kontrollert:** 22. november 2026, mot kildekoden. Ingenting her er prøvd i spillet.

Dette er en kort oversikt over hvor hver av Toms tolv typer finnes i spillet, og hva hver av dem mangler. Navnene og scenariene står i [scenariodokumentet](ALIEN_SCENARIOS_20261121.md). Navnene er interne og vises aldri i spillet.

## Kort sagt

- Alle tolv typene er i spill i minst ett scenario (A–N er bygget).
- Bare tre typer har rigg og klipp i bruk i Freeform: De små, Pale One og Den høye. Sølvmannen og Den som lyser har rigg og klipp som kilde, men de brukes ikke i Freeform. I INVASION beveges de to statiske figurene i kode (`S47AlienAI::FigurePose`) til riggene er importert.
- De fem figurene fra designarkene (J–N) er statiske Tripo-modeller uten rigg. Fra denne grenen har de liv laget i kode (se under).
- Bare tre typer har egen stemme (`S47AlienVoice`): De små, Pale One (også krabben) og Den høye. De andre høres bare gjennom scenarioets egne lyder.

## Tabell

| # | Type | I spill, og hvor | Modell | Bevegelse | Lyd | Mangler |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Roswell Grey / De små | Ja. Gården (Alderete, stedsbesøk, ukesaken), D Skolegården (`school`, ellers `cemetery` eller `h08`), vindusglimt, døra ved SARO, INVASION. | `SK_Tripo_Roswell2` med 8 klipp. | AI (`FS47RoswellBrain`) med klipp. | Egen pust og klikk. | Bedre lusking (ROSWELL-SNEAK, ANIM-01). Observasjonskontrakten (B3). |
| 2 | Pale One | Ja. G Fôrlageret (`feed`). Som Den lave (krabbekroppen) på gården og i C Arroyoen (`land:wash_mine`). | `SK_Tripo_PaleOne` med 6 klipp. Krabben er samme skjelett foldet i kode. | AI med klipp. Krabben har ingen egne klipp. | Egen raspende pust. | Egne klipp for krabbeformen. Kontrakten (B4). |
| 3 | Tall One / Den høye | Ja. Gården fra kl. 03, F Vannkaret (`tank`), veiglimt, sporene `roadtracks_tall`. | `SK_Tripo_TallOne` med 14 klipp. Statisk `SM_Tripo_tall_one` i veiglimtet. | AI med klipp. | Egen brumming og innpust. | Kontrakten (B4). |
| 4 | Crawler | Ja. B Ferista (`road:cattle_guard`), veiglimt, sporene `roadtracks_low`. | `SM_Tripo_crawler`, statisk. | Fast forløp over veien. Ingen rigg. | Ingen egen. Hjerteslaget i bilradioen hører til B. | Rigg og klipp, AI-profil, egen lyd. Kontrakten (B4). |
| 5 | Nordic / Sølvmannen | Ja. E Varden (`cairn`), horisontfigur, `figure_near`, veiglimt, INVASION. | `SM_Tripo_Nordic` er i bruk. Rigget `SK_Tripo_Nordic` med 7 klipp brukes ikke i Freeform. | Statisk. Flytter seg bare usett. | Ingen egen. Mottakerens akkorder. | Riggen og klippene tatt i bruk, eller kodeliv som J–N. Egen lyd. |
| 6 | Cosmic / Den som lyser | Ja. H Lys som teller (`land:playa`), horisontfigur (sjelden), INVASION. | `SM_Tripo_Cosmic` med eget lys og stjerner. Rigget `SK_Tripo_Cosmic` med 6 klipp brukes ikke i Freeform. | Statisk. Blinker vekk når den blir sett lenge på. | Ingen egen. Pip i mottakeren. | Klippene tatt i bruk i Freeform. Egen lyd. |
| 7 | Shadow Man / Skyggemannen | Ja. I Plaza (`cinema`), horisontfigur, `figure_near`, `beam_figure`. | Stand-in `SM_Tripo_shadow_man`, farget nesten svart. Designformen (to GLB-er, ca. 1,9 millioner trekanter) er ikke klargjort. | Statisk. Flytter seg bare usett. | Ingen egen. | Retopologi og import av designformen. Egen lyd. |
| 8 | Pascagoula | Ja. K Pumpa ved karet (`trough`, ellers `tank`; boksen hører hjemme ved `gas`). Natt 33–42, og noen netter i uke 3 med `s47.scen.EarlyJN`. | `glimpse_pascagoula`, statisk (privat Tripo-modell). | Kodeliv (ny): pust, langsom svai, dreining mot spilleren og bilen over et par sekunder, glid i steget med helning, myk steiling. | Summing som en transformator, en glidende lav tone, bjeff som kuttes. | Rigg (gange, klør). Hundenes piping har ingen innspilling (SCEN-PUMP-WHIMPER). |
| 9 | Quarouble | Ja. J Linja som aldri ble lagt (75 m vest for `tank`, ellers `land:flat_north`). Natt 31–40, og noen netter i uke 2. | `glimpse_quarouble`, statisk. Objektet ved siden av er laget av grunnformer. | Kodeliv (ny): pust, svai, et lite drag i blikket over den langsomme hodevendingen. Visirglimtet sveller og skjelver. | Den lagde lave tonen (`lowtone`). | Rigg. Figuren går aldri. Om graden synes i terrenget, er ikke kontrollert. |
| 10 | Kelly–Hopkinsville | Ja. L Beleiringen (`baca`, ellers `h08` eller `shack`). Natt 34–45, og noen netter i uke 4. | `glimpse_kelly`, statisk. To kropper av samme modell. | Kodeliv (ny): pust, rask liten svai, dreining mot øyet ved ruta. Vindusbytte skjer i kutt, slik scenariet vil. | Skraping på taket (grustrinn), banking, Bacas hagle. | Rigg (klatring, fall). Øynene som lyste i beretningen. Bacas hus har ikke noe innvendig, så ly er bilen eller hytta. |
| 11 | Flatwoods | Ja. M Åsen med det røde lyset (`land:far_east`, ellers `saucer_rock` eller `cairn`). Natt 35–45, og noen netter i uke 2. | `glimpse_flatwoods`, statisk. Svever fra modellen. | Kretser og svever fra før (22 cm). Kodeliv (ny): egen langsom vipp på 3–6 cm, pust, svai, liten helning inn i runden. Det røde ansiktet sveller med pusten. | Lav tone og pulsen i lyset. | Egen lyd for figuren. Rigg for kragen. |
| 12 | Petare | Ja. N Veien for lastebilene (`road:pullout_south`, `land:far_south`, `land:wash_east`). Natt 36–46, og noen netter i uke 4. | `glimpse_petare`, statisk. Tre kropper. | Flyttes langs bakken uten gange. Kodeliv (ny): glid inn i og ut av løpet med helning, rask dreining, pust. Øyeskinnet blinker. | CB-knitring, motoren som stopper, en lagd pust. | Rigg og løpeklipp (den glir nå uten bein). Egen lyd. |

## Kodelivet for J–N

Gjelder bare de fem statiske Tripo-figurene i scenario J–N (`S47FigureLife`). Det følger animasjonsregelen: mekanisk bevegelse lages i kode, og gange kommer først med ekte bevegelse og retargeting senere.

- **Pust:** kroppen vokser og krymper 0,5–1,5 % (hver figur sin egen), med 3–5 sekunder mellom hver gang. Ingen to figurer puster i takt.
- **Svai og dreining:** en langsom svai om føttene på under én grad. Figuren snur seg mot det scenarioet sier den ser på (spilleren, bilen, øyet ved ruta), men aldri raskere enn sin egen fart. Ett steg dekker aldri mer enn et halvt sekund, slik lærdommen fra d173 sier.
- **Sveving:** bare Flatwoods, 3–6 cm opp og ned over den svevingen scenariet allerede har.
- **Glid:** når en figur flytter seg mellom to punkter, starter og stopper den mykt og lener seg litt framover. Et hopp lenger enn grensen for typen er et kutt og tegnes der med en gang.
- **Lys:** visirglimtet (J) sveller og skjelver, det røde ansiktet (M) sveller med pusten, og øyeskinnet (N) blinker slik prikkene i `S47EyeGlint` gjør.
- **Kostnad:** regnes ut høyst 30 ganger i sekundet per figur, og bare når figuren vises og spilleren er nærmere enn 120 m. En figur som står stille, stilles ikke på nytt mellom stegene.
- **Bryter:** `s47.scen.Life` (standard 1). Med 0 er figurene akkurat som før. Ingenting lagres, så gamle lagringer lastes som før.
