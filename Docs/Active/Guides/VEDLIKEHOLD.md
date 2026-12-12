# Vedlikehold av SIGNAL / 47

**Status** Gjeldende · **Gjelder** Lokal gjennomgang og opprydding · **Sist kontrollert** 12. desember 2026

[Arbeidsliste](../TODO.md) · [Arbeidsdeling](../../../unreal/OPPGAVER.md) · [Leveranser](../STATUS.md) · [Tidligere bygg](../../Archive/STATUS_til_0.9.331.md)

## Ved oppstart

Les dagens arbeidsliste, den nyeste statusoppføringen og avtalt arbeidsdeling. Kontroller hvilken gren, commit og arbeidskopi du faktisk er i. Ved historietvil les [vedtakene](../DECISIONS.md), [spillbibelen](../../Design/GAME_BIBLE.md) og den aktuelle natta i [Freeform](../../Design/World/UFOHistorie30/README.md). Eldre designbibler, testrapporter og installasjonsnotater beskriver sin egen versjon. Slå opp i dem når du trenger et bestemt bygg eller et kildebevis.

## Mens migreringen pågår

Kjør fra prosjektroten. Kommandoene nedenfor leser lokal tilstand. De kontakter ingen ekstern tjeneste.

~~~sh
git worktree list
git --no-optional-locks status --short --branch --untracked-files=all
python3 -B Tools/maintenance/repo_audit.py
python3 -B Tools/docs/check_docs.py --baseline Docs/Archive/link-baseline.json --map-json Docs/Archive/document-map.json
~~~

Kjør status i hver arbeidskopi. Kartlegg endrede, nye og mellomlagrede filer hver for seg. Ta en verifisert kopi utenfor repoen, inkludert originalene bak Git LFS. Før du deler en rapport, husk at repo_audit.py med --full viser lokale stier, grennavn og filnavn. Hvis stable er false må du hente en fersk oversikt. Sammenlign lenkefeil på samme commit, også med lokale filer utenfor Git. En lenke som krever en lokal fil, kan svikte ved neste utsjekk. Behold den opprinnelige referansemålingen.

## Etter verifisert migrering

1. Avklar hva som fremdeles brukes av editor, installasjon, pakkebygg, kontrollbilder og tilbakeføring. Mål plass før og etter. Vurder Cooked og StagedBuilds hver for seg, og behold siste verifiserte bygg til en ny pakking er prøvd. La lagringer, manuelle kart, kilder og prosjektbevis ligge. Unngå å rense hele Saved.
2. Kontroller hver gren mot valgt integrasjonsgren på nytt. Rapporten bruker HEAD i arbeidskopien du står i. merged_review betyr bare at spissen ligger i historikken og at ingen ekstern sporingsgren er satt. Sjekk også arbeidskopier, gjenopprettingspunkter, lokale innstillinger og pågående oppgaver. Bevar navn og full hash med en testet vei tilbake før eventuell fjerning. En ryddigere grenliste gir liten diskgevinst.
3. Gå gjennom hver stash med utgangspunkt, indeks, arbeidsfiler og eventuelle nye filer. Bevar uavklart arbeid. Kontroller Git LFS og sikkerhetskopi separat. En Git-hash alene inneholder ikke binærfilen bak en LFS-peker.
4. Unity er historisk referanse. Kartlegg opphav, lisenser, delte modeller, lyd og importverktøy før du vurderer flytting. Behold opprinnelige filer når verktøy eller dokumentasjon fortsatt peker dit.

## Før neste innholdsutvidelse

Følg én konkret hendelse fra signal via feltobservasjon til bevis og nattens konsekvens. Kartlegg hvilke systemer som starter den, hvem som eier lagringen, og hvem som skriver i OPS og saksmappa. Kontroller Freeform og bonusmodusene hver for seg. For kart må du sammenligne gammel generering og innbakt innhold i samme kameravinkel. Sjekk også dynamisk lasting, konfigurasjon, Blueprint-referanser og eldre lagringer før du fjerner kode eller ressurser.

Gjør én avgrenset endring om gangen. Kjør relevant bygg, selvtest, lagring og gjenopptak samt målrettet rute med ett ledig motorvindu. Registrer nyeste resultat i STATUS og legg testbevis med byggnummer i Evidence. En uavklart feil blir stående til den er kontrollert.
