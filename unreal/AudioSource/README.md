# Lydkilder for Unreal

**Status:** Gjeldende. **Gjelder:** Kildelyden `Scripts/import-audio.sh` og `Scripts/audio-raw.py` bygger `Content/Audio` fra. **Sist kontrollert:** 18. november 2026.

Tom fjernet nettutgaven fra repoet 18. november 2026 («rydd bort nettutgaven»). Lyden spillet fortsatt importerer ble flyttet hit med Git-historikk:

- `sfx/`: de frie lydene (fra `web/src/assets/audio/*.mp3|wav`).
- `voice/<bank>/`: stemmebankene som fortsatt importeres, med `catalog.json`: `serling`, `serling-intro`, `radiocast` og `ensemble` (bare `stack` og `stanton`; de pensjonerte klonene bacall, price og lynch ble ikke flyttet). `kinski`, `artbell` og `artbell-town` importeres ikke og finnes bare i Git-historikken.
- `music/` og `radio/`: musikken og radioprogrammene (fra `web/public`).
- `provenance/`: proveniens og casting for radiocast, ensemble, introen og Kinski-korpuset (fra `web/production`). Interne stier der (`production/...`) er historiske kildedata.

Kreditering står i [THIRD_PARTY_NOTICES](../THIRD_PARTY_NOTICES.md) (flyttet fra `web/`). Kjøpt lyd ligger fortsatt i den private SIGNAL-47-assets-klonen utenfor Git; `S47_LICENSED_SFX` peker til den (standard `web/src/assets/licensed/sfx`, der den ble klonet).
