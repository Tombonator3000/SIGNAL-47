# SIGNAL / 47

Førstepersons UFO-etterforskning og skrekk i en åpen ørkenverden. Våren 1986 overtar du nattevakta ved radioobservatoriet SARO utenfor Caliche i New Mexico etter at forgjengeren har forsvunnet. Hold observatoriet i drift, følg sporene ut i ørkenen og kom deg hjem med bevisene. Grunnspillet, Freeform, har en fortellerbue over 30 netter.

Jobbsimulering, analogt feltarbeid, sniking og lett overlevelse. Gjeldende spillutgave utvikles i Unreal Engine.

## Finn frem

- **[Samlet game bible](Docs/Design/GAME_BIBLE.md)**: spillets identitet, gameplay og verden.

- **[Historien over 30 netter](Docs/Design/World/UFOHistorie30/README.md)** (spoilere)

- **[Start her](Docs/README.md)**: samlet dokumentoversikt.
- **[Status](Docs/Active/STATUS.md)**: hva som finnes på main, i testet kandidat, lokalt installert og offentlig nedlastbart.
- **[Todo](Docs/Active/TODO.md)**: åpne oppgaver.
- **[Beslutninger](Docs/Active/DECISIONS.md)**: gjeldende retning og planhierarki.
- [Unreal-prosjektet](unreal/README.md): utvikling, arbeidsregler og koordinering.

## Spill på Linux

[Komplett Linux-testutgave 18. desember 2026](https://github.com/Tombonator3000/SIGNAL-47/releases/tag/playtest-linux-2026-12-18) (versjon 0.9.336, UE 5.9.0, Freeform), x86-64 med Vulkan. Modeller, teksturer og lyd følger med. Du trenger verken Git, Unreal-editor eller separate Artifacts.

Last ned bare [Spill-SIGNAL47.sh](https://github.com/Tombonator3000/SIGNAL-47/releases/download/playtest-linux-2026-12-18/Spill-SIGNAL47.sh) til en skrivbar mappe og kjør:

```sh
bash Spill-SIGNAL47.sh
```

Den henter og kontrollerer alle spillarkivene automatisk, om lag 8 GB. Beregn minst 24 GB ledig plass. RTX 50-serien velger automatisk Vulkan `descriptor_buffer` for å unngå svart bilde/blinking ved oppstart (`--descriptor-buffer`/`--descriptor-heap` kan også overstyres manuelt). Prøv først vanlig oppstart; `--wayland` tvinger Wayland, mens `--x11` krever XWayland/DISPLAY i en Wayland-økt. Ved feil kan `--sjekk` eller `--rapport` kjøres. Behold gammel `Linux/Signal47/Saved` før oppdatering. [Detaljer og kontrollgrunnlag](Docs/Evidence/UnrealDeliveries/DOWNLOAD_LINUX_2026-10-29.md).

[Linux-krav, riktig startfil og feilsøking på Arch/niri](Docs/Active/Guides/LINUX_RUNTIME.md). `Signal47.sh` ligger inne i spillmappen; vedlegget som lastes ned heter `Spill-SIGNAL47.sh`.

## Kilder, design og historikk

[Design](Docs/Design/README.md), [undersøkelser](Docs/Research/README.md), [bevis og leveringer](Docs/Evidence/README.md) og [arkiv](Docs/Archive/README.md) er atskilt. Unity bevares som historisk referanse; nettutgaven ble fjernet 18. november 2026 og finnes bare i Git-historikken. Nye spillendringer gjelder Unreal. Lisensierte assets holdes utenfor offentlig Git. [Kreditering og ressurser](Docs/THIRD_PARTY_NOTICES.md).

[Tidligere blandet rotintroduksjon](Docs/Archive/Superseded/README-before-docs-organization.md) er bevart, med eldre nett-/Unity-startoppskrifter og leveringsbeskrivelser.
