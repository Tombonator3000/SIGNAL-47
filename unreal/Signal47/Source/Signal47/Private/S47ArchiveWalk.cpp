#include "S47ArchiveWalk.h"
#include "S47CalicheAccess.h"
#include "S47Walker.h"
#include "S47Three.h"
#include "S47Gamepad.h"
#include "S47GameStyle.h"
#include "S47LastBroadcastAudio.h"
#include "S47TownRemodel.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
bool bWalking = false;
const TCHAR* Radio = TEXT("radio");
constexpr int32 TapeCount = 3;
const TCHAR* Labels[] = {TEXT("COUNTY LINE CHECK"),TEXT("RETURN LOOP"),TEXT("WEATHER DESK")};
const TCHAR* Rhythms[] = {TEXT("short, short, long"),TEXT("long, short, short"),TEXT("short, long, short")};
const TCHAR* Doors[] = {TEXT("D1"),TEXT("D3"),TEXT("D4"),TEXT("D6")};

struct FStudioStation
{
 FName Id;
 const TCHAR* Label;
 FVector Stand, Face;
 FString Door;
 bool bExit = false;
};

class SArchiveWalk : public SCompoundWidget
{
public:
 SLATE_BEGIN_ARGS(SArchiveWalk) {}
  SLATE_ARGUMENT(AS47Walker*, Walker)
  SLATE_ARGUMENT(ACameraActor*, Camera)
  SLATE_ARGUMENT(TFunction<void(int32)>, Return)
  SLATE_ARGUMENT(TFunction<void(FName)>, AtStation)
  SLATE_ARGUMENT(TFunction<void(int32)>, HeardTape)
  SLATE_ARGUMENT(TFunction<FString()>, Objective)
  SLATE_ARGUMENT(TFunction<void()>, TickFloor)
  SLATE_ARGUMENT(TFunction<void()>, Exit)
 SLATE_END_ARGS()

 void Construct(const FArguments& Args)
 {
  Walker=Args._Walker; Camera=Args._Camera; Return=Args._Return; Exit=Args._Exit;
  AtStation=Args._AtStation; HeardTape=Args._HeardTape; Objective=Args._Objective; TickFloor=Args._TickFloor;
  bStudio=bool(AtStation);
  bReady=Walker.IsValid() && Walker->Web.IsValid() && Camera.IsValid() && S47TownRemodel::Point(Radio,TEXT("console"),Desk);
  if(bReady)
  {
   OldPos=Walker->Pos; OldMoveFrom=Walker->MoveFrom; OldFloor=Walker->FloorY; OldYaw=Walker->Yaw; OldPitch=Walker->Pitch;
   if(bStudio) SetUpStudio();
   else
   {
    SetUpTapes();
    for(const TCHAR* Door : Doors)
    {
     RememberDoor(Door);
     S47TownRemodel::SetDoor(Radio,Door,true);
    }
    Walker->FloorY=Desk.Y;
    Walker->Place(Desk.X,Desk.Z,0.);
    bActive=bWalking=true;
    S47TownRemodel::SetRadioArchiveReading(true);
    UE_LOG(LogTemp,Display,TEXT("DAC archive walk began"));
   }
  }
  ChildSlot[SNew(SOverlay)
   +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(16,0,16,22)
   [SNew(SBorder).BorderImage(S47Game::Box(S47Game::C(0x261b14,.94f))).Padding(FMargin(16,8))
    [SNew(SVerticalBox)
     +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).WrapTextAt(800).Justification(ETextJustify::Center)
      .Font(S47Game::Term(17)).ColorAndOpacity(S47Game::C(0xa5d6ba))
      .Visibility_Lambda([this]{return bStudio && Objective && !ConfirmExit ? EVisibility::HitTestInvisible : EVisibility::Collapsed;})
      .Text_Lambda([this]{return FText::FromString(Objective ? Objective() : FString());})]
     +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).WrapTextAt(800).Justification(ETextJustify::Center)
      .Font(S47Game::Term(19)).ColorAndOpacity(S47Game::C(0xffe6bd)).Text_Lambda([this]{return FText::FromString(Prompt());})]]]];
 }
 ~SArchiveWalk() { Finish(); }
 bool SupportsKeyboardFocus() const override { return true; }

 void Resume(bool bAllowArchive,bool bAllowShop)
 {
  if(Done) return;
  bActive=bWalking=true;
  bShopEnabled=bAllowShop;
  bArchiveEnabled=bAllowArchive;
  if(!bReady || !Walker.IsValid() || !Camera.IsValid()) return;
  if(bArchiveEnabled && !bTapesReady) SetUpTapes();
  if(!bArchiveEnabled && bTapesReady) ClearTapes();
  Yaw=Walker->Yaw; Pitch=Walker->Pitch;
  UpdateView();
  UE_LOG(LogTemp,Display,TEXT("DAC studio walk ready x=%.3f z=%.3f yaw=%.4f archive=%d shop=%d"),Walker->Pos.X,Walker->Pos.Z,Yaw,bArchiveEnabled,bShopEnabled);
 }

 void Suspend()
 {
  if(!bActive) return;
  bActive=bWalking=false;
  Keys.Reset();
  FSlateApplication::Get().ReleaseAllPointerCapture();
  if(bStudio) S47TownRemodel::SetRadioArchiveReading(false);
  if(Playing>=0)
  {
   UpdateTape();
   if(Playing>=0) InterruptTape();
  }
 }

 void Close() { Finish(); }

 void Tick(const FGeometry& G,double Now,float Dt) override
 {
  SCompoundWidget::Tick(G,Now,Dt);
  if(!bActive || Done || !bReady || !Walker.IsValid() || !Camera.IsValid()) return;
  static const bool BackgroundPadTest=FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) &&
   FParse::Param(FCommandLine::Get(),TEXT("S47GamepadBackgroundTest"));
  if(!HasKeyboardFocus() || (!FSlateApplication::Get().IsActive() && !BackgroundPadTest)) { Keys.Reset(); return; }
  if(TickFloor) TickFloor();
  if(!bActive || Done) return;
  const double Step=FMath::Min(double(Dt),.10);
  const FVector2D Stick=S47Gamepad::Look(Step,Walker->PadLookSpeed,Walker->bPadInvertY);
  Yaw+=Stick.X+((Keys.Contains(EKeys::Right)?1.:0.)-(Keys.Contains(EKeys::Left)?1.:0.))*Step*1.8;
  Pitch=FMath::Clamp(Pitch-Stick.Y,-1.1,1.1);
  FVector2D Axis=S47Gamepad::Move();
  Axis.X+=(Keys.Contains(EKeys::D)?1.:0.)-(Keys.Contains(EKeys::A)?1.:0.);
  Axis.Y+=(Keys.Contains(EKeys::S)?1.:0.)-((Keys.Contains(EKeys::W)||Keys.Contains(EKeys::Up))?1.:0.);
  if(Keys.Contains(EKeys::Down)) Axis.Y+=1.;
  Axis=Axis.GetClampedToMaxSize(1.);
  const double S=FMath::Sin(Yaw), C=FMath::Cos(Yaw);
  const FVector Old=Walker->Pos;
  const FVector Delta((Axis.X*C-Axis.Y*S)*Step*2.0,0,(Axis.X*S+Axis.Y*C)*Step*2.0);
  if(!Delta.IsNearlyZero())
  {
   const FVector P=Old+Delta;
   if(bStudio)
   {
    // The exterior door hands the same walker to the street session.
    const double DX=P.X-Front.X, DZ=P.Z-(Front.Z+5.);
    Walker->MoveBy(DX>-.045 && DX<11.77 ? Delta.X : 0.,FMath::Abs(DZ)<6.865 ? Delta.Z : 0.);
    Walker->SettleOnFloor();
   }
   else
   {
    const double DX=P.X-Desk.X,DZ=P.Z-Desk.Z;
    Walker->MoveBy(DX> -2.55 && DX<9.0 ? Delta.X : 0.,DZ> -7.7 && DZ<5.6 ? Delta.Z : 0.);
   }
   Distance+=FVector::Dist2D(FVector(Old.X,Old.Z,0),FVector(Walker->Pos.X,Walker->Pos.Z,0));
  }
  UpdateView();
  UpdateTape();
  if(FParse::Param(FCommandLine::Get(),TEXT("S47ArchiveWalkLog")) && Now>=LogAt)
  {
   UE_LOG(LogTemp,Display,TEXT("DAC walk x=%.3f z=%.3f yaw=%.4f"),Walker->Pos.X,Walker->Pos.Z,Yaw);
   LogAt=Now+.12;
  }
 }

 FReply OnKeyDown(const FGeometry&,const FKeyEvent& E) override
 {
  const FKey K=E.GetKey(); Keys.Add(K);
  if(E.IsRepeat()) return FReply::Handled();
  if(K==EKeys::E || K==EKeys::Enter || K==EKeys::Gamepad_FaceButton_Bottom) Use();
  if(K==EKeys::Escape || K==EKeys::Gamepad_FaceButton_Right)
  {
   if(ConfirmExit) { Finish(); if(Exit) Exit(); }
   else ConfirmExit=true;
  }
  return FReply::Handled();
 }
 FReply OnKeyUp(const FGeometry&,const FKeyEvent& E) override { Keys.Remove(E.GetKey());return FReply::Handled(); }
 void OnFocusLost(const FFocusEvent& E) override { Keys.Reset();SCompoundWidget::OnFocusLost(E); }
 FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent& E) override
 {
  if(E.GetEffectingButton()==EKeys::RightMouseButton) return FReply::Handled().CaptureMouse(SharedThis(this));
  if(E.GetEffectingButton()==EKeys::LeftMouseButton) Use();
  return FReply::Handled();
 }
 FReply OnMouseMove(const FGeometry&,const FPointerEvent& E) override
 {
  if(HasMouseCapture()) { Yaw+=E.GetCursorDelta().X*.003;Pitch=FMath::Clamp(Pitch-E.GetCursorDelta().Y*.003,-1.1,1.1); }
  return FReply::Handled();
 }
 FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent& E) override
 {
  return E.GetEffectingButton()==EKeys::RightMouseButton ? FReply::Handled().ReleaseMouseCapture() : FReply::Handled();
 }
private:
 TWeakObjectPtr<AS47Walker> Walker;
 TWeakObjectPtr<ACameraActor> Camera;
 TArray<TWeakObjectPtr<USceneComponent>> Props;
 TWeakObjectPtr<UStaticMeshComponent> Boxes[TapeCount];
 TFunction<void(int32)> Return;
 TFunction<void(FName)> AtStation;
 TFunction<void(int32)> HeardTape;
 TFunction<FString()> Objective;
 TFunction<void()> TickFloor;
 TFunction<void()> Exit;
 TMap<FString,bool> DoorStates;
 TArray<FStudioStation> Stations;
 FS47LastBroadcastAudio Deck;
 TSet<FKey> Keys;
 FVector Desk{},Bench{},BenchFace{},Shelf[TapeCount]{},ShelfFace[TapeCount]{},OldPos{},OldMoveFrom{},Front{};
 double OldFloor=0,OldYaw=0,OldPitch=0,Yaw=0,Pitch=-.06,Distance=0,Duration=0,LogAt=0;
 int32 Carry=INDEX_NONE,Heard=INDEX_NONE,Playing=INDEX_NONE;
 bool Done=false,ConfirmExit=false;
 bool bReady=false,bActive=false,bStudio=false,bArchiveEnabled=false,bShopEnabled=false,bTapesReady=false,bFrontWasOpen=false;

 void RememberDoor(const TCHAR* Door)
 {
  bool bOpen=false;
  if(S47TownRemodel::DoorOpen(Radio,Door,bOpen)) DoorStates.Add(Door,bOpen);
 }

 void AddStation(const TCHAR* Spot,FName Id,const TCHAR* Label)
 {
  FVector Stand,Face;
  if(S47TownRemodel::Point(Radio,Spot,Stand,&Face)) Stations.Add({Id,Label,Stand,Face,{},false});
 }

 void AddDoor(const TCHAR* Door,const TCHAR* Label,bool bExit=false)
 {
  FVector At;
  if(!S47TownRemodel::DoorMiddle(Radio,Door,At)) return;
  RememberDoor(Door);
  Stations.Add({bExit ? FName(TEXT("shop")) : NAME_None,Label,At,At,Door,bExit});
 }

 void SetUpStudio()
 {
  if(!S47TownRemodel::DoorMiddle(Radio,TEXT("E1"),Front)) { bReady=false; return; }
  bFrontWasOpen=S47CalicheAccess::IsOpen(TEXT("Radio"));
  AddStation(TEXT("console"),TEXT("console"),TEXT("Switchboard"));
  AddStation(TEXT("radio_deck"),TEXT("mixer"),TEXT("Turntable and faders"));
  AddStation(TEXT("reception_phone"),TEXT("phone"),TEXT("Reception telephone"));
  AddStation(TEXT("studio_phone"),TEXT("phone"),TEXT("Studio telephone"));
  AddStation(TEXT("log_desk"),TEXT("files"),TEXT("Document desk"));
  AddStation(TEXT("teletype"),TEXT("teletype"),TEXT("Teletype"));
  AddDoor(TEXT("D1"),TEXT("Control / reception door"));
  AddDoor(TEXT("D2"),TEXT("Live studio door"));
  AddDoor(TEXT("D3"),TEXT("Tape archive / reception door"));
  AddDoor(TEXT("D4"),TEXT("Equipment / control door"));
  AddDoor(TEXT("D5"),TEXT("Studio / staff door"));
  AddDoor(TEXT("D6"),TEXT("Equipment / archive door"));
  AddDoor(TEXT("D7"),TEXT("Staff / equipment door"));
  AddDoor(TEXT("WC"),TEXT("Washroom door"));
  AddDoor(TEXT("E1"),TEXT("Front door to Main"),true);
  AddDoor(TEXT("E2"),TEXT("Staff exit to Main"),true);
  AddDoor(TEXT("E3"),TEXT("Archive exit to Main"),true);
  const FVector In=Front+FVector(1.05,0,0);
  FVector ControlDoor;
  const bool bControl=S47TownRemodel::DoorMiddle(Radio,TEXT("D1"),ControlDoor);
  const double StartYaw=bControl ? FMath::Atan2(ControlDoor.X-In.X,In.Z-ControlDoor.Z) : UE_DOUBLE_PI/2.;
  Walker->Place(In.X,In.Z,StartYaw);
 }

 void SetUpTapes()
 {
  FVector Middle,Face;
  bTapesReady=S47TownRemodel::Point(Radio,TEXT("splice_bench"),Bench,&BenchFace) &&
   S47TownRemodel::Point(Radio,TEXT("tape_shelf"),Middle,&Face);
  if(!bTapesReady) return;
  for(int32 I=0; I<TapeCount; ++I)
  {
   const FVector Offset(I==1 ? -1.2 : I==2 ? 1.2 : 0.,0,0);
   Shelf[I]=Middle+Offset;
   ShelfFace[I]=Face+Offset;
   AddBox(I,ShelfFace[I]+FVector(0,-.15,.17));
  }
 }

 void ClearTapes()
 {
  Deck.StopTape();
  Carry=Heard=Playing=INDEX_NONE;
  for(auto& Obj:Props) if(Obj.IsValid()) Obj->DestroyComponent();
  Props.Reset();
  bTapesReady=false;
 }

 void UpdateView()
 {
  const FVector Eye(Walker->Pos.X,Walker->FloorY+1.55,Walker->Pos.Z);
  const FVector Look(FMath::Sin(Yaw)*FMath::Cos(Pitch),FMath::Sin(Pitch),-FMath::Cos(Yaw)*FMath::Cos(Pitch));
  if(bStudio)
  {
   Walker->Yaw=Yaw; Walker->Pitch=Pitch;
   const double X=Walker->Pos.X-Front.X, Z=Walker->Pos.Z-Front.Z;
   S47TownRemodel::SetRadioArchiveReading(bArchiveEnabled && X>5.925 && X<11.55 && Z>-1.7 && Z<1.925);
  }
  Camera->SetActorLocationAndRotation(S47Three::ToUE(Eye),S47Three::DirToUE(Look).Rotation());
 }

 void InterruptTape()
 {
  Deck.StopTape(); Playing=INDEX_NONE;
  UE_LOG(LogTemp,Display,TEXT("DAC audition interrupted before the tape ended"));
 }

 void UpdateTape()
 {
  if(Playing<0 || !Walker.IsValid()) return;
  if(Range(Bench)>1.35) { InterruptTape(); return; }
  if(Deck.TapeElapsed()<Duration) return;
  Heard=Playing; Playing=INDEX_NONE;
  UE_LOG(LogTemp,Display,TEXT("DAC heard tape=%d"),Heard);
  if(HeardTape) HeardTape(Heard);
 }
 void AddBox(int32 I,const FVector& P)
 {
  ACameraActor* Cam=Camera.Get();
  auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/ArchiveProps/SM_ArchiveProps_Reel047Box.SM_ArchiveProps_Reel047Box"));
  if(Mesh)
  {
   auto* C=NewObject<UStaticMeshComponent>(Cam); C->SetStaticMesh(Mesh);
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->RegisterComponent();
   C->SetWorldScale3D(FVector(30./FMath::Max(1.,Mesh->GetBounds().BoxExtent.GetMax()*2.)));
   C->SetWorldLocation(S47Three::ToUE(P)); Props.Add(C); Boxes[I]=C;
  }
  auto* Tag=NewObject<UTextRenderComponent>(Cam);
  Tag->SetText(FText::FromString(Labels[I]));Tag->SetHorizontalAlignment(EHTA_Center);Tag->SetWorldSize(3.2f);
  Tag->SetTextRenderColor(FColor(255,222,145));Tag->RegisterComponent();
  Tag->SetWorldLocationAndRotation(S47Three::ToUE(P+FVector(0,.17,.05)),FRotator(0,90,0));Props.Add(Tag);
 }
 double Range(FVector P) const { return Walker.IsValid()?FVector2D(Walker->Pos.X-P.X,Walker->Pos.Z-P.Z).Size():1.e6; }
 double Facing(const FVector& Face) const
 {
  const FVector2D To(Face.X-Walker->Pos.X,Face.Z-Walker->Pos.Z);
  return To.SizeSquared()<.09 ? 1. : FVector2D::DotProduct(To.GetSafeNormal(),FVector2D(FMath::Sin(Yaw),-FMath::Cos(Yaw)));
 }

 const FStudioStation* StationAt() const
 {
  const FStudioStation* Best=nullptr;
  double Score=-1.;
  for(const FStudioStation& Station:Stations)
  {
   const bool bDoor=!Station.Door.IsEmpty();
   bool bOpen=false;
   if(bDoor && !Station.bExit && S47TownRemodel::DoorOpen(Radio,Station.Door,bOpen) && bOpen) continue;
   const double D=Range(Station.Stand), Look=Facing(Station.Face);
   if(D>(bDoor?1.45:1.05) || Look<.40) continue;
   const double Value=Look-.5*D;
   if(Value>Score) { Best=&Station; Score=Value; }
  }
  return Best;
 }

 bool AtBench() const
 {
  return bTapesReady && (!bStudio || bArchiveEnabled) && Range(Bench)<1.1 && Carry>=0 &&
   (!bStudio || Playing>=0 || Facing(BenchFace)>.25);
 }

 int32 ShelfAt() const
 {
  if(!bTapesReady || (bStudio && !bArchiveEnabled)) return INDEX_NONE;
  int32 Best=INDEX_NONE;double D=.93;
  for(int32 I=0;I<TapeCount;++I) if(Range(Shelf[I])<D && (!bStudio || Facing(ShelfFace[I])>.25)) {Best=I;D=Range(Shelf[I]);}
  return Best;
 }
 FString Prompt() const
 {
  if(ConfirmExit) return TEXT("End the broadcast? B / Esc to leave. A / E to stay.");
  const FString Key=S47Gamepad::UsingGamepad()?TEXT("A"):TEXT("E");
  if(!bReady) return TEXT("The station is unavailable. B / Esc to return.");
  if(AtBench())
  {
   if(Playing>=0) return FString::Printf(TEXT("PLAY  •  %s   |   Listen to both relay cycles."),Labels[Carry]);
   if(Heard==Carry) return FString::Printf(TEXT("Headphones: %s.   %s  Replay"),Rhythms[Heard],*Key)+
    (bStudio ? TEXT("") : TEXT("   |   Carry the result back to CONTROL."));
   return Key+TEXT("   Thread and play  •  ")+Labels[Carry];
  }
  const int32 At=ShelfAt();
  if(At>=0) return Key+TEXT("   Take reel  •  ")+Labels[At]+TEXT("   |   Use the splicing bench to listen.");
  if(bStudio)
  {
   if(const FStudioStation* Station=StationAt())
   {
    if(Station->bExit && bShopEnabled) return Key+TEXT("   ")+Station->Label+TEXT("  •  Caliche Service across the street");
    return Key+TEXT("   ")+Station->Label;
   }
   if(Carry>=0) return FString(TEXT("Carrying  •  "))+Labels[Carry]+TEXT("   |   SPLICING BENCH by the equipment-room door.");
   return S47Gamepad::UsingGamepad()?TEXT("LEFT STICK  Walk     RIGHT STICK  Look     A  Use"):
    TEXT("WASD  Walk     RMB / arrows  Look     E  Use");
  }
  if(Range(Desk)<.85 && (Distance>1. || Heard>=0)) return Key+TEXT("   Return to the switchboard");
  if(Heard>=0) return TEXT("Reel logged  •  Return to CONTROL, or compare another reel.");
  if(Carry>=0) return FString(TEXT("Carrying  •  "))+Labels[Carry]+TEXT("   |   SPLICING BENCH by the archive's equipment-room door.");
  return S47Gamepad::UsingGamepad()?TEXT("LEFT STICK walk  •  RIGHT STICK look   |   Through reception to TAPE ARCHIVE. Read the shelf labels."):
   TEXT("WASD walk  •  Drag RMB / arrows to look   |   Through reception to TAPE ARCHIVE. Read the shelf labels.");
 }
 void Use()
 {
  if(Done || !bReady || !Walker.IsValid()) return;
  if(ConfirmExit) { ConfirmExit=false; return; }
  if(AtBench())
  {
   UpdateTape();
   Duration=Deck.Tape(Carry);
   if(Duration>0.) { Heard=INDEX_NONE;Playing=Carry; UE_LOG(LogTemp,Display,TEXT("DAC play tape=%d"),Carry); }
   return;
  }
  const int32 At=ShelfAt();
  if(At>=0)
  {
   Deck.StopTape();Playing=Heard=INDEX_NONE;
   if(Carry>=0 && Boxes[Carry].IsValid()) Boxes[Carry]->SetVisibility(true);
   Carry=At;
   if(Boxes[Carry].IsValid()) Boxes[Carry]->SetVisibility(false);
   UE_LOG(LogTemp,Display,TEXT("DAC take tape=%d"),Carry);
   return;
  }
  if(bStudio)
  {
   const FStudioStation* Station=StationAt();
   if(!Station) return;
   if(Station->bExit || Station->Door.IsEmpty())
   {
    UpdateView();
    UE_LOG(LogTemp,Display,TEXT("DAC studio use %s at %.3f,%.3f yaw=%.4f"),*Station->Id.ToString(),Walker->Pos.X,Walker->Pos.Z,Yaw);
    AtStation(Station->Id);
   }
   else S47TownRemodel::SetDoor(Radio,Station->Door,true);
   return;
  }
  if(Range(Desk)<.85 && Distance>1.)
  {
   const int32 Result=Heard;
   UE_LOG(LogTemp,Display,TEXT("DAC return tape=%d distance=%.2f"),Result,Distance);
   Finish(); if(Return) Return(Result);
  }
 }
 void Finish()
 {
  if(Done) return;
  Done=true;
  if(bActive) bActive=bWalking=false;
  ClearTapes();
  if(!bReady) return;
  for(const auto& Door:DoorStates) S47TownRemodel::SetDoor(Radio,Door.Key,Door.Value);
  if(bStudio && S47CalicheAccess::IsOpen(TEXT("Radio"))!=bFrontWasOpen)
  {
   S47CalicheAccess::SetOpenQuietly(TEXT("Radio"),bFrontWasOpen);
   S47TownRemodel::PoseMainDoor(TEXT("Radio"),bFrontWasOpen?1.:0.);
  }
  S47TownRemodel::SetRadioArchiveReading(false);
  if(Walker.IsValid())
  {
   Walker->Pos=OldPos;Walker->MoveFrom=OldMoveFrom;Walker->FloorY=OldFloor;Walker->Yaw=OldYaw;Walker->Pitch=OldPitch;
  }
 }
};
}
bool S47ArchiveWalk::Active() { return bWalking; }
TSharedRef<SWidget> S47ArchiveWalk::Make(AS47Walker* W,ACameraActor* C,TFunction<void(int32)> R,TFunction<void()> X)
{
 return SNew(SArchiveWalk).Walker(W).Camera(C).Return(MoveTemp(R)).Exit(MoveTemp(X));
}

TSharedRef<SWidget> S47ArchiveWalk::MakeStudio(AS47Walker* W,ACameraActor* C,TFunction<void(FName)> AtStation,
 TFunction<void(int32)> HeardTape,TFunction<FString()> Objective,TFunction<void()> TickFloor,TFunction<void()> Exit)
{
 return SNew(SArchiveWalk).Walker(W).Camera(C).AtStation(MoveTemp(AtStation)).HeardTape(MoveTemp(HeardTape))
  .Objective(MoveTemp(Objective)).TickFloor(MoveTemp(TickFloor)).Exit(MoveTemp(Exit));
}

void S47ArchiveWalk::ResumeStudio(const TSharedRef<SWidget>& Studio,bool bArchiveEnabled,bool bShopEnabled)
{
 StaticCastSharedRef<SArchiveWalk>(Studio)->Resume(bArchiveEnabled,bShopEnabled);
}

void S47ArchiveWalk::SuspendStudio(const TSharedRef<SWidget>& Studio)
{
 StaticCastSharedRef<SArchiveWalk>(Studio)->Suspend();
}

void S47ArchiveWalk::FinishStudio(const TSharedRef<SWidget>& Studio)
{
 StaticCastSharedRef<SArchiveWalk>(Studio)->Close();
}
