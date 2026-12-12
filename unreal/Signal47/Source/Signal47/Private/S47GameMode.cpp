#include "S47GameMode.h"
#include "S47HUD.h"
#include "S47Web.h"
#include "S47Story.h"
#include "S47Walker.h"
#include "Engine/World.h"
#include "S47Startup.h"
#if WITH_EDITOR
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"

#include "Engine/LevelStreaming.h"
#include "Engine/Level.h"
#include "Components/RectLightComponent.h"
#include "S47WorldLayer.h"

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

// Real Web BeginPlay/EndPlay in the same game world, before HUD timers or a player session.
// Keep all five authored streams and their original level objects. Only projections may come and go.
static bool S47CheckWebReuse(UWorld* W)
{
	W->FlushLevelStreaming(EFlushLevelStreamingType::Full);
	if (!W->HasBegunPlay() || W->GetStreamingLevels().Num() != 5 || !S47CheckOwners(W, 0, 0)) return false;
	TMap<ULevelStreaming*, ULevel*> Levels;
	for (ULevelStreaming* S : W->GetStreamingLevels())
	{
		if (!IsValid(S) || !IsValid(S->GetLoadedLevel())) return false;
		Levels.Add(S, S->GetLoadedLevel());
	}
	const auto SameLevels = [&]()
	{
		for (const auto& Pair : Levels)
			if (!IsValid(Pair.Key) || !W->GetStreamingLevels().Contains(Pair.Key)
				|| Pair.Key->GetIsRequestingUnloadAndRemoval() || !IsValid(Pair.Value)
				|| Pair.Key->GetLoadedLevel() != Pair.Value) return false;
		return Levels.Num() == 5;
	};
	const auto FixtureLights = [&]()
	{
		int32 Count = 0;
		for (const auto& Pair : Levels)
			for (AActor* A : Pair.Value->Actors)
				if (IsValid(A))
					for (UActorComponent* C : A->GetComponents())
						if (IsValid(C) && C->IsA<URectLightComponent>() && C->IsRegistered()
							&& C->GetName().StartsWith(TEXT("PropLit"))) ++Count;
		UE_LOG(LogTemp, Display, TEXT("S47 Web reuse mounted lamps %d"), Count);
		return Count;
	};
	if (FixtureLights() != 0) return false;
	TSet<TWeakObjectPtr<AActor>> Original;
	for (AActor* A : W->PersistentLevel->Actors) if (IsValid(A)) Original.Add(A);
	for (int32 Round = 1; Round <= 2; ++Round)
	{
		UE_LOG(LogTemp, Display, TEXT("S47 Web reuse round %d"), Round);
		AS47Web* Web = W->SpawnActor<AS47Web>();
		if (!IsValid(Web) || !Web->HasActorBegunPlay() || !Web->IsLoaded() || !Web->HasBakedTerrainRoads()
			|| !Web->HasBakedOutposts() || !S47CheckOwners(W, 1, 0) || !SameLevels()
			|| W->GetStreamingLevels().Num() != 8 || FixtureLights() != 18) return false;
		if (!Web->Destroy()) return false;
		FS47WorldLayer::FlushRetired(W);
		W->FlushLevelStreaming(EFlushLevelStreamingType::Full);
		bool Clean = true;
		for (const TWeakObjectPtr<AActor>& A : Original)
			if (!A.IsValid() || A->GetLevel() != W->PersistentLevel || !W->PersistentLevel->Actors.Contains(A.Get()))
			{
				UE_LOG(LogTemp, Error, TEXT("S47 Web reuse lost a persistent actor"));
				Clean = false;
			}
		for (AActor* A : W->PersistentLevel->Actors)
			if (IsValid(A) && !Original.Contains(A))
			{
				UE_LOG(LogTemp, Error, TEXT("S47 Web reuse orphan %s"), *A->GetPathName());
				Clean = false;
			}
		UE_LOG(LogTemp, Display, TEXT("S47 Web reuse returned %d levels"), W->GetStreamingLevels().Num());
		if (!Clean || !S47CheckOwners(W, 0, 0) || !SameLevels() || W->GetStreamingLevels().Num() != 5
			|| FixtureLights() != 0) return false;
	}
	return true;
}

bool S47TestBorrowedLayers(UWorld* World);

void AS47GameMode::StartPlay()
{
	const auto* Cmd = FCommandLine::Get();
	if (int32(FParse::Param(Cmd, TEXT("S47WebReuseTest"))) + int32(FParse::Param(Cmd, TEXT("S47LayerReuseTest")))
		+ int32(FParse::Param(Cmd, TEXT("S47OwnerAudit"))) > 1)
	{
		UE_LOG(LogTemp, Error, TEXT("S47 conflicting world reuse or owner tests"));
		FPlatformMisc::RequestExitWithStatus(false, 1);
		return;
	}
	if (!bLayerReuseTest)
	{
		Super::StartPlay();
		if (FParse::Param(FCommandLine::Get(), TEXT("S47OwnerAudit")) && !S47CheckOwners(GetWorld(), 1, 1))
		{
			UE_LOG(LogTemp, Error, TEXT("S47 world ownership mismatch"));
			FPlatformMisc::RequestExitWithStatus(false, 1);
		}
		return;
	}

	// Standalone editor game only. No Story, savegame or return to normal play.
	UWorld* W = GetWorld();
	FString Dir = FPaths::ProjectUserDir();
	FPaths::NormalizeDirectoryName(Dir);
	const bool bIsolated = FParse::Param(FCommandLine::Get(), TEXT("unattended"))
		&& Dir.StartsWith(TEXT("/tmp/s47-reuse-"), ESearchCase::CaseSensitive)
		&& FPaths::GetPath(Dir) == TEXT("/tmp") && W->GetNetMode() == NM_Standalone
		&& W->GetOutermost()->GetName() == TEXT("/Game/Signal47/Maps/CalicheCounty_Main")
		&& !W->HasBegunPlay() && !TActorIterator<AS47Web>(W) && !TActorIterator<AS47Story>(W);
	if (FParse::Param(FCommandLine::Get(), TEXT("S47WebReuseTest")))
	{
		if (bIsolated) Super::StartPlay();
		const bool bPassed = bIsolated && S47CheckWebReuse(W);
		if (bPassed) { UE_LOG(LogTemp, Display, TEXT("S47 Web reuse PASS 2x5")); }
		else UE_LOG(LogTemp, Error, TEXT("S47 Web reuse FAIL isolated=%d"), int32(bIsolated));
		FPlatformMisc::RequestExitWithStatus(false, bPassed ? 0 : 1);
		return;
	}
	const bool bOK = bIsolated && S47TestBorrowedLayers(W);
	if (bOK) { UE_LOG(LogTemp, Display, TEXT("S47 layer reuse PASS 5x2")); }
	else UE_LOG(LogTemp, Error, TEXT("S47 layer reuse FAIL isolated=%d"), int32(bIsolated));
	FPlatformMisc::RequestExitWithStatus(false, bOK ? 0 : 1);
}
#endif

AS47GameMode::AS47GameMode()
{
	HUDClass = AS47HUD::StaticClass();
	DefaultPawnClass = AS47Walker::StaticClass();
}

void AS47GameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
#if WITH_EDITOR
	if (!GIsEditor && !IsRunningCommandlet() && GetWorld()->WorldType == EWorldType::Game
		&& (FParse::Param(FCommandLine::Get(), TEXT("S47LayerReuseTest"))
			|| FParse::Param(FCommandLine::Get(), TEXT("S47WebReuseTest"))))
	{
		bLayerReuseTest = true;
		return;
	}
#endif
	S47Startup::Begin(GetWorld());
	// The station is built before the player is spawned, so there is a floor to stand on.
	GetWorld()->SpawnActor<AS47Web>();
	GetWorld()->SpawnActor<AS47Story>();
}
