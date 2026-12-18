// TOWN-REMODEL-20261118: -S47TownRemodelViews, the picture tour of the rebuilt Caliche buildings that stand (S47TownRemodel), for
// the critics and for Tom, as S47VehicleViews and S47NotebookViews are: a developer run on an isolated profile, case 0, never saved
// (-S47Freeform -S47Relaunched). Each standing building from the street (straight on, from the north and the south, at the door), from
// its yard, every room from two corners and the contract's own views; all of it at noon first and then at 22:00 (the clock only goes
// forward). The eye is the player's, on the floor the game gives it there, so a picture that is wrong is wrong in the game.
// It ends the game itself after the last complete PNG; -S47TownRemodelViewsNoExit keeps it open. No building standing is a failure.
//   -S47Freeform -S47Relaunched -S47TownRemodel=all -S47TownRemodelViews -S47TownRemodelViewsDir=<dir> -UserDir=<isolated dir> -unattended
#include "S47TownRemodel.h"
#include "S47CalicheAccess.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Startup.h"
#include "S47Story.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"
#include "RenderTimer.h"
#include "Misc/App.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "NiagaraComponent.h"
#include "UObject/UObjectIterator.h"
#include "ShaderCompiler.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47TownRemodelViews, Log, All);

namespace S47TownRemodelViewsLocal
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
	constexpr int32 SettleFrames = 12;
	enum class EPhase : uint8 { Place, Away, Settle, Shot };
	struct FState
	{
		TArray<S47TownRemodel::FTourView> Views;
		int32 Index = 0, Restarts = 0;
		EPhase Phase = EPhase::Place;
		FString Dir, Pending;
		double Since = 0, RequestedAt = 0, HeldClock = 0, Hold = 2.5, ShaderWait = 0;
		uint64 SinceFrame = 0;
		bool bDone = false, bExit = true, bListed = false, bHadCinematic = false, bPrevCinematic = false, bTurned = false;
			FTimerHandle Timer;
			// Look lift (18 Nov): the numbers of each view, sampled over the last second of its settling (one row per picture in perf.json).
			double SumFrame = 0, SumGame = 0, SumDraw = 0, SumGpu = 0, WorstFrame = 0; uint64 LastFrame = 0; int32 Samples = 0;
			TArray<FString> Rows;
		};
		constexpr double PerfWindow = 1.0;
		FString PerfRow(FState& S, const FString& Name)
		{
			FTextureMemoryStats Memory; if (GDynamicRHI) RHIGetTextureMemoryStats(Memory);
			const double N = FMath::Max(S.Samples, 1);
			int32 Lit = 0, Shadowed = 0, Glows = 0; FString Per;
			for (const S47TownRemodel::FLightCount& C : S47TownRemodel::LightCounts())
			{
				Lit += C.Lit; Shadowed += C.Shadowed; Glows += C.Glows;
				Per += FString::Printf(TEXT("%s\"%s\": [%d, %d, %d]"), Per.IsEmpty() ? TEXT("") : TEXT(", "), *C.Id, C.Lit, C.Shadowed, C.Glows);
			}
			int32 Fx = 0; for (TObjectIterator<UNiagaraComponent> It; It; ++It) if (It->IsActive() && It->GetWorld() && It->GetWorld()->IsGameWorld()) ++Fx;
			const FString Row = FString::Printf(TEXT("{\"view\": \"%s\", \"samples\": %d, \"frame_ms\": %.2f, \"worst_ms\": %.2f, \"game_ms\": %.2f, \"draw_ms\": %.2f, \"gpu_ms\": %.2f, \"tex_streaming_mb\": %lld, \"tex_nonstreaming_mb\": %lld, \"pool_mb\": %lld, \"dedicated_mb\": %lld, \"lights_lit\": %d, \"lights_shadowed\": %d, \"glows\": %d, \"niagara_active\": %d, \"per_building\": {%s}}"),
				*Name, S.Samples, S.SumFrame / N, S.WorstFrame, S.SumGame / N, S.SumDraw / N, S.SumGpu / N,
				(long long)(Memory.StreamingMemorySize / (1024 * 1024)), (long long)(Memory.NonStreamingMemorySize / (1024 * 1024)), (long long)(Memory.TexturePoolSize / (1024 * 1024)), (long long)(Memory.DedicatedVideoMemory / (1024 * 1024)),
				Lit, Shadowed, Glows, Fx, *Per);
			S.SumFrame = S.SumGame = S.SumDraw = S.SumGpu = S.WorstFrame = 0; S.Samples = 0;
			return Row;
		}
	void Hold(US47Main* M, bool bOn) { M->bPausedByMenu = bOn; M->Story->SetPaused(bOn); }
	// Forward to Hour: never back, and not round the clock when only a few minutes past it.
	void AdvanceTo(FS47FreeformSession& F, double Hour)
	{
		double D = Hour * 3600 - FMath::Fmod(F.Clock(), 86400.);
		if (D < -30 * 60.) D += 86400;
		if (D > 0) F.TestAdvance(D);
	}
}
namespace STV = S47TownRemodelViewsLocal;

void S47BeginTownRemodelViews(AS47Web* W)
{
	if (!W || !FParse::Param(FCommandLine::Get(), TEXT("S47TownRemodelViews"))) return;
	const TSharedRef<STV::FState> State = MakeShared<STV::FState>();
	State->bExit = !FParse::Param(FCommandLine::Get(), TEXT("S47TownRemodelViewsNoExit"));
	if (!FParse::Value(FCommandLine::Get(), TEXT("S47TownRemodelViewsDir="), State->Dir) || State->Dir.IsEmpty())
		State->Dir = FPaths::ProjectSavedDir() / TEXT("TownRemodelViews") / FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"));
	const TWeakObjectPtr<AS47Web> Self = W;
	W->GetWorldTimerManager().SetTimer(State->Timer, [Self, State]
	{
		if (State->bDone) return;
		AS47Web* Web = Self.Get();
		US47Main* M = Web ? US47Main::Get(Web) : nullptr;
		if (!M || !M->Flow || !M->Story || !M->World || !M->Player) return;
		auto Finish = [State, Web, M](bool bPass, const FString& Why)
		{
			State->bDone = true;
			Web->GetWorldTimerManager().ClearTimer(State->Timer);
			STV::Hold(M, false);
			if (State->bHadCinematic) M->Story->SetCinematic(State->bPrevCinematic);
			if (!State->Rows.IsEmpty()) FFileHelper::SaveStringToFile(TEXT("[\n") + FString::Join(State->Rows, TEXT(",\n")) + TEXT("\n]\n"), *(State->Dir / TEXT("perf.json")));
			if (bPass) { UE_LOG(LogS47TownRemodelViews, Display, TEXT("S47: town remodel views PASS %d pictures in %s; camera fixtures only"), State->Views.Num(), *State->Dir); }
			else { UE_LOG(LogS47TownRemodelViews, Error, TEXT("S47: town remodel views FAIL %s"), *Why); }
			if (State->bExit) { if (bPass) FPlatformMisc::RequestExit(false); else FPlatformMisc::RequestExitWithStatus(false, 1); }
		};
		const double Now = FPlatformTime::Seconds();
		// a requested picture: nothing changes until it is completely on disk
		if (!State->Pending.IsEmpty())
		{
			if (STV::PngWritten(State->Pending))
			{
				UE_LOG(LogS47TownRemodelViews, Display, TEXT("S47: town remodel picture written %s"), *State->Pending);
				State->Pending.Empty();
				++State->Index; State->Phase = STV::EPhase::Place;
				if (State->Index >= State->Views.Num()) Finish(true, TEXT("complete"));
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
		if (!State->bListed)
		{
			State->bListed = true;
			State->Views = S47TownRemodel::TourViews();
			// -S47TownRemodelViewsOnly=door,control,-0100: only the views whose name has one of these in it (a quick second look).
			if (FString Only; FParse::Value(FCommandLine::Get(), TEXT("S47TownRemodelViewsOnly="), Only, false))
			{
				TArray<FString> Keys; Only.ParseIntoArray(Keys, TEXT(","));
				State->Views.RemoveAll([&Keys](const S47TownRemodel::FTourView& V) { for (const FString& K : Keys) if (V.Name.Contains(K)) return false; return true; });
			}
			FString Standing;
			for (const FString& Id : S47TownRemodel::Ids()) if (S47TownRemodel::On(Id)) Standing += (Standing.IsEmpty() ? TEXT("") : TEXT(", ")) + Id;
			if (State->Views.IsEmpty()) { Finish(false, TEXT("no rebuilt building stands (add -S47TownRemodel=cinema,radio,feed,sheriff or all; a missing contract or mesh keeps the old building, see the log)")); return; }
			UE_LOG(LogS47TownRemodelViews, Display, TEXT("S47: town remodel views: %d pictures of %s"), State->Views.Num(), *Standing);
		}
		const S47TownRemodel::FTourView& V = State->Views[State->Index];
		if (!State->bHadCinematic) { State->bPrevCinematic = M->Story->IsCinematic(); State->bHadCinematic = true; }
		// The hour moves with the back turned. The town's day never swaps a body in or out in the player's sight (S47TownDay: Earl at
		// his console, the ON AIR lamps with him), so a clock moved while the eye is on the building would leave it as it was.
		const bool bHourMoves = State->Index == 0 || State->Views[State->Index - 1].Hour != V.Hour;
		if (State->Phase == STV::EPhase::Place && bHourMoves && !State->bTurned)
		{
			if (M->ModalOpen() && M->UI) M->UI->Close(true);
			if (M->World->bDriving) M->World->StopDriving();
			if (M->World->Area != TEXT("diner")) M->World->Enter(TEXT("diner"));
			// From the street view's own place (well over eight metres out), looking the other way.
			M->Player->Place(V.Feet.X, V.Feet.Z, 0);
			const double Dx = V.Look.X - M->Player->Pos.X, Dz = V.Look.Z - M->Player->Pos.Z;
			M->Player->Yaw = FMath::Atan2(Dx, Dz);
			STV::Hold(M, false);
			STV::AdvanceTo(*Ses, V.Hour);
			State->bTurned = true; State->Since = Now; State->Phase = STV::EPhase::Away;
			return;
		}
		if (State->Phase == STV::EPhase::Away)
		{
			if (Now - State->Since < 3.0) return; // (the day's own step, with the clock running)
			State->Phase = STV::EPhase::Place;
		}
		if (State->Phase == STV::EPhase::Place)
		{
			State->bTurned = false;
			// one tick: area, eye and hour; nothing is shot in it
			if (M->ModalOpen() && M->UI) M->UI->Close(true);
			M->Story->SetCinematic(true);
			if (M->World->bDriving) M->World->StopDriving();
			// (Caliche is walked in the diner's area: S47GraphicsReview's town cameras)
			const bool bAreaChanged = M->World->Area != TEXT("diner");
			if (bAreaChanged) M->World->Enter(TEXT("diner"));
			// The floor under the feet first (a room over another: the walker takes the one not more than a metre over where it stands).
			if (FMath::IsFinite(V.Feet.Y)) M->Player->FloorY = V.Feet.Y;
			M->Player->Place(V.Feet.X, V.Feet.Z, 0);
			const double Dx = V.Look.X - M->Player->Pos.X, Dz = V.Look.Z - M->Player->Pos.Z;
			M->Player->Yaw = FMath::Atan2(-Dx, -Dz);
			M->Player->Pitch = FMath::Clamp(FMath::Atan2(V.Look.Y - (M->Player->FloorY + M->Player->Eye), FMath::Sqrt(Dx * Dx + Dz * Dz)), -1.2, 1.2);
			STV::Hold(M, true);
			STV::AdvanceTo(*Ses, V.Hour);
			// (look2: the town runtime once with the eye where it now stands, though the game is held: what depends on the player's
			// place (the room lights' shadows near a building, the effects' nearest few, the haze) is as the player would have it)
			S47TownRemodel::Update(M);
			State->HeldClock = Ses->Clock(); State->Restarts = 0;
			// (the first view of an area and the first after the hour has moved take longer: streaming, the sky, Lumen)
			const bool bHourMoved = State->Index == 0 || State->Views[State->Index - 1].Hour != V.Hour;
			// (the very first: the area's title card and the shaders too)
			State->Hold = (State->Index == 0 ? 16.0 : bAreaChanged || bHourMoved ? 6.0 : 2.0) + STV::PerfWindow; State->Since = Now; State->SinceFrame = GFrameCounter;
			State->Samples = 0; State->SumFrame = State->SumGame = State->SumDraw = State->SumGpu = State->WorstFrame = 0;
			State->Phase = STV::EPhase::Settle;
			UE_LOG(LogS47TownRemodelViews, Display, TEXT("S47: town remodel view %02d %s placed at %.2f %.2f (asked %.2f %.2f), floor %.3f%s, clock %s"), State->Index + 1, *V.Name,
				M->Player->Pos.X, M->Player->Pos.Z, V.Feet.X, V.Feet.Z, M->Player->FloorY,
				FMath::IsFinite(V.Feet.Y) && FMath::Abs(M->Player->FloorY - V.Feet.Y) > .05 ? TEXT(" (NOT the floor asked for)") : TEXT(""), *M->Story->ClockText());
			return;
		}
		// the hour held: a clock that moves holds it again and starts the settling again, never in a shot's tick
		if (FMath::Abs(Ses->Clock() - State->HeldClock) > 1)
		{
			if (++State->Restarts > 3) { Finish(false, TEXT("something keeps the Freeform clock running (a panel, the director camera?)")); return; }
			STV::Hold(M, true);
			State->HeldClock = Ses->Clock(); State->Since = Now; State->SinceFrame = GFrameCounter;
			return;
		}
		// (the timer ticks at 0.1 s; each tick reads the frame just drawn: the engine's own frame, game, draw and GPU times)
		if (Now - State->Since >= State->Hold - STV::PerfWindow && GFrameCounter != State->LastFrame)
		{
			State->LastFrame = GFrameCounter;
			const double Frame = FApp::GetDeltaTime() * 1000;
			State->SumFrame += Frame; State->WorstFrame = FMath::Max(State->WorstFrame, Frame);
			State->SumGame += FPlatformTime::ToMilliseconds(GGameThreadTime); State->SumDraw += FPlatformTime::ToMilliseconds(GRenderThreadTime);
			State->SumGpu += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()); ++State->Samples;
		}
		if (Now - State->Since < State->Hold || GFrameCounter - State->SinceFrame < STV::SettleFrames) return;
		// look2 (19 Nov): no picture while shaders still compile (grey or default-material surfaces are not judged); at most 180 s.
		if (GShaderCompilingManager)
		{
			GShaderCompilingManager->ProcessAsyncResults(true, false);
			const int32 Jobs = GShaderCompilingManager->GetNumRemainingJobs();
			if (Jobs > 0 && State->ShaderWait == 0) State->ShaderWait = Now;
			if (Jobs > 0 && Now - State->ShaderWait < 180)
			{
				if (FMath::Fmod(Now - State->ShaderWait, 10.0) < .1) UE_LOG(LogS47TownRemodelViews, Display, TEXT("S47: town remodel view waits for %d shader jobs"), Jobs);
				State->Samples = 0; State->SumFrame = State->SumGame = State->SumDraw = State->SumGpu = State->WorstFrame = 0;
				State->Since = Now - (State->Hold - STV::PerfWindow) - .001; // the perf window starts again once they are done
				return;
			}
			State->ShaderWait = 0;
		}
		const FString Name = FString::Printf(TEXT("%03d-%s.png"), State->Index + 1, *V.Name);
		const FString File = State->Dir / Name;
		IFileManager::Get().MakeDirectory(*State->Dir, true);
		if (IFileManager::Get().FileExists(*File)) { Finish(false, TEXT("refusing to overwrite a picture (give a new -S47TownRemodelViewsDir=)")); return; }
		if (M->UI) M->UI->ClearToasts();
		// look2 (19 Nov): without the interface (clock, key prompts) so the picture can be judged; -S47TownRemodelViewsUI keeps it.
		FScreenshotRequest::RequestScreenshot(File, FParse::Param(FCommandLine::Get(), TEXT("S47TownRemodelViewsUI")), false);
		UE_LOG(LogS47TownRemodelViews, Display, TEXT("S47: town remodel picture %s clock=%s eye=%.2f,%.2f,%.2f yaw=%.3f pitch=%.3f"), *Name, *M->Story->ClockText(),
			M->Player->Pos.X, M->Player->FloorY + M->Player->Eye, M->Player->Pos.Z, M->Player->Yaw, M->Player->Pitch);
		State->Rows.Add(STV::PerfRow(*State, V.Name));
		UE_LOG(LogS47TownRemodelViews, Display, TEXT("S47: town remodel perf %s"), *State->Rows.Last());
		State->Pending = File; State->RequestedAt = Now;
		State->Phase = STV::EPhase::Shot;
	}, .1f, true);
}

void S47BeginTownRemodelTest(AS47Web* W)
{
	const bool bAccess = FParse::Param(FCommandLine::Get(), TEXT("S47AccessAudit"));
	if (!W || (!bAccess && !FParse::Param(FCommandLine::Get(), TEXT("S47TownRemodelTest")))) return;
	if (bAccess)
	{
		FString Profile;
		if (!FParse::Value(FCommandLine::Get(), TEXT("UserDir="), Profile) ||
			!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(Profile), TEXT("/tmp")))
		{
			UE_LOG(LogS47TownRemodelViews, Error, TEXT("S47: FAIL access audit requires an isolated temporary profile"));
			FPlatformMisc::RequestExitWithStatus(false, 1);
			return;
		}
	}
	const TSharedRef<FTimerHandle> Timer = MakeShared<FTimerHandle>();
	const TSharedRef<double> Ready = MakeShared<double>(0);
	const TWeakObjectPtr<AS47Web> Self = W;
	W->GetWorldTimerManager().SetTimer(*Timer, [Self, Timer, Ready, bAccess]
	{
		AS47Web* Web = Self.Get();
		US47Main* M = Web ? US47Main::Get(Web) : nullptr;
		if (!M || !M->Flow || !M->Story || !M->World || !M->Player) return;
		if (S47Startup::Blocking() || M->Flow->bStarting || M->World->bBusy || M->Mode != US47Main::EMode::Play) return;
		const double Now = FPlatformTime::Seconds();
		if (*Ready == 0)
		{
			// Caliche's walk first, and a moment for the town's own start (its day, its doors).
			if (M->ModalOpen() && M->UI) M->UI->Close(true);
			if (M->World->bDriving) M->World->StopDriving();
			if (M->World->Area != TEXT("diner")) M->World->Enter(TEXT("diner"));
			*Ready = Now;
			return;
		}
		if (Now - *Ready < 4.0) return;
		// Clearing an executing timer destroys the delegate and invalidates its handle.
		// Keep both the handle and the requested checks independent of its captures.
		FTimerHandle Handle = *Timer;
		const bool RunAccess = bAccess;
		const bool RunRemodel = FParse::Param(FCommandLine::Get(), TEXT("S47TownRemodelTest"));
		Web->GetWorldTimerManager().ClearTimer(Handle);
		TArray<FString> Lines;
		bool bOk = RunAccess || RunRemodel;
		if (RunAccess) bOk &= S47CalicheAccess::AuditDoors(M, Lines);
		if (RunRemodel) bOk &= S47TownRemodel::WorldTest(M, Lines);
		if (Lines.IsEmpty())
		{
			Lines.Add(TEXT("FAIL town audit produced no checks"));
			bOk = false;
		}
		for (const FString& L : Lines)
		{
			if (L.StartsWith(TEXT("FAIL"))) { UE_LOG(LogS47TownRemodelViews, Error, TEXT("S47: %s"), *L); }
			else { UE_LOG(LogS47TownRemodelViews, Display, TEXT("S47: %s"), *L); }
		}
		if (bOk)
		{
			if (RunRemodel)
				UE_LOG(LogS47TownRemodelViews, Display, TEXT("S47: town remodel test PASS (%d lines)"), Lines.Num());
			FPlatformMisc::RequestExit(false);
		}
		else FPlatformMisc::RequestExitWithStatus(false, 1);
	}, .1f, true);
}
