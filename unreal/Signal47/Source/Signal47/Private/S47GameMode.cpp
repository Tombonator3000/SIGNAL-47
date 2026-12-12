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
#include "Components/DecalComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/ScopeExit.h"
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

// Only the isolated two-Web test. No player or Hero tick is involved.
struct FS47ArrivalReuse
{
	struct FPart
	{
		FName Key;
		TWeakObjectPtr<AActor> Actor;
		TWeakObjectPtr<UDecalComponent> Decal;
	};
	TArray<FPart> Parts;
	TWeakObjectPtr<ULevel> Saro;
	TWeakObjectPtr<UMaterialInterface> Base;
	TWeakObjectPtr<UDecalComponent> Changed;
	TWeakObjectPtr<UMaterialInstanceDynamic> Override;

	bool Original() const
	{
		if (!Saro.IsValid() || !Base.IsValid() || Parts.Num() != 39) return false;
		for (const FPart& P : Parts)
		{
			auto* D = P.Decal.Get();
			auto* A = P.Actor.Get();
			if (!D || !A || A->GetLevel() != Saro.Get() || !Saro->Actors.Contains(A) || A->GetRootComponent() != D || D->GetOwner() != A || !A->ActorHasTag(P.Key)
				|| !A->IsHidden() || !D->IsRegistered() || !D->GetVisibleFlag() || D->bHiddenInGame
				|| D->GetDecalMaterial() != Base.Get()) return false;
		}
		return true;
	}

	bool Borrow(AS47Web* Web, int32 Round)
	{
		auto* Layer = Web->SaroLayer.Get();
		auto* Level = Layer ? Layer->Get() : nullptr;
		if (!Level || Level->GetOutermost()->GetName() != TEXT("/Game/Signal47/Maps/SARO_Observatory")) return false;
		if (Round == 1)
		{
			Saro = Level;
			Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Signal47/Look/M_SaroHero_GroundDecal.M_SaroHero_GroundDecal"));
			for (AActor* A : Level->Actors) if (IsValid(A))
				for (FName Tag : A->Tags) if (Tag.ToString().StartsWith(TEXT("S47SaroDecal.Arrival")))
					Parts.Add(FPart{Tag, A, Cast<UDecalComponent>(A->GetRootComponent())});
		}
		if (Level != Saro.Get() || !Original()) return false;
		auto* Pale = UMaterialInstanceDynamic::Create(Base.Get(), Web);
		auto* Ledge = UMaterialInstanceDynamic::Create(Base.Get(), Web);
		if (!Pale || !Ledge || Pale == Ledge || Pale->Parent.Get() != Base.Get() || Ledge->Parent.Get() != Base.Get()) return false;
		for (int32 I = 0; I < 39; ++I)
		{
			const FName Key(*FString::Printf(TEXT("S47SaroDecal.Arrival%s_%03d"), I < 37 ? TEXT("Pale") : TEXT("Ledge"), I < 37 ? I : I - 37));
			const FPart* P = Parts.FindByPredicate([Key](const FPart& Part) { return Part.Key == Key; });
			if (!P || !Layer->Borrows(P->Actor.Get())) return false;
			auto* Shared = I < 37 ? Pale : Ledge;
			UMaterialInstanceDynamic* Bound = nullptr;
			auto* D = Layer->ClaimDecal(Key, Base.Get(), Bound, Shared);
			if (!D || D != P->Decal.Get() || Bound != Shared || D->GetDecalMaterial() != Shared
				|| D->GetOwner()->IsHidden() || !D->IsVisible() || !Layer->SetDecalVisible(D, false) || D->GetVisibleFlag()) return false;
		}
		if (Round == 2)
		{
			// One later writer wins, both now and through EndPlay. Leave the component
			// visible as it was originally, since our lease no longer owns its flags.
			const FPart& P = Parts[0];
			auto* D = P.Decal.Get();
			if (!Layer->SetDecalVisible(D, true) || !D->IsVisible()) return false;
			Changed = D;
			Override = UMaterialInstanceDynamic::Create(Base.Get(), D);
			if (!Override.IsValid()) return false;
			D->SetDecalMaterial(Override.Get());
			UMaterialInstanceDynamic* Bound = nullptr;
			auto* Replacement = P.Key.ToString().Contains(TEXT("ArrivalPale_")) ? Ledge : Pale;
			if (Layer->ClaimDecal(P.Key, Base.Get(), Bound, Replacement) || Bound || !Layer->SetDecalVisible(D, false)
				|| !D->GetVisibleFlag() || D->GetDecalMaterial() != Override.Get()) return false;
		}
		return true;
	}

	bool UndoOverride()
	{
		auto* D = Changed.Get();
		if (!D || !Override.IsValid() || !Base.IsValid() || D->GetDecalMaterial() != Override.Get()) return false;
		const bool bVisible = D->GetVisibleFlag();
		D->SetDecalMaterial(Base.Get());
		Changed.Reset();
		return bVisible;
	}
};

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
	const bool bArrival = FParse::Param(FCommandLine::Get(), TEXT("S47ArrivalDecalAudit"));
	FS47ArrivalReuse Arrival;
	ON_SCOPE_EXIT { if (Arrival.Changed.IsValid()) Arrival.UndoOverride(); };
	for (int32 Round = 1; Round <= 2; ++Round)
	{
		UE_LOG(LogTemp, Display, TEXT("S47 Web reuse round %d"), Round);
		AS47Web* Web = W->SpawnActor<AS47Web>();
		if (!IsValid(Web) || !Web->HasActorBegunPlay() || !Web->IsLoaded() || !Web->HasBakedTerrainRoads()
			|| !Web->HasBakedOutposts() || !S47CheckOwners(W, 1, 0) || !SameLevels()
			|| W->GetStreamingLevels().Num() != 8 || FixtureLights() != 18) return false;
		const bool bClaimed = !bArrival || Arrival.Borrow(Web, Round);
		if (!Web->Destroy()) return false;
		FS47WorldLayer::FlushRetired(W);
		W->FlushLevelStreaming(EFlushLevelStreamingType::Full);
		if (bArrival)
		{
			if (!bClaimed || (Round == 2 && !Arrival.UndoOverride()) || !Arrival.Original()) return false;
			UE_LOG(LogTemp, Display, TEXT("S47 Web reuse arrival round %d: claimed 39/39 hidden 39/39 shared 37+2 restored %d override %d original 39/39"),
				Round, Round == 1 ? 39 : 38, Round == 2 ? 1 : 0);
		}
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
