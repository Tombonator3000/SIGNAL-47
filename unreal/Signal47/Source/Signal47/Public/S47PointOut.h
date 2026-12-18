#pragma once
#include "CoreMinimal.h"
class FS47FreeformSession;

// PLAN-CHECK-5 / P3 (TODO; HELHETLIG_LOKKE_2026-11-09 punkt 6 og 8). Two things that were planned and never wired, both made of what
// the game already has:
//
// 1. The case points the player out. OUT ON THE LAND's magnetometer control (FS47FreeformCases::LandNeedle) is a PointedOut control:
//    when it is planned on the case board, the case picks the one place it is read at, in the plan's order: a thing moved there since
//    yesterday (FS47Places::DriftOf, a place found), yesterday's bearing (FS47Places::Bearings, Day == today - 1, toward a place), a
//    place heard of and not yet found, else the next place nobody has named (FS47Places::NextUnknown). The place rides on the plan's
//    id ("FIELD-D0012-CASE9-T2-AT-tank"), so a save and Continue keep it with no new field; it is pencilled on the map (Hear) when
//    the player has not been there. Only a reading there answers the control; one elsewhere stays a record. The card, NOW and the
//    plan say where and why, and the clock to be out by: tonight's night watch's hour on paper (FS47Places::SlipClock, which never
//    reads 08:15, 20:15 or 47). Out there within HoldM the night watch is held (FieldWorkHolds, LATE-CARD): the trip stands in for
//    the third card, at no extra pay (the case test is unpaid as every case test, s47.econ.CaseTestsUnpaid).
//
// 2. Earl confirms on 1420. A statement a caller gave on 1420 (FS47RadioTips: the callers, and the call-backs about the player's
//    tips) that a registered photograph backs up (FS47Witness::PayPhoto, at OPS) is queued for Earl. In the next turn of his with the
//    truck's radio on 1420 he says it with a recording he already has (OnAirText: the Night Line's rx_sheriff, clip NL_rx_sheriff in
//    the radiohost bank: the county's thanks to whoever keeps the log at the dishes). No new words go to any voice: what ties it to
//    the call is text only (the toast and the station log record, ToastText and LogText). Nobody listening: Earl's note at the lobby
//    says it in writing. Once said, the town's trust (FS47FreeformSession::TownTrust, the one existing value) is one higher, and
//    Earl's next caller with a place comes sooner (his next turn within SoonerS, a caller who points somewhere first).
//
//   s47.case.PointOut  1 as above; 0 exactly as before (the magnetometer reads anywhere, nothing queued for Earl). Read live.
namespace S47PointOut
{
 SIGNAL47_API bool On();
 enum class EWhy : uint8 { None, Moved, Bearing, Heard, Unknown, Tonight }; // (Tonight: HOOK-WAITS-20261203, tonight's lure)
 struct FPick { FString Place; EWhy Why=EWhy::None; double Az=-1; };
 // Pure: the plan's order. Of Moved and Heard the one at Turn (any number; the day and the seed, so it goes round), Bearings oldest
 // first (the newest is taken), each holding only places the control can be read at and nothing held tonight; Unknown empty: none.
 SIGNAL47_API FPick Choose(const TArray<FString>& Moved,const TArray<TPair<FString,double>>& Bearings,const TArray<FString>& Heard,const FString& Unknown,uint32 Turn=0);
 // HOOK-WAITS-20261203 (S47Crosstalk.h, s47.hive.HookWaits): one night, one place. Tonight's lure, caught or circled wide (bLure), comes
 // before the plan's order and holds the day's pick: its place (LurePlace; empty: a point on the land with no place) as EWhy::Tonight
 // with the circle's degrees (Az, < 0 not known) when the control can be read there (bFits); a lure place that does not fit, or none,
 // and the case stands aside tonight (an empty pick) rather than point somewhere else. True when the lure decides (bOn: the switch). Pure.
 SIGNAL47_API bool LureFirst(bool bOn,bool bLure,const FString& LurePlace,double Az,bool bFits,FPick& OutPick);
 // Whether the day's kept pick (Kept, packed) is taken again now: the lure decides and its place (LurePlace; empty: the case stands
 // aside) is not the kept one's place. By the place only: the circle's degrees moving never takes it again. Pure.
 SIGNAL47_API bool Repoint(bool bOn,bool bLureDecides,const FString& Kept,const FString& LurePlace);
 // The session's: tonight's lure as the case sees it (false: it does not decide).
 SIGNAL47_API bool LureNow(const FS47FreeformSession& F,FPick& OutPick);
 // N-27 (s47.case.SpineFirst): one pointer a night. On a night the beat table holds a place all night (SpinePlace; not the displayed row;
 // empty: none, the plan's order), the
 // case points at it as EWhy::Tonight when the control can be read there (bFits), else stands aside (an empty pick). True when the spine decides. Pure.
 SIGNAL47_API bool SpineOn();
 SIGNAL47_API bool SpineFirst(bool bOn,const FString& SpinePlace,bool bFits,FPick& OutPick);
 // The session's: tonight's spine place as the case sees it (false: it does not decide).
 SIGNAL47_API bool SpineNow(const FS47FreeformSession& F,FPick& OutPick);
 // A drift of more than this many metres overnight is a thing moved.
 inline constexpr double MovedM=1.;
 // Pure: a pick as it is kept ("tank;2;112": the place, why, and the bearing's degrees), and back (an unknown why: Heard).
 SIGNAL47_API FString Pack(const FPick& P);
 SIGNAL47_API FPick Unpack(const FString& Packed);
 // Pure: the plan id with its pick, the pick and the place back out of it (empty: none), and the id as the board shows it.
 SIGNAL47_API FString Tag(const FString& PlanId,const FPick& P);
 SIGNAL47_API FPick PickOf(const FString& PlanId);
 SIGNAL47_API FString PlaceOf(const FString& PlanId);
 SIGNAL47_API FString Shown(const FString& PlanId);
 // Pure: a place's title as the case says it: the event places' own (FS47EventPlaces, as the radio says them: where, never what).
 SIGNAL47_API FString TitleFor(const FString& Place);
 // Pure: whether the magnetometer control can be read at a place (one of the land's with an event-place title, not at SARO, with a
 // survey reading).
 SIGNAL47_API bool Fits(const FString& Place);
 // Pure: whether a kept finding is the magnetometer read at Place ("place_<id>_needle").
 SIGNAL47_API bool Answers(const FString& FindingId,const FString& Place);
 // Pure: out there within HoldM of the place (Metres < 0: not known), the night watch is held.
 inline constexpr double HoldM=1000.;
 inline bool Holds(double Metres){return Metres>=0&&Metres<=HoldM;}
 // Pure: the words. Title: the place's title; BackBy: tonight's night watch's hour (seconds, < 0: none); bControl: the magnetometer
 // control of the tested board (read there and nowhere else), else the simple board's question (bring in what is found there).
 SIGNAL47_API FString CardLine(const FPick& P,const FString& Title,double BackBy,bool bControl=false);
 SIGNAL47_API FString ElsewhereLine(const FString& Title);
 // The session's: what the control would point at now, and the place the planned control points at (empty: none or switched off).
 SIGNAL47_API FPick PickFor(const FS47FreeformSession& F);
 SIGNAL47_API FPick PlannedPick(const FS47FreeformSession& F);
 SIGNAL47_API FString PlannedPlace(const FS47FreeformSession& F);
 // The card line for the planned control (empty: none), with tonight's night watch hour.
 SIGNAL47_API FString PlannedLine(const FS47FreeformSession& F);
 // Pure: whether a witness statement was given on 1420 (its Who, as FS47RadioTips keeps it).
 SIGNAL47_API bool OnAir(const FString& Who);
 // Earl's recorded words (exactly the Night Line's rx_sheriff, so its clip plays), and the text that goes with them.
 SIGNAL47_API const TCHAR* OnAirText();
 inline const TCHAR* const OnAirClip=TEXT("NL_rx_sheriff");
 SIGNAL47_API FString ToastText(const FString& Who,const FString& Title);
 SIGNAL47_API FString LogText(const FString& Who,const FString& Title,bool bHeard);
 inline constexpr double SoonerS=45.;
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
