#pragma once

#include "CoreMinimal.h"

// The tracker remembers a place only while it can hear enough footsteps to locate them.
struct FS47MidnightFootsteps
{
	static constexpr double LocateSeconds=2.;
	double Listening=0.;
	FVector2D LastSound=FVector2D::ZeroVector;
	bool bLocated=false;

	void Fade(double Dt)
	{
		Listening=FMath::Max(0.,Listening-Dt);
		if (Listening<=0.) bLocated=false;
	}

	bool Step(double Dt,double Pace,double Range,bool Quiet,const FVector2D& At)
	{
		const bool Audible=!Quiet && Pace>.55 && Pace<5.5 && Range<(Pace>2.45 ? 11.5 : 8.5);
		if (!Audible) { Fade(Dt); return false; }
		Listening=FMath::Min(LocateSeconds,Listening+Dt);
		if (Listening<LocateSeconds) return false;
		bLocated=true;
		LastSound=At;
		return true;
	}
};
