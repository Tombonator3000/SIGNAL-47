# Oppstartsbåndet (BUMPER-20261117)

**Status:** Gjeldende. **Gjelder:** filmen som spilles mens SIGNAL / 47 laster. **Sist kontrollert:** 17. november 2026.

En slitt VHS-kassett fra «Tom's Happy Happy Funtimes Emporium» (Toms spillfirma): PLAY, advarsel, 1980-tallslogo, sporingsfeil, nasjonalsangen fra en stasjons sign-off bryter inn, snø. Spillet spiller den fra første kartlasting (`S47Bumper`), og menyen kommer rett etter.

## Bygge

```
cd Tools/bumper
uv venv .venv && uv pip install --python .venv/bin/python numpy pillow scipy
blender -b --factory-startup -P logo_scene.py -- frames/fg fg
blender -b --factory-startup -P logo_scene.py -- frames/bg bg
.venv/bin/python build_bumper.py --install
```

- `logo_scene.py` bygger logoen i Blender (EEVEE) og rendrer to lag: bokstavene (`fg`) og gulv, horisont og lasere (`bg`). Med bildenumre etter laget rendres bare de stillbildene.
- `build_bumper.py` legger lagene sammen (stjerner, lysspor, glød), tegner kortene og flagget, sliter alt som et bånd, lager lyden og skriver `out/bumper.s47tv`, `out/bumper.wav` og `out/preview.mp4`. `--install` kopierer pakke og lyd til `unreal/Signal47/Content/WebData/tv` og `Content/Audio/Raw/tv`. `--stills` gir et ark med stillbilder uten å bygge alt.
- Pakken og lyden ligger ikke i Git (mappene er ignorert og følger med pakkingen som løse filer). Uten dem starter spillet uten bånd.
- **Ikke kjør Blender mens en levering pågår:** leveringsvakten regner Blender som en tung jobb og stopper pakkingen.

## Kilder og rettigheter

- Logo, kort, flagg og lyd er laget her. Ingen tekster, segl eller bilder er hentet fra andre verk.
- Nasjonalsangen er opptaket som allerede brukes ved TV-stasjonens sign-off i spillet: U.S. Navy Band, fritt å bruke (`Tools/anthem/fetch.sh`). Uten filen blir den delen bare sus.
- Skrifter i `fonts/`: Racing Sans One, Russo One, Michroma, Mr Dafoe og Anton (SIL OFL 1.1, lisensene ligger ved). VT323 hentes fra `Content/Fonts`, Liberation Sans fra systemet.

## Filformat

`bumper.s47tv`: `S47TV001`, så fire u32 (bilder per sekund, bredde, høyde, antall bilder), en tabell med antall + 1 posisjoner, og JPEG-bildene. Samme format som TV-programmet i spillet, men 640 × 480 og 30 bilder per sekund. `bumper.wav`: PCM16 stereo, 32 kHz, like lang som bildene.
