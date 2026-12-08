# checkout_kit: utstyret på disktoppen

Modelløft A fra `MODEL-PLAN.md` (natt 7.–8. desember 2026). Fem egne mesh erstatter kubene på kassedisken i Caliche Night Shift. Alt bygges fra tall i `build_checkout_kit.py`; ingen eksterne modeller eller teksturer (se `LICENSE.txt`).

## Bygg

```sh
Q=~/.claude/skills/signal47-nattskift/scripts/q.py
python3 $Q blender -b --factory-startup -P build_checkout_kit.py -- UTMAPPE        # ca. 35 s
python3 $Q blender -b --factory-startup UTMAPPE/checkout_kit.blend -P preview.py -- preview
```

`build_checkout_kit.py -- UTMAPPE geo` hopper over bakingen. Skriptet måler selv ytre mål, pivot, trekanter og UV-overlapp, leser FBX-ene inn igjen og skriver `checkout_kit_report.json`. Avvik står i `problems`.

## Meshene

| Mesh | Ytre mål (cm, B x D x H) | Trekanter | Spor |
|---|---|---|---|
| `SM_CalicheLift_CheckoutPad` | 93 x 47 x 0,5 | 914 | `M_CalicheLift_Checkout` |
| `SM_CalicheLift_ScannerBeam` | 10,8 x 0,8 x 0,25 | 886 | `M_SodaRedLit` |
| `SM_CalicheLift_CardReader` | 23 x 16 x 4 | 1 104 | `M_CalicheLift_Checkout` |
| `SM_CalicheLift_CashierDisplay` | 23 x 8 x 16,5 | 1 000 | `M_CalicheLift_Checkout` |
| `SM_CalicheLift_SidearmTray` | 36 x 24 x 3 | 1 242 | `M_CalicheLift_Checkout` |

Sum 5 146 trekanter. Pivot nederst i midten av ytre mål. Ingen LOD1 og ingen kollisjon (briefen ber ikke om det, og `Prop()` bruker `NoCollision`).

- **Matta:** lakkert stålramme med 9 mm kant, innfelt ribbet gummimatte (ribber i normalkartet, 6 mm deling), skannervindu 14 x 10 med rustfri karm og glass i en brønn. Slitt trykk «CALICHE MOTOR SERVICE / THANK YOU - CALL AGAIN» vendt mot kunden, kafferingmerke, riper, skruer i ramma.
- **Strålen:** rød linse (halv kapsel med riller) som står på glasset i brønnen.
- **Kortleseren:** kile med skrått lokk (8,8°), V-formet sveipespor 2,2 cm bredt og 2,5 cm dypt, blank etikettplate, piler og to lysdioder i teksturen, gummiføtter, ledning ut bak og ned i en gjennomføring.
- **Displayet:** hus med innfelt mørkt glass mot betjenten og et mindre vindu mot kunden, luftespalter, vippeledd med bolter, stamme med ledning og klips, fotplate med skruer.
- **Brettet:** 1,2 mm stålplate med omlagt kant, nagler i hjørnelaskene, gummiføtter og grønn filt i bunnen.

## Teksturer

Ett felles 2K-sett, 1024 px/m, bakt med Cycles på CPU fra prosedyrematerialer: `T_CalicheLift_Checkout_BC` (sRGB, AO bakt inn), `_N` (OpenGL +Y), `_N_DX` (samme kart med grønn snudd, for `import_recipe.material()`), `_R`, `_M`. Atlaset er bare omtrent 20 % dekket ved denne tettheten.

## Akser og innkobling

Blender x = høyre sett fra betjenten, y = mot kunden, z = opp. Unreal får (x, -y, z) gjennom `import_recipe.import_mesh`. Plassering og hva hvert mesh erstatter står i `Config/Props/caliche_lift/checkout_kit.json` (`meshes` og `integrator_checklist`). Dette må integratoren gjøre:

1. **Strålen:** senk den fra +0,015 til +0,0015 over mattas bunn. Matta er nå 0,5 cm høy i alt (før 1,45 cm), så på gammel høyde svever strålen 1 cm.
2. **Etiketten «SLIDE ID»:** lokket heller 8,8°, lavest mot betjenten. Flytt TextRender til offset (0, 0,0285, 0,045) fra `Base` og bruk rotator (81,2, 90, 0). Rotatoren er regnet, ikke prøvd i motoren. Uten endring svever teksten 0,2 til 1,9 cm.
3. **Skinnekuben:** dropp `Rail`-kuben i `ReaderParts`. Sporet er en del av lesermeshet.
4. **Pistolen:** brettet er et ekte brett med filt på 0,46 cm. Senk pistolen fra 6,437 til brettets bunn + 0,0048, ellers svever den 2,7 cm.
5. **Brettet:** i dag står det 2,5 cm inn over mattas venstre kant og 0,95 cm over disken. Flytt bare meshet 3 cm mot -x og sett det på disken. `SidearmMark` flyttes ikke.
6. **Displayet:** ett mesh erstatter `Stem` og `Screen`. Bunn på `Sign - (0, 0,105, 0)`, extent {23, 8, 16,5}. `TillAmountText` står uendret.
7. **Diskhøyde:** dagens kall står på ShopFloor+0,959 til +0,960 (ca. 6,405). Planens nye disk har overkant 6,3955. Følger disk B planen, må alle bunner ned ca. 1 cm.
8. **Normalkart:** `materials.json` peker på `_N_DX` fordi `import_recipe.material()` venter DirectX-normaler, og setter `normal_strength` 1,0 fordi oppskriftens standard er 0,2. Kontroller grønnkanalen i skrålys etter import.
9. **Teksturnavn i Unreal:** `material()` navngir dem `T_M_CalicheLift_Checkout_base_color`, `_normal`, `_roughness` og `_metallic`, ikke planens `T_CalicheLift_Checkout_BC/N/R/M`.
10. **Materialer:** `Prop()` må ikke overstyre materialet på lift-meshene. Strålen beholder `M_SodaRedLit`.

Trykket tekst i teksturene: «CALICHE MOTOR SERVICE», «THANK YOU - CALL AGAIN» og typeskiltet «CMS-86». Kontrollert mot prosjektets forbudte ord og sifre.

`import_checkout_kit.py` er skrevet etter `import_recipe`, men er ikke kjørt i motoren.

## Kontroll

`preview/*.png` er Cycles-bilder i spillets oppstilling (tekstene der er stedfortredere for TextRender). `preview/checkout_kit_report.json` er skriptets egen målerapport; `preview/qa_checkout_kit.json` og `qa_checkout_kit_review.png` er fra `blender-skills/scripts/run_qa.py`.
