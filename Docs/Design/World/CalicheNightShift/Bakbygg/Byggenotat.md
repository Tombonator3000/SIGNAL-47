# Caliche Motor Service med innvendig bakbygg

Prosjektert ombygging med utgangspunkt i originalbutikken og verkstedet i installert D300, commit `f3524f3ab`. Tom markerte hoveddøra med gult og sidebygget som skal flyttes med rødt. [Plantegning](01-plantegning.png) · [Plassering på D300-bildet og fasadeskisse](02-plassering-og-fasade.png) · [D300-kontrollen](../Originalbutikk/D300-snittkontroll.md).

## Fotavtrykk og fasade

Bakbygget tar om lag 21,8 × 7,4 m langs vestveggen under samme to taklinjer som den opprinnelige stasjonen. Dagens sidebygg med forbindelse foran verkstedet flyttes bak verkstedet. Dagens separate WC-fløy inngår i den nye sammenhengende planløsningen. Butikkfronten, glassdøra, pumpene, verkstedporten og bilheisen danner utgangspunktet. Fjern passasjeveggen foran porten. Hold hele portens åpning på 3,60 m fri fram til forplassen. Varelevering går på nordsiden, i egen kjøresone utenfor portens innkjøring.

| Del | Gulvkote | Overkant takflate | Overkant takkant | Fasade og innside |
|---|---:|---:|---:|---|
| Bak butikken | +5,446 m | +9,073 m | +9,393 m | Viderefør butikkens puss, gesims, takbeslag og sokkel. Trepanel, varmt lys og sjakkrutegulv fortsetter fram til WC-gangen. WC har vaskbare flater. |
| Bak verkstedet | +6,158 m | +10,503 m | +10,823 m | Viderefør verkstedets malte blokk, gesims og takbeslag. Pusset betonggulv i delelageret. |

Takkotene kommer fra `gas_station.py` i stasjonens originale modellkilde. Bruk dem som prosjekteringsgrunnlag og snapp nye kanter til den importerte modellen før eksport. Taktrinnet ligger i samme akse som dagens skille mellom butikk og verksted, både i plan og høyde. Mål terrenget langs hele vestveggen. Ny sokkel går ned til terrenget, med fundament under også ved laveste terrengpunkt. Varemottaket får et plant repos og en terrengtilpasset rampe.

## Rom og daglig bruk

| Sone | Bruk og tilgang |
|---|---|
| Salgsgulv | Hovedinngangen der pila peker. Fra inngangen er det lesbar skilting til kassa og WC. Begge WC nås langs ganglinjen på kundesiden. Flytt bare vestveggens møbler som treffer dør 01 og 04. Kontroller kjøledørenes slag, reolender og klaring rundt fryseren. |
| WC 1 og 2 | Egen vask, klosett og lås i hvert rom. Begge dører åpner fra en innvendig gang. Ulik plassering av dørene og innvendige armaturer hindrer direkte innsyn fra salgsgulvet når en dør åpner. Renhold og rørtilkomst ligger bak WC-ene, med adgang fra personalområdet. |
| Butikklager | Tell og plukk fra reoler. Hold et fritt felt ved vareinngangen. Bær eller trill varene gjennom dør 04 direkte til salgsgulvet. Mottak, lager og butikk skal kunne brukes i samme sekvens uten å låse opp en ny vei. |
| Verksted og delelager | Bilheis og arbeidsbenk i verkstedet. Dekk og deler på bakre lager, med direkte dør på verkstedets gulvkote. En kort trapp til butikklageret gir betjenten en runde gjennom bygget. En tett reol i delelageret bryter diagonalsikten mellom åpningene. Siktbrudd og passasjebredde prøves med reolene på plass. |

## Åpninger

Målene gjelder fri prosjektert åpning. Nye vegger hjørne til hjørne tegnes som ca. 0,20 m yttervegg og 0,12–0,18 m innvendig skillevegg. Sjekk stendere, karm og faktiske dørblad i gråboks.

| Merke | Forbindelse | Bredde × høyde | Slag og tilgang |
|---|---|---|---|
| Gul | Forplass ↔ salgsgulv | Behold originalåpning, omtrent 1,10 × 2,20 m | Behold eksisterende dørmodell og kontroller slaget ved kassa. |
| 01 | Salgsgulv ↔ WC-gang | 1,25 × 2,10 m | Inn i gangen, hengsel mot sør. Fritt for kunder. |
| 02 og 03 | WC-gang ↔ hvert WC | 0,95 × 2,10 m | Inn i hvert rom. Lås fra innsiden. Behold fri gulvplass ved vask og WC. |
| 04 | Salgsgulv ↔ butikklager | 1,35 × 2,10 m | Inn i lageret. Begge retninger for betjenten. Ingen terskel eller trinn. |
| 05 | Butikklager ↔ varegård | 1,50 × 2,20 m | Ut mot et plant repos. Inn via vareadgang. Betjenten kan åpne fra innsiden uten nøkkel. |
| 06 | Butikklager ↔ delelager | 1,20 m fri bredde, 2,10 m fri høyde | Åpen personalpassasje. Ca. 0,71 m høydeforskjell tas med fire opptrinn à ca. 0,178 m og plant repos i begge ender. |
| 07 | Verksted ↔ delelager | 1,25 × 2,10 m | Inn i delelageret. Hengsles mot sør. Samme gulv gjennom åpningen. |
| Original trapp | Salgsgulv ↔ verksted | Behold originalåpning, omtrent 0,90 m bred | Behold aktuell trappeforbindelse. Kontroller dørblad og repos med åpning begge veier. |
| Verkstedport | Forplass ↔ verksted | Original 3,60 × 3,10 m | Rulleport. Marker full innkjøringsbredde også utenfor portbladet. |

Plankoordinater i tegningen er lokale meter. Nullpunktet er østre, søndre ytterhjørne av butikken, omtrent `X 7983,05 / Z 2065,95`. Høyre er nord, ned er vest. Dørsenter i disse aksene (nord, vest) er gul (1,25, 0), 01 (2,42, 10,05), 02 (1,78, 12,35), 03 (4,62, 12,35), 04 (9,86, 10,05), 05 (10,12, 17,45), 06 (11,82, 15,14) og 07 (18,57, 10,05). Målene er prosjekterte. Bruk originale dør- og portankre der disse beholdes.

## Sjekk før ferdig modell

- Prøv runden fra hoveddøra til hvert WC og tilbake til kassa. Sjekk dørslag, innsyn, kø og sikten fra betjentens plass.
- Trill en vare fra repos inn på lageret og gjennom dør 04 til alle tre aktive vareradene. Hold dørslag og rommet mellom reolene fri også med leveranse på gulvet.
- Med hoveddøra sperret går betjenten via 04 og 05 ut til gården. Med originaltrappa sperret går betjenten fra verkstedet via 07 og 06 til butikklageret. Begge har egen trasé i planen. Gjenta i motsatt retning med normale dørtilstander. Prøv lukket varedør mot jegerens rutekart og faktisk bevegelse.
- Kontroller verkstedets innkjøring med bilens bredde og overheng. Tegnet kjøresone og vareplass angir hvor de skal ligge. Varebilens svingradius, sikten rundt hjørnet og terrengfallet inn på reposet må sjekkes i gråboksen. Deretter ta samme bilde fra spillet med tak av og på, og kontroller gesims, sokkel og interiør mot denne planen.

Arbeidsmåten følger prosjektbibliotekets `spillbare-bygg` og `spillverden-realisme`. Dette er byggegrunnlag med foreslåtte mål, fremstilt over eksisterende spillbilde. D301 bygger forbindelsene i denne planen. Plasseringen av WC-døra ved salgsgulvet er justert for eksisterende fryser og kjølere, med 1,00 m åpning. Det frittstående kjøleskapet står nå ved enden av varehylla. Den installerte stasjonen bruker originalpumpene og originaltaket over pumpene. [Fasadene i installert D301](D301-fasader.jpg) · [Rom sett ovenfra i D301](D301-ovenfra.png). Dagslysbildene bruker justert kameraeksponering. Ovenfrabildet bruker et horisontalt kamerasnitt.

[Inventarkontroll av installert D301](Inventarkontroll-D301/Inventarkontroll.md) dokumenterer kundetavla, lagerkarmen, colaboksene og sikten forbi kjøleskapet.

D302 retter de fire plasseringene fra inventarkontrollen. Kundetavla er på sørveggen over brødhylla, med samme plakatvalg. Kjøleskapet står ved nordveggen. Søppelbøtta er flyttet bak kassa med sitt brukspunkt. Lagerdøra har fått fri karm, og den gjenværende varehylla har egen gavl. Colaboksenes fotpunkt, hyllemerke og tellepunkt følger samme rad. [Bilder før og etter](Inventarkontroll-D302/01-for-og-etter.jpg).

## D305 · Samme stasjon i SARO og Night Shift

Freeform bruker det samme bakbygget og de samme døråpningene, med rådende SARO-pumpe på øya. De indre dørene til bakbygget og armaturene på begge WC kan brukes på vanlig måte. Night Shift bruker SAROs ferdige fjell, vegetasjon, terreng og utelys med nattvaktens egen klokke. Observatøren på de to første skiftene vises som to øyne på den andre siden av veien. Øynene slukkes når spilleren kommer nær. Senere møter ved søppelkassa følger sin egen hendelse.

[Bilde av WC-gangen i SARO](D305-SARO-WC-gang.png) · [Gate og terreng i Night Shift](D305-Night-Shift-oye-over-veien.png).
