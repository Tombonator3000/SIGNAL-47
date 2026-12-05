#pragma once

#include "CoreMinimal.h"

class US47Main;
class UWidgetComponent;
class FS47MidnightCounter;

class FS47MidnightFuelCard
{
public:
	explicit FS47MidnightFuelCard(US47Main* Main) : M(Main) {}
	void Present(const FS47MidnightCounter& Counter);
	void PresentFace(int32 PortraitIndex,const FString& Printed,bool Settled);
	void Swipe();
	void Step(double Dt);
	void Clear();
	bool OnReader() const;
private:
	US47Main* M;
	TWeakObjectPtr<UWidgetComponent> Print;
	double Age=0., SwipeAge=-1.;
	bool bOnReader=false, bSwipePending=false;
};
