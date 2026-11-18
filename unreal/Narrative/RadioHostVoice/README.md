# 1420-vertens egen stemme

Tom ba 17. november om «a similar voice for 1420». Night Line på 1420 brukte banken `artbell`, en klone av en ekte radioverts stemme (VoiceStudio `494881fc`, opptak fra en minne-CD, uten samtykke). Etter regelen fra 9. november (Dale/Kinski) lager vi ingen kloner av virkelige personers stemmer. «Lik» betyr derfor lik i art: en oppdiktet nattradiovert på AM. Han er en mann i middelalderen med lav til middels baryton, varm, rolig og uten hast, litt ru og nær. Han skal ikke etterligne noen virkelig person.

`artbell` er merket `deprecated_for_new_lines` i `casting.json` her og i `web/production/artbell*/provenance.json`. De gamle filene står urørt. Profilen slettes ikke uten Tom.

## Status

Valgt 18. november av Tom etter lytting: `radiohost_weathered` (VoiceStudio `bd768c8b`, mann, eldre, lav stemme, amerikansk), festet som `profiles.radiohost` med `create_profiles.py --pin radiohost_weathered`. Den gjelder begge settene: 1420 (banken `radiohost`) og Earl i byen (banken `radiohost-town`). Det er fortsatt en original designet stemme uten referanse fra noen virkelig person. Første valg 17. november var `radiohost_low` (`95ebd117`), valgt av agenten uten lytting. De takene er laget på nytt og fjernet fra spillets banker. `retakes.json` ble tømt for de gamle omtakene.

Manifestet har 362 faste replikker og 78 klipp i tidsbanken (RADIO-CONTENT-20261118 la til 167 nye). Alle 440 er laget med den nye stemmen. 363 treffer eksakt i ASR etter normalisering, og 66 avvik er godtatt i `asr-review.json` (stavemåte, homofoner, sammentrekninger, tall som sifre og Caliche). Hele tidsbanken har takes: hver time og hvert minutt (uten 47) setter sammen et stasjonsrop. 4 av 6 stasjonsrop med klokkeslett har stemme. `NL_calls2` og `NL_op_on` vises som tekst, fordi ASR ikke hører «It's» på slutten av rammene deres. 11 er uløste og vises som tekst: `NL_h28_host`, `NL_f04_host`, `NL_f06_host`, `NL_ad01`, `NL_sid24`, `NL_sid26`, `AM_am07`, `AM_am11`, `AM_am48`, `TF_calls2_before` og `TF_op_on_before`. Banken `radiohost` har 429 klipp. Earl i byen har alle 16 (3 godtatte avvik i `town/asr-review.json`). Noen korte tidsord ga stillhet på første seed og fikk neste (`session.py` gjør det selv nå). `TB_h02` sendes som «Two.» og `TF_calls1_before` som «It's,» (`speech-overrides.json`). Etter beskjed fra koordinatoren fikk de uløste linjene opptil tre omtak mer enn de vanlige to (`session.py --retry ID... --more 3`). Prøve: `~/scratch-bm/radiohost-20261118/sample-weathered.wav`. Lytting av alle linjer og uttalen av Caliche er **UNVERIFIED**.

Ikke dekket (bare tekst): 91 maler med deler som byttes ut når spillet kjører. Det gjelder plateintroduksjoner (8 x 30 plater), kunngjøringer, veimeldinger, vær og omtale av forrige natt.

GPU-arbeid kjøres bare med `session.py`. Den tar motorreservasjonen, starter VoiceStudio, lager og kontrollerer takes, stopper serveren og slipper først da reservasjonen (som `DaleVoice/session.py`).

## Kandidater

Står i `casting.json` under `profiles.radiohost.candidates`, med kilde og lisens i `provenance.json`. Alle er ren stemmedesign i OmniVoice: kjønn, alder, tonehøyde og amerikansk aksent. Identitetsprøven er ny tekst skrevet for prosjektet. Det finnes ikke noe menneskeopptak eller referanse, og den gamle klonens lyd er ikke brukt.

| Kandidat | Tagger |
|---|---|
| `radiohost_low` | mann, middelaldrende, lav stemme, amerikansk |
| `radiohost_deep` | mann, middelaldrende, svært lav stemme, amerikansk |
| `radiohost_weathered` | mann, eldre, lav stemme, amerikansk |

OmniVoice tar bare faste egenskaper. Varm eller ru stemme kan ikke bestilles. Det må komme fra alder, tonehøyde og den rolige identitetsprøven.

## Filer

- `build_manifest.py` og `manifest.json`: alle replikkene verten sier i Freeform, med fil:linje. Kildene er `S47NightLine.cpp`, `BOY_CALL` og `SIGN_OFF_SEQ` i `S47Radio.cpp`, Earls svar i `S47BigNight.cpp` og `S47RadioTips.cpp`, og regissørlinjer med `who: radio`. Status `voice` får en take, og `alias` deler take med lik tekst. `template` har deler som byttes ut når spillet kjører (sted, dag, plate, vær) og vises som tekst. `story` er Storys egen løkke og lages ikke. `time_part` og `time_frame` er tidsbanken: timer, minutter og ordene rundt `{time}` i stasjonsropene. Kjør `--check` etter tekstendringer.
- `create_profiles.py`: lager kandidatene i VoiceStudio (GPU). `--pin NAVN` fyller inn valget i `profiles.radiohost`. Den nekter alt som ikke er stemmedesign.
- `generate.py` og `verify.py`: kveldspakkens løype over manifestet, som for Dale. Det betyr OmniVoice, engelsk, seed 42 og `retakes.json`, -20 dBFS aktiv RMS, topp høyst -2 dBFS, trimming, 48 kHz PCM16 mono og ASR. Filene skrives til `~/.cache/signal47-radiohost-voice/<stemme>/`. `verify.py` leser tall som radio sier dem: 1420 blir «fourteen twenty» og 2:05 blir «two oh five». Ellers er sammenligningen den samme.
- `catalog.py` og `catalog.json`: banken `radiohost`, med tekst, fil, varighet, hash og talestart/-slutt fra `takes.json`. Tidsmalene og tidsbanken har samme form som den gamle banken, så `FS47RadioVoice::Resolve` setter sammen stasjonsropet for hvert minutt. `--import-raw` kopierer takene til `Content/Audio/Raw/voice/radiohost/` og legger banken inn i `voices.json` uten å endre de andre. `--self-test` prøver alt i en midlertidig mappe. `audio-raw.py` kjører importen selv etter at den har bygd `voices.json` på nytt.
- `paths.py`: finner `unreal/Signal47` med `Content/Audio`. I en sparse worktree uten lydmappen brukes hovedkopien.

```sh
python3 build_manifest.py --check
q.py python3 session.py --audition          # kandidatene, fire prøvelinjer hver, ASR
python3 create_profiles.py --pin NAVN
q.py python3 session.py                     # alle linjer, ASR, høyst to omtak, sync, katalog, Raw-import
q.py python3 session.py --retry ID...        # bare disse: omtak (høyst to i alt, --more N for flere), ASR, sync, katalog
python3 catalog.py --check
```

`q.py` er `~/.claude/skills/signal47-nattskift/scripts/q.py`.

## Avspilling i spillet

`FS47RadioVoice` med typen `host` (FS47Radio::HostBank) leser nå banken `radiohost` (`BankFor`, RADIOHOST-20261117), aldri `artbell`. Mangler en linje take, vises den som tekst med stasjonens prat-lyd, slik det var for alle linjer uten opptak. Bryteren «Earl, 1420 AM (radio host)» i innstillingene gjelder som før.

Etter neste bygg og Raw-import må dette prøves i spillet: 1420 fra klokka åtte (åpningsropet og timeropet), en innringer med Earls svar, guttens anrop, nedtrappingen ved fire, og at underteksten følger talen.

## Earl i byen

Lagt til 18. november (EARL-TOWN-20261118). Når man møter Earl ved døra til 1420 i Caliche (personen `host` i `S47Caliche.cpp`, `FS47EarlDialogue`, typen `earl`), leste spillet før banken `artbell-town`, den samme klonen. Nå leser typen `earl` banken `radiohost-town` (`BankFor`). Den har samme designede stemme og samme profil `radiohost`. Mangler en av Earls linjer i et svar take, vises hele svaret som tekst. Spillet faller aldri tilbake til klonen. Selvprøven i `S47RadioVoice.cpp` feiler hvis en type leser en `artbell`-bank.

Linjene står i `manifest.json` som pakken `town` (16 linjer, `TW_*`, kanal `room`). `build_manifest.py` leser dem fra personen `host` i `S47Caliche.cpp`. Pakken har sin egen bank fordi den er egne samtaler ansikt til ansikt, slik `artbell` og `artbell-town` var delt. Den har ingen tidsbank.

Alt går gjennom de samme skriptene med `--set town` (eller `SIGNAL47_RADIOHOST_SET=town`). Metadata ligger i `town/` (`generation.json`, `retakes.json`, `verification.json`, `takes.json`, `catalog.json`, `speech-overrides.json`). Takes ligger i `~/.cache/signal47-radiohost-voice/town/radiohost/` og synkes til `Content/Audio/RadioHostTownVoice`. Raw-importen går til `Content/Audio/Raw/voice/radiohost-town`, og `audio-raw.py` importerer banken selv.

```sh
q.py python3 session.py --set town        # 16 linjer, ASR, høyst to omtak, sync, katalog, Raw-import
python3 catalog.py --set town --check
```

`speech-overrides.json` sender «eighty-one» til stemmen for «'81». Teksten i spillet er uendret. Lytting er **UNVERIFIED**.
