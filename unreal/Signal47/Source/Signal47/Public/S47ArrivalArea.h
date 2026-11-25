#pragma once

#include "CoreMinimal.h"

// STORY-OUT 27 (Story-ut, skive 3, forberedelse): SARO's visitor area and the personal car's measures, moved out of FS47EveningVisual
// so that US47World and FS47Truck keep them when the Story evening's presentation goes. Positions use the game's metres/Y-up/radians.
// Values are FS47EveningVisual's as they were; FS47EveningVisual forwards to these until it is deleted.
namespace S47ArrivalArea
{
	// Where the personal car parks on SARO's visitor gravel (clear of the annex plinth and SARO 07).
	inline FVector Park() { return FVector(-12.8, -.60, 14.3); }
	// Arrival is based on the whole asphalt visitor area, not paint or car orientation.
	inline constexpr double MinX = -18.2, MaxX = -7.8, MinZ = 10.5, MaxZ = 20.5;
	// Stopping anywhere on this paved visitor area counts. The drive controller still enforces obstacles and a sustained stop; parking
	// paint and heading are guidance, never a second hidden gameplay gate.
	inline bool Fits(const FVector& P, double H)
	{
		return FMath::IsFinite(P.X) && FMath::IsFinite(P.Y) && FMath::IsFinite(P.Z) && FMath::IsFinite(H)
			&& P.X >= MinX && P.X <= MaxX && P.Z >= MinZ && P.Z <= MaxZ;
	}
	// The personal car's driver eye, and its credited model bounds after preparation (pivot exactly at the footprint centre).
	inline FVector PersonalDriverEye() { return FVector(-0.35, 1.08, -0.05); }
	inline double PersonalHalfWidth() { return 0.9280036428; }
	inline double PersonalHalfLength() { return 2.5138963728; }
}
