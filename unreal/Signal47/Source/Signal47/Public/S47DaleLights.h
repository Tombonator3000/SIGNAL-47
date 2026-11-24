#pragma once
#include "CoreMinimal.h"

// DALE-ORBHINT-20261124 (Tom, 24 November: «hvis spilleren prøver walkien med Dale, gi et hint om lysene da»). Called on the walkie
// soon after the low lights were seen (the dusk orbs in view or close by, startled, or the one seen away on the land), Dale answers
// with a word about them instead of his grumble: practical, short, never what they are (S47PredecessorText WalkieLines "lights_*").
// At most once a sighting and twice a night; asleep, gone home, had enough or on the big night he stays as silent as before
// (FS47Predecessor::DaleReply first). WALKIE-NOISE-20261124: a call that carried to something out there is answered first with his
// warning (S47WalkieNoise), and then no lights word on the same call. s47.dale.OrbHint 0: his ordinary replies, as before.
namespace S47DaleLights
{
 SIGNAL47_API bool On();
 // Game seconds: 18 minutes of the clock, about a real minute at its pace (a visit of five real minutes is an hour and a half).
 constexpr double WindowS=1080.;
 constexpr int32 PerNight=2;
 struct FState
 {
  double SeenClock=-1e9;
  int32 Sighting=0,Hinted=0,Night=0,Tonight=0,Last=-1;
  bool bAway=false;
 };
 // The lights are seen now: the same sighting while they stay in sight, a new one after WindowS or of the other kind.
 SIGNAL47_API void Seen(FState& S,double Clock,bool bAway);
 SIGNAL47_API bool InWindow(double SeenClock,double Now);
 SIGNAL47_API bool May(const FState& S,double Now,int32 Night);
 // Index into Ids(): the first time his first word, out on the land the searching one, else by the week, never Last again.
 SIGNAL47_API int32 Pick(int32 Week,bool bAway,bool bFirst,int32 Last,uint32 Roll);
 SIGNAL47_API TArrayView<const TCHAR* const> Ids();
 // May, then Pick, marked as said: the id of his line, or null (his ordinary reply).
 SIGNAL47_API const TCHAR* Take(FState& S,double Now,int32 Night,bool bFirst,uint32 Roll);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
