#pragma once
#include "CoreMinimal.h"
class US47Main;
class UStaticMeshComponent;

class FS47MidnightPaper
{
public:
	void Start(US47Main* Game);
	void Stop();
	void Step(US47Main* Game, double Dt);
	int32 AimedAt(US47Main* Game) const;
	bool Holding() const { return Held != INDEX_NONE; }
	void PickUp(US47Main* Game, int32 Index);
	void Release(US47Main* Game, bool Throw);
	UStaticMeshComponent* Mesh(int32 Index) const;
private:
	struct FRoll
	{
		TWeakObjectPtr<UStaticMeshComponent> Body;
		TWeakObjectPtr<UStaticMeshComponent> Core;
		FVector Velocity = FVector::ZeroVector;
		bool Moving = false;
	};
	FRoll Rolls[2];
	int32 Held = INDEX_NONE;
};
