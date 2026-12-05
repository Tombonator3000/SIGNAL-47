#pragma once
#include "CoreMinimal.h"

class US47Main;

// The bonus clerk's world at the actual Caliche gas station. Coordinates use web metres, y up.
class FS47MidnightStation
{
public:
	explicit FS47MidnightStation(US47Main* InMain);
	~FS47MidnightStation();
	void Start();
	void Stop();
	void Arrive(int32 Appearance, int32 ObservedTagIndex);
	void Depart();
	void StartHunt(int32 Escaped);
	void StartPumpVisit(int32 PumpNumber, int32 Gallons);
	bool PumpVisitDone() const;
	void Step(double Dt);
	bool AtCounter() const;
	bool CounterInReach() const;
	bool HuntActive() const;
	bool WasCaught() const;
	int32 WorkDone() const;
	FString WorkHint() const;
	FString Prompt() const;
	bool Use();
	static bool Anchor(FName Key, FVector& Stand, FVector& Aim);
private:
	struct FState;
	TUniquePtr<FState> State;
};
