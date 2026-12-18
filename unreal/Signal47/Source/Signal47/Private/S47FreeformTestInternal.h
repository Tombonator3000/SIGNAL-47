#pragma once

#include "S47FreeformTest.h"
#include "S47CountyMap.h"
#include "S47Office.h"
#include "S47OfficeOwned.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "S47WorldLife.h"
#include "S47Sky.h"
#include "S47CasesWard.h"
#if !UE_BUILD_SHIPPING
#include "UObject/UObjectIterator.h"
#endif
#if PLATFORM_LINUX
#include <unistd.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <cerrno>
#endif
#include "S47Convent.h"
#include "S47TownLevel.h"
#include "S47EastWing.h"
#include "Components/RectLightComponent.h"
#include "S47OneStation.h"
#include "S47SmallHints.h"
#include "S47CalicheLift.h"
#include "S47CaseFieldTest.h"
#include "S47FreeformAudioDesk.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47PhotoLoop.h"
#include "S47PhotoOwn.h"
#include "S47FreeformWorld.h"
#include "S47MidnightBackrooms.h"
#include "S47MidnightStaffRoom.h" // STAFF ROOM
#include "Engine/StaticMesh.h"
#include "S47Main.h"
#include "SS47ScreenView.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "S47Props.h"
#include "S47PhotoLab.h"
#include "S47Audio.h"
#include "S47Flow.h"
#include "S47Observing.h"
#include "S47Story.h"
#include "S47UI.h"
#include "S47Omen.h"
#include "S47Handling.h"
#include "S47IndoorDread.h"
#include "S47SaroMoved.h"
#include "S47SaroDisturbed.h"
#include "SS47Widgets.h"
#include "S47HUD.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "S47Web.h"
#include "S47CalicheAccess.h"
#if WITH_EDITOR && PLATFORM_LINUX
#include "S47TownLevel.h"
#include "S47TownRemodel.h"
#endif
#include "S47Obj.h"
#include "S47World.h"
#include "S47Walker.h"
#include "S47FarmWorld.h"
#include "S47Startup.h"
#include "S47Night.h"
#include "S47Album.h"
#include "S47Darkroom.h"
#include "S47Image.h"
#include "Misc/Base64.h"
#include "Engine/World.h"
#include "S47FieldCamera.h"
#include "S47Glimpses.h"
#include "S47Flashlight.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "S47Inter.h"
#include "S47Three.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "S47SaroAnchors.h"
#if !UE_BUILD_SHIPPING
#include "CollisionShape.h"
#include "S47EventPlaces.h"
#include "S47Townsfolk.h"
#include "S47TownDay.h"
#include "S47RoadTerrain.h"
#include "S47FreeformTerrain.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/Level.h"
#include "Engine/LevelStreaming.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "UObject/Package.h"
#include "S47FieldFrame.h"
#include "NiagaraComponent.h"
#include "S47Cryptid.h"
#include "S47Happenings.h"
#include "S47WeekCase.h"
#include "S47FieldTicker.h"
#include "S47HiveLures.h"
#include "S47Truck.h"
#include "S47Radio.h"
#include "S47Drive.h"
#include "S47HiveFieldManifest.h"
#include "S47Gaze.h"
#include "S47NightPage.h"
#include "S47PhotoGaze.h"
#include "S47WardPhoto.h"
#include "Components/BoxComponent.h"
#include "S47CameraKit.h"
#include "S47NightShape.h"
#include "S47NightTally.h"
#endif

#if !UE_BUILD_SHIPPING
namespace S47RecordingProbe
{
 void Request(const FS47FreeformDirector* Owner,bool Want);
 bool Consume();
}
#endif

namespace S47FreeformTestLocal
{
	bool PhotoButtonText(const TSharedRef<SWidget>& W, const FString& Label);
	bool VisibleNotice(const TSharedRef<SWidget>& W, const FString& Notice, int32& Count);
	void PhotoButtons(const TSharedRef<SWidget>& W, const FString& Label, TArray<TSharedRef<SButton>>& Out);


struct FS47FreeformTestCtx
{
	double Dt;
	bool Payout;
	US47Main*& M;
	bool& bOriginalsTab;
	bool& bStatusTab;
	int32& WatchDish;
	bool& bInit;
	bool& bDone;
	bool& bFieldResume;
	bool& bCarRoundTrip;
	int32& Stage;
	int32& Restores;
	int32& JobIndex;
	int32& EventIndex;
	int32& DayRuns;
	int32& TripHoldSamples;
	double& Age;
	double& At;
	double& Hold;
	double& InitialAz;
	double& InitialEl;
	FString& Root;
	FString& PhotoClaimId;
	FString& RetainedPhotoId;
	FString& RetainedPhotoUrl;
	FString& PhotoEvent;
	int32& CameraShots;
	int32& CameraFilm;
	int32& OpsNavStep;
	int32& ServiceTrial;
	int32& ServiceBefore;
	int32& ServiceRelays;
	bool& ServiceMoved;
	FString& ServiceTarget;
	TWeakPtr<SWidget>& OpsModal;
	int32& ShopCash;
	int32& ShopFuses;
	int32& ShopRelays;
	int32& ShopDelivered;
	int32& ShopCargo;
	int32& ShopClick;
	int32& PhotoBudget;
	int32& PrinterBudget;
	int32& WorkBudget;
	double& PrinterHeld;
	FString& PrinterId;
	FString& PrinterOriginal;
	FString& PrinterStamp;
	FString& GuidanceExpected;
	FString& TutorialId;
	S47J::FObj& Snapshot;
	TFunction<void(const S47J::FObj&)>& RestorePatch;
	TArray<TSharedPtr<FJsonValue>>& Evidence;

	TFunction<bool(bool, const FString&)> Check;
	TFunction<void(int32, double)> Go;
	TFunction<bool(const FString&)> Restore;
	TFunction<bool()> FileAtBinder;
	TFunction<void()> PoseForEvent;
	TFunction<bool()> PosePhotoFigure;
	TFunction<void(const FString&, const FS47AlbumShot&)> LogPhotoFrame;
	TFunction<void(const FString&)> Shot;
	TFunction<void(bool, const FString&)> Finish;
};


#if !UE_BUILD_SHIPPING
	void RunTickerLiveTest(FS47FreeformTestCtx& S47Ctx);
#endif
	void StepCases(FS47FreeformTestCtx& S47Ctx);
}
