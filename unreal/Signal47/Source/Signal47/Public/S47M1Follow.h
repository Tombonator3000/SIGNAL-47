#pragma once
#include "CoreMinimal.h"

// M1-FOLLOW-20261122 (S47M1Follow.cpp): the cvar s47.m1.Follow (default 1) holds this round's changes. 0 = as before.
//  (a) a small sound at SARO leaves its notebook line and pencil mark, and the player's thought, a few seconds after the cue, and only
//      if the player could perceive it; the thought fits a sound (no "marks" line).
//  (b) three of the small sounds are read by another system the next day: the printer line (morning sheet), the one phone ring
//      (Dale's next errand call), the antenna's creak (the array PC's maintenance line).
class US47Main;
class FS47FreeformSession;
namespace S47M1{SIGNAL47_API bool Follow();}
namespace S47M1Follow
{
 SIGNAL47_API void QueueSmallTrace(US47Main* M,const FString& Id);   // called by FS47Happenings::SmallTrace
 SIGNAL47_API bool Firing();                                          // true while a queued trace is being let through
 SIGNAL47_API void Step(US47Main* M,double Dt);
 SIGNAL47_API FString SheetLines(const FS47FreeformSession& F,int32 Night);   // lines for the morning sheet of that night
 SIGNAL47_API FString DaleLead(const FS47FreeformSession& F,int32 Night);     // what Dale says first on the evening call; does not mark it said (M1-FOLLOW-20261122 review)
 SIGNAL47_API void DaleLeadSaid(const FS47FreeformSession& F,int32 Night);      // call once the walkie message went out: marks the ring said and logs
 SIGNAL47_API FString MaintenanceNote(const FS47FreeformSession& F,int32 Night); // for the array PC's line; empty when nothing
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
