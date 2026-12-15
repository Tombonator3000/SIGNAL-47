#include "S47DevWaves.h"
#include "S47AlienAI.h"
#include "S47Flashlight.h"
#include "S47FxPass.h"
#include "S47InvasionStage.h"
#include "S47InvasionChip.h"
#include "S47InvasionHud.h"
#include "SS47Widgets.h"
#include "S47InvasionTaken.h"
#include "S47InvasionExtras.h"
#include "S47InvasionSneak.h"
#include "S47AlienPath.h"
#include "S47AlienPathWorld.h"
#include "S47ThreatNavigation.h"
#include "S47InvasionVoices.h"
#include "S47Night.h"
#include "S47TripoNew.h"
#include "DrawDebugHelpers.h"
#include "NiagaraComponent.h"
#include "S47Abduction.h"
#include "S47AlienInPlay.h"
#include "S47TallOne.h"
#include "S47PaleOne.h"
#include "S47SmallOne.h"
#include "S47AlienSense.h"
#include "S47Dossier.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47Omen.h"
#include "S47Rhythm.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47Away.h"
#include "S47DevEvents.h"
#include "S47DevFreeform.h"
#include "S47EastWing.h"
#include "S47DoorLoop.h"
#include "S47FarmSite.h"
#include "S47FieldCamera.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformWorld.h"
#include "S47Gamepad.h"
#include "S47Handling.h"
#include "S47IndoorDread.h"
#include "S47Keys.h"
#include "S47Main.h"
#include "S47PaleBody.h"
#include "S47Picture.h"
#include "S47Phones.h"
#include "S47RoswellMotion.h"
#include "S47RoswellWorld.h"
#include "S47ScriptPlayer.h"
#include "S47Taken.h"
#include "S47Theme.h"
#include "S47Three.h"
#include "S47TripoCreature.h"
#include "S47UI.h"
#include "S47Unlocks.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WeekCase.h"
#include "S47World.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/DecalComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "UnrealClient.h"
#include "Widgets/SLeafWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47DevWaves,Log,All);

// DEV TOY (Tom, 13 November 2026): the F10 wave shooter at SARO. See S47DevWaves.h. Nothing here is part of the game: it is started
// only from the F10 line, holds the night while it runs (FS47DevWaves::On, asked where the director's camera is asked) and gives
// the player back as they stood. It uses the aliens' own bodies and motion (FS47PaleBody, FS47RoswellMotion). The gun is our own
// (ArtSource/DevWaves/build_carbine.py, /Game/Signal47/Dev/Waves); its feel is code: springs for the kick, the sway and the landing,
// a reload in beats, casings and chips that fall, soft sprites for flash, smoke, dust and the aliens' light.

// One alien body of the shooter: built once on the web actor's root (as the F10 "Eye glint" bodies are), out or put away.
struct FS47DevWaveBody
{
 FS47PaleBody Body;
 FS47RoswellMotion Motion;
 S47DevWaves::EKind Kind=S47DevWaves::EKind::Pale;
 bool bOut=false;
 FVector At=FVector::ZeroVector; // the feet, scene metres
 FVector Scale0=FVector::OneVector; // its root's own scale, given back when it is put away
 // Fall: below 0 on its feet, else seconds since it was shot down. Arrive: seconds until it stands where its light is.
 double Yaw=0,Clock=0,Travelled=0,Speed=0,TouchWait=0,Stagger=0,StaggerRest=0,Fall=-1,Blocked=0,Steer=0,SteerLeft=0,Arrive=0,Flank=0,PaceK=1,MoteWait=0;
 S47DevWaves::FSpring Lean,Twist; // struck: back and round with the round, and up again
 int32 Hp=1;
 bool bFizzed=false;
 // ALIEN-AI-20261116: its brain (S47AlienAI.h) and what it wants this step; what it sees and where it can stand behind something
 S47AlienAI::FBrain Brain;
 S47AlienAI::FIntent Intent;
 S47AlienAI::FKnown Known; // ALIEN-AI-RISK-20261120: where it last perceived the player
 bool bStruckNow=false,bSee=true,bCoverOk=false;
 bool bVoiced=false; // INVASION-VOICES-20261116: it has said that it saw the player
 bool bFledVoiced=false; // AMBIENT2-20261116: Freeform: it has made a sound as it slipped away
 double SeeWait=0,CoverWait=0;
 FVector2D CoverAt=FVector2D::ZeroVector;
 // the death: a fall clip's length (0: the collapse in code) and which way it twists
 double ClipFall=0,Side=1;
 // PLAY-1126-14 (s47.invasion.Anim2): a skinned figure with no fall clip crumples from the pose it was struck in (S47AlienAI::CrumpleAt)
 TArray<FTransform> CrumpleBase;
 bool bCrumple=false,bCrumpleSettled=false;
 // the Nordic and the Cosmic one: a figure baked in its pose (Tom's Tripo model, or its stand-in), its light
 TWeakObjectPtr<UStaticMeshComponent> Statue;
 FVector StatueScale=FVector::OneVector;
 TWeakObjectPtr<UNiagaraComponent> Aura;
 TWeakObjectPtr<UPointLightComponent> AuraLight;
 S47TripoNew::FCosmicGlow Glow;
 bool bGlow=false,bAuraOwn=false;
 // INVASION-R2: the Nordic or the Cosmic one on its own rig (when this build has it imported), else moved as a whole in code
 bool bFigureSkinned=false;
 // the way through the buildings: the doors to pass, which side of the first it heads for, where it heads now; held against a wall
 TArray<int32> Way;
 int32 WayFrom=-2,WayTo=-2,WayStep=0;
 bool bRoute=false;
 FVector2D WayAt=FVector2D::ZeroVector;
 S47AlienAI::FStuck Stuck;
 double SideLeft=0,SideHeading=0;
 // INVASION-PATH-20261124 (S47AlienPath.h): its way over the grid (the points to walk to, which one now, where it led and how
 // long it was), whether a straight walk to the player and to its goal has room, what it goes round for a while, backing off, the
 // wait at a narrow place, and held
 TArray<FVector2D> Trail;
 TArray<S47AlienPath::FAvoid> Avoid;
 int32 TrailAt=0,Respawns=0,NoWays=0;
 FVector2D TrailTo=FVector2D::ZeroVector,PathDir=FVector2D(1,0);
 double TrailAge=0,TrailLen=0,LineWait=0,ForceTrail=0,AvoidLeft=0,BackLeft=0,BackHeading=0,QueueSpent=0;
 bool bTrail=false,bLine=false,bGoalLine=false,bPathing=false,bQueued=false,bNoPath=false;
 S47AlienPath::FStuck Held;
 // -S47InvasionPathTest: sent to a place instead of at the player
 bool bTestGoal=false,bTestDone=false;
 FVector2D TestGoal=FVector2D::ZeroVector;
 double TestT=0;
 void PathReset()
 {
  Trail.Reset();Avoid.Reset();TrailAt=0;Respawns=0;NoWays=0;TrailAge=TrailLen=LineWait=ForceTrail=AvoidLeft=BackLeft=QueueSpent=0;
  bTrail=bLine=bGoalLine=bPathing=bQueued=bNoPath=false;Held=S47AlienPath::FStuck();bTestGoal=bTestDone=false;TestT=0;
 }
};

// INVASION-PATH-20261124, ALIEN-PATH-20261124: the grid of the place for this frame (the shared one), how many ways may be looked
// for this frame; the developer's run.
struct FS47InvasionPathing
{
 const S47AlienPath::FGrid* Grid=nullptr; // this frame's (FS47AlienPathWorld::Use), null: not read yet, or none here
 int32 Budget=0,Searches=0,NoWay=0;
 double LogWait=0;
 // -S47InvasionPathTest
 int32 TestStage=0,TestGoal=0,TestSent=0,TestArrived=0,TestSentAll=0,TestArrivedAll=0,TestHeldAll=0,TestPerWay=1;
 double TestT=0,TestSlowest=0,TestLimit=90;
 bool bTestDone=false;
};

// INVASION-R2 (Tom 16 Nov, d77): the arena's rooms and its doors, for where one may come out and for the way through; and the
// doors as they stood, given back when INVASION ends (the web's six doors of SARO, the east wing's three).
struct FS47InvasionNav
{
 FString Area;
 TArray<S47AlienAI::FRoom> Rooms;
 TArray<S47AlienAI::FPortal> Portals;
 TMap<FString,bool> WebDoors;
 bool bWebHeld=false,bWingHeld=false;
};

// What the screen reads: written by the shooter each step, read by the widget (which never touches the shooter itself).
struct FS47DevWaveHud
{
 S47DevWaves::EPhase Phase=S47DevWaves::EPhase::Off;
 int32 Wave=1,Left=0,Score=0,Health=100,Mag=0,Reserve=0,Times=1,Kills=0,Best=0,Heads=0;
 float Gap=8,Shown=1,Reload=0,HitK=0,KillK=0,HurtK=0,LowK=0,Pulse=0,CardK=0,CardT=0,GotK=0,DeadLeft=0;
 float HurtAt[3]={0,0,0},HurtDeg[3]={0,0,0}; // up to three marks: what is left of each, and where from (degrees clockwise from ahead)
 FString Card,CardSub,Got,GunLabel=TEXT("SARO SEC-7 CARBINE");
 int32 Cap=30;
 bool bCrate=false,bBot=false,bHeadKill=false;
 float CrateDeg=0,CrateM=0;
};

// One soft sprite: a plane turned to the eye, a glow (added light) or a puff (smoke, dust).
struct FS47DevWaveSprite
{
 TWeakObjectPtr<UStaticMeshComponent> Comp;
 TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
 bool bLive=false,bAlong=false,bVel=false;
 FVector Pos=FVector::ZeroVector,Vel=FVector::ZeroVector,Axis=FVector::ForwardVector; // Unreal centimetres
 FLinearColor Tint=FLinearColor::White;
 double Age=0,Life=1,Size0=10,Size1=10,Len0=0,Len1=0,Bright=1,Alpha=0,Gravity=0,Drag=0,Pow=1,Delay=0;
};

// One small thing that flies and falls: a casing, a chip.
struct FS47DevWaveBit
{
 TWeakObjectPtr<UStaticMeshComponent> Comp;
 TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
 bool bLive=false;
 FVector Pos=FVector::ZeroVector,Vel=FVector::ZeroVector,Size=FVector::OneVector;
 FRotator Rot=FRotator::ZeroRotator,Spin=FRotator::ZeroRotator;
 double Age=0,Life=3,Ground=0,Bounce=.35;
 int32 Hits=0;
 FString Tink;
 float TinkGain=0;
};

// One mark a round leaves: a decal that fades.
struct FS47DevWaveMark
{
 TWeakObjectPtr<UDecalComponent> Comp;
 TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
 double Age=0,Life=0,Alpha=0;
};

namespace S47DevWavesLocal
{
 const TCHAR* const HoldName=TEXT("devwaves");
 const TCHAR* const MenuGroup=TEXT("INVASION (wave shooter)");
 const TCHAR* const AssetRoot=TEXT("/Game/Signal47/Dev/Waves/");
 // The SARO yard, as F10's "Go: SARO yard".
 constexpr double YardX=7,YardZ=19;
 constexpr double FallSeconds=.5,LieSeconds=.35,GoneSeconds=.95,ArriveSeconds=.9;
 constexpr int32 MostBodies=14;
 // No alien runs faster than this share over its kind's pace, and none lunges harder than this at the end (so wave 1 stays slower than the player's run).
 constexpr double PaceSpread=.12,LungeTimes=1.12;
 // The gun's own centimetres: x ahead, y right, z up, the origin on the sight line at the rear ring (as the model is built).
 const FVector MuzzleAt(66.,0.,-5.5),PortAt(9.5,2.4,-4.1),LampAt(48.4,0.,-9.9),MagPivot(12.2,0.,-9.2);

 FS47DevWaves*& Live(){static FS47DevWaves* P=nullptr;return P;}
 // ALIEN-INPLAY-20261120: the owner of an encounter in a normal night under way (S47AlienInPlay::Live)
 FS47DevWaves*& PlayLive(){static FS47DevWaves* P=nullptr;return P;}
 inline double Rnd(){return double(FMath::FRand());}
 inline double Rnd(double A,double B){return A+(B-A)*double(FMath::FRand());}

 // -S47DevWaves=play: a person plays (no bot): the title's WAVES (DEV) line relaunches a Freeform test run with this, and the shooter
 // starts as soon as the night is in the player's hands. Never in a self-test.
 bool PlayFlag()
 {
  static const bool bPlay=[]
  {
   const TCHAR* Cmd=FCommandLine::Get();
   FString V;
   return FParse::Value(Cmd,TEXT("S47DevWaves="),V)&&V.Equals(TEXT("play"),ESearchCase::IgnoreCase)&&!FParse::Param(Cmd,TEXT("S47SelfTest"));
  }();
  return bPlay;
 }

 // D76-MENU: the title's WAVES (DEV) in this process (FS47DevWaves::PlayNow), as -S47DevWaves=play; and StepAuto's own wait,
 // started again with each wish
 bool& Asked(){static bool b=false;return b;}
 struct FAutoWait{bool bDone=false;double Waited=0,Told=0;};
 FAutoWait& AutoWait(){static FAutoWait W;return W;}

 bool AutoFlag()
 {
  // (the command line does not change: read once, not every frame)
  static const bool bAuto=[]
  {
   const TCHAR* Cmd=FCommandLine::Get();
   FString V;
   return FParse::Value(Cmd,TEXT("S47DevWaves="),V)&&V.Equals(TEXT("auto"),ESearchCase::IgnoreCase)&&!FParse::Param(Cmd,TEXT("S47SelfTest"));
  }();
  return bAuto;
 }

 // A run nobody plays, or one that tries every F10 line by itself: the shooter is never started there (but for -S47DevWaves=auto,
 // which asks for exactly that).
 bool NobodyPlays()
 {
  const TCHAR* Cmd=FCommandLine::Get();
  FString Dir;
  if(FParse::Param(Cmd,TEXT("S47SelfTest"))||FParse::Value(Cmd,TEXT("S47DevSweep="),Dir)||FParse::Value(Cmd,TEXT("S47DevEventsContract="),Dir)||FParse::Value(Cmd,TEXT("S47DevProof="),Dir)||FParse::Value(Cmd,TEXT("S47ShotStills="),Dir))return true;
  if(AutoFlag()||PlayFlag()||Asked()||S47AlienPath::TestFlag())return false;
  return FApp::IsUnattended()||FParse::Param(Cmd,TEXT("unattended"))||FParse::Param(Cmd,TEXT("S47SmokeTest"));
 }

 const TCHAR* KindName(S47DevWaves::EKind K) { return S47AlienAI::KindName(K); }
 const S47DevWaves::FArena& ArenaAt(int32 I) { const TArray<S47DevWaves::FArena>& A=S47DevWaves::Arenas(); return A[FMath::Clamp(I,0,A.Num()-1)]; }

 // What a round struck, by the names of the thing and what it is made of (the world has no physical materials).
 enum class ESurf:uint8{Dirt,Metal,Stone};
 ESurf SurfOf(const FHitResult& Hit)
 {
  FString Name;
  if(const UPrimitiveComponent* C=Hit.GetComponent())
  {
   Name=C->GetName();
   if(const UMaterialInterface* Mat=C->GetMaterial(0))Name+=TEXT(" ")+Mat->GetName();
  }
  Name=Name.ToLower();
  static const TCHAR* const Metal[]={TEXT("metal"),TEXT("steel"),TEXT("iron"),TEXT("tin"),TEXT("alu"),TEXT("rust"),TEXT("galv"),TEXT("dish"),TEXT("truck"),TEXT("pipe"),TEXT("fence"),TEXT("tank"),TEXT("antenna"),TEXT("sign"),TEXT("door"),TEXT("barrel"),TEXT("chrome"),TEXT("jeep"),TEXT("mast")};
  for(const TCHAR* K:Metal)if(Name.Contains(K))return ESurf::Metal;
  static const TCHAR* const Dirt[]={TEXT("sand"),TEXT("dirt"),TEXT("ground"),TEXT("soil"),TEXT("gravel"),TEXT("terrain"),TEXT("desert"),TEXT("grass"),TEXT("relief"),TEXT("caliche")};
  for(const TCHAR* K:Dirt)if(Name.Contains(K))return ESurf::Dirt;
  return Hit.ImpactNormal.Z>.7?ESurf::Dirt:ESurf::Stone;
 }

 // The shooter's screen, in the look of the game's own panels: terminal type, amber and phosphor on the night, nothing but what
 // the hand needs. Painted, not laid out: the crosshair opens with the spread, the marks fade by themselves. It takes no clicks.
 class SS47DevWavesHud:public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SS47DevWavesHud){}
   SLATE_ARGUMENT(TSharedPtr<FS47DevWaveHud>,Source)
  SLATE_END_ARGS()
  void Construct(const FArguments& InArgs)
  {
   Source=InArgs._Source;
   SetVisibility(EVisibility::HitTestInvisible);
  }
  virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(1920,1080);}
  virtual int32 OnPaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Cull,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& InStyle,bool bParentEnabled) const override
  {
   using namespace S47Theme;
   using S47DevWaves::EPhase;
   const FS47DevWaveHud* H=Source.Get();
   if(!H||H->Phase==EPhase::Off||!FSlateApplication::IsInitialized())return Layer;
   const FVector2f Sz=FVector2f(G.GetLocalSize());
   const FVector2f Mid=Sz*.5f;
   const TSharedRef<FSlateFontMeasure> Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
   // Words at a point (Align 0: from it, .5: about it, 1: up to it), with a dark copy under them so they read on any ground.
   const auto Words=[&](const FString& S,const FSlateFontInfo& Font,FVector2f At,float Align,const FLinearColor& Col)
   {
    const FVector2f Ext(Measure->Measure(S,Font));
    At.X-=Ext.X*Align;
    FSlateDrawElement::MakeText(Out,Layer+3,G.ToPaintGeometry(Ext+FVector2f(6,6),FSlateLayoutTransform(At+FVector2f(Px(1.5f),Px(1.5f)))),S,Font,ESlateDrawEffect::None,Night(Col.A*.9f));
    FSlateDrawElement::MakeText(Out,Layer+4,G.ToPaintGeometry(Ext+FVector2f(6,6),FSlateLayoutTransform(At)),S,Font,ESlateDrawEffect::None,Col);
    return Ext;
   };
   const auto Stroke=[&](const FVector2f& A,const FVector2f& B,const FLinearColor& Col,float Thick,int32 L)
   {
    TArray<FVector2f> P;
    P.Add(A);P.Add(B);
    FSlateDrawElement::MakeLines(Out,L,G.ToPaintGeometry(),MoveTemp(P),ESlateDrawEffect::None,Col,true,Thick);
   };
   const bool bDead=H->Phase==EPhase::Dead;
   // ---- low health and the blow: the edges close in and redden (a slow pulse, never a flash) ----
   {
    const float Dark=FMath::Clamp(.55f*H->LowK+.25f*H->HurtK+(bDead?.6f:0.f),0.f,.8f);
    if(Dark>.01f)Vignette(Out,Layer,G,.5f,Dark);
    const float Red=FMath::Clamp(.34f*H->HurtK+(.1f+.07f*H->Pulse)*H->LowK,0.f,.5f);
    if(Red>.005f)
    {
     TArray<TPair<float,FLinearColor>> In,Back;
     In.Emplace(0.f,Neon(Red));In.Emplace(1.f,Neon(0.f));
     Back.Emplace(0.f,Neon(0.f));Back.Emplace(1.f,Neon(Red));
     Gradient(Out,Layer+1,G,FVector2f(0,0),FVector2f(Sz.X*.2f,Sz.Y),In,true);
     Gradient(Out,Layer+1,G,FVector2f(Sz.X*.8f,0),FVector2f(Sz.X*.2f,Sz.Y),Back,true);
     Gradient(Out,Layer+1,G,FVector2f(0,0),FVector2f(Sz.X,Sz.Y*.2f),In,false);
     Gradient(Out,Layer+1,G,FVector2f(0,Sz.Y*.8f),FVector2f(Sz.X,Sz.Y*.2f),Back,false);
    }
   }
   // ---- where the blow came from ----
   for(int32 I=0;I<3;++I)if(H->HurtAt[I]>.01f)
   {
    const float A=FMath::DegreesToRadians(H->HurtDeg[I]),K=FMath::Clamp(H->HurtAt[I],0.f,1.f);
    const FVector2f Dir(FMath::Sin(A),-FMath::Cos(A)),Side(-Dir.Y,Dir.X);
    const FVector2f Base=Mid+Dir*Px(150);
    Triangle(Out,Layer+2,G,Base+Dir*Px(34),Base-Side*Px(46),Base+Side*Px(46),Neon(.62f*K));
    Triangle(Out,Layer+2,G,Base+Dir*Px(20),Base-Side*Px(26),Base+Side*Px(26),Night(.55f*K));
   }
   // ---- the crosshair: four strokes that open with the spread, gone down the sights ----
   if(!bDead&&H->Shown>.02f)
   {
    const float Gap=Px(H->Gap),Len=Px(9);
    const FLinearColor Col=Paper(.92f*H->Shown),Under=Night(.75f*H->Shown);
    for(const FVector2f& D:{FVector2f(1,0),FVector2f(-1,0),FVector2f(0,1),FVector2f(0,-1)})
    {
     Stroke(Mid+D*(Gap-Px(1)),Mid+D*(Gap+Len+Px(1)),Under,Px(4.5f),Layer+2);
     Stroke(Mid+D*Gap,Mid+D*(Gap+Len),Col,Px(2),Layer+3);
    }
    Fill(Out,Layer+3,G,Mid-FVector2f(Px(1.2f),Px(1.2f)),FVector2f(Px(2.4f),Px(2.4f)),Col);
   }
   // ---- struck, and down: four ticks round the middle (white; red and wider for a kill, amber for one in the head) ----
   {
    const auto Ticks=[&](float K,float R0,float Len,float Thick,const FLinearColor& Col)
    {
     for(const FVector2f& D:{FVector2f(1,1),FVector2f(-1,1),FVector2f(1,-1),FVector2f(-1,-1)})
     {
      const FVector2f N=D*.7071f;
      Stroke(Mid+N*(R0-Px(1)),Mid+N*(R0+Len+Px(1)),Night(.8f*K),Thick+Px(2.5f),Layer+3);
      Stroke(Mid+N*R0,Mid+N*(R0+Len),Col,Thick,Layer+4);
     }
    };
    if(H->KillK>.01f)Ticks(H->KillK,Px(8.f+10.f*(1.f-H->KillK)),Px(13),Px(3),H->bHeadKill?Amber(H->KillK):Neon(H->KillK));
    else if(H->HitK>.01f)Ticks(H->HitK,Px(6.f+5.f*(1.f-H->HitK)),Px(8),Px(2),Paper(H->HitK));
   }
   // INVASION-HUD-20261116 (Tom 16 Nov, d77: «for mye tekst oppå hverandre»): one 1986 camcorder screen in four fixed corners and
   // the card between, every word in the field camera's own 5x7 dot font (S47InvasionHud). The zones never touch (its self-test).
   namespace IH=S47InvasionHud;
   const IH::FLayout L=IH::Layout(Sz,S47Style::UiScale(),S47Style::ScreenEdge());
   const float K=L.K;
   const auto Line=[&](const FString& S,FVector2f At,float Dot,float Align,const FLinearColor& Col){return IH::Text(Out,Layer+3,G,S,At,Dot*K,Align,Col);};
   // the screen's own words: the OSD's near white, amber for what runs out, phosphor for what was got, red only for danger
   const FLinearColor White=Osd(.95f);
   // ---- top left: the wave, its state, the score; small under them the streak, what was got, the crate ----
   {
    FVector2f At=L.Wave.Min;
    Line(FString::Printf(TEXT("WAVE %02d"),H->Wave),At,L.WaveDot,0.f,White);
    At.Y+=(7.f*L.WaveDot+8.f)*K;
    Line(H->Phase==EPhase::Fight?FString::Printf(TEXT("HOSTILES %02d"),H->Left):H->Phase==EPhase::Banner?FString(TEXT("STAND BY")):FString(TEXT("DOWN")),At,L.StateDot,0.f,H->Phase==EPhase::Fight?Amber(.95f):Mute(.95f));
    At.Y+=(7.f*L.StateDot+10.f)*K;
    Line(FString::Printf(TEXT("SCORE %06d"),H->Score),At,L.StateDot,0.f,White);
    At.Y+=(7.f*L.StateDot+8.f)*K;
    int32 Smalls=0; // (three at most: the zone is measured for three)
    const auto Small=[&](const FString& S,const FLinearColor& Col){if(++Smalls>3)return;Line(S.Left(L.SmallChars),At,L.SmallDot,0.f,Col);At.Y+=(7.f*L.SmallDot+6.f)*K;};
    if(H->Times>1)Small(FString::Printf(TEXT("STREAK x%d"),H->Times),Amber(.95f));
    if(H->GotK>.01f&&!H->Got.IsEmpty())Small(H->Got,Phos(FMath::Min(1.f,H->GotK)));
    if(H->bCrate&&!bDead)Small(FString::Printf(TEXT("SUPPLY CRATE %d M"),FMath::RoundToInt32(H->CrateM)),Phos(.95f));
    if(H->bBot)Small(TEXT("BOT AT THE TRIGGER"),Mute(.8f));
   }
   // where the crate is: a small mark round the sights
   if(H->bCrate&&!bDead)
   {
    const float A=FMath::DegreesToRadians(H->CrateDeg);
    const FVector2f Dir(FMath::Sin(A),-FMath::Cos(A)),Side(-Dir.Y,Dir.X);
    const FVector2f Base=Mid+Dir*Px(118);
    Triangle(Out,Layer+2,G,Base+Dir*Px(16),Base-Side*Px(9),Base+Side*Px(9),Phos(.8f));
   }
   // ---- top right: only the tape's REC dot, a second on, a second off ----
   {
    const bool bOn=FMath::Fmod(FPlatformTime::Seconds(),2.)<1.2;
    const FVector2f C=(L.Rec.Min+L.Rec.Max)*.5f,R(7.f*K,7.f*K);
    Fill(Out,Layer+2,G,C-R*1.7f,R*3.4f,Neon(bOn?.12f:.04f));
    if(bOn)Fill(Out,Layer+3,G,C-R,R*2.f,Neon(.9f));
   }
   // ---- bottom left: the body ----
   {
    const FLinearColor Col=H->Health>50?White:H->Health>25?Amber(.95f):Neon(.95f);
    const FVector2f At=L.Vitals.Min;
    Line(TEXT("VITALS"),At,L.SmallDot,0.f,Mute(.9f));
    const float Fy=At.Y+(7.f*L.SmallDot+8.f)*K;
    const FVector2f Fig=Line(FString::Printf(TEXT("%03d"),H->Health),FVector2f(At.X,Fy),L.VitalDot,0.f,Col);
    const float Bx=At.X+Fig.X+20.f*K,Bw=236.f*K,Bh=7.f*L.SmallDot*K,By=Fy+7.f*L.VitalDot*K-Bh;
    for(int32 I=0;I<10;++I)
    {
     const bool bOn=H->Health>I*10;
     const float Part=bOn?FMath::Clamp((H->Health-I*10)/10.f,0.f,1.f):0.f;
     const float W=Bw/10.f-3.f*K;
     Fill(Out,Layer+3,G,FVector2f(Bx+I*Bw/10.f,By),FVector2f(W,Bh),Rule(.45f));
     if(bOn)Fill(Out,Layer+4,G,FVector2f(Bx+I*Bw/10.f,By),FVector2f(W*Part,Bh*.74f),Col);
    }
   }
   // ---- bottom right: the reload, the gun's name, the rounds and the magazine ----
   {
    const bool bLow=H->Mag<=FMath::Max(1,H->Cap/4);
    const FLinearColor Col=bLow?Neon(.95f):Amber(.95f);
    const float Xr=L.Gun.Max.X;
    float Y=L.Gun.Min.Y;
    if(H->Reload>.001f)
    {
     Line(TEXT("RELOADING"),FVector2f(Xr,Y),L.SmallDot,1.f,Amber(.95f));
     const float Bw=Px(140)*K/1.2f,By=Y+7.f*L.SmallDot*K+3.f*K;
     Fill(Out,Layer+2,G,FVector2f(Xr-Bw,By),FVector2f(Bw,2.f*K),Rule(.6f));
     Fill(Out,Layer+3,G,FVector2f(Xr-Bw,By),FVector2f(Bw*FMath::Clamp(H->Reload,0.f,1.f),2.f*K),Amber(.95f));
    }
    else if(H->Mag<=0&&H->Reserve<=0)Line(TEXT("NO ROUNDS - CRATE"),FVector2f(Xr,Y),L.SmallDot,1.f,Neon(.95f));
    else if(bLow)Line(TEXT("RELOAD [R]"),FVector2f(Xr,Y),L.SmallDot,1.f,Neon(.9f));
    Y+=(7.f*L.SmallDot+10.f)*K;
    Line(H->GunLabel.Left(18),FVector2f(Xr,Y),L.SmallDot,1.f,Mute(.9f));
    Y+=(7.f*L.SmallDot+10.f)*K;
    // the magazine: its rounds in two columns, emptied from the top
    const float Mw=34.f*K,Mh=66.f*K,Mx=Xr-Mw,My=Y+4.f*K;
    Fill(Out,Layer+2,G,FVector2f(Mx-4.f*K,My-4.f*K),FVector2f(Mw+8.f*K,Mh+8.f*K),Night(.6f));
    const int32 Cap=FMath::Clamp(H->Cap,1,60),Rows=FMath::Max(1,(Cap+1)/2);
    for(int32 I=0;I<Cap;++I)
    {
     const int32 Row=I/2,ColI=I%2;
     const float Py=My+Mh-(Row+1)*(Mh/Rows)+.8f*K;
     Fill(Out,Layer+3,G,FVector2f(Mx+ColI*(Mw/2.f)+K,Py),FVector2f(Mw/2.f-2.f*K,Mh/Rows-1.6f*K),I<H->Mag?Col:Rule(.45f));
    }
    const FVector2f Res=IH::Measure(FString::Printf(TEXT("/ %03d"),H->Reserve),L.ReserveDot*K);
    const float Bottom=My+Mh;
    Line(FString::Printf(TEXT("/ %03d"),H->Reserve),FVector2f(Mx-14.f*K,Bottom-Res.Y),L.ReserveDot,1.f,H->Reserve>0?White:Neon(.9f));
    Line(FString::Printf(TEXT("%02d"),H->Mag),FVector2f(Mx-14.f*K-Res.X-10.f*K,Bottom-7.f*L.MagDot*K),L.MagDot,1.f,Col);
   }
   // ---- the card: the wave coming, or the round lost (in its band under the top left, clear of the sights) ----
   if(H->CardK>.01f&&!H->Card.IsEmpty())
   {
    const float CK=FMath::Clamp(H->CardK,0.f,1.f),Grow=FMath::Clamp(H->CardT/.45f,0.f,1.f),Ease=1.f-(1.f-Grow)*(1.f-Grow);
    const float Top=L.Card.Min.Y,Hgt=L.Card.Max.Y-L.Card.Min.Y,Wide=FMath::Min(L.Card.Max.X-L.Card.Min.X,1100.f*K);
    TArray<TPair<float,FLinearColor>> Band;
    Band.Emplace(0.f,Night(0.f));Band.Emplace(.25f,Night(.66f*CK));Band.Emplace(.75f,Night(.66f*CK));Band.Emplace(1.f,Night(0.f));
    Gradient(Out,Layer+2,G,FVector2f(0,Top),FVector2f(Sz.X,Hgt),Band,true);
    // the tape's dotted rules over and under it, growing out from the middle
    const float RuleW=Wide*.8f*Ease;
    IH::Rule(Out,Layer+3,G,FVector2f(Mid.X-RuleW*.5f,Top+2.f*K),RuleW,2.f*K,Mute(.7f*CK));
    IH::Rule(Out,Layer+3,G,FVector2f(Mid.X-RuleW*.5f,L.Card.Max.Y-4.f*K),RuleW,2.f*K,Mute(.7f*CK));
    float Y=Top+12.f*K;
    Line(H->Card,FVector2f(Mid.X,Y),L.TitleDot,.5f,Osd(.98f*CK));
    Y+=(7.f*L.TitleDot+12.f)*K;
    for(const FString& S:IH::Pack(H->CardSub,Wide,L.CardDot*K,L.CardLines))
    {
     Line(S,FVector2f(Mid.X,Y),L.CardDot,.5f,bDead?Osd(.85f*CK):Amber(.95f*CK));
     Y+=(7.f*L.CardDot+8.f)*K;
    }
    if(bDead)Line(FString::Printf(TEXT("NEW ROUND IN %d  %c  ESC QUITS TO TITLE"),FMath::Max(1,FMath::CeilToInt32(H->DeadLeft)),TCHAR(0x00B7)),FVector2f(Mid.X,L.Card.Max.Y-(12.f+7.f*L.SmallDot)*K),L.SmallDot,.5f,Mute(.95f*CK));
   }
   return Layer+5;
  }
 private:
  TSharedPtr<FS47DevWaveHud> Source;
 };
}

// The gun in the hand and everything it throws out: built at Start, gone at Stop. Places are Unreal centimetres.
struct FS47DevWaveFx
{
 US47Main* M=nullptr;
 TWeakObjectPtr<AS47Walker> Walker;
 TWeakObjectPtr<AS47Web> Web;
 TWeakObjectPtr<UCameraComponent> Cam;
 TArray<TWeakObjectPtr<USceneComponent>> Parts; // everything made here, to be taken down again
 TWeakObjectPtr<USceneComponent> Holder;
 TWeakObjectPtr<UStaticMeshComponent> MagComp,BoltComp,ChargeComp,CrateComp;
 // INVASION-20261116: the carbine's own parts (shown while it is held), each bought shotgun's mesh, and each gun's muzzle (gun cm)
 TArray<TWeakObjectPtr<UStaticMeshComponent>> CarbineParts;
 TWeakObjectPtr<UStaticMeshComponent> GunComp[S47DevWaves::NumWeapons];
 FVector Muzzles[S47DevWaves::NumWeapons];
 FVector MuzzleCm=FVector(66.,0.,-5.5);
 TWeakObjectPtr<UPointLightComponent> MuzzleLight,FillLight;
 TWeakObjectPtr<USpotLightComponent> Lamp,CrateLamp;
 TWeakObjectPtr<UStaticMesh> CubeMesh,CasingMesh,MagMesh;
 TWeakObjectPtr<UMaterialInterface> LitMat,MarkMat;
 TArray<FS47DevWaveSprite> Glows,Softs;
 TArray<FS47DevWaveBit> Bits;
 TArray<FS47DevWaveMark> Marks;
 int32 MarkNext=0,Freeze=0;
 bool bModel=false,bFpFov=false;
 // ---- the hand ----
 S47DevWaves::FSpring KickBack,KickPitch,KickRoll,KickSide,ViewPitch,ViewYaw,Land;
 double Climb=0,ClimbYaw=0,AdsK=0,SprintK=0,ReloadK=0,MoveK=0,BobPhase=0,SwayYaw=0,SwayPitch=0,SwayRoll=0,Retract=0,DeadK=0,BoltPos=0,ShotPulse=0,FpK=1,MuzzleLeft=0,DayK=0,Enclosed=0,EnclosedWait=0,PrevYaw=0,PrevPitch=0;
 float FovK=1;
 FVector PrevPos=FVector::ZeroVector,PlayerVel=FVector::ZeroVector;
 bool bPrevAir=false,bLockedBack=false,bPrevValid=false,bTrigger=false,bMagGone=false;
 // ---- what is given back ----
 TFunction<bool(double,double&,double&,float&)> PrevLayer;
 const void* PrevLayerOwner=nullptr; // GLANCE-20261130: AS47Walker::ViewLayerOwner, given back with the layer
 double PrevMoveScale=1;
 bool bSatSet=false;
 // ---- the crate ----
 FVector CrateAt=FVector::ZeroVector; // scene metres
 bool bCrateOut=false;
 int32 CrateGun=-1; // INVASION-SHOTGUNS: the shotgun in the crate out now (-1: rounds only; S47DevWaves::CrateGun)
 // ---- the sounds ----
 TArray<FString> SoundKeys;
 TSet<FString> BoughtKeys;
 // ---- the bot and the pictures (a run with -S47DevWaves=auto) ----
 bool bBot=false,bBotFire=false,bBotReload=false,bVideoOn=false,bVideoDone=false,bForcedLow=false,bForcedDead=false,bPicturesSaid=false;
 double BotBurst=0,BotRest=0,BotStrafe=1,BotStrafeLeft=0,BotZoom=0,LastSnap=-10,VideoFrom=5,VideoLen=14,VideoAge=0;
 int32 VideoFrame=0;
 FString ShotsDir,VideoDir,Tag;
 TSet<FString> Snapped;

 // Where a point of the gun (its own centimetres) is seen in the world: the gun is drawn with a field of view of its own, which
 // draws it narrower or wider about the view's axis than the world round it.
 FVector GunPoint(const FVector& GunCm) const
 {
  const USceneComponent* H=Holder.Get();
  const UCameraComponent* C=Cam.Get();
  if(!H)return FVector::ZeroVector;
  const FVector World=H->GetComponentTransform().TransformPosition(GunCm);
  if(!C||!bFpFov)return World;
  const FVector InView=C->GetComponentTransform().InverseTransformPosition(World);
  return C->GetComponentTransform().TransformPosition(FVector(InView.X,InView.Y*FpK,InView.Z*FpK));
 }

 // One of the shooter's own sounds (the bought take when it is in this build, else our synthesized one); with neither, a sound the game has.
 void Snd(const TCHAR* Name,const FS47Sound& O,const TCHAR* Else=nullptr) const
 {
  if(!M||!M->Audio)return;
  const FString Key=FString(TEXT("dw:"))+Name;
  if(M->Audio->Buf.Contains(Key))M->Audio->Sfx(Key,O);
  else if(Else)M->Audio->Sfx(Else,O);
 }
 // The bought takes are louder than ours where ours were set by layer: this evens the tails.
 float TailGain(const TCHAR* Name) const { return BoughtKeys.Contains(FString(TEXT("dw:"))+Name)?.7f:1.f; }

 void LoadSounds()
 {
  if(!M||!M->Audio||!M->Audio->Ctx.IsValid())return;
  static const TCHAR* const Names[]={TEXT("shot_transient"),TEXT("shot_body"),TEXT("shot_tail_yard"),TEXT("shot_tail_walls"),TEXT("shot_mech"),TEXT("dry_click"),TEXT("mag_out"),TEXT("mag_in"),
   TEXT("bolt_pull"),TEXT("bolt_release"),TEXT("casing_1"),TEXT("casing_2"),TEXT("casing_3"),TEXT("impact_dirt"),TEXT("impact_metal"),TEXT("impact_concrete"),TEXT("alien_hit"),TEXT("alien_death"),
   TEXT("alien_dissolve"),TEXT("tall_stagger"),TEXT("wave_sting"),TEXT("wave_clear"),TEXT("heartbeat"),TEXT("hit_marker"),TEXT("kill_marker"),TEXT("pickup"),TEXT("player_hurt"),TEXT("ads_in")};
  // Bought takes (Tom's library, never in Git: Content/Licensed) first when they are in this build; ours (Tools/devwaves/make_sounds.py) always.
  const FString Bought=FPaths::ProjectContentDir()/TEXT("Licensed/DevWaves"),Ours=FPaths::ProjectContentDir()/TEXT("DevWaves/Audio");
  const bool bOursOnly=FParse::Param(FCommandLine::Get(),TEXT("S47DevWavesSynth"));
  int32 NumBought=0,NumOurs=0;
  for(const TCHAR* Name:Names)
  {
   const FString Key=FString(TEXT("dw:"))+Name;
   if(M->Audio->Buf.Contains(Key))continue;
   TArray<uint8> Bytes;
   TSharedPtr<FS47AudioBuffer> Buffer;
   bool bBought=false;
   if(!bOursOnly&&FFileHelper::LoadFileToArray(Bytes,*((Bought/Name)+TEXT(".wav")),FILEREAD_Silent)){Buffer=S47Wa::DecodeWav(Bytes);bBought=Buffer.IsValid();}
   if(!Buffer.IsValid()&&FFileHelper::LoadFileToArray(Bytes,*((Ours/Name)+TEXT(".wav")),FILEREAD_Silent))Buffer=S47Wa::DecodeWav(Bytes);
   if(!Buffer.IsValid())continue;
   M->Audio->Buf.Add(Key,Buffer);
   SoundKeys.Add(Key);
   if(bBought){BoughtKeys.Add(Key);++NumBought;}
   else ++NumOurs;
  }
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: %d sounds (%d bought takes, %d our own)"),NumBought+NumOurs,NumBought,NumOurs);
 }
 void DropSounds()
 {
  if(M&&M->Audio)for(const FString& Key:SoundKeys)M->Audio->Buf.Remove(Key);
  SoundKeys.Reset();BoughtKeys.Reset();
 }

 FS47DevWaveSprite* Spark(bool bSoft,const FVector& PosCm,const FVector& VelCm,const FLinearColor& Tint,double Size0,double Size1,double Life,double Bright,double Alpha=0)
 {
  FS47DevWaveSprite* Pick=nullptr;
  for(FS47DevWaveSprite& S:(bSoft?Softs:Glows))
  {
   if(!S.Comp.IsValid())continue;
   if(!S.bLive){Pick=&S;break;}
   if(!Pick||S.Age/S.Life>Pick->Age/Pick->Life)Pick=&S;
  }
  if(!Pick)return nullptr;
  const TWeakObjectPtr<UStaticMeshComponent> C=Pick->Comp;
  const TWeakObjectPtr<UMaterialInstanceDynamic> Mi=Pick->Mid;
  *Pick=FS47DevWaveSprite();
  Pick->Comp=C;Pick->Mid=Mi;
  Pick->bLive=true;Pick->Pos=PosCm;Pick->Vel=VelCm;Pick->Tint=Tint;Pick->Size0=Size0;Pick->Size1=Size1;Pick->Life=FMath::Max(Life,.01);Pick->Bright=Bright;Pick->Alpha=Alpha;
  return Pick;
 }

 FS47DevWaveBit* Throw(UStaticMesh* Mesh,const FVector& PosCm,const FVector& VelCm,const FVector& Size,double Life,double GroundCm,const FLinearColor* Colour=nullptr)
 {
  FS47DevWaveBit* Pick=nullptr;
  for(FS47DevWaveBit& B:Bits)
  {
   if(!B.Comp.IsValid())continue;
   if(!B.bLive){Pick=&B;break;}
   if(!Pick||B.Age/B.Life>Pick->Age/Pick->Life)Pick=&B;
  }
  UStaticMeshComponent* C=Pick?Pick->Comp.Get():nullptr;
  if(!C||!Mesh)return nullptr;
  UMaterialInstanceDynamic* Mi=Pick->Mid.Get();
  *Pick=FS47DevWaveBit();
  Pick->Comp=C;Pick->Mid=Mi;
  Pick->bLive=true;Pick->Pos=PosCm;Pick->Vel=VelCm;Pick->Size=Size;Pick->Life=Life;Pick->Ground=GroundCm;
  Pick->Rot=FRotator(S47DevWavesLocal::Rnd(-180,180),S47DevWavesLocal::Rnd(-180,180),S47DevWavesLocal::Rnd(-180,180));
  Pick->Spin=FRotator(S47DevWavesLocal::Rnd(-900,900),S47DevWavesLocal::Rnd(-900,900),S47DevWavesLocal::Rnd(-900,900));
  if(C->GetStaticMesh()!=Mesh)C->SetStaticMesh(Mesh);
  // its own materials, or the plain one in a colour
  const int32 Slots=C->GetNumMaterials();
  for(int32 I=0;I<Slots;++I)C->SetMaterial(I,Colour&&Mi?static_cast<UMaterialInterface*>(Mi):nullptr);
  if(Colour&&Mi)Mi->SetVectorParameterValue(TEXT("Color"),*Colour);
  C->SetWorldLocationAndRotation(PosCm,Pick->Rot);
  C->SetWorldScale3D(Size);
  C->SetVisibility(true);
  return Pick;
 }

 void Mark(const FVector& PosCm,const FVector& Normal,double SizeCm,const FLinearColor& Colour,double Alpha,double Life)
 {
  if(Marks.Num()==0)return;
  FS47DevWaveMark& K=Marks[MarkNext++%Marks.Num()];
  UDecalComponent* D=K.Comp.Get();
  UMaterialInstanceDynamic* Mi=K.Mid.Get();
  if(!D||!Mi)return;
  K.Age=0;K.Life=Life;K.Alpha=Alpha;
  D->DecalSize=FVector(6.,SizeCm,SizeCm);
  D->SetWorldLocationAndRotation(PosCm+Normal*1.,FRotationMatrix::MakeFromX(-Normal).Rotator());
  Mi->SetVectorParameterValue(TEXT("Color"),Colour);
  Mi->SetScalarParameterValue(TEXT("Opacity"),float(Alpha));
  D->SetVisibility(true);
  D->MarkRenderStateDirty();
 }

 void Place(FS47DevWaveSprite& S,const FVector& EyeCm,bool bSoft) const
 {
  UStaticMeshComponent* C=S.Comp.Get();
  UMaterialInstanceDynamic* Mi=S.Mid.Get();
  if(!C||!Mi)return;
  const double T=FMath::Clamp(S.Age/FMath::Max(S.Life,1e-3),0.,1.);
  const double Wide=FMath::Lerp(S.Size0,S.Size1,T),Long=S.bAlong?FMath::Lerp(S.Len0,S.Len1,T):Wide;
  FVector ToEye=(EyeCm-S.Pos).GetSafeNormal();
  if(ToEye.IsNearlyZero())ToEye=FVector::UpVector;
  FMatrix R;
  if(S.bAlong)
  {
   const FVector Ax=(S.bVel&&!S.Vel.IsNearlyZero()?S.Vel:S.Axis).GetSafeNormal();
   R=FMath::Abs(FVector::DotProduct(Ax,ToEye))>.999?FRotationMatrix::MakeFromX(Ax):FRotationMatrix::MakeFromXZ(Ax,ToEye);
  }
  else R=FMath::Abs(ToEye.Z)>.999?FRotationMatrix::MakeFromZ(ToEye):FRotationMatrix::MakeFromZX(ToEye,FVector::UpVector);
  // The engine's plane is a metre square across its own x and y, its face along z.
  C->SetWorldLocationAndRotation(S.Pos,R.Rotator());
  C->SetWorldScale3D(FVector(Long/100.,Wide/100.,1.));
  const float Fade=float(FMath::Pow(1.-T,S.Pow));
  Mi->SetVectorParameterValue(TEXT("Color"),S.Tint);
  if(bSoft)
  {
   Mi->SetScalarParameterValue(TEXT("Brightness"),float(S.Bright));
   Mi->SetScalarParameterValue(TEXT("Opacity"),float(S.Alpha)*Fade);
  }
  else Mi->SetScalarParameterValue(TEXT("Brightness"),float(S.Bright)*Fade);
  if(!C->IsVisible())C->SetVisibility(true);
 }

 void Step(double Dt)
 {
  const AS47Walker* W=Walker.Get();
  if(!W)return;
  const FVector EyeCm=W->EyeUE();
  // (a picture asked for this frame is written in the next: what it is of stands still until then)
  const double Tick=Freeze>0?0.:Dt;
  if(Freeze>0)--Freeze;
  for(int32 Pass=0;Pass<2;++Pass)for(FS47DevWaveSprite& S:(Pass==0?Glows:Softs))
  {
   if(!S.bLive)continue;
   if(S.Delay>0){S.Delay-=Tick;continue;}
   S.Age+=Tick;
   if(S.Age>=S.Life)
   {
    S.bLive=false;
    if(UStaticMeshComponent* C=S.Comp.Get())C->SetVisibility(false);
    continue;
   }
   S.Vel.Z-=S.Gravity*Tick;
   S.Vel*=FMath::Exp(-S.Drag*Tick);
   S.Pos+=S.Vel*Tick;
   Place(S,EyeCm,Pass==1);
  }
  for(FS47DevWaveBit& B:Bits)
  {
   if(!B.bLive)continue;
   UStaticMeshComponent* C=B.Comp.Get();
   if(!C){B.bLive=false;continue;}
   B.Age+=Tick;
   if(B.Age>=B.Life){B.bLive=false;C->SetVisibility(false);continue;}
   if(B.Hits<99)
   {
    B.Vel.Z-=980.*Tick;
    B.Pos+=B.Vel*Tick;
    B.Rot+=B.Spin*Tick;
    if(B.Pos.Z<=B.Ground&&B.Vel.Z<0)
    {
     // down: it rings, loses most of its way, and after a bounce or two lies where it is
     B.Pos.Z=B.Ground;
     const double Hard=-B.Vel.Z;
     if(!B.Tink.IsEmpty()&&B.Hits<2&&Hard>60.)Snd(*B.Tink,FS47Sound{.Gain=B.TinkGain/float(1+B.Hits),.Rate=float(S47DevWavesLocal::Rnd(.93,1.08)),.At=S47Three::ToThree(B.Pos)});
     ++B.Hits;
     if(Hard*B.Bounce<45.||B.Hits>3)
     {
      B.Hits=99;B.Vel=FVector::ZeroVector;B.Spin=FRotator::ZeroRotator;
      B.Rot.Pitch=0;B.Rot.Roll=FMath::RoundToDouble(B.Rot.Roll/90.)*90.;
     }
     else{B.Vel.Z=Hard*B.Bounce;B.Vel.X*=.55;B.Vel.Y*=.55;B.Spin=B.Spin*.5;}
    }
   }
   C->SetWorldLocationAndRotation(B.Pos,B.Rot);
   C->SetWorldScale3D(B.Size*FMath::Clamp((B.Life-B.Age)/.35,0.,1.));
  }
  for(FS47DevWaveMark& K:Marks)
  {
   if(K.Life<=0)continue;
   UDecalComponent* D=K.Comp.Get();
   UMaterialInstanceDynamic* Mi=K.Mid.Get();
   K.Age+=Tick;
   if(!D||!Mi||K.Age>=K.Life){K.Life=0;if(D)D->SetVisibility(false);continue;}
   const double Left=K.Life-K.Age;
   if(Left<2.)Mi->SetScalarParameterValue(TEXT("Opacity"),float(K.Alpha*Left/2.));
  }
 }

 // A picture of this frame for the run's folder, once each: true when asked for.
 bool Snap(const TCHAR* Name,double Now)
 {
  if(ShotsDir.IsEmpty()||Snapped.Contains(Name)||Now-LastSnap<.45||FScreenshotRequest::IsScreenshotRequested())return false;
  Snapped.Add(Name);
  LastSnap=Now;
  Freeze=2;
  const FString File=ShotsDir/(Tag.IsEmpty()?FString(Name):Tag+TEXT("_")+Name)+TEXT(".png");
  FScreenshotRequest::RequestScreenshot(File,true,false);
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: picture %s"),*File);
  return true;
 }
};

FS47DevWaves::FS47DevWaves(US47Main* InM):M(InM){}

// ---------- INVASION-20261116: the data ----------

// ---------- INVASION-R2: the arena's rooms and doors ----------
namespace S47DevWavesNav
{
 using namespace S47AlienAI;
 // Every door of the arena open while INVASION runs (Tom 16 Nov: «SARO-dørene er låst i INVASION; de skal være åpne»): the web's
 // doors and the east wing's, without a word to the save (the web's change hook is let go while they are set, and they are given
 // back as they stood when it ends; saving waits while it runs).
 void HoldDoors(US47Main* M,FS47InvasionNav& N,bool bHold)
 {
  if(!M||!M->Web)return;
  AS47Web* Web=M->Web.Get();
  const TFunction<void(const FString&,bool)> Hook=Web->OnDoorChanged;
  Web->OnDoorChanged=nullptr;
  if(bHold&&!N.bWebHeld)
  {
   N.WebDoors=Web->DoorStates();
   for(const TPair<FString,bool>& D:N.WebDoors)if(!D.Value)Web->SetDoorById(D.Key,true,true);
   N.bWebHeld=true;
  }
  else if(!bHold&&N.bWebHeld)
  {
   for(const TPair<FString,bool>& D:N.WebDoors)if(!D.Value)Web->SetDoorById(D.Key,false,true);
   N.bWebHeld=false;
  }
  Web->OnDoorChanged=Hook;
  if(M->EastWing&&M->EastWing->Built()&&N.bWingHeld!=bHold){M->EastWing->HoldOpen(bHold);N.bWingHeld=bHold;}
  int32 Shut=0;for(const TPair<FString,bool>& D:N.WebDoors)Shut+=D.Value?0:1;
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: %d doors of %d %s"),Shut,N.WebDoors.Num(),bHold?TEXT("opened for the round (and the east wing's)"):TEXT("shut again as they were (and the east wing's given back)"));
 }

 // The openings between thin pieces of wall in one line (a door's gap): Out gets a portal for each gap of 0.7 to 4.6 m.
 void Gaps(const TArray<FS47Rect>& Walls,TArray<FPortal>& Out)
 {
  const auto Thin=[](const FS47Rect& R,bool bAlongX){const double X=R.MaxX-R.MinX,Z=R.MaxZ-R.MinZ;return bAlongX?Z<.45&&X>.3:X<.45&&Z>.3;};
  for(int32 I=0;I<Walls.Num();++I)
  {
   const FS47Rect& A=Walls[I];
   for(const bool bAlongX:{true,false})
   {
    if(!Thin(A,bAlongX))continue;
    // the nearest piece in the same line after this one's end
    double BestGap=1e9;const FS47Rect* Next=nullptr;
    for(int32 J=0;J<Walls.Num();++J)
    {
     const FS47Rect& B=Walls[J];
     if(J==I||!Thin(B,bAlongX))continue;
     const double Line=bAlongX?FMath::Abs((A.MinZ+A.MaxZ)-(B.MinZ+B.MaxZ))*.5:FMath::Abs((A.MinX+A.MaxX)-(B.MinX+B.MaxX))*.5;
     if(Line>.08)continue;
     const double Gap=bAlongX?B.MinX-A.MaxX:B.MinZ-A.MaxZ;
     if(Gap>-.01&&Gap<BestGap){BestGap=Gap;Next=&B;}
    }
    if(!Next||BestGap<.7||BestGap>4.6)continue;
    FPortal P;
    P.Id=A.Id+TEXT("|")+Next->Id;
    if(bAlongX){P.Mid=FVector2D((A.MaxX+Next->MinX)*.5,(A.MinZ+A.MaxZ)*.5);P.Through=FVector2D(0,1);}
    else{P.Mid=FVector2D((A.MinX+A.MaxX)*.5,(A.MaxZ+Next->MinZ)*.5);P.Through=FVector2D(1,0);}
    P.Half=BestGap*.5;
    Out.Add(P);
   }
  }
 }

 // The rooms and doors of the arena now under the player (SARO: the station's rooms and the east wing's four).
 void Build(US47Main* M,FS47InvasionNav& N)
 {
  N.Rooms.Reset();N.Portals.Reset();
  if(!M||!M->Web||!M->Web->IsLoaded())return;
  N.Area=M->Web->Area();
  const TArray<FS47Rect>& Zones=M->Web->Zones();
  if(N.Area==TEXT("saro"))
  {
   // the station: the control room (the export's first walk, round the middle), the corridor, the records room, the lab
   for(const FS47Rect& Z:Zones)
   {
    const bool bControl=Z.Id.IsEmpty()&&Z.MinX<0&&Z.MaxX>0&&Z.MinZ<0&&Z.MaxZ>0&&Z.MaxX-Z.MinX<14;
    if(bControl||Z.Id==TEXT("corridor")||Z.Id==TEXT("records")||Z.Id==TEXT("lab"))
     N.Rooms.Add({FBox2D(FVector2D(Z.MinX,Z.MinZ),FVector2D(Z.MaxX,Z.MaxZ)),bControl?FString(TEXT("control room")):Z.Id});
   }
   if(M->EastWing&&M->EastWing->Built())
   {
    static const TCHAR* const Names[]={TEXT("wing lab"),TEXT("wing parts"),TEXT("wing calibration"),TEXT("garage")};
    for(int32 I=0;I<4;++I)N.Rooms.Add({FS47EastWing::Room(I),Names[I]});
   }
  }
  // the web's doors: each door's walk across its doorway (its id ends in Door, or a gate), the way through its long side
  for(const FS47Rect& Z:Zones)
  {
   if(!Z.Id.EndsWith(TEXT("Door"))&&Z.Id!=TEXT("gate"))continue;
   FPortal P;P.Id=Z.Id;
   P.Mid=FVector2D((Z.MinX+Z.MaxX)*.5,(Z.MinZ+Z.MaxZ)*.5);
   const bool bX=Z.MaxX-Z.MinX>=Z.MaxZ-Z.MinZ;
   P.Through=bX?FVector2D(1,0):FVector2D(0,1);
   P.Half=(bX?Z.MaxZ-Z.MinZ:Z.MaxX-Z.MinX)*.5;
   N.Portals.Add(P);
  }
  // and every opening between two pieces of wall in a line (the east wing's doors, its inner doorways, the roll-up)
  TArray<FS47Rect> Walls;
  for(const FS47Rect& C:M->Web->Colliders())if(!C.Id.Contains(TEXT("lock-")))Walls.Add(C);
  TArray<FPortal> Found;Gaps(Walls,Found);
  for(const FPortal& P:Found)if(!N.Portals.ContainsByPredicate([&](const FPortal& Q){return FVector2D::Distance(P.Mid,Q.Mid)<.8;}))N.Portals.Add(P);
  LinkPortals(N.Portals,N.Rooms);
  N.Portals.RemoveAll([](const FPortal& P){return P.A==P.B;});
  FString Said;
  for(const FPortal& P:N.Portals)Said+=FString::Printf(TEXT(" %s(%s>%s)"),*P.Id,P.A>=0?*N.Rooms[P.A].Id:TEXT("out"),P.B>=0?*N.Rooms[P.B].Id:TEXT("out"));
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: %d rooms and %d doors in %s:%s"),N.Rooms.Num(),N.Portals.Num(),*N.Area,*Said);
 }

 // A spot in a room or under a roof: none comes out there (and so never in the room the player is in).
 bool Indoors(const FS47InvasionNav* N,UWorld* World,const FVector& At,const AActor* Ignore)
 {
  if(N&&RoomAt(N->Rooms,FVector2D(At.X,At.Z))>=0)return true;
  if(FS47EastWing::Footprint().IsInsideOrOn(FVector(At.X,At.Y,At.Z))&&N&&N->Area==TEXT("saro"))return true;
  if(!World)return false;
  FCollisionQueryParams Up(SCENE_QUERY_STAT(S47DevWavesRoof),true,Ignore);
  FHitResult Roof;
  return World->LineTraceSingleByChannel(Roof,S47Three::ToUE(At+FVector(0,.6,0)),S47Three::ToUE(At+FVector(0,9.,0)),ECC_Visibility,Up);
 }
}

// LOOP-R12A-20261117: intended, not a bug: only the value until the title is built (a run that never shows it). US47Flow::ShowTitle sets it
// from S47Unlocks::InvasionOpenNow() each time: open while s47.invasion.Lock=0 (development); with 1, locked until Ward's assessment is read.
bool FS47DevWaves::bInvasionUnlocked=true;
FString& FS47DevWaves::Look(){static FString L=TEXT("bodycam");return L;}
TFunction<void(const FString&)>& FS47DevWaves::LookHook(){static TFunction<void(const FString&)> F;return F;}

const TCHAR* S47DevWaves::WeatherName(EWeather W)
{
 switch(W){case EWeather::Dust:return TEXT("wind and dust");case EWeather::Storm:return TEXT("rain and lightning");case EWeather::Fog:return TEXT("fog");default:return TEXT("a clear night");}
}

const TArray<S47DevWaves::FArena>& S47DevWaves::Arenas()
{
 // The SARO yard, as F10's "Go: SARO yard", then the others (INVASION-EXTRAS-20261116: S47InvasionArenas)
 static const TArray<FArena> All=S47InvasionArenas::AsArenas();
 return All;
}

namespace S47DevWavesLocal
{
 // INVASION-SHOTGUNS: where each shotgun sits in the hand, ON TOP of the fit by its own bounds (the shotguns' part of the gun build):
 // At in gun cm (+X forward, +Y right, +Z up), Rot in degrees, Scale times the fitted size. ESTIMATED, never seen in the game: set in play.
 struct FGrip { FVector At; FRotator Rot; double Scale; };
 static const FGrip Grips[S47DevWaves::NumWeapons]={
  {FVector::ZeroVector,FRotator::ZeroRotator,1.},     // the carbine: its own parts, not moved
  {FVector(2.,0.,-.5),FRotator(0.,0.,0.),1.},         // 3DEM 12G PUMP (estimated)
  {FVector(0.,0.,-.8),FRotator(0.,0.,0.),1.},         // P12 AWS PUMP (estimated)
  {FVector(1.,0.,-.6),FRotator(0.,0.,0.),.97},        // PERUN 12G PUMP (estimated)
 };
}

const S47DevWaves::FWeapon& S47DevWaves::Weapon(int32 I)
{
 // Our carbine, then three of Tom's six (Cosmos «FPS 4K Custom Modern Shotguns VOL.3»; the whole gun is Meshes/SM_<name>_00a, 1.2 to
 // 3.3 MB, the 01a-01l and 02b-02r beside it its loose parts: stock, slide, sights, shells). The three least far from 1986: the 3Dem 12G
 // and the P12 AWS, plain tube-fed pumps, and the Perun (its own plain albedo, no glow map); the Sweeper carries a glow texture
 // (TX_Sweeper_01a_EMM) and a 12-round drum, the Shockstorm X94 a 20-round drum, the Vita Mortem a name and five rounds that are no
 // pump's. Every shotgun: 8 to 10 pellets, a short reach, a hard kick, the pump between shots (Gap), 6 to 8 shells loaded one at a time.
 static const FWeapon All[NumWeapons]={
  {TEXT("carbine"),TEXT("SARO SEC-7 CARBINE"),nullptr,30,.1,2.2,0.,1.,1,1},
  {TEXT("3dem12g"),TEXT("3DEM 12G PUMP"),TEXT("/Game/FPSShotguns_VOL3/Meshes/SM_3Dem12G_00a.SM_3Dem12G_00a"),6,.72,3.,5.5,2.6,9,1,.52,24.},
  {TEXT("p12aws"),TEXT("P12 AWS PUMP"),TEXT("/Game/FPSShotguns_VOL3/Meshes/SM_P12AWS_00a.SM_P12AWS_00a"),8,.78,3.6,6.5,2.3,8,1,.46,22.},
  {TEXT("perun"),TEXT("PERUN 12G PUMP"),TEXT("/Game/FPSShotguns_VOL3/Meshes/SM_Perun_00a.SM_Perun_00a"),7,.84,3.5,5.,3.,10,1,.56,26.},
 };
 return All[FMath::Clamp(I,0,NumWeapons-1)];
}

FS47DevWaves::~FS47DevWaves()
{
 // The game itself is going: nothing is given back, only let go.
 if(S47DevWavesLocal::PlayLive()==this)S47DevWavesLocal::PlayLive()=nullptr;
 if(S47DevWavesLocal::Live()==this)
 {
  S47DevWavesLocal::Live()=nullptr;
  FS47ScriptPlayer::Hold(S47DevWavesLocal::HoldName,false);
 }
 Fx.Reset();
 if(Hud&&!IsEngineExitRequested()&&GEngine&&GEngine->GameViewport)GEngine->GameViewport->RemoveViewportWidgetContent(Hud.ToSharedRef());
 Hud.Reset();
}

bool FS47DevWaves::AnyOn()
{
 const FS47DevWaves* W=S47DevWavesLocal::Live();
 return W&&W->Running();
}

bool FS47DevWaves::On(const US47Main* InM)
{
 const FS47DevWaves* W=S47DevWavesLocal::Live();
 return InM&&W&&W->M==InM&&W->Running();
}

void FS47DevWaves::PlayNow(bool bWant)
{
 if(S47DevWavesLocal::Asked()==bWant)return;
 S47DevWavesLocal::Asked()=bWant;
 if(bWant)S47DevWavesLocal::AutoWait()=S47DevWavesLocal::FAutoWait();
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: %s"),bWant?TEXT("asked for from the title (WAVES (DEV), in this process)"):TEXT("the title's wish taken back"));
}

void FS47DevWaves::Say(const FString& Text,float Seconds) const
{
 const FSpeaks Mine; // (INVASION-TOAST-20261124: its own lines are put up while it runs)
 if(M&&M->UI)M->UI->Toast(Text,Seconds);
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: %s"),*Text);
}

void FS47DevWaves::AddEntries(FS47DevEvents& E)
{
 E.AddFreeform(S47DevWavesLocal::MenuGroup,TEXT("INVASION: start"),
  TEXT("INVASION (the title's own line starts it too). Puts you in the SARO yard at night with the SARO security carbine, and three pump shotguns to be found in the supply crates after waves 2 and 3 and after a boss wave (keys 1 to 4, the wheel or the d-pad; -S47ShotgunsNow holds them from the start); they come in waves, each wave its own weather, a craft over the yard between them. Left mouse fires, right mouse aims down the sights, R reloads, Shift runs. A supply crate is marked between waves. The night waits, nothing is saved, and you are put back where you stood when it stops."),
  [this]{Start();});
 FS47InvasionExtras::AddEntries(E,S47DevWavesLocal::MenuGroup,M);
 E.AddFreeform(S47DevWavesLocal::MenuGroup,TEXT("INVASION: stop"),
  TEXT("Ends INVASION at once: the figures and the gun gone, you back where you stood, the night, the weather and the look as they were."),
  [this]
  {
   if(Running())Stop(TEXT("stopped from F10"));
   else Say(TEXT("INVASION is not running."),3);
  });
 // ALIEN-AI-20261116 (Tom: «Fiende-AI-en må også kunne brukes i normalt spill»): the same brain in an ordinary Freeform night, never
 // touching: two figures that watch, keep low, slip away and are gone. Behind -S47AlienAI until it is tried.
 if(S47AlienAI::FreeformOn())
 {
  E.AddFreeform(S47DevWavesLocal::MenuGroup,TEXT("Figure AI: watchers (Freeform, never touch)"),
   TEXT("-S47AlienAI: a Tall One and a small Roswell out in the dark round you with the figures' brain in its Freeform use: they watch, keep their distance, go low, slip away when you come near or look at them too long, and vanish. They never touch. -S47AlienAIDebug shows each one's state over its head."),
   [this]{if(bWatching)StopWatch();else StartWatch();});
 }
}

// Why it may not begin now (empty: it may). As the director's camera asks: nothing of the night is cut off half way.
FString FS47DevWaves::WhyNot() const
{
 if(S47DevWavesLocal::NobodyPlays())return TEXT("a run nobody plays");
 if(!M||M->Mode!=US47Main::EMode::Play||M->bPausedByMenu)return TEXT("not in play");
 const FS47FreeformSession* F=M->Freeform.Get();
 if(!M->IsFreeform()||!F||!F->Active())return TEXT("Freeform only");
 const AS47Walker* W=M->Player.Get();
 if(!W||!W->IsActive()||!M->Web||!M->Web->IsLoaded()||!M->World)return TEXT("the player is not in your hands");
 if(M->World->bDriving)return TEXT("at the wheel");
 if(!S47InvasionArenas::AreaOk(M->Web->Area(),S47InvasionArenas::Chosen()))return TEXT("only at SARO (F10, Time and place, Go: SARO yard)");
 if(M->ModalOpen())return TEXT("a panel is open");
 if(W->bCameraHeld)return TEXT("the camera is held by something else");
 if(M->FieldCamera&&M->FieldCamera->bRaised)return TEXT("the field camera is raised");
 if((F->Handling&&F->Handling->Holding())||(F->Field&&F->Field->ParcelStage()==2))return TEXT("your hands are full: put it down first");
 if((F->Taken&&F->Taken->Busy())||(M->Away&&M->Away->Abduction&&M->Away->Abduction->Busy()))return TEXT("being taken");
 if(F->Attention&&F->Attention->Visiting())return TEXT("a visit at SARO is under way");
 if(F->DoorLoop&&F->DoorLoop->Active())return TEXT("the door loop is under way");
 if(F->FarmSite&&F->FarmSite->VisitWantsGround())return TEXT("a visit is out for the player");
 if(F->IndoorDread&&F->IndoorDread->DoorActive())return TEXT("a door visit is under way");
 if(FS47WeekCase::Holds(M))return TEXT("the week's case is on the ground");
 if(const FS47ScriptPlayer* P=FS47ScriptPlayer::Of(M);P&&P->Running())return TEXT("a script is playing");
 FString Big;
 if(FS47ScriptPlayer::BigEvent(M,Big))return TEXT("a big event holds the night: ")+Big;
 if(M->DevEvents&&M->DevEvents->FreeformDev()&&M->DevEvents->FreeformDev()->Natural())return TEXT("Natural rhythm is on: turn it off first");
 if(M->OneAtATime())return TEXT("something else holds the night");
 if(F->Held())return TEXT("the night is held");
 return FString();
}

// Why it must end now (empty: it goes on).
FString FS47DevWaves::WhyOff() const
{
 if(!M||M->Mode!=US47Main::EMode::Play)return TEXT("out of play");
 if(!M->IsFreeform()||!M->Freeform||!M->Freeform->Active())return TEXT("the session stopped");
 const AS47Walker* W=Shooter.Get();
 if(!W||W!=M->Player.Get()||!M->Web||!M->Web->IsLoaded())return TEXT("the player went");
 if(M->Web->Area()!=StoodArea)return TEXT("left SARO");
 if(M->World&&M->World->bDriving)return TEXT("at the wheel");
 if((M->Freeform->Taken&&M->Freeform->Taken->Busy())||(M->Away&&M->Away->Abduction&&M->Away->Abduction->Busy()))return TEXT("taken");
 return FString();
}

S47DevWaves::FStand FS47DevWaves::ReadStand() const
{
 S47DevWaves::FStand S;
 if(const AS47Walker* W=M?M->Player.Get():nullptr)
 {
  S.Pos=W->Pos;S.FloorY=W->FloorY;S.Yaw=W->Yaw;S.Pitch=W->Pitch;S.bCrouch=W->bCrouch;
 }
 return S;
}

void FS47DevWaves::WriteStand(const S47DevWaves::FStand& S) const
{
 AS47Walker* W=Shooter.Get();
 if(!W)return;
 // (Place reads the floor from near the floor it has: the floor it stood on first)
 W->FloorY=S.FloorY;
 W->Place(S.Pos.X,S.Pos.Z,S.Yaw);
 W->Pitch=S.Pitch;
 if(S.bCrouch)W->SetCrouch(true);
}

void FS47DevWaves::Start()
{
 using namespace S47DevWaves;
 if(Running()){Say(TEXT("INVASION is already running. F10, INVASION: stop ends it."),3);return;}
 if(!bInvasionUnlocked){Say(TEXT("INVASION is not unlocked yet."),3);return;}
 const FString Why=WhyNot();
 if(!Why.IsEmpty()){Say(TEXT("INVASION not started: ")+Why+TEXT("."));return;}
 ArenaIndex=S47InvasionArenas::Chosen();if(S47InvasionArenas::Travel(M,ArenaIndex))return; // INVASION-EXTRAS: out to the arena first; it starts there
 if(bWatching)StopWatch();
 // Whatever another F10 line left out goes first (its bodies, its walks).
 if(M->DevEvents&&M->DevEvents->FreeformDev())M->DevEvents->FreeformDev()->ClearRunning();
 AS47Walker* W=M->Player.Get();
 Shooter=W;
 // INVASION is fought at night (Tom 16 Nov): deep night is kept, any other hour is put at 00:40 (a bot's run asked for an hour keeps it)
 if(M->Freeform)
 {
  FString HourAsked;
  const double Now=FMath::Fmod(M->Freeform->Clock(),86400.);
  if(!FParse::Value(FCommandLine::Get(),TEXT("S47DevWavesHour="),HourAsked)&&!IsDeepNight(Now))
  {
   M->Freeform->TestAdvance(FMath::Fmod(NightClock-Now+86400.,86400.));
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: the clock put at night (%.2f h to %.2f h)"),Now/3600.,NightClock/3600.);
  }
 }
 Stood=ReadStand();StoodArea=M->Web->Area();StoodClock=M->Freeform->Clock();
 // Use is put away while it runs: nothing is picked up, opened or driven, so hands, pockets and doors are as they were after.
 StoodUse=W->OnUse;
 W->OnUse=[](const FString&){};
 {const S47DevWaves::FArena& A=S47DevWavesLocal::ArenaAt(ArenaIndex);W->Place(A.X,A.Z,A.Yaw);}
 // INVASION-R2: every door of the arena open for the round, and its rooms and doors read for the aliens' way through
 Nav=MakeShared<FS47InvasionNav>();
 S47DevWavesNav::HoldDoors(M,*Nav,true);
 S47DevWavesNav::Build(M,*Nav);
 Pathing=MakeShared<FS47InvasionPathing>(); // INVASION-PATH-20261124: the grid is read over the first frames (StepPathing)
 FS47ScriptPlayer::Hold(S47DevWavesLocal::HoldName,true);
 S47DevWavesLocal::Live()=this;
 for(int32 I=0;I<NumWeapons;++I){Guns[I].Arm(Weapon(I));bHave[I]=I==0||FParse::Param(FCommandLine::Get(),TEXT("S47ShotgunsNow"));}
 Held=0;Gun=Guns[0];
 Spread=FSpread();
 Round.Begin();
 SpawnSerial=0;SpawnWait=0;SpawnDry=0;LastFlash=-10;LastShot=-10;TailOwed=-1;HeartWait=0;Age=0;FightAge=0;HurtSaid=-10;ShotSerial=0;LastBeat=-1;bTriggerWas=false;
 for(bool& bNo:bNoKind)bNo=false;
 BuildGun();
 Arm(0,false);
 ShowHud(true);
 // the look (Bodycam unless the title chose another) and the stage: the blue night, the weather, the craft, the score
 if(LookHook()&&!Look().IsEmpty()){LookHook()(Look());bLookSet=true;}
 Stage=MakeShared<FS47InvasionStage>(M);
 Taken=MakeShared<FS47InvasionTaken>(M);
 Stage->Begin(FVector(W->Pos.X,W->FloorY,W->Pos.Z));
 Extras=MakeShared<FS47InvasionExtras>(M,ArenaIndex);Extras->Begin();
 S47InvasionArenas::StartCheck(M,ArenaIndex); // TAFOYA-WALK-20261116: on ground, steps open, not held (a Warning when not)
 // INVASION-VOICES-20261116: the aliens' own voices, when they are staged
 Voices=MakeShared<FS47InvasionVoices>();
 if(!Voices->Load(M->Audio.Get()))Voices.Reset();
 if(Fx)Fx->Snd(TEXT("wave_sting"),FS47Sound{.Gain=.7f},TEXT("switch"));
 WriteHud(0);
 int32 Guns0=1;if(Fx)for(int32 I=1;I<NumWeapons;++I)Guns0+=Fx->GunComp[I].IsValid();
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION on, the player from %.1f %.1f (%s) at clock %.0f, the gun %s, %d guns, look %s"),Stood.Pos.X,Stood.Pos.Z,*StoodArea,StoodClock,Fx&&Fx->bModel?TEXT("the carbine"):TEXT("the stand-in boxes (no /Game/Signal47/Dev/Waves in this build)"),Guns0,*Look());
 // INVASION-PAD-20261124 (Tom played it on the pad and was told the mouse's keys): the keys of what is in the hands, by the game's
 // own names for the pad (S47Gamepad::Label: RT, LT, LS CLICK, MENU)
 if(M->UI&&!S47DevWavesLocal::AutoFlag()&&!S47AlienPath::TestFlag())
 {
  const FSpeaks Mine;
  const FString Pad=FString::Printf(TEXT("INVASION. %s fires, %s aims, X reloads, %s runs, DPAD LEFT or RIGHT changes the gun, LB fires the flash (shotguns are found in the supply crates). %s, then Quit to title ends it; nothing is saved."),
   *S47Gamepad::Label(TEXT("shutter")),*S47Gamepad::Label(TEXT("zoom")),*S47Gamepad::Label(TEXT("run")),*S47Gamepad::Label(TEXT("pause")));
  M->UI->Toast(S47Gamepad::UsingGamepad()?Pad:FString(TEXT("INVASION. Left mouse fires, right mouse aims, R reloads, Shift runs, 1 to 4 or the wheel changes the gun (shotguns are found in the supply crates). Quit to title ends it; nothing is saved.")),S47Gamepad::UsingGamepad()?9:7);
 }
}

void FS47DevWaves::PutAway(FS47DevWaveBody& B) const
{
 if(UBoxComponent* Root=B.Body.RootComp.Get())
 {
  Root->SetRelativeScale3D(B.Scale0);
  Root->SetVisibility(false,true);
 }
 B.bOut=false;B.Fall=-1;B.Arrive=0;
 B.bCrumple=false;B.bCrumpleSettled=false;B.CrumpleBase.Reset(); // F8
}

void FS47DevWaves::Restart()
{
 using namespace S47DevWaves;
 AS47Walker* W=Shooter.Get();
 if(!W){Stop(TEXT("the player went"));return;}
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: a new round (the last one: wave %d, %d down, score %d, best streak %d)"),Round.Wave,Round.Kills,Round.Score,Round.BestStreak);
 if(Taken)Taken->End();
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B&&B->Body.RootComp.IsValid())PutAway(*B);
 {const S47DevWaves::FArena& A=S47DevWavesLocal::ArenaAt(ArenaIndex);W->Place(A.X,A.Z,A.Yaw);}
 for(int32 I=0;I<NumWeapons;++I){Guns[I].Arm(Weapon(I));bHave[I]=I==0||FParse::Param(FCommandLine::Get(),TEXT("S47ShotgunsNow"));}
 Held=0;Gun=Guns[0];
 Arm(0,false);
 Spread=FSpread();
 Round.Begin();
 SpawnSerial=0;SpawnWait=0;SpawnDry=0;FightAge=0;LastBeat=-1;TailOwed=-1;
 if(Fx)
 {
  Fx->bCrateOut=false;Fx->Climb=Fx->ClimbYaw=0;Fx->bLockedBack=false;Fx->bPrevValid=false;
  if(UStaticMeshComponent* C=Fx->CrateComp.Get())C->SetVisibility(false);
  if(USpotLightComponent* L=Fx->CrateLamp.Get())L->SetVisibility(false);
  Fx->Snd(TEXT("wave_sting"),FS47Sound{.Gain=.7f},TEXT("switch"));
 }
}

void FS47DevWaves::Stop(const TCHAR* Why)
{
 if(bInPlay)EndInPlay(Why,false); // ALIEN-INPLAY-20261120: the session ended (or INVASION's own stop): nothing left out, no record
 if(!Running())return;
 const int32 Reached=Round.Wave,Points=Round.Score,Down=Round.Kills;
 if(Taken){Taken->End();Taken.Reset();}
 if(Extras){if(Round.Phase!=S47DevWaves::EPhase::Dead&&(Points>0||Reached>1))Extras->End(Reached,Points);Extras->Stop();Extras.Reset();}
 Round=S47DevWaves::FRound();
 if(S47DevWavesLocal::Live()==this)S47DevWavesLocal::Live()=nullptr;
 FS47ScriptPlayer::Hold(S47DevWavesLocal::HoldName,false);
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B&&B->Body.RootComp.IsValid())PutAway(*B);
 Bodies.RemoveAll([](const TSharedPtr<FS47DevWaveBody>& B){return !B||!B->Body.RootComp.IsValid();});
 if(Nav){S47DevWavesNav::HoldDoors(M,*Nav,false);Nav.Reset();}
 Pathing.Reset();
 if(Stage){Stage->Stop();Stage.Reset();}
 if(Voices){Voices->Drop();Voices.Reset();}
 if(bLookSet&&LookHook())LookHook()(FString());
 bLookSet=false;
 DropGun();
 ShowHud(false);
 bool bBack=false;
 if(AS47Walker* W=Shooter.Get())
 {
  W->OnUse=StoodUse;
  // Only in the place it was taken from: a point of one area means nothing in another.
  if(M&&M->Web&&M->Web->IsLoaded()&&M->Web->Area()==StoodArea){WriteStand(Stood);bBack=true;}
 }
 StoodUse=nullptr;Shooter.Reset();
 S47InvasionArenas::Return(M); // INVASION-EXTRAS: back where they were taken from, when they were taken to the arena
 const double ClockNow=M&&M->Freeform?M->Freeform->Clock():StoodClock;
 if(FMath::Abs(ClockNow-StoodClock)>.5){UE_LOG(LogS47DevWaves,Warning,TEXT("S47: INVASION: the clock moved %.1f s while it ran (it should stand)"),ClockNow-StoodClock);}
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION off (%s): wave %d, %d down, score %d, the player %s"),Why?Why:TEXT("-"),Reached,Down,Points,bBack?TEXT("put back"):TEXT("left where they are"));
 if(M&&M->UI&&M->Mode==US47Main::EMode::Play)
  M->UI->Toast(FString::Printf(TEXT("INVASION over (%s). Wave reached: %d, score %d.%s"),Why?Why:TEXT("-"),Reached,Points,bBack?TEXT(" You are back where you stood."):TEXT("")),5);
}

// ---------- the aliens ----------

void FS47DevWaves::Show(FS47DevWaveBody& B,bool bShow,double Dt) const
{
 using namespace S47DevWaves;
 if(!B.Body.bBuilt||!B.Body.RootComp.IsValid())return;
 const AS47Walker* W=Shooter.Get();
 const double Face=W?FMath::Atan2(W->Pos.Z-B.At.Z,W->Pos.X-B.At.X):B.Yaw;
 const bool bMoving=B.Speed>.05,bDown=B.Fall>=0;
 const S47AlienAI::FIntent& I=B.Intent;
 UBoxComponent* Root=B.Body.RootComp.Get();
 // PLAY-1126-14 (F1): INVASION's own round only, never Freeform's watchers (bWatching): only then may s47.invasion.Anim2 change its clips
 B.Body.bInvasion=!bWatching;
 if(B.Statue.IsValid())
 {
  // a figure baked in its pose (the Nordic, the Cosmic one; no rig in this build), moved as a whole so that it reads as meant
  // (INVASION-R2, S47AlienAI::FigurePose): the Nordic walks calmly, its weight from foot to foot, and turns its front to the player
  // when it stands; the Cosmic one floats a hand over the ground, turns slowly about itself and glides. Down, the death moves it.
  Root->SetVisibility(bShow,true);
  for(const auto& Part:B.Body.All)if(UStaticMeshComponent* C=Part.Get())C->SetVisibility(false);
  if(UPoseableMeshComponent* C=B.Body.Creature.Mesh.Get())C->SetVisibility(false,true);
  if(!bShow||bDown)return;
  const S47AlienAI::FFigurePose P=S47AlienAI::FigurePose(B.Kind,B.Clock,B.Travelled,B.Speed,FMath::UnwindRadians(Face-B.Yaw));
  const FVector Right(-FMath::Sin(B.Yaw),0,FMath::Cos(B.Yaw));
  Root->SetWorldLocationAndRotation(S47Three::ToUE(B.At+FVector(0,P.Up,0)+Right*P.Side),FRotator(P.Pitch-I.Low*10.,FMath::RadiansToDegrees(B.Yaw)+P.Yaw,P.Roll));
  if(UStaticMeshComponent* St=B.Statue.Get())St->SetWorldScale3D(B.StatueScale*FVector(1,1,P.Squash));
  return;
 }
 if(B.bFigureSkinned&&B.Kind==EKind::Cosmic)
 {
  // the Cosmic one on its own rig: it stands in its idle and never walks; it floats and glides as the baked one does
  const S47AlienAI::FFigurePose P=S47AlienAI::FigurePose(B.Kind,B.Clock,B.Travelled,B.Speed,0);
  B.Body.Act=I.Act;B.Body.Stand=ES47Clip::Num;
  B.Body.Apply(bShow,B.At+FVector(0,bDown?0.:P.Up,0),B.Yaw+(bDown?0.:FMath::DegreesToRadians(P.Yaw)),Face,0.,B.Clock*3,B.Clock,FS47PaleBody::EPose::Listen);
  return;
 }
 if(B.Kind==EKind::Crab){B.Body.ApplyCrab(bShow,B.At,B.Yaw,Face,B.Clock,1.,!bDown&&B.Speed>.3);return;}
 if(B.Kind==EKind::Small)
 {
  // As the F10 "Eye glint" stands a small Roswell: its root placed, then its own motion (its clips: the fall, the fright, the sneak)
  Root->SetVisibility(bShow,true);
  if(!bShow)return;
  Root->SetWorldLocationAndRotation(S47Three::ToUE(B.At),FRotator(0,FMath::RadiansToDegrees(B.Yaw),0));
  FS47RoswellPose P;
  P.Mode=bDown?ES47RoswellMotion::Idle:B.Speed>1.6?ES47RoswellMotion::Run:bMoving?(I.Low>.4?ES47RoswellMotion::Stalk:ES47RoswellMotion::Walk):ES47RoswellMotion::Listen;
  P.SpeedMps=B.Speed;P.DistanceTravelled=B.Travelled;P.Crouch=bDown?0.:FMath::Clamp(I.Low,0.,1.);
  P.HeadYaw=bDown?0.:FMath::UnwindRadians(Face-B.Yaw);
  P.Act=bDown?(B.ClipFall>0?ES47Clip::Fall:ES47Clip::Num):I.Act;
  B.Motion.Apply(B.Body.Creature,P,FMath::Min(Dt,.1));
  return;
 }
 // The Pale One and the Tall One: the chase when running, the walk when not, listening (or its own watching clip) when it stands;
 // an act over either (the Pale One's rage, the Tall One frozen in the lamp), and the fall clip when it is shot down
 B.Body.Act=bDown?(B.ClipFall>0?ES47Clip::Fall:ES47Clip::Num):I.Act;
 B.Body.Stand=bDown?ES47Clip::Num:I.Stand;
 const FS47PaleBody::EPose Pose=bDown||!bMoving?FS47PaleBody::EPose::Listen:I.bRun?FS47PaleBody::EPose::Chase:FS47PaleBody::EPose::Walk;
 B.Body.Apply(bShow,B.At,B.Yaw,bDown?B.Yaw:Face,bMoving&&!bDown?(I.bRun?1.4:.8):0.,B.Clock*3,B.Clock,Pose);
}

FS47DevWaveBody* FS47DevWaves::Take(S47DevWaves::EKind Want)
{
 using namespace S47DevWaves;
 if(!M||!M->Web||!M->Web->IsLoaded())return nullptr;
 // A body whose parts went with their world is forgotten.
 Bodies.RemoveAll([](const TSharedPtr<FS47DevWaveBody>& B){return !B||(!B->bOut&&!B->Body.RootComp.IsValid());});
 if(bNoKind[int32(Want)])Want=EKind::Pale;
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(!B->bOut&&B->Kind==Want){B->bCrumple=false;B->bCrumpleSettled=false;B->CrumpleBase.Reset();return B.Get();} // F8
 if(Bodies.Num()<S47DevWavesLocal::MostBodies)
 {
  const S47AlienAI::FProfile& Pr=S47AlienAI::Profile(Want);
  bool bStatue=Pr.Body==S47AlienAI::EBody::Statue;
  TSharedPtr<FS47DevWaveBody> N=MakeShared<FS47DevWaveBody>();
  N->Kind=Want;
  // INVASION-R2: the Nordic and the Cosmic one on their own rig and clips when this build has them imported (S47KindBody::Nordic,
  // Cosmic); without them, the figure baked in its pose, moved in code
  N->Body.CreatureAsset=Want==EKind::Small?S47KindBody::Roswell:Want==EKind::Tall?S47KindBody::Tall:Want==EKind::Crab?S47KindBody::Crab:
   Want==EKind::Nordic?S47KindBody::Nordic:Want==EKind::Cosmic?S47KindBody::Cosmic:S47KindBody::Pale;
  if(Want==EKind::Tall)N->Body.Style=ES47PaleStyle::Tall;
  if(N->Body.Build(M->Web.Get(),TEXT("#root"),*FString::Printf(TEXT("DevWaves%d_"),++BodySerial)))
  {
   if(!bStatue&&Want!=EKind::Pale&&!N->Body.Creature.Ready())
   {
    // No skinned model for this kind in this build: it comes as the pale stand-in, and so do the rest of its kind.
    bNoKind[int32(Want)]=true;N->Kind=EKind::Pale;
    UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: no skinned body for the %s here; the pale body stands in"),S47DevWavesLocal::KindName(Want));
   }
   UBoxComponent* Root=N->Body.RootComp.Get();
   if(Root)N->Scale0=Root->GetRelativeScale3D();
   if(bStatue&&N->Body.Creature.Ready())
   {
    bStatue=false;N->bFigureSkinned=true;
    UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: a %s on its own rig (%s)"),S47DevWavesLocal::KindName(Want),*N->Body.CreatureAsset);
   }
   // the Cosmic one's light (Tom: «Cosmic må ha lysende vesen-effekt i Niagara»): NS_S47_Cosmic, else the strange lights' glow, and its lamp
   const auto AddAura=[&]()
   {
    AS47Web* Web=M->Web.Get();
    UNiagaraComponent* A=S47FxPass::Make(Web,Root,S47FxPass::Cosmic,*FString::Printf(TEXT("DevWavesCosmic%d"),BodySerial));
    N->bAuraOwn=A!=nullptr;
    if(!A)A=S47FxPass::Make(Web,Root,S47FxPass::Glow,*FString::Printf(TEXT("DevWavesCosmicGlow%d"),BodySerial));
    if(A){A->SetRelativeLocation(N->bAuraOwn?FVector::ZeroVector:FVector(0,0,Pr.Height*62.));N->Aura=A;}
    UPointLightComponent* L=NewObject<UPointLightComponent>(Web);
    L->SetupAttachment(Root);L->SetMobility(EComponentMobility::Movable);
    L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(0.f);L->SetLightColor(FLinearColor(.45f,.95f,1.f));
    L->SetAttenuationRadius(700.f);L->SetCastShadows(false);L->SetRelativeLocation(FVector(0,0,Pr.Height*60.));
    L->RegisterComponent();
    N->AuraLight=L;
   };
   if(N->bFigureSkinned&&Want==EKind::Cosmic&&Root)AddAura();
   if(bStatue&&Root)
   {
    // The Nordic and the Cosmic one: Tom's Tripo figure (or its stand-in), baked in its pose, on the pale body's root (its own
    // parts hidden): faces the root's +X, scaled for itself.
    for(const auto& Part:N->Body.All)if(UStaticMeshComponent* C=Part.Get()){C->SetHiddenInGame(true,true);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
    if(UPoseableMeshComponent* C=N->Body.Creature.Mesh.Get())C->SetHiddenInGame(true,true);
    const S47TripoNew::FModel* Mo=S47TripoNew::Find(Want==EKind::Nordic?TEXT("nordic"):TEXT("cosmic"));
    bool bOwn=false;
    const TCHAR* Path=Mo?S47TripoNew::Resolve(*Mo,&bOwn):TEXT("/Engine/BasicShapes/Cube.Cube");
    UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(!Mesh)Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(Mesh)
    {
     AS47Web* Web=M->Web.Get();
     UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(Web);
     C->SetupAttachment(Root);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);
     C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCanEverAffectNavigation(false);C->SetCastShadow(true);
     const bool bCube=Mesh->GetName()==TEXT("Cube");
     const FBox Bx=Mesh->GetBoundingBox();
     const double H=FMath::Max(1.,double(Bx.GetSize().Z));
     const double Want100=Pr.Height*100.;
     N->StatueScale=bCube?FVector(Pr.Height*.3,Pr.Height*.22,Pr.Height):FVector(bOwn?1.:Want100/H);
     C->SetUsingAbsoluteScale(true);
     C->SetRelativeLocationAndRotation(bCube?FVector(0,0,Want100*.5):FVector::ZeroVector,FRotator(0,-90,0));
     C->SetWorldScale3D(N->StatueScale);
     if(!bOwn||bCube)
     {
      // a stand-in in the kind's colours: the Nordic pale, the Cosmic one blue-green and lit from within
      UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,Want==EKind::Cosmic?TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow"):TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
      if(UMaterialInstanceDynamic* Mi=Base?UMaterialInstanceDynamic::Create(Base,Web):nullptr)
      {
       Mi->SetVectorParameterValue(TEXT("Color"),Want==EKind::Cosmic?FLinearColor(.25f,.8f,.85f):FLinearColor(.78f,.78f,.76f));
       Mi->SetScalarParameterValue(TEXT("Brightness"),Want==EKind::Cosmic?1.6f:0.f);
       Mi->SetScalarParameterValue(TEXT("Roughness"),.7f);Mi->SetScalarParameterValue(TEXT("NativeLighting"),1);
       for(int32 I=0;I<FMath::Max(1,C->GetNumMaterials());++I)C->SetMaterial(I,Mi);
      }
     }
     C->RegisterComponent();
     N->Statue=C;
     if(Want==EKind::Cosmic)
     {
      if(bOwn)N->bGlow=S47TripoNew::AddCosmicGlow(Web,C,N->Glow);
      AddAura();
     }
    }
    UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: a %s from %s%s"),S47DevWavesLocal::KindName(Want),Path,bOwn?TEXT(""):TEXT(" (stand-in)"));
   }
   Bodies.Add(N);
   return N.Get();
  }
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: a %s body could not be built"),S47DevWavesLocal::KindName(Want));
  if(Want!=EKind::Pale)bNoKind[int32(Want)]=true;
 }
 // None of that kind free: any body put away will do.
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(!B->bOut)return B.Get();
 return nullptr;
}

// One more out of sight: on the ground round the player, behind something or behind their back when there is such a place. Its
// light and its sound stand there a moment first (the aliens' own cue), so the player knows which way to turn.
bool FS47DevWaves::PickSpot(double Near,bool bGate,FVector& Out,S47AlienAI::FSpawnSpot& OutSpot)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 AS47Walker* W=Shooter.Get();
 UWorld* World=M&&M->Web?M->Web->GetWorld():nullptr;
 if(!W||!World)return false;
 const FVector Feet(W->Pos.X,W->FloorY,W->Pos.Z);
 const FVector Eye=S47Three::ToThree(W->EyeUE());
 const FVector2D Ahead(-FMath::Sin(W->Yaw),-FMath::Cos(W->Yaw));
 // INVASION-R2 (Tom 16 Nov: «inne i et rom i garasjen spawner fiender bak spilleren»): never nearer than 25 m, never in the player's
 // view or in plain sight of them, never in a room or under a roof (so never in the room the player is in); out at the arena's
 // edges, and in through its doors (StepBody's way). The ground the walker can stand on first, any ground after; else none now.
 TOptional<FVector> Best;
 S47AlienAI::FSpawnSpot BestSpot;
 double BestScore=-1;
 int32 Tried=0,Near0=0,InView=0,Inside=0,Seen=0;
 const double Turn=FMath::FRand()*2*PI;
 // ALIEN-INPLAY-20261120: in a normal night never nearer than S47AlienInPlay::SpawnMinM
 const double MinM=bInPlay?S47AlienInPlay::SpawnMin(Near):bWatching?FMath::Max(8.,(Near>0?Near:20.)*.75):S47AlienAI::SpawnMinM;
 const double Ring=Near>0?FMath::Max(Near,MinM+2.):34.;
 // INVASION-PATH-20261124: nor in a wall or in what stands there, where the grid of the arena knows the ground
 const S47AlienPath::FGrid* Grid=Pathing&&(bWatching?S47AlienPath::SharedOn():S47AlienPath::On())?Pathing->Grid:nullptr;
 // a spot as the rules see it (the ring below and INVASION-EXTRAS' arena ways in alike)
 const auto Judge=[&](const FVector& Spot0,bool& bHid)
 {
  FCollisionQueryParams Sight(SCENE_QUERY_STAT(S47DevWavesSpawnSight),true,W);
  FHitResult Block;
  bHid=World->LineTraceSingleByChannel(Block,S47Three::ToUE(Eye),S47Three::ToUE(Spot0.X,Spot0.Y+1.,Spot0.Z),ECC_Visibility,Sight);
  const FVector2D P(Spot0.X,Spot0.Z);
  S47AlienAI::FSpawnSpot S;
  S.Dist=FVector2D::Distance(P,FVector2D(Feet.X,Feet.Z));
  S.LookCos=FVector2D::DotProduct(Ahead,(P-FVector2D(Feet.X,Feet.Z)).GetSafeNormal());
  // in plain sight at the edge of the view, where one turn of the head finds it, counts as seen
  S.bSeen=!bHid&&S.LookCos>-.2;
  S.bIndoors=S47DevWavesNav::Indoors(Nav.Get(),World,Spot0,W);
  S.bWalkable=W->Walkable(P.X,P.Y);
  return S;
 };
 for(int32 Tier=0;Tier<2&&!Best;++Tier)
 for(int32 I=0;I<16;++I)for(const double Metres:{Ring*.8,Ring,Ring*1.2,Ring*1.45})
 {
  if(Metres<MinM)continue;
  const double Ang=Turn+I*(2*PI/16);
  const FVector2D C(Feet.X+FMath::Cos(Ang)*Metres,Feet.Z+FMath::Sin(Ang)*Metres);
  FCollisionQueryParams Under(SCENE_QUERY_STAT(S47DevWavesSpawnGround),true,W);
  FHitResult Ground;
  if(!World->LineTraceSingleByChannel(Ground,S47Three::ToUE(C.X,Feet.Y+10.,C.Y),S47Three::ToUE(C.X,Feet.Y-10.,C.Y),ECC_Visibility,Under))continue;
  const double G=S47Three::ToThree(Ground.ImpactPoint).Y;
  if(G-Feet.Y>2.5)continue; // a roof, not the ground
  ++Tried;
  if(Grid&&!Grid->Open(C)){++Inside;continue;}
  const FVector At(C.X,G,C.Y);
  bool bHidden=false;
  const S47AlienAI::FSpawnSpot Spot=Judge(At,bHidden);
  if(!S47AlienAI::SpawnOk(Spot,MinM,Tier))
  {
   Near0+=Spot.Dist<MinM;InView+=Spot.LookCos>S47AlienAI::SpawnConeCos;Inside+=Spot.bIndoors;Seen+=Spot.bSeen;
   continue;
  }
  // hidden, behind, far: the farther out the more it is the arena's edge
  const double Score=(bHidden?3.:0.)+(Spot.LookCos<-.3?1.5:0.)+Spot.Dist/Ring+FMath::FRand()*.9;
  if(Score>BestScore){BestScore=Score;Best=At;BestSpot=Spot;}
 }
 // INVASION-EXTRAS: the arena's ways in and the craft's beam, when the same rules allow them (never in view, nearer than 25 m or inside)
 if(FVector Gate;bGate&&Extras&&!bWatching&&Extras->SpawnPoint(SpawnSerial,Feet,Gate))
 {
  bool bGateHidden=false;
  const S47AlienAI::FSpawnSpot GateSpot=Judge(Gate,bGateHidden);
  if(S47AlienAI::SpawnOk(GateSpot,MinM,1)&&(!Grid||Grid->Open(FVector2D(Gate.X,Gate.Z)))){Best=Gate;BestSpot=GateSpot;}
 }
 if(!Best)
 {
  static double Said=-100;
  if(Age-Said>5.){Said=Age;UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: nowhere to come out yet (%d spots: %d too near, %d in view, %d seen, %d indoors); waits"),Tried,Near0,InView,Seen,Inside);}
  return false;
 }
 Out=*Best;OutSpot=BestSpot;
 return true;
}

bool FS47DevWaves::Spawn(TOptional<S47DevWaves::EKind> Kind,double Near,const FVector* At)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 AS47Walker* W=Shooter.Get();
 if(!W||!M||!M->Web)return false;
 const FVector Feet(W->Pos.X,W->FloorY,W->Pos.Z);
 TOptional<FVector> Best;
 S47AlienAI::FSpawnSpot BestSpot;
 if(At)Best=*At;
 else
 {
  FVector Picked=FVector::ZeroVector;
  if(!PickSpot(Near,true,Picked,BestSpot))return false;
  Best=Picked;
 }
 const int32 PlayerRoom=Nav?S47AlienAI::RoomAt(Nav->Rooms,FVector2D(Feet.X,Feet.Z)):-1;
 UE_LOG(LogS47DevWaves,Verbose,TEXT("S47: INVASION: one comes out %.0f m off, the player in %s"),FVector::Dist(*Best,Feet),PlayerRoom>=0?*Nav->Rooms[PlayerRoom].Id:TEXT("the open"));
 const EKind Want=Kind?*Kind:KindOf(Round.Wave,SpawnSerial);
 FS47DevWaveBody* B=Take(Want);
 if(!B)return false;
 LastSpot=BestSpot;LastBody=B; // (ALIEN-INPLAY-20261120: where it came out, as judged, and which body)
 B->bOut=true;B->At=*Best;B->Yaw=FMath::Atan2(Feet.Z-B->At.Z,Feet.X-B->At.X);
 B->Clock=FMath::FRand()*3;B->Travelled=0;B->Speed=0;B->TouchWait=0;B->Stagger=0;B->StaggerRest=0;B->Fall=-1;B->Blocked=0;B->Steer=0;B->SteerLeft=0;B->MoteWait=0;B->bFizzed=false;
 B->Lean=FSpring();B->Twist=FSpring();
 B->Arrive=ArriveSeconds;
 B->Flank=FlankOf(SpawnSerial)*Rnd(.7,1.15);
 B->PaceK=1.+Rnd(-PaceSpread,PaceSpread);
 B->Hp=HealthOf(B->Kind);
 B->ClipFall=0;B->Side=FMath::RandBool()?1.:-1.;B->bStruckNow=false;B->bVoiced=false;B->bFledVoiced=false;B->SeeWait=0;B->CoverWait=0;B->bCoverOk=false;
 B->Way.Reset();B->WayFrom=B->WayTo=-2;B->WayStep=0;B->bRoute=false;B->Stuck=S47AlienAI::FStuck();B->Stuck.Mark=FVector2D(B->At.X,B->At.Z);B->SideLeft=0;
 B->PathReset();
 S47AlienAI::Begin(B->Brain,B->Kind,SpawnSerial,bWatching?S47AlienAI::EUse::Freeform:S47AlienAI::EUse::Invasion);
 B->Intent=S47AlienAI::FIntent();B->Known=S47AlienAI::FKnown();
 B->Motion.Reset();
 ++SpawnSerial;
 if(UBoxComponent* Root=B->Body.RootComp.Get()){Root->SetRelativeScale3D(B->Scale0);Root->SetVisibility(false,true);}
 if(UStaticMeshComponent* St=B->Statue.Get())St->SetWorldScale3D(B->StatueScale);
 // the cue: a cold light where it will stand, and the aliens' own sound from there (the watchers in Freeform come without it)
 const double Tall=HeightOf(B->Kind);
 if(Fx&&!bWatching)
 {
  const FVector Mid=S47Three::ToUE(B->At+FVector(0,Tall*.5,0));
  const bool bCalm=M->Flow&&M->Flow->bCalmFlash;
  if(FS47DevWaveSprite* S=Fx->Spark(false,Mid,FVector::ZeroVector,FLinearColor(.45f,.8f,1.f),40.,Tall*130.,ArriveSeconds+.25,bCalm?.5:1.3))S->Pow=.6;
  if(FS47DevWaveSprite* S=Fx->Spark(false,S47Three::ToUE(B->At+FVector(0,.08,0)),FVector::ZeroVector,FLinearColor(.4f,.75f,1.f),60.,260.,ArriveSeconds+.5,bCalm?.3:.7))S->Pow=1.4;
 }
 if(M->Audio&&!bWatching)M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.55f,.Rate=float(B->Kind==EKind::Tall?.7:B->Kind==EKind::Small?1.35:B->Kind==EKind::Cosmic?.6:1.),.At=B->At+FVector(0,Tall*.6,0),.Dur=.8f});
 if(bWatching)B->Arrive=0;
 return true;
}

bool FS47DevWaves::PathClear(const FS47DevWaveBody& B,double Heading) const
{
 using namespace S47DevWaves;
 const AS47Walker* W=Shooter.Get();
 UWorld* World=M&&M->Web?M->Web->GetWorld():nullptr;
 if(!World)return true;
 FCollisionQueryParams Probe(SCENE_QUERY_STAT(S47DevWavesProbe),true,W);
 for(const auto& Part:B.Body.All)if(const auto* Own=Part.Get())Probe.AddIgnoredComponent(Own);
 const FVector From=B.At+FVector(0,FMath::Min(.9,HeightOf(B.Kind)*.42),0);
 const FVector To=From+FVector(FMath::Cos(Heading),0,FMath::Sin(Heading))*(RadiusOf(B.Kind)+.6);
 FHitResult Hit;
 return !World->LineTraceSingleByChannel(Hit,S47Three::ToUE(From),S47Three::ToUE(To),ECC_Visibility,Probe);
}

// The alien brain (S47AlienAI) decides; this moves the body as it wants, round what stands in the way, and through it after a while
// (none is left stuck behind a wall). At touch range in INVASION it hurts; in Freeform never. Struck, it gives with the round; shot
// down, it falls by its own clip or collapses in code, lies, and only then thins away into its own light.
void FS47DevWaves::StepBody(FS47DevWaveBody& B,double Dt)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 AS47Walker* W=Shooter.Get();
 UWorld* World=M&&M->Web?M->Web->GetWorld():nullptr;
 UBoxComponent* Root=B.Body.RootComp.Get();
 if(!Root||!W||!World)
 {
  if(B.Fall<0&&!bWatching)Round.Lost();
  B.bOut=false;
  return;
 }
 B.Clock+=Dt;
 const bool bCalm=M->Flow&&M->Flow->bCalmFlash;
 const double Tall=HeightOf(B.Kind);
 const S47AlienAI::EUse Use=bWatching?S47AlienAI::EUse::Freeform:S47AlienAI::EUse::Invasion;
 if(B.Arrive>0)
 {
  // its light stands where it will; then it is there
  B.Arrive-=Dt;
  if(B.Arrive>0)return;
  B.Arrive=0;
  Show(B,true,0);
  if(Fx)for(int32 I=0;I<5;++I)
   if(FS47DevWaveSprite* S=Fx->Spark(false,S47Three::ToUE(B.At+FVector(Rnd(-.3,.3),Rnd(.2,Tall),Rnd(-.3,.3))),FVector(Rnd(-30,30),Rnd(-30,30),Rnd(20,90)),FLinearColor(.5f,.85f,1.f),5.,2.,Rnd(.4,.8),bCalm?.6:1.6))S->Pow=1.5;
  return;
 }
 const auto Aura=[&](double Strength)
 {
  // the Cosmic one's light: its glow on the body, its Niagara, its small lamp; breathing, never off while it stands
  if(B.bGlow)S47TripoNew::StepCosmicGlow(B.Glow,Dt);
  const double Pulse=.5+.5*FMath::Sin(B.Clock*1.9);
  if(UNiagaraComponent* A=B.Aura.Get())
  {
   if(!A->IsActive()&&Strength>0)A->Activate(true);
   if(B.bAuraOwn)S47FxPass::Apply(A,S47FxPass::CosmicFrame(Tall*100.,Pulse,Strength,S47FxPass::Tier(M),bCalm));
   else
   {
    A->SetVariableLinearColor(FName(TEXT("User.OrbColor")),FLinearColor(.45f,.95f,1.f));A->SetVariableFloat(FName(TEXT("User.Size")),float(Tall*60.));
    A->SetVariableFloat(FName(TEXT("User.Brightness")),float(Strength*(.7+.3*Pulse)));A->SetVariableFloat(FName(TEXT("User.Phase")),float(B.Clock));
    S47FxPass::Apply(A,S47FxPass::GlowExtra(3,Strength>0?12:0,.3,S47FxPass::Tier(M)==S47FxPass::ETier::Low,bCalm));
   }
  }
  if(UPointLightComponent* L=B.AuraLight.Get())L->SetIntensity(float(Strength*(14.+8.*Pulse)));
 };
 if(B.Fall>=0&&B.Kind==EKind::Cosmic)
 {
  // INVASION-R2: the Cosmic one does not fall. It flickers (three dark beats a second at most, none with calm flashes), rises a
  // little, turns faster, flares, and comes apart into its own light.
  B.Fall+=Dt;
  B.Brain.State=S47AlienAI::EState::Dead;
  const S47AlienAI::FDissolve D=S47AlienAI::DissolveAt(B.Fall,bCalm);
  if(D.bGone){Aura(0);PutAway(B);return;}
  B.Speed=0;
  Show(B,true,Dt);
  const S47AlienAI::FFigurePose P=S47AlienAI::FigurePose(B.Kind,B.Clock,B.Travelled,0,0);
  Root->SetWorldLocationAndRotation(S47Three::ToUE(B.At+FVector(0,P.Up+D.Rise,0)),FRotator(0,FMath::RadiansToDegrees(B.Yaw)+P.Yaw+D.Spin,P.Roll));
  const double K=FMath::Max(.02,D.Thin);
  if(UStaticMeshComponent* St=B.Statue.Get()){St->SetWorldScale3D(B.StatueScale*FVector(K,K,FMath::Lerp(1.,K,.5)));St->SetVisibility(D.Shown>.5,true);}
  else{Root->SetRelativeScale3D(B.Scale0*K);if(UPoseableMeshComponent* C=B.Body.Creature.Mesh.Get())C->SetVisibility(D.Shown>.5,true);}
  if(Fx)
  {
   if(!B.bFizzed){B.bFizzed=true;Fx->Snd(TEXT("alien_dissolve"),FS47Sound{.Gain=.55f,.Rate=.7f,.At=B.At+FVector(0,Tall*.5,0)});}
   B.MoteWait-=Dt;
   if(B.MoteWait<=0)
   {
    // motes of its light, from all over the body, rising
    B.MoteWait=.03;
    const FVector From=B.At+FVector(Rnd(-.35,.35)*K,P.Up+D.Rise+Rnd(.1,Tall),Rnd(-.35,.35)*K);
    if(FS47DevWaveSprite* S=Fx->Spark(false,S47Three::ToUE(From),FVector(Rnd(-20,20),Rnd(-20,20),Rnd(60,160)),FLinearColor(.45f,.95f,1.f),Rnd(3.,7.),1.5,Rnd(.8,1.5),bCalm?.5:1.4)){S->Pow=1.4;S->Drag=.5;}
   }
  }
  Aura(.8*D.Glow*K+.2*D.Glow);
  return;
 }
 if(B.Fall>=0)
 {
  B.Fall+=Dt;
  B.Brain.State=S47AlienAI::EState::Dead;
  const S47AlienAI::FCollapse C=B.ClipFall>0?S47AlienAI::AfterClipAt(B.Fall,B.ClipFall):B.bCrumple?S47AlienAI::CrumpleAt(B.Fall,B.Side):S47AlienAI::CollapseAt(B.Kind,B.Fall,B.Side);
  if(C.bGone){Aura(0);PutAway(B);return;}
  B.Speed=0;
  // F5: crumpling, its standing clip is posed only until the pose it was struck in is taken; then the crumple alone poses it
  if(!B.bCrumple||B.CrumpleBase.IsEmpty())Show(B,true,Dt);
  // the collapse in code (a kind with no fall clip): the knees, over with its weight, the give as it lands; after a clip only the sink
  // PLAY-1126-14: crumpling, the root only sags a little to its side (CrumpleAt: Pitch 0); the legs and the back do the rest
  const FRotator Down=B.ClipFall>0?FRotator(0,FMath::RadiansToDegrees(B.Yaw),0):FRotator(C.Pitch,FMath::RadiansToDegrees(B.Yaw),C.Roll+B.Twist.X*(B.bCrumple?.5:1.));
  Root->SetWorldLocationAndRotation(S47Three::ToUE(B.At-FVector(0,C.Sink,0)),Down);
  if(B.bCrumple&&!B.bCrumpleSettled)
  {
   UPoseableMeshComponent* Mesh=B.Body.Creature.Mesh.Get();
   // the pose it stood in when struck, taken once; the crumple is laid over that held pose (decided, bones and all, when it was struck)
   if(Mesh&&B.CrumpleBase.Num()!=Mesh->BoneSpaceTransforms.Num())B.CrumpleBase=Mesh->BoneSpaceTransforms;
   B.Body.Creature.Crumple(B.CrumpleBase,C.Bend,C.Fold);
   // once it lies and its settling give has died away (half a second), the pose is left as it is: nothing more to pose
   B.bCrumpleSettled=C.bDown&&B.Fall>S47AlienAI::CrumpleSeconds+.5;
  }
  // the Nordic (baked) folds as it goes down: its height gives at the knees before it goes over
  if(B.Kind==EKind::Nordic)if(UStaticMeshComponent* St=B.Statue.Get())St->SetWorldScale3D(B.StatueScale*FVector(1,1,S47AlienAI::CrumpleSquash(C))*FMath::Max(.02,C.Thin));
  if(C.Thin<1.)
  {
   Root->SetRelativeScale3D(B.Scale0*FMath::Max(.02,C.Thin));
   if(B.Kind!=EKind::Nordic)if(UStaticMeshComponent* St=B.Statue.Get())St->SetWorldScale3D(B.StatueScale*FMath::Max(.02,C.Thin));
   if(Fx)
   {
    if(!B.bFizzed){B.bFizzed=true;Fx->Snd(TEXT("alien_dissolve"),FS47Sound{.Gain=.5f,.Rate=float(B.Kind==EKind::Tall?.8:1.1),.At=B.At+FVector(0,.3,0)});}
    B.MoteWait-=Dt;
    if(B.MoteWait<=0)
    {
     B.MoteWait=.04;
     // (it lies back from its feet, along its yaw turned about: the motes come from along that line)
     const double Along=Rnd(0.,Tall)*(B.ClipFall>0?.6:1.)*(1.-(1.-C.Thin)*.5);
     const FVector From=B.At-FVector(FMath::Cos(B.Yaw),0,FMath::Sin(B.Yaw))*Along+FVector(Rnd(-.2,.2),Rnd(.05,.3),Rnd(-.2,.2));
     if(FS47DevWaveSprite* S=Fx->Spark(false,S47Three::ToUE(From),FVector(Rnd(-25,25),Rnd(-25,25),Rnd(50,130)),FLinearColor(.55f,.9f,1.f),Rnd(3.,6.),1.5,Rnd(.7,1.3),bCalm?.5:1.5)){S->Pow=1.3;S->Drag=.6;}
     if(FS47DevWaveSprite* S=Fx->Spark(true,S47Three::ToUE(From),FVector(Rnd(-15,15),Rnd(-15,15),Rnd(20,60)),FLinearColor(.02f,.025f,.03f),18.,46.,Rnd(.5,.9),.02,.3)){S->Pow=1.2;S->Drag=1.;}
    }
   }
  }
  Aura(C.bDown?.35*C.Thin:.8);
  return;
 }
 const FVector Feet(W->Pos.X,W->FloorY,W->Pos.Z);
 const FVector2D To(Feet.X-B.At.X,Feet.Z-B.At.Z);
 const double Dist=To.Size(),Face=FMath::Atan2(To.Y,To.X);
 B.TouchWait=FMath::Max(0.,B.TouchWait-Dt);
 B.Stagger=FMath::Max(0.,B.Stagger-Dt);
 B.StaggerRest=FMath::Max(0.,B.StaggerRest-Dt);
 B.Lean.Step(Dt,4.2,.5);
 B.Twist.Step(Dt,4.8,.5);
 FCollisionQueryParams Own(SCENE_QUERY_STAT(S47DevWavesSense),true,W);
 for(const TSharedPtr<FS47DevWaveBody>& O:Bodies)for(const auto& Part:O->Body.All)if(const auto* P=Part.Get())Own.AddIgnoredComponent(P);
 // ---- what it perceives: the player, the lamp on it, a shot, the gun down, its own kind round it, something to stand behind ----
 S47AlienAI::FSense S;
 S.Dist=Dist;S.Face=Face;S.PlayerLowness=W->Sneak();
 S.Night=bWatching&&M&&M->Freeform?FS47FreeformSession::NightOf(M->Freeform->Clock()):0; // LOOP-R4C: bold from night five (S47AlienAI::BoldFrom)
 if(bInPlay)S.Night=S47AlienInPlay::BrainNight(PlayOut.Mode,S.Night); // ALIEN-INPLAY-20261120: one that only watches keeps the first nights' rule
 if(S47AlienSense::On())
 {
  // ALIEN-SENSE-20261123 (S47AlienSense.h): the shared perception tick senses for it (how squarely the player looks, the lamp on it, the
  // shot, its line of sight from .9 of its height every .2 to .3 s: the same numbers, the same line to the walker's own eye, the same
  // draw) and keeps what it knows in the figures' one table; s47.alien.SharedSense 0: here, as before.
  S47AlienSense::FWatchIn See;
  See.Kind=B.Kind;See.Feet=B.At;See.PlayerFeet=Feet;See.PlayerEye=S47Three::ToThree(W->EyeUE());See.To=To;See.Dist=Dist;
  See.PlayerAhead=FVector2D(-FMath::Sin(W->Yaw),-FMath::Cos(W->Yaw));
  See.bLamp=(Fx.IsValid()&&!GunLampDark())||(M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn);
  See.bShot=Running()&&Age-LastShot<.15;
  const auto Line=[World,W,&Own](const FVector& From,const FVector&){FHitResult Hit;return !World->LineTraceSingleByChannel(Hit,S47Three::ToUE(From),W->EyeUE(),ECC_Visibility,Own);};
  const auto Roll=[](){return FMath::FRand();};
  S47AlienSense::Watcher(S,B.SeeWait,B.bSee,Dt,See,Line,Roll,&S47AlienSense::Live(),&B);
  S.bReloading=Running()&&(Gun.Reload>0||Gun.Mag<=0);
 }
 else
 {
 {
  const FVector2D Ahead(-FMath::Sin(W->Yaw),-FMath::Cos(W->Yaw));
  const double Dot=Dist>.01?FVector2D::DotProduct(Ahead,(-To)/Dist):0.;
  S.PlayerLook=FMath::Clamp(Dot,0.,1.);
  // the gun's lamp (22 degrees, about 48 m) or the night's flashlight
  const bool bLamp=(Fx.IsValid()&&!GunLampDark())||(M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn);
  S.Light=bLamp?FMath::Clamp((Dot-.927)/.06,0.,1.)*FMath::Clamp(1.-Dist/48.,0.,1.):0.;
  S.PlayerLit=bLamp?1.:.35;
 }
 S.Noise=Running()&&Age-LastShot<.15?1.:0.;
 S.bReloading=Running()&&(Gun.Reload>0||Gun.Mag<=0);
 B.SeeWait-=Dt;
 if(B.SeeWait<=0)
 {
  B.SeeWait=.2+.1*FMath::FRand();
  FHitResult Hit;
  B.bSee=!World->LineTraceSingleByChannel(Hit,S47Three::ToUE(B.At+FVector(0,Tall*.9,0)),W->EyeUE(),ECC_Visibility,Own);
 }
 }
 S.bCanSee=B.bSee;
 for(const TSharedPtr<FS47DevWaveBody>& O:Bodies)
 {
  if(O.Get()==&B||!O->bOut||O->Fall>=0||O->Arrive>0||O->Kind!=B.Kind)continue;
  if(FVector2D(O->At.X-B.At.X,O->At.Z-B.At.Z).Size()<14.)++S.Allies;
  if(O->Brain.Serial<B.Brain.Serial)++S.Index;
 }
 S.HealthK=double(B.Hp)/FMath::Max(1,HealthOf(B.Kind));
 S.bStruck=B.bStruckNow;B.bStruckNow=false;
 // cover: a few places towards the player that the player cannot see (a truck, a building, a rock), looked for now and then
 B.CoverWait-=Dt;
 if(B.CoverWait<=0&&S47AlienAI::Profile(B.Kind).Cover>0&&Dist>8.)
 {
  B.CoverWait=.7+.4*FMath::FRand();
  B.bCoverOk=false;
  double BestD=1e9;
  for(int32 I=0;I<7;++I)
  {
   const double A=Face+(I-3)*.42,R=FMath::Min(Dist*.45,9.)*(.6+.1*(I%3));
   const FVector2D C(B.At.X+FMath::Cos(A)*R,B.At.Z+FMath::Sin(A)*R);
   FHitResult Hit;
   if(!World->LineTraceSingleByChannel(Hit,W->EyeUE(),S47Three::ToUE(C.X,B.At.Y+.8,C.Y),ECC_Visibility,Own))continue; // seen from there: no cover
   if(Hit.Distance<200.f)continue; // (something at the player's own feet)
   const double D=FVector2D::Distance(C,FVector2D(Feet.X,Feet.Z));
   if(D<BestD){BestD=D;B.CoverAt=C;B.bCoverOk=true;}
  }
 }
 if(B.bCoverOk)
 {
  const FVector2D Off=B.CoverAt-FVector2D(B.At.X,B.At.Z);
  S.bCover=true;S.CoverDist=Off.Size();S.CoverHeading=FMath::Atan2(Off.Y,Off.X);
 }
 // ALIEN-AI-RISK-20261120: what it may go on (S47AlienAI::Observed); S itself stays the owner's true reading, for the body's own rules
 // ALIEN-OWNER-20261123: the Tall One is its one decision owner's (FS47TallOne: the same brain through the same Observed, INVASION's
 // true reading the named exception there too); s47.alien.TallOwner 0: called here, as before (the same answers). The Pale One and the
 // small one the same (FS47PaleOne, FS47SmallOne; s47.alien.PaleOwner 0, s47.alien.SmallOwner 0: called here).
 // INV-SNEAK-20261202 (S47InvasionSneak.h, s47.inv.Sneak): in INVASION a figure goes by what it perceives of a player who keeps low
 // and dark (SIn: S itself while it perceives them, or the rule off); a lost one searches (its intent shaped after). Freeform: S.
 FS47InvasionSneakRun* InvSneak=!bWatching&&Extras?Extras->SneakRun():nullptr;
 const S47AlienAI::FSense SIn=InvSneak?InvSneak->Sense(B.Brain.Serial,B.Kind,S,FVector2D(B.At.X,B.At.Z),FVector2D(Feet.X,Feet.Z),Dt,&B.At):S;
 // HORROR-SETS-20261202 (s47.inv.SneakQuiet): found again, it is heard from the body (its own notice voice, else the radio's chirp)
 if(InvSneak&&InvSneak->TakeFoundVoice(B.Brain.Serial))
 {
  const FVector Mouth=B.At+FVector(0,HeightOf(B.Kind)*.8,0);
  if(!(Voices&&Voices->Say(B.Kind,S47InvasionVoice::EEvent::Notice,Mouth,FVector(Feet.X,Feet.Y+1.6,Feet.Z),Age,int32(GetTypeHash(&B))))&&M->Audio)
   M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.45f,.Rate=float(B.Kind==EKind::Tall?.75:B.Kind==EKind::Small?1.4:1.05),.At=Mouth,.Dur=.4f});
 }
 S47AlienAI::FIntent I=B.Kind==EKind::Tall&&FS47TallOne::On()
  ?FS47TallOne::Think(B.Brain,B.Known,SIn,FVector2D(B.At.X,B.At.Z),FVector2D(Feet.X,Feet.Z),B.Yaw,Use,Dt)
  :FS47PaleOne::Owns(B.Kind)&&FS47PaleOne::On()
  ?FS47PaleOne::Think(B.Brain,B.Known,SIn,FVector2D(B.At.X,B.At.Z),FVector2D(Feet.X,Feet.Z),B.Yaw,Use,Dt)
  :FS47SmallOne::Owns(B.Kind)&&FS47SmallOne::On()
  ?FS47SmallOne::Think(B.Brain,B.Known,SIn,FVector2D(B.At.X,B.At.Z),FVector2D(Feet.X,Feet.Z),B.Yaw,Use,Dt)
  :S47AlienAI::Think(B.Brain,B.Kind,S47AlienAI::Observed(B.Known,B.Kind,SIn,FVector2D(B.At.X,B.At.Z),FVector2D(Feet.X,Feet.Z),B.Yaw,Use),Use,Dt);
 if(InvSneak)InvSneak->Shape(B.Brain.Serial,I);
 B.Intent=I;
 // INVASION-VOICES-20261116: it has seen the player (fully aware): its voice, once, from where it stands
 if(Voices&&!bWatching&&!B.bVoiced&&B.Brain.Aware>=.9&&Round.Phase==EPhase::Fight)
 {
  B.bVoiced=true;
  Voices->Say(B.Kind,S47InvasionVoice::EEvent::Notice,B.At+FVector(0,HeightOf(B.Kind)*.8,0),FVector(Feet.X,Feet.Y+1.6,Feet.Z),Age,int32(GetTypeHash(&B)));
 }
 // AMBIENT2-20261116 (Tom: the INVASION voices in ordinary play too): a Freeform watcher that has seen you, or that slips away, may
 // be heard out in the dark, sparingly (S47InvasionVoice::FreeformMay). It never touches and is never shot, so its attack, hit and
 // death are not heard here: its flight takes the hit's voice (a start), its noticing the notice's.
 if(Voices&&bWatching)
 {
  using namespace S47InvasionVoice;
  const bool bFled=B.Brain.State==S47AlienAI::EState::Flee||B.Brain.State==S47AlienAI::EState::Vanish;
  const bool bNotice=!B.bVoiced&&B.Brain.Aware>=.9;
  if(bNotice||(bFled&&!B.bFledVoiced))
  {
   const FVector Mouth=B.At+FVector(0,HeightOf(B.Kind)*.8,0),Ear(Feet.X,Feet.Y+1.6,Feet.Z);
   if(bNotice)B.bVoiced=true;else B.bFledVoiced=true;
   // LOOP-R4C: the first voice of the game comes from behind, fifteen metres off or more and out of sight (FreeformFirstMay)
   const bool bFirstVoice=FreeVoiceAt<-1e8;
   if(FreeformMay(Age,FreeVoiceAt,FVector::Dist(Mouth,Ear),FMath::FRand())&&(!bFirstVoice||FreeformFirstMay(FVector::Dist(Mouth,Ear),S.PlayerLook))&&Voices->Say(B.Kind,bNotice?EEvent::Notice:EEvent::Hit,Mouth,Ear,Age,int32(GetTypeHash(&B)),FreeformScale))
    FreeVoiceAt=Age;
  }
 }
 // the Cosmic one is somewhere else: out where it stood, in again round the side
 if(B.Brain.bBlink)
 {
  B.Brain.bBlink=false;
  const double A=Face+PI+(FMath::RandBool()?1.:-1.)*Rnd(.6,1.1),R=FMath::Max(7.,Dist+Rnd(-3.,2.));
  const FVector Old=B.At;
  B.At=FVector(Feet.X+FMath::Cos(A)*R,B.At.Y,Feet.Z+FMath::Sin(A)*R);
  FHitResult G;
  if(World->LineTraceSingleByChannel(G,S47Three::ToUE(B.At+FVector(0,6,0)),S47Three::ToUE(B.At-FVector(0,8,0)),ECC_Visibility,Own))B.At.Y=S47Three::ToThree(G.ImpactPoint).Y;
  // (INVASION-R2: never into a room the player is not in, nor through a wall into theirs)
  if(Nav&&S47AlienAI::RoomAt(Nav->Rooms,FVector2D(B.At.X,B.At.Z))!=S47AlienAI::RoomAt(Nav->Rooms,FVector2D(Old.X,Old.Z)))B.At=Old;
  // (INVASION-PATH-20261124: nor into a wall, or to where no way leads from where it stood)
  if(Pathing&&Pathing->Grid&&(bWatching?S47AlienPath::SharedOn():S47AlienPath::On())&&Pathing->Grid->In(FVector2D(B.At.X,B.At.Z))
   &&(!Pathing->Grid->Open(FVector2D(B.At.X,B.At.Z))||(Pathing->Grid->In(FVector2D(Old.X,Old.Z))&&Pathing->Grid->Open(FVector2D(Old.X,Old.Z))&&!Pathing->Grid->Same(FVector2D(B.At.X,B.At.Z),FVector2D(Old.X,Old.Z)))))B.At=Old;
  // (REVIEW3-20261125: the same-way rule only from an open cell: one already in a wall may blink out of it)
  if(Fx)for(const FVector& P:{Old,B.At})
   if(FS47DevWaveSprite* Sp=Fx->Spark(false,S47Three::ToUE(P+FVector(0,Tall*.5,0)),FVector::ZeroVector,FLinearColor(.45f,.95f,1.f),30.,Tall*110.,.5,bCalm?.4:1.1))Sp->Pow=1.;
  if(M->Audio)M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.35f,.Rate=.5f,.At=B.At+FVector(0,Tall*.6,0),.Dur=.5f});
 }
 // ---- moving as the brain wants, round what stands in the way ----
 const bool bFight=bWatching||Round.Phase==EPhase::Fight;
 const double Base=bWatching?1.7:WaveSpeed(Round.Wave);
 double Pace=0,Head=I.Heading,WantPace=I.Pace;
 // INVASION-R2: the way through the buildings. Not in the player's room: to the near side of the next door on the way (a point
 // before the opening), through it to the far side, then the next; in the player's room, as the brain wants.
 const FVector2D Me(B.At.X,B.At.Z);
 const int32 MyRoom=Nav?S47AlienAI::RoomAt(Nav->Rooms,Me):-1,PlRoom=Nav?S47AlienAI::RoomAt(Nav->Rooms,FVector2D(Feet.X,Feet.Z)):-1;
 B.bRoute=false;
 // INVASION-PATH-20261124 (s47.invasion.Pathing, S47AlienPath.h): inside the grid of the arena's real walk it heads over that:
 // with a straight walk open to the player, as the brain wants; else along the way found, door by door. Where it is going: at the
 // player, or (INVASION-SARO-POWER) to SARO's generator, or where -S47InvasionPathTest sends it. Outside the grid, or with no way
 // known, as before.
 const FVector2D PlayerAt(Feet.X,Feet.Z);
 FVector2D GoalAt=PlayerAt;
 const bool bGoal=!bWatching&&(B.bTestGoal||(Extras&&Extras->Goal(B.Brain.Serial,GoalAt)));
 if(B.bTestGoal)GoalAt=B.TestGoal;
 const double GoalStop=B.bTestGoal?.6:S47InvasionExtras::GenReachM*.6;
 const bool bGrid=Pathing&&Pathing->Grid&&(bWatching?S47AlienPath::SharedOn():S47AlienPath::On());
 // ALIEN-PATH-20261124: Freeform's watchers and night-5 encounters (s47.alien.SharedPathing) go the same way, by their own rules:
 // the brain's heading and pace as they are (never faster, never nearer), only round a wall by the door when it heads for the
 // player and a wall is between; nothing pushes one that stands, and none is ever taken out and put in again.
 B.bQueued=false; // REVIEW3-20261125: set again below each tick it waits (so it clears when the fight/pace block is skipped)
 B.bPathing=bGrid&&Pathing->Grid->In(Me)&&PathSteer(B,I,PlayerAt,GoalAt,bGoal,GoalStop,Dt,Head,WantPace);
 if(!B.bPathing){B.bTrail=false;B.bQueued=false;}
 // REVIEW3-20261125: only a way found over the grid sets the old door route aside; with no way found it goes door by door as before
 if(B.bPathing){B.Way.Reset();B.WayFrom=B.WayTo=-2;B.WayStep=0;}
 else if(Nav&&MyRoom!=PlRoom&&B.Brain.State!=S47AlienAI::EState::Lurk)
 {
  if(B.WayFrom!=MyRoom||B.WayTo!=PlRoom){S47AlienAI::Route(Nav->Portals,MyRoom,PlRoom,B.Way);B.WayFrom=MyRoom;B.WayTo=PlRoom;B.WayStep=0;}
  if(B.Way.Num()>0&&Nav->Portals.IsValidIndex(B.Way[0]))
  {
   const S47AlienAI::FPortal& P=Nav->Portals[B.Way[0]];
   B.WayAt=S47AlienAI::PortalPoint(P,MyRoom,B.WayStep==1);
   // at the near side: on through the opening (straight across it, never round its frame)
   if(B.WayStep==0&&FVector2D::Distance(Me,B.WayAt)<.45){B.WayStep=1;B.WayAt=S47AlienAI::PortalPoint(P,MyRoom,true);B.Stuck.Tries=0;}
   const FVector2D To2=B.WayAt-Me;
   Head=FMath::Atan2(To2.Y,To2.X);
   WantPace=FMath::Max(I.Pace,.75);
   B.bRoute=true;
  }
 }
 else{B.Way.Reset();B.WayFrom=B.WayTo=-2;B.WayStep=0;}
 // INVASION-SARO-POWER-20261116: at the SARO yard a quarter of the wave makes for SARO's own generator while the station has power
 // (it stands there to sabotage it: FS47InvasionExtras counts it), not for the player
 if(!B.bPathing&&!B.bRoute&&bGoal)
 {
  const FVector2D To2=GoalAt-Me;
  Head=FMath::Atan2(To2.Y,To2.X);
  WantPace=To2.Size()>GoalStop?FMath::Max(I.Pace,.7):0.;
 }
 B.SideLeft=FMath::Max(0.,B.SideLeft-Dt);
 if(bFight&&B.Stagger<=0&&WantPace>0)
 {
  const double Want=Head;
  B.SteerLeft-=Dt;
  if(B.SteerLeft<=0)B.Steer=0;
  bool bClear=false;
  // (INVASION-PATH-20261124: over the grid nothing is probed for: its step is kept out of the walls; at a narrow place another is
  // passing it waits, a second and a half at most)
  if(B.bPathing)
  {
   const S47AlienPath::FGrid& G=*Pathing->Grid;
   const FVector2D Dir(FMath::Cos(Head),FMath::Sin(Head));
   bool bWait=false;
   if(FMath::Min(G.Clear(Me),G.Clear(Me+Dir*.5))<S47AlienPath::NarrowM)
    for(const TSharedPtr<FS47DevWaveBody>& O:Bodies)
     if(O.Get()!=&B&&O->bOut&&O->Fall<0&&O->Arrive<=0&&!O->bQueued&&S47AlienPath::WaitsFor(Me,Dir,B.Brain.Serial,FVector2D(O->At.X,O->At.Z),O->PathDir,O->Brain.Serial)){bWait=true;break;}
   // REVIEW3-20261125: waits only while under the 1.5 s cap (it latched on for good before)
   B.bQueued=bWait&&B.QueueSpent<1.5;
   if(B.bQueued)B.QueueSpent+=Dt;
   else if(!bWait)B.QueueSpent=FMath::Max(0.,B.QueueSpent-Dt*.5);
   bClear=true;
  }
  else if(B.SideLeft>0){Head=B.SideHeading;bClear=true;}
  // on the way through a door and near it: straight at the opening (the frame's edges would turn it aside)
  else if(B.bRoute&&FVector2D::Distance(Me,B.WayAt)<3.){bClear=true;}
  else for(const double Try:{B.Steer,0.,.75,-.75,1.5,-1.5})
  {
   if(!PathClear(B,Want+Try))continue;
   if(Try!=0&&Try!=B.Steer){B.Steer=Try;B.SteerLeft=.6;}
   Head=Want+Try;bClear=true;
   break;
  }
  if(bClear)B.Blocked=0;else B.Blocked+=Dt;
  if(bClear||B.Blocked>1.2)Pace=Base*PaceOf(B.Kind)*B.PaceK*WantPace*(B.bQueued?.12:1.);
 }
 B.PathDir=FVector2D(FMath::Cos(Head),FMath::Sin(Head));
 // held against something (it wants to go and comes no nearer): a step aside, and still held, on to its next point
 // INVASION-PATH-20261124: over the grid, held is under .3 m on in 2 s while it tries to move: a new way, three times; then it backs
 // off and goes round the place; then, out of the player's sight, it is taken out and comes in again at a way in (never in view)
 if(B.bPathing)
 {
  const bool bTrying=bFight&&B.Stagger<=0&&WantPace>0&&!B.bQueued&&(bGoal||Dist>(bWatching?S47AlienAI::FreeformNearM:TouchReach*1.6));
  S47AlienPath::EStuck Was=S47AlienPath::StepStuck(B.Held,Me,bTrying,Dt);
  if(bWatching&&Was==S47AlienPath::EStuck::Respawn){Was=S47AlienPath::EStuck::BackOff;B.Held.Replans=S47AlienPath::StuckReplans;} // (Freeform: never taken out; it backs off again)
  switch(Was)
  {
  case S47AlienPath::EStuck::Replan:
   B.bTrail=false;B.bNoPath=false;B.ForceTrail=3.;
   if(S47AlienPath::DebugOn())UE_LOG(LogS47DevWaves,Display,TEXT("S47: inv ai: %d %s held in %s (%.1f %.1f), a new way (%d)"),B.Brain.Serial,S47DevWavesLocal::KindName(B.Kind),Pathing->Grid->Where(Me),Me.X,Me.Y,B.Held.Replans);
   break;
  case S47AlienPath::EStuck::BackOff:
   B.Avoid.Add({Me,1.5});B.AvoidLeft=12.;B.BackLeft=.8;B.BackHeading=Head+PI;B.bTrail=false;B.bNoPath=false;B.ForceTrail=5.;
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: %s: a %s held in %s (%.1f %.1f) after %d new ways: it backs off and goes round"),bWatching?TEXT("alien path"):TEXT("INVASION"),S47DevWavesLocal::KindName(B.Kind),Pathing->Grid->Where(Me),Me.X,Me.Y,S47AlienPath::StuckReplans);
   break;
  case S47AlienPath::EStuck::Respawn:
   if(!B.bSee&&Relocate(B))return;
   B.BackLeft=.8;B.BackHeading=Head+PI*(FMath::RandBool()?.75:-.75);B.bTrail=false;B.bNoPath=false;
   break;
  default: break;
  }
 }
 else
 switch(S47AlienAI::StepStuck(B.Stuck,Me,bFight&&B.Stagger<=0&&WantPace>0&&Dist>(bWatching?S47AlienAI::FreeformNearM:TouchReach*1.6),Dt))
 {
 case S47AlienAI::EStuck::Side:
  B.SideHeading=Head+(FMath::RandBool()?1.:-1.)*PI*.5;B.SideLeft=.7;
  break;
 case S47AlienAI::EStuck::Skip:
  if(B.bRoute&&!B.bSee)
  {
   // out of the player's sight: it is through (to the far side of the door it is held at)
   B.At.X=B.WayAt.X;B.At.Z=B.WayAt.Y;
   if(B.WayStep==0&&Nav&&B.Way.Num()>0)
   {
    const FVector2D Far=S47AlienAI::PortalPoint(Nav->Portals[B.Way[0]],MyRoom,true);
    B.At.X=Far.X;B.At.Z=Far.Y;
   }
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: a %s held at a door, put through it"),S47DevWavesLocal::KindName(B.Kind));
  }
  else{B.SideHeading=Head+PI*(FMath::RandBool()?.75:-.75);B.SideLeft=1.2;}
  break;
 default: break;
 }

 // it turns to where it goes, and when it stands, to the player (they watch you)
 const double Turn=Pace>.05?Head:Face;
 B.Yaw+=FMath::UnwindRadians(Turn-B.Yaw)*FMath::Min(1.,Dt*(Pace>.05?7.:3.));
 const double Keep=Use==S47AlienAI::EUse::Freeform?S47AlienAI::FreeformNearM*.8:TouchReach*.7;
 // (on its way through a door the wall is between: no keeping off; over the grid: kept off when a straight walk to the player is open)
 double Moved=FMath::Min(Pace*Dt,FMath::Max(0.,FMath::Cos(Head-Face)>0&&(B.bPathing&&!bWatching?B.bLine:!B.bRoute)?Dist-Keep:1e9));
 if(B.bPathing)Moved=PathMove(B,Head,Moved,Dt);
 else{B.At.X+=FMath::Cos(Head)*Moved;B.At.Z+=FMath::Sin(Head)*Moved;}
 if(B.Stagger>0&&B.Kind==EKind::Tall)
 {
  // the Tall One reels: a step and a half back off the line of the fire (INVASION-PATH: never into a wall)
  const double Back=1.5*FMath::Min(1.,B.Stagger/StaggerSeconds)*Dt;
  const FVector2D Reel(B.At.X-FMath::Cos(Face)*Back,B.At.Z-FMath::Sin(Face)*Back);
  const FVector2D End=B.bPathing?Pathing->Grid->Slide(FVector2D(B.At.X,B.At.Z),Reel):Reel;
  B.At.X=End.X;B.At.Z=End.Y;
 }
 B.Travelled+=Moved;B.Speed=Dt>0?Moved/Dt:0.;
 // The ground under it, not its own stand-in parts.
 {
  FHitResult Floor;
  if(World->LineTraceSingleByChannel(Floor,S47Three::ToUE(B.At.X,B.At.Y+1.,B.At.Z),S47Three::ToUE(B.At.X,B.At.Y-3.,B.At.Z),ECC_Visibility,Own))
   B.At.Y=FMath::FInterpTo(B.At.Y,S47Three::ToThree(Floor.ImpactPoint).Y,Dt,12.);
 }
 if(!bWatching&&bFight&&I.bMayHurt&&B.Stagger<=0&&B.TouchWait<=0&&Dist<=TouchReach&&FMath::Abs(B.At.Y-Feet.Y)<2.&&(B.bPathing?!Pathing->Grid->Wall(FVector2D(B.At.X,B.At.Z),PlayerAt):MyRoom==PlRoom)&&!S47AlienPath::TestFlag()) // (never through a wall; INVASION-PATH: by the grid's straight walk, so in a doorway too)
 {
  B.TouchWait=TouchGap;
  if(S47AlienAI::Profile(B.Kind).Attack!=ES47Clip::Num){B.Brain.Act=S47AlienAI::Profile(B.Kind).Attack;B.Brain.ActLeft=.5;}
  Round.Touched();
  if(Voices)Voices->Say(B.Kind,S47InvasionVoice::EEvent::Attack,B.At+FVector(0,HeightOf(B.Kind)*.8,0),FVector(Feet.X,Feet.Y+1.6,Feet.Z),Age,int32(GetTypeHash(&B)));
  if(W->bHeadMotion)W->Shake=FMath::Max(W->Shake,.75);
  if(Fx)
  {
   Fx->Snd(TEXT("player_hurt"),FS47Sound{.Gain=.85f,.Rate=float(Rnd(.92,1.06))},TEXT("thudSoft"));
   if(Stage)S47InvasionChip::Layer(M->Audio.Get(),TEXT("damage"),.5f); // INVASION-CHIP-20261126
   Fx->ViewPitch.Kick(-1.6,7.);
   Fx->ViewYaw.Kick(Rnd(-1.4,1.4),7.);
  }
  if(M->Audio&&Age-HurtSaid>1.6){HurtSaid=Age;M->Audio->Gasp();}
  if(HudText)
  {
   // where from, for the mark on the screen: clockwise from straight ahead
   const FVector2D Ahead(-FMath::Sin(W->Yaw),-FMath::Cos(W->Yaw)),Right(FMath::Cos(W->Yaw),-FMath::Sin(W->Yaw)),From(-To.X,-To.Y);
   int32 Slot=0;
   for(int32 K=1;K<3;++K)if(HudText->HurtAt[K]<HudText->HurtAt[Slot])Slot=K;
   HudText->HurtAt[Slot]=1;
   HudText->HurtDeg[Slot]=float(FMath::RadiansToDegrees(FMath::Atan2(FVector2D::DotProduct(From,Right),FVector2D::DotProduct(From,Ahead))));
   HudText->HurtK=1;
  }
  if(Round.Phase==EPhase::Dead)
  {
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: the player went down in wave %d, score %d"),Round.Wave,Round.Score);
   if(M->Audio)M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.5f,.Rate=.7f,.Dur=2.5f});
  }
 }
 // gone in Freeform: it slipped away
 if(bWatching&&I.Shown<=.02){Aura(0);PutAway(B);return;}
 Show(B,true,Dt);
 // struck: back and round with the round, over its own walk
 if(FMath::Abs(B.Lean.X)>.05||FMath::Abs(B.Twist.X)>.05)Root->AddLocalRotation(FRotator(B.Lean.X,B.Twist.X,0));
 if(Taken&&Taken->LookUp()>.01)Root->AddLocalRotation(FRotator(Taken->LookUp(),0,0)); // (taken: they stop, and look up)
 Aura(I.Shown);
 if(S47AlienAI::DebugOn())DrawDebug(B);
}

// ---------- INVASION-PATH-20261124: the way over the grid (S47AlienPath.h) ----------

// Where it heads this step and how fast it wants to go; false: no way is known (as before this step, by the probe).
bool FS47DevWaves::PathSteer(FS47DevWaveBody& B,const S47AlienAI::FIntent& I,const FVector2D& Player,const FVector2D& GoalAt,bool bGoal,double StopM,double Dt,double& Head,double& WantPace)
{
 const S47AlienPath::FGrid& G=*Pathing->Grid;
 const FVector2D Me(B.At.X,B.At.Z);
 const FVector2D Target=bGoal?GoalAt:Player;
 B.TrailAge+=Dt;
 B.ForceTrail=FMath::Max(0.,B.ForceTrail-Dt);
 B.AvoidLeft-=Dt;
 if(B.AvoidLeft<=0&&B.Avoid.Num()>0)B.Avoid.Reset();
 const TArray<S47AlienPath::FAvoid>* Avoid=B.Avoid.Num()>0?&B.Avoid:nullptr;
 // a straight walk to the player (to where a body may stand nearest him: he may stand against a wall) and to its goal, now and then
 B.LineWait-=Dt;
 if(B.LineWait<=0)
 {
  B.LineWait=.2+.1*FMath::FRand();
  FVector2D At=Player;
  B.bLine=G.Nearest(Player,.8,At)&&G.Line(Me,At);
  B.bGoalLine=bGoal?G.Line(Me,GoalAt):B.bLine;
 }
 // in a wall (a blink, a reel, a push put it there): out by the nearest way
 if(!G.Open(Me))
 {
  FVector2D Out;
  B.bTrail=false;
  if(!G.Nearest(Me,4.,Out))return false;
  Head=FMath::Atan2(Out.Y-Me.Y,Out.X-Me.X);
  WantPace=bWatching?FMath::Max(WantPace,.5):FMath::Max(WantPace,.75);
  return true;
 }
 const bool bFree=bWatching; // Freeform: the brain's own pace, never more
 if(B.BackLeft>0){B.BackLeft-=Dt;Head=B.BackHeading;WantPace=bFree?I.Pace:.8;B.bTrail=false;return true;}
 if(bGoal&&FVector2D::Distance(Me,Target)<=StopM){WantPace=0;B.bTrail=false;return true;} // (there: it stands)
 const bool bStraight=bGoal?B.bGoalLine:B.bLine;
 // (Freeform: a way is looked for only while the brain heads for the player and moves; fleeing, circling, standing: its own heading)
 const double PlayerFace=FMath::Atan2(Player.Y-Me.Y,Player.X-Me.X);
 const bool bOwn=bFree&&(I.Pace<=0||FMath::Cos(I.Heading-PlayerFace)<.5);
 if(bOwn||(!bGoal&&B.Brain.State==S47AlienAI::EState::Lurk)||(bStraight&&B.ForceTrail<=0))
 {
  // nothing between: as the brain wants (its weave, its flank, its cover), or straight at its goal; the step slides along a wall
  B.bTrail=false;
  if(bGoal){Head=FMath::Atan2(Target.Y-Me.Y,Target.X-Me.X);WantPace=FMath::Max(I.Pace,.7);}
  return true;
 }
 // a way: a new one when there is none, when where it leads has moved, or now and then (one looked for a frame, for all of them)
 const bool bNeed=B.bTrail?(B.TrailAt>=B.Trail.Num()||FVector2D::Distance(Target,B.TrailTo)>FMath::Max(1.,B.TrailLen*.15)||B.TrailAge>6.):(!B.bNoPath||B.TrailAge>1.);
 if(bNeed&&Pathing->Budget>0)
 {
  --Pathing->Budget;++Pathing->Searches;
  const bool bFound=G.Path(Me,Target,B.Trail,Avoid)&&B.Trail.Num()>0;
  B.bTrail=bFound;B.bNoPath=!bFound;B.TrailAt=0;B.TrailTo=Target;B.TrailAge=0;
  B.TrailLen=bFound?S47AlienPath::Length(B.Trail,0,Me):0.;
  if(!bFound)
  {
   ++Pathing->NoWay;
   if(++B.NoWays==1||S47AlienPath::DebugOn())UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien path: no way over the grid for a %s from %s (%.1f %.1f) to %s (%.1f %.1f); as before for now"),
    S47DevWavesLocal::KindName(B.Kind),G.Where(Me),Me.X,Me.Y,G.Where(Target),Target.X,Target.Y);
  }
 }
 if(!B.bTrail)
 {
  if(B.bNoPath)return false;
  // (its turn to look for a way has not come this frame: on towards it, the step kept out of the walls)
  Head=FMath::Atan2(Target.Y-Me.Y,Target.X-Me.X);WantPace=bFree?I.Pace:FMath::Max(I.Pace,.75);
  return true;
 }
 // along it: on to the next point when this one is reached, or when a straight walk to the next has room (a corner is cut round)
 int32 Looks=0;
 while(B.TrailAt<B.Trail.Num()-1&&(FVector2D::Distance(Me,B.Trail[B.TrailAt])<.3||(Looks++<2&&G.Line(Me,B.Trail[B.TrailAt+1],Avoid))))++B.TrailAt;
 const FVector2D To=B.Trail[B.TrailAt]-Me;
 if(B.TrailAt==B.Trail.Num()-1&&To.Size()<.15){B.bTrail=false;return true;} // (at its end: as the brain wants; a new way next step if still not there)
 Head=FMath::Atan2(To.Y,To.X);
 WantPace=bFree?I.Pace:FMath::Max(I.Pace,.75);
 return true;
}

// Its step: Moved along Head, and off the others that stand too near; never into a wall. What it went along its heading.
double FS47DevWaves::PathMove(FS47DevWaveBody& B,double Head,double Moved,double Dt)
{
 using namespace S47DevWaves;
 const S47AlienPath::FGrid& G=*Pathing->Grid;
 const FVector2D Me(B.At.X,B.At.Z);
 FVector2D Push=FVector2D::ZeroVector;
 for(const TSharedPtr<FS47DevWaveBody>& O:Bodies)
  if(!bWatching&&O.Get()!=&B&&O->bOut&&O->Fall<0&&O->Arrive<=0)Push+=S47AlienPath::Push(Me,RadiusOf(B.Kind),FVector2D(O->At.X,O->At.Z),RadiusOf(O->Kind),B.Brain.Serial);
 const FVector2D Now=G.Slide(Me,Me+FVector2D(FMath::Cos(Head),FMath::Sin(Head))*Moved+Push.GetClampedToMaxSize(1.)*(1.2*Dt));
 B.At.X=Now.X;B.At.Z=Now.Y;
 return FMath::Min(Moved,FVector2D::Distance(Me,Now));
}

// Held to the last: out where it stands (the player does not see it) and in again at a way in, as any of them comes (its light
// first, never near, in view or indoors). Its health and its place in the wave are kept.
bool FS47DevWaves::Relocate(FS47DevWaveBody& B)
{
 using namespace S47DevWaves;
 FVector At=FVector::ZeroVector;
 S47AlienAI::FSpawnSpot Spot;
 if(!PickSpot(0,false,At,Spot))return false;
 const AS47Walker* W=Shooter.Get();
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: a %s held at %.1f %.1f, out of sight: taken out, in again at %.1f %.1f (%.0f m off)"),S47DevWavesLocal::KindName(B.Kind),B.At.X,B.At.Z,At.X,At.Z,Spot.Dist);
 const int32 Events=B.Held.Events,Respawns=B.Respawns+1;
 // PATH-TEST2-20261125: and whether it has already been counted as there (-S47InvasionPathTest): PathReset cleared it, so a body
 // that arrived, was held at the goal among the others and was put in again was counted a second time ("13 of 12 arrived")
 const bool bTest=B.bTestGoal,bTestDone=B.bTestDone;const FVector2D TestGoal=B.TestGoal;const double TestT=B.TestT;
 B.At=At;
 if(W)B.Yaw=FMath::Atan2(W->Pos.Z-At.Z,W->Pos.X-At.X);
 B.PathReset();
 S47AlienPath::Free(B.Held,FVector2D(At.X,At.Z));
 B.Held.Events=Events;B.Respawns=Respawns;B.bTestGoal=bTest;B.bTestDone=bTestDone;B.TestGoal=TestGoal;B.TestT=TestT;
 B.Stuck=S47AlienAI::FStuck();B.Stuck.Mark=FVector2D(At.X,At.Z);B.SideLeft=0;B.Blocked=0;B.Speed=0;
 B.Arrive=S47DevWavesLocal::ArriveSeconds;
 B.Motion.Reset();
 if(UBoxComponent* Root=B.Body.RootComp.Get())Root->SetVisibility(false,true);
 if(UNiagaraComponent* A=B.Aura.Get())A->Deactivate();
 if(UPointLightComponent* L=B.AuraLight.Get())L->SetIntensity(0.f);
 if(Fx)
 {
  const double Tall=HeightOf(B.Kind);
  const bool bCalm=M->Flow&&M->Flow->bCalmFlash;
  if(FS47DevWaveSprite* S=Fx->Spark(false,S47Three::ToUE(B.At+FVector(0,Tall*.5,0)),FVector::ZeroVector,FLinearColor(.45f,.8f,1.f),40.,Tall*130.,S47DevWavesLocal::ArriveSeconds+.25,bCalm?.5:1.3))S->Pow=.6;
 }
 return true;
}

// The grid of the place (FS47AlienPathWorld: one for every figure, read a slice a frame), asked for each frame a figure is out; the
// log and the lines of s47.invasion.PathDebug; the developer's run.
void FS47DevWaves::StepPathing(double Dt)
{
 using namespace S47DevWaves;
 AS47Walker* W=Shooter.Get();
 if(!Pathing)Pathing=MakeShared<FS47InvasionPathing>();
 FS47InvasionPathing& P=*Pathing;
 P.Budget=1; // (one way looked for a frame, for all of them: a search is a millisecond or a few)
 P.Grid=nullptr;
 if(!(Running()||bWatching)||!W||!M||!M->Web||!M->Web->IsLoaded())return;
 // INVASION: s47.invasion.Pathing (read even at 0, for the audit's lines and a switch thrown mid-round); Freeform's watchers and
 // night-5 encounters: s47.alien.SharedPathing
 if(!Running()&&!S47AlienPath::SharedOn())return;
 P.Grid=FS47AlienPathWorld::Use(M);
 if(!P.Grid)return;
 // s47.invasion.PathDebug: each one's state every 2 s, its way drawn
 if(S47AlienPath::DebugOn())
 {
  P.LogWait-=Dt;
  const bool bSay=P.LogWait<=0;
  if(bSay)P.LogWait=2.;
  const FVector2D Player(W->Pos.X,W->Pos.Z);
  for(const TSharedPtr<FS47DevWaveBody>& Bp:Bodies)
  {
   const FS47DevWaveBody& B=*Bp;
   if(!B.bOut||B.Fall>=0||B.Arrive>0)continue;
   const FVector2D Me(B.At.X,B.At.Z);
   FVector2D Target=Player;
   const bool bGen=!B.bTestGoal&&Extras&&Extras->Goal(B.Brain.Serial,Target);
   if(B.bTestGoal)Target=B.TestGoal;
   if(bSay)UE_LOG(LogS47DevWaves,Display,TEXT("S47: inv ai: %d %s, %s (%.1f %.1f), target %s in %s (%.1f m), path %.1f m (%d of %d points), stuck %.1f s, replans %d, held %d, put in again %d, %s"),
    B.Brain.Serial,S47DevWavesLocal::KindName(B.Kind),P.Grid->Where(Me),Me.X,Me.Y,B.bTestGoal?TEXT("test goal"):bGen?TEXT("generator"):TEXT("player"),P.Grid->Where(Target),FVector2D::Distance(Me,Target),
    B.bTrail?S47AlienPath::Length(B.Trail,B.TrailAt,Me):FVector2D::Distance(Me,Target),B.bTrail?B.TrailAt:0,B.bTrail?B.Trail.Num():0,B.Held.Still,B.Held.Replans,B.Held.Events,B.Respawns,
    !B.bPathing?(P.Grid->In(Me)?TEXT("as before (no way)"):TEXT("as before (outside the grid)")):B.BackLeft>0?TEXT("backs off"):B.bQueued?TEXT("waits its turn"):B.bTrail?TEXT("on its way"):TEXT("straight (the brain's)"));
#if ENABLE_DRAW_DEBUG
   if(UWorld* World=M->Web->GetWorld();World&&B.bTrail)
   {
    FVector From=B.At+FVector(0,.2,0);
    for(int32 K=B.TrailAt;K<B.Trail.Num();++K)
    {
     const FVector To(B.Trail[K].X,B.At.Y+.2,B.Trail[K].Y);
     DrawDebugLine(World,S47Three::ToUE(From),S47Three::ToUE(To),B.Held.Replans>0?FColor(255,90,60):FColor(60,255,220),false,0.f,0,3.f);
     From=To;
    }
   }
#endif
  }
 }
 StepPathTest(Dt);
}

// D209-TESTFIX, how to run it (no -S47DevWaves=auto needed: the flag starts INVASION at SARO by itself, StepAuto, and with it the
// bot is held anyway; wave 1's Fight begins after the 7 s banner and no wave body comes, so the Fight lasts):
//   Signal47 -game -UserDir=/tmp/s47-pathtest -S47Freeform -S47Relaunched -S47InvasionPathTest -unattended -windowed -ResX=1600 -ResY=900 -log
// (optional -S47InvasionPathTestN=2 -S47InvasionPathTestSeconds=120). It waits for StepPathing's grid (FS47AlienPathWorld::Use;
// "S47: alien path: grid of saro ready ..."), then "S47: inv path test: <n> sent ... to the control room" for each of the four rooms,
// and ends with "S47: inv path test PASS|FAIL: ..." and quits (exit 0/1); about 6-7 minutes at most. Before D209 the grid of SARO
// never got cells (the far rooms of SARO's walk, the motel and the antenna aprons, made its bounds too big), so this never began.
// -S47InvasionPathTest: once the grid is read, one body (-S47InvasionPathTestN=<n>: n) is put out at each way in and sent to the
// control room, then the photo lab, the east wing and the garage; how many arrive within 90 s (-S47InvasionPathTestSeconds=<s>) and
// how many were held is said for each, then PASS or FAIL, and the run ends. The wave's own do not come, and nobody is hurt.
void FS47DevWaves::StepPathTest(double Dt)
{
 using namespace S47DevWaves;
 if(!S47AlienPath::TestFlag()||!Pathing||Pathing->bTestDone||!Pathing->Grid||Round.Phase!=EPhase::Fight)return;
 FS47InvasionPathing& P=*Pathing;
 AS47Walker* W=Shooter.Get();
 UWorld* World=M->Web->GetWorld();
 if(!W||!World)return;
 static const TCHAR* const Goals[]={TEXT("control room"),TEXT("photo lab"),TEXT("wing lab"),TEXT("garage")};
 const auto Finish=[&P](bool bGood,const FString& Result)
 {
  P.bTestDone=true;
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: inv path test %s: %s"),bGood?TEXT("PASS"):TEXT("FAIL"),*Result);
  FPlatformMisc::RequestExitWithStatus(false,bGood?0:1);
 };
 if(P.TestStage==0)
 {
  // a goal begins: where in the room a body may stand, and one from every way in
  if(P.TestGoal==0)
  {
   FParse::Value(FCommandLine::Get(),TEXT("S47InvasionPathTestN="),P.TestPerWay);
   FParse::Value(FCommandLine::Get(),TEXT("S47InvasionPathTestSeconds="),P.TestLimit);
   P.TestPerWay=FMath::Clamp(P.TestPerWay,1,4);
   if(FS47AlienPathWorld::Ways().Num()==0){Finish(false,TEXT("no way in round the grid"));return;}
  }
  if(P.TestGoal>=int32(UE_ARRAY_COUNT(Goals)))
  {
   // ALIEN-PATH-20261124: and the Roswell bodies' own planner (FS47RoswellWorld::Path, each leg proved by their physical test) from
   // every way in within its 35 m to every room: how many routes it finds with the shared way offered first, and without
   int32 Asked=0,WithShared=0,Without=0;
   // STALL-ROUTES-20261125: the ends were put at the shooter's floor height and kept only when a floor was within 0.3 m of it
   // (Floor), so ways in out on SARO's sloping yard were mostly not asked; now the ground there is asked too (FloorOrGround), the
   // ends that are left out are counted by why, and each route asked says how it ended (bounded: at most 16 lines)
   int32 NoFloor=0,NotStandable=0,Lines=0,StandLines=0;
   TMap<FString,int32> Ends,StandWhy;
   if(IConsoleVariable* Shared=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.alien.SharedPathing")))
   {
    const int32 Was=Shared->GetInt();
    FS47RoswellWorld Roswell;Roswell.Init(M);
    const S47AlienPath::FInput& In0=P.Grid->Input();
    for(const S47AlienPath::FBoxId& R:In0.Rooms)
    {
     FVector2D To2;
     if(!P.Grid->Nearest(R.Box.GetCenter(),4.,To2))continue;
     for(const FVector2D& Way:FS47AlienPathWorld::Ways())
     {
      if(FVector2D::Distance(Way,To2)>34.)continue;
      FVector From(Way.X,W->FloorY,Way.Y),To(To2.X,W->FloorY,To2.Y);
      const TOptional<double> Fy=Roswell.FloorOrGround(From),Ty=Roswell.FloorOrGround(To);
      if(!Fy.IsSet()||!Ty.IsSet()){++NoFloor;continue;}
      From.Y=Fy.GetValue();To.Y=Ty.GetValue();
      if(!Roswell.IsStandable(From)||!Roswell.IsStandable(To))
      {
       ++NotStandable;
       // ROSWELL-HITS2-20261125: why, for each end (counted by reason; the first few with where and, for a capsule, what it met)
       for(int32 E=0;E<2;++E)
       {
        const FVector& End=E==0?From:To;
        const TCHAR* Why=Roswell.StandWhy(End);
        if(!Why)continue;
        ++StandWhy.FindOrAdd(FString::Printf(TEXT("%s: %s"),E==0?TEXT("the way in"):TEXT("the room's end"),Why));
        if(StandLines++<12)UE_LOG(LogS47DevWaves,Display,TEXT("S47: inv path test: Roswell end not standable: %s at %.2f %.2f (floor %.2f) for the %s: %s%s"),
         E==0?TEXT("the way in"):TEXT("the room's end"),End.X,End.Z,End.Y,*R.Id,Why,
         FCString::Strcmp(Why,TEXT("something solid in the body's capsule"))==0?*(TEXT(" (")+Roswell.StandHit()+TEXT(")")):TEXT(""));
       }
       continue;
      }
      ++Asked;
      Shared->Set(1,ECVF_SetByCode);
      const bool bWith=Roswell.Path(From,To).Num()>0;WithShared+=bWith;
      // (PATH-TEST2-20261125: and how the shared way itself fared: offered or not, where a leg was refused, its queries)
      const FString WithHow=FString::Printf(TEXT("%s/%s, %d queries; the shared way: %s"),Roswell.LastPathMethod(),Roswell.LastPathOutcome(),Roswell.LastPathQueries(),*Roswell.LastPathShared());
      ++Ends.FindOrAdd(FString(TEXT("shared offered: "))+Roswell.LastPathOutcome());
      Shared->Set(0,ECVF_SetByCode);
      const bool bOld=Roswell.Path(From,To).Num()>0;Without+=bOld;
      ++Ends.FindOrAdd(FString(TEXT("old planner: "))+Roswell.LastPathOutcome());
      if(Lines++<16)UE_LOG(LogS47DevWaves,Display,TEXT("S47: inv path test: Roswell route from the way in at %.1f %.1f (floor %.2f) to the %s (%.1f %.1f, floor %.2f), %.1f m apart: shared offered %s (%s); old planner %s (%s/%s, %d queries)"),
       From.X,From.Z,From.Y,*R.Id,To.X,To.Z,To.Y,FVector2D::Distance(Way,To2),bWith?TEXT("found"):TEXT("none"),*WithHow,bOld?TEXT("found"):TEXT("none"),
       Roswell.LastPathMethod(),Roswell.LastPathOutcome(),Roswell.LastPathQueries());
     }
    }
    Shared->Set(Was,ECVF_SetByCode);
   }
   FString EndsSaid;
   for(const TPair<FString,int32>& E:Ends)EndsSaid+=FString::Printf(TEXT("%s%s %d"),EndsSaid.IsEmpty()?TEXT(""):TEXT("; "),*E.Key,E.Value);
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: inv path test: Roswell bodies' routes (their own physical test on every leg): %d asked, %d found with the shared way offered, %d by their old planner alone; ends left out: %d with no floor, %d where a Roswell body may not stand; how they ended: %s"),
    Asked,WithShared,Without,NoFloor,NotStandable,EndsSaid.IsEmpty()?TEXT("-"):*EndsSaid);
   // ROSWELL-HITS2-20261125: why the ends were not standable, a line a reason
   for(const TPair<FString,int32>& E:StandWhy)UE_LOG(LogS47DevWaves,Display,TEXT("S47: inv path test: Roswell ends not standable: %s %d"),*E.Key,E.Value);
   // PATH-TEST2-20261125: and, where any Roswell route was asked, at least one found with the shared way offered (0 of 9 passed before)
   Finish(P.TestSentAll>0&&P.TestArrivedAll==P.TestSentAll&&WithShared>=Without&&(Asked==0||WithShared>0||!S47AlienPath::TestRoswellStrict()),FString::Printf(TEXT("%d of %d arrived (every kind: small, pale, tall, crab, Nordic, cosmic), held %d times in all, %d ways looked for (%d found none); Roswell routes %d with the shared way, %d without, of %d; audit %s; s47.invasion.Pathing %d"),
    P.TestArrivedAll,P.TestSentAll,P.TestHeldAll,P.Searches,P.NoWay,WithShared,Without,Asked,FS47AlienPathWorld::AuditOk()?TEXT("ok"):TEXT("found something (see the audit's lines)"),int32(S47AlienPath::On())));
   return;
  }
  const S47AlienPath::FInput& In=P.Grid->Input();
  const S47AlienPath::FBoxId* Room=In.Rooms.FindByPredicate([&](const S47AlienPath::FBoxId& R){return R.Id==Goals[P.TestGoal];});
  FVector2D GoalAt=FVector2D::ZeroVector;
  if(!Room||!P.Grid->Nearest(Room->Box.GetCenter(),4.,GoalAt))
  {
   UE_LOG(LogS47DevWaves,Warning,TEXT("S47: inv path test: %s: no such room in this arena's grid, or nowhere to stand in it; skipped"),Goals[P.TestGoal]);
   ++P.TestGoal;
   return;
  }
  P.TestSent=P.TestArrived=0;P.TestT=0;P.TestSlowest=0;
  for(int32 Wi=0;Wi<FS47AlienPathWorld::Ways().Num();++Wi)for(int32 N=0;N<P.TestPerWay;++N)
  {
   FVector At(FS47AlienPathWorld::Ways()[Wi].X,W->FloorY,FS47AlienPathWorld::Ways()[Wi].Y);
   FCollisionQueryParams Under(SCENE_QUERY_STAT(S47DevWavesPathTestGround),true,W);
   FHitResult Ground;
   if(World->LineTraceSingleByChannel(Ground,S47Three::ToUE(At.X,W->FloorY+10.,At.Z),S47Three::ToUE(At.X,W->FloorY-10.,At.Z),ECC_Visibility,Under))At.Y=S47Three::ToThree(Ground.ImpactPoint).Y;
   LastBody=nullptr;
   if(!Spawn(EKind((Wi+N)%int32(EKind::Num)),0,&At)||!LastBody)continue;
   LastBody->bTestGoal=true;LastBody->TestGoal=GoalAt;LastBody->Arrive=0.05;
   ++P.TestSent;
  }
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: inv path test: %d sent from %d ways in to the %s (%.1f %.1f)"),P.TestSent,FS47AlienPathWorld::Ways().Num(),Goals[P.TestGoal],GoalAt.X,GoalAt.Y);
  P.TestStage=1;
  return;
 }
 // under way: who is there
 P.TestT+=Dt;
 int32 Left=0;
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)
 {
  if(!B->bOut||!B->bTestGoal||B->bTestDone)continue;
  B->TestT+=Dt;
  if(FVector2D::Distance(FVector2D(B->At.X,B->At.Z),B->TestGoal)<1.2){B->bTestDone=true;++P.TestArrived;P.TestSlowest=FMath::Max(P.TestSlowest,B->TestT);}
  else ++Left;
 }
 if(Left>0&&P.TestT<P.TestLimit)return;
 int32 HeldTimes=0,Again=0,NoWays=0;FString Lost;
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)
 {
  if(!B->bOut||!B->bTestGoal)continue;
  HeldTimes+=B->Held.Events;Again+=B->Respawns;NoWays+=B->NoWays;
  if(!B->bTestDone)Lost+=FString::Printf(TEXT(" %s at %.1f %.1f in %s (%s);"),S47DevWavesLocal::KindName(B->Kind),B->At.X,B->At.Z,P.Grid->Where(FVector2D(B->At.X,B->At.Z)),B->bPathing?TEXT("on the grid"):TEXT("as before"));
  PutAway(*B);
 }
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: inv path test: %s: %d of %d arrived in %.0f s (the slowest %.1f s), held %d times, put in again %d, no way %d%s%s"),Goals[P.TestGoal],P.TestArrived,P.TestSent,P.TestT,P.TestSlowest,HeldTimes,Again,NoWays,
  Lost.IsEmpty()?TEXT(""):TEXT("; not there:"),*Lost);
 P.TestSentAll+=P.TestSent;P.TestArrivedAll+=P.TestArrived;P.TestHeldAll+=HeldTimes;
 ++P.TestGoal;P.TestStage=0;
}

// ---------- INVASION-PAD-20261124, INVASION-TOAST-20261124 ----------

bool FS47DevWaves::TakesKey(const US47Main* InM,FName Action,const FKey& Key)
{
 if(!On(InM))return false;
 // the field camera and the walkie have no place in INVASION (the camera's key is the flash there: FS47InvasionExtras::StepFlash)
 if(Action==TEXT("camera")||Action==TEXT("shutter")||Action==TEXT("walkie")||Action==TEXT("radio")||Action==TEXT("channel"))return true;
 // the pad's D-pad left and right change the gun, its LB is the flash
 if((Action==TEXT("map")||Action==TEXT("describe"))&&(Key==EKeys::Gamepad_DPad_Left||Key==EKeys::Gamepad_DPad_Right))return true;
 return Action==TEXT("notebook")&&Key==EKeys::Gamepad_LeftShoulder;
}

bool FS47DevWaves::GunLampDark() const{const FS47InvasionSneakRun* R=Extras?Extras->SneakRun():nullptr;return R&&R->LampDark();} // INV-SNEAK-20261202

namespace S47DevWavesLocal { int32& Speaking(){static int32 N=0;return N;} }
FS47DevWaves::FSpeaks::FSpeaks(){++S47DevWavesLocal::Speaking();}
FS47DevWaves::FSpeaks::~FSpeaks(){--S47DevWavesLocal::Speaking();}
bool FS47DevWaves::HoldsToast(const US47Main* InM)
{
 // (a menu over it speaks for itself: its lines are let through)
 return On(InM)&&S47DevWavesLocal::Speaking()<=0&&!InM->bPausedByMenu&&!InM->ModalOpen();
}

// ---------- the gun ----------

void FS47DevWaves::BuildGun()
{
 using namespace S47DevWavesLocal;
 DropGun();
 AS47Walker* W=Shooter.Get();
 AS47Web* Web=M?M->Web.Get():nullptr;
 if(!W||!Web||!W->GetRootComponent()||!Web->GetRootComponent())return;
 Fx=MakeShared<FS47DevWaveFx>();
 FS47DevWaveFx& F=*Fx;
 F.M=M;F.Walker=W;F.Web=Web;
 F.Cam=W->FindComponentByClass<UCameraComponent>();
 const auto Asset=[](const TCHAR* Name){return LoadObject<UStaticMesh>(nullptr,*(FString(AssetRoot)+Name+TEXT(".")+Name));};
 UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 UStaticMesh* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
 UMaterialInterface* Lit=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
 UMaterialInterface* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow"));
 UMaterialInterface* Soft=LoadObject<UMaterialInterface>(nullptr,*(FString(AssetRoot)+TEXT("Materials/M_DevWaves_Soft.M_DevWaves_Soft")));
 UMaterialInterface* MarkBase=LoadObject<UMaterialInterface>(nullptr,*(FString(AssetRoot)+TEXT("Materials/M_DevWaves_Decal.M_DevWaves_Decal")));
 UStaticMesh* GunMesh=Asset(TEXT("SM_DevWaves_Carbine"));
 UStaticMesh* MagMesh=Asset(TEXT("SM_DevWaves_Mag"));
 UStaticMesh* BoltMesh=Asset(TEXT("SM_DevWaves_Bolt"));
 UStaticMesh* ChargeMesh=Asset(TEXT("SM_DevWaves_Charge"));
 UStaticMesh* CasingMesh=Asset(TEXT("SM_DevWaves_Casing"));
 UStaticMesh* CrateMesh=Asset(TEXT("SM_DevWaves_Crate"));
 F.CubeMesh=Cube;F.CasingMesh=CasingMesh;F.MagMesh=MagMesh;F.LitMat=Lit;F.MarkMat=MarkBase;
 F.bModel=GunMesh&&MagMesh&&BoltMesh&&ChargeMesh;
 // The view itself (the walker's camera): the gun hangs under it and turns with the look, the kick and the shake.
 USceneComponent* Eye=F.Cam.IsValid()?static_cast<USceneComponent*>(F.Cam.Get()):W->GetRootComponent();
 USceneComponent* Holder=NewObject<USceneComponent>(W);
 Holder->SetupAttachment(Eye);Holder->SetMobility(EComponentMobility::Movable);Holder->RegisterComponent();
 F.Holder=Holder;F.Parts.Add(Holder);
 // The gun is drawn with its own field of view (the engine's first-person primitives), so it keeps its shape whatever the view does.
 F.bFpFov=F.Cam.IsValid()&&!FParse::Param(FCommandLine::Get(),TEXT("S47DevWavesNoFp"));
 if(F.bFpFov){F.Cam->SetEnableFirstPersonFieldOfView(true);F.Cam->SetFirstPersonFieldOfView(74.f);}
 const bool bFp=F.bFpFov;
 const auto Part=[&F,W,Holder,bFp](UStaticMesh* Mesh,const FVector& AtCm,const FVector& SizeM)
 {
  UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(W);
  C->SetupAttachment(Holder);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);
  C->bVisibleInReflectionCaptures=false;C->bVisibleInRealTimeSkyCaptures=false;C->bAffectDistanceFieldLighting=false;
  C->SetLightingChannels(true,true,false); // (the second channel: the small light that falls on the gun alone)
  if(bFp)C->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
  C->SetRelativeLocation(AtCm);C->SetRelativeScale3D(SizeM);
  C->RegisterComponent();
  F.Parts.Add(C);
  return C;
 };
 if(F.bModel)
 {
  F.CarbineParts.Add(Part(GunMesh,FVector::ZeroVector,FVector::OneVector));
  F.MagComp=Part(MagMesh,FVector::ZeroVector,FVector::OneVector);
  F.BoltComp=Part(BoltMesh,FVector::ZeroVector,FVector::OneVector);
  F.ChargeComp=Part(ChargeMesh,FVector::ZeroVector,FVector::OneVector);
  F.CarbineParts.Add(F.MagComp);F.CarbineParts.Add(F.BoltComp);F.CarbineParts.Add(F.ChargeComp);
 }
 else if(Cube)
 {
  // No model in this build: boxes stand in (a box is one metre: the scale is the size in metres).
  const auto Tint=[Lit,W](const FLinearColor& Shade,float Rough)
  {
   UMaterialInstanceDynamic* Mat=Lit?UMaterialInstanceDynamic::Create(Lit,W):nullptr;
   if(Mat){Mat->SetVectorParameterValue(TEXT("Color"),Shade);Mat->SetScalarParameterValue(TEXT("Roughness"),Rough);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);}
   return Mat;
  };
  UMaterialInstanceDynamic* Steel=Tint(FLinearColor(.035f,.038f,.045f),.42f);
  UMaterialInstanceDynamic* Grip=Tint(FLinearColor(.07f,.045f,.03f),.8f);
  const auto Box=[&Part,&F,Cube](const FVector& AtCm,const FVector& SizeM,UMaterialInstanceDynamic* Mat){UStaticMeshComponent* C=Part(Cube,AtCm,SizeM);if(Mat)C->SetMaterial(0,Mat);F.CarbineParts.Add(C);return C;};
  Box(FVector(7,0,-5),FVector(.30,.05,.085),Steel);
  Box(FVector(42,0,-5.5),FVector(.48,.024,.024),Steel);
  Box(FVector(-3,0,-13),FVector(.045,.04,.12),Grip);
  F.MagComp=Box(FVector(12,0,-15),FVector(.035,.03,.13),Steel);
  Box(FVector(-19,0,-7),FVector(.22,.035,.06),Grip);
 }
 // INVASION-20261116: Tom's shotguns, each whole gun's mesh when this build has it (/Game/FPSShotguns_VOL3, never in Git; made in
 // UE 5.0: they may want a resave in the editor). Laid along the gun's +X by their own bounds: the long side forward (its +Y or
 // +X end the muzzle; -S47ShotgunFlip turns them about if the muzzle comes out at the stock), the top just under the sight line,
 // the stock's end at the cheek, about 0.9 m long unless the mesh already is a real size.
 for(int32 I=0;I<S47DevWaves::NumWeapons;++I)F.Muzzles[I]=MuzzleAt;
 for(int32 I=1;I<S47DevWaves::NumWeapons;++I)
 {
  const TCHAR* Path=S47DevWaves::Weapon(I).Mesh;
  UStaticMesh* Mesh=Path?LoadObject<UStaticMesh>(nullptr,Path,nullptr,LOAD_NoWarn|LOAD_Quiet):nullptr;
  if(!Mesh){UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: %s: no %s in this build, the carbine's body stands in"),S47DevWaves::Weapon(I).Label,Path?Path:TEXT("mesh"));continue;}
  const S47DevWavesLocal::FGrip& G=S47DevWavesLocal::Grips[I];
  const FBox Bx=Mesh->GetBoundingBox();
  const FVector Sz=Bx.GetSize();
  double Yaw=Sz.Y>Sz.X?-90.:0.;
  if(FParse::Param(FCommandLine::Get(),TEXT("S47ShotgunFlip")))Yaw+=180.;
  const FRotator R=FRotator(0,Yaw,0)+G.Rot;
  FBox Tb(ForceInit);
  for(int32 C=0;C<8;++C)Tb+=R.RotateVector(FVector(C&1?Bx.Max.X:Bx.Min.X,C&2?Bx.Max.Y:Bx.Min.Y,C&4?Bx.Max.Z:Bx.Min.Z));
  const double Len=FMath::Max(1.,double(Tb.GetSize().X));
  const double Scale=(Len>45.&&Len<150.?1.:92./Len)*G.Scale;
  const FVector At=FVector(-26.-Tb.Min.X*Scale,-(Tb.Min.Y+Tb.Max.Y)*.5*Scale,-2.5-Tb.Max.Z*Scale)+G.At;
  UStaticMeshComponent* C=Part(Mesh,At,FVector(Scale));
  C->SetRelativeRotation(R);
  C->SetVisibility(false);
  F.GunComp[I]=C;
  F.Muzzles[I]=FVector(At.X+Tb.Max.X*Scale,0.,-2.5-.22*Tb.GetSize().Z*Scale);
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: %s from %s, %.0f cm long as made, scale %.2f, turned %.0f"),S47DevWaves::Weapon(I).Label,Path,Len,Scale,Yaw);
 }
 // A steady lamp under the barrel, so that what comes can be seen at night. Steady: it never flashes.
 {
  USpotLightComponent* L=NewObject<USpotLightComponent>(W);
  L->SetupAttachment(Holder);L->SetMobility(EComponentMobility::Movable);
  L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(480.f);
  L->SetLightColor(S47Three::Hex(0xffe6c0));
  L->SetAttenuationRadius(48.f*100.f);L->SetOuterConeAngle(22.f);L->SetInnerConeAngle(9.f);
  L->SetCastShadows(true);
  L->SetRelativeLocation(LampAt+FVector(3,0,0));
  L->RegisterComponent();
  F.Lamp=L;F.Parts.Add(L);
 }
 // The muzzle's light: local (5 m), on for a twentieth of a second, never more than three a second, never with Calm flashes.
 {
  UPointLightComponent* L=NewObject<UPointLightComponent>(W);
  L->SetupAttachment(Holder);L->SetMobility(EComponentMobility::Movable);
  L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(46.f);
  L->SetLightColor(S47Three::Hex(0xffc070));
  L->SetAttenuationRadius(500.f);L->SetCastShadows(false);
  L->SetRelativeLocation(MuzzleAt+FVector(14,0,0));
  L->SetVisibility(false);
  L->RegisterComponent();
  F.MuzzleLight=L;F.Parts.Add(L);
 }
 // A small steady light on the gun alone (its own lighting channel), so its shape reads in the dark as it would in the hand.
 {
  UPointLightComponent* L=NewObject<UPointLightComponent>(W);
  L->SetupAttachment(Holder);L->SetMobility(EComponentMobility::Movable);
  L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(3.5f);
  L->SetSourceRadius(14.f);
  L->SetLightColor(S47Three::Hex(0xc8d8ff));
  L->SetAttenuationRadius(160.f);L->SetCastShadows(false);
  L->SetLightingChannels(false,true,false);
  L->SetRelativeLocation(FVector(18,-34,26));
  L->RegisterComponent();
  F.FillLight=L;F.Parts.Add(L);
 }
 USceneComponent* WorldRoot=Web->GetRootComponent();
 const auto Loose=[&F,Web,WorldRoot](UStaticMesh* Mesh)
 {
  UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(Web);
  C->SetupAttachment(WorldRoot);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);
  C->SetCastShadow(false);C->bAffectDistanceFieldLighting=false;C->bVisibleInReflectionCaptures=false;C->bVisibleInRealTimeSkyCaptures=false;
  C->SetVisibility(false);
  C->RegisterComponent();
  F.Parts.Add(C);
  return C;
 };
 // The soft sprites: glows (added light: flash, tracer, sparks, the aliens' light) and puffs (smoke, dust, the dark burst).
 if(Plane)for(int32 Pass=0;Pass<2;++Pass)
 {
  UMaterialInterface* Base=Pass==0?Glow:Soft;
  if(!Base)continue;
  TArray<FS47DevWaveSprite>& Pool=Pass==0?F.Glows:F.Softs;
  for(int32 I=0;I<(Pass==0?72:28);++I)
  {
   FS47DevWaveSprite S;
   UStaticMeshComponent* C=Loose(Plane);
   UMaterialInstanceDynamic* Mi=UMaterialInstanceDynamic::Create(Base,Web);
   Mi->SetScalarParameterValue(TEXT("Brightness"),0.f);
   C->SetMaterial(0,Mi);
   C->SetTranslucentSortPriority(Pass==0?3:2);
   S.Comp=C;S.Mid=Mi;
   Pool.Add(S);
  }
 }
 // The small things that fall: casings and chips.
 if(Cube)for(int32 I=0;I<44;++I)
 {
  FS47DevWaveBit B;
  UStaticMeshComponent* C=Loose(Cube);
  UMaterialInstanceDynamic* Mi=Lit?UMaterialInstanceDynamic::Create(Lit,Web):nullptr;
  if(Mi){Mi->SetScalarParameterValue(TEXT("Roughness"),.85f);Mi->SetScalarParameterValue(TEXT("NativeLighting"),1);}
  B.Comp=C;B.Mid=Mi;
  F.Bits.Add(B);
 }
 // The marks the rounds leave.
 if(MarkBase)for(int32 I=0;I<16;++I)
 {
  FS47DevWaveMark K;
  UDecalComponent* D=NewObject<UDecalComponent>(Web);
  D->SetupAttachment(WorldRoot);D->SetMobility(EComponentMobility::Movable);
  UMaterialInstanceDynamic* Mi=UMaterialInstanceDynamic::Create(MarkBase,Web);
  D->SetDecalMaterial(Mi);
  D->DecalSize=FVector(6.,8.,8.);
  D->SetVisibility(false);
  D->RegisterComponent();
  F.Parts.Add(D);
  K.Comp=D;K.Mid=Mi;
  F.Marks.Add(K);
 }
 // The supply crate and the steady lamp over it.
 if(CrateMesh||Cube)
 {
  UStaticMeshComponent* C=Loose(CrateMesh?CrateMesh:Cube);
  if(!CrateMesh)C->SetWorldScale3D(FVector(.5,.34,.3));
  C->SetCastShadow(true);
  F.CrateComp=C;
  USpotLightComponent* L=NewObject<USpotLightComponent>(Web);
  L->SetupAttachment(WorldRoot);L->SetMobility(EComponentMobility::Movable);
  L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(900.f);
  L->SetLightColor(S47Three::Hex(0x9cffb4));
  L->SetAttenuationRadius(900.f);L->SetOuterConeAngle(34.f);L->SetInnerConeAngle(16.f);
  L->SetCastShadows(false);
  L->SetVisibility(false);
  L->RegisterComponent();
  F.CrateLamp=L;F.Parts.Add(L);
 }
 // What the view does with the kick (and the sights' closer view): a layer on the walker's own, over whatever layer was there.
 F.PrevLayer=W->ViewLayer;F.PrevLayerOwner=W->ViewLayerOwner;W->ViewLayerOwner=&F;
 F.PrevMoveScale=W->MoveScale;
 {
  const TWeakPtr<FS47DevWaveFx> Weak=Fx;
  W->ViewLayer=[Weak](double LayerDt,double& LayerYaw,double& LayerPitch,float& LayerFov)
  {
   const TSharedPtr<FS47DevWaveFx> P=Weak.Pin();
   if(!P)return false;
   const double Yaw0=LayerYaw,Pitch0=LayerPitch;
   const float Fov0=LayerFov;
   if(P->PrevLayer&&!P->PrevLayer(LayerDt,LayerYaw,LayerPitch,LayerFov)){LayerYaw=Yaw0;LayerPitch=Pitch0;LayerFov=Fov0;}
   LayerPitch+=FMath::DegreesToRadians(P->Climb+P->ViewPitch.X);
   LayerYaw+=FMath::DegreesToRadians(P->ClimbYaw+P->ViewYaw.X);
   LayerFov*=P->FovK;
   return true;
  };
 }
 F.LoadSounds();
 // -S47DevWaves=auto: the bot, and where its pictures go
 if(AutoFlag())
 {
  F.bBot=true;
  const TCHAR* Cmd=FCommandLine::Get();
  FParse::Value(Cmd,TEXT("S47DevWavesShots="),F.ShotsDir);
  FParse::Value(Cmd,TEXT("S47DevWavesVideo="),F.VideoDir);
  FParse::Value(Cmd,TEXT("S47DevWavesTag="),F.Tag);
  FParse::Value(Cmd,TEXT("S47DevWavesVideoFrom="),F.VideoFrom);
  FParse::Value(Cmd,TEXT("S47DevWavesVideoLen="),F.VideoLen);
  if(!F.VideoDir.IsEmpty())F.ShotsDir.Reset();
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: a bot at the trigger (pictures: %s, video: %s)"),F.ShotsDir.IsEmpty()?TEXT("none"):*F.ShotsDir,F.VideoDir.IsEmpty()?TEXT("none"):*F.VideoDir);
 }
}

void FS47DevWaves::DropGun()
{
 if(!Fx)return;
 FS47DevWaveFx& F=*Fx;
 if(AS47Walker* W=F.Walker.Get())
 {
  W->ViewLayer=F.PrevLayer;W->ViewLayerOwner=F.PrevLayerOwner;
  W->MoveScale=F.PrevMoveScale;
  if(F.bBot){W->TestMove.Reset();W->bTestRun=false;}
 }
 if(F.bBot&&M)M->ZoomK=0;
 if(UCameraComponent* C=F.Cam.Get())
 {
  if(F.bFpFov)C->SetEnableFirstPersonFieldOfView(false);
  if(F.bSatSet){C->PostProcessSettings.bOverride_ColorSaturation=false;C->PostProcessSettings.ColorSaturation=FVector4(1,1,1,1);}
 }
 // (the children first: the holder is the first one in)
 for(int32 I=F.Parts.Num()-1;I>=0;--I)if(USceneComponent* C=F.Parts[I].Get())C->DestroyComponent();
 F.DropSounds();
 Fx.Reset();
}

// Where the gun is in the hand this frame: the hip, the sights, the run, the reload, and over them the kick, the sway, the walk,
// the breath, the landing, and a wall too near.
void FS47DevWaves::PoseGun(double Dt)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 if(!Fx)return;
 FS47DevWaveFx& F=*Fx;
 AS47Walker* W=Shooter.Get();
 USceneComponent* Holder=F.Holder.Get();
 if(!W||!Holder)return;
 const bool bDead=Round.Phase==EPhase::Dead;
 const double Tick=FMath::Max(Dt,1e-4);
 if(S47InvasionSneak::On())if(USpotLightComponent* L=F.Lamp.Get())if(L->IsVisible()==GunLampDark())L->SetVisibility(!GunLampDark()); // (s47.inv.Sneak 0: not touched at all) // INV-SNEAK-20261202: the light key puts it out
 // ---- how the player moves and looks ----
 const FVector PosNow=S47Three::ToUE(W->Pos.X,W->FloorY,W->Pos.Z);
 if(!F.bPrevValid){F.PrevPos=PosNow;F.PrevYaw=W->Yaw;F.PrevPitch=W->Pitch;F.bPrevValid=true;}
 const FVector Went=PosNow-F.PrevPos;
 F.PrevPos=PosNow;
 double SpeedM=FVector2D(Went.X,Went.Y).Size()/100./Tick;
 if(SpeedM>12.)SpeedM=0; // (put somewhere else, not walked there)
 else F.PlayerVel=FVector(Went.X,Went.Y,0)/Tick;
 const double YawRate=FMath::Clamp(FMath::UnwindRadians(W->Yaw-F.PrevYaw)/Tick,-8.,8.),PitchRate=FMath::Clamp((W->Pitch-F.PrevPitch)/Tick,-8.,8.);
 F.PrevYaw=W->Yaw;F.PrevPitch=W->Pitch;
 F.MoveK+=(FMath::Clamp(SpeedM/1.9,0.,1.7)-F.MoveK)*FMath::Min(1.,Dt*9.);
 const bool bAir=W->InAir();
 const bool bWantsGun=F.bTrigger||Gun.Reload>0||(M&&M->ZoomK>.05);
 F.SprintK+=((SpeedM>2.45&&!bAir&&!bWantsGun&&!bDead?1.:0.)-F.SprintK)*FMath::Min(1.,Dt*(bWantsGun?16.:7.));
 const double ReloadF=Gun.ReloadFrac();
 F.ReloadK+=((Gun.Reload>0?FMath::Min(1.,FMath::Min(ReloadF/.1,(1.-ReloadF)/.07)):0.)-F.ReloadK)*FMath::Min(1.,Dt*16.);
 const double Zoom=M?M->ZoomK:0.;
 const double AdsWas=F.AdsK;
 F.AdsK=FMath::Clamp(Zoom*(1.-F.ReloadK)*(1.-F.SprintK)*(bDead?0.:1.),0.,1.);
 if(AdsWas<.25&&F.AdsK>=.25)F.Snd(TEXT("ads_in"),FS47Sound{.Gain=.35f,.Rate=float(Rnd(.95,1.08))});
 // ---- the view: the sights bring it closer (over the game's own closer look, which RMB holds), the gun keeps its own ----
 F.FovK=float(FMath::Lerp(1.,.7,F.AdsK)/FMath::Max(.2,1.-.55*Zoom));
 if(UCameraComponent* C=F.Cam.Get())
 {
  if(F.bFpFov)
  {
   const float Fp=float(FMath::Lerp(74.,48.,F.AdsK));
   C->SetFirstPersonFieldOfView(Fp);
   F.FpK=FMath::Tan(FMath::DegreesToRadians(double(C->FieldOfView)*.5))/FMath::Tan(FMath::DegreesToRadians(double(Fp)*.5));
  }
  // low health: the colour goes out of the world
  const double Low=HudText?double(HudText->LowK):0.;
  if(Low>.01||F.bSatSet)
  {
   const double Sat=1.-.6*Low;
   C->PostProcessSettings.bOverride_ColorSaturation=Low>.01;
   C->PostProcessSettings.ColorSaturation=FVector4(Sat,Sat,Sat,1.);
   F.bSatSet=Low>.01;
  }
 }
 W->MoveScale=F.PrevMoveScale*FMath::Lerp(1.,.55,F.AdsK);
 // ---- the springs ----
 F.KickBack.Step(Dt,13.,.62);F.KickPitch.Step(Dt,11.,.5);F.KickRoll.Step(Dt,9.,.5);F.KickSide.Step(Dt,10.,.6);
 F.ViewPitch.Step(Dt,7.,.65);F.ViewYaw.Step(Dt,7.,.65);F.Land.Step(Dt,5.5,.5);
 // the climb comes back down once the fire stops
 if(Age-LastShot>.12)
 {
  const double Back=FMath::Min(1.,Dt*7.);
  F.Climb-=F.Climb*Back;F.ClimbYaw-=F.ClimbYaw*Back;
 }
 // the gun follows the look a little late
 const double SwayS=FMath::Lerp(1.,.3,F.AdsK);
 F.SwayYaw+=(FMath::Clamp(YawRate*1.7,-5.,5.)*SwayS-F.SwayYaw)*FMath::Min(1.,Dt*10.);
 F.SwayPitch+=(FMath::Clamp(-PitchRate*1.5,-4.,4.)*SwayS-F.SwayPitch)*FMath::Min(1.,Dt*10.);
 F.SwayRoll+=(FMath::Clamp(-YawRate*1.3,-5.,5.)*SwayS-F.SwayRoll)*FMath::Min(1.,Dt*8.);
 if(F.bPrevAir&&!bAir)F.Land.Kick(-1.,5.5);
 else if(!F.bPrevAir&&bAir)F.Land.Kick(.35,5.5);
 F.bPrevAir=bAir;
 // the walk and the breath
 F.BobPhase+=SpeedM*Dt*7.2;
 const double BobS=F.MoveK*FMath::Lerp(1.,.12,F.AdsK)*(W->bHeadMotion?1.:.4)*(bAir?0.:1.);
 const double BobY=FMath::Sin(F.BobPhase*.5)*.5*BobS,BobZ=(.2-FMath::Abs(FMath::Sin(F.BobPhase*.5))*.42)*BobS,BobRoll=FMath::Sin(F.BobPhase*.5)*.9*BobS;
 const double BreathS=FMath::Lerp(1.,.4,F.AdsK);
 const double BrY=FMath::Sin(Age*1.07)*.07*BreathS,BrZ=FMath::Sin(Age*.83+1.)*.1*BreathS,BrPitch=FMath::Sin(Age*.9+.4)*.2*BreathS;
 // a wall too near: the gun comes back and up instead of going into it
 {
  double Want=0;
  if(UWorld* World=W->GetWorld())
  {
   FCollisionQueryParams Reach(SCENE_QUERY_STAT(S47DevWavesReach),true,W);
   FHitResult Hit;
   const FVector From=W->EyeUE();
   if(World->LineTraceSingleByChannel(Hit,From,From+W->ForwardUE()*96.,ECC_Visibility,Reach))Want=FMath::Clamp(96.-double(Hit.Distance),0.,44.);
  }
  F.Retract+=(Want-F.Retract)*FMath::Min(1.,Dt*12.);
 }
 F.DeadK+=((bDead?1.:0.)-F.DeadK)*FMath::Min(1.,Dt*5.);
 // ---- the poses, blended ----
 const double AdsE=F.AdsK*F.AdsK*(3.-2.*F.AdsK),RunE=F.SprintK*F.SprintK*(3.-2.*F.SprintK),RelE=F.ReloadK*F.ReloadK*(3.-2.*F.ReloadK);
 FVector Loc=FMath::Lerp(FVector(22.,9.4,-10.3),FVector(15.5,0.,0.),AdsE);
 FRotator Rot=FMath::Lerp(FRotator(1.2,-1.6,-3.),FRotator::ZeroRotator,AdsE);
 Loc=FMath::Lerp(Loc,FVector(15.,8.,-15.5),RunE);
 Rot=FMath::Lerp(Rot,FRotator(22.,-38.,-12.),RunE);
 Loc+=FVector(-2.,-2.6,-3.4)*RelE;
 Rot+=FRotator(11.,-6.,22.)*RelE;
 Loc+=FVector(-F.KickBack.X-F.Retract*.8,F.KickSide.X+F.SwayYaw*.12+BobY+BrY,F.SwayPitch*.1+BobZ+BrZ+F.Land.X*2.8-F.Retract*.1-26.*F.DeadK);
 Rot+=FRotator(F.KickPitch.X+F.SwayPitch+BrPitch+F.Land.X*3.5+F.Retract*.55-38.*F.DeadK,F.SwayYaw,F.KickRoll.X+F.SwayRoll+BobRoll+25.*F.DeadK);
 Holder->SetRelativeLocationAndRotation(Loc,Rot);
 // ---- the parts that move: the bolt and its handle with every round, held back on the empty magazine ----
 F.ShotPulse=FMath::Max(0.,F.ShotPulse-Dt/.06);
 double BoltWant=0;
 if(Gun.Reload>0)BoltWant=ReloadF>=BeatAt(EBeat::BoltHome)?0.:ReloadF>=BeatAt(EBeat::BoltBack)?1.:F.bLockedBack?1.:0.;
 else if(Gun.Mag<=0){BoltWant=1;F.bLockedBack=true;}
 else
 {
  F.bLockedBack=false;
  BoltWant=F.ShotPulse>.6?(1.-F.ShotPulse)/.4:F.ShotPulse/.6;
 }
 F.BoltPos=Gun.Reload<=0&&Gun.Mag>0?BoltWant:FMath::FInterpConstantTo(F.BoltPos,BoltWant,Dt,BoltWant<F.BoltPos?1./.03:1./.07);
 if(UStaticMeshComponent* C=F.BoltComp.Get())C->SetRelativeLocation(FVector(-6.4*F.BoltPos,0,0));
 if(UStaticMeshComponent* C=F.ChargeComp.Get())C->SetRelativeLocation(FVector(-6.4*F.BoltPos,0,0));
 // the magazine: out and away, a new one up and home
 if(UStaticMeshComponent* MagC=F.MagComp.Get();MagC&&F.bModel)
 {
  const FVector Axis=FVector(.17,0,-1).GetSafeNormal();
  double Slide=0,Tip=0;
  bool bShown=Held==0; // (the carbine's magazine: hidden while a shotgun is in the hand)
  if(Gun.Reload>0&&bShown)
  {
   const double Out0=BeatAt(EBeat::MagOut),In1=BeatAt(EBeat::MagIn);
   if(ReloadF>=Out0&&ReloadF<Out0+.08){const double T=(ReloadF-Out0)/.08;Slide=17.*T*T;Tip=8.*T;}
   else if(ReloadF>=Out0+.08&&ReloadF<In1-.2)bShown=false;
   else if(ReloadF>=In1-.2&&ReloadF<In1){const double T=(ReloadF-(In1-.2))/.2,E=1.-FMath::Square(1.-T);Slide=21.*(1.-E);Tip=7.*(1.-E);}
  }
  const FRotator TipRot(Tip,0,0);
  MagC->SetRelativeLocationAndRotation(MagPivot+TipRot.RotateVector(-MagPivot)+Axis*Slide,TipRot);
  if(MagC->IsVisible()!=bShown)MagC->SetVisibility(bShown);
 }
 // the lights: the muzzle's goes out after its moment; the fill only as far as the night needs it
 F.MuzzleLeft-=Dt;
 if(UPointLightComponent* L=F.MuzzleLight.Get())if(F.MuzzleLeft<=0&&L->IsVisible())L->SetVisibility(false);
 {
  const double Hour=M&&M->Freeform?FMath::Fmod(M->Freeform->Clock(),86400.)/3600.:0.;
  F.DayK=FMath::Clamp(FMath::Min((Hour-5.5)/1.5,(19.5-Hour)/1.5),0.,1.);
  if(UPointLightComponent* L=F.FillLight.Get())L->SetIntensity(float(FMath::Lerp(3.5,.6,F.DayK)*FMath::Lerp(1.,.35,F.AdsK))); // (down the sights the eye looks along the gun's top: less, or it glares)
 }
}

void FS47DevWaves::Reload()
{
 if(!Gun.StartReload())return;
 LastBeat=0;
 if(Fx)
 {
  Fx->bMagGone=false;
  Fx->KickPitch.Kick(-.8,11.);
 }
}

// The reload in its beats: each has its sound and its small jolt in the hand. (The magazine let go slides out of view; one that
// falls and lies on the ground wants a mesh with its own middle.)
void FS47DevWaves::StepReload(double Dt)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 const bool bWas=Gun.Reload>0;
 const bool bFull=Gun.Step(Dt);
 if(!Fx)return;
 FS47DevWaveFx& F=*Fx;
 if(Gun.ShellS>0)
 {
  // a shotgun: each shell thumbed in (the magazine's seating sound, lower), and the pump worked when it was loaded from empty
  for(int32 I=0;I<Gun.Loaded;++I){F.Snd(TEXT("mag_in"),FS47Sound{.Gain=.6f,.Rate=float(Rnd(.8,.86))},TEXT("switch"));F.KickPitch.Kick(.6,11.);F.KickRoll.Kick(.5,9.);}
  if(Gun.bRacked)
  {
   F.Snd(TEXT("bolt_pull"),FS47Sound{.Gain=.7f,.Rate=.8f},TEXT("rack_switch"));
   F.Snd(TEXT("bolt_release"),FS47Sound{.Gain=.75f,.Rate=.78f,.When=float(Gun.Gap*.5)},TEXT("metalTap"));
   F.KickBack.Kick(1.6,13.);
  }
  LastBeat=bFull?-1:0;
  return;
 }
 if(bWas&&!bFull)
 {
  const double Frac=Gun.ReloadFrac();
  const int32 Beat=int32(BeatOf(Frac));
  if(Beat!=LastBeat)
  {
   LastBeat=Beat;
   switch(EBeat(Beat))
   {
   case EBeat::MagOut:F.Snd(TEXT("mag_out"),FS47Sound{.Gain=.75f,.Rate=float(Rnd(.96,1.04))},TEXT("rack_switch"));F.KickRoll.Kick(1.2,9.);break;
   // (the bought take seats the magazine a quarter of a second in: it starts that much before the beat would)
   case EBeat::MagIn:F.Snd(TEXT("mag_in"),FS47Sound{.Gain=.8f,.Rate=float(Rnd(.96,1.04))},TEXT("switch"));F.KickPitch.Kick(1.3,11.);F.KickBack.Kick(-.7,13.);break;
   case EBeat::BoltBack:F.Snd(TEXT("bolt_pull"),FS47Sound{.Gain=.75f,.Rate=float(Rnd(.96,1.04))},TEXT("rack_switch"));F.KickBack.Kick(.9,13.);break;
   case EBeat::BoltHome:F.Snd(TEXT("bolt_release"),FS47Sound{.Gain=.85f,.Rate=float(Rnd(.96,1.04))},TEXT("metalTap"));F.KickBack.Kick(-1.1,13.);F.KickPitch.Kick(.7,11.);break;
   default:break;
   }
  }
 }
 if(bFull)LastBeat=-1;
}

// What a round does to the world where it lands: dust off the ground, sparks off metal, chips off the wall; a mark that fades.
void FS47DevWaves::Strike(const FHitResult& Wall,const FVector& DirUE)
{
 using namespace S47DevWavesLocal;
 if(!Fx||!M)return;
 FS47DevWaveFx& F=*Fx;
 const bool bCalm=M->Flow&&M->Flow->bCalmFlash;
 const FVector At=Wall.ImpactPoint,N=Wall.ImpactNormal.GetSafeNormal();
 const FVector Out=(DirUE-2.*FVector::DotProduct(DirUE,N)*N).GetSafeNormal();
 const ESurf Surf=SurfOf(Wall);
 const FVector AtM=S47Three::ToThree(At);
 // what the sprites show by day and by night: unlit puffs would glow in the dark, so the night dims them
 const float Lit=float(FMath::Lerp(.035,.5,F.DayK));
 const double GroundCm=Shooter.IsValid()?Shooter->FloorY*100.:At.Z;
 UStaticMesh* Cube=F.CubeMesh.Get();
 if(Surf==ESurf::Metal)
 {
  F.Snd(TEXT("impact_metal"),FS47Sound{.Gain=.6f,.Rate=float(Rnd(.9,1.12)),.At=AtM},TEXT("metalTap"));
  if(FS47DevWaveSprite* S=F.Spark(false,At+N*2.,FVector::ZeroVector,FLinearColor(1.f,.8f,.5f),16.,5.,.06,bCalm?1.:4.))S->Pow=.5;
  for(int32 I=0;I<8;++I)
   if(FS47DevWaveSprite* S=F.Spark(false,At+N*1.5,(Out*Rnd(.3,1.)+N*Rnd(.2,.8)+FMath::VRand()*.55).GetSafeNormal()*Rnd(220.,620.),FLinearColor(1.f,.72f,.3f),1.2,.6,Rnd(.2,.42),bCalm?1.2:4.5))
   {S->bAlong=true;S->bVel=true;S->Len0=9.;S->Len1=3.;S->Gravity=700.;S->Drag=1.2;S->Pow=.7;}
  F.Mark(At,N,5.,FLinearColor(.02f,.02f,.022f),.8,7.);
 }
 else if(Surf==ESurf::Stone)
 {
  F.Snd(TEXT("impact_concrete"),FS47Sound{.Gain=.6f,.Rate=float(Rnd(.9,1.12)),.At=AtM},TEXT("thudSoft"));
  for(int32 I=0;I<3;++I)
   if(FS47DevWaveSprite* S=F.Spark(true,At+N*3.,(N*Rnd(40.,120.)+FMath::VRand()*40.),FLinearColor(.5f,.49f,.46f),Rnd(8.,14.),Rnd(38.,60.),Rnd(.45,.75),Lit,.34)){S->Drag=3.;S->Pow=1.3;}
  for(int32 I=0;I<2;++I)
   if(FS47DevWaveSprite* S=F.Spark(false,At+N*1.5,(Out+FMath::VRand()*.7).GetSafeNormal()*Rnd(200.,420.),FLinearColor(1.f,.75f,.4f),1.,.5,Rnd(.12,.25),bCalm?.8:2.5))
   {S->bAlong=true;S->bVel=true;S->Len0=6.;S->Len1=2.;S->Gravity=700.;S->Pow=.7;}
  if(Cube)
  {
   const FLinearColor Grey(.33f,.32f,.3f);
   for(int32 I=0;I<5;++I)F.Throw(Cube,At+N*2.,(N*Rnd(.5,1.2)+FMath::VRand()*.6)*Rnd(120.,300.),FVector(Rnd(.008,.022),Rnd(.008,.02),Rnd(.004,.012)),Rnd(1.2,2.2),GroundCm+.4,&Grey);
  }
  F.Mark(At,N,7.5,FLinearColor(.035f,.034f,.032f),.85,8.);
 }
 else
 {
  F.Snd(TEXT("impact_dirt"),FS47Sound{.Gain=.6f,.Rate=float(Rnd(.9,1.12)),.At=AtM},TEXT("thudSoft"));
  for(int32 I=0;I<4;++I)
   if(FS47DevWaveSprite* S=F.Spark(true,At+N*4.,(N*Rnd(70.,190.)+FMath::VRand()*45.),FLinearColor(.46f,.38f,.28f),Rnd(10.,16.),Rnd(55.,90.),Rnd(.6,1.),Lit,.36)){S->Drag=2.6;S->Pow=1.3;S->Gravity=-12.;}
  if(Cube)
  {
   const FLinearColor Clod(.2f,.15f,.1f);
   for(int32 I=0;I<4;++I)F.Throw(Cube,At+N*2.,(N*Rnd(.8,1.6)+FMath::VRand()*.5)*Rnd(140.,320.),FVector(Rnd(.008,.02),Rnd(.008,.02),Rnd(.006,.014)),Rnd(1.,1.8),GroundCm+.4,&Clod);
  }
  F.Mark(At,N,9.,FLinearColor(.03f,.024f,.018f),.7,8.);
 }
 if(F.Snapped.Contains(TEXT("muzzle")))F.Snap(TEXT("impact"),Age);
}

// A shot: somewhere inside the spread round the view's line, to the nearest alien on it unless something of the world stands
// before it; and everything a shot does to the hand, the eye and the ear.
void FS47DevWaves::Fire(bool bPulled)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 AS47Walker* W=Shooter.Get();
 UWorld* World=M&&M->Web?M->Web->GetWorld():nullptr;
 if(!W||!World||!Fx)return;
 FS47DevWaveFx& F=*Fx;
 if(F.SprintK>.4)return; // the gun is still coming up from the run
 const FWeapon& Wp=Weapon(Held);
 // a pump or a break-open gun fires once a pull; the carbine and the drums as long as it is held
 if(!bPulled&&Wp.Gap>=.5)return;
 if(!Gun.Fire())
 {
  // Empty: the trigger clicks, and the magazine is changed.
  if(bPulled&&Gun.Mag<=0&&Gun.Reload<=0)
  {
   F.Snd(TEXT("dry_click"),FS47Sound{.Gain=.8f},TEXT("click"));
   Reload();
  }
  return;
 }
 ++ShotSerial;
 const bool bShotgun=Wp.Pellets>1;
 const bool bCalm=M->Flow&&M->Flow->bCalmFlash;
 const bool bFast=Age-LastShot<.2;
 const double Ads=F.AdsK,K=Wp.Kick;
 const FVector Fwd=W->ForwardUE();
 FVector Right=FVector::RightVector,Up=FVector::UpVector;
 if(const UCameraComponent* C=F.Cam.Get()){Right=C->GetRightVector();Up=C->GetUpVector();}
 const double Deg=Spread.Deg(Ads,F.MoveK)*(W->bCrouch?.8:1.);
 // ---- the hand and the eye (each gun its own kick) ----
 F.KickBack.Kick(FMath::Lerp(3.1,1.2,Ads)*K,13.);
 F.KickPitch.Kick(FMath::Lerp(2.3,.5,Ads)*K,11.);
 F.KickRoll.Kick((Rnd()-.5)*FMath::Lerp(3.,.8,Ads)*K,9.);
 F.KickSide.Kick((Rnd()-.5)*FMath::Lerp(.7,.15,Ads)*K,10.);
 F.ViewPitch.Kick(FMath::Lerp(.5,.34,Ads)*K,7.);
 F.ViewYaw.Kick((Rnd()-.42)*FMath::Lerp(.5,.3,Ads)*K,7.);
 F.Climb=FMath::Min(5.5*FMath::Max(1.,K*.7),F.Climb+FMath::Lerp(.24,.15,Ads)*K*(bShotgun?2.2:1.));
 F.ClimbYaw=FMath::Clamp(F.ClimbYaw+(Rnd()-.44)*FMath::Lerp(.2,.12,Ads)*K,-2.2,2.2);
 F.ShotPulse=1;
 Spread.Shot(Ads);
 if(W->bHeadMotion)W->Shake=FMath::Max(W->Shake,FMath::Lerp(.2,.13,Ads)*(bShotgun?1.8:1.));
 LastShot=Age;
 // ---- the ear: the crack, the body, the action, and the tail the place gives it (the open yard, or the walls); a shotgun lower and heavier ----
 const float Low=bShotgun?.78f:1.f,Loud=bShotgun?1.25f:1.f;
 F.Snd(TEXT("shot_transient"),FS47Sound{.Gain=.45f*Loud,.Rate=float(Rnd(.97,1.03))*Low},TEXT("metalTap"));
 F.Snd(TEXT("shot_body"),FS47Sound{.Gain=.66f*Loud,.Rate=float(Rnd(.96,1.04))*Low},TEXT("thudSoft"));
 F.Snd(TEXT("shot_mech"),FS47Sound{.Gain=.3f,.Rate=float(Rnd(.97,1.03))*Low});
 if(Stage)S47InvasionChip::Layer(M->Audio.Get(),TEXT("shot"),.22f*Loud); // INVASION-CHIP-20261126: the 8-bit shot on the carbine's own
 if(bShotgun&&Wp.Gap>=.5) // the pump worked: back and home, the carbine's own bolt sounds lower
 {
  F.Snd(TEXT("bolt_pull"),FS47Sound{.Gain=.6f,.Rate=.8f,.When=float(Wp.Gap*.35)},TEXT("rack_switch"));
  F.Snd(TEXT("bolt_release"),FS47Sound{.Gain=.65f,.Rate=.78f,.When=float(Wp.Gap*.62)},TEXT("metalTap"));
  F.KickBack.Kick(1.4,13.);
 }
 {
  const float TailK=bFast?.38f:1.f;
  F.Snd(TEXT("shot_tail_yard"),FS47Sound{.Gain=float(.5*(1.-.75*F.Enclosed))*TailK*Loud*F.TailGain(TEXT("shot_tail_yard")),.Rate=Low});
  if(F.Enclosed>.12)F.Snd(TEXT("shot_tail_walls"),FS47Sound{.Gain=float(.55*F.Enclosed)*TailK*Loud*F.TailGain(TEXT("shot_tail_walls")),.Rate=Low});
  TailOwed=bFast?Age:-1.; // (a burst's last round gets its whole tail once the fire stops: StepSound)
 }
 // ---- the muzzle: a small bright star and a wisp of smoke; its light on the world only as often as the flash limit lets it ----
 const FVector MuzzleUE=F.GunPoint(F.MuzzleCm);
 const double Big=(F.bFpFov?F.FpK:1.)*(bShotgun?1.6:1.);
 const double FlashLife=FMath::Max(.045,1.7*FApp::GetDeltaTime());
 bool bLit=false;
 if(FlashMay(Age,LastFlash,bCalm))if(UPointLightComponent* L=F.MuzzleLight.Get())
 {
  LastFlash=Age;F.MuzzleLeft=FMath::Max(.05,1.7*FApp::GetDeltaTime());
  L->SetVisibility(true);
  bLit=true;
 }
 {
  const float Hot=bCalm?.6f:Ads>.5?2.1f:2.9f;
  const FLinearColor Flame(1.f,.74f,.4f);
  if(FS47DevWaveSprite* S=F.Spark(false,MuzzleUE+Fwd*4.,FVector::ZeroVector,Flame,8.*Big,4.5*Big,FlashLife,Hot))S->Pow=.6;
  if(FS47DevWaveSprite* S=F.Spark(false,MuzzleUE+Fwd*8.*Big,FVector::ZeroVector,FLinearColor(1.f,.6f,.25f),3.4*Big,2.2*Big,FlashLife,Hot))
  {S->bAlong=true;S->Axis=Fwd;S->Len0=16.*Big;S->Len1=9.*Big;S->Pow=.6;}
  const double Spin=Rnd()*UE_DOUBLE_PI;
  for(int32 I=0;I<(bShotgun?5:3);++I)
  {
   const double A=Spin+I*(2.*UE_DOUBLE_PI/(bShotgun?5.:3.))+Rnd(-.3,.3);
   const FVector Ray=(Right*FMath::Cos(A)+Up*FMath::Sin(A)+Fwd*.35).GetSafeNormal();
   if(FS47DevWaveSprite* S=F.Spark(false,MuzzleUE+Ray*3.6*Big,FVector::ZeroVector,Flame,2.3*Big,1.4*Big,FlashLife,Hot*.8f))
   {S->bAlong=true;S->Axis=Ray;S->Len0=Rnd(7.5,11.5)*Big;S->Len1=4.5*Big;S->Pow=.6;}
  }
  const float Lit=float(FMath::Lerp(.04,.45,F.DayK));
  for(int32 I=0;I<(bShotgun?3:1);++I)
   if(FS47DevWaveSprite* S=F.Spark(true,MuzzleUE+Fwd*8.,Fwd*Rnd(50.,90.)+Up*Rnd(25.,45.)+Right*Rnd(-14.,14.)+F.PlayerVel*.5,FLinearColor(.62f,.6f,.58f),7.*Big,Rnd(30.,44.)*(bShotgun?1.5:1.),Rnd(.5,.8),Lit,.2)){S->Drag=2.2;S->Pow=1.4;}
 }
 // ---- the rounds: one for the carbine, a spread of shot for a shotgun (each pellet its own line, its own hit) ----
 int32 Kills=0;
 for(int32 P=0;P<FMath::Max(1,Wp.Pellets);++P)
 {
  const double ConeDeg=bShotgun?Wp.Spread+Deg*.5:Deg;
  const double Cone=FMath::Tan(FMath::DegreesToRadians(ConeDeg))*FMath::Sqrt(Rnd()),Turn=Rnd()*2.*UE_DOUBLE_PI;
  const FVector AimUE=(Fwd+Right*(FMath::Cos(Turn)*Cone)+Up*(FMath::Sin(Turn)*Cone)).GetSafeNormal();
  const bool bTracer=bShotgun?P<3:(ShotSerial%3==1||!bFast);
  Pellet(AimUE,bTracer,!bShotgun||P<4,Kills);
 }
 // the casing (or the shell): out to the right, up and back, ringing where it lands
 if(UStaticMesh* Case=F.CasingMesh.Get())
  if(FS47DevWaveBit* B=F.Throw(Case,F.GunPoint(PortAt),F.PlayerVel+Right*Rnd(150.,230.)+Up*Rnd(110.,180.)-Fwd*Rnd(10.,70.),FVector(bShotgun?1.9:1.15),4.,W->FloorY*100.+.6))
  {
   static const TCHAR* const Tinks[]={TEXT("casing_1"),TEXT("casing_2"),TEXT("casing_3")};
   B->Tink=Tinks[ShotSerial%3];B->TinkGain=.3f;B->Bounce=.38;
  }
 if(bLit&&FightAge>2.55&&!F.Snapped.Contains(TEXT("muzzle")))F.Snap(TEXT("muzzle"),Age);
 else if(Ads>.9&&F.Snapped.Contains(TEXT("alienhit")))F.Snap(TEXT("adsfire"),Age);
}

// One round or one pellet: to the nearest figure on its line unless something of the world stands before it.
void FS47DevWaves::Pellet(const FVector& AimUE,bool bTracer,bool bMarks,int32& Kills)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 AS47Walker* W=Shooter.Get();
 UWorld* World=M&&M->Web?M->Web->GetWorld():nullptr;
 if(!W||!World||!Fx)return;
 FS47DevWaveFx& F=*Fx;
 const FWeapon& Wp=Weapon(Held);
 const bool bCalm=M->Flow&&M->Flow->bCalmFlash;
 const FVector EyeUE=W->EyeUE();
 const FVector Eye=S47Three::ToThree(EyeUE);
 const FVector Dir=FVector(AimUE.X,AimUE.Z,AimUE.Y).GetSafeNormal();
 FCollisionQueryParams Line(SCENE_QUERY_STAT(S47DevWavesShot),true,W);
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)for(const auto& Part:B->Body.All)if(const auto* Own=Part.Get())Line.AddIgnoredComponent(Own);
 FHitResult Wall;
 const double Far=Wp.Reach>0?FMath::Min(double(Range),Wp.Reach):double(Range); // (a shotgun's shot is spent within its reach)
 double Reach=Far;
 const bool bWall=World->LineTraceSingleByChannel(Wall,EyeUE,EyeUE+AimUE*(Far*100.),ECC_Visibility,Line);
 if(bWall)Reach=double(Wall.Distance)/100.;
 FS47DevWaveBody* Struck=nullptr;
 double StruckAt=Reach+.3;
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)
 {
  if(!B->bOut||B->Fall>=0||B->Arrive>0)continue;
  const double Along=RayBody(Eye,Dir,B->At,HeightOf(B->Kind),RadiusOf(B->Kind));
  if(Along>=0&&Along<StruckAt){StruckAt=Along;Struck=B.Get();}
 }
 const FVector EndUE=EyeUE+AimUE*((Struck?StruckAt:Reach)*100.);
 // a tracer: a thin bright line that flies, not a light
 if(bTracer)
 {
  const FVector From=F.GunPoint(F.MuzzleCm)+AimUE*140.;
  const double Len=FVector::Dist(From,EndUE);
  if(Len>320.)
  {
   const FVector Along=(EndUE-From)/Len;
   if(FS47DevWaveSprite* S=F.Spark(false,From,Along*17000.,FLinearColor(1.f,.62f,.25f),Wp.Pellets>1?1.8:2.6,Wp.Pellets>1?1.8:2.6,FMath::Min(Len/17000.,.4),bCalm?1.:3.4))
   {S->bAlong=true;S->Axis=Along;S->Len0=S->Len1=FMath::Min(280.,Len*.5);S->Pow=.12;}
  }
 }
 if(!Struck)
 {
  if(bWall&&bMarks)Strike(Wall,AimUE);
  return;
 }
 // ---- a figure struck: no gore: a dark burst and its own cold light, and it gives with the round ----
 const FVector HitM=Eye+Dir*StruckAt,HitUE=S47Three::ToUE(HitM);
 const bool bHead=HeadShot(Struck->Kind,HitM.Y-Struck->At.Y);
 Struck->Hp-=ShotDamage(bHead)*FMath::Max(1,Wp.Damage);
 Struck->bStruckNow=true;
 const float Voice=float(Struck->Kind==EKind::Tall?.72:Struck->Kind==EKind::Small?1.28:Struck->Kind==EKind::Crab?1.1:Struck->Kind==EKind::Cosmic?.6:Struck->Kind==EKind::Nordic?.85:1.)*float(Rnd(.95,1.06));
 if(FS47DevWaveSprite* S=F.Spark(false,HitUE-AimUE*6.,FVector::ZeroVector,FLinearColor(.6f,.92f,1.f),26.,9.,.13,bCalm?.9:2.8))S->Pow=.8;
 if(FS47DevWaveSprite* S=F.Spark(false,HitUE-AimUE*4.,FVector::ZeroVector,FLinearColor(.45f,.8f,1.f),15.,24.,.45,bCalm?.4:1.))S->Pow=1.6;
 if(bMarks)for(int32 I=0;I<2;++I)
  if(FS47DevWaveSprite* S=F.Spark(true,HitUE-AimUE*5.,AimUE*Rnd(40.,110.)+FMath::VRand()*55.,FLinearColor(.012f,.014f,.018f),10.,Rnd(34.,48.),Rnd(.3,.45),.02,.6)){S->Drag=3.;S->Pow=1.2;}
 if(UStaticMesh* Cube=F.CubeMesh.Get();Cube&&bMarks)
 {
  const FLinearColor Dark(.01f,.011f,.014f);
  for(int32 I=0;I<6;++I)F.Throw(Cube,HitUE,(AimUE*.5+FMath::VRand()).GetSafeNormal()*Rnd(120.,300.),FVector(Rnd(.008,.02)),Rnd(.5,.9),W->FloorY*100.+.4,&Dark);
 }
 // (which way the round turned it: struck off its middle, it twists that way)
 const FVector2D Across(-Dir.Z,Dir.X);
 const double Off=FVector2D::DotProduct(FVector2D(HitM.X-Struck->At.X,HitM.Z-Struck->At.Z),Across.GetSafeNormal());
 Struck->Twist.Kick(FMath::Clamp(Off*30.,-12.,12.),4.8);
 if(HudText){HudText->HitK=1;}
 if(Struck->Hp<=0)
 {
  // down: by its own fall clip where its body has one, else the collapse in code (S47AlienAI::CollapseAt); never simply gone
  Struck->Fall=0;Struck->Speed=0;Struck->MoteWait=0;Struck->bFizzed=false;
  Struck->Side=Off>=0?1.:-1.;
  const TSharedPtr<FS47ClipBank>& Bank=Struck->Body.Creature.Clips;
  // PLAY-1126-14 (s47.invasion.Anim2): any skinned figure (not the crab on the pale body) falls by a fall clip its body has (the Pale
  // One's and the Nordic's retargeted from the Tall One's), else it crumples; 0: only the kinds whose profile names the clip, else
  // the collapse in code that tips the whole body over.
  const bool bAnim2=!bWatching&&S47InvasionAnim2::On(); // F1: INVASION's own round only
  const bool bClipKind=S47AlienAI::Profile(Struck->Kind).Death==ES47Clip::Fall||(bAnim2&&Struck->Kind!=EKind::Crab&&Struck->Kind!=EKind::Cosmic);
  Struck->ClipFall=bClipKind&&!Struck->Statue.IsValid()&&Bank&&Bank->Has(ES47Clip::Fall)?Bank->Seconds(ES47Clip::Fall):0.;
  // F7: whether it crumples is settled here, its bones checked now, so that it never changes its way down halfway
  Struck->bCrumple=bAnim2&&Struck->ClipFall<=0&&Struck->Kind!=EKind::Crab&&Struck->Kind!=EKind::Cosmic&&Struck->Kind!=EKind::Small&&!Struck->Statue.IsValid()&&Struck->Body.Creature.CanCrumple();
  Struck->CrumpleBase.Reset();Struck->bCrumpleSettled=false;
  Struck->Brain.State=S47AlienAI::EState::Dead;
  ++Kills;
  const int32 Got=Round.Killed(Struck->Kind,bHead);
  // INVASION-VOICES-20261116: its own death voice when staged (the shooter's own death sound otherwise)
  const FVector Ear(W->Pos.X,W->FloorY+1.6,W->Pos.Z);
  if(!Voices||!Voices->Say(Struck->Kind,S47InvasionVoice::EEvent::Death,Struck->At+FVector(0,HeightOf(Struck->Kind)*.7,0),Ear,Age,int32(GetTypeHash(Struck))))
   F.Snd(TEXT("alien_death"),FS47Sound{.Gain=.7f,.Rate=Voice,.At=Struck->At+FVector(0,HeightOf(Struck->Kind)*.7,0)},TEXT("alienRadio"));
  F.Snd(TEXT("kill_marker"),FS47Sound{.Gain=.5f},TEXT("switch"));
  if(Stage)S47InvasionChip::Layer(M->Audio.Get(),TEXT("explosion"),.42f); // INVASION-CHIP-20261126
  if(W->bHeadMotion&&StruckAt<7.)W->Shake=FMath::Max(W->Shake,.35);
  if(HudText)
  {
   HudText->KillK=1;HudText->bHeadKill=bHead;HudText->GotK=1;
   HudText->Got=FString::Printf(TEXT("+%d  %s%s"),Got,*FString(S47DevWavesLocal::KindName(Struck->Kind)).ToUpper(),bHead?TEXT("  /  HEAD"):TEXT(""));
  }
  F.Snap(TEXT("kill"),Age);
  // (the wave was cleared by this one: the next is announced, and a crate is marked)
  if(Round.Phase==EPhase::Banner)
  {
   SpawnSerial=0;SpawnWait=0;
   // INVASION-CHIP-20261126: the SID jingle instead when the chip dress has it (FS47InvasionChip, with the 8-bit goal)
   if(!Stage||!Stage->ChipClearJingle())F.Snd(TEXT("wave_clear"),FS47Sound{.Gain=.65f,.When=.35f},TEXT("switch"));
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: wave %d cleared, score %d, health %d"),Round.Wave-1,Round.Score,Round.Health);
  }
 }
 else
 {
  // INVASION-VOICES-20261116: the round's own impact, and its voice over it (softer then)
  const bool bSaid=Voices&&Voices->Say(Struck->Kind,S47InvasionVoice::EEvent::Hit,Struck->At+FVector(0,HeightOf(Struck->Kind)*.8,0),FVector(W->Pos.X,W->FloorY+1.6,W->Pos.Z),Age,int32(GetTypeHash(Struck)));
  F.Snd(TEXT("alien_hit"),FS47Sound{.Gain=bSaid?.4f:.6f,.Rate=Voice,.At=HitM},TEXT("thudSoft"));
  F.Snd(TEXT("hit_marker"),FS47Sound{.Gain=.4f});
  Struck->Lean.Kick(Struck->Kind==EKind::Tall?7.:11.,4.2);
  if(Struck->Kind==EKind::Tall)
  {
   if(Struck->StaggerRest<=0)
   {
    // the Tall One reels, for all to see; then it cannot be made to again for a while
    Struck->Stagger=StaggerSeconds;Struck->StaggerRest=StaggerSeconds+StaggerRest;
    Struck->Lean.Kick(24.,4.2);
    F.Snd(TEXT("tall_stagger"),FS47Sound{.Gain=.75f,.At=Struck->At+FVector(0,1.4,0)},TEXT("thudSoft"));
    const float Lit=float(FMath::Lerp(.035,.5,F.DayK));
    for(int32 I=0;I<3;++I)
     if(FS47DevWaveSprite* S=F.Spark(true,S47Three::ToUE(Struck->At+FVector(Rnd(-.3,.3),.1,Rnd(-.3,.3))),FVector(Rnd(-40,40),Rnd(-40,40),Rnd(30,70)),FLinearColor(.46f,.38f,.28f),30.,95.,Rnd(.7,1.),Lit,.3)){S->Drag=2.;S->Pow=1.3;}
   }
  }
  else Struck->Stagger=FMath::Max(Struck->Stagger,.16);
  F.Snap(TEXT("alienhit"),Age);
 }
}

// The gun in the hand: one of the four (the carbine, and the shotguns found this round), its magazine kept while another is held.
void FS47DevWaves::Arm(int32 Index,bool bSay)
{
 using namespace S47DevWaves;
 Index=FMath::Clamp(Index,0,NumWeapons-1);
 if(!bHave[Index])Index=0;
 Guns[Held]=Gun;
 Held=Index;
 Gun=Guns[Index];
 Gun.Reload=0;Gun.Cool=FMath::Max(Gun.Cool,bSay?.35:0.);
 LastBeat=-1;
 if(Fx)
 {
  FS47DevWaveFx& F=*Fx;
  const bool bCarbine=CarbineShown(Index,F.GunComp[Index].IsValid());
  for(const TWeakObjectPtr<UStaticMeshComponent>& C:F.CarbineParts)if(UStaticMeshComponent* P=C.Get())P->SetVisibility(bCarbine);
  for(int32 I=0;I<NumWeapons;++I)if(UStaticMeshComponent* P=F.GunComp[I].Get())P->SetVisibility(I==Index);
  F.MuzzleCm=F.Muzzles[Index];
  if(UPointLightComponent* L=F.MuzzleLight.Get())L->SetRelativeLocation(F.MuzzleCm+FVector(14,0,0));
  if(bSay){F.Snd(TEXT("mag_in"),FS47Sound{.Gain=.6f,.Rate=.9f},TEXT("switch"));F.KickPitch.Kick(-1.6,11.);F.KickRoll.Kick(2.,9.);}
 }
 if(bSay)UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: the %s in hand (%d in it, %d carried)"),Weapon(Index).Label,Gun.Mag,Gun.Reserve);
}

void FS47DevWaves::StepSwitch(const APlayerController* PC)
{
 using namespace S47DevWaves;
 if(!PC)return;
 static const FKey Keys[NumWeapons]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
 int32 Want=-1;
 for(int32 I=0;I<NumWeapons;++I)if(PC->WasInputKeyJustPressed(Keys[I]))Want=I;
 int32 Step=0;
 if(PC->WasInputKeyJustPressed(EKeys::MouseScrollUp)||S47Gamepad::Pressed(EKeys::Gamepad_DPad_Right))Step=1;
 if(PC->WasInputKeyJustPressed(EKeys::MouseScrollDown)||S47Gamepad::Pressed(EKeys::Gamepad_DPad_Left))Step=-1;
 if(Step!=0)for(int32 K=1;K<=NumWeapons;++K){const int32 J=((Held+Step*K)%NumWeapons+NumWeapons)%NumWeapons;if(bHave[J]){Want=J;break;}}
 if(Want>=0&&Want!=Held&&bHave[Want])Arm(Want,true);
}

// ---------- ALIEN-AI-20261116: Freeform's watchers (-S47AlienAI) ----------

void FS47DevWaves::StartWatch()
{
 using namespace S47DevWaves;
 if(Running()||bWatching)return;
 if(!M||M->Mode!=US47Main::EMode::Play||!M->IsFreeform()||!M->Player||!M->Web||!M->Web->IsLoaded()){Say(TEXT("Figure AI watchers: only in a Freeform night in play."),3);return;}
 Shooter=M->Player.Get();
 bWatching=true;
 // AMBIENT2-20261116: INVASION's voices for the watchers too, when they are staged
 if(!Voices){Voices=MakeShared<FS47InvasionVoices>();if(!Voices->Load(M->Audio.Get()))Voices.Reset();}
 FreeVoiceAt=-1e9;
 const bool bA=Spawn(EKind::Tall,26.),bB=Spawn(EKind::Small,20.);
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien AI: watchers out in Freeform (%d of 2), never touching"),int32(bA)+int32(bB));
 Say(TEXT("Figure AI: two watchers out in the dark (they never touch)."),3);
}

void FS47DevWaves::StopWatch()
{
 if(!bWatching)return;
 if(bInPlay){EndInPlay(TEXT("stopped"),false);return;} // ALIEN-INPLAY-20261120: its own end puts them away
 bWatching=false;
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B&&B->bOut&&B->Body.RootComp.IsValid())PutAway(*B);
 if(!Running()&&Voices){Voices->Drop();Voices.Reset();}
 if(!Running())Shooter.Reset();
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien AI: watchers away"));
}

void FS47DevWaves::StepWatch(double Dt)
{
 if(!M||M->Mode!=US47Main::EMode::Play||!M->IsFreeform()||Shooter.Get()!=M->Player.Get()){StopWatch();return;}
 if(M->bPausedByMenu||M->ModalOpen()||Dt<=0)return;
 const double D=FMath::Min(Dt,.1);
 if(bInPlay){StepPlay(D);return;} // ALIEN-INPLAY-20261120: one encounter of a normal night, not F10's watchers that come again
 Age+=D; // (AMBIENT2-20261116: the watchers' voices keep their gaps on this clock)
 int32 Out=0;
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B->bOut){StepBody(*B,D);++Out;}
 // all slipped away: after a while they are out there again (for watching the brain work)
 SpawnWait-=D;
 if(Out==0&&SpawnWait<=0){SpawnWait=20.;Spawn(FMath::RandBool()?S47DevWaves::EKind::Tall:S47DevWaves::EKind::Pale,24.);}
 else if(Out>0)SpawnWait=FMath::Max(SpawnWait,20.);
}

// ---------- ALIEN-INPLAY-20261120: the figures' brain in a normal Freeform night (S47AlienInPlay.h) ----------

bool FS47DevWaves::InPlayOn(const US47Main* InM)
{
 const FS47DevWaves* W=S47DevWavesLocal::PlayLive();
 return InM&&W&&W->M==InM&&W->bInPlay;
}

void FS47DevWaves::InPlayPhotoBodies(const US47Main* InM,TArray<S47AlienInPlay::FPhotoBody>& Out)
{
 const FS47DevWaves* W=S47DevWavesLocal::PlayLive();
 if(!InM||!W||W->M!=InM||!W->bInPlay)return;
 for(const TSharedPtr<FS47DevWaveBody>& B:W->Bodies)
 {
  if(!B||!B->bOut||B->Fall>=0||B->Intent.Shown<.5)continue;
  const UPrimitiveComponent* C=nullptr;
  if(const UPoseableMeshComponent* Skin=B->Body.Creature.Mesh.Get())C=Skin;
  else if(const UStaticMeshComponent* Fig=B->Statue.Get())C=Fig;
  else C=B->Body.Torso.Get();
  if(!C||!C->IsVisible())continue;
  S47AlienInPlay::FPhotoBody P;
  P.Group=S47AlienInPlay::PhotoGroupOf(B->Kind);P.Height=S47DevWaves::HeightOf(B->Kind);P.At=B->At+FVector(0,P.Height*.5,0);P.Comp=C;
  Out.Add(P);
 }
}

bool S47AlienInPlay::Live(const US47Main* M){return FS47DevWaves::InPlayOn(M);}
void S47AlienInPlay::PhotoBodies(const US47Main* M,TArray<FPhotoBody>& Out){FS47DevWaves::InPlayPhotoBodies(M,Out);}

// What else holds the night or the ground (empty: nothing). One at a time: while an encounter of its own is out, the night's
// one-at-a-time question counts it, so that is asked here by its parts.
FString FS47DevWaves::PlayBusy() const
{
 const FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 if(!F)return TEXT("no session");
 if(Running())return TEXT("INVASION");
 if(F->Held())return TEXT("the night is held");
 if(!bInPlay&&M->OneAtATime())return TEXT("something else holds the night");
 if(bInPlay&&F->Director&&F->Director->Busy())return TEXT("the Director's event");
 if((F->Taken&&F->Taken->Busy())||(M->Away&&M->Away->Abduction&&M->Away->Abduction->Busy()))return TEXT("being taken");
 if(F->Attention&&F->Attention->Visiting())return TEXT("a visit at SARO");
 if(F->DoorLoop&&F->DoorLoop->Active())return TEXT("the door loop");
 if(F->FarmSite&&F->FarmSite->VisitWantsGround())return TEXT("a visit is out");
 if(F->IndoorDread&&F->IndoorDread->DoorActive())return TEXT("a door visit");
 if(FS47WeekCase::Holds(M))return TEXT("the week's case");
 // (a script under way holds a start; once out, a line or a sound of the night's own does not send them away)
 if(const FS47ScriptPlayer* P=FS47ScriptPlayer::Of(M);!bInPlay&&P&&P->Running())return TEXT("a script is playing");
 FString Big;
 if(FS47ScriptPlayer::BigEvent(M,Big))return TEXT("a big event: ")+Big;
 if(F->Happenings&&!F->Happenings->Ground().IsEmpty())return TEXT("a happening on the ground: ")+F->Happenings->Ground();
 return FString();
}

S47AlienInPlay::FGate FS47DevWaves::ReadPlayGate() const
{
 using namespace S47AlienInPlay;
 FGate G;
 G.bCvarOn=S47AlienInPlay::On();
 const FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 const AS47Walker* W=M?M->Player.Get():nullptr;
 G.bLive=F&&M->IsFreeform()&&F->Active()&&M->Mode==US47Main::EMode::Play&&W&&W->IsActive()&&M->Web&&M->Web->IsLoaded()&&F->RulesLive()&&!F->InTutorial()
  &&(!S47DevWavesLocal::NobodyPlays()||TestFlag());
 if(!F||!G.bLive)return G;
 G.Night=FS47FreeformSession::NightOf(F->Clock());
 G.HourOfDay=FMath::Fmod(FMath::Max(0.,F->Clock()),86400.)/3600.;
 G.Seed=F->Seed();
 G.WeekDanger=M->Rhythm?M->Rhythm->Data().Week(G.Night).Danger:0.f;
 G.bDriving=M->World&&M->World->bDriving;
 G.bUnderRoof=!G.bDriving&&F->Taken&&F->Taken->Indoors();
 G.bAwayOutdoors=F->AwayOutdoorsNow();
 G.bAtSaro=M->Web->Area()==TEXT("saro");
 G.Attention=F->Attention?F->Attention->Score():0.;
 G.DangerTonight=F->Director?F->Director->DangerTonight():0;
 G.bBigThingToday=F->BigThingToday();
 G.CapNight=PlaySeed==G.Seed?PlayCapNight:0;
 if(F->HasFinding(RecordKey(G.Night,true))||F->HasFinding(RecordKey(G.Night,false)))G.CapNight=G.Night; // (a Continue: tonight's record stands)
 G.bBusy=!PlayBusy().IsEmpty();
 if(M->Rhythm)
 {
  const FS47RhythmNow Now=M->Rhythm->ReadNow();
  G.RestLeft=Now.RestLeft;G.SinceStart=Now.SinceStart;G.StartGap=Now.StartGap;G.bBusy|=!Now.Busy.IsNone();
 }
 G.bForceDraw=TestFlag();
 G.OpenFor=PlayOpenNight==G.Night&&PlaySeed==G.Seed?PlayOpenFor:0.;
 G.bExposed=F->Happenings&&F->Happenings->ExposedNow(); // SCEN-CE5-20261121
 return G;
}

void FS47DevWaves::PostPlaySign(const FVector& At,bool bComing,double Seconds) const
{
 // Through the night's one owner of signs (FS47Omen): the lamp and the walkie, the crickets, the animals, the player's pulse, all at once
 if(!M||!M->Omen)return;
 FS47OmenSource Src;
 Src.Id=TEXT("alienai");Src.At=At;Src.Reach=90;Src.bComing=bComing;
 Src.Severity=PlayOut.Mode==S47AlienInPlay::EMode::Observe?.55:PlayOut.Mode==S47AlienInPlay::EMode::Pair?.9:.8;
 M->Omen->Post(Src,Seconds);
}

void FS47DevWaves::StepPlayGate(double Dt)
{
 using namespace S47AlienInPlay;
 if(bInPlay||bWatching||Running()||!M||!M->Freeform||M->bPausedByMenu||M->ModalOpen()||!FMath::IsFinite(Dt)||Dt<=0)return;
 PlayGateWait-=FMath::Min(Dt,.25);
 if(PlayGateWait>0)return;
 PlayGateWait=GateEvery;
 const FGate G=ReadPlayGate();
 if(!G.bLive)return;
 if(PlaySeed!=G.Seed){PlaySeed=G.Seed;PlayCapNight=0;PlayOpenNight=0;PlayOpenFor=0;}
 if(PlayOpenNight!=G.Night){PlayOpenNight=G.Night;PlayOpenFor=0;}
 const FVerdict V=May(G);
 const FString Verdict=V.Why;
 if(Verdict!=PlayWhy&&G.Night>=FromNight)
  UE_LOG(LogS47DevWaves,Log,TEXT("S47: alien in play: night %d %.2f h, attention %.0f (%s): %s"),G.Night,G.HourOfDay,G.Attention,ModeName(V.Mode),V.bMay?TEXT("comes"):*Verdict);
 PlayWhy=Verdict;
 if(Verdict==TEXT("wait"))PlayOpenFor+=GateEvery;
 if(V.bMay)BeginInPlay(V,G);
}

void FS47DevWaves::BeginInPlay(const S47AlienInPlay::FVerdict& V,const S47AlienInPlay::FGate& G)
{
 using namespace S47AlienInPlay;
 FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 AS47Walker* W=M?M->Player.Get():nullptr;
 if(!F||!W||!M->Web)return;
 const int32 Lead=F->Attention?int32(F->Attention->Lead()):int32(FS47Attention::EKind::Num);
 PlayOut=FOutcome();PlayOut.Mode=V.Mode;PlayOut.Kind=KindFor(V.Mode,Lead,G.Seed,G.Night);
 PlayNight=G.Night;PlayCapNight=G.Night; // (the night's one: spent now, whatever comes of it)
 if(F->Director)F->Director->NoteDanger(); // DECISIONS: one dangerous encounter a night; this is it (the gate already waits on DangerTonight)
 PlayT=0;PlaySignWait=.25;bPlayHalfSaid=false;PlayPhase=EPhase::Warn;PlayArea=M->Web->Area();PlayAttention0=G.Attention;PlaySpots.Reset();
 PlayFrom=FVector(W->Pos.X,W->FloorY,W->Pos.Z);
 // the warning comes from behind the player and out past the lamp, where they are not looking (it will come out of sight there)
 const FVector2D Ahead(-FMath::Sin(W->Yaw),-FMath::Cos(W->Yaw));
 const FVector2D Way=(-Ahead).GetRotated(S47DevWavesLocal::Rnd(-35.,35.));
 PlayWarnAt=PlayFrom+FVector(Way.X*SpawnNearM*1.1,1.2,Way.Y*SpawnNearM*1.1);
 bInPlay=true;bWatching=true;Shooter=W;
 S47DevWavesLocal::PlayLive()=this;
 if(!Voices){Voices=MakeShared<FS47InvasionVoices>();if(!Voices->Load(M->Audio.Get()))Voices.Reset();}
 // THEATRICAL-20261120 (Tom: effects players notice): the night goes still at once, the walkie and the lamp answer, and a far sound
 // from that way; once in the game the player's own thought says what the signs mean
 PostPlaySign(PlayWarnAt,true,WarnSeconds+2.);
 if(M->Audio)M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.32f,.Rate=.5f,.At=PlayWarnAt,.Dur=1.4f});
 bool bBefore=false;
 for(int32 N=FromNight;N<G.Night&&!bBefore;++N)bBefore=F->HasFinding(RecordKey(N,true))||F->HasFinding(RecordKey(N,false));
 if(++PlayEver==1&&!bBefore&&M->UI)M->UI->Thought(TEXT("The crickets have stopped. All of them, at once. Something out there is listening."),5.f,true);
 const int32 Mins=int32(G.HourOfDay*60.);
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in play: night %d %02d:%02d at %s%s, attention %.0f (%s): a %s comes; the warning from %.0f m behind the player"),
  G.Night,Mins/60,Mins%60,*PlayArea,G.bAwayOutdoors?TEXT(" (out on the land)"):TEXT(""),G.Attention,ModeName(V.Mode),S47AlienAI::KindName(PlayOut.Kind),SpawnNearM*1.1);
}

void FS47DevWaves::StepPlay(double Dt)
{
 using namespace S47AlienInPlay;
 FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 AS47Walker* W=Shooter.Get();
 if(!F||!W||!M->Web||!M->Web->IsLoaded()){EndInPlay(TEXT("the session went"),false);return;}
 PlayT+=Dt;Age+=Dt;
 PlaySignWait-=Dt;
 const bool bSignNow=PlaySignWait<=0; // (the sign is posted four times a second, as FS47Omen gathers)
 if(bSignNow)PlaySignWait=.25;
 const FVector Feet(W->Pos.X,W->FloorY,W->Pos.Z);
 const bool bDrive=M->World&&M->World->bDriving;
 const bool bRoof=!bDrive&&F->Taken&&F->Taken->Indoors();
 // something else came for the player, or the place went: they are gone at once
 const FString Busy=PlayBusy();
 if(!Busy.IsEmpty()||M->Web->Area()!=PlayArea)
 {
  PlayOut.bCut=true;
  EndInPlay(*(TEXT("cut: ")+(Busy.IsEmpty()?FString(TEXT("the place changed")):Busy)),PlayPhase==EPhase::Out&&PlayOut.bSeen);
  return;
 }
 if(PlayPhase==EPhase::Warn)
 {
  // inside or away at the wheel before it came: nothing comes (the signs were all there was)
  if(bDrive||bRoof){EndInPlay(bDrive?TEXT("the player drove off before it came"):TEXT("the player went inside before it came"),false);return;}
  if(bSignNow)PostPlaySign(PlayWarnAt,true,2.);
  if(!bPlayHalfSaid&&PlayT>=WarnSeconds*.55)
  {
   bPlayHalfSaid=true;
   if(M->Audio)M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.22f,.Rate=.42f,.At=PlayWarnAt,.Dur=1.f});
  }
  if(PlayT<WarnSeconds)return;
  // out, and only out of the player's sight (Spawn: S47AlienAI::SpawnOk, never nearer than SpawnMinM)
  LastBody=nullptr;
  if(Spawn(PlayOut.Kind,SpawnNearM)&&LastBody)
  {
   const auto Ready=[this](FS47DevWaveBody& B)
   {
    // what it was told: where the player stood when the night went still (S47AlienAI::FKnown); never where they are now
    B.Known.At=FVector2D(PlayFrom.X,PlayFrom.Z);B.Known.bHas=true;
    B.Brain.Aware=FMath::Max(B.Brain.Aware,.5);
    PlaySpots.Add(LastSpot);
    UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in play: a %s out %.1f m off (in view %.2f, seen %d, indoors %d), told where the player stood %.1f m from it"),
     S47AlienAI::KindName(B.Kind),LastSpot.Dist,LastSpot.LookCos,int32(LastSpot.bSeen),int32(LastSpot.bIndoors),FVector2D::Distance(B.Known.At,FVector2D(B.At.X,B.At.Z)));
   };
   Ready(*LastBody);
   const S47AlienAI::EKind Second=CompanionFor(PlayOut.Mode);
   if(Second!=S47AlienAI::EKind::Num)
   {
    LastBody=nullptr;
    if(Spawn(Second,SpawnNearM+8.)&&LastBody)Ready(*LastBody);
    else PlayOut.Mode=EMode::Approach;
   }
   PlayPhase=EPhase::Out;PlayT=0;
  }
  else if(PlayT>WarnSeconds+10.)EndInPlay(TEXT("nowhere out of the player's sight to come out"),false);
  return;
 }
 // ---- out: the brain has them; what the player does about it is counted ----
 const FVector2D Ahead(-FMath::Sin(W->Yaw),-FMath::Cos(W->Yaw));
 const FS47Flashlight* L=M->Night?M->Night->Flashlight.Get():nullptr;
 const bool bLamp=L&&L->bHave&&L->bOn&&!L->Dead();
 const bool bGo=bDrive||bRoof||PlayT>MostSeconds;
 PlayOut.bDrove|=bDrive;PlayOut.bInside|=bRoof;PlayOut.bTimedOut|=PlayT>MostSeconds;
 int32 Out=0;
 bool bSigned=false;
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)
 {
  if(!B||!B->bOut)continue;
  // in the truck, under a roof, or out long enough: it goes (it never follows the player in)
  if(bGo&&B->Brain.State!=S47AlienAI::EState::Flee&&B->Brain.State!=S47AlienAI::EState::Vanish){B->Brain.State=S47AlienAI::EState::Flee;B->Brain.StateT=0;}
  StepBody(*B,Dt);
  if(!B->bOut)continue;
  ++Out;
  const FVector2D To(B->At.X-Feet.X,B->At.Z-Feet.Z);
  const double Dist=To.Size(),Look=Dist>.01?FVector2D::DotProduct(Ahead,To/Dist):0.;
  const bool bInSight=B->bSee&&Look>.85&&Dist<45.&&B->Intent.Shown>.5;
  PlayOut.Nearest=FMath::Min(PlayOut.Nearest,Dist);
  if(bInSight)PlayOut.LookedFor+=Dt;
  if(bInSight&&!PlayOut.bSeen&&PlayOut.LookedFor>=SeenAfter)
  {
   // THEATRICAL-20261120: seen. A breath caught, the walkie squeals once from where it stands, the view gives a start
   PlayOut.bSeen=true;
   if(M->Audio){M->Audio->Gasp();M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.6f,.Rate=.8f,.At=B->At+FVector(0,S47DevWaves::HeightOf(B->Kind)*.6,0),.Dur=.9f});}
   if(W->bHeadMotion)W->Shake=FMath::Max(W->Shake,.4);
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in play: the player sees the %s, %.1f m off (%s)"),S47AlienAI::KindName(B->Kind),Dist,S47AlienAI::StateName(B->Brain.State));
  }
  if(bInSight&&bLamp&&Look>.93&&Dist<25.)PlayOut.bLit=true;
  if(B->Brain.State==S47AlienAI::EState::Ambush)PlayOut.bFroze=true;
  if(B->Brain.State==S47AlienAI::EState::Stalk&&Dist<12.&&!bInSight)PlayOut.bCrept=true;
  if(B->Brain.State==S47AlienAI::EState::Flee&&B->Brain.StateT<.25&&Dist<S47AlienAI::FreeformNearM+1.5&&!bGo)PlayOut.bFledNear=true;
  if(!bSigned&&bSignNow){bSigned=true;PostPlaySign(B->At+FVector(0,S47DevWaves::HeightOf(B->Kind)*.8,0),false,1.);}
 }
 if(Out==0)EndInPlay(TEXT("they slipped away"),true);
 else if(PlayT>MostSeconds+20.)EndInPlay(TEXT("out too long: put away"),true);
}

void FS47DevWaves::EndInPlay(const TCHAR* Why,bool bConsequence)
{
 using namespace S47AlienInPlay;
 if(!bInPlay)return;
 FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 if(M&&M->Omen){FS47OmenSource Gone;Gone.Id=TEXT("alienai");M->Omen->Post(Gone,0);}
 PlayLastKey.Empty();PlayLastPoints=0;
 if(bConsequence&&F&&PlayPhase==EPhase::Out)
 {
  if(F->Director){const FString Claim=PhotoClaimKey(PlayOut.Kind,PlayNight);PlayOut.bPhoto|=F->Director->PhotoClaims().ContainsByPredicate([&Claim](const FS47FreeformDirector::FPhotoClaim& C){return C.Id==Claim;});}
  const int32 Mins=int32(FMath::Fmod(FMath::Max(0.,F->Clock()),86400.)/60.);
  const bool bStation=PlayArea==TEXT("saro")&&FVector2D(PlayFrom.X,PlayFrom.Z).Size()<S47NightTiers::SaroGroundM;
  const FConsequence C=ConsequenceOf(PlayOut,FString::Printf(TEXT("%02d:%02d"),Mins/60,Mins%60),bStation);
  const FString Key=RecordKey(PlayNight,C.bSeenRecord);
  F->RecordEvidence(Key,C.Record);
  if(C.bSeenRecord)F->TagEvidence(Key,S47Dossier::EKind(DossierKindOf(PlayOut.Kind)),S47Dossier::EType::Shape,PlayNight);
  if(F->Attention)F->Attention->Add(C.Points,*C.Why,FS47Attention::EKind(AttentionKindOf(PlayOut.Kind)));
  // the rhythm's rest after a danger met: nothing else on top of it (FS47Rhythm::Ended's own)
  if(F->Director)F->Director->RestFor(M->Rhythm?M->Rhythm->Data().RestDanger:170.);
  PlayLastKey=Key;PlayLastPoints=C.Points;
 }
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in play: over (%s), night %d, %s %s: nearest %.1f m, looked %.1f s, seen %d, froze %d, crept %d, lit %d, walked at %d, photo %d, inside %d, drove %d, cut %d; record %s, attention +%.0f"),
  Why,PlayNight,ModeName(PlayOut.Mode),S47AlienAI::KindName(PlayOut.Kind),PlayOut.Nearest>1e8?-1.:PlayOut.Nearest,PlayOut.LookedFor,int32(PlayOut.bSeen),int32(PlayOut.bFroze),int32(PlayOut.bCrept),
  int32(PlayOut.bLit),int32(PlayOut.bFledNear),int32(PlayOut.bPhoto),int32(PlayOut.bInside),int32(PlayOut.bDrove),int32(PlayOut.bCut),PlayLastKey.IsEmpty()?TEXT("none"):*PlayLastKey,PlayLastPoints);
 PlayLast=PlayOut;PlayPhase=EPhase::Done;
 bInPlay=false;bWatching=false;
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B&&B->bOut&&B->Body.RootComp.IsValid())PutAway(*B);
 if(!Running()&&Voices){Voices->Drop();Voices.Reset();}
 if(!Running())Shooter.Reset();
 if(S47DevWavesLocal::PlayLive()==this)S47DevWavesLocal::PlayLive()=nullptr;
}

// -S47AlienInPlayTest: a Freeform run from SARO (F10's or the title's, with -S47AlienInPlayTest). Developer-driven, not a player's
// acceptance: the clock is put forward night by night. Nights 1 to 4 at 02:30 in the yard with their attention at 60: nothing may
// come, and the gate must say why. Night 5 at 02:30, the same: the night's draw is taken as drawn (the only rule passed) and the
// gate's wait is two seconds; it must come by itself, out of sight, and the player then looks at it, looks away, and walks at it.
// A paper the clock's jump brings up (the mid-week sheet's ACCOUNT LOW on day 5) is put down, as a player puts it down.
// Logged as it goes ("S47: alien in-play test"); the run ends PASS (0) or FAIL (1).
struct FS47AlienInPlayTest
{
 int32 Stage=0,Night=0,Tries=0;
 double Age=0,StageAge=0,Tick=0,Att0=0,OutAt=-1,CameAt=-1;
 bool bDone=false,bIn=false,bSpotsChecked=false;
 FString Came;
};

void FS47DevWaves::StepPlayTest(double Dt)
{
 using namespace S47AlienInPlay;
 if(!TestFlag()||!M||!FMath::IsFinite(Dt)||Dt<=0)return;
 if(!PlayTest)PlayTest=MakeShared<FS47AlienInPlayTest>();
 FS47AlienInPlayTest& T=*PlayTest;
 if(T.bDone)return;
 T.Age+=Dt;T.StageAge+=Dt;T.Tick-=Dt;
 const auto Finish=[&T](bool bGood,const FString& Result)
 {
  T.bDone=true;
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test %s: %s"),bGood?TEXT("PASS"):TEXT("FAIL"),*Result);
  FPlatformMisc::RequestExitWithStatus(false,bGood?0:1);
 };
 const auto Go=[&T](int32 Next){T.Stage=Next;T.StageAge=0;T.Tick=0;T.bIn=false;};
 if(T.Age>900)
 {
  // the gate asked now, and what the night's own gate said last (PlayWhy: StepPlayGate does not ask while a panel is open)
  const FVerdict V=May(ReadPlayGate());
  Finish(false,FString::Printf(TEXT("bounded 900 s timeout at stage %d (the gate now: %s; last asked: %s%s)"),T.Stage,V.bMay?TEXT("may"):V.Why,*PlayWhy,
   M->ModalOpen()?TEXT("; a panel is open"):TEXT("")));
  return;
 }
 FS47FreeformSession* F=M->Freeform.Get();
 AS47Walker* W=M->Player.Get();
 // A panel holds the walker (AS47HUD::SetModal) and the night's gate (StepPlayGate), and nobody in this run reads it: the clock's jump
 // over 08:00 on day 5 brings up the mid-week sheet, which this run, earning nothing in week 1, gets with ACCOUNT LOW stamped across
 // it (FS47FreeformSession::StepMidWeekSheet). Put down, as a player puts it down; the night goes on.
 if(T.Stage>=1&&M->UI&&M->ModalOpen()&&M->Mode==US47Main::EMode::Play)
 {
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: a panel was open at stage %d, night %d: put down"),T.Stage,F?FS47FreeformSession::NightOf(F->Clock()):0);
  M->UI->Close(true);
 }
 if(!F||!F->Active()||!W||!W->IsActive()||!M->Web||!M->Web->IsLoaded()||M->Mode!=US47Main::EMode::Play)return;
 if(M->bPausedByMenu&&M->UI)M->UI->Close(true);
 // 02:30 of night N is the next day's (a night runs from 08:00 to 08:00)
 const auto ClockOf=[](int32 OfNight,double Hour){return double(OfNight-1)*86400.+Hour*3600.+(Hour<8.?86400.:0.);};
 const auto Stand=[this,W]
 {
  W->Place(7.,19.,0.);W->Pitch=0;
  if(M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn)M->Night->Flashlight->Toggle();
 };
 const auto Hm=[F]{const int32 Mins=int32(FMath::Fmod(FMath::Max(0.,F->Clock()),86400.)/60.);return FString::Printf(TEXT("%02d:%02d"),Mins/60,Mins%60);};
 const int32 NightNow=FS47FreeformSession::NightOf(F->Clock());
 if(T.Stage==0)
 {
  if(T.StageAge<4)return;
  if(M->Web->Area()!=TEXT("saro")){Finish(false,TEXT("needs a Freeform start on the SARO grounds"));return;}
  F->TestLiveRules();F->TestEndFirstShift();
  if(F->Director)F->Director->Stop();
  if(M->UI)M->UI->Close(true);
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: Freeform at SARO, night %d %s; s47.alien.InPlay %d"),NightNow,*Hm(),int32(S47AlienInPlay::On()));
  if(!S47AlienInPlay::On()){Finish(false,TEXT("s47.alien.InPlay is 0"));return;}
  Go(1);return;
 }
 if(T.Stage==1)
 {
  // nights 1 to 4: the yard at 02:30, their attention at 60; nothing comes, and the gate says why
  if(!T.bIn)
  {
   T.bIn=true;
   double Want=ClockOf(NightNow,2.5);T.Night=NightNow;
   if(F->Clock()>Want){T.Night=NightNow+1;Want=ClockOf(T.Night,2.5);}
   if(T.Night>=FromNight){Go(2);return;}
   F->TestAdvance(Want-F->Clock());
   if(F->Attention)F->Attention->TestSet(60);
   Stand();
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: night %d %s, attention 60, in the yard"),FS47FreeformSession::NightOf(F->Clock()),*Hm());
   return;
  }
  if(bInPlay){Finish(false,FString::Printf(TEXT("it came on night %d"),T.Night));return;}
  if(T.StageAge<6)return;
  const FVerdict V=May(ReadPlayGate());
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: night %d %s: nothing came in 6 s; the gate: %s"),T.Night,*Hm(),V.bMay?TEXT("MAY"):V.Why);
  if(V.bMay||FCString::Strcmp(V.Why,TEXT("night"))!=0){Finish(false,FString::Printf(TEXT("night %d: the gate says %s, not night"),T.Night,V.bMay?TEXT("may"):V.Why));return;}
  Go(1);return;
 }
 if(T.Stage==2)
 {
  // night 5 on: the yard at 02:30, attention 60; it must come by itself
  if(!T.bIn)
  {
   T.bIn=true;
   T.Night=FMath::Max(FromNight,NightNow);
   double Want=ClockOf(T.Night,2.5);
   if(F->Clock()>Want){++T.Night;Want=ClockOf(T.Night,2.5);}
   F->TestAdvance(Want-F->Clock());
   if(F->Attention)F->Attention->TestSet(60);
   if(F->Director)F->Director->Stop();
   Stand();
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: night %d %s, the week's danger %.2f, attention 60, in the yard: waiting for it"),
    FS47FreeformSession::NightOf(F->Clock()),*Hm(),M->Rhythm?M->Rhythm->Data().Week(T.Night).Danger:-1.f);
   return;
  }
  if(bInPlay)
  {
   T.CameAt=T.StageAge;T.Came=Hm();T.Att0=F->Attention?F->Attention->Score():0.;
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: it began at %s, %.0f s after the yard was ready: %s, a %s"),*T.Came,T.CameAt,ModeName(PlayOut.Mode),S47AlienAI::KindName(PlayOut.Kind));
   Go(3);return;
  }
  if(F->Director)F->Director->TestEndRest(); // the director is stopped here: its rests (the rhythm's 45 s) would never run out
  if(T.Tick<=0){T.Tick=10;UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: night %d %s, %.0f s: the gate says %s"),T.Night,*Hm(),T.StageAge,*PlayWhy);}
  // a night that cannot have it (a danger already met, its draw, its rest): the next night
  if(T.StageAge>150||PlayWhy==TEXT("danger_night"))
  {
   if(++T.Tries>=3){Finish(false,FString::Printf(TEXT("it never came in three nights from night 5 (the gate: %s)"),*PlayWhy));return;}
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: not on night %d (%s); the next night"),T.Night,*PlayWhy);
   const int32 Was=T.Night;Go(2);T.bIn=true;T.Night=Was+1;
   F->TestAdvance(FMath::Max(0.,ClockOf(T.Night,2.5)-F->Clock()));
   if(F->Attention)F->Attention->TestSet(60);
   Stand();
  }
  return;
 }
 if(T.Stage==3)
 {
  if(T.StageAge>150){Finish(false,TEXT("the encounter did not end in 150 s"));return;}
  // the nearest body out
  const FS47DevWaveBody* Near=nullptr;double NearM=1e9;
  for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B&&B->bOut)
  {const double D=FVector2D::Distance(FVector2D(B->At.X,B->At.Z),FVector2D(W->Pos.X,W->Pos.Z));if(D<NearM){NearM=D;Near=B.Get();}}
  if(PlayPhase==EPhase::Out&&!T.bSpotsChecked)
  {
   T.bSpotsChecked=true;T.OutAt=T.StageAge;
   bool bSafe=PlaySpots.Num()>0;
   for(const S47AlienAI::FSpawnSpot& S:PlaySpots)bSafe&=S47AlienAI::SpawnOk(S,SpawnMinM,1);
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: %d out after a %.0f s warning, every one out of sight and %.0f m off or more: %d"),PlaySpots.Num(),T.StageAge,SpawnMinM,int32(bSafe));
   if(!bSafe){Finish(false,TEXT("one came out where the player could see it, or too near"));return;}
  }
  if(bInPlay&&PlayPhase==EPhase::Out&&Near)
  {
   // the player: still three seconds, then looks at it for six, away for six, then walks at it with the lamp on
   const double Since=T.StageAge-T.OutAt;
   const FVector2D To(Near->At.X-W->Pos.X,Near->At.Z-W->Pos.Z);
   const double Face=FMath::Atan2(-To.X,-To.Y); // (yaw 0 looks down -Z: AS47Walker)
   if(Since>=3&&Since<9)W->Yaw=Face;
   else if(Since>=9&&Since<15)W->Yaw=Face+PI;
   else if(Since>=15)
   {
    if(M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bHave&&!M->Night->Flashlight->bOn)M->Night->Flashlight->Toggle();
    const FVector2D Dir=To.GetSafeNormal();const double Move=FMath::Min(2.2*Dt,FMath::Max(0.,NearM-1.));
    W->Place(W->Pos.X+Dir.X*Move,W->Pos.Z+Dir.Y*Move,Face);
   }
   if(T.Tick<=0)
   {
    T.Tick=1;
    FString States;
    for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B&&B->bOut)
     States+=FString::Printf(TEXT(" %s %s %.1fs at %.1f m;"),S47AlienAI::KindName(B->Kind),S47AlienAI::StateName(B->Brain.State),B->Brain.StateT,FVector2D::Distance(FVector2D(B->At.X,B->At.Z),FVector2D(W->Pos.X,W->Pos.Z)));
    UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: +%.0f s, the player %s:%s"),Since,Since<3?TEXT("still"):Since<9?TEXT("looks at it"):Since<15?TEXT("looks away"):TEXT("walks at it"),*States);
   }
  }
  if(!bInPlay)Go(4);
  return;
 }
 if(T.Stage==4)
 {
  if(T.StageAge<3)return;
  const FVerdict V=May(ReadPlayGate());
  const double Att=F->Attention?F->Attention->Score():0.;
  const bool bRecord=!PlayLastKey.IsEmpty()&&F->HasFinding(PlayLastKey);
  const FString Sum=FString::Printf(TEXT("night %d, began %s (%.0f s after the yard was ready), %s %s; nearest %.1f m, seen %d, froze %d, crept %d, lit %d, walked at %d; record %s (%d), attention %.1f to %.1f (+%.0f owed); afterwards the gate says %s"),
   PlayNight,*T.Came,T.CameAt,ModeName(PlayLast.Mode),S47AlienAI::KindName(PlayLast.Kind),PlayLast.Nearest>1e8?-1.:PlayLast.Nearest,int32(PlayLast.bSeen),int32(PlayLast.bFroze),int32(PlayLast.bCrept),
   int32(PlayLast.bLit),int32(PlayLast.bFledNear),PlayLastKey.IsEmpty()?TEXT("none"):*PlayLastKey,int32(bRecord),T.Att0,Att,PlayLastPoints,V.bMay?TEXT("may"):V.Why);
  if(!bRecord){Finish(false,TEXT("no record kept: ")+Sum);return;}
  if(!(Att>T.Att0)){Finish(false,TEXT("their attention did not rise: ")+Sum);return;}
  if(V.bMay||FCString::Strcmp(V.Why,TEXT("cap"))!=0){Finish(false,TEXT("a second one may come the same night: ")+Sum);return;}
  Finish(true,Sum);
 }
}

void FS47DevWaves::DrawDebug(const FS47DevWaveBody& B) const
{
#if ENABLE_DRAW_DEBUG
 UWorld* World=M&&M->Web?M->Web->GetWorld():nullptr;
 if(!World)return;
 const double Tall=S47DevWaves::HeightOf(B.Kind);
 const FVector Head=S47Three::ToUE(B.At+FVector(0,Tall+.35,0));
 const FColor Col=B.Intent.bMayHurt?FColor(255,70,50):B.Brain.State==S47AlienAI::EState::Flee||B.Brain.State==S47AlienAI::EState::Vanish?FColor(120,200,255):FColor(255,210,90);
 DrawDebugString(World,Head,S47AlienAI::DebugLine(B.Kind,B.Brain,B.Intent),nullptr,Col,0.f,true,1.f);
 const FVector Goal=S47Three::ToUE(B.At+FVector(B.Brain.Goal.X,.1,B.Brain.Goal.Y));
 DrawDebugLine(World,S47Three::ToUE(B.At+FVector(0,.1,0)),Goal,Col,false,0.f,0,2.f);
 if(B.bCoverOk)DrawDebugSphere(World,S47Three::ToUE(FVector(B.CoverAt.X,B.At.Y+.3,B.CoverAt.Y)),25.f,6,FColor(90,255,120),false,0.f);
 // INVASION-R2: its way through the doors (magenta to the point it heads for, then on through each door to pass), and held
 if(B.bRoute&&Nav)
 {
  FVector From=B.At+FVector(0,.15,0);
  FVector Next=FVector(B.WayAt.X,B.At.Y+.15,B.WayAt.Y);
  DrawDebugLine(World,S47Three::ToUE(From),S47Three::ToUE(Next),FColor(255,60,255),false,0.f,0,4.f);
  int32 Room=B.WayFrom;
  for(int32 I=0;I<B.Way.Num();++I)
  {
   if(!Nav->Portals.IsValidIndex(B.Way[I]))break;
   const S47AlienAI::FPortal& P=Nav->Portals[B.Way[I]];
   const FVector Far=FVector(S47AlienAI::PortalPoint(P,Room,true).X,B.At.Y+.15,S47AlienAI::PortalPoint(P,Room,true).Y);
   DrawDebugLine(World,S47Three::ToUE(Next),S47Three::ToUE(Far),FColor(200,80,255),false,0.f,0,2.f);
   Next=Far;Room=P.A==Room?P.B:P.A;
  }
 }
 if(B.SideLeft>0)DrawDebugString(World,Head-FVector(0,0,30),TEXT("held: aside"),nullptr,FColor(255,120,60),0.f,true,1.f);
#else
 (void)B;
#endif
}

// The supply crate: out at a lit spot when a wave is cleared, taken by walking up to it.
void FS47DevWaves::StepCrate(double Dt)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 if(!Fx)return;
 FS47DevWaveFx& F=*Fx;
 AS47Walker* W=Shooter.Get();
 UWorld* World=M&&M->Web?M->Web->GetWorld():nullptr;
 UStaticMeshComponent* Crate=F.CrateComp.Get();
 if(!W||!World||!Crate)return;
 if(Round.bCrate&&!F.bCrateOut)
 {
  // a place on the yard's own ground, some way off, with a clear line from the player when there is one
  TOptional<FVector> Best;
  double BestScore=-1;
  const double Turn=Rnd()*2.*UE_DOUBLE_PI;
  for(int32 I=0;I<10;++I)for(const double Metres:{9.,12.,7.})
  {
   const double Ang=Turn+I*(2.*UE_DOUBLE_PI/10.);
   const FVector2D C(ArenaAt(ArenaIndex).X+FMath::Cos(Ang)*Metres,ArenaAt(ArenaIndex).Z+FMath::Sin(Ang)*Metres);
   if(!W->Walkable(C.X,C.Y))continue;
   FCollisionQueryParams Under(SCENE_QUERY_STAT(S47DevWavesCrate),true,W);
   FHitResult Ground;
   if(!World->LineTraceSingleByChannel(Ground,S47Three::ToUE(C.X,W->FloorY+3.,C.Y),S47Three::ToUE(C.X,W->FloorY-4.,C.Y),ECC_Visibility,Under))continue;
   const double G=S47Three::ToThree(Ground.ImpactPoint).Y;
   if(FMath::Abs(G-W->FloorY)>1.2)continue;
   FHitResult Block;
   const bool bSeen=!World->LineTraceSingleByChannel(Block,W->EyeUE(),S47Three::ToUE(C.X,G+.6,C.Y),ECC_Visibility,Under);
   const double Far=FVector2D::Distance(C,FVector2D(W->Pos.X,W->Pos.Z));
   const double Score=(bSeen?3.:0.)+(Far>6.&&Far<16.?2.:0.)+Rnd();
   if(Score>BestScore){BestScore=Score;Best=FVector(C.X,G,C.Y);}
  }
  if(!Best)Best=FVector(W->Pos.X+2.5,W->FloorY,W->Pos.Z+2.5);
  F.CrateAt=*Best;F.bCrateOut=true;
  F.CrateGun=CrateGun(Round.Wave-1,bHave);
  Crate->SetWorldLocationAndRotation(S47Three::ToUE(F.CrateAt),FRotator(0,Rnd(0.,360.),0));
  Crate->SetVisibility(true);
  if(USpotLightComponent* L=F.CrateLamp.Get())
  {
   L->SetWorldLocationAndRotation(S47Three::ToUE(F.CrateAt+FVector(0,5.5,0)),FRotator(-90,0,0));
   L->SetVisibility(true);
  }
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: a supply crate at %.1f %.1f%s%s"),F.CrateAt.X,F.CrateAt.Z,F.CrateGun>0?TEXT(", with the "):TEXT(""),F.CrateGun>0?Weapon(F.CrateGun).Label:TEXT(""));
 }
 if(!F.bCrateOut)return;
 if(!Round.bCrate)
 {
  F.bCrateOut=false;Crate->SetVisibility(false);
  if(USpotLightComponent* L=F.CrateLamp.Get())L->SetVisibility(false);
  return;
 }
 if(FVector2D::Distance(FVector2D(F.CrateAt.X,F.CrateAt.Z),FVector2D(W->Pos.X,W->Pos.Z))<=CrateReach&&Round.TakeCrate())
 {
  Gun.Supply();
  for(FGun& Other:Guns)Other.Supply();
  F.Snd(TEXT("pickup"),FS47Sound{.Gain=.7f},TEXT("switch"));
  if(Stage)S47InvasionChip::Layer(M->Audio.Get(),TEXT("coin"),.4f); // INVASION-CHIP-20261126
  if(HudText){HudText->GotK=1.6f;HudText->Got=FString::Printf(TEXT("+%d ROUNDS   +%d VITALS"),CrateAmmo,CrateHeal);}
  // INVASION-SHOTGUNS: a shotgun in the crate: held from now, and put in the hand (its name then stands at the bottom right)
  if(IsShotgun(F.CrateGun)&&!bHave[F.CrateGun])
  {
   const int32 Found=F.CrateGun;
   bHave[Found]=true;
   Arm(Found,true);
   if(HudText){HudText->GotK=2.4f;HudText->Got=FString::Printf(TEXT("%s   KEY %d"),Weapon(Found).Label,Found+1);}
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: the %s found in the crate after wave %d"),Weapon(Found).Label,Round.Wave-1);
  }
  F.CrateGun=-1;
  const bool bCalm=M->Flow&&M->Flow->bCalmFlash;
  for(int32 I=0;I<8;++I)
   if(FS47DevWaveSprite* S=F.Spark(false,S47Three::ToUE(F.CrateAt+FVector(Rnd(-.25,.25),.3,Rnd(-.2,.2))),FVector(Rnd(-30,30),Rnd(-30,30),Rnd(60,150)),FLinearColor(.5f,1.f,.6f),4.,1.5,Rnd(.5,.9),bCalm?.5:1.4))S->Pow=1.4;
  F.bCrateOut=false;Crate->SetVisibility(false);
  if(USpotLightComponent* L=F.CrateLamp.Get())L->SetVisibility(false);
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: the crate taken: %d in the magazine, %d carried, health %d"),Gun.Mag,Gun.Reserve,Round.Health);
 }
}

// The sounds that are not one event: the tail a burst is owed, the heart at low health, and how closed in the place is.
void FS47DevWaves::StepSound(double Dt)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 if(!Fx)return;
 FS47DevWaveFx& F=*Fx;
 AS47Walker* W=Shooter.Get();
 if(!W)return;
 if(TailOwed>=0&&Age-LastShot>.16)
 {
  TailOwed=-1;
  F.Snd(TEXT("shot_tail_yard"),FS47Sound{.Gain=float(.42*(1.-.75*F.Enclosed))*F.TailGain(TEXT("shot_tail_yard"))});
  if(F.Enclosed>.12)F.Snd(TEXT("shot_tail_walls"),FS47Sound{.Gain=float(.45*F.Enclosed)*F.TailGain(TEXT("shot_tail_walls"))});
 }
 // how much stands round the player within fourteen metres: the open yard, or between the buildings
 F.EnclosedWait-=Dt;
 if(F.EnclosedWait<=0)
 {
  F.EnclosedWait=.5;
  int32 Hits=0;
  if(UWorld* World=W->GetWorld())
  {
   FCollisionQueryParams Round8(SCENE_QUERY_STAT(S47DevWavesPlace),true,W);
   const FVector From=W->EyeUE();
   for(int32 I=0;I<8;++I)
   {
    FHitResult Hit;
    const double A=I*(UE_DOUBLE_PI/4.);
    if(World->LineTraceSingleByChannel(Hit,From,From+FVector(FMath::Cos(A),FMath::Sin(A),0)*1400.,ECC_Visibility,Round8))++Hits;
   }
  }
  F.Enclosed+=(FMath::Clamp(Hits/5.,0.,1.)-F.Enclosed)*.5;
 }
 // the heart: slow and soft at a third of the health, quicker and nearer below that (a sound and a slow pulse of the edges, never a flash)
 const double Low=Round.Phase==EPhase::Fight||Round.Phase==EPhase::Banner?FMath::Clamp(1.-Round.Health/34.,0.,1.):0.;
 if(Low>.01)
 {
  HeartWait-=Dt;
  if(HeartWait<=0)
  {
   HeartWait=FMath::Lerp(1.,.66,Low);
   F.Snd(TEXT("heartbeat"),FS47Sound{.Gain=float(.3+.5*Low)});
   if(HudText)HudText->Pulse=1;
  }
 }
 else HeartWait=0;
}

// -S47DevWaves=auto: a bot at the trigger, so that the shooter can be seen without anybody at the keys. It turns the walker's own
// look, holds the walker's own test keys, and pulls the same trigger the mouse does.
void FS47DevWaves::StepBot(double Dt)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 if(!Fx||!Fx->bBot)return;
 FS47DevWaveFx& F=*Fx;
 AS47Walker* W=Shooter.Get();
 if(!W)return;
 F.bBotFire=false;F.bBotReload=false;
 // D209-TESTFIX: with -S47InvasionPathTest too the bot holds its fire and stands (it shot the bodies sent to the rooms, and a kill
 // ends the wave's Fight, which StepPathTest needs)
 if(S47AlienPath::TestFlag())return;
 bool bAds=false,bRun=false,bShoot=false;
 FVector2D Move(0,0);
 TOptional<FVector> AimAt;
 const FVector Eye=S47Three::ToThree(W->EyeUE());
 const FVector2D Ahead(-FMath::Sin(W->Yaw),-FMath::Cos(W->Yaw));
 F.BotStrafeLeft-=Dt;
 if(F.BotStrafeLeft<=0){F.BotStrafe=FMath::RandBool()?1.:-1.;F.BotStrafeLeft=Rnd(1.2,2.6);}
 if(Round.Phase==EPhase::Fight)
 {
  const FS47DevWaveBody* Near=nullptr;
  double NearM=1e9;
  for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)
  {
   if(!B->bOut||B->Fall>=0||B->Arrive>0)continue;
   const double Far=FVector2D(B->At.X-W->Pos.X,B->At.Z-W->Pos.Z).Size();
   if(Far<NearM){NearM=Far;Near=B.Get();}
  }
  if(Round.Wave==1&&FightAge<3.5&&!F.ShotsDir.IsEmpty())
  {
   // the first seconds are for the pictures: the hip, the sights, then a few rounds into the ground ahead
   if(FightAge>1.&&FightAge<2.3)bAds=true;
   if(FightAge>=2.3){AimAt=FVector(W->Pos.X+Ahead.X*7.,W->FloorY+.02,W->Pos.Z+Ahead.Y*7.);bShoot=FightAge>2.6;}
  }
  else if(Near)
  {
   AimAt=Near->At+FVector(0,HeightOf(Near->Kind)*(Near->Kind==EKind::Crab?.5:.68),0);
   bAds=NearM>13.;
   bShoot=NearM<48.;
   if(NearM<5.5)Move=FVector2D(F.BotStrafe,1.);
   else if(NearM<16.)Move=FVector2D(F.BotStrafe*.6,0.);
  }
  if(Gun.Mag<=0||(Gun.Mag<10&&!Near))F.bBotReload=true;
 }
 else if(Round.Phase==EPhase::Banner)
 {
  if(Round.bCrate&&F.bCrateOut)
  {
   // between the waves: to the crate, at a run while it is far
   AimAt=F.CrateAt+FVector(0,.35,0);
   const double Far=FVector2D(F.CrateAt.X-W->Pos.X,F.CrateAt.Z-W->Pos.Z).Size();
   const double Off=FMath::Abs(FMath::UnwindRadians(FMath::Atan2(-(F.CrateAt.X-W->Pos.X),-(F.CrateAt.Z-W->Pos.Z))-W->Yaw));
   if(Off<.5)Move=FVector2D(0.,-1.);
   bRun=Far>4.5&&Off<.3;
  }
  if(Gun.Mag<Gun.Cap&&Round.Wait<BannerSeconds-.6)F.bBotReload=true;
 }
 if(AimAt)
 {
  // the look turns to it (less the climb, so that the view, not only the look, is on it)
  const FVector To=*AimAt-Eye;
  const double WantYaw=FMath::Atan2(-To.X,-To.Z)-FMath::DegreesToRadians(F.ClimbYaw+F.ViewYaw.X);
  const double WantPitch=FMath::Atan2(To.Y,FVector2D(To.X,To.Z).Size())-FMath::DegreesToRadians(F.Climb+F.ViewPitch.X);
  const double TurnK=FMath::Min(1.,Dt*9.);
  const double Dy=FMath::UnwindRadians(WantYaw-W->Yaw),Dp=WantPitch-W->Pitch;
  W->Yaw+=Dy*TurnK;
  W->Pitch=FMath::Clamp(W->Pitch+Dp*TurnK,-1.35,1.25);
  if(bShoot&&FMath::Abs(Dy)<.035&&FMath::Abs(Dp)<.045)
  {
   // in bursts, as a hand would
   if(F.BotRest>0)F.BotRest-=Dt;
   else
   {
    F.bBotFire=true;
    F.BotBurst+=Dt;
    if(F.BotBurst>(bAds?.45:.8)){F.BotBurst=0;F.BotRest=bAds?.3:.2;}
   }
  }
 }
 W->TestMove=Move;
 W->bTestRun=bRun;
 // (the sights are the game's own closer look, which a held right mouse raises: the bot raises the same value itself)
 F.BotZoom+=((bAds?1.:0.)-F.BotZoom)*FMath::Min(1.,Dt*9.);
 M->ZoomK=F.BotZoom<.002?0.:F.BotZoom;
}

// -S47DevWaves=auto: starts the shooter by itself once the night is in the player's hands (at SARO, where a developer run begins).
// -S47DevWavesHour=13 sets the hour first.
void FS47DevWaves::StepAuto(double Dt)
{
 S47DevWavesLocal::FAutoWait& AW=S47DevWavesLocal::AutoWait();
 bool& bDone=AW.bDone;
 double& Waited=AW.Waited;
 double& Told=AW.Told;
 const bool bPlay=S47DevWavesLocal::PlayFlag()||S47DevWavesLocal::Asked();
 if(bDone||!(S47DevWavesLocal::AutoFlag()||bPlay||S47AlienPath::TestFlag())||!M)return;
 if(Running()){bDone=true;S47DevWavesLocal::Asked()=false;return;}
 Waited+=FMath::Clamp(Dt,0.,.1);
 if(Waited<4.)return;
 if(Waited>(bPlay?600.:70.)){bDone=true;S47DevWavesLocal::Asked()=false;UE_LOG(LogS47DevWaves,Warning,TEXT("S47: dev wave shooter: -S47DevWaves=auto gave up: %s"),*WhyNot());return;}
 // (a sheet the night put in front of the player is put down: nobody is there to read it). Only in the bot's run: D76-MENU
 // (Tom 16 Nov) with a person at the keys (=play) this closed the pause menu and its quit warning the frame they opened, so
 // nobody could reach the title or quit. The pause menu is never put down, not even for the bot.
 if(!bPlay&&M->Mode==US47Main::EMode::Play&&M->ModalOpen()&&!M->bPausedByMenu&&M->UI){M->UI->Close();return;}
 const FString Why=WhyNot();
 if(!Why.IsEmpty())
 {
  if(Waited-Told>5.){Told=Waited;UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: -S47DevWaves=auto waits: %s"),*Why);}
  return;
 }
 double Hour=-1;
 if(FParse::Value(FCommandLine::Get(),TEXT("S47DevWavesHour="),Hour)&&Hour>=0&&Hour<24&&M->Freeform)
 {
  const double Now=FMath::Fmod(M->Freeform->Clock(),86400.);
  M->Freeform->TestAdvance(FMath::Fmod(Hour*3600.-Now+86400.,86400.));
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: -S47DevWavesHour: the clock set to %.1f h"),Hour);
 }
 Start();
 bDone=Running();
 if(bDone)S47DevWavesLocal::Asked()=false;
}

// The pictures of a bot's run (-S47DevWavesShots=<folder>): each once, when what it is of is on the screen. And the frames of a
// short film (-S47DevWavesVideo=<folder>): every frame the screen draws for a while (as fast as the pictures can be written: a
// slide show, not a smooth film; the engine's clock is left alone, since a fixed step changed how the night's exposure settled).
void FS47DevWaves::StepPictures(double Dt)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 if(!Fx||!Fx->bBot)return;
 FS47DevWaveFx& F=*Fx;
 if(!F.VideoDir.IsEmpty())
 {
  if(F.bVideoDone)return;
  if(!F.bVideoOn&&Round.Phase==EPhase::Fight&&Round.Wave==1&&FightAge>=F.VideoFrom)
  {
   F.bVideoOn=true;F.VideoAge=0;F.VideoFrame=0;
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: film frames to %s"),*F.VideoDir);
  }
  if(F.bVideoOn)
  {
   F.VideoAge+=Dt;
   if(!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(F.VideoDir/FString::Printf(TEXT("f_%05d.png"),F.VideoFrame++),true,false);
   if(F.VideoAge>=F.VideoLen)
   {
    F.bVideoOn=false;F.bVideoDone=true;
    UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: film done, %d frames"),F.VideoFrame);
   }
  }
  return;
 }
 if(F.ShotsDir.IsEmpty())return;
 const bool bFight=Round.Phase==EPhase::Fight;
 if(Round.Phase==EPhase::Banner&&Round.Wave==1&&Round.Wait<BannerSeconds-1.7)F.Snap(TEXT("card"),Age);
 if(bFight&&Round.Wave==1)
 {
  if(FightAge>.5&&FightAge<1.)F.Snap(TEXT("hip"),Age);
  if(FightAge>1.8&&FightAge<2.3&&F.AdsK>.97)F.Snap(TEXT("ads"),Age);
  if(FightAge>9.&&!F.bTrigger&&Gun.Reload<=0)F.Snap(TEXT("hud"),Age);
  // (a wave the bot cannot finish must not hold the pictures up)
  if(FightAge>50.)
  {
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: pictures: wave 1 taken as cleared after 50 s"));
   for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B->bOut)PutAway(*B);
   for(int32 Guard=0;Guard<200&&Round.Phase==EPhase::Fight&&Round.Wave==1;++Guard){if(Round.Out==0)Round.Spawned();Round.Killed(EKind::Small);}
   SpawnSerial=0;SpawnWait=0;
  }
 }
 if(Gun.Reload>0)
 {
  const double Frac=Gun.ReloadFrac();
  if(Frac>.3&&Frac<.5)F.Snap(TEXT("reload"),Age);
  if(Frac>.78&&Frac<.86)F.Snap(TEXT("reloadbolt"),Age);
 }
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B->bOut&&B->Fall>FallSeconds+LieSeconds+.3){F.Snap(TEXT("dissolve"),Age);break;}
 if(F.SprintK>.9)F.Snap(TEXT("sprint"),Age);
 if(Round.Phase==EPhase::Banner&&Round.Wave>=2)
 {
  F.Snap(TEXT("cleared"),Age);
  if(F.bCrateOut&&Shooter.IsValid()&&FVector2D(F.CrateAt.X-Shooter->Pos.X,F.CrateAt.Z-Shooter->Pos.Z).Size()<6.5)F.Snap(TEXT("crate"),Age);
 }
 if(bFight&&Round.Wave>=2)
 {
  // the low-health look, shown for the picture and then given back; and at the end the card of a round lost
  if(FightAge>4.&&FightAge<7.5){F.bForcedLow=true;Round.Health=FMath::Min(Round.Health,20);if(FightAge>5.2)F.Snap(TEXT("low"),Age);}
  else if(F.bForcedLow&&FightAge>=7.5){F.bForcedLow=false;Round.Health=FMath::Max(Round.Health,80);}
  if(FightAge>18.&&!F.bForcedDead)
  {
   F.bForcedDead=true;
   Round.Health=0;Round.Phase=EPhase::Dead;Round.Wait=CardSeconds;
  }
 }
 if(Round.Phase==EPhase::Dead&&Round.Wait<CardSeconds-1.5)F.Snap(TEXT("dead"),Age);
 if(F.bForcedDead&&Round.Phase!=EPhase::Dead&&!F.bPicturesSaid)
 {
  F.bPicturesSaid=true;
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: pictures done (%d)"),F.Snapped.Num());
 }
}

// ---------- the screen ----------

void FS47DevWaves::ShowHud(bool bShow)
{
 if(!GEngine||!GEngine->GameViewport)return;
 if(bShow&&!Hud)
 {
  HudText=MakeShared<FS47DevWaveHud>();
  Hud=SNew(S47DevWavesLocal::SS47DevWavesHud).Source(HudText);
  GEngine->GameViewport->AddViewportWidgetContent(Hud.ToSharedRef(),27);
 }
 else if(!bShow&&Hud)
 {
  GEngine->GameViewport->RemoveViewportWidgetContent(Hud.ToSharedRef());
  Hud.Reset();
  HudText.Reset();
 }
}

void FS47DevWaves::WriteHud(double Dt)
{
 using namespace S47DevWaves;
 if(!HudText)return;
 FS47DevWaveHud& H=*HudText;
 const float D=float(Dt);
 const EPhase Was=H.Phase;
 H.Phase=Round.Phase;H.Wave=Round.Wave;H.Left=Round.Left();H.Score=Round.Score;H.Health=Round.Health;H.Mag=Gun.Mag;H.Reserve=Gun.Reserve;
 H.Times=StreakTimes(Round.Streak);H.Kills=Round.Kills;H.Best=Round.BestStreak;H.Heads=Round.Heads;
 H.Reload=float(Gun.ReloadFrac());
 H.Cap=Gun.Cap;H.GunLabel=S47DevWaves::Weapon(Held).Label;
 H.bBot=Fx&&Fx->bBot;
 const double Ads=Fx?Fx->AdsK:0.,Moving=Fx?Fx->MoveK:0.;
 // the crosshair: its gap is the spread, as wide on the screen as it is in the world (the view about 70 degrees high over 900 lines)
 H.Gap=float(4.+Spread.Deg(Ads,Moving)*12.);
 H.Shown=float(FMath::Clamp(1.-Ads*1.6,0.,1.)*(Fx?FMath::Clamp(1.-Fx->SprintK*1.5,0.,1.)*FMath::Clamp(1.-Fx->ReloadK,0.,1.):1.));
 H.HitK=FMath::Max(0.f,H.HitK-D/.22f);
 H.KillK=FMath::Max(0.f,H.KillK-D/.5f);
 H.HurtK=FMath::Max(0.f,H.HurtK-D/.7f);
 H.GotK=FMath::Max(0.f,H.GotK-D/1.6f);
 H.Pulse=FMath::Max(0.f,H.Pulse-D/.5f);
 for(float& Mark:H.HurtAt)Mark=FMath::Max(0.f,Mark-D/1.4f);
 const float Low=Round.Phase==EPhase::Dead?0.f:float(FMath::Clamp(1.-Round.Health/34.,0.,1.));
 H.LowK+=(Low-H.LowK)*FMath::Min(1.f,D*4.f);
 // the card
 if(Was!=H.Phase)H.CardT=0;
 H.CardT+=D;
 if(Round.Phase==EPhase::Banner)
 {
  H.Card=FString::Printf(TEXT("WAVE %d"),Round.Wave);
  bool bPale=false,bCrab=false,bTall=false,bNordic=false,bCosmic=false;
  for(int32 I=0;I<WaveSize(Round.Wave);++I){const EKind K=KindOf(Round.Wave,I);bPale|=K==EKind::Pale;bCrab|=K==EKind::Crab;bTall|=K==EKind::Tall;bNordic|=K==EKind::Nordic;bCosmic|=K==EKind::Cosmic;}
  FString Who=FString::Printf(TEXT("%d CONTACTS   /   %s"),WaveSize(Round.Wave),*FString(WeatherName(WeatherOf(Round.Wave))).ToUpper());
  if(bTall)Who+=TEXT("   /   TALL ONE AMONG THEM");
  else if(bCosmic)Who+=TEXT("   /   A LIGHT AMONG THEM");
  else if(bNordic)Who+=TEXT("   /   THE FAIR ONES COME TOGETHER");
  else if(bCrab)Who+=TEXT("   /   CRAWLERS AMONG THEM");
  else if(bPale)Who+=TEXT("   /   PALE ONES AMONG THEM");
  H.CardSub=Round.Wave>1?FString::Printf(TEXT("WAVE %d CLEARED   /   %s"),Round.Wave-1,*Who):Who;
  H.CardK=float(FMath::Clamp(FMath::Min(double(H.CardT)/.25,Round.Wait/.5),0.,1.));
 }
 else if(Round.Phase==EPhase::Dead)
 {
  H.Card=TEXT("YOU WENT DOWN");
  H.CardSub=FString::Printf(TEXT("WAVE %d   /   SCORE %d   /   %d DOWN   /   BEST STREAK %d"),Round.Wave,Round.Score,Round.Kills,Round.BestStreak);
  if(Extras)H.CardSub+=Extras->CardTail(); // INVASION-EXTRAS: the place on the arena's list
  H.CardK=FMath::Clamp(H.CardT/.4f,0.f,1.f);
  if(Taken&&Taken->Holding()){H.CardT=0;H.CardK=0;} // (INVASION-ABDUCTION: not while taken)
  H.DeadLeft=float(Round.Wait);
 }
 else H.CardK=FMath::Max(0.f,H.CardK-D/.3f);
 // the crate
 H.bCrate=Fx&&Fx->bCrateOut&&Round.bCrate;
 if(H.bCrate)if(const AS47Walker* W=Shooter.Get())
 {
  const FVector2D To(Fx->CrateAt.X-W->Pos.X,Fx->CrateAt.Z-W->Pos.Z),Ahead(-FMath::Sin(W->Yaw),-FMath::Cos(W->Yaw)),Right(FMath::Cos(W->Yaw),-FMath::Sin(W->Yaw));
  H.CrateM=float(To.Size());
  H.CrateDeg=float(FMath::RadiansToDegrees(FMath::Atan2(FVector2D::DotProduct(To,Right),FVector2D::DotProduct(To,Ahead))));
 }
}

// ---------- each frame ----------

void FS47DevWaves::Step(double Dt)
{
 using namespace S47DevWaves;
 StepPathing(FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.1):0.); // INVASION-PATH-20261124, ALIEN-PATH-20261124: this frame's grid, for INVASION's and Freeform's alike
 StepAuto(Dt);
 StepPlayTest(Dt); // ALIEN-INPLAY-20261120: -S47AlienInPlayTest
 if(!Running()&&!bWatching)StepPlayGate(Dt); // ALIEN-INPLAY-20261120: the gate of a normal night (an encounter, once out, steps below)
 if(bWatching&&!Running()){StepWatch(Dt);return;}
 if(!Running())return;
 const FString Off=WhyOff();
 if(!Off.IsEmpty()){Stop(*Off);return;}
 // A menu or a panel holds it, as it holds the night.
 if(M->bPausedByMenu||M->ModalOpen()||!FMath::IsFinite(Dt)||Dt<=0)return;
 const double D=FMath::Min(Dt,.1);
 Age+=D;
 const EPhase Was=Round.Phase;
 // The card of a round lost has been up its time: a new round, from wave 1 (F10's stop line ends the shooter).
 // INVASION-ABDUCTION: at no health the player is taken first; the card waits for it, and the world round them goes slow
 const bool bTaking=Taken&&Taken->Step(D,Round.Phase==EPhase::Dead,Shooter.Get());
 if(!bTaking&&Round.Step(D)){Restart();return;}
 const double Slow=Taken?D*Taken->TimeK():D;
 if(Was==EPhase::Banner&&Round.Phase==EPhase::Fight)
 {
  FightAge=0;
  if(Stage)Stage->WaveBegins(Round.Wave);
  if(Fx)Fx->Snd(TEXT("wave_sting"),FS47Sound{.Gain=.75f,.Rate=.9f},TEXT("switch"));
 }
 if(Round.Phase==EPhase::Fight)FightAge+=D;
 AS47Walker* W=Shooter.Get();
 StepBot(D);
 // The trigger and the reload, read straight off the mouse, the keyboard and the pad (no rows in the key table: they mean
 // something only here). The sights are the game's own closer look (right mouse), which the gun follows.
 bool bHeld=false,bReloadKey=false;
 if(Round.Phase!=EPhase::Dead&&W->IsActive())if(const APlayerController* PC=Cast<APlayerController>(W->GetController()))
 {
  bReloadKey=PC->WasInputKeyJustPressed(EKeys::R)||S47Gamepad::Pressed(EKeys::Gamepad_FaceButton_Left);
  bHeld=PC->IsInputKeyDown(EKeys::LeftMouseButton)||S47Gamepad::Down(EKeys::Gamepad_RightTrigger);
  StepSwitch(PC);
 }
 if(Fx&&Fx->bBot&&Round.Phase!=EPhase::Dead){bHeld|=Fx->bBotFire;bReloadKey|=Fx->bBotReload;}
 const bool bPulled=bHeld&&!bTriggerWas;
 bTriggerWas=bHeld;
 if(Fx)Fx->bTrigger=bHeld;
 if(bReloadKey)Reload();
 if(bHeld)Fire(bPulled);
 Spread.Step(D);
 StepReload(D);
 // The wave comes out one at a time, never more at once than the wave allows.
 SpawnWait-=D;
 if(Round.MaySpawn()&&SpawnWait<=0&&!S47AlienPath::TestFlag()) // (-S47InvasionPathTest: only its own are out)
 {
  if(Spawn()){Round.Spawned();SpawnWait=WaveGap(Round.Wave);SpawnDry=0;}
  else
  {
   SpawnWait=.5;SpawnDry+=.5;
   if(SpawnDry>20&&Round.Out==0){Stop(TEXT("no body or free ground here"));return;}
  }
 }
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B->bOut)StepBody(*B,Slow);
#if ENABLE_DRAW_DEBUG
 // -S47AlienAIDebug: the arena's doors (green across the opening, the before and after points) and its rooms' names
 if(S47AlienAI::DebugOn()&&Nav&&W)if(UWorld* World=M->Web->GetWorld())
 {
  const double Y=W->FloorY+.1;
  for(const S47AlienAI::FPortal& P:Nav->Portals)
  {
   const FVector2D Across(-P.Through.Y,P.Through.X);
   DrawDebugLine(World,S47Three::ToUE(FVector(P.Mid.X-Across.X*P.Half,Y,P.Mid.Y-Across.Y*P.Half)),S47Three::ToUE(FVector(P.Mid.X+Across.X*P.Half,Y,P.Mid.Y+Across.Y*P.Half)),FColor(80,255,120),false,0.f,0,5.f);
   for(const int32 Side:{P.A,P.B})DrawDebugSphere(World,S47Three::ToUE(FVector(S47AlienAI::PortalPoint(P,Side,false).X,Y,S47AlienAI::PortalPoint(P,Side,false).Y)),12.f,4,FColor(80,200,255),false,0.f);
   DrawDebugString(World,S47Three::ToUE(FVector(P.Mid.X,Y+2.3,P.Mid.Y)),FString::Printf(TEXT("door %s: %s / %s"),*P.Id,P.A>=0?*Nav->Rooms[P.A].Id:TEXT("out"),P.B>=0?*Nav->Rooms[P.B].Id:TEXT("out")),nullptr,FColor(80,255,120),0.f,true,.9f);
  }
 }
#endif
 if(Stage&&W)
 {
  const double Size=double(FMath::Max(1,WaveSize(Round.Wave)));
  Stage->Step(D,Round.Wave,Round.Phase,Round.Wait,FMath::Clamp(1.-double(Round.Left())/Size,0.,1.),FVector(W->Pos.X,W->FloorY,W->Pos.Z));
 }
 // INVASION-EXTRAS-20261116: the craft, the post, the radio, the flash, the lightning, slow motion; what a flash or a strike holds
 if(Extras)Extras->HoldCard(Taken&&Taken->Holding()); // INVASION-R3: the taking first, then the card with the list and the letters
 if(Extras&&W){Extras->Step(D,Round);for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B->bOut&&B->Fall<0&&B->Arrive<=0)B->Stagger=FMath::Max(B->Stagger,Extras->DazeAt(B->At,HeightOf(B->Kind)));}
 StepCrate(D);
 StepSound(D);
 PoseGun(D);
 if(Fx)if(USceneComponent* GunH=Fx->Holder.Get())GunH->SetHiddenInGame(Taken&&Taken->Busy(),true);
 if(Fx)Fx->Step(Slow);
 WriteHud(D);
 StepPictures(D);
}

// ---------- the rules, held by -S47SelfTest ----------

bool FS47DevWaves::SelfTest(TArray<FString>& Lines)
{
 using namespace S47DevWaves;
 bool bOk=true;
 const auto Check=[&](bool bGood,const FString& What){Lines.Add(FString::Printf(TEXT("%s devWaves: %s"),bGood?TEXT("ok"):TEXT("FAIL"),*What));bOk&=bGood;};
 bOk&=S47AlienAI::SelfTest(Lines);
 bOk&=S47AlienPath::SelfTest(Lines); // INVASION-PATH-20261124: the grid, the way, the step, held, the audit ("invasionPath:")
 bOk&=FS47ThreatNavigation::SelfTest(Lines); // PLAY-31-19 (s47.alien.RampFoot): the Roswell graph and SegmentClear ("threat navigation:"; held by the Horror test until STORY-OUT 13)
 bOk&=S47AlienInPlay::SelfTest(Lines); // ALIEN-INPLAY-20261120: the gate, one a night, never seen at spawn, nights 1 to 4 unchanged
 bOk&=FS47InvasionStage::SelfTest(Lines);
 bOk&=S47InvasionHud::SelfTest(Lines); // INVASION-HUD-20261116: the screen's zones, its font, the field camera's words hidden
 bOk&=FS47InvasionTaken::SelfTest(Lines);
 bOk&=FS47InvasionExtras::SelfTest(Lines);
 bOk&=FS47InvasionVoices::SelfTest(Lines);
 // MENU-CLICK-20261116 (Tom: mouse clicks dead on the title): the shooter's HUD lies over the whole viewport and must never take
 // the pointer; only a hit-test-invisible overlay lets the clicks through to the menus under it
 if(FSlateApplication::IsInitialized())
 {
  const TSharedRef<S47DevWavesLocal::SS47DevWavesHud> H=SNew(S47DevWavesLocal::SS47DevWavesHud).Source(MakeShared<FS47DevWaveHud>());
  Check(!H->GetVisibility().IsHitTestVisible(),TEXT("the shooter's HUD over the viewport takes no clicks (HitTestInvisible)"));
 }
 {
  // INVASION-20261116: the kinds, the guns, the arenas, the look
  bool bNordic=false,bCosmic=false,bThree=false,bEarly=true;
  for(int32 I=0;I<WaveSize(3);++I){bNordic|=KindOf(3,I)==EKind::Nordic;bCosmic|=KindOf(3,I)==EKind::Cosmic;}
  for(int32 I=0;I+2<WaveSize(2);++I)bThree|=KindOf(2,I)==EKind::Nordic&&KindOf(2,I+1)==EKind::Nordic&&KindOf(2,I+2)==EKind::Nordic;
  for(int32 I=0;I<WaveSize(2);++I)bEarly&=KindOf(2,I)!=EKind::Cosmic&&KindOf(2,I)!=EKind::Tall;
  Check(bNordic&&bCosmic&&bThree&&bEarly,TEXT("the Nordics come from wave 2, three together; the Cosmic one from wave 3"));
  bool bGuns=Weapon(0).Mesh==nullptr&&Weapon(0).Pellets==1&&Weapon(0).Mag==MagSize&&Weapon(0).Shell==0&&!IsShotgun(0);
  for(int32 I=1;I<NumWeapons;++I)
  {
   const FWeapon& Wp=Weapon(I);
   bGuns&=IsShotgun(I)&&Wp.Mesh!=nullptr&&FString(Wp.Mesh).StartsWith(TEXT("/Game/FPSShotguns_VOL3/Meshes/SM_"))&&FString(Wp.Mesh).Contains(TEXT("_00a."))
    &&Wp.Pellets>=8&&Wp.Pellets<=10&&Wp.Mag>=6&&Wp.Mag<=8&&Wp.Gap>=.5&&Wp.Shell>0&&Wp.Spread>Weapon(0).Spread+3.&&Wp.Kick>=2.
    &&Wp.Reach>0&&Wp.Reach<Range*.3;
  }
  Check(NumWeapons>=3&&NumWeapons<=4&&bGuns,TEXT("the carbine and two or three shotguns: 8 to 10 pellets, a wide cone, a short reach, a hard kick, 6 to 8 shells, a pump"));
  FGun Pump;Pump.Arm(Weapon(1));
  const bool bOne=Pump.Fire(),bAgain=Pump.Fire(),bPumping=Pump.Pumping();
  Pump.Step(Weapon(1).Gap*.5);
  const bool bHalfPump=Pump.Fire();
  Pump.Step(Weapon(1).Gap*.5+.01);
  Check(bOne&&!bAgain&&bPumping&&!bHalfPump&&!Pump.Pumping()&&Pump.Fire()&&Pump.Mag==Weapon(1).Mag-2,TEXT("a shotgun is pumped between shots: no second shot until the pump is home"));
  FGun Shells;Shells.Arm(Weapon(1));
  Shells.Mag=0;Shells.Cool=0;
  const int32 Carried=Shells.Reserve;
  const bool bStart=Shells.StartReload()&&Shells.bRack;
  const bool bFirstIn=!Shells.Step(Weapon(1).Shell+.001)&&Shells.Mag==1&&Shells.Loaded==1;
  const bool bMid=Shells.CanFire();
  Shells.Step(Weapon(1).Shell*.5);
  const bool bShot=Shells.Fire(); // a shot stops the loading
  const bool bStopped=Shells.Reload<=0&&Shells.Mag==0;
  Check(bStart&&bFirstIn&&bMid&&bShot&&bStopped&&Shells.Reserve==Carried-1,TEXT("a shotgun is loaded a shell at a time, and may be fired between shells (which stops the loading)"));
  FGun Empty;Empty.Arm(Weapon(1));
  Empty.Mag=0;
  Empty.StartReload();
  bool bFilled=false;int32 Steps=0;
  for(;Steps<200&&!bFilled;++Steps)bFilled=Empty.Step(.05);
  const double Took=Steps*.05;
  Check(bFilled&&Empty.Mag==Weapon(1).Mag&&Empty.bRacked&&Empty.Pumping()&&Took>=Weapon(1).Shell*Weapon(1).Mag-.06&&Took<=Weapon(1).Shell*Weapon(1).Mag+.06,
   TEXT("from empty: every shell its own time, then the pump is worked before the first shot"));
  FGun Few;Few.Arm(Weapon(2));
  Few.Mag=0;Few.Reserve=2;Few.StartReload();
  const bool bFew=Few.Step(Weapon(2).Shell*3.)&&Few.Mag==2&&Few.Reserve==0;
  FGun Big;Big.Arm(Weapon(2));Big.Mag=1;Big.StartReload();
  const bool bBig=Big.Step(10.)&&Big.Mag==Big.Cap&&!Big.bRacked&&!Big.Pumping();
  Check(bFew&&bBig,TEXT("the loading stops when nothing is carried, a long step loads every shell it covers, and a gun not emptied needs no pump"));
  bool Own[NumWeapons]={true,false,false,false};
  const int32 After1=CrateGun(1,Own),After2=CrateGun(2,Own);
  Own[After2>0?After2:1]=true;
  const int32 After3=CrateGun(3,Own),After4=CrateGun(4,Own);
  if(After3>0)Own[After3]=true;
  const int32 AfterBoss=CrateGun(5,Own);
  bool Missed[NumWeapons]={true,false,false,false};
  const int32 Late=CrateGun(4,Missed);
  bool All[NumWeapons]={true,true,true,true};
  Check(After1==-1&&After2==1&&After3==2&&After4==-1&&WaveDef(5).bBoss&&AfterBoss==3&&Late==1&&CrateGun(10,All)==-1,
   TEXT("the shotguns are found in the crates after waves 2 and 3 and after the boss wave, the first in a later crate if those were missed"));
  Check(CarbineShown(0,false)&&CarbineShown(0,true)&&CarbineShown(1,false)&&!CarbineShown(1,true)&&!CarbineShown(3,true),
   TEXT("a shotgun whose bought mesh is not in this build is held in the carbine's body; the carbine always is"));
  Check(Arenas().Num()>=1&&FString(Arenas()[0].Area)==TEXT("saro")&&(bInvasionUnlocked||S47Unlocks::LockRuleOn())&&!Look().IsEmpty()&&S47Picture::Normalize(TEXT("bodycam"))==TEXT("bodycam"),TEXT("INVASION is fought in the SARO yard (the first arena), open with s47.invasion.Lock=0 (LOOP-R12A: with 1 the title decides), with the Bodycam look unless the title chose another"));
  bool bWeather=true;
  for(int32 Wv=1;Wv<=8;++Wv)bWeather&=WaveDef(Wv).Weather==WeatherOf(Wv)&&WaveDef(Wv).Size==WaveSize(Wv)&&WaveDef(Wv).bUfo;
  Check(bWeather&&WaveDef(1).Music<WaveDef(5).Music,TEXT("each wave as data: its size, weather, the craft between, a harder piece as they go"));
 }
 {
  bool bGrows=true,bCapped=true;
  for(int32 N=1;N<60;++N)
  {
   bGrows&=WaveSize(N+1)>=WaveSize(N)&&WaveSpeed(N+1)>=WaveSpeed(N)&&WaveAtOnce(N+1)>=WaveAtOnce(N)&&WaveGap(N+1)<=WaveGap(N);
   bCapped&=WaveSize(N)<=MostInWave&&WaveAtOnce(N)<=MostAtOnce&&WaveSpeed(N)<=4.2&&WaveGap(N)>=.45;
  }
  Check(bGrows&&WaveSize(2)>WaveSize(1)&&WaveSpeed(2)>WaveSpeed(1),FString::Printf(TEXT("each wave is at least as big and as fast as the one before (wave 1: %d at %.2f m/s, wave 5: %d at %.2f m/s)"),WaveSize(1),WaveSpeed(1),WaveSize(5),WaveSpeed(5)));
  Check(bCapped&&WaveSize(0)==WaveSize(1)&&WaveSize(-3)==WaveSize(1),TEXT("size, speed and how many at once stop at their caps; a wave below 1 is wave 1"));
  Check(WaveSpeed(1)*PaceOf(EKind::Crab)<3.04&&WaveSpeed(1)*PaceOf(EKind::Small)*(1.+S47DevWavesLocal::PaceSpread)*S47DevWavesLocal::LungeTimes<3.04,
   TEXT("in wave 1 even the fastest kind, at its quickest and lunging, is slower than the player's run"));
 }
 {
  bool bSmall=true,bPale=false,bCrab=false,bTall=false;
  for(int32 I=0;I<WaveSize(1);++I)bSmall&=KindOf(1,I)==EKind::Small;
  for(int32 I=0;I<WaveSize(4);++I){const EKind K=KindOf(4,I);bPale|=K==EKind::Pale;bCrab|=K==EKind::Crab;bTall|=K==EKind::Tall;}
  Check(bSmall&&bPale&&bCrab&&bTall,TEXT("wave 1 is small Roswells only; by wave 4 the Pale One, the crab and the Tall One come too"));
  Check(HealthOf(EKind::Tall)>HealthOf(EKind::Pale)&&HealthOf(EKind::Pale)>HealthOf(EKind::Small)&&ScoreOf(EKind::Tall)>ScoreOf(EKind::Small),TEXT("the bigger the body, the more shots it takes and the more it scores"));
  Check(HeadShot(EKind::Pale,1.9)&&!HeadShot(EKind::Pale,1.2)&&!HeadShot(EKind::Crab,.9)&&ShotDamage(true)==2*ShotDamage(false),TEXT("a round in the head counts double; the crab on all fours has no such place"));
  Check(FlankOf(0)==0&&FlankOf(1)>0&&FlankOf(2)<0&&FlankOf(3)==0&&FlankOf(-1)<0,TEXT("of every three that come, one comes straight on, one round the left and one round the right"));
 }
 {
  FGun G;
  int32 Shots=0;
  for(int32 I=0;I<400&&G.Mag>0;++I){if(G.Fire())++Shots;G.Step(ShotGap);}
  Check(Shots==MagSize&&G.Mag==0&&!G.Fire(),FString::Printf(TEXT("a magazine is %d shots, and an empty gun does not fire"),MagSize));
  FGun Quick;
  const bool bFirst=Quick.Fire(),bAtOnce=Quick.Fire();
  Quick.Step(ShotGap*.5);
  const bool bHalf=Quick.Fire();
  Quick.Step(ShotGap*.5);
  Check(bFirst&&!bAtOnce&&!bHalf&&Quick.Fire(),TEXT("a shot waits out the gap after the one before"));
  FGun Full;
  Check(!Full.StartReload(),TEXT("a full magazine is not changed"));
  const bool bBegan=G.StartReload(),bTwice=G.StartReload();
  const bool bEarly=G.Step(ReloadSeconds*.5);
  const bool bDuring=G.Fire();
  const double Half=G.ReloadFrac();
  const bool bDone=G.Step(ReloadSeconds*.5+.001);
  Check(bBegan&&!bTwice&&!bEarly&&!bDuring&&bDone&&G.Mag==MagSize&&G.Reserve==StartReserve-MagSize&&Half>.45&&Half<.55&&G.ReloadFrac()==0&&G.Fire(),
   TEXT("a reload takes its time, nothing fires during it, and the magazine is filled from what is carried"));
  FGun Last;
  Last.Mag=0;Last.Reserve=7;
  const bool bLast=Last.StartReload();
  Last.Step(ReloadSeconds+.01);
  FGun None;
  None.Mag=3;None.Reserve=0;
  Check(bLast&&Last.Mag==7&&Last.Reserve==0&&!None.StartReload(),TEXT("the last rounds carried make a short magazine; with nothing carried there is no reload"));
  None.Supply();
  FGun Rich;
  Rich.Reserve=MostReserve-5;
  Rich.Supply();
  Check(None.Reserve==CrateAmmo&&Rich.Reserve==MostReserve,TEXT("a crate gives rounds to carry, never more than can be carried"));
  bool bOrder=true;
  for(int32 I=1;I<int32(EBeat::Num);++I)bOrder&=BeatAt(EBeat(I))>BeatAt(EBeat(I-1));
  Check(bOrder&&BeatOf(0)==EBeat::Lower&&BeatOf(.2)==EBeat::MagOut&&BeatOf(.6)==EBeat::MagIn&&BeatOf(.8)==EBeat::BoltBack&&BeatOf(.9)==EBeat::BoltHome&&BeatOf(.99)==EBeat::Raise&&BeatAt(EBeat::Raise)<1,
   TEXT("the reload goes in its beats: lowered, magazine out, magazine in, bolt back, bolt home, raised, all before it is done"));
 }
 {
  FSpread S;
  const double HipStill=S.Deg(0,0),AdsStill=S.Deg(1,0),HipWalk=S.Deg(0,1);
  for(int32 I=0;I<60;++I)S.Shot(0);
  const double HipHot=S.Deg(0,0);
  S.Step(.05);
  const double Held=S.Deg(0,0);
  for(int32 I=0;I<120;++I)S.Step(1/60.);
  Check(AdsStill<HipStill*.2&&HipWalk>HipStill&&HipHot>HipStill+2&&HipHot<HipStill+3.3&&Held==HipHot&&FMath::IsNearlyEqual(S.Deg(0,0),HipStill,1e-9),
   FString::Printf(TEXT("the shots go wider from the hip than down the sights, wider walking, wider with fire up to a cap, and narrow again when the fire stops (%.2f, %.2f, %.2f degrees)"),AdsStill,HipStill,HipHot));
  FSpring K;
  K.Kick(3.,13.);
  double Peak=0,Back=0;
  for(int32 I=0;I<240;++I){K.Step(1/120.,13.,.62);Peak=FMath::Max(Peak,K.X);Back=FMath::Min(Back,K.X);}
  Check(Peak>1.8&&Peak<4.2&&Back>-1.&&FMath::Abs(K.X)<.01&&FMath::Abs(K.V)<.5,FString::Printf(TEXT("a kick throws the gun about as far as it says and it comes back to rest (asked 3.0, went %.2f)"),Peak));
  FSpring Slow;
  Slow.Kick(1.,5.);
  Slow.Step(10.,5.,.5);
  Check(FMath::IsFinite(Slow.X)&&FMath::Abs(Slow.X)<1.5,TEXT("one very long frame does not throw a spring away"));
 }
 {
  Check(Hurt(100,12)==88&&Hurt(5,12)==0&&Hurt(40,-9)==40&&Hurt(0,12)==0,TEXT("a touch takes its damage, never below nothing, and nothing heals by a negative one"));
  FRound R;
  R.Begin();
  const bool bWaits=R.Phase==EPhase::Banner&&!R.MaySpawn();
  R.Step(BannerSeconds+.01);
  bool bFight=R.Phase==EPhase::Fight&&R.MaySpawn()&&R.Left()==WaveSize(1);
  int32 Most=0;
  while(R.MaySpawn()){R.Spawned();Most=FMath::Max(Most,R.Out);}
  bFight&=Most==WaveAtOnce(1)&&!R.MaySpawn();
  Check(bWaits&&bFight,TEXT("a round begins with a banner, then wave 1 comes out, never more at once than the wave allows"));
  for(int32 I=0;I<3;++I)R.Touched();
  const int32 Before=R.Health;
  int32 Guard=0,Want=0,Nth=0;
  while(R.Wave==1&&Guard++<200){if(R.Out==0)R.Spawned();Want+=ScoreOf(EKind::Small)*StreakTimes(Nth++);R.Killed(EKind::Small);}
  Check(R.Wave==2&&R.Phase==EPhase::Banner&&R.Kills==WaveSize(1)&&R.ToCome==WaveSize(2)&&R.Out==0&&R.Health==FMath::Min(StartHealth,Before+WaveHeal)&&R.Score==Want&&R.bCrate&&R.Streak==WaveSize(1),
   TEXT("the last one of a wave down: the next wave is announced, a little health comes back, a crate is marked, and the score counts each kill by the streak"));
  const int32 AtBanner=R.Health;
  R.Touched();
  Check(R.Health==AtBanner,TEXT("nothing hurts during the banner between waves"));
  const bool bTook=R.TakeCrate(),bAgain=R.TakeCrate();
  Check(bTook&&!bAgain&&R.Health==FMath::Min(StartHealth,AtBanner+CrateHeal)&&!R.bCrate,TEXT("the crate is taken once, and gives health back"));
  Check(StreakTimes(0)==1&&StreakTimes(2)==1&&StreakTimes(3)==2&&StreakTimes(11)==4&&StreakTimes(99)==5&&StreakTimes(-4)==1,TEXT("every three kills in a row is one more times the score, to five"));
  R.Step(FMath::Max(StreakGap,BannerSeconds)+.01); // past the streak and the banner between waves (INVASION: 7 s, for the weather and the craft)
  const bool bCold=R.Streak==0;
  FRound Hot;
  Hot.Begin();Hot.Step(BannerSeconds+.01);Hot.Spawned();Hot.Spawned();
  const int32 Body=Hot.Killed(EKind::Pale),Head=Hot.Killed(EKind::Pale,true);
  const bool bRan=Hot.Streak==2;
  Hot.Spawned();Hot.Touched();
  Check(bCold&&Body==ScoreOf(EKind::Pale)&&Head==ScoreOf(EKind::Pale)*3/2&&Hot.Heads==1&&bRan&&Hot.Streak==0&&Hot.BestStreak==2,TEXT("a streak ends when too long passes or the player is touched; a kill by the head scores half as much again"));
  int32 Touches=0;
  while(R.Phase==EPhase::Fight&&Touches<100){R.Touched();++Touches;}
  const bool bCard=R.Phase==EPhase::Dead&&R.Health==0&&!R.Step(CardSeconds*.5)&&!R.TakeCrate();
  Check(bCard&&R.Step(CardSeconds*.5+.01)&&R.Wave==2,TEXT("at no health the round is over: the card says the wave reached and stays its time, then a new round begins"));
  FRound L;
  L.Begin();L.Step(BannerSeconds+.01);L.Spawned();
  const int32 Was=L.Left();
  L.Lost();
  Check(L.Left()==Was&&L.Out==0&&L.Kills==0,TEXT("a body that went with its world is not a kill: it comes again"));
 }
 {
  // The trigger held for ten seconds at sixty frames a second: the muzzle's light, in any one second.
  FGun G;
  TArray<double> Flashes;
  double Last=-10;
  int32 CalmFlashes=0,Fired=0;
  for(int32 Frame=0;Frame<600;++Frame)
  {
   const double Now=Frame/60.;
   if(G.Mag<=0)G.Mag=MagSize;
   if(G.Fire())
   {
    ++Fired;
    if(FlashMay(Now,Last,false)){Last=Now;Flashes.Add(Now);}
    if(FlashMay(Now,-10,true))++CalmFlashes;
   }
   G.Step(1/60.);
  }
  int32 Worst=0;
  for(int32 I=0;I<Flashes.Num();++I){int32 N=0;for(int32 K=I;K<Flashes.Num()&&Flashes[K]<Flashes[I]+1.;++K)++N;Worst=FMath::Max(Worst,N);}
  Check(Fired>60&&Flashes.Num()>10&&Worst<=3,FString::Printf(TEXT("the muzzle's light comes at most three times in any second with the trigger held (%d rounds, %d at most)"),Fired,Worst));
  Check(CalmFlashes==0,TEXT("with Calm flashes chosen the muzzle gives no light at all"));
 }
 {
  const FVector Eye(0,1.62,0),North(0,0,-1);
  const double Hit=RayBody(Eye,(FVector(0,.7,-10)-Eye).GetSafeNormal(),FVector(0,0,-10),1.2,.32);
  Check(Hit>9.6&&Hit<10.1,FString::Printf(TEXT("a shot aimed at the chest of a small one ten metres off strikes it (at %.2f m)"),Hit));
  Check(RayBody(Eye,(FVector(.8,.7,-10)-Eye).GetSafeNormal(),FVector(0,0,-10),1.2,.32)<0,TEXT("a shot past its side misses"));
  Check(RayBody(Eye,North,FVector(0,0,-10),1.2,.32)<0,TEXT("a level shot from the eye goes over a small one's head"));
  Check(RayBody(Eye,North,FVector(0,0,10),2.,.4)<0,TEXT("one behind the player is not struck"));
  Check(RayBody(Eye,FVector(0,.05,-1).GetSafeNormal(),FVector(0,0,-10),2.5,.4)>0,TEXT("a shot a little high still strikes a tall one"));
 }
 {
  // What is given back is what was kept, whatever happened in between.
  FStand Kept;
  Kept.Pos=FVector(-3.25,0,-29);Kept.FloorY=.4;Kept.Yaw=1.1;Kept.Pitch=-.2;Kept.bCrouch=true;
  FStand Cur=Kept;
  Cur.Pos=FVector(7,0,19);Cur.FloorY=0;Cur.Yaw=UE_DOUBLE_PI;Cur.Pitch=.5;Cur.bCrouch=false;
  const bool bMoved=!(Cur==Kept);
  Cur=Kept;
  Check(bMoved&&Cur==Kept&&Cur.Pos==FVector(-3.25,0,-29)&&Cur.bCrouch,TEXT("stopping gives back the place, the floor, the look and the crouch the player had"));
  FRound Fresh;
  Check(Fresh.Phase==EPhase::Off&&!Fresh.MaySpawn()&&!Fresh.TakeCrate(),TEXT("a round not begun is off: nothing comes out, and nothing is held"));
 } {
  // INVASION-R2: SARO's rooms and doors as the export and the east wing give them (the walks across the five doorways, the wing's
  // walls with their gaps): every door joins its two sides, and the way from the yard to the garage and to the records room is found
  using namespace S47AlienAI;
  FS47InvasionNav N;N.Area=TEXT("saro");
  N.Rooms.Add({FBox2D(FVector2D(-5.75,-4.22),FVector2D(5.75,4.22)),TEXT("control room")});
  N.Rooms.Add({FBox2D(FVector2D(-5.75,5.05),FVector2D(1.75,6.35)),TEXT("corridor")});
  N.Rooms.Add({FBox2D(FVector2D(-5.75,7.05),FVector2D(-1.25,10.25)),TEXT("records")});
  N.Rooms.Add({FBox2D(FVector2D(12.8,-5.8),FVector2D(19,.8)),TEXT("lab")});
  for(int32 I=0;I<4;++I)N.Rooms.Add({FS47EastWing::Room(I),FString::Printf(TEXT("wing%d"),I)});
  const struct{const TCHAR* Id;double X0,X1,Z0,Z1;}Doors[]={{TEXT("eastDoor"),5,7.1,1.12,2.08},{TEXT("southDoor"),-2.88,-1.92,3.6,5.8},{TEXT("labDoor"),12,13.6,-1.7,-.7},{TEXT("exitDoor"),-6.9,-5,5.25,6.15},{TEXT("recordsDoor"),-4.38,-3.42,5.6,7.7}};
  for(const auto& D:Doors)
  {
   FPortal P;P.Id=D.Id;P.Mid=FVector2D((D.X0+D.X1)*.5,(D.Z0+D.Z1)*.5);
   const bool bX=D.X1-D.X0>=D.Z1-D.Z0;P.Through=bX?FVector2D(1,0):FVector2D(0,1);P.Half=(bX?D.Z1-D.Z0:D.X1-D.X0)*.5;N.Portals.Add(P);
  }
  // the east wing's walls (S47EastWing::Walls, its native doors present)
  const double X0=20.6,X1=38.6,Z0=-5.5,Z1=5.5,T=.25,LabX=26.,GarageX=31.6,StoreZ=.5;
  TArray<FS47Rect> Walls;
  const auto R=[&Walls](double A,double B,double C,double D,const TCHAR* Id){FS47Rect W;W.MinX=A;W.MaxX=B;W.MinZ=C;W.MaxZ=D;W.Id=Id;Walls.Add(W);};
  R(X0,21.3,Z1-T,Z1,TEXT("s0"));R(22.4,33.2,Z1-T,Z1,TEXT("s1"));R(37.6,X1,Z1-T,Z1,TEXT("s2"));R(X0,X1,Z0,Z0+T,TEXT("n"));R(X0,X0+T,Z0,Z1,TEXT("w"));
  R(X1-T,X1,Z0,1.2,TEXT("e0"));R(X1-T,X1,2.3,Z1,TEXT("e1"));
  R(LabX-.08,LabX+.08,Z0,2.4,TEXT("lab0"));R(LabX-.08,LabX+.08,3.4,Z1,TEXT("lab1"));
  R(GarageX-.08,GarageX+.08,Z0,-3.,TEXT("g0"));R(GarageX-.08,GarageX+.08,-2.,2.9,TEXT("g1"));R(GarageX-.08,GarageX+.08,3.9,Z1,TEXT("g2"));
  R(LabX,28.3,StoreZ-.08,StoreZ+.08,TEXT("st0"));R(29.3,GarageX,StoreZ-.08,StoreZ+.08,TEXT("st1"));
  TArray<FPortal> Found;S47DevWavesNav::Gaps(Walls,Found);
  N.Portals.Append(Found);
  LinkPortals(N.Portals,N.Rooms);
  int32 Joined=0;for(const FPortal& P:N.Portals)Joined+=P.A!=P.B;
  TArray<int32> ToGarage,ToRecords,GarageToLab;
  const bool bGarage=Route(N.Portals,-1,7,ToGarage),bRecords=Route(N.Portals,-1,2,ToRecords),bInside=Route(N.Portals,7,4,GarageToLab);
  Check(N.Portals.Num()==12&&Joined==12,FString::Printf(TEXT("SARO's doors: the station's five and the east wing's seven openings each join two sides (%d found, %d joined)"),N.Portals.Num(),Joined));
  Check(bGarage&&ToGarage.Num()==1&&bRecords&&ToRecords.Num()==2&&N.Portals[ToRecords[0]].Id==TEXT("exitDoor")&&N.Portals[ToRecords[1]].Id==TEXT("recordsDoor")&&bInside&&GarageToLab.Num()==2,
   TEXT("the way from the yard into the garage is one door; to the records room, in at the visitor entrance and through the records door; garage to wing lab, two inner doors"));
  // and none comes out in the garage or the control room, the yard is open
  Check(S47DevWavesNav::Indoors(&N,nullptr,FVector(35,0,0),nullptr)&&S47DevWavesNav::Indoors(&N,nullptr,FVector(0,0,0),nullptr)&&!S47DevWavesNav::Indoors(&N,nullptr,FVector(7,0,19),nullptr),
   TEXT("a spot in the garage or the control room is indoors (none comes out there); the yard is not"));
 }

 return bOk;
}
