#include "S47GameMode.h"
#include "S47HUD.h"
#include "S47Web.h"
#include "S47Story.h"
#include "S47Walker.h"
#include "Engine/World.h"
#include "S47Startup.h"
#include "S47CountyMap.h"
#include "Engine/Level.h"
#include "Engine/TargetPoint.h"
#include "Components/SceneComponent.h"
#include "Misc/MessageDialog.h"
#if WITH_EDITOR
#include "Editor.h"
#include "Misc/CommandLine.h"

static bool S47CheckOwners(UWorld* W, int32 WantedWeb, int32 WantedStory)
{
	int32 Web = 0, Story = 0;
	TSet<ULevel*> Loaded;
	Loaded.Add(W->PersistentLevel);
	for (ULevel* L : W->GetLevels()) if (IsValid(L)) Loaded.Add(L);
	for (ULevelStreaming* S : W->GetStreamingLevels())
		if (IsValid(S) && IsValid(S->GetLoadedLevel())) Loaded.Add(S->GetLoadedLevel());
	for (ULevel* L : Loaded)
		for (AActor* A : L->Actors)
		{
			if (!IsValid(A)) continue;
			if (A->IsA<AS47Web>()) ++Web;
			else if (A->IsA<AS47Story>()) ++Story;
			else continue;
			if (L != W->PersistentLevel || A->GetLevel() != L || A->GetWorld() != W) return false;
		}
	UE_LOG(LogTemp, Display, TEXT("S47 world owners web=%d story=%d"), Web, Story);
	return Web == WantedWeb && Story == WantedStory;
}

void AS47GameMode::StartPlay()
{
	Super::StartPlay();
	if (FParse::Param(FCommandLine::Get(), TEXT("S47OwnerAudit")) && !S47CheckOwners(GetWorld(), 1, 1))
	{
		UE_LOG(LogTemp, Error, TEXT("S47 world ownership mismatch"));
		FPlatformMisc::RequestExitWithStatus(false, 1);
	}
}
#endif

AS47GameMode::AS47GameMode()
{
	HUDClass = AS47HUD::StaticClass();
	DefaultPawnClass = AS47Walker::StaticClass();
}

namespace
{
	// Establish the gameplay frame once, before Web, the pawn or station systems
	// exist. Keep the authored package transforms and all station-local checks.
	bool PrepareCountyWorld(UWorld* World)
	{
		if (!World->IsGameWorld() || World->HasBegunPlay() || !World->PersistentLevel) return false;
		if (!S47CountyMap::FindLayer(World, S47CountyMap::Saro)
			|| !S47CountyMap::FindLayer(World, S47CountyMap::Art)
			|| !S47CountyMap::FindLayer(World, S47CountyMap::Fuel)
			|| !S47CountyMap::FindLayer(World, S47CountyMap::Radio)) return false;

		ATargetPoint* Pivot = nullptr;
		TArray<AActor*> Preview;
		for (AActor* Actor : World->PersistentLevel->Actors)
		{
			if (!IsValid(Actor)) continue;
			if (Actor->ActorHasTag(TEXT("Caliche6B.Plot_saro")))
			{
				if (Pivot || !Actor->IsA<ATargetPoint>()) return false;
				Pivot = CastChecked<ATargetPoint>(Actor);
			}
			// The gameplay clock and FS47Sky own these roles at runtime.
			if (Actor->ActorHasTag(TEXT("S47Pilot.Pilot.Sun")) || Actor->ActorHasTag(TEXT("S47Pilot.Pilot.Sky"))
				|| Actor->ActorHasTag(TEXT("S47Pilot.Pilot.Sky.Light"))) Preview.Add(Actor);
		}
		if (!Pivot || !Pivot->GetRootComponent() || !Pivot->GetActorTransform().IsValid()
			|| !Pivot->GetActorQuat().Equals(FQuat::Identity, .0001)
			|| !Pivot->GetActorScale3D().Equals(FVector::OneVector, .0001)) return false;
		if (!S47CountyMap::RebaseOrigin(World, nullptr, S47CountyMap::Saro)
			|| !Pivot->GetActorLocation().IsNearlyZero(.00001)) return false;
		for (AActor* Actor : Preview)
		{
			Actor->SetActorHiddenInGame(true);
			if (USceneComponent* Root = Actor->GetRootComponent()) Root->SetVisibility(false, true);
		}
		UE_LOG(LogTemp, Display, TEXT("S47 County: gameplay origin %s, preview lights/sky hidden %d"), *World->OriginLocation.ToString(), Preview.Num());
		return true;
	}
}

void AS47GameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	if (S47CountyMap::IsCountyE(GetWorld()) && !PrepareCountyWorld(GetWorld()))
	{
		ErrorMessage = TEXT("Caliche County could not load the SARO frame or its required map layers.");
		UE_LOG(LogTemp, Error, TEXT("S47 County: %s"), *ErrorMessage);
		DefaultPawnClass = nullptr;
		if (!FApp::IsUnattended() && !IsRunningCommandlet())
			FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(ErrorMessage));
#if WITH_EDITOR
		if (GIsEditor)
		{
			if (GEditor && GetWorld()->WorldType == EWorldType::PIE) GEditor->RequestEndPlayMap();
			return;
		}
#endif
		FPlatformMisc::RequestExitWithStatus(false, 1);
		return;
	}
	S47Startup::Begin(GetWorld());
	// The station is built before the player is spawned, so there is a floor to stand on.
	GetWorld()->SpawnActor<AS47Web>();
	GetWorld()->SpawnActor<AS47Story>();
}
