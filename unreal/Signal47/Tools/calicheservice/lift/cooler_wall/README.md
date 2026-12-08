# Kjøleveggen i Caliche-butikken (`cooler_wall`, brief D)

Modelløft natt 7.–8. desember 2026. Erstatter den hvite kassa med fire glassdører på vestveggen i butikken. Alt er eget arbeid, bygd fra tall. Tallene spillet trenger står i `Config/Props/caliche_lift/cooler_wall.json`.

## Delene

| Mesh | Hva | Pivot | Forekomster |
|---|---|---|---|
| `SM_CalicheLift_CoolerCase` | kasse, endevegger, sokkel med rist, terskel, overskrift med lysskilt, karmstolper med lysrør, innerkledning, hyllestolper, fordamperkasse | nederst i midten av fotavtrykket | 1 |
| `SM_CalicheLift_CoolerDoor` | dørblad med aluminiumskarm, glass, pakning, langt håndtak og hengselhylser | på hengselaksen, i gulvhøyde | 4 |
| `SM_CalicheLift_CoolerShelf` | trådhylle med prislist og bakre kroker | midt i dørfeltet, Z = ståflaten | 20 |

Hver har en `_LOD1.fbx` og UCX-bokser i samme FBX som LOD0 (kassa 5, døra 1, hylla 1). Kassas UCX-bokser er endevegger, overskrift, sokkel og bakvegg, slik at åpningene er frie for siktelinjer inn til hyllene.

Mål: 3,40 x 0,80 x 2,24 m (uendret fotavtrykk). Døråpninger 0,14 til 1,95 m over gulvet, fire felt à 0,825 m. Hyllene står på 0,14, 0,50, 0,84, 1,18 og 1,52 m, som i `gs_shop.py` (SHL), så flaskene som blir stående i `Station` treffer ståflatene.

## Laget for varer som fylles enhet for enhet

- **Dørene** er egne mesh med pivot på hengselaksen. Åpning er rotasjon om Z: i Blender 0 til +90 grader, i Unreal ventet 0 til -90 grader relativ yaw (må bekreftes i motoren). Bladet svinger fritt foran dørplanet opp til 100 grader. Alle fire er hengslet på samme side (kassas +X, laveste bylokale z), fordi ett instansert blad bare har én hengselside.
- **Hyllene** har et fast rutenett: 10 plasser i bredden à 0,072 m og 9 i dybden à 0,072 m, altså 90 enheter per hylle og 1 800 i hele veggen. Regelen for plass (kolonne, rad) står i `facing_grid` i JSON-fila, både i hyllas egne meter og i bylokale meter. Fri høyde over hver hylle står i `shelves.clear_height_m` (0,325 til 0,346 m).
- **Tom og full:** kassa har innerkledning med kondensmerker, hyllestolper med hull, fordamperkasse med rist, termometer, sluk og rustringer i bunnen. Det er ikke modellert noen varer.

## Materialspor

- `M_CoolerLit`: de fem lysrørene bak karmstolpene og lysskiltet. Navnet er det `StepExposure` (`S47StationLook.cpp:855`) og L-09 leter etter, og materialraden har `EmissiveFactor` (3,2 ganger kildens farge). Gløden er BC ganget med faktoren, så det røde trykket lyser rødt.
- `M_CalicheLift_CoolerFrame`: alt annet, fra samme 4K-sett.
- `M_CalicheLift_CoolerGlass`: ett glassplan per dør, translucent, uten tekstur.

Kart: `T_CalicheLift_Cooler_BC/N/R/M` i 4096 px, pluss `_N_DX` (grønn snudd, det `import_recipe.material()` venter) og `_AO` (bakt, ganget inn i BC). Tetthet 1024 px/m ute og på dør og hylle, 512 px/m på innerkledning, lysrør og sidene av stolpene, lavere på flater som ikke ses (toppen, risten bak lamellene).

## Slik bygges den

```sh
./run_all.sh front trekvart naer      # hele løypa; Blender går gjennom q.py og venter på BLENDER_OK
```

Trinnene hver for seg:

1. `python3 cooler_geom.py UT/cooler_atlas.json`: geometri og atlas i ren Python. Skriver trekanttall, ytre mål og kontrollerer at ingen rektangler overlapper.
2. `blender -b --factory-startup -P build_cooler_wall.py -P verify_cooler.py -- UT --ao`: FBX, `.blend`, AO-bake (Cycles på CPU, ca. 10 s) og innlesing av FBX-ene for måling (`verify.json`).
3. `python paint_cooler.py UT`: maler kartene med numpy og Pillow (vanlig Python, ikke Blender; ca. 20 s). Systemets Python mangler numpy, så `run_all.sh` bruker `UT/../venv` (laget med `uv venv` og `uv pip install numpy pillow`) eller `S47_LIFT_PY`.
4. `python3 make_config.py UT`: skriver `Config/Props/caliche_lift/cooler_wall.json`.
5. `blender -b --factory-startup UT/cooler_wall.blend -P preview_cooler.py -- preview front trekvart naer aapen ende full sokkel`.

`UT` er `~/scratch-bm/night-20261207/lift/cooler_wall/out` (utenfor Git). Import til Unreal: `import_cooler_wall.py` (ikke kjørt av modellagenten).

## Filer her

- `cooler_geom.py`: mål, primitiver (avfaset kasse, sylinder, gjæret profilramme), atlaspakking, de tre delene.
- `paint_cooler.py`: flatene (lakk, aluminium, sink, galvanisert, gummi, plast, innerkledning, lysflater) med slitasje der den har en årsak.
- `build_cooler_wall.py`, `verify_cooler.py`, `preview_cooler.py`, `make_config.py`, `run_all.sh`, `strip_for_qa.py`, `import_cooler_wall.py`, `materials.json`.
- `preview/*.png`: forhåndsvisninger (Cycles på CPU, 960 x 540). Rommet og boksene i `full`-bildet finnes bare i forhåndsvisningen.
- `LICENSE.txt` og `KILDER.md`: opphav og skrift.

## Målt (8. desember 2026, fra FBX-ene lest inn igjen, `verify.json`)

| Mesh | Trekanter LOD0 / LOD1 | Ytre mål (m) | UV-overlapp |
|---|---|---|---|
| `SM_CalicheLift_CoolerCase` | 1 946 / 612 | 3,403 x 0,814 x 2,240 (skruer og hengselfester stikker 1,6 og 14 mm ut) | 0 |
| `SM_CalicheLift_CoolerDoor` | 374 / 166 | 0,826 x 0,088 x 1,804 (bladet 0,819 x 0,038) | 0 |
| `SM_CalicheLift_CoolerShelf` | 498 / 230 | 0,811 x 0,698 x 0,034 (hylla 0,74 bred, krokene bak når stolpene) | 0 |

Samlet i bildet (kasse + 4 dører + 20 hyller): 13 402 trekanter i LOD0 og 5 876 i LOD1 (44 %). Budsjettet var 12 000 til 20 000.

## QA

`run_qa.py` (skillen `blender-skills`) er kjørt gjennom køen med `strip_for_qa.py` foran; rapporter og kontaktark ligger i `UT/qa/`, kontaktarket også i `preview/cooler_wall_kontaktark.png`.

```
QA: cooler_wall  Resultat: SHIP WITH NOTES (ikke sett i Unreal)
Budsjett: 13 402 tris mot 12 000-20 000; ett 4K-sett   Vinkler: front, tre kvart, nær, åpen dør, ende, full, sokkel, kontaktark
Blockers: ingen kjente
Majors: ingen kjente i Blender; glass, glød og dørretning må sees i spillet
Minors: verktøyet melder z-fighting (11 par i kassa, 7 i døra). Egen kontroll med polygonklipping finner 0 mm2 ekte
        overlapp; treffene er gjæringene der to lister møtes kant mot kant. Hylla består uten merknader.
Test på nytt etter: import (målt kant, grønnkanal i skrålys, spornavn), og første bilde med s47.look.GasModels.Cooler 1.
```

## Avvik og svakheter

- Innerkledningen har 512 px/m, ikke 1024: alt i 1024 px/m får ikke plass i ett 4K-sett. Det som er innen rekkevidde (dør, hylle, ender, sokkel, skilt) har 1024.
- Alle dører er hengslet på samme side. Kilden hadde annenhver speilet.
- Håndtaket stikker 4,6 cm ut (kilden 3,5 cm), altså 1,6 cm utenfor gangrektangelet.
- Hyllene henger bare i de bakre stolpene; det er ikke modellert stolper foran.
- Bare rørene og skiltet lyser nå. Den gamle modellen lot hele bakveggen og taket i kassa lyse med `M_CoolerLit`, så `exposure.cooler` virker på en mye mindre flate. Kassa kan bli mørk inni uten ekte lys (se `lights_hint` i JSON-fila).
- Alle flater er malt fra støy, uten fotokilder. Lakkslitasjen er troverdig på avstand, men mønsteret er jevnere enn ekte skader på kloss hold.
- I Blender blir skiltets røde trykk lyserødt ved glød 3,2. Faktoren må stilles i spillet.
