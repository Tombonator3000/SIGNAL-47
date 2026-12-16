#pragma once

#include "CoreMinimal.h"

class AS47Web;
class ULevel;
class UWorld;

namespace S47CountyMap
{
	// Canonical game packages. In particular Fuel and AM1420 share a short map name.
	inline constexpr TCHAR Main[] = TEXT("/Game/Signal47/Maps/CalicheCounty_Main");
	inline constexpr TCHAR CountyE[] = TEXT("/Game/Signal47/Maps/Caliche6B/Caliche_E");
	inline constexpr TCHAR Saro[] = TEXT("/Game/Signal47/Maps/Caliche6B/SARO/SARO_Observatory");
	inline constexpr TCHAR Art[] = TEXT("/Game/Signal47/Maps/Caliche6B/SaroArt/CalicheWorld_Art");
	inline constexpr TCHAR Fuel[] = TEXT("/Game/Signal47/Maps/Caliche6B/Fuel/Caliche_Town");
	inline constexpr TCHAR Radio[] = TEXT("/Game/Signal47/Maps/Caliche6B/AM1420/Caliche_Town");

	double TownLightWeight(const AS47Web* Web, const FVector& EyeThree);
	bool IsCountyE(const UWorld* World);
	// Structural surfaces only. Open walking zones do not define a floor in E.
	TOptional<double> StationStructure(double X, double Z);
	// Returns only a visible AlwaysLoaded level of the named source in this world.
	ULevel* FindLayer(const UWorld* World, const TCHAR* Package);
	// Returns the layer's live transform in the current gameplay world (survey transform shifted by -World->OriginLocation).
	bool FindLayerTransform(const UWorld* World, const TCHAR* Package, FTransform& OutTransform);
	// True on non-County maps, or on Caliche_E when World->OriginLocation is rebased to Fuel.
	bool IsFuelOrigin(const UWorld* World);
	// Shifts World->OriginLocation to Package's survey coordinates and resets Web, runtime props, fog and atmos claims.
	bool RebaseOrigin(UWorld* World, AS47Web* Web, const TCHAR* Package, bool bSnapSubCm = false);
}
