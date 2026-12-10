#include "S47EastWingAiTest.h"
#include "S47EastWing.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Glimpses.h"
#include "S47Inter.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Noise.h"
#include "S47RoswellBrain.h"
#include "S47RoswellGroup.h"
#include "S47Startup.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/PrimitiveComponent.h"
#include "Containers/Ticker.h"
#include "CoreGlobals.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace S47EastWingAiTestLocal
{
	constexpr double TimeoutSeconds = 240.0;
	constexpr double PlayerCapsuleRadiusCm = 27.0;
	constexpr double PlayerCapsuleHalfHeightCm = 70.0;
	constexpr double ProbeHeightM = 0.90;

	struct FSpawnSpot
	{
		double X = 0.0;
		double Z = 0.0;
		double Yaw = 0.0;
	};

	const FSpawnSpot SpawnSpots[] = {
		{ 32.8, -2.5, UE_DOUBLE_PI * 0.5 },   // Garage looking west through open doorway into Room 1 (parts store)
		{ 27.4, -2.5, -UE_DOUBLE_PI * 0.5 },  // Room 1 west side looking east
		{ 32.8,  3.4, UE_DOUBLE_PI * 0.5 },   // Garage looking west through open doorway into Room 2 (calibration)
		{ 27.2,  3.0, -UE_DOUBLE_PI * 0.5 },  // Room 2 west side looking east
	};

	bool IsInterOpen(const US47Main* Main, const TCHAR* InteractId)
	{
		if (!Main || !Main->Inter) return false;
		const FS47Interactable* It = Main->Inter->Get(InteractId);
		return It && It->Label && It->Label().StartsWith(TEXT("Close "));
	}

	bool SetInterOpen(US47Main* Main, const TCHAR* InteractId, bool bWantOpen)
	{
		if (!Main || !Main->Inter) return false;
		FS47Interactable* It = Main->Inter->Get(InteractId);
		if (!It || !It->Use || !It->Label) return false;
		const bool bCurrentlyOpen = It->Label().StartsWith(TEXT("Close "));
		if (bCurrentlyOpen != bWantOpen)
		{
			It->Use();
		}
		return true;
	}

	bool IsLockEnabled(const AS47Web* Web, const TCHAR* LockId)
	{
		if (!Web) return false;
		for (const FS47Rect& Rect : Web->Colliders())
		{
			if (Rect.Id == LockId) return Rect.bEnabled;
		}
		return false;
	}

	bool ShouldIgnoreComponent(const AS47Web* Web, const UPrimitiveComponent* Comp, int32 ElementIndex)
	{
		if (!Comp) return false;
		if (Comp->GetName().Contains(TEXT("Roswell"))) return true;
		if (Web)
		{
			if (Web->OutOfArea(Comp)) return true;
			if (const FS47WebNode* Node = Web->Node(Web->NodeOf(Comp)))
			{
				if (Node->Name.StartsWith(TEXT("proxy"))) return true;
			}
		}
		if (const UMaterialInterface* Mat = Comp->GetMaterial(FMath::Max<int32>(0, ElementIndex)))
		{
			float Opacity = 1.0f;
			Mat->GetScalarParameterValue(TEXT("Opacity"), Opacity);
			if (Mat->GetBlendMode() == BLEND_Additive || (Mat->GetBlendMode() == BLEND_Translucent && Opacity < 0.5f))
			{
				return true;
			}
		}
		return false;
	}

	double Dist2D(const FVector& A, const FVector& B)
	{
		return FVector2D::Distance(FVector2D(A.X, A.Z), FVector2D(B.X, B.Z));
	}
}

FS47EastWingAiTest::FS47EastWingAiTest(US47Main* Main) : M(Main)
{
	FString Dir;
	if (FParse::Value(FCommandLine::Get(), TEXT("S47EastWingAiTest="), Dir) && !Dir.IsEmpty())
	{
		bEnabled = true;
		Root = Dir;
	}
	else if (FParse::Param(FCommandLine::Get(), TEXT("S47EastWingAiTest")))
	{
		bEnabled = true;
		Root = FPaths::ProjectSavedDir() / TEXT("EastWingAiTest");
	}
}

void FS47EastWingAiTest::Start(US47Main* Main)
{
	if (!Main) return;
	const TSharedPtr<FS47EastWingAiTest> Test = MakeShared<FS47EastWingAiTest>(Main);
	if (!Test->bEnabled) return;
	const TWeakObjectPtr<US47Main> WeakMain = Main;
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakMain, Test](float Dt)
	{
		if (!WeakMain.IsValid() || IsEngineExitRequested() || GExitPurge) return false;
		return Test->Step(double(Dt));
	}));
}

FS47RoswellGroup* FS47EastWingAiTest::Group() const
{
	return M && M->Night && M->Night->Glimpses ? M->Night->Glimpses->RoswellGroup() : nullptr;
}

void FS47EastWingAiTest::Line(bool bGood, const FString& Case, const FString& Text)
{
	bOk &= bGood;
	auto Obj = S47J::New();
	S47J::Set(Obj, TEXT("passed"), bGood);
	S47J::Set(Obj, TEXT("case"), Case);
	S47J::Set(Obj, TEXT("check"), Text);
	Evidence.Add(MakeShared<FJsonValueObject>(Obj));
	if (bGood)
	{
		UE_LOG(LogTemp, Display, TEXT("S47: eastwing ai test PASS %s: %s"), *Case, *Text);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("S47: eastwing ai test FAIL %s: %s"), *Case, *Text);
	}
}

void FS47EastWingAiTest::Shot(const TCHAR* Name)
{
	LastShotPath = Root / (FString(Name) + TEXT(".png"));
	FScreenshotRequest::RequestScreenshot(LastShotPath, false, false);
	UE_LOG(LogTemp, Display, TEXT("S47: eastwing ai test picture %s"), *LastShotPath);
}

void FS47EastWingAiTest::LookAt(const FVector& TargetThree)
{
	if (!M || !M->Player) return;
	const FVector Eye(M->Player->Pos.X, M->Player->FloorY + M->Player->Eye, M->Player->Pos.Z);
	const FVector Delta = TargetThree - Eye;
	M->Player->Yaw = FMath::Atan2(-Delta.X, -Delta.Z);
	M->Player->Pitch = FMath::Clamp(FMath::Atan2(Delta.Y, FVector2D(Delta.X, Delta.Z).Size()), -1.2, 1.2);
}

void FS47EastWingAiTest::CollectAlienIgnore(TArray<const UPrimitiveComponent*>& OutIgnore) const
{
	OutIgnore.Reset();
	if (const FS47RoswellGroup* Grp = Group(); Grp && AlienId > 0)
	{
		if (const UPrimitiveComponent* Body = Grp->PhotoBody(AlienId))
		{
			OutIgnore.Add(Body);
		}
	}
	if (M && M->Web && M->Night && M->Night->Glimpses)
	{
		M->Night->Glimpses->Figure().Traverse([&](FS47Obj Obj)
		{
			if (const FS47WebNode* Node = M->Web->Node(Obj.I))
			{
				if (const UPrimitiveComponent* Comp = Cast<UPrimitiveComponent>(Node->Comp.Get()))
				{
					OutIgnore.Add(Comp);
				}
			}
		});
	}
}

bool FS47EastWingAiTest::TraceClear(const FVector& FromThree, const FVector& ToThree, const TArray<const UPrimitiveComponent*>& Ignore, FString* OutHit) const
{
	if (OutHit) OutHit->Reset();
	if (!M || !M->Web || !M->Web->GetWorld()) return false;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(S47EastWingAiTrace), true);
	for (const UPrimitiveComponent* Comp : Ignore)
	{
		if (Comp) Query.AddIgnoredComponent(Comp);
	}
	const FVector StartUE = S47Three::ToUE(FromThree);
	const FVector EndUE = S47Three::ToUE(ToThree);
	for (int32 Attempt = 0; Attempt < 16; ++Attempt)
	{
		FHitResult Hit;
		if (!M->Web->GetWorld()->LineTraceSingleByChannel(Hit, StartUE, EndUE, ECC_Visibility, Query))
		{
			return true;
		}
		const UPrimitiveComponent* Comp = Hit.GetComponent();
		if (!Comp) return false;
		if (!S47EastWingAiTestLocal::ShouldIgnoreComponent(M->Web.Get(), Comp, Hit.ElementIndex))
		{
			if (OutHit) *OutHit = GetNameSafe(Comp);
			return false;
		}
		Query.AddIgnoredComponent(Comp);
	}
	if (OutHit) *OutHit = TEXT("trace-limit");
	return false;
}

bool FS47EastWingAiTest::CapsuleClear(const FVector& FromThree, const FVector& ToThree, const TArray<const UPrimitiveComponent*>& Ignore, FString* OutHit) const
{
	if (OutHit) OutHit->Reset();
	if (!M || !M->Web || !M->Web->GetWorld()) return false;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(S47EastWingAiCapsule), true);
	Query.bFindInitialOverlaps = true;
	for (const UPrimitiveComponent* Comp : Ignore)
	{
		if (Comp) Query.AddIgnoredComponent(Comp);
	}
	const FCollisionShape Capsule = FCollisionShape::MakeCapsule(
		S47EastWingAiTestLocal::PlayerCapsuleRadiusCm,
		S47EastWingAiTestLocal::PlayerCapsuleHalfHeightCm);
	const FVector StartUE = S47Three::ToUE(FromThree);
	const FVector EndUE = S47Three::ToUE(ToThree);
	for (int32 Attempt = 0; Attempt < 16; ++Attempt)
	{
		FHitResult Hit;
		if (!M->Web->GetWorld()->SweepSingleByChannel(Hit, StartUE, EndUE, FQuat::Identity, ECC_Visibility, Capsule, Query))
		{
			return true;
		}
		const UPrimitiveComponent* Comp = Hit.GetComponent();
		if (!Comp) return false;
		if (!S47EastWingAiTestLocal::ShouldIgnoreComponent(M->Web.Get(), Comp, Hit.ElementIndex))
		{
			if (OutHit) *OutHit = GetNameSafe(Comp);
			return false;
		}
		Query.AddIgnoredComponent(Comp);
	}
	if (OutHit) *OutHit = TEXT("sweep-limit");
	return false;
}

void FS47EastWingAiTest::Finish(const FString& Why)
{
	if (bDone) return;
	bDone = true;
	Stage = EStage::Done;
	if (M && M->Player)
	{
		M->Player->TestMove.Reset();
		M->Player->bTestRun = false;
	}
	if (M && M->Night && M->Night->Glimpses)
	{
		M->Night->Glimpses->DevClear();
	}
	S47Noise::Clear();
	auto Obj = S47J::New();
	S47J::Set(Obj, TEXT("status"), bOk ? TEXT("PASS") : TEXT("FAIL"));
	S47J::Set(Obj, TEXT("reason"), Why);
	if (M && M->EastWing && M->Web)
	{
		auto Doors = S47J::New();
		S47J::Set(Doors, TEXT("personnelOpen"), S47EastWingAiTestLocal::IsInterOpen(M, TEXT("eastwing:personnel-door")));
		S47J::Set(Doors, TEXT("serviceOpen"), S47EastWingAiTestLocal::IsInterOpen(M, TEXT("eastwing:service-door")));
		S47J::Set(Doors, TEXT("garageShut"), M->EastWing->GarageShut());
		S47J::Set(Doors, TEXT("lockPersonnel"), S47EastWingAiTestLocal::IsLockEnabled(M->Web.Get(), TEXT("eastwing:lock-personnel")));
		S47J::Set(Doors, TEXT("lockService"), S47EastWingAiTestLocal::IsLockEnabled(M->Web.Get(), TEXT("eastwing:lock-service")));
		S47J::Set(Doors, TEXT("lockGarage"), S47EastWingAiTestLocal::IsLockEnabled(M->Web.Get(), TEXT("eastwing:lock-garage")));
		S47J::Set(Obj, TEXT("doors"), Doors);
	}
	if (bDoorsSaved && M && M->EastWing)
	{
		S47EastWingAiTestLocal::SetInterOpen(M, TEXT("eastwing:personnel-door"), bPersonnelWasOpen);
		S47EastWingAiTestLocal::SetInterOpen(M, TEXT("eastwing:service-door"), bServiceWasOpen);
		if (!bGarageWasShut)
		{
			M->EastWing->TestDoorUp();
		}
	}
	Obj->SetArrayField(TEXT("evidence"), Evidence);
	S47J::Set(Obj, TEXT("method"), TEXT("Isolated /tmp Freeform SARO run with built native East Wing. Scenario A spawns a real small figure via DevSpawn inside East Wing, logs real door states, verifies ECC_Visibility partition wall occlusion vs doorway clearance, fires two S47Noise::Make sounds (louder occluded Room 0 vs clearer unoccluded Room 3), and observes live sensory memory and routing. Scenario B closes the personnel door (LeafOpen[0]) via Inter->Use, verifies blocked exit, and verifies player-capsule UWorld sweeps plus live AS47Walker TestMove escape across Room 0 -> Room 2 -> Room 3 to both the open service door and raised roll-up garage door."));
	S47J::Set(Obj, TEXT("limits"), TEXT("Automated test harness using developer spawn and scripted TestMove waypoints; visual screenshots are saved for inspection rather than evaluated automatically."));
	IFileManager::Get().MakeDirectory(*Root, true);
	FFileHelper::SaveStringToFile(S47J::Write(Obj, true), *(Root / TEXT("result.json")));
	UE_LOG(LogTemp, Display, TEXT("S47: eastwing ai test %s: %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *Why);
	FPlatformMisc::RequestExitWithStatus(false, bOk ? 0 : 1);
}

bool FS47EastWingAiTest::Step(double Dt)
{
	if (!bEnabled || bDone) return false;
	const double Now = FPlatformTime::Seconds();
	if (Started == 0.0)
	{
		Started = Now;
		IFileManager::Get().MakeDirectory(*Root, true);
		FString User;
		FParse::Value(FCommandLine::Get(), TEXT("UserDir="), User);
		if (!User.StartsWith(TEXT("/tmp/")))
		{
			Line(false, TEXT("setup"), TEXT("explicit temporary UserDir under /tmp/ required"));
			Finish(TEXT("explicit temporary UserDir required"));
			return false;
		}
	}
	if (Now - Started > S47EastWingAiTestLocal::TimeoutSeconds)
	{
		Line(false, TEXT("test"), FString::Printf(TEXT("timed out at stage %d"), int32(Stage)));
		Finish(TEXT("timed out"));
		return false;
	}
	if (!M || !M->Flow || !M->Web || !M->Web->IsLoaded() || !M->Player || !M->World || !M->EastWing || !M->Inter || M->Flow->bStarting || S47Startup::Blocking())
	{
		return true;
	}
	if (!M->IsFreeform() || !M->Freeform || !M->Freeform->Active())
	{
		if (!bStartedFreeform)
		{
			bStartedFreeform = true;
			US47Flow::FStart StartArgs;
			StartArgs.bDev = true;
			StartArgs.bFreeform = true;
			M->Flow->StartGame(StartArgs);
		}
		return true;
	}
	if (M->Mode != US47Main::EMode::Play) return true;
	Clock += FMath::Clamp(Dt, 0.0, 0.25);

	switch (Stage)
	{
	case EStage::Wait:
	{
		if (M->World->bDriving)
		{
			M->World->StopDriving();
			return true;
		}
		if (M->Web->Area() != TEXT("saro"))
		{
			M->World->Enter(TEXT("saro"));
			At = Clock;
			return true;
		}
		if (!M->EastWing->Built()) return true;
		if (M->Freeform->Director) M->Freeform->Director->TestHush(true);
		if (M->UI)
		{
			M->UI->Close(true);
			M->UI->ClearToasts();
		}
		M->Player->bHeadMotion = false;
		M->Player->TestMove.Reset();
		if (Clock - At < 2.0) return true;
		if (!M->Inter->Get(TEXT("eastwing:personnel-door")) || !M->Inter->Get(TEXT("eastwing:service-door")) || !M->Inter->Get(TEXT("eastwing:garage-door-in")))
		{
			return true;
		}
		if (!M->Night || !M->Night->Glimpses || !M->Night->Glimpses->HasNativeBody())
		{
			Line(false, TEXT("setup"), TEXT("no native small body (FS47Glimpses::HasNativeBody)"));
			Finish(TEXT("no native small body"));
			return false;
		}
		bPersonnelWasOpen = S47EastWingAiTestLocal::IsInterOpen(M, TEXT("eastwing:personnel-door"));
		bServiceWasOpen = S47EastWingAiTestLocal::IsInterOpen(M, TEXT("eastwing:service-door"));
		bGarageWasShut = M->EastWing->GarageShut();
		bDoorsSaved = true;

		// Known initial door state: personnel door closed (LeafOpen[0] = false), service door open (LeafOpen[1] = true), garage raised.
		S47EastWingAiTestLocal::SetInterOpen(M, TEXT("eastwing:personnel-door"), false);
		S47EastWingAiTestLocal::SetInterOpen(M, TEXT("eastwing:service-door"), true);
		if (M->EastWing->GarageShut())
		{
			M->EastWing->TestDoorUp();
		}
		Stage = EStage::SetupDoors;
		At = Clock;
		return true;
	}
	case EStage::SetupDoors:
	{
		const bool bPersOpen = S47EastWingAiTestLocal::IsInterOpen(M, TEXT("eastwing:personnel-door"));
		const bool bServOpen = S47EastWingAiTestLocal::IsInterOpen(M, TEXT("eastwing:service-door"));
		const bool bGarShut = M->EastWing->GarageShut();
		const bool bLockPers = S47EastWingAiTestLocal::IsLockEnabled(M->Web.Get(), TEXT("eastwing:lock-personnel"));
		const bool bLockServ = S47EastWingAiTestLocal::IsLockEnabled(M->Web.Get(), TEXT("eastwing:lock-service"));
		const bool bLockGar = S47EastWingAiTestLocal::IsLockEnabled(M->Web.Get(), TEXT("eastwing:lock-garage"));
		if (Clock - At < 0.8 || bPersOpen || !bServOpen || bGarShut || !bLockPers || bLockServ || bLockGar)
		{
			if (Clock - At > 15.0)
			{
				Line(false, TEXT("doors"), FString::Printf(TEXT("doors did not reach known state: pers=%d(lock=%d) serv=%d(lock=%d) garShut=%d(lock=%d)"),
					int32(bPersOpen), int32(bLockPers), int32(bServOpen), int32(bLockServ), int32(bGarShut), int32(bLockGar)));
				Finish(TEXT("doors setup failed"));
				return false;
			}
			return true;
		}

		Line(true, TEXT("doors"), FString::Printf(TEXT("known door state: personnelOpen=%d (lock=%d), serviceOpen=%d (lock=%d), garageShut=%d (lock=%d)"),
			int32(bPersOpen), int32(bLockPers), int32(bServOpen), int32(bLockServ), int32(bGarShut), int32(bLockGar)));

		FString DoorHit;
		const bool bDoorTraceClear = TraceClear(FVector(21.85, 1.0, 4.5), FVector(21.85, 1.0, 6.5), {}, &DoorHit);
		Line(!bDoorTraceClear, TEXT("scenario-a-door-trace"),
			FString::Printf(TEXT("closed personnel door (LeafOpen[0]=0) blocks ECC_Visibility trace (%s)"),
				bDoorTraceClear ? TEXT("UNBLOCKED") : *DoorHit));

		M->Night->Glimpses->DevClear();
		S47Noise::Clear();
		if (M->Night->Flashlight) M->Night->Flashlight->bOn = false;

		SpotTry = 0;
		const auto& Sp = S47EastWingAiTestLocal::SpawnSpots[SpotTry];
		M->Player->Place(Sp.X, Sp.Z, Sp.Yaw);
		M->Player->SettleOnFloor();
		Stage = EStage::Spawn;
		At = Clock;
		return true;
	}
	case EStage::Spawn:
	{
		if (Clock - At < 0.4) return true;
		const int32 Spawned = M->Night->Glimpses->DevSpawn(1, FS47RoswellBrain::EMode::Curious);
		const TArray<FS47RoswellGroup::FView> Views = M->Night->Glimpses->Individuals();
		const int32 RoomIdx = !Views.IsEmpty() ? FS47EastWing::RoomAt(Views[0].Pos.X, Views[0].Pos.Z) : -1;
		const bool bFarEnoughFromLabSound = !Views.IsEmpty() && S47EastWingAiTestLocal::Dist2D(Views[0].Pos, FVector(21.8, 0.0, -3.2)) > 6.8;
		if (Spawned < 1 || Views.IsEmpty() || (RoomIdx != 1 && RoomIdx != 2) || !bFarEnoughFromLabSound)
		{
			M->Night->Glimpses->DevClear();
			++SpotTry;
			if (SpotTry >= int32(UE_ARRAY_COUNT(S47EastWingAiTestLocal::SpawnSpots)))
			{
				Line(false, TEXT("spawn"), FString::Printf(TEXT("failed to DevSpawn small alien inside Room 1 or Room 2 across %d spots"), SpotTry));
				Finish(TEXT("spawn failed"));
				return false;
			}
			const auto& Sp = S47EastWingAiTestLocal::SpawnSpots[SpotTry];
			M->Player->Place(Sp.X, Sp.Z, Sp.Yaw);
			M->Player->SettleOnFloor();
			At = Clock;
			return true;
		}

		AlienId = Views[0].Id;
		AlienStart = Views[0].Pos;
		StartRoom = RoomIdx;
		MinAlienX = AlienStart.X;
		Line(true, TEXT("spawn"), FString::Printf(TEXT("spawned small alien id=%d inside Room %d at %s"), AlienId, StartRoom, *AlienStart.ToCompactString()));
		LookAt(Views[0].Eye);
		Shot(TEXT("00-setup"));

		// Move player out of sight and earshot on the south apron before firing sounds so sight/footsteps never mask S47Noise.
		M->Player->Place(27.0, 12.0, UE_DOUBLE_PI);
		M->Player->SettleOnFloor();
		ObserveSub = 0;
		bSoundHeard = false;
		Stage = EStage::ObserveSound;
		At = Clock;
		return true;
	}
	case EStage::ObserveSound:
	{
		const TArray<FS47RoswellGroup::FView> Views = M->Night->Glimpses->Individuals();
		if (Views.IsEmpty() || Views[0].Id != AlienId)
		{
			Line(false, TEXT("scenario-a"), TEXT("spawned figure disappeared during Scenario A"));
			Finish(TEXT("figure lost"));
			return false;
		}
		const FS47RoswellGroup::FView& V = Views[0];

		if (ObserveSub == 0)
		{
			if (Clock - At < 0.3) return true;
			Sound1 = FVector(21.8, 0.0, -3.2); // Inside Room 0 (Test Lab), behind solid LabWallA partition at X=26.0
			Sound2 = StartRoom == 1 ? FVector(33.2, 0.0, -2.5) : FVector(33.2, 0.0, 3.4); // Inside Room 3 (Garage) via open doorway at X=31.6

			TArray<const UPrimitiveComponent*> Ignore;
			CollectAlienIgnore(Ignore);
			FString Hit1Low, Hit1High, Hit2Low, Hit2High;
			const bool bClear1Low = TraceClear(V.Eye, Sound1 + FVector(0.0, 0.3, 0.0), Ignore, &Hit1Low);
			const bool bClear1High = TraceClear(V.Eye, Sound1 + FVector(0.0, 1.0, 0.0), Ignore, &Hit1High);
			const bool bClear2Low = TraceClear(V.Eye, Sound2 + FVector(0.0, 0.3, 0.0), Ignore, &Hit2Low);
			const bool bClear2High = TraceClear(V.Eye, Sound2 + FVector(0.0, 1.0, 0.0), Ignore, &Hit2High);

			const bool bWallBlocked = !bClear1Low && !bClear1High;
			const bool bDoorwayClear = bClear2Low || bClear2High;
			Line(bWallBlocked, TEXT("scenario-a-wall-trace"),
				FString::Printf(TEXT("Room 0 louder sound occluded by real LabWall partition (low=%s, high=%s)"),
					bClear1Low ? TEXT("CLEAR") : *Hit1Low, bClear1High ? TEXT("CLEAR") : *Hit1High));
			Line(bDoorwayClear, TEXT("scenario-a-doorway-trace"),
				FString::Printf(TEXT("Room 3 clearer sound unoccluded through doorway (low=%s, high=%s)"),
					bClear2Low ? TEXT("CLEAR") : *Hit2Low, bClear2High ? TEXT("CLEAR") : *Hit2High));

			S47Noise::Clear();
			S47Noise::Make(Sound1, 1.5, TEXT("eastwing-ai-test-occluded-lab"), false);
			S47Noise::Make(Sound2, 0.95, TEXT("eastwing-ai-test-clear-garage"), false);
			StartSound2Dist = S47EastWingAiTestLocal::Dist2D(V.Pos, Sound2);
			ObserveSub = 1;
			At = Clock;
			return true;
		}
		if (ObserveSub == 1)
		{
			MinAlienX = FMath::Min(MinAlienX, V.Pos.X);
			const int32 CurRoom = FS47EastWing::RoomAt(V.Pos.X, V.Pos.Z);
			if (CurRoom == 0)
			{
				Line(false, TEXT("scenario-a-routing"), FString::Printf(TEXT("figure ghosted through solid partition wall into Room 0 at %s"), *V.Pos.ToCompactString()));
				Finish(TEXT("ghosted through partition wall"));
				return false;
			}
			if (!bSoundHeard && V.bMemory)
			{
				const double DistTo1 = S47EastWingAiTestLocal::Dist2D(V.Memory, Sound1);
				const double DistTo2 = S47EastWingAiTestLocal::Dist2D(V.Memory, Sound2);
				const int32 MemRoom = FS47EastWing::RoomAt(V.Memory.X, V.Memory.Z);
				bSoundHeard = true;
				Line(DistTo2 < 0.35 && DistTo1 > 2.0 && MemRoom == 3, TEXT("scenario-a-sensory-choice"),
					FString::Printf(TEXT("sensory target selected unoccluded Room 3 sound %s (distTo2=%.2f m, distTo1=%.2f m, memRoom=%d, state=%s)"),
						*V.Memory.ToCompactString(), DistTo2, DistTo1, MemRoom, FS47RoswellBrain::StateName(V.State)));
			}
			const double DistNow = S47EastWingAiTestLocal::Dist2D(V.Pos, Sound2);
			const bool bRouted = bSoundHeard && (CurRoom == 3 || DistNow <= 1.2 || DistNow < StartSound2Dist - 1.0);
			if (bRouted || Clock - At > 10.0)
			{
				Line(bRouted && MinAlienX > 26.1, TEXT("scenario-a-routing"),
					FString::Printf(TEXT("figure routed toward unoccluded Room 3 sound without crossing partition (pos=%s, room=%d, distNow=%.2f from %.2f, minX=%.2f)"),
						*V.Pos.ToCompactString(), CurRoom, DistNow, StartSound2Dist, MinAlienX));
				// Frame the figure inside Room 3 / doorway for screenshot evidence.
				M->Player->Place(35.8, StartRoom == 1 ? -0.5 : 1.0, UE_DOUBLE_PI * 0.5);
				M->Player->SettleOnFloor();
				LookAt(V.Eye);
				ObserveSub = 2;
				At = Clock;
				return true;
			}
			return true;
		}
		if (ObserveSub == 2)
		{
			if (Clock - At < 0.25) return true;
			LookAt(V.Eye);
			Shot(TEXT("01-scenario-a-sound-choice"));
			ObserveSub = 3;
			At = Clock;
			return true;
		}
		if (Clock - At < 0.25) return true;
		M->Night->Glimpses->DevClear();
		S47Noise::Clear();
		Stage = EStage::WalkSetup;
		At = Clock;
		return true;
	}
	case EStage::WalkSetup:
	{
		const bool bPersClosed = !S47EastWingAiTestLocal::IsInterOpen(M, TEXT("eastwing:personnel-door"))
			&& S47EastWingAiTestLocal::IsLockEnabled(M->Web.Get(), TEXT("eastwing:lock-personnel"));
		const bool bServOpen = S47EastWingAiTestLocal::IsInterOpen(M, TEXT("eastwing:service-door"))
			&& !S47EastWingAiTestLocal::IsLockEnabled(M->Web.Get(), TEXT("eastwing:lock-service"));
		const bool bGarRaised = !M->EastWing->GarageShut()
			&& !S47EastWingAiTestLocal::IsLockEnabled(M->Web.Get(), TEXT("eastwing:lock-garage"));
		if (!bPersClosed || !bServOpen || !bGarRaised)
		{
			Line(false, TEXT("scenario-b-doors"), FString::Printf(TEXT("unexpected door state before Scenario B: persClosed=%d servOpen=%d garRaised=%d"),
				int32(bPersClosed), int32(bServOpen), int32(bGarRaised)));
			Finish(TEXT("scenario-b doors invalid"));
			return false;
		}

		// Player-capsule-sized UWorld sweep probes (Radius=27cm, HalfHeight=70cm at Y=0.90m).
		const double Y = S47EastWingAiTestLocal::ProbeHeightM;
		FString BlockedHit;
		const bool bBlockedPersSweep = CapsuleClear(FVector(21.85, Y, 4.3), FVector(21.85, Y, 6.2), {}, &BlockedHit);
		Line(!bBlockedPersSweep, TEXT("scenario-b-capsule-blocked"),
			FString::Printf(TEXT("closed personnel door blocks 27 cm player capsule sweep (%s)"),
				bBlockedPersSweep ? TEXT("UNBLOCKED") : *BlockedHit));

		// Route south of SM_EW_CaseworkIsland (X~23.09..24.11, Z=0.385..2.815) and north of SM_EW_GreenBench (Z~4.32..5.12),
		// keeping clear of the cot collider (saro:cot, X=20.94..21.66, Z=1.98..3.92) with the 27 cm player radius.
		struct FSeg { FVector A, B; const TCHAR* Name; };
		const FSeg Segments[] = {
			{ { 21.85, Y, 4.3 },  { 22.4,  Y, 4.3  }, TEXT("Room0->CotClearX") },
			{ { 22.4,  Y, 4.3 },  { 22.4,  Y, 3.65 }, TEXT("Room0->SouthAisle") },
			{ { 22.4,  Y, 3.65 }, { 24.9,  Y, 3.65 }, TEXT("SouthAisle->EastAisle") },
			{ { 24.9,  Y, 3.65 }, { 24.9,  Y, 2.9  }, TEXT("EastAisle->Doorway02Align") },
			{ { 24.9,  Y, 2.9 },  { 26.0,  Y, 2.9  }, TEXT("Room0->Doorway02") },
			{ { 26.0,  Y, 2.9 },  { 28.5,  Y, 2.9  }, TEXT("Doorway02->Room2") },
			{ { 28.5,  Y, 2.9 },  { 31.6,  Y, 3.4  }, TEXT("Room2->Doorway23") },
			{ { 31.6,  Y, 3.4 },  { 35.4,  Y, 2.5  }, TEXT("Doorway23->Garage") },
			{ { 35.4,  Y, 2.5 },  { 35.4,  Y, 1.75 }, TEXT("Garage->ServiceAlign") },
			{ { 35.4,  Y, 1.75 }, { 39.2,  Y, 1.75 }, TEXT("Garage->ServiceExit") },
			{ { 35.4,  Y, 2.5 },  { 35.4,  Y, 6.2  }, TEXT("Garage->RollUpExit") },
		};
		bool bAllSweepsClear = true;
		FString FailedSeg;
		for (const FSeg& Seg : Segments)
		{
			FString Hit;
			if (!CapsuleClear(Seg.A, Seg.B, {}, &Hit))
			{
				bAllSweepsClear = false;
				FailedSeg = FString::Printf(TEXT("%s hit %s"), Seg.Name, *Hit);
				break;
			}
		}
		Line(bAllSweepsClear, TEXT("scenario-b-capsule-sweep"),
			bAllSweepsClear ? TEXT("27 cm player capsule sweep unobstructed across Room 0 -> Room 2 -> Room 3 to both service and raised garage exits") : FailedSeg);

		// Place player inside Room 0 facing the closed south personnel door for live walk test.
		M->Player->Place(21.85, 4.3, UE_DOUBLE_PI);
		M->Player->SettleOnFloor();
		M->Player->Pitch = -0.06;
		WalkSub = 0;
		Stage = EStage::WalkTest;
		At = Clock;
		return true;
	}
	case EStage::WalkTest:
	{
		AS47Walker* P = M->Player.Get();
		if (WalkSub == 0)
		{
			if (Clock - At < 0.15) return true;
			P->SetActive(true);
			P->Yaw = UE_DOUBLE_PI;
			P->Pitch = -0.06;
			P->TestMove = FVector2D(0.0, -1.0);
			if (Clock - At < 1.65) return true;

			P->TestMove.Reset();
			const int32 RoomNow = FS47EastWing::RoomAt(P->Pos.X, P->Pos.Z);
			const bool bBlocked = P->Pos.Z < 5.25 && RoomNow == 0;
			Line(bBlocked, TEXT("scenario-b-personnel-blocked"),
				FString::Printf(TEXT("live AS47Walker blocked at closed personnel door (pos=%s, room=%d)"), *P->Pos.ToCompactString(), RoomNow));
			Shot(TEXT("02-scenario-b-blocked-personnel"));

			WalkRoute = {
				FVector(21.85, 0.0, 4.3),
				FVector(22.4,  0.0, 4.3),
				FVector(22.4,  0.0, 3.65),
				FVector(24.9,  0.0, 3.65),
				FVector(24.9,  0.0, 2.9),
				FVector(26.0,  0.0, 2.9),
				FVector(28.5,  0.0, 2.9),
				FVector(31.6,  0.0, 3.4),
				FVector(35.4,  0.0, 2.5),
				FVector(35.4,  0.0, 1.75),
				FVector(39.9,  0.0, 1.75),
			};
			WalkLeg = 0;
			ProgressPos = P->Pos;
			ProgressAt = Clock;
			WalkSub = 1;
			At = Clock;
			return true;
		}
		if (WalkSub == 1)
		{
			if (Clock - At < 0.25) return true;
			if (WalkLeg < WalkRoute.Num())
			{
				const FVector Target = WalkRoute[WalkLeg];
				const FVector Delta = Target - P->Pos;
				const double Dist = FVector2D(Delta.X, Delta.Z).Size();
				if (Dist < 0.18)
				{
					++WalkLeg;
					P->TestMove.Reset();
					ProgressAt = Clock;
					return true;
				}
				if (S47EastWingAiTestLocal::Dist2D(P->Pos, ProgressPos) > 0.04)
				{
					ProgressPos = P->Pos;
					ProgressAt = Clock;
				}
				if (Clock - ProgressAt > 10.0)
				{
					P->TestMove.Reset();
					Line(false, TEXT("scenario-b-service-escape"),
						FString::Printf(TEXT("live escape walk stalled at waypoint %d (%s), player=%s"), WalkLeg, *Target.ToCompactString(), *P->Pos.ToCompactString()));
					Finish(TEXT("escape walk stalled"));
					return false;
				}
				P->SetActive(true);
				P->Yaw = FMath::Atan2(-Delta.X, -Delta.Z);
				P->Pitch = 0.0;
				P->TestMove = FVector2D(0.0, -FMath::Min(1.0, Dist * 2.0));
				return true;
			}
			P->TestMove.Reset();
			const int32 ExitRoom = FS47EastWing::RoomAt(P->Pos.X, P->Pos.Z);
			Line(ExitRoom == -1 && P->Pos.X > 38.8, TEXT("scenario-b-service-escape"),
				FString::Printf(TEXT("live AS47Walker escaped Room 0 -> Room 2 -> Room 3 -> open service door (pos=%s, room=%d, floor=%.2f)"),
					*P->Pos.ToCompactString(), ExitRoom, P->FloorY));
			LookAt(FVector(38.6, 1.0, 1.75));
			WalkSub = 2;
			At = Clock;
			return true;
		}
		if (WalkSub == 2)
		{
			if (Clock - At < 0.25) return true;
			Shot(TEXT("03-scenario-b-service-exit"));
			WalkSub = 3;
			At = Clock;
			return true;
		}
		if (WalkSub == 3)
		{
			if (Clock - At < 0.25) return true;
			// Verify raised roll-up garage door exit from Room 3 as well.
			P->Place(35.4, 2.5, UE_DOUBLE_PI);
			P->SettleOnFloor();
			ProgressPos = P->Pos;
			ProgressAt = Clock;
			WalkSub = 4;
			At = Clock;
			return true;
		}
		if (WalkSub == 4)
		{
			if (Clock - At < 0.15) return true;
			const FVector GarageExit(35.4, 0.0, 7.5);
			const FVector Delta = GarageExit - P->Pos;
			const double Dist = FVector2D(Delta.X, Delta.Z).Size();
			if (Dist >= 0.2)
			{
				if (S47EastWingAiTestLocal::Dist2D(P->Pos, ProgressPos) > 0.04)
				{
					ProgressPos = P->Pos;
					ProgressAt = Clock;
				}
				if (Clock - ProgressAt > 10.0)
				{
					P->TestMove.Reset();
					Line(false, TEXT("scenario-b-garage-escape"), FString::Printf(TEXT("garage escape stalled at %s"), *P->Pos.ToCompactString()));
					Finish(TEXT("garage escape stalled"));
					return false;
				}
				P->SetActive(true);
				P->Yaw = FMath::Atan2(-Delta.X, -Delta.Z);
				P->Pitch = 0.0;
				P->TestMove = FVector2D(0.0, -FMath::Min(1.0, Dist * 2.0));
				return true;
			}
			P->TestMove.Reset();
			const int32 GarRoom = FS47EastWing::RoomAt(P->Pos.X, P->Pos.Z);
			Line(GarRoom == -1 && P->Pos.Z > 6.0 && P->FloorY < -0.1, TEXT("scenario-b-garage-escape"),
				FString::Printf(TEXT("live AS47Walker escaped Room 3 through raised roll-up garage door (pos=%s, room=%d, floor=%.2f)"),
					*P->Pos.ToCompactString(), GarRoom, P->FloorY));
			LookAt(FVector(35.4, 1.4, 5.5));
			WalkSub = 5;
			At = Clock;
			return true;
		}
		if (Clock - At < 0.25) return true;
		Shot(TEXT("04-scenario-b-garage-exit"));
		Stage = EStage::ShotWait;
		At = Clock;
		return true;
	}
	case EStage::ShotWait:
	{
		if ((LastShotPath.IsEmpty() || IFileManager::Get().FileExists(*LastShotPath)) && Clock - At > 0.25)
		{
			Finish(bOk ? TEXT("Scenario A (partition sound occlusion & routing) and Scenario B (blocked personnel exit & alternative escape route walkability) passed") : TEXT("one or more checks failed"));
			return false;
		}
		if (Clock - At > 3.5)
		{
			Finish(bOk ? TEXT("Scenario A and Scenario B passed (screenshot wait elapsed)") : TEXT("one or more checks failed"));
			return false;
		}
		return true;
	}
	case EStage::Done:
		return false;
	}
	return true;
}
