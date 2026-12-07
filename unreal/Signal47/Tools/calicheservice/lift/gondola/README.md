# Gondolreolene (`gondola`)

Brief C i `~/scratch-bm/night-20261207/MODEL-PLAN.md`: de tre reolløpene A, B og C i Caliche-butikken som stålgondoler av 1986-type, bygd av moduler. Alt er eget arbeid fra tall, fast seed, uten eksterne filer (se [LICENSE.txt](LICENSE.txt)).

## Filer

| Fil | Gjør |
|---|---|
| `gondola_spec.py` | All geometri, UV-lapper, pakking, forekomster per løp og facing-rutenettet. Ren Python. `python3 gondola_spec.py [UTMAPPE]` skriver tall og `layout.json` uten Blender. |
| `paint_gondola.py` | Maler de fem kartene rett i UV-rommet med numpy. `uv run --with numpy --with pillow python paint_gondola.py UTMAPPE` (ca. 12 s). |
| `build_gondola.py` | Blender: mesh, LOD1, UCX, FBX, `gondola.blend` og `metrics.json`. `q.py blender -b --factory-startup -P build_gondola.py -- UTMAPPE` (ca. 1 s). |
| `preview_gondola.py` | Cycles på CPU, 960x540, 34 s tidsgrense per bilde. Baksider vises i magenta. `--varer` setter grå klosser i facing-rutenettet. |
| `make_config.py` | Skriver `Config/Props/caliche_lift/gondola.json` og `materials.json` fra de samme tallene. |
| `import_gondola.py` | Unreal-import med `fieldintegration/import_recipe.py`. Ikke kjørt (ingen motor for modellagenten). |

Utmappe (utenfor Git): `~/scratch-bm/night-20261207/lift/gondola/out/`. Rekkefølge: mal, bygg, `make_config.py`, forhåndsvis.

## Hva som er bygd

Fotavtrykket er Toms: `0,33 + 2 x 0,915 + 0,33 = 2,49 m` langt, 0,90 m dypt (sokkelnesa til 0,96 m, som gangrektanglene). Alle dekk ligger på høydene fra `gs_shop.py:392-416`, og hylleenhetene starter i de samme planene (4 cm fra midtlinja, 3 cm fra løpets ende på gavlene), slik at varene som blir stående i `Station`, står på de nye dekkene.

- **Base**: sokkelseksjon for begge sider, innrykket sparkeplate med to skruer per side, bunndekk på 0,12 m, prisskinne på nesa.
- **Upright_A/B/C**: ryggstolpe med to hullrader (4 x 14 mm, deling 25 mm) skåret ut i geometrien på begge synlige sider, mørk bunn bak hullene.
- **Back_A/B/C**: hullplate mellom to stolper (hullene i normal- og fargekartet, rutenett 25 mm) og et toppdekk på 0,22 x 0,03 m, der overlagerkartongene står.
- **Shelf / ShelfB**: hyllepanne 0,898 x 0,41 m med flatt dekk, 1,8 mm kant foran, prisskinne på 32 mm med papirinnlegg, to braketter og avstivning under. To varianter med ulik slitasje, lagt annenhver.
- **ShelfCap**: samme hylle for gavlene, 0,885 x 0,27 m.
- **EndCap_A/B/C**: gavl 0,90 m bred med to stolper, hullplate synlig fra begge sider, sokkel, og topp-plate med U-skinne som plakaten på toppen står i.
- **Run_A/B/C**: de tre løpene ferdig satt sammen av de samme flatene, med én UCX-boks hver.

Hyllene har ingen varer. Prisskinna har blanke lapper (hvite, gulnede og oransje, noen mangler) uten tekst; prisen settes av spillet.

## Varepåfylling: facing-rutenettet

Hvert dekk har 8 facinger à 0,11 m, sentrert på dekket. Dybde 0,39 m på hyllene, 0,41 m på bunndekkene, 0,25 m på gavlhyllene og 0,27 m på gavlenes bunndekk. 72 dekk i alt (A 22, B 28, C 22), altså 576 facinger. `gondola.json` har hvert dekk under `runs.<løp>.decks` med punktet for første facings forkant, retning langs og ut, og overkantens høyde. Lappene i prisskinna er malt i samme deling, én per facing.

Dekkene er flate og avgrenset: hullplata bak, brakettene i endene, og kanten foran som står 1,8 mm over dekket og ligger utenfor varedybden. Samme mesh brukes tomt og fullt.

## Mål og trekanter (målt i Blender 5.2.2)

| Mesh | LOD0 | LOD1 | Mål x, y, z (m) |
|---|---|---|---|
| Run_A | 10 000 | 1 968 | 2,49 x 0,96 x 1,525 |
| Run_B | 11 512 | 2 496 | 2,49 x 0,96 x 1,675 |
| Run_C | 9 440 | 1 968 | 2,49 x 0,96 x 1,425 |
| Base | 202 | 106 | 0,915 x 0,96 x 0,124 |
| Upright_A / B / C | 1 480 / 1 648 / 1 368 | 16 | 0,03 x 0,092 x 1,35 / 1,50 / 1,25 |
| Back_A / B / C | 32 | 24 | 0,915 x 0,22 x 1,36 / 1,51 / 1,26 |
| Shelf, ShelfB | 114 | 88 | 0,904 x 0,4125 x 0,087 |
| ShelfCap | 108 | 88 | 0,891 x 0,2725 x 0,087 |
| EndCap_A / B / C | 1 646 / 1 814 / 1 534 | 126 | 0,90 x 0,33 x 1,525 / 1,675 / 1,425 |

Høyden over `top` er toppdekket (3 cm) og kortholderen (til 7,5 cm). UV-overlapp: 0 piksler i alle moduler (rasterkontroll 1024 x 1024 i `build_gondola.py`). Løpsmeshene deler lapper mellom forekomstene med vilje.

## Kart

`T_CalicheLift_Gondola_BC` (sRGB), `_N` (OpenGL, +Y), `_N_DX` (DirectX, -Y, den `materials.json` peker på fordi `import_recipe.material()` ikke snur grønnkanalen), `_R`, `_M`. 4096 x 4096, 92 lapper, 1024 px/m på alt som sees ovenfra og forfra, 512 px/m på undersider. Ett materialspor: `M_CalicheLift_Gondola`. Nyanse per løp settes med `TextureTint` (verdier i `gondola.json`).

Slitasjen har årsak: riper i dybderetningen og blankslitt forkant der varer dras ut, støv bakerst og på toppdekkene, lys ring der esker har stått, skomerker og moppskitt nederst på sparkeplata, lakk gnagd av rundt hullene der brakettene hektes.

## Plassering

Pivot for løpene og for Base, Upright, Back og EndCap er på gulvet, midt på. Hyllene har pivot i bakkantens midte, i enhetens startplan, med Z = 0 på dekkets overside (da er plasseringshøyden lik dekkhøyden). Blender +Y er ut mot gangen; etter import er det Unreal -Y. Alle forekomster står i `gondola.json` med posisjon i tre-verdenens meter og yaw for både Blender og Unreal.

## Avvik fra briefen

Se rapporten til koordinatoren og `gondola.json`. Kort: seksjon 0,915 m i stedet for 1,22 m (fotavtrykket er 2 x 0,915 m mellom gavlene), stolpe 30 x 92 mm i stedet for 30 x 50 mm (ryggen er 80 mm tykk), hyllene har pivot i bakkant, LOD1 er lettere enn halvparten, og `M_Pegboard` må med i stripe-passet.

## QA (blender-skills `run_qa.py`, 8. des)

QA: gondola  Resultat: SHIP WITH NOTES
Budsjett: løp 9 440 / 10 000 / 11 512 trekanter mot 8 000 til 14 000; ett 4K-sett. Vinkler: front, trekvart, nær, gavl, topp, sokkel, under.
Blockers: ingen. Majors: ikke sett i Unreal ennå. Minors: løpsmeshene melder 68 kanter med ulik vikling og 34 ikke-manifold kanter (forekomster som møtes i samme punkt er slått sammen), 100 % UV-overlapp (delte lapper med vilje) og skjulte flater rygg mot rygg i skjøtene; hylla har 16 skjulte flatepar mellom panne og brakett. Modulene er rene. FBX lest tilbake: Run_B 2,49 x 0,96 x 1,675 m, EndCap_C 0,90 x 0,33 x 1,425 m, Shelf 0,904 x 0,4125 x 0,087 m.
Test på nytt etter: import i Unreal (mål, grønnkanal, UCX, yaw på gavlene).
