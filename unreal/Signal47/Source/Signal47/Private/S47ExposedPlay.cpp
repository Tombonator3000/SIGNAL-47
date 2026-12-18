#include "S47Happenings.h"
#include "S47AlienKinds.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47Dossier.h"
#include "S47EventPlaces.h"
#include "S47Exposed.h"
#include "S47FieldRadio.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Glimpses.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightLog.h"
#include "S47Rhythm.h"
#include "S47Seen.h"
#include "S47Sneak.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47Tape.h"
#include "S47Truck.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WeekCase.h"
#include "S47WeekCasePost.h"
#include "S47World.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Exposed,Log,All);

// SCEN-CE5-20261121 (S47Exposed.h): scenario H and the exposed night in the world. What FS47Ce5Lights and FS47Exposed say is drawn
// with what the happenings have: Tom's Cosmic figure (glimpse_cosmic, its own light and stars), the tall one's and the shadow's bodies
// (glimpse_tall, glimpse_shadow: the camera claims them as strange.tallfigure and strange.shadow), the eyes at the window, the cows, the
// truck's own headlights, SARO's dishes, the walkie and the radio's beeps, and small drawn things of its own (S47Happenings.cpp: the
// lights over it, a bulb, the cattle's ring, the prints, the ring in the dust, a cold light behind a roof).
namespace S47Hap
{
 FString ClockText(double Clock);
 double HourOf(double Clock);
}
namespace S47HapTiers{bool WindowSpot(const US47Main* M,const FVector& Feet,const FVector& Fwd,FVector& Out,FVector2D& Pane);}
namespace S47ExPlay
{
 const TCHAR* const Body=TEXT("glimpse_cosmic");
 const TCHAR* const Glow=TEXT("ex_glow");
 const TCHAR* const Tall=TEXT("glimpse_tall");
 const TCHAR* const Shadow=TEXT("glimpse_shadow");
 const TCHAR* const Kinds[]={TEXT("ex_lamp"),TEXT("ex_cattle"),TEXT("ex_prints"),TEXT("ex_ring"),TEXT("ex_back"),TEXT("eyes"),TEXT("tracks")};
 FString Key(const TCHAR* What,int32 Night){return FString::Printf(TEXT("%s_d%d"),What,Night);}
 // A pattern of N flashes (on .35 s, off .45 s), Rounds times with 1.4 s dark between: 1 lit, 0 dark, 2 over. T<0: dark.
 int32 Blink(double T,int32 N,int32 Rounds)
 {
  if(T<0)return 0;
  const double Len=N*.8+1.4;const int32 R=int32(T/Len);
  if(R>=Rounds)return 2;
  const double In=T-R*Len;if(In>=N*.8)return 0;
  return FMath::Fmod(In,.8)<.35?1:0;
 }
 double Flat(const FVector& A,const FVector& B){return FVector2D::Distance(FVector2D(A.X,A.Z),FVector2D(B.X,B.Z));}
 // Degrees between the view's forward and the way to At, across the ground and up.
 double OffDeg(const FS47Cam& Cam,const FVector& At)
 {
  return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Cam.Forward.GetSafeNormal(),(At-Cam.Pos).GetSafeNormal()),-1.,1.)));
 }
 // The view's forward across the ground, turned Deg degrees about up (three's: y up).
 FVector Ahead(const FS47Cam& Cam,double Deg)
 {
  FVector F(Cam.Forward.X,0,Cam.Forward.Z);if(F.SizeSquared()<1e-6)F=FVector(0,0,-1);F.Normalize();
  return S47Three::Euler(0,FMath::DegreesToRadians(Deg),0).RotateVector(F);
 }
 double Facing(const FVector& From,const FVector& To){return FMath::Atan2(To.X-From.X,To.Z-From.Z);}
}

// ---------------------------------------------------------------- scenario H
FString FS47Happenings::Ce5Place() const
{
 if(!Ce5DevPlace.IsEmpty())return Ce5DevPlace;
 return M&&M->Freeform?FS47Ce5Lights::PlaceFor(M->Freeform->Seed()):FString(FS47Ce5Lights::Places[0]);
}
bool FS47Happenings::Ce5PlaceAt(double& OutX,double& OutZ) const
{
 if(!M||!M->Freeform||!M->Freeform->EventPlaces)return false;
 const FS47EventPlace* Pl=M->Freeform->EventPlaces->Find(Ce5Place());if(!Pl)return false;
 OutX=Pl->X;OutZ=Pl->Z;return true;
}
bool FS47Happenings::Ce5Figure(double& OutX,double& OutZ) const
{
 if(!Ce5L.Up())return false;
 OutX=Ce5AtX;OutZ=Ce5AtZ;return true;
}
bool FS47Happenings::ExposedNow() const
{
 if(!M||!M->Freeform||!FS47Exposed::Enabled()||ExN.Night()<=0)return false;
 return ExN.On(ExN.Night(),24.+(M->Freeform->Clock()-ExN.Night()*86400.)/3600.);
}
double FS47Happenings::ExposedShownFor() const{return ExPhase>0&&M?M->T-ExT:0.;}

void FS47Happenings::StepCe5(double Dt)
{
 using namespace S47ExPlay;
 auto* F=M->Freeform.Get();
 if(!F||!F->EventPlaces||!M->World||!M->Web||!M->Night)return;
 double PlX=0,PlZ=0;if(!Ce5PlaceAt(PlX,PlZ))return;
 const FString PlaceId=Ce5Place();
 const double Clock=F->Clock(),H=NightHour(Clock);
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 FS47Ce5Lights::FIn In;In.Seed=F->Seed();In.Night=Night;In.Hour=H;In.bForced=bCe5Test;
 In.bLive=bCe5Test||(F->RulesLive()&&!F->InTutorial());
 double Px=0,Pz=0;const bool bWhere=PlayerRoad(Px,Pz);
 const FVector2D Player(Px,Pz),Place(PlX,PlZ);
 In.PlaceM=bWhere?FVector2D::Distance(Player,Place):1e9;
 In.FigureM=bWhere&&Ce5L.Up()?FVector2D::Distance(Player,FVector2D(Ce5AtX,Ce5AtZ)):1e9;
 In.bOutside=bWhere&&(Driving()||(Outdoors()&&!FS47FieldRadio::InSaroBuilding(M)));
 In.bGroundFree=Now.Id.IsEmpty()&&!FS47WeekCase::HoldsFarm(M)&&!FS47WeekCasePost::HoldsPlace(M);
 // Where it stands: at the place the first time (the player farther than the standoff), else the standoff from the player on the
 // line to the place, one step nearer for each answer.
 const auto SpotFor=[&](int32 Answers)
 {
  const double S=FS47Ce5Lights::StandoffFor(Answers);const FVector2D To=Place-Player;const double D=To.Size();
  if(Answers<=0&&D>=S)return Place;
  return Player+(D>1?To/D:FVector2D(1,0))*S;
 };
 FVector FigAt=FVector::ZeroVector;const bool bFigAt=Ce5L.Up()&&WorldOf(Ce5AtX,Ce5AtZ,FigAt);
 In.bSeen=bFigAt&&FindProp(Body)&&SeenLit(FigAt+FVector(0,1.4,0),FS47Ce5Lights::SeenM,30,LitOwn,Body);
 In.bRecording=F->Tape&&F->Tape->Recording();
 // SCEN-SNEAK-20261201 (s47.scen.Sneak): on foot, how plainly it makes out the body (FS47Ce5Lights::NearFor). A crouched walker cannot
 // run (AS47Walker stands up first), so its pace is a creep.
 if(bWhere&&!Driving()&&M->Player)In.SeenK=S47Sneak::ScenSeen(M->Player->Sneak(),M->Night->Flashlight&&M->Night->Flashlight->bOn&&!M->Night->Flashlight->Dead(),0.,S47Sneak::ScenOn());
 // The flashlight's pattern while it stands (the truck's spotlight too, aimed at it, and the headlights blinked at it from the cab:
 // HEADLIGHT-BLINK-20261122): the same count as the lights over the dishes.
 const FS47Truck* Driven=Driving()&&M->World?M->World->CabTruck():nullptr;
 In.Flashes=S47CloseEncounter::SignalStep(Ce5Signal,M->Night->Flashlight&&M->Night->Flashlight->bOn&&!M->Night->Flashlight->Dead(),F->TruckLamp.Get(),FigAt,Ce5L.Up()&&bFigAt&&In.bSeen,M->T,S47CloseEncounter::HeadBlinkOf(Driven,FigAt));
 const FS47Ce5Lights::EPhase Was=Ce5L.Phase();
 const FS47Ce5Lights::FOut O=Ce5L.Step(Dt,In);
 if(Ce5L.Phase()!=Was)
  UE_LOG(LogS47Exposed,Display,TEXT("S47: ce5 lights phase %s -> %s, night %d %s, at %s, the player %.0f m from it"),FS47Ce5Lights::PhaseName(Was),FS47Ce5Lights::PhaseName(Ce5L.Phase()),Night,*S47Hap::ClockText(Clock),*PlaceId,In.PlaceM);
 if(O.bAppear)
 {
  const FVector2D Spot=SpotFor(0);Ce5AtX=Spot.X;Ce5AtZ=Spot.Y;
  UE_LOG(LogS47Exposed,Display,TEXT("S47: ce5 lights: it stands at %.0f %.0f, %.0f m from the player%s"),Ce5AtX,Ce5AtZ,FVector2D::Distance(Player,Spot),Prop(Body)?TEXT(""):TEXT(" (no body in this build: nothing is drawn)"));
 }
 if(O.Answer>0)
 {
  const FVector2D Spot=SpotFor(Ce5L.Answers());Ce5AtX=Spot.X;Ce5AtZ=Spot.Y;
  Ce5Blink=O.Answer*2;Ce5BlinkNext=M->T+1.;
  UE_LOG(LogS47Exposed,Display,TEXT("S47: ce5 lights: the lamp flashed %d times, flashed back %d; it comes a step nearer (%.0f m)%s"),O.Answer,O.Answer,FVector2D::Distance(Player,Spot),O.bFirstAnswer?TEXT(", tonight's first answer"):TEXT(""));
  if(O.bFirstAnswer)
  {
   const bool bPaid=F->AnswerLights(O.Answer,FS47Ce5Lights::PlaceWords(PlaceId),true);
   UE_LOG(LogS47Exposed,Display,TEXT("S47: ce5 lights: the night's CE-5 %s"),bPaid?TEXT("kept (lights_back)"):TEXT("not kept again (tonight's try was used already)"));
   StartExposed(O.Answer,FS47Ce5Lights::PlaceWords(PlaceId));
  }
 }
 // Drawn: the body in its own light, turned to the player, its three lights over it (dark and bright while it answers).
 FProp* P=FindProp(Body);if(!P&&Ce5L.Up())P=Prop(Body);
 FProp* G=FindProp(Glow);if(!G&&Ce5L.Up())G=Prop(Glow);
 if(Ce5L.Up()&&Now.Id.IsEmpty()&&WorldOf(Ce5AtX,Ce5AtZ,FigAt))
 {
  const double Yaw=Facing(FigAt,PlayerAt());
  if(P){PoseProp(*P,FigAt,Yaw);ShowProp(*P,true);}
  bool bLit=true;
  if(Ce5Blink>0){if(M->T>=Ce5BlinkNext){--Ce5Blink;Ce5BlinkNext=M->T+(Ce5Blink%2?.45:.35);}bLit=Ce5Blink%2==0;}
  if(G){PoseProp(*G,FigAt+FVector(0,2.9,0),Yaw);ShowProp(*G,bLit);}
  bCe5Shown=true;
 }
 else if(bCe5Shown){bCe5Shown=false;if(P)ShowProp(*P,false);if(G)ShowProp(*G,false);Ce5Blink=0;}
 // The pips in groups that count, on the walkie and the radio, while it stands.
 if(O.bPip&&M->Audio)
 {
  static const int32 Groups[]={2,3,5};const int32 N=Groups[Ce5Pip++%3];
  for(int32 I=0;I<N;++I)M->Audio->Beep(1480.f,.05f,.045f,.18f*I,TEXT("sine"));
 }
 if(O.bSeenNow)
 {
  const FString K=Key(TEXT("ce5_seen"),Night);
  if(!F->HasFinding(K))F->RecordEvidence(K,FS47Ce5Lights::SeenRecord(PlaceId,S47Hap::ClockText(Clock),In.FigureM));
  F->TagEvidence(K,S47Dossier::EKind::Shining,S47Dossier::EType::Shape,Night);
  Deed(FString::Printf(TEXT("You saw a light standing out by %s."),*FS47Ce5Lights::PlaceWords(PlaceId)));
  M->RequestAutosave();
 }
 if(O.bTape)
 {
  const FString K=Key(TEXT("ce5_tape"),Night);
  F->RecordEvidence(K,FS47Ce5Lights::TapeRecord(S47Hap::ClockText(Clock)));
  F->TagEvidence(K,S47Dossier::EKind::Shining,S47Dossier::EType::Tape,Night);
  M->RequestAutosave();
 }
 if(O.Gone!=FS47Ce5Lights::EGone::None)
 {
  UE_LOG(LogS47Exposed,Display,TEXT("S47: ce5 lights gone (%s), night %d %s"),FS47Ce5Lights::GoneName(O.Gone),Night,*S47Hap::ClockText(Clock));
  if((O.Gone==FS47Ce5Lights::EGone::Stared||O.Gone==FS47Ce5Lights::EGone::Approached||O.Gone==FS47Ce5Lights::EGone::Left)&&!F->HasFinding(Key(TEXT("ce5_out"),Night)))
   F->RecordEvidence(Key(TEXT("ce5_out"),Night),FS47Ce5Lights::OutRecord(S47Hap::ClockText(Clock),O.Gone));
 }
}

// ---------------------------------------------------------------- the exposed night
void FS47Happenings::StartExposed(int32 Pattern,const FString& Place)
{
 auto* F=M->Freeform.Get();
 if(!F||!FS47Exposed::Enabled())return;
 const double Clock=F->Clock();const int32 Night=FS47FreeformSession::NightOf(Clock);
 if(ExN.Tonight(Night))return;
 const int32 Kind=int32(FS47Attention::KindOfAlien(int32(S47AlienKinds::NightLean(F->Seed(),Night))));
 ExN.Start(Night,NightHour(Clock),Pattern,Kind);
 ExShown=ExPhase=0;bExCattle=bExPrints=bExMorning=false;ExDish=0;ExDishNext=M->T+4;ExNoteClock=M->T+45;
 const FString K=S47ExPlay::Key(TEXT("exposed"),Night);
 if(!F->HasFinding(K))F->RecordEvidence(K,FS47Exposed::PageText(S47Hap::ClockText(Clock),Place,ExN.Pattern()));
 if(!(M->FieldRadio.IsValid()&&M->FieldRadio->Owned()&&M->FieldRadio->Message(TEXT("DALE: ")+FString(FS47Exposed::DaleLine()))))
  Say(FString::Printf(TEXT("Dale, on the walkie: \"%s\""),FS47Exposed::DaleLine()),2,7);
 if(F->NightLog)F->NightLog->Note(FString::Printf(TEXT("%s: answered the lights with the lamp, %d times. They answered."),*S47Hap::ClockText(Clock),ExN.Pattern()));
 if(F->Attention)
 {
  const double Before=F->Attention->Score();
  F->Attention->Hold(FS47Exposed::AttentionFloor,FS47Attention::EKind(FMath::Clamp(Kind,0,int32(FS47Attention::EKind::Num))),Night*86400.+6*3600.);
  UE_LOG(LogS47Exposed,Display,TEXT("S47: exposed night %d from %s: pattern %d, kind %s, attention %.0f -> %.0f, held until 06:00"),Night,*S47Hap::ClockText(Clock),ExN.Pattern(),FS47Attention::KindName(FS47Attention::EKind(FMath::Clamp(Kind,0,4))),Before,F->Attention->Score());
 }
 M->RequestAutosave();
}
void FS47Happenings::ExposedBeeps(int32 Pattern,double After)
{
 if(!M||!M->Audio)return;
 const int32 N=FMath::Clamp(Pattern,2,6);
 for(int32 R=0;R<2;++R)for(int32 I=0;I<N;++I)M->Audio->Beep(1250.f,.07f,.06f,float(After+R*(N*.8+1.4)+I*.8),TEXT("square"));
}
void FS47Happenings::ExposedKeep(int32 Step,int32 Variant)
{
 auto* F=M->Freeform.Get();if(!F)return;
 const double Clock=F->Clock();
 const FString Line=Step==6?FS47Exposed::PeakLine(ExN.PeakEnd,S47Hap::ClockText(Clock)):FS47Exposed::StepLine(Step,S47Hap::ClockText(Clock),Variant);
 UE_LOG(LogS47Exposed,Display,TEXT("S47: exposed ladder step %d %s kept at %s (variant %d): %s"),Step,FS47Exposed::StepName(Step),*S47Hap::ClockText(Clock),Variant,*Line);
 if(Line.IsEmpty())return;
 const FString K=S47ExPlay::Key(TEXT("exposed"),ExN.Night());
 if(F->HasFinding(K))F->AppendFinding(K,TEXT(" ")+Line);
 if(F->NightLog)F->NightLog->Note(Line);
 Deed(Line,false);
 M->RequestAutosave();
}
void FS47Happenings::ExposedHideAll()
{
 using namespace S47ExPlay;
 for(const TCHAR* K:Kinds)if(FProp* P=FindProp(K))ShowProp(*P,false);
 if(Now.Id.IsEmpty())for(const TCHAR* K:{Tall,Shadow})if(FProp* P=FindProp(K)){PropBeamFrom(*P,FVector::ZeroVector,0,0);ShowProp(*P,false);}
 if(bExTruckLit){bExTruckLit=false;if(M&&M->World)if(FS47Truck* T=M->World->TruckHere())T->SetHeadlights(Driving());}
 ExLit=false;
}

void FS47Happenings::StepExposed(double Dt)
{
 using namespace S47ExPlay;
 auto* F=M->Freeform.Get();
 if(!F||!M->Web||!M->World||!M->Night||!FS47Exposed::Enabled()||ExN.Night()<=0)return;
 const double Clock=F->Clock();
 const double XH=24.+(Clock-ExN.Night()*86400.)/3600.; // the exposed night's own hour: 22 is ten at night, 30 six in the morning
 if(XH<0||XH>=36.){if(ExShown||bExCattle||bExPrints||bExMorning){ExposedHideAll();ExShown=ExPhase=0;bExCattle=bExPrints=bExMorning=false;}return;}
 const bool bOn=ExN.On(ExN.Night(),XH);
 const FString Area=M->Web->Area();
 // The attention held, every frame of it (FS47Attention::Hold: nothing falls until 06:00).
 if(bOn&&F->Attention)F->Attention->Hold(FS47Exposed::AttentionFloor,FS47Attention::EKind(FMath::Clamp(ExN.Kind(),0,int32(FS47Attention::EKind::Num))),ExN.Night()*86400.+6*3600.);
 // The dishes, one by one, turned to point at the player (once each, at SARO).
 if(bOn&&Area==TEXT("saro")&&ExDish<M->Web->DishCount()&&M->T>=ExDishNext)
 {
  ExDishNext=M->T+1.6;
  const int32 I=ExDish++;
  if(M->Web->DishRemoteAvailable(I))
  {
   const FVector Me=PlayerAt();const double Dx=Me.X-M->Web->DishX(I),Dz=Me.Z-M->Web->DishZ(I);
   double Az=FMath::RadiansToDegrees(FMath::Atan2(Dx,-Dz));if(Az<0)Az+=360.;
   M->Web->PointDish(I,Az,3.,2.5);
   if(I==0)UE_LOG(LogS47Exposed,Display,TEXT("S47: exposed: the dishes turn one by one to the player (%d)"),M->Web->DishCount());
  }
 }
 // The radio and the walkie beep the pattern now and then.
 if(bOn&&M->T>=ExNoteClock&&ExShown==0)
 {
  ExNoteClock=M->T+150;
  if((M->FieldRadio.IsValid()&&M->FieldRadio->Owned())||Driving())ExposedBeeps(ExN.Pattern(),0);
 }
 // What stays: the cattle's ring until six, the prints until noon (drawn wherever their area is the player's).
 if(FProp* C=bExCattle?Prop(TEXT("ex_cattle")):nullptr){const bool bHere=Area==ExCattleArea&&XH<30.;if(bHere)PoseProp(*C,ExCattleAt,0);ShowProp(*C,bHere);}
 if(FProp* Pr=bExPrints&&ExShown!=4?Prop(TEXT("ex_prints")):nullptr){const bool bHere=Area==ExPrintsArea;if(bHere){PoseProp(*Pr,ExPrintsAt,0);}ShowProp(*Pr,bHere);if(bHere)PropPartsUpTo(*Pr,1000);}
 if(XH>=30.)
 {
  // A time jump past dawn ends the night beats, including a peak the player never noticed.
  if(ExPhase>0&&ExShown>0&&ExShown<7)
  {
   ExN.Skip(ExShown);
   ExposedHideAll();
   ExShown=ExPhase=0;
  }
  ExposedMorning(Clock);
 }
 // The ladder.
 if(!Now.Id.IsEmpty()&&ExPhase==0)return; // something else holds the ground: the next step waits
 if(ExPhase==0)
 {
  const int32 Due=ExN.Due(ExN.Night(),XH);
  if(Due!=ExShown&&Due>0){ExVariant=ExTimes=0;UE_LOG(LogS47Exposed,Display,TEXT("S47: exposed ladder step %d %s due at %s"),Due,FS47Exposed::StepName(Due),*S47Hap::ClockText(Clock));}
  ExShown=Due;
  if(ExShown<=0)return;
 }
 if(ExposedStep(ExShown,Dt,Clock))
 {
  ExN.Done(ExShown,XH);
  ExShown=ExPhase=0;ExLit=false;
 }
}

bool FS47Happenings::ExposedStep(int32 Step,double Dt,double Clock)
{
 using namespace S47ExPlay;
 auto* F=M->Freeform.Get();
 const FS47Cam Cam=M->Night->GlimpseIn(true).Cam;
 const bool bDrive=Driving();
 const bool bSaro=M->Web->Area()==TEXT("saro");
 const bool bIn=!bDrive&&(FS47FieldRadio::InSaroBuilding(M)||(F->Taken&&F->Taken->Indoors()));
 const bool bOut=!bDrive&&!bIn&&Outdoors();
 const FS47Flashlight* Lamp=M->Night->Flashlight.Get();
 const bool bLamp=Lamp&&Lamp->bOn&&!Lamp->Dead()&&!bDrive;
 FS47Truck* Truck=M->World->TruckHere();
 const FVector Feet=M->Player?M->Player->Pos:Cam.Pos;
 const int32 N=ExN.Pattern();
 const double T=M->T-ExT;
 const auto GroundAt=[&](FVector At){if(M->Player&&M->Player->Floor){const double Fl=M->Player->Floor(At.X,At.Z);if(FMath::IsFinite(Fl))At.Y=Fl;}return At;};
 const auto Draw=[&](const FVector& At,int32 Phase){ExAt=At;ExArea=M->Web->Area();ExPhase=Phase;ExT=M->T;ExSeen=0;};
 if(ExPhase>0&&ExArea!=M->Web->Area()){ExposedHideAll();ExPhase=0;return false;} // the area changed under it: it waits to be drawn again
 switch(Step)
 {
 // 1 echo: a light inside the dark control room blinks the pattern back (away from SARO the truck's cab lamp; else the walkie).
 case 1:
 {
  if(ExPhase==0)
  {
   if(bSaro)
   {
    FVector2D Best(0,0);double Near=1e9;
    for(const FVector2D& S:FS47Glimpses::SaroWindowSpots()){const double D=FVector2D::Distance(S,FVector2D(Feet.X,Feet.Z));if(D<Near){Near=D;Best=S;}}
    const FS47Area Room=M->Web->Rect(TEXT("room.bounds"));
    const double Mid=Room.bValid?(Room.MinZ+Room.MaxZ)*.5:Best.Y+3.;
    const FVector Floor=GroundAt(FVector(Best.X,0,Best.Y+(Mid>Best.Y?1.:-1.)*1.1));
    Draw(Floor+FVector(0,1.6,0),1);ExVariant=0;
   }
   else if(Truck){Draw(Truck->LocalToWorld(FVector(0,1.72,.25)),1);ExVariant=1;}
   else{Draw(Feet,1);ExVariant=2;ExposedBeeps(N,0);}
   if(ExVariant<2)if(FProp* L=Prop(TEXT("ex_lamp"))){PoseProp(*L,ExAt,0);ShowProp(*L,false);}
   UE_LOG(LogS47Exposed,Display,TEXT("S47: exposed ladder 1 echo drawn (%s)"),ExVariant==0?TEXT("the control room window"):ExVariant==1?TEXT("the truck's cab"):TEXT("the walkie"));
   return false;
  }
  const int32 B=Blink(T-1.,N,3);
  ExLit=B==1;
  if(ExVariant<2)if(FProp* L=FindProp(TEXT("ex_lamp")))ShowProp(*L,ExLit);
  if(B==2){if(FProp* L=FindProp(TEXT("ex_lamp")))ShowProp(*L,false);ExposedKeep(1,ExVariant);return true;}
  return false;
 }
 // 2 lights: the truck's headlights blink the pattern by themselves; cattle in a ring round the player, every head the player's way.
 case 2:
 {
  if(ExPhase==0)
  {
   FVector Mid=bDrive&&Truck?Truck->Position:Feet;
   if(bIn&&bSaro)
   {
    FVector Through;FVector2D Pane;
    if(S47HapTiers::WindowSpot(M,Feet,Ahead(Cam,0),Through,Pane))Mid=FVector(Pane.X,0,Pane.Y)+Through*14.;
    else return false; // inside, it waits for a window
   }
   else if(!bOut&&!bDrive)return false;
   Mid=GroundAt(Mid);
   ExCattleAt=Mid;ExCattleArea=M->Web->Area();bExCattle=true;
   if(FProp* C=Prop(TEXT("ex_cattle"))){PoseProp(*C,Mid,0);ShowProp(*C,true);}
   Draw(Truck?Truck->Position:Mid+FVector(9,0,0),1);
   UE_LOG(LogS47Exposed,Display,TEXT("S47: exposed ladder 2 lights drawn: the cattle in a ring round %.1f %.1f, the truck %s"),Mid.X,Mid.Z,Truck?TEXT("here"):TEXT("not here"));
   return false;
  }
  if(Truck)
  {
   const int32 B=Blink(T-1.5,N,3);
   ExLit=B==1;
   Truck->SetLightLevel(1.);Truck->SetHeadlights(bDrive?B!=1:B==1);bExTruckLit=true;
   if(B==2){Truck->SetHeadlights(bDrive);bExTruckLit=false;ExposedKeep(2,0);return true;}
   return false;
  }
  ExLit=true;
  if(T>8){ExposedKeep(2,0);return true;}
  return false;
 }
 // 3 beam: something tall at the edge of the lamp's light, gone when the lamp swings onto it; nearer the next time.
 case 3:
 {
  if(ExPhase>0&&ExVariant==2){if(T>3.){if(FProp* E=FindProp(TEXT("eyes")))ShowProp(*E,false);ExposedKeep(3,2);return true;}return false;}
  if(ExPhase==0&&bIn&&bSaro)
  {
   FVector Through;FVector2D Pane;
   if(!S47HapTiers::WindowSpot(M,Feet,Ahead(Cam,0),Through,Pane))return false;
   const FVector EyesAt=FVector(Pane.X,Feet.Y+1.5,Pane.Y)+Through*.45;
   if(FProp* E=Prop(TEXT("eyes"))){PoseProp(*E,EyesAt,Facing(EyesAt,Cam.Pos));ShowProp(*E,true);}
   Draw(EyesAt,1);ExVariant=2;ExLit=true;
   return false;
  }
  const bool bCanOut=bOut&&bLamp,bCanDrive=bDrive&&Truck;
  if(ExPhase==0||ExPhase==2)
  {
   if(ExPhase==2&&T<6.)return false;
   if(!bCanOut&&!bCanDrive)return false;
   const double Side=ExTimes%2?-1.:1.;
   const FVector At=bCanOut?GroundAt(Cam.Pos+Ahead(Cam,Side*16.)*(ExTimes==0?13.:8.5)):GroundAt(Truck->Position+Ahead(Cam,Side*15.)*(ExTimes==0?24.:17.));
   if(FProp* P=Prop(Tall)){PoseProp(*P,At,Facing(At,Cam.Pos));ShowProp(*P,true);}
   Draw(At,ExPhase==0?1:3);ExVariant=bCanOut?0:1;
   UE_LOG(LogS47Exposed,Display,TEXT("S47: exposed ladder 3 beam: the tall one at the edge of the %s, %.1f m, time %d"),bCanOut?TEXT("lamp's beam"):TEXT("headlights"),Flat(At,Cam.Pos),ExTimes+1);
   return false;
  }
  FProp* P=FindProp(Tall);if(!P){ExposedKeep(3,0);return true;}
  const double Off=OffDeg(Cam,ExAt+FVector(0,1.4,0));
  PropBeamFrom(*P,Cam.Pos+FVector(0,-.2,0),ExVariant==0?(bLamp?2400.:0.):1800.,2.3);
  ExLit=true;
  if(Off<35)ExSeen+=Dt;
  const bool bSwung=ExVariant==0?(Off<7.&&ExSeen>.6):(ExSeen>3.);
  if(bSwung||T>60.)
  {
   PropBeamFrom(*P,FVector::ZeroVector,0,0);ShowProp(*P,false);ExLit=false;++ExTimes;
   UE_LOG(LogS47Exposed,Display,TEXT("S47: exposed ladder 3 beam: %s (time %d)"),bSwung?TEXT("the lamp swung onto it: nothing there"):TEXT("it was not looked for"),ExTimes);
   if(ExTimes>=2){ExposedKeep(3,0);return true;}
   ExPhase=2;ExT=M->T;return false;
  }
  return false;
 }
 // 4 prints: fresh prints in the dust round the player standing, coming one by one round; indoors, a knock in the pattern.
 case 4:
 {
  if(ExPhase==0)
  {
   if(bIn)
   {
    if(M->Audio)for(int32 R=0;R<2;++R)for(int32 I=0;I<N;++I){FS47Sound S;S.At=Feet+Ahead(Cam,180.)*3.+FVector(0,1.2,0);S.Gain=.7f;S.Rate=.8f;S.When=float(R*(N*.55+1.6)+I*.55);M->Audio->Sfx(TEXT("thudSoft"),S);}
    Draw(Feet,1);ExVariant=2;ExLit=true;return false;
   }
   if(!bOut)return false;
   const FVector Mid=GroundAt(Feet);
   if(FProp* Pr=Prop(TEXT("ex_prints"))){PoseProp(*Pr,Mid,0);ShowProp(*Pr,true);PropPartsUpTo(*Pr,0);}
   ExPrintsAt=Mid;ExPrintsArea=M->Web->Area();bExPrints=true;
   double Rx=0,Rz=0;if(RoadOfWorld(Mid,Rx,Rz)){ExN.bStood=true;ExN.StoodX=Rx;ExN.StoodZ=Rz;}
   Draw(Mid,1);ExVariant=0;
   UE_LOG(LogS47Exposed,Display,TEXT("S47: exposed ladder 4 prints round the player at %.1f %.1f"),Mid.X,Mid.Z);
   return false;
  }
  if(ExVariant==2){if(T>7.){ExposedKeep(4,2);return true;}return false;}
  const int32 Shown=FMath::Clamp(int32(T/.32),0,22);
  if(FProp* Pr=FindProp(TEXT("ex_prints"))){ShowProp(*Pr,true);PropPartsUpTo(*Pr,Shown*2);}
  if(Shown>ExTimes&&M->Audio){ExTimes=Shown;FS47Sound S;const double A=(Shown-1)*2.*UE_DOUBLE_PI/22.;S.At=ExAt+FVector(FMath::Cos(A)*2.4,.1,FMath::Sin(A)*2.4);S.Gain=.25f;S.Rate=.6f;S.Lp=900;M->Audio->Sfx(TEXT("thudSoft"),S);}
  ExLit=Shown>=8;
  if(Shown>=22&&T>Shown*.32+1.5){ExposedKeep(4,0);return true;}
  return false;
 }
 // 5 roof: somebody on the control room's roof against the stars, gone when lit (away: on the truck's cab; indoors: steps on the roof).
 case 5:
 {
  if(ExPhase==0)
  {
   if(bIn)
   {
    if(M->Audio)for(int32 I=0;I<7;++I){FS47Sound S;S.At=Feet+FVector(-3.+I*.9,3.6,.5*FMath::Sin(I*.9));S.Gain=.55f;S.Rate=.55f;S.Lp=700;S.When=float(I*.85);M->Audio->Sfx(TEXT("thudSoft"),S);}
    Draw(Feet,1);ExVariant=2;ExLit=true;return false;
   }
   if(!bOut)return false;
   FVector At;
   if(bSaro){At=FVector(5.3,3.6,-3.9);ExVariant=0;}
   else if(Truck&&Flat(Truck->Position,Feet)>5.){At=Truck->LocalToWorld(FVector(0,1.98,.3));ExVariant=1;}
   else return false;
   if(FProp* P=Prop(Shadow)){PoseProp(*P,At,Facing(At,Cam.Pos));ShowProp(*P,true);}
   // A cold light behind it, low on the roof: its outline on the parapet and the stars over it as they are.
   FVector Away=At-Cam.Pos;Away.Y=0;Away=Away.GetSafeNormal();
   if(FProp* B=Prop(TEXT("ex_back"))){PoseProp(*B,At+Away*1.1+FVector(0,.9,0),0);ShowProp(*B,true);}
   Draw(At,1);
   UE_LOG(LogS47Exposed,Display,TEXT("S47: exposed ladder 5 roof: a figure on %s, %.1f m off"),ExVariant==0?TEXT("the control room's roof"):TEXT("the truck's cab"),Flat(At,Cam.Pos));
   return false;
  }
  if(ExVariant==2){if(T>7.){ExposedKeep(5,2);return true;}return false;}
  const double Off=OffDeg(Cam,ExAt+FVector(0,1.,0));
  if(Off<30)ExSeen+=Dt;
  ExLit=true;
  const bool bLitOn=bLamp&&Off<9.&&(ExAt-Cam.Pos).Size()<28.&&ExSeen>1.;
  if(bLitOn||T>120.)
  {
   if(FProp* P=FindProp(Shadow))ShowProp(*P,false);
   if(FProp* B=FindProp(TEXT("ex_back")))ShowProp(*B,false);
   ExLit=false;ExposedKeep(5,ExVariant);return true;
  }
  return false;
 }
 // 6 peak: something tall 15-25 m off in the lamp turns its head to the player: the night's one dangerous meeting.
 case 6:
 {
  const auto CanMeet=[&]()
  {
   int32 Limit=1;
   if(F->Director&&M->Rhythm)
   {
    FS47RhythmNow Rn;
    F->Director->FillRhythm(Rn);
    Limit=M->Rhythm->Data().DangerLimit(Rn.Day,Rn.AssessDay);
   }
   const int32 Tonight=F->Director?F->Director->DangerTonight():0;
   return FS47Exposed::PeakMay(ExN.Night(),Tonight,Limit);
  };
  if((ExPhase==0||ExTimes==0)&&!CanMeet())
  {
   if(ExPhase>0)ExposedHideAll();
   ExN.PeakEnd=4;
   UE_LOG(LogS47Exposed,Display,TEXT("S47: exposed ladder 6 peak: no danger slot left for night %d"),ExN.Night());
   return true;
  }
  if(ExPhase==0)
  {
   FVector At;
   if(bOut)At=GroundAt(Cam.Pos+Ahead(Cam,6.)*19.);
   else if(bDrive&&Truck)At=GroundAt(Truck->Position+Ahead(Cam,4.)*22.);
   else if(bIn&&bSaro)
   {
    FVector Through;FVector2D Pane;
    if(!S47HapTiers::WindowSpot(M,Feet,Ahead(Cam,0),Through,Pane))return false;
    At=GroundAt(FVector(Pane.X,0,Pane.Y)+Through*15.);
   }
   else return false;
   ExYaw=Facing(At,Cam.Pos)+UE_DOUBLE_PI*.85; // turned away from the player at first
   if(FProp* P=Prop(Tall)){PoseProp(*P,At,ExYaw);ShowProp(*P,true);}
   Draw(At,1);ExVariant=bOut?0:bDrive?1:2;ExTimes=0;
   UE_LOG(LogS47Exposed,Display,TEXT("S47: exposed ladder 6 peak: the tall one %.1f m off (%s)"),Flat(At,Cam.Pos),bOut?TEXT("on foot"):bDrive?TEXT("in the headlights"):TEXT("out of the window"));
   return false;
  }
  FProp* P=FindProp(Tall);if(!P){ExN.PeakEnd=3;ExposedKeep(6,0);return true;}
  const double Off=OffDeg(Cam,ExAt+FVector(0,1.5,0)),Dist=Flat(ExAt,bDrive&&Truck?Truck->Position:Feet);
  const bool bInLamp=bLamp&&Off<20.&&Dist<28.;
  PropBeamFrom(*P,Cam.Pos+FVector(0,-.2,0),bInLamp?3200.:ExVariant==1?2000.:900.,2.4);
  ExLit=true;
  if(Off<30)ExSeen+=Dt;
  // Seen: it counts as the night's dangerous meeting, once.
  if(ExSeen>.3&&ExTimes==0){ExTimes=1;if(F->Director)F->Director->NoteDanger();OtherNoticed(TEXT("exposed_peak"),FString::FromInt(ExN.Night()));UE_LOG(LogS47Exposed,Display,TEXT("S47: exposed ladder 6 peak: seen at %.1f m, counted as tonight's dangerous meeting"),Dist);}
  // Give an unseen peak a finite lifetime so the remaining night can progress.
  if(ExPhase==1&&T>60.)
  {
   ExN.PeakEnd=3;
   PropBeamFrom(*P,FVector::ZeroVector,0,0);
   ShowProp(*P,false);
   ExLit=false;
   if(ExTimes>0)ExposedKeep(6,0);
   return true;
  }
  // It turns its head (the whole of it, slowly) to the player after it has been seen a moment.
  const double Want=Facing(ExAt,Cam.Pos);
  if(ExPhase==1&&ExSeen>1.){ExPhase=2;ExT=M->T;}
  if(ExPhase==2)
  {
   const double K=FMath::Clamp((M->T-ExT)/1.8,0.,1.);
   const double Turn=FMath::FindDeltaAngleRadians(ExYaw,Want);
   PoseProp(*P,ExAt,ExYaw+Turn*FMath::SmoothStep(0.,1.,K));
   if(K>=1.){ExYaw=Want;ExPhase=3;ExT=M->T;UE_LOG(LogS47Exposed,Display,TEXT("S47: exposed ladder 6 peak: it has turned its head to the player"));}
   return false;
  }
  const auto Over=[&](int32 How)
  {
   ExN.PeakEnd=How;PropBeamFrom(*P,FVector::ZeroVector,0,0);ShowProp(*P,false);ExLit=false;ExposedKeep(6,0);
   UE_LOG(LogS47Exposed,Display,TEXT("S47: exposed ladder 6 peak over: %s"),How==1?TEXT("the player got away"):How==2?TEXT("taken"):TEXT("it went by itself"));
   return true;
  };
  if(ExPhase>=3)
  {
   PoseProp(*P,ExAt,Facing(ExAt,Cam.Pos));
   const double Held=M->T-ExT;
   if(ExVariant!=0)return Held>9.?Over(1):false; // in the truck or behind glass: it stands, looks, and is gone
   if(bIn||bDrive||Dist>45.)return Over(1);
   if(Held>75.)return Over(3);
   // Frozen in the lamp; while it is off it, it comes (the tall one's way), never into the player: at 4 m the taking asks its gate.
   if(Held>8.&&!bInLamp)
   {
    FVector To=Feet-ExAt;To.Y=0;const double D=To.Size();
    if(D>4.){ExAt=GroundAt(ExAt+To/D*FMath::Min(D-4.,1.3*Dt));}
    else
    {
     const bool bTaken=F->Taken&&F->Taken->TakeNow(ES47Taker::Tall,FS47Ce5Lights::PlaceWords(Ce5Place()));
     return Over(bTaken?2:3);
    }
   }
  }
  return false;
 }
 // 7 the morning: drawn by ExposedMorning; kept when seen.
 case 7:
 {
  if(bExMorning&&ExPhase==0)
  {
   FVector At;double Rx=0,Rz=0;
   const bool bRing=ExN.bStood&&WorldOf(ExN.StoodX,ExN.StoodZ,At);
   const FVector Look=bRing?At:(Truck?Truck->Position:Feet);
   if(SeenLit(Look+FVector(0,.3,0),22,40,LitGround)||(Truck&&SeenLit(Truck->Position+FVector(0,.3,0),22,40,LitGround)))
   {
    static_cast<void>(Rx);static_cast<void>(Rz);
    ExN.bMorningSeen=true;ExposedKeep(7,0);return true;
   }
  }
  return false;
 }
 default:return true;
 }
}

void FS47Happenings::ExposedMorning(double Clock)
{
 // 06:00 to noon: prints round the truck, and the ring in the dust where the player stood (with the prints round it).
 static_cast<void>(Clock);
 FS47Truck* Truck=M->World?M->World->TruckHere():nullptr;
 bExMorning=true;
 if(FProp* Tr=Truck?Prop(TEXT("tracks")):FindProp(TEXT("tracks"))){if(Truck&&Now.Id.IsEmpty()){FVector At=Truck->Position;if(M->Player&&M->Player->Floor){const double Fl=M->Player->Floor(At.X,At.Z);if(FMath::IsFinite(Fl))At.Y=Fl;}PoseProp(*Tr,At,0);ShowProp(*Tr,true);}else ShowProp(*Tr,false);}
 FVector RingAt;
 const bool bRing=ExN.bStood&&WorldOf(ExN.StoodX,ExN.StoodZ,RingAt);
 if(FProp* R=bRing?Prop(TEXT("ex_ring")):FindProp(TEXT("ex_ring"))){if(bRing){PoseProp(*R,RingAt,0);ShowProp(*R,true);}else ShowProp(*R,false);}
 if(ExShown==0&&ExN.IsDone(7))ExLit=true;
 if(bRing)ExAt=RingAt;else if(Truck)ExAt=Truck->Position;
}
