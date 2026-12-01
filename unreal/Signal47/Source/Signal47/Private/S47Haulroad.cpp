#include "S47Haulroad.h"
#include "S47Sneak.h"
#include "S47NightRhythm.h"
#include "S47AlienAgenda.h"
#include "HAL/IConsoleManager.h"

// SCEN-HAULROAD-20261122: the pure part of scenario N (S47Haulroad.h). The world's part is S47HaulroadPlay.cpp.
namespace S47HaulroadLocal
{
 TAutoConsoleVariable<int32> CvHaul(TEXT("s47.scen.Haulroad"),1,TEXT("Scenario N, the road for the trucks (ALIEN_SCENARIOS_20261121): 1 on some nights from 36 to 46 (and with s47.scen.EarlyJN two or three of week four), from 22:00 to 03:00, two or three low bristly figures on the shoulder at the pull-off south of Caliche, their eyes shining in the lights; they run for cover when anything moves near them and come back nearer when it keeps still. The CB keys by itself on the way, the engine quits and catches, jackrabbits bolt; the boldest gets up on the hood of a truck that waits, or takes hold of a leg and lifts (the night's danger, only with its room); their prints lead to holes in the east wash. 0 as before (nothing of it)."));
 TAutoConsoleVariable<float> CvEyes(TEXT("s47.scen.HaulroadEyes"),1.f,TEXT("SCEN-HAULROAD-20261122: the eyeshine of the figures on the road south of Caliche, times this (bright in a beam, faint out of it). 0: no eyeshine."));
 constexpr uint32 SaltNight=0x48415531u,SaltFirst=0x48414632u,SaltCount=0x48414333u,SaltSpot=0x48415334u,SaltSpot2=0x48415335u;
 // The words a record may not have (the brief's list, as the cairn man's): no kind of being, nothing explained, never the account's place.
 bool Plain(const FString& Text)
 {
  const FString L=Text.ToLower();
  for(const TCHAR* W:{TEXT("taken"),TEXT("47"),TEXT("alien"),TEXT("creature"),TEXT("ufo"),TEXT("visitor"),TEXT("abduct"),TEXT("petare"),TEXT("dwarf"),TEXT("goblin"),TEXT("venezuela"),TEXT("caracas"),TEXT("1954")})if(L.Contains(W))return false;
  return true;
 }
 double Dist(const FVector2D& A,const FVector2D& B){return FVector2D::Distance(A,B);}
 FVector2D DirOf(const FVector2D& From,const FVector2D& To,const FVector2D& Else){const FVector2D D=To-From;const double L=D.Size();return L>.01?D/L:Else;}
 FVector2D Rot(const FVector2D& V,double Rad){const double C=FMath::Cos(Rad),S=FMath::Sin(Rad);return FVector2D(V.X*C-V.Y*S,V.X*S+V.Y*C);}
}

const TCHAR* const FS47Haulroad::Places[3]={TEXT("road:pullout_south"),TEXT("land:far_south"),TEXT("land:wash_east")};

bool FS47Haulroad::Enabled(){return S47HaulroadLocal::CvHaul.GetValueOnGameThread()!=0;}
double FS47Haulroad::Eyes(){return FMath::Clamp(double(S47HaulroadLocal::CvEyes.GetValueOnGameThread()),0.,4.);}

bool FS47Haulroad::TheirNight(int32 Seed,int32 Night,bool bEarly)
{
 // SCEN-JN-EARLY-20261122: in week four the seed's few nights (S47EarlyJN), with s47.scen.EarlyJN; after the month as before.
 if(S47EarlyJN::InWeek(ES47Jn::Haulroad,Night))return bEarly&&S47EarlyJN::EarlyNight(ES47Jn::Haulroad,Seed,Night);
 if(Night<FirstNight||Night>LastNight)return false;
 const int32 First=FirstNight+FMath::Min(2,int32(FS47NightRhythm::Roll(Seed,1,S47HaulroadLocal::SaltFirst)*3.f));
 return Night==First||FS47NightRhythm::Roll(Seed,Night,S47HaulroadLocal::SaltNight)<S47AlienAgenda::CryptidShare(NightShare,Night); // (AGENDA-CARDS-20261125: the cryptids' own table, s47.alien.CryptidGroup: raised only with the crew gone for good, AfterThirty 0; as before otherwise)
}
int32 FS47Haulroad::CountFor(int32 Seed,int32 Night){return FS47NightRhythm::Roll(Seed,Night,S47HaulroadLocal::SaltCount)<.5f?2:3;}
FVector2D FS47Haulroad::SpotFor(int32 Seed,int32 Night,int32 Index,const FVector2D& Place)
{
 using namespace S47HaulroadLocal;
 const int32 K=FMath::Clamp(Index,0,MaxFigures-1);
 const double Side=SideOf(Place);
 // On the shoulder between the blacktop's edge and the pull-off (in the lights' throw of a truck coming down the highway), or round
 // the place where it is not by the road; the boldest nearest the blacktop. A little of the seed's in each.
 static const double Out[MaxFigures]={5.5,8.5,11.5},Along[MaxFigures]={-4.,4.,-11.};
 const double Jx=(FS47NightRhythm::Roll(Seed,Night*8+K,SaltSpot)-.5f)*1.6,Jz=(FS47NightRhythm::Roll(Seed,Night*8+K,SaltSpot2)-.5f)*3.;
 const double X=FMath::Abs(Place.X)<30?Side*(Out[K]+Jx):Place.X+Side*(Out[K]-3.5+Jx);
 return FVector2D(X,Place.Y+Along[K]+Jz);
}
FVector2D FS47Haulroad::Toward(const FVector2D& A,const FVector2D& B,double Metres)
{
 const FVector2D D=B-A;const double L=D.Size();
 return L<=Metres||L<1e-6?B:A+D/L*Metres;
}
double FS47Haulroad::Az(const FVector2D& From,const FVector2D& To)
{
 const double Deg=FMath::RadiansToDegrees(FMath::Atan2(To.X-From.X,-(To.Y-From.Y)));
 return FMath::Fmod(Deg+360.,360.);
}
FVector2D FS47Haulroad::TrailPoint(const FVector2D& Start,const FVector2D& Den,int32 I,double* OutYaw)
{
 using namespace S47HaulroadLocal;
 // Two of them running side by side (a stride a print), left and right of each line in turn, the first a little out from the start.
 const FVector2D D=DirOf(Start,Den,FVector2D(0,-1)),Across(-D.Y,D.X);
 const int32 Line=I%2,Step=I/2,Steps=(TrailPrints+1)/2;
 const double Along=.8+Step*(TrailM-.8)/FMath::Max(1,Steps-1);
 const double Lat=(Line?.75:-.75)+(Step%2?.13:-.13);
 if(OutYaw)*OutYaw=FMath::Atan2(D.X,D.Y);
 return Start+D*Along+Across*Lat;
}

const TCHAR* FS47Haulroad::PhaseName(EPhase InP)
{
 switch(InP){case EPhase::Off:return TEXT("off");case EPhase::Waiting:return TEXT("waiting");case EPhase::Omen:return TEXT("omen");case EPhase::Watching:return TEXT("watching");
  case EPhase::Hood:return TEXT("hood");case EPhase::Lift:return TEXT("lift");case EPhase::Bolt:return TEXT("bolt");case EPhase::Done:return TEXT("done");}
 return TEXT("off");
}
const TCHAR* FS47Haulroad::EndName(EEnd E)
{
 switch(E){case EEnd::None:return TEXT("none");case EEnd::Bolted:return TEXT("they ran");case EEnd::Lifted:return TEXT("the lift, let go");case EEnd::Lunged:return TEXT("went for one, dropped");
  case EEnd::Taken:return TEXT("the lift that did not let go");case EEnd::Left:return TEXT("the player left");case EEnd::Ground:return TEXT("the ground taken, the hours over or switched off");}
 return TEXT("none");
}

bool FS47Haulroad::Up(int32 I) const
{
 if(I<0||I>=Figs||!Active())return false;
 const FFig& F=Fig[I];
 return F.bOut&&!F.bAway;
}
bool FS47Haulroad::InCover(int32 I) const
{
 if(I<0||I>=Figs||(P!=EPhase::Watching&&P!=EPhase::Hood))return false;
 const FFig& F=Fig[I];
 return F.bCover&&!F.bOut&&!F.bAway;
}
FVector2D FS47Haulroad::Pos(int32 I) const{return I>=0&&I<Figs?Fig[I].At:FVector2D::ZeroVector;}
double FS47Haulroad::LiftK() const
{
 if(!bLiftOn)return 0;
 const double Up=bLungeLift?LungeUp:LiftUp,Hold=bLungeLift?LungeHeld:LiftHeld;
 if(LiftT<Up)return Ease(LiftT/Up);
 if(LiftT<Up+Hold)return 1;
 if(LiftT<Up+Hold+LiftDrop)return 1-Ease((LiftT-Up-Hold)/LiftDrop);
 return 0;
}
bool FS47Haulroad::Held() const
{
 if(!bLiftOn)return false;
 return LiftT<(bLungeLift?LungeUp+LungeHeld+LiftDrop+LungeDown:LiftUp+LiftHeld+LiftDrop+LiftDown);
}

void FS47Haulroad::Move(FFig& F,double Dt)
{
 if(!F.bMoving)return;
 F.At=Toward(F.At,F.Goal,F.Speed*Dt);
 if(F.bBolting){F.Gone+=Dt;if(F.Gone>=BoltSeconds){F.bAway=true;F.bOut=false;F.bMoving=false;}return;}
 if(S47HaulroadLocal::Dist(F.At,F.Goal)<.02)
 {
  F.bMoving=false;
  if(F.bCover)F.bOut=false; // in the brush now
 }
}
void FS47Haulroad::SendToCover(const FIn& In,int32 I)
{
 using namespace S47HaulroadLocal;
 if(I<0||I>=Figs)return;
 FFig& F=Fig[I];
 if(F.bAway||F.bBolting||(F.bCover&&!F.bOut))return;
 // Low and fast for the brush, away from the player and a little to its own side.
 const FVector2D Away=DirOf(In.Player,F.At,FVector2D(SideOf(In.Place),0));
 F.Goal=F.At+Rot(Away,(I%2?.35:-.35))*CoverM;F.Speed=DashMps;F.bMoving=true;F.bCover=true;F.bOut=true;F.bCame=false;
}
void FS47Haulroad::HideAll(const FIn& In,int32 Except)
{
 for(int32 I=0;I<Figs;++I)if(I!=Except)SendToCover(In,I);
}
void FS47Haulroad::StartBolt(const FIn& In,FOut& O,bool bAtThem)
{
 using namespace S47HaulroadLocal;
 P=EPhase::Bolt;BoltFor=0;bTakeWanted=false;bScared=bAtThem;
 FVector2D Sum=FVector2D::ZeroVector;int32 N=0;
 for(int32 I=0;I<Figs;++I)if(!Fig[I].bAway){Sum+=Fig[I].At;++N;}
 BoltAt=N>0?Sum/N:In.Place;
 const FVector2D Way=DirOf(BoltAt,In.Den,FVector2D(0,-1));
 for(int32 I=0;I<Figs;++I)
 {
  FFig& F=Fig[I];if(F.bAway)continue;
  // All one way, toward the wash, out of the brush too: low and flat out, a little apart.
  F.Goal=F.At+Rot(Way,(I-1)*.3)*BoltMps*BoltSeconds*1.2;F.Speed=BoltMps;F.bMoving=true;F.bBolting=true;F.bOut=true;F.bCover=false;F.Gone=0;
 }
 TrailN=StepNight;TrailAt=BoltAt;
 O.bBolt=true;
}
void FS47Haulroad::Finish(FOut& O,EEnd Why,int32 Night)
{
 O.End=Why;EndWas=Why;P=EPhase::Done;DoneN=Night;bTakeWanted=false;
 for(int32 I=0;I<Figs;++I){Fig[I].bAway=true;Fig[I].bOut=false;Fig[I].bMoving=false;}
 // They left the way they came whatever ended it: the prints go off from where they were (not once they were never out).
 if(TrailN!=Night&&Why!=EEnd::Taken&&StoodN==Night){TrailN=Night;TrailAt=BoltAt.IsZero()?StoodSpot[0]:BoltAt;}
}
void FS47Haulroad::Appear(const FIn& In,FOut& O)
{
 Figs=CountFor(In.Seed,In.Night);
 for(int32 I=0;I<MaxFigures;++I)
 {
  Fig[I]=FFig();
  if(I>=Figs)continue;
  Fig[I].At=SpotFor(In.Seed,In.Night,I,In.Place);Fig[I].bOut=true;
  Fig[I].Standoff=S47HaulroadLocal::Dist(In.Player,Fig[I].At);
  StoodSpot[I]=Fig[I].At;
 }
 P=EPhase::Watching;MeetFor=StillFor=ComeNext=HeldFor=LitFor=BoldFor=HoodFor=AfterFor=GrabFor=BoltFor=LiftT=0;
 bLiftOn=bLungeLift=bTakeWanted=bScared=false;EndWas=EEnd::None;LiftIdx=0;TurnIdx=0;BoltAt=FVector2D::ZeroVector;
 ++MetCount;if(FirstMetNight==0)FirstMetNight=In.Night;
 StoodN=In.Night;StoodCount=Figs;bWasInTruck=In.bInTruck;
 O.bAppear=true;
}

FS47Haulroad::FOut FS47Haulroad::Step(double Dt,const FIn& In)
{
 using namespace S47HaulroadLocal;
 FOut O;
 const double Dtc=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.5):0.;
 if(In.Night!=StepNight)
 {
  // A new night: what was once a night may come again (the finds, the leavings and the counts carry on).
  StepNight=In.Night;bStalled=bFled=bHoodDone=false;TapeFor=0;Figs=0;bLiftOn=false;bTakeWanted=bScared=false;EndWas=EEnd::None;
  if(P!=EPhase::Off)P=EPhase::Waiting;
 }
 // The lift goes on to its end whatever else (the player is put down).
 if(bLiftOn){LiftT+=Dtc;if(!Held())bLiftOn=false;}
 const bool bTheirs=Enabled()&&In.bLive&&(In.bForced?NightOpen(In.Night):TheirNight(In.Seed,In.Night));
 if(!bTheirs||!HourOpen(In.Hour)||DoneN==In.Night)
 {
  if(Active())Finish(O,EEnd::Ground,In.Night);
  P=!Enabled()||!In.bLive||!NightOpen(In.Night)?EPhase::Off:bTheirs&&DoneN==In.Night?EPhase::Done:EPhase::Waiting;
  bPlayerWas=false;
  return O;
 }
 // The player's own movement (the walk, or the truck), smoothed; a jump of the place (a test, a cut) is not a movement. TowardMps is the
 // player's own speed toward the nearest of them (out or in the brush), not theirs toward him.
 {
  // (getting into or out of the cab, or faster than anybody walks, is a jump too)
  const double Moved=Dist(In.Player,PlayerWas);
  const bool bJump=!bPlayerWas||!In.bWhere||Moved>6.||In.bInTruck!=bCabWas||(!In.bInTruck&&Dtc>0&&Moved/Dtc>12.);
  bCabWas=In.bInTruck;
  const FVector2D Raw=bJump||Dtc<=0?FVector2D::ZeroVector:(In.Player-PlayerWas)/Dtc;
  Vel=bJump?FVector2D::ZeroVector:Vel+(Raw-Vel)*(1.-FMath::Exp(-Dtc/.18));
  PlayerMps=In.bInTruck?FMath::Abs(In.TruckMps):Vel.Size();
  int32 Near=-1;double NearM=1e9;
  for(int32 I=0;I<Figs;++I)if(Active()&&!Fig[I].bAway&&!Fig[I].bBolting){const double D=Dist(In.Player,Fig[I].At);if(D<NearM){NearM=D;Near=I;}}
  TowardMps=Near>=0?FVector2D::DotProduct(Vel,DirOf(In.Player,Fig[Near].At,FVector2D::ZeroVector)):0.;
  NearIdx=Near;NearestWas=Near>=0?NearM:-1;
  PlayerWas=In.Player;bPlayerWas=In.bWhere;
 }
 const double PlaceM=In.bWhere?Dist(In.Player,In.Place):1e9;
 // ---- 1 the forewarning on the way there ----
 if(!Active()&&P!=EPhase::Done)P=PlaceM<CbM?EPhase::Omen:EPhase::Waiting;
 if(P!=EPhase::Done)
 {
  if(In.bCbNear&&PlaceM<CbM)O.Cb=Active()?.45:FMath::Clamp(.25+.75*(CbM-PlaceM)/(CbM-ComeM),.25,1.);
  if(!bStalled&&!Active()&&In.bInTruck&&FMath::Abs(In.TruckMps)>=StallMps&&PlaceM<StallM&&PlaceM>ComeM*.5){bStalled=true;O.bStall=true;}
  if(!bFled&&!Active()&&In.bGroundFree&&In.bOutside&&PlaceM<FleeM&&PlaceM>ComeM*.4){bFled=true;O.bFlee=true;}
 }
 if(In.bRecording&&O.Cb>0&&TapeN!=In.Night){TapeFor+=Dtc;if(TapeFor>=TapeSeconds){TapeN=In.Night;O.bTape=true;}}
 // ---- 2 the meeting ----
 if(P==EPhase::Waiting||P==EPhase::Omen)
 {
  if(In.bWhere&&PlaceM<ComeM&&In.bGroundFree&&In.bOutside)Appear(In,O);
  return O;
 }
 if(!Active())return O;
 MeetFor+=Dtc;
 if(!In.bGroundFree){Finish(O,EEnd::Ground,In.Night);return O;}
 if(PlaceM>LeaveM&&P!=EPhase::Lift){Finish(O,EEnd::Left,In.Night);return O;}
 for(int32 I=0;I<Figs;++I)Move(Fig[I],Dtc);
 if(In.SeenMask!=0&&SeenN!=In.Night){SeenN=In.Night;O.bSeen=true;}
 const bool bMoving=PlayerMps>MoveMps;
 // SCEN-SNEAK-20261201: how plainly they make out a body on foot moving at the pace they feel (1 in the cab, standing, lit, or the rule off)
 const double SeenK=In.bInTruck?1.:S47Sneak::ScenSeen(In.Lowness,In.bLampLit,PlayerMps,In.bSneak);
 const bool bGotOut=bWasInTruck&&!In.bInTruck;
 bWasInTruck=In.bInTruck;
 if(P==EPhase::Bolt)
 {
  BoltFor+=Dtc;
  bool bAll=true;for(int32 I=0;I<Figs;++I)bAll&=Fig[I].bAway;
  if(bAll||BoltFor>=BoltSeconds+.2)Finish(O,BoltWhy,In.Night);
  return O;
 }
 if(P==EPhase::Lift)
 {
  // The one with hold of the player at the leg, the rest standing off. When it lets go they all run.
  if(LiftIdx>=0&&LiftIdx<Figs){FFig& F=Fig[LiftIdx];F.At=In.Player+DirOf(In.Player,F.At,FVector2D(SideOf(In.Place),0))*.55;F.bMoving=false;F.bOut=true;F.bCover=false;}
  const double Down=bLungeLift?LungeUp+LungeHeld:LiftUp+LiftHeld;
  if(LiftT>=Down){O.bLetGo=true;BoltWhy=bLungeLift?EEnd::Lunged:EEnd::Lifted;StartBolt(In,O);}
  return O;
 }
 if(MeetFor>=MeetMax){BoltWhy=EEnd::Bolted;StartBolt(In,O);return O;}
 if(P==EPhase::Hood)
 {
  HoodFor+=Dtc;
  if(In.bHood){Fig[0].At=In.Hood;Fig[0].bMoving=false;Fig[0].bOut=true;Fig[0].bCover=false;}
  if(!In.bInTruck||bMoving||!In.bHood)
  {
   // The truck rolls or the door opens: off the hood and away, all of them.
   O.bHoodOff=true;bHoodDone=true;BoltWhy=EEnd::Bolted;StartBolt(In,O);return O;
  }
  if(HoodFor>=HoodSeconds)
  {
   O.bHoodOff=true;bHoodDone=true;P=EPhase::Watching;AfterFor=0;
   // Down in front of the bumper, turned to the glass.
   Fig[0].At=In.Hood+DirOf(In.Player,In.Hood,FVector2D(0,-1))*1.6;Fig[0].Standoff=Dist(In.Player,Fig[0].At);Fig[0].bCame=false;
  }
  return O;
 }
 // Watching.
 if(bHoodDone){AfterFor+=Dtc;if(AfterFor>=AfterSeconds){BoltWhy=EEnd::Bolted;StartBolt(In,O);return O;}}
 // The lamp held on one close: its face, once a night; held on it, it goes for the brush (the others stay where they are).
 if(In.LitFig>=0&&In.LitFig<Figs&&Up(In.LitFig)&&!In.bInTruck&&!Fig[In.LitFig].bCover)
 {
  if(FaceN!=In.Night){FaceN=In.Night;O.Face=In.LitFig;}
  LitFor+=Dtc;
  if(LitFor>=LampHold){SendToCover(In,In.LitFig);LitFor=0;O.bHide=true;}
 }
 else LitFor=0;
 // Out of the cab in the middle of it: they run for the brush, but the boldest holds its ground a while.
 if(bGotOut){BoldFor=BoldStays;HideAll(In,0);O.bHide=true;StillFor=0;}
 BoldFor=FMath::Max(0.,BoldFor-Dtc);
 const double NearM=NearestWas;
 MoveFor=bMoving?MoveFor+Dtc:0.;
 if(bMoving&&NearIdx>=0&&NearM<MoveNearFor(SeenK))
 {
  StillFor=0;GrabFor=0;bTakeWanted=false;
  // SCEN-N-FIX4-20261122 (d175 stage 6): going for one is going at the one that came right up of itself (bCame). Walked at where one
  // stood or held its ground (by the truck after the hood, the player out beside it), however near, it is the walk at them: they all run
  // (the doc: «rører spilleren seg mot én, løper alle»), and the walk is not read as the lunge, the night's danger, the moment the room is open.
  if(!In.bInTruck&&TowardMps>=ScareMps&&NearM<=ReachM&&In.bDangerOk&&Up(NearIdx)&&Fig[NearIdx].bCame)
  {
   // Went for one within reach: it gets hold of the player instead, heaves him up and drops him.
   O.bLunge=true;P=EPhase::Lift;LiftT=0;bLiftOn=true;bLungeLift=true;LiftIdx=NearIdx;LungeN=In.Night;
   return O;
  }
  if(!In.bInTruck&&TowardMps>=ScareMps&&NearM<=ScareFor(SeenK)){BoltWhy=EEnd::Bolted;StartBolt(In,O,true);return O;}
  // A first step is not yet a movement (it may be at them): settled, it sends them for the brush.
  if(MoveFor<SettleSeconds)return O;
  bool bAny=false;
  for(int32 I=0;I<Figs;++I)
  {
   if(I==0&&BoldFor>0)continue;
   const bool bWas=Fig[I].bOut&&!Fig[I].bCover;
   SendToCover(In,I);bAny|=bWas&&Fig[I].bCover;
  }
  if(bAny)O.bHide=true;
  return O;
 }
 if(!bMoving)StillFor+=Dtc;
 // Kept still: one after another they come back out of the brush, or nearer, each time StepM nearer the player.
 ComeNext=FMath::Max(0.,ComeNext-Dtc);
 bool bCanAct=false;
 if(StillFor>=StillSeconds)
 {
  for(int32 K=0;K<Figs;++K)
  {
   const int32 I=(TurnIdx+K)%Figs;FFig& F=Fig[I];
   if(F.bAway||F.bBolting)continue;
   if(F.bMoving){bCanAct=true;continue;} // on its way (nearer, or into the brush)
   const bool bBoldHood=I==0&&In.bInTruck&&In.bHood&&!bHoodDone;
   const FVector2D Ref=bBoldHood?In.Hood:In.Player;
   const double Floor=bBoldHood?HoodNearM:In.bInTruck?HoldM:I==0&&In.bDangerOk?GrabM:HoldM;
   const double NowM=Dist(Ref,F.At);
   if(!F.bCover&&NowM<=Floor+.05)continue; // as near as it comes
   bCanAct=true;
   if(ComeNext>0)break;
   F.Standoff=FMath::Max(Floor,NowM-StepM);
   F.Goal=Ref+DirOf(Ref,F.At,FVector2D(SideOf(In.Place),0))*F.Standoff;F.Speed=CreepMps;F.bMoving=true;
   F.bCame=!bBoldHood&&F.Standoff<=ReachM; // up to the player of itself, within reach (only GrabM's floor is: the boldest, the room)
   if(F.bCover){F.bCover=false;F.bOut=true;O.bComeOut=true;}
   TurnIdx=(I+1)%Figs;ComeNext=ComeEvery;
   break;
  }
  if(!bCanAct&&!bHoodDone){HeldFor+=Dtc;if(HeldFor>=AfterSeconds){BoltWhy=EEnd::Bolted;StartBolt(In,O);return O;}}
  else if(bCanAct)HeldFor=0;
 }
 // In the cab, stopped: the boldest at the hood gets up on it, once a night.
 if(In.bInTruck&&In.bHood&&!bHoodDone&&Figs>0&&Fig[0].bOut&&!Fig[0].bCover&&!Fig[0].bMoving&&!Fig[0].bAway&&Dist(Fig[0].At,In.Hood)<=HoodM&&!bMoving)
 {
  P=EPhase::Hood;HoodFor=0;HoodN=In.Night;O.bHoodUp=true;
  return O;
 }
 // Out of the cab, the boldest at the player's leg, the player still: it takes hold and lifts (the night's room for a danger asked);
 // provoked, and the gate letting a taking begin, it does not let go.
 {
  const FFig& B=Fig[0];
  const bool bAtLeg=!In.bInTruck&&Figs>0&&B.bOut&&!B.bCover&&!B.bMoving&&!B.bAway&&Dist(In.Player,B.At)<=GrabM+.25&&!bMoving;
  if(bAtLeg&&In.bDangerOk)
  {
   GrabFor+=Dtc;
   bTakeWanted=In.bProvoked&&S47EarlyJN::MayTake(In.Night)&&GrabFor>=GrabWait-.4; // (SCEN-JN-EARLY-20261122: never before night 22)
   if(GrabFor>=GrabWait)
   {
    if(bTakeWanted&&In.bTakeOk){O.bTake=true;TakenN=In.Night;Finish(O,EEnd::Taken,In.Night);return O;}
    O.bGrab=true;P=EPhase::Lift;LiftT=0;bLiftOn=true;bLungeLift=false;LiftIdx=0;LiftN=In.Night;bTakeWanted=false;
    return O;
   }
  }
  else{GrabFor=0;bTakeWanted=false;}
 }
 return O;
}

S47J::FObj FS47Haulroad::Save() const
{
 auto O=S47J::New();
 const auto Put=[&O](const TCHAR* K,int32 V){if(V>0)S47J::Set(O,K,V);};
 // A meeting under way (the autosave at the sight of them, the lift let go while they run): saved as over, as Finish would have it, so
 // that a Continue does not begin it again that night (Appear, a second danger out of one meeting). Their prints lead off from there.
 const bool bOpen=Active()&&StepNight>0;
 int32 TrailOut=TrailN;FVector2D TrailOutAt=TrailAt;
 if(bOpen&&TrailN!=StepNight&&StoodN==StepNight){TrailOut=StepNight;TrailOutAt=BoltAt.IsZero()?StoodSpot[0]:BoltAt;}
 Put(TEXT("met"),MetCount);Put(TEXT("first"),FirstMetNight);Put(TEXT("tip"),TipN);Put(TEXT("done"),bOpen?StepNight:DoneN);Put(TEXT("hood"),HoodN);Put(TEXT("lift"),LiftN);Put(TEXT("lunge"),LungeN);
 Put(TEXT("taken"),TakenN);Put(TEXT("face"),FaceN);Put(TEXT("tape"),TapeN);Put(TEXT("seen"),SeenN);
 Put(TEXT("fprints"),PrintsFound);Put(TEXT("fhood"),HoodFound);Put(TEXT("ftrail"),TrailFound);Put(TEXT("fhair"),HairFound);Put(TEXT("fden"),DenFound);
 if(StoodN>0&&StoodCount>0)
 {
  S47J::Set(O,TEXT("stood"),StoodN);
  TArray<double> Xz;for(int32 I=0;I<StoodCount;++I){Xz.Add(StoodSpot[I].X);Xz.Add(StoodSpot[I].Y);}
  S47J::Set(O,TEXT("spots"),Xz);
 }
 if(TrailOut>0){S47J::Set(O,TEXT("trail"),TrailOut);S47J::Set(O,TEXT("tx"),TrailOutAt.X);S47J::Set(O,TEXT("tz"),TrailOutAt.Y);}
 return O;
}
void FS47Haulroad::Load(const S47J::FObj& O)
{
 Reset();
 if(!O.IsValid())return;
 const auto Get=[&O](const TCHAR* K){return FMath::Clamp(S47J::Int(O,K),0,1000);};
 MetCount=Get(TEXT("met"));FirstMetNight=Get(TEXT("first"));TipN=Get(TEXT("tip"));DoneN=Get(TEXT("done"));HoodN=Get(TEXT("hood"));LiftN=Get(TEXT("lift"));LungeN=Get(TEXT("lunge"));
 TakenN=Get(TEXT("taken"));FaceN=Get(TEXT("face"));TapeN=Get(TEXT("tape"));SeenN=Get(TEXT("seen"));
 PrintsFound=Get(TEXT("fprints"));HoodFound=Get(TEXT("fhood"));TrailFound=Get(TEXT("ftrail"));HairFound=Get(TEXT("fhair"));DenFound=Get(TEXT("fden"));
 StoodN=Get(TEXT("stood"));
 if(StoodN>0)
 {
  const TArray<double> Xz=S47J::Nums(O,TEXT("spots"));
  for(int32 I=0;I+1<Xz.Num()&&StoodCount<MaxFigures;I+=2)if(FMath::IsFinite(Xz[I])&&FMath::IsFinite(Xz[I+1]))StoodSpot[StoodCount++]=FVector2D(Xz[I],Xz[I+1]);
 }
 if(StoodCount==0)StoodN=0;
 TrailN=Get(TEXT("trail"));
 if(TrailN>0)
 {
  const double X=S47J::Num(O,TEXT("tx")),Z=S47J::Num(O,TEXT("tz"));
  TrailAt=FMath::IsFinite(X)&&FMath::IsFinite(Z)?FVector2D(X,Z):FVector2D::ZeroVector;
 }
}

FString FS47Haulroad::TipLine()
{
 return TEXT("Breaker one-nine, southbound out of Caliche. Y'all watch that pull-off below town. Three little hairy things standing on the shoulder in my lights, no higher than my knee, eyes shining like a cat's. I did not stop. I'm not proud of it, but I did not stop.");
}
FString FS47Haulroad::TipPassed()
{
 return TEXT("Trucker on nineteen says there's something on the shoulder at the pull-off south of Caliche. Little, he says. Hairy. Eyes that shine. He didn't stop, and he wanted somebody to know he didn't.");
}
FString FS47Haulroad::CbRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, nearing the pull-off south of Caliche: the CB keyed by itself, short broken presses, five or six at a time, and nobody on it. No voice, not even breathing."),*Clock);
}
FString FS47Haulroad::EngineRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, on the highway south of Caliche: the engine quit dead at speed and the lights sagged, and a second later it caught again by itself. It has never done that."),*Clock);
}
FString FS47Haulroad::AnimalsRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, near the pull-off: jackrabbits came off the shoulder all at once, out of the brush and across ahead of me, flat out away from the roadside, and not one looked back."),*Clock);
}
FString FS47Haulroad::SeenRecord(const FString& Clock,int32 Count,bool bInTruck)
{
 return FString::Printf(TEXT("At %s, at the pull-off south of Caliche: %s of them on the shoulder, small, no higher than my knee, hair all over, standing like children. Their eyes shone back in the %s like a cat's. When I moved they ran low for the brush, all at once. When I kept still they came back out, nearer."),
  *Clock,Count>=3?TEXT("three"):TEXT("two"),bInTruck?TEXT("headlights"):TEXT("light"));
}
FString FS47Haulroad::FaceRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, by the lamp, close: a face as flat as a plate, no nose to speak of, the eyes set wide and shining back at me. Long heavy forearms, the hands near the ground, broad bare feet. It did not blink."),*Clock);
}
FString FS47Haulroad::HoodRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, sitting in the truck at the pull-off: something got up on the hood. I heard it on the metal. It crouched against the glass with its face to mine, its eyes shining, and looked in at me for a long while. Then it was off."),*Clock);
}
FString FS47Haulroad::HoodPrintsRecord(const FString& Clock,bool bDay)
{
 return FString::Printf(TEXT("At %s, on the hood of the truck%s: small broad prints in the dust, bare, the toes spread, from the windshield to the grille and off over the bumper."),*Clock,bDay?TEXT(""):TEXT(", by the lamp"));
}
FString FS47Haulroad::PrintsRecord(const FString& Clock,bool bDay)
{
 return FString::Printf(TEXT("At %s, on the shoulder by the pull-off%s: bare prints, broad as my hand and short, the toes splayed, pressed deep for something that size. Two and three together, and the brush broken low where they went in."),*Clock,bDay?TEXT(""):TEXT(", by the lamp"));
}
FString FS47Haulroad::HairRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, at the reflector post by the pull-off: a tuft of coarse dark hair caught on the bolt at knee height, stiff as a brush and smelling of wet dog."),*Clock);
}
FString FS47Haulroad::TrailRecord(const FString& Clock,const FString& Way,bool bDay)
{
 return FString::Printf(TEXT("At %s, out from the pull-off%s: their prints go off together across the flat, %s, straight as a string, toward the washes past the line shack. I followed them as far as I could see them."),*Clock,bDay?TEXT(""):TEXT(" with the lamp"),*Way);
}
FString FS47Haulroad::DenRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, in the dry wash out past the line shack: three holes in the cut bank, low and wide as a bucket, the dirt fanned out under them, and bare broad prints going in. None coming out. Coarse dark hair on the lip of one."),*Clock);
}
FString FS47Haulroad::LiftRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, at the pull-off: I kept still and one came right up to me. It took hold of my trouser leg with both hands and lifted, and my boots came off the ground. Then it let go, I went down, and they were gone into the dark."),*Clock);
}
FString FS47Haulroad::LungeRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, at the pull-off: I went for one of them. It got hold of me instead and heaved me up off my feet like a sack of feed, and dropped me. Nothing broken. They were gone before I was up."),*Clock);
}
FString FS47Haulroad::TapeRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, the field recorder running in the cab: on the tape, the CB's dead keying, short presses in fives and sixes, and under them something like breath through a nose. I did not hear that in the cab."),*Clock);
}

double FS47Haulroad::MoveNearFor(double SeenK){return S47Sneak::ScenNearM(NearMoveM,SeenK);}
double FS47Haulroad::ScareFor(double SeenK){return S47Sneak::ScenNearM(ScareM,SeenK);}

bool FS47Haulroad::SelfTest(TArray<FString>& Lines)
{
 using namespace S47HaulroadLocal;
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s haulroad: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 const FVector2D Place(18,2650),Den(750,1100);
 // Their nights: only 36 to 46 (after the month), about NightShare of them, one of 36 to 38 always; the hours 22:00 to 03:00 (and with
 // s47.scen.EarlyJN 1 their few of week four: both modes are asked).
 {
  bool bWindow=true,bEarly=true,bCount=true,bBoth=true;int32 Theirs=0,Open=0;
  for(int32 Seed=1;Seed<=200;++Seed)
  {
   bool bOne=false;
   for(int32 N=1;N<=60;++N)
   {
    const bool T=TheirNight(Seed,N,false),Te=TheirNight(Seed,N,true),bWeek4=N>=22&&N<=30;bWindow&=!T||(N>=36&&N<=46);
    if(N>=36&&N<=46){++Open;Theirs+=T;}
    if(N>=36&&N<=38)bOne|=T;
    const int32 C=CountFor(Seed,N);bCount&=C>=2&&C<=3;
    // SCEN-JN-EARLY-20261122: both modes of s47.scen.EarlyJN (1: also S47EarlyJN's few of week four; 0: as before)
    bBoth&=Te==(bWeek4?S47EarlyJN::EarlyNight(ES47Jn::Haulroad,Seed,N):T)&&TheirNight(Seed,N)==TheirNight(Seed,N,S47EarlyJN::Early())
     &&NightOpen(N,false)==(N>=36&&N<=46)&&NightOpen(N,true)==(bWeek4||(N>=36&&N<=46));
   }
   bEarly&=bOne;
  }
  const float Share=float(Theirs)/Open;
  bool bHours=true;for(double H=19;H<32;H+=.05)bHours&=HourOpen(H)==(H>=22&&H<27);
  Check(bWindow&&bEarly&&bCount&&bHours&&Share>.38f&&Share<.65f,FString::Printf(TEXT("their nights after the month only from 36 to 46 (%.0f%% of them), one of 36 to 38 always, two or three of them; from 22:00 to 03:00"),Share*100));
  Check(bBoth,TEXT("s47.scen.EarlyJN 1: also their few of week four (S47EarlyJN's), the nights after the month the same; 0: from 36 to 46 only, as before"));
 }
 // The spots: on the pull-off's side of the blacktop, between its edge and the pull-off, apart, in a truck's lights from 60 m up the road.
 {
  bool bSide=true,bApart=true,bLit=true;
  for(int32 Seed=1;Seed<=50;++Seed)for(int32 N=36;N<=46;++N)
  {
   FVector2D S[MaxFigures];
   for(int32 I=0;I<MaxFigures;++I){S[I]=SpotFor(Seed,N,I,Place);bSide&=S[I].X>4&&S[I].X<14;
    const FVector2D Truck(-1.8,S[I].Y-60);const double Deg=FMath::RadiansToDegrees(FMath::Atan2(FMath::Abs(S[I].X-Truck.X),S[I].Y-Truck.Y));bLit&=Deg<20;}
   for(int32 I=0;I<MaxFigures;++I)for(int32 J=I+1;J<MaxFigures;++J)bApart&=Dist(S[I],S[J])>2.5;
  }
  Check(bSide&&bApart&&bLit,TEXT("they stand on the shoulder between the blacktop and the pull-off, apart, in the lights' throw of a truck 60 m up the road"));
 }
 const auto Base=[&](int32 Night,double Hour){FIn In;In.Seed=7;In.Night=Night;In.Hour=Hour;In.bLive=true;In.bForced=true;In.bWhere=true;In.Player=Place+FVector2D(-2,-20);In.Place=Place;In.Den=Den;In.bOutside=true;return In;};
 const auto Run=[](FS47Haulroad& H,FIn& In,double Seconds,TFunctionRef<void(const FOut&)> Each){for(double T=0;T<Seconds;T+=.05)Each(H.Step(.05,In));};
 const auto Nearest=[](const FS47Haulroad& H,const FVector2D& At){double M=1e9;for(int32 I=0;I<H.Count();++I)if(H.Up(I))M=FMath::Min(M,Dist(At,H.Pos(I)));return M;};
 // Nothing outside their nights, their hours, a live game; never indoors or with the ground held; they come only near the place.
 {
  bool bNone=true;
  for(int32 N=30;N<=50;++N)for(const double H:{21.,21.9,22.,24.,26.9,27.1,29.})
  {
   FS47Haulroad X;FIn In=Base(N,H);In.bForced=false;In.Seed=11;int32 A=0;Run(X,In,.5,[&A](const FOut& O){A+=O.bAppear;});
   bNone&=(A>0)==(TheirNight(11,N)&&H>=22&&H<27);
  }
  FS47Haulroad L;FIn I1=Base(36,23);I1.bLive=false;int32 A1=0;Run(L,I1,.5,[&A1](const FOut& O){A1+=O.bAppear;});
  FS47Haulroad G;FIn I2=Base(36,23);I2.bGroundFree=false;int32 A2=0;Run(G,I2,.5,[&A2](const FOut& O){A2+=O.bAppear;});
  FS47Haulroad D;FIn I3=Base(36,23);I3.bOutside=false;int32 A3=0;Run(D,I3,.5,[&A3](const FOut& O){A3+=O.bAppear;});
  FS47Haulroad F;FIn I4=Base(36,23);I4.Player=Place+FVector2D(0,-ComeM-20);int32 A4=0;Run(F,I4,.5,[&A4](const FOut& O){A4+=O.bAppear;});
  Check(bNone&&A1==0&&A2==0&&A3==0&&A4==0&&L.Phase()==EPhase::Off,TEXT("only on their nights from 22:00 to 03:00, in a live game, out of doors, with the ground free and the player near the place"));
 }
 // The way there: the CB keys louder nearer, the engine quits once at speed, the jackrabbits once; the recorder keeps the keying once.
 {
  FS47Haulroad H;FIn In=Base(36,23);In.bInTruck=true;In.TruckMps=22;In.bCbNear=true;In.bRecording=true;
  double CbFar=0,CbNear=0;int32 Stalls=0,Flees=0,Tapes=0;
  In.Player=Place+FVector2D(-2,-600);Run(H,In,.2,[&CbFar](const FOut& O){CbFar=FMath::Max(CbFar,O.Cb);});
  for(double Z=-600;Z<-ComeM-5;Z+=1.1){In.Player=Place+FVector2D(-2,Z);const FOut O=H.Step(.05,In);CbNear=FMath::Max(CbNear,O.Cb);Stalls+=O.bStall;Flees+=O.bFlee;Tapes+=O.bTape;}
  const EPhase Near=H.Phase();
  In.Player=Place+FVector2D(-2,-CbM-50);const double Off=H.Step(.05,In).Cb;
  Check(CbFar>0&&CbNear>CbFar+.3&&Off==0&&Stalls==1&&Flees==1&&Tapes==1&&H.TapeNight()==36&&Near==EPhase::Omen,
   FString::Printf(TEXT("on the way: the CB keys by itself (%.2f far, %.2f near, none past %.0f m), the engine quits once, the jackrabbits once, the tape keeps it once"),CbFar,CbNear,CbM));
 }
 // They feel movement: still, they come back out nearer; moving near, they run for the brush; going at one, they all run.
 {
  FS47Haulroad H;FIn In=Base(36,23);int32 Appears=0;
  Run(H,In,.1,[&Appears](const FOut& O){Appears+=O.bAppear;});
  const double First=Nearest(H,In.Player);
  Run(H,In,8,[](const FOut&){});
  const double Later=Nearest(H,In.Player);
  // A walk off from them (not at them): to cover.
  int32 Hides=0;for(int32 I=0;I<30;++I){In.Player+=FVector2D(0,-.1);Hides+=H.Step(.05,In).bHide;}
  int32 Hidden=0;Run(H,In,1.5,[](const FOut&){});for(int32 I=0;I<H.Count();++I)Hidden+=H.InCover(I);
  // Still again: back out of the brush.
  int32 Outs=0;Run(H,In,StillSeconds+3,[&Outs](const FOut& O){Outs+=O.bComeOut;});
  // At one: they all run, and the prints go off toward the wash.
  int32 Bolts=0;EEnd End=EEnd::None;
  for(int32 I=0;I<120&&End==EEnd::None;++I)
  {
   double M=1e9;FVector2D To=In.Player;for(int32 K=0;K<H.Count();++K)if((H.Up(K)||H.InCover(K))&&Dist(In.Player,H.Pos(K))<M){M=Dist(In.Player,H.Pos(K));To=H.Pos(K);}
   In.Player=Toward(In.Player,To,.1);const FOut O=H.Step(.05,In);Bolts+=O.bBolt;if(O.End!=EEnd::None)End=O.End;
  }
  const double TrailAz=Az(H.TrailStart(),Den),Want=Az(Place,Den);
  Check(Appears==1&&H.Count()>=2&&Later<First-3&&Later>=HoldM-.1&&Hides>=1&&Hidden>=1&&Outs>=1&&Bolts==1&&End==EEnd::Bolted&&H.LastEnd()==EEnd::Bolted&&H.BoltScared()&&H.TrailNight()==36&&FMath::Abs(TrailAz-Want)<20&&H.Phase()==EPhase::Done,
   FString::Printf(TEXT("kept still they come nearer (%.1f -> %.1f m, never within %.0f without the room), moved near they run for the brush, back out when still; at one, all run toward the wash"),First,Later,HoldM));
  // Once a night: not again tonight; again another night.
  FIn Next=Base(36,23.5);int32 Again=0;Run(H,Next,1,[&Again](const FOut& O){Again+=O.bAppear;});
  FIn Other=Base(37,23);int32 Other1=0;Run(H,Other,.2,[&Other1](const FOut& O){Other1+=O.bAppear;});
  Check(Again==0&&Other1==1&&H.Met()==2&&H.FirstMet()==36,TEXT("one meeting a night; another night they come again"));
 }
 // SCEN-SNEAK-20261201 (s47.scen.Sneak): a slow walk off some 28 m from the nearest sends them for the brush standing (or with the rule
 // off), not crouched with the lamp off (felt from 24 m, not 40); lit, as standing.
 {
  const auto HidesAt=[&](double Lowness,bool bLamp,bool bRule)->int32
  {
   FS47Haulroad H;FIn In=Base(36,23);Run(H,In,8,[](const FOut&){});
   FVector2D NearAt=In.Player;double M=1e9;for(int32 K=0;K<H.Count();++K)if(H.Up(K)&&Dist(In.Player,H.Pos(K))<M){M=Dist(In.Player,H.Pos(K));NearAt=H.Pos(K);}
   const FVector2D Away=DirOf(NearAt,In.Player,FVector2D(0,-1));
   double Out=28.;while(Out<36.&&Nearest(H,NearAt+Away*Out)<28.)Out+=1.; // some 28 m from every one of them, well inside NearMoveM
   In.Player=NearAt+Away*Out;In.Lowness=Lowness;In.bLampLit=bLamp;In.bSneak=bRule;H.Step(.05,In); // the place jumps: no movement
   int32 Hides=0;for(int32 I=0;I<30;++I){In.Player+=Away*(.95*.05);Hides+=H.Step(.05,In).bHide;}
   return Hides;
  };
  const double Low=S47Sneak::ScenSeen(1,false,.95,true);
  Check(MoveNearFor(1.)==NearMoveM&&ScareFor(1.)==ScareM&&MoveNearFor(Low)<30&&MoveNearFor(Low)>ScareM&&ScareFor(Low)<ScareM
   &&HidesAt(0,false,true)>=1&&HidesAt(1,false,false)>=1&&HidesAt(1,true,true)>=1&&HidesAt(1,false,true)==0,
   FString::Printf(TEXT("SCEN-SNEAK: they feel a creeping body from %.0f m crouched with the lamp off (%.0f standing, lit or s47.scen.Sneak 0), all run when come at from %.0f m (%.0f)"),MoveNearFor(Low),NearMoveM,ScareFor(Low),ScareM));
 }
 // Without the night's room for a danger nobody comes within HoldM; with it the boldest comes to the leg and lifts, then they run.
 {
  FS47Haulroad H;FIn In=Base(36,23);Run(H,In,30,[](const FOut&){});
  const double Kept=Nearest(H,In.Player);
  int32 Grabs=0;Run(H,In,5,[&Grabs](const FOut& O){Grabs+=O.bGrab;});
  FS47Haulroad R;FIn Ir=Base(36,23);Ir.bDangerOk=true;int32 G=0,LetGo=0;double MaxLift=0;bool bHeldSeen=false;EEnd End=EEnd::None;
  for(double T=0;T<40&&End==EEnd::None;T+=.05){const FOut O=R.Step(.05,Ir);G+=O.bGrab;LetGo+=O.bLetGo;MaxLift=FMath::Max(MaxLift,R.LiftK());bHeldSeen|=R.Held();if(O.End!=EEnd::None)End=O.End;}
  Check(Kept>=HoldM-.1&&Grabs==0&&G==1&&LetGo==1&&MaxLift>.99&&bHeldSeen&&End==EEnd::Lifted&&R.LiftNight()==36&&!R.Held(),
   FString::Printf(TEXT("without the room they keep %.1f m off and never take hold; with it the boldest takes the leg and lifts (up, held, down), then they run"),Kept));
 }
 // Provoked and the gate open, the lift does not let go: the taking (asked only while wanted); the gate shut, it is the lift.
 {
  FS47Haulroad H;FIn In=Base(36,23);In.bDangerOk=true;In.bProvoked=true;bool bWanted=false;int32 Takes=0,Grabs=0;
  for(double T=0;T<40&&Takes==0&&Grabs==0;T+=.05){In.bTakeOk=H.TakeWanted();bWanted|=H.TakeWanted();const FOut O=H.Step(.05,In);Takes+=O.bTake;Grabs+=O.bGrab;}
  FS47Haulroad S;FIn Is=Base(36,23);Is.bDangerOk=true;Is.bProvoked=true;Is.bTakeOk=false;int32 T2=0,G2=0;
  for(double T=0;T<40&&T2==0&&G2==0;T+=.05){const FOut O=S.Step(.05,Is);T2+=O.bTake;G2+=O.bGrab;}
  Check(bWanted&&Takes==1&&Grabs==0&&H.TakenNight()==36&&H.Phase()==EPhase::Done&&T2==0&&G2==1,TEXT("provoked with the gate open the lift does not let go (a taking, through the gate only); with it shut it is the lift"));
 }
 // Going for one within reach (with the room): it heaves the player up and drops him; without the room they run before he is near.
 {
  FS47Haulroad H;FIn In=Base(36,23);In.bDangerOk=true;
  // Kept still until the boldest is coming in within reach, then a step at it.
  for(double T=0;T<40;T+=.05){H.Step(.05,In);if(H.Up(0)&&Dist(In.Player,H.Pos(0))<=2.4)break;}
  int32 Lunges=0,Grabs=0;EEnd End=EEnd::None;
  for(int32 I=0;I<200&&End==EEnd::None;++I){const FVector2D To=H.Pos(0);In.Player=Toward(In.Player,To,.09);const FOut O=H.Step(.05,In);Lunges+=O.bLunge;Grabs+=O.bGrab;if(O.End!=EEnd::None)End=O.End;}
  Check(Lunges==1&&Grabs==0&&End==EEnd::Lunged&&H.LungeNight()==36,TEXT("going for one within reach (with the night's room): it heaves the player up and drops him, and they run"));
  FS47Haulroad F;FIn If=Base(36,23);If.bDangerOk=true;Run(F,If,.2,[](const FOut&){});
  // (straight at the boldest from 20 m, at a walk: they run before reach)
  int32 L2=0,B2=0;for(int32 I=0;I<400&&B2==0&&L2==0;++I){If.Player=Toward(If.Player,F.Pos(0),.1);const FOut O=F.Step(.05,If);L2+=O.bLunge;B2+=O.bBolt;}
  Check(L2==0&&B2==1,TEXT("walking straight at one from out of reach: they all run before he is near"));
  // (SCEN-N-FIX4-20261122, d175 stage 6) Out of the cab, the boldest holding its ground where it stood, the player beside it within reach
  // and the room open: walked at, it did not come up of itself, so it is the walk at them: they all run, nobody heaved up, no danger.
  FS47Haulroad W;FIn Iw=Base(36,23);Iw.bDangerOk=true;Iw.bInTruck=true;Run(W,Iw,.2,[](const FOut&){});
  Iw.bInTruck=false;W.Step(.05,Iw);
  const FVector2D Bold=W.Pos(0);Iw.Player=Bold+DirOf(Bold,Iw.Player,FVector2D(-1,0))*2.5;W.Step(.05,Iw);
  int32 L3=0,B3=0,G3=0;EEnd E3=EEnd::None;
  for(int32 I=0;I<200&&E3==EEnd::None;++I){Iw.Player=Toward(Iw.Player,W.Pos(0),.1);const FOut O=W.Step(.05,Iw);L3+=O.bLunge;B3+=O.bBolt;G3+=O.bGrab;if(O.End!=EEnd::None)E3=O.End;}
  Check(L3==0&&G3==0&&B3==1&&E3==EEnd::Bolted&&W.BoltScared()&&W.LungeNight()==0&&W.LiftNight()==0,
   TEXT("walked at the boldest where it held its ground, from within reach with the night's room: a walk at them, they all run (not the lunge)"));
 }
 // In the cab, stopped: the boldest gets up on the hood, once; the truck rolling puts it off and they all run.
 {
  FS47Haulroad H;FIn In=Base(36,23);In.bInTruck=true;In.TruckMps=0;In.bHood=true;In.Hood=In.Player+FVector2D(0,2.6);
  int32 Ups=0,Offs=0;Run(H,In,60,[&Ups,&Offs](const FOut& O){Ups+=O.bHoodUp;Offs+=O.bHoodOff;});
  const bool bAfter=H.HoodNight()==36&&Ups==1&&Offs==1;
  FS47Haulroad R;FIn Ir=In;bool bOn=false;int32 Bolts=0;
  for(double T=0;T<60&&!bOn;T+=.05){R.Step(.05,Ir);bOn=R.Phase()==EPhase::Hood&&R.OnHood(0);}
  Ir.TruckMps=3;int32 Off2=0;for(int32 I=0;I<20;++I){const FOut O=R.Step(.05,Ir);Off2+=O.bHoodOff;Bolts+=O.bBolt;}
  Check(bAfter&&bOn&&Off2==1&&Bolts==1&&!R.BoltScared()&&H.Phase()!=EPhase::Lift&&R.LiftNight()==0,TEXT("in the cab, stopped, the boldest gets up on the hood once and off again; the truck rolling puts it off and they run; nothing takes hold in the cab"));
  // (review 22 Nov) Left waiting in the cab after the hood they go of themselves: they ran, but not from the player (the game test's walk
  // at them asks for BoltScared, so that this end never passes for it).
  Run(H,In,MeetMax+BoltSeconds+1,[](const FOut&){});
  Check(H.Phase()==EPhase::Done&&H.LastEnd()==EEnd::Bolted&&!H.BoltScared()&&H.TrailNight()==36,TEXT("waited out after the hood they go of themselves: the end kept (they ran) and that it was not the player who sent them"));
 }
 // Out of the cab in the middle of it: the others run for the brush, the boldest holds its ground; the lamp on it close is its face.
 {
  FS47Haulroad H;FIn In=Base(36,23);In.bInTruck=true;Run(H,In,6,[](const FOut&){});
  In.bInTruck=false;int32 Hides=0;Hides+=H.Step(.05,In).bHide;Run(H,In,1.2,[](const FOut&){});
  const bool bBoldOut=H.Up(0);int32 Covered=0;for(int32 I=1;I<H.Count();++I)Covered+=H.InCover(I);
  In.LitFig=0;int32 Face=-1,Hide2=0;Run(H,In,LampHold+.4,[&Face,&Hide2](const FOut& O){if(O.Face>=0)Face=O.Face;Hide2+=O.bHide;});
  Check(Hides>=1&&bBoldOut&&Covered==H.Count()-1&&Face==0&&H.FaceNight()==36&&Hide2>=1,TEXT("out of the cab: the others run for the brush, the boldest stays; the lamp on it is its face, and held on it, it goes too"));
 }
 // The player leaving: they are gone, and their prints go off from where they were. Off hours: it stops where it is.
 {
  FS47Haulroad H;FIn In=Base(36,23);Run(H,In,.2,[](const FOut&){});
  In.Player=Place+FVector2D(0,-LeaveM-10);EEnd End=EEnd::None;Run(H,In,.2,[&End](const FOut& O){if(O.End!=EEnd::None)End=O.End;});
  FS47Haulroad L;FIn Il=Base(36,26.9);Run(L,Il,.2,[](const FOut&){});Il.Hour=27.05;EEnd E2=EEnd::None;Run(L,Il,.1,[&E2](const FOut& O){if(O.End!=EEnd::None)E2=O.End;});
  Check(End==EEnd::Left&&H.TrailNight()==36&&E2==EEnd::Ground&&!L.Active(),TEXT("the player leaving, they are gone (their prints go off from there); at three it stops where it is"));
 }
 // (review 22 Nov) Saved in the middle of a meeting (the lift: the autosave at the sight of them, or as it lets go): after a Continue that
 // night's meeting is over, never begun a second time (no second danger from one meeting); their prints lead off from where they stood.
 {
  FS47Haulroad H;FIn In=Base(38,23);In.bDangerOk=true;bool bLifted=false;
  for(double T=0;T<40&&!bLifted;T+=.05)bLifted=H.Step(.05,In).bGrab;
  const bool bOpen=H.Active()&&H.DoneNight()!=38;
  FS47Haulroad L;L.Load(S47J::Read(S47J::Write(H.Save())));
  int32 Again=0;Run(L,In,2,[&Again](const FOut& O){Again+=O.bAppear;});
  Check(bLifted&&bOpen&&Again==0&&L.Phase()==EPhase::Done&&L.DoneNight()==38&&L.Met()==1&&L.LiftNight()==38&&L.TrailNight()==38&&Dist(L.TrailStart(),H.StoodAt(0))<.01,
   TEXT("saved in the middle of a meeting: after a Continue that night's meeting is over and not begun again; their prints lead off from where they stood"));
 }
 // The leavings until the next evening, the trail toward the den, the bearing; all of it kept across a Continue.
 {
  FS47Haulroad H;FIn In=Base(38,23);Run(H,In,.2,[](const FOut&){});In.Player=Place+FVector2D(0,-LeaveM-10);Run(H,In,.1,[](const FOut&){});
  H.PrintsFound=38;H.TipHeard(36);
  FS47Haulroad L;L.Load(S47J::Read(S47J::Write(H.Save())));
  const double Morning=38*86400.+9*3600.,Evening=38*86400.+20.5*3600.;
  bool bTrail=true;for(int32 I=0;I<TrailPrints;++I){double Yaw=0;const FVector2D Pt=TrailPoint(L.TrailStart(),Den,I,&Yaw);bTrail&=Dist(Pt,L.TrailStart())<TrailM+1.5&&FMath::IsFinite(Yaw);}
  const FVector2D End=TrailPoint(L.TrailStart(),Den,TrailPrints-1);
  Check(L.StoodNow(Morning)&&L.TrailNow(Morning)&&!L.StoodNow(Evening)&&!L.TrailNow(Evening)&&L.Stood()==H.Stood()&&Dist(L.StoodAt(0),H.StoodAt(0))<.01&&L.PrintsFound==38&&L.TipNight()==36&&L.DenThere()
   &&bTrail&&Dist(End,Den)<Dist(L.TrailStart(),Den)-TrailM*.8&&L.DoneNight()==38,
   TEXT("their prints and the trail stay until the next evening, the trail toward the wash, the den once they have been met; all of it kept across a Continue"));
  Check(FMath::IsNearlyEqual(Az(FVector2D(0,0),FVector2D(0,-10)),0.,.01)&&FMath::IsNearlyEqual(Az(FVector2D(0,0),FVector2D(10,0)),90.,.01)&&FMath::IsNearlyEqual(Az(FVector2D(0,0),FVector2D(0,10)),180.,.01),TEXT("the map's bearing: north 0, east 90, south 180"));
 }
 // The words: when, where and what was seen; never what they are.
 {
  const FString C=TEXT("23:40");
  const FString All=TipLine()+TipPassed()+CbRecord(C)+EngineRecord(C)+AnimalsRecord(C)+SeenRecord(C,3,true)+SeenRecord(C,2,false)+FaceRecord(C)+HoodRecord(C)+HoodPrintsRecord(C,true)
   +PrintsRecord(C,false)+HairRecord(C)+TrailRecord(C,TEXT("north-east"),false)+DenRecord(C)+LiftRecord(C)+LungeRecord(C)+TapeRecord(C);
  Check(Plain(All)&&SeenRecord(C,3,true).Contains(TEXT("three"))&&!PrintsRecord(C,true).Contains(TEXT("lamp")),TEXT("the records say when, where and what was there to see, and name nothing"));
 }
 return OK;
}
