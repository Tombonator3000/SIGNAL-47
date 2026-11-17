# Visuell stilguide: Autentisk 1980-talls Sci-Fi & Filmlook (Unreal Engine)

Dette dokumentet oppsummerer fargepaletter, produksjonsdesign, kameraoptikk og konkrete Unreal Engine-innstillinger for å skape en autentisk 1980-talls filmlook uten moderne «synthwave»-klisjeer.

---

## 1. Nøkkelelementer i autentisk 1980-talls filmfarge og design

* **Fargekontraster:** Klassisk 1980-talls estetikk bruker ofte en sterk kontrast mellom kjølige blåtoner og varme oransje/røde toner (en tidlig versjon av *teal-and-orange*-looken), kombinert med mettede, jordnære og industrielle farger.
* **Lyskilder:** Kalde lysstoffrør, natriumdamp-gatelys, varme glødelamper, sterke bakgrunnslys og tåke/dis i luften.
* **Filmkorn og tekstur:** Ekte 80-tallsfilmer ble skutt på 35mm-film (som Kodak 5294), noe som gir naturlig filmkorn, myke høylys, løftede/utvaskede svarte toner og en svak rød-oransje glød (*halation*) rundt sterkt lys.
* **Anamorfiske linser:** Bruk av anamorfiske linser ga karakteristiske horisontale linseflaringer (*lens flares*), oval bokeh og et bredt 2.39:1-aspektforhold.
* **Verktøy for fargegradering og design:** DaVinci Resolve (med *Filmbox*, *Genesis* eller *PowerGrades*), Canva, Fotor, OpenArt AI og Sketchto.

---

## 2. Generelle 1980-talls fargepaletter (HEX / RGB)

### A. Industriell Sci-Fi & Gritty Thriller (*Aliens*, *The Thing*, *Robocop*)
Bruker kalde ståltoner, sykehusgrønt og skarpt varsellys i stedet for neon.

| Fargerolle | Navn | HEX | RGB | Bruksområde i spillet |
| :--- | :--- | :--- | :--- | :--- |
| **Skygger / Base** | Dyp Skiferblå | `#141E26` | `20, 30, 38` | Hovedbakgrunn, dype skygger (aldri helt `#000000`) |
| **Kald Lyskilde** | Lysstoffrør-cyan | `#4A7C82` | `74, 124, 130` | Lys fra CRT-skjermer, korridorer, nattlys |
| **Nøytral / Miljø** | Betonggrå | `#7D8482` | `125, 132, 130` | Vegger, metall, uniformer, tåke |
| **Varm Aksent** | Natrium-oransje | `#D96B27` | `217, 107, 39` | Gatelys, varsellamper, eksplosjoner, hudtoner |
| **Høylys** | Varm Wolfram | `#F2C879` | `242, 200, 121` | Lommelykter, gnister, glødelamper |

### B. Forstad & Eventyr (*E.T.*, *The Goonies*, *Stand By Me*)
En varm, organisk Kodak-filmprofil med mye brunt, oker og dype skogstoner, brutt opp av primærfarger.

| Fargerolle | Navn | HEX | RGB | Bruksområde i spillet |
| :--- | :--- | :--- | :--- | :--- |
| **Skygger / Jord** | Mørk Valnøtt | `#2B2118` | `43, 33, 24` | Treverk, skogbunn, innendørs skygger |
| **Miljø / Natur** | Olivenmose | `#4F5D3F` | `79, 93, 63` | Vegetasjon, jakker, kamuflasje |
| **Varm Base** | Høst-oker | `#C88A36` | `200, 138, 54` | Løv, lamper i stuer, solnedgang |
| **Aksent 1** | Vintage Rød | `#B8332A` | `184, 51, 42` | Hettegensere, biler, murstein |
| **Aksent 2** | Denimblå | `#3B5978` | `59, 89, 120` | Himmelen i skumringen, jeans, skygger utendørs |

### C. Solbleket 80-talls Action & Krim (*To Live and Die in L.A.*)
Hardt, overeksponert dagslys med pastell-aktige, solblekede overflater og skarpe kontraster.

| Fargerolle | Navn | HEX | RGB | Bruksområde i spillet |
| :--- | :--- | :--- | :--- | :--- |
| **Skygger** | Varm Asfalt | `#262322` | `38, 35, 34` | Veier, bildekk, harde slagskygger |
| **Bakgrunn** | Solbleket Sand | `#E3D5B8` | `227, 213, 184` | Betongvegger, strender, støv i luften |
| **Miljø / Vann** | Støvete Turkis | `#4E8C8A` | `78, 140, 138` | Bassenger, hav, falmede skilt |
| **Aksent 1** | Terrakotta / Rust | `#C45335` | `196, 83, 53` | Murstein, solbrent hud, biler |
| **Aksent 2** | Sennepsgul | `#D9A738` | `217, 167, 56` | Taxier, veimerking, sollys |

### Generelle prinsipper for spillmotorer (Post-Processing)
* **Løft svartnivået (Lifted Blacks):** Sett mørkeste skyggefarge til mørk blågrå (`#10151A`) eller mørk brun (`#1A1412`) i stedet for `#000000`.
* **Halation:** En tynn, rød-oransje glød rundt svært lyse objekter.
* **Kromatiske avvik og korn:** Subtilt, organisk filmkorn og svak *chromatic aberration* kun helt ytterst i skjermkantene.

---

## 3. Skreddersydd stil: 1980-talls Sci-Fi-mysterium i New Mexico

Visuelle referanser: *Close Encounters of the Third Kind* (1977), *E.T.* (1982), *The Arrival* (1996) samt fotografiene til William Eggleston og Stephen Shore.

### Fargepalett: «High Desert Anomaly»

| Fargerolle | Navn | HEX | RGB | Bruksområde i spillet |
| :--- | :--- | :--- | :--- | :--- |
| **Nattehimmel / Skygger** | Dyp Ørkennatt | `#131B24` | `19, 27, 36` | Nattehimmel, skygger i garasjer og skogholt |
| **Teknologi / Array** | Radar-hvit | `#E6E2D6` | `230, 226, 214` | Parabolantenner, forskningsbiler, labfrakker |
| **Ørken / Forstad** | Adobe & Støv | `#C99E76` | `201, 158, 118` | Grusveier, husvegger, tørt gress, mesa-klipper |
| **Interiør / 80-tall** | Valnøtt & Rust | `#6E3B28` | `110, 59, 40` | Trepanel i stuer, stasjonsvogner, murstein |
| **Alien / Mysterium** | Kvikksølv-cyan | `#74B8B0` | `116, 184, 176` | Uforklarlig lys, CRT-oscilloskoper, tåkedis |
| **Kontrast / Fare** | Natrium-gatelys | `#E07A2B` | `224, 122, 43` | Gatelykter i forstaden, baklys, solnedgang |

### Lyssetting og atmosfære (The Spielberg/Zsigmond-metoden)
* **Hardt, lavt sollys (Dagtid):** Lav solvinkel med varme, nesten overeksponerte høylys (`#FFF4D8`), skarpe skygger og gyllen støvdis i horisonten.
* **Kald natt + varme vinduer:** Mørkeblå nattomgivelser (`#131B24`) kombinert med varmt oransje lys (`#E07A2B`) fra vinduer i forstaden.
* **«God Rays» og volumetrisk lys:** Bruk blendende, kaldt hvitt eller svakt cyanfarget lys (`#D6F5F0`) gjennom trær, persienner og gjerder ved utenomjordiske hendelser – unngå rosa/lilla laserlys.

### Miljødesign og materialer (Props & Teksturer)
* **Forstaden:** Lave, flate eneboliger i adobe-stil, grusinnkjørsler, kjettinggjerder, postkasser i metall og trepaneler (*wood paneling*) innendørs.
* **Teknologien (The Array):** Enorme, hvite parabolantenner mot himmelen. Kontrollrom innredet med beige plast, børstet aluminium, magnetbånd-spoler og grønne/ravfargede CRT-skjermer.
* **Analogt grensesnitt (UI):** Fysiske 80-tallsverktøy som kassettspillere, walkie-talkier med teleskopantenne, polaroidkameraer og analoge frekvensmålere med fysisk nål.

### Kameraføring og optikk
* **Anamorfisk 2.39:1-format:** Gir klassisk kinofølelse og fremhever både de enorme radioteleskopene og det flate ørkenlandskapet.
* **Subtil halation og filmkorn:** Rød-oransje glød rundt billykter/gatelys om natten og organisk 35mm-korn (Kodak 5294).

---

## 4. Konkret oppsett i Unreal Engine (UE5)

Legg inn følgende verdier i et `PostProcessVolume` med `Infinite Extent (Unbound)` satt til **True**.

### 1. Color Grading (Kodak 5294 Film-emulering)
* **Temperature:**
  * *Dagtid i ørkenen:* `Temp = 6800`, `Tint = 0.05`
  * *Natt i forstaden:* `Temp = 5400`
* **Global -> Saturation:** `0.88`
* **Shadows:**
  * **Gamma:** `1.04` (løfter de mørkeste partiene så de ikke blir helt svarte)
  * **Gain:** `R: 0.96, G: 0.99, B: 1.05` (kaldt blågrønt stikk i skyggene)
* **Midtones:**
  * **Gain:** `R: 1.02, G: 1.00, B: 0.97` (varm glød på hudtoner, trepanel og adobe)
* **Highlights:**
  * **Gain:** `R: 1.03, G: 1.01, B: 0.94` (kremhvite/gylne høylys)
* **Film (Tone Curve):**
  * **Slope:** `0.82` (mykere overgang mellom lys og skygge)
  * **Toe:** `0.62` (øker filmkontrasten i mørke toner uten å miste detaljer)
  * **Shoulder:** `0.35` (lar sterkt lys rulle mykt av i hvitt)

### 2. Lens & Kamera (Anamorfisk 80-tallsoptikk)
* **Bloom:**
  * **Method:** `Convolution` (med en myk, rund *kernel*-tekstur)
  * **Intensity:** `0.45`
* **Chromatic Aberration:**
  * **Intensity:** `0.35`
  * **Start Offset:** `0.65` (begrenser fargeblødning til ytterkantene av bildet)
* **Image Effects -> Vignette Intensity:** `0.45`
* **Film Grain:**
  * **Film Grain Intensity:** `0.25`
* **CineCameraActor:**
  * **Filmback:** `2.39:1 Anamorphic` (eller `Super 35mm` med `2.39` aspect ratio)
  * **Lens Settings -> Squeeze Factor:** `2.0` (gir oval bokeh i bakgrunnen)

### 3. Lyssetting og tåke (New Mexico-atmosfære)
* **Exponential Height Fog:**
  * **Fog Inscattering Color:** `#C99E76` (varm støvfarge) på dagtid, `#131B24` (dyp blågrå) om natten.
  * **Volumetric Fog:** Slå på (`View Distance: 6000`). Kombiner med et sterkt, kaldt hvitt eller svakt cyanfarget `SpotLight` (`#D6F5F0`) for tydelige lysstråler rundt trær og parabolantenner.
* **Lumen & Eksponering:**
  * Lås eksponeringen under **Exposure** (`Min EV100` = `Max EV100`, f.eks. `1.0` på dagtid og `-2.5` om natten) for å unngå automatisk lysjustering i mørke rom.
