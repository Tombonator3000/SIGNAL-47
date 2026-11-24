#pragma once
#include "CoreMinimal.h"

// PLAYLOG-20261124 (Tom's play of 0.9.198, 24 November): small things the play log showed, with their pure parts here so that the
// self-test checks them without a world.
//   the stop hint     "Stopped. E: get out. K: turn the key" came three times in 22 s with the truck parked: it was said again as soon
//                     as the truck's speed read over 2 m/s for a frame (wheels spinning on the spot, a nudge against the garage). With
//                     s47.ui.StopHintOnce 1 it is said again only after the truck has really moved (StopHintMoved metres from where it
//                     was said) and StopHintGap seconds have passed; 0: as before.
//   the first slip    a first-day chore's toast said "On the slip at 08:00" at 14:44: the slip is the next morning's (SlipLine).
//   the long pause    the game thread stalled 2 s on the first frames after a 4-minute pause. Not found by reading; with
//                     s47.pause.ResumeProbe 1 the resume's own steps and the first frames after it are timed and a slow one logged.
namespace S47PlaylogFix
{
 inline constexpr double StopHintMoved=5.,StopHintGap=30.;
 bool StopHintOnce();
 // Pure: whether the stop hint may be said again, the truck having moved Moved metres since and SinceSaid seconds gone (bOnce off: yes)
 bool StopHintRearm(bool bOnce,double Moved,double SinceSaid);
 // Pure: what a first-day chore's held pay says about the slip, at a world clock (seconds): from 08:00 on the slip is tomorrow's
 FString SlipLine(double Clock);
 // the pause's resume probe (s47.pause.ResumeProbe): Begin as the pause ends (how long it was held), then Frame each frame
 bool ResumeProbe();
 void ResumeBegin(double PausedSeconds);
 void ResumeStep(const TCHAR* What,double Ms);
 void ResumeFrame(double StepMs,double AudioMs);
 bool SelfTest(TArray<FString>& Lines);
}
