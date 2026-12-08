# Dørfamilien (`doors`)

MODEL-PLAN punkt 8, bølge 2 (natt 7.–8. desember 2026). Erstatter inngangsdøra `gas_station_Door` med karmen som er bakt inn i `Station`, og de sju kubedørene i `FS47MidnightBackrooms` (blad, grep og karmstolper fra `/Engine/BasicShapes/Cube`).

Ikke importert og ikke koblet inn. Det gjør integrasjonsagenten. Alt den trenger står her og i `Config/Props/caliche_lift/doors.json`.

## Filer

| Fil | Innhold |
|---|---|
| `doors_spec.py` | Hele geometrien og alle UV-er fra tall. Ren Python, deles av de andre skriptene. |
| `paint_doors.py` | Maler kartene med numpy og Pillow (vanlig Python, ca. 30 s). Fast frø per felt. |
| `build_doors.py` | Blender 5.2.2: mesh, FBX, `doors.blend`, forhåndsvisning (Cycles CPU) og kontroll av FBX lest tilbake. |
| `verify_spec.py` | Kontroll uten Blender: UV-overlapp, UV utenfor 0 til 1, normaler mot vinding. |
| `soft_preview.py` | Forhåndsvisning uten Blender (z-buffer i numpy). Brukt til rettingsrundene mens Blender-vinduet var stengt. |
| `make_config.py` | Skriver `doors.json` og `materials.json`. |
| `import_doors.py` | Import til `/Game/CalicheService/Lift/Doors`. Ikke kjørt. |
| `materials.json` | Fire materialrader for `import_recipe.material()`. |
| `LICENSE.txt` | Opphav. Alt er eget arbeid; to skrifter er rastrert inn i lappene. |
| `preview/*.png` | Forhåndsvisninger. `soft_*` er fra `soft_preview.py`, resten fra Blender. |

Store utdata ligger utenfor Git i `~/scratch-bm/night-20261207/lift/doors/out/`: 28 FBX, 16 PNG, `doors.blend` og rapportene.

## Slik bygges den

```sh
PY=~/scratch-bm/night-20261207/lift/cooler_wall/venv/bin/python
OUT=~/scratch-bm/night-20261207/lift/doors/out
Q=~/.claude/skills/signal47-nattskift/scripts/q.py
$PY paint_doors.py $OUT                      # kartene
$PY verify_spec.py $OUT                      # UV og normaler, uten Blender
python3 $Q blender -b --factory-startup -P build_doors.py -- $OUT build,preview,check
python3 make_config.py $OUT                  # doors.json med målte tall ved siden av
```

Blender bare gjennom køen og bare når `BLENDER_OK` finnes (skriptet stopper selv uten fila).

## Dørene i spillet

Lest fra `town.json` (`gasDoor`), `gas_station.py:236-296` (Toms kilde) og `S47MidnightBackrooms.cpp` (`Doors[]`, `DoorState`, `FinishExterior`). Three-verden er (x øst, y opp, z sør).

| Dør | Åpning | Blad (kode) | Hengselpunkt (x, y, z) | Hengselside | Svinger mot | Mesh |
|---|---|---|---|---|---|---|
| Inngang `gasDoor` | 1,10 x 2,192 | 1,09 x 2,177 x 0,045 | 7983.0775, 5.4455, 2066.65 | z min | -x, inn i butikken, 95° | `DoorFront` |
| 1 washroom | 0,96 | 0,934 x 2,09 x 0,061 | 7970.61, 5.446, 2068.20 | +z | -x | `DoorWood096` |
| 2 washroom | 0,96 | 0,934 x 2,09 x 0,061 | 7970.61, 5.446, 2071.05 | +z | -x | `DoorWood096` |
| 3 stockroom | 1,35 | 1,324 x 2,09 x 0,061 | 7973.01, 5.446, 2075.135 | -z | -x | `DoorWood135` |
| 4 restroom hall | 1,00 | 0,974 x 2,09 x 0,061 | 7973.01, 5.446, 2066.98 | -z | -x | `DoorWood100` |
| 5 receiving | 1,50 | 1,474 x 2,09 x 0,061 | 7965.67, 5.446, 2076.75 | +z | -x, ut | `DoorSteel150` |
| 6 parts room | 1,25 | 1,224 x 2,09 x 0,061 | 7973.01, 6.158, 2083.855 | -z | -x | `DoorSteel125` |
| 7 janitor | 0,86 | 0,834 x 2,09 x 0,061 | 7966.20, 5.446, 2072.20 | -x | +z | `DoorWood086` |

Gir (lukket og åpen) per dør står i `doors.json` under `instances`. Hver bredde har bare én hånd i spillet, så hver mesh er bygd for sin hånd.

## Deler

Trekanter og mål fra `doors_spec.py`; `check_report.json` har de samme tallene målt i FBX-ene. Boksen er Blender (x, y, z).

| Mesh | LOD0 | LOD1 | Boks (m) |
|---|---|---|---|
| `SM_CalicheLift_DoorFrontLeaf` | 1 530 | 784 | 0,221 x 1,090 x 2,183 |
| `SM_CalicheLift_DoorFrontFrame` | 190 | 130 | 0,100 x 1,290 x 2,297 |
| `SM_CalicheLift_DoorWood086Leaf` / `096Leaf` | 702 | 414 | 0,834 / 0,934 x 0,136 x 2,090 |
| `SM_CalicheLift_DoorWood100Leaf` / `135Leaf` | 676 | 416 | 0,974 / 1,324 x 0,136 x 2,090 |
| `SM_CalicheLift_DoorSteel125Leaf` | 994 | 546 | 1,224 x 0,135 x 2,090 |
| `SM_CalicheLift_DoorSteel150Leaf` | 624 | 293 | 1,474 x 0,134 x 2,090 |
| tre tynne `...Frame` (086, 096, Steel150) | 186 | 138 | (åpning + 0,096) x 0,200 x 2,151 |
| tre dype `...Frame` (100, 135, Steel125) | 216 | 148 | (åpning + 0,096) x 0,346 x 2,208 |

Inngangsdør med karm: 1 720. Innerdør med karm: 810 til 1 210. Hvert blad har én `UCX_<mesh>_01` i samme FBX; karmene har ingen.

**Inngangsdøra.** Aluminiumsdør med 70 mm stolper, 90 mm overramme, 255 mm bunnramme og midtsprosse der Toms gamle sto. To ruter med glasslister og pakning på begge sider. Ute: skyvebøyle bøyd inn i stolpene, sparkeplate, børstelist, dørlukker med parallellarm, sylinder, PUSH. Inne: trekkhåndtak, sylinder, PULL. Lappene innenfor glasset er tekstur på egne plan: spillets egen lapp (SEEN LIGHTS?), åpningstider, CLOSED/OPEN, to kortmerker, NO SHIRT, THANK YOU. Karmen er en 51 x 100 mm stolpe med stopplist og en tilbaketrukket underkarm med fuge mot stukkaturen, innenfor nøyaktig samme ytre mål som de gamle boksene. Terskelen er en riflet sadel.

**Brune innerdører (fire bredder).** Slett, malt blad, 45 mm tykt. Vaskerommene og vaktmesterrommet har lamellrist nederst på begge sider. Lager og toalettgang har smal trådglassrute over knotten og sparkeplate på skyvesiden. Dreid knott med rosett på begge sider.

**Stålmalte dører (to bredder).** Delerommet: vrider på langskilt med sylinder, trådglassrute, sparkeplate og overfall med åpen hengelås på verkstedsiden. Varemottaket: panikkbeslag med tverrstang og skyvelås inne; trekkhåndtak, sylinder, låsbeskytter og dryppnese ute, og en falmet sjablong (KEEP CLEAR).

**Karmene inne.** Stålkarm med 58 mm ansikt, fals, stopplist og tre hengseltapper. Tynn utgave (200 mm dyp, som kodens kuber) for platevegger. Dyp utgave for de tre dørene i den originale vestveggen: den fôrer hele smyget ut på butikksiden.

## Kart

| Sett | Størrelse | Fylt | Tetthet |
|---|---|---|---|
| `T_CalicheLift_DoorFront` | 4096 x 2048 | 36 % | 1024 px/m inne og på kanter, 512 på flater som vender ut, karm og terskel |
| `T_CalicheLift_DoorWood` | 4096 x 4096 | 73 % | 1024 px/m |
| `T_CalicheLift_DoorSteel` | 4096 x 4096 | 74 % | 1024 px/m; varedøras utside og utvendige beslag 512 |
| `T_CalicheLift_DoorWireGlass` | 128 x 1024 | | 1024 px/m, RGBA |

Hvert sett har `_BC`, `_N` (OpenGL), `_N_DX` (grønn snudd, den som brukes), `_R` og `_M`. Bladene i en familie deler flatefelt: feltet er målt fra låskanten, og smalere blad bruker den delen de dekker. Karmene deler felt på samme måte. Ingen UV-overlapp innen en mesh (glassplanene er unntatt: de har ingen tekstur eller deler ett felt).

Slitasjen ligger der årsaken er: håndfett rundt knott og vrider og der håndflaten skyver, avskallet maling på låskanten ved fallen og nederst, støvelmerker de nederste 15 cm (mest på skyvesiden), kjerrestriper på stålbladene og karmstolpene opp til en meter, messing gjennom kromen på skyvebøylen og knottene, oksidprikker og regnstriper på aluminium ute, støv og rust nederst på varedøra, skitt i terskelens rifler utenom gangsporet. Store flater er rolige.

## Avvik fra briefen

1. **Synlig blad er 45 mm, kodens kube er 0,061.** UCX-boksen er kodens kube. Beslagene holder seg innenfor grepboksens 0,136 (±0,068).
2. **Åpent innerblad står om lag 3 cm inn i hengselstolpen.** Koden dreier bladet om midtplanet i åpningskanten. Det gjør kubene også. Rettes bare ved å flytte dreiepunktet i `DoorState`.
3. **Karmens overligger går til 2,151, ikke 2,14.** Samme profil på stolper og overligger gir rene gjæringer. De 11 mm ligger inne i overstykket som koden bygger fra 2,12.
4. **Dyp karm ved dør 3, 4 og 6.** 0,346 m dyp i stedet for 0,200, og med en dekklist over overliggeren (2,143 til 2,208). `prepare_backyard.py` skjærer den originale veggen til 2,18, karmtoppen er 2,151, og kodens overstykke er smalere enn veggen: uten lista står en 29 mm glipe over karmen på begge sider. Lista ligger 2 mm utenpå veggflata på butikksiden, altså bak skiltplanet. Se `interior_doors.deep_frame` i JSON-fila.
5. **Brede enkeltblad.** 1,25, 1,35 og 1,50 m er bredere enn ekte enkeltdører. Koden dreier ett blad, så jeg har ikke delt dem.
6. **Lukkerarmen leddes ikke.** Huset og armen følger bladet; festet står igjen i karmen når døra er åpen.
7. **Inngangsdøras kart er 4096 x 2048 og 36 % fylt.** Stolpene er 2,18 m ved 1024 px/m og får ikke plass i 2048.
8. **Karmene har ingen LOD-forenkling i profilen** (bare hengseltappene og fasene), siden delt felt krever samme profil. LOD1 er 69 til 74 %.
9. **Ingen CC0-teksturer.** Alt er malt.
10. **Kartene er malt, ikke bakt.** AO finnes bare som malt skitt i kroker; ingen strålebakt AO i BC.

## Det integrasjonen må vite

- **Plassering:** bare pivot og gir, ingen skalering. Se `instance_rule` i JSON-fila. Blad og karm har samme pivot.
- **Inngangsdøra:** bytt modell i `town.json gasDoor` og sett `at`, `hinge [0, 0]` og `block` som i `front_door.town_json_gasDoor`. Legg karmen som egen prop på samme sted. Mesh-aksene er de samme som den gamle døra hadde.
- **Stripp:** den gamle karmen må ut av `Station` (én rad i `strip`, `M_Alu` i en boks). Uten den står to karmer i hverandre.
- **Glass:** sporet `M_GlassNight` bindes til stasjonens eget materiale (importskriptet gjør det). `M_CalicheLift_DoorWireGlass` er gjennomskinnelig med alfa fra BC og må ses i spillet.
- **Pakkelekta** (`Bar`) går bak trekkhåndtaket og mellom festene. Se den én gang med lekta på.
- **Innerdørene:** skjul `Leaves[I]`, `Grips[I]` og de to `Galv`-kubene når cvaren er på. Behold `Block`-rektanglene. Foringene ved dør 3, 4 og 6 kan fjernes.
- **Skilt:** `STOCK / STAFF`, `RESTROOMS` og `PARTS / STAFF` står 4 mm bak den dype karmens forside og like over toppen. Se dem i spillet.
- **Tekst i kartene** er speilfølsom: importeres en mesh speilet, står lappene bak fram. `KEEP CLEAR` på varedøra og lappene på inngangsdøra er prøven.
- **`import_lift.py`:** legg `doors` i `ORDER`. **`prepare_backyard.py`:** legg `('doors', 'Doors')` i `LIFT_PARTS` og les `strip` som for `counter`.

## Kontroll

Se `spec_report.json` (uten Blender) og `check_report.json` (FBX lest tilbake) i utmappa, og avsnittet «Status» nederst.

## Status

Per 8. desember 2026 kl. 02.15:

- Bygget i Blender 5.2.2 gjennom køen, to ganger. Andre gang etter at dekklista over de dype karmene kom til (glipa syntes i første Cycles-runde).
- `check_report.json`: PASS. Alle 28 FBX er lest tilbake: trekanter som i tabellen, 0 overlappende UV-piksler, sporene som i `doors.json`.
- `verify_spec.py`: PASS. `feilsok_vinding_*.png` er helt grønne (ingen flater sett fra baksiden).
- `preview/`: 18 Cycles-bilder (960 x 540, CPU) og 18 `soft_*` fra `soft_preview.py`. Rettingsrundene på maling og form ble gjort i `soft_*` mens Blender-vinduet var stengt; Cycles-bildene er sett gjennom én gang etter hver bygging.
- **Ikke importert, ikke prøvd i spillet.** `import_doors.py` er aldri kjørt. Glass, trådglass, speiling av tekst, skiltene over de dype karmene og pakkelekta må ses der.
- Kjente svakheter: Cycles-bildene har varmt lys som gjør brunt og grått gulere enn kartene er; inngangsdøras glass er en enkel forhåndsvisning, ikke spillets `M_GlassNight`.
