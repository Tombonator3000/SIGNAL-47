#pragma once

#include "CoreMinimal.h"
class UStaticMeshComponent;

namespace S47MidnightPackaging
{
	const TCHAR* MeshPath(int32 StockLine);
	void Print(UStaticMeshComponent* Item, int32 StockLine);
#if !UE_BUILD_SHIPPING
	bool HasPrint(UStaticMeshComponent* Item, int32 StockLine);
#endif
}
