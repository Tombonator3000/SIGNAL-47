#include "S47RoswellBrain.h"
#include "S47TripoCreature.h"
#include "S47Sneak.h"
#include "S47FieldChase.h"
#include "S47Stare.h"
#include "S47VisitShape.h"
#include "S47AlienSense.h"
#include "S47RoswellWorld.h"
#include "S47SaroToilet.h"
#include "S47Web.h"

namespace
{
 double Distance(const FVector& A,const FVector& B)
 { return FVector2D::Distance(FVector2D(A.X,A.Z),FVector2D(B.X,B.Z)); }
 bool Finite(const FVector& P)
 { return FMath::IsFinite(P.X) && FMath::IsFinite(P.Y) && FMath::IsFinite(P.Z); }
 double Wrap(double A) { return FMath::UnwindRadians(A); }
 FVector Forward(double Yaw) { return FVector(FMath::Sin(Yaw),0,FMath::Cos(Yaw)); }
 double Facing(const FVector& From,const FVector& To) { return FMath::Atan2(To.X-From.X,To.Z-From.Z); }
}

const TCHAR* FS47RoswellBrain::ModeName(EMode Value)
{
 switch (Value) { case EMode::Stand:return TEXT("stand"); case EMode::Hunt:return TEXT("hunt"); default:return TEXT("curious"); }
}

const TCHAR* FS47RoswellBrain::StateName(EState Value)
{
 switch (Value)
 {
  case EState::Idle:return TEXT("idle"); case EState::Listen:return TEXT("listen");
  case EState::Stalk:return TEXT("stalk"); case EState::Peek:return TEXT("peek");
  case EState::Hide:return TEXT("hide"); case EState::Flee:return TEXT("flee");
  case EState::Hunt:return TEXT("hunt"); case EState::Search:return TEXT("search");
  case EState::Contact:return TEXT("contact"); default:return TEXT("unknown");
 }
}

void FS47RoswellBrain::Start(EMode InMode,const FVector& At,double FacingYaw,int32 Seed)
{
 Random.Initialize(Seed);
 Pos=Finite(At)?At:FVector::ZeroVector; Yaw=HeadYaw=FMath::IsFinite(FacingYaw)?FacingYaw:0.;
 Velocity=FVector::ZeroVector; Age=StateAge=MemoryAge=Noticed=DistanceTravelled=0;
 ContactCool=0; HeardAge=1e6; LastListenAt=-10.; Crouch=DesiredCrouch=DesiredSpeed=0;
 bHasPlayerMemory=bSeesPlayer=bPlayerSeesMe=bContact=bStandDone=false;
 bTargetCover=bTargetRoof=bTargetWindow=false; bAtGoal=true;
 LastKnownPlayer=Goal=Pos; LastPlayerEye=LookTarget=Eye()+Forward(Yaw)*3.;
 Path.Reset(); NextPoint=ChoiceCursor=0; bPlanningDeferred=false; TargetId.Reset(); Mode=InMode; State=EState::Idle;
 DecisionAt=Random.FRandRange(1.0f,2.3f); RepathAt=0;
 NoiseAt=Pos; NoiseAge=1e6; bLurePending=bGoLook=false; LookTry=0; SearchLeft=-1; SearchTurn=0; GaveUps=0;
 StareLooked=0; FrozenFor=CreepAge=-1; Freezes=0; bLeaving=false; LeaveFrom=Pos; KnownBy=ES47From::Sight;
 StartleAge=1e6; FearHold=0; StartleAt=Pos; bStartleLamp=false; QuietFor=1e6; FearBeat=0; LastSoundAt=Pos; bLampBefore=bFearGo=false;
 Unsticks=TurnBacks=0; ResetDoorway(); Errand.Reset(); ErrandPlans=DoorReplans=0;
 SeenAge=SinceShow=1e6; bShowing=bShowLooked=bShowSeen=false; GoalNow=S47AlienProfile::EGoal::Num; Shows=SeenShows=0; // ALIEN-GOALS-20261124
}

S47AlienProfile::FGoalIn FS47RoswellBrain::GoalIn() const
{
 // ALIEN-GOALS-20261124: what it knows, for its card's goals: its memory of the player (by sight, or a sound or a telling), whether it
 // feels looked at, whether it stands at the cover it went to. Nothing of where the player truly is.
 S47AlienProfile::FGoalIn G;
 G.Body=Pos; G.bSeen=bSeesPlayer; G.bWatched=bPlayerSeesMe; G.SinceShow=bMayShow?SinceShow:0.; // (not granted: as if just shown)
 G.bAtCover=bAtGoal && (bTargetCover || bTargetWindow);
 if (bHasPlayerMemory && KnownBy==ES47From::Sight) { G.SeenAge=FMath::Min(SeenAge,MemoryAge); G.SeenAt=LastKnownPlayer; }
 else if (bHasPlayerMemory) { G.HeardAge=MemoryAge; G.HeardAt=LastKnownPlayer; }
 return G;
}

void FS47RoswellBrain::ResetDoorway()
{
 bFreeing=bTurnBack=false; FreeTo=BlockedAt=Pos; Trail=TrailMark=Pos;
 FreeCheckAt=FreeAge=FlinchLeft=0; BlockedLast=-10; Blocked=0;
}

TOptional<FVector> FS47RoswellBrain::NearestFree(const FVector& At,double BackYaw,double Reach,
 TFunctionRef<TOptional<FVector>(const FVector&)> Planted,TFunctionRef<bool(const FVector&,const FVector&)> ClearWay)
{
 // PLAY-31-19: rings 8 cm apart out to Reach, sixteen ways round each, the way back first and then turning off it to either side;
 // the first place taken wins. A shut leaf lies across the doorway: the side the body's middle is on is always the nearer ring, and
 // with its middle in the leaf the way back wins the tie (it turns back; it goes on through only when it is most of the way through).
 if (!Finite(At) || !FMath::IsFinite(BackYaw) || !FMath::IsFinite(Reach) || Reach<=0) return {};
 constexpr int32 Ways=16;
 for (double Ring=.08; Ring<=Reach+1e-6; Ring+=.08)
  for (int32 K=0; K<Ways; ++K)
  {
   const double Turn=(K%2?1.:-1.)*double((K+1)/2)*(2.*PI/Ways);
   const TOptional<FVector> Feet=Planted(At+Forward(BackYaw+Turn)*Ring);
   if (Feet.IsSet() && Finite(*Feet) && ClearWay(At,*Feet)) return Feet;
  }
 return {};
}

bool FS47RoswellBrain::FreeStep(double Dt,const FWorld& World)
{
 FlinchLeft=FMath::Max(0.,FlinchLeft-Dt);
 if (!bFreeDoorways) { bFreeing=bTurnBack=false; Blocked=0; return false; }
 if (!bFreeing)
 {
  // Asked now and then (FreeCheckEvery), and at once after a refused step (Move): does it still stand where a body may stand?
  if (Age<FreeCheckAt || !World.FreeFrom || !World.CanStand) return false;
  FreeCheckAt=Age+FreeCheckEvery;
  if (World.CanStand(Pos)) return false;
  // The way out is a search of its own (a few hundred places, up to a route's query budget): it waits its turn in the shared frame
  // budget like a route (FS47RoswellGroup: one a body, two a frame), and asks again on its next step when it is deferred.
  if (World.PlanningReady && !World.PlanningReady()) { FreeCheckAt=Age; return false; }
  const TOptional<FVector> Out=World.FreeFrom(Pos,Wrap(Yaw+PI));
  // Nowhere near enough: it stays (as before) and asks again in a second; the door may open again.
  if (!Out.IsSet() || !Finite(*Out) || Distance(Pos,*Out)>FreeReachM+.05 || FMath::Abs(Out->Y-Pos.Y)>.3) { FreeCheckAt=Age+1.; return false; }
  bFreeing=true; FreeTo=*Out; FreeAge=0; ++Unsticks;
  Path.Reset(); NextPoint=0; bAtGoal=false; bTurnBack=false; Blocked=0;
 }
 // Out of the door: low and quick, in steps of its own pace (never one jump), no route asked of where nothing may stand.
 FreeAge+=Dt;
 const FVector Before=Pos;
 const FVector Way(FreeTo.X-Pos.X,0,FreeTo.Z-Pos.Z);
 const double Left=Way.Size();
 if (Left>1e-4)
 {
  const double Stride=FMath::Min(Left,FreeSpeed*Dt);
  Pos+=Way/Left*Stride; Pos.Y=Before.Y+(FreeTo.Y-Before.Y)*(Stride/Left);
  DistanceTravelled+=FVector::Dist(Pos,Before);
  Yaw=Wrap(Yaw+FMath::Clamp(Wrap(Facing(Before,FreeTo)-Yaw),-Dt*7.,Dt*7.));
 }
 Velocity=(Pos-Before)/FMath::Max(Dt,1e-6);
 Crouch+=FMath::Clamp(.55-Crouch,-Dt*2.5,Dt*2.5);
 if (Distance(Pos,FreeTo)<.01 || FreeAge>2.)
 {
  // Out: it cowers a moment by the door (the owner plays its fright), then goes on as it was; a hunt looks again where it knew.
  bFreeing=false; FlinchLeft=FlinchSeconds; Trail=TrailMark=Pos; RepathAt=Age+.3;
  if (Mode==EMode::Hunt) Enter(EState::Search);
  else if (!bLeaving && Mode!=EMode::Stand) { Enter(EState::Hide); DecisionAt=Age+1.6; }
 }
 return true;
}

bool FS47RoswellBrain::TurnBackStep(const FWorld& World)
{
 // PLAY-31-19: pressed against a doorway it cannot pass, it turns back to where it was a few metres before, and only after a while
 // tries that way again (a hunt) or goes its own ways from there (a curious one).
 if (!bTurnBack) return false;
 bTurnBack=false;
 if (Distance(Trail,Pos)<.6) return false;
 if (!Plan(Trail,TEXT("turn-back"),World)) { bTurnBack=bPlanningDeferred; return false; }
 ++TurnBacks; bTargetCover=bTargetRoof=bTargetWindow=false;
 if (Mode==EMode::Hunt) { Enter(EState::Search); RepathAt=Age+3.; }
 else if (!bLeaving && State!=EState::Flee) { Enter(EState::Stalk); DecisionAt=Age+3.; }
 return true;
}

namespace S47RoswellBrainDoorLocal
{
 // A flat segment against a flat box (slabs): whether any part of A..B lies in Box.
 bool SegmentHitsBox(const FVector2D& A,const FVector2D& B,const FBox2D& Box)
 {
  double T0=0,T1=1;
  const FVector2D D=B-A;
  for (int32 Axis=0; Axis<2; ++Axis)
  {
   const double O=Axis?A.Y:A.X, Dir=Axis?D.Y:D.X, Lo=Axis?Box.Min.Y:Box.Min.X, Hi=Axis?Box.Max.Y:Box.Max.X;
   if (FMath::Abs(Dir)<1e-9) { if (O<Lo || O>Hi) return false; continue; }
   double Ta=(Lo-O)/Dir, Tb=(Hi-O)/Dir;
   if (Ta>Tb) Swap(Ta,Tb);
   T0=FMath::Max(T0,Ta); T1=FMath::Min(T1,Tb);
   if (T0>T1) return false;
  }
  return true;
 }
}

bool FS47RoswellBrain::RouteCrosses(const FBox2D& Box) const
{
 if (!Box.bIsValid || NextPoint>=Path.Num()) return false;
 const FBox2D Wide=Box.ExpandBy(.22); // FS47RoswellWorld::Radius: the body's side touches the doorway before its middle does
 FVector2D From(Pos.X,Pos.Z);
 for (int32 I=NextPoint; I<Path.Num(); ++I)
 {
  const FVector2D To(Path[I].X,Path[I].Z);
  if (S47RoswellBrainDoorLocal::SegmentHitsBox(From,To,Wide)) return true;
  From=To;
 }
 return false;
}

void FS47RoswellBrain::DoorChanged(const FBox2D& Doorway,bool bOpen)
{
 // PLAY-31-19 (s47.alien.DoorPass2): see the header. Off: nothing at all.
 if (!bDoorPass2 || !Doorway.bIsValid) return;
 if (!bOpen)
 {
  // (one standing in the doorway itself is FreeStep's, review 3: not counted here)
  if (Doorway.ExpandBy(.22).IsInside(FVector2D(Pos.X,Pos.Z))) return;
  if (!bFreeing && RouteCrosses(Doorway)) { Path.Reset(); NextPoint=0; bAtGoal=false; RepathAt=Age; ++DoorReplans; }
  return;
 }
 if (Path.IsEmpty() && !bAtGoal && !bFreeing && RepathAt>Age)
 {
  RepathAt=Age; ++DoorReplans;
  // the three-refusal count kept, unless it was refused at this very doorway (review 4)
  if (Doorway.ExpandBy(.6).IsInside(FVector2D(BlockedAt.X,BlockedAt.Z))) Blocked=0;
 }
}

void FS47RoswellBrain::ErrandStep(double Dt,const FWorld& World)
{
 // PLAY-31-19 (-S47AlienDoorTest): there, it stands; else a route when it has none and may ask (2 s after a refusal, as a stalking
 // one waits), and its steps along it by Move, refused as any step is.
 DesiredCrouch=0; DesiredSpeed=ErrandSpeed;
 if (Distance(Pos,*Errand)<.12 && FMath::Abs(Pos.Y-Errand->Y)<.3) { Path.Reset(); NextPoint=0; bAtGoal=true; DesiredSpeed=0; }
 else if (Path.IsEmpty() && Age>=RepathAt)
 {
  const bool bPlanned=Plan(*Errand,TEXT("errand"),World);
  if (bPlanned) ++ErrandPlans;
  RepathAt=Age+(bPlanned?.5:(bPlanningDeferred?.05:2.));
 }
 Crouch+=FMath::Clamp(DesiredCrouch-Crouch,-Dt*.9,Dt*.9);
 Move(Dt,World);
}

void FS47RoswellBrain::SetMode(EMode InMode)
{
 if (Mode==InMode) return;
 const bool KeepMemory=InMode==EMode::Hunt && bHasPlayerMemory && MemoryAge<12.;
 Mode=InMode; Path.Reset(); NextPoint=0; bAtGoal=true; Velocity=FVector::ZeroVector;
 bContact=bStandDone=false; bHasPlayerMemory=KeepMemory; if (!KeepMemory) MemoryAge=0; Noticed=0; SearchLeft=-1; GaveUps=0;
 bTargetCover=bTargetRoof=bTargetWindow=false; TargetId.Reset();
 LastListenAt=Age-10.; HeardAge=1e6; NoiseAge=1e6; bLurePending=bGoLook=false; LookTry=0;
 State=EState::Idle; StateAge=0; ChoiceCursor=0; bPlanningDeferred=false; DecisionAt=Age+1.; RepathAt=Age;
 StareLooked=0; FrozenFor=CreepAge=-1; bLeaving=false; FearHold=0; FearBeat=0; bFearGo=false;
}

void FS47RoswellBrain::Leave(const FVector& From)
{
 if (bLeaving) return;
 Mode=EMode::Curious; bLeaving=true; LeaveFrom=Finite(From)?From:Pos-Forward(Yaw)*5.;
 bContact=bStandDone=false; SearchLeft=-1; StareLooked=0; FrozenFor=CreepAge=-1; bLurePending=bGoLook=false;
 Path.Reset(); NextPoint=0; ChoiceCursor=0; Enter(EState::Flee); bAtGoal=false; RepathAt=Age;
}

void FS47RoswellBrain::Leave()
{
 // ALIEN-AI-CONTRACT-20261122: what it believes, not what is: a player hidden somewhere it never saw or heard is not what it leaves
 // from (s47.alien.Contract 0 handed it the player's true feet).
 Leave(bHasPlayerMemory?LastKnownPlayer:Pos+Forward(Yaw)*5.);
}

void FS47RoswellBrain::Enter(EState NewState)
{
 if (State==NewState) return;
 State=NewState; StateAge=0;
 if (NewState==EState::Idle) DecisionAt=Age+Random.FRandRange(1.4f,3.2f);
 if (NewState==EState::Listen) LastListenAt=Age;
 if (NewState==EState::Peek) DecisionAt=Age+Random.FRandRange(2.8f,3.6f);
 if (NewState==EState::Flee) bAtGoal=false;
}

bool FS47RoswellBrain::Seen(const FInput& In,const FWorld& World) const
{
 if (!In.bPlayerValid || !Finite(In.PlayerFeet) || !Finite(In.PlayerEye) || !World.Sight) return false;
 const FVector D=In.PlayerEye-Eye();
 // 24 m, less for a player keeping low (SNEAK-20261108); the lower eye is also more often behind something. M5: the moon and the
 // sand move it (In.SightScale, 1 the night as tuned).
 const double Sight=FMath::IsFinite(In.SightScale)?FMath::Clamp(In.SightScale,.5,1.35):1.;
 // FIELD-CHASE-20261114: in a visit's field chase only (a hunt given SearchFor by FS47FarmSite), running catches the eye and a lit
 // lamp shows where the player is (S47FieldChase::SightReach). Everywhere else, curious ones at SARO and Story, sight is as it was.
 const bool bFieldChase=Mode==EMode::Hunt&&SearchFor>0;
 const double Moving=bFieldChase&&FMath::IsFinite(In.PlayerSpeed)&&In.PlayerSpeed>2.5?1.2:1.;
 const double SeesFar=FMath::Max(S47Sneak::SightReach(In.PlayerQuiet)*Sight*Moving,bFieldChase&&In.bFlashlight?24.*1.2:0.);
 if (D.SizeSquared()>SeesFar*SeesFar) return false;
 if (D.SizeSquared()<1e-6) return World.Sight(Eye(),In.PlayerEye);
 // The eyes follow the same limited head turn as the skin, not a 360 degree sensor.
 const double ViewYaw=Yaw+FMath::Clamp(Wrap(HeadYaw-Yaw),-.65,.65);
 return FVector::DotProduct(Forward(ViewYaw),D.GetSafeNormal())>.34 && World.Sight(Eye(),In.PlayerEye);
}

bool FS47RoswellBrain::Watched(const FInput& In,const FWorld& World) const
{
 if (!In.bPlayerValid || !Finite(In.PlayerEye) || !Finite(In.PlayerForward) || !World.Sight) return false;
 const FVector D=Eye()-In.PlayerEye;
 return D.SizeSquared()<32.*32. && D.SizeSquared()>1e-6 &&
  FVector::DotProduct(In.PlayerForward.GetSafeNormal(),D.GetSafeNormal())>.819 && World.Sight(In.PlayerEye,Eye());
}

TOptional<FVector> FS47RoswellBrain::Heard(const FInput& In,const FWorld& World,ES47From* OutFrom) const
{
 if (OutFrom) *OutFrom=ES47From::Feet;
 if (In.Noise && (!Finite(In.Noise->At) || !FMath::IsFinite(In.Noise->Loudness) || In.Noise->Loudness<=0)) return {};
 // the wind covers what it can (WEATHER-20261108)
 const double Scale=FMath::IsFinite(In.HearScale)?FMath::Clamp(In.HearScale,.3,1.):1.;
 TOptional<FVector> Best; double BestMargin=0; ES47From BestFrom=ES47From::Feet;
 // PHYSICS-20261108: of the noise and the feet, the one it hears best where it stands, not the one that carries furthest: a stone
 // landing beside it is not lost to footsteps that carry nine metres from twelve metres off.
 const auto Try=[&](const FVector& At,double Reach,ES47From From)
 {
  Reach*=Scale;
  const double D=FVector::Dist(Eye(),At);
  if (Reach<=0 || D>Reach || FMath::Abs(At.Y-Pos.Y)>6.) return;
  // A roof/wall muffles sound instead of granting a perfect through-wall view. Sound needs no clear line to a point on the ground:
  // measured to 0.3 m over where it was made, and round a kerb or a rise in the ground to a metre over it; a wall stops both.
  if (D>Reach*.42 && (!World.Sight || (!World.Sight(Eye(),At+FVector(0,.3,0)) && !World.Sight(Eye(),At+FVector(0,1.,0))))) return;
  if (!Best || Reach-D>BestMargin) { Best=At; BestMargin=Reach-D; BestFrom=From; }
 };
 const auto TrySound=[&](const FNoise& N)
 {
  if (!Finite(N.At) || !FMath::IsFinite(N.Loudness) || N.Loudness<=0) return;
  Try(N.At,FMath::Clamp(N.Loudness,0.,2.)*10.,N.bOwn?ES47From::Own:ES47From::Thing);
 };
 if (In.Noise) TrySound(*In.Noise);
 for (const FNoise& N:In.Sounds) TrySound(N);
 // The feet as well: 9 m walking, 18 running; a crouching walk carries much less far (S47Sneak.h).
 // Stationary input cannot generate footsteps; the adapter supplies measured speed.
 if (In.bPlayerValid && Finite(In.PlayerFeet)) Try(In.PlayerFeet,S47Sneak::StepReach(In.PlayerSpeed,In.PlayerQuiet),ES47From::Feet);
 if (OutFrom && Best) *OutFrom=BestFrom;
 return Best;
}

FS47RoswellBrain::FRules FS47RoswellBrain::RulesOf(const FInput& In)
{
 FRules R; R.bHeld=In.bHeld; R.bCanContact=In.bCanContact; R.bStareFreeze=In.bStareFreeze; R.HoldBack=In.HoldBack;
 // PHOTO-SNEAK-20261130 (2): not from the player's hidden state (alien-ai-risk: it acts on what it senses); see QuietLook in Step
 R.bLowDark=false;
 return R;
}
double FS47RoswellBrain::NoticeLimit(bool bLowDark) { return bLowDark?S47Sneak::StareSeconds:NoticeRun; }
double FS47RoswellBrain::StayEnd(double EnteredAt,double DecisionAt,bool bLowDark) { return bLowDark && DecisionAt>EnteredAt?DecisionAt+(DecisionAt-EnteredAt):DecisionAt; }
double FS47RoswellBrain::HideLookFor(bool bLowDark) { return bLowDark?S47Sneak::StareSeconds:HideLook; }

FS47Observed FS47RoswellBrain::Sense(const FInput& In,const FWorld& World) const
{
 // ALIEN-SENSE-20261123 (S47AlienSense.h): the shared perception tick senses for it, from where it stands and looks now (the small ones'
 // eyes, the same numbers, lines and clues as below), and keeps what it knows in the figures' one table while its group steps it;
 // s47.alien.SharedSense 0: its own eyes and ears below, as before.
 if (S47AlienSense::On()) return S47AlienSense::Small(*this,In,World);
 // ALIEN-AI-CONTRACT-20261122: the eyes and the ears, where it stands and looks now. Here alone is the player's true place read; what
 // comes out is what it could know: the player where it saw them, a sound where it was made, the visit's lamp or sound, a rumour.
 FS47Observed O;
 if (Seen(In,World)) O.Seen=S47Observe::Clue(ES47From::Sight,In.PlayerFeet,0.,&In.PlayerEye);
 // Kept on purpose (S47AlienAIRisk pins it): it feels a look on it, though it may not see who looks. No place comes with it.
 O.bWatched=Watched(In,World); O.bLampOnMe=O.bWatched && In.bFlashlight;
 ES47From By=ES47From::Feet;
 if (const TOptional<FVector> Sound=Heard(In,World,&By)) O.Heard=S47Observe::Clue(By,*Sound);
 if (In.HoldLook.IsSet() && Finite(*In.HoldLook)) O.Held=S47Observe::Clue(In.bHoldHeard?ES47From::Visit:ES47From::Lamp,*In.HoldLook);
 if (In.Told && Finite(In.Told->At) && FMath::IsFinite(In.Told->Age) && In.Told->Age>=0) O.Told=*In.Told;
 return O;
}

void FS47RoswellBrain::Offer(FInput& In,TConstArrayView<FNoise> Sounds) const
{
 // All of them: Heard takes each through the ears' rules and goes by the one it hears best where it stands, so a stone landing
 // beside it is not lost under the walkie or the player's breath twelve metres off (PHYSICS-20261108, the F10 lure), nor under a
 // louder thing behind a wall that it cannot hear at all (ALIEN-AI-RISK-20261120).
 In.Sounds.Append(Sounds.GetData(),Sounds.Num());
}

bool FS47RoswellBrain::GoLook(const FVector& At,const FWorld& World)
{
 // To where it was heard, or as near to it as there is ground to stand on: the spot, then a little short of it on the way.
 const double Far=Distance(Pos,At);
 const FVector Back=FVector(Pos.X-At.X,0,Pos.Z-At.Z).GetSafeNormal();
 // STONE-LURE-20261109: where it got to is kept (LookTry): one route a tick, so a spot without one gives way to the next on the
 // following tick. Asked for from the spot again each tick, a stone by a wall had it plan the spot, fail, and wait for the budget.
 static constexpr double Shorts[]={0.,.8,1.6,2.4};
 for (; LookTry<int32(UE_ARRAY_COUNT(Shorts)); ++LookTry)
 {
  const double Short=Shorts[LookTry];
  if (Short>0 && Short>Far-.3) break;
  FVector To=At+Back*Short; To.Y=FMath::Lerp(At.Y,Pos.Y,Far>.1?Short/Far:0.);
  if (World.GroundedStep) { const auto Grounded=World.GroundedStep(To,To); if (!Grounded.IsSet() || !Finite(Grounded.GetValue())) continue; To=Grounded.GetValue(); }
  if (Plan(To,TEXT("heard-sound"),World)) { bTargetCover=bTargetRoof=bTargetWindow=false; return true; }
  if (bPlanningDeferred) return false; // this same place again on its next turn
 }
 return false;
}

bool FS47RoswellBrain::Plan(const FVector& To,const FString& Id,const FWorld& World)
{
 bPlanningDeferred=false;
 bAtGoal=false;
 if (!Finite(To) || !World.CanStand || !World.CanMove || !World.CanStand(To)) return false;
 if (Distance(Pos,To)<.08 && FMath::Abs(Pos.Y-To.Y)<.15)
 { Goal=To; TargetId=Id; Path.Reset(); NextPoint=0; bAtGoal=true; return true; }
 TArray<FVector> Proposed;
 if (World.PlanningReady && !World.PlanningReady()) { bPlanningDeferred=true; return false; }
 if (World.FindPath) Proposed=World.FindPath(Pos,To);
 else if (World.CanMove(Pos,To)) Proposed={To};
 if (Proposed.IsEmpty() || Proposed.Num()>96 || FVector::Dist(Proposed.Last(),To)>.15) return false;
 FVector From=Pos;
 for (const FVector& P:Proposed)
 {
  if (!Finite(P) || !World.CanStand(P) || !World.CanMove(From,P)) return false;
  From=P;
 }
 Goal=To; TargetId=Id; Path=MoveTemp(Proposed); NextPoint=0; bAtGoal=false;
 return true;
}

bool FS47RoswellBrain::Choose(const FWorld& World,bool bFlee,bool bPreferCover)
{
 bPlanningDeferred=false;
 if (World.PlanningReady && !World.PlanningReady()) { bPlanningDeferred=true; return false; }
 struct FCandidate { FPoint Point; double Score; };
 TArray<FCandidate> Candidates;
 // Only a perceived location affects decisions. Unseen PlayerFeet never leaks
 // into scoring, a hunt target or the cover on the other side of a wall.
 // VISIT-SHAPE: a leaving one keeps away from where it was sent from (or last saw the player), memory or none.
 const FVector Known=bLeaving?LeaveFrom:bHasPlayerMemory?LastKnownPlayer:Pos+Forward(Yaw)*5.;
 const FVector KnownEye=bLeaving?LeaveFrom+FVector(0,1.6,0):bHasPlayerMemory?LastPlayerEye:Eye()+Forward(Yaw)*5.;
 const int32 Limit=FMath::Min(World.Points.Num(),48);
 // ALIEN-GOALS-20261124: a curious one observing (or about to show itself) keeps its card's distance and its cover hidden from the
 // player better still; investigating, or with goals off, as before (7 m, 3 m).
 double Keep=7.,TooNear=3.,Hidden=1.5;
 if (bGoals && Mode==EMode::Curious && !bLeaving && !bFlee)
 {
  const S47AlienProfile::FCard& Card=S47AlienProfile::Card(S47AlienAI::EKind::Small);
  GoalNow=S47AlienProfile::NextGoal(Card,GoalIn()).Goal;
  if ((GoalNow==S47AlienProfile::EGoal::Observe || GoalNow==S47AlienProfile::EGoal::Show) && Card.Pursuit.ObserveM>0)
  { Keep=Card.Pursuit.ObserveM; TooNear=Keep*.5; Hidden=3.; }
 }
 for (int32 I=0; I<Limit; ++I)
 {
  const FPoint& P=World.Points[I];
  const double D=Distance(Pos,P.Pos);
  if (!Finite(P.Pos) || D<.6 || D>28. || FMath::Abs(P.Pos.Y-Pos.Y)>.65 || !World.CanStand || !World.CanStand(P.Pos)) continue;
  const double Occupancy=World.Occupancy?FMath::Max(0.,World.Occupancy(P.Pos)):0.;
  if (Occupancy>=1.) continue;
  const bool Concealed=World.Sight && !World.Sight(KnownEye,P.Pos+FVector(0,P.bWindow?.65:.78,0));
  double Score=Random.FRandRange(0.f,1.4f)-D*.08-Occupancy*7.;
  if (P.Id==TargetId) Score-=4.;
  // VISIT-SHAPE: leaving, only places no nearer the player than it stands, the farthest first, hidden from them better still.
  if (bLeaving)
  {
   if (Distance(P.Pos,Known)<Distance(Pos,Known)-.25) continue;
   Score=Random.FRandRange(0.f,.5f)+Distance(P.Pos,Known)+(Concealed?7.:0.)+(P.bCover?2.:0.)-D*.05-Occupancy*7.;
  }
  else if (bFlee)
   Score+=Distance(P.Pos,Known)*.42+(Concealed?7.:0.)+(P.bCover?3.:0.);
  else
  {
   Score+=(bPreferCover && P.bCover?3.:0.)+(Concealed?Hidden:0.)+(P.bWindow?1.6:0.);
   if (bHasPlayerMemory) Score-=FMath::Abs(Distance(P.Pos,Known)-Keep)*.19;
   if (bHasPlayerMemory && Distance(P.Pos,Known)<TooNear) Score-=8.;
   if (D<.5) Score-=3.;
  }
  Candidates.Add({P,Score});
 }
 Candidates.Sort([](const FCandidate& A,const FCandidate& B) { return A.Score>B.Score; });
 // If authored cover is unreachable, try bounded real ground directions away
 // from the last perceived player. Rotate through these too, rather than using
 // a whole frame's route budget retrying the same inaccessible top-ranked cover.
 if (bFlee)
 {
  const double Away=Facing(Known,Pos);
  for (double Turn:{0.,.65,-.65,1.2,-1.2,2.0,-2.0})
  {
   const FVector P=Pos+Forward(Away+Turn)*5.;
   if (World.Occupancy && World.Occupancy(P)>=1.) continue;
   if (!World.CanStand || !World.CanStand(P)) continue;
   Candidates.Add({FPoint{FString::Printf(TEXT("escape-%d"),Candidates.Num()),P,false,false,false},-100.});
  }
 }
 if (Candidates.IsEmpty()) return false;
 const FPoint& P=Candidates[ChoiceCursor%Candidates.Num()].Point;
 const bool bPlanned=Plan(P.Pos,P.Id,World);
 // An actual rejection advances to another candidate. A budget deferral must
 // retry this candidate once the group scheduler grants this individual a turn.
 if (!bPlanningDeferred) ChoiceCursor=(ChoiceCursor+1)%Candidates.Num();
 if (!bPlanned) return false;
 if (bLeaving) ChoiceCursor=0; // the next hop starts again from the best place, not the next one down
 bTargetCover=P.bCover; bTargetRoof=P.bRoof; bTargetWindow=P.bWindow;
 return true;
}

void FS47RoswellBrain::Move(double Dt,const FWorld& World)
{
 const double OldSpeed=Velocity.Size(); Velocity=FVector::ZeroVector;
 if (DesiredSpeed<=0 || NextPoint>=Path.Num()) return;
 while (NextPoint<Path.Num() && FVector::Dist(Pos,Path[NextPoint])<.035) ++NextPoint;
 if (NextPoint>=Path.Num()) { bAtGoal=true; Path.Reset(); NextPoint=0; return; }
 const FVector D=Path[NextPoint]-Pos;
 // Unhurried, it goes in steps and stops between them.
 const bool bSneaking=DesiredSpeed<1.3&&(State==EState::Stalk||State==EState::Search||Crouch>.2);
 double Pulse=!bSneaking?1.:bSteadySneak?(FMath::Fmod(Age,8.3)<6.5?.9:.02):S47Roswell::StalkPulse(Age);
 // ROSWELL-SNEAK-20261106-09 (S47SneakFear): afraid, no faster than its steps were made for, and a few of them at a time: spells of
 // 1.2 to 2.5 s stepping and .45 to 1.2 s hesitating, each pseudo-random from its age (the brain's random draws stay as they were).
 // Startled, it stands stock still for FearHold, unless it runs.
 const bool bFearSneak=bSneaking && Fearful() && SneakPace>0;
 if (bFearSneak)
 {
  FearBeat-=Dt;
  if (FearBeat<=0)
  {
   bFearGo=!bFearGo;
   const double Draw=FMath::Frac(FMath::Sin(Age*78.233+(bFearGo?.5:1.7))*43758.5453);
   FearBeat=bFearGo?1.2+1.3*Draw:.45+.75*Draw;
  }
  Pulse=bFearGo?1.:0.;
 }
 if (FearHold>0 && Fearful() && State!=EState::Flee) Pulse=0.;
 const double Want=bFearSneak?FMath::Min(DesiredSpeed,SneakPace):DesiredSpeed;
 const double Speed=FMath::Min(Want*Pulse,OldSpeed+Dt*3.8);
 if (Speed<=1e-5) return; // stands where it is, its way kept

 const double StepLen=FMath::Min(D.Size(),Speed*Dt);
 const auto TryStep=[&World](const FVector& From,const FVector& Candidate,FVector& OutTo)->bool
 {
  if (!Finite(Candidate) || !World.CanMove || !World.CanStand) return false;
  OutTo=Candidate;
  if (World.GroundedStep)
  {
   const auto Grounded=World.GroundedStep(From,OutTo);
   if (!Grounded.IsSet() || !Finite(Grounded.GetValue()) || Distance(OutTo,Grounded.GetValue())>=.01) return false;
   OutTo=Grounded.GetValue();
  }
  return World.CanStand(OutTo) && World.CanMove(From,OutTo) && (!World.Occupancy || World.Occupancy(OutTo)<1.);
 };

 FVector To=Pos+D.GetSafeNormal()*StepLen;
 FVector NextTo=To;
 bool bStepOk=TryStep(Pos,To,NextTo);
 bool bBridged=false;
 if (!bStepOk && World.CanStand && World.CanStand(Pos))
 {
  // Plan proves legs in 0.20 m steps, whereas Move advances in tiny Speed*Dt strides (down to ~1.5 mm from rest):
  // a floor triangle seam or local point refusal between Pos and the next proved point can reject To without invalidating
  // the route. Bridge across narrow refusals or step slightly aside along proved ground before dropping Path.
  const FVector FlatD(D.X,0,D.Z);
  const double FlatLen=FlatD.Size();
  if (FlatLen>1e-4)
  {
   const FVector Dir=FlatD/FlatLen, Perp(-Dir.Z,0,Dir.X);
   for (const double Ahead:{.030,.055,.085,.110})
   {
    const double Hop=FMath::Min(FlatLen,Ahead);
    if (Hop<=StepLen+.003) continue;
    const FVector Cand(Pos.X+Dir.X*Hop,Pos.Y+D.Y*(Hop/FlatLen),Pos.Z+Dir.Z*Hop);
    if (TryStep(Pos,Cand,NextTo)) { bStepOk=true; bBridged=true; break; }
   }
   if (!bStepOk)
   {
    struct FSidestep { double Fwd, Side; };
    static constexpr FSidestep Sidesteps[]={
     {.030,.040},{.030,-.040},{.030,.070},{.030,-.070},
     {.055,.055},{.055,-.055},{.055,.085},{.055,-.085}
    };
    for (const FSidestep& S:Sidesteps)
    {
     const double Fwd=FMath::Min(FlatLen,S.Fwd);
     const FVector Cand(Pos.X+Dir.X*Fwd+Perp.X*S.Side,Pos.Y+D.Y*(Fwd/FlatLen),Pos.Z+Dir.Z*Fwd+Perp.Z*S.Side);
     if (TryStep(Pos,Cand,NextTo)) { bStepOk=true; bBridged=true; break; }
    }
   }
   if (!bStepOk && Path.Num()<96)
   {
    for (const double Side:{.075,-.075,.110,-.110})
    {
     FVector SideTo;
     if (!TryStep(Pos,Pos+Perp*Side,SideTo)) continue;
     const double Push=FMath::Min(FlatLen,.25);
     const FVector Way(SideTo.X+Dir.X*Push,SideTo.Y+D.Y*(Push/FlatLen),SideTo.Z+Dir.Z*Push);
     FVector WayTo;
     if (!TryStep(SideTo,Way,WayTo)) continue;
     if (!World.CanMove(WayTo,Path[NextPoint])) continue;
     Path.Insert(WayTo,NextPoint);
     NextTo=SideTo; bStepOk=true; bBridged=true; break;
    }
   }
  }
 }
 if (!bStepOk)
 {
  // A door can close after planning. Stop here; never snap to the route's end
  // or report that a blocked destination was reached.
  Path.Reset(); NextPoint=0; bAtGoal=false; RepathAt=Age+.65;
  if (bFreeDoorways)
  {
   // PLAY-31-19: a door may have shut on it (asked at once, FreeStep), and refused here three times running it turns back.
   Blocked=(Distance(Pos,BlockedAt)<.4 && Age-BlockedLast<4.)?Blocked+1:1;
   BlockedAt=Pos; BlockedLast=Age; FreeCheckAt=Age;
   if (Blocked>=TurnBackAfter) { bTurnBack=true; Blocked=0; }
  }
  if (State==EState::Hunt) Enter(EState::Search);
  else if (State==EState::Stalk) { Enter(EState::Listen); DecisionAt=Age+1.; }
  return;
 }
 To=NextTo;
 const FVector Before=Pos; Pos=To;
 const double Travel=FVector::Dist(Pos,Before); DistanceTravelled+=Travel;
 if (Distance(Pos,TrailMark)>TrailM) { Trail=TrailMark; TrailMark=Pos; } // PLAY-31-19: where it was a few metres back
 if (Distance(Pos,BlockedAt)>.6) Blocked=0;
 Velocity=Travel>1e-6?(Pos-Before)/Travel*(bBridged?FMath::Min(Speed,Travel/FMath::Max(Dt,1e-6)):Travel/FMath::Max(Dt,1e-6)):FVector::ZeroVector;
 if (Travel>1e-6)
 {
  const double TargetYaw=Facing(Before,Pos);
  Yaw=Wrap(Yaw+FMath::Clamp(Wrap(TargetYaw-Yaw),-Dt*3.3,Dt*3.3));
 }
 if (FVector::Dist(Pos,Path[NextPoint])<.035)
 {
  ++NextPoint;
  if (NextPoint>=Path.Num()) { Path.Reset(); NextPoint=0; bAtGoal=true; }
 }
}

void FS47RoswellBrain::Tick(double Dt,const FInput& In,const FWorld& World)
{
 bContact=false; bPlanningDeferred=false;
 if (In.bHeld || !FMath::IsFinite(Dt) || Dt<=0) return;
 const FRules Rules=RulesOf(In);
 // Bounded physical steps prevent long frames from jumping through a doorway. Each step senses afresh from where it now stands.
 double Left=FMath::Min(Dt,.25);
 while (Left>1e-8) { const double StepDt=FMath::Min(Left,.05); Step(StepDt,Sense(In,World),Rules,World); Left-=StepDt; }
}

void FS47RoswellBrain::Decide(double Dt,const FS47Observed& Obs,const FRules& Rules,const FWorld& World)
{
 bContact=false; bPlanningDeferred=false;
 if (Rules.bHeld || !FMath::IsFinite(Dt) || Dt<=0) return;
 double Left=FMath::Min(Dt,.25);
 while (Left>1e-8) { const double StepDt=FMath::Min(Left,.05); Step(StepDt,Obs,Rules,World); Left-=StepDt; }
}

void FS47RoswellBrain::Step(double Dt,const FS47Observed& Obs,const FRules& Rules,const FWorld& World)
{
 // ALIEN-AI-CONTRACT-20261122: from here on only Obs (what it saw, heard, is held by or was told) and Rules (what it may do): no
 // FInput, so nothing of where the player truly is.
 Age+=Dt; StateAge+=Dt; MemoryAge+=Dt; HeardAge+=Dt; NoiseAge+=Dt; ContactCool=FMath::Max(0.,ContactCool-Dt);
 bSeesPlayer=Obs.Seen.IsSet(); bPlayerSeesMe=Obs.bWatched;
 SeenAge=bSeesPlayer?0.:SeenAge+Dt; SinceShow+=Dt; // ALIEN-GOALS-20261124
 if (State!=EState::Peek) bShowing=false;
 // (a show seen: looked at while drawn, the first time in that show)
 if (bShowing && !bShowLooked && bPlayerSeesMe && bDrawn) { bShowLooked=true; bShowSeen=true; ++SeenShows; }
 // PHYSICS-20261108: a sound from a thing somewhere (a stone, a can), as against their feet, their breath or the walkie.
 // ALIEN-AI-RISK-20261120: told by what the sound is (FNoise::bOwn). It was told by whether the player stood within two metres of
 // it, which let where an unseen, silent player stood decide whether a curious one went to look at a can.
 const bool bLure=Obs.Heard && Obs.Heard->Lure();
 const TOptional<FVector> Sound=Obs.Heard?TOptional<FVector>(Obs.Heard->At):TOptional<FVector>();
 if (bLure)
 {
  // The same sound heard again the next tick (S47Noise keeps one a third of a second) goes on from the place GoLook got to.
  if (NoiseAge>1.5 || Distance(NoiseAt,*Sound)>1.) LookTry=0;
  NoiseAt=*Sound; NoiseAge=0; bLurePending=bSeesPlayer; bGoLook=Mode==EMode::Curious && !(TargetId==TEXT("heard-sound") && !bAtGoal && Distance(Goal,NoiseAt)<2.);
 }
 if (bSeesPlayer)
 {
  LastKnownPlayer=Obs.Seen->At; LastPlayerEye=Obs.Seen->Eye;
  bHasPlayerMemory=true; MemoryAge=0; KnownBy=ES47From::Sight;
 }
 else if (Sound)
 {
  LastKnownPlayer=*Sound; LastPlayerEye=*Sound+FVector(0,1.5,0);
  bHasPlayerMemory=true; MemoryAge=0; HeardAge=0; bLurePending=false; KnownBy=Obs.Heard->From;
 }
 else if (bLurePending && NoiseAge<3.)
 {
  // Heard while it still had the player in view: once it does not, the newer sound wins over what it saw before.
  LastKnownPlayer=NoiseAt; LastPlayerEye=NoiseAt+FVector(0,1.5,0);
  bHasPlayerMemory=true; MemoryAge=NoiseAge; bLurePending=false; KnownBy=ES47From::Thing;
 }
 else if (Obs.Told && Obs.Told->Age<12. && (!bHasPlayerMemory || Obs.Told->Age<=MemoryAge))
 {
  // ALIEN-AI-CONTRACT-20261122: told, and nothing newer of its own: where it was told, as old as the telling.
  LastKnownPlayer=Obs.Told->At; LastPlayerEye=Obs.Told->Eye;
  bHasPlayerMemory=true; MemoryAge=Obs.Told->Age; KnownBy=Obs.Told->From;
 }
 if (NoiseAge>=3.) bLurePending=bGoLook=false;
 // ROSWELL-SNEAK-20261106-09 (S47SneakFear): what startles a shy one: a sound after a quiet spell or from somewhere new (the heard
 // clue, where it was heard), a lamp coming on it (the feeling of it, no place). It freezes a moment; its body flinches.
 StartleAge+=Dt; FearHold=FMath::Max(0.,FearHold-Dt);
 {
  const bool bFresh=Obs.Heard && (QuietFor>1.2 || Distance(Obs.Heard->At,LastSoundAt)>2.);
  if (Obs.Heard) { QuietFor=0; LastSoundAt=Obs.Heard->At; } else QuietFor+=Dt;
  const bool bLampOn=Obs.bLampOnMe && !bLampBefore; bLampBefore=Obs.bLampOnMe;
  // (a second sound within a second of the first, two sources heard by turns, does not start it again; a lamp always does)
  if (Fearful() && ((bFresh && StartleAge>1.) || bLampOn) && State!=EState::Flee && State!=EState::Hide)
  {
   StartleAge=0; bStartleLamp=!bFresh; if (bFresh) StartleAt=Obs.Heard->At;
   // .65 to 1.05 s, pseudo-random from its age, so that the brain's own random draws stay as they were
   if (bFearStartle) FearHold=FMath::Max(FearHold,bStartleLamp?.9:.65+.4*FMath::Frac(FMath::Sin(Age*12.9898)*43758.5453));
  }
 }
 if (SearchLeft>=0) MemoryAge=FMath::Min(MemoryAge,1.); // FIELD-CHASE: the ring round the last place keeps it in mind until it gives up
 if (MemoryAge>(Mode==EMode::Hunt?16.:12.)) bHasPlayerMemory=false;
 if (bHasPlayerMemory) LookTarget=LastPlayerEye;
 else LookTarget=Eye()+Forward(Yaw+.35*FMath::Sin(Age*.63))*4.;
 // A curious one turns its head to a fresh sound, whatever it was watching.
 if (Mode==EMode::Curious && NoiseAge<1.5) LookTarget=NoiseAt+FVector(0,.3,0);
 HeadYaw=Facing(Eye(),LookTarget);

 // PLAY-31-19: a door shut on it, or a leaf swung over it: out of the doorway first, whatever it was doing (FreeStep).
 if (FreeStep(Dt,World)) return;
 TurnBackStep(World);
 // PLAY-31-19 (-S47AlienDoorTest): a test's errand: only its routes and steps, nothing else decided.
 if (Errand.IsSet()) { ErrandStep(Dt,World); return; }

 DesiredSpeed=DesiredCrouch=0;
 // VISIT-SHAPE-20261117: going. Cover to cover away from the player, a short crouch at each, never a peek back, a stare or a lamp to
 // hold it; seen or near it runs, else it slips off at a walk. The owner takes it away once out of the player's view.
 if (bLeaving)
 {
  if (bSeesPlayer) LeaveFrom=Obs.Seen->At;
  const bool bRun=bPlayerSeesMe || bSeesPlayer || (bHasPlayerMemory && MemoryAge<4.);
  if (State==EState::Hide)
  {
   DesiredCrouch=1.;
   if (StateAge>.8 || bPlayerSeesMe) { Enter(EState::Flee); Path.Reset(); NextPoint=0; bAtGoal=false; RepathAt=Age; }
  }
  else if (State!=EState::Flee) { Enter(EState::Flee); Path.Reset(); NextPoint=0; bAtGoal=false; RepathAt=Age; }
  if (State==EState::Flee)
  {
   DesiredSpeed=bRun?2.25:.9; DesiredCrouch=bRun?.3:.35;
   if (bAtGoal) Enter(EState::Hide);
   else if (Path.IsEmpty() && Age>=RepathAt) { Choose(World,true,true); RepathAt=Age+(bPlanningDeferred?.05:.25); }
  }
  Crouch+=FMath::Clamp(DesiredCrouch-Crouch,-Dt*.9,Dt*.9);
  Move(Dt,World);
  return;
 }
 // Held by a lamp or a sound for a moment, from the visit: whatever it was doing waits, in either mode.
 if (Obs.Held && Mode!=EMode::Stand)
 {
  LookTarget=Obs.Held->At; HeadYaw=Facing(Eye(),LookTarget);
  if (Obs.Held->From==ES47From::Visit) { LastKnownPlayer=Obs.Held->At; LastPlayerEye=Obs.Held->Eye; bHasPlayerMemory=true; MemoryAge=0; HeardAge=0; KnownBy=ES47From::Visit; }
  Path.Reset(); NextPoint=0; bAtGoal=true; Velocity=FVector::ZeroVector;
  Enter(EState::Listen); DecisionAt=Age+1.; RepathAt=Age;
  Yaw=Wrap(Yaw+FMath::Clamp(Wrap(Facing(Pos,LookTarget)-Yaw),-Dt*2.4,Dt*2.4));
  Crouch+=FMath::Clamp(.22-Crouch,-Dt*.9,Dt*.9);
  if (Rules.HoldBack>0)
  {
   const FVector Away=FVector(Pos.X-LookTarget.X,0,Pos.Z-LookTarget.Z).GetSafeNormal();
   // Straight back from it, or off to either side when something stands behind.
   for (const double Turn : {0.,.7,-.7,1.4,-1.4})
   {
    FVector To=Pos+Away.RotateAngleAxisRad(Turn,FVector(0,1,0))*Rules.HoldBack*Dt;
    bool bStep=true;
    if (World.GroundedStep) { const auto Grounded=World.GroundedStep(Pos,To); bStep=Grounded.IsSet()&&Finite(Grounded.GetValue()); if (bStep) To=Grounded.GetValue(); }
    const bool bStand=bStep&&World.CanStand&&World.CanStand(To),bMove=bStand&&World.CanMove&&World.CanMove(Pos,To),bFree=bMove&&!(World.Occupancy&&World.Occupancy(To)>=1.);
    if (bFree)
    {
     const FVector Before=Pos; Pos=To; DistanceTravelled+=FVector::Dist(Pos,Before);
     Velocity=(Pos-Before)/FMath::Max(Dt,1e-6);
     break;
    }
   }
  }
  return;
 }
 if (Mode==EMode::Stand)
 {
  Velocity=FVector::ZeroVector; Path.Reset(); NextPoint=0; bAtGoal=true;
  bStandDone=StateAge>=8.; Crouch=FMath::Max(0.,Crouch-Dt*2.);
  return;
 }
 bStandDone=false;
 // LOOP-R10B (S47Stare): stared at too long, a meeting's body from night five freezes where it stands instead of running; at least
 // FreezeSeconds, and then only once the player looks away (a hunt, after FreezeSeconds whatever: it is a hunt). Near is still near.
 if (Rules.bStareFreeze)
 {
  StareLooked=S47Stare::Look(StareLooked,bPlayerSeesMe,Dt);
  const bool bClose=bSeesPlayer && Distance(Pos,Obs.Seen->At)<S47Stare::NearM;
  if (FrozenFor<0 && S47Stare::Caught(StareLooked) && State!=EState::Contact && !(Mode==EMode::Curious && bClose))
  { FrozenFor=0; CreepAge=-1; ++Freezes; Noticed=0; }
  if (FrozenFor>=0)
  {
   FrozenFor+=Dt;
   const bool bGo=Mode==EMode::Hunt?FrozenFor>=S47Stare::FreezeSeconds:S47Stare::LetGo(FrozenFor,!bPlayerSeesMe);
   if (Mode==EMode::Curious && bClose) { FrozenFor=-1; StareLooked=0; } // too near: it runs, as before (below)
   else if (bGo) { FrozenFor=-1; StareLooked=0; if (Mode==EMode::Curious && bHasPlayerMemory) { CreepAge=0; RepathAt=Age; } }
   else
   {
    // Stock still, low, looking back at the one who looks at it.
    Path.Reset(); NextPoint=0; bAtGoal=true; Velocity=FVector::ZeroVector;
    Enter(EState::Listen); DecisionAt=Age+1.;
    if (bSeesPlayer) LookTarget=Obs.Seen->Eye;
    HeadYaw=Facing(Eye(),LookTarget);
    Crouch+=FMath::Clamp(.45-Crouch,-Dt*.9,Dt*.9);
    return;
   }
  }
 }
 else { StareLooked=0; FrozenFor=CreepAge=-1; }
 // Hunt is explicit (developer control or a warned Freeform event), never an escalation of ordinary curiosity.
 if (Mode==EMode::Hunt)
 {
  // (the place it sees the player at: Obs.Seen is this step's sighting)
  const bool Contact=Rules.bCanContact && Obs.Seen && Distance(Pos,Obs.Seen->At)<.92 &&
   FMath::Abs(Pos.Y-Obs.Seen->At.Y)<.65 && World.Sight && World.Sight(Eye(),Obs.Seen->Eye) &&
   World.CanMove && World.CanMove(Pos,Obs.Seen->At);
  if (Contact)
  {
   Enter(EState::Contact); Path.Reset(); NextPoint=0; bAtGoal=true;
   if (ContactCool<=0) { bContact=true; ContactCool=4.; }
  }
  else if (bHasPlayerMemory && SearchFor>0 && (SearchLeft>=0 || (!bSeesPlayer && State==EState::Search && ((bAtGoal && TargetId==TEXT("last-perceived-player")) || (Path.IsEmpty() && StateAge>4.)))) && !bSeesPlayer && HeardAge>=.1)
  {
   // FIELD-CHASE-20261114: at the last place and nothing there: a ring round it, looking about, then it lets the player go.
   if (SearchLeft<0) { SearchLeft=SearchFor; SearchCentre=LastKnownPlayer; SearchTurn=Yaw+1.1; Path.Reset(); NextPoint=0; bAtGoal=true; RepathAt=Age; }
   Enter(EState::Search);
   SearchLeft-=Dt; DesiredSpeed=HuntSearchSpeed; DesiredCrouch=.24;
   HeadYaw=Yaw+.6*FMath::Sin(Age*1.9); LookTarget=Eye()+Forward(HeadYaw)*4.;
   if ((bAtGoal || Path.IsEmpty()) && Age>=RepathAt)
   {
    SearchTurn+=2.1;
    FVector To=SearchCentre+Forward(SearchTurn)*SearchRadius;
    if (World.GroundedStep) { const auto Grounded=World.GroundedStep(To,To); if (Grounded.IsSet() && Finite(Grounded.GetValue())) To=Grounded.GetValue(); }
    const bool Planned=Plan(To,TEXT("search-ring"),World);
    RepathAt=Age+(Planned?3.5:(bPlanningDeferred?.05:.3));
   }
   if (SearchLeft<=0) { ++GaveUps; SearchLeft=-1; bHasPlayerMemory=false; Path.Reset(); NextPoint=0; bAtGoal=true; Enter(EState::Listen); DecisionAt=Age+2.; }
  }
  else if (bHasPlayerMemory)
  {
   SearchLeft=-1;
   Enter(bSeesPlayer && (!Path.IsEmpty() || Age>=RepathAt)?EState::Hunt:EState::Search);
   DesiredSpeed=bSeesPlayer?HuntSeenSpeed:HuntSearchSpeed; DesiredCrouch=bSeesPlayer?.08:.24;
   if (Age>=RepathAt && (Path.IsEmpty() || FVector::Dist(Goal,LastKnownPlayer)>.55))
   {
    const bool Planned=Plan(LastKnownPlayer,TEXT("last-perceived-player"),World);
    RepathAt=Age+(Planned?.5:(bPlanningDeferred?.05:.35));
   }
   if (SearchFor<=0 && !bSeesPlayer && bAtGoal && StateAge>2.5)
   { bHasPlayerMemory=false; Path.Reset(); Enter(EState::Listen); DecisionAt=Age+2.; }
  }
  else
  {
   if (State==EState::Hunt || State==EState::Search || State==EState::Contact) { Enter(EState::Listen); SearchLeft=-1; }
   if (Age>=DecisionAt)
   {
    if (Choose(World,false,true)) { Enter(EState::Stalk); DecisionAt=Age+3.; }
    else { Enter(EState::Listen); DecisionAt=Age+(bPlanningDeferred?.05:.25); }
   }
   if (State==EState::Stalk) DesiredSpeed=.8;
  }
 }
 else
 {
  // Observation takes a readable moment. Being seen from behind alone does not
  // magically tell the alien where the player is; light or a perceived sound can.
  // (a lit lamp counts only with the look: Obs.bLampOnMe is the look and the lamp together, as the lamp alone never raised the alarm)
  const bool Alarm=(bPlayerSeesMe && (bSeesPlayer || HeardAge<2.)) || Obs.bLampOnMe;
  Noticed=Alarm?Noticed+Dt*(Obs.bLampOnMe?1.5:1.):FMath::Max(0.,Noticed-Dt*.5);
  // PHOTO-SNEAK-20261130 (2, s47.sneak.Stare): a look it feels with no lamp on it and no player it can make out (a crouched, dark
  // player is seen nearer, S47Sneak) it stands two seconds of; what it senses, never the player's own state
  const bool bQuietLook=S47Sneak::StareOn() && !Obs.bLampOnMe && !Obs.Seen.IsSet();
  const bool TooNear=bSeesPlayer && Distance(Pos,LastKnownPlayer)<(Rules.bStareFreeze?S47Stare::NearM:3.);
  // LOOP-R10B: under the stare rule a look does not send it off (it freezes, above); only coming near does.
  // PHOTO-SNEAK-20261130 (2, s47.sneak.Stare): crouched with the lamp off it stands two seconds of a look (NoticeLimit)
  if (Age>1.4 && ((Noticed>NoticeLimit(bQuietLook) && !Rules.bStareFreeze) || TooNear) && State!=EState::Flee && State!=EState::Hide)
  {
   Enter(EState::Flee); Path.Reset(); NextPoint=0; bAtGoal=false;
   Choose(World,true,true); RepathAt=Age+(bPlanningDeferred?.05:.25);
  }
  // PHYSICS-20261108: a stone off to the side draws it: it goes, slowly, to look where it landed, from whatever it was doing.
  // Not out of hiding or flight; it stays put there.
  if (bGoLook && State!=EState::Flee && State!=EState::Hide)
  {
   if (GoLook(NoiseAt,World)) { Enter(EState::Stalk); bGoLook=false; }
   else if (!bPlanningDeferred) bGoLook=false;
  }
  else if (State==EState::Flee || State==EState::Hide) bGoLook=false;
  if (State==EState::Flee || State==EState::Hide) CreepAge=-1;
  // LOOP-R10B: let go from a stare, it comes in towards where it last saw the player, low and slow, only while not looked at, to
  // KeepM short of them; CreepFor seconds, then it keeps to its own ways again.
  if (CreepAge>=0)
  {
   CreepAge+=Dt;
   if (CreepAge>S47Stare::CreepFor || !bHasPlayerMemory) CreepAge=-1;
   else
   {
    Enter(EState::Stalk); DecisionAt=Age+1.;
    const double Far=Distance(Pos,LastKnownPlayer);
    DesiredCrouch=.6; DesiredSpeed=bPlayerSeesMe || Far<=S47Stare::KeepM?0.:.45;
    if (DesiredSpeed>0 && Age>=RepathAt)
    {
     FVector To=LastKnownPlayer+FVector(Pos.X-LastKnownPlayer.X,0,Pos.Z-LastKnownPlayer.Z).GetSafeNormal()*S47Stare::KeepM;
     if (World.GroundedStep) { const auto Grounded=World.GroundedStep(To,To); if (Grounded.IsSet() && Finite(Grounded.GetValue())) To=Grounded.GetValue(); }
     const bool Planned=Plan(To,TEXT("stare-creep"),World);
     RepathAt=Age+(Planned?2.5:(bPlanningDeferred?.05:2.)); // no route there: wait a while before asking again
    }
    Crouch+=FMath::Clamp(DesiredCrouch-Crouch,-Dt*.9,Dt*.9);
    Move(Dt,World);
    return;
   }
  }
  switch (State)
  {
   case EState::Flee:
    DesiredSpeed=2.25; DesiredCrouch=.3;
    if (bAtGoal) { Enter(EState::Hide); DesiredSpeed=0; DecisionAt=Age+Random.FRandRange(2.5f,4.5f); }
    else if (Path.IsEmpty() && Age>=RepathAt)
    { Choose(World,true,true); RepathAt=Age+(bPlanningDeferred?.05:.25); }
    break;
   case EState::Hide:
    DesiredCrouch=1.;
    if (Age>=DecisionAt && !bPlayerSeesMe) { Enter(EState::Idle); Noticed=0; }
    else if (bPlayerSeesMe && StateAge>HideLookFor(S47Sneak::StareOn() && !Obs.bLampOnMe && !Obs.Seen.IsSet()) && Age>=RepathAt)
    { Enter(EState::Flee); Choose(World,true,true); RepathAt=Age+(bPlanningDeferred?.05:.25); }
    break;
   case EState::Peek:
    DesiredCrouch=bTargetWindow?FMath::Clamp(1.-StateAge/1.1,0.,1.):.18;
    // ALIEN-GOALS-20261124 (Show): upright, plain to see, then away to other cover (its flight), not back down into this one.
    if (bShowing) DesiredCrouch=0.;
    {
     // PHOTO-SNEAK-20261130 (2): low and dark the peek or the show at cover lasts twice as long
     const double PeekEnd=StayEnd(Age-StateAge,DecisionAt,S47Sneak::StareOn() && !Obs.bLampOnMe && !Obs.Seen.IsSet());
     if (Age>=PeekEnd && bShowing)
     { bShowing=false; Enter(EState::Flee); Path.Reset(); NextPoint=0; bAtGoal=false; Choose(World,true,true); RepathAt=Age+(bPlanningDeferred?.05:.25); }
     else if (Age>=PeekEnd) { Enter(EState::Hide); DecisionAt=Age+2.5; }
    }
    break;
   case EState::Stalk:
    DesiredSpeed=bHasPlayerMemory?.65:.9; DesiredCrouch=bTargetRoof?.58:.35;
    if (bAtGoal)
    {
     Enter((bTargetCover || bTargetWindow)?EState::Peek:EState::Listen);
     if (State==EState::Listen) DecisionAt=Age+Random.FRandRange(1.8f,3.2f);
     else if (bGoals)
     {
      // ALIEN-GOALS-20261124: come to its cover, it chooses: now and then, unwatched, it shows itself here a moment (Show).
      const S47AlienProfile::FCard& Card=S47AlienProfile::Card(S47AlienAI::EKind::Small);
      const S47AlienProfile::FGoalDo Do=S47AlienProfile::NextGoal(Card,GoalIn());
      GoalNow=Do.Goal;
      if (Do.bShow) { bShowing=true; bShowLooked=false; SinceShow=0; ++Shows; DecisionAt=FMath::Min(DecisionAt,Age+Card.Pursuit.ShowSeconds); }
     }
    }
    else if (Path.IsEmpty() && Age>=RepathAt) { Enter(EState::Listen); DecisionAt=Age+1.; }
    break;
   case EState::Listen:
    DesiredCrouch=.22;
    if (Age>=DecisionAt) Enter(EState::Idle);
    break;
   default:
    if (Sound && HeardAge<.1 && StateAge>.7 && Age-LastListenAt>6.)
    { Enter(EState::Listen); DecisionAt=Age+Random.FRandRange(.9f,1.5f); }
    else if (Age>=DecisionAt)
    {
     if (Choose(World,false,bHasPlayerMemory)) Enter(EState::Stalk);
     else DecisionAt=Age+(bPlanningDeferred?.05:.25);
    }
    break;
  }
 }
 Crouch+=FMath::Clamp(DesiredCrouch-Crouch,-Dt*.9,Dt*.9);
 Move(Dt,World);
}

bool FS47RoswellBrain::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&](bool Pass,const TCHAR* Why)
 { Lines.Add(FString::Printf(TEXT("%s Roswell brain: %s"),Pass?TEXT("ok"):TEXT("FAIL"),Why)); bOk&=Pass; };
 FWorld World;
 World.CanStand=[](const FVector& P) { return Finite(P); };
 World.CanMove=[](const FVector&,const FVector&) { return true; };
 World.FindPath=[](const FVector&,const FVector& To) { return TArray<FVector>{To}; };
 World.Sight=[](const FVector&,const FVector&) { return true; };
 World.Points={{TEXT("west-cover"),FVector(-5,0,4),true,false,false},
               {TEXT("east-window"),FVector(5,0,4),true,false,true}};
 FInput In; In.PlayerFeet=FVector(0,0,8); In.PlayerEye=FVector(0,1.62,8); In.PlayerForward=FVector(0,0,-1);
 FS47RoswellBrain B; B.Start(EMode::Curious,FVector::ZeroVector,0,47);
 for (int32 I=0; I<12; ++I) B.Tick(.1,In,World);
 Check(B.bSeesPlayer && B.bHasPlayerMemory && B.LastKnownPlayer.Equals(In.PlayerFeet),TEXT("visible player creates a real last-seen memory"));
 In.bHeld=true; const double AgeBefore=B.Age, MemoryBefore=B.MemoryAge;
 const FVector PosBefore=B.Pos; B.Tick(10,In,World);
 Check(B.Age==AgeBefore && B.MemoryAge==MemoryBefore && B.Pos.Equals(PosBefore),TEXT("pause freezes movement, decisions and memory age"));
 In.bHeld=false; World.Sight=[](const FVector&,const FVector&) { return false; };
 const FVector KnownBefore=B.LastKnownPlayer; In.PlayerFeet=FVector(20,0,20); In.PlayerEye=In.PlayerFeet+FVector(0,1.62,0);
 B.Tick(.1,In,World);
 Check(!B.bSeesPlayer && B.LastKnownPlayer.Equals(KnownBefore),TEXT("unseen silent player cannot update last-seen position"));
 FS47RoswellBrain Listener; Listener.Start(EMode::Curious,FVector::ZeroVector,PI,17);
 In.PlayerFeet=FVector(0,0,3); In.PlayerEye=In.PlayerFeet+FVector(0,1.62,0); In.PlayerSpeed=0;
 Listener.Tick(.1,In,World);
 Check(!Listener.bHasPlayerMemory,TEXT("stationary player does not create imagined footsteps"));
 In.PlayerSpeed=1.3; Listener.Tick(.1,In,World);
 Check(Listener.bHasPlayerMemory && !Listener.bSeesPlayer,TEXT("nearby real movement can be heard muffled through cover"));
 {
  FS47RoswellBrain Windy; Windy.Start(EMode::Curious,FVector::ZeroVector,PI,17);
  FInput Gale=In; Gale.HearScale=.5;
  Windy.Tick(.1,Gale,World);
  Check(!Windy.bHasPlayerMemory,TEXT("a strong wind covers the same steps through cover (WEATHER-20261108)"));
 }
 {
  // M5 (13 November): standing in the open, facing it: 22 m off is seen on an ordinary night and not on a moonless one; 28 m off only
  // under a full moon high; blowing sand hides 22 m too, and nonsense is the night as tuned.
  FS47RoswellBrain Eyes; Eyes.Start(EMode::Curious,FVector::ZeroVector,0,47);
  FWorld Clear=World; Clear.Sight=[](const FVector&,const FVector&) { return true; };
  FInput Open; Open.PlayerForward=FVector(0,0,-1);
  const auto At=[&](double Metres,double Scale){FInput I=Open;I.PlayerFeet=FVector(0,0,Metres);I.PlayerEye=FVector(0,1.62,Metres);I.SightScale=Scale;return Eyes.Seen(I,Clear);};
  Check(At(22,1.) && !At(22,.85) && !At(28,1.) && At(28,1.25) && !At(22,.6) && At(22,NAN) && At(10,.85),
   TEXT("M5: a full moon shows the player further off, a moonless night or blowing sand less far (S47Weather::SightScale)"));
 }
 In.PlayerSpeed=0; In.Noise=FNoise{FVector(0,0,40),1.}; Listener.Tick(.1,In,World);
 Check(Listener.LastKnownPlayer.Equals(FVector(0,0,3)),TEXT("inaudible distant source cannot retarget an individual"));
 In.Noise.Reset(); In.PlayerFeet=FVector(0,0,5); In.PlayerEye=In.PlayerFeet+FVector(0,1.62,0);
 World.Sight=[](const FVector&,const FVector&) { return true; };
 FS47RoswellBrain Shy; Shy.Start(EMode::Curious,FVector::ZeroVector,0,28);
 for (int32 I=0; I<24; ++I) Shy.Tick(.1,In,World);
 Check((Shy.State==EState::Flee || Shy.State==EState::Hide) && Shy.Mode==EMode::Curious && !Shy.bContact,
  TEXT("a watched ordinary Roswell flees or hides instead of becoming a hunter"));
 {
  // PHOTO-SNEAK-20261130 (2, s47.sneak.Stare): crouched with the lamp off it stands two seconds of a look; standing, lit or Stare 0 as before
  Check(NoticeLimit(false)==NoticeRun && NoticeLimit(true)==S47Sneak::StareSeconds && HideLookFor(false)==HideLook && HideLookFor(true)==S47Sneak::StareSeconds
   && StayEnd(10,13,false)==13 && StayEnd(10,13,true)==16 && StayEnd(10,9,true)==9,
   TEXT("PHOTO-SNEAK (2): a small one looked at runs after 0.65 s standing and 2 s low and dark; a hiding one 1.2 s and 2 s; its peek twice as long low and dark"));
  FInput Low=In; Low.PlayerQuiet=1; Low.bFlashlight=false;
  Check(!RulesOf(Low).bLowDark && !RulesOf(In).bLowDark,
   TEXT("PHOTO-SNEAK (2): the rule is never read from the player's hidden state (alien-ai-risk); the brain uses what it senses (no lamp on it, no player made out)"));
 }
 {
  // LOOP-R10B (S47Stare): a meeting's body on night five stared at three seconds freezes instead of running, stands while looked at,
  // creeps in to KeepM once looked away and never runs from the look; the same body before night five (no rule) runs, as before. A
  // hunt freezes too, and goes on after FreezeSeconds whatever. The owner's gate holds the night, the hour (full tier) and the body.
  FInput Stare=In; Stare.PlayerFeet=FVector(0,0,9); Stare.PlayerEye=Stare.PlayerFeet+FVector(0,1.62,0); Stare.PlayerForward=FVector(0,0,-1);
  FInput Night4=Stare; Stare.bStareFreeze=true;
  FS47RoswellBrain Bold; Bold.Start(EMode::Curious,FVector::ZeroVector,0,28);
  FS47RoswellBrain Old; Old.Start(EMode::Curious,FVector::ZeroVector,0,28);
  bool bRan=false;
  for (int32 I=0; I<30; ++I) { Bold.Tick(.1,Stare,World); Old.Tick(.1,Night4,World); bRan|=Bold.State==EState::Flee || Bold.State==EState::Hide; }
  const bool bFroze=Bold.Frozen() && Bold.Freezes==1 && Bold.Velocity.IsNearlyZero();
  const bool bOldRan=Old.State==EState::Flee || Old.State==EState::Hide;
  const FVector FrozeAt=Bold.Pos;
  for (int32 I=0; I<40; ++I) { Bold.Tick(.1,Stare,World); bRan|=Bold.State==EState::Flee || Bold.State==EState::Hide; }
  const bool bHeld=Bold.Frozen() && Bold.Pos.Equals(FrozeAt);
  FInput Away=Stare; Away.PlayerForward=FVector(0,0,1);
  for (int32 I=0; I<5; ++I) Bold.Tick(.1,Away,World);
  const bool bLetGo=!Bold.Frozen() && Bold.Creeping();
  for (int32 I=0; I<300; ++I) { Bold.Tick(.1,Away,World); bRan|=Bold.State==EState::Flee || Bold.State==EState::Hide; }
  const double Near=Distance(Bold.Pos,Stare.PlayerFeet);
  Check(bFroze && bOldRan && bHeld && bLetGo && !bRan && Near<Distance(FrozeAt,Stare.PlayerFeet)-.5 && Near>=S47Stare::KeepM-.3 && !Bold.bContact,
   *FString::Printf(TEXT("LOOP-R10B: night five stared at 3 s it freezes (ambush), not flees; held while looked at; looked away it creeps in to %.1f m (keeps %.0f); before night five it runs"),Near,S47Stare::KeepM));
  FS47RoswellBrain Hunt; Hunt.Start(EMode::Hunt,FVector(0,0,-14),0,9);
  bool bHuntFroze=false; FVector HuntAt;
  for (int32 I=0; I<26; ++I) { Hunt.Tick(.1,Stare,World); if (Hunt.Frozen() && !bHuntFroze) { bHuntFroze=true; HuntAt=Hunt.Pos; } }
  const bool bStill=Hunt.Frozen() && Hunt.Pos.Equals(HuntAt);
  for (int32 I=0; I<45; ++I) Hunt.Tick(.1,Stare,World);
  Check(bHuntFroze && bStill && !Hunt.Frozen() && Distance(Hunt.Pos,Stare.PlayerFeet)<Distance(HuntAt,Stare.PlayerFeet),
   TEXT("LOOP-R10B: the yard's hunt stared at freezes too, and after four seconds comes on even while looked at"));
  Check(S47Stare::Applies(true,true,5,3.) && !S47Stare::Applies(true,true,4,3.) && !S47Stare::Applies(true,true,5,1.) && !S47Stare::Applies(true,true,5,23.)
   && !S47Stare::Applies(false,true,5,3.) && !S47Stare::Applies(true,false,5,3.) && S47Stare::Applies(true,true,22,1.5),
   TEXT("LOOP-R10B: the stare rule holds only a meeting's body in a live Freeform night, night five on, in the full tier's hours (02:00; 01:00 in week four)"));
  const double At3=4*86400.+3*3600.; // 03:00 on the fifth night's clock
  Check(S47Stare::ForGroup(true,true,true,At3,5) && !S47Stare::ForGroup(false,true,true,At3,5) && !S47Stare::ForGroup(true,false,true,At3,5)
   && !S47Stare::ForGroup(true,true,false,At3,5) && !S47Stare::ForGroup(true,true,true,At3,4) && !S47Stare::ForGroup(true,true,true,4*86400.+1*3600.,5),
   TEXT("LOOP-R10B: the group's gate: a controlled group, in Freeform, rules live, night five, 03:00; a wandering or developer group, Story, a fixture, night four or 01:00, not"));
  // LOOP-R13A (5): out in the county from its full hour (night 9, week two: 23:00), at SARO still from 02:00; night four never.
  Check(S47Stare::Applies(true,true,9,23.5,true) && !S47Stare::Applies(true,true,9,23.5) && !S47Stare::Applies(true,true,4,23.5,true) && !S47Stare::Applies(true,true,9,21.,true)
   && S47Stare::ForGroup(true,true,true,8*86400.+23.5*3600.,9,true) && !S47Stare::ForGroup(true,true,true,8*86400.+23.5*3600.,9,false) && !S47Stare::ForGroup(false,true,true,8*86400.+23.5*3600.,9,true),
   TEXT("LOOP-R13A: a meeting's body out in the county freezes from the county's full hour (23:30 in week two), at SARO only from 02:00; before night five, before that hour, or a wandering group, not"));
 }
 const FVector Remembered=Shy.LastKnownPlayer; Shy.SetMode(EMode::Hunt);
 World.Sight=[](const FVector&,const FVector&) { return false; }; Shy.Tick(.1,In,World);
 Check(Shy.bHasPlayerMemory && Shy.LastKnownPlayer.Equals(Remembered),TEXT("explicit hunt keeps a genuinely perceived recent target after the observer turns away"));
 World.Sight=[](const FVector&,const FVector&) { return true; };
 FS47RoswellBrain Hunter; Hunter.Start(EMode::Hunt,FVector::ZeroVector,0,8);
 In.PlayerFeet=FVector(0,0,8); In.PlayerEye=In.PlayerFeet+FVector(0,1.62,0);
 Hunter.Tick(.1,In,World); const FVector HuntGoal=Hunter.LastKnownPlayer;
 Check(Hunter.State==EState::Hunt && Hunter.Velocity.Size()>0,TEXT("explicit hunt mode pursues a visible target"));
 World.Sight=[](const FVector&,const FVector&) { return false; };
 In.PlayerFeet=FVector(12,0,12); In.PlayerEye=In.PlayerFeet+FVector(0,1.62,0); Hunter.Tick(.1,In,World);
 Check(Hunter.State==EState::Search && Hunter.LastKnownPlayer.Equals(HuntGoal),TEXT("lost sight searches the last perceived point, not the hidden player"));
 World.CanMove=[](const FVector&,const FVector&) { return false; };
 const FVector AtDoor=Hunter.Pos; Hunter.Tick(.1,In,World);
 Check(Hunter.Pos.Equals(AtDoor) && Hunter.Velocity.IsNearlyZero() && !Hunter.bAtGoal,
  TEXT("a newly closed obstacle stops an already planned movement without reaching its goal"));
 FS47RoswellBrain Stander; Stander.Start(EMode::Stand,FVector(2,0,2),0,1);
 for (int32 I=0; I<82; ++I) Stander.Tick(.1,In,World);
 Check(Stander.bStandDone && Stander.Pos.Equals(FVector(2,0,2)),TEXT("stand mode lasts eight seconds without teleporting or starting a chase"));
 World.CanMove=[](const FVector&,const FVector&) { return true; };
 World.FindPath=[](const FVector&,const FVector&) { return TArray<FVector>(); };
 FS47RoswellBrain Trapped; Trapped.Start(EMode::Hunt,FVector::ZeroVector,0,2);
 In.PlayerFeet=FVector(0,0,8); In.PlayerEye=In.PlayerFeet+FVector(0,1.62,0);
 World.Sight=[](const FVector&,const FVector&) { return true; };
 for (int32 I=0; I<20; ++I) Trapped.Tick(.1,In,World);
 Check(Trapped.Pos.IsNearlyZero() && Trapped.DistanceTravelled==0 && !Trapped.bContact,
  TEXT("an empty route never falls back to walking through a blocked world"));
 World.FindPath=[](const FVector&,const FVector& To) { return TArray<FVector>{To}; };
 FS47RoswellBrain Touch; Touch.Start(EMode::Hunt,FVector::ZeroVector,0,3);
 In.PlayerFeet=FVector(0,0,.7); In.PlayerEye=In.PlayerFeet+FVector(0,1.62,0); Touch.Tick(.1,In,World);
 Check(Touch.bContact && Touch.State==EState::Contact && Touch.Velocity.IsNearlyZero(),TEXT("developer contact requires visible nearby player and stops at the player"));
 Touch.Tick(.1,In,World);
 Check(!Touch.bContact,TEXT("contact cue is a cooldown-protected pulse, not a repeated frame event"));
 In.bCanContact=false;
 FS47RoswellBrain Driver;Driver.Start(EMode::Hunt,FVector::ZeroVector,0,6);Driver.Tick(.1,In,World);
 Check(Driver.bSeesPlayer&&!Driver.bContact&&Driver.State!=EState::Contact,
  TEXT("visible driver remains observable but cannot be grabbed through a cab"));
 In.bCanContact=true;
 World.CanMove=[](const FVector&,const FVector&){return false;};
 FS47RoswellBrain BehindGlass;BehindGlass.Start(EMode::Hunt,FVector::ZeroVector,0,5);BehindGlass.Tick(.1,In,World);
 Check(BehindGlass.bSeesPlayer&&!BehindGlass.bContact&&BehindGlass.State!=EState::Contact,
  TEXT("transparent sight alone cannot grab a nearby player through a physical barrier"));
 World.CanMove=[](const FVector&,const FVector&){return true;};
 FInput NoPlayer; NoPlayer.bPlayerValid=false;
 World.Occupancy=[](const FVector& P) { return P.X<0?1.:0.; };
 FS47RoswellBrain Reserved; Reserved.Start(EMode::Curious,FVector::ZeroVector,0,57);
 for (int32 I=0; I<40; ++I) Reserved.Tick(.1,NoPlayer,World);
 Check(Reserved.TargetId==TEXT("east-window") && Reserved.Pos.X>0,
  TEXT("an individual excludes another alien's reserved cover instead of stacking there"));
 World.Occupancy={}; World.Sight=[](const FVector&,const FVector&) { return false; };
 In.PlayerFeet=FVector(0,0,3); In.PlayerEye=In.PlayerFeet+FVector(0,1.62,0); In.PlayerSpeed=1.3;
 FS47RoswellBrain Lurker; Lurker.Start(EMode::Curious,FVector::ZeroVector,PI,19);
 for (int32 I=0; I<60; ++I) Lurker.Tick(.1,In,World);
 Check(Lurker.DistanceTravelled>.3 && Lurker.Mode==EMode::Curious && !Lurker.bContact,
  TEXT("continuous audible footsteps allow cautious stalking after listening, not endless listening"));
 World.Sight=[](const FVector&,const FVector&) { return true; };
 World.FindPath=[](const FVector&,const FVector& To) { return TArray<FVector>{FVector(3,0,0),To}; };
 World.CanMove=[](const FVector& From,const FVector& To)
  { return !(From.X<2.9 && To.Z>1.); };
 In.PlayerSpeed=0; In.PlayerFeet=FVector(0,0,8); In.PlayerEye=In.PlayerFeet+FVector(0,1.62,0);
 FS47RoswellBrain Detour; Detour.Start(EMode::Hunt,FVector::ZeroVector,0,6);
 for (int32 I=0; I<10; ++I) Detour.Tick(.1,In,World);
 Check(Detour.Pos.X>.5 && FMath::Abs(Detour.Pos.Z)<.035 && Detour.DistanceTravelled<3.,
  TEXT("a complete detour follows its first waypoint without cutting or teleporting to the player"));
 int32 Budget=0,Calls=0;
 World.CanMove=[](const FVector&,const FVector&) { return true; };
 World.Sight=[](const FVector&,const FVector&) { return false; };
 World.Points={{TEXT("already-here"),FVector::ZeroVector,true,false,false},
  {TEXT("blocked-cover"),FVector(-3,0,0),true,false,false},{TEXT("reachable"),FVector(3,0,0),false,false,false}};
 World.PlanningReady=[&] { return Budget>0; };
 World.FindPath=[&](const FVector&,const FVector& To)
 { --Budget; ++Calls; return To.X<0?TArray<FVector>():TArray<FVector>{To}; };
 FS47RoswellBrain Fair; Fair.Start(EMode::Curious,FVector::ZeroVector,0,91);
 Check(!Fair.Choose(World,false,true) && Fair.bPlanningDeferred && Calls==0,
  TEXT("an exhausted shared budget defers planning without consuming a candidate"));
 Budget=1;
 Check(!Fair.Choose(World,false,true) && !Fair.bPlanningDeferred && Calls==1,
  TEXT("one rejected cover consumes only one actual route attempt"));
 Budget=1;
 Check(Fair.Choose(World,false,true) && Calls==2 && Fair.TargetId==TEXT("reachable") && !Fair.bAtGoal,
  TEXT("next granted turn explores reachable ground instead of retrying blocked cover or selecting itself"));
 World.PlanningReady={};
 World.FindPath=[](const FVector&,const FVector& To) { return TArray<FVector>{To}; };
 const auto Height=[](double X) { return X>.4?.12:0.; };
 World.CanStand=[&](const FVector& P) { return Finite(P) && FMath::Abs(P.Y-Height(P.X))<.001; };
 World.GroundedStep=[&](const FVector&,const FVector& Desired)->TOptional<FVector>
 { return FVector(Desired.X,Height(Desired.X),Desired.Z); };
 FS47RoswellBrain Ramp; Ramp.Start(EMode::Curious,FVector::ZeroVector,0,92);
 Ramp.Plan(FVector(2,.12,0),TEXT("raised-ground"),World); Ramp.DesiredSpeed=1.;
 for (int32 I=0; I<20; ++I) Ramp.Move(.05,World);
 Check(Ramp.Pos.X>.5 && FMath::Abs(Ramp.Pos.Y-.12)<.001 && Ramp.DistanceTravelled>.5,
  TEXT("short grounded steps follow actual raised terrain instead of an unsupported linear Y interpolation"));
 const FVector SupportedAt=Ramp.Pos;
 World.GroundedStep=[](const FVector&,const FVector&)->TOptional<FVector> { return {}; };
 Ramp.Move(.05,World);
 Check(Ramp.Pos.Equals(SupportedAt) && Ramp.Velocity.IsNearlyZero() && !Ramp.bAtGoal,
  TEXT("a rejected grounded step stops movement without snapping across unsupported ground"));
 {
  // Hold from a visit: stops, faces, eases back; no mode change, and letting go leaves it as it was.
  FWorld Open; Open.CanStand=[](const FVector& P){return Finite(P);};Open.CanMove=[](const FVector&,const FVector&){return true;};
  Open.FindPath=[](const FVector&,const FVector& To){return TArray<FVector>{To};};Open.Sight=[](const FVector&,const FVector&){return true;};
  FInput Lit; Lit.PlayerFeet=FVector(0,0,10); Lit.PlayerEye=FVector(0,1.62,10); Lit.PlayerForward=FVector(0,0,-1); Lit.bFlashlight=true;
  Lit.HoldLook=Lit.PlayerEye; Lit.HoldBack=.5;
  FS47RoswellBrain Held; Held.Start(EMode::Hunt,FVector::ZeroVector,0,4);
  for (int32 I=0; I<20; ++I) Held.Tick(.1,Lit,Open);
  Check(Held.Pos.Z<-.5 && Held.Pos.Z>-1.5 && Held.Mode==EMode::Hunt && !Held.bContact && Held.State==EState::Listen,
   TEXT("a hold stops even a hunter and eases it back from the lamp, slowly, without changing its mode"));
  FInput Noisy=Lit; Noisy.bFlashlight=false; Noisy.HoldBack=0; Noisy.HoldLook=FVector(9,0,0); Noisy.bHoldHeard=true;
  FS47RoswellBrain Turner; Turner.Start(EMode::Curious,FVector::ZeroVector,0,5);
  for (int32 I=0; I<10; ++I) Turner.Tick(.1,Noisy,Open);
  Check(Turner.Pos.IsNearlyZero() && Turner.LastKnownPlayer.Equals(FVector(9,0,0)) && Turner.Mode==EMode::Curious && FMath::Abs(Wrap(Turner.Yaw-Facing(FVector::ZeroVector,FVector(9,0,0))))<.2,
   TEXT("a heard sound turns it to that place and that is what it then knows"));
 }
 {
  // PHYSICS-20261108, the F10 lure, curious (the hunt's is in FS47Handling's test): a small one that has had the player in view,
  // the player low and looking away twelve metres off, a stone landing a few metres to its side and behind it.
  FWorld Yard; Yard.CanStand=[](const FVector& P){return Finite(P);};Yard.CanMove=[](const FVector&,const FVector&){return true;};
  Yard.FindPath=[](const FVector&,const FVector& To){return TArray<FVector>{To};};Yard.Sight=[](const FVector&,const FVector&){return true;};
  Yard.Points={{TEXT("west-cover"),FVector(-5,0,4),true,false,false}};
  FInput Low; Low.PlayerFeet=FVector(0,0,10); Low.PlayerEye=FVector(0,1.1,10); Low.PlayerForward=FVector(0,0,1); Low.PlayerQuiet=1;
  const FVector StoneAt(3,0,-1.5);
  // Watched first in the open, then the stone (loudness .8: a stone on dirt, heard to eight metres), then five seconds in After.
  const auto Lure=[&](FS47RoswellBrain& Small,double Loud,const FWorld& After,bool& bKnewPlayer,double& OutBefore)
  {
   for (int32 I=0; I<12; ++I) Small.Tick(.1,Low,Yard);
   bKnewPlayer=Small.bHasPlayerMemory && Small.LastKnownPlayer.Equals(Low.PlayerFeet);
   FInput Thrown=Low; Thrown.Noise=FNoise{StoneAt,Loud};
   Small.Tick(.1,Thrown,After);
   OutBefore=Distance(Small.Pos,StoneAt);
   for (int32 I=0; I<50; ++I) Small.Tick(.1,Low,After);
  };
  bool bKnew=false; double Before=0;
  // The player gone out of its sight as the stone lands: what it hears now wins over what it saw.
  FWorld Ducked=Yard; Ducked.Sight=[Hide=Low.PlayerEye](const FVector&,const FVector& To){return Distance(To,Hide)>1.;};
  FS47RoswellBrain Hidden; Hidden.Start(EMode::Curious,FVector::ZeroVector,0,61);
  Lure(Hidden,.8,Ducked,bKnew,Before);
  Check(bKnew && Hidden.Mode==EMode::Curious && Hidden.LastKnownPlayer.Equals(StoneAt) && Distance(Hidden.Pos,StoneAt)<Before-1. && Hidden.State!=EState::Flee,
   TEXT("curious: a stone heard with the player out of sight wins over the old sighting, and it goes slowly to look there"));
  // Still in view as it lands: it turns to the sound and goes to look, and once the player is behind it the stone is what it knows.
  FS47RoswellBrain Watching; Watching.Start(EMode::Curious,FVector::ZeroVector,0,61);
  Lure(Watching,.8,Yard,bKnew,Before);
  Check(bKnew && !Watching.bSeesPlayer && Watching.LastKnownPlayer.Equals(StoneAt) && Distance(Watching.Pos,StoneAt)<Before-1. && Distance(Watching.Pos,Low.PlayerFeet)>8. && Watching.Mode==EMode::Curious,
   TEXT("curious: a stone landing while it watches the player draws it off, and when it no longer sees the player it takes them to be there"));
  // Too faint to carry to where it stands: nothing changes.
  FS47RoswellBrain Far; Far.Start(EMode::Curious,FVector::ZeroVector,0,61);
  Lure(Far,.2,Yard,bKnew,Before);
  Check(bKnew && Far.NoiseAge>1e5 && Far.TargetId!=TEXT("heard-sound") && !Far.LastKnownPlayer.Equals(StoneAt),TEXT("curious: a stone too faint to reach it changes nothing"));
 }
 {
  // STONE-LURE-20261109: the F10 line "Draw a small one off with a stone" at its own distances (the run of 9 November, 03:23): the
  // player low, the stone thrown three metres to the small one's side and a metre and a half beyond it, first down loud (a stone on
  // dirt at 6.6 m/s: .8, heard to eight metres), a softer bounce 1.6 m on (.37), at rest 2.9 m on from where it first hit; the view
  // turned away as it is thrown, and looked at 3.6 s after it first hit. Where it first hit is by the walk zones' wall: no route
  // ends on that spot itself, one does half a metre off. One route a tick, as FS47RoswellGroup grants each of them.
  FVector Wall(1e6,0,1e6);
  bool bRouted=false;
  FWorld Lot; Lot.CanStand=[](const FVector& P){return Finite(P);}; Lot.CanMove=[](const FVector&,const FVector&){return true;};
  Lot.Sight=[](const FVector&,const FVector&){return true;};
  Lot.PlanningReady=[&bRouted]{return !bRouted;};
  Lot.FindPath=[&](const FVector&,const FVector& To){ bRouted=true; return Distance(To,Wall)<.5?TArray<FVector>():TArray<FVector>{To}; };
  const auto Turn=[&](FS47RoswellBrain& Small,const FInput& I){ bRouted=false; Small.Tick(.1,I,Lot); };
  FInput Low; Low.PlayerFeet=FVector::ZeroVector; Low.PlayerEye=FVector(0,1.1,0); Low.PlayerQuiet=1;
  struct FLureRun { FVector Was=FVector::ZeroVector, First=FVector::ZeroVector, Second=FVector::ZeroVector, Rest=FVector::ZeroVector; bool bBolted=false; };
  // Before seconds looking where Look points, .4 s aimed at where the stone will come down, thrown (and the view turned away,
  // unless bStare), .9 s in the air, the two hits, then on to F10's look.
  const auto Run=[&](FS47RoswellBrain& Small,double Before,const FVector& Look,bool bStare)
  {
   FLureRun R;
   FInput Pre=Low; Pre.PlayerForward=Look.GetSafeNormal();
   for (int32 I=0; I<FMath::RoundToInt(Before*10.); ++I) Turn(Small,Pre);
   const FVector ToBody=FVector(Small.Pos.X,0,Small.Pos.Z).GetSafeNormal(), Side(-ToBody.Z,0,ToBody.X);
   R.First=Small.Pos+Side*3.+ToBody*1.5; R.First.Y=0;
   const FVector On=FVector(R.First.X,0,R.First.Z).GetSafeNormal();
   R.Second=R.First+On*1.6; R.Rest=R.First+On*2.9; Wall=R.First;
   FInput Aim=Low; Aim.PlayerForward=(R.First+FVector(0,.1,0)-Low.PlayerEye).GetSafeNormal();
   for (int32 I=0; I<4; ++I) Turn(Small,Aim);
   R.Was=Small.Pos;
   FInput After=bStare?Pre:Aim; if (!bStare) After.PlayerForward=FVector(-Aim.PlayerForward.X,Aim.PlayerForward.Y,-Aim.PlayerForward.Z);
   for (int32 I=0; I<9; ++I) { Turn(Small,After); R.bBolted|=Small.State==EState::Flee || Small.State==EState::Hide; }
   FInput Hit=After; Hit.Noise=FNoise{R.First,.8};
   for (int32 I=0; I<4; ++I) Turn(Small,Hit);
   Hit.Noise=FNoise{R.Second,.37};
   for (int32 I=0; I<3; ++I) Turn(Small,Hit);
   for (int32 I=0; I<29; ++I) Turn(Small,After);
   return R;
  };
  // As F10 has it now: the player gone back to seven metres from it, low and looking away, then turning only to aim.
  FS47RoswellBrain Drawn; Drawn.Start(EMode::Curious,FVector(0,0,-7),0,47);
  const FLureRun D=Run(Drawn,1.5,FVector(0,0,1),false);
  const double Belief=FMath::Min(Distance(Drawn.LastKnownPlayer,D.First),Distance(Drawn.LastKnownPlayer,D.Rest));
  Check(!D.bBolted && Drawn.Mode==EMode::Curious && Drawn.TargetId==TEXT("heard-sound") && Belief<2. && Distance(Drawn.Pos,D.First)<Distance(D.Was,D.First)-.5 &&
   Drawn.State!=EState::Flee && Drawn.State!=EState::Hide,
   TEXT("F10 lure at its distances: seven metres off and looking away, a stone by a wall it cannot stand at draws it to a step short of there, and it takes you to be there"));
  // As F10 ran it: come up 2.8 m in front of the view and looked at for 2.5 s. It bolts first, and a stone does not draw it back.
  FS47RoswellBrain Near; Near.Start(EMode::Curious,FVector(0,0,-2.8),0,47);
  const FLureRun N=Run(Near,2.5,FVector(0,0,-1),false);
  Check(N.bBolted && Near.TargetId!=TEXT("heard-sound") && Near.Mode==EMode::Curious && !Near.bContact,
   TEXT("F10 lure as it ran: one stood over and watched from 2.8 m bolts, and the stone after does not draw it"));
  // Standing in front of it five metres off and looking at it all along: no lure works on it.
  FS47RoswellBrain Stared; Stared.Start(EMode::Curious,FVector(0,0,-5),0,47);
  const FLureRun S=Run(Stared,1.5,FVector(0,0,-1),true);
  Check(S.bBolted && Stared.TargetId!=TEXT("heard-sound") && Stared.Mode==EMode::Curious && !Stared.bContact,
   TEXT("a stone thrown while the player stands in front of it and watches it draws nothing: it bolts"));
 }
 {
  // FIELD-CHASE-20261114: a small one hunting loses the player behind something, goes to the last place it saw them, rings it for
  // SearchFor seconds and lets them go; seen again during the ring, the hunt goes on.
  FWorld Yard; Yard.CanStand=[](const FVector& P){return Finite(P);};Yard.CanMove=[](const FVector&,const FVector&){return true;};
  Yard.FindPath=[](const FVector&,const FVector& To){return TArray<FVector>{To};};
  bool bWall=false; Yard.Sight=[&bWall](const FVector&,const FVector&){return !bWall;};
  FInput Seen; Seen.PlayerFeet=FVector(0,0,6); Seen.PlayerEye=FVector(0,1.62,6); Seen.PlayerForward=FVector(0,0,1);
  const double For=FS47FieldChase::Temper(0).SearchSeconds;
  const auto Run=[&](FS47RoswellBrain& B,bool bReturn,double& OutSearchAt,double& OutGaveAt,double& OutNearest)
  {
   B.Start(EMode::Hunt,FVector::ZeroVector,0,71); B.SearchFor=For; B.SearchRadius=FS47FieldChase::Temper(0).SearchRadius;
   bWall=false;
   for (int32 I=0; I<5; ++I) B.Tick(.1,Seen,Yard);
   bWall=true; FInput Gone=Seen; Gone.PlayerFeet=FVector(14,0,12); Gone.PlayerEye=FVector(14,1.1,12); Gone.PlayerQuiet=1;
   OutSearchAt=OutGaveAt=-1; OutNearest=1e6; const FVector Last=B.LastKnownPlayer;
   for (int32 I=0; I<400 && B.GaveUps==0; ++I)
   {
    if (bReturn && OutSearchAt>=0 && B.Age>OutSearchAt+3) bWall=false;
    B.Tick(.1,bWall?Gone:Seen,Yard);
    OutNearest=FMath::Min(OutNearest,Distance(B.Pos,Last));
    if (OutSearchAt<0 && B.Searching()) OutSearchAt=B.Age;
    if (bReturn && !bWall && B.bSeesPlayer) break;
   }
   if (B.GaveUps>0) OutGaveAt=B.Age;
   bWall=false;
  };
  FS47RoswellBrain Lost; double SearchAt=0,GaveAt=0,Nearest=0;
  Run(Lost,false,SearchAt,GaveAt,Nearest);
  Check(SearchAt>0 && GaveAt>0 && Nearest<.6 && FMath::Abs(GaveAt-SearchAt-For)<.35 && !Lost.bHasPlayerMemory && Lost.Mode==EMode::Hunt && !Lost.bContact,
   TEXT("field chase: a small one goes to the last place it saw the player, rings it for its time and gives up"));
  FS47RoswellBrain Again; Run(Again,true,SearchAt,GaveAt,Nearest);
  Check(SearchAt>0 && GaveAt<0 && Again.GaveUps==0 && Again.bSeesPlayer && Again.bHasPlayerMemory && !Again.Searching(),TEXT("field chase: seen again during the ring, the small one hunts on"));
 }
 {
  // VISIT-SHAPE-20261117 (Tom's d98, night 3): a SARO visit's small one has an end. Its time is bounded; on nights two to four (no
  // stare rule) come close to, it runs and never hunts, and once it has run it leaves, away from the player, never back to peek; it is
  // taken away only off the player's screen; and no body comes on the big night's night.
  namespace V=S47VisitShape;
  Check(!V::ShouldLeave(true,false,V::VisitMax-.1) && V::ShouldLeave(true,false,V::VisitMax) && V::ShouldLeave(true,true,1.) &&
   !V::ShouldLeave(false,true,1e6) && V::ShouldLeave(true,false,NAN),
   TEXT("visit shape: a shaped visit's body leaves once it has run or by VisitMax, whatever else; an unshaped one (field, site) is left to its owner"));
  FWorld Yard; Yard.CanStand=[](const FVector& P){return Finite(P);}; Yard.CanMove=[](const FVector&,const FVector&){return true;};
  Yard.FindPath=[](const FVector&,const FVector& To){return TArray<FVector>{To};}; Yard.Sight=[](const FVector&,const FVector&){return true;};
  for (int32 I=0; I<12; ++I) Yard.Points.Add({FString::Printf(TEXT("yard-%d"),I),FVector(FMath::Sin(I*.52)*(6.+I),0,FMath::Cos(I*.52)*(6.+I)-4.),I%2==0,false,I%3==0});
  // Never looked at, it keeps to its peering; the bound alone ends it.
  {
   FS47RoswellBrain Quiet; Quiet.Start(EMode::Curious,FVector::ZeroVector,0,33);
   FInput Away; Away.PlayerFeet=FVector(0,0,30); Away.PlayerEye=FVector(0,1.62,30); Away.PlayerForward=FVector(0,0,1);
   double LeftAt=-1;
   for (int32 I=0; I<2000 && LeftAt<0; ++I)
   {
    Quiet.Tick(.1,Away,Yard);
    if (V::ShouldLeave(true,Quiet.State==EState::Flee,Quiet.Age)) { LeftAt=Quiet.Age; Quiet.Leave(Away.PlayerFeet); }
   }
   Check(LeftAt>0 && LeftAt<=V::VisitMax+.2 && Quiet.Leaving() && !Quiet.bContact,
    *FString::Printf(TEXT("visit shape: unlooked at, the visit's body leaves within its bound (%.0f s of %.0f)"),LeftAt,V::VisitMax));
  }
  for (int32 Night=2; Night<=4; ++Night)
  {
   const bool bStare=S47Stare::Applies(true,true,Night,2.5);
   FS47RoswellBrain Peer; Peer.Start(EMode::Curious,FVector::ZeroVector,0,40+Night);
   FInput Walk; Walk.PlayerForward=FVector(0,0,-1); Walk.bStareFreeze=bStare; Walk.PlayerSpeed=1.3;
   bool bRan=false, bHunted=false; double RanAt=-1;
   for (int32 I=0; I<60 && !bRan; ++I)
   {
    const double Z=FMath::Max(1.5,10.-I*.25); Walk.PlayerFeet=FVector(0,0,Z); Walk.PlayerEye=FVector(0,1.62,Z);
    Peer.Tick(.1,Walk,Yard); bHunted|=Peer.Mode==EMode::Hunt || Peer.bContact || Peer.State==EState::Contact;
    if (V::ShouldLeave(true,Peer.State==EState::Flee,Peer.Age)) { bRan=true; RanAt=Distance(Peer.Pos,Walk.PlayerFeet); Peer.Leave(Walk.PlayerFeet); }
   }
   const double From=Distance(Peer.Pos,Walk.PlayerFeet); bool bPeeked=false;
   for (int32 I=0; I<120; ++I) { Peer.Tick(.1,Walk,Yard); bPeeked|=Peer.State==EState::Peek || Peer.State==EState::Stalk; bHunted|=Peer.bContact || Peer.Mode==EMode::Hunt; }
   const double Then=Distance(Peer.Pos,Walk.PlayerFeet);
   Check(!bStare && bRan && !bHunted && !bPeeked && Peer.Leaving() && Then>From+2.,
    *FString::Printf(TEXT("visit shape: night %d, come close to (%.1f m) it runs, never hunts, and leaves (%.1f m -> %.1f m), no peek back"),Night,RanAt,From,Then));
  }
  {
   const FVector Cam(0,1.62,0), Ahead(0,0,1);
   Check(V::OnScreen(Cam,Ahead,FVector(0,1,10),true) && !V::OnScreen(Cam,Ahead,FVector(0,1,-10),true) && !V::OnScreen(Cam,Ahead,FVector(0,1,10),false) &&
    !V::OnScreen(Cam,Ahead,FVector(0,1,V::ScreenReach+5),true) && !V::OnScreen(Cam,Ahead,FVector(10,1,1),true),
    TEXT("visit shape: on screen is in front, in reach and in clear sight; behind, to the side or behind a wall is not"));
   double U=0; bool bGoneInView=false, bGone=false;
   for (int32 I=0; I<40; ++I) { U=V::Unseen(U,true,.1); bGoneInView|=V::Gone(true,true,U,I*.1); }
   for (int32 I=0; I<20 && !bGone; ++I) { U=V::Unseen(U,false,.1); bGone=V::Gone(false,true,U,4.+I*.1); }
   Check(!bGoneInView && bGone && U>=V::UnseenHold-1e-6 && U<V::UnseenHold+.11 && V::Gone(false,false,0,0) && !V::Gone(true,false,10,V::LeaveSoft+1) &&
    V::Gone(false,true,0,V::LeaveSoft) && V::Gone(true,true,0,V::LeaveHard) && V::Gone(true,true,0,NAN),
    TEXT("visit shape: a leaving body is not taken away on screen before LeaveHard; behind cover at once, in the open after UnseenHold off screen, after LeaveSoft at once off screen"));
   // The group's own flow (FS47RoswellGroup::Update: ShouldLeave -> Step -> Leave -> Gone), with the brain and the screen as they are.
   const auto Run=[&](const FWorld& W,bool bTurnAway,double& OutLeft,double& OutGone,bool& bOutGoneOnScreen)
   {
    FS47RoswellBrain Body; Body.Start(EMode::Curious,FVector::ZeroVector,0,77);
    FInput Look; Look.PlayerFeet=FVector(0,0,7); Look.PlayerEye=FVector(0,1.62,7); Look.PlayerForward=FVector(0,0,-1); Look.PlayerSpeed=1.3;
    V::FLeave L; OutLeft=OutGone=-1; bOutGoneOnScreen=false; double T=0;
    for (int32 I=0; I<1000 && OutGone<0; ++I)
    {
     Body.Tick(.1,Look,W); T+=.1;
     const bool bClear=W.Sight(Look.PlayerEye,Body.Eye());
     const bool bOn=L.bLeaving && V::OnScreen(Look.PlayerEye,Look.PlayerForward,Body.Eye(),bClear);
     switch (V::Step(L,V::ShouldLeave(true,Body.State==EState::Flee,Body.Age),bOn,bClear,.1))
     {
      case V::EStep::Began: Body.Leave(Look.PlayerFeet); OutLeft=T; if (bTurnAway) Look.PlayerForward=FVector(0,0,1); break;
      case V::EStep::Gone: OutGone=T; bOutGoneOnScreen=bOn; break;
      default: break;
     }
    }
   };
   double Left=0, GoneAt=0; bool bOnWhenGone=false;
   Run(Yard,true,Left,GoneAt,bOnWhenGone);
   Check(Left>0 && GoneAt>Left && GoneAt-Left<=V::UnseenHold+.25 && !bOnWhenGone,
    *FString::Printf(TEXT("visit shape (group flow): seen, it runs (%.1f s), and once the player turns away it is gone off screen (%.1f s later)"),Left,GoneAt-Left));
   Run(Yard,false,Left,GoneAt,bOnWhenGone);
   Check(Left>0 && GoneAt>Left && GoneAt-Left<=V::LeaveHard+.25,
    *FString::Printf(TEXT("visit shape (group flow): watched all along, it still goes within LeaveHard (%.1f s)"),GoneAt-Left));
   FWorld Pen=Yard; Pen.Points.Reset(); Pen.CanStand=[](const FVector& P){return Finite(P) && P.SizeSquared()<.01;};
   Run(Pen,false,Left,GoneAt,bOnWhenGone);
   Check(Left>0 && GoneAt>Left && GoneAt-Left<=V::LeaveHard+.25,
    TEXT("visit shape (group flow): with nowhere to run, in plain sight, it is still taken away by LeaveHard"));
   Check(V::BodyMay(false,false) && !V::BodyMay(true,false) && !V::BodyMay(false,true),
    TEXT("visit shape: no small one's body comes while the big night is on or on its night"));
  }
 }
 {
  // PLAY-31-19 (picture 17: the figure stood in the closed entrance door). A door shut across a doorway at z 0, its leaf 45 mm thick,
  // the opening 1.2 m wide: a body (radius .22) may not stand within .2425 of the leaf's middle there. It came from -z (facing +z).
  const auto Shut=[](const FVector& P){ return Finite(P) && !(FMath::Abs(P.X)<.6 && FMath::Abs(P.Z)<.2425); };
  const auto Plant=[Shut](const FVector& P)->TOptional<FVector>{ return Shut(P)?TOptional<FVector>(FVector(P.X,0,P.Z)):TOptional<FVector>(); };
  const auto Open=[](const FVector&,const FVector&){ return true; };
  const auto None=[](const FVector&)->TOptional<FVector>{ return {}; };
  const TOptional<FVector> Back=NearestFree(FVector(0,0,-.05),PI,FreeReachM,Plant,Open);
  const TOptional<FVector> Through=NearestFree(FVector(0,0,.08),PI,FreeReachM,Plant,Open);
  const TOptional<FVector> Middle=NearestFree(FVector(0,0,0),PI,FreeReachM,Plant,Open);
  const TOptional<FVector> Walled=NearestFree(FVector(0,0,0),PI,FreeReachM,None,Open);
  const TOptional<FVector> Crossed=NearestFree(FVector(0,0,-.05),PI,FreeReachM,Plant,[](const FVector&,const FVector& To){ return To.Z>0; });
  Check(Back && Back->Z<-.24 && Back->Z>-.45 && Through && Through->Z>.24 && Through->Z<.45 && Middle && Middle->Z<-.24 && !Walled && Crossed && Crossed->Z>.24,
   TEXT("PLAY-31-19: caught in a shut door the nearest free place is on the side its middle is on, the way back on a tie, none when walled in, and never where the way out is not clear"));
  FWorld Door; Door.CanStand=Shut; Door.CanMove=[Shut](const FVector& A,const FVector& B){ return Shut(A) && Shut(B); };
  Door.FindPath=[](const FVector&,const FVector& To){ return TArray<FVector>{To}; }; Door.Sight=[](const FVector&,const FVector&){ return false; };
  Door.FreeFrom=[Plant](const FVector& At,double BackYaw){ return NearestFree(At,BackYaw,FreeReachM,Plant,[](const FVector&,const FVector&){ return true; }); };
  FInput Nobody; Nobody.bPlayerValid=false;
  const auto Run=[&](FS47RoswellBrain& Body,const FWorld& W,int32 Ticks,double& MaxJump,bool& bOtherSide,double Side)
  {
   FVector Last=Body.Pos; MaxJump=0; bOtherSide=false;
   for (int32 I=0; I<Ticks; ++I) { Body.Tick(.1,Nobody,W); MaxJump=FMath::Max(MaxJump,FVector::Dist(Body.Pos,Last)); bOtherSide|=Body.Pos.Z*Side>.2; Last=Body.Pos; }
  };
  double Jump=0; bool bOther=false;
  FS47RoswellBrain Caught; Caught.Start(EMode::Curious,FVector(0,0,-.05),0,71); Caught.bFreeDoorways=true;
  Run(Caught,Door,3,Jump,bOther,1.);
  const bool bCowers=Caught.Flinching() && Caught.State==EState::Hide;
  const double FirstJump=Jump; const bool bFirstOther=bOther;
  Run(Caught,Door,17,Jump,bOther,1.);
  Jump=FMath::Max(Jump,FirstJump); bOther|=bFirstOther;
  Check(Caught.Unsticks==1 && Shut(Caught.Pos) && Caught.Pos.Z<-.24 && !bOther && Jump>.05 && Jump<=FreeSpeed*.1+1e-6 && bCowers && !Caught.Freeing(),
   *FString::Printf(TEXT("PLAY-31-19: a door shut on a small one: it backs out the way it came at its own pace (%.2f m a tenth at most, never one jump), cowers by the door, and stands free"),Jump));
  FS47RoswellBrain Most; Most.Start(EMode::Hunt,FVector(0,0,.08),0,72); Most.bFreeDoorways=true;
  Run(Most,Door,10,Jump,bOther,-1.);
  Check(Most.Unsticks==1 && Shut(Most.Pos) && Most.Pos.Z>.24 && !bOther,
   TEXT("PLAY-31-19: most of the way through when the door shut, it goes on through"));
  FS47RoswellBrain Old; Old.Start(EMode::Curious,FVector(0,0,-.05),0,73);
  Run(Old,Door,20,Jump,bOther,1.);
  FWorld Tight=Door; Tight.FreeFrom=[None](const FVector& At,double BackYaw){ return NearestFree(At,BackYaw,FreeReachM,None,[](const FVector&,const FVector&){ return true; }); };
  FS47RoswellBrain Boxed; Boxed.Start(EMode::Curious,FVector(0,0,-.05),0,74); Boxed.bFreeDoorways=true;
  Run(Boxed,Tight,20,Jump,bOther,1.);
  Check(Old.Pos.Equals(FVector(0,0,-.05)) && Old.Unsticks==0 && Boxed.Pos.Equals(FVector(0,0,-.05)) && Boxed.Unsticks==0,
   TEXT("PLAY-31-19: switched off it stands as before, and with nowhere free near it is never put somewhere (no teleport)"));
  // Its way out is a search of its own: while the shared frame budget is spent it waits (no search, no step out), and the step it is
  // granted it goes.
  bool bOutGranted=false; int32 OutSearches=0;
  FWorld Queue=Door; Queue.PlanningReady=[&bOutGranted]{ return bOutGranted; };
  Queue.FreeFrom=[&OutSearches,Plant](const FVector& At,double BackYaw){ ++OutSearches; return NearestFree(At,BackYaw,FreeReachM,Plant,[](const FVector&,const FVector&){ return true; }); };
  FS47RoswellBrain Queued; Queued.Start(EMode::Curious,FVector(0,0,-.05),0,76); Queued.bFreeDoorways=true;
  for (int32 I=0; I<10; ++I) Queued.Tick(.1,Nobody,Queue);
  const bool bWaited=OutSearches==0 && Queued.Unsticks==0 && !Queued.Freeing();
  bOutGranted=true; Queued.Tick(.05,Nobody,Queue);
  Check(bWaited && OutSearches==1 && Queued.Unsticks==1 && Queued.Freeing(),
   TEXT("PLAY-31-19: its way out of a doorway waits its turn in the shared frame budget like a route (no search while it is spent), and goes the step it is granted"));
  // Pressed against a doorway it cannot pass (something stands in it: its steps there are refused, its route is not), a hunt turns
  // back to where it was a few metres before instead of standing in it; switched off it stays pressed there.
  FWorld Jam; Jam.CanStand=[](const FVector& P){ return Finite(P); }; Jam.CanMove=[](const FVector&,const FVector&){ return true; };
  Jam.FindPath=[](const FVector&,const FVector& To){ return TArray<FVector>{To}; }; Jam.Sight=[](const FVector&,const FVector&){ return true; };
  Jam.Occupancy=[](const FVector& P){ return P.Z>-.3 && P.Z<.3?1.:0.; };
  FInput Beyond; Beyond.PlayerFeet=FVector(0,0,6); Beyond.PlayerEye=FVector(0,1.62,6); Beyond.PlayerForward=FVector(0,0,1);
  const auto Press=[&](bool bOn,double& Farthest,bool& bInDoor)
  {
   FS47RoswellBrain H; H.Start(EMode::Hunt,FVector(0,0,-4),0,75); H.bFreeDoorways=bOn; Farthest=-1e9; bInDoor=false;
   double Low=0;
   for (int32 I=0; I<60; ++I) { H.Tick(.1,Beyond,Jam); bInDoor|=H.Pos.Z>-.3; if (I>15) Low=FMath::Min(Low,H.Pos.Z); }
   Farthest=Low; return H.TurnBacks;
  };
  double BackTo=0,StayLow=0; bool bIn=false,bInOld=false;
  const int32 Turned=Press(true,BackTo,bIn), Never=Press(false,StayLow,bInOld);
  Check(Turned>=1 && BackTo<-1.5 && !bIn && Never==0 && StayLow>-1. && !bInOld,
   *FString::Printf(TEXT("PLAY-31-19: refused three times at a doorway a hunt turns back %.1f m to where it was (switched off it stays pressed at %.1f m)"),BackTo,StayLow));
 }
 {
  // PLAY-31-19 (s47.alien.DoorPass2): a door shut across the rest of its route drops the route and asks again now; one beside the
  // route, or with the switch off, changes nothing; a door opened makes one without a route ask now.
  const FBox2D Doorway(FVector2D(-.5,2.),FVector2D(.5,3.));
  const auto Routed=[](bool bOn,double X)
  {
   FS47RoswellBrain Body; Body.Start(EMode::Curious,FVector(X,0,0),0,77); Body.bDoorPass2=bOn;
   Body.Path={FVector(X,0,1.5),FVector(X,0,4.)}; Body.NextPoint=0; Body.bAtGoal=false; Body.RepathAt=Body.Age+2.;
   return Body;
  };
  FS47RoswellBrain Through=Routed(true,0.), Beside=Routed(true,3.), Off=Routed(false,0.);
  Through.DoorChanged(Doorway,false); Beside.DoorChanged(Doorway,false); Off.DoorChanged(Doorway,false);
  FS47RoswellBrain Waiting; Waiting.Start(EMode::Curious,FVector::ZeroVector,0,78); Waiting.bDoorPass2=true; Waiting.bAtGoal=false; Waiting.RepathAt=Waiting.Age+2.;
  Waiting.DoorChanged(Doorway,true);
  Check(Through.Path.IsEmpty() && Through.RepathAt<=Through.Age && Through.DoorReplans==1 && Beside.Path.Num()==2 && Beside.DoorReplans==0 &&
   Off.Path.Num()==2 && Off.DoorReplans==0 && Waiting.RepathAt<=Waiting.Age && Waiting.DoorReplans==1,
   TEXT("PLAY-31-19: a door shut across its route makes it ask again at once (not one beside the route, nothing switched off); a door opened makes one waiting for a route ask now"));
 }
 // PLAY-1127-D (s47.alien.DoorThresholds): on SARO's own zones (the restroom's from S47SaroToilet::WalkRects, the office's threshold as
 // S47Office adds it, a web door's zone, the corridor), what ReadDoorRects adds is the restroom's and the office's thresholds only, the
 // restroom's along x (the corridor to the room) over the wall's thickness; with the switch at 0, nothing
 {
  TArray<FS47Rect> Zones,Cols;
  Zones.Add({-5.75,1.75,4.84,6.57,TEXT("corridor"),true});
  Zones.Add({-2.88,-1.92,4.2,5.05,TEXT("southDoor"),false});
  S47SaroToilet::WalkRects(Zones,Cols);
  Zones.Add({-.08,1.,5.70,7.50,TEXT("office:thresholdZone"),false});
  TArray<FVector4> On,Off; TArray<uint8> OnX,OffX;
  FS47RoswellWorld::ThresholdRects(Zones,true,On,OnX);
  FS47RoswellWorld::ThresholdRects(Zones,false,Off,OffX);
  const FS47Rect* T=Zones.FindByPredicate([](const FS47Rect& R){return R.Id==TEXT("saroToilet:threshold");});
  const bool bToilet=T&&On.Num()>=1&&On[0]==FVector4(T->MinX,T->MaxX,T->MinZ,T->MaxZ)&&OnX[0]==1&&
   T->MinX<S47SaroToilet::WallX0&&T->MaxX>S47SaroToilet::WallX1&&S47SaroToilet::WallX1-S47SaroToilet::WallX0<=.40&&
   T->MaxZ-T->MinZ>=2*FS47RoswellWorld::Radius+.3;
  Check(T&&On.Num()==2&&OnX.Num()==2&&bToilet&&On[1]==FVector4(-.08,1.,5.70,7.50)&&OnX[1]==0&&Off.IsEmpty()&&OffX.IsEmpty()&&
   !FS47RoswellWorld::CodeThreshold(TEXT("saroToilet:room"))&&!FS47RoswellWorld::CodeThreshold(TEXT("thresholdish"))&&
   !FS47RoswellWorld::CodeThreshold(TEXT("lab:thresholdX"))&&!FS47RoswellWorld::CodeThreshold(TEXT(":threshold"))&&FS47RoswellWorld::CodeThreshold(TEXT("barn:threshold")),
   TEXT("PLAY-1127-D: on SARO's zones the restroom's and the office's thresholds are doorways to the floor rules (the restroom's along x over its wall), no other zone; switch 0, none"));
  // integration review (1 Dec): read in two steps (the indices once, the rects as they stand) it is the same as in one; off, none
  TArray<int32> Idx,IdxOff; TArray<FVector4> At; TArray<uint8> AtX;
  FS47RoswellWorld::ThresholdIndices(Zones,true,Idx); FS47RoswellWorld::ThresholdIndices(Zones,false,IdxOff);
  FS47RoswellWorld::ThresholdRectsAt(Zones,Idx,At,AtX);
  TArray<FS47Rect> Again=Zones; // (the same ids in new storage: a list built again reads as changed)
  const bool bKey=FS47RoswellWorld::ZoneIdsKey(Zones)==FS47RoswellWorld::ZoneIdsKey(Zones)&&FS47RoswellWorld::ZoneIdsKey(Again)!=FS47RoswellWorld::ZoneIdsKey(Zones);
  Check(bKey&&At==On&&AtX==OnX&&IdxOff.IsEmpty()&&Idx.Num()==2,TEXT("PLAY-1127-D: the thresholds' indices read once and their rects read as they stand give the same doorways as one read"));
 }
 {
  // PLAY-31-19 (south door stall): Plan proves routes in 0.20 m steps, whereas Move advances in tiny Speed*Dt strides.
  // A narrow transverse seam, longitudinal seam, or local patch between 0.20 m samples must not trap Move in an endless re-plan loop.
  const auto PointOk=[](const FVector& P)
  {
   if (!Finite(P)) return false;
   if (P.X>.405 && P.X<.430) return false; // narrow transverse floor seam missed by 0.20 m samples (0.40, 0.60)
   if (P.X>.805 && P.X<.995 && FMath::Abs(P.Z)<.025) return false; // longitudinal seam along the centerline
   if (P.X>1.405 && P.X<1.55 && FMath::Abs(P.Z)<.06) return false; // local 14.5 cm patch along centerline
   return true;
  };
  FWorld Seam;
  Seam.CanStand=PointOk;
  Seam.CanMove=[&PointOk](const FVector& A,const FVector& B)
  {
   if (!PointOk(A) || !PointOk(B)) return false;
   const int32 Steps=FMath::Max(1,FMath::CeilToInt(Distance(A,B)/.20));
   for (int32 I=1; I<=Steps; ++I) if (!PointOk(FMath::Lerp(A,B,double(I)/Steps))) return false;
   return true;
  };
  Seam.GroundedStep=[&Seam](const FVector& A,const FVector& B)->TOptional<FVector>
  { return Seam.CanStand(B) && Seam.CanMove(A,B) ? TOptional<FVector>(B) : TOptional<FVector>(); };
  Seam.FindPath=[&Seam](const FVector& A,const FVector& B)
  { return Seam.CanMove(A,B) ? TArray<FVector>{B} : TArray<FVector>(); };
  Seam.Sight=[](const FVector&,const FVector&){ return false; };
  FS47RoswellBrain Body; Body.Start(EMode::Stand,FVector::ZeroVector,0,79);
  Body.bFreeDoorways=true; Body.Errand=FVector(2.,0,0); Body.ErrandSpeed=1.2; Body.bAtGoal=false;
  FInput Nobody; Nobody.bPlayerValid=false;
  double MaxStepMoved=0.;
  for (int32 I=0; I<260 && !Body.bAtGoal; ++I)
  {
   const FVector Prev=Body.Pos;
   Body.Tick(.02,Nobody,Seam);
   MaxStepMoved=FMath::Max(MaxStepMoved,FVector::Dist(Body.Pos,Prev));
  }
  Check(Body.bAtGoal && Distance(Body.Pos,*Body.Errand)<.12 && Body.ErrandPlans==1 && Body.TurnBacks==0 && MaxStepMoved<.12,
   *FString::Printf(TEXT("PLAY-31-19: a body on an errand bridges narrow floor seams and sidesteps local refusals without stalling (at %.2f %.2f, plans %d, turn-backs %d, max step %.3f)"),
    Body.Pos.X,Body.Pos.Z,Body.ErrandPlans,Body.TurnBacks,MaxStepMoved));
 }
 bOk&=FS47FieldChase::SelfTest(Lines);
 return bOk;
}


// Freeform owns these facts; Story/dev groups retain their existing ephemeral life.
S47J::FObj FS47RoswellBrain::Save() const
{
 auto O=S47J::New(); S47J::Set(O,TEXT("v"),1);
 S47J::Set(O,TEXT("mode"),int32(Mode)); S47J::Set(O,TEXT("state"),int32(State));
 S47J::Set(O,TEXT("random"),Random.GetCurrentSeed());
 auto V=[&](const TCHAR* K,const FVector& P){S47J::Set(O,K,TArray<double>{P.X,P.Y,P.Z});};
 V(TEXT("pos"),Pos); V(TEXT("velocity"),Velocity); V(TEXT("lastKnown"),LastKnownPlayer); V(TEXT("look"),LookTarget); V(TEXT("goal"),Goal); V(TEXT("lastEye"),LastPlayerEye);
 S47J::Set(O,TEXT("values"),TArray<double>{Yaw,HeadYaw,Crouch,DistanceTravelled,Age,StateAge,MemoryAge,Noticed,DecisionAt,RepathAt,ContactCool,HeardAge,LastListenAt,DesiredCrouch,DesiredSpeed});
 S47J::Set(O,TEXT("memory"),bHasPlayerMemory); S47J::Set(O,TEXT("contact"),bContact); S47J::Set(O,TEXT("standDone"),bStandDone); S47J::Set(O,TEXT("atGoal"),bAtGoal);
 S47J::Set(O,TEXT("targetCover"),bTargetCover); S47J::Set(O,TEXT("targetRoof"),bTargetRoof); S47J::Set(O,TEXT("targetWindow"),bTargetWindow);
 S47J::Set(O,TEXT("target"),TargetId); S47J::Set(O,TEXT("next"),NextPoint); S47J::Set(O,TEXT("choice"),ChoiceCursor);
 TArray<double> R; for(const auto& P:Path)R.Append({P.X,P.Y,P.Z}); S47J::Set(O,TEXT("route"),R);return O;
}
bool FS47RoswellBrain::Restore(const S47J::FObj& O)
{
 if(!O || S47J::Num(O,TEXT("v"))!=1)return false;
 const auto Values=S47J::Nums(O,TEXT("values")); const auto R=S47J::Nums(O,TEXT("route"));
 const int32 Mo=S47J::Int(O,TEXT("mode"),-1),St=S47J::Int(O,TEXT("state"),-1);
 if(Values.Num()!=15 || R.Num()%3 || R.Num()>3072 || Mo<0 || Mo>2 || St<0 || St>8)return false;
 for(double X:Values)if(!FMath::IsFinite(X))return false;for(double X:R)if(!FMath::IsFinite(X))return false;
 auto V=[&](const TCHAR* K,FVector& P){const auto A=S47J::Nums(O,K);if(A.Num()!=3)return false;for(double X:A)if(!FMath::IsFinite(X)||FMath::Abs(X)>1e6)return false;P=FVector(A[0],A[1],A[2]);return true;};
 if(!V(TEXT("pos"),Pos)||!V(TEXT("velocity"),Velocity)||!V(TEXT("lastKnown"),LastKnownPlayer)||!V(TEXT("look"),LookTarget)||!V(TEXT("goal"),Goal)||!V(TEXT("lastEye"),LastPlayerEye))return false;
 Mode=EMode(Mo); State=EState(St);Random.Initialize(S47J::Int(O,TEXT("random"),47));
 double* Targets[]={&Yaw,&HeadYaw,&Crouch,&DistanceTravelled,&Age,&StateAge,&MemoryAge,&Noticed,&DecisionAt,&RepathAt,&ContactCool,&HeardAge,&LastListenAt,&DesiredCrouch,&DesiredSpeed};
 for(int32 I=0;I<15;++I)*Targets[I]=Values[I];
 bHasPlayerMemory=S47J::Bool(O,TEXT("memory"));bContact=S47J::Bool(O,TEXT("contact"));bStandDone=S47J::Bool(O,TEXT("standDone"));bAtGoal=S47J::Bool(O,TEXT("atGoal"));
 bTargetCover=S47J::Bool(O,TEXT("targetCover"));bTargetRoof=S47J::Bool(O,TEXT("targetRoof"));bTargetWindow=S47J::Bool(O,TEXT("targetWindow"));
 TargetId=S47J::Str(O,TEXT("target"));Path.Reset();for(int32 I=0;I<R.Num();I+=3)Path.Add(FVector(R[I],R[I+1],R[I+2]));NextPoint=FMath::Clamp(S47J::Int(O,TEXT("next")),0,Path.Num());ChoiceCursor=S47J::Int(O,TEXT("choice"));
 bPlanningDeferred=false;bPlayerSeesMe=bSeesPlayer=false;NoiseAge=1e6;bLurePending=bGoLook=false;LookTry=0;SearchLeft=-1;GaveUps=0;StareLooked=0;FrozenFor=CreepAge=-1;bLeaving=false;
 StartleAge=1e6;FearHold=0;StartleAt=Pos;bStartleLamp=false;QuietFor=1e6;FearBeat=0;LastSoundAt=Pos;bLampBefore=bFearGo=false;Unsticks=TurnBacks=0;ResetDoorway();return true;
}
