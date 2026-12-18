# Mer skrekk: flere aliens, foto og sniking

**Status:** Tiltak flettet 1. des, venter på Toms spilling. **Gjelder:** Freeform, uke 1–4, alle romvesener og scenarioer. **Sist kontrollert:** 1. desember 2026 mot `codex/ufo-historie-runde11-20261128` (`f04935f71`).

Tom 30. november kl. 23: «Analyser hvordan få inn mer skrekk: mer aliens og mere foto- og snikemuligheter. Er for kjedelige nå.» Analysen bygger på tre uavhengige lesninger: (A) koden og Toms logger 25.–27. nov, (B) foto- og snikesystemene per vesen, (C) praksis fra andre spill. Merking: [K] bekreftet i kode, [L] bekreftet i logg, [A] antatt.

## Kort svar

Det er ikke for lite innhold. Det meste som planlegges, faller bort før spilleren ser det, og fem ferdige scenarioer ligger etter natt 30.

- Planleggeren trekker 2–11 hendelser per natt, men bare 0–2 starter i nettene 1–6 [L]. Nettene 3–4 er ofte helt tomme [L].
- Nesten alt krever at spilleren er et bestemt sted (`needs` i `director.json`). En erstatning som velges når den første ikke kan starte, avvises av den samme stedsjekken, og så er plassen brukt [K][L].
- Hjernen som gir skikkelser du kan snike deg rundt og fotografere (AlienInPlay) krever oppmerksomhet 18. Den faller 20 per dag og nås nesten aldri i uke 1–2. Loggen viser «attention 0» natt 5 begge kveldene [K][L].
- RedHill, Siege, Haulroad, Grade (Quarouble) og Pump har FirstNight 31–36, men `s47.scen.EarlyJN` (på) legger dem inn på frøets netter i måneden [K]. At de likevel er sjeldne, skyldes trolig stedskravene (port 1) [A].
- Sniking virker bare i den delte AI-en (gården, de små, dørbesøk). Scenarioene A–N reagerer på blikk, lykt og bil, aldri på huking [K].
- Fotokarakteren belønner at du er sett eller jaget, ikke at du kom nær usett [K]. Lang linse får de små til å trekke seg etter 2,5 s [K].

## Hvorfor det er kjedelig: portene, størst effekt først

| # | Port | Hvor | Endring (minste) |
|---|---|---|---|
| 1 | Stedskrav og kort vindu; erstatningen avvises | `S47Happenings.cpp` StepSwap, `DrawWindow` 1,5 t, `S47Tension.cpp` Substitute | Vindu 1,5→3 t; erstatning velges bare blant dem som kan starte der spilleren er |
| 2 | Oppmerksomhet for AlienInPlay | `S47AlienInPlay.h` ObserveAt 18, ukegulv 0/10/22/40 | Gulv 18 fra natt 5, 25 i uke 2 |
| 3 | Presence uke 1–2 | `director.json` weeks[0..1].presence 0,35 / 0,5 | 0,7 / 0,8 (fare og nærkontakt urørt) |
| 4 | Gulvet på SARO | `FloorFrom` 02:00, åpner bare om ingenting er merket | 01:00, åpner når færre enn to ting er merket |
| 5 | Rolige netter | `S47NightRhythm.h` RawQuiet Lerp(.3,.15) | Lerp(.15,.10), fortsatt aldri to på rad |
| 6 | Fyll ved stillhet | `s47.m1.Lull` 75 min, `s47.loop.Week2Lull` 0 | 50 min i uke 1, Week2Lull på |
| 7 | J–N sjeldne | Rettelse: de er allerede vevd inn i måneden (`S47EarlyJN.cpp`, `s47.scen.EarlyJN` 1, 22. nov); FirstNight 31–36 gjelder bare uten den | Finn hvilke stedskrav som stopper dem |

Toms regler som står: nærkontakt sjelden før 22 og først natt 5; SARO tryggere enn ute; rolige netter finnes; glimt på SARO 24–02 (å flytte til 23 er Toms valg).

## Foto og sniking: hva som mangler

| Vesen/scenario | Snike nær | Foto teller | Bonus for nær og usett | Når sett |
|---|---|---|---|---|
| De små (gård, dør, InPlay) | Ja | Ja (24) | Nei | Løper, eller kommer når du ser bort |
| Vindusglimt (S47Glimpses) | Nei | Ja | Nei | Trekker seg ved blikk, lykt eller zoom |
| Pale/Tall på gården | Ja | Ja (30/32) | Nei | Jakt, blits gir jakt |
| figure_near | Delvis | Ja | Nei | Borte etter 0,6 s blikk |
| Cairn-mannen (E) | Nei | Ja (28), 4 s vindu | Nei | Borte |
| Skolegården (D) | Ja | Ja | Nei | Besøk i fire trinn |
| Crawler, Cosmic, Shadow, J–N | Nei | Ja | Nei | Eget regelverk |

## Praksis fra andre spill (C)

- Left 4 Dead: intensitet som bygges, topper 3–5 s og hviler 30–45 s; «ingenting» er en bevisst trekning, ikke tomhet. [Booth, Valve](https://cdn.fastly.steamstatic.com/apps/valve/2009/ai_systems_of_l4d_mike_booth.pdf)
- Alien: Isolation: skapningen blir værende, leter, tviler, trekker seg til naborommet når trykket har vart for lenge. [Game Developer](https://www.gamedeveloper.com/design/the-perfect-organism-the-ai-of-alien-isolation)
- Dredge: dagen er trygg, natten klaustrofobisk; store trusler holdes ukjente lenge. [Game Developer](https://www.gamedeveloper.com/production/leveraging-the-unseen-to-turn-players-worst-fears-against-them-in-dredge)
- Fatal Frame: beste bilde rett før faren. Pokémon Snap: poeng for størrelse, sentrering, vendt mot kamera og sjelden atferd. Content Warning: spillerne må se hva som ga poeng.
- Amnesia: monstre som går nær skjulet og trekker seg bort, gir spenning uten død. [Frictional](https://frictionalgames.blogspot.com/2019/10/9-years-9-lessons-on-horror.html)

Forslag til mål (ikke fra en kilde, må prøves): noe å se eller høre ute omtrent hvert 5.–10. minutt; ett til to nære møter per natt i uke 1–2, tre til fire i uke 4.

## Tiltak i nattskiftet 30. nov–1. des

Flettet i `codex/ufo-historie-runde11-20261128` natt til 1. des med full gate PASS. Ikke pakket, ikke spilt av Tom.

**Gruppe 1, flere møter** (`f65f4220b`):
- Port 1: `s47.horror.DrawWindow` (vindu 1,5 til 3 t) og `s47.horror.StandInPlace` (erstatningen velges blant dem som kan starte der spilleren er). Standard 1.
- Port 2: `s47.horror.AttentionFloor`, gulv 18 fra natt 5 og 22 fra uke 2. Varseltrinn, «hot frame», provokasjon og sabotasje måles over løftet, så gulvet alene gir ingen ekstra betaling eller straff. Standard 1.
- Port 3: `s47.horror.Presence` er **av som standard**. Doblet nærvær ga glimt ved SARO alle nettene 3 til 7 (LOOP-R10A) og bøyde ukekurven, mot regelen om at SARO er tryggere. Kan slås på for prøving.
- Port 5 og 6: `s47.horror.Calm` og `s47.horror.Lull`. Standard 1.
- Port 7: `s47.horror.JnAvoidBig`, J–N unngår nettene 13, 16 og 25. Standard 1.
- Port 4 (gulvet på SARO fra 01:00) er ikke gjort; den rører SARO-tidene og venter på Tom.

**Gruppe 2, foto og sniking** (`f65f4220b`), alle standard 1:
1. `s47.photo.UnseenGrade`: nær og usett gir +2.
2. `s47.sneak.Stare`: lav og mørk tåler 2 s blikk, zoom skremmer ikke. Hos de små bygger regelen på det de selv sanser (ingen lykt på dem, spilleren ikke sett), ikke på spillerens skjulte tilstand.
3. `s47.photo.FlashClose`: blits under 16 m gir minst CLOSE.
4. `s47.photo.SecondLook`: én gang per natt, delt mellom figure_near, glimtene og de små; går gjennom rytmen og stopper på store netter og ukesaker.
5. `s47.sneak.CairnClose`: 30 m og 6 s hold.
6. `s47.photo.TrailWord`: Dales walkie-linje om viltkameraet neste dag.

**Samme natt:** `s47.cam.Glance` (kameraet tar kort over ved arrayvending, første figur og titting; et blikk spillet tvinger, teller ikke som spillerens), `s47.horror.WindowWarn` (svakt speilbilde i nordvinduet når en ekte kropp står bak spilleren i kontrollrommet) og `s47.tension.Triggers`/`Finale` (se TODO TOM-1127-03).

Byggnummer føres i [STATUS](../../Active/STATUS.md) ved neste pakking.
