#pragma once
#include "CoreMinimal.h"

namespace S47MidnightWatch
{
	struct FCamera
	{
		const TCHAR* Name;
		FVector Mount, Aim;
	};
	// s47.caliche.RearCamOutside (D319): 1 (default) CAM 02 sits outside on the rear wall, 0 inside the stockroom on the shut door as before.
	bool RearCamOutside();
	inline const FCamera Cameras[]={
		{TEXT("Sales floor"), {7974.65,8.33,2075.70},{7980.24,6.50,2069.91}},
		// the old view: inside the stockroom on the shut steel receiving door (nothing in the yard is ever in its picture)
		{TEXT("Rear door"), {7969.15,7.91,2076.96},{7965.60,6.24,2076.00}},
		{TEXT("Pumps"), {7983.85,9.05,2066.32},{7990.12,5.42,2053.65}}
	};
	// D319 fix: outside on the rear wall (face x 7965.60) south of the receiving door, its housing and post against the wall (Backrooms
	// Start), looking along the wall at the door, its landing and the yard light
	inline const FCamera RearOutside{TEXT("Rear door"), {7965.50,8.20,2073.60},{7964.00,5.90,2076.60}};
	inline const FCamera& Camera(int32 I) { return I==1 && RearCamOutside() ? RearOutside : Cameras[I]; }
	inline constexpr int32 CameraCount=UE_ARRAY_COUNT(Cameras);
}
