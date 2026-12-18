# SARO-toalett V2 (TOILET-LOOK-20261124, M6)

Originale prosedyrale Blender-modeller, flater og smuss for toalettet i SARO-annekset (`S47SaroToilet`). Ingen eksterne modeller, teksturer eller tjenester. Spesifikasjon og rekvisittmanifest med kilder og lisens: `scene_spec.json`.

**Kreditering:** Arbeidsgangen (spesifikasjon og manifest, clay-oppstilling, smusspass, motivert nattlys med lokal dis, validering og samme-kamera clay/PBR-sammenligning) følger [AnyScene](https://github.com/apekshik/anyscene) (MIT, Copyright (c) Apekshik Panigrahi, festet til b6ad3ce9). `shade.py` (AO-kontaktsmuss, støv på oppovervendte flater) og valideringen i `build_toilet.py` (stråler for svevende rekvisitter, grenser mot rommet, BVH-overlapp) er omskrevet etter `scenes/*/scripts/grime.py` og `validate.py` der. Ingen fal-generering eller AnyScene-assets er brukt.

## Ramme

Blender = three (x, −z, y). Alle objekter har origo i SARO-origo og plasseres med identitetstransform. FBX og import følger substasjonens oppskrift: Blender (x, y, z) → UE (100x, −100y, 100z) = `S47Three::ToUE(three)`. Importøren kontrollerer en asymmetrisk akseprobe og hver meshs grenser mot kontrakten.

## Kjøring (bare gjennom q.py)

```sh
cd unreal/Signal47/Tools/sarotoiletv2
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py blender -b --factory-startup -t 4 --python-exit-code 1 \
  --python build_toilet.py -- ~/scratch-bm/anyscene-20261125/toiletv2/full all
S47_TOILETV2_SRC=~/scratch-bm/anyscene-20261125/toiletv2/full python3 ~/.claude/skills/signal47-nattskift/scripts/q.py bash import.sh
```

Utdata: `validate.json`, `renders/{clay,pbr,baked}_*.png`, `textures/T_*_{BC,R,M,N}.png`, `fbx/SM_SaroToiletV2_*.fbx`, `model_contract.json`. Importen skriver bare `/Game/SaroToiletV2`.

I spillet: `s47.look.ToiletV2` 1 (standard) bygger rommet med disse; 0 gir de gamle primitivene. Lesing skjer når rommet bygges.

## Runde 2 (26. nov., skrevet etter 0.9.213, ikke bygd ennå)

- **Boltkapper ved WC-foten** (leste som to hvite kuler i spillet): `build_toilet.py` lager dem nå som lave, ovale plastkupler (31 × 27 mm, 11 mm høye) i eget materiale `wc_boltcap` i `shade.py`: offwhite, mattere enn porselenet, smuss i skjøten mot gulvet. De ligger i `SM_SaroToiletV2_WC` (ett bakt materiale), så hele WC-en må bakes og importeres på nytt.
- **Speilet** (`import_assets.py`, bare `M_SaroToiletV2_Mirror`): bakt ruhet under 0,08 skaleres med parameteren `GlassRoughScale` (0,35) og glir tilbake til bakingen ved 0,20. Rent glass får da ruhet rundt 0,01 i stedet for 0,03–0,06 etter BC1-komprimering og mips. Rammen (0,26 og oppover) og de avsølvede kantene (0,55, metall 0,05, nesten svart) beholder bakingen og blir matte. Lumen sporer refleksjoner opp til 0,35 (`S47Lighting`).
- **Lokal dis** (`S47SaroToilet.cpp`, `s47.look.ToiletV2Haze`, standard 0, Tom bestemmer): én kule med Local Fog Volume under røret (radius 1,15 m, jevn skala). Den vises bare når røret lyser og spilleren er i rommet eller døråpningen. Motoren holder lokal tåke 10 m fra øyet, så mens disen vises, holdes `r.LocalFogVolume.GlobalStartDistance` på `s47.look.ToiletV2HazeStart` (30 cm). Verdien gis tilbake etterpå på samme måte som i `S47EastWing` (FOG4) og ikke mens det massive lyset holder den. Verdien 1 gir en svak egen glød som følger rørets nivå, glattet slik at flimmer ikke gir spøkelser i volumtåken. Dette er billig. Verdien 2 gir bare støv, lyst opp av rørets egen volumspredning, til bildesammenligning. Justeres med `s47.look.ToiletV2HazeDensity` (0,12) og `s47.look.ToiletV2HazeGlow` (0,03). Krever ingen ny import.

### Trinn (alt tungt gjennom q.py; ikke mens en GPU-prøve går)

```sh
Q="python3 $HOME/.claude/skills/signal47-nattskift/scripts/q.py"
UE=$HOME/.local/opt/UnrealEngine-5.8.4
PD=<full kopi med Content>/unreal/Signal47      # hovedkopien eller batch-kopien som fletter denne grenen
# 1 bake og eksporter på nytt (bake = baking, renders/baked_* og FBX; all = også clay/pbr til gjennomgang)
cd <kopi>/unreal/Signal47/Tools/sarotoiletv2
$Q blender -b --factory-startup -t 4 --python-exit-code 1 --python build_toilet.py -- ~/scratch-bm/anyscene-20261125/toiletv2/r2 bake
#    kontroller validate.json (status PASS) og renders/baked_wc.png (boltkappene)
# 2 importer til /Game/SaroToiletV2 i kopien med Content (skriver bare dit)
S47_TOILETV2_SRC=~/scratch-bm/anyscene-20261125/toiletv2/r2 PROJECT=$PD $Q bash import.sh   # "SAROTOILETV2 IMPORT PASS 8 meshes"
#    commit de endrede uassets i Content/SaroToiletV2 med navn (LFS), aldri hele mappen med git add
# 3 bygg editoren
$Q $UE/Engine/Build/BatchFiles/Linux/Build.sh Signal47Editor Linux Development -Project=$PD/Signal47.uproject -WaitMutex
# 4 toalettprøven, V2 med dis 1 (og en gang med 0 for sammenligning); bildene i /tmp/s47-toiletv2-r2
$Q timeout 1200 $UE/Engine/Binaries/Linux/UnrealEditor $PD/Signal47.uproject -game -UserDir=/tmp/s47-toil-r2 -S47Freeform \
  -S47SaroToiletTest=/tmp/s47-toiletv2-r2 "-ExecCmds=s47.look.ToiletV2 1,s47.look.ToiletV2Haze 1" -unattended -windowed -ResX=1600 -ResY=900 -log \
  | grep -a -E 'saro toilet test (PASS|FAIL)'
rm -rf /tmp/s47-toil-r2   # (flytt bildene først)
```

### Sjekkes i spillet

- Boltkappene leses som små, matte kupler, ikke som kuler, sett fra døren og fra WC-kameraet.
- Speilet viser rommet med Refleksjoner 2 (Lumen, surface cache: mykt) og 3 (hit lighting: skarpt). Kantene og foten skal være matte og mørke. Med røret av skal speilet være svart. Viser det et opplyst rom, er det skallets surface cache (se mørkefiksen i `S47SaroToilet.cpp`; `r.Lumen.Visualize.CardPlacement`/`ShowFlag.LumenReflections`). Under Lumen-sporgrensen (0,35) på flekkene gir `GlassRoughScale` mer eller mindre skarphet.
- Dis 1: et svakt lys under røret som blir borte med røret og dempes mykt når røret hakker. Ingen svart slør og intet spor av korridorens `S47Haze_Corridor`, som også blir synlig når startavstanden er lav. Kommer det slør, øk `s47.look.ToiletV2HazeStart` eller senk tettheten. Verdien skal tilbake til 1000 etter at man har gått ut (`r.LocalFogVolume.GlobalStartDistance` i konsollen).
- GPU-kostnad med dis 1 mot 0 (`stat gpu`, LocalFogVolumes).
