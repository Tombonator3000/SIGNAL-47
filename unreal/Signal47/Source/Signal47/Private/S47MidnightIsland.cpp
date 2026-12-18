#include "S47MidnightIsland.h"
#include "S47Main.h"
#include "S47Web.h"
#include "S47Props.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47MidnightIsland, Log, All);

namespace S47MidnightIslandLocal
{
	TAutoConsoleVariable<int32> CVarCalicheIslandWalk(TEXT("s47.caliche.IslandWalk"),1,
		TEXT("Night Shift, Tom 8 Dec: 1 the clerk walks over the pump island between the pumps (the pumps, canopy columns, bollards and washer stand still block); 0: d319, the island is one block. Read when the shift starts."));
	const TCHAR* const Walk=TEXT("road");
	const TCHAR* const IdPrefix=TEXT("midnight:island:");
	const TCHAR* const FloorTag=TEXT("midnight-island");
	const S47MidnightIsland::FBlock IslandBlocks[]={
		{7989.37,7990.13,2051.85,2052.95,TEXT("pump-1")},
		{7989.37,7990.13,2057.05,2058.15,TEXT("pump-2")},
		{7989.51,7989.99,2048.76,2049.24,TEXT("column-north")},
		{7989.45,7990.05,2060.70,2061.30,TEXT("column-south")},
		{7989.63,7989.87,2047.33,2047.57,TEXT("bollard-1")},
		{7989.63,7989.87,2050.73,2050.97,TEXT("bollard-2")},
		{7989.63,7989.87,2059.48,2059.72,TEXT("bollard-3")},
		{7989.63,7989.87,2062.88,2063.12,TEXT("bollard-4")},
		{7989.04,7989.36,2053.21,2053.74,TEXT("washer")}};
	// measured on the station mesh's island top (the forecourt falls to the north)
	const FVector2D CurbPoints[]={{2046.6,4.5068},{2049.0,4.517},{2052.4,4.5459},{2057.6,4.6289},{2061.0,4.709},{2063.4,4.7779}};
	bool Near(double A,double B) { return FMath::Abs(A-B)<.08; }
	bool bApplied=false;
	FString Lifted;
}
using namespace S47MidnightIslandLocal;

bool S47MidnightIsland::On() { return CVarCalicheIslandWalk.GetValueOnGameThread()!=0; }
int32 S47MidnightIsland::Blocks(const FBlock*& Out) { Out=IslandBlocks; return UE_ARRAY_COUNT(IslandBlocks); }
int32 S47MidnightIsland::Curb(const FVector2D*& Out) { Out=CurbPoints; return UE_ARRAY_COUNT(CurbPoints); }

bool S47MidnightIsland::Walkable(double X,double Z)
{
	if(X<IslandMinX || X>IslandMaxX || Z<IslandMinZ || Z>IslandMaxZ) return false;
	for(const FBlock& B:IslandBlocks) if(X>=B.MinX && X<=B.MaxX && Z>=B.MinZ && Z<=B.MaxZ) return false;
	return true;
}

namespace S47MidnightIslandLocal
{
	bool IsIsland(const FS47Rect& R)
	{
		return R.Id.StartsWith(TEXT("prop:gasStation:")) && Near(R.MinX,S47MidnightIsland::IslandMinX) && Near(R.MaxX,S47MidnightIsland::IslandMaxX)
			&& Near(R.MinZ,S47MidnightIsland::IslandMinZ) && Near(R.MaxZ,S47MidnightIsland::IslandMaxZ);
	}
	// The web export's own island box (Content/WebData/manifest.json walks.road.colliders, a "box" without an id, x 7989..7990.5
	// z 2047..2063) under the town's one: with only the town's lifted it held the clerk at x 7988.73 (7989 less the walker's .27)
	// in the first island-walk run of d320.
	bool IsExportIsland(const FS47Rect& R)
	{
		return R.Id.IsEmpty() && Near(R.MinX,S47MidnightIsland::ExportMinX) && Near(R.MaxX,S47MidnightIsland::ExportMaxX)
			&& Near(R.MinZ,S47MidnightIsland::ExportMinZ) && Near(R.MaxZ,S47MidnightIsland::ExportMaxZ);
	}
	// Back to the town's own walk: the island one block, none of this module's blocks or floors (also when a world was left without Stop)
	void Restore(US47Main* M)
	{
		AS47Props::RemoveFloors(FloorTag);
		if(!IsValid(M) || !M->Web) return;
		TArray<FS47Rect>& Rects=M->Web->CollidersMutable(Walk);
		Rects.RemoveAll([](const FS47Rect& R){ return R.Id.StartsWith(IdPrefix); });
		for(FS47Rect& R:Rects) if(IsIsland(R) || IsExportIsland(R)) R.bEnabled=true;
	}
}

// Night Shift only: called from FS47MidnightStation::Start and its TearDown. The base game and Dead Air never call it, and Stop
// leaves the town's walk exactly as town.json lays it (the island block back on, nothing of this module left).
void S47MidnightIsland::Start(US47Main* M)
{
	Restore(M);
	bApplied=false;
	if(!On() || !IsValid(M) || !M->Web) return;
	TArray<FS47Rect>& Rects=M->Web->CollidersMutable(Walk);
	FS47Rect* Island=Rects.FindByPredicate([](const FS47Rect& R){ return IsIsland(R); });
	if(!Island)
	{
		UE_LOG(LogS47MidnightIsland,Warning,TEXT("S47 Midnight: island walk: the pump island's block (x %.2f..%.2f z %.2f..%.2f) not found; it stays as it is"),IslandMinX,IslandMaxX,IslandMinZ,IslandMaxZ);
		return;
	}
	Island->bEnabled=false; Lifted=Island->Id;
	int32 Export=0;
	for(FS47Rect& R:Rects) if(IsExportIsland(R)) { R.bEnabled=false; ++Export; }
	Lifted+=FString::Printf(TEXT(" and %d export island box%s (x %.2f..%.2f z %.2f..%.2f)"),Export,Export==1 ? TEXT("") : TEXT("es"),ExportMinX,ExportMaxX,ExportMinZ,ExportMaxZ);
	for(const FBlock& B:IslandBlocks)
	{
		FS47Rect R; R.MinX=B.MinX; R.MaxX=B.MaxX; R.MinZ=B.MinZ; R.MaxZ=B.MaxZ; R.Id=FString(IdPrefix)+B.Name;
		Rects.Add(R);
	}
	for(int32 I=0;I+1<UE_ARRAY_COUNT(CurbPoints);++I)
		AS47Props::AddFloor(IslandMinX,IslandMaxX,CurbPoints[I].X,CurbPoints[I+1].X,CurbPoints[I].Y,CurbPoints[I+1].Y,TEXT("z"),true,FloorTag);
	bApplied=true;
	UE_LOG(LogS47MidnightIsland,Display,TEXT("S47 Midnight: island walk: %s lifted, %d blocks on the island, its curb a floor"),*Lifted,int32(UE_ARRAY_COUNT(IslandBlocks)));
}

void S47MidnightIsland::Stop(US47Main* M)
{
	if(!bApplied) return;
	bApplied=false;
	Restore(M);
}

void S47MidnightIsland::SelfTest(TFunctionRef<void(bool,const FString&)> Check)
{
	// the gap between the two pumps and the ends past the columns are open; the pumps and the columns are not
	const double Mid=(IslandMinX+IslandMaxX)*.5;
	Check(Walkable(Mid,2055.0) && Walkable(Mid,2046.9) && Walkable(Mid,2063.3) && Walkable(7989.2,2050.0),TEXT("Caliche island: the island between and past the pumps is open to walk over"));
	Check(!Walkable(Mid,2052.4) && !Walkable(Mid,2057.6) && !Walkable(Mid,2049.0) && !Walkable(Mid,2061.0) && !Walkable(7987.0,2055.0),TEXT("Caliche island: the pumps and canopy columns still block, off the island is not the island's"));
	bool bInside=true, bRising=true;
	for(const FBlock& B:IslandBlocks) bInside&=B.MinX>=IslandMinX && B.MaxX<=IslandMaxX && B.MinZ>=IslandMinZ && B.MaxZ<=IslandMaxZ && B.MinX<B.MaxX && B.MinZ<B.MaxZ;
	for(int32 I=0;I+1<UE_ARRAY_COUNT(CurbPoints);++I) bRising&=CurbPoints[I+1].X>CurbPoints[I].X;
	FS47Rect Box; Box.MinX=ExportMinX; Box.MaxX=ExportMaxX; Box.MinZ=ExportMinZ; Box.MaxZ=ExportMaxZ;
	FS47Rect Named=Box; Named.Id=TEXT("prop:other:0");
	Check(IsExportIsland(Box) && !IsExportIsland(Named) && !IsIsland(Box) && ExportMinX>=IslandMinX && ExportMaxX<=IslandMaxX && ExportMinZ>=IslandMinZ && ExportMaxZ<=IslandMaxZ,
		TEXT("Caliche island: the web export's island box (no id) is lifted with the town's, a named box of that size is not, and it lies on the island"));
	Check(bInside && bRising && FMath::IsNearlyEqual(CurbPoints[0].X,IslandMinZ) && FMath::IsNearlyEqual(CurbPoints[UE_ARRAY_COUNT(CurbPoints)-1].X,IslandMaxZ),
		TEXT("Caliche island: every block stands on the island, the curb floor covers it end to end"));
}
