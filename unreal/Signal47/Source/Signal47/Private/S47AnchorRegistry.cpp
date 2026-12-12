#include "S47AnchorRegistry.h"

#include "S47DirectorMarks.h"
#include "S47FarmAnchors.h"
#include "S47OpenLand.h"
#include "S47RoadAnchors.h"
#include "S47SaroAnchors.h"
#include "S47Three.h"
#include "S47TownAnchors.h"
#include "Engine/Level.h"
#include "Engine/LevelStreaming.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include <cstdlib>

DEFINE_LOG_CATEGORY_STATIC(LogS47AnchorRegistry, Log, All);

namespace S47AnchorRegistryLocal
{
	const FName AreaSaro(TEXT("saro"));
	const FName AreaFarm(TEXT("farm"));
	const FName AreaRoad(TEXT("road"));
	const FName AreaTown(TEXT("town"));
	const FName AreaLand(TEXT("land"));

	const FName KindSeat(TEXT("seat"));
	const FName KindStage(TEXT("stage"));
	const FName KindLure(TEXT("lure"));

	const FName IdRoom6Window(TEXT("room6_window"));

	FName NormalizeLowerName(const FString& Text)
	{
		const FString Lower = Text.TrimStartAndEnd().ToLower();
		return Lower.IsEmpty() ? NAME_None : FName(*Lower);
	}

	FName StripAreaPrefixToName(const TCHAR* FullId)
	{
		FString Str(FullId ? FullId : TEXT(""));
		int32 ColonIdx = INDEX_NONE;
		if (Str.FindChar(TEXT(':'), ColonIdx))
		{
			Str = Str.Mid(ColonIdx + 1);
		}
		return NormalizeLowerName(Str);
	}

	bool ContainsWhitespace(const FString& Str)
	{
		for (TCHAR Ch : Str)
		{
			if (FChar::IsWhitespace(Ch))
			{
				return true;
			}
		}
		return false;
	}

	bool TryParsePositiveOrZeroDouble(const FString& Str, double& OutValue)
	{
		if (Str.IsEmpty() || ContainsWhitespace(Str) || Str.StartsWith(TEXT("0x"), ESearchCase::IgnoreCase))
		{
			return false;
		}
		const FTCHARToUTF8 Utf8(*Str);
		const char* Begin = Utf8.Get();
		char* End = nullptr;
		const double Parsed = std::strtod(Begin, &End);
		if (End == Begin || End == nullptr || *End != '\0' || !FMath::IsFinite(Parsed) || Parsed < 0.0)
		{
			return false;
		}
		OutValue = Parsed;
		return true;
	}

	FString LegForArea(FName Area, FName Id, const FVector* OptionalScenePos = nullptr)
	{
		if (Area == AreaSaro)
		{
			return TEXT("saro");
		}
		if (Area == AreaFarm)
		{
			if (OptionalScenePos && OptionalScenePos->X >= 4000.0)
			{
				return TEXT("road");
			}
			return TEXT("saro");
		}
		if (Area == AreaTown && Id == IdRoom6Window)
		{
			if (OptionalScenePos && OptionalScenePos->X >= 4000.0)
			{
				return TEXT("road");
			}
			return TEXT("saro");
		}
		return TEXT("road");
	}

	double DefaultMarkSeatRadius(FName Area, FName Id)
	{
		if (Area == AreaSaro)
		{
			const FString FullId = TEXT("saro:") + Id.ToString().ToLower();
			if (const S47SaroAnchors::FDef* Def = S47SaroAnchors::Find(FullId))
			{
				return Def->bSeatIndoors ? S47SaroAnchors::MarkSeatInM : S47SaroAnchors::MarkSeatOutM;
			}
			return S47SaroAnchors::MarkSeatOutM;
		}
		if (Area == AreaFarm)
		{
			return 25.0;
		}
		if (Area == AreaRoad)
		{
			const FString FullId = TEXT("road:") + Id.ToString().ToLower();
			if (const S47RoadAnchors::FDef* Def = S47RoadAnchors::Find(FullId))
			{
				return Def->Type == S47RoadAnchors::EType::Mirror ? Def->SeatM : S47RoadAnchors::MarkSeatM;
			}
			return S47RoadAnchors::MarkSeatM;
		}
		if (Area == AreaTown)
		{
			const FString FullId = TEXT("town:") + Id.ToString().ToLower();
			if (const S47TownAnchors::FDef* Def = S47TownAnchors::Find(FullId))
			{
				return Def->bSeatIndoors ? S47TownAnchors::MarkSeatInM : S47TownAnchors::MarkSeatOutM;
			}
			return S47TownAnchors::MarkSeatOutM;
		}
		return 0.0;
	}

	bool ParseMarkEntry(const FS47DirectorMark& Mark, FS47AnchorEntry& OutEntry)
	{
		OutEntry = FS47AnchorEntry();
		const FString Trimmed = Mark.Note.TrimStartAndEnd();
		if (Trimmed.IsEmpty())
		{
			return false;
		}

		bool bHasAnchorId = false;
		bool bCanonical = false;

		if (Trimmed.StartsWith(TEXT("S47Anchor."), ESearchCase::IgnoreCase))
		{
			TArray<FString> Tokens;
			Trimmed.ParseIntoArrayWS(Tokens);
			TArray<FName> TagNames;
			for (const FString& Tok : Tokens)
			{
				if (Tok.StartsWith(TEXT("S47Anchor."), ESearchCase::IgnoreCase))
				{
					TagNames.Add(FName(*Tok));
				}
			}
			bHasAnchorId = FS47AnchorRegistry::ParseTagSet(TagNames, OutEntry);
			bCanonical = bHasAnchorId;
		}
		else
		{
			int32 ColonIdx = INDEX_NONE;
			if (Trimmed.FindChar(TEXT(':'), ColonIdx) && ColonIdx > 0)
			{
				const FName AreaCandidate = NormalizeLowerName(Trimmed.Left(ColonIdx));
				if (S47AnchorRegistry::IsValidArea(AreaCandidate))
				{
					int32 IdEnd = ColonIdx + 1;
					while (IdEnd < Trimmed.Len() && (FChar::IsAlnum(Trimmed[IdEnd]) || Trimmed[IdEnd] == TEXT('_')))
					{
						++IdEnd;
					}
					const FString IdStr = Trimmed.Mid(ColonIdx + 1, IdEnd - (ColonIdx + 1)).ToLower();
					if (!IdStr.IsEmpty())
					{
						OutEntry.Area = AreaCandidate;
						OutEntry.Id = FName(*IdStr);
						if (Mark.Kind == TEXT("view"))
						{
							OutEntry.Kind = KindSeat;
							bHasAnchorId = true;
						}
						else if (Mark.Kind == TEXT("place"))
						{
							OutEntry.Kind = KindStage;
							bHasAnchorId = true;
						}
					}
				}
			}
		}

		if (!bHasAnchorId)
		{
			return false;
		}

		if (!bCanonical && OutEntry.Area == AreaRoad && OutEntry.Kind == KindStage)
		{
			const FString FullId = TEXT("road:") + OutEntry.Id.ToString().ToLower();
			if (const S47RoadAnchors::FDef* Def = S47RoadAnchors::Find(FullId))
			{
				if (Def->Type == S47RoadAnchors::EType::Mirror)
				{
					return false;
				}
			}
		}

		if (OutEntry.Kind == KindSeat)
		{
			if (OutEntry.Area == AreaSaro && Mark.Area == TEXT("saro"))
			{
				OutEntry.PosThree = FVector(Mark.Eye.X, 0.0, Mark.Eye.Z);
				OutEntry.AreaPosThree = OutEntry.PosThree;
			}
			else if (Mark.Cam.bSet)
			{
				if (OutEntry.Area == AreaSaro)
				{
					const FVector Scene = S47OpenLand::FromRoad(TEXT("saro"), Mark.Cam.X, Mark.Cam.Z);
					OutEntry.AreaPosThree = FVector(Scene.X, Mark.Cam.Up, Scene.Z);
					OutEntry.PosThree = OutEntry.AreaPosThree;
				}
				else
				{
					OutEntry.AreaPosThree = FVector(Mark.Cam.X, Mark.Cam.Up, Mark.Cam.Z);
					OutEntry.PosThree = FS47AnchorRegistry::AreaToSceneThree(OutEntry.Area, OutEntry.Id, OutEntry.AreaPosThree);
				}
			}
			else
			{
				return false;
			}

			if (OutEntry.RadiusM <= 0.0)
			{
				OutEntry.RadiusM = DefaultMarkSeatRadius(OutEntry.Area, OutEntry.Id);
			}
		}
		else
		{
			const FS47ScriptPoint& Pt = Mark.Look.bSet ? Mark.Look : Mark.Cam;
			if (Pt.bSet)
			{
				double Up = Pt.Up;
				if (!bCanonical && OutEntry.Area == AreaFarm && OutEntry.Id == FName(TEXT("mesa_light")))
				{
					Up = FMath::Max(Up, 8.0);
				}

				if (OutEntry.Area == AreaSaro)
				{
					const FVector Scene = S47OpenLand::FromRoad(TEXT("saro"), Pt.X, Pt.Z);
					OutEntry.AreaPosThree = FVector(Scene.X, Up, Scene.Z);
					OutEntry.PosThree = OutEntry.AreaPosThree;
				}
				else
				{
					OutEntry.AreaPosThree = FVector(Pt.X, Up, Pt.Z);
					OutEntry.PosThree = FS47AnchorRegistry::AreaToSceneThree(OutEntry.Area, OutEntry.Id, OutEntry.AreaPosThree);
				}
			}
			else if (OutEntry.Area == AreaSaro && Mark.Area == TEXT("saro"))
			{
				OutEntry.AreaPosThree = FVector(Mark.Eye.X, 1.5, Mark.Eye.Z);
				OutEntry.PosThree = OutEntry.AreaPosThree;
			}
			else
			{
				return false;
			}
		}

		OutEntry.WorldUE = FS47AnchorRegistry::ThreeToWorldUE(OutEntry.PosThree);
		OutEntry.bHasWorldUE = true;
		OutEntry.bHasPosThree = true;
		OutEntry.bHasAreaPosThree = true;
		OutEntry.YawDeg = FRotator::NormalizeAxis(FMath::RadiansToDegrees(Mark.Yaw));
		OutEntry.Source = S47AnchorRegistry::ESource::MarksJson;
		OutEntry.Actor.Reset();
		return true;
	}
}

const TCHAR* S47AnchorRegistry::SourceName(ESource Source)
{
	switch (Source)
	{
	case ESource::LiveActor:
		return TEXT("LiveActor");
	case ESource::MarksJson:
		return TEXT("MarksJson");
	case ESource::DefaultDef:
		return TEXT("DefaultDef");
	}
	return TEXT("Unknown");
}

bool S47AnchorRegistry::IsValidArea(FName Area)
{
	using namespace S47AnchorRegistryLocal;
	return Area == AreaSaro || Area == AreaFarm || Area == AreaRoad || Area == AreaTown || Area == AreaLand;
}

bool S47AnchorRegistry::IsValidKind(FName Kind)
{
	using namespace S47AnchorRegistryLocal;
	return Kind == KindSeat || Kind == KindStage || Kind == KindLure;
}

FS47AnchorRegistry::FS47AnchorRegistry()
{
	RegisterBuiltinDefaults();
}

FS47AnchorRegistry::~FS47AnchorRegistry()
{
	DetachWorldHooks();
}

FS47AnchorRegistry& FS47AnchorRegistry::Get()
{
	static FS47AnchorRegistry Instance;
	return Instance;
}

void FS47AnchorRegistry::ClearAll()
{
	DefaultDefs.Reset();
	MarksEntries.Reset();
	LiveEntries.Reset();
	ResolvedEntries.Reset();
	ResolvedIndex.Reset();

	CachedWorld.Reset();
	CachedVisibleLevelCount = -1;
	CachedLevelsHash = 0;
	bLiveDirty = true;

	bMarksLoaded = false;
	CachedMarksPath.Reset();
	CachedMarksMtime = FDateTime::MinValue();
}

void FS47AnchorRegistry::ResetSession()
{
	MarksEntries.Reset();
	LiveEntries.Reset();

	CachedWorld.Reset();
	CachedVisibleLevelCount = -1;
	CachedLevelsHash = 0;
	bLiveDirty = true;

	bMarksLoaded = false;
	CachedMarksPath.Reset();
	CachedMarksMtime = FDateTime::MinValue();

	RebuildResolved();
}

void FS47AnchorRegistry::Reset()
{
	ClearAll();
	RegisterBuiltinDefaults();
}

void FS47AnchorRegistry::MarkDirty()
{
	bLiveDirty = true;
	CachedVisibleLevelCount = -1;
	CachedLevelsHash = 0;
}

void FS47AnchorRegistry::ClearLiveWorld(UWorld* World)
{
	if (World != nullptr && CachedWorld.IsValid() && CachedWorld.Get() != World)
	{
		return;
	}
	LiveEntries.Reset();
	CachedWorld.Reset();
	CachedVisibleLevelCount = -1;
	CachedLevelsHash = 0;
	bLiveDirty = true;
	RebuildResolved();
}

void FS47AnchorRegistry::AttachWorldHooks(UWorld* World)
{
	if (!World)
	{
		return;
	}
	if (HookedWorld.Get() == World && LevelAddedHandle.IsValid())
	{
		return;
	}
	DetachWorldHooks();

	HookedWorld = World;
	LevelAddedHandle = FWorldDelegates::LevelAddedToWorld.AddLambda([this](ULevel* /*Level*/, UWorld* InWorld)
	{
		if (InWorld && HookedWorld.Get() == InWorld)
		{
			MarkDirty();
			RefreshIfNeeded(InWorld);
		}
	});
	LevelRemovedHandle = FWorldDelegates::LevelRemovedFromWorld.AddLambda([this](ULevel* /*Level*/, UWorld* InWorld)
	{
		if (InWorld && HookedWorld.Get() == InWorld)
		{
			MarkDirty();
		}
	});
	WorldCleanupHandle = FWorldDelegates::OnWorldCleanup.AddLambda([this](UWorld* InWorld, bool /*bSessionEnded*/, bool /*bCleanupResources*/)
	{
		if (InWorld && HookedWorld.Get() == InWorld)
		{
			ClearLiveWorld(InWorld);
			DetachWorldHooks(InWorld);
		}
	});
}

void FS47AnchorRegistry::DetachWorldHooks(UWorld* World)
{
	if (World != nullptr && HookedWorld.IsValid() && HookedWorld.Get() != World)
	{
		return;
	}
	if (LevelAddedHandle.IsValid())
	{
		FWorldDelegates::LevelAddedToWorld.Remove(LevelAddedHandle);
		LevelAddedHandle.Reset();
	}
	if (LevelRemovedHandle.IsValid())
	{
		FWorldDelegates::LevelRemovedFromWorld.Remove(LevelRemovedHandle);
		LevelRemovedHandle.Reset();
	}
	if (WorldCleanupHandle.IsValid())
	{
		FWorldDelegates::OnWorldCleanup.Remove(WorldCleanupHandle);
		WorldCleanupHandle.Reset();
	}
	HookedWorld.Reset();
}

void FS47AnchorRegistry::RegisterBuiltinDefaults()
{
	using namespace S47AnchorRegistryLocal;

	auto AddPair = [this](FName AreaName, FName ShortId, double SeatX, double SeatZ, double SeatM,
		double StageX, double StageUp, double StageZ, bool bIncludeStage)
	{
		FS47AnchorEntry Seat;
		Seat.Area = AreaName;
		Seat.Kind = KindSeat;
		Seat.Id = ShortId;
		Seat.AreaPosThree = FVector(SeatX, 0.0, SeatZ);
		Seat.PosThree = AreaToSceneThree(Seat.Area, Seat.Id, Seat.AreaPosThree);
		Seat.WorldUE = ThreeToWorldUE(Seat.PosThree);
		Seat.bHasAreaPosThree = true;
		Seat.bHasPosThree = true;
		Seat.bHasWorldUE = true;
		Seat.RadiusM = SeatM;
		Seat.Source = S47AnchorRegistry::ESource::DefaultDef;
		DefaultDefs.Add(MakeKey(Seat.Area, Seat.Kind, Seat.Id), Seat);

		if (bIncludeStage)
		{
			FS47AnchorEntry Stage;
			Stage.Area = AreaName;
			Stage.Kind = KindStage;
			Stage.Id = ShortId;
			Stage.AreaPosThree = FVector(StageX, StageUp, StageZ);
			Stage.PosThree = AreaToSceneThree(Stage.Area, Stage.Id, Stage.AreaPosThree);
			Stage.WorldUE = ThreeToWorldUE(Stage.PosThree);
			Stage.bHasAreaPosThree = true;
			Stage.bHasPosThree = true;
			Stage.bHasWorldUE = true;
			Stage.Source = S47AnchorRegistry::ESource::DefaultDef;
			DefaultDefs.Add(MakeKey(Stage.Area, Stage.Kind, Stage.Id), Stage);
		}
	};

	for (const S47SaroAnchors::FDef& Def : S47SaroAnchors::All())
	{
		AddPair(AreaSaro, StripAreaPrefixToName(Def.Id), Def.SeatX, Def.SeatZ, Def.SeatM, Def.StageX, Def.StageUp, Def.StageZ, true);
	}

	AddPair(AreaFarm, FName(TEXT("mesa_light")), S47FarmAnchors::FarmSeatX, S47FarmAnchors::FarmSeatZ, S47FarmAnchors::FarmSeatM,
		S47FarmAnchors::MesaX, S47FarmAnchors::MesaUpM, S47FarmAnchors::MesaZ, true);
	AddPair(AreaFarm, FName(TEXT("lamp_edge")), S47FarmAnchors::FarmSeatX, S47FarmAnchors::FarmSeatZ, S47FarmAnchors::FarmSeatM,
		0.0, 0.0, 0.0, false);

	for (const S47RoadAnchors::FDef& Def : S47RoadAnchors::All())
	{
		AddPair(AreaRoad, StripAreaPrefixToName(Def.Id), Def.SeatX, Def.SeatZ, Def.SeatM, Def.StageX, Def.StageUp, Def.StageZ, true);
	}

	for (const S47TownAnchors::FDef& Def : S47TownAnchors::All())
	{
		AddPair(AreaTown, StripAreaPrefixToName(Def.Id), Def.SeatX, Def.SeatZ, Def.SeatM, Def.StageX, Def.StageUp, Def.StageZ, true);
	}

	RebuildResolved();
}

void FS47AnchorRegistry::ComputeWorldLevelsSignature(UWorld* World, int32& OutVisibleCount, uint64& OutHash)
{
	OutVisibleCount = 0;
	OutHash = 0;
	if (!World)
	{
		return;
	}

	uint64 Hash = 14695981039346656037ull;
	for (const ULevel* Level : World->GetLevels())
	{
		if (Level && Level->bIsVisible)
		{
			++OutVisibleCount;
			const uint64 PtrVal = static_cast<uint64>(reinterpret_cast<uintptr_t>(Level));
			Hash ^= PtrVal;
			Hash *= 1099511628211ull;
		}
	}
	OutHash = Hash;
}

void FS47AnchorRegistry::LoadMarksFromPath(const FString& MarksPath)
{
	MarksEntries.Reset();

	TArray<FS47DirectorMark> Marks;
	const S47DirectorMarks::ERead ReadState = S47DirectorMarks::ReadFile(MarksPath, Marks);
	if (ReadState == S47DirectorMarks::ERead::Bad)
	{
		UE_LOG(LogS47AnchorRegistry, Warning, TEXT("S47AnchorRegistry: failed to parse marks json at '%s'"), *MarksPath);
	}
	else if (ReadState == S47DirectorMarks::ERead::Good)
	{
		for (const FS47DirectorMark& Mark : Marks)
		{
			FS47AnchorEntry ParsedMark;
			if (S47AnchorRegistryLocal::ParseMarkEntry(Mark, ParsedMark))
			{
				MarksEntries.Add(MakeKey(ParsedMark.Area, ParsedMark.Kind, ParsedMark.Id), ParsedMark);
			}
		}
	}

	bMarksLoaded = true;
	CachedMarksPath = MarksPath;
	CachedMarksMtime = IFileManager::Get().GetTimeStamp(*MarksPath);
}

void FS47AnchorRegistry::ScanWorldActors(UWorld* World)
{
	LiveEntries.Reset();

	if (World)
	{
		// The projected copies draw the road landscape and farm in other coordinate
		// frames. Only the identity instances own gameplay anchors in these maps.
		static const FName Outposts(TEXT("/Game/Signal47/Maps/Caliche_Outposts"));
		static const FName Terrain(TEXT("/Game/Signal47/Maps/Caliche_TerrainRoads"));
		TSet<const ULevel*> Projections;
		for (const ULevelStreaming* Stream : World->GetStreamingLevels())
		{
			if (Stream && Stream->GetLoadedLevel() && !Stream->LevelTransform.Equals(FTransform::Identity)
				&& (Stream->PackageNameToLoad == Outposts || Stream->PackageNameToLoad == Terrain))
			{
				Projections.Add(Stream->GetLoadedLevel());
			}
		}
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			AActor* Actor = *It;
			if (!IsValid(Actor) || Actor->Tags.Num() == 0 || Projections.Contains(Actor->GetLevel()))
			{
				continue;
			}

			FS47AnchorEntry ParsedActor;
			if (!ParseTagSet(Actor->Tags, ParsedActor))
			{
				continue;
			}

			ParsedActor.WorldUE = Actor->GetActorLocation();
			ParsedActor.PosThree = WorldUEToThree(ParsedActor.WorldUE);
			ParsedActor.AreaPosThree = SceneThreeToArea(ParsedActor.Area, ParsedActor.Id, ParsedActor.PosThree);
			ParsedActor.bHasWorldUE = true;
			ParsedActor.bHasPosThree = true;
			ParsedActor.bHasAreaPosThree = true;
			ParsedActor.YawDeg = FRotator::NormalizeAxis(Actor->GetActorRotation().Yaw);
			ParsedActor.Source = S47AnchorRegistry::ESource::LiveActor;
			ParsedActor.Actor = Actor;

			const FString Key = MakeKey(ParsedActor.Area, ParsedActor.Kind, ParsedActor.Id);
			if (LiveEntries.Contains(Key))
			{
				UE_LOG(LogS47AnchorRegistry, Warning, TEXT("S47AnchorRegistry: duplicate live actor anchor '%s' on '%s'"),
					*Key, *Actor->GetName());
			}
			LiveEntries.Add(Key, ParsedActor);
		}
	}

	CachedWorld = World;
	ComputeWorldLevelsSignature(World, CachedVisibleLevelCount, CachedLevelsHash);
	bLiveDirty = false;
}

int32 FS47AnchorRegistry::RefreshFromWorld(UWorld* World, const FString& OptionalMarksJsonPath)
{
	const FString MarksPath = OptionalMarksJsonPath.IsEmpty() ? S47DirectorMarks::Path() : OptionalMarksJsonPath;
	LoadMarksFromPath(MarksPath);
	ScanWorldActors(World);
	RebuildResolved();
	return LiveEntries.Num();
}

int32 FS47AnchorRegistry::RefreshIfNeeded(UWorld* World, const FString& OptionalMarksJsonPath)
{
	const FString MarksPath = OptionalMarksJsonPath.IsEmpty() ? S47DirectorMarks::Path() : OptionalMarksJsonPath;
	const FDateTime CurrentMtime = IFileManager::Get().GetTimeStamp(*MarksPath);
	const bool bMarksChanged = !bMarksLoaded || CachedMarksPath != MarksPath || CurrentMtime != CachedMarksMtime;

	int32 VisibleCount = 0;
	uint64 LevelsHash = 0;
	ComputeWorldLevelsSignature(World, VisibleCount, LevelsHash);
	const bool bWorldChanged = bLiveDirty
		|| CachedWorld.Get() != World
		|| CachedVisibleLevelCount != VisibleCount
		|| CachedLevelsHash != LevelsHash;

	if (!bMarksChanged && !bWorldChanged)
	{
		return LiveEntries.Num();
	}

	if (bMarksChanged)
	{
		LoadMarksFromPath(MarksPath);
	}
	if (bWorldChanged)
	{
		ScanWorldActors(World);
	}
	RebuildResolved();
	return LiveEntries.Num();
}

void FS47AnchorRegistry::RegisterFallbackDef(const FS47AnchorEntry& Def)
{
	if (!S47AnchorRegistry::IsValidArea(Def.Area) || !S47AnchorRegistry::IsValidKind(Def.Kind) || Def.Id.IsNone())
	{
		return;
	}
	const FS47AnchorEntry Normalized = NormalizeEntry(Def, S47AnchorRegistry::ESource::DefaultDef);
	DefaultDefs.Add(MakeKey(Normalized.Area, Normalized.Kind, Normalized.Id), Normalized);
	RebuildResolved();
}

void FS47AnchorRegistry::RegisterLiveEntry(const FS47AnchorEntry& Entry)
{
	if (!S47AnchorRegistry::IsValidArea(Entry.Area) || !S47AnchorRegistry::IsValidKind(Entry.Kind) || Entry.Id.IsNone())
	{
		return;
	}
	const FS47AnchorEntry Normalized = NormalizeEntry(Entry, S47AnchorRegistry::ESource::LiveActor);
	LiveEntries.Add(MakeKey(Normalized.Area, Normalized.Kind, Normalized.Id), Normalized);
	RebuildResolved();
}

const FS47AnchorEntry* FS47AnchorRegistry::Find(FName Area, FName Kind, FName Id) const
{
	if (Area.IsNone() || Kind.IsNone() || Id.IsNone())
	{
		return nullptr;
	}
	const int32* FoundIdx = ResolvedIndex.Find(MakeKey(Area, Kind, Id));
	return (FoundIdx && ResolvedEntries.IsValidIndex(*FoundIdx)) ? &ResolvedEntries[*FoundIdx] : nullptr;
}

TArray<FS47AnchorEntry> FS47AnchorRegistry::List(FName Area, FName Kind) const
{
	TArray<FS47AnchorEntry> Out;
	for (const FS47AnchorEntry& Entry : ResolvedEntries)
	{
		if (!Area.IsNone() && Entry.Area != Area)
		{
			continue;
		}
		if (!Kind.IsNone() && Entry.Kind != Kind)
		{
			continue;
		}
		Out.Add(Entry);
	}
	return Out;
}

bool FS47AnchorRegistry::HasLiveAnchors(FName Area) const
{
	if (Area.IsNone())
	{
		return LiveEntries.Num() > 0;
	}
	for (const TPair<FString, FS47AnchorEntry>& Pair : LiveEntries)
	{
		if (Pair.Value.Area == Area)
		{
			return true;
		}
	}
	return false;
}

int32 FS47AnchorRegistry::LiveCount() const
{
	return LiveEntries.Num();
}

bool FS47AnchorRegistry::ParseTagSet(const TArray<FName>& Tags, FS47AnchorEntry& OutParsed)
{
	using namespace S47AnchorRegistryLocal;

	OutParsed = FS47AnchorEntry();
	bool bHasPrimary = false;

	for (const FName& Tag : Tags)
	{
		if (Tag.IsNone())
		{
			continue;
		}

		const FString Raw = Tag.ToString();
		if (ContainsWhitespace(Raw) || !Raw.StartsWith(TEXT("S47Anchor."), ESearchCase::IgnoreCase))
		{
			continue;
		}

		TArray<FString> Parts;
		Raw.ParseIntoArray(Parts, TEXT("."), false);
		if (Parts.Num() < 3 || !Parts[0].Equals(TEXT("S47Anchor"), ESearchCase::IgnoreCase))
		{
			continue;
		}

		if (Parts[1].Equals(TEXT("Radius"), ESearchCase::IgnoreCase))
		{
			const FString RadiusStr = Raw.Mid(FString(TEXT("S47Anchor.Radius.")).Len());
			double ParsedRadius = 0.0;
			if (TryParsePositiveOrZeroDouble(RadiusStr, ParsedRadius))
			{
				OutParsed.RadiusM = ParsedRadius;
			}
			continue;
		}

		if (Parts.Num() == 3 && Parts[1].Equals(TEXT("LookAt"), ESearchCase::IgnoreCase))
		{
			if (!Parts[2].IsEmpty())
			{
				OutParsed.LookAtId = NormalizeLowerName(Parts[2]);
			}
			continue;
		}

		if (Parts.Num() == 3 && Parts[1].Equals(TEXT("Group"), ESearchCase::IgnoreCase))
		{
			if (!Parts[2].IsEmpty())
			{
				OutParsed.GroupName = NormalizeLowerName(Parts[2]);
			}
			continue;
		}

		if (Parts.Num() == 4 && !bHasPrimary)
		{
			const FName AreaName = NormalizeLowerName(Parts[1]);
			const FName KindName = NormalizeLowerName(Parts[2]);
			const FString& IdRaw = Parts[3];
			if (S47AnchorRegistry::IsValidArea(AreaName)
				&& S47AnchorRegistry::IsValidKind(KindName)
				&& !IdRaw.IsEmpty())
			{
				OutParsed.Area = AreaName;
				OutParsed.Kind = KindName;
				OutParsed.Id = FName(*IdRaw.ToLower());
				bHasPrimary = true;
			}
		}
	}

	return bHasPrimary;
}

FVector FS47AnchorRegistry::ThreeToWorldUE(const FVector& PosThree)
{
	return S47Three::ToUE(PosThree);
}

FVector FS47AnchorRegistry::WorldUEToThree(const FVector& WorldUE)
{
	return S47Three::ToThree(WorldUE);
}

FVector FS47AnchorRegistry::AreaToSceneThree(FName Area, FName Id, const FVector& AreaPosThree)
{
	const FString Leg = S47AnchorRegistryLocal::LegForArea(Area, Id);
	if (Leg == TEXT("saro") && Area == S47AnchorRegistryLocal::AreaSaro)
	{
		return AreaPosThree;
	}
	const FVector Scene = S47OpenLand::FromRoad(Leg, AreaPosThree.X, AreaPosThree.Z);
	return FVector(Scene.X, AreaPosThree.Y, Scene.Z);
}

FVector FS47AnchorRegistry::SceneThreeToArea(FName Area, FName Id, const FVector& PosThree)
{
	const FString Leg = S47AnchorRegistryLocal::LegForArea(Area, Id, &PosThree);
	if (Leg == TEXT("saro") && Area == S47AnchorRegistryLocal::AreaSaro)
	{
		return PosThree;
	}
	double Rx = 0.0;
	double Rz = 0.0;
	if (!S47OpenLand::RoadOf(Leg, PosThree.X, PosThree.Z, Rx, Rz))
	{
		return PosThree;
	}
	return FVector(Rx, PosThree.Y, Rz);
}

FString FS47AnchorRegistry::MakeKey(FName Area, FName Kind, FName Id)
{
	return Area.ToString().ToLower() + TEXT("|") + Kind.ToString().ToLower() + TEXT("|") + Id.ToString().ToLower();
}

FS47AnchorEntry FS47AnchorRegistry::NormalizeEntry(const FS47AnchorEntry& InEntry, S47AnchorRegistry::ESource ForcedSource)
{
	FS47AnchorEntry Out = InEntry;
	Out.Area = S47AnchorRegistryLocal::NormalizeLowerName(Out.Area.ToString());
	Out.Kind = S47AnchorRegistryLocal::NormalizeLowerName(Out.Kind.ToString());
	Out.Id = S47AnchorRegistryLocal::NormalizeLowerName(Out.Id.ToString());
	if (!Out.LookAtId.IsNone())
	{
		Out.LookAtId = S47AnchorRegistryLocal::NormalizeLowerName(Out.LookAtId.ToString());
	}
	if (!Out.GroupName.IsNone())
	{
		Out.GroupName = S47AnchorRegistryLocal::NormalizeLowerName(Out.GroupName.ToString());
	}
	Out.Source = ForcedSource;
	if (ForcedSource != S47AnchorRegistry::ESource::LiveActor)
	{
		Out.Actor.Reset();
	}

	const bool bAnyExplicit = Out.bHasWorldUE || Out.bHasPosThree || Out.bHasAreaPosThree;
	bool bHaveWorld = bAnyExplicit ? Out.bHasWorldUE : !Out.WorldUE.IsNearlyZero();
	bool bHaveScene = bAnyExplicit ? Out.bHasPosThree : !Out.PosThree.IsNearlyZero();
	bool bHaveArea = bAnyExplicit ? Out.bHasAreaPosThree : !Out.AreaPosThree.IsNearlyZero();

	if (!bHaveWorld && !bHaveScene && !bHaveArea)
	{
		if (ForcedSource == S47AnchorRegistry::ESource::DefaultDef)
		{
			bHaveArea = true;
		}
		else
		{
			bHaveWorld = true;
		}
	}

	if (!bHaveScene && bHaveWorld)
	{
		Out.PosThree = WorldUEToThree(Out.WorldUE);
		bHaveScene = true;
	}
	if (!bHaveScene && bHaveArea)
	{
		Out.PosThree = AreaToSceneThree(Out.Area, Out.Id, Out.AreaPosThree);
		bHaveScene = true;
	}
	if (!bHaveArea && bHaveScene)
	{
		Out.AreaPosThree = SceneThreeToArea(Out.Area, Out.Id, Out.PosThree);
		bHaveArea = true;
	}
	if (!bHaveWorld && bHaveScene)
	{
		Out.WorldUE = ThreeToWorldUE(Out.PosThree);
		bHaveWorld = true;
	}

	Out.bHasWorldUE = bHaveWorld;
	Out.bHasPosThree = bHaveScene;
	Out.bHasAreaPosThree = bHaveArea;
	return Out;
}

void FS47AnchorRegistry::RebuildResolved()
{
	TMap<FString, FS47AnchorEntry> Merged;
	for (const TPair<FString, FS47AnchorEntry>& Pair : DefaultDefs)
	{
		Merged.Add(Pair.Key, Pair.Value);
	}
	for (const TPair<FString, FS47AnchorEntry>& Pair : MarksEntries)
	{
		Merged.Add(Pair.Key, Pair.Value);
	}
	for (const TPair<FString, FS47AnchorEntry>& Pair : LiveEntries)
	{
		Merged.Add(Pair.Key, Pair.Value);
	}

	TArray<FString> Keys;
	Merged.GetKeys(Keys);
	Keys.Sort();

	ResolvedEntries.Reset(Keys.Num());
	ResolvedIndex.Reset();
	for (const FString& Key : Keys)
	{
		const int32 NewIdx = ResolvedEntries.Add(Merged[Key]);
		ResolvedIndex.Add(Key, NewIdx);
	}
}

bool FS47AnchorRegistry::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What)
	{
		Lines.Add(FString::Printf(TEXT("%s anchor registry: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), *What));
		bOk &= bCond;
	};

	// 1. ParseTagSet: canonical tags, metadata, case-insensitivity, strict number & whitespace rejection
	{
		FS47AnchorEntry Parsed;
		const TArray<FName> ValidTags = {
			FName(TEXT("UnrelatedTag")),
			FName(TEXT("S47Anchor.farm.lure.pond_west")),
			FName(TEXT("S47Anchor.Radius.45")),
			FName(TEXT("S47Anchor.LookAt.road_bend")),
			FName(TEXT("S47Anchor.Group.night_patrol"))
		};
		const bool bValid = ParseTagSet(ValidTags, Parsed)
			&& Parsed.Area == FName(TEXT("farm"))
			&& Parsed.Kind == FName(TEXT("lure"))
			&& Parsed.Id == FName(TEXT("pond_west"))
			&& FMath::IsNearlyEqual(Parsed.RadiusM, 45.0, 1e-6)
			&& Parsed.LookAtId == FName(TEXT("road_bend"))
			&& Parsed.GroupName == FName(TEXT("night_patrol"));

		FS47AnchorEntry MixedCase;
		const TArray<FName> MixedTags = {
			FName(TEXT("S47ANCHOR.SARO.SEAT.CTRL_WINDOW")),
			FName(TEXT("s47anchor.radius.12.5")),
			FName(TEXT("S47Anchor.LookAt.DISH_01")),
			FName(TEXT("S47Anchor.Group.Shift_A"))
		};
		const bool bMixed = ParseTagSet(MixedTags, MixedCase)
			&& MixedCase.Area == FName(TEXT("saro"))
			&& MixedCase.Kind == FName(TEXT("seat"))
			&& MixedCase.Id == FName(TEXT("ctrl_window"))
			&& FMath::IsNearlyEqual(MixedCase.RadiusM, 12.5, 1e-6)
			&& MixedCase.LookAtId == FName(TEXT("dish_01"))
			&& MixedCase.GroupName == FName(TEXT("shift_a"));

		FS47AnchorEntry BadMeta;
		const TArray<FName> BadMetaTags = {
			FName(TEXT("S47Anchor.road.stage.county_bend")),
			FName(TEXT("S47Anchor.Radius.notanumber")),
			FName(TEXT("S47Anchor.Radius.-5")),
			FName(TEXT("S47Anchor.Radius.45m")),
			FName(TEXT("S47Anchor.Radius.12.5.3")),
			FName(TEXT("S47Anchor.LookAt. bar")),
			FName(TEXT("S47Anchor.Group. baz"))
		};
		const bool bBadMetaIgnored = ParseTagSet(BadMetaTags, BadMeta)
			&& BadMeta.RadiusM == 0.0
			&& BadMeta.LookAtId.IsNone()
			&& BadMeta.GroupName.IsNone();

		FS47AnchorEntry Dummy;
		const bool bRejectsInvalid = !ParseTagSet({}, Dummy)
			&& !ParseTagSet({ FName(TEXT("S47Anchor.Radius.45")) }, Dummy)
			&& !ParseTagSet({ FName(TEXT("S47Anchor.moon.seat.foo")) }, Dummy)
			&& !ParseTagSet({ FName(TEXT("S47Anchor.farm.prop.foo")) }, Dummy)
			&& !ParseTagSet({ FName(TEXT("S47Anchor.farm.seat.")) }, Dummy)
			&& !ParseTagSet({ FName(TEXT("S47Anchor.farm.seat. foo")) }, Dummy)
			&& !ParseTagSet({ FName(TEXT("S47Anchor.farm.seat")) }, Dummy)
			&& !ParseTagSet({ FName(TEXT("S47Anchor.farm.seat.a.b")) }, Dummy);

		Check(bValid && bMixed && bBadMetaIgnored && bRejectsInvalid,
			TEXT("ParseTagSet parses canonical primary/metadata tags case-insensitively and rejects invalid radii, whitespace, and malformed primary tags"));
	}

	// 2. Priority enforcement: LiveActor > MarksJson > DefaultDef, Reset vs ClearAll, RefreshIfNeeded, and zero-area-origin normalization
	{
		FS47AnchorRegistry Reg;
		Reg.ClearAll();

		FS47AnchorEntry ZeroRoadDef;
		ZeroRoadDef.Area = FName(TEXT("road"));
		ZeroRoadDef.Kind = FName(TEXT("seat"));
		ZeroRoadDef.Id = FName(TEXT("road_origin"));
		ZeroRoadDef.AreaPosThree = FVector::ZeroVector;
		ZeroRoadDef.bHasAreaPosThree = true;
		Reg.RegisterFallbackDef(ZeroRoadDef);

		const FS47AnchorEntry* OriginEntry = Reg.Find(TEXT("road"), TEXT("seat"), TEXT("road_origin"));
		const bool bZeroOriginOk = OriginEntry
			&& OriginEntry->AreaPosThree.Equals(FVector::ZeroVector, 1e-6)
			&& OriginEntry->PosThree.Equals(FVector(8000.0, 0.0, 0.0), 1e-6)
			&& OriginEntry->WorldUE.Equals(FVector(800000.0, 0.0, 0.0), 1e-3);

		FS47AnchorEntry DefEntry;
		DefEntry.Area = FName(TEXT("farm"));
		DefEntry.Kind = FName(TEXT("lure"));
		DefEntry.Id = FName(TEXT("pond_west"));
		DefEntry.AreaPosThree = FVector(-100.0, 0.0, 500.0);
		DefEntry.bHasAreaPosThree = true;
		DefEntry.RadiusM = 10.0;
		Reg.RegisterFallbackDef(DefEntry);

		const FS47AnchorEntry* AfterDef = Reg.Find(TEXT("farm"), TEXT("lure"), TEXT("pond_west"));
		const bool bDefOk = AfterDef
			&& AfterDef->Source == S47AnchorRegistry::ESource::DefaultDef
			&& FMath::IsNearlyEqual(AfterDef->RadiusM, 10.0, 1e-6)
			&& !Reg.HasLiveAnchors()
			&& Reg.LiveCount() == 0;

		const FString TempMarksPath = FPaths::CreateTempFilename(FPlatformProcess::UserTempDir(), TEXT("s47-anchor-reg-"), TEXT(".json"));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().Delete(*TempMarksPath, false, true, true);
		};

		TArray<FS47DirectorMark> Marks;
		FS47DirectorMark PondMark;
		PondMark.Kind = TEXT("place");
		PondMark.Note = TEXT("S47Anchor.farm.lure.pond_west S47Anchor.Radius.45");
		PondMark.Look.bSet = true;
		PondMark.Look.X = -220.0;
		PondMark.Look.Z = 640.0;
		PondMark.Look.Up = 3.0;
		Marks.Add(PondMark);

		FFileHelper::SaveStringToFile(S47DirectorMarks::Write(Marks), *TempMarksPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);

		const int32 LiveBefore = Reg.RefreshFromWorld(nullptr, TempMarksPath);
		const FS47AnchorEntry* AfterMark = Reg.Find(TEXT("farm"), TEXT("lure"), TEXT("pond_west"));
		const bool bMarkOk = LiveBefore == 0
			&& AfterMark
			&& AfterMark->Source == S47AnchorRegistry::ESource::MarksJson
			&& AfterMark->AreaPosThree.Equals(FVector(-220.0, 3.0, 640.0), 1e-3)
			&& FMath::IsNearlyEqual(AfterMark->RadiusM, 45.0, 1e-6);

		// Calling RefreshIfNeeded with unchanged path/world should be a fast no-op
		const int32 LiveCached = Reg.RefreshIfNeeded(nullptr, TempMarksPath);
		const bool bCachedOk = LiveCached == 0 && Reg.Find(TEXT("farm"), TEXT("lure"), TEXT("pond_west")) == AfterMark;

		FS47AnchorEntry LiveEntry;
		LiveEntry.Area = FName(TEXT("farm"));
		LiveEntry.Kind = FName(TEXT("lure"));
		LiveEntry.Id = FName(TEXT("pond_west"));
		LiveEntry.WorldUE = FVector(-25000.0, 95000.0, 400.0);
		LiveEntry.bHasWorldUE = true;
		LiveEntry.RadiusM = 52.0;
		LiveEntry.LookAtId = FName(TEXT("road_bend"));
		LiveEntry.GroupName = FName(TEXT("night_patrol"));
		Reg.RegisterLiveEntry(LiveEntry);

		const FS47AnchorEntry* AfterLive = Reg.Find(TEXT("farm"), TEXT("lure"), TEXT("pond_west"));
		const bool bLiveOk = AfterLive
			&& AfterLive->Source == S47AnchorRegistry::ESource::LiveActor
			&& AfterLive->WorldUE.Equals(FVector(-25000.0, 95000.0, 400.0), 1e-6)
			&& FMath::IsNearlyEqual(AfterLive->RadiusM, 52.0, 1e-6)
			&& AfterLive->LookAtId == FName(TEXT("road_bend"))
			&& AfterLive->GroupName == FName(TEXT("night_patrol"))
			&& Reg.HasLiveAnchors()
			&& Reg.HasLiveAnchors(TEXT("farm"))
			&& !Reg.HasLiveAnchors(TEXT("road"))
			&& Reg.LiveCount() == 1;

		// ClearLiveWorld clears live entries without wiping marks/defaults
		Reg.ClearLiveWorld(nullptr);
		const FS47AnchorEntry* AfterClearLive = Reg.Find(TEXT("farm"), TEXT("lure"), TEXT("pond_west"));
		const bool bClearLiveOk = AfterClearLive
			&& AfterClearLive->Source == S47AnchorRegistry::ESource::MarksJson
			&& Reg.LiveCount() == 0;

		const FString MissingPath = TempMarksPath + TEXT(".missing");
		Reg.RefreshFromWorld(nullptr, MissingPath);
		const FS47AnchorEntry* RevertedDef = Reg.Find(TEXT("farm"), TEXT("lure"), TEXT("pond_west"));
		const bool bRevertOk = RevertedDef
			&& RevertedDef->Source == S47AnchorRegistry::ESource::DefaultDef
			&& !Reg.HasLiveAnchors()
			&& Reg.LiveCount() == 0;

		// Reset() restores all 49 built-in default entries
		Reg.Reset();
		const bool bResetRestoresBuiltins = Reg.List().Num() == 49
			&& Reg.Find(TEXT("saro"), TEXT("seat"), TEXT("ctrl_window")) != nullptr
			&& Reg.LiveCount() == 0;

		Check(bZeroOriginOk && bDefOk && bMarkOk && bCachedOk && bLiveOk && bClearLiveOk && bRevertOk && bResetRestoresBuiltins,
			TEXT("strict priority (LiveActor > MarksJson > DefaultDef), zero-origin road conversion, caching, ClearLiveWorld, and Reset restoring built-in defaults"));
	}

	// 3. Built-in Defs[] + UE <-> Three / FromRoad conversions against known anchor coordinates
	{
		FS47AnchorRegistry Reg;
		const FS47AnchorEntry* SaroCtrlSeat = Reg.Find(TEXT("saro"), TEXT("seat"), TEXT("ctrl_window"));
		const FS47AnchorEntry* SaroCtrlStage = Reg.Find(TEXT("saro"), TEXT("stage"), TEXT("ctrl_window"));
		const FS47AnchorEntry* RoadBendStage = Reg.Find(TEXT("road"), TEXT("stage"), TEXT("county_bend"));
		const FS47AnchorEntry* TownGasStage = Reg.Find(TEXT("town"), TEXT("stage"), TEXT("gas_forecourt"));
		const FS47AnchorEntry* TownMotelStage = Reg.Find(TEXT("town"), TEXT("stage"), TEXT("room6_window"));
		const FS47AnchorEntry* FarmMesaSeat = Reg.Find(TEXT("farm"), TEXT("seat"), TEXT("mesa_light"));

		const bool bSaroOk = SaroCtrlSeat && SaroCtrlStage
			&& SaroCtrlSeat->AreaPosThree.Equals(FVector(-0.9, 0.0, -3.55), 1e-6)
			&& SaroCtrlSeat->PosThree.Equals(FVector(-0.9, 0.0, -3.55), 1e-6)
			&& SaroCtrlSeat->WorldUE.Equals(FVector(-90.0, -355.0, 0.0), 1e-4)
			&& FMath::IsNearlyEqual(SaroCtrlSeat->RadiusM, 6.0, 1e-6)
			&& SaroCtrlStage->PosThree.Equals(FVector(-3.25, 5.0, -47.0), 1e-6)
			&& SaroCtrlStage->WorldUE.Equals(FVector(-325.0, -4700.0, 500.0), 1e-4);

		const bool bRoadOk = RoadBendStage
			&& RoadBendStage->AreaPosThree.Equals(FVector(0.0, 0.0, 520.0), 1e-6)
			&& RoadBendStage->PosThree.Equals(FVector(8000.0, 0.0, 520.0), 1e-6)
			&& RoadBendStage->WorldUE.Equals(FVector(800000.0, 52000.0, 0.0), 1e-3)
			&& SceneThreeToArea(TEXT("road"), TEXT("county_bend"), WorldUEToThree(RoadBendStage->WorldUE)).Equals(RoadBendStage->AreaPosThree, 1e-6);

		const bool bTownOk = TownGasStage && TownMotelStage
			&& TownGasStage->AreaPosThree.Equals(FVector(-10.0, 16.0, 2068.0), 1e-6)
			&& TownGasStage->PosThree.Equals(FVector(7990.0, 16.0, 2068.0), 1e-6)
			&& TownGasStage->WorldUE.Equals(FVector(799000.0, 206800.0, 1600.0), 1e-3)
			&& TownMotelStage->AreaPosThree.Equals(FVector(-18.95, 1.45, 407.3), 1e-6)
			&& TownMotelStage->PosThree.Equals(FVector(-42.95, 1.45, 707.3), 1e-6)
			&& TownMotelStage->WorldUE.Equals(FVector(-4295.0, 70730.0, 145.0), 1e-3)
			&& SceneThreeToArea(TEXT("town"), TEXT("room6_window"), TownMotelStage->PosThree).Equals(TownMotelStage->AreaPosThree, 1e-6);

		const bool bFarmOk = FarmMesaSeat
			&& FarmMesaSeat->AreaPosThree.Equals(FVector(98.0, 0.0, 213.0), 1e-6)
			&& FarmMesaSeat->PosThree.Equals(FVector(74.0, 0.0, 513.0), 1e-6)
			&& FarmMesaSeat->WorldUE.Equals(FVector(7400.0, 51300.0, 0.0), 1e-3)
			&& FMath::IsNearlyEqual(FarmMesaSeat->RadiusM, 260.0, 1e-6)
			&& SceneThreeToArea(TEXT("farm"), TEXT("mesa_light"), FarmMesaSeat->PosThree).Equals(FarmMesaSeat->AreaPosThree, 1e-6);

		const bool bListOk = Reg.List(TEXT("saro")).Num() == 20
			&& Reg.List(TEXT("farm")).Num() == 3
			&& Reg.List(TEXT("road")).Num() == 14
			&& Reg.List(TEXT("town")).Num() == 12
			&& Reg.List().Num() == 49;

		Check(bSaroOk && bRoadOk && bTownOk && bFarmOk && bListOk,
			TEXT("built-in Defs and UE <-> Three / FromRoad conversions match known SARO, farm, road, and town coordinates"));
	}

	return bOk;
}

bool S47AnchorRegistrySelfTest(TArray<FString>& Lines)
{
	return FS47AnchorRegistry::SelfTest(Lines);
}
