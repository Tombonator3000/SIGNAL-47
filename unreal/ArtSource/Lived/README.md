# Lived: kilden til SARO-romenes og bygningenes bruksspor

Originale bpy-skript for `/Game/Lived` (T16-15, 7. november 2026): kontrollrommets og korridorens møblering (`control_dressing.py`), SARO utvendig (`saro/build_saro.py`), gårdshuset (`house/`) og byens teksturer (`town/`). Laget for SIGNAL / 47; teksturene genereres av `lived_tex.py`, `lived_paper.py`, `vct_floor.py`, `house/house_tex.py` og `town/town_tex.py`. Ingen nedlastede modeller eller bilder.

Kopiert inn fra arbeidsmappa 9. november 2026 (M6, DALE-WINDOW-20261108), der den bare lå i en midlertidig mappe. Mappestrukturen er arbeidsmappas `src/`: `geo.py` og `import_lived.py` ligger her, byggeskriptene i undermapper. `run_blender.py`, `run_import.py` og `runall.sh` forventer `src/` under seg; kjør dem fra en mappe med denne strukturen, med Blender 5.2 og bak prosjektets motorreservasjon (`~/.claude/skills/signal47-nattskift/scripts/q.py`). Bilens skript er ikke med: bilens modell er lisensiert og holdes utenfor Git.

- `saro/build_saro.py`: blokkhuden 6 mm utenpå veggene. 9. november fikk anneksets sørvegg åpning for Dales vindu (x -0,55..1,30, y 1,08..2,40, samme mål som `S47OfficeWindow.cpp` skjærer), og smussbåndene går rundt det.
- Import: `run_import.py saro <src>` skriver bare under `/Game/Lived/Saro` og en rapport i `Saved/lived-saro-import.json`.
- `saro/build_saro.py -- shell [render]` (SARO-SHELL-20261127): skallet som webmodellen fortsatt tegnet, som `SM_Lived_SaroShell` i settet `shell` (`/Game/Lived/Shell`, `lived-shell-contract.json`, `lived-shell-materials.json`): takdekk (asfalt og grus), kontrollrommets 25 cm brystning med innside, kantlist og beslag, nedløpshoder og overløp, ventilasjon og lufterør, kondensatorens fundament med bryter og ledningsrør over brystningen, vinduskarmer og -brett, dørkarmer og dryppbeslag. UV i meter; flatene er FAB-instansene på `M_TR_Surface` (1/2 m per rute, samme 1024 px/m som blokkhuden). Ingen kollisjon. `render` lager leire-, materiale- og rutebilder (Cycles CPU) til `S47_SHELL_PICS`. Spillet: `s47.look.SaroShell` (1 standard; 0 = webtaket som før) i `S47Lived.cpp`.

## Bilen (D46-7, JEEP-FORM-20261108, 10. november 2026)

Spillerens Jeep er Toms egen Tripo-modell med Codex' kabin- og hjuldeling; kilden er lisensiert og ligger utenfor Git. Den 10. november ble fronten og hekken bygget om som en generisk kompakt 4x4 fra tidlig 1980-tall uten varemerker: avrundede forskjermer med buet hjulåpning og rullet kant, flatt panser med svak hvelving og midtrygg, rektangulær grillåpning med netting bak en malt ramme (ingen spalter), runde lykter i kromringer på spillets målte lyktepunkter, stålkanal foran og bak, og reservehjul stående på bakluka. Hjulnav, radier, lyktepunkter, førerøye, kabindeler og målestokk/akser er uendret.

- Byggskript, blend, glb, før/etter-bilder og importrot: `~/Documents/ChatGPT/Signal 47/modeller/jeep-20261110/` (`build_jeep.py`, `render_views.py`, `import-root/`).
- Import: `unreal/ArtSource/Lived/import_truck.sh [importrot]` kjører `run_import.py truck <rot>` bak motorreservasjonen (Nanite av, tre LOD-er, uten kollisjon) og leser `Saved/lived-truck-import.json`. Kontrakten her (`lived-truck-contract.json`) er den samme som i importroten.
- Selvtesten `FS47Fleet::Audit` kontrollerer at begge lyktepunktene ligger på den importerte kroppen.

## Fototeksturer (TEXTURES-PHOTO-20261112, 12. november 2026)

`../photo_tex.py` er felles fotoinngang for byggenes teksturskript (generalisert fra bensinstasjonens `gs_photo.py`): hele blokker/fliser klippes ut, aksene som ikke fliser kryssfades, bildet gjentas til det spennet UV-ene allerede bruker, fargen kan trekkes mot den gamle malte teksturen (materialer som toner en delt tekstur), og ruhet og relieff leses fra bildet. Bildene ligger utenfor Git i `~/scratch-bm/refs/textures-20261112/` (`S47_PHOTO_DIR`); uten bilde, eller med `S47_PHOTO_OFF=1`, lages den malte teksturen som før.

- SARO: `lived_tex.py` (blokkhuden ute), `../EastWing/Props/Textures/build_textures.py` (kremblokk, betong, grønn lakk, galvanisert) og `../Office/build_office.py` (vegg, takplate, gulvflis; `photo_tex.py saro` skriver de samme filene uten Blender). Østfløyens egen murvegg (`EW_Shell_Masonry`) skrives av `photo_tex.py saro <utmappe>` til samme utmappe som `lived_tex.py` (utenfor Git) og legges bare over teksturen; skallets importør og CC0-kildesett er urørt. Kontrollrommets gulv (`vct_floor.py`) er beholdt malt: det er ett bilde av hele rommet med gangspor, brennmerker og kaffe.
- Kjøres utenfor Blender med en Python som har numpy, for eksempel `/home/tom/stable-diffusion-webui-forge/venv/bin/python3 lived_tex.py <utmappe>`.
- Inn i spillet: `python3 ~/.claude/skills/signal47-nattskift/scripts/q.py python3 unreal/ArtSource/run_photo_tex_import.py saro <utmappa>`. `photo_tex_import.py` legger bare PNG-ene over de eksisterende teksturassetene (samme navn, materialer og mesher urørt), beholder sRGB/komprimering og setter største størrelse: 2048 for vegger og gulv en går tett på, 1024 for små flater. Rapport i `Saved/photo-tex-import.json`.
- Caliche (13. november 2026): byens materialer er egne grafer som toner ni felles, nesten hvite malte teksturer over meshenes 1 m-UV-er. `photo_tex.py town <utmappe>` skriver ti teksturssett og `town-photo.json` (tabellen `TOWN`: bilde, spenn, materialfamilier og toner) til en mappe utenfor Git, for eksempel `~/scratch-bm/refs/textures-20261112/_out/town`. `run_photo_tex_import.py town <utmappa>` kjører `photo_town_import.py`, som importerer settene som `/Game/TownBuildings/Materials/Textures/T_Town_Photo<Sett>_<rolle>` og bygger de navngitte materialenes grafer på nytt rundt bildet (samme asset og parameternavn; mesher og materialplasser urørt). Bildet legges i meshens eget rom, ikke over UV-ene: langs veggen og opp fra gulvet, flatt på tak og gulv. Med `band` gjentas bildet ikke oppover, så støvbåndet blir ved bakken. Hovedmaterialets tone går halvveis (`TOWN_PULL`) fra bildets farge mot den gamle; lapper, sokkel og slitte bord beholder sitt gamle forhold til hovedmaterialet. `MI_Homes_*` er instanser og kan ikke bytte tekstur: veggene får ny forelder (`M_Town_PhotoStuccoTan`, `M_Town_PhotoStuccoCream`).
  - Kirkens bord er geometri med 15 cm synlig bord fra z 0,33 m: ti hele bord av bildet legges bord på bord (`phase`). Bølgeblikkets profil er også geometri: bildets riller tas ut (`notch`), rust og striper blir. Terrassobildet har to farger: én rute av hver.
  - Beholdt malt: kirkens tegl (en rad modellerte stående stein, ingen vegg for `brick_red`; skolen har en), vaskeriets gulv (30 cm vinylruter lagt som geometri i to materialer; `tile_green_cream` er en keramisk veggflis med bånd), klokkebronse og galvaniserte beslag, og tynne tonede overlegg (striper, sprekker, skitt).

## Gårdens rekvisitter (FARM-AIR-20261106-13, 18. november 2026)

**Status:** Kilde bygd og kontrollert i Blender (leire/tekstur-ark og innpassing mot låvens og maskinskjulets FBX). Spillkoden er syntakssjekket. Ikke importert i Unreal, ikke bygget, ikke sett i spillet. **Gjelder:** `/Game/Lived/Farmyard`, `S47FarmDressing.cpp`. **Sist kontrollert:** 18. november 2026.

`farmyard/` er Alderete-gårdens arbeidsrekvisitter, 31 egne prosedyrale modeller uten nedlastinger: høy (firkantballer, presenningsstakk, rundballer, fôrring), traktor, skålharv, hjulrive, dieseltank på stativ, propantank, dyrehenger, lasterampe, rørgrinder og rørpanel, piggtråd på einerstolper, fôrkrybbe, saltstein, hundehus, hønsehus, klessnor, skrothaug, trillebår, brenntønne, vedstabel, vannpost, stemme (headgate) og vanningsrør, og tre innredninger som legges over byggene i byggets egne mål: våningshuset (caps og lasso på knaggrekka, støvler, kalender april 1986, CB-basestasjon, børsehylle, familiebilder, barnetegning på kjøleskapet, oppvask, leker), låven (høy på bakken og på lemmen, fôrsekker, saler, hodelag, arbeidsbenk, redskap) og maskinskjulet (verktøytavle, olje, fat, dekk). Huset har to innredninger: `HouseDressing` for enetasjeshuset og `HouseDressingV2` for Toms toetasjes skall (`-S47FarmV2`, i `plan.py`s mål). V2 har rom, men ingen møbler ennå, så der står alt innenfor 0,3 m fra en vegg eller ligger flatt (tepper): ingen nye fotavtrykk og ingen endret rute. Senger, bord og sofa hører til ALDERETE-V2 trinn 4.

| Fil | Innhold |
|---|---|
| `yard_props.py` | Selve modellene over `geo.Geo`. Egen boks og dreiing der `geo` sin snur flater innover eller lager trekanter uten flate. |
| `yard_tex.py`, `yard_atlas.py` | Egne kart: høy (BC/N/R), slitt lakk (tones per materiale), rust, strie og trykkatlaset (kalender, fôrsekk, caps, avis, plakat, bilder). Prosjektets egne skrifter, oppdiktede navn, ingen ekte merker. |
| `build_farmyard.py` | Bygger alt, eksporterer én FBX per modell og skriver `lived-farmyard-contract.json` og `lived-farmyard-materials.json`. `sheet` rendrer hvert objekt fra to sider, `qa` legger innredningene inn i låvens og skjulets FBX. |
| `dry.py` | Samme geometri uten Blender: trekanter, mål og trekanter uten flate. |
| `layout.py` | **Plasseringen.** Tabellene for rekvisitter, gjerdeløp, innredninger og hindringer, kontrollert mot det spillet bruker på gården (ranchveien, hjulsporene, låvegangen, oppdragets punkter, kuene, dørene, prøvenes gangruter). `--cpp` skriver `S47FarmDressingRows.inl`. |

```sh
<python med numpy og Pillow> farmyard/yard_tex.py ~/scratch-bm/farm-real-20261118/textures
python3 farmyard/dry.py && python3 farmyard/layout.py --cpp
blender -b --python farmyard/build_farmyard.py -- sheet qa      # bak motorreservasjonen, omtrent 15 sekunder
```

Import (fra `unreal/Signal47`, bygd editor, ingen annen tung jobb, gjennom køen):

```sh
python3 Scripts/unreal_guard.py require-idle && "$HOME/.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PWD/Signal47.uproject" -run=pythonscript -script="$PWD/../ArtSource/Lived/import_lived.py" -S47LivedSet=farmyard -S47LivedRoot="$HOME/scratch-bm/farm-real-20261118" -nullrhi -unattended -nosplash -NoSound -AllowCommandletRendering
```

Rapporten er `Saved/lived-farmyard-import.json` (`status: PASS`). Gjenbrukte materialer er gårdsbyggenes (`/Game/FarmBuildings/Materials`). I spillet brukes også tre modeller prosjektet har fra før: pickupen `pickup_c10_1966` (Raphael Baget, CC BY 4.0, alt i rulleteksten) og østfløyens egne `SM_EW_TyreStack` og `SM_EW_JerryCans`. Hver rad står for seg: mangler en modell (for eksempel pickupen), utelates bare den raden og dens egne hindringer. Gjerde- og rørløp tegnes som instanser av én mesh per løp. Uten importen, eller med `-S47FarmDressingOff`, står gården som før og ingen hindring legges inn. Selvtesten (`S47FarmDressing::SelfTest`) kontrollerer hindringene mot spillets egne tall for låvegangen, ranchveien, fôrskjulets dør, vindmølla, begge husene og dørene deres, og etter import mot hver modells egne mål; halv import eller rader som ikke plasseres gir FAIL. FBX, teksturer og bilder ligger utenfor Git.
