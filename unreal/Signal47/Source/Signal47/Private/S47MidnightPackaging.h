#pragma once

#include "S47MidnightProducts.h"
class UStaticMeshComponent;

namespace S47MidnightPackaging
{
	void Print(UStaticMeshComponent* Item, ES47Product Product);
#if !UE_BUILD_SHIPPING
	bool HasPrint(UStaticMeshComponent* Item, ES47Product Product);
#endif
}
