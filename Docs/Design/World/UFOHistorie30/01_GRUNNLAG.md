# 01 Grunnlag: det spillet har i dag

**Status:** Referanse. **Gjelder:** hva historien over 30 netter kan bygge på. **Sist kontrollert:** 27. november 2026, koden på `claude/freeform-20261112` (e6003d51d).

Bare lest. Ingenting er bygget eller kjørt. Stier: `H/` = `unreal/Signal47/Source/Signal47/Public/`, `P/` = `.../Private/`, `C/` = `unreal/Signal47/Content/`. Merkene står i [README](README.md#merking). Linjetall merket «via SA» er hentet fra `~/scratch-bm/story-analysis-20261127/STORY_ANALYSE.md` (commit 2861cf60e) og ikke kontrollert på nytt her.

## 1. Kildene som er lest

| Kilde | Hva den gir |
|---|---|
| [DECISIONS](../../../Active/DECISIONS.md) 27. nov og bakover | Toms svar på skrekkflyten, tiers, bortføringsregler, ukesaker, 47 |
| [TODO](../../../Active/TODO.md) TOM-1127-01–20, PLAY-1126-01–14, PLAY-1127-A–D | Hva som svikter i spill nå |
| [GAME_BIBLE](../../GAME_BIBLE.md) | Premisser, bortføringsregler, steder. **Merk:** den sier «spilleren er Reyes» (l. 27). Det er Story-tid. I Freeform er Reyes forgjengeren |
| [ALIEN_AGENDA](../ALIEN_AGENDA.md), [HIVE](../HIVE.md) | Laget, rollene, ukefasene, CROSSTALK |
| [AlienAI/ALIENPROFILER](../AlienAI/ALIENPROFILER.md), [ANALYSE](../AlienAI/ANALYSE.md) | Profilkort N/A/F/U per figur |
| [ALIEN_SCENARIOS_20261121](../../Freeform/ALIEN_SCENARIOS_20261121.md) | Ett scenario per vesen, A–N |
| [SkrekkOgUro](../SkrekkOgUro/ANALYSE_OG_FORSLAG.md), [SCENEFORSLAG](../SkrekkOgUro/SCENEFORSLAG.md) | Uro og sterke øyeblikk langs vakta |
| [UKESAKER](../../../Research/Gameplay/UKESAKER_2026-11-09.md) | Skjulet beat for beat, forslag til uke 2–4 |
| FORSLAG (`~/scratch-bm/horror-flow-20261127/FORSLAG.md`) | Spenningsregissøren, 30-nattertabellen, finalen |
| STORY_ANALYSE (`~/scratch-bm/story-analysis-20261127/`) | Oppsett uten innfrielse, tiltak T1–T17 |
| AlienDossierSketches, AlienEncounterConcepts, ShadowMan | Figurskisser og Tripo-modeller |

## 2. Premisset slik spilleren møter det

- Våren 1986. Spilleren er ny nattoperatør ved SARO, et radioobservatorium utenfor Caliche, New Mexico. Forgjengeren Reyes er borte siden morgenen 14. april. Dr. Ward vurderer stasjonen etter 30 dager [K, via SA: `P/S47PredecessorText.cpp:568–580`, `H/S47Predecessor.h:56`].
- Ward: «You were the fourth to read it and the first to sign» [K, via SA: `P/S47PredecessorText.cpp:253–255`].
- Mara Ortiz, tekniker på distriktets vogn 23, ble sendt ut natta 13. april (arket sier NIGHT OF 04/13/86) «AUTH: WARD», «TO: CALICHE, THEN SARO», «back by 6» [K: `P/S47PredecessorText.cpp:70–72`]. Tripptelleren viser 38,2: fra distriktsgården til pumpene i Caliche og ikke en mil til. Vogna står på flaten ni mil lenger ut [K: `:74–76`]. Søsteren skriver at termosen kom tilbake full, «that is how I know she never got where she was going» [K: `:77–79`].
- **Det betyr for historien:** to mennesker er allerede borte før spillet starter, begge natta 13.–14. april. Ortiz kom aldri fram. Reyes var den som skrev ned tidene.

## 3. Steder som finnes

Stedskatalogen for nattas hendelser ligger i `P/S47EventPlaces.cpp` [K]. Disse id-ene finnes der: `saro`, `saro_yard`, `array`, `farm`, `barn`, `house`, `oldhouse`, `feeder`, `trough`, `windmill`, `shack`, `stake`, `tank`, `cairn`, `mine`, `saucer_rock`, `balloon`, `cow`, `caliche`, `church`, `cinema`, `diner`, `gas`, `motel`, `sheriff`, `laundry`, `radio`, `souvenir`, `feed`, `cemetery`, `land:flat_north`, `land:playa`, `land:wash_east`, `land:wash_west`, `land:wash_mine`, `land:far_east/south/west`, `road:cattle_guard`, `road:pullout_north`, `road:pullout_south`, `road:turnoff`.

Andre steder med egen kode: Caliche Junction-trafoen (`H/S47Substation.h`), skolegården (`H/S47SchoolYard.h`), rom 6 på Sierra Motor Court (`H/S47Room6.h`), Tafoya Flat (`H/S47StrikeField.h`, `H/S47AlienAgenda.h:339–342`), Baca-stedet under østkanten (`H/S47Siege.h`), Red Hill (`H/S47RedHill.h`), transportveien sør for Caliche (`H/S47Haulroad.h`), det gamle jernbanesporet ved vanntanken (`H/S47Grade.h`) [K].

| Sted | Hva det betyr i dag | Ny betydning senere i historien [F] |
|---|---|---|
| SARO og antennefeltet | Trygt knutepunkt til natt 15; arrayet snur seg selv natt 1 00:41 [K, via SA: `P/S47FirstDay.cpp:108`] | Midtpunktet: hjemmet blir farlig. Ukesak 4. Finalen over skålene |
| Alderete-gården, fôrskjulet | Natt 1 svarer låven i treer; ukesak 1 [K: `H/S47WeekCase.h`] | Sluttbeat: døra står knust. Det første stedet laget ble sett arbeide |
| Baca-vindmølla | Middagsstrimmelen peker dit natt 1; Reyes' merkelapper [K, via SA] | Én av tre linjer mot varden |
| Linjehytta | Reyes' notatbokside 2; tellingen på dørkarmen stopper på tre [K: `P/S47PredecessorText.cpp:128–130`] | Tellingen fortsetter for spilleren (T8) |
| Varden på høyden | Reyes' tre linjer møtes der [K: `:125–127`]; scenario E, Nordic [K: `H/S47Cairn.h`] | Natt 28: der observatøren står, ser man hvor de leter |
| Saucer Rock | Sted i katalogen; scenario H kan stå der [K: `H/S47Exposed.h`] | **Nøkkelscene 2:** det landede fartøyet natt 9. Feltloggeren natt 25 |
| Vanntanken og det gamle sporet | Scenario F (den høye), J (Quarouble) [K] | Ett av tre mulige 1947-steder [K: `H/S47AlienAgenda.h:342`] |
| Tafoya Flat | Lynnedslag, fulguritt [K: `H/S47FieldSamples.h:23`] | Ett av tre 1947-steder i koden: vogna (-300, 830), tanken (-190, 1010) og Tafoya Flat (-1700, 450) [K: `H/S47AlienAgenda.h:339–343`] |
| Vogna (1947-stedet) | Der vogn 23 står på flata [K: `P/S47PredecessorText.cpp:74–76`] | Der Ortiz ble borte. Store natt runde 3 lyser over den natt 25, Nordic ser dit natt 28, «Alt er tapt» natt 29 |
| Caliche-kirka | Katalogsted; titting i vinduet [K: `H/S47TownPeek.h`] | Ukesak 2 natt 12 (Tom 27. nov) |
| Bensinstasjonen | Bensinstasjonsmannen, kamerautstyr selges der (én ting for ukepengene natt 4) [K: `H/S47CameraKit.h:19`] | Natt 4: han får et ansikt. **Nøkkelscene 1:** han bortføres natt 17. Ukesak 3 natt 18 |
| Plaza-kinoen | Skyggemannen uke 4 [K: `H/S47ShadowMan.h`] | Cryptid laget holder seg unna |
| Mesa Diner | Marlene om natta, Darlene om dagen [K: `P/S47Townsfolk.cpp:715–720`, `P/S47NpcTalk.cpp:183`] | Marlenes serviett natt 11, vitnet i vinduet natt 17, lista som peker på rom 6 natt 21 |
| Sierra Motor Court, rom 6 | Nøkkelen etter natt 21 [K, via SA: `P/S47PredecessorText.cpp:242–247`] | Reyes' kortvegg, natt 22 |
| 1420 AM | Earl, Night Line, innringere [K: `H/S47RadioTips.h`] | Ryktene som bærer det spilleren gikk glipp av |
| Gruva, arroyoen under den | Scenario C, krabben [K] | Fluktrute natt 9 (vasket ved gruva) |
| Kirkegården | Oppvåkningssted etter tapt tid [K: `H/S47TakenWake.h:42`] | Et sted man våkner, ikke et sted man drar |

## 4. Personer

| Person | I dag | Merknad |
|---|---|---|
| **Dale** | Stasjonssjef, stiv, sint tysk temperament, bare walkie og telefon. «Not my bench» dagen etter natt 1 [K, via SA: `:309`]. Har en beskjed på maskinen han har spilt én gang [K, via SA: `:279–281`] | Fiktiv. Ingen ekte navn eller sitater |
| **Dr. Ward** | Vurderer stasjonen. Signerte Ortiz' utkalling. Vet ting før de er sendt [K, via SA: `P/S47SaroKnows.cpp:596–602`] | Tvetydig. Kan ikke spørres om det (T4) |
| **Reyes** | Forgjengeren. Notatbok, merkelapper, mappe i posten dag 18, rom 6 [K] | Bare spor. Skriver tider, ikke teorier |
| **Mara Ortiz** | Vogn 23. Søsteren skriver [K: `:70–79`] | Det første offeret i historien vi kan bevise |
| **Earl** | 1420 AM, Night Line [K, D 18. nov] | Stemme `radiohost_weathered`, aldri klon |
| **Deputyen (deputy)** | «Times, not ideas», tar notatboka [K, via SA] | Kan forsvinne (`Vanish`) |
| **Bensinstasjonsmannen (attendant)** | Bylivet [K: `H/S47Townsfolk.h:8–18`]. I den eldre lost-nights-koden mistet han tid 19. oktober 1985 [D: `H/S47LostNights.h`] | **Nøkkelperson:** han er valgt fra før [F]. Lost-nights-koden er fra webutgaven; om den er aktiv i Freeform er ikke kontrollert. `Vanish` gir i dag 2–4 dagers fravær og terning [K: `P/S47Townsfolk.cpp:203`, `:403`] |
| **Marlene / Darlene** | Søstrene i dineren: Marlene natt, Darlene dag, aldri samtidig [D 24. nov, K: `P/S47NpcTalk.cpp:183`] | Marlene ser fra vinduet og skriver ned lys. Morgenreplikker går gjennom Darlene |
| **Butikkmannen på Main** | Har Reyes' motellnøkkel, gir den etter tre uker [K: `P/S47PredecessorText.cpp:121–122`] | |
| **Nora** | Rest fra Story [K, via SA] | Ikke brukt her (T9 venter på Tom) |
| Sjåfører på CB, innringere på 1420 | [K] | Vitner som kan ta feil (`H/S47Witness.h`) |

`FS47Townsfolk::Vanish(Who, Place)` [K: `H/S47Townsfolk.h:49`] tar en av de fire: plassen deres står tom, de andre snakker om det, innringere spør, og de kommer tilbake etter noen dager uten å si hvor de var (`:13–18`). Det er grunnlaget for nøkkelscene 1.

## 5. Laget og cryptidene

Fra [ALIEN_AGENDA](../ALIEN_AGENDA.md) [D, vedtatt 24. nov] og figurkodene [K]:

| Figur | Rolle i laget | Egen beslutningseier |
|---|---|---|
| De små (Roswell) | Feltassistenter. Ser, måler, rører. Tar aldri noen | `H/S47SmallOne.h` |
| Lysdronene | Lagets øyne. Flykter ved ~7 m. Ser de spilleren nær, stiger oppmerksomheten | `H/S47DuskOrb.h`, `H/S47ArrayOrbs.h` |
| Krabben / crawleren | Lagets redskap. Samme vesen [D 24. nov] | `H/S47CrabMotion.h`, `H/S47RoadGlimpse.h` |
| Den bleke (Pale One) | Prøvetakeren. Leter der spilleren mest sannsynlig gikk etter tapt sikt (mål `Refind`). Har ingen egen bortføringskropp i dag (`ES47Taker`) | `H/S47PaleOne.h`, `H/S47AlienProfile.h:48`, `:84` |
| Den høye (Tall One) | Lederen. Avgjør, tar bare det som er sikkert. Holder posisjon og venter på en åpning | `H/S47TallOne.h` |
| Nordic | Observatøren. Står langt unna og ser på arbeidet. Vardemannen nettene 8–21 på 75/62/52/45 m, aldri nærmere enn 40 m (MinM) | `H/S47Cairn.h` |
| Cosmic (lyset) | Sambandet. Svarer etter et stort opptak eller en bortføring | `H/S47Exposed.h` |
| Lysene på himmelen | Ankomst og henting. Natt 30 drar de fra 01:30 | `H/S47AlienAgenda.h:303–305` |

Cryptidene er ikke laget og følger ikke lagets regler; laget holder avstand [D]. Skyggemannen (Plaza, natt 22–30), J sporet (uke 2), K pumpa (uke 3), L beleiringen og N transportveien (uke 4), M Red Hill (uke 2) [K: `H/S47EarlyJN.h`].

**Hierarkiet er i dag bare internt.** Rollene styrer hva hver figur gjør, men ingen scene viser to nivåer sammen slik at spilleren kan slutte seg til rangordenen. Det er hovedgrepet i [03](03_HIERARKI_I_SPILL.md).

## 6. Mekanikker historien bruker

| Mekanikk | Hva den gjør | Kilde |
|---|---|---|
| Tiers | SARO og inne: hint 18–24, glimt 24–02, fullt fra 02 (uke 4 én time tidligere). Ute i fylket fra natt 2: glimt fra mørket, fullt fra 00, 23, 22 og mørket uke for uke | [K: `H/S47NightTiers.h:6–29`, `:60`] |
| Bortføringsporten | Alle bortføringer spør `Gate()`. Avslag gjør møtet til en skremsel | [K: `H/S47Taken.h:56–61`] |
| Lyset som står over | Til fots ute: lyset står svakt over stedet, lenge nok til å lese og gå, og begynner så å gå mot dem. Vei ut: avstand, vegg eller vente det ut | [K: `H/S47Taken.h:52–55`] |
| Tapt tid | Klokka går fram én gang. `SafeAt` er «Last time I am sure of». Hvem som tar bestemmer hvor lenge og hvor man våkner | [K: `H/S47Taken.h:13–31`, `:47`; `H/S47TakenWake.h`] |
| Glimt fra bortføringen | Én ekstra ramme på neste film eller en drøm, aldri begge | [K: `H/S47TakenGlimpse.h:11–18`] |
| Nærkontakt CE-1–5 | Klassifiserer det som skjer; CE-5 starter spilleren selv | [K: `H/S47CloseEncounter.h`] |
| Kameraet | Fri ramme, album, 36 per natt [K: `H/S47Album.h`]. 135 mm zoom og blits; **blitsen gir spilleren bort**, de jakter | [K: `H/S47CameraKit.h:8–22`] |
| Fotoløkka | Motiv + kjent landemerke betaler mer; fotokarakter | [K: `H/S47PhotoLoop.h`] |
| Mørkerommet | Døra lukket, rødt lys, fremkalling tar tid, ting skjer der | [K: `H/S47Darkroom.h`, D 24. nov] |
| Viltkamera | Tar blitsbilde av det som faktisk passerer | [K: `H/S47TrailCamera.h`] |
| Geigerteller | Tikker nær en landingsring og spor | [K: `H/S47Happenings.h:80`] |
| Landing | Lys kommer ned; peiling på kartet; ute en svidd ring, fire merker, døde biller | [K: `H/S47Happenings.h:55–56`; `C/Director/director.json` `landing`, fra dag 2, 21:30–04:30] |
| Sniking, gjemme seg | Huk gir små fordeler, aldri usynlighet; under bord på SARO | [K: `H/S47Sneak.h`, `H/S47Hide.h`] |
| Feltjakt | Kropp vet bare det den så eller hørte; går til siste sted, leter i ring, gir opp | [K: `H/S47FieldChase.h`] |
| Stirreregelen | Fra natt 5, i et fullt møtes time: en kropp fryser mens den ses, og kryper nærmere (ned mot 5 m) når blikket går | [K: `H/S47Stare.h:8–15`] |
| Dørbesøk | Noe prøver håndtaket; E holder døra | [K: `H/S47DoorVisit.h`] |
| Oppmerksomhet | Skjult tall 0–100: stirring, blits, jakt. Høyt gir besøk og sabotasje | [K: `H/S47Attention.h`] |
| Dyr som varsel | Fugler letter, coyoten står og ser | [K: `H/S47AnimalWarn.h`] |
| Tegnene (Omen) | Siriss stilner, lykta blafrer, walkien suser, også av vanlige grunner | [K: `H/S47Omen.h`] |
| Bilen | Motor og lys dør (Levelland), dashklokka 40 min foran etter lyset (klokkene hører til lyset) | [K: `H/S47Happenings.h:50–51`, `H/S47Trouble.h`] |
| Hendelser venter | Meldt sted holdes til spilleren kommer, høyst til daggry; ellers «missed» | [K: `H/S47EventsWait.h:1–8`] |
| The Hive og CROSSTALK | Plan per natt, lynne, læring; signalet lekker 0,5–3 t før | [K: `H/S47Hive.h`, `H/S47Crosstalk.h`] |
| Vitneutsagn | Det folk sier de så, lagres som eget utsagn; foto samme sted gir bekreftelse | [K: `H/S47Witness.h`] |
| SARO forstyrret | Flyttede ting etter et besøk; «noen har vært der» (TOM-1127-10) | [K: `H/S47SaroDisturbed.h`; D 27. nov] |
| Ukesaken | Faser fra ankomst, utfall A–E, maskinen gjenbrukes for posten natt 16–21 | [K: `H/S47WeekCase.h`, `H/S47WeekCasePost.h:34`] |
| Beleiring | Lys av og stille får dem til å gå forbi | [K: `H/S47Siege.h`, via FORSLAG] |
| SIDEBAND | Musikkbuss WORN/BROKEN/WIDE/FAR, FLARES i hendelser | [K: `H/S47Sideband.h`] |
| Svar fra himmelen | Arrayet holdt på et punkt; neste natt kan noe svare | [K: `H/S47Answer.h`] |

## 7. Løse tråder historien kan bygge videre på

Fra STORY_ANALYSE 2.2 og egen lesing. Hver får en plass i historien.

| Tråd | I dag | Brukt her |
|---|---|---|
| Arrayet snur seg selv 00:41 natt 1 | Innfridd av Dale | Gjentas natt 30 [F] |
| Reyes' tre linjer møtes på høyden | Ingen hendelse er bundet til det | Natt 28 [F, T7] |
| Vogn 23 og Ortiz | Delvis innfridd | Natt 18 (drivstoffboka: «UNIT 23 — not returned»), natt 25 og 29 (vogna) [F] |
| Dales beskjed på maskinen | Spilles aldri | Natt 27 [NY-I, T6] |
| Tellingen som stopper på tre | Ingen fortsettelse | Merket fortsetter ved hver bortføring [F, T8] |
| Ward som vet først | Kan ikke spørres | Natt 16 (spørsmålet) og 25 (inspektøren har vært på SARO) [F, T4] |
| Bensinstasjonsmannens tapte tid i oktober 1985 | Webkode, uklart i Freeform | Klokka på 23:40 natt 4, 16, 17, 21 og 30 [F] |
| ROUTING 7 punkt 4 | Holdt tilbake til etter vurderingen når `bSplit` er på [K: `P/S47CasesWard.cpp:313`] | Morgenen etter rulleteksten (dagen etter, kl. 08), som stikk [NY-M, S: 10 #18] |
| Lysene «siden trettitallet» (Hessdalen-lore) | SARO-lore [D 10. nov] | Earls innringere uke 1 [F] |
| Utfall C i ukesaken gir ingenting | [K, via SA] | Spor og Ward-merke [F, T13b] |

## 8. Det som mangler i dag (kort)

1. Ingen scene der spilleren ser **en annen person** bli bortført. `Vanish` skjer utenfor synet [K].
2. Det landede fartøyet finnes bare i scenario J (sporet, «a dark round thing», `H/S47Grade.h:8`, `:23`) og som ring og merker etter `landing`. Ingen landet farkost med figurer i uke 1–3 [K].
3. Ingen scene viser to nivåer i hierarkiet sammen [K/A].
4. Ingen tråd gjør spilleren til **valgt**: oppmerksomheten er et tall, ikke en historie [K: `H/S47Attention.h`].
5. Halvparten av skrekken er satt på klokka og går forbi usett [K, via FORSLAG 1.1].
6. Natt 30 ender før det skumle (rulleteksten først) [K, via SA S1]. Tom har bedt om rettingen (FORSLAG skive 1b).
