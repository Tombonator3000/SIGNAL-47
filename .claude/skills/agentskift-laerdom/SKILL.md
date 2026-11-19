---
name: agentskift-laerdom
description: Lær av feil og planlegg neste trygge forsøk i SIGNAL / 47. Bruk før risikofylte agentskift, fletting, Unreal-prøver, import, levering eller opprydding, og når en feil gjentar seg eller en jobb henger.
---

# Lærdom fra agentskift

Gjør et feilfunn om til en bedre neste beslutning. Les gjeldende prosjektregler, oppgavelogg og kilde før du bruker en historisk løsning. Bruk [prosjekterfaringene](references/signal47.md) for den aktuelle typen jobb.

## Før en risikofylt jobb

1. Finn riktig arbeidskopi, eier, forventet commit eller bygg, nødvendig inngangstilstand og relevant prøve. Følg prosjektets grenser for arbeidskopier, disk og motorjobber. La en pågående spilleøkt eller leveranse beholde ressursene sine.
2. Velg inntil tre relevante risikoer fra tidligere arbeid. Før hver som **risiko → tidlig signal → billig kontroll → handling ved utslag**. Knytt kontrollen til det steget den kan beskytte. Bruk den allerede planlagte raske prøven når den dekker samme risiko.
3. Flett i avhengighetsrekkefølge. Sammenlign forventet commit med faktisk grenref ved oppstart og omstart. Ved gruppefletting skal forhåndsprøven bygge videre på resultatet etter hver gren. Prosjektnotatet viser hva dagens skript sjekker.
4. Hold hovedkopiens HEAD og eier stabile mens flettemanuset kjører. Før import eller pakking, bekreft at kilder og importør hører til samme revisjon, at nødvendige filer er beskyttet, og at planlagt tilbakebygg er tilgjengelig.

## Når noe feiler

1. **Observer.** Noter hva som skulle skje, hva som skjedde og hvor. Behold relevant commit, bygg, inngangstilstand og loggutdrag. Ved stans eller heng, sjekk prosess, barneprosess, lås, gren, HEAD og status før omstart eller gjenoppretting. Bevar arbeid som kan tilhøre andre.
2. **Formuler og avgrens hypotesen.** Merk årsaken *mistenkt* eller *bekreftet*. Skill produktfeil, prøvefeil, verktøy-/miljøfeil og feil inngangstilstand. Sammenlign en relevant bestått og feilet kjøring hvis det finnes. Velg det minste forsøket som kan skille hypotesene.
3. **Rett den bekreftede årsaken.** Innenfor oppdraget, endre ett relevant ledd og prøv berørt inngang på nytt. Samme feilsignal etter et nytt forsøk taler for å revurdere hypotesen. Gjenta bare når det er en konkret grunn, som endret fase, input eller gyldig prøvebetingelse. Avslutt med hva som faktisk er rettet og hva som gjenstår å avklare.
4. **Verifiser utfallet.** Bruk samme forhold som utløste feilen og en vanlig rute der det er relevant. Før PASS, FAIL eller UNVERIFIED for den faktiske prøven, med revisjon og kort bevis. Git- og pakkekontroll kan verifisere verktøyleddet. Spilleropplevelse krever relevant spillprøve. Uavhengig arbeid kan fortsette mens en bestemt prøve venter.
5. **Gjør erfaringen tilgjengelig.** Legg hendelsen én gang i prosjektets eksisterende historikk. Bruk mønsteret nedenfor. Oppdater gjeldende oppgave hvis den har en åpen kontroll. Innarbeid et varig, gjenbrukbart grep i skillens prosjektreferanse eller i verktøyet som eier kontrollen. Bruk det samme hendelsesbeviset som lenke.

```text
Dato, jobb, revisjon eller bygg:
Observasjon og forventet resultat:
Mistenkt eller bekreftet årsak og bevis:
Rettet eller neste minste prøve:
Ny kontroll, faktisk utfall og det som gjenstår:
Ved neste lignende jobb: risiko → signal → kontroll → handling
```

## Når en regel bør bli en kontroll

Automatiser billige, stabile kontroller som forventet commit, kumulativ flettekonflikt, entydig prøveprofil og obligatorisk pakkeinnhold når de gir verdi i gjentatte jobber. Legg kontrollen hos verktøyet som eier steget. Bevis at den fanger et kjent feiltilfelle og slipper gjennom en gyldig kjøring. Følg prosjektets arbeidsdeling for tunge prøver. Håndtering av installasjon, gjenoppretting og sletting følger gjeldende prosjektregler og kjent eierskap.

For en generell arbeidsflyt på andre prosjekter, bruk [bibliotekets agentskift-laerdom](https://github.com/Tombonator3000/prosjektbibliotek/tree/main/skills/agentskift-laerdom). Prosjektets konkrete hendelser, verktøy og forutsetninger ligger i [prosjekterfaringene](references/signal47.md).
