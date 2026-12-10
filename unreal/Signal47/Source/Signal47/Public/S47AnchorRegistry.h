#pragma once

#include "CoreMinimal.h"

class AActor;
class UWorld;

namespace S47AnchorRegistry
{
	enum class ESource : uint8
	{
		LiveActor,
		MarksJson,
		DefaultDef
	};

	SIGNAL47_API const TCHAR* SourceName(ESource Source);
	SIGNAL47_API bool IsValidArea(FName Area);
	SIGNAL47_API bool IsValidKind(FName Kind);
}

/**
 * Pure C++ descriptor for a resolved anchor entry across LiveActor (.umap),
 * Saved/Director/marks.json, and hardcoded C++ anchor definitions.
 */
struct SIGNAL47_API FS47AnchorEntry
{
	FName Area = NAME_None;       // saro | farm | road | town | land
	FName Kind = NAME_None;       // seat | stage | lure
	FName Id = NAME_None;         // stable lowercase id

	FVector WorldUE = FVector::ZeroVector;      // UE world coordinates (cm)
	FVector PosThree = FVector::ZeroVector;     // Three-space scene coordinates (m, Y up)
	FVector AreaPosThree = FVector::ZeroVector; // Area-frame coordinates (saro scene m or road-local m)
	bool bHasWorldUE = false;
	bool bHasPosThree = false;
	bool bHasAreaPosThree = false;

	double YawDeg = 0.0;
	double RadiusM = 0.0;
	FName LookAtId = NAME_None;
	FName GroupName = NAME_None;

	S47AnchorRegistry::ESource Source = S47AnchorRegistry::ESource::DefaultDef;
	TWeakObjectPtr<AActor> Actor;
};

/**
 * Central anchor registry enforcing strict lookup priority:
 *   1) Live .umap Actor (highest)
 *   2) Saved/Director/marks.json
 *   3) Hardcoded C++ Defs[] (S47SaroAnchors, S47FarmAnchors, S47RoadAnchors, S47TownAnchors)
 */
class SIGNAL47_API FS47AnchorRegistry
{
public:
	FS47AnchorRegistry();
	~FS47AnchorRegistry();

	static FS47AnchorRegistry& Get();

	/** Clears live/marks/cache state and restores built-in C++ default anchors. */
	void Reset();
	/** Clears live/marks/cache state while preserving all registered default anchors. */
	void ResetSession();
	/** Clears all entries including defaults (primarily for isolated unit tests). */
	void ClearAll();
	void RegisterBuiltinDefaults();

	/** Marks live world anchor cache dirty so the next RefreshIfNeeded rescans World. */
	void MarkDirty();
	/** Clears live actor entries when World matches the cached world (or unconditionally when World is null). */
	void ClearLiveWorld(UWorld* World = nullptr);

	/**
	 * Forces a full refresh of World (if non-null) and marks.json (OptionalMarksJsonPath or S47DirectorMarks::Path()).
	 * Returns the number of live actor anchors found.
	 */
	int32 RefreshFromWorld(UWorld* World, const FString& OptionalMarksJsonPath = FString());

	/**
	 * Lightweight refresh for AS47Web::Enter / level events: skips disk I/O and TActorIterator
	 * when marks file timestamp and visible ULevel signature have not changed.
	 */
	int32 RefreshIfNeeded(UWorld* World, const FString& OptionalMarksJsonPath = FString());

	/** Binds FWorldDelegates (LevelAddedToWorld / LevelRemovedFromWorld / OnWorldCleanup) for World. */
	void AttachWorldHooks(UWorld* World);
	/** Unbinds FWorldDelegates when World matches the hooked world (or unconditionally when World is null). */
	void DetachWorldHooks(UWorld* World = nullptr);

	void RegisterFallbackDef(const FS47AnchorEntry& Def);
	void RegisterLiveEntry(const FS47AnchorEntry& Entry);

	const FS47AnchorEntry* Find(FName Area, FName Kind, FName Id) const;
	TArray<FS47AnchorEntry> List(FName Area = NAME_None, FName Kind = NAME_None) const;

	bool HasLiveAnchors(FName Area = NAME_None) const;
	int32 LiveCount() const;

	static bool ParseTagSet(const TArray<FName>& Tags, FS47AnchorEntry& OutParsed);

	static FVector ThreeToWorldUE(const FVector& PosThree);
	static FVector WorldUEToThree(const FVector& WorldUE);
	static FVector AreaToSceneThree(FName Area, FName Id, const FVector& AreaPosThree);
	static FVector SceneThreeToArea(FName Area, FName Id, const FVector& PosThree);

	static bool SelfTest(TArray<FString>& Lines);

private:
	static FString MakeKey(FName Area, FName Kind, FName Id);
	static FS47AnchorEntry NormalizeEntry(const FS47AnchorEntry& InEntry, S47AnchorRegistry::ESource ForcedSource);
	static void ComputeWorldLevelsSignature(UWorld* World, int32& OutVisibleCount, uint64& OutHash);

	void LoadMarksFromPath(const FString& MarksPath);
	void ScanWorldActors(UWorld* World);
	void RebuildResolved();

	TMap<FString, FS47AnchorEntry> DefaultDefs;
	TMap<FString, FS47AnchorEntry> MarksEntries;
	TMap<FString, FS47AnchorEntry> LiveEntries;
	TArray<FS47AnchorEntry> ResolvedEntries;
	TMap<FString, int32> ResolvedIndex;

	TWeakObjectPtr<UWorld> CachedWorld;
	int32 CachedVisibleLevelCount = -1;
	uint64 CachedLevelsHash = 0;
	bool bLiveDirty = true;

	bool bMarksLoaded = false;
	FString CachedMarksPath;
	FDateTime CachedMarksMtime = FDateTime::MinValue();

	TWeakObjectPtr<UWorld> HookedWorld;
	FDelegateHandle LevelAddedHandle;
	FDelegateHandle LevelRemovedHandle;
	FDelegateHandle WorldCleanupHandle;
};

SIGNAL47_API bool S47AnchorRegistrySelfTest(TArray<FString>& Lines);
