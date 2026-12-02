#pragma once

#include "CoreMinimal.h"

class US47Main;

// FELT-0212 (Tom 2 Dec: «mye skjer, men merkes ikke»): the game's first haptics, and the few shared "felt" cues the danger slice uses.
//
// S47Rumble::Pulse: a pulse on the local player's pad (APlayerController::PlayDynamicForceFeedback), nothing without a pad, nothing
// outside play, nothing with s47.input.Rumble 0. s47.input.RumbleScale (1) scales every pulse (0 to 2). Kinds shape the motors:
//   Thump      0  both large and small motors: a hit, a hunt starting (the default)
//   Heartbeat  1  two short beats on the left large motor (lub, then dub 0.2 s later, softer)
//   Low        2  the large motors only, long and soft: something big near, the carrier in the ground
//   Tick       3  the right small motor, very short: a needle, a pencil on the map, a step in the dark
// Shape is the pure part (tested); Pulse does it. Pulses counts what was asked for (the self test and the log).
namespace S47Rumble
{
	enum EKind : int32 { Thump = 0, Heartbeat = 1, Low = 2, Tick = 3 };
	struct FMotors
	{
		float Intensity = 0.f, Seconds = 0.f;
		bool bLeftLarge = false, bLeftSmall = false, bRightLarge = false, bRightSmall = false;
		float EchoAfter = -1.f, EchoIntensity = 0.f; // the heartbeat's second beat (EchoAfter below 0: none)
		bool Any() const { return Intensity > 0.f && Seconds > 0.f && (bLeftLarge || bLeftSmall || bRightLarge || bRightSmall); }
	};
	SIGNAL47_API bool On();      // s47.input.Rumble
	SIGNAL47_API float Scale();  // s47.input.RumbleScale, clamped 0 to 2
	SIGNAL47_API FMotors Shape(float Strength01, float Seconds, int32 Kind, bool bOn, float InScale);
	SIGNAL47_API void Pulse(const UObject* WorldContext, float Strength01, float Seconds, int32 Kind = 0);
	SIGNAL47_API int32 Pulses();
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}

// FELT-0212: cues the danger slice shares (each caller keeps its own switch; these only do).
namespace S47Felt
{
	// s47.ui.DangerPriority (1): a danger cue (a hunt beginning, being found, something near the hidden player) is the player's thought
	// sent as a danger line: the queue shows it at once, before anything waiting, never let go for its age or held for pacing
	// (FS47MessageQueue::EPri::Cue). 0: the plain thought as before (US47UI::Thought).
	SIGNAL47_API bool DangerPriorityOn();
	SIGNAL47_API void DangerThought(US47Main* M, const FString& Text, float Secs = 4.f);
	// The view shakes a little (AS47Walker::Shake, as the door loop's knock does), only with head motion on.
	SIGNAL47_API void Shake(US47Main* M, double Amount);
	// s47.signal.CircleFelt (1): stepping into a bearing circle is felt: the map's paper, a click of the pencil, a soft tick on the pad
	// and a small start of the view. 0: the toast alone, as before. True when it did something.
	SIGNAL47_API bool CircleFeltOn();
	SIGNAL47_API bool CircleEntry(US47Main* M);
}
