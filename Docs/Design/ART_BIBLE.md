# SIGNAL / 47 · Kunstbibel: én stil, én teksturtetthet

**Status:** Uavklart, utkast til Toms godkjenning. Punkter merket «forslag – Tom avgjør» gjelder ikke før Tom har svart. **Gjelder:** alt som tegnes i Freeform (Unreal 5.8): bygg, rekvisitter, terreng, lys og etterbehandling. Første område er SARO, der det første helhetsbildet (hero shot) skal tas. **Sist kontrollert:** 26. november 2026.

Bakgrunn: Tom sammenlignet grafikken med demoer 26. november og kalte den et «lappeteppe». Vi har gamle webmodeller ved siden av nye modeller, og teksturtettheten spriker. Han ba om én helhetlig stil, ett område om gangen og SARO først. Hvilke modeller som skal ut, står i [WEB_MODEL_AUDIT](WEB_MODEL_AUDIT.md). Fargene følger [FARGEDESIGN](World/ColorDesign/FARGEDESIGN.md), og den gjelder fortsatt.

## 1. Referansepunkt

- **Et vanlig fargefoto fra New Mexico i 1986**, ikke synthwave. Bildet skal ligne et papirbilde eller en lysbildefilm: myke høylys, løftede svarte, lett korn og varme lamper mot blågrå natt. Malen er bensinstasjonen (Tom, 11. november: «som et ekte 1980-tallsfoto»). GPT-referansen til et skjermbilde fra spillet (`gptref.sh`) er målet vi itererer mot.
- **Troverdig 1980-tallsdesign** ([D-16](../Active/DECISIONS.md), [SARO_1986](SARO_1986.md)): utstyr fra staten, gjenkjennelige instrumenter, papir, metall og tekstil. Ting er brukt og vedlikeholdt, ikke ødelagt.
- **Stjernehimmelen endres aldri** (SkyKeep). Gradering og tåke skal ikke påvirke den.
- Tallene i [Toms 1980-tallsguide](World/ColorDesign/1980s_scifi_new_mexico_unreal_guide.md) er utgangspunkt for prøver, ikke fasit.

## 2. Palett og lys

Paletten er tabellen i FARGEDESIGN: ørkensand `#C4A77D`, solbleket stucco `#D8CBB0`, institusjonsgrønn `#596B5B`, slitt asfalt `#565B57`, blågrå natt `#1D2D3D`, varmt arbeidslys `#E1AF69`, natrium `#E07A2B` og kaldt fremmed lys `#DCE5DF`/`#D6F5F0`. Ingen nye hovedfarger uten Toms ja.

Lysregler, i denne rekkefølgen:
1. **Lyset kommer først, så materialer og til slutt gradering.** Et bilde skal virke i gråtoner før fargene justeres.
2. **Lyset skal ha en kilde.** Hver lyskilde hører til en synlig lampe, et vindu, en skjerm eller en bil. Det er ingen usynlige fyllys, bare en svak blågrå måne som felles fyll. Arbeidslys er omtrent 2700–3200 K, lysrør omtrent 4000 K med et svakt grønt stikk, og natriumlys omtrent 2000 K.
3. **Skumring og natt er hovedtidene.** Etter solnedgang bærer vinduer og arbeidslamper bildet. Om natta ligger lyset i lokale felt, og skyggen er blågrå og lesbar, aldri helt svart.
4. **Tåke gir dybde, ikke grå suppe.** Bruk høydetåke og svak volumetri. Lyskjegler bare rundt virkelige kilder, slik det er gjort for gatelykter og frontlys i FX-LIFT. Det fremmede lyset er det eneste kalde, harde lyset i bildet.

## 3. Én kilde per materialklasse

| Klasse | Kilde | Når noe annet |
|---|---|---|
| Bakke, grus, sand, playa, stein, klipper, busker og kaktus | **Megascans/FAB** (Tom eier dem: lista `MEGASCANS_SAMLET.md` og filene i `~/Desktop/SIGNAL 47/FAB`, utenfor Git; regler i [kjøpte biblioteker](../Research/Assets/README.md) og DECISIONS 23. nov). Megaplants legger Tom inn i editoren. | Aldri webspredning (`scatter-*`, `flora-*`). |
| Store bygningsflater: puss, blokk, betong, bølgeblikk, malte bord, asfalt | **FAB-flater** (`stucco`, `old_stucco`, `cinder_blocks_wall`, `concrete_wall`, `concrete_slab`, `rusty_corrugated_metal`, `painted_wooden_planks`, `flaky_painted_wooden_planks`, `old_plaster_wall`, asfalt). De brukes gjennom TownRemodels materialkontrakt `M_TR_Surface` (UV0 i meter, `UVScale = 1/tile_m`, ORH-pakking). | Codex-tekstur eller en egen tekstur bare for en flate FAB ikke har. Den skal kunne byttes uten kodeendring (22. nov). |
| Byggets form | **Egen Blender-modell**, bakt, med UV i meter og FAB-flatene over. | Tripo aldri for bygg. |
| Viktige rekvisitter (hånd, bord, konsoll, det spilleren bruker) | **Pipelinen for viktige objekter:** referansepakke, deretter Blender og bakt PBR (4K ved behov). Eide FAB- og Cosmos-deler går foran ny modellering. | Poly Haven CC0 når ingen eid kilde passer. |
| Mellomstore og bakgrunnsrekvisitter | **FAB/Cosmos**, så Poly Haven og Free | **Tripo** bare utenfor hånds rekkevidde og etter ny UV og ny baking. |
| Grafikk: skilt, plakater, etiketter, skjermtekst | Codex/ChatGPT eller egen tegning, på et kort med riktig målestokk | Cosmos skal aldri brukes som AI-referanse. |

Webmodeller og kodebygde bokser skal ikke synes i ferdige bilder. De kan bare ligge igjen som kollisjon eller reserve når en modell mangler.

**Forslag – Tom avgjør:** vi slår sammen de mange pussmaterialene til én familie med to eller tre fargevarianter: `M_SaroSite_Stucco`, `M_FieldStation_Stucco`, `M_Mesa_Stucco`, `M_Town_*Stucco`, `MI_Homes_*Stucco` og `MI_PT2_MotelStucco`. Familien bygges på FAB `stucco` og `old_stucco`, som er lastet ned, men ikke importert. Vi gjør det samme for betong og blokk.

## 4. Teksturtetthet (forslag – Tom avgjør)

Dette har vi i dag:
- **Webmodellene:** teksturer på 512–1024 px, malte flater ned til 64 × 64 px, og ruhet fast på 0,9–1,0 over alt. I kontrollrommet har 134 av 189 webmesher ingen tekstur, bare flat farge.
- **TownRemodel:** 2K-sett per 2–4 m, altså omtrent 512–1024 px/m. Fôrbutikkens fasade har 1,25 m per gjentak, omtrent 1640 px/m.
- **FAB-flatene:** 2K per omtrent 2 m, omtrent 1024 px/m.

Naboflater i samme bilde kan dermed skille seg med en faktor 10–20. Det er lappeteppet.

| Klasse | Mål | Grunn |
|---|---|---|
| Rekvisitter i hånd- og bordavstand (under 1,5 m): konsoller, telefon, papir og krus | **1024 px/m**; papir, tekst og skjermramme opptil 2048 px/m | Spilleren ser dem på 0,5–1 m. Det er vanlig nivå for førstepersonsspill. |
| Innvendige vegger, gulv, dører og bygg sett fra forplassen (under 15 m) | **512 px/m** i grunnsettet + detaljnormal på 1024 px/m | Dette matcher TownRemodel og FAB. 2K dekker 4 m vegg. |
| Bygg, biler og gjerder på middels avstand (15–60 m) | **256–512 px/m** | Avstanden halverer det som synes. Samme materialfamilie som nær. |
| Terreng | **256 px/m** i grunnsettet + detaljlag på 1024 px/m som tones inn nær kameraet + makrovariasjon over 30–60 m | Dette er den vanlige blandingen for store flater uten synlig gjentak. |
| Bakgrunn (over 150 m: fjell, mesaer og fjerne bygg) | **16–64 px/m** | Det er formen og fargen som teller. |

Regel: **to flater som synes i samme utsnitt, skal ikke ligge mer enn 2× fra hverandre i tetthet.** Kontrollen gjøres med sjakkmønster i Blender og med Unreals visningsmodus for teksturtetthet før import.

## 5. Materialverdier, slitasje og skala

- **Albedo:** sRGB 40–240. Ingenting er renere hvitt enn papir (`#E9E1CF`), og ingenting er mørkere enn asfalt eller kull. Metallisk er enten 0 eller 1. Puss, støv, rust og maling er 0.
- **Ruhet:** sand, puss og støv 0,8–1,0. Malt metall og linoleum 0,4–0,7. Lakk og krom 0,15–0,35. Glass og CRT 0,05–0,2. Ruheten skal alltid ha et kart med variasjon (± 0,1–0,15), aldri én konstant over hele flaten.
- **Slitasje i tre nivåer:** *brukt* er SARO og Caliche: støv langs gulv og sokkel (0–30 cm), blekede sørvegger, fingermerker og skraper. *Forsømt* er gården og trailerparken. *Forlatt* er Station 01, Breather og gruva. Skitt over store flater bruker den felles makromasken (7,3 m) og East Wing-dekalene.
- **Skala:** dører er 2,03 × 0,91 m, bord 0,74–0,76 m, disker 0,91 m, takhøyde 2,4–2,7 m, trinn 0,18 m og betongblokk 0,41 × 0,20 m. Hvert nytt bygg prøves med en referansefigur på 1,78 m før det tas inn.

## 6. Etterbehandling og kamera (forslag – Tom avgjør)

- **Eksponering:** manuell og fast per tid på døgnet, som koden gjør i dag (`AEM_Manual`). Ingen automatisk lysjustering i mørke rom.
- **Gradering:** look86 er felles grad for hele spillet. Den er av som standard til Tom har prøvd den (26. nov). Hvert område skal ikke ha sin egen grad. Lokale etterbehandlingsvolumer bare der Tom har sagt ja (bensinstasjonen, kinoen, fôrbutikken og sheriffkontoret).
- **Korn** 0,15–0,25. **Vignett** høyst 0,3. Guiden sier 0,45, men det spiser kantene i spill. **Bloom** lavt og lokalt rundt sterke kilder, med svak rødoransje glød (halation) rundt billys og gatelys. Kromatisk avvik bare helt ytterst. Svartnivået løftes mot `#10151A`.
- **FOV:** manifestets kamera har 70° vertikalt synsfelt (Three.js-mål), og Unreal regner det om til horisontalt. Det er omtrent 100° horisontalt i 16:9, og det får bygg til å virke små. Det er ikke målt i spillet. Forslag: 60° vertikalt (omtrent 90° horisontalt) som standard, 50–55° for regisserte bilder og fotokameraet. Spillerens FOV-valg beholdes.
- **Helhetsbildet ved SARO:** utsnittet tas fra forplassen mot hovedbygget og East Wing i skumringen, med arbeidslys på og antennene bak. Bildet er godkjent når alt i rammen kommer fra kildene i del 3, tettheten ligger innenfor 2×, ingen flate har flat farge, og samme utsnitt holder i gråtoner. Før- og etterbilder tas i installert spill, som vanlig.
