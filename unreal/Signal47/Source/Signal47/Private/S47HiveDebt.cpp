// RETREAT-DEBT-20261203: see S47HiveAuthor.h (s47.hive.RetreatDebt).
#include "S47HiveAuthor.h"
#include "HAL/IConsoleManager.h"
#include "S47EventPlaces.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47NightTally.h"
#include "S47SaroSave.h"
#include "S47StrikeField.h"
#include "S47World.h"

namespace S47HiveDebtLocal
{
 using namespace S47HiveCore;
 TAutoConsoleVariable<int32> DbCvDebt(TEXT("s47.hive.RetreatDebt"),1,TEXT("RETREAT-DEBT-20261203 (NattForNatt/PLAN.md 4: «Tilbaketrekking som gjeld»): 1 with s47.hive.Author what the player turns away from (a lure let go at the receiver, a field place left while something is still on and home inside SARO within the hour, a night with an act planned out on the land not gone out at all) adds a hidden debt to the Hive's book (capped at 3, halves each night it waits); the next night of weeks 2-4 (to night 27) the Hive spends it: a lure is sent, its hook the act avoided and its bearing the place avoided, and from a debt of 2 in weeks 3-4 the craft over SARO's yard; the hook then comes even if the lure is let go again. Every gate as ever (the night's loud slots and tally, 22:00 and night 5, no lures from 28). 0: as before."));
 int32 DbForce=-1;
 int32 DbWatched=0;                       // the night watched from its start (PrepareNight): a Continue mid-night is not
 bool bDbOnPend=false;double DbOnUntil=-1;  // something is on (a Hive act out on the land, a dread beat): until this clock
 bool bDbArmed=false,bDbLeft=false,bDbAt=false;int32 DbArmNight=0,DbDoneNight=0;double DbLeftUntil=-1;FVector2D DbAt=FVector2D::ZeroVector;
 float DbAmountOf(uint8 Kind){return Kind==S47HiveAuthor::DebtIgnoredBit?S47HiveAuthor::DebtIgnored:Kind==S47HiveAuthor::DebtLeftBit?S47HiveAuthor::DebtLeft:Kind==S47HiveAuthor::DebtHomeBit?S47HiveAuthor::DebtHome:0.f;}
 float DbTonight(uint8 Kinds){float T=0;for(const uint8 K:{uint8(S47HiveAuthor::DebtIgnoredBit),uint8(S47HiveAuthor::DebtLeftBit),uint8(S47HiveAuthor::DebtHomeBit)})if(Kinds&K)T+=DbAmountOf(K);return T;}
 const TCHAR* DbActName(int32 Act){const TArray<FAct>& A=S47Hive::Catalog();return A.IsValidIndex(Act)?A[Act].Id:TEXT("none");}
 // the game's add: logged and in the journal
 void DbAdd(int32 Night,uint8 Kind,int32 Act,double Deg,double Metres)
 {
  S47HiveAuthor::FBook& B=S47HiveAuthor::Live();
  const float Added=S47HiveAuthor::AddDebt(B,Night,Kind,Act,Deg,Metres);
  if(Added<=0)return;
  UE_LOG(LogTemp,Display,TEXT("S47: debt: night %d +%.2f (%s): %.2f owed, aimed at %s%s"),Night,Added,S47HiveAuthor::DebtWhy(Kind),B.Debt,DbActName(B.DebtAct),
   B.DebtM>0?*FString::Printf(TEXT(", %03.0f %.0f m from SARO"),B.DebtDeg,B.DebtM):TEXT(""));
  auto O=S47J::New();
  S47J::Set(O,TEXT("t"),TEXT("debt"));S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("why"),S47HiveAuthor::DebtWhy(Kind));
  S47J::Set(O,TEXT("add"),FMath::RoundToDouble(Added*100.)/100.);S47J::Set(O,TEXT("debt"),FMath::RoundToDouble(B.Debt*100.)/100.);S47J::Set(O,TEXT("act"),DbActName(B.DebtAct));
  S47Hive::Journal(S47J::Write(O));
 }
 bool DbBearing(const FVector2D& P,double& OutDeg,double& OutM)
 {
  const double DX=P.X-S47StrikeField::SaroX,DZ=P.Y-S47StrikeField::SaroZ;
  OutM=FMath::Sqrt(DX*DX+DZ*DZ);OutDeg=FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(DX,-DZ))+360.,360.); // (as the answer's bearing)
  if(!FMath::IsFinite(OutDeg)||!FMath::IsFinite(OutM)){OutDeg=0;OutM=0;return false;}
  return true;
 }
}

// (no file-scope using: the unity build puts other files' locals beside these)
namespace S47HiveAuthor { using namespace S47HiveDebtLocal; }

bool S47HiveAuthor::RetreatDebtOn(){return (DbForce>=0?DbForce!=0:DbCvDebt.GetValueOnGameThread()!=0)&&AuthorOn();}
void S47HiveAuthor::SetDebtForTest(int32 On){DbForce=On;}

// ---------------------------------------------------------------- pure

const TCHAR* S47HiveAuthor::DebtWhy(uint8 Kind)
{
 return Kind==DebtIgnoredBit?TEXT("lure ignored"):Kind==DebtLeftBit?TEXT("left the field"):Kind==DebtHomeBit?TEXT("stayed home"):TEXT("?");
}
float S47HiveAuthor::DebtDue(const FBook& B,int32 Night)
{
 if(!(B.Debt>0.f)||!FMath::IsFinite(B.Debt))return 0.f;
 float V=FMath::Min(B.Debt,DebtCap);
 for(int32 Gap=Night-B.DebtNight;Gap>1&&V>0.f;--Gap)V*=DebtKeep; // in full the next night, then halved each night it waits
 return V<DebtDrop?0.f:V;
}
void S47HiveAuthor::DecayDebt(FBook& B,int32 Night)
{
 const float Due=DebtDue(B,Night);
 if(Due<=0.f){B.Debt=0;B.DebtKind=0;return;}
 B.Debt=Due;
 if(B.DebtNight<Night-1){B.DebtNight=Night-1;B.DebtKind=0;} // (as of last night: the next DebtDue on Night is the same)
}
float S47HiveAuthor::AddDebt(FBook& B,int32 Night,uint8 Kind,int32 Act,double Deg,double Metres)
{
 const float Amount=DbAmountOf(Kind);
 if(Amount<=0.f||Night<DebtFirstNight||Night>DebtLastNight||Night<B.DebtNight)return 0.f;
 if(B.DebtNight!=Night){B.Debt=DebtDue(B,Night);B.DebtKind=0;}
 if(B.DebtKind&Kind)return 0.f; // one of each kind a night
 const float Add=FMath::Min3(Amount,DebtNightMax-DbTonight(B.DebtKind),DebtCap-B.Debt);
 B.DebtKind|=Kind;B.DebtNight=Night;
 if(!(Add>0.f))return 0.f;
 // the aim: what was avoided last; a debt from nothing forgets the old aim; the night it was spent keeps the aim it was spent on
 if(B.DebtSpent!=Night)
 {
  if(B.Debt<=0.f){B.DebtAct=-1;B.DebtDeg=0;B.DebtM=0;}
  if(Act>=0)B.DebtAct=int16(Act);
  if(Metres>0&&FMath::IsFinite(Metres)&&FMath::IsFinite(Deg)){B.DebtDeg=FMath::Fmod(FMath::Fmod(Deg,360.)+360.,360.);B.DebtM=FMath::Min(Metres,20000.);}
 }
 B.Debt=FMath::Min(DebtCap,B.Debt+Add);
 return Add;
}
uint8 S47HiveAuthor::RetreatOf(const FMind& M,const FAct* A,int32 N,bool bLureNight,bool bWatched,bool bQuiet,int32& OutAct)
{
 OutAct=-1;
 const FPlan& P=M.Plan;
 if(bQuiet||P.Night<DebtFirstNight||P.Night>DebtLastNight||P.Phase<1||P.Phase>=PhaseGone||M.Now.Taken>0)return 0;
 uint8 Kind=0;
 if(bLureNight&&P.EmitHeard[MaxPlan]==EHIgnored)Kind|=DebtIgnoredBit; // (the receiver heard it go by, never caught, at the night's end)
 // an act planned away from the station (its beat first)
 int32 Out=-1;bool bBeat=false;
 if(A)for(int32 K=0;K<P.Count&&K<MaxPlan;++K)
 {
  const int32 I=P.Act[K];
  if(I<0||I>=N)continue;
  const uint8 W=A[I].Where;
  if(!(W&(WLand|WRoad|WTown))||(W&(WSaro|WAny)))continue;
  if(Out<0||(!bBeat&&P.Role[K]==RBeat)){Out=I;bBeat=P.Role[K]==RBeat;}
 }
 if(bWatched&&M.Now.AwaySeconds<float(DebtHomeAwayS)&&(Out>=0||bLureNight))Kind|=DebtHomeBit;
 OutAct=Out;
 return Kind;
}
bool S47HiveAuthor::DebtSpend(const FBook& B,int32 Night,int32 Week,bool bBarred,float& OutAmt,bool& bOutSaro)
{
 OutAmt=0;bOutSaro=false;
 if(bBarred||Week<2||Week>4||Night<=DebtFirstNight||Night>DebtSpendLast||B.DebtSpent==Night||B.DebtNight>=Night)return false;
 const float Due=DebtDue(B,Night);
 if(Due<DebtSpendFrom)return false;
 OutAmt=Due;
 bOutSaro=Week>=3&&Due>=DebtSaroFrom; // (weeks 3-4 only: nights 15 on, past Tom's night 5)
 return true;
}
float S47HiveAuthor::DebtBoost(float Amount,bool bDanger)
{
 if(!(Amount>0.f))return 1.f;
 float B=BoostHint*(1.f+DebtBoostK*FMath::Min(Amount,DebtCap));
 if(bDanger)B=FMath::Min(B,DangerMax);
 return FMath::Clamp(B,1.f,BoostMax);
}
void S47HiveAuthor::LoadDebt(FBook& B,const S47J::FObj& Saved)
{
 B.Debt=0;B.DebtNight=0;B.DebtKind=0;B.DebtAct=-1;B.DebtDeg=0;B.DebtM=0;B.DebtSpent=0;B.DebtAmt=0;B.bDebtSaro=false;
 if(!Saved.IsValid())return;
 const double D=S47J::Num(Saved,TEXT("debt")),Amt=S47J::Num(Saved,TEXT("debtAmt")),Deg=S47J::Num(Saved,TEXT("debtDeg")),Metres=S47J::Num(Saved,TEXT("debtM"));
 B.Debt=FMath::IsFinite(D)?float(FMath::Clamp(D,0.,double(DebtCap))):0.f;
 B.DebtNight=FMath::Clamp(S47J::Int(Saved,TEXT("debtNight")),0,100000);
 B.DebtKind=uint8(FMath::Clamp(S47J::Int(Saved,TEXT("debtKind")),0,7));
 const FString Act=S47J::Str(Saved,TEXT("debtAct"));
 B.DebtAct=int16(Act.IsEmpty()?-1:S47Hive::Find(FName(*Act)));
 B.DebtDeg=FMath::IsFinite(Deg)?FMath::Fmod(FMath::Abs(Deg),360.):0.;
 B.DebtM=FMath::IsFinite(Metres)?FMath::Clamp(Metres,0.,20000.):0.;
 B.DebtSpent=FMath::Clamp(S47J::Int(Saved,TEXT("debtSpent")),0,100000);
 B.DebtAmt=FMath::IsFinite(Amt)?float(FMath::Clamp(Amt,0.,double(DebtCap))):0.f;
 B.bDebtSaro=S47J::Bool(Saved,TEXT("debtSaro"));
}
void S47HiveAuthor::SaveDebt(const FBook& B,const S47J::FObj& O,bool& bAny)
{
 if(!O.IsValid()||!(B.Debt>0.f||B.DebtSpent>0))return; // (no debt: nothing written, the block as before)
 bAny=true;
 if(B.Debt>0.f){S47J::Set(O,TEXT("debt"),double(B.Debt));S47J::Set(O,TEXT("debtNight"),B.DebtNight);S47J::Set(O,TEXT("debtKind"),int32(B.DebtKind));}
 const TArray<FAct>& A=S47Hive::Catalog();
 if(A.IsValidIndex(B.DebtAct))S47J::Set(O,TEXT("debtAct"),A[B.DebtAct].Id);
 if(B.DebtM>0){S47J::Set(O,TEXT("debtDeg"),B.DebtDeg);S47J::Set(O,TEXT("debtM"),B.DebtM);}
 if(B.DebtSpent>0){S47J::Set(O,TEXT("debtSpent"),B.DebtSpent);S47J::Set(O,TEXT("debtAmt"),double(B.DebtAmt));if(B.bDebtSaro)S47J::Set(O,TEXT("debtSaro"),true);}
}

// ---------------------------------------------------------------- the game

void S47HiveAuthor::DebtStop(){DbWatched=0;bDbOnPend=false;DbOnUntil=-1;bDbArmed=false;bDbLeft=false;bDbAt=false;DbArmNight=0;DbDoneNight=0;DbLeftUntil=-1;}
void S47HiveAuthor::DebtNightBegins(int32 Night)
{
 if(!RetreatDebtOn())return;
 DbWatched=Night;
 DecayDebt(Live(),Night);
}
void S47HiveAuthor::DebtNightOver(const FMind& M)
{
 if(!RetreatDebtOn())return;
 const FPlan& P=M.Plan;
 if(P.Night<DebtFirstNight||P.Night>DebtLastNight)return;
 const TArray<FAct>& A=S47Hive::Catalog();
 const FBook& B=Live();
 // the night's lure (the plan's own, or the author's): its act and its bearing are what was let go
 FS47HiveEmission Lure;bool bLure=false;
 for(const FS47HiveEmission& E:S47Hive::TonightEmissions())if(E.bLure&&E.Night==P.Night){Lure=E;bLure=true;break;}
 int32 Act=-1;
 const uint8 Kind=RetreatOf(M,A.GetData(),A.Num(),P.bLure||bLure,DbWatched==P.Night,CryptidNight(S47Hive::GameSeed(),P.Night),Act);
 if(Kind&DebtIgnoredBit)
 {
  int32 LureAct=bLure&&!Lure.ActId.IsNone()?S47Hive::Find(Lure.ActId):-1;
  if(LureAct<0&&B.HookNight==P.Night)LureAct=B.HookAct;
  const bool bPlace=bLure&&Lure.bBearing&&!Lure.bAtSaro&&!Lure.bNoPlace;
  DbAdd(P.Night,DebtIgnoredBit,LureAct>=0?LureAct:Act,bPlace?Lure.BearingDeg:0.,bPlace?Lure.DistanceM:0.);
 }
 if(Kind&DebtHomeBit)DbAdd(P.Night,DebtHomeBit,Act,0.,0.);
}
void S47HiveAuthor::DebtNoteOn(FName Id)
{
 if(!RetreatDebtOn())return;
 if(!Id.IsNone())
 {
  const int32 I=S47Hive::Find(Id);
  const TArray<FAct>& A=S47Hive::Catalog();
  if(A.IsValidIndex(I)&&!(A[I].Where&(WLand|WRoad|WAny)))return; // (only what is out on the land, or wherever the player is)
 }
 bDbOnPend=true;
}
void S47HiveAuthor::DebtStep(US47Main* M,FS47FreeformSession& S,int32 Night,double Clock,bool bPass)
{
 if(!RetreatDebtOn()||!M||Night<DebtFirstNight||Night>DebtLastNight||!FMath::IsFinite(Clock)){bDbArmed=false;bDbLeft=false;bDbOnPend=false;return;}
 if(bDbOnPend){bDbOnPend=false;DbOnUntil=Clock+DebtOnHoldS;}
 if((bDbArmed||bDbLeft)&&DbArmNight!=Night){bDbArmed=false;bDbLeft=false;}
 if(DbDoneNight==Night)return; // (one a night)
 const bool bOn=bPass||Clock<DbOnUntil||S47NightTally::Busy();
 const bool bDriving=M->World&&M->World->bDriving;
 const bool bOnFoot=S.AwayOutdoorsNow()&&!bDriving;
 // left while it was on: home inside the station within the hour is a retreat
 if(bDbLeft)
 {
  if(S47SaroSave::InStation(M))
  {
   bDbLeft=false;DbDoneNight=Night;
   double Deg=0,Metres=0;
   if(bDbAt)DbBearing(DbAt,Deg,Metres);
   DbAdd(Night,DebtLeftBit,-1,Deg,Metres);
  }
  else if(Clock>DbLeftUntil)bDbLeft=false;
  return;
 }
 // out on foot while it is on: did the player stay with it
 if(bDbArmed)
 {
  if(!bOnFoot){bDbArmed=false;if(bOn){bDbLeft=true;DbLeftUntil=Clock+DebtLeaveS;}}
  else if(!bOn)bDbArmed=false; // it ended with the player still there
  return;
 }
 if(bOn&&bOnFoot)
 {
  bDbArmed=true;DbArmNight=Night;
  FVector2D P=FVector2D::ZeroVector;
  bDbAt=S.EventPlaces&&S.EventPlaces->PlayerRoad(P);
  DbAt=bDbAt?P:FVector2D::ZeroVector;
 }
}
void S47HiveAuthor::NoteDebtSpent(int32 Night,float Amount,bool bSaro,int32 Act)
{
 FBook& B=Live();
 B.Debt=0;B.DebtKind=0;
 UE_LOG(LogTemp,Display,TEXT("S47: debt: night %d spends %.2f: tonight's lure leads to %s%s"),Night,Amount,DbActName(Act),
  bSaro?TEXT(" over SARO's yard"):B.DebtM>0?*FString::Printf(TEXT(" at %03.0f %.0f m, where the operator turned away"),B.DebtDeg,B.DebtM):TEXT(", the act the operator turned away from"));
 auto O=S47J::New();
 S47J::Set(O,TEXT("t"),TEXT("debt"));S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("spent"),FMath::RoundToDouble(Amount*100.)/100.);
 S47J::Set(O,TEXT("act"),DbActName(Act));S47J::Set(O,TEXT("at"),bSaro?TEXT("saro"):B.DebtM>0?TEXT("place"):TEXT("act"));
 S47Hive::Journal(S47J::Write(O));
}

// ---------------------------------------------------------------- the self-test (pure; the live book untouched)

bool S47HiveAuthor::DebtSelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&](bool b,const FString& What){Lines.Add(FString::Printf(TEXT("%s hive debt: %s"),b?TEXT("ok"):TEXT("FAIL"),*What));bOk&=b;};
 const auto Near=[](float X,float Y){return FMath::Abs(X-Y)<1e-4f;};
 // 1. added on retreat: one of each kind a night, at most DebtNightMax a night, only nights 8-26
 {
  FBook B;Reset(B);
  const float A1=AddDebt(B,10,DebtIgnoredBit,-1,90.,1500.);
  const float A2=AddDebt(B,10,DebtIgnoredBit,-1,0.,0.);
  const float A3=AddDebt(B,10,DebtHomeBit,-1,0.,0.);
  const float A4=AddDebt(B,10,DebtLeftBit,-1,0.,0.);
  FBook C;Reset(C);
  const bool bEdges=AddDebt(C,5,DebtIgnoredBit,-1,0.,0.)==0.f&&AddDebt(C,27,DebtHomeBit,-1,0.,0.)==0.f&&C.Debt==0.f&&AddDebt(C,12,0,-1,0.,0.)==0.f;
  Check(Near(A1,DebtIgnored)&&A2==0.f&&Near(A3,DebtNightMax-DebtIgnored)&&A4==0.f&&Near(B.Debt,DebtNightMax)&&B.DebtNight==10&&FMath::IsNearlyEqual(B.DebtM,1500.)&&bEdges,
   TEXT("a retreat adds (one of each kind a night, at most 1.5 a night, the place kept), never in week 1 or after night 26"));
  // what a night says: a plan with an act out on the land and the beat at the station
  S47HiveCore::FAct Acts[2];Acts[0].Where=WLand;Acts[1].Where=WSaro;
  FMind M;S47HiveCore::Reset(M,4711);M.Plan.Night=12;M.Plan.Phase=1;M.Plan.Count=2;M.Plan.Act[0]=1;M.Plan.Act[1]=0;M.Plan.Role[0]=RBeat;M.Plan.Role[1]=RHint;
  int32 Act=-1;
  const uint8 Home=RetreatOf(M,Acts,2,false,true,false,Act);const int32 HomeAct=Act;
  const uint8 Unwatched=RetreatOf(M,Acts,2,false,false,false,Act);
  const uint8 Quiet=RetreatOf(M,Acts,2,false,true,true,Act);
  FMind Out=M;Out.Now.AwaySeconds=3000.f;
  const uint8 WentOut=RetreatOf(Out,Acts,2,false,true,false,Act);
  FMind Let=Out;Let.Plan.EmitHeard[MaxPlan]=EHIgnored;
  const uint8 LetGo=RetreatOf(Let,Acts,2,true,true,false,Act);
  FMind Taken=M;Taken.Now.Taken=1;
  const uint8 WasTaken=RetreatOf(Taken,Acts,2,false,true,false,Act);
  FMind Early=M;Early.Plan.Night=6;
  const uint8 Week1=RetreatOf(Early,Acts,2,false,true,false,Act);
  FMind AtHome=M;AtHome.Plan.Act[1]=1;AtHome.Plan.Count=1;
  const uint8 NothingOut=RetreatOf(AtHome,Acts,2,false,true,false,Act);
  Check(Home==DebtHomeBit&&HomeAct==0&&Unwatched==0&&Quiet==0&&WentOut==0&&LetGo==DebtIgnoredBit&&WasTaken==0&&Week1==0&&NothingOut==0,
   TEXT("stayed home on a night with an act out on the land (watched from its start), a lure let go; not after a Continue, a quiet night, a taking, week 1 or nothing planned out"));
 }
 // 2. decays: in full the next night, then halved a night, gone under .25
 {
  FBook B;Reset(B);AddDebt(B,10,DebtIgnoredBit,-1,0.,0.);
  const bool bDue=Near(DebtDue(B,11),1.f)&&Near(DebtDue(B,12),.5f)&&Near(DebtDue(B,13),.25f)&&DebtDue(B,14)==0.f;
  DecayDebt(B,12);
  const bool bKept=Near(B.Debt,.5f)&&B.DebtNight==11&&Near(DebtDue(B,12),.5f);
  DecayDebt(B,15);
  Check(bDue&&bKept&&B.Debt==0.f,TEXT("the debt keeps the next night, halves each night it waits, and is gone under a quarter"));
 }
 // 3. capped
 {
  FBook B;Reset(B);float Top=0;
  for(int32 Night=8;Night<=26;++Night){DecayDebt(B,Night);for(const uint8 K:{uint8(DebtIgnoredBit),uint8(DebtLeftBit),uint8(DebtHomeBit)})AddDebt(B,Night,K,-1,0.,0.);Top=FMath::Max(Top,B.Debt);}
  Check(Top<=DebtCap+1e-4f&&Near(B.Debt,DebtCap),FString::Printf(TEXT("nineteen nights of every retreat stay at the cap (%.2f)"),Top));
 }
 // 4. spent the next night (never the same night, a barred night, week 1, past 27), at SARO only from 2 in weeks 3-4
 {
  FBook B;Reset(B);AddDebt(B,12,DebtIgnoredBit,-1,0.,0.);
  float Amt=0;bool bSaro=false;
  const bool bSame=DebtSpend(B,12,2,false,Amt,bSaro);
  const bool bBarred=DebtSpend(B,13,2,true,Amt,bSaro);
  const bool bWeek1=DebtSpend(B,13,1,false,Amt,bSaro);
  const bool bNext=DebtSpend(B,13,2,false,Amt,bSaro);
  const bool bNextOk=bNext&&Near(Amt,1.f)&&!bSaro;
  FBook L;Reset(L);AddDebt(L,26,DebtIgnoredBit,-1,0.,0.);
  const bool bLate=DebtSpend(L,27,4,false,Amt,bSaro)&&!DebtSpend(L,28,4,false,Amt,bSaro)&&!DebtSpend(L,29,4,false,Amt,bSaro);
  FBook H;Reset(H);AddDebt(H,16,DebtIgnoredBit,-1,0.,0.);AddDebt(H,16,DebtLeftBit,-1,0.,0.);AddDebt(H,17,DebtIgnoredBit,-1,0.,0.);
  const bool bSaroW3=DebtSpend(H,18,3,false,Amt,bSaro)&&bSaro&&Amt>=DebtSaroFrom;
  FBook W2;Reset(W2);AddDebt(W2,10,DebtIgnoredBit,-1,0.,0.);AddDebt(W2,10,DebtLeftBit,-1,0.,0.);AddDebt(W2,11,DebtIgnoredBit,-1,0.,0.);
  const bool bNoSaroW2=DebtSpend(W2,12,2,false,Amt,bSaro)&&!bSaro;
  FBook Small;Reset(Small);AddDebt(Small,10,DebtHomeBit,-1,0.,0.);
  const bool bSmallWaits=DebtSpend(Small,11,2,false,Amt,bSaro)&&!DebtSpend(Small,12,2,false,Amt,bSaro); // .75 the next night, .375 after: too little
  Check(!bSame&&!bBarred&&!bWeek1&&bNextOk&&bLate&&bSaroW3&&bNoSaroW2&&bSmallWaits,TEXT("spent the next night of weeks 2-4 to 27 (not the same night, a quiet, answer or card night, after 27); the yard only from 2 in weeks 3-4"));
  const bool bBoost=DebtBoost(1.f,false)>1.f&&DebtBoost(DebtCap,false)<=BoostMax&&DebtBoost(DebtCap,true)<=DangerMax&&DebtBoost(0.f,false)==1.f&&DebtBoost(DebtCap,false)>DebtBoost(1.f,false);
  // the hook: the act avoided when it is one of the week's hooks and fits tonight; anything else as before
  const TArray<FAct>& Cat=S47Hive::Catalog();
  bool bPrefer=Cat.Num()==0,bSameAsOld=true,bUnfit=true;
  if(Cat.Num()>0)
  {
   FMind HM;S47HiveCore::Reset(HM,4711);HM.Plan.Night=10;HM.Plan.Phase=1;
   FBook E;Reset(E);
   const int32 Old=HookAct(Cat.GetData(),Cat.Num(),HM,E,10,false);
   bSameAsOld=HookAct(Cat.GetData(),Cat.Num(),HM,E,10,false,-1)==Old;
   int32 Fits=0;
   for(const TCHAR* Id:{TEXT("farm_lights"),TEXT("landing_trace"),TEXT("cattle_ring"),TEXT("carcass"),TEXT("truck_tracks"),TEXT("cairn_stones")})
   {const int32 I=S47Hive::Find(FName(Id));if(I>=0&&HookAct(Cat.GetData(),Cat.Num(),HM,E,10,false,I)==I)++Fits;}
   bPrefer=Old<0||Fits>=1; // (each of the week's hooks that fits tonight is taken when it is the one avoided)
   const int32 Ring=S47Hive::Find(FName(TEXT("phone_one_ring")));
   if(Ring>=0)bUnfit=HookAct(Cat.GetData(),Cat.Num(),HM,E,10,false,Ring)==Old;
  }
  Check(bBoost&&bPrefer&&bSameAsOld&&bUnfit,TEXT("the debt's hook is the act avoided when it fits the week (a station act never), and comes by the amount (a danger never past its bound)"));
 }
 // 5. nothing with the switch 0 (the live book and the field watch untouched)
 {
  const int32 Was=DbForce;const bool bWasPend=bDbOnPend;
  SetDebtForTest(0);
  const FBook Before=Live();
  DebtNightBegins(20);DebtNoteOn(NAME_None);
  const FBook& After=Live();
  const bool bSame=After.Debt==Before.Debt&&After.DebtNight==Before.DebtNight&&After.DebtSpent==Before.DebtSpent&&bDbOnPend==bWasPend;
  const bool bOff=!RetreatDebtOn();
  FBook Z;Reset(Z);S47J::FObj O=S47J::New();bool bAny=false;SaveDebt(Z,O,bAny);
  SetDebtForTest(Was);
  Check(bOff&&bSame&&!bAny&&O->Values.Num()==0,TEXT("s47.hive.RetreatDebt 0: nothing read or written, no debt nothing saved"));
 }
 // 6. an older save loads (no debt), and the debt is saved with the Hive's book
 {
  FBook Old;LoadBook(Old,S47J::Read(TEXT("{\"luredNight\":12,\"answerNight\":11}")));
  const bool bOld=Old.Debt==0.f&&Old.DebtAct==-1&&Old.DebtSpent==0&&!Old.bDebtSaro&&Old.LuredNight==12;
  FBook R;Reset(R);R.Debt=2.25f;R.DebtNight=14;R.DebtKind=3;R.DebtDeg=123.;R.DebtM=2000.;R.DebtSpent=13;R.DebtAmt=1.f;R.bDebtSaro=true;
  const TArray<FAct>& Cat=S47Hive::Catalog();
  R.DebtAct=int16(Cat.Num()>0?S47Hive::Find(FName(TEXT("cattle_ring"))):-1);
  FBook Back;LoadBook(Back,SaveBook(R));
  const bool bBack=Near(Back.Debt,2.25f)&&Back.DebtNight==14&&Back.DebtKind==3&&FMath::IsNearlyEqual(Back.DebtDeg,123.)&&FMath::IsNearlyEqual(Back.DebtM,2000.)&&Back.DebtSpent==13&&Near(Back.DebtAmt,1.f)&&Back.bDebtSaro
   &&Back.DebtAct==R.DebtAct;
  FBook Fresh;LoadBook(Fresh,S47J::FObj());
  Check(bOld&&bBack&&Fresh.Debt==0.f&&Fresh.DebtAct==-1,TEXT("an older save loads with no debt; the debt, its aim and its spent night come back with the Hive's book"));
 }
 return bOk;
}
