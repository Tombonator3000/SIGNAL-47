# Eksisterende Tripo-modeller til UFO-/bilprøven

**Status:** Gjeldende. **Gjelder:** UE5.8.4, Linux, private Tripo-kilder. **Sist kontrollert:** 1. november 2026.

Klargjør Toms teksturerte GLB-originaler i Blender og skriver tre målte statiske LOD-er for Unreal. Skriptet lager ingen modell, hjul, kupé, kollisjon eller spillinteraksjon. Sammenbygde hjul blir ikke skåret løs eller erstattet med falske deler. Råmodell, avledede filer og den private konfigurasjonen skal ligge utenfor offentlig Git.

**Mens Tom spiller: bare kildearbeid og `--validate-only`.** Blender, import i Unreal, bygg og grafiske prøver venter. Kjør én tung jobb om gangen gjennom prosjektets vanlige vakt. Skriptet starter aldri motoren selv.

## Privat konfigurasjon

Lag `sources.json` utenfor checkout. Dette er et format-eksempel; sti, mål og retning må velges etter faktisk kildeinspeksjon. Eksempelmålene er ikke en måling av Toms jeep.

```json
{
  "version": 1,
  "output_root": "/private/tripo-fleet/prepared",
  "models": [
    {
      "id": "classic_jeep",
      "name": "SM_TripoFleet_ClassicJeep",
      "label": "Tom's classic jeep",
      "source_glb": "/private/tripo-fleet/raw/classic-jeep.glb",
      "source_forward": "-Y",
      "source_up": "+Z",
      "target_dimensions_m": [1.85, 4.0, 1.8],
      "fit": "uniform",
      "fit_axis": "length",
      "pivot": "ground",
      "lod0_max_triangles": 65000,
      "lod_ratios": [1.0, 0.5, 0.2],
      "lod_bounds_tolerance": 0.08
    }
  ]
}
```

`source_forward`/`source_up` beskriver geometrien **etter vanlig glTF-import til Blender**, med ortogonale akser fra `+X`, `-X`, `+Y`, `-Y`, `+Z`, `-Z`. De angir en fysisk retning; skriptet gjetter ikke front fra symmetriske UFO-bounds. `target_dimensions_m` er ønsket `[bredde, lengde, høyde]`. Standard `fit: uniform` bruker bare `fit_axis` (`width`, `length`, `height` eller `longest`) for skalafaktoren og bevarer proporsjonene. Faktiske øvrige mål føres i kontrakten. `fit: exact` er et uttrykkelig valg om ulik skalering langs aksene.

`pivot: ground` legger hele modellens laveste geometri på Z=0 og sentrerer XY, mens `center` sentrerer alle tre akser. Ground-pivot er geometrisk; den beviser ikke hjulkontakt på terreng. UFO kan bruke center. Samme normalisering og pivot brukes på alle LOD-er. `lod_bounds_tolerance` tillater maksimalt oppgitt andel av LOD0-utstrekningen per bounds-side, med 1cm gulv. For stor silhuettendring avvises og krever høyere forholdstall eller manuell vurdering.

Valgfri `lod0_max_triangles` setter et uttrykkelig budsjett for den klargjorte LOD0-kopien. Uten feltet beholdes originalt trekanttall i LOD0. Eksempelets 65 000 er et prøvebudsjett, ikke godkjent kvalitet. Når råmodellen overstiger budsjettet, reduseres bare arbeidskopien med Decimate etter at `original.blend` er lagret. Faktiske trekanter telles etter reduksjon og validering; ved behov tillates én målt korreksjon før for høyt antall avvises. LOD1/2 lages deretter uavhengig fra den ferdige LOD0-kopien, etter `lod_ratios`. Dermed betyr `[1,.5,.2]` prosent av den klargjorte LOD0, ikke av råmodellens million trekanter. Samme bounds-/UV-/materialkontroll gjelder også reduksjonen til LOD0. `lod0_preparation` i modellkontrakten viser kildeantall, faktisk LOD0-antall, budsjett og eventuelle reduksjonstrinn. Original PBR og høyoppløst `.blend` bevares.

ID er unikt, maksimalt 40 ASCII-tegn og starter med liten bokstav. Navn starter med `SM_`, er unikt og maksimalt 63 ASCII-tegn. Råkilden skal ikke ligge under `output_root`. En eksisterende `original.blend` gjenbrukes uten overskriving når kildehash stemmer; endret råmodell krever ny privat output-mappe.

## Kjøring

Lett kontroll leser GLB-header, materialsemantikk, innbakte bildereferanser og konfigurasjon. Den importerer verken `bpy` eller `numpy` og oppretter ingen output-filer:

```sh
python3 prepare.py --sources /private/tripo-fleet/sources.json --validate-only
```

Når spilløkten er ferdig, kjør den vanlige Blender-vakten rundt:

```sh
blender -b -t 2 --python prepare.py -- --sources /private/tripo-fleet/sources.json
```

`--only classic_jeep,police_car` velger konfigurerte ID-er. Ingen nedlasting, betaling, nettverkskall, ny Blender-installasjon eller automatisk Unreal-kjøring følger med.

## Bevarte kilder, materialer og eksport

Hver modell får følgende filer under `<output_root>/<id>/`:

- `original.blend`: importert original med originale navn, hierarki, UV-er, materialnoder og pakkede bilder. Lagres før normalisering og reduksjon; rå GLB endres aldri.
- `original-source.json`: kobling til råfil, Blender-versjon og originalobjekter. Dette er metadata for å beskytte den redigerbare originalen mot feil kilde ved gjenkjøring.
- `prepared.blend`: separat normalisert modell og tre LOD-objekter. LOD1/2 er skjult i forhåndsvisning; originalen ligger i sin egen fil.
- `exports/<name>.fbx`, `exports/<name>_LOD1.fbx`, `exports/<name>_LOD2.fbx`: samme nulltransformasjon, materialrekkefølge, UV-er og koordinatramme.
- `textures/`: bytekopier av de opprinnelige innebygde PNG-/JPEG-bildene, med uendret oppløsning og uten ny komprimering, grønn-invertering, baking eller ny UV-projeksjon.
- `materials.json`: originale glTF-faktorer og semantiske teksturreferanser. BaseColor-faktor er lineær. Pakket MR bruker G=roughness og B=metallic, hver med opprinnelig faktor. AO bruker R og sin styrke. Emisjon har eget kart, faktor og styrke. Normaler er merket `OpenGL`; eventuell grønn-invertering til Unreal skjer bare i den native importeren. MASK/BLEND, alpha cutoff, alpha og two-sided bevares i sidecar.
- `model_contract.json`: faktisk trekanttall, bounds, mål, UV-/materialnavn, brukte materialer og 12 asymmetriske geometriprober per eksportert LOD. LOD-er må gi positive og strengt fallende trekanttall.

Originalt materiale i `.blend` beholder glTF-nodene. Sidecar er nødvendig fordi FBX alene ikke overfører glTF-PBR-semantikken pålitelig. UV-transformer, alternative tekstur-UV-er, materialutvidelser som transmission/clearcoat, teksturkomprimeringsutvidelser, vertexfargemultiplikasjon, rigg og animasjon avvises med konkret feil. De blir ikke lydløst flatet ut. Understøttet materialutvidelse er `KHR_materials_emissive_strength`. Importerte, teksturløse materialfaktorer er tillatt når geometrien har original UV0; manglende materialer/UV-er avvises.

Alle LOD-er måles **etter** faktisk reduksjon, `mesh.validate` og fjerning av ubrukte kontrollpunkter, ikke fra ønsket prosent. Oppryddingen bruker `delete_loose` med sletting av flater av, og krever uendret antall overflatepolygoner. Geometriprobene velges bare blant polygonenes faktiske hjørneindekser, slik at et løst punkt som ikke kan tegnes i Unreal ikke blir brukt som renderbevis. Normale meshmodifikatorer evalueres til egne kopier, kildemeshene endres ikke. Reduksjonen er Blender Decimate; ingen automatisk reparasjon av silhuetten, nye interne deler eller topologisk hjuldeling påstås.

Jeepens faktiske seter og kupé er beholdt. `glass_regions` angir inspiserte vindusflater i den ferdig normaliserte Blender-rammen. Bare hele rutetriangler får egen materialslot med tynn alpha-rute, 12% opasitet og lav ruhet. Det er et separat rutemateriale, uten temporal maskering av karosseriet. Det er ikke volumetrisk brytningsglass. Original kroppstekstur, UV, normalmap og opaque-lakk endres ikke. `lamp_regions` markerer bare eksisterende front-/baklykter med R/G-hjørnefarger; valgfri `ellipse_xz` avgrenser runde linser. Native materialet legger de styrte lampeparameterne til den opprinnelige emisjonsgrenen. Ingen helbil-emisjon brukes. De små, faktisk fargelagte LOD0-linseflatene beholdes identisk i lavere LOD-er mens resten reduseres; trekanttall og materialslotter måles etter sammenføyningen.

`preview.py` gir enkle CPU/PBR-bilder av råkilde eller ferdig modell, med originale materialer og opptil 480px som standard. Kjør gjennom den samme motorvakten; det er en tung jobb. For Jeep kan `--stage prepared --only classic_jeep --views overview,front,side,driver` kontrollere den faktiske, konfigurerte førerplassen. Råkilde viser front -Y etter glTF-import; ferdig eksport har front +Y for å passe prosjektets målte FBX-konvertering.

`split_patrol_door.py` kjøres etter `prepare.py`, før native import. Den skiller ut de inspiserte ytre førerdørflatene fra hver faktisk politi-LOD med samme profil og hengsel. Karosseri og dør er en komplementær deling av de opprinnelige flatene, med kilde-UV/materialer; ingen dørinnmat modelleres. Dørens bakside bruker samme kildemateriale tosidig. Original GLB og `original.blend` forblir uendret. Åpen dør må vurderes visuelt i Unreal fordi Tripo-kilden ikke har en egen forfatterrigget dør.

## Kontrakt mot native import

Toppen `<output_root>/manifest.json` har `version`, `coordinates` og `models`. Hver modellrad har `id`, `name`, absolutt `output_dir`, relative `contract`/`materials`, `source_glb`, `source_sha256` og `status`. Modellkontrakten har `parts[meshnavn]` med `asset_folder`, LOD0-målinger og `lods` med nøyaktig LOD0, 1, 2. `fbx` i hver LOD-rad er relativ til modellmappen. `materials` er alle bevarte slotter; `used_materials` er bare de som faktisk har flater i det nivået. Manifestet publiserer modellen først når alle tre eksportene er ferdige.

Blender: meter, X=bredde, Y=lengde, Z=opp, front=+Y. FBX: `axis_forward=-Y`, `axis_up=Z`, metriske enheter. Følg eksisterende `fieldintegration/import_recipe.py`: legacy FBX, `force_front_x_axis`, scene-/enhetskonvertering og import-yaw +90°. Den etablerte native konverteringen er `UEcm=(Bx,-By,Bz)*100`, altså front -Y i Unreal og front -Z i spillets Three-koordinater. Alle tre LOD-er skal gå gjennom samme importer. Ikke gjenbruk en annen aksekonvertering bare fordi materialene ser riktige ut.

Spillets verdenskoordinater bruker derimot `S47Three::ToUE(X,Y,Z)=(100X,100Z,100Y)`. FBX-lokalaksenes fortegn skal ikke brukes på verdensfotavtrykk eller sceneankre. En ferdig mesh har dermed runtime Three=`(Bx,Bz,-By)` før eventuell verdensrotasjon.

Generert kontraktstatus er `PREPARED_NATIVE_UNVERIFIED`. Native import må kontrollere **hvert faktisk render-LOD** mot egne bounds/prober og egne trekanttall. Endelig visuell prøve må dekke front, side, terrengkontakt, teksturer, LOD-skifter og eventuelle cockpit-/interaksjonsankre før en spillmodell erstattes. Disse skriptene endrer ingen eksisterende spillanker, plassering, bilinnmat eller gameplay. Lisens-/publiseringsvurdering av de faktiske Tripo-kildene og derivatene tilhører leveransen; råfiler og Blender-/FBX-/teksturderivater holdes private.

## Gjenbruk og prøvestatus

Bruker prosjektets målte FBX-oppsett fra `fieldintegration/import_recipe.py` og flåte-/PBR-prinsippene i `sarofleet/build_fleet.py` samt originalbevaringen i `triponpcs/prepare_roswell.py`. Bibliotekssøk fant [lod-pipeline](https://github.com/arjun988/blender-skills/blob/8f778d2405a214b508d4c7d80742be8e43acdd52/.claude/skills/lod-pipeline/SKILL.md): separat LOD0-grunnlag, stabile materialslotter og silhuettkontroll er tilpasset. Referansen er katalogisert som UNVERIFIED for vår stack; ingen MCP-installasjon eller fremmed skriptkode er kopiert.

Fem faktiske Tripo-kilder er eksportert med Blender og importert til UE5.8.4: jeep, trekkvogn, politibil, trekant-UFO og tallerken. Samlet originalgeometri 3 769 015 trekanter er redusert til 364 631 i LOD0, med to ytterligere avstandsnivåer. Native import, tre LOD-er, kilde-PBR og faktiske Vulkan-bilder består. Politidøren er separat geometri med bevart hengsel. Runtime bruker jeep på serviceetappene, original truck i sideparkeringen, trekkvogn ved diner og ny politibil. De to UFO-ene kan vises/fjernes under F10 «Tripo craft preview».

Jeepens originale hjul er sammenbygget med resten av modellen og ruller ennå ikke separat. Ingen feil hjulsett er lagt utenpå. Kjørbar prøve, faktisk førerutsikt og levende instrumenter er sett; naturlig menneskelig kjørefølelse gjenstår å vurdere. Private native assets finnes under `Content/Licensed/TripoFleet`; andre arbeidskopier må få denne lokale mappen før de pakker, ellers bruker runtime eksisterende reservekjøretøy. Råfiler, Blender-kopier og teksturer forblir private.

## Separat Jeep-innside

`interior.py` leser den eksisterende private `prepared/classic_jeep/prepared.blend` og lager en separat `interior-20261101`-derivatmappe. Original GLB, `original.blend` og `prepared.blend` beskyttes med hash. Arbeidskopien får et formet Jeep-dashbord, tre runde målerflater, eget ratt med sentrert rotasjonspivot, rattstamme, pedaler, gir-/4WD-spak, brytere, hanskerom, innvendig trim og et åpent kompasshus. Eksisterende grove ratt-/dash-/spakflater fjernes kun som hele kildetriangler i avgrensede kupéområder, med rutematerialet beskyttet. Første forhåndsvisning må bekrefte at kildeseleksjonen er presis.

Kjør gjennom prosjektets vanlige motorvakt, etter at tungkjøringsvinduet er ledig:

```sh
blender -b -t 2 --python interior.py -- --source /private/prepared/classic_jeep --output /private/interior-20261101 --preview
python3 import_interior.py --manifest /private/interior-20261101/manifest.json
```

Blender-jobben skriver en redigerbar `jeep-interior.blend`, tre forhåndsvisninger, original kilde-PBR under egne `_CabTrim`-materialnavn, egne små PBR-teksturer for den nye innmaten, tre målte FBX-LOD-er per del og `anchors.json`. Det er sju native deler: `SM_TripoJeep_InteriorBody`, `Interior`, `Steering`, `SpeedFace`, `FuelFace`, `TempFace` og `RadioFace` med samme prefiks. Instrumentflatene beholder identisk geometri i de tre LOD-ene for lesbarhet. Bare rattet eksporteres rundt lokal null; øvrige deler bruker hele kjøretøyets målte koordinatramme.

Native import skjer separat med `S47_JEEP_INTERIOR_MANIFEST`, `S47_JEEP_INTERIOR_REPORT` og `S47_JEEP_INTERIOR_APPLY=1` satt før editoren kjører `import_interior.py`. Importeren bruker samme legacy FBX-/PBR-oppsett og kontroller av alle faktiske LOD-er som resten av flåten. Nye navn bevarer tidligere reservekarosseri og dets materialer. Runtime skal først bytte karosseri når alle sju delene er tilgjengelige, og skal overstyre de fire nye instrument-/radioflatene med eksisterende levende `MGauge`/`DashRT`. Forhåndsvisningens lille atlas er kun en original plassholder; det erstatter ikke levende instrumenter. Kompasskort, visere, nøkkelfunksjon og radio styres fortsatt av runtime. Ekstra olje-/voltmålere er foreløpig statiske.

Ankere er oppgitt i runtime Three-meter og gjentas i generert `anchors.json`: førerøye `(-.41,1.70,.65)`, ratthub `(-.41,1.29,.08)` med radius `.185`, speedometersentrum `(-.04,1.26,-.125)` med radius `.095`, bensin `(.16,1.31,-.125)` og temperatur `(.28,1.31,-.125)` med radius `.036`. Målerfront og viserakse er `Three +Z`. Kompasskortets sentrum er `(-.28,1.530,-.20)`, husradius `.047`, yaw `-.151765`; foten møter dash-toppen ved `1.470`. Separate forfatter- og importskript er syntakskontrollert. Første faktiske Blender-eksport består: ryddet kildekarosseri har 82 993 / 41 533 / 16 668 trekanter, ny innmat 26 444 / 15 866 / 8 448 og ratt 2 032 / 1 218 / 650. Alle sju deler består native import med tre faktiske LOD-er og strenge trekanttall/geometriprober. Mikroskopiske forfatterflater under 1e-10 m² fjernes før måling; kildekarosseriet bruker ingen slik opprydding. Faktisk kupé er sett i Unreal. En observert V-vending av levende atlasutsnitt kompenseres bare under FBX-eksport av de fire måler-/radioflatene, med eksakt gjenoppretting av Blender-UV etterpå; nytt bilde i spillet må bekrefte denne siste UV-rettelsen.

Natt 1. november: sju nye interiørdeler er eksportert/importert med korrekt ramme og faktiske render-LOD-er. Vulkan fører-/instrumentbilder består med levende DashRT på de fire flatene. FBX-flatenes V-akse vendes selektivt ved eksport, mens redigerbar Blender-UV beholdes. Egne mikroskopiske falsflater under 10 × 10 µm ryddes før måling; originale Tripo-flater og native geometritoleranser endres ikke. Oppdeling, silhuett og funksjonslesbarhet er også vurdert med [vehicle-artist-referansen](https://github.com/arjun988/blender-skills/blob/8f778d2405a214b508d4c7d80742be8e43acdd52/.claude/skills/vehicle-artist/SKILL.md) fra prosjektbiblioteket. Den generiske referansen er UNVERIFIED for vår stack; prosjektets målte Blender-/UE-løype er brukt. Ingen MCP eller addon er installert.

### Lokal frontrute- og speilretting, 1. november

`interior.py` skriver nå som standard til en ny privat mappe, `interior-window-service-20261101`, fra den eksisterende `prepared/classic_jeep`. Den opprinnelige GLB-filen, `original.blend`, `prepared.blend` og forrige `interior-20261101` beholdes. Skriptet kontrollerer kildehash før og etter. Bare den inspiserte frontrute-/speilgruppen i Blender-meter `[-1.025,-.22,1.445]` til `[1.025,.62,2.12]` tas ut av derivatet, også kryssende kanttriangler. Målte uttak føres per LOD og avvises hvis de overskrider de lokale grensene. Resten av karosseriet får ingen global utglatting eller materialendring.

Gruppen erstattes med rette rammedeler, tetningslist, én plan 10 prosent alpha-rute uten kildeatlas, normalmap eller brytning, og stive speilhus med plane metallflater. Speilene bruker vanlig miljørefleksjon, ikke et eget bakoverkamera. De samme sju native delene og instrument-/førerankrene beholdes. Blender-derivatet og native import består; nytt førerbilde, spillkontroll og pakking utføres separat før leveransen kan regnes som visuelt bekreftet. Ingen private modeller, teksturer eller genererte assets inngår i denne kildeendringen.


## Jeep-lookdev: eksisterende CJ-karosseri, 2. november 2026

`jeep_lookdev.py` bruker det private `interior-window-service-20261101`-derivatet som kilde. Det må kjøres i Blender gjennom prosjektets produksjonsreservasjon. `--preview` lager tre sammenlignbare bilder; `--inspect-only` måler hjul og seter uten eksport. Original GLB, atlas og tidligere Blender-kilder bevares.

`copcar_lookdev.py` rydder politibilen (`police_car`) fra `prepared/police_car/prepared.blend`: dreide hjul i stedet for Tripo-hjulene, tonet glass (dørruten følger døren; Tripos malte front- og bakrute med utkutt slettes helt og erstattes av én hel rute per åpning, med gummilist ved bakkanten), egne lakk-/krom-/trim-/lykt-/vindusslotter og LOD1/2. Atlas, UV, navn, skala, pivot og hengsel er uendret. Kjøres i Blender gjennom produksjonsreservasjonen: `blender -b -t 2 --python copcar_lookdev.py -- --output <dir> --preview` (eller `--inspect`). Utdataens `manifest.json` importeres med `import_assets.py` (`S47_TRIPOFLEET_MANIFEST=<dir>/manifest.json S47_TRIPOFLEET_APPLY=1`). Tilbakestilling: importer `prepared/manifest.json` med `--model police_car`. Lakken kan justeres med `--paint-normal`/`--paint-roughness`.

Nye vinyl-, gummi-, lakk- og metallmaterialer bakes i Blender til egne små PBR-kart. Felger og seter tilpasses kildegeometrien. De sju eksisterende native delnavnene, førerøyet, levende instrumentflater, rattakse og lampemasker beholdes. Kabinmanifestet beholder også et komplett karosseri med faste hjul som reserve; separat hjuldeling beskrives nedenfor. Native import bruker `import_interior.py` med det nye private manifestet; prosedyren erstatter ikke kildebanken før visuell kontroll.

Karosseriets overlevende kildevertices flyttes ikke. Det valgfrie `--smooth-normals` gir ujevne Tripo-paneler glattere lys ved at hjørnenormaler overføres fra en sveiset, Laplace-glattet privat proxy (bare lakkflater, vertexgruppemaske); delte kildekanter får like normaler, så ingen sprekker åpnes. Dette er ikke full retopologi av bilen.

Runde 2, 2. november (Claude): årsaken til seteartefaktene var ikke FBX-glatting, men at Tripo-kupeen er enkeltsidig med mange normaler som peker bort fra føreren (gulv, setesider, rullebøyle), og at de store sammensmeltede kildesetene ikke hadde gulv under seg. Unreal kuller baksidene, så bakken syntes som lyse trekantrester. Kupevolumet får nå et speilvendt tvillingflate-sett med egne normaler, en takket gummiplate er målt mot lasteplanet (z 0,61 m, samme nivå som pedaler og girhylser), med tåbrett, seteforhøyninger og tosidige setematerialer, og en løs Tripo-plate mellom forsetene fjernes. Materialfordelingen følger CJ-7 Renegade: ren hvit emalje, svarte skjermkanter, rullebøyle, gulv og grillspalter, lyse stålfelger og brun vinyl. Uleselige Tripo-dekaler på panser, sider og bakluke blir ren lakk. Diagnosebildene rendres med baksidekulling som i Unreal før import.

Tvillingflater får bare flater som vender ryggen mot et øye i kupeen og ligger over gulvplaten. `S47TripoFleet.cpp` avviser en del med over 100 000 trekanter i LOD0 og faller da stille tilbake til den opprinnelige Jeepen. Derfor stopper skriptet over 96 000; faktisk antall står i manifestet for hver variant.

Speil: Codex sine stive sidespeilhus på frontrutehengslet beholdes, men dreies om den loddrette braketten mot halveringslinjen mellom førerøyet og rett bakover (venstre 16 grader, høyre 30 grader). Et lite svart innvendig ryggespeil med kort arm henger midt under øvre rammelist. Hvert speil har én plan glassflate med eget slot, `MI_JeepMirrorGlass_L`, `_R` og `_Rear`, i `SM_TripoJeep_Interior`, med full UV 0..1. Senter, normal, opp-vektor, U-akse og størrelse i native UEcm skrives til `mirrors` i `anchors.json`. `import_interior.py` godtar nå også materialprefikset `MI_JeepMirrorGlass_`.


### Kabin og separate kildehjul

Kabinens gamle gulv- og seteryggflater klippes lokalt før nye seter og gulv tilpasses. Sømmene følger de buede putene. Klipping bevarer hjørnenes UV-er og lampemaske; bare det genererte derivatet trianguleres. Eksplisitte kildehjørnenormaler kopieres sammen med skarpe kanter og grensene til opprinnelig flate polygoner. Nye trianguleringsdiagonaler forblir glatte. Eksporten stopper hvis normalavviket overstiger 0,001 eller lampemasken endres utilsiktet.

Etter kabingenerering kjøres `split_jeep_wheels.py --source <kandidat>/classic_jeep --output <hjulderivat> --strategy reference --export` i Blender gjennom samme produksjonsreservasjon. LOD1s målte hjuløyer styrer klassifiseringen av originale flater i LOD0 og LOD2. Karosseriet og de fire hjulene utgjør en fullstendig, komplementær deling; ingen erstatningsdekk lages. Hvert hjul eksporteres relativt til sitt målte nav, med opprinnelige UV-er, materialer og hjørnedata. Det private `wheel_anchors.json` angir nav, radius og kontroller per LOD. Kildeblenden forblir urørt.

Hjulmanifestets fem deler importeres med den eksisterende `import_assets.py`, etter kabinens sju deler via `import_interior.py`. Runtime velger hjulfritt karosseri og alle fire hjul samlet; ved manglende del beholdes det komplette karosseriet med faste hjul. Den eksisterende kjøredriveren leverer rulling, styring og fjæring. Blender-kontroller alene beviser ikke bevegelser eller materialuttrykk i Unreal; målrettet native kjøring og visuell kontroll kreves før levering.

## Jeep 2: ny, egen SARO-bil etter Toms referanser (17. november 2026)

**Status:** Blender-leveranse og kode klar; ikke importert eller prøvd i spillet. Egen design uten merker; ingen kildemodell.

`jeep2_labels.py` (vanlig python3 med PIL) tegner etikettatlas, «SARO 07»-dekal og en forhåndsvisning av det levende dashbordlerretet. `jeep2_cab.py` bygger kupé og dashbord, `jeep2_body.py` hele bilen (karosseri, hjul, veltebøyle, rack) og skriver leveransen. `jeep2_soft.py` er en ren CPU-visning for layout, `jeep2_sheet.py` setter stillbilder ved siden av referansen. Alt privat havner i `~/scratch-bm/jeep-model-20261117`, aldri i Git.

Hver Blender-kjøring er kort og går bare når ingen leveranse pågår (ingen `mergegate/DELIVERING`, ingen motor-/leveransejobb). Rekkefølge:

```bash
python3 jeep2_labels.py
blender -b --factory-startup -P jeep2_body.py -- --no-export --bake-group Dash     # så Floor, Body, Wheels: én gruppe per kjøring
blender -b --factory-startup -P jeep2_body.py -- --bake-reuse --render kontroll    # leveranse med tre LOD-er + fire stillbilder
python3 import_jeep2.py --manifest ~/scratch-bm/jeep-model-20261117/delivery/manifest.json   # bare plan, utenfor Unreal
```

Leveransen følger formatet til `import_assets.py` (manifest, `model_contract.json`, `materials.json`, tre målte LOD-er per del). Slitte flater er bakt til BaseColor/Normal/ORM per gruppe (Dash 4K, Floor 2K, Body 4K, Wheels 2K, hjulene deler ett sett); etiketter, dekal, levende flater, glass, speil og lykter er egne slots. Lyktene har hjørnefarger for `S47Headlamp`/`S47Taillamp` slik den gamle Jeepen har.

Karosseriet (18. november): ett loftet panser med midtfold, ett flatt sidepanel per side med hjulåpninger og dørutsnitt, sveipte skjermbreddere med flat topp, grill med mørk ramme og vannrette ribber, hvite stålfelger med åtte runde hull og blokkmønstrede dekk. Bare gruppene som er endret bakes på nytt (`--bake-group Body`, `Wheels`, `Floor`); `--render <tag>` gir også side, front, bak og seter. Hver Blender-kjøring går gjennom motorvakten og holder seg under fem minutter.

Detaljrunde r12–r14 (18. november, Tom: «trenger litt mer detaljer»): brukt lakk (avskalling på kanter og ribber, solbleket overside, støv som tetner nedover, rustsig under beslag via et oppovervendt okklusjonsoppslag i `worn()`), panser med pregede ribber og mer fall mot nesen, panser- og frontrutehengsler, spennlåser og viskermotor ved ruten, stigplate på terskelen, lykter i flukt med grillrammen med blank reflektorskål, riflede baklykter, dekk med skråstilt mønster og sidevegg-ringer, sveiser og klemmer på veltebøylen, surreringer på racket, antennefeste med fjær, slankere dashbordtopp med polstret kant, synlige skruer og fuger, hanskerom med lås, typeskilt og dekktrykkmerke (nye felt `vin` og `tyre` i etikettatlaset), flere kabler, gummimatter med kant og hælpute, tykkere pedaler og sømmer på setene. Samme 36 deler, samme slots, pivoter og ankre; bare mesh og teksturer er nye. Hver gruppe bakes nå som én sammenslått kopi uten gjennomsiktige flater (Dash gikk fra 100 s til 15 s per pass). `--out <mappe> --bake-preview 2048 --no-export --render p1` gir en rask prøve uten å røre leveransen.

Runde r15 (22. november, JEEP2-ROUND2-20261118, etter kritikernes 5/10 mot Toms firebildeark): `jeep2_body.py` og `jeep2_cab.py` her er r15. Panseret er lavere og flatere, 1,385 m ved ruten til 1,285 ved nesen (`HOOD0`, `HOOD_FALL`; r14: 1,445 til 1,22). Skjermtoppene ligger i flukt med panseret, og den høye cowl-boksen er byttet mot en lav torpedoplate (`build_shell(scuttle=…)`). Skjermbredderne er slankere, lakken er kremfarget, og dashbordet har naglede, pregede sømmer. Bobbleheaden har en egen gummipute på dashbordhylla, three (−0,12, 1,4726, −0,185) (`BOBBLE`). Halen er 10 cm kortere, slik at reservehjulet ligger innenfor spillets `HalfLength` 2,12. Alle 36 pivoter er de samme som i r14. De nye valgene `--blend`, `--delivery` og `--stills` legger en runde ved siden av den forrige i stedet for over den. r14-generatorene er den siste Git-versjonen før r15, `a0b03cb4e` (`git show a0b03cb4e:unreal/Signal47/Tools/tripofleet/jeep2_body.py`, likeså `jeep2_cab.py`; `git log -- <fil>` finner den om historikken er flettet om). Spillet skiller r14 og r15 på karosseriets målte lengde (`FS47Fleet::Jeep2Reach`, under 2,17 m er r15), så koden passer begge importene. Runden er ikke importert eller prøvd i spillet, og Tom har ikke godkjent den.

Runde r16 (10. desember, JEEP2-ROUND2-20261118 oppfølging mot Toms firebildeark, r16/r16b/r16c):
- Slanket skjermbredderne til en stram 1980-talls presset platefals (`11,5 mm` utstikk, `23 mm` bredde, taper inn ved endene, med små `2,6 mm` stålnagler) og rundere hjulbuehjørner (`fillet` `0,15 m`, `ARCH_Z = 0,965`), slik firebildearket viser.
- Lukket bakre hjulhus (`rear_wheelhouse`) foran skilleveggen med minst `22 mm` radial og `29 mm` lateral klaring til bakdekket (`HUB_X = 0,75`, `TYRE_R = 0,445`), smalnet setene lett (`0,45 m`, `cc.y = -0,66`, `bc.y = -0,98`) og flyttet setevippeknotten til `(|x| = 0,635, y = -0,82, z = 0,86)` (`16,6 cm` over hjulhuset) så verken sete, knott eller dekk krysser hverandre eller døråpningen.
- Trimmet kanaltrinnet innenfor `SIDE_X` (`<= 0,811 m`, `z = 0,812` klart over dørrøret på `0,808`) og `y = -0,74 .. +0,02` (`19` ribber) helt klart av den stigende bakre dørkurven, og skjøvet hovedlyktene frem til `NOSE_Y + 0,028` (`HeadLens` bakkant `NOSE_Y + 0,011`) så ingen kremfarget frontplate krysser reflektoren.
- Gjenopprettet kompakte oransje blinklys på de ytre fronthjørnene (`NOSE_Y`), strøket frontvalansen helt ut til hjørnene, doblet lengdeoppløsningen på panserribbene, dempet lakkprikker (`chips = 0,22`), mørknet pedalbakplatene (`DashBlack`) og lagt viskerbladene tett mot frontruta (`y_local = 0,0045`).
- Ryddet hekk og reservehjulsfeste: `TAIL_Y = -1,805` og `SPARE = (0,245, -1,965, 1,205)` (`SPARE_PIVOT` uendret), slik at reservehjulet gir `5,7 cm` bakluke over bakfangeren (`z = 0,64`), går klart av høyre baklykt (`0,698 < 0,707`) og bakre bøyle (`ry = -1,770`), og yttersiden (`-2,1055`) holder seg innenfor `HalfLength = 2,12` og `R15Reach = 2,17`. Alle `jeep2_*`-skript er gjennomgått for null ekte varemerker. Ikke kjørt i Blender/Unreal her; må rendres, bakes og gjennomgås visuelt i motorvindu.

Native import (root, i et motorvindu): `S47_JEEP2_MANIFEST`, `S47_JEEP2_REPORT` og `S47_JEEP2_APPLY=1`, deretter `UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=Tools/tripofleet/import_jeep2.py -EnablePlugins=GeometryScripting -unattended -nullrhi -nosplash`. Delene havner bare i `/Game/Licensed/TripoFleet/jeep2` (`Content/Licensed/` er ignorert i `unreal/.gitignore`). Importen nekter så lenge `~/scratch-bm/mergegate/DELIVERING` finnes eller en annen UnrealEditor/RunUAT kjører.

Spillet (`S47TripoFleet.cpp`, `InstallJeep2`) binder den nye bilen bare når alle 34 delene finnes; ellers, og med `-S47OldJeep`, står den forrige Jeepen urørt. Førerøye, ratthub og -akse, måleplan, kompass, bobblehead og speilankere er de samme. Nytt: viserpunkter, lamper og nøkler på det nye dashbordet, 0–100 på speedometeret, treffbokser for radio, CB og tenningsnøkkel, symmetriske nav og 2,2 m akselavstand (framakselen 0,41 m lenger bak). Ankerne står i leveransens `anchors.json` (r8, 18. november: frontlykter i 0,955 m, baklykter i 1,065 m, reservehjul i 1,13 m, visker-pivoter (y 1,449, z −0,368), veltebøyle-topp 2,12 m). Med Jeep 2 er CB-en den modellerte under radioen (ingen Cobra-sett i tillegg), og tenningsklikket treffer den modellerte nøkkelen.
