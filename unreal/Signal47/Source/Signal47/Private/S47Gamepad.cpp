#include "S47Gamepad.h"
#include "S47ArchiveWalk.h"
#include "S47BroadcastErrand.h"
#include "S47Startup.h"
#include "S47DevWaves.h"
#include "Misc/CommandLine.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "HAL/IConsoleManager.h"
#include "Widgets/SWindow.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47Gamepad, Log, All);
namespace
{
 // PADALL-20261201 (Kontakt og gamepad, ALDERETE-GAMEPAD-20261129): the whole game with the pad. 0 is exactly the pad as it was.
 TAutoConsoleVariable<int32> CvPadAll(TEXT("s47.input.PadAll"),1,
  TEXT("PADALL-20261201: the rest of the game with a controller: LB held with A/B/X/Y/D-pad for the kit (tape, sample, throw, walkie channel, counter, walkie in the truck), LB alone on release for the notebook, pages turned with the D-pad and LB/RB, the case board's pin-to-pin jump on the stick clicks, pad hints (1). 0: the pad as before."));
 // (INVASION's LB is its flash, on the press: asked of INVASION itself at every button, not timed by its tick)
 bool ChordsOn(){return CvPadAll.GetValueOnGameThread()!=0&&!FS47DevWaves::AnyOn();}
 // The kit layer: a key of its own for each button held with LB (registered once as a gamepad key, so the HUD's
 // action loop, S47Keys::Down/Pressed and the play log treat it as any pad key).
 struct FChordDef { FName Action; FKey Button; FKey Key; const TCHAR* Shown; };
 const TArray<FChordDef>& ChordDefs()
 {
  static const TArray<FChordDef> Defs=[]
  {
   TArray<FChordDef> D;
   const auto Add=[&D](const TCHAR* InAction,const FKey& InButton,const TCHAR* InName,const TCHAR* InShown)
   {
    const FKey K{FName(InName)};
    if(!EKeys::GetKeyDetails(K).IsValid())EKeys::AddKey(FKeyDetails(K,FText::FromString(InShown),uint32(FKeyDetails::GamepadKey|FKeyDetails::NotBlueprintBindableKey)));
    D.Add({FName(InAction),InButton,K,InShown});
   };
   Add(TEXT("tape"),EKeys::Gamepad_FaceButton_Bottom,TEXT("S47Pad_LB_A"),TEXT("LB + A"));
   Add(TEXT("sample"),EKeys::Gamepad_FaceButton_Right,TEXT("S47Pad_LB_B"),TEXT("LB + B"));
   Add(TEXT("throw"),EKeys::Gamepad_FaceButton_Left,TEXT("S47Pad_LB_X"),TEXT("LB + X"));
   Add(TEXT("channel"),EKeys::Gamepad_FaceButton_Top,TEXT("S47Pad_LB_Y"),TEXT("LB + Y"));
   Add(TEXT("counter"),EKeys::Gamepad_DPad_Up,TEXT("S47Pad_LB_Up"),TEXT("LB + DPAD UP"));
   Add(TEXT("walkie"),EKeys::Gamepad_DPad_Down,TEXT("S47Pad_LB_Down"),TEXT("LB + DPAD DOWN"));
   return D;
  }();
  return Defs;
 }
 struct FPad : IInputProcessor
 {
  TWeakObjectPtr<APlayerController> PC;
  FVector2D Left = FVector2D::ZeroVector, Right = FVector2D::ZeroVector;
  double LT=0, RT=0;
  TSet<FKey> Held, Pending, Edges, Suppressed;
  TMap<FKey,FKey> UiDownKeys;
  // PADALL-20261201: a button that went down with LB, and its layer key (let go together, whatever LB does meanwhile)
  TMap<FKey,FKey> ChordOwned;
  bool bChordUsed=false,bLBArmed=false;
  uint64 Frame=MAX_uint64;
  bool bPad=false, bUi=false, bPointer=false, bPointerDown=false, bDispatch=false, bCursorHidden=false;
  uint32 Revision=0;
  bool bActive=true, bBackgroundTest=false, WaitLeft=false, WaitRight=false, WaitLT=false, WaitRT=false;
  bool AcceptInput() const {return bActive||bBackgroundTest;}
  FDelegateHandle Activation, Connection;
  FInputDeviceId Owner;
  FVector2D VirtualPointer=FVector2D::ZeroVector;bool bHavePointer=false;
  FVector2D PointerAt(FSlateApplication& App) const {return bBackgroundTest&&bHavePointer?VirtualPointer:App.GetCursorPos();}
  void Device(bool Pad)
  {
   if(!Pad && bPointerDown)CancelPointer(FSlateApplication::Get());
   if (bPad!=Pad) { bPad=Pad; ++Revision; UE_LOG(LogS47Gamepad,Display,TEXT("S47: input device %s"),Pad?TEXT("xbox"):TEXT("keyboard-mouse")); }
  }
  bool Menu() const { return PC.IsValid() && PC->bShowMouseCursor; }
  void PointerButton(FSlateApplication& App,bool Down)
  {
   if (bPointerDown==Down) return;
   bPointerDown=Down;
   const FVector2D At=PointerAt(App);
   TSet<FKey> Buttons=App.GetPressedMouseButtons();
   if (Down) Buttons.Add(EKeys::LeftMouseButton); else Buttons.Remove(EKeys::LeftMouseButton);
   const FPointerEvent Event(0,At,At,Buttons,EKeys::LeftMouseButton,0,App.GetModifierKeys());
   TGuardValue<bool> Guard(bDispatch,true);
   if (Down) App.ProcessMouseButtonDownEvent(nullptr,Event); else App.ProcessMouseButtonUpEvent(Event);
  }
  void CancelPointer(FSlateApplication& App)
  {
   if(!bPointerDown)return;
   // Capture loss cancels board/card drags; only the actual A release may commit a drop.
   App.ReleaseAllPointerCapture(0);PointerButton(App,false);
  }
  void ReleaseUiKeys(FSlateApplication& App)
  {
   TMap<FKey,FKey> Keys=MoveTemp(UiDownKeys);UiDownKeys.Reset();
   TGuardValue<bool> Guard(bDispatch,true);
   for(const auto& Pair:Keys)App.ProcessKeyUpEvent(FKeyEvent(Pair.Value,App.GetModifierKeys(),0,false,0,0));
  }
  void Clear(FSlateApplication& App)
  {
   ReleaseUiKeys(App);CancelPointer(App); Left=Right=FVector2D::ZeroVector; LT=RT=0;
   Held.Reset(); Pending.Reset(); Edges.Reset(); Suppressed.Reset(); bPointer=false;
   ChordOwned.Reset(); bChordUsed=bLBArmed=false;
   WaitLeft=WaitRight=WaitLT=WaitRT=false;
  }
  // PADALL-20261201: a menu opened or closed during an LB hold: that hold opens no notebook on its release
  void MenuChanged(){bLBArmed=false;}
  void SyncMenu(FSlateApplication& App)
  {
   if (bUi==Menu())return;
   if(bUi&&!Menu())
   {
    Suppressed=Held; WaitLeft=!S47Gamepad::DeadZone(Left).IsNearlyZero(); WaitRight=!S47Gamepad::DeadZone(Right).IsNearlyZero();
    WaitLT=LT>.1;WaitRT=RT>.1;
   }
   MenuChanged();
   CancelPointer(App); ReleaseUiKeys(App); bUi=Menu(); bPointer=false; bHavePointer=false; Pending.Reset(); Edges.Reset();
  }
  bool Adopt(const FInputEvent& E,bool Significant)
  {
   if (!Owner.IsValid() || (Owner!=E.GetInputDeviceId() && Significant))
   {
    if (Owner.IsValid()) Clear(FSlateApplication::Get());
    Owner=E.GetInputDeviceId();
   }
   return Owner==E.GetInputDeviceId();
  }
  bool TriggerBlocked(FKey K) const {return (K==EKeys::Gamepad_LeftTrigger&&WaitLT)||(K==EKeys::Gamepad_RightTrigger&&WaitRT);}
  void Button(FKey K,bool IsDown,bool Repeat=false)
  {
   if(!IsDown)
    if(const FKey* Layer=ChordOwned.Find(K)) {Held.Remove(*Layer);Suppressed.Remove(*Layer);Held.Remove(K);Suppressed.Remove(K);ChordOwned.Remove(K);return;}
   if(ChordsOn())
   {
    const bool bFree=!Menu()&&!S47Startup::Blocking();
    // LB alone is the notebook as before, but on its release: held, it is the kit layer.
    if(K==EKeys::Gamepad_LeftShoulder)
    {
     if(IsDown)
     {
      if(!Held.Contains(K)&&!Repeat) {bChordUsed=false;bLBArmed=bFree&&!Suppressed.Contains(K);}
      Held.Add(K);
     }
     else
     {
      if(bLBArmed&&!bChordUsed&&bFree)Pending.Add(K);
      bLBArmed=false;Held.Remove(K);Suppressed.Remove(K);
     }
     return;
    }
    // any other button, trigger or stick click with LB held makes LB a modifier: no notebook on its release
    if(IsDown&&Held.Contains(EKeys::Gamepad_LeftShoulder))bChordUsed=true;
    if(IsDown&&!Repeat&&bFree&&Held.Contains(EKeys::Gamepad_LeftShoulder)&&!Held.Contains(K)&&!Suppressed.Contains(K))
    {
     const FKey Layer=S47Gamepad::ChordOf(K);
     if(Layer.IsValid()) {bChordUsed=true;ChordOwned.Add(K,Layer);Held.Add(K);Held.Add(Layer);Pending.Add(Layer);return;}
    }
   }
   if (IsDown)
   {
    if (!Held.Contains(K) && !Suppressed.Contains(K) && !TriggerBlocked(K) && !Repeat && !Menu() && !S47Startup::Blocking()) Pending.Add(K);
    Held.Add(K);
   }
   else {Held.Remove(K);Suppressed.Remove(K);}
  }
  void EdgeFrame()
  {
   if(Frame==GFrameCounter)return;
   Frame=GFrameCounter; Edges=MoveTemp(Pending); Pending.Reset();
  }
  virtual bool HandleKeyDownEvent(FSlateApplication& App,const FKeyEvent& E) override
  {
   if(bDispatch)return false;
   SyncMenu(App);
   const FKey K=E.GetKey();
   if(!K.IsGamepadKey()) { if(AcceptInput()){Device(false); bPointer=false;} return false; }
   if(!AcceptInput())return true;
   // Linux emits digital trigger edges at a much lower threshold than gameplay. Use only the analog hysteresis.
   if(K==EKeys::Gamepad_LeftTrigger||K==EKeys::Gamepad_RightTrigger)return true;
   if(!Adopt(E,true))return false;
   Device(true); Button(K,true,E.IsRepeat());
   if(!Menu())return false;
   if(K==EKeys::Gamepad_DPad_Up||K==EKeys::Gamepad_DPad_Down||K==EKeys::Gamepad_DPad_Left||K==EKeys::Gamepad_DPad_Right)bPointer=false;
   if(K==EKeys::Gamepad_FaceButton_Bottom && bPointer && !S47ArchiveWalk::Active() && !S47BroadcastErrand::Active()) { if(!E.IsRepeat())PointerButton(App,true); return true; }
   if(K==EKeys::Gamepad_FaceButton_Right)CancelPointer(App);
   // Route all controllers to the single player's Slate user. B falls back to Escape for
   // legacy panels that do not implement their own Xbox handler (including text-entry panels).
   TGuardValue<bool> Guard(bDispatch,true);
   const FKey UiKey=K==EKeys::Gamepad_Special_Right ? EKeys::Escape : K;
   const bool Handled=App.ProcessKeyDownEvent(FKeyEvent(UiKey,E.GetModifierKeys(),0,E.IsRepeat(),0,0));
   UiDownKeys.Add(K,UiKey);
   if(!Handled && K==EKeys::Gamepad_FaceButton_Right)
   {
    App.ProcessKeyUpEvent(FKeyEvent(UiKey,E.GetModifierKeys(),0,false,0,0));
    App.ProcessKeyDownEvent(FKeyEvent(EKeys::Escape,E.GetModifierKeys(),0,E.IsRepeat(),0,0));
    UiDownKeys.Add(K,EKeys::Escape);
   }
   return true;
  }
  virtual bool HandleKeyUpEvent(FSlateApplication& App,const FKeyEvent& E) override
  {
   if(bDispatch||!E.GetKey().IsGamepadKey())return false;
   if(E.GetKey()==EKeys::Gamepad_LeftTrigger||E.GetKey()==EKeys::Gamepad_RightTrigger)return true;
   if(Owner.IsValid()&&Owner!=E.GetInputDeviceId())return false;
   Button(E.GetKey(),false);
   if(const FKey* Forwarded=UiDownKeys.Find(E.GetKey()))
   {const FKey K=*Forwarded;UiDownKeys.Remove(E.GetKey());TGuardValue<bool> Guard(bDispatch,true);App.ProcessKeyUpEvent(FKeyEvent(K,E.GetModifierKeys(),0,false,0,0));return true;}
   if(E.GetKey()==EKeys::Gamepad_FaceButton_Bottom&&bPointerDown) { PointerButton(App,false); return true; }
   if(!Menu())return false;
   TGuardValue<bool> Guard(bDispatch,true);
   App.ProcessKeyUpEvent(FKeyEvent(E.GetKey(),E.GetModifierKeys(),0,false,0,0));return true;
  }
  virtual bool HandleAnalogInputEvent(FSlateApplication& App,const FAnalogInputEvent& E) override
  {
   if(bDispatch)return false;
   SyncMenu(App);
   const FKey K=E.GetKey();const float V=E.GetAnalogValue();
   if(FParse::Param(FCommandLine::Get(),TEXT("S47GamepadLog")) &&
      ((K==EKeys::Gamepad_LeftTriggerAxis&&!FMath::IsNearlyEqual(LT,double(V),.001)) ||
       (K==EKeys::Gamepad_RightTriggerAxis&&!FMath::IsNearlyEqual(RT,double(V),.001))))
    UE_LOG(LogS47Gamepad,Display,TEXT("S47: pad trigger key=%s value=%.4f ui=%d active=%d waitLT=%d waitRT=%d device=%d"),*K.ToString(),V,Menu()?1:0,AcceptInput()?1:0,WaitLT?1:0,WaitRT?1:0,E.GetInputDeviceId().GetId());
   if(!K.IsGamepadKey())return false;
   if(!AcceptInput())return true;
   if(!Adopt(E,FMath::Abs(V)>.20f))return false;
   if(S47Startup::Blocking())return false;
   if(K==EKeys::Gamepad_LeftX)Left.X=V;
   else if(K==EKeys::Gamepad_LeftY)Left.Y=V;
   else if(K==EKeys::Gamepad_RightX)Right.X=V;
   else if(K==EKeys::Gamepad_RightY)Right.Y=V;
   else if(K==EKeys::Gamepad_LeftTriggerAxis) { LT=V; Button(EKeys::Gamepad_LeftTrigger,V>(Held.Contains(EKeys::Gamepad_LeftTrigger)?.40f:.55f)); }
   else if(K==EKeys::Gamepad_RightTriggerAxis) { RT=V; Button(EKeys::Gamepad_RightTrigger,V>(Held.Contains(EKeys::Gamepad_RightTrigger)?.40f:.55f)); }
   if(S47Gamepad::DeadZone(Left).IsNearlyZero())WaitLeft=false;
   if(S47Gamepad::DeadZone(Right).IsNearlyZero())WaitRight=false;
   if(LT<=.1)WaitLT=false;if(RT<=.1)WaitRT=false;
   if(FMath::Abs(V)>.20f)Device(true);
   if(!Menu())return false;
   if(K==EKeys::Gamepad_RightX||K==EKeys::Gamepad_RightY)return true;
   if((K==EKeys::Gamepad_LeftX||K==EKeys::Gamepad_LeftY)&&FMath::Abs(V)>.5f)bPointer=false;
   TGuardValue<bool> Guard(bDispatch,true);
   App.ProcessAnalogInputEvent(FAnalogInputEvent(K,E.GetModifierKeys(),0,false,0,0,V));return true;
  }
  virtual bool HandleMouseMoveEvent(FSlateApplication&,const FPointerEvent& E) override
  { if(!bDispatch && E.GetCursorDelta().SizeSquared()>1) { Device(false); bPointer=false; }return false; }
  virtual bool HandleMouseButtonDownEvent(FSlateApplication&,const FPointerEvent&) override
  { if(!bDispatch) { Device(false); bPointer=false; }return false; }
  // UI-TV-20261115 (game-ui-ux): in a menu the pointer is hidden while the controller is in use (not while the right stick
  // drives it); a real mouse move (HandleMouseMoveEvent: Device(false)) brings it back.
  void MovePointer(FSlateApplication& App,const FVector2D& At,const FVector2D& Old)
  {
   bPointer=true;Device(true);
   TGuardValue<bool> Guard(bDispatch,true);
   VirtualPointer=At;bHavePointer=true;
   // Diagnostic offscreen tests route a logical pointer without moving the desktop cursor.
   if(!bBackgroundTest)App.SetCursorPos(At);
   TSet<FKey> Buttons=App.GetPressedMouseButtons();if(bPointerDown)Buttons.Add(EKeys::LeftMouseButton);
   App.ProcessMouseMoveEvent(FPointerEvent(0,At,Old,Buttons,EKeys::Invalid,0,App.GetModifierKeys()));
  }
  void SyncCursor(FSlateApplication& App)
  {
   const bool bHide=Menu()&&bPad&&!bPointer;
   if(bHide==bCursorHidden||!PC.IsValid())return;
   bCursorHidden=bHide;PC->CurrentMouseCursor=bHide?EMouseCursor::None:EMouseCursor::Default;App.QueryCursor();
  }
  virtual void Tick(float Dt,FSlateApplication& App,TSharedRef<ICursor>) override
  {
   SyncMenu(App);
   SyncCursor(App);
   if(S47ArchiveWalk::Active() || S47BroadcastErrand::Active()) { bPointer=false; return; }
   if(!AcceptInput()||!Menu()||S47Startup::Blocking())return;
   const FVector2D Stick=S47Gamepad::DeadZone(Right,.22);
   if(!Stick.IsNearlyZero())
   {
    bPointer=true;Device(true);
    const TSharedPtr<SWindow> W=GEngine&&GEngine->GameViewport?GEngine->GameViewport->GetWindow():nullptr;
    if(W.IsValid())
    {
     const FSlateRect R=W->GetClientRectInScreen();
     FVector2D Old=PointerAt(App);
     if(Old.X<R.Left||Old.X>R.Right||Old.Y<R.Top||Old.Y>R.Bottom)Old=FVector2D((R.Left+R.Right)*.5,(R.Top+R.Bottom)*.5);
     const double Speed=FMath::Max(650.0,double(R.Right-R.Left)*.55);
     FVector2D At=Old+FVector2D(Stick.X,-Stick.Y)*Speed*FMath::Min(Dt,.05f);
     At.X=FMath::Clamp(At.X,double(R.Left+2),double(R.Right-2));At.Y=FMath::Clamp(At.Y,double(R.Top+2),double(R.Bottom-2));
     MovePointer(App,At,Old);
    }
   }
   const double Scroll=(LT>.15?LT:0)-(RT>.15?RT:0);
   if(FMath::Abs(Scroll)>.01)
   {
    const FVector2D At=PointerAt(App);TGuardValue<bool> Guard(bDispatch,true);
    App.ProcessMouseWheelOrGestureEvent(FPointerEvent(0,At,At,App.GetPressedMouseButtons(),EKeys::Invalid,Scroll*Dt*6,App.GetModifierKeys()),nullptr);
   }
  }
 };
 TSharedPtr<FPad> Pad;
}
FVector2D S47Gamepad::DeadZone(FVector2D V,double Zone)
{
 const double L=V.Size();if(!FMath::IsFinite(L)||L<=Zone)return FVector2D::ZeroVector;
 return V/L*FMath::Clamp((L-Zone)/(1-Zone),0.0,1.0);
}
void S47Gamepad::Init(APlayerController* PC)
{
 Shutdown();if(!FSlateApplication::IsInitialized())return;
 (void)ChordDefs(); // PADALL-20261201: the LB layer's keys exist before any handler asks for them
 Pad=MakeShared<FPad>();Pad->PC=PC;Pad->bActive=FSlateApplication::Get().IsActive();
 Pad->bBackgroundTest=FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))&&FParse::Param(FCommandLine::Get(),TEXT("S47GamepadBackgroundTest"));
 FSlateApplication::Get().RegisterInputPreProcessor(Pad,0);
 Pad->Activation=FSlateApplication::Get().OnApplicationActivationStateChanged().AddLambda([](bool Active){if(Pad.IsValid()){Pad->bActive=Active;if(!Active)Pad->Clear(FSlateApplication::Get());}});
 Pad->Connection=IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().AddLambda([](EInputDeviceConnectionState State,FPlatformUserId,FInputDeviceId Id){
  if(Pad.IsValid()&&State==EInputDeviceConnectionState::Disconnected&&Pad->Owner==Id)
  {Pad->Clear(FSlateApplication::Get());Pad->Owner=FInputDeviceId();UE_LOG(LogS47Gamepad,Display,TEXT("S47: gamepad disconnected; axes and held buttons cleared"));}
 });
 UE_LOG(LogS47Gamepad,Display,TEXT("S47: Xbox input ready; radial dead zone 0.18; right-stick UI pointer"));
}
void S47Gamepad::Shutdown()
{
 if(!Pad.IsValid())return;
 if(FSlateApplication::IsInitialized()) {Pad->Clear(FSlateApplication::Get());FSlateApplication::Get().OnApplicationActivationStateChanged().Remove(Pad->Activation);FSlateApplication::Get().UnregisterInputPreProcessor(Pad);}
 IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().Remove(Pad->Connection);Pad.Reset();
}
bool S47Gamepad::UsingGamepad(){return Pad.IsValid()&&Pad->bPad;}
uint32 S47Gamepad::Changes(){return Pad.IsValid()?Pad->Revision:0;}
FKey S47Gamepad::Key(FName A)
{
 static const TMap<FName,FKey> Map={
 {TEXT("use"),EKeys::Gamepad_FaceButton_Bottom},{TEXT("alt"),EKeys::Gamepad_FaceButton_Right},
 {TEXT("camera"),EKeys::Gamepad_FaceButton_Left},{TEXT("jump"),EKeys::Gamepad_FaceButton_Top},
 {TEXT("run"),EKeys::Gamepad_LeftThumbstick},{TEXT("zoom"),EKeys::Gamepad_LeftTrigger},
 {TEXT("shutter"),EKeys::Gamepad_RightTrigger},{TEXT("light"),EKeys::Gamepad_DPad_Up},
 {TEXT("radio"),EKeys::Gamepad_DPad_Down},{TEXT("map"),EKeys::Gamepad_DPad_Left},
 {TEXT("describe"),EKeys::Gamepad_DPad_Right},{TEXT("notebook"),EKeys::Gamepad_Special_Left},
 {TEXT("board"),EKeys::Gamepad_RightShoulder},{TEXT("pause"),EKeys::Gamepad_Special_Right},
 {TEXT("crouch"),EKeys::Gamepad_RightThumbstick},
 // On foot D-pad Down is the walkie; in the truck the radio takes it first (its handler is the earlier one, and says yes there).
 {TEXT("walkie"),EKeys::Gamepad_DPad_Down},
 // IGNITION-20261111: Y is only the jump on foot; in the cab it turns the key.
 {TEXT("ignition"),EKeys::Gamepad_FaceButton_Top},
 // ECON-FOLLOW-20261122: the right stick's click keeps low on foot; in the cab (where nobody keeps low) it switches the work lights.
 {TEXT("worklights"),EKeys::Gamepad_RightThumbstick}};
 const FKey* K=Map.Find(A);return K?*K:EKeys::Invalid;
}
FString S47Gamepad::Label(FName A)
{
 static const TMap<FName,FString> Map={
 {TEXT("forward"),TEXT("LS UP")},{TEXT("back"),TEXT("LS DOWN")},{TEXT("left"),TEXT("LS LEFT")},{TEXT("right"),TEXT("LS RIGHT")},
 {TEXT("use"),TEXT("A")},{TEXT("alt"),TEXT("B")},{TEXT("camera"),TEXT("X")},{TEXT("jump"),TEXT("Y")},
 {TEXT("run"),TEXT("LS CLICK")},{TEXT("zoom"),TEXT("LT")},{TEXT("shutter"),TEXT("RT")},{TEXT("light"),TEXT("DPAD UP")},
 {TEXT("radio"),TEXT("DPAD DOWN")},{TEXT("map"),TEXT("DPAD LEFT")},{TEXT("describe"),TEXT("DPAD RIGHT")},
 {TEXT("notebook"),TEXT("VIEW / LB")},{TEXT("board"),TEXT("RB")},{TEXT("pause"),TEXT("MENU")},{TEXT("crouch"),TEXT("RS CLICK")},{TEXT("walkie"),TEXT("DPAD DOWN")},{TEXT("ignition"),TEXT("Y")},{TEXT("worklights"),TEXT("RS CLICK")}};
 if(const FString* S=Map.Find(A))return *S;
 // PADALL-20261201: an action with no button of its own is named by its place on the LB layer
 if(PadAll())for(const FChordDef& D:ChordDefs())if(D.Action==A)return D.Shown;
 return FString();
}
bool S47Gamepad::PadAll(){return CvPadAll.GetValueOnGameThread()!=0;}
FKey S47Gamepad::Chord(FName A)
{
 if(!PadAll())return EKeys::Invalid;
 for(const FChordDef& D:ChordDefs())if(D.Action==A)return D.Key;
 return EKeys::Invalid;
}
FKey S47Gamepad::ChordOf(const FKey& B){for(const FChordDef& D:ChordDefs())if(D.Button==B)return D.Key;return EKeys::Invalid;}
FName S47Gamepad::ChordAction(const FKey& B){for(const FChordDef& D:ChordDefs())if(D.Button==B)return D.Action;return NAME_None;}
int32 S47Gamepad::PageStep(const FKey& K)
{
 if(!PadAll())return 0;
 if(K==EKeys::Gamepad_DPad_Left||K==EKeys::Gamepad_LeftShoulder)return -1;
 if(K==EKeys::Gamepad_DPad_Right||K==EKeys::Gamepad_RightShoulder)return 1;
 return 0;
}
double S47Gamepad::PadZoomNext(double Set,double MaxZoom,double Step)
{
 const double Most=FMath::Max(1.,FMath::IsFinite(MaxZoom)?MaxZoom:1.),Now=FMath::Clamp(FMath::IsFinite(Set)?Set:1.,1.,Most);
 if(Now>=Most-1e-3)return 1.;
 return FMath::Min(Most,Now+FMath::Max(.05,FMath::IsFinite(Step)?Step:.05)*Most/2.);
}
bool S47Gamepad::LensStepTakes(bool bPadAll,bool bRaised,bool bLens,bool bPlay,bool bLBHeld){return bPadAll&&bRaised&&bLens&&bPlay&&!bLBHeld;}
FString S47Gamepad::Hint(const FString& KeyText,const FString& PadText){return PadAll()&&UsingGamepad()?PadText:KeyText;}
bool S47Gamepad::PointerTo(const FVector2D& At)
{
 if(!PadAll()||!Pad.IsValid()||!FSlateApplication::IsInitialized()||!Pad->Menu())return false;
 FSlateApplication& App=FSlateApplication::Get();Pad->MovePointer(App,At,Pad->PointerAt(App));return true;
}
FVector2D S47Gamepad::PointerAt(){return Pad.IsValid()&&FSlateApplication::IsInitialized()?Pad->PointerAt(FSlateApplication::Get()):FVector2D::ZeroVector;}
int32 S47Gamepad::NextPoint(const TArray<FVector2D>& Points,const FVector2D& From,int32 Dir,int32 Current)
{
 const int32 N=Points.Num();if(!N)return INDEX_NONE;
 const auto Before=[](const FVector2D& P,const FVector2D& Q){const double Rp=FMath::FloorToDouble(P.Y/40),Rq=FMath::FloorToDouble(Q.Y/40);return Rp!=Rq?Rp<Rq:P.X!=Q.X?P.X<Q.X:P.Y<Q.Y;};
 TArray<int32> Order;Order.Reserve(N);for(int32 I=0;I<N;++I)Order.Add(I);
 // (ties keep their index order, so two pins on one spot still take turns)
 Order.StableSort([&Points,&Before](int32 L,int32 R){return Before(Points[L],Points[R]);});
 const int32 Step=Dir<0?-1:1;
 if(Points.IsValidIndex(Current))
 {
  const int32 At=Order.IndexOfByKey(Current);
  return Order[((At+Step)%N+N)%N];
 }
 if(Step>0){for(int32 I=0;I<N;++I)if(Before(From,Points[Order[I]]))return Order[I];return Order[0];}
 for(int32 I=N-1;I>=0;--I)if(Before(Points[Order[I]],From))return Order[I];
 return Order[N-1];
}
bool S47Gamepad::Down(const FKey& K){if(!Pad.IsValid()||!Pad->AcceptInput())return false;Pad->SyncMenu(FSlateApplication::Get());return !Pad->Suppressed.Contains(K)&&!Pad->TriggerBlocked(K)&&!Pad->ChordOwned.Contains(K)&&Pad->Held.Contains(K);}
bool S47Gamepad::Pressed(const FKey& K){if(!Pad.IsValid()||!Pad->AcceptInput())return false;Pad->SyncMenu(FSlateApplication::Get());Pad->EdgeFrame();return !Pad->TriggerBlocked(K)&&Pad->Edges.Contains(K);}
FVector2D S47Gamepad::Move(){if(Pad.IsValid())Pad->SyncMenu(FSlateApplication::Get());const FVector2D V=Pad.IsValid()&&Pad->AcceptInput()&&!Pad->WaitLeft?DeadZone(Pad->Left):FVector2D::ZeroVector;return FVector2D(V.X,-V.Y);}
FVector2D S47Gamepad::Look(double Dt,double Speed,bool Invert)
{
 if(Pad.IsValid())Pad->SyncMenu(FSlateApplication::Get());const FVector2D V=Pad.IsValid()&&Pad->AcceptInput()&&!Pad->WaitRight?DeadZone(Pad->Right):FVector2D::ZeroVector;
 // Squared response preserves fine aiming near centre, with about 140 degrees/sec at full travel.
 const FVector2D C=V*V.Size();return FVector2D(C.X,Invert?C.Y:-C.Y)*2.45*FMath::Clamp(Speed,.3,2.5)*FMath::Min(Dt,.1);
}
FVector2D S47Gamepad::Drive()
{
 if(!Pad.IsValid()||!Pad->AcceptInput())return FVector2D::ZeroVector;
 Pad->SyncMenu(FSlateApplication::Get());
 const auto Trigger=[](double V){return FMath::Clamp((V-.06)/.94,0.0,1.0);};
 return FVector2D(Pad->WaitLeft?0:DeadZone(FVector2D(Pad->Left.X,0)).X,Trigger(Pad->WaitRT?0:Pad->RT)-Trigger(Pad->WaitLT?0:Pad->LT));
}
bool S47Gamepad::SelfTest(TArray<FString>& Out)
{
 bool Ok=true;auto Check=[&](bool Pass,const TCHAR* Name){Out.Add(FString::Printf(TEXT("%s xbox %s"),Pass?TEXT("OK"):TEXT("FAIL"),Name));Ok&=Pass;};
 Check(DeadZone(FVector2D(.071,.059)).IsNearlyZero(),TEXT("real virtual-pad neutral drift is ignored"));
 Check(DeadZone(FVector2D(.1,.1)).IsNearlyZero(),TEXT("diagonal centre dead zone"));
 Check(FMath::IsNearlyEqual(DeadZone(FVector2D(.59,0)).X,.5),TEXT("half-speed walking retained"));
 Check(FMath::IsNearlyEqual(DeadZone(FVector2D(1,1)).Size(),1.),TEXT("diagonal speed bounded"));
 Check(Key(TEXT("use"))==EKeys::Gamepad_FaceButton_Bottom&&Key(TEXT("jump"))==EKeys::Gamepad_FaceButton_Top,TEXT("use and jump distinct"));
 Check(Key(TEXT("shutter"))==EKeys::Gamepad_RightTrigger&&Key(TEXT("zoom"))==EKeys::Gamepad_LeftTrigger,TEXT("camera triggers"));
 if(Pad.IsValid())
 {
  TGuardValue<bool> Active(Pad->bActive,true);
  Pad->Left=FVector2D(0,1);Check(Move().Y==-1,TEXT("stick up walks forwards"));
  Pad->Left=FVector2D(.1,1);Pad->RT=Pad->LT=0;Check(Drive().IsNearlyZero(),TEXT("unused vertical stick cannot amplify steering drift"));
  Pad->RT=1;Pad->LT=0;Check(Drive().Y==1,TEXT("RT drives forwards"));
  Pad->RT=0;Pad->LT=1;Check(Drive().Y==-1,TEXT("LT brakes and reverses"));
  Pad->Right=FVector2D(1,1);const FVector2D A=Look(1./60,1,false),B=Look(1./30,1,false);
  Check((A*2-B).IsNearlyZero(),TEXT("look independent of frame rate"));
  Check(Look(.016,1,false).Y==-Look(.016,1,true).Y,TEXT("separate pad invert"));
  Pad->Held.Add(EKeys::Gamepad_FaceButton_Bottom);Pad->Clear(FSlateApplication::Get());
  Check(Move().IsNearlyZero()&&Look(.016,1,false).IsNearlyZero()&&Drive().IsNearlyZero()&&!Down(EKeys::Gamepad_FaceButton_Bottom),TEXT("disconnect and focus loss clear held input"));
 }
 if(Pad.IsValid())
 {
  TGuardValue<bool> Active(Pad->bActive,true);
  Pad->WaitRT=true;Pad->Held.Add(EKeys::Gamepad_RightTrigger);Pad->Suppressed.Add(EKeys::Gamepad_RightTrigger);
  Pad->Button(EKeys::Gamepad_RightTrigger,false);Pad->Button(EKeys::Gamepad_RightTrigger,true);
  Check(!Down(EKeys::Gamepad_RightTrigger)&&!Pad->Pending.Contains(EKeys::Gamepad_RightTrigger),TEXT("UI trigger must return fully neutral before shutter"));
  Pad->Clear(FSlateApplication::Get());
 }
 // PADALL-20261201: the kit layer's mapping, the page keys and the pin order (pure; no pad needed)
 {
  bool bLayer=true;TSet<FKey> Seen;
  for(const TCHAR* A:{TEXT("tape"),TEXT("sample"),TEXT("throw"),TEXT("channel"),TEXT("counter")})
  {
   bool bFound=false;
   for(const FKey& B:{EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_FaceButton_Right,EKeys::Gamepad_FaceButton_Left,EKeys::Gamepad_FaceButton_Top,EKeys::Gamepad_DPad_Up,EKeys::Gamepad_DPad_Down})
    if(ChordAction(B)==FName(A)){bFound=ChordOf(B).IsValid()&&ChordOf(B).IsGamepadKey()&&!Seen.Contains(ChordOf(B));Seen.Add(ChordOf(B));}
   bLayer&=bFound&&!Key(A).IsValid();
  }
  Check(bLayer,TEXT("every kit action without a button of its own has one LB pair, a pad key of its own"));
  Check(ChordAction(EKeys::Gamepad_FaceButton_Top)==FName(TEXT("channel"))&&ChordAction(EKeys::Gamepad_FaceButton_Left)==FName(TEXT("throw"))&&ChordAction(EKeys::Gamepad_DPad_Down)==FName(TEXT("walkie")),
   TEXT("LB+Y turns the walkie channel, LB+X throws, LB+D-pad Down talks on the walkie"));
  Check(!ChordOf(EKeys::Gamepad_RightTrigger).IsValid()&&!ChordOf(EKeys::Gamepad_LeftShoulder).IsValid()&&!ChordOf(EKeys::Gamepad_Special_Right).IsValid(),TEXT("triggers, LB itself and Menu are not on the layer"));
  bool bApart=true;for(const FKey& C:Seen)for(const TCHAR* A:{TEXT("use"),TEXT("alt"),TEXT("camera"),TEXT("jump"),TEXT("light"),TEXT("radio"),TEXT("notebook"),TEXT("board"),TEXT("pause")})bApart&=Key(A)!=C;
  Check(bApart,TEXT("no layer key is any action's own button"));
  if(PadAll())
  {
   Check(Chord(TEXT("channel"))==ChordOf(EKeys::Gamepad_FaceButton_Top)&&Label(TEXT("channel"))==TEXT("LB + Y")&&Label(TEXT("walkie"))==TEXT("DPAD DOWN"),TEXT("PadAll: the layer's pair is the action's pad key and hint; the walkie keeps D-pad Down"));
   Check(PageStep(EKeys::Gamepad_DPad_Left)==-1&&PageStep(EKeys::Gamepad_LeftShoulder)==-1&&PageStep(EKeys::Gamepad_DPad_Right)==1&&PageStep(EKeys::Gamepad_RightShoulder)==1&&PageStep(EKeys::Gamepad_FaceButton_Bottom)==0&&PageStep(EKeys::Right)==0,
    TEXT("PadAll: D-pad left/right and LB/RB turn pages, nothing else does"));
  }
  const TArray<FVector2D> Pins={FVector2D(300,110),FVector2D(40,100),FVector2D(500,20),FVector2D(80,300)};
  const bool bOrder=NextPoint(Pins,FVector2D(-1,-1),1)==2&&NextPoint(Pins,FVector2D::ZeroVector,1,2)==1&&NextPoint(Pins,FVector2D::ZeroVector,1,1)==0&&NextPoint(Pins,FVector2D::ZeroVector,1,0)==3
   &&NextPoint(Pins,FVector2D::ZeroVector,1,3)==2&&NextPoint(Pins,FVector2D::ZeroVector,-1,2)==3&&NextPoint(Pins,FVector2D(200,105),1)==0&&NextPoint(Pins,FVector2D(200,105),-1)==1
   &&NextPoint({},FVector2D::ZeroVector,1)==INDEX_NONE;
  Check(bOrder,TEXT("the pin jump goes in reading order, wraps both ways and starts after the pointer"));
  // two pins 5 px apart (and two on one spot) each take their turn: the jump goes by index, not by distance to the pointer
  const TArray<FVector2D> Close={FVector2D(100,100),FVector2D(105,100),FVector2D(105,100),FVector2D(300,100)};
  int32 Cur=NextPoint(Close,FVector2D(-1,-1),1);TArray<int32> Visited;
  for(int32 I=0;I<5;++I){Visited.Add(Cur);Cur=NextPoint(Close,Close[Cur],1,Cur);}
  Check(Visited==TArray<int32>({0,1,2,3,0}),TEXT("pins close together do not trap the pin jump"));
  // PAD-ALDERETE-20261202 (FELT-0212): the Alderete path's pad gaps. The long lens steps on D-pad Down (the wheel's step) and wraps to the
  // plain lens; D-pad Down's walkie keeps its LB pair, D-pad Up stays the light (the flash while raised, the gun's lamp in INVASION); the
  // case board's VIEW (carry a card) and the map's R3 are no action's own button and on no layer; the hints fall back to the keyboard's words.
  {
   const double Max=135./50.,Step=.34;double Z=1;TArray<double> Lens;
   for(int32 I=0;I<6;++I){Z=PadZoomNext(Z,Max,Step);Lens.Add(Z);}
   const bool bSteps=Lens[0]>1.4&&Lens[0]<1.5&&Lens[1]>Lens[0]&&Lens[2]>Lens[1]&&Lens[3]==Max&&Lens[4]==1.&&Lens[5]==Lens[0]
    &&PadZoomNext(std::numeric_limits<double>::quiet_NaN(),Max,Step)==Lens[0]&&PadZoomNext(9.,Max,Step)==1.&&PadZoomNext(1.,1.,Step)==1.;
   Check(bSteps,TEXT("PAD-ALDERETE: D-pad Down steps the long lens in the wheel's steps to 135 mm, then back to the plain lens"));
   Check(ChordOf(EKeys::Gamepad_DPad_Down).IsValid()&&ChordAction(EKeys::Gamepad_DPad_Down)==FName(TEXT("walkie"))&&Key(TEXT("light"))==EKeys::Gamepad_DPad_Up,
    TEXT("PAD-ALDERETE: with the lens taking D-pad Down while raised, the walkie keeps LB + D-pad Down; D-pad Up stays the light"));
   // VIEW is the notebook's in play (Key("notebook")); on the case board, a modal, the HUD's action loop does not ask the notebook and the
   // board's own key handler takes VIEW first (SS47Board::OnKeyDown): that is the rule held here, with no LB pair on VIEW or R3
   bool bRule=Key(TEXT("notebook"))==EKeys::Gamepad_Special_Left&&!ChordOf(EKeys::Gamepad_Special_Left).IsValid()&&!ChordOf(EKeys::Gamepad_RightThumbstick).IsValid();
   for(const TCHAR* A:{TEXT("use"),TEXT("alt"),TEXT("camera"),TEXT("jump"),TEXT("light"),TEXT("radio"),TEXT("map"),TEXT("describe"),TEXT("board"),TEXT("pause"),TEXT("zoom"),TEXT("shutter")})
    bRule&=Key(A)!=EKeys::Gamepad_Special_Left;
   Check(bRule,TEXT("PAD-ALDERETE: VIEW is the notebook's in play and nothing else's; on the case board (a modal, its own handler first) it carries a card; VIEW and R3 are on no LB pair"));
   Check(LensStepTakes(true,true,true,true,false)&&!LensStepTakes(true,true,true,true,true)&&!LensStepTakes(false,true,true,true,false)&&!LensStepTakes(true,false,true,true,false)&&!LensStepTakes(true,true,false,true,false)&&!LensStepTakes(true,true,true,false,false),
    TEXT("PAD-ALDERETE: D-pad Down is the lens's only with the camera raised, the lens had, in play and LB not held (LB + D-pad Down stays the walkie)"));
   if(!UsingGamepad())Check(Hint(TEXT("click"),TEXT("press A"))==TEXT("click")&&Hint(TEXT("Esc"),TEXT("Menu"))==TEXT("Esc"),TEXT("PAD-ALDERETE: without a pad in use the darkroom's words are the keyboard's, as before"));
  }
 }
 // PADALL-20261201: the layer's press and release, on the live pad state (in play only: a menu holds the pad keys)
 if(Pad.IsValid()&&PadAll()&&ChordsOn()&&!Pad->Menu()&&!S47Startup::Blocking())
 {
  TGuardValue<bool> Active(Pad->bActive,true);
  FPad& P=*Pad;const FKey LB=EKeys::Gamepad_LeftShoulder,Y=EKeys::Gamepad_FaceButton_Top,X=EKeys::Gamepad_FaceButton_Left;
  P.Clear(FSlateApplication::Get());
  P.Button(LB,true);P.Button(Y,true);
  const bool bPair=P.Pending.Contains(ChordOf(Y))&&!P.Pending.Contains(Y)&&!P.Pending.Contains(LB);
  P.Button(Y,false);P.Button(LB,false);
  const bool bNoBook=!P.Pending.Contains(LB)&&!P.Held.Contains(ChordOf(Y));
  P.Pending.Reset();P.Button(LB,true);const bool bNotOnPress=!P.Pending.Contains(LB);P.Button(LB,false);
  const bool bTap=bNotOnPress&&P.Pending.Contains(LB);
  P.Pending.Reset();P.Button(LB,true);P.Button(X,true);P.Button(LB,false);
  const bool bHold=P.Held.Contains(ChordOf(X))&&P.ChordOwned.Contains(X)&&!P.Pending.Contains(X)&&!P.Pending.Contains(LB);
  P.Button(X,false);
  const bool bLet=!P.Held.Contains(ChordOf(X))&&!P.Held.Contains(X)&&P.ChordOwned.IsEmpty();
  P.Button(LB,true);P.Button(X,true);P.Clear(FSlateApplication::Get());
  const bool bReset=P.ChordOwned.IsEmpty()&&!P.bLBArmed&&!P.bChordUsed&&P.Held.IsEmpty();
  Check(bPair&&bNoBook,TEXT("LB+Y is the channel's key alone: no Y, no notebook"));
  Check(bTap,TEXT("LB alone opens the notebook on release, not on press"));
  Check(bHold&&bLet,TEXT("LB+X stays the throw's key while X is held, even after LB is let go"));
  Check(bReset,TEXT("focus loss and disconnect clear the layer"));
  // a pair held while a menu came and went (SyncMenu suppresses all held keys): letting go frees the pair's key as well
  P.Clear(FSlateApplication::Get());
  P.Button(LB,true);P.Button(Y,true);P.MenuChanged();P.Suppressed=P.Held;P.Button(Y,false);P.Button(LB,false);
  const bool bFreed=P.Suppressed.IsEmpty()&&!P.Pending.Contains(LB);
  P.Pending.Reset();P.Button(LB,true);P.Button(Y,true);
  const bool bAgain=P.Pending.Contains(ChordOf(Y))&&P.Held.Contains(ChordOf(Y))&&!P.Suppressed.Contains(ChordOf(Y));
  P.Button(Y,false);P.Button(LB,false);
  Check(bFreed&&bAgain,TEXT("a pair held across a menu is whole again on the next press; that LB opens no notebook"));
  // LB with a button off the layer (RB, D-pad side, a trigger, a stick click) is still a modifier: no notebook on release
  bool bModifier=true;
  for(const FKey& Other:{EKeys::Gamepad_RightShoulder,EKeys::Gamepad_DPad_Left,EKeys::Gamepad_RightTrigger,EKeys::Gamepad_RightThumbstick})
  {
   P.Pending.Reset();P.Button(LB,true);P.Button(Other,true);P.Button(Other,false);P.Button(LB,false);
   bModifier&=!P.Pending.Contains(LB);
  }
  Check(bModifier,TEXT("LB with RB, the D-pad, a trigger or a stick click opens no notebook"));
  P.Clear(FSlateApplication::Get());
 }
 else Out.Add(TEXT("skip xbox LB layer press and release: no pad, PadAll 0 or a menu holds the pad keys"));
 return Ok;
}
