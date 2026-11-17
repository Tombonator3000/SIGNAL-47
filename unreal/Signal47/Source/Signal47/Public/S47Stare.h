#pragma once
#include "CoreMinimal.h"
#include "S47NightTiers.h"

// LOOP-R10B (the critic, 17 November: «stare-freeze never happens in normal play»). The stare rule of LOOP-R4C, out of the figures'
// brain (S47AlienAI, Freeform use only behind -S47AlienAI) so that the real Freeform bodies keep it too: the director's watcher at the
// antennas (observer), the service yard's hunt (service_presence) and a field visit (FS47RoswellBrain through FS47RoswellGroup).
// From night BoldFrom a body looked at too long (Caught: more than StareSeconds) no longer runs: it freezes at least FreezeSeconds,
// and only when the player looks away does it move again, in towards KeepM; it runs only when the player comes within NearM.
// Only a full meeting's hour may hold it (S47NightTiers: from 02:00), and only a body a meeting owns: the shy ones that wander by
// on their own keep to running. Pure: no world. Bends the rule «they run when they are seen» (Docs/Active/DECISIONS.md, LOOP-R4C).
namespace S47Stare
{
 inline constexpr int32 BoldFrom=5;
 inline constexpr double StareSeconds=2.,FreezeSeconds=4.,KeepM=5.,NearM=3.5,LookAwayBelow=.6,CreepFor=40.;
 inline bool Bold(int32 Night){return Night>=BoldFrom;}
 // Seconds of stare, built up while looked at and lost twice as fast while not.
 inline double Look(double LookedAt,bool bWatched,double Dt){return bWatched?LookedAt+Dt:FMath::Max(0.,LookedAt-Dt*2.);}
 inline bool Caught(double LookedAt){return LookedAt>StareSeconds;}
 // Frozen long enough, and the player has looked away: it may move again.
 inline bool LetGo(double FrozenFor,bool bLookedAway){return FrozenFor>=FreezeSeconds&&bLookedAway;}
 // Whether a body holds the rule now: a meeting's own body in a live Freeform night, from night BoldFrom, in the full tier's hours.
 // LOOP-R13A (5): bAwayOutdoors (the player out in the county, S47NightTiers::AwayOutdoors) the county's full hour (AtPlace), as the
 // meeting itself had to begin there.
 inline bool Applies(bool bMeetingBody,bool bFreeformLive,int32 Night,double HourOfDay,bool bAwayOutdoors=false)
 {return bMeetingBody&&bFreeformLive&&Bold(Night)&&S47NightTiers::AtPlace(HourOfDay,Night,bAwayOutdoors)==ES47Allowed::Full;}
 // The group's gate (FS47RoswellGroup::Update): a controlled group (a meeting's) in Freeform with its rules live, at the world clock
 // Clock on night Night (FS47FreeformSession::NightOf).
 inline bool ForGroup(bool bControlled,bool bFreeform,bool bRulesLive,double Clock,int32 Night,bool bAwayOutdoors=false)
 {return bFreeform&&Applies(bControlled,bRulesLive,Night,FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.,bAwayOutdoors);}
}
