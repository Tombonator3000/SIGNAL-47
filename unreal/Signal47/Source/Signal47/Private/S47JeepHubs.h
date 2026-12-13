#pragma once

#include "CoreMinimal.h"

// Truck-local metres, X right, Y up and -Z forward. Shared by the meshes and suspension.
namespace S47Jeep
{
	inline const FVector Hubs[4] = {
		FVector(-.75, .445, -.95), FVector(.75, .445, -.95),
		FVector(-.75, .445, 1.249), FVector(.75, .445, 1.249)
	};
}
