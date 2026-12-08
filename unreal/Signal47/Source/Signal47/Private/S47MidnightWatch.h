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
		// D319 fix: outside on the rear wall (face x 7965.60) south of the receiving door, its housing and post against the wall (Backrooms
		// Start), looking along the wall at the door, its landing and the yard light
		// (it was inside the stockroom on the shut steel door, so nothing in the yard could ever be in its picture)
		{TEXT("Rear door"), {7965.50,8.20,2073.60},{7964.00,5.90,2076.60}},
		{TEXT("Pumps"), {7983.85,9.05,2066.32},{7990.12,5.42,2053.65}}
	};
}
