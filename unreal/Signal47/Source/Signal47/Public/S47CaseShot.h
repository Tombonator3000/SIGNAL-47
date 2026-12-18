#pragma once
#include "CoreMinimal.h"

class US47Main;
class USceneComponent;

// CASE-SHOT-20261204 (N-11, PLAN-CHECK-2 without the arm): the week case's two camera grabs, on the existing camera moment
// (FS47CameraMoment, S47CameraMoment.h): only what is rendered is taken; the mouse keeps turning the real look underneath, so the grab
// is a soft look-lock, never a lock on the player's input.
//   Door   the door bursts (the shed's back door in week one, the sacristy's in week two): the view eases onto it, about 1.2 s, the field
//          of view narrowed 15 %, the move in .25 s, the hold .6 s, the way back .35 s.
//   Light  the searcher's light sweeps over the hiding place the player is in (and does not find them): about 1 s, the same shape,
//          the field of view narrowed 8 %.
// At most two grabs a case (one of each kind), each under 1.5 s. Given only when all hold (Decide, pure): the switch on; "Camera moments"
// and "Head motion and bumps" on (the reduced motion: never a grab); not driving (never in the truck), no menu, modal or held night, no
// cinematic, nobody being taken, the camera not held or layered by anything else, the field camera not raised, the place within
// MaxDistM. A grab already under way is broken by the player's input (the look turned more than BreakLookRad, or a step of BreakMoveM),
// and then eased back in BreakOut seconds, never cut (FS47CameraMoment::Release).
// Log: "S47: case shot door 1.2s" / "S47: case shot light 1.0s"; refusals "S47: case shot <kind>: not given: <why>"; a broken one
// "S47: case shot <kind>: broken by the player's input".
// s47.week.CaseShot (1): as above. 0: nothing is offered (the cases exactly as before).
namespace S47CaseShot
{
	enum class EKind : uint8 { Door, Light };
	SIGNAL47_API bool On();
	SIGNAL47_API const TCHAR* KindName(EKind K);

	inline constexpr double MostWhole = 1.5, DoorWhole = 1.2, LightWhole = 1.0, DoorFov = .85, LightFov = .92;
	inline constexpr double MinLightM = 3, MaxDistM = 45, BreakLookRad = .05, BreakMoveM = .5, BreakOut = .3;

	SIGNAL47_API double WholeOf(EKind K);
	// The share of the player's field of view the grab closes to (door .85: narrowed 15 %).
	SIGNAL47_API double FovShare(EKind K);
	// In, hold, out in seconds (the whole being WholeOf; in .25, out .35 of the door's; the light's .2 and .3). Pure.
	SIGNAL47_API void Shape(EKind K, double& In, double& Hold, double& Out);

	// What has been given in this case (by night and place): one of each kind.
	struct FBook
	{
		int32 Night = -1;
		FString Tag;
		bool bDoor = false, bLight = false;
		int32 Count() const { return (bDoor ? 1 : 0) + (bLight ? 1 : 0); }
	};
	// Free for Kind in the case (Night, Tag); a book of another case is free. Pure.
	SIGNAL47_API bool FreeFor(const FBook& B, EKind K, int32 Night, const FString& Tag);
	SIGNAL47_API void Use(FBook& B, EKind K, int32 Night, const FString& Tag);

	struct FIn
	{
		bool bOn = true, bMoments = true, bHeadMotion = true;
		bool bDriving = false, bMenu = false, bCinematic = false, bTaken = false, bHeld = false, bLens = false;
		bool bLight = false; // the light grab: the aim must be a place away from the eye (N-40, MinLightM)
		double DistM = 10;
	};
	// Pure: whether a grab is given now (Why: the refusal, static text).
	SIGNAL47_API bool Decide(const FIn& In, const TCHAR*& Why);
	// Pure: the player's input since the grab began breaks it.
	SIGNAL47_API bool Broken(double DYawRad, double DPitchRad, double MovedM);

	// ---- the game ----
	// At: the place in scene metres (three-space). Night and Tag name the case (the book).
	SIGNAL47_API bool Offer(US47Main* M, EKind K, const FVector& At, int32 Night, const FString& Tag);
	// F10: as Offer, with no book and no distance limit (every other refusal stands, and Why says which).
	SIGNAL47_API bool Force(US47Main* M, EKind K, const FVector& At, FString& Why);
	SIGNAL47_API void Step(US47Main* M);
	SIGNAL47_API bool Live();
	// A new game or a load: the book emptied and a grab under way let go (the view the player's again).
	SIGNAL47_API void ResetSession();

	// ---- breach arm visual at the shed doorway (timed to BrokeAt ~0..1.4 s, gone before searcher steps out) ----
	enum class EArmStyle : uint8 { ShadowFingers, FullBacklitArm };
	inline constexpr double BreachArmSeconds = 1.4;
	struct FBreachArmPose
	{
		bool bVisible = false;
		double Alpha = 0.0;
		double ReachOutCm = 0.0;
		double CurlDeg = 0.0;
		EArmStyle Style = EArmStyle::ShadowFingers;
	};
	SIGNAL47_API const TCHAR* ArmStyleName(EArmStyle Style);
	SIGNAL47_API FBreachArmPose BreachArmPose(double AgeS, bool bMoments, bool bHeadMotion, EArmStyle Style = EArmStyle::ShadowFingers);
	SIGNAL47_API void ShowBreachArm(US47Main* M, USceneComponent* JambRoot, EArmStyle Style = EArmStyle::ShadowFingers);
	SIGNAL47_API void StepBreachArm(US47Main* M, USceneComponent* JambRoot, double AgeS, EArmStyle Style = EArmStyle::ShadowFingers);
	SIGNAL47_API void HideBreachArm();
	SIGNAL47_API bool BreachArmLive();

	// Lines "PASS/FAIL case shot: ..." (-S47SelfTest).
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
