# Hive: romvesenenes felles hode

**Status:** Under arbeid. Bygget 25. november 2026 (HIVE-20261125), av som standard (`s47.alien.Hive 0`). Ikke bygget i motoren og ikke prøvd i spillet ennå. **Gjelder:** hvordan laget planlegger nettene sine i Freeform. **Sist kontrollert:** 25. november 2026.

Tom 25. november: romvesenene skal gå gjennom hendelsene og scenariene for alle ukene, legge en plan og handle etter den, «thinking like a mini-LLM alien hivemind», slik at spillet blir ulikt hver gang, men fortsatt følger avsløringen uke 1 til 4. Samme dag: Hive skal logge seg selv i spillet, kunne lære underveis, og radioarbeidet på SARO skal kunne svare på planen.

Hive bygger på [agendaen](ALIEN_AGENDA.md). Agendaen bestemmer fasen per uke. Hive bestemmer hva laget gjør hver natt innenfor fasen. Regelen står fast: spillet sier aldri hva noe er eller hva det vil.

## Hva det er

- Ingen språkmodell kjører i spillet. Hive er en planlegger med faste regler og et frø. Den skal kjennes som et hode, ikke være ett.
- Den lager ingenting nytt. Den velger blant det spillet allerede kan gjøre, og gjør de valgte tingene mer sannsynlige den natta.
- Den åpner ingen porter. Alle regler i systemene under gjelder som før: timer, nivåer, ventetid, farer per natt. En bortføring går bare gjennom `FS47Taken::Gate`.
- Samme frø og samme spillestil gir samme måned. Nytt frø eller ny spillestil gir en annen måned.

## Slik tenker den

1. **Lynne.** Ved start trekkes et lynne fra frøet: forsiktig, nysgjerrig og dristig, i en blanding. Som regel leder ett av dem.
2. **Minne.** Den husker hva spilleren gjør: om spilleren er på SARO eller ute, sitter besøk ut med lyset på, fotograferer, stirrer og jager, beholder originaler, går til spor, ringer Dale, svarer lysene og lytter på antennene. Den husker også hva den har vist, og hvor mye den tror den er blitt sett.
3. **Humør.** Hver natt får et humør fra lynnet og minnet. Blir laget sett og fotografert, blir det forsiktigere. Blir det jaget, blir det dristigere.
4. **Taktikk.** Ukens fase gir målene. Så velges én taktikk etter poeng:

| Taktikk | Når den velges |
|---|---|
| Se på avstand | Forsiktig lynne, tidlig i måneden |
| Arbeide på stasjonen | Spilleren holder seg på SARO, og i lytteruka |
| Arbeide ute på landet | Prøveuka, og når spilleren er ute |
| Lokke operatøren ut | Spilleren sitter inne med lyset på |
| Prøve operatøren | Dristig lynne, og en spiller som jager og fotograferer |
| Skjule sporene | De er sett for mye, eller de har nettopp tatt noen |
| Ta det som er beholdt | Uke 3 og 4 når originaler ligger på stasjonen |

5. **Nattplan.** To til seks handlinger, ordnet stille, hint og høydepunkt. Reglene:
   - Nivå høyst lik uka (1 til 4). En sjelden gang, høyst hver sjette natt, én handling ett nivå foran.
   - Aldri samme handling to netter på rad. Aldri en tom natt.
   - Høyst to tunge handlinger (nivå 3 og 4) og én fare i samme plan.
   - En rolig natt (rytmens egen) gir to små ting. Natta etter en bortføring holder laget seg lavt.
   - Minst én handling skal være der spilleren pleier å være.
   - Etter natt 30 er laget borte, og planen er tom.
6. **Ny plan i natta.** Skjer noe stort (bortføring, besøk holdt unna med lyset på, et bilde), tenker den om resten av natta. Høyst to ganger per natt.

Cryptidene er ikke lagets. Hive vet hvilke netter de er ute, holder seg unna stedet deres og flytter dem aldri.

## Slik virker planen i spillet

Planen blir en faktor på sjansen til hver handling, gjennom `S47AlienAgenda::EventWeight`. Den brukes allerede av rytmens sjanser per natt, direktørens valg og tittingen i byen.

| Handling | Faktor |
|---|---|
| Planlagt høydepunkt, hint, stille | 2,0 / 1,6 / 1,3 |
| Ingenting av planen har kommet innen kl. 01 | resten ganges med 1,4 |
| Spilleren fanget signalet til handlingen | ganges med 1,25 |
| To nivåer eller mer over uka | 0,75 |
| Planlagt eller vist i går, ikke planlagt i natt | 0,7 |
| Alt annet, og alt Hive ikke planlegger | 1 |

Faktoren er aldri 0 og aldri over 2,8. En fare får høyst 1,25.

## Katalogen

Katalogen lages av koden ved oppstart: rytmens 84 hendelser (fra `director.json`), scenariene A til N, Tafoya Flat, vogn 23, oppmerksomhetens sabotasje og besøk, og agendaens egne. I alt 106 handlinger. Det koden sier (system, fra hvilken natt, timer, sted, ventetid, sjanse) hentes derfra. Hives egen lesning står i tabellen `Notes` i `S47HiveCore.h`: nivå, hva handlingen er for, risiko for laget og virkning på spilleren.

Hive planlegger 66 av dem:

- **Nivå 1 (32), spor, lyder og fjerne lys:** extra_pulse, wrong_source, time_disagreement, duplicate_print, unsigned_telex, feeder_fault, s03_failure, roof_steps, empty_car, roomlight_return, phone_one_ring, printer_line, rack_click, radio_crackle, service_door_open, antenna_creak, fence_tap, night_hush, roof_tick, farm_lights, town_lights, sky_high, dogs_hush, phone_empty, array_burst, hood_warm, animals_flee, windmill_knock, school_swing, bay_door, grey_errand, unease.
- **Nivå 2 (17), glimt, dyr og bevis:** landing_trace, flyover, response_lights, quiet_zone, observer, peek, car_dies, clock_ahead, cattle_ring, carcass, horizon_figure, dish_lights, road_glimpse, truck_tracks, missing_person, cairn_stones, trough_birds.
- **Nivå 3 (14), en kropp nær og besøk:** service_presence, close_pass, feeder_presence, array_presence, door_visit, site_visit, field_visit, highway_ufo, cb_echo, hitchhiker, eyes_window, beam_figure, car_light, figure_near.
- **Nivå 4 (3), åpne operasjoner:** lit_room, landing, town_blackout.

Egne netter, kjent men ikke flyttet: lysdronene (dusk_orb), himmelformasjonen, scenariene A til H (antennekulene, ferista, arroyoen, skolegården, varden, vannkaret, fôrlageret, lysene som teller), Tafoya Flat, vogn 23, sabotasje, besøk på SARO, dronene ute, originalene og avreisen. Cryptidenes: Skyggemannen, sporet, pumpa, beleiringen, Red Hill og transportveien.

Ikke Hives: bortføringen selv, den store natta, ukesaken og verdens egne rariteter (humor, bobilen, kinofilmen, rom 6, AM-innringeren og lignende).

## Loggen

Én linje per natt, når natta begynner kl. 08:

```
S47: hive: night 16 (listener, mood bold): plan = [s03_failure (quiet), printer_line (hint), dish_lights (hint), door_visit (beat)] because [work the station; originals are kept at the station; the operator stays at the station]; also out: scen_cairn, pump
```

- `plan`: handlingene i rekkefølge, med rolle. `ahead` betyr ett nivå foran uka.
- `because`: taktikken først, så grunnene fra minnet.
- `also out`: scenarier som har sin natt uansett.
- `S47: hive: replan: ...` kommer når den tenker om i natta.
- `S47: hive: learned: the operator ignores road_glimpse (0.18 after 4), prefers dish_lights: shifting to it` kommer når den lærer noe.
- `S47: hive: night 16 (work the station): dish_lights: watched, door_visit: never came (cooldown)` oppsummerer natta som var.

## Journalen

Med Hive på skrives en journal per lagring til `Saved/S47Hive/game-<frø>.jsonl`. Én JSON-linje per ting:

| Linje | Innhold |
|---|---|
| `plan` | Natt, fase, humør, taktikk, handlinger, grunner, signaler, lynne og minne |
| `act` | En handling kom: time, sted, system, og om den var planlagt |
| `skip` | En planlagt handling kom ikke, med rytmens egen grunn |
| `outcome` | Hva spilleren gjorde den neste halvtimen på klokka |
| `emission` | Spilleren fanget, fulgte eller overså et signal |
| `learn` | Hive endret oppfatning |
| `night` | Nattas slutt: planlagt, kommet, minne |

Utfallene leses av det spillet allerede måler: fotograferte, svarte lysene, gikk nærmere, gikk inn, så lenge på det (oppmerksomheten steg), ringte Dale, slo på lyset, la merke til det, overså det. Var spilleren et annet sted, står det `unseen`, og da lærer Hive ingenting av det.

Fila er høyst 512 kB. Da blir den til `.old.jsonl`, og en ny begynner.

I F10 ligger gruppen «Hive journal»: nattas plan med det som er kommet og det som er på lufta, de siste nettene, humør og oppfatninger, og «tenk om nå».

## Læring i en gjennomspilling

- Hver handling og hver taktikk har et tall fra 0 (oversett) til 1 (virket). Det flyttes litt for hvert utfall.
- Etter tre forsøk teller tallet fullt. Under 0,25 sier Hive at spilleren overser handlingen. Over 0,7 at spilleren reagerer på den.
- Tallet flytter poengene til en handling med høyst 30 prosent og til en taktikk med høyst 0,12. Ukenivåene og alle sikkerhetsregler er harde grenser og kan ikke læres bort.
- `s47.alien.HiveLearn 0` slår av bruken. Oppfatningene logges fortsatt.

## Forbedring mellom versjoner

```sh
python3 unreal/Signal47/Tools/hive/hive_stats.py            # alle journaler den finner
python3 unreal/Signal47/Tools/hive/hive_stats.py --min 5 sti/til/journaler
```

Skriptet leser mange journaler og viser per handling: planlagt, kommet, hvorfor ikke, utfall og snittreaksjon. Det viser det samme per taktikk og per signaltype. Til slutt foreslår det endringer i grunntabellen, for eksempel ny verdi for `Attention`, eller at en handling planlegges ofte men aldri kommer. Skriptet endrer ingenting selv.

`unreal/Signal47/Tools/hive/harness/run.sh` spiller hele måneder uten motoren, med samme planlegger og samme hendelsesdata. `run.sh print 47 0` skriver ut en måned for frø 47 og spillestil 0 (hjemmesitter, vandrer, fotograf, skeptiker). Bruk den når tallene under justeres.

## Signaler

Tom 25. november: radioarbeidet på SARO skal svare på Hives plan. Mottakeren er CROSSTALK, se under.

- En planlagt handling kan lekke et radiosignal en halv til tre timer før den kommer. Spilleren kan fange det på mottakeren, og det kan lede til det som kommer.
- Signalet har natt, start og slutt på klokka, handling, peiling og avstand fra SARO, styrke 0 til 1, mønster og nivå. Mønsteret følger hva handlingen er for: kartlegging, prøve, lytting, henting eller lokking.

| Uke | Signalene |
|---|---|
| 1 | Svake (omtrent 0,2). Ingen brukbar peiling |
| 2 | Peiling kan tas (omtrent 0,45) |
| 3 | Hive svarer på spillerens egen lytting og sending: et forsiktig hode sender svakere, et annet tydeligere (omtrent 0,65) |
| 4 | Sterke og direkte (omtrent 0,9) |

- **Lokking:** et hode som lokker operatøren ut, sender et signal med vilje. Et dristig hode gjør det også av og til ellers. Det står som `a signal sent out to be found` i loggen.
- **Peilingen** går mot stedet fra 1947 oftere jo lenger ut i måneden, slik agendaen trekker sporene dit. Ellers er retningen frøets. Handlinger på selve stasjonen har ingen peiling.
- **Læring:** fanger og følger spilleren signalene, lokker Hive oftere med dem. Et fanget signal gjør handlingen litt mer sannsynlig.

For mottakeren:

```cpp
TArray<FS47HiveEmission> S47Hive::TonightEmissions();      // alt planen lekker i natt
TArray<FS47HiveEmission> S47Hive::EmissionsAt(double Clock); // det som er på lufta nå
void S47Hive::NoteEmission(int32 Slot, ES47HiveHeard Heard); // Caught, Followed eller Ignored
void S47Hive::NotePlayerSignal(bool bSending, double Points); // spillerens egen lytting og sending
```

Svarene er tomme når Hive er av, uten plan og når laget er borte. De er like ved hvert kall og etter Fortsett.

### CROSSTALK på mottakeren

Bygd 25. november (`S47Crosstalk.h`, `S47Crosstalk.cpp`). Ingen ny mekanikk: signalet er en uplanlagt bærebølge i TUNE-zoomen, forbi kortets vindu på motsatt side av nabostasjonen. Det høres på monitoren når båndet når det, og Toms søkelyd vokser når FREQUENCY-hjulet nærmer seg.

| Uke | Spilleren ser og hører |
|---|---|
| 1 | Svakt. `CROSSTALK, no bearing`. Fem sekunder på hjulet for å fange det |
| 2 | Fanget gir peiling: en blyantsirkel fra SARO på kartet (give or take 25) |
| 3 | Svarer på lyttingen (`NotePlayerSignal`): et forsiktig hode glir noen kHz unna, ellers taster det dobbelt så fort og høyere. Sirkel 15 |
| 4 | Sterkt. Monitorhøyttaleren i kontrollrommet taster det også utenfor mottakersiden. Sirkel 8 |

- **Fange:** hold FREQUENCY innenfor 2,5 kHz på TUNE i noen sekunder. Det gir en feltnote på monitorspolen (`CROSSTALK, 23:41 MST ...`), `Caught` til Hive og ett poeng hos Dr. Ward (som et FAINT-bilde), høyst to i uka fra CROSSTALK. Ingen betaling.
- **Følge:** kjør ut til sirkelen (260 m) mens vinduet er åpent (til to timer etter at handlingen skulle komme) og vær der når handlingen kommer. Et lokkesignal teller ved ankomst. Da `Followed`.
- **La passere:** på lufta mens spilleren er på stasjonen, og ikke fanget. Da `Ignored`.
- **Mønster:** kartlegging tre langsomme stigende toner, prøve korte par, lytting én lang tone og så ingenting, henting raske fallende rekker på fem, lokking et rent slag hvert sekund.
- **Peiling mot ekte sted:** spillets side melder hvor scenariene står i natt (`S47Hive::SetActPlace`: kvegristen, skolegården, beleiringen, pumpa, Red Hill, graderingen, røysa, CE-5). Da peker signalet dit, før sporets trekk og frøets retning.
- **Dale:** fire nye korte replikker, én gang hver: første fangst, første peiling, første lokkesignal, fulgt ut. De mangler opptak (VOICE LATER).
- Bryter `s47.signal.Crosstalk` (1). Gjør ingenting så lenge `s47.alien.Hive` er 0. Ingenting nytt lagres: det som ble hørt ligger i Hives plan, fangsten er en feltnote.

## Brytere

| Bryter | Hva den gjør |
|---|---|
| `s47.alien.Hive` | 1 Hive planlegger og mater planen inn. 0 (nå) alt nøyaktig som før. Krever `s47.alien.Agenda 1` |
| `s47.alien.HiveSeed` | 0 bruker spillets frø. Et annet tall gir det hodet, for prøving. Leses når et spill starter |
| `s47.alien.HiveJournal` | 1 skriver journalfila når Hive er på |
| `s47.alien.HiveLearn` | 1 lar oppfatningene flytte poengene |

## Tall Tom kan justere

Alle står øverst i `S47HiveCore.h`:

- `BoostBeat`, `BoostHint`, `BoostQuiet`, `Urgent`, `HoldOver`, `Rest`: faktorene i tabellen over.
- `ForeshadowBase`, `ForeshadowBold`, `ForeshadowGap`: hvor ofte noe kommer ett nivå foran.
- `HeavyMax`, `DangerPlanMax`: hvor tung en natt kan være.
- `Goals`: hva hver fase er ute etter. `TacticBase`: hvor mye hver taktikk er verdt per fase.
- `MoodTurn`, `AgainK`: hvor mye humøret svinger, og hvor fort en brukt handling blir mindre ønsket.
- `LearnRate`, `LearnK`, `TacticLearnK`: hvor fort og hvor mye den lærer.
- `EmitChance`, `EmitStrength`, `LureBold`, `LureBoldChance`: signalene.
- `Notes`: nivå, hensikt, risiko og virkning for hver handling.

## Lagring

Hodet og nattas plan ligger i en valgfri blokk `hive` i lagringen. En eldre lagring uten blokka får et nytt hode fra lagringens frø. Med `s47.alien.Hive 0` skrives ingenting.

## Prøvd uten motor

Planleggeren er vanlig C++ uten motortyper, så den er kjørt i konsoll: 240 måneder (60 frø, fire spillestiler).

- Alle regler holdt hver natt: nivå, antall, ingen gjentakelse, tomt etter natt 30, faktorer innenfor grensene.
- Samme frø og samme spill ga samme måned hver gang.
- 88 prosent av de planlagte handlingene er ulike mellom to frø, og 79 prosent mellom to spillestiler med samme frø.
- En måned bruker i snitt 54 ulike handlinger, 3,6 planlagte per natt.
- Nattas høyeste nivå er i snitt 1,05, 1,82, 2,35 og 2,97 for uke 1 til 4.
- I uke 3 får hjemmesitteren flere handlinger på stasjonen enn vandreren i alle 60 frø.

Selvtesten i spillet (`S47Hive::SelfTest`) holder de samme punktene for ti frø, pluss lagring, journal, signaler og bryteren av. Den er ikke kjørt i motoren ennå.

## Det som gjenstår

- Bygg, selvtest i motoren og 30-natters-beviset med Hive på. Først da kan bryteren stå på som standard.
- Scenarienes netter flyttes ikke av Hive. De følger frøet som før, og Hive planlegger rundt dem.
- Figurvalget (hvem som leder natta, `S47AlienKinds::NightLean`), sabotasjens mål og Tafoya Flat og vogn 23 styres ikke av Hive ennå.
- En handling som kommer uten å gå gjennom rytmens startlogg, ses ikke av Hive.
- Flere handlinger tett etter hverandre deler de samme utfallssignalene.
- Signalenes peiling peker ikke mot handlingens eget sted før systemet har valgt det. Mottakeren er ikke bygget.
- Journalen trenger ekte spilling før `hive_stats.py` kan foreslå noe.
