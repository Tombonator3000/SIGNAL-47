#pragma once

#include "CoreMinimal.h"

class US47Main;
class UStaticMesh;
class UStaticMeshComponent;
class USceneComponent;
class UTextRenderComponent;

// The counter remains authoritative for customers. This phone occurrence owns its animals,
// the carrier and the transfer receipt, including partial deliveries on a timed-out call.
class FS47MidnightPests
{
public:
	explicit FS47MidnightPests(US47Main* Main) : M(Main) {}
	void Start(int32 Night, int32 Seed);
	void Stop();
	void Step(double Dt, bool bCanRing, bool bPaused);
	bool OccupiesQueue() const;
	bool Carrying() const;
	bool Use(bool HandsFree);
	FString Prompt(bool HandsFree) const;
	FString Objective() const;
	FString Report() const;
	int32 PayCents() const;
	static int32 PayFor(int32 Count, bool bCleared, bool bScaled);
	static bool PayScaleSelfTest();
	void CloseShift();

#if !UE_BUILD_SHIPPING
	bool WalkProbe(bool bTimeout, double Dt, int32 TillNow);
#endif
private:
	enum class EPhase : uint8 { Off, Waiting, Ringing, Briefed, Active, Cleared, Expired, Unanswered };
	enum class ERat : uint8 { Hidden, Loose, InCarrier, Delivered };
	struct FAnimal
	{
		TWeakObjectPtr<UStaticMeshComponent> Mesh;
		FVector2D Home, End, At;
		ERat State=ERat::Hidden;
		double Start=0, Progress=0, Speed=0, Rest=0;
		bool bForward=true;
	};
	US47Main* M;
	EPhase Phase=EPhase::Off;
	static constexpr int32 Total=20, Target=17, Capacity=8;
	int32 Collected=0, SeedValue=0;
	double Left=0, Clock=0, NextSound=0;
	TArray<FAnimal> Rats;
	TArray<int32> InHand;
	TWeakObjectPtr<UStaticMeshComponent> Phone;
	TWeakObjectPtr<USceneComponent> Carrier, Pen;
	TArray<TWeakObjectPtr<USceneComponent>> Parts;
	TWeakObjectPtr<UTextRenderComponent> PenCount;
	FVector RatPosition(int32 I) const;
	FVector CarrierAt() const;
	FVector PenAt() const;
	FVector PenLatch() const;
	double PenSurface=4.7;
	bool Focused(const FVector& At,double Range,double Width) const;
	int32 AimedRat() const;
	void SetUpFixtures();
	void StartSweep();
	void DrawAnimals(double Dt);
	void MoveCarrier();
	void Unload();
	void Finish(bool bSuccess);
	void Tell(const FString& S) const;
};
