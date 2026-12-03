// NIGHT-SHAPE-20261203: the night's fixed shape (see the header).
#include "S47NightShape.h"
#include "HAL/IConsoleManager.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47NightBudget.h"
#include "S47NightTally.h"
#include "S47Walker.h"
#include "S47World.h"

namespace S47NightShapeLocal
{
 TAutoConsoleVariable<int32> ShCvOn(TEXT("s47.night.Shape"),1,TEXT("NIGHT-SHAPE-20261203 (NattForNatt/PLAN.md item 10): 1 every night has one shape: Quiet until 20:00 (nothing loud), Signs (only 1-point things: far lights, devices, the radio, SARO's phone and walkie), Journey (drawn out by Dale's task or leaving SARO: signs only), Peak when the player reaches tonight's place (from 21:30; or an exempt act comes; or by the clock: 23:00 at SARO, 00:30 out) with everything the loud budget allows, Home (nothing loud unless the Peak's act was a chase), Afterglow at SARO or from 04:00 (traces and one small sign at SARO). Exempt acts are never refused and begin the Peak. Logged 'S47: night shape N: ...', F10 Tonight shows the phase, saved with the loud book. 0: as before."));
 int32 ShForce=-1;
 S47NightShape::FShape ShLive;
 S47NightShape::FIn ShIn;bool bShIn=false;
 TSet<FString> ShSaid;int32 ShSaidNight=0;
 int32 ShNightOf(double Clock){return S47NightTally::NightOfClock(Clock);}
 FString ShClock(double Clock)
 {
  if(!FMath::IsFinite(Clock)||Clock<0)return TEXT("--:--");
  const int32 M=int32(FMath::Fmod(Clock,86400.)/60.+1e-6); // (a clock built from hours, 22.1 h, is the minute it says)
  return FString::Printf(TEXT("%02d:%02d"),(M/60)%24,M%60);
 }
 void ShLog(int32 Night,const TArray<FString>& Changes){for(const FString& C:Changes)UE_LOG(LogTemp,Display,TEXT("S47: night shape %d: %s"),Night,*C);}
 const TCHAR* ShReason(S47NightShape::EPhase P)
 {
  using S47NightShape::EPhase;
  switch(P)
  {
  case EPhase::Quiet:return TEXT("the quiet start: nothing loud before the first hour of dark");
  case EPhase::Signs:case EPhase::Journey:return TEXT("only signs before the Peak");
  case EPhase::Home:return TEXT("nothing loud on the way home but the Peak's chase");
  case EPhase::Afterglow:return TEXT("the aftermath: traces and one small sign at SARO");
  default:return TEXT("");
  }
 }
 // (the self-test's dice: an integer hash, no engine random)
 float ShRoll(uint32 Seed,uint32 Night,uint32 Salt)
 {
  uint32 H=Seed*0x9E3779B1u^(Night+0x6A09E667u)*0x85EBCA77u^Salt*0xC2B2AE3Du;
  H^=H>>15;H*=0x2C1B3C6Du;H^=H>>12;H*=0x297A2D39u;H^=H>>15;
  return float(H&0xFFFFFFu)/float(0x1000000u);
 }
}

const TCHAR* S47NightShape::PhaseName(EPhase P)
{
 switch(P)
 {
 case EPhase::Quiet:return TEXT("Quiet");
 case EPhase::Signs:return TEXT("Signs");
 case EPhase::Journey:return TEXT("Journey");
 case EPhase::Peak:return TEXT("Peak");
 case EPhase::Home:return TEXT("Home");
 case EPhase::Afterglow:return TEXT("Afterglow");
 default:return TEXT("?");
 }
}

// ---------------------------------------------------------------- pure

double S47NightShape::HourOf(double Clock)
{
 if(!FMath::IsFinite(Clock))return 0;
 double H=FMath::Fmod(Clock,86400.)/3600.;
 if(H<0)H+=24.;
 return H<8?H+24:H;
}
bool S47NightShape::Sign(S47LoudSlots::ESys S,const FString& What)
{
 return S!=S47LoudSlots::ESys::Spine&&S!=S47LoudSlots::ESys::Cryptid&&S47NightBudget::CostOf(S,What).Points<=1;
}
bool S47NightShape::Chase(S47LoudSlots::ESys S,const FString& What)
{
 if(S==S47LoudSlots::ESys::Trope&&What==TEXT("pacer"))return true;
 return What.Contains(TEXT("chase"))||What.Contains(TEXT("pace"))||(What.Contains(TEXT("follow"))&&!What.Contains(TEXT("followup")));
}
bool S47NightShape::AfterSign(S47LoudSlots::ESys S,const FString& What){return S==S47LoudSlots::ESys::Dread&&Sign(S,What);}
bool S47NightShape::Permits(bool bOn,EPhase P,S47LoudSlots::ESys S,const FString& What,bool bExempt,bool bChase,bool bAfterUsed)
{
 if(!bOn||bExempt)return true;
 switch(P)
 {
 case EPhase::Quiet:return false;
 case EPhase::Signs:case EPhase::Journey:return Sign(S,What);
 case EPhase::Peak:return true;
 case EPhase::Home:return bChase&&Chase(S,What);
 case EPhase::Afterglow:return !bAfterUsed&&AfterSign(S,What);
 default:return true;
 }
}

bool S47NightShape::PeakRoom(const S47LoudSlots::FNight& B)
{
 const int32 Cap=B.bPoints?S47NightBudget::CountCap(B.Night,B.SlotsN):B.SlotsN;
 return B.Used+1<Cap;
}
void S47NightShape::FShape::Begin(int32 InNight,double Clock)
{
 *this=FShape();
 Night=InNight;Phase=EPhase::Quiet;Since=Clock;Why=TEXT("a new night");
}
void S47NightShape::FShape::Move(EPhase To,double Clock,const FString& InWhy,const FIn& In,TArray<FString>* OutChanges)
{
 if(To<=Phase)return;
 Phase=To;Since=Clock;Why=InWhy;
 if(To==EPhase::Peak){PeakArea=In.Area;PeakPos=In.Pos;bPeakAtSaro=In.bAtSaro;}
 if(OutChanges)OutChanges->Add(FString::Printf(TEXT("%s at %s (%s)"),PhaseName(To),*S47NightShapeLocal::ShClock(Clock),*InWhy));
}
void S47NightShape::FShape::Arrived(double Clock,const FString& Where,const FString& InArea,const FVector2D& InPos)
{
 bArrived=true;ArrivedClock=Clock;ArrivedWhere=Where;ArriveArea=InArea;ArrivePos=InPos;
}
bool S47NightShape::FShape::Step(const FIn& In,TArray<FString>* OutChanges)
{
 if(!FMath::IsFinite(In.Clock))return false;
 bool bChanged=false;
 const int32 N=S47NightShapeLocal::ShNightOf(In.Clock);
 if(N!=Night)
 {
  Begin(N,In.Clock);bChanged=true;
  if(OutChanges)OutChanges->Add(FString::Printf(TEXT("%s at %s (%s)"),PhaseName(Phase),*S47NightShapeLocal::ShClock(In.Clock),*Why));
 }
 const double H=HourOf(In.Clock);
 const EPhase AtSaroEnd=In.bAtSaro?EPhase::Afterglow:EPhase::Home;
 for(int32 Guard=0;Guard<8;++Guard)
 {
  const EPhase Was=Phase;
  switch(Phase)
  {
  case EPhase::Quiet:
   if(H>=SignsFrom)Move(EPhase::Signs,In.Clock,TEXT("dark: the first hour is over"),In,OutChanges);
   break;
  case EPhase::Signs:case EPhase::Journey:
  {
   // the Peak: the player at tonight's place (not before 21:30), the night's own act, or the clock
   if(bArrived&&H>=PeakEarliest)
   {
    const bool bStill=In.Area==ArriveArea&&FVector2D::Distance(In.Pos,ArrivePos)<=LeaveM;
    if(bStill){Move(EPhase::Peak,In.Clock,FString::Printf(TEXT("the player reached %s"),*ArrivedWhere),In,OutChanges);break;}
    bArrived=false; // (left the place before the Peak could begin: it waits for the next arrival)
   }
   if(In.bExemptOn){Move(EPhase::Peak,In.Clock,TEXT("the night's own act is on"),In,OutChanges);break;}
   if(H>=(In.bAtSaro?PeakByHome:PeakByOut)){Move(EPhase::Peak,In.Clock,In.bAtSaro?TEXT("the clock, 23:00: the night comes to SARO"):TEXT("the clock, 00:30: the night comes to the player where they are"),In,OutChanges);break;}
   if(Phase==EPhase::Signs)
   {
    if(bDrawn)Move(EPhase::Journey,In.Clock,FString::Printf(TEXT("drawn out: %s"),*DrawnWhy),In,OutChanges);
    else if(In.bPlayer&&!In.bAtSaro)Move(EPhase::Journey,In.Clock,TEXT("the player left SARO"),In,OutChanges);
   }
   break;
  }
  case EPhase::Peak:
  {
   const bool bQuietNow=!In.bLoudOn;
   const bool bLeft=In.bPlayer&&!bPeakAtSaro&&(In.Area!=PeakArea||FVector2D::Distance(In.Pos,PeakPos)>LeaveM);
   if(H>=PeakHardUntil)Move(AtSaroEnd,In.Clock,TEXT("the clock, 03:30"),In,OutChanges);
   else if(H>=PeakUntil&&bQuietNow)Move(AtSaroEnd,In.Clock,TEXT("the clock, 03:00, nothing in progress"),In,OutChanges);
   else if(bPeakSpent&&bQuietNow&&bLeft&&In.Clock-Since>=PeakMinS)Move(AtSaroEnd,In.Clock,TEXT("the player left the place after its act"),In,OutChanges);
   else if(bPeakSpent&&bQuietNow&&!In.bPlanAhead&&LastLoud>=0&&In.Clock-LastLoud>=PeakLingerS)Move(AtSaroEnd,In.Clock,TEXT("an hour since the last loud act, nothing planned"),In,OutChanges);
   break;
  }
  case EPhase::Home:
   if(In.bAtSaro)Move(EPhase::Afterglow,In.Clock,TEXT("back at SARO"),In,OutChanges);
   else if(H>=HomeUntil)Move(EPhase::Afterglow,In.Clock,TEXT("the clock, 04:00"),In,OutChanges);
   break;
  default:break;
  }
  if(Phase==Was)break;
  bChanged=true;
 }
 return bChanged;
}
bool S47NightShape::FShape::NoteTook(S47LoudSlots::ESys S,const FString& What,bool bExempt,const FIn& In,TArray<FString>* OutChanges)
{
 bool bChanged=false;
 if((Phase==EPhase::Signs||Phase==EPhase::Journey)&&bExempt&&HourOf(In.Clock)>=SignsFrom)
 {
  Move(EPhase::Peak,In.Clock,FString::Printf(TEXT("the night's own act came: %s %s"),S47LoudSlots::SysName(S),*What),In,OutChanges);
  bChanged=true;
 }
 if(Phase==EPhase::Peak)
 {
  bPeakSpent=true;LastLoud=In.Clock;
  if(Chase(S,What))bChase=true;
 }
 else if(Phase==EPhase::Afterglow&&!bExempt&&AfterSign(S,What))bAfterUsed=true;
 return bChanged;
}
S47J::FObj S47NightShape::FShape::Save() const
{
 if(Night<=0)return nullptr;
 S47J::FObj O=S47J::New();
 S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("phase"),int32(Phase));S47J::Set(O,TEXT("since"),Since);S47J::Set(O,TEXT("why"),Why);
 S47J::Set(O,TEXT("drawn"),bDrawn);S47J::Set(O,TEXT("drawnWhy"),DrawnWhy);
 S47J::Set(O,TEXT("arrived"),bArrived);S47J::Set(O,TEXT("arrivedClock"),ArrivedClock);S47J::Set(O,TEXT("arrivedWhere"),ArrivedWhere);S47J::Set(O,TEXT("arriveArea"),ArriveArea);
 S47J::Set(O,TEXT("arriveX"),double(ArrivePos.X));S47J::Set(O,TEXT("arriveZ"),double(ArrivePos.Y));
 S47J::Set(O,TEXT("peakArea"),PeakArea);S47J::Set(O,TEXT("peakX"),double(PeakPos.X));S47J::Set(O,TEXT("peakZ"),double(PeakPos.Y));S47J::Set(O,TEXT("peakAtSaro"),bPeakAtSaro);
 S47J::Set(O,TEXT("peakSpent"),bPeakSpent);S47J::Set(O,TEXT("chase"),bChase);S47J::Set(O,TEXT("afterUsed"),bAfterUsed);S47J::Set(O,TEXT("lastLoud"),LastLoud);
 return O;
}
void S47NightShape::FShape::Load(const S47J::FObj& O)
{
 *this=FShape();
 if(!O.IsValid())return;
 const int32 N=S47J::Int(O,TEXT("night"),0);
 if(N<=0||N>10000)return;
 Night=N;Phase=EPhase(FMath::Clamp(S47J::Int(O,TEXT("phase"),0),0,int32(EPhase::Count)-1));Since=S47J::Num(O,TEXT("since"),-1);Why=S47J::Str(O,TEXT("why"));
 bDrawn=S47J::Bool(O,TEXT("drawn"));DrawnWhy=S47J::Str(O,TEXT("drawnWhy"));
 bArrived=S47J::Bool(O,TEXT("arrived"));ArrivedClock=S47J::Num(O,TEXT("arrivedClock"),-1);ArrivedWhere=S47J::Str(O,TEXT("arrivedWhere"));ArriveArea=S47J::Str(O,TEXT("arriveArea"));
 ArrivePos=FVector2D(S47J::Num(O,TEXT("arriveX")),S47J::Num(O,TEXT("arriveZ")));
 PeakArea=S47J::Str(O,TEXT("peakArea"));PeakPos=FVector2D(S47J::Num(O,TEXT("peakX")),S47J::Num(O,TEXT("peakZ")));bPeakAtSaro=S47J::Bool(O,TEXT("peakAtSaro"));
 bPeakSpent=S47J::Bool(O,TEXT("peakSpent"));bChase=S47J::Bool(O,TEXT("chase"));bAfterUsed=S47J::Bool(O,TEXT("afterUsed"));LastLoud=S47J::Num(O,TEXT("lastLoud"),-1);
}

// ---------------------------------------------------------------- the game

bool S47NightShape::On()
{
 using namespace S47NightShapeLocal;
 return (ShForce>=0?ShForce!=0:ShCvOn.GetValueOnGameThread()!=0)&&S47LoudSlots::On();
}
void S47NightShape::SetForTest(int32 InOn){S47NightShapeLocal::ShForce=InOn<0?-1:(InOn!=0?1:0);}
void S47NightShape::Frame(US47Main* M)
{
 using namespace S47NightShapeLocal;
 if(!On()||!M||!M->IsFreeform()||!M->Freeform.IsValid())return;
 FIn In;
 In.Clock=M->Freeform->Clock();
 if(!FMath::IsFinite(In.Clock))return;
 In.bPlayer=M->Player!=nullptr;
 if(In.bPlayer)In.Pos=FVector2D(M->Player->Pos.X,M->Player->Pos.Z);
 In.Area=M->World?M->World->Area:FString(TEXT("saro"));
 In.bAtSaro=In.Area==TEXT("saro");
 const int32 Night=ShNightOf(In.Clock);
 if(S47NightTally::Active()>0)
 {
  In.bLoudOn=true;
  for(const S47NightTally::FEvent& E:S47NightTally::Events())if(E.Night==Night&&E.End<0&&E.bExempt)In.bExemptOn=true;
 }
 const double H=HourOf(In.Clock);
 const S47LoudSlots::FNight& L=S47LoudSlots::Tonight();
 if(L.Night==Night)for(int32 I=0;I<S47LoudSlots::SysN;++I)if(L.bExpect[I]&&L.Planned[I]+S47LoudSlots::HoldWindow>=H&&L.Planned[I]<PeakUntil)In.bPlanAhead=true;
 ShIn=In;bShIn=true;
 TArray<FString> Changes;
 if(ShLive.Step(In,&Changes))ShLog(ShLive.Night,Changes);
}
void S47NightShape::Arrived(int32 Night,double Clock,const FString& Where)
{
 using namespace S47NightShapeLocal;
 if(!On()||!bShIn||ShLive.Night!=Night||HourOf(Clock)<SignsFrom||ShLive.Phase>=EPhase::Peak)return;
 const bool bNew=!ShLive.bArrived||ShLive.ArrivedWhere!=Where;
 ShLive.Arrived(Clock,Where,ShIn.Area,ShIn.Pos);
 if(bNew)UE_LOG(LogTemp,Display,TEXT("S47: night shape %d: the player reached %s at %s%s"),Night,*Where,*ShClock(Clock),HourOf(Clock)<PeakEarliest?TEXT(" (the Peak waits for 21:30 while they stay)"):TEXT(""));
}
void S47NightShape::Drawn(double Clock,const FString& Why)
{
 using namespace S47NightShapeLocal;
 if(!On()||ShLive.Night!=ShNightOf(Clock)||ShLive.bDrawn||ShLive.Phase>=EPhase::Peak||HourOf(Clock)<SignsFrom-2.)return; // (a day's task is not tonight's)
 ShLive.Drawn(Why);
 UE_LOG(LogTemp,Display,TEXT("S47: night shape %d: drawn out at %s (%s)"),ShLive.Night,*ShClock(Clock),*Why);
}
bool S47NightShape::Holds(S47LoudSlots::ESys S,int32 Night,double NightHour,bool bExempt,const FString& What)
{
 using namespace S47NightShapeLocal;
 if(!On()||bExempt||NightHour<0||Night<=0||ShLive.Night!=Night)return false;
 if(!ShLive.Allows(S,What,false))return true;
 if(ShLive.Phase!=EPhase::Signs&&ShLive.Phase!=EPhase::Journey)return false;
 const S47LoudSlots::FNight& B=S47LoudSlots::Tonight();
 return B.Night==Night&&!B.Had(S,What)&&!PeakRoom(B); // (a sign before the Peak leaves the Peak its act)
}
bool S47NightShape::Refuses(S47LoudSlots::ESys S,int32 Night,double NightHour,bool bExempt,const FString& What)
{
 using namespace S47NightShapeLocal;
 if(!Holds(S,Night,NightHour,bExempt,What))return false;
 if(ShSaidNight!=Night){ShSaid.Reset();ShSaidNight=Night;}
 const FString K=FString::Printf(TEXT("%d:%s:%s"),int32(ShLive.Phase),S47LoudSlots::SysName(S),*What);
 if(!ShSaid.Contains(K))
 {
  ShSaid.Add(K);
  const bool bRoom=ShLive.Allows(S,What,false); // (a sign refused only to keep the Peak's room)
  UE_LOG(LogTemp,Display,TEXT("S47: night shape %d: %s %s refused in %s (%s)"),Night,S47LoudSlots::SysName(S),*What,PhaseName(ShLive.Phase),bRoom?TEXT("a sign before the Peak would leave the Peak no act"):ShReason(ShLive.Phase));
 }
 return true;
}
void S47NightShape::NoteTook(S47LoudSlots::ESys S,int32 Night,const FString& What,bool bExempt)
{
 using namespace S47NightShapeLocal;
 if(!On()||!bShIn||ShLive.Night!=Night)return;
 TArray<FString> Changes;
 if(ShLive.NoteTook(S,What,bExempt,ShIn,&Changes))ShLog(Night,Changes);
}
S47NightShape::EPhase S47NightShape::Now(){return S47NightShapeLocal::ShLive.Phase;}
FString S47NightShape::Line()
{
 using namespace S47NightShapeLocal;
 if(!On())return TEXT("night shape off (s47.night.Shape 0): as before");
 if(ShLive.Night<=0)return TEXT("night shape: no night begun yet");
 FString Out=FString::Printf(TEXT("night shape: %s since %s (%s)"),PhaseName(ShLive.Phase),*ShClock(ShLive.Since),*ShLive.Why);
 if(ShLive.Phase<EPhase::Peak&&ShLive.bArrived)Out+=FString::Printf(TEXT("; reached %s"),*ShLive.ArrivedWhere);
 if(ShLive.Phase>=EPhase::Peak)Out+=ShLive.bPeakSpent?TEXT("; the Peak's act came"):TEXT("; the Peak's act not yet");
 if(ShLive.bChase)Out+=TEXT("; a chase (it may follow home)");
 if(ShLive.Phase==EPhase::Afterglow)Out+=ShLive.bAfterUsed?TEXT("; the small sign at SARO came"):TEXT("; one small sign at SARO left");
 return Out;
}
S47J::FObj S47NightShape::Save()
{
 if(!On())return nullptr;
 return S47NightShapeLocal::ShLive.Save();
}
void S47NightShape::Load(const S47J::FObj& O)
{
 using namespace S47NightShapeLocal;
 ShLive=FShape();ShSaid.Reset();ShSaidNight=0;
 if(!On()||!O.IsValid())return;
 ShLive.Load(O);
 if(ShLive.Night>0)UE_LOG(LogTemp,Display,TEXT("S47: night shape %d: %s since %s resumed from the save"),ShLive.Night,PhaseName(ShLive.Phase),*ShClock(ShLive.Since));
}
void S47NightShape::Reset()
{
 using namespace S47NightShapeLocal;
 ShLive=FShape();ShSaid.Reset();ShSaidNight=0;bShIn=false;ShIn=FIn();
}

// ---------------------------------------------------------------- the self-test (pure, bounded; the live state restored)

bool S47NightShape::SelfTest(TArray<FString>& Lines)
{
 using namespace S47NightShapeLocal;
 using S47LoudSlots::ESys;
 bool bOk=true;
 const auto Check=[&](bool b,const FString& What){Lines.Add(FString::Printf(TEXT("%s night shape: %s"),b?TEXT("ok"):TEXT("FAIL"),*What));bOk&=b;};
 const auto Clk=[](int32 N,double Hour){return double(N-1)*86400.+Hour*3600.;};
 const auto At=[&Clk](int32 N,double Hour,bool bSaro,const TCHAR* Area,double X)
 {
  FIn In;In.Clock=Clk(N,Hour);In.bPlayer=true;In.bAtSaro=bSaro;In.Area=bSaro?TEXT("saro"):Area;In.Pos=FVector2D(X,0);return In;
 };
 // 1. a scripted night: Dale's task, out to the place, the Peak there, home, the aftermath
 {
  FShape S;TArray<FString> Ch;
  S.Step(At(12,18.,true,TEXT(""),0),&Ch);
  const bool bQuiet=S.Night==12&&S.Phase==EPhase::Quiet;
  S.Step(At(12,20.,true,TEXT(""),0),&Ch);const bool bSigns=S.Phase==EPhase::Signs;
  S.Drawn(TEXT("Dale's task"));S.Step(At(12,20.5,true,TEXT(""),0),&Ch);const bool bJourney=S.Phase==EPhase::Journey;
  S.Step(At(12,21.,false,TEXT("land"),500),&Ch);
  S.Arrived(Clk(12,21.15),TEXT("mesa"),TEXT("land"),FVector2D(0,0));
  S.Step(At(12,21.2,false,TEXT("land"),0),&Ch);const bool bWaits=S.Phase==EPhase::Journey; // (not before 21:30)
  S.Step(At(12,21.5,false,TEXT("land"),20),&Ch);const bool bPeak=S.Phase==EPhase::Peak&&S.Why.Contains(TEXT("mesa"));
  const bool bLoudPeak=S.Allows(ESys::Trope,TEXT("dogs"),false);
  S.NoteTook(ESys::Trope,TEXT("dogs"),false,At(12,22.,false,TEXT("land"),20));
  S.Step(At(12,22.05,false,TEXT("land"),100),&Ch);const bool bStay=S.Phase==EPhase::Peak; // (still at the place)
  S.Step(At(12,22.1,false,TEXT("road"),0),&Ch);const bool bHome=S.Phase==EPhase::Home;
  const bool bHomeQuiet=!S.Allows(ESys::Trope,TEXT("dogs"),false)&&!S.Allows(ESys::Light,TEXT("farm_lights"),false)&&S.Allows(ESys::Trope,TEXT("dogs"),true);
  S.Step(At(12,22.7,true,TEXT(""),0),&Ch);const bool bAfter=S.Phase==EPhase::Afterglow;
  const bool bAfterRule=S.Allows(ESys::Dread,TEXT("WrongCall"),false)&&!S.Allows(ESys::Light,TEXT("farm_lights"),false)&&!S.Allows(ESys::Trope,TEXT("pacer"),false);
  S.NoteTook(ESys::Dread,TEXT("WrongCall"),false,At(12,23.,true,TEXT(""),0));
  const bool bOnce=!S.Allows(ESys::Dread,TEXT("WrongCall"),false)&&S.Allows(ESys::Dread,TEXT("NightOperator"),true);
  const bool bLog=Ch.Num()==6&&Ch[0].StartsWith(TEXT("Quiet at 18:00"))&&Ch[1].StartsWith(TEXT("Signs at 20:00"))&&Ch[2].StartsWith(TEXT("Journey at 20:30 (drawn out: Dale's task)"))
   &&Ch[3].StartsWith(TEXT("Peak at 21:30 (the player reached mesa)"))&&Ch[4].StartsWith(TEXT("Home at 22:06"))&&Ch[5].StartsWith(TEXT("Afterglow at 22:42 (back at SARO)"));
  Check(bQuiet&&bSigns&&bJourney&&bWaits&&bPeak&&bStay&&bHome&&bAfter,TEXT("Quiet, Signs at 20:00, Journey when Dale's task draws the player out, Peak when the player reaches the place (an arrival at 21:09 waits for 21:30), Home when they leave after its act, Afterglow back at SARO"));
  Check(bLog,FString::Printf(TEXT("each change is one line 'phase at hh:mm (why)' (%s)"),*FString::Join(Ch,TEXT(" / "))));
  Check(bLoudPeak&&bHomeQuiet&&bAfterRule&&bOnce,TEXT("a loud act is let through in the Peak; on the way home nothing but exempt; the Afterglow lets one small sign at SARO and nothing loud"));
 }
 // 2. a night spent at SARO: the clock brings the Peak; the plan's hold keeps it; an hour after its act the Afterglow
 {
  FShape S;
  S.Step(At(9,20.,true,TEXT(""),0));
  const bool bSigns=S.Phase==EPhase::Signs&&!S.Allows(ESys::Trope,TEXT("pacer"),false)&&S.Allows(ESys::Light,TEXT("farm_lights"),false)&&!S.Allows(ESys::Glimpse,TEXT("screen_tall"),false);
  S.Step(At(9,22.9,true,TEXT(""),0));const bool bStill=S.Phase==EPhase::Signs;
  S.Step(At(9,23.,true,TEXT(""),0));const bool bPeak=S.Phase==EPhase::Peak&&S.Why.Contains(TEXT("23:00"))&&S.bPeakAtSaro;
  S.NoteTook(ESys::Glimpse,TEXT("screen_tall"),false,At(9,23.2,true,TEXT(""),0));
  FIn Plan=At(9,24.3,true,TEXT(""),0);Plan.bPlanAhead=true;
  S.Step(Plan);const bool bHeld=S.Phase==EPhase::Peak;
  S.Step(At(9,24.3,true,TEXT(""),0));const bool bAfter=S.Phase==EPhase::Afterglow;
  Check(bSigns&&bStill&&bPeak&&bHeld&&bAfter,TEXT("at SARO all night: signs only until the clock's 23:00 Peak there, kept while the plan holds an act, then an hour after its last loud act straight to the Afterglow"));
 }
 // 3. exempt acts define the Peak; an arrival left before 21:30 does not; out all night the clock's 00:30; the 03:00 and 04:00 ends
 {
  FShape A;A.Step(At(14,20.,true,TEXT(""),0));
  FIn Own=At(14,20.5,true,TEXT(""),0);Own.bExemptOn=Own.bLoudOn=true;
  A.Step(Own);const bool bOwn=A.Phase==EPhase::Peak;
  FShape B;B.Step(At(14,20.,true,TEXT(""),0));
  B.NoteTook(ESys::Dread,TEXT("NightOperator"),true,At(14,20.75,true,TEXT(""),0));const bool bMust=B.Phase==EPhase::Peak&&B.bPeakSpent;
  FShape Q;Q.Step(At(14,19.,true,TEXT(""),0));Q.NoteTook(ESys::Cryptid,TEXT("M"),true,At(14,19.,true,TEXT(""),0));const bool bNotQuiet=Q.Phase==EPhase::Quiet; // (a plan's claim by day)
  FShape C;C.Step(At(15,20.,true,TEXT(""),0));C.Step(At(15,21.,false,TEXT("land"),0));
  C.Arrived(Clk(15,21.1),TEXT("crosstalk"),TEXT("land"),FVector2D(0,0));
  C.Step(At(15,21.5,false,TEXT("road"),0));const bool bGone=C.Phase==EPhase::Journey&&!C.bArrived;
  C.Step(At(15,24.4,false,TEXT("road"),0));const bool bWait=C.Phase==EPhase::Journey;
  C.Step(At(15,24.5,false,TEXT("road"),0));const bool bOut=C.Phase==EPhase::Peak&&!C.bPeakAtSaro;
  C.Step(At(15,25.,false,TEXT("land"),5000));const bool bUnspent=C.Phase==EPhase::Peak; // (left, its act never came: the Peak goes with them)
  FIn Busy=At(15,27.,false,TEXT("land"),0);Busy.bLoudOn=true;
  C.Step(Busy);const bool bBusy=C.Phase==EPhase::Peak;
  C.Step(At(15,27.,false,TEXT("land"),0));const bool b3=C.Phase==EPhase::Home;
  C.Step(At(15,28.,false,TEXT("land"),0));const bool b4=C.Phase==EPhase::Afterglow;
  C.Step(At(16,9.,true,TEXT(""),0));const bool bNext=C.Night==16&&C.Phase==EPhase::Quiet&&!C.bPeakSpent&&!C.bAfterUsed;
  Check(bOwn&&bMust&&bNotQuiet,TEXT("an exempt act on or come from 20:00 begins the Peak (and spends it); a plan's claim by day does not"));
  Check(bGone&&bWait&&bOut&&bUnspent&&bBusy&&b3&&b4&&bNext,TEXT("an arrival left before 21:30 waits for the next; out at 00:30 the Peak comes where the player is; an unspent Peak goes with them; 03:00 ends it when nothing is in progress, 04:00 the way home; the next night begins Quiet"));
 }
 // 4. the chase may follow home; exempt acts pass in every phase; the switch 0 lets everything through
 {
  FShape S;S.Step(At(20,20.,true,TEXT(""),0));S.Step(At(20,23.,true,TEXT(""),0));
  S.NoteTook(ESys::Trope,TEXT("pacer"),false,At(20,23.1,true,TEXT(""),0));
  S.Step(At(20,23.5,false,TEXT("road"),0));S.Step(At(20,24.2,false,TEXT("road"),0));
  const bool bChase=S.Phase==EPhase::Home&&S.bChase&&S.Allows(ESys::Trope,TEXT("pacer"),false)&&!S.Allows(ESys::Trope,TEXT("dogs"),false);
  bool bExempt=true,bOff=true;
  const ESys Every[]={ESys::Dread,ESys::Trope,ESys::Light,ESys::Craft,ESys::Flood,ESys::Cryptid,ESys::Hook,ESys::Glimpse,ESys::Spine};
  for(int32 P=0;P<int32(EPhase::Count);++P)for(const ESys Sy:Every)
  {
   bExempt&=Permits(true,EPhase(P),Sy,TEXT("x"),true,false,false)&&Permits(true,EPhase(P),Sy,TEXT("x"),true,false,true);
   bOff&=Permits(false,EPhase(P),Sy,TEXT("pacer"),false,false,true);
  }
  const bool bSaved=[&]{FShape L;L.Load(S.Save());return L.Night==20&&L.Phase==EPhase::Home&&L.bChase&&L.bPeakSpent&&FMath::IsNearlyEqual(L.Since,S.Since,.01)&&L.PeakArea==S.PeakArea&&FMath::IsNearlyEqual(L.LastLoud,S.LastLoud,.01);}();
  FShape Empty;Empty.Load(nullptr);
  Check(bChase,TEXT("the Peak's chase (the pacer) may go on along the way home; nothing else loud may"));
  Check(bExempt&&bOff,TEXT("exempt acts pass in every phase; with the switch 0 every ask passes in every phase"));
  Check(bSaved&&Empty.Night==0&&Empty.Phase==EPhase::Quiet,TEXT("the phase and the Peak's place survive a save and load (a Continue keeps the shape); an older save loads none"));
 }
 // 5. a month at a fixed seed through the loud book: the switch 0 gives exactly the old grants; on, nothing loud outside the Peak
 {
  constexpr uint32 Seed=1234u;
  FString OldLog,OffLog;bool bOutside=true,bExemptAll=true,bRoomKept=true;int32 PeakLoud=0,Signs=0;
  for(int32 N=1;N<=30;++N)
   for(int32 Pass=0;Pass<3;++Pass) // 0: no shape at all, 1: the shape with its switch 0, 2: on
   {
    S47LoudSlots::FNight B;B.Begin(N,S47LoudSlots::Slots(N),nullptr,false);
    FShape S;
    struct FAsk{ESys Sy;const TCHAR* What;double From;bool bEx;};
    TArray<FAsk> Asks;
    if(ShRoll(Seed,N,1)<.6f)Asks.Add({ESys::Trope,TEXT("pacer"),20.5+4.*ShRoll(Seed,N,2),false});
    if(ShRoll(Seed,N,3)<.5f)Asks.Add({ESys::Light,TEXT("farm_lights"),20.+3.*ShRoll(Seed,N,4),false});
    if(ShRoll(Seed,N,5)<.4f)Asks.Add({ESys::Glimpse,TEXT("screen_tall"),20.+6.*ShRoll(Seed,N,6),false});
    if(ShRoll(Seed,N,7)<.5f)Asks.Add({ESys::Dread,TEXT("WrongCall"),21.+6.*ShRoll(Seed,N,8),false});
    if(ShRoll(Seed,N,9)<.3f)Asks.Add({ESys::Dread,TEXT("must"),22.+2.*ShRoll(Seed,N,10),true});
    if(N>=8&&ShRoll(Seed,N,11)<.4f)Asks.Add({ESys::Craft,TEXT("pass"),22.+4.*ShRoll(Seed,N,12),false});
    const bool bOut=ShRoll(Seed,N,13)<.5f; // the player goes out at 21:00 and reaches the place at 22:00
    FString& Log=Pass==0?OldLog:OffLog;
    for(double Hour=18.;Hour<=31.;Hour+=.25)
    {
     const bool bAway=bOut&&Hour>=21.&&Hour<23.5;
     FIn In=At(N,Hour,!bAway,TEXT("land"),0);
     if(bOut&&FMath::IsNearlyEqual(Hour,22.))S.Arrived(In.Clock,TEXT("place"),TEXT("land"),FVector2D(0,0));
     S.Step(In);
     for(const FAsk& A:Asks)
     {
      if(Hour<A.From||B.Had(A.Sy,A.What))continue;
      bool bShape=Pass==0||Permits(Pass==2,S.Phase,A.Sy,A.What,A.bEx,S.bChase,S.bAfterUsed);
      if(Pass==2&&!A.bEx&&(S.Phase==EPhase::Signs||S.Phase==EPhase::Journey))bShape&=PeakRoom(B);
      if(!bShape||!B.Claim(A.Sy,A.What,Hour,A.bEx))continue;
      S.NoteTook(A.Sy,A.What,A.bEx,In);
      if(Pass<2)Log+=FString::Printf(TEXT("%d:%s:%s@%.2f;"),N,S47LoudSlots::SysName(A.Sy),A.What,Hour);
      if(Pass==2&&!A.bEx)
      {
       if(S.Phase==EPhase::Peak){if(!Sign(A.Sy,A.What))++PeakLoud;}
       else if(S.Phase<EPhase::Peak&&Sign(A.Sy,A.What)){++Signs;bRoomKept&=B.Used<(B.bPoints?S47NightBudget::CountCap(N,B.SlotsN):B.SlotsN);}
       else if(!(S.Phase==EPhase::Afterglow&&AfterSign(A.Sy,A.What)))bOutside=false;
      }
     }
    }
    if(Pass==2)for(const FAsk& A:Asks)if(A.bEx&&!B.Had(A.Sy,A.What))bExemptAll=false;
   }
  Check(OldLog==OffLog&&!OldLog.IsEmpty(),TEXT("s47.night.Shape 0: a month at a fixed seed grants exactly what the loud book granted before"));
  Check(bOutside&&bExemptAll&&PeakLoud>0&&Signs>0&&bRoomKept,FString::Printf(TEXT("on: no loud act outside the Peak (%d in Peaks, %d signs before them, each leaving the Peak its room), every exempt act granted"),PeakLoud,Signs));
 }
 // 6. the live wrapper: the switch 0 refuses nothing and keeps nothing (the live state restored)
 {
  const FShape Was=ShLive;const FIn WasIn=ShIn;const bool bWasIn=bShIn;
  SetForTest(0);
  ShLive=FShape();ShLive.Begin(5,Clk(5,20.));ShLive.Phase=EPhase::Signs;
  const bool bOff=!Refuses(ESys::Trope,5,22.,false,TEXT("pacer"))&&!Holds(ESys::Craft,5,22.,false,TEXT("pass"))&&!Save().IsValid();
  SetForTest(-1);
  ShLive=Was;ShIn=WasIn;bShIn=bWasIn;
  Check(bOff,TEXT("s47.night.Shape 0: the live gate refuses nothing and saves nothing"));
 }
 return bOk;
}
