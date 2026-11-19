# Alderete Farm V2

**Status** · Under arbeid, dimensjonert byggegrunnlag for blokkmodell.

**Gjelder** · SIGNAL / 47, Unreal, Alderete Farm i Freeform.

**Sist kontrollert** · 16. november 2026.

[Konsept i skumring](Konsept.png) · [Plantegning med dører, trapper og ruter](Plantegning.png)

To etasjer med stue, spisestue, kjøkken, bryggers og bad nede, og to soverom oppe. Behold den opprinnelige gårdsadkomsten, gjerdene, fjøset, beitet, funnstedene og kvegets spillankre. La frontverandaen fortsatt vende mot tunet. Ny overetasje og utvendig trapp erstatter den lave silhuetten på eksisterende gårdshus. Lavt saltak i falmet bølgeblikk over pusset hus, slitte turkise karmer og sparsomme glødelamper. Konseptet viser materialer, volum og stemning. Plantegningen og koordinatene fastsetter åpningene. [Eksisterende v1](../../Concepts/Farmhouse/README.md) · [Dagens huskode](../../../../unreal/Signal47/Source/Signal47/Private/S47FarmHouse.cpp)

## Tripo-skall

[Privat Smart Mesh P2.0 i Tripo Studio](https://studio.tripo3d.ai/workspace/texture/f9f12085-b794-48ce-98d7-841e86e75db8). Den har to etasjer, veranda og sideplassert utvendig trapp. Den genererte trappa mangler ferdig repos og brukbar øvre åpning. Tilpass skallet til 12 × 9 m og bygg trapp, repos og åpninger etter målt plan. Fest dørblad og karmer separat. [Forhåndsvisning av 4K-utgaven](Tripo-forhandsvisning.jpg)

## Mål og plassering

- Brutto 12,00 × 9,00 m. Veranda 12,00 × 2,00 m. Bruk 0,30 m yttervegg og 0,15 m innervegg. Bruk plan i meter med front ved `y=0`, bakside ved `y=9` og østsiden i plansjen ved `x=12`.
- Gjenbruk dagens road-lokale plassering via `Road=(104−x, PadY()+h, 216+y)` med eksisterende områdekonvertering. Formelen bruker ny planakse `y=9−y_v1`. `h=0` er ferdig gulv i plan 01. Dagens fremre og bakre døråpninger har samme intervall. Mål terrenget ved trappefundament og føtter før detaljering.
- Plan 02 har ferdig gulv `h=2,80`. Fri høyde 2,55 m nede og 2,45 m oppe. Gesims rundt 5,50 m og møne rundt 6,55 m. Døråpninger 2,10 m fri høyde. Terskler ved ytterdører høyst 35 mm over gangflate etter avretting.
- T1 innvendig løp `x=.32–1.80, y=2.70–6.90`, stiger mot høyere y. Nedre tilgang gjennom stua ved `y=2.70`, øvre repos `y=6.90–8.35`. Hold utsparingen og rekkverket langs løpets åpne side.
- T2 utvendig løp `x=12.13–13.55, y=2.10–6.30`, stiger mot høyere y. Øvre repos `x=12–13.64, y=6.30–8.05`, nedre repos `y=.70–2.10`. Begge trapper har 16 opptrinn à 175 mm og 15 inntrinn à 280 mm som utgangspunkt. T2s nederste høyde må justeres ved terrengmåling. Fri høyde minst 2,10 m, fri trappebredde minst 1,20 m etter håndløpere, rekkverk 1,05 m høyt og minst 1,40 m fri dybde på retningsskift.
- Utvendig ganglinje fra T2-foten til tunet og rundt huset. Behold 1,35 m fri gangbredde langs hele østveggen, på utsiden av trappa der løp og stolper ligger. Åpningen fra D03 må kunne brukes under reposet, med minst 2,10 m fri høyde og klar forbindelse rundt stolpene. Om terrenget krever det, planér en bred gangstripe framfor å flytte huset eller grindene.

## Rom og faktiske åpninger

| Plan | Avgrensning og funksjon |
| --- | --- |
| 01 | Midtgang mellom veggsenter x 5,20 og 6,80. Stue foran til venstre, bryggers bak til venstre. Skille ved y 4,20 fra x 2,00 til gangen. Bad i bryggershjørnet, x 0–2,20 og y 6,90–9,00. Trappeveggen ligger ved x 2,00, y 2,70–6,90. Spisestue foran til høyre, kjøkken bak til høyre, delt ved y 4,20. |
| 02 | Gang og repos bak skillelinjen y 5,80. To soverom på frontsiden, x 2,00–6,10 og 6,10–12,00, begge med egen dør til gang. Trappeutsparingen fortsetter gjennom skillelinjen i vest, med åpen gang inn på øvre repos fra baksiden av løpet. Soverom og bad er private blindrom, uten påkrevde bevis i første oppsett. |

| ID | Åpning i plan, meter | Bruk |
| --- | --- | --- |
| D01 | Plan 01, y 0, x 5,50–6,50 | Tun ↔ gang. Behold eksisterende aktivering og foranliggende trinn/veranda. |
| D02 | Plan 01, y 9, x 5,50–6,50 | Gang ↔ bakgård. Behold eksisterende dørtilstand. |
| D03 | Plan 01, x 12, y 7,25–8,35 | Kjøkken ↔ østgang ute. Åpner inn mot ledig kjøkkenvegg. |
| D04 | Plan 01, y 4,20, x 3,25–4,35 | Stue ↔ bryggers. Flytt løst inventar ut av svingarealet. |
| D05 | Plan 01, y 4,20, x 8,40–9,55 | Spise ↔ kjøkken. Hold fri kryssing under jakt. |
| D06 | Plan 01, x 2,20, y 7,35–8,25 | Bryggers ↔ bad. Bladet svinger inn i badet. |
| D07 | Plan 02, x 12, y 6,65–7,75 | Gang ↔ T2. Bladet åpner inn for å bevare hele reposet. |
| D08 / D09 | Plan 02, y 5,80, x 2,80–3,85 og 8,25–9,40 | Gang ↔ hvert soverom. Bladene åpner inn mot romveggen. |

I begge veggene mot gangen nede, `x=5.20 og 6.80`, lages frie åpninger ved `y=1.80–3.00 og 5.85–6.85`. De forbinder stue, spise, bryggers og kjøkken med gangen. For dørbladene over brukes eksisterende hengselretning der eksisterende dør beholdes. Nye hengselsider finsettes i blokkmodellen og låses etter at åpent blad, håndtak og kollisjon er prøvd fra begge sider.

Vinduene står der Tripo-skallet har malte vinduer, i plan med dem (16. november). Ekte åpninger 0,90 m brede: plan 01 front stue og spisestue, vest stue, bak bad og kjøkken over benken; plan 02 front soverom 1 (sikt mot låvedøra) og soverom 2 (mot tunet), øst soverom 2, vest gang og trapperom, bak repos og to i gangen. To blinde med lukket persienne: vest nede ved T1 og front oppe ved skilleveggen. Mål og navn står i [plan.py](../../../../unreal/Signal47/Tools/alderetev2/plan.py) `WINDOWS`. Glasset holder gangeren, men ikke siktstråler.

## Undersøkelse, sniking og flukt

På vei inn kan spilleren velge verandaen eller gå rundt til kjøkkendøra. Et eksempel på undersøkelse er et tidsnotat ved kjøkkenbenken, et valgfritt familieglimt oppe og kontroll av det eksisterende kufunnet ute. Hussporet får lys og plass ved benken, men rommet beholder D03 og begge veiene inn fra spise/gang. Legg en høy, opak skjenk ved stuas vestside og et høyt skap langs kjøkkenets østvegg sør for D03. Garderobeskapene på plansjen kan bryte sikt i soverommene, med fri vei tilbake til gangen. Glass og lave bord teller ikke som skjul. Obligatorisk bevis ligger i det gjennomgående kjøkkenområdet eller ute.

- **Rundløype nede** · Gang → stue → bryggers → gang, eller gang → spise → kjøkken → gang. Fra kjøkkenet kan D03 brukes direkte til tunet via ganglinjen.
- **Hovedinngang blokkert** · Kjøkken → D03, eller hvilket som helst oppholdsrom → gang → D02. Begge kan nå tunet rundt bygget.
- **Hovedtrapp blokkert** · Begge soverom → øvre gang → D07 → T2 → tun. Med T2 sperret brukes T1 → stue → D01/D02. Ingen av rømningsdørene krever nøkkel mens fare kan være aktiv.
- Bruk adskilte flate romlyder og støv mot lykt i lufta, med kaldt tun og én varm lampe som romlig holdepunkt. Eventuelt jaktmøte kan varsles fra opak dør eller rundt hushjørnet, når spilleren faktisk har en vei tilbake.

## Byggerekkefølge i Unreal

Trinn 1 og 2 er gjort i [Tools/alderetev2](../../../../unreal/Signal47/Tools/alderetev2/README.md) 15. november: v1-registeret, Blender-kilden med mål lest tilbake fra eksporten, C++ med v1 som reserve og importskriptet. Import og trinn 3 i Unreal gjenstår.

1. Registrer v1s faktiske verdenstransform, klaring ved avkjøringen, dør-ID-er/bladtilstander, lys, funn, fotomål, tun og navpunkt. Opprett ny blokkmodell med gulv og trapper på samme pivot. Utvid bare husets pad/gangareal der ny trapp trenger det.
2. Lag skall, etasjedekker, trappesjakt, trapp, veranda og hvert dørblad som egne deler. Bruk høydeavgrensede veggkollidere og trappeflater som knytter seg til Walkerens gulvoppslag. Dagens `S47FarmWorld::FloorRoad` gir ett padnivå. Verifiser oppslag mot referansehøyde og de delte trappe-/etasjemønstrene i `AS47Props::FloorAt`, så spilleren kan stå både under og over samme koordinat uten hopp. Koble nye ytre dører til steds-/hendelseslogikken først etter at de er gåbare.
3. Gå alle rutene begge veier med blokkert D01 og blokkert T1, også samtidig. Prøv normal gange, huking, åpen dør, lukking mens spilleren står i åpningen, stopp på trinn, last i plan 02, returen til bilen og eventuell AI i samme blokkmodell. Den automatiske ruteprøven `-S47Freeform -S47FarmV2RouteTest` ([S47FarmV2RouteTest.cpp](../../../../unreal/Signal47/Source/Signal47/Private/S47FarmV2RouteTest.cpp)) går rutene med spillets egen gåer; kjørt 19. november, og V2 er standard fra da ([resultat](../../../../unreal/Signal47/Tools/alderetev2/README.md#prøvd-i-motor-19-nov-claudealderete-v2-20261119)). AI i huset er ikke prøvd.
4. Detaljer veggpuss, karmer, tre, bølgeblikk, slitasje og lyskilder etter ruta. Bruk prosjektets egne gårds- og huskilder som første gjenbruk, og lag redigerbar Blender-kilde med adskilte etasjer, dørblader og felles modulmål. Vis to bilder fra spillerhøyde av tunet, natt mot D07, og et innvendig bilde av T1/repos før endelig modellbytte. [Byggemalen](../../../Active/Guides/BLENDER_BUILDING_WORKFLOW.md)

Prosjektbibliotekets «Rom fra Blender til Unreal Engine» ble vurdert som arbeidsreferanse. Løpet er uverifisert der. Byggegrunnlaget bruker prosjektets egne hus-, dør- og gulvkilder. Konseptet er generert med innebygd ImageGen fra eget miljøbrief, med to etasjer, gårdsveranda, utvendig trapp, stue og soveromsrepos som bildemål.
