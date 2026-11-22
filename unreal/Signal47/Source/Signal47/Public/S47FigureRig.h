#pragma once
#include "CoreMinimal.h"
#include "S47CreatureClips.h"
#include "S47TripoCreature.h"
#include "S47TripoNew.h"

class AS47Web;
class UMaterialInstanceDynamic;
class USceneComponent;
class UStaticMeshComponent;

// RIG-NORDIC-COSMIC-20261122 (Docs/Design/Freeform/TOLV_TYPER_STATUS_20261122.md, types 5 and 6). Tom's Nordic and Cosmic one on their
// own rig and clips in Freeform (S47KindBody::Nordic, Cosmic: Tools/triponpcs run_pale_one.py prepare|import nordic|cosmic, under
// /Game/Licensed/TripoNew/Animated), wherever the happenings draw them as a figure: the props glimpse_nordic and glimpse_cosmic, so the
// cairn's man (E), the one who shines at the playa (H), the figure on the rise, the figure on foot, the figure in the beam, the far sign
// and the road's crossing. The same way as the other rigged bodies: FS47TripoCreature with its FS47ClipBank, played by FS47ClipMotion.
//
// The static body stays the prop's own part, posed and shown by the happenings as before, but undrawn (as the Roswell glimpse's
// silhouette under its body, S47Glimpses): every sight point, the photograph's box, the far beam's aim and the scenario tests read it as
// before. The rig is its child, at its feet, and shows and hides with it, so a figure that blinks away when looked at long still does.
// What it plays (the animation rule: real clips where they exist, code where not):
//   standing   its idle (A_Nordic_idle, A_Cosmic_idle), the head turned to the player and a little up or down
//   turning    no turn clip exists: the body comes round in code toward where the prop is turned (the scenario turns it to the player),
//              the head first; the clips' feet step as the body turns (FS47ClipMotion's standing feet)
//   moving     only where it moves while seen (today the road's crossing): its walk, or its run when faster (A_*_walk, A_*_run).
//              Anywhere else it moves only unseen, and a move of more than 1.5 m is a cut: it stands there already turned.
// Not used: look_around, relax, afraid, greet (the Nordic), climb and jump_down (the Cosmic): no scenario asks for them yet.
// The Cosmic one keeps its own light: the stars (S47TripoNew::AddCosmicGlowSkinned) children of its pelvis bone, its body's glow
// through its own material's EmissiveFactor (the overlay's material is not made for a skin). A scenario's pale (FS47Happenings::
// PropSheen, the cairn's moonlight) goes the same way, onto the skin's EmissiveFactor; its far beam lights the rig on channel 1.
// Fallback: without the skin, a clip to stand in or to walk, or a light on its skin, no rig is made and the static body is drawn as
// before (one line in the log). s47.alien.RigNordicCosmic 0: the static look, from the next time a figure comes into view.
// Nothing is saved: old saves load as before.
namespace S47FigureRig
{
 // s47.alien.RigNordicCosmic (default 1).
 SIGNAL47_API bool On();
 // The skin for a prop's kind: glimpse_nordic and glimpse_cosmic; null for any other.
 SIGNAL47_API const TCHAR* SkinFor(const FString& Kind);
 // The clip prefix for that kind (S47KindBody::NordicClips, CosmicClips); null for any other.
 SIGNAL47_API const TCHAR* ClipsFor(const FString& Kind);
 // A clip of Tom's for a body, by its name as imported (A_<Body>_<Name>) and what the clip bank plays it as; bUsed: played here.
 struct FClipUse { ES47Clip Clip; const TCHAR* Name; bool bUsed; };
 SIGNAL47_API const TArray<FClipUse>& ClipsOf(const FString& Kind);
 // The clip asset's object path for a kind's clip: <prefix><name>.<base of prefix><name>, as FS47ClipBank::For builds it.
 SIGNAL47_API FString ClipPath(const FString& Kind,ES47Clip Clip);
 // Whether a rig may be tried for a prop: one of the two kinds, its skin, its idle and its walk in this build (Have), and not
 // -S47TripoNpcsOff. Pure but for Have.
 SIGNAL47_API bool Wants(const FString& Kind,TFunctionRef<bool(const TCHAR*)> Have);
 // The turn: Body (radians, three's yaw about up) toward Target by at most DegPerSec for Dt, the shorter way round.
 SIGNAL47_API double TurnToward(double Body,double Target,double Dt,double DegPerSec);
 // The head's turn relative to the body for a body turned Body that wants to face Target (FS47ClipPose::HeadYaw: + to its right).
 SIGNAL47_API double HeadYawFor(double Body,double Target);
 // Its gait at this speed (m/s): its run when faster than halfway from its walk's speed to its run's and it has one, else its walk.
 SIGNAL47_API ES47Clip MoveFor(double SpeedMps,double WalkMps,double RunMps,bool bHasRun);
 // How often its pose is worked out: every frame near or on its way, 12 a second standing from FarM (metres) off.
 inline constexpr double FarM=80,FarStep=1./12;
 // Degrees a second it turns standing (the head leads) and on its way.
 inline constexpr double TurnStandingDeg=45,TurnMovingDeg=540;
 // A move of more than this (cm, across the ground) between two frames is a cut, not a step.
 inline constexpr double CutCm=150;
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}

// One figure prop's rig. Made by Make over the prop's static body (its first part), stepped while the prop is shown.
struct FS47FigureRig
{
 FS47TripoCreature Body;
 TWeakObjectPtr<USceneComponent> Root;
 TWeakObjectPtr<UStaticMeshComponent> Static;
 // The skin's own materials, with the EmissiveFactor each had: the scenario's pale and the Cosmic one's glow go on top of that.
 TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Skins;
 TArray<FLinearColor> SkinBase;
 S47TripoNew::FCosmicGlow Glow;
 FString Kind;
 bool bCosmic=false,bGlow=false;
 // Null (and a line in the log, once a kind) when it cannot be: no world, no static body, no skin or clips, no light on its skin.
 static TSharedPtr<FS47FigureRig> Make(AS47Web* W,UStaticMeshComponent* StaticBody,const FString& Kind);
 // Which look: the rig over an undrawn static body, or the static body drawn as before and the rig hidden.
 void Use(bool bRig);
 bool Drawn() const { return bUse&&Body.Ready(); }
 // One frame while its prop is shown. Yaw: where the prop is turned now (three's); Foot and Eye: its feet and the player's eye (three's
 // metres). bPrime: the frame it comes into view, before it is drawn (it stands there already turned, never in its rest pose).
 void Step(double Dt,double Yaw,const FVector& Foot,const FVector& Eye,bool bPrime);
 // Its prop is put away: next time it comes, it comes fresh.
 void Hide();
 // A scenario's pale on it (FS47Happenings::PropSheen): Colour at Brightness, 0 none.
 void SetSheen(uint32 Colour,float Brightness);
 // What it plays now, for the log (PropWhere).
 FString Describe() const;
private:
 bool bUse=false,bHasLast=false,bStaticShadow=true,bStaticDf=true,bStaticGi=true;
 double Clock=0,BodyYaw=0,Speed=0,Wait=0,WalkMps=0,RunMps=0,HeadM=1.8;
 ES47Clip MoveNow=ES47Clip::Walk;
 FVector LastAt=FVector::ZeroVector;
 FLinearColor Sheen=FLinearColor::Black,Shown=FLinearColor(-1.f,-1.f,-1.f,-1.f);
 void Light();
};
