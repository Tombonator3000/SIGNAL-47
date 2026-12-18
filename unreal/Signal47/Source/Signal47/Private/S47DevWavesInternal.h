#pragma once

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
#include "S47CasesWard.h"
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

DECLARE_LOG_CATEGORY_EXTERN(LogS47DevWaves, Log, All);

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
	inline const TCHAR* const HoldName = TEXT("devwaves");
	inline const TCHAR* const MenuGroup = TEXT("INVASION (wave shooter)");
	inline const TCHAR* const AssetRoot = TEXT("/Game/Signal47/Dev/Waves/");
	inline constexpr double YardX = 7, YardZ = 19;
	inline constexpr double FallSeconds = .5, LieSeconds = .35, GoneSeconds = .95, ArriveSeconds = .9;
	inline constexpr int32 MostBodies = 14;
	inline constexpr double PaceSpread = .12, LungeTimes = 1.12;
	inline const FVector MuzzleAt(66., 0., -5.5), PortAt(9.5, 2.4, -4.1), LampAt(48.4, 0., -9.9), MagPivot(12.2, 0., -9.2);

	FS47DevWaves*& Live();
	FS47DevWaves*& PlayLive();
	inline double Rnd() { return double(FMath::FRand()); }
	inline double Rnd(double A, double B) { return A + (B - A) * double(FMath::FRand()); }
	bool PlayFlag();
	struct FAutoWait { bool bDone = false; double Waited = 0, Told = 0; };
	FAutoWait& AutoWait();
	bool AutoFlag();
	bool NobodyPlays();
	const TCHAR* KindName(S47DevWaves::EKind K);
	const S47DevWaves::FArena& ArenaAt(int32 I);
	enum class ESurf : uint8 { Dirt, Metal, Stone };
	ESurf SurfOf(const FHitResult& Hit);
	bool& Asked();
	int32& Speaking();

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

 struct FGrip { FVector At; FRotator Rot; double Scale; };
 inline const FGrip Grips[S47DevWaves::NumWeapons]={
  {FVector::ZeroVector,FRotator::ZeroRotator,1.},     // the carbine: its own parts, not moved
  {FVector(2.,0.,-.5),FRotator(0.,0.,0.),1.},         // 3DEM 12G PUMP (estimated)
  {FVector(0.,0.,-.8),FRotator(0.,0.,0.),1.},         // P12 AWS PUMP (estimated)
  {FVector(1.,0.,-.6),FRotator(0.,0.,0.),.97},        // PERUN 12G PUMP (estimated)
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

namespace S47DevWavesNav
{
	void HoldDoors(US47Main* M, FS47InvasionNav& N, bool bHold);
	void Gaps(const TArray<FS47Rect>& Walls, TArray<S47AlienAI::FPortal>& Out);
	void Build(US47Main* M, FS47InvasionNav& N);
	bool Indoors(const FS47InvasionNav* N, UWorld* World, const FVector& At, const AActor* Ignore = nullptr);
}
