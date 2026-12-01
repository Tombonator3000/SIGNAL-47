# Kilder og lisens, planter i skråningene (SLOPEPLANTS-20261201)

Toms retning: RealBiomes Desert Cliffs (Fab, betalt). Pakken er ikke kjøpt og ikke brukt. Bildene hans og `scratch-bm/nature-20261201/refs/TARGETS.md` ga bare retning for uttrykket: mørke einerprikker på skråninger og hyller, grå-oliven og ikke saftig grønn. Målet var omtrent 60,58,49 for einer på avstand og 100,101,45 for kreosot.

## Hva som er brukt

- **Modellene:** laget her i `build_plants.py` (bpy, prosedyralt). Det finnes ingen skanning, nedlastet eller kjøpt modell, AI-modell eller modell hentet ut fra et annet spill. `~/Desktop/Gard-modeller-Blender` er ikke rørt.
- **Ingen teksturer.** Fargen ligger i hjørnene som lineær albedo under kvadratrot. Materialet kvadrerer den.
- **Plasseringen** (`bake_slopeplants.py`) leser bare prosjektets egne data:
  - `SM_FF_Range.glb` og `cache/range_{G,R,M}.npy` fra `Tools/freeformterrain/build_range.py`. Høydene er USGS 3DEP (offentlig eiendom) pluss form vi har laget selv; se `Tools/freeformterrain/KILDER.md`.
  - `SM_S47_Mesas.glb` fra `Tools/mesas/build_mesas.py`, som er laget av oss.
- **Vurdert, men ikke brukt:**
  - Megaplants (Utah Juniper, Greasewood) er lisensierte, ligger utenfor Git og er av som standard. De er også for tunge for 150 000 eksemplarer på 1–10 km.
  - Caliche-settet `SM_CN_Juniper_*` og `DesertPlants`-kreosoten er egne og originale. De bruker maskerte kort på 1 100–11 000 trekanter, noe som er for dyrt i dette antallet.
  - Poly Haven, Quaternius og ambientCG har ingen CC0-einer eller -kreosot som passer. En egen enkel modell var bedre.

## Hva som er laget og hva som er målt

- **Laget:**
  - Formene: einer A (3,0 m, rund og lav krone) og B (4,0 m, to lober og bar stamme), kreosot A og B (B er tørrere og brunere), mormon tea, banan-yucca A og B (B med fjorårets blomsterstilk) og en grama-flekk.
  - Tre egne LOD-er per modell.
  - Reglene for tetthet.
- **Valgt fra økologien rundt Socorro:**
  - Einer er tettest på nordvendte hyller og i kløfter.
  - Kreosot står på lave, varme vifter.
  - Mormon tea står i steinete skråninger, yucca i midtre skråninger og grama på slake flater nær.
- **Målt i `bake_slopeplants.py`:** antall per art og avstandsbånd og forventet antall fra kilden (`slope_plants.json`).
- **Målt i `preview_plants.py`:** hvordan prikkene ser ut ved spillets synsfelt (90 grader over 1600 px) på 350 m og 1500 m.

## Filer

| Fil | Innhold |
|---|---|
| `build_plants.py` | Blender: modellene, tre LOD-er hver som FBX, `plants.json` og forhåndsvisninger |
| `preview_plants.py` | Forhåndsvisninger: rekke, LOD-ark og skråning på 350 m og 1500 m |
| `bake_slopeplants.py` | NumPy: punktene fra trianglene i fjell- og mesameshen. Skriver `slope_plants.bin` og `slope_plants.json` |
| `import_slopeplants.py` | Unreal-Python: `M_S47_SlopePlant(2S)` og `SM_SP_*` i `/Game/FreeformTerrain/SlopePlants` |
| `run_import_slopeplants.py` | Kopierer data til `Content/FreeformTerrain` og kjører importen gjennom produksjonslåsen; gå via `q.py` |

## Kjøring

```sh
# 1. Modellene (Blender, gjennom køen)
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py blender -b --factory-startup -P build_plants.py -- --out <fbx-mappe> --preview <bildemappe>
# 2. Plasseringen (bare NumPy; kjør på nytt når fjellet eller mesaene bygges på nytt)
python3 bake_slopeplants.py --terrain <terreng-2026-11-07/freeformterrain> --mesas <build_mesas.py --out> --out <data-mappe>
# 3. Import (Unreal, gjennom køen)
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py python3 run_import_slopeplants.py --root <fbx-mappe> --project <unreal/Signal47> --data <data-mappe> --apply
```

I spillet styres det av `S47SlopePlants.cpp`:

- `s47.look.SlopePlants`: 1 er standard, 0 gir bare skråninger som før.
- `s47.look.SlopePlantsShadow`: 0 er standard; med 1 kaster eineren skygge.
- `s47.look.SlopePlantsFarGrow`: 0,5 er standard.
- `-S47SlopePlantsOff` slår plantene av fra kommandolinjen.
