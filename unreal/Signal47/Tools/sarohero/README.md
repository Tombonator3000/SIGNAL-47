# SARO-heltebilde: verktøy

`make_wet_asphalt.sh` bygger `/Game/Licensed/Fab20261116/Asphalt/M_SaroHero_AsphaltWet` (våt kopi av FAB-asfalten; originalen røres ikke). Kjør den gjennom `q.py` i den kopien spillet pakkes fra (hovedkopien):

    python3 ~/.claude/skills/signal47-nattskift/scripts/q.py bash unreal/Signal47/Tools/sarohero/make_wet_asphalt.sh

`Content/Licensed` er utenfor Git. Mangler materialet i pakken, logger spillet én advarsel («... missing, the lanes stay as they were and standing water is drawn as meshes») og tegner vannpytter som flater med harde kanter. 0.9.222 ble pakket uten det, fordi materialet bare lå i arbeidskopien `wt-bfix`; det er kopiert til hovedkopien 26. nov kl. 16:40.

Oppskriften for neste område står i `~/scratch-bm/saro-hero-20261126/RECIPE.md`.
