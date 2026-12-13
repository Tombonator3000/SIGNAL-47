#pragma once
#include "CoreMinimal.h"
#include "S47AlienPath.h"

class US47Main;

// ALIEN-PATH-20261124: the one grid (S47AlienPath::FGrid) of the place the player is in, for every figure that finds its way over
// it: INVASION's (FS47DevWaves), Freeform's watchers and night-5 encounters (FS47DevWaves too), the Roswell bodies' routes
// (FS47RoswellWorld::Path). Read off the walk as it stands now: the enabled walk zones (a door's zone while the door is open: a
// shut door is no way through, for anyone), the walk's open land, the enabled colliders (not a door's lock or leaf), the zones under
// a roof. Its land is read once for a place, a slice a frame; when a door opens or shuts or something is moved, the rest is worked
// out again from the same land (a few milliseconds, once).
//
// Use: call Use(M) in each frame a figure wants it (that is its tick: 3 ms of reading at most); null until it is read, and where
// no room under a roof is found. Nothing here moves a body.
class SIGNAL47_API FS47AlienPathWorld
{
public:
 static const S47AlienPath::FGrid* Use(US47Main* M);
 // The ways in: twelve places round the grid's edge where a body may stand (for the audit and -S47InvasionPathTest).
 static const TArray<FVector2D>& Ways();
 // The audit of the grid as it stands (S47AlienPath::Audit), run when it was last read; and what it said.
 static bool AuditOk(); // false while a diagnostic audit is pending
 static void ShutdownAudit();
 // What was read, for the log.
 static FString Said();
};
