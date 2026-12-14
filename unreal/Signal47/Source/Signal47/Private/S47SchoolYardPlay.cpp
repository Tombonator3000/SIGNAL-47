#include "S47Happenings.h"
#include "S47Ambience.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47Dossier.h"
#include "S47EventPlaces.h"
#include "S47FarmSite.h"
#include "S47FieldRadio.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Glimpses.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightRhythm.h"
#include "S47Radio.h"
#include "S47RoswellGroup.h"
#include "S47SchoolYard.h"
#include "S47Sneak.h"
#include "S47Story.h"
#include "S47Tape.h"
#include "S47Three.h"
#include "S47TownSites.h"
#include "S47Props.h"
#include "S47Weather.h"
#include "S47WeekCase.h"
#include "S47WeekCasePost.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SchoolYard,Log,All);
static TAutoConsoleVariable<int32> CvSchoolYardChalkSight(TEXT("s47.scen.SchoolYardChalkSight"),1,TEXT("1: the chalk drawings are sighted from a point 0.5 m over the ground, as the prints are; 0: 0.1 m (d164: never found)."),ECVF_Default);
// SCHOOLYARD-LAMPLIGHT-20261122 (the d178 test: the chalk seen but never "seen lit" at 21:40; the school is not under NeedTown, so LitBy
// had no light for it): the drawings lie in the yard lamp's pool, so while that lamp is up the yard lamp lights them. 0: town light only, as before.
static TAutoConsoleVariable<int32> CvSchoolYardLampLight(TEXT("s47.scen.SchoolYardLampLight"),1,TEXT("1: the school yard lamp lights the chalk drawings (they are found in its pool at night); 0: only the town light, as before."));
// SCHOOLYARD-APRON-20261122 (the d178 test, after the lamp's light: the chalk still seen but never seen lit from six sides, «foot y 8.120»):
// the drawings (site x -17, z 15.6) and the yard lamp (x -12.5, z 14.5) lie on the school's concrete apron between its south wall (z 14) and
// the pad's edge (z 16), and under that apron the land is the school's ground cut (S47TownSites SchoolInside: GroundCuts x -21..6.6,
// z -15..16; S47GroundEdits FCut: «whatever asks stands on Y», 8.12, the basement's level, as Content/FreeformTerrain/site_ground.json holds).
// WorldOf asks the area's own floor (Player.floor, the land), so it put both 2.8 m down in the cut, under the apron's top at the yard's 10.92:
// the drawings were drawn inside the concrete, and every line to them, from any side, stopped on its top. The walker stands on the site's
// floor laid over the cut (AS47Props, the pad at the yard's level; AS47Walker::FloorAt asks that first): so do the yard's things now, where
// such a floor lies over the land (only up, at most 6 m). 0: on the land, as before.
static TAutoConsoleVariable<int32> CvSchoolYardOnFloor(TEXT("s47.scen.SchoolYardOnFloor"),1,TEXT("1: the school yard's chalk, lamp, bell, swing and prints stand on the floor the walker stands on there (the apron over the school's ground cut); 0: on the land under it, as before (the chalk and the lamp 2.8 m down in the cut)."),ECVF_Default);
// SCHOOL-STAGE7-20261122 (the d179 test): FS47RoswellGroup::FView::Distance is how far that body has walked (FS47RoswellBrain::DistanceTravelled,
// S47RoswellGroup.cpp Views), not how far it is from the player. The visit's «they were seen» (the record of the small figures in the yard,
// its SHAPE tag and the deed) took it for the player's distance: a body drawn anywhere counted while it had walked under 45 m, and one first
// seen close after a longer walk round the yard left the notebook empty. 1: the player's own distance on the ground (AwayFrom); 0: as before.
static TAutoConsoleVariable<int32> CvSchoolYardSeenNear(TEXT("s47.scen.SchoolYardSeenNear"),1,TEXT("1: the small ones count as seen in the yard when one is drawn within 45 m of the player; 0: within 45 m of its own walk, as before (FView::Distance is the distance walked)."),ECVF_Default);
// SCHOOL-STAGE7-20261122 (the d179 test, «chalk in view, not seen lit: S47TempSite_school_4»: the south post of the swings' frame, 9 cm across,
// kept beside the school's model as its playground; not the stand-in box, which the model hides and takes off every ray, S47TownSites ShowAll):
// the drawings are a row near 8 m long, and the one line to their middle was cut by that post from one place in the yard. 1: the middle or
// either end of the row (the sun, the drawn swing) seen lit finds them; 0: the middle only, as before.
static TAutoConsoleVariable<int32> CvSchoolYardChalkRow(TEXT("s47.scen.SchoolYardChalkRow"),1,TEXT("1: the chalk drawings are found when their middle or either end of their row is seen lit (a post across one line does not hide an 8 m row); 0: the middle only, as before."),ECVF_Default);

// SCEN-SCHOOLYARD-20261121 (S47SchoolYard.h): scenario D in the world. What FS47SchoolYard says is drawn with what the happenings have:
// props (the drawings, the prints, the moving swing, the bell and its post, the yard lamp), the radio's program for the caller, the field
// recorder, the records and the dossier's tags (Small); and the visit itself is the farm site's own (FS47FarmSite::Arm and Plan, kind 0:
// the small ones' bodies and clips, the lamp and noise attention, the stillness rule, the roof, the dogs, FS47Taken's gate).
namespace S47Hap
{
 FString ClockText(double Clock);
 double HourOf(double Clock);
}
namespace S47SchoolYardPlayLocal
{
 enum EAt : int32 { AtSwing=0,AtChalk,AtLamp,AtBell,AtPrints,AtBellPost };
 constexpr double BellArmX=.5; // the bell hangs this far out on its post's arm
 constexpr double ChalkYaw=.3,ChalkRowEnd=3.2; // the drawings' turn on the asphalt; their row's two ends (the sun, the drawn swing) off its middle (S47Hap::YardChalkParts)
 bool Daylight(double Clock){const double H=S47Hap::HourOf(Clock);return H>=6.2&&H<19.6;}
 FString Key(const TCHAR* What,int32 Night){return FString::Printf(TEXT("school_yard_%s_d%d"),What,Night);}
}

FString FS47Happenings::SchoolYardPlace() const
{
 if(!YardDevPlace.IsEmpty())return YardDevPlace;
 return M&&M->Freeform?FS47SchoolYard::PlaceFor(M->Freeform->Seed()):FString(FS47SchoolYard::Places[0]);
}
bool FS47Happenings::SchoolYardHolds(int32 Seed,int32 Night) const
{
 return FS47SchoolYard::Enabled()&&FS47SchoolYard::SmallNight(Seed,Night)&&FS47SchoolYard::HasYard(SchoolYardPlace());
}
bool FS47Happenings::SchoolYardPoint(int32 Which,double& OutX,double& OutZ) const
{
 using namespace S47SchoolYardPlayLocal;
 if(!M||!M->Freeform||!M->Freeform->EventPlaces)return false;
 const FString Id=SchoolYardPlace();
 const FS47EventPlace* Pl=M->Freeform->EventPlaces->Find(Id);if(!Pl)return false;
 if(FS47SchoolYard::HasYard(Id))
 {
  // The school's own ground: the site's local metres (x east, z south), turned with the site.
  const S47TownSites::FSite* S=S47TownSites::Find(Id,IsValid(M->Web.Get())?M->Web.Get():nullptr);if(!S)return false;
  double Lx=0,Lz=0;
  switch(Which)
  {
   case AtSwing:Lx=FS47SchoolYard::SwingLocalX;Lz=FS47SchoolYard::SwingLocalZ;break;
   case AtChalk:Lx=FS47SchoolYard::ChalkLocalX;Lz=FS47SchoolYard::ChalkLocalZ;break;
   case AtLamp:Lx=FS47SchoolYard::LampLocalX;Lz=FS47SchoolYard::LampLocalZ;break;
   case AtBell:case AtBellPost:Lx=FS47SchoolYard::BellLocalX+(Which==AtBell?BellArmX:0.);Lz=FS47SchoolYard::BellLocalZ;break;
   default:Lx=FS47SchoolYard::PrintsLocalX;Lz=FS47SchoolYard::PrintsLocalZ;break;
  }
  const FVector2D R=S47TownSites::ToRoad(*S,Lx,Lz);OutX=R.X;OutZ=R.Y;return true;
 }
 // The other places have only what is on the ground: the drawings and the prints, a few steps in from the way in.
 if(Which!=AtChalk&&Which!=AtPrints)return false;
 FVector2D Dir=FVector2D(Pl->X-Pl->EntryX,Pl->Z-Pl->EntryZ);Dir=Dir.Size()>.5?Dir/Dir.Size():FVector2D(1,0);
 const double Off=Which==AtChalk?3.:5.;
 OutX=Pl->EntryX+Dir.X*Off+(Which==AtPrints?-Dir.Y*2.:0.);OutZ=Pl->EntryZ+Dir.Y*Off+(Which==AtPrints?Dir.X*2.:0.);
 return true;
}
bool FS47Happenings::SchoolYardWorld(double RoadX,double RoadZ,FVector& Out) const
{
 if(!WorldOf(RoadX,RoadZ,Out))return false;
 if(CvSchoolYardOnFloor.GetValueOnGameThread()==0)return true;
 // (SCHOOLYARD-APRON-20261122, above: the first floor laid there, from the land's height; a few rectangles, no allocation)
 const double Fl=AS47Props::FloorAt(Out.X,Out.Z,Out.Y);
 if(FMath::IsFinite(Fl)&&Fl>Out.Y+.05&&Fl<Out.Y+6.)Out.Y=Fl;
 return true;
}
bool FS47Happenings::SchoolYardWorldAt(int32 Which,FVector& Out) const
{
 double X=0,Z=0;
 return SchoolYardPoint(Which,X,Z)&&SchoolYardWorld(X,Z,Out);
}

void FS47Happenings::StepSchoolYard(double Dt)
{
 using namespace S47SchoolYardPlayLocal;
 auto* F=M->Freeform.Get();
 if(!F||!F->EventPlaces||!M->World||!M->Web)return;
 const FString PlaceId=SchoolYardPlace();
 const FS47EventPlace* Pl=F->EventPlaces->Find(PlaceId);if(!Pl)return;
 const double Clock=F->Clock(),H=HourOfNight(Clock);
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 FS47FarmSite* Site=F->FarmSite.Get();
 FS47SchoolYard::FIn In;In.Seed=F->Seed();In.Night=Night;In.Hour=H;In.bForced=bYardTest;
 // A real game's night (or the test's), never in the first shift.
 In.bLive=bYardTest||(F->RulesLive()&&!F->InTutorial());
 In.bYard=FS47SchoolYard::HasYard(PlaceId);
 double Px=0,Pz=0;const bool bWhere=PlayerRoad(Px,Pz);
 double Sx=0,Sz=0;const bool bSwingAt=SchoolYardPoint(AtSwing,Sx,Sz);
 In.PlaceM=bWhere?FVector2D::Distance(FVector2D(Px,Pz),FVector2D(Pl->X,Pl->Z)):1e9;
 In.SwingM=bWhere&&bSwingAt?FVector2D::Distance(FVector2D(Px,Pz),FVector2D(Sx,Sz)):1e9;
 In.bOutside=bWhere&&Outdoors()&&!FS47FieldRadio::InSaroBuilding(M);
 In.bOnFoot=!Driving();
 // Nothing else holds the ground: no happening under way (a danger above all), no week's case on its place, no other visit out there.
 In.bGroundFree=Now.Id.IsEmpty()&&!FS47WeekCase::HoldsFarm(M)&&!FS47WeekCasePost::HoldsPlace(M)&&(!Site||!(Site->VisitWantsGround()||Site->FieldVisit()));
 In.bStill=bYardTest||PlaceStill(S47Weather::Now(F->Seed(),int32(FMath::FloorToDouble(Clock/86400.))+1,FMath::Fmod(Clock,86400.)).Mph);
 FVector SwingW;const bool bSwingW=bSwingAt&&SchoolYardWorld(Sx,Sz,SwingW);
 {
  const FS47Flashlight* Lamp=M->Night?M->Night->Flashlight.Get():nullptr;
  In.bLampOnSwing=bSwingW&&Lamp&&Lamp->bOn&&!Lamp->Dead()&&!Driving()&&Seen(SwingW+FVector(0,.5,0),FS47SchoolYard::SwingLampM,9);
  // SNEAK-REST-20261204 (s47.scen.SneakRest with s47.scen.Sneak): on foot, how plainly the yard makes the player out (crouched, lamp
  // off, at a creep: less, and the swing stops only a step nearer; in the truck, standing or lit: 1, as before)
  static S47Sneak::FFeetPace Feet; // (one player, one game: kept here, not saved)
  const bool bFoot=bWhere&&!Driving()&&M->Player;
  const double FeetMps=Feet.Step(bFoot?FVector2D(M->Player->Pos.X,M->Player->Pos.Z):FVector2D::ZeroVector,Dt,bFoot);
  In.SeenK=bFoot?S47Sneak::RestSeen(M->Player->Sneak(),Lamp&&Lamp->bOn&&!Lamp->Dead(),FeetMps):1.;
 }
 const bool bOurs=Site&&Site->Armed()&&Site->PlaceId()==PlaceId;
 const bool bYardPlan=bOurs&&SYard.ArmedOn()==Night&&SYard.VisitOn()!=Night;
 In.bVisitOn=bYardPlan&&Site->PlanBegun()&&Site->PlanEnded()==0;
 In.bRecording=F->Tape&&F->Tape->Recording();
 const FS47SchoolYard::EPhase Was=SYard.Phase();
 const FS47SchoolYard::FOut O=SYard.Step(Dt,In);
 if(SYard.Phase()!=Was)
  UE_LOG(LogS47SchoolYard,Display,TEXT("S47: school yard phase %s -> %s, night %d %s, at %s, the player %.0f m from it%s"),FS47SchoolYard::PhaseName(Was),FS47SchoolYard::PhaseName(SYard.Phase()),Night,*S47Hap::ClockText(Clock),*PlaceId,
   In.PlaceM,In.bOutside?TEXT(""):TEXT(" (not out of doors)"));
 // 1: forewarning. 1420's caller, the evenings of their nights, in the truck with the radio on the station (once a game, when heard).
 if(In.bLive&&FS47SchoolYard::Enabled()&&SYard.CallerDue(F->Seed(),Night,H,bYardTest?Night:0)&&Driving()&&Paced>=YardCallTry&&M->CarRadio&&M->CarRadio->Live()&&M->CarRadio->Station==TEXT("caliche")&&M->Radio&&M->Story)
 {
  YardCallTry=Paced+20;
  const TSharedPtr<FS47Station>* St=M->Radio->Stations.Find(TEXT("caliche"));
  if(St&&St->IsValid())
  {
   TArray<FS47RadioLine> Lines;
   Lines.Add(FS47RadioLine(FS47SchoolYard::CallerLine(PlaceId),TEXT("woman"),TEXT("a caller")));
   Lines.Add(FS47RadioLine(TEXT("Well. Kids see all sorts, folks. Keep them in after dark anyhow, and keep your porch lights on.")));
   if((*St)->Slot(Lines,M->Story->Clock())){SYard.CallerHeard(Night);UE_LOG(LogS47SchoolYard,Display,TEXT("S47: school yard caller on 1420 night %d %s (%s)"),Night,*S47Hap::ClockText(Clock),*PlaceId);M->RequestAutosave();}
  }
 }
 SchoolYardProps(*Pl,O,In,Dt);
 // The swing's end by the lamp or a step: the crickets hush a while (as the plain school_swing's), and its record has how it ended.
 if(O.bSwingStart)UE_LOG(LogS47SchoolYard,Display,TEXT("S47: school yard: the swing begins to move, no wind (run %d, night %d %s)"),SYard.Runs(),Night,*S47Hap::ClockText(Clock));
 if(O.bSwingCut)
 {
  if(M->Audio&&M->Audio->Night)M->Audio->Night->Hush(6,.05,.2,2.5);
  const FString K=Key(TEXT("swing"),Night);
  const FString Clk=S47Hap::ClockText(Clock);
  if(F->HasFinding(K))F->AppendFinding(K,FS47SchoolYard::SwingRecord(Clk,true).Mid(FS47SchoolYard::SwingRecord(Clk,false).Len()));
  UE_LOG(LogS47SchoolYard,Display,TEXT("S47: school yard: the swing stopped dead (%s)"),In.bLampOnSwing?TEXT("the lamp on it"):TEXT("a step too near"));
 }
 if(O.bSeenLate)UE_LOG(LogS47SchoolYard,Display,TEXT("S47: scen D seen late (low, dark): the swing goes on with the player %.1f m off (stops at %.1f m standing, %.1f m now, share %.2f)"),In.SwingM,FS47SchoolYard::SwingStopM,FS47SchoolYard::SwingStopAt(In.SeenK),In.SeenK);
 if(O.bTape)
 {
  F->RecordEvidence(Key(TEXT("tape"),Night),FS47SchoolYard::TapeRecord(S47Hap::ClockText(Clock)));
  F->TagEvidence(Key(TEXT("tape"),Night),S47Dossier::EKind::Small,S47Dossier::EType::Tape,Night);
  UE_LOG(LogS47SchoolYard,Display,TEXT("S47: school yard: the creak and the tone on the field recorder (night %d)"),Night);
 }
 // 3: the marks and the planned visit.
 const auto MakePlan=[](){FS47FarmSite::FPlan Plan;Plan.Who=0;return Plan;}; // the small ones: curious, the stillness rule holds, no stages
 if(O.bArm)
 {
  const FVector Point=F->Director?F->Director->LightPlacePoint(PlaceId):FVector::ZeroVector;
  FString Why;
  if(!Site)Why=TEXT("no farm site in this run");
  else if(Site->VisitWantsGround()||Site->FieldVisit())Why=TEXT("another visit is out there");
  else if(Point.IsZero())Why=TEXT("no point for the place");
  else
  {
   Site->Arm(Clock,Pl->Id,Pl->Title,FS47EventPlaces::AreaOf(*Pl),Point);
   if(!Site->Plan(MakePlan()))Why=TEXT("the site would not plan it");
   else
   {
    if(bYardForceVisit)Site->TestReadyVisit(); // a test's: past the near-contact refusals (FS47Rhythm), as F10's
    SYard.Armed(Night);bYardEnded=false;YardGroupNight=YardGroupCount=0;YardSawBody=false;
    UE_LOG(LogS47SchoolYard,Display,TEXT("S47: school yard: marks at %s, two to four of the small ones may come (night %d, %s)"),*PlaceId,Night,*S47Hap::ClockText(Clock));
    M->RequestAutosave();
   }
  }
  if(!Why.IsEmpty()){SYard.ArmRefused();UE_LOG(LogS47SchoolYard,Display,TEXT("S47: school yard: not armed now: %s"),*Why);}
 }
 // Continue restores waiting marks; the plan is attached again, the marks not moved, a finished visit not re-armed.
 if(Site&&bOurs&&SYard.ArmedOn()==Night&&SYard.VisitOn()!=Night&&!Site->HasPlan()&&Site->PlanEnded()==0&&Site->WillStandAt(Clock))Site->Plan(MakePlan());
 if(In.bVisitOn)
 {
  // The group: two to four of them. The first came out of cover (the visit's own); the rest come the same way, once.
  auto G=M->Night?M->Night->Glimpses:TSharedPtr<FS47Glimpses>();
  if(G)
  {
   const TArray<FS47RoswellGroup::FView> Views=G->Individuals();
   // (SCHOOL-STAGE7-20261122, above: the player's distance from it; V.Distance is what it has walked)
   const bool bNear=CvSchoolYardSeenNear.GetValueOnGameThread()!=0;
   for(const FS47RoswellGroup::FView& V:Views)if(V.bRendered&&(bNear?AwayFrom(V.Pos):V.Distance)<=FS47SchoolYard::SmallMaxM+20.)YardSawBody=true;
   if(Site->VisitStage()==2&&Site->VisitKind()==0&&YardGroupNight!=Night&&Views.Num()>=1)
   {
    const int32 Want=FS47SchoolYard::GroupFor(F->Seed(),Night);
    const int32 Total=G->ExpandControlled(Want);
    if(Total!=INDEX_NONE)
    {
     YardGroupNight=Night;YardGroupCount=Total;
     UE_LOG(LogS47SchoolYard,Display,TEXT("S47: school yard: %d of the small ones out (wanted %d), first id %d, before %d"),YardGroupCount,Want,Views[0].Id,Views.Num());
    }
   }
  }
 }
 // 5: the visit ended; how, and what it leaves.
 if(bYardPlan&&Site->PlanEnded()>0&&!bYardEnded)
 {
  bYardEnded=true;
  const int32 Out=Site->PlanEnded();
  SYard.Visited(Out,YardSawBody,Night,H);
  UE_LOG(LogS47SchoolYard,Display,TEXT("S47: school yard: the visit ended %s (night %d %s, %d out)"),Out==2?TEXT("with the player taken away"):Out==4?TEXT("before a body showed; the marks may be laid again"):TEXT("with them gone"),Night,*S47Hap::ClockText(Clock),YardGroupCount);
  if(Out>=1&&Out<=3&&YardSawBody)
  {
   const FString K=Key(TEXT("visit"),Night);
   F->RecordEvidence(K,FS47SchoolYard::VisitRecord(PlaceId,S47Hap::ClockText(Clock),FMath::Max(1,YardGroupCount),Out));
   F->TagEvidence(K,S47Dossier::EKind::Small,S47Dossier::EType::Shape,Night);
   Deed(FString::Printf(TEXT("%s came to %s."),YardGroupCount>1?TEXT("Small figures"):TEXT("A small figure"),*FS47SchoolYard::PlaceWords(PlaceId)));
  }
  M->RequestAutosave();
 }
}

void FS47Happenings::SchoolYardProps(const FS47EventPlace& Pl,const FS47SchoolYard::FOut& O,const FS47SchoolYard::FIn& In,double Dt)
{
 using namespace S47SchoolYardPlayLocal;
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();const int32 Night=In.Night;
 const FString Area=M->Web->Area();
 const bool bTown=Area==TEXT("road")||Area==TEXT("diner");
 // What stands tonight: shown where the player is, and (outside the test) coming up only while out of the player's view, so that nothing pops in.
 const auto Up=[this](const TCHAR* Kind,bool bWant,int32 Which,uint32 Bit,double Yaw,const FQuat& Tilt,const FVector& Lift)->FProp*
 {
  double X=0,Z=0;FVector At;
  const bool bAt=SchoolYardPoint(Which,X,Z)&&SchoolYardWorld(X,Z,At);
  FProp* P=bWant&&bAt?Prop(Kind):FindProp(Kind);
  if(!P)return nullptr;
  if(bAt)PoseProp(*P,At+Lift,Yaw,Tilt);
  const bool bUpNow=(YardUp&Bit)!=0;
  const bool bShow=bWant&&bAt&&(bUpNow||bYardTest||!Seen(At+FVector(0,1,0),420,80));
  if(bShow)YardUp|=Bit;else if(!bWant)YardUp&=~Bit;
  ShowProp(*P,bShow&&(YardUp&Bit)!=0);
  return P;
 };
 const bool bYard=In.bYard&&bTown;
 // The lamp, the bell post and the bell: up from dusk on their nights.
 Up(TEXT("sy_lamp"),bYard&&O.bLamp,AtLamp,1u,0.,FQuat::Identity,FVector::ZeroVector);
 Up(TEXT("sy_bellpost"),bYard&&O.bLamp,AtBellPost,2u,0.,FQuat::Identity,FVector::ZeroVector);
 // The bell: its clapper strikes; the bell swings a little with each.
 if(O.bBell)YardBellKick=1.;
 YardBellKick=FMath::Max(0.,YardBellKick-Dt*1.6);
 {
  const double Tilt=.14*YardBellKick*FMath::Sin(M->T*14.);
  Up(TEXT("sy_bell"),bYard&&O.bLamp,AtBell,4u,0.,FQuat(FVector(0,0,1),Tilt),FVector(0,FS47SchoolYard::BellUp,0));
 }
 if(O.bBell&&M->Audio)
 {
  double Bx=0,Bz=0;FVector At;
  if(SchoolYardPoint(AtBell,Bx,Bz)&&SchoolYardWorld(Bx,Bz,At))
  {
   FS47Sound S;S.Gain=.55f;S.Rate=1.9f;S.Lp=5200.f;S.At=At+FVector(0,FS47SchoolYard::BellUp,0);
   M->Audio->Sfx(M->Audio->Or(TEXT("metalTap"),TEXT("thudSoft")),S);
   S.Gain=.25f;S.Rate=3.8f;S.When=.03f;M->Audio->Sfx(M->Audio->Or(TEXT("metalTap"),TEXT("thudSoft")),S); // the ring after the strike
   const FString K=Key(TEXT("bell"),Night);
   if(!F->HasFinding(K)&&AwayFrom(At)<70){F->RecordEvidence(K,FS47SchoolYard::BellRecord(S47Hap::ClockText(Clock)));UE_LOG(LogS47SchoolYard,Display,TEXT("S47: school yard: the bell's clapper heard at %.0f m"),AwayFrom(At));}
  }
 }
 // The swing: the seat in the middle of the three hangs on the top bar and swings on its pendulum while it runs.
 {
  if(O.Swing>0)YardSwingAge+=Dt;else YardSwingAge=0;
  const double Angle=FS47SchoolYard::SwingAngle(YardSwingAge,O.Swing);
  FProp* S=Up(TEXT("sy_swing"),bYard&&O.bLamp,AtSwing,8u,0.,FQuat(FVector(0,0,1),Angle),FVector(0,FS47SchoolYard::SwingPivotUp,0));
  // A creak at each end of the swing.
  const double Rising=Angle-YardSwingPrev;
  if(S&&O.Swing>.05&&YardSwingDir!=0&&((Rising>0)!=(YardSwingDir>0))&&M->Audio)
  {
   double Wx=0,Wz=0;FVector At;
   if(SchoolYardPoint(AtSwing,Wx,Wz)&&SchoolYardWorld(Wx,Wz,At))
   {
    const bool bOther=(YardSwingBeat++&1)!=0;
    FS47Sound C;C.Gain=float(.22*FMath::Clamp(O.Swing,0.,1.)+.05);C.Rate=bOther?1.25f:1.35f;C.Lp=2600.f;C.At=At+FVector(0,FS47SchoolYard::SwingPivotUp-.6,0);
    M->Audio->Sfx(M->Audio->Or(bOther?TEXT("doorCreak1"):TEXT("doorCreak0"),TEXT("doorCreak0")),C);
   }
  }
  if(Rising!=0)YardSwingDir=Rising>0?1:-1;
  YardSwingPrev=Angle;
  // Seen going: the swing in the player's view, in range; once a night, a record.
  double Wx=0,Wz=0;FVector At;
  if(O.Swing>.3&&SchoolYardPoint(AtSwing,Wx,Wz)&&SchoolYardWorld(Wx,Wz,At))
  {
   const FString K=Key(TEXT("swing"),Night);
   if(!F->HasFinding(K)&&AwayFrom(At)<75&&Seen(At+FVector(0,1,0),85,45))
   {
    F->RecordEvidence(K,FS47SchoolYard::SwingRecord(S47Hap::ClockText(Clock),false));
    Deed(TEXT("You saw a swing moving at the school with nobody on it."));
    UE_LOG(LogS47SchoolYard,Display,TEXT("S47: school yard: the swing seen going at %.0f m, no wind"),AwayFrom(At));
   }
  }
 }
 // The drawings: where the light of the yard lamp or the street's reaches; found within ChalkSeenM, once a night.
 {
  // SCHOOLYARD-CHALK-20261122 (D1, the d164 test: "the chalk drawings were not found by 21:40", the prints beside them found at 2.7 m): the
  // drawings are 6 mm thick and the sight point was 0.1 m over the ground, so the line, ending a little short of it, ran 0.17 m over the
  // ground at 7 m and stopped on the yard's drawn surface (the prints' point is 0.5 m over and passes; the same lesson as the sand's).
  // The point is the prints' own now (a player reads the drawings from where they stand, not along the asphalt), behind s47.scen.SchoolYardChalkSight.
  const double ChalkSightUp=CvSchoolYardChalkSight.GetValueOnGameThread()!=0?.5:.1;
  const uint32 ChalkLight=LitGround|((bYard&&O.bLamp&&CvSchoolYardLampLight.GetValueOnGameThread()!=0)?LitOwn:0u);
  FProp* C=Up(TEXT("sy_chalk"),O.bChalk&&bTown,AtChalk,16u,ChalkYaw,FQuat::Identity,FVector::ZeroVector);
  double Cx=0,Cz=0;FVector At;
  const FString K=Key(TEXT("chalk"),Night);
  // SCHOOL-STAGE7-20261122 (s47.scen.SchoolYardChalkRow, above): seen lit at the row's middle, else at either end of it (as the prop is
  // posed: its Yaw about the up axis), the camera read once for the three; 0: the middle only, as before.
  const auto RowLit=[&](const FVector& Mid)->bool
  {
   if(!M->Night)return false;
   const FS47Cam Cam=M->Night->GlimpseIn(true).Cam;
   const FVector Over(0,ChalkSightUp,0);
   const double Reach=FS47SchoolYard::ChalkSeenM+2;
   if(SeenLit(Cam,Mid+Over,Reach,62,ChalkLight,TEXT("sy_chalk")))return true;
   if(CvSchoolYardChalkRow.GetValueOnGameThread()==0)return false;
   const FVector Along=S47Three::Euler(0,ChalkYaw,0).RotateVector(FVector(ChalkRowEnd,0,0));
   return SeenLit(Cam,Mid+Along+Over,Reach,62,ChalkLight,TEXT("sy_chalk"))||SeenLit(Cam,Mid-Along+Over,Reach,62,ChalkLight,TEXT("sy_chalk"));
  };
  // Why not found (once in a while, only near them and unfound), as the prints do.
  if(C&&O.bChalk&&!F->HasFinding(K)&&SchoolYardPoint(AtChalk,Cx,Cz)&&SchoolYardWorld(Cx,Cz,At)&&AwayFrom(At)<FS47SchoolYard::ChalkSeenM+4)
  {
   static double LastChalkWhy=0;const double Wall=FPlatformTime::Seconds();
   if(Wall-LastChalkWhy>4)
   {
    LastChalkWhy=Wall;
    FVector Land=At;WorldOf(Cx,Cz,Land); // (the land's own height there, for the note: SCHOOLYARD-APRON-20261122)
    const FVector ChalkPt=At+FVector(0,ChalkSightUp,0);
    const bool bSeenNow=Seen(ChalkPt,FS47SchoolYard::ChalkSeenM+2,62),bLitNow=RowLit(At);
    UE_LOG(LogS47SchoolYard,Display,TEXT("S47: school yard chalk not yet found: away %.1f m (found within %.1f), seen %d, seenlit at 0.1 m %d, at 0.5 m %d, hour %.1f, foot y %.3f (the land %.3f)"),AwayFrom(At),FS47SchoolYard::ChalkSeenM,
     Seen(At+FVector(0,.5,0),FS47SchoolYard::ChalkSeenM+2,62)?1:0,SeenLit(At+FVector(0,.1,0),FS47SchoolYard::ChalkSeenM+2,62,LitGround,TEXT("sy_chalk"))?1:0,
     SeenLit(At+FVector(0,.5,0),FS47SchoolYard::ChalkSeenM+2,62,ChalkLight,TEXT("sy_chalk"))?1:0,S47Hap::HourOf(F->Clock()),At.Y,Land.Y);
    // SCHOOLYARD-APRON-20261122 (the d178 test): in view but not seen lit, what stops the line, by name (FS47Happenings::SightStop); each
    // thing once a run, four at most, so that a failed find says what is in the way even where the fix above does not reach.
    if(bSeenNow&&!bLitNow)
    {
     static FString LastStop;static int32 StopsTold=0;
     const FString Stop=SightStop(ChalkPt,TEXT("sy_chalk"));
     if(Stop!=LastStop&&StopsTold<4)
     {
      LastStop=Stop;++StopsTold;
      UE_LOG(LogS47SchoolYard,Display,TEXT("S47: school yard chalk in view, not seen lit: %s"),Stop.IsEmpty()?TEXT("nothing on the line, so no light on it (LitBy)"):*Stop);
     }
    }
   }
  }
  if(C&&O.bChalk&&!F->HasFinding(K)&&SchoolYardPoint(AtChalk,Cx,Cz)&&SchoolYardWorld(Cx,Cz,At)&&AwayFrom(At)<FS47SchoolYard::ChalkSeenM&&RowLit(At))
  {
   F->RecordEvidence(K,FS47SchoolYard::ChalkRecord(Pl.Id,S47Hap::ClockText(Clock)));
   F->TagEvidence(K,S47Dossier::EKind::Small,S47Dossier::EType::Shape,Night);
   Deed(TEXT("You saw chalk drawings on the asphalt that were not there at dusk."));
   UE_LOG(LogS47SchoolYard,Display,TEXT("S47: school yard: the chalk drawings found at %.1f m"),AwayFrom(At));
   M->RequestAutosave();
  }
 }
 // The prints in the sand: by day on the day of their night; after a visit, from the fence line to where the player stood. Found on foot, close.
 {
  FProp* Pr=Up(TEXT("sy_prints"),O.bPrints&&bTown,AtPrints,32u,.4,FQuat::Identity,FVector::ZeroVector);
  double Rx=0,Rz=0;FVector At;
  const bool bAfter=SYard.VisitOn()>0&&SYard.VisitOn()==Night;
  const int32 Which=bAfter||(SYard.VisitOn()>0&&SYard.VisitOn()==Night-1)?SYard.VisitOn():Night;
  const FString K=bAfter||(SYard.VisitOn()>0&&SYard.VisitOn()==Night-1)?Key(TEXT("prints_after"),Which):Key(TEXT("prints"),Which);
  // d166: why not found (once in a while, only near them and unfound): the prints were not found by day in the game test and nothing said why.
  if(O.bPrints&&!F->HasFinding(K)&&SchoolYardPoint(AtPrints,Rx,Rz)&&SchoolYardWorld(Rx,Rz,At)&&AwayFrom(At)<FS47SchoolYard::PrintsFoundM+10)
  {
   static double LastWhy=0;const double Wall=FPlatformTime::Seconds();
   if(Wall-LastWhy>4)
   {
    LastWhy=Wall;
    UE_LOG(LogS47SchoolYard,Display,TEXT("S47: school yard prints not yet found: prop %d, driving %d, away %.1f m (found within %.1f), seen %d, seenlit %d, hour %.1f"),Pr!=nullptr,Driving()?1:0,AwayFrom(At),FS47SchoolYard::PrintsFoundM,
     Seen(At+FVector(0,.5,0),FS47SchoolYard::PrintsFoundM+2,62)?1:0,SeenLit(At+FVector(0,.5,0),FS47SchoolYard::PrintsFoundM+2,62,LitGround,TEXT("sy_prints"))?1:0,S47Hap::HourOf(F->Clock()));
   }
  }
  if(Pr&&O.bPrints&&!F->HasFinding(K)&&!Driving()&&SchoolYardPoint(AtPrints,Rx,Rz)&&SchoolYardWorld(Rx,Rz,At)&&AwayFrom(At)<FS47SchoolYard::PrintsFoundM&&SeenLit(At+FVector(0,.5,0),FS47SchoolYard::PrintsFoundM+2,62,LitGround,TEXT("sy_prints")))
  {
   F->RecordEvidence(K,FS47SchoolYard::PrintsRecord(Pl.Id,K.Contains(TEXT("_after_"))));
   F->TagEvidence(K,S47Dossier::EKind::Small,S47Dossier::EType::Ground,Which);
   Deed(TEXT("You found small bare footprints."));
   UE_LOG(LogS47SchoolYard,Display,TEXT("S47: school yard: the prints found at %.1f m (%s)"),AwayFrom(At),Daylight(Clock)?TEXT("by day"):TEXT("by the lamp"));
   M->RequestAutosave();
  }
 }
}
