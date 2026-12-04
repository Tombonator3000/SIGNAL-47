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
//                     STALL-ROUTES-20261125: and the world actor's first ticks (ResumeWeb); the "slow frames ... seconds=3" line
//                     that came with it was the frame watch counting the paused minutes as slow seconds (ResumeCap).
namespace S47PlaylogFix
{
 inline constexpr double StopHintMoved=5.,StopHintGap=30.;
 bool StopHintOnce();
 // CRIT-D254 s47.ui.StopHintClears: the stop hint and the cab's get-out prompt go as soon as the truck moves, a cinematic starts or the cab is left (0: as before)
 bool StopHintClears();
 // CRIT-D254 s47.drive.SiteFenceOpen: in Freeform's open land SARO's ranch fence (south line z 34.5 and east line x 46.5) holds neither the walker nor the truck (experiment, default 0: fences hold)
 bool SiteFenceOpen();
 // CRIT-D254 s47.drive.SiteFenceWalk: the same fence always holds the walker in Freeform's open land (0 as before)
 bool SiteFenceWalk();
 bool IsRanchFenceBox(double MinX,double MaxX,double MinZ,double MaxZ);
 // Pure: whether the stop hint may be said again, the truck having moved Moved metres since and SinceSaid seconds gone (bOnce off: yes)
 bool StopHintRearm(bool bOnce,double Moved,double SinceSaid);
 // Pure: what a first-day chore's held pay says about the slip, at a world clock (seconds): from 08:00 on the slip is tomorrow's
 FString SlipLine(double Clock);
 // the pause's resume probe (s47.pause.ResumeProbe): Begin as the pause ends (how long it was held), then Frame each frame
 bool ResumeProbe();
 void ResumeBegin(double PausedSeconds);
 void ResumeStep(const TCHAR* What,double Ms);
 void ResumeFrame(double StepMs,double AudioMs);
 // STALL-ROUTES-20261125: the world actor's own tick (AS47Web::Tick does not run while the game is paused, so its first ticks after a
 // pause are the ones that see the whole gap), timed in the probe's frames and said with the next ResumeFrame
 void ResumeWeb(double Ms);
 // s47.pause.ResumeCap (seconds; 0: as before): a tick that comes more than this after the one before, with frames between that it did
 // not tick in, is the first after a pause: the frame watch (S47SlowFrames) starts a new second there instead of counting the pause
 double ResumeCap();
 // Pure: whether a watcher's gap is a pause it sat out (frames went by without it, longer than Cap) and not a slow frame
 bool PausedGap(uint64 FramesBetween,double GapSeconds,double Cap);
 bool SelfTest(TArray<FString>& Lines);
}
