# Gear20261122: lykt, kopp, sigarett og lyskaster

**Status:** Kilde, bakte kart, FBX og målt tilbakelesing levert 22. november 2026. Ikke importert i Unreal, ikke sett i spillet. **Gjelder:** GEAR-MODELS-20261115 (lykta, koppen og sigaretten er grunnformer i spillet) og lyskasterne i SAROs vaktlys (`S47Openings.cpp` `BuildFloods` på `claude/saro-progress-20261122`, i dag tegnet av bokser). **Sist kontrollert:** 22. november 2026.

Fire egne rekvisitter etter Codex' egne referanseark (helt pluss fire vinkler) i `~/scratch-bm/codex-art-20261122b/out/`: `ref_lantern.png`, `ref_cup.png`, `ref_cigarette.png` og `ref_floodlight.png`. All geometri og alle teksturer er egne og prosedyrale (bpy i Blender 5.2): ingen nedlastede modeller, bilder eller materialer, ingen merker, logoer eller lesbar tekst. Ingenting fra `~/Desktop/Gard-modeller-Blender` eller andre uttrukne modeller er brukt.

## Leveranse

Målt etter eksport (`readback.py`: FBX-en lest inn igjen i en tom scene, og filens egne tall; begge stemmer). Mål i cm som x × y × z i Blender; i Unreal blir y speilet (x, -y, z), størrelsene er de samme.

| Rekvisitt | Mesh | Mål (cm) | Trekanter | Slotter | UCX |
|---|---|---|---|---|---|
| Lykt | `SM_Lantern` | 13,66 × 12,00 × 26,00 (12 cm fot, 21,3 cm kropp, bøylen til 26,0) | 2184 (< 3000) | `Body`, `Globe`, `Bulb` | 1 |
| Kopp | `SM_Cup` | 11,13 × 8,00 × 8,50 (8,0 cm over kanten, hanken til x 7,13) | 2580 (< 3000) | `Body` | 2 |
| Sigarett | `SM_Cigarette` | 8,41 × 0,80 × 0,80 | 284 (< 400) | `Body`, `Ember` | 1 |
| Sigarettpakke | `SM_Cigarette_Pack` | 5,58 × 2,91 × 9,15 (pakken 5,5 × 2,2 × 8,6 cm, krøllet, den avrevne bakkanten til 9,2) | 664 (< 3000) | `Body` | 1 |
| Lighter | `SM_Cigarette_Lighter` | 2,50 × 1,12 × 7,70 | 320 (< 3000) | `Body` | 1 |
| Lyskaster | `SM_Floodlight` | 22,55 × 38,18 × 29,04 (x 0 til 22,6 ut fra veggen, y ±19,1, z -8,8 til 20,2) | 2042 (< 3000) | `Body`, `LampFace_01`, `LampFace_02` | 5 |

Pivot: lykta, koppen, pakken og lighteren i midten av bunnen (z 0). Lyskasteren i veggfestet: baksiden av veggplata er x 0, plata er sentrert på origo, lyset peker +X. Sigaretten i midten av filterenden, langs +X, med gløden i +X-enden. Lykta har bøylenavene på ±X og fronten mot -Y; koppen har hanken på +X og bulken foran til venstre (mot -X -Y).

Forhåndsvisninger (Eevee, 1024 px, nøytralt studiolys, fra FBX-en og de bakte kartene): `previews/lantern_34.png`, `cup_34.png`, `cigarette_34.png`, `flood_34.png` og kontaktarket `previews/contact_sheet.png` (Codex' ark til venstre, vårt render til høyre, med et lite innfelt bilde med emissive slotter på for lykta, sigaretten og lyskasteren).

## Filer

I Git (denne mappa): byggeskriptene, denne README-en og forhåndsvisningene i `previews/`.

| Fil | Innhold |
|---|---|
| `gearlib.py` | Felles: meshbygger (dreiing, loft, rør langs bane, bokser) med UV-er i meter, nodehjelp for de prosedyrale kanalene, UV-atlas, baking, sammensetting av kartene, FBX-eksport, UCX-skrog. |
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
# baking er Cycles: gjennom motorkøen
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py /home/tom/.local/bin/blender -b --factory-startup -P build.py -- all
/home/tom/.local/bin/blender -b --factory-startup -P readback.py          # ingen rendering
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py /home/tom/.local/bin/blender -b --factory-startup -P preview.py -- all
/home/tom/stable-diffusion-webui-forge/venv/bin/python3 sheet.py           # trenger Pillow
python3 import_rows.py                                                     # kontrollerer kildefilene
```

## Eksport, mål og tilbakelesing

- **Mål:** 1 Blender-enhet = 1 m, Z opp. Alle mål er bygd inn i profilene i meter (ingen skalering i etterkant), og transformene er rene (posisjon 0, rotasjon 0, skala 1) når de eksporteres.
- **Pivot:** lykta og koppen i midten av bunnen (z 0); lyskasteren i veggfestet (baksiden av veggplata er x 0, plata sentrert på origo, lyset peker +X); sigaretten i midten av filterenden langs +X; pakken og lighteren i midten av bunnen.
- **Mesh:** triangulert før baking og eksport (samme trekanter som normalkartet er bakt mot), myke normaler med skarpe kanter over 40–55 grader, én UV-kanal (`UVMap`, 0–1, ingen overlapp), ingen LOD-er (små rekvisitter under 3k trekanter).
- **Kollisjon:** konvekse `UCX_<mesh>_NN` i samme FBX, med samme pivot. Lykta: en 12-kantet sylinder. Koppen: sylinder pluss hanken. Sigarett, pakke og lighter: én boks hver. Lyskasteren: veggplata, armen, boksen og ett skrog per lampehode.
- **FBX:** prosjektets målte løype fra `blender-skills` (SC02): `apply_unit_scale=True`, `apply_scale_options='FBX_SCALE_NONE'`, `axis_forward='-Y'`, `axis_up='Z'`, `bake_space_transform=False`, `add_leaf_bones=False`, bare meshobjekter. Den målte importen i Unreal blir (x, -y, z) i cm.
- **Tilbakelesing:** `readback.py` importerer hver FBX i en tom scene og måler, og leser filens egne tall: `UnitScaleFactor` 1,0 (cm per filenhet), Z opp, og hver modell med `Lcl Scaling` 100, `Lcl Rotation` (0, 0, 180) og aksene FrontAxis +Y og CoordAxis -X fra eksportørens akseomregning, og meterverdier i hjørnene, altså samme størrelse i cm som Blender-importen gir i meter ganger 100 (alle stemmer innen 0,01 cm). Begge deler står i `~/Assets/gear-20261122/readback.json`.

## Teksturer

Ett sett per rekvisitt i 2048 × 2048, bakt i Cycles fra de prosedyrale materialene (`build.py`): farge, ruhet, metall og emissiv som egne pass, normal fra høydekanalen (bump) i tangentrom, AO fra geometrien (avstand 2–4 cm). Sigarett, pakke og lighter deler ett sett.

| Kart | Innhold | Fargerom |
|---|---|---|
| `T_<P>_BaseColor` | Farge med litt hulromssmuss fra AO-en | sRGB |
| `T_<P>_Normal` | Tangentrom, **DirectX** (grønn snudd for Unreal) | lineær |
| `T_<P>_ORM` | R ambient occlusion, G ruhet, B metall | lineær |
| `T_<P>_Emissive` | Glødens farge der det skal lyse (glødetråd og kuppel, gløden i sigaretten, lyskasterglassene), svart ellers | sRGB |

Slitasjen følger arkene: lykta har lyse riper og slitte kanter i den olivengrønne plasten, støv oppå og skitt ved foten; koppen har bulken (i geometrien), krakelering, en avslått flekk på kanten ved hanken med svart grunnemalje og stål under, rustprikker rundt foten og kaffeskjolder innvendig; sigaretten har korkmønstret filter, brunet og forkullet papir mot asken og en glødende ring; pakken er krøllete papir uten trykk; lighteren har riper, stålhette med hull og en rillet tenning; lyskasteren har avflasset maling med grunning og rust under, rustrenner fra toppkantene og skruene, prismeglass og et fasettert sensorglass.

## Unreal-import (Claude importerer)

Mål: `/Game/Gear20261122/<Rekvisitt>/`. Kildene ligger i `~/Assets/gear-20261122/<Rekvisitt>/`. Samme rader som data i `import_rows.py`.

**Teksturer:** `T_*_BaseColor` og `T_*_Emissive` sRGB, `TC_DEFAULT`. `T_*_Normal` `TC_NORMALMAP`, `flip_green_channel` av (er DirectX allerede). `T_*_ORM` lineær (sRGB av) og `TC_DEFAULT`, ikke `TC_MASKS`: masteren leser den som LinearColor, slik trailerparkens ruhetskart.

**Mesh (FBX):** statisk mesh, `combine_meshes`, ingen materialer eller teksturer fra fila, `auto_generate_collision` av (UCX-skrogene blir kollisjonen, `one_convex_hull_per_ucx`), `convert_scene` og `convert_scene_unit` på, `force_front_x_axis` av, ingen importrotasjon, importer normaler, ingen generert lightmap-UV. Kontroll etter import: målene under i cm, pivoten der den står over, og at lyskasteren peker +X i Unreal (veggen i x 0).

**Materialinstanser:** foreldre `/Game/Web/Base/M_Web_Lit_Opaque` (som trailerparkens), unntatt lyktekuppelen, som får den gjennomskinnelige tvillingen `M_Web_Lit_Trans` (samme parametere). Masteren leser en pakket ORM på glTF-vis: `RoughnessMap` G, `MetalnessMap` B og `AOMap` R, så samme `T_*_ORM` går inn i alle tre.

| Parameter | Verdi i alle instansene |
|---|---|
| Teksturer | `Map` = BaseColor, `NormalMap` = Normal, `RoughnessMap` = `MetalnessMap` = `AOMap` = ORM |
| Skalarer | `UseMap` 1, `MapIsLinear` 0, `UseRoughnessMap` 1, `Roughness` 1, `UseMetalnessMap` 1, `Metallic` 1, `AOIntensity` 1 |
| Bryter | `HasAOMap` på |
| Emissive slotter i tillegg | `EmissiveMap` = Emissive, `UseEmissiveMap` 1, `Emissive` = fargen under, `EmissivePower` som spillet styrer (0 = av, slik `S47Openings` gjør med vaktlysene) |

| Rekvisitt | Mesh | Slot → instans | Teksturer |
|---|---|---|---|
| Lantern | `SM_Lantern` | `Body` → `MI_Lantern_Body`; `Globe` → `MI_Lantern_Globe` (`M_Web_Lit_Trans`, `Opacity` 0,15, `Emissive` (1, 0,85, 0,62), `EmissivePower` 0); `Bulb` → `MI_Lantern_Bulb` (`Emissive` (1, 0,9, 0,75), `EmissivePower` 0) | `T_Lantern_BaseColor`, `_Normal`, `_ORM`, `_Emissive` |
| Cup | `SM_Cup` | `Body` → `MI_Cup_Body` | `T_Cup_BaseColor`, `_Normal`, `_ORM` |
| Cigarette | `SM_Cigarette` | `Body` → `MI_Cigarette_Body`; `Ember` → `MI_Cigarette_Ember` (`Emissive` (1, 0,45, 0,15), `EmissivePower` 8: en tent sigarett gløder alltid) | `T_Cigarette_BaseColor`, `_Normal`, `_ORM`, `_Emissive` |
| Cigarette | `SM_Cigarette_Pack` | `Body` → `MI_Cigarette_Body` | (samme sett) |
| Cigarette | `SM_Cigarette_Lighter` | `Body` → `MI_Cigarette_Body` | (samme sett) |
| Floodlight | `SM_Floodlight` | `Body` → `MI_Floodlight_Body`; `LampFace_01` (glasset på +Y i Blender, -Y i Unreal) → `MI_Floodlight_LampFace_01`; `LampFace_02` (det andre glasset) → `MI_Floodlight_LampFace_02` (begge `Emissive` (1, 0,92, 0,78), `EmissivePower` 0) | `T_Floodlight_BaseColor`, `_Normal`, `_ORM`, `_Emissive` |

`EmissivePower`-tallene er startverdier som må prøves i spillet. I dag setter `BuildFloods` en parameter som heter `Metalness`; masteren kaller den `Metallic`.

## Gjenstår

- Import i Unreal, måling av en kjent kant etter import og et blikk i spillet (en Blender-render er ikke en Unreal-kontroll).
- Koble modellene inn: gjenstandene i hånda (`S47HeldView`) og vaktlysene i `S47Openings.cpp` `BuildFloods` (lyspunktet foran hvert glass, glassenes `EmissivePower` når lyset slår seg på).
