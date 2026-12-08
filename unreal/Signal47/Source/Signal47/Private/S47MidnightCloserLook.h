#pragma once
#include "CoreMinimal.h"

class US47Main;

// s47.caliche.CloserLook (8 Dec): the base game's closer look (right mouse, "zoom" in S47Keys; LT on a pad) during Caliche
// Night Shift. Same lens as US47Phones::LookStep: the view narrows to 45 % of the base field and the aim slows. It holds only
// while no paper or panel is open, the pistol is holstered and the fuel card is not up for inspection.
// Consequence: with the lens most of the way in, the roadside eyes count as looked at from twice as far (G-05 WatcherNights),
// so the counter can see the road. 0 keeps d316 exactly: the key does nothing in Night Shift and the eyes count within 30 m.
namespace S47MidnightCloserLook
{
	// The base game's numbers (US47Phones::LookStep, ExamineStep).
	inline constexpr double Narrow=.55, Ease=9., FineAim=.6, ReadK=.6;
	// The aim ray for the eyes (FState::AimHitsFigure) in cm: d316's 30 m, doubled through the lens.
	inline constexpr double EyeReach=3000., LensEyeReach=6000.;
	bool On();
	// Pure gate: the clerk is in the shift, not in a panel, not holding the pistol up, not reading the card, and able to stand.
	bool Allowed(bool bOn,bool bActive,bool bLiveStage,bool bModal,bool bArmed,bool bExamining,bool bUnable);
	// Pure: the next zoom amount after Dt, eased as the base game does (snaps to 0 under 0.002).
	double NextK(double K,bool bHeld,double Dt);
	// Pure: the reach of the look that counts the eyes, for the current zoom amount.
	double WatcherReach(double ZoomK,bool bOn);
	// Eases Main->ZoomK and sets the eye's field and aim speed. With bAllowed false the lens eases out.
	void Step(US47Main* Main,double Dt,bool bAllowed);
	// The shift ends (Stop): a lens this code narrowed goes back to the settings' field at once, so leaving to the title or the
	// base game while the key is held never keeps the narrow view. Nothing happens if Step never touched the eye (d316).
	void Reset(US47Main* Main);
	// Once per session: true the first time it is asked, so the first key tag at the till can say how to look closer.
	bool TakeHint();
	void SelfTest(TFunctionRef<void(bool,const FString&)> Check);
#if !UE_BUILD_SHIPPING
	// -S47MidnightCloserLookTest holds the lens without a key.
	extern bool bHeldForTest;
#endif
}
