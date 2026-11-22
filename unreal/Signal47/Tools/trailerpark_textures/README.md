# Trailerparkens materialsett i Unreal

**Status:** Under arbeid (skrevet uten motor; importen er ikke kjørt). **Gjelder:** UE 5.8.4, Codex' ni materialsett i [Docs/Design/World/TrailerPark](../../../../Docs/Design/World/TrailerPark/README.md) og stedet `trailers` i `S47TownSites`. **Sist kontrollert:** 22. november 2026 (konsistenskontrollen under og syntakskontroll av S47TownSites.cpp).

Oppgave TRAILERPARK-TEXTURES-20261122. Codex leverte ni flisbare PBR-sett (Siding, Trim, Door, Skirting, Roof, TankSteel, TowerSteel, Concrete, Caliche) og et dekalark, alle 2048 px. Verktøyet importerer dem til `/Game/TrailerPark` og lager én materialinstans per sett. Spillet tar dem på vanntårnet, sokkelplatene og takkjølerboksene der de finnes.

## Kjøring

```sh
cd unreal/Signal47/Tools/trailerpark_textures
# 1. Uten motor: settlista, flismål og stier mot manifestet, README, spillkoden og kokelista (PASS/FAIL per linje)
python3 trailerpark_sets.py
# 2. Unreal-import mot hovedprosjektet (Tom kjører; editoren lukket, ingen annen motorjobb)
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py ~/.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd \
  ~/SIGNAL-47/unreal/Signal47/Signal47.uproject -run=pythonscript -script=$PWD/import_textures.py \
  -unattended -nop4 -nosplash -NullRHI -NoSound -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0 \
  -- --src ~/SIGNAL-47/Docs/Design/World/TrailerPark
```

Valg etter `--` (leses fra motorens kommandolinje, eller fra `S47_TRAILERPARK_SRC`, `S47_TRAILERPARK_REPORT` og `S47_TRAILERPARK_ONLY`):

| Valg | Betydning |
| --- | --- |
| `--src DIR` | Codex' mappe med `texture_manifest.json`, `README.md` og `Textures/<Sett>/`. Standard er repoets `Docs/Design/World/TrailerPark`. |
| `--report FIL` | Importrapporten. Standard `~/Assets/trailerpark-20261122-unreal/import-report.json`; den skal ende med `"status": "PASS"`. |
| `--only A,B` | Bare disse settene (og `Decals`). |
| `--skip-height` | Uten de 16-bits høydekartene, som ingen materialer bruker i første pass. |

Importen kjører samme konsistenskontroll først og importerer ingenting ved FAIL. Den kan kjøres om igjen: teksturene erstattes, instansenes parametre nullstilles og settes på nytt. Den skriver bare under `/Game/TrailerPark`, bare i assets den selv har laget (`S47Owner = S47TrailerPark_v1`), og sletter ingenting. Grunnmaterialet og alle andre assets leses bare.

## Hva den lager

| Asset | Innstillinger |
| --- | --- |
| `/Game/TrailerPark/Textures/<Sett>/T_<Sett>_BaseColor` | sRGB, standardkomprimering, Wrap. Siding har seks malinger: `T_Siding_BaseColor_<Farge>` (Brown, Cream, Green, Turquoise, White, Yellow). |
| `T_<Sett>_Normal` | `TC_NORMALMAP`, sRGB av, ingen grønnvending (Codex' kart er DirectX). |
| `T_<Sett>_Roughness`, `T_<Sett>_AO` | Lineær grå, sRGB av. Komprimert som `TC_DEFAULT` (gråtonen i alle tre kanaler), ikke Grayscale: grunnmaterialet leser ruhet fra G og AO fra R med Linear Color-sampler, og et G8- eller BC4-kart gir 0 i G. |
| `T_<Sett>_Height` | 16-bits kilde beholdt, `TC_GRAYSCALE`, lineær. Brukes ikke i første pass, men kokes med mappa (ni kart på 2048 px). |
| `/Game/TrailerPark/Textures/Decals/T_Decals_BaseColor` | sRGB med rett alfa (`compression_no_alpha` av), Clamp. Ingen dekalmaterialer i første pass. |
| `/Game/TrailerPark/Materials/MI_TP_<Sett>` | Én instans per sett. `MI_TP_Siding` har Cream; `MI_TP_Siding_<Farge>` finnes for hver maling. |

Flismål (meter per flis, U × V) fra Codex' README: Siding 1,20, Trim 1,00, Door 1,00, Skirting 1,12, Roof 2,40, TankSteel 2,513274 × 2,50 (8 fliser rundt tanken på 6,4 m og 2 opp de 5 m), TowerSteel 1,60, Concrete 1,25, Caliche 3,00. Den ene tabellen står i `trailerpark_sets.py` og som `TrailerTexSets()` i `S47TownSites.cpp`; kontrollen holder dem like.

## Grunnmaterialet

Instansene arver `/Game/Web/Base/M_Web_Lit_Opaque`, nettverdenens lyse ugjennomsiktige mastermateriale (Tools/webexport/import_web.py `build_master`). Det er materialet trailerparkens bokser allerede bruker (`LitPath`), så teksturerte og flate deler får samme lys, tåke og natt. Det tar alle kartene: `Map` (sRGB), `NormalMap` (tangentrom, `NormalScale`), `RoughnessMap` (`UseRoughnessMap`, ganger `Roughness`) og `AOMap` (statisk bryter `HasAOMap`, `AOIntensity`). Hvert kart har egne UV-rader (`MapU`/`MapV`, `NormalU`/`NormalV`, `RoughU`/`RoughV`, `AOU`/`AOV`: u' = R0 · (u, v, 1)), så flisingen settes per akse.

Andre kandidater som ble vurdert: `M_TR_Surface` (TownRemodel/_Look) tar BaseColor, Normal og ORH, men krever pakket AO/ruhet/høyde i ett kart og har bare én felles `UVScale` mot UV i meter. `M_S47_DesertGround`, Fab-materialene og `/Game/Lived` har faste teksturer eller verdensprojeksjon og er ikke mastermaterialer med teksturparametre.

Instansene setter: kartene over, `UseMap` 1, `MapIsLinear` 0, `UseRoughnessMap` 1, `Roughness` 1, `Metallic` 0, `AOIntensity` 1, `Color` hvit, `NormalScale` (1, 1), alle UV-rader til én flis per UV-enhet, og `HasAOMap` på.

## I spillet

`s47.town.TrailerTextures` (standard 1, leses når stedene bygges). Med 0, eller uten assets, er alt som før: hver del har sin flate farge.

| Del | Sett |
| --- | --- |
| Vanntårnets tank (sylinder 6,4 × 5 m) | TankSteel, 8 × 2 fliser |
| De fire beina og fundamentet | TowerSteel og Concrete |
| Sokkelplatene på langsidene | Skirting |
| Takkjølerens boks (der den står som boks) | Trim |
| Trappene | Beholder fargen: de er forvitret tre i detaljarket, og Door (dørbladets emalje) og Trim (aluminium) passer ikke |
| Grusveien | Ingen del å kle: gata er åpen bakke uten egen boks eller dekal. Caliche er importert til senere |

Tripo-skallene og de kjøpte rekvisittene beholder sine egne teksturer. Hver instans slås opp én gang (`LoadObject` med `LOAD_NoWarn | LOAD_Quiet`; mangler den, spørres det aldri igjen). Når en del settes på bakken (`Seat`, ikke hver frame) regnes flisingen fra den faktiske størrelsen: rundt og opp en sylinder, langs bredsiden og opp en stående boks, over toppen av en flat plate. Én dynamisk instans lages per sett og fliseantall (til en sekstendedels flis) og deles av delene med samme mål. Loggen sier `S47: temp sites: trailers: N of M parts in Codex's material sets`.

## Ikke prøvd

Ikke importert eller sett i Unreal. Ukontrollert i motoren: at Interchange tar PNG-ene med disse innstillingene, at høydekartene blir G16, retningen på UV-ene til motorens kube og sylinder (U langs flaten og V opp er antatt; ligger de motsatt, blir flisingen på beina og platene feil vei), tankens kapper, utseendet i spillets lys og hvor mye høydekartene koster i pakken.
