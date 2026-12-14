# Teknisk overlevering · UE 5.9.0

[Plan og sjekkliste](README.md) · 14. desember 2026 · Linux x86-64, Vulkan SM6, RTX 3080 10 GiB.

## Start her på utviklingsmaskinen

Bruk snarveien **SIGNAL 47 – UE 5.9 (spilltest)** eller kjør følgende én gang når motorvinduet er ledig. La en aktiv spilløkt stå. Start med New Game i Freeform ved første prøve.

```bash
D="$HOME/scratch-bm/wt-lift/unreal/Signal47/Saved/UE59"
cd "$D" && ./play59.sh
```

Dette er en privat, ignorert prøve i eksisterende wt-lift. Den ligger i Saved og må sikres før opprydding. Den bygger på et øyeblikksbilde av hovedarbeidet under utvikling av E6-LAMP1. Grenen som huser prøvefilene er ikke en komplett kilde til prøven. Startskriptene og de tunge ressursene ligger lokalt. Standardspillet, D336 og 5.9 har forskjellige profiler. TV-oppsettet er ikke bekreftet for 5.9.

- Motoren ligger under `~/.local/opt/UnrealEngine-5.9.0/Engine`. Behold `UnrealEngine-5.8.4` og standardlenkene til 5.8. ZIP-en ble kontrollert og fjernet etter installasjonen.
- `play59.py` bruker prosjektets reservasjon etter `q.py`, egen lås, `-game -S47Title -vulkan -windowed -ResX=1600 -ResY=900`, `-UserDir` under `$D/playprofile/` og separat logg `$D/play59.log`. Oppstarten reserverte 14 ubrukte shadertråder og rapporterte fire arbeidere.
- Første oppstart brukte RAM-cache under `/dev/shm/signal47-59-<uid>`. Den er flyktig. Ikke slett den under kjøring. Vent på ledig RAM og kontroller swap, VRAM og disk før neste tunge jobb. Unngå ny shaderbygging om unødvendig. Bruk vedvarende separat cache når det er plass.
- Kontroller `df -H . /dev/shm`, `free -h`, `nvidia-smi`, aktive jobber og `git worktree list`. Hold minst 100 GB ledig etter planlagt toppbruk. Unntaket ved installasjonen er utløpt. Det var rundt 101,6 GB ledig ved prøven. Pakking trenger mer arbeidsrom. Beskytt spillerdata, kjøpte ressurser og gjeldende installasjon. Ingen femte arbeidskopi.

## Bevis og begrensninger

| Lokal fil eller kontroll | Resultat |
|---|---|
| build.log og build2.log | Første stopp i UBA ved rename. Samlekompilering ga navnekollisjoner. To genererte narrative inkluderingsfiler måtte følge med. |
| build3.log til build5.log | Separat kompilering av 926 steg avdekket formatkrav i 5.9. Korrigerte blant annet FloorToInt, RoundToInt, CeilToInt og UE_ARRAY_COUNT brukt med %d. Endelig Signal47Editor Linux Development besto. |
| load.log og maps.json | NullRHI, exit 0. SARO_Observatory 634, Caliche_Town 1 100, CalicheCounty_Main 3 280. Ingen loggede Error. Varsler om TextureGraph, MCP og cachegraf. |
| rt.log og roundtrip.json | Lagret SARO i kopien, byttet til Entry og åpnet igjen. 634 like navn, GUID-er og XYZ. En etterfølgende ventefunksjon mistet __file__ og feilet etter resultatet. Fjernet fra gjentakingsprøven. |
| cold.log | Separat prosess, exit 0, COLD_REOPEN_59_OK 634. Dette dekker identitet og posisjon. Rotasjon, skala, materialer, spillkoblinger og alle andre kart må kontrolleres særskilt. |
| tools.json og toolsets.json | MCP svarte som unreal-mcp 5.9.0-61469031. initialize og tools/list ga call_tool, describe_tools, describe_toolsets og list_toolsets. Sistnevnte virket etter kartlasting på lokal prøveport 18059. Første forsøk uten sesjon og under lasting ble avvist. Ingen bekreftet AI-redigering eller visuell godkjenning. |
| play59.log | 20.31 CET title shown, 0 saves. 20.32 startup READY, 6 581 komponenter og 0 ventende shadere. 454,439 s er intern oppstartsmåling. Prosessen startet rundt 20.21. Ingen konklusjon om varm oppstart, FPS i felt, gjennomspilling eller pakket bygg. |

[Original.sha256](Original.sha256) er kontrollsummene fra 5.8-arbeidsmappen før prøven. Alle sju stemte etterpå. Privat SARO etter 5.9-lagring hadde SHA-256 `ae96365f7753751ea70d056e5959b19de12468d98841775f2c4f68f94738f2ce`. Det nye kartet må aldri kopieres tilbake til 5.8.

## Gjenskap på oppdatert kilde

1. Les gjeldende AGENTS, STATUS, TODO, DECISIONS, CURRENT_HANDOFF og arbeidskø. Registrer eier og revisjon. Ta vare på endret og usporet arbeid. Bruk en ledig godkjent kopi med egne skrivbare kart. Btrfs-reflink er egnet. Ikke bruk hardlenker, felles skrivbare mapper eller samme profil.
2. Utgangspunktet for [UE59.patch](UE59.patch) er lokal commit `adc11e807b0317db92b451dc854992d233cb78bd` på `codex/caliche-originalbutikk`. Den har 26 C++-filer og én prosjektfil i diffen. Patchen beholder stasjonsrettingene i dette utgangspunktet. Den er kontrollert med Git mot denne revisjonen. Det kjørte bygget var et tidligere arbeidsøyeblikk og må bygges på nytt med endelig kilde.
3. **Kontroller S47Props.cpp før alt annet.** Testkopien manglet siste vern for innelys som krysser romgrensen, avvisning av editorobjekter og retur til originale lys ved ugyldig feste. Behold siste 5.8-kode, inkludert S47StationLampMount.h og de oppdaterte Python-verktøyene. Sammenlign andre nye endringer etter revisjonen. Ikke erstatt hele Source med prøvemappen.
4. Kjør kontrollen under i roten av den isolerte utviklingskopien. Original.sha256 bruker lokal `5.8` i prosjektfilen. Revisjonen i Git bruker `UE_5.8`, så kontroller kartene separat. Ved annet avvik må du sammenligne og tilpasse i kopien. Aldri tving gjennom en avvist patch.

```bash
set -eu
M="$PWD/Docs/Migrering-5.9"
git status --short
git rev-parse HEAD
(cd unreal/Signal47 && grep '  Content/' "$M/Original.sha256" | sha256sum -c -)
git apply --check "$M/UE59.patch"
# Bare i isolert kopi med gjennomgått diff
git apply "$M/UE59.patch"
```

Hvis prosjektet allerede bruker lokal `5.8`, kontroller C++-delen med `git apply --check --exclude=unreal/Signal47/Signal47.uproject` og samme patchfil. Bruk tilsvarende unntak ved påføring og sett EngineAssociation til `5.9` kun i kopien. Overfør planmappen separat hvis kildegrenen mangler den.

5. Bevar katalogforholdet mellom Signal47 og Narrative. Ta med Source, Config, Build, Content, prosjektfilen, nødvendige Scripts og Tools samt Narrative/EveningShift/generated/EveningPackData.inl og Narrative/Freeform/generated/FreeformEvents.inl. Hent korrekt privat innhold lokalt og kontroller LFS. Ikke gjenbruk 5.8-Binaries eller Intermediate. Bygg med Linux-verktøykjeden v26 clang 20.1.8 fra 5.9. Prøven brukte følgende kommando med P satt til den isolerte prosjektmappen.

```bash
set -eu
E="$HOME/.local/opt/UnrealEngine-5.9.0/Engine"
Q="$HOME/.claude/skills/signal47-nattskift/scripts/q.py"
: "${P:?Velg den isolerte Signal47-mappen}"
python3 "$Q" "$E/Build/BatchFiles/Linux/Build.sh" Signal47Editor Linux Development \
  -Project="$P/Signal47.uproject" -MaxParallelActions=9 -NoUBTMakefiles \
  -NoDebugInfo -NoUBA -NoUBALocal -DisableUnity -NoPDB
```

6. Kjør [kartåpning](Tester/maps.py), [lagring på kopi](Tester/roundtrip.py) og [ny prosess](Tester/cold.py) i rekkefølge. Kopier skriptene til en isolert UE59-mappe ved siden av dens Signal47-undermappe. Velg en egen profil og én ny prosess per fil. Lagringsskriptet skriver til SARO i kopien. Det har fått ekstra vern mot feil prosjektmappe etter prøven. Bruk nye forventningsverdier bare etter godkjent kartendring. Ta vare på nye JSON-filer og logger lokalt.

```bash
set -eu
D="$(dirname "$P")"
test "$(basename "$D")" = UE59
test "$P" = "$D/Signal47"
for testnavn in maps roundtrip cold; do
  python3 "$Q" "$E/Binaries/Linux/UnrealEditor-Cmd" "$P/Signal47.uproject" \
    /Engine/Maps/Entry -ExecutePythonScript="$D/$testnavn.py" -nullrhi -nosound \
    -NoAutoSave -NoLoadLayout -NoAutoReimport -NoRestoreOpenAssetTabs \
    -asyncstaticmeshcompilation=0 -NoAssetRegistryCache -unattended -nop4 \
    -NoSplash -NoCrashDialog -UserDir="$D/verify-profile/" -abslog="$D/$testnavn.log"
done
grep 'COLD_REOPEN_59_OK' "$D/cold.log"
```

7. Test deretter Vulkan, vanlig spilling, Fortsett og pakket spill etter [M1–M7](README.md). Bruk egen kopi av eldre lagringer. Ikke kjør editor og Moonlight-spill samtidig. Ved feil, avslutt prøven normalt og start D335 med originalprofil. Behold testbevis, undersøk første feil og gjenta bare berørt del. Ikke slett den fungerende motoren.

## Oppdrag til neste økt

> Fortsett SIGNAL / 47 etter den dokumenterte 5.9-prøven. Sjekk først om Tom spiller. Finn siste lokale 5.8-revisjon og uferdig arbeid, verifiser lysrettingene og legg inn bare relevante 5.9-tilpasninger i en isolert kopi. Start på første åpne punkt i M1–M7. Beskytt D335 og eksisterende lagringer. Før kort bevis per bygg. Etter godkjent etappe 6 starter etappe 7 med operatørrommet. Søk alltid i prosjektbiblioteket og ressursoversikten, ved lyd også lydkartet. Gi Tom før/etter-bilder og spillbar prøve før bred utrulling.
