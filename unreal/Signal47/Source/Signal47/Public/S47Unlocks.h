#pragma once
#include "CoreMinimal.h"
class US47Main;

// INVASION-UNLOCK-20261116 (Tom 16. november: «INVASION skal etter hvert bli en bonus som kan låses opp»; TODO INVASION-UNLOCK). What
// is unlocked on this machine, for good and for every game: a small file under Saved (S47Unlocks.json, a list of ids, the same pattern
// as S47Hints.json, S47Chapter1.cpp). Not in a save: deleting a case does not lock it again.
//
// The proposed rule (FORSLAG, venter på Tom): INVASION unlocks when the second big night (Round 1, nights 11 to 14, S47Happenings.h) has
// passed with the player awake (seen, or felt and kept from it; not slept through, not F10's). The rule is behind a switch that is OFF
// by default (console variable s47.invasion.Lock=0, or the flag -S47InvasionLock): off, INVASION is open as today. -S47InvasionOpen (a
// developer flag) keeps it open whatever the rule. The unlock is written to the file whether the rule is on or not (so a game played
// now counts when Tom turns it on); the toast «Something new on the title menu.» only while the rule is on.
namespace S47Unlocks
{
 SIGNAL47_API FString Path();
 SIGNAL47_API bool Has(const FString& Id);
 // True when it is new (and the file is written).
 SIGNAL47_API bool Unlock(const FString& Id);
 // The file by itself (the self-test uses its own path).
 SIGNAL47_API bool ReadFile(const FString& File,TSet<FString>& Out);
 SIGNAL47_API bool WriteFile(const FString& File,const TSet<FString>& Ids);
 SIGNAL47_API bool LockRuleOn();
 SIGNAL47_API bool DevOpen();
 inline const TCHAR* InvasionId(){return TEXT("invasion");}
 inline const TCHAR* LockedLabel(){return TEXT("INVASION — LOCKED: THE SECOND BIG NIGHT");}
 inline const TCHAR* NewOnTitle(){return TEXT("Something new on the title menu.");}
 // Pure: whether INVASION may be played.
 inline bool InvasionOpen(bool bRule,bool bDev,bool bUnlocked){return !bRule||bDev||bUnlocked;}
 SIGNAL47_API bool InvasionOpenNow();
 // Pure: the second big night (Round 1) has come and gone with the player awake.
 inline bool SecondBigPassedAwake(int32 Round,int32 BigNight,bool bLive,bool bUnseen,bool bForced){return Round==1&&BigNight>0&&!bLive&&!bUnseen&&!bForced;}
 // From FS47Happenings::Step in Freeform: unlocks INVASION the moment the rule holds (never in a developer run).
 SIGNAL47_API void Watch(US47Main* M,int32 Round,int32 BigNight,bool bLive,bool bUnseen,bool bForced);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
