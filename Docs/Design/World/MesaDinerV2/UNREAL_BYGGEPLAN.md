# Mesa Diner V2

**Status** · Under arbeid, dimensjonert byggegrunnlag for blokkmodell.

**Gjelder** · SIGNAL / 47, Unreal, Mesa Diner i Story og Freeform.

**Sist kontrollert** · 15. november 2026.

[Konsept med fasade, kaffedisk og sidegang](Konsept.png) · [Plantegning med dører, rundløype og skjul](Plantegning.png)

Målbilder fra Tom 15. november («Bruk som mål for Diner»): [disk](Mal/1-disk.png) · [fasade og ganger](Mal/2-fasade-og-ganger.png) · [plan ovenfra](Mal/3-plan-ovenfra.png) · [salen](Mal/4-salen.png) · [plantegning](Mal/5-plantegning.png). Plantegningen og målene her går foran bildene der de er uenige (bildene viser dobbel inngangsdør; planen har én D01). Innredningen mot bildene: [Tools/mesadinerv2/README](../../../../unreal/Signal47/Tools/mesadinerv2/README.md#innredning-med-v2-15-nov-kveld-mot-målbildene).

Behold dinerens rolle som et varmt og gjenkjennelig stopp. Fra inngangen skal spilleren se kaffekannen og hvor de kan bestille. På returen gjennom lokalet kan de passere bak båser med høye rygger og gå rett ut sidedøra til parkeringen. Bruk blek puss, rød gesimsstripe, falmet teal, varm sittebelysning og et lite MESA DINER-neonskilt. Bruk dagens skiltanker og fot, selv om illustrasjonen gir skiltet friere plass i komposisjonen. Hovedbildet og innstikkene viser materialer og utsyn. Plantegningen fastsetter møbler, dører og ferdsel. [Dagens Blender- og Unreal-leveranse](../../../Evidence/UnrealDeliveries/MESA_DINER.md)

## Tripo-skall

[Privat Smart Mesh P2.0 i Tripo Studio](https://studio.tripo3d.ai/workspace/texture/b3468eb8-ca6e-4173-b328-649d5cd21497). Skallet har lavt tak, frontvinduer og sideinngang som visuelle elementer. Bruk dette som formreferanse ved revisjon av den eksisterende dinerens Blender-kilde. Døråpninger, linja rundt båsene og eksisterende spillankre følger byggeplanen. [Forhåndsvisning av 4K-utgaven](Tripo-forhandsvisning.jpg)

## Mål og plassering

- Bygg innenfor eksisterende **18,00 × 10,00 m** skall. Plan `x=0–18` langs fasaden mot høyre, `y=0–10` fra parkering inn mot kjøkken. Eksisterende Blender-site har `bx=2−y, by=x−9, bz=h`. Vårt nullnivå er dagens gulv, med Three-root `(7979.95, 4.309006389843889, 1999.95)`, yaw 0 og dagens importtransform. Hoveddørens eksisterende hengsel `(1.9,−.58,0)` tilsvarer ca. plan `(8.42,.10)`.
- Bruk eksisterende yttervegg 0,20 m og ny lett innvendig kjøkkenvegg 0,15 m. Fri romhøyde mål 2,85 m. Behold gesimshøyde ca. 3,60 m og flatt tak. Døråpningene skal ha minst 2,10 m fri høyde. Ingen trapper i gjesteforløpet.
- Oppretthold gulvhøyde, terrengkontakt, skiltfot, bilens adkomst og vindusfeltet ved inngangen. Yttergangen på siden er 1,64 m brutto på plansjen. Sikre minst 1,35 m fri gangbredde etter veggdetaljer, dørklaring og parkert bil. Frontfortauet er 1,36 m i planen med overgang til parkering. Mål de nye side- og bakfeltene før blokkering.

## Rom og åpninger

| Område | Nøyaktig plassering og bruk |
| --- | --- |
| Gjestesal | Fra y 0,20 til y 7,00. Vindusbåser langs fronten i x 1,10–7,60 og 10,15–15,85, y .30–1.77. Midtbåsene ligger samlet i x 3,00–14,80, y 3,48–5,06. Åpne båsinnsteg mot enten frontgangen eller diskgangen. Flytt aldri bord/stoler ut i ganglinjene. |
| Disk og serveringsluke | x 3,15–12,95 langs y 7,00. Fronten på møblert disk-/stolsone starter y 6,39. Serveringsluka går over disken i kjøkkenveggen, med kjøkken på baksiden. Hold kaffehenting og en samtaleplass synlig fra inngangen, og sett plukkproksiene på de fysiske flatene etter at plasseringen er målt. |
| Gjesteruter | Frontgang y 1,77–3,48 og diskgang y 5,06–6,39 med henholdsvis ca. 1,71 og 1,33 m fri dybde. Vestlig tverrgang mellom x .20 og 3,00, østlig mellom x 14,80 og 17,80. Sidedøra ligger i østlig tverrgang. |
| Kjøkken, lager og toalett | Personalrom x .20–15,55, y 7,00–9,80. Toalett x 15,55–17,80, y 7,00–9,80, med egen dør fra salen. Lag ikke gjennomgang fra toalett til kjøkken. |

| ID | Åpning i plan, meter | Bruk |
| --- | --- | --- |
| D01 | y 0, x 8,40–9,60 | Eksisterende hovedinngang. Behold dørproxy, sikt til disk og dagens klaring mot blad. |
| D02 | x 18, y 4,80–6,00 | Offentlig sidedør begge veier, med synlig skilt og glassfelt. Bladet svinger utover, hengslet mot y 6,00. Utvid gangflaten lokalt til x 20,75 gjennom y 3,90–7,00 så spilleren kan gå rundt et åpent blad uten å tre ut i kjørearealet. |
| D03 | y 10, x 12,20–13,35 | Personalutgang bak med sammenhengende gangvei rundt østsiden. Bladet åpner utover mot fri reposflate. |
| D04 / D05 | y 7, x 1,30–2,35 og 14,15–15,25 | To personalåpninger mellom kjøkken og sal. Sving inn til kjøkken uten å treffe benker. |
| D06 | y 7, x 16,10–17,15 | Toalett. Ingen forbindelse til kjøkken. |

## Spillerreise og sikt

Gå inn fra veien, se disken, bestill kaffe eller snakk med en person, og gå til båsen med avisutklippet eller det aktuelle kartarbeidet. Behold betaling, kaffekopp og kanoniske samtaler i eksisterende system. Den kjente dinerfasaden fungerer i dagslys, og varmt interiør i skumring gir tydeligere orientering på vei tilbake.

- **To offentlige ruter** · D01 → frontgang → østlig tverrgang → D02, eller D01 → vestlig tverrgang → diskgang → østlig tverrgang → D02. Oppgaven ved disken kan forlates begge veier. Begge dører leder til parkeringen via virkelige gangflater. D02 må kunne brukes fra utsiden når stedet er i et åpent, spillbart forløp.
- **Hovedinngang blokkert** · Fra kaffepunkt og båser er begge endene av øya åpne. D02 gir utgang med lesbar retning og dør som fungerer uten ukjent nøkkel. Ved blokkert D02 bærer D01 returen. Ved senere farevariant sørg for at et av kryssene er farbart, og test hva trusselen faktisk ser fra inngang, disk og sidegang.
- **Siktbrudd** · Opake båsrygger 1,45–1,55 m på utvalgte midtbåser og kraftige endepaneler. Panelet må dekke kroppen for spilleren i huk, med fri gulvplass ved endene. Frontglass gir utsyn. Uro kan oppstå rundt den ytre sidedøra eller i lydbildet etter servering. Dagsbesøk og vanlige kaffe-/kartoppgaver får beholde roen.

## Byggerekkefølge i Unreal

1. Registrer scene `world.diner.group`, fasadeorigin, parkerings- og skiltfot, gjeldende dørproxy og alle 13 eksisterende interaksjonsproksier og ni dynamiske objekter fra `BuildMesaDiner()`. Isoler ny geometri bak samme innlastingskontroll som dagens komplette kit. Behold stedsvalg, vær, Story-/Freeform-tilgang og lagringer. [Dagens innlasting og audit](../../../../unreal/Signal47/Source/Signal47/Private/S47MesaDiner.cpp)
2. Bygg underlag, gulv, åpninger, dørblad, disk og båsrygger i gråboks. Legg til D02 og D03 først som ekte åpninger i skallet med dør og gulv. Fjern gamle møbel- og veggkollidere kun der mesh faktisk flyttes. Bruk separat kroppskollisjon og bruksflate for dør og disk. Glass skal ikke sperre påkrevde treff bak ruten. Bind kaffe, servitør/kokk, utklipp, telefon, jukeboks, sjåfør og eventuelle Story-ankre mot målte nye flater gjennom samme ID-er.
3. Prøv begge gjesteruter begge veier, med D01 sperret, så D02 sperret. Prøv bevegelig dørblad og dørens slagareal fra begge sider, bredde med faktisk spillerkollisjon, skrå innpassering, parkering og kaffe/mat/samtale i både Story og Freeform. Dagens `-S47MesaDinerAudit` er grunnlag for gammel inngang, gulv og kaffetreff. Utvid den ved implementering til D02 og den endrede rundløypa. Kjør lys-/siktprøve ved en opak båsrygg med eventuell trussel, før detaljering.
4. Gjenbruk prosjektets egne skilt-, glass-, diskmaterialer og Blender-kilde. Lokalt ble `PAD_DinerBooth_Seating02` funnet i Cosmos-biblioteket som mulig geometri. Form, lisens og avgrensning mot sikt skal sjekkes før eventuell bruk. Konseptets båsrygger kan modelleres som egne deler med mål låst fra gråboksen. Mål mot gjeldende 11-delers kit og prøv dag, skumring og Low fra spillerhøyde. [Byggemalen](../../../Active/Guides/BLENDER_BUILDING_WORKFLOW.md)

Prosjektbibliotekets «Rom fra Blender til Unreal Engine» ga arbeidsreferanse uverifisert i Unreal. Konseptet er generert med innebygd ImageGen fra et eget brief om en nedtonet New Mexico-diner i 1986, med hovedinngang, sidedør, kaffedisk og passasjen bak båsene som bildemål.
