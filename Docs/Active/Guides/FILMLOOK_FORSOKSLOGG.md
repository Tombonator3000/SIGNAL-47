# Forsøkslogg: volumtåke, dis og filmlook

**Oppdatert 19. november 2026.** Alle forsøk i Unreal-versjonen med tåke, dis og stråler: hva som ble prøvd, hva det ga og hva som var feil. Hvordan det bør gjøres videre, står i [filmlook-oppskriften](FILMLOOK_OPPSKRIFT.md). Codex' egen oppskrift ligger i [CinematicFog/OPPSKRIFT.md](../../Design/World/CinematicFog/OPPSKRIFT.md).

## Kort fasit

- **Tåke som ligger der blikket når himmelen, løfter himmelen.** Volumtåken tar ikke hensyn til Fog Cutoff Distance. Hver gang vi har gjort lufta tettere ute, har nedre del av himmelen blitt 1–15 % lysere. Stjernehimmelen skal ikke endres, så slike forsøk har alltid endt med «av».
- **Gitteret i volumtåken er for grovt utendørs.** I Caliche når volumtåken 1200 m. Da blir hvert dybdelag 4–9 m tykt, og lys i lufta blir kornete klatter i stedet for stråler.
- **Tre motorregler vi ikke kjente:** lokale tåkevolum må ha lik skala i alle akser, fasen (`FogPhaseG`) på et volum brukes ikke i volumtåken, og lokale volum vises ikke nærmere enn 10 m (`r.LocalFogVolume.GlobalStartDistance`).
- **Etterbehandlingen i PPV-en virker ikke.** `M_WebTone` erstatter tonemapperen, så bloom, korn, LUT og Local Exposure fra PPV-en gjør ingenting. Filmlooken må ligge i `film_tone.hlsl`.
- **Det som virker:** tåke inne i rom og under tak, der himmelen ikke er med i bildet. Det gjelder også bortføringen og fôrskjulet, der tett tåke er en del av hendelsen.

## Forsøkene i rekkefølge

| Dato | Forsøk (commit) | Resultat | Hva som var feil |
| --- | --- | --- | --- |
| 4. nov | East Wing: dis inne i laben (`dd48e7768`) | Svak, nesten usynlig | Volumet var lite og lå midt i rommet, under 10 m fra spilleren, så startavstanden skjulte det. Det var skalert ulikt i aksene, og fasen 0,55 gjorde ingenting. Årsaken ble først funnet 19. nov. |
| 6. nov | Tåke i rommene og tett tåke ved bortføringen (`b32204e88`) | Virker og er i spillet | Ingen feil. Tåken er inne eller tett rundt hendelsen, der himmelen ikke er i bildet. |
| 7. nov | Massivt lys utenfra og tåke i rom sett utenfra (`cf0d1de2f`), lyssøyler med lokal tåke nær øyet og finere gitter (`ae2491a18`) | Søylene ble synlige på nært hold | Et finere gitter hjelper på søylene, men ute koster det himmel. Det ble ikke gjort til standard. |
| 9. nov | Morgendis fra været (`b82695b8d`) | I spillet | Dis om morgenen står mot lys himmel, så den løfter ikke en stjernehimmel. |
| 9. nov | Støvvirvel som volumtåke (`2010d8e83`), lys og tåke fra fôrskjulet (`d71335c63`) | I spillet | Ingen feil. Begge er små og lokale hendelser. |
| 9. nov | Kritikerrunde 4: oransje klatt ved gatelyktene i Caliche (`87c6dc8d8`) | Rettet ved å skru av volumspredning og volumskygge på gatelyktene | Lyktehodet kastet sin egen volumskygge inn i de grove tåkecellene, så det ble en fillete oransje klatt. Det er samme gitterproblem som ble funnet igjen 19. nov. |
| 18. nov | Gjennomgang: filmen i byens lab kan ikke tåkelegges (`c500c9336`) | Regel | Tåke ved fotolaben er utelukket av spillregelen, ikke av grafikken. |
| 19. nov 01:40 | TOWN-LOOK2: natthaze i byen (`d83edaa46`) | Svak | Samme globale lag som ATMOS under, med de samme problemene. |
| 19. nov 10:55 | ATMOS: nattdis i høydetåkens andre lag, varmedis, lengre rosa skumring (`660ae511d`) | Nattdisen er av som standard. Skumringsstrekket ble skrudd av (`a26fea863`). | Ved SARO-lampene la den opplyste lufta seg over nedre del av himmelen, ca. +10–15 %. Lampene ble satt ned til 0,4 av spredningen for å unngå glorie, så den tettere lufta ga nesten ikke mer synlig lys. Skumringsbildene viste at rosa kom tidligere, ikke at den varte lenger. |
| 19. nov 12:17 | ATMOS2: bare strålene sprer fullt (lommelykt, frontlys, utvalgte lamper), tetthet 0,10, falloff 4, East Wing-stråle med volumskygge (`8a89080c5`) | Himmelkravet holdt i åpen himmel, men ikke foran strålene. Nattdisen er fortsatt av. | Lys i lufta foran himmelen løfter himmelen, uansett hvilke lys som får spre. Hvor sterkt lommelyktsporet er, er ikke målt; volumtåken gjenbruker forrige bilde med vekt 0,9. |
| 19. nov 15:44 | NIGHTHAZE3: lokale tåkelommer ved kalesjen, Caliche-hodene, Plaza- og dinerneon og SARO-tunets hoder (`5cf3c9979`, `39f465771`) | Svake klumper. I Caliche ble det en kornete oransje sky. Av. | (a) Lag på 4–9 m i Caliche. (b) Lommene var skalert ulikt i aksene. (c) Fasen 0,6 hadde ingen virkning. (d) Under 10 m unna forsvant de. (e) Caliche-hodene har lite rundt seg som kan blokkere lyset og tegne stråler. |
| 19. nov 18:25 | Oppskriften skrevet etter nettkilder og motorkilden (`919dc4be1`) | Årsakene (a)–(e) funnet og rettet på grenen `claude/fog4-20261119` | — |
| 19. nov 20:50 | FOG4, prøve 1: startavstand 150 cm i laben (`939c662fd`) | Ingen synlig stråle på bildene, også med spredning 0,4 og 0,8. Av. **Målingen var feil, se under.** | Startavstanden var feilen fra 4. nov. Konklusjonen «for lav tetthet» er ikke underbygget: tallet −0,7 % var lyset i bildets øverste stripe, ikke kontrasten i strålen. Årsaken er ikke funnet ennå. |
| 19. nov | FOG4, prøve 2: tettere dybdelag (`DepthDistributionScale` 16) | Gloriene så like ut, flimmeret det samme. Himmelen +1,15 % på High og +1,34 % på Low. Forkastet. | Tettere lag nær kamera endrer lite ute og koster himmel. |
| 19. nov | FOG4, prøve 3: kortere volumrekkevidde i Caliche (400 og 260 m) | Ingen synlig søm til fots (ikke prøvd fra bilen). Himmelen +1,08 % og +1,34 %. Forkastet. | Finere lag gir mer tåke foran himmelen. |
| 19. nov | FOG4, prøve 4: én lomme under kalesjen | Myk, lys luft under kalesjen. Fra gaten +0,36 %, men +4,8 % på himmelen forbi kalesjekanten sett nedenfra. Av. | Også under tak ser spilleren himmelen fra noen vinkler. |
| 19. nov 23:59 | FOG5: fire bilder i laben med riktig måling (`7bc421c98`, `Tools/atmos/fog_measure.py`) | Lyset var på hele tiden. Strålen syntes først med 480 cd og dobbel tetthet, og da brant gulvet ut. | (a) Den tynne tåkekula fra FOG4 lå 26 cm ved siden av strålen: 0 m overlapp. (b) `S47FarmNight` skrev sin egen tetthet (ca. 0,39) og en varm glød inn i labtåken hvert bilde, så verdiene våre ble overskrevet og gløden la et slør som var sterkere enn strålen. (c) Rommet er jevnt opplyst av lysrørene (veggene 135–165 av 255), så strålen har ikke noe mørke å stå mot. Av 53 gamle FAIL var 39 målefeil. |
| 20. nov 00:44 | FOG6: nattstemning i laben, `s47.eastwing.LabMood` (`2d3fc3ed0`, av som standard) | Dempet rom med lyspøl under første rør og myk kjegle i lufta. Gulvet brenner ikke ut. Himmelen ute uendret (snitt −0,09 %). Venter på Toms vurdering. | Rørene tegnes på 20 %, strålen 45 cd, kjegle 22°, spredning 2,0, gløden av. Over ca. 100 cd brenner vinylgulvet ut med fast eksponering, så lufta må lyses med spredning i stedet for candela. Bildene ligger i `~/scratch-bm/fog5-pairs/fog6-pairs/`. |

## Feil i målingen (funnet av Codex 19. november, bekreftet)

- **Laben ble målt med en himmeltest.** Måleskriptet (`~/scratch-bm/fog4-pairs/f4_pairs.py`) kjente ikke utsiktene `ew-threshold` og `ew-bench`. Da brukte det de øverste 10 % av bildet og talte lyse punkter inne som «stjerner» (for eksempel 88 → 98). Alle labradene fikk FAIL uansett hva tåken gjorde.
- **Stjernetellingen feiler av seg selv.** Kravet var høyst 1 % endring i antall. Kontrollparene, der ingenting er endret, ga 117 → 97 og 95 → 99. På SARO-tunet ga 95 → 96 FAIL selv om himmellyset bare endret seg +0,09 %.
- **Kalesjen er en reell konflikt.** Sett nedenfra forbi takkanten ligger den opplyste tåken mellom kamera og stjerner (+4,8 %). Et finere gitter løser ikke det. Effekten må holdes mot undersiden av taket, søylene og bakken.

Følger av dette: resultatene for himmelens snitt og 95-persentil ute (prøve 2, 3 og 4) står. Labresultatet står ikke. Alle FAIL som bare skyldes stjernetallet, må leses som «ikke målt».

## Hvordan vi måler

- **Ute:** et utsnitt med bare himmel. Snitt og 95-persentil skal ligge innenfor ±1 % av bildet uten tåke. Toleransen for stjernetallet skal hentes fra kontrollpar med samme innstillinger på begge sider, ikke settes til 1 %. Uroen i snittet er ±0,1 % i Caliche og opptil ±1 % på SARO-tunet.
- **Inne:** ingen himmeltest. Mål en stripe inne i strålen mot en nabostripe med samme bakgrunn, i fire bilder fra samme sted: lys og tåke av, bare lys, bare tåke, begge på. Fast eksponering og lik oppvarmingstid. Logg samtidig om lyset faktisk er synlig, styrken, og om strålen går gjennom tåkevolumet. Labstrålen starter avslått og vises først når bryteren, rommets synlighet og lysstyringen tillater det.
- Bildeparene ligger i `~/scratch-bm/nighthaze3-pairs/` og `~/scratch-bm/fog4-pairs/`.

## Neste forsøk

1. **Laben i East Wing:** Tom vurderer `s47.eastwing.LabMood 1` i spillet (for mørkt å spille i, er kjeglen nok, lyspølen 45 eller 30 cd). Ikke prøvd: High-nivået, dagtid, overgangen 18:45 og 06:15, og at armaturene fortsatt gløder fullt.
2. **Andre innerom:** fôrskjulet, låven og verkstedet, med ett lys som tegner stråler gjennom en åpning.
3. **Ute:** lite å hente uten å endre himmelen. Glorie og lysstriper ute bør heller lages i `film_tone.hlsl` eller som tegnede kort ved lampene, ikke i volumtåken.
