#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Mission.h"
class US47Main;
class FS47Missions;
struct FS47PaleBody;

// FARM-HORROR-20261116 (Tom, 16. november, d76 med -S47FarmV2: «Det skal være aktivitet der. Skal ikke få direkte kontakt, men bare
// skremme»; ja til alle sju forslagene). The Alderete place at night, on the mission frame (S47Mission.h) as its own small mission
// ("farm", saved beside Alderete's in the Director's "missions"). Each scene once a visit (a visit: on the place after being away from
// it; the frame's night is the visit's number here), never while the player drives, waiting while another dramatic event has the
// Director's place (Alderete's own scenes included). Unease only: a warning first (the walkie crackles and the lamp flickers through
// FS47Omen, at most .5, so the engine never coughs), the way to the truck always open, nothing takes or hurts the player.
//
//  window_up   (V2) looking out through an upper window: a cold light sweeps across the yard below and is gone.
//  barn_door   looking from the house at the barn's doorway: two or three Pale Ones lurk in it; seen for about a second, they hurry off
//              round the west corner and into the dark of the barn.
//  tall        out on the yard a while: the Tall One stands 40 to 48 m off in the dark, only its eyes' glint (S47EyeGlint, which stops
//              at 50 m) shows, and it watches. Walking more than 5 m toward it, or the lamp on it: it turns and is gone out of the light.
//  tall_again  later the same visit, nearer: by the pasture fence or behind the truck. The same rules.
//  barn_in     inside the barn: the animals restless (stand-in sounds), a light pulsing behind the boards, a low hum growing, the
//              bodycam's bleed from it; after about 20 s the barn door slams behind (a stand-in leaf: not locked, a push opens it).
//              While Alderete sends the player to the barn, this counts as the barn's light seen (FS47Missions::BarnInside).
//  house_steps steps on the other floor (V2) or at the far end of the house (v1), where the player is not.
//  radio       a radio clicks on in the kitchen while the player is elsewhere in the house; off when they come in, or by itself.
//  doors       away from the house after being in it: a closed door is opened (never shut or locked); said when they see it.
// Without V2 the house scenes play on v1's ground floor; window_up is V2's only. Stand-ins: the radio (sound at the bench, no set),
// the animals (thuds, a chain and boards, no animal), the barn door's leaf (a plain slab over the opening), the lights (S47StrangeLight
// with own dim tunes, or plain glowing spheres without the rig).
namespace S47FarmWindows
{
 // Road-local centre of the pane, its outward normal (flat), whether it is upstairs, and where it came from.
 struct FWindow { FString Name; FVector Road=FVector::ZeroVector, Out=FVector::ZeroVector; bool bUpper=false; FString From; };
 // The names the V2 windows branch (claude/farm-v2-windows) gives its window points.
 SIGNAL47_API const TArray<FString>& Names();
 // A point registered by the house that builds the window (wins over the rest).
 SIGNAL47_API void Set(const FString& Name,const FVector& Road,const FVector& Out);
 // Registered, else a scene node of that name (Name or "farm.windows.<Name>"), else the build plan's reserve point. False: no V2.
 SIGNAL47_API bool Find(US47Main* M,const FString& Name,FWindow& Out);
 // The build plan's own point (UNREAL_BYGGEPLAN.md plan coordinates).
 SIGNAL47_API bool Reserve(const FString& Name,FWindow& Out);
}

class FS47FarmScares
{
public:
 FS47FarmScares(US47Main* Main,FS47Missions* InOwner);
 ~FS47FarmScares();
 void Begin(const S47J::FObj& Saved);
 void Stop();
 // bOtherBusy: Alderete has a scene under way.
 void Step(double Dt,bool bOtherBusy);
 S47J::FObj Save() const;
 bool HoldsSlot() const;
 // A dramatic scene of these is under way (Alderete waits for it).
 bool Busy() const;
 void EndForRest();
 static const FS47MissionDef& Def();
 const FS47MissionState& State() const{return St;}
 int32 Visit() const{return int32(St.Var(TEXT("visit")));}
 // Inside the barn's walls (road-local, a margin in metres).
 static bool InBarn(const FVector2D& Road,double Margin=0);
 static FVector BarnMid();
 // The doorway's middle outside, on the ground.
 static FVector BarnDoor();
 // The warning's strength and reach (FS47Omen): under the engine's cough.
 static constexpr double WarnSeverity=.5,WarnReach=30,WarnSeconds=3;
 static constexpr double SlamAfter=20,TallNear=40,TallFar=48,TallStep=5;
 // PLAY-1126-07 (Tom 26 Nov: «den høye på gården må synes»; s47.farm.TallSeen 1): it stands 25 to 32 m off, not 40 to 48 (where only
 // its eyes' glint read), and holds TallLampHold seconds in the lamp before it turns and goes.
 static constexpr double TallNearSeen=25,TallFarSeen=32,TallLampHold=1.3;
 static bool TallSeenOn();
 static bool TallKeptFarOn(int32 Night,double Hour); // N-01: 40 to 48 m before night 5 and before 22:00 (s47.farm.TallKeptFar)
 static double TallNearNow(){return TallSeenOn()?TallNearSeen:TallNear;}
 static double TallFarNow(){return TallSeenOn()?TallFarSeen:TallFar;}
 // NIGHT1-VISIBLE-20261204 (blind critic d255: "the tall one stands 28 m off (dark)" three times, unseen without a lamp). s47.farm.ScareReadable 1:
 // the tall one is placed in the yard lamp's pool when it is lit and a spot there fits (out of view, ReadableLampFar at most), and wherever
 // it stands it has a faint cold rim from behind on its own lighting channel and its eyes' glint a few pixels across, so it reads at 28 m
 // in the dark without the flashlight. 0: as before.
 static bool ScareReadableOn();
 static constexpr double ReadableLampFar=42,ReadableEyePx=5,ReadableGlint=4; // (TALL-READABLE2: 3 px and 2.5 were under the game's own seen size)
 // Tests.
 void ResetForTest();
 void TestHold(bool bWant){bHold=bWant;}
 void TestQuick(bool bWant){bQuick=bWant;}
 int32 PalesShown() const;
 bool PalesFled() const{return bFled;}
 bool TallShown() const;
 double TallDistance() const;
 FVector TallAt() const{return TallFeet;}
 FString TallWhere() const{return TallSpot;}
 bool TallLeaving() const{return bTallGoing;}
 double SweepShow() const{return Sweep;}
 double BarnGlow() const{return Pulse;}
 bool DoorShut() const{return bDoorShut;}
 bool DoorSlammed() const{return bSlammed;}
 bool RadioOn() const{return bRadio;}
 int32 StepsHeard() const{return StepsDone;}
 FString DoorFlipped() const{return Flipped;}
 int32 Warned() const{return WarnCount;}
 FString Status() const;
 static bool SelfTest(TArray<FString>& Lines);
private:
 struct FLook;
 TUniquePtr<FLook> Look;
 US47Main* M=nullptr;
 FS47Missions* Owner=nullptr;
 FS47MissionState St;
 bool bOn=false,bHold=false,bQuick=false;
 // this visit, never saved
 bool bOnFarm=false,bWasInHouse=false;
 double InsideFor=0,OutsideFor=0,AwayFor=0,InBarnFor=0,SinceTall=1e9;
 // the scene under way
 double Sweep=0,Pulse=0,SeenFor=0,LeaveFor=0,TallStart=0,DoorK=0,TallLit=0;
 bool bFled=false,bTallGoing=false,bDoorShut=false,bSlammed=false,bRadio=false,bToldA=false,bToldB=false,bToldDoor=false,bCredited=false;
 double ShutFor=0;
 int32 StepsDone=0,WarnCount=0,FlipIndex=-1;
 FString Flipped,TallSpot;
 FVector TallFeet=FVector::ZeroVector,SweepFrom=FVector::ZeroVector,SweepTo=FVector::ZeroVector;
 FVector PaleFeet[3],PaleGoal[3];
 bool bPaleGone[3]={false,false,false};
 double NextSound=0;
 FS47MissionFacts Facts();
 bool RoadPos(FVector2D& Out) const;
 bool Near(const FString& Anchor,double Radius) const;
 bool InHouse() const;
 bool Upstairs() const;
 bool LookingAt(const FVector& Road,double CosLimit,bool bClear) const;
 bool AtUpperWindow(S47FarmWindows::FWindow& Out) const;
 bool FindTall(bool bAgain,FVector& OutRoad,FString& OutWhere) const;
 bool BuildBodies(bool bTall);
 void HideBodies();
 void Readable(bool bShow,const FVector& FeetArea); // NIGHT1-VISIBLE-20261204: the rim and the glint on the tall one
 void StepVisit(double Dt);
 void Begun(const FString& Sc);
 void Ended(const FString& Sc,bool bWhole);
 void Scene(double Dt);
 void Warn(const FString& Sc,const FVector& Road);
 void Toast(const FString& Text,double Secs=5) const;
 void Sfx(const TCHAR* Name,const FVector& Road,float Gain,float Lp,float Rate=1.f,float When=0.f) const;
 void Radio(bool bOnNow);
 void Door(bool bShut,bool bLoud);
 void Build();
 void Draw(double Dt);
};
