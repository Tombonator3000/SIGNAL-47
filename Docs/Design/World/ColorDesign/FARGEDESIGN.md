# SIGNAL / 47 – Fargedesign

**Status:** Under arbeid. **Gjelder:** Miljø, lys, feltfoto og grensesnitt i Unreal. **Sist kontrollert:** 17. november 2026.

New Mexico, 1986. Sand, solbleket puss og slitt asfalt gir landskapet en felles grunnpalett. Varme arbeidslamper gir hus og arbeidssteder tydelige holdepunkter i den blågrå natta. Det fremmede viser seg som et blekt, kjølig lys som beveger seg over kjente flater. Spilleren skal kunne følge sveipet, gjenkjenne den mulige kilden og se hvor en tett vegg bryter lyset.

![Fargeprøver for materialer, lokalfarger, natt og lyskilder](fargepalett.png)

## Palett

HEX-verdiene er sRGB-prøver. For materialene viser de fargefamilien under nøytralt lys. For himmel og lamper viser de ønsket uttrykk i bildet. Kalibrer lysstyrke, eksponering og fargetone i scenen.

| Farge | sRGB | Bruk |
|---|---|---|
| Ørkensand | `#C4A77D` | Grus, jord og støv. Dominerer terrenget. |
| Solbleket stucco | `#D8CBB0` | Fasader i Caliche og lyse arbeidsbygg. |
| Kalk og papir | `#E9E1CF` | Dinervegger, skjemaer, etiketter og notater. |
| Slitt asfalt | `#565B57` | Veier og parkering. Bruk gruskant og avvikende lysverdi ved avkjørsler. |
| Institusjonsgrønn | `#596B5B` | SARO-skap, dører og utstyr. |
| Bleket turkis | `#54817C` | Flis og lokale skilt ved Mesa Diner. |
| Slitt burgunder | `#843F3B` | Dinerens vinylbåser og små malte detaljer. |
| Valnøtt | `#6E3B28` | Slitt treverk på Alderete og i eldre interiører. |
| Dyp ørkennatt | `#131B24` | Mørk himmel og dype partier uten viktig navigasjonsinformasjon. |
| Blågrå natt | `#1D2D3D` | Visuelt mål for lesbar skygge ved dører, terrengkanter og dekning. |
| Varmt arbeidslys | `#E1AF69` | Vinduer, bordlamper, veranda og lokale arbeidsflater. |
| Natriumlys | `#E07A2B` | Enkelte gatelykter og lys på asfalt. |
| Kaldt søkelys | `#DCE5DF` | Hovedtone i fremmed avsøkning. |
| Kjølig høylys | `#D6F5F0` | Lyseste del av sveipet og kort refleks på metall eller støv. |

## Steder og tid på døgnet

| Sted | Farge og lys | Det spilleren må kunne lese |
|---|---|---|
| Caliche og Mesa Diner | Støvete sand og krem i gata. Turkis flis, burgunder og krom i dineren. Varmt lys ved inngangen i skumringen. | Døra fra parkeringsplassen og ganglinjen gjennom rommet. Behold formen på inngang og skilt når gatelyset er sterkt. |
| SARO | Krem, grått metall og institusjonsgrønt. Dempede lysstoffrør i arbeidsrom. Grønn eller ravfarget fosfor holder seg inne i CRT-flaten og nær konsollen. | Papir, måler, håndtak og utgang. En skjerm har en fast, synlig kilde. Et ytre sveip tegner seg over vindusrammer og vegger. |
| Alderete | Tørt gress, jord og valnøtt. Lokal varme ved verandaen, blågrått tun og et kort, kjølig sveip mot hus eller låve etter oppdragsregien. | Overgangen fra kjent lampe til avvik, siktlinjen til låven og veien tilbake til avkjørselen. |
| STATION 01 og åpen vei | Kjølige skygger og begrensede lysfelt fra lokale lamper eller bilen. Støv og dis viser dybde rundt en reell lyskilde. | Veikant, portåpning og forskjellen på åpen sikt og tett dekning. |

**Sen ettermiddag** gir varmt skrålys og tydelige terrengformer. **Skumring** flytter oppmerksomheten til vinduer og arbeidslamper. **Natt** lar lysfeltene ligge lokalt og gir en svak, kjølig lesbarhet i skyggen. **Daggry** løfter terrenget gradvis mens horisonten varmes. Kontroller spesielt minuttene etter solnedgang, når terrenget kan miste lesbarhet før nattlyset tar over.

## Lys som spor

- Varsler, CRT og fremmed lys skal kunne skilles med plassering, form og tidsforløp. Bruk tekst eller symbol i målere og notatbok der status har betydning. En kjølig farge alene kan ha flere forklaringer.
- La avsøkningen treffe verden. En karm skal tegne skygge, en tett vegg skal stanse direkte lys, og et åpent vindu skal slippe det inn. Hold kontrast ved dørkarmer, silhuetter og nærmeste skjul mens lyskjernen passerer.
- Bruk svak filmtekstur og mykt fall i de sterkeste høylysene. Prøv glød lokalt rundt sterke kilder. Behold en klar spillerhorisont og lesbare instrumenter. Prøv anamorfisk innramming bare i regisserte bilder der utsnittet gir plass til handlingen.

## Første Unreal-pass

1. Bruk det eksisterende lysoppsettet. Sammenlign fast kameraposisjon med spillerens frie blikk ved SARO-inngangen, Mesa Diner, Alderete og på veien. Sett lokale lyskilder og terrenglesbarhet før fargegradering.
2. Kjør samme utsnitt med og uten fargegradering. Start med dagens eksponering og prøv små endringer i metning, skygger og høylys, én om gangen. Behold samspillet mellom spillerens lysstyrke og scenens eksponering. Guidens EV100, hvitbalanse, tonekurve, bloom, korn og kromatiske avvik er referanser for utprøving. Se [eksisterende lyssynkronisering](../../../../unreal/Signal47/Source/Signal47/Private/S47Lighting.cpp).
3. Prøv «Signalet ved Alderete» med vanlig lys, aktivt vindussveip og blink ved låven. Kontroller notatet, et gyldig feltfoto med fri sikt og et bilde fra bak tett dekning. Spill ruten fra låven til avkjørselen. Test D02 mot bakgården og D03 via kjøkken/østgang med D01 sperret. Når V2 er på plass, prøv øvre etasje med T1 sperret og D07/T2 som alternativ. Kontroller faktiske åpninger, kollisjon og sikt. [Alderete-oppdraget](../FreeformForsteNatt/OPPDRAG_ALDERETE.md).
4. Gjenta de viktigste utsnittene ved spillerens normale og lavere lysstyrke. Sjekk at papir, døråpning og terrengkant kan leses i bevegelse før og under sveipet, og at lysforløpet kan forstås i gråtoner. Vurder nattbildet med korn og glød slått av og på.

Designet er gjennomgått mot [Toms 1980-tallsguide](1980s_scifi_new_mexico_unreal_guide.md) (referanse fra 17. november 2026; tallene der er utgangspunkt for utprøving, ikke fasit), prosjektets [samlede spilldesign](../../GAME_BIBLE.md) og [visuelle referansepalett](../../../DesignBible-2026-10-27/visuell-retning/VISUELL-BIBEL.md). Fargeprøvene er designmål. Unreal-pass og spilltest gjenstår.
