# Fem nye NPC-er i Caliche

**Status:** Under arbeid. Konseptbilder og fem private Smart Mesh P2.0-modeller ferdige i Tripo Studio. Teksturering, rigg, animasjoner og eksport gjenstår.
**Gjelder:** SIGNAL / 47, Caliche, New Mexico, april 1986.
**Sist kontrollert:** 16. november 2026.

| Konsept | Rolle | Høyde og visuell signatur | Valgfritt spor etter samtalen |
| --- | --- | --- | --- |
| [Prest](Prest.png) | Fader Gabriel Lucero, 56 | 1,78 m. Svart arbeidsjakke og hvit prestekrage. | Kjenner navnene på familiene i et utsnitt fra kirkearkivet. En datert kopi kan finnes på avisa dersom kirken er stengt. |
| [Ung radioentusiast](Radioentusiast.png) | Danny Mercer, 20 | 1,81 m. Sennepsgul genser, slank, bølgete hår. | Har tidsstemplet en uvanlig kortbølgesekvens. Reyes kan sammenligne bånd og logg selv hos 1420 AM; Earl beholder rollen sin som kilde til 1981-spolen. |
| [Vaktmester](Vaktmester.png) | Rafael Córdova, 49 | 1,74 m. Bred, grønn arbeidsjakke, tunge støvler. | Kjenner rekkefølgen lysene døde i på skolen. Den skrevne arbeidsloggen gir samme observasjon om Rafael har gått. |
| [Lokaljournalist](Journalist.png) | Elena Salazar, 33 | 1,67 m. Kort bob, burgunder kordfløyelsjakke. | Kan skille publiseringsdatoen fra datoen skrevet på baksiden av et gammelt bilde. Kopi og kontaktark kan leses på et vanlig publikumssted. |
| [Datanerd](Datanerd.png) | Martin Bell, 25, reparerer datamaskiner | 1,83 m. Store ravfargede plastbriller, lyseblå skjorte og pocket protector med tre penner. | Kan vise hvilke tegn en feiljustert matriseskriver alltid gjentar. Reyes kan sammenligne med en testutskrift fra verkstedet. |

Tripo Studio: [Prest](https://studio.tripo3d.ai/workspace/generate/4d568b14-93a9-4623-900b-497223acc3dc), [radioentusiast](https://studio.tripo3d.ai/workspace/generate/4eaa98e4-d3a0-4603-8824-ffe21019d542), [datanerd](https://studio.tripo3d.ai/workspace/generate/696957f4-e2e9-4ed7-8ce8-509db934b6ea), [vaktmester](https://studio.tripo3d.ai/workspace/generate/3f840122-7e5a-42b2-a83b-649f36a4915a) og [journalist](https://studio.tripo3d.ai/workspace/generate/1985c30b-f08c-43cd-8256-3208f57fde5d).

Prøv først Danny: Reyes hører at Danny har et opptak, ber om klokkeslettet og sammenligner båndet med egen logg. Ett samsvar gir en ny retning å undersøke, men forklarer ikke fenomenet. Prøv deretter det samme når Danny har gått og behold tidsstemplene som separate kilder. Samtalene er forslag til feltinnhold, og figurproduksjonen forutsetter ingen nye låser, dører eller endringer i hovedhistorien.

Start med presten som produksjonsprøve, deretter én kropp og ett klipp om gangen. Mat inn det egne frontbildet. Sjekk ansikt, fingre, armhuler og åpningen mellom beina fra front, side og bak før rigging. Foretrekk UV og PBR, behold teksturert original, og lag en kropp med vekter og humanoid UE-skjelett. Sammenlign Tripo-skjelettet med prosjektets faktiske mapping (bl.a. root, pelvis, spine, upperarm/lowerarm, thigh/calf, hand/foot og fingre). UE-navn alene gjør ikke skjelettet direkte kompatibelt. Behold rigget GLB som kilde, eksporter skinn og godkjente klipp hver for seg i FBX til Unreal. Se [prosjektets eksisterende figurverktøy](../../../../unreal/Signal47/Tools/triponpcs/README.md).

De første klippene er tomgang og gange fra prosjektets godkjente Free100Animations/Manny-kilde (se [den eksisterende retarget-prøven](../../../../unreal/Signal47/Tools/animtry/README.md)), retargetet til hver kropp. Startmål, med 30 bilder/s: tomgang 4 s, løkke på stedet; gange ca. 1,0 s, løkke, ca. 1,15 m/s med tilbakelagt avstand bevart for tilpasning i spillet. Blend fra tomgang til gange og tilbake over ca. 0,2 s. Bruk faktisk klipplengde og målt fart ved eksport. Tripo-klipp kan brukes i en lokal riggprøve; produksjonsklipp følger prosjektets bevegelses- og lisensregler. Kontroller fotfeste, hofte, skuldre, fingre og løkkeskjøt i Blender; kontroller deretter skala, retning, overgang og fotkontakt i Unreal før bruk i spillet.

## Bildepromptene

Bilder laget med innebygd ImageGen. Felles prompt: Original photorealistic game character for small-town New Mexico, April 1986. One head-to-toe adult in a front orthographic A pose with hands open and legs separated, uniform light gray background, soft frontal light, natural materials, no props, no captions, portrait format, built for Tripo image-to-3D.

- Prest: 56-year-old Hispanic parish priest, gray temples, faded short black clerical jacket, charcoal shirt with white Roman collar, straight black trousers, worn black derbies.
- Radioentusiast: wiry 20-year-old amateur radio enthusiast, wavy brown hair and freckles, faded mustard raglan sweater, high-waisted straight jeans, off-white canvas sneakers.
- Vaktmester: broad-built 49-year-old Mexican American school custodian, salt-and-pepper buzz cut, forest-green work jacket, cream shirt, taupe work trousers, black leather boots.
- Journalist: 33-year-old Mexican American woman, short dark wavy bob, dusty burgundy corduroy jacket, cream blouse, dark straight jeans and tan boots.

- Datanerd — lanky 25-year-old computer repair technician with side-parted hair, oversized amber acetate glasses, powder-blue short-sleeve shirt, ivory pocket protector with three dark pens, high-waisted pleated khakis and brown loafers.
