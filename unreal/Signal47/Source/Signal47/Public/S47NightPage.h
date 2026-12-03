#pragma once
#include "CoreMinimal.h"
#include "S47Gaze.h"
#include "S47NightTally.h"

class FS47DevEvents;
class US47Main;

// NIGHT-PAGE-20261203 (Docs/Design/World/NattForNatt/PLAN.md item 12): F10 "Tonight (N)", one page over the night's loud acts in clock order.
// Dev only (no player text, nothing saved, no behaviour in play). Each row joins what the books already keep:
//   S47NightTally::Events   the clock an act started and ended at (kept only for this page; empty with s47.night.OneTally 0)
//   S47LoudSlots::Tonight   claimed / exempt / refused (a claim with no tally event, or a refusal, has no clock and comes last)
//   S47Gaze::Records        the gaze verdict, seconds and distance of the watched thing, and its place
//   S47Gaze::PhotoSeenDuring  a photo-seen mark: a photograph proved the watched thing (PLAN item 7, s47.photo.GazeProof)
// The header line: Near now (S47OneNear), the Hive's retreat debt owed tonight, loud slots used of total. Collect and Format are pure.
namespace S47NightPage
{
	enum class EClaim : uint8 { None, Claimed, Exempt, Refused };
	struct FRow
	{
		double Start = -1, End = -1; // world clocks (under 0: none kept)
		FString Sys, Id, Place;
		EClaim Claim = EClaim::None;
		bool bStarted = false, bEnded = false, bGaze = false, bPhoto = false;
		S47Gaze::EVerdict Verdict = S47Gaze::EVerdict::Missed;
		double Secs = 0, Dist = -1;
	};
	struct FInput
	{
		int32 Night = 0;
		TArray<S47NightTally::FEvent> Events;
		TArray<FString> Granted, Refused, ExemptKeys; // "sys:what" as S47LoudSlots::FNight keeps them
		TArray<S47Gaze::FRecord> Gaze;
		TArray<FString> Photo;
	};
	SIGNAL47_API FString ClockText(double WorldClock);  // "23:30", "--:--" when none
	SIGNAL47_API TArray<FRow> Build(const FInput& In);  // clock order; rows with no clock last, in the order the books gave them
	SIGNAL47_API FString RowLine(const FRow& R);
	SIGNAL47_API FString Header(int32 Night, const FString& Near, const FString& Debt, int32 Used, int32 Total);
	SIGNAL47_API TArray<FString> PageLines(const FInput& In, const FString& Near, const FString& Debt, int32 Used, int32 Total);

	SIGNAL47_API FInput Collect(); // the live books
	SIGNAL47_API TArray<FString> LiveLines();
	SIGNAL47_API void Add(FS47DevEvents& E, US47Main* M); // the F10 group "Tonight (N)"
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
