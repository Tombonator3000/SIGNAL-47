# Kilder: New Mexico natt- og dagløkker (21. november 2026)

Alle brukte opptak viser **Creative Commons 0** (lenke `creativecommons.org/publicdomain/zero/1.0/`, ingen annen lisens) på sin egen Freesound-side, kontrollert 21. november 2026 (sidens HTML hentet uten innlogging). Brukt materiale er Freesounds offentlige HQ-forhåndsvisning (`cdn.freesound.org/previews/...-hq.mp3`), uten innlogging. Nedlastingene ligger i `src/` med sha256 i `src.sha256`. YouTube-videoene er bare karakterreferanse, ikke lastet ned eller brukt. Ingen nattravn. Lagt inn her 21. november etter Toms beskjed («Bytt»), i stedet for Codex' klipp fra YouTube-videoene (vanlig YouTube-lisens, ikke brukbare i spillet).

| Brukt i | Freesound | Opphav | Tittel | Sted | Utsnitt og behandling |
|---|---|---|---|---|---|
| natt (siriss 1) | [649867](https://freesound.org/people/felix.blume/sounds/649867/) | felix.blume | Cricket singing, slight wind blowing, cars passing far, voices talking ... Arivaca road | Sonoran-ørkenen, Arizona | 56-264 s. Opptaket har fjerne biler (lavbånd) og stemmer (43-54 s); stemmene er klippet bort og alt under 400 Hz fjernet, så bare insektbåndet (en siriss rundt 3,2 kHz) er med. Løkke over 165 s med 8 s likeeffekt-kryssing. |
| natt (siriss 2) | [641589](https://freesound.org/people/felix.blume/sounds/641589/) | felix.blume | Cricket singing recorded with microphone near the floor, a bird and subtle wind, road hum and cars ... a plane far in New Mexico | New Mexico | 0-128 s (fra 129 s kommer vei/fly; kontrollert at 0-128 s ikke har hendelser i 0,6-2,8 kHz og 4,2-9 kHz). Høypass 400 Hz (siriss rundt 3,7 kHz), samme løkkemetode; materialet gjentas en gang med 8 s kryssing for å fylle 165 s. |
| natt (vind) | [651241](https://freesound.org/people/felix.blume/sounds/651241/) | felix.blume | Slight cricket singing with silent breeze recorded at night in the desert at Bagdad California | Mojave-ørkenen, California | Hele (121 s), brukt som lav bris under sirissene. Samme løkkemetode. |
| dag (fugler, bris) | [424486](https://freesound.org/people/SvennSound/sounds/424486/) | SvennSound | Arizona Air.wav | sør for Tucson, Arizona (Zoom H2) | Hele (133 s): sørgedue-rop, spredte småfugl-kvitter, lett bris. Høypass 90 Hz (dempet mikrofonbulder). De første 25 s legges på slutten (6 s kryssing) for 145 s, uten at duetogene gjentas. |
| dag (fugler, NM) | [352597](https://freesound.org/people/drewhalasz/sounds/352597/) | drewhalasz | amb;ext;quietdesert;birdcall-response.wav | Sandia-fjellenes fot ved Albuquerque, New Mexico | De første 139,8 s (forhåndsvisningsfila er avkortet av en dekodefeil ved 139,8 s). Høypass 1,5 kHz (bare de svake fuglekvittene, støygulvet bort), +12 dB, løkke med 6 s kryssing. Svært stille opptak, brukt som lite lag. |

**Prøvd og ikke brukt:** 659886 (felix.blume, Tohono, vindkast og stemmer), 732076 (cyanidecup45, Sonoran: tett morgenkor som gjentar seg selv), 796194 (Patagonia, ikke Sørvest-USA), 697217 (ukjent sted), 165526 (Mexico, for mye vind). Avvist på lisens: 398600 (Marnie.Devereux, CC BY-NC 4.0), 80843 (sunsinger, CC BY 3.0).

## Bygging (scripts/)

Python (numpy/scipy) og ffmpeg. Alt behandlet i 48 kHz. Stemmene er sammensatt, hvert stemme gjort til løkke med likeeffekt-kryssing (cos/sin) av halen over starten, så skjøten er kontinuerlig. Så høypass 60 Hz (4. orden, filtrert sirkulært), og løkka rulles til det stedet der 50 ms-nivåsprang rundt skjøten er minst. Samlet gain til **-30,0 LUFS** integrert (ebur128; ingen eksisterende natt- eller dagseng i `Content/Audio/Raw/night/` å måle mot, så -30 er brukt direkte). 16 bit med TPDF-dither. Ingen coyote er bakt inn.

| Fil | Lengde | Innhold |
|---|---|---|
| nm_night_loop.wav | 165,0 s | to sirisser + lav bris, jevn |
| nm_night_loop_sparse.wav | 165,0 s | samme, men sirissene tynnet med langsomme (periodiske) amplitudekurver, ned til om lag -24 dB; mer bris |
| nm_day_loop.wav | 145,0 s | doveroper, spredte kvitter, lett bris |
| *_x3_check.wav | 3 x | kontroll av skjøten |
| nm_night_preview.wav, nm_day_preview.wav | 2 x løkka, mono 32 kHz | til å sende (21 og 18,6 MB) |
