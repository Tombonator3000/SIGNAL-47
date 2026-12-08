# Nødlys og EXIT-skilt (`exit_light`), bølge 5

Amerikanske armaturer fra rundt 1980 til Caliche Night Shift. De erstatter de fem røde kubene i `S47MidnightStoreLook.cpp:28..34` (Toms bilde 2, «rødt lys svever»). Alt bygges fra tallene i `exit_spec.py`. Ingen kilder utenfra. Oppdiktet merke: TRU-BEACON.

Ikke importert og ikke koblet inn. Modellagenten har ikke kjørt Unreal.

## Kjøring

```sh
Q=~/.claude/skills/signal47-nattskift/scripts/q.py
V=~/scratch-bm/night-20261207/lift/cooler_wall/venv/bin/python
OUT=~/scratch-bm/night-20261207/lift/exit_light/out
$V paint_exit.py $OUT/work                                   # trykkarket (Pillow, uten Blender)
python3 $Q blender -b --factory-startup -P build_exit_light.py -- $OUT    # bygg, bak, eksporter, forhåndsvis
python3 make_config.py                                       # JSON, materials.json og tabellen under
```

Ett Blender-kall tar omtrent 110 s (målt): 50 s bygg og baking, 8 bilder à 5 til 9 s (Cycles på CPU, 960x540). `geo` hopper over baking, `nopreview` over bildene. Start aldri Blender uten `BLENDER_OK`, og alltid gjennom køen.

`kit.py` (geometri, UV, baking, eksport) og `sheet.py` (trykkark) er de samme filene som i `time_clock/`.

## Hva som kommer ut

<!--TABLE-->
| Fil | Trekanter LOD0 | LOD1 | Ytre mål fra pivot, min og maks (m, Blender x y z) | Spor |
|---|---|---|---|---|
| `SM_CalicheLift_ExitSignWall.fbx` | 628 | 218 | [-0.165, -0.07, -0.107] til [0.165, 0.0, 0.205] | `M_CalicheLift_ExitLight`, `M_ExitFace` |
| `SM_CalicheLift_ExitSignCeiling.fbx` | 804 | 280 | [-0.165, -0.0375, -0.262] til [0.165, 0.0375, 0.0] | `M_CalicheLift_ExitLight`, `M_ExitFace` |
| `SM_CalicheLift_ExitCombo.fbx` | 1824 | 638 | [-0.165, -0.1034, -0.1245] til [0.165, 0.0, 0.2225] | `M_CalicheLift_ExitLight`, `M_ExitFace`, `M_Pilot` |
| `SM_CalicheLift_EmergencyUnit.fbx` | 1890 | 661 | [-0.16, -0.1249, -0.095] til [0.1607, 0.0, 0.195] | `M_CalicheLift_ExitLight`, `M_Pilot` |
| `SM_CalicheLift_EmergencyHead.fbx` | 1496 | 523 | [-0.0618, -0.045, -0.008] til [0.0618, 0.039, 0.1198] | `M_CalicheLift_ExitLight`, `M_LampLens` |
| `SM_CalicheLift_ExitConduit.fbx` | 374 | 129 | [-0.0111, -0.0142, 0.0] til [0.034, 0.03, 0.5] | `M_CalicheLift_ExitLight` |
| **Sum** | **7016** | **2449** | | |

Kart: 2048 px, 1176 px/m på vanlige flater og opptil 2822 px/m på trykkflatene, UV-overlapp 0.0000, dekning 50 %.
<!--/TABLE-->

Tallene er lest tilbake fra de eksporterte FBX-ene (`out/exit_light_report.json`, `fbx`). Budsjettet er 12 000 trekanter i LOD0 for hele objektet.

Kart i `out/`: `T_CalicheLift_ExitLight_BC`, `_N` (OpenGL), `_N_DX` (grønn snudd, det importen bruker), `_R`, `_M`. Alle seks mesh deler settet.

## De seks delene

Akser i Blender: x er høyre sett forfra, veggen er planet y = 0, fronten vender mot -y, z er opp. Unreal får (x, -y, z): fronten vender mot +Y.

| Mesh | Hva | Pivot |
|---|---|---|
| `ExitSignWall` | EXIT-skilt for vegg, én side. Stålkasse 330 x 210 x 70 mm, sjablongplate med utskårne bokstaver (152 mm høye, 19 mm strek), rød spreder 1,5 mm bak plata, frostet lysspalte i bunnen, rørkobling og 100 mm rørstuss i toppen | Veggplanet, midt i kassen |
| `ExitSignCeiling` | Samme skilt med to sider, hengt i to korte stag under en dekkplate 300 x 75 x 22 mm | Himlingsplanet, midt på dekkplata. Kassens midte ligger 155 mm under |
| `ExitCombo` | Skilt og nødlys i ett: kasse 330 x 245 x 95 mm, testknapp og ladelampe nederst til høyre, to kuleledd på toppen | Veggplanet, midt i kassen |
| `EmergencyUnit` | Batterienhet: stålskap 320 x 190 x 115 mm, deksel med spalter, typeskilt, testknapp, ladelampe, to kuleledd på toppen, rørkobling | Veggplanet, midt i skapet |
| `EmergencyHead` | Lampehode (forseglet lampe, 124 mm): to per enhet, eget mesh | Kuleleddets sentrum. Lyser mot -y (Unreal +Y) |
| `ExitConduit` | Løst rørstykke 500 mm med kobling og ett klammer, til å forlenge stussen opp til himlingen | Rørets akse, nederst |

## Det koden trenger

Alt står også i `Config/Props/caliche_lift/exit_light.json`.

**Lys.** Tre egne materialspor: `M_ExitFace` (rød spreder og lysspalten), `M_LampLens` (glasset i hodene) og `M_Pilot` (ladelampa). Importoppskriften lager Emissive = BaseColor-teksturen x parameteren `EmissiveFactor`. Koden lager en MID og setter `EmissiveFactor`. Fargen ligger i teksturen, så faktoren skal være nøytral (k, k, k).

| Tilstand | `M_ExitFace` | `M_LampLens` | `M_Pilot` |
|---|---|---|---|
| Strøm på (vanlig natt) | 4 | 0 | 6 |
| Strømbrudd (batteri) | 4 | 40, varm hvit (1, 0.92, 0.78) | 0 |
| Helt død (batteriet tomt) | 0 | 0 | 0 |

Tallene er forslag fra forhåndsvisningen, ikke prøvd i motoren. `materials.json` står på «strøm på».

**Hodene.** Ett `EmergencyHead` per kule. Kulenes sentrum i enhetens ramme (Blender-meter): `EmergencyUnit` (±0.095, -0.0575, 0.125), `ExitCombo` (±0.110, -0.0475, 0.1525). Rett hodet mot `EmergencyRoute[i].Target` med yaw om Z og så pitch. Lyskjeglas kilde ligger 0,06 m foran pivot og 0,058 m over. Hold pitch mellom 15 grader opp og 55 ned og yaw innenfor ±70, ellers går hodet inn i huset.

**Høyder.** EXIT-skilt over en dør på 2,03 m: pivot 2,245 m over gulvet (underkant 2,14). `ExitCombo`: pivot 2,26 m, trenger 2,56 m vegg. `EmergencyUnit`: pivot 2,20 til 2,40 m. Takskiltet henger 0,262 m ned fra himlingen. Forslag per nødlys (L-01 til L-05 fra ROM.md) står i JSON-fila under `mounting`. De er ikke målt mot veggene.

**Rør.** Veggmodellene har en 100 mm stuss i toppen, 30 mm ut fra veggen. `ExitConduit` settes i stussens topp og skaleres i Z til himlingen. Det kan utelates.

**Kollisjon.** Ingen. Alt henger over hodehøyde.

**Stripebokser.** Ingen. Nødlysene i dag er kodekuber, ikke en del av stasjonsnettet. Delene settes bare inn i Night Shift bak `s47.look.GasModels.Emergency` (forslag til navn fra PLAN.md).

## Slitasje

* Gulnet kremhvit emalje, mørkt stål i kantene der malingen er slått av (kantmaske fra avrundingen, brutt opp av støy).
* Støv på alle flater som vender opp.
* Veggmaling dratt 7 til 15 mm inn på huset langs veggen, og langs himlingen på dekkplata. Bakt i BaseColor.
* Rustrenning under de nederste skruene, skitt som har rent fra bokstavhullene, fingre rundt testknappen og i hjørnene der pærene byttes.
* Rød spreder: to lysere felt der glødelampene sitter, døde insekter i bunnen. Gulnet lysspalte med flekker.
* Batterilapp «MAR 12 1982, NEXT DUE 1985» på enheten.

## Forhåndsvisninger

`out/preview/` (kopi i `preview/` her). Øyehøyde 1,6 m. Veggen, døra og taket i bildene er bare kulisser.

| Bilde | Viser |
|---|---|
| `front_4m.png` | Alle tre veggmodellene fra 4 m, strøm på |
| `trekvart_1m5.png` | Veggskiltet over døra og enheten fra 1,5 m |
| `naer_exit.png`, `naer_enhet.png`, `naer_kombi.png` | Nærbilder |
| `tak_dobbel.png` | Takskiltet med to sider |
| `slukket_naer.png` | Alt slukket i svakt lys |
| `stroembrudd_4m.png` | Strømbrudd: skiltene og hodene lyser |

## Svakt

* Liten tekst (typeskilt, advarsel) er ikke lesbar på nært hold: ett 2K-sett deles av seks mesh.
* Ventilasjonsspaltene på enheten er normalkart, ikke hull.
* Hodene har ingen synlig ledning.
* «Kantbelyst» i bestillingen er tolket som sjablongplate med rød spreder bak og lysspalte i bunnen. En kantbelyst akrylplate under en list er en annen armaturtype og er ikke laget.
* LOD1 er laget med Decimate og ikke sett på i bilde.
* Importskriptet er ikke kjørt.
