// RETREAT-DEBT-20261203: see S47HiveAuthor.h (s47.hive.RetreatDebt).
#include "S47HiveAuthor.h"
#include "HAL/IConsoleManager.h"
#include "S47Crosstalk.h"
#include "S47EventPlaces.h"
#include "S47Gaze.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47SaroSave.h"
#include "S47StrikeField.h"
#include "S47World.h"

namespace S47HiveDebtLocal
{
 using namespace S47HiveCore;
 TAutoConsoleVariable<int32> DbCvDebt(TEXT("s47.hive.RetreatDebt"),1,TEXT("RETREAT-DEBT-20261203 (NattForNatt/PLAN.md 4: «Tilbaketrekking som gjeld»): 1 with s47.hive.Author what the player turns away from (a lure let go at the receiver and its hook never reached; or a night an act out on the land was shown or announced and the player never went out; a field place left while its act is still on, not driven back toward, and home inside SARO within the hour) adds a hidden debt to the Hive's book (at most 1 a night, capped at 3, halves each night it waits); a later night of weeks 2-4 (to night 27; never the night after a spend, at most three a week, never a quiet, big, case, post, church, field case, cryptid, answer, job card or story night) the Hive spends it: a lure is sent, its hook the act avoided and its bearing the place avoided, and from a debt of 2 in weeks 3-4 the craft over SARO's yard; the hook then comes even if the lure is let go again. Every gate as ever (the night's loud slots and tally, 22:00 and night 5, no lures from 28). 0: as before (nothing read, nothing saved)."));
 int32 DbForce=-1;
 TAutoConsoleVariable<int32> DbCvLure(TEXT("s47.hive.LureDebt"),1,TEXT("LURE-DEBT-20261204 (NattForNatt/PLAN.md 4, needs s47.hive.RetreatDebt): 1 the debt is felt: a night out where everything shown away from SARO was missed in the gaze log adds a small debt; a stayed-home or missed night aims the debt at the act avoided; the debt's lure points nearer to SARO by the amount (never under 600 m), and leaves an OPS line (RETURNED, the distance now and before) and a CROSSTALK record that says it came back. 0: as RetreatDebt alone."));
 int32 DbLureForce=-1;
 bool DbLureSwitch(){return DbLureForce>=0?DbLureForce!=0:DbCvLure.GetValueOnGameThread()!=0;} // (the switch alone; LureDebtOn adds RetreatDebt)
 TAutoConsoleVariable<int32> DbCvSpine(TEXT("s47.hive.SpineDebt"),1,TEXT("SPINE-DEBT-20261205 (RANKING-3 N-25, needs s47.hive.LureDebt): 1 a spine row or spine beat never met (pencilled missed at its place, nights 8-26) adds .75 to the Hive's debt, aimed at that place's bearing and distance from SARO; the debt's lure then comes back nearer on that bearing (OPS RETURNED). A place nearer SARO than 300 m or no place adds nothing, at most 1 a night with every other kind, and a debt carrying a spine miss is never spent over SARO's yard. 0: as LureDebt alone."));
 int32 DbSpineForce=-1;
 bool DbSpineSwitch(){return DbSpineForce>=0?DbSpineForce!=0:DbCvSpine.GetValueOnGameThread()!=0;} // (the switch alone; SpineDebtOn adds LureDebt)
 int32 DbWatched=0,DbBarredNight=0;     // the night watched from its start (PrepareNight: a Continue mid-night is not), and a barred night
 // the field watch: what is on, where, until when; armed (on foot near it), left (gone while it was on)
 bool bDbOnPend=false,bDbOnCone=false;FName DbOnId;double DbOnUntil=-1,DbOnDeg=0;FVector2D DbOnAt=FVector2D::ZeroVector;
 bool bDbArmed=false,bDbLeft=false;int32 DbArmNight=0,DbDoneNight=0;double DbLeftUntil=-1,DbLeftFar=0;FVector2D DbAt=FVector2D::ZeroVector;
 float DbAmountOf(uint8 Kind){return Kind==S47HiveAuthor::DebtIgnoredBit?S47HiveAuthor::DebtIgnored:Kind==S47HiveAuthor::DebtLeftBit?S47HiveAuthor::DebtLeft:Kind==S47HiveAuthor::DebtHomeBit?S47HiveAuthor::DebtHome:Kind==S47HiveAuthor::DebtMissedBit?(DbLureSwitch()?S47HiveAuthor::DebtMissed:0.f):Kind==S47HiveAuthor::DebtSpineBit?(DbLureSwitch()&&DbSpineSwitch()?S47HiveAuthor::DebtSpine:0.f):0.f;}
 float DbTonight(uint8 Kinds){float T=0;for(const uint8 K:{uint8(S47HiveAuthor::DebtIgnoredBit),uint8(S47HiveAuthor::DebtLeftBit),uint8(S47HiveAuthor::DebtHomeBit),S47HiveAuthor::DebtMissedBit,S47HiveAuthor::DebtSpineBit})if(Kinds&K)T+=DbAmountOf(K);return T;}
 const TCHAR* DbActName(int32 Act){const TArray<FAct>& A=S47Hive::Catalog();return A.IsValidIndex(Act)?A[Act].Id:TEXT("none");}
 int32 DbWeekOf(int32 Night){return Night<=0||Night>30?0:Night>=22?4:(Night-1)/7+1;}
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
 void DbClearWatch(){bDbOnPend=false;bDbOnCone=false;DbOnId=NAME_None;DbOnUntil=-1;bDbArmed=false;bDbLeft=false;DbLeftUntil=-1;DbLeftFar=0;}
}

// (no file-scope using: the unity build puts other files' locals beside these)
namespace S47HiveAuthor { using namespace S47HiveDebtLocal; }

bool S47HiveAuthor::RetreatDebtOn(){return (DbForce>=0?DbForce!=0:DbCvDebt.GetValueOnGameThread()!=0)&&AuthorOn();}
void S47HiveAuthor::SetDebtForTest(int32 On){DbForce=On;}
bool S47HiveAuthor::LureDebtOn(){return DbLureSwitch()&&RetreatDebtOn();}
void S47HiveAuthor::SetLureDebtForTest(int32 On){DbLureForce=On;}
bool S47HiveAuthor::SpineDebtOn(){return DbSpineSwitch()&&LureDebtOn();}
void S47HiveAuthor::SetSpineDebtForTest(int32 On){DbSpineForce=On;}

// ---------------------------------------------------------------- pure

const TCHAR* S47HiveAuthor::DebtWhy(uint8 Kind)
{
 return Kind==DebtIgnoredBit?TEXT("lure ignored"):Kind==DebtLeftBit?TEXT("left the field"):Kind==DebtHomeBit?TEXT("stayed home"):Kind==DebtMissedBit?TEXT("all missed"):Kind==DebtSpineBit?TEXT("a place never gone to"):TEXT("?");
}
int32 S47HiveAuthor::DebtWeekStart(int32 Night){return Night>=22?22:Night<=1?1:((Night-1)/7)*7+1;}
int32 S47HiveAuthor::DebtSpendsInWeek(const FBook& B,int32 Night)
{
 int32 Count=0;
 for(int32 Bit=DebtWeekStart(Night);Bit<=Night&&Bit<32;++Bit)if(B.DebtSpends&(1u<<Bit))++Count;
 return Count;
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
 // last night's spend is over (nothing of it written again)
 if(B.DebtSpent>0&&B.DebtSpent<Night){B.DebtSpent=0;B.DebtAmt=0;B.bDebtSaro=false;B.DebtSpentDeg=0;B.DebtSpentM=0;B.DebtSpentWhy=0;}
 // the spend nights are kept only while they count: last night's (the cool-down) and this week's (the week's three)
 const int32 KeepFrom=FMath::Min(DebtWeekStart(Night),Night-1);
 for(int32 Bit=0;Bit<32&&Bit<KeepFrom;++Bit)B.DebtSpends&=~(1u<<Bit);
 const float Due=DebtDue(B,Night);
 if(Due<=0.f){B.Debt=0;B.DebtKind=0;B.DebtWhyAll=0;return;}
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
 // the aim: what was avoided last (also on a spend night: tonight's lure keeps its own, DebtSpentDeg/M); a debt from nothing forgets the old aim
 if(B.Debt<=0.f){B.DebtAct=-1;B.DebtDeg=0;B.DebtM=0;B.DebtWhyAll=0;}
 B.DebtWhyAll|=Kind; // LURE-DEBT-20261204 (what the record will say)
 if(Act>=0)B.DebtAct=int16(Act);
 if(Metres>0&&FMath::IsFinite(Metres)&&FMath::IsFinite(Deg)){B.DebtDeg=FMath::Fmod(FMath::Fmod(Deg,360.)+360.,360.);B.DebtM=FMath::Min(Metres,20000.);}
 B.Debt=FMath::Min(DebtCap,B.Debt+Add);
 return Add;
}
uint8 S47HiveAuthor::RetreatOf(const FMind& M,const FAct* A,int32 N,bool bLureNight,bool bHookShown,bool bWatched,bool bQuiet,int32& OutAct)
{
 OutAct=-1;
 const FPlan& P=M.Plan;
 if(bQuiet||P.Night<DebtFirstNight||P.Night>DebtLastNight||P.Phase<1||P.Phase>=PhaseGone||M.Now.Taken>0)return 0;
 // an act planned away from the station that was shown or announced (its carrier reached the player), its beat first
 int32 Out=-1;bool bBeat=false;
 if(A)for(int32 K=0;K<P.Count&&K<MaxPlan;++K)
 {
  const int32 I=P.Act[K];
  if(I<0||I>=N)continue;
  const uint8 W=A[I].Where;
  if(!(W&(WLand|WRoad|WTown))||(W&(WSaro|WAny)))continue;
  if(!P.bShown[K]&&P.EmitHeard[K]==EHNone)continue; // (it never came nor was heard of: nothing was turned away from)
  if(Out<0||(!bBeat&&P.Role[K]==RBeat)){Out=I;bBeat=P.Role[K]==RBeat;}
 }
 OutAct=Out;
 // one behaviour, one kind: the lure let go (the receiver heard it go by, never caught; its hook never reached, nothing caught or
 // followed tonight) is the larger, else the night not gone out
 if(bLureNight&&P.EmitHeard[MaxPlan]==EHIgnored&&!bHookShown&&M.Now.Caught==0&&M.Now.Followed==0)return DebtIgnoredBit;
 const bool bLureHeard=bLureNight&&P.EmitHeard[MaxPlan]!=EHNone;
 if(bWatched&&M.Now.AwaySeconds<float(DebtHomeAwayS)&&(Out>=0||bLureHeard))return DebtHomeBit;
 return 0;
}
bool S47HiveAuthor::DebtSpend(const FBook& B,int32 Night,int32 Week,bool bBarred,float& OutAmt,bool& bOutSaro)
{
 OutAmt=0;bOutSaro=false;
 if(bBarred||Week<2||Week>4||Night<=DebtFirstNight||Night>DebtSpendLast||B.DebtSpent==Night||B.DebtNight>=Night)return false;
 if(Night-1>=0&&Night-1<32&&(B.DebtSpends&(1u<<(Night-1))))return false; // the night after a spend: it may grow, it is not spent
 if(DebtSpendsInWeek(B,Night)>=DebtWeekMax)return false;
 const float Due=DebtDue(B,Night);
 if(Due<DebtSpendFrom)return false;
 OutAmt=Due;
 bOutSaro=Week>=3&&Due>=DebtSaroFrom; // (weeks 3-4 only: nights 15 on, past Tom's night 5)
 // SPINE-DEBT-20261205: a debt that carries a spine miss comes on the missed place's bearing (pulled in, never under 600 m), never
 // to the yard: a stacked lure debt and spine debt never bring the craft to SARO's door
 if(bOutSaro&&DbSpineSwitch()&&(B.DebtWhyAll&DebtSpineBit))bOutSaro=false;
 return true;
}
void S47HiveAuthor::SpendDebt(FBook& B,int32 Night,float Amount,bool bSaro)
{
 B.DebtSpentWhy=B.DebtWhyAll;B.DebtWhyAll=0; // LURE-DEBT-20261204
 B.Debt=0;B.DebtKind=0;
 B.DebtSpent=Night;B.DebtAmt=FMath::Clamp(Amount,0.f,DebtCap);B.bDebtSaro=bSaro;B.DebtSpentDeg=B.DebtDeg;B.DebtSpentM=B.DebtM;
 if(Night>=0&&Night<32)B.DebtSpends|=1u<<Night;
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
 B.Debt=0;B.DebtNight=0;B.DebtKind=0;B.DebtAct=-1;B.DebtDeg=0;B.DebtM=0;B.DebtSpent=0;B.DebtAmt=0;B.bDebtSaro=false;B.DebtSpentDeg=0;B.DebtSpentM=0;B.DebtSpends=0;
 if(!Saved.IsValid())return;
 const auto Fin=[](double V,double Lo,double Hi){return FMath::IsFinite(V)?FMath::Clamp(V,Lo,Hi):0.;};
 B.Debt=float(Fin(S47J::Num(Saved,TEXT("debt")),0.,double(DebtCap)));
 B.DebtNight=FMath::Clamp(S47J::Int(Saved,TEXT("debtNight")),0,100000);
 B.DebtKind=uint8(FMath::Clamp(S47J::Int(Saved,TEXT("debtKind")),0,31)); // (LURE-DEBT-20261204: 8 the missed kind; SPINE-DEBT-20261205: 16 the spine's; an older save never has more than 7)
 const FString Act=S47J::Str(Saved,TEXT("debtAct"));
 B.DebtAct=int16(Act.IsEmpty()?-1:S47Hive::Find(FName(*Act)));
 B.DebtDeg=Fin(S47J::Num(Saved,TEXT("debtDeg")),0.,359.999);B.DebtM=Fin(S47J::Num(Saved,TEXT("debtM")),0.,20000.);
 B.DebtSpent=FMath::Clamp(S47J::Int(Saved,TEXT("debtSpent")),0,100000);
 B.DebtAmt=float(Fin(S47J::Num(Saved,TEXT("debtAmt")),0.,double(DebtCap)));
 B.bDebtSaro=S47J::Bool(Saved,TEXT("debtSaro"));
 B.DebtSpentDeg=Fin(S47J::Num(Saved,TEXT("debtSpentDeg")),0.,359.999);B.DebtSpentM=Fin(S47J::Num(Saved,TEXT("debtSpentM")),0.,20000.);
 B.DebtSpends=uint32(Fin(S47J::Num(Saved,TEXT("debtSpends")),0.,2147483647.));
 B.DebtWhyAll=uint8(FMath::Clamp(S47J::Int(Saved,TEXT("debtWhy")),0,31));B.DebtSpentWhy=uint8(FMath::Clamp(S47J::Int(Saved,TEXT("debtSpentWhy")),0,31)); // LURE-DEBT-20261204 (absent: 0)
}
void S47HiveAuthor::SaveDebt(const FBook& B,const S47J::FObj& O,bool& bAny){SaveDebtWith(B,O,bAny,LureDebtOn());}
void S47HiveAuthor::SaveDebtWith(const FBook& B,const S47J::FObj& O,bool& bAny,bool bWhy)
{
 // only live debt, tonight's spend, or the spend nights that still count (cleared within a week): never written forever
 if(!O.IsValid()||!(B.Debt>0.f||B.DebtSpent>0||B.DebtSpends!=0))return;
 bAny=true;
 if(B.Debt>0.f)
 {
  S47J::Set(O,TEXT("debt"),double(B.Debt));S47J::Set(O,TEXT("debtNight"),B.DebtNight);S47J::Set(O,TEXT("debtKind"),int32(B.DebtKind));
  const TArray<FAct>& A=S47Hive::Catalog();
  if(A.IsValidIndex(B.DebtAct))S47J::Set(O,TEXT("debtAct"),A[B.DebtAct].Id);
  if(B.DebtM>0){S47J::Set(O,TEXT("debtDeg"),B.DebtDeg);S47J::Set(O,TEXT("debtM"),B.DebtM);}
 }
 if(B.DebtSpent>0)
 {
  S47J::Set(O,TEXT("debtSpent"),B.DebtSpent);S47J::Set(O,TEXT("debtAmt"),double(B.DebtAmt));if(B.bDebtSaro)S47J::Set(O,TEXT("debtSaro"),true);
  if(B.DebtSpentM>0){S47J::Set(O,TEXT("debtSpentDeg"),B.DebtSpentDeg);S47J::Set(O,TEXT("debtSpentM"),B.DebtSpentM);}
 }
 if(B.DebtSpends!=0)S47J::Set(O,TEXT("debtSpends"),double(B.DebtSpends));
 if(bWhy) // LURE-DEBT-20261204 (only with its switch: 0 writes exactly what RetreatDebt wrote)
 {
  if(B.Debt>0.f&&B.DebtWhyAll)S47J::Set(O,TEXT("debtWhy"),int32(B.DebtWhyAll));
  if(B.DebtSpent>0&&B.DebtSpentWhy)S47J::Set(O,TEXT("debtSpentWhy"),int32(B.DebtSpentWhy));
 }
}

// ---------------------------------------------------------------- the game

void S47HiveAuthor::DebtStop(){DbWatched=0;DbBarredNight=0;DbClearWatch();DbArmNight=0;DbDoneNight=0;}
void S47HiveAuthor::DebtNightBegins(int32 Night,bool bBarred)
{
 if(!RetreatDebtOn())return;
 DbWatched=Night;DbBarredNight=bBarred?Night:0;
 DbClearWatch(); // (nothing of last night is on)
 DecayDebt(Live(),Night);
}
bool S47HiveAuthor::DebtBarred(int32 Night){return Night>0&&DbBarredNight==Night;}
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
 int32 LureAct=bLure&&!Lure.ActId.IsNone()?S47Hive::Find(Lure.ActId):-1;
 if(LureAct<0&&B.HookNight==P.Night)LureAct=B.HookAct;
 // HOOK-WAITS: the hook came (the player reached it anyway): the lure was not let go
 bool bHookShown=A.IsValidIndex(LureAct)&&ShownTonight(FName(A[LureAct].Id),P.Night);
 for(int32 K=0;K<P.Count&&K<MaxPlan;++K)bHookShown|=LureAct>=0&&P.Act[K]==LureAct&&P.bShown[K];
 int32 Act=-1;
 const uint8 Kind=RetreatOf(M,A.GetData(),A.Num(),P.bLure||bLure,bHookShown,DbWatched==P.Night,CryptidNight(S47Hive::GameSeed(),P.Night),Act);
 if(Kind==DebtIgnoredBit)
 {
  const bool bPlace=bLure&&Lure.bBearing&&!Lure.bAtSaro&&!Lure.bNoPlace;
  DbAdd(P.Night,DebtIgnoredBit,LureAct>=0?LureAct:Act,bPlace?Lure.BearingDeg:0.,bPlace?Lure.DistanceM:0.);
  return;
 }
 // LURE-DEBT-20261204 (s47.hive.LureDebt): the act avoided where tonight's emissions put it (a place out on the land), and the gaze log
 const bool bFelt=LureDebtOn();
 double AimDeg=0,AimM=0;
 if(bFelt&&A.IsValidIndex(Act))
  for(const FS47HiveEmission& E:S47Hive::TonightEmissions())
   if(E.Night==P.Night&&!E.bLure&&E.ActId==FName(A[Act].Id)&&E.bBearing&&!E.bAtSaro&&!E.bNoPlace&&E.DistanceM>=S47Crosstalk::LeakMinM&&FMath::IsFinite(E.BearingDeg)&&FMath::IsFinite(E.DistanceM))
   {AimDeg=E.BearingDeg;AimM=E.DistanceM;break;}
 if(Kind==DebtHomeBit){DbAdd(P.Night,DebtHomeBit,Act,AimDeg,AimM);return;}
 int32 Seen=0,Missed=0;
 if(bFelt)for(const S47Gaze::FRecord& R:S47Gaze::Records())
 {
  if(R.Night!=P.Night||R.Place==TEXT("saro"))continue;
  if(R.Verdict==S47Gaze::EVerdict::Missed)++Missed;else ++Seen;
 }
 // (never on top of another kind tonight: a field left already counted)
 if(MissedOf(bFelt,B.DebtNight==P.Night?uint8(Kind|B.DebtKind):Kind,Act,DbWatched==P.Night,Seen,Missed)==DebtMissedBit)
 {
  UE_LOG(LogTemp,Display,TEXT("S47: hive debt: night %d out, yet all %d of tonight's things away from SARO missed in the gaze log (%s)"),P.Night,Missed,DbActName(Act));
  DbAdd(P.Night,DebtMissedBit,Act,AimDeg,AimM);
 }
}
void S47HiveAuthor::DebtNoteOn(FName Id)
{
 if(!RetreatDebtOn())return;
 if(!Id.IsNone())
 {
  const int32 I=S47Hive::Find(Id);
  const TArray<FAct>& A=S47Hive::Catalog();
  if(!A.IsValidIndex(I)||!(A[I].Where&(WLand|WRoad|WAny)))return; // (only a Hive act out on the land, or wherever the player is)
 }
 bDbOnPend=true;DbOnId=Id;
}
void S47HiveAuthor::DebtStep(US47Main* M,FS47FreeformSession& S,int32 Night,double Clock,bool bPass)
{
 if(!RetreatDebtOn()||!M||Night<DebtFirstNight||Night>DebtLastNight||!FMath::IsFinite(Clock)){DbClearWatch();return;}
 if((bDbArmed||bDbLeft)&&DbArmNight!=Night){bDbArmed=false;bDbLeft=false;}
 FVector2D Me=FVector2D::ZeroVector;
 const bool bMe=S.EventPlaces&&S.EventPlaces->PlayerRoad(Me);
 // what came: where it is (its act's place; a bearing only: its cone; a dread beat or the craft over the lure site: where the player is)
 if(bDbOnPend)
 {
  bDbOnPend=false;
  if(DbOnId.IsNone()){if(bMe){DbOnAt=Me;bDbOnCone=false;DbOnUntil=Clock+DebtOnHoldS;}}
  else for(const FS47HiveEmission& E:S47Hive::TonightEmissions())
  {
   if(E.ActId!=DbOnId||!E.bBearing||E.bAtSaro||E.bNoPlace)continue;
   if(!E.PlaceId.IsEmpty()){DbOnAt=S47Crosstalk::PointAt(E.BearingDeg,E.DistanceM);bDbOnCone=false;}
   else{bDbOnCone=true;DbOnDeg=E.BearingDeg;}
   DbOnUntil=Clock+DebtOnHoldS;
   break;
  }
 }
 if(bPass&&!(Clock<DbOnUntil)&&bMe){DbOnAt=Me;bDbOnCone=false;DbOnUntil=Clock+DebtOnHoldS;}
 if(DbDoneNight==Night)return; // (one a night)
 const bool bOn=Clock<DbOnUntil;
 const bool bDriving=M->World&&M->World->bDriving;
 const bool bOnFoot=S.AwayOutdoorsNow()&&!bDriving;
 // left while it was on: driving back toward it is not a retreat; home inside the station within the hour is
 if(bDbLeft)
 {
  const double D=bMe?FVector2D::Distance(Me,DbAt):DbLeftFar;
  if(D<DbLeftFar-DebtTowardM){bDbLeft=false;return;}
  DbLeftFar=FMath::Max(DbLeftFar,D);
  if(S47SaroSave::InStation(M))
  {
   bDbLeft=false;DbDoneNight=Night;
   double Deg=0,Metres=0;
   DbBearing(DbAt,Deg,Metres);
   DbAdd(Night,DebtLeftBit,-1,Deg,Metres);
  }
  else if(Clock>DbLeftUntil)bDbLeft=false;
  return;
 }
 // out on foot at it while it is on: did the player stay with it
 if(bDbArmed)
 {
  if(!bOnFoot){bDbArmed=false;if(bOn){bDbLeft=true;DbLeftUntil=Clock+DebtLeaveS;DbLeftFar=bMe?FVector2D::Distance(Me,DbAt):0.;}}
  else if(!bOn)bDbArmed=false; // it ended with the player still there
  return;
 }
 if(!bOn||!bOnFoot||!bMe)return;
 bool bNear=false;
 if(!bDbOnCone)bNear=FVector2D::Distance(Me,DbOnAt)<=DebtNearM;
 else{double Deg=0,Metres=0;if(DbBearing(Me,Deg,Metres))bNear=Metres>=S47Crosstalk::LeakMinM&&FMath::Abs(FMath::Fmod(Deg-DbOnDeg+540.,360.)-180.)<=DebtConeDeg;}
 if(bNear){bDbArmed=true;DbArmNight=Night;DbAt=bDbOnCone?Me:DbOnAt;}
}
void S47HiveAuthor::NoteDebtSpent(int32 Night,float Amount,bool bSaro,int32 Act)
{
 FBook& B=Live();
 SpendDebt(B,Night,Amount,bSaro);
 UE_LOG(LogTemp,Display,TEXT("S47: debt: night %d spends %.2f: tonight's lure leads to %s%s"),Night,Amount,DbActName(Act),
  bSaro?TEXT(" over SARO's yard"):B.DebtSpentM>0?*FString::Printf(TEXT(" at %03.0f %.0f m, where the operator turned away"),B.DebtSpentDeg,B.DebtSpentM):TEXT(", the act the operator turned away from"));
 auto O=S47J::New();
 S47J::Set(O,TEXT("t"),TEXT("debt"));S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("spent"),FMath::RoundToDouble(Amount*100.)/100.);
 S47J::Set(O,TEXT("act"),DbActName(Act));S47J::Set(O,TEXT("at"),bSaro?TEXT("saro"):B.DebtSpentM>0?TEXT("place"):TEXT("act"));
 // LURE-DEBT-20261204: the lure nearer by the amount (as ShapeGame points it)
 if(LureDebtOn()&&!bSaro&&B.DebtSpentM>=S47Crosstalk::LeakMinM)
 {
  const double Was=FMath::Min(B.DebtSpentM,S47Crosstalk::LeakMaxM),Now=DebtAimM(true,Amount,B.DebtSpentDeg,Was);
  S47J::Set(O,TEXT("pulled"),FMath::RoundToDouble(Now));
  UE_LOG(LogTemp,Display,TEXT("S47: hive debt: night %d the lure pulled in on %03.0f: %.0f m from SARO, was %.0f m (debt %.2f)"),Night,B.DebtSpentDeg,Now,Was,Amount);
 }
 else if(LureDebtOn()&&bSaro)UE_LOG(LogTemp,Display,TEXT("S47: hive debt: night %d the lure comes to the yard itself (debt %.2f)"),Night,Amount);
 S47Hive::Journal(S47J::Write(O));
}

// ---------------------------------------------------------------- LURE-DEBT-20261204: the debt felt

uint8 S47HiveAuthor::MissedOf(bool bOn,uint8 Kind,int32 Act,bool bWatched,int32 Seen,int32 Missed)
{
 return bOn&&Kind==0&&Act>=0&&bWatched&&Missed>0&&Seen==0?DebtMissedBit:0;
}
double S47HiveAuthor::DebtPullM(bool bOn,float Amount,double Metres)
{
 if(!bOn||!(Amount>0.f)||!FMath::IsFinite(Metres)||!(Metres>0.))return Metres;
 const double F=FMath::Clamp(1.-double(DebtPullK)*FMath::Min(double(Amount),double(DebtCap)),double(DebtPullMinF),1.);
 return FMath::Max(Metres*F,FMath::Min(Metres,DebtPullFloorM));
}
double S47HiveAuthor::DebtAimM(bool bOn,float Amount,double Deg,double Metres)
{
 const double Now=DebtPullM(bOn,Amount,Metres);
 if(Now==Metres)return Metres;
 const FVector2D P=S47Crosstalk::PointAt(Deg,Now);
 return S47Crosstalk::LeakFits(P.X,P.Y)?Now:Metres; // (the pulled point must still be a leak's place: else where it was)
}
bool S47HiveAuthor::DebtPulled(double NowM,double WasM){return FMath::IsFinite(NowM)&&FMath::IsFinite(WasM)&&WasM-NowM>=DebtPulledM;}
namespace S47HiveDebtLocal
{
 int32 DbWhole(double Deg){int32 W=FMath::RoundToInt(FMath::Fmod(FMath::Fmod(FMath::IsFinite(Deg)?Deg:0.,360.)+360.,360.))%360;if(W%100==47)W=(W+1)%360;return W;}
 FString DbKm(double M){return FString::Printf(TEXT("%.1f"),FMath::Clamp(FMath::IsFinite(M)?M:0.,0.,99000.)/1000.);}
}
FString S47HiveAuthor::DebtOpsLine(bool bSaro,double Deg,double NowM,double WasM,bool bPulled)
{
 if(bSaro)return TEXT("RX UNSCHED  BRG ---  RETURNED  OVERHEAD");
 if(!bPulled)return FString::Printf(TEXT("RX UNSCHED  BRG %03d  RETURNED  %s KM"),DbWhole(Deg),*DbKm(NowM));
 return FString::Printf(TEXT("RX UNSCHED  BRG %03d  RETURNED  %s KM, WAS %s"),DbWhole(Deg),*DbKm(NowM),*DbKm(WasM));
}
FString S47HiveAuthor::DebtRecordWords(bool bSaro,uint8 Why,bool bPulled)
{
 // by what made the debt: a lure let go first, then a field turned back from, else a place never gone to (home, or out and not looked)
 if(bSaro)return (Why&DebtIgnoredBit)?FString(TEXT(" It came back after I let it go by, and this time it is over the station."))
  :FString(TEXT(" It came back, and this time it is over the station."));
 const TCHAR* Bearing=(Why&DebtIgnoredBit)?TEXT("the bearing I let go by"):(Why&DebtLeftBit)?TEXT("the bearing I turned back from"):TEXT("the bearing I never went to");
 return bPulled?FString::Printf(TEXT(" It came back on %s, and it is nearer than it was."),Bearing):FString::Printf(TEXT(" It came back on %s."),Bearing);
}
bool S47HiveAuthor::DebtToldFor(const FS47HiveEmission& E,FString* OutOps,FString* OutWords)
{
 if(!E.bLure||E.DebtWhy==0)return false;
 const bool bSaro=E.bAtSaro;
 if(!bSaro&&!(E.PlaceId==TEXT("debt")&&E.bBearing))return false;
 if(OutOps)*OutOps=DebtOpsLine(bSaro,E.BearingDeg,E.DistanceM,E.DebtWasM,E.bDebtPulled);
 if(OutWords)*OutWords=DebtRecordWords(bSaro,E.DebtWhy,E.bDebtPulled);
 return true;
}

// ---------------------------------------------------------------- SPINE-DEBT-20261205: a place never gone to

float S47HiveAuthor::AddSpineDebt(FBook& B,int32 Night,double X,double Z)
{
 double Deg=0,Metres=0;
 if(!DbSpineSwitch()||!DbLureSwitch()||!FMath::IsFinite(X)||!FMath::IsFinite(Z)||!DbBearing(FVector2D(X,Z),Deg,Metres)||Metres<S47Crosstalk::LeakMinM)return 0.f;
 return AddDebt(B,Night,DebtSpineBit,-1,Deg,Metres);
}
void S47HiveAuthor::DebtNoteSpineMissed(int32 Night,double X,double Z)
{
 if(!SpineDebtOn()||Night<DebtFirstNight||Night>DebtLastNight)return;
 double Deg=0,Metres=0;
 if(!FMath::IsFinite(X)||!FMath::IsFinite(Z)||!DbBearing(FVector2D(X,Z),Deg,Metres)||Metres<S47Crosstalk::LeakMinM)
 {
  UE_LOG(LogTemp,Display,TEXT("S47: hive debt: night %d spine miss %.0f m from SARO: too near the station to come back, no debt"),Night,Metres);
  return;
 }
 DbAdd(Night,DebtSpineBit,-1,Deg,Metres); // (logged "S47: debt: night N +0.75 (a place never gone to): ..., aimed at none, BRG M m from SARO")
}

// ---------------------------------------------------------------- the self-test (pure; the live book untouched)

bool S47HiveAuthor::DebtSelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&](bool b,const FString& What){Lines.Add(FString::Printf(TEXT("%s hive debt: %s"),b?TEXT("ok"):TEXT("FAIL"),*What));bOk&=b;};
 const auto Near=[](float X,float Y){return FMath::Abs(X-Y)<1e-4f;};
 // 1. added on retreat: one of each kind a night, at most DebtNightMax (1) a night, only nights 8-26
 {
  FBook B;Reset(B);
  const float A1=AddDebt(B,10,DebtIgnoredBit,-1,90.,1500.);
  const float A2=AddDebt(B,10,DebtIgnoredBit,-1,0.,0.);
  const float A3=AddDebt(B,10,DebtHomeBit,-1,0.,0.);
  const float A4=AddDebt(B,10,DebtLeftBit,-1,0.,0.);
  FBook C;Reset(C);
  const bool bEdges=AddDebt(C,5,DebtIgnoredBit,-1,0.,0.)==0.f&&AddDebt(C,27,DebtHomeBit,-1,0.,0.)==0.f&&C.Debt==0.f&&AddDebt(C,12,0,-1,0.,0.)==0.f;
  Check(Near(A1,DebtIgnored)&&A2==0.f&&A3==0.f&&A4==0.f&&Near(B.Debt,DebtNightMax)&&B.DebtNight==10&&FMath::IsNearlyEqual(B.DebtM,1500.)&&bEdges,
   TEXT("a retreat adds (one of each kind a night, at most 1 a night, the place kept), never in week 1 or after night 26"));
  // what a night says: a plan with an act out on the land (shown) and the beat at the station
  S47HiveCore::FAct Acts[2];Acts[0].Where=WLand;Acts[1].Where=WSaro;
  FMind M;S47HiveCore::Reset(M,4711);M.Plan.Night=12;M.Plan.Phase=1;M.Plan.Count=2;M.Plan.Act[0]=1;M.Plan.Act[1]=0;M.Plan.Role[0]=RBeat;M.Plan.Role[1]=RHint;M.Plan.bShown[1]=true;
  int32 Act=-1;
  const uint8 Home=RetreatOf(M,Acts,2,false,false,true,false,Act);const int32 HomeAct=Act;
  const uint8 Unwatched=RetreatOf(M,Acts,2,false,false,false,false,Act);
  const uint8 Quiet=RetreatOf(M,Acts,2,false,false,true,true,Act);
  FMind Out=M;Out.Now.AwaySeconds=3000.f;
  const uint8 WentOut=RetreatOf(Out,Acts,2,false,false,true,false,Act);
  FMind Let=Out;Let.Plan.EmitHeard[MaxPlan]=EHIgnored;
  const uint8 LetGo=RetreatOf(Let,Acts,2,true,false,true,false,Act);
  const uint8 Reached=RetreatOf(Let,Acts,2,true,true,true,false,Act);               // HOOK-WAITS: the hook came anyway
  FMind Caught=Let;Caught.Now.Caught=1;
  const uint8 WasCaught=RetreatOf(Caught,Acts,2,true,false,true,false,Act);
  FMind Both=M;Both.Plan.EmitHeard[MaxPlan]=EHIgnored;
  const uint8 OneKind=RetreatOf(Both,Acts,2,true,false,true,false,Act);             // let go and stayed home: one kind, the larger
  FMind Taken=M;Taken.Now.Taken=1;
  const uint8 WasTaken=RetreatOf(Taken,Acts,2,false,false,true,false,Act);
  FMind Early=M;Early.Plan.Night=6;
  const uint8 Week1=RetreatOf(Early,Acts,2,false,false,true,false,Act);
  FMind AtHome=M;AtHome.Plan.Act[1]=1;AtHome.Plan.Count=1;
  const uint8 NothingOut=RetreatOf(AtHome,Acts,2,false,false,true,false,Act);
  FMind NeverCame=M;NeverCame.Plan.bShown[1]=false;
  const uint8 Unshown=RetreatOf(NeverCame,Acts,2,false,false,true,false,Act);
  FMind Heard=NeverCame;Heard.Plan.EmitHeard[1]=EHCaught;
  const uint8 Announced=RetreatOf(Heard,Acts,2,false,false,true,false,Act);
  Check(Home==DebtHomeBit&&HomeAct==0&&Unwatched==0&&Quiet==0&&WentOut==0&&LetGo==DebtIgnoredBit&&Reached==0&&WasCaught==0&&OneKind==DebtIgnoredBit&&WasTaken==0&&Week1==0&&NothingOut==0
   &&Unshown==0&&Announced==DebtHomeBit,
   TEXT("stayed home when an act out on the land came or was announced (watched from its start), or a lure let go (not when its hook was reached or anything caught), one kind a night; not after a Continue, a quiet night, a taking, week 1, nothing out, an act that never came"));
 }
 // 2. decays: in full the next night, then halved a night, gone under .25; last night's spend cleared
 {
  FBook B;Reset(B);AddDebt(B,10,DebtIgnoredBit,-1,0.,0.);
  const bool bDue=Near(DebtDue(B,11),1.f)&&Near(DebtDue(B,12),.5f)&&Near(DebtDue(B,13),.25f)&&DebtDue(B,14)==0.f;
  DecayDebt(B,12);
  const bool bKept=Near(B.Debt,.5f)&&B.DebtNight==11&&Near(DebtDue(B,12),.5f);
  DecayDebt(B,15);
  FBook Sp;Reset(Sp);AddDebt(Sp,12,DebtIgnoredBit,-1,45.,900.);SpendDebt(Sp,13,1.f,false);
  const bool bTonight=Sp.DebtSpent==13&&Sp.Debt==0.f&&FMath::IsNearlyEqual(Sp.DebtSpentM,900.);
  DecayDebt(Sp,14);
  const bool bCleared=Sp.DebtSpent==0&&Sp.DebtAmt==0.f&&Sp.DebtSpentM==0.&&Sp.DebtSpends!=0;
  DecayDebt(Sp,22);
  S47J::FObj O=S47J::New();bool bAny=false;SaveDebt(Sp,O,bAny);
  Check(bDue&&bKept&&B.Debt==0.f&&bTonight&&bCleared&&Sp.DebtSpends==0&&!bAny,TEXT("the debt keeps the next night, halves each night it waits, gone under a quarter; a spend is cleared the next night and nothing is written once its week is over"));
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
  FBook H;Reset(H);AddDebt(H,16,DebtIgnoredBit,-1,0.,0.);AddDebt(H,17,DebtIgnoredBit,-1,0.,0.);
  const bool bSaroW3=DebtSpend(H,18,3,false,Amt,bSaro)&&bSaro&&Amt>=DebtSaroFrom;
  FBook W2;Reset(W2);AddDebt(W2,10,DebtIgnoredBit,-1,0.,0.);AddDebt(W2,11,DebtIgnoredBit,-1,0.,0.);
  const bool bNoSaroW2=DebtSpend(W2,12,2,false,Amt,bSaro)&&!bSaro;
  FBook Small;Reset(Small);AddDebt(Small,10,DebtHomeBit,-1,0.,0.);
  const bool bSmallWaits=DebtSpend(Small,11,2,false,Amt,bSaro)&&!DebtSpend(Small,12,2,false,Amt,bSaro); // .75 the next night, .375 after: too little
  // the night after a spend: debt may grow, it is not spent
  FBook Cd;Reset(Cd);AddDebt(Cd,12,DebtIgnoredBit,-1,0.,0.);SpendDebt(Cd,13,1.f,false);AddDebt(Cd,13,DebtIgnoredBit,-1,0.,0.);DecayDebt(Cd,14);
  const bool bCool=!DebtSpend(Cd,14,2,false,Amt,bSaro)&&Cd.Debt>0.f;
  Check(!bSame&&!bBarred&&!bWeek1&&bNextOk&&bLate&&bSaroW3&&bNoSaroW2&&bSmallWaits&&bCool,TEXT("spent a later night of weeks 2-4 to 27 (not the same night, the night after a spend, a barred night, after 27); the yard only from 2 in weeks 3-4"));
  // a player who stays home every night 8-27: a spend at most every other night and at most three a week
  {
   FBook Sh;Reset(Sh);int32 Spends=0,Last=-10;bool bGap=true,bWeek=true;int32 PerWeek[5]={};
   for(int32 Night=8;Night<=27;++Night)
   {
    DecayDebt(Sh,Night);
    if(DebtSpend(Sh,Night,DbWeekOf(Night),false,Amt,bSaro)){SpendDebt(Sh,Night,Amt,bSaro);++Spends;bGap&=Night-Last>=2;Last=Night;++PerWeek[DbWeekOf(Night)];}
    AddDebt(Sh,Night,DebtHomeBit,-1,0.,0.);
   }
   for(int32 W=0;W<5;++W)bWeek&=PerWeek[W]<=DebtWeekMax;
   Check(Spends>0&&bGap&&bWeek,FString::Printf(TEXT("a player home every night 8-27: %d spends, never two nights running, at most three a week"),Spends));
  }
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
  const int32 Was=DbForce;const bool bWasPend=bDbOnPend;const int32 WasWatched=DbWatched;
  SetDebtForTest(0);
  const FBook Before=Live();
  DebtNightBegins(20,false);DebtNoteOn(NAME_None);
  const FBook& After=Live();
  const bool bSame=After.Debt==Before.Debt&&After.DebtNight==Before.DebtNight&&After.DebtSpent==Before.DebtSpent&&After.DebtSpends==Before.DebtSpends&&bDbOnPend==bWasPend&&DbWatched==WasWatched;
  const bool bOff=!RetreatDebtOn();
  FBook Z;Reset(Z);S47J::FObj O=S47J::New();bool bAny=false;SaveDebt(Z,O,bAny);
  SetDebtForTest(Was);
  Check(bOff&&bSame&&!bAny&&O->Values.Num()==0,TEXT("s47.hive.RetreatDebt 0: nothing read or written (SaveBook writes no debt then), no debt nothing saved"));
 }
 // 6. an older save loads (no debt), and the debt is saved with the Hive's book
 {
  FBook Old;LoadBook(Old,S47J::Read(TEXT("{\"luredNight\":12,\"answerNight\":11}")));
  const bool bOld=Old.Debt==0.f&&Old.DebtAct==-1&&Old.DebtSpent==0&&!Old.bDebtSaro&&Old.DebtSpends==0&&Old.LuredNight==12;
  FBook R;Reset(R);R.Debt=2.25f;R.DebtNight=14;R.DebtKind=3;R.DebtDeg=123.;R.DebtM=2000.;R.DebtSpent=13;R.DebtAmt=1.f;R.bDebtSaro=true;R.DebtSpentDeg=45.;R.DebtSpentM=800.;R.DebtSpends=1u<<13;
  const TArray<FAct>& Cat=S47Hive::Catalog();
  R.DebtAct=int16(Cat.Num()>0?S47Hive::Find(FName(TEXT("cattle_ring"))):-1);
  S47J::FObj O=S47J::New();bool bAny=false;SaveDebt(R,O,bAny);
  FBook Back;LoadBook(Back,O);
  const bool bBack=bAny&&Near(Back.Debt,2.25f)&&Back.DebtNight==14&&Back.DebtKind==3&&FMath::IsNearlyEqual(Back.DebtDeg,123.)&&FMath::IsNearlyEqual(Back.DebtM,2000.)&&Back.DebtSpent==13&&Near(Back.DebtAmt,1.f)&&Back.bDebtSaro
   &&FMath::IsNearlyEqual(Back.DebtSpentM,800.)&&Back.DebtSpends==R.DebtSpends&&Back.DebtAct==R.DebtAct;
  FBook Fresh;LoadBook(Fresh,S47J::FObj());
  Check(bOld&&bBack&&Fresh.Debt==0.f&&Fresh.DebtAct==-1,TEXT("an older save loads with no debt; the debt, its aim, tonight's spend and the week's spends come back with the Hive's book"));
 }
 // 7. LURE-DEBT-20261204 (s47.hive.LureDebt): the missed kind, the pull, the words
 {
  const bool bMiss=MissedOf(true,0,3,true,0,2)==DebtMissedBit&&MissedOf(false,0,3,true,0,2)==0&&MissedOf(true,DebtHomeBit,3,true,0,2)==0&&MissedOf(true,0,-1,true,0,2)==0
   &&MissedOf(true,0,3,false,0,2)==0&&MissedOf(true,0,3,true,1,2)==0&&MissedOf(true,0,3,true,0,0)==0&&MissedOf(true,DebtLeftBit,3,true,0,2)==0;
  // two missed nights running reach a spend the night after; one alone does not
  const int32 WasLure=DbLureForce;SetLureDebtForTest(1); // (the missed kind counts only with its switch)
  FBook One;Reset(One);const float Add1=AddDebt(One,10,DebtMissedBit,-1,80.,2000.);
  float Amt=0;bool bSaro=false;
  const bool bOneWaits=Near(Add1,DebtMissed)&&!DebtSpend(One,11,2,false,Amt,bSaro);
  FBook Two=One;DecayDebt(Two,11);AddDebt(Two,11,DebtMissedBit,-1,80.,2000.);DecayDebt(Two,12);
  const bool bTwoSpends=DebtSpend(Two,12,2,false,Amt,bSaro)&&Amt>=DebtSpendFrom&&!bSaro;
  FBook OnTop;Reset(OnTop);AddDebt(OnTop,10,DebtLeftBit,-1,0.,0.);
  const bool bCapped=AddDebt(OnTop,10,DebtMissedBit,-1,0.,0.)==0.f&&Near(OnTop.Debt,1.f);
  // (the save itself pure: SaveDebt asks LureDebtOn, which needs the Hive and its author on; a self-test before a game may have them off)
  S47J::FObj O=S47J::New();bool bAny=false;SaveDebtWith(One,O,bAny,true);FBook Back;LoadBook(Back,O);
  S47J::FObj ONo=S47J::New();bool bAnyNo=false;SaveDebtWith(One,ONo,bAnyNo,false);FBook BackNo;LoadBook(BackNo,ONo);
  const bool bKept=bAny&&Back.DebtKind==DebtMissedBit&&Near(Back.Debt,DebtMissed)&&FString(DebtWhy(DebtMissedBit))==TEXT("all missed")&&Back.DebtWhyAll==DebtMissedBit
   &&BackNo.DebtWhyAll==0&&!ONo->HasField(TEXT("debtWhy"));
  // what made a spend is kept for its record: a let-go lure and a missed night, spent, say both; the next night it is gone
  FBook Why;Reset(Why);AddDebt(Why,10,DebtIgnoredBit,-1,0.,0.);AddDebt(Why,11,DebtMissedBit,-1,0.,0.);SpendDebt(Why,12,1.f,false);
  const bool bWhy=Why.DebtSpentWhy==(DebtIgnoredBit|DebtMissedBit)&&Why.DebtWhyAll==0;
  DecayDebt(Why,13);
  const bool bWhyGone=Why.DebtSpentWhy==0;
  SetLureDebtForTest(0);
  FBook Off;Reset(Off);
  const bool bOffNone=AddDebt(Off,10,DebtMissedBit,-1,0.,0.)==0.f&&Off.Debt==0.f;
  SetLureDebtForTest(WasLure);
  Check(bMiss,TEXT("missed: only a night watched, gone out, a land act, every gaze line away from SARO missed and no other kind"));
  Check(bOneWaits&&bTwoSpends,FString::Printf(TEXT("missed: half a debt (%.2f), one night alone not spent, two nights running reach a spend"),Add1));
  Check(bCapped,TEXT("missed: never on top of a field left the same night"));
  Check(bOffNone,TEXT("missed: nothing with s47.hive.LureDebt 0"));
  Check(bKept,TEXT("missed: saved and loaded with the kinds behind the debt (debtWhy only with the switch)"));
  Check(bWhy&&bWhyGone,TEXT("missed: what made a spend kept for its night, gone the next"));
  // the pull: nearer by the amount, never past its floor, the switch 0 as before
  const bool bOff=DebtPullM(false,3.f,4000.)==4000.&&DebtPullM(true,0.f,4000.)==4000.;
  const bool bOneAmt=FMath::IsNearlyEqual(DebtPullM(true,1.f,2000.),1500.)&&FMath::IsNearlyEqual(DebtPullM(true,3.f,4000.),4000.*DebtPullMinF);
  const bool bFloor=FMath::IsNearlyEqual(DebtPullM(true,3.f,1000.),DebtPullFloorM)&&FMath::IsNearlyEqual(DebtPullM(true,3.f,400.),400.);
  bool bMono=true;double Last=1e9;
  for(float D=.25f;D<=DebtCap+.01f;D+=.25f){const double V=DebtPullM(true,D,5000.);bMono&=V<=Last+1e-6&&V>=DebtPullFloorM&&V<5000.;Last=V;}
  Check(bOff&&bOneAmt&&bFloor&&bMono,TEXT("the debt's lure is nearer by the amount (1: three quarters of the way), never nearer than 600 m, unchanged with the switch 0"));
  // the words: no 47, none of the banned words, the distance now and before
  const FString L1=DebtOpsLine(false,47.,3200.,4000.,true),L2=DebtOpsLine(false,212.,1500.,2000.,DebtPulled(1500.,2000.)),L3=DebtOpsLine(true,0.,0.,0.,false);
  const FString L4=DebtOpsLine(false,212.,600.,650.,DebtPulled(600.,650.));
  bool bClean=L1.Contains(TEXT("BRG 048"))&&L2==TEXT("RX UNSCHED  BRG 212  RETURNED  1.5 KM, WAS 2.0")&&L3.Contains(TEXT("OVERHEAD"))&&L4==TEXT("RX UNSCHED  BRG 212  RETURNED  0.6 KM");
  const FString WLet=DebtRecordWords(false,DebtIgnoredBit|DebtHomeBit,true),WHome=DebtRecordWords(false,DebtHomeBit,false),WMiss=DebtRecordWords(false,DebtMissedBit,true),WLeft=DebtRecordWords(false,DebtLeftBit,true);
  const FString WYard=DebtRecordWords(true,DebtHomeBit,false),WYardLet=DebtRecordWords(true,DebtIgnoredBit,false);
  bClean&=WLet.Contains(TEXT("let go by"))&&WLet.Contains(TEXT("nearer"))&&WHome.Contains(TEXT("never went to"))&&!WHome.Contains(TEXT("nearer"))&&!WHome.Contains(TEXT("let"))
   &&WMiss.Contains(TEXT("never went to"))&&WLeft.Contains(TEXT("turned back"))&&!WYard.Contains(TEXT("let"))&&WYardLet.Contains(TEXT("let it go by"));
  for(const FString& W:{L1,L2,L3,L4,WLet,WHome,WMiss,WLeft,WYard,WYardLet})
  {
   for(const TCHAR* Bad:{TEXT("dale"),TEXT("grey"),TEXT("jeep"),TEXT("ford"),TEXT("colour"),TEXT("silhouette"),TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("cable"),TEXT("thermos")})bClean&=!W.Contains(Bad,ESearchCase::IgnoreCase);
  }
  // told only from the emission's own stamp (never stamped with the switch 0): unstamped nothing, stamped its line and words
  FS47HiveEmission E;E.bLure=true;E.Night=12;E.PlaceId=TEXT("debt");E.bBearing=true;E.BearingDeg=212.;E.DistanceM=1500.;
  FString Ops,Words;
  const bool bSilent=!DebtToldFor(E,&Ops,&Words)&&Ops.IsEmpty()&&Words.IsEmpty();
  E.DebtWhy=DebtHomeBit;E.bDebtPulled=true;E.DebtWasM=2000.;
  const bool bTold=DebtToldFor(E,&Ops,&Words)&&Ops==L2&&Words==DebtRecordWords(false,DebtHomeBit,true);
  Check(bClean&&bSilent&&bTold,TEXT("the OPS line and the record's words: RETURNED with the distance (WAS only when pulled 100 m or more, or overhead), worded by what made the debt, nearer only when pulled, never a word off the list; read from the emission's stamp alone"));
 }
 // 8. SPINE-DEBT-20261205 (s47.hive.SpineDebt): a spine miss is a place never gone to
 {
  const int32 WasLure=DbLureForce,WasSpine=DbSpineForce;
  SetLureDebtForTest(1);SetSpineDebtForTest(1);
  // the mine (N-25's example): 064, 2900 m from SARO (road-local, as DbBearing reads it)
  const double MineX=S47StrikeField::SaroX+FMath::Sin(FMath::DegreesToRadians(64.))*2900.,MineZ=S47StrikeField::SaroZ-FMath::Cos(FMath::DegreesToRadians(64.))*2900.;
  FBook B;Reset(B);
  const float Add10=AddSpineDebt(B,10,MineX,MineZ);
  const bool bAimed=Near(Add10,DebtSpine)&&Near(B.Debt,DebtSpine)&&B.DebtAct==-1&&FMath::Abs(B.DebtDeg-64.)<.01&&FMath::Abs(B.DebtM-2900.)<.5&&(B.DebtKind&DebtSpineBit)&&(B.DebtWhyAll&DebtSpineBit);
  FBook W1;Reset(W1);
  const bool bWeek1=AddSpineDebt(W1,3,MineX,MineZ)==0.f&&W1.Debt==0.f&&AddSpineDebt(W1,27,MineX,MineZ)==0.f;
  FBook Yard;Reset(Yard);
  const bool bNear=AddSpineDebt(Yard,10,S47StrikeField::SaroX+20.,S47StrikeField::SaroZ-150.)==0.f&&Yard.Debt==0.f;
  // with an ordinary retreat the same night: the night's cap is one
  FBook Both;Reset(Both);AddDebt(Both,10,DebtHomeBit,-1,0.,0.);const float BothAdd=AddSpineDebt(Both,10,MineX,MineZ);
  const bool bOne=Near(BothAdd,DebtNightMax-DebtHome)&&Near(Both.Debt,DebtNightMax)&&FMath::Abs(Both.DebtDeg-64.)<.01&&AddSpineDebt(Both,10,MineX,MineZ)==0.f;
  Check(bAimed,FString::Printf(TEXT("spine: a miss on night 10 adds %.2f aimed at the mine (%03.0f, %.0f m), the act none"),Add10,B.DebtDeg,B.DebtM));
  Check(bWeek1&&bNear,TEXT("spine: nothing in week 1 or after 26, nothing for a place within 300 m of SARO"));
  Check(bOne,TEXT("spine: with a stayed-home retreat the same night the night's cap is one, the aim the missed place"));
  // spent the next night on the mine's bearing, pulled in, RETURNED
  float Amt=0;bool bSaro=false;
  DecayDebt(B,11);
  const bool bSpend=DebtSpend(B,11,2,false,Amt,bSaro)&&!bSaro&&Near(Amt,DebtSpine);
  SpendDebt(B,11,Amt,false);
  const double Now=DebtPullM(true,Amt,B.DebtSpentM);
  FS47HiveEmission E;E.bLure=true;E.Night=11;E.PlaceId=TEXT("debt");E.bBearing=true;E.BearingDeg=B.DebtSpentDeg;E.DistanceM=Now;E.DebtWasM=B.DebtSpentM;E.bDebtPulled=DebtPulled(Now,B.DebtSpentM);E.DebtWhy=B.DebtSpentWhy;
  FString Ops,Words;
  const bool bTold=DebtToldFor(E,&Ops,&Words)&&Ops.StartsWith(TEXT("RX UNSCHED  BRG 064  RETURNED  "))&&Ops.Contains(TEXT("WAS 2.9"))&&Words.Contains(TEXT("never went to"))&&Words.Contains(TEXT("nearer"))
   &&Now<B.DebtSpentM&&Now>=DebtPullFloorM&&FString(DebtWhy(DebtSpineBit))==TEXT("a place never gone to");
  Check(bSpend&&bTold,FString::Printf(TEXT("spine: spent the next night on the missed place's bearing, nearer (%s)"),*Ops));
  // stacked: a let-go lure, a spine miss and a night home reach the yard's amount in week 3; with the spine in it, never the yard
  FBook H;Reset(H);AddDebt(H,16,DebtIgnoredBit,-1,0.,0.);AddSpineDebt(H,17,MineX,MineZ);AddDebt(H,17,DebtHomeBit,-1,0.,0.);
  const bool bStackOn=DebtSpend(H,18,3,false,Amt,bSaro)&&Amt>=DebtSaroFrom&&!bSaro;
  const double Pulled=DebtPullM(true,DebtCap,H.DebtM);
  FBook HL;Reset(HL);AddDebt(HL,16,DebtIgnoredBit,-1,0.,0.);AddDebt(HL,17,DebtIgnoredBit,-1,0.,0.);
  const bool bLureYard=DebtSpend(HL,18,3,false,Amt,bSaro)&&bSaro; // (lure debt alone: the yard as before)
  SetSpineDebtForTest(0);
  const bool bOffYard=DebtSpend(H,18,3,false,Amt,bSaro)&&bSaro; // (the switch 0: exactly the old rule)
  Check(bStackOn&&bLureYard&&bOffYard&&Pulled>=DebtPullFloorM,FString::Printf(TEXT("spine: stacked debts (%.2f) never bring the lure to SARO's yard while a spine miss is in them (pulled at most to %.0f m); lure debt alone as before"),Amt,Pulled));
  // the switches 0, and the kind kept over a save
  FBook Off;Reset(Off);
  const bool bOffNone=AddSpineDebt(Off,10,MineX,MineZ)==0.f;
  SetSpineDebtForTest(1);SetLureDebtForTest(0);
  const bool bLureOff=AddSpineDebt(Off,10,MineX,MineZ)==0.f&&Off.Debt==0.f;
  SetLureDebtForTest(1);
  FBook S;Reset(S);AddSpineDebt(S,12,MineX,MineZ);
  S47J::FObj O=S47J::New();bool bAny=false;SaveDebtWith(S,O,bAny,true);FBook Back;LoadBook(Back,O);
  const bool bKept=bAny&&(Back.DebtKind&DebtSpineBit)&&(Back.DebtWhyAll&DebtSpineBit)&&Near(Back.Debt,DebtSpine)&&FMath::Abs(Back.DebtDeg-64.)<.01;
  SetLureDebtForTest(WasLure);SetSpineDebtForTest(WasSpine);
  Check(bOffNone&&bLureOff&&bKept,TEXT("spine: nothing with s47.hive.SpineDebt 0 or s47.hive.LureDebt 0; the kind and its aim kept over a save"));
 }
 return bOk;
}
