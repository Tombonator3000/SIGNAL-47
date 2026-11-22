# Kultsendingen (UNARIUS-STORY-20261109)

**Status:** Gjeldende. **Gjelder:** TV-programmet som alle apparater i spillet viser i sendetiden. **Sist kontrollert:** 22. november 2026.

En oppdiktet «kultsending» på 90 sekunder, laget av Codex' fire stillbilder (oppdiktede personer, ingen tekst). Den erstatter den tredjepartsklippen (Unarius) som ikke har klarerte rettigheter. Plazaens egen film er uendret.

## Bygge

```
/home/tom/scratch-bm/bumper/.venv/bin/python Tools/culttv/build_culttv.py \
  --art /home/tom/scratch-bm/codex-art-20261122/ready \
  --out /home/tom/scratch-bm/culttv-out \
  --preview-wav /home/tom/scratch-bm/sound-to-tom-20261122/culttv_organ_preview.wav
```

Trenger numpy, scipy, Pillow og ffmpeg (Python-miljøet over ligger utenfor repoet; bruk et annet venv med disse pakkene om det mangler; forhåndsvisningen `preview.mp4`; `--no-video` hopper over den). Bildene er `T_CultBroadcast_1..4.png` (1024x768). Skriptet gir `cult.s47tv` (640x480, 12 bilder i sekundet, 1080 bilder, ca. 90 s, sløyfen har ingen skjøt) og, med `--preview-wav`, en orgeldrone med båndsus til Tom.

## Installere pakken

Kopier den inn (WebData er ignorert av Git og følger med som løs fil):

```
cp /home/tom/scratch-bm/culttv-out/cult.s47tv  unreal/Signal47/Content/WebData/tv/cult.s47tv
```

Uten pakken faller apparatene tilbake til testbildet som før. Pakken skal ikke i Git.

## Lyd

Ingen lydfil legges i spillet før Tom har godkjent forhåndsvisningen (`culttv_organ_preview.wav`). Til da spiller programmet stille (eller med apparatets egen støy og brum). En godkjent lyd blir `Content/Audio/Raw/tv/cult.wav`, mono PCM16 24 kHz, like lang som pakken (Scripts/prepare-tv.py viser hvordan); spillet bruker den bare når lengden stemmer.

## Spillet

Cvar `s47.tv.Programme`: `cult` (standard) eller `unarius` (den gamle lokale klippen, der `WebData/tv/unarius.s47tv` finnes). Alle apparater som før viste «unarius» viser nå det cvaren sier. En manglende pakke gir testbildet, ikke den andre pakken.
