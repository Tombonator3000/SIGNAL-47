#include "Modules/ModuleManager.h"
#include "S47Startup.h"
#include "S47AlienPathWorld.h"

#if WITH_EDITOR && PLATFORM_LINUX
#include "CoreGlobals.h"
#include "Features/IModularFeatures.h"
#include "IPIEAuthorizer.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Engine/LevelStreaming.h"
#include "LevelUtils.h"
#include "Internationalization/Text.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"
#include <cerrno>
#include <sys/stat.h>

namespace
{
	const TCHAR* const CountyOverview = TEXT("/Game/Editor/CalicheCounty_Editor");

	void ProtectOverview(const FString&, bool)
	{
		UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		if (!World || World->GetOutermost()->GetName() != CountyOverview) return;
		// Lock only the overview's streaming descriptors. Do not dirty a map or
		// set the shared level packages read-only when opened as standalone sources.
		int32 Locked = 0;
		for (ULevelStreaming* Stream : World->GetStreamingLevels())
		{
			if (!IsValid(Stream) || !Stream->GetWorldAssetPackageName().StartsWith(TEXT("/Game/Signal47/Maps/"))) continue;
			Stream->bLocked = true;
			if (ULevel* Level = Stream->GetLoadedLevel(); Level && FLevelUtils::IsLevelLocked(Level)) ++Locked;
		}
		UE_LOG(LogTemp, Display, TEXT("S47 overview: %d shared levels locked"), Locked);
	}

	// ReadBaked (including a missing file) and the two loaded packages can outlive a PIE world.
	// Never refresh just the JSON. One editor process must see one installed Road generation.
	class FS47GroundPIE final : public IPIEAuthorizer
	{
		struct FStamp
		{
			struct stat Info{};
			int Error = 0;

			explicit FStamp(const FString& Path)
			{
				if (::stat(TCHAR_TO_UTF8(*Path), &Info) != 0) Error = errno;
			}
			bool Same(const FStamp& Other) const
			{
				if (Error || Other.Error) return Error == ENOENT && Other.Error == ENOENT;
				const auto& B = Other.Info;
				return S_ISREG(Info.st_mode) && S_ISREG(B.st_mode) && Info.st_dev == B.st_dev
					&& Info.st_ino == B.st_ino && Info.st_size == B.st_size
					&& Info.st_mtim.tv_sec == B.st_mtim.tv_sec && Info.st_mtim.tv_nsec == B.st_mtim.tv_nsec
					&& Info.st_ctim.tv_sec == B.st_ctim.tv_sec && Info.st_ctim.tv_nsec == B.st_ctim.tv_nsec;
			}
		};
		TMap<FString, FStamp> Initial;

	public:
		FS47GroundPIE()
		{
			const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("FreeformTerrain"));
			for (const TCHAR* File : {TEXT("site_ground.json"), TEXT("SM_FF_Ground_Road.uasset"), TEXT("SM_FF_Ground_Road_Col.uasset")})
			{
				const FString Path = Dir / File;
				Initial.Add(Path, FStamp(Path));
			}
		}
		// Silent UI polls must not perform I/O. Check at the actual launch request.
		virtual TValueOrError<bool, FText> IsPIEAuthorizedInternal(bool) const override { return MakeValue(true); }
		virtual TValueOrError<bool, FText> RequestPIEPermissionInternal(bool) const override
		{
			// Only already-resident Road assets. Unsaved maps and other packages are unrelated.
			for (const TCHAR* Name : {TEXT("/Game/FreeformTerrain/SM_FF_Ground_Road"), TEXT("/Game/FreeformTerrain/SM_FF_Ground_Road_Col")})
			{
				const UPackage* Package = FindPackage(nullptr, Name);
				if (Package && Package->IsDirty())
					return MakeError(FText::FromString(FString::Printf(
						TEXT("Unsaved Signal 47 terrain changes (%s). Back up your edits before restarting Unreal Editor. Check both Road meshes and the terrain data before playing."),
						Name)));
			}
			for (const auto& File : Initial)
				if (!File.Value.Same(FStamp(File.Key)))
					return MakeError(FText::FromString(FString::Printf(
						TEXT("Signal 47 terrain changed or is unavailable (%s). Back up your edits before restarting Unreal Editor. Check both Road meshes and the terrain data before playing."),
						*FPaths::GetCleanFilename(File.Key))));
			// Only the play map has the right streaming policies and unshifted site frames.
			const UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
			if (World)
			{
				const FString Map = World->GetOutermost()->GetName();
				if (Map == CountyOverview
					|| Map == TEXT("/Game/Signal47/Maps/SARO_Observatory")
					|| Map == TEXT("/Game/Signal47/Maps/Caliche_Town"))
					return MakeError(FText::FromString(TEXT("This is an editing view. Save your edits, then choose Tools > SIGNAL 47 - County Views > Open Gameplay Map for Play and press Play again.")));
			}
			return MakeValue(true);
		}
	};
}
#endif

class FSignal47Module final : public FDefaultGameModuleImpl
{
#if WITH_EDITOR && PLATFORM_LINUX
	TUniquePtr<FS47GroundPIE> GroundPIE;
	FDelegateHandle MapOpenedHandle;
#endif
public:
	virtual void StartupModule() override
	{
		S47Startup::Initialize();
#if WITH_EDITOR && PLATFORM_LINUX
		if (GIsEditor && !IsRunningCommandlet())
		{
			GroundPIE = MakeUnique<FS47GroundPIE>();
			MapOpenedHandle = FEditorDelegates::OnMapOpened.AddStatic(&ProtectOverview);
			IModularFeatures::Get().RegisterModularFeature(IPIEAuthorizer::GetModularFeatureName(), GroundPIE.Get());
		}
#endif
	}
	virtual void ShutdownModule() override
	{
#if WITH_EDITOR && PLATFORM_LINUX
		if (MapOpenedHandle.IsValid()) FEditorDelegates::OnMapOpened.Remove(MapOpenedHandle);
		if (GroundPIE)
		{
			IModularFeatures::Get().UnregisterModularFeature(IPIEAuthorizer::GetModularFeatureName(), GroundPIE.Get());
			GroundPIE.Reset();
		}
#endif
		FS47AlienPathWorld::ShutdownAudit();
		S47Startup::Shutdown();
	}
};

IMPLEMENT_PRIMARY_GAME_MODULE(FSignal47Module, Signal47, "Signal47");
