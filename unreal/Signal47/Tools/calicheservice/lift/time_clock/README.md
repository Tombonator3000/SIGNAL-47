# Stempelur og kortstativ (`time_clock`), bølge 5

Mekanisk stempelur fra 1970-årene med kortstativ til personalrommet i Caliche Night Shift. Tom har bestemt at skiftet starter og slutter ved et fysisk ur. Alt bygges fra tallene i `clock_spec.py`. Ingen kilder utenfra. Oppdiktet merke: TALLYMAN Time Recorder Co., Dayton, Ohio.

Ikke importert og ikke koblet inn. Modellagenten har ikke kjørt Unreal.

## Kjøring

```sh
Q=~/.claude/skills/signal47-nattskift/scripts/q.py
V=~/scratch-bm/night-20261207/lift/cooler_wall/venv/bin/python
OUT=~/scratch-bm/night-20261207/lift/time_clock/out
$V paint_clock.py $OUT/work                                  # trykkarket (Pillow, uten Blender)
python3 $Q blender -b --factory-startup -P build_time_clock.py -- $OUT    # bygg, bak, eksporter, forhåndsvis
python3 make_config.py                                       # JSON, materials.json og tabellen under
```

Ett Blender-kall tar omtrent 110 s (målt). `geo` hopper over baking, `nopreview` over bildene. Start aldri Blender uten `BLENDER_OK`, og alltid gjennom køen.

`kit.py` og `sheet.py` er de samme filene som i `exit_light/`.

## Hva som kommer ut

<!--TABLE-->
| Fil | Trekanter LOD0 | LOD1 | Ytre mål fra pivot, min og maks (m, Blender x y z) | Spor |
|---|---|---|---|---|
| `SM_CalicheLift_TimeClock.fbx` | 2142 | 749 | [-0.142, -0.177, -0.246] til [0.142, 0.0, 0.148] | `M_CalicheLift_TimeClock` |
| `SM_CalicheLift_ClockHandHour.fbx` | 54 | ingen | [-0.0072, -0.0008, -0.013] til [0.0072, 0.0004, 0.05] | `M_CalicheLift_TimeClock` |
| `SM_CalicheLift_ClockHandMinute.fbx` | 78 | ingen | [-0.0056, -0.0022, -0.017] til [0.0056, 0.0004, 0.077] | `M_CalicheLift_TimeClock` |
| `SM_CalicheLift_TimeClockLever.fbx` | 734 | 256 | [-0.0049, -0.128, -0.0139] til [0.0229, 0.011, 0.0139] | `M_CalicheLift_TimeClock` |
| `SM_CalicheLift_TimeCard.fbx` | 16 | ingen | [-0.043, -0.0002, 0.0] til [0.043, 0.0002, 0.229] | `M_CalicheLift_TimeClock` |
| `SM_CalicheLift_TimeCardUsed.fbx` | 16 | ingen | [-0.043, -0.0002, 0.0] til [0.043, 0.0002, 0.229] | `M_CalicheLift_TimeClock` |
| `SM_CalicheLift_CardRack.fbx` | 550 | 192 | [-0.056, -0.0377, -0.0] til [0.056, 0.0, 0.8] | `M_CalicheLift_TimeClock` |
| `SM_CalicheLift_CardRackCards.fbx` | 140 | ingen | [-0.043, -0.0219, 0.238] til [0.043, -0.0074, 0.7526] | `M_CalicheLift_TimeClock` |
| `SM_CalicheLift_TimeClockGlass.fbx` | 158 | ingen | [-0.0878, -0.1773, -0.0878] til [0.0878, -0.175, 0.0878] | `M_CalicheLift_ClockGlass` |
| **Sum** | **3888** | **1659** | | |

Kart: 2048 px, 999 px/m på vanlige flater og opptil 3235 px/m på trykkflatene, UV-overlapp 0.0000, dekning 57 %.
<!--/TABLE-->

Tallene er lest tilbake fra de eksporterte FBX-ene (`out/time_clock_report.json`, `fbx`). Budsjettet er 12 000 trekanter i LOD0 for hele objektet.

Kart i `out/`: `T_CalicheLift_TimeClock_BC`, `_N` (OpenGL), `_N_DX` (grønn snudd, det importen bruker), `_R`, `_M`. Åtte mesh deler settet. Glasset har eget materiale uten kart.

## Delene

Akser i Blender: x er høyre sett forfra, veggen er planet y = 0, fronten vender mot -y, z er opp. Unreal får (x, -y, z): fronten vender mot +Y.

| Mesh | Hva | Pivot |
|---|---|---|
| `TimeClock` | Stålkasse 260 x 360 x 165 mm på bakplate 284 x 392 mm. Urskive 174 mm bak kromring, kortspalte med blankslitt trakt på toppen, inn/ut-velger, nøkkellås, merkeskilt, bruksanvisning, typeskilt, Dymo-stripe, pianohengsel, spakens lager på høyre side | Veggplanet rett bak urskivas sentrum |
| `ClockHandHour`, `ClockHandMinute` | Visere, 50 og 77 mm | Akselen. Peker rett opp i hvilestilling |
| `TimeClockLever` | Spak med svart kule, 114 mm fra aksel til kulas sentrum | Akselen i høyre side |
| `TimeClockGlass` | Lett kuvet urglass, eget spor `M_CalicheLift_ClockGlass`. Valgfritt | Samme ramme som uret |
| `TimeCard` | Blankt stemplingskort 86 x 229 mm med klippet hjørne. Spillerens kort | Underkanten, midt i bredden |
| `TimeCardUsed` | Samme kort med navn og tre stemplede netter | Som over |
| `CardRack` | Veggstativ 112 x 800 x 36 mm med 20 lommer, nummer på venstre og høyre skinne, skilt «NIGHT CREW» | Veggplanet, midt i bredden, underkanten |
| `CardRackCards` | Sju kort som står i stativet (spor 1, 2, 3, 5, 6, 9 og 12), ett statisk mesh | Samme ramme som stativet |

## Det koden trenger

Alt står også i `Config/Props/caliche_lift/time_clock.json`, med Unreal-centimeter ved siden av Blender-meter.

**Høyde.** Urets pivot er urskivas sentrum: 1,45 m over gulvet. Kassen går da fra 1,22 til 1,58 m, og kortspaltens kant ligger på 1,598 m. Stativets pivot (underkant) 1,02 m over gulvet og 0,30 m til siden for uret. Spor 1 ligger da på 1,77 m og spor 20 på 1,28 m.

**Viserne.** Festes som barn av uret i (0, -0.1685, 0) for timeviseren og (0, -0.1710, 0) for minuttviseren (Blender-meter, y er ut fra veggen). De dreier om aksen ut av skiva. Vinkel med klokka sett forfra: time = (t mod 12 + min/60) x 30 grader, minutt = min x 6 grader. Spissen skal havne i retningen (sin v, 0, cos v) i urets ramme. I Blender er det rotasjon +v om +y (slik bildene er laget). I Unreal blir det etter utledning `FRotator(Pitch = -v)`, men det er ikke prøvd i motoren: kontroller mot spissformelen, eller bruk en kvaternion om lokal Y.

**Spaken.** Festes i (0.130, -0.085, -0.110). Dreier om lokal X. Hvile: kula 25 grader over vannrett. Trukket: 30 grader under. I Blender er det -25 og +30 grader om +x. Kulas sentrum i urets ramme står i JSON-fila for begge stillinger, så fortegnet i Unreal kan kontrolleres.

**Kortet i uret.** Kortet står loddrett uten rotasjon, trykket ut mot spilleren. Start med underkanten i (0, -0.085, 0.168) og før det rett ned til (0, -0.085, 0.030). Da stikker 111 mm opp av spalten. Spalten er en mørk flate, ikke et hull: kortet går gjennom toppflaten, og resten er skjult i kassen.

**Kortet i stativet.** `rack.slot_poses` i JSON-fila gir kortets pivot for alle 20 spor. Kortet heller 3,52 grader, med toppen ut fra veggen. 28 mm av kortet synes over leppa. Spor 4 er ledig og foreslått til spilleren. Navnet legges på med TextRender eller decal i NAME-feltet: 22 til 80 mm fra venstre kant, 3 til 9,5 mm under overkanten.

**Kollisjon.** Ingen UCX i FBX. Bokser for uret og stativet står under `collision` i JSON-fila. Uret stikker 165 mm ut i brysthøyde. Visere, spak og kort: uten kollisjon.

**Stripebokser.** Ingen. Uret finnes ikke i dag.

## Tekst på modellen

Engelsk, sjekket mot de forbudte ordene og sifrene i `sheet.py` (malingen stopper hvis et forbudt ord kommer med). Hele lista står under `printed_text` i JSON-fila. Det viktigste: urskiva (tall 1 til 12, TALLYMAN, ELECTRIC TIME RECORDER, SERIES 60), bruksanvisningen i tre linjer, velgeren (MORNING, AFTERNOON, EXTRA, IN, OUT), Dymo-stripa «NO PUNCH - NO PAY», inventarmerket «PROPERTY OF CALICHE SERVICE», stativskiltet «NIGHT CREW / CARD IN RACK = YOU ARE NOT HERE», og sju oppdiktede navn på kortene. Ett kort er strøket og stemplet «NO SHOW».

## Slitasje

* Grågrønn hamret lakk. Mørkt stål i kantene der lakken er slått av.
* Kortspalten: trakten er blankt stål, riper og fingerskitt på toppen foran og bak spalten, ring etter en kaffekopp.
* Fingre rundt velgerknotten og langs høyre forkant der hånda går til spaken. Blankslitt bue og skitt på siden ved spaken. Riper under låsen etter nøkkelknippet.
* Støv på toppen av uret og stativet. Rust under de nederste skruene.
* Gulnet urskive med fluemerker og en fuktskjold.
* Kortene: mørkere i overkanten etter fingre.

## Forhåndsvisninger

`out/preview/` (kopi i `preview/` her). Øyehøyde 1,6 m. Klokka står på 10:58. Veggen er bare kulisse.

| Bilde | Viser |
|---|---|
| `front_4m.png`, `front_1m5.png` | Ur og stativ forfra |
| `trekvart_hoyre.png` | Spaken og høyre side |
| `trekvart_venstre.png` | Hengsel, spalter og inventarmerke |
| `naer_skive.png` | Urskiva og viserne |
| `naer_topp.png` | Kortspalten med et kort på vei ned |
| `naer_stativ.png` | Stativet med kort og nummer |
| `naer_kort.png` | Det brukte kortet |

## Svakt

* Liten tekst (typeskiltet, bunnteksten på kortet, underteksten på urskiva) er uskarp på nært hold. Ett 2K-sett deles av uret, stativet og kortene.
* Merkeskilt og bruksanvisning er trykk og normalkart, ikke egne plater.
* Velgerknotten og låsen beveger seg ikke.
* Uret har ingen ledning. Det er tenkt koblet gjennom bakplata.
* Stativets nederste 0,2 m er tomt, fordi kortene er 229 mm lange og må få plass bak lommene. Målene på stativet er utledet, ikke tatt fra en bestemt modell.
* Kortene er 0,4 mm tykke og har ingen bøy.
* Rotasjonsfortegnene i Unreal er utledet, ikke prøvd.
* LOD1 er laget med Decimate og ikke sett på i bilde. Importskriptet er ikke kjørt.
