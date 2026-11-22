#include "S47M1Follow.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47SmallHints.h"
#include "S47Walker.h"
#include "HAL/IConsoleManager.h"

// M1-FOLLOW-20261122 (critic d165: the answer key in words, and the small sounds that end on a pencil mark alone).

static TAutoConsoleVariable<int32> CVarM1Follow(TEXT("s47.m1.Follow"),1,TEXT("M1 follow: the notebook line, pencil mark and thought of a small sound at SARO come a few seconds after the cue and only if the player could perceive it; the printer line, the phone ring and the antenna creak are read by the morning sheet, Dale's next call and the array PC the next day. 0 = as before."),ECVF_Default);
bool S47M1::Follow(){return CVarM1Follow.GetValueOnAnyThread()!=0;}

namespace
{
 constexpr double TraceDelay=5.; // seconds from the cue to the line and the thought
 struct FPending{TWeakObjectPtr<US47Main> Main;FString Id;double Left=0;};
 TArray<FPending> Pending;
 bool bFiring=false;
 int32 PhoneSaidNight=-1,AntennaLoggedNight=-1;
 FString Key(int32 Night,const TCHAR* Id){return FString::Printf(TEXT("small_trace_d%d_%s"),Night,Id);}
 // a delay, never zero or negative
 double Delay(){return FMath::Max(.5,TraceDelay);}
}

void S47M1Follow::QueueSmallTrace(US47Main* M,const FString& Id)
{
 if(!M||Id.IsEmpty())return;
 // could the player perceive it? The cue plays where the hint fits; the hints with no fit rule (the roof's steps, the empty car) are the player's by their own start
 if(S47SmallHints::Is(Id)&&M->Player&&!S47SmallHints::Fits(M,Id,M->Player->Pos,[](const FVector&){return true;}))
 {UE_LOG(LogTemp,Display,TEXT("S47: follow trace dropped: %s could not be perceived from where the player is"),*Id);return;}
 if(Pending.ContainsByPredicate([&Id](const FPending& P){return P.Id==Id;}))return;
 if(Pending.Num()>=6)Pending.RemoveAt(0);
 FPending P;P.Main=M;P.Id=Id;P.Left=Delay();Pending.Add(P);
}
bool S47M1Follow::Firing(){return bFiring;}
void S47M1Follow::Step(US47Main* M,double Dt)
{
 if(Pending.IsEmpty()||!FMath::IsFinite(Dt)||Dt<=0)return;
 for(int32 I=0;I<Pending.Num();)
 {
  FPending& P=Pending[I];
  if(!P.Main.IsValid()){Pending.RemoveAt(I);continue;}
  if(P.Main.Get()!=M){++I;continue;}
  if(!M->IsFreeform()||!M->Freeform){Pending.RemoveAt(I);continue;}
  if((P.Left-=Dt)>0){++I;continue;}
  const FString Id=P.Id;Pending.RemoveAt(I);
  bFiring=true;FS47Happenings::SmallTrace(M,Id,false);bFiring=false;
 }
}

namespace
{
 using FHas=TFunctionRef<bool(const FString&)>;
 FString SheetOf(FHas Has,int32 Night,bool bLog)
 {
  if(!Has(Key(Night,TEXT("printer_line"))))return FString();
  if(bLog)UE_LOG(LogTemp,Display,TEXT("S47: follow printer_line -> morning sheet: a line in the night that nobody asked for (night %d)"),Night);
  return TEXT("PRINTER / ran two seconds in the night with nobody at it. One line on the roll. Not on the log.");
 }
 FString LeadOf(FHas Has,int32 Night,int32& SaidNight,bool bLog)
 {
  if(SaidNight>=Night-1)return FString();
  for(int32 N=Night-1;N>=FMath::Max(1,Night-2);--N)if(Has(Key(N,TEXT("phone_one_ring"))))
  {
   SaidNight=Night-1;
   if(bLog)UE_LOG(LogTemp,Display,TEXT("S47: follow phone_one_ring -> Dale's next call: the exchange shows one ring on the station line, night %d"),N);
   return TEXT("The exchange shows one ring on your line. One, no call behind it. ");
  }
  return FString();
 }
 FString NoteOf(FHas Has,int32 Night)
 {
  return Has(Key(Night,TEXT("antenna_creak")))||Has(Key(Night-1,TEXT("antenna_creak")))?FString(TEXT("CHECK ANTENNA MOUNT")):FString();
 }
}
FString S47M1Follow::SheetLines(const FS47FreeformSession& F,int32 Night)
{
 if(!S47M1::Follow())return FString();
 return SheetOf([&F](const FString& K){return F.HasFinding(K);},Night,true);
}
FString S47M1Follow::DaleLead(const FS47FreeformSession& F,int32 Night)
{
 if(!S47M1::Follow())return FString();
 return LeadOf([&F](const FString& K){return F.HasFinding(K);},Night,PhoneSaidNight,true);
}
FString S47M1Follow::MaintenanceNote(const FS47FreeformSession& F,int32 Night)
{
 if(!S47M1::Follow())return FString();
 const FString N=NoteOf([&F](const FString& K){return F.HasFinding(K);},Night);
 if(!N.IsEmpty()&&AntennaLoggedNight!=Night){AntennaLoggedNight=Night;UE_LOG(LogTemp,Display,TEXT("S47: follow antenna_creak -> array PC: a mount to check shows on the maintenance line (night %d)"),Night);}
 return N;
}

bool S47M1Follow::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 auto Check=[&](bool C,const FString& What){Lines.Add(FString(C?TEXT("PASS "):TEXT("FAIL "))+What);bOk&=C;};
 Check(Key(3,TEXT("printer_line"))==TEXT("small_trace_d3_printer_line")&&Delay()>=.5&&TraceDelay>=3.&&TraceDelay<=8.,TEXT("M1-FOLLOW-20261122: the key is the one FloorTrace writes, the delay a few seconds"));
 TSet<FString> None,Kept={Key(3,TEXT("printer_line")),Key(3,TEXT("phone_one_ring")),Key(3,TEXT("antenna_creak"))};
 const auto Has0=[&None](const FString& K){return None.Contains(K);};
 const auto Has1=[&Kept](const FString& K){return Kept.Contains(K);};
 int32 Said=-1;
 const FString A=LeadOf(Has1,4,Said,false),B=LeadOf(Has1,4,Said,false);
 int32 Said0=-1;
 Check(SheetOf(Has0,3,false).IsEmpty()&&LeadOf(Has0,4,Said0,false).IsEmpty()&&NoteOf(Has0,3).IsEmpty(),TEXT("M1-FOLLOW-20261122: nothing is read where nothing was noticed"));
 Check(!SheetOf(Has1,3,false).IsEmpty()&&SheetOf(Has1,2,false).IsEmpty()&&!A.IsEmpty()&&B.IsEmpty()&&NoteOf(Has1,3)==TEXT("CHECK ANTENNA MOUNT")&&!NoteOf(Has1,4).IsEmpty()&&NoteOf(Has1,5).IsEmpty(),
  TEXT("M1-FOLLOW-20261122: a noticed printer line reaches its night's sheet, the phone ring Dale's next call once, the creak the PC's line for a day"));
 return bOk;
}
