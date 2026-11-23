# Byverktøy etter PCG-mønsteret (PCG-CALICHE-20261123)

**Status:** Under arbeid · **Gjelder:** Caliche og nye steder i Freeform, Unreal-utgaven · **Sist kontrollert:** 23. november 2026


## Fast regel (Tom 23. nov kl. 21:20): ingen eksisterende bygninger slettes

Verktøyene lager bare nytt: tomme tomter, gater og murer mellom husene, og nye steder som Ladera. Alle bygg som står i dag (kinoen, radiostasjonen, Feed & Seed, sheriffkontoret, bensinstasjonen, motellet, kirken, skolen, Grange, husene i Caliche) står urørt. Alt ligger bak `s47.townmap.Enable` (0 = byen som i 0.9.193). Skal et eksisterende bygg en dag lages av verktøyene, skjer det ett om gangen, bare når Tom sier ja, og det gamle ligger bak en bryter.

## Målet

Tom 23. nov kl. 21: lag verktøy for byen slik Epic beskriver Mont-Saint-Michel-prosjektet, og gjennomfør planen i natt til 08:00. I artikkelen modellerte ikke AI-en scenen. Den hjalp til med å lage en verktøysamling (veier, terrasser, trapper, bygg med fasadegrammatikk, murer med åpninger) som styres av linjer fra et vektorkart. Designeren flytter en gangvei, hever en terrasse eller kobler om en trapp og spiller med en gang, uten ny modellering eller import. «Gi den mer å gjøre enn du tror den klarer.»

For oss betyr det: **endre en gate i kartet og spill den.** Byen skal ikke lenger tegnes med hardkodede tall i C++.

## Valgt vei: egen C++-verktøykasse, PCG som mønster

Vi bruker ikke motorens PCG-grafer og ikke Mesh Terrain. Vi lager fem små generatorer i C++ som leser ett JSON-kart ved oppstart og bygger ISM-er, egne mesher og gangdata.

Hvorfor:
- Verden vår bygges allerede i C++ fra JSON ved oppstart (`AS47Web::Load`, TownSites, TownRemodel). PCG forventer aktører og spline-komponenter satt opp i editoren.
- PCG-grafer må lages blindt med skript og kokes på nytt ved hver endring. Agentene ser ikke editoren. Det bryter med «flytt og spill».
- Mesh Terrain (`MeshTerrainMode`) og MeshPartition er eksperimentelle og bare for editoren i 5.8.4.
- PCG ligger allerede i bygget, så vi sparer ingen plass på å bruke den. Det vi låner er ideene: grammatikken (`PCGSubdivideSpline`, `PCGSelectGrammar`), polygon-offset og spline-oppdeling.
- Vi har grunnlaget: `S47RoadEdge` lager mesh ved kjøring, `S47GroundEdits` gir puter og kutt, `S47TownSites` har delgeneratoren, TownRemodel-kontrakten har sjekker for skjul og fluktveier. Polygon-offset tas fra motorens GeometryCore (Runtime).

Døra står åpen for PCG senere: grammatikken og kartet er de samme, bare motoren under byttes.

## Vektorkartet

Ett kart per sted: `unreal/Signal47/Config/TownMap/<sted>.json`, for eksempel `caliche.json` og `mesa_hamlet.json`. Felles stiltabell i `Config/TownMap/styles.json`. Verktøyene ligger i `unreal/Signal47/Tools/townmap/` (skjema, sjekker, OSM-import, eksport av dagens Caliche).

Koordinater er three-meter som i `FS47Rect`: punkt `[x, z]`, høyde `y` valgfri. Uten `y` settes punktet på bakken (`S47RoadTerrain::SurfaceY` eller relieff-sporet). Alle elementer har en fast `id`. Den bindes til navn på kollidere, soner og skjul, så lagringer og prøver finner dem igjen.

```json
{
  "version": 1, "place": "mesa_hamlet",
  "roads":    [{"id": "main", "kind": "gravel", "width": 6, "shoulder": 1.5, "curb": 0.15,
                "points": [[x, z], [x, z, y]], "smooth": true}],
  "lots":     [{"id": "lot_store", "polygon": [[x, z]], "surface": "gravel", "road": "main"}],
  "terraces": [{"id": "t_upper", "polygon": [[x, z]], "top": "auto", "wall": "adobe", "rail": true}],
  "stairs":   [{"id": "st_1", "from": [x, z], "to": [x, z], "width": 1.4,
                "from_on": "main", "to_on": "t_upper"}],
  "walls":    [{"id": "w_yard", "points": [[x, z]], "height": 1.6, "kind": "adobe",
                "openings": [{"at": 12.0, "width": 1.2, "kind": "gate"}]}],
  "buildings":[{"id": "b_store", "footprint": [[x, z]], "floors": 1, "style": "adobe_flat",
                "front": "main", "doors": [{"edge": 0, "at": 0.5}], "grammar": null,
                "remodel": null, "hides": ["inside_back"]}]
}
```

- `kind`, `wall` og `style` slår opp i `styles.json`: materialer, moduler og mål. Ingen ekte navn eller merker.
- `top: "auto"` betyr høyeste bakkepunkt under polygonet pluss 5 cm. Da stikker skråningen aldri gjennom golvet.
- `remodel` peker til en eksisterende kontrakt i `Config/TownRemodel/`. Da bygger kontrakten innmaten, og kartet gir bare plass, tomt og fasade.
- Toms egentegnede kart og OSM-uttrekk går gjennom `Tools/townmap/osm_to_map.py` til samme format.
- `Tools/townmap/check_map.py` stopper kartet før spillet starter: lukkede polygoner, bredder, trappestigning, at hver dør treffer en vei eller tomt, og at hvert bygg har to utganger.

## De fem verktøyene

Rekkefølgen er fast: vei → tomt og terrasse → trapp → mur → fasade. Hvert verktøy leser kartet og det forrige verktøyets resultat fra ett felles `FS47TownPlan` (bygges av `S47TownMap`). Hvert verktøy legger geometri og gangdata i planen. Ingen verktøy leser et annet verktøys aktører direkte.

| Verktøy | Inn | Ut | Snakker med |
|---|---|---|---|
| **Vei** (`S47TownRoad`) | `roads` | Bånd langs linja (samme mesh-metode som `S47RoadEdge`), skulder og kantstein, høyde fra bakken med maks helning. Høydeprofil langs veien. | Gir `RoadY(id, s)` og veikanten til tomter og trapper. Gir `GroundEdits`-puter langs veien. |
| **Tomt og terrasse** (`S47TownLots`) | `lots`, `terraces` | Flate puter (polygon-offset), dekor fra `S47Lived`-logikken langs vei i stedet for «dør til x=8000». Terrasser: toppflate og støttemur ned til bakken, valgfritt rekkverk. | Gir nivået `LevelY(id)` til trapper, murer og bygg. |
| **Trapp** (`S47TownStairs`) | `stairs` | Trinn på 18 cm, repos hver 12. trinn, rekkverk. Skråstriper til gangdata. | Leser `RoadY`/`LevelY` i begge ender. Feiler høyt hvis stigningen er over 40°. |
| **Mur og gjerde** (`S47TownWalls`) | `walls` | Segmenter av moduler (adobe, stein, stakitt, piggtråd) som ISM, med porter og hull ved `openings`. | Følger `LevelY` og bakken. Åpningene blir gangsoner og mulige fluktveier. |
| **Fasadegrammatikk** (`S47TownFacade`) | `buildings` + `styles.json` | Vegger per etasje fra en grammatikk, for eksempel `[Corner][Wall|Win]*[Door][Wall|Win]*[Corner]`, med vigas, canales og parapet for adobe og pussfelt for stucco. Deler som ISM fra egne eller gratis mesher, med bokser som reserve. | Leser `LevelY` for grunnmuren. Dører blir dører i gangdata. `remodel` overlater innmaten til TownRemodel. |

Modulene ligger under `/Game/Free/TownKit/` (egne eller gratis og lovlige). Kjøpte Fab-deler kan brukes bare fra `Content/Licensed`, aldri i Git, og alltid med boks-reserve.

## Gangdata, skjul og dører følger geometrien

Hvert verktøy lager gangdata samtidig med meshen, ikke etterpå:
- **Soner og kollidere:** `FS47Rect` er aksejustert. Skrå veier, murer og trapper deles i striper på 1,5 m med `Footprint`/`FootprintStrip` fra `S47TownSites`. De legges i `ZonesMutable`/`CollidersMutable` for området (`road` eller stedets eget område) med id `tm:<sted>:<element>:<n>`.
- **Golv:** terrasser og trapper legges inn som golv med `AS47Props::AddFloor` (helning langs x/z), så `FloorAt` i walkeren finner dem før bakken.
- **Dører:** fasadens dører blir kollidere som slås av og på med dørtilstand, som i `S47TownRemodel` (linje ca. 356). Murens porter likeså.
- **Skjul og ruter:** `hides` i kartet og automatiske skjul (bak murhjørner, under trapper, i porter) går gjennom samme sjekk som remodel-kontraktene (`S47TownRemodelPlan.cpp` 445–470): minst to fluktveier gjennom ulike ytterdører, hvert rom med lys, kobling til bakken. Byggeregelen i `unreal/AGENTS.md` blir en test for hele kartet.
- `S47TownWalk` samler alt og kjører sjekken. Brudd står i loggen som `S47 TOWNMAP FAIL:` med elementets id.

## Slik redigerer Tom

1. **Kartet:** Tom (eller en agent) endrer `Config/TownMap/<sted>.json`. `check_map.py` svarer på sekunder. Ved neste oppstart bygges stedet på nytt. Ingen import, ingen cook av grafer.
2. **I spillet, F10-gruppen «Town map (M4)»** (bygd på `S47DevFreeform` og markørene i `S47DirectorMarks`):
   - vis kartets punkter og id-er som markører i verden;
   - «pick nearest point», flytt med piltaster eller musehjul (0,5 m eller 0,1 m), «raise/lower level»;
   - «Regenerate place» bygger stedet på nytt på stedet (`s47.townmap.Regen <sted>`), og spilleren står der hun sto;
   - «Write map» lagrer endringen tilbake til JSON-fila i dev-kjøring (aldri i en vanlig lagring);
   - «Check place (M4)» kjører gangsjekken og gir PASS eller FAIL per regel.

Alt står bak `s47.townmap.Enable` (0 = dagens Caliche, som før). Hvert sted som byttes, har egen bryter, for eksempel `s47.townmap.Place.mesa_hamlet`. Kartet lagres ikke i spillerens lagring, så gamle lagringer laster som før. Stjernehimmelen røres ikke.

## Milepæler

- **M0 Kartet og én gate.** Skjema, laster, sjekker og eksport av én Caliche-gate til kart. Veiverktøyet tegner den på relieffet. Dagens gate er uendret når bryteren er 0.
- **M1 Tomter, terrasser og murer.** Puter og dekor langs veien, terrasser med støttemur, murer med porter. Gangdata og kollidere fungerer.
- **M2 Trapper og koblinger.** Trapper mellom vei og terrasser, gangsjekk med fluktveier, F10 flytt og bygg på nytt.
- **M3 Fasader.** Grammatikk for adobe og stucco, dører i gangdata, `remodel`-kobling til eksisterende kontrakter.
- **M4 Bevis: en oppdiktet grend i skråning.** Ny plass på skråningen under en mesa, for eksempel «Ladera» (fiktiv): én grusvei som slynger seg opp, tre terrasser, to trapper, seks–åtte bygg, kirkemur, tørre hager. Egentegnet kart, ingen ekte stedsdata. Sjekk at Tom kan flytte en trapp i F10 og gå den med en gang.

Kart over Caliche (eksport av `Spots`, assembly-røtter og remodel-rammer) er neste steg etter M4. Hardkodingen i `S47TownSites` og `HWY` fjernes først når kartet har vist at det gir samme by.

## I natt: fem baner

Tidsplan, 23. nov 21:30 til 24. nov 08:00:
- 21:30–01:30: banene skriver kode og syntakssjekker. Banene koder mot strukturene i `S47TownMap.h`, som bane 1 lager først (innen 22:15).
- 01:30–02:30: Claude fletter, bygger og kjører én rask prøve. Leveranse 1 (M0–M1, bryteren av som standard).
- 02:30–05:30: rettinger, M2–M3 og grenden.
- 05:30–06:30: leveranse 2 (M2–M4). Etter det bare rettinger og bilder fra installert bygg til Tom.

Én motorkø. Bare Claude bygger og prøver. Agentene kan ikke kjøre motoren.

| Bane | Modell | Eier filene |
|---|---|---|
| **map** | opus | `Source/Signal47/Public/S47TownMap.h`, `Private/S47TownMap.cpp`, `Config/TownMap/*.json`, `Tools/townmap/**`, `Signal47.Build.cs` |
| **road** | sonnet | `Private/S47TownRoad.cpp`, `Public/S47TownRoad.h` |
| **ground** | opus | `Private/S47TownLots.cpp`, `Private/S47TownStairs.cpp`, tilhørende `.h` |
| **facade** | opus | `Private/S47TownWalls.cpp`, `Private/S47TownFacade.cpp`, tilhørende `.h`, `Tools/townkit/**`, `Content/Free/TownKit/**` |
| **walk** | sonnet | `Private/S47TownWalk.cpp`, `Private/S47TownMapDev.cpp`, tilhørende `.h` |

Kroken inn i oppstarten (ett kall i Freeform-starten etter `FS47TownSites::Begin`) og flettingen eies av Claude. Ingen bane rører `S47Web.cpp`, `S47TownSites.cpp`, `S47TownRemodel*.cpp`, `S47Walker.cpp` eller `S47DevFreeform.cpp`. Trengs en endring der, skrives den som forslag i rapporten.

## Risiko

- **Bakken er bakt.** Relieff og hull ligger i Nanite-mesher fra `site_ground.py`, og `GroundEdits::Baked` avviser nye kutt. Tiltak: verktøyene fyller opp (terrasser med `top: auto`, støttemur ned), de skjærer ikke ned. Kutt bakes én gang med kartet som kilde, senere og ikke i natt.
- **Aksejusterte bokser.** Skrå former blir trappete i gangdata. Tiltak: 1,5 m striper, og sjekken går gjennom gangruta med walkeren.
- **Ytelse.** Mange små deler. Tiltak: alt som ISM per modul og stil, og mål drawcalls før bryteren slås på.
- **Ser ut som en generator.** Tiltak: tilfeldig, men fast frø per id for slitasje, høydevariasjon og vindusvalg, og en kritikerrunde mot 1986-fotomålene før Tom ser bildet.
- **Kollisjon med dagens by.** Kartet kan overlappe gamle bokser. Tiltak: grenden ligger på ny plass. Caliche byttes først når eksporten gir samme by.
- **Natta er kort.** M3 og M4 kan bli halvferdige. Tiltak: M0–M2 leveres først og alene, bak bryter.
