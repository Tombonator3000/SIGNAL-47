# Bilheisen i verkstedet (car_lift)

Bølge 5 (BRIEF-MODEL-3, 8. desember 2026). En overflatemontert tostolpers hydraulisk bilheis slik de så ut midt på 1980-tallet: to stolper med vogn, fire like svingarmer med uttrekk og pute, overligger med slange og utjevningsvaiere, kraftenhet med motor, tank og senkespak på den ene stolpen. Oppdiktet merke: **VANTREL HOIST CO., TULSA, OKLA.**, modell TWIN-POST 7 (TP-7), 7000 lbs.

Heisen erstatter de blå og svarte boksene fra `gs_interior.py:343..357` og står på samme sted. Den er ikke importert og ikke koblet inn. Alt integrasjonen trenger står også i `Config/Props/caliche_lift/car_lift.json` (skrevet av `make_config.py`).

## Filer

| Hva | Hvor |
|---|---|
| Geometri- og UV-verktøy (ren Python) | `lift_geo.py` |
| Selve heisen, mål og stillinger | `lift_spec.py` |
| Maling av kartene (numpy og Pillow, utenfor Blender) | `lift_paint.py` |
| Blender: nett, AO, FBX, kontroll, forhåndsvisning | `build_car_lift.py` |
| Kontrakten | `make_config.py` → `Config/Props/caliche_lift/car_lift.json`, `materials.json` |
| Import (ikke kjørt) | `import_car_lift.py` |
| Hele løpet gjennom køen | `run_all.sh [--noao] [--views=front,armer]` |
| FBX, kart, `.blend`, rapporter | `~/scratch-bm/night-20261207/lift/car_lift/out/` |
| Forhåndsvisninger | `preview/*.png` |

Ett Blender-kall bygger alt (cirka 105 s): `./run_all.sh`.

## Nett og trekanter (målt i Blender)

| Nett `SM_CalicheLift_CarLift…` | Antall i scenen | LOD0 | LOD1 | Pivot | Beveger seg |
|---|---|---|---|---|---|
| `Column` | 2 | 994 | 422 | gulvet, midt i stolpen | nei |
| `Carriage` | 2 | 1 020 | 378 | som stolpen | opp 0 til 1,80 m |
| `Ram` | 2 | 196 | 128 | som stolpen | opp halve vognveien |
| `Arm` | 4 | 410 | 126 | armboltens akse, +X langs armen | dreies om Z |
| `ArmExt` | 4 | 272 | 130 | samme som armen | skyves 0 til 0,55 m langs armen |
| `Overhead` | 1 | 594 | 160 | heisens origo | nei |
| `PowerUnit` | 1 | 3 892 | 849 | heisens origo | nei |
| `Lever` | 1 | 148 | (ingen) | hengselet | dreies om lokal Y |

Hele heisen i scenen: **11 782 trekanter i LOD0** (budsjett 20 000) og **4 037 i LOD1** (34 prosent). LOD1 er bygget på nytt fra de samme tallene uten faser, med halvt antall sider og uten småbolter, så UV og kart er de samme. UCX-boks ligger i FBX for `Column`, `Overhead` og `PowerUnit`.

Ett materiale, `M_CalicheLift_CarLift`, på alle nett. Ett 4K-sett: `T_CalicheLift_CarLift_BC`, `_N` (OpenGL), `_N_DX` (DirectX, den `materials.json` peker på), `_R`, `_M`, pluss `_AO` til kontroll (AO er ganget inn i BC). Tetthet: se `textures.px_per_m` i JSON (cirka 1 040 px/m på stolpene, 1,2 ganger det på armene, 3 ganger på merkeplatene, 0,62 på overliggeren 3,7 m oppe, 0,3 til 0,5 inne i kanalene). Ingen UV-overlapp i noe nett eller mellom nett (kontrollert ved 2048 px), ingen UV utenfor 0 til 1.

## Koordinater

* **Heisens origo:** gulvet midt mellom stolpene. Tre-verden (X, høyde, Z) = **(7977.4, 6.158, 2083.0)**; byens x -22.6, z 2083.0. Gulvet 6.158 er `Bay` i `S47MidnightBackrooms.cpp:23`.
* **Lift-koordinater** (brukt under): x = tre X - 7977.4, y = 2083.0 - tre Z, z = høyde over gulvet.
* **Akser i nettene:** Blender X = byens x, Y = -byens z, Z = opp. Etter `import_recipe.import_mesh` er UE lokal X = tre X, Y = tre Z, Z = opp, uten rotasjon (som pumpeøya).

| Del | Tre-verden (X, høyde, Z) | UE-yaw |
|---|---|---|
| Stolpe A, vogn A, stempel A (nord, med kraftenheten) | 7977.4, 6.158, 2080.95 | 0 |
| Stolpe B, vogn B, stempel B (sør) | 7977.4, 6.158, 2085.05 | 180 |
| Armbolt AE (A, mot øst) | 7977.59, 6.158, 2081.275 | se stilling |
| Armbolt AW | 7977.21, 6.158, 2081.275 | |
| Armbolt BW | 7977.21, 6.158, 2084.725 | |
| Armbolt BE | 7977.59, 6.158, 2084.725 | |
| Overligger og kraftenhet | 7977.4, 6.158, 2083.0 | 0 |
| Senkespakens hengsel | 7977.778, 7.373, 2080.99 | 0 |

Stolpe B er samme nett som A, dreid 180 grader. Derfor sitter merkeplata mot øst på A og mot vest på B, og varselmerket omvendt: fra hver side ser man én plate og ett varselmerke.

## Bevegelse

* **Vogn:** høyde = gulv + `raise`, `raise` fra 0 til 1,80 m. Armene og innerarmene følger med i høyden.
* **Stempel (`Ram`):** høyde = gulv + `raise` × 0,5 (kjede over hjul). Stang og kjede er lange nok til å stå skjult i sylinderrøret og i vogna i begge ytterstillinger. Lar koden den stå stille, er det bare en tommere kanal over vogna som røper det.
* **Arm:** plasseres i bolten og dreies om Z. `ArmExt` får samme transform pluss `ext` (0 til 0,55 m) langs armens retning. Putesenter = bolt + (0,95 + `ext`) langs armen.
* **Spak:** dreies om lokal Y, omtrent 18 grader ned for senking. Fortegnet er ikke prøvd i motoren.
* **Sperrehakene:** hullene i stolpens leppe står hver 10. cm; ett klikk per 10 cm på vei opp passer til bildet.

Stillingene `home` (tom heis, armene trukket inn og svingt 20 grader inn fra kjøreretningen) og `car_el_alamo_78` står i JSON med yaw, `ext` og putesenter i tre-verden for hver arm. UE-yaw forutsetter aksene over; blir en arm speilvendt, kontroller mot `pad_centre_three_world_xz`.

## Mål (meter)

| Mål | Verdi |
|---|---|
| Stolpens tverrsnitt | 0,34 (X) × 0,36 (Z) |
| Stolpehøyde, total høyde med overligger | 3,70 og 3,872 (himlingen er 4,142) |
| Fotplate | 0,60 × 0,60 × 0,019, seks ankerbolter |
| Senteravstand mellom stolpene | 4,10 (som i dag) |
| **Fri bredde mellom stolpene** | **3,74** mellom stolpeflatene, 3,628 mellom vognplatene, 3,30 mellom ørene som bærer armene |
| Fri høyde under overliggeren, under stoppbøylen | 3,712 og 3,501 |
| **Putenes rekkevidde fra armbolten** | **0,95 til 1,50** |
| Puteradius | 0,062 |
| **Putetopp over gulvet** | **0,140 nede, 1,940 helt oppe** (0,140 + `raise`) |
| Armbolt fra stolpens midte | 0,19 langs X, 0,325 inn mot bilen |

Stolpene står 4,10 m fra hverandre fordi dagens heis gjør det. En ekte heis fra tida har omtrent 2,8 til 3,0 m mellom stolpene. Armene er derfor lengre enn på en ekte (1,50 mot cirka 1,20 m helt ute).

## Bil på heisen

* Sett bilen (`el_alamo_78`, 512,6 × 190,9 × 138,2 cm) med midten i heisens origo (tre X 7977.4, Z 2083.0) og lengdeaksen langs tre X.
* Hjulenes underkant = gulv + `raise` + 0,140 - c. c er høyden fra hjulenes underkant til ramma eller terskelen der putene tar. Jeg har antatt 0,17 m og løftepunkter 1,10 m foran og bak midten og 0,68 m ut fra midtlinja; **begge må måles på nettet**. Regelen for andre punkter (a langs, b på tvers): rekkevidde = hypot(a - 0,19, 1,725 - b), må ligge mellom 0,95 og 1,50; `ext` = rekkevidde - 0,95.
* **Anbefalt `raise` er 1,80, ikke 1,60** som ROM.md sier. Ved 1,80 ligger bilens bunn 1,94 m over gulvet og spilleren går under. Ved 1,60 ligger bunnen på 1,74 m og hodet går gjennom; da trengs en gangblokk under bilen.
* Ved 1,80 er taket på cirka 3,15 m, 0,35 m under stoppbøylen. På hver side er det 0,86 m mellom bilen og vognplatene.
* Bilens fotavtrykk: tre X 7974.84 til 7979.96, Z 2082.05 til 2083.95. Linja mellom dør 6 og porten går utenfor stolpene som før.

## Kollisjon og gange

* De to rektanglene i `town.json` (`gasStation.blocks`: `[-6.144,-5.744,15.823,16.263]` og `[-6.144,-5.744,19.923,20.363]`) dekker fortsatt stolpene og skal stå.
* Vogna og ørene stikker 0,17 m lenger inn mot bilen enn rektangelet. Armene har ingen blokk (som i dag) og ligger 4,5 til 12 cm over gulvet.
* Kraftenheten stikker 0,23 m ut på østsiden av stolpe A, 0,80 til 1,58 m over gulvet (dagens kloss gjorde det samme uten blokk). Valgfritt rektangel: `[-5.774,-5.534,15.893,16.193]`.

## Det som må fjernes fra stasjonsnettet (`strip`)

Tre bokser i tre-verden, bare i Night Shift bak `s47.look.GasModels.CarLift`. SARO og Dead Air beholder den gamle heisen.

| Boks | X | Høyde | Z | Materialer |
|---|---|---|---|---|
| Nordre stolpe, armer, puter, skinne, kraftenhet, slange | 7976.26..7978.54 | 6.138..9.863 | 2080.58..2082.04 | `M_PaintBlueLift`, `M_SteelDark`, `M_Rubber` |
| Søndre stolpe, armer, puter, skinne | 7976.26..7978.54 | 6.138..9.863 | 2083.96..2085.42 | de samme |
| Overliggeren | 7977.26..7977.54 | 9.853..10.048 | 2080.93..2085.07 | `M_PaintBlueLift` |

Boksene er regnet fra kilden og ikke kjørt. Sluket (`M_SteelDark`, tre X 7978.5, Z 2083.0), liggebrettet og oljeflekkene ligger utenfor. Kontroller `strip.log`.

## Hva som er modellert

* **Stolpen:** C-profil i 8 mm plate med avfasede hjørner, åpen mot bilen, fotplate med seks rustne ankerbolter og seks knekter, toppplate, sylinderrør inne i kanalen, hylle med to høydeadaptere, sperrehull i leppa, merkeplate i aluminium med nagler, varselmerke, lite merke ved sperrehullene, merkenavnet loddrett i hvit sjablong.
* **Vogna:** glidekropp med nylonklosser, frontplate med ribber og toppbjelke, fire avrundede ører med armbolter og knekter, armlås med ring, sperrehakehus med utløserstang og rød kule.
* **Armen:** ledd, firkantrør med krage ved munningen, forsterkningsplate, knekter, stoppbolt og låseskrue med T-håndtak. Innerarmen er oljet stål med blanke skrapespor og rund pute med vaffelmønstret gummi og blankslitt stålkant.
* **Overliggeren:** kanal åpen ned med hydraulikkslange og to utjevningsvaiere inni, skjøteplate med bolter, endeplater, gul og svart stoppbøyle på to hengere, bryterboks og rør.
* **Kraftenheten:** brakett, motor med ti kjøleribber og viftedeksel, kondensator, koblingsboks med grønn knapp og motorskilt, manifold i støpt aluminium, svart tank med spennbånd, påfyllingslokk og merkelapp, slange ned til sylinderen og opp til overliggeren med presshylser, strømrør med klammer.
* **Slitasje etter årsak:** avskalling til grunning og stål langs kanter, mest på armer, ører og krage; dørslag i hoftehøyde på stolpene; olje og sot nederst og opp fra gulvet; oljete håndavtrykk rundt spak og plate; striper nedover; støv på oversider; olje som har rent fra tankens toppsøm; rust på ankerboltene.

## Forhåndsvisninger (Blender, Cycles, 960 × 540, øyehøyde 1,6 m)

| Fil | Viser |
|---|---|
| `front.png` | hele heisen fra porten, 7 m |
| `trekvart.png` | stolpe A med kraftenhet og armer, cirka 4 m |
| `kraftenhet.png` | kraftenhet, merkeplate, sperrehull, 1,5 m |
| `armer.png` | fot, ører, armer og pute sett ned fra øyehøyde, cirka 2 m |
| `pute.png` | puta og armens munning på nært hold |
| `fot.png` | stolpe B: fotplate, knekter, vogn, armer |
| `loftet.png` | heisen 1,6 m oppe med en kloss i bilens mål på putene |
| `under.png` | stående under bilen: vogn, armer, sperrehull |

Rommet i bildene er en grå kasse med hallens mål og tre lamper; det er ikke spillet.

## Avvik og svakheter

1. **Ikke sett i Unreal.** Grønnkanalen i normalkartet, UCX som kollisjon og yaw-fortegnene må kontrolleres ved import.
2. **Fire like armer, to like stolper.** Samme slitasje gjentas. Det sparer kart, men to armer ved siden av hverandre har samme flekker.
3. **Stolpenes store flater er fortsatt rolige.** Lakken har slitasje ved kanter, i hoftehøyde og nederst, men ingen bulker i geometrien og ingen store sår. På 4 m avstand leses den som blå og litt skitten.
4. **Ingen oljeflekker på gulvet.** Gulvet tilhører stasjonen. Oljen ligger bare på fotplata og nederst på stolpen. En gulvdekal under heisen ville hjulpet.
5. **Kjedet er en flat stripe med malt mønster**, og det sitter inne i stolpen. Ser man rett inn i kanalen på nært hold, er det flatt.
6. **Vaierne og slangen i overliggeren er rette rør.** De ses bare nedenfra, 3,7 m oppe.
7. **Avstanden mellom stolpene er for stor for en ekte heis** (se over). Det er beholdt med vilje.
8. **Bilens løftepunkter og bunnhøyde er antatt**, ikke målt på `el_alamo_78`.
9. **Trekantbudsjettet er ikke brukt opp** (11 782 av 20 000). Det er rom for bulker, ekte sperrehull og rundere hjørner i en senere runde.
10. **Armlåsen er bare en tapp med ring.** Det er ingen tannkrans, og armene låses ikke synlig.
11. **Tekst på merkeplata** er liten (17 × 11 cm). Den er skarp i kartet (cirka 3 100 px/m), men lesbarheten i spillet avhenger av mip og lys.
