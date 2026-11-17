# Lynfeltet: Tafoya Flat (STRIKE-FIELD-20261116)

**Status:** Kode bak flagget `-S47StrikeField`, ikke sett i spillet ennå · **Gjelder:** Freeform-landet vest for cairnet · **Sist kontrollert:** 16. november 2026

Tom bestilte 16. november «et område i spillet inspirert av The Lightning Field, New Mexico, et område som lyn slår ned i større skala i et begrenset område; i stedet for stålpinner i bakken så er det bare noe som gjør at det skjer der».

## Referanse

Toms to bilder (samme fotografi av kunstverket, tatt i en storm):

- [stort bilde](/home/tom/.claude/uploads/7cade571-e740-4979-96d7-5de799f2f42c/30addb8a-image.jpg)
- [lite bilde](/home/tom/.claude/uploads/7cade571-e740-4979-96d7-5de799f2f42c/cf3d1dfe-image.jpg)

**Lånt:** den flate høysletta med sagebrush helt ut til en lav, mørk horisont; tunge blåsvarte skyer lavt over ett avgrenset sted mens himmelen lenger unna er lysere; lyn som slår ned gang på gang i samme felt; et forgreinet, fiolett-hvitt lyn som går helt ned i bakken.

**Ikke lånt:** stålstengene i rutenett, kunstverkets navn, kunstnerens navn, hytta og besøksordningen. I spillet står det ingenting i feltet. Det er bare bakken. Hva som trekker lynet dit, sier spillet aldri.

## Stedet

**Tafoya Flat**, den gamle Tafoya-teigen (en nedlagt ranchteig) på den flate sletta vest for cairnet og sør for Esperanza-gruva. Feltet er et rektangel på ca. 0,9 × 1,4 km i road-local-koordinater X −2150..−1250, Z −250..1150, midt i (−1700, 450). Det er målt mot relieff-tabellen: høydeforskjellen er under 4 m innenfor hver 125-meters rute, og ingen ås står inne i det. Det ligger ca. 1,8 km fra SARO (24, −300) og ca. 2,5 km fra Caliche. Stedet nås med bil over åpent land og til fots. En gammel portstolpe med en skrått hengende grind og et blikkskilt står på østkanten (−1235, 450), der en tenkt grusvei fra cairnet kommer inn. Stedet har kartmerke («Tafoya Flat») fra start når flagget er på.

## Fenomenet

- **Stormene samler seg her.** En planlegger (`S47StrikeField::Plan`, ren funksjon) gir hver dag 0 til 2 stormer over feltet, de fleste på ettermiddagen og kvelden. Spillklokka går 15 til 26 ganger fortere enn spillerens, så en storm er planlagt i spilltid (en halv til tre kvarter oppbygging, en til halvannen time med nedslag, en halvtime der den drar) og blir noen minutter ved bordet. Vanlig vær andre steder gir sjelden lyn ned i bakken. Planleggeren plasserer aldri et nedslag nærmere SARO eller Caliche enn 1,2 km (selvtest).
- **Oppbygging:** en mørk, blåsvart skycelle står over feltet sett på avstand (spillets byge-kort, `FS47Sky::Strike`), og nær feltet tetner dekket over spilleren. Vinden øker og snur inn mot feltet (`S47Weather::FNow` via `FS47StrikeField::AddWeather`), og et par nedslag kommer allerede nå. En toast sier at en storm bygger seg opp over Tafoya Flat.
- **Toppen:** lyn slår ned i serier, 3 til 7 nedslag med under tre sekunders mellomrom, så 15 til 40 sekunders pause (spillerens sekunder). Nesten alle nedslag lander inne i feltet, et par prosent like utenfor kanten. Det regner i feltet.
- **Hvert nedslag:** en egen prosedyral lynkanal (forgreinet segmentmesh av sylindre med emissivt, ulyst materiale), et kort, sterkt punktlys ved foten og et mykere høyt oppe, et lysblink på himmelkuppelen mot nedslaget (`FS47Sky::Flash`), og torden etter `avstand / 343 m/s`. Nær (under ~250 m) også et skarpt smell før rullen.
- **Mellom stormene:** ingenting synlig. Instrumentene merker det: geigertelleren tikker litt over bakgrunnen, walkie og CB skurrer, kompassnåla vingler, og det står svidde flekker og fulguritter igjen etter nedslagene.

## Bevis og feltarbeid

- **Fulguritter:** omtrent hvert tredje nedslag legger igjen et lynrør av smeltet sand. Det står som en liten glassaktig rørstump der det slo ned, og spilleren får en tanke når hen er nær. Prøvesettets tast tar den (ny spor-type «strike»: «fused sand from a strike», deretter «scorched brush from a strike»). Magnetometeret vingler i feltet. TEST LAB-benken i østfløyen og Dr. Ward leser den som en måling, aldri som et svar.
- **Svidde flekker** i sagebrushen der det slo ned.
- **Foto:** kameraet kjenner igjen et nedslag mens det lyser (hele lynet på avstand, foten nært: gruppe `strike`, 18 dollar) og en fulguritt innen 30 m (`fulgurite`, 12 dollar) etter de vanlige fotoreglene.
- **Kilde:** et nedslag innen 900 m av spilleren, et nært nedslag eller en fulguritt i glass gjør feltet til en kilde i kilderegisteret (`FS47FieldSources`, kind `strike_field`), med lenker (`light`, `trace`). Bilder lenkes gjennom fotoreglene som før, slik at det kan bli en sak.

## Fare og spenning

Toms regel: spenning og skummelt slår faste regler. Feltet er farlig under storm, men aldri urettferdig.

1. **Varsel:** inne i feltet under oppbygging en tanke («My hair is standing up.»), en summing som stiger, og kompasset som går rundt.
2. **Nært nedslag:** under storm trekker feltet ett nedslag mot den som står i det til fots. Håret kommer etter 3 s, summingen etter 7 s. Først etter begge varslene, og tidligst 13 s ute i det, kan et nedslag komme innen 18 m. Det gir hvitt blink (ikke med «calm flashes»), risting, smell, øresus og et varsel. Halvparten av gangene er lommelykta og walkien døde til neste morgen klokka 08.
3. **Bilen er trygg** (Faraday): i bilen blir det bare blink og smell, aldri skade.
4. **Ikke død:** spillet har ingen helse, og lynet dreper ikke. Etter et nært nedslag begynner varslene på nytt før det neste.

## Lagring

Stormens tilstand lagres som `strike` i Freeform-lagringen. Dagens plan beregnes fra seed og dag og lagres ikke. En tvunget storm lagres med start og lengder. Ellers lagres fulgurittene (stående eller tatt), de svidde flekkene, antall nedslag, utstyr som er dødt og til når, og kilden. Faren lagres ikke: etter lasting starter varslene på nytt.

## Flagg og prøver

- `-S47StrikeField` skrur alt på (av som standard, til Tom har sett det).
- `-S47Freeform -S47StrikeField -S47StrikeFieldTest`: reiser til feltet, tvinger en storm, tar bilder av nedslag på avstand og nært, finner og tar en fulguritt, lagrer og laster, og logger PASS/FAIL.
- Selvtest (`S47StrikeField::SelfTest`): frekvens i feltet mot utenfor, aldri over SARO eller byen, torden-forsinkelse etter avstand, varsel før skade, lagring rundt.

## Stand-ins

Lyd: torden er spillets syntetiske `US47Audio::Thunder`. Smellet nær er et nytt syntetisk støysmell med `Boom` under, summingen er båndpasset støy og en sagtann på 120 Hz, og øresuset er `Beep`. Det finnes ingen innspilte lyd for dette. Grafikk: lynkanalen er motorens sylindre med eksportens additive, ulyste materiale. Fulguritten er en kort, skjev sylinder, de svidde flekkene er flate mørke skiver, og porten er stolper og en blikkplate. Alle trenger ekte modeller senere. CB-en i bilen skurrer ikke ennå; bare walkien gjør det.
