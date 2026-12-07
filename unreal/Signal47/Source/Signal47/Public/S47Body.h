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

	// ---- N-91 BODY-BUDGET-20261205 (s47.body.Budget, 1 by default) ----
	// The body's budget after a taking (scratch-bm/night-20261204/PACING-AFTER-TAKING.md): the nights T+1 and T+2 tell at most two body
	// beats, T+3 one, and a waking tells at most one. "Told" is a toast, a thought or a move of the player or the clock; what is only felt
	// (the hands, the eyes, the ringing, the breath, the gear, the compass) is spread by ChannelOn instead. Who gets the room, highest first:
	// the echo with N-82's waking (the anchor: never refused; while it is still due tonight one slot is kept for it), N-83 the place's
	// minutes, N-86 the sleepwalk, N-88 the hair, N-73 the nosebleed's toast, N-87 the watch's toast, N-84 the thin sleep's toast, the
	// glimpse. The last three never take the night's last slot. A beat that loses waits for the next sleep or night where it can (the hair
	// within its two nights, the glimpse always, the place's minutes and the sleepwalk within their three nights); one that cannot loses
	// only its words (the nose's record and drops, the watch being set, the sleep's sums, the sleepwalk's place and prints all stand).
	// The count is the dread ledger's (S47Dread30: the told beats are consequence rows Body*, with PlaceGap, so it is saved and a told
	// beat on T+2 or T+3 keeps a free signature beat off that night, never one the week is written for). With s47.dread.Ledger 0 nothing
	// is counted and every beat comes by its own gates, as before.
	// Also on the switch: one clock lie a night (N-87 from 18:00 of T+2, never on a night the place kept minutes; N-71's hop never on a
	// slow watch), one photo penalty a frame (N-90's veil only with steady hands), the thin sleep's toast never in the echo's or the
	// sleepwalk's waking, the nose's toast in fresh words. 0: every one of these exactly as before.
	bool BudgetOn();
	enum class EBeat : uint8 { Wake = 1, Place, Walk, Hair, Nose, Watch, Sleep, Glimpse }; // the order is the priority
	enum class EChannel : uint8 { Hands, Eyes, Ears, Breath, Gear, Compass };
	// The ledger's row for a told beat (BodyWake, PlaceGap, BodyWalk, BodyHair, BodyNose, BodyWatch, BodySleep, BodyGlimpse).
	FName BeatRow(EBeat B);
	const TCHAR* BeatName(EBeat B); // for the log and F10
	// The night's cap: 2 on T+1 and T+2, 1 on T+3, 0 (no budget) on any other night or without a taking.
	int32 BeatCap(int32 TakenOn, int32 Night);
	// Pure: may Beat be told now? ToldTonight: the night's told beats so far (FLedger::BodyOn); bWakeTaken: this waking has told one;
	// HeldAbove: slots kept tonight for a beat above it still to come (the echo). bOn false or no cap: always.
	bool BeatMay(bool bOn, EBeat Beat, int32 TakenOn, int32 Night, int32 ToldTonight, bool bWakeTaken, int32 HeldAbove = 0);
	// Pure: can a beat that lost tonight still come on a later sleep or night? (the hair: night +1 only; the glimpse: always; the place
	// and the sleepwalk: before night +3; the rest: no, they lose their words)
	bool CanWait(EBeat B, int32 TakenOn, int32 Night);
	// Pure: the felt channels, at most three new a night: T+1 the hands, the eyes, the ears; T+2 the breath, the gear, the compass; T+3 the
	// compass and the breath (weak by its own curve). The hands are always on; N-64 and N-90 are read by the player's own hand and not
	// channels. Off the three nights, without a taking or with bOn false: true.
	bool ChannelOn(bool bOn, EChannel C, int32 TakenOn, int32 Night);
	bool ChannelOn(EChannel C, int32 TakenOn, int32 Night); // with the switch
	FString ChannelsOn(int32 TakenOn, int32 Night); // "hands eyes ears" (F10)
	// The waking under way (FS47FreeformSession::WaitUntil): one told beat a waking. Not saved (a waking is one frame).
	void WakeBegin(double Clock);
	bool WakeTaken(double Clock);
	void WakeTake(double Clock);

	bool SelfTest(TArray<FString>& Lines);
}
