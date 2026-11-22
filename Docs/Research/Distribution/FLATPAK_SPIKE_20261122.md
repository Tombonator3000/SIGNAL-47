# Flatpak-spike (SHIP-04), 22. november 2026

**Status: FORSLAG, IKKE VERIFISERT.** Skrevet uten nettbruk og uten at noe er bygd eller kjørt. Versjonsnumre, utvidelsesnavn og flagg under er fra hukommelsen og må kontrolleres mot Flatpaks og Freedesktops dokumentasjon før et første bygg. Flatpak er ikke valgt som eneste pakkeformat; generisk Linux er fortsatt målet ([LINUX_RUNTIME](../../Active/Guides/LINUX_RUNTIME.md)). Spiken erstatter ikke rotårsaksarbeidet i PLAY-31-38.

Utkast til manifest: `Tools/flatpak/com.example.Signal47.yml` (plassholder-id `com.example.Signal47`; ekte id avgjøres av Tom, helst et domene han eier).

## Valg i utkastet

| Tema | Forslag | Usikkerhet |
|---|---|---|
| Runtime | `org.freedesktop.Platform` 24.08, `org.freedesktop.Sdk` 24.08 bare hvis noe skal bygges; ferdig pakket spill trenger bare Platform | At 24.08 ennå støttes når vi leverer, og at Unreal-bygget lenker mot glibc/libstdc++ som finnes der |
| Nvidia | Utvidelsespunktet `org.freedesktop.Platform.GL` med `GL.nvidia-<versjon>`; Flatpak velger selv den som matcher vertens driver. `GL32` trengs bare for 32-biters, ikke her | Navnet på drivergrenen må være lik vertens (f.eks. `nvidia-5xx-xx`); mismatch gir programvaretegning eller feil ved oppstart |
| Vulkan | Vulkan-lasteren ligger i Platform; Nvidias ICD kommer fra GL.nvidia-utvidelsen. Tilgang `--device=dri` | Om ICD-filen i utvidelsen blir funnet (`VK_ICD_FILENAMES`/`VK_DRIVER_FILES`) |
| Vindu | `--socket=wayland` og `--socket=fallback-x11` (pluss `--share=ipc` for X11/MIT-SHM) | Unreal-SDL-valget (`SDL_VIDEODRIVER`) under niri og XWayland; fokus og pekerlås (mus) |
| Lyd | `--socket=pulseaudio` (PipeWire-pulse på verten dekker dette). Ren PipeWire-socket trengs ikke for SDL/Unreal | Latens, valg av utgangsenhet, mikrofon ikke brukt |
| Inndata | `--device=all` gir `/dev/input` og gamepad (joydev, evdev); smalere alternativ er `--device=input` (nyere Flatpak, må kontrolleres) | Gamepad via udev under sandkasse; Steam Input hvis aktuelt |
| Lagring | Ingen hjemmemappetilgang. Spillet skriver `Saved` under appens egen data: `$XDG_DATA_HOME` = `~/.var/app/<id>/data`. Start med `-SaveToUserDir`-ekvivalent eller sett `XDG_DATA_HOME`/`HOME` slik at Unreal bruker det | Hvor Unreal på Linux faktisk legger `Saved` og sti til installerte standardfiler (vi bevarer dem, se CLAUDE.md om pakkebygg); lagringer må overleve oppdatering |
| Nett | `--unshare=network` (ingen nettbruk i spillet) | Ingen kjente avhengigheter, men krasjrapport-opplasting må være av |
| Diskstørrelse | Spillfilene er store; Flatpak kopierer inn i `/var/lib/flatpak` eller `~/.local/share/flatpak` (OSTree, delt og komprimert) | Ekstra plass og byggtid; følg diskregelen (minst 100 GB ledig etter pakking) |
| Kilde | `type: dir`/`archive` fra det verifiserte pakkebygget, aldri fra Git (store filer, kjøpte assets) | Kjøpte biblioteker må ikke komme med i en offentlig repo-/bygg-kilde |

## Ting Flatpak ikke løser
- Vulkan-feilene (Xid 109 `VK_ERROR_DEVICE_LOST` med `-RenderOffscreen`, VRAM) ligger i drivere og spillkode, ikke i pakkeformatet. En sandkasse kan også skjule dem.
- Vi dokumenterer ikke noe som «virker». Alt under er en testliste.

## Må prøves på Arch / niri / Nvidia (Toms maskin)
1. `flatpak install` av `org.freedesktop.Platform//24.08` og riktig `GL.nvidia-*` (samme gren som `nvidia-smi` viser). Noter versjonen som ble valgt.
2. Bygg fra manifest med `flatpak-builder`; kontroller at bygget ikke trenger nett etter at kildene er hentet (manifestet har ingen nett-kilder).
3. Start: `flatpak run com.example.Signal47`. Sjekk i loggen at Vulkan-enheten er Nvidia (ikke llvmpipe) og at ICD ble funnet.
4. Vindu: Wayland-vindu under niri uten XWayland; så med bare X11 (`--nosocket=wayland`). Fullskjerm, flytting mellom skjermer, musefangst og fokus (jf. testvinduer på venstre skjerm).
5. Lyd: lyd ut via PipeWire-pulse, bytte av utgangsenhet midt i spill, ingen knitring ved start og pause.
6. Inndata: mus, tastatur, gamepad (hot-plug), F10-menyen.
7. `Saved`: kjør en natt, avslutt, kontroller at lagringer og autosave ligger under `~/.var/app/<id>/data` og ingenting skrives til `~` ellers (`flatpak override --show`, `inotifywait` eller sammenlign før/etter). Oppdater pakken og kontroller at gamle lagringer laster.
8. Ytelse: samme målinger som installert bygg (High/Low, 1080p) side om side; Flatpak skal ikke koste mer enn noen få prosent.
9. Minne og VRAM: spillet er på 6,5 av 10 GB i dag; sjekk at sandkassen ikke endrer det.
10. Krasj: framprovoser en feil og kontroller at `.debug`/`.sym` følger med og at krasjrapporten gir lesbar stack.
11. Avinstaller: `flatpak uninstall --delete-data` fjerner bare appens egne data.
12. Et annet Linux-oppsett (f.eks. Fedora/GNOME Wayland med Nvidia eller AMD med Mesa) før noen levering vurderes.

## Neste steg om Tom vil gå videre
Velg ekte app-id, kontroller versjonene i tabellen mot Flatpak-dokumentasjonen, kjør punkt 1 til 3 på én gang, og noter resultatene her uten å endre status til «verifisert» før de er sett.
