# Varene som enkeltenheter (`goods`)

Bølge 2, objekt G. Butikken skal ha ekte beholdning på alle hyller (STOCK-DESIGN.md), og da må hver vare være sitt eget lille mesh som kan instanseres hundrevis av ganger og fjernes én og én. Her er 19 enheter og 11 kartonger som deler ett atlas og ett materiale. Alt er eget arbeid fra tall, fast seed 1986, uten eksterne filer (se [LICENSE.txt](LICENSE.txt) og [KILDER.md](KILDER.md)).

## Filer

| Fil | Gjør |
|---|---|
| `goods_spec.py` | Alle mål, all geometri, UV-lapper, atlaspakking og tellingen av hvor mange som får plass. Ren Python. `python3 goods_spec.py` skriver tallene uten Blender. |
| `goods_art.py` | Tegnemotoren: trykkplater i millimeter, feilregistrering, prislapp, slitasje. Stopper forbudte ord og sifre i all tekst. |
| `paint_goods.py` | Maler de fem kartene rett i UV-rommet med numpy og Pillow (ca. 25 s). Skriver også `texts.json` med hver tekst som står i teksturen. |
| `build_goods.py` | Blender: mesh, LOD1, UCX på kartongene, FBX, `goods.blend` og `metrics.json` (mål, trekanter, UV-overlapp, speilede UV-flater). |
| `preview_goods.py` | Cycles på CPU, 960x540, 30 s per bilde. Fyller én gondolseksjon og én kjølerdør fra rutenettene i JSON. |
| `make_config.py` | Skriver `Config/Props/caliche_lift/goods.json` og `materials.json` fra de samme tallene. |
| `make_readme_table.py` | Skriver tabellene under fra `goods.json`. |
| `import_goods.py` | Unreal-import med `fieldintegration/import_recipe.py`. Ikke kjørt (ingen motor for modellagenten). |
| `run_all.sh` | Hele løypa. Venter på `BLENDER_OK` og går gjennom køen. |

Utmappe (utenfor Git): `~/scratch-bm/night-20261207/lift/goods/out/`. Python med numpy og Pillow: `~/scratch-bm/night-20261207/lift/cooler_wall/venv/bin/python`.

## Enhetene

Mål, trekanter og antall er målt (Blender der `metrics.json` finnes, ellers `goods_spec.py`).

<!-- ENHETER -->
| Mesh (`SM_CalicheLift_Goods_`) | Spillets vare | Seksjon | Merke | Mål b x d x h (cm) | Trekanter LOD0 / LOD1 | I bredden per facing | Rader i dybden: side / gavl | Stabel | Kjølerhylle |
|---|---|---|---|---|---|---|---|---|---|
| `PeanutsTin` | Peanuts ($0.49) | SNACKS | MESA CLUB | 8.6 x 8.6 x 9.2 | 140 / 56 | 1 | 4 / 2 | 1 | ikke ment |
| `SunflowerBag` | Sunflower seeds ($0.59) | SNACKS | HIGH NOON | 10.0 x 3.4 x 14.5 | 72 / 24 | 1 | 10 / 6 | 1 | ikke ment |
| `MintGum` | Mint gum ($0.35) | SNACKS | FROSTLINE | 7.4 x 2.1 x 1.2 | 44 / ingen | 1 | 16 / 10 | 3 | ikke ment |
| `MotorOilCan` | Motor oil ($1.49) | MOTOR | RIMROCK | 10.4 x 10.4 x 14.0 | 140 / 56 | 1 | 3 / 2 | 1 | ikke ment |
| `SparkPlugBox` | Spark plug ($1.29) | MOTOR | ARCFIRE | 3.2 x 3.2 x 9.4 | 44 / ingen | 3 | 11 / 7 | 1 | ikke ment |
| `LampFuseCard` | Lamp fuse ($1.25) | MOTOR | TRU-BLO | 7.0 x 1.0 x 10.0 | 36 / ingen | 1 | 29 / 19 | 1 | ikke ment |
| `HoseTape` | Cooling hose tape ($1.75) | MOTOR | PATCHRITE | 10.0 x 10.0 x 3.8 | 120 / 48 | 1 | 3 / 2 | 2 | ikke ment |
| `BulbBox` | Flashlight bulb ($1.10) | MOTOR | NITEBEAM | 5.0 x 2.6 x 7.0 | 44 / ingen | 2 | 13 / 8 | 1 | ikke ment |
| `OrangeSodaBottle` | Orange soda ($0.65) | COOLER | DUNE | 5.9 x 6.2 x 23.5 | 156 / 56 | 1 | 6 / 3 | 1 | 90 (10 x 9) |
| `OrangeSodaCan` | Orange soda ($0.65) | COOLER | DUNE | 6.6 x 6.6 x 12.2 | 140 / 68 | 1 | 5 / 3 | 1 | 90 (10 x 9) |
| `RoadAtlas` | Road atlas ($3.25) | TRAVEL | TRAILHEAD MAP CO. | 17.0 x 1.2 x 23.0 | 44 / ingen | 1 over 2 facinger | 26 / 16 | 1 | ikke ment |
| `PostcardStack` | Postcards ($0.80) | TRAVEL | SUNBELT VIEWS | 10.5 x 15.1 x 1.3 | 54 / ingen | 1 | 2 / 1 | 1 | ikke ment |
| `WorkGloves` | Work gloves ($4.95) | TRAVEL | TOUGHPALM | 10.5 x 23.5 x 3.2 | 96 / 64 | 1 | 1 / 1 | 2 | ikke ment |
| `ColaCan` | Cola ($0.65) | GROCERY | ARROYO | 6.6 x 6.6 x 12.2 | 140 / 68 | 1 | 5 / 3 | 1 | 90 (10 x 9) |
| `ChileCrackers` | Chile crackers ($0.79) | GROCERY | LOBO | 10.6 x 6.0 x 15.0 | 44 / ingen | 1 | 6 / 4 | 1 | ikke ment |
| `AABatteries` | AA batteries ($2.35) | GROCERY | POWERHAUL | 8.5 x 1.7 x 12.0 | 36 / ingen | 1 | 19 / 12 | 1 | ikke ment |
| `X_ChiliCan` | ingen (ekstra) | EXTRA | RANGE BOSS | 7.7 x 7.7 x 11.0 | 140 / 56 | 1 | 4 / 3 | 1 | ikke ment |
| `X_SoupBox` | ingen (ekstra) | EXTRA | HEARTHSIDE | 10.0 x 4.0 x 16.0 | 44 / ingen | 1 | 9 / 5 | 1 | ikke ment |
| `X_LemonLimeCan` | ingen (ekstra) | EXTRA | LIMELITE | 6.6 x 6.6 x 12.2 | 140 / 68 | 1 | 5 / 3 | 1 | 90 (10 x 9) |
<!-- /ENHETER -->

De tre med `X_` foran er fyllvarer som spillet ikke selger. De er med fordi butikken har 576 facinger og bare 15 varer i katalogen; de skal bare stå i hyller uten seksjon.

Felles for alle:

- **Pivot** nederst i midten av fotavtrykket. **Forsiden** (hovedetiketten) vender mot Blender -Y. Etter import med `import_recipe` blir det Unreal +Y (samme aksebytte som bølge 1). Kontroller ved første import: `ChileCrackers` har LOBO stort på forsiden og strekkode på baksiden.
- **Ett materialspor**, `M_CalicheLift_Goods`, på alle mesh. Bruk én `UInstancedStaticMeshComponent` per mesh.
- **Rutenettet**: en enhet er aldri bredere enn 10,6 cm, så den går i gondolens facing på 11 cm. `RoadAtlas` er 17 cm og tar to facinger. Sparkplugg (3), lyspære (2) står flere i bredden i én facing. Bokser og flasker er høyst 6,6 cm og tar én rute på 7,2 cm i kjøleren.
- **Antall i dybden** er regnet med 3 mm luft mellom rader: sidehylle 0,39 m, bunndekk 0,41 m, gavlhylle 0,25 m, gavlens bunndekk 0,27 m. Alle fire står per enhet under `fit` i `goods.json`, sammen med radavstanden (`pitch_depth`).
- **Høyde**: `too_tall_for_gondola_decks` i JSON lister dekkene der enheten ikke går inn. Det gjelder flaska (23,5 cm, ti dekk) og atlaset (23 cm, fire dekk). Fri høyde per dekk er regnet som avstanden til neste dekk minus 3,5 cm for prisskinna, og står under `grids.gondola.deck_clear_height_m`.
- **LOD1** finnes for de dreide formene, posen og hanskene (omtrent 40 % av trekantene). Eskene og kortene har 36 til 54 trekanter og har ingen LOD1.
- **Variasjon**: alle forekomster av et mesh er like. Gi boksene tilfeldig yaw (etiketten vender sjelden rett frem i en ekte hylle) og eskene et par grader og millimeter, slik forhåndsvisningen gjør.

## Kartongene

<!-- KARTONGER -->
| Mesh (`SM_CalicheLift_Goods_`) | Slag | Seksjon | Trekanter | Mål (m) |
|---|---|---|---|---|
| `Carton_Grocery` | lukket, tapet | GROCERY | 44 | 0.360 x 0.260 x 0.220 |
| `CartonOpen_Grocery` | åpen, malte topper | GROCERY | 68 | 0.419 x 0.319 x 0.220 |
| `Carton_Snacks` | lukket, tapet | SNACKS | 44 | 0.360 x 0.260 x 0.220 |
| `CartonOpen_Snacks` | åpen, malte topper | SNACKS | 68 | 0.419 x 0.319 x 0.220 |
| `Carton_Motor` | lukket, tapet | MOTOR | 44 | 0.360 x 0.260 x 0.220 |
| `CartonOpen_Motor` | åpen, malte topper | MOTOR | 68 | 0.419 x 0.319 x 0.220 |
| `Carton_Cooler` | lukket, tapet | COOLER | 44 | 0.360 x 0.260 x 0.220 |
| `CartonOpen_Cooler` | åpen, malte topper | COOLER | 68 | 0.419 x 0.319 x 0.220 |
| `Carton_Travel` | lukket, tapet | TRAVEL | 44 | 0.360 x 0.260 x 0.220 |
| `CartonOpen_Travel` | åpen, malte topper | TRAVEL | 68 | 0.419 x 0.319 x 0.220 |
| `CartonOpen_Empty` | åpen, tom | alle | 68 | 0.419 x 0.319 x 0.220 |
<!-- /KARTONGER -->

Én lukket og én åpen kartong per seksjon i designet (GROCERY, SNACKS, MOTOR, COOLER, TRAVEL), pluss en tom åpen. Kroppen er 0,36 x 0,26 x 0,22 m; klaffene på de åpne henger ut og ned og gjør dem 0,42 x 0,32 m i omriss. Seksjonsnavnet står med tusj på sidene og toppen, slik spillets tekst sier («The carton is marked SNACKS»). Den åpne har en malt flate med enhetenes topper 35 mm under kanten. `CartonOpen_Empty` har synlig bunn og kan fylles med ekte forekomster i stedet. UCX-boksen dekker kroppen uten klaffene.

## Kart

`T_CalicheLift_Goods_BC` (sRGB), `_N` (OpenGL, +Y), `_N_DX` (DirectX, den `materials.json` peker på), `_R`, `_M`. 4096 x 4096, 126 lapper, 78 % av atlasets høyde er brukt. Ett atlas holder; det trengs ikke et andre.

- **Tetthet**: enhetene har 3072 px/m, kartongene 1024 px/m. Butikkens fellesmål er 1024 px/m. Enhetene er satt høyere fordi spilleren holder dem på disken og skal kunne lese etiketten, og fordi en boks på 12 cm bare får 125 piksler i høyden ved 1024. Flaten er liten, så det koster ikke et ekstra atlas.
- **Trykket**: to eller tre trykkfarger per etikett, lagt på som egne plater med opptil 0,4 mm avvik (én piksel), slik at kantene mellom fargene ikke møtes helt. Brødtekst er bare linjer. Strekkoder på alle baksider.
- **Prislappen**: gul lapp fra prispistol med prisen fra `S47MidnightProducts.cpp`. Endres en pris i spillet, må kartene males på nytt.
- **Slitasje med årsak**: slitering på returflaska der flaskene gnis i kassa, ringmerker på boksene fra brettet, olje i lokkrenna og en renning på oljeboksen, fingermerker på tape-etiketten, bøyde hjørner på atlaset, støv på toppene av det som selger sakte, skuring og fuktflekker på kartongene. Etikettflatene ellers er rolige.
- **Ett materiale**: glasset i flaska og plasten i blisterkortene er malt og ugjennomsiktig. Flaska har væskefarge under nivålinja og grønnlig glass over, og lav ruhet gir glansen.

Forbudte ord og sifrene 4 og 7 etter hverandre kan ikke havne i teksturen: `goods_art.ok()` stopper kjøringen, og partinumre trekkes på nytt til de er lovlige. `out/texts.json` lister all tekst som er tegnet.

## Hva integrasjonen må vite

Alt står også i `goods.json` under `integration_notes`.

1. **Spillets `SizeCm` passer ikke de nye formene.** `Prop()` skalerer meshets boks til `SizeCm`. Sett `SizeCm` lik `size_cm_for_game` per enhet, eller plasser forekomstene uskalert. Dagens mål står som `game_size_cm_today`.
2. **Peanøtter er nå en boks**, 8,6 cm bred, ikke en flat pakke på 9 x 4 cm. Fire i bredden trenger fire facinger.
3. **Appelsinbrus har to former**, flaske og boks. Spillet har én vare. Flaska hører hjemme i kjøleren; boksen går også på gondolen.
4. **Hansker, postkort og atlas er smalere enn spillets mål**, for å gå i 11 cm-rutenettet.
5. **Batteriene står på høykant** som blisterkort. Spillet har `bLayFlat = true` for batterier. Kortene (batterier og sikringer) har opphengshull; posisjonen står som `peg_hole_local_m`, hvis de heller skal henge på hullplata.
6. **Kort og atlas står ikke av seg selv.** `lean_back_deg` er helningen bakerste enhet bør ha mot bakveggen.
7. **Stripe-pass**: dette objektet fjerner ingenting fra `SM_CalicheBackyard`. Når enhetene tar over en hylle, må de bakte varene der bort (materialene i `keep`-listene i `gondola.json` og `cooler_wall.json`: `M_Goods`, `M_PackWhite`, `M_BagOrange`, `M_PackGold`, `M_CanTop`, `M_GlassBrown`, `M_GlassGreen`, `M_Cardboard`).
8. **Cvar**: `s47.look.GasModels.Goods` under hovedbryteren `s47.look.GasModels`. Unreal-mappe `/Game/CalicheService/Lift/Goods`.
9. **Import**: legg `goods` i `ORDER` i `lift/import_lift.py`. `import_goods.py` følger samme oppskrift som de andre og skriver `out/native-import.json`.

## Forhåndsvisninger

I `preview/`. Gondolen og kjøleveggen er lastet fra bølge 1 sine FBX-filer bare til bildet.

| Bilde | Viser |
|---|---|
| `front.png`, `trekvart.png`, `naer.png`, `bak.png` | Alle enhetene på en disk, sett fra øyehøyde 1,6 m; `bak.png` viser fire baksider |
| `gondol.png`, `gondol_naer.png` | Gondol B, nordsiden, første seksjon, fylt fra facing-rutenettet og halvtom, fra 1,3 m og 0,6 m |
| `kjoler.png`, `kjoler_naer.png` | Kjølerens dør 1 åpen, fylt fra rutenettet og halvtom |
| `kartong.png` | Kartongene, lukkede og åpne |
| `sammenlign_reol.jpg`, `sammenlign_kjoel.jpg` | Gondol og kjøler ved siden av Codex-referansen (`look/gpt/*/gpt1986.png`) |
| `kontaktark.jpg`, `atlas_oversikt.jpg` | Seks av bildene samlet, og hele atlaset |
| `programvare_*.png` | Kontrollbilder tegnet uten Blender (`tools/soft_units.py`, `tools/soft_shelf.py`) mens Blender-vinduet var stengt. De viser at UV og plassering stemmer, ikke lys eller materiale. |

Bildene er lyssatt med varme lysrør (4100 K) og vist med Khronos PBR Neutral, så fargene i trykket står som malt. Baksider ville vist i magenta; det finnes ingen.

## Kontroll

Målt i Blender 5.2.2 av `build_goods.py` (`out/metrics.json`): 40 mesh (30 LOD0 og 10 LOD1), 0 piksler UV-overlapp i noe mesh (raster 4096), 0 speilede UV-trekanter, alle mål innenfor 1 mm av tallene i `goods_spec.py`.

<!-- QA -->
QA (blender-skills `run_qa.py`, 8. des, `out/qa/`): **goods  Resultat: SHIP WITH NOTES**

- `SM_CalicheLift_Goods_MotorOilCan.fbx` og `SM_CalicheLift_Goods_CartonOpen_Motor.fbx` lest tilbake fra FBX: pass, ingen feil, 140 og 68 trekanter, 0 % UV-overlapp, bakkehøyde 0.
- `goods.blend`: ingen geometrifeil. Verktøyet melder z-fighting mellom enhetene fordi alle 40 mesh ligger i origo i kildefila; det er ikke en feil i noe mesh.
- Merknader: to n-kanter per boks (lokk og bunn, triangulert ved eksport), teksttetthet 30 px/cm på enhetene og 10,2 px/cm på kartongene (med vilje, se Kart).
<!-- /QA -->

## Hva som ikke er bra nok ennå

- **Hanskene** er en avrundet klump med tommel i omrisset. Fingrene finnes bare i kartene. På en hylle fra øyehøyde holder det; i hånda gjør det ikke det.
- **Flaska** har ti sider, og skulderen er kantete i nærbilde. Glasset er malt og ugjennomsiktig.
- **Blisterplasten** er malt. Den har glans, men man ser ikke gjennom den fra siden.
- **Varene er renere og sterkere i fargen enn Codex-referansen**, der pakkene er blekere og støvete. Trykket er dempet 14 % og gulnet litt, men ikke mer, fordi etikettene skal kunne leses på disken.
- **Alle forekomster er like.** Uten tilfeldig yaw og litt forskyvning fra koden blir radene for pene.
- **Merkenavnene er oppdiktet, men ikke søkt opp i varemerkeregistre.**
- **Ikke importert i Unreal.** Akseregelen, normalkartets grønnkanal og LOD-avstandene må kontrolleres ved første import.
