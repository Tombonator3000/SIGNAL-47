#pragma once
#include "CoreMinimal.h"

// FELT-0212: the field instruments as the player holds them, drawn over the view (1986 hardware, no modern HUD numbers):
//   the magnetometer's dial (bottom right): a needle that swings with the pull, a red band at the top of the scale where a fix can be
//   taken, a ring that fills while the player stands still in it; with the gear edge a fine second scale and "x0.8 RANGE" on the face.
//   the field recorder (bottom left): REC lamp, two turning reels, a VU needle that rides the sound and kicks when the tape catches
//   something the player did not hear.
// Each is shown while its Set is called (a frame's data is stale after 0.4 s and is not drawn). The widget adds itself to the game
// viewport on the first Set and again after a map change removed it.
namespace S47FieldInstruments
{
 struct FNeedle{float Pull=0,AngleDeg=0,Lock=0,Band=0;bool bFixed=false,bFine=false,bWander=false;};
 struct FTape{float Seconds=0,Level=0,Kick=0;int32 Take=0;bool bCaught=false;};
 void Needle(const FNeedle& N);
 void Tape(const FTape& T);
 // what was last set, for the self-tests (true while fresh)
 bool NeedleShown(FNeedle* Out=nullptr);
 bool TapeShown(FTape* Out=nullptr);
}
