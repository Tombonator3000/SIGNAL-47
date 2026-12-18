// GRAPHICS-MAX-20261203: -S47VramProbe=<out.json> (S47VramProbe.h). The camera fixtures follow S47AtmosViews (Freeform's clock held
// with the menu's pause and only moved forward, the walker placed, the story's cinematic flag putting the flashlight out).
#include "S47VramProbe.h"

#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Graphics.h"
#include "S47Json.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47SaroAnchors.h"
#include "S47Startup.h"
#include "S47Story.h"
#include "S47UI.h"
#include "S47VramGuard.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "RHI.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47VramProbe, Log, All);

namespace S47VramProbeLocal
{
	constexpr double Hour = 23.0;          // night: the lamps, the haze and the flashlight's absence as a player at SARO sees them
	constexpr double PlaceSeconds = 5.0;   // after a view is placed (area, clock, camera) before its first preset
	constexpr double StreamSeconds = 8.0;  // after a preset is applied: streaming, Lumen's caches and the VSM pool settle
	constexpr double SampleSeconds = 3.0;  // then frame and GPU times are averaged and memory read
	const TCHAR* const Presets[] = { TEXT("high"), TEXT("ultra"), TEXT("max") };
	constexpr int32 PresetCount = UE_ARRAY_COUNT(Presets);

	struct FView { const TCHAR* Name; bool bCtrlWindow; double X, Z, TX, TY, TZ; };
	// the control room: S47SaroAnchors' window Seat, looking north through the glass (yaw 0 looks along -z); the yard: S47AtmosViews'
	// ew-yard-door (the east wing's yard, its door lamp and the haze)
	const FView Views[] = {
		{ TEXT("ctrl"), true, 0, 0, 0, 0, 0 },
		{ TEXT("yard"), false, 21.85, 10.5, 21.85, -0.1, 3.0 },
	};
	constexpr int32 ViewCount = UE_ARRAY_COUNT(Views);

	enum class EPhase : uint8 { Place, Settle, Apply, Stream, Sample, Shot };

	struct FMem { int64 UsedMB = -1, BudgetMB = -1, DemotedMB = -1, AvailableMB = -1, DedicatedMB = -1, StreamingMB = -1, NonStreamingMB = -1, PoolMB = -1; };
	FMem ReadMem()
	{
		FMem M;
		if (!GDynamicRHI) return M;
		FRHIMemoryStats Mem; RHIGetMemoryStats(Mem);
		FTextureMemoryStats Tex; RHIGetTextureMemoryStats(Tex);
		if (Mem.IsValid())
		{
			M.UsedMB = int64(Mem.UsedLocal >> 20); M.BudgetMB = int64(Mem.BudgetLocal >> 20);
			M.DemotedMB = int64(Mem.DemotedLocal >> 20); M.AvailableMB = int64(Mem.AvailableLocal >> 20);
		}
		M.DedicatedMB = Tex.DedicatedVideoMemory > 0 ? Tex.DedicatedVideoMemory >> 20 : -1;
		M.StreamingMB = int64(Tex.StreamingMemorySize >> 20); M.NonStreamingMB = int64(Tex.NonStreamingMemorySize >> 20);
		M.PoolMB = Tex.TexturePoolSize > 0 ? Tex.TexturePoolSize >> 20 : -1;
		return M;
	}
	S47J::FObj MemJson(const FMem& M)
	{
		auto O = S47J::New();
		S47J::Set(O, TEXT("usedLocalMB"), double(M.UsedMB)); S47J::Set(O, TEXT("budgetLocalMB"), double(M.BudgetMB));
		S47J::Set(O, TEXT("demotedLocalMB"), double(M.DemotedMB)); S47J::Set(O, TEXT("availableLocalMB"), double(M.AvailableMB));
		S47J::Set(O, TEXT("dedicatedMB"), double(M.DedicatedMB)); S47J::Set(O, TEXT("textureStreamingMB"), double(M.StreamingMB));
		S47J::Set(O, TEXT("textureNonStreamingMB"), double(M.NonStreamingMB)); S47J::Set(O, TEXT("texturePoolMB"), double(M.PoolMB));
		return O;
	}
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
	double Mean(const TArray<double>& V) { double S = 0; for (double X : V) S += X; return V.Num() ? S / V.Num() : 0; }
	double P95(TArray<double> V) { if (V.IsEmpty()) return 0; V.Sort(); return V[FMath::Min(V.Num() - 1, int32(V.Num() * .95))]; }
	void Hold(US47Main* M, bool bOn) { M->bPausedByMenu = bOn; M->Story->SetPaused(bOn); }
	void AdvanceTo(FS47FreeformSession& F, double H)
	{
		double D = H * 3600 - FMath::Fmod(F.Clock(), 86400.);
		if (D < -30 * 60.) D += 86400;
		if (D > 0) F.TestAdvance(D);
	}
	FIntPoint Output()
	{
		if (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport) return GEngine->GameViewport->Viewport->GetSizeXY();
		return FIntPoint(1920, 1080);
	}

	struct FState
	{
		FString Out, Dir, Pending;
		int32 View = 0, Preset = 0;
		EPhase Phase = EPhase::Place;
		double Since = 0, RequestedAt = 0, HeldClock = 0;
		int32 WasGuard = 1;
		bool bWasCinematic = false, bHadCinematic = false, bDone = false, bSample = false;
		FS47GraphicsSettings WasGraphics;
		TArray<double> Gpu, Frame;
		FMem Before;
		TArray<TSharedPtr<FJsonValue>> Rows;
		FDelegateHandle EndFrame;
		FTimerHandle Timer;
	};
}
namespace SVP = S47VramProbeLocal;

void S47VramProbe::Begin(AS47Web* W)
{
	FString Out;
	if (!W || !FParse::Value(FCommandLine::Get(), TEXT("S47VramProbe="), Out) || Out.IsEmpty()) return; // only with the flag
	const TSharedRef<SVP::FState> State = MakeShared<SVP::FState>();
	State->Out = FPaths::ConvertRelativePathToFull(Out);
	State->Dir = FPaths::GetPath(State->Out);
	State->EndFrame = FCoreDelegates::OnEndFrame.AddLambda([State]
	{
		if (!State->bSample || State->bDone) return;
		State->Gpu.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
		State->Frame.Add(FApp::GetDeltaTime() * 1000.0);
	});
	UE_LOG(LogS47VramProbe, Display, TEXT("S47: vram probe armed: %s"), *State->Out);
	const TWeakObjectPtr<AS47Web> Self = W;
	W->GetWorldTimerManager().SetTimer(State->Timer, [Self, State]
	{
		if (State->bDone) return;
		AS47Web* Web = Self.Get();
		US47Main* M = Web ? US47Main::Get(Web) : nullptr;
		if (!M || !M->Flow || !M->Story || !M->World || !M->Player) return;
		IConsoleVariable* Guard = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.display.VramGuard"));
		auto Finish = [State, Web, M, Guard](bool bPass, const FString& Why)
		{
			State->bDone = true; State->bSample = false;
			FCoreDelegates::OnEndFrame.Remove(State->EndFrame);
			Web->GetWorldTimerManager().ClearTimer(State->Timer);
			auto R = S47J::New();
			S47J::Set(R, TEXT("status"), bPass ? TEXT("PASS") : TEXT("FAIL"));
			S47J::Set(R, TEXT("reason"), Why);
			S47J::Set(R, TEXT("output"), TArray<double>{ double(SVP::Output().X), double(SVP::Output().Y) });
			S47J::Set(R, TEXT("hour"), SVP::Hour);
			S47J::Set(R, TEXT("streamSeconds"), SVP::StreamSeconds); S47J::Set(R, TEXT("sampleSeconds"), SVP::SampleSeconds);
			S47J::Set(R, TEXT("before"), SVP::MemJson(State->Before));
			R->SetArrayField(TEXT("rows"), State->Rows);
			S47J::Set(R, TEXT("limits"), TEXT("Guard off for the probe only (s47.display.VramGuard 0, put back). usedLocalMB is the driver's count for the whole process (VK_EXT_memory_budget), so it includes what earlier presets left resident; presets run lightest first. Two fixed views at 23:00, no movement or driving; one run is one machine and desktop load."));
			IFileManager::Get().MakeDirectory(*State->Dir, true);
			const bool bSaved = FFileHelper::SaveStringToFile(S47J::Write(R, true), *State->Out);
			if (Guard) Guard->Set(State->WasGuard, ECVF_SetByCode);
			if (M->Web) M->Web->ApplyGraphicsSettings(S47VramGuard::Choose(State->WasGraphics, true));
			if (State->bHadCinematic) M->Story->SetCinematic(State->bWasCinematic);
			SVP::Hold(M, false);
			if (bPass && bSaved) { UE_LOG(LogS47VramProbe, Display, TEXT("S47: vram probe PASS: %s"), *State->Out); }
			else { UE_LOG(LogS47VramProbe, Error, TEXT("S47: vram probe FAIL: %s%s"), *Why, bSaved ? TEXT("") : TEXT(" (result not written)")); }
			if (bPass && bSaved) FPlatformMisc::RequestExit(false); else FPlatformMisc::RequestExitWithStatus(false, 1);
		};
		const double Now = FPlatformTime::Seconds();
		if (!State->Pending.IsEmpty())
		{
			if (SVP::PngWritten(State->Pending))
			{
				State->Pending.Empty();
				if (++State->Preset >= SVP::PresetCount) { State->Preset = 0; ++State->View; State->Phase = SVP::EPhase::Place; }
				else State->Phase = SVP::EPhase::Apply;
				if (State->View >= SVP::ViewCount) Finish(true, TEXT("complete"));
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
		if (!Guard) { Finish(false, TEXT("s47.display.VramGuard missing")); return; }
		if (!State->bHadCinematic)
		{
			State->bHadCinematic = true; State->bWasCinematic = M->Story->IsCinematic();
			State->WasGraphics = M->Web->GetGraphicsSettings(); State->WasGuard = Guard->GetInt();
			State->Before = SVP::ReadMem();
		}
		const SVP::FView& V = SVP::Views[State->View];
		FS47FreeformSession* const Ses = M->IsFreeform() ? M->Freeform.Get() : nullptr;
		if (State->Phase == SVP::EPhase::Place)
		{
			M->Story->SetCinematic(true); // the flashlight out, as S47AtmosViews' dark views
			if (M->World->bDriving) M->World->StopDriving();
			if (M->World->Area != TEXT("saro")) M->World->Enter(TEXT("saro"));
			double X = V.X, Z = V.Z, Yaw = 0, Pitch = 0;
			if (V.bCtrlWindow) { const auto& A = S47SaroAnchors::Get(S47SaroAnchors::EAnchor::CtrlWindow); X = A.SeatX; Z = A.SeatZ; }
			M->Player->Place(X, Z, 0);
			if (!V.bCtrlWindow)
			{
				const double Dx = V.TX - X, Dz = V.TZ - Z;
				Yaw = FMath::Atan2(-Dx, -Dz); Pitch = FMath::Atan2(V.TY, FMath::Sqrt(Dx * Dx + Dz * Dz));
			}
			M->Player->Yaw = Yaw; M->Player->Pitch = Pitch;
			if (M->Night && M->Night->Flashlight && M->Night->Flashlight->bOn) M->Night->Flashlight->Toggle();
			if (Ses) { SVP::Hold(M, true); SVP::AdvanceTo(*Ses, SVP::Hour); State->HeldClock = Ses->Clock(); }
			else { M->Story->SetClock((SVP::Hour - 24) * 3600); M->Story->SetPaused(true); }
			State->Phase = SVP::EPhase::Settle; State->Since = Now;
			UE_LOG(LogS47VramProbe, Display, TEXT("S47: vram probe view %s placed at %.2f %.2f, clock %s"), V.Name, X, Z, *M->Story->ClockText());
			return;
		}
		if (Ses && FMath::Abs(Ses->Clock() - State->HeldClock) > 1) { SVP::Hold(M, true); State->HeldClock = Ses->Clock(); }
		if (State->Phase == SVP::EPhase::Settle)
		{
			if (Now - State->Since >= SVP::PlaceSeconds) State->Phase = SVP::EPhase::Apply;
			return;
		}
		const FString Id = SVP::Presets[State->Preset];
		FS47GraphicsSettings G = FS47GraphicsSettings::ForPreset(Id); G.Look86 = State->WasGraphics.Look86;
		if (State->Phase == SVP::EPhase::Apply)
		{
			Guard->Set(0, ECVF_SetByCode); // the guard off for the probe: the level runs as chosen with its 0.9.185-style values
			M->Web->ApplyGraphicsSettings(S47VramGuard::Choose(G, true));
			State->Phase = SVP::EPhase::Stream; State->Since = Now;
			UE_LOG(LogS47VramProbe, Display, TEXT("S47: vram probe %s at %s applied (%s)"), *Id, V.Name, *M->Web->GetGraphicsSettings().PresetId());
			return;
		}
		if (State->Phase == SVP::EPhase::Stream)
		{
			if (Now - State->Since < SVP::StreamSeconds) return;
			State->Gpu.Reset(); State->Frame.Reset(); State->bSample = true;
			State->Phase = SVP::EPhase::Sample; State->Since = Now;
			return;
		}
		if (State->Phase == SVP::EPhase::Sample)
		{
			if (Now - State->Since < SVP::SampleSeconds) return;
			State->bSample = false;
			const SVP::FMem Mem = SVP::ReadMem();
			const FIntPoint O = SVP::Output();
			const FS47GraphicsSettings Applied = M->Web->GetGraphicsSettings();
			const FS47VramPlan Plan = S47VramGuard::PlanForApply(Applied);
			const int32 Estimate = S47VramGuard::EstimateMB(Applied, O, Plan);
			const FString Shot = State->Dir / FString::Printf(TEXT("vram_%s_%s.png"), *Id, V.Name);
			auto Row = S47J::New();
			S47J::Set(Row, TEXT("preset"), Id); S47J::Set(Row, TEXT("applied"), Applied.PresetId()); S47J::Set(Row, TEXT("view"), FString(V.Name));
			S47J::Set(Row, TEXT("memory"), SVP::MemJson(Mem));
			S47J::Set(Row, TEXT("guardEstimateMB"), Estimate); S47J::Set(Row, TEXT("guardPlan"), Plan.CapText());
			S47J::Set(Row, TEXT("frameMsMean"), SVP::Mean(State->Frame)); S47J::Set(Row, TEXT("frameMsP95"), SVP::P95(State->Frame));
			S47J::Set(Row, TEXT("gpuMsMean"), SVP::Mean(State->Gpu)); S47J::Set(Row, TEXT("gpuMsP95"), SVP::P95(State->Gpu));
			S47J::Set(Row, TEXT("frames"), State->Frame.Num());
			S47J::Set(Row, TEXT("picture"), Shot);
			S47J::Set(Row, TEXT("renderer"), M->Web->GraphicsReadback());
			State->Rows.Add(MakeShared<FJsonValueObject>(Row));
			UE_LOG(LogS47VramProbe, Display, TEXT("S47: vram probe %s at %s %dx%d: used %lld of %lld MB (demoted %lld), guard estimate %d MB (%s), frame %.2f ms (p95 %.2f), GPU %.2f ms, %d frames"),
				*Id, V.Name, O.X, O.Y, Mem.UsedMB, Mem.BudgetMB, Mem.DemotedMB, Estimate, *Plan.CapText(), SVP::Mean(State->Frame), SVP::P95(State->Frame), SVP::Mean(State->Gpu), State->Frame.Num());
			IFileManager::Get().MakeDirectory(*State->Dir, true);
			IFileManager::Get().Delete(*Shot, false, true, true);
			if (M->UI) M->UI->ClearToasts();
			FScreenshotRequest::RequestScreenshot(Shot, false, false);
			State->Pending = Shot; State->RequestedAt = Now; State->Phase = SVP::EPhase::Shot;
		}
	}, .1f, true);
}
