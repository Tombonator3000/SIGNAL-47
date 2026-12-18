#pragma once

#include "CoreMinimal.h"

class US47Main;

// PLAY-1208 (s47.caliche.IslandWalk; Tom after d319: «Gjør så man kan gå over midtøya ved pumper»). The pump island stood in the
// station's walk as one block (town.json gasStation blocks[0], station metres x 5.606..7.206, z -18.307..-1.507; prop:gasStation:0
// in "road"), so the clerk walked round it. While a Night Shift runs that block is lifted and what stands on the island keeps its own:
// the two pumps, the two canopy columns, the four bollards and the washer stand; the island's curb top is a floor of its own (sloping
// with the forecourt). Stop puts the block back. 0: d319.
namespace S47MidnightIsland
{
	bool On();
	struct FBlock { double MinX, MaxX, MinZ, MaxZ; const TCHAR* Name; };
	// The island and its blocks in web metres (x east, z south). Pure.
	constexpr double IslandMinX=7988.95, IslandMaxX=7990.55, IslandMinZ=2046.6, IslandMaxZ=2063.4;
	// The web export's own island box in the same walk (manifest walks.road.colliders, no id), lifted with the town's block.
	constexpr double ExportMinX=7989.0, ExportMaxX=7990.5, ExportMinZ=2047.0, ExportMaxZ=2063.0;
	int32 Blocks(const FBlock*& Out);
	// The curb top along z (web metres up): Points of (z, height), Pure.
	int32 Curb(const FVector2D*& Out);
	// True when a point on the island is free to walk over (not in a block). Pure.
	bool Walkable(double X,double Z);
	void Start(US47Main* M);
	void Stop(US47Main* M);
	void SelfTest(TFunctionRef<void(bool,const FString&)> Check);
}
