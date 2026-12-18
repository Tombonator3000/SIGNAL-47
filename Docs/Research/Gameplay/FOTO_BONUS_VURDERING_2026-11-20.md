# Bonus for bedre bilde: vurdering

**Status:** Under arbeid (forslag, ikke bygget). **Gjelder:** Freeform, verdien av et fotografi ved OPS. **Sist kontrollert:** 20. november 2026, mot koden ved 0.9.150 pluss kuttene i `PHOTO-OWN-20261120`.

Tom 20. november: «vurder om vi bør ta inn bonus for bedre bilde o.l.» Bakgrunn: [kritikken av fotoløkka](FOTO_LOKKE_KRITIKK_2026-11-20.md). Føringer: [DECISIONS](../../Active/DECISIONS.md), økonomi runde 3, «avstand gir ingen bonus» ved feltkilder, felttak $60 i uka, «felt, ikke avfyrt» og «flett eksisterende, ingen nye mekanikker». Linjer gjelder `unreal/Signal47/Source/Signal47`.

## Slik verdsettes et bilde i dag

| Ledd | Regel | Kode |
|---|---|---|
| Grunnsats | $12 til $35 etter motivgruppe, sjeldnere betaler mer | `StrangeBase`, `Private/S47FreeformDirector.cpp:2088` |
| Størrelse i bildet | Uten feltkilde: grunnsats ganger 0,6 til 1,25 etter hvor stort motivet står | `PhotoReward` :2149, `Qualify` :2172 |
| Ved feltkilde | Flat grunnsats, størrelse teller ikke | `ClaimReward` :2141 |
| Rask film, blits | +$5 hver (blits bare for figur) | `RegisterPhotoClaim` :2503 |
| Nærarbeid | +$10 utenfor taket når motivet fyller en fjerdedel av bildet, eller blits fra 15 m eller nærmere | `CloseShot`, `Public/S47FreeformDirector.h:187` |
| Tak | Feltpenger $60 i uka, én betaling per motiv og natt, beste bilde står | `SideCap`, `Public/S47Freeform.h:584` |
| Fremkalling | Små motiver kommer fram på kopien | `FS47Enlarger::Developed`, `Private/S47Enlarger.cpp:150` |

Alt som i dag gir mer, peker samme vei: større i bildet og nærmere med blits. Det finnes ingen verdi for sammenheng, for venting eller for noe annet enn penger.

## Anbefaling: ja, men bare to, og ingen av dem ny pengepott

**1. Sammenheng (b): «placed work» som likeverdig vei til nærarbeidsbonusen.** Et bilde der albumet navngir både motivet og et kjent holdepunkt i samme bilde (antenne, bilen, et sted; `FS47Album::InFrame` fyller `Shot.Targets` allerede), får de samme +$10 utenfor taket som nærarbeid gir. Aldri begge, én gang per bevis, ikke for stedsbilder, og fortsatt ingenting ved avstand alene.

- Kode: der `bClose` settes i `FS47FreeformDirector::Photo` (`S47FreeformDirector.cpp`, linjen med `CloseShot`), pluss en ren `Placed(Shot,ClaimId)`. Lønnstoasten ved OPS sier «+$10 placed work» på samme sted som «+$10 close work» (`S47Freeform.cpp:4500`). Ingen nye lagringsfelt (`close` finnes).
- Taket: $60 står. Summen utenfor taket per bevis er uendret ($10). En spiller som aldri går nær, kan få inntil +$30 mer i en uke med tre betalte bilder; en som alltid går nær, får ingenting ekstra.
- Hvorfor: det gir avstandsbildet fra veien samme verdi som nærbildet fra grøfta, så plasseringen blir et valg. Det er det eneste forslaget som trekker mot «gå nærmere».
- Må kontrolleres først: hvilke holdepunkter som faktisk har `Target` ute ved feltkildene. Uten holdepunkter der blir regelen bare en SARO-regel.

**2. Belønning som ikke er penger (e): ukesvaret leser ukas beste bilde.** Svaret fra Wards kontor på ukerapporten (`Private/S47WardReport.cpp:321`) får én setning om ukas beste registrerte kopi, og tilliten (`TrustNow`, som teller i månedsvurderingen) går +1, høyst én gang i uka, når det beste bildet er nærarbeid eller plassert. Ingen penger, ingen ny skjerm.

- Taket: berøres ikke.
- Hvorfor: «felt, ikke avfyrt». Spilleren merker det (teleksen nevner bildet deres) og det får en følge (vurderingen). Det forteller ingenting på forhånd om hva som bør fotograferes.

Ingenting av dette sies i veiledning, toast ved lukkeren eller katalog. Det vises bare etterpå, på kvitteringen og i teleksen, i tråd med kutt 3.

## Frarådes

- **Venting (a) nå.** Figurene står stille og vender alltid mot spilleren; det finnes ingen sjeldnere positur å vente på. En skjult tidsmåler i søkeren ville vært avfyrt, ikke følt. Kutt 1 gir allerede ventingen en gevinst: figuren står 6,5 s, og den som venter, får bildet. Ta det opp igjen når en figur faktisk gjør noe mens den blir sett (ny animasjon, altså nytt innhold).
- **Skarphet, lys, stødighet (c).** Lysregelen sorterer allerede bort for mørke bilder. Mer verdi for lys betyr mer blits, og håndristing finnes bare med teleobjektiv. Spilleren kan ikke se hvorfor ett bilde betaler mer enn et annet.
- **Serie over netter (d) som penger.** Hvert motiv betaler allerede én gang per natt, og dossieret går fra OUTLINE til MARKS til HABITS av gjentatte bevis. En seriebonus forteller spilleren hva som skal fotograferes, og gjør samme motiv til rutine.
- **Mer for størrelse eller blits.** Alt som øker 0,6 til 1,25-skalaen, nærarbeidet eller blitstillegget, gjør «gå nærmere» til regelen.
- **Vegg med festede kopier.** Oppslagstavla ble tatt ut 10. november (D46); albumet er stedet.

## Prøve i spill

1. Ta samme figur to ganger samme natt: én gang nær uten holdepunkt, én gang på avstand med en antenne i bildet. Registrer hver for seg i to lagringer; begge skal gi +$10, ingen +$20.
2. Fyll taket ($60) og registrer et plassert bilde: +$10 skal fortsatt komme, grunnsatsen ikke.
3. Send ukerapporten med et plassert bilde registrert: teleksen nevner bildet, tilliten +1; uka etter uten bilde: ingen setning, ingen endring.
4. Spør etter spillprøven: «Hvor sto du da du tok bildet, og hvorfor?» Svaret skal handle om utsnittet, ikke om beløpet.
