# TOWN-REMODEL: de fire ombygde Caliche-byggene

Felles løype for Plaza kino, 1420 AM, Feed & Seed og lensmannskontoret (Tom 18. november 2026). Hvert bygg leveres av sin modellør som
FBX-deler pluss én kontrakt; spillet (`S47TownRemodel`) leser bare kontrakten. Ingenting om rom, vegger, dører eller møbler står i C++.

| Fil | Hva |
|---|---|
| `CONTRACT_SCHEMA.md` | Kontrakten: fil, akser, origo, hvert felt, avgjørelsene per bygg (fotavtrykk, orientering, etasjer, rot) |
| `check_contract.py` | Reglene uten Blender og uten Unreal (gangeren flyter over planen); samme regler som spillets SelfTest |
| `import_assets.py` | Import til `/Game/TownRemodel/<Id>` med UnrealEditor-Cmd; kopierer kontrakten til `Config/TownRemodel/<id>.json` |
| `example/` | Eksempelkontrakt for lensmannskontoret (gråboks, ingen modell) og skriptet som lager den |

I spillet: `Source/Signal47/Public/S47TownRemodel.h` (bryter, hva modulen gjør), `Private/S47TownRemodelPlan.*` (leser og regler),
`Private/S47TownRemodel.cpp` (bygget i verden), `Private/S47TownRemodelViews.cpp` (bildetur).

## Kjørerekkefølge

1. Modelløren: `python3 Tools/townremodel/check_contract.py <utmappe>/<id>.contract.json --map plan.txt` til den skriver PASS.
2. Import (den som har motorvinduet; redigereren lukket, ingen annen motorjobb). Fra `unreal/Signal47`:

```
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py sh -c 'python3 Scripts/unreal_guard.py require-idle && S47_TOWNREMODEL_BUILDING=cinema S47_TOWNREMODEL_OUT="$HOME/Assets/townremodel-20261118/cinema" "$HOME/.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PWD/Signal47.uproject" -run=pythonscript -script="$PWD/Tools/townremodel/import_assets.py" -unattended -nullrhi -nosplash -NoSound "-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0"'
```

   Rapporten (`~/scratch-bm/townremodel/import-<id>-<klokke>.json`) skal ende `"status": "PASS"`. `-InterchangeImport=False` erstatter ikke ini-flagget.
3. Bygg spillet som vanlig. Bryteren er av som standard: `-S47TownRemodel=cinema,radio,feed,sheriff` (eller `all`), eller
   `s47.TownRemodel=cinema,radio` under `[ConsoleVariables]`. `-S47TownRemodelOff` slår alt av. Mangler kontrakt eller en del, eller
   feiler kontrakten reglene, står det gamle bygget og loggen sier hvorfor én gang (`S47: town remodel <id> asked for, the old building stays: ...`).
   `-S47TownRemodelForce` setter bygget opp selv om reglene feiler (bare til bilder). En kontrakt som feiler reglene kommer aldri
   i `Config/TownRemodel`: tvunget import (`S47_TOWNREMODEL_FORCE=1`) legger den i `~/scratch-bm/townremodel/forced/<id>.json` og
   modellen i `/Game/TownRemodel/_Forced_<Id>` (ignorert av Git), og spillet leser dem bare med
   `-S47TownRemodelForce -S47TownRemodelContractDir=$HOME/scratch-bm/townremodel/forced`. Selvtesten og den godkjente modellen berøres ikke.
   Importen går alltid til `_Incoming_<Id>` og byttes inn først når hver del har bestått; feiler den, står forrige modell og kontrakt.
4. Selvtest: den vanlige (`-S47SmokeTest -S47Seconds=8 -S47SelfTest -S47Face=room`) både uten bryter og med `-S47TownRemodel=all`;
   linjene heter `town remodel: ...`. De gamle prøvene (town day, TownUse, temp sites, Townsfolk, event places) skal bestå i begge.
4b. Sen prøve i verden (etter at byen er bygget; rommene, trappene, dørene og bruksplassene med den ekte gangeren):
   `-S47Freeform -S47Relaunched -S47TownRemodel=<bygg> -S47TownRemodelTest -UserDir=<isolert mappe> -unattended` skal skrive
   `S47: town remodel test PASS`. Til flettegaten for et bygg med bryteren på:
   `gate.py ... --extra "remodel:-S47Freeform -S47Relaunched -S47TownRemodel=radio -S47TownRemodelTest:S47: town remodel test PASS"`.
5. Bilder: `-S47Freeform -S47Relaunched -S47TownRemodel=all -S47TownRemodelViews -S47TownRemodelViewsDir=<ny mappe> -UserDir=<isolert mappe> -unattended`
   (gata rett på, fra nord og sør, døra, bakgården, hvert rom fra to hjørner, kontraktens egne `views`; først kl. 12, så kl. 22).

## Hva som følger med et ombygd bygg i spillet

- S47CalicheAccess beholder rommets id («Cinema», «Feed», «Sheriff», og nytt «Radio»), dørnøkkel, dørtilstand i lagringen, lampebryter
  og hendelsessted; det gamle skallet, veggene, møblene, trappa og lampa utelates. Den gamle radiostasjonens props pensjoneres.
- NPC-dagen (S47TownDay): lensmannens plasser og gangveier bygges fra kontrakten (`npc_spots`, en node på hver side av hver dør).
  Dagens folk holder seg i første etasje: ingen sendes opp en trapp (kinoens maskinrom er bare spillerens), og høyden deres er alltid
  første etasjes gulv. Spilleren får riktig etasje fra byggets egne gulv (AS47Props, spurt først med føttenes høyde).
- Diskene (S47TownUse): 1420-tavla henger der `radio_board` ser, Feed-tavla på ankeret `price_board`.
- Kinoplakatene (FS47CinemaPosters) flyttes ikke: nye plakatskap er bygget til dem (ankrene `poster_n`/`poster_s`).
- Ikke rørt: bensinstasjonen (FILM COUNTER / CALICHE DRUG PHOTO AGENCY), stjernehimmelen, masta, gatelyktene, parkerte biler.
