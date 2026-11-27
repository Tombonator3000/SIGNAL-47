#pragma once
#include "CoreMinimal.h"

// EVENTS-WAIT-20261127 (Tom 26 November while playing: «må ha triggere kanskje ved når spiller dukker opp så hendelser ikke går forbi»;
// TODO PLAY-1126-01 and PLAY-1126-02; DECISIONS 26 November). Behind s47.events.WaitForPlayer (1; 0 = the game exactly as before):
//  1. A reported thing (told of on the CB or by Dale on the walkie, M1-REACH, the rumour the evening after) that stands at a place
//     is not let go at its own time while it has not been found: it keeps its look and its sound there (the Plaza's flickering doors,
//     the lit window, the herd's bell) until the player has come and found it, at most until dawn (06:00 of that night). Past dawn
//     it is over: on the survey sheet as missed («..., missed») until the next evening, and in the needle's history (FS47Happenings
//     Past). The finding itself is the place's own rule (the Plaza: 40 m, or the doors seen lit from 300 m in an 18 degree cone).
//     The Director's low lights reported over a place (farm_lights, town_lights) are held the same way until the player comes near
//     enough that they go up, at most LightsCapS (or dawn).
//  2. Dale has one task out at a time (PLAY-1126-02): a call-through from the county (FS47FieldRadio::Report) waits while the place
//     he last sent the player to (FS47Predecessor::FDaleAsk) has not been reached and has not lapsed (TaskCapS, or dawn if sooner),
//     while another report still waits for his channel, and for CallGapS of game time after the last; a waiting one is let go
//     silently QueuedKeepS after it came in; at most CallsPerNight a night, the rest are let go (their OnHeard never runs, so nothing
//     is marked as heard). M1-REACH and the AM caller's word are not sent while a call would wait. The queue is not saved.
// Everything is pure here, for the self-test; the hooks are FS47Happenings::StepSites, FS47FieldRadio::Report/StepQueue,
// FS47Predecessor::TaskOpen and FS47FreeformDirector::Step.
namespace S47EventsWait
{
 SIGNAL47_API bool On();
 constexpr int32 CallsPerNight=3;        // county call-throughs Dale passes on in one night (Tom's night had six, and 15 walkie lines)
 constexpr double CallGapS=30*60.;       // game seconds between two of them at least
 constexpr double MissedKeepS=14*3600.;  // a missed one stays on the sheet this long after dawn (to the next evening)
 constexpr int32 MostQueued=4;           // waiting call-throughs kept (the oldest goes first)
 // Review 27 Nov (PASS WITH NOTES): caps, so that nothing waits for hours. A task of Dale's that is not reached blocks the next
 // call-through for TaskCapS of game time at most (then it lapses, or at dawn if sooner); a waiting call-through is let go silently
 // QueuedKeepS after it came in (Dale never rings in lights or a film that ended long ago); the Director's held low lights hold it
 // for LightsCapS at most after they were rung in.
 constexpr double TaskCapS=90*60.;
 constexpr double QueuedKeepS=45*60.;
 constexpr double LightsCapS=150*60.;
 // When a task said at Clock lapses: TaskCapS on, or dawn if that is sooner.
 SIGNAL47_API double TaskDueBy(double Clock);
 // A call-through that came in at QueuedAt is too old to pass on at Clock: past QueuedKeepS, another night, or past its dawn.
 SIGNAL47_API bool QueuedStale(double QueuedAt,double Clock);
 // Dawn of the night Clock belongs to (a night runs 08:00 to 08:00, FS47FreeformSession::NightOf): 06:00 of its morning.
 SIGNAL47_API double DawnOf(double Clock);
 enum class ESite : uint8 { Stay, Go, Hold, Missed };
 // A lasting site at Clock with its own time Until (<= 0: none): Stay before Until; past it Go (as before), or with the switch on,
 // told of and not found and not done, Hold until DawnOf(Until) and Missed from then. bMissed: already marked, it goes as before.
 SIGNAL47_API ESite SiteFate(double Until,double Clock,bool bTold,bool bFound,bool bDone,bool bMissed,bool bOn);
 enum class ECall : uint8 { Now, Queue, Drop };
 // A call-through about to be passed on: Now, wait (Queue), or let go (Drop). bTaskOpen: Dale's last task is out; bWaiting: another
 // report waits already; SinceLast: game seconds since the last one he passed on (large: none tonight); Tonight: passed on tonight.
 SIGNAL47_API ECall CallFate(bool bOn,bool bTaskOpen,bool bWaiting,double SinceLast,int32 Tonight);
 // Whether the Director's reported lights still wait for the player at Clock: switched on, not forced (F10 and the tests keep their
 // length), nobody has come near (they have not gone up), Dale's task out is these lights (bTold: he passed the report on and the
 // place is not reached), and before dawn of the night they began (BeganClock) and LightsCapS after it.
 SIGNAL47_API bool LightsWait(bool bOn,bool bForced,bool bCameNear,bool bTold,double BeganClock,double Clock);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
