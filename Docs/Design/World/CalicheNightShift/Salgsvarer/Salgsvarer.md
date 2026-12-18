# Salgsvarer ved Caliche Motor Service

1986-butikken selger småvarer fra Caliche og omegn. Emballasjen bruker to- og trefarget trykk, enkle illustrasjoner, bretteklaffer og korte varetekster. På nært hold skal man kunne skille en myk peanøttpose fra en kjekseske og se forskjell på aluminium, stål, papir og blisterplast.

| Vare | Kjennetegn i spillet |
| --- | --- |
| Caliche Cola | 12-unse aluminiumsboks med inntrukket lokk, valset kant og ringtrekk |
| Mesa Chile Crackers | Sennepsgul stående eske med chilimotiv og synlige endeklaffer |
| Caliche AA Batteries | Blå pappbakside og to synlige celler under formet plast |
| Road Atlas, 1986 | Brettet kartbok med papirkanter, omslag og rygg |
| County Work Gloves | To brettede arbeidshansker med fingre og magebånd |
| SAE 30 Motor Oil | Rund kvartboks i stål med fals og presset lokk |
| Lamp Fuse | Lav kartong med bretteklaffer |
| Mesa Post Cards | Postkortbunke med trykt toppkort og papirbånd |
| Cooling Hose Tape | Rull med gjennomgående hull og synlig pappkjerne |
| Mesa Salted Peanuts | Utbulende pose med pressede endesømmer |
| Flash Light Bulb | Liten høy kartong med bretteklaffer |
| Tennplugg | Red Mesa blisterpakning med gjenger, sekskant og riflet porselen |
| Appelsinbrus | High Sun-boks med sitrusmotiv, ringtrekk og valset kant |
| Tyggegummi | Luna-peppermynte med brettede ender og foliestikker |
| Solsikkefrø | Basin-pose med avlange frø på etiketten og pressede sømmer |

Cola, chilikjeks og AA-batterier bruker samme mål og modell i lagerbingen, hånda, salgshylla og ved kassa. De andre varene dukker opp på sine kundekvitteringer. Kaffekoppen beholder sin egen eksisterende modell.

Modellene kan eksporteres på nytt med [prepare_goods.py](../../../../../unreal/Signal47/Tools/calicheservice/prepare_goods.py). [Importen](../../../../../unreal/Signal47/Tools/calicheservice/import_goods.py) bygger Unreal-materialene og etikettarket fra [paint_packages.py](../../../../../unreal/Signal47/Tools/fx/paint_packages.py). Bruk samme eksportmappe i `S47_CALICHE_GOODS_FBX`.

På pakkekjøringen ble begge 1986-etikettene lest fra samme kameravinkel i D302 og D303. Kasseprøven fulgte batterier og kjeks fra disken til posen og en kvittering på 3,69 dollar. Påfyllingsprøven hentet en boks fra lageret, avviste feil hyllerad og satte den på colahylla. [Bilder fra spillprøven](D302-D303-for-og-etter.jpg).

[Se cola, kjeks og batterier i nærbilder fra den lokale installasjonen](D303-naerbilder.jpg).

## Sortiment og vareflyt i D304

Fire nye linjer kommer i vanlige kundekurver. Sortimentet roterer mellom vaktene på de ordinære kundebesøkene. Pris, form og dimensjoner kommer fra én typet katalog med 16 salgsvarer inkludert kaffe. Tre varetyper har fysisk lagerbeholdning. Varelinja fører produkt og pakkestatus. Poseanimasjonen har egne tilstander for vare på båndet, løft og vare i posen. Salget i fylkets samspill bruker de samme varelinjene.

Fire vareoppslag ble samlet til én katalog. Lagerhylle og reserve bruker samme beholdningsmodell, og den gamle etikettgeneratoren er fjernet. Målt fra første vareoppslag til lagerets telling gikk front- og reservetransaksjonene fra 108 til 69 ikke-tomme kodelinjer inkludert tre lagerhjelpere som ligger i headeren og fra 32 til 24 beslutningspunkter. Tellingen inkluderer løkker, vilkår, switch-alternativer og kortslutningsoperatorer. Modellen for selve lagerregnskapet og kassa har egne prøver i eksisterende Unreal-harness.

Begge spillere må bruke D304 for å kunne håndtere alle de nye varene i samspill.

[Forsider og baksideetiketter for de fire nye varene](D304-etikettark.jpg).

I Linux-pakken ble peppermyntetyggegummien skannet ved kassa i natt 5. Lagerprøven korrigerte varetellingen, avviste feil hylle og plasserte varen på riktig hylle. Vert og gjest delte samme kvittering på 2,90 dollar i samspillprøven. Selvtesten besøkte de fire nye varetypene og kontrollerte pris og enkeltføring.

[Detaljpasset på reolene, vareemballasjen og det takløse romkartet](../Reoldetaljer/README.md) viser hvordan varene og inventaret står i Unreal.
