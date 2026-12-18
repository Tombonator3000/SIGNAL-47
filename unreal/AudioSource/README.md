# Lydkilder for Unreal

**Status:** Gjeldende. **Gjelder:** Kildelyden `Scripts/import-audio.sh` og `Scripts/audio-raw.py` bygger `Content/Audio` fra. **Sist kontrollert:** 22. november 2026.

Tom fjernet nettutgaven fra repoet 18. november 2026 («rydd bort nettutgaven»). Lyden spillet fortsatt importerer ble flyttet hit med Git-historikk:

- `sfx/`: de frie lydene (fra `web/src/assets/audio/*.mp3|wav`).
- `voice/<bank>/`: stemmebanken som fortsatt importeres, med `catalog.json`: `radiocast` (innringerne og nyhetsleseren på 1420, se proveniensen). Tom bestemte 22. november at Serling-fortelleren og stemmene `stack` og `stanton` skal ut (ingen stemmeklon av en virkelig person): `serling`, `serling-intro` og `ensemble` er fjernet fra repoet og finnes bare i Git-historikken, som `kinski`, `artbell`, `artbell-town` og de pensjonerte klonene bacall, price og lynch. Replikkene deres står som tekst. `Scripts/audio-raw.py --prune-retired` fjerner dem fra en eldre `Content/Audio/Raw` (pakkeskriptet gjør det før hver cook).
- `music/` og `radio/`: musikken og radioprogrammene (fra `web/public`).
- `provenance/`: proveniens og casting for radiocast, og historisk proveniens for de fjernede bankene (ensemble og Serling, introen, Kinski-korpuset; fra `web/production`). Interne stier der (`production/...`) er historiske kildedata.

Kreditering står i [THIRD_PARTY_NOTICES](../THIRD_PARTY_NOTICES.md) (flyttet fra `web/`). Kjøpt lyd ligger fortsatt i den private SIGNAL-47-assets-klonen utenfor Git; `S47_LICENSED_SFX` peker til den (standard `web/src/assets/licensed/sfx`, der den ble klonet).
