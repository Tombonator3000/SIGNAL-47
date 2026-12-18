#pragma once
#include "CoreMinimal.h"
#include "S47RedHill.h"
#include "S47Grade.h"
#include "S47Pump.h"
#include "S47Haulroad.h"
#include "S47CattleGuard.h"
#include "S47StrikeField.h"

class US47Main;

// DALE-SCEN-20261125 (S47DalePlaces): the scenario plays have no shared "live" flag of their own. Each one's existing state already says
// when it is running and where; this reads them, without changing any of them, so that Dale, called on the walkie where one is going on,
// has a word about it (S47PredecessorText WalkieLines "scen_<id>_<n>"): Red Hill (scenario M), the old grade (J), the pump at the water
// (K), the haul road (N), the cattle guard (B), Tafoya Flat in a storm (S47StrikeField) and wagon 23 with its set keyed open
// (FS47Predecessor). Read only; behind s47.dale.PlaceHint as the place lines are.
namespace S47ScenLive
{
 enum class EScen : uint8 { RedHill, Grade, Pump, Haulroad, CattleGuard, Tafoya, Wagon, Num };
 // "scen_redhill", "scen_grade", "scen_pump", "scen_haulroad", "scen_cattleguard", "scen_tafoya", "scen_wagon": the event id S47DalePlaces
 // knows it by, and the stem of its walkie lines.
 SIGNAL47_API const TCHAR* Id(EScen S);
 // How near its place the player must stand (road-local metres): the ridge's top is watched from farther off.
 constexpr double ReachM=250.,RedHillReachM=400.;
 SIGNAL47_API double ReachOf(EScen S);
 // Running, by each one's own phase (pure): the parts where something is out there, not the waiting or the morning after.
 SIGNAL47_API bool Running(FS47RedHill::EPhase P);
 SIGNAL47_API bool Running(FS47Grade::EPhase P);
 SIGNAL47_API bool Running(FS47Pump::EPhase P);
 SIGNAL47_API bool Running(FS47Haulroad::EPhase P);
 SIGNAL47_API bool Running(FS47CattleGuard::EPhase P);
 SIGNAL47_API bool Running(S47StrikeField::EPhase P);
 // Tafoya Flat is an area, not a point: the nearest point of it to the player (the player's own point inside it).
 SIGNAL47_API FVector2D NearestOfFlat(const FVector2D& Player);
 // One scenario as read now: running or not, its place (road-local), the night it belongs to.
 struct FNow{EScen S=EScen::Num;bool bRunning=false;FVector2D At=FVector2D::ZeroVector;int32 Night=0;};
 // The one live where the player stands: running, within its reach, the nearest of them; -1 none (pure).
 SIGNAL47_API int32 Pick(const TArray<FNow>& All,const FVector2D& Player);
 // Once an event: one key a scenario a night (the wagon: a day).
 SIGNAL47_API FString KeyOf(EScen S,int32 Night);
 // The game's side: every scenario's state read now. False: no Freeform game.
 SIGNAL47_API bool ReadAll(US47Main* M,TArray<FNow>& Out);
 // The scenario live where the player stands (road-local), its id (Id) and key (KeyOf); empty: none.
 SIGNAL47_API FString IsLiveAt(US47Main* M,const FVector2D& Player,FString& OutKey);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
