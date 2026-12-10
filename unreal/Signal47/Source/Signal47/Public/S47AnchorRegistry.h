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

	static FS47AnchorRegistry& Get();

	void Reset();
	void RegisterBuiltinDefaults();

	/**
	 * Rescans World (if non-null) for actors tagged with `S47Anchor.*` and loads
	 * marks from OptionalMarksJsonPath (or S47DirectorMarks::Path() when empty),
	 * then rebuilds merged entries over registered defaults.
	 * Returns the number of live actor anchors found.
	 */
	int32 RefreshFromWorld(UWorld* World, const FString& OptionalMarksJsonPath = FString());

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
	void RebuildResolved();

	TMap<FString, FS47AnchorEntry> DefaultDefs;
	TMap<FString, FS47AnchorEntry> MarksEntries;
	TMap<FString, FS47AnchorEntry> LiveEntries;
	TArray<FS47AnchorEntry> ResolvedEntries;
	TMap<FString, int32> ResolvedIndex;
};

SIGNAL47_API bool S47AnchorRegistrySelfTest(TArray<FString>& Lines);
