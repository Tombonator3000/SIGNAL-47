# Første spillprøve av den nye retningen (15. november 2026)

**Gjelder:** d74 (installeres om morgenen 15. november) · **Skrevet:** natt til 15. november, ut fra en kodelesing av spillerreisen og prøvene i editoren. Ingenting her er spilt av et menneske ennå.

## Start

```sh
~/Games/Signal47/Play.sh -S47PulseCause=transmitter
```

Velg **Nytt spill**. De gamle lagringene er tatt bort (kopi i `~/scratch-bm/saves-archive-20261114`), og flagget virker bare i et nytt spill. Det gjør at hver ekstra puls i denne kjøringen har en lokal sender ute som årsak. Uten flagget trekkes årsaken mellom utstyrsfeil, sender og ukjent fenomen.

## Turen

1. Postkassa, nøklene, SARO. Første vakt på OPS. Ta walkien fra pulten; den står nede til venstre i bildet når du snakker eller lytter.
2. Ta opp pulsaren rundt 19:30–20:15. Du skal få ANOMALY DETECTED. Behold opptaket ved spolebåndopptakeren og registrer det. Pakken fra skriveren har peilingen på siste side.
3. Kjør mot stedet. Innen ca. 900 m gir walkien tikk som tettes jo nærmere du kommer.
4. Ved riggen («The mast and the box in the brush / look closer»): koble fra batteriet. Klikkingen stopper, og avklaringen betaler $6 én gang.
5. Trykk **O** for prøvesettet (står nå på kontrollsiden **H** i notatboka). Glass 1 fylles.
6. Tilbake på SARO: GENERAL TEST LAB i østfløyen, legg glasset i prøveholderen. Benken gir en kort avlesning; Wards telex kommer kl. 08 neste morgen med $8.
7. Notatboka, kit-siden: alt du eier står nå under ON ME, FIELD CASE, IN THE TRUCK og AT SARO.

## Ellers å prøve

- **Kaffe:** kanna på SARO er gratis og fyller termosen. Termosen i bilen gir tre kopper (Q når bilen står). Kaffe på Mesa Diner koster 35 cent.
- **Koppen** kan tas opp, settes ned hvor som helst og kastes; den søles om du løper.
- **Sigaretter:** $1 på bensinstasjonen; askebegeret står på trappa. Står du stille 20 s på trappa (eller med kopp eller sigarett) uten fare i nærheten, roer pusten seg raskere, og en tanke sier fra én gang per natt.
- **Butikkene:** Caliche Feed & Hardware (07–18): prøveglass, gips, poser, merkebånd, hansker. Bensinstasjonen: bensin, celler, sigaretter, filmdisk. Katalogen: spesialutstyr med ventetid. OPS: bare stasjonens deler.
- **Geigertelleren:** røret låses opp på OPS etter første feltpost; kasse fra Earl, en celle, og bygging på benken. Hold den oppe og gå for å kartlegge et sted.

- **Møll ved lysene:** alle utelys skal nå ha samme små møll som bensinstasjonen (ikke den store oransje skya). Ikke bekreftet på bilde: stå tett under et gatelys eller en verandalampe om natta og sammenlign med lysrørene på bensinstasjonen.
- **Bølgeskyteren:** «WAVES (DEV)» nederst på startmenyen, under QUIT. Ingenting lagres.
- **Nytt fra Codex (ikke sett eller hørt i spillet):** seks Earl-innslag, ti innringinger på Night Line, seks CB-replikker, seks Ledger-notiser og to pressebilder i avisa.

## Dette skjer neppe den første natta (og er ikke feil)

De små grå på egne ærend (tidligst natt 2, omtrent hver sjuende natt i uke 1), jakt i feltet (krever et stedsbesøk etter kl. 02), landingsspor (fra dag 3), gips (du starter uten, butikken stenger 18), geigertelleren, nye ekstra pulser hver natt, og skumle besøk på SARO (krever gjentatt provokasjon av samme type).

## Spillprøveloggen og F8

Fra bygget etter 15. november (gren `claude/playlog`) skriver Freeform en logg over det du gjør: `Saved/Logs/S47Play-<dato_klokke>.log` (i pakken under `~/Games/Signal47/Signal47/Saved/Logs`), én linje per handling: `ekte tid | dag N HH:MM | område (x z) | TYPE | tekst`. Den tar med bruk (id og etikett) og nærblikk, tastene (lykt, kamera og foto, walkie, notatbok og kart, prøvesett, Q), paneler åpnet og lukket, penger inn og ut med saldo, bil inn og ut og motoren, områdebytter, hvile og tapt tid, bortføring, hendelser som starter, toasts og tanker, lagring og lasting, død og feil i loggen. Den samme linja innen ett sekund skrives ikke, og samme toast eller tanke høyst én gang per ti sekunder. Story logger ingenting ennå. `-S47NoPlayLog` slår loggen av.

**F8** setter et merke: `MARK #n` med klokke, sted, åpent panel, penger og de fem siste linjene, og et skjermbilde i `Saved/Screenshots/S47Mark-<n>-<tid>.png`. Du ser «Marked (#n)» nede på skjermen. Trykk F8 når noe ser feil ut, så finner vi stedet i loggen etterpå. Regissørkameraet i utviklerkjøring er flyttet fra F8 til F7.

## Kjent fra prøvene i editoren

- Lykta, koppen og sigaretten i bildet er foreløpig enkle former; ekte modeller står på lista til Codex (`~/scratch-bm/prompts/MODELLER_CODEX_20261114.md`).
- Walkien bruker Tripo-modellen; geigeren er en stand-in.

## Si gjerne fra om

- Var turen fra puls til betaling forståelig uten hjelp?
- Merket du pausen på trappa?
- Var det noe du lette etter i notatboka og ikke fant?
