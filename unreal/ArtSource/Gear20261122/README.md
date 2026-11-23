# Gear20261122: lykt, kopp, sigarett og lyskaster

**Status:** Kilde, bakte kart, FBX og målt tilbakelesing levert 22. november 2026, andre runde etter to kritikere samme kveld, tredje runde 22.–23. november etter den lokale asset-QA-en (se «Tredje runde»). Importskriptet er `unreal/Signal47/Tools/gear/import_gear.py`; koblet inn i spillet bak `s47.gear.Models` og `s47.saro.FloodModel`. Ikke importert i Unreal ennå, ikke sett i spillet. **Gjelder:** GEAR-MODELS-20261115 (lykta, koppen og sigaretten er grunnformer i spillet) og lyskasterne i SAROs vaktlys (`S47Openings.cpp` `BuildFloods`, i dag tegnet av bokser). **Sist kontrollert:** 23. november 2026.

Fire egne rekvisitter etter Codex' egne referanseark (helt pluss fire vinkler) i `~/scratch-bm/codex-art-20261122b/out/`: `ref_lantern.png`, `ref_cup.png`, `ref_cigarette.png` og `ref_floodlight.png`. All geometri og alle teksturer er egne og prosedyrale (bpy i Blender 5.2): ingen nedlastede modeller, bilder eller materialer, ingen merker, logoer eller lesbar tekst. Ingenting fra `~/Desktop/Gard-modeller-Blender` eller andre uttrukne modeller er brukt.

## Leveranse

Målt etter eksport (`readback.py`: FBX-en lest inn igjen i en tom scene, og filens egne tall; begge stemmer). Mål i cm som x × y × z i Blender; i Unreal blir y speilet (x, -y, z), størrelsene er de samme.

| Rekvisitt | Mesh | Mål (cm) | Trekanter | Slotter | UCX |
|---|---|---|---|---|---|
| Lykt | `SM_Lantern` | 12,11 × 11,70 × 26,00 (foten 12 cm, kroppen 9,9 cm høy, glasset 8,4 cm, lokket til 20,7, bøylen til 26,0) | 2906 (< 3000) | `Body`, `Globe`, `Bulb` | 1 |
| Kopp | `SM_Cup` | 10,72 × 8,03 × 8,50 (8,0 cm over den rullede kanten, hanken til x 6,70; godset 1,6 mm, bunnen 1,6 mm) | 3948 (< 4000) | `Body` | 2 |
| Sigarett | `SM_Cigarette` | 8,44 × 0,82 × 0,82 (filteret 2,7 cm, askestumpen ca. 5 mm) | 356 (< 400) | `Body`, `Ember` | 1 |
| Sigarettpakke | `SM_Cigarette_Pack` | 5,98 × 2,70 × 8,77 (pakken 5,5 × 2,2 × 8,6 cm, krøllet 3–5 mm, flappen til 8,8) | 2744 (< 3000) | `Body` | 1 |
| Lighter | `SM_Cigarette_Lighter` | 2,50 × 1,12 × 7,68 | 1120 (< 3000) | `Body` | 1 |
| Lyskaster | `SM_Floodlight` | 20,10 × 32,19 × 28,71 (x 0 til 20,1 ut fra veggen, y ±16,1, z -8,5 til 20,2) | 3034 (< 3100) | `Body`, `LampFace_01`, `LampFace_02` | 5 |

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

## Tredje runde (lokal asset-QA, 22.–23. november)

`blender-skills/scripts/run_qa.py` (lokalt, gjennom motorkøen) på andre rundes filer fant dette, og alt er rettet i skriptene her (samme mål, pivoter og slotter):

- **Kopp:** 2050 rygg-mot-rygg-par: godset var 1,0 mm, akkurat innenfor QA-ens kontaktavstand på 1 mm, og bunnen bare 0,2–0,8 mm over undersiden. Godset er nå 1,6 mm og bunnen 1,6 mm (`cup.py` `WALL`, profilens indre bunn); bulken holder minst 1,45 mm.
- **Lyskaster:** lampehodene hang 4 mm løst fra åket (hodet 53,7 mm fra aksen ved dreiepunktet, stroppens innside 57,7 mm). Et støpt dreienav (14 mm, begge ender begravd) bærer hvert hode på hver side, og åkets bein går en halv stroppbredde forbi dreiepunktet og er lukket der (de var åpne). Skivene under mutrene på dreiepunktene og på veggplatas to bolter er nå 1,6 mm (flatene sto 0,7 mm fra stroppen og 1,0 mm fra plata, på eller innenfor QA-ens grense på 1 mm: 22 z-fighting-par i .blend-fila, 27 i FBX-en). Trekantbudsjettet er 3100 (88 nye trekanter).
- **Sigarettsettet:** ett 2048-sett for en sigarett på 8 mm var altfor mye. Hvert mesh har nå sitt eget sett: `T_Cigarette_*` 512 (med `Emissive`), `T_Cigarette_Pack_*` 1024, `T_Cigarette_Lighter_*` 512. `build.py` bygger, pakker og baker ett atlas per sett (`spec()['sets']`, eksportene sier `set`); i .blend-fila heter slotmaterialene `<Sett>__<Slot>` og får slotnavnet bare under sin egen eksport (`gearlib.slot_names`), så FBX-ene har fortsatt `Body`/`Ember`.
- **Sigarettpakke** (ny feil i andre runde): 8 kanter med motsatt vinding og 33 z-fighting-par. Flappen fikk retningen sin fra hver firkants egen normal, og krøllingen bøyde selve brettet på en første rad på 0,54 mm til begge skinn vendte samme vei; hengslet gikk 1,5 mm ned i bakveggen med skinnene nesten oppå veggens. Nå: rekkefølgen på hjørnene gir retningen (lik overalt), brettet (1,5 mm radius) begynner på bakveggens øvre kant, og krøll og kurving vokser bare langs den rette delen (tre rader). Filtertuppene i for- og bakraden står 6,0 mm ut (var 6,6, 0,4 mm inne i ytterhuden), 7,0 mm i tverrmål.
- **Igjen etter QA** (advarsler, ikke feil): rygg-mot-rygg der deler med vilje ligger tett (pakkens to papirskinn på 0,3 mm, lykta 76, lighteren 45, lyskasteren 13 under mutteren under åket), «laveste punkt under z 0» for sigaretten (pivot i filteraksen) og lyskasteren (veggfeste). Sigarettsettets .blend har tre egne meshes på hver sin pivot oppå hverandre; QA-en per FBX er den som gjelder for dem.

## Filer

I Git (denne mappa): byggeskriptene, denne README-en og forhåndsvisningene i `previews/`. Importen til Unreal: `unreal/Signal47/Tools/gear/import_gear.py` og `bake_ao.py`.

| Fil | Innhold |
|---|---|
| `gearlib.py` | Felles: meshbygger (dreiing, loft med lagret udeformert form, rør langs bane, bokser, en krok før trianguleringen) med UV-er i meter, nodehjelp for de prosedyrale kanalene, UV-atlas, baking, sammensetting av kartene (med dither), FBX-eksport (slotnavnene under eksporten: `slot_names`), UCX-skrog. |
| `lantern.py`, `cup.py`, `cigarette.py`, `flood.py` | Hver rekvisitt: mål og profiler, bakematerialer (farge, ruhet, metall, høyde, emissiv) og hvilke eksportslotter de havner i. |
| `build.py` | Bygger, baker (Cycles) og eksporterer, ett atlas per tekstursett. `--no-bake` gir bare geometri, UV og FBX; `--size N` setter alle sett til N for en rask prøve. |
| `readback.py` | Leser FBX-ene tilbake to ganger: Blenders importør og filens egne tall (enhet og råmål). |
| `preview.py` | Én 3/4-forhåndsvisning per rekvisitt i Eevee fra FBX-en og de bakte kartene. |
| `sheet.py` | Kontaktarket (referanse ved siden av renderet) og størrelsesgrensen på bildene som ligger i Git. Pillow, ingen Blender. |
| `import_rows.py` | Unreal-radene under som data, med en kontroll av at kildefilene finnes. `Tools/gear/import_gear.py` leser dem. |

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

Ett sett per rekvisitt i 2048 × 2048 (lykt, kopp, lyskaster), bakt i Cycles fra de prosedyrale materialene (`build.py`): farge, ruhet, metall og emissiv som egne pass, normal fra høydekanalen (bump) i tangentrom, AO fra geometrien (avstand 2–4 cm). Sigarettsettet har ett sett per mesh etter QA-en: `T_Cigarette_*` 512, `T_Cigarette_Pack_*` 1024 og `T_Cigarette_Lighter_*` 512 (åtte teksler mellom øyene i hvert atlas, så også de små kartene holder mipnivåene fra hverandre). Alle kart får trekantdither på ett 8-bitstrinn før lagring (fast frø), så glatte overganger ikke blir trapper; svart i emissivkartet kan derfor være opptil 1/255.

| Kart | Innhold | Fargerom |
|---|---|---|
| `T_<P>_BaseColor` | Farge med litt hulromssmuss fra AO-en | sRGB |
| `T_<P>_Normal` | Tangentrom, **DirectX** (grønn snudd for Unreal) | lineær |
| `T_<P>_ORM` | R ambient occlusion, G ruhet, B metall | lineær |
| `T_<P>_Emissive` | Glødens farge der det skal lyse (lyktas glødetråd, pæreglass og kuppel, gløden i sigaretten som faller av inn i papiret, lyskasterglassene), svart ellers | sRGB |

Slitasjen følger arkene og ligger der bruk setter den (kanter, hjørner, fester, fot, grep), ikke som jevn støy: se «Andre runde» over for hver rekvisitt.

## Unreal-import (Claude importerer)

Mål: `/Game/Gear20261122/<Rekvisitt>/` (ingen mappe på veien heter som en plattform eller et begrenset navn; d178 stoppet på `Windows`), i `DirectoriesToAlwaysCook`. Kildene ligger i `~/Assets/gear-20261122/<Rekvisitt>/`. Radene er data i `import_rows.py`; `unreal/Signal47/Tools/gear/import_gear.py` leser dem og importerer, én motorjobb (kommandoen står øverst i skriptet):

```sh
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py ~/.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd \
    <checkout>/unreal/Signal47/Signal47.uproject -run=pythonscript -script=<checkout>/unreal/Signal47/Tools/gear/import_gear.py \
    -unattended -nop4 -nosplash -NullRHI -NoSound -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0 \
    -- --src ~/Assets/gear-20261122
```

Rapporten: `~/Assets/gear-20261122-unreal/import-report.json` (`"status": "PASS"` til slutt). Før noe importeres leser skriptet mastrenes virkelige parametere og stopper på hvert navn radene setter som masteren ikke har. To hull er kjent og kartlagt (mastrene lest 22. november, som d177 fant): **ingen AO-inngang** (`AOMap`, `HasAOMap`, `AOIntensity` mangler alle: ORM-ens AO bakes inn i en kopi av BaseColor med `Tools/gear/bake_ao.py`, så full skygge ender på trailerparkens styrke 0,75 sammen med AO-en bygget allerede har lagt i fargen, og ingen AO-parameter settes) og **ingen `EmissivePower`** (styrken ganges inn i `Emissive`-fargen; 0 = svart = av). Der editoren gir grafen, kontrolleres også at ORM leses `RoughnessMap` .G og `MetalnessMap` .B. Etter import: slotter, trekanter, UCX-skrog (like mange som i FBX-en) og bounds mot `build.json` i Unreals (x, -y, z) cm; en dreid eller speilet import stopper der.

**Teksturer:** `T_*_BaseColor` og `T_*_Emissive` sRGB, `TC_DEFAULT`. `T_*_Normal` `TC_NORMALMAP`, `flip_green_channel` av (er DirectX allerede). `T_*_ORM` lineær (sRGB av) og `TC_DEFAULT`, ikke `TC_MASKS`: masteren leser den som LinearColor, slik trailerparkens ruhetskart.

**Mesh (FBX):** statisk mesh, `combine_meshes`, ingen materialer eller teksturer fra fila, `auto_generate_collision` av (UCX-skrogene blir kollisjonen, `one_convex_hull_per_ucx`), `convert_scene` og `convert_scene_unit` på, `force_front_x_axis` av, ingen importrotasjon, importer normaler, ingen generert lightmap-UV, Nanite av. Kontroll etter import: målene over i cm, pivoten der den står over, og at lyskasteren peker +X i Unreal (veggen i x 0).

**Materialinstanser:** foreldre `/Game/Web/Base/M_Web_Lit_Opaque` (som trailerparkens), unntatt lyktekuppelen, som får den gjennomskinnelige tvillingen `M_Web_Lit_Trans` (samme parametere). Masteren leser en pakket ORM på glTF-vis: `RoughnessMap` G, `MetalnessMap` B (og `AOMap` R der den finnes), så samme `T_*_ORM` går inn i alle.

| Parameter | Verdi i alle instansene |
|---|---|
| Teksturer | `Map` = BaseColor, `NormalMap` = Normal, `RoughnessMap` = `MetalnessMap` = ORM (`AOMap` = ORM bare om masteren har AO-inngang) |
| Skalarer | `UseMap` 1, `MapIsLinear` 0, `UseRoughnessMap` 1, `Roughness` 1, `UseMetalnessMap` 1, `Metallic` 1 (`AOIntensity` 1 med AO-inngang) |
| Bryter | `HasAOMap` på (bare med AO-inngang) |
| Emissive slotter i tillegg | `EmissiveMap` = Emissive, `UseEmissiveMap` 1, `Emissive` = fargen under ganger styrken (radenes `EmissivePower`; spillet setter fargen selv: svart = av) |

| Rekvisitt | Mesh | Slot → instans | Teksturer |
|---|---|---|---|
| Lantern | `SM_Lantern` | `Body` → `MI_Lantern_Body`; `Globe` (kuppelen og pæreglasset) → `MI_Lantern_Globe` (`M_Web_Lit_Trans`, `Opacity` 0,15, `Emissive` (1, 0,85, 0,62), styrke 0); `Bulb` (glødetråden, ledningene og glassfoten) → `MI_Lantern_Bulb` (`Emissive` (1, 0,9, 0,75), styrke 0) | `T_Lantern_BaseColor`, `_Normal`, `_ORM`, `_Emissive` |
| Cup | `SM_Cup` | `Body` → `MI_Cup_Body` | `T_Cup_BaseColor`, `_Normal`, `_ORM` |
| Cigarette | `SM_Cigarette` | `Body` (filter og papir) → `MI_Cigarette_Body`; `Ember` (de siste 1,5 cm svidd papir, glødelinja og asken) → `MI_Cigarette_Ember` (`Emissive` (1, 1, 1) ganger 8: en tent sigarett gløder alltid; kartet er glødens egen oransje, 255/132/36 der det er varmest, så fargen over er hvit; en oransje over den ble rød) | `T_Cigarette_BaseColor`, `_Normal`, `_ORM`, `_Emissive` (512) |
| Cigarette | `SM_Cigarette_Pack` | `Body` → `MI_Cigarette_Pack_Body` | `T_Cigarette_Pack_BaseColor`, `_Normal`, `_ORM` (1024) |
| Cigarette | `SM_Cigarette_Lighter` | `Body` → `MI_Cigarette_Lighter_Body` | `T_Cigarette_Lighter_BaseColor`, `_Normal`, `_ORM` (512) |
| Floodlight | `SM_Floodlight` | `Body` → `MI_Floodlight_Body`; `LampFace_01` (glasset på +Y i Blender, -Y i Unreal) → `MI_Floodlight_LampFace_01`; `LampFace_02` (det andre glasset) → `MI_Floodlight_LampFace_02` (begge `Emissive` (1, 0,92, 0,78), styrke 0) | `T_Floodlight_BaseColor`, `_Normal`, `_ORM`, `_Emissive` |

Styrkene er startverdier som må prøves i spillet.

## I spillet

- **`s47.gear.Models`** (1 som standard; `S47HeldView`): lykta i venstre hånd i stedet for lommelykta av grunnformer (`S47Flashlight` `MakeLamp`/`PoseLamp`: henger loddrett med fronten mot øyet og globens midte 5 cm bak der linsen var, så strålens lys står 9 cm ute; globen og glødetråden lyser med strålen), emaljekoppen (`S47Handling` `Spawn`: boksen fra meshets bounds, kaffen i 7,3 cm høyde, 7,2 cm bred, hanken langs +X) og sigaretten (`CigaretteModel`: langs boksens akse, gløden i `Ember`-sloten, `s47.gear.EmberGlow` 8 for en fersk glo i ro; stumpen er den frie modellen der bygget har den, ellers samme modell kortet inn). 0, eller et bygg uten mappa: dagens frie modeller og grunnformer.
- **`s47.saro.FloodModel`** (1 som standard; `S47Openings` `BuildFloods`): lyskasteren på veggens flate (16 cm innenfor hodets `At`), pekende ut av veggen; de to glassene deler én instans som er svart til `SetFlood` tenner den, og lyset står 6 cm foran glassenes midte (18,4 cm ut, 13,5 cm opp). Strålen beholder sigtet mot gården (`Aim`), så hodene (8 grader ned) og lyset (21–36 grader ned, opptil 27 til siden) peker ikke helt likt. 0, eller uten mappa: boksene som før. `BuildFloods` satte `Metalness` og `EmissivePower`, som masteren ikke har: nå `Metallic`, og glasset er svart til det tennes (det lyste hele tiden).

## Gjenstår

- Import i Unreal (`Tools/gear/import_gear.py`), måling av en kjent kant etter import og et blikk i spillet (en Blender-render er ikke en Unreal-kontroll).
- Prøve lykta, koppen, sigaretten og lyskasterne i spillet: lyktas plass i bildet, glødens og glassenes styrke, lyskasterhodene mot strålens retning (hodene som egne deler som kan rettes inn, om forskjellen synes) og om toppen av lyskasteren (20 cm over festet, 5 cm under takkanten) går klar av takkanten.
- Koppens undersøkelsestekst sier fortsatt «SARO, in brown on white» (SARO-kruset); emaljekoppen har ingen tekst.
- Ny kritikkrunde på denne versjonen.
