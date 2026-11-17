// LOOK86-20261117: -S47Look86Views, the before/after picture tour of the 1986 look (S47Look86.h). Camera fixtures only, as
// S47ProductionViews and S47SaroArrivalViews are: a developer run on an isolated profile, each view placed, its clock set and the
// story paused, then the same frame twice, the look off and then on (strength 1), each after the switch has been drawn for 30
// frames and a second. The camera and the clock never move in a tick that requests a picture. It ends the game itself after the
// last complete PNG (signature and IEND); -S47Look86ViewsNoExit keeps it open.
//   -S47Look86Views -S47Look86Dir=<dir> -UserDir=<isolated dir> -unattended
#include "S47Look86.h"
#include "S47Flow.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47MesaDinerV2.h"
#include "S47RoadTerrain.h"
#include "S47Startup.h"
#include "S47Story.h"
#include "S47Truck.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Look86Views, Log, All);

namespace S47Look86ViewsLocal
{
	// A screenshot request is asynchronous: wait for the PNG's signature and its closing IEND (as S47ProductionViews does).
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
	// Hour of the day (0..24) as the story's clock: seconds after midnight, the evening before it negative (S47Timeline::Night).
	double ClockOf(double Hour) { return (Hour >= 12 ? Hour - 24 : Hour) * 3600; }

	// The views. Yaw/pitch in radians as the walker has them (yaw 0 looks along -z); with bAim they are worked out from the target
	// (TX, TZ, and TY metres over the eye). Where a view comes from another tour, its name there is in the comment.
	enum class EKind : uint8 { Walk, Cab };
	struct FView { const TCHAR* Place; const TCHAR* Area; double Hour; double X, Z, Yaw, Pitch; bool bAim; double TX, TY, TZ; EKind Kind; };
	const FView Views[] = {
		// S47SaroArrivalViews "entrance": the visitor entrance from the path, late afternoon
		{ TEXT("saro-entrance"), TEXT("saro"), 17.25, -14, 8.2, 0, 0, true, -6.7, 1.25 - 1.62, 5.7, EKind::Walk },
		// S47GraphicsReview "crt": the control room's console, its terminals lit, at night
		{ TEXT("saro-control-crt"), TEXT("saro"), 23.0, 1.8, -0.8, 0, -0.10, false, 0, 0, 0, EKind::Walk },
		// S47GraphicsReview "diner-outside": Mesa Diner from the lot, dusk
		{ TEXT("diner-exterior"), TEXT("diner"), 19.5, 7990, 2013, 0.85, -0.03, false, 0, 0, 0, EKind::Walk },
		// S47GraphicsReview "diner" (S47MesaDinerV2::ReviewCamera when the V2 room is built): the front aisle toward the counter
		{ TEXT("diner-interior"), TEXT("diner"), 21.0, 7977.15, 1999.95, 1.5708, -0.12, false, 0, 0, 0, EKind::Walk },
		// F10 "Go: Alderete yard" (S47DevFreeform.cpp, saro 84, 510), turned toward the old house's veranda (S47FarmHouse.cpp: road
		// x 92..104, front z 214; road = saro + (24, -300)), night
		{ TEXT("alderete-yard"), TEXT("saro"), 23.5, 84, 510, 0, 0, true, 74, -0.25, 514, EKind::Walk },
		// S47GraphicsReview "headlights-on": SARO 07's cab on its pad, headlights on. No fixture has the truck on the county road (that
		// needs the drive controller); this is the truck's own lamps over the SARO yard and its access road
		{ TEXT("cab-headlights"), TEXT("saro"), 23.25, 0, 0, 0, 0, false, 0, 0, 0, EKind::Cab },
		// S47GraphicsReview "station": STATION 01 from its approach, night
		{ TEXT("station01"), TEXT("station01"), 23.75, -21.4, 8030.2, -0.5227048, -0.03, false, 0, 0, 0, EKind::Walk },
		// S47GraphicsReview "street-east-front"'s spot on the street, turned west to the gas station's canopy tubes (its "moth-gas"
		// lamp, diner 7989.75, 2054.99), night
		{ TEXT("caliche-gas"), TEXT("diner"), 22.5, 8000, 2052, 0, 0, true, 7989.75, 1.2, 2054.99, EKind::Walk },
		// S47GraphicsReview "sky-commute"'s spot south of town, turned south away from Caliche's lamps: up (the walker's own 1.25 rad
		// limit, the zenith inside the frame) and to the horizon, at 01:30
		{ TEXT("desert-sky-up"), TEXT("road"), 1.5, 8001.8, 2335, UE_DOUBLE_PI, 1.25, false, 0, 0, 0, EKind::Walk },
		{ TEXT("desert-sky-horizon"), TEXT("road"), 1.5, 8001.8, 2335, UE_DOUBLE_PI, 0.06, false, 0, 0, 0, EKind::Walk },
		// the same spot, low hard afternoon sun from the west (on the right), long shadows over the desert
		{ TEXT("desert-low-sun"), TEXT("road"), 18.0, 8001.8, 2335, UE_DOUBLE_PI, -0.03, false, 0, 0, 0, EKind::Walk },
	};
	constexpr int32 ViewCount = int32(UE_ARRAY_COUNT(Views));
	constexpr int32 SettleFrames = 30;
	constexpr double SettleSecs = 1.0;

	enum class EPhase : uint8 { Place, Settle, Off, OffShot, On, OnShot };
	struct FState
	{
		int32 Index = 0, Restarts = 0;
		EPhase Phase = EPhase::Place;
		FString Dir, Pending, LastArea;
		double Since = 0, Hold = 0, RequestedAt = 0, LastHour = -1, WasMaster = 0;
		uint64 SinceFrame = 0;
		bool bDone = false, bExit = true, bCabAsked = false, bCabReady = false, bHadCinematic = false, bPrevCinematic = false;
		FTimerHandle Timer;
	};
	FString HourText(double H) { const int32 M = int32(FMath::RoundToDouble(H * 60)); return FString::Printf(TEXT("%02d%02d"), (M / 60) % 24, M % 60); }
}
namespace SLV = S47Look86ViewsLocal;

void S47BeginLook86Views(AS47Web* W)
{
	if (!W || !FParse::Param(FCommandLine::Get(), TEXT("S47Look86Views"))) return;
	const TSharedRef<SLV::FState> State = MakeShared<SLV::FState>();
	State->bExit = !FParse::Param(FCommandLine::Get(), TEXT("S47Look86ViewsNoExit"));
	if (!FParse::Value(FCommandLine::Get(), TEXT("S47Look86Dir="), State->Dir) || State->Dir.IsEmpty())
		State->Dir = FPaths::ProjectSavedDir() / TEXT("Look86") / FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"));
	State->WasMaster = FS47Look86::Strength().Master;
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
			FS47Look86::SetMaster(State->WasMaster);
			M->Story->SetPaused(false);
			if (State->bHadCinematic) M->Story->SetCinematic(State->bPrevCinematic);
			if (bPass) { UE_LOG(LogS47Look86Views, Display, TEXT("S47: look86 views PASS %d pictures in %s; camera fixtures only"), SLV::ViewCount * 2, *State->Dir); }
			else { UE_LOG(LogS47Look86Views, Error, TEXT("S47: look86 views FAIL %s"), *Why); }
			if (State->bExit) { if (bPass) FPlatformMisc::RequestExit(false); else FPlatformMisc::RequestExitWithStatus(false, 1); }
		};
		const double Now = FPlatformTime::Seconds();
		// a requested picture: nothing changes until it is completely on disk
		if (!State->Pending.IsEmpty())
		{
			if (SLV::PngWritten(State->Pending))
			{
				UE_LOG(LogS47Look86Views, Display, TEXT("S47: look86 picture written %s"), *State->Pending);
				State->Pending.Empty();
				if (State->Phase == SLV::EPhase::OffShot) { State->Phase = SLV::EPhase::On; FS47Look86::SetMaster(1); State->Since = Now; }
				else { ++State->Index; State->Phase = SLV::EPhase::Place; }
				if (State->Index >= SLV::ViewCount) Finish(true, TEXT("complete"));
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
		const SLV::FView& V = SLV::Views[State->Index];
		const bool bCab = V.Kind == SLV::EKind::Cab;
		const double Want = SLV::ClockOf(V.Hour);
		if (!State->bHadCinematic) { State->bPrevCinematic = M->Story->IsCinematic(); State->bHadCinematic = true; }

		if (State->Phase == SLV::EPhase::Place)
		{
			// one tick: area, clock and camera; nothing is shot in it
			const bool bAreaChanged = State->LastArea != V.Area || M->World->Area != V.Area, bClockChanged = State->LastHour != V.Hour;
			FS47Look86::SetMaster(0);
			M->Story->SetCinematic(true);
			if (M->World->bDriving && !bCab) M->World->StopDriving();
			if (bAreaChanged && !M->World->bDriving) M->World->Enter(V.Area);
			if (!bCab)
			{
				double X = V.X, Z = V.Z, Yaw = V.Yaw, Pitch = V.Pitch;
				if (FString(V.Place) == TEXT("diner-interior") && Web->MesaDinerV2()) S47MesaDinerV2::ReviewCamera(X, Z, Yaw, Pitch);
				if (FString(V.Area) == TEXT("road"))
				{
					const FVector Origin = S47Legs::ORIGINS(TEXT("road"));
					M->Player->FloorY = Origin.Y + S47RoadTerrain::SurfaceY(X - Origin.X, Z - Origin.Z);
				}
				M->Player->Place(X, Z, 0);
				if (V.bAim)
				{
					const double Dx = V.TX - X, Dz = V.TZ - Z;
					Yaw = FMath::Atan2(-Dx, -Dz);
					Pitch = FMath::Atan2(V.TY, FMath::Sqrt(Dx * Dx + Dz * Dz));
				}
				M->Player->Yaw = Yaw; M->Player->Pitch = Pitch;
			}
			else { State->bCabAsked = false; State->bCabReady = false; }
			M->Story->SetClock(Want);
			M->Story->SetPaused(true);
			State->LastArea = V.Area; State->LastHour = V.Hour;
			State->Hold = bAreaChanged || bClockChanged ? 5.0 : 2.5;
			State->Since = Now; State->SinceFrame = GFrameCounter; State->Restarts = 0;
			State->Phase = SLV::EPhase::Settle;
			UE_LOG(LogS47Look86Views, Display, TEXT("S47: look86 view %02d %s area=%s placed, clock %s"), State->Index + 1, V.Place, V.Area, *M->Story->ClockText());
			return;
		}
		if (bCab)
		{
			// S47GraphicsReview's cab: Roam schedules the real cab entry on Story::After(0.4), so the story runs until the cab is
			// entered; then the clock is set again and held, and the settling starts from there
			if (!M->World->bDriving)
			{
				if (!State->bCabAsked) { M->World->PlaceTruck(TEXT("saro")); M->World->Roam(TEXT("saro")); State->bCabAsked = true; State->Since = Now; }
				M->Story->SetPaused(false);
				if (Now - State->Since > 20) Finish(false, TEXT("the cab was not entered within 20 seconds"));
				return;
			}
			M->World->HoldTruck(1);
			if (FS47Truck* Truck = M->World->CabTruck()) { Truck->SetLightLevel(1); Truck->SetHeadlights(true); }
			if (!State->bCabReady)
			{
				State->bCabReady = true;
				M->Story->SetClock(Want); M->Story->SetPaused(true);
				State->Since = Now; State->SinceFrame = GFrameCounter;
				return;
			}
		}
		// the clock held: a drift (something else setting it) puts it back and starts the settling again, never in a shot's tick
		if (FMath::Abs(M->Story->Clock() - Want) > 0.5)
		{
			if (++State->Restarts > 3) { Finish(false, TEXT("something keeps moving the clock (a Freeform session? run without -S47Freeform)")); return; }
			M->Story->SetClock(Want); M->Story->SetPaused(true);
			State->Phase = SLV::EPhase::Settle; State->Since = Now; State->SinceFrame = GFrameCounter;
			return;
		}
		const double WantMaster = State->Phase == SLV::EPhase::On ? 1.0 : 0.0;
		if (State->Phase == SLV::EPhase::Settle)
		{
			if (Now - State->Since < State->Hold || GFrameCounter - State->SinceFrame < SLV::SettleFrames) return;
			State->Phase = SLV::EPhase::Off; State->Since = Now; FS47Look86::SetMaster(0);
			return;
		}
		// Off / On: the switch drawn for 30 frames and a second (temporal AA and exposure settled), then the picture
		if (FS47Look86::DrawnMaster() != WantMaster)
		{
			if (Now - State->Since > 15) Finish(false, WantMaster > 0 ? TEXT("the look did not draw (M_StationLook missing?)") : TEXT("the look did not turn off"));
			return;
		}
		if (Now - State->Since < SLV::SettleSecs || GFrameCounter - FS47Look86::ChangedFrame() < uint64(SLV::SettleFrames)) return;
		const bool bOn = State->Phase == SLV::EPhase::On;
		const FString Name = FString::Printf(TEXT("%02d-%s-%s-%s.png"), State->Index + 1, V.Place, *SLV::HourText(V.Hour), bOn ? TEXT("on") : TEXT("off"));
		const FString File = State->Dir / Name;
		IFileManager::Get().MakeDirectory(*State->Dir, true);
		if (IFileManager::Get().FileExists(*File)) { Finish(false, TEXT("refusing to overwrite a picture (give a new -S47Look86Dir=)")); return; }
		if (M->UI) M->UI->ClearToasts();
		FScreenshotRequest::RequestScreenshot(File, true, false);
		UE_LOG(LogS47Look86Views, Display, TEXT("S47: look86 picture %s place=%s area=%s clock=%s sun=%.2f deg daylight=%.3f look=%.2f (grade %.2f film %.2f lens %.2f) eye=%.2f,%.2f,%.2f yaw=%.3f pitch=%.3f%s"),
			*Name, V.Place, V.Area, *M->Story->ClockText(), FS47Look86::LastSunDeg(), FS47Look86::LastDaylight(), FS47Look86::DrawnMaster(),
			FS47Look86::Strength().Grade, FS47Look86::Strength().Film, FS47Look86::Strength().Lens,
			M->Player->Pos.X, M->Player->FloorY + M->Player->Eye, M->Player->Pos.Z, M->Player->Yaw, M->Player->Pitch, bCab ? TEXT(" (cab camera)") : TEXT(""));
		State->Pending = File; State->RequestedAt = Now;
		State->Phase = bOn ? SLV::EPhase::OnShot : SLV::EPhase::OffShot;
	}, .1f, true);
}
