#include "S47Happenings.h"
#include "S47DreadHaunt.h" // DREAD-SETS-20261202 (s47.horror.SetsQuiet)
#include "CoreGlobals.h"
#include "S47Ambience.h"
#include "S47Attention.h"
#include "S47CowTracks.h"
#include "S47PlasterCast.h"
#include "S47Audio.h"
#include "S47DogReal.h"
#include "S47Dossier.h"
#include "S47EventPlaces.h"
#include "S47FarmHouseV2.h"
#include "S47FarmSite.h"
#include "S47FarmWorld.h"
#include "S47FieldRadio.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47Glimpses.h"
#include "S47FreeformDirector.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightTiers.h"
#include "S47OrbBuzz.h"
#include "S47Places.h"
#include "S47Pump.h"
#include "S47Cryptid.h"
#include "S47Rhythm.h"
#include "S47Rumble.h"
#include "S47Sneak.h"
#include "S47Walker.h"
#include "S47Seen.h"
#include "S47Taken.h"
#include "S47Tape.h"
#include "S47Three.h"
#include "S47Tripo5.h"
#include "S47Walker.h"
#include "S47WeekCase.h"
#include "S47WeekCasePost.h"
#include "S47Web.h"
#include "S47World.h"
#include "CollisionQueryParams.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Pump,Log,All);

// SCEN-PUMP-20261122 (S47Pump.h): scenario K in the world. What FS47Pump says is drawn and heard with what the game has: Tom's Tripo figure
// (the static prop glimpse_pascagoula, S47Tripo5; a photograph of it is the camera's own claim by its look), the orbs' electrical hum
// (FS47OrbBuzz) and a sliding low tone (US47Audio::Beep) for the transformer's hum, the land's trough and tank (FS47Places), rings drawn on
// the trough's water, the dogs' own barks cut short and the night's ambience hushed, the lamp's flicker (FS47Flashlight) for its cuts, the
// truck's kit (the can of radiator water, "water"), the attention, the night's danger count (FS47FreeformDirector), the walker's held view
// for the lift and FS47Taken (asked through its gate) for the lost hours. No new sound or model on disk: the dogs' whimper the doc asks for
// has no recording yet (TODO SCEN-PUMP-WHIMPER), so the dogs are heard only as barks cut off and then the silence.
// SCEN-DOSSIER-JN-20261122: each box its own file fills (SHAPE, GROUND, TAPE, ANIMALS) goes in the clawed one's dossier file too
// (S47Dossier::EKind::Claws; the mud by the night it stood, the can by the night it was carried off; s47.dossier.Later 0: here only).
namespace S47Hap
{
 FString ClockText(double Clock);
 double HourOf(double Clock);
}
// What is drawn and heard for it, and the lift's hold on the view (not saved: on a Continue the meeting is over, as every visit is).
struct FS47PumpWorld
{
 bool bTest=false;FString DevPlace;
 // The place, worked out once for the seed (or the test's), so that nothing is made up again each frame.
 FString Place;int32 PlaceSeed=-1;
 // The slower questions (who sees what, the tiers, the danger count, the signs, the morning) are asked a few times a second, not each frame.
 double SeeNext=0,SlowNext=0;bool bSeen=false,bLit=false,bGlimpse=false,bFull=false,bDangerOk=false;
 TSharedPtr<FS47OrbBuzz> Buzz;bool bBuzz=false;
 double ToneNext=0,RippleNext=0,KnockNext=0,Since=0;int32 RippleN=0;
 bool bFigShown=false,bRipple=false,bFlicker=false,bHand=false,bBucket=false,bMud=false,bCan=false;
 bool bSightNoted=false; // (in view and not seen: logged once a meeting)
 int32 MudNoted=0;       // (the mud where it stood in view and not seen: logged once for the meeting's night)
 FVector MudAt=FVector::ZeroVector;double MudYaw=0; // COW-TRACKS-20261122: where the mud is laid now (three-space, and its turn), for the plaster
 // The lift: the walker held, its view before, where the eye was.
 bool bHook=false;TWeakObjectPtr<AS47Walker> Hooked;TFunction<bool(double,const FVector2D&,const FVector2D&,FS47View&)> Prev;
 FVector StartEye=FVector::ZeroVector;double StartYaw=0,StartPitch=0,LiftK=0,LiftT=0;
 // A taking begun by it, until it is over (its terms then let go), and the night it was.
 bool bTakeOn=false;int32 TakeNight=0;
 // FIGURE-LIFE-20261122 (S47FigureLife, s47.scen.Life): its breath, sway and capped turn, the glide of its step, and how far it has reared
 // (0 to 1, eased: the rear never a jump). Not saved: shown again it starts still.
 S47FigureLife::FLife Life;double RearK=0;
};
namespace S47PumpPlayLocal
{
 // (FStrings made once: FindProp, Prop and the stock take them by reference, so that asking each frame makes no new string)
 const FString Body(TEXT("glimpse_pascagoula"));
 const FString BodyName(TEXT("pascagoula")); // the same body as a figure happening names it (Now.Variant: S47Hap::ShadeKind, road_glimpse)
 const FString Bucket(TEXT("pump_bucket"));
 const FString Hand(TEXT("pump_hand"));
 const FString Ripple(TEXT("pump_ripple"));
 const FString Mud(TEXT("pump_mud"));
 const FString Can(TEXT("pump_can"));
 const FString ThingId(TEXT("water"));
 const FString TroughId(TEXT("trough"));
 const FString RoomBounds(TEXT("room.bounds"));
 constexpr double SeeEvery=.1,SlowEvery=.25;
 // Seen: this near, this far off the view's middle; at its middle or its head (parts of its height, foot pivot on the ground: S47Tripo5).
 constexpr double PumpSeenM=25,PumpSeenDeg=34,PumpMidK=.6,PumpHeadK=.88;
 double PumpFigureH(){const S47Tripo5::FModel* Fm=S47Tripo5::Find(BodyName);return Fm?Fm->HeightM:1.5;}
 // The mud where it stood is seen when the line to any of its marks (its middle, the two hands, the grooves: FS47Pump::PartsOf, the
 // patch's own frame) is clear to this far over them, within MudSeenM and MudSeenDeg (as the grade's holes are seen at .15 m over theirs).
 const FVector MudMarks[]={FVector(0,0,0),FVector(-.32,0,-.1),FVector(.3,0,.05),FVector(.75,0,.05)};
 constexpr double MudSeenUpM=.2,MudSeenM=6,MudSeenDeg=55,MudTiltM=1;
 // What stops a line of sight, for the log (as FS47RoswellWorld::ClearSight traces it): the part and its owner, how far along, how high
 // over GroundY, and whether the eye starts inside it; Clear when nothing does. As ClearSight, it looks past the parts of an area not
 // shown now (SCEN-K-FIX3-20261122, AS47Web::OutOfArea: in d174 this named N1823, the old road's land, never drawn by the trough).
 bool FirstInArea(const AS47Web* Web,const FVector& From,const FVector& To,FCollisionQueryParams& Q,FHitResult& Hit,int32& Past)
 {
  UWorld* Wd=Web?Web->GetWorld():nullptr;
  for(int32 K=0;Wd&&K<12;++K)
  {
   if(!Wd->LineTraceSingleByChannel(Hit,S47Three::ToUE(From),S47Three::ToUE(To),ECC_Visibility,Q))return false;
   const UPrimitiveComponent* C=Hit.GetComponent();
   if(!C||!Web->OutOfArea(C))return true;
   Q.AddIgnoredComponent(C);++Past;
  }
  return false;
 }
 FString LineStops(const AS47Web* Web,const FVector& From,const FVector& To,double GroundY,const TCHAR* Clear)
 {
  FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47PumpSight),true);Q.bFindInitialOverlaps=true;int32 Past=0;
  const bool bStop=FirstInArea(Web,From,To,Q,Hit,Past);
  const FString Note=Past?FString::Printf(TEXT(" (past %d part(s) of an area not shown)"),Past):FString();
  if(!bStop)return FString(Clear)+Note;
  const UPrimitiveComponent* By=Hit.GetComponent();
  const FVector HitAt=S47Three::ToThree(FVector(Hit.ImpactPoint));
  return FString::Printf(TEXT("stops at %s of %s, %.1f m along, %.2f m over its ground%s%s"),By?*By->GetName():TEXT("?"),By&&By->GetOwner()?*By->GetOwner()->GetName():TEXT("?"),
   FVector::Distance(From,HitAt),HitAt.Y-GroundY,Hit.bStartPenetrating?TEXT(" (the eye is inside it)"):TEXT(""),*Note);
 }
 bool Daylight(double Clock){const double H=S47Hap::HourOf(Clock);return H>=6.2&&H<19.6;}
 FString Key(const TCHAR* What,int32 Night){return FString::Printf(TEXT("pump_%s_d%d"),What,Night);}
 // SCEN-DOSSIER-JN-20261122: into the dossier, once a key (FS47FreeformSession::TagEvidence refuses one it has)
 void DossierTag(FS47FreeformSession* F,const FString& K,S47Dossier::EType Type,int32 Night){if(F&&S47Dossier::LaterOwn())F->TagEvidence(K,S47Dossier::EKind::Claws,Type,Night);}
 // The bucket's three spots by the old house's kitchen table (road-local offsets, Y over the floor of plan 01): on the table top (the
 // tally book's table, h .90), on the floor by its corner, on the floor under the window by the bench.
 FVector BucketOff(int32 Spot){return Spot==0?FVector(-.35,.9,.12):Spot==1?FVector(.85,0,.75):FVector(-.9,0,.7);}
 // The lost time's own terms (FS47Taken::NextTerms): lifted in the light, ninety minutes to three hours, they come to where they were (at
 // the water: S47PumpPlay puts them at its edge), cold white-green, the set left on the ground.
 FS47TakenTerms Terms(){FS47TakenTerms T;T.MinMinutes=FS47Pump::MinutesMin;T.MaxMinutes=FS47Pump::MinutesMax;T.bLift=true;T.WakeMin=T.WakeMax=0;T.bHome=false;T.Light=FLinearColor(.78f,.92f,.86f);T.Leaves=1;return T;}
}

void FS47Happenings::DevPump(const FString& Place,int32 MetNight,bool bTook)
{
 if(!PumpW)PumpW=MakeShared<FS47PumpWorld>();
 PumpW->bTest=true;PumpW->DevPlace=Place;PumpS.Reset();
 const int32 Seed=M&&M->Freeform?M->Freeform->Seed():0;
 PumpW->Place=Place.IsEmpty()?FS47Pump::PlaceFor(Seed):Place;PumpW->PlaceSeed=Seed;
 double Wx=0,Wz=0;
 if(MetNight>0&&PumpWater(Wx,Wz))
 {
  // Where it would have stood for a player come from the south (as F10 and the test stand them): across the water.
  const FVector2D W(Wx,Wz);
  PumpS.DevMet(MetNight,bTook,FS47Pump::StandAt(W,W+FVector2D(0,6),FS47Pump::KindOf(PumpW->Place)));
 }
}
bool FS47Happenings::PumpTest() const{return PumpW.IsValid()&&PumpW->bTest;}
FString FS47Happenings::PumpPlace() const
{
 if(PumpW.IsValid()&&!PumpW->DevPlace.IsEmpty())return PumpW->DevPlace;
 return M&&M->Freeform?FS47Pump::PlaceFor(M->Freeform->Seed()):FString(FS47Pump::Places[0]);
}
bool FS47Happenings::PumpWater(double& OutX,double& OutZ) const
{
 // (the place kept for the seed when there is one: no string made each frame)
 const bool bKept=PumpW.IsValid()&&!PumpW->Place.IsEmpty();
 const FString Fresh=bKept?FString():PumpPlace();
 const FString& Id=bKept?PumpW->Place:Fresh;
 // The trough drifts (FS47Places::Stand): where it stands today; the tank is where it always is.
 if(M&&M->Freeform&&M->Freeform->Places&&M->Freeform->Places->Spot(Id,OutX,OutZ))return true;
 if(const FS47Places::FDef* D=FS47Places::Def(Id)){OutX=D->X;OutZ=D->Z;return true;}
 return false;
}
void FS47Happenings::PumpCastGround(TArray<S47Cast::FGround>& Out) const
{
 // COW-TRACKS-20261122: the four claw grooves in the mud (MudMarks' last, the patch turned toward the water as the morning draws it)
 // (where the morning laid it: nothing asked of the land and no string made unless the player stands at it)
 if(!PumpW||!PumpW->bMud||!M||!M->Player||!S47CowTracks::Enabled())return;
 const int32 Met=PumpS.MetNight();
 const FVector MudAt=PumpW->MudAt;
 if(Met<=0||FVector2D::Distance(FVector2D(MudAt.X,MudAt.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z))>S47CowTracks::OfferM)return;
 const FVector Grooves=MudAt+FQuat(FVector(0,1,0),PumpW->MudYaw).RotateVector(S47PumpPlayLocal::MudMarks[3]);
 const FString Water=PumpPlace();
 const FS47Places::FDef* D=FS47Places::Def(Water);
 S47Cast::FGround G;
 G.Ref=S47PumpPlayLocal::Key(TEXT("grooves"),Met);G.Kind=TEXT("pump");G.Place=D?FString(D->Title):Water;
 if(S47Dossier::LaterOwn()){G.TagKey=S47PumpPlayLocal::Key(TEXT("mud"),Met);G.Who=S47Dossier::EKind::Claws;}
 G.Shape=S47Cast::EShape::Claw;G.At=Grooves;G.Night=Met;
 // gone with the mud: the morning after the last night it keeps (FS47Pump::SignsDays, the nights roll at 08:00)
 G.Until=(Met+FS47Pump::SignsDays)*86400.+8*3600.;
 Out.Add(G);
}
bool FS47Happenings::PumpFigure(double& OutX,double& OutZ) const
{
 if(!PumpS.Up())return false;
 OutX=PumpS.Pos().X;OutZ=PumpS.Pos().Y;return true;
}
bool FS47Happenings::PumpCanSpot(double& OutX,double& OutZ) const
{
 // By the gas station's service bay: a metre out from its door onto the concrete, a little to the side.
 if(!M||!M->Freeform||!M->Freeform->EventPlaces)return false;
 const FS47EventPlace* G=M->Freeform->EventPlaces->Find(FS47Pump::Home);if(!G)return false;
 FVector2D Out(G->X-G->EntryX,G->Z-G->EntryZ);Out=Out.Size()>.1?Out/Out.Size():FVector2D(1,0);
 const FVector2D Side(-Out.Y,Out.X);
 OutX=G->EntryX+Out.X*1.1+Side.X*.6;OutZ=G->EntryZ+Out.Y*1.1+Side.Y*.6;return true;
}
void FS47Happenings::PumpStop()
{
 // Whatever it held is let go: the view, the hum, the drawn things; a taking it began keeps its own terms until it is over. At process
 // exit only the plain state (the object array may be gone, as FS47Happenings::Stop says).
 using namespace S47PumpPlayLocal;
 if(!PumpW)return;
 FS47PumpWorld& W=*PumpW;
 const bool bExit=IsEngineExitRequested()||GExitPurge;
 if(W.bHook&&!bExit)if(AS47Walker* Wk=W.Hooked.Get())Wk->CameraOverride=W.Prev;
 W.Prev=nullptr;W.Hooked.Reset();W.bHook=false;
 if(!bExit&&IsValid(M))
 {
  if(W.Buzz)W.Buzz->Stop(.2);
  if(W.bFlicker&&M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(0,TEXT("pump"));
  if(IsValid(M->Web.Get()))
  {
   // (hidden unless the happening on now has this same body for its own figure: one that has merely begun is no reason to leave it standing)
   if(W.bFigShown)if(FProp* P=FindProp(Body)){PropBeam(*P,FVector::ZeroVector,FVector::ZeroVector,0.,0.);PropSheen(*P,0,0.f);if(Now.Id.IsEmpty()||Now.Variant!=BodyName)ShowProp(*P,false);}
   const struct{bool bOn;const FString* Kind;} Drawn[]={{W.bRipple,&Ripple},{W.bHand,&Hand},{W.bBucket,&Bucket},{W.bMud,&Mud},{W.bCan,&Can}};
   for(const auto& D:Drawn)if(D.bOn)if(FProp* P=FindProp(*D.Kind))ShowProp(*P,false);
  }
  if(W.bTakeOn&&M->Freeform&&M->Freeform->Taken&&!M->Freeform->Taken->Busy())M->Freeform->Taken->NextTerms.Reset();
 }
 W.bBuzz=W.bFlicker=false;W.bFigShown=W.bRipple=W.bHand=W.bBucket=W.bMud=W.bCan=false;
 W.Life.Reset();W.RearK=0; // (FIGURE-LIFE-20261122)
}

void FS47Happenings::StepPump(double Dt)
{
 using namespace S47PumpPlayLocal;
 auto* F=M->Freeform.Get();
 if(!F||!M->World||!M->Web||!M->Player)return;
 if(!PumpW)PumpW=MakeShared<FS47PumpWorld>();
 FS47PumpWorld& W=*PumpW;
 const double Dtc=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.25):0.;
 W.Since+=Dtc;
 // A taking it began, over: its terms let go; the player is at the water, soaked to the knee (the record).
 if(W.bTakeOn&&F->Taken&&!F->Taken->Busy())
 {
  W.bTakeOn=false;F->Taken->NextTerms.Reset();
  double Wx=0,Wz=0,Px=0,Pz=0;
  if(PumpWater(Wx,Wz)&&PlayerRoad(Px,Pz)&&!Driving())
  {
   const int32 K=FS47Pump::KindOf(PumpPlace());
   FVector2D Dir(Px-Wx,Pz-Wz);const double D=Dir.Size();Dir=D>.1?Dir/D:FVector2D(0,-1);
   FVector At,Look;
   // The tank is round, seven metres across: at its edge on the player's side. The trough is a box 3.2 long (x) and .9 wide (z) with no
   // walk collision (FS47Places): on its broad side toward where the player stood, along it no further than it is long, a step clear of
   // its rim, never inside it.
   const FVector2D WakeOff=K==1?Dir*4.1:FVector2D(Dir.X*1.15,(Dir.Y<0?-1.:1.)*(.45+.8));
   if(D<60&&WorldOf(Wx+WakeOff.X,Wz+WakeOff.Y,At)&&WorldOf(Wx,Wz,Look))
   {
    M->Player->Place(At.X,At.Z,FMath::Atan2(-(Look.X-At.X),-(Look.Z-At.Z)));M->Player->SettleOnFloor();M->Player->Pitch=-.25;
   }
   F->RecordEvidence(Key(TEXT("taken"),W.TakeNight),FS47Pump::TakenRecord(S47Hap::ClockText(F->Clock()),K));
   Deed(TEXT("You came to standing in the water's mud."));
   UE_LOG(LogS47Pump,Display,TEXT("S47: pump: the lost time is over (night %d); the player at the water's edge, %.0f m from it before"),W.TakeNight,D);
   M->RequestAutosave();
  }
 }
 if(!FS47Pump::Enabled()){PumpStop();return;}
 const double Clock=F->Clock(),H=HourOfNight(Clock);
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const bool bLive=W.bTest||(F->RulesLive()&&!F->InTutorial());
 // Nothing of it outside the nights it has (the signs from 31, its own to 42) and the days its traces last: no question asked at all.
 const int32 Met=PumpS.MetNight();
 const bool bSignsNight=bLive&&FS47Pump::SignsFor(F->Seed(),Night); // (SCEN-JN-EARLY-20261122: and week three's, in a game with its nights there)
 const bool bTraces=(Met>0&&(Night<=Met+FS47Pump::SignsDays||!PumpS.Reported(Met)))||FS47Pump::CanAtBay(Night,H,PumpS.TookNight(),PumpS.CanFound());
 if(!bLive||(!bSignsNight&&!bTraces&&!PumpS.Up()&&!W.bTakeOn))
 {
  if(W.bBuzz||W.bFigShown||W.bRipple||W.bHand||W.bBucket||W.bMud||W.bCan||W.bHook)PumpStop();
  return;
 }
 const bool bSlow=W.Since>=W.SlowNext;
 if(bSlow)W.SlowNext=W.Since+SlowEvery;
 // Outside its own hours, or on an open night that is not its own (FS47Pump::Step would refuse it at once), with nothing of it under way,
 // only the slow questions (the signs, the traces, the report) are asked.
 const bool bBusy=PumpS.Up()||PumpS.Phase()==FS47Pump::EPhase::Hum||W.bTakeOn||W.bHook
  ||(FS47Pump::NightOpen(Night)&&FS47Pump::HourOpen(H)&&(W.bTest||FS47Pump::HisNight(F->Seed(),Night)));
 if(!bBusy&&!bSlow)return;
 if(W.PlaceSeed!=F->Seed()||W.Place.IsEmpty()){W.Place=W.DevPlace.IsEmpty()?FS47Pump::PlaceFor(F->Seed()):W.DevPlace;W.PlaceSeed=F->Seed();}
 const FString& PlaceId=W.Place;const int32 Kind=FS47Pump::KindOf(PlaceId);
 double Wx=0,Wz=0;
 if(!PumpWater(Wx,Wz))return;
 double Px=0,Pz=0;const bool bWhere=PlayerRoad(Px,Pz);
 const FVector2D Player(Px,Pz),Water(Wx,Wz);
 // Far from the water with nothing of it under way: the slow questions only (the kitchen, the bay and SARO are a long way off).
 if(!bSlow&&!PumpS.Up()&&PumpS.Phase()!=FS47Pump::EPhase::Hum&&!W.bTakeOn&&!W.bHook&&(!bWhere||FVector2D::Distance(Player,Water)>200))return;
 const auto Clk=[Clock]{return S47Hap::ClockText(Clock);}; // (made only when something is kept)
 FS47Flashlight* Lamp=M->Night?M->Night->Flashlight.Get():nullptr;
 US47Audio* A=IsValid(M->Audio)?M->Audio.Get():nullptr;
 // The water's own height (the seated ground of the trough or the tank), for what is drawn on it.
 double WaterY=0;bool bWaterY=false;
 {
  FVector Sw;bool bSeated=false;
  if(F->Places&&F->Places->Stand(PlaceId,Sw,bSeated)){WaterY=Sw.Y;bWaterY=true;}
 }
 // ---------------------------------------------------------------- 1 the signs, from night 31
 if(bSignsNight&&bWhere&&bSlow)
 {
  // The bucket in the old house's kitchen (V2 with its furniture, drawn where the house is: SARO's ground), somewhere else each night.
  bool bBucketOn=false;
  if(M->Web->Area()==TEXT("saro")&&S47FarmHouseV2::Has()&&S47FarmHouseV2::FurnitureHere())
  {
   const int32 Spot=FS47Pump::BucketSpot(F->Seed(),Night);
   const FVector Road=S47FarmHouseV2::KitchenTable()+BucketOff(Spot);
   const double ToTable=FVector2D::Distance(Player,FVector2D(Road.X,Road.Z));
   if(ToTable<45)if(FProp* P=Prop(Bucket))
   {
    const FVector At=S47FarmWorld::RoadToArea(TEXT("saro"),Road);
    PoseProp(*P,At,.7+Spot*1.9);ShowProp(*P,true);W.bBucket=bBucketOn=true;
    if(PumpS.BucketSeen()!=Night&&!Driving()&&ToTable<3.2&&SeenLit(At+FVector(0,.2,0),4,45,0))
    {
     const bool bAgain=PumpS.BucketSeen()>0&&F->HasFinding(TEXT("pump_bucket"));
     if(bAgain)F->AppendFinding(TEXT("pump_bucket"),FS47Pump::BucketRecord(Clk(),Spot,true));
     else F->RecordEvidence(TEXT("pump_bucket"),FS47Pump::BucketRecord(Clk(),Spot,false));
     PumpS.SawBucket(Night);
     if(!bAgain)Deed(TEXT("You found a bucket in the old house's kitchen with its handle bent flat."));
     UE_LOG(LogS47Pump,Display,TEXT("S47: pump: the bucket seen in the kitchen (spot %d, night %d)%s"),Spot,Night,bAgain?TEXT(", moved again"):TEXT(""));
     M->RequestAutosave();
    }
   }
   // The tally book on the kitchen table names the water twice, the same clock in two hands (from night 33; SCEN-JN-EARLY-20261122: from 15).
   const FVector T=S47FarmHouseV2::KitchenTable();
   if(FS47Pump::TallyFor(F->Seed(),Night)&&!PumpS.TallyRead()&&!Driving()&&FVector2D::Distance(Player,FVector2D(T.X,T.Z))<2.4
    &&SeenLit(S47FarmWorld::RoadToArea(TEXT("saro"),T+FVector(0,.92,0)),3.5,40,0))
   {
    PumpS.ReadTally();
    F->RecordEvidence(TEXT("pump_tally"),FS47Pump::TallyRecord(Kind,FS47Pump::TallyMinutes(F->Seed())));
    Deed(TEXT("You read the last lines of the tally book on the kitchen table."));
    if(F->Places&&FS47Places::Def(PlaceId))F->Places->Hear(PlaceId);
    UE_LOG(LogS47Pump,Display,TEXT("S47: pump: the tally book names %s twice at %s"),*PlaceId,*FS47Pump::ClockOf(FS47Pump::TallyMinutes(F->Seed())));
    M->RequestAutosave();
   }
  }
  if(!bBucketOn&&W.bBucket){W.bBucket=false;if(FProp* P=FindProp(Bucket))ShowProp(*P,false);}
  // The wet hand on the trough's rim (the trough wherever the meeting is: its water is where they come for).
  double Tx=0,Tz=0;bool bHandOn=false;
  if(F->Places&&F->Places->Spot(TroughId,Tx,Tz))
  {
   const double ToTrough=FVector2D::Distance(Player,FVector2D(Tx,Tz));
   FVector RimAt;
   if(ToTrough<90&&WorldOf(Tx,Tz+.4,RimAt))if(FProp* P=Prop(Hand))
   {
    FVector Sw;bool bSeated=false;
    if(F->Places->Stand(TroughId,Sw,bSeated))RimAt.Y=Sw.Y;
    RimAt.Y+=.645;
    PoseProp(*P,RimAt,0);ShowProp(*P,true);W.bHand=bHandOn=true;
    if(!PumpS.HandFound()&&!Driving()&&ToTrough<4.2&&SeenLit(RimAt+FVector(0,.05,0),5,50,0))
    {
     PumpS.FoundHand();
     F->RecordEvidence(TEXT("pump_hand"),FS47Pump::HandRecord(Clk()));
     PumpS.Box(FS47Pump::EBox::Ground,Night);S47PumpPlayLocal::DossierTag(F,S47PumpPlayLocal::Hand,S47Dossier::EType::Ground,Night);
     Deed(TEXT("You found the wet print of a broad hand on the trough's rim."));
     UE_LOG(LogS47Pump,Display,TEXT("S47: pump: the hand on the trough's rim found (night %d)"),Night);
     M->RequestAutosave();
    }
   }
  }
  if(!bHandOn&&W.bHand){W.bHand=false;if(FProp* P=FindProp(Hand))ShowProp(*P,false);}
 }
 else if(!bSignsNight||!bWhere)
 {
  if(W.bBucket){W.bBucket=false;if(FProp* P=FindProp(Bucket))ShowProp(*P,false);}
  if(W.bHand){W.bHand=false;if(FProp* P=FindProp(Hand))ShowProp(*P,false);}
 }
 // ---------------------------------------------------------------- 2 to 5 the hum, the meeting and the choices
 FS47Pump::FIn In;In.Seed=F->Seed();In.Night=Night;In.Hour=H;In.bForced=W.bTest;In.bLive=bLive;In.Kind=Kind;
 In.Player=bWhere?Player:FVector2D(1e9,1e9);In.Water=Water;
 const bool bIndoors=!Outdoors();
 In.bOnFoot=bWhere&&!Driving()&&!bIndoors&&!FS47FieldRadio::InSaroBuilding(M);
 // Nothing else holds the ground (the test's night keeps the night's own events from refusing it: the Happenings' own draws still run).
 In.bGroundFree=(Now.Id.IsEmpty()||W.bTest)&&!(F->Taken&&F->Taken->Busy())&&!FS47WeekCase::HoldsFarm(M)&&!FS47WeekCasePost::HoldsPlace(M)&&!(F->FarmSite&&F->FarmSite->VisitWantsGround());
 // The county's tiers where the player stands (S47NightTiers::AtPlace: seen from Glimpse, near from Full), the night's danger count (its
 // coming at the player is the night's dangerous meeting; the week may allow two), who sees what: asked SeeEvery, kept between.
 const bool bSee=W.Since>=W.SeeNext;
 if(bSee)
 {
  W.SeeNext=W.Since+SeeEvery;
  const double HourOfDay=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;
  const bool bAway=S47NightTiers::AwayOutdoors(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,Driving(),[bIndoors]{return bIndoors;});
  const ES47Allowed Tier=S47NightTiers::AtPlace(HourOfDay,Night,bAway);
  W.bGlimpse=uint8(Tier)>=uint8(ES47Allowed::Glimpse);W.bFull=Tier==ES47Allowed::Full;
  int32 Limit=1;
  if(F->Director&&M->Rhythm){FS47RhythmNow Rn;F->Director->FillRhythm(Rn);Limit=M->Rhythm->Data().DangerLimit(Rn.Day,Rn.AssessDay);}
  const int32 Tonight=F->Director?F->Director->DangerTonight():0;
  W.bDangerOk=Limit<0||Tonight<Limit;
 }
 In.bGlimpse=W.bGlimpse;In.bFull=W.bFull;In.bDangerOk=W.bDangerOk;
 // The truck standing in this area, near the water, with the can in its kit.
 FVector TruckAt3=FVector::ZeroVector;
 if(FS47Truck* T=M->World->TruckHere();T&&!Driving())
 {
  double Tx=0,Tz=0;
  if(RoadOfWorld(T->Position,Tx,Tz)&&FVector2D::Distance(FVector2D(Tx,Tz),Water)<=FS47Pump::TruckM){In.bTruck=true;In.Truck=FVector2D(Tx,Tz);TruckAt3=T->Position;}
 }
 In.bThing=F->InventoryCount(ThingId)>0;
 // Running, at the truck's door is under its roof: the player is in it a moment later.
 In.bRoof=Driving()||bIndoors||(PumpS.Ran()&&In.bTruck&&FVector2D::Distance(Player,In.Truck)<2.6);
 // Seen: in the view, nothing between (its own dim pale reads in the dark at its few metres, below); the lamp held on it.
 // (d173 test, 22 November: "it stands across the water and is seen" failed, the player 5.9 m off and turned to it, by its own light,
 // nothing drawn on the line: the trough's rim half a metre under it, its post and salt block metres to the side. One point .9 m up a 1.5 m
 // figure was the whole question.) Its middle or its head: either clear is the figure seen, as a player sees a short, broad shape over a
 // trough's rim or the brush; its own body is named as not in its own way, as every other figure's is.
 FVector FigAt=FVector::ZeroVector;
 const bool bFig=PumpS.Up()&&WorldOf(PumpS.Pos().X,PumpS.Pos().Y,FigAt);
 if(!bFig){W.bSeen=W.bLit=false;}
 else if(bSee&&FindProp(Body)&&M->Night)
 {
  const FS47Cam Cam=M->Night->GlimpseIn(true).Cam;
  const double FigH=PumpFigureH();
  const FVector Mid=FigAt+FVector(0,FigH*PumpMidK,0),Head=FigAt+FVector(0,FigH*PumpHeadK,0);
  W.bSeen=SeenLit(Cam,Mid,PumpSeenM,PumpSeenDeg,LitOwn,*Body)||SeenLit(Cam,Head,PumpSeenM,PumpSeenDeg,LitOwn,*Body);W.bLit=false;
  if(Lamp&&Lamp->bOn&&!Lamp->Dead()&&W.bSeen)
  {
   const FVector To=Mid-Cam.Pos;
   const double Off=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Cam.Forward.GetSafeNormal(),To.GetSafeNormal()),-1.,1.)));
   W.bLit=To.Size()<=FS47Pump::LampM&&Off<=FS47Pump::LampDeg;
  }
  // In view and not seen, once a meeting: what stopped the line, in the log (the d173 FAIL said nothing of why).
  if(!W.bSeen&&!W.bSightNoted&&S47Facing(Cam,Mid,PumpSeenM,PumpSeenDeg))
  {
   W.bSightNoted=true;
   // (the figure's own body has no collision: FS47Happenings::Prop)
   const FString Why=LineStops(M->Web.Get(),Cam.Pos,Mid,FigAt.Y,TEXT("is clear to its middle"));
   UE_LOG(LogS47Pump,Display,TEXT("S47: pump: in view %.1f m off and not seen: the eye %.2f m over its ground, the line to its middle %s"),FVector::Distance(Cam.Pos,Mid),Cam.Pos.Y-FigAt.Y,*Why);
  }
 }
 In.bSeen=W.bSeen;In.bLit=W.bLit&&Lamp&&Lamp->bOn;
 In.bRecording=F->Tape&&F->Tape->Recording();
 // SNEAK-STAGED-20261202 (s47.scen.SneakStaged with s47.scen.Sneak): how plainly it makes the player out, on foot (crouched, lamp off: less)
 // (the player's own feet, measured here: faster than a creep and the bonus is gone, as ScenSeen has it)
 static FVector2D FeetWas(1e9,1e9);static double FeetMps=0;
 if(FeetWas.X<1e8&&Player.X<1e8&&Dt>0)FeetMps+=(FVector2D::Distance(Player,FeetWas)/Dt-FeetMps)*FMath::Min(1.,Dt*6.);
 FeetWas=bWhere?Player:FVector2D(1e9,1e9);
 In.SeenK=In.bOnFoot&&M->Player?S47Sneak::ScenSeen(M->Player->Sneak(),Lamp&&Lamp->bOn&&!Lamp->Dead(),FeetMps,S47Sneak::ScenOn()&&S47Sneak::StagedOn()):1.;
 // The gate is asked only on the frame it catches up (it logs and counts each question): FS47Pump::Step's own test, the same distance from
 // the same spot, nothing ending it first, so once a meeting. (TakeNow asks it again from nothing, as every taking does.) SCEN-JN-EARLY-20261122:
 // never asked before night 22 (week three's nights): no taking then, whatever it would say.
 if(PumpS.Phase()==FS47Pump::EPhase::Coming&&S47EarlyJN::MayTake(Night)&&In.bGroundFree&&!In.bRoof&&FVector2D::Distance(In.Player,PumpS.Pos())<=FS47Pump::CaughtFor(In.SeenK)&&F->Taken)In.bTakeOk=F->Taken->Gate(false);
 const FS47Pump::EPhase Was=PumpS.Phase();
 const FS47Pump::FOut O=PumpS.Step(Dt,In);
 // CRYPTID-QUIET-20261203 (S47Cryptid): from the hum on, the quiet round the water (its body where it stands, for the photograph)
 {
  const FS47Pump::EPhase CqPh=PumpS.Phase();
  if(bWhere&&FVector2D::Distance(Player,Water)<600&&CqPh!=FS47Pump::EPhase::Off&&CqPh!=FS47Pump::EPhase::Waiting&&CqPh!=FS47Pump::EPhase::Done)
  {
   FVector CqAt;
   if(PumpS.Up()&&WorldOf(PumpS.Pos().X,PumpS.Pos().Y,CqAt))S47Cryptid::Hold(TEXT("pump"),CqAt,uint8(S47Cryptid::FBody|S47Cryptid::FYield));
   else if(WorldOf(Water.X,Water.Y,CqAt))S47Cryptid::Hold(TEXT("pump"),CqAt,uint8(S47Cryptid::FYield));
  }
 }
 if(PumpS.Phase()!=Was)
  UE_LOG(LogS47Pump,Display,TEXT("S47: pump phase %s -> %s, night %d %s, at %s, the player %.0f m from the water%s%s"),FS47Pump::PhaseName(Was),FS47Pump::PhaseName(PumpS.Phase()),Night,*Clk(),*PlaceId,
   FVector2D::Distance(Player,Water),In.bGlimpse?(In.bFull?TEXT(" (tier full)"):TEXT(" (tier glimpse)")):TEXT(" (tier hint)"),In.bDangerOk?TEXT(""):TEXT(" (the night's danger spent)"));
 if(O.bAppear||O.bStep||O.bAtTruck)W.SeeNext=0; // (where it stands has changed: seen or not is asked again at once)
 const bool bFigNow=PumpS.Up()&&WorldOf(PumpS.Pos().X,PumpS.Pos().Y,FigAt);
 const FVector Ear=PlayerAt()+FVector(0,M->Player->Eye,0);
 // ---- 2 the hum: the orbs' electrical hum where it is (or over the water), and a low tone that slides ----
 {
  FVector Src=Ear;
  if(bFigNow)Src=FigAt+FVector(0,1.,0);
  else if(WorldOf(Wx,Wz,Src)){if(bWaterY)Src.Y=WaterY;Src.Y+=1.;}
  if(O.bHumOn&&A)
  {
   if(!W.Buzz)W.Buzz=MakeShared<FS47OrbBuzz>();
   W.Buzz->Frame(A,true,Src,Ear,O.Hum,Dtc);W.bBuzz=true;
   if(W.Since>=W.ToneNext&&FVector::Distance(Src,Ear)<40)
   {
    W.ToneNext=W.Since+.78;
    const float Hz=float(88.+46.*O.Pitch);
    A->Beep(Hz,1.f,float(.045*O.Hum),0.f,TEXT("sine"));A->Beep(Hz*2.f,.9f,float(.016*O.Hum),.05f,TEXT("sine"));
   }
   if(Lamp&&!W.bFlicker){W.bFlicker=true;Lamp->Flicker(.35,TEXT("pump"));}
  }
  else if(W.bBuzz){W.bBuzz=false;if(W.Buzz)W.Buzz->Stop(.6);if(Lamp&&W.bFlicker){W.bFlicker=false;Lamp->Flicker(0,TEXT("pump"));}}
  // The water moving with no wind: rings on the trough's skin, one ring more each beat; the tank knocks inside.
  const bool bNearWater=bWhere&&FVector2D::Distance(Player,Water)<45;
  if(O.bHumOn&&bNearWater&&Kind==0)
  {
   FVector Skin;
   if(WorldOf(Wx,Wz,Skin))if(FProp* P=Prop(Ripple))
   {
    if(bWaterY)Skin.Y=WaterY;
    PoseProp(*P,Skin+FVector(0,.636,0),0);ShowProp(*P,true);
    if(!W.bRipple){W.bRipple=true;W.RippleN=0;W.RippleNext=0;}
    if(W.Since>=W.RippleNext){W.RippleNext=W.Since+.42;W.RippleN=(W.RippleN+1)%(FS47Pump::RippleRings+1);PropPartsUpTo(*P,W.RippleN*FS47Pump::RippleSegs);}
   }
  }
  else if(W.bRipple){W.bRipple=false;if(FProp* P=FindProp(Ripple))ShowProp(*P,false);}
  if(O.bHumOn&&bNearWater&&Kind==1&&A&&W.Since>=W.KnockNext)
  {
   W.KnockNext=W.Since+1.5+FMath::FRand();
   FVector Wall;
   if(WorldOf(Wx,Wz,Wall))
   {
    FVector2D Dir(Px-Wx,Pz-Wz);Dir=Dir.Size()>.1?Dir/Dir.Size():FVector2D(1,0);
    FS47Sound S;S.At=Wall+FVector(Dir.X*3.4,.6,Dir.Y*3.4);S.Gain=.32f;S.Rate=.55f+.1f*FMath::FRand();S.Lp=1300;
    A->Sfx(TEXT("metalTap"),S);
   }
  }
 }
 if(O.bHumStart)
 {
  F->RecordEvidence(Key(TEXT("hum"),Night),FS47Pump::HumRecord(Clk(),Kind,false));
  UE_LOG(LogS47Pump,Display,TEXT("S47: pump: the hum begins at %s (night %d %s)%s"),*PlaceId,Night,*Clk(),In.bGlimpse?TEXT(""):TEXT(", before the glimpse tier: only the hum"));
  M->RequestAutosave();
 }
 if(O.bDogs)
 {
  // The far dogs, barking and cut off mid-bark; then the night goes quiet. (Then the real whimpers and the panting: DOG-REAL-20261123.)
  if(A)
  {
   FVector2D Away(Px-Wx,Pz-Wz);Away=Away.Size()>.1?Away/Away.Size():FVector2D(0,-1);
   const FVector Far=Ear+FVector(Away.X*150.,0,Away.Y*150.);
   FS47Sound S;S.At=Far;S.Gain=.34f;S.Rate=.95f;S.Lp=2200;A->Sfx(TEXT("dog0"),S);
   FS47Sound C;C.At=Far+FVector(18,0,-9);C.Gain=.38f;C.Rate=1.02f;C.Lp=2200;C.When=.75f;C.Dur=.3f;A->Sfx(TEXT("dog1"),C);
   if(A->Night.IsValid())A->Night->Hush(14,.04,.6,4);
   // DOG-REAL-20261123: then they lie down and whimper far off, one after the other, and one pants; real recordings (s47.audio.DogReal 0: the cut-off bark and the silence only)
   if(S47DogReal::Enabled())
   {
    const FString W1=S47DogReal::Whimper(A->Buf,TEXT("")),W2=S47DogReal::Whimper(A->Buf,TEXT("")),Pn=S47DogReal::Pant(A->Buf);
    if(!W1.IsEmpty()){FS47Sound P1;P1.At=Far+FVector(6,0,-4);P1.Gain=.3f;P1.Rate=.97f;P1.Lp=2400;P1.When=1.8f;A->Sfx(W1,P1);}
    if(!W2.IsEmpty()){FS47Sound P2;P2.At=Far+FVector(-14,0,6);P2.Gain=.24f;P2.Rate=.92f;P2.Lp=2200;P2.When=4.6f;A->Sfx(W2,P2);}
    if(!Pn.IsEmpty()){FS47Sound P3;P3.At=Far+FVector(10,0,2);P3.Gain=.16f;P3.Rate=.96f;P3.Lp=2000;P3.When=7.5f;A->Sfx(Pn,P3);}
   }
  }
  F->RecordEvidence(Key(TEXT("dogs"),Night),FS47Pump::DogsRecord(Clk()));
  PumpS.Box(FS47Pump::EBox::Animals,Night);S47PumpPlayLocal::DossierTag(F,Key(TEXT("dogs"),Night),S47Dossier::EType::Animals,Night);
  UE_LOG(LogS47Pump,Display,TEXT("S47: pump: the far dogs cut off, the night hushed (night %d %s)"),Night,*Clk());
 }
 if(O.bTape)
 {
  F->RecordEvidence(Key(TEXT("tape"),Night),FS47Pump::TapeRecord(Clk()));
  PumpS.Box(FS47Pump::EBox::Tape,Night);S47PumpPlayLocal::DossierTag(F,Key(TEXT("tape"),Night),S47Dossier::EType::Tape,Night);
  UE_LOG(LogS47Pump,Display,TEXT("S47: pump: the hum on the field recorder (night %d)"),Night);
  M->RequestAutosave();
 }
 // ---- 3 the meeting: it stands in a cut of the lamp, across the water ----
 if(O.bAppear)
 {
  W.bSightNoted=false;
  if(Lamp){Lamp->Flicker(.7,TEXT("pump"));W.bFlicker=true;Lamp->FlickerOut(.55);}
  if(A)A->Beep(42.f,.6f,.2f,0.f,TEXT("sine"));
  const bool bBody=Prop(Body)!=nullptr;
  UE_LOG(LogS47Pump,Display,TEXT("S47: pump: it stands across the water at %.1f %.1f, %.1f m from the player%s"),PumpS.Pos().X,PumpS.Pos().Y,FVector2D::Distance(Player,PumpS.Pos()),
   bBody?TEXT(""):TEXT(": no body for it in this build (Tom's Tripo5 figures are private), nothing is drawn"));
 }
 if(FProp* P=FindProp(Body))
 {
  if(PumpS.Up()&&bFigNow)
  {
   // Facing the player, or the truck once it wants the can; rearing back and up with its claws in the lamp.
   const FVector Target=PumpS.FacesTruck()&&In.bTruck?TruckAt3:PlayerAt();
   const FVector To=Target-FigAt;const double Yaw=FMath::Atan2(To.X,To.Z);
   FVector Foot=FigAt;FQuat Tilt=FQuat::Identity;
   // FIGURE-LIFE-20261122: with the eye near (and s47.scen.Life), its breath and slow sway, the turn from the player to the truck over a
   // couple of seconds (never at once), the step in a cut of the lamp a half-second lunge from still to still leaning in (a cut to the
   // truck's side is drawn there at once), and the rear eased up and back over a third of a second. Otherwise exactly as before.
   if(S47FigureLife::Live(S47FigureLife::Enabled(),true,FVector::Distance(Ear,FigAt)))
   {
    W.Life.Use(S47FigureLife::EKind::Pascagoula,S47FigureLife::SeedFor(F->Seed(),S47FigureLife::EKind::Pascagoula,0));
    const double RearTo=PumpS.Rearing()?1.:0.;
    if(!W.Life.Ready())W.RearK=RearTo;
    else{const double Rs=(FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.5):0.)/.33;W.RearK=RearTo>W.RearK?FMath::Min(RearTo,W.RearK+Rs):FMath::Max(RearTo,W.RearK-Rs);}
    const double Rk=FMath::SmoothStep(0.,1.,W.RearK);
    // (the rear's axis is the body's own side as it is drawn, so that it rears back, not aside, while it is still turning)
    const double FacedYaw=W.Life.Ready()?W.Life.Pose().Yaw:Yaw;
    Foot.Y+=.12*Rk;
    if(Rk>0)Tilt=FQuat(S47FigureLife::Ry(FacedYaw).RotateVector(FVector(1,0,0)),-.16*Rk);
    if(W.Life.Step(Dt,Foot,Yaw,Tilt)){const S47FigureLife::FPose& L=W.Life.Pose();PoseLife(*P,L.Foot,L.Yaw,L.Tilt,L.Scale);}
   }
   else
   {
    W.Life.Reset();W.RearK=PumpS.Rearing()?1.:0.;
    if(PumpS.Rearing()){Foot.Y+=.12;Tilt=FQuat(FQuat(FVector(0,1,0),Yaw).RotateVector(FVector(1,0,0)),-.16);}
    PoseProp(*P,Foot,Yaw,Tilt);
   }
   ShowProp(*P,true);
   // Its own dim pale, on it alone (the ground and the sky untouched): a grey shape at its few metres in the dark; in the lamp, more.
   const FVector Flat=FVector(Ear.X-FigAt.X,0,Ear.Z-FigAt.Z).GetSafeNormal();
   const double Pale=Daylight(Clock)?0.:PumpS.Rearing()?1100.:380.;
   PropBeam(*P,FigAt+Flat*3.5+FVector(0,4.,0),FigAt+FVector(0,.8,0),Pale,1.2);
   PropSheen(*P,0x8f9488,Daylight(Clock)?0.f:.06f);
   W.bFigShown=true;
  }
  else if(W.bFigShown)
  {
   // (the usual end here is another happening beginning, which ends the meeting: hidden unless that one has this same body for its figure)
   W.bFigShown=false;W.Life.Reset();W.RearK=0;
   PropBeam(*P,FVector::ZeroVector,FVector::ZeroVector,0.,0.);PropSheen(*P,0,0.f);
   if(Now.Id.IsEmpty()||Now.Variant!=BodyName)ShowProp(*P,false);
  }
 }
 if(O.bSeenNow)
 {
  const double Away=FVector2D::Distance(Player,PumpS.Pos());
  F->RecordEvidence(Key(TEXT("seen"),Night),FS47Pump::SeenRecord(Clk(),Kind,Away));
  PumpS.Box(FS47Pump::EBox::Shape,Night);S47PumpPlayLocal::DossierTag(F,Key(TEXT("seen"),Night),S47Dossier::EType::Shape,Night);
  Deed(TEXT("You saw something short and broad standing across the water."));
  UE_LOG(LogS47Pump,Display,TEXT("S47: pump: seen at %.1f m (%d times in the game)"),Away,PumpS.Sightings());
  M->RequestAutosave();
 }
 if(O.bTurn)
 {
  F->AppendFinding(Key(TEXT("seen"),Night),FS47Pump::TurnLine());
  if(A&&bFigNow){FS47Sound S;S.At=FigAt+FVector(0,.3,0);S.Gain=.5f;S.Rate=.55f;S.Lp=900;A->Sfx(TEXT("thudSoft"),S);}
  UE_LOG(LogS47Pump,Display,TEXT("S47: pump: it turns from the player to the truck (the can: %d in the kit)"),F->InventoryCount(ThingId));
 }
 if(O.bAtTruck)
 {
  if(Lamp)Lamp->FlickerOut(.45);
  if(A&&In.bTruck)
  {
   FS47Sound S;S.At=TruckAt3+FVector(0,1.,0);S.Gain=.42f;S.Rate=1.35f;S.Lp=3000;A->Sfx(TEXT("metalTap"),S);
   FS47Sound S2=S;S2.When=.22f;S2.Rate=1.1f;A->Sfx(TEXT("metalTap"),S2);
   FS47Sound S3=S;S3.When=.5f;S3.Gain=.3f;S3.Rate=1.5f;A->Sfx(TEXT("doorMetal"),S3);
  }
  UE_LOG(LogS47Pump,Display,TEXT("S47: pump: it is at the truck's side, the rack rattles"));
 }
 // ---- 4 the choices ----
 if(O.bClaws)
 {
  const double Away=FVector2D::Distance(Player,PumpS.Pos());
  F->RecordEvidence(Key(TEXT("claws"),Night),FS47Pump::ClawsRecord(Clk(),Away));
  PumpS.Box(FS47Pump::EBox::Shape,Night);S47PumpPlayLocal::DossierTag(F,Key(TEXT("claws"),Night),S47Dossier::EType::Shape,Night);
  const double Points=FS47Pump::AttentionFor(F->Seed(),Night);
  const double Before=F->Attention?F->Attention->Score():0.;
  if(F->Attention)F->Attention->Add(Points,TEXT("pump: the lamp on it"));
  if(A&&bFigNow)
  {
   for(int32 I=0;I<3;++I){FS47Sound S;S.At=FigAt+FVector(0,1.1,0);S.Gain=.38f;S.Rate=2.1f+.2f*I;S.Lp=4200;S.When=.07f*I;A->Sfx(TEXT("metalTap"),S);}
   A->Beep(64.f,.8f,.16f,0.f,TEXT("sine"));
  }
  if(Lamp){Lamp->Flicker(.85,TEXT("pump"));W.bFlicker=true;}
  Deed(TEXT("You put the lamp on it."));
  UE_LOG(LogS47Pump,Display,TEXT("S47: pump: the lamp on it at %.1f m: it rears, the claws up; their attention %.1f -> %.1f (+%.1f)"),Away,Before,F->Attention?F->Attention->Score():0.,Points);
  M->RequestAutosave();
 }
 if(O.bCome)
 {
  if(F->Director)F->Director->NoteDanger(); // the night's dangerous meeting
  if(F->Attention)F->Attention->Add(1.5,TEXT("pump: it came"));
  F->RecordEvidence(Key(TEXT("came"),Night),FS47Pump::CameRecord(Clk()));
  UE_LOG(LogS47Pump,Display,TEXT("S47: pump: it comes at the player, counted as tonight's dangerous meeting (%d tonight)"),F->Director?F->Director->DangerTonight():0);
 }
 // SNEAK-STAGED-20261202: felt: low and dark it cannot make the player out plainly as it comes (a heartbeat), and it gives up on them
 if(O.bUnsure)
 {
  S47Felt::DangerThought(M,S47SetsQuiet::Say(TEXT("It's looking for me. Stay down, lamp off.")));
  S47Rumble::Pulse(M,.45f,.5f,S47Rumble::Heartbeat);
  UE_LOG(LogS47Pump,Display,TEXT("S47: pump: it comes at a player it cannot make out plainly (share %.2f)"),In.SeenK);
  UE_LOG(LogS47Pump,Display,TEXT("S47: scen K seen late (low, dark): share %.2f (s47.scen.SneakStaged)"),In.SeenK); // SNEAK-REST-20261204: the shared line for N-14's test
 }
 if(O.bLostLow)
 {
  Deed(TEXT("You kept low in the dark until it gave up on you."));
  S47Felt::DangerThought(M,S47SetsQuiet::Say(TEXT("It lost me in the dark.")));
  if(!FigAt.IsNearlyZero())S47SetsQuiet::AllClear(M,FigAt,false,false); // DREAD-SETS-20261202: heard going, not said
  S47Rumble::Pulse(M,.3f,.8f,S47Rumble::Low);
  UE_LOG(LogS47Pump,Display,TEXT("S47: pump: it lost the low, dark player and gave up"));
 }
 if(O.bStep)
 {
  if(In.SeenK<1.&&M->Player)S47Rumble::Pulse(M,.3f,.25f,S47Rumble::Heartbeat); // SNEAK-STAGED: each step it takes toward the hidden player
  if(Lamp)Lamp->FlickerOut(.32);
  if(A&&bFigNow){FS47Sound S;S.At=FigAt+FVector(0,.2,0);S.Gain=.55f;S.Rate=.5f;S.Lp=800;A->Sfx(TEXT("thudSoft"),S);}
  UE_LOG(LogS47Pump,Display,TEXT("S47: pump: a step nearer, %.1f m from the player"),FVector2D::Distance(Player,PumpS.Pos()));
 }
 if(O.bLift)
 {
  const FString K=Key(TEXT("lift"),Night);
  if(!F->HasFinding(K))F->RecordEvidence(K,FS47Pump::LiftRecord(Clk(),1));
  else F->AppendFinding(K,TEXT(" It happened twice."));
  if(A)A->Beep(34.f,1.6f,.26f,0.f,TEXT("sine"));
  UE_LOG(LogS47Pump,Display,TEXT("S47: pump: running, the player is lifted (%d of %d)"),PumpS.Lifts(),FS47Pump::MostLifts);
 }
 // The lift's hold on the view: the eye up a hand's breadth, the look held, the legs gone, for LiftSeconds.
 W.LiftT=PumpS.LiftAge();
 if(PumpS.LiftOn()&&!W.bHook&&!(F->Taken&&F->Taken->Busy()))
 {
  AS47Walker* Wk=M->Player.Get();
  W.Prev=Wk->CameraOverride;W.Hooked=Wk;W.bHook=true;
  W.StartEye=FVector(Wk->Pos.X,Wk->FloorY,Wk->Pos.Z)+FVector(0,Wk->Eye,0);W.StartYaw=Wk->Yaw;W.StartPitch=Wk->Pitch;
  const TWeakPtr<FS47PumpWorld> Weak=PumpW;
  Wk->CameraOverride=[Weak,Prev=W.Prev](double StepDt,const FVector2D& Move,const FVector2D& Look,FS47View& Out)->bool
  {
   const TSharedPtr<FS47PumpWorld> S=Weak.Pin();
   if(!S.IsValid()||!S->bHook)return Prev?Prev(StepDt,Move,Look,Out):false;
   const double T=S->LiftT,Up=FMath::Clamp(T/.45,0.,1.)*FMath::Clamp((FS47Pump::LiftSeconds-T)/.4,0.,1.);
   Out.Eye=S->StartEye+FVector(0,FS47Pump::LiftM*Up,0);
   Out.Yaw=S->StartYaw+.035*FMath::Sin(T*2.1);Out.Pitch=S->StartPitch+.07*Up;Out.Roll=.025*FMath::Sin(T*1.7);
   return true;
  };
  UE_LOG(LogS47Pump,Display,TEXT("S47: pump: the view held for the lift"));
 }
 else if(!PumpS.LiftOn()&&W.bHook)
 {
  if(AS47Walker* Wk=W.Hooked.Get())Wk->CameraOverride=W.Prev;
  W.Prev=nullptr;W.Hooked.Reset();W.bHook=false;
  UE_LOG(LogS47Pump,Display,TEXT("S47: pump: the lift lets go of the view"));
 }
 if(O.bTake)
 {
  // It is gone with the can: out of the truck's kit (the truck's care and the cargo rack read it); back at the bay the next morning.
  const bool bShoved=O.Gone==FS47Pump::EGone::LetGo;
  const bool bHad=F->Consume(ThingId);
  F->RecordEvidence(Key(TEXT("took"),Night),FS47Pump::TookRecord(Clk(),bShoved));
  Deed(bShoved?TEXT("It shoved past you to the truck."):TEXT("You let it have the can."));
  UE_LOG(LogS47Pump,Display,TEXT("S47: pump: gone with the truck's can of radiator water (%s; %d left in the kit)"),bHad?TEXT("out of the kit"):TEXT("none was there"),F->InventoryCount(ThingId));
  M->RequestAutosave();
 }
 if(O.bTaken)
 {
  // Caught, and the gate said yes: the time goes, on its own terms; they come to at the water.
  if(W.bHook){if(AS47Walker* Wk=W.Hooked.Get())Wk->CameraOverride=W.Prev;W.Prev=nullptr;W.Hooked.Reset();W.bHook=false;}
  bool bTook=false;
  if(F->Taken)
  {
   F->Taken->NextTerms=Terms();
   bTook=F->Taken->TakeNow(ES47Taker::Roswell,FS47Pump::PlaceWords(Kind),false);
   if(!bTook)F->Taken->NextTerms.Reset();
  }
  if(bTook){W.bTakeOn=true;W.TakeNight=Night;}
  UE_LOG(LogS47Pump,Display,TEXT("S47: pump: caught up (night %d %s): %s"),Night,*Clk(),bTook?TEXT("FS47Taken::TakeNow, 90 to 180 minutes"):TEXT("the taking was refused: nothing taken"));
  M->RequestAutosave();
 }
 if(O.Gone!=FS47Pump::EGone::None)
 {
  UE_LOG(LogS47Pump,Display,TEXT("S47: pump gone (%s), night %d %s"),FS47Pump::GoneName(O.Gone),Night,*Clk());
  if(O.Gone==FS47Pump::EGone::Hint)F->AppendFinding(Key(TEXT("hum"),Night),TEXT(" Then it faded, and the water lay still."));
  if(Lamp&&W.bFlicker){W.bFlicker=false;Lamp->Flicker(0,TEXT("pump"));}
  if(O.Gone!=FS47Pump::EGone::Hint)M->RequestAutosave();
 }
 // ---------------------------------------------------------------- 6 the morning
 {
  // Where it stood: the hand prints and the claw grooves in the mud, from its going for three nights (by the lamp or by day).
  bool bMudOn=W.bMud;
  const bool bAfter=Met>0&&Night<=Met+FS47Pump::SignsDays&&(Night>Met||PumpS.Phase()==FS47Pump::EPhase::Done||H>=FS47Pump::MorningFrom);
  if(bSlow)bMudOn=false;
  if(bSlow&&bAfter&&bWhere&&!PumpS.Up())
  {
   const FVector2D St=PumpS.Stood();const double ToMud=FVector2D::Distance(Player,St);
   FVector MudAt;
   if(ToMud<70&&WorldOf(St.X,St.Y,MudAt))if(FProp* P=Prop(Mud))
   {
    // (d173 test, 22 November: by day 2.4 m from where it stood, turned down to it, never found in 6 s, and nothing in the log said why.
    // The patch lay flat at its middle's height, 4 mm thick: on a slope half of it under the ground. And the one point asked was 5 cm over
    // the walk floor (WorldOf: the analytic ground, S47RoadTerrain::SurfaceY); SeenLit's line ends 5 % short of it, so on the eye's line it came
    // to an end some 13 cm over that floor, where the drawn ground mesh, its relief and whatever grows on it need not agree with it to the
    // centimetre.) Laid on the ground's fall across it, as the landing's ring is; seen at any of its marks, a hand's breadth over each.
    const FVector2D In2=Water-St;const double MudYaw=FMath::Atan2(In2.X,In2.Y);
    FQuat MudTilt=FQuat::Identity;
    if(M->Player->Floor)
    {
     const double Ev=M->Player->Floor(MudAt.X+MudTiltM,MudAt.Z),Wv=M->Player->Floor(MudAt.X-MudTiltM,MudAt.Z),Sv=M->Player->Floor(MudAt.X,MudAt.Z+MudTiltM),Nv=M->Player->Floor(MudAt.X,MudAt.Z-MudTiltM);
     if(FMath::IsFinite(Ev)&&FMath::IsFinite(Wv)&&FMath::IsFinite(Sv)&&FMath::IsFinite(Nv))
      MudTilt=FQuat::FindBetweenNormals(FVector(0,1,0),FVector(-(Ev-Wv)/(2*MudTiltM),1.,-(Sv-Nv)/(2*MudTiltM)).GetSafeNormal());
    }
    PoseProp(*P,MudAt,MudYaw,MudTilt);ShowProp(*P,true);W.bMud=bMudOn=true;W.MudAt=MudAt;W.MudYaw=MudYaw;
    bool bMudSeen=false;
    if(!PumpS.MudFound(Met)&&!Driving()&&ToMud<5&&M->Night)
    {
     const FS47Cam MudCam=M->Night->GlimpseIn(true).Cam;
     const FQuat MudTurn=MudTilt*S47Three::Euler(0,MudYaw,0);
     for(const FVector& Mark:MudMarks)if(SeenLit(MudCam,MudAt+MudTurn.RotateVector(Mark)+FVector(0,MudSeenUpM,0),MudSeenM,MudSeenDeg,0)){bMudSeen=true;break;}
     // In view and not seen, once for the meeting's night: what stops the line to its middle (where SeenLit's line ends), and where the
     // drawn ground under it is against the walk floor.
     const FVector MudMid=MudAt+FVector(0,MudSeenUpM,0);
     if(!bMudSeen&&W.MudNoted!=Met&&S47Facing(MudCam,MudMid,MudSeenM,MudSeenDeg))
     {
      W.MudNoted=Met;
      const FVector MudEnd=MudMid-(MudMid-MudCam.Pos).GetSafeNormal()*FMath::Min(1.2,FVector::Distance(MudCam.Pos,MudMid)*.05);
      FString Under(TEXT("no drawn ground within a metre of the walk floor under it"));
      FHitResult Down;FCollisionQueryParams Dq(SCENE_QUERY_STAT(S47PumpMudGround),true);int32 DownPast=0;
      if(S47PumpPlayLocal::FirstInArea(M->Web.Get(),MudAt+FVector(0,1,0),MudAt-FVector(0,1,0),Dq,Down,DownPast))
       Under=FString::Printf(TEXT("the drawn ground under it %.2f m over the walk floor (%s)"),S47Three::ToThree(FVector(Down.ImpactPoint)).Y-MudAt.Y,Down.GetComponent()?*Down.GetComponent()->GetName():TEXT("?"));
      UE_LOG(LogS47Pump,Display,TEXT("S47: pump: the mud where it stood in view %.1f m off and not seen: the eye %.2f m over it, the line to its middle %s; %s"),
       FVector::Distance(MudCam.Pos,MudMid),MudCam.Pos.Y-MudAt.Y,*LineStops(M->Web.Get(),MudCam.Pos,MudEnd,MudAt.Y,TEXT("is clear to its end")),*Under);
     }
    }
    if(bMudSeen)
    {
     PumpS.FoundMud(Met);
     F->RecordEvidence(Key(TEXT("mud"),Met),FS47Pump::MudRecord(Clk(),Kind,Daylight(Clock)));
     PumpS.Box(FS47Pump::EBox::Ground,Night);S47PumpPlayLocal::DossierTag(F,Key(TEXT("mud"),Met),S47Dossier::EType::Ground,Met);
     Deed(TEXT("You found prints and claw marks in the mud where it stood."));
     UE_LOG(LogS47Pump,Display,TEXT("S47: pump: the mud where it stood found (met night %d, now night %d %s)"),Met,Night,*Clk());
     M->RequestAutosave();
    }
   }
  }
  if(!bMudOn&&W.bMud){W.bMud=false;if(FProp* P=FindProp(Mud))ShowProp(*P,false);}
  // The can at the gas station's bay door from the morning after it was carried off, until it is found (back in the truck's kit).
  bool bCanOn=W.bCan&&!bSlow;
  double Cx=0,Cz=0;
  if(bSlow&&FS47Pump::CanAtBay(Night,H,PumpS.TookNight(),PumpS.CanFound())&&bWhere&&PumpCanSpot(Cx,Cz))
  {
   const double ToCan=FVector2D::Distance(Player,FVector2D(Cx,Cz));
   FVector CanAt;
   if(ToCan<90&&WorldOf(Cx,Cz,CanAt))if(FProp* P=Prop(Can))
   {
    PoseProp(*P,CanAt,.4);ShowProp(*P,true);W.bCan=bCanOn=true;
    if(!Driving()&&ToCan<2.6&&SeenLit(CanAt+FVector(0,.25,0),4,50,0))
    {
     const int32 Took=PumpS.TookNight();
     PumpS.FoundCan(Night);
     F->AddItem(ThingId,1);
     F->RecordEvidence(Key(TEXT("can"),Took),FS47Pump::CanRecord(Clk()));
     PumpS.Box(FS47Pump::EBox::Ground,Night);S47PumpPlayLocal::DossierTag(F,Key(TEXT("can"),Took),S47Dossier::EType::Ground,Took);
     Deed(TEXT("You found the truck's can of radiator water by the gas station's bay door."));
     UE_LOG(LogS47Pump,Display,TEXT("S47: pump: the can found at the bay door (carried off night %d, found night %d %s); back in the truck's kit (%d)"),Took,Night,*Clk(),F->InventoryCount(ThingId));
     M->RequestAutosave();
     bCanOn=false;ShowProp(*P,false);W.bCan=false;
    }
   }
  }
  if(!bCanOn&&W.bCan){W.bCan=false;if(FProp* P=FindProp(Can))ShowProp(*P,false);}
  // At SARO's control room after the meeting: the night's field note, with what the player has of it.
  if(Met>0&&!PumpS.Reported(Met)&&!PumpS.Up()&&(Night>Met||PumpS.Phase()==FS47Pump::EPhase::Done)&&bSlow&&M->Web->Area()==TEXT("saro")&&M->Web->Rect(RoomBounds).Contains(M->Player->Pos))
  {
   PumpS.Report(Met);
   F->RecordEvidence(Key(TEXT("report"),Met),FS47Pump::ReportRecord(Met,Kind,PumpS));
   Deed(TEXT("You wrote up the night at the water."));
   UE_LOG(LogS47Pump,Display,TEXT("S47: pump: the field note of night %d filed at SARO (%s, %d kinds)"),Met,FS47Pump::StageName(PumpS.Stage()),PumpS.Kinds());
   M->RequestAutosave();
  }
 }
}
