# Toms Tripo-eksport 15. november: tre kufunn og felles trailerhus

**Status:** Under arbeid (Blender-del kjørt; Unreal-import ikke kjørt). **Gjelder:** UE 5.8.4, Blender 5.2.2, Linux, private Tripo-kilder (betalt plan). **Sist kontrollert:** 15. november 2026.

Byggeplaner: [TRIPO_OPPSETT.md](../../../../Docs/Design/World/CattleMutilation/TRIPO_OPPSETT.md) og [TRIPO_TRAILERHUS.md](../../../../Docs/Design/World/TrailerPark/TRIPO_TRAILERHUS.md).

Kildene ligger i `~/Desktop/SIGNAL 47/3D MODELLER/Tripo-eksport-2026-11-15/` (`Kufunn/S47_Cow_{Hereford,Angus,Charolais}/`, `Bygg/S47_TrailerPark_SingleWide/`): én FBX med `.fbm`-mappe med 4K basecolor ved siden av. De leses bare (SHA256 før og etter). Ingenting herfra går i Git: kildene, de forberedte filene og de importerte assetene er private. Assetene havner i `/Game/Licensed/Tripo20261115` (Content/Licensed er ignorert, `/Game/Licensed` kokes i sin helhet).

## Kjørerekkefølge

```sh
cd unreal/Signal47/Tools/tripo20261115
# 1. Blender, uten rendering (geometri, mål, eksport). Kildene kan pekes om med S47_TRIPO_1115_SRC, utdata med S47_TRIPO_1115_OUT.
blender -b -t 4 --python-exit-code 1 --python prepare.py            # alle; eller: -- --only hereford,singlewide
# 2. Valgfritt: små Eevee-bilder, gjennom køen (renderer)
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py blender -b -t 4 --python-exit-code 1 --python preview.py
# 3. Unreal-import mot hovedprosjektet (Tom kjører; editoren lukket, ingen annen motorjobb)
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py ~/.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd \
  ~/SIGNAL-47/unreal/Signal47/Signal47.uproject -run=pythonscript -script=$PWD/import_assets.py \
  -unattended -nop4 -nosplash -NullRHI -NoSound -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0
```

Utdata i `~/Assets/tripo-20261115-unreal/`: `prepared/<rolle>/` (FBX, 2K `base_color.png`, redigerbar `.blend`), `manifest.json`, etter import `imported.json` og `import-report.json`, og `previews/`. Importen gir hver modell ett materiale per spor (navn fra FBX-sporet), tre LOD-er fra Unreal (100/45/15 prosent), én enkel kollisjonsboks (simple as complex) og kontrollerer størrelse, ramme og LOD-tall mot manifestet. `S47_TRIPO_1115_ONLY=hereford,angus` importerer bare noen.

## Akser og pivot

Blender meter, Z opp. FBX-oppskriften (som triponpcs/triponew) gir Unreal `(100x, -100y, 100z)`.

- **Ku:** hodet mot Blender +Y (Unreal -Y, Three -Z), som `SM_Cow_Abducted` og den levende kua i `ArtSource/Cows`.
- **Single-wide:** langs Y, enden mot kjøreveien ved Blender -Y (Unreal +Y), dørsiden +X. Pivot midt i grunnflaten på bakken (underkant sokkel).

## Mål lest tilbake fra eksportene

Mål fra `manifest.json` etter kjøring 15. november (bredde X × lengde Y × høyde Z, meter).

| Modell | Asset | Mål | Pivot og bakke | Trekanter |
| --- | --- | --- | --- | ---: |
| Hereford | `SM_Tripo1115_Cow_Hereford` | 1,72 × 2,84 × 1,01 | I `SM_Cow_Abducted`s egen ramme: samme lengde mule–hale (2,84 m), samme midtpunkt i X/Y, Z −0,03…0,98 (den gamle: −0,034…0,988). Speilet front–bak, så beina peker mot −X som på den gamle. | 10 100 |
| Angus | `SM_Tripo1115_Cow_Angus` | 1,97 × 2,85 × 0,75 | Midt under kroppen, 3 cm ned i jorda (flanken på bakken). Dreid −90°. | 10 152 |
| Charolais | `SM_Tripo1115_Cow_Charolais` | 0,94 × 2,99 × 1,45 | Midt under kroppen. Dreid −90° og vippet 15,95° om X: Tripo hadde bakklovene 0,4 m i lufta; nå hviler hun på foldede frambein og bakklover. | 10 230 |
| Single-wide | `SM_Tripo1115_SingleWide_165/183/192/201` | 4,30 × 16,50 / 18,30 / 19,20 / 20,10 × 3,30 | Midt i grunnflaten på bakken. Dørrammer 3,10–4,30 og 12,10–13,30 m fra veienden (åpning ca. 3,20–4,20 og 12,20–13,20), gulv 0,75 m, dørramme 0,75–2,90 m (fri høyde ca. 2,05 m), takfot 3,00 m, møne 3,30 m, vegg-til-vegg ca. 4,21 m, over takfot 4,30 m. | 8 841 |

Laveste punkt per tidel av lengden (bak til front, meter over modellens laveste punkt; ku med 3 cm senking ligger med disse tidelene under 0,03 i bakken):

- Hereford: 0,02 0,00 0,06 0,04 0,04 0,03 0,00 0,06 0,07 0,04
- Angus: 0,02 0,01 0,00 0,00 0,02 0,05 0,04 0,12 0,15 0,22 (hodet litt løftet, som Tripo laget det)
- Charolais: 0,00 0,20 0,10 0,00 0,03 0,04 0,34 0,46 0,43 0,41 (bakklover og kne/bringe på bakken, hodet oppe)

Tekstur: 2048 × 2048 basecolor (fra 4K-kilden, som beholdes). Trailerens fire materialspor (panel, trim, tak, sokkel) bruker samme tekstur. Andel av flaten i råmodellen: panel 20 %, trim 15 %, tak 58 % (inkl. innvendig himling), sokkel 7 %.

## Kildemål og tilpasning (single-wide)

Tripo normaliserer: lengste side 1, liggende på Z=0. Råmodellen er 1,000 × 0,311 × 0,257. Detaljene ble lest fra råvertekser (vegger ved |y| 0,134–0,1365): dører på rå −Y ved x −0,39…−0,32 og 0,185…0,255 (dørramme, samme z 0,058–0,197), vinduer på begge langsider, hjørnelister ved |x| > 0,475. Lengden varpes stykkevis: alle vinduer, dører og hjørner får én skala (17,1), og bar kledning mellom dem tar opp resten. Ekstra lengde for 19,2 og 20,1 m (og mindre for 16,5) ligger i kledningen rundt vinduet bak andre dør, så dørene står likt i alle fire. Høyde og bredde varpes også stykkevis (sokkel 0,70 m, dørrammer 2,15 m, lavt tak 0,30 m) for å nå 3,30 m og 2,05 m fri dørhøyde samtidig; Tripo-modellen målt uniformt ville gitt 4,7 m høyde eller 1,7 m dører.

## I spillet

`S47Tripo1115` (Public/S47Tripo1115.h) har stiene, lengdene, valget av ku og en laster som gir `nullptr` når modellen mangler eller er ufullstendig (`-S47Tripo1115Off` slår alt av). Uten assets står alt som før.

- **Alderete-funnet** (`S47NinthModel`): Hereford byttes inn på samme komponent som `SM_Cow_Abducted`; frost, hode- og flankeproxyer, fotomål, kollisjonsboksen `ninth:body` og funntilstanden er urørt. Gamle snittmarkører skjules som før.
- **Andre kufunn** (`S47Happenings`, stedet `carcass`): Angus eller Charolais etter stedets frø (`CowForSite`: sted, serienummer, natt), i den samme ringen av nedtrykt gress, med samme bruk (`ff:hap:carcass`) og fotogruppe (`cattle`). Mangler modellen: den tegnede kua som før.
- **Trailerparken** (`S47TownSites`, `trailers`): hver av de åtte tomtene beholder boksen sin (plassering, 4,3 m bredde, lengde, kollisjon for gående og bil), og skallet med samme lengde står på boksens laveste bakkepunkt, nordre rad med veienden mot sør (dører mot øst), søndre rad snudd 180° (dører mot vest). Panelet tones med tomtens farge (`TextureTint`: lys grå gir Tripo-fargen, grå litt mørkere). Dørene er lukket: boksen holder spilleren ute.

## Ikke prøvd

Ikke importert eller sett i Unreal (motoren var opptatt av flettekøen). Ukontrollert i motoren: materialene i spillets lys, LOD-overgangene, kollisjonsboksene, at Hereford ligger riktig i frosten på Alderete-plassen, kyrnes vinkel på skrått terreng (propen legges flatt), skallene på skrå tomter (sokkelen går ned i bakken på den høye siden) og panelfargen. Interiør, dørblad og trapper er ikke med i denne runden.
