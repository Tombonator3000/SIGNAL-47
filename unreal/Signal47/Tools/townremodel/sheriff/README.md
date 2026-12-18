# Lensmannskontoret i Caliche: ombygd sheriff/dispatch (TOWN-REMODEL)

**Status:** runde 2 (etter første kritikerrunde), bare Blender. Ikke importert i Unreal og ikke gått i spillet. **Sist kontrollert:** 18. november 2026.

Original prosedyral modell etter [byggespesifikasjonen](../../../../../Docs/Design/World/SheriffDispatch/BYGGESPESIFIKASJON.md): 16 × 16 m, fem rom og WC, ti døråpninger fra tabellen, underside tak 3,20, parapet 4,00. Der spesifikasjonen tier er kontoret innredet som et lite fylkeslensmannskontor fra 1950–60-tallet som fortsatt er i bruk i 1986. Kontrakten følger [`CONTRACT_SCHEMA.md`](../CONTRACT_SCHEMA.md) (v1) og består `check_contract.py`.

## Filer

| Fil | Innhold |
|---|---|
| `plan.py` | Alle tall rett i rammen B (x øst mot gata, y nord, meter): rom, vegger, dører, vinduer, møbler, lys, bruks-, figur- og skjuleplasser. `python3 plan.py` kjører reglene |
| `kit.py` | Prosjektets meshkit (`Tools/substation/meshkit.py`) med `M_TR_Sheriff_`-plasser, LOD per flate, vegger med ekte åpninger |
| `shell.py` | Skall, bærende deler, glass, dørblad, armaturer |
| `furn_base.py` | Felles møbler og småting hentet fra 1420 AM-settet (prosjektets egne) |
| `rooms.py` | Innredning og utstyr per rom |
| `materials.py`, `make_textures.py` | Materialrader, egne prosedyrale teksturer og kopi av prosjektkartene til utmappa |
| `build.py` | Blender: bygger, lager UV1, eksporterer FBX med UCX, leser eksporten tilbake (`manifest.json`, `measure.json`, `sheriff-materials.json`) |
| `contract.py` | Skriver `sheriff.contract.json` (her og i utmappa) og, når den består, `Config/TownRemodel/sheriff.json` |
| `check_plan.py` | Plan, målt eksport, budsjett og kjøretidens `check_contract.py` i én kontroll |
| `preview.py` | Forhåndsvisning: `clay` (Workbench) eller `final` (Eevee) |

Leveransen til importen er `~/Assets/townremodel-20261118/sheriff/` (utenfor Git): 39 FBX, `Sheriff.blend`, `sheriff-materials.json`, `sheriff.contract.json` og `textures/`. Alt bygges på noen sekunder fra skriptene her.

## Bygg på nytt

Fra denne mappa. All Blender går gjennom køen.

```sh
python3 make_textures.py          # bare når teksturene eller materialradene endres
python3 plan.py                   # regler uten Blender
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py /home/tom/.local/bin/blender -b -t 4 --python-exit-code 1 --python build.py
python3 contract.py r2            # revisjonsnavn
python3 check_plan.py             # skal ende «0 feil»
python3 ~/.claude/skills/signal47-nattskift/scripts/q.py /home/tom/.local/bin/blender -b ~/Assets/townremodel-20261118/sheriff/Sheriff.blend -t 4 \
    --python preview.py -- final ~/scratch-bm/town-remodel-20261118/sheriff/preview-r2
```

## Ramme og mål

Geometrien lages rett i rammen B fra kontraktskjemaet: origo i fasadeplanet på ferdig gulv ved rot `[7984, 7.192696, 2106]`, bygget på x −16 til 0 og y −8,6 til 7,4. Spesifikasjonens akser er speilet langs gata (`bx = −Ys/100`, `by = 7,4 − Xs/100`), så E1 står på dagens dør (by 4,4) og spesifikasjonens «vestgang» E3 ligger i nordveggen. Ingen tekst er speilet. FBX-oppskriften er husets (legacy, `-Y` frem, `Z` opp, `FBX_SCALE_UNITS`). Alle faste deler har pivot i B-origo. Dørblad er modellert lukket med pivot i hengselaksen på gulvet.

Yttervegg 0,30 innenfor fotavtrykket, innervegg 0,15 på romaksene. Dører 1,20 × 2,20 fri åpning etter karm, E1 1,50 (to like blad, 0,75 + 0,75), WC 0,90. Nedhengt himling 2,85 (T-profil, 0,6 × 1,2 m plater), takdekke 3,20–3,45, parapet 4,00. Grunnmursskjørt ned til −2,0. Repos i gulvhøyde ved E1–E3; trinn ned til terrenget bygger spillet (`ground_links`).

## Rom

- **Resepsjon:** publikumsdel mot gata med benk, oppslags- og etterlysningstavle, flagg og brosjyrehylle; skranke med svingport (to halvblad som står åpne); kontordel bak med skrivebord, skrivemaskin, arkivskap, nøkkeltavle og dør til arkivet.
- **Midtkorridor (4 m):** pauseplass mot gata (kjøkkenbenk med kaffetrakter, kjøleskap, bord), luke med skyveglass inn til dispatch, vannkjøler, holdebenk med håndjernsbøyle og høydemål, garderobeskap, rekvisitaskap, vakttavle, lagerreol, støvelbenk og bakdør E2.
- **Dispatch:** sambandsbord med basestasjon (instrument, kanalvelger, høyttaler), bordmikrofon, loggbok, telefonsentral, skanner; fjernskriver, radiorack, loggopptaker med spoler, statustavle, ti-koder, sektorkart, lader med håndapparater.
- **Betjentens kontor:** skrivebord med skrivemaskin, telefon og Reyes-mappa, fylkeskart med nåler, låst våpenskap, bevisskap (safe), arkivskap, skjenk, fast oppbevaringsskjerm med to veier rundt, WC.
- **Arkiv:** to forskjøvede, tette skapøyer (2,0 m) med 1,40 m gang rundt, bevishyller langs bakveggen, arkivskap, lesehylle med kortkatalog under vinduet, nødutgang E3. Reyes-mappa står halvt uttrukket i skapøy A.

## Bygningsregelen

Tre utganger (E1 gate, E2 bakgård, E3 nord). Sløyfene fra spesifikasjonen: nord (korridor–resepsjon–arkiv–korridor) og sør (korridor–dispatch–kontor–korridor), sammen en åttetallssløyfe; i rommene sløyfer rundt hver skapøy, rundt oppbevaringsskjermen og gjennom skrankeporten (`inner_loops` i kontrakten); ute 2,00 m fri gang rundt hele bygget. `plan.py` prøver at alle rom når ut med E1 og hver innerdør sperret hver for seg (0,90 m), at ganglinjene mellom møblene og helt fram til hver dør er 1,40 m, og at dørslag og passasjestriper er fri.

Skjul (kontraktens `hides`): vestre arkivgang bak skapøy A, kroken bak oppbevaringsskjermen i kontoret (ingen siktlinje fra D4- eller D6-åpningen, kontrollert i `check_plan.py`) og WC (blindvei) er hele skjul; knehullet under rapportbordet i dispatch (stolen står 0,8 m ut, ingenting må flyttes) og bak skranken er skjul på huk. Knehullet under sambandsbordet er ikke skjul. Siktbrytere ellers: skapøy B rett innenfor D5, garderobeskap og rekvisitaskap i korridoren, radiorack. Gittervinduer, luka og den lave skranken er sikt, ikke skjul eller fluktvei.

Nattilstand (stengt 18–08, betjenten sover hjemme): `closed_entry` er E3, så E1 og E2 er låst utenfra og veien inn til Reyes-mappa er arkivdøra i nord (slitt lås). Lys inne: én korridorarmatur (`GlowNight`), leselampa i arkivet (`DeskLampRecords`), bordlampa og instrumentene i dispatch. Ute: lampene ved dørene, skiltlampene og en kaster på flagget. Alt annet er mørkt. Står i kontraktens `lights[].on`, `lights[].night` og `night`.

## Deler og trekanter

Tallene står i `manifest.json` etter hver bygging og i kontraktens `parts`. Budsjett: 90 000 trekanter i LOD0 for bygget (skall 16 000, bærende 10 000, hvert rom 14 000, armaturer 6 000, dørblad 700).

| Del | LOD0 | LOD1 | LOD2 | Plasser | UCX |
|---|---:|---:|---:|---:|---:|
| `SM_TR_Sheriff_Shell` | 9434 | 8317 | 2620 | 27 | 55 |
| `SM_TR_Sheriff_Structure` | 6494 | 3102 | 1592 | 21 | 23 |
| `SM_TR_Sheriff_Glass` | 26 | – | – | 1 | – |
| `SM_TR_Sheriff_Fixtures` | 2548 | 1826 | – | 20 | – |
| `SM_TR_Sheriff_Interior_Reception` | 7064 | 2987 | 969 | 29 | – |
| `SM_TR_Sheriff_Interior_Corridor` | 4314 | 2927 | 770 | 32 | – |
| `SM_TR_Sheriff_Interior_Dispatch` | 6834 | 3992 | 1060 | 34 | – |
| `SM_TR_Sheriff_Interior_Office` | 7062 | 3833 | 1184 | 33 | – |
| `SM_TR_Sheriff_Interior_Records` | 4792 | 2465 | 1570 | 17 | – |
| 11 dørblad (`SM_TR_Sheriff_Door_*`) | 4000 | – | – | 4–6 | – |
| **I alt** | **52568** | **33475** | **15617** | 94 | |

UV0 er verdensskala i meter (materialets `uv_scale` gir flisingen). UV1 («Lightmap») er smart-projisert uten overlapp. UCX-bokser følger skall og bærende deler. Kollisjon ellers etter skjemaet.

Lysende plasser spillet styrer (kontraktens `glow`): `GlowReception`, `GlowCorridor`, `GlowDispatch`, `GlowOffice`, `GlowRecords`, `GlowWC` (taklys per rom), `GlowNight` (nattlyset), `DeskLampOffice`, `DeskLampRecords`, `DeskLampNight` (bordlamper), `DoorLampGlow` (natt), `SignLampGlow` (skilt), `MeterGlow`, `PilotGlow`, `PilotGreen`, `LineLamp` (instrumenter, alltid).

## Kilder og lisenser

- Geometri: egen, laget av skriptene her. Ingen Cosmos, Tripo eller andre kjøpte modeller, ingenting fra `Desktop/Gard-modeller-Blender`.
- `Tools/substation/meshkit.py` og møblene i `furn_base.py` (fra `Tools/townremodel/radio/rooms.py`): prosjektets egne.
- Toms basefargeteksturer (`Docs/Design/World/Textures_20261112`, ImageGen 12. november 2026, prosjektets egne): `town/stucco_beige`, `town/stucco_white`, `town/roof_tar`, `town/terrazzo`, `town/tile_green_cream`, `saro/concrete_floor`, `saro/ceiling_tile`, `saro/vct_floor`, `saro/block_int`, `saro/galvanized`, `farm/plaster_int`, `doors/wood_door`.
- Prosjektets prosedyrale kart (`Tools/townbuildings/textures`): Wood, Cloth, MetalPaint med normal og ruhet.
- Egne prosedyrale (`make_textures.py`): rennemerker, slitemerker, kork, trykkark (kalender november 1986, diplom, ti-koder, vaktliste), etterlysninger, fylkeskart, permrygger, mappefaner, instrument, flagg. All tekst og alle figurer er egne; ingen ekte personer, merker eller våpenskjold.
- Skrift i skilt: Blenders innebygde Bfont, gjort om til mesh.

## Materialplasser og teksturer til Unreal

`sheriff-materials.json` har én rad per plass med farge, ruhet, metall, `uv_scale` og kart (stier relative til utmappa, `textures/`). Feltet `wants` i raden sier hvilket kart plassen bør få i tillegg. Samlet (alle CC0 eller prosjektets egne):

| Plasser | Basefarge i dag | Bør få i Unreal |
|---|---|---|
| `Stucco`, `StuccoTrim` | Toms `town/stucco_beige` (v dekker 4,2 m vegghøyde, bare vannrett gjentak) og `town/stucco_white` | normal + ruhet fra Poly Haven `plastered_wall_04`; skittlag via `StainDecal` |
| `StainDecal`, `Scuff`, `StuccoJoint` | egne `T_Sheriff_Stain`, `T_Sheriff_Scuff` (alfa) | dekalmateriale (translucent, bare farge og ruhet) |
| `Concrete`, `Coping`, `FloorConcrete` | Toms `saro/concrete_floor` | Poly Haven `concrete_floor_02` / `concrete_wall_008` normal + ruhet |
| `RoofTar` | Toms `town/roof_tar` | Poly Haven `asphalt_02` normal + ruhet |
| `Plaster`, `PlasterDado` | Toms `farm/plaster_int` (dado tonet grågrønn) | Poly Haven `beige_wall_001` normal + ruhet; dado blankere |
| `BlockPaint` | Toms `saro/block_int` | normal fra blokkfugene i samme bilde |
| `Terrazzo`, `FloorVCT`, `FloorTile`, `WallTile` | Toms `town/terrazzo`, `saro/vct_floor`, `town/tile_green_cream` | ruhetskart med slitebaner mot dørene; normal fra fugene |
| `CeilingTile` | Toms `saro/ceiling_tile` | normal fra hullmønsteret |
| `WoodPanel`, `DarkWood`, `DeskWood`, `DoorWood` | prosjektets `Wood` med fargetone (har normal og ruhet) | Poly Haven `wood_table_001` (finér) og `dark_wood` |
| `EntryWood` | Toms `doors/wood_door` | normal fra samme bilde |
| `Upholstery`, `CoatCloth`, `KhakiCloth`, `GrilleCloth` | prosjektets `Cloth` | som i dag |
| `CabinetGrey`, `ShelfMetal`, `LockerGreen`, `RackGrey`, `ConsoleGrey`, `TxEnamel`, `ExitPaint`, `CoolerPaint` | prosjektets `MetalPaint` (hamret lakk) | Poly Haven `green_metal_rust` ruhet for slitasje i kanter |
| `Galvanized`, `Metal`, `Aluminium`, `SteelSash`, `Bars`, `Brass`, `Copper`, `StarGold` | Toms `saro/galvanized` eller ren farge | Poly Haven `rusty_metal_02` blandet inn ute |
| `Glass`, `WireGlass` | ren farge, alfa 0,14 / 0,45 | glass med skittlag i alfa; trådglass med rutenett i alfa |
| `Glow*`, `DeskLamp*`, `*LampGlow`, `MeterGlow`, `Pilot*`, `LineLamp` | egen `T_Sheriff_Meter` eller ren farge | emissive masker; `EmissiveFactor` styres av spillet |
| `Wanted`, `Prints`, `CountyMap`, `Cork`, `BinderSpines`, `FolderTabs`, `FlagCloth` | egne kart fra `make_textures.py` | som i dag (kan byttes mot Toms trykk) |

## Runde 2 (kritikerne: «ren skole eller klinikk, tomme gulv, leketøy på 1 m»)

- **Spill og kontrakt:** `closed_entry: E3`; figurplasser ute (`stoop_knock`, `stoop_step`, `car`, `patrol`) og inne (`notice_stand`, `hatch_stand`, `teletype_stand`); egen bruksplass og eget anker `reyes_file`; skjermen i kontoret flyttet og forlenget så skjulet er tett; to nattlysgrupper; `ground_props` (søppeltønne, skilt «SHERIFF VEHICLES ONLY»).
- **Heltegjenstander:** sambandskonsoll 90 × 45 cm med to skrå flater, åtte lysende velgertaster, volumknott per kanal, to VU-instrumenter, klokke og høyttaler; bordmikrofon med talebryter og spiralledning; nøkkelapparat med seks lysende linjetaster; rolodex, loggklippebrett, fotbryter, hodesett på krok; fjernskriver med tastatur, valse, papirrull og listepapir i kurv.
- **Ute:** sveisede gitter 5 cm ut fra veggen på braketter med rust; sekstakket stjerne på skive, «COUNTY SHERIFF / CALICHE SUBSTATION» i hevede serifbokstaver på malt bånd; kjøler med lameller og kanal, bardunfester, bekede skjøter; gassmåler; bokstaver i dørglasset; slitt lås på E3.
- **Inne:** arkivskapøy (fem firskuffers skap, én skuff åpen med Reyes-mappa), snorbundne bevisesker med røde lapper, skranke med trådglasskjerm, taleåpning og luke, port med stolper og skåte, maskinskrevne oppslag med krøllede hjørner, holdebenk i stål med D-ringer, kjetting og hengelås på våpenskapet, perkolator, kartbord, vaktbord med ladere, ventestoler, bokhylle.
- **Slitasje:** ulike merker per dør (lavt og ved skyveplata), gangspor i gulvet, vannskjold i ulik størrelse, gulnede plater som henger, rennemerker i ulik lengde.

## Avvik fra spesifikasjonen og bestillingen

- **Ingen celle, ikke eget avhørs-/pauserom eller lagerrom.** Spesifikasjonen sier «Ingen celler, kjeller eller våpenrom legges til» og har fem rom + WC. Bestillingen ba om holdecelle, avhørs-/pauserom og lager. Løst uten nye rom: holdebenk med håndjernsbøyle i korridoren, pauseplass i korridorens gateende, garderobe-, rekvisita- og lagerreol i korridoren, låst våpenskap (et skap) i kontoret. Lederen avgjør om spesifikasjonen skal fravikes.
- **Luka fra dispatch går til korridoren,** ikke til resepsjonen: spesifikasjonen legger korridoren mellom de to rommene.
- **Nedhengt himling 2,85** under spesifikasjonens tak på 3,20 (står i kontraktens `ceilings`).
- **Inngangen er inntrukket med pilastre og baldakin** på repos utenfor fotavtrykket (x 0 til 1,30); pilastrene står som vegger i kontrakten.
- **Antenna på taket** rekker til z 9,85; kontraktens `height` er parapeten (4,00).
- Navn følger skjemaet (`SM_TR_Sheriff_*`, `M_TR_Sheriff_*`). Taket ligger i skallet. Ingen utebenk og ingen trinn: bakken foran modelleres av spillet.
- **Ingen asfaltplate, hjulstoppere eller nettinggjerde** (runde 2, punkt 4): parkeringen foran er den eksisterende, og et gjerde ville kuttet 2,00 m-gangen rundt bygget. To terrengdeler i stedet (`ground_props`).
- **Sløyfa rundt oppbevaringsskjermen er 1,03 / 0,93 m,** ikke 1,40: en 1,9 m skjerm i et 3,85 m felt; med 1,40 på begge sider ble skjermen 1,05 m og skjulte ingen.

## Gjenstår

- Unreal-import, materialer i motoren, lys og gange i spillet.
- Viktige gjenstander (basestasjon, skrivemaskin, fjernskriver, våpenskap) etter referansepakke-regelen; i dag er de enkle, originale modeller.
- Normal- og ruhetskart til Toms basefarger. Sømløshet er ikke kontrollert.
- Tekst på dørglass, tavlekort og instrumentskalaer utover teksturene.
- LOD2 av rommene er grove former.
