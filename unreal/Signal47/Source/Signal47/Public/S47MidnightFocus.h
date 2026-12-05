#pragma once
#include "CoreMinimal.h"
#include "Components/PrimitiveComponent.h"

class AS47Web;
class UPostProcessComponent;
class UPrimitiveComponent;

class FS47MidnightFocus
{
public:
	void Start(AS47Web* World);
	void Set(UPrimitiveComponent* Next);
	void Stop();
	bool IsActiveFor(const UPrimitiveComponent* Target) const;
private:
	TWeakObjectPtr<UPrimitiveComponent> Selected;
	TWeakObjectPtr<UPostProcessComponent> EdgePass;
	int32 PreviousValue=0;
	ERendererStencilMask PreviousMask=ERendererStencilMask::ERSM_Default;
	bool bPreviousDepth=false;
};
