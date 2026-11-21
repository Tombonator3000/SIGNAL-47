# Toms fem Tripo-figurer fra møtearkene (TRIPO5-20261121)

**Status:** Gjeldende. **Gjelder:** UE 5.8.4, Blender 5.2.2, Linux, private Tripo-kilder (betalt plan). **Sist kontrollert:** 21. november 2026.

Kilder: `Docs/Design/World/AlienEncounterConcepts/Tripo/S47_{Pascagoula,Quarouble,Kelly_Hopkinsville,Flatwoods,Petare}_H31.glb` (Tom, Tripo H3.1 HD, 18. november; se README i samme mappe). De leses bare (SHA256 før og etter). Ingenting herfra går i Git utenom skriptene: forberedte filer ligger i `~/Assets/tripo5-20261121-unreal/` og de importerte assetene i `/Game/Licensed/Tripo5` (Content/Licensed er ignorert, `/Game/Licensed` kokes i sin helhet).

## Kjøring

```sh
cd unreal/Signal47/Tools/tripo5
Q=~/.claude/skills/signal47-nattskift/scripts/q.py
python3 $Q blender -b --factory-startup -t 4 --python-exit-code 1 --python inspect_glb.py     # bare lesing: tris, materialer, teksturer
python3 $Q blender -b --factory-startup -t 12 --python-exit-code 1 --python prepare.py        # eller: -- --only kelly,petare
python3 $Q blender -b -t 12 --python-exit-code 1 --python preview.py                          # firevinkel + wire, previews/
python3 $Q ~/.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd <prosjekt>/Signal47.uproject \
  -run=pythonscript -script=$PWD/import_assets.py -unattended -nop4 -nosplash -NullRHI -NoSound \
  -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0
```

## Oppskrift

Som `tripo20261115` og `triponew`: GLB-ens ene mesh, skalert til høyden, pivot på bakken midt under føttene (nederste 3 % av høyden), Blender meter, Z opp, figuren ser mot -Y. FBX-oppskriften gir Unreal `(100x, -100y, 100z)`, figuren vender mot +Y (Three +Z) som TripoNPC- og TripoNew-figurene. Flatwoods svever: kanten på skjørtet står 0,15 m over pivoten.

Nytt her er budsjettet. Tripo HD er om lag to millioner trekanter per figur. Sømdelte hjørner sveises først (UV per hjørne beholdes), så Collapse-desimering til under 40 000 trekanter (LOD0), rydding av løse og små biter, og legging av hjørner som havnet under gulvet. Fire 2K-kart bakes fra HD-meshen og dens egne 4K-kart til LOD0s UV-er (Cycles CPU, selected to active): basefarge, normal (DirectX), ruhet og metall, hvert sitt PNG, som importøren venter. Ingen ORM-pakking i denne løypa. LOD1 (25 %, om lag 10 000) og LOD2 (8 %) lages av Unreal ved import. Kollisjon: én enkel kapsel (simple as complex), ingen kompleks.

| Figur | Asset | Høyde | Trekanter rå → LOD0 | Bredde × dybde |
| --- | --- | --- | --- | --- |
| Pascagoula | `SM_Tripo5_Pascagoula` | 1,50 m | 1 965 084 → 39 400 | 1,25 × 0,82 m |
| Quarouble | `SM_Tripo5_Quarouble` | 1,00 m | 1 996 647 → 39 399 | 0,64 × 0,42 m |
| Kelly–Hopkinsville | `SM_Tripo5_Kelly` | 1,00 m | 1 883 874 → 39 400 | 0,76 × 0,59 m |
| Flatwoods | `SM_Tripo5_Flatwoods` | 3,00 m (+0,15 m sveving) | 1 928 972 → 39 400 | 1,70 × 1,66 m |
| Petare | `SM_Tripo5_Petare` | 0,90 m | 1 914 690 → 39 400 | 0,65 × 0,44 m |

## I spillet

`S47Tripo5` (Public/S47Tripo5.h) har stier, høyder og fotogruppe. Hver figur er den statiske propen `glimpse_<id>` (`pascagoula`, `quarouble`, `kelly`, `flatwoods`, `petare`) gjennom `S47RoadGlimpse::PathOf`, slik at et scenario kan vise den som Nordic. De velges bare ved navn, aldri av frøet. Et fotografi av dem regnes som «small figure» (Flatwoods: «tall figure»). F10-gruppen «Tripo 5» viser hver figur i SARO-gården kl. 11 og kl. 23 med lommelykt, og alle fem på rad; `-S47Tripo5Lineup=/tmp/dir` (eller `-S47DevSweep=/tmp/dir "-S47DevSweepGroup=Tripo 5"`) kjører gruppen og tar bilder `tripo5-<id>-<day|night>.png`.

## Rigg senere

Ingen rigg eller animasjon ennå (animasjonsregelen). En rigg trenger: retopologi eller i det minste en ren 20–40k-mesh med kantløkker ved ledd (dagens Collapse-mesh deformerer dårlig), et UE5-kompatibelt skjelett (pelvis, spine, neck, head, armer, bein) med ekstra bein for ører (Kelly), klør (Pascagoula: to kjever per hånd), visir/hjelm som stiv del (Quarouble) og skjørt (Flatwoods: få bein eller fysikk, ingen bein under), vektmaling, og ekte bevegelse retargetet (Free100Animations for gange/tomgang; Flatwoods trenger mekanisk sveving av kode).
