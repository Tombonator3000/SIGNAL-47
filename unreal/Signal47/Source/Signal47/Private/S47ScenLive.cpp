#include "S47ScenLive.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Happenings.h"
#include "S47EventPlaces.h"
#include "S47Predecessor.h"

// DALE-SCEN-20261125: see the header.
namespace S47ScenLiveLocal
{
 using ES=S47ScenLive::EScen;
 const TCHAR* const Ids[int32(ES::Num)]={TEXT("scen_redhill"),TEXT("scen_grade"),TEXT("scen_pump"),TEXT("scen_haulroad"),TEXT("scen_cattleguard"),TEXT("scen_tafoya"),TEXT("scen_wagon")};
}

const TCHAR* S47ScenLive::Id(EScen S){return S<EScen::Num?S47ScenLiveLocal::Ids[int32(S)]:TEXT("");}
double S47ScenLive::ReachOf(EScen S){return S==EScen::RedHill?RedHillReachM:ReachM;}
bool S47ScenLive::Running(FS47RedHill::EPhase P){return P==FS47RedHill::EPhase::Far||P==FS47RedHill::EPhase::Up;}
bool S47ScenLive::Running(FS47Grade::EPhase P){return P==FS47Grade::EPhase::Standing||P==FS47Grade::EPhase::Warn||P==FS47Grade::EPhase::Held;}
bool S47ScenLive::Running(FS47Pump::EPhase P){return P!=FS47Pump::EPhase::Off&&P!=FS47Pump::EPhase::Waiting&&P!=FS47Pump::EPhase::Done;}
bool S47ScenLive::Running(FS47Haulroad::EPhase P){return P!=FS47Haulroad::EPhase::Off&&P!=FS47Haulroad::EPhase::Waiting&&P!=FS47Haulroad::EPhase::Done;}
bool S47ScenLive::Running(FS47CattleGuard::EPhase P){return P==FS47CattleGuard::EPhase::Signs||P==FS47CattleGuard::EPhase::Omen||P==FS47CattleGuard::EPhase::Crossing;}
bool S47ScenLive::Running(S47StrikeField::EPhase P){return P!=S47StrikeField::EPhase::None;}
FVector2D S47ScenLive::NearestOfFlat(const FVector2D& Player)
{
 return FVector2D(FMath::Clamp(Player.X,S47StrikeField::X0,S47StrikeField::X1),FMath::Clamp(Player.Y,S47StrikeField::Z0,S47StrikeField::Z1));
}
int32 S47ScenLive::Pick(const TArray<FNow>& All,const FVector2D& Player)
{
 int32 Best=-1;double BestD=1e18;
 if(!FMath::IsFinite(Player.X)||!FMath::IsFinite(Player.Y))return -1;
 for(int32 I=0;I<All.Num();++I)
 {
  const FNow& N=All[I];
  if(!N.bRunning||N.S>=EScen::Num)continue;
  const FVector2D At=N.S==EScen::Tafoya?NearestOfFlat(Player):N.At;
  const double D=FVector2D::Distance(At,Player);
  if(D<=ReachOf(N.S)&&D<BestD){BestD=D;Best=I;}
 }
 return Best;
}
FString S47ScenLive::KeyOf(EScen S,int32 Night){return FString::Printf(TEXT("%s@%d"),Id(S),Night);}
bool S47ScenLive::ReadAll(US47Main* M,TArray<FNow>& Out)
{
 Out.Reset();
 if(!M||!M->IsFreeform()||!M->Freeform)return false;
 const FS47FreeformSession& F=*M->Freeform;
 const int32 Night=FS47FreeformSession::NightOf(F.Clock());
 auto Add=[&](EScen S,bool bRunning,double X,double Z,int32 N){FNow One;One.S=S;One.bRunning=bRunning;One.At=FVector2D(X,Z);One.Night=N;Out.Add(One);};
 if(const FS47Happenings* H=F.Happenings.Get())
 {
  double X=0,Z=0;
  if(Running(H->RedHill().Phase())&&H->RedHillTopAt(X,Z))Add(EScen::RedHill,true,X,Z,Night);
  if(Running(H->Grade().Phase())&&H->GradeSpot(X,Z))Add(EScen::Grade,true,X,Z,Night);
  if(Running(H->PumpScene().Phase())&&H->PumpWater(X,Z))Add(EScen::Pump,true,X,Z,Night);
  FVector2D Pull;
  if(Running(H->Haulroad().Phase())&&H->HaulroadAt(0,Pull))Add(EScen::Haulroad,true,Pull.X,Pull.Y,Night);
  if(Running(H->CattleGuard().Phase())&&F.EventPlaces)if(const FS47EventPlace* Pl=F.EventPlaces->Find(H->CattleGuardPlace()))Add(EScen::CattleGuard,true,Pl->X,Pl->Z,Night);
 }
 if(F.StrikeField&&Running(F.StrikeField->Phase()))Add(EScen::Tafoya,true,S47StrikeField::CX,S47StrikeField::CZ,Night);
 if(F.Predecessor){double X=0,Z=0;if(F.Predecessor->WagonOpenAt(X,Z))Add(EScen::Wagon,true,X,Z,F.Day());}
 return true;
}
FString S47ScenLive::IsLiveAt(US47Main* M,const FVector2D& Player,FString& OutKey)
{
 TArray<FNow> All;
 if(!ReadAll(M,All))return FString();
 const int32 I=Pick(All,Player);
 if(I<0)return FString();
 OutKey=KeyOf(All[I].S,All[I].Night);
 return Id(All[I].S);
}
bool S47ScenLive::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 auto Check=[&](bool b,const TCHAR* What){Lines.Add(FString::Printf(TEXT("%s scenario live: %s"),b?TEXT("PASS"):TEXT("FAIL"),What));bOk&=b;};
 // the phases: running while something is out there, not waiting, not after
 Check(Running(FS47RedHill::EPhase::Far)&&Running(FS47RedHill::EPhase::Up)&&!Running(FS47RedHill::EPhase::Waiting)&&!Running(FS47RedHill::EPhase::Done)
  &&Running(FS47Grade::EPhase::Standing)&&Running(FS47Grade::EPhase::Held)&&!Running(FS47Grade::EPhase::Gone)&&!Running(FS47Grade::EPhase::Off)
  &&Running(FS47Pump::EPhase::Hum)&&Running(FS47Pump::EPhase::Coming)&&!Running(FS47Pump::EPhase::Done)
  &&Running(FS47Haulroad::EPhase::Omen)&&Running(FS47Haulroad::EPhase::Bolt)&&!Running(FS47Haulroad::EPhase::Waiting)
  &&Running(FS47CattleGuard::EPhase::Crossing)&&!Running(FS47CattleGuard::EPhase::After)&&!Running(FS47CattleGuard::EPhase::Off)
  &&Running(S47StrikeField::EPhase::Peak)&&!Running(S47StrikeField::EPhase::None),
  TEXT("each scenario is live in its own running phases, not waiting, not the morning after"));
 // the pick: running, in reach, nearest; the flat by its edge
 TArray<FNow> All;
 auto Add=[&All](EScen S,bool bRun,double X,double Z){FNow N;N.S=S;N.bRunning=bRun;N.At=FVector2D(X,Z);N.Night=33;All.Add(N);};
 Add(EScen::Grade,true,0,0);Add(EScen::Pump,false,10,0);Add(EScen::RedHill,true,0,380);
 const bool bNear=Pick(All,FVector2D(5,0))==0;                    // the pump is not running: the grade, nearer than the ridge
 const bool bRidge=Pick(All,FVector2D(0,600))==2;                 // 220 m from the top: in its own reach, out of the grade's
 const bool bNone=Pick(All,FVector2D(2000,2000))==-1&&Pick(TArray<FNow>(),FVector2D(0,0))==-1&&Pick(All,FVector2D(std::numeric_limits<double>::quiet_NaN(),0.))==-1;
 TArray<FNow> Flat;{FNow N;N.S=EScen::Tafoya;N.bRunning=true;N.At=FVector2D(S47StrikeField::CX,S47StrikeField::CZ);Flat.Add(N);}
 const bool bFlat=Pick(Flat,FVector2D(S47StrikeField::X1+200,S47StrikeField::CZ))==0&&Pick(Flat,FVector2D(S47StrikeField::X1+300,S47StrikeField::CZ))==-1
  &&NearestOfFlat(FVector2D(S47StrikeField::CX,S47StrikeField::CZ))==FVector2D(S47StrikeField::CX,S47StrikeField::CZ);
 Check(bNear&&bRidge&&bNone&&bFlat,TEXT("the one live is running and within its reach, the nearest; Tafoya Flat counts from its edge; nothing far off"));
 // ids and keys
 TSet<FString> Seen;bool bIds=true;
 for(int32 S=0;S<int32(EScen::Num);++S){const FString I=Id(EScen(S));bIds&=I.StartsWith(TEXT("scen_"))&&!Seen.Contains(I);Seen.Add(I);}
 Check(bIds&&Seen.Num()==7&&KeyOf(EScen::Pump,34)==TEXT("scen_pump@34")&&KeyOf(EScen::Pump,34)!=KeyOf(EScen::Pump,35)&&FString(Id(EScen::Num)).IsEmpty(),
  TEXT("seven scenarios, each its own id; one key a scenario a night"));
 return bOk;
}
