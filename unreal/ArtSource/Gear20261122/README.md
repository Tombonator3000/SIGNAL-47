# Gear20261122: lykt, kopp, sigarett og lyskaster

**Status:** Kilde, bakte kart, FBX og målt tilbakelesing levert 22. november 2026, andre runde etter to kritikere samme kveld. Ikke importert i Unreal, ikke sett i spillet. **Gjelder:** GEAR-MODELS-20261115 (lykta, koppen og sigaretten er grunnformer i spillet) og lyskasterne i SAROs vaktlys (`S47Openings.cpp` `BuildFloods` på `claude/saro-progress-20261122`, i dag tegnet av bokser). **Sist kontrollert:** 22. november 2026.

Fire egne rekvisitter etter Codex' egne referanseark (helt pluss fire vinkler) i `~/scratch-bm/codex-art-20261122b/out/`: `ref_lantern.png`, `ref_cup.png`, `ref_cigarette.png` og `ref_floodlight.png`. All geometri og alle teksturer er egne og prosedyrale (bpy i Blender 5.2): ingen nedlastede modeller, bilder eller materialer, ingen merker, logoer eller lesbar tekst. Ingenting fra `~/Desktop/Gard-modeller-Blender` eller andre uttrukne modeller er brukt.

## Leveranse

Målt etter eksport (`readback.py`: FBX-en lest inn igjen i en tom scene, og filens egne tall; begge stemmer). Mål i cm som x × y × z i Blender; i Unreal blir y speilet (x, -y, z), størrelsene er de samme.

| Rekvisitt | Mesh | Mål (cm) | Trekanter | Slotter | UCX |
|---|---|---|---|---|---|
| Lykt | `SM_Lantern` | 12,11 × 11,70 × 26,00 (foten 12 cm, kroppen 9,9 cm høy, glasset 8,4 cm, lokket til 20,7, bøylen til 26,0) | 2906 (< 3000) | `Body`, `Globe`, `Bulb` | 1 |
| Kopp | `SM_Cup` | 10,72 × 8,03 × 8,50 (8,0 cm over den rullede kanten, hanken til x 6,70) | 3948 (< 4000) | `Body` | 2 |
| Sigarett | `SM_Cigarette` | 8,44 × 0,82 × 0,82 (filteret 2,7 cm, askestumpen ca. 5 mm) | 356 (< 400) | `Body`, `Ember` | 1 |
| Sigarettpakke | `SM_Cigarette_Pack` | 5,98 × 2,70 × 8,71 (pakken 5,5 × 2,2 × 8,6 cm, krøllet 3–5 mm, flappen til 8,7) | 2676 (< 3000) | `Body` | 1 |
| Lighter | `SM_Cigarette_Lighter` | 2,50 × 1,12 × 7,68 | 1120 (< 3000) | `Body` | 1 |
| Lyskaster | `SM_Floodlight` | 20,10 × 32,19 × 28,71 (x 0 til 20,1 ut fra veggen, y ±16,1, z -8,5 til 20,2) | 2946 (< 3000) | `Body`, `LampFace_01`, `LampFace_02` | 5 |

Pivot: lykta, koppen, pakken og lighteren i midten av bunnen (z 0). Lyskasteren i veggfestet: baksiden av veggplata er x 0, plata er sentrert på origo, lyset peker +X. Sigaretten i midten av filterenden, langs +X, med gløden i +X-enden. Lykta har bøylenavene på ±X og fronten mot -Y; koppen har hanken på +X og bulken foran til venstre (mot -X -Y); pakken har den avrevne fronten mot -Y og flappen på baksiden (+Y).

Koppen har fått 4000 trekanter som tak (var 3000): den holdes i hånda og ses på nært hold, og bulken trenger tett geometri (`blender-skills`: helterekvisitter 2k–8k).

Forhåndsvisninger (Eevee, 1024 px, nøytralt studiolys, fra FBX-en og de bakte kartene): `previews/lantern_34.png`, `cup_34.png`, `cigarette_34.png`, `flood_34.png` og kontaktarket `previews/contact_sheet.png` (Codex' ark til venstre, vårt render til høyre, med et lite innfelt bilde med emissive slotter på for lykta, sigaretten og lyskasteren). Lyskasteren ses nå fra 64 grader, så veggplata og armen synes, mot en lysere vegg.

## Andre runde (kritikk 22. november)

- **Lykt:** foten er en egen ring under et spor, kroppen er åttekantet og smalner 15 % fra foten (12,1 cm) til skulderen (10,2 cm), med hevede paneler og avrundede hjørneribber. Kroppen er 38 % av høyden (var 44 %), glasset 8,4 cm (var 6,7). Lokket er 10,3 cm (globen + 1 cm), skjørtet 2,2 cm høyt (var 3,2) med støtfangerperler oppe og nede, en grunn kuppel i stedet for en flat skive og en mørk pakning mot globen. Bøylen er 3 mm rund tråd (8 sider), en firkantet U som går klar av lokket. Fire stolper på 3,2 mm (var tre flate). Dekket inne er mørk plast, sokkelen skitten gulgrå keramikk, pæra klart glass (i `Globe`-sloten) med en liten glødetråd, ledninger og glassfot (`Bulb`). Slitasjen: sotbånd ved foten, mørkere og grumsete olivenbrun nederste tredjedel, avslitte lyse flekker på skulderen og lokkperlene, skår på ribbene, skitt i panel- og ribbefugene, støv på lokket, riper mest nede og på hjørnene, rust og skitt på bøylen.
- **Kopp:** sidene vider seg 2,5 grader ut, rullet fot og en rullet kant (3,2 mm) i koboltblått. Hanken er en flat stropp (9,6 × 3,8 mm, 16 sider) i en D med tydelig åpning, sveiset på med to ovale puter. Bulken er 4,2 mm dyp og skarp: bratt til venstre, lang skråning til høyre, to knekklinjer fra det dypeste punktet (i geometrien, veggen rundt er delt opp lokalt og holder minst 0,9 mm godstykkelse), med skarpe knekker og sprukket emalje rundt i normalkartet. Skår ned til svart grunnemalje og stål på foten (med rustringer), ved hanken, på kanten og et stort skår ved hanken; brun skitt og patina, sprekkene bare ved skårene (3–5 mm celler). Innvendig: gulvet lukket med ringer (ingen vifte av tynne trekanter), tre mørke kaffekanter med vasker under, mørk ringete flekk i bunnen. Ruhet: blanke slitte flater, matte skitne.
- **Sigarett:** askestump på ca. 5 mm med avfaset, filler ende, svidd og gulnet papir 1,5 cm bak glødelinja (i `Ember`-sloten, så gløden kan falle av inn i papiret), finere korkmønster og en knekk ved skjøten, søm, lett gulning og litt glans i papiret.
- **Pakke:** et 0,3 mm papirskall (ytterside, tynn revet kant, folie på innsiden) i stedet for en tykk boks, krøllet 3–5 mm i geometrien (de samme brettene skarpe i normalkartet, finere krøll bare i kartet), sider som synker inn, revet skrå front, en krøllet og revet flapp hengslet på bakpanelet, 15 filtertupper i åpningen, små kantradier (1,2 mm), smuss på kantene, to flekker med mørk rand.
- **Lighter:** kroppen smalner mot toppen og har avrundet bunn, en fuge mot hetta og en støpesøm på smalsidene; hetta er smalere oppover med avfaset ytre hjørne, et rundt hull, to avrundede spalter og en messingdyse oppå; tenningshjulet har avrundede flenser og et rillet midtparti; skrubb og skitt på kantene. Kartene er rystet (dither) før 8 bit, så fargen ikke får trappetrinn.
- **Lyskaster:** begge hodene peker ut langs +X (4 grader fra hverandre, 8 grader ned), runde bokser med kuppelformet bakside, en ribbe og en 6 mm kantring rundt pakning og glass; U-åk (15 mm stropp) med sekskantmuttere på dreiepunktene, en stolpe med mutter og en sokkel på boksen. Veggplate med to bolter og en tykk arm. Sensoren er 4 cm og fasettert. Malingen er grå over rødbrun grunning; den er borte på kanter og hjørner (målt på boksene, kantrillen på hodene), rundt festene og i noen flekker, med rustrenner fra toppkanten og skruene. Glasset er disig og gulnet med 4 mm ruter og mørkere kant. Hodene er 13,2 cm, 55 % av boksens bredde, som i arket (målt 53 %).

## Filer

I Git (denne mappa): byggeskriptene, denne README-en og forhåndsvisningene i `previews/`.

| Fil | Innhold |
|---|---|
| `gearlib.py` | Felles: meshbygger (dreiing, loft med lagret udeformert form, rør langs bane, bokser, en krok før trianguleringen) med UV-er i meter, nodehjelp for de prosedyrale kanalene, UV-atlas, baking, sammensetting av kartene (med dither), FBX-eksport, UCX-skrog. |
| `lantern.py`, `cup.py`, `cigarette.py`, `flood.py` | Hver rekvisitt: mål og profiler, bakematerialer (farge, ruhet, metall, høyde, emissiv) og hvilke eksportslotter de havner i. |
| `build.py` | Bygger, baker (Cycles) og eksporterer. `--no-bake` gir bare geometri, UV og FBX. |
| `readback.py` | Leser FBX-ene tilbake to ganger: Blenders importør og filens egne tall (enhet og råmål). |
| `preview.py` | Én 3/4-forhåndsvisning per rekvisitt i Eevee fra FBX-en og de bakte kartene. |
| `sheet.py` | Kontaktarket (referanse ved siden av renderet) og størrelsesgrensen på bildene som ligger i Git. Pillow, ingen Blender. |
| `import_rows.py` | Unreal-radene under som data, med en kontroll av at kildefilene finnes. |

Utenfor Git, i `~/Assets/gear-20261122/<Rekvisitt>/`: `SM_*.fbx` (med `UCX_`-skrogene), `<Rekvisitt>.blend` (bakematerialene ligger der med fake user, så grafene kan redigeres), `Textures/T_<Rekvisitt>_{BaseColor,Normal,ORM[,Emissive]}.png` og `build.json`. I `~/Assets/gear-20261122/`: `readback.json` og `previews/` (fulle bilder, lyst-opp-variantene og kontaktarket i full størrelse).

## Kjøring

```sh
cd unreal/ArtSource/Gear20261122
# baking og forhåndsvisning er Cycles/Eevee: gjennom motorkøen
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py /home/tom/.local/bin/blender -b --factory-startup -P build.py -- all
/home/tom/.local/bin/blender -b --factory-startup -P readback.py          # ingen rendering (men ikke mens en levering pakker)
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py /home/tom/.local/bin/blender -b --factory-startup -P preview.py -- all
/home/tom/stable-diffusion-webui-forge/venv/bin/python3 sheet.py           # trenger Pillow
python3 import_rows.py                                                     # kontrollerer kildefilene
```

## Eksport, mål og tilbakelesing

- **Mål:** 1 Blender-enhet = 1 m, Z opp. Alle mål er bygd inn i profilene i meter (ingen skalering i etterkant), og transformene er rene (posisjon 0, rotasjon 0, skala 1) når de eksporteres.
- **Pivot:** lykta og koppen i midten av bunnen (z 0); lyskasteren i veggfestet (baksiden av veggplata er x 0, plata sentrert på origo, lyset peker +X); sigaretten i midten av filterenden langs +X; pakken og lighteren i midten av bunnen.
- **Mesh:** triangulert før baking og eksport (samme trekanter som normalkartet er bakt mot), myke normaler med skarpe kanter over 42–60 grader, én UV-kanal (`UVMap`, 0–1, ingen overlapp), ingen LOD-er (små rekvisitter under 4k trekanter).
- **Kollisjon:** konvekse `UCX_<mesh>_NN` i samme FBX, med samme pivot. Lykta: en 12-kantet sylinder. Koppen: sylinder pluss hanken. Sigarett, pakke og lighter: én boks hver. Lyskasteren: veggplata, armen, boksen og ett skrog per lampehode.
- **FBX:** prosjektets målte løype fra `blender-skills` (SC02): `apply_unit_scale=True`, `apply_scale_options='FBX_SCALE_NONE'`, `axis_forward='-Y'`, `axis_up='Z'`, `bake_space_transform=False`, `add_leaf_bones=False`, bare meshobjekter. Den målte importen i Unreal blir (x, -y, z) i cm.
- **Tilbakelesing:** `readback.py` importerer hver FBX i en tom scene og måler, og leser filens egne tall: `UnitScaleFactor` 1,0 (cm per filenhet), Z opp, og hver modell med `Lcl Scaling` 100, `Lcl Rotation` (0, 0, 180) og aksene FrontAxis +Y og CoordAxis -X fra eksportørens akseomregning, og meterverdier i hjørnene, altså samme størrelse i cm som Blender-importen gir i meter ganger 100 (alle stemmer innen 0,01 cm). Begge deler står i `~/Assets/gear-20261122/readback.json`.

## Teksturer

Ett sett per rekvisitt i 2048 × 2048, bakt i Cycles fra de prosedyrale materialene (`build.py`): farge, ruhet, metall og emissiv som egne pass, normal fra høydekanalen (bump) i tangentrom, AO fra geometrien (avstand 2–4 cm). Sigarett, pakke og lighter deler ett sett, med samme tekseltetthet for alle tre (sigaretten er ikke lenger skalert opp i atlaset). Alle kart får trekantdither på ett 8-bitstrinn før lagring (fast frø), så glatte overganger ikke blir trapper; svart i emissivkartet kan derfor være opptil 1/255.

| Kart | Innhold | Fargerom |
|---|---|---|
| `T_<P>_BaseColor` | Farge med litt hulromssmuss fra AO-en | sRGB |
| `T_<P>_Normal` | Tangentrom, **DirectX** (grønn snudd for Unreal) | lineær |
| `T_<P>_ORM` | R ambient occlusion, G ruhet, B metall | lineær |
| `T_<P>_Emissive` | Glødens farge der det skal lyse (lyktas glødetråd, pæreglass og kuppel, gløden i sigaretten som faller av inn i papiret, lyskasterglassene), svart ellers | sRGB |

Slitasjen følger arkene og ligger der bruk setter den (kanter, hjørner, fester, fot, grep), ikke som jevn støy: se «Andre runde» over for hver rekvisitt.

## Unreal-import (Claude importerer)

Mål: `/Game/Gear20261122/<Rekvisitt>/`. Kildene ligger i `~/Assets/gear-20261122/<Rekvisitt>/`. Samme rader som data i `import_rows.py`.

**Teksturer:** `T_*_BaseColor` og `T_*_Emissive` sRGB, `TC_DEFAULT`. `T_*_Normal` `TC_NORMALMAP`, `flip_green_channel` av (er DirectX allerede). `T_*_ORM` lineær (sRGB av) og `TC_DEFAULT`, ikke `TC_MASKS`: masteren leser den som LinearColor, slik trailerparkens ruhetskart.

**Mesh (FBX):** statisk mesh, `combine_meshes`, ingen materialer eller teksturer fra fila, `auto_generate_collision` av (UCX-skrogene blir kollisjonen, `one_convex_hull_per_ucx`), `convert_scene` og `convert_scene_unit` på, `force_front_x_axis` av, ingen importrotasjon, importer normaler, ingen generert lightmap-UV. Kontroll etter import: målene over i cm, pivoten der den står over, og at lyskasteren peker +X i Unreal (veggen i x 0).

**Materialinstanser:** foreldre `/Game/Web/Base/M_Web_Lit_Opaque` (som trailerparkens), unntatt lyktekuppelen, som får den gjennomskinnelige tvillingen `M_Web_Lit_Trans` (samme parametere). Masteren leser en pakket ORM på glTF-vis: `RoughnessMap` G, `MetalnessMap` B og `AOMap` R, så samme `T_*_ORM` går inn i alle tre.

| Parameter | Verdi i alle instansene |
|---|---|
| Teksturer | `Map` = BaseColor, `NormalMap` = Normal, `RoughnessMap` = `MetalnessMap` = `AOMap` = ORM |
| Skalarer | `UseMap` 1, `MapIsLinear` 0, `UseRoughnessMap` 1, `Roughness` 1, `UseMetalnessMap` 1, `Metallic` 1, `AOIntensity` 1 |
| Bryter | `HasAOMap` på |
| Emissive slotter i tillegg | `EmissiveMap` = Emissive, `UseEmissiveMap` 1, `Emissive` = fargen under, `EmissivePower` som spillet styrer (0 = av, slik `S47Openings` gjør med vaktlysene) |

| Rekvisitt | Mesh | Slot → instans | Teksturer |
|---|---|---|---|
| Lantern | `SM_Lantern` | `Body` → `MI_Lantern_Body`; `Globe` (kuppelen og pæreglasset) → `MI_Lantern_Globe` (`M_Web_Lit_Trans`, `Opacity` 0,15, `Emissive` (1, 0,85, 0,62), `EmissivePower` 0); `Bulb` (glødetråden, ledningene og glassfoten) → `MI_Lantern_Bulb` (`Emissive` (1, 0,9, 0,75), `EmissivePower` 0) | `T_Lantern_BaseColor`, `_Normal`, `_ORM`, `_Emissive` |
| Cup | `SM_Cup` | `Body` → `MI_Cup_Body` | `T_Cup_BaseColor`, `_Normal`, `_ORM` |
| Cigarette | `SM_Cigarette` | `Body` (filter og papir) → `MI_Cigarette_Body`; `Ember` (de siste 1,5 cm svidd papir, glødelinja og asken) → `MI_Cigarette_Ember` (`Emissive` (1, 0,45, 0,15), `EmissivePower` 8: en tent sigarett gløder alltid; kartet holder papiret mørkt bortsett fra de siste millimeterne) | `T_Cigarette_BaseColor`, `_Normal`, `_ORM`, `_Emissive` |
| Cigarette | `SM_Cigarette_Pack` | `Body` → `MI_Cigarette_Body` | (samme sett) |
| Cigarette | `SM_Cigarette_Lighter` | `Body` → `MI_Cigarette_Body` | (samme sett) |
| Floodlight | `SM_Floodlight` | `Body` → `MI_Floodlight_Body`; `LampFace_01` (glasset på +Y i Blender, -Y i Unreal) → `MI_Floodlight_LampFace_01`; `LampFace_02` (det andre glasset) → `MI_Floodlight_LampFace_02` (begge `Emissive` (1, 0,92, 0,78), `EmissivePower` 0) | `T_Floodlight_BaseColor`, `_Normal`, `_ORM`, `_Emissive` |

`EmissivePower`-tallene er startverdier som må prøves i spillet. I dag setter `BuildFloods` en parameter som heter `Metalness`; masteren kaller den `Metallic`.

## Gjenstår

- Import i Unreal, måling av en kjent kant etter import og et blikk i spillet (en Blender-render er ikke en Unreal-kontroll).
- Koble modellene inn: gjenstandene i hånda (`S47HeldView`) og vaktlysene i `S47Openings.cpp` `BuildFloods` (lyspunktet foran hvert glass, glassenes `EmissivePower` når lyset slår seg på; hodene peker nå rett ut langs +X).
- Ny kritikkrunde på denne versjonen.
