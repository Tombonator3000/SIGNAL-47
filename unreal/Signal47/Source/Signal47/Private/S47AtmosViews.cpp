// ATMOS-20261119: -S47AtmosViews, the before/after picture tour of the night haze, the heat haze and the longer dusk (S47Atmos.h).
// A copy of S47Look86Views' camera fixtures (a developer run on an isolated profile, each view placed, its clock set and the story
// paused), with the switch the atmosphere's CVars instead of the 1986 look: the same frame twice, first all three off (s47.nighthaze 0,
// s47.heathaze 0, s47.dusk.Stretch 0: the game as before), then as the game has them (a heat view holds s47.heathaze.Force 1). Each
// after the switch has been drawn for 30 frames and two seconds; the GPU time over those two seconds goes in the log for each picture.
//   -S47AtmosViews -S47AtmosDir=<dir> -UserDir=<isolated dir> -unattended   (-S47AtmosViewsOnly=town,sky picks views by name)
#include "S47Atmos.h"
#if WITH_EDITOR
#include "S47CountyMap.h"
#include "S47Inter.h"
#include "S47WorldLayer.h"
#include "S47Obj.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#endif
#include "S47EastWing.h"
#include "S47Flashlight.h"
#include "S47Night.h"
#include "S47Flow.h"
#include "S47Three.h"
#include "S47Freeform.h"
#include "S47Legs.h"
#include "S47Main.h"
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
#include "RHI.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Engine/Engine.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "UObject/UObjectIterator.h"
#include "Misc/CoreDelegates.h"
#include "Misc/App.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47AtmosViews, Log, All);

#if WITH_EDITOR
// Geometry probe only. Do not reposition the player or decide the outcome of the picture test.
// Read the actual registered receivers, even when -S47LivedOff skips BuildOutside.
static void S47WallProbe(AS47Web* W, const TCHAR* Place, bool bOn)
{
	int32 Skin = 0, Shell = 0;
	for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
	{
		UStaticMeshComponent* C = *It;
		if (C->IsTemplate() || !C->IsRegistered() || C->GetWorld() != W->GetWorld() || !IsValid(C->GetStaticMesh())) continue;
		const FString Path = C->GetStaticMesh()->GetPathName();
		const bool bSkin = Path == TEXT("/Game/Lived/Saro/SM_Lived_SaroExterior.SM_Lived_SaroExterior");
		if (!bSkin && Path != TEXT("/Game/Lived/Shell/SM_Lived_SaroShell.SM_Lived_SaroShell")) continue;
		if (bSkin) ++Skin; else ++Shell;
		AActor* Owner = C->GetOwner();
		if (!IsValid(Owner)) continue; // count without a matching row fails the reader
		const bool bLevel = W->SaroLayer && W->SaroLayer->Borrows(Owner)
			&& Owner->ActorHasTag(bSkin ? TEXT("S47SaroPart.lived.LivedSaroExterior") : TEXT("S47SaroPart.lived.LivedSaroShell"));
		const int32 Id = W->NodeOf(C);
		const auto* N = W->Node(Id);
		const bool bBound = N && N->Comp.Get() == C && N->Parent >= 0 && N->Parent == W->Handle(TEXT("ext.group"))
			&& N->Name == (bSkin ? TEXT("LivedSaroExterior") : TEXT("LivedSaroShell"));
		UE_LOG(LogS47AtmosViews, Display, TEXT("S47 wall %s on=%d skin=%d actor=%u mesh=%u level=%d web=%d hidden=%d node=%d bound=%d visible=%d channel2=%d slots=%d"),
			Place, int32(bOn), int32(bSkin), Owner->GetUniqueID(), C->GetUniqueID(), int32(bLevel), int32(Owner == W),
			int32(Owner->IsHidden()), Id, int32(bBound), int32(!Owner->IsHidden() && C->IsVisible() && !C->bHiddenInGame),
			int32(C->LightingChannels.bChannel2), C->GetNumMaterials());
	}
	const auto* Roof = W->Node(23);
	const auto* Old = Roof && Roof->Name == TEXT("house:roof") ? Cast<UPrimitiveComponent>(Roof->Comp.Get()) : nullptr;
	const int32 OldVisible = IsValid(Old) && Old->IsRegistered() ? int32(Old->IsVisible() && !Old->bHiddenInGame) : -1;
	UE_LOG(LogS47AtmosViews, Display, TEXT("S47 walls %s on=%d skin=%d shell=%d old=%d"), Place, int32(bOn), Skin, Shell, OldVisible);
}

static void S47SiteSignProbe(AS47Web* W, US47Main* M, bool bOn)
{
	const FString Id(TEXT("look:siteSign"));
	const FS47WebItem* Item = W->Item(Id);
	const FS47WebNode* N = Item ? W->Node(Item->Node) : nullptr;
	const auto* C = N ? Cast<UPrimitiveComponent>(N->Comp.Get()) : nullptr;
	if (!IsValid(C) || !C->IsRegistered() || !Item->bBox || !Item->bLook || W->UsableAt(C) != Id ||
		!M->Inter || M->Web != W || !M->IsFreeform() || W->Area() != TEXT("saro") || M->World->bDriving ||
		(!S47CountyMap::IsCountyE(W->GetWorld()) && W->GetWorld()->GetOutermost()->GetName() != S47CountyMap::Main))
	{
		UE_LOG(LogS47AtmosViews, Display, TEXT("S47 siteSign unavailable"));
		return;
	}
	int32 Signs = 0, Drawn = 0;
	for (int32 J = 0; J < W->PartCount(); ++J)
	{
		const auto* Part = W->Node(J);
		if (!Part || Part->Name != TEXT("arrival:v2MonumentSign")) continue;
		++Signs;
		const auto* Mon = Cast<UStaticMeshComponent>(Part->Comp.Get());
		if (IsValid(Mon) && Mon->IsRegistered() && Mon->IsVisible() && !Mon->bHiddenInGame && W->ObjAt(J).Shown()
			&& Mon->GetComponentTransform().Equals(FTransform(FVector(-730,1550,-60)), .01)
			&& GetNameSafe(Mon->GetStaticMesh()) == TEXT("SM_SaroV2_MonumentSign")) ++Drawn;
	}
	const FVector At = C->GetComponentLocation();
	const FVector Lo = S47Three::ToUE(Item->Min), Hi = S47Three::ToUE(Item->Max);
	UE_LOG(LogS47AtmosViews, Display, TEXT("S47 siteSign phase=%d node=%d parent=%d geo=%d uid=%u shown=%d query=%d signs=%d drawn=%d at=%.2f,%.2f,%.2f min=%.2f,%.2f,%.2f max=%.2f,%.2f,%.2f"),
		int32(bOn), Item->Node, N->Parent, N->Geo, C->GetUniqueID(), int32(W->ObjAt(Item->Node).Shown()),
		int32(C->IsQueryCollisionEnabled() && C->GetCollisionResponseToChannel(ECC_GameTraceChannel1) == ECR_Block),
		Signs, Drawn, At.X, At.Y, At.Z, Lo.X, Lo.Y, Lo.Z, Hi.X, Hi.Y, Hi.Z);
	struct FSiteRay { const TCHAR* Name; FVector Eye, Aim; };
	const FSiteRay Rays[] = {
		{ TEXT("west"), FVector(-1000,1550,105), FVector(-750,1550,20) },
		{ TEXT("east"), FVector(-460,1550,105), FVector(-710,1550,20) },
		{ TEXT("old"), FVector(-1700,2080,105), FVector(-1450,2080,5) }
	};
	for (const auto& Ray : Rays)
	{
		FString Got, Words;
		const bool bHit = M->Inter->ExamineAt(Ray.Eye, Ray.Aim-Ray.Eye, Got, Words);
		const bool bWords = Words == TEXT("SARO. SOUTHWEST ASTRONOMICAL RESEARCH OBSERVATORY. AUTHORIZED VEHICLES ONLY. NO VISITORS AFTER DARK. Sun-bleached on the side facing the highway.");
		UE_LOG(LogS47AtmosViews, Display, TEXT("S47 siteSign ray=%s hit=%d id=%s text=%d"), Ray.Name,
			int32(bHit), Got.IsEmpty() ? TEXT("-") : *Got, int32(bWords));
	}
}
#endif

namespace S47AtmosViewsLocal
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
	enum class EKind : uint8 { Walk, Cab, Air };
	// OVERVIEW-20261130 (Tom 30 Nov: «oversiktsbilder av farm og trailer park, med top down»): EKind::Air puts a free camera TY metres
	// over the walker's floor at (X, Z); Pitch 0 looks straight down with north up, otherwise Yaw/Pitch as the walker's (an oblique bird's
	// eye). TX is its field of view in degrees (0: 70). The walker stands below it, so the area and its lights stream as for a walk.
	TWeakObjectPtr<ACameraActor> AirCam;
	void AirOff(US47Main* M)
	{
		if (!AirCam.IsValid() || !M || !M->Web || !M->Web->GetWorld()) return;
		if (APlayerController* PC = M->Web->GetWorld()->GetFirstPlayerController()) if (PC->GetViewTarget() == AirCam.Get()) PC->SetViewTarget(PC->GetPawn() ? static_cast<AActor*>(PC->GetPawn()) : static_cast<AActor*>(M->Player.Get()));
		AirCam->Destroy(); AirCam.Reset();
	}
	struct FView { const TCHAR* Place; const TCHAR* Area; double Hour; double X, Z, Yaw, Pitch; bool bAim; double TX, TY, TZ; EKind Kind; bool bLamp, bHeat; const TCHAR* OnCmd; };
	const FView Views[] = {
		// ATMOS2: ordered by the hour, for Freeform's clock only goes forward (AdvanceTo). Off = the game as d139; on = as the game has it
		// now with the night haze on and the dusk stretch at 10 (OnCmd: variants).
		// a hot afternoon: down the highway south of town and down the town's street, the heat held at 1
		{ TEXT("highway-heat"), TEXT("road"), 15.0, 8001.8, 2335, UE_DOUBLE_PI, -0.01, false, 0, 0, 0, EKind::Walk, false, true, nullptr },
		{ TEXT("town-street-heat"), TEXT("diner"), 15.0, 8000, 2052, 0, 0, true, 8000.5, 0.5, 2160, EKind::Walk, false, true, nullptr },
		// T16-15 (s47.look.TownRoadEdge, picked with -S47AtmosViewsOnly=re2-): the road's edge by day at three spots. The kerb is built when the
		// world is, so the before and after are two runs, not the two halves of one: -ExecCmds="s47.look.TownRoadEdge 0" into one -S47AtmosDir, then 1 into another.
		{ TEXT("re2-main-street"), TEXT("diner"), 15.0, 8000, 2052, 0, 0, true, 8000.5, -1.0, 2110, EKind::Walk, false, false, nullptr },
		{ TEXT("re2-saro-road"), TEXT("road"), 15.0, 8001.8, 2335, UE_DOUBLE_PI, -0.12, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("re2-crossing"), TEXT("diner"), 15.0, 8001, 2135, 0, 0, true, 7988, -0.8, 2160, EKind::Walk, false, false, nullptr },
		// the East Wing's threshold by day (the sun through the blinds; the haze is off by day)
		{ TEXT("ew-threshold-day"), TEXT("saro"), 15.5, 21.85, 4.9, 0, 0, true, 24.2, -0.35, -2.5, EKind::Walk, false, false, nullptr },
		// the gas station from 17:45 to 19:00, every quarter of an hour: the gold and rose last longer, the deep blue less
		{ TEXT("gas-dusk"), TEXT("diner"), 17.75, 8000, 2052, 0, 0, true, 7989.75, 3.0, 2054.99, EKind::Walk, false, false, nullptr },
		{ TEXT("gas-dusk"), TEXT("diner"), 18.0, 8000, 2052, 0, 0, true, 7989.75, 3.0, 2054.99, EKind::Walk, false, false, nullptr },
		{ TEXT("gas-dusk"), TEXT("diner"), 18.25, 8000, 2052, 0, 0, true, 7989.75, 3.0, 2054.99, EKind::Walk, false, false, nullptr },
		{ TEXT("gas-dusk"), TEXT("diner"), 18.5, 8000, 2052, 0, 0, true, 7989.75, 3.0, 2054.99, EKind::Walk, false, false, nullptr },
		{ TEXT("town-street-dusk"), TEXT("diner"), 18.5, 8000, 2052, 0, 0, true, 8000.5, 6.0, 1990, EKind::Walk, false, false, nullptr },
		{ TEXT("gas-dusk-sat"), TEXT("diner"), 18.5, 8000, 2052, 0, 0, true, 7989.75, 3.0, 2054.99, EKind::Walk, false, false, TEXT("s47.dusk.RoseSat 1; s47.dusk.RoseGain 1.4") },
		{ TEXT("gas-dusk-g18"), TEXT("diner"), 18.5, 8000, 2052, 0, 0, true, 7989.75, 3.0, 2054.99, EKind::Walk, false, false, TEXT("s47.dusk.RoseGain 1.8; s47.dusk.RoseSat 0.3") },
		{ TEXT("gas-dusk-g26"), TEXT("diner"), 18.5, 8000, 2052, 0, 0, true, 7989.75, 3.0, 2054.99, EKind::Walk, false, false, TEXT("s47.dusk.RoseGain 2.6; s47.dusk.RoseSat 0.3") },
		{ TEXT("town-street-dusk-g18"), TEXT("diner"), 18.5, 8000, 2052, 0, 0, true, 8000.5, 6.0, 1990, EKind::Walk, false, false, TEXT("s47.dusk.RoseGain 1.8; s47.dusk.RoseSat 0.3") },
		{ TEXT("town-street-dusk-g26"), TEXT("diner"), 18.5, 8000, 2052, 0, 0, true, 8000.5, 6.0, 1990, EKind::Walk, false, false, TEXT("s47.dusk.RoseGain 2.6; s47.dusk.RoseSat 0.3") },
		{ TEXT("gas-dusk"), TEXT("diner"), 18.6667, 8000, 2052, 0, 0, true, 7989.75, 3.0, 2054.99, EKind::Walk, false, false, nullptr },
		{ TEXT("gas-dusk"), TEXT("diner"), 18.75, 8000, 2052, 0, 0, true, 7989.75, 3.0, 2054.99, EKind::Walk, false, false, nullptr },
		{ TEXT("town-street-dusk"), TEXT("diner"), 18.75, 8000, 2052, 0, 0, true, 8000.5, 6.0, 1990, EKind::Walk, false, false, nullptr },
		{ TEXT("gas-dusk-stretch"), TEXT("diner"), 18.75, 8000, 2052, 0, 0, true, 7989.75, 3.0, 2054.99, EKind::Walk, false, false, TEXT("s47.dusk.Stretch 6") },
		{ TEXT("gas-dusk"), TEXT("diner"), 18.8333, 8000, 2052, 0, 0, true, 7989.75, 3.0, 2054.99, EKind::Walk, false, false, nullptr },
		{ TEXT("gas-dusk"), TEXT("diner"), 18.9167, 8000, 2052, 0, 0, true, 7989.75, 3.0, 2054.99, EKind::Walk, false, false, nullptr },
		{ TEXT("gas-dusk"), TEXT("diner"), 19.0, 8000, 2052, 0, 0, true, 7989.75, 3.0, 2054.99, EKind::Walk, false, false, nullptr },
		{ TEXT("gas-dusk"), TEXT("diner"), 19.1667, 8000, 2052, 0, 0, true, 7989.75, 3.0, 2054.99, EKind::Walk, false, false, nullptr },
		{ TEXT("gas-dusk"), TEXT("diner"), 19.5, 8000, 2052, 0, 0, true, 7989.75, 3.0, 2054.99, EKind::Walk, false, false, nullptr },
		// Caliche at night: the street, the gas station's canopy; the dense variant (.25 / falloff 5) and phase .55
		{ TEXT("town-street-night"), TEXT("diner"), 22.5, 8000, 2052, 0, 0, true, 8000.5, 6.0, 2120, EKind::Walk, false, false, nullptr },
		{ TEXT("town-street-night-dense"), TEXT("diner"), 22.5, 8000, 2052, 0, 0, true, 8000.5, 6.0, 2120, EKind::Walk, false, false, TEXT("s47.nighthaze.Density 0.18; s47.nighthaze.Falloff 5") },
		{ TEXT("town-gas-night"), TEXT("diner"), 22.5, 8000, 2052, 0, 0, true, 7989.75, 3.0, 2054.99, EKind::Walk, false, false, nullptr },
		{ TEXT("town-gas-night-dense"), TEXT("diner"), 22.5, 8000, 2052, 0, 0, true, 7989.75, 3.0, 2054.99, EKind::Walk, false, false, TEXT("s47.nighthaze.Density 0.18; s47.nighthaze.Falloff 5") },
		{ TEXT("town-street-flashlight"), TEXT("diner"), 22.5, 8000, 2052, 0, 0, true, 8000.5, -0.6, 2070, EKind::Walk, true, false, nullptr },
		// SARO at night: the entrance with its lamps (flashlight on and off), the array's mast lights, the East Wing door and lab
		{ TEXT("saro-entrance-night"), TEXT("saro"), 23.0, -14, 8.2, 0, 0, true, -6.7, 1.25 - 1.62, 5.7, EKind::Walk, true, false, nullptr },
		{ TEXT("saro-entrance-dark"), TEXT("saro"), 23.0, -14, 8.2, 0, 0, true, -6.7, 1.25 - 1.62, 5.7, EKind::Walk, false, false, nullptr },
		{ TEXT("saro-entrance-dense"), TEXT("saro"), 23.0, -14, 8.2, 0, 0, true, -6.7, 1.25 - 1.62, 5.7, EKind::Walk, true, false, TEXT("s47.nighthaze.Density 0.18; s47.nighthaze.Falloff 5") },
		{ TEXT("saro-entrance-p20"), TEXT("saro"), 23.0, -14, 8.2, 0, 0, true, -6.7, 1.25 - 1.62, 5.7, EKind::Walk, true, false, TEXT("s47.nighthaze.Phase 0.2") },
		{ TEXT("saro-entrance-p55"), TEXT("saro"), 23.0, -14, 8.2, 0, 0, true, -6.7, 1.25 - 1.62, 5.7, EKind::Walk, true, false, TEXT("s47.nighthaze.Phase 0.55") },
		{ TEXT("saro-entrance-grid0"), TEXT("saro"), 23.0, -14, 8.2, 0, 0, true, -6.7, 1.25 - 1.62, 5.7, EKind::Walk, true, false, TEXT("r.VolumetricFog 0") },
		{ TEXT("saro-entrance-ls0"), TEXT("saro"), 23.0, -14, 8.2, 0, 0, true, -6.7, 1.25 - 1.62, 5.7, EKind::Walk, true, false, TEXT("s47.nighthaze.LampScatter 0") },
		{ TEXT("saro-entrance-ls5"), TEXT("saro"), 23.0, -14, 8.2, 0, 0, true, -6.7, 1.25 - 1.62, 5.7, EKind::Walk, true, false, TEXT("s47.nighthaze.LampScatter 0.5") },
		{ TEXT("saro-array-night"), TEXT("saro"), 23.0, -344, -200, 0, 0, true, -24, 6, -220, EKind::Walk, false, false, nullptr },
		// SARO-BEACON-20261204 (-S47AtmosViewsOnly=f5-beacon): SARO's red obstruction lamps from the highway 2 km south (road-local 1.8, 1700),
		// looking north at the station (road-local 24, -300): off = s47.look.SaroBeacon 0, on = 1; the pass view: lit, then a made-up craft
		// over SARO (s47.look.SaroBeaconPass) and the lamps dark. The game as it is otherwise (f5-: an f4-1g view)
		{ TEXT("f5-beacon-road-2km"), TEXT("road"), 23.0, 8001.8, 1700, 0, 0, true, 8024, 10.0, -300, EKind::Walk, false, false, TEXT("s47.look.SaroBeacon 0 || s47.look.SaroBeacon 1") },
		{ TEXT("f5-beacon-road-2km-pass"), TEXT("road"), 23.0, 8001.8, 1700, 0, 0, true, 8024, 10.0, -300, EKind::Walk, false, false, TEXT("s47.look.SaroBeacon 1 || s47.look.SaroBeaconPass") },
		{ TEXT("ew-yard-door"), TEXT("saro"), 23.0, 21.85, 10.5, 0, 0, true, 21.85, -0.1, 3.0, EKind::Walk, false, false, nullptr },
		{ TEXT("ew-yard-door-flashlight"), TEXT("saro"), 23.0, 21.85, 10.5, 0, 0, true, 21.85, -0.4, 3.0, EKind::Walk, true, false, nullptr },
		{ TEXT("ew-threshold-beam8"), TEXT("saro"), 23.0, 21.85, 4.9, 0, 0, true, 24.2, -0.35, -2.5, EKind::Walk, false, false, TEXT("s47.eastwing.Beam 1") },
		{ TEXT("ew-threshold-beam4"), TEXT("saro"), 23.0, 21.85, 4.9, 0, 0, true, 24.2, -0.35, -2.5, EKind::Walk, false, false, TEXT("s47.eastwing.Beam 1; s47.eastwing.BeamScatter 0.4") },
		{ TEXT("ew-threshold-beam0"), TEXT("saro"), 23.0, 21.85, 4.9, 0, 0, true, 24.2, -0.35, -2.5, EKind::Walk, false, false, TEXT("s47.eastwing.Beam 1; s47.eastwing.BeamScatter 0") },
		{ TEXT("ew-bench-exit-beam8"), TEXT("saro"), 23.0, 24.2, -2.5, 0, 0, true, 21.85, 0.2, 5.5, EKind::Walk, false, false, TEXT("s47.eastwing.Beam 1") },
		// SARO 07's cab on its pad, headlights on (Freeform: a cab that will not come skips this view)
		{ TEXT("field-headlights"), TEXT("saro"), 23.25, 0, 0, 0, 0, false, 0, 0, 0, EKind::Cab, false, false, nullptr },
		{ TEXT("field-headlights-dense"), TEXT("saro"), 23.25, 0, 0, 0, 0, false, 0, 0, 0, EKind::Cab, false, false, TEXT("s47.nighthaze.Density 0.18; s47.nighthaze.Falloff 5") },
		// the Alderete yard with the flashlight
		{ TEXT("farm-yard-flashlight"), TEXT("saro"), 23.5, 84, 510, 0, 0, true, 74, -0.25, 514, EKind::Walk, true, false, nullptr },
		{ TEXT("farm-yard-flashlight-dense"), TEXT("saro"), 23.5, 84, 510, 0, 0, true, 74, -0.25, 514, EKind::Walk, true, false, TEXT("s47.nighthaze.Density 0.18; s47.nighthaze.Falloff 5") },
		// the star sky south of town away from the lamps, up and to the horizon, and the flashlight out on the road; controls (on = off)
		{ TEXT("sky-up"), TEXT("road"), 1.5, 8001.8, 2335, UE_DOUBLE_PI, 1.25, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("sky-up-dense"), TEXT("road"), 1.5, 8001.8, 2335, UE_DOUBLE_PI, 1.25, false, 0, 0, 0, EKind::Walk, false, false, TEXT("s47.nighthaze.Density 0.18; s47.nighthaze.Falloff 5") },
		{ TEXT("sky-up-control"), TEXT("road"), 1.5, 8001.8, 2335, UE_DOUBLE_PI, 1.25, false, 0, 0, 0, EKind::Walk, false, false, TEXT("s47.nighthaze 0; s47.heathaze 0; s47.dusk.Stretch 0; s47.dusk.Rose 0") },
		{ TEXT("sky-horizon"), TEXT("road"), 1.5, 8001.8, 2335, UE_DOUBLE_PI, 0.06, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("sky-horizon-control"), TEXT("road"), 1.5, 8001.8, 2335, UE_DOUBLE_PI, 0.06, false, 0, 0, 0, EKind::Walk, false, false, TEXT("s47.nighthaze 0; s47.heathaze 0; s47.dusk.Stretch 0; s47.dusk.Rose 0") },
		{ TEXT("desert-flashlight"), TEXT("road"), 1.5, 8001.8, 2335, UE_DOUBLE_PI, 0.08, false, 0, 0, 0, EKind::Walk, true, false, nullptr },
		{ TEXT("desert-flashlight-dense"), TEXT("road"), 1.5, 8001.8, 2335, UE_DOUBLE_PI, 0.08, false, 0, 0, 0, EKind::Walk, true, false, TEXT("s47.nighthaze.Density 0.18; s47.nighthaze.Falloff 5") },
		// NIGHTHAZE3: the local fog pockets (-S47AtmosViewsOnly=pk-): off is the game as it is, on is s47.nighthaze.Pockets 1 and nothing
		// else (the haze stays off in both); the gas station, the street with the Plaza's neon, the diner's front, SARO's yard, and a sky view
		// in each place for the stars
		{ TEXT("pk-gas"), TEXT("diner"), 21.5, 8000, 2052, 0, 0, true, 7989.75, 1.4, 2054.99, EKind::Walk, false, false, nullptr },
		{ TEXT("pk-street-plaza"), TEXT("diner"), 21.5, 8001, 2135, 0, 0, true, 7988, 3.0, 2160, EKind::Walk, false, false, nullptr },
		{ TEXT("pk-street-north"), TEXT("diner"), 21.5, 8000, 2052, 0, 0, true, 8000.5, 6.0, 2120, EKind::Walk, false, false, nullptr },
		{ TEXT("pk-diner"), TEXT("diner"), 21.5, 7994, 2013, 0, 0, true, 7982.6, 2.6, 2006.75, EKind::Walk, false, false, nullptr },
		{ TEXT("pk-sky-town"), TEXT("diner"), 21.5, 8000, 2052, 0, 0, true, 8000.5, 40.0, 2100, EKind::Walk, false, false, nullptr },
		{ TEXT("pk-street-plaza-x15"), TEXT("diner"), 21.5, 8001, 2135, 0, 0, true, 7988, 3.0, 2160, EKind::Walk, false, false, TEXT("s47.nighthaze.PocketDensity 0.33; s47.nighthaze.PocketRadial 0.075") },
		{ TEXT("pk-street-north-x15"), TEXT("diner"), 21.5, 8000, 2052, 0, 0, true, 8000.5, 6.0, 2120, EKind::Walk, false, false, TEXT("s47.nighthaze.PocketDensity 0.33; s47.nighthaze.PocketRadial 0.075") },
		{ TEXT("pk-yard"), TEXT("saro"), 21.5, 21.85, 10.5, 0, 0, true, 9.0, -0.2, 4.0, EKind::Walk, false, false, nullptr },
		{ TEXT("pk-yard-walk"), TEXT("saro"), 21.5, 9.5, 20, 0, 0, true, 9.5, -0.3, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("pk-sky-saro"), TEXT("saro"), 21.5, 9.5, 20, 0, 0, true, 9.5, 30.0, -10, EKind::Walk, false, false, nullptr },
		{ TEXT("pk-yard-walk-x15"), TEXT("saro"), 21.5, 9.5, 20, 0, 0, true, 9.5, -0.3, 0, EKind::Walk, false, false, TEXT("s47.nighthaze.PocketDensity 0.33; s47.nighthaze.PocketRadial 0.075") },
		{ TEXT("pk-gas"), TEXT("diner"), 23.5, 8000, 2052, 0, 0, true, 7989.75, 1.4, 2054.99, EKind::Walk, false, false, nullptr },
		{ TEXT("pk-street-plaza"), TEXT("diner"), 23.5, 8001, 2135, 0, 0, true, 7988, 3.0, 2160, EKind::Walk, false, false, nullptr },
		{ TEXT("pk-street-north"), TEXT("diner"), 23.5, 8000, 2052, 0, 0, true, 8000.5, 6.0, 2120, EKind::Walk, false, false, nullptr },
		{ TEXT("pk-diner"), TEXT("diner"), 23.5, 7994, 2013, 0, 0, true, 7982.6, 2.6, 2006.75, EKind::Walk, false, false, nullptr },
		{ TEXT("pk-sky-town"), TEXT("diner"), 23.5, 8000, 2052, 0, 0, true, 8000.5, 40.0, 2100, EKind::Walk, false, false, nullptr },
		{ TEXT("pk-yard"), TEXT("saro"), 23.5, 21.85, 10.5, 0, 0, true, 9.0, -0.2, 4.0, EKind::Walk, false, false, nullptr },
		{ TEXT("pk-yard-walk"), TEXT("saro"), 23.5, 9.5, 20, 0, 0, true, 9.5, -0.3, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("pk-sky-saro"), TEXT("saro"), 23.5, 9.5, 20, 0, 0, true, 9.5, 30.0, -10, EKind::Walk, false, false, nullptr },
		// FOG4-20261119 (-S47AtmosViewsOnly=f4-1 / f4-2 / f4-3 / f4-4): Docs/Active/Guides/FILMLOOK_OPPSKRIFT.md's tests 1 to 4, all at 02:15.
		// The game as it is in both halves (as the pk- views), and the OnCmd split at "||": what is before it is set in both halves (the
		// test's base), what is after it in the on half only. A -ctl view changes nothing (the noise between two pictures of one frame).
		// 1: the East Wing lab, r.LocalFogVolume.GlobalStartDistance 1000 against 150, the thin pocket and the beam at .4 and .8, tubes at 0
		{ TEXT("f4-1-ew-yard-s4"), TEXT("saro"), 2.25, 21.85, 10.5, 0, 0, true, 21.85, -0.1, 3.0, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.4; s47.eastwing.TubeScatter 0 || r.LocalFogVolume.GlobalStartDistance 150") },
		{ TEXT("f4-1-ew-threshold-s4"), TEXT("saro"), 2.25, 21.85, 4.9, 0, 0, true, 24.2, -0.35, -2.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.4; s47.eastwing.TubeScatter 0 || r.LocalFogVolume.GlobalStartDistance 150") },
		{ TEXT("f4-1-ew-bench-s4"), TEXT("saro"), 2.25, 24.2, -2.5, 0, 0, true, 21.85, 0.2, 5.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.4; s47.eastwing.TubeScatter 0 || r.LocalFogVolume.GlobalStartDistance 150") },
		{ TEXT("f4-1-ew-yard-s8"), TEXT("saro"), 2.25, 21.85, 10.5, 0, 0, true, 21.85, -0.1, 3.0, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.8; s47.eastwing.TubeScatter 0 || r.LocalFogVolume.GlobalStartDistance 150") },
		{ TEXT("f4-1-ew-threshold-s8"), TEXT("saro"), 2.25, 21.85, 4.9, 0, 0, true, 24.2, -0.35, -2.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.8; s47.eastwing.TubeScatter 0 || r.LocalFogVolume.GlobalStartDistance 150") },
		{ TEXT("f4-1-ew-bench-s8"), TEXT("saro"), 2.25, 24.2, -2.5, 0, 0, true, 21.85, 0.2, 5.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.8; s47.eastwing.TubeScatter 0 || r.LocalFogVolume.GlobalStartDistance 150") },
		{ TEXT("f4-1-ew-threshold-built"), TEXT("saro"), 2.25, 21.85, 4.9, 0, 0, true, 24.2, -0.35, -2.5, EKind::Walk, false, false, TEXT("s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.4; s47.eastwing.TubeScatter 0 || r.LocalFogVolume.GlobalStartDistance 150") },
		{ TEXT("f4-1-ew-threshold-ctl"), TEXT("saro"), 2.25, 21.85, 4.9, 0, 0, true, 24.2, -0.35, -2.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.4; s47.eastwing.TubeScatter 0 ||") },
		{ TEXT("f4-1-sky-ew-roof"), TEXT("saro"), 2.25, 21.85, 16.0, 0, 0, true, 21.85, 10.9, 3.0, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.8; s47.eastwing.TubeScatter 0 || r.LocalFogVolume.GlobalStartDistance 150") },
		{ TEXT("f4-1-sky-yard"), TEXT("saro"), 2.25, 9.5, 20, 0, 0, true, 9.5, 25.2, -10, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.8; s47.eastwing.TubeScatter 0 || r.LocalFogVolume.GlobalStartDistance 150") },
		{ TEXT("f4-1-sky-yard-ctl"), TEXT("saro"), 2.25, 9.5, 20, 0, 0, true, 9.5, 25.2, -10, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1 ||") },
		// 1h: test 1 again on High (8 px / 96 slices), the isolated profile being Low
		{ TEXT("f4-1h-ew-yard-s4"), TEXT("saro"), 2.25, 21.85, 10.5, 0, 0, true, 21.85, -0.1, 3.0, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.TubeScatter 0; r.VolumetricFog.GridPixelSize 8; r.VolumetricFog.GridSizeZ 96; s47.eastwing.BeamScatter 0.4 || r.LocalFogVolume.GlobalStartDistance 150") },
		{ TEXT("f4-1h-ew-threshold-s4"), TEXT("saro"), 2.25, 21.85, 4.9, 0, 0, true, 24.2, -0.35, -2.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.TubeScatter 0; r.VolumetricFog.GridPixelSize 8; r.VolumetricFog.GridSizeZ 96; s47.eastwing.BeamScatter 0.4 || r.LocalFogVolume.GlobalStartDistance 150") },
		{ TEXT("f4-1h-ew-bench-s4"), TEXT("saro"), 2.25, 24.2, -2.5, 0, 0, true, 21.85, 0.2, 5.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.TubeScatter 0; r.VolumetricFog.GridPixelSize 8; r.VolumetricFog.GridSizeZ 96; s47.eastwing.BeamScatter 0.4 || r.LocalFogVolume.GlobalStartDistance 150") },
		{ TEXT("f4-1h-ew-yard-s8"), TEXT("saro"), 2.25, 21.85, 10.5, 0, 0, true, 21.85, -0.1, 3.0, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.TubeScatter 0; r.VolumetricFog.GridPixelSize 8; r.VolumetricFog.GridSizeZ 96; s47.eastwing.BeamScatter 0.8 || r.LocalFogVolume.GlobalStartDistance 150") },
		{ TEXT("f4-1h-ew-threshold-s8"), TEXT("saro"), 2.25, 21.85, 4.9, 0, 0, true, 24.2, -0.35, -2.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.TubeScatter 0; r.VolumetricFog.GridPixelSize 8; r.VolumetricFog.GridSizeZ 96; s47.eastwing.BeamScatter 0.8 || r.LocalFogVolume.GlobalStartDistance 150") },
		{ TEXT("f4-1h-ew-bench-s8"), TEXT("saro"), 2.25, 24.2, -2.5, 0, 0, true, 21.85, 0.2, 5.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.TubeScatter 0; r.VolumetricFog.GridPixelSize 8; r.VolumetricFog.GridSizeZ 96; s47.eastwing.BeamScatter 0.8 || r.LocalFogVolume.GlobalStartDistance 150") },
		{ TEXT("f4-1h-ew-threshold-ctl"), TEXT("saro"), 2.25, 21.85, 4.9, 0, 0, true, 24.2, -0.35, -2.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.TubeScatter 0; r.VolumetricFog.GridPixelSize 8; r.VolumetricFog.GridSizeZ 96; s47.eastwing.BeamScatter 0.4 ||") },
		// 1g: the same through the game's own hold (s47.eastwing.LabStart): the start distance is never set from here in these views (a
		// console setting would outrank the game's); the yard before and after the lab shows what the yard has (S47FarmNight: 150 at night)
		{ TEXT("f4-1g-ew-yard"), TEXT("saro"), 2.25, 21.85, 10.5, 0, 0, true, 21.85, -0.1, 3.0, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.4; s47.eastwing.TubeScatter 0 || s47.eastwing.LabStart 150") },
		{ TEXT("f4-1g-ew-threshold"), TEXT("saro"), 2.25, 21.85, 4.9, 0, 0, true, 24.2, -0.35, -2.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.4; s47.eastwing.TubeScatter 0 || s47.eastwing.LabStart 150") },
		{ TEXT("f4-1g-ew-bench"), TEXT("saro"), 2.25, 24.2, -2.5, 0, 0, true, 21.85, 0.2, 5.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.4; s47.eastwing.TubeScatter 0 || s47.eastwing.LabStart 150") },
		{ TEXT("f4-1g-ew-yard-after"), TEXT("saro"), 2.25, 21.85, 10.5, 0, 0, true, 21.85, -0.1, 3.0, EKind::Walk, false, false, TEXT("s47.eastwing.LabHaze 1; s47.eastwing.Beam 1; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.4; s47.eastwing.TubeScatter 0 || s47.eastwing.LabStart 150") },
		// 2: Caliche, r.VolumetricFog.DepthDistributionScale 32 against 16, on High (8 px / 96) and Low (16 px / 64); each street view twice
		// (the second pair against the first: the far flicker); the star sky up, at the horizon and 40 degrees up in the town
		{ TEXT("f4-2-hi-street-a"), TEXT("diner"), 2.25, 8000, 2052, 0, 0, true, 8000.5, 6.0, 2120, EKind::Walk, false, false, TEXT("r.VolumetricFog.GridPixelSize 8; r.VolumetricFog.GridSizeZ 96 || r.VolumetricFog.DepthDistributionScale 16") },
		{ TEXT("f4-2-hi-street-b"), TEXT("diner"), 2.25, 8000, 2052, 0, 0, true, 8000.5, 6.0, 2120, EKind::Walk, false, false, TEXT("r.VolumetricFog.GridPixelSize 8; r.VolumetricFog.GridSizeZ 96 || r.VolumetricFog.DepthDistributionScale 16") },
		{ TEXT("f4-2-hi-plaza"), TEXT("diner"), 2.25, 8001, 2135, 0, 0, true, 7988, 3.0, 2160, EKind::Walk, false, false, TEXT("r.VolumetricFog.GridPixelSize 8; r.VolumetricFog.GridSizeZ 96 || r.VolumetricFog.DepthDistributionScale 16") },
		{ TEXT("f4-2-hi-heads"), TEXT("diner"), 2.25, 8000.5, 2120, 0, 0, true, 8000, 4.0, 2052, EKind::Walk, false, false, TEXT("r.VolumetricFog.GridPixelSize 8; r.VolumetricFog.GridSizeZ 96 || r.VolumetricFog.DepthDistributionScale 16") },
		{ TEXT("f4-2-hi-sky-town"), TEXT("diner"), 2.25, 8000, 2052, 0, 0, true, 8000.5, 40.0, 2100, EKind::Walk, false, false, TEXT("r.VolumetricFog.GridPixelSize 8; r.VolumetricFog.GridSizeZ 96 || r.VolumetricFog.DepthDistributionScale 16") },
		{ TEXT("f4-2-lo-street-a"), TEXT("diner"), 2.25, 8000, 2052, 0, 0, true, 8000.5, 6.0, 2120, EKind::Walk, false, false, TEXT("r.VolumetricFog.GridPixelSize 16; r.VolumetricFog.GridSizeZ 64 || r.VolumetricFog.DepthDistributionScale 16") },
		{ TEXT("f4-2-lo-street-b"), TEXT("diner"), 2.25, 8000, 2052, 0, 0, true, 8000.5, 6.0, 2120, EKind::Walk, false, false, TEXT("r.VolumetricFog.GridPixelSize 16; r.VolumetricFog.GridSizeZ 64 || r.VolumetricFog.DepthDistributionScale 16") },
		{ TEXT("f4-2-lo-plaza"), TEXT("diner"), 2.25, 8001, 2135, 0, 0, true, 7988, 3.0, 2160, EKind::Walk, false, false, TEXT("r.VolumetricFog.GridPixelSize 16; r.VolumetricFog.GridSizeZ 64 || r.VolumetricFog.DepthDistributionScale 16") },
		{ TEXT("f4-2-lo-heads"), TEXT("diner"), 2.25, 8000.5, 2120, 0, 0, true, 8000, 4.0, 2052, EKind::Walk, false, false, TEXT("r.VolumetricFog.GridPixelSize 16; r.VolumetricFog.GridSizeZ 64 || r.VolumetricFog.DepthDistributionScale 16") },
		{ TEXT("f4-2-lo-sky-town"), TEXT("diner"), 2.25, 8000, 2052, 0, 0, true, 8000.5, 40.0, 2100, EKind::Walk, false, false, TEXT("r.VolumetricFog.GridPixelSize 16; r.VolumetricFog.GridSizeZ 64 || r.VolumetricFog.DepthDistributionScale 16") },
		{ TEXT("f4-2-sky-town-ctl"), TEXT("diner"), 2.25, 8000, 2052, 0, 0, true, 8000.5, 40.0, 2100, EKind::Walk, false, false, TEXT("r.VolumetricFog.GridPixelSize 8; r.VolumetricFog.GridSizeZ 96 ||") },
		{ TEXT("f4-2-hi-sky-up"), TEXT("road"), 2.25, 8001.8, 2335, UE_DOUBLE_PI, 1.25, false, 0, 0, 0, EKind::Walk, false, false, TEXT("r.VolumetricFog.GridPixelSize 8; r.VolumetricFog.GridSizeZ 96 || r.VolumetricFog.DepthDistributionScale 16") },
		{ TEXT("f4-2-hi-sky-horizon"), TEXT("road"), 2.25, 8001.8, 2335, UE_DOUBLE_PI, 0.06, false, 0, 0, 0, EKind::Walk, false, false, TEXT("r.VolumetricFog.GridPixelSize 8; r.VolumetricFog.GridSizeZ 96 || r.VolumetricFog.DepthDistributionScale 16") },
		{ TEXT("f4-2-lo-sky-up"), TEXT("road"), 2.25, 8001.8, 2335, UE_DOUBLE_PI, 1.25, false, 0, 0, 0, EKind::Walk, false, false, TEXT("r.VolumetricFog.GridPixelSize 16; r.VolumetricFog.GridSizeZ 64 || r.VolumetricFog.DepthDistributionScale 16") },
		{ TEXT("f4-2-lo-sky-horizon"), TEXT("road"), 2.25, 8001.8, 2335, UE_DOUBLE_PI, 0.06, false, 0, 0, 0, EKind::Walk, false, false, TEXT("r.VolumetricFog.GridPixelSize 16; r.VolumetricFog.GridSizeZ 64 || r.VolumetricFog.DepthDistributionScale 16") },
		{ TEXT("f4-2-sky-up-ctl"), TEXT("road"), 2.25, 8001.8, 2335, UE_DOUBLE_PI, 1.25, false, 0, 0, 0, EKind::Walk, false, false, TEXT("||") },
		{ TEXT("f4-2-sky-horizon-ctl"), TEXT("road"), 2.25, 8001.8, 2335, UE_DOUBLE_PI, 0.06, false, 0, 0, 0, EKind::Walk, false, false, TEXT("||") },
		// 3: Caliche's volumetric reach, 1200 m against 400 and 260 (s47.fog.CalicheVolReach); the street, the Plaza, the highway toward the
		// town from 300 m out (the boundary on the land), and the sky
		{ TEXT("f4-3-r400-street"), TEXT("diner"), 2.25, 8000, 2052, 0, 0, true, 8000.5, 6.0, 2120, EKind::Walk, false, false, TEXT("|| s47.fog.CalicheVolReach 400") },
		{ TEXT("f4-3-r400-plaza"), TEXT("diner"), 2.25, 8001, 2135, 0, 0, true, 7988, 3.0, 2160, EKind::Walk, false, false, TEXT("|| s47.fog.CalicheVolReach 400") },
		{ TEXT("f4-3-r400-heads"), TEXT("diner"), 2.25, 8000.5, 2120, 0, 0, true, 8000, 4.0, 2052, EKind::Walk, false, false, TEXT("|| s47.fog.CalicheVolReach 400") },
		{ TEXT("f4-3-r400-sky-town"), TEXT("diner"), 2.25, 8000, 2052, 0, 0, true, 8000.5, 40.0, 2100, EKind::Walk, false, false, TEXT("|| s47.fog.CalicheVolReach 400") },
		{ TEXT("f4-3-r260-street"), TEXT("diner"), 2.25, 8000, 2052, 0, 0, true, 8000.5, 6.0, 2120, EKind::Walk, false, false, TEXT("|| s47.fog.CalicheVolReach 260") },
		{ TEXT("f4-3-r260-plaza"), TEXT("diner"), 2.25, 8001, 2135, 0, 0, true, 7988, 3.0, 2160, EKind::Walk, false, false, TEXT("|| s47.fog.CalicheVolReach 260") },
		{ TEXT("f4-3-r260-heads"), TEXT("diner"), 2.25, 8000.5, 2120, 0, 0, true, 8000, 4.0, 2052, EKind::Walk, false, false, TEXT("|| s47.fog.CalicheVolReach 260") },
		{ TEXT("f4-3-r260-sky-town"), TEXT("diner"), 2.25, 8000, 2052, 0, 0, true, 8000.5, 40.0, 2100, EKind::Walk, false, false, TEXT("|| s47.fog.CalicheVolReach 260") },
		{ TEXT("f4-3-r400-highway"), TEXT("road"), 2.25, 8001.8, 2335, 0, 0.0, false, 0, 0, 0, EKind::Walk, false, false, TEXT("|| s47.fog.CalicheVolReach 400") },
		{ TEXT("f4-3-r260-highway"), TEXT("road"), 2.25, 8001.8, 2335, 0, 0.0, false, 0, 0, 0, EKind::Walk, false, false, TEXT("|| s47.fog.CalicheVolReach 260") },
		{ TEXT("f4-3-r400-sky-up"), TEXT("road"), 2.25, 8001.8, 2335, UE_DOUBLE_PI, 1.25, false, 0, 0, 0, EKind::Walk, false, false, TEXT("|| s47.fog.CalicheVolReach 400") },
		{ TEXT("f4-3-r400-sky-horizon"), TEXT("road"), 2.25, 8001.8, 2335, UE_DOUBLE_PI, 0.06, false, 0, 0, 0, EKind::Walk, false, false, TEXT("|| s47.fog.CalicheVolReach 400") },
		{ TEXT("f4-3-r260-sky-up"), TEXT("road"), 2.25, 8001.8, 2335, UE_DOUBLE_PI, 1.25, false, 0, 0, 0, EKind::Walk, false, false, TEXT("|| s47.fog.CalicheVolReach 260") },
		{ TEXT("f4-3-r260-sky-horizon"), TEXT("road"), 2.25, 8001.8, 2335, UE_DOUBLE_PI, 0.06, false, 0, 0, 0, EKind::Walk, false, false, TEXT("|| s47.fog.CalicheVolReach 260") },
		{ TEXT("f4-3-sky-horizon-ctl"), TEXT("road"), 2.25, 8001.8, 2335, UE_DOUBLE_PI, 0.06, false, 0, 0, 0, EKind::Walk, false, false, TEXT("||") },
		// 4: one pocket under the gas station's canopy (round 3's pockets, scaled alike on every axis), with the local start at 150 in both
		{ TEXT("f4-4-gas"), TEXT("diner"), 2.25, 8000, 2052, 0, 0, true, 7989.75, 1.4, 2054.99, EKind::Walk, false, false, TEXT("s47.nighthaze.PocketOnly gas; r.LocalFogVolume.GlobalStartDistance 150 || s47.nighthaze.Pockets 1") },
		{ TEXT("f4-4-gas-near"), TEXT("diner"), 2.25, 7995, 2049, 0, 0, true, 7989.75, 0.6, 2054.99, EKind::Walk, false, false, TEXT("s47.nighthaze.PocketOnly gas; r.LocalFogVolume.GlobalStartDistance 150 || s47.nighthaze.Pockets 1") },
		{ TEXT("f4-4-gas-street"), TEXT("diner"), 2.25, 8001, 2070, 0, 0, true, 7989.75, 1.0, 2054.99, EKind::Walk, false, false, TEXT("s47.nighthaze.PocketOnly gas; r.LocalFogVolume.GlobalStartDistance 150 || s47.nighthaze.Pockets 1") },
		{ TEXT("f4-4-sky-gas"), TEXT("diner"), 2.25, 8000, 2052, 0, 0, true, 7989.75, 8.6, 2054.99, EKind::Walk, false, false, TEXT("s47.nighthaze.PocketOnly gas; r.LocalFogVolume.GlobalStartDistance 150 || s47.nighthaze.Pockets 1") },
		{ TEXT("f4-4-sky-gas-ctl"), TEXT("diner"), 2.25, 8000, 2052, 0, 0, true, 7989.75, 8.6, 2054.99, EKind::Walk, false, false, TEXT("s47.nighthaze.PocketOnly gas; r.LocalFogVolume.GlobalStartDistance 150 ||") },
		// FOG5-20261119 (-S47AtmosViewsOnly=f5-): the lab beam measured as a 2 x 2 from one camera. Each view's off half is the beam off and
		// its on half the beam on; "nofog" has the lab's pocket hidden (A, B), the others have it (C, D). Start distance through the game's
		// hold (150), the tubes' own scattering 0, the same three seconds before every picture. "wall": from the east side across the beam
		// to the bare west wall. "door": from the north end to the open personnel door, the dark yard behind the beam's edge.
		// Steps: the pocket twice as dense, the beam four times the candela, and both (unreal/Signal47/Tools/atmos/fog_measure.py).
		{ TEXT("f5-lab-wall-nofog"), TEXT("saro"), 2.25, 25.4, -0.7, 0, 0, true, 20.85, 0.0, -0.7, EKind::Walk, false, false, TEXT("s47.eastwing.LabStart 150; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.8; s47.eastwing.TubeScatter 0; s47.eastwing.LabHaze -1 || s47.eastwing.Beam 1") },
		{ TEXT("f5-lab-wall-haze0"), TEXT("saro"), 2.25, 25.4, -0.7, 0, 0, true, 20.85, 0.0, -0.7, EKind::Walk, false, false, TEXT("s47.eastwing.LabStart 150; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.8; s47.eastwing.TubeScatter 0; s47.eastwing.LabHaze 0 || s47.eastwing.Beam 1") },
		{ TEXT("f5-lab-wall-haze1"), TEXT("saro"), 2.25, 25.4, -0.7, 0, 0, true, 20.85, 0.0, -0.7, EKind::Walk, false, false, TEXT("s47.eastwing.LabStart 150; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.8; s47.eastwing.TubeScatter 0; s47.eastwing.LabHaze 1 || s47.eastwing.Beam 1") },
		{ TEXT("f5-lab-wall-dense"), TEXT("saro"), 2.25, 25.4, -0.7, 0, 0, true, 20.85, 0.0, -0.7, EKind::Walk, false, false, TEXT("s47.eastwing.LabStart 150; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.8; s47.eastwing.TubeScatter 0; s47.eastwing.LabHaze 0; s47.eastwing.LabRadial 0.7; s47.eastwing.LabHeight 0.3 || s47.eastwing.Beam 1") },
		{ TEXT("f5-lab-wall-nofog480"), TEXT("saro"), 2.25, 25.4, -0.7, 0, 0, true, 20.85, 0.0, -0.7, EKind::Walk, false, false, TEXT("s47.eastwing.LabStart 150; s47.eastwing.BeamCd 480; s47.eastwing.BeamScatter 0.8; s47.eastwing.TubeScatter 0; s47.eastwing.LabHaze -1 || s47.eastwing.Beam 1") },
		{ TEXT("f5-lab-wall-haze0cd480"), TEXT("saro"), 2.25, 25.4, -0.7, 0, 0, true, 20.85, 0.0, -0.7, EKind::Walk, false, false, TEXT("s47.eastwing.LabStart 150; s47.eastwing.BeamCd 480; s47.eastwing.BeamScatter 0.8; s47.eastwing.TubeScatter 0; s47.eastwing.LabHaze 0 || s47.eastwing.Beam 1") },
		{ TEXT("f5-lab-wall-densecd480"), TEXT("saro"), 2.25, 25.4, -0.7, 0, 0, true, 20.85, 0.0, -0.7, EKind::Walk, false, false, TEXT("s47.eastwing.LabStart 150; s47.eastwing.BeamCd 480; s47.eastwing.BeamScatter 0.8; s47.eastwing.TubeScatter 0; s47.eastwing.LabHaze 0; s47.eastwing.LabRadial 0.7; s47.eastwing.LabHeight 0.3 || s47.eastwing.Beam 1") },
		{ TEXT("f5-lab-door-nofog"), TEXT("saro"), 2.25, 23.89, -3.87, 0, 0, true, 21.85, -0.2, 5.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabStart 150; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.8; s47.eastwing.TubeScatter 0; s47.eastwing.LabHaze -1 || s47.eastwing.Beam 1") },
		{ TEXT("f5-lab-door-haze0"), TEXT("saro"), 2.25, 23.89, -3.87, 0, 0, true, 21.85, -0.2, 5.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabStart 150; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.8; s47.eastwing.TubeScatter 0; s47.eastwing.LabHaze 0 || s47.eastwing.Beam 1") },
		{ TEXT("f5-lab-door-haze1"), TEXT("saro"), 2.25, 23.89, -3.87, 0, 0, true, 21.85, -0.2, 5.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabStart 150; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.8; s47.eastwing.TubeScatter 0; s47.eastwing.LabHaze 1 || s47.eastwing.Beam 1") },
		{ TEXT("f5-lab-door-dense"), TEXT("saro"), 2.25, 23.89, -3.87, 0, 0, true, 21.85, -0.2, 5.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabStart 150; s47.eastwing.BeamCd 120; s47.eastwing.BeamScatter 0.8; s47.eastwing.TubeScatter 0; s47.eastwing.LabHaze 0; s47.eastwing.LabRadial 0.7; s47.eastwing.LabHeight 0.3 || s47.eastwing.Beam 1") },
		{ TEXT("f5-lab-door-nofog480"), TEXT("saro"), 2.25, 23.89, -3.87, 0, 0, true, 21.85, -0.2, 5.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabStart 150; s47.eastwing.BeamCd 480; s47.eastwing.BeamScatter 0.8; s47.eastwing.TubeScatter 0; s47.eastwing.LabHaze -1 || s47.eastwing.Beam 1") },
		{ TEXT("f5-lab-door-haze0cd480"), TEXT("saro"), 2.25, 23.89, -3.87, 0, 0, true, 21.85, -0.2, 5.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabStart 150; s47.eastwing.BeamCd 480; s47.eastwing.BeamScatter 0.8; s47.eastwing.TubeScatter 0; s47.eastwing.LabHaze 0 || s47.eastwing.Beam 1") },
		{ TEXT("f5-lab-door-densecd480"), TEXT("saro"), 2.25, 23.89, -3.87, 0, 0, true, 21.85, -0.2, 5.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabStart 150; s47.eastwing.BeamCd 480; s47.eastwing.BeamScatter 0.8; s47.eastwing.TubeScatter 0; s47.eastwing.LabHaze 0; s47.eastwing.LabRadial 0.7; s47.eastwing.LabHeight 0.3 || s47.eastwing.Beam 1") },
		// FOG6-20261120 (-S47AtmosViewsOnly=f6-,mood): s47.eastwing.LabMood, the lab lit for its beam. "f6-": off is the game as it is, on is
		// the mood, from the threshold, the bench, the wall camera and the yard (the sky over the wing). Both tubes at 20 %, a 22 degree
		// cone; d = 45 cd, scattering .8; e = 45 cd, 2.0; f = 30 cd, 3.0. (The first round, a to c at 240 and 110 cd, burnt the floor pool
		// white: the fixed exposure whites out near 100 cd on the vinyl. Its pictures are in ~/scratch-bm/fog5-pairs.) "f5-lab-...-mood":
		// FOG5's 2 x 2 inside the mood (off = no beam, on = the beam; "nofog" = the pocket hidden).
		{ TEXT("f6-ew-threshold-d"), TEXT("saro"), 2.25, 21.85, 4.9, 0, 0, true, 24.2, -0.35, -2.5, EKind::Walk, false, false, TEXT("|| s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 0.8; s47.eastwing.LabMoodCd 45") },
		{ TEXT("f6-ew-bench-d"), TEXT("saro"), 2.25, 24.2, -2.5, 0, 0, true, 21.85, 0.2, 5.5, EKind::Walk, false, false, TEXT("|| s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 0.8; s47.eastwing.LabMoodCd 45") },
		{ TEXT("f6-lab-wall-d"), TEXT("saro"), 2.25, 25.4, -0.7, 0, 0, true, 20.85, 0.0, -0.7, EKind::Walk, false, false, TEXT("|| s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 0.8; s47.eastwing.LabMoodCd 45") },
		{ TEXT("f6-ew-yard-d"), TEXT("saro"), 2.25, 21.85, 10.5, 0, 0, true, 21.85, -0.1, 3.0, EKind::Walk, false, false, TEXT("|| s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 0.8; s47.eastwing.LabMoodCd 45") },
		{ TEXT("f6-ew-threshold-e"), TEXT("saro"), 2.25, 21.85, 4.9, 0, 0, true, 24.2, -0.35, -2.5, EKind::Walk, false, false, TEXT("|| s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 2.0; s47.eastwing.LabMoodCd 45") },
		{ TEXT("f6-ew-bench-e"), TEXT("saro"), 2.25, 24.2, -2.5, 0, 0, true, 21.85, 0.2, 5.5, EKind::Walk, false, false, TEXT("|| s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 2.0; s47.eastwing.LabMoodCd 45") },
		{ TEXT("f6-lab-wall-e"), TEXT("saro"), 2.25, 25.4, -0.7, 0, 0, true, 20.85, 0.0, -0.7, EKind::Walk, false, false, TEXT("|| s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 2.0; s47.eastwing.LabMoodCd 45") },
		{ TEXT("f6-ew-yard-e"), TEXT("saro"), 2.25, 21.85, 10.5, 0, 0, true, 21.85, -0.1, 3.0, EKind::Walk, false, false, TEXT("|| s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 2.0; s47.eastwing.LabMoodCd 45") },
		{ TEXT("f6-ew-threshold-f"), TEXT("saro"), 2.25, 21.85, 4.9, 0, 0, true, 24.2, -0.35, -2.5, EKind::Walk, false, false, TEXT("|| s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 3.0; s47.eastwing.LabMoodCd 30") },
		{ TEXT("f6-ew-bench-f"), TEXT("saro"), 2.25, 24.2, -2.5, 0, 0, true, 21.85, 0.2, 5.5, EKind::Walk, false, false, TEXT("|| s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 3.0; s47.eastwing.LabMoodCd 30") },
		{ TEXT("f6-lab-wall-f"), TEXT("saro"), 2.25, 25.4, -0.7, 0, 0, true, 20.85, 0.0, -0.7, EKind::Walk, false, false, TEXT("|| s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 3.0; s47.eastwing.LabMoodCd 30") },
		{ TEXT("f6-ew-yard-f"), TEXT("saro"), 2.25, 21.85, 10.5, 0, 0, true, 21.85, -0.1, 3.0, EKind::Walk, false, false, TEXT("|| s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 3.0; s47.eastwing.LabMoodCd 30") },
		{ TEXT("f5-lab-wall-nofogmoodd"), TEXT("saro"), 2.25, 25.4, -0.7, 0, 0, true, 20.85, 0.0, -0.7, EKind::Walk, false, false, TEXT("s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 0.8; s47.eastwing.LabMoodCd 0; s47.eastwing.LabHaze -1 || s47.eastwing.LabMoodCd 45") },
		{ TEXT("f5-lab-wall-moodd"), TEXT("saro"), 2.25, 25.4, -0.7, 0, 0, true, 20.85, 0.0, -0.7, EKind::Walk, false, false, TEXT("s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 0.8; s47.eastwing.LabMoodCd 0 || s47.eastwing.LabMoodCd 45") },
		{ TEXT("f5-lab-wall-nofogmoode"), TEXT("saro"), 2.25, 25.4, -0.7, 0, 0, true, 20.85, 0.0, -0.7, EKind::Walk, false, false, TEXT("s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 2.0; s47.eastwing.LabMoodCd 0; s47.eastwing.LabHaze -1 || s47.eastwing.LabMoodCd 45") },
		{ TEXT("f5-lab-wall-moode"), TEXT("saro"), 2.25, 25.4, -0.7, 0, 0, true, 20.85, 0.0, -0.7, EKind::Walk, false, false, TEXT("s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 2.0; s47.eastwing.LabMoodCd 0 || s47.eastwing.LabMoodCd 45") },
		{ TEXT("f5-lab-wall-nofogmoodf"), TEXT("saro"), 2.25, 25.4, -0.7, 0, 0, true, 20.85, 0.0, -0.7, EKind::Walk, false, false, TEXT("s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 3.0; s47.eastwing.LabMoodCd 0; s47.eastwing.LabHaze -1 || s47.eastwing.LabMoodCd 30") },
		{ TEXT("f5-lab-wall-moodf"), TEXT("saro"), 2.25, 25.4, -0.7, 0, 0, true, 20.85, 0.0, -0.7, EKind::Walk, false, false, TEXT("s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 3.0; s47.eastwing.LabMoodCd 0 || s47.eastwing.LabMoodCd 30") },
		{ TEXT("f5-lab-door-nofogmoodd"), TEXT("saro"), 2.25, 23.89, -3.87, 0, 0, true, 21.85, -0.2, 5.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 0.8; s47.eastwing.LabMoodCd 0; s47.eastwing.LabHaze -1 || s47.eastwing.LabMoodCd 45") },
		{ TEXT("f5-lab-door-moodd"), TEXT("saro"), 2.25, 23.89, -3.87, 0, 0, true, 21.85, -0.2, 5.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 0.8; s47.eastwing.LabMoodCd 0 || s47.eastwing.LabMoodCd 45") },
		{ TEXT("f5-lab-door-nofogmoode"), TEXT("saro"), 2.25, 23.89, -3.87, 0, 0, true, 21.85, -0.2, 5.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 2.0; s47.eastwing.LabMoodCd 0; s47.eastwing.LabHaze -1 || s47.eastwing.LabMoodCd 45") },
		{ TEXT("f5-lab-door-moode"), TEXT("saro"), 2.25, 23.89, -3.87, 0, 0, true, 21.85, -0.2, 5.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 2.0; s47.eastwing.LabMoodCd 0 || s47.eastwing.LabMoodCd 45") },
		{ TEXT("f5-lab-door-nofogmoodf"), TEXT("saro"), 2.25, 23.89, -3.87, 0, 0, true, 21.85, -0.2, 5.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 3.0; s47.eastwing.LabMoodCd 0; s47.eastwing.LabHaze -1 || s47.eastwing.LabMoodCd 30") },
		{ TEXT("f5-lab-door-moodf"), TEXT("saro"), 2.25, 23.89, -3.87, 0, 0, true, 21.85, -0.2, 5.5, EKind::Walk, false, false, TEXT("s47.eastwing.LabMood 1; s47.eastwing.LabMoodTubeA 0.2; s47.eastwing.LabMoodTubeB 0.2; s47.eastwing.LabMoodCone 22; s47.eastwing.LabMoodScatter 3.0; s47.eastwing.LabMoodCd 0 || s47.eastwing.LabMoodCd 30") },
		// SARO-HERO-20261126 (-S47AtmosViewsOnly=hero-saro): the two hero pictures of the station, off = s47.look.SaroHero 0 (the game as
		// d220), on = 1. Nothing else is flipped (bHeroMode); OnCmd "base || on" as the f4- views. Candidates (hero-cand-) for choosing a frame.
		{ TEXT("hero-saro-dusk"), TEXT("saro"), 18.75, 41, 28, 0, 0, true, 0, 2.0, 4, EKind::Walk, false, false, TEXT("s47.look.SaroHero.Wet 1 ||") },
		{ TEXT("hero-cand-dusk-a"), TEXT("saro"), 18.75, 34, 19, 0, 0, true, 4, 1.5, 6, EKind::Walk, false, false, TEXT("s47.look.SaroHero.Wet 1 ||") },
		// SARO-SHELL-20261127 (-S47AtmosViewsOnly=hero-shell): the control room's south face (conduit, disconnect, parapet) and Dale's window;
		// the annex's fire exit and the scupper heads. s47.look.SaroShell is a run's own (-ExecCmds), both halves as the hero frames.
		{ TEXT("hero-shell-dusk-south"), TEXT("saro"), 18.75, 7.5, 15, 0, 0, true, 3.0, 2.6, 5.5, EKind::Walk, false, false, TEXT("s47.look.SaroHero.Wet 1 ||") },
		{ TEXT("hero-shell-dusk-west"), TEXT("saro"), 18.75, -13, 9, 0, 0, true, -6.3, 2.4, 3.0, EKind::Walk, false, false, TEXT("s47.look.SaroHero.Wet 1 ||") },
		{ TEXT("hero-saro-night"), TEXT("saro"), 23.0, 9.5, 22, 0, 0, true, 5, 1.2, 0, EKind::Walk, false, false, TEXT("s47.look.SaroHero.Wet 1 ||") },
		{ TEXT("hero-cand-night-c"), TEXT("saro"), 23.0, 22, 16, 0, 0, true, 2, 1.0, 3, EKind::Walk, false, false, TEXT("s47.look.SaroHero.Wet 1 ||") },
		{ TEXT("hero-lamp-head-side"), TEXT("saro"), 23.0, 11.6, 15.2, 0, 0, true, 8.3, 3.05, 11.6, EKind::Walk, false, false, TEXT("s47.look.SaroHero.Wet 1 ||") },
		{ TEXT("hero-lamp-head-below"), TEXT("saro"), 23.0, 8.9, 12.6, 0, 0, true, 8.25, 3.1, 11.6, EKind::Walk, false, false, TEXT("s47.look.SaroHero.Wet 1 ||") },
		{ TEXT("hero-walls-block"), TEXT("saro"), 23.0, 9.5, 22, 0, 0, true, 5, 1.2, 0, EKind::Walk, false, false, TEXT("s47.look.SaroHero.Wet 1 || s47.look.SaroHero.Dev Walls=2") },
		{ TEXT("hero-dry-night"), TEXT("saro"), 23.0, 9.5, 22, 0, 0, true, 5, 1.2, 0, EKind::Walk, false, false, TEXT("s47.look.SaroHero.Wet -1; s47.look.SaroHero.Dev - ||") },
		// PLAY-1126-13 (-S47AtmosViewsOnly=hero-body -S47Picture=bodycam): Tom's ghost outlines in Bodycam by day, from the yard up at the lamp
		// post, the roofs and the mountains. "old": the day grade's split as in 0.9.224; "nop86": no day grade; "fix": the split through the lens.
		// Each as the others in SaroHero 0 and 1 (the look is not the cause: the ghosts stand in both halves of "old").
		// OVERVIEW-20261130 (-S47AtmosViewsOnly=ov-): the farm and the trailer court, top down (Air, pitch 0) and from above at an angle,
		// and at eye level; by day and at dusk. The farm yard is near (84, 510) on the station's land; the court at road (-72, 1905).
		{ TEXT("ov-farm-top-day"), TEXT("saro"), 16.5, 80, 505, 0, 0, false, 70, 170, 0, EKind::Air, false, false, nullptr },
		{ TEXT("ov-farm-oblique-day"), TEXT("saro"), 16.5, 80, 640, 0, -0.62, false, 70, 110, 0, EKind::Air, false, false, nullptr },
		{ TEXT("ov-farm-eye-day"), TEXT("saro"), 16.5, 110, 560, 0, 0, true, 80, 1.0, 505, EKind::Walk, false, false, nullptr },
		{ TEXT("ov-trailers-top-day"), TEXT("diner"), 16.6, 7928, 1905, 0, 0, false, 70, 120, 0, EKind::Air, false, false, nullptr },
		{ TEXT("ov-trailers-oblique-day"), TEXT("diner"), 16.6, 7990, 1960, 0.85, -0.55, false, 70, 70, 0, EKind::Air, false, false, nullptr },
		{ TEXT("ov-trailers-eye-day"), TEXT("diner"), 16.6, 7965, 1935, 0, 0, true, 7928, 0.5, 1905, EKind::Walk, false, false, nullptr },
		{ TEXT("ov-farm-top-dusk"), TEXT("saro"), 19.2, 80, 505, 0, 0, false, 70, 170, 0, EKind::Air, false, false, nullptr },
		{ TEXT("ov-farm-eye-dusk"), TEXT("saro"), 19.2, 110, 560, 0, 0, true, 80, 1.0, 505, EKind::Walk, false, false, nullptr },
		{ TEXT("ov-trailers-top-dusk"), TEXT("diner"), 19.3, 7928, 1905, 0, 0, false, 70, 120, 0, EKind::Air, false, false, nullptr },
		{ TEXT("ov-trailers-eye-dusk"), TEXT("diner"), 19.3, 7965, 1935, 0, 0, true, 7928, 0.5, 1905, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-body-day-old"), TEXT("saro"), 8.47, 4.5, 16, 0, 0, true, 11, 3.4, 8, EKind::Walk, false, false, TEXT("s47.look.SaroHero.Wet -1; s47.look.Photo86 1; s47.look.Photo86.BodyBend 0 ||") },
		{ TEXT("hero-body-day-nop86"), TEXT("saro"), 8.47, 4.5, 16, 0, 0, true, 11, 3.4, 8, EKind::Walk, false, false, TEXT("s47.look.SaroHero.Wet -1; s47.look.Photo86 0 ||") },
		{ TEXT("hero-body-day-fix"), TEXT("saro"), 8.47, 4.5, 16, 0, 0, true, 11, 3.4, 8, EKind::Walk, false, false, TEXT("s47.look.SaroHero.Wet -1; s47.look.Photo86 1; s47.look.Photo86.BodyBend 1 ||") },
		// SARO-INSIDE-20261201 (-S47AtmosViewsOnly=hero-in): the rooms by day, at dusk and at night; off = s47.look.SaroInside 0 (the rooms as
		// before), on = 1. Nothing else is flipped (bHeroMode, bHeroInside). Cameras at the player's eye, yaw/pitch in radians.
		{ TEXT("hero-in-day-ctl-a"), TEXT("saro"), 13.0, 4.8, 3.4, 0.873, -0.105, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-day-ctl-b"), TEXT("saro"), 13.0, -4.8, -3.4, -2.269, -0.105, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-day-cor-a"), TEXT("saro"), 13.0, 1.4, 5.7, 1.5708, -0.07, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-day-cor-b"), TEXT("saro"), 13.0, -5.3, 5.7, -1.5708, -0.07, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-day-rec-a"), TEXT("saro"), 13.0, -1.6, 9.9, 0.96, -0.14, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-day-rec-b"), TEXT("saro"), 13.0, -5.3, 7.4, -2.269, -0.14, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-day-off"), TEXT("saro"), 13.0, 0.2, 7.6, 3.14159, -0.1, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-day-wc-a"), TEXT("saro"), 13.0, 4.1, 6.6, 0.873, -0.175, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-day-wc-b"), TEXT("saro"), 13.0, 2.4, 5.8, -1.5708, -0.14, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-day-yard-s"), TEXT("saro"), 13.0, -3.0, 15.0, 0, -0.06, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-day-yard-w"), TEXT("saro"), 13.0, -10.5, 7.5, -1.5708, -0.06, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-dusk-ctl-a"), TEXT("saro"), 18.75, 4.8, 3.4, 0.873, -0.105, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-dusk-ctl-b"), TEXT("saro"), 18.75, -4.8, -3.4, -2.269, -0.105, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-dusk-cor-a"), TEXT("saro"), 18.75, 1.4, 5.7, 1.5708, -0.07, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-dusk-cor-b"), TEXT("saro"), 18.75, -5.3, 5.7, -1.5708, -0.07, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-dusk-rec-a"), TEXT("saro"), 18.75, -1.6, 9.9, 0.96, -0.14, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-dusk-rec-b"), TEXT("saro"), 18.75, -5.3, 7.4, -2.269, -0.14, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-dusk-off"), TEXT("saro"), 18.75, 0.2, 7.6, 3.14159, -0.1, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-dusk-wc-a"), TEXT("saro"), 18.75, 4.1, 6.6, 0.873, -0.175, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-dusk-wc-b"), TEXT("saro"), 18.75, 2.4, 5.8, -1.5708, -0.14, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-night-ctl-a"), TEXT("saro"), 23.0, 4.8, 3.4, 0.873, -0.105, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-night-ctl-b"), TEXT("saro"), 23.0, -4.8, -3.4, -2.269, -0.105, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-night-cor-a"), TEXT("saro"), 23.0, 1.4, 5.7, 1.5708, -0.07, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-night-cor-b"), TEXT("saro"), 23.0, -5.3, 5.7, -1.5708, -0.07, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-night-rec-a"), TEXT("saro"), 23.0, -1.6, 9.9, 0.96, -0.14, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-night-rec-b"), TEXT("saro"), 23.0, -5.3, 7.4, -2.269, -0.14, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-night-off"), TEXT("saro"), 23.0, 0.2, 7.6, 3.14159, -0.1, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-night-wc-a"), TEXT("saro"), 23.0, 4.1, 6.6, 0.873, -0.175, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-night-wc-b"), TEXT("saro"), 23.0, 2.4, 5.8, -1.5708, -0.14, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-night-yard-s"), TEXT("saro"), 23.0, -3.0, 15.0, 0, -0.06, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
		{ TEXT("hero-in-night-yard-w"), TEXT("saro"), 23.0, -10.5, 7.5, -1.5708, -0.06, false, 0, 0, 0, EKind::Walk, false, false, nullptr },
	};
	constexpr int32 ViewCount = int32(UE_ARRAY_COUNT(Views));
	// the East Wing's night views have the tubes lit (s47.eastwing.TubesTest), power or not
	bool Tubes(const FView& V) { const FString P(V.Place); return (P.StartsWith(TEXT("ew-")) || P.StartsWith(TEXT("f4-1")) || P.StartsWith(TEXT("f5-")) || P.StartsWith(TEXT("f6-"))) && (V.Hour >= 19 || V.Hour < 6); }
	constexpr int32 SettleFrames = 30;
	constexpr double SettleSecs = 3.0;
	double Mean(const TArray<double>& A) { double S = 0; for (const double V : A) S += V; return A.Num() ? S / A.Num() : -1; }
	double P95(TArray<double> A) { if (A.IsEmpty()) return -1; A.Sort(); return A[FMath::Min(A.Num() - 1, int32(A.Num() * .95))]; }
	// the switch: off is the game as before, on as the game has it (a heat view holds the heat at 1)
	void SetCv(const TCHAR* Name, float V) { if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Name)) C->Set(V, ECVF_SetByConsole); }
	struct FWas { float Haze = 1, Heat = 1, Force = -1, Stretch = 15, Density = .05f, Falloff = 2, VFog = 1, Pockets = 0, Grid = 8, GridZ = 96, Depth = 32, Start = 1000; };
	float GetCv(const TCHAR* Name, float Or) { IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Name); return C ? C->GetFloat() : Or; }
	bool bPocketMode = false; // NIGHTHAZE3: the view now is a pk- view
	bool bF4Game = false; // FOG4: an f4-1g view (the start distance left to the game)
	bool bF4Mode = false; // FOG4: the view now is an f4- view (the game as it is, the test's own CVars from OnCmd)
	bool bHeroMode = false; // SARO-HERO: the view now is a hero- view (only s47.look.SaroHero is flipped, and the view's own OnCmd)
	bool bHeroInside = false; // SARO-INSIDE-20261201: the view now is a hero-in- view (s47.look.SaroInside is flipped instead)
	// "Name value; Name value; command": a CVar set straight (as the console), anything else to the engine's console
	void Apply(const FString& Line)
	{
		TArray<FString> Cmds; Line.ParseIntoArray(Cmds, TEXT(";"));
		for (FString& C : Cmds)
		{
			C.TrimStartAndEndInline();
			FString Name, Value;
			if (C.Split(TEXT(" "), &Name, &Value)) if (IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(*Name)) { Cv->Set(*Value.TrimStartAndEnd(), ECVF_SetByConsole); continue; }
			if (!C.IsEmpty() && GEngine) GEngine->Exec(nullptr, *C);
		}
	}
	void Switch(bool bOn, const FWas& W, bool bHeat, const TCHAR* OnCmd = nullptr, bool bTubes = false)
	{
		if (bHeroMode)
		{
			const FString HeroAll(OnCmd ? OnCmd : TEXT(""));
			FString HeroBase, HeroOn;
			if (!HeroAll.Split(TEXT("||"), &HeroBase, &HeroOn)) { HeroBase.Empty(); HeroOn = HeroAll; }
			Apply(HeroBase);
			// (SARO-INSIDE-20261201: a hero-in- view flips the rooms' own switch instead of the yard's)
			if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(bHeroInside ? TEXT("s47.look.SaroInside") : TEXT("s47.look.SaroHero"))) C->Set(bOn ? 1 : 0, ECVF_SetByConsole);
			if (bOn) Apply(HeroOn);
			FString Extra; // -S47HeroCmd="s47.look.SaroHero.Dev YardGain=.5": tried in the on half without a rebuild
			if (bOn && FParse::Value(FCommandLine::Get(), TEXT("S47HeroCmd="), Extra, false)) Apply(Extra);
			return;
		}
		const bool bPocketFlip = bPocketMode && !bF4Mode;
		SetCv(TEXT("s47.nighthaze.Pockets"), bPocketFlip && bOn ? FMath::Max(W.Pockets, 1.f) : bPocketFlip ? 0.f : W.Pockets);
		// FOG4: every test's CVar back as the game had it at the start, before a view's own
		if (bF4Mode)
		{
			SetCv(TEXT("r.VolumetricFog.GridPixelSize"), W.Grid); SetCv(TEXT("r.VolumetricFog.GridSizeZ"), W.GridZ);
			SetCv(TEXT("r.VolumetricFog.DepthDistributionScale"), W.Depth); SetCv(TEXT("s47.fog.CalicheVolReach"), 1200.f);
			if (!bF4Game) SetCv(TEXT("r.LocalFogVolume.GlobalStartDistance"), W.Start);
			SetCv(TEXT("s47.eastwing.LabStart"), 0.f); SetCv(TEXT("s47.eastwing.LabRadial"), 0.f); SetCv(TEXT("s47.eastwing.LabHeight"), 0.f); SetCv(TEXT("s47.eastwing.BeamCd"), 120.f);
			SetCv(TEXT("s47.eastwing.LabMood"), 0.f); SetCv(TEXT("s47.eastwing.LabMoodTubeA"), .2f); SetCv(TEXT("s47.eastwing.LabMoodTubeB"), .2f); SetCv(TEXT("s47.eastwing.LabMoodCd"), 45.f); SetCv(TEXT("s47.eastwing.LabMoodCone"), 22.f); SetCv(TEXT("s47.eastwing.LabMoodScatter"), 2.f);
			if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.nighthaze.PocketOnly"))) C->Set(TEXT(""), ECVF_SetByConsole);
		}
		// (a variant's settings go back to the tuned ones before the next view)
		SetCv(TEXT("s47.nighthaze.PocketDensity"), .22f); SetCv(TEXT("s47.nighthaze.PocketRadial"), .05f); SetCv(TEXT("s47.nighthaze.PocketFalloff"), 250.f); SetCv(TEXT("s47.nighthaze.PocketScatter"), 1.5f);
		if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(TEXT("r.LocalFogVolume.RenderIntoVolumetricFog"))) if (C->GetInt() != 1) C->Set(1, ECVF_SetByConsole);
		SetCv(TEXT("s47.nighthaze.Density"), W.Density); SetCv(TEXT("s47.nighthaze.Falloff"), W.Falloff);
		if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.eastwing.TubesTest"))) C->Set(bTubes ? 1 : 0, ECVF_SetByConsole);
		SetCv(TEXT("s47.eastwing.TubeScatter"), -1.f); SetCv(TEXT("s47.eastwing.Beam"), 0.f); SetCv(TEXT("s47.eastwing.BeamScatter"), .8f);
		SetCv(TEXT("s47.flash.Scatter"), .8f); SetCv(TEXT("s47.nighthaze.HeadScatter"), .5f); SetCv(TEXT("s47.nighthaze.LampScatter"), .4f); SetCv(TEXT("s47.nighthaze.Phase"), -1.f); SetCv(TEXT("s47.nighthaze.MoonScatter"), 1.f);
		if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricFog"))) if (C->GetInt() != int32(W.VFog)) C->Set(int32(W.VFog), ECVF_SetByConsole);
		if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.eastwing.LabHaze"))) C->Set(0, ECVF_SetByConsole);
		const bool bAtmos = bOn && !bPocketMode; // (a pocket view: the rest as the game has it, on and off)
		SetCv(TEXT("s47.nighthaze"), bPocketMode ? W.Haze : bOn ? FMath::Max(W.Haze, 1.f) : 0.f); // (off by default in the game: the pictures show it on)
		SetCv(TEXT("s47.heathaze"), bPocketMode ? W.Heat : bAtmos ? W.Heat : 0.f);
		SetCv(TEXT("s47.heathaze.Force"), bAtmos && bHeat ? 1.f : W.Force);
		SetCv(TEXT("s47.dusk.Stretch"), bPocketMode ? W.Stretch : bAtmos ? W.Stretch : 0.f);
		SetCv(TEXT("s47.dusk.Rose"), bPocketMode || bAtmos ? 1.f : 0.f); SetCv(TEXT("s47.dusk.RoseSat"), .3f); SetCv(TEXT("s47.dusk.RoseGain"), 2.2f); // (the pictures show it at 10 when the game has it off)
		// (FOG4: "base || on": the base in both halves; without "||" all of it is the on half's, as before)
		const FString All(OnCmd ? OnCmd : TEXT(""));
		FString Base, OnPart;
		if (!All.Split(TEXT("||"), &Base, &OnPart)) { Base.Empty(); OnPart = All; }
		Apply(Base);
		if (bOn) Apply(OnPart);
	}

	enum class EPhase : uint8 { Place, Settle, Off, OffShot, On, OnShot };
	struct FState
	{
		int32 Index = 0, Restarts = 0;
		EPhase Phase = EPhase::Place;
		FString Dir, Pending, LastArea;
		double HeldClock = 0;
		double Since = 0, Hold = 0, RequestedAt = 0, LastHour = -1;
		// every frame's GPU time and frame time while sampling (the second half of the settling), for the mean and the 95th percentile
		TArray<double> Gpu, Frame;
		bool bSample = false;
		FDelegateHandle EndFrame;
		FWas Was;
		FString Only;
		float WasInside = 1; // SARO-INSIDE-20261201: s47.look.SaroInside before the tour (the hero-in- views flip it), put back at the end
		uint64 SinceFrame = 0;
		bool bGridRead = false;
		bool bDone = false, bExit = true, bCabAsked = false, bCabReady = false, bHadCinematic = false, bPrevCinematic = false;
		FTimerHandle Timer;
	};
	// ATMOS2: Freeform (the game as played: -S47Freeform with a /tmp UserDir) holds its clock as S47TownRemodelViews does, the menu's
	// pause, and only moves it forward to the hour; a Story boot sets the story's clock as before
	void Hold(US47Main* M, bool bOn) { M->bPausedByMenu = bOn; M->Story->SetPaused(bOn); }
	void AdvanceTo(FS47FreeformSession& F, double Hour)
	{
		double D = Hour * 3600 - FMath::Fmod(F.Clock(), 86400.);
		if (D < -30 * 60.) D += 86400;
		if (D > 0) F.TestAdvance(D);
	}
	FString HourText(double H) { const int32 M = int32(FMath::RoundToDouble(H * 60)); return FString::Printf(TEXT("%02d%02d"), (M / 60) % 24, M % 60); }
}
namespace SAV = S47AtmosViewsLocal;

void S47Atmos::BeginViews(AS47Web* W)
{
	if (!W || !FParse::Param(FCommandLine::Get(), TEXT("S47AtmosViews"))) return;
	const TSharedRef<SAV::FState> State = MakeShared<SAV::FState>();
	State->bExit = !FParse::Param(FCommandLine::Get(), TEXT("S47AtmosViewsNoExit"));
	if (!FParse::Value(FCommandLine::Get(), TEXT("S47AtmosDir="), State->Dir) || State->Dir.IsEmpty())
		State->Dir = FPaths::ProjectSavedDir() / TEXT("Atmos") / FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"));
	FParse::Value(FCommandLine::Get(), TEXT("S47AtmosViewsOnly="), State->Only, false); // (commas inside: not a separator)
	State->WasInside = SAV::GetCv(TEXT("s47.look.SaroInside"), 1);
	State->Was = { SAV::GetCv(TEXT("s47.nighthaze"), 1), SAV::GetCv(TEXT("s47.heathaze"), 1), SAV::GetCv(TEXT("s47.heathaze.Force"), -1), SAV::GetCv(TEXT("s47.dusk.Stretch"), 0), SAV::GetCv(TEXT("s47.nighthaze.Density"), .10f), SAV::GetCv(TEXT("s47.nighthaze.Falloff"), 4), SAV::GetCv(TEXT("r.VolumetricFog"), 1), SAV::GetCv(TEXT("s47.nighthaze.Pockets"), 0),
		8, 96, 32, 1000 }; // (FOG4: the grid as the graphics tier has it is read at the first view, once the game is in play)
	State->EndFrame = FCoreDelegates::OnEndFrame.AddLambda([State]
	{
		if (!State->bSample || State->bDone) return;
		State->Gpu.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
		State->Frame.Add(FApp::GetDeltaTime() * 1000.0);
	});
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
			SAV::AirOff(M); // OVERVIEW-20261130
			FCoreDelegates::OnEndFrame.Remove(State->EndFrame);
			Web->GetWorldTimerManager().ClearTimer(State->Timer);
			SAV::bPocketMode = false; SAV::bF4Mode = false; SAV::bHeroMode = false; SAV::bHeroInside = false;
			SAV::SetCv(TEXT("s47.look.SaroInside"), State->WasInside);
			SAV::Switch(true, State->Was, false);
			M->Story->SetPaused(false);
			if (State->bHadCinematic) M->Story->SetCinematic(State->bPrevCinematic);
			if (bPass) { UE_LOG(LogS47AtmosViews, Display, TEXT("S47: atmos views PASS in %s; camera fixtures only"), *State->Dir); }
			else { UE_LOG(LogS47AtmosViews, Error, TEXT("S47: atmos views FAIL %s"), *Why); }
			if (State->bExit) { if (bPass) FPlatformMisc::RequestExit(false); else FPlatformMisc::RequestExitWithStatus(false, 1); }
		};
		const double Now = FPlatformTime::Seconds();
		// a requested picture: nothing changes until it is completely on disk
		if (!State->Pending.IsEmpty())
		{
			if (SAV::PngWritten(State->Pending))
			{
				UE_LOG(LogS47AtmosViews, Display, TEXT("S47: atmos picture written %s"), *State->Pending);
				State->Pending.Empty();
				if (State->Phase == SAV::EPhase::OffShot) { State->Phase = SAV::EPhase::On; SAV::Switch(true, State->Was, SAV::Views[State->Index].bHeat, SAV::Views[State->Index].OnCmd, SAV::Tubes(SAV::Views[State->Index])); State->Since = Now; State->SinceFrame = GFrameCounter; State->Gpu.Reset(); State->Frame.Reset(); State->bSample = false; }
				else { ++State->Index; State->Phase = SAV::EPhase::Place; }
				// (-S47AtmosViewsOnly=: the views whose names hold one of its words)
				while (!State->Only.IsEmpty() && State->Index < SAV::ViewCount)
				{
					TArray<FString> Keys; State->Only.ParseIntoArray(Keys, TEXT(","));
					if (Keys.ContainsByPredicate([&](const FString& K) { return FString(SAV::Views[State->Index].Place).Contains(K); })) break;
					++State->Index;
				}
				if (State->Index >= SAV::ViewCount) Finish(true, TEXT("complete"));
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
		if (State->Index == 0 && State->Phase == SAV::EPhase::Place && !State->Only.IsEmpty())
		{
			TArray<FString> Keys; State->Only.ParseIntoArray(Keys, TEXT(","));
			while (State->Index < SAV::ViewCount && !Keys.ContainsByPredicate([&](const FString& K) { return FString(SAV::Views[State->Index].Place).Contains(K); })) ++State->Index;
			if (State->Index >= SAV::ViewCount) { Finish(false, TEXT("no view matches -S47AtmosViewsOnly=")); return; }
		}
		const SAV::FView& V = SAV::Views[State->Index];
		const bool bCab = V.Kind == SAV::EKind::Cab;
		const double Want = SAV::ClockOf(V.Hour);
		if (!State->bHadCinematic) { State->bPrevCinematic = M->Story->IsCinematic(); State->bHadCinematic = true; }

		if (State->Phase == SAV::EPhase::Place)
		{
			// one tick: area, clock and camera; nothing is shot in it
			State->bSample = false;
			const bool bAreaChanged = State->LastArea != V.Area || M->World->Area != V.Area, bClockChanged = State->LastHour != V.Hour;
			const bool bF5 = FString(V.Place).StartsWith(TEXT("f5-")) || FString(V.Place).StartsWith(TEXT("f6-")); // (FOG5: as an f4-1g view, the start distance left to the game's hold)
			SAV::bF4Mode = bF5 || FString(V.Place).StartsWith(TEXT("f4-")); SAV::bF4Game = bF5 || FString(V.Place).StartsWith(TEXT("f4-1g"));
			if (!State->bGridRead) { State->bGridRead = true; State->Was.Grid = SAV::GetCv(TEXT("r.VolumetricFog.GridPixelSize"), 8); State->Was.GridZ = SAV::GetCv(TEXT("r.VolumetricFog.GridSizeZ"), 96); State->Was.Depth = SAV::GetCv(TEXT("r.VolumetricFog.DepthDistributionScale"), 32); UE_LOG(LogS47AtmosViews, Display, TEXT("S47: atmos fog4 tier grid %.0f/%.0f depth %.0f"), State->Was.Grid, State->Was.GridZ, State->Was.Depth); }
			SAV::bPocketMode = FString(V.Place).StartsWith(TEXT("pk-")) || SAV::bF4Mode;
			SAV::bHeroMode = FString(V.Place).StartsWith(TEXT("hero-"));
			SAV::bHeroInside = FString(V.Place).StartsWith(TEXT("hero-in-"));
			SAV::Switch(false, State->Was, false, V.OnCmd, SAV::Tubes(V));
			M->Story->SetCinematic(!V.bLamp); // (a cinematic puts the flashlight out: S47Night::FlashlightStep)
			if (V.Kind != SAV::EKind::Air) SAV::AirOff(M);
			if (M->World->bDriving && !bCab) M->World->StopDriving();
			if (bAreaChanged && !M->World->bDriving) M->World->Enter(V.Area);
			if (!bCab)
			{
				double X = V.X, Z = V.Z, Yaw = V.Yaw, Pitch = V.Pitch;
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
				if (V.Kind == SAV::EKind::Air && M->Web->GetWorld())
				{
					// (UE: x east, y south; a camera's yaw -90 looks north, so straight down has north at the top of the picture)
					const FVector At = S47Three::ToUE(X, M->Player->FloorY + V.TY, Z);
					const FRotator Rot = V.Pitch == 0 ? FRotator(-89.9, -90, 0) : FRotator(FMath::RadiansToDegrees(V.Pitch), -90 - FMath::RadiansToDegrees(V.Yaw), 0);
					if (!SAV::AirCam.IsValid()) SAV::AirCam = M->Web->GetWorld()->SpawnActor<ACameraActor>(At, Rot);
					if (SAV::AirCam.IsValid())
					{
						SAV::AirCam->SetActorLocationAndRotation(At, Rot);
						SAV::AirCam->GetCameraComponent()->SetFieldOfView(V.TX > 0 ? float(V.TX) : 70.f);
						SAV::AirCam->GetCameraComponent()->bConstrainAspectRatio = false;
						if (APlayerController* PC = M->Web->GetWorld()->GetFirstPlayerController()) PC->SetViewTarget(SAV::AirCam.Get());
					}
					UE_LOG(LogS47AtmosViews, Display, TEXT("S47: atmos air camera %s at %.0f, %.0f, %.0f m over floor %.1f"), V.Place, X, Z, V.TY, M->Player->FloorY);
				}
				if (M->Night && M->Night->Flashlight)
				{
					M->Night->Flashlight->bHave = true;
					if (M->Night->Flashlight->bOn != V.bLamp) M->Night->Flashlight->Toggle();
				}
			}
			else { State->bCabAsked = false; State->bCabReady = false; }
			if (FS47FreeformSession* Ses = M->IsFreeform() ? M->Freeform.Get() : nullptr) { SAV::Hold(M, true); SAV::AdvanceTo(*Ses, V.Hour); State->HeldClock = Ses->Clock(); }
			else { M->Story->SetClock(Want); M->Story->SetPaused(true); }
			State->LastArea = V.Area; State->LastHour = V.Hour;
			State->Hold = bAreaChanged || bClockChanged ? 5.0 : 2.5;
			State->Since = Now; State->SinceFrame = GFrameCounter; State->Restarts = 0;
			State->Phase = SAV::EPhase::Settle;
			UE_LOG(LogS47AtmosViews, Display, TEXT("S47: atmos view %02d %s area=%s placed, clock %s"), State->Index + 1, V.Place, V.Area, *M->Story->ClockText());
			return;
		}
		if (bCab)
		{
			// S47GraphicsReview's cab: Roam schedules the real cab entry on Story::After(0.4), so the story runs until the cab is
			// entered; then the clock is set again and held, and the settling starts from there
			if (!M->World->bDriving)
			{
				if (!State->bCabAsked) { M->World->PlaceTruck(TEXT("saro")); M->World->Roam(TEXT("saro")); State->bCabAsked = true; State->Since = Now; }
				if (M->IsFreeform()) SAV::Hold(M, false); else M->Story->SetPaused(false);
				// (ATMOS2: a cab that will not come is that view skipped, not the tour)
				if (Now - State->Since > 20) { UE_LOG(LogS47AtmosViews, Warning, TEXT("S47: atmos view %s skipped: the cab was not entered within 20 seconds"), V.Place); ++State->Index; State->Phase = SAV::EPhase::Place; if (State->Index >= SAV::ViewCount) Finish(true, TEXT("complete")); }
				return;
			}
			M->World->HoldTruck(1);
			if (FS47Truck* Truck = M->World->CabTruck()) { Truck->SetLightLevel(1); Truck->SetHeadlights(true); }
			if (!State->bCabReady)
			{
				State->bCabReady = true;
				if (FS47FreeformSession* Ses = M->IsFreeform() ? M->Freeform.Get() : nullptr) { SAV::Hold(M, true); SAV::AdvanceTo(*Ses, V.Hour); State->HeldClock = Ses->Clock(); }
				else { M->Story->SetClock(Want); M->Story->SetPaused(true); }
				State->Since = Now; State->SinceFrame = GFrameCounter;
				return;
			}
		}
		// the clock held: a drift (something else setting it) puts it back and starts the settling again, never in a shot's tick
		FS47FreeformSession* const Held = M->IsFreeform() ? M->Freeform.Get() : nullptr;
		if (Held ? FMath::Abs(Held->Clock() - State->HeldClock) > 1 : FMath::Abs(M->Story->Clock() - Want) > 0.5)
		{
			if (++State->Restarts > 3) { Finish(false, TEXT("something keeps moving the clock (a panel, the director camera?)")); return; }
			if (Held) { SAV::Hold(M, true); State->HeldClock = Held->Clock(); } else { M->Story->SetClock(Want); M->Story->SetPaused(true); }
			State->Phase = SAV::EPhase::Settle; State->Since = Now; State->SinceFrame = GFrameCounter;
			return;
		}
		if (State->Phase == SAV::EPhase::Settle)
		{
			if (Now - State->Since < State->Hold || GFrameCounter - State->SinceFrame < SAV::SettleFrames) return;
			State->Phase = SAV::EPhase::Off; State->Since = Now; State->SinceFrame = GFrameCounter; State->Gpu.Reset(); State->Frame.Reset(); State->bSample = false; SAV::Switch(false, State->Was, false, V.OnCmd, SAV::Tubes(V));
			return;
		}
		// Off / On: the switch drawn for 30 frames and two seconds (temporal AA, exposure and the fog's history settled), then the
		// picture; the GPU's frame time is averaged over the second half
		State->bSample = Now - State->Since > SAV::SettleSecs * .5;
		// (FOG6: a mood view changes the room's whole light, two seconds of fade and Lumen after it: six seconds instead of three)
		const bool bMoodView = SAV::bHeroMode || FString(V.Place).StartsWith(TEXT("f6-")) || FString(V.Place).Contains(TEXT("mood"));
		if (Now - State->Since < SAV::SettleSecs * (bMoodView ? 2. : 1.) || GFrameCounter - State->SinceFrame < uint64(SAV::SettleFrames)) return;
		const bool bOn = State->Phase == SAV::EPhase::On;
#if WITH_EDITOR
		if (FParse::Param(FCommandLine::Get(), TEXT("S47ExteriorAudit")) && FString(V.Place).StartsWith(TEXT("hero-shell-dusk-")))
			S47WallProbe(Web, V.Place, bOn);
		if (FParse::Param(FCommandLine::Get(), TEXT("S47SiteSignAudit")) && FString(V.Place) == TEXT("hero-shell-dusk-west"))
			S47SiteSignProbe(Web, M, bOn);
#endif
		const FString Name = FString::Printf(TEXT("%02d-%s-%s-%s.png"), State->Index + 1, V.Place, *SAV::HourText(V.Hour), bOn ? TEXT("on") : TEXT("off"));
		const FString File = State->Dir / Name;
		IFileManager::Get().MakeDirectory(*State->Dir, true);
		if (IFileManager::Get().FileExists(*File)) { Finish(false, TEXT("refusing to overwrite a picture (give a new -S47AtmosDir=)")); return; }
		if (M->UI) M->UI->ClearToasts();
		FScreenshotRequest::RequestScreenshot(File, true, false);
		float Strongest = 0.f;
		UE_LOG(LogS47AtmosViews, Display, TEXT("S47: atmos picture %s place=%s area=%s clock=%s %s gpu=%.2f ms p95 %.2f frame p95 %.2f ms (%d frames) haze=%.2f heat=%.2f stretch=%.0f eye=%.2f,%.2f,%.2f yaw=%.3f pitch=%.3f%s pockets=%d (%.2f)"),
			*Name, V.Place, V.Area, *(Held ? FString::Printf(TEXT("%02d:%02d (Freeform)"), int32(FMath::Fmod(Held->Clock(), 86400.) / 3600), int32(FMath::Fmod(Held->Clock(), 3600.) / 60)) : M->Story->ClockText()), bOn ? TEXT("ON") : TEXT("OFF"), SAV::Mean(State->Gpu), SAV::P95(State->Gpu), SAV::P95(State->Frame), State->Gpu.Num(),
			S47Atmos::NightHazeNow(), S47Atmos::HeatHazeNow(), S47Atmos::DuskStretchMinutes(),
			M->Player->Pos.X, M->Player->FloorY + M->Player->Eye, M->Player->Pos.Z, M->Player->Yaw, M->Player->Pitch, bCab ? TEXT(" (cab camera)") : TEXT(""), S47Atmos::PocketsShown(&Strongest), Strongest);
		UE_LOG(LogS47AtmosViews, Display, TEXT("S47: atmos fog4 %s start=%.0f depth=%.0f grid=%.0f/%.0f reach=%.0f labhaze=%.0f beam=%.0f beamscatter=%.2f tubescatter=%.2f pockets=%.0f only=%s"), *Name,
			SAV::GetCv(TEXT("r.LocalFogVolume.GlobalStartDistance"), -1), SAV::GetCv(TEXT("r.VolumetricFog.DepthDistributionScale"), -1), SAV::GetCv(TEXT("r.VolumetricFog.GridPixelSize"), -1), SAV::GetCv(TEXT("r.VolumetricFog.GridSizeZ"), -1),
			SAV::GetCv(TEXT("s47.fog.CalicheVolReach"), -1), SAV::GetCv(TEXT("s47.eastwing.LabHaze"), -1), SAV::GetCv(TEXT("s47.eastwing.Beam"), -1), SAV::GetCv(TEXT("s47.eastwing.BeamScatter"), -1), SAV::GetCv(TEXT("s47.eastwing.TubeScatter"), -1),
			SAV::GetCv(TEXT("s47.nighthaze.Pockets"), -1), IConsoleManager::Get().FindConsoleVariable(TEXT("s47.nighthaze.PocketOnly")) ? *IConsoleManager::Get().FindConsoleVariable(TEXT("s47.nighthaze.PocketOnly"))->GetString() : TEXT("?"));
		// FOG5: the lab's beam and pocket as they really are at this picture (not as the CVars ask), and the fog's own numbers
		if (FString(V.Place).StartsWith(TEXT("f5-")) || FString(V.Place).StartsWith(TEXT("f6-")) || FString(V.Place).StartsWith(TEXT("f4-1")))
		{
			const FVector EyeUE = S47Three::ToUE(FVector(M->Player->Pos.X, M->Player->FloorY + M->Player->Eye, M->Player->Pos.Z));
			UE_LOG(LogS47AtmosViews, Display, TEXT("S47: atmos fog5 %s %s"), *Name, M->EastWing ? *M->EastWing->LabFogState(EyeUE) : TEXT("no east wing"));
			FString FogText(TEXT("no height fog"));
			for (TObjectIterator<UExponentialHeightFogComponent> It; It; ++It)
				if (It->GetWorld() == Web->GetWorld() && !It->IsTemplate() && It->IsVisible())
					FogText = FString::Printf(TEXT("heightfog volumetric=%d distance=%.0f cm start=%.0f cm scatterdist=%.2f extinctionscale=%.2f density=%.5f"), It->bEnableVolumetricFog ? 1 : 0, It->VolumetricFogDistance, It->VolumetricFogStartDistance, It->VolumetricFogScatteringDistribution, It->VolumetricFogExtinctionScale, It->FogDensity);
			UE_LOG(LogS47AtmosViews, Display, TEXT("S47: atmos fog5cv %s lfv.start=%.0f lfv.intovol=%.0f lfv.maxdensity=%.4f r.VolumetricFog=%.0f grid=%.0f/%.0f depthscale=%.0f | %s | cv labhaze=%.0f labstart=%.0f labradial=%.2f labheight=%.2f beam=%.0f beamcd=%.0f labmood=%.0f tubes=%.2f/%.2f moodcd=%.0f moodcone=%.0f"), *Name,
				SAV::GetCv(TEXT("r.LocalFogVolume.GlobalStartDistance"), -1), SAV::GetCv(TEXT("r.LocalFogVolume.RenderIntoVolumetricFog"), -1), SAV::GetCv(TEXT("r.LocalFogVolume.MaxDensityIntoVolumetricFog"), -1), SAV::GetCv(TEXT("r.VolumetricFog"), -1),
				SAV::GetCv(TEXT("r.VolumetricFog.GridPixelSize"), -1), SAV::GetCv(TEXT("r.VolumetricFog.GridSizeZ"), -1), SAV::GetCv(TEXT("r.VolumetricFog.DepthDistributionScale"), -1), *FogText,
				SAV::GetCv(TEXT("s47.eastwing.LabHaze"), -9), SAV::GetCv(TEXT("s47.eastwing.LabStart"), -1), SAV::GetCv(TEXT("s47.eastwing.LabRadial"), -1), SAV::GetCv(TEXT("s47.eastwing.LabHeight"), -1), SAV::GetCv(TEXT("s47.eastwing.Beam"), -1), SAV::GetCv(TEXT("s47.eastwing.BeamCd"), -1),
				SAV::GetCv(TEXT("s47.eastwing.LabMood"), -1), SAV::GetCv(TEXT("s47.eastwing.LabMoodTubeA"), -1), SAV::GetCv(TEXT("s47.eastwing.LabMoodTubeB"), -1), SAV::GetCv(TEXT("s47.eastwing.LabMoodCd"), -1), SAV::GetCv(TEXT("s47.eastwing.LabMoodCone"), -1));
		}
		State->Pending = File; State->RequestedAt = Now; State->bSample = false;
		// ATMOS2: what lights the haze here: every lit light within 120 m, with its scattering now (and what the beam pass took from it)
		if (V.Hour >= 19 || V.Hour < 6) S47Atmos::LogLights(Web->GetWorld(), S47Three::ToUE(FVector(M->Player->Pos.X, M->Player->FloorY + M->Player->Eye, M->Player->Pos.Z)), 120.f, Name);
		State->Phase = bOn ? SAV::EPhase::OnShot : SAV::EPhase::OffShot;
	}, .1f, true);
}
