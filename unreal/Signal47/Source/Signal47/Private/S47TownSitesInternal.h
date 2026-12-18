#pragma once

#include "S47TownSites.h"
#include "S47CountyMap.h"
#include "S47TownPlantMask.h"
#include <atomic>
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Engine/World.h"
#include "S47TownMap.h"
#include "S47Convent.h"
#include "S47PropCatalogue.h"
#include "S47GroundEdits.h"
#include "S47Relief.h"
#include "S47FreeformTerrain.h"
#include "S47Breather.h"
#include "S47SaroClip.h"
#include "S47CemeteryV2.h"
#include "S47EventPlaces.h"
#include "S47Fab1123.h"
#include "S47FarmWorld.h"
#include "S47Freeform.h"
#include "S47GrangePlan.h"
#include "S47Visitors.h"
#include "Components/PointLightComponent.h"
#include "Components/MaterialBillboardComponent.h"
#include "S47Image.h"
#include "Components/DecalComponent.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47Audio.h"
#include "S47Ambience.h"
#include "S47OpenLand.h"
#include "S47Props.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "S47Tripo1115.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47TownLevel.h"
#include "S47World.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RotationMatrix.h"
#include "Engine/Texture2D.h"
#if WITH_EDITOR && PLATFORM_LINUX
#include "S47Flow.h"
#include "S47Startup.h"
#include "TimerManager.h"
#include "HAL/FileManager.h"
#include <sys/statvfs.h>
#endif
#include <limits>

DECLARE_LOG_CATEGORY_EXTERN(LogS47TownSites, Log, All);

// ---------- -S47SchoolWalkTest / -S47SchoolAltRouteTest ----------
// The walker itself, by its own keys' path (TestMove, the walker's Resolve and floors). Points are the plan's centimetres
// (school_plan.py). A step: walk to the point (PASS: arrived, the floor as said); Hold: walk at it and be held (a rail, a wall).
struct FS47SchoolWalk
{
	struct FStep { const TCHAR* Name; double Px, Py, Floor; bool bHold = false; double Tol = .3; };
	TArray<FStep> Steps;
	int32 At = -1, Fails = 0, Passes = 0;
	double T = 0, Since = 0, Best = 1e9, BestAt = 0, StartFloor = 0, Begun = 0;
	bool bDone = false;
};

namespace S47TownSitesLocal
{
	inline const TCHAR* const CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");
	inline const TCHAR* const CylPath = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	inline const TCHAR* const SpherePath = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	inline const TCHAR* const AddPath = TEXT("/Game/Web/Base/M_Web_Unlit_Add_2S.M_Web_Unlit_Add_2S");
	inline const TCHAR* const LitPath = TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
	inline constexpr int32 GrangeFlickTube = 2;

	extern TMap<FString, TArray<S47TownSites::FSite::FDress>> DressOf;
	extern TSet<FString> ModelsUpSet;
	extern std::atomic<bool> GPlantsStale;

	const TCHAR* SchoolYardGroup(const S47TownSites::FPart& P, int32 Index);
	FVector2D Turn(double X, double Z, double YawDeg);
	bool Square(double YawDeg);
	FVector2D PartPoint(const S47TownSites::FPart& P, double Kx, double Kz);
	void MakeSiteGround(const S47TownSites::FSite& Site, double Pivot,
		TArray<S47GroundEdits::FPad>& Pads, TArray<S47GroundEdits::FCut>& Cuts);
	bool ShellRockStrips(const UStaticMeshComponent* C, TArray<FBox2D>& Out);
	bool PartActiveInCollision(const S47TownSites::FSite& S, const S47TownSites::FPart& P, bool bModel, const TSet<FString>& DressedGroups);
	void AppendModelDriveRects(const S47TownSites::FSite& S, bool bTruckFoot, TArray<FBox2D>& Out);
	bool DressBox(UPrimitiveComponent* DC, FBox2D& Out);
	TArray<FS47SchoolWalk::FStep> BuildSchoolWalkSteps(bool bAltRoute);
}
