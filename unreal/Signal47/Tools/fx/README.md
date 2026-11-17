# Tools/fx: lysbue og gnister ved Caliche-trafoen

Skriptene bygger egne materialer og ett CPU-Niagara-system under `/Game/Signal47/FX`. Kildegrunnlaget er Claudes uferdige `Tools/fx` i grenen `claude/niagara-sparks`. Den opprinnelige arbeidskopien er bevart. Her er ballistikk, én sprett, lysbuemateriale og strengere tilbakekontroll lagt til.

```sh
bash unreal/Signal47/Tools/fx/import.sh
S47_FX_VERIFY_ONLY=1 bash unreal/Signal47/Tools/fx/import.sh  # kun eksisterende assets
S47_FX_MATERIALS_ONLY=1 bash unreal/Signal47/Tools/fx/import.sh  # kun de to materialene
```

Importen bruker UE 5.8.4s `NiagaraToolsets` og prosjektets `unreal_guard.py`. Rapporten skrives til `S47_FX_WORK` (standard `~/scratch-bm/Signal47-fx`). En kontrollfeil, uferdig kompilering eller manglende rapport gir feilstatus. Native import og visuell kontroll må gjennomføres før effekten regnes som verifisert.

## Originale materialer

- `M_S47_FxSpark`: unlit/additiv, rund UV-maske, partikkelfarge, alfa og levetidsfalming. Ingen tekstur. Bruksflagget for Niagara-sprites er satt.
- `M_S47_FxArc`: unlit/additivt meshmateriale med `ArcColor` og `ArcIntensity`, samt flagg for instanced static meshes. Ingen partikkel-, tids- eller teksturnoder. C++ bygger den forgrenede blåhvite lysbuen og styrer intensiteten.

Systemet lages uten malsystem. Emitteren starter fra Niagaras `Minimal`; motorens moduler brukes ved referanse med egne verdier. Ingen ferdig Epic-effekt eller innkjøpt asset kopieres.

## Gnistenes bane

`arc_trajectory.py` lager egne SetParameters-uttrykk: lagre startposisjon/-hastighet, beregn første kontakt med grusplanet analytisk, beregn én dempet sprett, og avslutt ved andre kontakt. Ingen kollisjonsmodul, scene query, GPU-simulering eller force-solver brukes.

Koordinatene er lokale centimeter. Komponenten står stille ved isolatoren, med identisk verdensrotasjon gjennom hele partikkelhalen. `User.GroundZ = -777` angir grusen 7,77 m under isolatoren. `User.Direction` er en lokal vektor, som tilsvarer verdensretningen når komponentrotasjonen er identisk. Det skal ikke legges til `Engine.Owner.Position` i grusplanet.

1100–1500 cm/s, kjegle på 18 grader og sprettfaktor 0,14 gir fall og sprett innen levetiden på 1,3 s ved den avtalte retningen. Tangentiell hastighet reduseres til 35 % ved støtet. Tilfeldigheten er deterministisk. C++ velger 20 gnister på Low / 40 på High, færre ved CalmFlash. Lysbuens 1,2 s konvolutt og gnistenes naturlige hale er separate.

## Kontroll og C++-kontrakt

`verify_fx.py` leser tilbake materialegenskaper, konkrete HLSL-uttrykk i assignment-modulene, modulrekkefølge, levetid, kjegle, User-parametre, bounds, renderer og kompileringsresultater. Pending, stale, ukjent status eller compile-feil gir aldri PASS. `UNiagaraSystem::PreSave` venter på kompilering. Verifikatoren tvinger derfor en lagring av det eksisterende systemet (også når pakken ikke er dirty) før kompileringsstatus leses. Dette gjelder også kontroll uten regenerering: grafen endres ikke, men pakken lagres for å fullføre eventuell kompilering fra innlasting. Den etterfølgende statuslesingen må faktisk være ferdig.

`S47SubstationArc.cpp` setter `User.SparkCount`, `User.SparkColor`, `User.Direction` og `User.GroundZ`, frøoffset og starter systemet. Runtime slår av ray tracing, skygger, kollisjon og distansefeltlys, og avbryter effekten ved relevante gjenopprettinger/sceneoverganger. `-S47FxOff` deaktiverer effekten. Hendelses- og lagringsregler eies av SC02-integrasjonen i C++.

Materialmodus bygger materialgrafene på eksisterende asset-objekter, slik at Niagara-referansen bevares. Niagara-systemet lastes, regenereres eller lagres ikke i denne modusen. Spark-alfa kobles direkte fra `ParticleColor`-utgangen `A`; standardutgangen er RGB og kan ikke alfa-maskeres. Materialkontroll i NullRHI er kun graf-/egenskapskontroll. Vulkan-shaderkompilering må bekreftes av cook/pakking.

## Natteffektene: lyn og lyskule

`bash unreal/Signal47/Tools/fx/import.sh import_night.py` bygger `NS_S47_Bolt`, `NS_S47_Orb`, `M_S47_FxBolt` og `M_S47_FxOrb`. Et system som finnes, beholdes sammen med materialet sitt (melding i rapporten, `kept`). Å slette og lage systemet i samme kjøring krasjet editoren 5. og 16. november. Gjenbygging: slett først i en egen kjøring (`S47_FX_DELETE=NS_S47_Bolt bash unreal/Signal47/Tools/fx/import.sh delete_fx.py`), kjør så skriptet. `import_fx.py` gjør det samme for `NS_S47_ArcSparks`: finnes systemet, leser det bare tilbake.

- `NS_S47_Bolt` er én taggete ribbon fra `User.Start` til `User.End`. C++ flytter endene og øker `User.Phase`, så lynet står stille ved pause og slår om `User.Rate` ganger per sekund. HLSL-uttrykkene bruker bare frø og fase, ingen tilfeldighet.
- `NS_S47_Orb` har kjerne og glød i lokalt rom, og støv som blir liggende igjen i verden, så en kule i bevegelse får et svakt spor.
- HDR-fargen i partikkelen driver bloom. Over cirka 10 blir lynet hvitt og uldent; hold fargen lav og bredden smal.


## Insekter under bensinstasjonens tak (GAS-STATION-LIFT-01)

`bash unreal/Signal47/Tools/fx/import.sh import_station.py` bygger `NS_S47_Insects` og `M_S47_FxInsect`. `S47_FX_VERIFY_ONLY=1` leser bare tilbake. Skriptet nekter å bygge når systemet finnes: slett `NS_S47_Insects` først og kjør på nytt (samme krasjregel som over).

- To CPU-emittere i lokalt rom med faste bounds (1600 cm hver vei), deterministiske og med faste partikkel-id-er: `Insects` (møll og mygg i rask, ujevn bane rundt et hjem under rørene; møllene stiger mot rørlinjen) og `Motes` (få, store, svært svake støvkorn som vinden fører gjennom lyset). Banen er analytisk HLSL fra id og alder; ingen kollisjon, kraftmodul eller GPU.
- `User.Count` (insekter per sekund, 0 til 48), `User.Motes` (0 til 3), `User.Extent` (halv boks i cm: 225 x 810 x 150), `User.Wind` (lokal cm/s, høyst 120), `User.Tint` (lyset de fanger; lav, varm).
- `S47StationInsects.cpp` henger komponenten 30 cm under rørene med takets rotasjon, og styrer alt: bare i Freeform, i Caliche, nærmere enn 120 m og mens rørene faktisk lyser (`AS47Props::LitLevel`; strømbrudd og dag slår av med en gang). Antallet følger nattlivets møll (time og avkjøling), tynnes av vind og regn, halveres på Low og går til null i nattens stillhet (`FS47Soundscape::Hushed`). Nattlivets gamle møll ved de to eksporterte taklampene overlates til svermen (`FS47NightLife::Cede`). `s47.insects.Gain` justerer lysstyrken direkte.

## Niagara-passet (NIAGARA-PASS-20261116)

Tom 16. november: «Vi må ha skikkelige Unreal Niagara-effekter.» Det er sju nye systemer i samme skriptede løype. Felles byggeklosser ligger i `s47fx_lib.py`. De felles egne materialene er:

- `M_S47_FxGlow`: myk prikk med lang hale.
- `M_S47_FxStreak`: tynn strek.
- `M_S47_FxDust`: lyst translusent, så sol og frontlys lyser den opp.
- `M_S47_FxWarp`: refraksjonsring.

Alt starter fra Niagaras `Minimal`, og motorens moduler brukes ved referanse. Ingen Epic-mal eller kjøpt effekt er kopiert.

### Kjørerekkefølge

`import_fx.py` og `import_night.py` trengs bare når `NS_S47_ArcSparks`, `NS_S47_Bolt` eller `NS_S47_Orb` mangler; finnes de, hopper skriptene over dem med melding. Ingen import sletter et system. Gjenbygging: `delete_fx.py` i en egen kjøring først.

```sh
bash unreal/Signal47/Tools/fx/import.sh import_fx.py      # bare uten NS_S47_ArcSparks: M_S47_FxSpark (gløden bruker den)
bash unreal/Signal47/Tools/fx/import.sh import_night.py   # bare uten NS_S47_Bolt/Orb: M_S47_FxBolt (lynkanalen bruker den)
S47_FX_DELETE=NS_S47_Strike,NS_S47_Rift bash unreal/Signal47/Tools/fx/import.sh delete_fx.py   # egen kjøring før gjenbygging
bash unreal/Signal47/Tools/fx/import.sh import_storm.py   # NS_S47_Strike, NS_S47_Rain
bash unreal/Signal47/Tools/fx/import.sh import_glow.py    # NS_S47_Glow, NS_S47_BeamDust, NS_S47_Rift
bash unreal/Signal47/Tools/fx/import.sh import_ground.py  # NS_S47_DustDevil, NS_S47_Smoke
S47_FX_VERIFY_ONLY=1 bash unreal/Signal47/Tools/fx/import.sh import_glow.py   # bare tilbakelesing
python3 unreal/Signal47/Tools/fx/check_contract.py        # C++ og skriptene har samme User-parametre (uten motor)
```

De tre nye skriptene sletter aldri et system. Et system som finnes, beholdes og kontrolleres. For å bygge det om: slett det i editoren og kjør skriptet på nytt.

Kontrollen leser tilbake kompilering (samlet og per skript: `Unknown` eller en feiltekst i ett skript gir FAIL; 16. november sa samlestatusen `UpToDate` mens `NS_S47_Rift/Glints` ikke kompilerte), emittere, simuleringsmål, renderer, materiale, faste grenser, simuleringsrom, koblet spawnrate og hvert HLSL-uttrykk skriptet skrev.

### Systemene, User-parametre og hva C++ setter

| System | Emittere | User-parametre | Brukes i, og hva C++ setter |
|---|---|---|---|
| `NS_S47_Strike` | Channel, Branch0-2 (ribbon), Glow, Embers, Steam | Top, Seed, Lit, Width, Branches, Color, Embers, Smoke | `S47StrikeField.cpp` `Fire` og `StepBolts`. Komponenten står ved foten. Top kommer fra kanalens første trinn, Seed fra `Shape`, Lit fra den eksisterende flimmerkurven, og Width settes per bilde etter avstand. Fire komponenter gjenbrukes. Segmentene blir igjen for feltkameraet (`Exposure`). |
| `NS_S47_Rain` | StreaksCPU, StreaksGPU, Splash | Rate, RateGPU, Splash, Extent, Fall, Wind, GroundZ, Tint | `S47StrikeField.cpp` `StepRain`. Systemet står ved spillerens føtter mens det regner i feltet. Raten kommer fra `G.Rain` og vinden fra været. Tint løftes av lynglimtet. |
| `NS_S47_Glow` | Core, Halo, Rays, Motes (verdensrom) | OrbColor, Size, Brightness, Phase, Rays, Motes, Glint | `S47StrangeLight.cpp` (lave lys, og låvelysene via `BarnTune` med Motes 14 og Glint .8) og skumringskulene i `S47FreeformDirector.cpp`. Erstatter `NS_S47_Orb` som kjerne når det finnes. |
| `NS_S47_BeamDust` | Dust (verdensrom) | Length, Radius, Rate, Tint, Wind, Glint | `S47NightLife.cpp` `Beams`: støvet i lykta. Støvet blir hengende i verden og lyser bare inne i kjeglen. Mote-boksen skjules når systemet finnes. |
| `NS_S47_Rift` | Glints, Dust, Warp, Flash | Height, Radius, Color, Strength, Mode, Glints, Dust | `S47Happenings.cpp` `ShowProp`. Skyggens kropp og glimtkroppene kommer og går i et kaldt flimmer (Mode 1 eller -1), bare i spillerens område. |
| `NS_S47_DustDevil` | Column, Skirt | Height, Radius, Top, Spin, Rate, Skirt, Lean, Tint | `S47Happenings.cpp` `dust_devil`. Ligger over de volumetriske puffene. Rate og Lean settes per bilde. |
| `NS_S47_Smoke` | Puffs (verdensrom) | Rate, Velocity, Rise, Spread, Size, Grow, Life, Color | `S47NightLife.cpp`: eksos og grusstøv bak bilen (støvet bare på løst underlag). `S47SubstationArc.cpp`: røyk fra trafoen under feil. |

C++ bygger hver parameterliste i `S47FxPass.cpp` med rene funksjoner: `StrikeStart`, `RainFrame`, `GlowExtra`, `BeamFrame`, `RiftFire`, `DevilFrame` og `SmokeFrame`. Listen settes med `Apply`.

`S47FxPass::SelfTest` kjører i `-S47SelfTest`. Den kontrollerer at hver liste bare skriver sitt eget systems parametre, at tallene øker fra Low til High, og at null betyr av. Uten asset, eller med `-S47FxOff`, gir `S47FxPass::Make` null, og eieren tegner som før.

### Kost og skalering

Nivåene er Low (Low-preset eller redusert detalj), Medium (reduserte effekter) og High (fulle effekter). Calm flashes gir ingen glint, færre gløder og svakere rift. Alle systemer har faste grenser og ingen kollisjon, skygger eller ray tracing.

| Effekt | Low | Medium | High |
|---|---|---|---|
| Lyn: gløder | 18 | 36 | 72 |
| Lyn: damp | 2 | 4 | 8 |
| Lyn: greiner | 1 | 3 | 3 |
| Regn: striper per sekund | 700 (CPU) | 1500 (CPU) | 4200 (GPU) |
| Regn: sprut per sekund | 60 | 140 | 320 |
| Lyktestøv per sekund (om lag 25 til 90 i lufta) | 4 | 8 | 14 |
| Støvvirvel per sekund | 14 | 26 | 44 |
| Rift: glimt | 14 | 28 | 48 |

Gløden har 2 stråler og 40 % av støvet når effektene er redusert.

### Kartlegging: dagens effekter som Niagara gjør bedre

| Effekt | I dag | Hvorfor Niagara | Kost | Status |
|---|---|---|---|---|
| Lynfeltets nedslag | Sylindre per segment og to punktlys | Sammenhengende ribbon med greiner, gløder og damp | Lav | Laget |
| Regn over lynfeltet | Bare `Drops`-boksen (ISM) | Fallende striper og sprut lokalt | Middels, GPU på High | Laget |
| Lave lys, kuler og låvelys | `NS_S47_Orb` med kjerne og glorie | Stråler, svevende støv og kaldt glimt | Lav | Laget |
| Støv i lykta | ISM-skyer med shader | Støvet blir i verden, og lykta sveiper gjennom det | Svært lav | Laget |
| Pale Ones og Tall One kommer og går | Bare synlighet | Kort forvrengning, støv og kaldt glimt | Lav | Laget |
| Støvvirvel | Fire lokale tåkevolum | Roterende støv og skjørt | Lav | Laget |
| Røyk fra trafo, eksos og grusstøv | Ingenting | Røyk og støv i verdensrom | Lav | Laget |
| UFO-strålens støv og dis (`S47UfoPresentation`) | 12 glødeplan og 7 displan | Støv i strålen (BeamDust kan brukes) | Lav | Ikke koblet |
| Gatelys og utelys (`S47OutsideLight`) | 420 kuber med sporing på CPU | BeamDust per lampe | Lav | Ikke koblet |
| Glør etter landing (embers i `S47Happenings`) | Emissive kuber og kuler | Glør og gnister | Lav | Ikke koblet |
| Stjernefall (`S47Sky`) | Materialstripe, bevisst ikke Niagara | Lite å vinne | | Utelatt |
| Bodycam | Etterbehandling | Ingen partikler | | Utelatt |
| Dyr som flykter, kumutilasjon og landingsspor | Mesher | Støv bak dyrene kan komme senere | Lav | Ikke koblet |

### Feil fra første import (16. november)

- `import_storm.py`: en ny ribbon-renderer kaster skygger som standard. `s47fx_lib.renderer` setter nå `bCastShadows=false` på alle renderere. `NS_S47_Strike` ble lagret med skygge og må slettes før ny kjøring.
- `import_glow.py`: CPU-VM-en har ikke `smoothstep` («VM does not have a valid operation for float smoothstep»). Uttrykket er skrevet ut (`t*t*(3-2t)`). `s47fx_lib.assign` avviser funksjonene i `VM_UNSUPPORTED`, og `check_contract.py` leter etter dem uten motor. `NS_S47_Rift` ble lagret med feilen og må slettes før ny kjøring.
- `import_fx.py`/`import_night.py`: segfault ved sletting og ny bygging i samme kjøring; nå hopper de over systemer som finnes.

### Ikke prøvd

Ingen av de sju systemene er bygget i editoren ennå, fordi Tom spilte. Python-skriptene er bare kjørt mot en stubbe, og C++ er bare syntakssjekket. Ved første import er disse punktene usikre:

- navnet på `ShapeLocation`-inngangen;
- at GPU-emitteren godtar SetParameters-uttrykkene;
- `Engine.Owner.SystemLocalToWorld` i et uttrykk i verdensrom (BeamDust);
- refraksjonen i `M_S47_FxWarp`.

Lysstyrker og tettheter er anslag og må justeres mot bildet.

## INVASION (INVASION-20261116)

`bash unreal/Signal47/Tools/fx/import.sh import_invasion.py` bygger `NS_S47_Cosmic` og `NS_S47_Ufo` med de felles materialene. Kjøres etter `import_glow.py`. Skriptet sletter aldri et system som finnes.

| System | Emittere | User-parametre | Brukes i |
|---|---|---|---|
| `NS_S47_Cosmic` | Core, Halo, Ring (lokalt), Motes (verdensrom) | Color, Size, Pulse, Motes, Strength | `S47DevWaves.cpp` `Take`/`StepBody`: lyset på Cosmic-skikkelsen i INVASION (pulserende kjerne, glorie, kretsende gnister, svevende lyspartikler). Reserve: `NS_S47_Glow`, deretter bare punktlyset. |
| `NS_S47_Ufo` | Beam, Ring, Sparks, Dust (lokalt) | Color, Radius, Beam, BeamK, Spin, Sparks, Lights, Strength | `S47InvasionStage.cpp` `StepCraft`: fartøyet over gården mellom bølgene (stråle, lysring, gnister, støv i strålen). Reserve: skrogmeshen, kantlysene og den skyggekastende strålen. |

Ikke importert eller prøvd i editoren ennå (Tom spilte). Lysstyrker er anslag.
