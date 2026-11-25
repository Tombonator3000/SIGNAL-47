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
