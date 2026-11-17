#pragma once
#include "CoreMinimal.h"
class US47Main;

// INVASION-UNLOCK-20261116 (Tom 16. november: «INVASION skal etter hvert bli en bonus som kan låses opp»; TODO INVASION-UNLOCK). What
// is unlocked on this machine, for good and for every game: a small file under Saved (S47Unlocks.json, a list of ids, the same pattern
// as S47Hints.json, S47Chapter1.cpp). Not in a save: deleting a case does not lock it again.
//
// LOOP-R12A-20261117: Tom decided the rule on 17 November: the assessment letter read (AssessmentRead, below). Before that,
// the proposed rule (FORSLAG): INVASION unlocks when the second big night (Round 1, nights 11 to 14, S47Happenings.h) has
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
 inline const TCHAR* LockedLabel(){return TEXT("INVASION — LOCKED: WARD'S ASSESSMENT");} // LOOP-R12A-20261117 (was: the second big night)
 inline const TCHAR* NewOnTitle(){return TEXT("Something new on the title menu.");}
 // Pure: whether INVASION may be played.
 inline bool InvasionOpen(bool bRule,bool bDev,bool bUnlocked){return !bRule||bDev||bUnlocked;}
 SIGNAL47_API bool InvasionOpenNow();
 // Pure: the second big night (Round 1) has come and gone with the player awake.
 inline bool SecondBigPassedAwake(int32 Round,int32 BigNight,bool bLive,bool bUnseen,bool bForced){return Round==1&&BigNight>0&&!bLive&&!bUnseen&&!bForced;}
 // From FS47Happenings::Step in Freeform. LOOP-R12A-20261117: no longer unlocks (Tom's rule is the assessment, below); kept so that
 // the old proposal and its test stay readable.
 SIGNAL47_API void Watch(US47Main* M,int32 Round,int32 BigNight,bool bLive,bool bUnseen,bool bForced);
 // LOOP-R12A-20261117 (Tom, 17 November: «ja. (Men la være på Meny under utvikling)»): INVASION unlocks when Dr. Ward's assessment
 // letter has been read, whatever it says (FS47Predecessor::OutcomeRead), never in a developer run. The unlock is written to
 // S47Unlocks.json and announced (AssessToast) at once.
 // DEV OVERRIDE: the title menu goes by InvasionOpenNow(), and while s47.invasion.Lock is 0 (the default, development) INVASION is on
 // the menu whatever is unlocked. A release build turns the lock on (s47.invasion.Lock=1 or -S47InvasionLock), and then the menu
 // shows LockedLabel() until this unlock is in the file.
 inline bool AssessUnlockDue(bool bOutcomeRead,bool bDevRun,bool bHas){return bOutcomeRead&&!bDevRun&&!bHas;}
 inline const TCHAR* AssessToast(){return TEXT("INVASION is unlocked on the title menu.");}
 // LOOP-R13B-20261117: the unlock is always written; the toast only while the lock rule is on (release) and the menu was locked
 // (not -S47InvasionOpen). In development (the rule off) INVASION was never locked, so the toast would contradict the menu: a log only.
 inline bool AssessToastDue(bool bRule,bool bDev){return bRule&&!bDev;}
 SIGNAL47_API void AssessmentRead(US47Main* M,bool bOutcomeRead);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
