#pragma once

#include "CoreMinimal.h"

class AS47Web;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;

// The office audit runs both before and after adjacent rooms finish installing.
namespace S47Lookdev
{
 bool MatchesSlot(const AS47Web* W, const UStaticMeshComponent* C, int32 Slot, const UMaterialInterface* Original);
}
namespace S47RecordsRoom
{
 bool WallBinding(const AS47Web* W, const UStaticMeshComponent* C, UMaterialInterface*& Out);
}
namespace S47OfficeWindow
{
 void RestroomCut(AS47Web* W, UStaticMeshComponent* C, UStaticMesh* Before, UStaticMesh* After);
}
