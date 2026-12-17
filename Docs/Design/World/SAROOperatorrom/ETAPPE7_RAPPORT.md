# Etappe 7 — Leveranserapport (SARO Operatørrom + Caliche-piloten)

- **Tidspunkt:** 17. desember 2026 kl. 02:12 CET (fryspunkt nådd før kl. 08:30, klar til gjennomgang kl. 10:00)
- **Git-gren og commit:** `codex/caliche-originalbutikk` @ `63684b436` (lokalt committet, ikke pushet)
- **Pakket testkandidat:** `/home/tom/scratch-bm/Signal47-day-20261106/e7-ue59-candidate/Linux/Signal47.sh`
- **Skrivebordsnarvei:** `/home/tom/Desktop/signal47-ue59-test.desktop` (`-UserDir=/home/tom/.local/share/signal47/ue59-etappeb-test/`)
- **Avgrensning:** Kun **SARO Operatørrom** (første delprøve + 7A/7C/7D/7E/7F-forberedelse) og **Caliche-piloten** (`Caliche Motor Service` + ~300 m innkjøring i Freeform `Caliche_E`). Ingen bred utrulling utført; `/home/tom/Games/Signal47/Linux` er urørt.

---

## 1. Hovedendringer i Etappe 7

### A. SARO Operatørrom
- **Første delprøve (`T_SaroE7_ShiftLog_*`, `M_SaroE7_ShiftLog`, `SM_SaroE7_OperatorDeskKit`):** Mørkere og varmere 1986-palett på skiftloggen (`unreal/ArtSource/SaroV2/make_e7_pbr_maps.py`, reimportert med `import_saro_e7.py`), skjært bort overlappende eldre skriveblokk/blyant (`g219`) i `S47SaroV2.cpp`, dempet og balansert skrivebordslampen (`2.6 lm`, varm tungsten `1.0/0.72/0.38`) og `SM_Lived_ControlDressing` uten oversized beige tape-rull (`control_dressing.py`, reimportert uten sletting).
- **Lysstudier og rombalanse (`7C` / `7E`):**
  - Fjernet flytende oransje kulebillboards over antennefeltet utenfor vinduene (`S47ExteriorLighting.cpp`, `ext.glow.points[0..10]` nullet på `Caliche_E`).
  - La til nærkamerauttoning via `MaterialExpressionPixelDepth` i `M_S47_FxDust` (`s47fx_lib.py`) og dempet støvpartikler i `S47SaroV2.cpp` slik at nære støvflekker ikke blokkerer kameraet.
  - Justerte `LivedRackGlow` (`12 lm`, `320 cm`) ved `RX-3`, flyttet `LivedCorridorCrack` til dørgapet ved gulvet (`Y=0.14 m`, `5.5 lm`, `200 cm`) i `S47Lived.cpp`, strammet inn `DspMat` (`0.75 lm`) i `S47ScreenLighting.cpp` og dempet grønn GI-overslag fra `prop:cbBase` under normal kjøring (`0.18x` utenom `-S47IndicatorTest=`) i `S47IndicatorLighting.cpp`.
  - Implementerte `S47SaroV2::SetDeskLampShotOverride` og la inn `e7-l13-lamp-off` (kun tak/skjermer/rack) og `e7-l14-blackout` (totalt strømbrudd med månelys/array-silhuett) i `S47ProductionViews.cpp`.

### B. Caliche-piloten (`Caliche_E` Freeform)
- Koblet `e7-caliche-*`-kamerapunktene (`shop`, `pumps`, `canopy`, `approach`, `desert`) gjennom `S47CountyMap::FindLayerTransform(..., Fuel)` med `Area="saro"` slik at Caliche-piloten kontrolleres direkte i `Caliche_E` Freeform uten opprinnelsesbytte.
- Aktiverte `FS47StationInsects` (baldakin-møll under lysrørene) og `FS47CalicheFx` (`NS_S47_ShopDust`, `NS_S47_CoolerMist`, `NS_S47_DesertDrift`) også for `Caliche_E` Freeform (`S47CountyMap::IsCountyE && Area == "saro"`).
- La til runtime varm `CalicheBillboardWash` (`190 lm` `URectLightComponent` relativt `gasStation` under de fire svanehalslampene i `S47CalicheFx.cpp`) slik at takskiltet `CALICHE MOTOR SERVICE` leser tydelig om natten.

---

## 2. Streng verifikasjonstabell (`PASS / FAIL / UNVERIFIED`)

| Kontroll | Status | Bevis / måling |
|---|---|---|
| `syntaxcheck.sh` (endrede filer) | **PASS** (avvik i urørte filer) | Alle 8 endrede `.cpp`-filer (`S47CalicheFx`, `S47ExteriorLighting`, `S47IndicatorLighting`, `S47Lived`, `S47ProductionViews`, `S47SaroV2`, `S47ScreenLighting`, `S47StationInsects`) ga `ok`. Hele repoet returnerte `rc=1` pga. forhåndseksisterende `-Wswitch-enum` i urørte `S47LastBroadcastAudio.cpp` og `SS47LastBroadcast.cpp`. |
| Editor-kompilering (`Signal47Editor`) | **PASS** | `Build.sh Signal47Editor Linux Development` fullført (`ExitCode=0`). |
| Pakking (`package-linux.sh`) | **PASS** | `BuildCookRun` fullført på `366.61 s` (`ExitCode=0`), `0` `Failed to compile Material`, `0` `Default Material will be used in game`, `noyt` ren, IoStore-pakke generert. |
| Pakket `-S47SmokeTest -S47SelfTest` | **PASS** | `SMOKE_RC=0`, `S47: self test OK (11395 checks)`, `S47: smoke test OK, RHI Vulkan, frame 222, viewport 1280x692, parts 3988`, `0` `Default Material`. |
| Automatisk lydkontroll (`7F` i `-S47SelfTest`) | **PASS** | `LogS47Audio`: `48000 Hz, 195 recordings`, `8 recipes`; `US47Audio::SelfTest`, `FS47FreeformAudioDesk::SelfTest` og `S47IndoorAudio::SelfTest` besto (`interior 1.00, outdoor 0.000` i SARO-rommet). |
| Night Shift regresjon (`caliche-shift-test.py --game ... rooms`) | **PASS** | `pass: true`, `94.23 s`, `exit 0` (`S47 Midnight PASS: walked from till through workshop, parts room...`, kvittering `369 cents`). |
| Pakket bildeopptak (`etappe7`, 45 PNG: Natt/Dag/Skumring) | **PASS** | 3 × `PARTIAL PASS, 15 PNGs` (`Light=2, 0, 1`), `45` PNG-er i `packaged_final/`, `0` `Default Material`, `station insects on (lit, near)` og `caliche fx built (dust 1, cooler 1, ice 1, drift 1)` bekreftet i logg. |
| Ytelse / VRAM (`7H`, `1280x720` Vulkan i pakket bygg) | **PASS** | Etter innledende streaming (`0 s / 5 s / 8 s` med oppstartshakk): `51–61` bilder/s (`18.068–21.801 ms` maks per sekund). Vulkan `HEAP 00`: `4188.81–4195.25 MB` brukt (`40.91–40.97 %` av `10240 MB`, topp `5252.17 MB`). |
| Beskyttede `.umap`-kart (`Original.sha256`) | **PASS** (kart) | Alle 6 `.umap`-filene (`CalicheCounty_Main`, `CalicheWorld_Art`, `Caliche_Outposts`, `Caliche_TerrainRoads`, `Caliche_Town`, `SARO_Observatory`) er `OK`. (`Signal47.uproject` skiller seg som forventet etter UE 5.9-migrering.) |
| Diskplass, spillinstallasjon & dvale-sperre | **PASS** | `164 GB` ledig på `/home` (`>= 100 GB`), `/home/tom/Games/Signal47/Linux` urørt (4. nov), `systemd-inhibit` (`signal47`, PID `2003550`) aktiv. |
| Subjektiv hodetelefon-lydprøve (`7F`) | **UNVERIFIED** | Kun automatiske lydselvtester er kjørt med `-nosound`; fysisk ørelytting avventer Tom kl. 10:00. |
| Bred utrulling utover SARO Operatørrom & Caliche-piloten | **UNVERIFIED** | Holdt tilbake etter instruks (venter på Toms godkjenning av bilder kl. 10:00). |

---

## 3. Før / etter og bildebevis (`packaged_final/`)

- **Referansefasit (SARO Kontrollrom):** `Docs/Design/World/WorldAndSaroOverhaul/Referanser/ref_1986_saro_controlroom.png`
- **Tidligere pakket delprøve (før polering):** `Docs/Design/World/SAROOperatorrom/Serie01/UE59/packaged/` (`night-e7-d09-log-lamp.png`, `night-interior-control-console.png`, `night-e7-d06-cable-rear.png`)
- **Endelige pakkede bilder (45 stk., `packaged_final/`):** `Docs/Design/World/SAROOperatorrom/Serie01/UE59/packaged_final/`
  - SARO Natt & Dag: `night-e7-a03-console-angle.png`, `day-e7-a03-console-angle.png`, `night-e7-a04-window-back.png`, `night-e7-d09-log-lamp.png`, `night-interior-control-rack.png`
  - Lysstudie (`7C`): `night-e7-l13-lamp-off.png`, `night-e7-l14-blackout.png`
  - Caliche-piloten: `night-e7-caliche-shop.png`, `night-e7-caliche-pumps.png`, `night-e7-caliche-canopy.png`, `night-e7-caliche-approach.png`, `dusk-e7-caliche-approach.png`
- **Kjent mindre gjenstående visuelt avvik:** Kameraet `e7-d06-cable-rear` (`packaged_final/night-e7-d06-cable-rear.png`) ser mot baksiden av `crtCenter`, men vinduskarmen nederst dekker fortsatt deler av kabelgjennomføringen; skiftloggen og pultflaten er verifisert i `night-e7-d09-log-lamp.png`.

---

## 4. Prøv dette først kl. 10:00

1. Start testkandidaten via **`SIGNAL / 47 (UE 5.9 Test)`** på skrivebordet (egen testprofil, rører ikke `~/Games/Signal47/Linux`).
2. **SARO Operatørrom:** Gå bort til midtkonsollen (`e7-d09`) og se skiftlogg/utskrift i skrivebordslampen, snu deg mot bakveggen (`RADIO DECK`, varm dørsprekke under `CORRIDOR`, `RX-3`-racket), og sjekk lyden i rommet (stille inne vs. ute, `7F`).
3. **Caliche-piloten:** Kjør bort til Caliche Motor Service i skumring eller natt og sjekk det opplyste `CALICHE MOTOR SERVICE`-takskiltet, butikkvinduet, pumpeøya med møll under lysrørene, og avgjør om stilen er godkjent for videre utrulling i Etappe 7.
