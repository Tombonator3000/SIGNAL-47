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
		{TEXT("Rear door"), {7969.65,7.91,2076.60},{7966.79,6.24,2075.12}},
		{TEXT("Pumps"), {7983.85,9.05,2066.32},{7990.12,5.42,2053.65}}
	};
}
