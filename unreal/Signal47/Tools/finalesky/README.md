# UFO og cloud tank i SC13

> **Status 19. november 2026:** Story-kapitlene er fjernet (REFACTOR-G2-20261119), og med dem `S47FinaleSky.cpp`, kapittel seks og alle `-S47Finale*`-flaggene. Ingen kode laster `/Game/FinaleSky` lenger, og mappa kokes ikke (skive H). Teksten under beskriver den tidligere løsningen og verktøyene som bygde den; den er beholdt som kildearkiv. Oppstartskommandoene som gikk gjennom kapittel seks er tatt ut. Om verktøyene, `Content/FinaleSky` og `ArtSource/FinaleSky` skal slettes eller gjenbrukes i Freeform, er ikke avgjort.

Den aktive visuelle koblingen ligger i `S47FinaleSky.cpp`. Den følger Chapter6 sin fase ved C8.15 og legger ingen ny progresjonsport på eldre lagringer. EVENT beholder47sekunder, uttrekket34sekunder, og den opprinnelige sluttsekvensen med1947-foto er urørt. `-S47FinaleSkyOff` beholder den tidligere avslutningen.

Fartøyet er opakt. To lokale volum tegner bare kubenes utgangsflater med reversert culling og deaktivert vanlig dybdetest. Strålemarsjen avsluttes ved faktisk SceneDepth, så sky foran skroget skjuler det og sky bak skroget klippes. Skyene bruker samme translucency-pass som stjernene, med sortering mellom stjerner og nær glassgeometri. Bare skymaterialet har variabel shading rate avslått, slik at Low beholder jevnere silhuetter. Lateral åpning skjer i fase5..21; første150m løft følger åpningen, resten av valgt totalhøyde følger en sen quintic-kurve i fase40..68. Fluidfoldene bruker fortsatt samme faseklokke.

Historieklokke og globalt daggry endres ikke. En lokal værvekt lar vanlige volumskyer, malt Low-vær og cirrus vike gradvis under innkjøringen; finale-bankene tar over uten en ny global skyinnstilling. Værkompensasjon i skylight og det skyspesifikke lyset følger samme vekt. Når native vær er helt skjult, brukes eksisterende posisjonsfulgte capture ved endring; synlig vær gjenoppretter vanlig sanntidscapture. Ved Hide, manglende art eller himmelbytte går vekten tilbake til1. Den private stjerne-MID-en får mindre diameter på de lyseste punktene og et lokalt dimmegulv, gradvis under innkjøringen og gjennom uttrekket. Originale stjernekoordinater og hullet beholdes; gammel og ny himmel nullstilles ved cleanup. Hjørneklokken går ut av bildet når kameraet forlater bilen; EVENT beholder47sekunder og teksting/pause har egne widgeter.

En svak lokal kabinfylling og renderkopier av de eksisterende rattdelene gjør den tomme bilen lesbar under første uttrekk. Originalrattet og originalmaterialene er urørt; kopiene vises bare når den faktiske utvendige fitted-kabinen er synlig. Første kameraposisjon ser litt ned fra førersiden når finalearten er klar. Mellompartiets siktelinje heves mot horisonten og6.5..13 samt13..21sekunder bruker eased slerp mellom enderetningene, mens kamerabanens posisjoner, 34 sekunder og siste blikk ved031°/48° beholdes. Fallback beholder den tidligere regien.

Tidligere himmelbesøk skjules og får frosset observasjonsklokken mens C6 er aktiv. To private bakke-MID-er fjerner de overlappende coarse/ribbon-nettenes ulike vertexfarger under finalen; overflatetekstur og originalgeometri beholdes. Bare disse to komponentenes egen skyggekasting dempes under finalen for å fjerne den grove rutenettflaten i lav sol; de mottar fremdeles andre skygger. En egen kopi av det faktisk aktive bakkematerialet jevner samtidig de svake normalhelningene mellom coarse og ribbon. Full korreksjon gjelder til2°, fases ut til4° og roterer den opprinnelige normalen med bevart mikrovinkel. Den tar den faktiske normalutgangen og dens kanal, uten å forutsette en nyere importgraf. Originale parameterverdier og alle statiske brytere beholdes; bare de to private finale-MID-ene setter `FinalePlanarNormal=1`. `GroundPlanarNormal=0` gir den eksakte opprinnelige normalbanen. Verktøyet `update_ground_material.py` lagrer bare `M_S47_FinalGround` og `MI_S47_FinalGround` og kjøres på nytt etter endring av Web-grunnmaterialet. Eksakte originalmaterialer og CastShadow-flagg gjenopprettes ved cleanup. Negativ fill demper native sol-, sky- og månelys bare i den aktive Roswell-visningen; dette er et regigrep, ikke et fysisk skyggeavtrykk.

## Arbeidsløype

Root kjører én tung jobb om gangen gjennom felles reservasjon og `Scripts/unreal_guard.py`. Kommandoene her er payload til den løypen. En aktiv spilløkt eller fremmed prosess skal ikke stoppes. Ingen kjøpte eller eksterne assets inngår i disse kildene.

`bake_clouds.py` lagrer egen redigerbar Blender-kilde og OpenVDB-cache i en ny outputmappe. Felles simulasjonskilde er [CloudTank-wavelet-v2](../../../ArtSource/FinaleSky/CloudTank-wavelet-v2/README.md), fra `cloud-wavelet128x2-v01`: base 128 med wavelet-noise ×2, 96 rammer og valgte rammer 48/72/96. Vorticity er 0.18, tetthetsoppdrift -0.14 og rotorer av. Databaken etterfølges av noise-baken; pakkeren leser `cache/noise/fluid_noise_####.vdb`, griden `density_noise`.

```sh
OMP_NUM_THREADS=6 blender -b --factory-startup -t 6 --python Tools/finalesky/bake_clouds.py -- --output /ny/cloud-kilde --resolution 128 --noise-scale 2 --noise-strength .35 --noise-pos-scale 2 --noise-time-anim .1 --atlas-size 256 --bit-depth 16 --frames 96 --picks 48 72 96 --vorticity .18 --buoyancy -.14 --vortex-strength 0
```

`pack_clouds.py` leser den faktiske VDB-tettheten, kontrollerer aksene mot VDB-accessor og gir valgte rammer felles koordinater/normalisering. Den aktive kilden er 256³, lagret som 16×16 Z-snitt i 4096×4096 lineære 16-bits gråtoneatlas. Standard uten noise beholder 128³/8-bit som alternativ. Datarekkefølgen er `density[z,y,x]`, X raskest, flis `(z % 16, z // 16)`, PNG-rader fra lav til høy Y. Ytterste texler er tomme. `atlas.json` oppgir faktisk kildeboks og tetthetsskala. NPY/VDB og Blender bevares som produksjonskilde. Små `BLENDER-density-projections` er datavisninger, ikke render eller Unreal-bilder.

Importer tre valgte atlas til egne Texture2D/VolumeTexture under `/Game/FinaleSky/Clouds`:

```sh
S47_CLOUD_ATLAS=/ny/cloud-kilde/atlases/atlas.json UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=Tools/finalesky/import_cloud_volumes.py -AllowCommandletRendering -RenderOffscreen -unattended
```

Importøren lagrer bare egne assets. Aktiv 16-bits kilde bruker `TC_HALF_FLOAT`, sRGB av, clamp, ingen mipmaps og eksplisitte 256×256 fliser. Filene heter `V_S47_CloudDensityA/B/C` og har egne atlas som kilde. Metadataen `S47DensityScale=2` føres videre til materialets `DecodeScale=2`, som gjenoppretter kildetettheten fra normaliserte atlas.

De aktive volumene er importert og faktisk RHI-avlest som 256³ `PF_R16F` etter et tegnet bilde. GPU-format og dimensjoner leses direkte fra `TextureRHI`. `Blueprint_GetBuiltTextureSize` beregner målplattformstørrelsen, og registryens `Format` kan vise en mellomressurs etter reimport; disse er konfigurasjonsinformasjon, ikke GPU-bevis.

`update_materials.py` bygger bare egne fartøy-/skymaterialer. Den velger `cloud_volume.hlsl` når de tre volumene finnes, ellers `cloud_field.hlsl`. `S47_CLOUD_FIELD=volume` krever volumene; `analytic` velger referansefeltet. Kjør med rendering tillatt, uten NullRHI:

```sh
S47_CLOUD_FIELD=volume UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=Tools/finalesky/update_materials.py -AllowCommandletRendering -RenderOffscreen -unattended
```

Det opprinnelige trefeltet har 18 innganger: de 13 opprinnelige pluss `DensityA/B/C`, `Density` og `DecodeScale`. To naboframes interpoleres i eksplisitt Chapter6-fase, med24sekunders kildeforskyvning mellom bankene for mindre gjentakelse. Derivater og lysprober leser samme 3D-tetthet; små slør får forsiktig feltwarp. Det analytiske feltet er et eget alternativ, uten fluidteksturer. Editor-runtime etterspør de egne shaderkartene med `EnsureIsComplete` før plassering. (`/Game/FinaleSky` er tatt ut av cook, se status øverst.)

Aktiv avspilling bruker [CloudTank-sequence-v3](../../../ArtSource/FinaleSky/CloudTank-sequence-v3/README.md): ni frames48/54/60/66/72/78/84/90/96 fra den samme bevarte noise-cachen, med uendret kildeboks og DecodeScale2. `pack_clouds.py --frames 48 54 60 66 72 78 84 90 96 --size 256 --bit-depth 16 --cache-kind noise` pakker til en fersk outputmappe. `S47_CLOUD_SEQUENCE_ATLAS=/ny/atlas.json` velger de ni separate atlas-/volumparene i `import_cloud_volumes.py`, bare under `/Game/FinaleSky/CloudSequence`. Alle ni faktiske TextureRHI-er er bekreftet som256³ PF_R16F.

`update_sequence_material.py` dupliserer bare det egne skygrunnmaterialet til `M_S47_FinalCloudSequence` og bruker `cloud_volume_sequence.hlsl`, med `FrameMix` som inngang19. Runtime holder ni sterke teksturreferanser, binder bare et nabopar til hver private bank-MID og beregner blandingen fra samme Chapter6-fase. Ved siste frame brukes par7/8 og mix1. Både normaler og lysprober leser samme par. High bruker128 marsjsteg, Low28. Finkornet jitter fra volumets fjerne utgangsflate erstatter de synlige rutene fra den nære inngangsflaten. Dette øker resident volumdata fra96 til288MiB; det øker ikke antall tetthetslesninger per marsjsteg. `r.S47.Finale.CloudSequence=0` velger det tidligere trefeltet ved neste klargjøring. Manglende sekvensdata beholder også trefeltet.

Det aktive fartøyet er [FinalCraft-v5](../../../ArtSource/FinaleSky/FinalCraft-v5/README.md), importert med tre egne LOD-er og de fire eksisterende materialinstansene. `build_craft_v2.py --variant v5` bygger `geometry_v5.py` til en fersk Blender-/FBX-kilde; v2, v3 og v4 er fortsatt tilgjengelige som separate varianter. V5 beholder v4s brede solvendte kragefas, mørkere tilbakesatser og egne radiale hjørnenormaler. Åtte brede bærefelt med6–10m relieff gir en lesbar underside; de tre LOD-ene har26608/13744/7312 trekanter. `import_craft_v2.py` oppdaterer deretter bare `/Game/FinaleSky/SM_S47_FinalCraft`. Det bruker ingen gammel v1-gate.

## Visuell iterering

`r.S47.Finale.*` har `CraftForward`, `CraftRight`, `CraftHeight`, `CraftScale`, `CraftFill`, `CabFill`, `StarScale`, `StarDim`, `CloudSequence`, `BankForward`, `BankSpread`, `BankRevealSpread`, `BankRevealRise`, `BankHeight`, `BankDepth`, `BankWidth`, `BankThickness`, `Density`, `Glow`, `GroundCastShadow`, `GroundPlanarNormal` og `Shade`. Avstander og bankenes halvutstrekning er meter. `CraftScale` er uniform skala på den normaliserte egne modellen. Readback viser anvendte verdier. `CabFill` måles i candela og fases bare inn/ut under uttrekk0.8..8.2sekunder. Dette er kunstparametere, ikke nye spillvalg.

Editorens vanlige native vær må aktiveres med `-S47EditorClouds` ved bildesammenligning med pakket spill. Uten flagget bruker editoren bevisst et alternativt værbilde; cooked har native vær som standard. Finalens lokale værvekt testes med dette flagget på. `-S47FinaleWaitNativeWeather` lar High-utviklerbildene vente til native shader/capability er klar, også før editorens forsinkede render-thread-port. Low venter ikke på et native skylag som profilen har avslått.

## Bevarte originaler

[Det opprinnelige forfatterarkivet](../../../ArtSource/FinaleSky/README.md), Blender/FBX, råmanifest og `NativeArchive` er bevart. `build_source.py`/`geometry.py` beskriver den tidligere geometrioppskriften. V2-kildene har egne mapper og manifester. Historiske prepare-/adapter-/SC12-gater fra tidligere sidegren er ikke dagens arbeidsløype; de gamle instruksjonene finnes i Git-historikken. Ingen originalkvittering eller arkivfil skrives om ved en material- eller formiterasjon.

Visuell referanse er blant annet [Scott Squires sin egen beskrivelse av cloud tank-opptak](https://effectscorner.blogspot.com/2009/02/cloud-tank-effect.html): store sammenhengende folder og langsom utbredelse brukes som regiretning. Spillets felt er egen simulasjon; ingen filmplater er kopiert.

Prosjektbiblioteket ble søkt for Unreal-skyer, shader og Blender/Mantaflow. Ingen ferdig kompatibel fluidløype ble funnet. Et senere søk etter terrengnormal/søm viste Material Maker som UNVERIFIED og generelle materialferdigheter; ingen av disse leverte prøvd kode for denne geometrien. Den lokale materialvarianten dupliserer prosjektets faktisk aktive native materialgraf. Implementasjonen er egen kode, med API kontrollert i lokal UE5.8.4 og Blender5.2.2; ingen ekstern kode eller assets er kopiert.

Opt-in `-S47FinaleMovieJpeg` bruker samme avgrensede asynkrone bildekø med JPEG-kvalitet95. PNG beholdes som standard. Manifestet oppgir bildeformat og kvalitet; JPEG er en komprimert arbeidsvideo-kilde. Et faktisk HD-opptak med denne stien ga rundt24 fangede bilder/s i EVENT og uttrekk; dette er fremdeles ikke spill-FPS.
