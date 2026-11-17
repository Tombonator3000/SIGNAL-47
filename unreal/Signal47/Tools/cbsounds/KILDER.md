# Kilder: CB-ens og walkiens mumling

**Status:** Gjeldende. **Gjelder:** `clips/*.ogg`, lest av spillet fra `Content/Audio/Raw/cb/` (CB-SOUND-20261115: `S47CB::Clip`, `S47CB::Over`, `FS47CB::Ambient`, walkiens squelch i `S47FieldRadio.cpp`). **Sist kontrollert:** 15. november 2026.

Tom 15. november 2026: «CB-lyd ja, vi prøver.» Målet er ekte, lav radiomumling i stedet for hvit støy.

## Opptaket

- Tittel: «East Coast CB, Ch. 9 (in Spanish), Ch. 6. (high power). Squelch used. T. 2023-09-19 T 17-50-12 Z 27065.0kHz»
- Opphav: J. "Breaker Breaker" Christie, tatt opp fra NA5B WebSDR (Washington D.C.) 19.09.2023. Spansktalende sjåfører og en dispatcher på kanal 9, sørstatsprat på kanal 6.
- Side: <https://archive.org/details/east-coast-cb-ch.-9-in-spanish-ch..-6.-high-power.-2023-09-19-t-17-50-12-z-27065.0k-hz>
- Lisens: **Public Domain Mark 1.0**, satt av opplasteren i metadata (`licenseurl` <https://creativecommons.org/publicdomain/mark/1.0/>). Det er opplasterens erklæring, ikke CC0 fra hver stemme på kanalen. Ingen kreditering kreves; opphavet føres her og i `Docs/Research/FREE_ASSET_CATALOG.md`.
- Fil: FLAC-utgaven (mono, 8 kHz, 1100,8 s), sha1 `c337e814af084f486e5aa772f825808a4015f685` som oppgitt av archive.org. Lastet ned uten innlogging 15.11.2026 til `~/Assets/signal47-free/cb-archive-20261115/` (utenfor Git) med `SOURCE.txt`. Den leses bare av ffmpeg.

## Klippene

`prepare.py` klipper etter `sources.json`, gjør klippene mono i 44,1 kHz, legger på båndpass 300 Hz til 3 kHz og jevner hvert klipp til radens lydstyrke (integrert LUFS) med topp under -3 dBFS, og 20 til 40 ms inn- og uttoning. Målt etter klipping:

| Klipp | Slag | Utsnitt (s) | Lengde | Nivå |
|---|---|---|---|---|
| cbmumble0 til cbmumble6 | mumling, sterkt signal (kanal 9/6) | 482,5-486,9; 494,6-499,0; 536,0-541,2; 623,0-627,0; 760,0-765,0; 857,5-862,0; 907,0-911,5 | 4,0 til 5,2 s | ca. -28 LUFS |
| cbmumble7, cbmumble8 | mumling, svak stemme under støy | 31,0-35,0; 105,0-110,0 | 4,0 og 5,0 s | ca. -29 LUFS |
| cbtail0 til cbtail3 | squelch-hale: bærebølgen med støy til squelchen lukker | 488,0-488,8; 522,4-523,2; 738,0-738,8; 1065,15-1065,95 | 0,8 s | ca. -32 LUFS |
| cbbed0 til cbbed2 | åpen kanal uten tale | 977,0-984,0; 638,0-642,8; 112,5-117,0 | 7,0; 4,8; 4,5 s | ca. -34 LUFS |

Utsnittene er funnet ved måling i 50 ms vinduer (RMS, spektral flathet og tyngdepunkt; tale gir lavere flathet og tyngdepunkt enn ren kanalstøy, og squelchen lukker der nivået faller under -45 dB), ikke ved lytting. Ingen roger-pip ble skilt ut sikkert ved måling, så pipet er fortsatt spillets eget (walkien) og ingen på CB-en. Stemmene er moderne (2023). Tom må høre om klippene passer, og om noen har tydelige engelske ord; da byttes utsnittet i `sources.json`.

## Bruk

Fra `unreal/Signal47`:

```sh
python3 -I Tools/cbsounds/prepare.py --check     # alle klippene er her
python3 -I Tools/cbsounds/prepare.py --stage     # Content/Audio/Raw/cb/*.wav for spillet (ingen motorjobb)
python3 -I Tools/cbsounds/prepare.py --originals ~/Assets/signal47-free/cb-archive-20261115   # klipp på nytt
```

`Scripts/import-audio.sh` kjører `--stage` etter nattlydene, og `Scripts/audio-raw.py` lar `Raw/cb` stå. Pakking tar med `Audio/Raw` (`DirectoriesToAlwaysStageAsUFS`). Uten filene lager spillet CB-linjene som før med den statiske stemmen, men på en tredjedel av nivået, og uten sus mellom og etter linjene.
