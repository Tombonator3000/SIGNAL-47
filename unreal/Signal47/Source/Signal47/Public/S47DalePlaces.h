#pragma once
#include "CoreMinimal.h"

class US47Main;

// DALE-PLACES-20261124 (Tom, 24 November: «Dale burde også ha noe å si om lyset i låven og de andre stedene HVIS spilleren bruker
// walkie-talkien der noe skjer»). Called on the walkie while something is going on where the player stands (a happening of
// FS47Happenings, its unease, a Director event in this scene, the Alderete barn's light, a visit in the farm's yard) or within
// JustOverS after it, Dale says a word about THAT: what to do, never what it is (S47PredecessorText WalkieLines "place_*"). One
// special line a call, in this order: the walkie's noise warning (S47WalkieNoise), this, the lights (S47DaleLights). Once an event;
// never the same line twice in a row, and not again the same night while another fits. His ordinary replies also never repeat
// word for word on consecutive calls (Variant: "array", "array_2" ...). s47.dale.PlaceHint 0: as before.
// DALE-SCEN-20261125: a scenario play running where the player stands (S47ScenLive::IsLiveAt) is such an event too, once a night.
namespace S47DalePlaces
{
 SIGNAL47_API bool On();
 enum class EBucket : uint8 { Light, Sound, Animals, Machine, Array, Door, Place, Trace, None, Num };
 SIGNAL47_API const TCHAR* BucketName(EBucket B);
 constexpr double JustOverS=1080.;   // game seconds after it was last live where the player stood: about a real minute
 constexpr double HereM=250.;        // within this of a happening's place (road-local), or it was seen
 // The bucket of an event id (every id of FS47Happenings::Ids, FloorIds, FS47FreeformDirector::EventIds and the two of this file:
 // "alderete_barn", "farm_visit"), and its own lines' key if it has them ("barn", "windmill", ...); false: an id nobody listed.
 SIGNAL47_API bool Of(const FString& Id,EBucket& OutBucket,const TCHAR*& OutSpecial);
 // The walkie table's ids for a bucket and for a special key.
 SIGNAL47_API TArray<FString> BucketLines(EBucket B);
 SIGNAL47_API TArray<FString> SpecialLines(const TCHAR* Special);
 SIGNAL47_API TArray<FString> AllLines();
 // DALE-SCEN-20261125: the scenario plays' lines (scen_*), each scenario's own under its id (S47ScenLive::Id) as the special key.
 SIGNAL47_API TArray<FString> ScenLines();
 // His line for this event: its own lines first, then its bucket's, not one said tonight while another fits, never Last.
 SIGNAL47_API FString Pick(const FString& Id,const FString& Last,const TSet<FString>& Tonight,uint32 Roll);
 // What is going on where the player stands now: its id and a key for this one time of it (once an event). False: nothing.
 SIGNAL47_API bool LiveNow(US47Main* M,FString& OutId,FString& OutKey);
 // His ordinary reply Id said again: the next of its words (Id, Id_2, ...) that is not Last.
 SIGNAL47_API FString Variant(const TCHAR* Id,const FString& Last,uint32 Roll);
 // Which special line a call gets: 0 none, 1 the noise warning, 2 the place, 3 the lights (the order they are asked in).
 SIGNAL47_API int32 Order(bool bNoise,bool bPlace,bool bLights);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
