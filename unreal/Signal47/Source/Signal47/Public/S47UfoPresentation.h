#pragma once

#include "CoreMinimal.h"
#include "S47Json.h"

class AS47Web;
class UPrimitiveComponent;
class UStaticMeshComponent;

// Native presentation shared by the road encounter, close passes and abductions.
// The owner supplies all time and phase: this never advances gameplay or saves it.
class SIGNAL47_API FS47UfoPresentation
{
public:
	struct FFrame
	{
		// Three coordinates: metres, Y up. Forward is projected onto the ground plane.
		FVector Position = FVector(0, 24, 0);
		FVector GroundTarget = FVector::ZeroVector;
		FVector Forward = FVector(0, 0, -1);
		double Seconds = 0;
		double Width = 8;
		// CRAFT-HORIZON-20261204: the width its lights (the beam's patch, the rim and the fill's reach) are sized by; 0: Width (as before)
		double LightWidth = 0;
		double Opacity = 1;
		double Beam = 0;
		double NearWhite = 0;
		bool bHull = true;
		bool bSlowBeam = false;
		bool bCalm = false;
		// HIVE-MARK3-20261203 (s47.hive.MarkRest; S47HiveMark::LampSlot): a fourth lamp on the ring, FourthSteps in lamp steps round the
		// three (2.62: on past the third), FourthRadiusK of the ring's radius (0: under the middle), lit by FourthPulse (0 to 1); the
		// three then burn and pulse as one. Unset: the three lamps as before.
		bool bFourth = false;
		double FourthSteps = 0, FourthRadiusK = 1, FourthPulse = 0;
	};

	explicit FS47UfoPresentation(AS47Web* InWeb);
	~FS47UfoPresentation();
	bool Prepare();
	void Show(const FFrame& Frame);
	void Hide();
	bool Presented() const;
	// Optional native target for the owner's ordinary sight/photo trace.
	const UPrimitiveComponent* SightTarget() const;
	// Physical hull and lamps only; excludes additive air and camera-facing halos.
	TArray<UStaticMeshComponent*> PhotoParts() const;
	// GAZE-RATE-20261205: the same parts (the same order and filter, asked now) into the caller's kept array (Reset, no new allocation)
	void PhotoPartsInto(TArray<UPrimitiveComponent*>& Out) const;
	S47J::FObj Readback() const;

private:
	struct FVisual;
	TUniquePtr<FVisual> Visual;
};
