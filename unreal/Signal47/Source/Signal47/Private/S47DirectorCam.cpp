#include "S47DirectorCam.h"
#include "CoreGlobals.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include <limits>
#include "S47Abduction.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47Away.h"
#include "S47DevEvents.h"
#include "S47DirectorMarks.h"
#include "S47DoorLoop.h"
#include "S47EventPlaces.h"
#include "S47FarmSite.h"
#include "S47Freeform.h"
#include "S47IndoorDread.h"
#include "S47Keys.h"
#include "S47Main.h"
#include "S47Script.h"
#include "S47ScriptPlayer.h"
#include "S47Shot.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "SS47ScriptEditor.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47DirectorCam,Log,All);

// DIRECTOR-MODE-01, slice 2: the director's free camera (S47DirectorCam.h): one step of flying, the hold on the walker's camera, the
// night held meanwhile, and the number keys that place into the script editor's draft.

namespace S47DirectorCamLocal
{
 const TCHAR* const HoldName=TEXT("director");
 const TCHAR* const DevGroup=TEXT("Director mode");
 // One game at a time on this machine, as the editor's draft.
 struct FState
 {
  bool bOn=false;
  const US47Main* Owner=nullptr;
  TWeakObjectPtr<AS47Walker> Walker;
  // whatever held the walker's camera before (US47World's hook, which answers false on foot): put back on leaving
  TFunction<bool(double,const FVector2D&,const FVector2D&,FS47View&)> Before;
  S47DirectorCam::FFly Fly;
  uint64 HookFrame=0;  // the last frame the walker asked the hook (GFrameCounter)
  int32 Gen=0;         // counts up with every new text on the screen and with leaving: the text before goes
  FString Shown,Last;  // the text on the screen now; the last thing placed, or why nothing was
  TOptional<FVector> TestInput; // the contract's keys instead of the real ones: x right, y rise, z back
  FString MarkKind=TEXT("place"); // the kind of the next mark (key 0; S47DirectorMarks::Kinds), kept while the game runs
  // Step 3: the frame the camera places in, the room of its own the player stands in (FS47ScriptPlayer::RoomOf) or empty on the land;
  // taken on entering (the body stays where it is while the camera flies), so the drawing asks nothing each frame.
  FString Room;
 };
 FState& St(){static FState S;return S;}

 FVector Forward(const S47DirectorCam::FFly& F){return FVector(-FMath::Sin(F.Yaw)*FMath::Cos(F.Pitch),FMath::Sin(F.Pitch),-FMath::Cos(F.Yaw)*FMath::Cos(F.Pitch));}
 FString KeyOf(const TCHAR* Action){const FString K=S47Keys::Label(Action);return K.IsEmpty()?FString(TEXT("-")):K;}

 // The walker's camera, each frame while director mode is on: the keys and the look fly it (the player stands where they stood).
 bool Frame(double Dt,const FVector2D& Move,const FVector2D& LookIn,FS47View& Out)
 {
  FState& S=St();
  AS47Walker* W=S.Walker.Get();
  if(!S.bOn||!W)return false;
  S.HookFrame=GFrameCounter;
  FVector2D Mv=Move;
  double Rise=0;
  bool bFast=false;
  if(S.TestInput.IsSet()){Mv=FVector2D(S.TestInput->X,S.TestInput->Z);Rise=S.TestInput->Y;}
  else if(W->IsActive())if(const APlayerController* PC=Cast<APlayerController>(W->GetController()))
  {
   // the walker's own keys as bound in Settings > Controls: Jump up, Keep low down, Run fast
   Rise=(S47Keys::Down(PC,TEXT("jump"))?1.:0.)-(S47Keys::Down(PC,TEXT("crouch"))?1.:0.);
   bFast=S47Keys::Down(PC,TEXT("run"));
  }
  // (the test hook holds the look too: a pose put by SetPose stays exactly where it was put)
  S.Fly=S47DirectorCam::Step(S.Fly,Mv,Rise,S.TestInput.IsSet()?FVector2D::ZeroVector:LookIn,bFast?S47DirectorCam::FastMps:S47DirectorCam::FlyMps,Dt);
  Out.Eye=S.Fly.Eye;Out.Yaw=S.Fly.Yaw;Out.Pitch=S.Fly.Pitch;Out.Roll=0;
  return true;
 }

 // Why director mode may not begin now (empty: it may). A developer's run is asked by the caller.
 FString WhyNot(US47Main* M)
 {
  AS47Walker* W=M->Player.Get();
  FS47ScriptPlayer* P=FS47ScriptPlayer::Of(M);
  const FS47FreeformSession* F=M->Freeform.Get();
  if(M->Mode!=US47Main::EMode::Play||M->bPausedByMenu)return TEXT("not in play");
  if(!M->IsFreeform()||!F||!F->Active()||!P)return TEXT("Freeform only");
  if(!W||!W->IsActive())return TEXT("the player is not in your hands");
  if(M->World&&M->World->bDriving)return TEXT("at the wheel");
  if(M->ModalOpen())return TEXT("a panel is open");
  if(W->bCameraHeld)return TEXT("the camera is held by something else");
  // Nothing dangerous is cut off half way: director mode waits until it is over.
  if((F->Taken&&F->Taken->Busy())||(M->Away&&M->Away->Abduction&&M->Away->Abduction->Busy()))return TEXT("being taken");
  if(F->Attention&&F->Attention->Visiting())return TEXT("a visit at SARO is under way");
  if(F->DoorLoop&&F->DoorLoop->Active())return TEXT("the door loop is under way");
  if(F->FarmSite&&F->FarmSite->VisitWantsGround())return TEXT("a visit is out for the player");
  if(F->IndoorDread&&F->IndoorDread->DoorActive())return TEXT("a door visit is under way");
  if(P->Running())return TEXT("a script is playing: ")+P->RunningId();
  FString Big;
  if(FS47ScriptPlayer::BigEvent(M,Big))return TEXT("a big event holds the night: ")+Big;
  if(M->OneAtATime())return TEXT("something else holds the night");
  if(F->Held())return TEXT("the night is held");
  return FString();
 }

 // Why director mode must end now (empty: it goes on).
 FString WhyOff(US47Main* M)
 {
  const FState& S=St();
  if(!FS47ScriptPlayer::DevAllowed(M))return TEXT("not a developer's run");
  if(M->Mode!=US47Main::EMode::Play)return TEXT("out of play");
  if(!M->IsFreeform()||!M->Freeform||!M->Freeform->Active()||!FS47ScriptPlayer::Of(M))return TEXT("the session stopped");
  const AS47Walker* W=S.Walker.Get();
  if(!W||W!=M->Player.Get())return TEXT("the player went");
  if(M->ModalOpen()||M->bPausedByMenu)return TEXT("a panel opened");
  if((M->Freeform->Taken&&M->Freeform->Taken->Busy())||(M->Away&&M->Away->Abduction&&M->Away->Abduction->Busy()))return TEXT("taken");
  if(M->World&&M->World->bDriving)return TEXT("at the wheel");
  // (the walker asks its camera every frame, also while it is not in the player's hands: silence means another hook took it)
  if(GFrameCounter>S.HookFrame+30)return TEXT("something else took the camera");
  return FString();
 }

 // As the editor's NEW SCRIPT, when the editor has never been opened.
 void EnsureDraft()
 {
  if(S47ScriptEditor::HaveDraft())return;
  FS47Script N;
  N.Id=FString::Printf(TEXT("script_%s"),*FDateTime::Now().ToString(TEXT("%m%d_%H%M%S")));
  N.Name=TEXT("New script");
  N.bEnabled=false;
  N.Trigger.HourFrom=23;N.Trigger.HourTo=4;
  S47ScriptEditor::Draft()=N;S47ScriptEditor::HaveDraft()=true;S47ScriptEditor::Dirty()=true;
  S47ScriptEditor::SelectShot(INDEX_NONE);
  S47ScriptEditor::SelectStep(INDEX_NONE); // DIRECTOR-MODE-01, step 4
 }

 bool IsShotAt(const TArray<FS47ScriptAction>& Acts,int32 I){return Acts.IsValidIndex(I)&&Acts[I].Do==ES47ScriptAct::Shot;}
 int32 ShotCount(const TArray<FS47ScriptAction>& Acts){int32 N=0;for(const FS47ScriptAction& X:Acts)N+=X.Do==ES47ScriptAct::Shot?1:0;return N;}
 // "shot 2 of 3" for the selected one, by its place among the shots.
 FString ShotName(int32 I)
 {
  if(!S47ScriptEditor::HaveDraft())return FString(TEXT("no shot"));
  const TArray<FS47ScriptAction>& Acts=S47ScriptEditor::Draft().Actions;
  return IsShotAt(Acts,I)?FString::Printf(TEXT("shot %d of %d"),S47DirectorCam::ShotNumber(Acts,I),ShotCount(Acts)):FString(TEXT("no shot"));
 }

 bool UpFits(double Up){return Up>=S47Script::ShotLeastUp&&Up<=S47Script::ShotMostUp;}
 FString FrameName(const FString& Room){return Room.IsEmpty()?FString(TEXT("on the land")):TEXT("in ")+Room;}

 // Step 3: a floor of its own under an eye, within a standing eye's height and a little (a room's floor, a cellar's, a porch's): what
 // lets an eye under the land's line through. Under the ground there is nothing below to meet.
 bool FloorUnder(US47Main* M,const FVector& Eye)
 {
  UWorld* World=M&&M->Web?M->Web->GetWorld():nullptr;
  if(!World)return false;
  FHitResult R;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47DirectorFloor),true);
  if(M->Player)Q.AddIgnoredActor(M->Player.Get());
  return World->LineTraceSingleByChannel(R,S47Three::ToUE(Eye),S47Three::ToUE(Eye-FVector(0,2.5,0)),ECC_Visibility,Q);
 }

 // The camera's eye as a shot's eye, in the frame the player stands in (Room; FS47ScriptPlayer::PointOfWorld): on the land up to 300 m
 // over it, and under its line (to ShotLeastUp) only over a floor of its own (indoors); in room 6 its height in the room. Step 3: indoors
 // too, where it was refused before. False with Said: nothing to store.
 bool EyeHere(US47Main* M,FS47ScriptPoint& Eye,FString& Room,FString& Said)
 {
  const FState& S=St();
  if(!FS47ScriptPlayer::PointOfWorld(M,S.Fly.Eye,Eye,Room)){Said=TEXT("the camera is neither over the land of this area nor in a room of its own");return false;}
  if(!UpFits(Eye.Up)){Said=FString::Printf(TEXT("the camera is %.1f m over the ground, not %.0f to %.0f"),Eye.Up,S47Script::ShotLeastUp,S47Script::ShotMostUp);return false;}
  if(Room.IsEmpty()&&Eye.Up<0&&!FloorUnder(M,S.Fly.Eye)){Said=FString::Printf(TEXT("the camera is %.1f m under the ground with no floor under it"),-Eye.Up);return false;}
  Eye.Up=FMath::RoundToDouble(Eye.Up*100)/100;
  return true;
 }

 // What the crosshair is on, exactly (step 3: a desk indoors is not lifted to the land's line), in the camera's frame; with nothing hit
 // within 400 m, as before: where the view meets the ground's height, or a point 20 m ahead. False with Said: nothing fit to look at.
 bool AimHere(US47Main* M,FS47ScriptPoint& At,FString& Said)
 {
  const FState& S=St();
  FVector Hit;
  FString Room;
  if(FS47ScriptPlayer::RayHit(M,S.Fly.Eye,S.Fly.Yaw,S.Fly.Pitch,Hit))
  {
   if(!FS47ScriptPlayer::PointOfWorld(M,Hit,At,Room)){Said=TEXT("what the crosshair is on is neither on the land nor in a room of its own");return false;}
   At.Up=FMath::RoundToDouble(At.Up*100)/100;
   if(!UpFits(At.Up)){Said=FString::Printf(TEXT("what the crosshair is on is %.1f m over the ground, not %.0f to %.0f"),At.Up,S47Script::ShotLeastUp,S47Script::ShotMostUp);return false;}
  }
  else
  {
   Room=S.Room;
   if(!Room.IsEmpty()||!FS47ScriptPlayer::RayRoad(M,S.Fly.Eye,S.Fly.Yaw,S.Fly.Pitch,At))
   {
    Hit=S.Fly.Eye+Forward(S.Fly)*20.;
    if(!FS47ScriptPlayer::PointOfWorld(M,Hit,At,Room)){Said=TEXT("nothing on the land ahead to look at");return false;}
    At.Up=Room.IsEmpty()?FMath::Clamp(FMath::RoundToDouble(At.Up*10)/10,0.,300.):FMath::RoundToDouble(At.Up*100)/100;
   }
   if(!FS47ScriptPlayer::WorldOfPoint(M,At,Room,Hit)){Said=TEXT("nothing ahead to look at here");return false;}
  }
  if(!(FVector::Dist(Hit,S.Fly.Eye)>=S47Shot::LeastReach)){Said=TEXT("the crosshair is on something right at the camera");return false;}
  return true;
 }

 // Step 3: one script, one frame (S47Script::Lint): a new shot in Room only when the draft's other shots are there too. Said: why not.
 bool FrameFits(const FString& Room,FString& Said)
 {
  if(!S47ScriptEditor::HaveDraft())return true;
  const FS47Script& D=S47ScriptEditor::Draft();
  const bool bAny=D.Actions.ContainsByPredicate([](const FS47ScriptAction& X){return X.Do==ES47ScriptAct::Shot;});
  const FString Has=S47Script::ShotRoom(D);
  if(!bAny||Has==Room)return true;
  Said=FString::Printf(TEXT("this script's shots are %s and you are %s: one script, one room (the script editor's NEW SCRIPT for here)"),*FrameName(Has),*FrameName(Room));
  return false;
 }

 // Step 3: a shot set is seen to be taken: the field camera's shutter, its click and its flash (US47Audio::Shutter, US47UI::ShutterFlash).
 void Cue(US47Main* M)
 {
  if(!M)return;
  if(M->Audio)M->Audio->Shutter();
  if(M->UI)M->UI->ShutterFlash();
 }

 // Keys 7 and 8 (DIRECTOR-MODE-01, marks; S47DirectorMarks.h): a mark of the kind 0 picked, where the camera is and what it looks at,
 // appended to the marks file; 8 also asks for a picture of the view beside it. Said: the line for the director's text.
 bool DropMark(US47Main* M,bool bPicture,FString& Said)
 {
  const FState& S=St();
  FS47DirectorMark K;
  K.Kind=S.MarkKind;
  K.Area=M->Web?M->Web->Area():FString();
  K.Eye=S.Fly.Eye;K.Yaw=S.Fly.Yaw;K.Pitch=S.Fly.Pitch;
  if(const AS47Walker* Wk=S.Walker.Get())K.Fov=Wk->Fov*Wk->FovScale;
  FS47ScriptPoint Pt;
  if(FS47ScriptPlayer::RoadOfWorld(M,S.Fly.Eye,Pt)){Pt.Up=FMath::RoundToDouble(Pt.Up*100)/100;K.Cam=Pt;}
  if(FS47ScriptPlayer::RoadOfWorld(M,S.Fly.Eye+Forward(S.Fly)*20.,Pt)){Pt.Up=FMath::RoundToDouble(Pt.Up*100)/100;K.Ahead=Pt;}
  if(FS47ScriptPlayer::RayRoad(M,S.Fly.Eye,S.Fly.Yaw,S.Fly.Pitch,Pt)){K.Look=Pt;K.LookDist=FVector::Dist(FS47ScriptPlayer::WorldOfRoad(M,Pt),S.Fly.Eye);}
  // the scripts' own indoors test (US47World::Indoors, as FS47ScriptPlayer::Now asks it for the player), asked at the camera
  K.Indoors=M->World?(M->World->Indoors(S.Fly.Eye)?TEXT("yes"):TEXT("no")):TEXT("unknown");
  if(const FS47ScriptPlayer* Sp=FS47ScriptPlayer::Of(M))
  {
   const FS47ScriptNow Moment=Sp->Now();
   const int32 Mins=int32(FMath::FloorToDouble(Moment.Hour()*60));
   K.Clock=FString::Printf(TEXT("%02d:%02d"),(Mins/60)%24,Mins%60);
   K.Day=Moment.Day;K.Weather=Moment.Weather;
  }
  const FS47FreeformSession* F=M->Freeform.Get();
  const FS47ScriptPoint& From=K.Cam.bSet?K.Cam:K.Look;
  if(F&&F->EventPlaces&&From.bSet)
  {
   if(const FS47EventPlace* Pl=F->EventPlaces->NearestTo(From.Road(),1e7)){K.Place=Pl->Id;K.PlaceDist=FVector2D::Distance(From.Road(),FVector2D(Pl->X,Pl->Z));}
  }
  K.Draft=S47ScriptEditor::HaveDraft()?S47ScriptEditor::Draft().Id:FString();
  return S47DirectorMarks::Add(K,bPicture,Said);
 }

 // Key 1: a shot at the end of the draft's timeline, from the camera onto what the crosshair is on (or a point 20 m ahead). It is
 // the selected shot from then on.
 bool PlaceShot(US47Main* M,FString& Said)
 {
  FS47ScriptPoint Eye,At;
  FString Why,Room;
  if(!EyeHere(M,Eye,Room,Why)){Said=TEXT("no shot: ")+Why;return false;}
  if(!AimHere(M,At,Why)){Said=TEXT("no shot: ")+Why;return false;}
  if(!FrameFits(Room,Why)){Said=TEXT("no shot: ")+Why;return false;}
  EnsureDraft();
  FS47Script& D=S47ScriptEditor::Draft();
  // (lens 55, 5 s: the free camera's own, as before)
  const FS47ScriptAction A=S47DirectorCam::StandShot(Eye,At,55,Room,D.Actions.Num()?FMath::RoundToDouble(D.Length()*10)/10:0.,5);
  D.Actions.Add(A);
  S47ScriptEditor::SelectShot(D.Actions.Num()-1);
  S47ScriptEditor::SelectStep(D.Actions.Num()-1); // step 4: and the step picked on the editor's timeline
  S47ScriptEditor::Dirty()=true;
  Said=FString::Printf(TEXT("%s at %.1f s from (%.0f, %.0f) %+.1f m%s"),*ShotName(D.Actions.Num()-1),A.At,Eye.X,Eye.Z,Eye.Up,Room.IsEmpty()?TEXT(""):*(TEXT(" in ")+Room));
  Cue(M);
  return true;
 }

 // Key 2: the selected shot's second eye here, so that it moves (no shot selected: the last one, which is selected then).
 bool PlaceEye2(US47Main* M,FString& Said)
 {
  const FState& S=St();
  const int32 I=S47ScriptEditor::HaveDraft()?S47DirectorCam::ShotOrLast(S47ScriptEditor::Draft().Actions,S47ScriptEditor::SelectedShot()):INDEX_NONE;
  if(I==INDEX_NONE){Said=TEXT("no shot to move: place one with 1 first");return false;}
  S47ScriptEditor::SelectShot(I);
  S47ScriptEditor::SelectStep(I); // step 4
  FS47ScriptAction& A=S47ScriptEditor::Draft().Actions[I];
  if(A.Path.IsEmpty()){Said=FString::Printf(TEXT("%s has no first eye"),*ShotName(I));return false;}
  FS47ScriptPoint Eye;
  FString Why,Room;
  if(!EyeHere(M,Eye,Room,Why)){Said=TEXT("no move: ")+Why;return false;}
  // step 3: both eyes in one frame (the land, or the one room)
  if(Room!=A.Room){Said=FString::Printf(TEXT("no move: %s is %s, the camera %s"),*ShotName(I),*FrameName(A.Room),*FrameName(Room));return false;}
  FVector First,Looked;
  if(!FS47ScriptPlayer::WorldOfPoint(M,A.Path[0],A.Room,First)){Said=FString::Printf(TEXT("no move: %s's first eye is not where the player is"),*ShotName(I));return false;}
  const double Apart=FVector::Dist(First,S.Fly.Eye);
  if(!(Apart<=S47Shot::MostTravel)){Said=FString::Printf(TEXT("no move: %.0f m from the first eye, more than %.0f"),Apart,S47Shot::MostTravel);return false;}
  if(A.Point.bSet&&FS47ScriptPlayer::WorldOfPoint(M,A.Point,A.Room,Looked)&&!(FVector::Dist(Looked,S.Fly.Eye)>=S47Shot::LeastReach)){Said=TEXT("no move: on the point the shot looks at");return false;}
  if(A.Path.Num()<2)A.Path.Add(Eye);else A.Path[1]=Eye;
  S47ScriptEditor::Dirty()=true;
  Said=FString::Printf(TEXT("%s moves %.0f m to (%.0f, %.0f) %+.1f m"),*ShotName(I),Apart,Eye.X,Eye.Z,Eye.Up);
  return true;
 }

 // Key 5: the selected shot shot again from here: its eye at the camera, looking at what the crosshair is on (its second eye, its
 // lens and its timing as they were).
 bool ReshootHere(US47Main* M,FString& Said)
 {
  const FState& S=St();
  const int32 I=S47ScriptEditor::SelectedShot();
  if(I==INDEX_NONE){Said=TEXT("no shot selected: [ or ] picks one, 1 places one");return false;}
  FS47ScriptPoint Eye,At;
  FString Why,Room;
  if(!EyeHere(M,Eye,Room,Why)){Said=TEXT("not moved: ")+Why;return false;}
  if(!AimHere(M,At,Why)){Said=TEXT("not moved: ")+Why;return false;}
  FS47ScriptAction& A=S47ScriptEditor::Draft().Actions[I];
  if(Room!=A.Room)
  {
   // step 3: one script, one frame: into another only when no other shot of the draft stays behind
   const TArray<FS47ScriptAction>& All=S47ScriptEditor::Draft().Actions;
   for(int32 K=0;K<All.Num();++K)if(K!=I&&All[K].Do==ES47ScriptAct::Shot&&All[K].Room!=Room)
   {
    Said=FString::Printf(TEXT("not moved: another shot of this script is %s and you are %s (one script, one room)"),*FrameName(All[K].Room),*FrameName(Room));
    return false;
   }
  }
  if(A.Path.Num()>1&&A.Path[1].bSet)
  {
   // step 3: a second eye keeps the shot in its frame; without one the shot goes wherever it is shot again
   if(Room!=A.Room){Said=FString::Printf(TEXT("not moved: its second eye is %s, the camera %s (6 deletes it)"),*FrameName(A.Room),*FrameName(Room));return false;}
   FVector Second,Looked;
   if(!FS47ScriptPlayer::WorldOfPoint(M,A.Path[1],A.Room,Second)||!FS47ScriptPlayer::WorldOfPoint(M,At,Room,Looked)){Said=TEXT("not moved: its second eye is not where the player is");return false;}
   const double Apart=FVector::Dist(Second,S.Fly.Eye);
   if(!(Apart<=S47Shot::MostTravel)){Said=FString::Printf(TEXT("not moved: %.0f m from its second eye, more than %.0f"),Apart,S47Shot::MostTravel);return false;}
   if(!(FVector::Dist(Second,Looked)>=S47Shot::LeastReach)){Said=TEXT("not moved: its second eye would be on the point it looks at");return false;}
  }
  if(A.Path.IsEmpty())A.Path.Add(Eye);else A.Path[0]=Eye;
  A.Point=At;
  A.Room=Room;
  S47ScriptEditor::Dirty()=true;
  Said=FString::Printf(TEXT("%s now from (%.0f, %.0f) %+.1f m%s onto the crosshair"),*ShotName(I),Eye.X,Eye.Z,Eye.Up,Room.IsEmpty()?TEXT(""):*(TEXT(" in ")+Room));
  Cue(M);
  return true;
 }

 // Key 6: the selected shot deleted; the next shot is selected (or the one before).
 bool DeleteShot(FString& Said)
 {
  const int32 I=S47ScriptEditor::SelectedShot();
  if(I==INDEX_NONE){Said=TEXT("no shot selected to delete");return false;}
  const FString Was=ShotName(I);
  TArray<FS47ScriptAction>& Acts=S47ScriptEditor::Draft().Actions;
  const int32 WasStep=S47ScriptEditor::SelectedStep();
  Acts.RemoveAt(I);
  S47ScriptEditor::SelectShot(S47DirectorCam::AfterRemove(Acts,I,I));
  S47ScriptEditor::SelectStep(S47DirectorCam::StepAfterRemove(WasStep,I)); // step 4
  S47ScriptEditor::Dirty()=true;
  Said=Was+TEXT(" deleted; selected now: ")+ShotName(S47ScriptEditor::SelectedShot());
  return true;
 }

 // [ and ]: the shot before or after the selected one, round the end.
 bool PickShot(int32 Dir,FString& Said)
 {
  if(!S47ScriptEditor::HaveDraft()){Said=TEXT("no shots yet: 1 places one");return false;}
  const int32 I=S47DirectorCam::CycleShot(S47ScriptEditor::Draft().Actions,S47ScriptEditor::SelectedShot(),Dir);
  if(I==INDEX_NONE){Said=TEXT("no shots yet: 1 places one");return false;}
  S47ScriptEditor::SelectShot(I);
  S47ScriptEditor::SelectStep(I); // step 4
  const FS47ScriptAction& A=S47ScriptEditor::Draft().Actions[I];
  Said=FString::Printf(TEXT("selected %s, at %.1f s for %.1f s%s"),*ShotName(I),A.At,A.Secs,A.Path.Num()>1?TEXT(", moves"):TEXT(""));
  return true;
 }

 // Key 3: the trigger's point on the ground under the crosshair (its radius as it was).
 bool PlaceTrigger(US47Main* M,FString& Said)
 {
  const FState& S=St();
  FS47ScriptPoint P;
  if(!FS47ScriptPlayer::RayRoad(M,S.Fly.Eye,S.Fly.Yaw,S.Fly.Pitch,P)){Said=TEXT("no trigger point: nothing on the land under the crosshair within 400 m");return false;}
  P.Up=0;
  EnsureDraft();
  FS47ScriptTrigger& T=S47ScriptEditor::Draft().Trigger;
  T.Place.Reset();
  T.Point=P;
  S47ScriptEditor::Dirty()=true;
  Said=FString::Printf(TEXT("the trigger's point (%.0f, %.0f), within %.0f m"),P.X,P.Z,T.Radius);
  return true;
 }

 // Key 4: out of director mode (the player has not moved), and the draft played from the top.
 void PreviewDraft(US47Main* M)
 {
  S47DirectorCam::Leave(M);
  FS47ScriptPlayer* P=FS47ScriptPlayer::Of(M);
  FString Why;
  const bool bOk=P&&S47ScriptEditor::HaveDraft()&&P->Preview(S47ScriptEditor::Draft(),Why);
  if(!bOk&&Why.IsEmpty())Why=P?TEXT("nothing to play yet"):TEXT("no script player here");
  UE_LOG(LogS47DirectorCam,Display,TEXT("S47: director mode preview: %s%s%s"),bOk?TEXT("played"):TEXT("not played"),Why.IsEmpty()?TEXT(""):TEXT(", "),*Why);
  if(M->UI)M->UI->Toast(bOk?TEXT("Preview: ")+S47ScriptEditor::Draft().Name+(Why.IsEmpty()?FString():TEXT(" (")+Why+TEXT(")")):TEXT("Director mode off; not played: ")+Why,4);
 }

 // The marks of the file, drawn while flying (S47DirectorMarks::Draw).
 void DrawMarks(US47Main* M,UWorld* World,const AS47Walker* Wk){if(M&&World&&Wk)S47DirectorMarks::Draw(M,World,Wk->GetActorLocation());}

 FString Text()
 {
  const FState& S=St();
  const FString Name=S47ScriptEditor::HaveDraft()?S47ScriptEditor::Draft().Name:FString(TEXT("a new script"));
  const FString Walk=KeyOf(TEXT("forward"))+KeyOf(TEXT("left"))+KeyOf(TEXT("back"))+KeyOf(TEXT("right"));
  const int32 Sel=S47ScriptEditor::SelectedShot();
  const FString Picked=Sel==INDEX_NONE?FString(TEXT("no shot selected")):ShotName(Sel)+TEXT(" selected");
  // (DIRECTOR-MODE-01, step 5: the preview's own keys once it plays, FS47ScriptPlayer's)
  return FString::Printf(TEXT("DIRECTOR MODE: %s%s%s, %s. 1 a new shot from here, [ ] pick a shot, 2 it moves to here, 5 its eye here looking at the crosshair, 6 delete it, 3 the trigger's point, 4 preview%s, %s back. Marks (%d): 0 kind (%s), 7 mark here, 8 mark and picture, 9 take back the last. %s fly, %s up, %s down, %s fast.%s%s"),
   *Name,S.Room.IsEmpty()?TEXT(""):TEXT(", shots in "),*S.Room,*Picked,FS47ScriptPlayer::TransportOn()?TEXT(" (as it plays: 4 pauses, [ back 5 s, Backspace to its start)"):TEXT(""),*KeyOf(TEXT("director")),S47DirectorMarks::Known().Num(),*S.MarkKind,*Walk,*KeyOf(TEXT("jump")),*KeyOf(TEXT("crouch")),*KeyOf(TEXT("run")),S.Last.IsEmpty()?TEXT(""):TEXT(" Last: "),*S.Last);
 }

 // One steady block of text: a caption held on a clock that stands still while it is director mode's text now, and runs out at once
 // when it is not (a new text, or leaving). Put up again only when the words change: no blinking.
 void Show(US47Main* M)
 {
  FState& S=St();
  const FString Words=Text();
  if(Words==S.Shown||!M->UI)return;
  S.Shown=Words;
  const int32 Gen=++S.Gen;
  M->UI->Toast(Words,3600.f,[Gen]{const FState& X=St();return X.bOn&&X.Gen==Gen?0.:1e9;});
 }

 // DIRECTOR-MODE-01, the next slice: the trigger's volume, the shots' eyes and what they look at, drawn in the world while flying.
 // Steady lines, drawn again each frame (no blinking): the draft's trigger volume in amber (ground outline, and its top and corner
 // posts when it has a height), each shot's eye in cyan with a line to what it looks at, and its second eye in white.
 // DIRECTOR-MODE-01 stills: off while the shot pictures are taken (S47DirectorCam::SetOverlay); on otherwise.
 bool& OverlayOn(){static bool bOn=true;return bOn;}
 void Draw(US47Main* M)
 {
  if(!OverlayOn())return;
  const AS47Walker* Wk=St().Walker.Get();
  UWorld* World=Wk?Wk->GetWorld():nullptr;
  DrawMarks(M,World,Wk);
  if(!M||!World||!S47ScriptEditor::HaveDraft())return;
  const FS47Script& D=S47ScriptEditor::Draft();
  const auto At=[M](const FS47ScriptPoint& P){return S47Three::ToUE(FS47ScriptPlayer::WorldOfRoad(M,P));};
  // Step 3: the frame the camera is in (taken on entering): the land, or a room of its own, whose points are its own scene metres. The
  // trigger is the land's, and so is any shot not in this frame: those are left out (they are not here to be drawn).
  const FString& Here=St().Room;
  const auto Scene=[M,&Here](const FS47ScriptPoint& P){return Here.IsEmpty()?FS47ScriptPlayer::WorldOfRoad(M,P):FVector(P.X,P.Up,P.Z);};
  const FS47ScriptTrigger& T=D.Trigger;
  if(T.Point.bSet&&Here.IsEmpty())
  {
   static FS47ScriptPoint Logged;
   if(Logged.X!=T.Point.X||Logged.Z!=T.Point.Z){Logged=T.Point;const FVector C=At(T.Point);UE_LOG(LogS47DirectorCam,Display,TEXT("S47: director mode draws the trigger at %.0f %.0f %.0f (UE cm), %d outline points"),C.X,C.Y,C.Z,S47Script::Outline(T,32).Num());}
   const FColor Amber(255,176,32);
   const float Far=float(FMath::Max(1.,FVector::Dist(At(T.Point),Wk->GetActorLocation())/2500.)); // (line widths are world centimetres: wider from far off, so the zone is seen from high up)
   const TArray<FS47ScriptPoint> Ring=S47Script::Outline(T,32);
   const double Tall=T.Height>0?T.Height:2.; // (any height: a low fence, so the outline is seen over rough ground)
   const int32 Posts=T.Shape==ES47ScriptShape::Box?1:8;
   for(int32 I=0;I+1<Ring.Num();++I)
   {
    FS47ScriptPoint A=Ring[I],B=Ring[I+1];
    DrawDebugLine(World,At(A),At(B),Amber,false,-1.f,0,6.f*Far);
    FS47ScriptPoint A2=A,B2=B;A2.Up+=Tall;B2.Up+=Tall;
    DrawDebugLine(World,At(A2),At(B2),Amber,false,-1.f,0,(T.Height>0?6.f:2.f)*Far);
    if(I%Posts==0)DrawDebugLine(World,At(A),At(A2),Amber,false,-1.f,0,2.f*Far);
   }
   DrawDebugPoint(World,At(T.Point),14.f,Amber,false,-1.f);
  }
  // Slice 4: each shot numbered at its eye (its place among the shots), the selected one yellow and thicker, and a moving shot's
  // path as the camera will fly it (S47Shot::PoseAt, eased), not a straight line. Whatever is within 1.5 m of the camera is left
  // out: the camera stands in it, and its lines would cross the whole view.
  const FVector Cam=Wk->GetActorLocation();
  const auto Far=[&Cam](const FVector& P){return FVector::Dist(P,Cam)>=150.;};
  const int32 Sel=S47ScriptEditor::SelectedShot();
  int32 Number=0;
  for(int32 I=0;I<D.Actions.Num();++I)
  {
   const FS47ScriptAction& A=D.Actions[I];
   if(A.Do!=ES47ScriptAct::Shot)continue;
   ++Number;
   if(A.Path.IsEmpty()||!A.Path[0].bSet||A.Room!=Here)continue;
   const bool bSel=I==Sel;
   const FColor Tint=bSel?FColor::Yellow:FColor::Cyan,Tint2=bSel?FColor::Yellow:FColor::White;
   const float Thick=bSel?6.f:3.f;
   const FVector Eye=S47Three::ToUE(Scene(A.Path[0]));
   const bool bEyeFar=Far(Eye);
   if(bEyeFar)
   {
    DrawDebugSphere(World,Eye,bSel?45.f:35.f,10,Tint,false,-1.f,0,Thick);
    DrawDebugString(World,Eye+FVector(0,0,70),FString::Printf(TEXT("%s%d"),bSel?TEXT("> "):TEXT(""),Number),nullptr,Tint,0.f,true,bSel?1.6f:1.2f);
    if(A.Point.bSet)DrawDebugLine(World,Eye,S47Three::ToUE(Scene(A.Point)),Tint,false,-1.f,0,Thick);
   }
   if(A.Point.bSet)DrawDebugPoint(World,S47Three::ToUE(Scene(A.Point)),bSel?20.f:14.f,Tint,false,-1.f);
   if(A.Path.Num()<2||!A.Path[1].bSet)continue;
   const FVector Eye2=S47Three::ToUE(Scene(A.Path[1]));
   if(Far(Eye2))
   {
    DrawDebugSphere(World,Eye2,bSel?45.f:35.f,10,Tint2,false,-1.f,0,Thick);
    DrawDebugString(World,Eye2+FVector(0,0,70),FString::Printf(TEXT("%d end"),Number),nullptr,Tint2,0.f,true,bSel?1.4f:1.f);
   }
   FS47ShotSpec Spec;
   Spec.EyeA=Scene(A.Path[0]);Spec.EyeB=Scene(A.Path[1]);
   Spec.Target=A.Point.bSet?Scene(A.Point):Spec.EyeB;
   Spec.FovA=A.Fov;Spec.FovB=A.Fov2>0?A.Fov2:A.Fov;
   Spec.Secs=A.Secs>0?A.Secs:1.;Spec.In=A.In;Spec.Out=A.Out;Spec.bMove=true;
   constexpr int32 Samples=12;
   FVector Prev=S47Three::ToUE(S47Shot::PoseAt(Spec,0).Eye);
   for(int32 K=1;K<=Samples;++K)
   {
    const FVector Next=S47Three::ToUE(S47Shot::PoseAt(Spec,Spec.Secs*K/Samples).Eye);
    if(Far(Prev)&&Far(Next))
    {
     DrawDebugLine(World,Prev,Next,Tint2,false,-1.f,0,bSel?4.f:2.f);
     if(K<Samples)DrawDebugPoint(World,Next,bSel?10.f:7.f,Tint2,false,-1.f);
    }
    Prev=Next;
   }
  }
 }

 void Enter(US47Main* M)
 {
  FState& S=St();
  AS47Walker* W=M->Player.Get();
  S.bOn=true;S.Owner=M;S.Walker=W;S.HookFrame=GFrameCounter;S.Shown.Reset();S.Last.Reset();S.TestInput.Reset();
  S.Room=FS47ScriptPlayer::RoomOf(M); // step 3: the frame it places in (the body stays in its area while the camera flies)
  // from the player's eye and view (the actor is the eye on foot)
  S.Fly.Eye=S47Three::ToThree(W->GetActorLocation());
  S.Fly.Yaw=W->Yaw;
  S.Fly.Pitch=FMath::Clamp(W->Pitch,-S47DirectorCam::PitchLimit,S47DirectorCam::PitchLimit);
  // The walker's camera, held as the director shot holds it; whatever held it before has it back after.
  S.Before=W->CameraOverride;
  TFunction<bool(double,const FVector2D&,const FVector2D&,FS47View&)> Prev=S.Before;
  W->CameraOverride=[Prev](double Dt,const FVector2D& Move,const FVector2D& LookIn,FS47View& Out)
  {
   if(Frame(Dt,Move,LookIn,Out))return true;
   return Prev?Prev(Dt,Move,LookIn,Out):false;
  };
  FS47ScriptPlayer::Hold(HoldName,true);
  EnsureDraft();
  UE_LOG(LogS47DirectorCam,Display,TEXT("S47: director mode on at %.1f %.1f %.1f, the player at %.1f %.1f, draft %s"),S.Fly.Eye.X,S.Fly.Eye.Y,S.Fly.Eye.Z,W->Pos.X,W->Pos.Z,*S47ScriptEditor::Draft().Id);
  Show(M);
 }
}

namespace S47DirectorCam
{
FFly Step(const FFly& In,const FVector2D& Move,double Rise,const FVector2D& LookIn,double Mps,double Dt)
{
 FFly O=In;
 // the look as the walker's own (AS47Walker::Look), the pitch held short of straight up and down
 O.Yaw=In.Yaw-LookIn.X;
 O.Pitch=FMath::Clamp(In.Pitch-LookIn.Y,-PitchLimit,PitchLimit);
 const FVector2D Mv=Move.SizeSquared()>1?Move.GetSafeNormal():Move;
 const double Up=FMath::Clamp(Rise,-1.,1.);
 const double Sy=FMath::Sin(O.Yaw),Cy=FMath::Cos(O.Yaw),Sp=FMath::Sin(O.Pitch),Cp=FMath::Cos(O.Pitch);
 // forward along the view, pitch and all; right level, as the walker steps (x right, z back)
 const FVector Fwd(-Sy*Cp,Sp,-Cy*Cp),Right(Cy,0,-Sy);
 O.Eye=In.Eye+(Right*Mv.X-Fwd*Mv.Y+FVector(0,Up,0))*Mps*FMath::Max(0.,Dt);
 return O;
}

int32 ShotOrNone(const TArray<FS47ScriptAction>& Acts,int32 Sel){return S47DirectorCamLocal::IsShotAt(Acts,Sel)?Sel:INDEX_NONE;}

int32 ShotOrLast(const TArray<FS47ScriptAction>& Acts,int32 Sel)
{
 if(S47DirectorCamLocal::IsShotAt(Acts,Sel))return Sel;
 for(int32 K=Acts.Num()-1;K>=0;--K)if(Acts[K].Do==ES47ScriptAct::Shot)return K;
 return INDEX_NONE;
}

int32 CycleShot(const TArray<FS47ScriptAction>& Acts,int32 Sel,int32 Dir)
{
 TArray<int32> Shots;
 for(int32 K=0;K<Acts.Num();++K)if(Acts[K].Do==ES47ScriptAct::Shot)Shots.Add(K);
 if(Shots.IsEmpty())return INDEX_NONE;
 const int32 Here=Shots.IndexOfByKey(Sel);
 if(Here==INDEX_NONE)return Dir<0?Shots.Last():Shots[0];
 const int32 N=Shots.Num(),By=Dir<0?-1:Dir>0?1:0;
 return Shots[((Here+By)%N+N)%N];
}

int32 AfterRemove(const TArray<FS47ScriptAction>& After,int32 Sel,int32 Removed)
{
 if(Sel<0)return INDEX_NONE;
 if(Removed<0||Removed>Sel)return ShotOrNone(After,Sel);
 if(Removed<Sel)return ShotOrNone(After,Sel-1);
 // the selected one itself: the next shot, else the one before
 for(int32 K=Removed;K<After.Num();++K)if(After[K].Do==ES47ScriptAct::Shot)return K;
 for(int32 K=FMath::Min(Removed,After.Num())-1;K>=0;--K)if(After[K].Do==ES47ScriptAct::Shot)return K;
 return INDEX_NONE;
}

int32 AfterSwap(int32 Sel,int32 A,int32 B){return Sel==A?B:Sel==B?A:Sel;}

int32 StepAfterRemove(int32 Sel,int32 Removed)
{
 if(Sel==INDEX_NONE||Sel==Removed)return INDEX_NONE;
 return Sel>Removed?Sel-1:Sel;
}

int32 ShotNumber(const TArray<FS47ScriptAction>& Acts,int32 I)
{
 if(!S47DirectorCamLocal::IsShotAt(Acts,I))return 0;
 int32 N=0;
 for(int32 K=0;K<=I;++K)N+=Acts[K].Do==ES47ScriptAct::Shot?1:0;
 return N;
}

FS47Script FromTime(const FS47Script& S,double From)
{
 FS47Script O=S;
 if(!(From>0))return O;
 O.Actions.Reset();
 for(const FS47ScriptAction& X:S.Actions)if(X.At>=From-1e-6)
 {
  FS47ScriptAction Y=X;
  Y.At=FMath::Max(0.,FMath::RoundToDouble((X.At-From)*1000)/1000);
  O.Actions.Add(Y);
 }
 return O;
}

// ---- step 3: a shot set where one stands and looks ----

FS47ScriptAction StandShot(const FS47ScriptPoint& Eye,const FS47ScriptPoint& Look,double Fov,const FString& Room,double At,double Secs)
{
 FS47ScriptAction A;
 A.Do=ES47ScriptAct::Shot;
 A.At=FMath::Max(0.,At);
 A.Path.Add(Eye);
 A.Point=Look;
 A.Fov=FMath::IsFinite(Fov)?FMath::Clamp(FMath::RoundToDouble(Fov),S47Shot::FovMin,S47Shot::FovMax):55.;
 A.Secs=Secs;
 A.Room=Room;
 return A;
}

bool StandShotNow(US47Main* M,double At,double Secs,FS47ScriptAction& Out,FString& Why,FString* Looks)
{
 Why.Reset();
 if(!M||!FS47ScriptPlayer::DevAllowed(M)){Why=TEXT("not a developer's run");return false;}
 const FS47ScriptPlayer* P=FS47ScriptPlayer::Of(M);
 if(!M->IsFreeform()||!P){Why=TEXT("Freeform only");return false;}
 FS47ScriptPlayer::FStand Here;
 if(!P->Stand(Here,Why))return false;
 if(!S47DirectorCamLocal::UpFits(Here.Eye.Up)){Why=FString::Printf(TEXT("your eye is %.1f m over the land's ground, not %.0f to %.0f"),Here.Eye.Up,S47Script::ShotLeastUp,S47Script::ShotMostUp);return false;}
 if(!S47DirectorCamLocal::UpFits(Here.Look.Up)){Why=FString::Printf(TEXT("what you look at is %.1f m over the land's ground, not %.0f to %.0f"),Here.Look.Up,S47Script::ShotLeastUp,S47Script::ShotMostUp);return false;}
 if(!(Here.LookDist>=S47Shot::LeastReach)){Why=TEXT("the crosshair is on something right at your eye: step back from it");return false;}
 Out=StandShot(Here.Eye,Here.Look,Here.Fov,Here.Room,At,Secs);
 // (review of step 3: with nothing hit, where the view meets the ground, or 20 m along it, never under the land's line)
 if(Looks)*Looks=Here.bHit?FString::Printf(TEXT("what the crosshair is on, %.1f m off"),Here.LookDist)
  :Here.bGround?FString::Printf(TEXT("where your view meets the ground, %.1f m off (nothing under the crosshair within 400 m)"),Here.LookDist)
  :FString::Printf(TEXT("a point %.0f m along your view, on the ground or over it (nothing under the crosshair within 400 m)"),Here.LookDist);
 return true;
}

bool ShotHere(US47Main* M,FString& Said)
{
 using namespace S47DirectorCamLocal;
 Said.Reset();
 FString Why,Looks;
 FS47ScriptAction A;
 bool bOk=false;
 if(!M)Why=TEXT("no game");
 else if(On(M))Why=TEXT("the director's camera is flying: 1 places a shot from it");
 else
 {
  const bool bAny=S47ScriptEditor::HaveDraft()&&S47ScriptEditor::Draft().Actions.Num()>0;
  const double At=bAny?FMath::RoundToDouble(S47ScriptEditor::Draft().Length()*10)/10:0.;
  bOk=StandShotNow(M,At,5,A,Why,&Looks)&&FrameFits(A.Room,Why);
 }
 if(!bOk)
 {
  Said=TEXT("no shot: ")+Why;
  UE_LOG(LogS47DirectorCam,Display,TEXT("S47: director shot where you stand: %s"),*Said);
  if(M&&M->UI)M->UI->Toast(TEXT("Director: ")+Said+TEXT("."),4);
  return false;
 }
 EnsureDraft();
 FS47Script& D=S47ScriptEditor::Draft();
 D.Actions.Add(A);
 const int32 I=D.Actions.Num()-1;
 S47ScriptEditor::SelectShot(I);
 S47ScriptEditor::SelectStep(I); // DIRECTOR-MODE-01, step 4
 S47ScriptEditor::Dirty()=true;
 const FS47ScriptPoint& Eye=A.Path[0];
 Said=FString::Printf(TEXT("%s at %.1f s, from where you stand (%.0f, %.0f) %+.2f m%s through your lens (%.0f degrees) onto %s"),
  *ShotName(I),A.At,Eye.X,Eye.Z,Eye.Up,A.Room.IsEmpty()?TEXT(""):*(TEXT(" in ")+A.Room),A.Fov,*Looks);
 UE_LOG(LogS47DirectorCam,Display,TEXT("S47: director shot where you stand: %s (draft %s)"),*Said,*D.Id);
 // seen to be taken: the field camera's click and flash, and what was kept
 Cue(M);
 if(M->UI)M->UI->Toast(FString::Printf(TEXT("SHOT TAKEN: %s. %s flies to it; F10 > Director scripts > Script editor plays and edits it."),*Said,*KeyOf(TEXT("director"))),6);
 return true;
}

bool SelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool bOk,const FString& What){bAll&=bOk;Lines.Add(FString::Printf(TEXT("%s DIRECTOR-2: %s"),bOk?TEXT("PASS"):TEXT("FAIL"),*What));};
 FFly F;F.Eye=FVector(10,3,-20);F.Yaw=.7;F.Pitch=.3;
 const FVector Fwd(-FMath::Sin(F.Yaw)*FMath::Cos(F.Pitch),FMath::Sin(F.Pitch),-FMath::Cos(F.Yaw)*FMath::Cos(F.Pitch));
 const FVector2D No=FVector2D::ZeroVector;
 {
  const FFly A=Step(F,No,0,No,FlyMps,1);
  Check(A.Eye==F.Eye&&A.Yaw==F.Yaw&&A.Pitch==F.Pitch,TEXT("no keys and no look: the camera stays put"));
 }
 {
  const FVector Ahead=Step(F,FVector2D(0,-1),0,No,6,.5).Eye-F.Eye,Behind=Step(F,FVector2D(0,1),0,No,6,.5).Eye-F.Eye;
  Check(FVector::Dist(Ahead,Fwd*3)<1e-9,FString::Printf(TEXT("forward flies along the view, its pitch too (%.3f m of 3)"),Ahead.Size()));
  Check(FVector::Dist(Behind,-Fwd*3)<1e-9,TEXT("back flies the other way"));
 }
 {
  const FVector Side=Step(F,FVector2D(1,0),0,No,6,.5).Eye-F.Eye;
  Check(FMath::Abs(FVector::DotProduct(Side,Fwd))<1e-9&&FMath::Abs(Side.Y)<1e-12&&FMath::IsNearlyEqual(Side.Size(),3.,1e-9),TEXT("strafe is sideways and level, square to the view"));
  Check(FVector::Dist(Step(FFly(),FVector2D(1,0),0,No,1,1).Eye,FVector(1,0,0))<1e-12,TEXT("facing north (-z), right is east (+x), as the walker steps"));
 }
 {
  const FVector Rise=Step(F,No,1,No,6,.5).Eye-F.Eye,Sink=Step(F,No,-1,No,6,.5).Eye-F.Eye,Much=Step(F,No,5,No,6,.5).Eye-F.Eye;
  Check(FVector::Dist(Rise,FVector(0,3,0))<1e-12&&FVector::Dist(Sink,FVector(0,-3,0))<1e-12,TEXT("rise is straight up and down, whatever the view"));
  Check(FVector::Dist(Much,FVector(0,3,0))<1e-12,TEXT("rise is held to -1 to 1"));
 }
 {
  const FFly Up=Step(F,No,0,FVector2D(0,-10),6,.1),Down=Step(F,No,0,FVector2D(0,10),6,.1),Turn=Step(F,No,0,FVector2D(.2,.1),6,.1);
  Check(Up.Pitch==PitchLimit&&Down.Pitch==-PitchLimit,TEXT("looking far up or down stops at the pitch limit"));
  Check(FMath::IsNearlyEqual(Turn.Yaw,F.Yaw-.2,1e-12)&&FMath::IsNearlyEqual(Turn.Pitch,F.Pitch-.1,1e-12)&&Turn.Eye==F.Eye,TEXT("the look turns as the walker's (less the look), and moves nothing"));
 }
 {
  const double Quarter=(Step(F,FVector2D(0,-1),0,No,FlyMps,.25).Eye-F.Eye).Size(),Half=(Step(F,FVector2D(0,-1),0,No,FlyMps,.5).Eye-F.Eye).Size(),Fast=(Step(F,FVector2D(0,-1),0,No,FastMps,.5).Eye-F.Eye).Size();
  Check(FMath::IsNearlyEqual(Half,2*Quarter,1e-9)&&FMath::IsNearlyEqual(Fast,5*Half,1e-9)&&FMath::IsNearlyEqual(Half,3.,1e-9),TEXT("the distance scales with the step's time and the speed (6 and 30 m/s)"));
  Check(FMath::IsNearlyEqual((Step(F,FVector2D(1,-1),0,No,FlyMps,.5).Eye-F.Eye).Size(),3.,1e-9),TEXT("forward and sideways at once is no faster"));
  Check(Step(F,FVector2D(0,-1),1,No,FlyMps,-1).Eye==F.Eye,TEXT("a step back in time moves nothing"));
 }
 // DIRECTOR-MODE-01, slice 4: the selected shot, shared by the editor and the camera.
 const auto Check4=[&](bool bOk,const FString& What){bAll&=bOk;Lines.Add(FString::Printf(TEXT("%s DIRECTOR-4: %s"),bOk?TEXT("PASS"):TEXT("FAIL"),*What));};
 const auto Act=[](ES47ScriptAct Do,double When){FS47ScriptAction X;X.Do=Do;X.At=When;return X;};
 // shots at indices 0, 2 and 4 (0, 5 and 9 s); a toast at 1, a wait at 3
 const TArray<FS47ScriptAction> Acts={Act(ES47ScriptAct::Shot,0),Act(ES47ScriptAct::Toast,1),Act(ES47ScriptAct::Shot,5),Act(ES47ScriptAct::Wait,7),Act(ES47ScriptAct::Shot,9)};
 {
  Check4(CycleShot(Acts,0,1)==2&&CycleShot(Acts,2,1)==4&&CycleShot(Acts,4,1)==0,TEXT("] goes shot by shot over the other actions and wraps at the end"));
  Check4(CycleShot(Acts,0,-1)==4&&CycleShot(Acts,4,-1)==2,TEXT("[ goes back and wraps at the start"));
  Check4(CycleShot(Acts,INDEX_NONE,1)==0&&CycleShot(Acts,INDEX_NONE,-1)==4&&CycleShot(Acts,1,1)==0&&CycleShot(Acts,99,-1)==4,TEXT("from no shot: ] the first, [ the last"));
  const TArray<FS47ScriptAction> NoShots={Act(ES47ScriptAct::Toast,0)};
  Check4(CycleShot(NoShots,0,1)==INDEX_NONE&&CycleShot(TArray<FS47ScriptAction>(),INDEX_NONE,1)==INDEX_NONE,TEXT("without shots nothing is selected"));
 }
 {
  Check4(ShotOrNone(Acts,2)==2&&ShotOrNone(Acts,1)==INDEX_NONE&&ShotOrNone(Acts,5)==INDEX_NONE&&ShotOrNone(Acts,-3)==INDEX_NONE&&ShotOrNone(Acts,INDEX_NONE)==INDEX_NONE,TEXT("an index past the end, below 0 or on another action is no shot"));
  Check4(ShotOrLast(Acts,2)==2&&ShotOrLast(Acts,1)==4&&ShotOrLast(Acts,INDEX_NONE)==4&&ShotOrLast(TArray<FS47ScriptAction>(),0)==INDEX_NONE,TEXT("2 without a selection works on the last shot"));
  Check4(ShotNumber(Acts,0)==1&&ShotNumber(Acts,2)==2&&ShotNumber(Acts,4)==3&&ShotNumber(Acts,1)==0&&ShotNumber(Acts,7)==0,TEXT("shots are numbered among the shots"));
 }
 {
  const auto Without=[&Acts](int32 Gone){TArray<FS47ScriptAction> R=Acts;R.RemoveAt(Gone);return R;};
  Check4(AfterRemove(Without(1),4,1)==3&&AfterRemove(Without(1),2,1)==1,TEXT("deleting an earlier action shifts the selection with its shot"));
  Check4(AfterRemove(Without(3),0,3)==0&&AfterRemove(Without(3),2,3)==2,TEXT("deleting a later action leaves the selection"));
  Check4(AfterRemove(Without(2),2,2)==3,TEXT("deleting the selected shot selects the next shot"));
  Check4(AfterRemove(Without(4),4,4)==2,TEXT("deleting the selected last shot selects the one before"));
  TArray<FS47ScriptAction> One={Act(ES47ScriptAct::Toast,0),Act(ES47ScriptAct::Shot,1)};
  One.RemoveAt(1);
  Check4(AfterRemove(One,1,1)==INDEX_NONE&&AfterRemove(Without(1),INDEX_NONE,1)==INDEX_NONE,TEXT("deleting the only shot leaves none selected, and none stays none"));
  Check4(AfterSwap(2,2,1)==1&&AfterSwap(1,2,1)==2&&AfterSwap(4,2,1)==4,TEXT("UP and DOWN take the selection with the shot"));
  // DIRECTOR-MODE-01, step 4: the step picked on the timeline, any kind, when a row goes
  Check4(StepAfterRemove(3,3)==INDEX_NONE&&StepAfterRemove(5,2)==4&&StepAfterRemove(1,4)==1&&StepAfterRemove(INDEX_NONE,0)==INDEX_NONE,TEXT("a deleted row takes the timeline's picked step with it; a later one moves a place up"));
 }
 {
  FS47Script Sc;Sc.Actions=Acts;
  const FS47Script From5=FromTime(Sc,5),From0=FromTime(Sc,0);
  Check4(From5.Actions.Num()==3&&From5.Actions[0].Do==ES47ScriptAct::Shot&&From5.Actions[0].At==0&&From5.Actions[1].At==2&&From5.Actions[2].At==4,TEXT("preview from a shot leaves out what comes before it and starts the shot at 0"));
  Check4(From0.Actions.Num()==Acts.Num()&&From0.Actions[4].At==9,TEXT("preview from 0 is the whole script as it is"));
 }
 // DIRECTOR-MODE-01, step 3: the shot where one stands and looks.
 {
  const auto Check5=[&](bool bOk,const FString& What){bAll&=bOk;Lines.Add(FString::Printf(TEXT("%s DIRECTOR-5: %s"),bOk?TEXT("PASS"):TEXT("FAIL"),*What));};
  const auto Pt=[](double X,double Z,double Up){FS47ScriptPoint P;P.X=X;P.Z=Z;P.Up=Up;P.bSet=true;return P;};
  const FS47ScriptPoint Eye=Pt(-310.4,1220.7,1.62),Look=Pt(-325,1204.2,.8);
  const FS47ScriptAction A=StandShot(Eye,Look,70.4,FString(),12.5,5);
  Check5(A.Do==ES47ScriptAct::Shot&&A.Path.Num()==1&&A.Path[0].X==Eye.X&&A.Path[0].Z==Eye.Z&&A.Path[0].Up==Eye.Up&&A.Point.X==Look.X&&A.Point.Up==Look.Up&&A.At==12.5&&A.Secs==5&&A.Room.IsEmpty(),
   TEXT("a shot where you stand: its one eye is yours, it looks where you look, on the timeline where it was put, on the land"));
  Check5(A.Fov==70&&StandShot(Eye,Look,12,FString(),0,5).Fov==S47Shot::FovMin&&StandShot(Eye,Look,140,FString(),0,5).Fov==S47Shot::FovMax&&StandShot(Eye,Look,std::numeric_limits<double>::quiet_NaN(),FString(),0,5).Fov==55,
   TEXT("through your lens, to the whole degree, held within 20 to 90 (55 when it is not a number)"));
  Check5(FMath::IsNearlyEqual(A.In,.6)&&FMath::IsNearlyEqual(A.Out,.8)&&A.Fov2==0&&StandShot(Eye,Look,60,FString(),-3,5).At==0,TEXT("it eases in and out as any shot, keeps one lens, and never starts before 0"));
  FS47Script S;S.Id=TEXT("test_stand");S.Name=TEXT("Where I stand");S.Actions.Add(A);
  Check5(S47Script::Lint(S).Num()==0,TEXT("the lint takes it as it is")+(S47Script::Lint(S).Num()?TEXT(": ")+S47Script::Lint(S)[0]:FString()));
  // Indoors: a floor under the land's line (SARO's own ground, a cellar) is let through a little; deeper, or a room the game lacks, not.
  FS47Script Low=S;Low.Actions[0].Path[0].Up=-2.1;Low.Actions[0].Point.Up=-2.9;
  FS47Script Deep=S;Deep.Actions[0].Path[0].Up=S47Script::ShotLeastUp-1;
  Check5(S47Script::Lint(Low).Num()==0&&S47Script::Lint(Deep).Num()>0,FString::Printf(TEXT("indoors under the land's line: an eye 2.1 m under it plays, one %.0f m under is refused"),-(S47Script::ShotLeastUp-1)));
  FS47Script Room=S;Room.Actions[0]=StandShot(Pt(-1.8,-7997.3,1.62),Pt(1.1,-8001.7,1.1),70,TEXT("room6"),0,5);
  FS47Script Odd=Room;Odd.Actions[0].Room=TEXT("room9");
  FS47Script Mixed=Room;Mixed.Actions.Add(StandShot(Eye,Look,60,FString(),8,5));
  Check5(S47Script::Lint(Room).Num()==0&&S47Script::ShotRoom(Room)==TEXT("room6")&&S47Script::Lint(Odd).Num()>0&&S47Script::Lint(Mixed).Num()>0,
   TEXT("in room 6 a shot keeps its room; a room the game lacks, or one script's shots in two places, are refused"));
  // Review of step 3: the crosshair on nothing within 400 m. Looking 30 degrees down from 1.7 m over the land's line: where the view
  // meets that height (3.4 m ahead), as RayRoad; from under the line, level, or in room 6: 20 m along the view; and the point is then
  // never under the line (nor the room's floor).
  {
   const FVector EyeAt(5,1.7,-2),Down(0,-.5,-FMath::Sqrt(.75)),Level(0,0,-1);
   bool bG1=false,bG2=false,bG3=false,bG4=false;
   const FVector A1=FS47ScriptPlayer::NoHitLook(EyeAt,1.7,Down,false,bG1);
   const FVector A2=FS47ScriptPlayer::NoHitLook(EyeAt,-.8,Down,false,bG2);
   const FVector A3=FS47ScriptPlayer::NoHitLook(EyeAt,1.7,Level,false,bG3);
   const FVector A4=FS47ScriptPlayer::NoHitLook(EyeAt,1.7,Down,true,bG4);
   const double Ahead=FS47ScriptPlayer::NoHitAhead;
   Check5(bG1&&FMath::IsNearlyEqual(FVector::Dist(A1,EyeAt),3.4,1e-9)&&FMath::IsNearlyEqual(A1.Y,0.,1e-9)&&!bG2&&FMath::IsNearlyEqual(FVector::Dist(A2,EyeAt),Ahead,1e-9)
    &&!bG3&&FMath::IsNearlyEqual(FVector::Dist(A3,EyeAt),Ahead,1e-9)&&!bG4&&FMath::IsNearlyEqual(FVector::Dist(A4,EyeAt),Ahead,1e-9),
    TEXT("nothing under the crosshair: looking down, where the view meets the land's height under the eye; from under that line, level, or in room 6, 20 m along the view"));
   Check5(FS47ScriptPlayer::NoHitUp(-8.3)==0&&FS47ScriptPlayer::NoHitUp(2.5)==2.5&&FS47ScriptPlayer::NoHitUp(900)==S47Script::ShotMostUp,
    TEXT("nothing under the crosshair: the point is on the land's line or over it, never under it (only a floor that is hit is)"));
  }
 }
 // DIRECTOR-MODE-01, marks (S47DirectorMarks.h): "MARKS:" lines.
 bAll&=S47DirectorMarks::SelfTest(Lines);
 return bAll;
}

bool On(const US47Main* M)
{
 const S47DirectorCamLocal::FState& S=S47DirectorCamLocal::St();
 return M&&S.bOn&&S.Owner==M;
}

bool Toggle(US47Main* M,FString& Why)
{
 Why.Reset();
 if(!M)return false;
 if(On(M))
 {
  Leave(M);
  if(M->UI)M->UI->Toast(TEXT("Director mode off: the view is yours again."),2.5f);
  return true;
 }
 if(S47DirectorCamLocal::St().bOn)Leave(nullptr); // (one left on by a game that has gone)
 if(!FS47ScriptPlayer::DevAllowed(M)){Why=TEXT("not a developer's run");return false;}
 Why=S47DirectorCamLocal::WhyNot(M);
 if(!Why.IsEmpty())
 {
  UE_LOG(LogS47DirectorCam,Display,TEXT("S47: director mode not entered: %s"),*Why);
  if(M->UI)M->UI->Toast(TEXT("Director mode: not now, ")+Why+TEXT("."),3.5f);
  return false;
 }
 S47DirectorCamLocal::Enter(M);
 return true;
}

void Leave(US47Main* M)
{
 S47DirectorCamLocal::FState& S=S47DirectorCamLocal::St();
 if(!S.bOn||(M&&S.Owner!=M))return;
 S.bOn=false;++S.Gen;
 S.Shown.Reset();S.TestInput.Reset();
 if(AS47Walker* W=S.Walker.Get())W->CameraOverride=S.Before;
 S.Walker.Reset();S.Before=nullptr;S.Owner=nullptr;
 FS47ScriptPlayer::Hold(S47DirectorCamLocal::HoldName,false);
 UE_LOG(LogS47DirectorCam,Display,TEXT("S47: director mode off"));
}

void Tick(US47Main* M,double /*Dt*/)
{
 S47DirectorCamLocal::FState& S=S47DirectorCamLocal::St();
 if(!S.bOn||!M)return;
 if(S.Owner!=M){Leave(nullptr);return;} // (left on by a game that has gone)
 const FString Off=S47DirectorCamLocal::WhyOff(M);
 if(!Off.IsEmpty())
 {
  Leave(M);
  UE_LOG(LogS47DirectorCam,Display,TEXT("S47: director mode ended by itself: %s"),*Off);
  if(M->UI)M->UI->Toast(TEXT("Director mode off: ")+Off+TEXT("."),3.f);
  return;
 }
 // 0 to 9, [ and ], straight off the keyboard (nothing else answers them; the walker neither walks nor picks while its camera is held)
 const AS47Walker* W=S.Walker.Get();
 const APlayerController* PC=W&&W->IsActive()?Cast<APlayerController>(W->GetController()):nullptr;
 if(PC&&!S.TestInput.IsSet())
 {
  if(PC->WasInputKeyJustPressed(EKeys::Four)){S47DirectorCamLocal::PreviewDraft(M);return;}
  FString Said;
  bool bAsked=true,bDone=false;
  if(PC->WasInputKeyJustPressed(EKeys::One))bDone=S47DirectorCamLocal::PlaceShot(M,Said);
  else if(PC->WasInputKeyJustPressed(EKeys::Two))bDone=S47DirectorCamLocal::PlaceEye2(M,Said);
  else if(PC->WasInputKeyJustPressed(EKeys::Three))bDone=S47DirectorCamLocal::PlaceTrigger(M,Said);
  else if(PC->WasInputKeyJustPressed(EKeys::Five))bDone=S47DirectorCamLocal::ReshootHere(M,Said);
  else if(PC->WasInputKeyJustPressed(EKeys::Six))bDone=S47DirectorCamLocal::DeleteShot(Said);
  else if(PC->WasInputKeyJustPressed(EKeys::LeftBracket))bDone=S47DirectorCamLocal::PickShot(-1,Said);
  else if(PC->WasInputKeyJustPressed(EKeys::RightBracket))bDone=S47DirectorCamLocal::PickShot(1,Said);
  else if(PC->WasInputKeyJustPressed(EKeys::Seven))bDone=S47DirectorCamLocal::DropMark(M,false,Said);
  else if(PC->WasInputKeyJustPressed(EKeys::Eight))bDone=S47DirectorCamLocal::DropMark(M,true,Said);
  else if(PC->WasInputKeyJustPressed(EKeys::Nine))bDone=S47DirectorMarks::RemoveLastOfSession(Said);
  else if(PC->WasInputKeyJustPressed(EKeys::Zero))
  {
   S.MarkKind=S47DirectorMarks::NextKind(S.MarkKind);
   Said=TEXT("next mark: ")+S.MarkKind;bDone=true;
  }
  else bAsked=false;
  if(bAsked)
  {
   S.Last=Said;
   UE_LOG(LogS47DirectorCam,Display,TEXT("S47: director mode %s: %s"),bDone?TEXT("placed"):TEXT("placed nothing"),*Said);
  }
 }
 S47DirectorCamLocal::Show(M);
 S47DirectorCamLocal::Draw(M);
}

void AddDevLine(US47Main* M)
{
 if(!M||!M->DevEvents||!FS47ScriptPlayer::DevAllowed(M))return;
 if(M->DevEvents->Events().ContainsByPredicate([](const FS47DevEvents::FEvent& E){return E.Group==S47DirectorCamLocal::DevGroup;}))return;
 M->DevEvents->AddFreeform(S47DirectorCamLocal::DevGroup,TEXT("Fly the director's camera"),
  FString::Printf(TEXT("DIRECTOR-MODE-01: a free camera through the world; 1 a shot, [ ] pick a shot, 2 its move, 5 its eye here, 6 delete it, 3 the trigger's point, 4 preview, 7 or 8 a mark, 9 takes it back, 0 its kind; %s comes back. The night waits."),*S47DirectorCamLocal::KeyOf(TEXT("director"))),
  [M]{FString Why;Toggle(M,Why);});
 // Step 3: the shot where you stand and look, as you see it (indoors too, room 6 as well).
 M->DevEvents->AddFreeform(S47DirectorCamLocal::DevGroup,TEXT("Shot from where you stand"),
  TEXT("DIRECTOR-MODE-01 step 3: a new shot in the script being edited, from your own eye onto what the crosshair is on, through your lens; indoors too. Look first, then pick this line."),
  [M]{FString Said;ShotHere(M,Said);});
}

bool Contract(US47Main* M,double Dt)
{
 struct FRun{int32 Stage=0;double T=0,At=0;FVector Pos=FVector::ZeroVector;bool bDone=false;double Head=0,Clock=0,From=0;}; // (Head, Clock, From: step 5)
 static FRun R;
 if(R.bDone)return true;
 AS47Walker* W=M?M->Player.Get():nullptr;
 // (R is static: used here, not captured)
 const auto Finish=[](bool bGood,const FString& What)
 {
  R.bDone=true;
  Leave(nullptr);
  S47DirectorMarks::SetPathForTest(FString()); // (the marks back to the real file)
  if(bGood){UE_LOG(LogS47DirectorCam,Display,TEXT("S47: director mode contract COMPLETE PASS"));}
  else{UE_LOG(LogS47DirectorCam,Display,TEXT("S47: director mode contract FAIL %s"),*What);}
  FPlatformMisc::RequestExitWithStatus(false,bGood?0:1);
  return true;
 };
 // held by director mode, as the script player says it (its holders come first in BigEvent's answer)
 const auto HeldByUs=[M]{FString Big;return FS47ScriptPlayer::BigEvent(M,Big)&&Big.StartsWith(TEXT("held by"))&&Big.Contains(S47DirectorCamLocal::HoldName,ESearchCase::CaseSensitive);};
 R.T+=FMath::Max(0.,Dt);
 FS47ScriptPlayer* P=FS47ScriptPlayer::Of(M);
 if(R.Stage==0)
 {
  // The night settled, the player on foot with the camera their own and nothing under way; at most a minute for it.
  if(!W||!P||R.T<6)
  {
   if(R.T>60)return Finish(false,TEXT("no walker or no script player (not in Freeform?)"));
   return false;
  }
  if(!FS47ScriptPlayer::DevAllowed(M))return Finish(false,TEXT("not a developer's run (add -S47Director)"));
  const FString Not=S47DirectorCamLocal::WhyNot(M);
  if(!Not.IsEmpty())
  {
   if(R.T>60)return Finish(false,TEXT("not entered within a minute: ")+Not);
   return false;
  }
  R.Pos=W->Pos;
  // Step 3: first a shot from where the player stands (the F10 line's own function), before the camera flies: its eye the player's
  // own to 5 cm, their lens, the last shot of the draft and the selected one.
  {
   const int32 Had=S47ScriptEditor::HaveDraft()?S47ScriptEditor::Draft().Actions.Num():0;
   const FVector EyeWas=S47Three::ToThree(W->GetActorLocation());
   const double LensWas=FMath::Clamp(FMath::RoundToDouble(double(W->Fov*W->FovScale)),S47Shot::FovMin,S47Shot::FovMax);
   FString Said;
   if(!ShotHere(M,Said))return Finish(false,TEXT("(i) ")+Said);
   const FS47Script& D=S47ScriptEditor::Draft();
   if(D.Actions.Num()!=Had+1||D.Actions.Last().Do!=ES47ScriptAct::Shot||D.Actions.Last().Path.Num()!=1||!D.Actions.Last().Point.bSet)return Finish(false,TEXT("(i) the draft has no new shot with one eye and a point"));
   const FS47ScriptAction& A=D.Actions.Last();
   FVector EyeAt;
   if(!FS47ScriptPlayer::WorldOfPoint(M,A.Path[0],A.Room,EyeAt))return Finish(false,TEXT("(i) the shot's eye is not in the frame the player is in"));
   const double Off=FVector::Dist(EyeAt,EyeWas);
   if(Off>.05)return Finish(false,FString::Printf(TEXT("(i) the shot's eye is %.3f m off the player's"),Off));
   if(A.Fov!=LensWas)return Finish(false,FString::Printf(TEXT("(i) the shot's lens is %.0f, the player's %.0f"),A.Fov,LensWas));
   if(S47ScriptEditor::SelectedShot()!=D.Actions.Num()-1)return Finish(false,TEXT("(i) the new shot is not the selected one"));
   // Step 4: the editor's timeline has it, picked, from its At (and the waits before it) for its ease in, hold and ease out.
   {
    FS47ScriptTimeline T;
    S47Script::Timeline(D,T);
    const int32 Last=D.Actions.Num()-1;
    const FS47ScriptSpan* X=T.Spans.FindByPredicate([Last](const FS47ScriptSpan& S){return S.Action==Last;});
    if(!X||!FMath::IsNearlyEqual(X->Start,A.At+X->Waited,1e-6)||!FMath::IsNearlyEqual(X->End-X->Start,A.In+A.Secs+A.Out,1e-6))return Finish(false,TEXT("(i) the timeline does not have the new shot from its At for its in, hold and out"));
    if(S47ScriptEditor::SelectedStep()!=Last)return Finish(false,TEXT("(i) the new shot is not the step picked on the timeline"));
    UE_LOG(LogS47DirectorCam,Display,TEXT("S47: director mode contract: timeline: %d steps, %.1f s as played; the shot where you stand plays %.1f to %.1f s"),T.Spans.Num(),T.End,X->Start,X->End);
   }
   UE_LOG(LogS47DirectorCam,Display,TEXT("S47: director mode contract: shot where you stand: %s (eye %.3f m off, lens %.0f)"),*Said,Off,A.Fov);
  }
  FString Why;
  if(!Toggle(M,Why)||!On(M))return Finish(false,TEXT("not entered: ")+Why);
  // forward along the view and up, through the test hook (not the keys)
  S47DirectorCamLocal::St().TestInput=FVector(0,1,-1);
  R.Stage=1;R.At=R.T;
  return false;
 }
 if(!W||!P)return Finish(false,TEXT("the walker or the script player went"));
 if(R.Stage==1)
 {
  if(!On(M))return Finish(false,TEXT("director mode went off while flying (see S47: director mode ended by itself)"));
  if(R.T-R.At<2)return false;
  S47DirectorCamLocal::St().TestInput=FVector::ZeroVector; // held still from here
  const FVector Cam=S47Three::ToThree(W->GetActorLocation()),Body(W->Pos.X,W->FloorY+W->Eye,W->Pos.Z);
  if(!W->bCameraHeld)return Finish(false,TEXT("(a) the camera is not held"));
  if(FVector::Dist(W->Pos,R.Pos)>1e-3)return Finish(false,FString::Printf(TEXT("(b) the player moved %.3f m"),FVector::Dist(W->Pos,R.Pos)));
  if(!(FVector::Dist(Cam,Body)>5))return Finish(false,FString::Printf(TEXT("(c) the camera is only %.2f m from the player"),FVector::Dist(Cam,Body)));
  if(!HeldByUs())return Finish(false,TEXT("(d) the script player is not held by director mode"));
  if(!M->OneAtATime())return Finish(false,TEXT("(d) OneAtATime does not answer true"));
  if(!M->Freeform||!M->Freeform->Held())return Finish(false,TEXT("(d) the session is not held (the clock runs on)"));
  const int32 Before=S47ScriptEditor::HaveDraft()?S47ScriptEditor::Draft().Actions.Num():0;
  FString Said;
  if(!S47DirectorCamLocal::PlaceShot(M,Said))return Finish(false,TEXT("(e) ")+Said);
  const FS47Script& D=S47ScriptEditor::Draft();
  if(D.Actions.Num()!=Before+1||D.Actions.Last().Do!=ES47ScriptAct::Shot||D.Actions.Last().Path.IsEmpty())return Finish(false,TEXT("(e) the draft has no new shot action"));
  const double Miss=FVector::Dist(FS47ScriptPlayer::WorldOfRoad(M,D.Actions.Last().Path[0]),S47DirectorCamLocal::St().Fly.Eye);
  if(Miss>.5)return Finish(false,FString::Printf(TEXT("(e) the shot's eye is %.2f m off the camera"),Miss));
  S47DirectorCamLocal::St().Last=Said;
  // a trigger box where the shot looks, so the picture shows what the director sees drawn (the test's own draft, never saved)
  {FS47ScriptTrigger& Tr=S47ScriptEditor::Draft().Trigger;Tr.Place.Reset();Tr.Point=D.Actions.Last().Point;Tr.Shape=ES47ScriptShape::Box;Tr.HalfX=9;Tr.HalfZ=6;Tr.Yaw=.4;Tr.Height=4;}
  UE_LOG(LogS47DirectorCam,Display,TEXT("S47: director mode contract: held, player still, camera %.1f m away, night held, %s (eye %.3f m off)"),FVector::Dist(Cam,Body),*Said,Miss);
  // Slice 4: a little to the right for a second, for the shot's second eye
  S47DirectorCamLocal::St().TestInput=FVector(1,0,0);
  R.Stage=5;R.At=R.T;
  return false;
 }
 if(R.Stage==5)
 {
  if(!On(M))return Finish(false,TEXT("director mode went off while flying to the second eye"));
  if(R.T-R.At<1)return false;
  S47DirectorCamLocal::St().TestInput=FVector::ZeroVector;
  FString Said;
  if(!S47DirectorCamLocal::PlaceEye2(M,Said))return Finish(false,TEXT("(g) ")+Said);
  const FS47Script& D=S47ScriptEditor::Draft();
  if(D.Actions.IsEmpty()||D.Actions.Last().Do!=ES47ScriptAct::Shot||D.Actions.Last().Path.Num()!=2)return Finish(false,TEXT("(g) the last shot has no second eye"));
  if(S47ScriptEditor::SelectedShot()!=D.Actions.Num()-1)return Finish(false,FString::Printf(TEXT("(g) the selected shot is action %d, not the last one (%d)"),S47ScriptEditor::SelectedShot()+1,D.Actions.Num()));
  S47DirectorCamLocal::St().Last=Said;
  UE_LOG(LogS47DirectorCam,Display,TEXT("S47: director mode contract: %s, selected action %d"),*Said,S47ScriptEditor::SelectedShot()+1);
  // Marks: one dropped through the keys' own function into a file of the contract's own (never Saved/Director/marks.json), read back.
  {
   FString OutDir;
   if(!FParse::Value(FCommandLine::Get(),TEXT("S47DevEventsContract="),OutDir,false)||OutDir.IsEmpty())OutDir=FPaths::Combine(FPlatformProcess::UserTempDir(),TEXT("s47-director-marks"));
   const FString File=OutDir/TEXT("director-marks.json");
   IFileManager::Get().Delete(*File,false,true,true);
   S47DirectorMarks::SetPathForTest(File);
   FString Got;
   if(!S47DirectorCamLocal::DropMark(M,false,Got))return Finish(false,TEXT("(h) ")+Got);
   TArray<FS47DirectorMark> Back;
   if(S47DirectorMarks::ReadFile(File,Back)!=S47DirectorMarks::ERead::Good||Back.Num()!=1)return Finish(false,FString::Printf(TEXT("(h) %s does not hold one mark"),*File));
   if(!Back[0].Cam.bSet)return Finish(false,TEXT("(h) the mark has no camera point"));
   const double Away=FVector::Dist(FS47ScriptPlayer::WorldOfRoad(M,Back[0].Cam),S47DirectorCamLocal::St().Fly.Eye);
   if(Away>.5)return Finish(false,FString::Printf(TEXT("(h) the mark's camera point is %.2f m off the camera"),Away));
   S47DirectorCamLocal::St().Last=Got;
   UE_LOG(LogS47DirectorCam,Display,TEXT("S47: director mode contract: %s, read back from %s (camera point %.3f m off)"),*Got,*File,Away);
  }
  // back and up, so the picture shows the eyes, the path between them, the line to the look and the trigger's volume in the world
  S47DirectorCamLocal::St().TestInput=FVector(.4,.5,1);
  R.Stage=4;R.At=R.T;
  return false;
 }
 if(R.Stage==4)
 {
  if(R.T-R.At<1.5)return false;
  S47DirectorCamLocal::St().TestInput=FVector::ZeroVector;
  // a picture of what the director sees, next to the contract's other proof
  if(FString Dir;FParse::Value(FCommandLine::Get(),TEXT("S47DevEventsContract="),Dir,false)&&!Dir.IsEmpty())FScreenshotRequest::RequestScreenshot(Dir/TEXT("director-mode-fly.png"),false,false);
  R.Stage=2;R.At=R.T;
  return false;
 }
 if(R.Stage==2)
 {
  // (the picture is taken at the end of a frame: a moment for it)
  if(R.T-R.At<.5)return false;
  FString Why;
  if(!Toggle(M,Why)||On(M))return Finish(false,TEXT("(f) director mode did not go off"));
  R.Stage=3;R.At=R.T;
  return false;
 }
 // Step 5 (Tom 11 November: "spill av fra valgt punkt, pause og tilbake"), after everything is given back: the draft played from a
 // second into its last shot (joined part way), paused for a second (the run and the night stand), taken back 5 s while paused, let
 // go and played on for a second, then stopped.
 if(R.Stage==6)
 {
  if(R.T-R.At<1)return false;
  if(!P->Running()||!P->Paused())return Finish(false,TEXT("(k) the paused preview went, or plays on"));
  if(!M->Freeform||!M->Freeform->Held())return Finish(false,TEXT("(k) the night is not held while the preview is paused"));
  if(M->Freeform->Clock()!=R.Clock)return Finish(false,FString::Printf(TEXT("(k) the clock ran %.3f s while the preview was paused"),M->Freeform->Clock()-R.Clock));
  if(!FMath::IsNearlyEqual(P->Head(),R.Head,1e-6))return Finish(false,FString::Printf(TEXT("(k) the preview went from %.2f to %.2f s while paused"),R.Head,P->Head()));
  FString Why;
  if(!P->Back(FS47ScriptPlayer::BackSecs,Why))return Finish(false,TEXT("(l) not taken back: ")+Why);
  const double Want=FMath::Max(0.,R.Head-FS47ScriptPlayer::BackSecs);
  if(!FMath::IsNearlyEqual(P->Head(),Want,1e-3)||!P->Paused())return Finish(false,FString::Printf(TEXT("(l) taken back to %.2f s%s, not to %.2f s and paused"),P->Head(),P->Paused()?TEXT(""):TEXT(" and playing"),Want));
  if(!P->SetPaused(false,Why)||P->Paused())return Finish(false,TEXT("(m) not let go: ")+Why);
  UE_LOG(LogS47DirectorCam,Display,TEXT("S47: director mode contract: transport: paused 1 s at %.1f s (the run and the clock stood), taken back to %.1f s"),R.Head,P->Head());
  R.Head=P->Head();R.Stage=7;R.At=R.T;
  return false;
 }
 if(R.Stage==7)
 {
  if(R.T-R.At<1)return false;
  // played on: its moment goes on (or it is over already: nothing of it left to play, its shots refused by the settings)
  const bool bLive=P->Running();
  if(bLive&&!(P->Head()>R.Head+.25))return Finish(false,FString::Printf(TEXT("(m) the preview stands at %.2f s a second after it was let go"),P->Head()));
  UE_LOG(LogS47DirectorCam,Display,TEXT("S47: director mode contract: transport: played on to %.1f s%s"),P->Head(),bLive?TEXT(""):TEXT(" (over)"));
  if(bLive)P->StopRun(TEXT("director mode contract"));
  return Finish(true,FString());
 }
 // Given back: the walker's own camera at the player (its flag is a frame behind), and no hold left.
 if(R.T-R.At<.5)return false;
 if(W->bCameraHeld)return Finish(false,TEXT("(f) the camera is still held"));
 const FVector Cam=S47Three::ToThree(W->GetActorLocation());
 const double Off=FVector2D::Distance(FVector2D(Cam.X,Cam.Z),FVector2D(W->Pos.X,W->Pos.Z));
 if(Off>.5)return Finish(false,FString::Printf(TEXT("(f) the view is %.2f m from the player"),Off));
 if(HeldByUs())return Finish(false,TEXT("(f) the script player is still held by director mode"));
 if(On(M)||S47DirectorCamLocal::St().bOn)return Finish(false,TEXT("(f) director mode is still on"));
 if(FVector::Dist(W->Pos,R.Pos)>1e-3)return Finish(false,TEXT("(b) the player moved after director mode"));
 if(!FS47ScriptPlayer::TransportOn())return Finish(true,FString()); // (s47.director.Transport 0: the contract as before step 5)
 {
  // step 5: a second into the draft's last shot (the one flown to), as played
  const FS47Script& D=S47ScriptEditor::Draft();
  FS47ScriptTimeline L;
  S47Script::Timeline(D,L);
  const int32 Last=D.Actions.Num()-1;
  const FS47ScriptSpan* X=L.Spans.FindByPredicate([Last](const FS47ScriptSpan& S){return S.Action==Last;});
  R.From=X?X->Start+1:0;
  FString Why;
  if(!P->PreviewFrom(D,R.From,Why))return Finish(false,FString::Printf(TEXT("(j) the draft not played from %.1f s: %s"),R.From,*Why));
  if(!FMath::IsNearlyEqual(P->Head(),R.From,1e-3)||!FMath::IsNearlyEqual(P->FromAt(),R.From,1e-3))return Finish(false,FString::Printf(TEXT("(j) played from %.1f s, it is at %.2f s"),R.From,P->Head()));
  if(!P->SetPaused(true,Why)||!P->Paused())return Finish(false,TEXT("(k) not paused: ")+Why);
  R.Head=P->Head();R.Clock=M->Freeform?M->Freeform->Clock():0;
  UE_LOG(LogS47DirectorCam,Display,TEXT("S47: director mode contract: transport: the draft played from %.1f s (a second into its last shot), paused"),R.From);
  R.Stage=6;R.At=R.T;
  return false;
 }
}

// DIRECTOR-MODE-01 stills (S47ShotStills.h): an exact pose, held through the test hook; the in-world drawing on or off.
bool SetPose(US47Main* M,const FVector& Eye,double Yaw,double Pitch,double Fov)
{
 S47DirectorCamLocal::FState& S=S47DirectorCamLocal::St();
 if(!On(M))return false;
 S.Fly.Eye=Eye;S.Fly.Yaw=Yaw;S.Fly.Pitch=FMath::Clamp(Pitch,-PitchLimit,PitchLimit);
 S.TestInput=FVector::ZeroVector;
 if(Fov>0)if(AS47Walker* W=S.Walker.Get())W->Fov=float(Fov);
 return true;
}

void SetOverlay(bool bOn){S47DirectorCamLocal::OverlayOn()=bOn;}
bool Overlay(){return S47DirectorCamLocal::OverlayOn();}
}
