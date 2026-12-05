#pragma once
#include "CoreMinimal.h"

// N-62 HANDS-REMEMBER-20261205 (s47.body.Aftershake, 1 by default): after a taking, or a figure seen within NearM, the hand keeps a floor
// of tremor. The taking's lasts the rest of that night and the next (smaller), the near one until the next sleep. Coffee halves it for
// two hours (CoffeeHours) and sleep takes it away. No text: it is felt in the beam (FS47Flashlight's stress tremor), the viewfinder
// (S47CameraKit::Shake, also at the standard lens while the floor holds), the STEADY needle and the frame's grade (FS47PhotoLab's hand,
// in spells that cross S47PhotoLoop::SteadyHand) and the notebook's own hand (SS47Notebook, the unease's shake). The floor never
// reaches the stress tremor's top (MostFloor), and the photo spells never reach a walking hand (S47PhotoLoop::WalkHand): STEADY is
// slower and lost now and then, never out of reach, and no frame loses its pay to it. The state is FS47Aftermath's (saved with it).
// 0: Shake() is always 0, and every place reads exactly as before.
namespace S47Body
{
	bool On();
	// The live floor, 0 to MostFloor (FS47Aftermath::Step sets it; 0 outside a Freeform game).
	double Shake();
	void SetShake(double Floor);

	// ---- pure (tested) ----
	inline constexpr double TakenPeak = .42, TakenNext = .22, NearLevel = .30, MostFloor = .45, NearM = 15., NearHoldHours = 36., CoffeeHours = 2.;
	// TakenClock: the taking's last sure clock (FS47Aftermath's LastTaken, 0 none); NearClock: the clock a figure was seen near (0 none);
	// CoffeeUntil: coffee within two hours of this; SleptAt: the clock the last real sleep ended (0 none). bOn false: 0.
	double ShakeFloor(bool bOn, double TakenClock, double Clock, double NearClock, double CoffeeUntil, double SleptAt);
	// Which of them it is now, for the log: "taken night N", "the night after night N", "a figure near", "" for none.
	FString Cause(double TakenClock, double Clock, double NearClock, double SleptAt);
	// A gaze record that counts as a near meeting: a figure or a cryptid body, seen, within NearM metres.
	bool NearMeeting(const FString& Kind, bool bSeen, double DistM);
	// The photo hand (metres a second, as FS47PhotoLab's HandSmooth): spells of tremor over SteadyHand, a share of each cycle as big
	// as the floor; calm between them. 0 floor: 0.
	double HandTremor(double Floor, double T);
	// The beam's stress (FS47Flashlight::SwayStep: Max with the flicker and the sag; BeamK over the floor, still under a near thing's top)
	// and the notebook hand (0 to .8 of the unease's worst week).
	inline constexpr double BeamK = 1.5;
	inline double BeamStress(double Floor) { return FMath::Clamp(FMath::IsFinite(Floor) ? Floor : 0., 0., MostFloor) * BeamK; }
	inline float NotebookShake(double Floor) { return float(FMath::Clamp(FMath::IsFinite(Floor) ? Floor : 0., 0., MostFloor) / MostFloor * .8); }
	FString LogLine(double Floor, const FString& Why); // "S47: body: hands shaking .42 (taken night 12)"

	bool SelfTest(TArray<FString>& Lines);
}
