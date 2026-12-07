# Kassedisken i Caliche-butikken (`counter`, brief B)

Egen prosedyremodell av kassedisken og godterireolene på kundesiden. Alt bygges fra tall, med fast seed. Import og innkobling i spillet er ikke gjort her; det gjør integrasjonsagenten.

## Hva som bygges

| Mesh | Trekanter LOD0 / LOD1 | Ytre mål (m) | Materialspor |
|---|---|---|---|
| `SM_CalicheLift_Counter` | 4 130 / 1 543 | 3,55 x 6,58 x 0,95 | `M_CalicheLift_CounterWood`, `M_CalicheLift_CounterTop`, `M_CalicheLift_Kick` |
| `SM_CalicheLift_CandyRack` | 2 664 / 1 278 | 1,897 x 0,244 x 0,90 | `M_CalicheLift_CandyRack` |

Tallene er målt i Blender etter triangulering og lest tilbake fra FBX (`verify_report.json`).

**Disken** er en L: langløp 0,70 x 5,85 m og retur 3,52 x 0,67 m, 0,95 m høy. Toppen er 32 mm kremhvit laminat i tre ark, med kantlist i mørkt tre (18 x 38 mm, R 6 mm oppe) på alle frie kanter og avrundede hjørner (R 30 mm). Overhenget er 30 mm mot kunden og 20 mm mot betjenten. Kundesidene har panel med V-fuger hver 10 cm, svart hulkillist i vinyl (9 cm), list under toppen, hjørnebeslag i aluminium med seks skruer på hjørnet mot døra og kvartstaff på de to hjørnene ved trappa. Betjentsiden har ramme, åpne rom med hylle (30 cm dype), tre skuffer med bøylehåndtak, to felt med skyvedører, nattsafe og noen esker og poser.

**Godterireolen** er en trådreol i kremhvit epoxylakk, 1,90 m lang, med hylledekk på nøyaktig 0,14, 0,44 og 0,72 m, oppbøyd forkant og prislist. Ett mesh brukes tre ganger; den første er 2,00 m og skaleres 1,0526 i lengden.

## Akser og pivot

Blender X = bylokal +x, Blender Y = bylokal -z, Z = høyde over butikkgulvet (FLO = 5,4455). Dette er samme regel som `prepare_backyard.local()`. Diskens pivot ligger på gulvet midt i fotavtrykket: bylokal (-18,96, 5,4455, 2073,04), tre-verden (7981,04, 5,4455, 2073,04). Reolens pivot ligger nederst midt i fotavtrykket, med ryggen mot disken på lokal +Y. Plasseringene står i `Config/Props/caliche_lift/counter.json`.

## Teksturer

| Sett | Størrelse | Dekker | Tetthet |
|---|---|---|---|
| `T_CalicheLift_CounterTop_*` | 4096 x 2048 | laminatflaten | 947 px/m |
| `T_CalicheLift_Counter_*` | 4096 x 4096 | resten av disken | kantlist 1024, betjentside 757, kundeside 644, esker 379, innsiden av rommene 288 px/m |
| `T_CalicheLift_CandyRack_*` | 2048 x 2048 | reolen | 1024 px/m |

Hvert sett har `_BC` (sRGB, med bakt omgivelsesskygge), `_N` (OpenGL, +Y), `_N_DX` (DirectX, den `materials.json` peker på), `_R` og `_M`. Ingen UV-overlapp: hver flate har sitt eget rektangel i atlaset.

Slitasjen har årsak: laminatet er slipt matt og stedvis gjennom foran kassa og der betjenten lener seg, ripene går på tvers av disken, det er brennmerker på kundekanten, ringer etter kopper og limrester etter en lapp. Kantlista er blankslitt og lys der hender og varer går. Panelet har spark og skrubb nederst og støv i fugene. Reolen har avskallet lakk på den oppbøyde forkanten.

## Kjøring

```sh
./run_all.sh              # bygg, les tilbake, QA og forhåndsvisning
./run_all.sh bygg         # bare bygg (AO-bake, maling, FBX, .blend, kontraktfil)
python counter_paint.py UTMAPPE [top|body|rack]   # mal på nytt uten Blender (krever numpy)
```

Hvert Blender-kall går gjennom køen (`q.py`) og venter på `BLENDER_OK`. Utdata havner i `~/scratch-bm/night-20261207/lift/counter/out` (utenfor Git): FBX, PNG, `counter.blend`, `build_report.json`, `verify_report.json` og `qa/`.

| Fil | Rolle |
|---|---|
| `counter_geo.py` | geometri, UV-kart og atlaspakking (ren Python) |
| `counter_paint.py` | maler kartene i UV-rommet (numpy) |
| `build_counter.py` | Blender: mesh, AO-bake, materialer, FBX |
| `verify_counter.py` | leser FBX tilbake: mål, trekanter, UV-overlapp |
| `preview_counter.py` | Cycles på CPU, 960 x 540, sju faste kameraer |
| `make_config.py` | skriver `Config/Props/caliche_lift/counter.json` fra målte tall |
| `import_counter.py`, `materials.json` | Unreal-import med `fieldintegration/import_recipe.py` (ikke kjørt ennå) |

## Avvik fra briefen

- **To tekstursett for disken, ikke ett.** Disken har omtrent 30 m² flate, og ett 4K-sett rommer 16 m² ved 1024 px/m. Laminatet fikk derfor sitt eget sett, og kroppen deler det andre. Bare kantlista holder 1024 px/m; resten ligger mellom 288 og 947.
- **Trekanter under budsjettet.** Disken har 4 130 trekanter mot 6 000 til 10 000. Rette løp trenger ikke flere, og jeg har ikke fylt på med usynlige.
- **Ingen kildetekstur fra ambientCG.** Tre og laminat er malt prosedyralt.
- **Returens topp henger 2 cm ut på betjentsiden.** Den gamle hadde ikke overheng der. Se `walk_rect_note` i kontraktfila.
- **Åpne rom, skuffer og nattsafe på betjentsiden** står ikke i briefen. De er lagt til fordi den flaten er forgrunnen i `kassa-spiller`.

## Ikke gjort

Ikke importert i Unreal og ikke sett i spillet. Forhåndsvisningene i `preview/` er Blender-bilder med eget lys og viser bare modellen og teksturene.

## QA

```
QA: counter  Resultat: SHIP WITH NOTES (før Unreal)
Budsjett: disk 4 130 tris (mål 6 000–10 000, under), reol 2 664 (mål 2 000–3 000). Teksturer 4096x4096 + 4096x2048 + 2048x2048.
Vinkler: kassa, front34, hjorne, topp, betjentside, reol, ende (preview/), kontaktark i out/qa/
Blockers: ingen
Majors: ikke importert eller sett i spillet; tetthet under 1024 px/m på kroppen
Minors: qa_check melder 12 koplanare trekantpar i reolen som ikke er funnet (ingen synlig feil i bildene);
        «57 % UV-overlapp» i qa_check er de to atlasene i samme UV-rom, målt 0 overlapp per materiale
Test på nytt etter: import (mål 355 x 658 x 95 cm, spor, grønnkanal i skrålys), fangst kassa-spiller og reol-gang
```
