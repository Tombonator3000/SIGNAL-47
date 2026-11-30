# Mer skrekk: flere aliens, foto og sniking

**Status:** Under arbeid. **Gjelder:** Freeform, uke 1–4, alle romvesener og scenarioer. **Sist kontrollert:** 30. november 2026 mot `codex/ufo-historie-runde11-20261128` (0.9.233 + FELT-WEEK1-REST).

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

Alle bak brytere med ny standard 1, så gammel oppførsel kan velges.

**Gruppe 1, flere møter:** port 1, 2, 3, 5 og 6; port 7 (finn hva som stopper J–N). Port 4 avventer, fordi den rører SARO-tidene.

**Gruppe 2, foto og sniking:**
1. «Usett» gir poeng i fotokarakteren (nær og figuren ikke varslet), i stedet for at å bli sett gir mest.
2. Hukende med lykta av tåler figure_near og vindusglimtene lengre blikk (2 s), og zoom skremmer dem ikke bort.
3. Blits på nærmeste figur under 16 m gir minst «CLOSE», mot at jakten starter (valgt risiko).
4. Andre blikk: figure_near og glimtet kommer igjen fra en annen kant innen 30–90 s.
5. Cairn-mannen: kortere minsteavstand og lengre hold når spilleren er hukende med lykta av.
6. Viltkameraet: et romvesen i rammen gir Dale en linje neste morgen om sted og time.

Ikke prøvd i spillet ennå. Resultat og byggnummer føres i [STATUS](../../Active/STATUS.md) og [logg](../../../unreal/log.md).
