#pragma once
#include "CoreMinimal.h"

namespace S47MidnightWatch
{
	struct FCamera
	{
		const TCHAR* Name;
		FVector Mount, Aim;
	};
	inline const FCamera Cameras[]={
		{TEXT("Sales floor"), {7974.65,8.33,2075.70},{7980.24,6.50,2069.91}},
		{TEXT("Rear door"), {7976.72,7.91,2062.75},{7975.23,6.24,2059.86}},
		{TEXT("Pumps"), {7983.85,9.05,2066.32},{7990.12,5.42,2053.65}}
	};
}
