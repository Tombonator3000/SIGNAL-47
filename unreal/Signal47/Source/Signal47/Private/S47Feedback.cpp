#include "S47Feedback.h"
#include "S47PhotoOwn.h"

// FEEL-TIERS-20261117: see the header. The table is the one place that says which event weighs what.
namespace S47Feedback
{
	ETier TierOf(EEvent E)
	{
		switch (E)
		{
		case EEvent::Hunch: case EEvent::ChartCollected: case EEvent::KitByPost: case EEvent::SampleJar: case EEvent::SavedManual: return ETier::Receipt;
		case EEvent::RecordingStarted: case EEvent::AnomalyDetected: case EEvent::AnomalyOnTape: case EEvent::ChartQueued: case EEvent::Filed:
		case EEvent::NewCase: case EEvent::WeekReview: case EEvent::MorningSheet: return ETier::Phase;
		case EEvent::FirstShiftComplete: case EEvent::FirstOfKind: case EEvent::WeekFirstOfKind: case EEvent::FirstMissionFiled: case EEvent::FirstWeekReview: return ETier::Milestone;
		default: return ETier::Info;
		}
	}
	const TCHAR* Name(EEvent E)
	{
		static const TCHAR* const Names[] = { TEXT("hunch"), TEXT("recording started"), TEXT("anomaly detected"), TEXT("anomaly on tape"), TEXT("chart queued"),
			TEXT("chart collected"), TEXT("filed"), TEXT("new case"), TEXT("first shift complete"), TEXT("first of its kind"), TEXT("week's first of its kind"),
			TEXT("first mission filed"), TEXT("first weekly review"), TEXT("weekly review"), TEXT("morning sheet"), TEXT("kit by post"), TEXT("sample jar"),
			TEXT("saved (menu)"), TEXT("saved (auto)") };
		static_assert(UE_ARRAY_COUNT(Names) == int32(EEvent::Count), "one name per event");
		return int32(E) < int32(EEvent::Count) ? Names[int32(E)] : TEXT("?");
	}
	float ToastSecs(ETier T) { return T == ETier::Receipt ? 3.f : T == ETier::Milestone ? 0.f : 5.f; }
	FString SavedLine(bool bManual) { return bManual ? FString(TEXT("Saved.")) : FString(); }
	FString RecordPayLine(int32 Paid, bool bSideSaidIt)
	{
		return Paid <= 0 || bSideSaidIt ? FString() : FString::Printf(TEXT("Field record kept. $%d from the field allowance."), Paid);
	}
	FString PhotoLine(bool bFirstToday, int32 Left)
	{
		Left = FMath::Max(0, Left);
		if (bFirstToday && S47PhotoOwn::PayAtOps()) return FString::Printf(TEXT("PHOTO LAB: Develop this exposure at the wet bench, then file it for pay at the OPS PC. %d frames left."), Left); // PAY-AT-OPS-20261127
		if (bFirstToday) return S47PhotoOwn::PayAtBench() ? FString::Printf(TEXT("PHOTO LAB: Develop this exposure at the wet bench. It is paid there. %d frames left."), Left) // PLAY-1126-11
			: FString::Printf(TEXT("PHOTO LAB: Develop this exposure at the wet bench before submitting it at OPS. %d frames left."), Left);
		if (Left == 0) return TEXT("That was the last frame on the roll.");
		if (Left == 1) return TEXT("1 frame left.");
		if (Left == 5) return TEXT("5 frames left.");
		return FString();
	}
	TArray<EHint> Hints(const FHintFacts& F)
	{
		TArray<EHint> H;
		if (F.bDriving) { H.Add(EHint::Ignition); if (F.bWalkie) H.Add(EHint::Walkie); }
		else if (F.bCameraUp) { H.Add(EHint::Shutter); H.Add(EHint::Zoom); H.Add(EHint::Lower); }
		else
		{
			// from day 2 in Freeform the player knows NOTEBOOK and PAUSE; they come back only after standing still a while
			const bool bBasics = !F.bFreeform || F.Day <= 1 || F.Still >= StillForHints;
			if (bBasics) H.Add(EHint::Notebook);
			if (F.bBoard && !F.bFreeform) H.Add(EHint::Board);
			if (F.bLight) H.Add(EHint::Light);
			if (F.bWalkie) H.Add(EHint::Walkie);
			if (bBasics) H.Add(EHint::Pause);
		}
		return H;
	}

	bool SelfTest(TArray<FString>& Lines)
	{
		bool bOk = true;
		auto Check = [&](bool b, const FString& What) { Lines.Add(FString(b ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("FEEL-TIERS: ") + What); bOk &= b; };
		// the table, event by event
		struct FRow { EEvent E; ETier T; };
		const FRow Table[] = {
			{ EEvent::Hunch, ETier::Receipt }, { EEvent::ChartCollected, ETier::Receipt }, { EEvent::KitByPost, ETier::Receipt }, { EEvent::SampleJar, ETier::Receipt }, { EEvent::SavedManual, ETier::Receipt },
			{ EEvent::RecordingStarted, ETier::Phase }, { EEvent::AnomalyDetected, ETier::Phase }, { EEvent::AnomalyOnTape, ETier::Phase }, { EEvent::ChartQueued, ETier::Phase },
			{ EEvent::Filed, ETier::Phase }, { EEvent::NewCase, ETier::Phase }, { EEvent::WeekReview, ETier::Phase }, { EEvent::MorningSheet, ETier::Phase },
			{ EEvent::FirstShiftComplete, ETier::Milestone }, { EEvent::FirstOfKind, ETier::Milestone }, { EEvent::WeekFirstOfKind, ETier::Milestone },
			{ EEvent::FirstMissionFiled, ETier::Milestone }, { EEvent::FirstWeekReview, ETier::Milestone }, { EEvent::SavedAuto, ETier::Info } };
		static_assert(UE_ARRAY_COUNT(Table) == int32(EEvent::Count), "every event in the table");
		for (const FRow& R : Table)
		{
			static const TCHAR* const TierName[] = { TEXT("info"), TEXT("receipt"), TEXT("phase"), TEXT("milestone") };
			Check(TierOf(R.E) == R.T, FString::Printf(TEXT("%s is a %s"), Name(R.E), TierName[int32(R.T)]));
		}
		Check(ToastSecs(ETier::Receipt) == 3.f && ToastSecs(ETier::Info) == 5.f && MilestoneHold == 2.0, TEXT("a receipt stands 3 s, a plain line 5 s; a milestone holds the rest 2 s"));
		Check(SavedLine(true) == TEXT("Saved.") && SavedLine(false).IsEmpty() && SavedSecs == 2.f, TEXT("«Saved.» 2 s after a save from the menu, nothing after an autosave"));
		// 6: no second pay line
		Check(RecordPayLine(5, true).IsEmpty() && RecordPayLine(0, false).IsEmpty() && RecordPayLine(5, false).Contains(TEXT("$5")), TEXT("a field record paid through EarnSide says no second pay line"));
		// 7: the photo line
		Check(PhotoLine(true, 11).StartsWith(TEXT("PHOTO LAB")) && PhotoLine(false, 11).IsEmpty() && PhotoLine(false, 7).IsEmpty(), TEXT("the lab's instruction only on the day's first frame"));
		Check(PhotoLine(false, 5) == TEXT("5 frames left.") && PhotoLine(false, 1) == TEXT("1 frame left.") && PhotoLine(false, 0).Contains(TEXT("last")) && PhotoLine(true, 0).StartsWith(TEXT("PHOTO LAB")),
			TEXT("later frames speak only at 5, 1 and 0 left"));
		Check(LastFrame(0) && !LastFrame(1), TEXT("the last frame is the roll's end"));
		// 12: the hints by context
		FHintFacts F; F.bFreeform = true; F.Day = 1; F.bLight = true;
		Check(Hints(F) == TArray<EHint>({ EHint::Notebook, EHint::Light, EHint::Pause }), TEXT("day 1 on foot: notebook, light, pause"));
		F.Day = 2; Check(Hints(F) == TArray<EHint>({ EHint::Light }), TEXT("day 2 on foot: no notebook or pause"));
		F.Still = 10.5; Check(Hints(F) == TArray<EHint>({ EHint::Notebook, EHint::Light, EHint::Pause }), TEXT("day 2 standing still 10 s: notebook and pause come back"));
		F.Still = 0; F.bWalkie = true; Check(Hints(F).Contains(EHint::Walkie) && !Hints(F).Contains(EHint::Pause), TEXT("the walkie's key once it is carried"));
		F.bDriving = true; Check(Hints(F) == TArray<EHint>({ EHint::Ignition, EHint::Walkie }), TEXT("in the truck: the ignition (and the walkie)"));
		F.bDriving = false; F.bCameraUp = true; Check(Hints(F) == TArray<EHint>({ EHint::Shutter, EHint::Zoom, EHint::Lower }), TEXT("camera raised: shutter, zoom, lower"));
		FHintFacts S; S.bBoard = true; S.Day = 5; Check(Hints(S) == TArray<EHint>({ EHint::Notebook, EHint::Board, EHint::Pause }), TEXT("Story keeps notebook, board and pause"));
		return bOk;
	}
}
