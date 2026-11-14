#include "S47FieldChaseTest.h"
#include "S47FarmSite.h"
#include "S47FieldChase.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"

// FIELD-CHASE-20261114: see S47FieldChaseTest.h. Developer-driven, not a player's acceptance: the scripted player is placed along its
// route each frame at a run, so what is measured is the body's sight, hearing, search and giving up, not the walker's collision.
namespace
{
	using EPhase = FS47FieldChase::EPhase;
	struct FState
	{
		bool bChecked = false, bOn = false, bDone = false;
		int32 Stage = 0, Leg = 0, Night = 0;
		double Age = 0, StageAge = 0, SearchAt = -1, LostAt = -1, Nearest = 1e6;
		bool bSearched = false, bLost = false, bFound = false, bHuntedTwice = false, bPassed = false;
		FVector Start = FVector::ZeroVector, Mound = FVector::ZeroVector, Last = FVector::ZeroVector;
		TArray<FVector> Route;
		TWeakObjectPtr<UStaticMeshComponent> Box;
	};
	FState S;
	constexpr double RunMps = 4.5, Timeout = 240;

	void Finish(bool bGood, const FString& Why)
	{
		S.bDone = true;
		UE_LOG(LogTemp, Display, TEXT("S47: field chase test %s: %s"), bGood ? TEXT("PASS") : TEXT("FAIL"), *Why);
		if (UStaticMeshComponent* C = S.Box.Get()) C->DestroyComponent();
		FPlatformMisc::RequestExitWithStatus(false, bGood ? 0 : 1);
	}
	void Go(int32 Stage) { S.Stage = Stage; S.StageAge = 0; }
	double GroundY(UWorld* W, double X, double Y, double Z)
	{
		FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(S47FieldChaseTestGround), true);
		if (W && W->LineTraceSingleByChannel(Hit, S47Three::ToUE(FVector(X, Y + 30, Z)), S47Three::ToUE(FVector(X, Y - 30, Z)), ECC_Visibility, Q)) return S47Three::ToThree(Hit.ImpactPoint).Y;
		return Y;
	}
	UStaticMeshComponent* PutMound(US47Main* M, const FVector& Centre)
	{
		auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		if (!Cube || !M->Web) return nullptr;
		auto* C = NewObject<UStaticMeshComponent>(M->Web, TEXT("S47FieldChaseTestMound"));
		C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(M->Web->GetRootComponent()); C->SetStaticMesh(Cube);
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		C->RegisterComponent();
		// The cube is a metre a side about its middle: 8 by 8 m, 4 m high, half a metre into the ground.
		const FVector Ue = S47Three::DirToUE(FVector(8, 4, 8));
		C->SetWorldLocation(S47Three::ToUE(Centre + FVector(0, 1.5, 0)));
		C->SetWorldScale3D(FVector(FMath::Abs(Ue.X), FMath::Abs(Ue.Y), FMath::Abs(Ue.Z)));
		return C;
	}
	FString Where(const FVector& P) { return FString::Printf(TEXT("%.1f %.1f %.1f"), P.X, P.Y, P.Z); }
}

namespace S47FieldChaseTest
{
	void Step(US47Main* M, FS47FarmSite& Site, double Dt)
	{
		if (!S.bChecked) { S.bChecked = true; S.bOn = FParse::Param(FCommandLine::Get(), TEXT("S47FieldChaseTest")); }
		if (!S.bOn || S.bDone || !M || !FMath::IsFinite(Dt) || Dt <= 0) return;
		S.Age += Dt; S.StageAge += Dt;
		if (S.Age > Timeout) { Finish(false, FString::Printf(TEXT("bounded %.0f-second timeout at stage %d"), Timeout, S.Stage)); return; }
		if (!M->Freeform || !M->Freeform->Active() || !M->Player || !M->Web || !M->World || !M->Night || !M->Night->Flashlight || !M->Freeform->Taken) return;
		auto& Lamp = *M->Night->Flashlight; auto& Tk = *M->Freeform->Taken; auto& P = *M->Player;
		const FS47FieldChase& C = Site.FieldChase();
		const auto LampOff = [&] { if (Lamp.bOn) Lamp.Toggle(); };
		const TOptional<FVector> Body = Site.VisitBodyEye();
		if (S.Stage >= 1 && Tk.Busy()) { Finish(false, FString::Printf(TEXT("the player was taken at stage %d (phase %s)"), S.Stage, FS47FieldChase::PhaseName(C.Phase()))); return; }

		if (S.Stage == 0)
		{
			if (S.StageAge < 3) return;
			if (M->Web->Area() != TEXT("saro")) { Finish(false, TEXT("needs a Freeform start on the SARO grounds")); return; }
			if (M->World->bDriving) { Finish(false, TEXT("needs the player on foot")); return; }
			if (M->Freeform->Director) M->Freeform->Director->Stop();
			if (M->UI) M->UI->Close(true);
			Site.ArmFarm(M->Freeform->Clock());
			S.Start = Site.Centre();
			UWorld* W = M->Web->GetWorld();
			S.Start.Y = GroundY(W, S.Start.X, S.Start.Y, S.Start.Z);
			S.Mound = S.Start + FVector(0, 0, 9); S.Mound.Y = GroundY(W, S.Mound.X, S.Start.Y, S.Mound.Z);
			S.Box = PutMound(M, S.Mound);
			if (!S.Box.IsValid()) { Finish(false, TEXT("no cube mesh for the mound")); return; }
			// The route is laid once the body is out (stage 1): round the mound away from it, and on in the mound's shadow.
			S.Route.Reset();
			// Yaw 0 looks down -Z (AS47Walker); the mound is at +Z, so PI faces it. The body comes out of the view (FS47FarmSite::PutBody),
			// so it comes from behind the player, with the mound ahead of them to run for. (Was 0: the mound behind the player hid the
			// place straight behind, the body came out 20 m off to one side, and the fixed route ran on into the open towards it.)
			P.Place(S.Start.X, S.Start.Z, PI); P.Pitch = 0; LampOff();
			S.Night = FS47FreeformSession::NightOf(M->Freeform->Clock());
			Site.TestChase(1);
			UE_LOG(LogTemp, Display, TEXT("S47: field chase test: player at %s facing the mound at %s, night %d; the low one comes"), *Where(S.Start), *Where(S.Mound), S.Night);
			Go(1); return;
		}
		if (S.Stage == 1)
		{
			LampOff();
			if (Site.VisitStage() == 4) { Finish(false, TEXT("the visit ended before the low one came")); return; }
			if (S.StageAge > 40) { Finish(false, TEXT("the low one never came out (no clear ground behind the player?)")); return; }
			if (Site.VisitStage() < 2) return;
			if (C.Phase() != EPhase::Hunt || !C.Hunted()) { Finish(false, TEXT("spotted as it came out, it must hunt")); return; }
			if (!Body) { Finish(false, TEXT("the low one hunts but has no eye to lay the run from")); return; }
			// The run, from where the body is: U from it through the mound, V across. Round the mound's side (the side the player is
			// already on), behind its far corner, and on 26 m behind it in its shadow: well out of the low one's reach of a player
			// crouched, still and dark (about 13 to 18 m) from anywhere on its search ring round the place it lost them.
			FVector U = S.Mound - *Body; U.Y = 0; U = U.GetSafeNormal(); if (U.IsNearlyZero()) U = FVector(0, 0, 1);
			const FVector V(-U.Z, 0, U.X);
			const double Side = FVector::DotProduct(S.Start - S.Mound, V) < 0 ? -1. : 1.;
			S.Route = { S.Mound - U * 2 + V * (Side * 6.5), S.Mound + U * 5 + V * (Side * 5.5), S.Mound + U * 9 + V * (Side * 1.5), S.Mound + U * 26 };
			UE_LOG(LogTemp, Display, TEXT("S47: field chase test: it hunts from %s, %.1f m off; the player runs round the mound to %s"), *Where(*Body), Site.VisitBodyDistance(), *Where(S.Route.Last()));
			S.Leg = 0; Go(2); return;
		}
		if (S.Stage == 2)
		{
			// The run: at 4.5 m/s along the route, the lamp off.
			LampOff();
			const FVector Feet(P.Pos.X, 0, P.Pos.Z);
			FVector To = S.Route[S.Leg]; To.Y = 0;
			const FVector D = To - Feet; const double Step = RunMps * Dt;
			if (D.Size() <= Step)
			{
				P.Place(To.X, To.Z, P.Yaw);
				if (++S.Leg >= S.Route.Num())
				{
					P.bCrouch = true; P.CrouchK = 1;
					// Measured, not assumed: the mound (ECC_Visibility) between the body's eye and the player, and how far from the last place.
					bool bHidden = false;
					if (Body && S.Box.IsValid())
					{
						FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(S47FieldChaseTestMound), true);
						const FVector Eye(P.Pos.X, P.FloorY + 1.0, P.Pos.Z);
						bHidden = M->Web->GetWorld()->LineTraceSingleByChannel(Hit, S47Three::ToUE(*Body), S47Three::ToUE(Eye), ECC_Visibility, Q) && Hit.GetComponent() == S.Box.Get();
					}
					const double FromLast = FVector2D::Distance(FVector2D(P.Pos.X, P.Pos.Z), FVector2D(C.LastKnown().X, C.LastKnown().Z));
					UE_LOG(LogTemp, Display, TEXT("S47: field chase test: behind the mound and away at %s, crouched, lamp off, still; phase %s, last known %s (%.1f m off), body %s, mound in between %d"), *Where(S.Route.Last()), FS47FieldChase::PhaseName(C.Phase()), *Where(C.LastKnown()), FromLast, Body ? *Where(*Body) : TEXT("?"), bHidden);
					if (FromLast < 12) { Finish(false, FString::Printf(TEXT("the run ended %.1f m from the last place it saw the player: it saw them on the way (the mound did not hide the run)"), FromLast)); return; }
					Go(3);
				}
				return;
			}
			const FVector Dir = D.GetSafeNormal();
			P.Place(Feet.X + Dir.X * Step, Feet.Z + Dir.Z * Step, FMath::Atan2(-Dir.X, -Dir.Z)); // facing the way they run (yaw 0 looks down -Z)
			if (S.StageAge > 30) Finish(false, TEXT("the run did not end"));
			return;
		}
		if (S.Stage == 3)
		{
			LampOff(); P.bCrouch = true;
			if (C.Phase() == EPhase::Search && !S.bSearched) { S.bSearched = true; S.SearchAt = S.Age; S.Last = C.SearchCentre(); UE_LOG(LogTemp, Display, TEXT("S47: field chase test: it searches round %s"), *Where(S.Last)); }
			if (S.bSearched && C.Phase() == EPhase::Hunt && !S.bFound) { S.bFound = true; UE_LOG(LogTemp, Display, TEXT("S47: field chase test: it found the player again, from %s"), Body ? *Where(*Body) : TEXT("?")); }
			if (S.bSearched && Body) S.Nearest = FMath::Min(S.Nearest, FVector2D::Distance(FVector2D(Body->X, Body->Z), FVector2D(S.Last.X, S.Last.Z)));
			if (C.Phase() == EPhase::Lost && !S.bLost) { S.bLost = true; S.LostAt = S.Age; UE_LOG(LogTemp, Display, TEXT("S47: field chase test: it gave up after %.1f s of searching"), S.LostAt - S.SearchAt); }
			if (Site.VisitStage() == 4)
			{
				const double Searched = S.bLost && S.SearchAt >= 0 ? S.LostAt - S.SearchAt : -1;
				const double Want = FS47FieldChase::Temper(1).SearchSeconds;
				const bool bGood = S.bSearched && S.bLost && !S.bFound && S.Nearest < 3. && Searched >= Want - 1. && Site.ChaseNightNow() == S.Night;
				if (!bGood) { Finish(false, FString::Printf(TEXT("search %d (round %s, came within %.1f m), found again %d, gave up %d after %.1f s of %.0f, chase night %d of %d"), S.bSearched, *Where(S.Last), S.Nearest, S.bFound, S.bLost, Searched, Want, Site.ChaseNightNow(), S.Night)); return; }
				UE_LOG(LogTemp, Display, TEXT("S47: field chase test: part one ok: last known %s used (came within %.1f m), searched %.1f s, gave up, not taken"), *Where(S.Last), S.Nearest, Searched);
				// The night's one is spent: a second visit, the player standing in the open with the lamp on, must not hunt.
				P.Place(S.Start.X, S.Start.Z, 0); P.bCrouch = false; P.CrouchK = 0;
				if (!Lamp.bOn) Lamp.Toggle();
				Site.TestChase(1);
				Go(4); return;
			}
			if (S.StageAge > 75) Finish(false, FString::Printf(TEXT("no end to the search after 75 s (phase %s)"), FS47FieldChase::PhaseName(C.Phase())));
			return;
		}
		if (S.Stage == 4)
		{
			S.bHuntedTwice |= C.Phase() == EPhase::Hunt;
			S.bPassed |= C.Phase() == EPhase::Lost && !C.Hunted();
			const bool bOver = Site.VisitStage() == 4 && S.StageAge > 2;
			if (bOver || S.StageAge > 45)
			{
				if (S.bHuntedTwice) { Finish(false, TEXT("a second visit the same night hunted: one dangerous meeting a night")); return; }
				if (!S.bPassed) { Finish(false, FString::Printf(TEXT("the second visit the same night never looked and went (stage %d, phase %s)"), Site.VisitStage(), FS47FieldChase::PhaseName(C.Phase()))); return; }
				Finish(true, TEXT("the low one searched the last place it saw the player, gave up and went; the second visit the same night looked and went without hunting"));
			}
		}
	}
}
