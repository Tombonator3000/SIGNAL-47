// NIGHT-SHAPE-20261203: the night's fixed shape (see the header).
#include "S47NightShape.h"
#include "HAL/IConsoleManager.h"
#include "S47FarmAnchors.h"
#include "S47GateLight.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47NightBudget.h"
#include "S47NightTally.h"
#include "S47OpenLand.h"
#include "S47PeakComes.h"
#include "S47RoadAnchors.h"
#include "S47SaroAnchors.h"
#include "S47AnchorActs.h"
#include "S47TownAnchors.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"

namespace S47NightShapeLocal
{
 TAutoConsoleVariable<int32> ShCvOn(TEXT("s47.night.Shape"),1,TEXT("NIGHT-SHAPE-20261203 (NattForNatt/PLAN.md item 10): 1 every night has one shape: Quiet until dusk 19:00 (nothing loud); Signs from dark (with one act a night, weeks 1-2, that act may come from dark at SARO or out and is the Peak; with more, only 1-point signs while the Peak keeps its room); Journey when drawn out (Dale's task, leaving SARO's ground); Peak when the player reaches tonight's place (CROSSTALK, Dale's task, an anchor's Seat, the field site; from 20:00), when an exempt act comes, or by the clock (22:00 out, 23:00 at SARO), with everything the loud budget allows; Home (nothing loud unless the Peak's act was a chase); Afterglow back at SARO or from 04:00 (traces and one small sign at SARO). Exempt acts are never refused and begin the Peak. Logged 'S47: night shape N: ...', F10 Tonight shows the phase, saved with the loud book. 0: as before."));
 int32 ShForce=-1;
 S47NightShape::FShape ShLive;
 S47NightShape::FIn ShIn;bool bShIn=false;
 bool bShRebuild=false; // loaded without a shape: rebuilt from the book at the first step
 struct FPending{S47LoudSlots::ESys S;FString What;int32 Night;bool bExempt;};
 TArray<FPending> ShPending; // acts that came before the first step after a load (applied then)
 TSet<FString> ShSaid;int32 ShSaidNight=0;
 int32 ShScan=0;
 int32 ShNightOf(double Clock){return S47NightTally::NightOfClock(Clock);}
 FString ShClock(double Clock)
 {
  if(!FMath::IsFinite(Clock)||Clock<0)return TEXT("--:--");
  const int32 Mn=int32(FMath::Fmod(Clock,86400.)/60.+1e-6); // (a clock built from hours, 22.1 h, is the minute it says)
  return FString::Printf(TEXT("%02d:%02d"),(Mn/60)%24,Mn%60);
 }
 void ShLog(int32 Night,const TArray<FString>& Changes){for(const FString& C:Changes)UE_LOG(LogTemp,Display,TEXT("S47: night shape %d: %s"),Night,*C);}
 const TCHAR* ShReason(S47NightShape::EPhase P)
 {
  using S47NightShape::EPhase;
  switch(P)
  {
  case EPhase::Quiet:return TEXT("the quiet start: nothing loud before dusk");
  case EPhase::Signs:case EPhase::Journey:return TEXT("waiting for the night's peak: only signs before it");
  case EPhase::Home:return TEXT("nothing loud on the way home but the Peak's chase");
  case EPhase::Afterglow:return TEXT("the aftermath: traces and one small sign at SARO");
  default:return TEXT("");
  }
 }
 // The book's part of the input: tonight's count cap and acts, and whether the plan still holds an act
 void ShBook(S47NightShape::FIn& In,int32 Night)
 {
  const S47LoudSlots::FNight& L=S47LoudSlots::Tonight();
  In.Cap=In.Used=0;In.bPlanAhead=false;In.bOwnCounted=false;
  if(L.Night!=Night)return;
  In.Cap=S47NightShape::CapOf(L);In.Used=L.Used;In.bOwnCounted=L.Granted.Contains(TEXT("own"));
  const double H=S47NightShape::HourOf(In.Clock);
  for(int32 I=0;I<S47LoudSlots::SysN;++I)if(L.bExpect[I]&&L.Planned[I]+S47LoudSlots::HoldWindow>=H&&L.Planned[I]<S47NightShape::PeakUntil)In.bPlanAhead=true;
 }
 bool ShPlanNear(int32 Night,double H)
 {
  const S47LoudSlots::FNight& L=S47LoudSlots::Tonight();
  if(L.Night!=Night)return false;
  for(int32 I=0;I<S47LoudSlots::SysN;++I)if(L.bExpect[I]&&FMath::Abs(L.Planned[I]-H)<=S47LoudSlots::HoldWindow)return true;
  return false;
 }
 // (review 6) a save without a shape: what the book granted tonight before it (not the night's own counted at its start, not a plan's
 // cryptid letter) is the Peak's, once the clock has the Peak
 void ShRebuildFrom(const S47NightShape::FIn& In,TArray<FString>& Changes)
 {
  using S47NightShape::EPhase;
  const S47LoudSlots::FNight& L=S47LoudSlots::Tonight();
  if(L.Night!=ShLive.Night)return;
  bool bCame=false,bExCame=false;
  for(const FString& K:L.Granted)
  {
   if(K==TEXT("own")||K==S47LoudSlots::FNight::OwnSpineKey||L.PendingSight.Contains(K))continue;
   if(K.StartsWith(TEXT("cryptid:"))&&K.Len()<=9)continue; // (an early night's letter: the plan's claim)
   bCame=true;
   if(L.ExemptKeys.Contains(K))bExCame=true;
  }
  if(!bCame)return;
  if((ShLive.Phase==EPhase::Signs||ShLive.Phase==EPhase::Journey)&&(bExCame||(In.Cap>0&&In.Cap<=1)))
   ShLive.NoteTook(S47LoudSlots::ESys::Spine,TEXT("before the save"),true,In,&Changes);
  if(ShLive.Phase>=EPhase::Peak&&!ShLive.bPeakSpent){ShLive.bPeakSpent=true;ShLive.LastLoud=In.Clock;}
  Changes.Add(FString::Printf(TEXT("rebuilt from an older save: %s, %s"),S47NightShape::PhaseName(ShLive.Phase),ShLive.bPeakSpent?TEXT("its act already came"):TEXT("no act yet")));
 }
 // One step of the live shape with the world's part of In filled (Frame, and the self-test's live path)
 void ShFeed(S47NightShape::FIn In)
 {
  const int32 Night=ShNightOf(In.Clock);
  ShBook(In,Night);
  ShIn=In;bShIn=true;
  TArray<FString> Changes;
  ShLive.Step(In,&Changes);
  if(bShRebuild&&ShLive.Night==Night){bShRebuild=false;ShRebuildFrom(In,Changes);}
  for(const FPending& P:ShPending)if(P.Night==ShLive.Night)ShLive.NoteTook(P.S,P.What,P.bExempt,In,&Changes);
  ShPending.Reset();
  ShLog(ShLive.Night,Changes);
 }
 // (review 2) the anchors: the player on a farm, road or SARO anchor's Seat, free tonight and open at this hour
 void ShAnchors(US47Main* M,const S47NightShape::FIn& In,const FVector2D& Scene)
 {
  using S47NightShape::EPhase;
  if(!M||!M->Freeform.IsValid()||!M->Player)return;
  if(ShLive.Phase!=EPhase::Signs&&ShLive.Phase!=EPhase::Journey)return;
  const int32 Night=ShLive.Night,Seed=M->Freeform->Seed();
  const double H=S47NightShape::HourOf(In.Clock);
  double Rx=0,Rz=0;
  const bool bRoad=S47OpenLand::RoadOf(In.Area,Scene.X,Scene.Y,Rx,Rz);
  if(bRoad&&!In.bAtSaro&&S47FarmAnchors::On()&&!S47FarmAnchors::PlayerIndoors(M))
   for(int32 A=0;A<int32(S47FarmAnchors::EAnchor::Num);++A)
   {
    const S47FarmAnchors::EAnchor K=S47FarmAnchors::EAnchor(A);
    if(S47FarmAnchors::Free(K,Seed,Night)&&S47FarmAnchors::OnSeat(S47FarmAnchors::Get(K),Rx,Rz)){S47NightShape::Arrived(Night,In.Clock,S47FarmAnchors::IdOf(K));return;}
   }
  if(bRoad&&!In.bAtSaro&&S47RoadAnchors::On())
   for(const S47RoadAnchors::FDef& D:S47RoadAnchors::All())
   {
    if(!D.bWired||D.Type==S47RoadAnchors::EType::Mirror)continue;
    if(S47RoadAnchors::OpenOn(D,Night,H)&&S47RoadAnchors::Free(D.Kind,Seed,Night)&&S47RoadAnchors::OnSeat(S47RoadAnchors::Get(D.Kind),Rx,Rz)){S47NightShape::Arrived(Night,In.Clock,D.Id);return;}
   }
  // ANCHOR-TOWN-20261204: Caliche's anchors (and room 6's, from the highway), each on one of its own nights and in its hours, free tonight,
  // the player on its Seat (indoors or out as the Seat is): that is tonight's place reached
  if(bRoad&&S47TownAnchors::On())
   for(const S47TownAnchors::FDef& D:S47TownAnchors::All())
   {
    if(!S47TownAnchors::InArea(D.Kind,In.Area)||!S47TownAnchors::Free(D.Kind,Seed,Night))continue;
    if(!S47TownAnchors::MayArrive(M,D.Kind,Night,H,Rx,Rz))continue; // (review: only where it could show: the church free, the book willing)
    S47NightShape::Arrived(Night,In.Clock,D.Id);return;
   }
  // ANCHOR-ACTS-20261204: the station's and the road's anchors' own acts, each on its own nights and hours, the player on its Seat as it
  // wants (hidden for a hide, in the truck or on foot on the highway), free tonight and the book willing: tonight's place reached
  for(const S47AnchorActs::FDef& D:S47AnchorActs::All())
   if(S47AnchorActs::MayArrive(M,D.Act,Night,H)){S47NightShape::Arrived(Night,In.Clock,D.Id);return;}
  // SARO's own anchors only with an act the Hive planned near this hour (else every evening at the desk would be the Peak)
  if(In.Area==TEXT("saro")&&S47SaroAnchors::On()&&ShPlanNear(Night,H))
   for(const S47SaroAnchors::FDef& D:S47SaroAnchors::All())
   {
    if(!D.bWired)continue;
    if(S47SaroAnchors::OpenOn(D,Night,H)&&S47SaroAnchors::Free(D.Kind,Seed,Night)&&S47SaroAnchors::OnSeat(S47SaroAnchors::Get(D.Kind),Scene.X,Scene.Y)){S47NightShape::Arrived(Night,In.Clock,D.Id);return;}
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
int32 S47NightShape::CapOf(const S47LoudSlots::FNight& B){return B.bPoints?S47NightBudget::CountCap(B.Night,B.SlotsN):B.SlotsN;}
bool S47NightShape::RoomFor(int32 Cap,int32 Used,bool bOwnCounted){return Cap<=0||(bOwnCounted?Used<Cap:Used+1<Cap);}
bool S47NightShape::PeakRoom(const S47LoudSlots::FNight& B){return RoomFor(CapOf(B),B.Used,B.Granted.Contains(TEXT("own")));}
bool S47NightShape::Permits(bool bOn,EPhase P,S47LoudSlots::ESys S,const FString& What,bool bExempt,const FCtx& C)
{
 if(!bOn||bExempt)return true;
 switch(P)
 {
 case EPhase::Quiet:return false;
 case EPhase::Signs:case EPhase::Journey:return C.bSingle||(Sign(S,What)&&C.bRoom); // (one act a night: that act is the Peak)
 case EPhase::Peak:return true;
 // GATE-LIGHT-20261205 (S47GateLight): the light that follows the truck home is the way home's own act (it comes only on the drive home),
 // so Home lets it through whatever the Peak was; it never makes the night a chase (NoteTook)
 case EPhase::Home:return (C.bChase&&Chase(S,What))||(S==S47LoudSlots::ESys::Glimpse&&S47GateLight::IsKey(What));
 case EPhase::Afterglow:return !C.bAfterUsed&&C.bAtSaro&&AfterSign(S,What);
 default:return true;
 }
}

S47NightShape::FCtx S47NightShape::FShape::Ctx(const FIn& In) const
{
 FCtx C;C.bChase=bChase;C.bAfterUsed=bAfterUsed;C.bAtSaro=In.bAtSaro;
 C.bSingle=In.Cap>0&&In.Cap<=1;C.bRoom=RoomFor(In.Cap,In.Used,In.bOwnCounted);
 return C;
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
 if(To==EPhase::Peak){PlaceArea=In.Area;PlacePos=In.Pos;bPeakAtSaro=In.bAtSaro;}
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
 const EPhase EndTo=In.bAtSaro?EPhase::Afterglow:EPhase::Home;
 for(int32 Guard=0;Guard<8;++Guard)
 {
  const EPhase Was=Phase;
  switch(Phase)
  {
  case EPhase::Quiet:
   if(H>=SignsFrom)Move(EPhase::Signs,In.Clock,TEXT("dusk: dark from 19:00"),In,OutChanges);
   break;
  case EPhase::Signs:case EPhase::Journey:
  {
   // the Peak: the player at tonight's place (from 20:00), the night's own act, or the clock
   if(bArrived&&H>=PeakEarliest)
   {
    if(In.Area==ArriveArea&&FVector2D::Distance(In.Pos,ArrivePos)<=LeaveM)
    {
     Move(EPhase::Peak,In.Clock,FString::Printf(TEXT("the player reached %s"),*ArrivedWhere),In,OutChanges);
     PlaceArea=ArriveArea;PlacePos=ArrivePos; // (review 4: the place, not where the player or the truck stood)
     break;
    }
    bArrived=false; // (left the place before the Peak could begin: it waits for the next arrival)
   }
   if(In.bExemptOn){Move(EPhase::Peak,In.Clock,TEXT("the night's own act is on"),In,OutChanges);break;}
   if(H>=(In.bAtSaro?PeakByHome:PeakByOut)){Move(EPhase::Peak,In.Clock,In.bAtSaro?TEXT("the clock, 23:00: the night comes to SARO"):TEXT("the clock, 22:00: the night comes to the player out there"),In,OutChanges);break;}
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
   const bool bLeft=In.bPlayer&&!bPeakAtSaro&&(In.Area!=PlaceArea||FVector2D::Distance(In.Pos,PlacePos)>LeaveM);
   const bool bNoneLeft=In.Cap<=0||In.Used>=In.Cap; // (review 4: no act left in the night's count)
   if(H>=PeakHardUntil)Move(EndTo,In.Clock,TEXT("the clock, 03:30"),In,OutChanges);
   else if(H>=PeakUntil&&bQuietNow)Move(EndTo,In.Clock,TEXT("the clock, 03:00, nothing in progress"),In,OutChanges);
   else if(bPeakSpent&&bQuietNow&&!In.bPlanAhead&&bNoneLeft&&bLeft&&In.Clock-Since>=PeakMinS)Move(EndTo,In.Clock,TEXT("the player left the place after its act"),In,OutChanges);
   else if(bPeakSpent&&bQuietNow&&!In.bPlanAhead&&LastLoud>=0&&In.Clock-LastLoud>=PeakLingerS)Move(EndTo,In.Clock,TEXT("an hour since the last loud act, nothing planned"),In,OutChanges);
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
 const bool bSingle=In.Cap>0&&In.Cap<=1;
 if((Phase==EPhase::Signs||Phase==EPhase::Journey)&&(bExempt||bSingle)&&HourOf(In.Clock)>=SignsFrom)
 {
  Move(EPhase::Peak,In.Clock,FString::Printf(TEXT("the night's %s act came: %s %s"),bExempt?TEXT("own"):TEXT("one"),S47LoudSlots::SysName(S),*What),In,OutChanges);
  bChanged=true;
 }
 if(Phase==EPhase::Peak)
 {
  bPeakSpent=true;LastLoud=In.Clock;
  if(Chase(S,What)&&!(S==S47LoudSlots::ESys::Glimpse&&S47GateLight::IsKey(What)))bChase=true;
 }
 else if(Phase==EPhase::Afterglow&&!bExempt&&In.bAtSaro&&AfterSign(S,What))bAfterUsed=true;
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
 S47J::Set(O,TEXT("placeArea"),PlaceArea);S47J::Set(O,TEXT("placeX"),double(PlacePos.X));S47J::Set(O,TEXT("placeZ"),double(PlacePos.Y));S47J::Set(O,TEXT("peakAtSaro"),bPeakAtSaro);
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
 PlaceArea=S47J::Str(O,TEXT("placeArea"));PlacePos=FVector2D(S47J::Num(O,TEXT("placeX")),S47J::Num(O,TEXT("placeZ")));bPeakAtSaro=S47J::Bool(O,TEXT("peakAtSaro"));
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
 In.Area=M->Web?M->Web->Area():FString();
 if(In.Area.IsEmpty()&&M->World)In.Area=M->World->Area;
 FVector2D Scene=FVector2D::ZeroVector;
 if(In.bPlayer)Scene=FVector2D(M->Player->Pos.X,M->Player->Pos.Z);
 // SARO's ground: its area and near the station (the farm's yard is in SARO's area too: FS47FarmSite::OutOnFoot); (review 2) no area known
 // (the web loading): the last frame's answer, else SARO
 if(In.Area.IsEmpty()){In.Area=bShIn?ShIn.Area:FString(TEXT("saro"));In.bAtSaro=bShIn?ShIn.bAtSaro:true;}
 else In.bAtSaro=In.Area==TEXT("saro")&&(!In.bPlayer||Scene.Size()<SaroM);
 // the place's frame: road-local where the area has one (as CROSSTALK's circles and Dale's tasks), else the scene's
 double Rx=0,Rz=0;
 In.Pos=In.bPlayer&&S47OpenLand::RoadOf(In.Area,Scene.X,Scene.Y,Rx,Rz)?FVector2D(Rx,Rz):Scene;
 const int32 Night=ShNightOf(In.Clock);
 In.bLoudOn=S47NightTally::Active()>0;
 for(const S47NightTally::FEvent& E:S47NightTally::Events())if(E.Night==Night&&E.End<0){In.bLoudOn=true;if(E.bExempt)In.bExemptOn=true;} // (review 6: never lost)
 ShFeed(In);
 if(++ShScan>=20){ShScan=0;ShAnchors(M,ShIn,Scene);}
 S47PeakComes::Frame(M); // PEAK-COMES-20261204: the Peak's act brought to the player when none came (s47.night.PeakComes)
}
void S47NightShape::Arrived(int32 Night,double Clock,const FString& Where,const FVector2D* PlacePos)
{
 using namespace S47NightShapeLocal;
 if(!On()||!bShIn||ShLive.Night!=Night||HourOf(Clock)<SignsFrom||ShLive.Phase>=EPhase::Peak)return;
 const bool bNew=!ShLive.bArrived||ShLive.ArrivedWhere!=Where;
 ShLive.Arrived(Clock,Where,ShIn.Area,PlacePos?*PlacePos:ShIn.Pos);
 if(bNew)UE_LOG(LogTemp,Display,TEXT("S47: night shape %d: the player reached %s at %s%s"),Night,*Where,*ShClock(Clock),HourOf(Clock)<PeakEarliest?TEXT(" (the Peak waits for 20:00 while they stay)"):TEXT(""));
}
void S47NightShape::Drawn(double Clock,const FString& Why)
{
 using namespace S47NightShapeLocal;
 if(!On()||ShLive.Night!=ShNightOf(Clock)||ShLive.bDrawn||ShLive.Phase>=EPhase::Peak||HourOf(Clock)<DrawnFrom)return; // (a day's task is not tonight's)
 ShLive.Drawn(Why);
 UE_LOG(LogTemp,Display,TEXT("S47: night shape %d: drawn out at %s (%s)"),ShLive.Night,*ShClock(Clock),*Why);
}
namespace S47NightShapeLocal
{
 // The shape refuses this live ask now (Out: the input it was judged with)
 bool ShSays(S47LoudSlots::ESys S,int32 Night,double NightHour,bool bExempt,const FString& What,S47NightShape::FIn& Out)
 {
  if(!S47NightShape::On()||bExempt||NightHour<0||Night<=0||ShLive.Night!=Night||!bShIn)return false;
  Out=ShIn;ShBook(Out,Night);
  return !ShLive.Allows(S,What,false,Out);
 }
}
bool S47NightShape::Holds(S47LoudSlots::ESys S,int32 Night,double NightHour,bool bExempt,const FString& What)
{
 using namespace S47NightShapeLocal;
 FIn In;
 if(!ShSays(S,Night,NightHour,bExempt,What,In))return false;
 // (review 5) only when the shape is the reason: the book itself would grant it now
 const S47LoudSlots::FNight& L=S47LoudSlots::Tonight();
 return L.Night==Night&&L.May(S,What,NightHour,false);
}
bool S47NightShape::Refuses(S47LoudSlots::ESys S,int32 Night,double NightHour,bool bExempt,const FString& What)
{
 using namespace S47NightShapeLocal;
 FIn In;
 if(!ShSays(S,Night,NightHour,bExempt,What,In))return false;
 if(ShSaidNight!=Night){ShSaid.Reset();ShSaidNight=Night;}
 const FString K=FString::Printf(TEXT("%d:%s:%s"),int32(ShLive.Phase),S47LoudSlots::SysName(S),*What);
 if(!ShSaid.Contains(K))
 {
  ShSaid.Add(K);
  const bool bRoom=(ShLive.Phase==EPhase::Signs||ShLive.Phase==EPhase::Journey)&&Sign(S,What); // (a sign refused only to keep the Peak's act)
  UE_LOG(LogTemp,Display,TEXT("S47: night shape %d: %s %s refused in %s (%s)"),Night,S47LoudSlots::SysName(S),*What,PhaseName(ShLive.Phase),bRoom?TEXT("waiting for the night's peak: a sign now would leave the Peak no act"):ShReason(ShLive.Phase));
 }
 return true;
}
void S47NightShape::NoteTook(S47LoudSlots::ESys S,int32 Night,const FString& What,bool bExempt)
{
 using namespace S47NightShapeLocal;
 if(!On())return;
 if(!bShIn){ShPending.Add({S,What,Night,bExempt});return;} // (review 6: after a load, before the first step: kept for it)
 if(ShLive.Night!=Night)return;
 FIn In=ShIn;ShBook(In,Night);
 TArray<FString> Changes;
 if(ShLive.NoteTook(S,What,bExempt,In,&Changes))ShLog(Night,Changes);
}
S47NightShape::EPhase S47NightShape::Now(){return S47NightShapeLocal::ShLive.Phase;}
const S47NightShape::FShape& S47NightShape::Live(){return S47NightShapeLocal::ShLive;}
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
 ShLive=FShape();ShSaid.Reset();ShSaidNight=0;bShIn=false;ShIn=FIn();ShPending.Reset();bShRebuild=false;
 S47PeakComes::Reset(); // PEAK-COMES-20261204 (not saved: the shape and the book say whether its act came)
 if(!On())return;
 if(!O.IsValid()){bShRebuild=true;return;}
 ShLive.Load(O);
 if(ShLive.Night>0)UE_LOG(LogTemp,Display,TEXT("S47: night shape %d: %s since %s resumed from the save"),ShLive.Night,PhaseName(ShLive.Phase),*ShClock(ShLive.Since));
}
void S47NightShape::Reset()
{
 using namespace S47NightShapeLocal;
 ShLive=FShape();ShSaid.Reset();ShSaidNight=0;bShIn=false;ShIn=FIn();ShPending.Reset();bShRebuild=false;
 S47PeakComes::Reset(); // PEAK-COMES-20261204
}

// ---------------------------------------------------------------- the self-test (bounded; the live state restored)

bool S47NightShape::SelfTest(TArray<FString>& Lines)
{
 using namespace S47NightShapeLocal;
 using S47LoudSlots::ESys;
 using S47LoudSlots::FNight;
 bool bOk=true;
 const auto Check=[&](bool b,const FString& What){Lines.Add(FString::Printf(TEXT("%s night shape: %s"),b?TEXT("ok"):TEXT("FAIL"),*What));bOk&=b;};
 const auto Clk=[](int32 N,double Hour){return double(N-1)*86400.+Hour*3600.;};
 const auto At=[&Clk](int32 N,double Hour,bool bSaro,const TCHAR* Area,double X,int32 Cap=3,int32 Used=0)
 {
  FIn In;In.Clock=Clk(N,Hour);In.bPlayer=true;In.bAtSaro=bSaro;In.Area=bSaro?TEXT("saro"):Area;In.Pos=FVector2D(X,0);In.Cap=Cap;In.Used=Used;return In;
 };
 // 1. a scripted night (three acts): Quiet to dusk, Dale's task, out to the place, the Peak there, home, the aftermath at SARO
 {
  FShape S;TArray<FString> Ch;
  S.Step(At(12,18.,true,TEXT(""),0),&Ch);
  S.Step(At(12,18.9,true,TEXT(""),0),&Ch);const bool bQuiet=S.Night==12&&S.Phase==EPhase::Quiet&&!S.Allows(ESys::Light,TEXT("farm_lights"),false,At(12,18.9,true,TEXT(""),0));
  S.Step(At(12,19.,true,TEXT(""),0),&Ch);const bool bSigns=S.Phase==EPhase::Signs;
  S.Drawn(TEXT("Dale's task"));S.Step(At(12,19.5,true,TEXT(""),0),&Ch);const bool bJourney=S.Phase==EPhase::Journey;
  S.Step(At(12,19.6,false,TEXT("land"),500),&Ch);
  S.Arrived(Clk(12,19.75),TEXT("mesa"),TEXT("land"),FVector2D(0,0));
  S.Step(At(12,19.8,false,TEXT("land"),0),&Ch);const bool bWaits=S.Phase==EPhase::Journey; // (not before 20:00)
  S.Step(At(12,20.,false,TEXT("land"),20),&Ch);const bool bPeak=S.Phase==EPhase::Peak&&S.Why.Contains(TEXT("mesa"))&&S.PlacePos.IsNearlyZero();
  const bool bLoudPeak=S.Allows(ESys::Trope,TEXT("dogs"),false,At(12,20.,false,TEXT("land"),20));
  S.NoteTook(ESys::Trope,TEXT("dogs"),false,At(12,20.5,false,TEXT("land"),20,3,1));
  S.Step(At(12,20.55,false,TEXT("road"),0,3,1),&Ch);const bool bRoomStays=S.Phase==EPhase::Peak; // (left, but an act is left in the count)
  FIn Plan=At(12,20.6,false,TEXT("road"),0,3,3);Plan.bPlanAhead=true;
  S.Step(Plan,&Ch);const bool bPlanStays=S.Phase==EPhase::Peak; // (left, but the plan holds an act)
  S.Step(At(12,20.65,false,TEXT("road"),0,3,3),&Ch);const bool bHome=S.Phase==EPhase::Home;
  const FIn HomeIn=At(12,20.7,false,TEXT("road"),0,3,3);
  const bool bHomeQuiet=!S.Allows(ESys::Trope,TEXT("dogs"),false,HomeIn)&&!S.Allows(ESys::Light,TEXT("farm_lights"),false,HomeIn)&&S.Allows(ESys::Trope,TEXT("dogs"),true,HomeIn);
  S.Step(At(12,21.,true,TEXT(""),0,3,3),&Ch);const bool bAfter=S.Phase==EPhase::Afterglow;
  const FIn Saro=At(12,21.5,true,TEXT(""),0,3,3),Out=At(12,21.5,false,TEXT("land"),0,3,3);
  const bool bAfterRule=S.Allows(ESys::Dread,TEXT("WrongCall"),false,Saro)&&!S.Allows(ESys::Dread,TEXT("WrongCall"),false,Out)&&!S.Allows(ESys::Light,TEXT("farm_lights"),false,Saro)&&!S.Allows(ESys::Trope,TEXT("pacer"),false,Saro);
  S.NoteTook(ESys::Dread,TEXT("WrongCall"),false,Saro);
  const bool bOnce=!S.Allows(ESys::Dread,TEXT("Tape"),false,Saro)&&S.Allows(ESys::Dread,TEXT("NightOperator"),true,Saro);
  const bool bLog=Ch.Num()==6&&Ch[0].StartsWith(TEXT("Quiet at 18:00"))&&Ch[1].StartsWith(TEXT("Signs at 19:00"))&&Ch[2].StartsWith(TEXT("Journey at 19:30 (drawn out: Dale's task)"))
   &&Ch[3].StartsWith(TEXT("Peak at 20:00 (the player reached mesa)"))&&Ch[4].StartsWith(TEXT("Home at 20:39"))&&Ch[5].StartsWith(TEXT("Afterglow at 21:00 (back at SARO)"));
  Check(bQuiet&&bSigns&&bJourney&&bWaits&&bPeak&&bHome&&bAfter,TEXT("Quiet until dusk (18:54 still quiet), Signs at 19:00, Journey when Dale's task draws the player out, Peak when the player reaches the place (an arrival at 19:45 waits for 20:00), Home when they leave it, Afterglow back at SARO"));
  Check(bRoomStays&&bPlanStays,TEXT("leaving the place ends the Peak only with no act left in the night's count and nothing the plan still holds"));
  Check(bLog,FString::Printf(TEXT("each change is one line 'phase at hh:mm (why)' (%s)"),*FString::Join(Ch,TEXT(" / "))));
  Check(bLoudPeak&&bHomeQuiet&&bAfterRule&&bOnce,TEXT("a loud act is let through in the Peak; on the way home nothing but exempt; the Afterglow lets one small sign, at SARO only, and nothing loud"));
 }
 // 2. one act a night (weeks 1-2): the first act comes from dark, out or at SARO, and is the Peak; the second is the book's to refuse
 {
  bool bWeek1=true;
  for(int32 Saro=0;Saro<2;++Saro)
  {
   FShape S;FNight B;B.Begin(3,1,nullptr,false);
   S.Step(At(3,18.5,true,TEXT(""),0,1,0));
   const bool bQuietFirst=!S.Allows(ESys::Trope,TEXT("pacer"),false,At(3,18.5,true,TEXT(""),0,1,0));
   const FIn In=At(3,19.5,Saro!=0,TEXT("land"),0,1,0);
   S.Step(In);
   const bool bFirst=S.Allows(ESys::Trope,TEXT("pacer"),false,In)&&B.Claim(ESys::Trope,TEXT("pacer"),19.5,false);
   S.NoteTook(ESys::Trope,TEXT("pacer"),false,At(3,19.5,Saro!=0,TEXT("land"),0,1,1));
   const bool bPeak=S.Phase==EPhase::Peak&&S.Why.StartsWith(TEXT("the night's one act came"))&&S.bPeakSpent;
   const bool bSecond=!B.Claim(ESys::Light,TEXT("farm_lights"),19.75,false);
   bWeek1&=bQuietFirst&&bFirst&&bPeak&&bSecond;
  }
  Check(bWeek1,TEXT("one act a night: refused before dusk, the first act passes at 19:30 (out and at SARO) and is the Peak, a second is refused"));
  // (review 2) a week-1 night whose own act is counted at its start (a week case: one slot, used) and one whose spine row took its own
  // (one slot more): before the Peak the shape lets a sign through exactly when the book itself would admit it
  bool bOwnNight=true;
  for(int32 Spine=0;Spine<2;++Spine)
  {
   FNight B;B.Begin(5,1,nullptr,Spine==0);
   if(Spine!=0)B.TookOwn(ESys::Spine,TEXT("lead"));
   FShape S;S.Step(At(5,19.,true,TEXT(""),0));
   FIn In=At(5,20.,true,TEXT(""),0,CapOf(B),B.Used);In.bOwnCounted=B.Granted.Contains(TEXT("own"));
   S.Step(In);
   const bool bBook=B.May(ESys::Light,TEXT("farm_lights"),20.,false);
   bOwnNight&=S.Phase==EPhase::Signs&&S.Allows(ESys::Light,TEXT("farm_lights"),false,In)==true&&(S.Allows(ESys::Light,TEXT("farm_lights"),false,In)&&bBook)==bBook&&(Spine==0||bBook)
    &&PeakRoom(B)==(Spine!=0)&&S.Allows(ESys::Dread,TEXT("NightOperator"),true,In);
  }
  Check(bOwnNight,TEXT("a week-1 night with its own act counted: a sign before the Peak comes whenever the book would admit it (the own act is the Peak's, reserved); exempt always"));
 }
 // 3. at SARO all night, three acts: signs while they leave the Peak its act; the clock's 23:00 Peak; the plan's hold; the Afterglow
 {
  FShape S;
  S.Step(At(9,19.,true,TEXT(""),0));
  const FIn E=At(9,20.,true,TEXT(""),0,3,0),Full=At(9,20.,true,TEXT(""),0,3,2);
  const bool bSigns=S.Phase==EPhase::Signs&&!S.Allows(ESys::Trope,TEXT("pacer"),false,E)&&S.Allows(ESys::Light,TEXT("farm_lights"),false,E)
   &&!S.Allows(ESys::Light,TEXT("farm_lights"),false,Full)&&!S.Allows(ESys::Glimpse,TEXT("screen_tall"),false,E);
  S.Step(At(9,22.9,true,TEXT(""),0));const bool bStill=S.Phase==EPhase::Signs;
  S.Step(At(9,23.,true,TEXT(""),0));const bool bPeak=S.Phase==EPhase::Peak&&S.Why.Contains(TEXT("23:00"))&&S.bPeakAtSaro;
  S.NoteTook(ESys::Glimpse,TEXT("screen_tall"),false,At(9,23.2,true,TEXT(""),0,3,1));
  FIn Plan=At(9,24.3,true,TEXT(""),0,3,1);Plan.bPlanAhead=true;
  S.Step(Plan);const bool bHeld=S.Phase==EPhase::Peak;
  S.Step(At(9,24.3,true,TEXT(""),0,3,1));const bool bAfter=S.Phase==EPhase::Afterglow;
  Check(bSigns&&bStill&&bPeak&&bHeld&&bAfter,TEXT("at SARO all night: signs only while they leave the Peak its act, the clock's 23:00 Peak there, kept while the plan holds an act, an hour after its last loud act straight to the Afterglow"));
 }
 // 4. exempt acts define the Peak; an arrival left before 20:00 does not; out the clock's 22:00; the place, not the truck; 03:00 and 04:00
 {
  FShape A;A.Step(At(14,19.,true,TEXT(""),0));
  FIn Own=At(14,19.5,true,TEXT(""),0);Own.bExemptOn=Own.bLoudOn=true;
  A.Step(Own);const bool bOwn=A.Phase==EPhase::Peak;
  FShape B;B.Step(At(14,19.,true,TEXT(""),0));
  B.NoteTook(ESys::Dread,TEXT("NightOperator"),true,At(14,19.75,true,TEXT(""),0));const bool bMust=B.Phase==EPhase::Peak&&B.bPeakSpent;
  FShape Q;Q.Step(At(14,18.5,true,TEXT(""),0));Q.NoteTook(ESys::Cryptid,TEXT("M"),true,At(14,18.5,true,TEXT(""),0));const bool bNotQuiet=Q.Phase==EPhase::Quiet; // (a plan's claim by day)
  FShape C;C.Step(At(15,19.,true,TEXT(""),0));C.Step(At(15,19.5,false,TEXT("land"),0));
  C.Arrived(Clk(15,19.6),TEXT("crosstalk"),TEXT("land"),FVector2D(0,0));
  C.Step(At(15,20.,false,TEXT("road"),0));const bool bGone=C.Phase==EPhase::Journey&&!C.bArrived;
  C.Step(At(15,21.9,false,TEXT("road"),0));const bool bWait=C.Phase==EPhase::Journey;
  C.Step(At(15,22.,false,TEXT("road"),0));const bool bOut=C.Phase==EPhase::Peak&&!C.bPeakAtSaro&&C.Why.Contains(TEXT("22:00"));
  C.Step(At(15,25.,false,TEXT("land"),5000));const bool bUnspent=C.Phase==EPhase::Peak; // (left, its act never came: the Peak goes with them)
  FIn Busy=At(15,27.,false,TEXT("land"),0);Busy.bLoudOn=true;
  C.Step(Busy);const bool bBusy=C.Phase==EPhase::Peak;
  C.Step(At(15,27.,false,TEXT("land"),0));const bool b3=C.Phase==EPhase::Home;
  C.Step(At(15,28.,false,TEXT("land"),0));const bool b4=C.Phase==EPhase::Afterglow;
  C.Step(At(16,9.,true,TEXT(""),0));const bool bNext=C.Night==16&&C.Phase==EPhase::Quiet&&!C.bPeakSpent&&!C.bAfterUsed;
  FShape D;D.Step(At(17,19.,true,TEXT(""),0));D.Step(At(17,19.5,false,TEXT("land"),0));
  D.Arrived(Clk(17,19.9),TEXT("site"),TEXT("land"),FVector2D(0,0));
  D.Step(At(17,20.,false,TEXT("land"),280));
  D.NoteTook(ESys::Trope,TEXT("dogs"),false,At(17,20.1,false,TEXT("land"),280,3,3));
  D.Step(At(17,20.5,false,TEXT("land"),-40,3,3));const bool bPlace=D.Phase==EPhase::Peak&&D.PlacePos.IsNearlyZero(); // (320 m from where the Peak began, 40 from the place)
  D.Step(At(17,20.55,false,TEXT("road"),0,3,3));const bool bLeft=D.Phase==EPhase::Home;
  Check(bOwn&&bMust&&bNotQuiet,TEXT("an exempt act on or come from dusk begins the Peak (and spends it); a plan's claim by day does not"));
  Check(bGone&&bWait&&bOut&&bUnspent&&bBusy&&b3&&b4&&bNext,TEXT("an arrival left before 20:00 waits for the next; out the Peak comes at 22:00 where the player is; an unspent Peak goes with them; 03:00 ends it when nothing is in progress, 04:00 the way home; the next night begins Quiet"));
  Check(bPlace&&bLeft,TEXT("'left the place' is measured from the place reached, not from where the player stood when the Peak began"));
 }
 // 5. the chase may follow home; exempt acts pass in every phase; the switch 0 lets everything through; save and load
 {
  FShape S;S.Step(At(20,19.,true,TEXT(""),0));S.Step(At(20,23.,true,TEXT(""),0));
  S.NoteTook(ESys::Trope,TEXT("pacer"),false,At(20,23.1,true,TEXT(""),0,3,1));
  S.Step(At(20,23.5,false,TEXT("road"),0,3,1));S.Step(At(20,24.2,false,TEXT("road"),0,3,1));
  const FIn Road=At(20,24.3,false,TEXT("road"),0,3,1);
  const bool bChase=S.Phase==EPhase::Home&&S.bChase&&S.Allows(ESys::Trope,TEXT("pacer"),false,Road)&&!S.Allows(ESys::Trope,TEXT("dogs"),false,Road);
  bool bExempt=true,bOff=true;
  const ESys Every[]={ESys::Dread,ESys::Trope,ESys::Light,ESys::Craft,ESys::Flood,ESys::Cryptid,ESys::Hook,ESys::Glimpse,ESys::Spine};
  FCtx Worst;Worst.bAfterUsed=true;Worst.bAtSaro=false;Worst.bRoom=false;
  for(int32 P=0;P<int32(EPhase::Count);++P)for(const ESys Sy:Every)
  {
   bExempt&=Permits(true,EPhase(P),Sy,TEXT("x"),true,Worst)&&Permits(true,EPhase(P),Sy,TEXT("x"),true,FCtx());
   bOff&=Permits(false,EPhase(P),Sy,TEXT("pacer"),false,Worst);
  }
  const bool bSaved=[&]{FShape L;L.Load(S.Save());return L.Night==20&&L.Phase==EPhase::Home&&L.bChase&&L.bPeakSpent&&FMath::IsNearlyEqual(L.Since,S.Since,.01)&&L.PlaceArea==S.PlaceArea&&FMath::IsNearlyEqual(L.LastLoud,S.LastLoud,.01);}();
  FShape Empty;Empty.Load(nullptr);
  Check(bChase,TEXT("the Peak's chase (the pacer) may go on along the way home; nothing else loud may"));
  Check(bExempt&&bOff,TEXT("exempt acts pass in every phase; with the switch 0 every ask passes in every phase"));
  Check(bSaved&&Empty.Night==0&&Empty.Phase==EPhase::Quiet,TEXT("the phase and the Peak's place survive a save and load (a Continue keeps the shape)"));
 }
 // 6. the live path (S47LoudSlots::Claim, its May and Took, the shape's gate), a month at a fixed seed on its own book: the switch 0
 // grants exactly what the bare book grants; on, nothing loud outside the Peak and every exempt act granted. Then the Continue paths.
 {
  S47LoudSlots::SetForTest(1);S47NightBudget::SetForTest(0);S47NightTally::SetForTest(0,-1);
  if(!S47LoudSlots::On())
  {
   Check(true,TEXT("(the live path is not run: the Hive is off, the loud book and the shape with it)"));
  }
  else
  {
   const FNight WasBook=S47LoudSlots::SwapForTest(FNight());
   const FShape WasShape=ShLive;const FIn WasIn=ShIn;const bool bWasIn=bShIn,bWasRebuild=bShRebuild;const TArray<FPending> WasPending=ShPending;const TSet<FString> WasSaid=ShSaid;const int32 WasSaidNight=ShSaidNight;
   constexpr uint32 Seed=1234u;
   FString BareLog,OffLog;bool bOutside=true,bExemptAll=true;int32 PeakLoud=0,Signs=0;
   for(int32 Pass=0;Pass<3;++Pass) // 0: the bare book (pure), 1: the live path with s47.night.Shape 0, 2: on
   {
    SetForTest(Pass==2?1:0);
    for(int32 N=1;N<=30;++N)
    {
     FNight Bare;Bare.Begin(N,S47LoudSlots::Slots(N),nullptr,false);
     S47LoudSlots::SwapForTest(FNight());
     ShLive=FShape();bShIn=false;ShPending.Reset();bShRebuild=false;
     struct FAsk{ESys Sy;const TCHAR* What;double From;bool bEx;};
     TArray<FAsk> Asks;
     if(ShRoll(Seed,N,1)<.6f)Asks.Add({ESys::Trope,TEXT("pacer"),19.5+4.*ShRoll(Seed,N,2),false});
     if(ShRoll(Seed,N,3)<.5f)Asks.Add({ESys::Light,TEXT("farm_lights"),19.+3.*ShRoll(Seed,N,4),false});
     if(ShRoll(Seed,N,5)<.4f)Asks.Add({ESys::Glimpse,TEXT("screen_tall"),20.+6.*ShRoll(Seed,N,6),false});
     if(ShRoll(Seed,N,7)<.5f)Asks.Add({ESys::Dread,TEXT("WrongCall"),21.+6.*ShRoll(Seed,N,8),false});
     if(ShRoll(Seed,N,9)<.3f)Asks.Add({ESys::Dread,TEXT("must"),22.+2.*ShRoll(Seed,N,10),true});
     if(N>=8&&ShRoll(Seed,N,11)<.4f)Asks.Add({ESys::Craft,TEXT("pass"),22.+4.*ShRoll(Seed,N,12),false});
     const bool bOut=ShRoll(Seed,N,13)<.5f; // the player goes out at 19:30 and reaches the place at 20:15
     FString& Log=Pass==0?BareLog:OffLog;
     for(double Hour=18.;Hour<=31.;Hour+=.25)
     {
      const bool bAway=bOut&&Hour>=19.5&&Hour<23.5;
      FIn In=At(N,Hour,!bAway,TEXT("land"),0,0,0);
      if(Pass>0&&On())
      {
       ShFeed(In);
       if(bOut&&FMath::IsNearlyEqual(Hour,20.25))S47NightShape::Arrived(N,In.Clock,TEXT("place"));
      }
      for(const FAsk& A:Asks)
      {
       const bool bHad=Pass==0?Bare.Had(A.Sy,A.What):S47LoudSlots::Had(A.Sy,N,A.What);
       if(Hour<A.From||bHad)continue;
       const bool bGot=Pass==0?Bare.Claim(A.Sy,A.What,Hour,A.bEx):S47LoudSlots::Claim(A.Sy,N,Hour,A.bEx,A.What);
       if(!bGot)continue;
       if(Pass<2)Log+=FString::Printf(TEXT("%d:%s:%s@%.2f;"),N,S47LoudSlots::SysName(A.Sy),A.What,Hour);
       if(Pass==2&&!A.bEx)
       {
        const FNight& L=S47LoudSlots::Tonight();
        if(ShLive.Phase==EPhase::Peak){if(!Sign(A.Sy,A.What))++PeakLoud;}
        else if(ShLive.Phase<EPhase::Peak&&Sign(A.Sy,A.What)&&L.Used<CapOf(L))++Signs;
        else if(!(ShLive.Phase==EPhase::Afterglow&&In.bAtSaro&&AfterSign(A.Sy,A.What)))bOutside=false;
       }
      }
     }
     if(Pass==2)for(const FAsk& A:Asks)if(A.bEx&&!S47LoudSlots::Had(A.Sy,N,A.What))bExemptAll=false;
    }
   }
   Check(BareLog==OffLog&&!BareLog.IsEmpty(),TEXT("s47.night.Shape 0: the live path grants exactly what the bare book grants, a month at a fixed seed"));
   Check(bOutside&&bExemptAll&&PeakLoud>0&&Signs>0,FString::Printf(TEXT("on, the live path: no loud act outside the Peak (%d in Peaks, %d signs before them, each leaving the Peak its act), every exempt act granted"),PeakLoud,Signs));
   // the Continue paths: an older save (no shape) is rebuilt from the book; an act come before the first step is kept for it
   SetForTest(1);
   {
    FNight B;B.Begin(12,3,nullptr,false);B.Took(ESys::Trope,TEXT("pacer"),false);
    S47LoudSlots::SwapForTest(B);
    Load(nullptr);
    NoteTook(ESys::Light,12,TEXT("farm_lights"),false);
    const bool bPend=!bShIn&&ShPending.Num()==1;
    ShFeed(At(12,23.5,true,TEXT(""),0));
    const bool bRebuilt=ShLive.Night==12&&ShLive.Phase==EPhase::Peak&&ShLive.bPeakSpent&&ShPending.IsEmpty()&&!bShRebuild;
    Load(Save());
    const bool bResumed=ShLive.Night==12&&ShLive.Phase==EPhase::Peak&&ShLive.bPeakSpent&&!bShIn;
    Check(bPend&&bRebuilt&&bResumed,TEXT("Continue: an older save is rebuilt from the clock and what the book granted (the Peak, its act came); an act before the first step is kept for it; a saved shape resumes"));
   }
   // The seated window figure can hold the only slot without using up the player's Peak.
   {
    const FString Figure=TEXT("NightOperator");
    const FString SignId=TEXT("town_lights");
    FNight B;B.Begin(24,1,nullptr,false);S47LoudSlots::SwapForTest(B);
    ShLive=FShape();bShIn=false;ShFeed(At(24,23.5,true,TEXT("saro"),0));
    const double Clock=ShLive.Since+S47PeakComes::WaitS;
    S47PeakComes::FState State;
    S47LoudSlots::Took(ESys::Dread,24,false,Figure,true);
    FNight Continued;Continued.Load(S47LoudSlots::Tonight().Save());
    const bool bHeld=!ShLive.bPeakSpent&&!S47LoudSlots::Tonight().May(ESys::Light,SignId,24.,false)
     &&Continued.May(ESys::Light,SignId,24.,false);
    S47LoudSlots::Untake(ESys::Dread,24,Figure);
    const bool bMissed=S47LoudSlots::Tonight().May(ESys::Light,SignId,24.,false)
     &&S47PeakComes::Next(true,State,ShLive.Phase,ShLive.Since,Clock,ShLive.bPeakSpent,false)==S47PeakComes::EStep::Deliver;
    S47LoudSlots::Took(ESys::Dread,24,false,Figure,true);
    S47LoudSlots::ConfirmSight(ESys::Dread,24,Figure);
    Continued.Load(S47LoudSlots::Tonight().Save());
    const bool bSeen=ShLive.bPeakSpent&&Continued.Had(ESys::Dread,Figure)
     &&S47PeakComes::Next(true,State,ShLive.Phase,ShLive.Since,Clock,ShLive.bPeakSpent,false)==S47PeakComes::EStep::Wait;
    Check(bHeld&&bMissed&&bSeen,TEXT("the window holds capacity while up; missed, it frees the Peak for another sign; seen, it keeps the slot and no replacement is scheduled"));
   }
   // Holds: only when the shape is the reason (the book would grant it)
   {
    FNight B;B.Begin(12,3,nullptr,false);S47LoudSlots::SwapForTest(B);
    ShLive=FShape();bShIn=false;ShFeed(At(12,20.,true,TEXT(""),0));
    const bool bHold=ShLive.Phase==EPhase::Signs&&Holds(ESys::Hook,12,20.,false,TEXT("x"))&&Refuses(ESys::Hook,12,20.,false,TEXT("x"));
    FNight Full;Full.Begin(12,3,nullptr,false);Full.Took(ESys::Dread,TEXT("a"),false);Full.Took(ESys::Dread,TEXT("b"),false);Full.Took(ESys::Dread,TEXT("c"),false);
    S47LoudSlots::SwapForTest(Full);
    const bool bRelease=!Holds(ESys::Hook,12,20.,false,TEXT("x"))&&Refuses(ESys::Hook,12,20.,false,TEXT("x"));
    SetForTest(0);
    const bool bOff=!Refuses(ESys::Trope,12,20.,false,TEXT("pacer"))&&!Holds(ESys::Hook,12,20.,false,TEXT("x"))&&!Save().IsValid();
    Check(bHold&&bRelease,TEXT("a hook refused only for the shape keeps its hold; refused by the book as well, it is let go"));
    Check(bOff,TEXT("s47.night.Shape 0: the live gate refuses nothing, holds nothing and saves nothing"));
   }
   S47LoudSlots::SwapForTest(WasBook);
   ShLive=WasShape;ShIn=WasIn;bShIn=bWasIn;bShRebuild=bWasRebuild;ShPending=WasPending;ShSaid=WasSaid;ShSaidNight=WasSaidNight;
  }
  SetForTest(-1);S47LoudSlots::SetForTest(-1);S47NightBudget::SetForTest(-1);S47NightTally::SetForTest(-1,-1);
 }
 bOk&=S47PeakComes::SelfTest(Lines); // PEAK-COMES-20261204: the Peak's act brought to the player
 return bOk;
}
