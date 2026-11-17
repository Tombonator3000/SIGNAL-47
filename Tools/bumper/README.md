# Oppstartsbåndet (BUMPER-20261117)

**Status:** Gjeldende. **Gjelder:** filmen som spilles mens SIGNAL / 47 laster. **Sist kontrollert:** 17. november 2026.

En slitt VHS-kassett fra «Tom's Happy Happy Funtimes Emporium» (Toms spillfirma). Åpningen er PLAY, advarsel og 1980-tallslogo. Logoen holder seg i en sløyfe på fire sekunder til spillet er lastet. Så ryker sporingen, et ansikt vises to ganger i snøen (andre gang dras det langt og sklir ut), og menyen kommer. Spillet spiller båndet fra første kartlasting (`S47Bumper`).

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
- Skrifter i `fonts/`: Racing Sans One, Russo One, Michroma, Mr Dafoe og Anton (SIL OFL 1.1, lisensene ligger ved). VT323 hentes fra `Content/Fonts`, Liberation Sans fra systemet.

## Filformat

`bumper.s47tv`: `S47TV002`, så seks u32 (bilder per sekund, bredde, høyde, antall bilder, sløyfas første bilde, sløyfas lengde), en tabell med antall + 1 posisjoner, og JPEG-bildene: åpning, sløyfe og avslutning etter hverandre. Bygger på formatet til TV-programmet i spillet (`S47TV001`, uten sløyfe, leses også). `bumper.wav`: PCM16 stereo, 32 kHz, lagt opp på samme måte.
