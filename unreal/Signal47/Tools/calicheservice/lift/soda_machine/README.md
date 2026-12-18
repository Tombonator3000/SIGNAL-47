# Brusautomaten ved kassevinduet (`soda_machine`)

Bølge 5 (8. desember 2026). Erstatter den flate røde boksen med plakaten «ICE COLD DRINKS 50¢» (`soda()` i `gas_station.py:641..656`, Toms bilde `play-20261208/tom/1-isboks-ute.jpg`) med en stående boksautomat fra 1970- og 80-tallet: lakkert stålskap, opplyst skiltplate, seks valgknapper, myntinnkast, returspak og returskål, sylinderlås, uttak med klaff, luftrist bak, hasp med hengelås. Merket er Toms eget oppdiktede FIZZ COLA (`gs_labels.py`).

Ikke importert og ikke koblet inn. Det gjør integrasjonsagenten. Bare Night Shift, bak bryter.

## Filer

| Fil | Innhold |
|---|---|
| `soda_spec.py` | Geometrien som tall (ren Python). Mål, pivot, deler, visninger. |
| `paint_soda.py` | Maler BC, N, N_DX, R og M (2048 px) i øyrommet. Kjøres i venv, ikke i Blender. Skriver også `layout.json`. |
| `lift_blender.py` | Blender-delen: mesh, FBX (LOD0, LOD1, UCX), forhåndsvisning (Cycles CPU), kontroll av FBX lest tilbake. |
| `build_soda_machine.py` | Ett kall for alt (maling + Blender). **Ikke kjørt**: jeg kjørte `paint_soda.py` og `lift_blender.py` hver for seg. |
| `liftkit.py`, `liftpaint.py`, `liftsoft.py`, `soft_preview.py` | Felles kode (avfasede bokser, øyer og pakking, maling, forhåndsvisning uten Blender). Samme filer ligger i `lift/ice_box/`. |
| `make_config.py` | Skriver `Config/Props/caliche_lift/soda_machine.json` fra spesifikasjonen og målte tall. |
| `materials.json` | To materialrader for `import_recipe.material()`. |
| `import_soda_machine.py` | Import til `/Game/CalicheService/Lift/SodaMachine` (mønster fra `import_doors.py`). **Ikke kjørt.** |
| `LICENSE.txt` | Opphav. Alt er eget arbeid, ingen filer utenfra. |
| `preview/*.png` | Sju forhåndsvisninger (Cycles CPU, 960 x 540, 96 prøver). |

Store utdata ligger utenfor Git i `~/scratch-bm/night-20261207/lift/soda_machine/out/`: fire FBX, fem PNG-kart, `layout.json`, `soda_machine.blend`, `build_report.json`, `paint_report.json`, `check_report.json`, `soft_report.json`, `sheet3.png` (kontaktark).

## Slik bygges den

```sh
V=~/scratch-bm/night-20261207/lift/cooler_wall/venv/bin/python
OUT=~/scratch-bm/night-20261207/lift/soda_machine/out
$V paint_soda.py $OUT                      # kart + layout.json, 6 s, ingen Blender
$V soft_preview.py soda_spec $OUT $OUT/soft  # valgfritt: bilder og kontroll uten Blender, 20 s
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py blender -b --factory-startup -P lift_blender.py -- soda_spec.py $OUT
$V make_config.py $OUT
```

Blender-kallet tok under ett minutt pluss køtid. Flere objekter kan kjedes i samme kall (`-- soda_spec.py UT1 ../ice_box/ice_spec.py UT2`).

**Viktig:** kartene må males før Blender-kallet, og `layout.json` må følge med. Pakkingen av øyene gjøres ett sted (i malerskriptet). I runde 2 pakket Blender på nytt med en annen numpy-utgave og fikk en annen avrunding, så isboksens skiltkasse fikk feil utsnitt av kartet. Endres geometrien uten ny maling, stopper `load_layout` med en feilmelding.

## Deler og mål (målt i FBX lest tilbake)

Akser i Blender: x er tre-X (front mot +x, ut på forplassen), y er minus tre-Z, z er opp. Etter `import_recipe.import_mesh` er Unreal-lokal (X, Y, Z) lik tre (X, Z, Y). Ingen rotasjon, skala 1.

| Del | Trekanter | LOD1 | Boks (m) | Pivot (tre-verden) |
|---|---|---|---|---|
| `SM_CalicheLift_SodaMachine` | 2 260 | 706 (31 %) | 0,862 x 1,013 x 1,972 | (7983.43, 5.135, 2076.5): midt i fotavtrykket |
| `SM_CalicheLift_SodaFlap` | 44 | 12 | 0,008 x 0,512 x 0,181 | (7983.812, 5.531, 2076.62): hengselaksen øverst |
| `UCX_SM_CalicheLift_SodaMachine_01` | 12 | | 0,83 x 0,98 x 1,96 | i skapets FBX |

Skapet er 0,96 m bredt, 0,82 m dypt med dør og 1,83 m høyt over beina; toppen ligger 1,862 m over pivot, 6,997 i tre-verden (dagens boks: 7,03, altså 3 cm lavere nå). Fotavtrykket er det samme som i dag innen 1,5 cm.

**Bakken heller.** Plata under automaten går fra 5,047 til 5,135 (9 cm). Pivot ligger på høyeste punkt. Sokkelen og de fire beina går 0,11 m under pivot, så automaten står i vater og beina synker ned i plata på oppsiden.

## Materialspor

| Spor | Hva |
|---|---|
| `M_CalicheLift_SodaMachine` | Hele automaten. Ett 2K-sett. |
| `M_SodaPanel` | Skiltplata og fronten på de seks valgknappene (62 trekanter). Samme kart. Emisjon er BC ganger `EmissiveFactor`; `materials.json` setter 1,6. Koden kan slå den av ved strømbrudd med `Props::ApplyLit`. |

NB: stasjonen har fra før et materiale som heter `M_SodaPanel` i `/Game/Free/Town/gas_station/Materials`. Det nye lages i `/Game/CalicheService/Lift/SodaMachine/Materials`. Samme navn, ulik mappe.

## Kart

`T_CalicheLift_SodaMachine_BC`, `_N` (OpenGL), `_N_DX` (DirectX, brukes av `materials.json`), `_R`, `_M`, alle 2048 px. 512 px/m på sidene, 768 på dørfront, skilt og valgsøyle, 358 på baksiden og toppen. 75 % av kartet er brukt. Ingen UV-overlapp (0 piksler i 1024-raster, alle fire mesh). AO er malt inn i BC som skygge rundt lister og plater.

Slitasjen har årsak: solbleking mest mot sør og oppover, rust som kryper opp fra foten, avskalling langs dørkantene, renner under lister, skruer og toppkanten, riper rundt myntinnkast, lås og uttak, sparkemerker på sparkeplata, caliche-støv nederst, fugleskitt og en rustring etter en boks på toppen, døde insekter nederst bak skiltplata, en sprekk i plata, én død pære (DR. PECOS-knappen).

Tekst (engelsk, kontrollert mot ordlista og «47»): Fizz, COLA, SINCE 1931, ICE COLD, DRINKS, 50¢, ICE COLD DRINKS, SERVE YOURSELF, MAKE SELECTION, FIZZ COLA, LIME RICKY, SUNNY ORANGE, DR. PECOS, OLD CORRAL, SOLD OUT, PUSH, PRICE, NICKELS, DIMES QUARTERS, COIN RETURN, FOR SERVICE CALL 555-0126, MACHINE EATS QUARTERS TELL THE CLERK, PROPERTY OF FIZZ BOTTLING CO. CALICHE, N.M., GO ROADRUNNERS CALICHE HIGH '86, NO REFUNDS SEE ATTENDANT, typeskilt bak (VENDOR MODEL V-64, 115 V 60 HZ 9.5 A, SERIAL 08612).

## Det integrasjonen må vite

- **Plassering:** `SetWorldLocation(S47Three::ToUE(7983.43, 5.135, 2076.5))`, `FRotator(0,0,0)`, skala 1. Plasser etter pivot, ikke med `Prop()`.
- **Klaffen:** egen komponent på `ToUE(7983.812, 5.531, 2076.62)`. Skyves inn med `FRotator(-Angle, 0, 0)`, 0 er lukket, 18 til 60 er åpen. Fortegnet er regnet, ikke prøvd i motoren: underkanten skal gå inn i automaten.
- **Stripe:** én boks i `soda_machine.json` (`strip`), tre-verden x 7982.99..7983.90, y 5.05..7.05, z 2075.97..2077.03, materialene `M_PaintRed`, `M_Galv`, `M_SodaPanel`, `M_SodaRedLit`, `M_Chrome`, `M_Black`. Samme radform som `counter.json` og `doors.json`. Veggen bak er `M_Stucco` og blir stående. Jeg har ikke kjørt stripepasset: tell flatene som tas, bare `soda()` skal treffes. Uten stripen står den nye automaten inni den gamle.
- **Stasjonen er felles** for Night Shift, Dead Air County og grunnspillet. Stripen gjelder bare `_Lift`-varianten som Night Shift bruker. Med bryteren på 0 skal den gamle boksen vises som før.
- **Merker** i JSON (tre-verden): skiltplatas senter og størrelse, de seks knappene med navn, myntinnkast, returskål, uttakets åpning, hengelåsen.
- **Kollisjon:** UCX-boksen ligger i skapets FBX. Importen bruker `combine_meshes`: sjekk at boksen blir kollisjon og ikke synlig mesh.
- **Normalkart:** `_N_DX`, `normal_strength` 1,0. Se grønnkanalen i skrålys etter import.
- **LOD1** er bygd fra samme spesifikasjon uten avfasinger, lameller og skruehoder, med samme UV og samme kart (ikke Decimate).
- **Bryter:** `s47.look.GasModels.SodaMachine` under `s47.look.GasModels`.

## Avvik fra briefen

1. **2 260 trekanter av 12 000.** Formen er en kasse; det som finnes av form (uttak med dybde, lister, knapper, lås, hasp, lameller) er modellert, resten ligger i kartene. Budsjettet kunne båret avrundede hjørner med flere segmenter og en ekte forsenket returskål.
2. **Malt, ikke bakt.** Kartene males direkte i UV-rommet med numpy. Normalkartet kommer fra et malt høydefelt (fuger, skruer, bulker, sprekker), ikke fra en høypoly-modell.
3. **Forhåndsvisning i Cycles CPU** (4 til 10 s per bilde), ikke Eevee.
4. **Ingen CC0-teksturer brukt.** Alt er prosedyrisk.
5. **Ingen strømledning.**
6. `run_qa.py` (kontaktark fra skillen) er ikke kjørt; `qa_check.py` er kjørt på FBX-ene lest tilbake.

## Kontroll

`check_report.json`: mål og trekanter som i tabellen, 0 overlappende UV-piksler, UV innenfor 0 til 1, to spor på skapet og ett på klaffen. `qa_check.py` (profil `game`): alle fire FBX består. Advarsler: 64 skjulte flatepar rygg mot rygg der lister møter hverandre (kan fjernes for å spare cirka 130 trekanter), og at laveste punkt ligger under z 0 (med vilje, se bakken). Første runde hadde fire sammenfallende trekantpar der haspens ledd møtte beslaget; rettet.

Tre rettingsrunder: (1) NaN i renningene gjorde halve kartet svart, pakkingen ble byttet til himmellinje (fra 448 til 512 px/m), SOLD OUT lå over merkenavnet; (2) sterkere bleking og rust, halvrunde dørlister, hasp og hengelås, skruehoder, skjult topp fjernet, z-kamp rettet; (3) felles `layout.json`, dypere bulker, klaffen i `uttak` på 18 grader.

## Forhåndsvisningene

Bildene er Blender, ikke spillet. Øyehøyde 1,55 m over pivot (cirka 1,6 m over plata).

- `front`: rett forfra på 4 m.
- `trekvart`: fra sørøst på 4 m, med sørsiden, hasp og klistremerker.
- `naer`: 1,5 m, valgsøylen, myntinnkast, lås og hengelås.
- `uttak`: uttaket med klaffen skjøvet 18 grader inn, lappen «MACHINE EATS QUARTERS».
- `nord`: nordsiden på nært hold.
- `bak`: baksiden med luftrist og typeskilt (uten vegg).
- `natt`: mørkt, bare skiltet og lysrøret under markisen.

## Det som fortsatt er svakt

- Silhuetten er en ren kasse. På 4 m bærer skiltet og fargene bildet, ikke formen.
- Bulkene synes nesten ikke i flatt dagslys (de er bare i normalkartet). Må dømmes i spillets skrålys.
- Sidene er store, rolige flater med én logo; på 1,5 m ser lakken malt ut, ikke fotografert.
- Skiltplata er helt flat, og emisjonen er jevn over hele plata (rørene bak er bare malt som lysere bånd). Lysstyrken 1,6 er gjettet og må stilles mot spillets eksponering.
- Den minste teksten (COIN RETURN, NICKELS) er 7 til 8 px høy og leses ikke; den ser bare ut som tekst.
- Knappene lyser like sterkt som skiltet fordi de deler spor.
- Ikke sett i Unreal: akser, klaffens fortegn, grønnkanalen, stripen og emisjonen er uprøvd.

QA: soda_machine  Resultat: SHIP WITH NOTES
Budsjett: 2 304 av 12 000 trekanter, ett 2K-sett, LOD1 31 %.  Vinkler: front, trekvart, nær, uttak, nord, bak, natt.
Blockers: ingen kjente.  Majors: ikke sett i Unreal.  Minors: kasseform, svake bulker, uleselig småtekst.
Test på nytt etter: import og første bilde `ute-isboks` med `s47.look.GasModels.SodaMachine` 0 og 1.
