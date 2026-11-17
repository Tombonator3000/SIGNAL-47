# Trailer Park, felles trailerhus

**Status** · Privat Smart Mesh-grunnmodell med 4K-tekstur, kontrollert i Tripo Studio.

**Gjelder** · SIGNAL / 47, de åtte single-wide-plassene i trailerparken ved Caliche.

**Sist kontrollert** · 15. november 2026.

[Single-wide i Tripo Studio](https://studio.tripo3d.ai/workspace/texture/e5043605-043f-4b02-8164-2bd4d4a88492) · [Forhåndsvisning](Tripo-forhandsvisning.jpg)

Én lang, nøytral 1960-tallsbolig slik den står i New Mexico i 1986. Liggende aluminiumsplater, enkel sokkelkledning, lavt metalltak og nøytral grunnfarge. Bruk denne som felles skall. Fargefelt, gardiner, utelys, trinn, markiser, nummerskilt og små uteplasser legges på per plass. Hold plasseringspunkter og kjørelinja i parken. [Eksisterende tomter og mål](../../../../unreal/Signal47/Source/Signal47/Private/S47TownSites.cpp#L190)

## Tilpasning i Blender og Unreal

- Mål for grunnskall 18,30 × 4,30 m, ca. 3,30 m til tak inkludert sokkel. Innpasset bolig skal passe dagens lengder 16,50, 18,30, 19,20 og 20,10 m. Tilpass en rett midtseksjon. Behold ender, dører, vindusmål og sokkelhøyde. Bruk separate materialer for panel, trim, tak og sokkel.
- Bygg husets to gåbare åpninger ut fra ønsket interiør. For 18,30 m-modulen måles lengderetning fra smalenden mot kjøreveien. Første dør på langsiden ved 3,20–4,20 m inn til stue og kjøkken. Andre dør ved 12,20–13,20 m til en kort gang bak kjøkkenet. Fri dørhøyde 2,05 m, fri hovedgang ca. 1,10 m før blokkprøve. Tilpass den bakre dørmodulen med den rette midtseksjonen ved endret huslengde.
- Stue og kjøkken har sammenhengende ferdsel til begge åpninger. Bad og soverom ligger langs gangen med egne dører. Legg gjennomgående spor ved kjøkken eller stue. En høy skillevegg ved kjøkkeninngangen kan bryte sikt. La begge utvendige trapperepos ha en sammenhengende vei på bakken tilbake til hovedveien, minst 1,20 m fri bredde etter dekor. Sideplassering av trinn og kommende verandamoduler må måles mot faktisk tomt.
- Den første beboelige modulen prøves med hoveddøra blokkert. Gå stue → kjøkken/gang → sidedør → bakken og rundt til parkveien. Prøv motsatt vei, dørslag, trinn, gulv, skjul og eventuell trussel i Unreal før flere plasser får møbler eller spillinnhold.

Tripo-jobben bruker Smart Mesh P2.0. Byggeplanens mål og åpninger fastsettes i Blender. Prosjektbibliotekets «Ressursproduksjon fra referanse via Tripo og Blender» ble brukt som arbeidsreferanse. Den er uverifisert for Unreal. Fellesmodellen ble generert fra en egen bildereferanse i Tripo. Den første modellvarianten fikk hjul og står som forkastet i Studio.

Forberedt for spillet 15. november: [Tools/tripo20261115](../../../../unreal/Signal47/Tools/tripo20261115/README.md), fire lengder med dørene på 3,2–4,2 og 12,2–13,2 m, lukket i denne runden.
