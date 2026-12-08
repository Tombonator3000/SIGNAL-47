# Butikkfronten (`storefront`)

Bølge 6 (8. desember 2026). Tom: «… og et bedre vindu foran.» Dagens frontvindu er én stor rute i en slett, hvit ramme som ligger utenpå veggen. Dette settet er et aluminiums butikkfrontsystem fra 1970- og 80-tallet som står inne i den samme åpningen: fem fag, losholt med skiltmalte overlys, betalingsluke i midtfaget, blikkbeslag, foldet saksegitter, porttelefon, og tre tillegg ved inngangsdøra.

Ikke importert og ikke koblet inn. Det gjør integrasjonsagenten. Stasjonen er felles for alle modi, så byttet ligger bak bryter.

## Filer

| Fil | Innhold |
|---|---|
| `storefront_spec.py` | Geometrien som tall (ren Python): profiler, fag, luke, gitter, tillegg ved døra. |
| `paint_storefront.py` | Maler karmatlaset (BC, N, N_DX, R, M, 2048) og glasskartet (RGBA, 4096 x 2048), og skriver `meshes.json`. Kjøres i venv, ikke i Blender. |
| `lift2_blender.py` | Blender-delen: mesh fra `meshes.json`, FBX (LOD0 med UCX, LOD1), kontroll av FBX lest tilbake, forhåndsvisning i Toms stasjon med strip-boksene brukt. |
| `run_all.sh` | Ett kall for begge settene (maling, Blender gjennom køen, glød på nattbildene). |
| `soft_preview.py` | Forhåndsvisning uten Blender (z-buffer med teksturoppslag). Brukt mens køen var opptatt. |
| `post_bloom.py` | Glød rundt neon i nattbildene, og kopi til `preview/`. |
| `sfkit.py`, `sfpaint.py` | Felles kode. Samme filer ligger i `lift/neon_signs/`. |
| `strip.json` | Strip-boksene (står også i konfigfila). |
| `make_config.py` | Skriver `Config/Props/caliche_lift/storefront.json` fra spesifikasjonen og målte tall. |
| `materials.json` | To materialrader for `import_recipe.material()`. |
| `import_storefront.py` | Import til `/Game/CalicheService/Lift/StoreFront`. **Ikke kjørt.** |
| `LICENSE.txt` | Opphav. Alt er eget arbeid. |
| `preview/*.png` | Forhåndsvisninger (Eevee, 960 x 540), felles med `neon_signs`. |

Store utdata ligger utenfor Git i `~/scratch-bm/night-20261207/lift/storefront/out/`.

## Slik bygges den

```sh
cd unreal/Signal47/Tools/calicheservice/lift/storefront
./run_all.sh                       # maler begge settene, Blender gjennom q.py, glød, kopierer til preview/
V=~/scratch-bm/night-20261207/lift/cooler_wall/venv/bin/python
$V make_config.py ~/scratch-bm/night-20261207/lift/storefront/out
```

`run_all.sh build,check` hopper over forhåndsvisningene. `SKIP_PAINT=1` hopper over malingen.

## Åpningen og karmen (målt i Toms kilde)

Fra `gas_station.py`: `WZ0, WZ1, WY0, WY1 = 2070.7, 2075.3, F1 + 0.675, F1 + 2.425`, yttervegg `FX = -16.975`, innervegg `IX1 = -17.2`.

| | Mål |
|---|---|
| Åpningen | **4,600 x 1,750 m**. Tre-verden: Z 2070.7..2075.3, Y 6.0925..7.8425, veggflate X 7983.025, innervegg X 7982.8 (vegg 0,225 m) |
| Brystning og overkant | 0,647 m og 2,397 m over butikkgulvet (5.4455) |
| Ny karm, ytre mål | **4,600 x 1,750 m**: den står inne i åpningen, kant i kant med hullet. 8 mm fuge mot pussen på utsiden |
| Profil | 50 mm ansikt, 115 mm dyp: 30 mm foran veggflaten, 85 mm inn i åpningen (X 7982.94..7983.055). Glasset på X 7983.032 |
| Dagens karm | 4,80 x 1,95 m, lå utenpå veggen og sto 105 mm ut |

Pussen under den gamle karmen finnes i Toms mesh (veggen er skåret akkurat til åpningen), så det blir ikke hull der den gamle lå.

**Fagene** (fra nord, som er betrakterens venstre sett utenfra): glassbredder 0,85 / 0,875 / 0,85 (luka) / 0,875 / 0,85 m. Fagenes senter: Z 2074.825, 2073.9125, 2073.0, 2072.0875, 2071.175.

**Losholten** har underkant 1,39 m over åpningens bunn (Y 7.4825). Over den ligger fem overlys på 0,26 m med skiltmalerens tekst: GROCERIES, COLD DRINKS, NIGHT WINDOW, ICE & SNACKS, MOTOR OIL. Hovedrutene under er 1,34 m høye (Y 6.1425..7.4825).

**Siktregel:** nedre to tredeler av hovedrutene (Y 6.1425..7.036) er fri for skilt og malt tekst. Der ligger bare støv, falmet tilbudsskrift (alfa under 0,35) og håndavtrykk.

## Betalingsluka: slik møtes den og karmen

- Proxyen `gasWindow` og betjentens plass (x -17.4, z 2073) er urørt. Midtfaget er sentrert på Z 2073.0, akkurat som den gamle skyveruta.
- Midtfaget har ingen bunnprofil. En 6 mm terskelplate i rustfritt går gjennom karmen og ut i skålbrettet.
- Skålbrettet har **samme ytre mål og plass** som dagens brett: Z 2072.7..2073.3, ut til X 7983.225, Y 6.0575..6.1225. Bunnen ligger på Y 6.0925 som før.
- Luka er en heveramme, `SM_CalicheLift_StorePaySash` (0,84 x 0,55 m, eget mesh). Den skyves **rett opp 0,44 m** bak den faste ruta over. Lukket står den på sin pivot; åpen er pivot + 44 cm i UE-lokal Z. Fri lukeåpning: Z 2072.575..2073.425, Y 6.0985..6.6525.
- Porttelefon (PUSH TO TALK) på sprossen sør for luka, 0,755 m over åpningens bunn.
- NIGHT WINDOW-skiltet, RING BELL, ringeknappen og klokka på veggen (Z 2070.02..2070.48) står som før.

## Utenpå veggen

- **Saksegitter**, foldet. Toppskinne 5,00 m (Z 2070.5..2075.5, Y 7.8465..7.8985), der dagens karm hadde overstykket; GROCERY-bokstavene begynner høyere. To stabler på sju staver står på veggen ved siden av åpningen: Z 2070.523..2070.698 og 2075.302..2075.477. Hengelås på sørstabelen.
- **Blikkbeslag** fra karmens bunn og ut over betongbenken (som blir stående), delt ved skålbrettet.
- **Blindt overlys over døra**, `SM_CalicheLift_StoreDoorTransom`: 1,29 x 0,38 m bakmalt glass i aluminiumsramme på veggen rett over doors-settets karm, med dryppnese. Tekst: AIR CONDITIONED / COME IN • IT'S COOL INSIDE.
- **Sparkeplate og støtbøyler**, `SM_CalicheLift_StoreDoorGuard`: følger dørbladet (samme pivot og transform som `SM_CalicheLift_DoorFrontLeaf`). Sparkeplate i rustfritt på innsiden (0,025..0,245 m over gulvet), to bøyler på utsiden på 0,44 og 0,70 m.

Ikke bygget, med grunn: **markise/solskjerm** (Toms flate markise henger allerede 0,725 m ut rett over, underkant Y 8.80) og **rullegitterkasse** (ville dekket GROCERY-bokstavene; derfor saksegitter).

Naboene er fri: isboksen slutter på Z 2069.72, brusautomaten begynner på Z 2075.988.

## Deler og trekanter

| Del | LOD0 | LOD1 | Boks (m, x/y/z i Blender) | Pivot (tre-verden) | Spor | UCX |
|---|---|---|---|---|---|---|
| `SM_CalicheLift_StoreFront` | 4 188 | 1 034 (25 %) | 0,285 x 5,000 x 1,924 | (7983.025, 6.0925, 2073.0): midt nederst i åpningen, på veggflaten | `M_CalicheLift_StoreFront`, `M_StoreGlass` | 4 (vinduet, brettet, to gitterstabler) |
| `SM_CalicheLift_StorePaySash` | 146 | 66 | 0,033 x 0,840 x 0,550 | (7982.997, 6.0985, 2073.0): midt nederst på heveramma, lukket | `M_CalicheLift_StoreFront`, `M_StoreGlass` | 1 |
| `SM_CalicheLift_StoreDoorTransom` | 110 | 62 | 0,115 x 1,350 x 0,384 | (7983.0775, 5.4455, 2066.65): som `SM_CalicheLift_DoorFrontLeaf` | `M_CalicheLift_StoreFront` | 0 |
| `SM_CalicheLift_StoreDoorGuard` | 450 | 82 | 0,095 x 1,060 x 0,693 | (7983.0775, 5.4455, 2066.65): bladets transform | `M_CalicheLift_StoreFront` | 0 |
| **Sum** | **4 894** | **1 244** | | | | |

Trekanttallene er målt i FBX lest tilbake (`out/check_report.json`, `out/build_report.json`). Budsjett 12 000. LOD1 er bygd fra samme spesifikasjon uten avfasinger, skruer og gitterets sakser, med samme UV og samme kart.

Akser i Blender: x er tre-X (ut på forplassen), y er minus tre-Z, z er opp. Unreal-lokal (X, Y, Z) er tre (X, Z, Y). Ingen rotasjon, skala 1.

## Materialspor og kart

| Spor | Kart | Merknad |
|---|---|---|
| `M_CalicheLift_StoreFront` | `T_CalicheLift_StoreFront_{BC,N,N_DX,R,M}.png`, 2048, 520 px/m | Karm, beslag, gitter, brett, overlys, sparkeplate. Normalkartet i bruk er `_N_DX`. |
| `M_StoreGlass` | `T_CalicheLift_StoreGlass_BC.png`, 4096 x 2048 RGBA, 888 px/m | Ett plan per rute, tosidig, gjennomskinnelig. Alfa = det som ligger på glasset. |

Glasskartet er et **avvik fra «ett 2K-sett»**: skiltmalerens bokstaver er 7 til 11 cm høye og skal leses på 1,5 m. Kartet kan halveres uten andre endringer.

Liggende profiler deler øyer annethvert fag, de ytterste sprossene deler én øy, og gitterets staver og sakser deler hver sin. Det er med vilje (malte kart, ikke bakte).

## Strip

To bokser i `strip.json` og i konfigfila, samme radform som `counter.json` og `doors.json` (fjern flater med de oppgitte materialene der alle hjørner ligger i boksen):

| Hva | Materialer | Tre-verden |
|---|---|---|
| Gammel karm (fire bokser), ruta (begge sider), skyverammas tre lister, høyttaleren | `M_Alu`, `M_GlassNight`, `M_Chrome` | X 7983.02..7983.14, Y 5.9875..7.9475, Z 2070.595..2075.405 |
| Gammelt skuffebrett (to bokser) | `M_Galv` | X 7983.02..7983.23, Y 6.05..6.13, Z 2072.69..2073.31 |

Prøvd i forhåndsvisningen på Toms kilde (`out/strip_test.json`): boks 1 tar 55 flater, boks 2 tar 12. Ingenting annet i boksene har de oppgitte materialene; NIGHT WINDOW, RING BELL, klokka og betongbenken står igjen (se `ute_dag_gitter`).

Stripen må følge bryteren: med `s47.look.GasModels.StoreFront` 0 skal `Station` være urørt.

## Det integrasjonen må vite

1. Plasser hver del på `pivot_three_m` med `FRotator(0,0,0)`, ikke med `Prop()`.
2. `prepare_backyard.py` må få `("storefront", "StoreFront")` i `LIFT_PARTS` og lese strip-radene som for `counter`.
3. L-12 (`S47StationWindow.cpp`) gjør `M_GlassNight` halvspeilet om natta. Vindusruta er nå `M_StoreGlass`; legg det sporet til, ellers speiler bare dørglasset.
4. Gangkollisjonen i `town.json` er uendret. Meshets UCX: én boks for hele vinduet (også luka, som dagens rute), én for brettet, to for gitterstablene.
5. Neonskiltene i `neon_signs.json` henger i smyget bak karmen og forutsetter dette settet.
6. Dørdelene er ikke prøvd mot doors-settets blad i samme scene (se Svakt).

## Forhåndsvisninger

Eevee 960 x 540 i Toms stasjon (`gas_station.blend`) med strip-boksene brukt og begge settene på plass. Nattbildene har glød lagt på etterpå (`post_bloom.py`). Ikke spillet.

- `ute_dag_4m`, `ute_natt_4m`: rett forfra på 4 m, øyehøyde. Fem fag, overlysene med skiltmalerens tekst, saksegitteret foldet på begge sider, beslaget over betongbenken.
- `ute_dag_bred`, `ute_natt_bred`: skrått fra forplassen med døra og AIR CONDITIONED-overlyset.
- `ute_dag_1m5_luke`: 1,5 m fra betalingsluka: heveramma, terskelplata, porttelefonen, skålbrettet.
- `ute_natt_1m5_soer`, `ute_natt_1m5_nord`: 1,5 m fra sør- og nordfagene, med neonskiltene i smyget.
- `ute_dag_dor`: døra med klistremerkene og sparkeplata (Toms gamle dørblad, ikke doors-settet).
- `ute_dag_gitter`: gitterstabelen med hengelås, RING BELL og ringeknappen.
- `inne_dag_bak_disken`, `inne_natt_bak_disken`: betjentens utsikt. De nedre to tredelene av rutene er fri; teksten på overlysene leses speilvendt innenfra.
- `inne_natt_kunde_4m`, `inne_natt_kjol`, `inne_natt_prisliste`, `inne_natt_dor`, `inne_natt_klokke`: neonskiltene inne (se `neon_signs`).

## Svakt

- Ikke sett i Unreal. Akser, strip, glassets gjennomskinnelighet (BLEND_TRANSLUCENT med Lumen) og L-12-speilingen er uprøvd.
- Dørdelene (overlys, sparkeplate, bøyler) er bare vist mot Toms gamle dør, ikke mot doors-settets blad.
- Glasset er ett eget 4096 x 2048-kart (avvik fra ett 2K-sett); kan halveres.
- Håndavtrykkene i midtfaget er tydelige innenfra om natta; de kan dempes i `paint_storefront.py` om de stjeler blikket.
- Baksidene av tilbudsplakatene (hvite rektangler innenfra) er blanke papirflater.
- Saksegitteret er bare foldet; et utdratt gitter for stengt butikk finnes ikke.
- Kartene er malt (numpy), ikke bakt fra høypoly. Profilene har avfasing, men ingen ekte gummilister.

## Kontroll

Bygd på nytt 8. des 13:14 (FBX, kontroll og alle 16 bilder) etter at malingen var gjort om 12:00 uten nytt Blender-kall; `make_config.py` kjørt etterpå. `check_report.json`: alle åtte FBX lest tilbake med samme trekanttall, spor og mål som tabellen; UCX-boksene ligger i FBX-ene. Strip-prøven: 55 + 12 flater. Jeg har sett på alle 16 bildene. Rettet i denne runden: forhåndsvisningens materialer har baksidekulling som Unreal (klistremerkenes ryggpapir kjempet med forsiden), og importskriptet bruker felles `S47_LIFT_OUT`.
