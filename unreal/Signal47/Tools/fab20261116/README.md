# Toms Fab/Megascans 16. november: asfalt, bakke og natur

**Status:** Under arbeid (forberedelse kjørt; Unreal-import ikke kjørt, ikke sett i spillet). **Gjelder:** UE 5.8.4, Linux, Fab-lisens (Quixel Megascans). **Sist kontrollert:** 16. november 2026.

Tom lastet ned 52 zip-filer (668 MB) til `~/Desktop/SIGNAL 47/FAB/`; `MEGASCANS_SAMLET.md` der sier formål og prioritet. Tom: «spesielt asfalt og natur bør brukes». Lisensierte filer går aldri i Git: zip-ene, de forberedte filene i `~/Assets/fab-20261116/` og de importerte assetene i `/Game/Licensed/Fab20261116` (Content/Licensed er ignorert, `/Game/Licensed` kokes i sin helhet) er private. Bare skriptene og C++ ligger i Git.

## Kjørerekkefølge

```sh
cd unreal/Signal47/Tools/fab20261116
# 1. Oversikt og forberedelse, uten Unreal (leser zip-ene direkte, endrer dem ikke; ca. 200 MB ut)
uv run --no-project --with numpy --with pillow --with scipy python prepare.py inventory   # inventory.md/json
uv run --no-project --with numpy --with pillow --with scipy python prepare.py prepare     # prepared/ og manifest.json
# 2. Unreal-import mot hovedprosjektet (editoren lukket, ingen spilløkt, ingen annen motorjobb)
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py ~/.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd \
  ~/SIGNAL-47/unreal/Signal47/Signal47.uproject -run=pythonscript -script=$PWD/import_assets.py \
  -unattended -nop4 -nosplash -NullRHI -NoSound -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0
# 3. Les ~/Assets/fab-20261116/import-report.json: status PASS_FAB1116, og 0 «Failed to compile Material» i loggen.
```

`S47_FAB_1116_SRC` og `S47_FAB_1116_OUT` peker kilde og utdata om; `S47_FAB_1116_ONLY=asphalt,decals` importerer bare noen deler (`ground`, `asphalt`, `lot`, `decals`, `meshes`). `lot` (19. november) bygger dekalkopien for Caliche-tomtene av asfaltdelens teksturer og merker `M_Fab1116_Asphalt` for instansierte og Nanite-mesher; den trenger bare at `asphalt` er importert: `S47_FAB_1116_ONLY=lot`. Importen forutsetter at `/Game/FreeformTerrain` (bakkens detaljteksturer), `/Game/Backdrop/Textures/T_GroundSand_D`, steinteksturene og `/Game/RoadEdge/T_RoadEdge_M` finnes, som i hovedprosjektet i dag.

## Hva som brukes, og hvor

| Del | Megascans | I spillet | Uten assets |
| --- | --- | --- | --- |
| Motorveien | Asphalt Road (2 x 2 m) | Stripene `S47RoadEdge` eier (node 19, 954, 1243) får skanningens normal og ruhet som `SurfaceDetailTex` (webmaterialets profil `road`, 2 m flis, normal 0,6, ruhet 0,1). Den malte veien, linjene og fargen står. | webprofilens egen støy |
| Oljeflekker og rusk | Oil Stain, Large Oil Stain, Asphalt Patch Oil, Road Debris Pile | Dekaler langs motorveien z −2000 til 3400: en av tre plasser hver 23 m, tettere ved dineren og motellet; olje mellom hjulsporene, lapper på asfalten, rusk ytterst mot skulderen. Vises når veikanten vises. | ingen |
| Caliche-tomtene (FAB-WORLD 19. nov.) | Asphalt Road | Tom 19. nov.: «bruk fab asfalt så det blir likt over alt med fab». Asfalttomtene foran kinoen, vaskeriet og lensmannen (`S47Lived` `LivedLot_<Id>`, dekaler) får `M_Fab1116_AsphaltLot`: dekalkopien av `M_Fab1116_Asphalt` (samme teksturer, 2 m verdensprojisering, `Tint`, `NormalStrength`), omrisset fra den gamle tomtebildets alfa (`Shape`). 2–7 FAB-lapper og oljeflekker per tomt (`LotRepairPlan`), lagt på nytt når `S47TownRemodel` flytter tomta. | gammel tomteasfalt |
| Annen gammel asfalt på mesher | Asphalt Road | `S47Fab1116::DressSurfaces`: spor med `M_Mesa_Asphalt`, `M_S47_ParkingAsphalt`, `M_MotelV2_CourtSurface` og webmaterialene `MI_W299`, `MI_W320`, `MI_W444` (eller en forelder av dem) får `M_Fab1116_Asphalt`. Ikke Caliche-gateflaten (`M_CS_OldAsphalt`, `M_CS_TarRepair`): den er motorveien gjennom byen med linjene malt inn, og beholder dem som motorveistripene (skanningens detalj og dekaler ligger der fra før). `-S47FabWorldOff` slår av tomtene og dette. Instansierte og Nanite-mesher bare når materialet er merket for dem (delen `lot` merker og lagrer det). | som før |
| SARO-parkeringen | Asphalt Road | `M_Fab1116_Asphalt` (hele skanningen, verdensprojisert, `Tint` og `NormalStrength`) i stedet for `M_S47_ParkingAsphalt` (`S47SaroArrival`). | gammel parkeringsasfalt |
| Bakken | Gravel Coarse (1 m), Mud Eroded 02 (2 m), Sand Fine 01 (2 m), Dirt Coarse 07 (2 m) | `M_Fab1116_FreeformGround`: bakkematerialets egen graf urørt, med Megascans i lagene: grus = Gravel Coarse, skorpe = Mud Eroded, kornet under alt = Sand Fine, sandlagets høyde/ruhet/normal = Dirt Coarse (fargen den gamle). Lagene er forhold til eget snitt, så middelfargen er den samme. `M_Fab1116_RoadEdge` er veikanten laget fra kopien; spillet tar begge eller ingen (også SARO-gangenes kant i `S47SaroFixes`). | dagens bakke og kant |
| Natur | Cluster Rock Medium 05, Pile Rock Small 01, Mound Mud Rough 01, Cactus Medium 11 (lav, 0,3 m) | Rundt RouteNatures sju steingrupper, egne frø: 2 + 3 + 1 + 4 per gruppe, gjennom samme `Clear` og samme regel mot å stå i en stein. Cluster Rock (0,7 m) får en sperreboks som settets steiner; resten er lave nok til å gå over. Revisjonen (`Audit`) teller fortsatt bare de åtte familiene. | ingenting nytt |
| Formasjonen | Formation Layered XL 06 (68 m) | Importert, ikke plassert (en bakgrunnsjobb). | |

`-S47Fab1116Off` gir spillet som om ingenting var importert. Selvtest: `S47Fab1116::SelfTest` (i HUD-selvtesten).

## Normaler og fargerom

Megascans' normalkart ble målt mot settets egen bump/displacement (`green_convention` i `prepare.py`): alle 14 brukte sett er OpenGL (grønn opp). `prepare.py` snur grønn og skriver DirectX, så importen setter `flip_green_channel` av. sRGB bare på farge; normal `TC_NORMALMAP`, høyde og ruhet som gråtone/lineær, alt 2K maks.

## Ikke prøvd

Ikke importert og ikke sett i Unreal. Ukontrollert: at bakkekopien kompilerer med de nye spennene og gir samme farge i sol (sRGB 165, 130, 105), at Megascans-FBX-ene kommer inn med Z opp og riktig størrelse (importen sjekker og sletter en mesh som ikke stemmer), dekalenes retning og størrelse, synligheten til veidekalene når spilleren er i et annet område (de følger veiens egen node, ikke webnodenes synlighet), lotteasfaltens farge mot den gamle (`Tint`), og ytelsen. Caliche-gatenes tomter er byttet 19. november (se tabellen).
