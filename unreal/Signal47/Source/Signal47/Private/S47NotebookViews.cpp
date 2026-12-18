// NOTEBOOK-VIEWS-20261118: -S47NotebookViews, the picture tour of every page of the TAB notebook for the designer, as S47VehicleViews
// is: a developer run on an isolated profile, case 0, never saved (-S47Freeform -S47Relaunched). First a mid-game night is made with
// the hooks the developer menu and the tests use, nothing a real save has: the clock moved only forward a day at a time
// (FS47FreeformSession::TestAdvance) to night 6, field records kept as the game keeps them (RecordEvidence: a CE-2 trace on night 4, a
// CE-3 visit at the door on night 6, Dale's and Dr. Ward's talks as FS47Predecessor::Mark records them), the waitress's talk
// (FS47Townsfolk::Gossip), one of Earl's calls heard (FS47RadioTips::MarkSaid) and two of the player's own night-log entries
// (FS47NightLog::LogOwn); the night's job cards are the day's own. Then each page is opened as the player opens it (US47UI::NbTab, then
// US47Flow::OpenNotebook; TONIGHT is the pause menu's card, US47Flow::OpenPause), held as a pause menu holds the clock, and shot at the
// window's full resolution with the interface. It ends the game itself after the last complete PNG (signature and IEND);
// -S47NotebookViewsNoExit keeps it open.
//   -S47Freeform -S47Relaunched -S47NotebookViews -S47NotebookViewsDir=<dir> -UserDir=<isolated dir> -unattended
#include "S47NotebookViews.h"
#include "S47HUD.h"
#include "S47Audio.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47NightLog.h"
#include "S47RadioTips.h"
#include "S47Score.h"
#include "S47Startup.h"
#include "S47Story.h"
#include "S47Townsfolk.h"
#include "S47UI.h"
#include "S47Web.h"
#include "S47World.h"
#include "Engine/World.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47NotebookViews, Log, All);

namespace S47NotebookViewsLocal
{
	// A screenshot request is asynchronous: wait for the PNG's signature and its closing IEND (as S47VehicleViews does).
	bool PngWritten(const FString& Path)
	{
		TUniquePtr<IFileHandle> File(FPlatformFileManager::Get().GetPlatformFile().OpenRead(*Path, true));
		if (!File || File->Size() < 20) return false;
		static const uint8 Signature[] = { 137, 80, 78, 71, 13, 10, 26, 10 };
		static const uint8 End[] = { 0, 0, 0, 0, 73, 69, 78, 68, 174, 66, 96, 130 };
		uint8 Header[8], Tail[12];
		return File->Read(Header, sizeof(Header)) && File->Seek(File->Size() - int64(sizeof(Tail))) && File->Read(Tail, sizeof(Tail))
			&& FMemory::Memcmp(Header, Signature, sizeof(Header)) == 0 && FMemory::Memcmp(Tail, End, sizeof(Tail)) == 0;
	}

	// The pages: the notebook's tab id (SS47Notebook: "tasks" is NOW; "people" WHO & WHAT with THEM; "events" and "people" are sections
	// of KNOWLEDGE), or empty for the pause menu's TONIGHT card. Freeform has no case board of its own (D46-20261110: the map).
	struct FPage { const TCHAR* Name; const TCHAR* Tab; };
	const FPage Pages[] = {
		{ TEXT("now"), TEXT("tasks") },
		{ TEXT("tonight"), TEXT("") },
		{ TEXT("knowledge"), TEXT("findings") },
		{ TEXT("who-what"), TEXT("people") },
		{ TEXT("events"), TEXT("events") },
		{ TEXT("documents"), TEXT("papers") },
		{ TEXT("album"), TEXT("photos") },
		{ TEXT("kit"), TEXT("kit") },
		{ TEXT("map"), TEXT("map") },
		{ TEXT("guide"), TEXT("guide") },
		{ TEXT("controls"), TEXT("controls") },
	};
	constexpr int32 PageCount = int32(UE_ARRAY_COUNT(Pages));
	constexpr int32 SettleFrames = 20;
	constexpr int32 NightWanted = 6;

	enum class EPhase : uint8 { Setup, Open, Settle, Shot };
	struct FState
	{
		int32 Index = 0, Step = 0, Restarts = 0;
		EPhase Phase = EPhase::Setup;
		FString Dir, Pending;
		double Since = 0, RequestedAt = 0, HeldClock = 0;
		uint64 SinceFrame = 0;
		bool bDone = false, bExit = true, bPauseOpen = false;
		FTimerHandle Timer;
	};
	void Hold(US47Main* M, bool bOn) { M->bPausedByMenu = bOn; M->Story->SetPaused(bOn); }
	// Forward to Hour on the day the clock is in (never back): the night's hours after midnight count as the next day's.
	void AdvanceTo(FS47FreeformSession& F, double Hour)
	{
		const double D = Hour * 3600 - FMath::Fmod(F.Clock(), 86400.);
		if (D > 0) F.TestAdvance(D);
	}
	// The pause menu as OpenPause leaves it, given back: the menu shut, the sound and the score on, the world running.
	void ShutPause(US47Main* M, FState& S)
	{
		if (!S.bPauseOpen) return;
		S.bPauseOpen = false;
		if (M->UI) M->UI->Close(true);
		M->bPausedByMenu = false;
		if (M->Audio) M->Audio->Suspend(false);
		if (M->Score) M->Score->Pause(false);
		if (M->Hud) UGameplayStatics::SetGamePaused(M->Hud, false);
	}
}
namespace SNV = S47NotebookViewsLocal;

void S47BeginNotebookViews(AS47Web* W)
{
	if (!W || !FParse::Param(FCommandLine::Get(), TEXT("S47NotebookViews"))) return;
	const TSharedRef<SNV::FState> State = MakeShared<SNV::FState>();
	State->bExit = !FParse::Param(FCommandLine::Get(), TEXT("S47NotebookViewsNoExit"));
	if (!FParse::Value(FCommandLine::Get(), TEXT("S47NotebookViewsDir="), State->Dir) || State->Dir.IsEmpty())
		State->Dir = FPaths::ProjectSavedDir() / TEXT("NotebookViews") / FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"));
	const TWeakObjectPtr<AS47Web> Self = W;
	W->GetWorldTimerManager().SetTimer(State->Timer, [Self, State]
	{
		if (State->bDone) return;
		AS47Web* Web = Self.Get();
		US47Main* M = Web ? US47Main::Get(Web) : nullptr;
		if (!M || !M->Flow || !M->Story || !M->World || !M->Player || !M->UI) return;
		auto Finish = [State, Web, M](bool bPass, const FString& Why)
		{
			State->bDone = true;
			Web->GetWorldTimerManager().ClearTimer(State->Timer);
			SNV::ShutPause(M, *State);
			if (M->ModalOpen()) M->UI->Close(true);
			SNV::Hold(M, false);
			if (bPass) { UE_LOG(LogS47NotebookViews, Display, TEXT("S47: notebook views PASS %d pictures in %s; developer fixtures only, never saved"), SNV::PageCount, *State->Dir); }
			else { UE_LOG(LogS47NotebookViews, Error, TEXT("S47: notebook views FAIL %s"), *Why); }
			if (State->bExit) { if (bPass) FPlatformMisc::RequestExit(false); else FPlatformMisc::RequestExitWithStatus(false, 1); }
		};
		const double Now = FPlatformTime::Seconds();
		// a requested picture: nothing changes until it is completely on disk
		if (!State->Pending.IsEmpty())
		{
			if (SNV::PngWritten(State->Pending))
			{
				UE_LOG(LogS47NotebookViews, Display, TEXT("S47: notebook picture written %s"), *State->Pending);
				State->Pending.Empty();
				SNV::ShutPause(M, *State);
				if (M->ModalOpen()) M->UI->Close(true);
				++State->Index; State->Phase = SNV::EPhase::Open;
				if (State->Index >= SNV::PageCount) Finish(true, TEXT("complete"));
			}
			else if (Now - State->RequestedAt > 15) Finish(false, TEXT("a requested PNG was not completely written within 15 seconds"));
			return;
		}
		if (S47Startup::Blocking() || M->Flow->bStarting || M->World->bBusy || M->Mode != US47Main::EMode::Play) return;
		FString UserDir;
		if (!M->Flow->bDevRun || M->Flow->CaseId != 0 || !FParse::Value(FCommandLine::Get(), TEXT("UserDir="), UserDir)
			|| !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(M->Flow->Saves.Dir), FPaths::ConvertRelativePathToFull(UserDir)))
		{
			Finish(false, TEXT("requires an isolated unsaved developer profile (-UserDir=)"));
			return;
		}
		FS47FreeformSession* Ses = M->IsFreeform() ? M->Freeform.Get() : nullptr;
		if (!Ses || !Ses->Active())
		{
			Finish(false, TEXT("requires a Freeform developer session (add -S47Freeform -S47Relaunched)"));
			return;
		}

		if (State->Phase == SNV::EPhase::Setup)
		{
			// one step a tick, the world running between: the night made as it would have come, a day at a time
			if (M->ModalOpen()) M->UI->Close(true);
			SNV::Hold(M, false);
			const auto Say = [M, Ses](const TCHAR* What) { UE_LOG(LogS47NotebookViews, Display, TEXT("S47: notebook views setup: %s, day %d %s"), What, Ses->Day(), *M->Story->ClockText()); };
			switch (State->Step)
			{
			case 0: // to night 4, a day at a time
				if (Ses->Day() < 4) { if (!Ses->TestAdvance(86400.)) { Finish(false, TEXT("the clock would not move a day forward")); return; } Say(TEXT("a day on")); return; }
				SNV::AdvanceTo(*Ses, 22.0);
				Ses->RecordEvidence(TEXT("lights_trace_landing_d4"), TEXT("At 22:00 on the flat east of the road: a ring of pressed caliche, four marks pressed in, the brush scorched on one side. Nothing there by day."));
				Ses->RecordEvidence(TEXT("reyes_talk_dale_logs"), TEXT("Dale on the walkie: keep the logs straight, every line, the time on every line. Somebody reads them."));
				if (Ses->Townsfolk) Ses->Townsfolk->Gossip(TEXT("waitress"));
				Say(TEXT("night 4: a trace (CE-2), Dale's talk, the waitress"));
				++State->Step; return;
			case 1: // to night 5
				if (Ses->Day() < SNV::NightWanted - 1) { if (!Ses->TestAdvance(86400.)) { Finish(false, TEXT("the clock would not move a day forward")); return; } Say(TEXT("a day on")); return; }
				++State->Step; return;
			case 2: // night 6, 21:40: Dr. Ward's talk, one of Earl's calls, a light the player wrote down
				Ses->TestAdvance(86400. - 20 * 60.);
				Ses->RecordEvidence(TEXT("reyes_talk_ward_review"), TEXT("Dr. Ward on the phone: the weekly sheet by Friday, signed. She did not ask what was on it."));
				if (Ses->Tips && FS47RadioTips::AmCalls().Num() && FS47RadioTips::AmCalls()[0].Id) Ses->Tips->MarkSaid(FS47RadioTips::AmCalls()[0].Id);
				if (Ses->NightLog) Ses->NightLog->LogOwn(0, 0);
				Say(TEXT("night 6: Ward's talk, Earl's call, an own entry"));
				++State->Step; return;
			case 3: // 23:10: someone at the door (CE-3), a sound written down
				Ses->TestAdvance(90 * 60.);
				Ses->RecordEvidence(TEXT("door-visit-6"), TEXT("At 23:10 the east door was tried from outside, twice. Nobody on the gravel when I looked. The handle cold."));
				if (Ses->NightLog && FS47NightLog::EventPhrases().Num() > 1) Ses->NightLog->LogOwn(1, 1);
				Say(TEXT("night 6: the door (CE-3), an own entry"));
				++State->Step; State->Since = Now; return;
			default: // a moment for the night's own lines to follow (the log, the cards), then the pages
				if (Now - State->Since < 2.0) return;
				if (Ses->Day() < SNV::NightWanted) UE_LOG(LogS47NotebookViews, Warning, TEXT("S47: notebook views: day %d, not night %d"), Ses->Day(), SNV::NightWanted);
				Say(TEXT("ready"));
				State->Phase = SNV::EPhase::Open;
				return;
			}
		}
		const SNV::FPage& Pg = SNV::Pages[State->Index];
		if (State->Phase == SNV::EPhase::Open)
		{
			// one tick: the page opened as the player opens it; nothing is shot in it
			SNV::ShutPause(M, *State);
			if (M->ModalOpen()) M->UI->Close(true);
			SNV::Hold(M, false);
			if (!*Pg.Tab)
			{
				M->Flow->OpenPause();
				State->bPauseOpen = true;
				// the menu's own pause stops the world and this timer with it: the world runs on, the clock held as the menu holds it
				if (M->Hud) UGameplayStatics::SetGamePaused(M->Hud, false);
				M->bPausedByMenu = true; M->Story->SetPaused(true);
			}
			else
			{
				M->UI->NbTab = Pg.Tab;
				M->Flow->OpenNotebook();
				SNV::Hold(M, true);
			}
			State->HeldClock = Ses->Clock(); State->Restarts = 0;
			State->Since = Now; State->SinceFrame = GFrameCounter;
			State->Phase = SNV::EPhase::Settle;
			UE_LOG(LogS47NotebookViews, Display, TEXT("S47: notebook page %02d %s opened (tab %s), clock %s"), State->Index + 1, Pg.Name, *Pg.Tab ? Pg.Tab : TEXT("pause menu"), *M->Story->ClockText());
			return;
		}
		if (!M->ModalOpen()) { Finish(false, FString::Printf(TEXT("page %s did not open"), Pg.Name)); return; }
		if (*Pg.Tab && M->UI->NbTab != Pg.Tab) { Finish(false, FString::Printf(TEXT("the notebook opened on %s, not %s"), *M->UI->NbTab, Pg.Tab)); return; }
		if (FMath::Abs(Ses->Clock() - State->HeldClock) > 1)
		{
			if (++State->Restarts > 3) { Finish(false, TEXT("something keeps the Freeform clock running")); return; }
			State->HeldClock = Ses->Clock(); State->Since = Now; State->SinceFrame = GFrameCounter;
			return;
		}
		if (Now - State->Since < 1.5 || GFrameCounter - State->SinceFrame < SNV::SettleFrames) return;
		const FString Name = FString::Printf(TEXT("%02d-%s.png"), State->Index + 1, Pg.Name);
		const FString File = State->Dir / Name;
		IFileManager::Get().MakeDirectory(*State->Dir, true);
		if (IFileManager::Get().FileExists(*File)) { Finish(false, TEXT("refusing to overwrite a picture (give a new -S47NotebookViewsDir=)")); return; }
		M->UI->ClearToasts();
		FScreenshotRequest::RequestScreenshot(File, true, false);
		UE_LOG(LogS47NotebookViews, Display, TEXT("S47: notebook picture %s tab=%s clock=%s day=%d"), *Name, *Pg.Tab ? Pg.Tab : TEXT("pause"), *M->Story->ClockText(), Ses->Day());
		State->Pending = File; State->RequestedAt = Now;
		State->Phase = SNV::EPhase::Shot;
	}, .1f, true);
}
