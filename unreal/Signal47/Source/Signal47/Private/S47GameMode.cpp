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

bool S47TestBorrowedLayers(UWorld* World);

void AS47GameMode::StartPlay()
{
	if (!bLayerReuseTest) { Super::StartPlay(); return; }

	// Standalone editor game only. No Web, Story, actor BeginPlay or return to normal play.
	UWorld* W = GetWorld();
	FString Dir = FPaths::ProjectUserDir();
	FPaths::NormalizeDirectoryName(Dir);
	const bool bIsolated = FParse::Param(FCommandLine::Get(), TEXT("unattended"))
		&& Dir.StartsWith(TEXT("/tmp/s47-reuse-"), ESearchCase::CaseSensitive)
		&& FPaths::GetPath(Dir) == TEXT("/tmp") && W->GetNetMode() == NM_Standalone
		&& W->GetOutermost()->GetName() == TEXT("/Game/Signal47/Maps/CalicheCounty_Main")
		&& !W->HasBegunPlay() && !TActorIterator<AS47Web>(W) && !TActorIterator<AS47Story>(W);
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
		&& FParse::Param(FCommandLine::Get(), TEXT("S47LayerReuseTest")))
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
