#include "S47NormalJourney.h"
#include "CoreMinimal.h"
#include "S47Drive.h"
#include "S47DuskOrb.h"
#include "S47RoadShape.h"
#include "S47Saves.h"
#include "S47SaroSave.h"
#include "Input/Events.h"
#include "HAL/PlatformMisc.h"
#include "S47Main.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformWorld.h"
#include "S47FreeformDirector.h"
#include "S47FreeformAudioDesk.h"
#include "S47Audio.h"
#include "S47WebAudio.h"
#include "S47Story.h"
#include "S47Night.h"
#include "S47Album.h"
#include "S47Darkroom.h"
#include "S47FieldCamera.h"
#include "S47World.h"
#include "S47Web.h"
#include "S47Walker.h"
#include "S47Inter.h"
#include "S47HUD.h"
#include "S47UI.h"
#include "S47Keys.h"
#include "S47Three.h"
#include "S47Startup.h"
#include "S47Props.h"
#include "S47Mission.h"
#include "S47MissionAlderete.h"
#include "S47Places.h"
#include "S47EastWing.h"
#include "S47Observing.h"
#include "S47OpenLand.h"
#include "S47OneStation.h"
#include "S47FarmWorld.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Text/STextBlock.h"
#include "Containers/Ticker.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "UnrealClient.h"
namespace
{
 FString Hash(const FString& Text){FTCHARToUTF8 B(*Text);uint8 Out[20];FSHA1::HashBuffer(B.Get(),B.Length(),Out);return BytesToHex(Out,20);}
 bool Text(const TSharedRef<SWidget>& W,const FString& Label)
 {
  if(!W->GetVisibility().IsVisible())return false;
  if(W->GetTypeAsString()==TEXT("STextBlock")&&StaticCastSharedRef<STextBlock>(W)->GetText().ToString()==Label)return true;
  auto* C=W->GetChildren();for(int I=0;C&&I<C->Num();++I)if(Text(C->GetChildAt(I),Label))return true;return false;
 }
 void Buttons(const TSharedRef<SWidget>& W,const FString& Label,TArray<TSharedRef<SButton>>& Out)
 {if(!W->GetVisibility().IsVisible())return;if(W->GetTypeAsString()==TEXT("SButton")&&Text(W,Label))Out.AddUnique(StaticCastSharedRef<SButton>(W));auto* C=W->GetChildren();for(int I=0;C&&I<C->Num();++I)Buttons(C->GetChildAt(I),Label,Out);}
 void Sliders(const TSharedRef<SWidget>& W,TArray<TSharedRef<SSlider>>& Out)
 {if(!W->GetVisibility().IsVisible())return;if(W->GetTypeAsString()==TEXT("SSlider"))Out.AddUnique(StaticCastSharedRef<SSlider>(W));auto* C=W->GetChildren();for(int I=0;C&&I<C->Num();++I)Sliders(C->GetChildAt(I),Out);}
 void Knobs(const TSharedRef<SWidget>& W,const FString& Label,TArray<TSharedRef<SSlider>>& Out)
 {if(W->GetTypeAsString()==TEXT("SVerticalBox")&&Text(W,Label)){TArray<TSharedRef<SSlider>> Local;Sliders(W,Local);if(Local.Num()==1)Out.AddUnique(Local[0]);}auto* C=W->GetChildren();for(int I=0;C&&I<C->Num();++I)Knobs(C->GetChildAt(I),Label,Out);}
 struct FRun
 {
  int TapeRestarts=0;bool bHitchDone=false;
  // JOURNEY-FAIL-FAST-20261117: a truck under the autopilot that has not moved a metre in StuckAfter seconds; rests broken by the night
  FVector StuckFrom=FVector::ZeroVector;double StuckAt=-1;FString StuckLeg;int32 RestTries=0;static constexpr double StuckAfter=30;
  TWeakObjectPtr<US47Main> Main;int Phase=0,Stage=0,Knob=0,Checks=0;bool Done=false;double Age=0,At=0,SaveAt=0,TravelAt=0;FString Root,User,Photo,Job;TMap<FString,FString> PreservedSaves;int Waits=0;S47J::FObj Base=S47J::New();TArray<TSharedPtr<FJsonValue>> Evidence;TWeakPtr<SSlider> Locked;bool ChangedDials=false;FString CaptureJob,Original,Control,Document;TArray<double> Ticks;int LoadingSeen=-1,LoadingChecked=-1;
  // JOURNEY-FAIL-FAST-20261117: every FAIL says where it happened: phase, stage, area, the player's position and the game clock.
  FString Where()const
  {
   const US47Main* M=Main.Get();if(!M)return TEXT(" [main lost]");
   FString S=FString::Printf(TEXT(" [phase %d stage %d"),Phase,Stage);
   if(M->Web)S+=TEXT(", area ")+M->Web->Area();
   if(M->Player)S+=FString::Printf(TEXT(", player %.1f %.1f"),M->Player->Pos.X,M->Player->Pos.Z);
   if(M->World&&M->World->bDriving)if(const auto* D=M->World->CabDrive())S+=FString::Printf(TEXT(", truck on leg %s at %.1f %.1f"),*M->World->Leg,D->Pos.X,D->Pos.Z);
   if(M->Freeform&&M->Freeform->Active()){const double C=FMath::Fmod(FMath::Max(0.,M->Freeform->Clock()),86400.);S+=FString::Printf(TEXT(", day %d %02d:%02d"),M->Freeform->Day(),int32(C/3600.),int32(C/60.)%60);}
   return S+TEXT("]");
  }
  bool Finish(bool Good,const FString& InWhy)
  {
   const FString Why=Good?InWhy:InWhy+Where();
   auto R=S47J::New();S47J::Set(R,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(R,TEXT("reason"),Why);S47J::Set(R,TEXT("phase"),Phase);S47J::Set(R,TEXT("stage"),Stage);S47J::Set(R,TEXT("checks"),Checks);
   S47J::Set(R,TEXT("method"),TEXT("Normal case from title input, actual save menu and separate process per phase. Explicit player placement, synthetic Slate button/slider input, actual motors/recording/photo/lab/purchases; production DriveToDiner/DriveBack callbacks with autopilot. Phase 2 opens Save Case at the Caliche counter and is refused there (Freeform files the log only inside SARO), drives back and saves at OPS; phase 3 drives out again for the paid basket. Phase 1 starts at the road mailbox (keys from Ward's letter); phase 2 raises the east wing's garage door at its inside station before the Jeep leaves the garage. Phase 4: the Alderete mission opening by itself from 19:45 (OPS wait to dusk when offered), explicit placement at the windmill and the pasture fence, the barn photographed in its own light series, the full report in SARO, the original developed and registered at OPS; phase 5: no second payment after a restart, rest until morning and the 08:00 sheet. Named pictures in shots/. No human walking/driving claim, no injected job/stock/cash/image/mission state."));if(Phase>=6)S47J::Set(R,TEXT("method"),TEXT("Ordinary case1, title Continue and manual Save Case across separate processes. On day 2, OPS's ordinary wait until today's card is up, then explicit existing card selection/anomaly/dial/approach fixtures; actual pointing, acquisition, printer eye ray, control, source rendering and transport. No fabricated job, elapsed, recipe, sample completion or listening coverage; no natural anomaly discovery or human listening claim."));R->SetArrayField(TEXT("evidence"),Evidence);
   if(!Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(R,true),*(Root/FString::Printf(TEXT("phase-%d.json"),Phase)));
   UE_LOG(LogTemp,Display,TEXT("S47 normal journey %s phase%d stage%d: %s"),Good?TEXT("PASS"):TEXT("FAIL"),Phase,Stage,*Why);Done=true;FPlatformMisc::RequestExitWithStatus(false,Good?0:1);return false;
  }
  bool Check(bool Good,const FString& Why){++Checks;auto E=S47J::New();S47J::Set(E,TEXT("pass"),Good);S47J::Set(E,TEXT("check"),Why);Evidence.Add(MakeShared<FJsonValueObject>(E));if(!Good)Finish(false,Why);return Good;}
  void Go(int Next){Stage=Next;At=Age;UE_LOG(LogTemp,Display,TEXT("S47 normal journey phase%d stage%d at%.1fs"),Phase,Stage,Age);}
  TArray<TSharedRef<SWidget>> Roots()
  {
   TArray<TSharedRef<SWidget>> Out;TSet<const SWidget*> Seen;auto M=Main.Get();if(M->Hud&&M->Hud->ModalWidget()){auto W=M->Hud->ModalWidget();Seen.Add(W.Get());Out.Add(W.ToSharedRef());}
   if(M->Freeform->TerminalOnGlass())FSlateApplication::Get().ForEachUser([&](FSlateUser& U){auto W=U.GetFocusedWidget();if(!W)return;while(auto P=W->GetParentWidget())W=P;if(!Seen.Contains(W.Get())){Seen.Add(W.Get());Out.Add(W.ToSharedRef());}},true);return Out;
  }
  // JOURNEY-FIX-20261117: a named picture at each main step, Saved/NormalJourney/shots/<name>.png
  void Snap(const FString& Name){FScreenshotRequest::RequestScreenshot(Root/TEXT("shots")/(Name+TEXT(".png")),true,false);UE_LOG(LogTemp,Display,TEXT("S47 journey shot: %s"),*Name);}
  // A button whose label starts with Prefix (the amounts on OPS follow the economy, ECON-R3-20261117): the label read back.
  static bool Starts(const TSharedRef<SWidget>& W,const FString& Prefix,FString& Out)
  {
   if(!W->GetVisibility().IsVisible())return false;
   if(W->GetTypeAsString()==TEXT("STextBlock")){const FString L=StaticCastSharedRef<STextBlock>(W)->GetText().ToString();if(L.StartsWith(Prefix)){Out=L;return true;}}
   auto* C=W->GetChildren();for(int I=0;C&&I<C->Num();++I)if(Starts(C->GetChildAt(I),Prefix,Out))return true;return false;
  }
  static void PrefixButtons(const TSharedRef<SWidget>& W,const FString& Prefix,TArray<TPair<TSharedRef<SButton>,FString>>& Out)
  {
   if(!W->GetVisibility().IsVisible())return;FString L;
   if(W->GetTypeAsString()==TEXT("SButton")&&Starts(W,Prefix,L)&&!Out.ContainsByPredicate([&](const TPair<TSharedRef<SButton>,FString>& P){return &P.Key.Get()==&W.Get();}))Out.Add({StaticCastSharedRef<SButton>(W),L});
   auto* C=W->GetChildren();for(int I=0;C&&I<C->Num();++I)PrefixButtons(C->GetChildAt(I),Prefix,Out);
  }
  bool HasPrefix(const FString& Prefix){TArray<TPair<TSharedRef<SButton>,FString>> B;for(auto W:Roots())PrefixButtons(W,Prefix,B);return B.Num()>0;}
  // Clicks the one enabled button starting with Prefix; Dollars: the first $N in its label (-1 none).
  bool ClickPrefix(const FString& Prefix,int32& Dollars)
  {
   TArray<TPair<TSharedRef<SButton>,FString>> Found;for(auto W:Roots())PrefixButtons(W,Prefix,Found);
   if(!Check(Found.Num()==1&&Found[0].Key->IsEnabled(),FString::Printf(TEXT("unique enabled native button starting '%s' (%d found)"),*Prefix,Found.Num())))return false;
   Dollars=-1;const FString& L=Found[0].Value;const int32 Sign=L.Find(TEXT("$"));
   if(Sign>=0){FString N;for(int32 I=Sign+1;I<L.Len()&&FChar::IsDigit(L[I]);++I)N.AppendChar(L[I]);if(!N.IsEmpty())Dollars=FCString::Atoi(*N);}
   UE_LOG(LogTemp,Display,TEXT("S47 normal journey: clicks '%s' ($%d)"),*L,Dollars);
#if !UE_BUILD_SHIPPING
   Found[0].Key->SimulateClick();return true;
#else
   return Check(false,TEXT("development binary required for native Slate button activation"));
#endif
  }
  double Cash()const{return Main->Freeform->Budget()+Main->Freeform->StandbyPaid();}
  // The night's hour, past midnight counted on (02:00 is 26), as the mission counts it.
  double Hour()const{const double H=FMath::Fmod(FMath::Max(0.,Main->Freeform->Clock()),86400.)/3600.;return H<12?H+24:H;}
  FS47Missions* Mis()const{auto M=Main.Get();return M&&M->Freeform&&M->Freeform->Director?M->Freeform->Director->Mission():nullptr;}
  FString MisPhase()const{const auto* X=Mis();return X?X->State().Phase:FString(TEXT("<no mission>"));}
  // The farm's own placement (as S47MissionAldereteTest): road-local points into the area the player is in.
  void PutAt(const FVector& Road){auto M=Main.Get();const FVector A=S47OpenLand::FromRoad(M->Web->Area(),Road.X,Road.Z);M->UI->Close(true);M->Player->TestMove.Reset();M->Player->FloorY=Road.Y;M->Player->Place(A.X,A.Z,0);}
  void AimRoad(const FVector& Road){auto M=Main.Get();const FVector Flat=S47OpenLand::FromRoad(M->Web->Area(),Road.X,Road.Z);Aim(FVector(Flat.X,Road.Y,Flat.Z));}
  static FVector Ground(double X,double Z){return FVector(X,S47FarmWorld::FloorRoad(X,Z),Z);}
  int32 OpsWaits=0;double MissionCash=0;
  bool Enabled(const FString& Label){TArray<TSharedRef<SButton>> B;for(auto W:Roots())Buttons(W,Label,B);return B.Num()==1&&B[0]->IsEnabled();}
  // A held mouse button swept over the screen, through the same routing as a player's: the array
  // cannot be commanded until this reaches the plot on the terminal's glass.
  int32 DragAt=-1;
  bool DragMarker()
  {
   auto& App=FSlateApplication::Get();const auto Window=GEngine&&GEngine->GameViewport?GEngine->GameViewport->GetWindow():nullptr;if(!Window)return false;
   const FVector2D Origin=Window->GetPositionInScreen(),Size=Window->GetSizeInScreen();static constexpr int32 DragCols=160,DragRows=90;
   const TSet<FKey> Held={EKeys::LeftMouseButton};
   auto Screen=[&](int32 I){return Origin+FVector2D(Size.X*(.05+.9*(I%DragCols)/DragCols),Size.Y*(.05+.9*(I/DragCols)/DragRows));};
   if(DragAt<0)
   {
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("NormalJourney/tracking-before.png"),true,false);
    const FVector2D Spot=Origin+Size*.5;App.ProcessMouseMoveEvent(FPointerEvent(0,Spot,Spot,TSet<FKey>(),EKeys::Invalid,0.f,App.GetModifierKeys()));
    App.ProcessMouseButtonDownEvent(nullptr,FPointerEvent(0,Spot,Spot,Held,EKeys::LeftMouseButton,0.f,App.GetModifierKeys()));
    DragAt=0;return false;
   }
   for(int32 Move=0;Move<40&&DragAt<DragCols*DragRows;++Move,++DragAt)
   {
    const FVector2D Spot=Screen(DragAt),Last=Screen(FMath::Max(0,DragAt-1));
    App.ProcessMouseMoveEvent(FPointerEvent(0,Spot,Last,Held,EKeys::Invalid,0.f,App.GetModifierKeys()));
    if(Main->Freeform->AimOnTarget())
    {
     App.ProcessMouseButtonUpEvent(FPointerEvent(0,Spot,Spot,TSet<FKey>(),EKeys::LeftMouseButton,0.f,App.GetModifierKeys()));
     UE_LOG(LogTemp,Display,TEXT("S47: tracking drag PASS after %d moves"),DragAt);
     DragAt=DragCols*DragRows+1;return false;
    }
   }
   if(DragAt>DragCols*DragRows)
   {
    // The glass draws what the plot was a frame ago: give it a moment before the picture.
    if(++DragAt==DragCols*DragRows+8)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("NormalJourney/tracking-on-source.png"),true,false);
    return DragAt>DragCols*DragRows+12;
   }
   if(DragAt>=DragCols*DragRows){UE_LOG(LogTemp,Error,TEXT("S47: tracking drag FAIL: the marker never reached the source"));FPlatformMisc::RequestExitWithStatus(false,1);}
   return false;
  }
  bool Click(const FString& Label)
  {
   TArray<TSharedRef<SButton>> Found;for(auto W:Roots())Buttons(W,Label,Found);
   if(Found.Num()!=1||!Found[0]->IsEnabled()){
    UE_LOG(LogTemp,Warning,TEXT("S47 normal journey: button '%s': %d found, first enabled %d"),*Label,Found.Num(),Found.Num()&&Found[0]->IsEnabled()?1:0);
    if(const auto* J=Main->Freeform->CurrentJob()){UE_LOG(LogTemp,Warning,TEXT("S47 normal journey: job %s stage %d slot %d day %d aim %s on %d gated %d"),*J->Id,int32(J->Stage),J->Slot,J->Day,*Main->Freeform->AimAzEl().ToString(),Main->Freeform->AimOnTarget()?1:0,Main->Freeform->EveningGated(*J)?1:0);}
    else {UE_LOG(LogTemp,Warning,TEXT("S47 normal journey: no current job"));}
   }
   if(!Check(Found.Num()==1&&Found[0]->IsEnabled(),TEXT("unique enabled native button: ")+Label))return false;
#if !UE_BUILD_SHIPPING
   Found[0]->SimulateClick();return true;
#else
   return Check(false,TEXT("development binary required for native Slate button activation"));
#endif
  }
  void Aim(const FVector& P){auto M=Main.Get();const FVector D=P-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());}
  bool Place(const FString& Id,FVector Offset=FVector(0,0,1))
  {
   auto M=Main.Get();M->UI->Close(true);const auto* I=M->Inter->Get(Id);const auto* Item=M->Web->Item(Id);
   if(!Check((I&&I->Object)||Item,TEXT("physical object for placement: ")+Id))return false;
   FVector P=Id.StartsWith(TEXT("ff:"))?M->Freeform->Field->InteractionPoint(Id):(I&&I->Object?I->Object.WorldPosition():S47Three::ToThree(M->Web->PropLocation(Id)));if(Id==TEXT("ff:delivery")&&I&&I->Object){const FBox B=I->Object.WorldBox();if(!Check(B.IsValid,TEXT("receiving bench has measured native bounds")))return false;P=B.GetCenter();P.Y=B.Max.Y-.015;UE_LOG(LogTemp,Display,TEXT("S47 receiving bench bounds=%s target=%s"),*B.ToString(),*P.ToString());}M->Player->Place(P.X+Offset.X,P.Z+Offset.Z,0);Aim(P);return true;
  }
  bool Use(const FString& Id){auto M=Main.Get();const FString Picked=M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE());if(!Check(Picked==Id&&bool(M->Player->OnUse),TEXT("actual use ray: ")+Id+TEXT(" / picked ")+Picked+TEXT(" / player ")+M->Player->Pos.ToString()))return false;M->Player->OnUse(Id);return true;}
  const FS47AlbumShot* Shot(){return Main->Night->Album->Shots().FindByPredicate([&](const FS47AlbumShot& S){return S.Id==Photo;});}
  bool Retained()
  {
   auto M=Main.Get();auto& F=*M->Freeform;auto* J=F.Jobs().FindByPredicate([&](const FS47FreeformSession::FJob& X){return X.Id==Job;});
   return Check(J&&J->bPaid&&J->Stage==FS47FreeformSession::EJobStage::Filed&&Hash(J->OriginalPage)==S47J::Str(Base,TEXT("originalHash"))&&J->OriginalStamp==S47J::Str(Base,TEXT("stamp"))&&Shot()&&!Shot()->bUnavailable&&Shot()->Pose.IsSet()&&Shot()->Pose->Valid()&&Shot()->Url.StartsWith(TEXT("data:image/"))&&Hash(Shot()->Url)==S47J::Str(Base,TEXT("photoHash"))&&M->Night->Album->Left()==S47J::Int(Base,TEXT("film"))-(S47J::Str(Base,TEXT("eventPhoto")).IsEmpty()?0:1),TEXT("same paid routine document and original photograph survive normal Continue"));
  }
  // Phase 6's card (day 2): untouched, of today, long enough for the mid-recording dial change and the seek (at least 12 s), not the
  // small hours' night watch. The card OPS's "Wait until <source> is up" key names (NextEveningCard, the soonest) when it qualifies,
  // so that one ordinary wait reaches it; else the qualifying card that is up soonest.
  // JOURNEY-CAPTURE-CARD-20261118: only today's pulsar card (slot 1, 18 s) records its own receiver sound (S47Freeform.cpp StartAcquisition,
  // the capture track is 18 s); d109 took the 12 s pointing cross, whose capture never began, and failed at the dial-change check.
  bool Capturable(const FS47FreeformSession::FJob& J)const
  {
   return J.bGenerated&&J.Day==Main->Freeform->Day()&&J.CaseTest<0&&!J.bDuplicateRejected&&J.Stage==FS47FreeformSession::EJobStage::New&&J.Elapsed==0&&!J.CaptureOriginal.Enabled()&&J.Source==1&&J.Slot==1&&J.Card.Seconds==18&&!FS47FreeformJobs::NightWatch(J.Card);
  }
  int32 CaptureIndex()const
  {
   const auto& Jobs=Main->Freeform->Jobs();
   double Up=0;if(const auto* Soon=Main->Freeform->NextEveningCard(Up))if(Capturable(*Soon))return Jobs.IndexOfByPredicate([Soon](const auto& J){return &J==Soon;});
   int32 Best=INDEX_NONE;
   for(int32 I=0;I<Jobs.Num();++I)if(Capturable(Jobs[I])&&(Best==INDEX_NONE||FS47FreeformSession::EveningUp(Jobs[I])<FS47FreeformSession::EveningUp(Jobs[Best])))Best=I;
   return Best;
  }
  FString NextCardName()const{double Up=0;const auto* Soon=Main->Freeform->NextEveningCard(Up);return Soon?FString::Printf(TEXT("%s at %.2f h"),*Soon->Id,FMath::Fmod(Up,86400.)/3600.):FString(TEXT("no card"));}
  FString CardList()const
  {
   FString Out;for(const auto& J:Main->Freeform->Jobs())Out+=FString::Printf(TEXT("%s%s day %d slot %d source %d stage %d %.0f s"),Out.IsEmpty()?TEXT(""):TEXT("; "),*J.Id,J.Day,J.Slot,J.Source,int32(J.Stage),J.Card.Seconds);
   return Out.IsEmpty()?FString(TEXT("no cards")):Out;
  }
  // The capture card's own length (18 s for the old day-1 pulsar; phase 6 saves the card's).
  double Secs()const{const double S=S47J::Num(Base,TEXT("captureSeconds"),0.);return S>0?S:18.;}
  const FS47FreeformSession::FJob* CaptureCard()const
  {return Main->Freeform->Jobs().FindByPredicate([&](const auto& J){return J.Id==CaptureJob;});}
  bool CaptureRetained()
  {
   const auto* J=CaptureCard();
   return Check(S47J::Obj(Base,TEXT("captureOriginal")).IsValid()&&S47J::Obj(Base,TEXT("captureControl")).IsValid()&&J&&J->CaptureOriginal.Playable()&&J->CaptureControl.Playable()&&FJsonValue::CompareEqual(FJsonValueObject(J->CaptureOriginal.Save()),FJsonValueObject(S47J::Obj(Base,TEXT("captureOriginal"))))&&FJsonValue::CompareEqual(FJsonValueObject(J->CaptureControl.Save()),FJsonValueObject(S47J::Obj(Base,TEXT("captureControl"))))&&Hash(J->OriginalPage)==S47J::Str(Base,TEXT("captureDocumentHash"))&&J->OriginalStamp==S47J::Str(Base,TEXT("captureStamp"))&&J->TraceTicks==S47J::Nums(Base,TEXT("captureTicks"))&&J->OriginalCovered==S47J::Num(Base,TEXT("captureOriginalCovered"))&&J->ControlCovered==S47J::Num(Base,TEXT("captureControlCovered")),TEXT("real v3 recipes, settings/frames, original/stamp, ticks and actual coverage exactly match manual checkpoint"));
  }
  bool CaptureHealth()
  {
   auto M=Main.Get();auto& F=*M->Freeform;
   // JOURNEY-FAIL-FAST-20261117: which part is missing, by name (a day's service fault is the game's, and is not repaired here)
   const FString Missing=!(M->Audio&&M->Audio->Ctx&&M->Audio->Ctx->State()==TEXT("running"))?FString(TEXT("the native audio clock is not running"))
    :FParse::Param(FCommandLine::Get(),TEXT("NoSound"))?FString(TEXT("-NoSound is set"))
    :F.Field->HasArrayFault()?FString::Printf(TEXT("the array has a service fault open on %s (the harness does not repair it)"),*F.Field->ServiceDishId())
    :F.PowerFault()?FString(TEXT("the station has a power fault"))
    :F.AvailableDishCount()!=27?FString::Printf(TEXT("the array has %d of 27 after the declared wear fixture"),F.AvailableDishCount()):FString();
   return Check(Missing.IsEmpty(),TEXT("native audio clock available and array 27/27 after the declared wear fixture, without adding service results")+(Missing.IsEmpty()?FString():TEXT(": ")+Missing));
  }
  int SaveSlot()const{return Phase<=3?Phase-1:Phase-4;}
  bool VisibleText(const FString& Label){for(auto R:Roots())if(Text(R,Label))return true;return false;}
  const FS47AlbumShot* EventShot(){const FString Id=S47J::Str(Base,TEXT("eventPhoto"));return Main->Night->Album->Shots().FindByPredicate([&](const FS47AlbumShot& P){return P.Id==Id;});}
  bool EventRetained(bool Paid)
  {
   auto& F=*Main->Freeform;const auto* P=EventShot();const FString Id=S47J::Str(Base,TEXT("eventClaim"));
   const auto* C=F.Director->PhotoClaims().FindByPredicate([&](const auto& X){return X.Id==Id;});
   return Check(P&&P->Id!=Photo&&!P->bUnavailable&&P->IsDeveloped()&&P->Pose.IsSet()&&P->Pose->Valid()&&P->Pose->Scene==TEXT("saro")&&Hash(P->Url)==S47J::Str(Base,TEXT("eventHash"))&&P->Clock==S47J::Num(Base,TEXT("eventClock"))&&C&&C->PhotoId==P->Id&&C->bPaid==Paid&&(!Paid||C->Reward==S47J::Int(Base,TEXT("eventReward"))),TEXT("separate authentic developed barn original and exact claim/payment retained"))&&Retained();
  }
  void SaveMenu()
  {
   auto M=Main.Get();M->UI->Close(true);SaveAt=S47Saves::NowMs();
   if(Phase<=3){S47Keys::TestPresses(TEXT("Escape,Wait,Down,Enter,Wait,Enter"),.5f);Go(900);return;}
   PreservedSaves.Reset();bool Selected=false;int Manuals=0;
   for(const auto& S:M->Flow->Saves.List(1))if(S.Kind==TEXT("manual")){++Manuals;if(S.Slot==SaveSlot())Selected=true;else
   {
    const auto Disk=M->Flow->Saves.Load(S.Id);
    if(!Check(Disk.IsValid(),TEXT("non-target manual save readable before overwrite: ")+S.Id))return;
    PreservedSaves.Add(S.Id,Hash(S47J::Write(Disk)));
   }}
   if(!Check(Manuals==3&&Selected,TEXT("three occupied manual slots; explicit ordinary overwrite required")))return;
   auto Proof=S47J::New();for(const auto& Pair:PreservedSaves)S47J::Set(Proof,*Pair.Key,Pair.Value);
   S47J::Set(Proof,TEXT("targetSlot"),SaveSlot());FFileHelper::SaveStringToFile(S47J::Write(Proof,true),*(Root/FString::Printf(TEXT("phase-%d-before-overwrite-hashes.json"),Phase)));
   S47Keys::TestPresses(TEXT("Escape,Wait,Down,Enter"),.5f);Go(890);
  }
  bool Tune()
  {
   auto M=Main.Get();auto P=M->Freeform->ConsoleProfile();if(!P){Check(false,TEXT("retained job has receiver profile"));return false;}
   const TCHAR* Names[]={TEXT("FREQUENCY"),TEXT("GAIN"),TEXT("BANDWIDTH")};const double Want[]={P->F,(P->Gain[0]+P->Gain[1])/2,(P->Bw[0]+P->Bw[1])/2};const double Have[]={M->Story->Rx.Frequency,M->Story->Rx.Gain,M->Story->Rx.Bandwidth};const double Tolerance[]={.00051,.51,.51};
   if(Knob>=3)return true;TArray<TSharedRef<SSlider>> Found;for(auto W:Roots())Knobs(W,Names[Knob],Found);if(Found.Num()!=1){Check(false,TEXT("unique actual receiver slider"));return false;}auto S=Found[0];
   if(Locked.Pin()!=S){S->OnKeyDown(S->GetCachedGeometry(),FKeyEvent(EKeys::Enter,FModifierKeysState(),0,false,0,0));Locked=S;}
   if(FMath::Abs(Have[Knob]-Want[Knob])<=Tolerance[Knob]){S->OnKeyDown(S->GetCachedGeometry(),FKeyEvent(EKeys::Enter,FModifierKeysState(),0,false,0,0));Locked.Reset();++Knob;return false;}
   S->OnNavigation(S->GetCachedGeometry(),FNavigationEvent(FModifierKeysState(),0,Have[Knob]<Want[Knob]?EUINavigation::Right:EUINavigation::Left,ENavigationGenesis::Keyboard));return false;
  }
  bool AtDiner(const FVector& P) const
 {
  auto M=Main.Get();for(const FString& Path:M->Web->PathsUnder(TEXT("world.town.zones[")))if(M->Web->Rect(Path).Contains(P.X,P.Z))return true;
  const auto& D=S47RoadShape::DINER();const double X=8000+D.X,Z=D.Z;
  return P.X>X-1&&P.X<X+20&&P.Z>Z-10&&P.Z<Z+20; // same lot margin as production AtDiner
 }
  // A trip by the production callbacks with the test autopilot (players drive by hand).
  void Depart(bool bToDiner){auto* W=Main->World.Get();if(bToDiner)W->DriveToDiner(nullptr);else W->DriveBack();W->Autopilot=12.;TravelAt=Age;StuckAt=-1;}
  // JOURNEY-FAIL-FAST-20261117: 600 s only where a stage really waits (a drive of about 3.5 minutes, the evening's mission); else 180 s.
  // 601-608 and 702-703 play the card's own length (recording, reference, tape): that and a margin for tape readiness and restarts.
  double StageLimit()const{return Stage==44||Stage==54||Stage==57||Stage==63||Stage==4500?600.:(Stage>=601&&Stage<=608)||Stage==702||Stage==703?3*Secs()+60.:180.;}
  bool Travel(const FString& To)
  {
   auto W=Main->World.Get();if(W->bBusy||!W->bDriving)StuckAt=-1; // a fade or other busy time is not standing still
   if(W->bBusy)return false;
   if(W->bDriving)
   {
    // JOURNEY-FAIL-FAST-20261117: under the autopilot, a truck that has not moved a metre in StuckAfter seconds ends the run at once,
    // with where it stands and what last stopped it (FS47DriveController::LastStop), instead of sitting out the stage's timeout.
    if(W->Autopilot)if(const auto* D=W->CabDrive())
    {
     if(StuckAt<0||W->Leg!=StuckLeg||FVector2D::Distance(FVector2D(D->Pos.X,D->Pos.Z),FVector2D(StuckFrom.X,StuckFrom.Z))>=1.){StuckFrom=D->Pos;StuckAt=Age;StuckLeg=W->Leg;}
     else if(Age-StuckAt>StuckAfter){Finish(false,FString::Printf(TEXT("truck stuck toward %s: under 1 m in %.0f s at %.1f %.1f (heading %.2f, %.1f m/s); last knock: %s"),*To,StuckAfter,D->Pos.X,D->Pos.Z,D->Heading,D->Speed,D->LastStop.IsEmpty()?TEXT("none this trip"):*D->LastStop));return false;}
    }
    // Autopilot brakes at the route endpoint; only attempt to get out after
    // sufficient actual travel, at destination, and at its stopped endpoint.
    if(Age-TravelAt>10&&FMath::Abs(W->DrivingSpeed())<.1&&W->CanGetOut())
    { // CanGetOut alone permits roadside stops; confirm destination by native world area.
     const auto* D=W->CabDrive();if(D){const FVector P=D->Pos;const bool AtDestination=To==TEXT("diner")?AtDiner(P):(W->Area==TEXT("saro")&&P.X>=6.6&&P.X<=13.0&&P.Z>=3.4&&P.Z<=12.4);if(AtDestination)W->GetOutHere();}
    }
    return false;
   }
   return W->Area==To&&W->TruckAt==To;
  }
  bool Tick(float Dt)
  {
   if(Done)return false;Age+=FMath::Max(0.f,Dt);auto M=Main.Get();if(!M)return Finish(false,TEXT("main lost"));
   if(Age>1800||Age-At>StageLimit())return Finish(false,FString::Printf(TEXT("bounded normal-journey timeout (%.0f s in the stage, %.0f s in the phase); no gate bypass attempted"),Age-At,Age));
   if(!M->Flow||!M->UI||!M->Player||!M->World||!M->Web||!M->Web->IsLoaded()||S47Startup::Blocking())return true;
   if(Age-At<.4&&!(Stage>=601&&Stage<=608)&&Stage!=702&&Stage!=703)return true;
   if(Stage==0)
   {
    if(Age<5)return true;
    if(!Check(M->Mode==US47Main::EMode::Title,TEXT("ordinary title before normal case start/Continue")))return false;
    // JOURNEY-FIX-20261117: FREEFORM-ONLY put NEW GAME on the second line, where the title starts (SS47Title: Sel 1 with no save).
    // The old Down went past the greyed LOAD CASE to SETTINGS and the run sat in the settings screen until the timeout (d84).
    if(Phase==1){if(!Check(M->Flow->Saves.List().IsEmpty(),TEXT("new journey requires empty isolated profile")))return false;Snap(TEXT("01-title"));S47Keys::TestPresses(TEXT("Enter,Wait,Wait,Enter"),.5f);}
    else
    {
     const auto Selected=M->Flow->Saves.ContinueSave();
     const FString Expected=S47J::Str(Base,TEXT("save"));
     if(!Check(Selected&&Selected->Id==Expected&&Selected->SavedAt==S47J::Num(Base,TEXT("saveAt")),FString::Printf(TEXT("title Continue selects checkpoint id=%s savedAt=%.0f; expected id=%s savedAt=%.0f"),Selected?*Selected->Id:TEXT("<none>"),Selected?Selected->SavedAt:-1.,*Expected,S47J::Num(Base,TEXT("saveAt")))))return false;
     S47Keys::TestPresses(TEXT("Enter"),.5f);
    }
    Go(1);return true;
   }
   if(Stage==1)
   {
    if(M->Mode==US47Main::EMode::Title&&Age-At>25)return Finish(false,FString::Printf(TEXT("still on the title %.0f s after the start keys%s; NEW GAME and its start choice should have begun case1"),Age-At,M->ModalOpen()?TEXT(" (a screen is open on it)"):TEXT("")));
    if(M->Mode!=US47Main::EMode::Play||M->Flow->bStarting||M->Flow->bRestoringNow)return true;
    if(!Check(M->Flow->CaseId==1&&!M->Flow->bDevRun&&M->IsFreeform()&&M->Freeform&&M->Freeform->Active(),TEXT("normal case1, never developer case0")))return false;
    auto& F=*M->Freeform;
    if(Phase==1)
    {
     if(!Check(F.InTutorial()&&F.CurrentJob()&&F.Field&&F.Field->ParcelStage()==0,TEXT("untouched tutorial and no parcel")))return false;
     Job=F.CurrentJob()->Id;S47J::Set(Base,TEXT("job"),Job);S47J::Set(Base,TEXT("cash"),F.Budget());S47J::Set(Base,TEXT("fuse"),F.InventoryCount(TEXT("fuse")));S47J::Set(Base,TEXT("relay"),F.InventoryCount(TEXT("relay")));S47J::Set(Base,TEXT("delivered"),F.Field->DeliveredParcels());S47J::Set(Base,TEXT("cargo"),F.Field->CargoDeliveries());
     Go(5); // SPAWN-MAILBOX: a new operator stands at the box at the road, facing it; the keys are in Ward's envelope
    }
    else if(Phase>=4)
    {
     Job=S47J::Str(Base,TEXT("job"));Photo=S47J::Str(Base,TEXT("photo"));
     if(!Retained()||!Check(F.Director&&Shot()->IsDeveloped()&&!F.InTutorial()&&Cash()==S47J::Num(Base,TEXT("cashAfter"))&&F.InventoryCount(TEXT("fuse"))==S47J::Int(Base,TEXT("fuse"))+2&&F.InventoryCount(TEXT("relay"))==S47J::Int(Base,TEXT("relay"))+1&&F.Field->ParcelStage()==0&&F.Field->DeliveredParcels()==S47J::Int(Base,TEXT("delivered"))+1&&F.Field->CargoDeliveries()==S47J::Int(Base,TEXT("cargo"))+1,TEXT("later restart preserves completed delivery and phase-specific exact economy")))return false;
     if(Phase>=5&&!EventRetained(true))return false;
     if(Phase==4){MissionCash=Cash();Go(4500);return true;}
     if(!Place(TEXT("opsTerminal"),FVector(1,0,0)))return false;Go(Phase>=6?(Phase==6?600:700):4600);
    }
    else {Job=S47J::Str(Base,TEXT("job"));Photo=S47J::Str(Base,TEXT("photo"));if(!Retained()||!Check(F.Budget()+F.StandbyPaid()==S47J::Num(Base,TEXT("cash"))+(Phase==2?20:-15)&&F.InventoryCount(TEXT("fuse"))==S47J::Int(Base,TEXT("fuse"))&&F.InventoryCount(TEXT("relay"))==S47J::Int(Base,TEXT("relay")),TEXT("restart preserves exact earned/spent cash and not-yet-delivered stock")))return false;if(Phase==2){if(!Check(Shot()->LabStage==1,TEXT("normal Continue retains processed-film stage"))||!Place(TEXT("wetBench")))return false;Go(40);}else {if(!Check(Shot()->IsDeveloped(),TEXT("second process restart retains the actually developed original")))return false;Go(56);}}
    return true;
   }
   if(M->Flow->bStarting||M->Flow->bRestoringNow||!M->Freeform||!M->Freeform->Active())return true;
   auto& F=*M->Freeform;auto& W=*F.Field;
   if(Stage>=601&&Stage<=608)
   {
    const auto* J=F.CurrentJob();if(!J||J->Id!=CaptureJob)return Finish(false,TEXT("same selected capture job lost"));
   if(Stage==601){F.AcquireSky();if(F.StartAcquisition()){if(!Check(J->CaptureOriginal.Eligible(),TEXT("the receiver capture begins with the recording (today's pulsar card)")))return false;Go(602);}return true;} // RX-ACQUIRE-SKY-20261113: the sky fix first, once the array has settled
   if(Stage==602)
   {
    if(!J->CaptureOriginal.Failure.IsEmpty())return Finish(false,J->CaptureOriginal.Failure);
    if(J->Elapsed>=6&&!ChangedDials){const auto* P=F.ConsoleProfile();M->Story->Rx.Gain=P->Gain[1];M->Story->Rx.Bandwidth=P->Bw[1];ChangedDials=true;}
    // GAMEPLAY-LOOP-01: the unusual take is kept as it ends (Recorded, no chart); an older chart step would wait at the printer
    if(J->Stage!=FS47FreeformSession::EJobStage::Recorded&&(J->Stage!=FS47FreeformSession::EJobStage::Chart||F.PrinterProgress()<1))return true;
    if(!Check(J->CaptureOriginal.Playable()&&ChangedDials&&J->CaptureOriginal.Frames[0].Gain!=J->CaptureOriginal.Frames.Last().Gain,TEXT("actual full-rate capture retains real mid-recording dial change")))return false;
    const auto State=F.CaptureSoundState();if(S47J::Num(State,TEXT("liveRendered"))<Secs()*M->Audio->Ctx->SampleRate)return true;
    Evidence.Add(MakeShared<FJsonValueObject>(State));Original=S47J::Write(J->CaptureOriginal.Save());Ticks=J->TraceTicks;
    M->UI->Close(true);const auto* It=M->Inter->Get(TEXT("printer"));const FVector T=It&&It->Object?It->Object.WorldBox().GetCenter():S47Three::ToThree(M->Web->PropLocation(TEXT("printer")));
    M->Player->Place(T.X,T.Z+1,0);const FVector D=T-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());Go(603);return true;
   }
   if(Stage==603)
   {
    if(Age-At<.4)return true;
    if(!Check(M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE())==TEXT("printer")&&bool(M->Player->OnUse),TEXT("actual printer selectable by physical eye ray")))return false;
    M->Player->OnUse(TEXT("printer"));M->UI->Close(true);J=F.CurrentJob();
    if(J&&FS47FreeformSession::RetainWaits(*J)&&!Check(F.RetainTake(),TEXT("RX-ANOMALY-FLOW-20261113: RETAIN TAKE at the receiver keeps the original and starts its reference")))return false;
    if(!Check(J->Stage==FS47FreeformSession::EJobStage::Recorded&&!J->OriginalPage.IsEmpty(),TEXT("actual printed original retained")))return false;Document=J->OriginalPage;
    const auto* P=F.ConsoleProfile();M->Story->Rx.Gain=P->Gain[0];M->Story->Rx.Bandwidth=P->Bw[0];M->Player->Place(0,-2.15,0);F.OpenReceiver();
    if(!Check(J->bControl||F.StartControl(),TEXT("production eight-second internal reference begins with own settings")))return false;Go(604);return true;
   }
   if(Stage==604)
   {
    if(!J->CaptureControl.Failure.IsEmpty())return Finish(false,J->CaptureControl.Failure);
    if(J->ControlAt<8||S47J::Num(F.CaptureSoundState(),TEXT("liveRendered"))<8*M->Audio->Ctx->SampleRate)return true;
    if(!Check(J->CaptureControl.Playable()&&J->CaptureControl.Control&&J->CaptureControl.Ticks.IsEmpty()&&S47J::Write(J->CaptureOriginal.Save())==Original&&J->TraceTicks==Ticks&&J->OriginalPage==Document,TEXT("actual reference fully rendered independently; original and evidence ticks unchanged")))return false;
    Evidence.Add(MakeShared<FJsonValueObject>(F.CaptureSoundState()));Control=S47J::Write(J->CaptureControl.Save());
    M->UI->Close(true);if(!Check(F.AudioDesk&&F.AudioDesk->Ready(),TEXT("physical audio comparator exists")))return false;const auto T=F.AudioDesk->InteractionPoint(TEXT("ff:audio:original"));M->Player->Place(T.X,T.Z-1.2,0);Go(605);return true;
   }
   if(Stage==605)
   {
    if(Age-At<.3)return true;if(!Check(F.AudioDesk->ListeningPosition(),TEXT("actual player stands within powered reel-deck listening area")))return false;F.OpenAudio();F.AudioAction(TEXT("original"));F.SeekAudio(7.25);
    if(!Check(F.AudioAction(TEXT("play"))&&F.AudioPreparing(),TEXT("explicit PLAY requests tape preparation")))return false;
    if(!Check(F.AudioDesk->Use(TEXT("ff:audio:play"))&&!F.AudioPreparing()&&!F.AudioPlaying()&&F.AudioPosition()==7.25&&J->OriginalCovered==0,TEXT("physical PLAY STOP callback cancels preparation without moving cursor or coverage")))return false;
    if(!Check(F.AudioAction(TEXT("play")),TEXT("actual retained transport seeks and plays original")))return false;Go(606);return true;
   }
   if(Stage==606)
   {
    if(F.AudioPreparing()){if(!(F.AudioPosition()==7.25&&J->OriginalCovered==0)){Check(false,TEXT("tape readiness advanced cursor or unheard coverage"));return false;}LoadingSeen=Stage;return true;}
    if(LoadingChecked!=Stage){if(!Check(LoadingSeen==Stage,TEXT("observed tape readiness held cursor and unheard coverage throughout preparation")))return false;LoadingChecked=Stage;}
    if(!F.AudioPlaying()&&!F.AudioPreparing()&&F.AudioPosition()<8.25)return Finish(false,TEXT("seek playback stopped early: ")+F.FeedbackText()+TEXT(" / ")+F.AudioDisplay());
    if(F.AudioPosition()<8.25)return true;F.AudioAction(TEXT("pause"));
    if(!Check(J->OriginalCovered==0,TEXT("seeking across unheard beginning does not grant listening coverage")))return false;
    F.AudioAction(TEXT("control"));if(!Check(F.AudioAction(TEXT("play")),TEXT("actual independent control playback starts")))return false;Go(607);return true;
   }
   if(Stage==607)
   {
    if(F.AudioPreparing()){if(!(F.AudioPosition()==0&&J->ControlCovered==0)){Check(false,TEXT("tape readiness advanced cursor or unheard coverage"));return false;}LoadingSeen=Stage;return true;}
    if(LoadingChecked!=Stage){if(!Check(LoadingSeen==Stage,TEXT("observed tape readiness held cursor and unheard coverage throughout preparation")))return false;LoadingChecked=Stage;}
    if(!F.AudioPlaying()&&!F.AudioPreparing()&&F.AudioPosition()<8)return Finish(false,TEXT("control playback stopped early: ")+F.FeedbackText()+TEXT(" / ")+F.AudioDisplay());
    if(F.AudioPosition()<8||S47J::Num(F.CaptureSoundState(),TEXT("tapeRendered"))<8*M->Audio->Ctx->SampleRate)return true;
    if(!Check(J->ControlCovered>=8,TEXT("complete actual control listening retains existing coverage rule")))return false;
    Evidence.Add(MakeShared<FJsonValueObject>(F.CaptureSoundState()));F.AudioAction(TEXT("original"));if(!Check(F.AudioAction(TEXT("play")),TEXT("original playback restarts at zero after prior seek")))return false;Go(608);return true;
   }
   if(Stage==608)
   {
    if(F.AudioPreparing()){if(!(F.AudioPosition()==0&&J->OriginalCovered==0)){Check(false,TEXT("tape readiness advanced cursor or unheard coverage"));return false;}LoadingSeen=Stage;return true;}
    if(LoadingChecked!=Stage){if(!Check(LoadingSeen==Stage,TEXT("observed tape readiness held cursor and unheard coverage throughout preparation")))return false;LoadingChecked=Stage;}
    if(!F.AudioPlaying()&&!F.AudioPreparing()&&F.AudioPosition()<Secs())return Finish(false,TEXT("original playback stopped early: ")+F.FeedbackText()+TEXT(" / ")+F.AudioDisplay());
    if(F.AudioPosition()<Secs()||S47J::Num(F.CaptureSoundState(),TEXT("tapeRendered"))<Secs()*M->Audio->Ctx->SampleRate)return true;
    if(!Check(J->OriginalCovered>=Secs()&&J->ControlCovered>=8&&J->TraceTicks==Ticks&&J->OriginalPage==Document,TEXT("full actual playback keeps all evidence positions and original bytes")))return false;
    Evidence.Add(MakeShared<FJsonValueObject>(F.CaptureSoundState()));
    S47J::Set(Base,TEXT("captureOriginal"),J->CaptureOriginal.Save());S47J::Set(Base,TEXT("captureControl"),J->CaptureControl.Save());
    S47J::Set(Base,TEXT("captureDocumentHash"),Hash(J->OriginalPage));S47J::Set(Base,TEXT("captureStamp"),J->OriginalStamp);S47J::Set(Base,TEXT("captureTicks"),J->TraceTicks);
    S47J::Set(Base,TEXT("captureOriginalCovered"),J->OriginalCovered);S47J::Set(Base,TEXT("captureControlCovered"),J->ControlCovered);
    if(!CaptureRetained()||!EventRetained(true)||!Check(Cash()==S47J::Num(Base,TEXT("cashAfter"))&&!F.AudioPlaying(),TEXT("capture/listening grants no payment and transport has stopped before normal save")))return false;
    SaveMenu();return true;
   }
    return !Done;
   }
   switch(Stage)
   {
    case 5:if(!Check(F.bMailboxStart&&F.bStationLocked,TEXT("a new game starts at the box at the road with the station locked")))return false;Snap(TEXT("02-postkasse"));if(!Use(TEXT("ff:mail:box")))return false;Go(6);break;
    case 6:if(!Check(!F.bStationLocked,TEXT("the keys came out of the mailbox with Ward's letter")))return false;Snap(TEXT("02b-postkasse-noekler"));Go(7);break;
    case 7:if(Age-At<1.2)return true;if(!Place(TEXT("opsTerminal"),FVector(1,0,0)))return false;Go(10);break;
    case 10:if(!Use(TEXT("opsTerminal")))return false;Go(101);break;
    case 101:Snap(TEXT("03-ops-forside"));Go(11);break;
    case 11:if(!Click(TEXT("DAILY WORK")))return false;Go(12);break;
    case 12:if(!Click(TEXT("Accept this job and start the shift"))||!Place(TEXT("crtRight")))return false;Go(13);break;
    case 13:if(!Use(TEXT("crtRight")))return false;Go(131);break;
    case 131:Snap(TEXT("04-tracking"));Go(14);break;
    case 14:if(FParse::Param(FCommandLine::Get(),TEXT("S47JourneyTrackingDrag"))){if(!DragMarker())return true;}else Main->Freeform->AimAtSource();if(!Enabled(TEXT("POINT ARRAY")))return true;/* A button's state follows on the next frame. */if(!Click(TEXT("POINT ARRAY"))||!Place(TEXT("crtCenter")))return false;Go(15);break;
    case 15:if(!Use(TEXT("crtCenter")))return false;Go(151);break;
    case 151:Snap(TEXT("05-receiver"));Go(16);break;
    case 16:if(!F.AcquireSky())return true;Go(161);break; // RX-ACQUIRE-SKY-20261113: the fix once the array has settled (FS47FreeformSession::AcquireSky); the page goes over to TUNE by itself
    case 161:if(Tune())Go(17);break;
    case 17:if(!Enabled(TEXT("START RECORDING")))return true;if(!Click(TEXT("START RECORDING")))return false;M->UI->Close(true);Go(18);break;
    case 18:if(!F.CurrentJob()||F.CurrentJob()->Stage!=FS47FreeformSession::EJobStage::Chart||F.PrinterProgress()<1)return true;if(!Place(TEXT("printer")))return false;Go(19);break;
    case 19:if(!Use(TEXT("printer")))return false;Go(20);break;
    case 20:
     if(!Check(F.CurrentJob()&&F.CurrentJob()->Stage==FS47FreeformSession::EJobStage::Recorded&&!F.CurrentJob()->OriginalPage.IsEmpty(),TEXT("real recording and printer produce original")))return false;
     S47J::Set(Base,TEXT("originalHash"),Hash(F.CurrentJob()->OriginalPage));S47J::Set(Base,TEXT("stamp"),F.CurrentJob()->OriginalStamp);if(!Place(TEXT("opsTerminal"),FVector(1,0,0)))return false;Go(21);break;
    case 21:if(!Use(TEXT("opsTerminal")))return false;Go(22);break;
    case 22:if(!Click(TEXT("DAILY WORK")))return false;Go(23);break;
    case 23:{int32 Pay=-1;if(!ClickPrefix(TEXT("Register routine result / $"),Pay))return false;if(!Check(Pay==20,FString::Printf(TEXT("the training card still pays $20 (ECON-R3: desk cards $8, the training card $20); OPS offers $%d"),Pay)))return false;Go(24);break;}
    case 24:if(!Check(!F.InTutorial()&&F.Budget()+F.StandbyPaid()==S47J::Num(Base,TEXT("cash"))+20,TEXT("earned routine payment exactly once"))||!Place(TEXT("fieldCamera"),FVector(-1.3,0,0)))return false;Go(25);break;
    case 25:if(!Use(TEXT("fieldCamera")))return false;if(M->Night->Album->Left()<=0){if(!Place(TEXT("ff:film"),FVector(-1.3,0,0)))return false;Go(250);}else Go(26);break;
    case 250:if(!Use(TEXT("ff:film")))return false;Go(26);break;
    case 26:
     if(!Check(M->FieldCamera->bHave&&M->Night->Album->Left()>0,TEXT("normal acquired camera has real film; no stock injected")))return false;
     M->UI->Close(true);M->Player->Place(0,1.5,0);Aim(FVector(0,1,-4));Go(27);break;
    case 27:
    {
     M->FieldCamera->Raise(true);M->FieldCamera->Sync();
     if(!Check(M->FieldCamera->PhotoLoc.Equals(M->Player->EyeUE(),.01)&&M->FieldCamera->PhotoRot.Equals(M->Player->GetActorRotation(),.01),TEXT("photo capture pose matches actual viewport walker after Sync")))return false;
     const FVector Eye=S47Three::ToThree(M->FieldCamera->PhotoLoc),Forward=S47Three::ToThree(M->FieldCamera->PhotoRot.Vector()).GetSafeNormal();
     const auto P=M->Night->Album->Expose();M->FieldCamera->Raise(false);M->UI->Viewfinder(false);
     // Album only stamps a valid Pose when its real FS47Snap.bRendered succeeds.
     // Expose returns FS47AlbumShot, which has no bRendered member of its own.
     if(!Check(!P.bUnavailable&&P.Url.StartsWith(TEXT("data:image/"))&&P.Pose.IsSet()&&P.Pose->Valid()&&P.Pose->Eye.Equals(Eye,.0001)&&P.Pose->Forward.Equals(Forward,.0001)&&P.Pose->Scene==M->Web->Area(),TEXT("render succeeded and photograph retains actual synced viewport pose; no fallback image")))return false;
     Photo=P.Id;S47J::Set(Base,TEXT("photo"),Photo);S47J::Set(Base,TEXT("photoHash"),Hash(P.Url));S47J::Set(Base,TEXT("film"),M->Night->Album->Left());
     // D45-20261110 (D45-17): the darkroom's switch by the door, flipped through the ordinary use ray before the bench.
     if(!Check(F.Darkroom&&!F.Darkroom->SafelightOn()&&!F.Darkroom->Block().IsEmpty(),TEXT("a new game's lab has white light and the bench waits for the safelight"))||!Place(FS47Darkroom::SwitchId,FVector(.9,0,0)))return false;Go(281);break;
    }
    case 281:if(!Use(FS47Darkroom::SwitchId))return false;Go(282);break;
    case 282:if(!Check(F.Darkroom->SafelightOn(),TEXT("actual safelight switch input turns the safelight on"))||!Place(TEXT("wetBench")))return false;Go(28);break;
    case 28:if(M->Web->IsDoorOpen(TEXT("labDoor")))return Finish(false,TEXT("lab door open: close through ordinary door input; harness will not force it"));if(!(FS47Darkroom::StepsForTest(TEXT("the normal journey")),Use(TEXT("wetBench"))))return false;Go(29);break;
    case 29:if(!Click(TEXT("LOAD SEALED FILM INTO TANK")))return false;Go(30);break;
    case 30:if(!Check(Shot()&&Shot()->LabStage==1&&F.Budget()+F.StandbyPaid()==S47J::Num(Base,TEXT("cash"))+20,TEXT("actual first lab action retained; no photo payment")))return false;SaveMenu();break;
    case 40:if(!Check(F.Darkroom&&F.Darkroom->SafelightOn(),TEXT("the safelight survives normal Continue"))||!(FS47Darkroom::StepsForTest(TEXT("the normal journey")),Use(TEXT("wetBench"))))return false;Go(41);break; // D45-20261110
    case 41:if(!Click(TEXT("TRANSFER CONTACT PRINT TO FIXER")))return false;Go(42);break;
    case 42:if(!Check(Shot()&&Shot()->LabStage==2,TEXT("actual fixer action completed"))||!Click(TEXT("COLLECT AND EXAMINE PRINT")))return false;Go(43);break;
    case 43:if(!Check(Shot()&&Shot()->IsDeveloped()&&F.Budget()+F.StandbyPaid()==S47J::Num(Base,TEXT("cash"))+20,TEXT("same developed ordinary photo grants no payment")))return false;M->UI->Close(true);
     // JOURNEY-GARAGE-20261117: a new game's Jeep is shut in the east wing's garage (US47Flow::StartGame); the door goes up from its
     // inside push-button station, as a player raises it, before the truck sets off.
     if(M->EastWing&&M->EastWing->Built()&&M->World->TruckAt==TEXT("saro")&&M->EastWing->GarageShut()){if(!Place(TEXT("eastwing:garage-door-in"),FVector(-.6,0,-1.2)))return false;Go(4301);break;}
     Depart(true);Go(44);break;
    case 4301:if(!Use(TEXT("eastwing:garage-door-in")))return false;Go(4302);break;
    case 4302: // the motor takes 4.5 s, the hand chain (no power) 9 s
     if(M->EastWing->GarageShut()||Age-At<10){if(Age-At>25)return Finish(false,TEXT("the garage door did not go up from its inside station"));return true;}
     M->UI->Close(true);Depart(true);Go(44);break;
    case 44:if(!Travel(TEXT("diner")))return true;if(!AS47Props::IsDoorOpen(TEXT("gasDoor"))){if(!Place(TEXT("town:gasDoor"),FVector(0,0,-1)))return false;Go(440);}else Go(441);break;
    case 440:if(!Use(TEXT("town:gasDoor")))return false;Go(441);break;
    case 441:if(!Check(AS47Props::IsDoorOpen(TEXT("gasDoor")),TEXT("actual shop door opened before interior placement")))return false;M->Player->Place(7981.8,2068.8,0);Aim(W.InteractionPoint(TEXT("ff:shop")));Go(45);break;
    case 45:if(!Check(W.ShopOpen(),TEXT("shop actually open at natural clock"))||!Use(TEXT("ff:shop")))return false;Go(46);break;
    case 46:case 47:case 48:
    {
     const FString Shelf=Stage==47?TEXT("ff:shelf:relay"):TEXT("ff:shelf:fuse");
     if(!Place(Shelf,FVector(0,0,-1)))return false;
     Go(Stage+500);break;
    }
    case 546:case 547:case 548:
    {
     const FString Shelf=Stage==547?TEXT("ff:shelf:relay"):TEXT("ff:shelf:fuse");
     if(!Use(Shelf))return false;
     M->UI->Close(true);M->Player->Place(7981.8,2068.8,0);Aim(W.InteractionPoint(TEXT("ff:shop")));
     Go(Stage+100);break;
    }
    case 646:case 647:case 648:
     if(!Use(TEXT("ff:shop")))return false;
     Go(Stage+400);break;
    case 1046:case 1047:case 1048:
     if(!Click(Stage==1047?TEXT("drive relay / $25"):TEXT("control fuse / $5")))return false;
     Go(Stage-999);break;
    case 49:if(!Check(W.ParcelStage()==1&&W.ParcelContents().Num()==2&&W.ParcelContents().FindRef(TEXT("fuse"))==2&&W.ParcelContents().FindRef(TEXT("relay"))==1&&F.Budget()+F.StandbyPaid()==S47J::Num(Base,TEXT("cash"))-15&&F.InventoryCount(TEXT("fuse"))==S47J::Int(Base,TEXT("fuse"))&&F.InventoryCount(TEXT("relay"))==S47J::Int(Base,TEXT("relay")),TEXT("one paid untouched counter parcel; exact charge, no premature stock")))return false;Go(50);break;
    // SAVE-SARO-20261108: the log is filed at the station only. Save Case at the counter is refused, as a player finds it; the basket stays
    // paid at the counter, the truck goes back, and the phase is saved inside SARO. Phase three drives out again for the parcel.
    case 50:M->UI->Close(true);SaveAt=S47Saves::NowMs();S47Keys::TestPresses(TEXT("Escape,Wait,Down,Enter"),.5f);Go(51);break;
    case 51:
     if(Age-At<3||(!VisibleText(S47SaroSave::StationOnly())&&Age-At<6))return true;
     if(!Check(VisibleText(S47SaroSave::StationOnly())&&!M->Flow->ManualSaveBlock().IsEmpty(),TEXT("ordinary Save Case away from SARO says the log is filed at the station")))return false;
     S47Keys::TestPresses(TEXT("Enter"),.5f);Go(52);break;
    case 52:
    {
     if(Age-At<2)return true;
     const bool Wrote=M->Flow->Saves.List(1).ContainsByPredicate([this](const FS47SaveMeta& S){return S.Kind==TEXT("manual")&&S.SavedAt>=SaveAt;});
     if(!Check(!Wrote&&VisibleText(S47SaroSave::StationOnly()),TEXT("ENTER away from SARO writes no manual save and keeps the explanation")))return false;
     S47Keys::TestPresses(TEXT("Escape,Wait,Escape"),.5f);Go(53);break;
    }
    case 53:if(M->bPausedByMenu||M->ModalOpen()){if(Age-At>8)return Finish(false,TEXT("menus stay open after the refused save"));return true;}Depart(false);Go(54);break;
    case 54:if(!Travel(TEXT("saro")))return true;if(!Place(TEXT("opsTerminal"),FVector(1,0,0)))return false;Go(55);break;
    case 55:if(!Check(S47SaroSave::InStation(M)&&M->Flow->ManualSaveBlock().IsEmpty()&&W.ParcelStage()==1,TEXT("back inside SARO the log can be filed; the paid basket still waits at the counter")))return false;SaveMenu();break;
    case 56:if(!Check(W.ParcelStage()==1&&W.ParcelContents().FindRef(TEXT("fuse"))==2&&W.ParcelContents().FindRef(TEXT("relay"))==1,TEXT("normal Continue at SARO retains the paid basket left at the counter")))return false;M->UI->Close(true);Depart(true);Go(57);break;
    case 57:if(!Travel(TEXT("diner")))return true;if(!AS47Props::IsDoorOpen(TEXT("gasDoor"))){if(!Place(TEXT("town:gasDoor"),FVector(0,0,-1)))return false;Go(570);}else Go(60);break;
    case 570:if(!Use(TEXT("town:gasDoor")))return false;Go(571);break;
    case 571:if(!Check(AS47Props::IsDoorOpen(TEXT("gasDoor")),TEXT("actual shop door opened again before the counter")))return false;Go(60);break;
    case 60:if(!Check(W.ParcelStage()==1&&W.ParcelContents().FindRef(TEXT("fuse"))==2&&W.ParcelContents().FindRef(TEXT("relay"))==1&&F.Budget()+F.StandbyPaid()==S47J::Num(Base,TEXT("cash"))-15,TEXT("normal Continue retains paid counter basket")))return false;M->UI->Close(true);M->Player->Place(S47OneStation::Wants(S47OneStation::EPart::Fixtures)?7981.0:7981.8,2068.8,0);Aim(W.InteractionPoint(TEXT("ff:parcel")));Go(61);break;
    case 61:if(!Use(TEXT("ff:parcel"))||!Place(TEXT("ff:cargo"),FVector(1.4,0,0)))return false;Go(62);break;
    case 62:
    {
     if(!Use(TEXT("ff:cargo"))||!Check(W.ParcelStage()==3,TEXT("actual cargo action loads paid package")))return false;
     const FVector Truck=M->World->ServicePosition();const double H=M->World->ServiceHeading();
     const FVector Front=Truck+FVector(-FMath::Sin(H),.9,-FMath::Cos(H)),Stand=Front+FVector(1.8*FMath::Cos(H),0,-1.8*FMath::Sin(H));
     M->Player->Place(Stand.X,Stand.Z,0);Aim(Front);Go(620);break;
    }
    case 620:if(!Check(M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE())==TEXT("dinerTruck"),TEXT("aiming at cab retains ordinary diner boarding while cargo is loaded")))return false;Depart(false);Go(63);break;
    case 63:if(!Travel(TEXT("saro")))return true;if(!Place(TEXT("ff:cargo"),FVector(1.4,0,0)))return false;Go(64);break;
    case 64:if(!Use(TEXT("ff:parcel"))||!Check(W.ParcelStage()==2,TEXT("actual loaded parcel pickup unloads the same cargo"))||!Place(TEXT("ff:delivery")))return false;Go(65);break;
    case 65:if(!Use(TEXT("ff:delivery")))return false;Go(66);break;
    case 66:
     if(!Check(W.ParcelStage()==0&&W.ParcelContents().IsEmpty()&&F.InventoryCount(TEXT("fuse"))==S47J::Int(Base,TEXT("fuse"))+2&&F.InventoryCount(TEXT("relay"))==S47J::Int(Base,TEXT("relay"))+1&&W.DeliveredParcels()==S47J::Int(Base,TEXT("delivered"))+1&&W.CargoDeliveries()==S47J::Int(Base,TEXT("cargo"))+1&&F.Budget()+F.StandbyPaid()==S47J::Num(Base,TEXT("cash"))-15,TEXT("actual transport and one delivery preserve exact economy"))||!Retained())return false;SaveMenu();break;
    // JOURNEY-FIX-20261117, phase 4: the evening's mission (S47MissionAlderete). It opens from 19:45 once the first shift is done; the
    // windmill's fix ($15 field pay), the Alderete barn's light photographed from the pasture fence, back in SARO the full report
    // ($25 outside the allowance), the barn original developed and registered at OPS (the claim's own amount). Explicit placement
    // as in S47MissionAldereteTest; no Force, no TestAdvance, no injected mission state.
    case 4500:
    {
     if(!Mis())return Finish(false,TEXT("no Alderete mission in this Freeform session"));
     if(!MisPhase().IsEmpty()){Go(4510);break;}
     // Before 19:45 the game's own wait at OPS, when it offers one (dusk on day 1 is 18:20); otherwise the clock runs on by itself.
     if(Hour()<19.75&&OpsWaits<2&&Age-At>2){++OpsWaits;if(!Place(TEXT("opsTerminal"),FVector(1,0,0)))return false;Go(4501);break;}
     if(FMath::Fmod(Age,30.)<Dt)UE_LOG(LogTemp,Display,TEXT("S47 normal journey: waiting for the mission, clock %.2f h, tutorial %d"),Hour(),F.InTutorial()?1:0);
     if(Age-At>590)return Finish(false,FString::Printf(TEXT("the Alderete mission did not open by itself (clock %.2f h, tutorial %d)"),Hour(),F.InTutorial()?1:0));
     return true;
    }
    case 4501:if(!Use(TEXT("opsTerminal")))return false;Go(4502);break;
    case 4502:
     if(HasPrefix(TEXT("Wait until dusk"))){int32 Unused=-1;if(!ClickPrefix(TEXT("Wait until dusk"),Unused))return false;Go(4503);break;}
     UE_LOG(LogTemp,Display,TEXT("S47 normal journey: OPS offers no wait to dusk at %.2f h; the clock runs on"),Hour());M->UI->Close(true);Go(4500);break;
    case 4503:if(!Click(TEXT("Wait until the stated time")))return false;M->UI->Close(true);Go(4500);break;
    case 4510:
    {
     const auto Rows=F.Director->MissionRows();
     if(!Check(MisPhase()==TEXT("signal")&&Rows.Num()>=1&&Rows[0].Key.Contains(TEXT("Baca windmill")),TEXT("the evening opens the mission at SARO: NOW/TONIGHT row toward the Baca windmill")))return false;
     Place(TEXT("opsTerminal"),FVector(1,0,0));M->UI->Close(true);Go(4511);break;
    }
    case 4511:
    {
     if(Age-At<1.5)return true;Snap(TEXT("06-tonight-now"));
     double X=0,Z=0;if(!F.Places||!F.Places->Spot(TEXT("windmill"),X,Z)){const FS47Places::FDef* D=FS47Places::Def(TEXT("windmill"));if(!Check(D!=nullptr,TEXT("the windmill is a place")))return false;X=D->X;Z=D->Z;}
     PutAt(Ground(X+12,Z+6));AimRoad(Ground(X,Z)+FVector(0,6,0));Go(4512);break;
    }
    case 4512:
     if(Age-At>=2&&Age-At<2+Dt*1.5)Snap(TEXT("07-vindmolle"));
     if(MisPhase()!=TEXT("farm")){if(Age-At>60)return Finish(false,TEXT("no fix at the windmill within a minute: ")+Mis()->Status());return true;}
     {
      const auto* E=Mis()->State().Find(TEXT("followup"));
      UE_LOG(LogTemp,Display,TEXT("S47 normal journey: windmill fix paid $%.0f"),Cash()-MissionCash);
      if(!Check(E&&E->Kind==TEXT("field")&&Cash()==MissionCash+15,FString::Printf(TEXT("the field fix at the windmill pays $15 field pay (paid $%.0f)"),Cash()-MissionCash)))return false;
     }
     Snap(TEXT("07b-vindmolle-fix"));PutAt(FS47Missions::Vantage(0));AimRoad(FS47Missions::Light(0,1));Go(4520);break;
    case 4520:
     if(Mis()->State().Active!=TEXT("barn")){if(Age-At>30)return Finish(false,TEXT("the barn's light did not start from the pasture fence: ")+Mis()->Status());return true;}
     Go(4521);break;
    case 4521:
    {
     if(Mis()->Series()<1||Mis()->LightShow()<.9){if(Age-At>45)return Finish(false,TEXT("the barn's light never came up full: ")+Mis()->Status());return true;}
     if(!Check(M->FieldCamera->bHave&&M->Night->Album->Left()>0,TEXT("owned camera with film at the barn")))return false;
     M->FieldCamera->Raise(true);M->FieldCamera->Sync();const auto P=M->Night->Album->Expose();M->FieldCamera->Raise(false);M->UI->Viewfinder(false);
     const auto* E=Mis()->State().Find(TEXT("photo"));
     if(!Check(!P.bUnavailable&&P.Url.StartsWith(TEXT("data:image/"))&&P.Pose.IsSet()&&P.Pose->Valid()&&E&&E->PhotoId==P.Id,TEXT("a rendered photograph of the barn's light, taken as the mission's evidence")))return false;
     const auto* C=F.Director->PhotoClaims().FindByPredicate([&](const auto& X){return X.PhotoId==P.Id;});
     S47J::Set(Base,TEXT("eventPhoto"),P.Id);S47J::Set(Base,TEXT("eventHash"),Hash(P.Url));S47J::Set(Base,TEXT("eventClock"),P.Clock);S47J::Set(Base,TEXT("eventClaim"),C?C->Id:FString(FS47Missions::ClaimId()));
     Snap(TEXT("08-laave"));Go(4522);break;
    }
    case 4522:
     if(!Mis()->State().Active.IsEmpty()||MisPhase()!=TEXT("report")){if(Age-At>70)return Finish(false,TEXT("the barn's series did not end in the report phase: ")+Mis()->Status());return true;}
     {const FS47Area R=M->Web->Rect(TEXT("room.bounds"));M->UI->Close(true);M->Player->TestMove.Reset();M->Player->Place((R.MinX+R.MaxX)*.5,(R.MinZ+R.MaxZ)*.5,0);}
     Go(4523);break;
    case 4523:
     if(Mis()->State().ReportLevel<2){if(Age-At>20)return Finish(false,TEXT("back in SARO the full report was not filed: ")+Mis()->Status());return true;}
     UE_LOG(LogTemp,Display,TEXT("S47 normal journey: mission paid $%.0f so far (fix + report)"),Cash()-MissionCash);
     if(!Check(MisPhase()==TEXT("done")&&F.HasFinding(TEXT("alderete-report"))&&Cash()==MissionCash+15+FS47FreeformSession::AldereteReportPay,FString::Printf(TEXT("the full report pays $%d outside the allowance (mission so far $%.0f)"),FS47FreeformSession::AldereteReportPay,Cash()-MissionCash)))return false;
     Go(4524);break;
    case 4524:if(Age-At<1)return true;Snap(TEXT("09-lonnstoast"));if(F.Darkroom&&!F.Darkroom->SafelightOn()){if(!Place(FS47Darkroom::SwitchId,FVector(.9,0,0)))return false;Go(4530);}else{if(!Place(TEXT("wetBench")))return false;Go(4532);}break;
    case 4530:if(!Use(FS47Darkroom::SwitchId))return false;Go(4531);break;
    case 4531:if(!Check(F.Darkroom->SafelightOn(),TEXT("actual safelight switch input before the barn print"))||!Place(TEXT("wetBench")))return false;Go(4532);break;
    case 4532:if(!Check(!M->Web->IsDoorOpen(TEXT("labDoor")),TEXT("lab door must already be closed; no forced door state"))||!(FS47Darkroom::StepsForTest(TEXT("the normal journey")),Use(TEXT("wetBench"))))return false;Go(4533);break;
    case 4533:if(!Click(TEXT("LOAD SEALED FILM INTO TANK")))return false;Go(4534);break;
    case 4534:if(!Check(EventShot()&&EventShot()->LabStage==1,TEXT("barn film processed"))||!Click(TEXT("TRANSFER CONTACT PRINT TO FIXER")))return false;Go(4535);break;
    case 4535:if(!Check(EventShot()&&EventShot()->LabStage==2,TEXT("barn print fixed"))||!Click(TEXT("COLLECT AND EXAMINE PRINT")))return false;Go(4536);break;
    case 4536:if(!Check(EventShot()&&EventShot()->IsDeveloped(),TEXT("barn original developed"))||!Place(TEXT("opsTerminal"),FVector(1,0,0)))return false;Go(4540);break;
    case 4540:if(!Use(TEXT("opsTerminal")))return false;Go(4541);break;
    case 4541:if(!Click(TEXT("PHOTOGRAPHS")))return false;Go(4542);break;
    case 4542:{const double Before=Cash();int32 Reward=-1;if(!ClickPrefix(TEXT("REGISTER / $"),Reward))return false;S47J::Set(Base,TEXT("eventReward"),Reward);S47J::Set(Base,TEXT("cashBeforePhoto"),Before);Go(4543);break;}
    case 4543:
    {
     const double Paid=Cash()-S47J::Num(Base,TEXT("cashBeforePhoto"));const int32 Reward=S47J::Int(Base,TEXT("eventReward"));
     UE_LOG(LogTemp,Display,TEXT("S47 normal journey: barn photograph registered: label $%d, paid $%.0f (first of its kind / close work may add outside the allowance)"),Reward,Paid);
     auto E=S47J::New();S47J::Set(E,TEXT("barnPhotoLabel"),Reward);S47J::Set(E,TEXT("barnPhotoPaid"),Paid);S47J::Set(E,TEXT("missionPaid"),Cash()-MissionCash);Evidence.Add(MakeShared<FJsonValueObject>(E));
     if(!EventRetained(true)||!Check(Reward>0&&Paid>=Reward&&!HasPrefix(TEXT("REGISTER / $"))&&!HasPrefix(TEXT("Register photograph / $")),TEXT("OPS registers the barn original once and pays at least the stated amount")))return false;
     Snap(TEXT("09b-foto-betalt"));SaveMenu();break;
    }
    // Phase 5: the registered original stays paid after a restart, rest until morning, the morning sheet at 08:00, night 2's day.
    case 4600:if(!Use(TEXT("opsTerminal")))return false;Go(4601);break;
    case 4601:if(!Click(TEXT("PHOTOGRAPHS")))return false;Go(4602);break;
    case 4602:
     // The frame read on the film record is the newest when nothing is due: the barn original. Its banner reads its state
     // (S47Freeform.cpp OpenPhotos: "REGISTERED / ALLOWANCE PAID"); a paid claim has no line on the allowance desk any more
     // (only a dusk orb's keeps "ORIGINAL REGISTERED"), and no REGISTER key is offered beside the picture.
     if(!EventRetained(true)||!Check(Cash()==S47J::Num(Base,TEXT("cashAfter"))&&VisibleText(TEXT("REGISTERED / ALLOWANCE PAID"))&&!HasPrefix(TEXT("REGISTER / $"))&&!HasPrefix(TEXT("Register photograph / $")),TEXT("reopened OPS keeps the barn original paid and offers no second payment after a restart")))return false;
     if(!Place(TEXT("opsTerminal"),FVector(1,0,0)))return false;Go(4603);break;
    case 4603:if(!Use(TEXT("opsTerminal")))return false;Go(4604);break;
    case 4604:if(!Click(TEXT("REST UNTIL MORNING")))return false;Go(4605);break;
    // JOURNEY-REST-DAY-20261118: the day is read before the click. WaitUntil moves the clock inside the click, so a day read after it
    // was already the new one: the 08:00 check then failed, the journey rested again through the whole day and phase 6 ran a day late.
    case 4605:if(RestTries==0)S47J::Set(Base,TEXT("dayBeforeRest"),F.Day());if(!Click(TEXT("Wait until the stated time")))return false;Go(4606);break;
    case 4606:
     if(!(F.Day()>S47J::Int(Base,TEXT("dayBeforeRest"))&&FMath::Fmod(F.Clock(),86400.)>=8*3600.))
     {
      if(Age-At<=30)return true;
      // A rest the night breaks (a stir, the 02:00 floor, something at the window) is a normal night: rest again from OPS, up to three
      // times. A rest OPS refuses says why in its feedback, and that ends the run.
      if(++RestTries>3)return Finish(false,FString::Printf(TEXT("rest did not reach the morning after %d rests (day %d, %.2f h); OPS: %s"),RestTries-1,F.Day(),Hour(),*F.FeedbackText()));
      UE_LOG(LogTemp,Display,TEXT("S47 normal journey: rest %d ended at day %d %.2f h (%s); resting again"),RestTries,F.Day(),Hour(),*F.FeedbackText());
      M->UI->Close(true);if(!Place(TEXT("opsTerminal"),FVector(1,0,0)))return false;Go(4603);break;
     }
     if(Age-At<1.5)return true;M->UI->Close(true);Snap(TEXT("10-morgenark"));
     if(!Check(F.HasFinding(TEXT("morning-sheet-1"))&&Cash()>=S47J::Num(Base,TEXT("cashAfter")),TEXT("08:00 brings night 1's morning sheet into the notebook; day 2 (night 2) begins")))return false;
     Go(4607);break;
    case 4607:if(Age-At<1)return true;if(!Place(TEXT("opsTerminal"),FVector(1,0,0)))return false;SaveMenu();break;
    // Phase 6 runs on day 2 (phase 5 rested to 08:00). The untaken day-1 cards lapsed at 08:00 (FS47FreeformSession::LapseUntakenCards)
    // and every day-2 card is the evening's (EveningGated): as a player, the operator waits at OPS until today's card is up, then works it.
    case 600:
    {
     // New games start worn (twelve of twenty-seven); a normal day's fault may take a few more off, never down to under eight.
     const int32 Dishes=F.AvailableDishCount();
     if(!Check(F.Field->ArrayWear().bActive&&Dishes>=8&&Dishes<=12,FString::Printf(TEXT("new game still on its worn array: 8 to 12 of twenty-seven up (a day's fault may take a few; %d up)"),Dishes)))return false;
     // JOURNEY-FAULT-FIXTURE-20261118: the seed is a new game's own, so about one day in three has an ordinary service fault between 10 and 16,
     // and OPS's wait to the evening card goes through it. The capture below needs the whole array, so today's fault is held off here as a
     // declared fixture, by the game's own "relay caught in time" (SkipFaultToday, as the field round does): no repair, part or result added.
     // A fault already open this morning is the game's and still fails the run.
     if(!Check(!F.Field->HasArrayFault()&&!F.PowerFault(),TEXT("no service or power fault open at the start of the day")))return false;
     F.Field->SkipFaultToday();UE_LOG(LogTemp,Display,TEXT("S47 normal journey: day %d's ordinary service fault held off (declared fixture)"),F.Day());
     const int32 Index=CaptureIndex();
     if(!Check(F.Jobs().IsValidIndex(Index),FString::Printf(TEXT("an untouched card of today (day %d) to capture: %s"),F.Day(),*CardList())))return false;
     CaptureJob=F.Jobs()[Index].Id;S47J::Set(Base,TEXT("captureJob"),CaptureJob);S47J::Set(Base,TEXT("captureSeconds"),F.Jobs()[Index].Card.Seconds);
     UE_LOG(LogTemp,Display,TEXT("S47 normal journey: capture card %s (source %d, slot %d, %.0f s)"),*CaptureJob,F.Jobs()[Index].Source,F.Jobs()[Index].Slot,F.Jobs()[Index].Card.Seconds);
     Waits=0;Go(6001);break;
    }
    case 6001:
    {
     const auto* J=CaptureCard();if(!J)return Finish(false,TEXT("the capture card is gone before its window"));
     if(Waits>0&&Age-At<3)return true; // the wait's own fade
     if(!F.EveningGated(*J)){Go(6005);break;}
     if(!Check(++Waits<=12,FString::Printf(TEXT("the capture card %s is still not up after twelve ordinary waits at OPS (%.2f h now; OPS next names %s)"),*CaptureJob,Hour(),*NextCardName())))return false;
     if(!Place(TEXT("opsTerminal"),FVector(1,0,0)))return false;Go(6002);break;
    }
    case 6002:if(!Use(TEXT("opsTerminal")))return false;Go(6003);break;
    case 6003:
    {
     // OPS's own key for the soonest card still to come (S47Freeform.cpp OpenOperations: "Wait until <source> is up at <time> / ...")
     double Up=0;const auto* Soon=F.NextEveningCard(Up);
     if(!Check(Soon&&FS47Observing::Runs().IsValidIndex(Soon->Source),TEXT("OPS names the next evening card and its time")))return false;
     int32 Unused=-1;if(!ClickPrefix(FString::Printf(TEXT("Wait until %s is up at"),FS47Observing::Runs()[Soon->Source].Source),Unused))return false;Go(6004);break;
    }
    case 6004:if(!Click(TEXT("Wait until the stated time")))return false;M->UI->Close(true);Go(6001);break;
    case 6005:
    {
     F.Field->RestoreWholeArrayFixture(); // audio capture needs full rate: the whole array is a declared fixture here
     if(!CaptureHealth())return false;
     const int32 Index=F.Jobs().IndexOfByPredicate([this](const auto& J){return J.Id==CaptureJob;});
     if(!Check(F.Jobs().IsValidIndex(Index)&&(F.Jobs()[Index].Stage==FS47FreeformSession::EJobStage::New||F.Jobs()[Index].Stage==FS47FreeformSession::EJobStage::Pointed)&&F.Jobs()[Index].Elapsed==0&&!F.Jobs()[Index].CaptureOriginal.Enabled(),TEXT("existing untouched card of today, now up; no job creation, reset or injected capture")))return false;
     const int32 Count=F.Jobs().Num();
     M->UI->Close(true);if(!Check(F.SelectJob(Index),TEXT("explicit selection of today's existing card")))return false;
     F.SetAnomaly(true);if(!Check(F.Jobs().Num()==Count&&F.CurrentJob()&&F.CurrentJob()->Id==CaptureJob,TEXT("explicit discrepancy fixture changes no job identity/count or acquired data")))return false;
     const auto* P=F.ConsoleProfile();if(!Check(P!=nullptr&&F.CurrentJob()->bGenerated&&F.CurrentJob()->Card.Seconds==Secs(),FString::Printf(TEXT("actual existing %.0f s card profile"),Secs())))return false;
     M->Story->Rx.Frequency=P->F;M->Story->Rx.Gain=P->Gain[0];M->Story->Rx.Bandwidth=P->Bw[0];M->Player->Place(0,-2.15,0);
     if(!Check(F.PointSelected(),TEXT("production pointing command accepted")))return false;F.OpenReceiver();Go(601);break;
    }
    case 700:
    {
     CaptureJob=S47J::Str(Base,TEXT("captureJob"));
     if(!CaptureHealth()||!CaptureRetained()||!Check(F.CurrentJob()&&F.CurrentJob()->Id==CaptureJob,TEXT("ordinary title Continue restores selected captured pulsar")))return false;
     if(!Check(F.AudioDesk&&F.AudioDesk->Ready(),TEXT("restored physical reel deck exists")))return false;
     // Different current dial settings cannot rewrite either retained recipe.
     const auto* P=F.ConsoleProfile();if(!Check(P!=nullptr,TEXT("restored real card profile")))return false;
     M->Story->Rx.Gain=P->Gain[1];M->Story->Rx.Bandwidth=P->Bw[1];
     M->UI->Close(true);const auto T=F.AudioDesk->InteractionPoint(TEXT("ff:audio:original"));M->Player->Place(T.X,T.Z-1.2,0);Go(701);break;
    }
    case 701:
     if(!Check(F.AudioDesk->ListeningPosition(),TEXT("actual deck listening area after process restart")))return false;
     F.OpenAudio();F.AudioAction(TEXT("original"));if(!Check(F.AudioAction(TEXT("play")),TEXT("normal retained original transport starts after process restart")))return false;Go(702);break;
    case 702:
    case 703:
    {
     if(F.AudioPreparing())return true;
     const double Duration=Stage==702?Secs():8.;
     if(!F.AudioPlaying()&&F.AudioPosition()<Duration)
     {
      // A frame over 100 ms pauses the tape by design and the game says to press PLAY; the retained recipe is untouched.
      // tapeRendered counts one uninterrupted pass, so the whole source starts over. Bounded, and on the record. Any other stop fails.
      const FString Why=F.AudioStopReason();
      if(Why.StartsWith(TEXT("timing"))&&++TapeRestarts<=2)
      {
       UE_LOG(LogTemp,Display,TEXT("S47 normal journey phase%d stage%d: tape restart %d after %s at %.3f"),Phase,Stage,TapeRestarts,*Why,F.AudioPosition());
       auto E=S47J::New();S47J::Set(E,TEXT("tapeRestart"),TapeRestarts);S47J::Set(E,TEXT("why"),Why);S47J::Set(E,TEXT("stage"),Stage);S47J::Set(E,TEXT("position"),F.AudioPosition());Evidence.Add(MakeShared<FJsonValueObject>(E));
       F.AudioAction(Stage==702?TEXT("original"):TEXT("control"));
       if(!Check(F.AudioAction(TEXT("play")),TEXT("retained transport restarts after a measured frame interruption")))return false;
       return true;
      }
      return Finish(false,TEXT("restored captured transport stopped before full original/control rendering: ")+(Why.IsEmpty()?FString(TEXT("no noted reason")):Why)+TEXT(" / ")+F.AudioDisplay()+TEXT(" / ")+F.FeedbackText());
     }
     // -S47JourneyHitch: one real 200 ms frame during the control, for the stop and the restart above.
     if(Stage==703&&!bHitchDone&&F.AudioPosition()>2&&FParse::Param(FCommandLine::Get(),TEXT("S47JourneyHitch"))){bHitchDone=true;FPlatformProcess::Sleep(.2f);}
     if(F.AudioPosition()<Duration||S47J::Num(F.CaptureSoundState(),TEXT("tapeRendered"))<Duration*M->Audio->Ctx->SampleRate)return true;
     Evidence.Add(MakeShared<FJsonValueObject>(F.CaptureSoundState()));
     if(!CaptureRetained())return false;
     if(Stage==702){F.AudioAction(TEXT("control"));if(!Check(F.AudioAction(TEXT("play")),TEXT("normal retained internal-control transport starts after process restart")))return false;Go(703);break;}
     if(!EventRetained(true)||!Check(Cash()==S47J::Num(Base,TEXT("cashAfter"))&&F.InventoryCount(TEXT("fuse"))==S47J::Int(Base,TEXT("fuse"))+2&&F.InventoryCount(TEXT("relay"))==S47J::Int(Base,TEXT("relay"))+1,TEXT("actual restarted playback preserves older photo/economy and delivered stock")))return false;
     S47J::Set(Base,TEXT("completedPhase"),7);if(!Check(FFileHelper::SaveStringToFile(S47J::Write(Base,true),*(Root/TEXT("journey.json"))),TEXT("final verification receipt written without an extra manual save")))return false;
     return Finish(true,TEXT("ordinary Save Case, separate process and exact title Continue preserve actual v3 original/control; both render through real transport again"));
    }
    case 890:
     if(Age-At<2.5)return true;
     S47Keys::TestPresses(Phase==4?TEXT("Left,Left,Enter"):(Phase==6?TEXT("Left,Left,Right,Right,Enter"):TEXT("Left,Left,Right,Enter")),.5f);Go(891);break;
    case 891:
     if(Age-At<3||(!VisibleText(FString::Printf(TEXT("Overwrite save %d?"),SaveSlot()+1))&&Age-At<6))return true;
     if(!Check(VisibleText(FString::Printf(TEXT("Overwrite save %d?"),SaveSlot()+1)),TEXT("normal dialog names explicitly selected occupied slot")))return false;S47Keys::TestPresses(TEXT("Enter"),.5f);Go(900);break;
    case 900:
    {
     if(Age-At<4)return true;TOptional<FS47SaveMeta> Saved;for(const auto& S:M->Flow->Saves.List(1))if(S.Kind==TEXT("manual")&&S.SavedAt>=SaveAt&&S.Slot==SaveSlot())Saved=S;
     if(!Saved){if(Age-At>15)return Finish(false,TEXT("manual Save Case UI did not create expected fresh slot"));return true;}
     const auto Disk=M->Flow->Saves.Load(Saved->Id);if(!Check(Disk&&S47J::Str(Disk,TEXT("sessionMode"))==TEXT("freeform")&&S47J::Num(S47J::Obj(Disk,TEXT("freeform")),TEXT("cash"))==F.Budget()&&M->Flow->Saves.Active()==1,TEXT("ordinary manual save read from real store with correct mode, active case and cash")))return false;
     for(const auto& Pair:PreservedSaves)
     {
      const auto Other=M->Flow->Saves.Load(Pair.Key);
      if(!Check(Other.IsValid(),TEXT("non-target manual save readable after overwrite: ")+Pair.Key)||!Check(Hash(S47J::Write(Other))==Pair.Value,TEXT("non-target manual save unchanged: ")+Pair.Key))return false;
     }
     S47J::Set(Base,TEXT("completedPhase"),Phase);S47J::Set(Base,TEXT("cashAfter"),Cash());S47J::Set(Base,TEXT("save"),Saved->Id);S47J::Set(Base,TEXT("saveAt"),Saved->SavedAt);FFileHelper::SaveStringToFile(S47J::Write(Base,true),*(Root/TEXT("journey.json")));
     FScreenshotRequest::RequestScreenshot(Root/FString::Printf(TEXT("phase-%d-save.png"),Phase),true,false);Go(901);break;
    }
    case 901:
    {
     TArray<uint8> Png;const FString File=Root/FString::Printf(TEXT("phase-%d-save.png"),Phase);
     const uint8 End[]={0x49,0x45,0x4e,0x44,0xae,0x42,0x60,0x82};
     const bool Written=FFileHelper::LoadFileToArray(Png,*File)&&Png.Num()>1024&&Png[0]==137&&FMemory::Memcmp(Png.GetData()+Png.Num()-8,End,8)==0;
     if(!Written){if(Age-At>15)return Finish(false,TEXT("save screenshot did not finish writing"));return true;}
     return Finish(true,TEXT("normal manual checkpoint reached; restart next phase in a new process"));
    }
   }
   return !Done;
  }
 };
}
void S47NormalJourney::Start(US47Main* M)
{
 if(!FParse::Param(FCommandLine::Get(),TEXT("S47NormalJourney")))return;static bool Started=false;if(Started)return;Started=true;
 FS47FreeformSession::JourneyLadder(); // LOOP-SIMPLE-20261124
 if(IConsoleVariable* Pa=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.PartsAtHand")))Pa->Set(0,ECVF_SetByCode); // PARTS-AT-HAND-20261124: the paid basket of fuses and a relay and its delivery walk the old supply steps (the parcel collected, carried, loaded, unpacked at GARAGE RECEIVING; parts from the pouch only); the new rule is in FS47FreeformWorld::PartsSelfTest
 if(IConsoleVariable* Sc=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.ui.ShopClear")))Sc->Set(0,ECVF_SetByCode); // SHOP-CLEAR-20261125: these journeys press the old counter's keys by their labels ("drive relay / $25"); the plain list is checked by S47ShopClear::SelfTest
 if(IConsoleVariable* N1=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.Night1")))N1->Set(0,ECVF_SetByCode); // NIGHT1-PACE-20261120 / FIRSTHOUR-20261122: disables both Night1 chores ($3 side pay) and FirstHour burst hold so Phases 1-4 walk the exact baseline cash & 19:45 Alderete windmill chain
 auto R=MakeShared<FRun>();R->Main=M;FParse::Value(FCommandLine::Get(),TEXT("S47JourneyPhase="),R->Phase);FParse::Value(FCommandLine::Get(),TEXT("UserDir="),R->User);
 const FString Dir=FPaths::ConvertRelativePathToFull(R->User);const FString Saved=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir());
 if(R->User.Contains(TEXT(".."))||!R->User.StartsWith(TEXT("/tmp/S47-normal-journey-"))||!FPaths::IsUnderDirectory(Saved,Dir)||R->Phase<1||R->Phase>7||!FParse::Param(FCommandLine::Get(),TEXT("S47Title"))||!FParse::Param(FCommandLine::Get(),TEXT("S47SmokeTest"))||FParse::Param(FCommandLine::Get(),TEXT("S47Freeform"))||FParse::Param(FCommandLine::Get(),TEXT("S47FreeformTest")))
 {R->Finish(false,TEXT("requires isolated normal-journey UserDir, title+smoke, phase1..7 and no developer Freeform flags"));return;}
 if(R->Phase>=6&&(!FParse::Param(FCommandLine::Get(),TEXT("S47JourneyCapture"))||FParse::Param(FCommandLine::Get(),TEXT("NoSound"))||FParse::Param(FCommandLine::Get(),TEXT("S47CaptureSoundTest")))){R->Finish(false,TEXT("capture phases require explicit S47JourneyCapture, real audio, and no parallel capture driver"));return;}
 R->Root=Saved/TEXT("NormalJourney");IFileManager::Get().MakeDirectory(*(R->Root/TEXT("shots")),true);
 if(R->Phase>1){FString Text;if(!FFileHelper::LoadFileToString(Text,*(R->Root/TEXT("journey.json")))||!(R->Base=S47J::Read(Text))||S47J::Int(R->Base,TEXT("completedPhase"))!=R->Phase-1){R->Finish(false,TEXT("previous process checkpoint receipt missing"));return;}}
 FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([R](float Dt){return R->Tick(Dt);}));
}
