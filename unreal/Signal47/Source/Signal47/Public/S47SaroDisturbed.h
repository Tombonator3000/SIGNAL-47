#pragma once
#include "CoreMinimal.h"

class US47Main;

// HORROR-IDEAS-20261106-11, the second half (TODO HORROR-IDEAS-20261106-10, Tom 22 November: «(11) først, flyttede møbler, åpne skap og
// fotspor på SARO»). The room changed by itself while you were out (FS47SaroMoved, d181) is woven to the visit at SARO it follows from
// (FS47Attention's visit: the mains sag, something over the station, held off, gone or a taking): no new mechanic, the same chair, drawer
// and dusty prints, the same rule that nobody sees it done.
//
//   after a visit  when a visit at SARO is over (FS47Attention::Visits rises), the station owes one disturbance. It is laid the next time
//                  the player is at SARO and out of its rooms a few seconds (coming back from the yard or from town), or when they wake
//                  from a rest there, in a room they are not in and not looking at: the console chair turned, the hall's drawer open or
//                  a short track of prints in the dust along the way to the console. Owed for that night and the next only.
//   felt           seen in a lit room or by the lamp (as before): the toast, the thought, the soft hit, a short snap of the view, and a
//                  creak at the thing (SARO's own door creak, slowed: the chair's swivel, the drawer's runner). And a consequence: a line
//                  in the notebook every time (the first ever as before, then one a night: saro_disturbed_dN), and a little more of
//                  their attention (AttentionPoints, the one number: what was done in there was noticed by them too).
//   rarity         never before night 4, never two nights running (this and the room left a while, together), and after a visit only
//                  every few nights: at least four nights apart in weeks 1 and 2, three in week 3, two from week 4, the chance after a
//                  visit rising with the weeks (MayAfter, After).
//   put back       an after-visit one by the next evening (18:00, at least six hours after it was laid: RestoreAt), out of sight; the
//                  drawer shut with Use as always; the room-left ones as before (the next shift day).
//   saved          under the indoor dread's "moved": "owed" (the visit's night), "visits" (the count seen), "after" and "until" (an
//                  after-visit one standing). An older save has none: nothing owed, nothing standing, the count taken as it is.
//
// s47.horror.Disturbed: 1 (default) as above; 0 the d181 behaviour (s47.horror.Moved alone: no after-visit one, the note only the first
// time, no attention, a room-left one from night 3 and on consecutive nights). F10 "Indoors: door, window, lit room" > "Disturbed SARO now".
namespace S47SaroDisturbed
{
 SIGNAL47_API bool On();

 constexpr int32 FirstNight=4;
 constexpr double AttentionPoints=3,AwayFor=8,MinHoursUp=6,RestoreHour=18;

 // Nights apart at least, after a visit, in a week (1-based): 4, 4, 3, then 2 (2: never two running).
 SIGNAL47_API int32 GapFor(int32 Week);
 // The chance a visit leaves one, by week: .5, .6, .75, then .9.
 SIGNAL47_API double ChanceFor(int32 Week);
 // Any disturbance at all on night N with the last one on night Last (0: none yet): from FirstNight, never the night after one.
 SIGNAL47_API bool NotTwiceRunning(int32 N,int32 Last);
 SIGNAL47_API bool AnyMay(int32 N,int32 Last);
 // An after-visit one on night N: AnyMay and the week's gap since the last.
 SIGNAL47_API bool MayAfter(int32 N,int32 Last);
 // Pure: whether a visit on VisitNight leaves one laid on night N (the visit's night or the next), by the game's seed.
 SIGNAL47_API bool After(int32 Seed,int32 VisitNight,int32 N,int32 Last);
 // The last of the nights done (0: none).
 SIGNAL47_API int32 LastOf(const TArray<int32>& Nights);
 // When an after-visit one laid at the game clock Placed is put back: the first 18:00 at least MinHoursUp hours on.
 SIGNAL47_API double RestoreAt(double Placed);
 // The notebook's key for one noticed on night N (the first ever keeps FS47SaroMoved's saro_moved_first).
 SIGNAL47_API FString NoteKey(int32 N);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);

 // N-33 (s47.dread.LampUsed): someone used the flashlight while you slept. On waking from a rest at the station the lamp is on in the
 // hand at LampUsedLevel (just under the flashlight's LowLevel 0.2), and no charger toast. From week 2, the night of a visit or the
 // night after, at most once a week, never two nights running. Never dead: the next charge (a rest of half an hour with mains, or the
 // charger at SARO) or a spare cell sets it right.
 constexpr double LampUsedLevel=.18,LampUsedChance=.5;
 constexpr uint32 SaltLampUsed=0x4c414d50u;
 SIGNAL47_API bool LampUsedOn();
 // Pure: the night's rest wake, the night of the visit or taking (0: none), the last night it was done (0: none).
 SIGNAL47_API bool LampUsedMay(int32 Night,int32 VisitNight,int32 Last);
 // Pure and seeded: LampUsedMay and the draw (Slot: the 30-minute slot the rest began in).
 SIGNAL47_API bool LampUsedDue(int32 Seed,int32 Night,int32 VisitNight,int32 Last,int32 Slot);

 // N-82 (s47.body.WakeAtMinute): the night after a taking a rest at the station or on the cot ends EchoLead (150) game-seconds before the minute they were
 // taken (EchoAt: FS47Aftermath::EchoDue). Pure: that wake clock when EchoAt lies after From and the wake before Until, else -1 (the motel,
 // the switch at 0, no echo owed).
 constexpr double EchoLead=150.; // about 8 real seconds at 75 minutes a day: a moment of quiet before the echo (StepEcho takes it from EchoAt to EchoAt+20 min)
 SIGNAL47_API bool EchoWakeOn();
 SIGNAL47_API double EchoWakeAt(double EchoAt,double From,double Until,bool bRestOk);

 // N-86 (s47.body.SleepWalk): once per taking, on one of the three nights after it, from week 2, a rest at the station is broken
 // between 02:30 and 04:00: the player stands inside the visitor entrance in the hall, facing out, the lamp off, and their own bare
 // prints run back from the door toward where they lay (FS47SaroMoved::LayPrintsAt, put back by the next evening). Never in the rest
 // N-82's echo wake falls in (that one wins), never with N-33's lamp. Saved as the session's "walkNight".
 constexpr double SleepWalkFromS=2.5*3600.,SleepWalkUntilS=4.*3600.,SleepWalkMinAsleepS=1800.,SleepWalkPrintsM=1.8;
 constexpr int32 SleepWalkPrints=9;
 constexpr uint32 SaltSleepWalk=0x534c5741u;
 SIGNAL47_API bool SleepWalkOn();
 // Pure and seeded: the wake's seconds after midnight (SleepWalkFromS to SleepWalkUntilS) for a rest in the small hours of Night
 // (FS47FreeformSession::NightOf), or -1: the switch at 0, no taking (TakenOn 0), Night not TakenOn+1 to +3, Week under 2, or already
 // walked for this taking (LastWalkNight after TakenOn; a new taking clears it).
 SIGNAL47_API double SleepWalkDue(int32 Seed,int32 Night,int32 TakenOn,int32 Week,int32 LastWalkNight);

 // F10 "Disturbed SARO now": one owed tonight past the rarity, laid at once in a room the player is out of and not looking at, or as soon
 // as one is. What is said back.
 SIGNAL47_API FString DevNow(US47Main* M);
}
