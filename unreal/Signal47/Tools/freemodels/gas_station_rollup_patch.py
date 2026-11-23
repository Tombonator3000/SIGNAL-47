"""GAS-BAY-DOOR-20261113: split the roll-up door's bottom bar, handle, hasp and padlock out of gas_station_Station into a part of
their own (RollUp), so the game can lift them with the door leaf instead of leaving them standing at the floor. Run once with
python3 -I on Tom's model source, then rebuild and reimport:
  python3 -I gas_station_rollup_patch.py /home/tom/Assets/signal47-free/own/gas_station/src
  blender -b -P src/gas_station.py   (from the model folder, when nobody plays; through q.py)
  S47_FREE_ONLY=gas_station bash unreal/Signal47/Tools/freemodels/import_free.sh
The part imports as gas_station_RollUp (split model, pivot "model": the same origin as Station, so at yaw 0 it sits where the old
boxes did). Idempotent: an already patched source is left as it is (exit 0)."""
import os
import sys

p = os.path.join(sys.argv[1], 'gas_station.py')
s = open(p).read()
if "Mesh('RollUp')" in s:
    print('already applied: RollUp is a part of its own; nothing changed')
    sys.exit(0)


def rep(a, b):
    global s
    assert s.count(a) == 1, (a[:80], s.count(a))
    s = s.replace(a, b)


rep("# ---------- the bay: the roll-up door, its hood and guides, the dock in front ----------\n",
    "# ---------- the bay: the roll-up door, its hood and guides, the dock in front ----------\n"
    "RU = Mesh('RollUp')   # GAS-BAY-DOOR-20261113: the bottom bar, handle, hasp and padlock, a part of their own that the game lifts with the door\n")
for a in ("S.box(BFX + 0.045, BFX + 0.085, RY0, RY0 + 0.07, RZ0, RZ1, 'M_Galv'",
          "S.box(BFX + 0.085, BFX + 0.11, RY0 + 0.28,",
          "S.box(BFX + 0.085, BFX + 0.11, RY0 + 0.02,",
          "S.box(BFX + 0.11, BFX + 0.14, RY0 + 0.0,"):
    rep(a, 'RU.' + a[2:])
rep("CH.build(MATS)]", "CH.build(MATS), RU.build(MATS)]")
open(p, 'w').write(s)
print('applied: RollUp is a part of its own')
