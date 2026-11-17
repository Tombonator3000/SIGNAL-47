#pragma once
#include "CoreMinimal.h"

// FEEL-TIERS-20261117 (the game-feel critic, 16 Nov: every word went through the same silent five-second toast, «Hunch noted» as
// much as «FIRST SHIFT COMPLETE»). Three weights of word, and which event has which (TierOf; the self-test holds the table):
//  Receipt   a small answer: the click (or a paper, a small switch) and a 3-second line
//  Phase     the work has moved on a step: the rack switch, the terminal's chip 1320 to 1760 Hz, and the objective read again
//  Milestone the location card's three typed lines, lock_confirm and the pay stamp; other toasts wait 2 s behind it
// Info is the old toast (5 s, no sound), for the many plain lines that are neither.
namespace S47Feedback
{
	enum class ETier : uint8 { Info, Receipt, Phase, Milestone };
	enum class EEvent : uint8
	{
		Hunch, RecordingStarted, AnomalyDetected, AnomalyOnTape, ChartQueued, ChartCollected, Filed, NewCase,
		FirstShiftComplete, FirstOfKind, WeekFirstOfKind, FirstMissionFiled, FirstWeekReview, WeekReview, MorningSheet,
		KitByPost, SampleJar, SavedManual, SavedAuto, Count
	};
	SIGNAL47_API ETier TierOf(EEvent E);
	SIGNAL47_API const TCHAR* Name(EEvent E);
	SIGNAL47_API float ToastSecs(ETier T);          // Receipt 3, Info and Phase 5, Milestone 0 (the card says it)
	inline constexpr double MilestoneHold = 2.0;     // other toasts wait this long behind a milestone's card
	inline constexpr float SavedSecs = 2.f;          // «Saved.» after a save from the menu; nothing after an autosave
	SIGNAL47_API FString SavedLine(bool bManual);    // empty for an autosave

	// 6: a field record that pays through EarnSide: EarnSide's own line already says the amount, so the record says nothing more
	SIGNAL47_API FString RecordPayLine(int32 Paid, bool bSideSaidIt);

	// 7: the line after a frame in Freeform. The lab's instruction only on the day's first frame; after it only «N left» at 5, 1 and
	// 0 left (empty otherwise). LastFrame: the roll is spent (the shutter's heavier, slower click).
	SIGNAL47_API FString PhotoLine(bool bFirstToday, int32 Left);
	inline bool LastFrame(int32 Left) { return Left <= 0; }

	// 12: which key hints the HUD shows, by what the player is doing
	enum class EHint : uint8 { Notebook, Board, Light, Pause, Ignition, Shutter, Zoom, Lower, Walkie };
	struct FHintFacts
	{
		bool bFreeform = false, bDriving = false, bCameraUp = false, bFlash = false, bWalkie = false, bLight = false, bBoard = false;
		int32 Day = 1;
		double Still = 0;   // seconds the player has stood still
	};
	inline constexpr double StillForHints = 10.0;
	SIGNAL47_API TArray<EHint> Hints(const FHintFacts& F);

	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
