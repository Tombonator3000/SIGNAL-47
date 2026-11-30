#pragma once
#include "CoreMinimal.h"

class US47Main;
class FS47FreeformSession;
struct FS47RhythmData;

// WEEK-CURVE-20261122 (Tom, 22 November 19:45, DECISIONS: «Første uke i spillet skal ikke være ekstremt stille uten at noe skjer, men
// gradvis økning og verre og verre for hver uke i spenning»; the plan ~/scratch-bm/m1-20261121/SPENNINGSKURVE_PLAN_20261122.md and its
// critic). Woven from what the game has: numbers, hours and gates in the rhythm, the unease, the floor and the telex. Three switches:
//
// s47.loop.WeekCurve (1 by default; 0 plays the curve as it was). Harmless in outcome, nothing Tom decided is moved:
//  - Unease twice a night from the first night (Night 1: the fixed one before midnight and one after the crossing, 00:00 to 00:45),
//    two to three in week 2, three from week 3 (the caps stand: three, two on a calm night). In week 1 the second falls in SARO's
//    quiet hole, 00:00 to 02:00, the first in the evening (21:30 to 23:15), so there is always 45 minutes or more between them; a calm
//    night keeps one, between 23:00 and 01:30.
//  - The figure out by the antennas (the Director's observer) nearly twice as often in week 1 (0.9 for the row), 0.6 in week 2 and the
//    file's 0.5 from day 15, in its own hours (a body near the station is the full tier, from 02:00 at SARO: TIERS-20261109 stands).
//    The row is multiplied by the week's presence (0.35, 0.5 from day 5, 0.8 from day 8, 1.2, 1.6), so week 2's 0.6 x 0.8 = 0.48 stays
//    above the end of week 1's 0.9 x 0.5 = 0.45 (back to 0.5 on day 8 it fell to 0.40): never rarer from one night to the next.
//  - The lights over the dishes more often (0.35 for the row) and from midnight, the glimpse tier's own start at SARO (was 01:00).
//  - The floor: on the first night too (was from the second), and in week 1 a second offer, calm things only, when only one thing has
//    been noticed by two and the last notice is 45 minutes past. A calm night keeps its one; no one is woken for the second.
//  - Each week one thing new at SARO: week 1 the figure by the antennas; week 2 "your name, behind you" may come (was from night 15);
//    week 3 "a note in your own hand" (from 15, as before) and unease three a night; week 4 as before (two dangers a night, the full tier
//    from 01:00, the tall one at the screen from dark).
//  - One in-world marker at each turn of the week: a telex from Dr. Ward's office on the mornings of days 8, 15 and 22 (WeekLine), plain,
//    nothing explained.
// s47.loop.WeekCurveGates (0 by default): the taking gates of the plan's C1, which change Tom's decisions of 16-18 November (danger and
//    near contact from night 5) and wait for his answer. Takings out in the county from night 8 (S47CloseEncounter::TakingMay), under a
//    roof or at SARO (its ground, the motel's court, any building: not AwayOutdoors) from night 15 (FS47Taken::Gate, RoofRefuses); the
//    service yard's visit from day 8, the lit room (a taking indoors) from day 15. A refused taking ends as the caller's scare, owes the
//    night its relief (FS47Calm::OweRelief, calm_after eight to ten minutes on) and is no danger met (the gate says no before anything
//    counts it).
// s47.loop.WeekCurveScreen (0 by default; Tom's question 3): the tall one at the screen's edge more often each week: one night in
//    eight in week 1, 0.18, 0.25 and 0.3 in weeks 2 to 4 (FS47IndoorDread::ScreenTallTonight).
//
// The rhythm's rows are set as the rules are read (FS47Rhythm, WidenRhythm): a switch changed during a game takes effect on the next
// load. No save changes.
//
// LOOP-CURVE-20261123 (the 30-night proof of 0.9.193, proof30-final: felt a night w1 7.9, w2 7.6, w3 9.9, w4 7.6). The plan grows by
// the week (drawn 6, 10, 12 and 15 a night) but what reaches the player stays flat: unease (capped), the lull and the director's small
// ones. Week 4 fell because its field visits came at 22:00 sharp (near contact free, the week's danger 0.85) on foot in Caliche's street
// and never resolved: six of nine nights the visit held the rhythm's ground (slot_taken:field_visit, 47 refusals) to its three-hour
// clock cap, 22:00 to 01:00, the night's best hours; week 2 lost the first week's extras and had one farm visit held 00:30 to 03:45.
// Three switches, each 0 for the behaviour before:
// s47.loop.FieldVisitHours (1.5): a field visit that has not taken the player lets go after this many hours of the clock (was the
//    three hours of FS47FarmSite::MaxVisitHours, which stands for the marks' own visits and for a mission's planned visit,
//    FS47FarmSite::PlannedVisit). 0: three hours.
// s47.loop.WeekRise (1): the second week's unease three a night on most nights (Many over 0.2; was over 0.5); the lull fill (FS47Happenings::
//    StepLull) sooner and more often in the late weeks (75 minutes and two a night in weeks 1-2, 60 and three in week 3, 45 and four in
//    week 4), and from week 3 a stronger thing at the player first (a window, the dishes, a figure, the phone, a knock: never a danger,
//    never on a calm night), the small ones after it.
// s47.loop.WeekRiseQuiet (1): the director's small budget (night_hush, roof_steps, the printer line...) one fewer a day in weeks 3 and 4,
//    never under two.
// LOOP-ATTN-20261124 (the 30-night proof of 0.9.193: the attention number was in the warning tier on nights 2 to 6, then calm from
// night 7 to 30, mostly 2.1; no sabotage and no attention visit in 30 nights: a player at the desk records about one strange card a
// night, ten points, and the number fell twenty a day, so it was back at nothing by every next night). One switch, 0 for as before:
// s47.loop.WeekAttention (1): FS47Attention's number falls slower each week (AttnFall, a game day: 20 in week 1, as before, then 12, 6
//    and 2) and each night starts from the week's floor (AttnFloor: nothing in week 1, as before, then 10, 22 and 40; the one number
//    only, the kinds keep their own). With a card a night (ten points) that is a warning every night of week 2, the sabotage level on
//    night 20 and a visit's level on night 24 (FS47Attention's self-test plays it); with nothing done, warnings from the floor in weeks
//    3 and 4, never the sabotage level by the floor alone; staring, the lamp and photographs bring it sooner. Everything after the number stands as
//    it is: the warnings, the sabotage, the visit and VisitMay, the night's one danger, FS47Taken::Gate and no taking at SARO before 15.
namespace S47WeekCurve
{
 SIGNAL47_API bool On();
 // LOOP-ATTN-20261124
 SIGNAL47_API bool WeekAttention();
 inline constexpr double AttnFall[4]={20.,12.,6.,2.},AttnFloor[4]={0.,10.,22.,40.};
 // A day's fall of the attention number on Night (Usual: FS47Attention::FallPerDay, week 1's) and the floor Night starts from. Pure
 // with bOn; the others read the switch.
 SIGNAL47_API double AttentionFallWith(bool bOn,int32 Night,double Usual);
 SIGNAL47_API double AttentionFloorWith(bool bOn,int32 Night);
 // HORROR-MORE-20261130 (s47.horror.AttentionFloor 1; Tom 30 Nov: too boring, more aliens): the floor at least HorrorFloorW1 from
 // night HorrorFloorFrom in week 1 and HorrorFloorW2 in week 2 (Was: the week floor above), so FS47Attention reaches S47AlienInPlay's
 // ObserveAt (18) and their brain can come; its own gates stand (night 5, 22:00 to 05:30, NearContactMay). From week 2 at least 22
 // (week 3's own), so the floor never falls week to week whatever s47.loop.WeekAttention is. AttentionFloor folds it in. Pure with bOn.
 // HorrorLift: how much of Night's floor is this switch's own (the floor with it less the week floor without it): FS47Attention's
 // warnings and tell are measured that much higher, so the raised floor alone never warns; the player's own acts above it still do.
 inline constexpr int32 HorrorFloorFrom=5;inline constexpr double HorrorFloorW1=18.,HorrorFloorW2=22.;
 SIGNAL47_API double HorrorFloorWith(bool bOn,int32 Night,double Was);
 SIGNAL47_API double HorrorLiftWith(bool bOn,bool bWeek,int32 Night);
 SIGNAL47_API double HorrorLift(int32 Night);
 SIGNAL47_API bool HorrorFloor();
 // HORROR-MORE-20261130 (s47.horror.Lull 1): week 1's lull fill after 50 minutes (was 75) and week 2's (Week2Lull) on; in LullMinutesFor/LullMaxFor.
 SIGNAL47_API bool HorrorLull();
 SIGNAL47_API double AttentionFallPerDay(int32 Night,double Usual);
 SIGNAL47_API double AttentionFloor(int32 Night);
 SIGNAL47_API bool Gates();
 SIGNAL47_API bool Screen();
 // LOOP-CURVE-20261123
 SIGNAL47_API bool Rise();
 SIGNAL47_API bool RiseQuiet();
 // The field visit's own clock cap, hours; <=0: none of its own (FS47FarmSite::MaxVisitHours holds).
 SIGNAL47_API double FieldVisitHours();
 // A field visit begun at Start, over by Usual (FS47FarmSite::VisitDeadline): over by Hours after its start if that is sooner (Hours <=0: Usual). Pure.
 SIGNAL47_API double FieldVisitUntil(double Start,double Usual,double Hours);
 // The lull fill's wait (minutes) and its most a night, tonight (Usual: FS47Happenings::LullMinutes, LullMax). Pure but for the switch.
 // PROOF-W4-20261125 (s47.loop.Week4Lull, 1; 0 = as before): in week 4 (night 22 on) the lull fill after 30 minutes with nothing noticed and
 // up to six a night (WeekRise's 45 and four); the weeks before it untouched. Folded into LullMinutesFor and LullMaxFor.
 SIGNAL47_API bool Week4Lull();
 SIGNAL47_API double LullMinutesFor(int32 Night,double Usual);
 SIGNAL47_API int32 LullMaxFor(int32 Night,int32 Usual);
 // Whether tonight's lull tries a stronger thing at the player before the small ones.
 SIGNAL47_API bool LullStrongFirst(int32 Night,bool bCalm);
 // The director's small budget for the day (Usual: as drawn).
 SIGNAL47_API int32 MinorBudgetFor(int32 Day,int32 Usual);
 inline constexpr int32 CountyTakeFrom=8,RoofTakeFrom=15;
 // "Your name, behind you" (unease 3) with the switch: from the second week (else, as the note, from the third).
 inline constexpr int32 NameFrom=8,StrongFrom=15;
 // The breathing room the floor's second offer keeps after the last notice, hours.
 inline constexpr double FloorGapH=.75;
 // What the rhythm's rows are set to (Apply).
 inline constexpr double ObserverWeek1=.9,ObserverWeek2=.6,DishLights=.35,DishFromClock=0.,DishDrawFrom=24.,DishDrawTo=27.;

 // Unease wanted tonight before the caps (FS47Happenings::UneaseWantFor clamps). Pure.
 SIGNAL47_API int32 UneaseWant(int32 Night,float Many,bool bCalm);
 // The hours (night hours, 19 to 30, ascending) tonight's wanted unease may come from, in the first week; false: not for this night
 // (the switch off, a later week, or a count it has no hours for), and the caller's spread stands. FirstHour: the first night's fixed
 // one (FS47Happenings::FirstUneaseHour). Pure.
 SIGNAL47_API bool UneaseHours(int32 Seed,int32 Night,int32 Want,bool bCalm,double FirstHour,TArray<double>& Out);
 // The first night the strong ones may come (bName: your name; else the note). Pure.
 SIGNAL47_API int32 StrongUneaseFrom(bool bName);
 // The first night the floor may open (1 with the switch, else 2).
 SIGNAL47_API int32 FloorFirstNight();
 // Whether a night with something noticed already gets the floor's second, calm, offer. NoticedTonight: what the night's tally has
 // (its own and the others'); SinceLastH: hours since the last notice or piece of unease. Pure.
 SIGNAL47_API bool FloorSecond(int32 Night,bool bCalm,int32 NoticedTonight,double SinceLastH);
 // The rhythm's rows, as they are read (FS47Rhythm WidenRhythm): the curve's with s47.loop.WeekCurve, the gates' with theirs.
 SIGNAL47_API void Apply(FS47RhythmData& D);
 // The first night a taking may be (S47CloseEncounter::TakingMay): LateNight, or with the gates CountyTakeFrom.
 SIGNAL47_API int32 TakeFrom(int32 LateNight);
 // FS47Taken::Gate, with the gates: under a roof or at SARO before RoofTakeFrom (from CountyTakeFrom on; before it TakingMay refuses
 // everywhere), where the night's own rules run (F: the game's session or a test's). True: refused, said once, and the night's relief
 // owed (M: the game's; none for a test's session).
 SIGNAL47_API bool RoofRefuses(US47Main* M,const FS47FreeformSession* F);
 // FS47Taken::Gate's own refusal, with the gates, on the nights the county's gate holds (LateNight to CountyTakeFrom): the relief owed.
 SIGNAL47_API void CountyRefused(US47Main* M,const FS47FreeformSession* F,double Clock);
 // The tall one at the screen: tonight's share (Usual with the switch off). Pure.
 SIGNAL47_API float ScreenShare(int32 Night,float Usual);
 // Dr. Ward's telex at the turn into Week (2 to 4); empty for any other. Pure.
 SIGNAL47_API FString WeekLine(int32 Week);
 // At the weekly review that opens Week (FS47FreeformSession::StepWeeklyReview): the telex queued, once (its id). M: the game's.
 SIGNAL47_API bool WeekTurns(US47Main* M,FS47FreeformSession& F,int32 Week);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
