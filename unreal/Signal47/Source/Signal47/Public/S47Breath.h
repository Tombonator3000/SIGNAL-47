#pragma once

#include "CoreMinimal.h"

class US47Main;
class FS47AudioContext;
class FS47AudioNode;
class FS47AudioBuffer;

// SOUND-MOOD-20261203 (sound audit 4, s47.audio.PlayerBreath): the player's own breathing, only when it is earned. Never a loop.
//
//   the run      running builds exertion (full after RunToFull s); after it the breath comes hard and slows over RecoverSeconds, slower
//                still while the player is strained (FS47Stress): it takes too long to calm.
//   the hold     hidden (under a table or a bed, shut in the toilet: AS47Walker::Sneak 1.5 or more) while strained or out of breath, the
//                player holds it: silence. FS47Stress's breathing and the fatigue's winded breath stop with it, and nothing breathing
//                can be heard (FS47Stress::HeardWithin): holding still is an action. Coming out, or calming, a shaky exhale.
//   the gasp     held too long (HoldMax: shorter the more strained), the held breath trembles for WarnBefore s (a faint warning), then
//                the body takes over: a gasp, heard a few metres off from week 2 (HeardWithin, as the stress breath is: the Roswell
//                brain's ears), and a small thump on the pad; then GaspRest s before it can hold again.
//
// It follows the player's body and strain, never where the creature is (DREAD-QUIET: the sound does not announce the danger). The
// sound is made (filtered noise with a mouth's formants and a tremor), dry and unplaced on the effects bus: it is in the head. No
// recording: the shed's breath (shedbreath*) is the thing's, and the bought libraries have none. Off: none of it (as before).
namespace S47Breath
{
	constexpr double RunToFull = 12.0, RecoverSeconds = 20.0, BreathFrom = 0.12, HoldFrom = 0.35, GaspRest = 15.0, StressSlows = 0.6, WarnBefore = 2.0;
	constexpr int32 GaspHeardFromWeek = 2; // (week 1 the gasp is only heard by the player)
	SIGNAL47_API double HoldMax(double Strain);   // seconds a breath can be held (16 calm .. 10 at full strain)
	SIGNAL47_API double GapAt(double Exert);      // seconds between breaths (3.4 just out of breath .. 1.0 spent)
	SIGNAL47_API double StrengthAt(double Exert);

	enum class EKind : uint8 { None, Breath, Exhale, Gasp, Tremble }; // Tremble: the held breath shaking, WarnBefore s before the gasp
	struct FIn { double Dt = 0; bool bRunning = false; double Strain = 0; bool bHidden = false; bool bAway = false; bool bOtherBreathing = false; };
	struct FOut { EKind Kind = EKind::None; double K = 0; };

	// The pure model (the tests run it; the game keeps one)
	struct SIGNAL47_API FModel
	{
		double Exert = 0, Gap = 0.6, HoldFor = -1, Rest = 0;
		bool bWarned = false;
		bool Holding() const { return HoldFor >= 0; }
		FOut Step(const FIn& In, double Jitter = 1.0);
		void Reset() { Exert = 0; Gap = 0.6; HoldFor = -1; Rest = 0; bWarned = false; }
	};

	// The sound of one breath at time At on Dest (the effects bus), from the noise buffer. K: how hard (0..1).
	SIGNAL47_API void Play(FS47AudioContext& Ctx, const TSharedPtr<FS47AudioNode>& Dest, const TSharedPtr<FS47AudioBuffer>& Noise, EKind Kind, double K, double At);

	SIGNAL47_API bool On();       // s47.audio.PlayerBreath
	// Every frame of play, from FS47Stress::Step (Strain: its level).
	SIGNAL47_API void Step(US47Main* M, double Dt, double Strain);
	// A breath held now (false when off, or when the game has not stepped it lately)
	SIGNAL47_API bool Holding();
	// Metres a gasp or a hard breath is heard just now (0 when off or quiet)
	SIGNAL47_API double HeardWithin();
	SIGNAL47_API int32 Count(EKind Kind);
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
