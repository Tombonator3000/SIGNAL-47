#pragma once

#include "S47Json.h"

class UWorld;

namespace S47CountySave
{
	// Both positions are Three world metres (Y up), at feet and vehicle ground contact.
	// Look and Heading are yaw in radians, forward = (-sin(yaw), 0, -cos(yaw)).
	struct FPose
	{
		FVector Feet = FVector::ZeroVector;
		FVector Truck = FVector::ZeroVector;
		double Look = 0.;
		double Heading = 0.;
	};

	// Only the countyAnchor object. Flow owns world/worldRev and checks actual placement.
	// Wire offsets use UE local centimetres (Z up), headings are local radians.
	// Null on failure: do not write a legacy save in its place.
	S47J::FObj Write(const UWorld* World, const FPose& Pose);
	// Schema and bounds check before leaving an active map. Does not imply a live marker.
	bool ValidRecord(const S47J::FObj& CountyAnchor);
	// Resolve both live frames before returning anything. Failure leaves Out unchanged.
	bool Read(const UWorld* World, const S47J::FObj& CountyAnchor, FPose& Out);
}
