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
		{TEXT("Rear door"), {7980.52,8.53,2093.98},{7980.40,6.98,2096.98}},
		{TEXT("Pumps"), {7983.85,9.05,2066.32},{7990.12,5.42,2053.65}}
	};
}
