# Nærkontakt av 1. til 5. grad

**Status:** Under arbeid (kode på grenen `claude/close-encounters-20261118`, ikke bygd eller kjørt i motoren). **Gjelder:** Freeform. **Sist kontrollert:** 18. november 2026, mot kilden.

Toms ord 18. november 2026: «Legg til forskjellige typer nærkontakter: 1,2,3,4 grad, les hvordan det kategoriseres». Samme dag godkjente Tom også 5. grad (kontakt spilleren selv starter).

## Hynek sin skala

J. Allen Hynek (The UFO Experience, 1972). 4. grad ble lagt til senere (Vallée m.fl.), 5. grad senere igjen.

| Grad | Hynek | Linja i feltrapporten (spillet, engelsk) |
|---|---|---|
| CE-1 | Noe sett på nært hold (innen ca. 150 m), uten virkning | something seen up close, within a few hundred feet, that left nothing behind |
| CE-2 | Som CE-1, men med fysiske spor: brent mark, dyr i panikk, motor, lys og radio som dør | it left physical effects, on the ground, on animals, or on engines, lights and radios |
| CE-3 | Levende vesener sett ved fartøyet | someone, or something alive, was seen with it |
| CE-4 | Vitnet blir tatt, tapt tid | the witness was taken, and there is time missing |
| CE-5 | Vitnet signaliserer først, og noe svarer | the witness signalled first, and something answered |

Fjernt lys, lyd, radiosamtaler og skikkelser uten fartøy er ikke nærkontakt etter Hynek og får ingen grad.

## Hva som allerede er hvilken grad

Ingen ny hendelse. Klassifiseringen legges over nattens egne rapporter (`S47CloseEncounter::OfRecord`).

| Grad | Eksisterende hendelser og rapporter |
|---|---|
| CE-1 | `landing_seen` (lys kommer ned, sett), `dish_lights` (lys lavt over antennene) |
| CE-2 | `car_dies` og `clock_ahead` (Levelland: lys, dashbord og radio dør; klokka går foran), `cattle_ring`, `blackout`, `car_light` (lyset over bilen når ingen blir tatt), `geiger_landing` / `geiger_trace` / `geiger_sample`, den store nattens merke (`lights_trace_bignight`, `big_felt`), `trough_birds`, merkene på gården/feltet (`farm_trace`, `lights_trace_*`, `field_night*`) |
| CE-3 | `figure_near` (skikkelsen på foten, så lyset), `eyes_window`, besøk ved merkene (`*_visit`, `*_dent`), `door-visit-*` |
| CE-4 | `taken-*` (FS47Taken, uansett hvem som tok) |
| CE-5 | nytt svar: `reply_d*` (kalibreringslinja), `lights_back_d*` (lyssignal) |
| Ingen | `landing_logged`, `horizon_figure`, `beam_figure`, `road_glimpse`, `hitcher`, CB-stemmene, `grey_errand_*` og resten av lyd-/stedshendelsene |

## Hva spilleren ser, og hvorfor det betyr noe

- **Feltrapporten** får en linje under observasjonen: `CLASSIFICATION` og Hyneks ene setning.
- **OPS:** kvitteringen for et nattbilde sier graden. Høyere grad gir litt mer, alltid innenfor ukas felttak ($60): CE-1 +0, CE-2 +1, CE-3 +3, CE-4 +4, CE-5 +4 på toppen av $8.
- **CE-4 er sjeldnest:** lyset over spilleren til fots (bilen i lyset, skikkelsen nær) tar bare på en «tatt-natt» (fra frøet: 25 % natt 5–7, 35 % uke 2, 45 % uke 3, 55 % uke 4), eller når spilleren har provosert dem (oppmerksomhet på besøksnivå, eller CE-5 i natt). Ellers løfter lyset seg og drar, som før når reglene sa nei.
- **Én port for all bortføring** (FS47Taken::Gate, spurt av Begin, BeginOver og TakeNow): aldri natt 1–4; fra 22:00 til 06:00 alltid; før 22:00 sjelden, bare på en tatt-natt som også er tidlig (18 % av tatt-nettene). Avvist ender møtet som en skrekk uten bortføring (gårdsbesøket går, døra holder, besøket ved SARO holder og går, bilen i lyset er bare en parkert bil). F10 og tester med tvang går forbi porten.
- Faresjablongene som kan gi CE-3/CE-4 (`figure_near`, `car_light`) planlegges aldri før natt 5 eller 22:00, heller ikke i fylkets tidligere timer; hundene og dyrene leder fram til timen de faktisk er planlagt.
- **Rolige netter er rolige:** ingenting her legger til en hendelse.

## CE-5: spilleren svarer

Én regel for spilleren: «You can answer them. They may answer back, and they will know where you are.»

- **Kalibreringslinja:** på spoleopptakeren (REEL DECK) sender SEND BACK et beholdt uvanlig opptak ut igjen på samme frekvens. Av og til kommer bare sus. Av og til kommer det et svar: samme tikk, samme mellomrom, langsommere. Svaret er egen rapport (`reply_d*`), logges på antennens logg (samme minutt), og betales én gang ved OPS. Et svar betales som rapport, aldri igjen som foto.
- **Lyssignal:** når lys henger over et sted (antennene, en landing) og spilleren blinker med lykta 2–6 ganger og venter, kan lyset blinke samme antall tilbake. Eget mønster: antallet spilleren selv valgte. Aldri femtonemotivet eller noe fra filmen.
- **Regler:** bare fra natt 5 og etter 22:00, høyst én gang per natt (svar eller stillhet teller). Hvert forsøk gir +20 oppmerksomhet og åpner natta for å bli tatt, så CE-3/CE-4 blir mer sannsynlig samme natt.
- **Dale** advarer første gang: «Whatever you just did, don't do it again. You don't wave at a thing like that.» (Bare tekst. Skal få Dales egen stemme senere: `dale_ce5_warn`.)

## Åpent

- Lyssignal med billysene er ikke koblet (bilen har ingen blinkebryter å lese). Bare lykta teller nå.
- Dale reagerer ikke på hver grad, bare på CE-5.
- Gårdsbesøket kan fortsatt komme før 22:00 på sine sjeldne tidlige netter (NEAR-CONTACT-20261117); det tar bare noen da på en tidlig tatt-natt.
