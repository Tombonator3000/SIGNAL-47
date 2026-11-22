// INVASION-UNLOCK-20261116: what is unlocked on this machine (S47Unlocks.h).
#include "S47Unlocks.h"
#include "S47Main.h"
#include "S47Flow.h"
#include "S47UI.h"
#include "S47Saves.h"
#include "HAL/PlatformProcess.h"
#include "HAL/IConsoleManager.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Unlocks,Log,All);

namespace
{
 TAutoConsoleVariable<int32> CVarInvasionLock(TEXT("s47.invasion.Lock"),0,
  TEXT("INVASION's unlock rule (Tom, 17 November): 1 locks INVASION on the title until Dr. Ward's assessment letter has been read in Freeform; 0 (default, the development override) keeps it on the menu."));
 TSet<FString>& Cache(){static TSet<FString> S;return S;}
 bool& Loaded(){static bool b=false;return b;}
 void Load(){if(!Loaded()){Loaded()=true;S47Unlocks::ReadFile(S47Unlocks::Path(),Cache());}}
}

FString S47Unlocks::Path(){return FPaths::ProjectSavedDir()/TEXT("S47Unlocks.json");}
namespace
{
 bool ReadList(const FString& Text,TArray<TSharedPtr<FJsonValue>>& A){return FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),A);}
 bool GoodList(const FString& Text){TArray<TSharedPtr<FJsonValue>> A;return ReadList(Text,A);}
}
bool S47Unlocks::ReadFile(const FString& File,TSet<FString>& Out)
{
 // SAVE-SAFETY-20261116: a damaged file falls back on its .bak (the list before the last write)
 FString Text;TArray<TSharedPtr<FJsonValue>> A;
 if(!FFileHelper::LoadFileToString(Text,*File)||!ReadList(Text,A))
 {
  A.Reset();
  if(!FFileHelper::LoadFileToString(Text,*(File+TEXT(".bak")))||!ReadList(Text,A))return false;
  UE_LOG(LogS47Unlocks,Warning,TEXT("S47: %s could not be read; its .bak was used"),*File);
 }
 for(const TSharedPtr<FJsonValue>& V:A){FString S;if(V.IsValid()&&V->TryGetString(S)&&!S.IsEmpty())Out.Add(S.Left(64));}
 return true;
}
bool S47Unlocks::WriteFile(const FString& File,const TSet<FString>& Ids)
{
 TArray<FString> Sorted=Ids.Array();Sorted.Sort();
 TArray<TSharedPtr<FJsonValue>> A;for(const FString& S:Sorted)A.Add(MakeShared<FJsonValueString>(S));
 FString Out;
 TSharedRef<TJsonWriter<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>> W=TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Out);
 return FJsonSerializer::Serialize(A,W)&&S47Saves::WriteAtomic(File,Out,GoodList); // SAVE-SAFETY-20261116: .tmp, fsync, rename; the good list before as .bak
}
bool S47Unlocks::Has(const FString& Id){Load();return Cache().Contains(Id);}
bool S47Unlocks::Unlock(const FString& Id)
{
 Load();if(Id.IsEmpty()||Cache().Contains(Id))return false;
 Cache().Add(Id);
 const bool bKept=WriteFile(Path(),Cache());
 UE_LOG(LogS47Unlocks,Display,TEXT("S47: unlocked %s on this machine%s"),*Id,bKept?TEXT(""):TEXT(" (the file could not be written)"));
 return true;
}
bool S47Unlocks::LockRuleOn(){return CVarInvasionLock.GetValueOnGameThread()>0||FParse::Param(FCommandLine::Get(),TEXT("S47InvasionLock"));}
bool S47Unlocks::DevOpen(){return FParse::Param(FCommandLine::Get(),TEXT("S47InvasionOpen"));}
bool S47Unlocks::InvasionOpenNow(){return InvasionOpen(LockRuleOn(),DevOpen(),Has(InvasionId()));}

void S47Unlocks::Watch(US47Main* M,int32 Round,int32 BigNight,bool bLive,bool bUnseen,bool bForced)
{
 // LOOP-R12A-20261117: Tom chose the assessment (AssessmentRead); the second big night unlocks nothing now.
 (void)M;(void)Round;(void)BigNight;(void)bLive;(void)bUnseen;(void)bForced;
}
void S47Unlocks::AssessmentRead(US47Main* M,bool bOutcomeRead)
{
 if(!M||!AssessUnlockDue(bOutcomeRead,M->Flow&&M->Flow->bDevRun,Has(InvasionId())))return;
 Unlock(InvasionId());
 UE_LOG(LogS47Unlocks,Display,TEXT("S47: INVASION unlocked: Dr. Ward's assessment was read (lock rule %s; off, the menu shows it anyway)"),LockRuleOn()?TEXT("on"):TEXT("off"));
 if(M->UI&&AssessToastDue(LockRuleOn(),DevOpen()))M->UI->Toast(AssessToast(),6);
 else UE_LOG(LogS47Unlocks,Display,TEXT("S47: INVASION unlock not announced: the lock rule is off (development), so it was never locked"));
}

bool S47Unlocks::SelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool b,const FString& What){bAll&=b;Lines.Add(FString::Printf(TEXT("%s S47Unlocks: INVASION-UNLOCK-20261116 %s"),b?TEXT("PASS"):TEXT("FAIL"),*What));};
 // the switch: off, always open; on, locked until unlocked, then open for good; the developer flag always open
 Check(InvasionOpen(false,false,false)&&InvasionOpen(false,false,true)&&!InvasionOpen(true,false,false)&&InvasionOpen(true,false,true)&&InvasionOpen(true,true,false),
  TEXT("the rule off (the default, s47.invasion.Lock=0): INVASION always open; on: locked until unlocked (LOOP-R12A: the assessment read), then open; -S47InvasionOpen: always open"));
 Check(LockRuleOn()||InvasionOpenNow(),TEXT("with the switch off (the default) INVASION is open in this run"));
 Check(!AssessUnlockDue(false,false,false)&&AssessUnlockDue(true,false,false)&&!AssessUnlockDue(true,true,false)&&!AssessUnlockDue(true,false,true)&&FString(LockedLabel()).Contains(TEXT("ASSESSMENT")),
  TEXT("LOOP-R12A: INVASION unlocks once the assessment letter is read, never before it, never in a developer run, once; the locked label names the assessment"));
 Check(AssessToastDue(true,false)&&!AssessToastDue(false,false)&&!AssessToastDue(true,true)&&!AssessToastDue(false,true)&&(LockRuleOn()||!AssessToastDue(LockRuleOn(),DevOpen())),
  TEXT("LOOP-R13B: the unlock is written always; its toast only with the lock rule on (release) and not opened by -S47InvasionOpen; in development none"));
 // LOOP-R12A-20261117: the switch by its own name. s47.invasion.Lock=1 (release) turns the rule on, and then the title (US47Flow::ShowTitle,
 // !InvasionOpenNow()) shows LockedLabel() and no INVASION until the assessment's unlock is in the file (or -S47InvasionOpen); put back after.
 if(IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.invasion.Lock")))
 {
  const int32 Was=V->GetInt();
  const bool bFlag=FParse::Param(FCommandLine::Get(),TEXT("S47InvasionLock"));
  const bool bAsIs=LockRuleOn()==(Was>0||bFlag);
  V->Set(1,ECVF_SetByConsole);
  const bool bLocked=LockRuleOn()&&InvasionOpenNow()==(DevOpen()||Has(InvasionId()));
  V->Set(0,ECVF_SetByConsole);
  const bool bOpen=bFlag||InvasionOpenNow();
  V->Set(Was,ECVF_SetByConsole);
  Check(bAsIs&&bLocked&&bOpen&&V->GetInt()==Was,TEXT("LOOP-R12A: s47.invasion.Lock=1 hides INVASION on the title until Ward's assessment is unlocked in the file (or -S47InvasionOpen); 0 (development) shows it"));
 }
 else Check(false,TEXT("LOOP-R12A: the console variable s47.invasion.Lock is registered"));
 // the moment: the second round, come and gone, awake; never the first, never slept through, never F10's, never while it is on
 Check(SecondBigPassedAwake(1,10,false,false,false)&&!SecondBigPassedAwake(0,2,false,false,false)&&!SecondBigPassedAwake(1,0,false,false,false)&&!SecondBigPassedAwake(1,-1,false,false,false)
  &&!SecondBigPassedAwake(1,10,true,false,false)&&!SecondBigPassedAwake(1,10,false,true,false)&&!SecondBigPassedAwake(1,10,false,false,true)&&!SecondBigPassedAwake(2,17,false,false,false),
  TEXT("the old proposal's moment (LOOP-R12A: it unlocks nothing now, Watch is empty): the second big night (round 1) passed with the player awake; not the first, not slept through, not F10's, not while it is on"));
 // the file: written and read back, an unknown or broken file reads as nothing
 {
  const FString File=FPaths::Combine(FPlatformProcess::UserTempDir(),FString::Printf(TEXT("S47UnlocksSelfTest-%s"),*FGuid::NewGuid().ToString(EGuidFormats::Digits)),TEXT("S47Unlocks.json")); // SAVE-SAFETY-20261116: never under Saved
  TSet<FString> In;In.Add(InvasionId());In.Add(TEXT("other"));
  const bool bW=WriteFile(File,In);TSet<FString> Back;const bool bR=ReadFile(File,Back);
  FFileHelper::SaveStringToFile(FString(TEXT("{not a list")),*File);TSet<FString> Broken;const bool bBad=!ReadFile(File,Broken)&&Broken.IsEmpty();
  IFileManager::Get().Delete(*File);IFileManager::Get().Delete(*(File+TEXT(".bak")));TSet<FString> None;const bool bNone=!ReadFile(File,None)&&None.IsEmpty();
  Check(bW&&bR&&Back.Contains(InvasionId())&&Back.Num()==2&&bBad&&bNone&&Path().EndsWith(TEXT("S47Unlocks.json")),TEXT("Saved/S47Unlocks.json is written and read back; a broken or missing file is nothing unlocked"));
  // SAVE-SAFETY-20261116: written atomically (a stop between the .tmp and the rename leaves the old list); damaged, the .bak is read
  TSet<FString> One;One.Add(InvasionId());TSet<FString> Two=One;Two.Add(TEXT("second"));
  WriteFile(File,One);S47Saves::TestStopBeforeRename()=TEXT("S47Unlocks.json");const bool bStopped=!WriteFile(File,Two);
  TSet<FString> AfterStop;ReadFile(File,AfterStop);
  WriteFile(File,Two);FFileHelper::SaveStringToFile(FString(TEXT("[\"inva")),*File);TSet<FString> FromBak;const bool bBak=ReadFile(File,FromBak);
  Check(bStopped&&AfterStop.Num()==1&&AfterStop.Contains(InvasionId())&&bBak&&FromBak.Num()==1&&FromBak.Contains(InvasionId()),TEXT("S47Unlocks.json is written atomically; a damaged file is read from its .bak"));
  IFileManager::Get().DeleteDirectory(*FPaths::GetPath(File),false,true);
 }
 Check(FString(LockedLabel()).Contains(TEXT("LOCKED: WARD'S ASSESSMENT"))&&FString(NewOnTitle())==TEXT("Something new on the title menu."),TEXT("the title's locked line and the toast"));
 return bAll;
}
