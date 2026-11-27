# Kilder: skumringskulas summing og flaggermusene

**Status:** Gjeldende. **Gjelder:** `clips/*.ogg`, lest av spillet fra `Content/Audio/Raw/night/` (ORB-HUM-20261127: `orbhum0`; BAT-SOUNDS-20261127: `batwing0..3`, `batsqueak0..3`). **Sist kontrollert:** 27. november 2026.

Alle tre opptakene er merket **CC0 1.0** på sin egen Freesound-side, kontrollert 27. november 2026. Siden viser bare lisenslenken til `creativecommons.org/publicdomain/zero/1.0`. Det som er klippet, er Freesounds offentlige HQ-forhåndsvisning (`cdn.freesound.org/previews/...-hq.mp3`), lastet ned uten innlogging. Originalene med sha256 ligger i `~/Assets/signal47-free/orbbats-20261127/SOURCE.txt`. `../make-orb-bat-sounds.py` klipper etter `sources.json`, gjør klippene mono i 44,1 kHz med høypass og jevner den sterke delen til -18 dBFS RMS med topp under -1 dBFS. Summingen er løkket med 2 s overtoning. Opphav og vurdering: `Docs/Research/Assets/FREE_SFX_20261117.md` (tillegget 27. november).

| Klipp | Freesound | Opphavsperson | Tittel | Utsnitt |
|---|---|---|---|---|
| orbhum0 | [534846](https://freesound.org/people/deerlord/sounds/534846/) | deerlord | PulsingGlow.wav | 45 til 87 s, løkke |
| batwing0 til batwing3 | [437935](https://freesound.org/people/craigsmith/sounds/437935/) | craigsmith | G12-03-Bats flying.wav | 4,6, 15,6, 21,1 og 40,5 s, 1,6 s hver |
| batsqueak0 til batsqueak3 | [455593](https://freesound.org/people/coelhoigor/sounds/455593/) | coelhoigor | Bat chirp (close-up) | 3,15–4,4, 4,75–5,5, 7,7–8,25 og 0,98–1,36 s |

Lagd på nytt: `python3 -I Scripts/make-orb-bat-sounds.py --originals ~/Assets/signal47-free/orbbats-20261127`, deretter `--stage`.
