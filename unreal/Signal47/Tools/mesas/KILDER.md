# Kilder og lisens, mesaer (MESAS-20261201)

Tom 1. desember 2026: «i alle fall få inn noen mesaer, og ikke bare runde fjellhauger». Han viste RealBiomes Desert Cliffs (Fab, betalt). Den pakken er ikke kjøpt og ikke brukt. Bildene hans var bare retning for uttrykket.

## Hva som er brukt
- **Form:** laget her, `build_mesas.py` (NumPy). Ingen skanning, ingen kjøpt eller uttrukket modell, ingen AI-generert modell.
- **Bakken under og rundt:** `range_R.npy` fra `Tools/freeformterrain/build_range.py` (USGS 3DEP, offentlig eiendom, og laget form; se `Tools/freeformterrain/KILDER.md`). Bare brukt til å sette mesaene ned i landet.
- **Materialet** (`import_mesas.py`, `M_S47_Mesa`) bruker bare teksturer som allerede ligger i `/Game/FreeformTerrain` og `/Game/Backdrop`:
  - `T_FF_RangeCliff_D` og `T_FF_RangeBasalt_D`: Poly Haven [Cliff Side](https://polyhaven.com/a/cliff_side) og [Dark Rock 02](https://polyhaven.com/a/dark_rock_02), CC0.
  - `T_FF_Range_C`, `T_FF_Range_M`, `T_FF_Range_B`, `T_FF_Noise`: laget i `Tools/freeformterrain` (fargen fra USGS NAIP, offentlig eiendom).
  - `T_GroundSand_D`, `T_GroundGravel_D`, `T4`: prosjektets egne bakketeksturer, som fjellmaterialet bruker.
- `M_S47_MesaRock` (lisensiert, utenfor Git) er **ikke** brukt.

## Hva som er laget og hva som er målt
- **Laget:** alt ved mesaene: plassering, plan, profil, skrenter, ur, sprekker, lag og farger.
- **Valgt mellom Toms bilder og landet:** basaltkappede mesaer nord og vest for veien (som rundt Socorro: La Jencia, Sevilleta), lys sandstein over røde lag (Abo-lignende) i sør og vest, nærmere Toms Desert Cliffs, men tørrere og blekere. Høyden (230-300 m over foten) er større enn de fleste ekte mesaene her, for å stå over de nære åsene fra øyehøyde, slik fjellene i `SM_FF_Range` også er forsterket (2,2 x).
- **Målt i denne fila (`build_mesas.py`):** at ingen del over landet kommer nærmere åpent lands kant (S47OpenLand) enn 0,8 km, at ingen ås i fjellmeshen stikker opp gjennom kappens skrent (mesaen heves da som helhet), og vinkelen fra toppen over horisonten fra SARO, motorveien og Caliche (`mesas.json`).

## Filer
| Fil | Innhold |
|---|---|
| `build_mesas.py` | Plasseringer og form, skriver `SM_S47_Mesas.glb` og `mesas.json` |
| `import_mesas.py` | Unreal-Python: `M_S47_Mesa` og `SM_S47_Mesas` (Nanite, uten kollisjon) i `/Game/Mesas` |
| `run_import_mesas.py` | Kjører importen gjennom produksjonslåsen; gå via `q.py` |

Kjøring: `python3 build_mesas.py --terrain <terreng-2026-11-07/freeformterrain> --out <mappe>`, så `python3 ~/.claude/skills/signal47-nattskift/scripts/q.py python3 run_import_mesas.py --root <mappe> --project <unreal/Signal47> --rock-json <freeformterrain>/range/range_rock.json --apply`.

I spillet: `S47Mesas.cpp`, `s47.look.Mesas` (1 standard, 0 som før), `-S47MesasOff`.
