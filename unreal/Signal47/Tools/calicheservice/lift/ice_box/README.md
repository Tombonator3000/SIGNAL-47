# Isboksen på frontveggen (`ice_box`)

Bølge 5 (8. desember 2026). Nytt objekt: den klassiske utendørs fryseboksen for poseis med to skrå, isolerte dører, skiltkasse på toppen, kompressorrist nederst, termometer, avløpsrør, rim inne og en stabel isposer. Oppdiktet merke BLUE NORTHER ICE CO. («Party Ice», 8 LB BAG 89¢, BLOCK 69¢).

Ikke importert og ikke koblet inn. Det gjør integrasjonsagenten. Bare Night Shift, bak bryter. Ingenting fjernes fra stasjonen.

## Filer

| Fil | Innhold |
|---|---|
| `ice_spec.py` | Geometrien som tall (ren Python). Mål, pivot, hengselakser, poselag, visninger. |
| `paint_ice.py` | Maler BC, N, N_DX, R og M (2048 px) i øyrommet. Kjøres i venv, ikke i Blender. Skriver også `layout.json`. |
| `lift_blender.py` | Blender-delen: mesh, FBX (LOD0, LOD1, UCX), forhåndsvisning (Cycles CPU), kontroll av FBX lest tilbake. |
| `build_ice_box.py` | Ett kall for alt (maling + Blender). **Ikke kjørt**: jeg kjørte `paint_ice.py` og `lift_blender.py` hver for seg. |
| `liftkit.py`, `liftpaint.py`, `liftsoft.py`, `soft_preview.py` | Felles kode. Samme filer ligger i `lift/soda_machine/`. |
| `make_config.py` | Skriver `Config/Props/caliche_lift/ice_box.json` fra spesifikasjonen og målte tall. |
| `materials.json` | Én materialrad for `import_recipe.material()`. |
| `import_ice_box.py` | Import til `/Game/CalicheService/Lift/IceBox` (mønster fra `import_doors.py`). **Ikke kjørt.** |
| `LICENSE.txt` | Opphav. Alt er eget arbeid, ingen filer utenfra. |
| `preview/*.png` | Åtte forhåndsvisninger (Cycles CPU, 960 x 540, 96 prøver). |

Store utdata ligger utenfor Git i `~/scratch-bm/night-20261207/lift/ice_box/out/`: ti FBX, fem PNG-kart, `layout.json`, `ice_box.blend`, `build_report.json`, `paint_report.json`, `check_report.json`, `soft_report.json`, `sheet4.png` (kontaktark).

## Slik bygges den

```sh
V=~/scratch-bm/night-20261207/lift/cooler_wall/venv/bin/python
OUT=~/scratch-bm/night-20261207/lift/ice_box/out
$V paint_ice.py $OUT                       # kart + layout.json, ingen Blender
$V soft_preview.py ice_spec $OUT $OUT/soft   # valgfritt: bilder og kontroll uten Blender
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py blender -b --factory-startup -P lift_blender.py -- ice_spec.py $OUT
$V make_config.py $OUT
```

Kartene må males før Blender-kallet, og `layout.json` må følge med (pakkingen av øyene gjøres bare i malerskriptet; se `soda_machine/README.md`).

## Plassering (forslag)

Pivot i tre-verden **(7983.41, 4.78, 2069.0)**, `FRotator(0,0,0)`, skala 1. Boksen står mot frontveggen (tre X 7983.0) mellom trappa til inngangsdøra og ringeknappen ved nattluka, 2 cm fra veggen. Den dekker X 7983.00..7983.82, Z 2068.315..2069.685 (avløpsrøret til 2069.72) og Y 4.66..6.60.

Hvorfor her:
- Trappa slutter på Z 2068.1 (21 cm klaring). Skiltet NIGHT WINDOW og ringeknappen ligger på Z 2070.02..2070.48 (30 cm klaring, knappen nås fra siden). Nattluka begynner på Z 2070.6.
- Kundenes punkt `DoorOutside` (7984.8, 2067.2) ligger 1,0 m øst for boksens front og sør for den. Skadedyrbanen (7985.12, 2068.65) og betrakterplassen (7985.4, 2070.4) ligger 1,3 og 1,6 m fra fronten. Rutene i `S47MidnightLink` går langs X 7986.97.
- Lysrøret under markisen (Z 2068.9) henger rett over, så boksen er lyst om natta uten nytt lys.

Ikke målt i spillet. Dørene trenger 0,65 m fri plass foran når de svinger ut (til X 7984.45). Se at den lokale som står ved inngangsdøra ikke går gjennom boksen. Passer plassen ikke, står et alternativ i JSON (`placement.alternative`, sør for trappa ved avisboksen; bakkehøyden må da leses på nytt).

**Bakken heller.** Plata under boksen går fra 4,68 til 4,78 (10 cm). Pivot ligger på høyeste punkt; sokkel og bein går 0,12 m under pivot.

## Deler og mål (målt i FBX lest tilbake)

Akser i Blender: x er tre-X (front mot +x), y er minus tre-Z, z er opp. Unreal-lokal (X, Y, Z) er tre (X, Z, Y).

| Del | Trekanter | LOD1 | Boks (m) | Pivot (tre-verden) |
|---|---|---|---|---|
| `SM_CalicheLift_IceBox` | 822 | 312 | 0,817 x 1,405 x 1,94 | (7983.41, 4.78, 2069.0): midt i fotavtrykket |
| `SM_CalicheLift_IceDoorL` | 352 | 144 | 0,333 x 0,653 x 0,714 | (7983.8107, 5.653, 2069.652): nederst på hengselaksen |
| `SM_CalicheLift_IceDoorR` | 352 | 144 | 0,333 x 0,653 x 0,714 | (7983.8107, 5.653, 2068.348): nederst på hengselaksen |
| `SM_CalicheLift_IceBags` | 3 920 | 1 160 | 0,579 x 1,324 x 0,273 | som skapet |
| `SM_CalicheLift_IceBag` | 392 | 116 | 0,387 x 0,464 x 0,103 | midt under posen (løs rekvisitt) |
| `UCX_SM_CalicheLift_IceBox_01..03` | 36 | | tre bokser | i skapets FBX |

Samlet 5 838 trekanter (LOD1 1 876, 32 %). Skapet er 1,37 m bredt, 0,78 m dypt og 1,60 m høyt, skiltkassa går til 1,82 m. Fronten er loddrett til 0,82 m og skrår så 22 grader bakover. Fryserommet er modellert (gulv 0,62 m over pivot, 1,26 m bredt), så dørene kan åpnes mot et ekte rom.

«L» er betrakterens venstre når han står foran boksen: mot nord, større tre-Z, mot nattluka.

## Dørene

Hver dør er eget mesh med pivot nederst på hengselaksen i ytterkanten. Aksen følger skråflaten: Unreal-lokal retning **(-0.3796, 0, 0.9252)**.

- Lukket: samme rotasjon som skapet, plassert på sin pivot.
- Åpen: `SetWorldLocationAndRotation(ToUE(pivot), FQuat(FVector(-0.3796, 0, 0.9252), FMath::DegreesToRadians(Sign * Angle)))`, `Angle` 0 til 105. `Sign` er +1 for `IceDoorL` og -1 for `IceDoorR`.
- Fortegnet er regnet om fra Blender (y er speilet), ikke prøvd i motoren. Riktig er når dørene svinger ut og fra hverandre, som i `preview/aapen.png`. Går de inn i skapet, bytt fortegn på begge.

Dørbladet er 5,2 cm tykt med pakning mot karmen, bøylehåndtak ved midten og to hengsler. Innsiden er rimet.

## Posene

`IceBags` er ti poser stablet i fryserommet (fire i bunnen, tre og én oppå, to på høykant mot bakveggen), plassert på samme transform som skapet. `IceBag` er én løs pose med pivot midt under, til å bære eller legge på disken. Alle poser deler ett trykk, så UV-ene ligger med vilje oppå hverandre (11 680 piksler i kontrollen for `IceBags`; ingen andre mesh overlapper). Skjul `IceBags` når boksen skal være tom.

## Kart

`T_CalicheLift_IceBox_BC`, `_N` (OpenGL), `_N_DX` (DirectX, brukes av `materials.json`), `_R`, `_M`, alle 2048 px, ett materiale `M_CalicheLift_IceBox` på alle fem mesh. 504 px/m på front, sider og poser, 605 på dører og skiltkasse, 302 i fryserommet og på toppen, 252 på baksiden. 80 % av kartet er brukt.

Slitasjen har årsak: smeltevann og kondens renner fra dørenes underkant nedover fronten (kalkrenner og rust), rust under hengslene og ved foten, rim som kryper ut langs dørenes underkant, tykt rim inne og mest oppe og bak, frosset smeltevann og skitt på gulvet, håndfett og riper ved håndtakene, solbleking mot sør og på toppen, caliche-støv nederst, fugleskitt på toppen, rustrenne under avløpsrøret på nordsiden, dugg bak termometerglasset.

Tekst (engelsk, kontrollert mot ordlista og «47»): ICE, CRUSHED, BLOCK, BLUE NORTHER, Party Ice, PARTY ICE, COLD AS A WELL DIGGER'S LUNCH, 8 LB BAG 89¢, BLOCK 69¢, PAY INSIDE FIRST, KEEP DOOR CLOSED, BLUE NORTHER ICE CO., CRUSHED · BLOCK, NET WT 8 LBS, CALICHE, N.M., °F.

## Det integrasjonen må vite

- **Ingen stripe.** `strip` er tom. Med bryteren på 0 finnes ikke boksen, og stasjonen er urørt i alle modi.
- **Bryter:** `s47.look.GasModels.IceBox` under `s47.look.GasModels`.
- **Plasser etter pivot**, ikke med `Prop()`. Fem komponenter: skap, to dører, posestabel, løs pose (valgfri).
- **Kollisjon:** tre UCX-bokser i skapets FBX (nedre del med sokkel, øvre bakdel, ett trinn for skråflaten). Dørene har ingen. Importen bruker `combine_meshes`: sjekk at boksene blir kollisjon.
- **Merker** i JSON (tre-verden): begge håndtak, fryserommets boks, toppen av posestabelen, termometeret, skiltkassa.
- **Skiltkassa lyser ikke.** Den er malt blikk. Skal den lyse, må flaten få eget spor.
- **Normalkart:** `_N_DX`, `normal_strength` 1,0. Se grønnkanalen i skrålys.
- **LOD1** er bygd fra samme spesifikasjon uten avfasinger og ristlameller og med grovere poser, samme UV og kart.

## Avvik fra briefen

1. **Skapet har 822 trekanter.** Formen er en kasse med skrå front; det som har form (åpninger med karm, fryserom, rist, håndtak, hengsler) er modellert. Posene tar 3 920 fordi de er det eneste myke.
2. **Dørene er sidehengslet** med aksen langs skråflaten, ikke topphengslet. Koden må derfor bruke en akse, ikke en ren pitch.
3. **Tetthet 504 px/m, ikke 512**, fordi fryserommet deler 2K-settet.
4. **Malt, ikke bakt**, og forhåndsvisning i Cycles CPU, som for `soda_machine`.
5. **Ingen CC0-teksturer brukt.** `run_qa.py` er ikke kjørt; `qa_check.py` er kjørt på FBX-ene lest tilbake.

## Kontroll

`check_report.json`: mål og trekanter som i tabellen, UV innenfor 0 til 1, ett spor per mesh, 0 overlappende UV-piksler utenom posestabelen. `qa_check.py` (profil `game`): alle ti FBX består. Advarsler: skjulte flatepar rygg mot rygg (44 i skapet), UV-overlapp på posene (med vilje) og laveste punkt under z 0 (med vilje).

Fire runder: (1) uten Blender: snøen spiste bokstavene, rista var en hvit plate, gulvet lå for lavt, en pose svevde, pakningen viste baksider; (2) første Blender-bilder: skiltkassa og hengslene fikk feil utsnitt av kartet fordi Blender pakket øyene annerledes enn malerskriptet, og posens hjørner ble svarte der over- og undersiden lå oppå hverandre; (3) felles `layout.json` og en 8 mm sveisekant rundt posen; (4) kanten fikk egen UV-flate (kontrollen meldte flater uten UV-areal).

## Forhåndsvisningene

Bildene er Blender, ikke spillet. Øyehøyde 1,55 m over pivot.

- `front`: rett forfra på 4 m.
- `trekvart`: fra sørøst på 4 m, med den løse posen på bakken.
- `naer`: 1,8 m, dørene, håndtakene, prisene, termometeret.
- `aapen`: begge dører på 105 grader, fryserommet med rim og posestabelen.
- `nord`: nordsiden.
- `pose`: den løse posen på nært hold.
- `bak`: baksiden med koblingsboks (uten vegg).
- `natt`: mørkt, høyre dør åpen, lysrøret under markisen rett over.

## Det som fortsatt er svakt

- Posene er flate puter med trykk. De har ingen knyttet hals, og isbitene er bare et mønster i kartet. På 1,5 m gjennom åpen dør holder det; i hånda vil den løse posen se enkel ut.
- Snøen på de store bokstavene er hakkete og leses mer som avskallet maling enn snø.
- Skapets hjørner har én avfasing (6 mm) og ingen kantlister. Silhuetten er hard.
- Rimet er malt hvitt på flatene. Det har ingen tykkelse og ingen istapper som geometri.
- Fronten er svært ren og hvit i dagslys; rennene er svake på 4 m.
- Rista er lameller foran en svart flate, ikke en ekte åpning med kompressor bak.
- Baksiden er nesten tom (den står mot veggen).
- Ikke sett i Unreal: akser, dørenes fortegn, grønnkanalen og plasseringen er uprøvd.

QA: ice_box  Resultat: SHIP WITH NOTES
Budsjett: 5 838 av 12 000 trekanter, ett 2K-sett, LOD1 32 %.  Vinkler: front, trekvart, nær, åpen, nord, pose, bak, natt.
Blockers: ingen kjente.  Majors: ikke sett i Unreal; plasseringen er et forslag som må gås i spillet.  Minors: enkle poser, hakkete snø, harde hjørner.
Test på nytt etter: import, dørene åpnet i spillet, og et bilde fra inngangsdøra mot nattluka med `s47.look.GasModels.IceBox` 0 og 1.
