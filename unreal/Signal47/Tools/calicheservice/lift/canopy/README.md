# Kalesjen (`canopy`), modelløft J

Kalesjen over forplassen på Caliche Service, 1986: dekke med ribbet himling, frontbånd med rød stripe og to lyskasser, renne og nedløp, to stålsøyler med fotplate og bolter, og åtte armaturer med egne linser. Alt er eget arbeid, bygd fra tall med fast seed (1986). Ingen kilder utenfra.

Status: bygd, målt og lest tilbake fra FBX i Blender 5.2.2 (8. desember 2026, to kjøringer gjennom køen). Ikke importert i Unreal, ikke sett i spillet.

## Kjøring

```sh
PY=~/scratch-bm/night-20261207/lift/cooler_wall/venv/bin/python   # numpy og Pillow
Q=~/.claude/skills/signal47-nattskift/scripts/q.py
OUT=~/scratch-bm/night-20261207/lift/canopy/out
python3 verify_canopy.py                      # geometri og UV uten Blender
$PY canopy_paint.py $OUT                      # teksturene, ca. 50 s, uten Blender
$PY soft_preview.py $OUT $OUT/../soft         # grovt bilde uten Blender (vindingsfeil vises som hull)
python3 $Q blender -b --factory-startup -P build_canopy.py -- $OUT --preview $PWD/preview
python3 make_config.py $OUT                   # Config/Props/caliche_lift/canopy.json med målte tall
python3 $Q blender -b --factory-startup -P check_strip.py -- ~/Assets/signal47-free/own/gas_station/s47_gas_station.blend $OUT/strip_check.json
```

Start aldri Blender utenfor køen, og aldri uten `BLENDER_OK` under en levering. Malingen og geometrikontrollen trenger ikke Blender.

| Fil | Gjør |
|---|---|
| `canopy_spec.py` | Mål, atlasoppsett, plasseringer. Leses av alle de andre. |
| `canopy_paint.py` | Maler de tre tekstursettene med numpy. |
| `canopy_geo.py` | Geometri og UV som rene lister (LOD0 og LOD1). |
| `build_canopy.py` | Blender: mesh, materialer, FBX, måling, tilbakelesing, `.blend`. |
| `preview_canopy.py` | Blender: forhåndsvisninger fra spillerens ståsted. |
| `make_config.py` | Skriver `canopy.json`. |
| `check_strip.py` | Prøver `strip`-boksene mot Toms stasjonskilde (leser bare). |
| `verify_canopy.py`, `soft_preview.py` | Kontroll og grovbilde uten Blender. |
| `import_canopy.py`, `materials.json` | Import i Unreal etter fellesregelen. Ikke kjørt. |

## Hva som er beholdt fra i dag

Lest fra `~/Assets/signal47-free/own/gas_station/src/gas_station.py` linje 367 til 427, `gs_ground.py` og `town.json` (`gasStation`, `gasCanopyTubes`).

- Ytre mål: 8,00 x 18,90 m (bylokalt x -14,25 til -6,25, z 2045,55 til 2064,45), pluss 15 mm beslag på toppen, som i dag.
- Høyder: himlingsplanet på y 8,7558, frontbåndet fra 8,70 til 9,45, beslaget til 9,485.
- Søylene: 0,36 x 0,36 m på x -10,25, z 2049 og 2061. De starter der dagens starter (y 4,497 og 4,689, 2 cm under øyas topp).
- Armaturene: åtte, på x -12,35 og -8,15, z 2048,10, 2052,35, 2057,65 og 2061,90. Huset er 0,34 x 2,44 x 0,10 m og linsen går til 0,15 m under himlingen, som i dag.
- Lysene i `gasCanopyTubes` er ikke rørt. De henger på den komponenten.

## Hva som kommer ut

| Fil | Trekanter LOD0 / LOD1 | Mål (m) | Spor |
|---|---|---|---|
| `SM_CalicheLift_CanopyDeck.fbx` | 3 008 / 1 485 | 8,03 x 18,93 x 4,71 (med nedløpet; selve dekket 0,785 høyt) | `M_CalicheLift_Canopy`, `M_CalicheLift_CanopySignLit` |
| `SM_CalicheLift_CanopyColumn.fbx` | 356 / 100 | 0,60 x 0,60 x 4,30 (søylen 0,36 x 0,36) | `M_CalicheLift_CanopyColumn`; UCX_01 og UCX_02 |
| `SM_CalicheLift_CanopyFixture.fbx` | 256 / 40 | 0,35 x 2,44 x 0,15 | `M_CalicheLift_CanopyFixture` |
| `SM_CalicheLift_CanopyLamp.fbx` | 38 / 22 | 0,29 x 2,35 x 0,044 | `M_TubeLens`, `M_TubeBody` |
| `SM_CalicheLift_CanopyLampHalfDead.fbx` | 38 / 22 | som over | `M_TubeLens`, `M_TubeBody`, `M_TubeDead`, `M_TubeDeadBody` |
| `SM_CalicheLift_CanopyLampFlicker.fbx` | 38 / 22 | som over | `M_TubeFlicker`, `M_TubeFlickerBody` |

LOD1 ligger i egne filer (`<navn>_LOD1.fbx`). Tallene er målt i Blender og er like etter ny innlesing av alle tolv FBX-filene (`out/build_report.json`, `fbx_read_back_all_same`: true). Én armatur med linse er 294 trekanter.

Pivot og akser: Blender X = bylokal +x, Y = bylokal -z, Z = opp. Alle deler står med yaw 0, bortsett fra nordsøylen (180 grader). Plasseringene står i `canopy.json` under `placement`, i bymeter, three-world og stasjonslokalt.

- **Dekket** har pivot midt i kalesjen, i himlingsplanet: bylokalt (-10,25, 8,7558, 2055,0), three-world (7989,75, 8,7558, 2055,0).
- **Søylen** er ett mesh på 4,30 m med pivot midt i fotavtrykket. Øya heller, så de to står på ulik høyde, og toppen går 4 cm (nord) og 23 cm (sør) opp i dekket. Kragen rundt søylen i himlingen ligger i dekkmeshet. UCX: søyle og fot.
- **Armaturen** har pivot i himlingsplanet, midt i huset. Lengden går langs Blender Y (bylokal z), så yaw er 0.
- **Linsene** står med samme transform som armaturen sin.

## Materialspor og lys

| Spor | Hvor | Hvem eier materialet |
|---|---|---|
| `M_CalicheLift_Canopy` | dekket | `materials.json` |
| `M_CalicheLift_CanopySignLit` | de to lyskassenes flate | `materials.json`, lyser (EmissiveFactor x fargekartet) |
| `M_CalicheLift_CanopyColumn` | søylen | `materials.json` |
| `M_CalicheLift_CanopyFixture` | armaturhuset | `materials.json` |
| `M_TubeLens`, `M_TubeBody` | linsen: stripen under hvert rør, og akrylen | spillet (`gas_station_CanopyTubes`) |
| `M_TubeDead`, `M_TubeDeadBody` | linsen med dødt +x-rør | spillet |
| `M_TubeFlicker`, `M_TubeFlickerBody` | linsen som flimrer | spillet |

Rørenes lys er løst som i `tube_fixture`: det som lyser, er egne mesh med bare lysende flater, og sporene har de samme navnene som `gas_station_CanopyTubes` har i dag. Integrasjonen setter `gasCanopyTubes`-komponentens egne materialinstanser på sporene med samme navn. Da styrer `AS47Props::AddLit` og `ApplyLit`, flimmeret (`lit.flicker` = `TubeFlicker`), `emissive_tint` og L-04 (`S47StationExterior`, `glow_tint`) gløden uten ny lyskode. Fordelingen er dagens: fiksturen på x -12,35, z 2048,10 har dødt +x-rør, den på x -8,15, z 2061,90 flimrer.

`gasCanopyTubes`-komponenten må bli stående, for lysene er festet til den og instansene bor der. Skjul bare dens eget mesh når bryteren er 1.

Lyskassene lyser fast etter importen. Skal de følge flomlysplanen og strømbrudd, må integrasjonen lage en MID på sporet og gange `EmissiveFactor` med samme faktor som rørene får. Styrken 3,0 er satt etter Blender-bildene og må justeres i spillet.

L-04 og neonarbeidet: lysene er urørt. `S47StationExterior::FasciaDistanceM` regner med frontbåndet i nordenden som en plate på z -19,3575 (stasjonslokalt), y 4,76 til 5,51. Det nye frontbåndet står på samme plan. Lyskassen i nordenden stikker 15 mm ut og vender mot neonskiltet, 3,5 m unna. `canopy_side_reach_m` 3,0 holder fortsatt det røde lyset unna.

## Tekstursett

| Sett | Størrelse | Tetthet |
|---|---|---|
| `T_CalicheLift_Canopy_*` | 4096 x 4096 | 507 px/m (taket oppå 40 px/m) |
| `T_CalicheLift_CanopyColumn_*` | 2048 x 2048 | 960 px/m under 1,30 m, 480 px/m over |
| `T_CalicheLift_CanopyFixture_*` | 2048 x 512 | 640 px/m |

Hvert sett har `_BC`, `_N` (OpenGL), `_N_DX` (grønn snudd, den `materials.json` bruker), `_R` og `_M`. AO er malt inn i fargekartet.

Dekket er et trimark, slik planen sier. Himlingen på 146 m² får ikke plass med unik UV i 512 px/m (det ville krevd tre 4K-sett). Derfor er åtte himlingsplater malt, og de 46 platene i himlingen deler dem. Frontbåndet er fire malte lengder på 8 m som legges rundt. Hvilken plate som ligger hvor, er bestemt av årsaken (`canopy_spec.pan_plan`), ikke av terning.

## Slitasje med årsak

- **Himlingen:** tebrune vannringer og rust i skjøtene under rennas to utløp (ved søylene) og to skjøtelekkasjer; sot over de to kjørefeltene der motorer går på tomgang; støv og gammelt spindelvev i ribbene og skjøtene; fluesmuss og gulnet lakk langs armaturene; leirklatter og kalkstriper etter svalereir i hver ende (reirene er egen geometri).
- **Frontbåndet:** rust som renner fra skruene under beslaget og fra skjøtelistene, mest på solsiden; støv vasket ned fra beslaget; rust og skitt langs falsen nederst; en bulk i falsen på bånd A der et bobiltak har tatt borti; skittent vann under lyskassenes hjørner og dreneringshull.
- **Lyskassene:** gulnet akryl, en nyere og hvitere plate til høyre (byttet etter en sprekk), døde insekter og støv langs bunnen innvendig, to varmere bånd der rørene sitter.
- **Søylene:** støtfangerskrap i støtfangerhøyde på de to feltsidene, ned til gammel gul lakk, grunning og stål; gummi etter støtfangere; en bulk på hver feltside; hjørnene slitt mellom kne og bryst; rust som kryper opp fra sveisen og blærer lakken; veiskitt på foten; rester av et gammelt oppslag med teip; rust under skiltets skruer; lekkasjestriper og fuglekalk under kragen.
- **Foten:** rusten plate med røde lakkrester, påstøp med riss og rustrenning, rustne muttere.
- **Nedløpet:** hvit maling som sitter igjen øverst og er borte nederst, rust under hver skjøt og hvert klammer, bulker den nederste meteren og et rusthull ved utløpet.
- **Armaturene:** lakken brunet over ballasten, rennevann ned siden, rust langs nedre kant, en skorpe av døde insekter langs linsen, og døde insekter i linsen som egne mørke flater.

## Fjerning av den gamle kalesjen (`strip`)

Tre bokser i `canopy.json`, i three-world meter, med materialfilter. Regelen er den samme som `lift_strip()` i `prepare_backyard.py`: en flate går når alle hjørnene ligger i unionen av boksene som tar materialet.

| Boks | Tar | Materialer |
|---|---|---|
| `deck` | frontbånd, innside, beslag, himling, tak, armaturhus, linserammer, strømrør, insektflekker | `M_Fascia`, `M_PaintWhite`, `M_Galv`, `M_Soffit`, `M_Roof`, `M_Black` |
| `post north` | søyle og fotplate | `M_PaintRed`, `M_PaintWhite`, `M_Galv` |
| `post south` | søyle, fotplate og det gamle nedløpet | `M_PaintRed`, `M_PaintWhite`, `M_Galv` |

`gas_station_CanopyTubes` er et eget objekt og strippes ikke.

Prøvd med `check_strip.py` mot `s47_gas_station.blend` (Toms kilde, 123 005 trekanter): 912 trekanter går (M_Fascia 56, M_PaintWhite 348, M_Galv 200, M_Soffit 2, M_Roof 2, M_Black 280, M_PaintRed 24), ingen flate ligger på tvers av en bokskant, og ingen flate av andre materialer ligger helt inne i en boks. Ikke prøvd mot `SM_CalicheBackyard` etter Codex sin avfasing i `prepare_backyard.py`; boksene har minst 1 cm margin, men se på «straddling»-tallet i første kjøring.

## Det integrasjonen må gjøre

1. Legg `canopy` i `ORDER` i `lift/import_lift.py` og i `LIFT_PARTS` i `prepare_backyard.py` (`('canopy', 'Canopy')`, radene leses som for `tube_fixture`, men feltet heter `materials` og er en liste).
2. Ny bryter `s47.look.GasModels.Canopy` i `S47CalicheLift`. Ved 1: vis dekket, de to søylene (med kollisjon), de åtte husene og de åtte linsene; skjul `gasCanopyTubes` sitt eget mesh, men la komponenten og lysene stå. Ved 0: `SM_CalicheOld_Canopy` og den gamle linsen.
3. Sett `gasCanopyTubes` sine materialinstanser på linsenes spor etter navn, og følg komponentens synlighet.
4. Kalesjen står også i Freeform (`gas_station_Station`). Skal løftet gjelde der, må samme stripe gjøres for det meshet. Dette er ikke gjort og ikke undersøkt.
5. Kontroller grønnkanalen i skrålys etter import, og lyskassens styrke mot neonskiltet.

## Avvik fra briefen

- **UV med overlapp på dekket.** Fellesbriefen ber om UV uten overlapp. Dekket er et trimark (planens ord for kalesjen): himlingsplater og frontbånd gjenbrukes. Søylen og armaturhuset har unik UV.
- **Ingenting er bakt.** Kartene er malt fra tall i hver flates egne meter, og AO er malt inn. Normalkartet er helningen av malte høyder (ganget med 2).
- **Dekket er 3 008 trekanter**, helt nederst i budsjettet på 3 000 til 6 000. Armaturhuset alene er 256, under 300; med linsen 294.
- **LOD1 for søylen er 100 trekanter (28 %)** og for armaturhuset 40 (16 %), under «omtrent halvparten». Dekkets LOD1 er 49 %.
- **Nedløpet er flyttet** fra søylens +x-side til siden mot butikken (-z), 24 cm fra søylens midte som før. På +x-siden dekket det skiltet og skrapene mot kjørefeltet.
- **Foten er høyere og bredere enn dagens plate.** Påstøp 0,60 x 0,60 m nederst og plate 0,52 x 0,52 m med topp 7 cm over pivot (dagens plate: 0,52 m, topp 3,5 cm). Søylen selv er 0,36 m som før.
- **Renna er en dalrenne oppå taket** (over søylelinja), ikke en utvendig takrenne. En utvendig renne ville flyttet ytre mål. Nedenfra ses utløpskassen og nedløpet.
- **Lyskassen finnes ikke i dagens kalesje.** Den er ny, med eget lysende spor. «Spornavnene spillet styrer i dag» er derfor brukt på linsene, ikke på skiltet.
- **Tettheten er 507 px/m på dekket** (4096 px over 8,08 m), ikke 512. Søylen har 960 px/m under 1,30 m, ikke 1024, for å få plass i 2K.
- **Ingen CC0-underlag** er brukt.

## Kontroll

Målt 8. desember 2026:

- Tetthet målt på meshene: himling 506,9 px/m, frontbånd 505,4, tak 40,5, søyle under 1,30 m 960,6 og over 518,6, armaturens sider 640,0.
- UV: alle flater ligger inne i sin malte region (`verify_canopy.py`: 0 utenfor). Overlapp der UV skal være unik: søyleskaftet 1 012 av 2,25 mill. teksler (0,04 %, årsak ikke funnet), armaturhuset 10 954 av 250 683 (de pregede endepanelene ligger over endelokket med samme kart, skjult flate).
- Ingen flater falt bort ved bygging. Ytre mål og høyder er dagens (`verify_canopy.py`).
- `strip`: se over.
- Forhåndsvisninger i `preview/` (Cycles, CPU, 960 x 540, 5 til 16 s per bilde): `forecourt_eye` (spilleren i østre kjørefelt, 1,70 m), `road` (fra veiskulderen), `road_vs_gpt1986.jpg` (ved siden av Codex-referansen), `soffit_up`, `column_base`, `fascia_sign`, og dagslys: `day_threequarter`, `day_column`, `day_soffit`. Nattbildene har linsenes egen glød, ett varmhvitt flatelys under hver armatur og en natriumlampe fra veisiden. Bakken, øya og de to fargede kassene er bare kulisser.

Rettingsrunder: (1) grovbildet uten Blender viste at frontbåndet var vendt feil vei og at nedløpet dekket søyleskiltet; begge rettet før første Blender-kjøring. (2) Etter første Blender-bilder: rustrenningene på frontbåndet gjort tydelige, falsrusten og lekkasjeflakene roet ned, søylens striper under kragen forsterket, eksponeringen i forhåndsvisningen senket 2,5 trinn.

```
QA: canopy  Resultat: SHIP WITH NOTES
Budsjett: dekke 3 008 (3 000 til 6 000), søyle 356 (300 til 600), armatur med linse 294 (300 til 800)
Blockers: ingen
Majors: ikke importert eller sett i spillet; himlingen får bare indirekte lys i spillet (lysene vender ned), så den kan bli mørkere enn i Blender
Minors: lekkasjeflekkene slutter rett i plateskjøtene; de åtte himlingsplatene gjentas (L0 seks ganger); armaturhuset 256 trekanter; LOD1 for søyle og armatur er lave; lyskassens styrke er ikke stilt i spillet
Test på nytt etter: import (mål, spor, grønnkanal i skrålys), stripe mot SM_CalicheBackyard, bilde fra forplass-veien, forplass-hoyt og skilt-naer
```

## Ikke gjort

- Unreal er ikke startet. `import_canopy.py` er skrevet etter `import_counter.py`, men ikke kjørt.
- Ingen kode er endret. Bryteren, innkoblingen og stripen i `prepare_backyard.py` er integrasjonens.
- Freeform-stasjonen (`gas_station_Station`) er ikke vurdert.
