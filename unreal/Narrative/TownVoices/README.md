# Byfolkets egne stemmer

TODO VOICE-DESIGNED-20261123: visesheriffen, betjenten på bensinstasjonen og de andre i Caliche som bare hadde tekst, får egne designede stemmer, slik Dale (`dale_de_design`) og Earl (`radiohost`) har. De gamle stemmene `stack` (visesheriffen), `stanton` (betjenten) og `lynch` (suvenirmannen) var kloner av virkelige personer og ble fjernet 9. og 22. november. Her lages ingen kloner: bare ren stemmedesign i OmniVoice (kjønn, alder, tonehøyde og amerikansk aksent), med identitetsprøver skrevet for prosjektet.

## Roller og stemmer

Rollen er personens id i `FS47Caliche` (`S47Caliche.cpp`, `People()`) og stemmens navn i banken. Den står i `FS47NpcDialogue::CharacterSpeakers`.

| Rolle | Taler | Valgt kandidat (agenten, ikke lyttet) | Tagger | Alternativ |
|---|---|---|---|---|
| `deputy` | THE DEPUTY | `deputy_flat` (`7b205063`) | mann, ung voksen, lav, amerikansk | `deputy_tired`: middelaldrende, middels |
| `attendant` | THE ATTENDANT | `attendant_dry` (`4d0520a0`) | mann, middelaldrende, lav, amerikansk | `attendant_old`: eldre, middels |
| `radio_woman` | THE WOMAN | `woman_low` (`963714f4`) | kvinne, middelaldrende, lav, amerikansk | `woman_old`: eldre, middels |
| `souvenir_man` | THE SOUVENIR MAN | `souvenir_teller` (`e88865d5`) | mann, eldre, middels, amerikansk | `souvenir_bright`: middelaldrende, høy |

OmniVoice har ingen tag for sørvestlig aksent, for hes stemme eller for trøtt stemme. «Flat og trøtt-høflig» må komme fra alderen, tonehøyden og den rolige identitetsprøven. Valget er gjort etter ASR på tre prøvelinjer per kandidat. Ingen har lyttet, så stemmene er **UNVERIFIED**. Tom velger etter lytting: `create_profiles.py --pin ROLLE KANDIDAT`, og deretter `session.py --role ROLLE` for nye takes.

Earl har allerede sin egen stemme (RadioHostVoice, settet `town`) og er ikke med her.

## Filer

- `paths.py`: rollene, banken `townvoices` og hvor spillets lydløype ligger (hovedkopien i en sparse worktree).
- `build_manifest.py` og `manifest.json`: alle replikkene fra rollene i `People()`, med fil:linje. Lik tekst hos samme rolle blir `alias` og deler take. Kjør `--check` etter tekstendringer.
- `casting.json`, `profiles.json` og `provenance.json`: kandidater, festet profil per rolle, og kilde og lisens (OmniVoice-vektene er CC-BY-NC).
- `create_profiles.py`: lager kandidatene (GPU). `--pin ROLLE KANDIDAT` fester valget.
- `generate.py` og `verify.py` (`--role ROLLE`): kveldspakkens løype som for Dale og Earl. Den bruker -20 dBFS aktiv RMS, 48 kHz PCM16 mono og ASR. Takes skrives til `~/.cache/signal47-town-voices/<rolle>/<stemme>/`. Metadata for den festede stemmen ligger i `<rolle>/` her (`generation.json`, `retakes.json`, `verification.json`, `takes.json`, `asr-review.json`, `speech-overrides.json`).
- `session.py`: én GPU-økt under motorreservasjonen. Den starter VoiceStudio, lager alle linjer, kjører ASR og gir høyst to omtak. Så synker den til `Content/Audio/TownVoices/<rolle>` og stopper serveren. Til slutt kjører den `catalog.py` og Raw-importen på CPU.
- `catalog.py` og `catalog.json`: banken `townvoices` (stemme = rolle, tekst, fil, varighet, hash, talestart og -slutt). `--import-raw` kopierer til `Content/Audio/Raw/voice/townvoices/` og legger banken inn i `voices.json` uten å endre de andre. `audio-raw.py` kjører importen selv. `--self-test` prøver alt i en midlertidig mappe.

```sh
python3 build_manifest.py --check
q.py python3 session.py --audition          # kandidatene, tre prøvelinjer hver, ASR
python3 create_profiles.py --pin deputy deputy_flat
q.py python3 session.py                     # alle roller med festet profil
q.py python3 session.py --role deputy --retry DP_first_2 --more 2
python3 catalog.py --check
```

`q.py` er `~/.claude/skills/signal47-nattskift/scripts/q.py`. Finnes `~/.cache/signal47-town-voices/HOLD_CONTENT`, nekter `generate.py --sync` og `catalog.py --import-raw` å skrive under `Content/`. Det brukes mens en leveransekjede pakker fra hovedkopien.

## Status 25. november

61 av 64 replikker har take som består (64 unike, 4 alias). Visesheriffen har 17 av 19, betjenten 18 av 19, kvinnen 13 av 13 og suvenirmannen 13 av 13. Tre er godtatt i `asr-review.json`: SARO hørt som «Sorrow» (`DP_first_2`), og apostrofen falt bort i `AT_roads_2` og `RW_why`. Tre vises som tekst. `DP_again` («Back again.») er 0,35 dB for svak etter to seeds. `DP_map_1` hørtes som «write up *is* anything» etter fem seeds. `AT_old_1` («Towed a rig…») hørtes som «Toe to rig» og «Toda Reagan» etter fem seeds. Lytting er **UNVERIFIED**.

## Avspilling i spillet

`FS47NpcDialogue` (typen `ensemble`) leser nå banken `townvoices` (`BankFor` i `S47RadioVoice.cpp`), aldri den gamle `ensemble`. Den slår opp hver replikk på rolle og eksakt tekst. `FS47Caliche::Refresh` gir personen stemmen når id-en står i `CharacterSpeakers`. Mangler én replikk i et svar take, vises hele svaret som tekst, som før. Bryteren for karakterstemmer i innstillingene gjelder. Linjer som hadde stemme, er ikke endret: rollene hadde bare tekst siden 22. november. Derfor trengs ingen cvar.

Etter neste bygg og Raw-import må dette prøves i spillet: banking på hos visesheriffen (første gang og igjen), kartet med nålene, nattluka på bensinstasjonen med hosten midt i replikken, kvinnen på vaskeriet, suvenirmannen, og at «Replay voice» virker.
