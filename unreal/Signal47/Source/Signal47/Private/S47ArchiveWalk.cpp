#include "S47ArchiveWalk.h"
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
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
bool bWalking = false;
constexpr int32 TapeCount = 3;
const TCHAR* Labels[] = {TEXT("COUNTY LINE CHECK"),TEXT("RETURN LOOP"),TEXT("WEATHER DESK")};
const TCHAR* Rhythms[] = {TEXT("short, short, long"),TEXT("long, short, short"),TEXT("short, long, short")};
const TCHAR* Doors[] = {TEXT("D1"),TEXT("D3"),TEXT("D4"),TEXT("D6")};

class SArchiveWalk : public SCompoundWidget
{
public:
 SLATE_BEGIN_ARGS(SArchiveWalk) {}
  SLATE_ARGUMENT(AS47Walker*, Walker)
  SLATE_ARGUMENT(ACameraActor*, Camera)
  SLATE_ARGUMENT(TFunction<void(int32)>, Return)
  SLATE_ARGUMENT(TFunction<void()>, Exit)
 SLATE_END_ARGS()

 void Construct(const FArguments& Args)
 {
  Walker=Args._Walker; Camera=Args._Camera; Return=Args._Return; Exit=Args._Exit;
  if (!Walker.IsValid() || !Camera.IsValid()) return;
  OldPos=Walker->Pos; OldFloor=Walker->FloorY; OldYaw=Walker->Yaw; OldPitch=Walker->Pitch;
  S47TownRemodel::Point(TEXT("radio"),TEXT("console"),Desk);
  S47TownRemodel::Point(TEXT("radio"),TEXT("splice_bench"),Bench);
  FVector Middle,Face;
  S47TownRemodel::Point(TEXT("radio"),TEXT("tape_shelf"),Middle,&Face);
  for(int32 I=0; I<TapeCount; ++I)
  {
   const double XOffset=I==1 ? -1.2 : I==2 ? 1.2 : 0.;
   Shelf[I]=Middle+FVector(XOffset,0,0);
   AddBox(I,Face+FVector(XOffset,-.15,.17));
  }
  for(const TCHAR* Door : Doors)
  {
   bool Prev=false;
   if(S47TownRemodel::DoorOpen(TEXT("radio"),Door,Prev))
   {
    DoorStates.Add(Door,Prev);
    S47TownRemodel::SetDoor(TEXT("radio"),Door,true);
   }
  }
  Walker->FloorY=Desk.Y;
  Walker->Place(Desk.X,Desk.Z,0.);
  bWalking=true;
  S47TownRemodel::SetRadioArchiveReading(true);
  ChildSlot[SNew(SOverlay)
   +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(16,0,16,22)
   [SNew(SBorder).BorderImage(S47Game::Box(S47Game::C(0x261b14,.94f))).Padding(FMargin(16,8))
    [SNew(STextBlock).Font(S47Game::Term(19)).ColorAndOpacity(S47Game::C(0xffe6bd))
     .Text_Lambda([this]{return FText::FromString(Prompt());})]]];
  UE_LOG(LogTemp,Display,TEXT("DAC archive walk began"));
 }
 ~SArchiveWalk() { Finish(); }
 bool SupportsKeyboardFocus() const override { return true; }

 void Tick(const FGeometry& G,double Now,float Dt) override
 {
  SCompoundWidget::Tick(G,Now,Dt);
  if(!bWalking || Done || !Walker.IsValid() || !Camera.IsValid()) return;
  static const bool BackgroundPadTest=FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) &&
   FParse::Param(FCommandLine::Get(),TEXT("S47GamepadBackgroundTest"));
  if(!HasKeyboardFocus() || (!FSlateApplication::Get().IsActive() && !BackgroundPadTest)) { Keys.Reset(); return; }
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
   // Stay within this station. Use the normal walker's axis-swept furniture and wall collisions.
   const FVector P=Old+Delta;
   const double DX=P.X-Desk.X,DZ=P.Z-Desk.Z;
   Walker->MoveBy(DX> -2.55 && DX<9.0 ? Delta.X : 0.,DZ> -7.7 && DZ<5.6 ? Delta.Z : 0.);
   Distance+=FVector::Dist2D(FVector(Old.X,Old.Z,0),FVector(Walker->Pos.X,Walker->Pos.Z,0));
  }
  const FVector Eye(Walker->Pos.X,Desk.Y+1.55,Walker->Pos.Z);
  const FVector Look(S*FMath::Cos(Pitch),FMath::Sin(Pitch),-C*FMath::Cos(Pitch));
  Camera->SetActorLocationAndRotation(S47Three::ToUE(Eye),S47Three::DirToUE(Look).Rotation());
  if(Playing>=0 && Range(Bench)>1.35)
  {
   Deck.StopTape();
   Playing=INDEX_NONE;
   UE_LOG(LogTemp,Display,TEXT("DAC audition interrupted before the tape ended"));
  }
  if(Playing>=0 && Now>=Ends)
  {
   Heard=Playing; Playing=INDEX_NONE;
   UE_LOG(LogTemp,Display,TEXT("DAC heard tape=%d"),Heard);
  }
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
 TFunction<void()> Exit;
 TMap<FString,bool> DoorStates;
 FS47LastBroadcastAudio Deck;
 TSet<FKey> Keys;
 FVector Desk{},Bench{},Shelf[TapeCount]{},OldPos{};
 double OldFloor=0,OldYaw=0,OldPitch=0,Yaw=0,Pitch=-.06,Distance=0,Ends=0,LogAt=0;
 int32 Carry=INDEX_NONE,Heard=INDEX_NONE,Playing=INDEX_NONE;
 bool Done=false,ConfirmExit=false;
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
 int32 ShelfAt() const
 {
  int32 Best=INDEX_NONE;double D=.93;
  for(int32 I=0;I<TapeCount;++I) if(Range(Shelf[I])<D) {Best=I;D=Range(Shelf[I]);}
  return Best;
 }
 FString Prompt() const
 {
  if(ConfirmExit) return TEXT("End the broadcast? B / Esc to leave. A / E to stay.");
  const FString Key=S47Gamepad::UsingGamepad()?TEXT("A"):TEXT("E");
  if(Range(Bench)<1.1 && Carry>=0)
  {
   if(Playing>=0) return FString::Printf(TEXT("PLAY  •  %s   |   Listen to both relay cycles."),Labels[Carry]);
   if(Heard==Carry) return FString::Printf(TEXT("Headphones: %s.   %s  Replay   |   Carry the result back to CONTROL."),Rhythms[Heard],*Key);
   return Key+TEXT("   Thread and play  •  ")+Labels[Carry];
  }
  const int32 At=ShelfAt();
  if(At>=0) return Key+TEXT("   Take reel  •  ")+Labels[At]+TEXT("   |   Use the splicing bench to listen.");
  if(Range(Desk)<.85 && (Distance>1. || Heard>=0)) return Key+TEXT("   Return to the switchboard");
  if(Heard>=0) return TEXT("Reel logged  •  Return to CONTROL, or compare another reel.");
  if(Carry>=0) return FString(TEXT("Carrying  •  "))+Labels[Carry]+TEXT("   |   SPLICING BENCH by the archive's equipment-room door.");
  return S47Gamepad::UsingGamepad()?TEXT("LEFT STICK walk  •  RIGHT STICK look   |   Through reception to TAPE ARCHIVE. Read the shelf labels."):
   TEXT("WASD walk  •  Drag RMB / arrows to look   |   Through reception to TAPE ARCHIVE. Read the shelf labels.");
 }
 void Use()
 {
  if(Done || !Walker.IsValid()) return;
  if(ConfirmExit) { ConfirmExit=false; return; }
  if(Range(Bench)<1.1 && Carry>=0)
  {
   const double Duration=Deck.Tape(Carry);
   if(Duration>0.) { Heard=INDEX_NONE;Playing=Carry; Ends=FSlateApplication::Get().GetCurrentTime()+Duration; UE_LOG(LogTemp,Display,TEXT("DAC play tape=%d"),Carry); }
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
  Done=true; bWalking=false;
  Deck.Stop();
  for(auto& Obj:Props) if(Obj.IsValid()) Obj->DestroyComponent();
  for(const auto& Door:DoorStates) S47TownRemodel::SetDoor(TEXT("radio"),Door.Key,Door.Value);
  S47TownRemodel::SetRadioArchiveReading(false);
  if(Walker.IsValid())
  {
   Walker->Pos=Walker->MoveFrom=OldPos;Walker->FloorY=OldFloor;Walker->Yaw=OldYaw;Walker->Pitch=OldPitch;
  }
 }
};
}
bool S47ArchiveWalk::Active() { return bWalking; }
TSharedRef<SWidget> S47ArchiveWalk::Make(AS47Walker* W,ACameraActor* C,TFunction<void(int32)> R,TFunction<void()> X)
{
 return SNew(SArchiveWalk).Walker(W).Camera(C).Return(MoveTemp(R)).Exit(MoveTemp(X));
}
