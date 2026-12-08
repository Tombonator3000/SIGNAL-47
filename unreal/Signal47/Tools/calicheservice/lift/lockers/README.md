# Garderobeskap og benk (`lockers`)

Bølge 5 (8. desember 2026, dag). Modulære stålskap fra 1980-tallet til det nye personalrommet i delerommet, der en skaprekke deler rommet i personalrom og delelager (`play-20261208/ROM.md`), og til verkstedets skapbank, som i dag er én kube med seks blå plater (`SetPartsCabinets()`, bildet `verksted-skapbank-naa.png`). Til skapene hører en benk på 1,2 m.

Ikke importert og ikke koblet inn. Det gjør integrasjonsagenten. Alt den trenger står her og i `Config/Props/caliche_lift/lockers.json`.

## Filer

| Fil | Innhold |
|---|---|
| `lockers_spec.py` | Hele geometrien, alle mål og alle UV-øyer fra tall. Ren Python, deles av de andre skriptene. Pakker øyene i ett ark på 2048 px. |
| `paint_lockers.py` | Maler begge kartsettene med numpy og Pillow (vanlig Python, ca. 70 s). Fast frø per øy og variant. |
| `build_lockers.py` | Blender 5.2.2: mesh, FBX, `lockers.blend`, forhåndsvisning (Cycles CPU, 4 s per bilde) og kontroll av FBX lest tilbake. |
| `make_config.py` | Skriver `lockers.json` og `materials.json`, med målte tall fra `check_report.json` ved siden av. |
| `import_lockers.py` | Import til `/Game/CalicheService/Lift/Lockers`. Ikke kjørt. |
| `materials.json` | To materialrader for `import_recipe.material()`. |
| `LICENSE.txt` | Opphav. Alt er eget arbeid; to skrifter er rastrert inn i klistremerkene. |
| `preview/*.png` | Ti forhåndsvisninger fra Blender. |

Store utdata ligger utenfor Git i `~/scratch-bm/night-20261207/lift/lockers/out/`: 18 FBX (9 mesh, hver med LOD1), 10 PNG (to sett à BC, N, N_DX, R, M), `lockers.blend` og rapportene `build_report.json`, `paint_report.json`, `check_report.json`.

## Slik bygges den

```sh
PY=~/scratch-bm/night-20261207/lift/cooler_wall/venv/bin/python
OUT=~/scratch-bm/night-20261207/lift/lockers/out
Q=~/.claude/skills/signal47-nattskift/scripts/q.py
python3 lockers_spec.py                      # trekanter, mål og pakking, uten Blender
$PY paint_lockers.py $OUT                    # kartene
python3 $Q blender -b --factory-startup -P build_lockers.py -- $OUT build,preview,check
python3 make_config.py $OUT                  # lockers.json med målte tall ved siden av
```

Blender bare gjennom køen og bare når `BLENDER_OK` finnes (skriptet stopper selv uten fila).

## Skapet

Ett skap er 0,36 m bredt, 0,45 m dypt og 1,93 m høyt: 1,83 m skrog på en 0,10 m sokkel som er trukket inn 15 mm foran og bak. Flat topp; skråtopp finnes som eget mesh. Bredden er valgt så ti skap fyller rekka i ROM.md nøyaktig (3,60 m) og ni skap fyller verkstedets skapbank (3,24 m av 3,26 m).

Akser: Blender-lokalt er x bredden (hengsel på -x, grep og lås på +x), fronten vender mot -y, z er opp fra gulvet. Etter `import_recipe.import_mesh` blir det Unreal (x, -y, z) · 100, altså fronten mot **+Y**. Pivot ligger på gulvet midt i fotavtrykket, unntatt for døra og hengelåsen.

Hver dør har seks spalter oppe og seks nede (ekte hull med utpressede hetter i LOD0), et forsenket grep med løftegrep og hasp for hengelås, et blankt nummerskilt og en navnelomme med blankt kort, og tre hengsler på venstre side. Døra ligger 3 mm innenfor karmen med 2,5 mm fuge rundt.

## Deler

| Mesh | LOD0 | LOD1 | Boks x, y, z (m) | UCX | Hva |
|---|---|---|---|---|---|
| `SM_CalicheLift_Locker3A` | 2148 | 118 | 1.080 x 0.458 x 1.930 | 1 | tre faste skap |
| `SM_CalicheLift_Locker3B` | 2148 | 118 | 1.080 x 0.458 x 1.930 | 1 | tre faste skap |
| `SM_CalicheLift_Locker1` | 740 | 50 | 0.360 x 0.458 x 1.930 | 1 | ett fast skap |
| `SM_CalicheLift_LockerHeroBody` | 234 | 54 | 0.360 x 0.458 x 1.930 | 5 | åpent skrog med innside |
| `SM_CalicheLift_LockerHeroDoor` | 1104 | 28 | 0.323 x 0.026 x 1.781 | 1 | løs dør, pivot i hengsellinja |
| `SM_CalicheLift_LockerPadlock` | 140 | 52 | 0.038 x 0.016 x 0.054 | 0 | hengelås, pivot i bøylen |
| `SM_CalicheLift_LockerSlopeTop3` | 6 | 6 | 1.080 x 0.450 x 0.160 | 1 | skråtopp (valgfri) |
| `SM_CalicheLift_LockerSlopeTop1` | 6 | 6 | 0.360 x 0.450 x 0.160 | 1 | skråtopp (valgfri) |
| `SM_CalicheLift_LockerBench` | 408 | 176 | 1.200 x 0.300 x 0.440 | 3 | benk |

Sum LOD0: 6934 trekanter for alle ni mesh. Tallene er fra `lockers_spec.py`; `check_report.json` har de samme målt i FBX-ene lest tilbake (PASS, 0 px UV-overlapp, ingen UV utenfor 0 til 1, ingen speilvendte UV-flater).

Summen er godt under taket på 12 000 trekanter for objektet. LOD1 er bevisst mye lavere enn 35 prosent: flat front med malt fuge og malte spalter, uten hull, hengsler og småbeslag. Rekkene er billige fra før, og spaltene mister dybden i LOD1, så sett overgangen langt ute (under cirka 12 prosent av skjermhøyden).

## Det integrasjonen må vite

**Materialer.** Alle mesh har ett spor, `M_CalicheLift_LockersBlue` (verkstedblå, fettete ved grepet, flere bulker og riper). `M_CalicheLift_LockersGreen` (grågrønn, renere, mer støv, andre klistremerker) har samme UV og settes av koden med `SetMaterial(0, ...)` på skapene i personalrommet. Benken, hengelåsen og skråtoppene ligger i samme ark; treet og de svarte føttene på benken er like i begge sett. Dette er to sett på 2048 px, ikke ett: oppdraget ba om to lakkfarger med ulik slitasje, og bulkene ligger i normalkartet.

**Rekker.** `Locker3A` har frontene A, B, C og `Locker3B` har D, A, C. Veksle dem (A, B, A) så samme klistremerke ikke står side om side. `Locker1` fyller en rekke som ikke går opp i tre. Skapene settes kant i kant med 0,36 m per skap; endene og ryggen er ferdig lakkert, så rekka tåler å stå fritt i rommet og ses fra begge sider.

**Personalrommet (ROM.md).** Rekka X 7969.30..7969.75, Z 2082.0..2085.6 er 0,45 m dyp og 3,60 m lang: `Locker3A`, `Locker3B`, `Locker3A` og heroskapet ytterst, med fronten mot personalrommet og `LockersGreen`. Forskyvningene langs rekka fra midten står i `lockers.json` (`placement.staff_room_row`). **Avvik fra ROM.md:** planen regnet åtte skap à 0,45 m og et dobbelt skjuleskap på 0,9 m. Oppdraget satte bredden til 0,30 til 0,38 m, så rekka er ti skap à 0,36 m, og skjulet er ett enkelt skap.

**Verkstedet.** Ni skap (A, B, A) med `LockersBlue` erstatter kuben fra `SetPartsCabinets()`. De nye skapene er 0,45 m dype mot 0,76 m i dag: sett ryggen mot veggen, og flytt førstehjelpsskrinet og bjelletavla 0,31 m inn så de fortsatt henger på fronten.

**Heroskapet.** `LockerHeroBody` er et åpent skrog med innside, hattehylle, klesstang og to kroker. `LockerHeroDoor` er eget mesh med pivot på hengsellinja, på gulvnivå. Fest døra på skroglokalt (-0,163, -0,229, 0) m, som er Unreal (-16,3, 22,9, 0) cm. Gir 0 er lukket, **positiv Unreal-gir åpner** døra utover, 105 grader er fullt åpen. Ved 90 grader holder døra seg innenfor sitt eget skaps bredde. Døra har innside med flens, baksiden av grepet og spaltene, et lite speil og teipmerker. På bakveggen inne i skapet er det risset tellestreker i øyehøyde.

**Skjul.** Innvendig fri plass: 0,357 m bred, 0,433 m dyp fra karmens bakside til bakveggen (0,428 m fra den lukkede dørens flens), 1,508 m fra skapgulvet (0,122 m over gulvet) til undersiden av hylla (1,630 m). Kameraet kan stå på skroglokalt (0, -0,075, 1,50) m, Unreal (0, 7,5, 150) cm, og se mot +Y gjennom de seks øvre spaltene (overkant 1,43 til 1,58 m). Hver spalte har 6 mm fri, vannrett sikt under hetta, og 20 cm bredde. Nærklipp må være 1 cm eller mindre, for det er 14 cm til døras innside og 18 cm til sideveggene. Spillerkapselen får ikke plass i 0,357 m: skjulet må være skriptet (kameraet flyttes inn), slik `FS47MidnightHide` gjør det i luftinntaket. Kollisjonen på skroget er fem bokser med hul innside, så en strålesjekk inn i skapet treffer ikke en massiv kloss.

**Hengelås.** `LockerPadlock` er egen instans per låst skap, med pivot på innsiden av bøylens topp. Fest på skaplokalt (0,118, -0,216, 0,998) m, Unreal (11,8, 21,6, 99,8) cm. Heroskapet skal ikke ha lås.

**Tekst fra koden.** Nummerskilt (50 x 24 mm, midt på døra, 1,80 m over gulvet) og navnekort (77 x 19 mm, 1,745 m) er malt blanke. Tall og navn settes med TextRender på skaplokalt (0, -0,222, z), vendt mot +Y. Skapmidtene i et treskap er x = -0,36, 0 og 0,36.

**Skråtopp.** `LockerSlopeTop3` og `LockerSlopeTop1` er valgfrie. Pivot nederst; settes 1,93 m over skapets pivot. Stigning 0,16 m mot ryggen.

**Benk.** 1,20 x 0,30 m, setehøyde 0,44 m. Tre lakkerte spiler (92 x 32 mm) på to svarte stålføtter med gulvflens, 0,40 m fra midten. Pivot på gulvet midt under benken, lengden langs X.

**Kollisjon.** UCX-bokser ligger i FBX-ene: én boks per rekke, fem på heroskroget, én på døra, én kile på skråtoppen, tre på benken (sete og to føtter). Hengelåsen har ingen.

**Fjerning.** Ingenting skal fjernes fra stasjonsnettet (`strip` er tom). Skapene erstatter kodekuber i Night Shift, og de skjules bak bryteren `s47.look.GasModels.Lockers`, så SARO og Dead Air beholder stasjonen som den er.

## Kart

To sett på 2048 px: `T_CalicheLift_LockersBlue_*` og `T_CalicheLift_LockersGreen_*`, hver med `_BC` (sRGB), `_N` (OpenGL), `_N_DX` (grønn snudd, den som brukes), `_R` og `_M`. Tetthet etter pakking: fronter 625 px/m, ender og rygg 500, topp 399, sokkel 499, innside og dørens innside 375, benkens spiler 562. Det er under planens 1024 px/m for butikken: hele familien (fire fronter, skrog, innside, dør, benk) deler ett ark, slik budsjettet for bølge 5 sier.

Slitasjen ligger der årsaken er: riper i buer rundt hengelåsen, avslått lakk inne i grepet, fett ved grepet og langs låskanten (mest på den blå), sparkemerker og gummistriper nederst, avskallet lakk langs dørkanten på låssiden, rust i hjørnene og i flekker langs sokkelen der vaskevannet står, støv oppå skapene og på spaltehettene. Store flater er rolige. Klistremerkene har påfunne navn (se `LICENSE.txt`).

## Forhåndsvisninger

Alle er 960 x 540, Cycles CPU, fra øyehøyde 1,6 m der ikke annet står. Scenen er et grått rom med tre takflater, ikke spillets lys.

| Bilde | Viser |
|---|---|
| `01_front_blaa_4m.png` | Blå rekke på ni skap (A, B, A) med skråtopp, fem hengelåser og benken, rett forfra på 4 m. |
| `02_front_blaa_1m5.png` | Samme rekke på 1,5 m: spalter, klistremerker, grep, riper og fett. |
| `03_naer_grep.png` | Nærbilde på 0,55 m av grepet: forsenkning, løftegrep med riller, hasp, hengsel og fugen mellom to skap. |
| `04_trekvart_groenn.png` | Grågrønn rekke på ti skap som romdeler, heroskapet ytterst med døra 72 grader åpen. |
| `05_hero_aapent.png` | Heroskapet åpent 105 grader: hylle, stang, krok og innside. |
| `06_rygg_groenn.png` | Ryggen på den grønne rekka fra 3,2 m: skjøter, bolter, renner og rust ved gulvet. |
| `07_skjul_innenfra.png` | Kameraet på skjulepunktet inne i heroskapet med døra lukket (14 mm linse): utsyn gjennom de seks øvre spaltene mot den blå rekka. |
| `08_benk.png` | Benken ovenfra og på skrå: slitt lakk, bolter, føtter med gulvflens. |
| `09_doer_innside.png` | Innsiden av heroskapets dør (105 grader åpen): baksiden av grepet og spaltene, speil, teipmerker. |
| `10_lod1_blaa_4m.png` | Som bilde 1, men de seks skapene til venstre er LOD1 (flat front); de tre til høyre er LOD0 til sammenligning. |

## Svakt

* **Bare sett i Blender.** Ikke importert og ikke sett i spillets lys. `import_lockers.py` er ikke kjørt (skrevet etter `import_doors.py`). Grønnkanalen i normalkartet og fargene mot veggene i personalrommet må ses i spillet.
* **Tetthet.** Frontene har 625 px/m, ikke planens 1024 px/m. Klistremerkene kan leses på 1 m, men er grøtete på 30 cm. Seks ulike fronter i ett ark var viktigere enn skarphet (med fire fronter sto samme merke tre ganger i en rekke på ni).
* **Gjentakelse.** En rekke A, B, A viser frontene A, B og C to ganger, seks skap fra hverandre. Hengelåser, navn og nummer fra koden må bryte det opp.
* **Skjulet er trangt.** Ett enkelt skap, 0,357 m innvendig, mot det doble skapet på 0,9 m i ROM.md. Kameraet får plass, kapselen ikke. Utsynet er seks smale striper (bilde 7), og det er bra for skrekken, men spilleren ser lite av gulvet nær skapet.
* **Hasp og hengelås.** Haspen er en enkel tapp uten hull, og bøylen går tvers gjennom den. Det holder på 0,5 m, ikke på 10 cm.
* **Flate dører.** Dørene har ingen pregede forsterkninger. Bulkene ligger i normalkartet og er svake rett forfra; de viser seg først i streiflys. Avfasingen er én fasett på 1,5 til 2 mm, flatt skyggelagt.
* **Speilet på dørens innside** leses som et flekkete kort i forhåndsvisningen (bilde 9). Det er malt som blankt metall og trenger refleksjoner i spillet for å virke.
* **Ryggen er enkel:** lakk, skjøter, bolter, renner, et lysere felt etter en plakat. Planen i ROM.md vil ha hullplate med deleplakater utenpå; den er ikke modellert her.
* **LOD1 er langt under 35 prosent** for skapene (rekkene 5 prosent, døra 3, heroskroget 23; benken 43 og hengelåsen 37). Spaltene blir flate; i bilde 10 synes forskjellen først når man vet om den.
* **Benken** har ingen tverrstag under spilene utover flatjernet på hver fot, og slitasjefeltene i lakken er litt flekkete.
* **Kollisjonen på heroskroget** har 2 cm vegger innover, så den hule innsiden er 0,32 m bred i kollisjon.
