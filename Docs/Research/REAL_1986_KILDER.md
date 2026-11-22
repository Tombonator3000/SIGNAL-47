# KILDER: ekte 1986 som nyheter (REAL-1986-20261108)

Offentlige fakta bak nyhetene i 1420-bulletinene (`S47NightLine.cpp`, `NEWS`), avisens ledninger (`S47LedgerText.cpp`) og datovinduene (`S47LedgerText::Real1986`). Skrevet fra allment kjent historie; **ikke slått opp på nett i denne økta (ingen nettbruk)**. Datoene bør kontrolleres mot en oppslagskilde før salg. Ingen personnavn, sitater, varemerker eller opptak brukes; bare hendelsene.

| Hendelse | Faktum som brukes | Vindu i spillet (måned*100+dag) | Kilde å kontrollere mot |
|---|---|---|---|
| Tsjernobyl | Ulykken 26. april; Sovjetunionen bekreftet den 28. april; Sverige målte økt stråling samme dag; føderale amerikanske myndigheter sa at det ikke var fare her; evakuering rundt anlegget i begynnelsen av mai | fra 428 (aldri før) | IAEA-/UNSCEAR-oppsummeringer; datidens avisarkiv (Library of Congress, Chronicling America når året er dekket) |
| Halleys komet | Nærmest sola 9. februar, nærmest jorda ca. 11. april (ca. 63 millioner km, ca. 39 millioner miles), lav i sør før daggry; sonden Giotto passerte 14. mars | 101 til 531 | NASA/JPL, International Halley Watch |
| Libya | Amerikanske flyangrep natt til 15. april som svar på bomben mot en nattklubb i Vest-Berlin 5. april; skjerpet sikkerhet på flyplasser etterpå | fra 415 | Offentlige amerikanske kilder (Department of State, Office of the Historian) |
| Challenger | Romferga brøt sammen etter oppskyting 28. januar med sju om bord; flåten på bakken; granskingskommisjonen la fram rapporten 9. juni | fra 128; kommisjon «arbeider» til 608, «har lagt fram rapport» fra 609 | NASA History Office, kommisjonens rapport (offentlig) |
| Hands Across America | Menneskekjede for sultne og hjemløse søndag 25. mai; ruten krysset New Mexico | «kommer» 401 til 524, «i dag» 525, ingenting etterpå | Datidens avisarkiv |
| Bensinpris | Vanlig bensin i gjennomsnitt omkring 90 cent per gallon, kraftig ned fra året før (oljeprisfall) | uten vindu | U.S. Energy Information Administration, historiske priser |
| Lokalt vær | Fra spillets eget vær (`S47Weather`), samme dag som avisen og himmelen har | alltid | spillets kilde |

## Regler i koden
- Bulletinen leses 22:00 og 24:00 (`Hour` 22 og 24) i Freeform, tre linjer: kall, ett punkt (rullerer etter frø og natt), værlinje.
- Hvert punkt har eget vindu, og teksten må i tillegg bestå `S47LedgerText::RealSayable` (samme port som avisen og radioen).
- Alle datoer er skrevet med bokstaver (tallet 47 kommer aldri i lufta). Ingen nye lydfiler; linjene er teksting som andre uinnspilte radiolinjer.
- cvar `s47.news.Real1986`: 1 (standard) på, 0 ingen bulletiner og ingen av avisens ledninger om ekte hendelser, heller ikke de eldre om komet, Libya og skyttel.
- TV: ingen nyhetssending finnes i spillet (kontorets og motellets TV har ikke nyhetstekst), så ingenting er lagt dit.
