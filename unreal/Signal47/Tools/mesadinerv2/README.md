# Mesa Diner V2: Tripo-skallet på den målte planen

**Status:** Under arbeid (byggeplanens trinn 1–2; Blender-del kjørt, Unreal-import ikke kjørt). **Gjelder:** UE 5.8.4, Blender 5.2.2, Linux, privat Tripo-kilde (betalt plan). **Sist kontrollert:** 15. november 2026.

Byggeplan: [UNREAL_BYGGEPLAN.md](../../../../Docs/Design/World/MesaDinerV2/UNREAL_BYGGEPLAN.md) med [plantegning](../../../../Docs/Design/World/MesaDinerV2/Plantegning.png). Tom: «Dette er grunnmodeller. Bruk plantegningene for faktiske mål, interiør, døråpninger og trapper. Behold dagens spillankre på dineren.»

Kilde: `~/Desktop/SIGNAL 47/3D MODELLER/Tripo-eksport-2026-11-15/Bygg/S47_Mesa_Diner/` (FBX med `.fbm`-mappe og 4K basecolor ved siden av; kan pekes om med `S47_MESA_DINER_V2_SRC`). Den leses bare (SHA256 før og etter). Ingenting herfra går i Git: kilden, utdataene i `~/Assets/mesadinerv2-unreal/` (`S47_MESA_DINER_V2_OUT`) og assetene i `/Game/Licensed/Tripo20261115/Diner/`.

## Filer

- `plan.py`: planens mål som data (åpninger, vegger, møbler, soner, ruter, ankre) og reglene. `python3 plan.py` skriver veggene og åpningene og sjekker åpninger ≥ 2,10 m, ganger ≥ 1,33 m, sidegang ≥ 1,35 m, forplass til x 20,75 i y 3,90–7,00, ingen gjennomgang toalett–kjøkken, og begge offentlige ruter og personalruta begge veier med gangerens radius 0,27 m.
- `prepare.py`: Blender, uten rendering. Tripo-skallet tilpasset og grå-boks-interiøret, én FBX per del med `UCX_`-bokser, `MesaDinerV2.blend`, `shell_base_color.png` (2K) og `manifest.json` med målene lest tilbake fra geometrien.
- `import_assets.py`: Unreal-import (Tom kjører den; ikke kjørt).
- C++: `Public/S47MesaDinerV2.h`, `Private/S47MesaDinerV2.cpp`, koblet inn i `S47MesaDiner.cpp` (`BuildMesaDiner`) og selvtesten (`S47HUD.cpp`).

## Kjørerekkefølge

```sh
cd unreal/Signal47/Tools/mesadinerv2
python3 plan.py                                                     # planens regler
blender -b -t 4 --python-exit-code 1 --python prepare.py            # Blender, uten rendering
# Unreal-import mot hovedprosjektet (Tom; editoren lukket, ingen annen motorjobb)
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py ~/.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd \
  ~/SIGNAL-47/unreal/Signal47/Signal47.uproject -run=pythonscript -script=$PWD/import_assets.py \
  -unattended -nop4 -nosplash -NullRHI -NoSound -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0
```

Importen binder hvert materialspor til dinerens egne materialer i `/Game/MesaDiner/Materials` (`M_Mesa_WallCream`, `M_Mesa_CheckerFloor`, `M_Mesa_Vinyl`, `M_Mesa_Formica`, `M_Mesa_TealTile`, `M_Mesa_FacadeGlass` …) når de finnes, ellers en enkel reserve ved siden av meshene. Skallet får `M_MesaV2_Tripo` med Tripo-teksturen. Kollisjon som gårdsbyggene: `UCX_` ligger i FBX-en, men den gamle FBX-løypa tar dem ikke med, så meshene får kompleks som enkel med seksjonskollisjon (gulv, bruk og sikt). Gangeren holdes av spillets egne bokser.

## Ramme

Plan: x 0–18 langs fasaden (venstre til høyre sett fra parkeringen), y 0–10 fra frontveggens ytterflate inn mot kjøkkenet, h fra dagens gulv. Delene bruker det gamle kitets Blender-site-ramme, `bx = 2 − y`, `by = x − 9`, `bz = h`, så de står på samme root og transform som `SM_Mesa_Shell` (Three-root `(7979.95, 4.309006389843889, 1999.95)`, yaw 0). Three lokalt: `(2 − y, h, 9 − x)`. Unreal: `(100 bx, −100 by, 100 bz)`. D02- og D03-bladene har pivot i hengselet (site `(−4, 9, 0)` og `(−8, 3.2, 0)`), bakt åpne 90°; alt annet har pivot i site-origo.

## Trinn 1: dagens diner (registrert før endring)

Fra `BuildMesaDiner()` (S47MesaDiner.cpp) og webeksporten (`Content/WebData/manifest.json`, 22. okt). Root-lokale Three-koordinater; plan = `(9 − tz, 2 − tx, ty)`.

| Anker | Type | I dag (tx, ty, tz) | Plan i dag (x, y, h) | V2 (x, y, h) | Flate i V2 |
| --- | --- | --- | --- | --- | --- |
| menu | proxy | −5.65, 2.69, −2.40 | 11.40, 7.65, 2.69 | 11.40, 6.97, 2.69 | menytavle på kjøkkenveggens salside |
| door | proxy | 1.94, 1.125, 0 | 9.00, 0.06, 1.13 | uendret | D01 |
| window | proxy | 1.965, 1.67, −1.72 | 10.72, 0.04, 1.67 | uendret | frontglass øst for D01 |
| counter | proxy | −4.50, 0.87, 0 | 9.00, 6.50, 0.87 | 9.00, 6.70, 0.87 | diskfront, midt |
| coffee | proxy | −4.32, 1.18, −1.15 | 10.15, 6.32, 1.18 | 10.15, 6.52, 1.18 | kaffekanna på disken |
| booth | proxy | 0.70, 0.65, 3.05 | 5.95, 1.30, 0.65 | uendret | vestre vindusbåser |
| jukebox | proxy | −1.10, 0.825, −8.21 | 17.21, 3.10, 0.83 | uendret | østlig tverrgang |
| clipping | proxy | 1.72, 1.65, 1.35 | 7.65, 0.28, 1.65 | uendret | frontveggen ved vestre båser |
| payphone | proxy | 0.40, 1.45, 8.59 | 0.41, 1.60, 1.45 | uendret | vestveggen |
| waitress | proxy | −5.10, 1.17, 0 | 9.00, 7.10, 1.17 | 9.00, 7.45, 1.17 | bak serveringsluka (kjøkkenet) |
| driver | proxy | −3.47, 1.08, 1.60 | 7.40, 5.47, 1.08 | 6.24, 4.55, 0.78 | midtbås, benk i bås 2 |
| sign | proxy | 13.00, 2.02, −10.00 | (utenfor) | uendret | skiltet (dagens kode legger den på skiltet) |
| rig | proxy | 9.28, 1.85, −14.15 | (utenfor) | uendret | lastebilen |
| coffeePot | objekt | −4.30, 1.00, −1.15 | 10.15, 6.30, 1.00 | 10.15, 6.50, 1.00 | diskplate (topp 1,000) |
| cup | objekt | −4.20, 1.00, 0.60 | 8.40, 6.20, 1.00 | 8.40, 6.52, 1.00 | diskplate |
| regularCup | objekt | −4.20, 1.00, −4.80 | 13.80, 6.20, 1.00 | 12.40, 6.52, 1.00 | diskplate, østre ende (disken slutter på x 12,95) |
| clipping | objekt | 1.77, 1.65, 1.35 | 7.65, 0.23, 1.65 | uendret | |
| payphoneHandset | objekt | 0.22, 1.48, 8.43 | 0.57, 1.78, 1.48 | uendret | |
| waitress | objekt | −5.13, 0, 0 | 9.00, 7.13, 0 | 9.00, 7.45, 0 | kjøkkengulvet bak luka |
| waitressHead | objekt | barn av waitress | | følger | |
| driver | objekt | −3.40, 0, 1.60 | 7.40, 5.40, 0 | 6.24, 4.55, −0.30 | båsbenk (sete 0,45; krakken var 0,75) |
| driverHead | objekt | barn av driver | | følger | |

Annet som beholdes: dørproxyen og det bakt åpne dørbladet `SM_Mesa_Door` i D01 (hengsel site `(1.9, −0.58, 0)` ≈ plan `(8.42, 0.10)`, kollisjonsboks `mesaDiner:openDoor`), skiltanker og skiltfot (`mesaDiner:signFoot`, plan x 1,79–2,61, y −1,03 til −0,28), parkeringen (`SM_Mesa_Parking`) og bilen (`SM_Mesa_Truck`), dagens gangsoner foran (lot, walk, door, inside, phone) og `SM_Mesa_Fixtures` (jukeboks, telefon, lys, menyer, klokke). V2 skjuler `SM_Mesa_Shell`, `Glass`, `Interior`, `Booths`, `Counter` og `Kitchen`, og slår av dagens navnløse gangbokser inne i grunnflaten (de 21 innenfor tx −8,05–2,05, tz −9,05–9,05 i eksporten) til fordel for planens.

## Trinn 2: bygget (lest tilbake fra geometrien, `manifest.json`)

| Mål | Plan | Lest tilbake |
| --- | --- | --- |
| Åpninger D01 / D02 / D03 / D04 / D05 / D06, fri høyde | ≥ 2,10 | 2,20 alle |
| Samme, fri bredde ved 1,0 m | 1,20 / 1,20 / 1,15 / 1,05 / 1,10 / 1,05 | samme |
| Gulv / himling | 0 / 2,85 | 0,000 / 2,850 |
| Gesims (tak) | ca. 3,60 | 3,600 |
| Skallets ytterflater (plan) | y 0 / 10, x 0 / 18 | y 0,05 / 10,00, x 0,02 / 17,93 (Tripo-veggen er ikke helt plan) |
| Frontgang / diskgang / østlig tverrgang | 1,71 / 1,33 / 2,07 | 1,71 / 1,33 / 2,07 |
| Midtbåsens høye rygg / endepanel | 1,45–1,55 | 1,50 / 1,55 |
| Forplass ved D02: topp, ytterkant | 0, x 20,75 | 0,000, 20,75 |

Deler (trekanter, `UCX_`): Shell 10 127 (8), Walls 708 (59), Floor 120 (3), Counter 36 (3), Booths 576 (39), Kitchen 72 (6), DoorsStaff 36 (3), Glass 24 (0), DoorD02 24 (1), DoorD03 12 (1). Tekstur 2048 × 2048.

- **Skallet:** Tripo-modellen (rå 0,962 × 1,0 × 0,303, nesten kvadratisk) er varpet stykkevis per akse: front (rå −X med vinduene og plattingen) mot planens y 0, bakvegg y 10, østvegg (rå −Y) x 18, vestvegg x 0, takkant 0,25 m utenfor veggene (skiltet står på y −0,65), takets underside 3,20 og gesims 3,60. Flater inne i rommene, i åpningene (D01–D03 og de to frontvinduene, kuttet langs åpningens plan først) og plattingen/sokkelen utenfor veggene er fjernet. Et lavt sokkelbånd i betong dekker de 7 cm der Tripo-veggen nå starter.
- **Innvendig:** innerskall 5 cm på yttervegger med karmer gjennom veggtykkelsen, frontvinduer x 1,30–7,40 og 10,35–15,65 (brystning 0,90, overkant 2,35) med sprosser og glass, kjøkkenvegg 0,15 på y 7,00 med D04/D05/D06 og serveringsluke x 6,40–11,40 (1,00–2,10), toalettvegg x 15,55–15,70 uten åpning mot kjøkkenet, himling 2,85.
- **Møbler:** disk x 3,15–12,95, y 6,39–7,00, topp 1,000; vindusbåser i tre og to båser; midtrekka x 3,00–14,80, y 3,48–5,06 i fire båser med endepaneler 1,55 og høy midtrygg 1,50 (de andre 1,10), åpne mot begge ganger; bakbenk og komfyrøy på kjøkkenet; wc og vask.
- **Utvendig:** forplass x 18–20,75, y 3,90–7,00 og repos ved D03, med 0,6 m skjørt ned i terrenget. D02-bladet åpner utover, hengslet mot y 6,00 (ligger x 18–19,16); D03-bladet åpner utover hengslet på vestre karm, så det ligger klar av veien østover.

## I spillet

**V2 er AV som standard (15. nov kveld, MESA-DINER-V2-20261115).** Uten flagg står dagens diner nøyaktig som før, også når delene er importert. Slå på med `-S47DinerV2` på kommandolinja eller konsollvariabelen `s47.DinerV2 1` (i konsollen før en verden lastes, eller `[ConsoleVariables] s47.DinerV2=1` i Engine.ini); den leses hver gang dineren bygges. `-S47MesaDinerV2Off` slår den alltid av.

`S47MesaDinerV2` laster da de ti delene; mangler én eller er ufullstendig, står dagens diner urørt. Når alle finnes, etter at dagens kit er kontrollert: delene på `SM_Mesa_Shell`-komponentens transform (hengselbladene flyttet til hengselet), glass uten kollisjon, resten bare sikt-/gulvkanalen (aldri brukestrålen, proksiene har sine egne). Gangboksene: planens vegger med åpninger, møbler og åpne blad i både `road` og `diner`; soner for sal, kjøkken, toalett, D02 og forplass, østgang (x 18–20,75, y −0,8–11,6) og repos (x 11,7–20,75, y 10–11,6). Proksier og objekter flyttes under samme ID-er (tabellen over).

`-S47MesaDinerAudit` med V2: datasjekker på de levende gangsettene (begge offentlige ruter begge veier, D01 sperret ut via D02, D02 sperret ut via D01, personalruta begge veier, terrenget ved D02 og D03 innenfor 0,15 m av gulvet), deretter dagens gangprøve med innveien kortet til frontgangen (3,7 m; midtbåsene står der den gamle gikk inn til 5,7 m).

### Lys med V2 (15. nov kveld)

Første bilde fra spillet (kl. 08) var nesten svart inne. Årsak, målt i kildene (ikke sett i motor): dagens tre lysrør-kilder (`DinerTube01–03`, rektangellys i `S47FixtureLighting`) henger på Three-høyde 3,015 under dagens himling 3,105, og selve armaturene (`SM_Mesa_Fixtures`, 2,99–3,09). V2-himlingen ligger på 2,85–2,90, så platen skygger alt lyset og skjuler rørene. Lukelyset (`DinerHatch`, plan y 7,40, h 2,205) står bak V2s kjøkkenvegg (y 7,00–7,15) og over lukas overkant 2,10. De andre lampene i settet er neonskiltet og to verandalamper utenfor fronten (y −0,5) og telefonlampa. Pendlene (h 2,25) er bare emissive. Frontglasset bruker dagens gjennomsiktige `M_Mesa_FacadeGlass` (importrapporten: bare `M_MesaV2_Tripo` ble laget nytt), så glasset var neppe årsaken.

Rettet bak flagget: rørkildene henger på 2,785 (rett under V2-himlingen) på samme ankre (bx −2, tz −5/0/5), med enkle armaturer under himlingen (kube med `M_Mesa_Chrome` og diffusor med `M_Mesa_Fluorescent`, styrt av samme lysrørsspor som dagens rør). Lukelyset står i V2-luka (plan x 8,90, y 7,07, h 2,05) og peker mot disken. Skilt, pendler og verandalamper er urørt. Gjennomgangskameraet `diner` (`S47GraphicsReview`) står med V2 i frontgangen på plan (10,50, 2,60) og ser over de lave båsryggene mot disken; uten V2 står det der det sto.

## Ikke gjort eller prøvd

Ikke importert eller sett i Unreal (flettekøen eier motoren). Ukontrollert i motoren: om delene står på det gamle kitets plass, materialene, at gangeren faktisk går gjennom D02 begge veier, terrenget under forplassen og østgangen (gangeren står på terrenget utenfor; forplassen er på gulvhøyde), sjåførens sittehøyde og retning i båsen, servitøren (MetaHuman-utgaven, `S47Waitress`) bak luka, og om dagens `SM_Mesa_Fixtures` (lamper, menyer, persienner) står riktig mot ny disk og nye vinduer. Tripo-modellens malte dør på østveggen havner ved y ca. 8 (toalettet), ikke ved D02; teksturen er ikke retusjert. Ingen forhåndsbilder (køen var opptatt). Trinn 3–4 i byggeplanen (gangprøver i motoren, lys/sikt ved båsryggen, egne materialer) gjenstår.

Ikke sett i motor etter lysrettingen: lysnivået inne kl. 08 og om natta, om Lumen slipper dagslys inn gjennom frontglasset, om armaturene og diffusoren lyser (materialet må ha parameteren `EmissiveFactor`), om lukelyset står fritt i luka, og kameraets utsnitt.
