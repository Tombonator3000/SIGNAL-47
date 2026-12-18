# Lysrørsarmaturen (`tube_fixture`), modelløft E

Åpen to-rørs list på 4 fot til butikktaket i Caliche, 1986. Alt bygges fra tall av `build_tube_fixture.py` med fast seed (47). Ingen kilder utenfra.

## Kjøring

```sh
Q=~/.claude/skills/signal47-nattskift/scripts/q.py
OUT=~/scratch-bm/night-20261207/lift/tube_fixture/out
python3 $Q blender -b --factory-startup -P build_tube_fixture.py -- $OUT
python3 $Q blender -b --factory-startup $OUT/tube_fixture.blend -P preview_tube_fixture.py -- preview
```

Bygget tar omtrent 26 s i Blender (målt), forhåndsvisningene 4 til 9 s per bilde (Cycles på CPU, 960x540). Start aldri Blender uten `BLENDER_OK` under en levering.

## Hva som kommer ut

| Fil | Trekanter | Mål (m) | Spor |
|---|---|---|---|
| `SM_CalicheLift_TubeStrip.fbx` | 788 | 1,243 x 0,130 x 0,0875 | `M_CalicheLift_Tube` |
| `SM_CalicheLift_TubeWrap.fbx` | 928 | 1,243 x 0,160 x 0,104 | `M_CalicheLift_Tube`, `M_CalicheLift_Prism` |
| `SM_CalicheLift_TubeLamp.fbx` | 252 | 1,144 x 0,038 x 0,038 | `M_InTube`, `M_CalicheLift_Tube` |
| `SM_CalicheLift_TubeLampDead.fbx` | 252 | som over | `M_InTubeDead`, `M_CalicheLift_Tube` |
| `SM_CalicheLift_TubeLampFlicker.fbx` | 252 | som over | `M_InTubeFlicker`, `M_CalicheLift_Tube` |

Tallene er lest tilbake fra de eksporterte FBX-ene (`out/measure.json`, `fbx_read_back`).

Kart: `T_CalicheLift_Tube_BC`, `_N` (OpenGL), `_N_DX` (samme kart med grønn snudd), `_R` og `_M`, 1024 px, 1024 px/m. De fem meshene deler settet. Bakt og malt i 2048 px og filtrert ned.

## Mål og pivot

- Kanalen er 1,22 x 0,13 x 0,055 m: endestykke til endestykke, bredde over endestykkene, tak til skruehodene på ballastdekselet.
- Pivot ligger i takplanet midt på kanalen. Armaturen henger i -Z.
- Lampeholderne går ned til 0,0875 m under taket. Ledningsstussen stikker 2,3 cm ut forbi +X-enden og går opp i himlingen.
- Rørene ligger 0,035 m til hver side og 0,075 m under taket, på samme akser som linsene i `interior_layout.json`. Røret har R 19 mm (T12) og omslutter den gamle linsen (R 16 mm).
- Lampenes pivot er midt på aksen. De settes rett på linsenes midtpunkt.

## Rørenes lys

Røret er en egen flate med eget spor, skilt fra kanal, endestykker, ballastdeksel, holdere og deksel. Spornavnene `M_InTube`, `M_InTubeDead` og `M_InTubeFlicker` er beholdt. Importskriptet lager ikke disse materialene. Integrasjonen setter `gasInsideTubes` sine egne materialinstanser på glassporet, så styrer `StepExposure`, `UpdateLit` og `StepPhoto` gløden som før.

Brukes ikke lampene, kan `InsideTubes` stå som i dag. Linsene ender da 2,5 mm fra holdernes innside.

## Slik er den bygd

- Geometrien er profiler trukket mellom ringer (`Builder.loft`) og flate lokk (`Builder.cap`). UV settes i meter mens flatene lages, så hver flate har 1024 px/m uten strekk.
- Øyene pakkes av en egen skyline-pakker med 6 px luft. Ingen øy er lengre enn 0,61 m, så kanal, ballastdeksel og akryldeksel er delt på midten.
- Fra Cycles bakes bare posisjon, del-ID og AO. Farge, ruhet, metall og høyde males med numpy ut fra posisjonen, og normalene regnes fra høyden inne i hver øy.
- Slitasjen har årsak: emaljen gulner mest ved rørendene (varme), det renner film ned skråsidene, lakken er slått av i hjørner og lepper, det er rust rundt skruene og i skjøten mot endestykkene, fluesmuss over alt, og støv og døde insekter i bunnen av akryldekselet.
- Kantene er avfaset 1,2 til 2 mm i geometrien, med vektede normaler.

## Kontroll (målt 7. desember 2026)

- UV: 0 overlappende teksler og ingen flater utenfor 0 til 1, i alle fem mesh, også etter ny innlesing av FBX.
- Tetthet: 1024,9 px/m på armaturene og 1028,4 px/m på lampenes endehylser.
- `run_qa.py`: ingen feil, ingen z-fighting, ingen løse deler, ingen snudde øyer. Åtte par skjulte flater rygg mot rygg i Strip og Wrap (holdernes topp inne i kanalen).
- Forhåndsvisninger i `preview/`: `front`, `threequarter`, `close`, `wrap`, `wrapclose` og `eye` (1,6 m øyehøyde under 3,1 m tak).

```
QA: tube_fixture  Resultat: SHIP WITH NOTES
Budsjett: 788 og 928 trekanter mot 600 til 1 500; ett 1K-sett   Vinkler: front, tre kvart, nær, deksel, deksel nær, øyehøyde
Blockers: ingen  Majors: ingen
Minors: stussen går 2,3 cm utenfor kanalens 1,22 m; ingen LOD1; Unreal-importen er ikke kjørt
Test på nytt etter: import i Unreal (mål, spor, grønnkanal i skrålys) og bilde fra kjoel og reol-gang
```

## Avvik fra briefen

- Rørene er modellert likevel, som egne mesh. Planen sa at rørene ikke skulle tegnes. Koordinatoren ba om at røret skulle være en egen lysende flate med de gamle spornavnene.
- Ingen LOD1 og ingen kollisjon. Brief E ber ikke om det, og armaturen henger 3,1 m over gulvet.
- Bakt i 2K, ikke 4K. Leveransen er 1K.
- Planen nevner 18 forekomster og fire enkeltlister. `gs_shop.py` og `interior_layout.json` har 13 armaturer (åtte i `ROWS` og fem enkle). `Config/Props/caliche_lift/tube_fixture.json` har de 13.
- Dekselet har ingen egen glød. Det er ment for døde armaturer.

## Ikke gjort

- Unreal er ikke startet. `import_tube_fixture.py` er skrevet etter `import_recipe.py`, men ikke kjørt.
- Bildene er fra Blender. De viser ikke lyset i spillet.
