// VEHICLE-VIEWS-20261118: -S47VehicleViews, the picture tour of the new vehicles for the designer, as S47Look86Views is: camera
// fixtures only, a developer run on an isolated profile. SARO 07 as Jeep 2 (FS47TripoFleet::InstallJeep2) parked on its pad at SARO,
// seen from a standing eye 4 to 5 m off (front three-quarter, side, rear three-quarter) and from the driver's seat over the dash (the
// real cab entry, World::Roam, and S47ProductionViews' -S47ProductionCab look down at the dash), at 16:30 and at 22:30; and the
// carrier's mail jeep (FS47MailCarModel) standing at the mailbox, seen from the highway, at 16:45 (the carrier only drives by day).
// The mail car is brought by its own test hook (FS47Mail::TestRound: the round made now, the car shown coming up to the box and
// stopping), so the tour needs a Freeform session: -S47Freeform -S47Relaunched (case 0, never saved). Freeform's clock runs on its
// own; it is moved only forward (FS47FreeformSession::TestAdvance) and held as a pause menu holds it (US47Main::bPausedByMenu)
// while a view settles and is shot. The camera and the clock never move in a tick that requests a picture. It ends the game itself
// after the last complete PNG (signature and IEND); -S47VehicleViewsNoExit keeps it open.
//   -S47Freeform -S47Relaunched -S47VehicleViews -S47VehicleViewsDir=<dir> -UserDir=<isolated dir> -unattended
#include "S47VehicleViews.h"
#include "S47Drive.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Mail.h"
#include "S47MailBox.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Startup.h"
#include "S47Story.h"
#include "S47Three.h"
#include "S47Truck.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Engine/World.h"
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

DEFINE_LOG_CATEGORY_STATIC(LogS47VehicleViews, Log, All);

namespace S47VehicleViewsLocal
{
	// A screenshot request is asynchronous: wait for the PNG's signature and its closing IEND (as S47Look86Views does).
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

	// Truck: X/Z truck-local metres (forward -z, the driver's side -x), the eye looking at the middle of the truck 0.9 m up.
	// Cab: the driver's seat, looking down at the dash. Mail: X/Z SARO three-space metres on the highway, looking at the mail jeep
	// where it stands at the box (FS47Mail's curb stop: S47Mail.cpp CurbX, StopZ).
	enum class EKind : uint8 { Truck, Cab, Mail };
	struct FView { const TCHAR* Place; double Hour; EKind Kind; double X, Z; };
	const FView Views[] = {
		{ TEXT("jeep2-front34"), 16.5, EKind::Truck, -3.0, -3.4 },
		{ TEXT("jeep2-side"), 16.5, EKind::Truck, -4.4, 0.1 },
		{ TEXT("jeep2-rear34"), 16.5, EKind::Truck, 3.0, 3.4 },
		{ TEXT("jeep2-dash"), 16.5, EKind::Cab, 0, 0 },
		// on the highway's far (west) lane, north of the car (its nose is to the north) and then south of it: out of its path while
		// it comes up, so it stops at the box and not short of somebody in the road
		{ TEXT("mailjeep-road-front34"), 16.75, EKind::Mail, -25.0, 27.0 },
		{ TEXT("mailjeep-road-rear34"), 16.75, EKind::Mail, -25.0, 36.5 },
		{ TEXT("jeep2-front34"), 22.5, EKind::Truck, -3.0, -3.4 },
		{ TEXT("jeep2-side"), 22.5, EKind::Truck, -4.4, 0.1 },
		{ TEXT("jeep2-rear34"), 22.5, EKind::Truck, 3.0, 3.4 },
		{ TEXT("jeep2-dash"), 22.5, EKind::Cab, 0, 0 },
	};
	constexpr int32 ViewCount = int32(UE_ARRAY_COUNT(Views));
	constexpr int32 SettleFrames = 30;
	constexpr double MailX = FS47MailBoxModel::PostX - .38 - .42 - FS47MailCarModel::Width * .5, MailZ = FS47MailBoxModel::PostZ + .5;
	// The mail car is sent off this long before its view's hour (it takes about ten seconds, a few game minutes, to reach the box).
	constexpr double MailLead = 10 * 60.;

	enum class EPhase : uint8 { Place, Approach, Settle, Shot };
	struct FState
	{
		int32 Index = 0, Restarts = 0;
		EPhase Phase = EPhase::Place;
		FString Dir, Pending;
		double Since = 0, Hold = 0, RequestedAt = 0, HeldClock = 0;
		uint64 SinceFrame = 0;
		bool bDone = false, bExit = true, bCabAsked = false, bTruckParked = false, bHadCinematic = false, bPrevCinematic = false, bMailSent = false;
		FTimerHandle Timer;
	};
	FString HourText(double H) { const int32 M = int32(FMath::RoundToDouble(H * 60)); return FString::Printf(TEXT("%02d%02d"), (M / 60) % 24, M % 60); }
	double DayClock(const FS47FreeformSession& F) { return FMath::Fmod(F.Clock(), 86400.); }
	// Forward to Hour: never back, and not round the clock when only a few minutes past it (a cab entry, the mail car's drive).
	void AdvanceTo(FS47FreeformSession& F, double Hour)
	{
		double D = Hour * 3600 - DayClock(F);
		if (D < -30 * 60.) D += 86400;
		if (D > 0) F.TestAdvance(D);
	}
	void Hold(US47Main* M, bool bOn) { M->bPausedByMenu = bOn; M->Story->SetPaused(bOn); }

	// D116 review (shots 02 side and 03 rear three-quarter were behind a railing, a pole and something black): a truck view's eye is
	// moved round the truck in 15-degree steps from its planned angle, both ways in turn, until a line from the eye to the truck's
	// middle and to its roof meets nothing before the truck itself (the first hit within TruckReach of the middle, or no hit). The
	// distance stays the plan's, held to 3 to 5 m. Truck-local: forward -z, the driver's side -x; angle 0 is toward -z.
	constexpr double TruckReach = 2.4, StepDeg = 15.;
	struct FEyePick { double X = 0, Z = 0, Deg = 0, Turn = 0; bool bClear = false; };
	bool ClearTo(UWorld* World, const FVector& Eye, const FVector& Target)
	{
		if (!World) return true;
		FHitResult Hit;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(S47VehicleViewsLine), true);
		if (!World->LineTraceSingleByChannel(Hit, S47Three::ToUE(Eye), S47Three::ToUE(Target), ECC_Visibility, Q)) return true;
		return FVector::Dist(S47Three::ToThree(Hit.ImpactPoint), Target) <= TruckReach;
	}
	FEyePick PickEye(US47Main* M, const FS47Truck& T, double X, double Z)
	{
		const double Dist = FMath::Clamp(FMath::Sqrt(X * X + Z * Z), 3.0, 5.0);
		const double Base = FMath::RadiansToDegrees(FMath::Atan2(X, -Z));
		UWorld* World = M->Web ? M->Web->GetWorld() : nullptr;
		const FVector Mid = T.LocalToWorld(FVector(0, .9, 0)), Roof = T.LocalToWorld(FVector(0, 1.6, 0));
		FEyePick First;
		for (int32 K = 0; K < int32(360. / StepDeg); ++K)
		{
			// 0, +15, -15, +30, -30 ... 180
			const double Turn = (K + 1) / 2 * StepDeg * (K % 2 ? 1. : -1.);
			const double Deg = Base + Turn, R = FMath::DegreesToRadians(Deg);
			FEyePick P; P.X = FMath::Sin(R) * Dist; P.Z = -FMath::Cos(R) * Dist; P.Deg = FMath::Fmod(Deg + 720., 360.); P.Turn = Turn;
			const FVector Foot = T.LocalToWorld(FVector(P.X, 0, P.Z));
			const double Fl = M->Player->Floor ? M->Player->Floor(Foot.X, Foot.Z) : double(NAN);
			const FVector Eye(Foot.X, (FMath::IsFinite(Fl) ? Fl : T.Position.Y) + M->Player->Eye, Foot.Z);
			P.bClear = ClearTo(World, Eye, Mid) && ClearTo(World, Eye, Roof);
			if (K == 0) First = P;
			if (P.bClear) return P;
		}
		return First;
	}
}
namespace SVV = S47VehicleViewsLocal;

void S47BeginVehicleViews(AS47Web* W)
{
	if (!W || !FParse::Param(FCommandLine::Get(), TEXT("S47VehicleViews"))) return;
	const TSharedRef<SVV::FState> State = MakeShared<SVV::FState>();
	State->bExit = !FParse::Param(FCommandLine::Get(), TEXT("S47VehicleViewsNoExit"));
	if (!FParse::Value(FCommandLine::Get(), TEXT("S47VehicleViewsDir="), State->Dir) || State->Dir.IsEmpty())
		State->Dir = FPaths::ProjectSavedDir() / TEXT("VehicleViews") / FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"));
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
			SVV::Hold(M, false);
			if (State->bHadCinematic) M->Story->SetCinematic(State->bPrevCinematic);
			if (bPass) { UE_LOG(LogS47VehicleViews, Display, TEXT("S47: vehicle views PASS %d pictures in %s; camera fixtures only"), SVV::ViewCount, *State->Dir); }
			else { UE_LOG(LogS47VehicleViews, Error, TEXT("S47: vehicle views FAIL %s"), *Why); }
			if (State->bExit) { if (bPass) FPlatformMisc::RequestExit(false); else FPlatformMisc::RequestExitWithStatus(false, 1); }
		};
		const double Now = FPlatformTime::Seconds();
		// a requested picture: nothing changes until it is completely on disk
		if (!State->Pending.IsEmpty())
		{
			if (SVV::PngWritten(State->Pending))
			{
				UE_LOG(LogS47VehicleViews, Display, TEXT("S47: vehicle picture written %s"), *State->Pending);
				State->Pending.Empty();
				++State->Index; State->Phase = SVV::EPhase::Place;
				if (State->Index >= SVV::ViewCount) Finish(true, TEXT("complete"));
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
		if (!Ses || !Ses->Active() || !Ses->Mail)
		{
			Finish(false, TEXT("requires a Freeform developer session for the mail car (add -S47Freeform -S47Relaunched)"));
			return;
		}
		const SVV::FView& V = SVV::Views[State->Index];
		if (!State->bHadCinematic) { State->bPrevCinematic = M->Story->IsCinematic(); State->bHadCinematic = true; }
		// the view placed and held: its hour set, the night held, the settling from now
		auto Settle = [State, M, Ses, Now, &V](double Secs)
		{
			SVV::Hold(M, true);
			SVV::AdvanceTo(*Ses, V.Hour);
			State->HeldClock = Ses->Clock(); State->Restarts = 0;
			State->Hold = Secs; State->Since = Now; State->SinceFrame = GFrameCounter;
			State->Phase = SVV::EPhase::Settle;
		};
		auto Aim = [M](double X, double Z, const FVector& Target)
		{
			M->Player->Place(X, Z, 0);
			const double Dx = Target.X - M->Player->Pos.X, Dz = Target.Z - M->Player->Pos.Z;
			M->Player->Yaw = FMath::Atan2(-Dx, -Dz);
			M->Player->Pitch = FMath::Atan2(Target.Y - (M->Player->FloorY + M->Player->Eye), FMath::Sqrt(Dx * Dx + Dz * Dz));
		};

		if (State->Phase == SVV::EPhase::Place)
		{
			// one tick: area, truck and camera; nothing is shot in it
			if (M->ModalOpen() && M->UI) M->UI->Close(true);
			M->Story->SetCinematic(true);
			if (M->World->bDriving && V.Kind != SVV::EKind::Cab) M->World->StopDriving();
			const bool bAreaChanged = M->World->Area != TEXT("saro");
			if (bAreaChanged && !M->World->bDriving) M->World->Enter(TEXT("saro"));
			if (V.Kind == SVV::EKind::Truck)
			{
				if (!State->bTruckParked) { M->World->PlaceTruck(TEXT("saro")); State->bTruckParked = true; }
				FS47Truck* T = M->World->SaroTruck();
				if (!T || !T->IsValid()) { Finish(false, TEXT("SARO 07 is not in the world")); return; }
				if (!T->Jeep2Cab()) UE_LOG(LogS47VehicleViews, Warning, TEXT("S47: vehicle views: SARO 07 is not Jeep 2 (-S47OldJeep, or its meshes missing)"));
				const SVV::FEyePick Pick = SVV::PickEye(M, *T, V.X, V.Z);
				UE_LOG(LogS47VehicleViews, Display, TEXT("S47: vehicle view %02d %s eye at %.0f deg round the truck (%+.0f from the plan), %.1f m, %s"),
					State->Index + 1, V.Place, Pick.Deg, Pick.Turn, FMath::Sqrt(Pick.X * Pick.X + Pick.Z * Pick.Z), Pick.bClear ? TEXT("clear line to the truck") : TEXT("NO clear line found, kept the plan's angle"));
				const FVector Foot = T->LocalToWorld(FVector(Pick.X, 0, Pick.Z));
				Aim(Foot.X, Foot.Z, T->LocalToWorld(FVector(0, .9, 0)));
				Settle(bAreaChanged ? 5.0 : 2.5);
			}
			else if (V.Kind == SVV::EKind::Mail)
			{
				Aim(V.X, V.Z, FVector(SVV::MailX, US47Night::SaroFloorAt(Web, SVV::MailX, SVV::MailZ) + 1.0, SVV::MailZ));
				if (Ses->Mail->CarrierStopped()) Settle(2.5);
				else { SVV::Hold(M, false); State->bMailSent = false; State->Phase = SVV::EPhase::Approach; State->Since = Now; }
			}
			else
			{
				State->bCabAsked = false; State->bTruckParked = false;
				SVV::Hold(M, false);
				State->Phase = SVV::EPhase::Approach; State->Since = Now;
			}
			UE_LOG(LogS47VehicleViews, Display, TEXT("S47: vehicle view %02d %s placed, clock %s"), State->Index + 1, V.Place, *M->Story->ClockText());
			return;
		}
		if (State->Phase == SVV::EPhase::Approach)
		{
			if (V.Kind == SVV::EKind::Mail)
			{
				// FS47Mail's own test show: the round made now, the car up the last stretch of the highway and standing at the box
				if (!State->bMailSent)
				{
					if (State->Since + .5 > Now) return; // the area and the box's seat settled first
					SVV::AdvanceTo(*Ses, V.Hour - SVV::MailLead / 3600.);
					FString Why;
					if (!Ses->Mail->TestRound(Why) || !Ses->Mail->CarrierDriving()) { Finish(false, TEXT("the mail car did not set out (not in SARO's area?)")); return; }
					UE_LOG(LogS47VehicleViews, Display, TEXT("S47: vehicle views: %s"), *Why);
					State->bMailSent = true; State->Since = Now;
					return;
				}
				if (Ses->Mail->CarrierStopped()) { Settle(2.5); return; }
				if (!Ses->Mail->CarrierDriving()) { Finish(false, TEXT("the mail car went by without stopping at the box")); return; }
				if (Now - State->Since > 60) Finish(false, TEXT("the mail car did not reach the box within 60 seconds"));
				return;
			}
			// S47Look86Views' cab: Roam schedules the real cab entry on Story::After(0.4), so the night runs until the cab is entered
			if (!M->World->bDriving)
			{
				if (!State->bCabAsked) { M->World->PlaceTruck(TEXT("saro")); M->World->Roam(TEXT("saro")); State->bCabAsked = true; State->Since = Now; }
				if (Now - State->Since > 20) Finish(false, TEXT("the cab was not entered within 20 seconds"));
				return;
			}
			Settle(3.0);
		}
		if (V.Kind == SVV::EKind::Cab)
		{
			// the truck held on its pad, the eye down at the dash (S47ProductionViews' -S47ProductionCab look), its lamps at night
			M->World->HoldTruck(1);
			if (FS47DriveController* D = M->World->CabDrive()) D->SetLook(-.08, -.32);
			if (V.Hour >= 19 || V.Hour < 6) if (FS47Truck* Truck = M->World->CabTruck()) { Truck->SetLightLevel(1); Truck->SetHeadlights(true); }
		}
		// the night held: a clock that moves (something releasing the hold) holds it again and starts the settling again, never in a
		// shot's tick
		if (FMath::Abs(Ses->Clock() - State->HeldClock) > 1)
		{
			if (++State->Restarts > 3) { Finish(false, TEXT("something keeps the Freeform clock running (a panel, the director camera?)")); return; }
			SVV::Hold(M, true);
			State->HeldClock = Ses->Clock(); State->Since = Now; State->SinceFrame = GFrameCounter;
			return;
		}
		if (Now - State->Since < State->Hold || GFrameCounter - State->SinceFrame < SVV::SettleFrames) return;
		const FString Name = FString::Printf(TEXT("%02d-%s-%s.png"), State->Index + 1, V.Place, *SVV::HourText(V.Hour));
		const FString File = State->Dir / Name;
		IFileManager::Get().MakeDirectory(*State->Dir, true);
		if (IFileManager::Get().FileExists(*File)) { Finish(false, TEXT("refusing to overwrite a picture (give a new -S47VehicleViewsDir=)")); return; }
		if (M->UI) M->UI->ClearToasts();
		FScreenshotRequest::RequestScreenshot(File, true, false);
		const FS47Truck* T = V.Kind == SVV::EKind::Cab ? M->World->CabTruck() : M->World->SaroTruck();
		UE_LOG(LogS47VehicleViews, Display, TEXT("S47: vehicle picture %s place=%s clock=%s day=%d eye=%.2f,%.2f,%.2f yaw=%.3f pitch=%.3f truck=%.2f,%.2f,%.2f jeep2=%d%s"),
			*Name, V.Place, *M->Story->ClockText(), Ses->Day(), M->Player->Pos.X, M->Player->FloorY + M->Player->Eye, M->Player->Pos.Z, M->Player->Yaw, M->Player->Pitch,
			T ? T->Position.X : 0., T ? T->Position.Y : 0., T ? T->Position.Z : 0., T && T->Jeep2Cab() ? 1 : 0,
			V.Kind == SVV::EKind::Cab ? TEXT(" (cab camera)") : V.Kind == SVV::EKind::Mail ? (Ses->Mail->CarrierStopped() ? TEXT(" (mail car at the box)") : TEXT(" (mail car NOT at the box)")) : TEXT(""));
		State->Pending = File; State->RequestedAt = Now;
		State->Phase = SVV::EPhase::Shot;
	}, .1f, true);
}
