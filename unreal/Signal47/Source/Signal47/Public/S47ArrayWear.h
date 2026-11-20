#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"

// New Freeform games take over a worn station: the outer antennas are out, in
// branches that each need their own repair. Pure rules, no world access.
// Saves without this state keep the fully working array they were made with.
class FS47ArrayWear
{
public:
 struct FNeed { const TCHAR* Item; int32 Count; };
 // LOOP-R4A-20261117 (critic, round 4: a repair says what it is for): Gives, what the branch brings back besides its antennas, in the
 // station goal's words (west: the truck's hand spotlight on the stores list; east: the power bill, as the fault tariff has it; center:
 // a bearing one step narrower; far: the whole array, which Dr. Ward counts). The effects are the session's and the assessment's.
 struct FBranch { const TCHAR* Id; const TCHAR* Title; const TCHAR* Junction; const TCHAR* Fault; TArray<const TCHAR*> Dishes; TArray<FNeed> Needs; const TCHAR* Gives=TEXT(""); };
 static constexpr int32 MinDishes=6;
 static const TArray<FBranch>& Branches();
 static const FBranch* Branch(const FString& Id);
 static double RateForCount(int32 Count); // 0 under six, half at twelve, rising early to 1 at 27 (PT-RATECURVE-20261117)
 // PT-DISHMOTOR-20261117 (Tom, d98: after the S-16 repair the dish turned "veeery slowly"): the test slew after a repair. AS47Web turns a
 // dish at Slew deg/s in azimuth and 0.6 of it in elevation, along the raw difference (no wrap), so from the parked el 12 at the normal
 // 2.2 a turn back to the array took 25 s for the elevation alone and up to 160 s across the azimuth. SlewSeconds: that turn's length;
 // RepairSlew: the normal rate, quicker only as far as needed to finish in RepairTurnSeconds, never above RepairSlewMax (a 359 deg turn 30 s).
 static constexpr double NormalSlew=2.2,RepairTurnSeconds=15,RepairSlewMax=12;
 static double SlewSeconds(double DAz,double DEl,double Slew);
 static double RepairSlew(double DAz,double DEl);
 bool bActive=false;
 TArray<FString> Restored;
 FString Job;double JobSeconds=0;
 // ARRAY-WORK-20261120 (s47.array.Steps): the job at the junction cabinet in steps (S47ArrayWork::EStep as a number: 0 closed, 1 opening,
 // 2 open, 3 swapping a part, 4 closing, 5 the test slew, 6 ARRAY-MINI-20261120 peaking after it), JobSeconds the time in the current step, Swapped the units fitted so far
 // (each spent when it is fitted). Saved as optional "step" and "swapped"; an older save's job resumes with the hatch open, nothing fitted.
 int32 Step=0,Swapped=0;
 // D45-20261110 (Tom: the player picks which branch is repaired next): the operator's order from the array PC. Empty is the
 // table order, as older saves have it; NextBranch, the HUD goal and the OPS summary follow it.
 TArray<FString> Plan;
 void Start(){bActive=true;Restored.Reset();Plan.Reset();Job.Empty();JobSeconds=0;Step=Swapped=0;}
 bool IsRestored(const FString& Id) const { return Restored.Contains(Id); }
 const FBranch* BranchOfDish(const FString& Dish) const; // nullptr when that dish is working
 const FBranch* DownJunction(const FString& Dish) const;
 const FBranch* NextBranch() const;
 TArray<const FBranch*> Ordered() const; // D45-20261110: open branches, the plan first, then the rest in table order
 bool Move(const FString& Id,int32 To);  // D45-20261110: puts an open branch at place To of that order; false if nothing changed
 int32 DownCount() const;
 int32 NeedUnits(const FString& Id) const; // ARRAY-WORK-20261120: the parts a branch takes, counted one by one
 bool Restore(const FString& Id);
 S47J::FObj Save() const;
 void Load(const S47J::FObj& O);
 static bool SelfTest(TArray<FString>& Lines);
};
