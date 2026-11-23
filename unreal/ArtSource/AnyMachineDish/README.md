# AnyMachine-parabolen (ANYMACHINE-20261120, objekt 2)

**Status:** modell, baking og FBX ferdig og målt i Blender; ikke importert eller sett i Unreal · **Laget:** 22. november 2026 · **Metode:** [ANYMACHINE_PIPELINE](../../../Docs/Active/Guides/ANYMACHINE_PIPELINE.md) · **Referanser:** Codex' ark i `~/scratch-bm/refs/anymachine-20261120/dish/` (turn.png og close1–3.png, ikke i Git)

En parabolantenne med fot, drev og koblingsboks, bygd som kode i Blender 5.2 (bpy, prosedyralt og originalt). Ingen piksler fra arkene og ingen innhentede mesher er brukt. Bare skriptene, denne filen og tre små forhåndsvisninger ligger i Git. FBX, teksturer, `.blend` og rapporter ligger i `~/scratch-bm/anymachine-dish/`.

![3/4 bakfra, elevasjon 58](previews/anydish_34.png) ![Fra siden, elevasjon 60](previews/anydish_left.png)

Sammenligningene side om side med arkene ligger i `~/scratch-bm/anymachine-dish/renders/compare_34.png` og `compare_left.png` (arkene skal ikke i Git).

## Deleliste

Mål i meter, Blender Z opp, +Y er nord (dit parabolen peker ved asimut 0 og lav elevasjon), +X er øst.

| Del (FBX) | Nivå i spillet | Origo | Innhold |
| --- | --- | --- | --- |
| `SM_AnyDish_Base` | 0, står stille | bakken, midt under | betongfot 1,70 × 1,70 × 0,30, stålplate med åtte ankerbolter, dreiesokkel med åtte knær, asimutdrev (girkasse, motor med brems, tannhjul opp i kransen, sveivhylse), endebryter, kabelrør ut av sokkelen og ned i bakken |
| `SM_AnyDish_Azimuth` | 1, dreier Rz(−asimut) | aksen, 0,62 over bakken | tannkrans (36 tenner), åttekantet søyle med stivere, dreieskive, gaffel (V-armer, tverrbjelke med blank nummerplate, stolper, to lagerhus som akselen går gjennom), elevasjonsdrev øst (brakett, girkasse, tannhjul, motor med kjøleribber og brems, sveivhylse, to endebrytere), leider med bur bak (−Y), grå koblingsboks med dør, hengsler og lås, rør ned i sokkelen, signalkabel fra akselenden ned til boksen |
| `SM_AnyDish_Elevation` | 2, vipper Rx(−(90−elevasjon)) | elevasjonsakselen, 2,62 over bakken | aksel, endedeksel med kabelgjennomføring, klemmer, vugge og navplate, tannsektor (18 tenner, −100° til +15°) |
| `SM_AnyDish_Dish` | 2, som over | som over | reflektor 4,0 m (f/D 0,38, toppunkt 0,55 foran akselen), rullet kant med 24 bolter, 16 ribber og en ringribbe bak (3 og 6 mm inn i panelet), nav med boltsirkel, matehorn med krage, tre stag, LNA-boks, rød lampe på toppen (spillets varsellys), koaksialkabel ned staget og langs en ribbe til navet |

I hvileposisjonen (asimut 0, elevasjon 90) åpner reflektoren seg mot +Z. Lavere elevasjon vipper den mot +Y. Det er spillets egne rotasjoner (`AS47Web::DrawDishes`) gjennom den målte FBX-løypa: Blender (x, y, z) m blir UE (x, −y, z) cm, og three (x, y, z) blir UE (x, z, y).

Detaljer under ca. 8 mm finnes bare i normalkartet: nagler og skjøter på panelene (16 radielle, ringskjøter ved 1,15 og 1,96 m), groper i betongen. Bolter, tenner, kjøleribber og hengsler er ekte geometri.

## Tall

| Del | LOD0 | LOD1 |
| --- | ---: | ---: |
| Base | 1 132 | 436 |
| Azimuth | 2 292 | 916 |
| Elevation | 704 | 280 |
| Dish | 4 368 | 1 746 |
| **Per antenne** | **8 496** | **3 378 (39,8 %)** |

- Budsjett: under 12 000 trekanter per antenne, LOD1 rundt 40 %. Alle 27 på LOD0 er 229 392 trekanter; LOD1 tar over ved skjermstørrelse 0,15.
- Mål: reflektor 4,0 m (4,08 m over den rullede kanten), betongfot 1,70 m, asimutlager 0,62 m, elevasjonsaksel 2,62 m, lampetopp 2,47 m ut langs siktelinjen (5,09 m over bakken ved elevasjon 90). Laveste kant ved elevasjon −5: 0,49 m over bakken.
- Tekstur: to 2K-sett, 218 piksler/m på reflektorsettet og 244 piksler/m på mekanikken (UV-dekning 48 og 44 %).
- Kollisjonssveip: 169 stillinger (elevasjon −5 til 90, asimut hver 30. grad), ingen deler gjennom hverandre.
- FBX lest inn igjen i Blender: trekanter, mål under 1 mm, én materialplass og UV på alle åtte filer; asymmetrimerkene stemmer. Rapporter: `reports/build.json`, `reports/readback.json`, `exports/manifest.json`.

## Slitasje 1986

Bakt fra prosedyrale materialer (`anydish_look.py`) til to 2K-sett: `Dish` (reflektor, ribber, mating) og `Mech` (fot, søyle, gaffel, drev). Hvert sett har basisfarge (sRGB), ruhet og normalkart (OpenGL for Blender, `_N_DX` med snudd grønnkanal for Unreal).

- Falmet, kremhvit maling med flekkvis bleking; grå og olivengrønn maling på stål og girkasser.
- Avskallede kanter (Bevel-normal mot sann normal), og noen få steinslag på flatene.
- Støv i caliche-farge på det som vender opp ved spillets hvileposisjon (elevasjon 32), og i sprekker (AO, bare egen del, slik at det ikke skygger feil når delene dreier).
- Litt rust i fuger, rundt naglene og på boltene; tannhjul i mørkt, fettete stål.
- AO er bakt mildt inn i basisfargen.

## Kjøring

```sh
cd unreal/ArtSource/AnyMachineDish
B=/home/tom/.local/bin/blender
Q="python3 /home/tom/.claude/skills/signal47-nattskift/scripts/q.py"
$B -b --factory-startup --python anydish.py -- --stage build      # geometri, UV, LOD1, kollisjonssveip (ingen render)
$Q $B -b --factory-startup --python anydish.py -- --stage bake    # 2 × 3 bakinger, FBX + manifest
$Q $B -b --factory-startup --python anydish.py -- --stage render  # 3/4 og side ved siden av arket, øyehøyde, LOD1
$B -b --factory-startup --python anydish.py -- --stage verify     # FBX lest inn igjen og målt
```

`--stage export` skriver FBX og manifest på nytt fra den bakte fila uten ny baking, og `--stage previews` lager de tre små bildene i `previews/` fra renderne. Stadier kan kjedes i én kø-kjøring: `--stage bake+render`.

`ANYDISH_OUT` (standard `~/scratch-bm/anymachine-dish`) og `ANYDISH_REF` (arkene) kan overstyres.

## Import til Unreal

```sh
unreal/ArtSource/AnyMachineDish/import.sh
```

Skriptet venter ikke; det stopper hvis Unreal kjører (`unreal_guard.py require-idle`). Det importerer til hovedkopien (`S47_PROJECT` overstyrer) under `/Game/RadioArray/AnyDish/` (fire mesher med LOD1, to materialer, seks teksturer). Det gjenbruker radioarrayens målte importør (`Tools/radioarray/import_assets.py`, bare aksesonden), så koordinatpolicyen er den samme. Materialene settes for ISM, Nanite er av, kollisjon er kompleks som enkel, og LOD1 tar over ved skjermstørrelse 0,15. Rapporten (`reports/unreal-import.json`) kontrollerer størrelse og senter i cm mot Blender-kontrakten. `/Game/RadioArray` er allerede i `DirectoriesToAlwaysCook`.

## Kobling i spillet: `s47.look.AnyDish`

Standard **0**: dagens forfattede VLA-lignende array, uendret. **1** (lest når verden bygges, for eksempel `-ini:Engine:[ConsoleVariables]:s47.look.AnyDish=1`): de 27 antennene tegnes med AnyMachine-parabolen hvis alle fire meshene finnes, ellers blir dagens array stående med en advarsel i loggen.

- `S47AuthoredArray.cpp`: velger meshsettet, fire instanserte deler (Dish og Elevation på nivå 2), én sentrert betongforlengelse under foten, og setter `AS47Web::DishRig`.
- `AS47Web::FDishRig` (`S47Web.h`): aksene, lampen, skålens senter, radius, albumpunktet og meshskalaen. Standardverdiene er dagens tall (7,8 / 4,6 / 9,2 / 1,1 + 81/28,8 / 9 / 9 / 1).
- `DrawDishes` (`S47Web.cpp`), de røde lampene (`FS47DishArray::BeaconAt`), flomlysenes sikte (`S47Lighting.cpp`), «dishes follow» (`FS47Dish::Axle`) og albumets innramming (`S47AlbumSubjects.cpp`) leser riggen. Med 0 er alle tall de samme som før.
- Meshene tegnes 1/0,85 ganger størrelsen, så eksportens antenner med skala 0,85 blir 4,0 m (S-03 med 0,9 blir 4,2 m).

## Størrelsen må Tom avgjøre

Dagens antenner er 18 m × 0,85 = **15,3 m** med asimut 6,6 m og elevasjon 10,5 m over roten. Bestillingen og arkene sier **4 m**, med drev og koblingsboks i hånd- og øyehøyde, slik at reparasjonen blir noe man ser og følger. Derfor er AnyMachine-parabolen bak en cvar som står av. Den endrer silhuetten av hele arrayen sett fra SARO. Skal arrayen beholde størrelsen, må det bygges en egen stor variant der leider, bokser og bolter beholder menneskelig størrelse; å skalere denne modellen opp gir en tre meter høy koblingsboks.

Ikke lest av riggen (verdt å se på ved 1): `S47Happenings.cpp` (et punkt 18 m over antennen), `S47ArchiveDishes.cpp` (lyd 6 × skala over bakken), `S47ArrayWearTest.cpp` og `S47FirstHourTest.cpp` (prøvenes sikte mot 7 og 9 m), `S47FirstDay.cpp` (lamper som ikke tegnes). Spillerens gangkollisjon rundt antennene kommer fra eksporten og er laget for den store sokkelen.

## Kontroll og neste runde

- Kollisjonssveip: elevasjon −5 til 90 og asimut hver 30. grad, ingen deler gjennom hverandre.
- FBX lest inn igjen: trekanter, mål (under 1 mm), én materialplass, UV, og asymmetrimerker (lampen øverst ved hvile, motoren øst, leideren bak).
- Asset-QA (`blender-skills/scripts/run_qa.py`, lokalt med `--factory-startup` gjennom `q.py`): før 3. runde 50 z-fight-par i Azimuth, 16 i Base og 18 «flytende» deler på Dish (og på LOD1: 8 par og 2 løse biter i Azimuth, 4 skjulte løse biter i Azimuth og Base); etter: ingen z-fighting og ingen løse eller skjulte løse deler i noen av de åtte FBX-ene. Rapporter i `~/scratch-bm/anymachine-dish/qa/` (`before`, `after`, `after_mirror`).
- Tredje runde (22. nov.) etter QA: lagerendene og kappen på gaffelørene lå i samme plan (flimmer på ørene sett fra siden), kappen er nå 5 mm smalere i hver ende; røret og pakkboksen under koblingsboksen og knærne og bunnen av dreiesokkelen lå i samme plan, de starter nå inne i boksen og platen. De 24 kantboltene stod 2–3 mm ut fra kanten og sitter nå 4 mm inn i den (9 mm ute). Ribbene, ringribba og navet fulgte den ideelle parabolen, ikke de flate panelene: ringribba hang 6–8 mm under panelene hele veien rundt, ribbene 4 mm ved hver stasjon, og navets flate topp kom 3 mm gjennom reflektorflaten midt på. Nå følger de den fasetterte baksiden 3 mm (ribber) og 6 mm (ringribbe, nav) inn i det 12 mm tykke panelet, og koaksialkabelen ligger inntil ribba. LOD1-decimeringen løsnet tre småting: døra på koblingsboksen (en løs flis 4 mm fra boksen) er nå bare med på LOD0, leiderens avstandsstykker griper rundt vangene i stedet for å møte dem flate mot flate, og kabelrøret fra sokkelen starter 4 cm inne i den. Ingen mål, dreiepunkter eller asymmetrimerker er endret.
- Gjenstående QA-meldinger er falske alarmer: z-fight mellom LOD0 og LOD1 (de ligger oppå hverandre i `.blend`-fila), «laveste punkt» per FBX (origo er dreiepunktene, og kabelrøret går 0,2 m ned i bakken), skjulte rygg-mot-rygg-flater mot platen og boksene (bare advarsel), og «missing texture file» når FBX-ene leses inn der de ligger (FBX-en lagrer en absolutt sti som Blenders importør leser som relativ; Unreal-importen tar teksturene fra manifestet med `import_textures` av).
- Andre runde (22. nov.) etter sammenligningen med arket: tydeligere slitasje (støv i bunnen av skåla, skitt i skjøtene, rust rundt naglene, regnstriper, flekker i betongen) og bredere gaffelører under lagrene.
- Gjenstår til neste runde, etter at Tom har sett den i spillet: nummer per antenne (dekal eller egendata per instans, i dag er skiltet blankt), kraftigere søyle og nav som på arket, nærbildene fra close1–3 (smørenipler, jordingsstropp, kabelsløyfe), og en kritiker i spillet.
