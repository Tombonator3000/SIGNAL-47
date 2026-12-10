// SARO-LIGHT-20261203: -S47SaroLightShots=<dir>, the before/after pictures of s47.look.SaroLight (S47SaroLight.h). Camera fixtures only,
// as S47Look86Views is: a developer run on an isolated profile (-UserDir=), the graphics at the High preset for the run, four SARO
// views at 23:00, each placed, the clock set and the story paused, then the same frame twice, the switch 0 (before_<view>.png) and 1
// (after_<view>.png), each after the switch has been drawn for 30 frames and 1.5 seconds and its GPU time sampled for 3 seconds (logged
// per picture, and a summary at the end). The switch and the graphics are given back, then the game quits (-S47SaroLightShotsNoExit
// keeps it open). Nothing happens without the flag.
//   -S47SaroLightShots=<dir> -UserDir=<isolated dir> [-S47Freeform] -unattended
#include "S47SaroLight.h"

#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Night.h"
#include "S47Graphics.h"
#include "S47Main.h"
#include "S47Startup.h"
#include "S47Story.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "DynamicRHI.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RenderTimer.h"
#include "TimerManager.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SaroLightShots, Log, All);

namespace S47SaroLightShotsLocal
{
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
	double ClockOf(double Hour) { return (Hour >= 12 ? Hour - 24 : Hour) * 3600; }
	// Freeform's clock is the session's (the story's SetClock does not hold it): held as S47VramProbe does, the session advanced once to
	// the hour and paused by the menu's own switch; the director hushed (TestHush) so none of its events moves the lamps or the clock
	void Hold(US47Main* M, bool bOn) { M->bPausedByMenu = bOn; M->Story->SetPaused(bOn); }
	void AdvanceTo(FS47FreeformSession& F, double H)
	{
		double D = H * 3600 - FMath::Fmod(F.Clock(), 86400.);
		if (D < -30 * 60.) D += 86400;
		if (D > 0) F.TestAdvance(D);
	}

	// The views (SARO's three coordinates, metres; yaw/pitch in radians as the walker has them, yaw 0 looks along -z; with bAim the
	// angles are worked out from the target, TY metres over the eye).
	struct FView { const TCHAR* Name; double X, Z, Yaw, Pitch; bool bAim; double TX, TY, TZ; };
	const FView Views[] = {
		// S47SaroArrivalViews "entrance": the yard by the main (visitor) door, its canopy and the west packs
		{ TEXT("yard-door"), -14, 8.2, 0, 0, true, -6.7, 1.25 - 1.62, 5.7 },
		// S47GraphicsReview "yard": the dish field from the yard, the field posts and the yard heads
		{ TEXT("dish-field"), 9, -8, 0, -0.04, false, 0, 0, 0 },
		// S47GraphicsReview "crt": the control room's desk and its terminals
		{ TEXT("control-desk"), 1.8, -0.8, 0, -0.10, false, 0, 0, 0 },
		// S47GraphicsReview "corridor"
		{ TEXT("corridor"), 3.2, 4.5, -1.5708, -0.06, false, 0, 0, 0 },
	};
	constexpr int32 ViewCount = int32(UE_ARRAY_COUNT(Views));
	constexpr double Hour = 23.0, SettleSecs = 1.5, MeasureSecs = 3.0;
	constexpr int32 SettleFrames = 30;

	enum class EPhase : uint8 { Place, Settle, Switch, Measure, Shot };
	struct FState
	{
		int32 Index = 0, Drift = 0, WasOn = 1;
		float WasMercury = 0.f, MercuryMs = 0.f;
		bool bMercury = false, bMercuryDone = false;
		bool bAfter = false, bDone = false, bExit = true, bHadCinematic = false, bPrevCinematic = false, bHadGraphics = false;
		EPhase Phase = EPhase::Place;
		FString Dir, Pending;
		double Since = 0, RequestedAt = 0, HeldClock = 0;
		bool bHushed = false;
		uint64 SinceFrame = 0;
		TArray<double> Gpu;
		double Ms[ViewCount][2] = {};
		FS47GraphicsSettings Graphics;
		FTimerHandle Timer;
	};
	IConsoleVariable* Switch() { static IConsoleVariable* const V = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.SaroLight")); return V; }
	void SetSwitch(int32 V) { if (IConsoleVariable* C = Switch()) C->Set(V, ECVF_SetByCode); }
	// the dish field's mercury (0 by default, awaiting Tom's yes): shot once more at 1 so he can choose
	IConsoleVariable* MercuryVar() { static IConsoleVariable* const V = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.SaroLightMercury")); return V; }
	void SetMercury(float V) { if (IConsoleVariable* C = MercuryVar()) C->Set(V, ECVF_SetByCode); }
	bool IsDishField(int32 Index) { return Index >= 0 && Index < ViewCount && FCString::Strcmp(Views[Index].Name, TEXT("dish-field")) == 0; }
}
namespace SLS = S47SaroLightShotsLocal;

void FS47SaroLight::BeginShots(AS47Web* W)
{
	FString Dir;
	if (!W || !FParse::Value(FCommandLine::Get(), TEXT("S47SaroLightShots="), Dir) || Dir.IsEmpty()) return;
	const TSharedRef<SLS::FState> State = MakeShared<SLS::FState>();
	State->Dir = Dir;
	State->bExit = !FParse::Param(FCommandLine::Get(), TEXT("S47SaroLightShotsNoExit"));
	State->WasOn = SLS::Switch() ? SLS::Switch()->GetInt() : 1;
	State->WasMercury = SLS::MercuryVar() ? SLS::MercuryVar()->GetFloat() : 0.f;
	SLS::SetMercury(0.f); // (before and after as the game ships)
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
			SLS::SetSwitch(State->WasOn);
			SLS::SetMercury(State->WasMercury);
			if (M->IsFreeform() && M->Freeform && M->Freeform->Director && State->bHushed) M->Freeform->Director->TestHush(false);
			if (M->IsFreeform()) SLS::Hold(M, false);
			if (State->bHadGraphics) Web->ApplyGraphicsSettings(State->Graphics);
			M->Story->SetPaused(false);
			if (State->bHadCinematic) M->Story->SetCinematic(State->bPrevCinematic);
			if (bPass)
			{
				FString Sum;
				for (int32 I = 0; I < SLS::ViewCount; ++I)
					Sum += FString::Printf(TEXT("%s%s %.2f -> %.2f ms (%+.0f%%)"), I ? TEXT("; ") : TEXT(""), SLS::Views[I].Name, State->Ms[I][0], State->Ms[I][1],
						State->Ms[I][0] > 0 ? (State->Ms[I][1] / State->Ms[I][0] - 1) * 100 : 0.0);
				UE_LOG(LogS47SaroLightShots, Display, TEXT("S47: saro light shots done, %d pictures in %s; GPU before -> after: %s; dish field with mercury %.2f ms"), SLS::ViewCount * 2 + 1, *State->Dir, *Sum, State->MercuryMs);
			}
			else UE_LOG(LogS47SaroLightShots, Error, TEXT("S47: saro light shots FAIL %s"), *Why);
			if (State->bExit) { if (bPass) FPlatformMisc::RequestExit(false); else FPlatformMisc::RequestExitWithStatus(false, 1); }
		};
		const double Now = FPlatformTime::Seconds();
		if (!State->Pending.IsEmpty())
		{
			if (SLS::PngWritten(State->Pending))
			{
				UE_LOG(LogS47SaroLightShots, Display, TEXT("S47: saro light picture written %s"), *State->Pending);
				State->Pending.Empty();
				if (!State->bAfter) { State->bAfter = true; State->Phase = SLS::EPhase::Switch; State->Since = Now; State->SinceFrame = GFrameCounter; SLS::SetSwitch(1); }
				else if (SLS::IsDishField(State->Index) && !State->bMercuryDone)
				{
					// the dish field once more, the posts mercury (after_dishfield_mercury.png), for Tom's choice
					State->bMercuryDone = true; State->bMercury = true; SLS::SetMercury(1.f);
					State->Phase = SLS::EPhase::Switch; State->Since = Now; State->SinceFrame = GFrameCounter;
				}
				else
				{
					if (State->bMercury) { State->bMercury = false; SLS::SetMercury(0.f); }
					if (++State->Index >= SLS::ViewCount) Finish(true, TEXT("complete"));
					else { State->bAfter = false; State->Phase = SLS::EPhase::Place; }
				}
			}
			else if (Now - State->RequestedAt > 15) Finish(false, TEXT("a requested PNG was not completely written within 15 seconds"));
			return;
		}
		if (S47Startup::Blocking() || M->Flow->bStarting || M->World->bBusy || M->Mode != US47Main::EMode::Play) return;
		FString UserDir;
		if (!FParse::Value(FCommandLine::Get(), TEXT("UserDir="), UserDir)
			|| !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(M->Flow->Saves.Dir), FPaths::ConvertRelativePathToFull(UserDir)))
		{
			Finish(false, TEXT("requires an isolated profile (-UserDir=)"));
			return;
		}
		if (!State->bHadGraphics)
		{
			// the run on High (the default preset); the player's own settings given back at the end
			State->Graphics = Web->GetGraphicsSettings(); State->bHadGraphics = true;
			FS47GraphicsSettings High = FS47GraphicsSettings::ForPreset(TEXT("high"));
			High.Look86 = State->Graphics.Look86;
			Web->ApplyGraphicsSettings(High);
		}
		if (!State->bHadCinematic) { State->bPrevCinematic = M->Story->IsCinematic(); State->bHadCinematic = true; }
		const SLS::FView& V = SLS::Views[State->Index];
		const double Want = SLS::ClockOf(SLS::Hour);
		FS47FreeformSession* const Ses = M->IsFreeform() ? M->Freeform.Get() : nullptr;
		if (Ses && Ses->Director && !State->bHushed) { Ses->Director->TestHush(true); State->bHushed = true; }
		if (State->Phase == SLS::EPhase::Place)
		{
			SLS::SetSwitch(0);
			M->Story->SetCinematic(true);
			if (M->World->bDriving) M->World->StopDriving();
			if (M->World->Area != TEXT("saro")) M->World->Enter(TEXT("saro"));
			double Yaw = V.Yaw, Pitch = V.Pitch;
			M->Player->Place(V.X, V.Z, 0);
			if (V.bAim)
			{
				const double Dx = V.TX - V.X, Dz = V.TZ - V.Z;
				Yaw = FMath::Atan2(-Dx, -Dz);
				Pitch = FMath::Atan2(V.TY, FMath::Sqrt(Dx * Dx + Dz * Dz));
			}
			M->Player->Yaw = Yaw; M->Player->Pitch = Pitch;
			if (M->Night && M->Night->Flashlight && M->Night->Flashlight->bOn) M->Night->Flashlight->Toggle(); // (the lamps' own light only)
			if (Ses) { SLS::Hold(M, true); SLS::AdvanceTo(*Ses, SLS::Hour); State->HeldClock = Ses->Clock(); }
			else { M->Story->SetClock(Want); M->Story->SetPaused(true); }
			State->Since = Now; State->SinceFrame = GFrameCounter; State->Drift = 0;
			State->Phase = SLS::EPhase::Settle;
			UE_LOG(LogS47SaroLightShots, Display, TEXT("S47: saro light view %d %s placed, clock %s, Freeform hour %.2f, preset %s"), State->Index + 1, V.Name, *M->Story->ClockText(),
				Ses ? FMath::Fmod(Ses->Clock(), 86400.) / 3600. : -1.0, *Web->GetGraphicsSettings().PresetId());
			return;
		}
		// the clock held at 23:00: Freeform's session paused again if anything moved it (as S47VramProbe), the story's put back
		if (Ses)
		{
			if (FMath::Abs(Ses->Clock() - State->HeldClock) > 1)
			{
				SLS::Hold(M, true); State->HeldClock = Ses->Clock();
				if (++State->Drift > 400) { Finish(false, TEXT("something keeps moving Freeform's clock")); return; }
			}
		}
		else if (FMath::Abs(M->Story->Clock() - Want) > 0.5)
		{
			M->Story->SetClock(Want); M->Story->SetPaused(true);
			if (++State->Drift > 400) { Finish(false, TEXT("something keeps moving the clock")); return; }
			return;
		}
		if (State->Phase == SLS::EPhase::Settle)
		{
			if (Now - State->Since < 5.0 || GFrameCounter - State->SinceFrame < uint64(SLS::SettleFrames)) return;
			State->Phase = SLS::EPhase::Switch; State->Since = Now; State->SinceFrame = GFrameCounter;
			return;
		}
		if (State->Phase == SLS::EPhase::Switch)
		{
			if (Now - State->Since < SLS::SettleSecs || GFrameCounter - State->SinceFrame < uint64(SLS::SettleFrames)) return;
			State->Phase = SLS::EPhase::Measure; State->Since = Now; State->Gpu.Reset();
			return;
		}
		if (State->Phase == SLS::EPhase::Measure)
		{
			State->Gpu.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
			if (Now - State->Since < SLS::MeasureSecs) return;
			State->Gpu.Sort();
			const double Median = State->Gpu.Num() ? State->Gpu[State->Gpu.Num() / 2] : 0.0;
			double Sum = 0; for (const double G : State->Gpu) Sum += G;
			const double Mean = State->Gpu.Num() ? Sum / State->Gpu.Num() : 0.0;
			if (State->bMercury) State->MercuryMs = float(Median);
			else State->Ms[State->Index][State->bAfter ? 1 : 0] = Median;
			const FString Name = State->bMercury ? FString(TEXT("after_dishfield_mercury.png")) : FString::Printf(TEXT("%s_%s.png"), State->bAfter ? TEXT("after") : TEXT("before"), V.Name);
			const FString File = State->Dir / Name;
			IFileManager::Get().MakeDirectory(*State->Dir, true);
			if (IFileManager::Get().FileExists(*File)) { Finish(false, TEXT("refusing to overwrite a picture (give a new -S47SaroLightShots=<dir>)")); return; }
			if (M->UI) M->UI->ClearToasts();
			FScreenshotRequest::RequestScreenshot(File, true, false);
			UE_LOG(LogS47SaroLightShots, Display, TEXT("S47: saro light picture %s view=%s switch=%d (2: with mercury) clock=%s preset=%s GPU median %.2f ms mean %.2f ms (%d samples) eye=%.2f,%.2f yaw=%.3f pitch=%.3f"),
				*Name, V.Name, State->bAfter ? (State->bMercury ? 2 : 1) : 0, *M->Story->ClockText(), *Web->GetGraphicsSettings().PresetId(), Median, Mean, State->Gpu.Num(),
				M->Player->Pos.X, M->Player->Pos.Z, M->Player->Yaw, M->Player->Pitch);
			State->Pending = File; State->RequestedAt = Now;
			State->Phase = SLS::EPhase::Shot;
		}
	}, .05f, true);
	UE_LOG(LogS47SaroLightShots, Display, TEXT("S47: saro light shots armed: %d views at 23:00 on High into %s"), SLS::ViewCount, *Dir);
}
