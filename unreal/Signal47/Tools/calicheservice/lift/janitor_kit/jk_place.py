"""Plasseringer og strip-bokser for janitor_kit i tre-verdenens meter (X, hoyde Y, Z). Ren Python, ingen avhengigheter.
Kilde for tallene: eierens stasjon gs_shop.py:672-686 (lokal x + 8000), S47MidnightBackrooms.cpp DressJanitor(),
S47MidnightStation.cpp IncidentMop. FLO er butikkgulvet (ShopFloor 5.446 i koden, 5.4455 i kilden)."""
FLO = 5.446
IZ1 = 2077.78          # butikkens nordvegg innvendig (gs_interior.py:57)
PO = 0.004             # panelet staar 4 mm ut fra veggen
WALL_N = IZ1 - PO      # panelflaten bak brannslukkeren og hullplata

STRIP = [
    dict(what='brannslukker: sylinder, ventil, slange og veggbrakett',
         box_three_world_m=dict(x=[7976.16, 7976.44], y=[FLO + 0.58, FLO + 1.20], z=[2077.57, 2077.80]),
         materials=['M_ExtRed', 'M_Black', 'M_SteelDark']),
    dict(what='FIRE-skiltet over brannslukkeren (rod plate og hvite bokstaver)',
         box_three_world_m=dict(x=[7976.16, 7976.44], y=[FLO + 1.22, FLO + 1.68], z=[2077.74, 2077.80]),
         materials=['M_PaintRed', 'M_LetterWhite']),
    dict(what='vaskebotte: gul sylinder, vannflate, moppstrimler og skaft',
         box_three_world_m=dict(x=[7974.02, 7974.47], y=[FLO - 0.005, FLO + 1.49], z=[2077.19, 2077.768]),
         materials=['M_BucketYellow', 'M_Brine', 'M_Mop', 'M_WoodTop']),
]
