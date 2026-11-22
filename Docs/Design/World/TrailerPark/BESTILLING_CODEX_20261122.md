# Bestilling til Codex: konsept og teksturer for trailerparken og vanntårnet

**Status:** Bestilt. **Gjelder:** Trailerparken ved riksveien i SIGNAL / 47 (`trailers` i `S47TownSites.cpp`), New Mexico 1986. **Sist kontrollert:** 22. november 2026.

Tom 22. november: Codex lager konseptbilder og teksturer for trailerhusene og vanntårnet. Claude implementerer dem i spillet og gjør det så likt konseptene som mulig.

## Prompt til Codex

> Les `AGENTS.md`, `Docs/AGENTS.md` og denne fila. Oppgaven er konseptbilder og teksturer for trailerparken ved riksveien og parkens vanntårn i SIGNAL / 47. Claude bygger modellene og setter dem inn i spillet etter det du leverer, så bildene må kunne bygges etter: tydelige former, riktige mål, ingen tekst.
>
> **Stedet i dag** (`unreal/Signal47/Source/Signal47/Private/S47TownSites.cpp`, `trailers`): en grusvei av caliche inn fra riksveien. Fire single-wide mobilhjem står på hver side med enden mot veien. Lengdene er 16,50, 18,30, 19,20 og 20,10 m, bredden 4,30 m, og høyden er 3,30 m til taket med sokkel. To dører på langsiden: 3,2–4,2 m og 12,2–13,2 m fra enden mot veien. I enden av veien står parkens vanntårn: fire rette bein, 14 m til tanken, en tank på Ø 6,4 m × 5 m, og et lavt kjegletak. Det står to biler der og et skilt på to stolper ved riksveien. Formen på trailerhuset står i `Docs/Design/World/TrailerPark/TRIPO_TRAILERHUS.md` og `Tripo-forhandsvisning.jpg`. Tid og sted: 1960-tallshus slik de står i 1986 i høyørkenen sørøst i New Mexico. Sol, støv og falmet maling, alt er brukt og bodd i.
>
> **Førsteutkast finnes:** Claude har laget 13 bilder med Codex CLI i `~/scratch-bm/trailerpark-20261122/out/`, med promptene i `prompts/`. Se på dem først. Behold det som holder, og lag nytt der et bilde bryter kravene under.
>
> **1. Konseptbilder** (ekte 35 mm-foto fra 1986, ingen lesbar tekst eller logo, ingen mennesker, ingenting nyere enn 1984):
> - Parken sett fra riksveiskulderen, sen ettermiddag, og samme utsnitt i skumring med verandalys og vinduer tent.
> - Én trailer på skrå, og samme trailer som flate ortografiske riss: langside og ende, med to dører og tre skyvevinduer, på nøytral grå bakgrunn.
> - Et fargeark med fire fargevarianter for de åtte trailerne, med samme form og ulik falmet tofarget kledning: for eksempel krem/turkis, gul/hvit, hvit/brun og lysegrønn/krem.
> - Detaljark: dør med trinn og metallmarkise, skyvevindu med gardin, fordampingskjøler på taket, sokkel, propanflaske.
> - Vanntårnet på skrå, og som flatt ortografisk sideriss. Det har klinket sylindertank, kjegletak med lufting, catwalk-ring med rekkverk, fire bein med kryssavstivning og tverrstag, stige med bur, midtrør og betongfot under hvert bein. Ingen bokstaver på tanken.
>
> **2. Teksturer** (sømløse i begge retninger, flatt lys, ingen skygger eller høylys, ingen perspektiv, 2048 × 2048 PNG). Hvert sett har BaseColor, Normal (DirectX, grønn ned, som Unreal), Roughness og AO, og Height der det gir relieff. Oppgi hvor mange meter én flis dekker.
> - Ribbet aluminiumskledning med ribbe hver 10. cm, i de fire fargene fra fargearket (felles normal og roughness, bare BaseColor varierer).
> - Aluminiumstrim og vindusramme.
> - Dørblad i metall.
> - Bølgeblikksokkel.
> - Takbelegg med tjæresømmer.
> - Klinket tankstål med falmet sølvhvit maling og rust fra naglene.
> - Rustent tårnstål til bein og stag.
> - Betongfot.
> - Grusvei av caliche.
>
> I tillegg kommer et dekalark med alfakanal (2048 × 2048): rustrenner, støvkant nederst på veggen, vannflekker under vinduer og skitt rundt dørhåndtak.
>
> **Kontroller før levering:** forskyv hver tekstur 50 % og se etter sømmer. Ingen innbakt lysretning. Normalkartet må stemme med relieffet. Roughness skal være mellom 0,35 og 0,95, uten helt svart eller hvitt. Se på hvert konseptbilde mot målene over: tre vinduer, to dører, fire bein og ingen tekst.
>
> **Levering:**
> - Konseptbildene som JPG, høyst 1,5 MB hver, i `Docs/Design/World/TrailerPark/Konsept/`.
> - Teksturene i `Docs/Design/World/TrailerPark/Textures/<materiale>/<materiale>_<Kart>.png`.
> - `README.md` og `texture_manifest.json` på samme form som `Docs/Design/World/Textures_20261112/`, med prompt, kilde (egenprodusert med ChatGPT/Codex), flismål og hva som ikke er verifisert.
> - Alt på egen gren `codex/trailerpark-art-20261122`, pushet, med én linje i `unreal/OPPGAVER.md` når det er ferdig.
>
> **Grenser:**
> - Ikke rør `Source/`, `Content/` eller hovedkopiens gren.
> - Ikke start Unreal; det gjør Claude gjennom motorkøen.
> - Tripo-, FAB- og kjøpte filer holdes utenfor Git. Bruk Tripo-bildet bare som formreferanse, ikke som kilde.
> - Ikke endre stjernehimmelen.

## Arbeidsdeling

- **Codex:** konseptbilder, teksturer, dekalark, README og manifest.
- **Claude:** ingen nye trailermodeller. Toms Tripo-skall står allerede i parken (`S47Tripo1115`), og Tom 22. november: «Modellene finnes jo allerede men spre dem litt så det ikke ser så maskinelt ut». Claude sprer tomtene (ulik avstand og tilbaketrekk, litt skjevhet, biler på skrå, tårnet ut av aksen) med kollisjon som følger dreiningen. Fargevariantene og dekalene fra Codex brukes på skallene der UV-ene tillater det. Teksturene for vanntårnet brukes på tårnet som står der nå. Bilder kommer fra det installerte spillet og sammenlignes med konseptene og med GPT-foto i samme utsnitt (`gptref.sh`).
