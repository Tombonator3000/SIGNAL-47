# Søppelbingen på gården (`yard_bin`)

Brief F i `MODEL-PLAN.md` (natt 7.–8. desember 2026). Erstatter de 13 kubene i `InstallYardBin` (`S47MidnightStation.cpp`) med en tung, bulket stålbinge fra 1980-tallet. Bingen er en scene for skrekken: noe banker inni den, lokket åpnes av koden, og figurene med røde øyne står like ved. Derfor er innsiden modellert og mørk, og lokket er en egen del med pivot på hengselaksen.

Ikke importert og ikke koblet inn. Det gjør integrasjonsagenten.

## Filer

| Fil | Innhold |
|---|---|
| `build_yard_bin.py` | Hele kilden. Bygger geometri, UV, kart, forhåndsvisning og kontroll fra tall. Fast seed 47. |
| `make_sign_mask.py`, `sign_mask.png` | Sjablongteksten og naglene på skiltplata (Pillow, vanlig python3). |
| `materials.json` | Materialrad for `import_recipe.material()`. |
| `import_yard_bin.py` | Import til `/Game/CalicheService/Lift/YardBin`. Ikke kjørt. |
| `LICENSE.txt`, `KILDER.md` | Opphav. Alt er eget arbeid, ingen filer utenfra. |
| `preview/*.png` | Forhåndsvisninger (Cycles CPU, 960 x 540, bakte kart). |
| `../../../../Config/Props/caliche_lift/yard_bin.json` | Mål, pivot, spor, plassering og merker for integrasjonen. |

Store utdata ligger utenfor Git i `~/scratch-bm/night-20261207/lift/yard_bin/out/`: fire FBX, sju PNG, `yard_bin.blend`, `build_report.json`, `bake_report.json`, `check_report.json` og `qa/`.

## Slik bygges den

```sh
Q=~/.claude/skills/signal47-nattskift/scripts/q.py
OUT=~/scratch-bm/night-20261207/lift/yard_bin/out
python3 $Q blender -b --factory-startup -P build_yard_bin.py -- $OUT build,bake,preview,check
```

Stegene kan kjøres hver for seg (`build`, `bake`, `preview`, `check`). `bake BC R` baker bare de kartene som nevnes og bruker lagret AO. Materialet bygges på nytt i `bake`, så en ren look-endring trenger ikke ny geometri. Ett samlet kall tok rundt to minutter på maskinen (pluss køtid). Bare gjennom Blender-køen, og aldri uten `BLENDER_OK`.

## Deler og mål (målt i FBX lest tilbake)

Akser i Blender: x er `AtBin` X (front mot +x, hengsel på -x), y er minus `AtBin` Z, z er opp. Etter `import_recipe.import_mesh` blir Unreal-lokal (X, Y, Z) lik `AtBin` (X, Z, Y), altså det samme som kubene hadde med `FRotator(0,-90,0)`.

| Del | Trekanter | LOD1 | Boks (m) | Pivot |
|---|---|---|---|---|
| `SM_CalicheLift_YardBinBody` | 5 060 | 2 529 | 1,0025 x 1,58 x 0,962 | bakken, midt i fotavtrykket (`AtBin(0,0,0)`) |
| `SM_CalicheLift_YardBinLid` | 1 976 | 988 | 0,991 x 1,63 x 0,0478 | hengselaksen (`AtBin(-.49,.954,0)`) |
| `UCX_SM_CalicheLift_YardBinBody_01` | 12 | | 0,94 x 1,58 x 0,93 | som kassa, i samme FBX |

Kassa: meier og to åpne gaffellommer (0,85 x 0,15 x 0,10 fra 0,015), bunnramme 0,94 x 1,58 x 0,07 på 0,10, hjørnestolper, falset bunnkant, 6 mm veggplater med bulker på begge sider, toppramme 40 x 40 mm til 0,93, to stivere bak og to foran (de gamle 2,5 x 4,5 cm ved Z ±0,66), skiltplate 0,80 x 0,24 m, sveiset låseflik med knekt ved (0,34, 0,902, 0,37), krampe for hengelås og fire hengselklakker. Innvendig gulv ligger på 0,176 til 0,182.

Lokket: 4 mm plate med fem pressede ribber (10 mm), nedbrettet kant foran og på endene, to hengsler (rør, bolt, bånd med tre skruer). Lukket hviler kanten på 0,93 utenfor topprammen.

## Kart

`T_CalicheLift_YardBin_BC`, `_N` (OpenGL +Y), `_N_DX` (DirectX, grønn snudd), `_R`, `_M`, alle 2048 px, pluss `_BC_NoText` (uten skilttekst) og `_AO` (bare til kontroll, AO er ganget inn i BC). Ett materiale på begge delene: `M_CalicheLift_YardBin`.

Slitasjen har årsak: rust nederst og i bulkene, renner under toppkanten, blankslitt stål der sekker og hender går over frontkanten og på lokkets forkant, skrapemerker i støtfangerhøyde, caliche-støv nederst og på oversider, vann og rust langs foten av lokkribbene, sot og rust inne.

## Avvik fra briefen

1. **Tetthet 482 px/m på helteflatene, ikke 512.** Ett 2K-sett deles av kasse og lokk (20 m² flate, 59 % av kartet er brukt). Innsiden har 314 px/m, lokkets underside 410, skjulte flater ned til 116, skiltplata 965. Vil dere ha 512 overalt, sett `TEX = 4096` i skriptet og lever i 4K.
2. **Kassas boks er 1,0025 m bred og 0,962 m høy, ikke 0,94 og 0,93.** Frontstiverne (til x 0,4945) er de samme som i den gamle koden. Hengselklakkene må nå hengselaksen på x -0,49 og 0,954. Fotavtrykket på bakken, kollisjonsboksen og rektangelet `midnight:yard-bin` er uendret 0,94 x 1,58.
3. **Lokkets boks er 0,991 m bred.** Hengselrøret (r 11 mm) ligger rundt aksen på bakkanten. Platen selv er 0,98 x 1,63 x 0,048.
4. **Meiene går ned til bakken** (0 til 0,015). De gamle lommene svevde 1,5 cm.
5. **Bakt i 2K, ikke 4K og nedskalert.** Grafen er prosedyrisk, så overprøving gir lite.
6. **Normalkartet finnes i to utgaver.** Planen ber om OpenGL. `import_recipe.material()` snur ikke grønn kanal og kommentaren der sier DirectX, så `materials.json` peker på `_N_DX`. Må ses i skrålys etter import.
7. **Ingen CC0-teksturer brukt.** Alt er prosedyrisk.

## Det integrasjonen må vite

- Plasser etter pivot, ikke med `Prop()`. `Prop()` sentrerer etter bounding box, og begge boksene er usymmetriske.
- `PoseYardLid(Angle)`: `SetWorldLocationAndRotation(ToUE(AtBin(-.49,.954,0)), FRotator(Angle,-90,0))`. Sentrum skal ikke lenger flyttes. Ved 100 grader lener lokket seg 17 cm bak hengselet, som i dag.
- Sjetongen (`AtBin(.34,.925,.37)`) ligger oppå låsefliken, som har toppen på 0,925. Speilvendes modellen ved import, havner fliken på feil ende: kontroller at den ligger under sjetongen.
- Skiltteksten er bakt inn i BC. Fjern TextRender-plata, eller behold den og bruk `_BC_NoText`.
- `normal_strength` er 1,0 i materialraden (oppskriftens standard er 0,2).
- UCX-boksen ligger i kassas FBX. Oppskriften importerer med `combine_meshes`; sjekk at boksen blir kollisjon og ikke synlig mesh.
- LOD1 er Decimate (collapse 0,5) av LOD0 med samme UV og samme kart. Ingen UV-overlapp i kontrollen, men sømmene kan vise seg på nært hold; LOD1 er ment for avstand.

## Kontroll

`check_report.json` (FBX lest tilbake i tom scene): mål og trekanter som i tabellen, 0 overlappende UV-piksler i alle fire mesh, ingen UV utenfor 0 til 1, ett materialspor per mesh. `check` kjører også `qa_check.py` fra `blender-skills` på de to eksporterte FBX-ene: lokket består; kassa har ett funn igjen, 4 sammenfallende trekantpar der hengelåskrampens tverrstykke møter de to tindene (6 x 8 mm, samme rustne stål, ikke synlig). `qa/` har rapport og kontaktark fra `run_qa.py`, kjørt på bygget før den siste rettingen av krampa (da 22 par).

Forhåndsvisningene: `front` (rett forfra), `trekvart` (øyehøyde 1,6 m), `naer` (flik, krampe og toppramme med lokket oppe), `aapen` (fra spillerens plass `AtBin(1.87, 0, .04)` med lokket på 100 grader), `natt` (natriumlys), `lokk` (ribbene ovenfra). Bildene er Blender, ikke spillet. Bulkene er svake i flatt dagslys og må dømmes i spillets skrålys.

QA: yard_bin  Resultat: SHIP WITH NOTES
Budsjett: kasse 5 060 av 3 000–6 000, lokk 1 976 av 1 000–2 000, ett 2K-sett.  Vinkler: front, trekvart 1,6 m, nær, åpen fra spillerplass, natt, lokk ovenfra.
Blockers: ingen.  Majors: ingen kjente i Blender; ikke sett i Unreal.  Minors: tetthet 482 mot 512 px/m, 4 sammenfallende trekantpar på krampa, bulkene svake i flatt lys.
Test på nytt etter: import (akser, flik under sjetongen, grønnkanal i skrålys, UCX som kollisjon) og første bilde `container-pumpeside` med `s47.look.GasModels.YardBin` 0 og 1.
