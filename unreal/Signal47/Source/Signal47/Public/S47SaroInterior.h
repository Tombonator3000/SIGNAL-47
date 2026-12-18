#pragma once

#include "CoreMinimal.h"

class AS47Web;

// Unreal-only circulation correction. Original story handles and door indices remain intact.
namespace S47SaroInterior
{
 bool Build(AS47Web* World);
 bool Audit(AS47Web* World, TArray<FString>& Lines);
 // Semantic indoor space only. This does not grant entry into the locked office.
 bool ContainsPassingBay(AS47Web* World, const FVector& Position);

 // ROOM-VIS-20261124 (Tom, 24 November, 0.9.201: «står man i døråpningen til toalettet ser man gjennom hele toalettet og rett ut»).
 // The annex has no windows, so US47Main draws annex.interior (the corridor, the records room, the office's and the restroom's
 // insides) only while the player stands in one of its zones. The restroom's doorway fell between them: the corridor's zone ends at
 // x 1.75, its end wall's face is at 2.0, and the restroom counts from 2.0 (only with the leaf open past .3) or from its room at 2.30,
 // while its threshold walk zone (S47SaroToilet: x 1.20..2.90, open leaf) lets the player stand at 1.75..2.0. There the whole interior
 // was hidden, and the restroom's own shell, drawn only from outside, let the yard show through. The bands below are each annex
 // door's opening with its reveal and a margin into both rooms: in one, the interior is drawn whatever the zones say.
 // s47.saro.RoomVisBands: 1 (default) the bands count, 0 the zones alone (the behaviour up to 0.9.201).
 struct FDoorBand { const TCHAR* Id; double X0, X1, Z0, Z1; };
 TConstArrayView<FDoorBand> DoorBands();
 bool BandsOn();
 // Which band (Id) holds (X, Z), or nullptr.
 const TCHAR* DoorBandAt(double X, double Z);
 // Pure: the annex interior drawn at (X, Z), from the inside zones (min x, max x, min z, max z) and, with bBands, the door bands.
 bool InteriorDrawnAt(double X, double Z, TConstArrayView<FBox2D> Inside, bool bBands);
 // Every annex door: the eye in the middle of the opening and .3 m to either side (through it and along it) draws the interior.
 bool SelfTest(TArray<FString>& Lines);
}
