# Neonskiltene (`neon_signs`)

Bølge 6 (8. desember 2026). Tom: «Man savner også de typiske neonskiltene som ølreklame, røyk osv. som er typisk 1980-tallet.» Settet er sju neonskilt med ekte bøyde glassrør, en reklameklokke med neonring, et gjennomlyst plastskilt med motivpanel, en sigarettprisliste, klistremerker til inngangsdøra, et oppslag om legitimasjon og en høydestripe. Alle merker er oppdiktet.

Ikke importert og ikke koblet inn. Det gjør integrasjonsagenten. Nye objekter, bak bryter. Ingenting fjernes fra stasjonen.

## Filer

| Fil | Innhold |
|---|---|
| `neon_spec.py` | Geometrien som tall: strekfonten (17 versaler), skiltene, rørbaner, ramme, trafo, ledere, oppheng, og de foreslåtte plassene (`PLACE`). |
| `paint_neon.py` | Maler atlaset (BC, N, N_DX, R, M, 2048) og skriver `meshes.json`. Kjøres i venv, ikke i Blender. |
| `lift2_blender.py`, `soft_preview.py`, `post_bloom.py`, `sfkit.py`, `sfpaint.py`, `strip.json` | Felles med `lift/storefront/` (samme filer). |
| `make_config.py` | Skriver `Config/Props/caliche_lift/neon_signs.json`. |
| `materials.json` | Åtte materialrader for `import_recipe.material()`. |
| `import_neon_signs.py` | Import til `/Game/CalicheService/Lift/NeonSigns`. **Ikke kjørt.** |
| `LICENSE.txt` | Opphav og merkenavn. |
| `preview/*.png` | Forhåndsvisninger (Eevee, 960 x 540), felles med `storefront`. |

Store utdata ligger utenfor Git i `~/scratch-bm/night-20261207/lift/neon_signs/out/`. Bygges med `../storefront/run_all.sh` (begge settene i ett Blender-kall), deretter `make_config.py`.

## Skiltene

Mål er ytre boks i skiltets egne akser (dybde x bredde x høyde, med kjetting og ledning). Trekanttall målt i FBX lest tilbake.

| Mesh | Hva | LOD0 | LOD1 | Mål (m) | Spor |
|---|---|---|---|---|---|
| `SM_CalicheLift_NeonOpen` | OPEN i rødt med blå ramme, sugekopper | 2 296 | 926 | 0,12 x 0,64 x 0,44 | `M_CalicheLift_NeonSigns`, `M_NeonRed`, `M_NeonBlue` |
| `SM_CalicheLift_NeonLager` | ARROYO / LAGER med rød bølge | 4 774 | 1 998 | 0,10 x 0,74 x 0,88 | + `M_NeonAmber`, `M_NeonWhite`, `M_NeonRed` |
| `SM_CalicheLift_NeonLight` | YUCCA / LIGHT med yuccaplante | 4 384 | 1 730 | 0,10 x 0,66 x 0,89 | + `M_NeonBlue`, `M_NeonWhite`, `M_NeonGreen` |
| `SM_CalicheLift_NeonSmokes` | PALOMINO med rav strek, plakett FILTER KINGS | 3 028 | 1 182 | 0,10 x 0,78 x 0,76 | + `M_NeonRed`, `M_NeonAmber` |
| `SM_CalicheLift_NeonColdBeer` | COLD / BEER i rosa ramme | 3 774 | 1 558 | 0,10 x 0,50 x 0,75 | + `M_NeonBlue`, `M_NeonRed`, `M_NeonPink` |
| `SM_CalicheLift_NeonIce` | ICE med istapper | 2 222 | 830 | 0,10 x 0,40 x 0,62 | + `M_NeonWhite`, `M_NeonBlue` |
| `SM_CalicheLift_NeonCactus` | kaktus, måne og stjerne | 2 906 | 1 078 | 0,10 x 0,50 x 0,89 | + `M_NeonGreen`, `M_NeonPink`, `M_NeonAmber`, `M_NeonWhite` |
| `SM_CalicheLift_NeonClock` | ARROYO-klokke med to neonringer | 1 544 | 462 | 0,07 x 0,40 x 0,70 | + `M_SignLit`, `M_NeonPink`, `M_NeonBlue` |
| `SM_CalicheLift_NeonClockHandH`, `...HandM` | timeviser, minuttviser (egne mesh) | 2 | 2 | 0,011 x 0,105 / 0,008 x 0,15 | `M_CalicheLift_NeonSigns` |
| `SM_CalicheLift_LitBeerSign` | gjennomlyst plastskilt IT'S ARROYO TIME | 178 | 44 | 0,11 x 0,80 x 0,74 | + `M_SignLit` |
| `SM_CalicheLift_CigPriceBoard` | CIGARETTES, seks merker, PACK / CARTON | 90 | 42 | 0,03 x 0,56 x 0,72 | `M_CalicheLift_NeonSigns` |
| `SM_CalicheLift_DoorDecals` | seks klistremerker (lodd, I.D., safe, is, loitering, $20) | 24 | 24 | 0 x 0,79 x 0,30 | `M_CalicheLift_NeonSigns` |
| `SM_CalicheLift_IdNotice` | innrammet oppslag NO I.D. NO SALE | 30 | 14 | 0,01 x 0,30 x 0,38 | `M_CalicheLift_NeonSigns` |
| `SM_CalicheLift_HeightStrip` | høydestripe 4'6" til 6'6" | 2 | 2 | 0 x 0,05 x 0,75 | `M_CalicheLift_NeonSigns` |
| **Sum** | | **25 256** | **9 894** | | |

Budsjett 30 000 for settet (sju neonskilt med ekte rør). Ett 2K-sett (`T_CalicheLift_NeonSigns_*`, 66,6 % brukt). Prisene på prislista: .89 til .99 per pakke, 8.45 til 9.25 per kartong; aldri 4 og 7 etter hverandre.

**Merkene:** ARROYO GOLD LAGER og YUCCA LIGHT er nye. PALOMINO og de andre sigarettmerkene på prislista, og LUCKY MESA, er Toms egne fra `gs_labels.py`. BLUE NORTHER er isboksens merke. Trafoene er merket HI-MESA SIGN WORKS.

**Slik er et neonskilt bygget:** svart ramme av 8 mm stålrør med tverrstag bak hver tekstlinje. Glassrør med 11 mm diameter (9 til 12 mm på rammer og småtekst) ligger 32 mm foran ramma og bøyes med radius. Hver rørende bøyer bakover i et svartmalt stykke inn i en elektrodehylse. Mellom bokstavene går svartmalte krysninger langs stagene. Glasspinner holder røret der det krysser et stag. Trafoen sitter nederst bak ramma med merkeskilt på baksiden (den siden betjenten ser), to GTO-ledere langs ramma til første og siste elektrode, trekkjede med kule og en ledning opp langs kjettingen.

## Lysspor

Koden kan styre hver farge for seg. Glassrørene har ingen kart; fargen er materialets `EmissiveFactor`.

| Spor | Farge | Brukt i |
|---|---|---|
| `M_NeonRed` | rød | Open, Lager (bølgen), Smokes, ColdBeer (BEER) |
| `M_NeonBlue` | blå | Open (rammen), Light (YUCCA), ColdBeer (COLD), Ice (istappene), Clock (ytre ring) |
| `M_NeonGreen` | grønn | Light (yuccaen), Cactus |
| `M_NeonAmber` | rav | Lager (ARROYO), Smokes (streken), Cactus (månen) |
| `M_NeonWhite` | kaldhvit | Lager (LAGER), Light (LIGHT), Ice (ICE), Cactus (stjernen) |
| `M_NeonPink` | rosa | ColdBeer (rammen), Cactus (bakken), Clock (indre ring) |
| `M_SignLit` | BC ganget med faktor | LitBeerSign (motivpanelet), Clock (urskiva) |

`materials.json` setter styrke 20 på rørene og 1,6 på `M_SignLit` (som brusautomatens skiltplate). Tallene er ikke prøvd i motoren. Tynne rør lyser lite opp omgivelsene: sett ett svakt farget punktlys 7 cm foran hvert skilt per farge (klokka: 0,3 m foran, ellers blåser urskiva ut), og la det følge samme flimmer (forhåndsvisningen gjør det).

## Plassering (forslag)

Alle skilt er bygget vendt mot +X med pivot i opphengspunktet. Plasser på `pivot_three_m` med `FRotator(0, yaw, 0)` fra konfigfila.

| Mesh | Pivot (tre-verden x, y, z) | Unreal-yaw | Hvor | Hvorfor |
|---|---|---|---|---|
| `NeonOpen` | 7983.029, 7.4525, 2071.175 | 0 | sørfaget, sugekopper på glasset, vendt ut | nærmest døra: kunden ser OPEN fra forplassen og trappa |
| `NeonLager` | 7982.925, 7.8425, 2072.0875 | 0 | faget sør for luka, kjetting fra smygets overkant | ølreklame ved luka, der kundene står |
| `NeonLight` | 7982.925, 7.8425, 2073.9125 | 0 | faget nord for luka | som over; luka selv (z 2072.575..2073.425) er fri |
| `NeonSmokes` | 7982.925, 7.8425, 2074.825 | 0 | nordfaget | sigarettreklame lengst fra døra |
| `NeonColdBeer` | 7973.85, 8.55, 2068.8 | 0 | over kjøleveggen, fra himlingen | viser veien til ølet; 0,1 m bak kjølerens front, over toppen (7.6855) |
| `NeonCactus` | 7973.85, 8.55, 2069.75 | 0 | over kjøleveggen, midt på | blikkfang fra døra |
| `NeonIce` | 7973.85, 8.55, 2070.7 | 0 | over kjøleveggen, mot nord | isen står i kjøleren |
| `NeonClock` | 7982.795, 8.47, 2071.9 | -180 | østveggen inne over vinduet, vendt inn | betjenten og kunden ser klokka; urskivas senter 0,20 m under pivot |
| `NeonClockHandH`, `HandM` | 7982.795, 8.27, 2071.9 | -180 | urskivas senter | dreies av koden |
| `LitBeerSign` | 7982.795, 8.47, 2074.3 | -180 | østveggen inne over vinduet, vendt inn | lysskilt over nordfagene |
| `CigPriceBoard` | 7981.3, 8.45, 2077.775 | -90 | nordveggen bak disken over sigaretthylla, vendt sør | der prisene hører hjemme |
| `DoorDecals` | 7983.0775, 5.4455, 2066.65 | 0 | på inngangsdørens blad | samme transform som `SM_CalicheLift_DoorFrontLeaf` |
| `IdNotice` | 7979.194, 7.5055, 2072.7 | -180 | sigarettkassas front over disken, ved Toms MUST BE 18-kort | kunden leser den ved kassa |
| `HeightStrip` | 7982.779, 5.4455, 2067.785 | -180 | listverket ved dørens låskant, inne | ransstripe som i ekte kiosker |

Underkanter i vinduet (målt, `neon_signs.json` → `sight_rule.window_sign_bottoms_three_y`): glassrørene på 7.08 eller høyere, rammene på ca. 7.036. Under grensen går bare trekkjedet (1 mm, 5 cm langt, kule 9 mm) ned til 6.99 og en 3 mm leder på YUCCA LIGHT til 7.026. Siktlinja fra betjenten til pumpene krysser glasset på ca. 6.65. Kjedet er kortet fra 9 til 5 cm i denne runden, også så kula over kjøleveggen ikke går ned i kjølerens tak.

Naboer: ingen kolliderer med `counter`, `cooler_wall`, `tube_fixture` (armaturene over kjøleveggen står på x 7974.63..7974.77, 0,75 m foran skiltene), `soda_machine`, `ice_box` eller `doors`. Det gamle stasjonsmeshet har små kort på veggene som ikke er sjekket mot klokka og lysskiltet.

**Siktregel.** Betjenten må se kunder ved døra og forplassen gjennom vinduet. Derfor:
- Nedre to tredeler av hovedrutene (tre Y 6.1425..7.036) holdes fri. Vindusskiltene er høyst 0,41 m høye og har underkant på 7.04 eller høyere.
- Midtfaget (betalingsluka, Z 2072.575..2073.425) har ingen skilt.
- Siktlinja fra øyehøyde 7.05 bak disken (x -19.3) til pumpene (x -10.25, høyde ca. 5.5) krysser glasset på ca. 6.65, under skiltene.

Vindusskiltene på kjetting henger i smyget **bak** den nye karmen (tre X 7982.925), fra kroker i smygets overkant, forbi overlyset. De forutsetter `storefront`-settet. OPEN henger i sugekopper på selve glasset i sørfaget, nærmest døra.

## Det integrasjonen må vite

1. Ingen kollisjon (UCX) på noen del: alt henger over hodehøyde, på glass eller flatt på vegg, så ingen gangblokk endres. Ingen strip.
2. `SM_CalicheLift_DoorDecals` skal ha samme transform som dørbladet (`SM_CalicheLift_DoorFrontLeaf`), også når det svinger. Merkene sitter i bladets nedre rute og leses utenfra.
3. Klokkas visere er egne mesh med pivot i urskivas senter. De peker opp (+Z) i hvile og dreies om lokal X.
4. Trekkjedene er del av skiltets mesh (ikke egne deler). Skal spilleren slå et skilt av, er det sporets `EmissiveFactor` som settes til 0.
5. Over kjøleveggen og på østveggen over vinduet er plassene ikke prøvd mot lysrørsarmaturene og Toms veggkort i spillet.

## Forhåndsvisninger

Eevee 960 x 540 i Toms stasjon, felles med `storefront` (samme bilder i begge mappene). Natt med glød lagt på etterpå. Ikke spillet.

- `ute_natt_4m`, `ute_dag_4m`: forfra på 4 m: PALOMINO, YUCCA LIGHT, ARROYO LAGER og OPEN i hvert sitt fag, luka fri.
- `ute_natt_1m5_soer`, `ute_natt_1m5_nord`: 1,5 m: rør, ramme, trafo, kjetting og krysninger.
- `ute_natt_bred`, `ute_dag_bred`: fra forplassen.
- `inne_natt_bak_disken`, `inne_dag_bak_disken`: skiltene bakfra, svarte rammer og trafoer; nedre to tredeler av rutene fri.
- `inne_natt_kjol`: COLD BEER, kaktusen og ICE over kjøleveggen.
- `inne_natt_klokke`: klokka og lysskiltet over vinduet.
- `inne_natt_prisliste`: sigarettprislista.
- `inne_natt_dor`: klistremerkene og høydestripa ved døra.
- `inne_natt_kunde_4m`: kundens blikk mot disken og vinduet.

## Svakt

- Ikke sett i Unreal. Styrken 20 på rørene og 1,6 på `M_SignLit` er gjettet; rørene er 9 til 12 mm og lyser lite opp rundt seg uten egne punktlys.
- Klokka: viserne og 12-tallet leses på 2,5 m i `inne_natt_klokke`, men nedre del av urskiva (Arroyo-skriften) blir hvit om natta. Viserne er flate firkanter (2 trekanter, ensidige).
- Ingen kollisjon: skiltene over kjøleveggen henger 0,1 m bak kjølerens front og over toppen, utenfor rekkevidde.
- Klistremerkene ligger 4 mm innenfor dørbladets midtplan; doors-settets glass kan ligge annerledes (z-kamp eller synlig glipp). Ikke prøvd mot doors-settet.
- Over kjøleveggen og over vinduet inne er plassene ikke prøvd mot Toms små veggkort i spillet.
- Lysskiltets og klokkas ledninger henger ned foran vindusoverstykket inne (ned til 7.73 og 7.77).
- Kartene er malt, ikke bakt.

## Kontroll

Bygd på nytt 8. des 13:14 sammen med `storefront` (maling, FBX, kontroll, bilder), `make_config.py` kjørt etterpå. `check_report.json`: alle 30 FBX lest tilbake med samme trekanttall og spor. Tekst kontrollert mot ordlista og «47». Rettet i denne runden: trekkjedet kortet (kula gikk 2,6 cm ned i kjølerens tak og ned i siktsonen), klistremerkene leses nå utenfra i forhåndsvisningen (baksidekulling), klokkebildet peker på klokka, `M_SignLit` 2,5 → 1,6, underkantene i JSON er målt i stedet for skrevet inn, importskriptet bruker felles `S47_LIFT_OUT`.
